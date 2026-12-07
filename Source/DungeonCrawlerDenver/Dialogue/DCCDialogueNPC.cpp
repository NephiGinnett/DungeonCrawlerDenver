#include "Dialogue/DCCDialogueNPC.h"
#include "Dialogue/DCCVoiceLines.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/PlayerState.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "TimerManager.h"
#include "Arcade/DCCAudience.h"
#include "Arcade/DCCCasino.h"
#include "Arcade/DCCFortTiner.h"
#include "Arcade/DCCImpoundNPC.h"
#include "Arcade/DCCShopkeeperNPC.h"
#include "Arcade/DCCTalkShowHost.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "Dialogue/DCCHubVendors.h"
#include "Dialogue/DCCVendorNPC.h"
#include "Items/DCCLootTypes.h"
#include "Items/DCCInventoryComponent.h"
#include "Stats/DCCStatsComponent.h"
#include "Items/DCCPickupVariants.h"
#include "Items/DCCPickup_Equipment.h"
#include "Progression/DCCAchievementComponent.h"
#include "Stats/DCCNoDamage.h"

namespace
{
	/** Host-side, for the life of the process: who killed whom. The person comes back on the next load; this is the gap. */
	TMap<FString, TArray<FString>>& KilledBy()
	{
		static TMap<FString, TArray<FString>> Map;
		return Map;
	}

	FString MemoryKey(const ADCCDialogueNPC* Npc)
	{
		return Npc->GetClass()->GetName() + TEXT("/") + Npc->SpeakerId.ToString() + TEXT("/") + Npc->DisplayName.ToString();
	}

	FString PlayerNameOf(const ADCCCharacterBase* Who)
	{
		if (!Who)
		{
			return FString();
		}
		if (const APlayerState* PS = Who->GetPlayerState())
		{
			return PS->GetPlayerName();
		}
		return Who->GetName();
	}

	const TCHAR* Pick(std::initializer_list<const TCHAR*> Lines)
	{
		const int32 N = int32(Lines.size());
		return *(Lines.begin() + FMath::RandRange(0, N - 1));
	}
}

ADCCDialogueNPC::ADCCDialogueNPC()
{
	// Ticks for the line timer and to billboard the bubble. Both cheap.
	PrimaryActorTick.bCanEverTick = true;

	// Replicated so the actor exists on clients, but the talking itself is driven
	// locally from the replicated script - see BeginPlay.
	bReplicates = true;

	// Defaulted so a placed NPC talks without anyone remembering to assign a
	// table. SpeakerId still selects which lines it says, so every NPC on the
	// floor can share this one script.
	static ConstructorHelpers::FObjectFinder<UDataTable> DefaultTable(
		TEXT("/Game/DCC/Dialogue/DT_DCCDialogue.DT_DCCDialogue"));
	if (DefaultTable.Succeeded())
	{
		DialogueTable = DefaultTable.Object;
	}

	Collision = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Collision"));
	SetRootComponent(Collision);
	Collision->SetCapsuleSize(42.0f, 90.0f);

	// Blocks movement so the party cannot walk through them, but is invisible to
	// every combat query. Nothing that fights should ever find this actor.
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Matches the character template's offset so an imported Meshy model lines up
	// with the capsule without hand-tuning every time.
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, -90.0f));
	Mesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));

	TalkTrigger = CreateDefaultSubobject<USphereComponent>(TEXT("TalkTrigger"));
	TalkTrigger->SetupAttachment(Collision);
	TalkTrigger->SetSphereRadius(TalkRadius);
	TalkTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TalkTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	TalkTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TalkTrigger->SetGenerateOverlapEvents(true);

	Speech = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Speech"));
	Speech->SetupAttachment(Collision);
	Speech->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	Speech->SetHorizontalAlignment(EHTA_Center);
	Speech->SetVerticalAlignment(EVRTA_TextBottom); // a wrapped line grows upward, off the NPC's face
	Speech->SetWorldSize(16.0f);
	Speech->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Movable for the same reason every other runtime text component here is: a
	// Static text component ignores transform changes and never moves again.
	Speech->SetMobility(EComponentMobility::Movable);
}

void ADCCDialogueNPC::BeginPlay()
{
	Super::BeginPlay();

	TalkTrigger->SetSphereRadius(TalkRadius);
	TalkTrigger->OnComponentBeginOverlap.AddDynamic(this, &ADCCDialogueNPC::HandleTalkOverlapBegin);
	TalkTrigger->OnComponentEndOverlap.AddDynamic(this, &ADCCDialogueNPC::HandleTalkOverlapEnd);

	// Built on every machine rather than replicated. The script is authored data
	// that every client already has on disk, and the lines are cosmetic - there is
	// nothing here worth spending bandwidth on.
	BuildScript();

	if (Mesh && IdleAnimation)
	{
		Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		Mesh->PlayAnimation(IdleAnimation, /*bLooping=*/true);
	}

	ShowIdleText();

	if (HasAuthority())
	{
		bSystemProtected = bSystemProtected || IsA<ADCCTalkShowHost>();
		Health = MaxHealth;
		if (Pockets.IsEmpty())
		{
			DefaultPockets();
		}
		// Who they were killed by last time. Read a moment later too: some subclasses only settle their name after BeginPlay.
		auto Recall = [this]()
		{
			if (const TArray<FString>* Killers = KilledBy().Find(MemoryKey(this)))
			{
				FaintlyRemembers = *Killers;
			}
		};
		Recall();
		FTimerHandle Later;
		GetWorldTimerManager().SetTimer(Later, FTimerDelegate::CreateWeakLambda(this, Recall), 1.0f, false);
	}
}

void ADCCDialogueNPC::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCDialogueNPC, Health);
	DOREPLIFETIME(ADCCDialogueNPC, bDead);
	DOREPLIFETIME(ADCCDialogueNPC, Pockets);
	DOREPLIFETIME(ADCCDialogueNPC, PocketGold);
	DOREPLIFETIME(ADCCDialogueNPC, WaryOf);
	DOREPLIFETIME(ADCCDialogueNPC, FaintlyRemembers);
}

FString ADCCDialogueNPC::GetSpeakerName() const
{
	return DisplayName.IsEmpty() ? FString(TEXT("They")) : DisplayName.ToString();
}

bool ADCCDialogueNPC::IsWaryOf(const ADCCCharacterBase* Who) const
{
	return Who && WaryOf.Contains(PlayerNameOf(Who));
}

void ADCCDialogueNPC::DefaultPockets()
{
	// Gear rows from DT_DCCEquipment that suit the job. What a body would plausibly have on them, nothing rare.
	auto Fill = [this](std::initializer_list<const TCHAR*> Items, int32 GoldMin, int32 GoldMax)
	{
		for (const TCHAR* Item : Items)
		{
			Pockets.Add(FName(Item));
		}
		PocketGold = FMath::RandRange(GoldMin, GoldMax);
	};
	if (IsA<ADCCTalkShowHost>())
	{
		Fill({ TEXT("NoiseCancellingHeadset"), TEXT("MonogrammedExecutiveFleece") }, 400, 600);
	}
	else if (IsA<ADCCShopkeeperNPC>())
	{
		Fill({ TEXT("ConfiscatedSwitchblade"), TEXT("CustomerOfTheMonthPlaque"), TEXT("Torch") }, 30, 60);
	}
	else if (const ADCCCasinoStaff* Staff = Cast<ADCCCasinoStaff>(this))
	{
		Fill({ TEXT("TenYearServiceRing"), Staff->Post % 2 ? TEXT("ExecutiveLetterOpener") : TEXT("WorldsOkayestMug") }, 20 + Staff->Post * 5, 45 + Staff->Post * 5);
	}
	else if (const ADCCFortTinerNPC* Townie = Cast<ADCCFortTinerNPC>(this))
	{
		if (Townie->Who == FName(TEXT("Dusty")))
		{
			Fill({ TEXT("SecuritySidearm"), TEXT("HistoricallyInaccurateHelm") }, 15, 35);
		}
		else if (Townie->Who == FName(TEXT("MaOre")))
		{
			Fill({ TEXT("RecentlyBoiledKettle"), TEXT("StuckNonStickPan"), TEXT("ProspectorsLantern") }, 40, 90);
		}
		else if (Townie->Who == FName(TEXT("Gus")))
		{
			Fill({ TEXT("CampingSectionHatchet"), TEXT("MinersLampHelmet"), TEXT("Torch") }, 5, 20);
		}
		else
		{
			Fill({ TEXT("WorldsOkayestMug"), TEXT("RattlerFangNecklace") }, 10, 25);
		}
	}
	else if (IsA<ADCCImpoundNPC>())
	{
		Fill({ TEXT("UnionPipeWrench"), TEXT("HighVisibilitySafetyVest"), TEXT("ClipboardOfImpliedAuthority") }, 20, 50);
	}
	else if (IsA<ADCCVendor_Pyrotechnics>())
	{
		Fill({ TEXT("DynamiteBundledSingle"), TEXT("FireworksSurplus") }, 30, 70);
	}
	else if (IsA<ADCCVendorNPC>())
	{
		Fill({ TEXT("ExpiredVisitorLanyard"), TEXT("BrandedFleeceVest") }, 30, 70);
	}
	else
	{
		Fill({ TEXT("ExpiredVisitorLanyard"), TEXT("WorldsOkayestMug") }, 5, 25);
	}
}

void ADCCDialogueNPC::SayLocal(const FString& Line)
{
	if (bDead)
	{
		return;
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Npc] %s says: %s"), *GetSpeakerName(), *Line);
	FDCCDialogueLine Said;
	Said.Text = FText::FromString(Line);
	Said.DisplaySeconds = FMath::Clamp(Line.Len() * 0.08f, 3.5f, 7.0f);
	ShowLine(Said);
}

void ADCCDialogueNPC::Multicast_Say_Implementation(const FString& Line, FVector LookAt)
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (!LookAt.IsNearlyZero())
	{
		const FVector To = (LookAt - GetActorLocation()).GetSafeNormal2D();
		if (!To.IsNearlyZero())
		{
			SetActorRotation(FRotator(0.0f, To.Rotation().Yaw, 0.0f));
		}
	}
	SayLocal(Line);
}

ADCCDialogueNPC* ADCCDialogueNPC::FindUnderCrosshair(const ADCCCharacterBase* By, float Range)
{
	const APlayerController* PC = By ? Cast<APlayerController>(By->GetController()) : nullptr;
	UWorld* World = By ? By->GetWorld() : nullptr;
	if (!PC || !World || Range <= 0.0f)
	{
		return nullptr;
	}
	FVector CamAt;
	FRotator CamRot;
	PC->GetPlayerViewPoint(CamAt, CamRot);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DCCNpcAim), false, By);
	const float Reach = Range + FVector::Dist(CamAt, By->GetActorLocation()) + 60.0f;
	FHitResult Hit;
	// Not the crawler's own gear either (a shield or a held torch is its own actor).
	TArray<AActor*> Carried;
	By->GetAttachedActors(Carried, true, true);
	Params.AddIgnoredActors(Carried);
	ADCCDialogueNPC* Npc = nullptr;
	if (World->SweepSingleByChannel(Hit, CamAt, CamAt + CamRot.Vector() * Reach, FQuat::Identity, ECC_Visibility,
		FCollisionShape::MakeSphere(24.0f), Params))
	{
		Npc = Cast<ADCCDialogueNPC>(Hit.GetActor());
	}
	if (!Npc)
	{
		// The camera's line can be blocked by a post or a wall behind the crawler. Up close, aim from the crawler's chest along
		// the same direction (flattened a little), which is what a swing at arm's length means anyway.
		const FVector Chest = By->GetActorLocation() + FVector(0.0f, 0.0f, 40.0f);
		FVector Dir = CamRot.Vector();
		Dir.Z = FMath::Clamp(Dir.Z, -0.35f, 0.35f);
		if (World->SweepSingleByChannel(Hit, Chest, Chest + Dir.GetSafeNormal() * (Range + 60.0f), FQuat::Identity, ECC_Visibility,
			FCollisionShape::MakeSphere(30.0f), Params))
		{
			Npc = Cast<ADCCDialogueNPC>(Hit.GetActor());
		}
	}
	if (!Npc || Npc->bDead)
	{
		return nullptr;
	}
	// To the edge of their capsule, like a crawler's reach to a body.
	const float Edge = FVector::Dist2D(By->GetActorLocation(), Npc->GetActorLocation()) - 42.0f;
	return Edge <= Range ? Npc : nullptr;
}

void ADCCDialogueNPC::FindInArea(const UWorld* World, const FVector& Origin, const FVector& Forward, float Radius, float HalfAngleDeg,
	TArray<ADCCDialogueNPC*>& Out)
{
	if (!World)
	{
		return;
	}
	const float CosHalf = FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(HalfAngleDeg, 0.0f, 180.0f)));
	for (TActorIterator<ADCCDialogueNPC> It(const_cast<UWorld*>(World)); It; ++It)
	{
		ADCCDialogueNPC* Npc = *It;
		if (!Npc || Npc->bDead)
		{
			continue;
		}
		const FVector To = Npc->GetActorLocation() - Origin;
		const float Dist = FMath::Max(0.0f, To.Size() - 42.0f);
		if (Dist > Radius)
		{
			continue;
		}
		if (HalfAngleDeg < 179.0f && Dist > 60.0f && FVector::DotProduct(To.GetSafeNormal(), Forward.GetSafeNormal()) < CosHalf)
		{
			continue;
		}
		Out.Add(Npc);
	}
}

void ADCCDialogueNPC::TakeHit(ADCCCharacterBase* By, int32 Damage)
{
	if (!HasAuthority() || bDead || !By || Damage <= 0)
	{
		return;
	}
	const FVector From = By->GetActorLocation();
	if (bSystemProtected)
	{
		Multicast_Say(Pick({
			TEXT("Ha! Sweetheart, I'm insured by the System. Do it again, the audience loved it."),
			TEXT("Oh, that's adorable. Somebody get this crawler a sponsor."),
			TEXT("Not the face. The face is contractually load-bearing.") }), From);
		return;
	}
	if (DCCNoDamage::Active(GetWorld(), GetActorLocation()))
	{
		// Nobody bleeds in a Safe Room, crawler or not. They still saw you try.
		WaryOf.AddUnique(PlayerNameOf(By));
		Multicast_Say(Pick({
			TEXT("Hey! It's a Safe Room. That doesn't work in here, and now I know you'd try."),
			TEXT("Did you just swing at me? In here? Wow."),
			TEXT("The System doesn't let you do that here. I'll remember you did, though.") }), From);
		return;
	}

	Health = FMath::Max(0, Health - Damage);
	UDCCAchievementComponent::RecordFor(By, EDCCAchievementStat::DamageDealt, Damage);
	UE_LOG(LogTemp, Log, TEXT("[DCC Npc] %s hit %s for %d (%d/%d left)"), *PlayerNameOf(By), *GetSpeakerName(), Damage, Health, MaxHealth);
	if (Health <= 0)
	{
		Die(By);
		return;
	}
	Multicast_Say(Pick({
		TEXT("Ow! What is WRONG with you?"),
		TEXT("Stop! Stop it! I have a family. I think. I'm pretty sure I do."),
		TEXT("Help! Somebody! The crawler's gone feral!"),
		TEXT("I'm not part of the dungeon! Am I? Am I part of the dungeon?"),
		TEXT("That's going in my report. If I still file reports.") }), From);
	Witnessed(By, false);
}

void ADCCDialogueNPC::Witnessed(ADCCCharacterBase* By, bool bKilled)
{
	const FString Name = PlayerNameOf(By);
	WaryOf.AddUnique(Name);
	for (TActorIterator<ADCCDialogueNPC> It(GetWorld()); It; ++It)
	{
		ADCCDialogueNPC* Other = *It;
		if (!Other || Other == this || Other->bDead || FVector::Dist(Other->GetActorLocation(), GetActorLocation()) > 2500.0f)
		{
			continue;
		}
		const bool bNew = !Other->WaryOf.Contains(Name);
		Other->WaryOf.AddUnique(Name);
		if (bNew || bKilled)
		{
			const FString Line = bKilled
				? FString(Pick({ TEXT("You killed %s! You just... you KILLED them!"), TEXT("%s! No, no, no..."),
					TEXT("They'll come back, right? %s comes back? Tell me they come back.") })).Replace(TEXT("%s"), *GetSpeakerName())
				: FString(Pick({ TEXT("Leave them alone!"), TEXT("Hey! I saw that!"), TEXT("Don't come near me. I mean it.") }));
			Other->Multicast_Say(Line, By->GetActorLocation());
		}
	}
}

void ADCCDialogueNPC::Die(ADCCCharacterBase* By)
{
	bDead = true;
	OnRep_Dead();
	const FString Killer = PlayerNameOf(By);
	KilledBy().FindOrAdd(MemoryKey(this)).AddUnique(Killer);

	// Their pockets become a bag on the ground, opened with E like any other.
	TArray<FDCCRolledLoot> Items;
	for (const FName Item : Pockets)
	{
		FDCCRolledLoot Roll;
		Roll.PickupClass = ADCCPickup_Equipment::StaticClass();
		Roll.EquipmentItemId = Item;
		Items.Add(Roll);
	}
	if (PocketGold > 0)
	{
		FDCCRolledLoot Coins;
		Coins.PickupClass = ADCCPickup_Coins::StaticClass();
		Coins.Gold = PocketGold;
		Items.Add(Coins);
	}
	Pockets.Reset();
	PocketGold = 0;
	DCCLoot::DropCarryBag(GetWorld(), Items, GetActorLocation() - FVector(0, 0, 70.0f) + GetActorForwardVector() * 60.0f,
		FText::FromString(FString::Printf(TEXT("%s's pockets"), *GetSpeakerName())));

	UDCCAchievementComponent::RecordFor(By, EDCCAchievementStat::NpcsKilled);
	DCCAudience::Moment(this, By, DCCAudience::EMoment::Kill);
	if (By && By->Wallet)
	{
		By->Wallet->Tell(FString::Printf(TEXT("%s is dead. They'll be back next time this place loads. They won't remember you. Not quite."),
			*GetSpeakerName()));
	}
	Witnessed(By, true);
	UE_LOG(LogTemp, Log, TEXT("[DCC Npc] %s killed %s"), *Killer, *GetSpeakerName());
}

void ADCCDialogueNPC::OnRep_Dead()
{
	if (!bDead)
	{
		return;
	}
	if (UAudioComponent* Voice = CurrentVoice.Get())
	{
		Voice->Stop();
	}
	bSpeaking = false;
	LineTimeRemaining = 0.0f;
	CurrentLineText = FText::GetEmpty();
	if (Speech)
	{
		Speech->SetVisibility(false);
	}
	if (TalkTrigger)
	{
		TalkTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (Collision)
	{
		// Walk over them; nothing aims at a body.
		Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		Collision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	}
	if (Mesh && Mesh->GetPhysicsAsset())
	{
		Mesh->SetCollisionProfileName(TEXT("Ragdoll"));
		Mesh->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
		Mesh->SetAllBodiesSimulatePhysics(true);
		Mesh->SetSimulatePhysics(true);
		Mesh->WakeAllRigidBodies();
	}
	else
	{
		ToppleAlpha = 0.0f; // no physics body: tip over in Tick
	}
}

FName ADCCDialogueNPC::PickPocket(ADCCCharacterBase* By, bool bSucceeded, FName Want)
{
	if (!HasAuthority() || bDead || !By)
	{
		return NAME_None;
	}
	if (!bSucceeded)
	{
		Multicast_Say(Pick({ TEXT("Hey! Hands out of my pockets!"), TEXT("Are you ROBBING me? Right here?"),
			TEXT("I felt that. Everybody, watch your pockets.") }), By->GetActorLocation());
		Witnessed(By, false);
		return NAME_None;
	}
	const bool bPurse = Want == FName(TEXT("Gold")) || (Want.IsNone() && Pockets.IsEmpty());
	if (bPurse)
	{
		if (PocketGold <= 0 || !By->Stats)
		{
			return NAME_None;
		}
		By->Stats->AddGold(PocketGold);
		PocketGold = 0;
		return FName(TEXT("Gold"));
	}
	const int32 Index = Want.IsNone() ? FMath::RandRange(0, Pockets.Num() - 1) : Pockets.IndexOfByKey(Want);
	if (!Pockets.IsValidIndex(Index))
	{
		return NAME_None; // someone got there first
	}
	const FName Item = Pockets[Index];
	if (!By->Inventory || !By->Inventory->AddGearRecord(Item))
	{
		return NAME_None; // a full bag: nothing taken, nothing noticed
	}
	Pockets.RemoveAt(Index);
	UDCCAchievementComponent::RecordFor(By, EDCCAchievementStat::PocketsPicked);
	return Item;
}

void ADCCDialogueNPC::BuildScript()
{
	Script.Reset();
	NextLineIndex = 0;

	if (!DialogueTable || SpeakerId.IsNone())
	{
		return;
	}

	static const FString Context(TEXT("ADCCDialogueNPC::BuildScript"));

	TArray<FDCCDialogueLine*> Rows;
	DialogueTable->GetAllRows<FDCCDialogueLine>(Context, Rows);

	TArray<FDCCDialogueLine> Hints;

	for (const FDCCDialogueLine* Row : Rows)
	{
		if (!Row || Row->SpeakerId != SpeakerId)
		{
			continue;
		}

		// Hints are held back to the end regardless of where they sit in the table,
		// so the useful line is a reward for listening rather than the first thing
		// said. That is the tone bible's Safe Room posture, enforced here rather
		// than left to whoever orders the rows.
		if (Row->bIsHint)
		{
			Hints.Add(*Row);
		}
		else
		{
			Script.Add(*Row);
		}
	}

	Script.Append(Hints);
}

bool ADCCDialogueNPC::HasMoreToSay() const
{
	return Script.IsValidIndex(NextLineIndex);
}

void ADCCDialogueNPC::GetRemainingLines(TArray<FDCCDialogueLine>& OutLines) const
{
	OutLines.Reset();

	for (int32 Index = NextLineIndex; Index < Script.Num(); ++Index)
	{
		OutLines.Add(Script[Index]);
	}
}

void ADCCDialogueNPC::SayNextLine()
{
	if (bDead)
	{
		return;
	}
	const APlayerController* Local = GEngine ? GEngine->GetFirstLocalPlayerController(GetWorld()) : nullptr;
	const FString LocalName = Local && Local->PlayerState ? Local->PlayerState->GetPlayerName() : FString();
	// Hurt them, rob them, or let them see you do it, and the friendly script is over for this visit. A cold word now and then.
	if (!LocalName.IsEmpty() && WaryOf.Contains(LocalName))
	{
		const double Now = FPlatformTime::Seconds();
		if (Now - LastColdLineAt > 14.0)
		{
			LastColdLineAt = Now;
			SayLocal(Pick({ TEXT("I'm not talking to you."), TEXT("Keep walking."), TEXT("I've got nothing to say to you."),
				TEXT("You've done enough. Go.") }));
		}
		return;
	}
	// Someone who killed this person on an earlier visit gets a look first, once (the memory is shortened, not gone).
	if (!bSaidDejaVu && !FaintlyRemembers.IsEmpty())
	{
		if (!LocalName.IsEmpty() && FaintlyRemembers.Contains(LocalName))
		{
			bSaidDejaVu = true;
			SayLocal(Pick({
				TEXT("Have we met? I... no. Sorry. You've just got one of those faces. One of those faces I don't like."),
				TEXT("Huh. Every time you walk in, my neck hurts. Weird, right?"),
				TEXT("I had a dream about you. I don't want to talk about it.") }));
			return;
		}
	}
	if (!HasMoreToSay())
	{
		if (!bLoopWhenExhausted || Script.IsEmpty())
		{
			return;
		}

		NextLineIndex = 0;
	}

	ShowLine(Script[NextLineIndex++]);
}

void ADCCDialogueNPC::TryPlayerInteract(ADCCCharacterBase* Interactor)
{
	// Already mid-line: E skips ahead instead of waiting out the timer, the
	// same convention as any dialogue box with a "press to continue" prompt.
	if (bSpeaking)
	{
		ShowIdleText();
	}

	if (HasMoreToSay() || bLoopWhenExhausted)
	{
		SayNextLine();
	}
	else if (!bSpeaking)
	{
		// A deliberately non-looping NPC that has genuinely run out of lines -
		// still worth a press doing SOMETHING visible (the resting nameplate)
		// rather than E reading as dead. See bLoopWhenExhausted's header comment.
		ShowIdleText();
	}
}

void ADCCDialogueNPC::PlayVoiceFor(const FDCCDialogueLine& Line)
{
	if (UAudioComponent* Previous = CurrentVoice.Get())
	{
		Previous->Stop(); // skipping ahead cuts the old line off
	}
	const FString Path = DCCVoice::FindLine(SpeakerId, Line.LineId);
	if (Path.IsEmpty())
	{
		return;
	}
	UAudioComponent* Voice = DCCVoice::PlayAt(this, Path, GetActorLocation() + FVector(0, 0, 60));
	CurrentVoice = Voice;
	if (Voice && Voice->Sound)
	{
		// Keep the words up for as long as they are being said.
		LineTimeRemaining = FMath::Max(LineTimeRemaining, Voice->Sound->Duration + 0.5f);
	}
}

void ADCCDialogueNPC::ShowLine(const FDCCDialogueLine& Line)
{
	bSpeaking = true;
	LineTimeRemaining = Line.DisplaySeconds > 0.0f ? Line.DisplaySeconds : DefaultLineSeconds;
	PlayVoiceFor(Line);

	CurrentLineText = Line.Text;
	if (Speech)
	{
		// Wrapped to a short block (2026-11-13): a long line as one strip of world
		// text ran wider than a cabin, off screen and into walls.
		TArray<FString> Words;
		Line.Text.ToString().ParseIntoArrayWS(Words);
		FString Wrapped, Row;
		for (const FString& Word : Words)
		{
			if (!Row.IsEmpty() && Row.Len() + 1 + Word.Len() > 34)
			{
				Wrapped += Row + TEXT("\n");
				Row.Reset();
			}
			Row += Row.IsEmpty() ? Word : TEXT(" ") + Word;
		}
		Wrapped += Row;
		// The words themselves go in the subtitle box (DCCHUD, any speaker within 15 m). Over the head, a named NPC shows
		// just the name, lit while talking (2026-12-06, Zoe: world text landing on the signs around it, the Sheriff's
		// greeting over the torch rack). An NPC with no name still shows its words.
		Speech->SetText(DisplayName.IsEmpty() ? FText::FromString(Wrapped) : DisplayName);
		Speech->SetTextRenderColor(SpeechColour.ToFColor(/*bSRGB=*/true));
		Speech->SetVisibility(true);
	}

	if (Mesh && TalkAnimation)
	{
		// Looped for the whole line (2026-11-29: Hiss's talk loop is short); the idle comes back when the line ends.
		Mesh->PlayAnimation(TalkAnimation, /*bLooping=*/true);
	}
}

void ADCCDialogueNPC::ShowIdleText()
{
	if (bSpeaking)
	{
		UE_LOG(LogTemp, Verbose, TEXT("[DCC Npc] %s idle (line left %.1f)"), *GetSpeakerName(), LineTimeRemaining);
	}
	bSpeaking = false;
	CurrentLineText = FText::GetEmpty();

	if (!Speech)
	{
		return;
	}

	if (DisplayName.IsEmpty())
	{
		Speech->SetVisibility(false);
		return;
	}

	// Dimmed, so a resting nameplate is visibly not someone talking to you.
	Speech->SetText(DisplayName);
	Speech->SetTextRenderColor((SpeechColour * 0.55f).ToFColor(/*bSRGB=*/true));
	Speech->SetVisibility(true);

	if (Mesh && IdleAnimation)
	{
		Mesh->PlayAnimation(IdleAnimation, /*bLooping=*/true);
	}
	else if (Mesh && TalkAnimation)
	{
		// No idle clip (Hiss holds his sculpted pose): drop the talk clip so he settles back into it.
		Mesh->Stop();
		Mesh->SetAnimation(nullptr);
		Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	}
}

void ADCCDialogueNPC::HandleTalkOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& Sweep)
{
	// Only someone a person is driving. An ally NPC wandering past should not use
	// up the bartender's script on nobody.
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}

	++ListenerCount;

	if (ListenerCount == 1 && !bSpeaking)
	{
		SayNextLine();
	}
}

void ADCCDialogueNPC::HandleTalkOverlapEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}

	ListenerCount = FMath::Max(0, ListenerCount - 1);
}

void ADCCDialogueNPC::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bDead)
	{
		// A body with no physics asset tips over instead (most of the Forge people have one; Hiss and the props do not).
		if (ToppleAlpha >= 0.0f && ToppleAlpha < 1.0f && Mesh)
		{
			ToppleAlpha = FMath::Min(1.0f, ToppleAlpha + DeltaSeconds * 2.2f);
			const float Ease = ToppleAlpha * ToppleAlpha;
			Mesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 88.0f * Ease));
			Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, -90.0f + 10.0f * Ease));
			Mesh->bPauseAnims = true;
		}
		return;
	}

	if (LineTimeRemaining > 0.0f)
	{
		LineTimeRemaining -= DeltaSeconds;

		if (LineTimeRemaining <= 0.0f)
		{
			if (bSpeaking)
			{
				// Line finished. Drop to the idle nameplate and start the gap - the
				// pause is what stops a monologue reading as a wall of text.
				ShowIdleText();
				LineTimeRemaining = PauseBetweenLinesSeconds;
			}
			else if (ListenerCount > 0)
			{
				// Gap finished and somebody is still standing here listening.
				SayNextLine();
			}
		}
	}
	else if (ListenerCount > 0 && !bSpeaking && HasMoreToSay())
	{
		SayNextLine();
	}

	// Billboarded per machine towards its own viewer.
	//
	// Deliberately NOT GetFirstPlayerController: on a listen server that returns
	// the host, so every remote client's text would turn to face Zoe's camera.
	// GEngine->GetFirstLocalPlayerController resolves per machine, which is the
	// whole point. The nameplates and quest markers have the same bug and are
	// listed in Docs/multiplayer-plan.md as certain-to-be-wrong.
	if (Speech && Speech->IsVisible())
	{
		if (const APlayerController* PC = GEngine
			? GEngine->GetFirstLocalPlayerController(GetWorld())
			: nullptr)
		{
			FVector ViewLocation;
			FRotator ViewRotation;
			PC->GetPlayerViewPoint(ViewLocation, ViewRotation);

			// Forward must point AT the viewer - see the identical fix and comment
			// on ADCCCharacterBase's nameplate billboarding, same bug.
			Speech->SetWorldRotation((ViewLocation - Speech->GetComponentLocation()).Rotation());
		}
	}
}

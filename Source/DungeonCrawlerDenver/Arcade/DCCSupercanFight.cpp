#include "Arcade/DCCSupercanFight.h"

#include "Engine/TextRenderActor.h"

#include "Arcade/DCCArcadeGames.h"
#include "Arcade/DCCAudience.h"
#include "Arcade/DCCBossPanel.h"
#include "Arcade/DCCCosmetics.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCRivalLook.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraSystem.h"
#include "Session/DCCProfile.h"
#include "Skills/DCCSpellBook.h"
#include "Stats/DCCStatsComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// The Safe Room's main hall, from the lobby's origin (ADCCArcadeLobby::BuildLocal: L 5600 with ten games, W 1700, H 900).
	constexpr float HallHalfX = 5600.0f;
	constexpr float HallHalfY = 1700.0f;
	constexpr float HallHeight = 900.0f;
	const TCHAR* CanMesh = TEXT("/Game/DCC/Equipment/Supercan/SM_Supercan/StaticMeshes/SM_Supercan");

	double ServerNow(const UWorld* World)
	{
		const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
		return GS ? GS->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
	}

	UStaticMeshComponent* MakeBatPart(AActor* Owner, const TCHAR* Name, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* Part = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetStaticMesh(Mesh);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCanEverAffectNavigation(false);
		Part->SetCastShadow(true);
		return Part;
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// The Supercan himself

ADCCEnemy_Supercan::ADCCEnemy_Supercan()
{
	DisplayName = NSLOCTEXT("DCC", "SupercanName", "The Supercan");
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(
		TEXT("/Game/DCC/Characters/New/VaughnSupercan/SK_VaughnSupercan_New.SK_VaughnSupercan_New"));
	UseUnifiedMesh(Body.Succeeded() ? Body.Object : nullptr, BodyHeightCm);
	if (USkeletalMeshComponent* Skin = GetMesh())
	{
		// The body is built at 1.8 m; he is 2.25 m.
		Skin->SetRelativeScale3D(FVector(BodyHeightCm / 180.0f));
	}
	if (Stats)
	{
		Stats->Level = 12;
		Stats->AbilityScores.SetScore(EDCCAbility::Strength, 9);
		Stats->AbilityScores.SetScore(EDCCAbility::Constitution, 10);
		Stats->AbilityScores.SetScore(EDCCAbility::Dexterity, 4);
	}
	WeaponDamageDie = 8;
	AttackCooldownSeconds = 1.6f;
	AttackRange = 240.0f;
	AggroRadius = 6000.0f;
	LeashRadius = 9000.0f;
	bUseSkills = false;

	// The bat: a handle and a barrel, in shapes (no bat ships in any pack here). Ash-coloured, held in the right hand.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Shape = Cylinder.Succeeded() ? Cylinder.Object : nullptr;
	BatHandle = MakeBatPart(this, TEXT("BatHandle"), Shape);
	BatBarrel = MakeBatPart(this, TEXT("BatBarrel"), Shape);
	if (USkeletalMeshComponent* Skin = GetMesh())
	{
		BatHandle->SetupAttachment(Skin, TEXT("hand_rSocket"));
		BatBarrel->SetupAttachment(Skin, TEXT("hand_rSocket"));
	}
	// The basic cylinder is 100 cm tall and 100 across, centred. Scale is in the hand's space, which the body's 1.25 also scales.
	BatHandle->SetRelativeLocation(FVector(0.0f, 0.0f, 12.0f));
	BatHandle->SetRelativeScale3D(FVector(0.045f, 0.045f, 0.36f));
	BatBarrel->SetRelativeLocation(FVector(0.0f, 0.0f, 52.0f));
	BatBarrel->SetRelativeScale3D(FVector(0.085f, 0.085f, 0.48f));
}

void ADCCEnemy_Supercan::BeginPlay()
{
	if (USkeletalMeshComponent* Skin = GetMesh())
	{
		// A new body has none of the gear sockets until they are added (sockets are per mesh, not per skeleton).
		DCCRivalLook::EnsureGearSockets(Skin->GetSkeletalMeshAsset());
		BatHandle->AttachToComponent(Skin, FAttachmentTransformRules::KeepRelativeTransform, TEXT("hand_rSocket"));
		BatBarrel->AttachToComponent(Skin, FAttachmentTransformRules::KeepRelativeTransform, TEXT("hand_rSocket"));
	}
	static const FLinearColor Ash(0.62f, 0.42f, 0.22f), Tape(0.08f, 0.08f, 0.09f);
	if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		for (UStaticMeshComponent* Part : { BatHandle.Get(), BatBarrel.Get() })
		{
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, Part);
			Mid->SetVectorParameterValue(TEXT("Color"), Part == BatHandle ? Tape : Ash);
			Part->SetMaterial(0, Mid);
		}
	}
	Super::BeginPlay();
}

void ADCCEnemy_Supercan::OnDamageDealt(ADCCCharacterBase* Target, int32 Damage)
{
	Super::OnDamageDealt(Target, Damage);
	if (Target && HasAuthority())
	{
		// Every hit knocks you back.
		const FVector Away = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		Target->LaunchCharacter(Away * 850.0f + FVector(0.0f, 0.0f, 320.0f), true, true);
	}
}

void ADCCEnemy_Supercan::ChargedSwing()
{
	if (!HasAuthority() || !Stats)
	{
		return;
	}
	Multicast_PlayPowerAttack(nullptr, true);
	const FVector Me = GetActorLocation();
	const FVector Facing = GetActorForwardVector().GetSafeNormal2D();
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
	{
		ADCCCharacterBase* Other = *It;
		if (Other == this || !Other->IsAlive() || !IsHostileTo(Other))
		{
			continue;
		}
		const FVector To = Other->GetActorLocation() - Me;
		if (To.Size2D() > SwingReach || FVector::DotProduct(To.GetSafeNormal2D(), Facing) < 0.0f)
		{
			continue;
		}
		if (Other->Stats)
		{
			Other->Stats->ApplyDamage(FMath::RandRange(18, 30));
		}
		// The home run: across the room.
		Other->LaunchCharacter(To.GetSafeNormal2D() * 2200.0f + FVector(0.0f, 0.0f, 900.0f), true, true);
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// The can and the fight

ADCCSupercanFight::ADCCSupercanFight()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(false);
	SetNetUpdateFrequency(10.0f);
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void ADCCSupercanFight::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCSupercanFight, bCanShown);
	DOREPLIFETIME(ADCCSupercanFight, State);
	DOREPLIFETIME(ADCCSupercanFight, Boss);
	DOREPLIFETIME(ADCCSupercanFight, ChargeEndsAt);
	DOREPLIFETIME(ADCCSupercanFight, Puffs);
}

ADCCSupercanFight* ADCCSupercanFight::Get(const UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<ADCCSupercanFight> It(const_cast<UWorld*>(World)); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

ADCCArcadeLobby* ADCCSupercanFight::FindLobby() const
{
	for (TActorIterator<ADCCArcadeLobby> It(GetWorld()); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

bool ADCCSupercanFight::InHall(const FVector& World) const
{
	const FVector L = World - Origin;
	return FMath::Abs(L.X) < HallHalfX && FMath::Abs(L.Y) < HallHalfY && L.Z > -200.0f && L.Z < HallHeight;
}

bool ADCCSupercanFight::IsDamageOnAt(const FVector& World) const
{
	return State == Fighting && InHall(World);
}

void ADCCSupercanFight::CrawlersInHall(TArray<ADCCCharacterBase*>& Out) const
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		if (Crawler && (Crawler->IsAlive() || Crawler->IsDowned()) && InHall(Crawler->GetActorLocation()))
		{
			Out.Add(Crawler);
		}
	}
}

void ADCCSupercanFight::Build(ADCCArcadeLobby* Lobby)
{
	Origin = Lobby->GetActorLocation();
	const FVector Spot = CanSpot(Origin);
	// A pedestal, the can on it under a spotlight, and its name. Shown only while someone here has earned it.
	const FLinearColor Navy(0.05f, 0.08f, 0.25f), Red(0.8f, 0.08f, 0.1f);
	// Everything built here hides together, a sign's board, frame and posts included: Sign returns only its text, so the
	// empty board stood in the Safe Room while the can was hidden (2026-12-07, Zoe: a blank sign by the casino door).
	const int32 Mark = Lobby->LocalMark();
	Lobby->Block(Spot + FVector(0, 0, 50.0f), FVector(160.0f, 160.0f, 100.0f), Navy);
	Lobby->Block(Spot + FVector(0, 0, 102.0f), FVector(176.0f, 176.0f, 6.0f), Red, 0.0f, false);
	Lobby->Prop(CanMesh, Spot + FVector(0, 0, 105.0f), -90.0f, FVector(0, 0, 90.0f));
	Lobby->Sign(Spot + FVector(0, -100.0f, 290.0f), -90.0f, TEXT("THE SUPERCAN"), FColor(255, 90, 90), 34.0f);
	Lobby->Sign(Spot + FVector(0, -100.0f, 250.0f), -90.0f, TEXT("press E to open"), FColor(200, 210, 255), 16.0f);
	const TArray<TObjectPtr<AActor>>& Built = Lobby->BlockSink ? *Lobby->BlockSink : Lobby->LocalActors;
	for (int32 i = Mark; i < Built.Num(); ++i)
	{
		CanActors.Add(Built[i].Get());
	}
	CanActors.RemoveAll([](const TWeakObjectPtr<AActor>& A) { return !A.IsValid(); });
	bBuilt = true;
	OnRep_Shown();
}

void ADCCSupercanFight::OnRep_Shown()
{
	const bool bShow = bCanShown && State != Fighting;
	for (const TWeakObjectPtr<AActor>& Actor : CanActors)
	{
		if (AActor* A = Actor.Get())
		{
			A->SetActorHiddenInGame(!bShow);
			A->SetActorEnableCollision(bShow);
		}
	}
}

void ADCCSupercanFight::OnRep_Puffs()
{
	if (Boss)
	{
		Puff(Boss->GetActorLocation(), 2.5f);
	}
	else if (bBuilt)
	{
		Puff(CanSpot(Origin) + FVector(0, 0, 150.0f), 2.5f);
	}
}

void ADCCSupercanFight::Puff(const FVector& At, float Scale) const
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, DCCSpellBook::DeathPuffPath()))
	{
		DCCSpellBook::SpawnPuff(this, System, At, Scale, 3.0f, 0.0f);
	}
}

void ADCCSupercanFight::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bBuilt)
	{
		if (ADCCArcadeLobby* Lobby = FindLobby())
		{
			Build(Lobby);
		}
		return;
	}
	if (HasAuthority())
	{
		const double Now = GetWorld()->GetTimeSeconds();
		if (Now >= NextServerTick)
		{
			NextServerTick = Now + 0.1;
			ServerTick();
		}
	}
}

void ADCCSupercanFight::ServerTick()
{
	UWorld* World = GetWorld();
	const double Now = World->GetTimeSeconds();
	TArray<ADCCCharacterBase*> Crawlers;
	CrawlersInHall(Crawlers);

	// Shown while anyone in the Safe Room has earned it. The stat is "Supercan.Won" since 2026-12-07: "Supercan.Earned" was
	// handed out by a false win (the Resinator died of fall damage on spawn), so the old name is simply never read again.
	bool bEarned = false;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (PC && PC->PlayerState && DCCProfile::GetForKey(DCCProfile::KeyFor(PC->PlayerState), TEXT("Supercan"), TEXT("Won")) > 0.0f)
		{
			bEarned = true;
			break;
		}
	}
	if (bEarned != bCanShown)
	{
		bCanShown = bEarned;
		OnRep_Shown();
	}

	if (State == Won && Now - WonAt > 6.0)
	{
		State = Idle;
		OnRep_Shown();
	}
	if (State != Fighting)
	{
		return;
	}

	// Nobody left in the hall: he goes back in the can.
	if (Crawlers.Num() == 0 || !IsValid(Boss))
	{
		EndFight(false);
		return;
	}
	// Nobody in the hall goes down while he is out.
	for (ADCCCharacterBase* Crawler : Crawlers)
	{
		if (Crawler->Stats && !Floored.Contains(Crawler))
		{
			Crawler->Stats->HitPointFloor = 1;
			Floored.Add(Crawler);
		}
	}
	// He stays in the hall.
	if (!InHall(Boss->GetActorLocation()))
	{
		Boss->SetActorLocation(CanSpot(Origin) + FVector(0.0f, -400.0f, 150.0f), false, nullptr, ETeleportType::TeleportPhysics);
	}
	// The win: down to his last hit point.
	if (Boss->Stats && Boss->Stats->CurrentHitPoints <= 1)
	{
		EndFight(true);
		return;
	}
	// The wind-up and the big swing.
	UCharacterMovementComponent* Move = Boss->GetCharacterMovement();
	if (ChargeEndsAt > 0.0f)
	{
		if (ServerNow(World) >= ChargeEndsAt)
		{
			ChargeEndsAt = 0.0f;
			Boss->ChargedSwing();
			++Puffs;
			OnRep_Puffs();
			if (Move)
			{
				Move->MaxWalkSpeed = 420.0f;
			}
			NextChargeAt = Now + FMath::FRandRange(9.0f, 12.0f);
		}
		else if (Move)
		{
			Move->StopMovementImmediately();
		}
	}
	else if (Now >= NextChargeAt)
	{
		ChargeEndsAt = static_cast<float>(ServerNow(World) + WindUpSeconds);
		if (Move)
		{
			Move->StopMovementImmediately();
			Move->MaxWalkSpeed = 0.0f;
		}
	}
}

bool ADCCSupercanFight::CanUse(const ADCCCharacterBase* Who) const
{
	return Who && bBuilt && bCanShown && State == Idle
		&& FVector::Dist2D(Who->GetActorLocation(), CanSpot(Origin)) < 320.0f;
}

void ADCCSupercanFight::Use(ADCCCharacterBase* Who)
{
	if (HasAuthority() && CanUse(Who))
	{
		StartFight(Who);
	}
}

void ADCCSupercanFight::StartFight(ADCCCharacterBase* Who)
{
	UWorld* World = GetWorld();
	TArray<ADCCCharacterBase*> Crawlers;
	CrawlersInHall(Crawlers);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const FVector At = CanSpot(Origin) + FVector(0.0f, -400.0f, 150.0f);
	const FRotator Face = (Who->GetActorLocation() - At).GetSafeNormal2D().Rotation();
	ADCCEnemy_Supercan* Body = World->SpawnActor<ADCCEnemy_Supercan>(ADCCEnemy_Supercan::StaticClass(), At, Face, Params);
	if (!Body)
	{
		return;
	}
	if (!Body->GetController())
	{
		Body->SpawnDefaultController();
	}
	if (Body->Stats)
	{
		// A lot of health (Zoe): about a minute of the whole party hitting him.
		Body->Stats->RefreshDerivedStats(false);
		Body->Stats->MaxHitPoints = FMath::Max(1500, 1000 * Crawlers.Num());
		Body->Stats->CurrentHitPoints = Body->Stats->MaxHitPoints;
		Body->Stats->HitPointFloor = 1;
	}
	Body->CorpseLifeSpan = 0.5f;
	Boss = Body;
	State = Fighting;
	NextChargeAt = World->GetTimeSeconds() + 6.0;
	ChargeEndsAt = 0.0f;
	++Puffs;
	OnRep_Puffs();
	OnRep_Shown();
	for (ADCCCharacterBase* Crawler : Crawlers)
	{
		if (Crawler->Wallet)
		{
			Crawler->Wallet->Tell(TEXT("THE SUPERCAN IS OUT. Get him down to his last hit point. Nobody here can drop below 1 HP."));
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Supercan] fight started by %s, %d crawlers, %d HP"), *Who->GetName(), Crawlers.Num(),
		Body->Stats ? Body->Stats->MaxHitPoints : 0);
}

void ADCCSupercanFight::EndFight(bool bWon)
{
	UWorld* World = GetWorld();
	TArray<ADCCCharacterBase*> Crawlers;
	CrawlersInHall(Crawlers);
	for (const TWeakObjectPtr<ADCCCharacterBase>& Weak : Floored)
	{
		if (ADCCCharacterBase* Crawler = Weak.Get())
		{
			if (Crawler->IsDowned())
			{
				Crawler->ReviveQuietly(1.0f);
			}
			if (Crawler->Stats)
			{
				Crawler->Stats->HitPointFloor = 0;
				Crawler->Stats->Heal(Crawler->Stats->MaxHitPoints);
			}
		}
	}
	Floored.Reset();
	if (IsValid(Boss))
	{
		++Puffs;
		OnRep_Puffs();
		Boss->Destroy();
	}
	Boss = nullptr;
	ChargeEndsAt = 0.0f;
	State = bWon ? Won : Idle;
	WonAt = World->GetTimeSeconds();
	OnRep_Shown();
	if (!bWon)
	{
		UE_LOG(LogTemp, Log, TEXT("[DCC Supercan] fight called off"));
		return;
	}

	// The win. Vaughn's skin, if Vaughn is here and lacks it; the video for everyone when he earns it.
	bool bEarnedSkin = false, bVaughnHere = false;
	for (ADCCCharacterBase* Crawler : Crawlers)
	{
		const APlayerState* PS = Crawler->GetPlayerState();
		bVaughnHere |= PS && PS->GetPlayerName() == TEXT("Vaughn");
		if (Crawler->Wallet && Crawler->Wallet->GrantSkin(DCCCosmetics::SupercanLook))
		{
			bEarnedSkin = true;
		}
		if (Crawler->Stats)
		{
			Crawler->Stats->AddGold(150);
		}
		DCCAudience::Moment(this, Crawler, DCCAudience::EMoment::BossDown);
	}
	for (ADCCCharacterBase* Crawler : Crawlers)
	{
		if (!Crawler->Wallet)
		{
			continue;
		}
		// The video on every win, for everyone (Zoe, 2026-12-07: "I never saw the video after defeating him"); it used to
		// play only when Vaughn earned the cape.
		Crawler->Wallet->Client_PlayMovie(TEXT("Cutscenes/SupercanWin")); // Content/Movies/Cutscenes, staged as plain files
		if (!bEarnedSkin)
		{
			Crawler->Wallet->Tell(bVaughnHere ? TEXT("THE SUPERCAN YIELDS. 150 gold each. Vaughn already wears the cape.")
				: TEXT("THE SUPERCAN YIELDS. 150 gold each. The cape is Vaughn's to win: bring him next time."));
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Supercan] won by %d crawlers; skin %s"), Crawlers.Num(), bEarnedSkin ? TEXT("earned") : TEXT("not earned"));
}

bool ADCCSupercanFight::FillBossPanel(FDCCBossPanel& Out) const
{
	if (State == Idle || (State == Fighting && !Boss))
	{
		return false;
	}
	Out.bActive = true;
	Out.Kicker = TEXT("SAFE ROOM CHALLENGE");
	Out.Name = TEXT("THE SUPERCAN");
	Out.Title = TEXT("He cannot fall. Get him to 1 HP.");
	Out.Level = 12;
	Out.Accent = FLinearColor(0.95f, 0.15f, 0.2f);
	Out.Boss = Boss.Get();
	if (State == Won)
	{
		Out.Fraction = 0.0f;
		Out.Result = 1;
		Out.WonLine = TEXT("HE YIELDS");
		Out.WonKicker = TEXT("SAFE ROOM CHALLENGE");
		Out.WonTitle = TEXT("The Supercan");
		return true;
	}
	if (ChargeEndsAt > 0.0f)
	{
		const float Left = FMath::Max(0.0f, static_cast<float>(ChargeEndsAt - ServerNow(GetWorld())));
		Out.CastLabel = TEXT("WINDING UP: GET OUT OF FRONT OF HIM");
		Out.CastFraction = 1.0f - FMath::Clamp(Left / WindUpSeconds, 0.0f, 1.0f);
		Out.CastColour = FLinearColor(1.0f, 0.3f, 0.2f);
		Out.CastNote = FString::Printf(TEXT("%.1fs"), Left);
	}
	return true;
}

void ADCCSupercanFight::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority())
	{
		for (const TWeakObjectPtr<ADCCCharacterBase>& Weak : Floored)
		{
			if (ADCCCharacterBase* Crawler = Weak.Get(); Crawler && Crawler->Stats)
			{
				Crawler->Stats->HitPointFloor = 0;
			}
		}
		if (EndPlayReason == EEndPlayReason::Destroyed && IsValid(Boss))
		{
			Boss->Destroy();
		}
	}
	Super::EndPlay(EndPlayReason);
}

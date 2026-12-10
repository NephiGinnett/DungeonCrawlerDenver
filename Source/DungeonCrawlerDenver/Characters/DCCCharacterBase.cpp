#include "Characters/DCCCharacterBase.h"
#include "Session/DCCDm.h"
#include "Skills/DCCSkillMilestones.h"
#include "Characters/DCCAllyCharacters.h"
#include "Arcade/DCCFortTiner.h"
#include "Arcade/DCCAudience.h"
#include "Session/DCCIntegrity.h"
#include "Characters/DCCSynthAudio.h"
#include "GameFramework/GameStateBase.h"
#include "Misc/Paths.h"
#include "Sound/SoundAttenuation.h"
#include "Dialogue/DCCVoiceLines.h"
#include "Arcade/DCCShopkeeperNPC.h"
#include "Dialogue/DCCVendorNPC.h"
#include "Characters/DCCReactions.h"
#include "Interfaces/MovementBaseInterface.h"
#include "Items/DCCChestSound.h"
#include "Items/DCCLootContainer.h"
#include "Engine/OverlapResult.h"
#include "Arcade/DCCClimbItems.h"
#include "Arcade/DCCArcade.h"
#include "Arcade/DCCArcadeArena.h"
#include "Arcade/DCCSiegeHooks.h"
#include "Arcade/DCCArcadeGames.h"
#include "Arcade/DCCCasino.h"
#include "Arcade/DCCSummons.h"
#include "Arcade/DCCArcadeHaunt.h"
#include "Arcade/DCCSpray.h"
#include "Arcade/DCCBoombox.h"
#include "Arcade/DCCUnboxingStage.h"
#include "GameFramework/PlayerState.h"
#include "Arcade/DCCCosmetics.h"
#include "Arcade/DCCWalletComponent.h"
#include "Components/SpotLightComponent.h"
#include "Items/DCCInventoryComponent.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Characters/DCCRetargetFix.h"
#include "Animation/AnimClassInterface.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Arcade/DCCWalletComponent.h"

#include "Stats/DCCStatsComponent.h"
#include "Stats/DCCRuleset.h"
#include "Skills/DCCSkillComponent.h"
#include "Combat/DCCGameState.h"
#include "Combat/DCCBossComponent.h"
#include "Characters/DCCEnemyCharacter.h"
#include "Characters/DCCEnemyCharacter_Cave.h"
#include "Characters/DCCEnemyCharacter_Resinator.h"
#include "Favor/DCCFavorComponent.h"
#include "Items/DCCCarryComponent.h"
#include "Items/DCCInventoryComponent.h"
#include "Items/DCCPickup.h"
#include "UI/DCCFloatingText.h"
#include "Characters/DCCFeedback.h"
#include "UI/DCCHUD.h"
#include "Characters/DCCCrawlerDossier.h"
#include "Characters/DCCRivalDeeds.h"
#include "Arcade/DCCRiftLane.h"
#include "Stats/DCCNoDamage.h"
#include "Rooms/DCCClimbPoint.h"
#include "Rooms/DCCCliffLift.h"
#include "Rooms/DCCOathgate.h"
#include "Rooms/DCCExitPortal.h"
#include "Rooms/DCCPortalConsole.h"
#include "Puzzles/DCCPuzzleDoor.h"
#include "Puzzles/DCCComplianceDoor.h"
#include "Puzzles/DCCBreakerSwitch.h"
#include "Puzzles/DCCEscrowLock.h"
#include "Vehicles/DCCRover.h"
#include "Progression/DCCAchievementComponent.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "Characters/DCCAttackStyle.h"
#include "Animation/AnimSequenceBase.h"
#include "Classes/DCCClassComponent.h"
#include "Classes/DCCBasicClasses.h"
#include "Classes/DCCClassPerks.h"
#include "Skills/DCCSpellFx.h"
#include "Skills/DCCSpellBook.h"
#include "Onboarding/DCCOnboardingComponent.h"
#include "Rooms/DCCTaleFloor.h"
#include "Bench/DCCBenchData.h"
#include "Session/DCCSaveSystem.h"
#include "Items/DCCPickup_Equipment.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Quests/DCCQuestComponent.h"
#include "Dialogue/DCCDialogueNPC.h"
#include "Dialogue/DCCDialogueNPC_LiftAttendant.h"
#include "Dialogue/DCCDialogueNPC_RaceBookie.h"
#include "Items/DCCLootBoxStation.h"
#include "Dialogue/DCCVendorNPC.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Components/TextRenderComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Net/UnrealNetwork.h"
#include "UI/DCCEventLogTypes.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/UserWidget.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "UnrealClient.h"
#include "Items/DCCPlayerTradeComponent.h"
#include "Characters/DCCChallengeComponent.h"
#include "Arcade/DCCTraining.h"

FDCCAttackAttempted ADCCCharacterBase::OnAnyAttackAttempted;
FDCCDamageLanded ADCCCharacterBase::OnAnyDamageLanded;

void ADCCCharacterBase::NoteDamageDealtTo(ADCCCharacterBase* Target, int32 Amount, bool bCrit)
{
	if (HasAuthority() && Target && Amount > 0)
	{
		if (TeamId >= 0 && Target->TeamId >= 0 && TeamId != Target->TeamId)
		{
			if (ADCCRiftLane* Lane = ADCCRiftLane::Active(GetWorld()))
			{
				Lane->NoteHit(this, Target); // a player hitting a player provokes the other team's minions and towers
			}
		}
		OnAnyDamageLanded.Broadcast(this, Target, Amount);
		Target->Multicast_DamageNumber(Amount, this, bCrit);
	}
}

ADCCCharacterBase::ADCCCharacterBase()
{
	// Ticks for locomotion animation selection. Cheap - a velocity check and a
	// comparison - and it has to run on clients too, so it cannot live in the
	// server-only enemy AI tick.
	PrimaryActorTick.bCanEverTick = true;

	// Ctrl crouches on the ground. The movement component refuses until this is set.
	if (UCharacterMovementComponent* CrouchMove = GetCharacterMovement())
	{
		CrouchMove->GetNavAgentPropertiesRef().bCanCrouch = true;
		CrouchMove->SetCrouchedHalfHeight(54.0f);
		CrouchMove->MaxWalkSpeedCrouched = 180.0f;
	}

	// Everything mechanical about a character has to exist on the server and
	// reach clients by replication, so the actor itself must replicate.
	bReplicates = true;
	SetReplicateMovement(true);

	// The stock "Pawn" collision profile only overrides Visibility to Ignore
	// (checked directly against Engine/Config/BaseEngine.ini - nothing in this
	// project's own config touches it either) - every other channel, Camera
	// included, falls back to Pawn's default response, which is Block. The
	// third-person spring arm's collision probe traces on the Camera channel,
	// so without this, standing close to ANY other character (an ally, an
	// enemy, a cluster of tutorial dummies) pins the camera against - or
	// inside - whichever capsule the trace hits first. This is the actual
	// cause of "the camera is jammed against an NPC and won't pull back" -
	// not anything specific to one NPC's mesh being oversized. Every
	// character sharing this base class now ignores camera collision, which
	// is the standard fix in third-person UE games generally: the boom
	// should only ever collide with the environment, never with a pawn.
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

		// The stock "Pawn" profile's own Visibility:Ignore (see the comment
		// above - this was already known and documented right here, just
		// never connected to this) is the actual, whole reason a living
		// character could never be interacted with. SweepForInteractionCandidate
		// sweeps on ECC_Visibility, matching the fist-bump and loot sweeps -
		// and CharacterMesh, the stock skeletal-mesh profile, ALSO ignores
		// Visibility by the same engine default (checked against
		// BaseEngine.ini directly: Pawn and CharacterMesh both list only
		// Visibility, plus Pawn/Vehicle for CharacterMesh, as overrides).
		// So neither the capsule nor the mesh of a living character has ever
		// blocked that channel - every "can't interact with allies" report
		// this project has chased with bIsAlly/CDO theories had nothing to do
		// with either of those; the sweep was never capable of hitting a
		// living character's collision at all, full stop. Corpses only ever
		// worked because ApplyCollapsedBody explicitly flips the ragdolled
		// mesh's Visibility response to Block (see that function) - nothing
		// upstream of a corpse's collision, in either direction, was ever
		// hit-testable. Blocking Visibility on the capsule here is the
		// minimal fix: it leaves CharacterMesh's own Visibility:Ignore alone
		// (whatever that was for), leaves Camera:Ignore above alone, and
		// gives every sweep that already assumed "a living character's
		// capsule blocks Visibility" - assumed in writing, per the comment
		// on SweepForInteractionCandidate, and never actually true until this
		// line - something to actually hit.
		Capsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}

	Stats = CreateDefaultSubobject<UDCCStatsComponent>(TEXT("Stats"));
	Skills = CreateDefaultSubobject<UDCCSkillComponent>(TEXT("Skills"));
	Favor = CreateDefaultSubobject<UDCCFavorComponent>(TEXT("Favor"));
	Carry = CreateDefaultSubobject<UDCCCarryComponent>(TEXT("Carry"));
	Inventory = CreateDefaultSubobject<UDCCInventoryComponent>(TEXT("Inventory"));
	Achievements = CreateDefaultSubobject<UDCCAchievementComponent>(TEXT("Achievements"));
	Equipment = CreateDefaultSubobject<UDCCEquipmentComponent>(TEXT("Equipment"));
	Class = CreateDefaultSubobject<UDCCClassComponent>(TEXT("Class"));
	Onboarding = CreateDefaultSubobject<UDCCOnboardingComponent>(TEXT("Onboarding"));
	Wallet = CreateDefaultSubobject<UDCCWalletComponent>(TEXT("Wallet"));
	// Player-to-player trade (2026-12-05). No member: found with UDCCPlayerTradeComponent::Of.
	CreateDefaultSubobject<UDCCPlayerTradeComponent>(TEXT("PlayerTrade"));
	// Duels and Look Away against another player (2026-12-05). No member: found with UDCCChallengeComponent::Of.
	CreateDefaultSubobject<UDCCChallengeComponent>(TEXT("Challenge"));

	Nameplate = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Nameplate"));
	Nameplate->SetupAttachment(RootComponent);
	Nameplate->SetRelativeLocation(FVector(0.0f, 0.0f, 110.0f));
	Nameplate->SetHorizontalAlignment(EHTA_Center);
	Nameplate->SetVerticalAlignment(EVRTA_TextCenter);
	Nameplate->SetWorldSize(22.0f);
	Nameplate->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Movable for the same reason the damage tickers are: a Static text component
	// ignores runtime transform changes, so it would stay at the origin and never
	// follow the head.
	Nameplate->SetMobility(EComponentMobility::Movable);

	// Unlit, so an ally standing in a dark cave is still readable - the nameplate
	// is UI that happens to live in the world, and UI does not take shadows.
	Nameplate->SetTextRenderColor(FColor::White);
	Nameplate->bHiddenInGame = false;

	SelfieCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("SelfieCamera"));
	SelfieCamera->SetupAttachment(RootComponent);
	SelfieCamera->SetRelativeLocation(SelfieCameraOffset);
	SelfieCamera->SetRelativeRotation(SelfieCameraRotation);

	// Off until Selfie Mode actually opens - see ToggleSelfieMode. An always-on
	// second camera would fight whatever the character Blueprint's own rig is
	// doing every frame for no reason.
	//
	// SetActive(false) alone does NOT stick here: UCameraComponent's own base
	// constructor (Engine/Private/Camera/CameraComponent.cpp) sets
	// bAutoActivate = true unconditionally, and that runs BEFORE this
	// constructor body. Component registration re-activates anything with
	// bAutoActivate still true regardless of what SetActive was called with
	// during construction, so without this line SelfieCamera came back on at
	// spawn - sitting active right alongside the character Blueprint's own
	// FollowCamera, with nothing to say which one the pawn's camera
	// resolution should actually use. Since SelfieCamera is attached directly
	// to the capsule facing back at the character, winning that race read as
	// spawning already in a "selfie" framing despite bInSelfieMode being
	// false - not stuck in Selfie Mode, just looking through the wrong
	// camera. EnterSelfieMode/ExitSelfieMode's own explicit SetActive calls
	// happen to fix it in passing, which is why toggling C twice "repairs" it.
	SelfieCamera->bAutoActivate = false;
	SelfieCamera->SetActive(false);
}

void ADCCCharacterBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ADCCCharacterBase, QuickSlots, COND_OwnerOnly);

	DOREPLIFETIME(ADCCCharacterBase, ActiveClimbPoint);
	DOREPLIFETIME(ADCCCharacterBase, bRecordingFootage);
	DOREPLIFETIME(ADCCCharacterBase, DisplayName);
	DOREPLIFETIME(ADCCCharacterBase, bDumpedBody);
	DOREPLIFETIME(ADCCCharacterBase, TeamId);
	DOREPLIFETIME(ADCCCharacterBase, bPoseClimbing);
	DOREPLIFETIME(ADCCCharacterBase, SlideAt);
	DOREPLIFETIME(ADCCCharacterBase, bIsSprinting);
	DOREPLIFETIME(ADCCCharacterBase, bIsBlocking);
	DOREPLIFETIME(ADCCCharacterBase, bBurning);
	DOREPLIFETIME(ADCCCharacterBase, bIsMounted);
	DOREPLIFETIME(ADCCCharacterBase, bIsCasting);
	DOREPLIFETIME(ADCCCharacterBase, bBefriended);
	DOREPLIFETIME(ADCCCharacterBase, CheatStrikes);
	DOREPLIFETIME(ADCCCharacterBase, LinePlace);
	DOREPLIFETIME(ADCCCharacterBase, CurrentRoomDisplayName);
	DOREPLIFETIME(ADCCCharacterBase, bInSafeRoom);
	DOREPLIFETIME(ADCCCharacterBase, bIsDowned);
	DOREPLIFETIME(ADCCCharacterBase, bAwaitingOtherCrawlers);
	DOREPLIFETIME(ADCCCharacterBase, DeathSaveSuccesses);
	DOREPLIFETIME(ADCCCharacterBase, DeathSaveFailures);
	DOREPLIFETIME(ADCCCharacterBase, RescuedBy);
	DOREPLIFETIME(ADCCCharacterBase, RescueEndsAt);
	DOREPLIFETIME(ADCCCharacterBase, bHasLoot);
	DOREPLIFETIME(ADCCCharacterBase, PendingLoot);
	DOREPLIFETIME(ADCCCharacterBase, bHasDied);
	DOREPLIFETIME(ADCCCharacterBase, bGearFlying);
	DOREPLIFETIME(ADCCCharacterBase, bHasSentFinalMessage);
}

void ADCCCharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// A person is behind this one now, so the ruleset's toughness cushion applies.
	// Checked against the controller rather than an authored flag because the same
	// Blueprint is an AI ally today and a player's crawler the moment they join.
	if (Stats && Cast<APlayerController>(NewController))
	{
		Stats->SetIsPlayerCharacter(true);

		// Lessons the class has already earned. Safe to repeat: a known skill is left alone.
		DCCBasicClasses::ApplyLearned(this);
		// Every crawler has Athletics (Session/DCCSaveSystem grants it after a load too). Known: left alone.
		if (Skills)
		{
			Skills->GrantSkill(FName(TEXT("Athletics")), 1);
		}

		// dcc.AutoQuickPlay 1: skip the bedroom and drop straight onto floor 1.
		ADCCTaleFloor::ScheduleQuickPlay(this);
	}

	RefreshNameplate();
}

void ADCCCharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Destroyed, travelling, or the game closing: keep this crawler's progress.
	// Only the pawn that loaded the save may write it (see DCCSave::Save).
	if (HasAuthority())
	{
		DCCSave::Save(this);
	}
	Super::EndPlay(EndPlayReason);
}

namespace DCCBenchNet
{
	TMap<FString, FString>& ByPlayer()
	{
		// One process, the whole party. Map travel keeps it, so a nudge shared
		// in the Den is still on the bodies when the next level loads.
		static TMap<FString, FString> Map;
		return Map;
	}

	FString Who(const ADCCCharacterBase* Crawler)
	{
		if (const APlayerState* State = Crawler ? Crawler->GetPlayerState() : nullptr)
		{
			if (!State->GetPlayerName().IsEmpty())
			{
				return State->GetPlayerName();
			}
		}
		return Crawler ? Crawler->GetName() : FString();
	}

	void RefreshBodies(UWorld* World)
	{
		if (!World)
		{
			return;
		}
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			if (USkeletalMeshComponent* Body = It->GetMesh())
			{
				DCCBench::ApplySockets(Body->GetSkeletalMeshAsset());
			}
			if (It->Equipment)
			{
				It->Equipment->RefreshAttachments();
			}
		}
	}

	void Broadcast(ADCCCharacterBase* Source, const FString& Json)
	{
		UWorld* World = Source ? Source->GetWorld() : nullptr;
		if (!World)
		{
			return;
		}
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			if (*It != Source && It->IsPlayerControlled())
			{
				It->Client_ApplyBench(Json);
			}
		}
	}

	void Accept(ADCCCharacterBase* Source, const FString& Json)
	{
		if (!Source || Json.IsEmpty() || Json.Len() > 100000)
		{
			return;
		}
		if (!DCCBench::MergeOverridesJson(Json))
		{
			UE_LOG(LogTemp, Warning, TEXT("[DCC Bench] %s sent pose data that did not parse."), *Who(Source));
			return;
		}
		const FString Name = Who(Source);
		FString& Previous = ByPlayer().FindOrAdd(Name);
		if (Previous == Json)
		{
			return;
		}
		Previous = Json;
		UE_LOG(LogTemp, Log, TEXT("[DCC Bench] %s shared pose nudges (%d bytes) with the party."), *Name, Json.Len());
		RefreshBodies(Source->GetWorld());
		Broadcast(Source, Json);
	}

	void PushStoredTo(ADCCCharacterBase* To)
	{
		if (!To || !To->HasAuthority())
		{
			return;
		}
		for (const TPair<FString, FString>& Pair : ByPlayer())
		{
			if (!Pair.Value.IsEmpty())
			{
				To->Client_ApplyBench(Pair.Value);
			}
		}
	}
}

void ADCCCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority() && Stats)
	{
		Stats->OnLevelUp.AddUniqueDynamic(this, &ADCCCharacterBase::HandleLevelUp);
	}

	// Characters spawned straight from a C++ class (the dungeon's and the gate's enemies) never had a Blueprint set
	// their body up, so they stood in a T-pose a metre off the floor (found 2026-11-15). Two fixes, only where nothing
	// else has decided: no anim Blueprint but clips assigned means play the clips (single-node mode, which
	// UpdateLocomotionAnimation drives), and a body left at the capsule's centre goes down to the capsule's feet.
	if (USkeletalMeshComponent* Body = GetMesh())
	{
		if (Body->GetSkeletalMeshAsset() && Body->GetAnimationMode() == EAnimationMode::AnimationBlueprint && !Body->GetAnimClass()
			&& (IdleAnimation || WalkAnimation || RunAnimation))
		{
			Body->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		}
		if (Body->GetSkeletalMeshAsset() && Body->GetRelativeLocation().IsNearlyZero() && GetCapsuleComponent())
		{
			Body->SetRelativeLocation(FVector(0.0f, 0.0f, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
		}
	}

	// Shared clips must not stretch this body to another crawler's bone lengths.
	DCCRetarget::EnsureForMesh(GetMesh());

	// Gear bench bone nudges (F3) apply on top of every animation, every frame.
	DCCBench::BindBoneNudges(GetMesh());

	if (UAnimationAsset* Wave = DCCAttackStyle::WaveClip())
	{
		if (!EmoteAnimations.Contains(Wave))
		{
			EmoteAnimations.Add(Wave);
		}
	}

	// Captured before anything can ragdoll. Reviving reattaches the mesh to the
	// capsule and needs the offset it had at rest - read it back after a ragdoll
	// and you get wherever physics dumped the body, which stands the revived
	// crawler up embedded in the floor.
	if (const USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshRestTransform = MeshComponent->GetRelativeTransform();
	}

	if (Stats)
	{
		// Bound on every machine: the server reaches this through ApplyDamage,
		// clients through OnRep. Both sides want the cosmetic death.
		Stats->OnDied.AddDynamic(this, &ADCCCharacterBase::HandleDied);

		Stats->OnHealthChanged.AddDynamic(this, &ADCCCharacterBase::HandleHealthChangedForTicker);
	}

	// Applied on every machine rather than replicated: MaxWalkSpeed is an input to
	// client-side movement prediction, so each machine deriving the same value
	// from the already-replicated ability scores keeps prediction in agreement.
	ApplyDerivedMovementSpeed();

	RefreshNameplate();
	// And again once a second (2026-12-07, Zoe's screenshot: "VaughnPC-48FAA63F4E8 / ALLY"). A guest arrives under their
	// computer's online name and the host renames them to their crawler a moment later; nothing redrew the plate after
	// that rename, so it kept the computer's name. Cheap: the text is only set when it changed.
	if (GetNetMode() != NM_DedicatedServer)
	{
		FTimerHandle NameplateTimer;
		GetWorldTimerManager().SetTimer(NameplateTimer, this, &ADCCCharacterBase::RefreshNameplate, 1.0f, true, 1.0f);
	}

	// A fall starts where you were born, not at Z = 0 (2026-12-07). The Junction's cavern is ~55 m below zero, and the
	// peak tracker keeps the HIGHER of the old peak and where you are while falling, so anything spawned there a little
	// over the floor "fell" from 0: the Resinator and its golems took 55-58 m on touching down and the fight was won
	// 0.4 s after it began (and handed out the Supercan). Two seconds of grace covers the drop from the spawn point.
	ForgetFall(2.0);

	// A friend's pose-bench file lives on their machine. Once this pawn is in a
	// session, send that difference to the host, and send everyone else's
	// differences to a crawler who just arrived.
	if (IsPlayerControlled())
	{
		TWeakObjectPtr<ADCCCharacterBase> Self(this);
		FTimerHandle BenchShareTimer;
		GetWorldTimerManager().SetTimer(BenchShareTimer, [Self]()
		{
			ADCCCharacterBase* Crawler = Self.Get();
			if (!Crawler || !Crawler->IsPlayerControlled())
			{
				return;
			}
			if (Crawler->IsLocallyControlled())
			{
				Crawler->ShareBenchWithParty();
			}
			else if (Crawler->HasAuthority())
			{
				DCCBenchNet::PushStoredTo(Crawler);
			}
		}, 1.5f, false);
	}

	// The local player never needs to read their own nameplate, and it sits
	// directly in front of a third-person camera.
	if (Nameplate && IsLocallyControlled() && Cast<APlayerController>(GetController()))
	{
		Nameplate->SetVisibility(false);
	}
}

void ADCCCharacterBase::HandleHealthChangedForTicker(UDCCStatsComponent* InStats, int32 NewHitPoints, int32 Delta)
{
	if (Delta == 0)
	{
		return;
	}
	DCCFeedback::HealthChanged(this, Delta); // a thud and a burst, or a chime and a sparkle (Characters/DCCFeedback)

	// Spawned at head height rather than the actor origin, which sits at the feet
	// on a Character - a number appearing at the ankles reads as belonging to the
	// floor rather than to the character.
	const float HalfHeight = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
	const FVector SpawnLocation = GetActorLocation() + FVector(0.0f, 0.0f, HalfHeight + 30.0f);

	if (Delta < 0)
	{
		ADCCFloatingText::SpawnDamage(this, SpawnLocation, -Delta, IsCrawler(), nullptr);
		return;
	}
	ADCCFloatingText::Spawn(this, SpawnLocation, Delta, IsCrawler());
}

static void ShowLocalNoticeIfMine(ADCCCharacterBase* Who, const TCHAR* Text)
{
	if (Who && Who->IsLocallyControlled())
	{
		Who->ShowLocalNotice(FText::FromString(Text));
	}
}

void ADCCCharacterBase::ShowHotMicProp(float Seconds)
{
	USkeletalMeshComponent* Body = GetMesh();
	UWorld* World = GetWorld();
	if (!Body || !World)
	{
		return;
	}
	if (!HotMicProp)
	{
		UStaticMesh* Mic = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Beach_house/Meshes/Smalle_props/SM_mic.SM_mic"));
		if (!Mic)
		{
			return;
		}
		const FName Hand = Body->DoesSocketExist(TEXT("hand_rSocket")) ? FName(TEXT("hand_rSocket")) : NAME_None;
		HotMicProp = NewObject<UStaticMeshComponent>(this);
		HotMicProp->SetStaticMesh(Mic);
		HotMicProp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		HotMicProp->SetupAttachment(Body, Hand);
		HotMicProp->RegisterComponent();
		const float Size = FMath::Max(1.0f, Mic->GetBounds().BoxExtent.GetMax() * 2.0f);
		HotMicProp->SetRelativeScale3D(FVector(24.0f / Size)); // a hand mic, about 24 cm
		HotMicGlow = NewObject<UPointLightComponent>(this);
		HotMicGlow->SetupAttachment(HotMicProp);
		HotMicGlow->SetLightColor(FLinearColor(1.0f, 0.08f, 0.05f));
		HotMicGlow->SetIntensity(2500.0f);
		HotMicGlow->SetAttenuationRadius(260.0f);
		HotMicGlow->SetCastShadows(false);
		HotMicGlow->RegisterComponent();
	}
	HotMicProp->SetVisibility(true, true);
	TWeakObjectPtr<ADCCCharacterBase> Weak(this);
	World->GetTimerManager().SetTimer(HotMicPropTimer, FTimerDelegate::CreateLambda([Weak]()
	{
		if (ADCCCharacterBase* Self = Weak.Get())
		{
			if (Self->HotMicProp) { Self->HotMicProp->SetVisibility(false, true); }
		}
	}), FMath::Max(0.1f, Seconds), false);
}

void ADCCCharacterBase::Multicast_HotMic_Implementation(bool bFired)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const FVector Mouth = GetActorLocation() + FVector(0, 0, 70);
	static USoundAttenuation* Att = DCCSynth::Falloff(900.0f, 3500.0f);
	UE_LOG(LogTemp, Log, TEXT("[DCC HotMic] %s %s"), *GetName(), bFired ? TEXT("fired: amplified spell") : TEXT("went live"));
	if (!bFired)
	{
		// Going live: a short rising feedback whine.
		static TArray<int16> Whine;
		if (Whine.IsEmpty())
		{
			const int32 Rate = 22050;
			Whine.SetNumUninitialized(int32(0.7f * Rate));
			float Phase = 0.0f;
			for (int32 i = 0; i < Whine.Num(); ++i)
			{
				const float T = float(i) / Rate;
				Phase += 2.0f * PI * (1800.0f + 1600.0f * T) / Rate;
				const float Env = FMath::Min(1.0f, T / 0.05f) * FMath::Clamp((0.7f - T) / 0.15f, 0.0f, 1.0f);
				Whine[i] = int16(FMath::Sin(Phase) * Env * 9000.0f);
			}
		}
		DCCSynth::PlayPcm(World, Whine, 22050, &Mouth, 0.7f, 1.0f, Att);
		ShowHotMicProp(8.0f);
		ShowLocalNoticeIfMine(this, TEXT("ON AIR. Your next spell is amplified."));
		return;
	}
	ShowHotMicProp(1.5f); // held up for the shout, then put away
	// The amplified spell: the holder's own clip, from Voice Drop, or an air horn.
	const FString Name = GetPlayerState() ? GetPlayerState()->GetPlayerName() : FString();
	const FString Candidates[] = {
		FPaths::Combine(FPaths::ProjectDir(), TEXT("SourceArt/Voice/NPC/_Clips"), Name + TEXT(".wav")),
		FPaths::Combine(FPaths::ProjectDir(), TEXT("Voice/NPC/_Clips"), Name + TEXT(".wav")),
	};
	for (const FString& Path : Candidates)
	{
		if (FPaths::FileExists(Path) && DCCVoice::PlayAt(this, Path, Mouth, 1.2f))
		{
			UE_LOG(LogTemp, Log, TEXT("[DCC HotMic] played clip %s"), *Path);
			return;
		}
	}
	static TArray<int16> Horn;
	if (Horn.IsEmpty())
	{
		const int32 Rate = 22050;
		Horn.SetNumUninitialized(int32(1.2f * Rate));
		for (int32 i = 0; i < Horn.Num(); ++i)
		{
			const float T = float(i) / Rate;
			const float Blast = (T < 0.32f || (T > 0.42f && T < 1.15f)) ? 1.0f : 0.0f;
			float V = 0.0f;
			for (int32 h = 1; h <= 6; ++h)
			{
				V += FMath::Sign(FMath::Sin(2.0f * PI * 466.0f * h * T)) / h;
			}
			Horn[i] = int16(FMath::Clamp(V * 0.35f * Blast, -1.0f, 1.0f) * 20000.0f);
		}
	}
	DCCSynth::PlayPcm(World, Horn, 22050, &Mouth, 1.0f, 1.0f, Att);
}

void ADCCCharacterBase::Multicast_DamageNumber_Implementation(int32 Amount, ADCCCharacterBase* Dealer, bool bCrit)
{
	const float HalfHeight = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
	ADCCFloatingText::SpawnDamage(this, GetActorLocation() + FVector(0.0f, 0.0f, HalfHeight + 30.0f), Amount, IsCrawler(), Dealer, bCrit);
}

void ADCCCharacterBase::SetMovementSpeedOverride(float NewSpeed)
{
	const float Clamped = FMath::Max(0.0f, NewSpeed);
	if (FMath::IsNearlyEqual(MovementSpeedOverride, Clamped))
	{
		return;
	}

	MovementSpeedOverride = Clamped;

	// Re-derived immediately rather than waiting for the next Tick, so the change
	// is visible on the frame it was asked for.
	ApplyDerivedMovementSpeed();
}

void ADCCCharacterBase::SetClassMoveSpeedBonus(float NewBonus)
{
	ClassMoveSpeedBonus = NewBonus;
	ApplyDerivedMovementSpeed();
}

void ADCCCharacterBase::ApplyDerivedMovementSpeed()
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!Movement || !Stats)
	{
		return;
	}

	UDCCRuleset* Ruleset = Stats->GetRuleset();
	if (!Ruleset)
	{
		return;
	}

	float Speed = BaseWalkSpeed * Ruleset->GetMoveSpeedMultiplier(Stats->GetEnhanced());

	if (bIsSprinting)
	{
		Speed *= Ruleset->GetSprintSpeedMultiplier(Stats->GetEnhanced());
	}

	// A flat Class-benefit add, not another multiplier - "+5ft Move" means
	// five feet, not five feet times whatever else is already in play.
	Speed += ClassMoveSpeedBonus;

	// Behind a raised shield you shuffle (2026-12-06).
	if (bIsBlocking)
	{
		Speed *= 0.45f;
	}

	// Same shape as the always-on Class bonus above, but conditional on
	// actually being mounted - re-reads the Class each call rather than
	// caching, since toggling is rare and this keeps GrantsMount as the one
	// source of truth instead of a second field that could drift from it.
	if (bIsMounted && Class)
	{
		float MountBonus = 0.0f;
		FText MountLabel;
		if (Class->GetMountBenefit(MountBonus, MountLabel))
		{
			Speed += MountBonus;
		}
	}

	// Applied before the casting clamp so a rooted caster is still rooted, and
	// after the sprint multiplier so an escorting ally cannot sprint by accident.
	if (MovementSpeedOverride > 0.0f)
	{
		Speed = FMath::Min(Speed, MovementSpeedOverride);
	}

	// Routed through the same funnel as sprint rather than poking MaxWalkSpeed
	// from the skill component, so the two can never disagree about who set the
	// speed last. A sprint multiplier applied to zero is still zero.
	if (bIsCasting)
	{
		Speed = 0.0f;
	}

	if (Wallet && Wallet->WornIn(DCCCosmetics::Aura) == FName(TEXT("SponsorOrbs")))
	{
		Speed *= 1.10f;
	}

	Movement->MaxWalkSpeed = Speed;
}

void ADCCCharacterBase::BeginCastLock(float Seconds)
{
	if (!HasAuthority() || Seconds <= 0.0f)
	{
		return;
	}

	bIsCasting = true;
	ApplyDerivedMovementSpeed();

	// Velocity is killed outright as well as capped: MaxWalkSpeed bounds new
	// input, but a character already sliding keeps its momentum otherwise, and a
	// caster drifting through their own cast reads as a bug.
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
	}

	// Re-arming replaces the pending timer rather than stacking, so a second cast
	// mid-cast extends the root instead of ending it early.
	GetWorldTimerManager().ClearTimer(CastLockTimer);
	GetWorldTimerManager().SetTimer(CastLockTimer, this,
		&ADCCCharacterBase::EndCastLock, Seconds, false);
}

void ADCCCharacterBase::EndCastLock()
{
	if (!HasAuthority())
	{
		return;
	}

	bIsCasting = false;
	ApplyDerivedMovementSpeed();
}

void ADCCCharacterBase::OnRep_Casting()
{
	ApplyDerivedMovementSpeed();
}


void ADCCCharacterBase::AttemptPickupOrDrop()
{
	if (Carry)
	{
		Carry->TryPickupOrDrop();
	}
}

void ADCCCharacterBase::AttemptThrow()
{
	if (bHasDied)
	{
		return;
	}

	if (Carry)
	{
		Carry->TryThrow();
	}
}

void ADCCCharacterBase::AttemptStow()
{
	if (bHasDied)
	{
		return;
	}

	if (HasAuthority())
	{
		Server_StowCarried_Implementation();
		return;
	}

	Server_StowCarried();
}

void ADCCCharacterBase::Server_EquipCarried_Implementation()
{
	ADCCPickup* Held = Carry ? Carry->CarriedPickup.Get() : nullptr;
	if (!Held || !Inventory || Held->EquipmentItemId.IsNone())
	{
		return;
	}
	const FName Id = Held->EquipmentItemId;
	Server_StowCarried_Implementation();
	for (int32 i = Inventory->Items.Num() - 1; i >= 0; --i)
	{
		if (Inventory->Items[i].EquipmentItemId == Id)
		{
			Inventory->EquipItem(i);
			return;
		}
	}
}

void ADCCCharacterBase::Server_DropCarried_Implementation()
{
	if (ADCCPickup* Held = Carry ? Carry->ReleaseCarried() : nullptr)
	{
		Held->OnDropped();
	}
}

void ADCCCharacterBase::Server_StowCarried_Implementation()
{
	if (!Carry || !Inventory)
	{
		return;
	}

	// Clears the hand and detaches before the inventory destroys the actor, so
	// the carry component is never left pointing at a destroyed pickup.
	ADCCPickup* Held = Carry->ReleaseCarried();
	if (!Held)
	{
		return;
	}

	if (!Inventory->StowPickup(Held))
	{
		// Full. ReleaseCarried deliberately skipped the physics restore, so it has
		// to happen here or the item hangs in mid-air with no collision - visibly
		// broken, and worse than simply refusing the stow.
		Held->OnDropped();

		UE_LOG(LogTemp, Log, TEXT("DCCCharacterBase: inventory full, %s dropped instead."),
			*GetNameSafe(Held));
	}
}

void ADCCCharacterBase::DCCEmptyStowedRemains(int32 Index)
{
	if (HasAuthority())
	{
		Server_EmptyStowedRemains_Implementation(Index);
	}
	else
	{
		Server_EmptyStowedRemains(Index);
	}
}

void ADCCCharacterBase::Server_EmptyStowedRemains_Implementation(int32 Index)
{
	if (Inventory)
	{
		Inventory->LootAllFromStowed(Index, GetActorLocation());
	}
}

bool ADCCCharacterBase::IsMyAllyInReach(const ADCCCharacterBase* Ally) const
{
	const ADCCSummonedAlly* Summoned = Cast<ADCCSummonedAlly>(Ally);
	const APlayerState* Me = GetPlayerState();
	return Summoned && Me && Summoned->IsAlive() && Summoned->SummonerName.Equals(Me->GetPlayerName(), ESearchCase::IgnoreCase)
		&& FVector::Dist(Summoned->GetActorLocation(), GetActorLocation()) <= 800.0f;
}

namespace
{
	/** A nameplate's first line: rivals carry a tagline under their name. */
	FString FirstLineOf(const FString& Text)
	{
		int32 Cut = INDEX_NONE;
		return Text.FindChar(TEXT('\n'), Cut) && Cut > 0 ? Text.Left(Cut) : Text;
	}
}

namespace
{
	/** Equip and Unequip put a replaced piece in the wearer's own bag. For an ally, move it on to the player's. */
	void MoveFromAllyBag(ADCCCharacterBase* Ally, ADCCCharacterBase* To, FName ItemId)
	{
		if (ItemId.IsNone() || !Ally || !To || !To->Inventory)
		{
			return;
		}
		if (UDCCInventoryComponent* Bag = Ally->Inventory)
		{
			for (int32 i = Bag->Items.Num() - 1; i >= 0; --i)
			{
				if (Bag->Items[i].EquipmentItemId == ItemId)
				{
					Bag->Items.RemoveAt(i);
					To->Inventory->AddGearRecord(ItemId);
					return;
				}
			}
		}
		// Not in its bag: it spilled to the ground beside the ally, where it can be picked up.
	}
}

void ADCCCharacterBase::Server_GiveToAlly_Implementation(ADCCCharacterBase* Ally, int32 BagIndex)
{
	if (!Inventory || !IsMyAllyInReach(Ally) || !Ally->Equipment || !Inventory->Items.IsValidIndex(BagIndex))
	{
		return;
	}
	const FName Id = Inventory->Items[BagIndex].EquipmentItemId;
	FDCCEquipmentDef Def;
	if (Id.IsNone() || !Ally->Equipment->FindItem(Id, Def))
	{
		return;
	}
	const FName Was = Ally->Equipment->GetEquippedId(Def.Slot);
	if (!Ally->Equipment->Equip(Id))
	{
		return; // a cursed piece holds the slot: nothing changes hands
	}
	Inventory->Items.RemoveAt(BagIndex);
	Inventory->OnInventoryChanged.Broadcast(Inventory);
	MoveFromAllyBag(Ally, this, Was);
	FString AllyName = Ally->DisplayName.ToString();
	int32 LineEnd = INDEX_NONE;
	if (AllyName.FindChar(TEXT('\n'), LineEnd))
	{
		AllyName.LeftInline(LineEnd); // the name, not the class line under it
	}
	ShowLocalNotice(FText::Format(NSLOCTEXT("DCC", "GaveAlly", "{0} is wearing {1} now."), FText::FromString(AllyName), Def.DisplayName));
}

void ADCCCharacterBase::Server_TakeFromAlly_Implementation(ADCCCharacterBase* Ally, uint8 Slot)
{
	if (!Inventory || !IsMyAllyInReach(Ally) || !Ally->Equipment || Slot >= uint8(EDCCEquipmentSlot::MAX))
	{
		return;
	}
	const FName Id = Ally->Equipment->GetEquippedId(EDCCEquipmentSlot(Slot));
	if (Id.IsNone() || !Ally->Equipment->Unequip(EDCCEquipmentSlot(Slot)))
	{
		return;
	}
	MoveFromAllyBag(Ally, this, Id);
}

void ADCCCharacterBase::DCCDropItem(int32 Index, FName ItemId)
{
	if (HasAuthority())
	{
		Server_DropInventoryItem_Implementation(Index, ItemId);
	}
	else
	{
		Server_DropInventoryItem(Index, ItemId);
	}
}

void ADCCCharacterBase::Server_DropInventoryItem_Implementation(int32 Index, FName ItemId)
{
	if (!Inventory || !IsAlive())
	{
		return;
	}
	// The menu's index can be stale (something was picked up or equipped since it drew): find the item it showed.
	if (!Inventory->Items.IsValidIndex(Index) || Inventory->Items[Index].EquipmentItemId != ItemId)
	{
		Index = Inventory->Items.IndexOfByPredicate([ItemId](const FDCCInventoryItem& Item) { return Item.EquipmentItemId == ItemId; });
		if (Index == INDEX_NONE)
		{
			return;
		}
	}
	// In front of the feet, a little up, so it falls onto whatever floor is there instead of spawning inside it.
	FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	if (Forward.IsNearlyZero())
	{
		Forward = FVector::ForwardVector;
	}
	const float HalfHeight = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
	const FVector At = GetActorLocation() + Forward * 90.0f - FVector(0.0f, 0.0f, HalfHeight * 0.5f);
	const FText Name = Inventory->Items[Index].DisplayName;
	if (ADCCPickup* Dropped = Inventory->DropItem(Index, At))
	{
		UE_LOG(LogTemp, Log, TEXT("[DCC Equip] %s dropped %s"), *GetActorNameOrLabel(), *GetNameSafe(Dropped));
		ShowLocalNotice(FText::Format(NSLOCTEXT("DCC", "DroppedHere", "Dropped {0}."), Name));
	}
}

void ADCCCharacterBase::DCCEquipItem(int32 Index)
{
	if (HasAuthority())
	{
		Server_EquipInventoryItem_Implementation(Index);
	}
	else
	{
		Server_EquipInventoryItem(Index);
	}
}

void ADCCCharacterBase::Server_EquipInventoryItem_Implementation(int32 Index)
{
	if (Inventory)
	{
		Inventory->EquipItem(Index);
	}
}

void ADCCCharacterBase::DCCUnequipSlot(uint8 Slot)
{
	if (HasAuthority())
	{
		Server_UnequipSlot_Implementation(Slot);
	}
	else
	{
		Server_UnequipSlot(Slot);
	}
}

void ADCCCharacterBase::DCCPutSkillOnBelt(int32 Index)
{
	if (HasAuthority())
	{
		Server_PutSkillOnBelt_Implementation(Index);
	}
	else
	{
		Server_PutSkillOnBelt(Index);
	}
}

void ADCCCharacterBase::DebugSwing()
{
	Multicast_PlayAttack(nullptr, false);
}

void ADCCCharacterBase::Server_BailToLobby_Implementation()
{
	UWorld* World = GetWorld();
	if (!World || !IsPlayerControlled() || !DCCArcade::CanLeaveForLobby(World))
	{
		UE_LOG(LogTemp, Log, TEXT("[DCC Arcade] bail refused"));
		return;
	}
	const FString Who = DisplayName.IsEmpty() ? GetName() : DisplayName.ToString();
	UE_LOG(LogTemp, Warning, TEXT("[DCC Arcade] %s bailed back to the Safe Room"), *Who);
	for (TActorIterator<ADCCArcadeArena> ArenaIt(World); ArenaIt; ++ArenaIt)
	{
		ArenaIt->SaveContinue(); // a crawl left this way can be picked up again from the Safe Room
		break;
	}
	DCCArcade::Travel(World, TEXT("Lobby"));
}

void ADCCCharacterBase::Server_GoToOldLobby_Implementation()
{
	UWorld* World = GetWorld();
	if (!World || !IsPlayerControlled() || DCCArcade::CanLeaveForLobby(World))
	{
		return;
	}
	const AGameStateBase* State = World->GetGameState();
	const UClass* Mode = State ? State->GameModeClass.Get() : nullptr;
	const FString ModeName = Mode ? Mode->GetName() : FString();
	if (!ModeName.Contains(TEXT("Lobby")))
	{
		return;
	}
	const FString Who = DisplayName.IsEmpty() ? GetName() : DisplayName.ToString();
	UE_LOG(LogTemp, Warning, TEXT("[DCC Arcade] %s took the party to the old lobby"), *Who);
	DCCArcade::Travel(World, TEXT("VotingDen"));
}

void ADCCCharacterBase::Server_BeginSlide_Implementation()
{
	if (IsClimbing())
	{
		return;
	}
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (!Move || !CanStartSlide())
	{
		return;
	}
	Crouch();
	SlideAt = SlideClock();
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	// Capped at the slide's own top speed (2026-12-07, Zoe: tapping Ctrl over and over slid "faster and faster, reaching
	// almost infinite speeds"; each press was 1.35x the last one's speed).
	const float Speed = FMath::Clamp(GetVelocity().Size2D() * 1.35f, 1150.0f, 1500.0f);
	LaunchCharacter(Forward * Speed, true, false);
}

float ADCCCharacterBase::SlideClock() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	return GS ? float(GS->GetServerWorldTimeSeconds()) : (World ? World->GetTimeSeconds() : 0.0f);
}

bool ADCCCharacterBase::IsSlidingNow() const
{
	const float Since = SlideClock() - SlideAt;
	return Since >= 0.0f && Since < SlideSeconds;
}

bool ADCCCharacterBase::CanStartSlide() const
{
	// One slide at a time, and a short breather after it ends, so slides cannot be chained into a speed ramp.
	const float Since = SlideClock() - SlideAt;
	return !(Since >= 0.0f && Since < SlideSeconds + 0.4f);
}

// Every machine: while sliding, the ground lets go (the owner predicts it, the server agrees); the cap eases back down over
// the last third, so the slide settles into a crouch instead of stopping dead.
void ADCCCharacterBase::TickSlide(float DeltaSeconds)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (!Move)
	{
		return;
	}
	const bool bSliding = IsSlidingNow();
	if (bSliding && !bSlideTuned)
	{
		bSlideTuned = true;
		SlideSavedFriction = Move->GroundFriction;
		SlideSavedBraking = Move->BrakingDecelerationWalking;
		SlideSavedCrouchSpeed = Move->MaxWalkSpeedCrouched;
		Move->GroundFriction = 0.4f;
		Move->BrakingDecelerationWalking = 220.0f;
	}
	if (bSliding)
	{
		const float K = FMath::Clamp((SlideClock() - SlideAt) / SlideSeconds, 0.0f, 1.0f);
		const float Ease = K < 0.66f ? 1.0f : 1.0f - (K - 0.66f) / 0.34f;
		Move->MaxWalkSpeedCrouched = FMath::Lerp(SlideSavedCrouchSpeed, 1500.0f, Ease);
		if (HasAuthority() && !bIsCrouched)
		{
			Crouch();
		}
		if (SlideSeenAt != SlideAt && GetNetMode() != NM_DedicatedServer)
		{
			SlideSeenAt = SlideAt;
			if (USoundBase* Scuff = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Foley/SoundWaves/Sneaker/Concrete/Foley_fs_1p_sneaker_concrete_slideLong_01.Foley_fs_1p_sneaker_concrete_slideLong_01")))
			{
				// Kept, so it stops with the slide (2026-12-07, Zoe: it played on after a slide ended early; and a little quieter).
				if (UAudioComponent* Old = SlideScuff.Get())
				{
					Old->Stop();
				}
				SlideScuff = UGameplayStatics::SpawnSoundAttached(Scuff, GetRootComponent(), NAME_None, FVector(0, 0, -80.0f),
					EAttachLocation::KeepRelativeOffset, true, IsLocallyControlled() ? 0.6f : 0.45f);
			}
		}
		// Stopped against something, or off the ground: the scuff stops before the slide's clock does.
		if (UAudioComponent* Playing = SlideScuff.Get(); Playing && (GetVelocity().Size2D() < 150.0f || Move->IsFalling()))
		{
			Playing->FadeOut(0.12f, 0.0f);
			SlideScuff.Reset();
		}
	}
	else if (bSlideTuned)
	{
		bSlideTuned = false;
		if (UAudioComponent* Playing = SlideScuff.Get())
		{
			Playing->FadeOut(0.15f, 0.0f);
		}
		SlideScuff.Reset();
		Move->GroundFriction = SlideSavedFriction;
		Move->BrakingDecelerationWalking = SlideSavedBraking;
		Move->MaxWalkSpeedCrouched = SlideSavedCrouchSpeed;
	}
}

void ADCCCharacterBase::TickCrouchAndSlide()
{
	if (!IsLocallyControlled() || !IsPlayerControlled())
	{
		return;
	}
	// The sprint toggle lets go when you stop: half a second standing still on the ground and it is a walk again.
	if (bIsSprinting && GetWorld())
	{
		const bool bStill = GetVelocity().Size2D() < 60.0f && GetCharacterMovement() && !GetCharacterMovement()->IsFalling() && !IsSlidingNow();
		SprintStillSeconds = bStill ? SprintStillSeconds + GetWorld()->GetDeltaSeconds() : 0.0f;
		if (SprintStillSeconds > 0.5f)
		{
			SetSprintInput(false);
			SprintStillSeconds = 0.0f;
		}
	}
	else
	{
		SprintStillSeconds = 0.0f;
	}
	if (IsClimbing() || bGearFlying) // on a wall, or flying: Ctrl sinks instead (TickGearFlight)
	{
		if (bIsCrouched)
		{
			UnCrouch();
		}
		bCrouchKeyWasDown = false;
		return;
	}
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}
	const bool bDown = PC->IsInputKeyDown(EKeys::LeftControl);
	if (bDown && !bCrouchKeyWasDown)
	{
		const bool bSlide = bIsSprinting && GetVelocity().Size2D() > 280.0f;
		if (bSlide && !CanStartSlide())
		{
			// Still sliding (or just finished): the press does nothing, and the slide carries on as it was.
		}
		else if (bSlide)
		{
			if (HasAuthority())
			{
				Server_BeginSlide_Implementation();
			}
			else
			{
				Crouch();
				SlideAt = SlideClock(); // predicted; the server's own value follows
				Server_BeginSlide();
			}
		}
		else
		{
			Crouch();
		}
	}
	else if (!bDown && bIsCrouched && !IsSlidingNow())
	{
		UnCrouch();
	}
	bCrouchKeyWasDown = bDown;
}

void ADCCCharacterBase::Server_UnequipSlot_Implementation(uint8 Slot)
{
	if (!Equipment)
	{
		UE_LOG(LogTemp, Log, TEXT("[DCC Equip] unequip slot %d refused: no equipment"), Slot);
		return;
	}
	const EDCCEquipmentSlot Which = static_cast<EDCCEquipmentSlot>(Slot);
	const FName Was = Equipment->GetEquippedId(Which);
	// Unequip itself puts the piece back in the bag, full bag or not. A cursed row still refuses.
	const bool bRemoved = Equipment->Unequip(Which);
	UE_LOG(LogTemp, Log, TEXT("[DCC Equip] unequip slot %d '%s' %s"),
		Slot, *Was.ToString(), bRemoved ? TEXT("removed") : TEXT("refused (empty or cursed)"));
}

void ADCCCharacterBase::Server_PutSkillOnBelt_Implementation(int32 Index)
{
	if (!Skills || !Skills->KnownSkills.IsValidIndex(Index) || Index <= 0)
	{
		return;
	}
	const FDCCKnownSkill Moved = Skills->KnownSkills[Index];
	Skills->KnownSkills.RemoveAt(Index);
	Skills->KnownSkills.Insert(Moved, 0);
	UE_LOG(LogTemp, Log, TEXT("[DCC Belt] %s moved to slot 1"), *Moved.SkillId.ToString());
}

void ADCCCharacterBase::OnPrimaryPressed()
{
	// The character menu owns the mouse while it is open, so a click meant for an
	// achievement row does not also swing at whatever happens to be behind the
	// panel. Checked first: this outranks even climbing, because the cursor is
	// visibly over a UI panel and clicking UI should never move the character.
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (const ADCCHUD* DCCHUD = Cast<ADCCHUD>(PC->GetHUD()))
		{
			if (DCCHUD->IsMenuVisible() || DCCHUD->IsSummonPanelOpen() || DCCHUD->IsScratchCardOpen())
			{
				return;
			}
		}
	}

	if (bFFOpen)
	{
		return; // the friendly-fire panel owns the mouse
	}
	// The HUD's buttons see a click before this does. Clicking X, NO or YES closed the panel first, then this same press
	// cast the armed skill again and the panel came straight back (2026-12-08, Zoe: "the X still doesn't close the box").
	if (FFAnsweredAt >= 0.0 && GetWorld() && GetWorld()->GetRealTimeSeconds() - FFAnsweredAt < 0.25)
	{
		return;
	}

	// Posing for a photo wins too - a stray click should not swing a weapon
	// while the character is holding still smiling at their own phone.
	if (bInSelfieMode)
	{
		return;
	}

	// A dead crawler keeps exactly one chat send and nothing else - see
	// Server_SendChatMessage. Every other action is refused client-side too,
	// not just server-side, so there's no dead-air click with no feedback.
	if (bHasDied)
	{
		return;
	}

	// A seat at Casino Cascade owns the hands. The table's own button is E.
	if (const ADCCCasinoCascade* Casino = ADCCCasinoCascade::Get(GetWorld()))
	{
		if (Casino->IsSeated(this))
		{
			return;
		}
	}

	// Climbing wins: while on a wall the button is the climb, not a swing.
	if (IsClimbing())
	{
		bClimbHeld = true;
		SetClimbInput(/*bUp=*/!bDescendHeld, /*bDown=*/bDescendHeld);
		return;
	}

	// A waiting question: a click says yes (right click says no), so it can be answered without the Y and N keys.
	if (PendingClimbPoint)
	{
		AcceptPrompt();
		return;
	}

	// An aimed belt slot waiting for its click: use it once, then it goes back on the belt.
	if (HasBeltArmed())
	{
		TArray<FDCCBeltEntry> Belt;
		GetBelt(Belt);
		const FDCCBeltEntry* Armed = Belt.FindByPredicate([this](const FDCCBeltEntry& E) { return IsBeltArmed(E); });
		const FDCCBeltEntry Use = Armed ? *Armed : FDCCBeltEntry();
		const bool bFound = Armed != nullptr;
		DisarmBelt();
		if (bFound)
		{
			UseBeltEntry(Use);
			return;
		}
	}

	// Hold-to-climb: with Climbing equipped the button is "grab and climb", held.
	// TickHoldToClimb keeps trying to grab while it is held, so walking into a
	// wall with the button down grabs it too.
	if (IsClimbingEquipped())
	{
		bClimbHeld = true;
		ClimbGrabRetry = 0.0f;
		if (!TryGrabWallAhead())
		{
			ShowLocalNotice(NSLOCTEXT("DCC", "ClimbHoldHint", "Keep holding and walk into a wall to grab it."));
		}
		return;
	}

	// With a skill armed from the menu, a climbable face under the cursor always
	// wins the click, whatever skill is armed - see TrySelectSkillTargetUnderCursor's
	// comment for why. Otherwise the click casts.
	if (!SelectedSkillId.IsNone())
	{
		if (TrySelectClimbTargetUnderCursor())
		{
			return;
		}

		TrySelectSkillTargetUnderCursor();
		return;
	}

	// A ranged weapon is aimed with the right mouse and fired with the left.
	// Holding aim and clicking shoots along the camera. Clicking without aim
	// does not hip-fire. A friend under the cursor still gets a greeting.
	const bool bRanged = Equipment && Equipment->GetAttackRangeOverride() > 0.0f;
	if (bRanged && bIsAiming)
	{
		AttemptRangedAttack();
		return;
	}

	if (TryFistBumpUnderCursor())
	{
		return;
	}

	if (bRanged)
	{
		ShowLocalNotice(NSLOCTEXT("DCC", "AimThenFire", "Hold right mouse to aim, then left click to fire."));
		return;
	}

	// Behind a raised shield there is no swinging.
	if (bIsBlocking)
	{
		return;
	}

	// Nothing in reach still swings. A click outside a fight practices the motion:
	// the clip plays, and there is no roll, no damage, and no skill mark.
	// Climbing stays the hold, and only while Climbing is equipped.
	// The swing goes on release (2026-12-06): a tap is a normal swing, a hold charges a power attack (ReleaseHeldAttack).
	if (GetWorld())
	{
		AttackHeldSince = GetWorld()->GetRealTimeSeconds();
		return;
	}
	AttemptAttackNearest();
}

float ADCCCharacterBase::GetPowerCharge01() const
{
	if (AttackHeldSince < 0.0 || !GetWorld())
	{
		return 0.0f;
	}
	const float Held = float(GetWorld()->GetRealTimeSeconds() - AttackHeldSince);
	return Held < PowerHoldSeconds ? 0.0f : FMath::Clamp((Held - PowerHoldSeconds) / (PowerFullSeconds - PowerHoldSeconds), 0.05f, 1.0f);
}

void ADCCCharacterBase::ReleaseHeldAttack()
{
	if (AttackHeldSince < 0.0)
	{
		return;
	}
	LocalPowerCharge = GetPowerCharge01();
	AttackHeldSince = -1.0;
	AttemptAttackNearest();
	LocalPowerCharge = 0.0f;
}

void ADCCCharacterBase::Server_PowerAttack_Implementation(float Charge01)
{
	// A power attack costs stamina. Without it, the swing still goes, as a plain one.
	const float Charge = FMath::Clamp(Charge01, 0.0f, 1.0f);
	if (Charge > 0.0f && Stats && Stats->ConsumeStamina(15.0f))
	{
		PendingPowerScale = 1.3f + 0.5f * Charge; // 1.3x barely charged, 1.8x full
	}
	ResolveOrQueueAttack();
}

bool ADCCCharacterBase::CanBlock() const
{
	if (!Equipment || IsClimbing() || !IsAlive() || IsDowned() || Equipment->GetAttackRangeOverride() > 0.0f)
	{
		return false;
	}
	const FName OffHand = Equipment->GetEquippedId(EDCCEquipmentSlot::OffHand);
	if (OffHand.IsNone())
	{
		return false;
	}
	if (OffHand.ToString().Contains(TEXT("shield")) || OffHand.ToString().Contains(TEXT("buckler")))
	{
		return true;
	}
	FDCCEquipmentDef Def;
	return Equipment->FindItem(OffHand, Def) && Def.EvadeBonus > 0;
}

// ---- burning (2026-12-08, the summit's Fire Axe) -----------------------------------------------------------------------

void ADCCCharacterBase::SetOnFire(float Seconds, int32 DamagePerTick, ADCCCharacterBase* Source)
{
	if (!HasAuthority() || Seconds <= 0.0f || !Stats || !IsAlive() || IsDowned()
		|| Stats->GetResistanceLevel(EDCCDamageType::Fire) == EDCCResistanceLevel::Immune)
	{
		return; // nothing to burn, or nothing that burns (the molten Resinator, a lava skin)
	}
	BurnLeft = FMath::Max(BurnLeft, Seconds);
	BurnDamage = FMath::Max(1, DamagePerTick);
	BurnSource = Source;
	if (!bBurning)
	{
		bBurning = true;
		BurnTickIn = 0.5f;
		UpdateBurnFx();
		ForceNetUpdate();
		ADCCGameState::Log(this, EDCCLogCategory::Combat, FText::Format(NSLOCTEXT("DCC", "LogSetOnFire", "{0} sets {1} on fire."),
			FText::FromString(Source ? Source->GetName() : FString(TEXT("Something"))), FText::FromString(GetName())));
	}
}

void ADCCCharacterBase::TickBurning(float DeltaSeconds)
{
	if (!bBurning || !HasAuthority())
	{
		return;
	}
	BurnLeft -= DeltaSeconds;
	BurnTickIn -= DeltaSeconds;
	if (BurnTickIn <= 0.0f && Stats && IsAlive() && !IsDowned())
	{
		BurnTickIn += 0.5f;
		Stats->ApplyDamage(BurnDamage, EDCCDamageType::Fire);
		// Whoever lit it gets the kill, as if the axe had landed it.
		if (!Stats->IsAlive())
		{
			if (ADCCCharacterBase* Source = BurnSource.Get())
			{
				Source->AwardKillExperience(this);
			}
		}
	}
	if (BurnLeft <= 0.0f || !IsAlive() || IsDowned())
	{
		bBurning = false;
		BurnLeft = 0.0f;
		UpdateBurnFx();
	}
}

void ADCCCharacterBase::OnRep_Burning()
{
	UpdateBurnFx();
}

void ADCCCharacterBase::UpdateBurnFx()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (bBurning && !BurnFx)
	{
		static TWeakObjectPtr<UNiagaraSystem> FireSystem;
		if (!FireSystem.IsValid())
		{
			FireSystem = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Legendary_Forge/Fx/Fire/NS_fire.NS_fire"));
		}
		if (FireSystem.IsValid() && GetRootComponent())
		{
			// The lava's flames, sized to the body: a golem burns bigger than a crawler.
			const float Half = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
			BurnFx = UNiagaraFunctionLibrary::SpawnSystemAttached(FireSystem.Get(), GetRootComponent(), NAME_None,
				FVector(0.0f, 0.0f, -Half * 0.45f), FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, false);
			if (BurnFx)
			{
				BurnFx->SetRelativeScale3D(FVector(FMath::Clamp(Half / 90.0f, 0.6f, 4.0f)));
			}
		}
	}
	else if (!bBurning && BurnFx)
	{
		BurnFx->DestroyComponent();
		BurnFx = nullptr;
	}
}

void ADCCCharacterBase::UpdateStatusFx()
{
	if (GetNetMode() == NM_DedicatedServer || !GetRootComponent())
	{
		return;
	}
	const bool bAlive = Stats && IsAlive();
	const float Half = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
	// One aura per status, kept alive while it lasts (re-fired if the system is a one-shot), gone when it ends.
	auto Keep = [this, Half](TObjectPtr<UNiagaraComponent>& Fx, bool bOn, const TCHAR* Path, float Scale)
	{
		if (bOn)
		{
			if (!Fx)
			{
				if (UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, Path))
				{
					Fx = UNiagaraFunctionLibrary::SpawnSystemAttached(System, GetRootComponent(), NAME_None,
						FVector(0.0f, 0.0f, -Half * 0.9f), FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, false);
					if (Fx)
					{
						Fx->SetRelativeScale3D(FVector(FMath::Clamp(Half / 90.0f, 0.7f, 3.5f) * Scale));
					}
				}
			}
			else if (!Fx->IsActive())
			{
				Fx->Activate(true);
			}
		}
		else if (Fx)
		{
			Fx->DestroyComponent();
			Fx = nullptr;
		}
	};
	Keep(ShieldFx, bAlive && Stats->ShieldPoints > 0, TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Air.NS_Free_Spells_Aura_Air"), 1.1f);
	Keep(MarkFx, bAlive && Stats->bExposed, TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Fire.NS_Free_Spells_Aura_Fire"), 0.9f);
}

void ADCCCharacterBase::SetBlocking(bool bNew)
{
	if (bNew && !CanBlock())
	{
		bNew = false;
	}
	if (bNew && bIsSprinting)
	{
		SetSprintInput(false);
	}
	if (bIsBlocking != bNew)
	{
		bIsBlocking = bNew;
		AttackHeldSince = -1.0;
		ApplyDerivedMovementSpeed();
		RestartLoopAnimation();
	}
	if (!HasAuthority() && IsLocallyControlled())
	{
		Server_SetBlocking(bNew);
	}
}

void ADCCCharacterBase::Server_SetBlocking_Implementation(bool bNew)
{
	SetBlocking(bNew);
}

namespace DCCShotSound { const TArray<int16>& Pcm(); } // a gunshot made in code, defined below

void ADCCCharacterBase::Multicast_BlockedHit_Implementation()
{
	if (GetNetMode() == NM_DedicatedServer || !GetWorld())
	{
		return;
	}
	const FVector Shield = GetMesh() && GetMesh()->DoesSocketExist(TEXT("hand_lSocket")) ? GetMesh()->GetSocketLocation(TEXT("hand_lSocket"))
		: GetActorLocation() + GetActorForwardVector() * 50.0f + FVector(0, 0, 40);
	if (UNiagaraSystem* Spark = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/NiagaraExamples/FX_Weapons/Impacts/NS_Impact_Metal.NS_Impact_Metal")))
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Spark, Shield, GetActorRotation(), FVector(1.3f));
	}
	static USoundAttenuation* Near = DCCSynth::Falloff(400.0f, 3000.0f);
	const FVector Where = Shield;
	// The clang: the gunshot's crack, pitched way up and quieter.
	DCCSynth::PlayPcm(GetWorld(), DCCShotSound::Pcm(), 22050, IsLocallyControlled() ? nullptr : &Where, 0.35f, FMath::FRandRange(1.9f, 2.2f), IsLocallyControlled() ? nullptr : Near);
	if (IsLocallyControlled())
	{
		ShowLocalNotice(NSLOCTEXT("DCC", "Blocked", "Blocked."));
	}
}

void ADCCCharacterBase::OnPrimaryReleased()
{
	ReleaseHeldAttack();
	bClimbHeld = false;
	if (IsClimbing() && !IsOnRope()) // a rope is held with E, not the mouse
	{
		// Letting go of the button is letting go of the wall.
		ReleaseClimb();
	}
}

void ADCCCharacterBase::OnSecondaryPressed()
{
	// Right click answers a waiting question with no, and puts an armed belt slot away.
	if (PendingClimbPoint && !IsClimbing())
	{
		DeclinePrompt();
		return;
	}
	if (HasBeltArmed() && !IsClimbing())
	{
		DisarmBelt();
		return;
	}
	if (IsClimbing())
	{
		bDescendHeld = true;
		SetClimbInput(/*bUp=*/false, /*bDown=*/true);
		return;
	}

	// Aiming down a ranged weapon. Melee/bare hands have nothing to zoom in
	// on, so right-click stays exactly the no-op it always was for them.
	if (Equipment && Equipment->GetAttackRangeOverride() > 0.0f)
	{
		BeginAimZoom();
		return;
	}

	// A shield in the off hand: right mouse held raises it (2026-12-06).
	if (CanBlock())
	{
		SetBlocking(true);
	}
}

void ADCCCharacterBase::OnSecondaryReleased()
{
	bDescendHeld = false;
	if (bIsBlocking)
	{
		SetBlocking(false);
	}
	if (IsClimbing())
	{
		SetClimbInput(/*bUp=*/bClimbHeld, /*bDown=*/false);
		return;
	}

	EndAimZoom();
}

void ADCCCharacterBase::BeginAimZoom()
{
	if (bIsAiming)
	{
		return;
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->PlayerCameraManager)
	{
		return;
	}

	bIsAiming = true;
	if (bIsSprinting)
	{
		SetSprintInput(false); // sprint is a toggle now; raising the sights drops to a walk
	}
	PreAimFOV = PC->PlayerCameraManager->GetFOVAngle();
	PC->PlayerCameraManager->SetFOV(PreAimFOV * AimZoomFactor);
}

void ADCCCharacterBase::EndAimZoom()
{
	if (!bIsAiming)
	{
		return;
	}

	bIsAiming = false;

	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->SetFOV(PreAimFOV);
		}
	}
}

void ADCCCharacterBase::SelectSkillSlot(int32 Index)
{
	if (!Skills || !Skills->KnownSkills.IsValidIndex(Index))
	{
		return;
	}

	const FName SkillId = Skills->KnownSkills[Index].SkillId;

	// Pressing the same slot again disarms, so there is a way out of targeting
	// mode that does not involve clicking something.
	SelectSkill(SelectedSkillId == SkillId ? NAME_None : SkillId);
}

FLinearColor ADCCCharacterBase::GetAllegianceColour() const
{
	// Three states rather than two, because "on your side" and "you have actually
	// met" are different things and the fist bump has to visibly change something
	// or it is just an animation.
	if (!IsCrawler())
	{
		return FLinearColor(0.90f, 0.25f, 0.20f);
	}

	return bBefriended
		? FLinearColor(0.25f, 0.90f, 0.35f)
		: FLinearColor(0.80f, 0.84f, 0.95f);
}

FText ADCCCharacterBase::GetNameplateText() const
{
	FText Name = DisplayName;
	if (Name.IsEmpty())
	{
		// A joined crawler can replicate before the display name does. The player
		// state already has the crawler name the party list is using.
		if (const APlayerState* State = GetPlayerState())
		{
			const FString PlayerName = State->GetPlayerName();
			if (!PlayerName.IsEmpty() && !PlayerName.Contains(TEXT("ThirdPerson")) && !PlayerName.Contains(TEXT("Default")))
			{
				Name = FText::FromString(PlayerName);
			}
		}
	}
	if (Name.IsEmpty())
	{
		Name = FText::FromString(GetActorNameOrLabel());
	}
	// A number in a line (the cage stops on the Mountain), in front of the name: "3. Scott".
	if (LinePlace > 0)
	{
		Name = FText::FromString(FString::Printf(TEXT("%d. %s"), LinePlace, *Name.ToString()));
	}

	// The Integrity Office's mark (2026-11-22). It outranks every other tag.
	if (CheatStrikes >= 3)
	{
		return FText::Format(NSLOCTEXT("DCC", "NameplateCheater", "{0}\nCHEATER"), Name);
	}
	if (CheatStrikes > 0)
	{
		return FText::Format(NSLOCTEXT("DCC", "NameplateReview", "{0}\nUNDER REVIEW"), Name);
	}

	// A title earned off the arcade (OPEN MIC). Players only: their crawler is their name.
	if (Wallet && !Wallet->NameTitle.IsEmpty() && IsPlayerControlled())
	{
		return FText::Format(NSLOCTEXT("DCC", "NameplateTitle", "{0}\n{1}"), Name, FText::FromString(Wallet->NameTitle));
	}

	if (!IsCrawler())
	{
		return Name;
	}

	// Only allies carry a tag. Labelling every mob "HOSTILE" would be noise - the
	// red is already saying it, and the nameplate is competing with the fight.
	return FText::Format(
		bBefriended
			? NSLOCTEXT("DCC", "NameplateFriend", "{0}\nFRIEND")
			: NSLOCTEXT("DCC", "NameplateAlly", "{0}\nALLY"),
		Name);
}

void ADCCCharacterBase::OnRep_CheatStrikes()
{
	RefreshNameplate();
}

void ADCCCharacterBase::OnRep_LinePlace()
{
	RefreshNameplate();
}

void ADCCCharacterBase::SetLinePlace(int32 Place)
{
	const uint8 Want = uint8(FMath::Clamp(Place, 0, 255));
	if (HasAuthority() && LinePlace != Want)
	{
		LinePlace = Want;
		RefreshNameplate();
		ForceNetUpdate();
	}
}

void ADCCCharacterBase::NoteCheatStrikes(int32 Count)
{
	CheatStrikes = uint8(FMath::Clamp(Count, 0, 255));
	RefreshNameplate();
}

void ADCCCharacterBase::Server_IntegrityReport_Implementation(const TArray<int32>& Seen)
{
	if (Seen.Num() <= 16)
	{
		DCCIntegrity::CheckReport(this, Seen);
	}
}

void ADCCCharacterBase::RefreshNameplate()
{
	if (!Nameplate)
	{
		return;
	}

	// Your own nameplate stays hidden (it would sit in front of the camera), except for your place in the cage line:
	// Zoe never saw her number (2026-12-07), because the number only ever showed over other people's heads.
	if (IsLocallyControlled() && Cast<APlayerController>(GetController()))
	{
		const bool bShowPlace = LinePlace > 0 && IsAlive();
		Nameplate->SetVisibility(bShowPlace);
		if (bShowPlace)
		{
			Nameplate->SetText(FText::AsNumber(LinePlace));
			Nameplate->SetTextRenderColor(FColor(255, 230, 120));
			Nameplate->SetWorldSize(48.0f); // read from behind, in a dark mine: twice a nameplate's size
		}
		return;
	}
	const FText Want = GetNameplateText();
	if (!Nameplate->Text.EqualTo(Want))
	{
		Nameplate->SetText(Want);
	}
	Nameplate->SetTextRenderColor(GetAllegianceColour().ToFColor(/*bSRGB=*/true));
}

void ADCCCharacterBase::OnRep_Befriended()
{
	RefreshNameplate();
}

bool ADCCCharacterBase::TryFistBumpUnderCursor()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	UWorld* World = GetWorld();
	if (!PC || !World || !IsAlive())
	{
		return false;
	}

	FVector CameraLocation;
	FRotator CameraRotation;
	PC->GetPlayerViewPoint(CameraLocation, CameraRotation);

	const FVector TraceEnd = CameraLocation + CameraRotation.Vector() * 2000.0f;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	// A sphere sweep rather than a line: a character is a moving target and
	// demanding pixel accuracy on a friendly greeting is a bad trade.
	FHitResult Hit;
	if (!World->SweepSingleByChannel(
		Hit, CameraLocation, TraceEnd, FQuat::Identity, ECC_Pawn,
		FCollisionShape::MakeSphere(40.0f), Params))
	{
		return false;
	}

	ADCCCharacterBase* Target = Cast<ADCCCharacterBase>(Hit.GetActor());

	// Only someone already on your side, already alive, and not already a friend.
	// You cannot befriend a mob; that is what makes the tag mean something.
	if (!Target || Target == this || !Target->IsAlive()
		|| Target->IsHostileTo(this) || Target->IsBefriended())
	{
		return false;
	}

	if (FVector::Dist(GetActorLocation(), Target->GetActorLocation()) > FistBumpRange)
	{
		return false;
	}

	if (HasAuthority())
	{
		Server_FistBump_Implementation(Target);
	}
	else
	{
		Server_FistBump(Target);
	}

	return true;
}

void ADCCCharacterBase::Server_FistBump_Implementation(ADCCCharacterBase* Target)
{
	// Re-validated server-side, exactly like the climb: the client's click asks,
	// the server decides.
	if (!Target || Target == this || !Target->IsAlive() || !IsAlive()
		|| Target->IsHostileTo(this) || Target->IsBefriended())
	{
		return;
	}

	if (FVector::Dist(GetActorLocation(), Target->GetActorLocation()) > FistBumpRange)
	{
		return;
	}

	Target->bBefriended = true;
	Target->OnRep_Befriended();

	UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::FistBumps);
	UDCCQuestComponent::NotifyEvent(this, EDCCObjectiveType::Befriend,
		Target->GetClass() ? Target->GetClass()->GetFName() : NAME_None);

	Multicast_PlayFistBump(Target);
	Target->Multicast_PlayFistBump(this);

	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
		NSLOCTEXT("DCC", "LogFistBump", "{0} and {1} bump fists. The audience logs a new alliance."),
		FText::FromString(GetActorNameOrLabel()),
		FText::FromString(Target->GetActorNameOrLabel())));
}

void ADCCCharacterBase::Multicast_PlayFistBump_Implementation(ADCCCharacterBase* Partner)
{
	if (Partner)
	{
		// Turn to face each other first, or two characters bump fists while looking
		// in opposite directions, which reads as a bug rather than a greeting.
		FRotator Facing = (Partner->GetActorLocation() - GetActorLocation()).Rotation();
		Facing.Pitch = 0.0f;
		Facing.Roll = 0.0f;

		SetActorRotation(Facing);
	}

	// Falls back to an emote, since no pack ships a fist-bump clip.
	if (FistBumpAnimation)
	{
		PlayOneShotAnimation(FistBumpAnimation);
	}
	else
	{
		PlayEmote();
	}

	RefreshNameplate();
}

void ADCCCharacterBase::Server_SendChatMessage_Implementation(EDCCChatChannel Channel, const FString& WhisperTargetName, const FText& Text)
{
	if (!HasAuthority() || Text.IsEmptyOrWhitespace())
	{
		return;
	}

	// Re-validated server-side: a dead crawler gets exactly one more send, then
	// none, regardless of what the client's UI thinks it already used.
	if (!CanSendChatMessage())
	{
		return;
	}

	UWorld* World = GetWorld();
	ADCCGameState* GameState = World ? World->GetGameState<ADCCGameState>() : nullptr;
	if (!GameState)
	{
		return;
	}

	if (Channel == EDCCChatChannel::Chatter)
	{
		// Players don't post to Chatter - it's the simulated audience. A client
		// asking for this channel is either a stale UI state or a bad actor;
		// either way, silently refuse rather than let it through.
		return;
	}

	const FString SenderDisplayName = DisplayName.IsEmpty() ? GetActorNameOrLabel() : DisplayName.ToString();
	GameState->AddChatMessage(Channel, SenderDisplayName, this, WhisperTargetName, Text);

	if (bHasDied)
	{
		bHasSentFinalMessage = true;
	}
}

TArray<FDCCModifierSource> ADCCCharacterBase::GetAbilityScoreBreakdown(EDCCAbility Ability) const
{
	TArray<FDCCModifierSource> Sources;

	if (Stats)
	{
		FDCCModifierSource& Base = Sources.AddDefaulted_GetRef();
		Base.Label = NSLOCTEXT("DCC", "BreakdownBaseScore", "Starting Score");
		Base.Amount = Stats->AbilityScores.GetScore(Ability);
	}

	if (Equipment)
	{
		Sources.Append(Equipment->GetAbilityBonusSources(Ability));
	}

	if (Class)
	{
		Sources.Append(Class->GetAbilityBonusSources(Ability));
	}

	return Sources;
}

TArray<FDCCModifierSource> ADCCCharacterBase::GetSkillRankBreakdown(FName SkillId) const
{
	TArray<FDCCModifierSource> Sources;

	if (SkillId.IsNone())
	{
		return Sources;
	}

	if (Skills && Skills->IsSkillKnown(SkillId))
	{
		FDCCModifierSource& Trained = Sources.AddDefaulted_GetRef();
		Trained.Label = NSLOCTEXT("DCC", "BreakdownTrainedRank", "Trained Rank");
		Trained.Amount = Skills->GetSkillRank(SkillId);
	}

	// SelectClass grants Skill bonuses as a genuine Rank via GrantSkill (see
	// UDCCClassComponent::ApplyBenefits) rather than a separate overlay, so
	// this is informational, not additional - the Class's contribution is
	// already folded into "Trained Rank" above, not stacked on top of it. Zero
	// Amount here would still be worth showing "included in", but Amount is
	// kept for context (how much of that Rank the Class alone accounts for).
	if (Class)
	{
		for (FDCCModifierSource& ClassSource : Class->GetSkillBonusSources(SkillId))
		{
			ClassSource.Label = FText::Format(
				NSLOCTEXT("DCC", "BreakdownClassIncluded", "{0} (included above)"), ClassSource.Label);
			Sources.Add(ClassSource);
		}
	}

	return Sources;
}

void ADCCCharacterBase::Server_RequestChatterBatch_Implementation(int32 Count)
{
	if (!HasAuthority())
	{
		return;
	}

	// Clamped rather than trusted - the count arrives from a client, and the
	// rate limit inside TryRollChatterBatch only governs how OFTEN a request
	// is honoured, not how much one request may ask for.
	const int32 Requested = FMath::Clamp(Count, 1, 12);

	UWorld* World = GetWorld();
	if (ADCCGameState* GameState = World ? World->GetGameState<ADCCGameState>() : nullptr)
	{
		GameState->TryRollChatterBatch(Requested);
	}
}

void ADCCCharacterBase::SelectSkill(FName SkillId)
{
	if (bHasDied)
	{
		return;
	}

	SelectedSkillId = SkillId;

	// Choosing a different skill abandons any question already on screen, so the
	// player cannot answer a prompt they have since changed their mind about.
	PendingClimbPoint = nullptr;
}

bool ADCCCharacterBase::TrySelectClimbTargetUnderCursor()
{
	// Purely local: this decides what to *ask*, never what happens.
	APlayerController* PC = Cast<APlayerController>(GetController());
	UWorld* World = GetWorld();
	if (!PC || !World || IsClimbing())
	{
		return false;
	}

	FVector CameraLocation;
	FRotator CameraRotation;
	PC->GetPlayerViewPoint(CameraLocation, CameraRotation);

	const FVector TraceEnd = CameraLocation + CameraRotation.Vector() * 5000.0f;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	Params.bTraceComplex = true;

	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, CameraLocation, TraceEnd, ECC_Visibility, Params))
	{
		return false;
	}

	// An authored climb point, exactly as before: raises the confirmation box.
	if (ADCCClimbPoint* Point = Cast<ADCCClimbPoint>(Hit.GetActor()))
	{
		if (Point->IsWithinReach(this))
		{
			PendingClimbPoint = Point;
			return true;
		}

		ShowLocalNotice(NSLOCTEXT("DCC", "ClimbTooFar", "Too far away to climb that."));
		return true;
	}

	// Not a climb point - a character under the cursor is a combat/social click,
	// never a climb attempt, whatever its collision does to Visibility traces.
	if (Cast<ADCCCharacterBase>(Hit.GetActor()))
	{
		return false;
	}

	// Wall-like means the hit face is closer to vertical than horizontal. A
	// normal near (0,0,1) is a floor, near (0,0,-1) a ceiling - neither is
	// something a player is trying to climb by clicking it.
	if (!Hit.bBlockingHit || FMath::Abs(Hit.Normal.Z) > 0.5f)
	{
		return false;
	}

	// Also excludes anything at foot level: cave floors are irregular rock, not
	// flat tile, so a pebble or a sloped seam right underfoot can present a
	// steep-enough local normal to pass the check above despite obviously being
	// ground, not a wall. Requiring the hit to sit meaningfully above the
	// character's own feet is what keeps that from being read as a climb
	// attempt during ordinary movement across rough terrain.
	const float FootZ = GetActorLocation().Z
		- (GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f);

	if (Hit.Location.Z < FootZ + 30.0f)
	{
		return false;
	}

	// This is a genuine climb attempt at un-authored geometry now - report
	// failure rather than silently doing nothing if it is out of reach, same
	// as the authored case above.
	if (FVector::Dist(Hit.Location, GetActorLocation()) > GenericClimbReachDistance)
	{
		ShowLocalNotice(NSLOCTEXT("DCC", "ClimbTooFarGeneric", "Too far away to climb that."));
		return true;
	}

	// No confirmation for a generic surface - the click itself is the ask, and
	// the server is the one deciding whether a wall genuinely exists there.
	if (HasAuthority())
	{
		Server_RequestGenericClimb_Implementation(Hit.Location, Hit.Normal);
	}
	else
	{
		Server_RequestGenericClimb(Hit.Location, Hit.Normal);
	}

	return true;
}

AActor* ADCCCharacterBase::FindSkillTargetUnderCursor(FName SkillId) const
{
	if (!Skills || SkillId.IsNone())
	{
		return nullptr;
	}

	FDCCSkillDef Skill;
	if (!Skills->FindSkill(SkillId, Skill))
	{
		return nullptr;
	}

	// Self, Cone and AreaOfEffect all resolve from the caster's own position and
	// facing server-side (see UDCCSkillComponent::GatherTargets) - there is no
	// specific actor to click, only a direction, so the caster stands in as the
	// nominal target and the cast fires on confirm.
	if (Skill.Targeting != EDCCSkillTargeting::SingleTarget)
	{
		return const_cast<ADCCCharacterBase*>(this);
	}

	const APlayerController* PC = Cast<APlayerController>(GetController());
	const UWorld* World = GetWorld();
	if (!PC || !World)
	{
		return nullptr;
	}

	FVector CameraLocation;
	FRotator CameraRotation;
	PC->GetPlayerViewPoint(CameraLocation, CameraRotation);

	// The camera sits behind the crawler: the sweep runs the spell's range past the crawler, not past the camera.
	const float TraceDistance = FMath::Max(DCCSkillReach::Base(Skill), 100.0f) + FVector::Dist(CameraLocation, GetActorLocation());
	const FVector TraceEnd = CameraLocation + CameraRotation.Vector() * TraceDistance;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	// A sphere sweep rather than a thin ray, matching the fist bump and the
	// interaction target sweep - a hair-thin raycast at close range (most
	// skill ranges are melee-ish) demands near-pixel-perfect aim to ever
	// register a hit, which is what "not sure it's locking onto a target" was.
	// Pawn channel rather than Visibility: a spell aimed at a person should not
	// be blocked from resolving by a lamp post the sweep happens to graze, and
	// it means a wall under the cursor correctly reads as "no target" rather
	// than "target: wall".
	FHitResult Hit;
	// A harmful spell may be aimed at anyone (but the Safe Room); a helpful one at a friend, or yourself if nobody is there.
	const bool bHarmful = Skill.Archetype == EDCCSkillArchetype::Damage || Skill.Archetype == EDCCSkillArchetype::Debuff
		|| Skill.Archetype == EDCCSkillArchetype::UtilityEnvironment;
	AActor* const Fallback = bHarmful ? nullptr : const_cast<ADCCCharacterBase*>(this);
	const bool bPawnHit = World->SweepSingleByChannel(Hit, CameraLocation, TraceEnd, FQuat::Identity,
		ECC_Pawn, FCollisionShape::MakeSphere(40.0f), Params);
	ADCCCharacterBase* HitCharacter = bPawnHit ? Cast<ADCCCharacterBase>(Hit.GetActor()) : nullptr;
	// A body much bigger than its capsule (the Resinator) is found by its own hit box, which answers Visibility traces.
	if (!HitCharacter)
	{
		FHitResult BodyHit;
		if (World->SweepSingleByChannel(BodyHit, CameraLocation, TraceEnd, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(40.0f), Params))
		{
			HitCharacter = Cast<ADCCCharacterBase>(BodyHit.GetActor());
		}
	}
	if (!HitCharacter)
	{
		// A harmful spell at a person who is not a crawler (2026-12-03): they are a target too.
		if (bHarmful && Skill.Archetype != EDCCSkillArchetype::UtilityEnvironment)
		{
			if (ADCCDialogueNPC* Npc = ADCCDialogueNPC::FindUnderCrosshair(this, Skills->GetEffectiveRange(Skill)))
			{
				return Npc;
			}
		}
		return Fallback;
	}
	if (!HitCharacter || !HitCharacter->IsAlive() || (bHarmful ? !CanHarm(HitCharacter) : HitCharacter->IsHostileTo(this)))
	{
		return Fallback;
	}

	return HitCharacter;
}

namespace
{
	// A physical attack skill still cooling down (no Mana cost: Martial Arts, a weapon's skill). Using it swings a plain
	// attack instead of waiting (2026-12-07, Vaughn's idea, Zoe: "make the physical attack automatic for physical
	// skills"). Spells never fall back: a punch when you meant to cast is worse than the "on cooldown" notice.
	bool PhysicalSkillCooling(const UDCCSkillComponent* Skills, FName SkillId)
	{
		FDCCSkillDef Def;
		return Skills && Skills->GetRemainingCooldown(SkillId) > 0.0f && Skills->FindSkill(SkillId, Def)
			&& Def.Archetype == EDCCSkillArchetype::Damage && Def.ManaCost <= 0;
	}
}

void ADCCCharacterBase::TrySelectSkillTargetUnderCursor()
{
	if (SelectedSkillId.IsNone())
	{
		return;
	}
	if (PhysicalSkillCooling(Skills, SelectedSkillId))
	{
		AttemptAttackNearest();
		return;
	}

	AActor* Target = FindSkillTargetUnderCursor(SelectedSkillId);
	if (!Target)
	{
		// Armed but nothing valid under the cursor yet - stay armed and wait for
		// a better click, the same way an unanswered climb prompt would.
		//
		// Now says so. This silently returning was the single biggest reason
		// skills felt broken: an armed skill, a click, and absolutely no
		// indication that anything had been considered at all.
		FDCCSkillDef Definition;
		const bool bFound = Skills && Skills->FindSkill(SelectedSkillId, Definition);
		const FText Name = bFound && !Definition.DisplayName.IsEmpty() ? Definition.DisplayName : FText::FromName(SelectedSkillId);
		// Says what range means (2026-12-03, Zoe: "no valid target within range"): the reach, in metres, as the dashed ring shows it.
		if (bFound)
		{
			const float Reach = Skills->GetEffectiveRange(Definition);
			FNumberFormattingOptions OneDp;
			OneDp.SetMaximumFractionalDigits(1);
			ShowLocalNotice(FText::Format(NSLOCTEXT("DCC", "FailTargetRange", "No valid target within range for {0} ({1} m). Aim at an enemy inside the ring."),
				Name, FText::AsNumber(Reach / 100.0f, &OneDp)));
		}
		else
		{
			ShowLocalNotice(DescribeSkillFailure(EDCCSkillFailure::NoTarget, Name));
		}
		return;
	}

	ResolveOrQueueSkill(SelectedSkillId, Target);
}

void ADCCCharacterBase::ConfirmPendingClimb(bool bAccept)
{
	ADCCClimbPoint* Point = PendingClimbPoint;
	PendingClimbPoint = nullptr;

	if (!bAccept || !Point)
	{
		return;
	}

	if (HasAuthority())
	{
		Server_BeginClimb_Implementation(Point);
		return;
	}

	Server_BeginClimb(Point);
}

namespace
{
	// A guest's pawn on the host sits a step back from the wall they are pressed
	// against on their own screen. Solo play never sees that gap. Pull a remote
	// body onto the face when they are already close enough that the climb is
	// the one they asked for, not a teleport across the room.
	void PullRemoteClimberOntoFace(ADCCCharacterBase* Self, ADCCClimbPoint* Point)
	{
		if (!Self || !Point || Self->IsLocallyControlled())
		{
			return;
		}
		const FVector Here = Self->GetActorLocation();
		const FVector Hold = Point->GetAttachLocationFor(Self, Here.Z);
		const float Separation = FVector::Dist2D(Hold, Here);
		if (Point->IsWallPlane())
		{
			const float Plane = FVector::DotProduct(Here - Point->WallPoint, Point->WallNormal);
			if (Plane < -80.0f || Plane > Self->GenericClimbReachDistance + 120.0f)
			{
				return;
			}
		}
		else if (Separation > Self->GenericClimbReachDistance + 120.0f)
		{
			return;
		}
		if (Separation > 30.0f)
		{
			Self->SetActorLocation(Hold);
			if (UCharacterMovementComponent* Move = Self->GetCharacterMovement())
			{
				Move->bJustTeleported = true;
			}
			UE_LOG(LogTemp, Log, TEXT("[DCC Climb] %s pulled onto the face (was %.0f cm off)."), *Self->GetName(), Separation);
		}
	}
}

bool ADCCCharacterBase::ShareBenchWithParty()
{
	if (!IsLocallyControlled() || !IsPlayerControlled())
	{
		return false;
	}
	// The pose bench tool, and a solo trip, have no one else to tell. The file
	// is already written; the next party sends it.
	if (GetNetMode() == NM_Standalone)
	{
		return false;
	}
	const FString Json = DCCBench::SavedOverridesJson();
	if (Json.IsEmpty())
	{
		return false;
	}
	if (HasAuthority())
	{
		DCCBenchNet::Accept(this, Json);
	}
	else
	{
		Server_SubmitBench(Json);
	}
	return true;
}

void ADCCCharacterBase::Server_SubmitBench_Implementation(const FString& Json)
{
	if (Json.Len() > 100000)
	{
		UE_LOG(LogTemp, Warning, TEXT("[DCC Bench] %s pose share was %d bytes. Ignored."), *DCCBenchNet::Who(this), Json.Len());
		return;
	}
	DCCBenchNet::Accept(this, Json);
}

void ADCCCharacterBase::Client_ApplyBench_Implementation(const FString& Json)
{
	if (Json.Len() > 100000 || !DCCBench::MergeOverridesJson(Json))
	{
		return;
	}
	DCCBenchNet::RefreshBodies(GetWorld());
}

void ADCCCharacterBase::Server_BeginClimb_Implementation(ADCCClimbPoint* Point)
{
	// Re-validated server-side: the client's click is a request, never a
	// permission. A modified client can ask to climb a face across the map.
	if (!Point || IsClimbing() || !IsAlive() || (GetWorld() && GetWorld()->GetTimeSeconds() < NoRegrabUntil))
	{
		return;
	}

	PullRemoteClimberOntoFace(this, Point);
	if (!Point->IsWithinReach(this))
	{
		if (!IsLocallyControlled())
		{
			Client_ShowClimbNotice(NSLOCTEXT("DCC", "ClimbTooFarServer", "Too far away to climb that."));
		}
		return;
	}

	if (!Stats || Stats->CurrentStamina <= 0.0f)
	{
		return;
	}

	// The hands-off flag at the end of Tick is one frame late. That frame is
	// the one that shoves a guest back off the wall before the climb can stick.
	if (!IsLocallyControlled())
	{
		if (UCharacterMovementComponent* Move = GetCharacterMovement())
		{
			Move->bIgnoreClientMovementErrorChecksAndCorrection = true;
		}
	}

	ActiveClimbPoint = Point;
	OnRep_ActiveClimbPoint(nullptr);

	// Attempting marks the skill, and here there is no failure state - simply
	// trying to climb is what trains Climbing.
	if (Skills && Skills->IsSkillKnown(Point->ClimbSkillId))
	{
		Skills->MarkSkillUsed(Point->ClimbSkillId);
	}

	// The host's own crawler eases onto the wall in TickStamina. A guest was pulled
	// onto the face above so the first wall trace does not let go.

	ADCCGameState::Log(this, EDCCLogCategory::Encounter, FText::Format(
		NSLOCTEXT("DCC", "ClimbBegin", "{0} takes hold of the rock."),
		FText::FromString(GetName())));
}

void ADCCCharacterBase::Server_RequestGenericClimb_Implementation(FVector HitLocation, FVector HitNormal)
{
	// Everything Server_BeginClimb already re-validates (alive, not already
	// climbing, stamina) still applies once a point exists - this only adds the
	// checks specific to trusting an un-authored location at all.
	if (!IsAlive() || IsClimbing() || (GetWorld() && GetWorld()->GetTimeSeconds() < NoRegrabUntil))
	{
		return;
	}

	// The host's copy of a guest sits behind the body they see. The extra slack
	// is that gap. The trace below still has to find a real wall.
	const float ReachSlack = IsLocallyControlled() ? 50.0f : 180.0f;
	if (FVector::Dist(HitLocation, GetActorLocation()) > GenericClimbReachDistance + ReachSlack)
	{
		Client_ShowClimbNotice(NSLOCTEXT("DCC", "ClimbTooFarServer", "Too far away to climb that."));
		return;
	}

	// The client's hit is a nomination, not a fact: confirm solid geometry is
	// genuinely near HitLocation before trusting it enough to spawn anything,
	// the same way a nominated skill target is re-checked rather than assumed.
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector Normal = HitNormal.IsNearlyZero() ? FVector::ForwardVector : HitNormal.GetSafeNormal();
	const FVector ProbeStart = HitLocation + Normal * 50.0f;
	const FVector ProbeEnd = HitLocation - Normal * 50.0f;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	Params.bTraceComplex = true;

	FHitResult Confirm;
	if (!World->LineTraceSingleByChannel(Confirm, ProbeStart, ProbeEnd, ECC_Visibility, Params))
	{
		UE_LOG(LogTemp, Log, TEXT("[DCC Climb] generic climb refused: no wall at %s"), *HitLocation.ToCompactString());
		Client_ShowClimbNotice(NSLOCTEXT("DCC", "ClimbNothingThere", "There is nothing to climb there."));
		return;
	}

	ADCCClimbPoint* Point = ADCCClimbPoint::FindOrCreateForSurfaceHit(World, Confirm.Location, Confirm.Normal, this);
	if (!Point)
	{
		UE_LOG(LogTemp, Log, TEXT("[DCC Climb] generic climb refused: no climb point for %s normal %s"), *Confirm.Location.ToCompactString(), *Confirm.Normal.ToCompactString());
		Client_ShowClimbNotice(NSLOCTEXT("DCC", "ClimbNothingThere", "There is nothing to climb there."));
		return;
	}

	Server_BeginClimb_Implementation(Point);
}

void ADCCCharacterBase::Client_ShowClimbNotice_Implementation(const FText& Message)
{
	ShowLocalNotice(Message);
}

void ADCCCharacterBase::Server_RequestCliffLift_Implementation(ADCCCliffLift* Lift)
{
	if (!IsAlive() || !Lift)
	{
		return;
	}

	// Same reach the dialogue/talk interactions already use - a lift request comes
	// from standing at the NPC offering it, not from anywhere on the floor.
	if (FVector::Dist(Lift->GetActorLocation(), GetActorLocation()) > 500.0f)
	{
		return;
	}

	Lift->RequestRaise();
}

void ADCCCharacterBase::SetClimbInput(bool bUp, bool bDown)
{
	bClimbInputUp = bUp;
	bClimbInputDown = bDown;

	if (!HasAuthority())
	{
		Server_SetClimbInput(bUp, bDown);
	}
}

void ADCCCharacterBase::Server_SetClimbInput_Implementation(bool bUp, bool bDown)
{
	bClimbInputUp = bUp;
	bClimbInputDown = bDown;
}

void ADCCCharacterBase::ReleaseClimb()
{
	if (HasAuthority())
	{
		Server_ReleaseClimb_Implementation();
		return;
	}

	Server_ReleaseClimb();
}

void ADCCCharacterBase::ThrowGrapple()
{
	if (Wallet)
	{
		Wallet->Server_Grapple();
	}
}

void ADCCCharacterBase::SnapTo(const FVector& Location)
{
	SetActorLocation(Location);
	if (HasAuthority() && !IsLocallyControlled())
	{
		NoteHostMoved();
		Client_SnapTo(Location);
	}
}

void ADCCCharacterBase::NoteHostMoved()
{
	if (const UWorld* World = GetWorld())
	{
		HostMovedUntil = World->GetTimeSeconds() + 0.6;
	}
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->bIgnoreClientMovementErrorChecksAndCorrection = false;
		Move->bServerAcceptClientAuthoritativePosition = false;
	}
}

void ADCCCharacterBase::Client_SnapTo_Implementation(FVector Location)
{
	SetActorLocation(Location);
}

void ADCCCharacterBase::ForceReleaseClimb()
{
	if (HasAuthority() && IsClimbing())
	{
		Server_ReleaseClimb_Implementation();
	}
}

bool ADCCCharacterBase::TryGrabWallAhead()
{
	UWorld* World = GetWorld();
	if (!World || IsClimbing() || !IsAlive())
	{
		return false;
	}

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	Params.bTraceComplex = true;

	// Straight ahead at chest height, then the way the camera faces, since the
	// body turns to its movement and the player may be looking past it.
	FVector Directions[2] = { GetActorForwardVector(), GetActorForwardVector() };
	if (const AController* C = GetController())
	{
		Directions[1] = FRotator(0.0f, C->GetControlRotation().Yaw, 0.0f).Vector();
	}
	for (const FVector& Direction : Directions)
	{
		const FVector Start = GetActorLocation() + FVector(0, 0, 40.0f);
		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, Start, Start + Direction * GenericClimbReachDistance, ECC_Visibility, Params))
		{
			UE_LOG(LogTemp, Log, TEXT("[DCC Climb] grab found nothing ahead of %s toward %s"), *GetActorLocation().ToCompactString(), *Direction.ToCompactString());
			continue;
		}
		if (Cast<ADCCCharacterBase>(Hit.GetActor()) || FMath::Abs(Hit.Normal.Z) > 0.5f)
		{
			// Why a grab did nothing (2026-11-28: the front face of the widened mountain would not take a grab).
			UE_LOG(LogTemp, Log, TEXT("[DCC Climb] grab refused: hit %s (%s) normal %s at %s"),
				*GetNameSafe(Hit.GetActor()), *GetNameSafe(Hit.GetComponent()), *Hit.Normal.ToCompactString(), *Hit.Location.ToCompactString());
			continue;
		}
		if (ADCCClimbPoint* Point = Cast<ADCCClimbPoint>(Hit.GetActor()))
		{
			if (HasAuthority()) { Server_BeginClimb_Implementation(Point); } else { Server_BeginClimb(Point); }
			return true;
		}
		if (HasAuthority()) { Server_RequestGenericClimb_Implementation(Hit.Location, Hit.Normal); }
		else { Server_RequestGenericClimb(Hit.Location, Hit.Normal); }
		return true;
	}
	return false;
}

bool ADCCCharacterBase::HintEquipClimbingIfWall()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	UWorld* World = GetWorld();
	if (!PC || !World)
	{
		return false;
	}
	FVector CameraLocation;
	FRotator CameraRotation;
	PC->GetPlayerViewPoint(CameraLocation, CameraRotation);
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, CameraLocation, CameraLocation + CameraRotation.Vector() * 5000.0f, ECC_Visibility, Params)
		|| Cast<ADCCCharacterBase>(Hit.GetActor()) || FMath::Abs(Hit.Normal.Z) > 0.5f
		|| FVector::Dist(Hit.Location, GetActorLocation()) > GenericClimbReachDistance)
	{
		return false;
	}
	const float FootZ = GetActorLocation().Z - (GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f);
	if (Hit.Location.Z < FootZ + 30.0f)
	{
		return false;
	}
	ShowLocalNotice(NSLOCTEXT("DCC", "ClimbEquipHint", "Equip Climbing (hotbar) and hold the left mouse button to climb."));
	return true;
}

bool ADCCCharacterBase::IsOnRope() const
{
	return ActiveClimbPoint && ActiveClimbPoint->bRope;
}

void ADCCCharacterBase::TakeRope(ADCCClimbPoint* Rope)
{
	if (HasAuthority() && Rope && Rope->bRope)
	{
		Server_BeginClimb_Implementation(Rope);
	}
}

void ADCCCharacterBase::TickHoldToClimb(float DeltaSeconds)
{
	if (!IsLocallyControlled())
	{
		return;
	}
	// On a rope (2026-11-30): W climbs, S slides down, E lets go. No Climbing skill needed, no mouse held.
	if (IsOnRope())
	{
		const APlayerController* PC = Cast<APlayerController>(GetController());
		const bool bUp = PC && PC->IsInputKeyDown(EKeys::W);
		const bool bDown = PC && PC->IsInputKeyDown(EKeys::S);
		if (bClimbInputUp != bUp || bClimbInputDown != bDown)
		{
			SetClimbInput(bUp, bDown);
		}
		return;
	}
	// Unequipping Climbing mid-climb lets go, like opening your hand.
	if (IsClimbing() && !IsClimbingEquipped())
	{
		ReleaseClimb();
		return;
	}

	if (!bClimbHeld || !IsClimbingEquipped())
	{
		return;
	}
	if (IsClimbing())
	{
		// The grab landed while the button was held: start climbing at once.
		const bool bWantUp = !bDescendHeld;
		if (bClimbInputUp != bWantUp || bClimbInputDown != bDescendHeld)
		{
			SetClimbInput(bWantUp, bDescendHeld);
		}
		return;
	}
	ClimbGrabRetry -= DeltaSeconds;
	if (ClimbGrabRetry <= 0.0f)
	{
		ClimbGrabRetry = 0.15f;
		TryGrabWallAhead();
	}
}

void ADCCCharacterBase::TickClimbCamera(float DeltaSeconds)
{
	if (!IsLocallyControlled())
	{
		return;
	}
	USpringArmComponent* Boom = FindComponentByClass<USpringArmComponent>();
	if (!Boom)
	{
		return;
	}
	if (BaseArmLength < 0.0f)
	{
		BaseArmLength = Boom->TargetArmLength;
		BaseSocketOffset = Boom->SocketOffset;
		bBaseCollisionTest = Boom->bDoCollisionTest;
		bBaseCameraLag = Boom->bEnableCameraLag;
	}

	const bool bClimbing = IsClimbing();
	const float Target = bClimbing ? 1.0f : 0.0f;
	ClimbCamBlend = FMath::FInterpTo(ClimbCamBlend, Target, DeltaSeconds, bClimbing ? 3.0f : 2.0f);
	if (ClimbCamBlend < 0.001f && !bClimbing)
	{
		ClimbCamBlend = 0.0f;
		if (bIsAiming)
		{
			// Over the weapon, not a wide third-person zoom. The right hand sits on the right.
			const bool bScope = GetSightTier() == 2;
			const float AimLen = bScope ? 0.0f : FMath::Clamp(BaseArmLength * 0.18f, 55.0f, 95.0f);
			const FVector AimSocket = bScope ? FVector(20.0f, 0.0f, 70.0f) : BaseSocketOffset + FVector(28.0f, 46.0f, 12.0f);
			Boom->TargetArmLength = FMath::FInterpTo(Boom->TargetArmLength, AimLen, DeltaSeconds, 12.0f);
			Boom->SocketOffset = FMath::VInterpTo(Boom->SocketOffset, AimSocket, DeltaSeconds, 12.0f);
			Boom->bDoCollisionTest = true;
			Boom->bEnableCameraLag = false;
			Boom->TargetOffset = FVector::ZeroVector;
			TightCamBlend = 0.0f;
			return;
		}
		Boom->TargetArmLength = BaseArmLength;
		Boom->SocketOffset = BaseSocketOffset;
		Boom->bDoCollisionTest = bBaseCollisionTest;
		Boom->bEnableCameraLag = bBaseCameraLag;
		// A wall close behind (2026-12-06, Zoe: "pan above the head or to whichever angle has space"): the arm was squashed
		// into the back of the head. Measure the room behind along the view; the less there is, the higher the arm's origin
		// rises over the head, so the camera looks down past it instead of through it.
		if (const AController* C = GetController())
		{
			const FVector Origin = Boom->GetComponentLocation();
			const FVector Back = -C->GetControlRotation().Vector();
			FHitResult Hit;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(DCCTightCam), false, this);
			const float Room = GetWorld()->SweepSingleByChannel(Hit, Origin, Origin + Back * BaseArmLength, FQuat::Identity, ECC_Camera,
				FCollisionShape::MakeSphere(14.0f), Q) ? Hit.Distance / FMath::Max(BaseArmLength, 1.0f) : 1.0f;
			FHitResult Up;
			const bool bLowCeiling = GetWorld()->SweepSingleByChannel(Up, Origin, Origin + FVector(0, 0, 140.0f), FQuat::Identity, ECC_Camera,
				FCollisionShape::MakeSphere(14.0f), Q);
			const float Want = bLowCeiling ? 0.0f : FMath::Clamp((0.6f - Room) / 0.4f, 0.0f, 1.0f);
			TightCamBlend = FMath::FInterpTo(TightCamBlend, Want, DeltaSeconds, Want > TightCamBlend ? 5.0f : 2.5f);
		}
		Boom->TargetOffset = FVector(0.0f, 0.0f, 120.0f * TightCamBlend);
		return;
	}

	Boom->TargetOffset = FVector::ZeroVector;
	TightCamBlend = 0.0f;
	Boom->TargetArmLength = FMath::Lerp(BaseArmLength, FMath::Max(BaseArmLength, 750.0f), ClimbCamBlend);
	Boom->SocketOffset = FMath::Lerp(BaseSocketOffset, BaseSocketOffset + FVector(0.0f, 0.0f, 120.0f), ClimbCamBlend);
	// The wall check stays on while climbing (2026-12-05). It was switched off on 2026-11-13, when every climb point
	// was a solid 5 m box that kept shoving the camera in; those boxes have no collision now. With it off, the 7.5 m
	// arm swung into the rock at corners and in the mine's band, and from inside a block the mountain is see-through:
	// the sky, floating ledge rocks, and the bare grey faces of the blocks behind (Zoe's screenshot, 10,072 ft).
	Boom->bDoCollisionTest = bBaseCollisionTest;
	Boom->bEnableCameraLag = true;
	Boom->CameraLagSpeed = 8.0f;

	// Face the wall: the camera sits behind the climber, outside the rock, with
	// the climber and the wall above in view. Pitch stays the player's, within reason.
	AController* C = GetController();
	if (bClimbing && C && ActiveClimbPoint)
	{
		const FVector Wall = ActiveClimbPoint->IsWallPlane()
			? -ActiveClimbPoint->WallNormal
			: (ActiveClimbPoint->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		FRotator Want = C->GetControlRotation();
		Want.Yaw = FMath::FixedTurn(Want.Yaw, Wall.Rotation().Yaw, 220.0f * DeltaSeconds);
		Want.Pitch = FMath::ClampAngle(Want.Pitch, -45.0f, 5.0f);
		C->SetControlRotation(Want);
	}
}

int32 ADCCCharacterBase::ModifyIncomingDamage(int32 Damage, ADCCCharacterBase* Attacker)
{
	if (Damage <= 0)
	{
		return Damage;
	}
	const float ClassScale = DCCBasicClasses::DamageTakenScale(this);
	float Keep = 1.0f;
	if (Wallet)
	{
		const FName Plate = Wallet->WornIn(DCCCosmetics::Shoulders);
		if (Plate == FName(TEXT("CardboardPlate"))) { Keep = 0.85f; }
		else if (Plate == FName(TEXT("SpikedPauldrons"))) { Keep = 0.70f; }
		else if (Plate == FName(TEXT("PitBossPlate"))) { Keep = 0.55f; }
	}
	// A skill buff (Liquid Courage, Coaching ...) takes the edge off.
	if (const UWorld* W = GetWorld(); W && W->GetTimeSeconds() < SkillBuffUntil)
	{
		Keep *= SkillBuffKeep;
	}
	const int32 Scaled = FMath::Max(1, FMath::RoundToInt(Damage * Keep * ClassScale));
	return DCCSiegeHooks::AdjustMelee(Attacker, this, Scaled);
}

void ADCCCharacterBase::ApplySkillBuff(int32 AttackBonus, float DamageKeep, float Seconds)
{
	if (!HasAuthority() || !GetWorld())
	{
		return;
	}
	SkillBuffAttack = AttackBonus;
	SkillBuffKeep = FMath::Clamp(DamageKeep, 0.3f, 1.0f);
	SkillBuffUntil = GetWorld()->GetTimeSeconds() + Seconds;
	ReactTo(DCCReactions::MomentWin, false);
}

void ADCCCharacterBase::ApplySkillDebuff(int32 AttackPenalty, float SlowScale, float Seconds)
{
	UWorld* World = GetWorld();
	if (!HasAuthority() || !World)
	{
		return;
	}
	SkillDebuffAttack = AttackPenalty;
	SkillDebuffUntil = World->GetTimeSeconds() + Seconds;
	// Slowed: monsters and allies only. A player's speed is predicted on their own machine, so a server-side change
	// would rubber-band them; their debuff is the attack penalty.
	UCharacterMovementComponent* Move = GetCharacterMovement();
	const AController* C = GetController();
	if (Move && SlowScale < 1.0f && !(C && C->IsPlayerController()))
	{
		if (!World->GetTimerManager().IsTimerActive(SkillSlowTimer))
		{
			SkillSlowRestore = Move->MaxWalkSpeed;
		}
		// 0 roots them where they stand (Lockdown, Whiteout); everything else keeps at least a crawl.
		Move->MaxWalkSpeed = SkillSlowRestore * (SlowScale <= 0.0f ? 0.0f : FMath::Clamp(SlowScale, 0.2f, 1.0f));
		if (SlowScale <= 0.0f)
		{
			Move->StopMovementImmediately();
		}
		TWeakObjectPtr<ADCCCharacterBase> Weak(this);
		World->GetTimerManager().SetTimer(SkillSlowTimer, [Weak]()
		{
			if (ADCCCharacterBase* Self = Weak.Get())
			{
				if (UCharacterMovementComponent* M = Self->GetCharacterMovement())
				{
					M->MaxWalkSpeed = Self->SkillSlowRestore;
				}
			}
		}, Seconds, false);
	}
	ReactTo(DCCReactions::MomentHurt, false);
}

int32 ADCCCharacterBase::GetSkillAttackModifier() const
{
	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	return (Now < SkillBuffUntil ? SkillBuffAttack : 0) - (Now < SkillDebuffUntil ? SkillDebuffAttack : 0);
}

void ADCCCharacterBase::ForgetFall(double SafeSeconds)
{
	FallPeakZ = GetActorLocation().Z;
	if (const UWorld* World = GetWorld())
	{
		FallSafeUntil = World->GetTimeSeconds() + SafeSeconds;
	}
}

bool ADCCCharacterBase::CanGearFly() const
{
	if (!Equipment || !Equipment->GrantsFlight() || !IsAlive() || IsDowned() || IsClimbing() || !GetController())
	{
		return false;
	}
	if (const UWorld* World = GetWorld())
	{
		for (TActorIterator<ADCCArcadeArena> It(World); It; ++It)
		{
			if (!It->AllowsFlight())
			{
				return false;
			}
		}
	}
	return true;
}

void ADCCCharacterBase::Server_SetGearFlying_Implementation(bool bOn)
{
	if ((bOn && !CanGearFly()) || bGearFlying == bOn)
	{
		return;
	}
	bGearFlying = bOn;
	ForgetFall(1.0);
	ApplyGearFlying(); // the host's copy; OnRep does everyone else's
}

void ADCCCharacterBase::OnRep_GearFlying()
{
	ApplyGearFlying();
}

void ADCCCharacterBase::ApplyGearFlying()
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (!Move)
	{
		return;
	}
	if (bGearFlying)
	{
		if (bGearGliding)
		{
			Move->GravityScale = GlideSavedGravity;
			bGearGliding = false;
		}
		if (bIsCrouched)
		{
			UnCrouch();
		}
		Move->MaxFlySpeed = GearFlySpeed;
		Move->BrakingDecelerationFlying = 1600.0f;
		if (!IsClimbing())
		{
			Move->SetMovementMode(MOVE_Flying);
		}
	}
	else if (Move->MovementMode == MOVE_Flying && !IsClimbing())
	{
		// Float down: low gravity and a capped sink until the next landing, which is not counted as a fall.
		if (!bGearGliding)
		{
			GlideSavedGravity = Move->GravityScale;
		}
		Move->GravityScale = FMath::Min(GlideSavedGravity, 0.3f);
		bGearGliding = true;
		Move->SetMovementMode(MOVE_Falling);
	}
}

void ADCCCharacterBase::TickGearFlight(float DeltaSeconds)
{
	if (HasAuthority() && bGearFlying && !CanGearFly())
	{
		Server_SetGearFlying_Implementation(false); // the can came off, a fall, a wall, a car, a game that forbids it
	}
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (!Move || !(IsLocallyControlled() || HasAuthority()))
	{
		return;
	}
	if (bGearGliding)
	{
		if (Move->IsMovingOnGround())
		{
			bGearGliding = false; // landed without a Landed (a teleport onto the floor)
			Move->GravityScale = GlideSavedGravity;
		}
		else if (Move->IsFalling() && Move->Velocity.Z < -GearGlideFallSpeed)
		{
			Move->Velocity.Z = -GearGlideFallSpeed;
		}
	}
	if (!bGearFlying || IsClimbing())
	{
		return;
	}
	// A knockback or a teleport can put the body back on its feet or into a fall; flight holds until it is turned off.
	if (Move->MovementMode != MOVE_Flying)
	{
		Move->SetMovementMode(MOVE_Flying);
	}
	if (const APlayerController* PC = IsLocallyControlled() ? Cast<APlayerController>(GetController()) : nullptr)
	{
		const float Up = (PC->IsInputKeyDown(EKeys::SpaceBar) ? 1.0f : 0.0f) - (PC->IsInputKeyDown(EKeys::LeftControl) ? 1.0f : 0.0f);
		if (Up != 0.0f)
		{
			AddMovementInput(FVector::UpVector, Up);
		}
	}
}

void ADCCCharacterBase::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	if (bGearGliding)
	{
		// The Supercan set you down: gravity back, and the drop was not a fall.
		bGearGliding = false;
		if (UCharacterMovementComponent* Move = GetCharacterMovement())
		{
			Move->GravityScale = GlideSavedGravity;
		}
		FallPeakZ = GetActorLocation().Z;
		return;
	}
	if (!HasAuthority() || !Stats || !IsAlive())
	{
		return;
	}
	float Metres = (FallPeakZ - GetActorLocation().Z) / 100.0f;
	if (Wallet && Wallet->WornIn(DCCCosmetics::Back) == FName(TEXT("Cape")))
	{
		Metres *= 0.55f;
	}
	FallPeakZ = GetActorLocation().Z;
	const UWorld* World = GetWorld();
	// Soft landing (Climbing rank 5): free falls go further. Fatal stays where it was.
	const float SafeMetres = SafeFallMetres
		+ (Skills && Skills->GetSkillRank(TEXT("Climbing")) >= DCCSkillMilestones::SoftLandingRank ? DCCSkillMilestones::SoftLandingMetres : 0.0f);
	if (Metres <= SafeMetres || (World && World->GetTimeSeconds() < FallSafeUntil))
	{
		return;
	}
	// Grows from nothing at SafeFallMetres to everything at FatalFallMetres.
	const float Fraction = FMath::Clamp((Metres - SafeMetres) / FMath::Max(1.0f, FatalFallMetres - SafeMetres), 0.0f, 1.0f);
	const int32 Damage = FMath::Max(1, FMath::CeilToInt(Stats->MaxHitPoints * Fraction));
	Stats->ApplyDamage(Damage);
	if (IsAlive())
	{
		ReactTo(DCCReactions::MomentHurt, false); // that one hurt
		UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::FallsSurvived);
		if (Metres >= 15.0f)
		{
			UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::BigFallsSurvived);
		}
	}
	Client_ShowClimbNotice(FText::Format(NSLOCTEXT("DCC", "FallDamage", "You fell {0} m. That's going to leave a mark (-{1})."),
		FText::AsNumber(FMath::RoundToInt(Metres)), FText::AsNumber(Damage)));
	ADCCGameState::Log(this, EDCCLogCategory::Combat, FText::Format(
		NSLOCTEXT("DCC", "LogFallDamage", "{0} falls {1} m and takes {2}."),
		DisplayName.IsEmpty() ? FText::FromString(GetName()) : DisplayName, FText::AsNumber(FMath::RoundToInt(Metres)), FText::AsNumber(Damage)));
}

void ADCCCharacterBase::Server_ReleaseClimb_Implementation()
{
	bCrawling = false;
	if (!ActiveClimbPoint)
	{
		return;
	}

	ADCCClimbPoint* Previous = ActiveClimbPoint;
	ActiveClimbPoint = nullptr;
	OnRep_ActiveClimbPoint(Previous);

	bClimbInputUp = false;
	bClimbInputDown = false;

	// Same replication gap as climb-start/climb-top (see Client_SyncClimbLocation's
	// comment): a mid-climb release - letting go on purpose, or the grip failing
	// when stamina hits zero - is another raw server-side position that never
	// reaches the owning client on its own. Without this, that client keeps falling
	// from wherever its own local TickClimbMovementCosmetic guess had drifted to,
	// which is normally a few centimetres and invisible, but grows with how long the
	// climb has been running - exactly why this only reads as "randomly drops" on
	// long/tall climbs and not short ones. Found 2026-08-29 while investigating a
	// report that a specific tall climb (with no reachable top before this) still
	// dropped players despite the 2026-08-28 climbing fix, which only closed the
	// start-of-climb and reached-the-top gaps, not this one.
	if (!IsLocallyControlled())
	{
		Client_SyncClimbLocation(GetActorLocation(), false);
	}
}

void ADCCCharacterBase::OnRep_ActiveClimbPoint(ADCCClimbPoint* PreviousActiveClimbPoint)
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!Movement)
	{
		return;
	}

	if (ActiveClimbPoint)
	{
		// Flying rather than a custom movement mode: gravity has to stop pulling,
		// but the capsule must still sweep so the climber cannot pass through the
		// cliff or the ground.
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_Flying);
		Movement->bJustTeleported = true;

		// The server already snapped itself onto the wall in
		// Server_BeginClimb_Implementation, immediately before this call - this
		// is what gets every OTHER machine there too, including (critically)
		// the climbing player's own client, which never receives an ordinary
		// ReplicatedMovement update for its own pawn. Without it, that client
		// just kept standing wherever it clicked from until a movement-error
		// correction eventually yanked it onto the wall - the "pushed back
		// 10-15 feet" symptom. See Client_SyncClimbLocation's comment for the
		// full explanation and the matching fix at the other end of a climb.
		if (!HasAuthority())
		{
			SetActorLocation(ActiveClimbPoint->GetAttachLocationFor(this, GetActorLocation().Z));
		}
	}
	else
	{
		// Falling, not walking - letting go halfway up a rock face should drop
		// the climber, and MOVE_Walking at that height would leave them standing
		// on nothing until something nudged them. A completed climb (top
		// reached) overrides this to Walking right afterward, server-side
		// immediately and on the owning client via Client_SyncClimbLocation.
		Movement->SetMovementMode(MOVE_Falling);
	}
}

static int32 GClimbGuestHold = 1;
static FAutoConsoleVariableRef CVarClimbGuestHold(TEXT("DCC.ClimbGuestHold"), GClimbGuestHold,
	TEXT("1: a climbing guest keeps its own height against drift between its climb steps (Kyle's slow climb). 0: off."));
static int32 GClimbDbgSummary = 0;
static FAutoConsoleVariableRef CVarClimbDbgSummary(TEXT("DCC.ClimbDbgSummary"), GClimbDbgSummary,
	TEXT("(dev) 1: a climbing guest logs, every second, how far it climbed and how far it was dragged back."));
static int32 GClimbDbgFrameLogs = 0;
static FAutoConsoleVariableRef CVarClimbDbgFrames(TEXT("DCC.ClimbDbgFrames"), GClimbDbgFrameLogs,
	TEXT("(dev) log this many per-frame climb drifts on a climbing guest."));

void ADCCCharacterBase::TickClimbMovementCosmetic(float DeltaSeconds)
{
	if (!ActiveClimbPoint || !Stats)
	{
		return;
	}

	UDCCRuleset* Ruleset = Stats->GetRuleset();
	if (!Ruleset)
	{
		return;
	}

	if (bCrawling && TickLedgeCrawl(DeltaSeconds))
	{
		return; // the server ends the crawl and puts us on top
	}

	const bool bMoving = bClimbInputUp != bClimbInputDown;
	if (!bMoving)
	{
		const FVector Hold = ActiveClimbPoint->GetAttachLocationFor(this, GetActorLocation().Z);
		if (FVector::DistSquared2D(Hold, GetActorLocation()) > 1.0f)
		{
			SetActorLocation(ClimbStepToward(Hold, DeltaSeconds));
		}
		return;
	}

	const int32 ClimbRank = Skills ? Skills->GetSkillRank(ActiveClimbPoint->ClimbSkillId) : 0;
	const float Speed = Ruleset->GetClimbSpeed(Stats->GetEnhanced(), ClimbRank);
	const float Direction = bClimbInputUp ? 1.0f : -1.0f;

	// Deliberately no stamina, achievement, quest or "reached the top" logic
	// here - all of that is server-authoritative and arrives back through
	// ActiveClimbPoint/Client_SyncClimbLocation. Clamping to GetTopZ() just
	// stops this local guess from overshooting past the ledge while it waits
	// for the real dismount to land.
	// Only a step that followed one on the previous frame compares heights: a new climb, a pause or a hold starts fresh.
	const bool bContinuing = ClimbDbgFrames > 0 && GFrameCounter == ClimbStepFrame + 1;
	if (!bContinuing)
	{
		ClimbDbgFrames = 0;
	}
	ClimbStepFrame = GFrameCounter;
	const float Drift = ClimbDbgFrames > 0 ? GetActorLocation().Z - ClimbDbgLastZ : 0.0f;
	if (ClimbDbgFrames > 0)
	{
		ClimbDbgLost += Drift; // anything that moved us between our own steps
		if (GClimbDbgFrameLogs > 0)
		{
			--GClimbDbgFrameLogs;
			UE_LOG(LogTemp, Log, TEXT("[DCC ClimbDbg] frame dt %.4f drift %+.2f z %.1f"), DeltaSeconds, Drift, GetActorLocation().Z);
		}
	}
	// The guest's own height wins (2026-12-05, Kyle's slow climb): something between our steps drags a guest's body
	// down at about 70% of the climb speed. A small drift is undone; a big jump (a real snap from the host) is kept.
	if (GClimbGuestHold && ClimbDbgFrames > 0 && Drift < 0.0f && Drift > -60.0f)
	{
		FVector Fixed = GetActorLocation();
		Fixed.Z = ClimbDbgLastZ;
		SetActorLocation(Fixed);
	}
	float NewZ = GetActorLocation().Z + (Speed * Direction * DeltaSeconds);
	NewZ = FMath::Clamp(NewZ, ActiveClimbPoint->GetBottomZ(), ActiveClimbPoint->GetTopZ());
	const float BeforeZ = GetActorLocation().Z;

	SetActorLocation(ClimbStepToward(ActiveClimbPoint->GetAttachLocationFor(this, NewZ), DeltaSeconds));

	ClimbDbgPlanned += GetActorLocation().Z - BeforeZ;
	ClimbDbgLastZ = GetActorLocation().Z;
	ClimbDbgTime += DeltaSeconds;
	if (++ClimbDbgFrames >= 2 && ClimbDbgTime >= 1.0f && GClimbDbgSummary)
	{
		const UCharacterMovementComponent* DbgMove = GetCharacterMovement();
		UE_LOG(LogTemp, Log, TEXT("[DCC ClimbDbg] %s guest step: %d frames in %.2fs, own steps %+.0f cm (speed %.0f), moved back between steps %+.0f cm, mode %d vel %s accel %s input %s maxfly %.0f rootmotion %d"),
			*GetName(), ClimbDbgFrames, ClimbDbgTime, ClimbDbgPlanned, Speed, ClimbDbgLost,
			DbgMove ? int32(DbgMove->MovementMode.GetValue()) : -1,
			DbgMove ? *DbgMove->Velocity.ToCompactString() : TEXT("-"), DbgMove ? *DbgMove->GetCurrentAcceleration().ToCompactString() : TEXT("-"),
			*GetPendingMovementInputVector().ToCompactString(), DbgMove ? DbgMove->MaxFlySpeed : 0.0f, IsPlayingRootMotion() ? 1 : 0);
		ClimbDbgPlanned = ClimbDbgLost = ClimbDbgTime = 0.0f;
		ClimbDbgFrames = 1;
	}
}

bool ADCCCharacterBase::BeginLedgeCrawl(const FHitResult& Underside)
{
	UWorld* World = GetWorld();
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	if (!World || !Capsule || !ActiveClimbPoint)
	{
		return false;
	}
	const float R = Capsule->GetScaledCapsuleRadius();
	const float H = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Here = GetActorLocation();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DCCLedgeCrawl), false, this);

	// Outward, away from the wall.
	FVector Out = ActiveClimbPoint->IsWallPlane()
		? ActiveClimbPoint->WallNormal
		: (Here - ActiveClimbPoint->GetActorLocation()).GetSafeNormal2D();
	Out.Z = 0.0f;
	Out = Out.GetSafeNormal();
	if (Out.IsNearlyZero())
	{
		return false;
	}

	// The ledge's top, straight above us.
	FHitResult Top;
	// 0.85, not 0.6: a 45-degree overhang wedge is not a top you can crawl onto (2026-11-13).
	// From just above what we bumped into (a ledge slab is 2 m thick), not 4 m over our head: a start
	// point inside the next rock up reported a fake, perfectly flat "top" (2026-11-13). A hit that
	// starts inside something is never a top.
	const float TopStart = FMath::Max(Here.Z + H, Underside.ImpactPoint.Z) + 280.0f;
	if (!World->LineTraceSingleByChannel(Top, FVector(Here.X, Here.Y, TopStart), Here, ECC_WorldStatic, Params)
		|| Top.bStartPenetrating || Top.ImpactNormal.Z < 0.85f)
	{
		UE_LOG(LogTemp, Verbose, TEXT("[DCC Crawl] no flat top above %s (hit %d, %s, normal %s)"), *Here.ToCompactString(),
			Top.bBlockingHit, Top.GetActor() ? *Top.GetActor()->GetName() : TEXT("-"), *Top.ImpactNormal.ToCompactString());
		return false;
	}
	const float TopZ = Top.ImpactPoint.Z;

	// How far it sticks out: step outward along its top until there is no top.
	float Edge = 0.0f;
	for (float D = 40.0f; D <= 700.0f; D += 40.0f)
	{
		const FVector Probe = Here + Out * D;
		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, FVector(Probe.X, Probe.Y, TopZ + 60.0f), FVector(Probe.X, Probe.Y, TopZ - 40.0f), ECC_WorldStatic, Params))
		{
			break;
		}
		Edge = D;
	}
	// Then to 5 cm, so the way round never grazes the lip (DCC.ClimbTest caught that).
	for (float D = Edge + 5.0f; D < Edge + 40.0f; D += 5.0f)
	{
		const FVector Probe = Here + Out * D;
		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, FVector(Probe.X, Probe.Y, TopZ + 60.0f), FVector(Probe.X, Probe.Y, TopZ - 40.0f), ECC_WorldStatic, Params))
		{
			break;
		}
		Edge = D;
	}
	const float Clear = Edge + R + 30.0f;

	// Where to end up: on top, near the wall (or mid-ledge if that is blocked).
	FVector Stand = FVector::ZeroVector;
	for (const float D : { R + 70.0f, Edge * 0.5f, Edge - R })
	{
		const FVector Candidate(Here.X + Out.X * D, Here.Y + Out.Y * D, TopZ + H + 4.0f);
		// Blocking only: an overlap volume (a supply chest's pickup sphere on the ledge) is not "in the way".
		if (!World->OverlapBlockingTestByChannel(Candidate, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(R, H - 2.0f), Params))
		{
			Stand = Candidate;
			break;
		}
	}
	if (Stand.IsZero())
	{
		{
			TArray<FOverlapResult> Blockers;
			const FVector Probe(Here.X + Out.X * (R + 70.0f), Here.Y + Out.Y * (R + 70.0f), TopZ + H + 4.0f);
			World->OverlapMultiByChannel(Blockers, Probe, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(R, H - 2.0f), Params);
			FString Names;
			for (const FOverlapResult& O : Blockers) { if (O.bBlockingHit && O.GetActor()) { Names += O.GetActor()->GetName() + TEXT(" "); } }
			UE_LOG(LogTemp, Verbose, TEXT("[DCC Crawl] nowhere to stand on top at %s (edge %.0f, top %.0f from %s): blocked by %s"),
				*Here.ToCompactString(), Edge, TopZ, Top.GetActor() ? *Top.GetActor()->GetName() : TEXT("-"), *Names);
		}
		return false;
	}

	// Out along the underside, up around the lip, in over the top - with the
	// corners rounded, so it reads as crawling over rock, not sliding on rails.
	const FVector Under = Here + Out * Clear;
	const FVector Over(Under.X, Under.Y, TopZ + H + 6.0f); // just clears the lip: no floating above the top
	TArray<FVector> Path;
	Path.Add(Here);
	Path.Add(Here + Out * (Clear * 0.55f) - FVector(0, 0, 15.0f));
	Path.Add(Under - Out * 20.0f - FVector(0, 0, 15.0f));
	Path.Add(Under + FVector(0, 0, (Over.Z - Under.Z) * 0.35f));
	Path.Add(Under + FVector(0, 0, (Over.Z - Under.Z) * 0.75f) - Out * 10.0f);
	Path.Add(Over - Out * 45.0f);
	Path.Add(FMath::Lerp(Over, Stand, 0.55f) + FVector(0, 0, 2.0f));
	Path.Add(Stand);

	CrawlPath = Path;
	CrawlDistance = 0.0f;
	bCrawling = true;
	if (!IsLocallyControlled())
	{
		Client_BeginLedgeCrawl(Path);
	}
	return true;
}

bool ADCCCharacterBase::BeginOverhangScramble(const FHitResult& Underside)
{
	UWorld* World = GetWorld();
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	if (!World || !Capsule || !ActiveClimbPoint)
	{
		return false;
	}
	const float R = Capsule->GetScaledCapsuleRadius();
	const float H = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Here = GetActorLocation();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DCCOverhangScramble), false, this);
	const FCollisionShape Body = FCollisionShape::MakeCapsule(R - 2.0f, H - 2.0f);

	FVector Out = ActiveClimbPoint->IsWallPlane()
		? ActiveClimbPoint->WallNormal
		: (Here - ActiveClimbPoint->GetActorLocation()).GetSafeNormal2D();
	Out.Z = 0.0f;
	Out = Out.GetSafeNormal();
	if (Out.IsNearlyZero())
	{
		return false;
	}

	// Where the wall takes us again: the first hold above the rock with room for a body. Up to 9 m.
	const float Top = ActiveClimbPoint->GetTopZ();
	FVector Resume = FVector::ZeroVector;
	for (float Z = FMath::Max(Here.Z + 60.0f, Underside.ImpactPoint.Z + H * 0.5f); Z <= FMath::Min(Here.Z + 900.0f, Top); Z += 25.0f)
	{
		const FVector Hold = ActiveClimbPoint->GetAttachLocationFor(this, Z);
		if (!World->OverlapBlockingTestByChannel(Hold, FQuat::Identity, ECC_Pawn, Body, Params))
		{
			Resume = Hold + FVector(0, 0, 40.0f);
			break;
		}
	}
	if (Resume.IsZero())
	{
		UE_LOG(LogTemp, Log, TEXT("[DCC Climb] scramble: no wall above %s (top %.0f)"), *Here.ToCompactString(), Top);
		return false;
	}

	// How far out to swing: the nearest distance where out, up and back in are all clear. A slightly slimmer body
	// for the checks, and a hit we start inside (the rock we are pressed against) does not count: both used to
	// refuse every way round. A dip first lets the swing clear a rock whose nose hangs low.
	const FCollisionShape Slim = FCollisionShape::MakeCapsule(R - 8.0f, H - 8.0f);
	auto Blocked = [&](const FVector& From, const FVector& To)
	{
		FHitResult Hit;
		return World->SweepSingleByChannel(Hit, From, To, FQuat::Identity, ECC_Pawn, Slim, Params) && !Hit.bStartPenetrating;
	};
	for (float D = 60.0f; D <= 900.0f; D += 40.0f) // a ledge slab is 5.6 m deep
	{
		for (const float Dip : { 0.0f, 60.0f, 140.0f })
		{
			const FVector Low = Here - FVector(0, 0, Dip);
			const FVector Away = Low + Out * D;
			const FVector AwayHigh(Resume.X + Out.X * D, Resume.Y + Out.Y * D, Resume.Z);
			if ((Dip > 0.0f && Blocked(Here, Low)) || Blocked(Low, Away) || Blocked(Away, AwayHigh) || Blocked(AwayHigh, Resume))
			{
				continue;
			}
			TArray<FVector> Path;
			Path.Add(Here);
			if (Dip > 0.0f)
			{
				Path.Add(Low);
			}
			Path.Add(Low + Out * (D * 0.6f));
			Path.Add(Away + FVector(0, 0, (Resume.Z - Low.Z) * 0.2f));
			Path.Add(FMath::Lerp(Away, AwayHigh, 0.85f));
			Path.Add(AwayHigh - Out * (D * 0.4f) + FVector(0, 0, 10.0f));
			Path.Add(Resume);
			CrawlPath = Path;
			CrawlDistance = 0.0f;
			bCrawling = true;
			bCrawlKeepsGrip = true;
			if (!IsLocallyControlled())
			{
				Client_BeginLedgeCrawl(Path);
			}
			UE_LOG(LogTemp, Log, TEXT("[DCC Climb] scramble around %s: out %.0f cm, dip %.0f, up %.0f cm"),
				*GetNameSafe(Underside.GetActor()), D, Dip, Resume.Z - Here.Z);
			return true;
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Climb] scramble: no clear way round %s at %s"), *GetNameSafe(Underside.GetActor()), *Here.ToCompactString());
	return false;
}

void ADCCCharacterBase::Client_BeginLedgeCrawl_Implementation(const TArray<FVector>& Path)
{
	CrawlPath = Path;
	CrawlDistance = 0.0f;
	bCrawling = true;
}

bool ADCCCharacterBase::TickLedgeCrawl(float DeltaSeconds)
{
	if (!bCrawling || CrawlPath.Num() < 2)
	{
		bCrawling = false;
		return false;
	}
	// Along the path at a little over twice the climber's wall speed (it is a short
	// scramble, not a pitch): a novice takes a few seconds over an outcrop, an expert ~1.
	const float Speed = FMath::Clamp(GetClimbSpeedNow() * 2.2f, 120.0f, 420.0f);
	CrawlDistance += Speed * DeltaSeconds;

	float Remaining = CrawlDistance;
	for (int32 i = 1; i < CrawlPath.Num(); ++i)
	{
		const float Segment = FVector::Dist(CrawlPath[i - 1], CrawlPath[i]);
		if (Remaining <= Segment)
		{
			SetActorLocation(FMath::Lerp(CrawlPath[i - 1], CrawlPath[i], Segment > 0.0f ? Remaining / Segment : 1.0f));
			// The last stretch is standing up, so it eases the tilt off rather than leaning into it.
			CrawlDirection = i == CrawlPath.Num() - 1 ? FVector::ZeroVector : (CrawlPath[i] - CrawlPath[i - 1]).GetSafeNormal();
			return true;
		}
		Remaining -= Segment;
	}

	// Over. The server stands the climber on top and tells their machine.
	bCrawling = false;
	const FVector Stand = CrawlPath.Last();
	SetActorLocation(Stand);
	if (bCrawlKeepsGrip)
	{
		// An overhang scramble ends back on the wall, still climbing. The climber's own machine played the same
		// path to the same point (Client_BeginLedgeCrawl), so there is nothing to sync; Client_SyncClimbLocation
		// would also switch their movement to falling.
		bCrawlKeepsGrip = false;
		return false;
	}
	if (HasAuthority())
	{
		Server_ReleaseClimb_Implementation();
		SetActorLocation(Stand);
		NoRegrabUntil = GetWorld()->GetTimeSeconds() + 1.2;
		if (UCharacterMovementComponent* Movement = GetCharacterMovement())
		{
			Movement->SetMovementMode(MOVE_Walking);
			Movement->bJustTeleported = true;
		}
		FallPeakZ = Stand.Z;
		if (!IsLocallyControlled())
		{
			NoteHostMoved();
			Client_SyncClimbLocation(Stand, true);
		}
	}
	return false;
}

FVector ADCCCharacterBase::ClimbStepToward(const FVector& Target, float DeltaSeconds) const
{
	const FVector Here = GetActorLocation();
	FVector Flat(Target.X - Here.X, Target.Y - Here.Y, 0.0f);
	const float MaxStep = 700.0f * DeltaSeconds;
	if (Flat.SizeSquared() > MaxStep * MaxStep)
	{
		Flat = Flat.GetSafeNormal() * MaxStep;
	}
	return FVector(Here.X + Flat.X, Here.Y + Flat.Y, Target.Z);
}

void ADCCCharacterBase::Client_SyncClimbLocation_Implementation(FVector NewLocation, bool bLandOnGround)
{
	SetActorLocation(NewLocation);

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->SetMovementMode(bLandOnGround ? MOVE_Walking : MOVE_Falling);
		Movement->bJustTeleported = true;
	}
}

void ADCCCharacterBase::SetSprintInput(bool bWantsToSprint)
{
	if (HasAuthority())
	{
		Server_SetSprinting_Implementation(bWantsToSprint);
		return;
	}

	// Applied locally as well as sent, so the local player's movement responds on
	// the frame they pressed the key rather than after a round trip.
	bIsSprinting = bWantsToSprint;
	ApplyDerivedMovementSpeed();

	Server_SetSprinting(bWantsToSprint);
}

void ADCCCharacterBase::Server_SetSprinting_Implementation(bool bNewSprinting)
{
	if (bIsSprinting == bNewSprinting)
	{
		return;
	}

	bIsSprinting = bNewSprinting;
	ApplyDerivedMovementSpeed();
}

void ADCCCharacterBase::OnRep_Sprinting()
{
	ApplyDerivedMovementSpeed();
}

void ADCCCharacterBase::ToggleMount()
{
	if (HasAuthority())
	{
		Server_ToggleMount_Implementation();
		return;
	}

	Server_ToggleMount();
}

void ADCCCharacterBase::Server_ToggleMount_Implementation()
{
	// Silently refused for a Class that never granted GrantsMount, same as
	// pressing 1-5 with no Skill in that slot does nothing rather than erroring.
	float MoveSpeedBonus = 0.0f;
	FText Label;
	if (!Class || !Class->GetMountBenefit(MoveSpeedBonus, Label))
	{
		return;
	}

	bIsMounted = !bIsMounted;
	ApplyDerivedMovementSpeed();
}

void ADCCCharacterBase::OnRep_Mounted()
{
	ApplyDerivedMovementSpeed();
}

void ADCCCharacterBase::TickStamina(float DeltaSeconds)
{
	UDCCRuleset* Ruleset = Stats ? Stats->GetRuleset() : nullptr;
	if (!Stats || !Ruleset)
	{
		return;
	}

	const int32 ClimbRank = (Skills && ActiveClimbPoint)
		? Skills->GetSkillRank(ActiveClimbPoint->ClimbSkillId)
		: 0;

	const int32 AthleticsRank = Skills ? Skills->GetSkillRank(TEXT("Athletics")) : 0;

	// Excess over the threshold, not raw mass - GetStaminaRegenRate treats
	// this as "how overloaded", already net of what Heavy Armor Training buys
	// back, so it never has to re-derive the threshold itself.
	const int32 HeavyArmorTrainingRank = Skills ? Skills->GetSkillRank(TEXT("HeavyArmorTraining")) : 0;
	const float EquippedMassKg = Equipment ? Equipment->GetTotalEquippedMass() : 0.0f;
	const float ExcessMassKg = FMath::Max(0.0f, EquippedMassKg - Ruleset->GetEncumbranceThresholdKg(HeavyArmorTrainingRank));

	bool bExerting = false;

	if (ActiveClimbPoint)
	{
		bExerting = true;
		StaminaGroundedFor = 0.0f;

		// Crawling over a ledge: follow the path; it costs climbing stamina as usual.
		if (bCrawling)
		{
			const float Fair = ClimbStaminaReferenceMax > 0.0f && Stats->MaxStamina > 0.0f ? Stats->MaxStamina / ClimbStaminaReferenceMax : 1.0f;
			const float Pack = (Wallet && Wallet->WornIn(DCCCosmetics::Back) == FName(TEXT("TrailPack"))) ? 0.80f : 1.0f;
			Stats->ConsumeStamina(Ruleset->GetClimbStaminaCost(ClimbRank) * FMath::Max(0.0f, ClimbStaminaMultiplier) * Pack * Fair * DeltaSeconds);
			TickLedgeCrawl(DeltaSeconds);
			return;
		}

		// Around a corner instead of letting go (2026-11-18). An outside corner is a
		// miss behind you: step along the way you are travelling and take the new face.
		// An inside corner is a wall ahead whose normal is not this face.
		if (HasAuthority() && ActiveClimbPoint->IsWallPlane() && !ActiveClimbPoint->bRope) // a rope has no rock to read
		{
			const FVector Hold = ActiveClimbPoint->GetAttachLocationFor(this, GetActorLocation().Z);
			const float Gap = FVector::Dist2D(Hold, GetActorLocation());
			// Still stepping onto the face. The chest trace is only about a metre
			// and misses until the body arrives, which dropped a guest on the
			// same frame the climb started. Solo play is already against the rock.
			if (Gap > 60.0f)
			{
				SetActorLocation(ClimbStepToward(Hold, DeltaSeconds));
			}
			else
			{
			FCollisionQueryParams WallQuery(SCENE_QUERY_STAT(DCCClimbEdge), false, this);
			const float Radius = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleRadius() : 35.0f;
			const float Reach = Radius + 90.0f;
			const FVector At = GetActorLocation();
			const FVector N = ActiveClimbPoint->WallNormal.GetSafeNormal();
			FHitResult WallHit;
			const bool bChest = GetWorld()->LineTraceSingleByChannel(WallHit, At + FVector(0, 0, 40), At + FVector(0, 0, 40) - N * Reach, ECC_WorldStatic, WallQuery);
			const bool bWaist = GetWorld()->LineTraceSingleByChannel(WallHit, At - FVector(0, 0, 30), At - FVector(0, 0, 30) - N * Reach, ECC_WorldStatic, WallQuery);
			// Follow the rock's depth (2026-11-30, Zoe: "climbing can sometimes clip the player into the wall"). The face was
			// a flat plane fixed where you grabbed it, and a ledge or slab standing out higher up was inside that plane, so
			// you climbed into it. Read the rock at head, chest and waist and hold off whichever stands out most.
			{
				float MostOut = 0.0f;
				FVector MostPoint = FVector::ZeroVector;
				bool bAny = false;
				for (const float Up : { 110.0f, 40.0f, -30.0f })
				{
					FHitResult Rock;
					const FVector S = At + FVector(0, 0, Up);
					if (GetWorld()->LineTraceSingleByChannel(Rock, S + N * 120.0f, S - N * Reach, ECC_WorldStatic, WallQuery) && FMath::Abs(Rock.ImpactNormal.Z) <= 0.7f
						&& FVector::DotProduct(Rock.ImpactNormal.GetSafeNormal2D(), N) > 0.7f) // rock facing you, not a tunnel's side wall
					{
						const float OutBy = FVector::DotProduct(Rock.ImpactPoint - ActiveClimbPoint->WallPoint, N);
						if (!bAny || OutBy > MostOut)
						{
							MostOut = OutBy;
							MostPoint = Rock.ImpactPoint;
							bAny = true;
						}
					}
				}
				if (bAny && FMath::Abs(MostOut) > 4.0f && FMath::Abs(MostOut) < 160.0f)
				{
					// The plane keeps its facing; only its depth follows the rock, a few cm a frame so nothing snaps.
					ActiveClimbPoint->WallPoint += N * FMath::Clamp(MostOut, -6.0f, 12.0f);
				}
			}
			FVector Travel = GetVelocity();
			Travel.Z = 0.0f;
			Travel = FVector::VectorPlaneProject(Travel, N).GetSafeNormal();

			auto AdoptFace = [&](const FVector& NewNormal, const FVector& Point)
			{
				ActiveClimbPoint->WallNormal = NewNormal.GetSafeNormal();
				ActiveClimbPoint->WallPoint = Point;
				const FVector Hold = ActiveClimbPoint->GetAttachLocationFor(this, GetActorLocation().Z);
				SetActorLocation(Hold);
				SetActorRotation(FRotator(0.0f, ActiveClimbPoint->WallNormal.Rotation().Yaw + 180.0f, 0.0f));
				UE_LOG(LogTemp, Log, TEXT("[DCC Climb] wrapped onto a new face at %s"), *Point.ToString());
			};

			if (!bChest && !bWaist)
			{
				// An opening (a cave or mine mouth) is not an outside corner (2026-11-30, Zoe: "when entering the cave
				// entrance, I flip around, and get stuck inside the wall"): with rock a few metres further in, wrapping
				// would put you on the tunnel's side wall. Let go instead, at the mouth.
				{
					FHitResult Deep, SideA, SideB;
					const FVector Chest = At + FVector(0, 0, 40);
					const FVector Along = FVector::CrossProduct(N, FVector::UpVector).GetSafeNormal();
					const FVector Inside = Chest - N * (Radius + 60.0f);
					const bool bBack = GetWorld()->LineTraceSingleByChannel(Deep, Chest, Chest - N * 700.0f, ECC_WorldStatic, WallQuery);
					const bool bWalls = GetWorld()->LineTraceSingleByChannel(SideA, Inside, Inside + Along * 320.0f, ECC_WorldStatic, WallQuery)
						&& GetWorld()->LineTraceSingleByChannel(SideB, Inside, Inside - Along * 320.0f, ECC_WorldStatic, WallQuery);
					if (bBack || bWalls)
					{
						UE_LOG(LogTemp, Log, TEXT("[DCC Climb] %s reached an opening (%s): letting go, not wrapping."), *GetName(),
							bWalls ? TEXT("rock both sides") : TEXT("rock further in"));
						Server_ReleaseClimb_Implementation();
						return;
					}
				}
				bool bFound = false;
				if (!Travel.IsNearlyZero())
				{
					const FVector Step = At + Travel * (Radius + 50.0f);
					FHitResult Corner;
					if (GetWorld()->LineTraceSingleByChannel(Corner, Step + Travel * 30.0f, Step - Travel * (Reach + 80.0f), ECC_WorldStatic, WallQuery)
						&& FMath::Abs(Corner.ImpactNormal.Z) <= 0.5f)
					{
						AdoptFace(Corner.ImpactNormal, Corner.ImpactPoint);
						bFound = true;
					}
				}
				if (!bFound)
				{
					UE_LOG(LogTemp, Log, TEXT("[DCC Climb] %s lost the wall (%.0f cm off the face)."), *GetName(), Gap);
					Server_ReleaseClimb_Implementation();
					return;
				}
			}
			else if (!Travel.IsNearlyZero())
			{
				FHitResult Ahead;
				const FVector Chest = At + FVector(0, 0, 40);
				if (GetWorld()->LineTraceSingleByChannel(Ahead, Chest, Chest + Travel * (Radius + 60.0f), ECC_WorldStatic, WallQuery)
					&& FMath::Abs(Ahead.ImpactNormal.Z) <= 0.5f
					&& FVector::DotProduct(Ahead.ImpactNormal.GetSafeNormal(), N) < 0.45f)
				{
					AdoptFace(Ahead.ImpactNormal, Ahead.ImpactPoint);
				}
			}
			}
		}

		// Ease onto the wall (see ClimbStepToward) even while hanging still.
		{
			const FVector Hold = ActiveClimbPoint->GetAttachLocationFor(this, GetActorLocation().Z);
			if (FVector::DistSquared2D(Hold, GetActorLocation()) > 1.0f)
			{
				SetActorLocation(ClimbStepToward(Hold, DeltaSeconds));
			}
		}

		// Sideways counts as climbing too (2026-11-14): traversing a face is work, not a free float.
		const bool bTraversing = GetVelocity().Size2D() > 15.0f;
		const bool bMoving = bClimbInputUp != bClimbInputDown || bTraversing;
		const float Pack = (Wallet && Wallet->WornIn(DCCCosmetics::Back) == FName(TEXT("TrailPack"))) ? 0.80f : 1.0f;
		float Cost = (bMoving
			? Ruleset->GetClimbStaminaCost(ClimbRank)
			: Ruleset->GetClingStaminaCost(ClimbRank)) * FMath::Max(0.0f, ClimbStaminaMultiplier) * Pack;
		// Climbing abilities by rank (Skills/DCCSkillMilestones.h).
		ClimbStillFor = bMoving ? 0.0f : ClimbStillFor + DeltaSeconds;
		const bool bDescending = bMoving && bClimbInputDown && !bClimbInputUp;
		if (!bMoving && ClimbRank >= DCCSkillMilestones::ClingRestRank && ClimbStillFor >= DCCSkillMilestones::ClingRestDelay)
		{
			Cost *= 0.5f; // Cling rest
		}
		if (bDescending && ClimbRank >= DCCSkillMilestones::DescentRank)
		{
			Cost = 0.0f; // Controlled descent
		}
		if (ClimbStaminaReferenceMax > 0.0f && Stats->MaxStamina > 0.0f)
		{
			// The same share of anyone's bar per metre: a big bar costs proportionally more, and a faster
			// climber (Strength, Rank) pays per metre rather than finishing a pitch on fewer seconds of cost.
			// 0.70 makes a Rank 1 novice's bar last about 1.3 eight-metre pitches.
			const float Fair = Stats->MaxStamina / ClimbStaminaReferenceMax;
			Cost *= Fair * (bMoving ? FMath::Max(0.5f, GetClimbSpeedNow() / 46.0f) * 0.70f : 1.0f);
		}

		if (bMoving)
		{
			const float Speed = Ruleset->GetClimbSpeed(Stats->GetEnhanced(), ClimbRank)
				* (bDescending && ClimbRank >= DCCSkillMilestones::DescentRank ? DCCSkillMilestones::DescentSpeedScale : 1.0f);
			const float Direction = bClimbInputUp ? 1.0f : -1.0f;

			const float PreviousZ = GetActorLocation().Z;

			float NewZ = PreviousZ + (Speed * Direction * DeltaSeconds);
			NewZ = FMath::Clamp(NewZ, ActiveClimbPoint->GetBottomZ(), ActiveClimbPoint->GetTopZ());

			// Swept, not teleported (2026-11-13): climbing used to pass straight
			// through ledges and anything else on the face, and the movement
			// component then shoved the capsule back out - the jitter.
			const FVector Target = ClimbStepToward(ActiveClimbPoint->GetAttachLocationFor(this, NewZ), DeltaSeconds);
			if (UCapsuleComponent* Capsule = GetCapsuleComponent())
			{
				FCollisionQueryParams Sweep(SCENE_QUERY_STAT(DCCClimbSweep), false, this);
				FHitResult Blocked;
				if (GetWorld()->SweepSingleByChannel(Blocked, GetActorLocation(), Target, FQuat::Identity, ECC_Pawn,
					FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius() - 2.0f, Capsule->GetScaledCapsuleHalfHeight() - 2.0f), Sweep))
				{
					// Climbing up into the underside of a ledge: crawl out, around and over it.
					// Also when the hit is the ledge's side corner rather than its flat
					// underside (climbing up beside an outcrop): anything struck above our
					// middle counts. DCC.ClimbTest stalled 9 m up a face on exactly that.
					const bool bFromBelow = Blocked.ImpactNormal.Z < -0.3f
						|| Blocked.ImpactPoint.Z > GetActorLocation().Z + Capsule->GetScaledCapsuleHalfHeight() * 0.5f;
					if (Direction > 0.0f && bFromBelow && BeginLedgeCrawl(Blocked))
					{
						return;
					}
					// No flat top: an overhang or an odd-shaped rock. Scramble out around it, still on the wall.
					if (Direction > 0.0f && bFromBelow && HasAuthority() && GetWorld()->GetTimeSeconds() >= ScrambleRetryAt)
					{
						ScrambleRetryAt = GetWorld()->GetTimeSeconds() + 0.5;
						if (BeginOverhangScramble(Blocked))
						{
							return;
						}
					}
					// Anything else in the way (a ledge below, an overhang with no room): hold still.
					NewZ = PreviousZ;
				}
				else
				{
					SetActorLocation(Target);
				}
			}

			// Climbing down to the ground steps off the wall.
			if (Direction < 0.0f && NewZ <= ActiveClimbPoint->GetBottomZ() + 100.0f)
			{
				Server_ReleaseClimb_Implementation();
				return;
			}

			// Accumulated in centimetres and banked a metre at a time, because
			// recording a fractional metre every frame would only ever add zero.
			ClimbDistanceAccumulator += FMath::Abs(NewZ - PreviousZ);
			if (ClimbDistanceAccumulator >= 100.0f)
			{
				const int32 WholeMetres = FMath::FloorToInt32(ClimbDistanceAccumulator / 100.0f);

				UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::MetresClimbed, WholeMetres);
				UDCCQuestComponent::NotifyEvent(this, EDCCObjectiveType::Climb, NAME_None, WholeMetres);

				ClimbDistanceAccumulator -= WholeMetres * 100.0f;
			}

			// Reaching the lip finishes the climb rather than leaving the player
			// stuck at the top holding a button with nothing left to climb.
			if (NewZ >= ActiveClimbPoint->GetTopZ() - 1.0f)
			{
				const FVector Dismount = ActiveClimbPoint->GetDismountLocation(this);

				ADCCGameState::Log(this, EDCCLogCategory::Encounter, FText::Format(
					NSLOCTEXT("DCC", "ClimbTop", "{0} hauls themselves over the top."),
					FText::FromString(GetName())));

				Server_ReleaseClimb_Implementation();
				SetActorLocation(Dismount);
				NoRegrabUntil = GetWorld()->GetTimeSeconds() + 1.2;

				if (UCharacterMovementComponent* Movement = GetCharacterMovement())
				{
					Movement->SetMovementMode(MOVE_Walking);
					Movement->bJustTeleported = true;
				}

				// Dismount is a raw SetActorLocation, same as the climb-start
				// attach - which, same as there, never reaches the climbing
				// player's OWN client via ordinary replication. Left alone,
				// that client would sit near the ledge (wherever
				// TickClimbMovementCosmetic last put it) until a movement-error
				// correction eventually dragged it to the real dismount spot -
				// which is what "top doesn't match the floor" / "drops off the
				// side" looked like from the climber's own screen. See
				// Client_SyncClimbLocation's header comment for the full story.
				if (!IsLocallyControlled())
				{
					NoteHostMoved();
					Client_SyncClimbLocation(Dismount, true);
				}

				return;
			}
		}

		if (!Stats->ConsumeStamina(Cost * DeltaSeconds))
		{
			// Second grip (Climbing rank 7): once a minute, empty arms find one more hold.
			const double GripNow = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
			if (ClimbRank >= DCCSkillMilestones::SecondGripRank && GripNow >= SecondGripReadyAt)
			{
				SecondGripReadyAt = GripNow + DCCSkillMilestones::SecondGripCooldown;
				Stats->RecoverStamina(Stats->MaxStamina * DCCSkillMilestones::SecondGripRefill);
				Client_ShowClimbNotice(NSLOCTEXT("DCC", "SecondGrip", "Second grip! Your arms find one more hold. (Climbing rank 7, once a minute.)"));
				return;
			}
			// Arms gave out. Falling is the honest outcome, and the reason the
			// stamina bar is worth watching.
			ADCCGameState::Log(this, EDCCLogCategory::Encounter, FText::Format(
				NSLOCTEXT("DCC", "ClimbFall", "{0}'s grip fails. Gravity is a sponsor."),
				FText::FromString(GetName())));

			Server_ReleaseClimb_Implementation();
		}
	}
	else if (bIsSprinting)
	{
		// Only charge for sprinting that is actually happening: holding Shift
		// while standing still should not drain anything.
		if (GetVelocity().Size2D() > 10.0f)
		{
			bExerting = true;

			if (Skills)
			{
				Skills->MarkSkillUsed(TEXT("Athletics"));
			}

			if (!Stats->ConsumeStamina(
				Ruleset->GetSprintStaminaCost(Stats->GetEnhanced(), AthleticsRank) * DeltaSeconds))
			{
				Server_SetSprinting_Implementation(false);
			}
		}
	}

	// Recovery waits until the feet are actually down, and stays off through a short stall tap.
	// Letting go against the rock used to refill the bar in the air, so a climber could
	// grab, stall, and grab again all the way up the face.
	UCharacterMovementComponent* Move = GetCharacterMovement();
	const bool bFeetDown = Move && Move->IsMovingOnGround() && !Move->IsFalling();
	if (!bFeetDown)
	{
		StaminaGroundedFor = 0.0f;
	}
	else if (!bExerting)
	{
		StaminaGroundedFor += DeltaSeconds;
	}

	if (!bExerting && bFeetDown && StaminaGroundedFor >= 0.85f)
	{
		const float Fair = ClimbStaminaReferenceMax > 0.0f && Stats->MaxStamina > 0.0f ? Stats->MaxStamina / ClimbStaminaReferenceMax : 1.0f;
		const float Halo = (Wallet && Wallet->WornIn(DCCCosmetics::Aura) == FName(TEXT("UsedHalo"))) ? 1.25f : 1.0f;
		// On the mountain, a ledge you reached still refills, just not in one breath.
		// A camp (the arena sets the multiplier to 2) stays the fast rest.
		const float Ledge = (ClimbStaminaReferenceMax > 0.0f && StaminaRegenMultiplier < 1.5f) ? 0.55f : 1.0f;
		Stats->RecoverStamina(
			Ruleset->GetStaminaRegenRate(Stats->GetEnhanced(), AthleticsRank, ExcessMassKg) * FMath::Max(0.0f, StaminaRegenMultiplier) * Halo * Fair * Ledge * DeltaSeconds);
	}
}

bool ADCCCharacterBase::IsHostileNearby() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const float RadiusSquared = FMath::Square(CombatProximityRadius);

	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		const ADCCCharacterBase* Other = *It;

		// Corpses and downed enemies do not count - a room full of things you
		// already killed is not a fight, and treating it as one would put the
		// confirmation step in front of every post-battle conversation.
		if (!Other || Other == this || !Other->IsAlive() || Other->IsDowned())
		{
			continue;
		}

		if (!IsHostileTo(Other))
		{
			continue;
		}

		if (FVector::DistSquared(GetActorLocation(), Other->GetActorLocation()) <= RadiusSquared)
		{
			return true;
		}
	}

	return false;
}

ADCCCharacterBase* ADCCCharacterBase::GetPendingTalkTarget() const
{
	const UWorld* World = GetWorld();
	if (!PendingTalkTarget || !World || World->GetTimeSeconds() > PendingTalkExpiry)
	{
		return nullptr;
	}

	return PendingTalkTarget;
}

AActor* ADCCCharacterBase::SweepForInteractionCandidate() const
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	UWorld* World = GetWorld();
	if (!PC || !World)
	{
		return nullptr;
	}

	FVector CameraLocation;
	FRotator CameraRotation;
	PC->GetPlayerViewPoint(CameraLocation, CameraRotation);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	// A generous sphere sweep, matching the fist bump. Starting a conversation
	// (or opening a loot menu) should not require better aim than swinging at
	// someone does.
	//
	// Visibility rather than Pawn: ApplyCollapsedBody explicitly sets a
	// ragdolled corpse's mesh to ECR_Ignore on ECC_Pawn (so a dead body's
	// flailing limbs cannot shove a living character around) and disables the
	// capsule outright. That is correct for movement collision and wrong for
	// this sweep - a Pawn-channel trace can never find a body to search, which
	// was the entire "can't loot corpses" bug. The corpse's mesh still blocks
	// Visibility (only Pawn was overridden to Ignore), and a living character's
	// capsule already blocks Visibility too, so this finds both without
	// changing what counts as a valid target. A chest's static mesh blocks
	// Visibility by default, so it needs no special casing here at all.
	FHitResult Hit;
	if (!World->SweepSingleByChannel(
		Hit, CameraLocation, CameraLocation + CameraRotation.Vector() * 2000.0f,
		FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(48.0f), Params))
	{
		return nullptr;
	}

	return Hit.GetActor();
}

ADCCCharacterBase* ADCCCharacterBase::FindInteractionTargetUnderCursor() const
{
	AActor* Hit = SweepForInteractionCandidate();
	ADCCCharacterBase* Target = Cast<ADCCCharacterBase>(Hit);

	// [DCC Talk] - diagnostic for the still-open "can't interact with allies"
	// report. Only fires on an E press that fails to open a conversation, which
	// is not every frame, so this is safe to leave live rather than pull once
	// the next PIE run has answered the question. Prints exactly which of the
	// four gates (nothing hit / not a character / hostile / out of range)
	// refused the attempt, so a repro no longer needs a theory - just a log
	// filtered on this tag.
	// A friend on the floor needs no aim (2026-12-05). The sweep runs along the camera, so it passes over a body lying
	// at your feet and hits whatever is behind it: in a two-copy test CJ stood over Zoe pressing E while she bled out.
	// With nobody to talk to in the sights (nothing, a wall, an enemy, someone already dead), the nearest downed friend in
	// reach is the target. Reach is to the body where it lies, not to the capsule it slid away from (2026-12-08).
	auto NearestDownedFriend = [this, Hit]() -> ADCCCharacterBase*
	{
		ADCCCharacterBase* Nearest = nullptr;
		float NearestDist = InteractionRange;
		for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
		{
			ADCCCharacterBase* Other = *It;
			if (Other && Other != this && Other->IsDowned() && !Other->IsDead() && !Other->IsHostileTo(this))
			{
				const float D = DistanceToBody(Other);
				if (D <= NearestDist)
				{
					NearestDist = D;
					Nearest = Other;
				}
			}
		}
		if (Nearest)
		{
			UE_LOG(LogTemp, Log, TEXT("[DCC Talk] %s: sweep hit %s, taking the downed friend %s at %.0f instead."),
				*GetActorNameOrLabel(), Hit ? *Hit->GetActorNameOrLabel() : TEXT("nothing"), *Nearest->GetActorNameOrLabel(), NearestDist);
		}
		return Nearest;
	};

	if (!Target || Target == this)
	{
		if (ADCCCharacterBase* Nearest = NearestDownedFriend())
		{
			return Nearest;
		}
		UE_LOG(LogTemp, Log, TEXT("[DCC Talk] %s: sweep hit %s - not a valid character."),
			*GetActorNameOrLabel(), Hit ? *Hit->GetActorNameOrLabel() : TEXT("nothing"));
		return nullptr;
	}

	// Two valid subjects, and the hostility rule only applies to the first: a
	// living friend to talk to, or a downed friend to pick up. A corpse is no
	// longer either - it opens the loot menu instead, via
	// FindLootTargetUnderCursor, so the conversation tree never has to know
	// what a body is.
	const bool bLivingFriend = Target->IsAlive() && !Target->IsDowned() && (!Target->IsHostileTo(this) || Target->CanParley());
	const bool bDownedFriend = Target->IsDowned() && !Target->IsHostileTo(this);

	if (!bLivingFriend && !bDownedFriend)
	{
		if (ADCCCharacterBase* Nearest = NearestDownedFriend())
		{
			return Nearest;
		}
		UE_LOG(LogTemp, Log,
			TEXT("[DCC Talk] %s: hit %s but refused - IsAlive=%d IsDowned=%d IsHostileTo=%d IsCrawler=%d (self IsCrawler=%d)."),
			*GetActorNameOrLabel(), *Target->GetActorNameOrLabel(),
			Target->IsAlive(), Target->IsDowned(), Target->IsHostileTo(this), Target->IsCrawler(), IsCrawler());
		return nullptr;
	}

	const float Distance = bDownedFriend ? DistanceToBody(Target) : FVector::Dist(GetActorLocation(), Target->GetActorLocation());
	if (Distance > InteractionRange)
	{
		UE_LOG(LogTemp, Log, TEXT("[DCC Talk] %s: hit %s but too far - %.0f > InteractionRange %.0f."),
			*GetActorNameOrLabel(), *Target->GetActorNameOrLabel(), Distance, InteractionRange);
		return nullptr;
	}

	return Target;
}

AActor* ADCCCharacterBase::FindLootTargetUnderCursor() const
{
	AActor* Hit = SweepForInteractionCandidate();
	if (!Hit || Hit == this)
	{
		return nullptr;
	}

	// A person only counts once they are dead outright - a living or downed
	// ally is IDCCLootSource-capable in the C++ type system (every character
	// implements the interface, for the corpse case) but is not actually loot
	// while they are still standing or still savable.
	if (const ADCCCharacterBase* AsCharacter = Cast<ADCCCharacterBase>(Hit))
	{
		if (AsCharacter->IsAlive() || AsCharacter->IsDowned())
		{
			return nullptr;
		}
	}

	if (!Hit->Implements<UDCCLootSource>())
	{
		return nullptr;
	}

	if (FVector::Dist(GetActorLocation(), Hit->GetActorLocation()) > InteractionRange)
	{
		return nullptr;
	}

	return Hit;
}

ADCCDialogueNPC* ADCCCharacterBase::FindDialogueNPCUnderCursor() const
{
	AActor* Hit = SweepForInteractionCandidate();
	ADCCDialogueNPC* Speaker = Cast<ADCCDialogueNPC>(Hit);
	if (Speaker && Speaker->IsDead())
	{
		Speaker = nullptr;
	}
	if (!Speaker)
	{
		// Nobody under the crosshair (a bench or a campfire was in the way, or the camera looked past them): the
		// nearest speaker in front of you within reach (2026-11-28, Zoe: "make it so that you can interact with the
		// npcs at the base camp more like normal NPCs"; Gus at the campfire never answered E).
		float Best = InteractionRange;
		for (TActorIterator<ADCCDialogueNPC> It(GetWorld()); It; ++It)
		{
			const FVector To = It->GetActorLocation() - GetActorLocation();
			const float Dist = To.Size2D();
			if (!It->IsDead() && Dist <= Best && FMath::Abs(To.Z) < 250.0f && FVector::DotProduct(To.GetSafeNormal2D(), GetActorForwardVector().GetSafeNormal2D()) > 0.2f)
			{
				Best = Dist;
				Speaker = *It;
			}
		}
		return Speaker;
	}

	if (FVector::Dist(GetActorLocation(), Speaker->GetActorLocation()) > InteractionRange)
	{
		return nullptr;
	}

	return Speaker;
}

ADCCLootBoxStation* ADCCCharacterBase::FindLootBoxStationUnderCursor() const
{
	AActor* Hit = SweepForInteractionCandidate();
	ADCCLootBoxStation* Station = Cast<ADCCLootBoxStation>(Hit);
	if (!Station)
	{
		return nullptr;
	}

	if (FVector::Dist(GetActorLocation(), Station->GetActorLocation()) > InteractionRange)
	{
		return nullptr;
	}

	return Station;
}

ADCCPortalConsole* ADCCCharacterBase::FindPortalConsoleUnderCursor() const
{
	AActor* Hit = SweepForInteractionCandidate();
	ADCCPortalConsole* Console = Cast<ADCCPortalConsole>(Hit);
	if (!Console)
	{
		return nullptr;
	}

	if (FVector::Dist(GetActorLocation(), Console->GetActorLocation()) > InteractionRange)
	{
		return nullptr;
	}

	return Console;
}

void ADCCCharacterBase::BuildInteractionOptions()
{
	InteractionOptions.Reset();

	if (!InteractionTarget)
	{
		return;
	}

	const bool bFriendly = InteractionTarget->IsBefriended();
	const bool bDowned = InteractionTarget->IsDowned();

	auto Add = [this](EDCCInteractionOption Option, FText Label, bool bAvailable = true,
		FText Reason = FText::GetEmpty())
	{
		FDCCInteractionEntry Entry;
		Entry.Option = Option;
		Entry.Label = MoveTemp(Label);
		Entry.bAvailable = bAvailable;
		Entry.UnavailableReason = MoveTemp(Reason);
		InteractionOptions.Add(MoveTemp(Entry));
	};

	// A corpse never reaches this function any more - FindInteractionTargetUnderCursor
	// stops treating a body as a conversation target, and HandleInteractPressed
	// opens the separate loot menu on it instead. Only a living or downed
	// person gets this far.
	if (bDowned)
	{
		Add(EDCCInteractionOption::Revive,
			NSLOCTEXT("DCC", "InteractRevive", "Help them up"));

		Add(EDCCInteractionOption::Leave,
			NSLOCTEXT("DCC", "InteractLeaveDowned", "Leave them"));

		InteractionIndex = FMath::Clamp(InteractionIndex, 0, InteractionOptions.Num() - 1);
		return;
	}

	// The question list (2026-11-30, Zoe: "a category for questions"): this place, their past, their gear, a trade.
	if (bQuestionsOpen)
	{
		Add(EDCCInteractionOption::AskAbout,
			NSLOCTEXT("DCC", "InteractAsk", "About this place"));
		Add(EDCCInteractionOption::AskPast,
			NSLOCTEXT("DCC", "InteractAskPast", "About them: who were you before this?"));
		Add(EDCCInteractionOption::Inventory,
			NSLOCTEXT("DCC", "InteractInventory", "Look at their gear"));
		if (!InteractionTarget->IsPlayerControlled())
		{
			Add(EDCCInteractionOption::Trade,
				NSLOCTEXT("DCC", "InteractTrade", "Trade"));
		}
		Add(EDCCInteractionOption::Back,
			NSLOCTEXT("DCC", "InteractBack", "Back"));
		InteractionIndex = FMath::Clamp(InteractionIndex, 0, InteractionOptions.Num() - 1);
		return;
	}

	Add(EDCCInteractionOption::Chatter,
		NSLOCTEXT("DCC", "InteractChatter", "Talk"));

	Add(EDCCInteractionOption::Questions,
		NSLOCTEXT("DCC", "InteractQuestions", "Ask something..."));

	// Another player: the two-sided trade window (2026-12-05), not the shop screen NPC crawlers get.
	if (InteractionTarget->IsPlayerControlled())
	{
		const UDCCPlayerTradeComponent* TheirTrade = UDCCPlayerTradeComponent::Of(InteractionTarget.Get());
		const bool bBusy = TheirTrade && TheirTrade->IsTrading();
		Add(EDCCInteractionOption::Trade,
			NSLOCTEXT("DCC", "InteractTradePlayer", "Trade with them"),
			!bBusy,
			bBusy ? NSLOCTEXT("DCC", "InteractTradeBusy", "already trading") : FText::GetEmpty());

		// Games against each other (2026-12-05): a duel, or Look Away.
		const UDCCChallengeComponent* TheirGames = UDCCChallengeComponent::Of(InteractionTarget.Get());
		const UDCCChallengeComponent* MyGames = UDCCChallengeComponent::Of(this);
		const bool bPlaying = (TheirGames && TheirGames->IsBusy()) || (MyGames && MyGames->IsBusy());
		const FText Playing = NSLOCTEXT("DCC", "InteractChallengeBusy", "already playing");
		Add(EDCCInteractionOption::ChallengeDuel,
			NSLOCTEXT("DCC", "InteractDuel", "Challenge them to a duel"), !bPlaying, bPlaying ? Playing : FText::GetEmpty());
		Add(EDCCInteractionOption::ChallengeLookAway,
			NSLOCTEXT("DCC", "InteractLookAway", "Play Look Away"), !bPlaying, bPlaying ? Playing : FText::GetEmpty());
	}

	// The party (2026-12-03): someone already with you gets orders; anyone else can be talked round and asked along.
	const ADCCEnemyCharacter* AsNpc = Cast<ADCCEnemyCharacter>(InteractionTarget);
	if (AsNpc && AsNpc->IsInPartyOf(this))
	{
		const bool bHolding = AsNpc->bHoldingPosition;
		Add(EDCCInteractionOption::FollowMe,
			NSLOCTEXT("DCC", "InteractFollow", "Follow me"),
			bHolding,
			bHolding ? FText::GetEmpty() : NSLOCTEXT("DCC", "InteractFollowing", "already following you"));
		Add(EDCCInteractionOption::HoldPosition,
			NSLOCTEXT("DCC", "InteractHold", "Wait here"),
			!bHolding,
			!bHolding ? FText::GetEmpty() : NSLOCTEXT("DCC", "InteractHolding", "already waiting"));
		if (!AsNpc->IsA<ADCCSummonedAlly>())
		{
			Add(EDCCInteractionOption::Dismiss,
				NSLOCTEXT("DCC", "InteractDismiss", "Leave the party"));
		}
	}
	else
	{
		Add(EDCCInteractionOption::Persuade,
			NSLOCTEXT("DCC", "InteractPersuade", "Persuade"));

		Add(EDCCInteractionOption::Intimidate,
			NSLOCTEXT("DCC", "InteractIntimidate", "Intimidate"));

		// Recruiting is gated on already being on good terms. Shown greyed rather
		// than hidden, so the player learns that warming them up is the way in.
		// An NPC crawler only: a player joins your party by playing with you.
		if (AsNpc)
		{
			const bool bTaken = AsNpc->PartyLeader != nullptr;
			const bool bFull = ADCCEnemyCharacter::CountRecruits(this) >= ADCCEnemyCharacter::MaxRecruits;
			const bool bWilling = bFriendly || (AsNpc->bIsAlly && !bTaken);
			Add(EDCCInteractionOption::Recruit,
				NSLOCTEXT("DCC", "InteractRecruit", "Ask them to join your party"),
				bWilling && !bTaken && !bFull,
				bTaken ? NSLOCTEXT("DCC", "InteractRecruitTaken", "in someone else's party")
				: bFull ? FText::Format(NSLOCTEXT("DCC", "InteractRecruitFull", "your party is full ({0} at most)"), ADCCEnemyCharacter::MaxRecruits)
				: bWilling ? FText::GetEmpty()
				: NSLOCTEXT("DCC", "InteractRecruitLocked", "not friendly enough yet: persuade them"));
		}
	}

	Add(EDCCInteractionOption::Leave,
		NSLOCTEXT("DCC", "InteractLeave", "Leave"));

	InteractionIndex = FMath::Clamp(InteractionIndex, 0, InteractionOptions.Num() - 1);
}

void ADCCCharacterBase::Server_ArenaUse_Implementation()
{
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ADCCArcadeArena> It(World); It; ++It)
		{
			if (It->CanUse(this))
			{
				It->Use(this);
			}
			break;
		}
	}
}

void ADCCCharacterBase::HandleInteractPressed()
{
	// A System window on screen owns E until it is read. Checked before death,
	// menus and everything else, because the window is drawn over all of them.
	// At a summoning tube's podium in the Den, E opens (or closes) the summon panel (2026-11-17).
	// A Casino Cascade seat owns E before the podium: the row on screen is the game.
	if (IsLocallyControlled())
	{
		if (ADCCCasinoCascade* Casino = ADCCCasinoCascade::Get(GetWorld()))
		{
			if (Casino->IsSeated(this))
			{
				if (Onboarding && Onboarding->DismissActiveWindow())
				{
					return;
				}
				Casino->LocalConfirm(this);
				return;
			}
		}
	}
	if (IsLocallyControlled())
	{
		for (TActorIterator<ADCCArcadeLobby> It(GetWorld()); It; ++It)
		{
			const int32 Podium = It->PodiumNear(GetActorLocation());
			const APlayerController* LocalPC = Cast<APlayerController>(GetController());
			ADCCHUD* LocalHud = LocalPC ? Cast<ADCCHUD>(LocalPC->GetHUD()) : nullptr;
			if (Podium >= 0 && LocalHud)
			{
				LocalHud->ToggleSummonPanel(Podium);
				return;
			}
		}
	}
	if (IsLocallyControlled() && Onboarding && Onboarding->DismissActiveWindow())
	{
		return;
	}

	if (bHasDied)
	{
		return;
	}

	// A vendor/loot/conversation target destroyed out from under an open menu
	// - a corpse swept up by the body collector, a loot container removed, an
	// ally whose corpse finally expired mid-conversation - leaves these set
	// but stale. TObjectPtr's bool check only tests for null, not validity,
	// so left unguarded the branches below would still treat a dangling
	// pointer as "menu open," silently re-closing a dead menu on this press
	// instead of reaching whatever is actually under the crosshair right now.
	// Found 2026-08-29 chasing a "E does nothing" report - clearing here lets
	// THIS press fall through to the real target below rather than eating it.
	if (VendorTargetActor && !IsValid(VendorTargetActor))
	{
		CloseVendorMenu();
	}
	if (LootTargetActor && !IsValid(LootTargetActor))
	{
		CloseLootMenu();
	}
	if (InteractionTarget && !IsValid(InteractionTarget))
	{
		CloseInteraction();
	}
	if (OathgateTargetActor && !IsValid(OathgateTargetActor))
	{
		CloseOathgatePrompt();
	}
	if (NPCInteractionTarget && !IsValid(NPCInteractionTarget))
	{
		CloseNPCInteraction();
	}

	// The emote picker owns E first if it's open - it has no world target to
	// fall back to, so nothing below it would ever get a chance otherwise.
	if (bEmoteMenuOpen)
	{
		ConfirmEmote();
		return;
	}

	// The vendor and loot menus own E first, if one is open - same reason the
	// conversation menu is checked before anything else below.
	if (VendorTargetActor)
	{
		HandleVendorMenuConfirm();
		return;
	}

	if (LootTargetActor)
	{
		HandleLootMenuConfirm();
		return;
	}

	// Already talking: E confirms the highlighted row.
	if (InteractionTarget)
	{
		if (!InteractionOptions.IsValidIndex(InteractionIndex))
		{
			CloseInteraction();
			return;
		}

		const FDCCInteractionEntry& Entry = InteractionOptions[InteractionIndex];

		if (Entry.Option == EDCCInteractionOption::Leave)
		{
			CloseInteraction();
			return;
		}

		// Unavailable rows stay selectable so their reason can be read, but they
		// do nothing when confirmed.
		if (!Entry.bAvailable)
		{
			return;
		}

		// Walking away mid-sentence ends the conversation rather than silently
		// firing an option at someone out of earshot.
		// Measured to the body for a downed friend: the ragdoll can lie metres from the capsule (2026-12-08). The extra
		// metre is for the step or two a rescuer takes between opening the menu and pressing E again.
		const float TalkDist = InteractionTarget->IsDowned() ? DistanceToBody(InteractionTarget) : FVector::Dist(GetActorLocation(), InteractionTarget->GetActorLocation());
		if (TalkDist > InteractionRange + (InteractionTarget->IsDowned() ? 100.0f : 0.0f))
		{
			CloseInteraction();
			return;
		}

		// The question list is a local submenu: it opens and closes without troubling the server.
		if (Entry.Option == EDCCInteractionOption::Questions || Entry.Option == EDCCInteractionOption::Back)
		{
			bQuestionsOpen = Entry.Option == EDCCInteractionOption::Questions;
			InteractionIndex = 0;
			BuildInteractionOptions();
			return;
		}

		// A game against another player asks them first (the challenge popup on their screen).
		if ((Entry.Option == EDCCInteractionOption::ChallengeDuel || Entry.Option == EDCCInteractionOption::ChallengeLookAway)
			&& InteractionTarget->IsPlayerControlled())
		{
			if (UDCCChallengeComponent* Mine = UDCCChallengeComponent::Of(this))
			{
				Mine->RequestInvite(InteractionTarget.Get(),
					Entry.Option == EDCCInteractionOption::ChallengeDuel ? DCCChallenge::Duel : DCCChallenge::LookAway);
			}
			CloseInteraction();
			return;
		}

		// Trading with another player asks them first (the invite popup on their screen), then opens the shared window.
		if (Entry.Option == EDCCInteractionOption::Trade && InteractionTarget->IsPlayerControlled())
		{
			if (UDCCPlayerTradeComponent* MyTrade = UDCCPlayerTradeComponent::Of(this))
			{
				MyTrade->RequestInvite(InteractionTarget.Get());
			}
			CloseInteraction();
			return;
		}

		if (HasAuthority())
		{
			Server_PerformInteraction_Implementation(Entry.Option, InteractionTarget);
		}
		else
		{
			Server_PerformInteraction(Entry.Option, InteractionTarget);
		}

		// Purely a local view - there is nothing for the server to do, and routing
		// it through an RPC would add a round trip before the panel appeared.
		if (Entry.Option == EDCCInteractionOption::Inventory || Entry.Option == EDCCInteractionOption::Trade)
		{
			// Toggles, so the same row that opened the panel closes it again. Trade is the same panel with buttons.
			const bool bWantsTrade = Entry.Option == EDCCInteractionOption::Trade;
			const bool bSame = InspectedCharacter == InteractionTarget && bTradeOpen == bWantsTrade;
			InspectedCharacter = bSame ? nullptr : InteractionTarget.Get();
			bTradeOpen = bWantsTrade && InspectedCharacter != nullptr;
			return;
		}

		if (Entry.Option == EDCCInteractionOption::AskPast)
		{
			// Their page on the Crawlers tab: what you learn depends on how well you know them (set on the server).
			const APlayerController* AskPC = Cast<APlayerController>(GetController());
			if (ADCCHUD* AskHud = AskPC ? Cast<ADCCHUD>(AskPC->GetHUD()) : nullptr)
			{
				AskHud->OpenCrawlerPage(InteractionTarget.Get());
			}
			return;
		}

		// Options that finish a piece of business close the conversation behind
		// them. Recruiting somebody and then still standing in a menu is the
		// specific thing that felt like being stuck - the verb succeeded, so the
		// menu has done its job and should get out of the way.
		switch (Entry.Option)
		{
		case EDCCInteractionOption::Recruit:
		case EDCCInteractionOption::FollowMe:
		case EDCCInteractionOption::HoldPosition:
		case EDCCInteractionOption::Revive:
			CloseInteraction();
			return;

		default:
			break;
		}

		// The rest are conversational and can be repeated, so the menu stays -
		// rebuilt, because what just ran may have changed what is available.
		BuildInteractionOptions();
		return;
	}

	// The Oathgate confirm prompt owns E next, same reason as vendor/loot above -
	// it is server-armed (Client_ShowOathgatePrompt), not opened by this press,
	// so it has to be checked before anything below tries to open something else.
	if (OathgateTargetActor)
	{
		HandleOathgateMenuConfirm();
		return;
	}

	// The NPC menu (Talk/Shop/Leave) owns E next, same reason as everything
	// above - it is already open, so this press is a choice within it, not a
	// new interaction.
	if (NPCInteractionTarget)
	{
		HandleNPCInteractionConfirm();
		return;
	}

	// An arcade mark (tower, podium, pad). Distance only, so the lobby never eats E.
	if (UWorld* ArenaWorld = GetWorld())
	{
		for (TActorIterator<ADCCArcadeArena> ArenaIt(ArenaWorld); ArenaIt; ++ArenaIt)
		{
			if (ArenaIt->CanUse(this))
			{
				if (HasAuthority())
				{
					ArenaIt->Use(this);
				}
				else
				{
					Server_ArenaUse();
				}
				return;
			}
			break;
		}
	}

	// Standing at a casino game: E sits you down. The play panel is the next press.
	// Looking at Lane, Puck, Vale, June, Otto, or Bud still opens their menu.
	if (IsLocallyControlled())
	{
		if (ADCCCasinoCascade* Casino = ADCCCasinoCascade::Get(GetWorld()))
		{
			if (!Casino->IsSeated(this) && !FindDialogueNPCUnderCursor())
			{
				// A slot machine or the card machine in front of you (2026-11-21): E pulls, or buys a card.
				const int32 Machine = Casino->SlotNear(GetActorLocation());
				if (Machine >= 0)
				{
					const uint8 Verb = Machine == ADCCCasinoCascade::SlotCount ? 6 : 5;
					if (HasAuthority())
					{
						Server_CasinoAction_Implementation(Verb, Machine);
					}
					else
					{
						Server_CasinoAction(Verb, Machine);
					}
					return;
				}
				const int32 Table = Casino->ClosestTable(GetActorLocation());
				if (Table >= 0)
				{
					if (HasAuthority())
					{
						Server_CasinoAction_Implementation(1, Table);
					}
					else
					{
						Server_CasinoAction(1, Table);
					}
					return;
				}
			}
		}
	}

	// Not talking yet: an ally under the crosshair starts a conversation.
	if (ADCCCharacterBase* Target = FindInteractionTargetUnderCursor())
	{
		// Chatting is still allowed mid-fight - sometimes ordering an ally to
		// hold position IS the tactical move - but it should not happen by
		// accident while reaching for the pickup key. With something hostile
		// nearby the first press only arms the prompt; the second opens it.
		//
		// Reviving is exempt: it is something you do *because* the fight is
		// going badly, and a confirmation step on picking a friend up off the
		// floor would be actively cruel.
		const bool bUrgent = Target->IsDowned();

		if (!bUrgent && IsHostileNearby())
		{
			const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

			if (PendingTalkTarget != Target || Now > PendingTalkExpiry)
			{
				PendingTalkTarget = Target;
				PendingTalkExpiry = Now + TalkConfirmSeconds;
				return;
			}
		}

		PendingTalkTarget = nullptr;

		InteractionTarget = Target;
		InteractionIndex = 0;
		BuildInteractionOptions();
		return;
	}

	// Still nobody to talk to as an ally: a non-combat speaker (the bartender
	// and its kind) under the crosshair opens its own small menu - Talk, and
	// Shop if this is an ADCCVendorNPC - rather than the full ally menu above,
	// which ADCCDialogueNPC deliberately cannot open (it is not an
	// ADCCCharacterBase). No hostile-nearby confirm step, matching loot below -
	// talking to the bartender mid-fight is odd, not dangerous.
	if (ADCCDialogueNPC* Speaker = FindDialogueNPCUnderCursor())
	{
		PendingTalkTarget = nullptr;
		NPCInteractionTarget = Speaker;
		NPCInteractionIndex = 0;
		BuildNPCInteractionOptions();
		return;
	}

	// Still nobody to talk to: a loot box station under the crosshair opens
	// one owned box of its tier (or explains there is nothing to open).
	// Checked before the corpse/chest branch below for the same reason
	// dialogue is - it is an even smaller interaction than either.
	if (ADCCLootBoxStation* Station = FindLootBoxStationUnderCursor())
	{
		PendingTalkTarget = nullptr;
		Station->TryPlayerInteract(this);
		return;
	}

	// Still nobody to talk to: the science lab's portal switch, same tiny
	// "press it" interaction as a loot box station.
	if (ADCCPortalConsole* Console = FindPortalConsoleUnderCursor())
	{
		PendingTalkTarget = nullptr;
		Console->TryPlayerInteract(this);
		return;
	}

	// Puzzles/ interactables, same one-shot "press it" shape. Both resolve
	// through the shared Visibility sweep, so nothing new is being traced here.
	{
		AActor* PuzzleHit = SweepForInteractionCandidate();
		const bool bInRange = PuzzleHit
			&& FVector::Dist(GetActorLocation(), PuzzleHit->GetActorLocation()) <= InteractionRange;

		if (bInRange)
		{
			if (ADCCBreakerSwitch* Switch = Cast<ADCCBreakerSwitch>(PuzzleHit))
			{
				PendingTalkTarget = nullptr;
				Switch->TryPlayerInteract(this);
				return;
			}

			// Checked after the switch because a door is the broader type -
			// ADCCComplianceDoor is an ADCCPuzzleDoor and must not be caught
			// by an earlier, narrower branch.
			if (ADCCPuzzleDoor* Door = Cast<ADCCPuzzleDoor>(PuzzleHit))
			{
				PendingTalkTarget = nullptr;
				Door->TryPlayerInteract(this);
				return;
			}

			// A rover is bulkier than anything else here, so the sweep can find
			// it from further out - hence the doubled range check server-side.
			if (ADCCRover* Rover = Cast<ADCCRover>(PuzzleHit))
			{
				PendingTalkTarget = nullptr;
				Rover->TryPlayerInteract(this);
				return;
			}
		}
	}

	// Still nobody to talk to: a corpse or chest under the crosshair opens the
	// loot menu instead. No hostile-nearby confirm step here - searching a body
	// or a crate is exactly the kind of thing you do mid-fight, the same reason
	// the old Loot option never gated on IsHostileNearby either.
	if (AActor* LootSource = FindLootTargetUnderCursor())
	{
		PendingTalkTarget = nullptr;

		// A chest (not a body) creaks open as the menu comes up.
		if (LootSource->IsA<ADCCLootContainer>() && LootTargetActor != LootSource)
		{
			DCCChestSound::PlayOpen(this, LootSource->GetActorLocation());
		}
		LootTargetActor = LootSource;
		LootMenuIndex = 0;
		bLootShowingItems = false;
		return;
	}

	PendingTalkTarget = nullptr;

	// Nobody to talk to and nothing to loot, so E keeps its original job.
	AttemptPickupOrDrop();
}

void ADCCCharacterBase::HandleLootMenuConfirm()
{
	AActor* SourceActor = LootTargetActor;
	IDCCLootSource* Source = Cast<IDCCLootSource>(SourceActor);
	if (!SourceActor || !Source)
	{
		CloseLootMenu();
		return;
	}

	// Walking away closes the menu, same as the conversation one.
	if (FVector::Dist(GetActorLocation(), SourceActor->GetActorLocation()) > InteractionRange)
	{
		CloseLootMenu();
		return;
	}

	if (bLootShowingItems)
	{
		const TArray<FDCCRolledLoot>& Items = Source->GetPendingLootItems();

		// The row after the last item is "Back" - see DCCHUD::DrawLootMenu,
		// which draws it in exactly this position for exactly this reason.
		if (LootMenuIndex == Items.Num() || Items.IsEmpty())
		{
			bLootShowingItems = false;
			LootMenuIndex = 0;
			return;
		}

		if (Items.IsValidIndex(LootMenuIndex))
		{
			const int32 TakenIndex = LootMenuIndex;

			if (HasAuthority())
			{
				Server_LootOne_Implementation(SourceActor, TakenIndex);
			}
			else
			{
				Server_LootOne(SourceActor, TakenIndex);
			}

			// Locally re-clamped so the highlight does not point past the end
			// once the server's removal replicates back - it settles on
			// whatever slid up to fill the taken row's place.
			LootMenuIndex = FMath::Clamp(TakenIndex, 0, FMath::Max(0, Items.Num() - 2));
		}

		return;
	}

	// The top menu: Check Inventory / Loot All / Stow / Leave, in that order -
	// see DCCHUD::DrawLootMenu's TopLabels array, which must stay in sync.
	switch (LootMenuIndex)
	{
	case 0:
		if (Source->HasAnyLoot())
		{
			bLootShowingItems = true;
			LootMenuIndex = 0;
		}
		return;

	case 1:
		if (HasAuthority())
		{
			Server_LootAll_Implementation(SourceActor);
		}
		else
		{
			Server_LootAll(SourceActor);
		}
		CloseLootMenu();
		return;

	case 2:
		if (HasAuthority())
		{
			Server_StowLootSource_Implementation(SourceActor);
		}
		else
		{
			Server_StowLootSource(SourceActor);
		}
		CloseLootMenu();
		return;

	case 3:
	default:
		CloseLootMenu();
		return;
	}
}

void ADCCCharacterBase::CycleLootMenu(int32 Delta)
{
	IDCCLootSource* Source = Cast<IDCCLootSource>(LootTargetActor.Get());
	if (!Source)
	{
		return;
	}

	// +1 for the itemised page's trailing "Back" row.
	const int32 Count = bLootShowingItems ? Source->GetPendingLootItems().Num() + 1 : 4;
	if (Count <= 0)
	{
		return;
	}

	LootMenuIndex = ((LootMenuIndex + Delta) % Count + Count) % Count;
}

void ADCCCharacterBase::CloseLootMenu()
{
	LootTargetActor = nullptr;
	LootMenuIndex = 0;
	bLootShowingItems = false;
}

void ADCCCharacterBase::CycleVendorMenu(int32 Delta)
{
	// The Drink Now/Stow sub-prompt owns the wheel while it is open - just two
	// rows, no Leave (Esc still cancels the whole menu, same as everywhere else).
	if (bVendorConfirmingDrink)
	{
		VendorMenuIndex = ((VendorMenuIndex + Delta) % 2 + 2) % 2;
		return;
	}

	const ADCCVendorNPC* Vendor = Cast<ADCCVendorNPC>(VendorTargetActor.Get());
	if (!Vendor)
	{
		return;
	}

	// +1 for the trailing "Leave" row, same convention as CycleLootMenu.
	const int32 Count = Vendor->SellableEquipmentIds.Num() + Vendor->SellableConsumableIds.Num() + 1;
	if (Count <= 0)
	{
		return;
	}

	VendorMenuIndex = ((VendorMenuIndex + Delta) % Count + Count) % Count;
}

void ADCCCharacterBase::CloseVendorMenu()
{
	VendorTargetActor = nullptr;
	VendorMenuIndex = 0;
	bVendorConfirmingDrink = false;
	VendorPendingDrinkId = NAME_None;
}

void ADCCCharacterBase::CycleOathgateMenu(int32 Delta)
{
	if (!OathgateTargetActor)
	{
		return;
	}

	// Two rows: Enter, Turn Away.
	OathgateMenuIndex = ((OathgateMenuIndex + Delta) % 2 + 2) % 2;
}

void ADCCCharacterBase::CloseOathgatePrompt()
{
	OathgateTargetActor = nullptr;
	OathgateMenuIndex = 0;
}

void ADCCCharacterBase::HandleOathgateMenuConfirm()
{
	ADCCOathgate* Gate = OathgateTargetActor;

	// Row 0 = Enter, row 1 = Turn Away - only Enter does anything.
	if (Gate && OathgateMenuIndex == 0)
	{
		if (HasAuthority())
		{
			Server_ActivateOathgate_Implementation(Gate);
		}
		else
		{
			Server_ActivateOathgate(Gate);
		}
	}

	CloseOathgatePrompt();
}

void ADCCCharacterBase::Client_ShowOathgatePrompt_Implementation(ADCCOathgate* Gate)
{
	// Gate null is how ADCCOathgate::HandleTriggerEndOverlap tells this client
	// to close the prompt again - walking back out without deciding reads as
	// "turn away" on its own, same as picking that row explicitly would.
	if (!Gate)
	{
		CloseOathgatePrompt();
		return;
	}

	OathgateTargetActor = Gate;
	OathgateMenuIndex = 0;
}

void ADCCCharacterBase::Server_ActivateOathgate_Implementation(ADCCOathgate* Gate)
{
	// Re-validated here rather than trusted from the client's confirm - the
	// usual "client picks, server re-validates" shape everything else in this
	// file follows. ADCCOathgate::RequestActivation does its own eligibility
	// check too; this is just the character-side half (alive, actually a
	// crawler, not still on the other side of the map somehow).
	if (!Gate || !IsAlive() || IsDowned() || !IsCrawler())
	{
		return;
	}

	Gate->RequestActivation(this);
}

void ADCCCharacterBase::Server_ActivatePortalConsole_Implementation(ADCCPortalConsole* Console)
{
	if (!Console || !Console->Portal)
	{
		return;
	}

	if (FVector::Dist(GetActorLocation(), Console->GetActorLocation()) > InteractionRange)
	{
		return;
	}

	Console->Portal->Activate();
}

void ADCCCharacterBase::Server_ForcePuzzleDoor_Implementation(ADCCPuzzleDoor* Door)
{
	if (!Door)
	{
		return;
	}

	if (FVector::Dist(GetActorLocation(), Door->GetActorLocation()) > InteractionRange)
	{
		return;
	}

	// The door owns the rules - Favor cost, Strength gate, whether forcing is
	// allowed at all. Re-checking any of that here would just be a second
	// place to keep in sync.
	Door->ForceOpen(this);
}

void ADCCCharacterBase::Server_EnterRover_Implementation(ADCCRover* Rover)
{
	if (!Rover || Rover->IsOccupied())
	{
		return;
	}

	if (FVector::Dist(GetActorLocation(), Rover->GetActorLocation()) > InteractionRange * 2.0f)
	{
		return;
	}

	Rover->EnterRover(this);
}

void ADCCCharacterBase::Server_EjectRoverPassengers_Implementation(ADCCRover* Rover)
{
	if (Rover)
	{
		Rover->EjectPassengers();
	}
}

void ADCCCharacterBase::Server_ExitRover_Implementation(ADCCRover* Rover)
{
	if (Rover)
	{
		Rover->ExitRover();
	}
}

void ADCCCharacterBase::Server_ToggleRoverWindows_Implementation(ADCCRover* Rover)
{
	if (Rover && Rover->Driver == this)
	{
		Rover->ToggleWindows();
	}
}

void ADCCCharacterBase::Server_ToggleRoverRadio_Implementation(ADCCRover* Rover)
{
	if (Rover && Rover->Driver == this)
	{
		Rover->ToggleRadio();
	}
}

void ADCCCharacterBase::Server_CycleRoverRadio_Implementation(ADCCRover* Rover)
{
	if (Rover && Rover->Driver == this)
	{
		Rover->CycleRadio();
	}
}

void ADCCCharacterBase::Server_DepositToEscrow_Implementation(ADCCEscrowLock* Lock)
{
	if (!Lock)
	{
		return;
	}

	if (FVector::Dist(GetActorLocation(), Lock->GetActorLocation()) > InteractionRange)
	{
		return;
	}

	// Routed back through the lock's own interaction so the deposit-then-crowbar
	// ordering lives in exactly one place.
	Lock->TryPlayerInteract(this);
}

void ADCCCharacterBase::Server_FlipBreakerSwitch_Implementation(ADCCBreakerSwitch* Switch)
{
	if (!Switch)
	{
		return;
	}

	if (FVector::Dist(GetActorLocation(), Switch->GetActorLocation()) > InteractionRange)
	{
		return;
	}

	Switch->Flip();
}

void ADCCCharacterBase::EnterAwaitingOtherCrawlers()
{
	if (!HasAuthority() || bAwaitingOtherCrawlers)
	{
		return;
	}

	bAwaitingOtherCrawlers = true;
}

void ADCCCharacterBase::OnRep_AwaitingOtherCrawlers()
{
	if (!bAwaitingOtherCrawlers)
	{
		return;
	}

	// The black screen owns the view now - nothing underneath it should still
	// be open, same reasoning as every other terminal-state transition in
	// this class closing whatever menu happened to be up.
	CloseInteraction();
	CloseLootMenu();
	CloseVendorMenu();
	CloseOathgatePrompt();
	CloseNPCInteraction();
}

void ADCCCharacterBase::BuildNPCInteractionOptions()
{
	NPCInteractionOptions.Reset();

	if (!NPCInteractionTarget)
	{
		return;
	}

	// Casino staff sell a seat, the rules, and a drink. The rest of the menu is for other rooms.
	if (Cast<ADCCCasinoStaff>(NPCInteractionTarget.Get()))
	{
		NPCInteractionOptions.Add(EDCCNPCInteractionOption::PlayGame);
		NPCInteractionOptions.Add(EDCCNPCInteractionOption::RequestRules);
		NPCInteractionOptions.Add(EDCCNPCInteractionOption::Shop);
		NPCInteractionOptions.Add(EDCCNPCInteractionOption::Pockets);
		NPCInteractionOptions.Add(EDCCNPCInteractionOption::PickPocket);
		NPCInteractionOptions.Add(EDCCNPCInteractionOption::Leave);
		NPCInteractionIndex = FMath::Clamp(NPCInteractionIndex, 0, NPCInteractionOptions.Num() - 1);
		return;
	}

	NPCInteractionOptions.Add(EDCCNPCInteractionOption::Talk);

	// Only a shopkeeper gets the Shop row - a plain ADCCDialogueNPC has
	// nothing to sell, and an empty/disabled row would just be confusing.
	if (Cast<ADCCVendorNPC>(NPCInteractionTarget.Get()))
	{
		NPCInteractionOptions.Add(EDCCNPCInteractionOption::Shop);
	}
	// Ma Ore keeps Fort Tiner's bar (2026-12-05): Shop opens the counter on its climbing-kit tab. It was a pad you stood on.
	if (const ADCCFortTinerNPC* Townsperson = Cast<ADCCFortTinerNPC>(NPCInteractionTarget.Get()))
	{
		if (Townsperson->Who == FName(TEXT("MaOre")))
		{
			NPCInteractionOptions.Add(EDCCNPCInteractionOption::Shop);
		}
		// Old Gus's hidden quest (2026-12-07): the question, then the persuading (ADCCArcadeClimb::EvacOption).
		for (TActorIterator<ADCCArcadeClimb> It(GetWorld()); It; ++It)
		{
			const int32 Evac = It->EvacOption(Townsperson);
			if (Evac == 1)
			{
				NPCInteractionOptions.Add(EDCCNPCInteractionOption::AskAboutLeaving);
			}
			else if (Evac == 2)
			{
				NPCInteractionOptions.Add(EDCCNPCInteractionOption::PersuadeToLeave);
			}
			break;
		}
	}

	TArray<FName> Offerable;
	GetOfferableQuestIds(Offerable);
	if (!Offerable.IsEmpty())
	{
		NPCInteractionOptions.Add(EDCCNPCInteractionOption::Quests);
	}

	if (const ADCCDialogueNPC_LiftAttendant* LiftAttendant = Cast<ADCCDialogueNPC_LiftAttendant>(NPCInteractionTarget.Get()))
	{
		if (LiftAttendant->LinkedLift)
		{
			NPCInteractionOptions.Add(EDCCNPCInteractionOption::RideLift);
		}
	}

	if (const ADCCDialogueNPC_RaceBookie* Bookie = Cast<ADCCDialogueNPC_RaceBookie>(NPCInteractionTarget.Get()))
	{
		// Same "only when it would actually do something" gate as RideLift
		// above - a bookie with no circuit wired up has nothing to sell.
		if (Bookie->LinkedTrack)
		{
			NPCInteractionOptions.Add(EDCCNPCInteractionOption::RaceBet);
		}
	}

	// Everyone carries something (2026-12-03, Zoe: treat NPCs the same as crawlers, with inventories).
	NPCInteractionOptions.Add(EDCCNPCInteractionOption::Pockets);
	NPCInteractionOptions.Add(EDCCNPCInteractionOption::PickPocket);

	NPCInteractionOptions.Add(EDCCNPCInteractionOption::Leave);

	NPCInteractionIndex = FMath::Clamp(NPCInteractionIndex, 0, NPCInteractionOptions.Num() - 1);
}

void ADCCCharacterBase::GetOfferableQuestIds(TArray<FName>& OutIds) const
{
	OutIds.Reset();

	if (!NPCInteractionTarget)
	{
		return;
	}

	const UDCCQuestComponent* QuestComp = UDCCQuestComponent::Get(this);

	for (const FName QuestId : NPCInteractionTarget->OfferedQuestIds)
	{
		// Already active or already finished is not something to offer again -
		// StartQuest would refuse it anyway (see its own comment on why), this
		// just keeps it off the list instead of showing a row that does nothing.
		if (QuestComp && (QuestComp->IsQuestActive(QuestId) || QuestComp->IsQuestComplete(QuestId)))
		{
			continue;
		}

		OutIds.Add(QuestId);
	}
}

void ADCCCharacterBase::CycleNPCInteractionMenu(int32 Delta)
{
	int32 Count;
	if (bCasinoShopOpen)
	{
		Count = ADCCCasinoCascade::DrinkCount + 1;
	}
	else if (bNPCShowingQuests)
	{
		// +1 for the trailing "Back" row, same convention as the loot menu's
		// itemised page.
		TArray<FName> Offerable;
		GetOfferableQuestIds(Offerable);
		Count = Offerable.Num() + 1;
	}
	else
	{
		Count = NPCInteractionOptions.Num();
	}

	if (Count <= 0)
	{
		return;
	}

	NPCInteractionIndex = ((NPCInteractionIndex + Delta) % Count + Count) % Count;
}

void ADCCCharacterBase::CloseNPCInteraction()
{
	NPCInteractionTarget = nullptr;
	NPCInteractionOptions.Reset();
	NPCInteractionIndex = 0;
	bNPCShowingQuests = false;
	bCasinoShopOpen = false;
}

void ADCCCharacterBase::HandleNPCInteractionConfirm()
{
	ADCCDialogueNPC* Speaker = NPCInteractionTarget;
	if (!Speaker)
	{
		CloseNPCInteraction();
		return;
	}

	// Walking away closes the menu, same as every other menu in this class.
	if (FVector::Dist(GetActorLocation(), Speaker->GetActorLocation()) > InteractionRange)
	{
		CloseNPCInteraction();
		return;
	}

	if (bCasinoShopOpen)
	{
		if (NPCInteractionIndex >= ADCCCasinoCascade::DrinkCount)
		{
			bCasinoShopOpen = false;
			NPCInteractionIndex = 0;
			return;
		}
		if (HasAuthority())
		{
			Server_CasinoAction_Implementation(4, NPCInteractionIndex);
		}
		else
		{
			Server_CasinoAction(4, NPCInteractionIndex);
		}
		return;
	}

	if (bNPCShowingQuests)
	{
		TArray<FName> Offerable;
		GetOfferableQuestIds(Offerable);

		// The row after the last quest is Back, same layout as the loot menu's
		// itemised page.
		if (Offerable.IsValidIndex(NPCInteractionIndex))
		{
			const FName QuestId = Offerable[NPCInteractionIndex];
			if (HasAuthority())
			{
				Server_AcceptQuestFromNPC_Implementation(Speaker, QuestId);
			}
			else
			{
				Server_AcceptQuestFromNPC(Speaker, QuestId);
			}
		}

		// Back to the top menu either way - rebuilt, since accepting a quest
		// changes what GetOfferableQuestIds returns next time it is checked.
		bNPCShowingQuests = false;
		NPCInteractionIndex = 0;
		BuildNPCInteractionOptions();
		return;
	}

	if (!NPCInteractionOptions.IsValidIndex(NPCInteractionIndex))
	{
		CloseNPCInteraction();
		return;
	}

	const EDCCNPCInteractionOption Option = NPCInteractionOptions[NPCInteractionIndex];

	// Someone you hurt or robbed, or saw you do it, will still talk (mostly to tell you off) but will not serve you.
	if (Speaker->IsWaryOf(this) && (Option == EDCCNPCInteractionOption::Shop || Option == EDCCNPCInteractionOption::PlayGame
		|| Option == EDCCNPCInteractionOption::RaceBet || Option == EDCCNPCInteractionOption::RideLift || Option == EDCCNPCInteractionOption::Quests))
	{
		static const TCHAR* Refusals[] = {
			TEXT("After what you did? No. Not today."),
			TEXT("I'm not doing business with you. Go away."),
			TEXT("We're closed. For you. Specifically.") };
		Speaker->SayLocal(Refusals[FMath::RandRange(0, 2)]);
		CloseNPCInteraction();
		return;
	}

	switch (Option)
	{
	case EDCCNPCInteractionOption::Pockets:
	case EDCCNPCInteractionOption::PickPocket:
		// Their pockets, laid out like a crawler's (2026-12-04, Zoe: "it should look more similar to just pickpocketing a
		// crawler"): one row per thing they carry and the purse, each with its own STEAL button (ADCCHUD::DrawPocketsPanel).
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			if (ADCCHUD* Hud = PC->GetHUD<ADCCHUD>())
			{
				Hud->OpenPockets(Speaker);
			}
		}
		CloseNPCInteraction();
		return;

	case EDCCNPCInteractionOption::Talk:
		// Called directly rather than through Speaker->TryPlayerInteract -
		// that virtual is what makes E open the Shop menu instead on an
		// ADCCVendorNPC, which is now its own separate row below rather than
		// something Talk should also trigger.
		Speaker->PlayerTalk();

		// Stays open, rebuilt - repeated Talk presses step through the
		// script one line at a time, same as it always has.
		BuildNPCInteractionOptions();
		return;

	case EDCCNPCInteractionOption::PlayGame:
		if (const ADCCCasinoStaff* Staff = Cast<ADCCCasinoStaff>(Speaker))
		{
			if (HasAuthority())
			{
				Server_CasinoAction_Implementation(1, Staff->Post);
			}
			else
			{
				Server_CasinoAction(1, Staff->Post);
			}
		}
		CloseNPCInteraction();
		return;

	case EDCCNPCInteractionOption::RequestRules:
		if (ADCCCasinoStaff* Staff = Cast<ADCCCasinoStaff>(Speaker))
		{
			Staff->SayRules();
		}
		return;

	case EDCCNPCInteractionOption::Shop:
		if (Cast<ADCCCasinoStaff>(Speaker))
		{
			bCasinoShopOpen = true;
			NPCInteractionIndex = 0;
			return;
		}
		if (ADCCVendorNPC* Vendor = Cast<ADCCVendorNPC>(Speaker))
		{
			OpenVendorMenu(Vendor);
		}
		else if (Cast<ADCCFortTinerNPC>(Speaker))
		{
			// Ma Ore's bar: the counter screen, on the tab the Trading Post pad used to open.
			if (APlayerController* PC = Cast<APlayerController>(GetController()))
			{
				if (ADCCHUD* Hud = PC->GetHUD<ADCCHUD>())
				{
					Hud->OpenCosmeticShop(4);
				}
			}
		}
		CloseNPCInteraction();
		return;

	case EDCCNPCInteractionOption::Quests:
		bNPCShowingQuests = true;
		NPCInteractionIndex = 0;
		return;

	case EDCCNPCInteractionOption::RideLift:
		if (ADCCDialogueNPC_LiftAttendant* LiftAttendant = Cast<ADCCDialogueNPC_LiftAttendant>(Speaker))
		{
			LiftAttendant->RequestLift(this);
		}
		CloseNPCInteraction();
		return;

	case EDCCNPCInteractionOption::RaceBet:
		if (ADCCDialogueNPC_RaceBookie* Bookie = Cast<ADCCDialogueNPC_RaceBookie>(Speaker))
		{
			// Server-side money and spawning, so this has to route through the
			// server on a client. Same nominate-don't-dictate shape as
			// Server_AcceptQuestFromNPC just below - the client names the NPC,
			// the server re-checks range and does the work.
			if (HasAuthority())
			{
				Server_RequestRaceBet_Implementation(Bookie);
			}
			else
			{
				Server_RequestRaceBet(Bookie);
			}
		}
		CloseNPCInteraction();
		return;

	case EDCCNPCInteractionOption::AskAboutLeaving:
	case EDCCNPCInteractionOption::PersuadeToLeave:
		if (ADCCFortTinerNPC* Townsperson = Cast<ADCCFortTinerNPC>(Speaker); Townsperson && Wallet)
		{
			const uint8 Choice = Option == EDCCNPCInteractionOption::AskAboutLeaving ? 1 : 2;
			if (HasAuthority())
			{
				Wallet->Server_TownTalk_Implementation(Townsperson, Choice);
			}
			else
			{
				Wallet->Server_TownTalk(Townsperson, Choice);
			}
		}
		CloseNPCInteraction();
		return;

	case EDCCNPCInteractionOption::Leave:
	default:
		CloseNPCInteraction();
		return;
	}
}

void ADCCCharacterBase::Server_RequestRaceBet_Implementation(ADCCDialogueNPC_RaceBookie* Bookie)
{
	if (!Bookie)
	{
		return;
	}

	if (FVector::Dist(GetActorLocation(), Bookie->GetActorLocation()) > InteractionRange)
	{
		return;
	}

	Bookie->PlaceBetAndStartRace(this);
}

void ADCCCharacterBase::Server_AcceptQuestFromNPC_Implementation(ADCCDialogueNPC* NPC, FName QuestId)
{
	if (!NPC || !NPC->OfferedQuestIds.Contains(QuestId))
	{
		return;
	}

	if (FVector::Dist(GetActorLocation(), NPC->GetActorLocation()) > InteractionRange)
	{
		return;
	}

	if (UDCCQuestComponent* QuestComp = UDCCQuestComponent::Get(this))
	{
		QuestComp->StartQuest(QuestId);
	}
}

void ADCCCharacterBase::HandleVendorMenuConfirm()
{
	ADCCVendorNPC* Vendor = Cast<ADCCVendorNPC>(VendorTargetActor.Get());
	if (!Vendor)
	{
		CloseVendorMenu();
		return;
	}

	// Walking away closes the menu, same as the conversation and loot ones.
	if (FVector::Dist(GetActorLocation(), Vendor->GetActorLocation()) > InteractionRange)
	{
		CloseVendorMenu();
		return;
	}

	// The sub-prompt confirms first if it is open - same "innermost menu owns
	// E first" rule HandleInteractPressed already applies at the top level.
	if (bVendorConfirmingDrink)
	{
		const bool bDrinkNow = (VendorMenuIndex == 0);
		const FName ConsumableItemId = VendorPendingDrinkId;

		bVendorConfirmingDrink = false;
		VendorPendingDrinkId = NAME_None;
		VendorMenuIndex = 0;

		if (HasAuthority())
		{
			Server_PurchaseDrink_Implementation(Vendor, ConsumableItemId, bDrinkNow);
		}
		else
		{
			Server_PurchaseDrink(Vendor, ConsumableItemId, bDrinkNow);
		}
		return;
	}

	const int32 EquipCount = Vendor->SellableEquipmentIds.Num();
	const int32 DrinkCount = Vendor->SellableConsumableIds.Num();
	const int32 LeaveIndex = EquipCount + DrinkCount;

	if (VendorMenuIndex < 0 || VendorMenuIndex >= LeaveIndex)
	{
		CloseVendorMenu();
		return;
	}

	// Equipment buys immediately and the menu stays open, like the loot
	// menu's "take one" - buying a round is one trip to the bar, not one item.
	if (VendorMenuIndex < EquipCount)
	{
		const FName ItemId = Vendor->SellableEquipmentIds[VendorMenuIndex];

		if (HasAuthority())
		{
			Server_PurchaseEquipment_Implementation(Vendor, ItemId);
		}
		else
		{
			Server_PurchaseEquipment(Vendor, ItemId);
		}
		return;
	}

	// A drink is a choice, not a one-step buy - arm the sub-prompt instead of
	// spending gold yet. Nothing is bought until that confirms.
	VendorPendingDrinkId = Vendor->SellableConsumableIds[VendorMenuIndex - EquipCount];
	bVendorConfirmingDrink = true;
	VendorMenuIndex = 0;
}

// ---------------------------------------------------------------------------
// The shop screen (2026-11-13)
// ---------------------------------------------------------------------------

int32 ADCCCharacterBase::GetShopSellPrice(int32 BagIndex) const
{
	if (!Inventory || !Inventory->Items.IsValidIndex(BagIndex))
	{
		return 0;
	}
	const FDCCInventoryItem& Item = Inventory->Items[BagIndex];
	int32 Value = 0;
	FDCCEquipmentDef Def;
	if (!Item.EquipmentItemId.IsNone() && Equipment && Equipment->FindItem(Item.EquipmentItemId, Def))
	{
		Value = Def.GoldValue;
	}
	else if (const ADCCPickup* Defaults = Item.PickupClass ? Item.PickupClass->GetDefaultObject<ADCCPickup>() : nullptr)
	{
		Value = Defaults->GoldValue;
	}
	return FMath::Max(1, Value / 2);
}

void ADCCCharacterBase::ShopBuy(AActor* VendorActor, FName ItemId, bool bConsumable)
{
	if (HasAuthority())
	{
		Server_ShopBuy_Implementation(VendorActor, ItemId, bConsumable);
	}
	else
	{
		Server_ShopBuy(VendorActor, ItemId, bConsumable);
	}
}

void ADCCCharacterBase::ShopSell(AActor* VendorActor, int32 BagIndex)
{
	if (HasAuthority())
	{
		Server_ShopSell_Implementation(VendorActor, BagIndex);
	}
	else
	{
		Server_ShopSell(VendorActor, BagIndex);
	}
}

void ADCCCharacterBase::Server_ShopBuy_Implementation(AActor* VendorActor, FName ItemId, bool bConsumable)
{
	if (!DCCIntegrity::Allow(this, TEXT("shop"), 5.0f, 10.0f))
	{
		return;
	}
	const ADCCVendorNPC* Vendor = Cast<ADCCVendorNPC>(VendorActor);
	if (!Vendor || !Stats || !Inventory || !IsAlive() || IsDowned()
		|| FVector::Dist(GetActorLocation(), Vendor->GetActorLocation()) > InteractionRange * 1.5f)
	{
		return;
	}

	FText Name;
	if (bConsumable)
	{
		FDCCConsumableDef Def;
		if (!Vendor->SellableConsumableIds.Contains(ItemId) || !Inventory->FindConsumable(ItemId, Def) || !Stats->SpendGold(Def.GoldValue))
		{
			return;
		}
		Inventory->AddConsumable(ItemId, 1);
		Name = Def.DisplayName;
	}
	else
	{
		FDCCEquipmentDef Def;
		if (!Vendor->SellableEquipmentIds.Contains(ItemId) || !Equipment || !Equipment->FindItem(ItemId, Def))
		{
			return;
		}
		if (Inventory->IsFull())
		{
			ShowLocalNotice(NSLOCTEXT("DCC", "ShopBagFull", "Your bag is full. Sell something first."));
			return;
		}
		if (!Stats->SpendGold(Def.GoldValue))
		{
			return;
		}
		if (!Inventory->AddItemRecord(ADCCPickup_Equipment::StaticClass(), Def.DisplayName, Def.MassKilograms, ItemId))
		{
			Stats->AddGold(Def.GoldValue); // refund: the bag said no after all
			return;
		}
		Name = Def.DisplayName;
	}

	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
		NSLOCTEXT("DCC", "LogShopBuy", "{0} buys {1} from {2}. No refunds. There were never refunds."),
		FText::FromString(GetActorNameOrLabel()), Name, Vendor->DisplayName));
	DCCSave::Save(this);
}

void ADCCCharacterBase::Server_ShopSell_Implementation(AActor* VendorActor, int32 BagIndex)
{
	if (!DCCIntegrity::Allow(this, TEXT("shop"), 5.0f, 10.0f))
	{
		return;
	}
	const ADCCVendorNPC* Vendor = Cast<ADCCVendorNPC>(VendorActor);
	const ADCCShopkeeperNPC* Keeper = Cast<ADCCShopkeeperNPC>(VendorActor);
	// Cillinan stands behind the prize counter. The pad is farther than a bar conversation.
	const float Reach = Keeper ? 1600.0f : InteractionRange * 1.5f;
	if ((!Vendor && !Keeper) || !Stats || !Inventory || !Inventory->Items.IsValidIndex(BagIndex) || !IsAlive() || IsDowned()
		|| FVector::Dist(GetActorLocation(), VendorActor->GetActorLocation()) > Reach)
	{
		return;
	}

	const int32 Price = GetShopSellPrice(BagIndex);
	const FText Name = Inventory->Items[BagIndex].DisplayName;
	const FText Buyer = Vendor ? Vendor->DisplayName : Keeper->DisplayName;
	Inventory->Items.RemoveAt(BagIndex);
	Inventory->OnInventoryChanged.Broadcast(Inventory);
	Stats->AddGold(Price);

	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
		NSLOCTEXT("DCC", "LogShopSell", "{0} sells {1} to {2} for {3} gold. It will be on the shelf again by morning, at three times the price."),
		FText::FromString(GetActorNameOrLabel()), Name, Buyer, FText::AsNumber(Price)));
	DCCSave::Save(this);
}

void ADCCCharacterBase::Server_PurchaseEquipment_Implementation(AActor* VendorActor, FName ItemId)
{
	if (!DCCIntegrity::Allow(this, TEXT("shop"), 5.0f, 10.0f))
	{
		return;
	}
	const ADCCVendorNPC* Vendor = Cast<ADCCVendorNPC>(VendorActor);
	if (!Vendor || !Vendor->SellableEquipmentIds.Contains(ItemId) || !IsAlive() || IsDowned())
	{
		return;
	}

	if (FVector::Dist(GetActorLocation(), Vendor->GetActorLocation()) > InteractionRange)
	{
		return;
	}

	if (!Equipment || !Stats)
	{
		return;
	}

	FDCCEquipmentDef Def;
	if (!Equipment->FindItem(ItemId, Def))
	{
		return;
	}

	if (!Stats->SpendGold(Def.GoldValue))
	{
		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
			NSLOCTEXT("DCC", "LogPurchaseFailed", "{0} can't afford {1} ({2}g)."),
			FText::FromString(GetActorNameOrLabel()), Def.DisplayName, FText::AsNumber(Def.GoldValue)));
		return;
	}

	// Same grant path a picked-up ground item already uses (see
	// ADCCPickup::OnPickedUp) - buying is just skipping the trip to the floor.
	Equipment->Equip(ItemId);

	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
		NSLOCTEXT("DCC", "LogPurchase", "{0} buys {1} from {2} for {3}g."),
		FText::FromString(GetActorNameOrLabel()), Def.DisplayName, Vendor->DisplayName, FText::AsNumber(Def.GoldValue)));
}

void ADCCCharacterBase::ApplyConsumableEffects(const TArray<FDCCConsumableEffect>& Effects)
{
	if (!Stats)
	{
		return;
	}

	// This is the whole translation layer between "a drink" (a DCC/Items
	// concept) and the Stats component's ruleset-agnostic primitives - see
	// FDCCConsumableEffect's own comment on why Stats itself never hears the
	// word "consumable".
	for (const FDCCConsumableEffect& Effect : Effects)
	{
		if (Effect.InstantHealthChange > 0)
		{
			Stats->Heal(Effect.InstantHealthChange);
		}
		else if (Effect.InstantHealthChange < 0)
		{
			Stats->ApplyDamage(-Effect.InstantHealthChange);
		}
		if (Effect.InstantManaChange > 0)
		{
			Stats->RestoreMana(Effect.InstantManaChange);
		}

		if (Effect.ModifierAmount != 0)
		{
			Stats->ApplyTimedAbilityModifier(Effect.ModifiedAbility, Effect.ModifierAmount, Effect.ModifierDurationSeconds);
		}
	}
}

void ADCCCharacterBase::Server_PurchaseDrink_Implementation(AActor* VendorActor, FName ConsumableItemId, bool bDrinkNow)
{
	if (!DCCIntegrity::Allow(this, TEXT("shop"), 5.0f, 10.0f))
	{
		return;
	}
	const ADCCVendorNPC* Vendor = Cast<ADCCVendorNPC>(VendorActor);
	if (!Vendor || !Vendor->SellableConsumableIds.Contains(ConsumableItemId) || !IsAlive() || IsDowned() || !Stats || !Inventory)
	{
		return;
	}

	if (FVector::Dist(GetActorLocation(), Vendor->GetActorLocation()) > InteractionRange)
	{
		return;
	}

	FDCCConsumableDef Def;
	if (!Inventory->FindConsumable(ConsumableItemId, Def))
	{
		return;
	}

	if (!Stats->SpendGold(Def.GoldValue))
	{
		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
			NSLOCTEXT("DCC", "LogDrinkFailed", "{0} can't afford {1} ({2}g)."),
			FText::FromString(GetActorNameOrLabel()), Def.DisplayName, FText::AsNumber(Def.GoldValue)));
		return;
	}

	// "House Pour" - a real purchase happened, regardless of whether it's drunk
	// now or stowed for later. Recorded here rather than in each branch below
	// so both count exactly once, not zero or twice.
	if (Achievements)
	{
		Achievements->Record(EDCCAchievementStat::FirstDrinkBought);
	}

	if (bDrinkNow)
	{
		ApplyConsumableEffects(Def.Effects);
		UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::DrinksDowned);

		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
			NSLOCTEXT("DCC", "LogDrinkBought", "{0} orders a {1} from {2} and drinks it right there. {3}g well spent."),
			FText::FromString(GetActorNameOrLabel()), Def.DisplayName, Vendor->DisplayName, FText::AsNumber(Def.GoldValue)));
	}
	else
	{
		Inventory->AddConsumable(ConsumableItemId, 1);

		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
			NSLOCTEXT("DCC", "LogDrinkStowed", "{0} buys a {1} from {2} and pockets it for later. {3}g well spent."),
			FText::FromString(GetActorNameOrLabel()), Def.DisplayName, Vendor->DisplayName, FText::AsNumber(Def.GoldValue)));
	}
}

void ADCCCharacterBase::DCCConsumeStowedDrink(int32 Index)
{
	if (HasAuthority())
	{
		Server_ConsumeStowedDrink_Implementation(Index);
	}
	else
	{
		Server_ConsumeStowedDrink(Index);
	}
}

void ADCCCharacterBase::Server_ConsumeStowedDrink_Implementation(int32 Index)
{
	if (!Inventory || !IsAlive() || IsDowned())
	{
		return;
	}

	FDCCConsumableDef Def;
	if (!Inventory->ConsumeStowedConsumable(Index, Def))
	{
		return;
	}

	ApplyConsumableEffects(Def.Effects);
		UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::DrinksDowned);

	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
		NSLOCTEXT("DCC", "LogDrinkFromPack", "{0} finally gets around to that {1}."),
		FText::FromString(GetActorNameOrLabel()), Def.DisplayName));

	// A skilled item (a med kit and First Aid): an Int skill check; a success
	// adds HealPerSkillRank per Rank on top of the item's own effects.
	if (!Def.LinkedSkillId.IsNone() && Skills && Stats)
	{
		const int32 Rank = Skills->GetSkillRank(Def.LinkedSkillId);
		const int32 Total = RollD20ForSkill(Rank <= 0) + Rank + Stats->GetAbilityModifier(EDCCAbility::Intelligence);
		const int32 Bonus = Total >= 10 ? Rank * Def.HealPerSkillRank : 0;
		if (Bonus > 0)
		{
			Stats->Heal(Bonus);
		}
		NoteSkillUse(Def.LinkedSkillId, Rank);
		ADCCGameState::Log(this, EDCCLogCategory::Announcement, Bonus > 0
			? FText::Format(NSLOCTEXT("DCC", "LogSkilledHeal", "{0} knows what they are doing with it: +{1} more from {2}."),
				FText::FromString(GetActorNameOrLabel()), FText::AsNumber(Bonus), FText::FromName(Def.LinkedSkillId))
			: FText::Format(NSLOCTEXT("DCC", "LogUnskilledHeal", "{0} applies it with more confidence than technique. {1} would have helped."),
				FText::FromString(GetActorNameOrLabel()), FText::FromName(Def.LinkedSkillId)));
	}
}

// Auto-drink (2026-12-07, Zoe: "make potions able to be consumed automatically on a cooldown"). In a fight only: health
// under 35% with a hit in the last 6 s drinks a healing potion from the pack; mana under 25% with mana spent in the last 6 s
// drinks a mana potion. Each kind then waits 20 s. Off with the button by the belt (UDCCSkillComponent::bAutoPotions).
void ADCCCharacterBase::TickAutoPotions()
{
	UWorld* World = GetWorld();
	if (!World || !Stats || !Inventory || !IsPlayerControlled() || !IsAlive() || IsDowned())
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	// What went down since last frame says whether this is a fight, so it is read every frame; the potion check is not.
	if (AutoLastHp >= 0 && Stats->CurrentHitPoints < AutoLastHp) { AutoHurtAt = Now; }
	if (AutoLastMana >= 0 && Stats->CurrentManaPoints < AutoLastMana) { AutoManaSpentAt = Now; }
	AutoLastHp = Stats->CurrentHitPoints;
	AutoLastMana = Stats->CurrentManaPoints;
	if (Now < AutoPotionCheckAt || (Skills && !Skills->bAutoPotions) || Inventory->StowedConsumables.IsEmpty())
	{
		return;
	}
	AutoPotionCheckAt = Now + 0.25;

	constexpr double Cooldown = 20.0;
	constexpr double FightWindow = 6.0;
	auto Drink = [this](bool bMana) -> bool
	{
		// The smallest one that does the job, so a big potion is kept for a big hole.
		int32 Best = INDEX_NONE;
		int32 BestAmount = TNumericLimits<int32>::Max();
		for (int32 i = 0; i < Inventory->StowedConsumables.Num(); ++i)
		{
			FDCCConsumableDef Def;
			if (!Inventory->FindConsumable(Inventory->StowedConsumables[i].ItemId, Def))
			{
				continue;
			}
			int32 Amount = 0;
			bool bHurts = false;
			for (const FDCCConsumableEffect& Effect : Def.Effects)
			{
				Amount += bMana ? Effect.InstantManaChange : Effect.InstantHealthChange;
				bHurts |= Effect.InstantHealthChange < 0 || Effect.ModifierAmount < 0;
			}
			if (Amount > 0 && !bHurts && Amount < BestAmount)
			{
				Best = i;
				BestAmount = Amount;
			}
		}
		if (Best == INDEX_NONE)
		{
			return false;
		}
		FDCCConsumableDef Def;
		Inventory->FindConsumable(Inventory->StowedConsumables[Best].ItemId, Def);
		Server_ConsumeStowedDrink_Implementation(Best);
		if (Wallet)
		{
			Wallet->Tell(FString::Printf(TEXT("Auto-drink: %s. The next one can go in %d s."),
				Def.DisplayName.IsEmpty() ? TEXT("a potion") : *Def.DisplayName.ToString(), int32(20)));
		}
		UE_LOG(LogTemp, Log, TEXT("[DCC AutoPotion] %s drinks %s"), *GetName(), *Def.ItemId.ToString());
		return true;
	};
	if (Now >= AutoHealReadyAt && Now - AutoHurtAt < FightWindow && Stats->MaxHitPoints > 0
		&& Stats->CurrentHitPoints < Stats->MaxHitPoints * 0.35f && Drink(false))
	{
		AutoHealReadyAt = Now + Cooldown;
		AutoLastHp = Stats->CurrentHitPoints; // the heal is not a hit
	}
	if (Now >= AutoManaReadyAt && Now - AutoManaSpentAt < FightWindow && Stats->MaxManaPoints > 0
		&& Stats->CurrentManaPoints < Stats->MaxManaPoints * 0.25f && Drink(true))
	{
		AutoManaReadyAt = Now + Cooldown;
		AutoLastMana = Stats->CurrentManaPoints;
	}
}

void ADCCCharacterBase::OpenLootBox(EDCCLootBoxTier Tier)
{
	if (HasAuthority())
	{
		Server_OpenLootBox_Implementation(Tier);
	}
	else
	{
		Server_OpenLootBox(Tier);
	}
}

void ADCCCharacterBase::Server_OpenLootBox_Implementation(EDCCLootBoxTier Tier)
{
	if (!DCCIntegrity::Allow(this, TEXT("loot box"), 4.0f, 8.0f))
	{
		return;
	}
	// Re-verified here, not trusted from the client's own HUD state - the
	// exact reason every other server entry point in this project re-checks
	// its own gate rather than assuming a client only ever asks when allowed.
	// "Boxes only open in a Safe Room" is a rule about the character's real,
	// server-known location, so this is the one place it can actually be
	// enforced.
	if (!Inventory || !IsAlive() || IsDowned() || !IsInSafeRoom())
	{
		return;
	}

	FDCCOpenedLootBoxResult Result;
	if (!Inventory->TryOpenLootBox(Tier, GetActorLocation(), Result))
	{
		return;
	}
	UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::LootBoxesOpened);

	// Boons apply the exact same way a drink's Effects do - see this
	// function's own translation layer just above. A box grants a blessing,
	// not a bottle, but Stats never needed to know the difference.
	for (const FDCCBoonDef& Boon : Result.Boons)
	{
		ApplyConsumableEffects(Boon.Effects);
	}

	const FText TierName = StaticEnum<EDCCLootBoxTier>()->GetDisplayNameTextByValue((int64)Tier);

	FText BoonSummary = FText::GetEmpty();
	if (!Result.Boons.IsEmpty())
	{
		TArray<FString> BoonNames;
		for (const FDCCBoonDef& Boon : Result.Boons)
		{
			BoonNames.Add(Boon.DisplayName.ToString());
		}
		BoonSummary = FText::Format(
			NSLOCTEXT("DCC", "LogLootBoxBoonSuffix", " Blessed with: {0}."),
			FText::FromString(FString::Join(BoonNames, TEXT(", "))));
	}

	FText Lean = FText::GetEmpty();
	if (!Inventory->LootBoxLeanSkill.IsNone())
	{
		Lean = FText::Format(
			NSLOCTEXT("DCC", "LootBoxLean", " It leaned toward your {0}."),
			FText::FromString(FName::NameToDisplayString(Inventory->LootBoxLeanSkill.ToString(), false)));
	}

	ADCCGameState::Log(this, EDCCLogCategory::Achievement, FText::Format(
		NSLOCTEXT("DCC", "LogLootBoxOpenedLean", "{0} cracks open a {1} box - {2} item(s) hit the floor.{3}{4}"),
		GetLootSourceName(), TierName, FText::AsNumber(Result.Items.Num()), BoonSummary, Lean));
}

void ADCCCharacterBase::ClaimAndOpenAllLootBoxes()
{
	if (HasAuthority())
	{
		Server_ClaimAndOpenAllLootBoxes_Implementation();
	}
	else
	{
		Server_ClaimAndOpenAllLootBoxes();
	}
}

void ADCCCharacterBase::Server_ClaimAndOpenAllLootBoxes_Implementation()
{
	if (!DCCIntegrity::Allow(this, TEXT("loot box"), 4.0f, 8.0f))
	{
		return;
	}
	if (!IsAlive() || IsDowned())
	{
		return;
	}

	// Claiming pays XP/Favor and is unconditional, matching the existing
	// per-achievement Claim button exactly - only the box-opening half below
	// is a Safe Room privilege, so a call made in the field still banks
	// everything except the boxes themselves.
	if (Achievements)
	{
		TArray<FName> Pending;
		Achievements->GetPendingRewardIds(Pending);
		for (FName Id : Pending)
		{
			Achievements->RequestClaimReward(Id);
		}
	}

	if (!Inventory)
	{
		return;
	}

	if (!IsInSafeRoom())
	{
		ShowLocalNotice(NSLOCTEXT("DCC", "LootBoxesAwaitSafeRoom",
			"Rewards claimed. Sealed boxes can only be opened in a Safe Room."));
		return;
	}

	// Counted, not opened yet - TryOpenLootBox rolls and spawns the instant
	// it is called, and the whole point of this reveal (per Zoe's own
	// reference - the Avatar State's line of past lives, stretching away
	// from the one standing still in front of it) is to show every sealed
	// box at once, in a line, before anything is actually opened.
	TArray<EDCCLootBoxTier> BoxLineup;
	for (uint8 TierIndex = 1; TierIndex < (uint8)EDCCLootBoxTier::MAX; ++TierIndex)
	{
		const EDCCLootBoxTier Tier = (EDCCLootBoxTier)TierIndex;
		const int32 Count = Inventory->GetLootBoxCount(Tier);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			BoxLineup.Add(Tier);
		}
	}

	if (BoxLineup.IsEmpty())
	{
		ShowLocalNotice(NSLOCTEXT("DCC", "NoLootBoxesToOpen", "Nothing sealed to open."));
		return;
	}

	// Rooted for the whole reveal, same shared lock BeginReviveChannel uses -
	// "stuck in place" is the point, not a side effect. Scales with how many
	// boxes there are to look at, clamped so five boxes is not a blink and
	// fifty is not a coffee break.
	const float RevealSeconds = FMath::Clamp(0.6f * BoxLineup.Num(), 2.0f, 8.0f);
	BeginCastLock(RevealSeconds);

	// Receding directly away from the crawler, not sideways - the reference
	// image's whole composition is a line running INTO the distance in front
	// of whoever is standing still for it, not a row beside them.
	const FVector Forward = GetActorForwardVector();
	const FVector LineStart = GetActorLocation() + Forward * 200.0f;
	constexpr float StepDistance = 140.0f;

	for (AActor* OldProp : LootBoxRevealProps)
	{
		if (IsValid(OldProp))
		{
			OldProp->Destroy();
		}
	}
	LootBoxRevealProps.Reset();

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (int32 Index = 0; Index < BoxLineup.Num(); ++Index)
	{
		const FVector SpawnLocation = LineStart + Forward * (StepDistance * Index);

		if (ADCCLootBoxStation* Prop = GetWorld()->SpawnActor<ADCCLootBoxStation>(
			ADCCLootBoxStation::StaticClass(), SpawnLocation, GetActorRotation(), SpawnParams))
		{
			// A sealed prop, not a real station - it never registers a real
			// tier count and TryPlayerInteract is never called on it, so
			// there is nothing here for a passing ally to accidentally
			// "open" early. Just the right colour standing in the line.
			Prop->Tier = BoxLineup[Index];
			LootBoxRevealProps.Add(Prop);
		}
	}

	TWeakObjectPtr<ADCCCharacterBase> WeakSelf(this);
	const int32 BoxCount = BoxLineup.Num();

	FTimerDelegate Finish;
	Finish.BindLambda([WeakSelf, BoxLineup = MoveTemp(BoxLineup), LineStart, Forward, BoxCount]()
	{
		if (!WeakSelf.IsValid())
		{
			return;
		}

		ADCCCharacterBase* Self = WeakSelf.Get();

		for (AActor* Prop : Self->LootBoxRevealProps)
		{
			if (IsValid(Prop))
			{
				Prop->Destroy();
			}
		}
		Self->LootBoxRevealProps.Reset();

		if (!Self->Inventory)
		{
			return;
		}

		int32 Opened = 0;
		for (int32 Index = 0; Index < BoxLineup.Num(); ++Index)
		{
			const FVector SpawnLocation = LineStart + Forward * (140.0f * Index);

			FDCCOpenedLootBoxResult Result;
			if (Self->Inventory->TryOpenLootBox(BoxLineup[Index], SpawnLocation, Result))
			{
				for (const FDCCBoonDef& Boon : Result.Boons)
				{
					Self->ApplyConsumableEffects(Boon.Effects);
				}
				++Opened;
			}
		}

		if (Opened > 0)
		{
			ADCCGameState::Log(Self, EDCCLogCategory::Achievement, FText::Format(
				NSLOCTEXT("DCC", "LogLootBoxOpenedAll", "{0} claims everything owed - {1} box(es) cracked open in one go."),
				Self->GetLootSourceName(), FText::AsNumber(Opened)));
		}
	});

	GetWorldTimerManager().SetTimer(LootBoxRevealTimer, Finish, RevealSeconds, false);

	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
		NSLOCTEXT("DCC", "LogLootBoxRevealStart", "{0} lines up {1} sealed box(es). The line stretches out ahead of them."),
		GetLootSourceName(), FText::AsNumber(BoxCount)));
}

// ---------------------------------------------------------------------------
// Weapon skills and explosives (2026-11-13), per the DCC books
// ---------------------------------------------------------------------------

namespace
{
	/** d20, or the lower of two when untrained (the books' Disadvantage). */
	int32 RollD20(bool bDisadvantage)
	{
		const int32 First = FMath::RandRange(1, 20);
		return bDisadvantage ? FMath::Min(First, FMath::RandRange(1, 20)) : First;
	}

	FText ItemName(const FDCCEquipmentDef& Def)
	{
		return Def.DisplayName.IsEmpty() ? FText::FromName(Def.ItemId) : Def.DisplayName;
	}
}

bool ADCCCharacterBase::GetMainHandDef(FDCCEquipmentDef& Out) const
{
	if (!Equipment)
	{
		return false;
	}
	const FName Held = Equipment->GetEquippedId(EDCCEquipmentSlot::MainHand);
	return !Held.IsNone() && Equipment->FindItem(Held, Out);
}

void ADCCCharacterBase::NoteSkillUse(FName SkillId, int32 Rank)
{
	if (SkillId.IsNone() || !Skills)
	{
		return;
	}
	// Known skills get their advancement mark; unknown ones count towards
	// learning them, which is how the tutorial floors hand out new skills.
	if (Rank > 0)
	{
		Skills->MarkSkillUsed(SkillId);
	}
	else
	{
		Skills->RecordUntrainedAttempt(SkillId);
	}
}

FDCCAttackResult ADCCCharacterBase::ThrowExplosive(ADCCCharacterBase* Target, const FDCCEquipmentDef& Def)
{
	FDCCAttackResult Result;
	UDCCRuleset* Ruleset = Stats ? Stats->GetRuleset() : nullptr;
	if (!Ruleset || !Target || !Target->Stats)
	{
		return Result;
	}

	const FText Who = FText::FromString(GetActorNameOrLabel());
	const FText What = ItemName(Def);

	// 1. Handling. Before it leaves your hand, it has to not go off in it.
	const int32 HandleRank = (!Def.HandlingSkillId.IsNone() && Skills) ? Skills->GetSkillRank(Def.HandlingSkillId) : 0;
	const bool bUntrainedHandling = !Def.HandlingSkillId.IsNone() && HandleRank <= 0;
	const int32 Natural = RollD20(bUntrainedHandling);
	int32 FumbleAt = Def.FumbleOnNatural;
	if (Def.HandlingSkillId == TEXT("GoblinExplosives") && HandleRank >= 5)
	{
		FumbleAt = FMath::Min(FumbleAt, 3);
	}
	NoteSkillUse(Def.HandlingSkillId, HandleRank);

	const int32 Die = FMath::Max(4, Def.WeaponDamageDie);
	// Three dice, not two (2026-12-03, Zoe: "higher damage but single use"): it is gone after one throw, so it has to matter.
	const int32 BaseDamage = FMath::RandRange(1, Die) + FMath::RandRange(1, Die) + FMath::RandRange(1, Die) + HandleRank / 2;

	if (Natural <= FumbleAt)
	{
		Result.Check.Roll = Natural;
		Result.Check.bCriticalFailure = true;
		ADCCGameState::Log(this, EDCCLogCategory::Combat, FText::Format(
			NSLOCTEXT("DCC", "LogExplosiveFumble", "{0} fumbles the {1} (natural {2}). It goes off exactly where they are standing. Chat has clipped it already."),
			Who, What, FText::AsNumber(Natural)));
		Detonate(GetActorLocation(), Def, BaseDamage);
		Multicast_PlayAttack(Target, false);
		return Result;
	}

	const int32 HandleTotal = Natural + HandleRank + Stats->GetAbilityModifier(EDCCAbility::Intelligence);
	if (HandleTotal < 8)
	{
		Result.Check.Roll = Natural;
		ADCCGameState::Log(this, EDCCLogCategory::Combat, FText::Format(
			NSLOCTEXT("DCC", "LogExplosiveDud", "{0}'s {1} is a dud. It lands with a sad little clunk. The audience boos the fuse."),
			Who, What));
		Multicast_PlayAttack(Target, false);
		return Result;
	}

	// 2. The throw: an Attack Skill Check with Throwing (Str) against Evade.
	const FName ThrowSkill = Def.WeaponSkillId.IsNone() ? FName(TEXT("Throwing")) : Def.WeaponSkillId;
	const int32 ThrowRank = Skills ? Skills->GetSkillRank(ThrowSkill) : 0;
	Result = Ruleset->ResolveAttack(Stats->GetEnhanced(), EDCCAbility::Strength, Die,
		Target->Stats->GetEnhanced(), Target->Stats->Level, ThrowRank,
		Target->Equipment ? Target->Equipment->GetEvadeBonus() : 0);
	if (ThrowRank <= 0)
	{
		const FDCCAttackResult Second = Ruleset->ResolveAttack(Stats->GetEnhanced(), EDCCAbility::Strength, Die,
			Target->Stats->GetEnhanced(), Target->Stats->Level, 0,
			Target->Equipment ? Target->Equipment->GetEvadeBonus() : 0);
		if (Second.Check.Total < Result.Check.Total)
		{
			Result = Second;
		}
	}
	NoteSkillUse(ThrowSkill, ThrowRank);

	// 3. Where it lands. A miss lands as many feet off as it missed by, in a
	// random direction (the books' scatter rule), so near misses still hurt.
	FVector Landing = Target->GetActorLocation();
	int32 MissedByFeet = 0;
	if (!Result.bHit)
	{
		MissedByFeet = FMath::Max(1, Result.Check.DifficultyClass - Result.Check.Total);
		const float Angle = FMath::FRandRange(0.0f, 2.0f * PI);
		Landing += FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f) * (MissedByFeet * 30.48f);
	}

	ADCCGameState::Log(this, EDCCLogCategory::Combat, Result.bHit
		? FText::Format(NSLOCTEXT("DCC", "LogExplosiveHit", "{0} lobs the {1} right onto {2}."), Who, What, FText::FromString(Target->GetActorNameOrLabel()))
		: FText::Format(NSLOCTEXT("DCC", "LogExplosiveMiss", "{0} lobs the {1}. It lands {2} feet wide."), Who, What, FText::AsNumber(MissedByFeet)));

	Result.Damage = BaseDamage;
	Detonate(Landing, Def, BaseDamage);
	Multicast_PlayAttack(Target, Result.bHit);
	return Result;
}

void ADCCCharacterBase::SpendExplosive(const FDCCEquipmentDef& Def)
{
	if (!HasAuthority() || !Equipment)
	{
		return;
	}
	const int32 Left = Equipment->UseUpSlot(Def.Slot);
	UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::ExplosivesThrown);
	if (IsPlayerControlled())
	{
		NotifyClimber(Left > 0
			? FText::Format(NSLOCTEXT("DCC", "ExplosiveNext", "{0} thrown. {1} more in the bag, one's in your hand."), Def.DisplayName, FText::AsNumber(Left - 1))
			: FText::Format(NSLOCTEXT("DCC", "ExplosiveLast", "That was your last {0}. Bare hands now."), Def.DisplayName));
	}
}

void ADCCCharacterBase::Detonate(const FVector& Where, const FDCCEquipmentDef& Def, int32 Damage)
{
	UWorld* World = GetWorld();
	if (!World || !HasAuthority())
	{
		return;
	}

	const float Radius = FMath::Max(100.0f, Def.SplashRadius);
	TArray<ADCCCharacterBase*> Victims;
	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		ADCCCharacterBase* Victim = *It;
		if (Victim && Victim->IsAlive() && Victim->Stats && FVector::Dist(Victim->GetActorLocation(), Where) <= Radius)
		{
			Victims.Add(Victim);
		}
	}

	// Everyone in the blast, friends and the thrower included. Explosives are
	// not a precision instrument and the audience would not have it otherwise.
	int32 Total = 0;
	for (ADCCCharacterBase* Victim : Victims)
	{
		const float Falloff = 1.0f - 0.5f * FMath::Clamp(FVector::Dist(Victim->GetActorLocation(), Where) / Radius, 0.0f, 1.0f);
		const int32 Dealt = FMath::Max(1, FMath::RoundToInt(Damage * Falloff));
		Victim->Stats->ApplyDamage(Dealt, Def.WeaponDamageType);
		NoteDamageDealtTo(Victim, Dealt);
		Victim->ReactToHitFrom(Where, Def.WeaponDamageType);
		Total += Dealt;
		if (!Victim->Stats->IsAlive() && Victim != this && IsHostileTo(Victim))
		{
			AwardKillExperience(Victim);
		}
	}
	UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::DamageDealt, Total);

	TArray<ADCCDialogueNPC*> Bystanders;
	ADCCDialogueNPC::FindInArea(World, Where, FVector::ForwardVector, Radius, 180.0f, Bystanders);
	for (ADCCDialogueNPC* Npc : Bystanders)
	{
		const float Falloff = 1.0f - 0.5f * FMath::Clamp(FVector::Dist(Npc->GetActorLocation(), Where) / Radius, 0.0f, 1.0f);
		Npc->TakeHit(this, FMath::Max(1, FMath::RoundToInt(Damage * Falloff)));
	}

	Multicast_Explosion(Where, Radius, Def.WeaponDamageType == EDCCDamageType::Fire);
}

void ADCCCharacterBase::Multicast_Explosion_Implementation(FVector Where, float Radius, bool bFire)
{
	UWorld* World = GetWorld();
	if (!World || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	DCCFeedback::Bang(World, Where, Radius / 400.0f); // the bang (it had a flash and particles, but no sound)

	const TCHAR* Bang = bFire
		? TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Explosion.NS_Free_Spells_Explosion")
		: TEXT("/Game/NiagaraExamples/FX_Explosions/NS_Dirt_Explosion_Small.NS_Dirt_Explosion_Small");
	if (UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, Bang))
	{
		const float Scale = FMath::Clamp(Radius / 450.0f, 0.4f, 1.5f);
		DCCSpellBook::SpawnPuff(this, System, Where, Scale, 1.6f, 2500.0f);
	}

	// A hard, short flash: reads as a bang even where the particles are thin.
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (APointLight* Flash = World->SpawnActor<APointLight>(Where + FVector(0.0f, 0.0f, 80.0f), FRotator::ZeroRotator, Params))
	{
		Flash->SetReplicates(false);
		if (UPointLightComponent* Light = Cast<UPointLightComponent>(Flash->GetLightComponent()))
		{
			Light->SetMobility(EComponentMobility::Movable);
			Light->SetIntensity(60000.0f);
			Light->SetAttenuationRadius(Radius * 3.0f);
			Light->SetLightColor(bFire ? FLinearColor(1.0f, 0.45f, 0.15f) : FLinearColor(1.0f, 0.8f, 0.55f));
			Light->SetCastShadows(false);
		}
		Flash->SetLifeSpan(0.18f);
	}

	// Shake whoever is close enough to feel it.
	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		const APawn* Viewer = PC->GetPawn();
		if (Viewer && FVector::Dist(Viewer->GetActorLocation(), Where) < Radius * 4.0f && HurtCameraShake)
		{
			PC->ClientStartCameraShake(HurtCameraShake, 1.5f);
		}
	}
}

// ---------------------------------------------------------------------------
// Loot box screen (2026-11-12): open one box or a batch, reveal the contents
// ---------------------------------------------------------------------------

bool ADCCCharacterBase::CanOpenLootBoxesHere(FText& OutWhyNot) const
{
	if (!IsAlive() || IsDowned())
	{
		OutWhyNot = NSLOCTEXT("DCC", "LootBoxDown", "Sponsors do not deliver to the deceased.");
		return false;
	}
	if (IsInSafeRoom())
	{
		return true;
	}

	// The books keep boxes to Safe Rooms. The World Dungeon has none, so a
	// cleared room counts: nothing hostile within shouting distance.
	constexpr float ThreatRadius = 2500.0f;
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
	{
		const ADCCCharacterBase* Other = *It;
		// The Training Grounds' dummies and sparring interns are behind the Safe Room's south wall: they want nobody dead.
		if (Other && Other != this && Other->IsAlive() && IsHostileTo(Other) && !Other->Tags.Contains(ADCCTrainingGrounds::TrainingTag)
			&& FVector::DistSquared(Other->GetActorLocation(), GetActorLocation()) < FMath::Square(ThreatRadius))
		{
			OutWhyNot = NSLOCTEXT("DCC", "LootBoxHot",
				"Boxes do not open while something nearby wants you dead. Clear the room, or find a Safe Room.");
			return false;
		}
	}
	return true;
}

void ADCCCharacterBase::RequestOpenLootBoxes(EDCCLootBoxTier Tier, int32 Count)
{
	if (HasAuthority())
	{
		Server_OpenLootBoxBatch_Implementation(Tier, Count);
	}
	else
	{
		Server_OpenLootBoxBatch(Tier, Count);
	}
}

void ADCCCharacterBase::Server_OpenLootBoxBatch_Implementation(EDCCLootBoxTier Tier, int32 Count)
{
	if (!DCCIntegrity::Allow(this, TEXT("loot box"), 4.0f, 8.0f))
	{
		return;
	}
	FDCCLootBoxReveal Reveal;
	Reveal.Tier = Tier;

	FText WhyNot;
	if (!Inventory || !CanOpenLootBoxesHere(WhyNot))
	{
		Reveal.Message = WhyNot;
		Client_LootBoxReveal(Reveal);
		return;
	}

	// Which boxes, in order. None means every box owned, best last so the
	// batch ends on its biggest moment.
	TArray<EDCCLootBoxTier> Boxes;
	if (Tier == EDCCLootBoxTier::None)
	{
		for (uint8 TierIndex = 1; TierIndex < (uint8)EDCCLootBoxTier::MAX; ++TierIndex)
		{
			for (int32 i = 0; i < Inventory->GetLootBoxCount((EDCCLootBoxTier)TierIndex); ++i)
			{
				Boxes.Add((EDCCLootBoxTier)TierIndex);
			}
		}
	}
	else
	{
		for (int32 i = 0; i < FMath::Min(Count, Inventory->GetLootBoxCount(Tier)); ++i)
		{
			Boxes.Add(Tier);
		}
	}

	// A sanity cap on one request, not a gameplay rule.
	if (Boxes.Num() > 60)
	{
		Boxes.SetNum(60);
	}

	FName BestLean = NAME_None;
	int32 BestLeanRank = -1;

	for (const EDCCLootBoxTier BoxTier : Boxes)
	{
		FDCCOpenedLootBoxResult Result;
		if (!Inventory->TryOpenLootBox(BoxTier, GetActorLocation(), Result, this))
		{
			continue;
		}
		UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::LootBoxesOpened);

		if (!Inventory->LootBoxLeanSkill.IsNone() && Inventory->LootBoxLeanRank > BestLeanRank)
		{
			BestLean = Inventory->LootBoxLeanSkill;
			BestLeanRank = Inventory->LootBoxLeanRank;
		}

		++Reveal.BoxCount;
		Reveal.Tier = FMath::Max(Reveal.Tier, BoxTier);

		for (const FDCCRolledLoot& Rolled : Result.Items)
		{
			FDCCLootRevealEntry Entry;
			if (!Rolled.EquipmentItemId.IsNone())
			{
				Entry.Kind = EDCCLootRevealKind::Item;
				Entry.ItemId = Rolled.EquipmentItemId;
			}
			else if (Rolled.Gold > 0)
			{
				Entry.Kind = EDCCLootRevealKind::Gold;
				Entry.Amount = Rolled.Gold;
			}
			else
			{
				Entry.Kind = EDCCLootRevealKind::Item;
				const ADCCPickup* Defaults = Rolled.PickupClass ? Rolled.PickupClass.GetDefaultObject() : nullptr;
				Entry.Name = Defaults && !Defaults->DisplayName.IsEmpty()
					? Defaults->DisplayName
					: FText::FromString(GetNameSafe(Rolled.PickupClass.Get()));
				Entry.Detail = NSLOCTEXT("DCC", "LootRevealOnFloor", "Too big for the bag. It is at your feet.");
			}
			Reveal.Entries.Add(Entry);
		}

		for (const FName& PotionId : Result.Consumables)
		{
			FDCCLootRevealEntry Entry;
			Entry.Kind = EDCCLootRevealKind::Item;
			FDCCConsumableDef PotionDef;
			Entry.Name = Inventory->FindConsumable(PotionId, PotionDef) && !PotionDef.DisplayName.IsEmpty()
				? PotionDef.DisplayName : FText::FromString(FName::NameToDisplayString(PotionId.ToString(), false));
			Entry.Detail = NSLOCTEXT("DCC", "LootRevealPotion", "In your pack. Drink it from the belt.");
			Reveal.Entries.Add(Entry);
		}
		for (const FDCCBoonDef& Boon : Result.Boons)
		{
			ApplyConsumableEffects(Boon.Effects);

			FDCCLootRevealEntry Entry;
			Entry.Kind = EDCCLootRevealKind::Boon;
			Entry.Name = Boon.DisplayName;
			Entry.Detail = Boon.Description;
			Reveal.Entries.Add(Entry);
		}
	}

	if (Reveal.BoxCount == 0)
	{
		Reveal.Message = NSLOCTEXT("DCC", "LootBoxNone", "Nothing sealed to open.");
	}
	else
	{
		FText Lean = FText::GetEmpty();
		if (!BestLean.IsNone())
		{
			Lean = FText::Format(
				NSLOCTEXT("DCC", "LootBoxLean", " It leaned toward your {0}."),
				FText::FromString(FName::NameToDisplayString(BestLean.ToString(), false)));
		}

		ADCCGameState::Log(this, EDCCLogCategory::Achievement, FText::Format(
			NSLOCTEXT("DCC", "LogLootBoxBatchLean", "{0} opens {1} {1}|plural(one=box,other=boxes) on camera. {2} {2}|plural(one=thing,other=things) inside.{3}"),
			GetLootSourceName(), FText::AsNumber(Reveal.BoxCount), FText::AsNumber(Reveal.Entries.Num()), Lean));
		// On the unboxing stage's square, it goes up on the big screen (2026-12-07).
		int32 Left = 0;
		for (uint8 TierIndex = 1; TierIndex < (uint8)EDCCLootBoxTier::MAX; ++TierIndex)
		{
			Left += Inventory->GetLootBoxCount((EDCCLootBoxTier)TierIndex);
		}
		ADCCUnboxingStage::OnBoxesOpened(this, Reveal, Tier == EDCCLootBoxTier::None && Left == 0);
	}

	Client_LootBoxReveal(Reveal);
}

void ADCCCharacterBase::Client_LootBoxReveal_Implementation(const FDCCLootBoxReveal& Reveal)
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (ADCCHUD* DCCHUD = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		DCCHUD->ReceiveLootBoxReveal(Reveal);
	}
}

void ADCCCharacterBase::ToggleRecording()
{
	if (HasAuthority())
	{
		Server_SetRecording_Implementation(!bRecordingFootage);
	}
	else
	{
		Server_SetRecording(!bRecordingFootage);
	}
}

void ADCCCharacterBase::Server_SetRecording_Implementation(bool bRecording)
{
	bRecordingFootage = bRecording && IsAlive() && !IsDowned();
	for (TActorIterator<ADCCArcadeHaunt> It(GetWorld()); It; ++It)
	{
		bRecordingFootage &= !It->bPrimetime;
		break;
	}
}

void ADCCCharacterBase::ToggleGearBench()
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (ADCCHUD* DCCHUD = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		DCCHUD->ToggleGearBench();
	}
}

void ADCCCharacterBase::ToggleLootBoxScreen()
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (ADCCHUD* DCCHUD = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		DCCHUD->ToggleLootBoxScreen();
	}
}

void ADCCCharacterBase::Server_LootOne_Implementation(AActor* Source, int32 Index)
{
	IDCCLootSource* LootSource = Cast<IDCCLootSource>(Source);
	if (!LootSource || !IsAlive() || IsDowned())
	{
		return;
	}

	if (FVector::Dist(GetActorLocation(), Source->GetActorLocation()) > InteractionRange)
	{
		return;
	}

	LootSource->LootOne(Index, this);
}

void ADCCCharacterBase::Server_LootAll_Implementation(AActor* Source)
{
	IDCCLootSource* LootSource = Cast<IDCCLootSource>(Source);
	if (!LootSource || !IsAlive() || IsDowned())
	{
		return;
	}

	if (FVector::Dist(GetActorLocation(), Source->GetActorLocation()) > InteractionRange)
	{
		return;
	}

	// Checked before LootAll empties it, and only counted if there was
	// genuinely something to take - an empty corpse or chest is not a
	// container "looted."
	const bool bHadLoot = LootSource->HasAnyLoot();

	LootSource->LootAll(this);

	if (bHadLoot)
	{
		UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::ContainersLooted);
	}

	ADCCGameState::Log(this, EDCCLogCategory::Encounter, FText::Format(
		NSLOCTEXT("DCC", "LogLootAll", "{0} empties {1} out."),
		FText::FromString(GetActorNameOrLabel()), LootSource->GetLootSourceName()));
}

void ADCCCharacterBase::Server_StowLootSource_Implementation(AActor* Source)
{
	IDCCLootSource* LootSource = Cast<IDCCLootSource>(Source);
	if (!LootSource || !IsAlive() || IsDowned())
	{
		return;
	}

	if (FVector::Dist(GetActorLocation(), Source->GetActorLocation()) > InteractionRange)
	{
		return;
	}

	const bool bHadLoot = LootSource->HasAnyLoot();

	ADCCGameState::Log(this, EDCCLogCategory::Encounter, FText::Format(
		NSLOCTEXT("DCC", "LogStow", "{0} pockets {1} whole. Grim, but efficient."),
		FText::FromString(GetActorNameOrLabel()), LootSource->GetLootSourceName()));

	LootSource->StowInto(this);

	if (bHadLoot)
	{
		UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::ContainersLooted);
	}
}

void ADCCCharacterBase::OpenChat(ADCCCharacterBase* Target)
{
	if (!Target || Target == this || !Target->IsAlive() || (Target->IsHostileTo(this) && !Target->CanParley()))
	{
		return;
	}

	PendingTalkTarget = nullptr;

	InteractionTarget = Target;
	InteractionIndex = 0;
	BuildInteractionOptions();
}

void ADCCCharacterBase::HandleScroll(int32 Delta)
{
	if (ADCCCasinoCascade* Casino = ADCCCasinoCascade::Get(GetWorld()))
	{
		if (Casino->IsSeated(this))
		{
			Casino->LocalScroll(this, Delta);
			return;
		}
	}
	if (bInSelfieMode) { CycleSelfiePose(Delta); return; }
	if (bEmoteMenuOpen) { CycleEmoteMenu(Delta); return; }
	if (VendorTargetActor) { CycleVendorMenu(Delta); return; }
	if (LootTargetActor) { CycleLootMenu(Delta); return; }
	if (OathgateTargetActor) { CycleOathgateMenu(Delta); return; }
	if (NPCInteractionTarget) { CycleNPCInteractionMenu(Delta); return; }
	// The interaction list still owns the wheel when it has rows. With nothing
	// open it used to return immediately, so the belt step only runs then.
	if (!InteractionOptions.IsEmpty())
	{
		CycleInteractionOption(Delta);
		return;
	}
	if (bRecordingFootage)
	{
		NudgeBodyCamZoom(Delta);
		return;
	}
	CycleBeltAim(Delta);
}

void ADCCCharacterBase::CycleBeltAim(int32 Delta)
{
	// A skill owns the next click. The wheel must not take it or change it.
	if (Delta == 0 || bHasDied || !SelectedSkillId.IsNone())
	{
		return;
	}
	TArray<FDCCBeltEntry> Belt;
	GetBelt(Belt);
	TArray<int32> Aimed;
	for (int32 i = 0; i < Belt.Num(); ++i)
	{
		if (Belt[i].bAimed)
		{
			Aimed.Add(i);
		}
	}
	if (Aimed.IsEmpty())
	{
		return;
	}
	int32 Current = INDEX_NONE;
	for (int32 i = 0; i < Aimed.Num(); ++i)
	{
		if (IsBeltArmed(Belt[Aimed[i]]))
		{
			Current = i;
			break;
		}
	}
	// The disarmed state sits after the last aimed slot, so the wheel is a loop.
	const int32 Steps = Aimed.Num() + 1;
	const int32 Ring = Current == INDEX_NONE ? Aimed.Num() : Current;
	const int32 Next = ((Ring + Delta) % Steps + Steps) % Steps;
	if (Next == Aimed.Num())
	{
		DisarmBelt();
		return;
	}
	const FDCCBeltEntry& Entry = Belt[Aimed[Next]];
	ArmedBeltKind = int32(Entry.Kind);
	ArmedBeltItem = Entry.ItemId;
}

void ADCCCharacterBase::CycleInteractionOption(int32 Delta)
{
	if (!InteractionTarget || InteractionOptions.IsEmpty())
	{
		return;
	}

	const int32 Count = InteractionOptions.Num();

	// Wraps in both directions - scrolling past the end of a nine-item list to
	// reach "Leave" at the top is faster than scrolling back.
	InteractionIndex = ((InteractionIndex + Delta) % Count + Count) % Count;
}

void ADCCCharacterBase::CloseSideMenus()
{
	bFFOpen = false;
	FFProceed = nullptr;
	if (Wallet)
	{
		Wallet->OpenBench = -1;
	}
	InteractionTarget = nullptr;
	InspectedCharacter = nullptr;
	bQuestionsOpen = false;
	bTradeOpen = false;
	InteractionOptions.Reset();
	InteractionIndex = 0;
	bEmoteMenuOpen = false;
	CloseLootMenu();
	CloseVendorMenu();
	CloseOathgatePrompt();
	CloseNPCInteraction();
}

bool ADCCCharacterBase::HasSideMenu() const
{
	return NPCInteractionTarget || VendorTargetActor || LootTargetActor || OathgateTargetActor
		|| bEmoteMenuOpen || InteractionTarget || bFFOpen || (Wallet && Wallet->OpenBench >= 0);
}

void ADCCCharacterBase::LeaveCasinoSeat()
{
	ADCCCasinoCascade* Casino = ADCCCasinoCascade::Get(GetWorld());
	if (!Casino || !Casino->IsSeated(this) || !(IsLocallyControlled() || HasAuthority()))
	{
		return;
	}
	if (HasAuthority())
	{
		Server_CasinoAction_Implementation(3, 0);
	}
	else
	{
		Server_CasinoAction(3, 0);
	}
}

void ADCCCharacterBase::CloseInteraction()
{
	// Esc puts the phone down (the photo pose used to be cancelled with C).
	if (bInSelfieMode)
	{
		ToggleSelfieMode();
		return;
	}
	// The "allies in range" question says Esc cancels it; it never did (2026-12-06).
	if (bFFOpen)
	{
		AnswerFriendlyFire(false);
		return;
	}
	// One press closes the thing in front. A Tab sheet, a shop, or a talk menu
	// goes away without also standing up from a casino seat.
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		if (Hud->IsMenuVisible())
		{
			Hud->ToggleMenu();
			return;
		}
		if (Hud->DismissOverlay())
		{
			return;
		}
	}
	if (HasSideMenu())
	{
		CloseSideMenus();
		return;
	}
	if (const ADCCCasinoCascade* Casino = ADCCCasinoCascade::Get(GetWorld()); Casino && Casino->IsSeated(this))
	{
		LeaveCasinoSeat();
		return;
	}
	// Nothing in front to close: Esc opens the Esc menu (2026-12-06, Zoe: "we need an escape to open main menu"). A
	// Canvas panel that closes itself on Esc (the suggestion box, pockets, a trade) still wants the cursor at this point,
	// so it closes alone and the menu does not also pop up.
	if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr; Hud && !Hud->IsAnyPanelOpen())
	{
		Hud->TogglePauseMenu();
	}
}

void ADCCCharacterBase::ResolveSocialCheck(ADCCCharacterBase* Target, bool bIntimidate)
{
	UDCCRuleset* Ruleset = Stats ? Stats->GetRuleset() : nullptr;
	if (!Ruleset || !Target)
	{
		return;
	}

	const int32 Difficulty = bIntimidate ? IntimidateDifficulty : PersuadeDifficulty;

	// Routed through the Skill system (2026-08-23) rather than a flat CHA
	// check, so Rank - and any Race/Class benefit granting Advantage - actually
	// do something. FirstImpressions/QuickWit are this project's own existing
	// ids for Intimidate/Persuade (below still marks whichever one fired, so
	// there is exactly one mark call for this function, not two).
	static const FName IntimidateSkillId(TEXT("FirstImpressions"));
	static const FName PersuadeSkillId(TEXT("QuickWit"));
	const FName SkillId = bIntimidate ? IntimidateSkillId : PersuadeSkillId;

	const bool bKnown = Skills && Skills->IsSkillKnown(SkillId);
	const int32 SkillRank = Skills ? Skills->GetSkillRank(SkillId) : 0;

	// Charisma, per the published social skills. The roll is real and the result
	// is reported in full - the narrator layer describes outcomes, it never
	// decides them.
	const FDCCCheckResult Check = Ruleset->ResolveSkillCheck(
		Stats->GetEnhanced(), EDCCAbility::Charisma, SkillRank, Difficulty, /*bUntrained=*/!bKnown);

	if (Skills)
	{
		if (bKnown)
		{
			Skills->MarkSkillUsed(SkillId);
		}
		else
		{
			Skills->RecordUntrainedAttempt(SkillId);
		}
	}

	const FText SelfName = FText::FromString(GetActorNameOrLabel());
	const FText TargetName = Target->DisplayName.IsEmpty()
		? FText::FromString(Target->GetActorNameOrLabel())
		: Target->DisplayName;

	if (Check.bSuccess)
	{
		// Success on either verb warms them to you. That is what makes Recruit
		// reachable, and it is the only thing in this menu that changes state.
		Target->bBefriended = true;
		Target->OnRep_Befriended();
		DCCRivalDeeds::Report(this, Cast<ADCCEnemyCharacter>(Target), bIntimidate ? EDCCDeed::Intimidated : EDCCDeed::Persuaded, 0);

		ADCCGameState::LogRoll(this, EDCCLogCategory::Skill, FText::Format(
			bIntimidate
				? NSLOCTEXT("DCC", "LogIntimidateWin", "{0} leans on {1}. ({2} vs {3}) They decide agreeing is cheaper.")
				: NSLOCTEXT("DCC", "LogPersuadeWin", "{0} talks {1} round. ({2} vs {3})"),
			SelfName, TargetName,
			FText::AsNumber(Check.Total), FText::AsNumber(Check.DifficultyClass)),
			this, Target, Check.bCriticalSuccess, Check.bCriticalFailure, EDCCAbility::Charisma, SkillId);
	}
	else
	{
		ADCCGameState::LogRoll(this, EDCCLogCategory::Skill, FText::Format(
			bIntimidate
				? NSLOCTEXT("DCC", "LogIntimidateFail", "{0} tries to lean on {1} and it lands badly. ({2} vs {3})")
				: NSLOCTEXT("DCC", "LogPersuadeFail", "{0} fails to convince {1}. ({2} vs {3})"),
			SelfName, TargetName,
			FText::AsNumber(Check.Total), FText::AsNumber(Check.DifficultyClass)),
			this, Target, Check.bCriticalSuccess, Check.bCriticalFailure, EDCCAbility::Charisma, SkillId);
	}

	if (!Check.bSuccess)
	{
		DCCRivalDeeds::Report(this, Cast<ADCCEnemyCharacter>(Target), bIntimidate ? EDCCDeed::IntimidateFailed : EDCCDeed::PersuadeFailed, 0);
	}

	// Intimidation is content whichever way it goes, which is exactly the sort of
	// thing the producer rewards. Persuasion is merely competent, so it pays nothing.
	if (bIntimidate && Favor)
	{
		Favor->AwardFavor(Check.bSuccess ? 2 : 1, EDCCFavorEvent::DirectorCall,
			NSLOCTEXT("DCC", "FavorIntimidate", "A raised voice in a quiet room."));
	}
}

void ADCCCharacterBase::Server_PerformInteraction_Implementation(
	EDCCInteractionOption Option, ADCCCharacterBase* Target)
{
	// The menu is client-side, so none of its gating is trusted here. Reviving
	// acts on a character that is downed but not dead, so only "the caller must
	// be standing" applies up front - liveness of the target is checked per
	// option below. A corpse never reaches this RPC at all any more - see
	// Server_LootOne/LootAll/StowLootSource for that path.
	if (!Target || !IsAlive() || IsDowned())
	{
		return;
	}

	if (Target->IsHostileTo(this) && !Target->CanParley())
	{
		return;
	}

	// A downed body is a ragdoll, simulated on each machine by itself: the guest's lies where the guest saw it slide, the
	// host's somewhere near. So reach to a downed friend is measured to the nearer of the capsule and the host's body, with
	// four metres to spare for the two ragdolls disagreeing (2026-12-08; it refused every press at 5-6 m before).
	const float ServerReach = Target->IsDowned() ? InteractionRange + 400.0f : InteractionRange;
	const float ServerDist = Target->IsDowned() ? DistanceToBody(Target) : FVector::Dist(GetActorLocation(), Target->GetActorLocation());
	if (ServerDist > ServerReach)
	{
		UE_LOG(LogTemp, Log, TEXT("[DCC Talk] server: %s refused at %.0f > %.0f (%s)."), *GetActorNameOrLabel(), ServerDist, ServerReach, *Target->GetActorNameOrLabel());
		return;
	}

	const FText TargetName = Target->DisplayName.IsEmpty()
		? FText::FromString(Target->GetActorNameOrLabel())
		: Target->DisplayName;

	switch (Option)
	{
	case EDCCInteractionOption::Chatter:
		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
			NSLOCTEXT("DCC", "LogChatter", "{0} says something that will not be in the highlight reel."),
			TargetName));
		Multicast_PlayFistBump(Target);
		break;

	case EDCCInteractionOption::AskAbout:
		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
			NSLOCTEXT("DCC", "LogAskAbout", "{0}: \"Management changed. The floor did not. Watch the water.\""),
			TargetName));
		break;

	case EDCCInteractionOption::Persuade:
		ResolveSocialCheck(Target, /*bIntimidate=*/false);
		break;

	case EDCCInteractionOption::Intimidate:
		ResolveSocialCheck(Target, /*bIntimidate=*/true);
		break;

	case EDCCInteractionOption::Recruit:
	{
		// Re-checked server-side: the client greys this out, but a client that lies about it still gets refused here.
		ADCCEnemyCharacter* Npc = Cast<ADCCEnemyCharacter>(Target);
		if (!Npc || Npc->IsPlayerControlled() || Npc->PartyLeader || !(Npc->IsBefriended() || Npc->bIsAlly)
			|| ADCCEnemyCharacter::CountRecruits(this) >= ADCCEnemyCharacter::MaxRecruits)
		{
			return;
		}
		Npc->JoinParty(this);

		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
			NSLOCTEXT("DCC", "LogRecruit", "{0} falls in behind you. The audience notes the roster change."),
			FText::FromString(FirstLineOf(TargetName.ToString()))));
		if (Wallet)
		{
			Wallet->Tell(FString::Printf(TEXT("%s joined your party. They follow you and fight beside you. Orders: talk to them, or Tab > Crawlers."),
				*FirstLineOf(TargetName.ToString())));
		}

		if (Favor)
		{
			Favor->AwardFavor(3, EDCCFavorEvent::DirectorCall,
				NSLOCTEXT("DCC", "FavorRecruit", "A party is more watchable than a loner."));
		}
		break;
	}

	case EDCCInteractionOption::FollowMe:
	case EDCCInteractionOption::HoldPosition:
	case EDCCInteractionOption::Dismiss:
		PartyOrder(Cast<ADCCEnemyCharacter>(Target), Option == EDCCInteractionOption::FollowMe ? 0 : Option == EDCCInteractionOption::HoldPosition ? 1 : 2);
		break;

	case EDCCInteractionOption::Revive:
		BeginReviveChannel(Target);
		break;

	case EDCCInteractionOption::AskPast:
		// Asking outright gives the whole page.
		if (Skills)
		{
			if (const ADCCEnemyCharacter* Rival = Cast<ADCCEnemyCharacter>(Target))
			{
				if (Rival->RivalLookCode > 0)
				{
					const FString Full = TargetName.ToString();
					int32 Cut = INDEX_NONE;
					Full.FindChar(TEXT('\n'), Cut);
					Skills->MeetCrawler(Rival->RivalLookCode, Cut > 0 ? Full.Left(Cut) : Full, TEXT("Up close"));
					Skills->LearnAbout(Rival->RivalLookCode, DCCDossier::MetTalked | DCCDossier::MetHistory);
				}
			}
		}
		break;

	case EDCCInteractionOption::Inventory:
		if (Skills)
		{
			if (const ADCCEnemyCharacter* Rival = Cast<ADCCEnemyCharacter>(Target))
			{
				Skills->LearnAbout(Rival->RivalLookCode, DCCDossier::MetTalked | DCCDossier::MetGear);
			}
		}
		break;

	case EDCCInteractionOption::Leave:
	default:
		// Inventory is a read-only view drawn by the HUD; nothing to do server-side.
		break;
	}
}

void ADCCCharacterBase::PartyOrder(ADCCEnemyCharacter* Member, int32 Order)
{
	if (!HasAuthority() || !Member || !Member->IsInPartyOf(this) || !Member->IsAlive())
	{
		return;
	}
	const FString Name = FirstLineOf(Member->DisplayName.IsEmpty() ? Member->GetActorNameOrLabel() : Member->DisplayName.ToString());
	FString Told;
	if (Order == 0)
	{
		Member->SetPartyLeader(this);
		Member->SetHoldingPosition(false);
		Told = FString::Printf(TEXT("%s follows you."), *Name);
	}
	else if (Order == 1)
	{
		Member->SetHoldingPosition(true);
		Told = FString::Printf(TEXT("%s waits here. They still fight whatever comes at them."), *Name);
	}
	else if (Order == 2 && !Member->IsA<ADCCSummonedAlly>())
	{
		Member->LeaveParty();
		Told = FString::Printf(TEXT("%s leaves your party. Talk to them to ask them back."), *Name);
	}
	if (!Told.IsEmpty() && Wallet)
	{
		Wallet->Tell(Told);
	}
}

void ADCCCharacterBase::Server_PartyOrder_Implementation(ADCCEnemyCharacter* Member, uint8 Order)
{
	PartyOrder(Member, Order);
}

float ADCCCharacterBase::TradeCloseness(const ADCCCharacterBase* Other) const
{
	if (!Other)
	{
		return 0.0f;
	}
	// At arm's length (120) is full closeness; at the edge of talking range (InteractionRange) it is none.
	const float Dist = FVector::Dist(GetActorLocation(), Other->GetActorLocation());
	return 1.0f - FMath::Clamp((Dist - 120.0f) / FMath::Max(1.0f, InteractionRange - 120.0f), 0.0f, 1.0f);
}

int32 ADCCCharacterBase::WarmthOf(const ADCCCharacterBase* Other) const
{
	const ADCCEnemyCharacter* Rival = Cast<ADCCEnemyCharacter>(Other);
	return (Rival && Rival->RivalLookCode > 0 && Skills) ? Skills->GetWarmth(Rival->RivalLookCode) : 0;
}

int32 ADCCCharacterBase::TradeBuyPrice(int32 Value, float Closeness, int32 Warmth)
{
	// 1.1x at arm's length, 1.5x across the room: a seller marks up for strangers they can hardly see. What they think of
	// you moves it by up to a quarter either way (Friendly sells cheaper, Wary dearer).
	const float Opinion = 1.0f - FMath::Clamp(Warmth, -100, 100) / 400.0f;
	return FMath::Max(5, FMath::CeilToInt(float(FMath::Max(Value, 10)) * (1.5f - 0.4f * Closeness) * Opinion));
}

int32 ADCCCharacterBase::TradeSellPrice(int32 Value, float Closeness, int32 Warmth)
{
	// 0.65x at arm's length, 0.35x across the room; friends pay a little more.
	const float Opinion = 1.0f + FMath::Clamp(Warmth, -100, 100) / 400.0f;
	return FMath::Max(1, FMath::FloorToInt(float(FMath::Max(Value, 10)) * (0.35f + 0.30f * Closeness) * Opinion));
}

void ADCCCharacterBase::Server_Trade_Implementation(ADCCCharacterBase* Target, FName ItemId, bool bBuy)
{
	if (!Target || Target == this || !IsAlive() || IsDowned() || !Target->IsAlive() || ItemId.IsNone() || !Equipment || !Inventory || !Stats)
	{
		return;
	}
	// Players trade through the two-sided window (UDCCPlayerTradeComponent), where both must accept. This shop screen
	// would otherwise let one player buy another's gear off their back without asking (closed 2026-12-05).
	if (Target->IsPlayerControlled())
	{
		return;
	}
	if (Target->IsHostileTo(this) && !Target->CanParley())
	{
		return;
	}
	if (!DCCIntegrity::Allow(this, TEXT("trade"), 2.0f, 4.0f))
	{
		return;
	}
	if (FVector::Dist(GetActorLocation(), Target->GetActorLocation()) > InteractionRange * 1.15f)
	{
		return;
	}
	FDCCEquipmentDef Def;
	if (!Equipment->FindItem(ItemId, Def))
	{
		return;
	}
	const float Close = TradeCloseness(Target);
	// Far enough away, you cannot even see what is in their pack, let alone buy it (the panel hides it too).
	const FText ItemName = Def.DisplayName;
	if (bBuy)
	{
		if (!Target->Equipment || !Target->Inventory)
		{
			return;
		}
		// Where it is: in their pack, or on them. A held item comes off first (it lands in their pack).
		int32 PackAt = Target->Inventory->Items.IndexOfByPredicate([ItemId](const FDCCInventoryItem& Item) { return Item.EquipmentItemId == ItemId; });
		if (PackAt != INDEX_NONE && Close < 0.55f)
		{
			return; // their pack is out of sight from here
		}
		if (PackAt == INDEX_NONE)
		{
			for (int32 Slot = 0; Slot < static_cast<int32>(EDCCEquipmentSlot::MAX); ++Slot)
			{
				if (Target->Equipment->GetEquippedId(static_cast<EDCCEquipmentSlot>(Slot)) == ItemId)
				{
					if (Close < 0.25f && Slot != static_cast<int32>(EDCCEquipmentSlot::MainHand))
					{
						return; // too far to make out
					}
					Target->Equipment->Unequip(static_cast<EDCCEquipmentSlot>(Slot));
					break;
				}
			}
			PackAt = Target->Inventory->Items.IndexOfByPredicate([ItemId](const FDCCInventoryItem& Item) { return Item.EquipmentItemId == ItemId; });
		}
		if (PackAt == INDEX_NONE)
		{
			return;
		}
		const int32 Price = TradeBuyPrice(Def.GoldValue, Close, WarmthOf(Target));
		if (!Stats->SpendGold(Price))
		{
			Wallet ? Wallet->Tell(FString::Printf(TEXT("%d gold for %s. You have %d."), Price, *ItemName.ToString(), Stats->Gold)) : void();
			// Put it back on them: the sale fell through.
			Target->Equipment->Equip(ItemId);
			return;
		}
		Target->Inventory->Items.RemoveAt(PackAt);
		Target->Stats->AddGold(Price);
		Inventory->AddGearRecord(ItemId);
		if (Wallet)
		{
			Wallet->Tell(FString::Printf(TEXT("Bought %s for %d gold."), *ItemName.ToString(), Price));
		}
		DCCRivalDeeds::Report(this, Cast<ADCCEnemyCharacter>(Target), EDCCDeed::Traded, Price);
	}
	else
	{
		const int32 At = Inventory->Items.IndexOfByPredicate([ItemId](const FDCCInventoryItem& Item) { return Item.EquipmentItemId == ItemId; });
		if (At == INDEX_NONE || !Target->Stats || !Target->Inventory)
		{
			return;
		}
		const int32 Pay = TradeSellPrice(Def.GoldValue, Close, WarmthOf(Target));
		if (!Target->Stats->SpendGold(Pay))
		{
			if (Wallet)
			{
				Wallet->Tell(FString::Printf(TEXT("They can't afford %s (%d gold). You could GIVE it instead."), *ItemName.ToString(), Pay));
			}
			return;
		}
		Inventory->Items.RemoveAt(At);
		Stats->AddGold(Pay);
		Target->Inventory->AddGearRecord(ItemId);
		if (Wallet)
		{
			Wallet->Tell(FString::Printf(TEXT("Sold %s for %d gold."), *ItemName.ToString(), Pay));
		}
		DCCRivalDeeds::Report(this, Cast<ADCCEnemyCharacter>(Target), EDCCDeed::Traded, Pay);
	}
}

void ADCCCharacterBase::Server_Gift_Implementation(ADCCCharacterBase* Target, FName ItemId)
{
	// A gift needs no gold on either side: it is how you arm a broke rival you like, or buy goodwill (2026-12-07).
	// Players give through the two-sided trade window (an item on your side and nothing on theirs), as before.
	if (!Target || Target == this || Target->IsPlayerControlled() || !IsAlive() || IsDowned() || !Target->IsAlive() || ItemId.IsNone()
		|| !Inventory || !Target->Inventory || !Equipment || !DCCIntegrity::Allow(this, TEXT("trade"), 2.0f, 4.0f)
		|| FVector::Dist(GetActorLocation(), Target->GetActorLocation()) > InteractionRange * 1.15f
		|| (Target->IsHostileTo(this) && !Target->CanParley()))
	{
		return;
	}
	const int32 At = Inventory->Items.IndexOfByPredicate([ItemId](const FDCCInventoryItem& Item) { return Item.EquipmentItemId == ItemId; });
	FDCCEquipmentDef Def;
	if (At == INDEX_NONE || !Equipment->FindItem(ItemId, Def))
	{
		return;
	}
	Inventory->Items.RemoveAt(At);
	Target->Inventory->AddGearRecord(ItemId);
	if (Wallet)
	{
		Wallet->Tell(FString::Printf(TEXT("Gave %s %s. They won't forget it."), *Target->DisplayName.ToString(), *Def.DisplayName.ToString()));
	}
	DCCRivalDeeds::Report(this, Cast<ADCCEnemyCharacter>(Target), EDCCDeed::Gifted, Def.GoldValue);
}

void ADCCCharacterBase::Server_PickPocket_Implementation(ADCCDialogueNPC* Npc, FName ItemId)
{
	if (!Npc || Npc->IsDead() || !IsAlive() || IsDowned() || !Stats
		|| !DCCIntegrity::Allow(this, TEXT("pickpocket"), 1.5f, 4.0f)
		|| FVector::Dist(GetActorLocation(), Npc->GetActorLocation()) > InteractionRange * 1.15f)
	{
		return;
	}
	// A Dexterity check against 12. Someone already watching you is harder to rob.
	const int32 Natural = FMath::RandRange(1, 20);
	const int32 Total = Natural + Stats->GetAbilityModifier(EDCCAbility::Dexterity);
	const int32 Difficulty = Npc->IsWaryOf(this) ? 17 : 12;
	const bool bOk = Total >= Difficulty;
	const FName Taken = Npc->PickPocket(this, bOk, ItemId);
	if (Wallet)
	{
		FDCCEquipmentDef Def;
		const FString What = (Equipment && !Taken.IsNone() && Equipment->FindItem(Taken, Def)) ? Def.DisplayName.ToString() : FString(TEXT("something"));
		Wallet->Tell(!bOk
			? FString::Printf(TEXT("Caught. Rolled %d, needed %d. %s noticed, and so did everyone watching."), Total, Difficulty, *Npc->GetSpeakerName())
			: Taken.IsNone() ? FString::Printf(TEXT("Clean hands, nothing in them (it's gone, or your bag is full). %s didn't notice."), *Npc->GetSpeakerName())
			: Taken == FName(TEXT("Gold")) ? FString::Printf(TEXT("Rolled %d. You lift %s's purse."), Total, *Npc->GetSpeakerName())
			: FString::Printf(TEXT("Rolled %d. You lift the %s from %s's pocket."), Total, *What, *Npc->GetSpeakerName()));
	}
}

void ADCCCharacterBase::Server_Steal_Implementation(ADCCCharacterBase* Target, FName ItemId)
{
	ADCCEnemyCharacter* Rival = Cast<ADCCEnemyCharacter>(Target);
	if (!Rival || Rival->RivalLookCode <= 0 || !IsAlive() || IsDowned() || !Rival->IsAlive() || ItemId.IsNone() || !Equipment || !Inventory
		|| !Rival->Equipment || !Rival->Inventory)
	{
		return;
	}
	if (!DCCIntegrity::Allow(this, TEXT("steal"), 1.0f, 3.0f)
		|| FVector::Dist(GetActorLocation(), Rival->GetActorLocation()) > InteractionRange * 1.15f)
	{
		return;
	}
	FDCCEquipmentDef Def;
	if (!Equipment->FindItem(ItemId, Def))
	{
		return;
	}
	const float Close = TradeCloseness(Rival);
	// Same sight rule as buying: a pack you cannot see into cannot be lifted from.
	int32 PackAt = Rival->Inventory->Items.IndexOfByPredicate([ItemId](const FDCCInventoryItem& Item) { return Item.EquipmentItemId == ItemId; });
	if (PackAt != INDEX_NONE && Close < 0.55f)
	{
		return;
	}
	int32 Slot = INDEX_NONE;
	if (PackAt == INDEX_NONE)
	{
		for (int32 S = 0; S < static_cast<int32>(EDCCEquipmentSlot::MAX); ++S)
		{
			if (Rival->Equipment->GetEquippedId(static_cast<EDCCEquipmentSlot>(S)) == ItemId)
			{
				Slot = S;
				break;
			}
		}
		if (Slot == INDEX_NONE || (Close < 0.25f && Slot > 1))
		{
			return;
		}
	}
	const int32 Value = FMath::Max(Def.GoldValue, 10);
	// Half the time it works. A held weapon is harder to lift than something in a pack.
	const float Chance = Slot == INDEX_NONE ? 0.55f : 0.4f;
	if (FMath::FRand() > Chance)
	{
		if (Wallet)
		{
			Wallet->Tell(FString::Printf(TEXT("Your hand slips. %s noticed."), *Rival->DisplayName.ToString().Left(Rival->DisplayName.ToString().Find(TEXT("\n")) > 0 ? Rival->DisplayName.ToString().Find(TEXT("\n")) : 40)));
		}
		DCCRivalDeeds::Report(this, Rival, EDCCDeed::StoleCaught, Value);
		return;
	}
	if (Slot != INDEX_NONE)
	{
		Rival->Equipment->Unequip(static_cast<EDCCEquipmentSlot>(Slot));
		PackAt = Rival->Inventory->Items.IndexOfByPredicate([ItemId](const FDCCInventoryItem& Item) { return Item.EquipmentItemId == ItemId; });
	}
	if (PackAt == INDEX_NONE)
	{
		return;
	}
	Rival->Inventory->Items.RemoveAt(PackAt);
	Inventory->AddGearRecord(ItemId);
	if (Wallet)
	{
		Wallet->Tell(FString::Printf(TEXT("You lift %s."), *Def.DisplayName.ToString()));
	}
	DCCRivalDeeds::Report(this, Rival, EDCCDeed::Stole, Value);
}

void ADCCCharacterBase::SetHoldingPosition(bool bHold)
{
	// Overridden by ADCCEnemyCharacter, which is the only thing with AI to stop.
}

void ADCCCharacterBase::DCCGrantSkill(const FString& SkillId, int32 Rank)
{
	const FName Id(*SkillId);

	if (HasAuthority())
	{
		Server_GrantSkill_Implementation(Id, Rank);
	}
	else
	{
		Server_GrantSkill(Id, Rank);
	}
}

void ADCCCharacterBase::Server_GrantSkill_Implementation(FName SkillId, int32 Rank)
{
	// The DM's buttons answer to the host's own crawler only (DCCIntegrity, 2026-11-22). A guest pressing one is a strike.
	if (!IsHostsOwnCrawler())
	{
		DCCIntegrity::Flag(this, TEXT("pressing the DM's buttons"));
		return;
	}
	if (!Skills)
	{
		return;
	}

	// Refused rather than silently granted: a skill that is not in the table
	// would sit in KnownSkills forever, show as a blank hotbar slot, and fail
	// every activation with UnknownSkill.
	FDCCSkillDef Definition;
	if (!Skills->FindSkill(SkillId, Definition))
	{
		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
			NSLOCTEXT("DCC", "CheatNoSkill", "No skill called '{0}' in the table."),
			FText::FromName(SkillId)));
		return;
	}

	const int32 ClampedRank = FMath::Clamp(Rank, 1, 15);

	// Re-ranking an already-known skill rather than adding a duplicate, which
	// would give the character two hotbar entries that share a cooldown.
	for (FDCCKnownSkill& Known : Skills->KnownSkills)
	{
		if (Known.SkillId == SkillId)
		{
			Known.Rank = ClampedRank;

			ADCCGameState::Log(this, EDCCLogCategory::Advancement, FText::Format(
				NSLOCTEXT("DCC", "CheatReRank", "{0} is now Rank {1}."),
				Definition.DisplayName.IsEmpty() ? FText::FromName(SkillId) : Definition.DisplayName,
				FText::AsNumber(ClampedRank)));
			return;
		}
	}

	FDCCKnownSkill Learned;
	Learned.SkillId = SkillId;
	Learned.Rank = ClampedRank;
	Skills->KnownSkills.Add(Learned);

	ADCCGameState::Log(this, EDCCLogCategory::Advancement, FText::Format(
		NSLOCTEXT("DCC", "CheatLearned", "{0} learns {1} at Rank {2}."),
		FText::FromString(GetActorNameOrLabel()),
		Definition.DisplayName.IsEmpty() ? FText::FromName(SkillId) : Definition.DisplayName,
		FText::AsNumber(ClampedRank)));
}

void ADCCCharacterBase::DCCEquip(const FString& ItemId)
{
	const FName Id(*ItemId);

	if (HasAuthority())
	{
		Server_EquipItem_Implementation(Id);
	}
	else
	{
		Server_EquipItem(Id);
	}
}

void ADCCCharacterBase::Server_EquipItem_Implementation(FName ItemId)
{
	// The DM's buttons answer to the host's own crawler only (DCCIntegrity, 2026-11-22). A guest pressing one is a strike.
	if (!IsHostsOwnCrawler())
	{
		DCCIntegrity::Flag(this, TEXT("pressing the DM's buttons"));
		return;
	}
	if (!Equipment)
	{
		return;
	}

	// Equip already picks the right slot from the row and rebuilds the visuals
	// and the Enhanced stat layer, so there is nothing to do here but report.
	const bool bEquipped = Equipment->Equip(ItemId);

	ADCCGameState::Log(this, EDCCLogCategory::Announcement, bEquipped
		? FText::Format(NSLOCTEXT("DCC", "CheatEquipped", "Equipped '{0}'."), FText::FromName(ItemId))
		: FText::Format(NSLOCTEXT("DCC", "CheatEquipFail", "No item called '{0}' in the table."),
			FText::FromName(ItemId)));
}

void ADCCCharacterBase::DCCRefill()
{
	if (HasAuthority())
	{
		Server_Refill_Implementation();
	}
	else
	{
		Server_Refill();
	}
}

void ADCCCharacterBase::Server_Refill_Implementation()
{
	// The DM's buttons answer to the host's own crawler only (DCCIntegrity, 2026-11-22). A guest pressing one is a strike.
	if (!IsHostsOwnCrawler())
	{
		DCCIntegrity::Flag(this, TEXT("pressing the DM's buttons"));
		return;
	}
	if (!Stats)
	{
		return;
	}

	// bRefillToFull re-derives the pools and tops all three up in one call, so
	// this also picks up any stat change made since the character spawned.
	Stats->RefreshDerivedStats(/*bRefillToFull=*/true);

	ADCCGameState::Log(this, EDCCLogCategory::Announcement,
		NSLOCTEXT("DCC", "CheatRefill", "Complimentary top-up applied. This is not a sponsorship."));
}

bool ADCCCharacterBase::IsHostsOwnCrawler() const
{
	return DCCDm::IsDmCrawler(this);
}

void ADCCCharacterBase::ToggleAdminPanel()
{
	// The DM panel is Zoe's (2026-12-09; the host's before that). Anyone else gets told so, and the buttons would refuse.
	if (!DCCDm::IsDmCrawler(this))
	{
		ShowLocalNotice(DCCDm::IsDmKey(DCCSave::SaveKeyFor(this))
			? NSLOCTEXT("DCC", "AdminZoeHosts", "The DM panel opens in games Zoe hosts.")
			: NSLOCTEXT("DCC", "AdminZoeOnly", "The DM panel is Zoe's."));
		return;
	}
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (ADCCHUD* DCCHUD = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		DCCHUD->ToggleAdminPanel();
	}
}

void ADCCCharacterBase::ToggleSessionMenu()
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (ADCCHUD* DCCHUD = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		DCCHUD->ToggleSessionMenu();
	}
}

void ADCCCharacterBase::Server_AdminSpawn_Implementation(TSubclassOf<AActor> ActorClass, bool bAsAlly)
{
	// The DM's buttons answer to the host's own crawler only (DCCIntegrity, 2026-11-22). A guest pressing one is a strike.
	if (!IsHostsOwnCrawler())
	{
		DCCIntegrity::Flag(this, TEXT("pressing the DM's buttons"));
		return;
	}
	UWorld* World = GetWorld();
	if (!World || !ActorClass)
	{
		return;
	}

	// Three metres ahead and slightly up, so a spawned character lands in front
	// of the DM rather than inside them.
	const FVector SpawnLocation = GetActorLocation() + GetActorForwardVector() * 300.0f + FVector(0, 0, 60.0f);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AActor* Spawned = World->SpawnActor<AActor>(
		ActorClass, SpawnLocation, GetActorRotation(), Params);

	if (ADCCEnemyCharacter* Enemy = Cast<ADCCEnemyCharacter>(Spawned))
	{
		// Set before BeginPlay would have mattered, so this also nudges the
		// toughness cushion into place for a freshly spawned friend.
		Enemy->bIsAlly = bAsAlly;
		if (bAsAlly && Enemy->Stats)
		{
			Enemy->Stats->SetIsAllyCharacter(true);
		}
	}

	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
		NSLOCTEXT("DCC", "AdminSpawned", "Management has added {0} to the floor."),
		FText::FromString(GetNameSafe(Spawned))));
}

void ADCCCharacterBase::Server_AdminClearHostiles_Implementation()
{
	// The DM's buttons answer to the host's own crawler only (DCCIntegrity, 2026-11-22). A guest pressing one is a strike.
	if (!IsHostsOwnCrawler())
	{
		DCCIntegrity::Flag(this, TEXT("pressing the DM's buttons"));
		return;
	}
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	int32 Cleared = 0;

	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		ADCCCharacterBase* Character = *It;

		// Hostile to the caller specifically, so this never kills the party's own
		// allies - which is the mistake a blunt "kill everything" would make.
		if (Character && Character->IsAlive() && IsHostileTo(Character) && Character->Stats)
		{
			Character->Stats->ApplyDamage(Character->Stats->MaxHitPoints * 10);
			++Cleared;
		}
	}

	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
		NSLOCTEXT("DCC", "AdminCleared",
			"{0} contestants have been released from their contracts."),
		FText::AsNumber(Cleared)));
}

void ADCCCharacterBase::Server_AdminGauntlet_Implementation(bool bReset)
{
	// The DM's buttons answer to the host's own crawler only (DCCIntegrity, 2026-11-22). A guest pressing one is a strike.
	if (!IsHostsOwnCrawler())
	{
		DCCIntegrity::Flag(this, TEXT("pressing the DM's buttons"));
		return;
	}
	ADCCGauntletEncounter* Gauntlet = ADCCGauntletEncounter::FindNearest(this, GetActorLocation());
	if (!Gauntlet)
	{
		ShowLocalNotice(NSLOCTEXT("DCC", "AdmNoGauntlet", "No gauntlet placed in this level."));
		return;
	}

	if (bReset)
	{
		Gauntlet->ResetGauntlet();
	}
	else
	{
		Gauntlet->StartGauntlet();
	}
}

void ADCCCharacterBase::Server_AdminSetInvulnerable_Implementation(bool bInvulnerable)
{
	// The DM's buttons answer to the host's own crawler only (DCCIntegrity, 2026-11-22). A guest pressing one is a strike.
	if (!IsHostsOwnCrawler())
	{
		DCCIntegrity::Flag(this, TEXT("pressing the DM's buttons"));
		return;
	}
	if (Stats)
	{
		Stats->SetInvulnerable(bInvulnerable);

		ADCCGameState::Log(this, EDCCLogCategory::Announcement, bInvulnerable
			? NSLOCTEXT("DCC", "AdminInvulnOn", "Producer protection enabled. This is not a sponsorship.")
			: NSLOCTEXT("DCC", "AdminInvulnOff", "Producer protection withdrawn. Good luck."));
	}
}

void ADCCCharacterBase::Server_AdminSetNoPvp_Implementation(bool bOff)
{
	if (!IsHostsOwnCrawler())
	{
		DCCIntegrity::Flag(this, TEXT("pressing the DM's buttons"));
		return;
	}
	ADCCGameState::GNoPvpSticky = bOff;
	if (ADCCGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADCCGameState>() : nullptr)
	{
		GS->bNoPvp = bOff;
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Admin] PvP %s"), bOff ? TEXT("off") : TEXT("on"));
}

void ADCCCharacterBase::Server_AdminAddGold_Implementation(int32 Amount)
{
	// The DM's buttons answer to the host's own crawler only (DCCIntegrity, 2026-11-22). A guest pressing one is a strike.
	if (!IsHostsOwnCrawler())
	{
		DCCIntegrity::Flag(this, TEXT("pressing the DM's buttons"));
		return;
	}
	if (Stats)
	{
		Stats->AddGold(Amount);
	}
}

void ADCCCharacterBase::Server_AdminLevelUp_Implementation()
{
	// The DM's buttons answer to the host's own crawler only (DCCIntegrity, 2026-11-22). A guest pressing one is a strike.
	if (!IsHostsOwnCrawler())
	{
		DCCIntegrity::Flag(this, TEXT("pressing the DM's buttons"));
		return;
	}
	if (!Stats || Stats->Level >= Stats->MaxLevel)
	{
		return; // never past the cap: the cheat check reads a level above it as impossible
	}

	++Stats->Level;

	// Refilled, because Health and Mana both derive from Level and arriving at a
	// new level already hurt would read as a bug.
	Stats->RefreshDerivedStats(/*bRefillToFull=*/true);

	ADCCGameState::Log(this, EDCCLogCategory::Experience, FText::Format(
		NSLOCTEXT("DCC", "AdminLevel", "{0} is now Level {1}. The audience assumes favouritism."),
		FText::FromString(GetActorNameOrLabel()), FText::AsNumber(Stats->Level)));
}

void ADCCCharacterBase::ToggleCharacterMenu()
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr;
	// The sheet is already up: Tab closes it, and does not also stand up.
	if (Hud && Hud->IsMenuVisible())
	{
		Hud->ToggleMenu();
		return;
	}
	if (Hud && Hud->DismissOverlay())
	{
		return;
	}
	if (bInSelfieMode)
	{
		ToggleSelfieMode();
		return;
	}
	if (HasSideMenu())
	{
		CloseSideMenus();
		return;
	}
	// A casino hand's panel is the menu in front of you. Tab stands up, same as Esc.
	if (const ADCCCasinoCascade* Casino = ADCCCasinoCascade::Get(GetWorld()))
	{
		if (Casino->IsSeated(this))
		{
			LeaveCasinoSeat();
			return;
		}
	}
	if (Hud)
	{
		Hud->ToggleMenu();
	}
}

void ADCCCharacterBase::ShowLocalNotice(const FText& Message) const
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (ADCCHUD* DCCHUD = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		DCCHUD->ShowNotice(Message);
	}
}

FText ADCCCharacterBase::DescribeSkillFailure(EDCCSkillFailure Failure, const FText& SkillName)
{
	switch (Failure)
	{
	case EDCCSkillFailure::OnCooldown:
		return FText::Format(NSLOCTEXT("DCC", "FailCooldown", "{0} is still on cooldown."), SkillName);

	case EDCCSkillFailure::NotEnoughMana:
		return FText::Format(NSLOCTEXT("DCC", "FailMana", "Not enough mana for {0}."), SkillName);

	case EDCCSkillFailure::NoTarget:
		return FText::Format(NSLOCTEXT("DCC", "FailTarget", "No valid target within range for {0}."), SkillName);

	case EDCCSkillFailure::OutOfRange:
		return FText::Format(NSLOCTEXT("DCC", "FailRange", "{0} can't reach that: it's out of range. Get inside the ring."), SkillName);

	case EDCCSkillFailure::RequiresTraining:
		return FText::Format(
			NSLOCTEXT("DCC", "FailUntrained", "{0} cannot be attempted untrained."), SkillName);

	case EDCCSkillFailure::UnknownSkill:
		return FText::Format(NSLOCTEXT("DCC", "FailUnknown", "You do not know {0}."), SkillName);

	case EDCCSkillFailure::Dead:
		return NSLOCTEXT("DCC", "FailDead", "You are in no condition to do that.");

	default:
		return FText::Format(NSLOCTEXT("DCC", "FailGeneric", "{0} did not go off."), SkillName);
	}
}

void ADCCCharacterBase::CycleLogFilter()
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (ADCCHUD* DCCHUD = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		DCCHUD->CycleFeedFilter();
	}
}

void ADCCCharacterBase::CycleFeedVisibility()
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (ADCCHUD* DCCHUD = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		DCCHUD->CycleFeedVisibility();
	}
}

void ADCCCharacterBase::CycleMenuTab(int32 Delta)
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	ADCCHUD* DCCHUD = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr;

	// Only while the menu is open - otherwise the bracket keys would silently
	// change a page nobody is looking at.
	if (DCCHUD && DCCHUD->IsMenuVisible())
	{
		DCCHUD->CycleMenuTab(Delta);
	}
}

bool ADCCCharacterBase::IsAlive() const
{
	return Stats && Stats->IsAlive();
}

bool ADCCCharacterBase::IsAttackReady() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	// A slow item (an explosive) can ask for a longer breather than the wielder's own.
	float Cooldown = AttackCooldownSeconds;
	FDCCEquipmentDef Weapon;
	if (GetMainHandDef(Weapon))
	{
		Cooldown = FMath::Max(Cooldown, Weapon.AttackCooldownOverride);
	}
	return (World->GetTimeSeconds() - LastAttackTime) >= Cooldown;
}

float ADCCCharacterBase::GetEffectiveAttackRange() const
{
	// Equipment wins when it says anything, so a bow genuinely changes how the
	// character fights rather than just how the swing looks.
	if (Equipment)
	{
		const float Override = Equipment->GetAttackRangeOverride();
		if (Override > 0.0f)
		{
			return Override;
		}
	}

	return AttackRange;
}

int32 ADCCCharacterBase::GetEffectiveWeaponDamageDie() const
{
	// Equipment wins when it says anything, same rule as GetEffectiveAttackRange -
	// see that function's own comment.
	if (Equipment)
	{
		const int32 Override = Equipment->GetWeaponDamageDie();
		if (Override > 0)
		{
			return Override;
		}
	}

	return WeaponDamageDie;
}

bool ADCCCharacterBase::IsInAttackRange(const ADCCCharacterBase* Target) const
{
	if (!Target)
	{
		return false;
	}

	// Measured between capsule surfaces rather than origins so that fat enemies
	// do not need a hand-tuned range to be able to reach anything.
	const float SelfRadius = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleRadius() : 0.0f;
	return Target->DistanceToBody(GetActorLocation()) <= (GetEffectiveAttackRange() + SelfRadius);
}

float ADCCCharacterBase::DistanceToBody(const FVector& From) const
{
	const float Radius = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleRadius() : 0.0f;
	return FVector::Dist(From, GetActorLocation()) - Radius;
}

FDCCAttackResult ADCCCharacterBase::PerformAttack(ADCCCharacterBase* Target, bool bIgnoreCooldown)
{
	FDCCAttackResult Result;

	if (!HasAuthority())
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCCharacterBase::PerformAttack called on a client; ignoring. Attacks are server-authoritative."));
		return Result;
	}

	// A held-button power attack (Server_PowerAttack) applies to this swing only, whatever happens to it.
	const float PowerScale = PendingPowerScale;
	PendingPowerScale = 1.0f;
	const bool bPower = PowerScale > 1.0f;

	if (!Target || Target == this || !IsAlive() || !Target->IsAlive())
	{
		return Result;
	}

	if ((!bIgnoreCooldown && !IsAttackReady()) || !IsInAttackRange(Target))
	{
		return Result;
	}

	// A real swing is happening, hit or miss - broadcast before resolving it
	// so a passive guard (ADCCEnemyCharacter::bPassiveUntilProvoked) can
	// notice violence the same frame it starts, not one frame late.
	OnAnyAttackAttempted.Broadcast(this, Target);

	UDCCStatsComponent* TargetStats = Target->Stats;
	if (!Stats || !TargetStats)
	{
		return Result;
	}

	UDCCRuleset* Ruleset = Stats->GetRuleset();
	if (!Ruleset)
	{
		return Result;
	}

	if (const UWorld* World = GetWorld())
	{
		LastAttackTime = World->GetTimeSeconds();
	}

	// Explosives take their own path: handle, throw, scatter, blast.
	FDCCEquipmentDef Weapon;
	const bool bHasWeapon = GetMainHandDef(Weapon);
	if (bHasWeapon && Weapon.SplashRadius > 0.0f)
	{
		const FDCCAttackResult Thrown = ThrowExplosive(Target, Weapon);
		SpendExplosive(Weapon);
		return Thrown;
	}

	// The weapon names its Attack Skill (2026-11-13). Rank adds to the roll;
	// untrained is Disadvantage (roll twice, keep the worse) and counts
	// towards learning it.
	const FName WeaponSkill = bHasWeapon ? Weapon.WeaponSkillId : NAME_None;
	const int32 WeaponRank = (!WeaponSkill.IsNone() && Skills) ? Skills->GetSkillRank(WeaponSkill) : 0;

	Result = Ruleset->ResolveAttack(
		Stats->GetEnhanced(),
		AttackAbility,
		GetEffectiveWeaponDamageDie(),
		TargetStats->GetEnhanced(),
		TargetStats->Level,
		/*SituationalBonus=*/WeaponRank + GetSkillAttackModifier() + SteadyShotBonus + (bPower ? 2 : 0),
		// A shield (or anything else with EvadeBonus) makes the TARGET harder
		// to hit - this was previously summed by GetEvadeBonus() and never
		// read anywhere, so equipping one did nothing to combat outcomes.
		Target->Equipment ? Target->Equipment->GetEvadeBonus() : 0);

	if (!WeaponSkill.IsNone())
	{
		if (WeaponRank <= 0)
		{
			const FDCCAttackResult Second = Ruleset->ResolveAttack(Stats->GetEnhanced(), AttackAbility,
				GetEffectiveWeaponDamageDie(), TargetStats->GetEnhanced(), TargetStats->Level, 0,
				Target->Equipment ? Target->Equipment->GetEvadeBonus() : 0);
			if (Second.Check.Total < Result.Check.Total)
			{
				Result = Second;
			}
		}
		// Rank 5 Upgrade on every weapon skill in the books: +1 base damage die.
		if (Result.bHit && WeaponRank >= 5 && Weapon.WeaponDamageDie > 0)
		{
			Result.Damage += FMath::RandRange(1, Weapon.WeaponDamageDie);
		}
		NoteSkillUse(WeaponSkill, WeaponRank);
	}

	// How the shot went, back to the shooter's crosshair (2026-11-30), and the aimed shot trains Perception.
	const bool bRangedShot = Equipment && Equipment->GetAttackRangeOverride() > 0.0f && IsPlayerControlled();
	if (bRangedShot)
	{
		SteadyShotBonus = 0;
		Server_AimPractice_Implementation();
		if (!Result.bHit)
		{
			Client_ShotFeedback(false, false);
		}
	}

	// The swing starts now on every machine; the blow lands when the clip's strike does (2026-12-06, Zoe: "damage appears
	// automatically ... and then my swing goes through 1-2 seconds later"). Damage, numbers, the log line and the sparks
	// all wait for that moment.
	if (bPower)
	{
		Multicast_PlayPowerAttack(Target, Result.bHit);
	}
	else
	{
		Multicast_PlayAttack(Target, Result.bHit);
	}
	const float LandIn = SwingImpactDelay(bPower);
	TWeakObjectPtr<ADCCCharacterBase> WeakSelf(this);
	TWeakObjectPtr<ADCCCharacterBase> WeakTarget(Target);
	auto Land = [WeakSelf, WeakTarget, Result, bRangedShot, PowerScale]()
	{
		ADCCCharacterBase* Self = WeakSelf.Get();
		ADCCCharacterBase* Struck = WeakTarget.Get();
		if (Self && Struck)
		{
			Self->LandAttack(Struck, Result, bRangedShot, PowerScale);
		}
	};
	if (LandIn > 0.02f && GetWorld())
	{
		FTimerHandle LandTimer;
		GetWorld()->GetTimerManager().SetTimer(LandTimer, FTimerDelegate::CreateLambda(Land), LandIn, false);
	}
	else
	{
		Land();
	}
	return Result;
}

void ADCCCharacterBase::LandAttack(ADCCCharacterBase* Target, FDCCAttackResult Result, bool bRangedShot, float PowerScale)
{
	// The blow arrives. Someone else may have finished the target off during the swing: then it lands on nothing.
	UDCCStatsComponent* TargetStats = Target ? Target->Stats.Get() : nullptr;
	if (!HasAuthority() || !TargetStats || !TargetStats->IsAlive())
	{
		return;
	}
	bool bBlocked = false;
	if (Result.bHit)
	{
		// A boss mid-Balloon-Payment soaks part of the hit. Applied here rather
		// than inside ApplyDamage so the stats layer stays ruleset-agnostic and
		// knows nothing about bosses - see the note on keeping Stats/ clean.
		int32 FinalDamage = Result.Damage;
		if (const UDCCBossComponent* TargetBoss = Target->FindComponentByClass<UDCCBossComponent>())
		{
			FinalDamage = FMath::Max(1,
				FMath::RoundToInt(FinalDamage * TargetBoss->GetIncomingDamageMultiplier()));
		}

		// Physical (the default) for an unarmed swing; whatever the equipped
		// weapon authors otherwise. Read fresh here rather than cached
		// alongside WeaponDamageDie, since a damage type changes only as
		// often as gear does and isn't worth a second member field to track.
		const EDCCDamageType AttackDamageType = Equipment ? Equipment->GetWeaponDamageType() : EDCCDamageType::Physical;

		const bool bRanged = Equipment && Equipment->GetAttackRangeOverride() > 0.0f;
		const int32 ClassBonus = bRanged ? DCCBasicClasses::RangedPercent(this) : DCCBasicClasses::MeleePercent(this);
		if (ClassBonus > 0)
		{
			FinalDamage = FMath::Max(1, FMath::RoundToInt(FinalDamage * (100 + ClassBonus) / 100.0f));
		}
		// A held-button power attack hits harder (2026-12-06).
		if (PowerScale > 1.0f)
		{
			FinalDamage = FMath::Max(1, FMath::RoundToInt(FinalDamage * PowerScale));
		}

		// A raised shield facing the blow takes most of it (2026-12-06, Zoe: "I think a block would be really nice").
		// A power attack breaks through for half. Each block costs the blocker stamina; out of stamina, the guard drops.
		if (Target->IsBlocking())
		{
			const FVector ToAttacker = (GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D();
			if (FVector::DotProduct(Target->GetActorForwardVector().GetSafeNormal2D(), ToAttacker) > 0.2f)
			{
				bBlocked = true;
				FinalDamage = FMath::RoundToInt(FinalDamage * (PowerScale > 1.0f ? 0.5f : BlockDamageTaken));
				if (Target->Stats && !Target->Stats->ConsumeStamina(BlockStaminaCost * (PowerScale > 1.0f ? 2.0f : 1.0f)))
				{
					Target->SetBlocking(false);
				}
				Target->Multicast_BlockedHit();
			}
		}

		// The target's own last word on the blow. Anything that wants to be
		// unhittable-but-not-invulnerable overrides this - see
		// ADCCCharacterBase::ModifyIncomingDamage.
		FinalDamage = Target->ModifyIncomingDamage(FinalDamage, this);
		if (FinalDamage <= 0)
		{
			// Still a hit - it connected, it just did nothing. Reporting zero
			// damage rather than a miss keeps the result honest for anything
			// reading it (the Feed, achievements, the skill-mark system), and
			// the stagger is what tells the player the swing landed at all.
			if (!bBlocked)
			{
				Target->ReactToHitFrom(GetActorLocation(), AttackDamageType);
			}
			ADCCGameState::Log(this, EDCCLogCategory::Combat, FText::Format(bBlocked
				? NSLOCTEXT("DCC", "LogBlockedAll", "{1} blocks {0} cold.")
				: NSLOCTEXT("DCC", "LogNoDamage", "{0} hits {1} and does nothing at all."),
				FText::FromString(GetName()), FText::FromString(Target->GetName())));
			return;
		}
		Result.Damage = FinalDamage;

		TargetStats->ApplyDamage(FinalDamage, AttackDamageType);
		NoteDamageDealtTo(Target, FinalDamage, Result.Check.bCriticalSuccess);
		if (bRangedShot)
		{
			Client_ShotFeedback(true, !TargetStats->IsAlive());
		}
		Target->PlayCharacterSound(Target->HurtSound);

		// Staggered away from whoever swung, so the direction of the blow is
		// legible as well as the fact of it.
		Target->ReactToHitFrom(GetActorLocation(), AttackDamageType);

		// A burning weapon sets what it hits alight (2026-12-08, the summit's Fire Axe).
		if (Equipment && TargetStats->IsAlive())
		{
			if (const float Ignite = Equipment->GetWeaponIgniteSeconds(); Ignite > 0.0f)
			{
				Target->SetOnFire(Ignite, 3, this);
			}
		}

		// Local to whoever was hit. Cast rather than assumed, because most things
		// taking damage in this game are AI and have no camera at all.
		if (Target->HurtCameraShake)
		{
			if (APlayerController* HurtPC = Cast<APlayerController>(Target->GetController()))
			{
				HurtPC->ClientStartCameraShake(Target->HurtCameraShake);
			}
		}

		UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::DamageDealt, Result.Damage);
		UDCCAchievementComponent::RecordFor(Target, EDCCAchievementStat::DamageTaken, Result.Damage);

		// The hook that lets a Debt Eater bite gold out of whoever it hit. Virtual
		// and empty here rather than a property, so nothing that is not an enemy
		// carries the concept at all.
		OnDamageDealt(Target, Result.Damage);

		// Everything below is credited immediately after the damage lands, which is
		// the only moment this character can be tied to the kill - ApplyDamage does
		// not report who dealt it, so attribution has to happen here.
		if (!TargetStats->IsAlive())
		{
			AwardKillExperience(Target);
			if (IsPlayerControlled())
			{
				ReactTo(DCCReactions::MomentKill);
			}

			if (EmoteChanceOnKill > 0.0f && !EmoteAnimations.IsEmpty() && FMath::FRand() <= EmoteChanceOnKill)
			{
				Multicast_PlayEmote();
			}
		}
	}

	// Narrate what the dice already decided. Per the tone bible the System AI is a
	// commentator, never a referee - so this restates the resolved outcome and
	// never influences it.
	{
		const FText AttackerName = FText::FromString(GetName());
		const FText TargetName = FText::FromString(Target->GetName());

		FText Line;
		if (Result.Check.bCriticalSuccess && !bBlocked)
		{
			Line = FText::Format(
				NSLOCTEXT("DCC", "LogCrit", "{0} crits {1} for {2}. Chat is going to replay that one."),
				AttackerName, TargetName, FText::AsNumber(Result.Damage));
		}
		else if (Result.bHit && bBlocked)
		{
			Line = FText::Format(
				NSLOCTEXT("DCC", "LogBlocked", "{0} hits {1}'s shield for {2}."),
				AttackerName, TargetName, FText::AsNumber(Result.Damage));
		}
		else if (Result.bHit)
		{
			Line = FText::Format(PowerScale > 1.0f
				? NSLOCTEXT("DCC", "LogPowerHit", "{0} winds up and lands it on {1} for {2}.")
				: NSLOCTEXT("DCC", "LogHit", "{0} hits {1} for {2}."),
				AttackerName, TargetName, FText::AsNumber(Result.Damage));
		}
		else
		{
			Line = FText::Format(
				NSLOCTEXT("DCC", "LogMiss", "{0} misses {1}. Rolled {2} against {3}."),
				AttackerName, TargetName,
				FText::AsNumber(Result.Check.Total), FText::AsNumber(Result.Check.DifficultyClass));
		}

		ADCCGameState::LogRoll(this, EDCCLogCategory::Combat, Line, this, Target,
			Result.Check.bCriticalSuccess, Result.Check.bCriticalFailure, AttackAbility);
	}
}

void ADCCCharacterBase::AwardKillExperience(ADCCCharacterBase* Victim)
{
	if (!HasAuthority() || !Victim || !Stats || !Victim->Stats)
	{
		return;
	}

	UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::Kills);
	// What it was, for the achievements that care (2026-12-03).
	if (const ADCCEnemyCharacter* Foe = Cast<ADCCEnemyCharacter>(Victim))
	{
		if (Foe->RivalLookCode > 0)
		{
			UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::RivalsKilled);
		}
	}
	if (Victim->IsA<ADCCEnemyCharacter_CaveCreature>())
	{
		UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::CaveCreaturesKilled);
	}
	if (Victim->IsA<ADCCEnemyCharacter_ClaimJumper>() || Victim->IsA<ADCCEnemyCharacter_BloatedProspector>() || Victim->IsA<ADCCEnemyCharacter_CaveInCrawler>()
		|| Victim->IsA<ADCCEnemyCharacter_MineGhost>() || Victim->IsA<ADCCEnemyCharacter_LanternSkull>() || Victim->IsA<ADCCEnemyCharacter_DeadMiner>())
	{
		UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::UndeadKilled);
	}
	if (Victim->IsA<ADCCEnemyCharacter_RedGolem>())
	{
		UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::GolemsKilled);
	}

	// Reported by class name so a quest can ask for a specific kind of enemy -
	// "put down three Brutes" - while an objective with an empty TargetId still
	// counts anything at all.
	UDCCQuestComponent::NotifyEvent(this, EDCCObjectiveType::Kill,
		Victim->GetClass() ? Victim->GetClass()->GetFName() : NAME_None);

	UDCCRuleset* Ruleset = Stats->GetRuleset();
	if (!Ruleset)
	{
		return;
	}

	// Class perks: XP on top, and a little health back per kill.
	DCCAudience::Moment(this, this, DCCAudience::EMoment::Kill);
	const int32 Gained = FMath::RoundToInt(Ruleset->GetExperienceForKill(Victim->Stats->Level, Stats->Level)
		* (100 + DCCClassPerks::Sum(this, &DCCClassPerks::FPerk::Xp)) / 100.0f);
	if (const int32 KillHeal = DCCClassPerks::Sum(this, &DCCClassPerks::FPerk::KillHeal))
	{
		Stats->Heal(KillHeal);
	}
	if (Gained <= 0)
	{
		return;
	}

	// The Training Grounds' sparring interns: their XP stops at level 5 (2026-12-06, Arcade/DCCTraining.h).
	if (Victim->Tags.Contains(ADCCTrainingGrounds::TrainingTag))
	{
		ADCCTrainingGrounds::GiveTrainingXp(this, Gained);
		return;
	}

	const int32 LevelBefore = Stats->Level;
	Stats->AddExperience(Gained);

	ADCCGameState::Log(this, EDCCLogCategory::Experience, FText::Format(
		NSLOCTEXT("DCC", "LogKillXP", "{0} banks {1} XP. The sponsors noticed."),
		FText::FromString(GetActorNameOrLabel()), FText::AsNumber(Gained)));

	if (Stats->Level > LevelBefore)
	{
		AnnounceLevelUp(LevelBefore);
	}
}

void ADCCCharacterBase::AnnounceLevelUp(int32 PreviousLevel)
{
	if (!Stats)
	{
		return;
	}

	UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::LevelsGained,
		Stats->Level - PreviousLevel);

	ADCCGameState::Log(this, EDCCLogCategory::Experience, FText::Format(
		NSLOCTEXT("DCC", "LogLevelUp", "{0} reaches level {1}. Contract terms improve accordingly."),
		FText::FromString(GetActorNameOrLabel()), FText::AsNumber(Stats->Level)));
	// Class lessons are taught by HandleLevelUp now, so they can go in the level-up window.
}

void ADCCCharacterBase::PawnClientRestart()
{
	Super::PawnClientRestart();

	if (!HUDWidgetClass || HUDWidget || !IsLocallyControlled())
	{
		return;
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}

	HUDWidget = CreateWidget<UUserWidget>(PC, HUDWidgetClass);
	if (HUDWidget)
	{
		HUDWidget->AddToViewport();
	}
}

void ADCCCharacterBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (!PlayerInputComponent)
	{
		return;
	}

	// Bound to a raw key rather than an Enhanced Input action on purpose: it
	// makes the first encounter playable without authoring input assets, and
	// binds alongside the template's Enhanced Input rather than replacing it.
	// Replace with a proper InputAction when the pause/queue loop lands.
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ADCCCharacterBase::OnPrimaryPressed);

	// Space is the template's jump; P keeps the pause off anything the third
	// person template already claims.
	PlayerInputComponent->BindKey(EKeys::P, IE_Pressed, this, &ADCCCharacterBase::PausePressed);

	// E picks up or sets down. Throw and stow are belt slots, so one key never has to guess.
	// An ally under the crosshair opens a conversation; otherwise this is the pickup it has always been.
	PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &ADCCCharacterBase::HandleInteractPressed);

	// Menus take the wheel first. With none open it steps through aimed belt slots.
	PlayerInputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &ADCCCharacterBase::InteractionScrollUp);
	PlayerInputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &ADCCCharacterBase::InteractionScrollDown);
	PlayerInputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ADCCCharacterBase::CloseInteraction);
	// Throw, stow, Fourteener tools, the hook, lightsticks, the lamp and the body cam are belt slots
	// (2026-11-16): the number keys pick them, see BeltKey.
	// B, the reactions menu, is remappable: the HUD reads it (UI/DCCControls).

	// Tab opens the character menu. Tab is the near
	// universal convention for an inventory screen, so it costs no explaining.
	// C (photo pose) and X (selfie camera) are in the B menu; K (feed), L (log filter) and O (loot boxes) are buttons
	// in the Tab menu.
	PlayerInputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ADCCCharacterBase::ToggleCharacterMenu);
	// The middle mouse button picks which food the belt's food slot eats (2026-11-17).
	PlayerInputComponent->BindKey(EKeys::MiddleMouseButton, IE_Pressed, this, &ADCCCharacterBase::CycleFood);
	PlayerInputComponent->BindKey(EKeys::M, IE_Pressed, this, &ADCCCharacterBase::MountPressed);

	// B for the emote picker - free, and reads fine either as "bust a move" or
	// as the game's own stand-in for whatever mnemonic sticks.
	// B, the reactions menu, is remappable: the HUD reads it (UI/DCCControls).

	// F1 for the DM panel. A function key rather than a letter because it is not
	// a game action - it should not compete with anything a player might press
	// mid-fight, and it stays out of the way of the movement hand entirely.
	PlayerInputComponent->BindKey(EKeys::F1, IE_Pressed, this, &ADCCCharacterBase::ToggleAdminPanel);

	// F2 for the party menu: host, invite, join, who's here.
	// Works while the host holds the game for a rejoin (Session/DCCHold): the menu is how the hold is lifted.
	PlayerInputComponent->BindKey(EKeys::F2, IE_Pressed, this, &ADCCCharacterBase::ToggleSessionMenu).bExecuteWhenPaused = true;

	// F3 for the gear bench: nudge grips, sockets and bones while an animation plays.
	PlayerInputComponent->BindKey(EKeys::F3, IE_Pressed, this, &ADCCCharacterBase::ToggleGearBench);


	// Menu pages. Bracket keys rather than Q/E, because E is the interact key and
	// Q is free but reads as a movement key to anyone who has played a shooter.
	PlayerInputComponent->BindKey(EKeys::LeftBracket, IE_Pressed, this, &ADCCCharacterBase::PreviousMenuTab);
	PlayerInputComponent->BindKey(EKeys::RightBracket, IE_Pressed, this, &ADCCCharacterBase::NextMenuTab);

	// Left click is context sensitive, which is why it routes through a handler
	// rather than binding straight to the attack: with a skill armed it picks a
	// target, while climbing it hauls upward, and otherwise it swings.
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Released, this, &ADCCCharacterBase::OnPrimaryReleased);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ADCCCharacterBase::OnSecondaryPressed);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Released, this, &ADCCCharacterBase::OnSecondaryReleased);

	// Answering the confirmation box.
	PlayerInputComponent->BindKey(EKeys::Y, IE_Pressed, this, &ADCCCharacterBase::AcceptPrompt);
	PlayerInputComponent->BindKey(EKeys::N, IE_Pressed, this, &ADCCCharacterBase::DeclinePrompt);

	// Space lets go of a wall. It is the template's jump key, which is harmless
	// here: while climbing the movement mode is flying, so the jump does nothing
	// and the key is free to mean the one thing a climber wants from it.
	PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ADCCCharacterBase::ReleaseClimbIfClimbing);

	// Sprint on Shift, held.
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &ADCCCharacterBase::StartSprint); // while scoped, StartSprint is ignored: Shift holds your breath (TickAim)
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &ADCCCharacterBase::StopSprint);

	// Number keys arm a skill from the menu list. Bound one at a time because
	// BindKey takes no payload, and a lambda per key would not survive a
	// UFUNCTION binding.
	PlayerInputComponent->BindKey(EKeys::One, IE_Pressed, this, &ADCCCharacterBase::BeltKey1);
	PlayerInputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ADCCCharacterBase::BeltKey2);
	PlayerInputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ADCCCharacterBase::BeltKey3);
	PlayerInputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ADCCCharacterBase::BeltKey4);
	PlayerInputComponent->BindKey(EKeys::Five, IE_Pressed, this, &ADCCCharacterBase::BeltKey5);
	PlayerInputComponent->BindKey(EKeys::Six, IE_Pressed, this, &ADCCCharacterBase::BeltKey6);
	PlayerInputComponent->BindKey(EKeys::Seven, IE_Pressed, this, &ADCCCharacterBase::BeltKey7);
	PlayerInputComponent->BindKey(EKeys::Eight, IE_Pressed, this, &ADCCCharacterBase::BeltKey8);
	PlayerInputComponent->BindKey(EKeys::Nine, IE_Pressed, this, &ADCCCharacterBase::BeltKey9);
}

void ADCCCharacterBase::AttemptAttackNearest()
{
	// A swing that will land on someone on your side asks first (nobody hostile in reach, and you are aiming at a friend).
	if (!bFFSkip && IsLocallyControlled())
	{
		ADCCCharacterBase* Mark = FindNearestHostileInRange();
		if (!Mark)
		{
			Mark = FindHostileUnderCrosshair(GetEffectiveAttackRange());
			if (Mark && !IsInAttackRange(Mark))
			{
				Mark = nullptr;
			}
		}
		if (Mark && !IsHostileTo(Mark) && AskBeforeHurting({ Mark }, [this]() { AttemptAttackNearest(); }))
		{
			return;
		}
	}
	// A held button charged a power attack (ReleaseHeldAttack sets this for the one call).
	const float Charge = LocalPowerCharge;
	LocalPowerCharge = 0.0f;
	if (HasAuthority())
	{
		if (Charge > 0.0f)
		{
			Server_PowerAttack_Implementation(Charge);
		}
		else
		{
			ResolveOrQueueAttack();
		}
		return;
	}

	if (Charge > 0.0f)
	{
		Server_PowerAttack(Charge);
	}
	else
	{
		Server_AttackNearest();
	}
}

void ADCCCharacterBase::Server_AttackNearest_Implementation()
{
	// Deliberately re-runs target selection rather than accepting a target from
	// the client, so a modified client cannot nominate an out-of-range victim.
	ResolveOrQueueAttack();
}

void ADCCCharacterBase::AttemptRangedAttack()
{
	// Traced locally before the RPC, not after - this client's camera is the
	// only one that can answer "what am I looking at", same reasoning as
	// ResolveOrQueueSkill's target parameter.
	ADCCCharacterBase* NominatedTarget = FindHostileUnderCrosshair(GetEffectiveAttackRange());
	if (NominatedTarget && !IsHostileTo(NominatedTarget) && AskBeforeHurting({ NominatedTarget }, [this]() { AttemptRangedAttack(); }))
	{
		return;
	}

	const bool bSteady = AimSettle >= 0.85f;
	// The kick and the tracer are this machine's own (2026-11-30): the shot lands where the camera points.
	if (IsAttackReady())
	{
		const int32 Tier = GetSightTier();
		RecoilOwed += Tier == 2 ? 2.6f : Tier == 1 ? 1.3f : 1.7f;
		AimSettle = FMath::Min(AimSettle, 0.35f);
		if (const APlayerController* ShotPC = Cast<APlayerController>(GetController()))
		{
			FVector CamAt;
			FRotator CamRot;
			ShotPC->GetPlayerViewPoint(CamAt, CamRot);
			FHitResult Along;
			FCollisionQueryParams Ignore(SCENE_QUERY_STAT(DCCTracer), false, this);
			const FVector End = CamAt + CamRot.Vector() * GetEffectiveAttackRange();
			LastShotTo = GetWorld()->LineTraceSingleByChannel(Along, CamAt, End, ECC_Visibility, Ignore) ? Along.ImpactPoint : End;
			LastShotFrom = GetMesh() && GetMesh()->DoesSocketExist(TEXT("hand_rSocket")) ? GetMesh()->GetSocketLocation(TEXT("hand_rSocket")) : GetActorLocation() + FVector(0, 0, 50);
			LastShotTime = GetWorld()->GetRealTimeSeconds();
			bLastShotHit = false;
			bLastShotKill = false;
		}
	}

	if (HasAuthority())
	{
		SteadyShotBonus = bSteady ? FMath::Max(1, (Skills ? Skills->GetSkillRank(TEXT("Perception")) : 0) / 2 + 1) : 0;
		ResolveOrQueueRangedAttack(NominatedTarget);
		return;
	}

	Server_RangedAttack(NominatedTarget, bSteady);
}

ADCCCharacterBase* ADCCCharacterBase::FindHostileUnderCrosshair(float MaxRange) const
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	UWorld* World = GetWorld();
	if (!PC || !World || MaxRange <= 0.0f)
	{
		return nullptr;
	}

	FVector CameraLocation;
	FRotator CameraRotation;
	PC->GetPlayerViewPoint(CameraLocation, CameraRotation);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	// A narrow sweep rather than a bare line trace - forgiving enough that
	// "roughly on target" still counts, same spirit as the interaction sweep's
	// generous sphere, just tighter since this is aimed fire, not a fist bump.
	FHitResult Hit;
	const float Reach = MaxRange + FVector::Dist(CameraLocation, GetActorLocation()); // the camera sits behind the crawler
	if (!World->SweepSingleByChannel(
		Hit, CameraLocation, CameraLocation + CameraRotation.Vector() * Reach,
		FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(24.0f), Params))
	{
		return nullptr;
	}

	ADCCCharacterBase* Target = Cast<ADCCCharacterBase>(Hit.GetActor());
	if (!Target || !Target->IsAlive() || !CanHarm(Target))
	{
		return nullptr;
	}

	return Target;
}

void ADCCCharacterBase::Server_RangedAttack_Implementation(ADCCCharacterBase* NominatedTarget, bool bSteady)
{
	// A settled shot: half your Perception rank (at least 1) to hit. Trusted from the client, but it is small.
	SteadyShotBonus = bSteady ? FMath::Max(1, (Skills ? Skills->GetSkillRank(TEXT("Perception")) : 0) / 2 + 1) : 0;
	ResolveOrQueueRangedAttack(NominatedTarget);
}

int32 ADCCCharacterBase::GetSightTier() const
{
	FDCCEquipmentDef Held;
	if (!Equipment || Equipment->GetAttackRangeOverride() <= 0.0f || !GetMainHandDef(Held))
	{
		return 0;
	}
	const int32 Perception = Skills ? Skills->GetSkillRank(TEXT("Perception")) : 0;
	const bool bRifle = Held.ItemId.ToString().Contains(TEXT("Rifle")) || Held.DisplayName.ToString().Contains(TEXT("Rifle"));
	const bool bLongGun = bRifle || Held.AttackRangeOverride >= 1500.0f;
	if (bRifle || (bLongGun && Perception >= 6))
	{
		return 2;
	}
	return Perception >= 3 ? 1 : 0;
}

void ADCCCharacterBase::Client_ShotFeedback_Implementation(bool bHit, bool bKill)
{
	bLastShotHit = bHit;
	bLastShotKill = bKill;
	if (bHit)
	{
		LastShotTime = GetWorld() ? GetWorld()->GetRealTimeSeconds() : LastShotTime; // the marker flashes when the result comes in
	}
}

void ADCCCharacterBase::Server_AimPractice_Implementation()
{
	if (!Skills)
	{
		return;
	}
	static const FName Perception(TEXT("Perception"));
	if (Skills->IsSkillKnown(Perception))
	{
		Skills->MarkSkillUsed(Perception);
	}
	else
	{
		Skills->RecordUntrainedAttempt(Perception);
	}
}

// Local: settle, sway, holding your breath, recoil, the scope's zoom, and practice while aimed at someone.
void ADCCCharacterBase::TickAim(float DeltaSeconds)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !IsLocallyControlled())
	{
		return;
	}
	const int32 Tier = GetSightTier();
	const int32 Perception = Skills ? Skills->GetSkillRank(TEXT("Perception")) : 0;
	FRotator Control = PC->GetControlRotation();

	// Recoil: most of the kick up at once, some of it coming back down.
	if (RecoilOwed > 0.0f)
	{
		const float Kick = FMath::Min(RecoilOwed, DeltaSeconds * 40.0f);
		Control.Pitch += Kick * 0.55f;
		RecoilOwed -= Kick;
	}

	if (!bIsAiming)
	{
		AimSettle = 0.0f;
		bHoldingBreath = false;
		BreathLeft = FMath::Min(4.0f, BreathLeft + DeltaSeconds);
		AimSwayApplied = FVector2D::ZeroVector;
		if (bScopeHidMesh)
		{
			bScopeHidMesh = false;
			TArray<USceneComponent*> Parts;
			GetMesh()->GetChildrenComponents(true, Parts);
			GetMesh()->SetOwnerNoSee(false);
			for (USceneComponent* Part : Parts) { if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Part)) { Prim->SetOwnerNoSee(false); } }
		}
		PC->SetControlRotation(Control);
		return;
	}

	// Settle: about a second and a half still (faster with Perception), lost by moving.
	const float Moving = GetVelocity().Size2D() > 40.0f ? 1.0f : 0.0f;
	const float Rate = (0.7f + 0.08f * Perception) * (Tier == 1 ? 1.25f : 1.0f);
	AimSettle = Moving > 0.0f ? FMath::Max(0.0f, AimSettle - DeltaSeconds * 1.5f) : FMath::Min(1.0f, AimSettle + DeltaSeconds * Rate);

	// Holding your breath (Shift, scoped): four seconds of nearly still, then you have to breathe.
	const bool bShift = PC->IsInputKeyDown(EKeys::LeftShift);
	if (Tier == 2 && bShift && BreathLeft > 0.0f)
	{
		bHoldingBreath = true;
		BreathLeft = FMath::Max(0.0f, BreathLeft - DeltaSeconds);
	}
	else
	{
		bHoldingBreath = false;
		BreathLeft = FMath::Min(4.0f, BreathLeft + DeltaSeconds * (bShift ? 0.0f : 0.8f));
	}

	// Sway, in degrees, moved on the real aim (the shot goes where the camera points).
	AimSwayT += DeltaSeconds;
	const float Base = Tier == 2 ? 0.9f : Tier == 1 ? 0.35f : 0.55f;
	const float Amp = Base * (1.0f - 0.8f * AimSettle) * (bHoldingBreath ? 0.12f : 1.0f) / (1.0f + 0.1f * Perception);
	const FVector2D Want(FMath::Sin(AimSwayT * 1.1f) * Amp, FMath::Sin(AimSwayT * 1.7f + 1.0f) * Amp * 0.6f);
	Control.Yaw += Want.X - AimSwayApplied.X;
	Control.Pitch += Want.Y - AimSwayApplied.Y;
	AimSwayApplied = Want;
	PC->SetControlRotation(Control);

	// Zoom by sight.
	if (PC->PlayerCameraManager)
	{
		const float Factor = Tier == 2 ? 0.22f : Tier == 1 ? 0.5f : AimZoomFactor;
		const float Now = PC->PlayerCameraManager->GetFOVAngle();
		PC->PlayerCameraManager->SetFOV(FMath::FInterpTo(Now, PreAimFOV * Factor, DeltaSeconds, 10.0f));
	}
	// Down a scope you do not see your own back.
	if (Tier == 2 && !bScopeHidMesh && GetMesh())
	{
		bScopeHidMesh = true;
		TArray<USceneComponent*> Parts;
		GetMesh()->GetChildrenComponents(true, Parts);
		GetMesh()->SetOwnerNoSee(true);
		for (USceneComponent* Part : Parts) { if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Part)) { Prim->SetOwnerNoSee(true); } }
	}

	// Practice: every 3 s aimed at someone, Perception gets a tick (the server rate-limits it too).
	const double Now = GetWorld()->GetRealTimeSeconds();
	if (Now >= NextAimPracticeAt && FindHostileUnderCrosshair(GetEffectiveAttackRange()))
	{
		NextAimPracticeAt = Now + 3.0;
		if (HasAuthority()) { Server_AimPractice_Implementation(); } else { Server_AimPractice(); }
	}
}

void ADCCCharacterBase::ResolveOrQueueRangedAttack(ADCCCharacterBase* NominatedTarget)
{
	// The nomination is a claim, not a fact - re-checked here exactly like
	// ResolveOrQueueSkill re-checks CanActivate before trusting its own Target
	// parameter. A target that fails this still plays the swing. A shot fired at
	// nothing deals no damage. It is a practice swing, same as clicking empty air.
	ADCCCharacterBase* Target =
		(NominatedTarget && NominatedTarget->IsAlive() && CanHarm(NominatedTarget) && IsInAttackRange(NominatedTarget))
		? NominatedTarget : nullptr;

	const UWorld* World = GetWorld();
	if (ADCCGameState* GameState = World ? World->GetGameState<ADCCGameState>() : nullptr)
	{
		if (GameState->IsCombatPaused())
		{
			GameState->QueueAction(this, NAME_None, Target);
			return;
		}
	}

	// A raptor in front of the shot comes first. The trace misses a wall and a crawler,
	// so those still go through the swing below.
	if (IsAttackReady())
	{
		if (UWorld* Live = GetWorld())
		{
			for (TActorIterator<ADCCArcadeClimb> It(Live); It; ++It)
			{
				if (It->TryShootBird(this, GetEffectiveAttackRange()))
				{
					LastAttackTime = Live->GetTimeSeconds();
					Multicast_PlayAttack(nullptr, true);
					return;
				}
			}
		}
	}

	if (!Target && TryHitNpc(GetEffectiveAttackRange()))
	{
		return;
	}
	if (!Target)
	{
		PracticeSwing();
		return;
	}

	PerformAttack(Target);
}

bool ADCCCharacterBase::TryHitNpc(float Range)
{
	// NPCs are fair game like anyone else (2026-12-03, Zoe), but only when aimed at: no swing finds them by itself.
	if (!HasAuthority() || !IsAttackReady() || !IsAlive())
	{
		UE_LOG(LogTemp, Verbose, TEXT("[DCC Npc] swing not ready (ready=%d)"), IsAttackReady() ? 1 : 0);
		return false;
	}
	ADCCDialogueNPC* Npc = ADCCDialogueNPC::FindUnderCrosshair(this, Range);
	if (!Npc)
	{
		return false;
	}
	LastAttackTime = GetWorld()->GetTimeSeconds();
	Multicast_PlayAttack(nullptr, true);
	const int32 Damage = FMath::RandRange(1, FMath::Max(2, GetEffectiveWeaponDamageDie())) + 2;
	Npc->TakeHit(this, Damage);
	return true;
}

void ADCCCharacterBase::ResolveOrQueueAttack()
{
	ADCCCharacterBase* Target = FindNearestHostileInRange();
	if (!Target)
	{
		// Nobody hostile in reach: a swing goes at whoever you are aiming at, ally or not (friends are fair game).
		Target = FindHostileUnderCrosshair(GetEffectiveAttackRange());
		if (Target && !IsInAttackRange(Target))
		{
			Target = nullptr;
		}
	}

	const UWorld* World = GetWorld();
	if (ADCCGameState* GameState = World ? World->GetGameState<ADCCGameState>() : nullptr)
	{
		if (GameState->IsCombatPaused())
		{
			// Same input, different meaning while frozen: plan rather than swing.
			GameState->QueueAction(this, NAME_None, Target);
			return;
		}
	}

	if (!Target && TryHitNpc(GetEffectiveAttackRange()))
	{
		return;
	}
	if (!Target)
	{
		// A raptor in your face. Nothing else was in reach, so the swing can take the bird.
		if (IsAttackReady())
		{
			if (UWorld* Live = GetWorld())
			{
				for (TActorIterator<ADCCArcadeClimb> It(Live); It; ++It)
				{
					if (It->TryShootBird(this, FMath::Max(GetEffectiveAttackRange(), 480.0f)))
					{
						LastAttackTime = Live->GetTimeSeconds();
						Multicast_PlayAttack(nullptr, true);
						return;
					}
				}
			}
		}
		PracticeSwing();
		return;
	}

	PerformAttack(Target);
}

void ADCCCharacterBase::PracticeSwing()
{
	if (!HasAuthority() || !IsAlive())
	{
		return;
	}
	if (!IsAttackReady())
	{
		UE_LOG(LogTemp, Log, TEXT("[DCC Swing] practice waiting on the cooldown"));
		return;
	}
	if (const UWorld* World = GetWorld())
	{
		LastAttackTime = World->GetTimeSeconds();
	}
	// An explosive with nothing to aim at still goes (2026-11-28, Zoe: "because there's no feedback at all, I can't
	// tell if it goes off or not"): lobbed the way you face, onto the ground at its reach, and it bangs.
	FDCCEquipmentDef Held;
	if (GetMainHandDef(Held) && Held.SplashRadius > 0.0f)
	{
		UWorld* World = GetWorld();
		FRotator Aim = GetActorRotation();
		if (const AController* C = GetController())
		{
			Aim = FRotator(0.0f, C->GetControlRotation().Yaw, 0.0f);
		}
		const float Reach = Held.AttackRangeOverride > 0.0f ? Held.AttackRangeOverride : 800.0f;
		FVector Where = GetActorLocation() + Aim.Vector() * Reach;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(DCCLob), false, this);
		FHitResult Ground;
		if (World && World->LineTraceSingleByChannel(Ground, Where + FVector(0, 0, 400), Where - FVector(0, 0, 3000), ECC_Visibility, Params))
		{
			Where = Ground.ImpactPoint;
		}
		const int32 Die = FMath::Max(4, Held.WeaponDamageDie);
		Detonate(Where, Held, FMath::RandRange(1, Die) + FMath::RandRange(1, Die) + FMath::RandRange(1, Die));
		ADCCGameState::Log(this, EDCCLogCategory::Combat, FText::Format(
			NSLOCTEXT("DCC", "LogExplosiveOpen", "{0} lobs the {1} into the open. It is very loud. Nobody is impressed except chat."),
			DisplayName.IsEmpty() ? FText::FromString(GetName()) : DisplayName, Held.DisplayName));
		Multicast_PlayAttack(nullptr, true);
		SpendExplosive(Held);
		return;
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Swing] practice, no target and no damage"));
	Multicast_PlayAttack(nullptr, false);
}

void ADCCCharacterBase::ResolveOrQueueSkill(FName SkillId, AActor* Target)
{
	if (IsLocallyControlled() && IsPlayerControlled() && PhysicalSkillCooling(Skills, SkillId))
	{
		AttemptAttackNearest(); // still cooling down: a plain swing instead (see PhysicalSkillCooling)
		return;
	}
	// A harmful spell that would catch someone on your side asks first.
	if (!bFFSkip && IsLocallyControlled() && Skills)
	{
		FDCCSkillDef Def;
		if (Skills->FindSkill(SkillId, Def) && (Def.Archetype == EDCCSkillArchetype::Damage || Def.Archetype == EDCCSkillArchetype::Debuff))
		{
			TArray<ADCCCharacterBase*> Caught, Allies;
			Skills->GatherTargets(Def, Target, Caught);
			for (ADCCCharacterBase* One : Caught)
			{
				if (One && One != this && One->IsAlive() && !IsHostileTo(One))
				{
					Allies.Add(One);
				}
			}
			TWeakObjectPtr<AActor> WeakTarget(Target);
			if (AskBeforeHurting(Allies, [this, SkillId, WeakTarget]() { ResolveOrQueueSkill(SkillId, WeakTarget.Get()); }))
			{
				return;
			}
		}
	}
	if (!HasAuthority())
	{
		Server_CastSkill(SkillId, Target);
		return;
	}

	const UWorld* World = GetWorld();
	if (ADCCGameState* GameState = World ? World->GetGameState<ADCCGameState>() : nullptr)
	{
		if (GameState->IsCombatPaused())
		{
			GameState->QueueAction(this, SkillId, Target);
			return;
		}
	}

	// TryActivateSkill already does its own client/server dispatch when called
	// off the server, but this path only ever runs once already-authoritative,
	// so it always takes the direct branch inside it.
	if (!Skills)
	{
		return;
	}

	FDCCSkillDef Definition;
	const bool bFound = Skills->FindSkill(SkillId, Definition);

	const FText SkillName = bFound && !Definition.DisplayName.IsEmpty()
		? Definition.DisplayName
		: FText::FromName(SkillId);

	// Asked BEFORE anything visible happens. Refusals used to be silent on every
	// path, which made a skill that could not be afforded indistinguishable from
	// a key that had not registered - the single biggest reason skills felt
	// broken. Checking first also stops a refused skill playing its wind-up.
	const EDCCSkillFailure Refusal = Skills->CanActivate(SkillId, Target);
	if (Refusal != EDCCSkillFailure::None)
	{
		// Reported into the replicated feed rather than a local notice, because
		// this runs on the server and has to reach the player who asked even when
		// they are a remote client.
		ADCCGameState::Log(this, EDCCLogCategory::Skill,
			DescribeSkillFailure(Refusal, SkillName));
		return;
	}

	// The wind-up should be visible even when the roll goes on to miss, exactly
	// as a swing is. ADCCEnemyCharacter does the same in its own cast path.
	if (bFound)
	{
		Multicast_PlayCast(Definition.CastTimeSeconds, SkillId);
	}

	Skills->TryActivateSkill(SkillId, Target);
}

void ADCCCharacterBase::Server_CastSkill_Implementation(FName SkillId, AActor* Target)
{
	// Re-validated all the way down: ResolveOrQueueSkill queues or calls
	// TryActivateSkill, and either path re-checks CanActivate server-side before
	// anything happens. The client's target is a nomination, never a fact.
	ResolveOrQueueSkill(SkillId, Target);
}

void ADCCCharacterBase::RequestTogglePause()
{
	if (HasAuthority())
	{
		Server_TogglePause_Implementation();
		return;
	}

	Server_TogglePause();
}

void ADCCCharacterBase::Server_TogglePause_Implementation()
{
	const UWorld* World = GetWorld();
	if (ADCCGameState* GameState = World ? World->GetGameState<ADCCGameState>() : nullptr)
	{
		GameState->SetCombatPaused(!GameState->IsCombatPaused());
	}
}

bool ADCCCharacterBase::AskBeforeHurting(const TArray<ADCCCharacterBase*>& Allies, TFunction<void()> Proceed)
{
	if (bFFSkip || Allies.IsEmpty() || !IsLocallyControlled() || !GetWorld())
	{
		return false;
	}
	if (GetWorld()->GetRealTimeSeconds() < FFMuteUntil)
	{
		return false; // "don't ask again" is still running
	}
	FFNames.Reset();
	for (int32 i = 0; i < Allies.Num() && i < 4; ++i)
	{
		FString Name = Allies[i]->DisplayName.IsEmpty() ? Allies[i]->GetActorNameOrLabel() : Allies[i]->DisplayName.ToString();
		int32 Cut = INDEX_NONE;
		if (Name.FindChar(TEXT('\n'), Cut) && Cut > 0)
		{
			Name.LeftInline(Cut);
		}
		FFNames += (i ? TEXT(", ") : TEXT("")) + Name;
	}
	if (Allies.Num() > 4)
	{
		FFNames += FString::Printf(TEXT(" and %d more"), Allies.Num() - 4);
	}
	FFProceed = MoveTemp(Proceed);
	bFFMute = false;
	bFFOpen = true;
	return true;
}

void ADCCCharacterBase::AnswerFriendlyFire(bool bYes)
{
	if (!bFFOpen)
	{
		return;
	}
	bFFOpen = false;
	FFAnsweredAt = GetWorld() ? GetWorld()->GetRealTimeSeconds() : -1.0;
	TFunction<void()> Go = MoveTemp(FFProceed);
	FFProceed = nullptr;
	// "Don't ask again" holds whichever way you answered (2026-12-06, Zoe: ticking it and cancelling did nothing).
	if (bFFMute && GetWorld())
	{
		FFMuteUntil = GetWorld()->GetRealTimeSeconds() + FFMuteSeconds;
	}
	if (bYes && Go)
	{
		bFFSkip = true;
		Go();
		bFFSkip = false;
	}
}

namespace
{
	/** Two players, and the DM has PvP switched off. */
	bool PvpBlocked(const ADCCCharacterBase* A, const ADCCCharacterBase* B)
	{
		if (!A || !B || !A->IsPlayerControlled() || !B->IsPlayerControlled())
		{
			return false;
		}
		const ADCCGameState* GS = A->GetWorld() ? A->GetWorld()->GetGameState<ADCCGameState>() : nullptr;
		return GS && GS->bNoPvp;
	}
}

bool ADCCCharacterBase::CanHarm(const ADCCCharacterBase* Other) const
{
	// Two players who accepted a duel may hurt each other anywhere, the Safe Room included (UDCCChallengeComponent).
	if (UDCCChallengeComponent::Dueling(this, Other))
	{
		return true;
	}
	if (PvpBlocked(this, Other))
	{
		return false;
	}
	return Other && Other != this && !DCCNoDamage::Active(GetWorld(), GetActorLocation()) && !DCCNoDamage::Active(GetWorld(), Other->GetActorLocation());
}

bool ADCCCharacterBase::IsHostileTo(const ADCCCharacterBase* Other) const
{
	if (Other && UDCCChallengeComponent::Dueling(this, Other))
	{
		return true;
	}
	if (!Other || Other == this || PvpBlocked(this, Other) || IsPeaceful() || Other->IsPeaceful())
	{
		return false;
	}

	// Team games: two characters with teams are hostile exactly when the teams differ.
	if (TeamId >= 0 && Other->TeamId >= 0)
	{
		return TeamId != Other->TeamId;
	}

	// A rival crawler decides for itself (bRivalHostile); asked from the other side, ask them.
	if (Other->IsRivalCrawler() && !IsRivalCrawler())
	{
		return Other->IsHostileTo(this);
	}

	// Open season (2026-11-23, Zoe: "how about having a cheater tag making you prone to pvp damage?", then "the cheater
	// should only be able to take damage and not give it to others"). Any player may hit a player wearing the CHEATER
	// tag (3+ Integrity strikes). One way: the cheater still cannot hit other players. Allies and mobs stay out of it.
	if (Other->CheatStrikes >= 3 && CheatStrikes < 3 && IsPlayerControlled() && Other->IsPlayerControlled())
	{
		return true;
	}

	// The Champions' Ring: only the two people in the live match can hit each other.
	// Everyone else in the stands stays on the usual faction rule.
	if (IsPlayerControlled() && Other->IsPlayerControlled())
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<ADCCArcadeArena> It(World); It; ++It)
			{
				if (It->PlayersMayFight(this, Other))
				{
					return true;
				}
				break;
			}
		}
	}

	return IsCrawler() != Other->IsCrawler();
}

ADCCCharacterBase* ADCCCharacterBase::FindNearestHostileInRange() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	ADCCCharacterBase* Best = nullptr;
	float BestDistanceSquared = TNumericLimits<float>::Max();

	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		ADCCCharacterBase* Candidate = *It;
		if (!Candidate || !Candidate->IsAlive() || !IsHostileTo(Candidate) || !IsInAttackRange(Candidate))
		{
			continue;
		}

		const float DistanceSquared = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
		if (DistanceSquared < BestDistanceSquared)
		{
			BestDistanceSquared = DistanceSquared;
			Best = Candidate;
		}
	}

	return Best;
}

namespace
{
	// -1 is a real value we have crashed on (an unresolved object handle, or a
	// field read off something that is not a skeleton). IsValidLowLevelFast
	// itself dereferences, so the alignment and range check has to come first.
	bool IsPlausibleUObject(const UObject* Object)
	{
		const UPTRINT Address = reinterpret_cast<UPTRINT>(Object);
		return Address >= 0x10000 && (Address & (sizeof(void*) - 1)) == 0;
	}

	bool IsLiveSkeleton(const USkeleton* Skeleton)
	{
		return IsPlausibleUObject(Skeleton)
			&& Skeleton->IsValidLowLevelFast(false)
			&& Skeleton->IsA(USkeleton::StaticClass());
	}

	// True when an Anim Blueprint is actually the right driver for this mesh.
	// A class left over from the mannequin does not fit a crawler body, and
	// leaving the mesh in that mode is the guest T-pose: the host already
	// flipped to single-node in BeginPlay because its mesh was loaded.
	bool AnimBlueprintDrivesThisMesh(USkeletalMeshComponent* Mesh)
	{
		if (!Mesh || Mesh->GetAnimationMode() != EAnimationMode::AnimationBlueprint || !Mesh->GetAnimClass())
		{
			return false;
		}
		USkeletalMesh* Asset = Mesh->GetSkeletalMeshAsset();
		const USkeleton* MeshSkeleton = Asset ? Asset->GetSkeleton() : nullptr;
		if (!IsLiveSkeleton(MeshSkeleton))
		{
			return true;
		}
		IAnimClassInterface* AnimClassInterface = IAnimClassInterface::GetFromClass(Mesh->GetAnimClass());
		USkeleton* Target = AnimClassInterface ? AnimClassInterface->GetTargetSkeleton() : nullptr;
		if (!IsLiveSkeleton(Target))
		{
			return true;
		}
		return Target == MeshSkeleton || Target->IsCompatibleMesh(Asset, false);
	}
}

bool ADCCCharacterBase::CanPlayOnThisSkeleton(const UAnimationAsset* Animation) const
{
	const USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!IsPlausibleUObject(Animation) || !MeshComponent)
	{
		return false;
	}

	// A stale clip cache used to hand back a live component (the nameplate, the
	// capsule). GetSkeleton() is not virtual, so calling it on those reads a
	// neighbouring field and can come back as the pointer -1.
	if (!Animation->IsValidLowLevelFast(false) || !Animation->IsA(UAnimationAsset::StaticClass()))
	{
		if (!bWarnedSkeletonMismatch)
		{
			bWarnedSkeletonMismatch = true;
			UE_LOG(LogTemp, Warning,
				TEXT("[DCC Anim] %s: refusing '%s'. It is not an animation."),
				*GetActorNameOrLabel(), *Animation->GetName());
		}
		return false;
	}

	const USkeletalMesh* MeshAsset = MeshComponent->GetSkeletalMeshAsset();
	if (!IsPlausibleUObject(MeshAsset) || !MeshAsset->IsValidLowLevelFast(false))
	{
		return false;
	}

	const USkeleton* MeshSkeleton = MeshAsset->GetSkeleton();
	const USkeleton* AnimSkeleton = Animation->GetSkeleton();

	// The mesh skeleton can still be resolving on the first ticks after a body
	// swap. Building a soft path from that pointer is the startup access violation.
	// Returning false here just keeps the previous pose; the next tick tries again.
	if (!IsLiveSkeleton(MeshSkeleton) || !IsLiveSkeleton(AnimSkeleton))
	{
		return false;
	}

	if (MeshSkeleton == AnimSkeleton)
	{
		return true;
	}

	// A character can stand on ITS OWN skeleton (e.g. `SK_ArmsOut_Fixed_Skeleton`,
	// bone-fitted to that body's real proportions - see DISPATCH.md's rig-fit
	// entries) and still play the shared `DCCCrawlerAnimSet` clips authored
	// against `SK_DCCCrawler_Skeleton`, PROVIDED the two skeletons have been
	// marked Compatible with each other (Skeleton asset's `CompatibleSkeletons`
	// array - writable straight through `ObjectTools.set_properties`, no
	// Skeleton Editor click-through required).
	//
	// Checked directly against the raw `CompatibleSkeletons` array rather than
	// `USkeleton::IsCompatibleForEditor` - that helper is `WITH_EDITORONLY_DATA`-
	// gated (confirmed by reading Skeleton.cpp) and would silently stop compiling
	// the moment this project builds a real dedicated server target. The array
	// itself carries no such guard, so this works identically in the editor, in
	// PIE, and in a future server build. Checked both directions since either
	// skeleton might be the one authored with the entry.
	if (MeshSkeleton && AnimSkeleton)
	{
		const FSoftObjectPath AnimSkeletonPath(AnimSkeleton);
		const FSoftObjectPath MeshSkeletonPath(MeshSkeleton);

		for (const TSoftObjectPtr<USkeleton>& Compatible : MeshSkeleton->GetCompatibleSkeletons())
		{
			if (Compatible.ToSoftObjectPath() == AnimSkeletonPath)
			{
				return true;
			}
		}
		for (const TSoftObjectPtr<USkeleton>& Compatible : AnimSkeleton->GetCompatibleSkeletons())
		{
			if (Compatible.ToSoftObjectPath() == MeshSkeletonPath)
			{
				return true;
			}
		}
	}

	// This is the `SkeletonToCompactPose.IsValidIndex` ensure, caught one frame
	// before the engine hits it. Playing a clip authored for one skeleton on a
	// mesh built from another does not fail cleanly - it produces a garbage pose,
	// which is what "the allies are standing on their heads" actually is.
	//
	// Warned once per character rather than every frame, and it names both assets,
	// because the useful question is never "did it break" but "which clip is on
	// the wrong rig".
	if (!bWarnedSkeletonMismatch)
	{
		bWarnedSkeletonMismatch = true;

		UE_LOG(LogTemp, Warning,
			TEXT("[DCC Anim] %s: refusing '%s' (skeleton '%s') on mesh '%s' (skeleton '%s'). Wrong rig."),
			*GetActorNameOrLabel(),
			*Animation->GetName(),
			AnimSkeleton ? *AnimSkeleton->GetName() : TEXT("none"),
			*MeshAsset->GetName(),
			MeshSkeleton ? *MeshSkeleton->GetName() : TEXT("none"));
	}

	return false;
}

void ADCCCharacterBase::PlayOneShotAnimation(UAnimationAsset* Animation, float OverrideDurationSeconds)
{
	USkeletalMeshComponent* MeshComponent = GetMesh();
	UWorld* World = GetWorld();
	if (!MeshComponent || !Animation || !World)
	{
		return;
	}

	// A guest can still be in blueprint mode with no player. Build it first, or
	// the one-shot below is a silent no-op and the body stays in the ref pose.
	EnsureSingleNodePose();

	// Only meaningful in single-node mode. With an AnimBlueprint driving the mesh
	// this call would be ignored anyway, so bail rather than fight it.
	if (MeshComponent->GetAnimationMode() != EAnimationMode::AnimationSingleNode)
	{
		return;
	}

	if (!CanPlayOnThisSkeleton(Animation))
	{
		return;
	}

	MeshComponent->PlayAnimation(Animation, false);

	float Duration = 1.0f;
	if (const UAnimSequenceBase* Sequence = Cast<UAnimSequenceBase>(Animation))
	{
		Duration = FMath::Max(0.05f, Sequence->GetPlayLength());
	}

	// Squeeze or stretch the clip to fill a required window - a two second climb
	// should not play a half second animation and then stand still.
	if (OverrideDurationSeconds > 0.0f)
	{
		MeshComponent->SetPlayRate(Duration / OverrideDurationSeconds);
		Duration = OverrideDurationSeconds;
	}
	else
	{
		MeshComponent->SetPlayRate(1.0f);
	}

	// Tick restores the loop once this deadline passes. Clearing the cached loop
	// forces it to re-apply rather than deciding nothing has changed.
	OneShotAnimationUntil = World->GetTimeSeconds() + Duration;
	ActiveLoopAnimation = nullptr;
}

void ADCCCharacterBase::PlayEmote()
{
	if (EmoteAnimations.IsEmpty())
	{
		return;
	}

	const int32 Index = FMath::RandRange(0, EmoteAnimations.Num() - 1);
	PlayOneShotAnimation(EmoteAnimations[Index]);
}

void ADCCCharacterBase::ToggleEmoteMenu()
{
	if (bEmoteMenuOpen)
	{
		bEmoteMenuOpen = false;
		return;
	}

	// Reactions are always there, so the menu always opens (2026-11-16).
	bEmoteMenuOpen = true;
	EmoteMenuIndex = 0;
}

void ADCCCharacterBase::CycleEmoteMenu(int32 Delta)
{
	// Reactions first, then the two cameras, then the moves.
	const int32 Count = (DCCReactions::Count - 1) + EmoteCameraRows + EmoteAnimations.Num();
	EmoteMenuIndex = ((EmoteMenuIndex + Delta) % Count + Count) % Count;
}

void ADCCCharacterBase::ConfirmEmote()
{
	const int32 ReactionRows = DCCReactions::Count - 1;
	const int32 Picked = EmoteMenuIndex;
	bEmoteMenuOpen = false;
	if (Picked < 0)
	{
		return; // the wheel let go in the middle: nothing picked
	}
	if (Picked < ReactionRows)
	{
		Server_RequestReaction(uint8(Picked + 1));
	}
	// The cameras (2026-11-16: they had their own keys, C and X).
	else if (Picked == ReactionRows)
	{
		ToggleSelfieMode();
	}
	else if (Picked == ReactionRows + 1)
	{
		ToggleFacingCamera();
	}
	else if (EmoteAnimations.IsValidIndex(Picked - ReactionRows - EmoteCameraRows))
	{
		Server_RequestEmoteAtIndex(Picked - ReactionRows - EmoteCameraRows);
	}
}

void ADCCCharacterBase::Server_RequestEmoteAtIndex_Implementation(int32 Index)
{
	if (bHasDied || !EmoteAnimations.IsValidIndex(Index))
	{
		return;
	}

	Multicast_PlayEmoteAtIndex(Index);
	DCCAudience::Emoted(this);
	if (bRecordingFootage)
	{
		for (TActorIterator<ADCCArcadeHaunt> It(GetWorld()); It; ++It)
		{
			It->GrantFootage(GetPlayerState() ? GetPlayerState()->GetPlayerName() : FString(), 30.0f);
			break;
		}
	}
}

void ADCCCharacterBase::Multicast_PlayEmoteAtIndex_Implementation(int32 Index)
{
	if (!EmoteAnimations.IsValidIndex(Index))
	{
		return;
	}

	PlayOneShotAnimation(EmoteAnimations[Index]);
	// A note over the head while they dance.
	if (GetWorld())
	{
		ActiveReaction = DCCReactions::Party;
		ReactionStartTime = GetWorld()->GetTimeSeconds();
	}

	// "Custom" per DCCQuestTypes.h's own convention - a dev-goal quest
	// ("perform for the crowd a few times") is exactly the kind of thing
	// that escape hatch exists for. Every machine runs this Multicast, but
	// NotifyEvent's own quest lookup no-ops without authority, so nothing
	// double-counts.
	UDCCQuestComponent::NotifyEvent(this, EDCCObjectiveType::Custom, TEXT("EmotePerformed"), 1);

	// Same Feed line the random kill-celebration path already uses - a
	// player choosing to dance for the audience is exactly as showrunner-
	// coded as one landing by accident.
	ADCCGameState::Log(this, EDCCLogCategory::Combat, FText::Format(
		NSLOCTEXT("DCC", "LogEmote", "{0} plays to the cameras. Chat approves."),
		FText::FromString(GetName())));
}

UAnimationAsset* ADCCCharacterBase::SelectLocomotionAnimation() const
{
	// Climbing overrides everything below it. It is picked from the replicated
	// climb point rather than from a one-shot, so it loops for as long as the
	// character is actually on the wall and every client agrees on it.
	if ((IsClimbing() || bPoseClimbing) && ClimbAnimation)
	{
		return ClimbAnimation;
	}

	// Behind a raised shield: the sword-and-shield guard, walking or standing (2026-12-06).
	if (bIsBlocking)
	{
		UAnimationAsset* Guard = DCCAttackStyle::FindClip(DCCAttackStyle::BlockClipPath());
		if (Guard && CanPlayOnThisSkeleton(Guard))
		{
			return Guard;
		}
	}

	// Swords use the sword-and-shield loops. Axes, hammers, and anything else
	// keep the body's own set, as they did before the Mixamo weapon holds.
	UAnimationAsset* WeaponIdle = nullptr;
	UAnimationAsset* WeaponWalk = nullptr;
	UAnimationAsset* WeaponRun = nullptr;
	if (Equipment)
	{
		DCCAttackStyle::WeaponLoops(
			DCCAttackStyle::FromId(Equipment->GetEquippedId(EDCCEquipmentSlot::MainHand)),
			WeaponIdle, WeaponWalk, WeaponRun);
	}
	auto Fits = [this](UAnimationAsset* Clip) { return Clip && CanPlayOnThisSkeleton(Clip); };

	// Horizontal speed only: falling should not read as sprinting.
	const float Speed = GetVelocity().Size2D();

	if (Speed >= RunSpeedThreshold)
	{
		if (Fits(WeaponRun)) { return WeaponRun; }
		if (RunAnimation) { return RunAnimation; }
	}

	if (Speed >= WalkSpeedThreshold)
	{
		// Fall through to the run cycle when no walk clip exists, so a character
		// that only has a run still animates while moving.
		if (Fits(WeaponWalk)) { return WeaponWalk; }
		if (Fits(WeaponRun)) { return WeaponRun; }
		return WalkAnimation ? WalkAnimation.Get() : RunAnimation.Get();
	}

	// Standing still. Idle if authored, otherwise walk, otherwise run - something
	// looping is better than a frozen T-pose.
	if (Fits(WeaponIdle)) { return WeaponIdle; }
	if (IdleAnimation)
	{
		return IdleAnimation;
	}

	return WalkAnimation ? WalkAnimation.Get() : RunAnimation.Get();
}

void ADCCCharacterBase::EnsureSingleNodePose()
{
	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent || bBenchPosing || !(IdleAnimation || WalkAnimation || RunAnimation))
	{
		return;
	}
	if (!MeshComponent->GetSkeletalMeshAsset())
	{
		return;
	}

	// BeginPlay only flips the mode when the mesh is already on the component.
	// On a guest the body arrives later (crawler look, or the asset still
	// loading), so the mode stays AnimationBlueprint with nothing driving it.
	if (MeshComponent->GetAnimationMode() != EAnimationMode::AnimationSingleNode)
	{
		const bool bRunningAnimBp = MeshComponent->GetAnimationMode() == EAnimationMode::AnimationBlueprint
			&& MeshComponent->GetAnimClass() && MeshComponent->GetAnimInstance();
		if (!bRunningAnimBp && !AnimBlueprintDrivesThisMesh(MeshComponent))
		{
			MeshComponent->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		}
	}

	// SetAnimationMode does not build a player when the mode is already
	// single-node, and PlayAnimation then does nothing. That is the guest
	// ref pose: the host created its player while the skeleton was loaded.
	const USkeleton* Skeleton = MeshComponent->GetSkeletalMeshAsset()->GetSkeleton();
	if (MeshComponent->GetAnimationMode() == EAnimationMode::AnimationSingleNode
		&& !MeshComponent->GetSingleNodeInstance()
		&& IsLiveSkeleton(Skeleton))
	{
		MeshComponent->InitAnim(true);
		if (MeshComponent->GetSingleNodeInstance())
		{
			ActiveLoopAnimation = nullptr;
			OneShotAnimationUntil = 0.0f;
			UE_LOG(LogTemp, Log, TEXT("[DCC Anim] %s: built the single-node player."), *GetActorNameOrLabel());
		}
	}
}

FString ADCCCharacterBase::DescribeLoopAnimation()
{
	USkeletalMeshComponent* M = GetMesh();
	UAnimationAsset* Desired = SelectLocomotionAnimation();
	const USkeletalMesh* Asset = M ? M->GetSkeletalMeshAsset() : nullptr;
	return FString::Printf(TEXT("desired=%s canplay=%d oneshotleft=%.1f sliding=%d compiling=%d active=%s meshskel=%s animskel=%s"),
		*GetNameSafe(Desired), Desired ? int32(CanPlayOnThisSkeleton(Desired)) : -1,
		GetWorld() ? float(OneShotAnimationUntil - GetWorld()->GetTimeSeconds()) : 0.0f, int32(IsSlidingNow()),
		Asset ? int32(Asset->IsCompiling()) : -1, *GetNameSafe(ActiveLoopAnimation.Get()),
		Asset ? *GetNameSafe(Asset->GetSkeleton()) : TEXT("-"), Desired ? *GetNameSafe(Desired->GetSkeleton()) : TEXT("-"));
}

void ADCCCharacterBase::UpdateLocomotionAnimation()
{
	// BeginPlay can run before the shared skeleton's bone tree is filled in.
	// EnsureForMesh no-ops until it is, then sticks.
	DCCRetarget::EnsureForMesh(GetMesh());
	EnsureSingleNodePose();

	USkeletalMeshComponent* MeshComponent = GetMesh();
	UWorld* World = GetWorld();
	if (!MeshComponent || !World)
	{
		return;
	}

	if (MeshComponent->GetAnimationMode() != EAnimationMode::AnimationSingleNode)
	{
		return;
	}

	// The gear bench is driving the animation by hand.
	if (bBenchPosing)
	{
		return;
	}

	// The slide: held low, on one frame of the air squat (DCC.SlidePose picks which, as a fraction of the clip).
	if (IsSlidingNow())
	{
		static TAutoConsoleVariable<float> CVarSlidePose(TEXT("DCC.SlidePose"), 0.45f, TEXT("Where in the air squat the slide pose sits (0..1)."));
		UAnimSequenceBase* Squat = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/DCC/Characters/Shared/AnimsFixed/A_DCC_DW_AirSquat.A_DCC_DW_AirSquat"));
		if (Squat && CanPlayOnThisSkeleton(Squat))
		{
			if (ActiveLoopAnimation != Squat)
			{
				MeshComponent->PlayAnimation(Squat, false);
				ActiveLoopAnimation = Squat;
			}
			MeshComponent->SetPlayRate(0.0f);
			MeshComponent->SetPosition(Squat->GetPlayLength() * FMath::Clamp(CVarSlidePose.GetValueOnGameThread(), 0.0f, 1.0f), false);
			return;
		}
	}

	// A one-shot owns the mesh until it finishes.
	if (World->GetTimeSeconds() < OneShotAnimationUntil)
	{
		return;
	}

	UAnimationAsset* Desired = SelectLocomotionAnimation();
	if (!Desired)
	{
		return;
	}

	// ActiveLoopAnimation alone is not enough. A mesh swap rebuilds the player
	// and drops the clip, and the cache still says the idle is playing, so a
	// guest (and a swapped body) stands in the ref pose from then on.
	if (const UAnimSingleNodeInstance* Node = MeshComponent->GetSingleNodeInstance())
	{
		if (Node->IsPlaying() && Node->GetAnimationAsset() == Desired)
		{
			ActiveLoopAnimation = Desired;
			return;
		}
	}

	// Same guard as the one-shot path. A mismatched idle is the worst case of
	// all, because it is the pose the character holds while doing nothing -
	// which is precisely when it was seen standing on its head.
	if (!CanPlayOnThisSkeleton(Desired))
	{
		return;
	}

	// A mesh still compiling has no render data yet. Playing onto it is a null read.
	if (const USkeletalMesh* MeshAsset = MeshComponent->GetSkeletalMeshAsset(); MeshAsset && MeshAsset->IsCompiling())
	{
		return;
	}

	MeshComponent->SetPlayRate(1.0f);
	MeshComponent->PlayAnimation(Desired, true);
	ActiveLoopAnimation = Desired;
}

float ADCCCharacterBase::GetClimbSpeedNow() const
{
	const UDCCRuleset* Rules = Stats ? Stats->GetRuleset() : nullptr;
	if (!Rules)
	{
		return ClimbAnimNaturalSpeed;
	}
	const int32 Rank = Skills ? Skills->GetSkillRank(ActiveClimbPoint ? ActiveClimbPoint->ClimbSkillId : FName(TEXT("Climbing"))) : 0;
	return Rules->GetClimbSpeed(Stats->GetEnhanced(), Rank);
}

void ADCCCharacterBase::TickClimbAnimRate(float DeltaSeconds)
{
	USkeletalMeshComponent* Body = GetMesh();
	const float Z = GetActorLocation().Z;
	const bool bOnWall = IsClimbing() && ClimbAnimation && ActiveLoopAnimation == ClimbAnimation && Body
		&& Body->GetAnimationMode() == EAnimationMode::AnimationSingleNode && !bBenchPosing
		&& GetWorld() && GetWorld()->GetTimeSeconds() >= OneShotAnimationUntil;
	if (!bOnWall || DeltaSeconds <= 0.0f)
	{
		SmoothedClimbSpeed = 0.0f;
		LastClimbAnimZ = Z;
		return;
	}
	float Rate;
	if (bCrawling)
	{
		Rate = 1.6f; // scrambling over the lip: brisk, whatever the path's direction
	}
	else
	{
		const float Vz = (Z - LastClimbAnimZ) / DeltaSeconds;
		// Smoothed over ~0.2 s: network updates arrive in steps on other machines.
		SmoothedClimbSpeed = FMath::FInterpTo(SmoothedClimbSpeed, FMath::Clamp(Vz, -600.0f, 600.0f), DeltaSeconds, 10.0f);
		Rate = FMath::Abs(SmoothedClimbSpeed) < 4.0f ? 0.0f : SmoothedClimbSpeed / ClimbAnimNaturalSpeed;
	}
	LastClimbAnimZ = Z;
	Body->SetPlayRate(FMath::Clamp(Rate, -3.0f, 3.0f));
}

void ADCCCharacterBase::OfferQuickItem(FName ItemId)
{
	if (!HasAuthority() || ItemId.IsNone())
	{
		return;
	}
	if (QuickSlots.Num() < 2)
	{
		QuickSlots.SetNum(2);
	}
	if (QuickSlots.Contains(ItemId))
	{
		return;
	}
	const int32 Free = QuickSlots.IndexOfByKey(NAME_None);
	if (Free != INDEX_NONE)
	{
		QuickSlots[Free] = ItemId;
	}
}

int32 ADCCCharacterBase::QuickItemCount(FName ItemId) const
{
	if (ItemId.IsNone())
	{
		return 0;
	}
	if (DCCClimbItems::Find(ItemId))
	{
		int32 Count = 0;
		if (Wallet)
		{
			for (const FName& Tool : Wallet->ClimbTools)
			{
				Count += Tool == ItemId ? 1 : 0;
			}
		}
		return Count;
	}
	if (Inventory)
	{
		for (const FDCCStowedConsumable& Stowed : Inventory->StowedConsumables)
		{
			if (Stowed.ItemId == ItemId)
			{
				return Stowed.Quantity;
			}
		}
	}
	return 0;
}

void ADCCCharacterBase::UseQuickSlot(int32 Index)
{
	if (HasAuthority())
	{
		Server_UseQuickSlot_Implementation(Index);
	}
	else
	{
		Server_UseQuickSlot(Index);
	}
}

void ADCCCharacterBase::Server_UseQuickSlot_Implementation(int32 Index)
{
	if (!QuickSlots.IsValidIndex(Index) || QuickSlots[Index].IsNone() || !IsAlive())
	{
		return;
	}
	const FName ItemId = QuickSlots[Index];
	if (DCCClimbItems::Find(ItemId))
	{
		for (TActorIterator<ADCCArcadeClimb> It(GetWorld()); It; ++It)
		{
			It->UseToolId(this, ItemId);
			break;
		}
	}
	else if (Inventory)
	{
		for (int32 i = 0; i < Inventory->StowedConsumables.Num(); ++i)
		{
			if (Inventory->StowedConsumables[i].ItemId == ItemId)
			{
				Server_ConsumeStowedDrink_Implementation(i);
				break;
			}
		}
	}
	if (QuickItemCount(ItemId) <= 0)
	{
		QuickSlots[Index] = NAME_None;
	}
}

bool ADCCCharacterBase::IsInArcade() const
{
	UWorld* World = GetWorld();
	return World && TActorIterator<ADCCArcadeArena>(World);
}

FString ADCCCharacterBase::BeltPinKey(const FDCCBeltEntry& E)
{
	if (E.Kind == EDCCBelt::Skill)
	{
		return E.ItemId.ToString();
	}
	static const TCHAR* Kinds[] = { TEXT("Skill"), TEXT("Grapple"), TEXT("Tool"), TEXT("Quick"), TEXT("Spray"), TEXT("Lightstick"), TEXT("Lamp"),
		TEXT("BodyCam"), TEXT("Throw"), TEXT("Stow"), TEXT("HotMic"), TEXT("Torch"), TEXT("Fly"), TEXT("Boombox") };
	static_assert(UE_ARRAY_COUNT(Kinds) == int32(EDCCBelt::Boombox) + 1, "one name per belt kind");
	const FString Kind = FString(TEXT("#")) + Kinds[uint8(E.Kind)];
	return E.Kind == EDCCBelt::Tool && !E.ItemId.IsNone() ? Kind + TEXT(":") + E.ItemId.ToString() : Kind;
}

void ADCCCharacterBase::GetBelt(TArray<FDCCBeltEntry>& Out, TArray<FDCCBeltEntry>* OutOff) const
{
	Out.Reset();
	if (OutOff)
	{
		OutOff->Reset();
	}
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const ADCCArcadeClimb* Climb = nullptr;
	for (TActorIterator<ADCCArcadeClimb> It(World); It; ++It) { Climb = *It; break; }
	const ADCCArcadeHaunt* Haunt = nullptr;
	for (TActorIterator<ADCCArcadeHaunt> It(World); It; ++It) { Haunt = *It; break; }
	const ADCCArcadeArena* Arena = nullptr;
	for (TActorIterator<ADCCArcadeArena> It(World); It; ++It) { Arena = *It; break; }
	const bool bArcade = Arena != nullptr;
	const FString Me = GetPlayerState() ? GetPlayerState()->GetPlayerName() : FString();

	// Skills (2026-11-28, Zoe: "Are items and skills limited right now in certain games? ... they shouldn't be"): the
	// same in every game. Climbing first where the game is about climbing, then the three newest skills you can use
	// (any kind but checks and passives, now that every kind does something). It used to be Climbing alone on the
	// mountain, nothing at all in the Den or Dead Air, and only damage and heals in the fighting games.
	if (Skills)
	{
		TArray<FName> Picks;
		const FName Climbing(TEXT("Climbing"));
		if (!bArcade || Arena->ShowsClimbHud())
		{
			const bool bKnowsClimbing = Skills->KnownSkills.ContainsByPredicate([&Climbing](const FDCCKnownSkill& K) { return K.SkillId == Climbing; });
			if (bKnowsClimbing || bArcade)
			{
				Picks.Add(Climbing);
			}
		}
		TArray<FName> Newest;
		for (int32 i = Skills->KnownSkills.Num() - 1; i >= 0 && Newest.Num() < 3; --i)
		{
			const FName Id = Skills->KnownSkills[i].SkillId;
			FDCCSkillDef Def;
			if (Id != Climbing && Id != FName(TEXT("QuickWit")) && Skills->FindSkill(Id, Def) && !Def.bIsPassive && Def.Archetype != EDCCSkillArchetype::Check)
			{
				Newest.Insert(Id, 0);
			}
		}
		Picks.Append(Newest);
		for (const FName& Pick : Picks)
		{
			FDCCBeltEntry E;
			E.Kind = EDCCBelt::Skill;
			E.ItemId = Pick;
			FDCCSkillDef Def;
			E.Name = Skills->FindSkill(E.ItemId, Def) && !Def.DisplayName.IsEmpty() ? Def.DisplayName.ToString() : E.ItemId.ToString();
			E.Cooldown = Skills->GetRemainingCooldown(E.ItemId);
			Out.Add(E);
		}
	}
	// Fourteener: the belt hook, then each tool you carry.
	if (Climb && Wallet)
	{
		FDCCBeltEntry Hook;
		Hook.Kind = EDCCBelt::Grapple;
		Hook.Name = TEXT("Hook"); // "Grappling Hook" does not fit a slot
		Hook.Cooldown = FMath::Max(0.0f, Wallet->GrappleReadyLocal - World->GetTimeSeconds());
		Out.Add(Hook);
		TArray<FName> Seen;
		for (const FName& Tool : Wallet->ClimbTools)
		{
			const DCCClimbItems::FItem* Found = DCCClimbItems::Find(Tool);
			if (Seen.Contains(Tool) || (Found && Found->Food > 0.0f))
			{
				continue; // food goes in the one food slot below
			}
			Seen.Add(Tool);
			FDCCBeltEntry E;
			E.Kind = EDCCBelt::Tool;
			E.ItemId = Tool;
			const DCCClimbItems::FItem* Item = DCCClimbItems::Find(Tool);
			E.Name = Item ? FString(Item->Name) : Tool.ToString();
			int32 Count = 0;
			for (const FName& T : Wallet->ClimbTools)
			{
				Count += T == Tool ? 1 : 0;
			}
			E.Count = Count;
			Out.Add(E);
		}
	}
	// All food and drink in one slot: the one picked with the middle mouse button.
	{
		TArray<FName> Foods;
		GetFoods(Foods);
		if (!Foods.IsEmpty())
		{
			if (!Foods.Contains(SelectedFood))
			{
				SelectedFood = Foods[FMath::Clamp(SelectedFoodAt, 0, Foods.Num() - 1)];
			}
			SelectedFoodAt = Foods.IndexOfByKey(SelectedFood);
			const FName Pick = SelectedFood;
			FDCCBeltEntry E;
			E.Kind = EDCCBelt::Quick;
			E.ItemId = Pick;
			FDCCConsumableDef Drink;
			if (const DCCClimbItems::FItem* Item = DCCClimbItems::Find(Pick))
			{
				E.Name = Item->Name;
			}
			else
			{
				E.Name = Inventory && Inventory->FindConsumable(Pick, Drink) && !Drink.DisplayName.IsEmpty() ? Drink.DisplayName.ToString() : Pick.ToString();
			}
			E.Count = QuickItemCount(Pick);
			E.Choices = Foods.Num();
			Out.Add(E);
		}
	}
	// A torch (2026-12-03, Zoe: torches "stack in your inventory, and can burn continually or be turned off"): one slot
	// lights the off hand from the bag, or puts it out and back in the bag. It never burns down.
	if (Equipment && Inventory)
	{
		FDCCEquipmentDef Held;
		const FName HeldId = Equipment->GetEquippedId(EDCCEquipmentSlot::OffHand);
		const bool bLit = !HeldId.IsNone() && Equipment->FindItem(HeldId, Held) && Held.bEmitsLight;
		int32 InBag = 0;
		FName BagId;
		FDCCEquipmentDef Def;
		for (const FDCCInventoryItem& Row : Inventory->Items)
		{
			if (!Row.EquipmentItemId.IsNone() && (Row.EquipmentItemId == BagId || (BagId.IsNone() && Equipment->FindItem(Row.EquipmentItemId, Def) && Def.bEmitsLight)))
			{
				BagId = Row.EquipmentItemId;
				++InBag;
			}
		}
		if (bLit || InBag > 0)
		{
			FDCCBeltEntry Torch;
			Torch.Kind = EDCCBelt::Torch;
			Torch.ItemId = bLit ? HeldId : BagId;
			Torch.Name = TEXT("Torch");
			Torch.bOn = bLit;
			Torch.Count = InBag + (bLit ? 1 : 0);
			Out.Add(Torch);
		}
	}
	// Flight from worn gear (2026-12-05, the Supercan): on and off from here; Space rises, Ctrl sinks.
	if (bGearFlying || CanGearFly())
	{
		FDCCBeltEntry Fly;
		Fly.Kind = EDCCBelt::Fly;
		Fly.Name = TEXT("Fly");
		Fly.bOn = bGearFlying;
		Out.Add(Fly);
	}
	// Dead Air: the body cam, the lamp, lightsticks.
	if (Haunt)
	{
		if (!Haunt->bPrimetime) // PRIMETIME has no body cam: the show's cameras are always on
		{
			FDCCBeltEntry Cam;
			Cam.Kind = EDCCBelt::BodyCam;
			Cam.Name = TEXT("Body Cam");
			Cam.bOn = bRecordingFootage;
			Out.Add(Cam);
		}
		FDCCBeltEntry Lamp;
		Lamp.Kind = EDCCBelt::Lamp;
		Lamp.Name = TEXT("Lamp");
		Lamp.bOn = !Haunt->IsLampOff(Me);
		Out.Add(Lamp);
		FDCCBeltEntry Stick;
		Stick.Kind = EDCCBelt::Lightstick;
		Stick.Name = TEXT("Lightstick");
		Stick.bAimed = true;
		if (const FDCCFootageEntry* Kit = Haunt->FindEntry(Me))
		{
			Stick.Count = Kit->Sticks;
		}
		Out.Add(Stick);
	}
	// Your spray can, anywhere.
	if (Wallet && Wallet->Owns(DCCSpray::CanId))
	{
		FDCCBeltEntry Can;
		Can.Kind = EDCCBelt::Spray;
		Can.Name = TEXT("Spray Can");
		Can.bAimed = true;
		Out.Add(Can);
	}
	// Your boombox (2026-12-07): on means it is worn and playing. The button puts it on from the bag, or switches the music.
	if (Wallet && Wallet->Owns(DCCBoombox::Id))
	{
		FDCCBeltEntry Box;
		Box.Kind = EDCCBelt::Boombox;
		Box.Name = TEXT("Boombox");
		Box.bOn = ADCCBoombox::FindFor(this) != nullptr;
		Out.Add(Box);
	}
	// The Hot Mic (2026-11-23), for the voice of Hiss Cranson.
	if (Wallet && Wallet->Owns(UDCCWalletComponent::HotMicId))
	{
		FDCCBeltEntry Mic;
		Mic.Kind = EDCCBelt::HotMic;
		Mic.Name = TEXT("Hot Mic");
		const AGameStateBase* GS = World->GetGameState();
		const double Now = GS ? GS->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
		Mic.Cooldown = float(FMath::Max(0.0, Wallet->HotMicReadyAt - Now));
		Mic.bOn = Wallet->HotMicLiveUntil > Now;
		Out.Add(Mic);
	}
	// Something in your hands: throw it, or put it in your bag.
	if (Carry && Carry->IsCarrying())
	{
		FDCCBeltEntry Throw;
		Throw.Kind = EDCCBelt::Throw;
		Throw.Name = TEXT("Throw");
		Throw.bAimed = true;
		Out.Add(Throw);
		FDCCBeltEntry Stow;
		Stow.Kind = EDCCBelt::Stow;
		Stow.Name = TEXT("Stow in bag");
		Out.Add(Stow);
	}
	// Pins (2026-11-30): a skill the player gave a number sits at that number, wherever the belt's usual order had it.
	// Since 2026-12-07 (Zoe: "can we just drag something on/off a slot to assign it?") anything on the belt can be pinned
	// (BeltPinKey), and a pin to slot -1 takes it off the belt: it waits in the inventory page's tray until dragged back.
	if (Skills && !Skills->BeltPins.IsEmpty())
	{
		struct FTaken { FDCCBeltEntry Entry; int32 Slot; };
		TArray<FTaken> Taken;
		for (const FString& Pin : Skills->BeltPins)
		{
			FString IdText, SlotText;
			if (!Pin.Split(TEXT("|"), &IdText, &SlotText, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
			{
				continue;
			}
			const int32 PinSlot = FCString::Atoi(*SlotText);
			const bool bSkill = !IdText.StartsWith(TEXT("#"));
			const FName Id(*IdText);
			if (bSkill && !Skills->IsSkillKnown(Id))
			{
				continue;
			}
			const int32 Have = Out.IndexOfByPredicate([&IdText](const FDCCBeltEntry& E) { return BeltPinKey(E) == IdText; });
			FDCCBeltEntry Entry;
			if (Have != INDEX_NONE)
			{
				Entry = Out[Have];
				Out.RemoveAt(Have);
			}
			else if (bSkill)
			{
				Entry.Kind = EDCCBelt::Skill;
				Entry.ItemId = Id;
				FDCCSkillDef Def;
				Entry.Name = Skills->FindSkill(Id, Def) && !Def.DisplayName.IsEmpty() ? Def.DisplayName.ToString() : Id.ToString();
				Entry.Cooldown = Skills->GetRemainingCooldown(Id);
			}
			else
			{
				continue; // a pinned thing you do not have here (a Fourteener tool in the Den)
			}
			if (PinSlot < 0)
			{
				// Dragged off: only a skill you know, or a thing you have here, waits in the tray.
				if (OutOff && (Have != INDEX_NONE || bSkill))
				{
					OutOff->Add(Entry);
				}
				continue;
			}
			Taken.Add({ Entry, FMath::Clamp(PinSlot, 1, 9) });
		}
		Taken.Sort([](const FTaken& A, const FTaken& B) { return A.Slot < B.Slot; });
		for (const FTaken& T : Taken)
		{
			Out.Insert(T.Entry, FMath::Clamp(T.Slot - 1, 0, Out.Num()));
		}
	}
	// Skills you know that the belt's usual order left out can be dragged on from the tray as well.
	if (OutOff && Skills)
	{
		for (const FDCCKnownSkill& Known : Skills->KnownSkills)
		{
			FDCCSkillDef Def;
			if (Known.SkillId == FName(TEXT("QuickWit")) || !Skills->FindSkill(Known.SkillId, Def) || Def.bIsPassive || Def.Archetype == EDCCSkillArchetype::Check
				|| Out.ContainsByPredicate([&Known](const FDCCBeltEntry& E) { return E.Kind == EDCCBelt::Skill && E.ItemId == Known.SkillId; })
				|| OutOff->ContainsByPredicate([&Known](const FDCCBeltEntry& E) { return E.Kind == EDCCBelt::Skill && E.ItemId == Known.SkillId; }))
			{
				continue;
			}
			FDCCBeltEntry E;
			E.Kind = EDCCBelt::Skill;
			E.ItemId = Known.SkillId;
			E.Name = !Def.DisplayName.IsEmpty() ? Def.DisplayName.ToString() : Known.SkillId.ToString();
			E.Cooldown = Skills->GetRemainingCooldown(Known.SkillId);
			OutOff->Add(E);
		}
	}
	if (Out.Num() > 9)
	{
		if (OutOff)
		{
			for (int32 i = 9; i < Out.Num(); ++i)
			{
				OutOff->Insert(Out[i], 0);
			}
		}
		Out.SetNum(9);
	}
}

void ADCCCharacterBase::GetFoods(TArray<FName>& Out) const
{
	Out.Reset();
	// Fourteener food you carry, in the order you got it.
	if (Wallet)
	{
		for (const FName& Tool : Wallet->ClimbTools)
		{
			const DCCClimbItems::FItem* Item = DCCClimbItems::Find(Tool);
			if (Item && Item->Food > 0.0f)
			{
				Out.AddUnique(Tool);
			}
		}
	}
	// Drinks and snacks in your pack (the quick slots fill with these as they are picked up).
	for (const FName& Item : QuickSlots)
	{
		if (!Item.IsNone() && !DCCClimbItems::Find(Item) && QuickItemCount(Item) > 0)
		{
			Out.AddUnique(Item);
		}
	}
}

void ADCCCharacterBase::CycleFood()
{
	if (bRecordingFootage)
	{
		ToggleFacingCamera();
		return;
	}
	TArray<FName> Foods;
	GetFoods(Foods);
	if (Foods.Num() < 2)
	{
		return;
	}
	const int32 At = Foods.IndexOfByKey(SelectedFood);
	SelectedFood = Foods[(At == INDEX_NONE ? 0 : At + 1) % Foods.Num()];
}

FString ADCCCharacterBase::GetArmedBeltName() const
{
	TArray<FDCCBeltEntry> Belt;
	GetBelt(Belt);
	for (const FDCCBeltEntry& E : Belt)
	{
		if (IsBeltArmed(E))
		{
			return E.Name;
		}
	}
	return FString();
}

bool ADCCCharacterBase::IsPickingForBelt() const
{
	return !BeltPickKey.IsEmpty() && GetWorld() && GetWorld()->GetRealTimeSeconds() < BeltPickUntil;
}

void ADCCCharacterBase::PickForBelt(const FString& Key, const FString& Name)
{
	if (!IsLocallyControlled() || Key.IsEmpty() || !GetWorld())
	{
		return;
	}
	BeltPickKey = Key;
	BeltPickName = Name;
	BeltPickUntil = GetWorld()->GetRealTimeSeconds() + 15.0;
	ShowLocalNotice(FText::FromString(FString::Printf(TEXT("%s: press 1-9 to put it in that slot."), *Name)));
}

void ADCCCharacterBase::BeltKey(int32 Index)
{
	// A pick waiting for its number: the key places it instead of using the slot.
	if (IsPickingForBelt())
	{
		if (Skills && Index >= 0 && Index < 9)
		{
			Skills->Server_SetBeltKey(BeltPickKey, Index + 1);
			ShowLocalNotice(FText::FromString(FString::Printf(TEXT("%s is on %d."), *BeltPickName, Index + 1)));
		}
		BeltPickKey.Reset();
		BeltPickName.Reset();
		return;
	}
	if (bHasDied || bInSelfieMode)
	{
		return;
	}
	if (const ADCCCasinoCascade* Casino = ADCCCasinoCascade::Get(GetWorld()))
	{
		if (Casino->IsSeated(this))
		{
			return;
		}
	}
	TArray<FDCCBeltEntry> Belt;
	GetBelt(Belt);
	if (!Belt.IsValidIndex(Index))
	{
		return;
	}
	const FDCCBeltEntry Entry = Belt[Index];
	if (Entry.Kind == EDCCBelt::Skill)
	{
		// As before: arm it, or put it away when it is already armed.
		DisarmBelt();
		SelectSkill(SelectedSkillId == Entry.ItemId ? NAME_None : Entry.ItemId);
		return;
	}
	// On a wall your hands are busy, so everything works straight from its number; so does anything you do not aim.
	if (!Entry.bAimed || IsClimbing())
	{
		DisarmBelt();
		UseBeltEntry(Entry);
		return;
	}
	if (IsBeltArmed(Entry))
	{
		DisarmBelt();
		return;
	}
	ArmedBeltKind = int32(Entry.Kind);
	ArmedBeltItem = Entry.ItemId;
}

void ADCCCharacterBase::UseBeltEntry(const FDCCBeltEntry& Entry)
{
	if (const ADCCCasinoCascade* Casino = ADCCCasinoCascade::Get(GetWorld()))
	{
		if (Casino->IsSeated(this))
		{
			return;
		}
	}
	APlayerController* PC = Cast<APlayerController>(GetController());
	switch (Entry.Kind)
	{
	case EDCCBelt::Grapple:
		ThrowGrapple();
		break;
	case EDCCBelt::Tool:
	case EDCCBelt::Quick:
		if (HasAuthority())
		{
			Server_UseBeltItem_Implementation(Entry.ItemId);
		}
		else
		{
			Server_UseBeltItem(Entry.ItemId);
		}
		break;
	case EDCCBelt::Spray:
		DCCSpray::TryLocalSpray(PC);
		break;
	case EDCCBelt::Boombox:
		DCCBoombox::Use(this);
		break;
	case EDCCBelt::HotMic:
		if (Wallet)
		{
			Wallet->Server_HotMic();
		}
		break;
	case EDCCBelt::Lightstick:
		if (Entry.Count == 0)
		{
			ShowLocalNotice(NSLOCTEXT("DCC", "NoSticks", "No lightsticks left this round."));
		}
		else if (Wallet && PC && PC->PlayerCameraManager)
		{
			Wallet->Server_ThrowLightstick(PC->PlayerCameraManager->GetCameraLocation(), PC->GetControlRotation().Vector());
		}
		break;
	case EDCCBelt::Lamp:
		if (Wallet)
		{
			Wallet->Server_SetMineLamp(!Entry.bOn);
		}
		break;
	case EDCCBelt::BodyCam:
		ToggleRecording();
		break;
	case EDCCBelt::Torch:
		if (Entry.bOn)
		{
			DCCUnequipSlot(static_cast<uint8>(EDCCEquipmentSlot::OffHand)); // put out, back in the bag
		}
		else if (Inventory)
		{
			const int32 Index = Inventory->Items.IndexOfByPredicate([&Entry](const FDCCInventoryItem& Row) { return Row.EquipmentItemId == Entry.ItemId; });
			if (Index != INDEX_NONE)
			{
				DCCEquipItem(Index);
			}
		}
		break;
	case EDCCBelt::Throw:
		AttemptThrow();
		break;
	case EDCCBelt::Fly:
		if (HasAuthority())
		{
			Server_SetGearFlying_Implementation(!bGearFlying);
		}
		else
		{
			Server_SetGearFlying(!bGearFlying);
		}
		if (!bGearFlying)
		{
			ShowLocalNotice(NSLOCTEXT("DCC", "GearFlyHint", "Flying. Space to rise, Ctrl to sink. Press the slot again to float down."));
		}
		break;
	case EDCCBelt::Stow:
		AttemptStow();
		break;
	default:
		break;
	}
}

void ADCCCharacterBase::Server_UseBeltItem_Implementation(FName ItemId)
{
	if (ItemId.IsNone() || !IsAlive())
	{
		return;
	}
	if (DCCClimbItems::Find(ItemId))
	{
		for (TActorIterator<ADCCArcadeClimb> It(GetWorld()); It; ++It)
		{
			It->UseToolId(this, ItemId);
			break;
		}
	}
	else if (Inventory)
	{
		for (int32 i = 0; i < Inventory->StowedConsumables.Num(); ++i)
		{
			if (Inventory->StowedConsumables[i].ItemId == ItemId)
			{
				Server_ConsumeStowedDrink_Implementation(i);
				break;
			}
		}
	}
	// A quick slot whose item has run out empties again for the next useful thing picked up.
	for (FName& Slot : QuickSlots)
	{
		if (Slot == ItemId && QuickItemCount(ItemId) <= 0)
		{
			Slot = NAME_None;
		}
	}
}

void ADCCCharacterBase::AddScreenShake(float Strength, float Seconds)
{
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	if (Now >= ShakeUntil || Strength >= ShakeStrength)
	{
		ShakeStarted = Now;
		ShakeStrength = Strength;
	}
	ShakeUntil = FMath::Max(ShakeUntil, Now + Seconds);
}

void ADCCCharacterBase::TickScreenShake()
{
	AController* PC = IsLocallyControlled() ? GetController() : nullptr;
	if (!PC || (ShakeApplied.IsNearlyZero() && GetWorld()->GetTimeSeconds() >= ShakeUntil))
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	FRotator Want = FRotator::ZeroRotator;
	if (Now < ShakeUntil)
	{
		const float Fade = static_cast<float>((ShakeUntil - Now) / FMath::Max(0.05, ShakeUntil - ShakeStarted));
		const float T = static_cast<float>(Now);
		Want.Pitch = ShakeStrength * Fade * (FMath::Sin(T * 37.0f) + 0.5f * FMath::Sin(T * 71.0f));
		Want.Yaw = ShakeStrength * Fade * 0.7f * (FMath::Sin(T * 29.0f + 1.7f) + 0.5f * FMath::Sin(T * 83.0f));
	}
	// Apply only the change since last frame, so the wobble never drifts the view.
	PC->SetControlRotation(PC->GetControlRotation() + (Want - ShakeApplied));
	ShakeApplied = Want;
}

void ADCCCharacterBase::TickClimbTilt(float DeltaSeconds)
{
	USkeletalMeshComponent* Body = GetMesh();
	if (!Body)
	{
		return;
	}
	if (!bBaseMeshRelativeSet)
	{
		BaseMeshRelative = Body->GetRelativeTransform();
		bBaseMeshRelativeSet = true;
	}

	// Crawling over a ledge: the body's head-to-toe axis follows the path, belly to
	// the rock - out along the underside, round the lip, flat over the top. Capped
	// at 80 degrees so it never quite lies flat on its back.
	// A crawl only advances while on the wall (TickClimbMovementCosmetic). If the climb ended any other way mid-crawl
	// (stamina, a hit, letting go at an opening, the host's sync), bCrawling stayed set and the body stayed on its side for
	// good (2026-12-04: Vaughn, "completely sideways"). Off the wall, there is no crawl.
	if (bCrawling && !ActiveClimbPoint)
	{
		bCrawling = false;
		bCrawlKeepsGrip = false;
		CrawlDirection = FVector::ZeroVector;
	}
	FQuat Target = FQuat::Identity;
	if (bCrawling && !CrawlDirection.IsNearlyZero())
	{
		const FVector Up(0, 0, 1);
		const float Angle = FMath::Min(FMath::Acos(FMath::Clamp(FVector::DotProduct(Up, CrawlDirection), -1.0f, 1.0f)), FMath::DegreesToRadians(80.0f));
		const FVector Axis = FVector::CrossProduct(Up, CrawlDirection).GetSafeNormal();
		if (!Axis.IsNearlyZero())
		{
			Target = FQuat(Axis, Angle);
		}
	}
	else if (!bCrawling)
	{
		CrawlDirection = FVector::ZeroVector;
	}
	ClimbTilt = FQuat::Slerp(ClimbTilt, Target, FMath::Clamp(DeltaSeconds * 9.0f, 0.0f, 1.0f));

	if (ClimbTilt.Equals(FQuat::Identity, 0.0005f) && Target.Equals(FQuat::Identity))
	{
		if (!Body->GetRelativeTransform().Equals(BaseMeshRelative, 0.01f))
		{
			Body->SetRelativeLocationAndRotation(BaseMeshRelative.GetLocation(), BaseMeshRelative.GetRotation());
		}
		return;
	}
	// The tilt is in world space, about the capsule's centre; turn it into the
	// actor's own frame and apply it to the mesh's resting offset.
	const FQuat Actor = GetActorQuat();
	const FQuat Local = Actor.Inverse() * ClimbTilt * Actor;
	Body->SetRelativeLocationAndRotation(Local.RotateVector(BaseMeshRelative.GetLocation()), Local * BaseMeshRelative.GetRotation());
}

void ADCCCharacterBase::Tick(float DeltaSeconds)
{
	// The worn boombox plays this PC's song (local player only; throttled inside). Not on the wallet's tick: that one
	// switches itself off when it has nothing to draw.
	if (Wallet && IsLocallyControlled() && IsPlayerControlled())
	{
		DCCBoombox::TickWorn(this);
	}
	// Movement correction runs inside the super tick. A guest who is already on
	// the wall has to be hands-off before that, or the host yanks them down.
	if (HasAuthority() && !IsLocallyControlled() && IsClimbing())
	{
		if (UCharacterMovementComponent* Move = GetCharacterMovement())
		{
			Move->bIgnoreClientMovementErrorChecksAndCorrection = true;
		}
	}

	Super::Tick(DeltaSeconds);

	TickBurning(DeltaSeconds);
	if (Stats && HasAuthority())
	{
		Stats->TickStatus();
	}
	UpdateStatusFx();
	TickCrouchAndSlide();
	TickSlide(DeltaSeconds);

	// This player's choice of bubble and move for each moment goes to the host once (SETTINGS tab sends changes).
	if (!bReactionChoicesSent && IsLocallyControlled() && IsPlayerControlled())
	{
		bReactionChoicesSent = true;
		Server_SetReactionChoices(DCCReactions::LoadChoices());
	}

	// Summoned allies live in memory on the host. Each new game has to stand them up again.
	if (HasAuthority() && IsPlayerControlled())
	{
		static double NextBringAllies = 0.0;
		const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
		if (Now >= NextBringAllies)
		{
			NextBringAllies = Now + 0.5;
			DCCSummons::BringAlong(GetWorld());
		}
	}
	if (HasAuthority() && Stats && IsPlayerControlled())
	{
		if (!bOutOfBreath && Stats->CurrentStamina <= 0.5f)
		{
			bOutOfBreath = true;
			ReactTo(DCCReactions::MomentHurt);
		}
		else if (bOutOfBreath && Stats->CurrentStamina > Stats->MaxStamina * 0.3f)
		{
			bOutOfBreath = false;
		}
	}

	TickHoldToClimb(DeltaSeconds);
	if (bBodyCamZoomed && (!bRecordingFootage || !IsAlive()))
	{
		RestoreBodyCamZoom();
	}
	TickFacingCamera(DeltaSeconds);
	TickClimbCamera(DeltaSeconds);
	TickAim(DeltaSeconds);
	TickSwingNudge();
	TickViewShake(DeltaSeconds);
	TickClimbTilt(DeltaSeconds);
	TickClimbAnimRate(DeltaSeconds);

	// On the wall the climber is in flying mode, whose default top speed (6 m/s) made A/D a free float
	// sideways (Zoe, 2026-11-14). Sideways is ~70% of the climb speed, and stops when you let go.
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		if (IsClimbing() && !bCrawling)
		{
			Move->MaxFlySpeed = FMath::Max(25.0f, GetClimbSpeedNow() * 0.7f);
			Move->BrakingDecelerationFlying = 2400.0f;
			bClimbFlyTuned = true;
		}
		else if (bClimbFlyTuned)
		{
			const UCharacterMovementComponent* Defaults = GetDefault<UCharacterMovementComponent>();
			Move->MaxFlySpeed = Defaults->MaxFlySpeed;
			Move->BrakingDecelerationFlying = Defaults->BrakingDecelerationFlying;
			bClimbFlyTuned = false;
		}
	}
	TickScreenShake();

	// Fall damage: the highest point of the current fall, server-side. Anything
	// but falling (walking, climbing, swimming, riding) resets it to where we are.
	if (HasAuthority())
	{
		const UCharacterMovementComponent* Movement = GetCharacterMovement();
		const float Z = GetActorLocation().Z;
		FallPeakZ = Movement && Movement->IsFalling() ? FMath::Max(FallPeakZ, Z) : Z;
		TickAutoPotions();
	}

	// Worn ticket-booth gear that has to do something every frame: the hobby jetpack,
	// and the miner's lamp. The plates, the cape, the pack and the auras are read
	// where the hit, the fall, the climb and the walk speed already live.
	if (Wallet)
	{
		struct FWornTick
		{
			float Fuel = 1.8f;
			bool bWasDown = false;
			TWeakObjectPtr<USpotLightComponent> Lamp;
		};
		static TMap<TWeakObjectPtr<ADCCCharacterBase>, FWornTick> Worn;
		FWornTick& State = Worn.FindOrAdd(this);

		const bool bLamp = Wallet->WornIn(DCCCosmetics::Head) == FName(TEXT("MinersHelmet"));
		if (bLamp && !State.Lamp.IsValid())
		{
			USpotLightComponent* Light = NewObject<USpotLightComponent>(this);
			Light->SetupAttachment(GetRootComponent());
			Light->SetRelativeLocation(FVector(28.0f, 0.0f, 72.0f));
			Light->SetRelativeRotation(FRotator(-8.0f, 0.0f, 0.0f));
			Light->SetIntensity(14000.0f);
			Light->SetAttenuationRadius(2400.0f);
			Light->SetInnerConeAngle(16.0f);
			Light->SetOuterConeAngle(36.0f);
			Light->SetLightColor(FLinearColor(1.0f, 0.93f, 0.78f));
			Light->SetCastShadows(false);
			Light->RegisterComponent();
			State.Lamp = Light;
		}
		else if (!bLamp && State.Lamp.IsValid())
		{
			State.Lamp->DestroyComponent();
			State.Lamp = nullptr;
		}

		const bool bJet = Wallet->WornIn(DCCCosmetics::Back) == FName(TEXT("HobbyJetpack"));
		UCharacterMovementComponent* Move = GetCharacterMovement();
		// The owner's machine flies the jetpack, and the host takes its word for where they are while airborne
		// (2026-11-22: a guest "wasn't able to ascend quickly with the jetpack"). The host used to push its own
		// thrust from bPressedJump, which a host only holds for a moment per move, so it kept correcting the guest
		// back down. The Integrity speed check still watches how far a guest moves.
		const bool bDrive = bJet && Move && !IsClimbing() && IsLocallyControlled();
		const APlayerController* PC = (bDrive && IsLocallyControlled()) ? Cast<APlayerController>(GetController()) : nullptr;
		// bPressedJump is what the server actually has for a remote jumper. The key is what the owner has.
		const bool bDown = bPressedJump || (PC && PC->IsInputKeyDown(EKeys::SpaceBar));
		if (bDrive && Move->IsMovingOnGround())
		{
			State.Fuel = FMath::Min(1.8f, State.Fuel + DeltaSeconds * 0.45f);
		}
		if (bDrive && bDown && State.Fuel > 0.0f)
		{
			State.Fuel = FMath::Max(0.0f, State.Fuel - DeltaSeconds);
			if (Move->IsMovingOnGround())
			{
				if (!State.bWasDown)
				{
					LaunchCharacter(FVector(0.0f, 0.0f, 520.0f), false, true);
				}
			}
			else
			{
				Move->Velocity.Z = FMath::Max(Move->Velocity.Z, 360.0f);
			}
		}
		State.bWasDown = bDown;
	}

	TickGearFlight(DeltaSeconds);

	// A guest's climb, ledge crawl, or jetpack flight: the host stops correcting their machine. Climbing moves the
	// body by hand on both machines at the same speed, and the corrections in between were the "bounce up and down
	// in place" (2026-11-22). The jetpack goes further and takes the guest's position as given while airborne.
	if (HasAuthority() && !IsLocallyControlled())
	{
		if (UCharacterMovementComponent* Move = GetCharacterMovement())
		{
			const bool bJetFlying = Wallet && Wallet->WornIn(DCCCosmetics::Back) == FName(TEXT("HobbyJetpack")) && Move->IsFalling();
			const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
			// Climbing used to stop correcting the guest without ever taking their position, so the host's copy could sit
			// at the bottom of the wall; the moment the climb ended, corrections came back and pulled them down to it
			// (2026-12-04). Now the host takes the guest's word while they climb and for a second after, except just after
			// the host itself has moved them (NoteHostMoved), when it holds its own spot until their machine has it too.
			if (IsClimbing() || bCrawling || bJetFlying || bGearFlying || bGearGliding)
			{
				LooseUntil = Now + 1.0;
			}
			const bool bHandsOff = Now < LooseUntil && Now >= HostMovedUntil;
			Move->bIgnoreClientMovementErrorChecksAndCorrection = bHandsOff;
			Move->bServerAcceptClientAuthoritativePosition = bHandsOff;
		}
	}

	// Safety net for Selfie Mode's own exit chain - see
	// SelfieModeEnteredRealTimeSeconds's comment for why this is necessary and
	// why it deliberately uses real time rather than another SetTimer call.
	if (bInSelfieMode && SelfieModeEnteredRealTimeSeconds >= 0.0 && GetWorld()
		&& GetWorld()->GetRealTimeSeconds() - SelfieModeEnteredRealTimeSeconds > SelfieMaxRealSeconds)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: Selfie Mode force-released after exceeding its %.1fs real-time ceiling - its normal exit timers likely stalled (e.g. combat pause slowing world time)."),
			*GetName(), SelfieMaxRealSeconds);

		GetWorldTimerManager().ClearTimer(SelfieShutterTimer);
		GetWorldTimerManager().ClearTimer(SelfieExitTimer);
		ExitSelfieMode();
	}

	// EnterSelfieMode already refuses to START a pose near a hostile, but that
	// only ever covered the moment of pressing C - it does nothing about a
	// hostile that closes in (or spawns) WHILE already posing, or a character
	// that somehow ends up in Selfie Mode with one already nearby. Zoe's own
	// report (2026-08-29): "spawned in in selfie mode and can't get out" with
	// enemies nearby - this is the other of the two hardening options this
	// project's own 2026-08-28 entry flagged and never built: proactively
	// throw the camera back rather than only bounding how long a stuck one
	// can last. ExitSelfieMode itself has no hostile gate and never has -
	// exiting is and must stay unconditional - this just calls it proactively
	// instead of waiting for the player to notice and press Esc.
	if (bInSelfieMode && HasNearbyLivingHostile(SelfieHostileRefuseRadius))
	{
		ShowLocalNotice(NSLOCTEXT("DCC", "SelfieInterrupted", "Something's coming - selfie cut short."));

		GetWorldTimerManager().ClearTimer(SelfieShutterTimer);
		GetWorldTimerManager().ClearTimer(SelfieExitTimer);
		ExitSelfieMode();
	}

	// Runs on every machine: locomotion is cosmetic and each client should pick
	// its clip from the movement it can already see, rather than replicating a
	// state that velocity already implies.
	UpdateLocomotionAnimation();

	DCCFootsteps::Tick(this, DeltaSeconds); // a quiet step every stride, every game (2026-11-23)

	// A guest's game tells the host what its screen shows (DCCIntegrity). The host checks it against the books.
	if (GetNetMode() == NM_Client && IsLocallyControlled())
	{
		IntegrityReportIn -= DeltaSeconds;
		if (IntegrityReportIn <= 0.0f)
		{
			IntegrityReportIn = 5.0f;
			TArray<int32> Seen;
			DCCIntegrity::BuildReport(this, Seen);
			Server_IntegrityReport(Seen);
		}
	}

	// Stamina is mechanical, so only the server spends it. Clients see the
	// result through the replicated value.
	if (HasAuthority())
	{
		TickStamina(DeltaSeconds);

		if (Stats)
		{
			Stats->TickRegeneration(DeltaSeconds);
		}
	}
	else if (IsClimbing() && IsLocallyControlled())
	{
		// Cosmetic-only mirror of TickStamina's climbing math, for the one
		// machine that is neither the server nor a simulated proxy: the
		// climbing player's own client. See TickClimbMovementCosmetic's
		// comment for why this is necessary at all.
		TickClimbMovementCosmetic(DeltaSeconds);
	}

	// The nameplate is billboarded here rather than through a rotating component,
	// because it only ever needs to face whoever is looking at this machine - the
	// server's idea of "towards the camera" is meaningless.
	//
	// GetFirstLocalPlayerController, not GetFirstPlayerController: the latter
	// returns the HOST on a listen server, so every remote client's nameplates
	// would turn to face the host's camera instead of their own.
	if (Nameplate && Nameplate->IsVisible())
	{
		if (const APlayerController* PC = GEngine ? GEngine->GetFirstLocalPlayerController(GetWorld()) : nullptr)
		{
			FVector ViewLocation;
			FRotator ViewRotation;
			PC->GetPlayerViewPoint(ViewLocation, ViewRotation);

			// Forward must point AT the viewer, not away from them - a
			// TextRenderComponent draws on its front face only, so getting this
			// subtraction backwards shows the reverse of the quad, which reads as
			// mirrored text rather than as simply-not-facing-you.
			Nameplate->SetWorldRotation((ViewLocation - Nameplate->GetComponentLocation()).Rotation());
		}
	}
}

void ADCCCharacterBase::PlayClimbAnimation(float DurationSeconds)
{
	PlayOneShotAnimation(ClimbAnimation, DurationSeconds);
}

void ADCCCharacterBase::Multicast_PlayEnterVehicleAnimation_Implementation()
{
	PlayOneShotAnimation(EnterVehicleAnimation);
}

void ADCCCharacterBase::Multicast_PlayEmote_Implementation()
{
	PlayEmote();

	ADCCGameState::Log(this, EDCCLogCategory::Combat, FText::Format(
		NSLOCTEXT("DCC", "LogEmote", "{0} plays to the cameras. Chat approves."),
		FText::FromString(GetName())));
}

namespace DCCShotSound { const TArray<int16>& Pcm(); } // a gunshot made in code, defined below

void ADCCCharacterBase::Multicast_PlayAttack_Implementation(ADCCCharacterBase* Target, bool bHit)
{
	PlayAttackVisuals(Target, bHit, false);
}

void ADCCCharacterBase::Multicast_PlayPowerAttack_Implementation(ADCCCharacterBase* Target, bool bHit)
{
	PlayAttackVisuals(Target, bHit, true);
}

float ADCCCharacterBase::SwingImpactDelay(bool bCharged) const
{
	const DCCAttackStyle::EStyle Style = DCCAttackStyle::FromId(Equipment ? Equipment->GetEquippedId(EDCCEquipmentSlot::MainHand) : NAME_None);
	if (bCharged)
	{
		return DCCAttackStyle::ImpactDelay(DCCAttackStyle::ChargedTiming(), IsPlayerControlled() ? 1.25f : 1.0f);
	}
	return DCCAttackStyle::ImpactDelay(DCCAttackStyle::Timing(Style), DCCAttackStyle::PlayRate(Style, IsPlayerControlled()));
}

void ADCCCharacterBase::PlayAttackVisuals(ADCCCharacterBase* Target, bool bHit, bool bCharged)
{
	// Runs on every machine, which is what finally makes swings visible: the
	// attack itself resolves server-side, but the clip has to play locally.
	const FName Held = Equipment ? Equipment->GetEquippedId(EDCCEquipmentSlot::MainHand) : NAME_None;
	const DCCAttackStyle::EStyle Style = DCCAttackStyle::FromId(Held);
	FString Path;
	float Rate = 1.0f;
	bool bBorrowed = false;
	DCCAttackStyle::ClipFor(Style, Path, Rate, bBorrowed);
	DCCAttackStyle::FSwingTiming Swing = DCCAttackStyle::Timing(Style);
	Rate = DCCAttackStyle::PlayRate(Style, IsPlayerControlled()); // a player's swing plays faster (2026-11-30)
	if (bCharged)
	{
		Path = DCCAttackStyle::ChargedClipPath();
		Swing = DCCAttackStyle::ChargedTiming();
		Rate = IsPlayerControlled() ? 1.25f : 1.0f;
	}
	UAnimationAsset* Clip = LoadObject<UAnimationAsset>(nullptr, *Path);
	UE_LOG(LogTemp, Log, TEXT("[DCC Style] %s  %s  clip %s  rate %.2f  lands in %.2f s%s"),
		*GetName(), DCCAttackStyle::Name(Style), *FPaths::GetBaseFilename(Path), Rate, DCCAttackStyle::ImpactDelay(Swing, Rate),
		bCharged ? TEXT("  POWER") : TEXT(""));
	if (Clip && CanPlayOnThisSkeleton(Clip))
	{
		// Played from just before the strike to just after it: the long clips carried a second of standing first.
		float Length = 0.6f;
		if (const UAnimSequenceBase* Sequence = Cast<UAnimSequenceBase>(Clip))
		{
			Length = FMath::Max(0.05f, Sequence->GetPlayLength());
		}
		PlayOneShotAnimation(Clip, Rate > 0.0f ? Length / Rate : Length);
		if (USkeletalMeshComponent* Body = GetMesh(); Body && GetWorld() && Swing.End > Swing.Start)
		{
			Body->SetPosition(FMath::Min(Swing.Start, Length), false);
			OneShotAnimationUntil = GetWorld()->GetTimeSeconds() + (FMath::Min(Swing.End, Length) - Swing.Start) / FMath::Max(Rate, 0.05f);
		}
	}
	else
	{
		PlayOneShotAnimation(AttackAnimation);
	}
	PlayCharacterSound(AttackSound);
	OnAttackVisual();
	// What every machine sees and hears of a strike (2026-11-30, Zoe: "they were doing animations and damage but I couldn't
	// see any of it ... weapons like guns need sounds"): a gun flashes at the hand and bangs; a hit throws sparks where it lands.
	// The sparks wait for the blow to land (2026-12-06), the same wait the damage has on the server.
	const float ImpactIn = DCCAttackStyle::ImpactDelay(Swing, Rate);
	if (GetNetMode() != NM_DedicatedServer && GetWorld())
	{
		const bool bGun = Equipment && Equipment->GetAttackRangeOverride() > 0.0f;
		const FVector Hand = GetMesh() && GetMesh()->DoesSocketExist(TEXT("hand_rSocket")) ? GetMesh()->GetSocketLocation(TEXT("hand_rSocket")) : GetActorLocation() + GetActorForwardVector() * 60.0f + FVector(0, 0, 40);
		if (bGun)
		{
			if (UNiagaraSystem* Flash = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/NiagaraExamples/FX_Weapons/MuzzleFlashes/NS_MuzzleFlash.NS_MuzzleFlash")))
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Flash, Hand, GetActorRotation());
			}
			static USoundAttenuation* Far = DCCSynth::Falloff(600.0f, 6000.0f);
			const FVector Where = Hand;
			DCCSynth::PlayPcm(GetWorld(), DCCShotSound::Pcm(), 22050, IsLocallyControlled() ? nullptr : &Where, IsLocallyControlled() ? 0.55f : 0.8f, FMath::FRandRange(0.92f, 1.08f), IsLocallyControlled() ? nullptr : Far);
		}
		if (bHit && Target)
		{
			TWeakObjectPtr<ADCCCharacterBase> WeakSelf(this);
			TWeakObjectPtr<ADCCCharacterBase> WeakTarget(Target);
			auto Sparks = [WeakSelf, WeakTarget, bGun, bCharged]()
			{
				ADCCCharacterBase* From = WeakSelf.Get();
				ADCCCharacterBase* To = WeakTarget.Get();
				if (!From || !To)
				{
					return;
				}
				const FVector Chest = To->GetActorLocation() + FVector(0, 0, 40);
				const TCHAR* SparkPath = bGun ? TEXT("/Game/NiagaraExamples/FX_Weapons/Impacts/NS_Impact_Metal.NS_Impact_Metal")
					: TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1.NS_Free_Magic_Hit1");
				if (UNiagaraSystem* Spark = LoadObject<UNiagaraSystem>(nullptr, SparkPath))
				{
					UNiagaraFunctionLibrary::SpawnSystemAtLocation(From, Spark, Chest, (From->GetActorLocation() - Chest).Rotation(),
						FVector(bGun ? 1.0f : bCharged ? 1.4f : 0.8f));
				}
			};
			if (ImpactIn > 0.02f)
			{
				FTimerHandle SparkTimer;
				GetWorld()->GetTimerManager().SetTimer(SparkTimer, FTimerDelegate::CreateLambda(Sparks), ImpactIn, false);
			}
			else
			{
				Sparks();
			}
		}
	}
	ADCCArcadeArena::NoteAttack(this, Target, bHit);

	BP_OnAttackPerformed(Target, bHit);
}

void ADCCCharacterBase::PlayCharacterSound(USoundBase* Sound) const
{
	// Located at the character rather than 2D, so a fight across the room sounds
	// like it is across the room - which is most of what audio buys a party that
	// cannot see each other constantly.
	if (Sound && GetWorld())
	{
		// With a falloff (2026-12-07, Zoe: during the boss fight "you do constantly hear the sound of hits being landed"):
		// without one, a sound asset that has no attenuation of its own plays at full volume across the whole map.
		static USoundAttenuation* Near = DCCSynth::Falloff(400.0f, 2800.0f);
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation(), FRotator::ZeroRotator, 1.0f, 1.0f, 0.0f, Near);
		ADCCArcadeArena::NoteWorldSound(this, Sound, GetActorLocation()); // Dead Air's reel keeps it
	}
}

void ADCCCharacterBase::Multicast_PlayCast_Implementation(float HoldSeconds, FName SkillId)
{
	OnCastFx(HoldSeconds, SkillId);
	// Each spell family has its own move (2026-11-22): a slam, a throw, a call, a dance. About a second, whatever the clip.
	if (const TCHAR* Own = ADCCSpellFx::CastClipFor(SkillId))
	{
		UAnimationAsset* Clip = LoadObject<UAnimationAsset>(nullptr, *FString::Printf(TEXT("/Game/DCC/Characters/Shared/AnimsFixed/%s.%s"), Own, Own));
		if (Clip && CanPlayOnThisSkeleton(Clip))
		{
			PlayOneShotAnimation(Clip, FMath::Max(HoldSeconds, 1.0f));
			PlayCharacterSound(CastSound);
			return;
		}
	}
	UAnimationAsset* Clip = DCCAttackStyle::CastClip();
	if (Clip && CanPlayOnThisSkeleton(Clip))
	{
		PlayOneShotAnimation(Clip, HoldSeconds);
	}
	else
	{
		PlayOneShotAnimation(CastAnimation, HoldSeconds);
	}
	PlayCharacterSound(CastSound);
}

void ADCCCharacterBase::Multicast_PlayHitReaction_Implementation(EDCCDamageType DamageType)
{
	// The stutter: this character alone runs at near-zero time for a beat (its animation and its movement, so the
	// shove waits too), then everything resumes. The timer is on world time, which this actor's dilation does not
	// slow, so it always comes back.
	if (HitStutterSeconds > 0.0f && GetWorld())
	{
		CustomTimeDilation = 0.03f;
		GetWorldTimerManager().SetTimer(HitStutterTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { CustomTimeDilation = 1.0f; }),
			HitStutterSeconds, false);
	}

	// Squeezed into HitReactionSeconds. PlayOneShotAnimation already stretches or
	// compresses a clip to fill a window, which is what makes a borrowed gesture
	// usable as a flinch until a real reaction clip exists.
	UAnimationAsset* Clip = DCCAttackStyle::HitClip();
	if (Clip && CanPlayOnThisSkeleton(Clip))
	{
		PlayOneShotAnimation(Clip, HitReactionSeconds);
	}
	else
	{
		PlayOneShotAnimation(HitReactionAnimation, HitReactionSeconds);
	}

	// A small one-shot. Nothing past about 25 m, and it is switched off quickly so a looping impact cannot linger.
	if (UWorld* World = GetWorld())
	{
		if (World->GetNetMode() != NM_DedicatedServer)
		{
			if (UNiagaraSystem* Puff = LoadObject<UNiagaraSystem>(nullptr, DCCSpellBook::HitPuffPath(DamageType)))
			{
				const float Scale = DamageType == EDCCDamageType::Piercing ? 0.40f : 0.32f;
				DCCSpellBook::SpawnPuff(this, Puff, GetActorLocation() + FVector(0.0f, 0.0f, 70.0f), Scale, 0.75f, 2500.0f);
			}
		}
	}
}

void ADCCCharacterBase::ReactToHitFrom(const FVector& ImpactSource, EDCCDamageType DamageType)
{
	UWorld* World = GetWorld();
	if (!HasAuthority() || !World || !IsAlive() || bIsDowned)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();
	if (Now - LastHitReactionTime < HitReactionCooldown)
	{
		return;
	}
	LastHitReactionTime = Now;

	if (HitStaggerStrength > 0.0f)
	{
		FVector Away = GetActorLocation() - ImpactSource;
		Away.Z = 0.0f;

		// Falls back to straight backwards when the two are stacked exactly, which
		// happens more often than it sounds - melee closes to touching distance.
		if (!Away.Normalize())
		{
			Away = -GetActorForwardVector();
		}

		// A small upward component so the shove reads as a jolt rather than as
		// sliding. bXYOverride false so it adds to existing motion instead of
		// replacing it, which would stop a charging enemy dead.
		LaunchCharacter(Away * HitStaggerStrength + FVector(0.0f, 0.0f, 90.0f), false, false);
	}

	Multicast_PlayHitReaction(DamageType);
}

void ADCCCharacterBase::ApplyCollapsedBody()
{
	// The nameplate outlives the character otherwise, hanging in the air over a
	// ragdoll and still cheerfully reading "ALLY".
	if (Nameplate)
	{
		Nameplate->SetVisibility(false);
	}

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}

	// Collapsing mid-cast would otherwise leave the timer to fire on a body and
	// clear a flag nothing reads again.
	GetWorldTimerManager().ClearTimer(CastLockTimer);
	bIsCasting = false;

	// Ragdoll rather than a death animation. None of the imported characters ship
	// one, and physics gives a different fall every time - which reads better
	// than the same canned collapse on every mob in the room. Every skeletal mesh
	// already has a physics asset from import, so this costs nothing extra.
	if (bUseRagdollOnDeath)
	{
		if (USkeletalMeshComponent* MeshComponent = GetMesh())
		{
			MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			MeshComponent->SetCollisionObjectType(ECC_PhysicsBody);
			MeshComponent->SetCollisionResponseToAllChannels(ECR_Block);
			MeshComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

			MeshComponent->SetAllBodiesSimulatePhysics(true);
			MeshComponent->SetSimulatePhysics(true);
			MeshComponent->WakeAllRigidBodies();
		}
	}
	else if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		// No physics at all, rather than a tamed-down version of it - a bad
		// Physics Asset does not get better by simulating it gently. The mesh
		// freezes exactly where it stood, still blocking Visibility (so
		// FindLootTargetUnderCursor still finds it) but never ECC_PhysicsBody,
		// so nothing here can ever fight a constraint again.
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		MeshComponent->SetCollisionObjectType(ECC_WorldStatic);
		MeshComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
		MeshComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

		if (UNiagaraSystem* DissolveSystem = DeathDissolveEffect.LoadSynchronous())
		{
			DCCSpellBook::SpawnPuff(this, DissolveSystem, GetActorLocation() + FVector(0.0f, 0.0f, 40.0f), 0.45f, 1.2f, 2500.0f);
		}
	}
}

void ADCCCharacterBase::RestoreStandingBody()
{
	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		// Stop the simulation before reattaching - a body still solving physics
		// fights the attachment and snaps back to wherever it had drifted.
		MeshComponent->SetSimulatePhysics(false);
		MeshComponent->SetAllBodiesSimulatePhysics(false);

		MeshComponent->AttachToComponent(
			GetCapsuleComponent(), FAttachmentTransformRules::KeepRelativeTransform);

		// Captured at BeginPlay, before anything could ragdoll. Without it the
		// mesh reattaches at wherever physics left it, which is usually the floor.
		MeshComponent->SetRelativeTransform(MeshRestTransform);

		MeshComponent->SetCollisionObjectType(ECC_Pawn);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		MeshComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	}

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->SetMovementMode(MOVE_Walking);
	}

	if (Nameplate)
	{
		Nameplate->SetVisibility(true);
		RefreshNameplate(); // your own goes back to hidden (or to your place in line)
	}
}

void ADCCCharacterBase::HandleDied(UDCCStatsComponent* InStats)
{
	// OnDied can arrive more than once across authority and replication paths;
	// the visual teardown must only happen the first time.
	if (bHasDied || bIsDowned)
	{
		return;
	}

	// Dying (or going down) breaks a curse: cursed gear falls back into the bag (2026-12-07, Zoe).
	if (HasAuthority() && Equipment && Equipment->LiftCurses() > 0 && Wallet && IsPlayerControlled())
	{
		Wallet->Tell(TEXT("The curse lets go of you. The cursed piece is back in your bag."));
	}

	// A crawler at zero goes DOWN, not out - the party gets a window to reach
	// them. Mobs skip straight to dead, because a Debt Eater that gets back up
	// is not a story beat.
	if (IsCrawler() && bCanBeDowned)
	{
		ReactTo(DCCReactions::MomentDowned, false);
		bIsDowned = true;
		DeathSaveSuccesses = 0;
		DeathSaveFailures = 0;
		bBleedingOutFast = false;
		ApplyCollapsedBody();
		PlayCharacterSound(DownedSound);

		if (HasAuthority())
		{
			DCCAudience::Moment(this, this, DCCAudience::EMoment::Downed);
			GetWorldTimerManager().SetTimer(
				DeathSaveTimer, this, &ADCCCharacterBase::RollDeathSave, DeathSaveIntervalSeconds, /*bLoop=*/true);

			ADCCGameState::Log(this, EDCCLogCategory::Death, FText::Format(
				NSLOCTEXT("DCC", "LogCrawlerDowned",
					"{0} is down and rolling death saves. Somebody nearby could still change the outcome."),
				DisplayName.IsEmpty() ? FText::FromString(GetActorNameOrLabel()) : DisplayName));
		}

		BP_OnDied();
		return;
	}

	FinishDying();
}

void ADCCCharacterBase::RollDeathSave()
{
	if (!HasAuthority() || !bIsDowned || bHasDied)
	{
		return;
	}

	const int32 Roll = FMath::RandRange(1, 20);
	const bool bSuccess = Roll >= DeathSaveDC;
	const FText Name = DisplayName.IsEmpty() ? FText::FromString(GetActorNameOrLabel()) : DisplayName;

	if (bSuccess)
	{
		++DeathSaveSuccesses;

		ADCCGameState::Log(this, EDCCLogCategory::Death, FText::Format(
			NSLOCTEXT("DCC", "LogDeathSaveSuccess", "{0} rolls a {1} on the death save. Success ({2}/{3})."),
			Name, FText::AsNumber(Roll), FText::AsNumber(DeathSaveSuccesses), FText::AsNumber(DeathSavesToStabilize)));
	}
	else
	{
		++DeathSaveFailures;

		ADCCGameState::Log(this, EDCCLogCategory::Death, FText::Format(
			NSLOCTEXT("DCC", "LogDeathSaveFailure", "{0} rolls a {1} on the death save. Failure ({2}/{3})."),
			Name, FText::AsNumber(Roll), FText::AsNumber(DeathSaveFailures), FText::AsNumber(DeathSavesToExpire)));
	}

	// Checked in this order so a roll that happens to complete both counts in
	// one pass - impossible under normal play since one side is cleared
	// whenever bIsDowned flips false, but a designer-edited
	// DeathSavesToStabilize/ToExpire pair could overlap, and stabilising is the
	// friendlier outcome to prefer if it ever does.
	if (DeathSaveSuccesses >= DeathSavesToStabilize)
	{
		StabilizeAtOneHitPoint();
		return;
	}

	if (DeathSaveFailures >= DeathSavesToExpire)
	{
		// On the tale floor the System rewrites the ending (a narrator save) or,
		// once those are spent, sends the crawler home. Nobody dies for good there.
		if (ADCCTaleFloor::InterceptDeath(this))
		{
			return;
		}

		GetWorldTimerManager().ClearTimer(DeathSaveTimer);
		bIsDowned = false;
		FinishDying();
	}
}

void ADCCCharacterBase::Server_BleedOut_Implementation()
{
	if (!HasAuthority() || !bIsDowned || bHasDied)
	{
		return;
	}

	// 2026-11-22 (Zoe: "he would just respawn a few seconds later rather than doing his death checks"): bleeding out
	// early used to count as three failed saves. It now rolls the saves that are left, back to back, so the dice
	// still decide. Only the wait between rolls is skipped.
	if (bBleedingOutFast)
	{
		return;
	}
	bBleedingOutFast = true;
	UE_LOG(LogTemp, Log, TEXT("[DCC Down] %s chose to roll the death saves now"), *GetName());
	ADCCGameState::Log(this, EDCCLogCategory::Death, FText::Format(
		NSLOCTEXT("DCC", "LogBleedFast", "{0} would rather know now. Rolling the death saves."),
		DisplayName.IsEmpty() ? FText::FromString(GetActorNameOrLabel()) : DisplayName));
	GetWorldTimerManager().SetTimer(DeathSaveTimer, this, &ADCCCharacterBase::RollDeathSave, 0.9f, /*bLoop=*/true, 0.4f);
}

void ADCCCharacterBase::ReleaseClimbIfClimbing()
{
	if (bIsDowned && !bHasDied)
	{
		Server_BleedOut();
		return;
	}
	if (IsClimbing())
	{
		ReleaseClimb();
	}
}

void ADCCCharacterBase::StabilizeAtOneHitPoint()
{
	if (!HasAuthority() || !bIsDowned || bHasDied || !Stats)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(DeathSaveTimer);

	bIsDowned = false;
	RestoreStandingBody();
	PlayCharacterSound(ReviveSound);

	// Exactly one point, always - the roll bought a second chance, not a good one.
	Stats->RaiseFromDown(1);

	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
		NSLOCTEXT("DCC", "LogStabilize",
			"{0} stabilises without any help at all. One hit point, and a story for later."),
		DisplayName.IsEmpty() ? FText::FromString(GetActorNameOrLabel()) : DisplayName));
}

void ADCCCharacterBase::FinishDying()
{
	if (bHasDied)
	{
		return;
	}
	bHasDied = true;

	GetWorldTimerManager().ClearTimer(DeathSaveTimer);

	// Safe to call twice - a bled-out crawler already collapsed when it went
	// down, and every step in here is idempotent.
	ApplyCollapsedBody();
	PlayCharacterSound(DeathSound);

	if (HasAuthority() && bDumpedBody)
	{
		DetachFromControllerPendingDestroy(); // a body dumped from a bag: no roll, no announcement, no death counted
	}
	else if (HasAuthority())
	{
		// Rolled here rather than spawned here. The result is fixed at the moment
		// of death so two players racing to the same corpse cannot re-roll it.
		RollLootOntoBody();

		// A crawler going down is a bigger beat than a mob dying, and the tone
		// bible is explicit that the AI gets more corporate rather than warmer
		// when something actually matters.
		ADCCGameState::Log(this, EDCCLogCategory::Death, IsCrawler()
			? FText::Format(
				NSLOCTEXT("DCC", "LogCrawlerDown", "{0} is down. Our thoughts are with their sponsors."),
				FText::FromString(GetName()))
			: FText::Format(
				NSLOCTEXT("DCC", "LogMobDown", "{0} has been retired."),
				FText::FromString(GetName())));

		UDCCAchievementComponent::RecordFor(this, EDCCAchievementStat::Deaths);

		DetachFromControllerPendingDestroy();

		if (CorpseLifeSpan > 0.0f)
		{
			SetLifeSpan(CorpseLifeSpan);
		}

		if (BodyCollectorClass)
		{
			GetWorldTimerManager().SetTimer(BodyCollectorTimer, this, &ADCCCharacterBase::CheckForBodyCollector, BodyCollectorDelaySeconds, false);
		}
	}

	BP_OnDied();

	OnCharacterDied.Broadcast(this);
}

void ADCCCharacterBase::OnRep_Downed()
{
	// Clients run the same visual collapse the server did, so a downed crawler
	// looks downed on every machine rather than only where they fell.
	if (bIsDowned)
	{
		ApplyCollapsedBody();
	}
	else if (!bHasDied)
	{
		RestoreStandingBody();
	}
}

void ADCCCharacterBase::BeginReviveChannel(ADCCCharacterBase* Target)
{
	if (!HasAuthority() || !Target || !Target->IsDowned())
	{
		return;
	}

	// Rooted for the channel, then they come up. Reusing the cast lock means
	// a rescuer is interruptible exactly like a caster is - taking a hit
	// mid-revive should cost you the attempt. Shared by both a player's own
	// "Help Them Up" and an ally's first-aid AI, so the two mechanics can
	// never quietly drift apart.
	BeginCastLock(ReviveSeconds);

	TWeakObjectPtr<ADCCCharacterBase> WeakTarget(Target);
	TWeakObjectPtr<ADCCCharacterBase> WeakSelf(this);

	// "Assisting..." on every screen (2026-12-08, Zoe): the downed crawler carries who is helping and when they finish.
	const AGameStateBase* RescueGs = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	Target->RescuedBy = this;
	Target->RescueEndsAt = (RescueGs ? RescueGs->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds()) + ReviveSeconds;

	FTimerDelegate Finish;
	Finish.BindLambda([WeakSelf, WeakTarget]()
	{
		if (WeakTarget.IsValid() && WeakTarget->RescuedBy == WeakSelf.Get())
		{
			WeakTarget->RescuedBy = nullptr;
		}
		// Both ends re-checked on completion: the rescuer may have died
		// during the channel, and the target may have bled out or been
		// picked up by somebody faster.
		if (WeakSelf.IsValid() && WeakTarget.IsValid()
			&& WeakSelf->IsAlive() && WeakTarget->IsDowned())
		{
			WeakTarget->Revive(WeakSelf.Get());
		}
	});

	GetWorldTimerManager().SetTimer(ReviveTimer, Finish, ReviveSeconds, false);

	const FText TargetName = Target->DisplayName.IsEmpty()
		? FText::FromString(Target->GetActorNameOrLabel())
		: Target->DisplayName;

	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
		NSLOCTEXT("DCC", "LogReviveStart", "{0} drops to help {1} up."),
		DisplayName.IsEmpty() ? FText::FromString(GetActorNameOrLabel()) : DisplayName, TargetName)); // was always the actor name (2026-12-05)
}

void ADCCCharacterBase::Revive(ADCCCharacterBase* Rescuer)
{
	if (!HasAuthority() || !bIsDowned || bHasDied || !Stats)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(DeathSaveTimer);
	DeathSaveSuccesses = 0;
	DeathSaveFailures = 0;
	RescuedBy = nullptr;

	bIsDowned = false;
	RestoreStandingBody();
	PlayCharacterSound(ReviveSound);
	ReactTo(DCCReactions::MomentRevived, false); // back on their feet
	if (Rescuer && Rescuer != this)
	{
		UDCCAchievementComponent::RecordFor(Rescuer, EDCCAchievementStat::RevivesGiven);
	}

	const int32 Restored = FMath::Max(1,
		FMath::RoundToInt(Stats->MaxHitPoints * ReviveHealthFraction));
	Stats->RaiseFromDown(Restored);

	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
		NSLOCTEXT("DCC", "LogRevive", "{0} gets {1} back on their feet. The audience was hoping for the other thing."),
		Rescuer ? FText::FromString(Rescuer->GetActorNameOrLabel()) : FText::FromString(TEXT("Someone")),
		DisplayName.IsEmpty() ? FText::FromString(GetActorNameOrLabel()) : DisplayName));

	DCCAudience::Moment(this, Rescuer, DCCAudience::EMoment::Revive);
	// Saving somebody is watchable. The producer pays for it.
	if (Rescuer && Rescuer->Favor)
	{
		Rescuer->Favor->AwardFavor(4, EDCCFavorEvent::DirectorCall,
			NSLOCTEXT("DCC", "FavorRevive", "A rescue, live on air."));
	}
}

void ADCCCharacterBase::ReviveQuietly(float HealthFraction)
{
	if (!HasAuthority() || !bIsDowned || bHasDied || !Stats)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(DeathSaveTimer);
	GetWorldTimerManager().ClearTimer(ReviveTimer);
	DeathSaveSuccesses = 0;
	DeathSaveFailures = 0;
	RescuedBy = nullptr;

	bIsDowned = false;
	RestoreStandingBody();
	PlayCharacterSound(ReviveSound);

	Stats->RaiseFromDown(FMath::Max(1, FMath::RoundToInt(Stats->MaxHitPoints * FMath::Clamp(HealthFraction, 0.0f, 1.0f))));
}

FVector ADCCCharacterBase::GetBodyLocation() const
{
	// A ragdoll's bounds follow the pose, wherever physics took it (the knocked marker already draws there).
	const USkeletalMeshComponent* Body = GetMesh();
	if (Body && Body->IsSimulatingPhysics())
	{
		return Body->Bounds.Origin;
	}
	return GetActorLocation();
}

float ADCCCharacterBase::DistanceToBody(const ADCCCharacterBase* Other) const
{
	if (!Other)
	{
		return BIG_NUMBER;
	}
	return FMath::Min(FVector::Dist(GetActorLocation(), Other->GetActorLocation()), FVector::Dist(GetActorLocation(), Other->GetBodyLocation()));
}

ADCCCharacterBase* ADCCCharacterBase::GetRescuer() const
{
	if (!bIsDowned || !RescuedBy || !IsValid(RescuedBy) || !RescuedBy->IsAlive())
	{
		return nullptr;
	}
	// A little past the end, then stale (the server clears it, but replication can be a moment behind).
	const AGameStateBase* Gs = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	const float Now = Gs ? Gs->GetServerWorldTimeSeconds() : (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f);
	return Now <= RescueEndsAt + 0.5f ? RescuedBy.Get() : nullptr;
}

float ADCCCharacterBase::GetRescueFraction() const
{
	const ADCCCharacterBase* Rescuer = GetRescuer();
	if (!Rescuer)
	{
		return 0.0f;
	}
	const AGameStateBase* Gs = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	const float Now = Gs ? Gs->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
	const float Length = FMath::Max(0.1f, Rescuer->ReviveSeconds);
	return FMath::Clamp(1.0f - (RescueEndsAt - Now) / Length, 0.0f, 1.0f);
}

float ADCCCharacterBase::GetTimeUntilNextDeathSave() const
{
	if (!bIsDowned)
	{
		return 0.0f;
	}

	// Only the server runs the timer, so a client asks its own world for the
	// value and gets 0 - the countdown is authoritative and shown to the host.
	// Clients still see the DOWN overlay and the replicated pips, just without
	// a ticking number for "when."
	return GetWorldTimerManager().GetTimerRemaining(DeathSaveTimer);
}

void ADCCCharacterBase::RollLootOntoBody()
{
	PendingLoot.Reset();
	bHasLoot = false;

	if (!HasAuthority() || LootTable.IsEmpty())
	{
		return;
	}

	// Crawlers do not carry a payday, and that covers allies too - IsCrawler()
	// returns bIsAlly on the enemy class, so CJ going down leaves a body rather
	// than a windfall. Looting your own downed friend is a different game.
	if (IsCrawler())
	{
		return;
	}

	DCCLoot::RollLootTable(LootTable, PendingLoot);
	bHasLoot = !PendingLoot.IsEmpty();
}

// -- IDCCLootSource --------------------------------------------------------
// A corpse's half of the interface. RollLootOntoBody above is corpse-specific
// (rolled at death, refuses crawlers) and stays a named function other death
// code calls directly; everything below is the generic contract the loot menu
// actually talks to, and ADCCLootContainer implements the same six calls for
// a chest using its own BeginPlay-rolled contents instead.

FText ADCCCharacterBase::GetLootSourceName() const
{
	return DisplayName.IsEmpty() ? FText::FromString(GetActorNameOrLabel()) : DisplayName;
}

bool ADCCCharacterBase::HasAnyLoot() const
{
	return bHasLoot;
}

const TArray<FDCCRolledLoot>& ADCCCharacterBase::GetPendingLootItems() const
{
	return PendingLoot;
}

FVector ADCCCharacterBase::GetLootOrigin() const
{
	return GetActorLocation();
}

void ADCCCharacterBase::LootOne(int32 Index, ADCCCharacterBase* Looter)
{
	if (!HasAuthority() || !PendingLoot.IsValidIndex(Index))
	{
		return;
	}

	bLootHandled = true;

	DCCLoot::SpawnRolledLoot(GetWorld(), PendingLoot[Index], GetLootOrigin(), Looter);
	PendingLoot.RemoveAt(Index);
	bHasLoot = !PendingLoot.IsEmpty();

	// Same cleanup as a full LootAll, once there is nothing left either way.
	if (!bHasLoot && LootedCorpseLifeSpan > 0.0f)
	{
		SetLifeSpan(LootedCorpseLifeSpan);
	}
}

void ADCCCharacterBase::LootAll(ADCCCharacterBase* Looter)
{
	if (!HasAuthority() || !bHasLoot)
	{
		return;
	}

	bLootHandled = true;

	// Cleared first: two players confirming "Loot All" on the same frame would
	// otherwise both pass the check above and spawn everything twice.
	bHasLoot = false;

	const FVector Origin = GetLootOrigin();
	for (const FDCCRolledLoot& Rolled : PendingLoot)
	{
		DCCLoot::SpawnRolledLoot(GetWorld(), Rolled, Origin, Looter);
	}

	PendingLoot.Reset();

	// Now that it is empty, let it go. Bodies persist until looted precisely so
	// nothing is lost to a timer - but an emptied corpse is just an actor with a
	// physics asset costing frame time in a room the party has finished with.
	if (LootedCorpseLifeSpan > 0.0f)
	{
		SetLifeSpan(LootedCorpseLifeSpan);
	}
}

void ADCCCharacterBase::BecomeDumpedBody(const FText& Name, const TArray<FDCCRolledLoot>& Contents)
{
	if (!HasAuthority())
	{
		return;
	}
	bDumpedBody = true;
	if (!Name.IsEmpty())
	{
		DisplayName = Name;
	}
	// Dead means no hit points (2026-12-03, Zoe: dumped bodies "come back to life sometimes and start attacking ... like the
	// instance is being spawned with HP rather than dead"): IsAlive() reads the hit points, so a body spawned at full health
	// counted as alive to the AI, targeting and every "is anyone standing here" check, whatever FinishDying said.
	if (Stats)
	{
		Stats->CurrentHitPoints = 0;
	}
	FinishDying();
	SettleDumpedBody();
	PendingLoot = Contents;
	bHasLoot = !PendingLoot.IsEmpty();
	bLootHandled = false;
	// An emptied dumped body fades like any looted corpse; one that still has loot stays until it is looted.
	SetLifeSpan(bHasLoot ? 0.0f : FMath::Max(LootedCorpseLifeSpan, 30.0f));
}

void ADCCCharacterBase::OnRep_DumpedBody()
{
	if (bDumpedBody)
	{
		SettleDumpedBody();
	}
}

void ADCCCharacterBase::SettleDumpedBody()
{
	ApplyCollapsedBody();
	// The look (rival body, crawler body) can land a moment after spawning and swap the mesh, which stands it back up.
	// Collapse once more after that, on every machine.
	FTimerHandle Again;
	GetWorldTimerManager().SetTimer(Again, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (USkeletalMeshComponent* Body = GetMesh(); Body && bUseRagdollOnDeath && !Body->IsSimulatingPhysics())
		{
			ApplyCollapsedBody();
		}
	}), 0.6f, false);
}

void ADCCCharacterBase::StowInto(ADCCCharacterBase* Looter)
{
	if (!HasAuthority())
	{
		return;
	}

	bLootHandled = true;

	if (Looter && Looter->Inventory)
	{
		const ADCCEnemyCharacter* AsRival = Cast<ADCCEnemyCharacter>(this);
		Looter->Inventory->StowRemains(GetLootSourceName(), PendingLoot, GetClass(), AsRival ? AsRival->RivalLookCode : 0);
	}

	PendingLoot.Reset();
	bHasLoot = false;

	// Stow retires the source outright, same as ADCCLootContainer::StowInto -
	// the whole point of "Stow" over "Loot All" is that the body/chest is gone
	// afterward, not left standing empty for LootedCorpseLifeSpan to catch up
	// to later. LootAll/LootOne still use the timed fade, since those leave the
	// choice of when to stop looting to the player.
	Destroy();
}

namespace
{
	// Resolved lazily, on first use, rather than as a constructor-time
	// ConstructorHelpers::FClassFinder default. That original version hung
	// the editor on every launch (see DISPATCH.md, 2026-08-28 incident):
	// ADCCCharacterBase's constructor runs for every character CDO,
	// including ADCCEnemyCharacter's own, and BP_DCCEnemy is itself a
	// Blueprint parented to ADCCEnemyCharacter - so loading it from inside
	// that hierarchy's own constructor made CDO construction depend on
	// itself. Resolving here, well after all CDOs exist, breaks the cycle.
	// Do not move this back into the constructor.
	TSubclassOf<ADCCEnemyCharacter> ResolveDefaultBodyCollectorClass()
	{
		static const TSubclassOf<ADCCEnemyCharacter> DefaultClass = []() -> TSubclassOf<ADCCEnemyCharacter>
		{
			const FSoftClassPath Path(TEXT("/Game/DCC/Characters/BP_DCCEnemy.BP_DCCEnemy_C"));
			return Path.TryLoadClass<ADCCEnemyCharacter>();
		}();
		return DefaultClass;
	}
}

void ADCCCharacterBase::CheckForBodyCollector()
{
	if (!HasAuthority() || bLootHandled || !bHasDied)
	{
		return;
	}

	// BodyCollectorClass is authorable per-Blueprint (EditDefaultsOnly); an
	// unset one falls back to the bare BP_DCCEnemy, resolved lazily - see
	// ResolveDefaultBodyCollectorClass above for why this can't happen in
	// the constructor.
	const TSubclassOf<ADCCEnemyCharacter> CollectorClass = BodyCollectorClass ? TSubclassOf<ADCCEnemyCharacter>(BodyCollectorClass) : ResolveDefaultBodyCollectorClass();
	if (!CollectorClass)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FVector2D RandomDirection = FVector2D(FMath::FRandRange(-1.0f, 1.0f), FMath::FRandRange(-1.0f, 1.0f)).GetSafeNormal();
	if (RandomDirection.IsNearlyZero())
	{
		RandomDirection = FVector2D(1.0f, 0.0f);
	}

	const FVector SpawnLocation = GetActorLocation() + FVector(RandomDirection * BodyCollectorSpawnRadius, 0.0f);
	const FTransform SpawnTransform(FRotator::ZeroRotator, SpawnLocation);

	// Deferred, not SpawnActor - a plain SpawnActor runs BeginPlay before this
	// function returns, which is the exact "DungeonGenerator spawned rooms
	// with a plain SpawnActor and RoomType wasn't set yet" trap this project
	// has already been bitten by once. BeginBodyCollection has to land before
	// Tick's first run sees bIsBodyCollector.
	ADCCEnemyCharacter* Collector = World->SpawnActorDeferred<ADCCEnemyCharacter>(CollectorClass, SpawnTransform);
	if (Collector)
	{
		Collector->BeginBodyCollection(this);
		Collector->FinishSpawning(SpawnTransform);
	}
}

void ADCCCharacterBase::NotifyCombatStarted()
{
	if (!HasAuthority() || !Equipment)
	{
		return;
	}

	FDCCEquipmentDef CursedItem;
	if (!Equipment->FindCursedCombatStartEffect(CursedItem))
	{
		return;
	}

	// LaunchCharacter, not a teleport - matches this project's own existing
	// hit-stagger convention (see OnAnyAttackAttempted's ImpactSource shove)
	// and, because it is resolved through the normal movement component
	// simulation rather than an instant relocation, it cannot clip a
	// character through solid geometry the way a raw SetActorLocation could.
	// It CAN still carry someone off a ledge or into an open hazard (the
	// Diving Pool, a trap trigger) since nothing about a launch stops at a
	// trigger volume the way it stops at a wall - flagged, not solved, here.
	LaunchCharacter(
		GetActorForwardVector() * CursedItem.ForcedHopForwardSpeed + FVector(0.0f, 0.0f, CursedItem.ForcedHopUpwardSpeed),
		false, false);

	if (UAnimationAsset* TauntAnimation = CursedItem.ForcedActionAnimation.LoadSynchronous())
	{
		PlayOneShotAnimation(TauntAnimation);
	}

	ADCCGameState::Log(this, EDCCLogCategory::Announcement, !CursedItem.ForcedActionFlavorText.IsEmpty()
		? FText::Format(NSLOCTEXT("DCC", "LogCursedCombatStart", "{0} {1}"), GetLootSourceName(), CursedItem.ForcedActionFlavorText)
		: FText::Format(NSLOCTEXT("DCC", "LogCursedCombatStartDefault", "{0}'s cursed gear forces them into motion."), GetLootSourceName()));
}

void ADCCCharacterBase::RecordRoomVisited(FName RoomId)
{
	if (!HasAuthority() || RoomId.IsNone() || VisitedRoomIds.Contains(RoomId))
	{
		return;
	}

	// "Still In Your Pajamas" - this crawler's very first room entry, full
	// stop, checked before adding RoomId below. In this floor's own layout
	// the first room anyone ever enters is the Queue, so this reads as "reached
	// the Queue" without hardcoding that RoomId specifically - it would still
	// fire correctly if the starting room ever changed.
	if (VisitedRoomIds.IsEmpty() && Equipment && Achievements
		&& Equipment->GetEquippedId(EDCCEquipmentSlot::Body).IsNone())
	{
		Achievements->Record(EDCCAchievementStat::ArrivedBodySlotEmpty);
	}

	VisitedRoomIds.Add(RoomId);

	if (Achievements)
	{
		Achievements->Record(EDCCAchievementStat::UniqueRoomVisited);
	}
}

void ADCCCharacterBase::ToggleSelfieMode()
{
	if (bInSelfieMode)
	{
		// Cancelled early - no shutter, no screenshot, just hand the camera back.
		GetWorldTimerManager().ClearTimer(SelfieShutterTimer);
		GetWorldTimerManager().ClearTimer(SelfieExitTimer);
		ExitSelfieMode();
		return;
	}

	EnterSelfieMode();
}

void ADCCCharacterBase::EnterSelfieMode()
{
	// Local only - every machine decides this for its own player, and there is
	// no shared state to agree on. Refused while down or dead for the same
	// reason a corpse cannot open the Tab menu: there is no camera worth
	// posing with left to hold.
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !SelfieCamera || bInSelfieMode || !IsAlive() || IsDowned())
	{
		return;
	}

	// Added after Zoe got caught posing mid-fight (2026-08-28). The real-time
	// ceiling below bounds how LONG a stuck camera can last, but does nothing
	// about the far more common case of choosing to pose while something is
	// actively trying to kill you. Refusing outright here is simpler and safer
	// than trying to auto-cancel mid-pose the moment a fight starts.
	if (HasNearbyLivingHostile(SelfieHostileRefuseRadius))
	{
		ShowLocalNotice(NSLOCTEXT("DCC", "SelfieTooDangerous", "Too dangerous to stop and pose right now."));
		return;
	}

	bInSelfieMode = true;
	SelfieModeEnteredRealTimeSeconds = GetWorld() ? GetWorld()->GetRealTimeSeconds() : -1.0;

	// Whatever else was providing the view steps aside, so SelfieCamera wins
	// regardless of what the character Blueprint's own camera rig looks like -
	// no assumption about a spring arm or its current settings required.
	DeactivatedCamerasForSelfie.Reset();
	TArray<UCameraComponent*> Cameras;
	GetComponents<UCameraComponent>(Cameras);
	for (UCameraComponent* Camera : Cameras)
	{
		if (Camera != SelfieCamera && Camera->IsActive())
		{
			Camera->SetActive(false);
			DeactivatedCamerasForSelfie.Add(Camera);
		}
	}

	SelfieCamera->SetActive(true);
	PC->SetViewTargetWithBlend(this, 0.3f);

	// A beat to actually strike a pose before the shutter fires - the point is
	// a moment held for the camera, not an instant, unposed flash.
	GetWorldTimerManager().SetTimer(
		SelfieShutterTimer, this, &ADCCCharacterBase::TakeSelfieScreenshot, SelfiePoseSeconds, false);
}

void ADCCCharacterBase::TakeSelfieScreenshot()
{
	if (!bInSelfieMode)
	{
		return;
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (PC->PlayerCameraManager)
		{
			// A quick white flash reads as the shutter having actually fired,
			// the same reason a real phone's screen flashes on capture.
			PC->PlayerCameraManager->StartCameraFade(
				0.0f, 1.0f, 0.06f, FLinearColor::White, /*bShouldFadeAudio=*/false, /*bHoldWhenFinished=*/false);
		}
	}

	// Empty filename auto-generates one and lands it in Saved/Screenshots/ -
	// exactly where the console "shot" command's own output goes, so nothing
	// new to look for. bShowUI false: the point is the character, not the HUD.
	FScreenshotRequest::RequestScreenshot(FString(), /*bShowUI=*/false, /*bAddFilenameSuffix=*/true);

	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::Format(
		NSLOCTEXT("DCC", "LogSelfie", "{0} takes a selfie. The System AI has already seen it."),
		DisplayName.IsEmpty() ? FText::FromString(GetActorNameOrLabel()) : DisplayName));

	// A short hold so the flash and the capture both land before the camera cuts back.
	GetWorldTimerManager().SetTimer(SelfieExitTimer, this, &ADCCCharacterBase::ExitSelfieMode, 0.4f, false);
}

void ADCCCharacterBase::ExitSelfieMode()
{
	if (!bInSelfieMode)
	{
		return;
	}

	bInSelfieMode = false;
	SelfieModeEnteredRealTimeSeconds = -1.0;
	CurrentSelfiePoseIndex = 0;

	if (SelfieCamera)
	{
		SelfieCamera->SetActive(false);
	}

	for (const TWeakObjectPtr<UCameraComponent>& Camera : DeactivatedCamerasForSelfie)
	{
		if (Camera.IsValid())
		{
			Camera->SetActive(true);
		}
	}
	DeactivatedCamerasForSelfie.Reset();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetViewTargetWithBlend(this, 0.3f);
	}
}

void ADCCCharacterBase::CycleSelfiePose(int32 Delta)
{
	if (!bInSelfieMode || SelfiePoseAnimations.Num() == 0)
	{
		return;
	}

	const int32 Count = SelfiePoseAnimations.Num();
	CurrentSelfiePoseIndex = ((CurrentSelfiePoseIndex + Delta) % Count + Count) % Count;

	if (UAnimationAsset* Pose = SelfiePoseAnimations[CurrentSelfiePoseIndex])
	{
		PlayOneShotAnimation(Pose);
	}

	// Picking a pose restarts the hold, so the shutter captures the pose just
	// chosen rather than firing mid-swap because the clock was already most of
	// the way through whatever pose came before.
	GetWorldTimerManager().SetTimer(
		SelfieShutterTimer, this, &ADCCCharacterBase::TakeSelfieScreenshot, SelfiePoseSeconds, false);
}

float ADCCCharacterBase::GetSelfiePoseProgress() const
{
	if (!bInSelfieMode || SelfiePoseSeconds <= 0.0f)
	{
		return 0.0f;
	}

	return FMath::Clamp(GetWorldTimerManager().GetTimerElapsed(SelfieShutterTimer) / SelfiePoseSeconds, 0.0f, 1.0f);
}

bool ADCCCharacterBase::HasNearbyLivingHostile(float Range) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const float RangeSquared = FMath::Square(Range);

	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		const ADCCCharacterBase* Candidate = *It;
		if (!Candidate || Candidate == this || !Candidate->IsAlive() || !IsHostileTo(Candidate))
		{
			continue;
		}

		if (FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation()) <= RangeSquared)
		{
			return true;
		}
	}

	return false;
}

namespace
{
	/**
	 * True for world pieces each machine builds for itself (the arcade games' floors, rocks and props: Block, Shape,
	 * Prop, HISM holders). They are not replicated and have no stable network name, so the other machine cannot
	 * find them. Standing on one used to make a client send "my position relative to <a thing you do not have>":
	 * the host could not resolve it and threw the moves away, so on the host that player stood still where they
	 * first stepped on a prop while they walked on in their own game (found 2026-11-16, Fourteener with Anke).
	 */
	bool IsLocalOnlyBase(const UObject* Base)
	{
		const UActorComponent* Component = Cast<UActorComponent>(Base);
		const AActor* Owner = Component ? Component->GetOwner() : nullptr;
		const UWorld* World = Owner ? Owner->GetWorld() : nullptr;
		return Owner && World && World->GetNetMode() != NM_Standalone
			&& !Owner->GetIsReplicated() && !Owner->IsNameStableForNetworking();
	}
}

void ADCCCharacterBase::SetBase(UPrimitiveComponent* NewBase, const FName BoneName, bool bNotifyActor)
{
	Super::SetBase(IsLocalOnlyBase(NewBase) ? nullptr : NewBase, BoneName, bNotifyActor);
}

void ADCCCharacterBase::SetBase(FMovementBaseInterfaceData* MovementBaseInterfaceData, const FName BoneName, bool bNotifyActor)
{
	if (MovementBaseInterfaceData && IsLocalOnlyBase(MovementBaseInterfaceData->GetMovementBaseObject()))
	{
		Super::SetBase(static_cast<UPrimitiveComponent*>(nullptr), BoneName, bNotifyActor);
		return;
	}
	Super::SetBase(MovementBaseInterfaceData, BoneName, bNotifyActor);
}

void ADCCCharacterBase::NudgeBodyCamZoom(int32 Delta)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->PlayerCameraManager || !IsLocallyControlled() || bIsAiming || Delta == 0)
	{
		return;
	}
	if (!bBodyCamZoomed)
	{
		BodyCamBaseFOV = PC->PlayerCameraManager->GetFOVAngle();
		bBodyCamZoomed = true;
	}
	const float Next = FMath::Clamp(PC->PlayerCameraManager->GetFOVAngle() + float(Delta) * 6.0f, 30.0f, FMath::Max(30.0f, BodyCamBaseFOV));
	PC->PlayerCameraManager->SetFOV(Next);
}

void ADCCCharacterBase::RestoreBodyCamZoom()
{
	if (!bBodyCamZoomed)
	{
		return;
	}
	bBodyCamZoomed = false;
	if (APlayerController* PC = Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager && !bIsAiming)
	{
		PC->PlayerCameraManager->SetFOV(BodyCamBaseFOV);
	}
}

void ADCCCharacterBase::ToggleFacingCamera()
{
	USpringArmComponent* Boom = FindComponentByClass<USpringArmComponent>();
	if (!Boom || !IsLocallyControlled())
	{
		return;
	}
	bFacingCamera = !bFacingCamera;
	if (bFacingCamera)
	{
		bFacingCameraWasControlRotation = Boom->bUsePawnControlRotation;
		Boom->bUsePawnControlRotation = false;
		ShowLocalNotice(NSLOCTEXT("DCC", "FacingCamOn", "Selfie cam: filming your face. Click the wheel again to turn it around."));
	}
	else
	{
		Boom->bUsePawnControlRotation = bFacingCameraWasControlRotation;
	}
}

void ADCCCharacterBase::TickFacingCamera(float DeltaSeconds)
{
	if (!bFacingCamera || !IsLocallyControlled())
	{
		return;
	}
	if (!IsAlive() || IsClimbing() || bInSelfieMode)
	{
		ToggleFacingCamera(); // dying, climbing or posing puts the camera back behind you
		return;
	}
	if (USpringArmComponent* Boom = FindComponentByClass<USpringArmComponent>())
	{
		// In front of you, a little above, looking back: eased so turning does not whip the picture around.
		const FRotator Want(-12.0f, GetActorRotation().Yaw + 180.0f, 0.0f);
		Boom->SetWorldRotation(FMath::RInterpTo(Boom->GetComponentRotation(), Want, DeltaSeconds, 6.0f));
	}
}

// ---- Reactions (2026-11-16) ------------------------------------------------------------------------------------

void ADCCCharacterBase::React(uint8 Reaction, bool bAuto)
{
	UWorld* World = GetWorld();
	if (!HasAuthority() || !World || Reaction == DCCReactions::None || Reaction >= DCCReactions::Count || !IsCrawler())
	{
		return;
	}
	const float Now = World->GetTimeSeconds();
	if (bAuto && Now < NextAutoReactionTime)
	{
		return;
	}
	NextAutoReactionTime = Now + 3.0f;
	Multicast_React(Reaction, DCCReactions::DefaultMoveFor(Reaction));
}

void ADCCCharacterBase::ReactTo(uint8 Moment, bool bAuto)
{
	UWorld* World = GetWorld();
	if (!HasAuthority() || !World || Moment >= DCCReactions::MomentCount || !IsCrawler())
	{
		return;
	}
	DCCReactions::FChoice Choice = DCCReactions::DefaultFor(Moment);
	if (ReactionChoices.Num() == DCCReactions::MomentCount * 2)
	{
		Choice = { ReactionChoices[Moment * 2], ReactionChoices[Moment * 2 + 1] };
	}
	if (Choice.Bubble == DCCReactions::None && Choice.Move == 0)
	{
		return; // this player turned this moment off
	}
	const float Now = World->GetTimeSeconds();
	if (bAuto && Now < NextAutoReactionTime)
	{
		return;
	}
	NextAutoReactionTime = Now + 3.0f;
	Multicast_React(Choice.Bubble, Choice.Move);
}

void ADCCCharacterBase::Server_SetReactionChoices_Implementation(const TArray<uint8>& Choices)
{
	if (Choices.Num() != DCCReactions::MomentCount * 2)
	{
		return;
	}
	ReactionChoices = Choices;
	for (int32 i = 0; i < ReactionChoices.Num(); ++i)
	{
		const int32 Limit = (i % 2 == 0) ? DCCReactions::Count - 1 : DCCReactions::Moves().Num() - 1;
		ReactionChoices[i] = uint8(FMath::Clamp<int32>(ReactionChoices[i], 0, Limit));
	}
}

void ADCCCharacterBase::Server_RequestReaction_Implementation(uint8 Reaction)
{
	const UWorld* World = GetWorld();
	if (!World || bHasDied || World->GetTimeSeconds() < NextPickedReactionTime)
	{
		return;
	}
	NextPickedReactionTime = World->GetTimeSeconds() + 0.6f;
	React(Reaction, false);
	DCCAudience::Emoted(this);
	if (bRecordingFootage)
	{
		for (TActorIterator<ADCCArcadeHaunt> It(GetWorld()); It; ++It)
		{
			It->GrantFootage(GetPlayerState() ? GetPlayerState()->GetPlayerName() : FString(), 30.0f);
			break;
		}
	}
}

void ADCCCharacterBase::Multicast_React_Implementation(uint8 Reaction, uint8 Move)
{
	if (!GetWorld() || Reaction >= DCCReactions::Count)
	{
		return;
	}
	if (Reaction != DCCReactions::None)
	{
		ActiveReaction = Reaction;
		ReactionStartTime = GetWorld()->GetTimeSeconds();
	}
	// The move, when the body is free to make it (not on a wall, not down, not in a truck).
	const TArray<DCCReactions::FMove>& Moves = DCCReactions::Moves();
	if (Moves.IsValidIndex(Move) && Moves[Move].Clip && IsAlive() && !bIsDowned && !IsClimbing() && !IsHidden())
	{
		if (UAnimationAsset* Clip = LoadObject<UAnimationAsset>(nullptr, Moves[Move].Clip))
		{
			PlayOneShotAnimation(Clip);
		}
	}
}


void ADCCCharacterBase::Multicast_PlayShove_Implementation()
{
	// No push clip on the shared skeleton yet: the forward thrust reads as both arms driving out. Swap the path when a
	// real shove is imported.
	static TWeakObjectPtr<UAnimationAsset> Clip;
	if (!Clip.IsValid())
	{
		Clip = LoadObject<UAnimationAsset>(nullptr, TEXT("/Game/DCC/Characters/Shared/AnimsFixed/A_DCC_Stab.A_DCC_Stab"));
	}
	if (Clip.IsValid() && GetNetMode() != NM_DedicatedServer)
	{
		PlayOneShotAnimation(Clip.Get(), 0.75f);
	}
}


void ADCCCharacterBase::OnAttackVisual()
{
	// A body not on the shared crawler skeleton (the mushroom, the demon, the slimes...) cannot play the swing clips, so it
	// showed nothing (2026-11-30, Zoe: "the mushroom / other demon need some kind of swing"). It lunges in code instead
	// (TickSwingNudge): a lean in, a step forward, and back.
	const USkeletalMeshComponent* Body = GetMesh();
	const USkeletalMesh* Asset = Body ? Body->GetSkeletalMeshAsset() : nullptr;
	const USkeleton* Skeleton = Asset ? Asset->GetSkeleton() : nullptr;
	if (Skeleton && !Skeleton->GetName().Contains(TEXT("DCCCrawler")) && GetWorld())
	{
		SwingNudgeAt = GetWorld()->GetTimeSeconds();
	}
}

void ADCCCharacterBase::TickSwingNudge()
{
	USkeletalMeshComponent* Body = GetMesh();
	if (!Body || !GetWorld() || SwingNudgeAt < 0.0f)
	{
		return;
	}
	if (!bSwingBaseSaved)
	{
		SwingBaseLoc = Body->GetRelativeLocation();
		SwingBaseRot = Body->GetRelativeRotation();
		bSwingBaseSaved = true;
	}
	const float T = GetWorld()->GetTimeSeconds() - SwingNudgeAt;
	if (T > 0.5f)
	{
		Body->SetRelativeLocationAndRotation(SwingBaseLoc, SwingBaseRot);
		SwingNudgeAt = -1.0f;
		return;
	}
	const float K = FMath::Sin(FMath::Clamp(T / 0.5f, 0.0f, 1.0f) * PI);
	// The mesh is turned -90 inside the actor, so the body's forward is the component's +Y.
	const FVector Forward = SwingBaseRot.RotateVector(FVector(0.0f, 1.0f, 0.0f));
	Body->SetRelativeLocationAndRotation(SwingBaseLoc + Forward * 45.0f * K, SwingBaseRot + FRotator(0.0f, 0.0f, -18.0f * K));
}

namespace DCCShotSound
{
	// A gunshot made in code: a crack of noise and a low thump, falling away fast. Built once.
	const TArray<int16>& Pcm()
	{
		static TArray<int16> Samples;
		if (Samples.IsEmpty())
		{
			constexpr int32 Rate = 22050;
			const int32 N = int32(Rate * 0.32f);
			FRandomStream Rand(77);
			float Low = 0.0f;
			for (int32 i = 0; i < N; ++i)
			{
				const float T = float(i) / Rate;
				const float Crack = Rand.FRandRange(-1.0f, 1.0f) * FMath::Exp(-T * 38.0f);
				Low += (Rand.FRandRange(-1.0f, 1.0f) - Low) * 0.05f;                       // filtered noise: the body of the bang
				const float Thump = FMath::Sin(2.0f * PI * 70.0f * T) * FMath::Exp(-T * 14.0f);
				const float V = 0.55f * Crack + 1.6f * Low * FMath::Exp(-T * 9.0f) + 0.45f * Thump;
				Samples.Add(int16(FMath::Clamp(V, -1.0f, 1.0f) * 30000.0f));
			}
		}
		return Samples;
	}
}


void ADCCCharacterBase::ShakeView(float Strength, float Seconds)
{
	if (!IsLocallyControlled() || !GetWorld())
	{
		return;
	}
	ViewShakeStrength = FMath::Max(ViewShakeStrength, Strength);
	ViewShakeUntil = FMath::Max(ViewShakeUntil, GetWorld()->GetTimeSeconds() + Seconds);
}

void ADCCCharacterBase::TickViewShake(float DeltaSeconds)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !IsLocallyControlled() || !GetWorld())
	{
		return;
	}
	const float Now = GetWorld()->GetTimeSeconds();
	FRotator Want = FRotator::ZeroRotator;
	if (Now < ViewShakeUntil)
	{
		const float Fade = FMath::Clamp((ViewShakeUntil - Now) / 0.4f, 0.0f, 1.0f);
		Want = FRotator(FMath::FRandRange(-1.0f, 1.0f), FMath::FRandRange(-1.0f, 1.0f), 0.0f) * ViewShakeStrength * Fade;
	}
	else
	{
		ViewShakeStrength = 0.0f;
	}
	if (!Want.Equals(ViewShakeApplied, 0.001f))
	{
		PC->SetControlRotation(PC->GetControlRotation() + (Want - ViewShakeApplied));
		ViewShakeApplied = Want;
	}
}

bool ADCCCharacterBase::TeleportTo(const FVector& DestLocation, const FRotator& DestRotation, bool bIsATest, bool bNoCheck)
{
	const bool bMoved = Super::TeleportTo(DestLocation, DestRotation, bIsATest, bNoCheck);
	if (bMoved && !bIsATest)
	{
		FallPeakZ = GetActorLocation().Z;
		// The host put a guest somewhere: hold that spot until their machine has it, even if they were "loose".
		if (HasAuthority() && !IsLocallyControlled())
		{
			NoteHostMoved();
		}
	}
	return bMoved;
}

void ADCCCharacterBase::TrustGuestPosition(double Seconds)
{
	if (HasAuthority() && !IsLocallyControlled() && GetWorld())
	{
		LooseUntil = FMath::Max(LooseUntil, GetWorld()->GetTimeSeconds() + Seconds);
	}
}

float ADCCCharacterBase::DevClimbSpeedRule() const
{
	return GetClimbSpeedNow();
}

void ADCCCharacterBase::DevSetClimbHeld(bool bHeld)
{
	bClimbHeld = bHeld;
	ClimbGrabRetry = 0.0f;
	if (!bHeld && IsClimbing())
	{
		SetClimbInput(false, false);
	}
}

// ---- Dev: climb speed across machines (2026-12-05, "Kyle climbs extremely slowly") -------------------------------------
// DCC.ClimbSpeed place [delay]    host: stand every player at the nearest wall, facing it.
// DCC.ClimbSpeed hold <s> [delay] local player: face the nearest wall and hold the climb button for s seconds.
// DCC.ClimbSpeed watch <s> [delay] any machine: every 0.5 s, log each player's height, climbing or not, and speed.
namespace DCCClimbSpeedDev
{
	/** The nearest steep surface around Who at chest height, within Reach. */
	bool NearestWall(ADCCCharacterBase* Who, float Reach, FHitResult& Out)
	{
		UWorld* World = Who ? Who->GetWorld() : nullptr;
		if (!World)
		{
			return false;
		}
		FCollisionQueryParams Params(SCENE_QUERY_STAT(DCCClimbSpeedWall), true, Who);
		bool bAny = false;
		for (int32 i = 0; i < 32; ++i)
		{
			const FVector Dir = FRotator(0.0f, i * 11.25f, 0.0f).Vector();
			const FVector Start = Who->GetActorLocation() + FVector(0, 0, 40.0f);
			FHitResult Hit;
			if (World->LineTraceSingleByChannel(Hit, Start, Start + Dir * Reach, ECC_Visibility, Params)
				&& !Cast<ADCCCharacterBase>(Hit.GetActor()) && FMath::Abs(Hit.Normal.Z) < 0.4f
				&& (!bAny || Hit.Distance < Out.Distance))
			{
				Out = Hit;
				bAny = true;
			}
		}
		return bAny;
	}
}

static FAutoConsoleCommandWithWorldAndArgs GDevClimbSpeed(TEXT("DCC.ClimbSpeed"),
	TEXT("DCC.ClimbSpeed place|hold <s>|watch <s> [delay]: (dev) measure climbing speed on host and guest."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1 || !World)
		{
			return;
		}
		const FString Step = Args[0].ToLower();
		const bool bHasArg = Step != TEXT("place");
		const float Secs = bHasArg && Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f;
		const int32 DelayAt = bHasArg ? 2 : 1;
		const float Delay = Args.Num() > DelayAt ? FCString::Atof(*Args[DelayAt]) : 0.0f;
		auto Run = [Step, Secs](UWorld* W)
		{
			if (!W)
			{
				return;
			}
			if (Step == TEXT("place"))
			{
				for (TActorIterator<ADCCCharacterBase> It(W); It; ++It)
				{
					FHitResult Hit;
					if (It->IsPlayerControlled() && DCCClimbSpeedDev::NearestWall(*It, 6000.0f, Hit))
					{
						const FVector At = Hit.ImpactPoint + Hit.ImpactNormal.GetSafeNormal2D() * 90.0f;
						It->TeleportTo(FVector(At.X, At.Y, It->GetActorLocation().Z + 20.0f), (-Hit.ImpactNormal).GetSafeNormal2D().Rotation(), false, true);
						UE_LOG(LogTemp, Log, TEXT("[DCC ClimbSpeed] placed %s at %s facing %s (wall %s)"), *It->GetName(), *At.ToCompactString(),
							*(-Hit.ImpactNormal).ToCompactString(), *GetNameSafe(Hit.GetActor()));
					}
				}
				return;
			}
			APlayerController* PC = W->GetFirstPlayerController();
			ADCCCharacterBase* Me = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			if (Step == TEXT("hold") && Me)
			{
				FHitResult Hit;
				if (DCCClimbSpeedDev::NearestWall(Me, 600.0f, Hit))
				{
					const FRotator Face = (-Hit.ImpactNormal).GetSafeNormal2D().Rotation();
					PC->SetControlRotation(Face);
					Me->SetActorRotation(Face);
				}
				UE_LOG(LogTemp, Log, TEXT("[DCC ClimbSpeed] %s holds climb for %.1fs (equipped %d) at z %.0f"), *Me->GetName(), Secs, Me->IsClimbingEquipped() ? 1 : 0, Me->GetActorLocation().Z);
				if (!Me->IsClimbingEquipped())
				{
					Me->SelectSkill(FName(TEXT("Climbing")));
				}
				Me->DevSetClimbHeld(true);
				TWeakObjectPtr<ADCCCharacterBase> WeakMe(Me);
				FTimerHandle Handle;
				W->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([WeakMe]()
				{
					if (ADCCCharacterBase* Who = WeakMe.Get())
					{
						Who->DevSetClimbHeld(false);
						UE_LOG(LogTemp, Log, TEXT("[DCC ClimbSpeed] %s released at z %.0f"), *Who->GetName(), Who->GetActorLocation().Z);
					}
				}), FMath::Max(0.1f, Secs), false);
				return;
			}
			if (Step == TEXT("watch"))
			{
				const int32 Ticks = FMath::Max(1, FMath::RoundToInt(Secs / 0.5f));
				TSharedRef<TMap<FString, float>> Last = MakeShared<TMap<FString, float>>();
				TSharedRef<int32> Left = MakeShared<int32>(Ticks);
				TSharedRef<FTimerHandle> Handle = MakeShared<FTimerHandle>();
				TWeakObjectPtr<UWorld> WeakW(W);
				W->GetTimerManager().SetTimer(*Handle, FTimerDelegate::CreateLambda([WeakW, Last, Left, Handle]()
				{
					UWorld* Wd = WeakW.Get();
					if (!Wd)
					{
						return;
					}
					for (TActorIterator<ADCCCharacterBase> It(Wd); It; ++It)
					{
						if (!It->IsPlayerControlled())
						{
							continue;
						}
						const FString Key = It->GetName();
						const float Z = It->GetActorLocation().Z;
						const float* Prev = Last->Find(Key);
						UE_LOG(LogTemp, Log, TEXT("[DCC ClimbSpeed] watch %s %s z %.0f climbing %d speed %.0f cm/s (rule %.0f)"),
							Wd->GetNetMode() == NM_Client ? TEXT("guest-view") : TEXT("host-view"), *Key, Z, It->IsClimbing() ? 1 : 0,
							Prev ? (Z - *Prev) / 0.5f : 0.0f, It->DevClimbSpeedRule());
						Last->Add(Key, Z);
					}
					if (--(*Left) <= 0)
					{
						Wd->GetTimerManager().ClearTimer(*Handle);
					}
				}), 0.5f, true);
			}
		};
		if (Delay <= 0.0f)
		{
			Run(World);
			return;
		}
		TWeakObjectPtr<UWorld> Weak(World);
		FTimerHandle Handle;
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([Weak, Run]() { Run(Weak.Get()); }), Delay, false);
	}));

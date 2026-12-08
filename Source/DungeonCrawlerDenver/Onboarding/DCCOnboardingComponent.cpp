#include "Onboarding/DCCOnboardingComponent.h"
#include "Characters/DCCRivalLook.h"
#include "Characters/DCCRetargetFix.h"
#include "Session/DCCSaveSystem.h"
#include "Session/DCCSession.h"
#include "GameFramework/PlayerState.h"
#include "Characters/DCCCharacterBase.h"

#include "Onboarding/DCCOnboardingActors.h"
#include "Combat/DCCGameMode.h"
#include "Characters/DCCCharacterBase.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Components/AudioComponent.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

namespace
{
	/**
	 * The party's bodies, written by code over any saved value. Found 2026-12-07 (Zoe: "There's no way this is the new
	 * model right?"): BP_ThirdPersonCharacter had saved its own copy of CrawlerMeshes from before the new bodies, and a
	 * Blueprint's saved value beats the C++ default, so Scott, Kyle, Marcel and Vaughn kept wearing the old ones in the game
	 * (only CJ's entry was not overridden). Summoned allies set their meshes in their own classes, which is why they
	 * looked right. Rewriting the table in PostInitProperties was not enough: a Blueprint's component values are copied in
	 * after it. So it is rewritten in BeginPlay and again right before a body is put on, where nothing comes later.
	 */
	void AddPartyLooks(TMap<FName, TSoftObjectPtr<USkeletalMesh>>& Out)
	{
		auto Look = [&Out](const TCHAR* Id, const TCHAR* Path) { Out.Add(FName(Id), TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(Path))); };
		Look(TEXT("CJ"), TEXT("/Game/DCC/Characters/New/CJ/SK_CJ_New.SK_CJ_New"));
		Look(TEXT("Scott"), TEXT("/Game/DCC/Characters/New/Scott/SK_Scott_New.SK_Scott_New"));
		Look(TEXT("Kyle"), TEXT("/Game/DCC/Characters/New/Kyle/SK_Kyle_New.SK_Kyle_New"));
		Look(TEXT("Marcel"), TEXT("/Game/DCC/Characters/New/Marcel/SK_Marcel_New.SK_Marcel_New"));
		Look(TEXT("Vaughn"), TEXT("/Game/DCC/Characters/New/Vaughn/SK_Vaughn_New.SK_Vaughn_New"));
		Look(TEXT("Zoe"), TEXT("/Game/DCC/Characters/Zoe/SK_Zoe_Rebound.SK_Zoe_Rebound"));
	}
}

UDCCOnboardingComponent::UDCCOnboardingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	// The party's own bodies: the 2026-12-05 Meshy models, rigged by Tools/newbody_chain.sh onto the shared skeleton
	// (Zoe asked for them after comparing CJ and Vaughn). Zoe keeps her older body: the new one's hair came out as flat
	// chunks over her face and she called it a downgrade (2026-12-05). The old ones stay for rivals and the crowd (DCCRivalLook,
	// DCCCrowdCrawler), which keeps a stranger from wearing a party member's face. To go back for one crawler, point
	// their line at the old path: CJ SK_HockeyWings, the others <Folder>/SK_<Name>_Rebound.
	AddPartyLooks(CrawlerMeshes);

	SystemWindowTable = TSoftObjectPtr<UDataTable>(
		FSoftObjectPath(TEXT("/Game/DCC/UI/DT_DCCSystemWindows.DT_DCCSystemWindows")));
}

void UDCCOnboardingComponent::BeginPlay()
{
	Super::BeginPlay();
	AddPartyLooks(CrawlerMeshes); // over the Blueprint's saved copy (see AddPartyLooks); every machine, for the CRAWLERS tab

	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	// No settings actor in the level means no onboarding: keep the defaults
	// (Complete, everything unlocked) so sandbox levels are untouched.
	for (TActorIterator<ADCCOnboardingSettings> It(GetWorld()); It; ++It)
	{
		Stage = It->StartingStage;
		UnlockedFeatures = It->StartingFeatures;
		break;
	}

	// A respawned pawn is a new component. The game mode remembers where its
	// controller had got to, so dying in the trial room does not put you back
	// in bed with no HUD. Deferred one tick because possession happens after
	// BeginPlay for a freshly spawned pawn.
	//
	// Retried until the pawn has a controller, not tried once: BeginPlay runs before the game mode possesses a
	// freshly spawned pawn, so a single next-tick attempt usually found no controller and silently skipped. The
	// crawler then stayed nameless (and in the default body) until something unrelated happened to restore it
	// (found in PIE, 2026-11-05: about 50 s late). Gives up after 10 s for pawns nobody ever possesses.
	TWeakObjectPtr<UDCCOnboardingComponent> WeakThis(this);
	TSharedRef<FTimerHandle> Retry = MakeShared<FTimerHandle>();
	TSharedRef<int32> Attempts = MakeShared<int32>(0);
	GetWorld()->GetTimerManager().SetTimer(*Retry, FTimerDelegate::CreateLambda([WeakThis, Retry, Attempts]()
	{
		UDCCOnboardingComponent* Self = WeakThis.Get();
		APawn* Pawn = Self ? Cast<APawn>(Self->GetOwner()) : nullptr;
		UWorld* World = Pawn ? Pawn->GetWorld() : nullptr;
		if (!World)
		{
			return;
		}
		ADCCGameMode* GameMode = World->GetAuthGameMode<ADCCGameMode>();
		const bool bDone = !GameMode || Pawn->GetController() || ++(*Attempts) > 40;
		if (GameMode && Pawn->GetController())
		{
			UE_LOG(LogTemp, Verbose, TEXT("[DCC Onboarding] %s: controller %s after %d retries, restoring."),
				*GetNameSafe(Pawn), *GetNameSafe(Pawn->GetController()), *Attempts);
			GameMode->RestoreOnboarding(Pawn->GetController(), Self);

			// Identity known: bring back this crawler's saved progress (or start their save).
			DCCSave::Load(Cast<ADCCCharacterBase>(Pawn));
		}
		else if (bDone && GameMode)
		{
			UE_LOG(LogTemp, Warning, TEXT("[DCC Onboarding] %s: never possessed; no crawler identity applied."), *GetNameSafe(Pawn));
		}
		if (bDone)
		{
			World->GetTimerManager().ClearTimer(*Retry);
		}
	}), 0.25f, /*bLoop=*/true, /*FirstDelay=*/0.0f);
}

void UDCCOnboardingComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UDCCOnboardingComponent, CrawlerId);
	DOREPLIFETIME(UDCCOnboardingComponent, Stage);
	DOREPLIFETIME(UDCCOnboardingComponent, UnlockedFeatures);
}

namespace
{
	void RememberOnGameMode(UDCCOnboardingComponent* Component)
	{
		APawn* Pawn = Component ? Cast<APawn>(Component->GetOwner()) : nullptr;
		UWorld* World = Pawn ? Pawn->GetWorld() : nullptr;
		ADCCGameMode* GameMode = World ? World->GetAuthGameMode<ADCCGameMode>() : nullptr;
		if (GameMode && Pawn->GetController())
		{
			GameMode->RememberOnboarding(Pawn->GetController(), Component);
		}
	}
}

void UDCCOnboardingComponent::AdvanceTo(EDCCOnboardingStage NewStage)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || NewStage <= Stage)
	{
		return;
	}

	Stage = NewStage;
	UE_LOG(LogTemp, Log, TEXT("[DCC Onboarding] %s (%s) -> stage %d"),
		*GetNameSafe(GetOwner()), *CrawlerId.ToString(), static_cast<int32>(Stage));

	// Finishing onboarding issues whatever was still withheld, so a crawler who
	// skipped a trigger is never left without a menu for the rest of the game.
	if (Stage == EDCCOnboardingStage::Complete)
	{
		UnlockedFeatures = DCCHud::AllFeatures;
	}

	RememberOnGameMode(this);
}

void UDCCOnboardingComponent::UnlockFeatures(int32 FeatureMask)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || FeatureMask == 0)
	{
		return;
	}

	UnlockedFeatures |= FeatureMask;
	RememberOnGameMode(this);
}

bool UDCCOnboardingComponent::BuildPayload(FName RowName, FDCCSystemWindowPayload& OutPayload, int32& OutUnlocks) const
{
	OutUnlocks = 0;

	UDataTable* Table = SystemWindowTable.LoadSynchronous();
	if (!Table || RowName.IsNone())
	{
		return false;
	}

	const FDCCSystemWindowDef* Row = Table->FindRow<FDCCSystemWindowDef>(RowName, TEXT("DCCOnboarding"), /*bWarnIfRowMissing=*/false);
	if (!Row)
	{
		UE_LOG(LogTemp, Warning, TEXT("[DCC Onboarding] No System window row '%s' in %s."),
			*RowName.ToString(), *GetNameSafe(Table));
		return false;
	}

	OutPayload.Header = Row->Header;
	OutPayload.Title = Row->Title;
	OutPayload.Body = Row->Body;
	OutPayload.Style = Row->Style;
	OutPayload.Voice = Row->Voice;
	OutUnlocks = Row->UnlockFeatures;
	return true;
}

bool UDCCOnboardingComponent::ShowWindowRow(FName RowName)
{
	FDCCSystemWindowPayload Payload;
	int32 Unlocks = 0;
	if (!BuildPayload(RowName, Payload, Unlocks))
	{
		return false;
	}

	UnlockFeatures(Unlocks);
	ShowWindow(Payload);
	return true;
}

void UDCCOnboardingComponent::ShowWindow(const FDCCSystemWindowPayload& Window)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		Client_ShowSystemWindow(Window);
	}
}

void UDCCOnboardingComponent::AdvanceLater(EDCCOnboardingStage NewStage, FName WindowRow, float DelaySeconds)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	TWeakObjectPtr<UDCCOnboardingComponent> WeakThis(this);
	auto Fire = [WeakThis, NewStage, WindowRow]()
	{
		if (UDCCOnboardingComponent* Self = WeakThis.Get())
		{
			Self->AdvanceTo(NewStage);
			Self->ShowWindowRow(WindowRow);
		}
	};

	if (DelaySeconds <= 0.0f)
	{
		Fire();
		return;
	}

	FTimerHandle Handle;
	GetWorld()->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda(Fire), DelaySeconds, false);
}

void UDCCOnboardingComponent::NotifyOwner(const FText& Message)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		Client_Notify(Message);
	}
}

void UDCCOnboardingComponent::ApplyRestoredState(FName InCrawlerId, bool bHasProgress, EDCCOnboardingStage InStage, int32 InFeatures)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	if (!InCrawlerId.IsNone() && InCrawlerId != CrawlerId)
	{
		CrawlerId = InCrawlerId;
		ApplyCrawlerLook(); // the server's own copy; clients get it through OnRep_CrawlerId
	}

	// Only progress overrides the level's starting values. A first spawn has
	// none and keeps what ADCCOnboardingSettings gave it in BeginPlay.
	if (bHasProgress)
	{
		Stage = InStage;
		UnlockedFeatures = InFeatures;
	}
}

void UDCCOnboardingComponent::Client_Notify_Implementation(const FText& Message)
{
	if (const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner()))
	{
		Crawler->ShowLocalNotice(Message);
	}
}

void UDCCOnboardingComponent::OnRep_CrawlerId()
{
	ApplyCrawlerLook();
}

void UDCCOnboardingComponent::ApplyCrawlerLook()
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	if (!Crawler || CrawlerId.IsNone())
	{
		return;
	}

	// The nameplate reads DisplayName, which replicates, so only the server writes it.
	if (Crawler->HasAuthority())
	{
		Crawler->DisplayName = FText::FromName(CrawlerId);
	}

	AddPartyLooks(CrawlerMeshes); // this can run before BeginPlay (spawned bodies), so the code table is put back here too
	const TSoftObjectPtr<USkeletalMesh>* Wanted = CrawlerMeshes.Find(CrawlerId);
	USkeletalMesh* Body = Wanted ? Wanted->LoadSynchronous() : nullptr;
	USkeletalMeshComponent* MeshComponent = Crawler->GetMesh();
	// A body imported without gear sockets (the 2026-12 models) gets them here, copied from CJ's old mesh with the head
	// one fitted to this body's crown. A body that has its own keeps them. Before the early out: a body already on the
	// mesh (set by the Blueprint or an earlier call) needs them just the same.
	const bool bHadSockets = !Body || Body->FindSocket(TEXT("hand_rSocket")) != nullptr;
	DCCRivalLook::EnsureGearSockets(Body);
	if (!Body || !MeshComponent || MeshComponent->GetSkeletalMeshAsset() == Body)
	{
		if (!bHadSockets && Body && MeshComponent && Crawler->Equipment)
		{
			Crawler->Equipment->RefreshAttachments(); // gear hung before the sockets existed: hang it again
		}
		return;
	}
	MeshComponent->SetSkeletalMesh(Body, /*bReinitPose=*/true);
	DCCRetarget::EnsureForMesh(MeshComponent);
	Crawler->RestartLoopAnimation();

	// Sockets are per mesh (CLAUDE.md), so anything held or worn has to be re-hung on the new body.
	if (Crawler->Equipment)
	{
		Crawler->Equipment->RefreshAttachments();
	}

	UE_LOG(LogTemp, Log, TEXT("[DCC Onboarding] %s is wearing %s's body (%s)."),
		*GetNameSafe(Crawler), *CrawlerId.ToString(), *GetNameSafe(Body));
}

void UDCCOnboardingComponent::OnRep_Stage()
{
	// Nothing to do yet: the HUD and the sky beacon read the stage every frame.
	// Kept as a hook for stage-change stingers.
}

void UDCCOnboardingComponent::Client_ShowSystemWindow_Implementation(const FDCCSystemWindowPayload& Window)
{
	EnqueueLocal(Window);
}

void UDCCOnboardingComponent::EnqueueLocal(const FDCCSystemWindowPayload& Window)
{
	PendingWindows.Add(Window);
}

void UDCCOnboardingComponent::ShowLocalTutorialOnce(FName RowName)
{
	if (RowName.IsNone() || ShownLocalTutorials.Contains(RowName))
	{
		return;
	}
	ShownLocalTutorials.Add(RowName);

	// Once per player, ever (2026-11-14, Zoe: "make sure the menu guides only show up once for a player").
	// ShownLocalTutorials only lasted the session, so every launch explained every page again.
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	const APlayerState* OwnerState = OwnerPawn ? OwnerPawn->GetPlayerState() : nullptr;
	const FString PlayerKey = OwnerState ? OwnerState->GetPlayerName() : FString();
	if (!PlayerKey.IsEmpty())
	{
		if (DCCSession::HasSeenGuide(PlayerKey, RowName))
		{
			return;
		}
		DCCSession::MarkGuideSeen(PlayerKey, RowName);
	}

	FDCCSystemWindowPayload Payload;
	int32 IgnoredUnlocks = 0;
	if (BuildPayload(RowName, Payload, IgnoredUnlocks))
	{
		EnqueueLocal(Payload);
	}
}

const FDCCSystemWindowPayload* UDCCOnboardingComponent::GetActiveWindow()
{
	UWorld* World = GetWorld();
	// A toast goes by itself after its time on screen; nothing has to be pressed.
	constexpr float ToastSeconds = 8.0f;
	while (PendingWindows.Num() > 0 && PendingWindows[0].Style == EDCCSystemWindowStyle::Toast && ActiveSince >= 0.0f && World
		&& World->GetRealTimeSeconds() - ActiveSince > ToastSeconds)
	{
		PendingWindows.RemoveAt(0);
		ActiveSince = -1.0f;
	}
	if (PendingWindows.Num() == 0)
	{
		return nullptr;
	}

	if (ActiveSince < 0.0f && World)
	{
		ActiveSince = World->GetRealTimeSeconds();

		if (USoundBase* Voice = PendingWindows[0].Voice.LoadSynchronous())
		{
			ActiveVoice = UGameplayStatics::SpawnSound2D(this, Voice);
		}
	}

	return &PendingWindows[0];
}

float UDCCOnboardingComponent::GetActiveWindowAge() const
{
	const UWorld* World = GetWorld();
	return (World && ActiveSince >= 0.0f) ? World->GetRealTimeSeconds() - ActiveSince : 0.0f;
}

bool UDCCOnboardingComponent::DismissActiveWindow()
{
	if (PendingWindows.Num() == 0 || PendingWindows[0].Style == EDCCSystemWindowStyle::Toast)
	{
		return false; // a toast never takes the key: E still opens the corpse, a click still swings
	}

	// Still swallow the press: E during the unroll should not also open a corpse.
	if (GetActiveWindowAge() < MinimumWindowSeconds)
	{
		return true;
	}

	if (UAudioComponent* Voice = ActiveVoice.Get())
	{
		Voice->Stop();
	}
	ActiveVoice.Reset();

	PendingWindows.RemoveAt(0);
	ActiveSince = -1.0f;
	return true;
}

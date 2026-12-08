// The first floor's opening (2026-11-30). Zoe: "We need an intro from Hiss Cranson explaining what's happening with the
// mountain. Can you play an intro scene at the start of the first floor? Pause the players. Take the camera on a slow pan
// around the mountain then come back down to show the crowd of crawlers waiting in the base camp. Show Hiss Cranson back
// in his lobby again, introducing DUNGEON CRAWLER DENVER excitedly... make it so that when we change his voice lines,
// they slot into the video properly... Show an overlay for 'Floor One' similar to how the level ups look."
//
// Five shots, one Hiss line each (talkshow_lines.json, rows MC_Intro_01..05, tag MC_INTRO; Tools/gen_talkshow_lines.py).
// Each shot lasts as long as its recording (SourceArt/Voice/NPC/Hiss/VO_MC_Intro_0N.wav, read when the game starts), so a
// new take re-times the whole thing with no rebuild. The server starts it (IntroStartedAt, IntroSeconds, replicated) on a
// fresh Mountain run and holds the round until it ends; every machine plays the same shots from that clock with its own
// camera. At the end the server shows each crawler the FLOOR ONE window, the same System window a level-up uses.

#include "Arcade/DCCArcadeGames.h"
#include "Arcade/DCCSets.h"
#include "Arcade/DCCHissHead.h"
#include "InputCoreTypes.h"
#include "GameFramework/PlayerState.h"
#include "Arcade/DCCWalletComponent.h"
#include "HAL/IConsoleManager.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/Level.h"
#include "Engine/TextRenderActor.h"
#include "Characters/DCCCharacterBase.h"
#include "Dialogue/DCCVoiceLines.h"
#include "Onboarding/DCCOnboardingComponent.h"
#include "Onboarding/DCCOnboardingTypes.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Session/DCCKeepLoaded.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace DCCIntro
{
	struct FShot
	{
		FString Row, Text;
		float Start = 0.0f, Len = 0.0f;
	};

	// The shots in order: which line each says, its camera, and the least it may last whatever the recording (the
	// camera needs time to get where it is going). Kinds: 0 the orbit, 1 the summit, 2 Hiss wide, 3 the crowd,
	// 4 Hiss close, 5 behind this crawler. Line 6 ("Crawlers, I hope you're ready!") was added after 5, so it plays fifth.
	constexpr int32 LineOf[] = { 1, 2, 3, 4, 6, 5 };
	constexpr int32 KindOf[] = { 0, 1, 2, 3, 4, 5 };
	constexpr float MinLen[] = { 9.0f, 8.0f, 6.0f, 8.0f, 6.0f, 3.5f };
	constexpr int32 ShotCount = UE_ARRAY_COUNT(MinLen);

	/** Built once a session from the line list and the recordings on disk. */
	const TArray<FShot>& Shots()
	{
		static TArray<FShot> Out;
		if (!Out.IsEmpty())
		{
			return Out;
		}
		TMap<FString, FString> Texts;
		const FString Candidates[] = {
			FPaths::Combine(FPaths::ProjectDir(), TEXT("SourceArt/Voice/NPC/talkshow_lines.json")),
			FPaths::Combine(FPaths::ProjectDir(), TEXT("Voice/NPC/talkshow_lines.json")),
		};
		for (const FString& Path : Candidates)
		{
			FString Raw;
			TSharedPtr<FJsonObject> Root;
			if (FFileHelper::LoadFileToString(Raw, *Path) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw), Root) && Root.IsValid())
			{
				for (const TSharedPtr<FJsonValue>& Value : Root->GetArrayField(TEXT("lines")))
				{
					const TSharedPtr<FJsonObject> O = Value->AsObject();
					if (O.IsValid() && O->GetStringField(TEXT("tag")) == TEXT("MC_INTRO"))
					{
						Texts.Add(O->GetStringField(TEXT("row")), O->GetStringField(TEXT("text")));
					}
				}
				break;
			}
		}
		float At = 0.0f;
		for (int32 i = 0; i < ShotCount; ++i)
		{
			FShot Shot;
			Shot.Row = FString::Printf(TEXT("MC_Intro_%02d"), LineOf[i]);
			Shot.Text = Texts.FindRef(Shot.Row);
			const FString Wav = DCCVoice::FindLine(TEXT("Hiss"), FName(*Shot.Row));
			float Voice = Wav.IsEmpty() ? 0.0f : DCCVoice::LineSeconds(Wav);
			if (Voice <= 0.0f && !Shot.Text.IsEmpty())
			{
				TArray<FString> Words;
				Shot.Text.ParseIntoArray(Words, TEXT(" "));
				Voice = Words.Num() / 2.6f; // no recording yet: about how long it takes to say
			}
			Shot.Start = At;
			Shot.Len = FMath::Max(MinLen[i], Voice + 0.6f);
			At += Shot.Len;
			Out.Add(Shot);
			UE_LOG(LogTemp, Log, TEXT("[DCC Intro] shot %d %s: %.1f s (voice %.1f s)"), i + 1, *Shot.Row, Shot.Len, Voice);
		}
		return Out;
	}

	float Ease(float U)
	{
		return FMath::InterpEaseInOut(0.0f, 1.0f, FMath::Clamp(U, 0.0f, 1.0f), 2.0f);
	}

	FVector StudioAt(const FVector& O)
	{
		return O + FVector(70000.0f, 70000.0f, 3000.0f); // far off and closed in: nobody sees it from the mountain
	}
}

float ADCCArcadeClimb::IntroLength()
{
	const TArray<DCCIntro::FShot>& Shots = DCCIntro::Shots();
	return Shots.IsEmpty() ? 0.0f : Shots.Last().Start + Shots.Last().Len;
}

bool ADCCArcadeClimb::IsIntroRunning() const
{
	return IntroStartedAt >= 0.0 && ServerTime() < IntroEndsAt();
}

// Server: one crawler's vote to skip. When every crawler in the round has voted, the intro ends now (the same end as if it had
// run out: cameras come home, the FLOOR ONE window follows).
void ADCCArcadeClimb::VoteSkipIntro(APlayerState* Who)
{
	if (!HasAuthority() || !Who || !IsIntroRunning())
	{
		return;
	}
	IntroSkippers.Add(Who->GetPlayerName());
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	int32 Voted = 0;
	for (APlayerController* PC : Players)
	{
		Voted += (PC && PC->PlayerState && IntroSkippers.Contains(PC->PlayerState->GetPlayerName())) ? 1 : 0;
	}
	IntroSkipVotes = Voted;
	UE_LOG(LogTemp, Log, TEXT("[DCC Intro] %s votes to skip (%d of %d)"), *Who->GetPlayerName(), Voted, Players.Num());
	// 2026-12-04 (Zoe: the cutscene loaded differently for each player and the skip "caused issues"): the host's skip, or
	// half the party's, ends it for everyone. Waiting on all six left it running whenever one player missed the prompt.
	const APlayerController* WhoPC = Who->GetPlayerController();
	const bool bHost = WhoPC && WhoPC->IsLocalController();
	IntroSkipNeeded = FMath::Max(1, (Players.Num() + 1) / 2);
	if (bHost || Voted >= IntroSkipNeeded)
	{
		IntroSeconds = FMath::Max(0.0f, float(ServerTime() - IntroStartedAt));
		UE_LOG(LogTemp, Log, TEXT("[DCC Intro] skipped"));
	}
}

void ADCCArcadeClimb::IntroReady(APlayerState* Who)
{
	if (HasAuthority() && Who)
	{
		IntroReadyNames.Add(Who->GetPlayerName());
	}
}

// Server: hold the intro until every machine is loaded (or 25 s), by pushing its start (and the round's clocks) on.
void ADCCArcadeClimb::TickIntroLoad()
{
	if (!bIntroLoadWait || !HasAuthority())
	{
		return;
	}
	const double Now = ServerTime();
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	int32 Ready = 0;
	for (APlayerController* PC : Players)
	{
		Ready += PC && PC->PlayerState && IntroReadyNames.Contains(PC->PlayerState->GetPlayerName()) ? 1 : 0;
	}
	if ((Players.Num() > 0 && Ready >= Players.Num()) || Now - IntroLoadSince > 25.0)
	{
		bIntroLoadWait = false;
		UE_LOG(LogTemp, Log, TEXT("[DCC Intro] loading done after %.1f s (%d of %d ready); the intro starts"), Now - IntroLoadSince, Ready, Players.Num());
		return;
	}
	if (IntroStartedAt < Now + 0.5)
	{
		const double Shift = Now + 1.2 - IntroStartedAt;
		IntroStartedAt += Shift;
		StartedAt += Shift;
		NextRockAt += Shift;
		NextGustAt += Shift;
	}
}

// Server: once it ends, every crawler gets the FLOOR ONE window (a level-up's look).
void ADCCArcadeClimb::TickIntroServer()
{
	if (bIntroEnded || IntroStartedAt < 0.0 || ServerTime() < IntroEndsAt())
	{
		return;
	}
	bIntroEnded = true;
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	for (APlayerController* PC : Players)
	{
		ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		if (Crawler && Crawler->Onboarding)
		{
			FDCCSystemWindowPayload Window;
			Window.Header = FText::FromString(TEXT("FLOOR ONE"));
			Window.Title = FText::FromString(TEXT("The Mountain"));
			Window.Body = FText::FromString(TEXT("Climb it, or go through it. Somebody will press the button at the summit.|When the lava comes, be inside the rock. The cage runs once the top is reached.|Get off this floor alive. The ones who do see the next."));
			Window.Style = EDCCSystemWindowStyle::Reward;
			Crawler->Onboarding->ShowWindow(Window);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Intro] over: FLOOR ONE shown to %d crawler(s)"), Players.Num());
}

void ADCCArcadeClimb::BuildIntroStudio()
{
	if (bIntroStudioBuilt)
	{
		return;
	}
	bIntroStudioBuilt = true;
	const FVector S = DCCIntro::StudioAt(GetActorLocation());
	IntroStudioSpot = S + FVector(-110, 0, 0);
	IntroStudioFace = FVector(1, 0, 0);
	UWorld* World = GetWorld();

	// Hiss, talking with his hands (the rigged lizard and his own talk loop, as at the Den's desk).
	auto PlaceHiss = [this, World]()
	{
		USkeletalMesh* Lizard = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/DCC/Characters/Hiss/Rigged/SK_HissCranson_Ready.SK_HissCranson_Ready"));
		if (!World || !Lizard)
		{
			return;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		// Imported bodies face +Y: turned so he faces IntroStudioFace (the camera).
		const FRotator Facing(0.0f, IntroStudioFace.Rotation().Yaw - 90.0f, 0.0f);
		if (ASkeletalMeshActor* Hiss = World->SpawnActor<ASkeletalMeshActor>(IntroStudioSpot, Facing, Params))
		{
			USkeletalMeshComponent* Body = Hiss->GetSkeletalMeshComponent();
			Body->SetSkeletalMeshAsset(Lizard);
			if (UMaterialInterface* Skin = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DCC/Characters/Hiss/SM_HissLizard/Materials/Hiss_Lizard.Hiss_Lizard")))
			{
				Body->SetMaterial(0, Skin);
			}
			if (UAnimationAsset* Talk = LoadObject<UAnimationAsset>(nullptr, TEXT("/Game/DCC/Characters/Hiss/Rigged/A_Hiss_Talk_Anim.A_Hiss_Talk_Anim")))
			{
				Body->PlayAnimation(Talk, true);
			}
			DCCHissHead::Attach(Body); // gentler nods, and now and then a look into the camera (2026-12-06)
			IntroHiss = Hiss;
		}
	};

	// His real studio (2026-11-30, Zoe: "we had a few nice studio sets for him. Is he using it here?"): the Broadcast
	// Studio pack's round TV studio (Docs/kits.md, "PRIMETIME's studio"), streamed in far off the map. Facing +Y from its
	// middle is the lounge: a white couch, plants, and the big screen behind. Hiss stands in front of the couch, the show's
	// name goes on the screen, and the camera looks at him from the middle of the room.
	// The studio is full of lights; the engine prints a shadow warning over the picture past 16 a pixel.
	if (IConsoleVariable* MaxLights = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.OnePassProjection.MaxLightsPerPixel")))
	{
		MaxLights->Set(32, ECVF_SetByCode);
	}
	DCCSets::FOptions Options;
	Options.RemoveMeshes = { TEXT("SM_BS_Screen") }; // its screens show the Unreal Engine logo; the show's name goes there instead
	TWeakObjectPtr<ADCCArcadeClimb> Self(this);
	ULevelStreamingDynamic* Set = DCCSets::Load(World, TEXT("Studio"), S, FRotator::ZeroRotator, TEXT("DCCIntroStudio"), Options,
		[Self, PlaceHiss](const FBox& Bounds)
		{
			ADCCArcadeClimb* Me = Self.Get();
			UWorld* W = Me ? Me->GetWorld() : nullptr;
			if (!W)
			{
				return;
			}
			const FVector C = Bounds.GetCenter();
			// The set's floor is at its origin, not at the bottom of its bounds (rigs hang below it): measured at his spot
			// from above, down through where the floor should be.
			const FVector Origin = DCCIntro::StudioAt(Me->GetActorLocation());
			float Floor = Origin.Z;
			FHitResult Hit;
			FCollisionQueryParams FloorQuery(SCENE_QUERY_STAT(DCCIntroFloor), true);
			if (W->LineTraceSingleByChannel(Hit, FVector(C.X, C.Y + 230.0f, Origin.Z + 300.0f), FVector(C.X, C.Y + 230.0f, Origin.Z - 300.0f), ECC_Visibility, FloorQuery))
			{
				Floor = Hit.ImpactPoint.Z;
			}
			Me->IntroStudioFace = FVector(0, -1, 0);
			Me->IntroStudioSpot = FVector(C.X, C.Y + 230.0f, Floor);
			// The show's name on the big screen behind the couch.
			FHitResult Screen;
			const FVector Eye(C.X, C.Y, Floor + 330.0f);
			const FVector Wall = W->LineTraceSingleByChannel(Screen, Eye, Eye + FVector(0, 1600.0f, 0), ECC_Visibility) ? Screen.ImpactPoint : Eye + FVector(0, 900.0f, 0);
			Me->IntroStudioExtras.Add(Me->Sign(Wall + FVector(110.0f, -25.0f, 0), -90.0f, TEXT("DUNGEON CRAWLER DENVER"), FColor(255, 200, 80), 42.0f)); // left of the plant
			Me->IntroStudioExtras.Add(Me->Sign(Wall + FVector(110.0f, -25.0f, -65.0f), -90.0f, TEXT("with HISS CRANSON  -  PRIMETIME"), FColor(235, 220, 255), 20.0f));
			Me->Light(Me->IntroStudioSpot + FVector(0, -400.0f, 350.0f), FLinearColor(1.0f, 0.85f, 0.6f), 6000.0f, 1200.0f);
			PlaceHiss();
			Me->IntroStudioShown = -1; // the set came in visible: hide or show it again on the next tick
			UE_LOG(LogTemp, Log, TEXT("[DCC Intro] studio set ready: Hiss at %s, title at %s"), *Me->IntroStudioSpot.ToCompactString(), *Wall.ToCompactString());
		});
	if (Set)
	{
		IntroStudioSet = Set;
		return;
	}

	// No set (the pack is missing): the PRIMETIME desk as it stands in the Den, in a closed room.
	UE_LOG(LogTemp, Warning, TEXT("[DCC Intro] the Studio set would not load; building the plain room"));
	const FLinearColor Plum(0.18f, 0.06f, 0.22f), Night(0.07f, 0.03f, 0.1f), Gold(1.0f, 0.75f, 0.25f);
	Block(S + FVector(0, 0, -15), FVector(1800, 1800, 30), Plum);
	Block(S + FVector(-370, 0, 350), FVector(40, 1800, 760), Night);
	Block(S + FVector(900, 0, 350), FVector(40, 1800, 760), Night);
	Block(S + FVector(0, 900, 350), FVector(1800, 40, 760), Night);
	Block(S + FVector(0, -900, 350), FVector(1800, 40, 760), Night);
	Block(S + FVector(0, 0, 740), FVector(1800, 1800, 30), Night);
	Block(S + FVector(-345, 0, 6), FVector(20, 1800, 12), Gold, 0.0f, false);
	Prop(TEXT("/Game/Dam_city/Meshes/Desk/SM_desk.SM_desk"), S + FVector(20, 0, 0), 90.0f, FVector(220, 110, 0), false);
	Sign(S + FVector(-345, 0, 520), 0.0f, TEXT("DUNGEON CRAWLER DENVER"), FColor(255, 200, 80), 64.0f);
	Sign(S + FVector(-345, 0, 430), 0.0f, TEXT("with HISS CRANSON  -  PRIMETIME"), FColor(235, 220, 255), 26.0f);
	Sign(S + FVector(-345, 430, 330), 0.0f, TEXT("ON AIR"), FColor(255, 60, 70), 30.0f);
	Light(S + FVector(400, 0, 520), FLinearColor(1.0f, 0.85f, 0.6f), 9000.0f, 1600.0f);
	Light(S + FVector(-200, -450, 320), FLinearColor(1.0f, 0.3f, 0.6f), 3000.0f, 800.0f);
	Light(S + FVector(-200, 450, 320), FLinearColor(0.3f, 0.6f, 1.0f), 3000.0f, 800.0f);
	PlaceHiss();
}

// The studio set is 1 km off the mountain and low: from the summit cameras (and from high on the rock in play) it was a
// grey box in the haze. So it is drawn only in the studio shots, and unloaded once the intro is over.
void ADCCArcadeClimb::ShowIntroStudio(bool bShow, bool bUnload)
{
	ULevelStreamingDynamic* Set = IntroStudioSet.Get();
	ULevel* Level = Set ? Set->GetLoadedLevel() : nullptr;
	if (Level)
	{
		for (AActor* Actor : Level->Actors)
		{
			if (Actor)
			{
				Actor->SetActorHiddenInGame(!bShow);
			}
		}
	}
	TArray<TWeakObjectPtr<AActor>> Ours = IntroStudioExtras;
	Ours.Add(IntroHiss);
	for (const TWeakObjectPtr<AActor>& Weak : Ours)
	{
		if (AActor* Actor = Weak.Get())
		{
			Actor->SetActorHiddenInGame(!bShow);
			if (bUnload)
			{
				Actor->Destroy();
			}
		}
	}
	if (bUnload)
	{
		IntroStudioExtras.Reset();
		if (Set)
		{
			DCCSets::Unload(Set);
			UE_LOG(LogTemp, Log, TEXT("[DCC Intro] studio set unloaded"));
		}
		IntroStudioSet.Reset();
		IntroStudioShown = 0;
		return;
	}
	// Not loaded yet: try again next tick (the ready callback also asks for that).
	IntroStudioShown = Level ? int8(bShow) : int8(-1);
}

// Every machine: the camera, the voice, the subtitles, and the frozen player.
void ADCCArcadeClimb::TickIntroClient(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	// The loading card (2026-12-06): this machine tells the server once its shaders are prepared and its textures streamed
	// (checked for at least 2 s, so streaming requests have registered), and never later than 22 s in.
	if (IsIntroLoading() && !bIntroReadySent)
	{
		const double Real = World->GetRealTimeSeconds();
		if (IntroLocalLoadSince < 0.0)
		{
			IntroLocalLoadSince = Real;
		}
		// The bundled cache (none is shipped yet) and, the part that does the work today, the shaders the engine has started
		// preparing for what is in the level (2026-12-08: the card used to read only the first, which is always 0).
		// The learned assets (Session/DCCKeepLoaded) count as shaders here: the card has room for two numbers.
		IntroShadersLeft = DCCKeepLoaded::ShadersLeft() + DCCKeepLoaded::AssetsLeft();
#if WITH_EDITOR
		IntroShadersLeft += GShaderCompilingManager ? GShaderCompilingManager->GetNumRemainingJobs() : 0;
#endif
		IntroTexturesLeft = DCCKeepLoaded::TexturesLeft();
		const double Waited = Real - IntroLocalLoadSince;
		if ((Waited > 2.0 && IntroShadersLeft == 0 && IntroTexturesLeft == 0) || Waited > 22.0)
		{
			if (ADCCCharacterBase* Me = Cast<ADCCCharacterBase>(PC->GetPawn()); Me && Me->Wallet)
			{
				bIntroReadySent = true;
				Me->Wallet->Server_IntroReady();
				UE_LOG(LogTemp, Log, TEXT("[DCC Intro] this machine is ready after %.1f s (shaders %d, textures %d)"), Waited, IntroShadersLeft, IntroTexturesLeft);
			}
		}
	}
	if (!IsIntroRunning())
	{
		if (bIntroLocked)
		{
			ShowIntroStudio(false, /*bUnload=*/true);
			bIntroLocked = false;
			PC->ResetIgnoreMoveInput();
			PC->ResetIgnoreLookInput();
			if (APawn* Pawn = PC->GetPawn())
			{
				PC->SetViewTargetWithBlend(Pawn, 0.8f, VTBlend_EaseInOut, 2.0f);
			}
			if (UAudioComponent* Voice = IntroVoice.Get())
			{
				Voice->Stop();
			}
			IntroSubtitle.Reset();
			IntroBars = 0.0f;
			IntroCardAlpha = 0.0f;
		}
		return;
	}
	const TArray<DCCIntro::FShot>& Shots = DCCIntro::Shots();
	if (Shots.IsEmpty())
	{
		return;
	}
	ACameraActor* Cam = IntroCam.Get();
	if (!bIntroLocked)
	{
		bIntroLocked = true;
		PC->SetIgnoreMoveInput(true);
		PC->SetIgnoreLookInput(true);
		BuildIntroStudio();
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cam = World->SpawnActor<ACameraActor>(GetActorLocation() + FVector(9000, 0, 4000), FRotator::ZeroRotator, Params);
		if (Cam)
		{
			Cam->GetCameraComponent()->SetFieldOfView(60.0f);
			Cam->GetCameraComponent()->bConstrainAspectRatio = false;
			PC->SetViewTarget(Cam);
		}
		IntroCam = Cam;
	}
	if (!Cam)
	{
		return;
	}

	// Holding SPACE votes to skip (once); letting go early starts the hold again.
	if (!bIntroSkipSent)
	{
		// ENTER, not SPACE (2026-12-04): SPACE is also jump, so holding it to skip made crawlers hop about under the cutscene.
		IntroSkipHold = PC->IsInputKeyDown(EKeys::Enter) ? IntroSkipHold + DeltaSeconds : 0.0f;
		if (IntroSkipHold >= IntroSkipHoldSeconds)
		{
			bIntroSkipSent = true;
			if (ADCCCharacterBase* Me = Cast<ADCCCharacterBase>(PC->GetPawn()))
			{
				if (Me->Wallet)
				{
					Me->Wallet->Server_SkipIntro();
				}
			}
		}
	}

	const float T = float(ServerTime() - IntroStartedAt);
	if (T < 0.0f)
	{
		// Still loading: the HUD draws the card over this. The camera waits on the first shot's opening frame.
		IntroSubtitle.Reset();
		IntroBars = 1.0f;
		if (IntroStudioShown != 0)
		{
			ShowIntroStudio(false);
		}
		return;
	}
	int32 K = Shots.Num() - 1;
	for (int32 i = 0; i < Shots.Num(); ++i)
	{
		if (T < Shots[i].Start + Shots[i].Len)
		{
			K = i;
			break;
		}
	}
	const DCCIntro::FShot& Shot = Shots[K];
	const bool bStudioShot = DCCIntro::KindOf[K] == 2 || DCCIntro::KindOf[K] == 4;
	if (IntroStudioShown != int8(bStudioShot))
	{
		ShowIntroStudio(bStudioShot);
	}
	if (K != IntroShot)
	{
		IntroShot = K;
		IntroSubtitle = Shot.Text;
		if (UAudioComponent* Old = IntroVoice.Get())
		{
			Old->Stop();
		}
		const FString Wav = DCCVoice::FindLine(TEXT("Hiss"), FName(*Shot.Row));
		if (!Wav.IsEmpty())
		{
			if (UAudioComponent* Voice = DCCVoice::Play2D(this, Wav, 1.3f)) // centred, like a narrator
			{
				IntroVoice = Voice;
			}
		}
		UE_LOG(LogTemp, Log, TEXT("[DCC Intro] shot %d at %.1f s"), K + 1, T);
	}
	const float U = DCCIntro::Ease((T - Shot.Start) / FMath::Max(0.1f, Shot.Len));
	const FVector O = GetActorLocation();
	FVector At = Cam->GetActorLocation();
	FVector Look = O + FVector(0, 0, TopZ * 0.5f);

	// Where the crawlers wait: this player, and the crowd round them.
	const APawn* Pawn = PC->GetPawn();
	const FVector P = Pawn ? Pawn->GetActorLocation() : O + FVector(WideHalf + 2500.0f, 0, 100);
	// The rivals wait in groups on every side now, so the crowd is the group nearest this player, not all of them.
	TArray<FVector> Rivals;
	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		if (It->IsRivalCrawler() && FVector::Dist2D(It->GetActorLocation(), O) < WideHalf + 4000.0f && It->GetActorLocation().Z - O.Z < 800.0f)
		{
			Rivals.Add(It->GetActorLocation());
		}
	}
	FVector Crowd = P;
	if (!Rivals.IsEmpty())
	{
		FVector Nearest = Rivals[0];
		for (const FVector& R : Rivals)
		{
			Nearest = FVector::DistSquared(R, P) < FVector::DistSquared(Nearest, P) ? R : Nearest;
		}
		Crowd = FVector::ZeroVector;
		int32 InCrowd = 0;
		for (const FVector& R : Rivals)
		{
			if (FVector::Dist(R, Nearest) < 2500.0f)
			{
				Crowd += R;
				++InCrowd;
			}
		}
		Crowd /= float(FMath::Max(1, InCrowd));
	}
	const FVector Out = (Crowd - O).GetSafeNormal2D().IsNearlyZero() ? FVector(1, 0, 0) : (Crowd - O).GetSafeNormal2D();
	const FVector Side(-Out.Y, Out.X, 0.0f);

	switch (DCCIntro::KindOf[K])
	{
	case 0: // a slow orbit, low to high
	{
		const float A = FMath::DegreesToRadians(FMath::Lerp(-40.0f, 80.0f, U));
		At = O + FVector(FMath::Cos(A), FMath::Sin(A), 0.0f) * 13000.0f + FVector(0, 0, FMath::Lerp(4000.0f, 18000.0f, U)); // inside the ring of range shells (one-sided, ~300 m out): never seen from behind
		Look = O + FVector(0, 0, FMath::Lerp(11000.0f, 19000.0f, U)); // far enough out to see the whole peak
		break;
	}
	case 1: // round the summit, closing in on the button
	{
		const float A = FMath::DegreesToRadians(FMath::Lerp(80.0f, 200.0f, U));
		At = O + FVector(FMath::Cos(A), FMath::Sin(A), 0.0f) * FMath::Lerp(7000.0f, 3200.0f, U) + FVector(0, 0, TopZ + FMath::Lerp(3000.0f, 900.0f, U));
		Look = O + FVector(0, 0, TopZ);
		break;
	}
	case 2: // Hiss in his studio, a slow push in
	{
		const FVector Across(-IntroStudioFace.Y, IntroStudioFace.X, 0.0f);
		At = IntroStudioSpot + IntroStudioFace * FMath::Lerp(600.0f, 460.0f, U) + Across * FMath::Lerp(110.0f, 30.0f, U) + FVector(0, 0, 150.0f); // inside the room from the first frame, low: his face is downturned
		Look = IntroStudioSpot + FVector(0, 0, 215.0f); // Hiss and the whole title over him
		break;
	}
	case 4: // back to Hiss, close, for the hype
	{
		const FVector Across(-IntroStudioFace.Y, IntroStudioFace.X, 0.0f);
		At = IntroStudioSpot + IntroStudioFace * FMath::Lerp(300.0f, 250.0f, U) - Across * FMath::Lerp(90.0f, 50.0f, U) + FVector(0, 0, 105.0f);
		Look = IntroStudioSpot + FVector(0, 0, 165.0f); // from below, up into his face
		break;
	}
	case 3: // down from the sky behind this crawler, over their shoulder, onto the crowd and the mountain
	{
		const FVector Back = (P - Crowd).GetSafeNormal2D().IsNearlyZero() ? Out : (P - Crowd).GetSafeNormal2D();
		const FVector BackSide(-Back.Y, Back.X, 0.0f);
		const FVector From = P + Back * 3500.0f + FVector(0, 0, 4500.0f);
		const FVector To = P + Back * 700.0f + BackSide * 200.0f + FVector(0, 0, 800.0f);
		At = FMath::Lerp(From, To, U);
		Look = FMath::Lerp(O + FVector(0, 0, 9000.0f), FMath::Lerp(P, Crowd, 0.6f) + FVector(0, 0, 200.0f), U);
		break;
	}
	default: // in behind this crawler, ready to go
	{
		const FVector Back = (P - Crowd).GetSafeNormal2D().IsNearlyZero() ? Out : (P - Crowd).GetSafeNormal2D();
		const FVector BackSide(-Back.Y, Back.X, 0.0f);
		const FVector Fwd = Pawn ? Pawn->GetActorForwardVector().GetSafeNormal2D() : -Back;
		const FVector From = P + Back * 700.0f + BackSide * 200.0f + FVector(0, 0, 800.0f);
		const FVector To = P - Fwd * 420.0f + FVector(0, 0, 190.0f);
		At = FMath::Lerp(From, To, U);
		Look = FMath::Lerp(FMath::Lerp(P, Crowd, 0.6f) + FVector(0, 0, 200.0f), P + Fwd * 1200.0f + FVector(0, 0, 150.0f), U);
		break;
	}
	}
	// Near the ground the camera must not end up inside the fort or the rock: traced out from this crawler, who stands
	// in the open, against the set only, and kept in front of anything in the way. (The orbit and the summit look at
	// the mountain's middle, which is rock, so they are not traced.)
	if (DCCIntro::KindOf[K] == 3 || DCCIntro::KindOf[K] == 5)
	{
		const FVector Anchor = P + FVector(0, 0, 150.0f);
		FHitResult Block;
		FCollisionQueryParams Ignore(SCENE_QUERY_STAT(DCCIntroCam), false);
		if (Pawn) { Ignore.AddIgnoredActor(Pawn); }
		if (World->LineTraceSingleByObjectType(Block, Anchor, At, FCollisionObjectQueryParams(ECC_WorldStatic), Ignore))
		{
			At = Block.ImpactPoint + (Anchor - At).GetSafeNormal() * 60.0f;
		}
	}
	Cam->SetActorLocationAndRotation(At, (Look - At).Rotation());
	// The bars come in over the first second and go in the last; the card fades up in the last shot.
	const float Total = IntroSeconds > 0.0f ? IntroSeconds : IntroLength();
	IntroBars = FMath::Clamp(FMath::Min(T / 1.0f, (Total - T) / 1.0f), 0.0f, 1.0f);
	IntroCardAlpha = K == Shots.Num() - 1 ? FMath::Clamp((T - Shot.Start) / 0.6f, 0.0f, 1.0f) * FMath::Clamp((Total - T) / 0.4f, 0.0f, 1.0f) : 0.0f;
}

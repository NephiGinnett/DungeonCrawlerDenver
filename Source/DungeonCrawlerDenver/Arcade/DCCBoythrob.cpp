// BOYTHROB: the boy band's stage show (see DCCBoythrob.h). 2026-12-03.

#include "Arcade/DCCBoythrob.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture.h"
#include "InputCoreTypes.h"
#include "GameFramework/PlayerState.h"
#include "Components/TextRenderComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "Arcade/DCCWalletComponent.h"
#include "Arcade/DCCArcade.h"

#include "Animation/AnimSequenceBase.h"
#include "Animation/SkeletalMeshActor.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Characters/DCCRetargetFix.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "FileMediaSource.h"
#include "HAL/FileManager.h"
#include "MediaPlayer.h"
#include "MediaSoundComponent.h"
#include "MediaTexture.h"
#include "Misc/Paths.h"
#include "Net/UnrealNetwork.h"
#include "Styling/SlateBrush.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace DCCBoythrob
{
	const TCHAR* Clip(const TCHAR* Short)
	{
		static TMap<FString, FString> Paths;
		FString& P = Paths.FindOrAdd(Short);
		if (P.IsEmpty())
		{
			P = FString::Printf(TEXT("/Game/DCC/Characters/Shared/AnimsFixed/%s.%s"), Short, Short);
		}
		return *P;
	}
	const TCHAR* Walk = TEXT("A_DCC_DW_Walking");
	const TCHAR* Solo = TEXT("A_DCC_DW_CallGesture");     // singing out to the house
	const TCHAR* Duet = TEXT("A_DCC_AO_AgreeGesture");    // two or three at the front, together
	const TCHAR* Backup = TEXT("A_DCC_HW_AgreeGesture");  // the rest, keeping time behind the singer
	const TCHAR* Idle = TEXT("A_DCC_OA_Alert");
	const FLinearColor Colours[6] = { {1.0f, 0.25f, 0.6f}, {0.25f, 0.6f, 1.0f}, {1.0f, 0.82f, 0.35f}, {0.6f, 0.3f, 1.0f},
		{0.25f, 1.0f, 0.8f}, {1.0f, 0.45f, 0.2f} };
	// The screen's own colours, matched to Zoe's backdrops: hot pink, orchid, blush, lavender, peach, rose.
	const FLinearColor ScreenColours[6] = { {1.0f, 0.3f, 0.65f}, {0.85f, 0.35f, 1.0f}, {1.0f, 0.62f, 0.78f}, {0.62f, 0.42f, 1.0f},
		{1.0f, 0.72f, 0.6f}, {1.0f, 0.42f, 0.55f} };
	// What the crowd does: bouncing and gesturing on verses, dancing on the group lines.
	const TCHAR* FanCalm[] = { TEXT("A_DCC_AO_AgreeGesture"), TEXT("A_DCC_HW_AgreeGesture"), TEXT("A_DCC_OA_Alert"), TEXT("A_DCC_DW_CallGesture") };
	const TCHAR* FanWild[] = { TEXT("A_DCC_HW_BoomDance"), TEXT("A_DCC_DW_CardioDance"), TEXT("A_DCC_AO_AllNightDance"), TEXT("A_DCC_AO_AirSquat"),
		TEXT("A_DCC_AO_SpinJump"), TEXT("A_DCC_HW_AgreeGesture") };
}

namespace DCCBoythrob
{
	// THE GROOVE (2026-12-03, Zoe: "characters need to have a little bounce in their step and standing. Right now they're a bit
	// complacent for an upbeat music video"). Every body on stage and in the house bounces on the song's beat (112 BPM, the
	// same clock the lights and screen kick on): down on the beat, up between, with a squash as they land and a side-to-side
	// sway over two beats. Energy 0..1 scales it: a verse is a nod, a chorus is a bounce, the pit jumps.
	constexpr float BeatSeconds = 60.0f / 112.0f;
	void Groove(float T, float Energy, float Seed, float& OutLift, float& OutRoll, FVector& OutScale)
	{
		const float P = FMath::Fmod(FMath::Max(0.0f, T), BeatSeconds) / BeatSeconds;
		const float Up = FMath::Sin(PI * P);                     // 0 on the beat, 1 between beats
		const float Land = FMath::Exp(-P * 7.0f);                // the knee-bend just after each beat
		OutLift = Energy * 14.0f * Up * Up;
		const float Two = FMath::Fmod(FMath::Max(0.0f, T) + Seed * BeatSeconds, 2.0f * BeatSeconds) / (2.0f * BeatSeconds);
		OutRoll = Energy * 4.0f * FMath::Sin(2.0f * PI * Two);
		const float Squash = 0.045f * Energy * Land;
		OutScale = FVector(1.0f + Squash * 0.5f, 1.0f + Squash * 0.5f, 1.0f - Squash);
	}
	// How hard each section grooves.
	float SectionEnergy(const TCHAR* Name)
	{
		const FString S(Name);
		if (S.Contains(TEXT("Chorus")) || S == TEXT("Tag")) { return 1.0f; }
		if (S.StartsWith(TEXT("Pre"))) { return 0.8f; }
		if (S.StartsWith(TEXT("Verse"))) { return 0.65f; }
		return 0.5f; // intro, bridge, outro
	}
}

ADCCBoythrobShow::ADCCBoythrobShow()
{
	PrimaryActorTick.bCanEverTick = true;
	Title = TEXT("BOYTHROB");
}

// Left to right as the house sees them. Zoe and Scott in the middle: they open and they carry the most lines.
const TArray<FName>& ADCCBoythrobShow::Band()
{
	static const TArray<FName> Names = { TEXT("Marcel"), TEXT("Kyle"), TEXT("Zoe"), TEXT("Scott"), TEXT("Vaughn"), TEXT("CJ") };
	return Names;
}

// Zoe's section times (2026-12-02): Verse 1 0:26, Pre-Chorus 0:43, Chorus 1 0:52, Verse 2 1:19, Pre-Chorus 2 1:35, Chorus 2 1:44,
// Bridge 2:02, Final Chorus 2:18 to 3:01, Outro 3:06.
const TArray<ADCCBoythrobShow::FSection>& ADCCBoythrobShow::Sections()
{
	static const TArray<FSection> S = {
		{ TEXT("Intro"), 0.0f, TEXT("A_DCC_OA_Alert"), 0 },
		{ TEXT("Verse 1"), 26.0f, TEXT("A_DCC_HW_AgreeGesture"), 1 },
		{ TEXT("Pre-Chorus"), 43.0f, TEXT("A_DCC_AO_AgreeGesture"), 2 },
		{ TEXT("Chorus 1"), 52.0f, TEXT("A_DCC_DW_CardioDance"), 0 },
		{ TEXT("Verse 2"), 79.0f, TEXT("A_DCC_HW_AgreeGesture"), 1 },
		{ TEXT("Pre-Chorus 2"), 95.0f, TEXT("A_DCC_AO_AgreeGesture"), 2 },
		{ TEXT("Chorus 2"), 104.0f, TEXT("A_DCC_HW_BoomDance"), 3 },
		{ TEXT("Bridge"), 122.0f, TEXT("A_DCC_OA_Alert"), 1 },
		{ TEXT("Final Chorus"), 138.0f, TEXT("A_DCC_AO_AllNightDance"), 3 },
		{ TEXT("Tag"), 181.0f, TEXT("A_DCC_DW_CardioDance"), 0 },
		{ TEXT("Outro"), 186.0f, TEXT("A_DCC_Wave"), 0 },
	};
	return S;
}

// Who sings when: Zoe's assignments (2026-12-02, SourceArt/Boythrob/lyrics.json), with each line placed by eye inside its section.
const TArray<ADCCBoythrobShow::FCue>& ADCCBoythrobShow::Cues()
{
	static TArray<FCue> C;
	if (C.Num() == 0)
	{
		auto Add = [](float At, std::initializer_list<const TCHAR*> Who)
		{
			FCue Cue;
			Cue.At = At;
			for (const TCHAR* W : Who) { Cue.Singers.Add(FName(W)); }
			const TArray<FSection>& S = Sections();
			for (int32 i = S.Num() - 1; i >= 0; --i) { if (At >= S[i].At) { Cue.Section = i; break; } }
			C.Add(Cue);
		};
		Add(0.0f, {});
		Add(11.0f, { TEXT("Scott"), TEXT("Zoe") });   // Hey, hey
		Add(18.0f, { TEXT("Scott") });                // We're still here
		Add(26.0f, { TEXT("Scott") });                // You said the hillside...
		Add(34.5f, { TEXT("Kyle") });                 // I watched you trace the lines...
		Add(40.5f, { TEXT("Scott"), TEXT("Kyle"), TEXT("Zoe") }); // changing just as slow
		Add(43.0f, {});                               // We keep our hands together
		Add(45.8f, { TEXT("Scott") });                // Together
		Add(47.4f, {});                               // Even when the ground gives way / We stay
		Add(52.0f, {});                               // If the mountain's coming down...
		Add(58.6f, { TEXT("Kyle") });                 // let it turn us toward each other
		Add(62.0f, {});                               // Every heart can feel the weight... Five, one,
		Add(70.5f, { TEXT("Vaughn") });               // all in time,
		Add(72.2f, {});                               // we're not alone here
		Add(75.5f, { TEXT("Vaughn") });               // We're not alone here
		Add(79.0f, { TEXT("Zoe") });                  // You laugh, then look away...
		Add(87.0f, { TEXT("Marcel") });               // The world can shift...
		Add(92.6f, { TEXT("Zoe"), TEXT("Marcel") });  // kind we get to tell
		Add(95.0f, {});                               // We keep our hands together
		Add(97.8f, { TEXT("Vaughn") });               // Together
		Add(99.3f, { TEXT("Zoe") });                  // Even when the ground gives way
		Add(102.2f, { TEXT("Marcel") });              // We stay
		Add(104.0f, {});                              // Chorus 2, everyone
		Add(122.0f, { TEXT("Zoe") });                 // I feel the fear, I feel the wonder
		Add(125.8f, { TEXT("Vaughn") });              // We feel it too
		Add(127.6f, { TEXT("Zoe") });                 // If all we know is changing under
		Add(131.2f, {});                              // I'll stand with you
		Add(133.6f, { TEXT("Zoe") });                 // A little care can carry farther / Than we can see
		Add(138.0f, {});                              // Final chorus
		Add(144.4f, { TEXT("Scott") });               // let it turn us toward each other
		Add(147.8f, {});                              // Every heart... Five, one,
		Add(156.4f, { TEXT("Kyle") });                // all in time, we're not alone here
		Add(160.0f, {});                              // If the mountain's coming down, keep reaching for me...
		Add(181.0f, {});
		Add(186.0f, {});                              // Five, one / Still together
		// CJ's features (Zoe, 2026-12-03: "CJ never seems to get a spotlight but he should! Or he'll complain"). He has no
		// lines in lyrics.json, so he gets the dance breaks: the light finds him and he flips and slides while the band holds.
		auto Feature = [&Add](float At, float Until)
		{
			Add(At, {});
			C.Last().Featured = TEXT("CJ");
			Add(Until, {});
		};
		Feature(5.0f, 10.9f);       // the intro: the hype man, right after the poof
		Feature(112.6f, 117.0f);    // Chorus 2
		Feature(170.0f, 174.5f);    // the last big chorus
		Feature(181.0f, 186.0f);    // the tag
		C.StableSort([](const FCue& A, const FCue& B) { return A.At < B.At; });
	}
	return C;
}

ADCCArcadeArena::FSky ADCCBoythrobShow::GetSky() const
{
	FSky Sky;
	Sky.SunIntensity = 0.02f;
	Sky.SkyIntensity = 0.12f;
	Sky.FogColour = FLinearColor(0.08f, 0.04f, 0.12f);
	Sky.FogDensity = 0.002f;
	Sky.ShadeStrength = 0.0f; // the skins as Zoe made them
	return Sky;
}

void ADCCBoythrobShow::GetStartTransforms(TArray<FTransform>& Out) const
{
	// Nobody plays: the crawler waits out of sight at the back of the house.
	for (int32 i = 0; i < 6; ++i)
	{
		Out.Add(FTransform(FRotator::ZeroRotator, GetActorLocation() + FVector(-30000.0f + i * 200.0f, 0.0f, 200.0f)));
	}
}

float ADCCBoythrobShow::Now() const
{
	const UWorld* World = GetWorld();
	return StartedAt < 0.0 || !World ? -1.0f : float(World->GetTimeSeconds() - StartedAt) + StartOffset;
}

void ADCCBoythrobShow::Burst(const TCHAR* System, const FVector& Where, float Scale)
{
	if (UNiagaraSystem* Fx = LoadObject<UNiagaraSystem>(nullptr, System))
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Fx, Where, FRotator::ZeroRotator, FVector(Scale));
	}
}

// The stage, measured rather than assumed: straight-down traces across the venue find the floor and the one big raised area (the
// stage); the house lies from the stage toward the venue's middle. Falls back to the layout read in Blender if the traces miss.
void ADCCBoythrobShow::MeasureVenue(const FBox& B)
{
	UWorld* World = GetWorld();
	const float Floor = B.Min.Z;
	TMap<int32, int32> Heights;
	TArray<FVector> Hits;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BoythrobStage), true);
	for (float X = B.Min.X + 75.0f; X < B.Max.X; X += 150.0f)
	{
		for (float Y = B.Min.Y + 75.0f; Y < B.Max.Y; Y += 150.0f)
		{
			FHitResult Hit;
			if (World->LineTraceSingleByChannel(Hit, FVector(X, Y, Floor + 400.0f), FVector(X, Y, Floor - 50.0f), ECC_Visibility, Query))
			{
				const float Rel = Hit.ImpactPoint.Z - Floor;
				if (Rel > 40.0f && Rel < 160.0f)
				{
					Heights.FindOrAdd(FMath::RoundToInt(Rel / 4.0f))++;
					Hits.Add(Hit.ImpactPoint);
				}
			}
		}
	}
	int32 Best = -1, BestCount = 0;
	for (const TPair<int32, int32>& H : Heights)
	{
		if (H.Value > BestCount) { BestCount = H.Value; Best = H.Key; }
	}
	if (BestCount < 20)
	{
		// The layout read in Blender (2026-12-02): stage top 0.8 m, its front edge on the venue's middle line, the house toward +Y.
		UE_LOG(LogTemp, Warning, TEXT("[DCC Boythrob] the stage was not found by tracing (%d cells); using the Blender layout"), BestCount);
		StageZ = Floor + 80.0f;
		ToAudience = FVector(0, 1, 0);
		StageFront = FVector(B.GetCenter().X, B.GetCenter().Y + 0.0f, StageZ);
	}
	else
	{
		StageZ = Floor + Best * 4.0f;
		FVector Sum = FVector::ZeroVector;
		TArray<FVector> Stage;
		for (const FVector& P : Hits)
		{
			if (FMath::Abs(P.Z - StageZ) < 6.0f) { Stage.Add(P); Sum += P; }
		}
		const FVector C = Sum / FMath::Max(1, Stage.Num());
		ToAudience = (B.GetCenter() - C).GetSafeNormal2D();
		// Snap to the venue's axes: the house is straight out from the stage.
		ToAudience = FMath::Abs(ToAudience.X) > FMath::Abs(ToAudience.Y) ? FVector(FMath::Sign(ToAudience.X), 0, 0) : FVector(0, FMath::Sign(ToAudience.Y), 0);
		float Lo = TNumericLimits<float>::Max(), Hi = -TNumericLimits<float>::Max();
		for (const FVector& P : Stage)
		{
			const float D = FVector::DotProduct(P - C, ToAudience);
			Lo = FMath::Min(Lo, D);
			Hi = FMath::Max(Hi, D);
		}
		StageDepth = FMath::Max(400.0f, Hi - Lo);
		StageFront = FVector(C.X, C.Y, StageZ) + ToAudience * Hi;
		UE_LOG(LogTemp, Log, TEXT("[DCC Boythrob] stage found: %d cells at %.0f cm, front %s, house toward %s, %.0f cm deep"), Stage.Num(),
			StageZ - Floor, *StageFront.ToString(), *ToAudience.ToString(), StageDepth);
	}
	Across = FVector::CrossProduct(FVector::UpVector, ToAudience);
}

void ADCCBoythrobShow::BuildLocal()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const FVector O = GetActorLocation();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// The venue: one baked mesh (all 30 pieces of the Fab model in place), with complex collision so the traces find the stage.
	FBox Bounds(O - FVector(3700, 3000, 0), O + FVector(3700, 3000, 1070));
	if (UStaticMesh* Venue = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DCC/Sets/Venue/VenueBaked/StaticMeshes/VenueBaked.VenueBaked")))
	{
		if (AStaticMeshActor* A = World->SpawnActor<AStaticMeshActor>(O, FRotator::ZeroRotator, Params))
		{
			UStaticMeshComponent* C = A->GetStaticMeshComponent();
			C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(Venue);
			C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			C->SetCollisionResponseToAllChannels(ECR_Block);
			LocalActors.Add(A);
			Bounds = C->Bounds.GetBox();
			UE_LOG(LogTemp, Log, TEXT("[DCC Boythrob] venue bounds %s"), *Bounds.ToString());
			BuildScreen(C);
		}
	}
	// The stage, from the layout measured in Blender (2026-12-03): its top 0.8 m up, its front edge on the venue's origin line,
	// 9 m deep, the house toward +Y. (Tracing for it found the seats: they sit at the same height, and there are more of them.)
	StageZ = Bounds.Min.Z + 80.0f;
	ToAudience = FVector(0, 1, 0);
	Across = FVector::CrossProduct(FVector::UpVector, ToAudience);
	StageFront = FVector(O.X, O.Y, StageZ);
	StageDepth = 900.0f;
	UE_LOG(LogTemp, Log, TEXT("[DCC Boythrob] stage: front %s, house toward +Y"), *StageFront.ToString());

	// The house lights: dim and warm, so the stage carries the show.
	const FVector Mid = StageFront - ToAudience * (StageDepth * 0.5f);
	Light(Mid + FVector(0, 0, 700), FLinearColor(1.0f, 0.85f, 0.75f), 9000.0f, 2600.0f);
	Light(StageFront + ToAudience * 1500.0f + FVector(0, 0, 600), FLinearColor(0.6f, 0.5f, 0.8f), 6000.0f, 2400.0f);
	Light(StageFront + ToAudience * 300.0f + FVector(0, 0, 300), FLinearColor(1.0f, 0.75f, 0.8f), 5000.0f, 1400.0f);
	// A key from the front of house, so the band reads against the bright screen.
	if (ASpotLight* Key = World->SpawnActor<ASpotLight>(StageFront + ToAudience * 900.0f + FVector(0, 0, 650.0f), FRotator::ZeroRotator, Params))
	{
		Key->SpotLightComponent->SetMobility(EComponentMobility::Movable);
		Key->SpotLightComponent->SetLightColor(FLinearColor(1.0f, 0.93f, 0.88f));
		Key->SpotLightComponent->SetIntensity(160000.0f);
		Key->SpotLightComponent->SetAttenuationRadius(3500.0f);
		Key->SpotLightComponent->SetOuterConeAngle(32.0f);
		Key->SpotLightComponent->SetInnerConeAngle(20.0f);
		Key->SetActorRotation((StageFront - ToAudience * 350.0f + FVector(0, 0, 100) - Key->GetActorLocation()).Rotation());
		LocalActors.Add(Key);
	}

	BuildCrowd(Bounds);

	// The band, in costume, in an arc facing the house (the outer two a step further forward).
	const TArray<FName>& Names = Band();
	for (int32 i = 0; i < Names.Num(); ++i)
	{
		const FString Path = FString::Printf(TEXT("/Game/DCC/Characters/Boythrob/%s/SK_Boythrob_%s.SK_Boythrob_%s"), *Names[i].ToString(), *Names[i].ToString(), *Names[i].ToString());
		USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *Path);
		const float Offset = (i - 2.5f) * 230.0f;
		FPerformer P;
		P.Name = Names[i];
		P.Seed = i * 1.7f;
		P.Home = StageFront - ToAudience * (380.0f - FMath::Abs(Offset) * 0.12f) + Across * Offset;
		P.Home.Z = StageZ;
		P.At = P.Home;
		P.Yaw = ToAudience.Rotation().Yaw - 90.0f;
		if (Mesh)
		{
			if (ASkeletalMeshActor* A = World->SpawnActor<ASkeletalMeshActor>(P.Home, FRotator(0.0f, ToAudience.Rotation().Yaw - 90.0f, 0.0f), Params))
			{
				USkeletalMeshComponent* C = A->GetSkeletalMeshComponent();
				C->SetMobility(EComponentMobility::Movable);
				C->SetSkeletalMeshAsset(Mesh);
				C->SetAnimationMode(EAnimationMode::AnimationSingleNode);
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				DCCRetarget::EnsureForMesh(C);
				A->SetActorHiddenInGame(true); // until the poof
				P.Actor = A;
				LocalActors.Add(A);
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[DCC Boythrob] no skin for %s at %s"), *Names[i].ToString(), *Path);
		}
		// A follow spot in the truss for each of them, in their own colour; bright only while they sing.
		if (ASpotLight* S = World->SpawnActor<ASpotLight>(P.Home + ToAudience * 600.0f + FVector(0, 0, 900.0f), FRotator::ZeroRotator, Params))
		{
			S->SpotLightComponent->SetMobility(EComponentMobility::Movable);
			S->SpotLightComponent->SetLightColor(DCCBoythrob::Colours[i]);
			S->SpotLightComponent->SetIntensity(0.0f);
			S->SpotLightComponent->SetAttenuationRadius(2400.0f);
			S->SpotLightComponent->SetOuterConeAngle(14.0f);
			S->SpotLightComponent->SetInnerConeAngle(6.0f);
			S->SpotLightComponent->SetCastShadows(true);
			P.Spot = S;
			LocalActors.Add(S);
		}
		Performers.Add(P);
	}
	for (int32 i = 0; i < Performers.Num(); ++i)
	{
		Performers[i].Mirror = Performers[Performers.Num() - 1 - i].Home;
	}
	// Four coloured washes that sweep the stage from the sides of the truss.
	for (int32 i = 0; i < 4; ++i)
	{
		const float Side = (i % 2 == 0) ? -1.0f : 1.0f;
		const FVector At = StageFront - ToAudience * (i < 2 ? 100.0f : StageDepth * 0.7f) + Across * Side * 1300.0f + FVector(0, 0, 850.0f);
		if (ASpotLight* S = World->SpawnActor<ASpotLight>(At, FRotator::ZeroRotator, Params))
		{
			S->SpotLightComponent->SetMobility(EComponentMobility::Movable);
			S->SpotLightComponent->SetLightColor(DCCBoythrob::Colours[(i * 2 + 1) % 6]);
			S->SpotLightComponent->SetIntensity(60000.0f);
			S->SpotLightComponent->SetAttenuationRadius(3500.0f);
			S->SpotLightComponent->SetOuterConeAngle(24.0f);
			S->SpotLightComponent->SetCastShadows(false);
			Washes.Add(S);
			LocalActors.Add(S);
		}
	}
	if (ACameraActor* C = World->SpawnActor<ACameraActor>(StageFront + ToAudience * 1500.0f + FVector(0, 0, 300), FRotator::ZeroRotator, Params))
	{
		C->GetCameraComponent()->SetFieldOfView(50.0f);
		C->GetCameraComponent()->bConstrainAspectRatio = false;
		Cam = C;
		// The skip prompt, small in the bottom corner of the camera's view (the HUD is off for the show).
		UTextRenderComponent* Prompt = NewObject<UTextRenderComponent>(C);
		Prompt->SetupAttachment(C->GetCameraComponent());
		Prompt->SetRelativeLocationAndRotation(FVector(100.0f, 38.0f, -24.0f), FRotator(0.0f, 180.0f, 0.0f));
		Prompt->SetHorizontalAlignment(EHTA_Right);
		Prompt->SetWorldSize(2.2f);
		Prompt->SetTextRenderColor(FColor(255, 235, 245));
		Prompt->RegisterComponent();
		SkipPrompt = Prompt;
		LocalActors.Add(C);
	}
	const FString T = World->URL.GetOption(TEXT("t="), TEXT("0"));
	StartOffset = FMath::Max(0.0f, FCString::Atof(*T));
	UE_LOG(LogTemp, Log, TEXT("[DCC Boythrob] built: %d performers, starting at %.1f s"), Performers.Num(), StartOffset);
}

void ADCCBoythrobShow::VoteSkip(APlayerState* Who)
{
	if (!HasAuthority() || !Who || bLeaving)
	{
		return;
	}
	Skippers.Add(Who->GetPlayerName());
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	int32 Voted = 0;
	for (APlayerController* PC : Players)
	{
		Voted += (PC && PC->PlayerState && Skippers.Contains(PC->PlayerState->GetPlayerName())) ? 1 : 0;
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Boythrob] %s skips (%d of %d)"), *Who->GetPlayerName(), Voted, Players.Num());
	if (Voted >= Players.Num())
	{
		// Skipping the song goes to the Emperor's cut; skipping that goes home.
		if (bElsewhere) { Leave(); } else { StartElsewhere(); }
	}
}

void ADCCBoythrobShow::Leave()
{
	if (bLeaving || !HasAuthority())
	{
		return;
	}
	bLeaving = true;
	UE_LOG(LogTemp, Log, TEXT("[DCC Boythrob] the show is over: back to the Safe Room"));
	DCCArcade::Travel(GetWorld(), TEXT("Lobby"));
}

void ADCCBoythrobShow::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCBoythrobShow, bElsewhere);
}

void ADCCBoythrobShow::EndPlay(const EEndPlayReason::Type Reason)
{
	CloseElsewhere();
	Super::EndPlay(Reason);
}

FString ADCCBoythrobShow::ElsewherePath()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Movies/Cutscenes/Elsewhere.mp4"));
}

void ADCCBoythrobShow::StartElsewhere()
{
	if (!HasAuthority() || bElsewhere || bLeaving)
	{
		return;
	}
	if (!IFileManager::Get().FileExists(*ElsewherePath()))
	{
		UE_LOG(LogTemp, Warning, TEXT("[DCC Boythrob] no Elsewhere cut at %s: straight home"), *ElsewherePath());
		Leave();
		return;
	}
	bElsewhere = true;
	Skippers.Reset();
	ElsewhereEndsAt = GetWorld()->GetTimeSeconds() + ElsewhereSeconds;
	ForceNetUpdate();
	UE_LOG(LogTemp, Log, TEXT("[DCC Boythrob] Elsewhere...: the Emperor's cut"));
}

// Server: when the song has ended (a beat after its last note), the Emperor's cut plays, then everyone goes back to the Safe
// Room. A test run (?stay) stays put after the song, so stills can be taken at any moment; ?elsewhere starts the cut at once.
void ADCCBoythrobShow::ServerTick(float DeltaSeconds)
{
	const float T = Now();
	if (!bElsewhere && !bLeaving && StartedAt >= 0.0 && GetWorld()->URL.HasOption(TEXT("elsewhere")))
	{
		StartElsewhere();
	}
	if (T > SongSeconds + 2.0f && !bElsewhere && !bLeaving && !GetWorld()->URL.HasOption(TEXT("stay")))
	{
		StartElsewhere();
	}
	if (bElsewhere && !bLeaving && GetWorld()->GetTimeSeconds() > ElsewhereEndsAt && !GetWorld()->URL.HasOption(TEXT("stay")))
	{
		Leave();
	}
}

// Every machine: the cut, full screen over everything, with its own sound. A Slate overlay rather than a plane in the world,
// so the show's lights and exposure never touch the picture.
void ADCCBoythrobShow::TickElsewhere(APlayerController* PC, float DeltaSeconds)
{
	if (!bElsewhereStarted)
	{
		bElsewhereStarted = true;
		bSkipSent = false;
		SkipHold = 0.0f;
		if (UAudioComponent* S = Song.Get())
		{
			S->FadeOut(1.0f, 0.0f);
		}
		CutPlayer = NewObject<UMediaPlayer>(this);
		CutPlayer->PlayOnOpen = true;
		CutPlayer->SetLooping(false);
		CutTexture = NewObject<UMediaTexture>(this);
		CutTexture->AutoClear = true;
		CutTexture->ClearColor = FLinearColor::Black;
		CutTexture->SetMediaPlayer(CutPlayer);
		CutTexture->UpdateResource();
		CutSound = NewObject<UMediaSoundComponent>(this);
		CutSound->bIsUISound = true;
		CutSound->bAllowSpatialization = false;
		CutSound->Channels = EMediaSoundChannels::Stereo;
		CutSound->SetMediaPlayer(CutPlayer);
		CutSound->RegisterComponent();
		CutSound->Start();
		CutSource = NewObject<UFileMediaSource>(this);
		CutSource->SetFilePath(ElsewherePath());
		const bool bOpened = CutPlayer->OpenSource(CutSource);
		UE_LOG(LogTemp, Log, TEXT("[DCC Boythrob] Elsewhere cut opening: %s"), bOpened ? TEXT("ok") : TEXT("FAILED"));

		CutBrush = MakeShared<FSlateBrush>();
		CutBrush->SetResourceObject(CutTexture);
		CutBrush->ImageSize = FVector2D(1280.0f, 720.0f);
		if (GEngine && GEngine->GameViewport)
		{
			CutOverlay = SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
				.BorderBackgroundColor(FLinearColor::Black)
				.Padding(0.0f)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()
					[
						SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
						[
							SNew(SImage).Image(CutBrush.Get())
						]
					]
					+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(32.0f)
					[
						SAssignNew(CutSkipText, STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
						.ColorAndOpacity(FLinearColor(1.0f, 1.0f, 1.0f, 0.7f))
						.Text(FText::FromString(TEXT("HOLD SPACE TO SKIP")))
					]
				];
			GEngine->GameViewport->AddViewportWidgetContent(CutOverlay.ToSharedRef(), 1000);
		}
	}
	ElsewhereClock += DeltaSeconds;
	if (!bSkipSent)
	{
		SkipHold = PC->IsInputKeyDown(EKeys::SpaceBar) ? SkipHold + DeltaSeconds : 0.0f;
		if (SkipHold >= 1.0f)
		{
			bSkipSent = true;
			if (ADCCCharacterBase* Me = Cast<ADCCCharacterBase>(PC->GetPawn()))
			{
				if (Me->Wallet) { Me->Wallet->Server_SkipShow(); }
			}
		}
	}
	if (CutSkipText.IsValid())
	{
		const bool bShow = ElsewhereClock < 4.0f || SkipHold > 0.0f || bSkipSent;
		CutSkipText->SetText(FText::FromString(bSkipSent ? FString(TEXT("SKIPPING WHEN EVERYONE HOLDS SPACE"))
			: FString::Printf(TEXT("HOLD SPACE TO SKIP  %s"), *FString::ChrN(FMath::Clamp(FMath::FloorToInt(SkipHold * 10.0f), 0, 10), TEXT('|')))));
		CutSkipText->SetVisibility(bShow ? EVisibility::HitTestInvisible : EVisibility::Hidden);
	}
}

void ADCCBoythrobShow::CloseElsewhere()
{
	if (CutOverlay.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(CutOverlay.ToSharedRef());
	}
	CutOverlay.Reset();
	CutSkipText.Reset();
	if (CutSound)
	{
		CutSound->Stop();
	}
	if (CutPlayer)
	{
		CutPlayer->Close();
	}
}

void ADCCBoythrobShow::StartShow()
{
	UWorld* World = GetWorld();
	StartedAt = World->GetTimeSeconds();
	if (USoundBase* Track = LoadObject<USoundBase>(nullptr, TEXT("/Game/Songs/Boythrob/MUS_FiveOne_IfTheMountain.MUS_FiveOne_IfTheMountain")))
	{
		Song = UGameplayStatics::SpawnSound2D(this, Track, 1.0f, 1.0f, StartOffset, nullptr, false, false);
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Boythrob] the show starts (%.1f s in)"), StartOffset);
}

void ADCCBoythrobShow::Play(FPerformer& P, const TCHAR* Short, float Rate)
{
	ASkeletalMeshActor* A = P.Actor.Get();
	UAnimationAsset* Anim = LoadObject<UAnimationAsset>(nullptr, DCCBoythrob::Clip(Short));
	if (!A || !Anim || P.Playing == Anim)
	{
		return;
	}
	USkeletalMeshComponent* C = A->GetSkeletalMeshComponent();
	C->PlayAnimation(Anim, true);
	C->SetPlayRate(Rate);
	P.Playing = Anim;
}

void ADCCBoythrobShow::ClientTick(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return;
	}
	// Nobody plays: the crawler is put away, the HUD is off, the show's camera is the view.
	if (APawn* Pawn = PC->GetPawn())
	{
		Pawn->SetActorHiddenInGame(true);
		Pawn->DisableInput(PC);
		if (ACharacter* Body = Cast<ACharacter>(Pawn))
		{
			Body->GetCharacterMovement()->DisableMovement();
		}
	}
	if (AHUD* Hud = PC->GetHUD())
	{
		Hud->bShowHUD = false;
	}
	if (ACameraActor* C = Cam.Get())
	{
		if (PC->GetViewTarget() != C)
		{
			PC->SetViewTarget(C);
		}
	}
	if (bElsewhere)
	{
		TickElsewhere(PC, DeltaSeconds);
		return;
	}
	if (StartedAt < 0.0)
	{
		// A moment for the skins' textures to stream in before the curtain.
		if (World->GetTimeSeconds() > 5.0)
		{
			StartShow();
		}
		return;
	}
	const float T = Now();
	// Holding SPACE for a second votes to skip (Zoe: "Skipable by holding space").
	if (!bSkipSent)
	{
		SkipHold = PC->IsInputKeyDown(EKeys::SpaceBar) ? SkipHold + DeltaSeconds : 0.0f;
		if (SkipHold >= 1.0f)
		{
			bSkipSent = true;
			if (ADCCCharacterBase* Me = Cast<ADCCCharacterBase>(PC->GetPawn()))
			{
				if (Me->Wallet) { Me->Wallet->Server_SkipShow(); }
			}
		}
	}
	if (UTextRenderComponent* Prompt = SkipPrompt.Get())
	{
		const int32 Dots = FMath::Clamp(FMath::FloorToInt(SkipHold * 10.0f), 0, 10);
		Prompt->SetText(FText::FromString(bSkipSent ? FString(TEXT("SKIPPING WHEN EVERYONE HOLDS SPACE"))
			: FString::Printf(TEXT("HOLD SPACE TO SKIP  %s"), *FString::ChrN(Dots, TEXT('|')))));
		Prompt->SetVisibility(T < 6.0f || SkipHold > 0.0f || bSkipSent);
	}
	TickPerformers(DeltaSeconds, T);
	TickCamera(DeltaSeconds, T);
	TickLights(T);
	TickScreen(T);
	TickCrowd(T);
}

// THE CHOREOGRAPHY (2026-12-03, Zoe: "maybe the characters could just do different choreography like crossing back and forth
// or doing a slide or a flip. I think the standing in line and dancing is fantastic but that it should be a stand in we go back
// to rather than the only real choreography"). Group lines in a chorus run an eight-count pattern from the section's start:
// the line, a cross (the two halves swap sides, front and back lanes so they pass), the line, a flip wave down the row, the line,
// a slide wave toward the house, a circle, the line. A featured dancer (CJ) flips and slides on his own while the band holds the
// line. Everything is a pure function of the song clock, so a render is the same every time.
ADCCBoythrobShow::FPose ADCCBoythrobShow::Choreo(int32 i, const FCue& Cue, float T) const
{
	using namespace DCCBoythrob;
	FPose Pose;
	const FPerformer& P = Performers[i];
	const FSection& Sec = Sections()[Cue.Section];
	const float Bar = 8.0f * BeatSeconds;
	const float InSection = FMath::Max(0.0f, T - Sec.At);
	const int32 BarIndex = FMath::FloorToInt(InSection / Bar);
	const float B = FMath::Fmod(InSection, Bar) / BeatSeconds;        // beat within the eight-count, 0..8
	auto Ease = [](float X) { X = FMath::Clamp(X, 0.0f, 1.0f); return X * X * (3.0f - 2.0f * X); };
	auto Window = [](float Beat, float Start, float Length) { return (Beat - Start) / Length; };
	auto Flip = [&](float S)
	{
		if (S <= 0.0f || S >= 1.0f) { return; }
		Pose.Lift += 140.0f * FMath::Sin(PI * S);
		Pose.Spin = -360.0f * Ease(S);
	};
	auto Slide = [&](float S)
	{
		if (S <= 0.0f || S >= 1.0f) { return; }
		const float Arc = FMath::Sin(PI * S);
		Pose.Off += ToAudience * 260.0f * Arc;
		Pose.Lift -= 30.0f * Arc;                 // down on one knee as they slide
		Pose.Spin = 22.0f * Arc;                  // leaning back into it
	};
	if (!Cue.Featured.IsNone())
	{
		// The feature: a flip, then a slide, every four beats, while everyone else holds the line.
		if (Cue.Featured == P.Name)
		{
			const float B4 = FMath::Fmod(B, 4.0f);
			Flip(Window(B4, 0.4f, 1.4f));
			Slide(Window(B4, 2.1f, 1.7f));
		}
		return Pose;
	}
	const FString Name(Sec.Name);
	const bool bChorus = Name.Contains(TEXT("Chorus")) && !Name.StartsWith(TEXT("Pre"));
	if (Cue.Singers.Num() > 0 || !(bChorus || Name.StartsWith(TEXT("Pre"))))
	{
		return Pose; // a sung line, the intro, the bridge, the outro: the line
	}
	static const int32 ChorusPattern[8] = { 0, 1, 0, 3, 0, 2, 4, 0 };
	const int32 Kind = bChorus ? ChorusPattern[BarIndex % 8] : (BarIndex % 2 == 1 ? 2 : 0);
	const int32 N = Performers.Num();
	switch (Kind)
	{
	case 1: // cross: out over two beats, hold two, back over two, hold two
	{
		const float S = B < 2.0f ? Ease(B / 2.0f) : B < 4.0f ? 1.0f : B < 6.0f ? 1.0f - Ease((B - 4.0f) / 2.0f) : 0.0f;
		const float Lane = (i % 2 == 0 ? 1.0f : -1.0f) * 140.0f;
		Pose.Off = (P.Mirror - P.Home) * S + ToAudience * Lane * FMath::Sin(PI * S);
		Pose.bTravel = (B > 0.1f && B < 1.9f) || (B > 4.1f && B < 5.9f);
		break;
	}
	case 2: // slide wave, left to right
		Slide(Window(B, 0.5f + i * 0.6f, 2.2f));
		break;
	case 3: // flip wave, left to right
		Flip(Window(B, 0.5f + i * 0.9f, 1.4f));
		break;
	case 4: // circle: the line wheels once round its middle, flattened to fit the stage
	{
		FVector Centre = FVector::ZeroVector;
		for (const FPerformer& Q : Performers) { Centre += Q.Home; }
		Centre /= FMath::Max(1, N);
		const FVector Rel = P.Home - Centre;
		const float A = FVector::DotProduct(Rel, Across);
		const float Angle = 2.0f * PI * Ease(B / 7.0f);
		Pose.Off = Across * (A * FMath::Cos(Angle) - A) + ToAudience * (A * FMath::Sin(Angle) * 0.35f);
		Pose.bTravel = B > 0.2f && B < 6.8f;
		break;
	}
	default:
		break;
	}
	return Pose;
}

void ADCCBoythrobShow::TickPerformers(float DeltaSeconds, float T)
{
	using namespace DCCBoythrob;
	// The poof: Hiss snaps, and there they are, in costume.
	if (!bPoofed && T >= 0.4f)
	{
		bPoofed = true;
		for (FPerformer& P : Performers)
		{
			if (ASkeletalMeshActor* A = P.Actor.Get())
			{
				A->SetActorHiddenInGame(false);
				// One-shot effects only (the absorption swirl loops forever and buried them in purple).
				Burst(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1.NS_Free_Magic_Hit1"), P.Home + FVector(0, 0, 100), 1.4f);
				Burst(TEXT("/Game/NiagaraExamples/FX_Explosions/NS_Dirt_Explosion_Small.NS_Dirt_Explosion_Small"), P.Home + FVector(0, 0, 10), 0.8f);
			}
		}
	}
	const TArray<FCue>& C = Cues();
	int32 K = 0;
	for (int32 i = 0; i < C.Num(); ++i)
	{
		if (T >= C[i].At) { K = i; }
	}
	const FCue& Cue = C[K];
	const FSection& Sec = Sections()[Cue.Section];
	if (K != LastCue)
	{
		LastCue = K;
		ShotStarted = T;
		// Magic on the downbeat of every chorus line, and big on a chorus's first.
		const bool bChorus = FString(Sec.Name).Contains(TEXT("Chorus")) && !FString(Sec.Name).Contains(TEXT("Pre"));
		if (Cue.Singers.Num() == 0 && bChorus)
		{
			const bool bFirst = Cue.Section != LastSection;
			for (float Side : { -1.0f, 1.0f })
			{
				Burst(TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave"),
					StageFront - ToAudience * 150.0f + Across * Side * 900.0f + FVector(0, 0, 10), bFirst ? 2.2f : 1.2f);
				Burst(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1.NS_Free_Magic_Hit1"),
					StageFront - ToAudience * 150.0f + Across * Side * 1100.0f + FVector(0, 0, 150), bFirst ? 1.6f : 1.0f);
			}
		}
		LastSection = Cue.Section;
	}
	// Where each stands: their place in the line plus the choreography. A singer stays put and the light finds them (Zoe,
	// 2026-12-03: "maybe the light could just shine on them rather than moving forward. Right now some people walk to the front
	// only for a split second before going back to their spots").
	const int32 NSing = Cue.Singers.Num();
	for (int32 Index = 0; Index < Performers.Num(); ++Index)
	{
		FPerformer& P = Performers[Index];
		ASkeletalMeshActor* A = P.Actor.Get();
		if (!A)
		{
			continue;
		}
		const int32 SingIndex = Cue.Singers.IndexOfByKey(P.Name);
		const TCHAR* Part = Sec.GroupClip;
		if (SingIndex != INDEX_NONE)
		{
			Part = NSing == 1 ? Solo : Duet;
		}
		else if (NSing > 0 || !Cue.Featured.IsNone())
		{
			Part = Backup;
		}
		const FPose Pose = Choreo(Index, Cue, T);
		FVector Goal = P.Home + Pose.Off;
		Goal.Z = StageZ;
		// Eased so a move cut short by the next line glides home instead of jumping.
		const FVector Was = P.At;
		P.At = FMath::VInterpConstantTo(P.At, Goal, DeltaSeconds, 1500.0f);
		const FVector Moved = P.At - Was;
		const bool bWalking = Pose.bTravel || Moved.Size2D() > 400.0f * DeltaSeconds;
		// The groove: a singer bounces a little less (they are singing), a walk struts on the beat.
		const float WantEnergy = bWalking ? 0.85f : SectionEnergy(Sec.Name) * (SingIndex != INDEX_NONE ? 0.8f : 1.0f);
		P.Energy = FMath::FInterpTo(P.Energy, WantEnergy, DeltaSeconds, 3.0f);
		float Lift = 0.0f, Roll = 0.0f;
		FVector Squash(1.0f);
		Groove(T, P.Energy, P.Seed, Lift, Roll, Squash);
		if (bWalking && Moved.Size2D() > 1.0f)
		{
			Play(P, Walk, 1.6f);
			P.Yaw = FMath::RInterpTo(FRotator(0.0f, P.Yaw, 0.0f), FRotator(0.0f, Moved.Rotation().Yaw - 90.0f, 0.0f), DeltaSeconds, 10.0f).Yaw;
		}
		else
		{
			Play(P, Part, 1.0f);
			// Face the house, the back line turned a touch toward the middle.
			const FVector Face = (ToAudience * 1000.0f - Across * FVector::DotProduct(P.At - StageFront, Across) * 0.25f).GetSafeNormal2D();
			P.Yaw = FMath::RInterpTo(FRotator(0.0f, P.Yaw, 0.0f), FRotator(0.0f, Face.Rotation().Yaw - 90.0f, 0.0f), DeltaSeconds, 6.0f).Yaw;
		}
		// A flip turns them round the hips, not the feet.
		const FRotator Rot(0.0f, P.Yaw, Roll + Pose.Spin);
		const FVector Hips(0.0f, 0.0f, 95.0f);
		const FVector Pivot = Pose.Spin != 0.0f ? Hips - Rot.RotateVector(Hips) : FVector::ZeroVector;
		A->SetActorLocationAndRotation(P.At + FVector(0.0f, 0.0f, Lift + Pose.Lift) + Pivot, Rot);
		A->SetActorScale3D(Squash);
	}
}

void ADCCBoythrobShow::TickCamera(float DeltaSeconds, float T)
{
	ACameraActor* C = Cam.Get();
	if (!C)
	{
		return;
	}
	const FCue& Cue = Cues()[FMath::Max(0, LastCue)];
	const FSection& Sec = Sections()[Cue.Section];
	const float In = T - ShotStarted;
	const FVector Up = FVector::UpVector;
	const FVector StageMid = StageFront - ToAudience * 300.0f + FVector(0, 0, 140.0f);
	// A singer's cue: a close shot on them (between them, for two or three). A group line: the section's own shot, alternating with
	// a wide one so a long chorus is not one angle.
	FVector Focus = StageMid;
	int32 Want = Sec.Shot;
	if (Cue.Singers.Num() > 0 || !Cue.Featured.IsNone())
	{
		FVector Sum = FVector::ZeroVector;
		int32 N = 0;
		for (const FPerformer& P : Performers)
		{
			if (Cue.Singers.Contains(P.Name) || Cue.Featured == P.Name) { Sum += P.At; ++N; }
		}
		Focus = Sum / FMath::Max(1, N) + FVector(0, 0, 150.0f);
		Want = Cue.Featured.IsNone() ? 4 + (LastCue % 2) : 5; // a feature flips: the wider of the two, so it stays in frame
	}
	else if (LastCue % 2 == 1 && Want != 0)
	{
		Want = 0;
	}
	FVector From;
	float Fov = 50.0f;
	switch (Want)
	{
	case 1: // low hero, centred, pushing in
		From = StageMid + ToAudience * FMath::Lerp(1500.0f, 1300.0f, FMath::Min(1.0f, In / 10.0f)) - Up * 20.0f; // down in the crowd
		Fov = 36.0f;
		break;
	case 2: // from the side of the stage, tracking along the line
		From = StageMid + Across * FMath::Lerp(1300.0f, 1050.0f, FMath::Min(1.0f, In / 8.0f)) + ToAudience * 500.0f + Up * 60.0f;
		Fov = 45.0f;
		break;
	case 3: // the crane: rising and swinging round over the house
	{
		const float A = FMath::DegreesToRadians(FMath::Lerp(-18.0f, 18.0f, FMath::Min(1.0f, In / 14.0f)));
		From = StageMid + (ToAudience * FMath::Cos(A) + Across * FMath::Sin(A)) * 1300.0f + Up * FMath::Lerp(150.0f, 650.0f, FMath::Min(1.0f, In / 12.0f));
		Fov = 52.0f;
		break;
	}
	case 4: // the singer, close, from the front and a little off-centre
		From = Focus + ToAudience * 380.0f + Across * 120.0f - Up * 20.0f;
		Fov = 38.0f;
		break;
	case 5: // the singer, a step wider, with the band behind
		From = Focus + ToAudience * 620.0f - Across * 220.0f + Up * 40.0f;
		Fov = 44.0f;
		break;
	default: // wide from the house, a slow push
		From = StageMid + ToAudience * FMath::Lerp(1700.0f, 1550.0f, FMath::Min(1.0f, In / 12.0f)) + Up * 40.0f; // over the crowd's heads
		Fov = 50.0f;
		break;
	}
	const FVector Look = Want >= 4 ? Focus : StageMid;
	C->SetActorLocationAndRotation(From, (Look - From).Rotation());
	C->GetCameraComponent()->SetFieldOfView(Fov);
	Shot = Want;
}

void ADCCBoythrobShow::TickLights(float T)
{
	const FCue& Cue = Cues()[FMath::Max(0, LastCue)];
	const float Beat = 60.0f / 112.0f;
	for (const FPerformer& P : Performers)
	{
		if (ASpotLight* S = P.Spot.Get())
		{
			const bool bSinging = Cue.Singers.Contains(P.Name) || Cue.Featured == P.Name;
			const bool bSomeoneLit = Cue.Singers.Num() > 0 || !Cue.Featured.IsNone();
			const float Want = bSinging ? 240000.0f : (bSomeoneLit ? 9000.0f : 70000.0f);
			const float Was = S->SpotLightComponent->Intensity;
			S->SpotLightComponent->SetIntensity(FMath::FInterpTo(Was, Want, GetWorld()->GetDeltaSeconds(), 5.0f));
			S->SetActorRotation((P.At + FVector(0, 0, 100) - S->GetActorLocation()).Rotation());
		}
	}
	for (int32 i = 0; i < Washes.Num(); ++i)
	{
		if (ASpotLight* S = Washes[i].Get())
		{
			const float Sweep = FMath::Sin(T * 0.6f + i * 1.3f);
			const FVector Target = StageFront - ToAudience * 350.0f + Across * Sweep * 700.0f;
			S->SetActorRotation((Target - S->GetActorLocation()).Rotation());
			const float Pulse = 0.65f + 0.35f * FMath::Max(0.0f, FMath::Cos(2.0f * PI * FMath::Fmod(T, Beat) / Beat));
			S->SpotLightComponent->SetIntensity(70000.0f * Pulse);
		}
	}
}


// ---- the screen ------------------------------------------------------------------------------------------------------------

void ADCCBoythrobShow::BuildScreen(UStaticMeshComponent* Venue)
{
	UWorld* World = GetWorld();
	UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Megastructure_Scifi_World/Materials/Master/M_emissive.M_emissive"));
	if (!World || !Venue || !Glow)
	{
		return;
	}
	// Black the screens out: their slots (screen1, the big one, screen2, the small one on the side) get a near-black glow.
	const TArray<FName> Slots = Venue->GetMaterialSlotNames();
	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		if (Slots[i].ToString().Contains(TEXT("screen")))
		{
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Glow, this);
			Mid->SetVectorParameterValue(TEXT("Emissive Color"), FLinearColor(0.002f, 0.0f, 0.005f));
			Venue->SetMaterial(i, Mid);
			ScreenMids.Add(Mid);
		}
	}
	// Where the big screen is, read from the model in Blender (2026-12-03): 11.9 x 5.75 m, its face 10.52 m behind the stage's
	// front edge line, 0.93 to 6.68 m up, facing the house. Blender y is Unreal -Y (x100).
	ScreenCentre = Venue->GetComponentLocation() + FVector(0.0f, -1052.0f + 6.0f, (93.0f + 668.0f) * 0.5f);
	const FVector Face = FVector(0, 1, 0); // toward the house
	const FRotator FaceRot = Face.Rotation();
	AActor* Holder = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(ScreenCentre));
	if (!Holder)
	{
		return;
	}
	USceneComponent* Root = NewObject<USceneComponent>(Holder);
	Holder->SetRootComponent(Root);
	Root->RegisterComponent();
	Holder->SetActorLocation(ScreenCentre);
	LocalActors.Add(Holder);
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));

	// Zoe's backdrops across the whole screen, if they are in.
	UMaterialInterface* BackMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DCC/Sets/Venue/Backdrops/M_FiveOneBackdrop.M_FiveOneBackdrop"));
	for (int32 i = 1; i <= 9; ++i)
	{
		const FString Name = FString::Printf(TEXT("/Game/DCC/Sets/Venue/Backdrops/T_Backdrop_%d.T_Backdrop_%d"), i, i);
		if (UTexture* Tex = LoadObject<UTexture>(nullptr, *Name, nullptr, LOAD_Quiet | LOAD_NoWarn))
		{
			Backdrops.Add(Tex);
		}
	}
	if (BackMat && Plane && Backdrops.Num() > 0)
	{
		UStaticMeshComponent* P = NewObject<UStaticMeshComponent>(Holder);
		P->SetStaticMesh(Plane);
		P->SetupAttachment(Root);
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetCastShadow(false);
		P->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f) + FRotator(0.0f, FaceRot.Yaw - 90.0f, 0.0f));
		P->SetRelativeScale3D(FVector(ScreenSize.X / 100.0f, ScreenSize.Y / 100.0f, 1.0f));
		P->SetRelativeLocation(FVector(0, 1, 0));
		BackdropMid = UMaterialInstanceDynamic::Create(BackMat, this);
		BackdropMid->SetTextureParameterValue(TEXT("A"), Backdrops[0]);
		BackdropMid->SetTextureParameterValue(TEXT("B"), Backdrops[0]);
		P->SetMaterial(0, BackdropMid);
		P->RegisterComponent();
		Backdrop = P;
	}

	// The logo: Zoe's image if it is in, glowing text until then.
	UTexture* Logo = LoadObject<UTexture>(nullptr, TEXT("/Game/DCC/Sets/Venue/Logo/T_FiveOneLogo.T_FiveOneLogo"));
	UMaterialInterface* LogoMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DCC/Sets/Venue/Logo/M_FiveOneLogo.M_FiveOneLogo"));
	if (Logo && LogoMat && Plane)
	{
		UStaticMeshComponent* P = NewObject<UStaticMeshComponent>(Holder);
		P->SetStaticMesh(Plane);
		P->SetupAttachment(Root);
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetCastShadow(false);
		// The plane faces +Z; stand it up facing the house, 60% of the screen's height.
		P->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f) + FRotator(0.0f, FaceRot.Yaw - 90.0f, 0.0f));
		const float H = ScreenSize.Y * 0.6f;
		const float Aspect = Logo->GetSurfaceWidth() / FMath::Max(1.0f, Logo->GetSurfaceHeight());
		P->SetRelativeScale3D(FVector(H * Aspect / 100.0f, H / 100.0f, 1.0f));
		P->SetRelativeLocation(FVector(0, 4, 40));
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(LogoMat, this);
		Mid->SetTextureParameterValue(TEXT("Logo"), Logo);
		P->SetMaterial(0, Mid);
		P->RegisterComponent();
		LogoPlane = P;
	}
	else
	{
		UTextRenderComponent* Text = NewObject<UTextRenderComponent>(Holder);
		Text->SetupAttachment(Root);
		Text->SetText(FText::FromString(TEXT("FIVE ONE")));
		Text->SetHorizontalAlignment(EHTA_Center);
		Text->SetVerticalAlignment(EVRTA_TextCenter);
		Text->SetWorldSize(105.0f);
		if (UMaterialInterface* TextMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DCC/Sets/Venue/Backdrops/M_FiveOneText.M_FiveOneText")))
		{
			UMaterialInstanceDynamic* TextMid = UMaterialInstanceDynamic::Create(TextMat, this);
			TextMid->SetScalarParameterValue(TEXT("Glow"), 1.3f);
			Text->SetTextMaterial(TextMid); // glowing, not lit: the stage lights left it grey
		}
		Text->SetTextRenderColor(FColor(255, 120, 200));
		Text->SetRelativeLocationAndRotation(FVector(0, 4, 45), FRotator(0.0f, FaceRot.Yaw, 0.0f));
		Text->RegisterComponent();
		LogoText = Text;
	}
	// The band's name in lights above the screen, glowing and flashing on the beat, with a light of its own that spills
	// pink onto the truss and the back wall.
	{
		UTextRenderComponent* Sign = NewObject<UTextRenderComponent>(Holder);
		Sign->SetupAttachment(Root);
		Sign->SetText(FText::FromString(TEXT("BOYTHROB")));
		Sign->SetHorizontalAlignment(EHTA_Center);
		Sign->SetVerticalAlignment(EVRTA_TextCenter);
		Sign->SetWorldSize(150.0f);
		Sign->SetTextRenderColor(FColor(255, 90, 190));
		if (UMaterialInterface* TextMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DCC/Sets/Venue/Backdrops/M_FiveOneText.M_FiveOneText")))
		{
			UMaterialInstanceDynamic* SignMid = UMaterialInstanceDynamic::Create(TextMat, this);
			SignMid->SetScalarParameterValue(TEXT("Glow"), 1.6f); // enough to glow, not so much the pink burns out to white
			Sign->SetTextMaterial(SignMid);
		}
		// Across the top of the screen, the song title (FIVE ONE) smaller beneath it.
		Sign->SetRelativeLocationAndRotation(FVector(0, 10, ScreenSize.Y * 0.5f - 95.0f), FRotator(0.0f, FaceRot.Yaw, 0.0f));
		Sign->RegisterComponent();
		BandSign = Sign;
		UPointLightComponent* Glow2 = NewObject<UPointLightComponent>(Holder);
		Glow2->SetupAttachment(Root);
		Glow2->SetRelativeLocation(FVector(0, 120, ScreenSize.Y * 0.5f - 95.0f));
		Glow2->SetLightColor(FLinearColor(1.0f, 0.3f, 0.7f));
		Glow2->SetIntensity(20000.0f);
		Glow2->SetAttenuationRadius(1400.0f);
		Glow2->SetCastShadows(false);
		Glow2->RegisterComponent();
		BandSignGlow = Glow2;
	}
	// The equaliser: 24 bars along the bottom of the screen.
	if (Cube)
	{
		const int32 N = 24;
		const float W = ScreenSize.X * 0.9f / N;
		for (int32 i = 0; i < N; ++i)
		{
			UStaticMeshComponent* B = NewObject<UStaticMeshComponent>(Holder);
			B->SetStaticMesh(Cube);
			B->SetupAttachment(Root);
			B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			B->SetCastShadow(false);
			const float X = -ScreenSize.X * 0.45f + (i + 0.5f) * W;
			B->SetRelativeLocation(FVector(X, 3, -ScreenSize.Y * 0.5f + 20.0f));
			B->SetRelativeScale3D(FVector(W * 0.7f / 100.0f, 0.02f, 0.2f));
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Glow, this);
			B->SetMaterial(0, Mid);
			B->RegisterComponent();
			Bars.Add(B);
			BarMids.Add(Mid);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Boythrob] screen: %d slots blacked out, %s logo, %d bars"), ScreenMids.Num(),
		LogoPlane.IsValid() ? TEXT("Zoe's") : TEXT("text"), Bars.Num());
}

void ADCCBoythrobShow::TickScreen(float T)
{
	using namespace DCCBoythrob;
	const float Beat = 60.0f / 112.0f;
	const float Phase = FMath::Fmod(FMath::Max(0.0f, T), Beat) / Beat;
	const float Kick = FMath::Exp(-Phase * 5.0f); // a flash on each beat, fading
	const FCue& Cue = Cues()[FMath::Max(0, LastCue)];
	const bool bGroup = Cue.Singers.Num() == 0;
	for (UMaterialInstanceDynamic* Mid : ScreenMids)
	{
		Mid->SetVectorParameterValue(TEXT("Emissive Color"), FLinearColor(0.002f, 0.0f, 0.005f) * (1.0f + (bGroup ? 3.0f : 1.0f) * Kick));
	}
	// The bars: each its own wobble, all kicked on the beat; the colours roll along the row.
	for (int32 i = 0; i < Bars.Num(); ++i)
	{
		UStaticMeshComponent* B = Bars[i].Get();
		if (!B)
		{
			continue;
		}
		const float Wobble = 0.5f + 0.5f * FMath::Sin(T * (3.1f + (i % 5) * 0.7f) + i * 1.9f);
		const float H = FMath::Lerp(0.15f, bGroup ? 2.6f : 1.4f, FMath::Clamp(Wobble * 0.6f + Kick * 0.7f, 0.0f, 1.0f));
		const FVector S = B->GetRelativeScale3D();
		B->SetRelativeScale3D(FVector(S.X, S.Y, H));
		FVector L = B->GetRelativeLocation();
		L.Z = -ScreenSize.Y * 0.5f + 10.0f + H * 50.0f;
		B->SetRelativeLocation(L);
		const FLinearColor C = ScreenColours[(i / 4 + int32(T * 2.0f)) % 6];
		BarMids[i]->SetVectorParameterValue(TEXT("Emissive Color"), C * (3.0f + 6.0f * Kick));
	}
	if (BackdropMid && Backdrops.Num() > 0)
	{
		// A new image each section, crossfading over 2 s; dim while one crawler sings, brighter on group lines, a flash on the beat.
		const int32 Sec = FMath::Max(0, LastSection);
		if (Sec != BackdropSection)
		{
			UTexture* From = Backdrops[FMath::Max(0, BackdropSection) % Backdrops.Num()];
			BackdropMid->SetTextureParameterValue(TEXT("A"), BackdropSection < 0 ? Backdrops[Sec % Backdrops.Num()].Get() : From);
			BackdropMid->SetTextureParameterValue(TEXT("B"), Backdrops[Sec % Backdrops.Num()]);
			BackdropSection = Sec;
			BackdropFadeAt = T;
		}
		BackdropMid->SetScalarParameterValue(TEXT("Mix"), FMath::SmoothStep(0.0f, 1.0f, (T - BackdropFadeAt) / 2.0f));
		BackdropMid->SetScalarParameterValue(TEXT("Brightness"), (bGroup ? 0.55f : 0.3f) * (1.0f + 0.35f * Kick));
		// Crop the 16:9 image to the screen's wider shape, a little zoomed so it can drift.
		const float Aspect = ScreenSize.X / ScreenSize.Y;
		const float Zoom = 0.85f;
		BackdropMid->SetVectorParameterValue(TEXT("Scale"), FLinearColor(Zoom, Zoom * (16.0f / 9.0f) / Aspect, 0, 0));
		BackdropMid->SetVectorParameterValue(TEXT("Pan"), FLinearColor(0.06f * FMath::Sin(T * 0.11f), 0.03f * FMath::Sin(T * 0.07f + 1.0f), 0, 0));
	}
	if (UTextRenderComponent* Sign = BandSign.Get())
	{
		// Hot pink, flaring white-pink on each beat; on the group lines it also flickers through the screen colours.
		FLinearColor C(1.0f, 0.32f, 0.72f);
		if (bGroup && Phase < 0.12f)
		{
			C = ScreenColours[int32(T / Beat) % 6];
		}
		C = FMath::Lerp(C, FLinearColor(1.0f, 0.85f, 0.95f), 0.45f * Kick);
		Sign->SetTextRenderColor(C.ToFColor(true));
		if (UPointLightComponent* L = BandSignGlow.Get())
		{
			L->SetLightColor(C);
			L->SetIntensity(14000.0f + 26000.0f * Kick);
		}
	}
	if (UTextRenderComponent* Text = LogoText.Get())
	{
		const float Pulse = 0.75f + 0.25f * Kick;
		Text->SetTextRenderColor(FLinearColor(1.0f * Pulse, 0.62f * Pulse, 0.85f * Pulse).ToFColor(true));
		Text->SetWorldSize(105.0f * (1.0f + 0.04f * Kick));
	}
}


// ---- the crowd -------------------------------------------------------------------------------------------------------------

void ADCCBoythrobShow::BuildCrowd(const FBox& Bounds)
{
	UWorld* World = GetWorld();
	TArray<USkeletalMesh*> Bodies;
	for (int32 n = 400; n <= 420; ++n)
	{
		const FString Path = FString::Printf(TEXT("/Game/DCC/Characters/Rivals/R%d/SK_Rival_%d.SK_Rival_%d"), n, n, n);
		if (USkeletalMesh* M = LoadObject<USkeletalMesh>(nullptr, *Path, nullptr, LOAD_Quiet | LOAD_NoWarn))
		{
			Bodies.Add(M);
		}
	}
	if (!World || Bodies.Num() == 0)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const float FaceYaw = (-ToAudience).Rotation().Yaw - 90.0f;
	FRandomStream R(5150);
	auto Place = [&](const FVector& Spot, bool bPit)
	{
		// Stand them on whatever is under the spot: the pit floor, or a seating step.
		FHitResult Hit;
		FCollisionQueryParams Q(TEXT("BoythrobCrowd"), true);
		if (!World->LineTraceSingleByChannel(Hit, Spot + FVector(0, 0, 1200), FVector(Spot.X, Spot.Y, Bounds.Min.Z - 50.0f), ECC_Visibility, Q))
		{
			return;
		}
		if (bPit && Hit.ImpactPoint.Z > StageZ - 40.0f)
		{
			return; // that is the stage, or a seat, not the pit
		}
		FFan F;
		F.Seed = R.RandRange(0, 100000);
		const FRotator Rot(0.0f, FaceYaw + R.FRandRange(-18.0f, 18.0f), 0.0f);
		if (ASkeletalMeshActor* A = World->SpawnActor<ASkeletalMeshActor>(Hit.ImpactPoint, Rot, Params))
		{
			USkeletalMeshComponent* C = A->GetSkeletalMeshComponent();
			C->SetMobility(EComponentMobility::Movable);
			C->SetSkeletalMeshAsset(Bodies[R.RandRange(0, Bodies.Num() - 1)]);
			C->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false);
			C->bVisibleInRayTracing = false;
			C->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
			C->bEnableUpdateRateOptimizations = true;
			A->SetActorScale3D(FVector(R.FRandRange(0.93f, 1.05f)));
			DCCRetarget::EnsureForMesh(C);
			F.Actor = A;
			F.Base = Hit.ImpactPoint;
			F.Facing = Rot;
			F.bPit = bPit;
			LocalActors.Add(A);
			Crowd.Add(F);
		}
	};
	// The pit: loose rows between the stage's lip and the camera's wide position, thinning toward the back.
	for (float Y = 240.0f; Y < 2200.0f; Y += 170.0f)
	{
		const float Width = FMath::Lerp(1500.0f, 1900.0f, (Y - 230.0f) / 1970.0f);
		const bool bLane = Y > 1050.0f && Y < 1600.0f; // the cameras' spot, an aisle up the middle: leave it clear
		for (float X = -Width; X <= Width; X += 150.0f)
		{
			if (bLane && FMath::Abs(X) < 380.0f)
			{
				continue;
			}
			if (R.FRand() < 0.35f)
			{
				continue; // gaps, so it reads as people and not a grid
			}
			Place(StageFront + FVector(X + R.FRandRange(-30.0f, 30.0f), Y + R.FRandRange(-30.0f, 30.0f), 0.0f), true);
		}
	}
	// The seats: every other row, mostly full.
	for (float Y = 2450.0f; Y < 3550.0f; Y += 260.0f)
	{
		for (float X = -2600.0f; X <= 2600.0f; X += 190.0f)
		{
			if (R.FRand() < 0.45f)
			{
				continue;
			}
			Place(StageFront + FVector(X, Y, 0.0f), false);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Boythrob] crowd: %d fans"), Crowd.Num());
}

void ADCCBoythrobShow::TickCrowd(float T)
{
	using namespace DCCBoythrob;
	if (Crowd.Num() == 0)
	{
		return;
	}
	const FCue& Cue = Cues()[FMath::Max(0, LastCue)];
	const bool bGroup = Cue.Singers.Num() == 0 && T > 8.0f;
	const int32 Sec = FMath::Max(0, LastSection);
	// The house bounces too: the pit jumps on group lines, the seats bob. Only fans on screen, so a big house stays cheap.
	{
		const float Base = SectionEnergy(Sections()[Sec].Name) * (bGroup ? 1.0f : 0.6f);
		for (FFan& F : Crowd)
		{
			ASkeletalMeshActor* A = F.Actor.Get();
			if (!A || !A->WasRecentlyRendered(0.2f))
			{
				continue;
			}
			float Lift = 0.0f, Roll = 0.0f;
			FVector Squash(1.0f);
			Groove(T, Base * (F.bPit ? (bGroup ? 1.6f : 0.9f) : 0.5f), float(F.Seed % 7) * 0.31f, Lift, Roll, Squash);
			A->SetActorLocationAndRotation(F.Base + FVector(0.0f, 0.0f, Lift), F.Facing + FRotator(0.0f, 0.0f, Roll));
		}
	}
	if (Sec == CrowdSection && bGroup == CrowdGroup)
	{
		return;
	}
	CrowdSection = Sec;
	CrowdGroup = bGroup;
	// A new move for everyone, each chosen from their own seed, so the house never moves as one.
	for (FFan& F : Crowd)
	{
		ASkeletalMeshActor* A = F.Actor.Get();
		if (!A)
		{
			continue;
		}
		FRandomStream R(F.Seed + Sec * 131 + (bGroup ? 7 : 0));
		const TCHAR* Short = bGroup ? FanWild[R.RandRange(0, UE_ARRAY_COUNT(FanWild) - 1)] : FanCalm[R.RandRange(0, UE_ARRAY_COUNT(FanCalm) - 1)];
		UAnimationAsset* Anim = LoadObject<UAnimationAsset>(nullptr, Clip(Short));
		if (!Anim || Anim == F.Playing)
		{
			continue;
		}
		USkeletalMeshComponent* C = A->GetSkeletalMeshComponent();
		C->PlayAnimation(Anim, true);
		C->SetPlayRate(R.FRandRange(0.85f, 1.15f));
		if (const UAnimSequenceBase* Seq = Cast<UAnimSequenceBase>(Anim))
		{
			C->SetPosition(R.FRandRange(0.0f, Seq->GetPlayLength()), false);
		}
		F.Playing = Anim;
	}
}

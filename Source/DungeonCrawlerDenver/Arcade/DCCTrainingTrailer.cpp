#include "Arcade/DCCTrainingTrailer.h"

#include "Animation/AnimSequence.h"
#include "Animation/SkeletalMeshActor.h"
#include "Arcade/DCCArcadeGames.h"
#include "Arcade/DCCTalkShowHost.h"
#include "Arcade/DCCTraining.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCEnemyCharacter_Wildlife.h"
#include "Characters/DCCRetargetFix.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Onboarding/DCCOnboardingComponent.h"
#include "UI/DCCFloatingText.h"
#include "UI/DCCHUD.h"
#include "UnrealClient.h"

namespace
{
	float Ease(float A) { return FMath::SmoothStep(0.0f, 1.0f, FMath::Clamp(A, 0.0f, 1.0f)); }
	float Phase(float T, float Start, float End) { return FMath::Clamp((T - Start) / (End - Start), 0.0f, 1.0f); }

#define DCC_CLIP(Name) TEXT("/Game/DCC/Characters/Shared/AnimsFixed/" Name "." Name)
	const TCHAR* Walk = DCC_CLIP("A_DCC_DW_Walking");
	const TCHAR* Run = DCC_CLIP("A_DCC_OA_Running");
	const TCHAR* Idle = DCC_CLIP("A_DCC_GS_Idle");
	const TCHAR* Slash = DCC_CLIP("A_DCC_Slash");
	const TCHAR* Overhead = DCC_CLIP("A_DCC_Overhead");
	const TCHAR* Stab = DCC_CLIP("A_DCC_Stab");
	const TCHAR* Climb = DCC_CLIP("A_DCC_ClimbLoop");
	const TCHAR* Ring = DCC_CLIP("A_DCC_DW_CallGesture");
	const TCHAR* Alert = DCC_CLIP("A_DCC_OA_Alert");
	const TCHAR* Nod = DCC_CLIP("A_DCC_AO_AgreeGesture");
	const TCHAR* Stance = DCC_CLIP("A_DCC_OA_AxeStance");
	const TCHAR* Dance = DCC_CLIP("A_DCC_HW_BoomDance");
	const TCHAR* Boxing = DCC_CLIP("A_DCC_OA_BoxingWarmup");
#undef DCC_CLIP
#define DCC_MOLD(Name) TEXT("/Game/MonsterForSurvivalGame/Animation/PBR/Mushroom/AngryVersion/Mushroom_" Name "Angry_ANIM.Mushroom_" Name "Angry_ANIM")
	const TCHAR* MoldRise = DCC_MOLD("IdlePlantToBattle");
	const TCHAR* MoldIdle = DCC_MOLD("IdleBattle");
	const TCHAR* MoldRun = DCC_MOLD("runFWD");
	const TCHAR* MoldAttack = DCC_MOLD("Attack01");
	const TCHAR* MoldHit = DCC_MOLD("GetHit");
	const TCHAR* MoldDie = DCC_MOLD("Die");
	const TCHAR* MoldTaunt = DCC_MOLD("Taunting");
#undef DCC_MOLD
	const TCHAR* HissTalk = TEXT("/Game/DCC/Characters/Hiss/Rigged/A_Hiss_Talk_Anim.A_Hiss_Talk_Anim");
	const TCHAR* HissHunch = TEXT("/Game/DCC/Characters/Hiss/Rigged/A_Hiss_Hunch_Anim.A_Hiss_Hunch_Anim");

	// Where Hiss's lines play (Tools/make_training_trailer_vo.py LINES): he talks while each one runs.
	const float Lines[][2] = { { 0.6f, 6.8f }, { 10.2f, 18.5f }, { 19.4f, 25.3f }, { 28.0f, 34.8f }, { 41.0f, 47.5f }, { 51.5f, 54.6f } };
	bool HissSpeaking(float T)
	{
		for (const auto& L : Lines)
		{
			if (T >= L[0] && T < L[1]) { return true; }
		}
		return false;
	}

	// The hall, relative to the lobby (Arcade/DCCTraining.cpp's floor plan).
	const FVector HissSpot(-2000.0f, -2700.0f, 0.0f); // just inside the south door, where he watches from
	const FVector DoorIn(-2000.0f, -1250.0f, 0.0f);   // in the Safe Room, walking to the door
	const FVector DummyAt[2] = { FVector(-3700.0f, -3300.0f, 0.0f), FVector(-3000.0f, -3300.0f, 0.0f) };
	constexpr float WallFaceY = -6858.0f;
	constexpr float WallTopZ = 1400.0f;
	const FVector BellAt(-300.0f, -7240.0f, 1400.0f);
	const FVector ScottAt(-750.0f, -3300.0f, 0.0f);
	const FVector MoldAt[3] = { FVector(380.0f, -2900.0f, 0.0f), FVector(470.0f, -3300.0f, 0.0f), FVector(380.0f, -3700.0f, 0.0f) };
	const FVector MoldMeet[3] = { FVector(-20.0f, -3060.0f, 0.0f), FVector(40.0f, -3300.0f, 0.0f), FVector(-20.0f, -3540.0f, 0.0f) };
	// The obstacle run's corner: off the last stepping stone, round onto the east leg, up onto the pyramid.
	const FVector CjStone(-3500.0f, -9150.0f, 60.0f);
	const FVector CjCorner(-3050.0f, -9150.0f, 0.0f);
	const FVector CjTop(-3050.0f, -8170.0f, 110.0f);
}

ADCCTrainingTrailerDirector::ADCCTrainingTrailerDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	SetReplicates(false);
}

FVector ADCCTrainingTrailerDirector::Rel(float X, float Y, float Z) const
{
	return Origin + FVector(X, Y, Z);
}

void ADCCTrainingTrailerDirector::Aim(const FVector& From, const FVector& At, float Fov)
{
	if (Camera)
	{
		Camera->SetActorLocationAndRotation(From, (At - From).Rotation());
		Camera->GetCameraComponent()->SetFieldOfView(Fov);
	}
}

void ADCCTrainingTrailerDirector::Clip(ACharacter* Who, const TCHAR* Path, bool bLoop, float Rate)
{
	USkeletalMeshComponent* Body = Who ? Who->GetMesh() : nullptr;
	UAnimSequence* Seq = Body ? LoadObject<UAnimSequence>(nullptr, Path) : nullptr;
	if (!Seq)
	{
		return;
	}
	TPair<const UAnimSequence*, float>& Now = Playing.FindOrAdd(Who);
	if (Now.Key != Seq)
	{
		Now = TPair<const UAnimSequence*, float>(Seq, Clock);
		Body->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		Body->PlayAnimation(Seq, bLoop);
	}
	Body->SetPlayRate(Rate);
}

void ADCCTrainingTrailerDirector::Put(ACharacter* Who, const FVector& FloorAt, float Yaw)
{
	if (!Who)
	{
		return;
	}
	const float Half = Who->GetCapsuleComponent() ? Who->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
	Who->SetActorLocationAndRotation(Origin + FloorAt + FVector(0, 0, Half), FRotator(0, Yaw, 0));
}

void ADCCTrainingTrailerDirector::PutHiss(const FVector& FeetAt, float Yaw, const TCHAR* Anim, float Rate)
{
	USkeletalMeshComponent* Body = Hiss ? Hiss->GetSkeletalMeshComponent() : nullptr;
	if (!Body)
	{
		return;
	}
	Body->SetWorldLocationAndRotation(FeetAt, FRotator(0, Yaw, 0) + HissMeshRot);
	UAnimationAsset* Want = LoadObject<UAnimationAsset>(nullptr, Anim);
	if (Want && HissAnim != Want)
	{
		HissAnim = Want;
		Body->PlayAnimation(Want, true);
	}
	Body->SetPlayRate(Rate);
}

ADCCCharacterBase* ADCCTrainingTrailerDirector::Puppet(const TCHAR* Who, const TCHAR* SkinMesh)
{
	UWorld* World = GetWorld();
	const AGameModeBase* Mode = World->GetAuthGameMode();
	UClass* PawnClass = Mode && Mode->DefaultPawnClass ? Mode->DefaultPawnClass.Get() : nullptr;
	if (!PawnClass)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADCCCharacterBase* Body = World->SpawnActor<ADCCCharacterBase>(PawnClass, Rel(0, -2600, 300), FRotator::ZeroRotator, Params);
	if (!Body)
	{
		return nullptr;
	}
	Body->SetReplicates(false);
	Body->DisplayName = FText::FromString(Who);
	if (Body->Nameplate) { Body->Nameplate->SetVisibility(false); }
	if (UCapsuleComponent* Capsule = Body->GetCapsuleComponent()) { Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
	if (UCharacterMovementComponent* Movement = Body->GetCharacterMovement()) { Movement->DisableMovement(); }
	if (Body->Onboarding)
	{
		Body->Onboarding->CrawlerId = Who;
		Body->Onboarding->ApplyCrawlerLook();
	}
	USkeletalMeshComponent* Mesh = Body->GetMesh();
	if (Mesh && SkinMesh)
	{
		if (USkeletalMesh* Skin = LoadObject<USkeletalMesh>(nullptr, SkinMesh))
		{
			Mesh->SetSkeletalMeshAsset(Skin);
			DCCRetarget::EnsureForMesh(Mesh);
		}
	}
	// The character's own animation picking (weapon stances, idles) would fight the script: the stand-in's clips are
	// played here instead, and its actor tick stays off.
	Body->SetActorTickEnabled(false);
	if (Mesh) { Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode); }
	return Body;
}

ACharacter* ADCCTrainingTrailerDirector::Mold(int32 Index)
{
	UWorld* World = GetWorld();
	const FTransform At(FRotator(0, 180, 0), Rel(MoldAt[Index].X, MoldAt[Index].Y, -3000.0f));
	ADCCEnemyCharacter_BreakRoomMold* Body = World->SpawnActorDeferred<ADCCEnemyCharacter_BreakRoomMold>(
		ADCCEnemyCharacter_BreakRoomMold::StaticClass(), At, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Body)
	{
		return nullptr;
	}
	Body->AutoPossessAI = EAutoPossessAI::Disabled; // a prop that looks like a mushroom, not a fight
	Body->FinishSpawning(At);
	Body->SetReplicates(false);
	if (Body->Nameplate) { Body->Nameplate->SetVisibility(false); }
	if (UCapsuleComponent* Capsule = Body->GetCapsuleComponent()) { Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
	if (UCharacterMovementComponent* Movement = Body->GetCharacterMovement()) { Movement->DisableMovement(); }
	Body->SetActorTickEnabled(false);
	Body->SetActorHiddenInGame(true);
	return Body;
}

void ADCCTrainingTrailerDirector::Puff(const FVector& At, float Scale)
{
	if (UNiagaraSystem* Fx = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/NiagaraExamples/FX_Explosions/NS_Dirt_Explosion_Medium.NS_Dirt_Explosion_Medium")))
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Fx, At, FRotator::ZeroRotator, FVector(Scale * 0.45f));
	}
	// The smoke loops, so it is switched off again after a moment and thins away (see Tick).
	if (UNiagaraSystem* Smoke = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Alien_Portal/FX/Smoke/NS_Smoke_01.NS_Smoke_01")))
	{
		if (UNiagaraComponent* Cloud = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Smoke, At, FRotator::ZeroRotator, FVector(Scale * 0.25f)))
		{
			Clouds.Add(TPair<TWeakObjectPtr<UNiagaraComponent>, float>(Cloud, Clock + 0.8f));
		}
	}
}

void ADCCTrainingTrailerDirector::Hits(ACharacter* Who, AActor* Target, float From, float To, float T, int32 Low, int32 High, int32 Seed)
{
	const TPair<const UAnimSequence*, float>* Now = Who && Target ? Playing.Find(Who) : nullptr;
	if (!Now || !Now->Key || T < From || T > To)
	{
		return;
	}
	const float Rate = Who->GetMesh() ? FMath::Max(0.1f, Who->GetMesh()->GetPlayRate()) : 1.0f;
	const float Len = Now->Key->GetPlayLength() / Rate;
	for (int32 k = 0; k < 40; ++k)
	{
		const float At = Now->Value + Len * (k + 0.45f);
		if (At > T)
		{
			break;
		}
		if (At < From)
		{
			continue;
		}
		const FString Key = FString::Printf(TEXT("%s|%d|%.2f"), *Who->GetName(), k, Now->Value);
		if (Landed.Contains(Key))
		{
			continue;
		}
		Landed.Add(Key);
		FRandomStream R(Seed * 97 + k);
		const bool bCrit = k % 4 == 3;
		const int32 Amount = R.RandRange(Low, High) * (bCrit ? 2 : 1);
		const FVector Over = Target->GetActorLocation() + FVector(R.FRandRange(-30.0f, 30.0f), R.FRandRange(-30.0f, 30.0f), 90.0f);
		ADCCFloatingText::SpawnDamage(Target, Over, Amount, false, Cast<ADCCCharacterBase>(Who), bCrit);
	}
}

void ADCCTrainingTrailerDirector::Setup()
{
	UWorld* World = GetWorld();
	for (TActorIterator<ADCCArcadeLobby> It(World); It; ++It) { Lobby = *It; break; }
	ADCCArcadeLobby* Den = Lobby.Get();
	APlayerController* PC = World->GetFirstPlayerController();
	if (!Den || !PC || !ADCCTrainingGrounds::Get(World))
	{
		UE_LOG(LogTemp, Warning, TEXT("[DCC TrainingTrailer] needs the Safe Room and its Training Grounds"));
		bDone = true;
		return;
	}
	Origin = Den->GetActorLocation();
	ADCCHUD::bTrailerMinimal = true;

	// The real player steps out of shot.
	if (APawn* Player = PC->GetPawn())
	{
		Player->SetActorLocation(Rel(3600, 0, 120));
		Player->SetActorHiddenInGame(true);
	}

	// Hiss: his own body, as the talk show has him, on a stand-in the script can walk. The real one hides till the end.
	ADCCTalkShowHost* Host = nullptr;
	for (TActorIterator<ADCCTalkShowHost> It(World); It; ++It) { Host = *It; break; }
	USkeletalMesh* Lizard = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/DCC/Characters/Hiss/Rigged/SK_HissCranson_Ready.SK_HissCranson_Ready"));
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	HissDesk = Origin + FVector(-2600.0f, -580.0f, 30.0f);
	if (Host && Host->Mesh)
	{
		HissDesk = Host->Mesh->GetComponentLocation();
		HissMeshRot = Host->Mesh->GetRelativeRotation();
		HissMeshScale = Host->Mesh->GetComponentScale();
		Host->SetActorHiddenInGame(true);
		RealHiss = Host;
	}
	Hiss = World->SpawnActor<ASkeletalMeshActor>(HissDesk, FRotator::ZeroRotator, Params);
	if (Hiss && Lizard)
	{
		USkeletalMeshComponent* Body = Hiss->GetSkeletalMeshComponent();
		Body->SetMobility(EComponentMobility::Movable);
		Body->SetSkeletalMeshAsset(Lizard);
		if (UMaterialInterface* Skin = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DCC/Characters/Hiss/SM_HissLizard/Materials/Hiss_Lizard.Hiss_Lizard")))
		{
			Body->SetMaterial(0, Skin);
		}
		Body->SetWorldScale3D(HissMeshScale);
		Body->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		DCCRetarget::EnsureForMesh(Body);
	}

	Zoe = Puppet(TEXT("Zoe"), nullptr);
	Vaughn = Puppet(TEXT("Vaughn"), nullptr);
	Marcel = Puppet(TEXT("Marcel"), nullptr);
	Kyle = Puppet(TEXT("Kyle"), nullptr);
	Scott = Puppet(TEXT("Scott"), nullptr);
	KenScott = Puppet(TEXT("Scott"), TEXT("/Game/DCC/Characters/New/ScottKen/SK_ScottKen_New.SK_ScottKen_New"));
	LavaScott = Puppet(TEXT("Scott"), TEXT("/Game/DCC/Characters/New/ScottLava/SK_ScottLava_New.SK_ScottLava_New"));
	CJ = Puppet(TEXT("CJ"), TEXT("/Game/DCC/Characters/Boythrob/CJ/SK_Boythrob_CJ.SK_Boythrob_CJ"));
	for (ADCCCharacterBase* Armed : { Zoe.Get(), Vaughn.Get(), Scott.Get(), KenScott.Get(), LavaScott.Get() })
	{
		if (Armed && Armed->Equipment)
		{
			Armed->Equipment->Equip(Armed == Zoe ? FName(TEXT("WallSword")) : Armed == Vaughn ? FName(TEXT("FireAxe"))
				: Armed == KenScott ? FName(TEXT("WallSword")) : FName(TEXT("TenderiserMallet")));
		}
	}
	// The range's two damage skins (Zoe: "note their new damage skin numbers"), and Scott's, on stand-ins.
	ADCCFloatingText::ForcedSkins.Add(Zoe.Get(), TEXT("SkinNeonMile"));
	ADCCFloatingText::ForcedSkins.Add(Vaughn.Get(), TEXT("SkinOreVein"));
	for (ADCCCharacterBase* Each : { Scott.Get(), KenScott.Get(), LavaScott.Get() })
	{
		ADCCFloatingText::ForcedSkins.Add(Each, TEXT("SkinFinalNotice"));
	}
	for (int32 i = 0; i < 3; ++i)
	{
		Molds.Add(Mold(i));
	}
	// The two dummies Zoe and Vaughn work on: the Training Grounds' own, nearest each spot.
	for (int32 i = 0; i < 2; ++i)
	{
		float Best = 400.0f;
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			if (It->ActorHasTag(ADCCTrainingGrounds::TrainingTag))
			{
				const float D = FVector::Dist2D(It->GetActorLocation(), Origin + DummyAt[i]);
				if (D < Best)
				{
					Best = D;
					(i == 0 ? DummyA : DummyB) = *It;
				}
			}
		}
	}
	// The boombox at CJ's feet on the pyramid, about knee high.
	if (UStaticMesh* Box = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DCC/Props/Boombox/Boombox/StaticMeshes/Boombox.Boombox")))
	{
		Boombox = World->SpawnActor<AStaticMeshActor>(Origin + CjTop + FVector(95.0f, 20.0f, 0.0f), FRotator(0, 90.0f, 0), Params);
		if (Boombox)
		{
			UStaticMeshComponent* C = Boombox->GetStaticMeshComponent();
			C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(Box);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			const FBox B = Box->GetBoundingBox();
			const float Height = FMath::Max(1.0f, B.Max.Z - B.Min.Z);
			const float S = 40.0f / Height;
			Boombox->SetActorScale3D(FVector(S));
			Boombox->SetActorLocation(Origin + CjTop + FVector(95.0f, 20.0f, -B.Min.Z * S));
		}
	}
	Camera = World->SpawnActor<ACameraActor>(HissDesk + FVector(600, 0, 500), FRotator::ZeroRotator, Params);
	if (Camera)
	{
		Camera->GetCameraComponent()->bConstrainAspectRatio = false;
		PC->SetViewTarget(Camera);
	}
	bSetUp = true;
	UE_LOG(LogTemp, Display, TEXT("[DCC TrainingTrailer] set up (Hiss at %s, desk %s)"), *HissDesk.ToCompactString(), *(HissDesk - Origin).ToCompactString());
}

void ADCCTrainingTrailerDirector::Act(float T)
{
	// ---- Hiss ----------------------------------------------------------------------------------------------------
	const FVector Spot = Origin + HissSpot;
	const TCHAR* HissIdle = HissSpeaking(T) ? HissTalk : HissHunch;
	auto Facing = [&Spot, this](const FVector& RelTarget) { return (Origin + RelTarget - Spot).Rotation().Yaw; };
	if (T < 3.6f)
	{
		// At the desk: a word to the camera, then off the stage to the south, toward the hall.
		const FVector Off = HissDesk + FVector(0, -420.0f, 0);
		const float A = Phase(T, 1.4f, 3.6f);
		FVector At = FMath::Lerp(HissDesk, Off, A);
		At.Z = FMath::Lerp(HissDesk.Z, Origin.Z, Phase(T, 3.0f, 3.6f));
		const float Yaw = FMath::Lerp(0.0f, -90.0f, Ease(Phase(T, 1.0f, 1.6f)));
		PutHiss(At, Yaw, T < 1.3f ? HissTalk : Walk, 1.1f);
	}
	else if (T < 10.2f)
	{
		// Through the Safe Room's south door into the hall.
		const FVector At = FMath::Lerp(Origin + DoorIn, Spot, Phase(T, 3.6f, 10.0f));
		PutHiss(At, -90.0f, T < 10.0f ? Walk : HissIdle, 1.15f);
	}
	else if (T < 19.4f)
	{
		PutHiss(Spot, FMath::Lerp(-90.0f, Facing((DummyAt[0] + DummyAt[1]) * 0.5f), Ease(Phase(T, 10.2f, 11.0f))), HissIdle);
	}
	else if (T < 28.0f)
	{
		PutHiss(Spot, FMath::Lerp(Facing((DummyAt[0] + DummyAt[1]) * 0.5f), Facing(FVector(-300.0f, -6900.0f, 0)), Ease(Phase(T, 19.4f, 20.2f))), HissIdle);
	}
	else if (T < 51.0f)
	{
		PutHiss(Spot, FMath::Lerp(Facing(FVector(-300.0f, -6900.0f, 0)), Facing(ScottAt), Ease(Phase(T, 28.0f, 28.8f))), HissIdle);
	}
	else
	{
		// The sign-off, to the camera (which waits north of him).
		PutHiss(Spot, FMath::Lerp(Facing(ScottAt), 90.0f, Ease(Phase(T, 51.0f, 51.6f))), HissIdle);
	}

	// ---- the dummy line: Zoe and Vaughn --------------------------------------------------------------------------
	Put(Zoe, DummyAt[0] + FVector(0, 175.0f, 0), -90.0f);
	Put(Vaughn, DummyAt[1] + FVector(0, 175.0f, 0), -90.0f);
	Clip(Zoe, T < 11.4f ? Stance : Slash, true, 1.0f);
	Clip(Vaughn, T < 11.8f ? Stance : Overhead, true, 0.9f);
	Hits(Zoe, DummyA.Get(), 11.4f, 19.4f, T, 28, 46, 1);
	Hits(Vaughn, DummyB.Get(), 11.8f, 19.4f, T, 41, 63, 2);

	// ---- the climbing wall: Marcel and Kyle ----------------------------------------------------------------------
	{
		const float Half = Kyle && Kyle->GetCapsuleComponent() ? Kyle->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
		const float Top = WallTopZ - Half - 20.0f;
		const float KyleUp = Ease(Phase(T, 20.6f, 24.8f)) * Top;
		const float MarcelUp = Phase(T, 20.6f, 29.0f) * Top * 0.82f;
		if (Marcel)
		{
			Marcel->SetActorLocationAndRotation(Rel(-650.0f, WallFaceY, Half + MarcelUp), FRotator(0, -90.0f, 0));
			Clip(Marcel, T < 20.6f ? Idle : Climb, true, 0.85f);
		}
		if (Kyle)
		{
			if (T < 24.8f)
			{
				Kyle->SetActorLocationAndRotation(Rel(50.0f, WallFaceY, Half + KyleUp), FRotator(0, -90.0f, 0));
				Clip(Kyle, T < 20.6f ? Idle : Climb, true, 1.5f);
			}
			else
			{
				// Over the top, a few steps to the bell, and a swing at it.
				const FVector OnTop = Rel(50.0f, -7020.0f, WallTopZ + Half);
				const FVector AtBell = Rel(BellAt.X + 110.0f, BellAt.Y + 120.0f, WallTopZ + Half);
				const float A = Phase(T, 25.0f, 25.9f);
				Kyle->SetActorLocationAndRotation(FMath::Lerp(OnTop, AtBell, A), FRotator(0, FMath::Lerp(-90.0f, -135.0f, A), 0));
				Clip(Kyle, T < 25.0f ? Climb : T < 25.9f ? Run : Ring, true, 1.0f);
			}
		}
	}

	// ---- the pit: Scott, then three Scotts ----------------------------------------------------------------------
	for (int32 i = 0; i < Molds.Num(); ++i)
	{
		ACharacter* M = Molds[i];
		if (!M)
		{
			continue;
		}
		const bool bShown = T >= 29.2f + i * 0.25f && T < 41.5f;
		M->SetActorHiddenInGame(!bShown);
		if (!bShown)
		{
			continue;
		}
		if (!Fired.Contains(100 + i))
		{
			Fired.Add(100 + i);
			Puff(Origin + MoldAt[i] + FVector(0, 0, 40), 0.7f);
		}
		const float A = Ease(Phase(T, 35.2f, 36.8f));
		Put(M, FMath::Lerp(MoldAt[i], MoldMeet[i], A), 180.0f);
		const float Dies = 39.6f + i * 0.35f;
		Clip(M, T < 31.0f + i * 0.25f ? MoldRise : T < 35.2f ? (i == 1 ? MoldTaunt : MoldIdle) : T < 36.8f ? MoldRun
			: T >= Dies ? MoldDie : (FMath::FloorToInt((T - 36.8f) / 0.9f) + i) % 2 ? MoldHit : MoldAttack, T < Dies, 1.0f);
	}
	if (Scott)
	{
		// He looks right, then left, then squares up; on "more Scott" the smoke, and the other two.
		float Yaw = 0.0f;
		if (T >= 29.8f && T < 34.6f)
		{
			Yaw = T < 31.0f ? -55.0f * Ease(Phase(T, 29.8f, 30.3f)) : T < 32.4f ? FMath::Lerp(-55.0f, 55.0f, Ease(Phase(T, 31.0f, 31.6f)))
				: FMath::Lerp(55.0f, 0.0f, Ease(Phase(T, 32.4f, 32.9f)));
		}
		const FVector Rush = FMath::Lerp(ScottAt, MoldMeet[1] - FVector(150.0f, 0, 0), Ease(Phase(T, 35.0f, 36.8f)));
		Put(Scott, Rush, Yaw);
		Clip(Scott, T < 29.8f ? Stance : T < 33.0f ? Alert : T < 35.0f ? Boxing : T < 36.8f ? Run : T < 40.2f ? Overhead : Nod, true, T >= 35.0f && T < 36.8f ? 1.3f : 1.0f);
		Hits(Scott, Molds.IsValidIndex(1) ? Molds[1].Get() : nullptr, 36.8f, 39.7f, T, 9, 15, 3);
	}
	ADCCCharacterBase* Twins[2] = { KenScott.Get(), LavaScott.Get() };
	for (int32 i = 0; i < 2; ++i)
	{
		ADCCCharacterBase* Twin = Twins[i];
		if (!Twin)
		{
			continue;
		}
		const bool bShown = T >= 33.45f && T < 41.5f;
		Twin->SetActorHiddenInGame(!bShown);
		const FVector Beside = ScottAt + FVector(-110.0f, i == 0 ? 240.0f : -240.0f, 0);
		if (T >= 33.2f && !Fired.Contains(200 + i))
		{
			Fired.Add(200 + i);
			Puff(Origin + Beside + FVector(0, 0, 60), 1.3f);
		}
		const int32 Foe = i == 0 ? 0 : 2;
		const FVector Rush = FMath::Lerp(Beside, MoldMeet[Foe] - FVector(150.0f, 0, 0), Ease(Phase(T, 35.0f, 36.8f)));
		Put(Twin, Rush, (i == 0 ? -1.0f : 1.0f) * 12.0f * (1.0f - Phase(T, 35.0f, 35.6f)));
		Clip(Twin, T < 35.0f ? Boxing : T < 36.8f ? Run : T < 40.2f + i * 0.3f ? (i == 0 ? Slash : Stab) : Nod, true, T >= 35.0f && T < 36.8f ? 1.3f : 1.0f);
		Hits(Twin, Molds.IsValidIndex(Foe) ? Molds[Foe].Get() : nullptr, 36.8f, 39.6f + Foe * 0.35f, T, 9, 15, 4 + i);
	}

	// ---- the obstacle run: CJ ------------------------------------------------------------------------------------
	if (CJ)
	{
		const bool bShown = T >= 40.5f;
		CJ->SetActorHiddenInGame(!bShown);
		const float Half = CJ->GetCapsuleComponent() ? CJ->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
		FVector Feet;
		float Yaw = 0.0f;
		if (T < 42.4f)
		{
			// Off the last stepping stone onto the floor of the east leg.
			const float A = Phase(T, 40.5f, 42.4f);
			Feet = FMath::Lerp(CjStone + FVector(-300.0f, 0, 0), CjCorner, A);
			Feet.Z = A < 0.55f ? CjStone.Z : 0.0f;
			Yaw = 0.0f;
		}
		else if (T < 44.4f)
		{
			// The corner, and up the east leg onto the pyramid.
			const float A = Phase(T, 42.4f, 44.4f);
			Feet = FMath::Lerp(CjCorner, CjTop, A);
			Feet.Z = Feet.Y < -8500.0f ? 0.0f : Feet.Y < -8280.0f ? 55.0f : 110.0f;
			Yaw = FMath::Lerp(0.0f, 90.0f, Ease(Phase(T, 42.4f, 42.9f)));
		}
		else
		{
			Feet = CjTop;
			Yaw = 90.0f; // facing the camera, north
		}
		CJ->SetActorLocationAndRotation(Origin + Feet + FVector(0, 0, Half), FRotator(0, Yaw, 0));
		Clip(CJ, T < 44.4f ? Run : T < 46.0f ? Nod : Dance, true, T < 44.4f ? 1.15f : 1.0f);
	}
	if (Boombox)
	{
		Boombox->SetActorHiddenInGame(T < 40.5f);
	}
}

void ADCCTrainingTrailerDirector::Shoot(float T)
{
	USkeletalMeshComponent* HissBody = Hiss ? Hiss->GetSkeletalMeshComponent() : nullptr;
	const FVector HissAt = HissBody ? HissBody->GetComponentLocation() : Origin + HissSpot;
	const FVector Spot = Origin + HissSpot;
	if (T < 3.6f)
	{
		// High in front of the desk, looking down on him; he gets up and heads off.
		Aim(HissDesk + FVector(620.0f, -150.0f, 520.0f), HissAt + FVector(0, -120.0f, 80.0f), 55.0f);
	}
	else if (T < 10.2f)
	{
		// The follow: high behind him through the door, craning up at the end to show the hall.
		const float Up = Ease(Phase(T, 8.2f, 10.2f));
		Aim(HissAt + FVector(120.0f, FMath::Lerp(520.0f, 700.0f, Up), FMath::Lerp(560.0f, 1150.0f, Up)),
			HissAt + FVector(0, FMath::Lerp(-450.0f, -1600.0f, Up), 60.0f), 62.0f);
	}
	else if (T < 11.6f)
	{
		// Over his shoulder at the dummy line.
		Aim(Spot + FVector(320.0f, 220.0f, 260.0f), Rel(-3350.0f, -3250.0f, 110.0f), 58.0f);
	}
	else if (T < 19.4f)
	{
		// The range: the two of them and their numbers, a slow dolly along the line.
		const float A = Ease(Phase(T, 11.6f, 19.4f));
		Aim(Rel(FMath::Lerp(-2380.0f, -2560.0f, A), FMath::Lerp(-2620.0f, -2700.0f, A), 250.0f), Rel(-3380.0f, -3230.0f, 130.0f), 50.0f);
	}
	else if (T < 20.6f)
	{
		// Over his shoulder, turning to the wall.
		Aim(Spot + FVector(-220.0f, 320.0f, 300.0f), Rel(-300.0f, -6900.0f, 600.0f), 60.0f);
	}
	else if (T < 28.0f)
	{
		// The wall: the camera climbs with the leader, then holds on the bell.
		const float Lead = Kyle ? Kyle->GetActorLocation().Z - Origin.Z : 200.0f;
		const float Mid = FMath::Min(Lead, WallTopZ + 80.0f) * 0.75f + 120.0f;
		Aim(Rel(-250.0f, -5350.0f, Mid + 220.0f), Rel(-280.0f, -6900.0f, Mid), 58.0f);
	}
	else if (T < 29.0f)
	{
		// Over his shoulder, high, at the pit.
		Aim(Spot + FVector(-330.0f, 260.0f, 620.0f), Rel(-400.0f, -3300.0f, 80.0f), 62.0f);
	}
	else if (T < 34.6f)
	{
		// High over the pit's south-west corner: the mushrooms come up, Scott looks about, the smoke.
		const float A = Ease(Phase(T, 29.0f, 34.6f));
		Aim(Rel(FMath::Lerp(-1250.0f, -1150.0f, A), FMath::Lerp(-4450.0f, -4300.0f, A), FMath::Lerp(820.0f, 640.0f, A)), Rel(-250.0f, -3300.0f, 70.0f), 60.0f);
	}
	else if (T < 41.0f)
	{
		// Low behind the three Scotts as they charge, pushing in to the fight.
		const float A = Ease(Phase(T, 34.6f, 38.0f));
		Aim(Rel(FMath::Lerp(-1250.0f, -850.0f, A), FMath::Lerp(-3900.0f, -3750.0f, A), FMath::Lerp(230.0f, 300.0f, A)), Rel(FMath::Lerp(100.0f, 0.0f, A), -3300.0f, 90.0f), 60.0f);
	}
	else if (T < 42.4f)
	{
		// The far end of the obstacle run: CJ across the stones.
		Aim(Rel(-2650.0f, -8350.0f, 380.0f), Rel(-3250.0f, -9150.0f, 110.0f), 58.0f);
	}
	else if (T < 51.0f)
	{
		// He comes round the corner toward us, up the pyramid, and stops for his close-up.
		const FVector Him = CJ ? CJ->GetActorLocation() : Origin + CjTop;
		const float A = Ease(Phase(T, 44.4f, 46.5f));
		Aim(Rel(-3050.0f, FMath::Lerp(-7520.0f, -7580.0f, A), FMath::Lerp(260.0f, 250.0f, A)), Him + FVector(25.0f, 0, FMath::Lerp(40.0f, 5.0f, A)), FMath::Lerp(50.0f, 47.0f, A));
	}
	else
	{
		// Hiss signs off to camera; on his last words the camera rises away over the whole hall, still on him.
		const float A = Ease(Phase(T, 53.4f, Length));
		// The hall's north wall is 960 behind him: the camera stays south of it (it went through, once).
		const FVector Him = HissAt + FVector(0, 0, 120.0f);
		Aim(Him + FVector(FMath::Lerp(80.0f, 350.0f, A), FMath::Lerp(470.0f, 700.0f, A), FMath::Lerp(40.0f, 1250.0f, A)),
			FMath::Lerp(Him, Spot + FVector(0, -1400.0f, 0), A * 0.5f), FMath::Lerp(48.0f, 72.0f, A));
	}
}

void ADCCTrainingTrailerDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bDone)
	{
		return;
	}
	Elapsed += DeltaSeconds;
	if (!bSetUp)
	{
		if (Elapsed > 1.0f)
		{
			Setup();
		}
		return;
	}
	const float T = FMath::Max(0.0f, Elapsed - PreRoll) + StartAt;
	Clock = T;
	for (int32 i = Clouds.Num() - 1; i >= 0; --i)
	{
		if (T >= Clouds[i].Value)
		{
			if (UNiagaraComponent* Cloud = Clouds[i].Key.Get()) { Cloud->Deactivate(); }
			Clouds.RemoveAt(i);
		}
	}
	Act(T);
	Shoot(T);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC && Camera && PC->GetViewTarget() != Camera)
	{
		PC->SetViewTarget(Camera);
	}
	if (bCapture && Elapsed >= PreRoll)
	{
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s/frame_%05d.png"), *CaptureDir, Frame++), /*bShowUI=*/true, /*bAddFilenameSuffix=*/false);
	}
	if (T >= Length)
	{
		bDone = true;
		ADCCHUD::bTrailerMinimal = false;
		ADCCFloatingText::ForcedSkins.Reset();
		if (AActor* Host = RealHiss.Get())
		{
			Host->SetActorHiddenInGame(false);
		}
		UE_LOG(LogTemp, Display, TEXT("[DCC TrainingTrailer] done, %d frames"), Frame);
		if (bCapture && PC)
		{
			PC->ConsoleCommand(TEXT("quit"));
		}
	}
}

static void DCCTrainingTrailerCommand(const TArray<FString>& Args, UWorld* World)
{
	if (!World)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADCCTrainingTrailerDirector* Director = World->SpawnActor<ADCCTrainingTrailerDirector>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (!Director)
	{
		return;
	}
	if (Args.Num() > 0 && Args[0].Equals(TEXT("capture"), ESearchCase::IgnoreCase))
	{
		Director->bCapture = true;
		Director->CaptureDir = Args.Num() > 1 ? Args[1] : FString(TEXT("D:/Builds/TrainingTrailerFrames"));
	}
	else if (Args.Num() > 0)
	{
		Director->StartAt = FCString::Atof(*Args[0]); // "DCC.TrainingTrailer 28": start at the pit
	}
	UE_LOG(LogTemp, Display, TEXT("[DCC TrainingTrailer] rolling%s"), Director->bCapture ? TEXT(", capturing frames") : TEXT(""));
}

static FAutoConsoleCommandWithWorldAndArgs GTrainingTrailerCommand(
	TEXT("DCC.TrainingTrailer"),
	TEXT("DCC.TrainingTrailer [capture <dir> | <start seconds>]: play the Training Grounds video (in the Safe Room). Tools/make_trailer.py --training renders it."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DCCTrainingTrailerCommand));

#include "UI/DCCPortraitStage.h"

#include "Animation/AnimSequence.h"
#include "Characters/DCCRetargetFix.h"
#include "Characters/DCCRivalLook.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

ADCCPortraitStage::ADCCPortraitStage()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Root->SetMobility(EComponentMobility::Movable);
}

void ADCCPortraitStage::Build()
{
	if (bBuilt)
	{
		return;
	}
	bBuilt = true;

	Target = UKismetRenderingLibrary::CreateRenderTarget2D(this, 320, 400, RTF_RGBA8_SRGB, FLinearColor(0.02f, 0.03f, 0.06f, 1.0f));

	Body = NewObject<USkeletalMeshComponent>(this, TEXT("Body"));
	Body->SetupAttachment(Root);
	Body->SetMobility(EComponentMobility::Movable);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Body->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f)); // same as a character's mesh: faces the actor's +X
	Body->RegisterComponent();

	Camera = NewObject<USceneCaptureComponent2D>(this, TEXT("Camera"));
	Camera->SetupAttachment(Root);
	Camera->TextureTarget = Target;
	Camera->CaptureSource = SCS_FinalColorLDR;
	Camera->FOVAngle = 26.0f;
	Camera->bCaptureEveryFrame = false;
	Camera->bCaptureOnMovement = false;
	Camera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Camera->ShowFlags.SetFog(false);
	Camera->ShowFlags.SetSkyLighting(false);
	Camera->ShowFlags.SetGlobalIllumination(false);
	Camera->ShowFlags.SetLumenGlobalIllumination(false);
	Camera->ShowFlags.SetLumenReflections(false);
	Camera->ShowFlags.SetAmbientOcclusion(false);
	Camera->ShowFlags.SetScreenSpaceReflections(false);
	Camera->ShowFlags.SetAtmosphere(false);
	Camera->ShowFlags.SetVolumetricFog(false);
	Camera->ShowFlags.SetMotionBlur(false);
	Camera->ShowFlags.SetEyeAdaptation(false);
	Camera->PostProcessSettings.bOverride_AutoExposureMethod = true;
	Camera->PostProcessSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
	Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
	Camera->PostProcessSettings.AutoExposureBias = 8.6f; // was 10 (the loot studio's): faces came out glowing (2026-11-30)
	Camera->PostProcessBlendWeight = 1.0f;
	Camera->RegisterComponent();

	auto Lamp = [this](const TCHAR* Name, float Intensity, const FLinearColor& Colour) -> UPointLightComponent*
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(this, Name);
		Light->SetupAttachment(Root);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(Intensity);
		Light->SetLightColor(Colour);
		Light->SetAttenuationRadius(1200.0f);
		Light->SetCastShadows(false);
		Light->RegisterComponent();
		return Light;
	};
	Key = Lamp(TEXT("Key"), 150.0f, FLinearColor(1.0f, 0.94f, 0.86f));
	Fill = Lamp(TEXT("Fill"), 70.0f, FLinearColor(0.6f, 0.72f, 1.0f));

	if (UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")))
	{
		UMaterialInterface* Shape = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		UMaterialInstanceDynamic* Dark = Shape ? UMaterialInstanceDynamic::Create(Shape, this) : nullptr;
		if (Dark)
		{
			Dark->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.035f, 0.045f, 0.08f));
		}
		Backdrop = NewObject<UStaticMeshComponent>(this, TEXT("Backdrop"));
		Backdrop->SetupAttachment(Root);
		Backdrop->SetMobility(EComponentMobility::Movable);
		Backdrop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Backdrop->SetStaticMesh(Plane);
		if (Dark)
		{
			Backdrop->SetMaterial(0, Dark);
		}
		Backdrop->SetLightingChannels(false, true, false);
		Backdrop->RegisterComponent();
	}
	Camera->ShowOnlyComponent(Body);
	if (Backdrop)
	{
		Camera->ShowOnlyComponent(Backdrop);
	}
}

void ADCCPortraitStage::Show(int32 BodyIndex, float Height, float Girth, const FLinearColor& Wash)
{
	ShowMesh(DCCRivalLook::LoadBody(BodyIndex), Height, Girth, false);
}

void ADCCPortraitStage::ShowMesh(USkeletalMesh* Mesh, float Height, float Girth, bool bFullBody)
{
	Build();
	if (!Mesh || !Body)
	{
		bShowing = false;
		return;
	}
	if (ShownMesh.Get() != Mesh)
	{
		Body->SetSkeletalMesh(Mesh, true);
		DCCRetarget::EnsureForMesh(Body);
		// The same relaxed idle the crawlers stand in, frozen a little way in, so the arms are down by the sides.
		if (UAnimSequence* Idle = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/DCC/Characters/Shared/AnimsFixed/A_DCC_OA_Alert.A_DCC_OA_Alert")))
		{
			Body->PlayAnimation(Idle, true); // a live idle: the bust breathes while the page is open
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[DCC Portrait] idle clip would not load"));
		}
		ShownMesh = Mesh;
	}
	Body->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f)); // faces the camera (see Build)
	Body->SetRelativeScale3D(FVector(Girth, Girth, Height));
	Body->UpdateBounds();

	const FBoxSphereBounds Bounds = Body->Bounds;
	const float Top = Bounds.Origin.Z + Bounds.BoxExtent.Z;
	const float Tall = Bounds.BoxExtent.Z * 2.0f;
	FVector Aim;
	float Distance = 0.0f;
	float Rise = 0.0f;
	if (bFullBody)
	{
		// Head to toe with a little air (the picture is 4:5, so the height decides the distance).
		Aim = FVector(Bounds.Origin.X, Bounds.Origin.Y, Bounds.Origin.Z);
		Distance = (Tall * 0.58f) / FMath::Tan(FMath::DegreesToRadians(Camera->FOVAngle * 0.5f));
		Rise = Tall * 0.05f;
	}
	else
	{
		// Head and shoulders: aim a little below the top of the body, back far enough for the bust to fill the frame.
		Aim = FVector(Bounds.Origin.X, Bounds.Origin.Y, Top - Tall * 0.13f);
		// A little more of them, from a little below (2026-11-30, Zoe: they read short; seen from lower they stand taller).
		Distance = (Tall * 0.36f) / FMath::Tan(FMath::DegreesToRadians(Camera->FOVAngle * 0.5f));
		Rise = -Tall * 0.14f;
	}
	const FVector At = Aim + FVector(Distance, 0.0f, Rise);
	Camera->SetWorldLocationAndRotation(At, (Aim - At).Rotation());
	Key->SetWorldLocation(Aim + FVector(Distance * 0.8f, -Distance * 0.7f, Tall * 0.15f));
	Fill->SetWorldLocation(Aim + FVector(Distance * 1.0f, Distance * 0.5f, Tall * 0.05f));
	if (Backdrop)
	{
		Backdrop->SetWorldLocationAndRotation(Aim - FVector(Distance * 0.6f, 0.0f, 0.0f), FRotationMatrix::MakeFromZ(FVector(1.0f, 0.0f, 0.0f)).Rotator());
		Backdrop->SetWorldScale3D(FVector(Tall * 0.02f));
	}
	// A full-body skin turns slowly on the spot, so you see the back of the coat (or the cape) too.
	bSpin = bFullBody;
	SpinYaw = 0.0f;
	bShowing = true;
	Camera->CaptureScene();
	Camera->bCaptureEveryFrame = bActive;
}

void ADCCPortraitStage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// The Crawlers page asks every frame it is drawn; when it stops asking, the camera stops.
	if (Camera && Camera->bCaptureEveryFrame && GetWorld() && GetWorld()->GetTimeSeconds() - LastAsked > 0.3)
	{
		Camera->bCaptureEveryFrame = false;
		bActive = false;
	}
	if (bSpin && bActive && Body)
	{
		SpinYaw = FMath::Fmod(SpinYaw + DeltaSeconds * 30.0f, 360.0f); // a turn every 12 seconds
		Body->SetRelativeRotation(FRotator(0.0f, -90.0f + SpinYaw, 0.0f));
	}
}

void ADCCPortraitStage::SetActive(bool bInActive)
{
	bActive = bInActive;
	LastAsked = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	if (Camera)
	{
		// Drawn every frame while the page is open (the pose needs a tick or two to settle), and not at all after.
		Camera->bCaptureEveryFrame = bActive && bShowing;
	}
}

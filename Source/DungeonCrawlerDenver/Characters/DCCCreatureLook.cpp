#include "Characters/DCCCreatureLook.h"

#include "Characters/DCCCharacterBase.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Bench/DCCBenchData.h"
#include "Engine/StaticMesh.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

namespace DCCCreatureLook
{
	void Tint(ADCCCharacterBase* Character, const FLinearColor& Colour, const FLinearColor& Edge, float Rim)
	{
		USkeletalMeshComponent* Body = Character ? Character->GetMesh() : nullptr;
		UMaterialInterface* Shade = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DCC/Materials/M_CharacterShade.M_CharacterShade"));
		if (!Body || !Shade)
		{
			return;
		}
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Shade, Character);
		Mid->SetVectorParameterValue(TEXT("Tint"), FLinearColor(Colour.R, Colour.G, Colour.B, 1.0f));
		Mid->SetVectorParameterValue(TEXT("Edge"), Edge);
		Mid->SetScalarParameterValue(TEXT("RimStrength"), Rim);
		Body->SetOverlayMaterial(Mid);
	}

	void Hologram(ADCCCharacterBase* Character, const FLinearColor& Colour, float Intensity, float Tiling)
	{
		USkeletalMeshComponent* Body = Character ? Character->GetMesh() : nullptr;
		UMaterialInterface* Holo = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Cyberpunk_City/Materials/Master/M_hologram.M_hologram"));
		if (!Body || !Holo)
		{
			return;
		}
		UMaterialInstanceDynamic* Spirit = UMaterialInstanceDynamic::Create(Holo, Character);
		Spirit->SetVectorParameterValue(TEXT("Emissive Color"), Colour);
		Spirit->SetScalarParameterValue(TEXT("Emissive Intensity"), Intensity);
		Spirit->SetScalarParameterValue(TEXT("Tiling Hologram"), Tiling);
		for (int32 Slot = 0; Slot < Body->GetNumMaterials(); ++Slot)
		{
			Body->SetMaterial(Slot, Spirit);
		}
		// Something must sit in the overlay slot, or the arena's own shade would be put on top of the glow.
		Tint(Character, FLinearColor::White, FLinearColor::White, 0.0f);
	}

	void Shimmer(ADCCCharacterBase* Character, const FLinearColor& Colour, float Intensity)
	{
		// The hologram master draws scan lines that read as text on a body. A shiny
		// crawler is the same mesh with a bright rim that the ally ticks up and down.
		(void)Intensity;
		const FLinearColor Gold(1.0f, 0.92f, 0.55f, 1.0f);
		Tint(Character, FMath::Lerp(Colour, FLinearColor::White, 0.35f), Gold, 2.2f);
	}

	UPointLightComponent* Aura(ADCCCharacterBase* Character, const FLinearColor& Colour, float Intensity, float Radius, float Height)
	{
		if (!Character || !Character->GetRootComponent())
		{
			return nullptr;
		}
		UPointLightComponent* Glow = NewObject<UPointLightComponent>(Character);
		Glow->SetupAttachment(Character->GetRootComponent());
		Glow->SetRelativeLocation(FVector(0, 0, Height));
		Glow->SetLightColor(Colour);
		Glow->SetIntensity(Intensity);
		Glow->SetAttenuationRadius(Radius);
		Glow->SetCastShadows(false);
		Glow->RegisterComponent();
		return Glow;
	}

	void Wraith(ADCCCharacterBase* Character)
	{
		USkeletalMeshComponent* Body = Character ? Character->GetMesh() : nullptr;
		if (!Body || Character->GetNetMode() == NM_DedicatedServer)
		{
			return;
		}
		// The body itself near black (an overlay only multiplies, and let the jersey show through): a dark lit material on
		// every slot, so the shape still reads from its highlights.
		if (UMaterialInterface* Flat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
		{
			UMaterialInstanceDynamic* Void = UMaterialInstanceDynamic::Create(Flat, Character);
			Void->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.012f, 0.006f, 0.022f));
			for (int32 Slot = 0; Slot < Body->GetNumMaterials(); ++Slot)
			{
				Body->SetMaterial(Slot, Void);
			}
		}
		// Dark wisps rising off it (the chimney smoke takes a colour; the packs' other smokes are fixed white).
		if (UNiagaraSystem* Smoke = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/NiagaraExamples/FX_Smoke/NS_Chimney_Smoke.NS_Chimney_Smoke")))
		{
			const FVector Spots[] = { FVector(0, 0, -60), FVector(0, 0, 50) };
			for (int32 i = 0; i < 2; ++i)
			{
				if (UNiagaraComponent* Wisp = UNiagaraFunctionLibrary::SpawnSystemAttached(Smoke, Character->GetRootComponent(), NAME_None, Spots[i],
					FRotator::ZeroRotator, FVector(1.0f), EAttachLocation::KeepRelativeOffset, false, ENCPoolMethod::None))
				{
					Wisp->SetVariableLinearColor(TEXT("User.Smoke Color"), FLinearColor(0.025f, 0.01f, 0.05f, 0.85f));
					Wisp->SetVariableFloat(TEXT("User.SpawnRate"), 14.0f);
					Wisp->SetVariableFloat(TEXT("User.Uniform Sprite Size"), 45.0f);
					Wisp->SetVariableVec2(TEXT("User.Sprite Size"), FVector2D(45.0f, 45.0f));
				}
			}
		}
		WraithEyes(Character);
	}

	void WraithEyes(ADCCCharacterBase* Character)
	{
		USkeletalMeshComponent* Body = Character ? Character->GetMesh() : nullptr;
		if (!Body || !Body->GetSkeletalMeshAsset() || Character->GetNetMode() == NM_DedicatedServer)
		{
			return;
		}
		ClearWraithEyes(Character);
		// The socket is per body and placed on the pose bench (Socket: wraithEyesSocket). Its scale scales the eyes too.
		DCCBench::EnsureWraithEyesSocket(Body->GetSkeletalMeshAsset(),
			Body->GetComponentTransform().InverseTransformVectorNoScale(Character->GetActorForwardVector()));
		UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Megastructure_Scifi_World/Materials/Master/M_emissive.M_emissive"));
		if (!Sphere || !Glow || !Body->DoesSocketExist(DCCBench::WraithEyesSocket))
		{
			return;
		}
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			UStaticMeshComponent* Eye = NewObject<UStaticMeshComponent>(Character);
			Eye->ComponentTags.Add(TEXT("WraithEye"));
			Eye->SetStaticMesh(Sphere);
			Eye->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Eye->SetCastShadow(false);
			Eye->SetupAttachment(Body, DCCBench::WraithEyesSocket);
			Eye->SetRelativeLocation(FVector(Side * 3.3f, 0.0f, 0.0f));
			Eye->SetRelativeScale3D(FVector(0.05f, 0.05f, 0.035f));
			Eye->RegisterComponent();
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Glow, Eye);
			Mid->SetVectorParameterValue(TEXT("Emissive Color"), FLinearColor(0.7f, 0.3f, 1.0f) * 40.0f);
			Eye->SetMaterial(0, Mid);
		}
	}

	void ClearWraithEyes(ADCCCharacterBase* Character)
	{
		if (!Character)
		{
			return;
		}
		TArray<UStaticMeshComponent*> Parts;
		Character->GetComponents<UStaticMeshComponent>(Parts);
		for (UStaticMeshComponent* Part : Parts)
		{
			if (Part && Part->ComponentHasTag(TEXT("WraithEye")))
			{
				Part->DestroyComponent();
			}
		}
	}
}

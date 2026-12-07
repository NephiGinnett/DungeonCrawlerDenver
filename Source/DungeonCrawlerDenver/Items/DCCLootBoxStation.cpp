#include "Items/DCCLootBoxStation.h"

#include "Characters/DCCCharacterBase.h"
#include "Items/DCCInventoryComponent.h"
#include "Progression/DCCAchievementComponent.h"
#include "UI/DCCHUD.h"
#include "GameFramework/PlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "UObject/ConstructorHelpers.h"

ADCCLootBoxStation::ADCCLootBoxStation()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);

	// A crate placeholder until Zoe's Battle Royale Props import lands - see
	// this class's own header comment on why the mesh is swappable per
	// instance rather than fixed here.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaceholderMesh(
		TEXT("/Game/Ice_Station/Meshes/Crates/SM_large_crate_01.SM_large_crate_01"));
	if (PlaceholderMesh.Succeeded())
	{
		Mesh->SetStaticMesh(PlaceholderMesh.Object);
	}

	// Default is Bronze-coloured; every other tier's station overrides this
	// per instance once placed, same as the mesh.
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Mesh);
	Glow->SetRelativeLocation(FVector(0.0f, 0.0f, 30.0f));
	Glow->IntensityUnits = ELightUnits::Candelas;
	Glow->SetIntensity(4000.0f);
	Glow->SetLightColor(FLinearColor(0.8f, 0.45f, 0.2f));
	Glow->SetAttenuationRadius(350.0f);
	Glow->SetCastShadows(false);
}

void ADCCLootBoxStation::TryPlayerInteract(ADCCCharacterBase* Interactor)
{
	if (!Interactor || !Interactor->Inventory)
	{
		return;
	}

	// One way to open boxes (2026-12-05): every station, whatever its tier, opens the loot box screen
	// (UI/DCCHUD_LootBoxScreen.cpp), the same one the Tab menu's LOOT BOXES button opens. A station used to open one box
	// of its tier in the world, or (Tier None) run the old reveal that lined boxes up on the floor. Pending achievement
	// rewards are claimed first, so the boxes they pay are on the screen when it opens. This runs on the machine of the
	// player who pressed E; the claims and the opening are still decided by the host.
	if (Interactor->Achievements)
	{
		TArray<FName> Waiting;
		Interactor->Achievements->GetPendingRewardIds(Waiting);
		for (const FName& Id : Waiting)
		{
			Interactor->Achievements->RequestClaimReward(Id);
		}
	}
	const APlayerController* PC = Cast<APlayerController>(Interactor->GetController());
	if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		if (!Hud->IsLootBoxScreenOpen())
		{
			Hud->ToggleLootBoxScreen();
		}
	}
}

// The Den's workbenches and food station (2026-11-30). Three benches stand along the north wall as gray blueprint outlines
// until someone pays their salvage; then they are solid and E opens their recipe list. A food station stands by them:
// E fills you up and packs a few rations. Everything on the Safe Room's side, nothing for the mountain to know about.

#include "Arcade/DCCArcadeGames.h"

#include "Arcade/DCCClimbItems.h"
#include "Arcade/DCCCrafting.h"
#include "Arcade/DCCWalletComponent.h"
#include "Arcade/DCCTraining.h"
#include "Arcade/DCCSupercanFight.h"
#include "Characters/DCCCharacterBase.h"
#include "EngineUtils.h"
#include "Engine/TextRenderActor.h"
#include "GameFramework/PlayerState.h"
#include "Items/DCCInventoryComponent.h"
#include "Session/DCCContinue.h"
#include "Session/DCCIntegrity.h"
#include "Session/DCCProfile.h"
#include "UI/DCCHUD.h"

namespace
{
	constexpr float BenchReach = 260.0f;
	constexpr int32 RationCap = 4;
}

FVector ADCCArcadeLobby::BenchCenter(int32 Index) const
{
	return GetActorLocation() + FVector(-1900.0f + Index * 650.0f, 1450.0f, 0.0f);
}

FVector ADCCArcadeLobby::FoodStationCenter() const
{
	return GetActorLocation() + FVector(2250.0f, 1450.0f, 0.0f);
}

int32 ADCCArcadeLobby::BenchNear(const ADCCCharacterBase* Who) const
{
	if (!Who)
	{
		return -1;
	}
	for (int32 i = 0; i < DCCCrafting::Count; ++i)
	{
		if (FVector::Dist2D(Who->GetActorLocation(), BenchCenter(i) + FVector(0, -150.0f, 0)) < BenchReach)
		{
			return i;
		}
	}
	return -1;
}

bool ADCCArcadeLobby::NearFoodStation(const ADCCCharacterBase* Who) const
{
	return Who && FVector::Dist2D(Who->GetActorLocation(), FoodStationCenter() + FVector(0, -150.0f, 0)) < BenchReach;
}

bool ADCCArcadeLobby::CanUse(const ADCCCharacterBase* Who) const
{
	// The Training Grounds' bell and the pit's difficulty meter (2026-12-07).
	if (const ADCCTrainingGrounds* Training = ADCCTrainingGrounds::Get(GetWorld()); Training && Training->CanUse(Who))
	{
		return true;
	}
	// The Supercan's can (2026-12-07).
	if (const ADCCSupercanFight* Supercan = ADCCSupercanFight::Get(GetWorld()); Supercan && Supercan->CanUse(Who))
	{
		return true;
	}
	return UsesVotePads() ? false : (BenchNear(Who) >= 0 || NearFoodStation(Who) || NearFeatureSign(Who));
}

bool ADCCArcadeLobby::NearFeatureSign(const ADCCCharacterBase* Who) const
{
	return Who && !UsesVotePads() && FVector::Dist2D(Who->GetActorLocation(), FeatureSignSpot()) < 450.0f;
}

void ADCCArcadeLobby::Use(ADCCCharacterBase* Who)
{
	if (!Who || !Who->Wallet)
	{
		return;
	}
	if (ADCCTrainingGrounds* Training = ADCCTrainingGrounds::Get(GetWorld()); Training && Training->CanUse(Who))
	{
		Training->Use(Who);
		return;
	}
	if (ADCCSupercanFight* Supercan = ADCCSupercanFight::Get(GetWorld()); Supercan && Supercan->CanUse(Who))
	{
		Supercan->Use(Who);
		return;
	}
	if (NearFeatureSign(Who))
	{
		// The suggestion box's board: the vote screen opens on this player's screen. Casting goes through Server_FeatureVote.
		Who->Wallet->Client_OpenBench(UDCCWalletComponent::FeatureVoteScreen);
		return;
	}
	if (NearFoodStation(Who))
	{
		// A hot meal, and a few rations for the road. The hunger carries into the crawl (Wallet SavedHunger / SavedFoods).
		Who->Wallet->SavedHunger = 100.0f;
		int32 Packed = 0;
		const FName Rations[] = { DCCClimbItems::GreenChileBurrito, DCCClimbItems::Jerky };
		for (const FName& Ration : Rations)
		{
			if (Who->Wallet->SavedFoods.Num() < RationCap)
			{
				Who->Wallet->SavedFoods.Add(Ration);
				++Packed;
			}
		}
		Who->Wallet->Tell(Packed > 0 ? FString::Printf(TEXT("Fed. You packed %d rations for the road (you carry up to %d)."), Packed, RationCap)
			: FString(TEXT("Fed. Your pack is already full of rations.")));
		return;
	}
	const int32 Bench = BenchNear(Who);
	if (Bench < 0)
	{
		return;
	}
	if (BenchMask & (1 << Bench))
	{
		Who->Wallet->Client_OpenBench(Bench);
		return;
	}
	// A blueprint: pay to build it.
	const APlayerState* State = Who->GetPlayerState();
	const int32 Have = State ? FMath::RoundToInt(DCCProfile::Get(State, TEXT("Siege"), TEXT("Salvage"))) : 0;
	const int32 Cost = DCCCrafting::BuildCost(Bench);
	if (Have < Cost)
	{
		Who->Wallet->Tell(FString::Printf(TEXT("%s: needs %d salvage to build. You have %d. Salvage comes from tower defense and from beating things in the mine."),
			DCCCrafting::BenchName(Bench), Cost, Have));
		return;
	}
	DCCProfile::Add(State, TEXT("Siege"), TEXT("Salvage"), -float(Cost));
	BenchMask |= uint8(1 << Bench);
	DCCDen::SaveBenchMask(BenchMask);
	Who->Wallet->Tell(FString::Printf(TEXT("Built: %s. Press E to use it."), DCCCrafting::BenchName(Bench)));
}

void UDCCWalletComponent::Client_OpenBench_Implementation(int32 Bench)
{
	if (Bench == FeatureVoteScreen)
	{
		const APawn* Pawn = Cast<APawn>(GetOwner());
		const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
		if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
		{
			Hud->OpenFeatureVote();
		}
		return;
	}
	OpenBench = Bench;
}

void UDCCWalletComponent::Server_Craft_Implementation(FName RecipeId)
{
	ADCCCharacterBase* Who = Cast<ADCCCharacterBase>(GetOwner());
	const DCCCrafting::FRecipe* Recipe = DCCCrafting::Find(RecipeId);
	if (!Who || !Recipe || !DCCIntegrity::Allow(Who, TEXT("craft"), 2.0f, 4.0f))
	{
		return;
	}
	const ADCCArcadeLobby* Den = nullptr;
	for (TActorIterator<ADCCArcadeLobby> It(GetWorld()); It; ++It) { Den = *It; break; }
	if (!Den || Den->BenchNear(Who) != int32(Recipe->Bench) || !(Den->BenchMask & (1 << int32(Recipe->Bench))))
	{
		return; // stand at the built bench it belongs to
	}
	const APlayerState* State = Who->GetPlayerState();
	if (!State || DCCProfile::Get(State, TEXT("Siege"), TEXT("Salvage")) < Recipe->Salvage)
	{
		Tell(FString::Printf(TEXT("%s needs %d salvage."), Recipe->Name, Recipe->Salvage));
		return;
	}
	if (Recipe->Result == DCCCrafting::EResult::Ration)
	{
		if (SavedFoods.Num() >= RationCap)
		{
			Tell(TEXT("Your pack is full of rations."));
			return;
		}
		SavedFoods.Add(Recipe->Item);
	}
	else if (!Who->Inventory || !Who->Inventory->AddGearRecord(Recipe->Item))
	{
		return;
	}
	DCCProfile::Add(State, TEXT("Siege"), TEXT("Salvage"), -float(Recipe->Salvage));
	Tell(FString::Printf(TEXT("Made: %s."), Recipe->Name));
}

// ---- Local visuals ------------------------------------------------------------------------------------------------------

void ADCCArcadeLobby::RefreshBenches()
{
	if (UsesVotePads())
	{
		return;
	}
	if (BenchesDrawnMask == BenchMask && bBenchesDrawn)
	{
		return;
	}
	bBenchesDrawn = true;
	BenchesDrawnMask = BenchMask;
	for (int32 i = 0; i < DCCCrafting::Count; ++i)
	{
		DestroyLocal(BenchActors[i]);
		const FVector At = BenchCenter(i);
		const FLinearColor Colour = DCCCrafting::BenchColour(i);
		auto Keep = [&](AActor* A) { if (A) { BenchActors[i].Add(A); } };
		if (BenchMask & (1 << i))
		{
			// Built: a solid bench in the bench's colour, with its tools on top.
			Keep(Block(At + FVector(0, 0, 45.0f), FVector(260, 110, 90), FLinearColor(0.16f, 0.1f, 0.06f), 0.0f, true));
			Keep(Block(At + FVector(0, 0, 95.0f), FVector(280, 125, 10), Colour * 0.8f, 0.0f, false));
			if (i == DCCCrafting::Mechanics)
			{
				Keep(Shape(TEXT("Cylinder"), At + FVector(-80, 0, 130.0f), FVector(50, 50, 60), FLinearColor(0.3f, 0.3f, 0.32f), FRotator::ZeroRotator, false)); // an anvil
				Keep(Block(At + FVector(70, 0, 118.0f), FVector(60, 36, 36), FLinearColor(0.25f, 0.25f, 0.28f), 0.0f, false));
			}
			else if (i == DCCCrafting::Alchemy)
			{
				for (int32 k = -1; k <= 1; ++k)
				{
					Keep(Shape(TEXT("Sphere"), At + FVector(k * 70.0f, 0, 125.0f), FVector(38, 38, 44), Colour, FRotator::ZeroRotator, false)); // jars
				}
			}
			else
			{
				Keep(Block(At + FVector(0, 0, 125.0f), FVector(150, 80, 40), FLinearColor(0.2f, 0.2f, 0.22f), 0.0f, false));
				Keep(Shape(TEXT("Sphere"), At + FVector(40, 0, 160.0f), FVector(26, 26, 26), FLinearColor(1.0f, 0.5f, 0.2f), FRotator::ZeroRotator, false));
			}
			Keep(Sign(At + FVector(0, -62.0f, 260.0f), -90.0f, DCCCrafting::BenchName(i), Colour.ToFColor(true), 28.0f));
			Keep(Sign(At + FVector(0, -62.0f, 222.0f), -90.0f, TEXT("E: use"), FColor(235, 230, 220), 16.0f));
		}
		else
		{
			// A blueprint: just the outline of the bench, in gray, and what it takes.
			const FVector Half(130.0f, 55.0f, 50.0f);
			const FLinearColor Gray(0.55f, 0.58f, 0.62f);
			const FVector Centre = At + FVector(0, 0, 50.0f);
			for (float Y : { -1.0f, 1.0f })
			{
				for (float Z : { -1.0f, 1.0f })
				{
					Keep(Block(Centre + FVector(0, Y * Half.Y, Z * Half.Z), FVector(Half.X * 2.0f, 4.0f, 4.0f), Gray, 0.0f, false));
				}
			}
			for (float X : { -1.0f, 1.0f })
			{
				for (float Y : { -1.0f, 1.0f })
				{
					Keep(Block(Centre + FVector(X * Half.X, Y * Half.Y, 0), FVector(4.0f, 4.0f, Half.Z * 2.0f), Gray, 0.0f, false));
				}
				for (float Z : { -1.0f, 1.0f })
				{
					Keep(Block(Centre + FVector(X * Half.X, 0, Z * Half.Z), FVector(4.0f, Half.Y * 2.0f, 4.0f), Gray, 0.0f, false));
				}
			}
			Keep(Sign(At + FVector(0, -62.0f, 200.0f), -90.0f, FString::Printf(TEXT("BLUEPRINT: %s"), DCCCrafting::BenchName(i)), FColor(190, 200, 215), 24.0f));
			Keep(Sign(At + FVector(0, -62.0f, 168.0f), -90.0f, FString::Printf(TEXT("E: build, %d salvage"), DCCCrafting::BuildCost(i)), FColor(235, 230, 220), 16.0f));
		}
	}
}

void ADCCArcadeLobby::BuildFoodStation()
{
	const FVector At = FoodStationCenter();
	const FLinearColor Green(0.4f, 0.95f, 0.5f);
	Block(At + FVector(0, 0, 55.0f), FVector(300, 120, 110), FLinearColor(0.12f, 0.16f, 0.1f), 0.0f, true);
	Block(At + FVector(0, 0, 112.0f), FVector(320, 135, 10), Green * 0.8f, 0.0f, false);
	Shape(TEXT("Sphere"), At + FVector(-90, 0, 140.0f), FVector(44, 44, 44), FLinearColor(0.9f, 0.2f, 0.2f), FRotator::ZeroRotator, false);
	Block(At + FVector(10, 0, 140.0f), FVector(70, 50, 30), FLinearColor(0.8f, 0.6f, 0.3f), 0.0f, false);
	Block(At + FVector(110, 0, 135.0f), FVector(50, 50, 40), FLinearColor(0.45f, 0.75f, 0.3f), 0.0f, false);
	Sign(At + FVector(0, -70.0f, 280.0f), -90.0f, TEXT("FOOD STATION"), Green.ToFColor(true), 30.0f);
	Sign(At + FVector(0, -70.0f, 240.0f), -90.0f, TEXT("E: eat, and pack rations. Hunger follows you into the dungeon."), FColor(235, 230, 220), 14.0f);
	Light(At + FVector(0, -80, 280), Green, 3000.0f, 700.0f);
}

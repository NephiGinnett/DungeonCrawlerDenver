#include "Arcade/DCCCrafting.h"

#include "Arcade/DCCClimbItems.h"

namespace DCCCrafting
{
	const TArray<FRecipe>& All()
	{
		static const TArray<FRecipe> Recipes = {
			// Mechanics: the bay. Gear that exists already, put together from salvage.
			{ TEXT("ShopNail"), Mechanics, TEXT("Shop Nail"), TEXT("The cordless drill the renovation left behind. It fires what it drills."), 6, EResult::Gear, TEXT("NailGunPro") },
			{ TEXT("PipeBomb"), Mechanics, TEXT("Pipe Bomb"), TEXT("Hardware aisle, pushed past its warranty."), 8, EResult::Gear, TEXT("PipeBombHardwareSpecial") },
			{ TEXT("Dynamite"), Mechanics, TEXT("Dynamite, One Stick"), TEXT("Single stick. Singular consequence."), 5, EResult::Gear, TEXT("DynamiteBundledSingle") },
			// Alchemy: the break-room still. Drinks you carry and swig off the belt's food slot.
			{ TEXT("ShiftCoffee"), Alchemy, TEXT("Shift Coffee"), TEXT("Stamina back to full, even on the wall. The pot has been on since March."), 3, EResult::Ration, DCCClimbItems::TrailMix },
			{ TEXT("HouseTonic"), Alchemy, TEXT("House Tonic"), TEXT("Takes the edge off the hunger. Tastes of regret and oranges."), 3, EResult::Ration, DCCClimbItems::Jerky },
			// Kitchen: what used to feed a shift.
			{ TEXT("Burrito"), Kitchen, TEXT("Green Chile Burrito"), TEXT("Hunger gone. Foil and all."), 4, EResult::Ration, DCCClimbItems::GreenChileBurrito },
			{ TEXT("Granola"), Kitchen, TEXT("Granola Bar"), TEXT("Less hungry, and a little stamina back."), 2, EResult::Ration, DCCClimbItems::GranolaBar },
			{ TEXT("Apple"), Kitchen, TEXT("Apple"), TEXT("A little less hungry. Technically a salad."), 1, EResult::Ration, DCCClimbItems::Apple },
		};
		return Recipes;
	}

	const FRecipe* Find(FName Id)
	{
		return All().FindByPredicate([Id](const FRecipe& R) { return R.Id == Id; });
	}

	const TCHAR* BenchName(int32 Bench)
	{
		static const TCHAR* Names[] = { TEXT("MECHANICS BENCH"), TEXT("ALCHEMY STILL"), TEXT("KITCHEN") };
		return Names[FMath::Clamp(Bench, 0, 2)];
	}

	const TCHAR* BenchLine(int32 Bench)
	{
		static const TCHAR* Lines[] = { TEXT("Nail guns, bombs, and other receipts."), TEXT("The break-room still. Drinks."), TEXT("What used to feed a shift.") };
		return Lines[FMath::Clamp(Bench, 0, 2)];
	}

	int32 BuildCost(int32 Bench)
	{
		static const int32 Costs[] = { 6, 6, 4 };
		return Costs[FMath::Clamp(Bench, 0, 2)];
	}

	FLinearColor BenchColour(int32 Bench)
	{
		static const FLinearColor Colours[] = { FLinearColor(1.0f, 0.6f, 0.2f), FLinearColor(0.6f, 0.4f, 1.0f), FLinearColor(0.4f, 0.95f, 0.5f) };
		return Colours[FMath::Clamp(Bench, 0, 2)];
	}
}

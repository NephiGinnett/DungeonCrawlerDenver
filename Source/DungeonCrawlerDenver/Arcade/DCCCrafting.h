#pragma once

#include "CoreMinimal.h"

/**
 * The Den's workbenches (2026-11-30, Zoe: "several work benches inside the safe room that have to be built. Like they show
 * up as gray blueprint outlines for now and can be built and then used"). Three benches, each a blueprint until a player
 * pays its salvage; built, they stay built (Session/DCCContinue's den save). A built bench crafts from a short recipe list
 * for salvage. The brief this follows is Docs/crafting-benches.md: salvage is the material, results are existing items.
 *
 * Salvage comes from tower defense and, since this change, from beating things in the mine.
 */
namespace DCCCrafting
{
	enum EBench : int32 { Mechanics = 0, Alchemy = 1, Kitchen = 2, Count = 3 };
	enum class EResult : uint8 { Gear, Ration };

	struct FRecipe
	{
		FName Id;
		EBench Bench;
		const TCHAR* Name;
		const TCHAR* Line;
		int32 Salvage;
		EResult Result;
		FName Item; // a DT_DCCEquipment id for Gear, a Fourteener food id for Ration
	};

	const TArray<FRecipe>& All();
	const FRecipe* Find(FName Id);
	const TCHAR* BenchName(int32 Bench);
	const TCHAR* BenchLine(int32 Bench);
	int32 BuildCost(int32 Bench);
	FLinearColor BenchColour(int32 Bench);
}

#pragma once

#include "CoreMinimal.h"
#include "Items/DCCLootContainer.h"
#include "DCCLootContainerVariants.generated.h"

// ---------------------------------------------------------------------------
// FOUR CURATED CHESTS
//
// ADCCLootContainer's LootTable is instance-editable, so any chest can be
// authored by hand once MCP is available. These four exist so the floor has
// *something* to place today: each is a C++ subclass with its contents
// guaranteed (Chance = 1.0), matching the pattern DCCPickupVariants already
// uses for the same reason - a constructor is automatable and reviewable in a
// diff, where an MCP-authored Blueprint instance is neither until the editor
// is back.
//
// All four spawn ADCCPickup_Equipment for their gear entries, which resolves
// its own ground mesh from DT_DCCEquipment - no per-item C++ class needed.
// ---------------------------------------------------------------------------

/** Melee gear, kitchen theme: the mallet, the knife, the skillet. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCLootContainer_KitchenDrawer : public ADCCLootContainer
{
	GENERATED_BODY()

public:
	ADCCLootContainer_KitchenDrawer();
};

/** Melee gear, "management" theme: the fire axe, the wall sword, the shield. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCLootContainer_Armory : public ADCCLootContainer
{
	GENERATED_BODY()

public:
	ADCCLootContainer_Armory();
};

/**
 * Ranged gear - the crossbow, the nail gun, the flare gun.
 *
 * The headline chest: three items with real AttackRangeOverride values, so a
 * crawler who opens this one plays differently afterward rather than just
 * holding a reskinned melee weapon.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCLootContainer_Quartermaster : public ADCCLootContainer
{
	GENERATED_BODY()

public:
	ADCCLootContainer_Quartermaster();
};

/** Head/Body/Trinket gear plus a real gold stash - the payday chest. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCLootContainer_ManagementLockbox : public ADCCLootContainer
{
	GENERATED_BODY()

public:
	ADCCLootContainer_ManagementLockbox();
};

/** Trinkets and small personal effects nobody came back to claim. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCLootContainer_LostAndFound : public ADCCLootContainer
{
	GENERATED_BODY()

public:
	ADCCLootContainer_LostAndFound();
};

/** Safety/utility gear - a supply locker theme, distinct from the Quartermaster's weapons. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCLootContainer_SafetyLocker : public ADCCLootContainer
{
	GENERATED_BODY()

public:
	ADCCLootContainer_SafetyLocker();
};

/**
 * The old miner's pack, in the Center (2026-11-29): three sticks of dynamite. The Red Rock Resinator's golems are Vulnerable
 * to Fire, and the dynamite is a thrown Fire blast, so the pack is the fight's lesson in a bag. See Arcade/DCCMountainCenter.cpp.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCLootContainer_OldMinersPack : public ADCCLootContainer
{
	GENERATED_BODY()

public:
	ADCCLootContainer_OldMinersPack();
};

/**
 * The mine's chests (2026-12-03, Zoe: "Cave style loot only. Maybe more dynamite." and "fill the loot boxes with torches").
 * A powder box: dynamite and torches first, a few pieces of digging gear, a little gold. ADCCArcadeClimb::SpawnMineLoot
 * makes the deeper ones richer.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCLootContainer_PowderBox : public ADCCLootContainer
{
	GENERATED_BODY()

public:
	ADCCLootContainer_PowderBox();
};

/** A camper's pack, left in a gallery off the mine: torches, a stick or two, whatever they were carrying. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCLootContainer_CampersPack : public ADCCLootContainer
{
	GENERATED_BODY()

public:
	ADCCLootContainer_CampersPack();
};

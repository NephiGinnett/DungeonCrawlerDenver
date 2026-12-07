#pragma once

#include "CoreMinimal.h"

struct FDCCEquipmentDef;
enum class EDCCEquipmentSlot : uint8;

/**
 * Arcade cosmetics (2026-11-13): hats, packs, armour-ish shoulders and auras
 * sold at the Den's Prize Counter. Since 2026-12-05 they are equipment pieces bought
 * with gold (see ToEquipmentDef); the profile only keeps the receipt (who bought what),
 * so a crawler save that lacks a bought piece gets it back in the bag. A few of them do a small thing while worn (the jetpack
 * hops, the pack eases a climb, the plates turn a hit, the helmet lights the way).
 * The rest are still just looks.
 *
 * Each one is a few engine basic shapes (cone, cylinder, sphere, cube), so the
 * catalogue works with no art imported. A part hangs off an anchor (the head or
 * the upper back) and is placed in the CHARACTER's frame (X forward, Y right,
 * Z up), not the bone's, because each Meshy body's bones point a different way.
 */
namespace DCCCosmetics
{
	/** Slots, one item each. */
	extern const FName Head;
	extern const FName Back;
	extern const FName Shoulders;
	extern const FName Aura;
	/** Damage skins (UI/DCCDamageSkins): how your damage numbers look. No parts on the body. */
	extern const FName Numbers;
	/** Looks (2026-12-04): a whole different body, no parts. Swapped in UDCCWalletComponent::RebuildVisuals. */
	extern const FName Look;
	/** Your own Boythrob stage outfit. Never sold: Hiss hands it over at SuitFame ("can I keep the suit?"). Zoe:
	 * "Their boythrob skins should be available via a long fame quest that comes from Hiss Cranson. And i think we'll
	 * include a few others later on." A later look is one more Add in the catalogue with Slot Look and a Price below 0
	 * (quest only), plus a case in UDCCWalletComponent::LookMesh. */
	extern const FName BoythrobLook;
	constexpr int32 SuitFame = 25;

	/** Skins (2026-12-07, Zoe: "We have a few skin variants (3 for scott ... and the boythrob skins) I don't think they
	 *  should be in the shop ... a small viewer that lets you scroll through your discovered skins"). Every Look is a
	 *  skin: never sold, shown on the Tab menu's SKINS page (UI/DCCHUD_Skins.inl), never put on for you. Wearing one
	 *  does something (Zoe: "wearing skins should just grant different effects"). */
	extern const FName ScottPirateLook;
	extern const FName ScottLavaLook;
	extern const FName ScottKenLook;
	extern const FName SupercanLook;

	struct FSkinInfo
	{
		FName Id;
		/** Only this crawler can earn and wear it (profile name), or empty for anyone. */
		const TCHAR* Crawler;
		/** The body (a skeletal mesh on the shared crawler skeleton). Boythrob picks each band member's own. */
		const TCHAR* Mesh;
		/** What wearing it does, in one line. */
		const TCHAR* Effect;
		/** How to earn it, shown greyed out until you have it. */
		const TCHAR* HowToGet;
	};
	/** Every skin, in the order the SKINS page shows them. */
	const TArray<FSkinInfo>& Skins();
	const FSkinInfo* FindSkin(FName Id);
	/** The skin's body for this crawler (the Boythrob outfit is per band member), or empty. */
	FString SkinMeshPath(FName Id, const FString& CrawlerName);
	/** Can this crawler ever have it? */
	bool SkinFor(const FSkinInfo& Skin, const FString& CrawlerName);

	/** Boythrob (Zoe: "a boost to viewers that multiplies depending on the number of other boythrobs in your party. Like
	 *  having 6 boythrobs gives 3x the views"): 1 + N/3 for N crawlers in the outfit here, so one is 1.33x and six 3x. */
	float BoythrobViewerMultiplier(const UWorld* World);

	/** The SKINS page's red dot (2026-12-07, Zoe: "when a player hasn't seen a skin they've unlocked, they see a red
	 *  dot"). Kept on this machine per player name: seeing is a thing your eyes did, not something the host records. */
	bool SkinSeen(const FString& PlayerName, FName SkinId);
	void MarkSkinSeen(const FString& PlayerName, FName SkinId);
	/** Owned skins (a wallet's Owned) this player has not looked at yet. */
	int32 UnseenSkins(const FString& PlayerName, const TArray<FName>& Owned);

	enum class EAnchor : uint8 { HeadTop, UpperBack };

	struct FPart
	{
		const TCHAR* Shape;      // "Cone", "Cylinder", "Sphere" or "Cube" (/Engine/BasicShapes)
		FVector Size;            // cm
		FVector Offset;          // cm, character frame, from the anchor
		FRotator Rotation;       // relative to the character's facing
		FLinearColor Colour;
	};

	struct FItem
	{
		FName Id;
		const TCHAR* Name;
		const TCHAR* Blurb;
		FName Slot;
		int32 Price = 0;
		EAnchor Anchor = EAnchor::HeadTop;
		TArray<FPart> Parts;
	};

	/** Everything the shop sells, cheapest first within each slot. */
	const TArray<FItem>& Catalog();
	const FItem* Find(FName Id);

	/** Display name for a slot ("Head", "Back"...). */
	FString SlotLabel(FName Slot);

	// --- One system (2026-12-05) -----------------------------------------------
	// Zoe: "consolidate the prize counter and plain equipment ... make all of those items equipment pieces instead."
	// Every catalogue item is now an equipment piece: bought for gold, kept in the bag, worn in an equipment slot,
	// shown on the Character tab. The catalogue stays here because its looks are built from basic shapes, which a
	// DataTable row cannot describe; UDCCEquipmentComponent::FindItem asks ToEquipmentDef for any id the table lacks.

	/** The equipment slot a catalogue slot is worn in (Head, Back, Shoulders -> Pauldron, Aura, Numbers, Look -> Outfit). */
	EDCCEquipmentSlot EquipSlotFor(FName Slot);
	/** The other way: the catalogue slot name for an equipment slot, or None if no catalogue item goes there. */
	FName SlotForEquip(EDCCEquipmentSlot Slot);
	/** Fills Out as an equipment row for catalogue item Id. False if Id is not in the catalogue. */
	bool ToEquipmentDef(FName Id, FDCCEquipmentDef& Out);

	/** Ranged gear the prize counter sells for gold. Rows in DT_DCCEquipment, not cosmetics. */
	struct FBoothWeapon
	{
		FName Id;
		const TCHAR* Name;
		const TCHAR* Blurb;
		int32 Price = 0;
	};
	const TArray<FBoothWeapon>& BoothWeapons();

	/** Potions the prize counter sells for gold (2026-12-03). Rows in DT_DCCConsumables; they go in the pack. */
	const TArray<FBoothWeapon>& CounterPotions();
}

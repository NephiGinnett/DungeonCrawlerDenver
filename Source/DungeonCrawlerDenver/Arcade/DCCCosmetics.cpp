#include "Arcade/DCCCosmetics.h"

#include "UI/DCCDamageSkins.h"
#include "Equipment/DCCEquipmentTypes.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "EngineUtils.h"
#include "Misc/ConfigCacheIni.h"

namespace DCCCosmetics
{
	const FName Head(TEXT("Head"));
	const FName Back(TEXT("Back"));
	const FName Shoulders(TEXT("Shoulders"));
	const FName Aura(TEXT("Aura"));
	const FName Numbers(TEXT("Numbers"));
	const FName Look(TEXT("Look"));
	const FName BoythrobLook(TEXT("BoythrobLook"));
	const FName ScottPirateLook(TEXT("ScottPirateLook"));
	const FName ScottLavaLook(TEXT("ScottLavaLook"));
	const FName ScottKenLook(TEXT("ScottKenLook"));
	const FName SupercanLook(TEXT("SupercanLook"));

	namespace
	{
		const FLinearColor Brown(0.32f, 0.17f, 0.07f);
		const FLinearColor DarkBrown(0.12f, 0.06f, 0.03f);
		const FLinearColor Gold(1.0f, 0.75f, 0.2f);
		const FLinearColor White(0.95f, 0.95f, 0.95f);

		TArray<FItem> Build()
		{
			TArray<FItem> Items;
			auto Add = [&Items](const TCHAR* Id, const TCHAR* Name, const TCHAR* Blurb, FName Slot, int32 Price, EAnchor Anchor, TArray<FPart> Parts)
			{
				FItem Item;
				Item.Id = FName(Id);
				Item.Name = Name;
				Item.Blurb = Blurb;
				Item.Slot = Slot;
				Item.Price = Price;
				Item.Anchor = Anchor;
				Item.Parts = MoveTemp(Parts);
				Items.Add(MoveTemp(Item));
			};

			// ---- Head --------------------------------------------------------
			Add(TEXT("PartyHat"), TEXT("Party Hat"), TEXT("For when you summit. Or don't. It's still a party."),
				Head, 40, EAnchor::HeadTop, {
					{ TEXT("Cone"), FVector(22, 22, 30), FVector(0, 0, 15), FRotator::ZeroRotator, FLinearColor(1.0f, 0.3f, 0.75f) },
					{ TEXT("Sphere"), FVector(7, 7, 7), FVector(0, 0, 31), FRotator::ZeroRotator, White },
				});
			Add(TEXT("TrafficCone"), TEXT("Repossessed Traffic Cone"), TEXT("Mile High Recovery Solutions would like it back."),
				Head, 80, EAnchor::HeadTop, {
					{ TEXT("Cone"), FVector(26, 26, 40), FVector(0, 0, 18), FRotator::ZeroRotator, FLinearColor(1.0f, 0.38f, 0.05f) },
					{ TEXT("Cylinder"), FVector(18, 18, 5), FVector(0, 0, 22), FRotator::ZeroRotator, White },
				});
			Add(TEXT("TenGallon"), TEXT("Fort Tiner Ten-Gallon"), TEXT("Holds about two gallons. Nobody at the fort will tell you where the other eight went."),
				Head, 120, EAnchor::HeadTop, {
					{ TEXT("Cylinder"), FVector(62, 62, 3), FVector(0, 0, 1), FRotator::ZeroRotator, Brown },
					{ TEXT("Cylinder"), FVector(29, 29, 19), FVector(0, 0, 11), FRotator::ZeroRotator, Brown },
					{ TEXT("Cylinder"), FVector(30, 30, 4), FVector(0, 0, 4), FRotator::ZeroRotator, DarkBrown },
				});
			Add(TEXT("MinersHelmet"), TEXT("Miner's Helmet"), TEXT("The lamp is on. Dark rooms stop being a guess."),
				Head, 150, EAnchor::HeadTop, {
					{ TEXT("Sphere"), FVector(34, 34, 26), FVector(0, 0, 3), FRotator::ZeroRotator, FLinearColor(1.0f, 0.8f, 0.1f) },
					{ TEXT("Cylinder"), FVector(36, 36, 3), FVector(0, 0, -2), FRotator::ZeroRotator, FLinearColor(0.85f, 0.65f, 0.08f) },
					{ TEXT("Cylinder"), FVector(9, 9, 6), FVector(16, 0, 8), FRotator(90, 0, 0), FLinearColor(0.2f, 0.2f, 0.22f) },
					{ TEXT("Sphere"), FVector(7, 7, 7), FVector(19, 0, 8), FRotator::ZeroRotator, FLinearColor(3.0f, 3.0f, 2.4f) },
				});
			Add(TEXT("FloorBossCrown"), TEXT("Floor Boss Crown"), TEXT("Gold-coloured. The System AI asks that you not test this claim."),
				Head, 400, EAnchor::HeadTop, {
					{ TEXT("Cylinder"), FVector(27, 27, 10), FVector(0, 0, 5), FRotator::ZeroRotator, Gold },
					{ TEXT("Cone"), FVector(7, 7, 10), FVector(12, 0, 14), FRotator::ZeroRotator, Gold },
					{ TEXT("Cone"), FVector(7, 7, 10), FVector(-12, 0, 14), FRotator::ZeroRotator, Gold },
					{ TEXT("Cone"), FVector(7, 7, 10), FVector(0, 12, 14), FRotator::ZeroRotator, Gold },
					{ TEXT("Cone"), FVector(7, 7, 10), FVector(0, -12, 14), FRotator::ZeroRotator, Gold },
					{ TEXT("Sphere"), FVector(5, 5, 5), FVector(13, 0, 6), FRotator::ZeroRotator, FLinearColor(2.0f, 0.1f, 0.2f) },
				});

			// ---- Back --------------------------------------------------------
			Add(TEXT("TrailPack"), TEXT("Trail Backpack"), TEXT("Bedroll on top. Climbing costs less air. The tag was right about that much."),
				Back, 100, EAnchor::UpperBack, {
					{ TEXT("Cube"), FVector(18, 32, 38), FVector(-17, 0, -6), FRotator::ZeroRotator, FLinearColor(0.15f, 0.35f, 0.18f) },
					{ TEXT("Cylinder"), FVector(11, 11, 36), FVector(-16, 0, 17), FRotator(0, 0, 90), FLinearColor(0.15f, 0.25f, 0.6f) },
				});
			Add(TEXT("Cape"), TEXT("Dramatic Cape"), TEXT("Falls hurt less. The drama is unchanged."),
				Back, 200, EAnchor::UpperBack, {
					{ TEXT("Cube"), FVector(3, 44, 78), FVector(-15, 0, -36), FRotator(-8, 0, 0), FLinearColor(0.7f, 0.05f, 0.1f) },
					{ TEXT("Cube"), FVector(6, 46, 6), FVector(-12, 0, 2), FRotator::ZeroRotator, Gold },
				});
			Add(TEXT("HobbyJetpack"), TEXT("Hobby Jetpack"), TEXT("Hold space. It hops, then it hovers until the tanks cough. They are small tanks."),
				Back, 300, EAnchor::UpperBack, {
					{ TEXT("Cylinder"), FVector(13, 13, 36), FVector(-17, 9, -4), FRotator::ZeroRotator, FLinearColor(0.7f, 0.72f, 0.78f) },
					{ TEXT("Cylinder"), FVector(13, 13, 36), FVector(-17, -9, -4), FRotator::ZeroRotator, FLinearColor(0.7f, 0.72f, 0.78f) },
					{ TEXT("Cone"), FVector(11, 11, 9), FVector(-17, 9, -26), FRotator(180, 0, 0), FLinearColor(0.15f, 0.15f, 0.18f) },
					{ TEXT("Cone"), FVector(11, 11, 9), FVector(-17, -9, -26), FRotator(180, 0, 0), FLinearColor(0.15f, 0.15f, 0.18f) },
					{ TEXT("Sphere"), FVector(7, 7, 9), FVector(-17, 9, -32), FRotator::ZeroRotator, FLinearColor(3.0f, 1.0f, 0.2f) },
					{ TEXT("Sphere"), FVector(7, 7, 9), FVector(-17, -9, -32), FRotator::ZeroRotator, FLinearColor(3.0f, 1.0f, 0.2f) },
				});

			// ---- Shoulders (the armour) --------------------------------------
			Add(TEXT("CardboardPlate"), TEXT("Cardboard Plate Armor"), TEXT("Turns aside a little of a hit. Paper cuts remain a risk."),
				Shoulders, 60, EAnchor::UpperBack, {
					{ TEXT("Cube"), FVector(30, 44, 40), FVector(0, 0, -12), FRotator::ZeroRotator, FLinearColor(0.55f, 0.4f, 0.22f) },
					{ TEXT("Cube"), FVector(20, 16, 8), FVector(0, 24, 6), FRotator(0, 0, -20), FLinearColor(0.5f, 0.36f, 0.2f) },
					{ TEXT("Cube"), FVector(20, 16, 8), FVector(0, -24, 6), FRotator(0, 0, 20), FLinearColor(0.5f, 0.36f, 0.2f) },
				});
			Add(TEXT("SpikedPauldrons"), TEXT("Spiked Pauldrons"), TEXT("Turns aside more of a hit. Hugs end quickly."),
				Shoulders, 250, EAnchor::UpperBack, {
					{ TEXT("Sphere"), FVector(20, 20, 16), FVector(0, 22, 6), FRotator::ZeroRotator, FLinearColor(0.35f, 0.35f, 0.38f) },
					{ TEXT("Sphere"), FVector(20, 20, 16), FVector(0, -22, 6), FRotator::ZeroRotator, FLinearColor(0.35f, 0.35f, 0.38f) },
					{ TEXT("Cone"), FVector(6, 6, 13), FVector(0, 24, 18), FRotator(0, 0, 20), FLinearColor(0.85f, 0.85f, 0.9f) },
					{ TEXT("Cone"), FVector(6, 6, 13), FVector(0, -24, 18), FRotator(0, 0, -20), FLinearColor(0.85f, 0.85f, 0.9f) },
				});
			Add(TEXT("PitBossPlate"), TEXT("Pit Boss Plate"), TEXT("Turns aside a lot of a hit. Still warm."),
				Shoulders, 450, EAnchor::UpperBack, {
					{ TEXT("Cube"), FVector(32, 46, 42), FVector(0, 0, -12), FRotator::ZeroRotator, FLinearColor(0.12f, 0.1f, 0.12f) },
					{ TEXT("Cube"), FVector(34, 10, 30), FVector(1, 0, -10), FRotator::ZeroRotator, FLinearColor(1.8f, 0.35f, 0.05f) },
					{ TEXT("Sphere"), FVector(22, 22, 18), FVector(0, 25, 7), FRotator::ZeroRotator, FLinearColor(0.15f, 0.12f, 0.14f) },
					{ TEXT("Sphere"), FVector(22, 22, 18), FVector(0, -25, 7), FRotator::ZeroRotator, FLinearColor(0.15f, 0.12f, 0.14f) },
				});

			// ---- Aura --------------------------------------------------------
			{
				TArray<FPart> Halo;
				for (int32 i = 0; i < 12; ++i)
				{
					const float A = 2.0f * PI * i / 12.0f;
					Halo.Add({ TEXT("Sphere"), FVector(5, 5, 5), FVector(FMath::Cos(A) * 15.0f, FMath::Sin(A) * 15.0f, 16.0f), FRotator::ZeroRotator, FLinearColor(2.5f, 2.0f, 0.6f) });
				}
				Add(TEXT("UsedHalo"), TEXT("Halo (Used)"), TEXT("Stamina comes back a little faster. Previous owner was fine, probably."),
					Aura, 350, EAnchor::HeadTop, MoveTemp(Halo));
			}
			{
				TArray<FPart> Orbit;
				for (int32 i = 0; i < 3; ++i)
				{
					const float A = 2.0f * PI * i / 3.0f;
					Orbit.Add({ TEXT("Sphere"), FVector(8, 8, 8), FVector(FMath::Cos(A) * 28.0f, FMath::Sin(A) * 28.0f, 4.0f), FRotator::ZeroRotator,
						i == 0 ? FLinearColor(0.3f, 2.0f, 2.5f) : i == 1 ? FLinearColor(2.5f, 0.4f, 2.0f) : FLinearColor(2.5f, 2.0f, 0.3f) });
				}
				Add(TEXT("SponsorOrbs"), TEXT("Sponsor Orbs"), TEXT("You move a little quicker. They are watching the pace."),
					Aura, 500, EAnchor::HeadTop, MoveTemp(Orbit));
			}
			// ---- Numbers (2026-11-23): damage skins, nothing worn on the body ----
			for (const DCCDamageSkins::FSkin& Skin : DCCDamageSkins::All())
			{
				Add(*Skin.Id.ToString(), Skin.Name, Skin.Blurb, Numbers, Skin.Price, EAnchor::HeadTop, {});
			}
			// ---- Looks (2026-12-04): quest rewards, Price -1 means it is never sold ----
			Add(TEXT("BoythrobLook"), TEXT("Boythrob Stage Outfit"),
				TEXT("Your outfit from the Boythrob show, yours to keep. Hiss gives it to you once you reach Fame 25. Ask him about the suit."),
				Look, -1, EAnchor::HeadTop, {});
			// Skins (2026-12-07): earned, never sold. What each does is in ToEquipmentDef; how to get one is in Skins().
			Add(TEXT("ScottPirateLook"), TEXT("Pirate Scott"),
				TEXT("Scott, but the high seas. The seas are not high here. Denver is high. Close enough."),
				Look, -1, EAnchor::HeadTop, {});
			Add(TEXT("ScottLavaLook"), TEXT("Lava Scott"),
				TEXT("Scott went in. Something else came out. Lava and fire cannot hurt him now."),
				Look, -1, EAnchor::HeadTop, {});
			Add(TEXT("ScottKenLook"), TEXT("Ken Scott"),
				TEXT("He's just Scott. His job is beach. +2 Charisma."),
				Look, -1, EAnchor::HeadTop, {});
			Add(TEXT("SupercanLook"), TEXT("Supercan Vaughn"),
				TEXT("The sponsor's mascot, worn by the man who beat it. Flies. Punches bounce off the can. -6 Charisma: nobody trusts a can."),
				Look, -1, EAnchor::HeadTop, {});
			return Items;
		}
	}

	const TArray<FItem>& Catalog()
	{
		static const TArray<FItem> Items = Build();
		return Items;
	}

	const FItem* Find(FName Id)
	{
		return Catalog().FindByPredicate([Id](const FItem& Item) { return Item.Id == Id; });
	}

	FString SlotLabel(FName Slot)
	{
		return Slot == Shoulders ? FString(TEXT("Pauldrons")) : Slot == Look ? FString(TEXT("Outfit")) : Slot.ToString();
	}

	EDCCEquipmentSlot EquipSlotFor(FName Slot)
	{
		if (Slot == Back)      { return EDCCEquipmentSlot::Back; }
		if (Slot == Shoulders) { return EDCCEquipmentSlot::Pauldron; }
		if (Slot == Aura)      { return EDCCEquipmentSlot::Aura; }
		if (Slot == Numbers)   { return EDCCEquipmentSlot::Numbers; }
		if (Slot == Look)      { return EDCCEquipmentSlot::Outfit; }
		return EDCCEquipmentSlot::Head;
	}

	FName SlotForEquip(EDCCEquipmentSlot Slot)
	{
		switch (Slot)
		{
		case EDCCEquipmentSlot::Head:     return Head;
		case EDCCEquipmentSlot::Back:     return Back;
		case EDCCEquipmentSlot::Pauldron: return Shoulders;
		case EDCCEquipmentSlot::Aura:     return Aura;
		case EDCCEquipmentSlot::Numbers:  return Numbers;
		case EDCCEquipmentSlot::Outfit:   return Look;
		default:                          return NAME_None;
		}
	}

	bool ToEquipmentDef(FName Id, FDCCEquipmentDef& Out)
	{
		const FItem* Item = Find(Id);
		if (!Item)
		{
			return false;
		}
		Out = FDCCEquipmentDef();
		Out.ItemId = Id;
		Out.DisplayName = FText::FromString(Item->Name);
		Out.Description = FText::FromString(Item->Blurb);
		Out.Slot = EquipSlotFor(Item->Slot);
		// Worth nothing to a vendor: the profile keeps the receipt and puts a bought piece back in the bag, so a
		// resale price would be free money.
		Out.GoldValue = 0;
		// Drawn by UDCCWalletComponent from the catalogue's shapes, never as a socket mesh.
		Out.AttachSocket = NAME_None;
		// What a skin does while worn (2026-12-07).
		if (Id == ScottLavaLook)
		{
			Out.ResistanceDamageType = EDCCDamageType::Fire;
			Out.ResistanceLevel = EDCCResistanceLevel::Immune; // the lava burns as Fire too (ADCCArcadeClimb's lava)
		}
		else if (Id == ScottKenLook)
		{
			Out.BonusCharisma = 2;
		}
		else if (Id == SupercanLook)
		{
			Out.BonusCharisma = -6;
			Out.bGrantsFlight = true;
			// Physical only (2026-12-07, Zoe: not "so many damage types, just physical"). The can itself, the Celestial
			// item, keeps its own list.
			Out.ResistanceDamageType = EDCCDamageType::Physical;
			Out.ResistanceLevel = EDCCResistanceLevel::Resistant;
			Out.AlsoResists = { EDCCDamageType::Bludgeoning, EDCCDamageType::Piercing }; // a mace or a spear is physical too
		}
		return true;
	}

	const TArray<FSkinInfo>& Skins()
	{
		static const TArray<FSkinInfo> All = {
			{ BoythrobLook, TEXT(""), TEXT(""),
				TEXT("More viewers: x1.33 for one Boythrob in the room, up to x3 for six."),
				TEXT("Reach Fame 25 (Hiss Cranson's quest). It is given to you the moment you get there.") },
			{ ScottPirateLook, TEXT("Scott"), TEXT("/Game/DCC/Characters/New/ScottPirate/SK_ScottPirate_New.SK_ScottPirate_New"),
				TEXT("Just the look. Arr."),
				TEXT("Scott only. Beat the Red Rock Resinator.") },
			{ ScottKenLook, TEXT("Scott"), TEXT("/Game/DCC/Characters/New/ScottKen/SK_ScottKen_New.SK_ScottKen_New"),
				TEXT("+2 Charisma."),
				TEXT("Scott only. Reach Fame 10.") },
			{ ScottLavaLook, TEXT("Scott"), TEXT("/Game/DCC/Characters/New/ScottLava/SK_ScottLava_New.SK_ScottLava_New"),
				TEXT("Immune to lava and fire."),
				// Kept vague on purpose (2026-12-07, Zoe): the lava jump and the hidden boss are surprises.
				TEXT("Scott only. Lava is involved. Somehow.") },
			{ SupercanLook, TEXT("Vaughn"), TEXT("/Game/DCC/Characters/New/VaughnSupercan/SK_VaughnSupercan_New.SK_VaughnSupercan_New"),
				TEXT("Fly (belt), resist six kinds of damage, -6 Charisma."),
				TEXT("Vaughn only. A secret.") },
		};
		return All;
	}

	const FSkinInfo* FindSkin(FName Id)
	{
		return Skins().FindByPredicate([Id](const FSkinInfo& Skin) { return Skin.Id == Id; });
	}

	namespace
	{
		const TCHAR* SeenSection = TEXT("DCC.SkinsSeen");
	}

	bool SkinSeen(const FString& PlayerName, FName SkinId)
	{
		TArray<FString> Seen;
		GConfig->GetArray(SeenSection, *PlayerName, Seen, GGameUserSettingsIni);
		return Seen.Contains(SkinId.ToString());
	}

	void MarkSkinSeen(const FString& PlayerName, FName SkinId)
	{
		if (PlayerName.IsEmpty() || SkinSeen(PlayerName, SkinId))
		{
			return;
		}
		TArray<FString> Seen;
		GConfig->GetArray(SeenSection, *PlayerName, Seen, GGameUserSettingsIni);
		Seen.Add(SkinId.ToString());
		GConfig->SetArray(SeenSection, *PlayerName, Seen, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	int32 UnseenSkins(const FString& PlayerName, const TArray<FName>& Owned)
	{
		if (PlayerName.IsEmpty())
		{
			return 0;
		}
		TArray<FString> Seen;
		GConfig->GetArray(SeenSection, *PlayerName, Seen, GGameUserSettingsIni);
		int32 Count = 0;
		for (const FSkinInfo& Skin : Skins())
		{
			Count += (Owned.Contains(Skin.Id) && !Seen.Contains(Skin.Id.ToString())) ? 1 : 0;
		}
		return Count;
	}

	bool SkinFor(const FSkinInfo& Skin, const FString& CrawlerName)
	{
		return !Skin.Crawler || !*Skin.Crawler || CrawlerName.Equals(Skin.Crawler, ESearchCase::IgnoreCase);
	}

	FString SkinMeshPath(FName Id, const FString& CrawlerName)
	{
		if (Id == BoythrobLook)
		{
			// Each band member's own outfit (the same meshes the Boythrob show uses); a crawler not in the band wears Scott's.
			static const TCHAR* Band[] = { TEXT("CJ"), TEXT("Scott"), TEXT("Marcel"), TEXT("Vaughn"), TEXT("Kyle"), TEXT("Zoe") };
			FString Who = TEXT("Scott");
			for (const TCHAR* B : Band)
			{
				if (CrawlerName.Equals(B, ESearchCase::IgnoreCase)) { Who = B; }
			}
			return FString::Printf(TEXT("/Game/DCC/Characters/Boythrob/%s/SK_Boythrob_%s.SK_Boythrob_%s"), *Who, *Who, *Who);
		}
		const FSkinInfo* Skin = FindSkin(Id);
		return Skin && Skin->Mesh ? FString(Skin->Mesh) : FString();
	}

	const TArray<FBoothWeapon>& BoothWeapons()
	{
		static const TArray<FBoothWeapon> Rows = {
			{ FName(TEXT("ConfettiCrossbow")), TEXT("Confetti Crossbow"), TEXT("Left click shoots. Right mouse aims. It used to fire confetti. It does not, now."), 80 },
			{ FName(TEXT("NailGunPro")), TEXT("Cordless Nail Gun"), TEXT("Left click shoots. Right mouse aims. Left behind mid-renovation. The renovation was never finished."), 120 },
			{ FName(TEXT("FlareGunEmergency")), TEXT("Emergency Flare Gun"), TEXT("Left click shoots. Right mouse aims. Break glass. The glass has been broken for a while."), 100 },
		};
		return Rows;
	}

	const TArray<FBoothWeapon>& CounterPotions()
	{
		static const TArray<FBoothWeapon> Rows = {
			{ FName(TEXT("HealthPotionCounter")), TEXT("Health Potion"), TEXT("+30 health, at once. Goes in your pack; drink it from the belt."), 15 },
			{ FName(TEXT("ManaPotionCounter")), TEXT("Mana Potion"), TEXT("+30 mana, at once. Goes in your pack; drink it from the belt."), 15 },
		};
		return Rows;
	}

	float BoythrobViewerMultiplier(const UWorld* World)
	{
		int32 Band = 0;
		if (World)
		{
			for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
			{
				if (It->IsPlayerControlled() && It->IsAlive() && It->Wallet && It->Wallet->WornIn(Look) == BoythrobLook)
				{
					++Band;
				}
			}
		}
		return 1.0f + Band / 3.0f;
	}
}

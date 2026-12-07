#include "UI/DCCCosmeticShopWidget.h"

#include "UI/DCCDamageSkins.h"
#include "EngineUtils.h"
#include "Arcade/DCCArcadeGames.h"

#include "Arcade/DCCChopShop.h"
#include "Arcade/DCCCosmetics.h"
#include "Arcade/DCCClimbItems.h"
#include "Arcade/DCCRallyItems.h"
#include "Arcade/DCCSpray.h"
#include "Arcade/DCCBoombox.h"
#include "Arcade/DCCBounties.h"
#include "Progression/DCCAchievementComponent.h"
#include "Session/DCCProfile.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "Arcade/DCCShopkeeperNPC.h"
#include "Stats/DCCStatsComponent.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "Equipment/DCCEquipmentTypes.h"
#include "Items/DCCInventoryComponent.h"
#include "UI/DCCMenuStyle.h"
#include "UI/DCCItemVisuals.h"
#include "Items/DCCLootBoxTypes.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

// The Den's counter. Rebuilt 2026-11-14 in the System's window style (UI/DCCMenuStyle), after Zoe: the menus were
// "still kind of basic", and "can you have a small image of the item accompany the name to the side or when you
// scroll over it?".
//
//   left    a grid of item tiles: a picture, the name, the price or a state tag
//   right   whatever you hover (or last clicked) at full size: big picture, what it is, what it does, and the one
//           button for it
//   tabs    PRIZES (equipment pieces and the booth's guns, for gold since 2026-12-05), TROPHIES (sell what came home), CHOP SHOP
//           (truck upgrades, for scrap)
// Both balances are always in the header.

using namespace DCCMenu;

namespace
{
	enum class EKind : uint8 { Cosmetic, Gun, Trophy, Chop, Supply, Spray, Bounty, Achievement, Potion, Boombox };

	struct FEntry
	{
		EKind Kind;
		FName Id;
		FString Name;
		FString Blurb;
		FString Caption;   // "HEAD", "RANGED", "ARTIFACT", "TRUCK"
		FLinearColor Colour;
		int32 Price = 0;   // tickets, scrap, or (trophies) what it sells for
		FName Slot;        // cosmetics
		int32 MaxLevel = 0;
		FString PerLevel;
		FString Where;     // trophies: where one is found, shown before you have one
	};

	const TArray<FEntry>& Entries(int32 Tab)
	{
		static TArray<FEntry> Lists[7]; // 6 (SELL) is not tiles: it stays empty
		if (Lists[0].IsEmpty())
		{
			// The spray can first: it is the one prize that is yours in a way nothing else is (2026-11-16).
			Lists[0].Add({ EKind::Spray, DCCSpray::CanId, TEXT("Spray Can"),
				TEXT("Pick any picture from your PC. It is cut square and turned into a pixel stencil: your tag. It goes on your belt: press its number, then click whatever you are looking at (Z from a truck). Everyone sees it, and it stays until the host clears the walls. You can change the picture any time for free."),
				TEXT("YOUR TAG"), Pink, DCCSpray::Price });
			// The boombox (2026-12-07): the same idea for a song.
			Lists[0].Add({ EKind::Boombox, DCCBoombox::Id, TEXT("Boombox"),
				TEXT("Pick any song from your PC (mp3, wav, m4a or wma, up to 6 MB). The boombox goes in your bag: wear it in the trinket slot and it rides on your back, looping your song quietly. Only people near you can hear it. Its belt button switches the music off and on. Change the song any time for free."),
				TEXT("YOUR SONG"), Pink, DCCBoombox::Price });
			for (const DCCCosmetics::FItem& Item : DCCCosmetics::Catalog())
			{
				if (Item.Slot == DCCCosmetics::Look)
				{
					continue; // skins are earned, never sold: the Tab menu's SKINS page shows them (2026-12-07)
				}
				const DCCDamageSkins::FSkin* Skin = DCCDamageSkins::Find(Item.Id);
				FEntry E{ EKind::Cosmetic, Item.Id, Item.Name, Item.Blurb, DCCCosmetics::SlotLabel(Item.Slot).ToUpper(),
					Skin ? Skin->Main : Item.Parts.IsEmpty() ? Cyan : Item.Parts[0].Colour.GetClamped(), Item.Price, Item.Slot };
				Lists[0].Add(E);
			}
			for (const DCCCosmetics::FBoothWeapon& Gun : DCCCosmetics::BoothWeapons())
			{
				Lists[0].Add({ EKind::Gun, Gun.Id, Gun.Name, Gun.Blurb, TEXT("RANGED"), Gold, Gun.Price });
			}
			for (const DCCCosmetics::FBoothWeapon& Potion : DCCCosmetics::CounterPotions())
			{
				Lists[0].Add({ EKind::Potion, Potion.Id, Potion.Name, Potion.Blurb, TEXT("POTION"),
					Potion.Id == TEXT("ManaPotionCounter") ? Cyan : Pink, Potion.Price });
			}
			for (const DCCClimbItems::FItem& Item : DCCClimbItems::All())
			{
				if (Item.Kind == DCCClimbItems::EKind::Artifact)
				{
					FEntry E{ EKind::Trophy, Item.Id, Item.Name, Item.Blurb, TEXT("FOURTEENER ARTIFACT"), Item.Colour, Item.SellValue };
					E.Where = TEXT("Mount Fourteener. Artifact caches sit on the high ledges. It only comes home if you do: fall or die with it and it is gone.");
					Lists[1].Add(E);
				}
			}
			for (const DCCRallyItems::FItem& Item : DCCRallyItems::All())
			{
				if (Item.Kind == DCCRallyItems::EKind::Seized)
				{
					FEntry E{ EKind::Trophy, Item.Id, Item.Name, Item.Blurb, TEXT("SEIZED GOODS"), Item.Colour, Item.SellValue };
					E.Where = TEXT("Repo Rally. Seized goods wait in the infield cache. Finish the shift still carrying it and it is yours.");
					Lists[1].Add(E);
				}
			}
			for (const DCCChopShop::FUpgrade& Up : DCCChopShop::All())
			{
				FEntry E{ EKind::Chop, Up.Id, Up.Name, Up.Blurb, Up.bTickets ? TEXT("FOURTEENER GEAR") : Up.bMine ? TEXT("MINE OUTFITTERS") : TEXT("TRUCK UPGRADE"), Up.Colour, Up.BasePrice };
				E.MaxLevel = Up.MaxLevel;
				E.PerLevel = Up.PerLevel;
				Lists[Up.bTickets ? 4 : Up.bMine ? 3 : 2].Add(E);
			}
			// Fort Tiner's Trading Post: Fourteener kit for this round, for tickets.
			for (const DCCClimbItems::FItem& Item : DCCClimbItems::All())
			{
				if (const int32 Price = DCCClimbItems::SupplyPrice(Item.Id))
				{
					Lists[4].Add({ EKind::Supply, Item.Id, Item.Name, Item.Blurb,
						Item.Food > 0.0f ? TEXT("FOOD") : Item.Kind == DCCClimbItems::EKind::Boost ? TEXT("BOOST") : TEXT("TOOL"), Item.Colour, Price });
				}
			}
		}
		if (Lists[5].IsEmpty())
		{
			// Bounties (DCCBounties): cross-game goals, each paid once.
			for (const DCCBounties::FBounty& B : DCCBounties::All())
			{
				Lists[5].Add({ EKind::Bounty, B.Id, B.Name, B.Blurb, B.Where, B.Colour, B.Reward });
			}
		}
		return Lists[FMath::Clamp(Tab, 0, 6)];
	}

	/** Where the counter was opened: 0 the Safe Room, 1 Fort Tiner (a Fourteener round), 2 Dead Air's outfitters. */
	int32 PlaceOf(const UDCCCosmeticShopWidget* Widget)
	{
		const UWorld* World = Widget ? Widget->GetWorld() : nullptr;
		if (World)
		{
			for (TActorIterator<ADCCArcadeClimb> It(World); It; ++It)
			{
				return 1;
			}
		}
		return Widget && Widget->OpenedWith == 3 ? 2 : 0;
	}

	/** Which tabs show where (2026-12-06, Zoe: "It should only show trophies and trading post"; gold only). */
	bool TabShows(const UDCCCosmeticShopWidget* Widget, int32 Tab, bool bKeeper)
	{
		switch (PlaceOf(Widget))
		{
		case 1: return Tab == 1 || Tab == 4;
		case 2: return Tab == 1 || Tab == 3;
		default: return Tab == 0 || Tab == 1 || Tab == 5 || (Tab == 6 && bKeeper) || (Tab == 2 && DCCChopShop::bShopOpen);
		}
	}

	// The crawler's own achievement table, on top of the standing clears. Rebuilt every time the counter opens.
	void AppendTableAchievements(const UDCCCosmeticShopWidget* Widget, TArray<FEntry>& Out)
	{
		const APlayerController* PC = Widget ? Widget->GetOwningPlayer() : nullptr;
		const ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		const UDCCAchievementComponent* Ach = Crawler ? UDCCAchievementComponent::Find(const_cast<ADCCCharacterBase*>(Crawler)) : nullptr;
		if (!Ach)
		{
			return;
		}
		TArray<FDCCAchievementDef> Visible;
		Ach->GetVisibleAchievements(Visible);
		int32 Added = 0;
		auto AddRow = [&](const FDCCAchievementDef& Def, int32 State)
		{
			if (Added >= 12)
			{
				return;
			}
			FEntry E;
			E.Kind = EKind::Achievement;
			E.Id = Def.AchievementId;
			E.Name = Def.DisplayName.ToString();
			E.Blurb = Def.Announcement.IsEmpty() ? Def.DisplayName.ToString() : Def.Announcement.ToString();
			E.Caption = TEXT("YOUR RECORD");
			E.Colour = FLinearColor(0.78f, 0.58f, 1.0f);
			E.Price = State;
			TArray<FString> Pay;
			if (Def.ExperienceReward > 0) { Pay.Add(FString::Printf(TEXT("+%d XP"), Def.ExperienceReward)); }
			if (Def.FavorReward != 0) { Pay.Add(FString::Printf(TEXT("%+d FAVOR"), Def.FavorReward)); }
			if (Def.LootBoxReward != EDCCLootBoxTier::None) { Pay.Add(TEXT("A LOOT BOX")); }
			E.PerLevel = Pay.Num() > 0 ? FString::Join(Pay, TEXT("  ")) : TEXT("ON THE RECORD");
			Out.Add(E);
			++Added;
		};
		for (const FDCCAchievementDef& Def : Visible)
		{
			if (!Ach->IsUnlocked(Def.AchievementId))
			{
				continue;
			}
			bool bClaimed = false;
			for (const FDCCAchievementProgress& Entry : Ach->Progress)
			{
				if (Entry.AchievementId == Def.AchievementId)
				{
					bClaimed = Entry.bRewardClaimed;
					break;
				}
			}
			if (!bClaimed)
			{
				AddRow(Def, 1);
			}
		}
		for (const FDCCAchievementDef& Def : Visible)
		{
			if (!Ach->IsUnlocked(Def.AchievementId))
			{
				AddRow(Def, 0);
			}
		}
	}

	FLinearColor TabColour(int32 Tab)
	{
		return Tab == 0 ? Gold : Tab == 1 ? Pink : Tab == 2 ? Cyan : Tab == 3 ? Mint : Tab == 4 ? FLinearColor(1.0f, 0.62f, 0.25f)
			: Tab == 6 ? FLinearColor(0.55f, 0.95f, 0.5f) : FLinearColor(0.78f, 0.58f, 1.0f);
	}
}

void UDCCCosmeticShopWidget::OpenOn(int32 InTab)
{
	OpenedWith = FMath::Clamp(InTab, 0, 6);
	Tab = OpenedWith;
	SellArmedIndex = INDEX_NONE;
	const int32 Place = PlaceOf(this);
	if (Place == 1 && Tab != 1 && Tab != 4)
	{
		Tab = 4; // Fort Tiner: the Trading Post first
	}
	else if (Place == 0 && (Tab == 3 || Tab == 4 || (Tab == 2 && !DCCChopShop::bShopOpen)))
	{
		Tab = 0;
	}
}

void UDCCCosmeticShopWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
}

UDCCWalletComponent* UDCCCosmeticShopWidget::GetWallet() const
{
	const APlayerController* PC = GetOwningPlayer();
	const ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
	return Crawler ? Crawler->Wallet.Get() : nullptr;
}

FReply UDCCCosmeticShopWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if ((InKeyEvent.GetKey() == EKeys::Escape || InKeyEvent.GetKey() == EKeys::Tab) && OnCloseRequested)
	{
		OnCloseRequested();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

TSharedRef<SWidget> UDCCCosmeticShopWidget::RebuildWidget()
{
	TWeakObjectPtr<UDCCCosmeticShopWidget> Self(this);
	auto Wallet = [Self]() -> UDCCWalletComponent* { return Self.IsValid() ? Self->GetWallet() : nullptr; };

	// Owns a booth gun (equipped, or in the bag).
	auto HasGun = [Wallet](FName Id)
	{
		const UDCCWalletComponent* W = Wallet();
		const ADCCCharacterBase* Crawler = W ? Cast<ADCCCharacterBase>(W->GetOwner()) : nullptr;
		if (W && W->Owned.Contains(Id))
		{
			return true; // owned on the profile, so it is never lost by swapping guns
		}
		if (!Crawler)
		{
			return false;
		}
		if (Crawler->Equipment && Crawler->Equipment->GetEquippedId(EDCCEquipmentSlot::MainHand) == Id)
		{
			return true;
		}
		if (Crawler->Inventory)
		{
			for (const FDCCInventoryItem& Row : Crawler->Inventory->Items)
			{
				if (Row.EquipmentItemId == Id)
				{
					return true;
				}
			}
		}
		return false;
	};

	// ---- what an entry's one button says, whether it can be pressed, and what it does -------------------
	auto InHands = [Wallet](FName Id)
	{
		const UDCCWalletComponent* W = Wallet();
		const ADCCCharacterBase* Crawler = W ? Cast<ADCCCharacterBase>(W->GetOwner()) : nullptr;
		return Crawler && Crawler->Equipment && Crawler->Equipment->GetEquippedId(EDCCEquipmentSlot::MainHand) == Id;
	};
	auto ActionText = [Wallet, HasGun, InHands](const FEntry& E) -> FText
	{
		const UDCCWalletComponent* W = Wallet();
		switch (E.Kind)
		{
		case EKind::Cosmetic:
			if (W && W->WornIn(E.Slot) == E.Id) { return NSLOCTEXT("DCC", "ShopTakeOff", "TAKE OFF"); }
			if (W && W->Owned.Contains(E.Id)) { return NSLOCTEXT("DCC", "ShopWear", "WEAR"); }
			if (E.Price < 0) { return NSLOCTEXT("DCC", "ShopQuestOnly", "ASK HISS"); }
			return FText::Format(NSLOCTEXT("DCC", "ShopBuy", "BUY  {0}"), FText::AsNumber(E.Price));
		case EKind::Gun:
			return InHands(E.Id) ? NSLOCTEXT("DCC", "ShopGunHeld", "IN YOUR HANDS")
				: HasGun(E.Id) ? NSLOCTEXT("DCC", "ShopGunEquip", "EQUIP") : FText::Format(NSLOCTEXT("DCC", "ShopBuyGun", "BUY  {0}"), FText::AsNumber(E.Price));
		case EKind::Trophy:
			if (!W || W->TrophyCount(E.Id) <= 0) { return NSLOCTEXT("DCC", "TrophyNotFound", "NOT FOUND YET"); }
			return E.Price > 0 ? FText::Format(NSLOCTEXT("DCC", "ShopSellGold", "SELL ONE  +{0} GOLD"), FText::AsNumber(E.Price)) : NSLOCTEXT("DCC", "ShopKeepsake", "KEEPSAKE");
		case EKind::Supply:
		case EKind::Potion:
			return FText::Format(NSLOCTEXT("DCC", "ShopBuySupply", "BUY  {0}"), FText::AsNumber(E.Price));
		case EKind::Bounty:
			return W && W->BountyPaid(E.Id) ? NSLOCTEXT("DCC", "BountyPaid", "CLAIMED")
				: W && W->BountyDone(E.Id) ? FText::Format(NSLOCTEXT("DCC", "BountyClaim", "CLAIM  +{0}"), FText::AsNumber(E.Price))
				: NSLOCTEXT("DCC", "BountyNotYet", "NOT YET");
		case EKind::Achievement:
			return E.Price > 0 ? NSLOCTEXT("DCC", "AchClaim", "CLAIM")
				: NSLOCTEXT("DCC", "BountyNotYet", "NOT YET");
		case EKind::Boombox:
			return W && W->Owns(E.Id) ? NSLOCTEXT("DCC", "ShopBoomboxChange", "CHANGE SONG")
				: FText::Format(NSLOCTEXT("DCC", "ShopBoomboxBuy", "BUY  {0}  &  PICK A SONG"), FText::AsNumber(E.Price));
		case EKind::Spray:
			return W && W->Owns(E.Id) ? NSLOCTEXT("DCC", "ShopSprayChange", "CHANGE PICTURE")
				: FText::Format(NSLOCTEXT("DCC", "ShopSprayBuy", "BUY  {0}  &  PICK A PICTURE"), FText::AsNumber(E.Price));
		case EKind::Chop:
		default:
		{
			const int32 Level = W ? W->ChopLevel(E.Id) : 0;
			const DCCChopShop::FUpgrade* Up = DCCChopShop::Find(E.Id);
			return !Up || Level >= Up->MaxLevel ? NSLOCTEXT("DCC", "ChopMaxed", "MAXED")
				: FText::Format(NSLOCTEXT("DCC", "ChopBuy", "UPGRADE  {0}"), FText::AsNumber(DCCChopShop::PriceFor(*Up, Level)));
		}
		}
	};
	auto CanAct = [Wallet, HasGun, InHands](const FEntry& E)
	{
		const UDCCWalletComponent* W = Wallet();
		if (!W) { return false; }
		switch (E.Kind)
		{
		case EKind::Cosmetic: return W->Owned.Contains(E.Id) || (E.Price >= 0 && W->Tickets >= E.Price);
		case EKind::Gun: return HasGun(E.Id) ? !InHands(E.Id) : W->Tickets >= E.Price;
		case EKind::Trophy: return E.Price > 0 && W->TrophyCount(E.Id) > 0;
		case EKind::Supply:
		case EKind::Potion: return W->Tickets >= E.Price;
		case EKind::Spray:
		case EKind::Boombox: return W->Owns(E.Id) || W->Tickets >= E.Price;
		case EKind::Bounty: return W->BountyDone(E.Id) && !W->BountyPaid(E.Id);
		case EKind::Achievement: return E.Price > 0;
		case EKind::Chop:
		default:
		{
			const DCCChopShop::FUpgrade* Up = DCCChopShop::Find(E.Id);
			const int32 Level = W->ChopLevel(E.Id);
			return Up && Level < Up->MaxLevel && (Up->bTickets ? W->Tickets : Up->bMine ? W->MineCredits : W->Scrap) >= DCCChopShop::PriceFor(*Up, Level);
		}
		}
	};
	auto Act = [Wallet, Self](const FEntry& E)
	{
		UDCCWalletComponent* W = Wallet();
		if (!W) { return; }
		switch (E.Kind)
		{
		case EKind::Cosmetic:
			if (W->WornIn(E.Slot) == E.Id) { W->Server_TakeOff(E.Slot); }
			else if (W->Owned.Contains(E.Id)) { W->Server_Wear(E.Id); }
			else { W->Server_Buy(E.Id); }
			break;
		case EKind::Gun:
		case EKind::Potion: W->Server_Buy(E.Id); break;
		case EKind::Trophy: W->Server_SellTrophy(E.Id); break;
		case EKind::Chop: W->Server_BuyChop(E.Id); break;
		case EKind::Supply: W->Server_BuySupply(E.Id); break;
		case EKind::Bounty: W->Server_ClaimBounty(E.Id); break;
		case EKind::Achievement:
			if (ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(W->GetOwner()))
			{
				if (UDCCAchievementComponent* Ach = UDCCAchievementComponent::Find(Crawler))
				{
					Ach->RequestClaimReward(E.Id);
				}
			}
			break;
		case EKind::Boombox:
		{
			// The song is picked here, on this PC; only then is the boombox bought (a cancelled pick costs nothing).
			const APlayerController* PC = Self.IsValid() ? Self->GetOwningPlayer() : nullptr;
			FString Error;
			if (DCCBoombox::PickSong(DCCProfile::KeyFor(PC ? PC->PlayerState : nullptr), Error))
			{
				W->Server_Buy(E.Id);
			}
			else if (!Error.IsEmpty())
			{
				if (const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(W->GetOwner()))
				{
					Crawler->ShowLocalNotice(FText::FromString(Error));
				}
			}
			break;
		}
		case EKind::Spray:
		{
			// The picture is picked here, on this PC; only then is the can bought (a cancelled pick costs nothing).
			const APlayerController* PC = Self.IsValid() ? Self->GetOwningPlayer() : nullptr;
			FString Error;
			if (DCCSpray::PickPicture(DCCProfile::KeyFor(PC ? PC->PlayerState : nullptr), Error))
			{
				W->Server_Buy(E.Id);
			}
			else if (!Error.IsEmpty())
			{
				if (const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(W->GetOwner()))
				{
					Crawler->ShowLocalNotice(FText::FromString(Error));
				}
			}
			break;
		}
		}
	};
	// The small tag in a tile's corner: worn / owned / how many / level.
	auto StateTag = [Wallet, HasGun](const FEntry& E) -> FText
	{
		const UDCCWalletComponent* W = Wallet();
		if (!W) { return FText::GetEmpty(); }
		switch (E.Kind)
		{
		case EKind::Cosmetic:
			return W->WornIn(E.Slot) == E.Id ? NSLOCTEXT("DCC", "TagWorn", "WEARING") : W->Owned.Contains(E.Id) ? NSLOCTEXT("DCC", "TagOwned", "OWNED") : FText::GetEmpty();
		case EKind::Gun: return HasGun(E.Id) ? NSLOCTEXT("DCC", "TagOwned", "OWNED") : FText::GetEmpty(); // EQUIP swaps
		case EKind::Trophy: return W->TrophyCount(E.Id) > 0 ? FText::Format(NSLOCTEXT("DCC", "TagCount", "x{0}"), FText::AsNumber(W->TrophyCount(E.Id))) : FText::GetEmpty();
		case EKind::Supply:
		case EKind::Potion: return FText::GetEmpty();
		case EKind::Spray:
		case EKind::Boombox: return W->Owns(E.Id) ? NSLOCTEXT("DCC", "TagOwned", "OWNED") : FText::GetEmpty();
		case EKind::Bounty: return W->BountyPaid(E.Id) ? NSLOCTEXT("DCC", "TagPaid", "PAID") : W->BountyDone(E.Id) ? NSLOCTEXT("DCC", "TagDone", "DONE") : FText::GetEmpty();
		case EKind::Achievement: return E.Price > 0 ? NSLOCTEXT("DCC", "TagDone", "DONE") : FText::GetEmpty();
		case EKind::Chop:
		default:
		{
			const DCCChopShop::FUpgrade* Up = DCCChopShop::Find(E.Id);
			return FText::Format(NSLOCTEXT("DCC", "TagLevel", "LV {0}/{1}"), FText::AsNumber(W->ChopLevel(E.Id)), FText::AsNumber(Up ? Up->MaxLevel : 0));
		}
		}
	};
	// The price line under a tile's name.
	auto PriceLine = [](const FEntry& E) -> FText
	{
		switch (E.Kind)
		{
		case EKind::Cosmetic:
			if (E.Price < 0) { return FText::Format(NSLOCTEXT("DCC", "PriceQuest", "HISS'S QUEST: REACH FAME {0}"), FText::AsNumber(DCCCosmetics::SuitFame)); }
			return FText::Format(NSLOCTEXT("DCC", "PriceTickets", "{0} GOLD"), FText::AsNumber(E.Price));
		case EKind::Bounty: return FText::Format(NSLOCTEXT("DCC", "PriceBounty", "+{0} GOLD"), FText::AsNumber(E.Price));
		case EKind::Achievement: return FText::FromString(E.PerLevel).ToUpper();
		case EKind::Gun:
		case EKind::Potion:
		case EKind::Spray:
		case EKind::Boombox:
		case EKind::Supply: return FText::Format(NSLOCTEXT("DCC", "PriceTickets", "{0} GOLD"), FText::AsNumber(E.Price));
		case EKind::Trophy: return E.Price > 0 ? FText::Format(NSLOCTEXT("DCC", "PriceSells", "SELLS {0}"), FText::AsNumber(E.Price)) : NSLOCTEXT("DCC", "PriceKeep", "KEEPSAKE");
		case EKind::Chop:
		default: return FText::FromString(E.PerLevel).ToUpper();
		}
	};

	// Tab 5 is the standing clears plus this crawler's achievement table. The table is live, so it is not cached.
	TSharedRef<TArray<FEntry>> Achievements = MakeShared<TArray<FEntry>>();
	*Achievements = Entries(5);
	AppendTableAchievements(this, *Achievements);
	auto ListFor = [Achievements](int32 Which) -> const TArray<FEntry>&
	{
		return Which == 5 ? *Achievements : Entries(Which);
	};
	// A trophy you have at least one of. Ones you have not found still get a tile: a blank to fill.
	auto Found = [Wallet](const FEntry& E)
	{
		const UDCCWalletComponent* W = Wallet();
		return E.Kind != EKind::Trophy || (W && W->TrophyCount(E.Id) > 0);
	};

	// The entry the right panel shows: hovered, else clicked, else the first found one, else the first.
	auto Focused = [Self, ListFor, Found]() -> const FEntry*
	{
		if (!Self.IsValid() || Self->Tab == 6) { return nullptr; }
		const TArray<FEntry>& List = ListFor(Self->Tab);
		for (const FName& Want : { Self->HoverId, Self->SelectedId[FMath::Clamp(Self->Tab, 0, 6)] })
		{
			if (const FEntry* E = List.FindByPredicate([Want](const FEntry& X) { return X.Id == Want; }))
			{
				return E;
			}
		}
		if (const FEntry* E = List.FindByPredicate(Found))
		{
			return E;
		}
		return List.IsEmpty() ? nullptr : &List[0];
	};

	// ---- the tile grids, one per tab -------------------------------------------------------------------------
	auto BuildGrid = [&](int32 Tab) -> TSharedRef<SWidget>
	{
		TSharedRef<SWrapBox> Grid = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(10.0f, 10.0f));
		for (const FEntry& Entry : ListFor(Tab))
		{
			const FEntry E = Entry;
			Grid->AddSlot()
			[
				SNew(SBox).WidthOverride(150.0f).HeightOverride(184.0f)
				[
					SNew(SButton)
					.IsFocusable(false)
					.ContentPadding(FMargin(0.0f))
					.ButtonStyle(CardStyle(E.Colour, false))
					.OnHovered_Lambda([Self, E]() { if (Self.IsValid()) { Self->HoverId = E.Id; } })
					.OnUnhovered_Lambda([Self, E]() { if (Self.IsValid() && Self->HoverId == E.Id) { Self->HoverId = NAME_None; } })
					.OnClicked_Lambda([Self, E]() { if (Self.IsValid()) { Self->SelectedId[Self->Tab] = E.Id; } return FReply::Handled(); })
					[
						SNew(SOverlay)
						+ SOverlay::Slot().Padding(FMargin(10.0f, 10.0f, 10.0f, 8.0f))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
							[
								E.Kind == EKind::Spray
									// The spray can's tile is your own tag, once you have one.
									? StaticCastSharedRef<SWidget>(SNew(SBox).WidthOverride(96.0f).HeightOverride(96.0f)
									[
										SNew(SOverlay)
										+ SOverlay::Slot()[ Icon(E.Id, 96.0f, E.Colour) ]
										+ SOverlay::Slot().Padding(10.0f)
										[
											SNew(SImage).Image_Lambda([Self]() -> const FSlateBrush*
											{
												const APlayerController* PC = Self.IsValid() ? Self->GetOwningPlayer() : nullptr;
												return PC ? DCCSpray::PreviewBrush(DCCProfile::KeyFor(PC->PlayerState)) : nullptr;
											})
										]
									])
									: E.Kind == EKind::Trophy
									// A trophy not found yet is a blank: a dim plate with a question mark.
									? StaticCastSharedRef<SWidget>(SNew(SWidgetSwitcher)
										.WidgetIndex_Lambda([Found, E]() { return Found(E) ? 0 : 1; })
										+ SWidgetSwitcher::Slot()[ Icon(E.Id, 96.0f, E.Colour) ]
										+ SWidgetSwitcher::Slot()
										[
											SNew(SBox).WidthOverride(96.0f).HeightOverride(96.0f)
											[
												SNew(SBorder).BorderImage(Rounded(FLinearColor(1, 1, 1, 0.03f), 48.0f, FLinearColor(1, 1, 1, 0.14f), 1.0f))
												.HAlign(HAlign_Center).VAlign(VAlign_Center)
												[
													SNew(STextBlock).Text(FText::FromString(TEXT("?"))).Font(Font(34, "Light")).ColorAndOpacity(FLinearColor(1, 1, 1, 0.22f))
												]
											]
										])
									: Icon(E.Id, 96.0f, E.Colour)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 0.0f)
							[
								SNew(STextBlock).Font(Font(11, "Bold")).AutoWrapText(true).Justification(ETextJustify::Center)
								.Text_Lambda([Found, E]() { return FText::FromString(Found(E) ? E.Name : FString(TEXT("? ? ?"))); })
								.ColorAndOpacity_Lambda([Found, E]() { return FSlateColor(Found(E) ? Ink : FLinearColor(1, 1, 1, 0.3f)); })
							]
							+ SVerticalBox::Slot().FillHeight(1.0f)[ SNew(SSpacer) ]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
							[
								SNew(STextBlock).Font(Caps(7, 160)).ColorAndOpacity(WithAlpha(TabColour(Tab), 0.85f))
								.Text_Lambda([Found, PriceLine, E]() { return Found(E) ? PriceLine(E) : NSLOCTEXT("DCC", "PriceNotFound", "NOT FOUND YET"); })
							]
						]
						// The selected tile keeps a ring in its colour.
						+ SOverlay::Slot()
						[
							SNew(SBorder).BorderImage(Rounded(FLinearColor::Transparent, 8.0f, E.Colour.GetClamped(), 2.0f))
							.Visibility_Lambda([Self, E]() { return Self.IsValid() && Self->SelectedId[FMath::Clamp(Self->Tab, 0, 6)] == E.Id ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
						]
						+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(6.0f)
						[
							SNew(SBox)
							.Visibility_Lambda([StateTag, E]() { return StateTag(E).IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
							[
								Tag(TAttribute<FText>::CreateLambda([StateTag, E]() { return StateTag(E); }), FSlateColor(Mint))
							]
						]
					]
				]
			];
		}
		TSharedRef<SVerticalBox> Body = SNew(SVerticalBox);
		if (Tab == 1)
		{
			Body->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
			[
				SNew(STextBlock)
				.Text_Lambda([Wallet]()
				{
					const UDCCWalletComponent* W = Wallet();
					int32 Have = 0;
					for (const FEntry& E : Entries(1)) { Have += W && W->TrophyCount(E.Id) > 0 ? 1 : 0; }
					return FText::Format(NSLOCTEXT("DCC", "ShopVaultCount", "{0} of {1} found. Every blank is one still out there: hover it to see where."),
						FText::AsNumber(Have), FText::AsNumber(Entries(1).Num()));
				})
				.Font(Font(11)).ColorAndOpacity(Dim).AutoWrapText(true)
			];
		}
		Body->AddSlot().AutoHeight()[ Grid ];
		return SNew(SScrollBox) + SScrollBox::Slot().Padding(0.0f, 0.0f, 10.0f, 0.0f)[ Body ];
	};

	// ---- the one action button: filled in the tab's colour when it can be pressed, an outline when it cannot ---
	TSharedRef<SWidgetSwitcher> ActionSwitch = SNew(SWidgetSwitcher)
		.WidgetIndex_Lambda([Self, Focused, CanAct]()
		{
			const FEntry* E = Focused();
			return (Self.IsValid() ? FMath::Clamp(Self->Tab, 0, 6) : 0) * 2 + (E && CanAct(*E) ? 1 : 0);
		});
	for (int32 Variant = 0; Variant < 14; ++Variant)
	{
		const bool bReady = (Variant % 2) == 1;
		ActionSwitch->AddSlot()
		[
			SNew(SButton)
			.IsFocusable(false)
			.HAlign(HAlign_Center)
			.ContentPadding(FMargin(18.0f, 12.0f))
			.ButtonStyle(ButtonStyle(TabColour(Variant / 2), bReady))
			.IsEnabled_Lambda([Focused, CanAct, Wallet]()
			{
				const FEntry* E = Focused();
				const UDCCWalletComponent* W = Wallet();
				// Owned cosmetics can always be put on or taken off; the rest need the money or the item.
				return E && W && (CanAct(*E) || (E->Kind == EKind::Cosmetic && W->Owned.Contains(E->Id)));
			})
			.OnClicked_Lambda([Focused, Act]() { if (const FEntry* E = Focused()) { Act(*E); } return FReply::Handled(); })
			[
				SNew(STextBlock).Font(Caps(12, 160))
				.Text_Lambda([Focused, ActionText]() { const FEntry* E = Focused(); return E ? ActionText(*E) : FText::GetEmpty(); })
				.ColorAndOpacity(bReady ? FSlateColor(FLinearColor(0.03f, 0.03f, 0.06f)) : FSlateColor(Ink))
			]
		];
	}

	// ---- the detail panel ----------------------------------------------------------------------------------
	TSharedRef<SWidget> Detail =
		SNew(SBorder).BorderImage(Rounded(Well, 8.0f, Faint, 1.0f)).Padding(FMargin(22.0f, 20.0f))
		.Visibility_Lambda([Focused]() { return Focused() ? EVisibility::Visible : EVisibility::Hidden; })
		[
			SNew(SVerticalBox)
			// The big picture, swapped to whatever is focused.
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SBox).WidthOverride(200.0f).HeightOverride(200.0f)
				[
					SNew(SOverlay)
					+ SOverlay::Slot().Padding(12.0f)
					[
						SNew(SBorder)
						.BorderImage_Lambda([Focused]() { const FEntry* E = Focused(); return Rounded(WithAlpha(E ? E->Colour : Cyan, 0.1f), 88.0f, WithAlpha(E ? E->Colour : Cyan, 0.35f), 1.0f); })
					]
					+ SOverlay::Slot()
					[
						SNew(SImage).Image_Lambda([Focused, Self, Found]() -> const FSlateBrush*
						{
							const FEntry* E = Focused();
							if (E && !Found(*E))
							{
								return nullptr; // a blank stays blank until you find one
							}
							if (E && E->Kind == EKind::Spray && Self.IsValid() && Self->GetOwningPlayer())
							{
								// Your own tag, once you have picked one.
								if (const FSlateBrush* Mine = DCCSpray::PreviewBrush(DCCProfile::KeyFor(Self->GetOwningPlayer()->PlayerState)))
								{
									return Mine;
								}
							}
							return E ? IconBrush(E->Id) : nullptr;
						})
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 14.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock).Font(Caps(8, 220))
				.Text_Lambda([Focused]() { const FEntry* E = Focused(); return FText::FromString(E ? E->Caption : FString()); })
				.ColorAndOpacity_Lambda([Focused]() { const FEntry* E = Focused(); return FSlateColor(WithAlpha(E ? E->Colour : Cyan, 0.9f)); })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock).Font(Font(20, "Light", 10)).ColorAndOpacity(Ink).AutoWrapText(true)
				.Text_Lambda([Focused, Found]()
				{
					const FEntry* E = Focused();
					return FText::FromString(!E ? FString(TEXT("Nothing to show")) : Found(*E) ? E->Name : FString(TEXT("Not found yet")));
				})
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 10.0f, 0.0f, 10.0f)[ Rule() ]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Font(Font(11)).ColorAndOpacity(Dim).AutoWrapText(true).LineHeightPercentage(1.15f)
				.Text_Lambda([Focused, Found]()
				{
					const FEntry* E = Focused();
					return FText::FromString(!E ? FString() : Found(*E) ? E->Blurb : FString::Printf(TEXT("Where to look: %s"), *E->Where));
				})
			]
			// Trophies you have: the facts. How many, what one fetches, what the lot is worth, where it came from.
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 12.0f, 0.0f, 0.0f)
			[
				SNew(SBorder).BorderImage(Rounded(FLinearColor(1, 1, 1, 0.03f), 6.0f, FLinearColor(1, 1, 1, 0.08f), 1.0f)).Padding(FMargin(12.0f, 9.0f))
				.Visibility_Lambda([Focused, Found]() { const FEntry* E = Focused(); return E && E->Kind == EKind::Trophy && Found(*E) ? EVisibility::Visible : EVisibility::Collapsed; })
				[
					SNew(STextBlock).Font(Font(10)).ColorAndOpacity(Ink).AutoWrapText(true).LineHeightPercentage(1.3f)
					.Text_Lambda([Focused, Wallet]()
					{
						const FEntry* E = Focused();
						const UDCCWalletComponent* W = Wallet();
						if (!E || !W) { return FText::GetEmpty(); }
						const int32 Count = W->TrophyCount(E->Id);
						const FString Origin = E->Caption == TEXT("SEIZED GOODS") ? TEXT("Repo Rally, carried home at the end of a shift")
							: TEXT("Mount Fourteener, carried down alive");
						return FText::FromString(E->Price > 0
							? FString::Printf(TEXT("You have:  %d\nSells for:  %d gold each\nThe lot is worth:  %d gold\nFrom:  %s"), Count, E->Price, Count * E->Price, *Origin)
							: FString::Printf(TEXT("You have:  %d\nNot for sale: a keepsake\nFrom:  %s"), Count, *Origin));
					})
				]
			]
			// Chop Shop: the level pips and what each level does.
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 12.0f, 0.0f, 0.0f)
			[
				SNew(SVerticalBox)
				.Visibility_Lambda([Focused]() { const FEntry* E = Focused(); return E && E->Kind == EKind::Chop ? EVisibility::Visible : EVisibility::Collapsed; })
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Font(Caps(8, 160)).ColorAndOpacity(Cyan)
					.Text_Lambda([Focused]() { const FEntry* E = Focused(); return FText::FromString(E ? FString::Printf(TEXT("%s PER LEVEL"), *E->PerLevel.ToUpper()) : FString()); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 0.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 5, 0)[ SNew(SBox).WidthOverride(40.0f).HeightOverride(6.0f)[ SNew(SBorder).BorderImage_Lambda([Focused, Wallet]() { const FEntry* E = Focused(); const UDCCWalletComponent* W = Wallet(); return Rounded(E && W && W->ChopLevel(E->Id) > 0 ? E->Colour : FLinearColor(1, 1, 1, 0.1f), 3.0f); }) ] ]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 5, 0)[ SNew(SBox).WidthOverride(40.0f).HeightOverride(6.0f)[ SNew(SBorder).BorderImage_Lambda([Focused, Wallet]() { const FEntry* E = Focused(); const UDCCWalletComponent* W = Wallet(); return Rounded(E && W && W->ChopLevel(E->Id) > 1 ? E->Colour : FLinearColor(1, 1, 1, 0.1f), 3.0f); }) ] ]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 5, 0)
					[
						SNew(SBox).WidthOverride(40.0f).HeightOverride(6.0f)
						.Visibility_Lambda([Focused]() { const FEntry* E = Focused(); return E && E->MaxLevel >= 3 ? EVisibility::Visible : EVisibility::Collapsed; })
						[ SNew(SBorder).BorderImage_Lambda([Focused, Wallet]() { const FEntry* E = Focused(); const UDCCWalletComponent* W = Wallet(); return Rounded(E && W && W->ChopLevel(E->Id) > 2 ? E->Colour : FLinearColor(1, 1, 1, 0.1f), 3.0f); }) ]
					]
				]
			]
			+ SVerticalBox::Slot().FillHeight(1.0f)[ SNew(SSpacer) ]
			// State, then the one button.
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
			[
				SNew(STextBlock).Font(Caps(8, 160)).ColorAndOpacity(Mint)
				.Text_Lambda([Focused, StateTag]() { const FEntry* E = Focused(); return E ? StateTag(*E) : FText::GetEmpty(); })
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				ActionSwitch
			]
			// The host can wipe every wall (spray tags are kept on the host's PC). Two clicks, so it is never an accident.
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 0.0f)
			[
				SNew(SButton)
				.IsFocusable(false)
				.HAlign(HAlign_Center)
				.ContentPadding(FMargin(14.0f, 7.0f))
				.ButtonStyle(ButtonStyle(Pink, false))
				.Visibility_Lambda([Focused, Self]()
				{
					const FEntry* E = Focused();
					const APlayerController* PC = Self.IsValid() ? Self->GetOwningPlayer() : nullptr;
					const bool bHost = PC && PC->GetWorld() && PC->GetWorld()->GetNetMode() != NM_Client;
					return E && E->Kind == EKind::Spray && bHost ? EVisibility::Visible : EVisibility::Collapsed;
				})
				.OnClicked_Lambda([Self]()
				{
					if (!Self.IsValid()) { return FReply::Handled(); }
					const double Now = FPlatformTime::Seconds();
					if (Now - Self->ClearArmedAt < 5.0)
					{
						Self->ClearArmedAt = 0.0;
						DCCSpray::ClearAll(Self->GetWorld());
						if (const APlayerController* PC = Self->GetOwningPlayer())
						{
							if (const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(PC->GetPawn()))
							{
								Crawler->ShowLocalNotice(NSLOCTEXT("DCC", "SprayCleared", "Every spray tag is gone, in every game."));
							}
						}
					}
					else
					{
						Self->ClearArmedAt = Now;
					}
					return FReply::Handled();
				})
				[
					SNew(STextBlock).Font(Caps(9, 160)).ColorAndOpacity(FSlateColor(Pink))
					.Text_Lambda([Self]()
					{
						return Self.IsValid() && FPlatformTime::Seconds() - Self->ClearArmedAt < 5.0
							? NSLOCTEXT("DCC", "SprayClearSure", "CLICK AGAIN TO CLEAR EVERY TAG")
							: NSLOCTEXT("DCC", "SprayClear", "CLEAR ALL SPRAYS (HOST)");
					})
				]
			]
		];

	// ---- tabs ----------------------------------------------------------------------------------------------
	auto TabButton = [Self](int32 Index, const FText& Label) -> TSharedRef<SWidget>
	{
		auto Variant = [Self, Index, Label](bool bActive)
		{
			return SNew(SButton)
				.IsFocusable(false)
				.ContentPadding(FMargin(20.0f, 8.0f))
				.ButtonStyle(ButtonStyle(TabColour(Index), bActive))
				.OnClicked_Lambda([Self, Index]() { if (Self.IsValid()) { Self->Tab = Index; Self->HoverId = NAME_None; } return FReply::Handled(); })
				[
					SNew(STextBlock).Text(Label).Font(Caps(10, 200))
					.ColorAndOpacity(bActive ? FSlateColor(FLinearColor(0.03f, 0.03f, 0.06f)) : FSlateColor(FMath::Lerp(TabColour(Index), FLinearColor::White, 0.3f)))
				];
		};
		auto Keeper = [Self]() -> bool
		{
			const UWorld* World = Self.IsValid() ? Self->GetWorld() : nullptr;
			if (World) { for (TActorIterator<ADCCShopkeeperNPC> It(World); It; ++It) { return true; } }
			return false;
		};
		return SNew(SBox)
			.Visibility_Lambda([Self, Index, Keeper]() { return Self.IsValid() && TabShows(Self.Get(), Index, Keeper()) ? EVisibility::Visible : EVisibility::Collapsed; })
			.Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
			[
				SNew(SWidgetSwitcher)
				.WidgetIndex_Lambda([Self, Index]() { return Self.IsValid() && Self->Tab == Index ? 1 : 0; })
				+ SWidgetSwitcher::Slot()[ Variant(false) ]
				+ SWidgetSwitcher::Slot()[ Variant(true) ]
			];
	};

	// ---- SELL: Cillinan's counter (2026-12-06, Zoe: "just have a sell button ... it's easy for players to accidentally
	// sell equipment that they have equipped"). What you wear is listed first and cannot be sold; the bag below sells per
	// item, and anything rare or worth 100 gold or more asks twice. ------------------------------------------------------
	auto Me = [Wallet]() -> ADCCCharacterBase*
	{
		UDCCWalletComponent* W = Wallet();
		return W ? Cast<ADCCCharacterBase>(W->GetOwner()) : nullptr;
	};
	auto BagRarity = [Me](int32 Index) -> EDCCLootBoxTier
	{
		const ADCCCharacterBase* C = Me();
		FDCCEquipmentDef Def;
		if (C && C->Inventory && C->Equipment && C->Inventory->Items.IsValidIndex(Index)
			&& !C->Inventory->Items[Index].EquipmentItemId.IsNone() && C->Equipment->FindItem(C->Inventory->Items[Index].EquipmentItemId, Def))
		{
			return Def.Rarity;
		}
		return EDCCLootBoxTier::None;
	};
	auto Risky = [Me, BagRarity](int32 Index)
	{
		const ADCCCharacterBase* C = Me();
		const EDCCLootBoxTier R = BagRarity(Index);
		return (C && C->GetShopSellPrice(Index) >= 100) || (R >= EDCCLootBoxTier::Gold && R <= EDCCLootBoxTier::Celestial);
	};
	auto Armed = [Self](int32 Index) { return Self.IsValid() && Self->SellArmedIndex == Index && FPlatformTime::Seconds() - Self->SellArmedAt < 5.0; };
	auto RarityTint = [](EDCCLootBoxTier R) { return R == EDCCLootBoxTier::None || R > EDCCLootBoxTier::Celestial ? FLinearColor(1, 1, 1, 0.25f) : DCCItemToast::RarityColour(R); };

	// One row: a colour bar, the picture, the name over a small caption, and what is on the right.
	auto SellRow = [](const TAttribute<EVisibility>& Shown, const TAttribute<FSlateColor>& Bar, const TAttribute<const FSlateBrush*>& Picture,
		const TAttribute<FText>& Name, const TAttribute<FText>& Caption, const TSharedRef<SWidget>& Right) -> TSharedRef<SWidget>
	{
		return SNew(SBox).Visibility(Shown).Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
		[
			SNew(SBorder).BorderImage(Rounded(FLinearColor(1, 1, 1, 0.035f), 6.0f, FLinearColor(1, 1, 1, 0.08f), 1.0f)).Padding(FMargin(0.0f, 0.0f, 12.0f, 0.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(4.0f)[ SNew(SBorder).BorderImage(Solid()).BorderBackgroundColor(Bar) ]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.0f, 6.0f, 12.0f, 6.0f)
				[
					SNew(SBox).WidthOverride(44.0f).HeightOverride(44.0f)[ SNew(SImage).Image(Picture) ]
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Text(Name).Font(Font(12, "Bold")).ColorAndOpacity(Ink) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 0.0f)[ SNew(STextBlock).Text(Caption).Font(Caps(7, 160)).ColorAndOpacity(Dim) ]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Right ]
			]
		];
	};

	TSharedRef<SVerticalBox> SellList = SNew(SVerticalBox);
	SellList->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
	[
		SNew(STextBlock).Text(NSLOCTEXT("DCC", "SellWearing", "WEARING  /  NOT FOR SALE")).Font(Caps(8, 220)).ColorAndOpacity(Dim)
	];
	for (int32 Index = 0; Index < 8; ++Index)
	{
		auto Def = [Me, Index](FDCCEquipmentDef& Out) -> bool
		{
			const ADCCCharacterBase* C = Me();
			return C && C->Equipment && C->Equipment->Equipped.IsValidIndex(Index) && C->Equipment->FindItem(C->Equipment->Equipped[Index].ItemId, Out);
		};
		SellList->AddSlot().AutoHeight()
		[
			SellRow(
				TAttribute<EVisibility>::CreateLambda([Def]() { FDCCEquipmentDef D; return Def(D) ? EVisibility::Visible : EVisibility::Collapsed; }),
				TAttribute<FSlateColor>::CreateLambda([Def, RarityTint]() { FDCCEquipmentDef D; return FSlateColor(Def(D) ? RarityTint(D.Rarity) : FLinearColor::Transparent); }),
				TAttribute<const FSlateBrush*>::CreateLambda([Me, Index]() -> const FSlateBrush*
				{
					const ADCCCharacterBase* C = Me();
					return C && C->Equipment && C->Equipment->Equipped.IsValidIndex(Index) ? IconBrush(C->Equipment->Equipped[Index].ItemId) : nullptr;
				}),
				TAttribute<FText>::CreateLambda([Def]() { FDCCEquipmentDef D; return Def(D) ? D.DisplayName : FText::GetEmpty(); }),
				TAttribute<FText>::CreateLambda([Me, Index]()
				{
					const ADCCCharacterBase* C = Me();
					if (!C || !C->Equipment || !C->Equipment->Equipped.IsValidIndex(Index)) { return FText::GetEmpty(); }
					return FText::Format(NSLOCTEXT("DCC", "SellWornIn", "WORN: {0}"),
						StaticEnum<EDCCEquipmentSlot>()->GetDisplayNameTextByValue(static_cast<int64>(C->Equipment->Equipped[Index].Slot)));
				}),
				Tag(NSLOCTEXT("DCC", "SellEquipped", "EQUIPPED"), FSlateColor(Mint)))
		];
	}
	SellList->AddSlot().AutoHeight().Padding(0.0f, 14.0f, 0.0f, 8.0f)
	[
		SNew(STextBlock).Text(NSLOCTEXT("DCC", "SellBag", "IN YOUR BAG")).Font(Caps(8, 220)).ColorAndOpacity(Dim)
	];
	SellList->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
	[
		SNew(STextBlock).Text(NSLOCTEXT("DCC", "SellBagEmpty", "Nothing in your bag to sell. Take gear off on the Tab menu's Inventory page first if you mean to sell it."))
		.Font(Font(11)).ColorAndOpacity(Dim).AutoWrapText(true)
		.Visibility_Lambda([Me]() { const ADCCCharacterBase* C = Me(); return C && C->Inventory && C->Inventory->Items.Num() > 0 ? EVisibility::Collapsed : EVisibility::Visible; })
	];
	for (int32 Index = 0; Index < 48; ++Index)
	{
		auto Valid = [Me, Index]() { const ADCCCharacterBase* C = Me(); return C && C->Inventory && C->Inventory->Items.IsValidIndex(Index); };
		SellList->AddSlot().AutoHeight()
		[
			SellRow(
				TAttribute<EVisibility>::CreateLambda([Valid]() { return Valid() ? EVisibility::Visible : EVisibility::Collapsed; }),
				TAttribute<FSlateColor>::CreateLambda([BagRarity, RarityTint, Index]() { return FSlateColor(RarityTint(BagRarity(Index))); }),
				TAttribute<const FSlateBrush*>::CreateLambda([Me, Valid, Index]() -> const FSlateBrush*
				{
					if (!Valid()) { return nullptr; }
					const FDCCInventoryItem& Item = Me()->Inventory->Items[Index];
					return Item.EquipmentItemId.IsNone() ? nullptr : IconBrush(Item.EquipmentItemId);
				}),
				TAttribute<FText>::CreateLambda([Me, Valid, Index]() { return Valid() ? Me()->Inventory->Items[Index].DisplayName : FText::GetEmpty(); }),
				TAttribute<FText>::CreateLambda([Me, Valid, BagRarity, Index]()
				{
					if (!Valid()) { return FText::GetEmpty(); }
					const EDCCLootBoxTier R = BagRarity(Index);
					const FString Kind = Me()->Inventory->Items[Index].EquipmentItemId.IsNone() ? TEXT("ITEM") : TEXT("GEAR");
					return FText::FromString(R == EDCCLootBoxTier::None || R > EDCCLootBoxTier::Celestial ? Kind
						: FString::Printf(TEXT("%s %s"), *DCCItemToast::RarityName(R).ToUpper(), *Kind));
				}),
				SNew(SBox).MinDesiredWidth(150.0f)
				[
					Button(TAttribute<FText>::CreateLambda([Me, Valid, Armed, Index]()
					{
						if (!Valid()) { return FText::GetEmpty(); }
						return FText::Format(Armed(Index) ? NSLOCTEXT("DCC", "SellSure", "SURE?  +{0}") : NSLOCTEXT("DCC", "SellOne", "SELL  +{0} GOLD"),
							FText::AsNumber(Me()->GetShopSellPrice(Index)));
					}), FLinearColor(0.55f, 0.95f, 0.5f), FOnClicked::CreateLambda([Self, Me, Valid, Risky, Armed, Index]()
					{
						if (!Self.IsValid() || !Valid()) { return FReply::Handled(); }
						if (Risky(Index) && !Armed(Index))
						{
							Self->SellArmedIndex = Index;
							Self->SellArmedAt = FPlatformTime::Seconds();
							return FReply::Handled();
						}
						Self->SellArmedIndex = INDEX_NONE;
						if (UWorld* World = Self->GetWorld())
						{
							for (TActorIterator<ADCCShopkeeperNPC> It(World); It; ++It)
							{
								Me()->ShopSell(*It, Index);
								break;
							}
						}
						return FReply::Handled();
					}), false, true, 10, FMargin(14.0f, 7.0f))
				])
		];
	}
	TSharedRef<SWidget> SellPage = SNew(SScrollBox) + SScrollBox::Slot().Padding(0.0f, 0.0f, 12.0f, 0.0f)[ SellList ];

	TSharedRef<SWidget> Content =
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				Header(PlaceOf(this) == 1 ? NSLOCTEXT("DCC", "FortShopKicker", "SYSTEM  /  FORT TINER")
						: PlaceOf(this) == 2 ? NSLOCTEXT("DCC", "HauntShopKicker", "SYSTEM  /  DEAD AIR")
						: NSLOCTEXT("DCC", "DenShopKicker", "SYSTEM  /  THE SAFE ROOM"),
					TAttribute<FText>::CreateLambda([Self]()
					{
						const int32 T = Self.IsValid() ? Self->Tab : 0;
						return T == 1 ? NSLOCTEXT("DCC", "TrophyTitle", "TROPHY CASE") : T == 2 ? NSLOCTEXT("DCC", "ChopTitle", "THE CHOP SHOP")
							: T == 3 ? NSLOCTEXT("DCC", "MineTitle", "MINE OUTFITTERS") : T == 4 ? NSLOCTEXT("DCC", "TradingTitle", "TRADING POST")
							: T == 5 ? NSLOCTEXT("DCC", "AchieveTitle", "ACHIEVEMENTS") : T == 6 ? NSLOCTEXT("DCC", "SellTitle", "CILLINAN BUYS")
							: NSLOCTEXT("DCC", "DenShopTitle", "PRIZE COUNTER");
					}),
					TAttribute<FSlateColor>::CreateLambda([Self]() { return FSlateColor(Self.IsValid() ? TabColour(Self->Tab) : Gold); }))
			]
			// Gold is the money (2026-12-06, Zoe: "It should just be gold"). Dead Air's credits show only at its outfitters,
			// scrap only if the Chop Shop ever reopens.
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SBox).Visibility_Lambda([Self]() { return Self.IsValid() && Self->Tab == 2 ? EVisibility::Visible : EVisibility::Collapsed; })
				[
					Balance(TAttribute<FText>::CreateLambda([Wallet]() { const UDCCWalletComponent* W = Wallet(); return FText::AsNumber(W ? W->Scrap : 0); }),
						NSLOCTEXT("DCC", "DenShopScrap", "SCRAP"), Cyan)
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SBox).Visibility_Lambda([Self]() { return Self.IsValid() && Self->Tab == 3 ? EVisibility::Visible : EVisibility::Collapsed; })
				[
					Balance(TAttribute<FText>::CreateLambda([Wallet]() { const UDCCWalletComponent* W = Wallet(); return FText::AsNumber(W ? W->MineCredits : 0); }),
						NSLOCTEXT("DCC", "DenShopCredits", "CREDITS"), Mint)
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.0f, 0.0f, 0.0f, 0.0f)
			[
				Balance(TAttribute<FText>::CreateLambda([Wallet]()
				{
					const UDCCWalletComponent* W = Wallet();
					const ADCCCharacterBase* Crawler = W ? Cast<ADCCCharacterBase>(W->GetOwner()) : nullptr;
					return FText::AsNumber(Crawler && Crawler->Stats ? Crawler->Stats->Gold : 0);
				}), NSLOCTEXT("DCC", "DenShopGold", "GOLD"), Gold)
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 16.0f, 0.0f, 0.0f)
		[
			SNew(SHorizontalBox)
			// Which of these show depends on where you are (TabShows): the Safe Room, Fort Tiner, or Dead Air's outfitters.
			+ SHorizontalBox::Slot().AutoWidth()[ TabButton(0, NSLOCTEXT("DCC", "TabPrizes", "PRIZES")) ]
			+ SHorizontalBox::Slot().AutoWidth()[ TabButton(4, NSLOCTEXT("DCC", "TabTrading", "TRADING POST")) ]
			+ SHorizontalBox::Slot().AutoWidth()[ TabButton(3, NSLOCTEXT("DCC", "TabMine", "OUTFITTERS")) ]
			+ SHorizontalBox::Slot().AutoWidth()[ TabButton(1, NSLOCTEXT("DCC", "TabTrophies", "TROPHIES")) ]
			+ SHorizontalBox::Slot().AutoWidth()[ TabButton(6, NSLOCTEXT("DCC", "TabSell", "SELL")) ]
			+ SHorizontalBox::Slot().AutoWidth()[ TabButton(2, NSLOCTEXT("DCC", "TabChop", "CHOP SHOP")) ]
			+ SHorizontalBox::Slot().AutoWidth()[ TabButton(5, NSLOCTEXT("DCC", "TabAchievements", "ACHIEVEMENTS")) ]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).HAlign(HAlign_Right)
			[
				SNew(STextBlock).Font(Font(10)).ColorAndOpacity(Dim)
				.Text_Lambda([Self]()
				{
					return !Self.IsValid() || Self->Tab == 0 ? NSLOCTEXT("DCC", "TabPrizesNote", "Gold from every game. Hover anything to see it.")
						: Self->Tab == 1 ? NSLOCTEXT("DCC", "TabTrophiesNote", "What you brought home. Blanks are still out there.")
						: Self->Tab == 6 ? NSLOCTEXT("DCC", "TabSellNote", "Half what it is worth, in gold. What you wear is not for sale.")
						: Self->Tab == 2 ? NSLOCTEXT("DCC", "TabChopNote", "Scrap from Repo Rally and Neon Mile. Applies next shift.")
						: Self->Tab == 3 ? NSLOCTEXT("DCC", "TabMineNote", "Credits from Dead Air. Kit to go deeper into Mount Fourteener.")
						: Self->Tab == 5 ? NSLOCTEXT("DCC", "TabAchievementsNote", "Clears, and your own record. Each one pays once.")
						: NSLOCTEXT("DCC", "TabTradingNote", "Fort Tiner. Gold for kit you carry up this round.");
				})
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 14.0f, 0.0f, 14.0f)[ Rule(WithAlpha(Cyan, 0.18f)) ]
		+ SVerticalBox::Slot().FillHeight(1.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f)
			[
				SNew(SWidgetSwitcher)
				.WidgetIndex_Lambda([Self]() { return Self.IsValid() ? Self->Tab : 0; })
				+ SWidgetSwitcher::Slot()[ BuildGrid(0) ]
				+ SWidgetSwitcher::Slot()[ BuildGrid(1) ]
				+ SWidgetSwitcher::Slot()[ BuildGrid(2) ]
				+ SWidgetSwitcher::Slot()[ BuildGrid(3) ]
				+ SWidgetSwitcher::Slot()[ BuildGrid(4) ]
				+ SWidgetSwitcher::Slot()[ BuildGrid(5) ]
				+ SWidgetSwitcher::Slot()[ SellPage ]
			]
			// SELL is a list, full width: no picture panel.
			+ SHorizontalBox::Slot().AutoWidth().Padding(16.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SBox).WidthOverride(330.0f)
				.Visibility_Lambda([Self]() { return Self.IsValid() && Self->Tab == 6 ? EVisibility::Collapsed : EVisibility::Visible; })
				[ Detail ]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 14.0f, 0.0f, 0.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(Font(11)).ColorAndOpacity(Mint).AutoWrapText(true)
				.Text_Lambda([Wallet]() { const UDCCWalletComponent* W = Wallet(); return FText::FromString(W ? W->ShopMessage : FString()); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(12.0f, 0.0f, 0.0f, 0.0f)
			[
				Button(NSLOCTEXT("DCC", "DenShopClose", "DONE"), Ink, FOnClicked::CreateLambda([Self]()
				{
					if (Self.IsValid() && Self->OnCloseRequested) { Self->OnCloseRequested(); }
					return FReply::Handled();
				}), false, true, 11, FMargin(28.0f, 9.0f))
			]
		];

	return
		SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(1120.0f).HeightOverride(760.0f)
			[
				Window(Cyan, Content, FMargin(32.0f, 26.0f))
			]
		];
}

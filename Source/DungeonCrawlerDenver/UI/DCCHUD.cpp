#include "UI/DCCHUD.h"
#include "Session/DCCDm.h"
#include "UI/DCCFloatingText.h"
#include "Arcade/DCCFeatureVote.h"
#include "Arcade/DCCMovie.h"
#include "Session/DCCSaveSystem.h"
#include "Session/DCCKeepLoaded.h"
#include "Arcade/DCCCrafting.h"
#include "Session/DCCProfile.h"
#include "Characters/DCCCrawlerDossier.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Session/DCCIntegrity.h"
#include "Session/DCCHold.h"
#include "Arcade/DCCCasino.h"
#include "Arcade/DCCSummons.h"
#include "UObject/StrongObjectPtr.h"
#include "Arcade/DCCChopShop.h"
#include "Engine/TextureRenderTarget2D.h"
#include "CanvasItem.h"
#include "Arcade/DCCRallyThug.h"
#include "GlobalRenderResources.h"
#include "CanvasItem.h"
#include "Onboarding/DCCOnboardingComponent.h"
#include "Arcade/DCCSupercanFight.h"

#include "Characters/DCCCharacterBase.h"
#include "Stats/DCCStatsComponent.h"
#include "Stats/DCCRuleset.h"
#include "Skills/DCCSkillComponent.h"
#include "Items/DCCInventoryComponent.h"
#include "Items/DCCCarryComponent.h"
#include "Items/DCCPickup.h"
#include "Items/DCCLootSource.h"
#include "Items/DCCLootTypes.h"
#include "Progression/DCCAchievementComponent.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "Dialogue/DCCVendorNPC.h"
#include "Engine/DataTable.h"
#include "Progression/DCCCrowdCrawler.h"
#include "Characters/DCCAllyCharacters.h"
#include "Characters/DCCEnemyCharacter_NuclearFamily.h"
#include "Characters/DCCEnemyCharacter_TestBoss.h"
#include "Characters/DCCEnemyCharacter_Voldemortgage.h"
#include "Characters/DCCEnemyCharacter_Wildlife.h"
#include "Characters/DCCEnemyCharacter_Mine.h"
#include "Characters/DCCEnemyCharacter_SurveyDrone.h"
#include "Characters/DCCEnemyCharacter_Corporate.h"
#include "Characters/DCCEnemyCharacter_DebtEater.h"
#include "Quests/DCCQuestComponent.h"
#include "Quests/DCCQuestMarker.h"
#include "Rooms/DCCTaleFloor.h"
#include "Combat/DCCGameState.h"
#include "Arcade/DCCAudience.h"
#include "Combat/DCCBossComponent.h"
#include "Intro/DCCIntroDirector.h"
#include "UI/DCCEventLogTypes.h"
#include "UI/DCCChatterTypes.h"
#include "UI/DCCChatInputWidget.h"
#include "UI/DCCSessionMenuWidget.h"
#include "UI/DCCPauseMenuWidget.h"
#include "UI/DCCCharacterSelectWidget.h"
#include "Dialogue/DCCDialogueNPC.h"
#include "UI/DCCCosmeticShopWidget.h"
#include "UI/DCCCharacterSheetWidget.h"
#include "UI/DCCEventPanelWidget.h"
#include "UI/DCCLook.h"
#include "UI/DCCRoundOverWidget.h"
#include "UI/DCCCageVoteWidget.h"
#include "UI/DCCStarterKitWidget.h"
#include "Equipment/DCCEquipmentTypes.h"
#include "Classes/DCCBasicClasses.h"
#include "Math/RandomStream.h"
#include "Session/DCCStarterKits.h"
#include "Arcade/DCCArcadeArena.h"
#include "Arcade/DCCArcadeGate.h"
#include "Classes/DCCClassComponent.h"
#include "Classes/DCCClassPerks.h"
#include "Arcade/DCCWalletComponent.h"
#include "Arcade/DCCClimbItems.h"
#include "Arcade/DCCRallyItems.h"
#include "Arcade/DCCArcadeGames.h"
#include "Arcade/DCCMountainBird.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameStateBase.h"
#include "UI/DCCLootScreenInput.h"
#include "Bench/DCCGearBenchWidget.h"
#include "UI/DCCShopWidget.h"
#include "Arcade/DCCArcadeArena.h"
#include "Arcade/DCCArcadeHaunt.h"
#include "GameFramework/PlayerState.h"
#include "Arcade/DCCArcade.h"
#include "EngineUtils.h"
#include "Session/DCCSession.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Session/DCCProfile.h"
#include "Characters/DCCAttackStyle.h"
#include "Misc/ConfigCacheIni.h"
#include "GameFramework/GameUserSettings.h"
#include "AudioDevice.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "TimerManager.h"
#include "HAL/IConsoleManager.h"
#include "Blueprint/UserWidget.h"
#include "Rooms/DCCClimbPoint.h"
#include "Vehicles/DCCRover.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Font.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "Arcade/DCCFireworks.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Arcade/DCCSpray.h"
#include "Characters/DCCReactions.h"
#include "UI/DCCControls.h"
#include "UI/DCCGameLogos.h"

namespace
{
	constexpr float LineHeight = 20.0f;
	constexpr float SectionGap = 14.0f;

	FLinearColor HeadingColour(1.0f, 0.82f, 0.35f);
	FLinearColor BodyColour(0.92f, 0.94f, 1.0f);
	FLinearColor DimColour(0.62f, 0.66f, 0.78f);
	const FLinearColor HeadingDefault(1.0f, 0.82f, 0.35f);
	const FLinearColor BodyDefault(0.92f, 0.94f, 1.0f);
	const FLinearColor DimDefault(0.62f, 0.66f, 0.78f);

	int32 UiStyle()
	{
		return DCCLook::Index(); // 0 SYSTEM GLASS, 1 NEON ARCADE, 2 BROADCAST, 3 STEEL (UI/DCCLook.h)
	}

	/** SETTINGS > MENU SIZE: 0 small, 1 normal, 2 large, 3 huge. */
	int32 MenuSizeIndex()
	{
		int32 Size = 1;
		if (GConfig)
		{
			GConfig->GetInt(TEXT("DCCUi"), TEXT("MenuSize"), Size, GGameUserSettingsIni);
		}
		return FMath::Clamp(Size, 0, 3);
	}

	float MenuSizeSetting()
	{
		static const float Sizes[] = { 0.85f, 1.0f, 1.2f, 1.45f };
		return Sizes[MenuSizeIndex()];
	}

	void SetMenuSize(int32 Size)
	{
		if (GConfig)
		{
			GConfig->SetInt(TEXT("DCCUi"), TEXT("MenuSize"), FMath::Clamp(Size, 0, 3), GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}

	/** SETTINGS > VOLUME: 0 off, 1 low, 2 medium, 3 high, 4 full. Saved on this PC. */
	int32 VolumeIndex()
	{
		int32 Volume = 4;
		if (GConfig)
		{
			GConfig->GetInt(TEXT("DCCUi"), TEXT("Volume"), Volume, GGameUserSettingsIni);
		}
		return FMath::Clamp(Volume, 0, 4);
	}

	float VolumeSetting()
	{
		static const float Levels[] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };
		return Levels[VolumeIndex()];
	}

	void ApplySavedVolume(UWorld* World)
	{
		static float Applied = -1.0f;
		static const UWorld* AppliedWorld = nullptr;
		const float Want = VolumeSetting();
		if (Want == Applied && World == AppliedWorld)
		{
			return;
		}
		if (FAudioDevice* Device = World ? World->GetAudioDeviceRaw() : nullptr)
		{
			Device->SetTransientPrimaryVolume(Want);
			Applied = Want;
			AppliedWorld = World;
		}
	}

	void SetVolume(int32 Volume, UWorld* World)
	{
		if (GConfig)
		{
			GConfig->SetInt(TEXT("DCCUi"), TEXT("Volume"), FMath::Clamp(Volume, 0, 4), GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
		ApplySavedVolume(World);
	}

	void SetUiStyle(int32 Style)
	{
		Style = FMath::Clamp(Style, 0, 3);
		DCCLook::Set(Style);
		const TCHAR* Id = Style == 1 ? TEXT("UiNeon") : Style == 2 ? TEXT("UiBroadcast") : Style == 3 ? TEXT("UiSteel") : TEXT("UiCrystal");
		UE_LOG(LogTemp, Log, TEXT("[DCC Ui] style %d cosmetic %s (not gated)"), Style, Id);
	}

	/**
	 * One line describing a rolled loot entry for the itemised submenu.
	 *
	 * FDCCRolledLoot itself carries no display name - just a class, a gold
	 * amount and an equipment id - so this resolves one: the equipment table's
	 * row name when it is gear, "N Gold" when it is a bank-on-pickup coin drop,
	 * and the pickup class's own DisplayName default as the fallback for
	 * anything else (a thrown-prop-flavoured drop, say).
	 */
	FString DescribeRolledLoot(const FDCCRolledLoot& Rolled, const ADCCCharacterBase* Crawler)
	{
		if (!Rolled.EquipmentItemId.IsNone())
		{
			if (const UDCCEquipmentComponent* Gear = Crawler ? Crawler->Equipment : nullptr)
			{
				FDCCEquipmentDef Def;
				if (Gear->FindItem(Rolled.EquipmentItemId, Def) && !Def.DisplayName.IsEmpty())
				{
					return Def.DisplayName.ToString();
				}
			}

			return Rolled.EquipmentItemId.ToString();
		}

		if (Rolled.Gold > 0)
		{
			return FString::Printf(TEXT("%d Gold"), Rolled.Gold);
		}

		if (Rolled.PickupClass)
		{
			const ADCCPickup* Default = GetDefault<ADCCPickup>(Rolled.PickupClass);
			if (Default && !Default->DisplayName.IsEmpty())
			{
				return Default->DisplayName.ToString();
			}

			return Rolled.PickupClass->GetName();
		}

		return TEXT("Something");
	}
}

ADCCCharacterBase* ADCCHUD::GetOwningCrawler() const
{
	return PlayerOwner ? Cast<ADCCCharacterBase>(PlayerOwner->GetPawn()) : nullptr;
}

ADCCRover* ADCCHUD::GetOwningRover() const
{
	return PlayerOwner ? Cast<ADCCRover>(PlayerOwner->GetPawn()) : nullptr;
}

bool ADCCHUD::DismissOverlay()
{
	if (IsPauseMenuOpen())
	{
		TogglePauseMenu();
		return true;
	}
	if (bLootScreenOpen)
	{
		ToggleLootBoxScreen();
		return true;
	}
	if (IsCosmeticShopOpen())
	{
		CloseCosmeticShop();
		return true;
	}
	if (IsShopOpen())
	{
		CloseShop();
		return true;
	}
	if (IsGearBenchOpen())
	{
		ToggleGearBench();
		return true;
	}
	if (IsSessionMenuOpen())
	{
		ToggleSessionMenu();
		return true;
	}
	if (bShowAdminPanel)
	{
		ToggleAdminPanel();
		return true;
	}
	if (SummonTube >= 0)
	{
		ToggleSummonPanel(SummonTube);
		return true;
	}
	return false;
}

void ADCCHUD::ToggleMenu()
{
	if (!bShowMenu && !IsHudFeatureUnlocked(EDCCHudFeature::MenuCharacter))
	{
		ShowNotice(NSLOCTEXT("DCC", "MenuNotIssued", "You have no interface. You are, as far as anyone can tell, just a person."));
		return;
	}

	bShowMenu = !bShowMenu;

	// Closing clears the expanded card. Reopening to whatever was last clicked
	// half an hour ago is worse than reopening clean.
	if (!bShowMenu)
	{
		SelectedAchievementId = NAME_None;
	}

	if (!PlayerOwner)
	{
		return;
	}

	// A Canvas HUD has no cursor and no click routing of its own - both have to
	// be switched on for AddHitBox regions to receive anything at all.
	// Shared with the DM panel and the party menu, so closing one never takes
	// the cursor away from another that is still open.
	ApplyCursorForOpenPanels();
}

void ADCCHUD::NotifyHitBoxClick(FName BoxName)
{
	Super::NotifyHitBoxClick(BoxName);

	const FString AsString = BoxName.ToString();

	if (HandlePlayerTradeClick(AsString) || HandleChallengeClick(AsString))
	{
		return;
	}

	if (AsString == TEXT("Bleed|Go"))
	{
		if (ADCCCharacterBase* Me = GetOwningCrawler())
		{
			Me->Server_BleedOut();
		}
		return;
	}

	if (AsString.StartsWith(TEXT("Perk|")))
	{
		TArray<FString> Parts;
		AsString.ParseIntoArray(Parts, TEXT("|"));
		ADCCCharacterBase* Me = GetOwningCrawler();
		UDCCClassComponent* ClassComp = Me ? Me->FindComponentByClass<UDCCClassComponent>() : nullptr;
		if (ClassComp && Parts.Num() == 3)
		{
			ClassComp->Server_PickPerk(FCString::Atoi(*Parts[1]), FCString::Atoi(*Parts[2]));
		}
		return;
	}

	if (AsString.StartsWith(TEXT("Stat|")))
	{
		const int32 Index = FCString::Atoi(*AsString.RightChop(5));
		ADCCCharacterBase* Me = GetOwningCrawler();
		if (Me && Me->Stats && Index >= 0 && Index < static_cast<int32>(EDCCAbility::MAX))
		{
			Me->Stats->Server_RaiseAbility(static_cast<EDCCAbility>(Index));
		}
		return;
	}

	if (AsString.StartsWith(TEXT("Class|")))
	{
		const int32 Index = FCString::Atoi(*AsString.RightChop(6));
		if (ADCCCharacterBase* Me = GetOwningCrawler())
		{
			if (Me->Wallet)
			{
				Me->Wallet->Server_ChooseStarterKit(Index);
			}
		}
		return;
	}

	if (AsString.StartsWith(TEXT("Set|")))
	{
		HandleSettingsClick(AsString.RightChop(4));
		return;
	}

	if (AsString.StartsWith(TEXT("Belt|")))
	{
		// The skills page's BELT: pick it, then its number puts it there (2026-12-07, Zoe). It used to go on the end.
		const int32 Index = FCString::Atoi(*AsString.RightChop(5));
		if (ADCCCharacterBase* Me = GetOwningCrawler(); Me && Me->Skills && Me->Skills->KnownSkills.IsValidIndex(Index))
		{
			const FName Id = Me->Skills->KnownSkills[Index].SkillId;
			FDCCSkillDef Def;
			Me->PickForBelt(Id.ToString(), Me->Skills->FindSkill(Id, Def) && !Def.DisplayName.IsEmpty() ? Def.DisplayName.ToString() : Id.ToString());
		}
		return;
	}

	if (AsString.StartsWith(TEXT("Hot|")))
	{
		// A press on the belt at the bottom; DrawHotbar finishes it when the button comes up.
		HotDragFrom = FCString::Atoi(*AsString.RightChop(4));
		float MX = 0.0f, MY = 0.0f;
		if (PlayerOwner && PlayerOwner->GetMousePosition(MX, MY))
		{
			HotDragStart = FVector2D(MX, MY);
		}
		bHotDragMoved = false;
		return;
	}

	if (AsString.StartsWith(TEXT("Craft|")))
	{
		if (ADCCCharacterBase* Me = GetOwningCrawler())
		{
			if (Me->Wallet)
			{
				const FString Which = AsString.RightChop(6);
				if (Which == TEXT("Close")) { Me->Wallet->OpenBench = -1; }
				else { Me->Wallet->Server_Craft(FName(*Which)); }
			}
		}
		return;
	}

	if (AsString.StartsWith(TEXT("FF|")))
	{
		if (ADCCCharacterBase* Me = GetOwningCrawler())
		{
			const FString Which = AsString.RightChop(3);
			if (Which == TEXT("Mute")) { Me->ToggleFriendlyFireMute(); }
			else { Me->AnswerFriendlyFire(Which == TEXT("Yes")); }
		}
		return;
	}

	if (AsString.StartsWith(TEXT("FVote|")))
	{
		const FString Which = AsString.RightChop(6);
		if (Which == TEXT("Close"))
		{
			bFeatureVoteOpen = false;
		}
		else if (ADCCCharacterBase* Me = GetOwningCrawler())
		{
			if (Me->Wallet && Me->Wallet->FeatureVote == 0)
			{
				Me->Wallet->Server_FeatureVote(uint8(FCString::Atoi(*Which)));
			}
		}
		return;
	}

	if (AsString.StartsWith(TEXT("Quest|")))
	{
		HandleQuestsClick(AsString.RightChop(6));
		return;
	}
	if (AsString.StartsWith(TEXT("Skin|")))
	{
		HandleSkinsClick(AsString.RightChop(5));
		return;
	}
	if (AsString.StartsWith(TEXT("Crawl|")))
	{
		HandleCrawlersClick(AsString.RightChop(6));
		return;
	}

	// Pocket|<item> tries one thing in an NPC's pockets ("Gold" is the purse); Pocket|Close shuts the panel.
	if (AsString.StartsWith(TEXT("Pocket|")))
	{
		const FString Which = AsString.RightChop(7);
		ADCCCharacterBase* Me = GetOwningCrawler();
		if (Which == TEXT("Close") || !Me || !PocketsNpc.IsValid())
		{
			PocketsNpc.Reset();
		}
		else
		{
			Me->Server_PickPocket(PocketsNpc.Get(), FName(*Which));
		}
		return;
	}

	// Trade|B|<item> buys what the person you are trading with carries, Trade|S|<item> sells them one of yours.
	if (AsString.StartsWith(TEXT("Trade|")))
	{
		if (ADCCCharacterBase* Me = GetOwningCrawler())
		{
			if (ADCCCharacterBase* With = Me->GetInspectedCharacter())
			{
				const FName Item(*AsString.RightChop(8));
				if (AsString.Mid(6, 1) == TEXT("T")) { Me->RequestSteal(With, Item); }
				else if (AsString.Mid(6, 1) == TEXT("G")) { Me->RequestGift(With, Item); }
				else { Me->RequestTrade(With, Item, AsString.Mid(6, 1) == TEXT("B")); }
			}
		}
		return;
	}

	if (AsString.StartsWith(TEXT("Soc|")))
	{
		const FString Rest = AsString.RightChop(4);
		if (Rest == TEXT("Party")) { SocialView = 1; }
		else if (Rest == TEXT("Allies")) { SocialView = 2; }
		else if (Rest == TEXT("Back"))
		{
			// A friend's post goes back to their list. Everything else goes home.
			if (SocialView == 6) { SocialView = 5; }
			else { SocialView = 0; }
			SocialPost = -1;
		}
		else if (Rest == TEXT("Chatter"))
		{
			bSocialChatterOpen = !bSocialChatterOpen;
		}
		else if (Rest == TEXT("Whisper"))
		{
			if (!SocialFriend.IsEmpty()) { OpenSocialFriend(SocialFriend); }
		}
		else if (Rest.StartsWith(TEXT("Up|")))
		{
			SocialPost = FCString::Atoi(*Rest.RightChop(3));
			SocialView = 4;
		}
		else if (Rest.StartsWith(TEXT("Fu|")))
		{
			SocialPost = FCString::Atoi(*Rest.RightChop(3));
			SocialView = 6;
		}
		else if (Rest.StartsWith(TEXT("Fr|")))
		{
			SocialFriend = Rest.RightChop(3);
			SocialPost = -1;
			SocialView = 5;
		}
		return;
	}

	// The scratchcard (2026-11-21).
	if (AsString == TEXT("Card|All"))
	{
		for (uint16& Mask : ScratchMask)
		{
			Mask = 0xFFFF;
		}
		return;
	}
	if (AsString == TEXT("Card|Close"))
	{
		ClaimScratchCard();
		SetScratchOpen(false);
		return;
	}

	// The summon panel (2026-11-17).
	if (AsString == TEXT("Summon|Go") && SummonTube >= 0)
	{
		ADCCCharacterBase* Me = GetOwningCrawler();
		if (Me && Me->Wallet)
		{
			Me->Wallet->Server_Summon(uint8(SummonTube));
		}
		ToggleSummonPanel(SummonTube); // close it: the tube is the show now
		return;
	}
	if (AsString == TEXT("Summon|Ten") && SummonTube >= 0)
	{
		ADCCCharacterBase* Me = GetOwningCrawler();
		if (Me && Me->Wallet)
		{
			Me->Wallet->Server_SummonTen(uint8(SummonTube));
		}
		ToggleSummonPanel(SummonTube); // the pick screen opens when the ten arrive
		return;
	}
	if (AsString.StartsWith(TEXT("Ten|")))
	{
		const FString What = AsString.RightChop(4);
		if (What == TEXT("Keep"))
		{
			TArray<uint8> Keep;
			for (int32 i = 0; i < TenKeep.Num(); ++i)
			{
				if (TenKeep[i]) { Keep.Add(uint8(i)); }
			}
			if (ADCCCharacterBase* Me = GetOwningCrawler())
			{
				if (Me->Wallet) { Me->Wallet->Server_KeepSummons(Keep); }
			}
			bTenOpen = false;
			ApplyCursorForOpenPanels();
			return;
		}
		const int32 Index = FCString::Atoi(*What);
		if (TenKeep.IsValidIndex(Index))
		{
			int32 Chosen = 0;
			for (const bool b : TenKeep) { Chosen += b ? 1 : 0; }
			if (TenKeep[Index]) { TenKeep[Index] = false; }
			else if (Chosen < TenSlots) { TenKeep[Index] = true; }
			else if (TenSlots == 1)
			{
				// One slot: picking another swaps it.
				for (bool& b : TenKeep) { b = false; }
				TenKeep[Index] = true;
			}
		}
		return;
	}
	if (AsString == TEXT("Summon|Close"))
	{
		if (SummonTube >= 0) { ToggleSummonPanel(SummonTube); }
		return;
	}
	if (AsString == TEXT("Summon|Dismiss"))
	{
		if (ADCCCharacterBase* Me = GetOwningCrawler())
		{
			if (Me->Wallet)
			{
				Me->Wallet->Server_DismissSummons();
			}
		}
		return;
	}

	// The Tab menu's buttons for what used to have keys (2026-11-16).
	// PRIMETIME's couch: Charm, Banter, Defy.
	if (AsString.StartsWith(TEXT("PetCarrier|")))
	{
		if (ADCCCharacterBase* Me = GetOwningCrawler(); Me && Me->Wallet)
		{
			Me->Wallet->Server_SetPetCarried(AsString.EndsWith(TEXT("1")));
		}
		return;
	}
	if (AsString.StartsWith(TEXT("Rift|")))
	{
		if (ADCCCharacterBase* Me = GetOwningCrawler(); Me && Me->Wallet)
		{
			Me->Wallet->Server_RiftBuy(uint8(FMath::Clamp(FCString::Atoi(*AsString.RightChop(5)), 0, 255)));
		}
		return;
	}
	if (AsString.StartsWith(TEXT("Mine|")))
	{
		if (ADCCCharacterBase* Me = GetOwningCrawler())
		{
			const int32 Choice = FCString::Atoi(*AsString.RightChop(5));
			if (Me->Wallet)
			{
				if (Choice <= 2)
				{
					Me->Wallet->Server_MineTalk(uint8(Choice));
				}
				else
				{
					Me->Wallet->MineTalkGate = -1; // walk away
				}
			}
		}
		return;
	}
	if (AsString.StartsWith(TEXT("Prime|")))
	{
		if (ADCCCharacterBase* Me = GetOwningCrawler())
		{
			if (Me->Wallet) { Me->Wallet->Server_PrimetimeAnswer(uint8(FCString::Atoi(*AsString.RightChop(6)))); }
		}
		return;
	}

	if (AsString.StartsWith(TEXT("Quick|")))
	{
		const FString What = AsString.RightChop(6);
		if (What == TEXT("Credits"))
		{
			bShowCredits = !bShowCredits;
			return;
		}
		if (ADCCCharacterBase* Me = GetOwningCrawler())
		{
			if (What == TEXT("Loot") || What == TEXT("Party") || What == TEXT("Bench") || What == TEXT("Event") || What == TEXT("Chat"))
			{
				Me->ToggleCharacterMenu(); // close the menu first: each of these opens its own screen
			}
			if (What == TEXT("Loot")) { Me->ToggleLootBoxScreen(); }
			else if (What == TEXT("Party")) { Me->ToggleSessionMenu(); }
			else if (What == TEXT("Event")) { ToggleEventPanel(); }
			else if (What == TEXT("Bench")) { Me->ToggleGearBench(); }
			else if (What == TEXT("Chat"))
			{
				OpenChatInputForChannel(EDCCChatChannel::Party, EDCCChatInputMode::Message, 32.0f, CachedViewportHeight - 90.0f);
			}
			else if (What == TEXT("AlliesHome"))
			{
				if (Me->Wallet)
				{
					Me->Wallet->Server_DismissSummons();
				}
			}
			else if (What == TEXT("Feed")) { Me->CycleFeedVisibility(); }
			else if (What == TEXT("Log")) { Me->CycleLogFilter(); }
			else if (What == TEXT("OldLobby"))
			{
				UWorld* World = GetWorld();
				if (!World)
				{
					return;
				}
				const double Now = World->GetRealTimeSeconds();
				if (Now > BailArmedUntil)
				{
					BailArmedUntil = Now + 6.0;
					return;
				}
				BailArmedUntil = 0.0;
				Me->Server_GoToOldLobby();
			}
			else if (What == TEXT("QuitGame") || What == TEXT("MainMenu"))
			{
				UWorld* World = GetWorld();
				const double Now = World ? World->GetRealTimeSeconds() : 0.0;
				double& Armed = What == TEXT("QuitGame") ? QuitArmedUntil : MainMenuArmedUntil;
				if (Now > Armed)
				{
					QuitArmedUntil = 0.0;
					MainMenuArmedUntil = 0.0;
					Armed = Now + 6.0;
					return;
				}
				Armed = 0.0;
				if (What == TEXT("QuitGame"))
				{
					UKismetSystemLibrary::QuitGame(World, PlayerOwner, EQuitPreference::Quit, false);
				}
				else
				{
					DCCSession::Leave(PlayerOwner);
				}
			}
			else if (What == TEXT("Bail"))
			{
				UWorld* World = GetWorld();
				if (!World || !DCCArcade::CanLeaveForLobby(World))
				{
					return;
				}
				const double Now = World->GetRealTimeSeconds();
				if (Now > BailArmedUntil)
				{
					BailArmedUntil = Now + 6.0;
					UE_LOG(LogTemp, Log, TEXT("[DCC Arcade] bail armed. click again to leave"));
					return;
				}
				BailArmedUntil = 0.0;
				Me->Server_BailToLobby();
			}
		}
		return;
	}

	// DM panel buttons are prefixed so they can never collide with achievement
	// ids, which are raw row names.
	if (AsString.StartsWith(TEXT("Adm|")))
	{
		HandleAdminAction(AsString.RightChop(4), GetOwningCrawler());
		return;
	}

	// Tabs are named Tab_<index> so they can be told apart from achievement rows,
	// which use the achievement id directly.
	if (AsString.StartsWith(TEXT("Tab_")))
	{
		const int32 Index = FCString::Atoi(*AsString.RightChop(4));
		if (Index >= 0 && Index < static_cast<int32>(EDCCMenuTab::MAX))
		{
			MenuTab = static_cast<EDCCMenuTab>(Index);
			SelectedAchievementId = NAME_None;
		}
		return;
	}

	// Talk rows are named Talk_<index> into ChatCandidates, the same shape as
	// tabs - an actor pointer cannot be embedded in a hit box name, but an
	// index into the list DrawTalk just built can.
	if (AsString.StartsWith(TEXT("Talk_")))
	{
		const int32 Index = FCString::Atoi(*AsString.RightChop(5));
		if (ChatCandidates.IsValidIndex(Index) && ChatCandidates[Index].IsValid())
		{
			if (ADCCCharacterBase* Crawler = GetOwningCrawler())
			{
				Crawler->OpenChat(ChatCandidates[Index].Get());
			}
		}
		return;
	}

	// "ChatOpen|<channel>" opens the Slate input box for Party/Allies, or the
	// Whispers target field. "ChatOpen|WhisperMsg" opens it for the message
	// itself once a target is already set.
	if (AsString.StartsWith(TEXT("ChatOpen|")))
	{
		const FString Sub = AsString.RightChop(9);
		const float InputX = 32.0f;
		const float InputY = CachedViewportHeight - 90.0f;

		if (Sub == TEXT("Party"))
		{
			OpenChatInputForChannel(EDCCChatChannel::Party, EDCCChatInputMode::Message, InputX, InputY);
		}
		else if (Sub == TEXT("Allies"))
		{
			OpenChatInputForChannel(EDCCChatChannel::Allies, EDCCChatInputMode::Message, InputX, InputY);
		}
		else if (Sub == TEXT("WhisperTarget"))
		{
			OpenChatInputForChannel(EDCCChatChannel::Whispers, EDCCChatInputMode::WhisperTarget, InputX, InputY);
		}
		else if (Sub == TEXT("WhisperMsg") && !WhisperTargetName.IsEmpty())
		{
			OpenChatInputForChannel(EDCCChatChannel::Whispers, EDCCChatInputMode::Message, InputX, InputY);
		}
		return;
	}

	// The Feed tab's "Re-pin" row - jumps straight to Pinned rather than
	// cycling, since the player clicked it specifically to get the box back.
	if (AsString == TEXT("FeedRePin"))
	{
		FeedVisibility = EDCCFeedVisibility::Pinned;
		return;
	}

	// "RollBreak|<uniqueIndex>|<abilityIndex>|<skillId>" - clicking the same
	// roll again closes the panel, same toggle pattern as achievement rows.
	if (AsString.StartsWith(TEXT("RollBreak|")))
	{
		TArray<FString> Parts;
		AsString.ParseIntoArray(Parts, TEXT("|"));
		if (Parts.Num() >= 4)
		{
			const EDCCAbility ClickedAbility = static_cast<EDCCAbility>(FCString::Atoi(*Parts[2]));
			const FName ClickedSkillId = Parts[3] == TEXT("None") ? NAME_None : FName(*Parts[3]);

			if (BreakdownAbility == ClickedAbility && BreakdownSkillId == ClickedSkillId)
			{
				BreakdownAbility = EDCCAbility::MAX;
				BreakdownSkillId = NAME_None;
			}
			else
			{
				BreakdownAbility = ClickedAbility;
				BreakdownSkillId = ClickedSkillId;
			}
		}
		return;
	}

	// Stowed-remains rows: emptying one at the player's feet. Server-authoritative
	// like everything else that spawns loot - this call just asks.
	if (AsString.StartsWith(TEXT("Stow|")))
	{
		const int32 Index = FCString::Atoi(*AsString.RightChop(5));
		if (ADCCCharacterBase* Crawler = GetOwningCrawler())
		{
			Crawler->DCCEmptyStowedRemains(Index);
		}
		return;
	}

	// Gear rows in the plain Items list: equipping one from the pack. Same
	// server-authoritative "this call just asks" shape as Stow| above - gear
	// no longer equips itself on pickup (see ADCCPickup::OnPickedUp), this is
	// the one place it actually happens now.
	if (AsString.StartsWith(TEXT("Drop|")))
	{
		TArray<FString> Parts;
		AsString.ParseIntoArray(Parts, TEXT("|"), false);
		if (ADCCCharacterBase* Crawler = GetOwningCrawler(); Crawler && Parts.Num() >= 3)
		{
			Crawler->DCCDropItem(FCString::Atoi(*Parts[1]), FName(*Parts[2]));
		}
		return;
	}

	if (AsString.StartsWith(TEXT("Equip|")))
	{
		const int32 Index = FCString::Atoi(*AsString.RightChop(6));
		if (ADCCCharacterBase* Crawler = GetOwningCrawler())
		{
			Crawler->DCCEquipItem(Index);
		}
		return;
	}

	// Character tab UNEQUIP. The inventory list only ever equips, which is why a
	// worn flare gun stayed on: nothing in the menu called Unequip.
	if (AsString.StartsWith(TEXT("Off|")))
	{
		const int32 Slot = FCString::Atoi(*AsString.RightChop(4));
		if (ADCCCharacterBase* Crawler = GetOwningCrawler())
		{
			Crawler->DCCUnequipSlot(static_cast<uint8>(Slot));
		}
		return;
	}

	// Stowed-drink rows: drinking one from the pack. Same server-authoritative
	// "this call just asks" shape as Stow| above.
	if (AsString.StartsWith(TEXT("Drink|")))
	{
		const int32 Index = FCString::Atoi(*AsString.RightChop(6));
		if (ADCCCharacterBase* Crawler = GetOwningCrawler())
		{
			Crawler->DCCConsumeStowedDrink(Index);
		}
		return;
	}

	// The bulk-claim row - see DrawAchievements for what it does and why it
	// is safe to call unconditionally from here.
	if (AsString == TEXT("ClaimAllLootBoxes"))
	{
		// The loot box screen is the one way to open boxes (2026-12-05). This row ran the old in-world reveal, which lined
		// boxes up on the floor behind the menu.
		if (ADCCCharacterBase* Crawler = GetOwningCrawler())
		{
			if (Crawler->Achievements)
			{
				TArray<FName> Waiting;
				Crawler->Achievements->GetPendingRewardIds(Waiting);
				for (const FName& Id : Waiting)
				{
					Crawler->Achievements->RequestClaimReward(Id);
				}
			}
			if (IsMenuVisible())
			{
				ToggleMenu();
			}
			if (!IsLootBoxScreenOpen())
			{
				ToggleLootBoxScreen();
			}
		}
		return;
	}

	// Reward rows are prefixed for the same reason DM panel buttons are: an
	// achievement id must never be mistaken for a request to open its reward.
	if (AsString.StartsWith(TEXT("Claim|")))
	{
		if (ADCCCharacterBase* Crawler = GetOwningCrawler())
		{
			if (UDCCAchievementComponent* Achievements = Crawler->Achievements)
			{
				Achievements->RequestClaimReward(FName(*AsString.RightChop(6)));
			}
		}
		return;
	}

	// Clicking the open row closes it, so the same click both opens and dismisses.
	SelectedAchievementId = (SelectedAchievementId == BoxName) ? NAME_None : BoxName;
}

namespace
{
	/** DT_DCCSystemWindows row explaining a menu page on its first visit. */
	FName TutorialRowForTab(EDCCMenuTab Tab)
	{
		switch (Tab)
		{
		case EDCCMenuTab::Character:    return TEXT("Tab_Character");
		case EDCCMenuTab::Skills:       return TEXT("Tab_Skills");
		case EDCCMenuTab::Inventory:    return TEXT("Tab_Inventory");
		case EDCCMenuTab::Party:        return TEXT("Tab_Party");
		case EDCCMenuTab::Achievements: return TEXT("Tab_Achievements");
		case EDCCMenuTab::Chatter:      return TEXT("Tab_Chatter");
		case EDCCMenuTab::Social:       return NAME_None;
		default:                        return NAME_None;
		}
	}
}

FDCCUiScaleScope::FDCCUiScaleScope(ADCCHUD* InHud) : Hud(InHud)
{
	C = Hud ? Hud->GetUiCanvas() : nullptr;
	if (!C || !C->Canvas || Hud->UiScale != 1.0f)
	{
		C = nullptr;
		return;
	}
	S = Hud->MenuUiScale();
	if (FMath::IsNearlyEqual(S, 1.0f, 0.01f))
	{
		C = nullptr;
		return;
	}
	C->Canvas->PushRelativeTransform(FScaleMatrix(FVector(S, S, 1.0f)));
	OldX = C->SizeX; OldY = C->SizeY; OldClipX = C->ClipX; OldClipY = C->ClipY;
	C->SizeX = FMath::RoundToInt(OldX / S);
	C->SizeY = FMath::RoundToInt(OldY / S);
	C->ClipX = OldClipX / S;
	C->ClipY = OldClipY / S;
	Hud->UiScale = S;
}

FDCCUiScaleScope::~FDCCUiScaleScope()
{
	if (!C)
	{
		return;
	}
	C->Canvas->PopTransform();
	C->SizeX = OldX; C->SizeY = OldY; C->ClipX = OldClipX; C->ClipY = OldClipY;
	Hud->UiScale = 1.0f;
}

namespace
{
	using FUiScaleScope = FDCCUiScaleScope;
}
static void DrawRangeRing(ADCCHUD* Hud, UCanvas* Canvas, ADCCCharacterBase* Crawler);

float ADCCHUD::MenuUiScale() const
{
	const float Height = Canvas ? float(Canvas->SizeY) : 720.0f;
	return FMath::Clamp(Height / 700.0f * MenuSizeSetting(), 0.8f, 3.0f);
}

void ADCCHUD::DrawHUD()
{
	ApplySavedVolume(GetWorld());
	// A full-screen video (the Supercan's win, 2026-12-07) covers everything until it ends or is skipped.
	if (ADCCMoviePlayer::DrawIfPlaying(this, Canvas))
	{
		return;
	}
	if (IsGearBenchOpen() && GetWorld())
	{
		GearBench->TickBench(GetWorld()->DeltaRealTimeSeconds);
	}
	UpdateRoundOver();
	// The remappable keys (spray, grapple, reactions), read here because the HUD is there whatever you are driving or
	// standing in.
	if (!CharacterSelect && !bBenchTool)
	{
		PollRemappableKeys();
	}

	// The front door is a menu over a stage, and the bench tool is only the
	// bench: no vitals, feed, prompts, or the mission card.
	if (CharacterSelect || bBenchTool)
	{
		Super::DrawHUD();
		return;
	}
	if (bTrailerMinimal)
	{
		// A trailer is rolling: only the feed and the extraction, nothing of the hidden player's own HUD.
		Super::DrawHUD();
		if (Canvas)
		{
			ADCCFloatingText::DrawSprites(Canvas, PlayerOwner); // picture-skin damage numbers are part of the shot
		}
		DrawMineReel();
		DrawSummonBanner();
		return;
	}
	SyncShop(GetOwningCrawler());

	DrawHUDContents();

	// HOLD FOR REJOIN (Session/DCCHold, 2026-12-06): everyone sees why the game froze; the host sees who it waits on.
	if (Canvas && DCCHold::IsHeld(GetWorld()))
	{
		const float US = FMath::Clamp(Canvas->SizeY / 1080.0f, 0.6f, 2.0f);
		const bool bHost = GetNetMode() == NM_ListenServer;
		const TArray<FString> Missing = bHost ? DCCHold::StillMissing(GetWorld()) : TArray<FString>();
		const FString Top = TEXT("GAME HELD");
		const FString Sub = !bHost ? TEXT("The host is waiting for everyone to be back.")
			: Missing.IsEmpty() ? TEXT("Everyone is back.  F2  >  Resume the game")
			: FString::Printf(TEXT("Waiting for %s.  F2  >  Resume the game"), *FString::Join(Missing, TEXT(", ")));
		UFont* Big = GEngine->GetLargeFont();
		UFont* Small = GEngine->GetSmallFont();
		float TW = 0, TH = 0, SW = 0, SH = 0;
		GetTextSize(Top, TW, TH, Big, 1.2f * US);
		GetTextSize(Sub, SW, SH, Small, 1.4f * US);
		const float W = FMath::Max(TW, SW) + 60.0f * US;
		const float H = TH + SH + 34.0f * US;
		const float X = (Canvas->SizeX - W) * 0.5f;
		const float Y = Canvas->SizeY * 0.12f;
		DrawRect(FLinearColor(0.02f, 0.03f, 0.06f, 0.85f), X, Y, W, H);
		DrawRect(FLinearColor(1.0f, 0.83f, 0.42f, 0.9f), X, Y, W, 3.0f * US);
		DrawText(Top, FLinearColor(1.0f, 0.83f, 0.42f), (Canvas->SizeX - TW) * 0.5f, Y + 12.0f * US, Big, 1.2f * US);
		DrawText(Sub, FLinearColor(0.94f, 0.91f, 0.86f), (Canvas->SizeX - SW) * 0.5f, Y + 18.0f * US + TH, Small, 1.4f * US);
	}

	if (Canvas)
	{
		{
			FUiScaleScope Scale(this);
			DrawSystemWindow(GetOwningCrawler());
		}
		// Last, so no panel covers a bubble (your own head sits right under the status panel).
		DrawReactions();
		DrawAchievementPopups();
	}
}

void ADCCHUD::DrawHUDContents()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	CachedViewportHeight = Canvas->SizeY;

	// Picture-skin damage numbers first, so every panel sits over them.
	ADCCFloatingText::DrawSprites(Canvas, PlayerOwner);

	ADCCCharacterBase* Crawler = GetOwningCrawler();
	WatchForNewItems(Crawler);

	// The mouse follows the panels: on when one that needs clicks opens, off when the last one closes.
	if (WantsCursorNow() != bCursorWanted)
	{
		ApplyCursorForOpenPanels();
	}

	if (DrawMountainIntro())
	{
		return; // Hiss has the screen
	}

	// Getting ready (2026-12-08, Zoe: "just a small line in one of the free corners that shows it's still loading"): what
	// this machine is still preparing after arriving somewhere. Session/DCCKeepLoaded hides it once caught up.
	if (const FString Ready = DCCKeepLoaded::ReadyLine(GetWorld()); !Ready.IsEmpty() && GEngine)
	{
		FUiScaleScope Scale(this);
		UFont* Small = GEngine->GetSmallFont();
		float TW = 0.0f, TH = 0.0f;
		GetTextSize(Ready + TEXT("..."), TW, TH, Small, 1.0f);
		const FString Dots = FString::ChrN(1 + int32(GetWorld()->GetRealTimeSeconds() * 2.0) % 3, TEXT('.'));
		DrawText(Ready + Dots, FLinearColor(0.72f, 0.7f, 0.66f, 0.8f), Canvas->SizeX - TW - 24.0f, Canvas->SizeY - TH - 12.0f, Small, 1.0f);
	}

	// A true takeover, unlike the death screen - nothing plays on underneath
	// it, because there is nowhere further for this crawler to go right now.
	// See ADCCCharacterBase's own comment on why this is a terminal state
	// rather than a banner.
	if (Crawler && Crawler->IsAwaitingOtherCrawlers())
	{
		DrawAwaitingOtherCrawlersScreen();
		return;
	}

	// On by default: it is the only way to see what the dice did, and hiding it
	// behind a menu would defeat the point. Minimized/Hidden (2026-08-23, [K]
	// to cycle) are an explicit opt-out for exactly that reason - Pinned stays
	// the default and DrawFeed itself is unchanged.
	// The minigames show only what players need (2026-11-13): no log, no mana or
	// level, no character-menu hint; the hotbar and stamina only where there is
	// climbing. The OBJECTIVES card is the exception (2026-11-21): DrawArcadeStatus
	// draws it in every game, including the Den.
	const ADCCArcadeArena* Arena = GetArcadeArena();

	if (!IsHudFeatureUnlocked(EDCCHudFeature::EventFeed) || Arena)
	{
		// Not issued yet - nothing at all, not even the minimized stub.
	}
	else if (FeedVisibility == EDCCFeedVisibility::Pinned)
	{
		DrawFeed(24.0f, Canvas->SizeY - (FeedLineCount + 1) * LineHeight - 24.0f);
	}
	else if (FeedVisibility == EDCCFeedVisibility::Minimized)
	{
		DrawText(FString::Printf(TEXT("Log: %s (minimized)  [K] restore"), *GetFeedFilterLabel()),
			DimColour, 24.0f, Canvas->SizeY - LineHeight - 24.0f);
	}

	// Drawn before the death check, so the bars are still on screen underneath the
	// GAME OVER overlay showing exactly zero. Watching it sit empty is the point -
	// a bar that vanishes at the moment it matters teaches the player nothing.
	if (IsHudFeatureUnlocked(EDCCHudFeature::Vitals) && (!Arena || Arena->ShowsHealth()))
	{
		DrawVitals(Crawler);
		DrawNearbyHealthBars(Crawler);
	}
	DrawKnockedTeammates(Crawler);   // outside the vitals gate: finding a friend on the floor matters in every game
	DrawTwinkles(Crawler);            // a glint on things worth walking over to (UI/DCCHUD_Twinkles.inl)
	DrawSkillTargetingOverlay(Crawler);
	DrawRoomTag(Crawler);
	DrawWaitingForPartyBanner(Crawler);
	DrawSelfieViewfinder(Crawler);
	DrawBossBanner();
	DrawQuestCompleteBanner();
	DrawItemToasts();
	DrawPrimetime();
	DrawCenterFx();
	DrawBossBattle();
	DrawMineTalk();
	DrawRiftKiosk();
	DrawNPCSubtitle();
	DrawArcadeStatus();
	DrawXpStrip(Crawler);
	if (!Arena && GetWorld() && !DCCArcade::IsFrontDoor(GetWorld()) && !DCCArcade::IsBenchTool(GetWorld()))
	{
		DrawSeriesQuestBanner(TEXT("Crawler"));
	}
	ADCCFireworks::DrawBanners(GetWorld(), Canvas);
	DrawBodyCam();
	DrawMineNote();
	DrawMineReel();
	DrawLootBoxScreen();
	DrawGauntletProgress();
	DrawRoverControlsOverlay();
	DrawSpeedGauge();
	DrawSkillProgress();
	DrawCastingIndicator(Crawler);
	DrawRangeRing(this, Canvas, Crawler);
	DrawRangedCrosshair(Crawler);

	// Being down is not being dead, and the overlay must not say otherwise - a
	// crawler on the floor with forty seconds left is still in the game, and
	// telling them GAME OVER would have them put the controller down.
	const bool bNowDown = Crawler && Crawler->IsDowned();
	if (bNowDown != bCursorForDowned)
	{
		bCursorForDowned = bNowDown;
		ApplyCursorForOpenPanels();
	}
	if (bNowDown)
	{
		DrawDownedScreen(Crawler);
		return;
	}

	// Death takes over the screen. Checked on the stats rather than on a null
	// pawn, because the corpse is still possessed for a moment after dying.
	if (Crawler && Crawler->Stats && !Crawler->Stats->IsAlive())
	{
		DrawDeathScreen();

		// A dead crawler still gets exactly one final chat send and can still
		// read every channel (see ADCCCharacterBase::Server_SendChatMessage) -
		// so if the Tab menu was already open, it stays reachable instead of
		// being cut off the instant death lands. Every actual gameplay action
		// below this point is separately guarded on IsDead() in
		// DCCCharacterBase, so nothing here needs to re-check that.
		if (!bShowMenu)
		{
			return;
		}
	}

	if (IsHudFeatureUnlocked(EDCCHudFeature::QuestTracker) && !Arena)
	{
		DrawQuestTracker();
	}
	DrawInteractionPrompt(Crawler);
	DrawNewPlayerGuide(Crawler);
	if (IsHudFeatureUnlocked(EDCCHudFeature::Vitals) && (!Arena || Arena->ShowsClimbHud()))
	{
		DrawStaminaBar(Crawler);
	}
	if (Arena && Arena->ShowsClimbHud())
	{
		DrawClimbKit(Crawler);
	}
	if (Arena && Arena->GetGameId() == TEXT("Kart"))
	{
		DrawRallyKit(GetOwningRover());
		if (!Arena->bRoundOver) { DrawRepoMinimap(GetOwningRover()); } // the shift report has the screen
		DrawHookReticle(GetOwningRover());
	}

	// Always on, both of them: the hotbar is useless if it only appears in a menu,
	// and a conversation has to be readable while the world is still visible.
	// The belt is drawn wherever it has something on it (2026-11-16): GetBelt leaves skills off in the arcade games
	// that do not use them, so an empty belt draws nothing.
	if (IsHudFeatureUnlocked(EDCCHudFeature::Hotbar))
	{
		DrawHotbar(Crawler);
	}
	DrawInteractionMenu(Crawler);
	DrawNPCInteractionMenu(Crawler);
	DrawCasino(Crawler);
	DrawLootMenu(Crawler);
	DrawVendorMenu(Crawler);
	DrawOathgateMenu(Crawler);
	DrawEmoteMenu(Crawler);
	DrawInspectedGear(Crawler);
	DrawPocketsPanel(Crawler);
	{
		FUiScaleScope Scale(this); // grows with the screen like every other panel (it was fixed-size and small)
		DrawFriendlyFirePrompt(Crawler);
	}
	// The power attack winding up (2026-12-06): a short bar under the crosshair while the attack button is held.
	if (const float Charge = Crawler ? Crawler->GetPowerCharge01() : 0.0f; Charge > 0.0f && Canvas) // no crawler while travelling (crashed on the portal, 2026-12-07)
	{
		const float BW = 120.0f, BH = 6.0f;
		const float BX = Canvas->SizeX * 0.5f - BW * 0.5f, BY = Canvas->SizeY * 0.5f + 46.0f;
		const FLinearColor Hot = FMath::Lerp(FLinearColor(1.0f, 0.75f, 0.3f), FLinearColor(1.0f, 0.3f, 0.15f), Charge);
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), BX - 2.0f, BY - 2.0f, BW + 4.0f, BH + 4.0f);
		DrawRect(Hot, BX, BY, BW * Charge, BH);
		DrawText(Charge >= 1.0f ? TEXT("POWER ATTACK - LET GO") : TEXT("POWER ATTACK"), Hot, BX, BY + 10.0f, GEngine->GetSmallFont(), 1.0f);
	}
	if (Crawler && Crawler->IsBlocking())
	{
		DrawText(TEXT("GUARD UP"), FLinearColor(0.55f, 0.85f, 1.0f), Canvas->SizeX * 0.5f - 30.0f, Canvas->SizeY * 0.5f + 46.0f, GEngine->GetSmallFont(), 1.0f);
	}
	DrawPlayerTrade(Crawler);
	DrawChallenge(Crawler);
	DrawBenchPanel(Crawler);
	{
		FUiScaleScope Scale(this);
		DrawPartyFrame(Crawler);
		DrawFeatureVote(Crawler);
		DrawAdminPanel(Crawler);
		DrawLiveAudience();
	}
	DrawNotice();
	DrawRollBreakdown(Crawler);

	if (!bShowMenu || !Crawler)
	{
		ShowCharacterSheet(false);
		if (!bShowMenu && IsHudFeatureUnlocked(EDCCHudFeature::MenuCharacter) && !Arena)
		{
			DrawText(TEXT("[Tab] Character"), DimColour, 24.0f, 24.0f);
		}
		LastTutorialTab = 0xFF;
		return;
	}

	// A tab that has not been issued yet is skipped over rather than shown
	// empty. Falls back to the first unlocked page; if there is none the menu
	// should not be open at all (ToggleMenu refuses), so just close it.
	if (!IsMenuTabUnlocked(MenuTab))
	{
		CycleMenuTab(1);
		if (!IsMenuTabUnlocked(MenuTab))
		{
			ToggleMenu();
			return;
		}
	}

	// First visit to each page: its explainer window, once per session.
	if (LastTutorialTab != static_cast<uint8>(MenuTab))
	{
		LastTutorialTab = static_cast<uint8>(MenuTab);
		if (Crawler->Onboarding)
		{
			Crawler->Onboarding->ShowLocalTutorialOnce(TutorialRowForTab(MenuTab));
		}
	}

	// CHARACTER is a Slate page now (2026-11-23), and since 2026-11-28 so are SKILLS and INVENTORY: one full-screen
	// shell (UI/DCCCharacterSheetWidget). The Canvas pages below are the fallback if it cannot be made.
	// Since the same night ACHIEVEMENTS is Slate too, and SETTINGS and SOCIAL draw into a hole in the same window, so
	// all six tabs share one frame and nav (Zoe: "it is so jarring going from the larger menu ... then the older menu").
	const bool bSlatePage = MenuTab == EDCCMenuTab::Character || MenuTab == EDCCMenuTab::Skills || MenuTab == EDCCMenuTab::Inventory
		|| MenuTab == EDCCMenuTab::Achievements;
	const bool bShellCanvas = MenuTab == EDCCMenuTab::Settings || MenuTab == EDCCMenuTab::Social || MenuTab == EDCCMenuTab::Crawlers
		|| MenuTab == EDCCMenuTab::Skins || MenuTab == EDCCMenuTab::Quests;
	ShowCharacterSheet(bSlatePage || bShellCanvas);
	const bool bShell = CharacterSheet && CharacterSheet->IsInViewport();
	if (bShell)
	{
		CharacterSheet->SetPage(static_cast<int32>(MenuTab));
		CharacterSheet->Pump(GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f); // never trust the widget to tick itself
	}
	if (bSlatePage && bShell)
	{
		PreviousDrawnMenuTab = MenuTab;
		return;
	}
	FVector2D HolePos = FVector2D::ZeroVector, HoleSize = FVector2D::ZeroVector;
	const bool bInHole = bShellCanvas && bShell && CharacterSheet->GetCanvasHole(HolePos, HoleSize);
	if (bShellCanvas && bShell && !bInHole)
	{
		return; // the shell has not been laid out yet; the page appears next frame
	}

	// The menu look (UI/DCCLook.h, the same three looks as the CHARACTER sheet). Colours are restored before this
	// function returns so the rest of the HUD keeps its own ink.
	const DCCLook::FLook& Look = DCCLook::Get();
	const FLinearColor Panel = Look.Fill;
	const FLinearColor Hairline = Look.Accent;
	HeadingColour = Look.Accent;
	BodyColour = Look.Ink;
	DimColour = Look.Dim;
	if (bInHole)
	{
		// The window under the Slate nav: the same fill, and the accent edge down both sides and along the bottom.
		DrawRect(FLinearColor(Panel.R, Panel.G, Panel.B, FMath::Max(Panel.A, 0.96f)), HolePos.X, HolePos.Y, HoleSize.X, HoleSize.Y);
		const FLinearColor Edge(Hairline.R, Hairline.G, Hairline.B, 0.35f);
		DrawRect(Edge, HolePos.X, HolePos.Y, 1.0f, HoleSize.Y);
		DrawRect(Edge, HolePos.X + HoleSize.X - 1.0f, HolePos.Y, 1.0f, HoleSize.Y);
		DrawRect(Edge, HolePos.X, HolePos.Y + HoleSize.Y - 1.0f, HoleSize.X, 1.0f);
	}
	FUiScaleScope MenuScale(this); // the rest of this function draws the Tab menu, grown to the screen
	float Y = 28.0f;
	float X = 32.0f;
	MenuColumn2X = 0.0f;
	if (bInHole)
	{
		const float S = FMath::Max(UiScale, 0.01f);
		X = HolePos.X / S + 30.0f;
		Y = HolePos.Y / S + 18.0f;
		MenuColumnTopY = Y;
		MenuColumn2X = X + FMath::Max(470.0f, (HoleSize.X / S - 60.0f) * 0.5f);
	}
	else
	{
		DrawRect(Panel, 16.0f, 16.0f, 460.0f, Canvas->SizeY - 32.0f);
		DrawRect(Hairline, 16.0f, 16.0f, 460.0f, 2.0f);
		Y = DrawMenuTabs(X, Y);
		DrawText(TEXT("Esc or Tab closes"), DimColour, X, Y);
		Y += LineHeight;
		Y += SectionGap;
	}

	// Chatter: an opening burst on the transition INTO the tab, then a slow
	// trickle for as long as it stays open, then nothing at all once it closes.
	//
	// That shape is deliberate and is the cheap way to sell "this channel has
	// been running the whole time": the burst backfills a plausible history the
	// instant you look, and the trickle keeps it alive while you watch. Nothing
	// rolls while the tab is shut, so a channel that appears to run constantly
	// costs exactly nothing whenever nobody is reading it.
	//
	// Compared against the tab drawn last frame rather than a "have I ever
	// opened this" flag, so leaving and coming back re-bursts.
	const bool bChatterShown = MenuTab == EDCCMenuTab::Chatter || (MenuTab == EDCCMenuTab::Social && bSocialChatterOpen && SocialView == 0);
	if (Crawler && bChatterShown)
	{
		const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

		// Chat should visibly speed up when something is actually happening -
		// a boss just got hit, someone just died - rather than trickling at
		// the same flat pace through a fight as through an empty hallway.
		// Reuses the Feed's own timestamps (same Combat/Death/Encounter
		// grouping RollChatterBatch and PassesFeedFilter's CombatOnly case
		// already use) instead of a separate "is something exciting" flag.
		bool bExcitingMoment = false;
		if (const ADCCGameState* GameState = GetWorld() ? GetWorld()->GetGameState<ADCCGameState>() : nullptr)
		{
			const TArray<FDCCEventLogEntry>& Log = GameState->GetEventLog();
			for (int32 Index = Log.Num() - 1; Index >= 0; --Index)
			{
				const EDCCLogCategory Category = Log[Index].Category;
				if (Category == EDCCLogCategory::Combat || Category == EDCCLogCategory::Death
					|| Category == EDCCLogCategory::Encounter)
				{
					bExcitingMoment = (Now - Log[Index].TimeSeconds) <= ExcitingChatterWindowSeconds;
					break;
				}
			}
		}

		const float TrickleInterval = bExcitingMoment
			? ChatterTrickleIntervalSeconds * ExcitingChatterSpeedupFactor
			: ChatterTrickleIntervalSeconds;

		if (!bChatterWasShown)
		{
			Crawler->Server_RequestChatterBatch(8);
			NextChatterTrickleTime = Now + TrickleInterval;
		}
		else if (Now >= NextChatterTrickleTime)
		{
			// One or two at a time normally, up to four in an exciting moment -
			// at an uneven cadence either way, since a fixed interval reads as
			// a metronome and real chat arrives in clumps.
			Crawler->Server_RequestChatterBatch(FMath::RandRange(1, bExcitingMoment ? 4 : 2));
			NextChatterTrickleTime = Now + TrickleInterval
				* FMath::FRandRange(0.6f, 1.6f);
		}
	}
	bChatterWasShown = bChatterShown;
	PreviousDrawnMenuTab = MenuTab;

	// One page at a time. The old panel stacked all four sections into a single
	// column that ran off the bottom of the screen on anything but a tall
	// display - and the sections nobody was looking at pushed the ones they were
	// out of view.
	switch (MenuTab)
	{
	case EDCCMenuTab::Character:
		Y = DrawStats(X, Y, Crawler);
		Y += SectionGap;
		Y = DrawEquipment(X, Y, Crawler);
		// The bag (it had its own tab) in a second panel beside this one: under the gear it ran off the screen.
		{
			const float BagX = 16.0f + 460.0f + 12.0f;
			DrawRect(Panel, BagX, 16.0f, 420.0f, Canvas->SizeY - 32.0f);
			DrawRect(Hairline, BagX, 16.0f, 420.0f, 2.0f);
			DrawInventory(BagX + 16.0f, 34.0f, Crawler);
		}
		break;

	case EDCCMenuTab::Skills:
		Y = DrawSkills(X, Y, Crawler);
		break;

	case EDCCMenuTab::Inventory:
		Y = DrawInventory(X, Y, Crawler);
		break;

	case EDCCMenuTab::Party:
		Y = DrawParty(X, Y, Crawler);
		break;

	case EDCCMenuTab::Talk:
		Y = DrawTalk(X, Y, Crawler);
		break;

	case EDCCMenuTab::Crawlers:
		Y = DrawCrawlers(X, Y, Crawler);
		break;

	case EDCCMenuTab::Skins:
		Y = DrawSkins(X, Y, Crawler);
		break;

	case EDCCMenuTab::Quests:
		Y = DrawQuests(X, Y, Crawler);
		break;

	case EDCCMenuTab::Achievements:
		Y = DrawAchievements(X, Y, Crawler);

		// Last, so the card draws over the menu panel rather than under it.
		DrawAchievementDetail(Crawler);
		break;

	case EDCCMenuTab::Feed:
		Y = DrawFeedTab(X, Y);
		break;

	case EDCCMenuTab::Chatter:
		Y = DrawChatterTab(X, Y);
		break;

	case EDCCMenuTab::Allies:
		Y = DrawAlliesTab(X, Y, Crawler);
		break;

	case EDCCMenuTab::Whispers:
		Y = DrawWhispersTab(X, Y, Crawler);
		break;

	case EDCCMenuTab::Settings:
		Y = DrawSettingsTab(X, Y, Crawler);
		break;

	case EDCCMenuTab::Social:
		Y = DrawSocial(X, Y, Crawler);
		Y += SectionGap;
		// Who is here (it had its own tab). In the Steel window it follows the friends list, in the second column.
		Y = DrawParty(MenuColumn2X > 0.0f && SocialView == 0 ? MenuColumn2X : X, Y, Crawler);
		break;

	default:
		break;
	}

	HeadingColour = HeadingDefault;
	BodyColour = BodyDefault;
	DimColour = DimDefault;
}

void ADCCHUD::ShowNotice(const FText& Message, float Seconds)
{
	NoticeText = Message;
	NoticeExpiryTime = GetWorld() ? GetWorld()->GetTimeSeconds() + Seconds : 0.0f;
}

void ADCCHUD::DrawRoomTag(ADCCCharacterBase* Crawler)
{
	if (!Canvas || !Crawler || Crawler->CurrentRoomDisplayName.IsEmpty())
	{
		return;
	}

	const FString Line = Crawler->CurrentRoomDisplayName.ToString();

	float W = 0.0f, H = 0.0f;
	GetTextSize(Line, W, H, GEngine->GetMediumFont(), 1.0f);

	const float X = (Canvas->SizeX - W) * 0.5f;
	const float Y = 20.0f;

	DrawRect(FLinearColor(0.02f, 0.03f, 0.06f, 0.65f), X - 14.0f, Y - 5.0f, W + 28.0f, H + 10.0f);
	DrawText(Line, DimColour, X, Y, GEngine->GetMediumFont(), 1.0f);
}

void ADCCHUD::DrawCastingIndicator(ADCCCharacterBase* Crawler)
{
	if (!Canvas || !Crawler || !Crawler->IsCasting())
	{
		return;
	}

	const UWorld* World = GetWorld();
	const float Time = World ? World->GetTimeSeconds() : 0.0f;

	constexpr int32 DotCount = 3;
	constexpr float DotSpacing = 22.0f;
	constexpr float DotRadius = 5.0f;
	constexpr float BobHeight = 10.0f;
	constexpr float WaveSpeed = 6.0f; // radians/sec - one dot peaks roughly every 1s.

	const float TotalWidth = (DotCount - 1) * DotSpacing;
	const float CenterX = Canvas->SizeX * 0.5f;
	// A little above the vitals bar, not on top of it - this fires alongside
	// combat/downed states too (skill casts), not just the rover.
	const float BaseY = Canvas->SizeY - 140.0f;

	for (int32 Index = 0; Index < DotCount; ++Index)
	{
		// Phase-shifted per dot so they rise and fall in sequence rather than
		// bouncing in unison - the actual "ellipsis" read she asked for.
		const float Phase = Index * (PI / 3.0f);
		const float Bob = (FMath::Sin(Time * WaveSpeed - Phase) * 0.5f + 0.5f) * BobHeight;

		const float X = CenterX - TotalWidth * 0.5f + Index * DotSpacing;
		const float Y = BaseY - Bob;

		DrawRect(FLinearColor(1.0f, 0.92f, 0.70f, 0.9f),
			X - DotRadius, Y - DotRadius, DotRadius * 2.0f, DotRadius * 2.0f);
	}
}

// The reach of what you have ready, as a dashed ring on the ground around you (2026-12-03, Zoe: "dashed range outline for
// spells/abilities/items"): an armed skill's effective range, or a ranged weapon's while aiming. Each point is dropped onto
// whatever is under it, so the ring lies over steps and slopes instead of cutting through them.
static void DrawRangeRing(ADCCHUD* Hud, UCanvas* Canvas, ADCCCharacterBase* Crawler)
{
	// (Canvas is passed in: it is protected on AHUD.)
	UWorld* World = Hud ? Hud->GetWorld() : nullptr;
	if (!Canvas || !Crawler || !World || !Crawler->IsAlive())
	{
		return;
	}
	float Range = 0.0f;
	FDCCSkillDef Def;
	if (!Crawler->GetSelectedSkillId().IsNone() && Crawler->Skills && Crawler->Skills->FindSkill(Crawler->GetSelectedSkillId(), Def))
	{
		Range = Crawler->Skills->GetEffectiveRange(Def);
	}
	else if (Crawler->IsAiming() && Crawler->Equipment && Crawler->Equipment->GetAttackRangeOverride() > 0.0f)
	{
		Range = Crawler->Equipment->GetAttackRangeOverride();
	}
	if (Range < 50.0f || Range > 6000.0f)
	{
		return;
	}
	const FVector Feet = Crawler->GetActorLocation() - FVector(0, 0, Crawler->GetSimpleCollisionHalfHeight());
	constexpr int32 N = 96; // an even count: every other segment is drawn
	FCollisionQueryParams Q(TEXT("DCCRangeRing"), false, Crawler);
	TArray<FVector, TInlineAllocator<N + 1>> Pts;
	for (int32 i = 0; i <= N; ++i)
	{
		const float A = 2.0f * PI * i / N;
		FVector P = Feet + FVector(FMath::Cos(A) * Range, FMath::Sin(A) * Range, 0.0f);
		FHitResult Hit;
		if (World->LineTraceSingleByChannel(Hit, P + FVector(0, 0, 200.0f), P - FVector(0, 0, 400.0f), ECC_Visibility, Q))
		{
			P.Z = Hit.ImpactPoint.Z;
		}
		Pts.Add(P + FVector(0, 0, 4.0f));
	}
	const float Pulse = 0.65f + 0.2f * FMath::Sin(World->GetTimeSeconds() * 3.0f);
	const FLinearColor Col(0.55f, 0.85f, 1.0f, Pulse);
	for (int32 i = 0; i < N; i += 2)
	{
		const FVector A = Hud->Project(Pts[i]);
		const FVector B = Hud->Project(Pts[i + 1]);
		if (A.Z <= 0.0f || B.Z <= 0.0f)
		{
			continue; // behind the camera
		}
		Hud->DrawLine(A.X, A.Y, B.X, B.Y, Col, 2.5f);
	}
}

void ADCCHUD::DrawRangedCrosshair(ADCCCharacterBase* Crawler)
{
	if (!Canvas || !Crawler || !Crawler->Equipment || Crawler->Equipment->GetAttackRangeOverride() <= 0.0f)
	{
		return;
	}

	const float CenterX = Canvas->SizeX * 0.5f;
	const float CenterY = Canvas->SizeY * 0.5f;

	// Nothing at the centre of the screen until right mouse is held (Zoe, 2026-12-04: the mark and its hint sat on top of
	// every menu). Clicking without aiming says how in a notice (DCCCharacterBase AimThenFire), so the hint is not lost.
	if (!Crawler->IsAiming() || WantsCursorNow())
	{
		return;
	}

	// Same trace AttemptRangedAttack itself fires with (via
	// FindHostileUnderCrosshair), so "is the reticle lit up" always agrees
	// with "would this shot actually land" - a crosshair that lies about
	// the reticle is worse than no crosshair at all.
	const bool bOnTarget = Crawler->FindHostileUnderCrosshair(Crawler->GetEffectiveAttackRange()) != nullptr;

	// Sights (2026-11-30): the scope, the red dot, or iron sights with a ring that closes as the aim settles.
	const int32 Tier = Crawler->GetSightTier();
	const float Settle = Crawler->GetAimSettle();
	const double ShotAge = GetWorld() ? GetWorld()->GetRealTimeSeconds() - Crawler->LastShotTime : 100.0;
	// The tracer: a bright line from the gun to where the shot went, for a tenth of a second.
	if (ShotAge < 0.1 && Tier != 2)
	{
		FVector2D A, B;
		if (PlayerOwner && PlayerOwner->ProjectWorldLocationToScreen(Crawler->LastShotFrom, A) && PlayerOwner->ProjectWorldLocationToScreen(Crawler->LastShotTo, B))
		{
			DrawLine(A.X, A.Y, B.X, B.Y, FLinearColor(1.0f, 0.85f, 0.45f, float(1.0 - ShotAge * 10.0)), 2.5f);
		}
	}
	if (Tier == 2)
	{
		// Down the scope: black round the glass, fine crosshairs with range marks, a dot in the middle.
		const float R = Canvas->SizeY * 0.42f;
		const FLinearColor Black(0.0f, 0.0f, 0.0f, 1.0f);
		DrawRect(Black, 0.0f, 0.0f, CenterX - R, Canvas->SizeY);
		DrawRect(Black, CenterX + R, 0.0f, Canvas->SizeX - CenterX - R, Canvas->SizeY);
		for (float Y = CenterY - R; Y < CenterY + R; Y += 3.0f)
		{
			const float Dy = FMath::Abs(Y + 1.5f - CenterY);
			const float Half = FMath::Sqrt(FMath::Max(0.0f, R * R - Dy * Dy));
			DrawRect(Black, CenterX - R, Y, R - Half, 3.0f);
			DrawRect(Black, CenterX + Half, Y, R - Half, 3.0f);
		}
		DrawRect(Black, CenterX - R, 0.0f, 2.0f * R, CenterY - R);
		DrawRect(Black, CenterX - R, CenterY + R, 2.0f * R, Canvas->SizeY - CenterY - R);
		const FLinearColor Wire = bOnTarget ? FLinearColor(0.9f, 0.15f, 0.1f, 0.95f) : FLinearColor(0.05f, 0.05f, 0.05f, 0.9f);
		DrawLine(CenterX - R, CenterY, CenterX - 14.0f, CenterY, Wire, 1.5f);
		DrawLine(CenterX + 14.0f, CenterY, CenterX + R, CenterY, Wire, 1.5f);
		DrawLine(CenterX, CenterY - R, CenterX, CenterY - 14.0f, Wire, 1.5f);
		DrawLine(CenterX, CenterY + 14.0f, CenterX, CenterY + R, Wire, 1.5f);
		for (int32 k = 1; k <= 5; ++k)
		{
			const float D = k * R * 0.12f;
			DrawRect(Wire, CenterX - D - 1.5f, CenterY - 1.5f, 3.0f, 3.0f);
			DrawRect(Wire, CenterX + D - 1.5f, CenterY - 1.5f, 3.0f, 3.0f);
			DrawRect(Wire, CenterX - 1.5f, CenterY + D - 1.5f, 3.0f, 3.0f);
			DrawLine(CenterX - 6.0f, CenterY + D, CenterX + 6.0f, CenterY + D, Wire, 1.0f);
		}
		DrawRect(FLinearColor(1.0f, 0.15f, 0.1f, 0.95f), CenterX - 2.0f, CenterY - 2.0f, 4.0f, 4.0f);
		// The glass edge, and what you are doing with your breath.
		for (int32 i = 0; i < 96; ++i)
		{
			const float Ang = 2.0f * PI * i / 96.0f;
			DrawRect(FLinearColor(0.12f, 0.12f, 0.12f, 1.0f), CenterX + FMath::Cos(Ang) * R - 3.0f, CenterY + FMath::Sin(Ang) * R - 3.0f, 6.0f, 6.0f);
		}
		if (GEngine && GEngine->GetSmallFont())
		{
			const FString Breath = Crawler->IsHoldingBreath() ? FString::Printf(TEXT("HOLDING BREATH  %.1f s"), Crawler->GetBreathLeft())
				: Settle >= 0.85f ? FString(TEXT("STEADY  -  [Shift] hold your breath")) : FString(TEXT("settling...  [Shift] hold your breath"));
			DrawText(Breath, FLinearColor(0.85f, 0.85f, 0.85f), CenterX - R * 0.4f, CenterY + R * 0.8f, GEngine->GetSmallFont(), 1.0f);
		}
	}
	else if (Tier == 1)
	{
		// A red dot in a thin housing ring.
		for (int32 i = 0; i < 48; ++i)
		{
			const float Ang = 2.0f * PI * i / 48.0f;
			DrawRect(FLinearColor(0.1f, 0.1f, 0.1f, 0.6f), CenterX + FMath::Cos(Ang) * 70.0f - 2.0f, CenterY + FMath::Sin(Ang) * 70.0f - 2.0f, 4.0f, 4.0f);
		}
		const float Dot = 3.0f + (1.0f - Settle) * 3.0f;
		DrawRect(bOnTarget ? FLinearColor(1.0f, 0.1f, 0.05f) : FLinearColor(1.0f, 0.3f, 0.25f, 0.85f), CenterX - Dot, CenterY - Dot, Dot * 2.0f, Dot * 2.0f);
	}
	if (Tier != 2)
	{
		// The settle ring: wide while the aim drifts, tight and gold when a shot would be steady.
		const float Ring = 10.0f + (1.0f - Settle) * 26.0f;
		const FLinearColor RingColour = Settle >= 0.85f ? FLinearColor(1.0f, 0.82f, 0.3f, 0.9f) : FLinearColor(1.0f, 1.0f, 1.0f, 0.35f);
		for (int32 i = 0; i < 24; ++i)
		{
			const float Ang = 2.0f * PI * i / 24.0f;
			DrawRect(RingColour, CenterX + FMath::Cos(Ang) * Ring - 1.0f, CenterY + FMath::Sin(Ang) * Ring - 1.0f, 2.0f, 2.0f);
		}
	}
	// The hit marker: an X, red on a kill.
	if (ShotAge < 0.3 && Crawler->bLastShotHit)
	{
		const FLinearColor Mark = Crawler->bLastShotKill ? FLinearColor(1.0f, 0.15f, 0.1f) : FLinearColor(1.0f, 1.0f, 1.0f, float(1.0 - ShotAge / 0.3));
		DrawLine(CenterX - 16.0f, CenterY - 16.0f, CenterX - 7.0f, CenterY - 7.0f, Mark, 2.5f);
		DrawLine(CenterX + 16.0f, CenterY - 16.0f, CenterX + 7.0f, CenterY - 7.0f, Mark, 2.5f);
		DrawLine(CenterX - 16.0f, CenterY + 16.0f, CenterX - 7.0f, CenterY + 7.0f, Mark, 2.5f);
		DrawLine(CenterX + 16.0f, CenterY + 16.0f, CenterX + 7.0f, CenterY + 7.0f, Mark, 2.5f);
	}
	if (Tier != 0)
	{
		return; // the scope and the red dot are the reticle
	}

	const FLinearColor Colour = bOnTarget
		? FLinearColor(1.0f, 0.2f, 0.15f) : FLinearColor(1.0f, 1.0f, 1.0f, 0.8f);
	constexpr float GapRadius = 4.0f;
	constexpr float ArmLength = 12.0f;
	constexpr float Thickness = 2.0f;

	// Four short arms with a gap at the centre, rather than a solid plus -
	// reads as a reticle instead of a blob, and the gap keeps it from
	// obscuring exactly the point it exists to mark.
	DrawLine(CenterX - GapRadius - ArmLength, CenterY, CenterX - GapRadius, CenterY, Colour, Thickness);
	DrawLine(CenterX + GapRadius, CenterY, CenterX + GapRadius + ArmLength, CenterY, Colour, Thickness);
	DrawLine(CenterX, CenterY - GapRadius - ArmLength, CenterX, CenterY - GapRadius, Colour, Thickness);
	DrawLine(CenterX, CenterY + GapRadius, CenterX, CenterY + GapRadius + ArmLength, Colour, Thickness);
}

void ADCCHUD::DrawSelfieViewfinder(ADCCCharacterBase* Crawler)
{
	if (!Canvas || !Crawler || !Crawler->IsInSelfieMode())
	{
		return;
	}

	const float Margin = 48.0f;
	const float BracketLength = 36.0f;
	const float Thickness = 3.0f;
	const FLinearColor FrameColour(1.0f, 1.0f, 1.0f, 0.85f);

	const float Left = Margin;
	const float Right = Canvas->SizeX - Margin;
	const float Top = Margin;
	const float Bottom = Canvas->SizeY - Margin;

	// Four L-shaped corner brackets - the standard camera-viewfinder frame.
	DrawLine(Left, Top, Left + BracketLength, Top, FrameColour, Thickness);
	DrawLine(Left, Top, Left, Top + BracketLength, FrameColour, Thickness);

	DrawLine(Right, Top, Right - BracketLength, Top, FrameColour, Thickness);
	DrawLine(Right, Top, Right, Top + BracketLength, FrameColour, Thickness);

	DrawLine(Left, Bottom, Left + BracketLength, Bottom, FrameColour, Thickness);
	DrawLine(Left, Bottom, Left, Bottom - BracketLength, FrameColour, Thickness);

	DrawLine(Right, Bottom, Right - BracketLength, Bottom, FrameColour, Thickness);
	DrawLine(Right, Bottom, Right, Bottom - BracketLength, FrameColour, Thickness);

	// Small centre reticle - purely decorative, sells the "framing a shot" read.
	const float CentreX = Canvas->SizeX * 0.5f;
	const float CentreY = Canvas->SizeY * 0.5f;
	DrawLine(CentreX - 10.0f, CentreY, CentreX + 10.0f, CentreY, FrameColour, 1.5f);
	DrawLine(CentreX, CentreY - 10.0f, CentreX, CentreY + 10.0f, FrameColour, 1.5f);

	DrawText(TEXT("SELFIE MODE"), FLinearColor(1.0f, 0.35f, 0.35f), Left, Top - 26.0f, GEngine->GetSmallFont(), 1.0f);

	const FString Hint = Crawler->SelfiePoseAnimations.Num() > 0
		? TEXT("[Scroll] Change pose    [Esc] Cancel")
		: TEXT("[Esc] Cancel");

	float HintW = 0.0f, HintH = 0.0f;
	GetTextSize(Hint, HintW, HintH, GEngine->GetSmallFont(), 1.0f);
	DrawText(Hint, DimColour, CentreX - HintW * 0.5f, Bottom + 12.0f, GEngine->GetSmallFont(), 1.0f);

	// Progress toward the shutter actually firing.
	const float BarW = 200.0f;
	const float BarX = CentreX - BarW * 0.5f;
	const float BarY = Bottom - 20.0f;
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.5f), BarX, BarY, BarW, 4.0f);
	DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.9f), BarX, BarY, BarW * Crawler->GetSelfiePoseProgress(), 4.0f);
}

ADCCIntroDirector* ADCCHUD::GetIntroDirector()
{
	if (CachedIntroDirector.IsValid())
	{
		return CachedIntroDirector.Get();
	}

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ADCCIntroDirector> It(World); It; ++It)
		{
			CachedIntroDirector = *It;
			return *It;
		}
	}

	return nullptr;
}

void ADCCHUD::DrawWaitingForPartyBanner(ADCCCharacterBase* Crawler)
{
	ADCCIntroDirector* Director = GetIntroDirector();
	if (!Canvas || !Crawler || !Director || !Director->IsReadyForCollapse(Crawler))
	{
		return;
	}

	const FString Line = FString::Printf(TEXT("Waiting for other players... (%d/%d ready)"),
		Director->GetReadyCount(), Director->GetExpectedPartySize());

	float W = 0.0f, H = 0.0f;
	GetTextSize(Line, W, H, GEngine->GetMediumFont(), 1.0f);

	const float X = (Canvas->SizeX - W) * 0.5f;
	const float Y = Canvas->SizeY * 0.15f;

	DrawRect(FLinearColor(0.02f, 0.03f, 0.06f, 0.75f), X - 16.0f, Y - 8.0f, W + 32.0f, H + 16.0f);
	DrawText(Line, HeadingColour, X, Y, GEngine->GetMediumFont(), 1.0f);
}

void ADCCHUD::DrawNotice()
{
	if (NoticeText.IsEmpty() || !Canvas || !GetWorld()
		|| GetWorld()->GetTimeSeconds() > NoticeExpiryTime)
	{
		return;
	}

	const FString Line = NoticeText.ToString();

	// 2026-11-14 polish: a card with a shadow and an amber edge, in crisp text. In Repo Rally it sits under the
	// shift clock instead of over the road ahead.
	const float US = FMath::Clamp(Canvas->SizeY / 1080.0f, 0.6f, 2.0f);
	UFont* Font = GEngine->GetSmallFont();
	float W = 0.0f, H = 0.0f;
	RallyTextSize(Line, W, H, Font, 1.3f * US);

	const float X = (Canvas->SizeX - W) * 0.5f;
	const ADCCArcadeArena* NoticeArena = GetArcadeArena();
	const bool bRally = NoticeArena && NoticeArena->GetGameId() == TEXT("Kart");
	// High, clear of the crosshair, the hotbar and the crawler's own head (2026-12-04, Zoe: a notice "conveniently completely
	// covers your face"; at 38% of the screen it sat right over the third-person body).
	const float Y = bRally ? 172.0f * US : FMath::Max(Canvas->SizeY * 0.24f, bBossPanelUp ? BossPanelBottom + 26.0f * US : 0.0f); // below a boss panel
	const float PX = 18.0f * US, PY = 9.0f * US;
	const float Fade = FMath::Clamp(float(NoticeExpiryTime - GetWorld()->GetTimeSeconds()) / 0.4f, 0.0f, 1.0f);
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.3f * Fade), X - PX + 4.0f, Y - PY + 5.0f, W + PX * 2.0f, H + PY * 2.0f);
	DrawRect(FLinearColor(0.035f, 0.018f, 0.065f, 0.9f * Fade), X - PX, Y - PY, W + PX * 2.0f, H + PY * 2.0f);
	DrawRect(FLinearColor(1.0f, 0.76f, 0.32f, Fade), X - PX, Y - PY, 4.0f * US, H + PY * 2.0f);
	RallyText(Line, FLinearColor(1.0f, 0.9f, 0.7f, Fade), X, Y, Font, 1.3f * US);
}


void ADCCHUD::ToggleAdminPanel()
{
	bShowAdminPanel = !bShowAdminPanel;

	if (!PlayerOwner)
	{
		return;
	}

	// Same cursor handling as the character menu. Both can be open at once, so
	// the condition is "is anything that needs clicking open" rather than the
	// state of this one panel.
	ApplyCursorForOpenPanels();
}

float ADCCHUD::DrawAdminButton(float X, float Y, float Width, const FString& Label,
	const FString& Action, bool bHighlighted)
{
	constexpr float ButtonHeight = 26.0f;
	if (Y < AdminClipTop || Y + ButtonHeight > AdminClipBottom)
	{
		return Y + ButtonHeight + 4.0f; // scrolled out of the panel
	}

	AddUiHitBox(FVector2D(X, Y), FVector2D(Width, ButtonHeight),
		FName(*(FString(TEXT("Adm|")) + Action)), /*bConsumesInput=*/true, /*Priority=*/3);

	// Border then fill, so a button reads as raised rather than as coloured text.
	DrawRect(bHighlighted ? FLinearColor(0.85f, 0.70f, 0.20f, 0.95f)
						  : FLinearColor(0.42f, 0.44f, 0.52f, 0.6f),
		X - 1.0f, Y - 1.0f, Width + 2.0f, ButtonHeight + 2.0f);

	DrawRect(bHighlighted ? FLinearColor(0.22f, 0.18f, 0.06f, 0.95f)
						  : FLinearColor(0.08f, 0.10f, 0.14f, 0.95f),
		X, Y, Width, ButtonHeight);

	DrawText(Label, bHighlighted ? HeadingColour : BodyColour, X + 10.0f, Y + 5.0f);

	return Y + ButtonHeight + 4.0f;
}

void ADCCHUD::AdminText(const FString& Text, const FLinearColor& Colour, float X, float Y)
{
	if (Y >= AdminClipTop && Y + LineHeight <= AdminClipBottom)
	{
		DrawText(Text, Colour, X, Y);
	}
}

void ADCCHUD::DrawAdminPanel(ADCCCharacterBase* Crawler)
{
	if (!bShowAdminPanel || !Crawler || !Canvas || !DCCDm::IsDmCrawler(Crawler))
	{
		return;
	}

	constexpr float PanelW = 300.0f;
	constexpr float ButtonW = PanelW - 32.0f;

	const float X = Canvas->SizeX - PanelW - 24.0f;
	float Y = 90.0f;

	DrawRect(FLinearColor(0.42f, 0.44f, 0.52f, 0.5f),
		X - 14.0f, Y - 14.0f, PanelW + 28.0f, Canvas->SizeY - 200.0f);
	DrawRect(FLinearColor(0.02f, 0.03f, 0.06f, 0.92f),
		X - 12.0f, Y - 12.0f, PanelW + 24.0f, Canvas->SizeY - 204.0f);

	DrawText(TEXT("DM PANEL"), HeadingColour, X, Y);
	Y += LineHeight + 6.0f;

	{
		static const TCHAR* TabNames[] = { TEXT("Self"), TEXT("Skills"), TEXT("Spawn"), TEXT("Saves") };
		float TabX = X;

		for (int32 Index = 0; Index < static_cast<int32>(EDCCAdminTab::MAX); ++Index)
		{
			const bool bActive = static_cast<int32>(AdminTab) == Index;

			AddUiHitBox(FVector2D(TabX, Y - 2.0f), FVector2D(70.0f, LineHeight + 4.0f),
				FName(*FString::Printf(TEXT("Adm|tab%d"), Index)), true, 3);

			if (bActive)
			{
				DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f),
					TabX, Y - 2.0f, 70.0f, LineHeight + 4.0f);
			}

			DrawText(TabNames[Index], bActive ? HeadingColour : DimColour, TabX + 8.0f, Y);
			TabX += 74.0f;
		}

		Y += LineHeight + 10.0f;
	}

	// Scrolling (2026-12-07, Zoe: "it's impossible to scroll up or down on that menu"): the wheel moves the list, and
	// anything outside the panel's window is neither drawn nor clickable.
	const float PanelBottom = 90.0f - 12.0f + Canvas->SizeY - 204.0f;
	if (PlayerOwner)
	{
		if (PlayerOwner->WasInputKeyJustPressed(EKeys::MouseScrollDown))
		{
			AdminScroll += 3.0f * LineHeight;
		}
		if (PlayerOwner->WasInputKeyJustPressed(EKeys::MouseScrollUp))
		{
			AdminScroll -= 3.0f * LineHeight;
		}
	}
	AdminScroll = FMath::Clamp(AdminScroll, 0.0f, AdminScrollMax);
	AdminClipTop = Y;
	AdminClipBottom = PanelBottom - 30.0f;
	const float ContentTop = Y;
	Y -= AdminScroll;

	switch (AdminTab)
	{
	case EDCCAdminTab::Self:
	{
		const bool bInvuln = Crawler->Stats && Crawler->Stats->bInvulnerable;

		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Refill health / mana / stamina"), TEXT("refill"));
		Y = DrawAdminButton(X, Y, ButtonW,
			bInvuln ? TEXT("Invulnerable: ON") : TEXT("Invulnerable: off"),
			TEXT("invuln"), bInvuln);
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Level up"), TEXT("levelup"));
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("+100 gold"), TEXT("gold100"));
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Clear all hostiles"), TEXT("clear"));
		{
			const ADCCGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADCCGameState>() : nullptr;
			const bool bNoPvp = GS && GS->bNoPvp;
			Y = DrawAdminButton(X, Y, ButtonW, bNoPvp ? TEXT("PvP: OFF (players can't hurt players)") : TEXT("PvP: on"), TEXT("nopvp"), bNoPvp);
		}

		// The audit (DCCIntegrity, 2026-11-22): reset a guest to level 1, every score 2, no gold, 10 tickets. Two clicks.
		if (GetWorld() && GetWorld()->GetNetMode() != NM_Client)
		{
			bool bAnyGuest = false;
			for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
			{
				if (*It == Crawler || !It->IsPlayerControlled() || !It->GetPlayerState())
				{
					continue;
				}
				if (!bAnyGuest)
				{
					Y += 8.0f;
					AdminText(TEXT("Audit a guest (resets them to the bottom)"), HeadingColour, X, Y);
					Y += LineHeight;
					bAnyGuest = true;
				}
				const FString Key = It->GetPlayerState()->GetPlayerName();
				const bool bArmed = AuditArmed == Key && GetWorld()->GetRealTimeSeconds() < AuditArmedUntil;
				Y = DrawAdminButton(X, Y, ButtonW,
					bArmed ? FString::Printf(TEXT("Click again to audit %s"), *Key)
						: FString::Printf(TEXT("Audit %s  (strikes: %d)"), *Key, DCCIntegrity::Strikes(Key)),
					FString(TEXT("audit:")) + Key, bArmed);
			}
		}

		Y += 8.0f;
		AdminText(TEXT("Equip"), HeadingColour, X, Y);
		Y += LineHeight;

		// The handful worth reaching for mid-test, not the whole table.
		static const TCHAR* QuickItems[] = {
			TEXT("WallSword"), TEXT("FireAxe"), TEXT("SodaGun"),
			TEXT("ServiceKnifeSet"), TEXT("Torch")
		};

		for (const TCHAR* Item : QuickItems)
		{
			Y = DrawAdminButton(X, Y, ButtonW, Item, FString(TEXT("equip:")) + Item);
		}
		break;
	}

	case EDCCAdminTab::Skills:
	{
		UDCCSkillComponent* SkillComp = Crawler->Skills;
		if (!SkillComp || !SkillComp->SkillTable)
		{
			AdminText(TEXT("  (no skill table)"), DimColour, X, Y);
			break;
		}

		// Paged, because the table is forty rows and the panel is not.
		TArray<FName> Rows = SkillComp->SkillTable->GetRowNames();
		Rows.Sort([](const FName& A, const FName& B)
		{
			return A.ToString() < B.ToString();
		});

		constexpr int32 PerPage = 12;
		const int32 PageCount = FMath::Max(1, FMath::DivideAndRoundUp(Rows.Num(), PerPage));
		AdminSkillPage = FMath::Clamp(AdminSkillPage, 0, PageCount - 1);

		const int32 First = AdminSkillPage * PerPage;
		const int32 Last = FMath::Min(First + PerPage, Rows.Num());

		for (int32 Index = First; Index < Last; ++Index)
		{
			const FName RowName = Rows[Index];

			// Known skills highlight, so the panel doubles as a readout of what
			// this character already has.
			const bool bKnown = SkillComp->IsSkillKnown(RowName);

			Y = DrawAdminButton(X, Y, ButtonW, RowName.ToString(),
				FString(TEXT("skill:")) + RowName.ToString(), bKnown);
		}

		Y += 6.0f;
		AdminText(FString::Printf(TEXT("Page %d / %d"), AdminSkillPage + 1, PageCount),
			DimColour, X, Y);
		Y += LineHeight;

		DrawAdminButton(X, Y, 120.0f, TEXT("< Prev"), TEXT("skillprev"));
		DrawAdminButton(X + 128.0f, Y, 120.0f, TEXT("Next >"), TEXT("skillnext"));
		break;
	}

	case EDCCAdminTab::Saves:
	{
		// Reset progress (2026-12-03, Zoe: "a button to reset all progress or reset a specific character"). The host's
		// files are the ones that count, so only the host gets these. Two clicks each, like the audit.
		UWorld* World = GetWorld();
		if (!World || World->GetNetMode() == NM_Client)
		{
			AdminText(TEXT("Only the host can reset saves."), DimColour, X, Y);
			break;
		}
		const double Now = World->GetRealTimeSeconds();
		if (Now - AdminSaveKeysAt > 3.0)
		{
			AdminSaveKeysAt = Now;
			AdminSaveKeys = DCCProfile::KeysOnDisk();
			for (const FName& Name : DCCSession::Roster())
			{
				AdminSaveKeys.AddUnique(Name.ToString());
			}
		}
		AdminText(TEXT("Saves on this machine. Click twice."), DimColour, X, Y);
		Y += LineHeight + 4.0f;
		{
			const bool bArmed = AuditArmed == TEXT("|all") && Now < AuditArmedUntil;
			Y = DrawAdminButton(X, Y, ButtonW,
				bArmed ? TEXT("Click again: EVERYONE starts over") : TEXT("Reset ALL progress"), TEXT("resetall"), bArmed);
		}
		Y += 8.0f;
		AdminText(TEXT("Reset one crawler"), HeadingColour, X, Y);
		Y += LineHeight;
		for (const FString& Key : AdminSaveKeys)
		{
			const bool bArmed = AuditArmed == TEXT("|") + Key && Now < AuditArmedUntil;
			Y = DrawAdminButton(X, Y, ButtonW,
				bArmed ? FString::Printf(TEXT("Click again: %s starts over"), *Key) : FString::Printf(TEXT("Reset %s"), *Key),
				FString(TEXT("reset:")) + Key, bArmed);
		}
		Y += 6.0f;
		AdminText(TEXT("Level, gear, skills, achievements, gold,"), DimColour, X, Y);
		Y += LineHeight;
		AdminText(TEXT("cosmetics, trophies and records. Not passwords."), DimColour, X, Y);

		// The cheat check's marks (2026-12-09): who, why, and the account it kept for REINSTATE.
		if (Now - AdminMarksAt > 3.0)
		{
			AdminMarksAt = Now;
			AdminMarks = DCCSave::ListMarked();
		}
		Y += LineHeight + 4.0f;
		AdminText(TEXT("Cheater marks"), HeadingColour, X, Y);
		Y += LineHeight;
		if (AdminMarks.IsEmpty())
		{
			AdminText(TEXT("Nobody. Backups go to Saved/CheatBackups."), DimColour, X, Y);
			Y += LineHeight;
		}
		for (const DCCSave::FMarkedCrawler& Mark : AdminMarks)
		{
			AdminText(FString::Printf(TEXT("%s%s, %s"), *Mark.Key, Mark.bPardoned ? TEXT(" (reinstated)") : TEXT(""), *Mark.When),
				Mark.bPardoned ? DimColour : HeadingColour, X, Y);
			Y += LineHeight;
			AdminText(Mark.Reason.Left(44), DimColour, X, Y);
			Y += LineHeight;
			if (!Mark.bPardoned && !Mark.Backup.IsEmpty())
			{
				AdminText(FString::Printf(TEXT("Kept: %s"), *Mark.Backup.Left(40)), DimColour, X, Y);
				Y += LineHeight;
				const bool bArmed = AuditArmed == TEXT("|re") + Mark.Key && Now < AuditArmedUntil;
				Y = DrawAdminButton(X, Y, ButtonW,
					bArmed ? FString::Printf(TEXT("Click again: give %s it all back"), *Mark.Key) : FString::Printf(TEXT("REINSTATE %s"), *Mark.Key),
					FString(TEXT("reinstate:")) + Mark.Key, bArmed);
			}
		}
		break;
	}

	case EDCCAdminTab::Spawn:
	{
		AdminText(TEXT("Spawns 3m ahead of you"), DimColour, X, Y);
		Y += LineHeight + 4.0f;

		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Debt Eater"), TEXT("spawn:DebtEater"));
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Voldemortgage (boss)"), TEXT("spawn:Voldemortgage"));
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Test Boss"), TEXT("spawn:TestBoss"));

		Y += 8.0f;
		AdminText(TEXT("Wildlife"), HeadingColour, X, Y);
		Y += LineHeight;

		Y = DrawAdminButton(X, Y, ButtonW, TEXT("The Auditor"), TEXT("spawn:Beholder"));
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Thornback"), TEXT("spawn:Thornback"));
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Unclaimed Property"), TEXT("spawn:UnclaimedProperty"));
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Break Room Mold"), TEXT("spawn:BreakRoomMold"));
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Shell Company"), TEXT("spawn:ShellCompany"));

		Y += 8.0f;
		AdminText(TEXT("The Mine"), HeadingColour, X, Y);
		Y += LineHeight;

		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Legacy System"), TEXT("spawn:LegacySystem"));
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Reconciliation (pair)"), TEXT("spawn:Reconciliation"));
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Survey Drone"), TEXT("spawn:SurveyDrone"));

		Y += 8.0f;
		AdminText(TEXT("Corporate"), HeadingColour, X, Y);
		Y += LineHeight;

		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Intake Manager"), TEXT("spawn:InternManager"));
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("The Notary"), TEXT("spawn:Notary"));
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Escalation Specialist"), TEXT("spawn:Escalation"));

		Y += 8.0f;
		AdminText(TEXT("The Nuclear Family"), HeadingColour, X, Y);
		Y += LineHeight;

		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Dad"), TEXT("spawn:NuclearDad"));
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Mom"), TEXT("spawn:NuclearMom"));
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("The Kid"), TEXT("spawn:NuclearKid"));

		Y += 8.0f;
		AdminText(TEXT("Friendly"), HeadingColour, X, Y);
		Y += LineHeight;

		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Ally crawler"), TEXT("spawnally:HockeyWings"));
		Y = DrawAdminButton(X, Y, ButtonW, TEXT("Bystander (crowd)"), TEXT("spawn:Crowd"));

		Y += 8.0f;
		AdminText(TEXT("Hidden"), HeadingColour, X, Y);
		Y += LineHeight;
		if (GetWorld() && GetWorld()->GetNetMode() != NM_Client)
		{
			Y = DrawAdminButton(X, Y, ButtonW, TEXT("Zophie's lair (takes everyone)"), TEXT("travel:Zophie"));
			Y = DrawAdminButton(X, Y, ButtonW, TEXT("Floor 2: lane duel (takes everyone)"), TEXT("travel:RiftDuel"));
			// The Supercan, to test it (2026-12-07, Zoe). In the Safe Room: earn it (the can appears on its pedestal), start
			// the fight, or knock the boss to 1 HP to see the win.
			Y = DrawAdminButton(X, Y, ButtonW, TEXT("Supercan: earn it (the can appears)"), TEXT("supercan:earn"));
			Y = DrawAdminButton(X, Y, ButtonW, TEXT("Supercan: start the fight"), TEXT("supercan:start"));
			Y = DrawAdminButton(X, Y, ButtonW, TEXT("Supercan: win the fight (plays the video)"), TEXT("supercan:win"));
		}
		else
		{
			AdminText(TEXT("The host opens Zophie's lair."), DimColour, X, Y);
			Y += LineHeight;
		}
		break;
	}

	default:
		break;
	}

	AdminScrollMax = FMath::Max(0.0f, (Y + AdminScroll) - ContentTop - (AdminClipBottom - ContentTop));
	AdminClipTop = -1.0e9f;
	AdminClipBottom = 1.0e9f;
	if (AdminScrollMax > 0.0f)
	{
		DrawText(AdminScroll < AdminScrollMax ? TEXT("Scroll for more") : TEXT("Scroll up for more"), DimColour, X, PanelBottom - 26.0f);
	}
}

void ADCCHUD::HandleAdminAction(const FString& Action, ADCCCharacterBase* Crawler)
{
	if (!Crawler || !DCCDm::IsDmCrawler(Crawler))
	{
		return; // the DM panel is Zoe's (DCCDm)
	}

	if (Action.StartsWith(TEXT("tab")))
	{
		const int32 Index = FCString::Atoi(*Action.RightChop(3));
		if (Index >= 0 && Index < static_cast<int32>(EDCCAdminTab::MAX))
		{
			AdminTab = static_cast<EDCCAdminTab>(Index);
			AdminScroll = 0.0f;
		}
		return;
	}

	if (Action == TEXT("skillprev"))
	{
		AdminSkillPage = FMath::Max(0, AdminSkillPage - 1);
		return;
	}

	if (Action == TEXT("skillnext"))
	{
		++AdminSkillPage;
		return;
	}

	if (Action.StartsWith(TEXT("audit:")))
	{
		const FString Key = Action.RightChop(6);
		UWorld* World = GetWorld();
		if (!World || World->GetNetMode() == NM_Client)
		{
			return;
		}
		if (AuditArmed != Key || World->GetRealTimeSeconds() >= AuditArmedUntil)
		{
			AuditArmed = Key;
			AuditArmedUntil = World->GetRealTimeSeconds() + 5.0;
			return;
		}
		AuditArmed.Reset();
		FString Report;
		DCCIntegrity::Audit(World, Key, Report);
		ShowNotice(FText::FromString(Report));
		return;
	}

	if (Action.StartsWith(TEXT("supercan:")))
	{
		UWorld* World = GetWorld();
		if (World && World->GetNetMode() != NM_Client && GEngine)
		{
			if (!ADCCSupercanFight::Get(World))
			{
				ShowNotice(FText::FromString(TEXT("The Supercan lives in the Safe Room. Go there first.")));
				return;
			}
			GEngine->Exec(World, *FString::Printf(TEXT("DCC.Supercan %s"), *Action.RightChop(9)));
		}
		return;
	}

	if (Action.StartsWith(TEXT("travel:")))
	{
		UWorld* World = GetWorld();
		if (World && World->GetNetMode() != NM_Client)
		{
			DCCArcade::Travel(World, FName(*Action.RightChop(7)));
		}
		return;
	}

	if (Action.StartsWith(TEXT("reinstate:")))
	{
		UWorld* World = GetWorld();
		const FString Key = Action.RightChop(10);
		if (!World || World->GetNetMode() == NM_Client)
		{
			return;
		}
		if (AuditArmed != TEXT("|re") + Key || World->GetRealTimeSeconds() >= AuditArmedUntil)
		{
			AuditArmed = TEXT("|re") + Key;
			AuditArmedUntil = World->GetRealTimeSeconds() + 5.0;
			return;
		}
		AuditArmed.Reset();
		AdminMarksAt = -100.0;
		FString Why;
		ShowNotice(FText::FromString(DCCSave::Reinstate(World, Key, Why)
			? FString::Printf(TEXT("%s's account is back as it was, and the mark is gone."), *Key)
			: FString::Printf(TEXT("Could not reinstate %s: %s."), *Key, *Why)));
		return;
	}

	if (Action == TEXT("resetall") || Action.StartsWith(TEXT("reset:")))
	{
		UWorld* World = GetWorld();
		if (!World || World->GetNetMode() == NM_Client)
		{
			return;
		}
		const bool bAll = Action == TEXT("resetall");
		const FString Key = bAll ? FString() : Action.RightChop(6);
		const FString Arm = bAll ? FString(TEXT("|all")) : TEXT("|") + Key;
		if (AuditArmed != Arm || World->GetRealTimeSeconds() >= AuditArmedUntil)
		{
			AuditArmed = Arm;
			AuditArmedUntil = World->GetRealTimeSeconds() + 5.0;
			return;
		}
		AuditArmed.Reset();
		AdminSaveKeysAt = -100.0;
		if (bAll)
		{
			const int32 Count = DCCSave::ResetAll(World);
			ShowNotice(FText::FromString(FString::Printf(TEXT("All progress reset (%d crawlers). Everyone is going to the Den, fresh."), Count)));
			return;
		}
		bool bInPlay = false;
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			bInPlay |= It->GetPlayerState() && It->GetPlayerState()->GetPlayerName() == Key;
		}
		DCCSave::ResetCrawler(World, Key);
		ShowNotice(FText::FromString(bInPlay
			? FString::Printf(TEXT("%s reset. They are playing now: they start over at the next game load."), *Key)
			: FString::Printf(TEXT("%s reset. They start over next time they play."), *Key)));
		return;
	}

	if (Action == TEXT("refill"))
	{
		Crawler->DCCRefill();
		ShowNotice(NSLOCTEXT("DCC", "AdmRefill", "Topped up."));
		return;
	}

	if (Action == TEXT("levelup"))
	{
		Crawler->Server_AdminLevelUp();
		return;
	}

	if (Action == TEXT("gold100"))
	{
		Crawler->Server_AdminAddGold(100);
		ShowNotice(NSLOCTEXT("DCC", "AdmGold", "+100 gold."));
		return;
	}

	if (Action == TEXT("clear"))
	{
		Crawler->Server_AdminClearHostiles();
		return;
	}

	if (Action == TEXT("gauntletstart") || Action == TEXT("gauntletreset"))
	{
		// Nearest to the admin, not "the only one" - lets a second gauntlet
		// exist later (a harder one, say) without this action becoming
		// ambiguous. Runs through the same Server_ RPC pattern as every
		// other admin action here rather than calling StartGauntlet/
		// ResetGauntlet directly, since HandleAdminAction executes on
		// whichever client pressed the button and gauntlets are server-
		// authoritative like every other encounter.
		Crawler->Server_AdminGauntlet(Action == TEXT("gauntletreset"));
		return;
	}

	if (Action == TEXT("nopvp"))
	{
		const ADCCGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADCCGameState>() : nullptr;
		const bool bOff = !(GS && GS->bNoPvp);
		Crawler->Server_AdminSetNoPvp(bOff);
		ShowNotice(bOff ? NSLOCTEXT("DCC", "AdmNoPvp", "PvP off: players can't hurt each other.") : NSLOCTEXT("DCC", "AdmPvp", "PvP back on."));
		return;
	}

	if (Action == TEXT("invuln"))
	{
		const bool bNow = Crawler->Stats && Crawler->Stats->bInvulnerable;
		Crawler->Server_AdminSetInvulnerable(!bNow);
		return;
	}

	if (Action.StartsWith(TEXT("skill:")))
	{
		// Rank 3 rather than 1, so a granted skill is immediately usable instead
		// of failing its checks and looking broken.
		Crawler->DCCGrantSkill(Action.RightChop(6), 3);
		return;
	}

	if (Action.StartsWith(TEXT("equip:")))
	{
		Crawler->DCCEquip(Action.RightChop(6));
		return;
	}

	if (Action.StartsWith(TEXT("spawn:")) || Action.StartsWith(TEXT("spawnally:")))
	{
		const bool bAsAlly = Action.StartsWith(TEXT("spawnally:"));
		const FString Which = bAsAlly ? Action.RightChop(10) : Action.RightChop(6);

		UClass* Resolved = nullptr;

		if (Which == TEXT("DebtEater"))          { Resolved = ADCCEnemyCharacter_DebtEater::StaticClass(); }
		else if (Which == TEXT("Voldemortgage")) { Resolved = ADCCEnemyCharacter_Voldemortgage::StaticClass(); }
		else if (Which == TEXT("TestBoss"))      { Resolved = ADCCEnemyCharacter_TestBoss::StaticClass(); }
		else if (Which == TEXT("NuclearDad"))    { Resolved = ADCCEnemy_NuclearDad::StaticClass(); }
		else if (Which == TEXT("NuclearMom"))    { Resolved = ADCCEnemy_NuclearMom::StaticClass(); }
		else if (Which == TEXT("NuclearKid"))    { Resolved = ADCCEnemy_NuclearKid::StaticClass(); }
		else if (Which == TEXT("Crowd"))         { Resolved = ADCCCrowdCrawler::StaticClass(); }
		else if (Which == TEXT("HockeyWings"))   { Resolved = ADCCAlly_HockeyWings::StaticClass(); }
		else if (Which == TEXT("Vaughn"))        { Resolved = ADCCAlly_Vaughn::StaticClass(); }
		else if (Which == TEXT("Beholder"))      { Resolved = ADCCEnemyCharacter_Beholder::StaticClass(); }
		else if (Which == TEXT("Thornback"))     { Resolved = ADCCEnemyCharacter_Thornback::StaticClass(); }
		else if (Which == TEXT("UnclaimedProperty")) { Resolved = ADCCEnemyCharacter_UnclaimedProperty::StaticClass(); }
		else if (Which == TEXT("BreakRoomMold")) { Resolved = ADCCEnemyCharacter_BreakRoomMold::StaticClass(); }
		else if (Which == TEXT("ShellCompany"))  { Resolved = ADCCEnemyCharacter_ShellCompany::StaticClass(); }
		else if (Which == TEXT("LegacySystem"))  { Resolved = ADCCEnemyCharacter_LegacySystem::StaticClass(); }
		else if (Which == TEXT("Reconciliation")) { Resolved = ADCCEnemyCharacter_Reconciliation::StaticClass(); }
		else if (Which == TEXT("SurveyDrone"))   { Resolved = ADCCEnemyCharacter_SurveyDrone::StaticClass(); }
		else if (Which == TEXT("InternManager")) { Resolved = ADCCEnemyCharacter_InternManager::StaticClass(); }
		else if (Which == TEXT("Notary"))        { Resolved = ADCCEnemyCharacter_Notary::StaticClass(); }
		else if (Which == TEXT("Escalation"))    { Resolved = ADCCEnemyCharacter_EscalationSpecialist::StaticClass(); }

		// Says so rather than silently doing nothing, which is the failure mode
		// this whole panel exists to get away from.
		if (!Resolved)
		{
			ShowNotice(FText::Format(
				NSLOCTEXT("DCC", "AdmNoClass", "No spawnable class called '{0}'."),
				FText::FromString(Which)));
			return;
		}

		Crawler->Server_AdminSpawn(Resolved, bAsAlly);
		return;
	}
}

namespace
{
	// Five tabs (2026-11-21, Zoe: "make it a little less over-engineered"). The bag is on CHARACTER under your gear,
	// the party list is on SOCIAL, and the feed's toggles are in SETTINGS. The other pages still exist and still draw
	// if something opens them; they are just not on the bar.
	// INVENTORY is back (2026-11-28, Zoe: "after testing a bit more, inventory is needed"), as a full page of its own.
	const EDCCMenuTab ShownTabs[] = { EDCCMenuTab::Character, EDCCMenuTab::Skills, EDCCMenuTab::Inventory, EDCCMenuTab::Social, EDCCMenuTab::Crawlers,
		EDCCMenuTab::Quests, EDCCMenuTab::Skins, EDCCMenuTab::Achievements, EDCCMenuTab::Settings };
}

void ADCCHUD::CycleMenuTab(int32 Delta)
{
	// Walk the five tabs on the bar, skipping any not issued yet.
	const int32 Count = UE_ARRAY_COUNT(ShownTabs);
	const int32 Step = Delta >= 0 ? 1 : -1;
	int32 At = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		At = ShownTabs[i] == MenuTab ? i : At;
	}
	for (int32 Tries = 0; Tries < Count; ++Tries)
	{
		At = ((At + Step) % Count + Count) % Count;
		if (IsMenuTabUnlocked(ShownTabs[At]))
		{
			break;
		}
	}
	MenuTab = ShownTabs[At];

	// Selection belongs to the Achievements page; carrying it to another tab
	// would leave a card open over content it does not describe.
	SelectedAchievementId = NAME_None;
}

namespace
{
	const TCHAR* MenuTabName(EDCCMenuTab Tab)
	{
		switch (Tab)
		{
		case EDCCMenuTab::Character:    return TEXT("CHARACTER");
		case EDCCMenuTab::Skills:       return TEXT("SKILLS");
		case EDCCMenuTab::Inventory:    return TEXT("INVENTORY");
		case EDCCMenuTab::Party:        return TEXT("PARTY");
		case EDCCMenuTab::Talk:         return TEXT("TALK");
		case EDCCMenuTab::Achievements: return TEXT("ACHIEVEMENTS");
		case EDCCMenuTab::Feed:         return TEXT("FEED");
		case EDCCMenuTab::Chatter:      return TEXT("CHATTER");
		case EDCCMenuTab::Allies:       return TEXT("ALLIES");
		case EDCCMenuTab::Whispers:     return TEXT("WHISPERS");
		case EDCCMenuTab::Settings:     return TEXT("SETTINGS");
		case EDCCMenuTab::Social:       return TEXT("SOCIAL");
		case EDCCMenuTab::Crawlers:     return TEXT("CRAWLERS");
		case EDCCMenuTab::Skins:        return TEXT("SKINS");
		case EDCCMenuTab::Quests:       return TEXT("QUESTS");
		default:                        return TEXT("");
		}
	}
}

float ADCCHUD::DrawMenuTabs(float X, float Y)
{
	float TabX = X;

	// The panel itself is a fixed 460px wide (see DrawHUD's own backing
	// DrawRect) - this project grew from four tabs to ten without anyone
	// re-checking whether a single row still fit, and for a while now it
	// has not: the row ran well past the panel's own right edge with
	// nothing to stop it. 420 matches the RowWidth constant used everywhere
	// else in this panel (DrawAchievements, DrawParty, etc.), so tabs wrap
	// at the same boundary every other row in this menu already respects.
	constexpr float MaxRowWidth = 420.0f;
	const float RowStartX = X;

	for (const EDCCMenuTab Tab : ShownTabs)
	{
		const int32 Index = static_cast<int32>(Tab);
		const FString Label = MenuTabName(Tab);
		if (Label.IsEmpty())
		{
			continue;
		}
		const bool bActive = Tab == MenuTab;

		// Width from the label rather than a fixed step, so renaming a tab cannot
		// silently overlap its neighbour.
		float TextW = 0.0f;
		float TextH = 0.0f;
		GetTextSize(Label, TextW, TextH);

		const float BoxW = TextW + 18.0f;

		// Wrap to a new row rather than letting the tab bar run off the
		// panel - the whole point of a tab bar is being visible at a glance.
		if (TabX != RowStartX && (TabX - RowStartX) + BoxW > MaxRowWidth)
		{
			TabX = RowStartX;
			Y += LineHeight + 4.0f;
		}

		// Registered every frame, like the achievement rows. The name is the tab
		// index so NotifyHitBoxClick can route it without a second lookup table.
		AddUiHitBox(FVector2D(TabX, Y - 2.0f), FVector2D(BoxW, LineHeight + 4.0f),
			FName(*FString::Printf(TEXT("Tab_%d"), Index)), /*bConsumesInput=*/true, /*Priority=*/2);

		if (bActive)
		{
			DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f), TabX, Y - 2.0f, BoxW, LineHeight + 4.0f);
		}

		DrawText(Label, bActive ? HeadingColour : DimColour, TabX + 9.0f, Y);
		if (GuideStep == 2 && Tab == EDCCMenuTab::Character && GetWorld())
		{
			const float Pulse = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetRealTimeSeconds() * 6.0f);
			DrawRect(FLinearColor(1.0f, 0.15f, 0.1f, 0.6f + 0.4f * Pulse), TabX + BoxW - 7.0f, Y - 6.0f, 10.0f, 10.0f);
		}
		TabX += BoxW + 4.0f;
	}

	Y += LineHeight + 6.0f;

	// A rule under the tabs, so the page below reads as belonging to one of them.
	DrawRect(FLinearColor(0.42f, 0.44f, 0.52f, 0.55f), X, Y, 420.0f, 1.0f);
	Y += 6.0f;

	// The rare things that used to have keys of their own (2026-11-16: O, F2, F3, K, L), as buttons.
	{
		TArray<TPair<FString, FString>> Buttons;
		FString ArmedHint;
		GetQuickActions(Buttons, ArmedHint);
		float BX = X;
		for (const TPair<FString, FString>& B : Buttons)
		{
			float TW = 0.0f, TH = 0.0f;
			GetTextSize(B.Key, TW, TH);
			const float BW = TW + 14.0f;
			if (BX != X && (BX - X) + BW > MaxRowWidth)
			{
				BX = X;
				Y += LineHeight + 6.0f;
			}
			DrawRect(FLinearColor(0.30f, 0.32f, 0.42f, 0.7f), BX, Y - 1.0f, BW, LineHeight + 2.0f);
			DrawRect(FLinearColor(0.05f, 0.06f, 0.10f, 0.95f), BX + 1.0f, Y, BW - 2.0f, LineHeight);
			DrawText(B.Key, FLinearColor(0.85f, 0.88f, 1.0f), BX + 7.0f, Y);
			AddUiHitBox(FVector2D(BX, Y - 1.0f), FVector2D(BW, LineHeight + 2.0f), FName(*(FString(TEXT("Quick|")) + B.Value)), true, 2);
			BX += BW + 5.0f;
		}
		Y += LineHeight + 8.0f;
		if (!ArmedHint.IsEmpty())
		{
			DrawText(ArmedHint, DimColour, X, Y);
			Y += LineHeight + 4.0f;
		}
	}

	return Y + 6.0f;
}

void ADCCHUD::GetQuickActions(TArray<TPair<FString, FString>>& Buttons, FString& OutHint) const
{
	// The rare things that used to have keys of their own (2026-11-16: O, F2, F3, K, L), as buttons. Drawn on the
	// Canvas menu's top row and, since 2026-11-28, under the Steel menu's tabs.
	const bool bCanLeave = DCCArcade::CanLeaveForLobby(GetWorld());
	const AGameStateBase* MenuState = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	const UClass* MenuMode = MenuState ? MenuState->GameModeClass.Get() : nullptr;
	const FString MenuModeName = MenuMode ? MenuMode->GetName() : FString();
	const bool bSafeRoom = !bCanLeave && MenuModeName.Contains(TEXT("Lobby"));
	const bool bArmed = GetWorld() && GetWorld()->GetRealTimeSeconds() < BailArmedUntil;
	Buttons.Reset();
	Buttons.Emplace(TEXT("LOOT BOXES"), TEXT("Loot"));
	Buttons.Emplace(TEXT("PARTY"), TEXT("Party"));
	Buttons.Emplace(TEXT("CHAT"), TEXT("Chat"));
	Buttons.Emplace(TEXT("POSE BENCH"), TEXT("Bench"));
	// Only with a summoned ally out (2026-12-05): with none, the button did nothing but say they went home.
	{
		const ADCCCharacterBase* Me = GetOwningCrawler();
		bool bHasSummon = false;
		for (TActorIterator<ADCCSummonedAlly> It(GetWorld()); Me && It; ++It)
		{
			if (It->PartyLeader == Me && It->IsAlive())
			{
				bHasSummon = true;
				break;
			}
		}
		if (bHasSummon)
		{
			Buttons.Emplace(TEXT("SEND ALLIES HOME"), TEXT("AlliesHome"));
		}
	}
	Buttons.Emplace(TEXT("OPEN MIC WEEK"), TEXT("Event"));
	if (bSafeRoom)
	{
		Buttons.Emplace(bArmed ? FString(TEXT("GO NOW")) : FString(TEXT("OLD LOBBY")), TEXT("OldLobby"));
	}
	if (bCanLeave)
	{
		Buttons.Emplace(bArmed ? FString(TEXT("LEAVE NOW")) : FString(TEXT("SAFE ROOM")), TEXT("Bail"));
	}
	// The way out of the whole game, where everyone looks (2026-12-04, Zoe: "for the whole game we need a menu to close and
	// exit"). It used to be only under PARTY. Saving happens on the way out (ADCCCharacterBase::EndPlay).
	const double RealNow = GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.0;
	const bool bQuitArmed = RealNow < QuitArmedUntil;
	const bool bMenuArmed = RealNow < MainMenuArmedUntil;
	Buttons.Emplace(bMenuArmed ? FString(TEXT("MAIN MENU NOW")) : FString(TEXT("MAIN MENU")), TEXT("MainMenu"));
	Buttons.Emplace(bQuitArmed ? FString(TEXT("QUIT NOW")) : FString(TEXT("QUIT GAME")), TEXT("QuitGame"));
	if (bQuitArmed || bMenuArmed)
	{
		const bool bHosting = GetWorld() && GetWorld()->GetNetMode() == NM_ListenServer;
		OutHint = FString(bQuitArmed ? TEXT("Click QUIT NOW to close the game.") : TEXT("Click MAIN MENU NOW to leave for the main menu."))
			+ (bHosting ? TEXT(" You are hosting: everyone else is dropped too.") : TEXT(""));
		return;
	}
	OutHint = bArmed && bCanLeave ? FString(TEXT("Click again. Everyone goes back to the Safe Room."))
		: bArmed && bSafeRoom ? FString(TEXT("Click again. Everyone goes to the old lobby.")) : FString();
}

float ADCCHUD::DrawEquipment(float X, float Y, ADCCCharacterBase* Crawler)
{
	UDCCEquipmentComponent* Equipment = Crawler ? Crawler->Equipment : nullptr;

	DrawText(TEXT("EQUIPPED"), HeadingColour, X, Y);
	Y += LineHeight;

	if (!Equipment)
	{
		DrawText(TEXT("  (none)"), DimColour, X, Y);
		return Y + LineHeight;
	}

	static const TCHAR* SlotNames[] = { TEXT("Main Hand"), TEXT("Off Hand"), TEXT("Head"), TEXT("Body"), TEXT("Trinket"),
		TEXT("Back"), TEXT("Pauldrons"), TEXT("Numbers"), TEXT("Aura"), TEXT("Outfit") };
	static_assert(UE_ARRAY_COUNT(SlotNames) == int32(EDCCEquipmentSlot::MAX), "one name per equipment slot");

	for (int32 Index = 0; Index < static_cast<int32>(EDCCEquipmentSlot::MAX); ++Index)
	{
		const EDCCEquipmentSlot Slot = static_cast<EDCCEquipmentSlot>(Index);
		const FName ItemId = Equipment->GetEquippedId(Slot);
		FDCCEquipmentDef Def;
		const bool bHas = !ItemId.IsNone() && Equipment->FindItem(ItemId, Def);

		const FString Name = bHas ? Def.DisplayName.ToString() : TEXT("empty");
		DrawText(FString::Printf(TEXT("%s"), SlotNames[Index]), bHas ? HeadingColour : DimColour, X, Y);

		if (bHas)
		{
			float TW = 0.0f, TH = 0.0f;
			const FString Button = TEXT("UNEQUIP");
			GetTextSize(Button, TW, TH);
			const float BW = TW + 14.0f;
			const float BX = X + 420.0f - BW;
			DrawRect(FLinearColor(0.30f, 0.32f, 0.42f, 0.7f), BX, Y - 1.0f, BW, LineHeight + 2.0f);
			DrawRect(FLinearColor(0.05f, 0.06f, 0.10f, 0.95f), BX + 1.0f, Y, BW - 2.0f, LineHeight);
			DrawText(Button, FLinearColor(0.95f, 0.86f, 0.45f), BX + 7.0f, Y);
			AddUiHitBox(FVector2D(BX, Y - 1.0f), FVector2D(BW, LineHeight + 2.0f),
				FName(*FString::Printf(TEXT("Off|%d"), Index)), true, 3);
			DrawText(Name, BodyColour, X + 92.0f, Y);
		}
		else
		{
			DrawText(TEXT("empty"), DimColour, X + 92.0f, Y);
		}
		Y += LineHeight;

		if (bHas)
		{
			TArray<FString> Bits;
			auto AddBonus = [&Bits](int32 Amount, const TCHAR* Label)
			{
				if (Amount != 0) { Bits.Add(FString::Printf(TEXT("%+d %s"), Amount, Label)); }
			};
			AddBonus(Def.BonusStrength, TEXT("Str"));
			AddBonus(Def.BonusIntelligence, TEXT("Int"));
			AddBonus(Def.BonusConstitution, TEXT("Con"));
			AddBonus(Def.BonusDexterity, TEXT("Dex"));
			AddBonus(Def.BonusCharisma, TEXT("Cha"));
			if (Def.WeaponDamageDie > 0) { Bits.Add(FString::Printf(TEXT("d%d"), Def.WeaponDamageDie)); }
			if (Def.EvadeBonus != 0) { Bits.Add(FString::Printf(TEXT("%+d Evade"), Def.EvadeBonus)); }
			DrawText(Bits.Num() > 0 ? FString::Join(Bits, TEXT(", ")) : TEXT("no listed bonus"), DimColour, X + 92.0f, Y);
			Y += LineHeight;
		}
	}

	return Y;
}

float ADCCHUD::DrawParty(float X, float Y, ADCCCharacterBase* Crawler)
{
	DrawText(TEXT("Party"), HeadingColour, X, Y);
	Y += LineHeight;

	UWorld* World = GetWorld();
	if (!World)
	{
		return Y;
	}

	int32 Count = 0;

	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		ADCCCharacterBase* Other = *It;

		// Everyone on your side except you. Befriended NPCs and other players
		// both qualify - from the party panel's point of view there is no
		// difference between a recruited ally and a second crawler.
		if (!Other || Other == Crawler || !Other->IsCrawler())
		{
			continue;
		}

		const FString Name = Other->DisplayName.IsEmpty()
			? Other->GetActorNameOrLabel()
			: Other->DisplayName.ToString();

		FString State;
		if (!Other->IsAlive())
		{
			State = TEXT("DOWN");
		}
		else if (Other->IsBefriended())
		{
			State = TEXT("with you");
		}
		else
		{
			State = TEXT("nearby");
		}

		const UDCCStatsComponent* OtherStats = Other->Stats;
		const FString Health = OtherStats
			? FString::Printf(TEXT("%d%%"), FMath::RoundToInt(OtherStats->GetHealthFraction() * 100.0f))
			: FString(TEXT("?"));

		const float Distance = FVector::Dist(Crawler->GetActorLocation(), Other->GetActorLocation());

		DrawText(FString::Printf(TEXT("  %-12s %-9s %-8s %.0fm"),
			*Name, *State, *Health, Distance / 100.0f),
			Other->IsAlive() ? BodyColour : DimColour, X, Y);
		Y += LineHeight;
		++Count;
	}

	if (Count == 0)
	{
		DrawText(TEXT("  Nobody. The audience finds this relatable."), DimColour, X, Y);
		Y += LineHeight;
	}

	Y += SectionGap;
	Y = DrawChannelMessages(X, Y, EDCCChatChannel::Party, Crawler, 6);
	Y = DrawChatSendRow(X, Y, EDCCChatChannel::Party, Crawler, TEXT("Party"));

	return Y;
}

float ADCCHUD::DrawTalk(float X, float Y, ADCCCharacterBase* Crawler)
{
	DrawText(TEXT("Talk  -  pick a name to talk"), HeadingColour, X, Y);
	Y += LineHeight;

	ChatCandidates.Reset();

	UWorld* World = GetWorld();
	if (!Crawler || !World)
	{
		return Y;
	}

	TArray<ADCCCharacterBase*> Nearby;

	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		ADCCCharacterBase* Candidate = *It;

		// Same gate Server_PerformInteraction itself enforces - not hostile,
		// alive, in range - so nothing listed here is a guaranteed no-op once
		// clicked. Corpses and downed allies belong to the Party/Loot flows,
		// not a conversation, so IsAlive() is checked here rather than left to
		// the server.
		if (!Candidate || Candidate == Crawler || !Candidate->IsAlive() || Candidate->IsHostileTo(Crawler))
		{
			continue;
		}

		if (FVector::Dist(Crawler->GetActorLocation(), Candidate->GetActorLocation()) > Crawler->InteractionRange)
		{
			continue;
		}

		Nearby.Add(Candidate);
	}

	if (Nearby.IsEmpty())
	{
		DrawText(TEXT("  (nobody friendly close enough to talk to)"), DimColour, X, Y);
		return Y + LineHeight;
	}

	Nearby.Sort([Crawler](const ADCCCharacterBase& A, const ADCCCharacterBase& B)
	{
		return FVector::DistSquared(Crawler->GetActorLocation(), A.GetActorLocation())
			< FVector::DistSquared(Crawler->GetActorLocation(), B.GetActorLocation());
	});

	constexpr float RowWidth = 420.0f;

	for (int32 Index = 0; Index < Nearby.Num(); ++Index)
	{
		ADCCCharacterBase* Candidate = Nearby[Index];
		ChatCandidates.Add(Candidate);

		const bool bTalkingToThem = Crawler->GetInteractionTarget() == Candidate;

		AddUiHitBox(FVector2D(X, Y), FVector2D(RowWidth, LineHeight),
			FName(*FString::Printf(TEXT("Talk_%d"), Index)), /*bConsumesInput=*/true, /*Priority=*/1);

		if (bTalkingToThem)
		{
			DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.85f), X - 4.0f, Y - 1.0f, RowWidth, LineHeight);
		}

		const FString Name = Candidate->DisplayName.IsEmpty()
			? Candidate->GetActorNameOrLabel()
			: Candidate->DisplayName.ToString();

		DrawText(FString::Printf(TEXT("  %s"), *Name),
			bTalkingToThem ? HeadingColour : BodyColour, X, Y);
		Y += LineHeight;
	}

	// The conversation itself is DrawInteractionMenu, already drawn every frame
	// regardless of which Tab page is open - clicking a row above just sets
	// InteractionTarget, the same thing aiming at someone and pressing E does.
	return Y;
}

void ADCCHUD::DrawQuestTracker()
{
	if (!Canvas)
	{
		return;
	}

	// A named minigame shows only its own step. The Den, the front door and the
	// hub show the starter board. A live dungeon run shows that run's step.
	const ADCCArcadeArena* Arena = GetArcadeArena();
	FName GameId = NAME_None;
	if (Arena && !Arena->GetGameId().IsNone())
	{
		GameId = Arena->GetGameId();
	}
	else if (ADCCTaleFloor::IsRunLive(GetWorld()))
	{
		GameId = TEXT("Crawler");
	}

	const APlayerState* State = PlayerOwner ? PlayerOwner->PlayerState : nullptr;
	TArray<DCCArcade::FBoardStep> Steps;
	DCCArcade::BoardSteps(State, GameId, Steps);

	// Floor quests belong to the dungeon only: not to a shift in the city, and not to the Safe Room, where they used to
	// show leftover dungeon onboarding ("Orientation: reach the orientation point").
	const bool bFloorQuests = GameId == TEXT("Crawler") || (!Arena && GameId.IsNone());

	// The arcade gets one line, not a checklist (2026-11-21, Zoe: less text): "NEXT  <series>: <step>", small, top
	// right, in the Safe Room only. Inside a game the game's own strip says what matters.
	if (Arena && !bFloorQuests)
	{
		if (!Arena->GetGameId().IsNone() || !GEngine)
		{
			return;
		}
		UFont* Small = GEngine->GetSmallFont();
		FString Next;
		if (const ADCCCharacterBase* Crawler = GetOwningCrawler())
		{
			if (const UDCCAchievementComponent* Ach = UDCCAchievementComponent::Find(const_cast<ADCCCharacterBase*>(Crawler)))
			{
				TArray<FName> Pending;
				Ach->GetPendingRewardIds(Pending);
				if (Pending.Num() > 0)
				{
					FString Title = Pending[0].ToString();
					TArray<FDCCAchievementDef> Visible;
					Ach->GetVisibleAchievements(Visible);
					for (const FDCCAchievementDef& Def : Visible)
					{
						if (Def.AchievementId == Pending[0])
						{
							Title = Def.DisplayName.ToString();
							break;
						}
					}
					Next = FString::Printf(TEXT("OPEN   %s"), *Title);
				}
			}
		}
		if (Next.IsEmpty())
		{
			if (Steps.IsEmpty())
			{
				return;
			}
			Next = FString::Printf(TEXT("CLEAR   %s: %s"), *Steps[0].Line, *Steps[0].Now);
		}
		float NW = 0.0f, NH = 0.0f;
		GetTextSize(Next, NW, NH, Small, 1.0f);
		const float NX = Canvas->SizeX - NW - 40.0f, NY = 18.0f;
		DrawRect(FLinearColor(0.02f, 0.03f, 0.06f, 0.6f), NX - 12.0f, NY - 5.0f, NW + 24.0f, NH + 10.0f);
		const FString Tag = Next.StartsWith(TEXT("OPEN")) ? TEXT("OPEN") : TEXT("CLEAR");
		DrawText(Tag, HeadingColour, NX, NY, Small, 1.0f);
		float LW = 0.0f, LH = 0.0f;
		GetTextSize(Tag, LW, LH, Small, 1.0f);
		DrawText(Next.RightChop(Tag.Len()), BodyColour, NX + LW, NY, Small, 1.0f);
		return;
	}
	const UDCCQuestComponent* QuestLog = bFloorQuests ? UDCCQuestComponent::Get(this) : nullptr;
	TArray<FDCCQuestDef> Active;
	if (QuestLog)
	{
		QuestLog->GetActiveQuests(Active);
	}
	// An empty series still draws when the crawler has achievement-table rows. The return for
	// a truly blank card is below, after those rows are collected.

	struct FRow
	{
		FString Text;
		FLinearColor Colour;
	};
	TArray<FRow> Rows;
	UFont* Font = GEngine ? GEngine->GetSmallFont() : nullptr;
	constexpr float TextW = 400.0f;

	auto AddWrapped = [&](const FString& Text, const FLinearColor& Colour)
	{
		if (!Font || Text.IsEmpty())
		{
			Rows.Add({ Text, Colour });
			return;
		}
		int32 ContentStart = 0;
		while (ContentStart < Text.Len() && Text[ContentStart] == TEXT(' '))
		{
			++ContentStart;
		}
		const FString Indent = FString::ChrN(ContentStart, TEXT(' '));
		TArray<FString> Words;
		Text.Mid(ContentStart).ParseIntoArrayWS(Words);
		if (Words.IsEmpty())
		{
			Rows.Add({ Text, Colour });
			return;
		}
		FString Row = Indent;
		bool bAny = false;
		for (const FString& Word : Words)
		{
			const FString Try = bAny ? Row + TEXT(" ") + Word : Row + Word;
			float W = 0.0f, H = 0.0f;
			GetTextSize(Try, W, H, Font, 1.0f);
			if (W > TextW && bAny)
			{
				Rows.Add({ Row, Colour });
				Row = Indent + Word;
			}
			else
			{
				Row = Try;
				bAny = true;
			}
		}
		if (bAny)
		{
			Rows.Add({ Row, Colour });
		}
	};

	for (const DCCArcade::FBoardStep& Step : Steps)
	{
		Rows.Add({ Step.Line, HeadingColour });
		AddWrapped(FString::Printf(TEXT("  [ ] %s"), *Step.Now), BodyColour);
		if (!Step.Then.IsEmpty())
		{
			AddWrapped(FString::Printf(TEXT("      %s"), *Step.Then), DimColour);
		}
	}
	// The player's own table, under the clear lines (2026-11-26). Unopened rewards first.
	if (const ADCCCharacterBase* Crawler = GetOwningCrawler())
	{
		if (const UDCCAchievementComponent* Ach = UDCCAchievementComponent::Find(const_cast<ADCCCharacterBase*>(Crawler)))
		{
			TArray<FDCCAchievementDef> Visible;
			Ach->GetVisibleAchievements(Visible);
			int32 Shown = 0;
			for (const FDCCAchievementDef& Def : Visible)
			{
				if (Shown >= 4 || !Ach->IsUnlocked(Def.AchievementId))
				{
					continue;
				}
				bool bClaimed = true;
				for (const FDCCAchievementProgress& Entry : Ach->Progress)
				{
					if (Entry.AchievementId == Def.AchievementId)
					{
						bClaimed = Entry.bRewardClaimed;
						break;
					}
				}
				if (bClaimed)
				{
					continue;
				}
				AddWrapped(FString::Printf(TEXT("  [!] %s"), *Def.DisplayName.ToString()), HeadingColour);
				++Shown;
			}
			for (const FDCCAchievementDef& Def : Visible)
			{
				if (Shown >= 4 || Ach->IsUnlocked(Def.AchievementId))
				{
					continue;
				}
				const int32 Have = Ach->GetStatTotal(Def.Stat);
				AddWrapped(FString::Printf(TEXT("  [ ] %s  %d/%d"),
					*Def.DisplayName.ToString(), FMath::Min(Have, Def.Threshold), Def.Threshold), BodyColour);
				++Shown;
			}
		}
	}
	if (!Steps.IsEmpty() && !Active.IsEmpty())
	{
		Rows.Add({ FString(), FLinearColor::Transparent });
	}
	for (const FDCCQuestDef& Quest : Active)
	{
		Rows.Add({ Quest.Title.ToString(), HeadingColour });
		const FDCCQuestState* QuestState = QuestLog->FindState(Quest.QuestId);
		for (int32 Index = 0; Index < Quest.Objectives.Num(); ++Index)
		{
			const FDCCQuestObjective& Objective = Quest.Objectives[Index];
			if (Objective.bHidden)
			{
				continue;
			}
			const bool bComplete = QuestState && QuestState->Objectives.IsValidIndex(Index)
				&& QuestState->Objectives[Index].bComplete;
			const int32 Count = QuestState && QuestState->Objectives.IsValidIndex(Index)
				? QuestState->Objectives[Index].Count : 0;
			// The count is only shown when there is more than one to do.
			const FString Line = Objective.RequiredCount > 1
				? FString::Printf(TEXT("  %s %s  %d/%d"),
					bComplete ? TEXT("[X]") : TEXT("[ ]"),
					*Objective.Description.ToString(),
					FMath::Min(Count, Objective.RequiredCount), Objective.RequiredCount)
				: FString::Printf(TEXT("  %s %s"),
					bComplete ? TEXT("[X]") : TEXT("[ ]"),
					*Objective.Description.ToString());
			AddWrapped(Line, bComplete ? DimColour : BodyColour);
		}
	}

	float NearestDistance = TNumericLimits<float>::Max();
	FText NearestLabel;
	if (bFloorQuests)
	{
		if (const ADCCCharacterBase* Crawler = GetOwningCrawler())
		{
			if (UWorld* World = GetWorld())
			{
				for (TActorIterator<ADCCQuestMarker> It(World); It; ++It)
				{
					const ADCCQuestMarker* Marker = *It;
					if (!Marker || !Marker->IsMarkerActive())
					{
						continue;
					}
					const float Distance = FVector::Dist(Crawler->GetActorLocation(), Marker->GetGoalLocation());
					if (Distance < NearestDistance)
					{
						NearestDistance = Distance;
						NearestLabel = Marker->MarkerLabel;
					}
				}
			}
		}
	}
	const bool bShowMarker = NearestDistance < TNumericLimits<float>::Max();
	if (bShowMarker)
	{
		Rows.Add({ FString::Printf(TEXT("  -> %s  (%.0f m)"),
			*NearestLabel.ToString(), NearestDistance / 100.0f), HeadingColour });
	}
	if (Rows.IsEmpty())
	{
		return;
	}

	float PanelW = 280.0f;
	if (Font)
	{
		float TW = 0.0f, TH = 0.0f;
		GetTextSize(TEXT("ACHIEVEMENTS"), TW, TH, Font, 1.0f);
		PanelW = FMath::Max(PanelW, TW);
		for (const FRow& Row : Rows)
		{
			float W = 0.0f, H = 0.0f;
			GetTextSize(Row.Text, W, H, Font, 1.0f);
			PanelW = FMath::Max(PanelW, FMath::Min(W, TextW));
		}
	}
	PanelW += 8.0f;

	// Repo Rally already uses both top corners. The card sits mid-left there.
	const bool bKart = GameId == TEXT("Kart");
	const float X = bKart ? 24.0f : Canvas->SizeX - PanelW - 24.0f;
	float Y = bKart ? Canvas->SizeY * 0.40f : 28.0f;

	DrawRect(FLinearColor(0.02f, 0.03f, 0.06f, 0.72f),
		X - 12.0f, Y - 10.0f, PanelW + 24.0f, (Rows.Num() + 1) * LineHeight + 28.0f);
	DrawText(TEXT("ACHIEVEMENTS"), HeadingColour, X, Y, Font, 1.0f);
	Y += LineHeight + 4.0f;
	for (const FRow& Row : Rows)
	{
		if (!Row.Text.IsEmpty())
		{
			DrawText(Row.Text, Row.Colour, X, Y, Font, 1.0f);
		}
		Y += LineHeight;
	}
}

void ADCCHUD::DrawMeter(float X, float Y, float Width, float Height, float Fraction,
	const FLinearColor& Fill, const FString& Label)
{
	const float Clamped = FMath::Clamp(Fraction, 0.0f, 1.0f);

	// The empty track is always drawn at full width, so an empty bar still reads
	// as "this meter exists and it is empty" rather than as nothing at all.
	DrawRect(FLinearColor(0.03f, 0.04f, 0.07f, 0.80f), X - 2.0f, Y - 2.0f, Width + 4.0f, Height + 4.0f);
	DrawRect(FLinearColor(0.12f, 0.13f, 0.18f, 0.90f), X, Y, Width, Height);

	if (Clamped > 0.0f)
	{
		DrawRect(Fill, X, Y, Width * Clamped, Height);
	}

	DrawText(Label, BodyColour, X + Width + 10.0f, Y - 2.0f);
}

void ADCCHUD::DrawVitals(ADCCCharacterBase* Crawler)
{
	UDCCStatsComponent* Stats = Crawler ? Crawler->Stats : nullptr;
	if (!Stats)
	{
		return;
	}

	// Only when it matters (2026-11-21): below full, or hit in the last six seconds. A full bar at the top of every
	// game was one more thing reading at you.
	{
		const double Now = GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.0;
		if (Stats->CurrentHitPoints < LastSeenHitPoints)
		{
			HealthShownUntil = Now + 6.0;
		}
		LastSeenHitPoints = Stats->CurrentHitPoints;
		// Mana brings the bar up too (2026-12-07, Zoe: "you can't see mana anywhere ... you should be able to see it just
		// under your health bar"): below full, or spent in the last six seconds.
		if (Stats->CurrentManaPoints < LastSeenMana)
		{
			ManaShownUntil = Now + 6.0;
		}
		LastSeenMana = Stats->CurrentManaPoints;
		const bool bManaUp = Stats->MaxManaPoints > 0 && (Stats->CurrentManaPoints < Stats->MaxManaPoints || Now <= ManaShownUntil);
		bHealthBarUp = Stats->CurrentHitPoints < Stats->MaxHitPoints || Now <= HealthShownUntil || bManaUp;
	}
	// ---------------------------------------------------------------------
	// The segmented health bar, across the top.
	//
	// Ten blocks, whatever the hit point total is. Given the top of the screen
	// and real width because it is the single most important thing on screen -
	// and because blocks are countable at a glance from across a room, which a
	// percentage bar never is. That is the entire point of the mechanic.
	// ---------------------------------------------------------------------
	if (bHealthBarUp)
	{
		const float TotalW = FMath::Min(Canvas->SizeX * 0.62f, 760.0f);
		constexpr float SegH = 26.0f;
		constexpr float TopY = 22.0f;

		// Reddens as the row empties, so "hurt" and "nearly dead" differ without
		// anyone reading a number. This is the player's own bar specifically -
		// world-space bars over other characters pass a fixed allegiance colour
		// instead, since a colour that shifts with health would be impossible to
		// tell apart from "this is hostile" at a glance mid-fight.
		const int32 SegmentCountForLerp = Stats->GetRuleset() ? Stats->GetRuleset()->GetHealthSegmentCount() : 10;
		const int32 FullSegments = Stats->GetFullHealthSegments();
		const float HealthFraction = SegmentCountForLerp > 0
			? static_cast<float>(FullSegments) / SegmentCountForLerp : 0.0f;
		const FLinearColor FillColour = FMath::Lerp(
			FLinearColor(0.88f, 0.16f, 0.12f), FLinearColor(0.28f, 0.86f, 0.36f), HealthFraction);

		DrawSegmentedBar(Stats, Canvas->SizeX * 0.5f, TopY, TotalW, SegH, FillColour, /*bShowRegenGhost=*/true);

		// Mana: a thin blue bar right under the blocks, the same width.
		float LabelTop = TopY + SegH + 6.0f;
		FString HealthLabel = FString::Printf(TEXT("%d / %d"), FMath::Max(0, Stats->CurrentHitPoints), Stats->MaxHitPoints);
		if (Stats->ShieldPoints > 0)
		{
			HealthLabel += FString::Printf(TEXT("  +%d shield"), Stats->ShieldPoints);
		}
		if (Stats->MaxManaPoints > 0)
		{
			const float ManaY = TopY + SegH + 4.0f;
			const float ManaX = Canvas->SizeX * 0.5f - TotalW * 0.5f;
			constexpr float ManaH = 8.0f;
			DrawRect(FLinearColor(0.02f, 0.03f, 0.08f, 0.85f), ManaX, ManaY, TotalW, ManaH);
			DrawRect(FLinearColor(0.30f, 0.55f, 0.95f, 0.95f), ManaX, ManaY, TotalW * FMath::Clamp(Stats->GetManaFraction(), 0.0f, 1.0f), ManaH);
			LabelTop = ManaY + ManaH + 3.0f;
			HealthLabel = FString::Printf(TEXT("HP %d / %d     MP %d / %d"), FMath::Max(0, Stats->CurrentHitPoints), Stats->MaxHitPoints,
				Stats->CurrentManaPoints, Stats->MaxManaPoints);
		}

		float LabelW = 0.0f, LabelH = 0.0f;
		GetTextSize(HealthLabel, LabelW, LabelH, GEngine->GetMediumFont(), 1.0f);

		DrawText(HealthLabel, BodyColour,
			Canvas->SizeX * 0.5f - LabelW * 0.5f, LabelTop, GEngine->GetMediumFont(), 1.0f);
	}

	constexpr float BarW = 240.0f;
	constexpr float BarH = 16.0f;

	const float X = 24.0f;
	if (GetArcadeArena())
	{
		// The minigames show health only, no level. Mana is under the health bar at the top (2026-12-07).
		return;
	}
	float Y = Canvas->SizeY - 132.0f;

	if (Stats->MaxManaPoints > 0)
	{
		DrawMeter(X, Y, BarW, BarH, Stats->GetManaFraction(), FLinearColor(0.30f, 0.55f, 0.95f),
			FString::Printf(TEXT("MP  %d / %d"), Stats->CurrentManaPoints, Stats->MaxManaPoints));
		Y += BarH + 8.0f;
	}

	// At the tutorial cap the XP numbers stop meaning anything, so say so
	// rather than showing a full bar that never moves and letting the player
	// wonder whether progression is broken.
	const FString ExperienceLabel = Stats->IsAtMaxLevel()
		? FString::Printf(TEXT("LVL %d   MAX"), Stats->Level)
		: FString::Printf(TEXT("LVL %d   %d / %d XP"),
			Stats->Level, Stats->ExperiencePoints, Stats->ExperienceToNextLevel);

	DrawMeter(X, Y, BarW, BarH * 0.6f, Stats->GetExperienceFraction(),
		Stats->IsAtMaxLevel() ? FLinearColor(0.55f, 0.55f, 0.55f) : FLinearColor(0.85f, 0.70f, 0.25f),
		ExperienceLabel);
}

void ADCCHUD::DrawSegmentedBar(UDCCStatsComponent* Stats, float CenterX, float TopY,
	float TotalWidth, float SegmentHeight, const FLinearColor& FillColour, bool bShowRegenGhost)
{
	if (!Stats)
	{
		return;
	}

	UDCCRuleset* Ruleset = Stats->GetRuleset();
	const int32 SegmentCount = Ruleset ? Ruleset->GetHealthSegmentCount() : 10;
	if (SegmentCount <= 0)
	{
		return;
	}

	constexpr float Gap = 5.0f;
	const float SegW = (TotalWidth - (Gap * (SegmentCount - 1))) / SegmentCount;
	const float StartX = CenterX - TotalWidth * 0.5f;

	const int32 FullSegments = Stats->GetFullHealthSegments();
	const float PartialFraction = Stats->GetPartialHealthSegmentFraction();

	// How far the partial block will refill on its own. Drawn as a dim ghost so
	// the player can see what is coming back versus what is genuinely gone -
	// which is the difference the mechanic is built on. Skipped for the mini
	// world-space bars: the detail is real but illegible at that size, and
	// costs a DrawRect per nearby character for something nobody could read.
	const float RegenFraction = Stats->IsRegenSuppressed() ? PartialFraction : 1.0f;

	DrawRect(FLinearColor(0.02f, 0.03f, 0.06f, 0.70f),
		StartX - 8.0f, TopY - 8.0f, TotalWidth + 16.0f, SegmentHeight + 16.0f);

	for (int32 Index = 0; Index < SegmentCount; ++Index)
	{
		const float SegX = StartX + Index * (SegW + Gap);

		// Empty socket first, so a lost block still reads as a block rather
		// than as absence.
		DrawRect(FLinearColor(0.10f, 0.11f, 0.15f, 0.95f), SegX, TopY, SegW, SegmentHeight);

		if (Index < FullSegments)
		{
			DrawRect(FillColour, SegX, TopY, SegW, SegmentHeight);
		}
		else if (Index == FullSegments && PartialFraction > 0.0f)
		{
			if (bShowRegenGhost && RegenFraction > PartialFraction)
			{
				DrawRect(FLinearColor(0.30f, 0.45f, 0.35f, 0.55f),
					SegX, TopY, SegW * RegenFraction, SegmentHeight);
			}

			DrawRect(FLinearColor(0.85f, 0.70f, 0.20f), SegX, TopY, SegW * PartialFraction, SegmentHeight);
		}
	}

	// A shield (2026-12-08): a pale blue frame round the whole bar, and a strip along its top as long as the shield is
	// against full health, so it reads as "on top of" the blocks, not part of them.
	if (Stats->ShieldPoints > 0 && Stats->MaxHitPoints > 0)
	{
		const FLinearColor Shield(0.55f, 0.85f, 1.0f, 0.95f);
		const float Frame = SegmentHeight >= 12.0f ? 3.0f : 1.5f;
		DrawRect(Shield, StartX - 8.0f, TopY - 8.0f, TotalWidth + 16.0f, Frame);
		DrawRect(Shield, StartX - 8.0f, TopY + SegmentHeight + 8.0f - Frame, TotalWidth + 16.0f, Frame);
		DrawRect(Shield, StartX - 8.0f, TopY - 8.0f, Frame, SegmentHeight + 16.0f);
		DrawRect(Shield, StartX + TotalWidth + 8.0f - Frame, TopY - 8.0f, Frame, SegmentHeight + 16.0f);
		const float Share = FMath::Clamp(float(Stats->ShieldPoints) / Stats->MaxHitPoints, 0.0f, 1.0f);
		DrawRect(Shield, StartX, TopY, TotalWidth * Share, FMath::Max(2.0f, SegmentHeight * 0.3f));
	}
}

void ADCCHUD::DrawNearbyHealthBars(ADCCCharacterBase* Crawler)
{
	UWorld* World = GetWorld();
	if (!Crawler || !World || !PlayerOwner)
	{
		return;
	}

	// Bounded to what could plausibly be on screen and worth showing. This is
	// also what makes "only bars near me" true by construction, rather than a
	// widget that has to be told to stop rendering something far away - there is
	// nothing to cull because nothing outside this radius is ever considered.
	constexpr float MaxShowDistanceSquared = 2500.0f * 2500.0f;
	constexpr float MiniBarWidth = 70.0f;
	constexpr float MiniBarHeight = 6.0f;
	constexpr float HeadClearance = 30.0f;

	// In sight from the camera, not just in range (2026-12-07, Zoe: "I frequently see health bars all the way on the other
	// side of the mountain"): 25 m through solid rock is still 25 m. World geometry only; people never block the view.
	FVector Eye;
	FRotator EyeRot;
	PlayerOwner->GetPlayerViewPoint(Eye, EyeRot);
	auto InSight = [World, Crawler, &Eye](const FVector& At, const AActor* Target)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(DCCBarSight), false);
		Params.AddIgnoredActor(Crawler);
		Params.AddIgnoredActor(Target);
		FCollisionObjectQueryParams Solid;
		Solid.AddObjectTypesToQuery(ECC_WorldStatic);
		Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
		FHitResult Hit;
		return !World->LineTraceSingleByObjectType(Hit, Eye, At, Solid, Params);
	};

	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		ADCCCharacterBase* Candidate = *It;
		if (!Candidate || Candidate == Crawler || !Candidate->Stats || !Candidate->IsAlive() || !Candidate->ShowsHealthBar())
		{
			continue;
		}

		if (FVector::DistSquared(Crawler->GetActorLocation(), Candidate->GetActorLocation())
			> MaxShowDistanceSquared)
		{
			continue;
		}

		// Same range gate as the health bar itself: close enough to see a
		// mini bar over someone's head is close enough to count as "the fight
		// has started" for the purposes of the LEVEL BOSS card.
		CheckBossAnnouncement(Candidate);

		const float HalfHeight = Candidate->GetCapsuleComponent()
			? Candidate->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
		const FVector HeadLocation = Candidate->GetActorLocation()
			+ FVector(0.0f, 0.0f, HalfHeight + HeadClearance);

		FVector2D ScreenPos;
		if (!PlayerOwner->ProjectWorldLocationToScreen(HeadLocation, ScreenPos)
			|| !InSight(Candidate->GetActorLocation() + FVector(0.0f, 0.0f, HalfHeight * 0.6f), Candidate))
		{
			// Behind the camera or otherwise unprojectable - not merely off to
			// the side, which ProjectWorldLocationToScreen still resolves.
			continue;
		}

		// A flat allegiance tint, not the player-bar's health-lerp: a bar that
		// reddens as it empties would be indistinguishable from "this is
		// hostile" at a glance, which is exactly the reading a health bar must
		// never give.
		const FLinearColor Tint = Candidate->GetAllegianceColour();

		DrawSegmentedBar(Candidate->Stats, ScreenPos.X, ScreenPos.Y,
			MiniBarWidth, MiniBarHeight, Tint, /*bShowRegenGhost=*/false);
		DrawIntelFor(Crawler, Candidate, ScreenPos, MiniBarWidth); // HP and weaknesses, by Perception rank (UI/DCCHUD_Center.cpp)
	}

	// The raptors (2026-11-30, Zoe: "the raptors and birds need healthbars"): not characters, so a bar of pips, one per
	// hit left, red, over each one in sight.
	for (TActorIterator<ADCCMountainBird> It(World); It; ++It)
	{
		ADCCMountainBird* Bird = *It;
		if (!Bird || Bird->GetState() == ADCCMountainBird::Dead || Bird->Health <= 0
			|| FVector::Dist(Crawler->GetActorLocation(), Bird->GetActorLocation()) > 6000.0f)
		{
			continue;
		}
		FVector2D At;
		if (!PlayerOwner->ProjectWorldLocationToScreen(Bird->GetActorLocation() + FVector(0, 0, 90.0f), At)
			|| !InSight(Bird->GetActorLocation(), Bird))
		{
			continue;
		}
		const int32 Max = FMath::Max<int32>(1, Bird->MaxHealth);
		constexpr float Pip = 18.0f, Gap = 3.0f, PipH = 6.0f;
		const float Total = Max * Pip + (Max - 1) * Gap;
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), At.X - Total * 0.5f - 2.0f, At.Y - 2.0f, Total + 4.0f, PipH + 4.0f);
		for (int32 i = 0; i < Max; ++i)
		{
			DrawRect(i < Bird->Health ? FLinearColor(0.95f, 0.25f, 0.2f, 0.95f) : FLinearColor(0.25f, 0.25f, 0.28f, 0.8f),
				At.X - Total * 0.5f + i * (Pip + Gap), At.Y, Pip, PipH);
		}
	}
}

void ADCCHUD::CheckBossAnnouncement(ADCCCharacterBase* Candidate)
{
	if (!Candidate || !Candidate->IsAlive())
	{
		return;
	}

	UDCCBossComponent* Boss = Candidate->FindComponentByClass<UDCCBossComponent>();
	if (!Boss)
	{
		return;
	}

	if (AnnouncedBosses.ContainsByPredicate([Candidate](const TWeakObjectPtr<AActor>& Announced)
		{
			return Announced.Get() == Candidate;
		}))
	{
		return;
	}

	AnnouncedBosses.Add(Candidate);

	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Falls back to the actor's own name rather than going blank - every boss
	// placed so far sets DisplayName, but nothing enforces that on whatever
	// gets built next.
	BossBannerName = Candidate->DisplayName.IsEmpty()
		? FText::FromString(Candidate->GetActorNameOrLabel())
		: Candidate->DisplayName;
	BossBannerExpiryTime = World->GetTimeSeconds() + BossBannerDurationSeconds;
}

void ADCCHUD::DrawBossBanner()
{
	const UWorld* World = GetWorld();
	if (!Canvas || !World || BossBannerName.IsEmpty()
		|| World->GetTimeSeconds() >= BossBannerExpiryTime)
	{
		return;
	}

	const float TimeRemaining = BossBannerExpiryTime - World->GetTimeSeconds();
	const float Elapsed = BossBannerDurationSeconds - TimeRemaining;

	// Fades at both ends of the window rather than cutting hard, so the card
	// never simply vanishes mid-read the way a hard timer cutoff would.
	constexpr float FadeSeconds = 0.6f;
	const float Alpha = FMath::Min(
		FMath::Clamp(Elapsed / FadeSeconds, 0.0f, 1.0f),
		FMath::Clamp(TimeRemaining / FadeSeconds, 0.0f, 1.0f));

	DrawBossIntroCard(TEXT("LEVEL BOSS"), BossBannerName.ToString(), FString(), FLinearColor(0.95f, 0.3f, 0.25f), Alpha, FMath::Clamp(Elapsed / 0.9f, 0.0f, 1.0f));
}

void ADCCHUD::DrawRoverControlsOverlay()
{
	const ADCCRover* Rover = GetOwningRover();
	if (!Canvas || !Rover || !Rover->IsOccupied())
	{
		return;
	}
	// Repo Rally draws its own kit in this corner, and the status panel already says how to drive.
	if (const ADCCArcadeArena* Arena = GetArcadeArena())
	{
		if (Arena->GetGameId() == TEXT("Kart"))
		{
			return;
		}
	}

	// A guide, so it shows once per player (2026-11-14): through their first 25 seconds of driving, then never.
	if (IsGuideSeen(TEXT("RoverControls")))
	{
		return;
	}
	RoverGuideSeconds += GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.0f;
	if (RoverGuideSeconds > 25.0f)
	{
		MarkGuideSeen(TEXT("RoverControls"));
	}

	static const TCHAR* Rows[] = {
		TEXT("W / S       Throttle"),
		TEXT("A / D       Steer"),
		TEXT("Space       Climb"),
		TEXT("Left Ctrl   Descend"),
		TEXT("Left Click  Boost"),
		TEXT("R           Windows"),
		TEXT("T           Radio"),
		TEXT("C           Next song"),
		TEXT("E           Exit"),
	};
	constexpr int32 RowCount = UE_ARRAY_COUNT(Rows);

	constexpr float PanelW = 300.0f;
	const float PanelH = (RowCount + 2) * LineHeight + 16.0f;

	// Bottom-right: the quest tracker already owns the top-right (see
	// DrawBossBanner's own comment on that), and the vitals/Feed cluster
	// owns the bottom-left.
	const float X = Canvas->SizeX - PanelW - 32.0f;
	float Y = Canvas->SizeY - PanelH - 32.0f;

	DrawPolishedPanel(X - 8.0f, Y - 8.0f, PanelW + 16.0f, PanelH + 16.0f);

	DrawText(Rover->IsFlying() ? TEXT("FLIGHT CONTROLS") : TEXT("ROVER CONTROLS"), HeadingColour, X, Y);
	Y += LineHeight + 4.0f;

	for (const TCHAR* Row : Rows)
	{
		DrawText(Row, BodyColour, X, Y);
		Y += LineHeight;
	}

	// The one live readout worth showing here, rather than a bank of
	// numbers - whether boost is up is the one flight-relevant thing a
	// glance at this panel should answer that the world itself can't show.
	Y += 4.0f;
	const float BoostFraction = Rover->GetBoostChargeFraction();
	DrawRect(FLinearColor(0.15f, 0.15f, 0.18f, 0.8f), X, Y, PanelW - 16.0f, 8.0f);
	DrawRect(BoostFraction >= 1.0f ? FLinearColor(0.3f, 0.85f, 0.4f) : FLinearColor(0.6f, 0.5f, 0.2f),
		X, Y, (PanelW - 16.0f) * BoostFraction, 8.0f);
}

// DrawSpeedGauge (the speedometer and altimeter) lives in UI/DCCHUD_VehicleGauges.cpp.

void ADCCHUD::DrawQuestCompleteBanner()
{
	const UWorld* World = GetWorld();
	const UDCCQuestComponent* QuestComponent = World && World->GetGameState()
		? World->GetGameState()->FindComponentByClass<UDCCQuestComponent>() : nullptr;

	// New completion since the last check - arm the card. Checked ahead of
	// the "is one currently showing" logic below so a second quest
	// completing while the first card is still fading still gets its own
	// card rather than being swallowed.
	if (QuestComponent && !QuestComponent->LastCompletedQuestId.IsNone()
		&& QuestComponent->LastCompletedQuestId != LastShownQuestCompleteId)
	{
		LastShownQuestCompleteId = QuestComponent->LastCompletedQuestId;

		FDCCQuestDef Definition;
		QuestComponent->FindQuest(LastShownQuestCompleteId, Definition);
		QuestCompleteTitle = Definition.Title.IsEmpty()
			? FText::FromName(LastShownQuestCompleteId) : Definition.Title;
		QuestCompleteBannerExpiryTime = World->GetTimeSeconds() + QuestCompleteBannerDurationSeconds;
	}

	if (!Canvas || !World || QuestCompleteTitle.IsEmpty()
		|| World->GetTimeSeconds() >= QuestCompleteBannerExpiryTime)
	{
		return;
	}

	const float TimeRemaining = QuestCompleteBannerExpiryTime - World->GetTimeSeconds();
	const float Elapsed = QuestCompleteBannerDurationSeconds - TimeRemaining;
	constexpr float FadeSeconds = 0.5f;
	const float Alpha = FMath::Min(
		FMath::Clamp(Elapsed / FadeSeconds, 0.0f, 1.0f),
		FMath::Clamp(TimeRemaining / FadeSeconds, 0.0f, 1.0f));

	const FString TitleLine = TEXT("QUEST COMPLETE");
	const FString NameLine = QuestCompleteTitle.ToString();

	float TitleW = 0.0f, TitleH = 0.0f;
	GetTextSize(TitleLine, TitleW, TitleH, GEngine->GetLargeFont(), 1.0f);
	float NameW = 0.0f, NameH = 0.0f;
	GetTextSize(NameLine, NameW, NameH, GEngine->GetMediumFont(), 1.0f);

	const float CardW = FMath::Max(TitleW, NameW) + 64.0f;
	const float CardH = TitleH + NameH + 34.0f;
	const float X = (Canvas->SizeX - CardW) * 0.5f;

	// A little lower than the boss banner's own 0.16, so the two can never
	// land on top of each other if a kill and a quest complete together.
	const float Y = Canvas->SizeY * 0.24f;

	DrawRect(FLinearColor(0.02f, 0.04f, 0.02f, 0.80f * Alpha), X, Y, CardW, CardH);
	DrawRect(FLinearColor(0.20f, 0.55f, 0.20f, 0.9f * Alpha), X, Y, CardW, 3.0f);
	DrawRect(FLinearColor(0.20f, 0.55f, 0.20f, 0.9f * Alpha), X, Y + CardH - 3.0f, CardW, 3.0f);

	DrawText(TitleLine, FLinearColor(0.35f, 0.95f, 0.35f, Alpha),
		(Canvas->SizeX - TitleW) * 0.5f, Y + 12.0f, GEngine->GetLargeFont(), 1.0f);
	DrawText(NameLine, FLinearColor(1.0f, 1.0f, 1.0f, Alpha),
		(Canvas->SizeX - NameW) * 0.5f, Y + TitleH + 20.0f, GEngine->GetMediumFont(), 1.0f);
}

void ADCCHUD::DrawGauntletProgress()
{
	UWorld* World = GetWorld();
	if (!Canvas || !World)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();

	// Refreshed every couple of seconds via a world search rather than every
	// frame - there is normally exactly one gauntlet in the level, so this is
	// the same cost/benefit call DrawQuestCompleteBanner makes for its own
	// GameState component lookup, just with an actor iterator instead.
	if (!CachedGauntlet.IsValid() && Now >= GauntletCacheRefreshTime)
	{
		GauntletCacheRefreshTime = Now + 2.0f;
		for (TActorIterator<ADCCGauntletEncounter> It(World); It; ++It)
		{
			CachedGauntlet = *It;
			break;
		}
	}

	ADCCGauntletEncounter* Gauntlet = CachedGauntlet.Get();
	if (!Gauntlet)
	{
		return;
	}

	const EDCCGauntletState CurrentState = Gauntlet->GetState();

	if (CurrentState == EDCCGauntletState::Active)
	{
		const FString Line = FString::Printf(TEXT("GAUNTLET  %d / %d"),
			Gauntlet->GetKillCount(), Gauntlet->TargetKillCount);

		float LineW = 0.0f, LineH = 0.0f;
		GetTextSize(Line, LineW, LineH, GEngine->GetMediumFont(), 1.0f);

		const float X = (Canvas->SizeX - LineW) * 0.5f;
		const float Y = 36.0f;

		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), X - 14.0f, Y - 6.0f, LineW + 28.0f, LineH + 12.0f);
		DrawText(Line, FLinearColor(0.95f, 0.75f, 0.15f, 1.0f), X, Y, GEngine->GetMediumFont(), 1.0f);
	}

	// Same poll-and-compare-a-replicated-value shape as
	// DrawQuestCompleteBanner, just diffing the state enum itself instead of
	// a dedicated id - a gauntlet only ever makes this transition once
	// between resets, so there is nothing else worth keying off.
	if (CurrentState == EDCCGauntletState::Victory && LastObservedGauntletState != EDCCGauntletState::Victory)
	{
		GauntletVictoryBannerExpiryTime = Now + 5.0f;
	}
	LastObservedGauntletState = CurrentState;

	if (Now >= GauntletVictoryBannerExpiryTime)
	{
		return;
	}

	constexpr float BannerDurationSeconds = 5.0f;
	const float TimeRemaining = GauntletVictoryBannerExpiryTime - Now;
	const float Elapsed = BannerDurationSeconds - TimeRemaining;
	constexpr float FadeSeconds = 0.6f;
	const float Alpha = FMath::Min(
		FMath::Clamp(Elapsed / FadeSeconds, 0.0f, 1.0f),
		FMath::Clamp(TimeRemaining / FadeSeconds, 0.0f, 1.0f));

	const FString TitleLine = TEXT("GAUNTLET CLEARED");
	const FString NameLine = FString::Printf(TEXT("%d down"), Gauntlet->TargetKillCount);

	float TitleW = 0.0f, TitleH = 0.0f;
	GetTextSize(TitleLine, TitleW, TitleH, GEngine->GetLargeFont(), 1.0f);
	float NameW = 0.0f, NameH = 0.0f;
	GetTextSize(NameLine, NameW, NameH, GEngine->GetMediumFont(), 1.0f);

	const float CardW = FMath::Max(TitleW, NameW) + 64.0f;
	const float CardH = TitleH + NameH + 34.0f;
	const float X = (Canvas->SizeX - CardW) * 0.5f;

	// A third of the way down: clear of the boss banner (0.16) and the quest
	// banner (0.24) so all three can never overlap if they ever coincide.
	const float Y = Canvas->SizeY * 0.32f;

	DrawRect(FLinearColor(0.05f, 0.04f, 0.0f, 0.80f * Alpha), X, Y, CardW, CardH);
	DrawRect(FLinearColor(0.75f, 0.55f, 0.10f, 0.9f * Alpha), X, Y, CardW, 3.0f);
	DrawRect(FLinearColor(0.75f, 0.55f, 0.10f, 0.9f * Alpha), X, Y + CardH - 3.0f, CardW, 3.0f);

	DrawText(TitleLine, FLinearColor(1.0f, 0.85f, 0.25f, Alpha),
		(Canvas->SizeX - TitleW) * 0.5f, Y + 12.0f, GEngine->GetLargeFont(), 1.0f);
	DrawText(NameLine, FLinearColor(1.0f, 1.0f, 1.0f, Alpha),
		(Canvas->SizeX - NameW) * 0.5f, Y + TitleH + 20.0f, GEngine->GetMediumFont(), 1.0f);
}

void ADCCHUD::DrawSkillTargetingOverlay(ADCCCharacterBase* Crawler)
{
	if (!Crawler || !Canvas)
	{
		return;
	}

	const FName SkillId = Crawler->GetSelectedSkillId();
	if (SkillId.IsNone())
	{
		return;
	}

	const float CenterX = Canvas->SizeX * 0.5f;
	const float CenterY = Canvas->SizeY * 0.5f;

	AActor* Target = Crawler->FindSkillTargetUnderCursor(SkillId);
	const bool bSelfCast = (Target == Crawler);
	const bool bValidTarget = (Target != nullptr) && !bSelfCast;

	// Amber "armed, aim by facing" for Self/Cone/AoE, green for a hostile
	// actually under the cursor, dim red for armed-but-nothing-there. Three
	// states because those are the three things a click could currently do.
	const FLinearColor ReticleColour = bSelfCast
		? FLinearColor(0.85f, 0.70f, 0.20f)
		: bValidTarget
			? FLinearColor(0.30f, 0.90f, 0.40f)
			: FLinearColor(0.75f, 0.25f, 0.22f, 0.85f);

	// A crosshair rather than a dot: legible at a glance and consistent with
	// the third-person camera already centring aim on screen for melee and
	// climbing, so a skill reticle in the same spot reads as "the same kind of
	// aiming", not a new mechanic.
	constexpr float ArmLength = 14.0f;
	constexpr float Thickness = 3.0f;
	constexpr float Gap = 7.0f;

	DrawRect(ReticleColour, CenterX + Gap, CenterY - Thickness * 0.5f, ArmLength, Thickness);
	DrawRect(ReticleColour, CenterX - Gap - ArmLength, CenterY - Thickness * 0.5f, ArmLength, Thickness);
	DrawRect(ReticleColour, CenterX - Thickness * 0.5f, CenterY - Gap - ArmLength, Thickness, ArmLength);
	DrawRect(ReticleColour, CenterX - Thickness * 0.5f, CenterY + Gap, Thickness, ArmLength);

	// A valid hostile target additionally gets corner brackets at its own
	// screen position - the reticle says "you are aiming", the brackets say
	// "at this specific thing", which matters once more than one candidate is
	// on screen at once.
	if (bValidTarget && PlayerOwner)
	{
		const float HalfHeight = Target->GetSimpleCollisionHalfHeight();
		const FVector TargetCenter = Target->GetActorLocation() + FVector(0.0f, 0.0f, HalfHeight);

		FVector2D ScreenPos;
		if (PlayerOwner->ProjectWorldLocationToScreen(TargetCenter, ScreenPos))
		{
			constexpr float BoxHalf = 26.0f;
			constexpr float BracketLen = 10.0f;
			constexpr float BracketThick = 2.5f;

			const float Left = ScreenPos.X - BoxHalf;
			const float Right = ScreenPos.X + BoxHalf;
			const float Top = ScreenPos.Y - BoxHalf;
			const float Bottom = ScreenPos.Y + BoxHalf;

			// Four corners, each an L of two thin rects, rather than a full
			// outline - reads as a targeting reticle rather than a selection box.
			DrawRect(ReticleColour, Left, Top, BracketLen, BracketThick);
			DrawRect(ReticleColour, Left, Top, BracketThick, BracketLen);

			DrawRect(ReticleColour, Right - BracketLen, Top, BracketLen, BracketThick);
			DrawRect(ReticleColour, Right - BracketThick, Top, BracketThick, BracketLen);

			DrawRect(ReticleColour, Left, Bottom - BracketThick, BracketLen, BracketThick);
			DrawRect(ReticleColour, Left, Bottom - BracketLen, BracketThick, BracketLen);

			DrawRect(ReticleColour, Right - BracketLen, Bottom - BracketThick, BracketLen, BracketThick);
			DrawRect(ReticleColour, Right - BracketThick, Bottom - BracketLen, BracketThick, BracketLen);
		}
	}

	// Named beneath the reticle so an armed skill never reads as an unlabelled
	// crosshair - the player should be able to glance down and confirm which
	// of their five slots they are about to spend.
	FDCCSkillDef Skill;
	if (Crawler->Skills && Crawler->Skills->FindSkill(SkillId, Skill))
	{
		const FText Label = Skill.DisplayName.IsEmpty() ? FText::FromName(SkillId) : Skill.DisplayName;
		float LabelW = 0.0f, LabelH = 0.0f;
		GetTextSize(Label.ToString(), LabelW, LabelH, GEngine->GetSmallFont(), 1.0f);
		DrawText(Label.ToString(), ReticleColour, CenterX - LabelW * 0.5f, CenterY + Gap + ArmLength + 6.0f,
			GEngine->GetSmallFont(), 1.0f);
	}
}

float ADCCHUD::DrawAchievements(float X, float Y, ADCCCharacterBase* Crawler)
{
	UDCCAchievementComponent* Achievements = Crawler->Achievements;
	if (!Achievements)
	{
		return Y;
	}

	TArray<FDCCAchievementDef> Visible;
	Achievements->GetVisibleAchievements(Visible);

	// Pending rewards first and separate from the list below - these are
	// things to DO, not things to browse, and burying them at position eleven
	// of a sorted list is how a reward sits unopened for three floors.
	TArray<FName> Pending;
	Achievements->GetPendingRewardIds(Pending);

	if (!Pending.IsEmpty())
	{
		DrawText(FString::Printf(TEXT("Pending Rewards  (%d)   click to open"), Pending.Num()),
			HeadingColour, X, Y);
		Y += LineHeight;

		constexpr float RowWidth = 420.0f;

		for (FName Id : Pending)
		{
			const FDCCAchievementDef* Def = Visible.FindByPredicate(
				[Id](const FDCCAchievementDef& Candidate) { return Candidate.AchievementId == Id; });

			if (!Def)
			{
				continue;
			}

			AddUiHitBox(FVector2D(X, Y), FVector2D(RowWidth, LineHeight),
				FName(*(TEXT("Claim|") + Id.ToString())), /*bConsumesInput=*/true, /*Priority=*/2);

			DrawText(FString::Printf(TEXT("  [OPEN] %s"), *Def->DisplayName.ToString()),
				FLinearColor(1.0f, 0.82f, 0.45f), X, Y);
			Y += LineHeight;
		}

		Y += SectionGap;
	}

	// Bulk claim: one row that does everything Pending Rewards above would
	// take several clicks to do, plus every sealed box already sitting in
	// the pack - shown only when there is actually something for it to do,
	// same "don't draw a row that would do nothing" convention as the rest
	// of this HUD. Always clickable regardless of location: claiming pays
	// out anywhere, same as the individual Claim rows above; only the
	// box-opening half needs a Safe Room, and ClaimAndOpenAllLootBoxes says
	// so itself via a local notice if that part gets skipped.
	{
		int32 OwnedBoxes = 0;
		if (UDCCInventoryComponent* PlayerInventory = Crawler->Inventory)
		{
			for (uint8 TierIndex = 1; TierIndex < (uint8)EDCCLootBoxTier::MAX; ++TierIndex)
			{
				OwnedBoxes += PlayerInventory->GetLootBoxCount((EDCCLootBoxTier)TierIndex);
			}
		}

		if (!Pending.IsEmpty() || OwnedBoxes > 0)
		{
			constexpr float RowWidth = 420.0f;
			AddUiHitBox(FVector2D(X, Y), FVector2D(RowWidth, LineHeight),
				FName("ClaimAllLootBoxes"), /*bConsumesInput=*/true, /*Priority=*/2);

			DrawText(FString::Printf(TEXT("  [CLAIM ALL + OPEN %d SEALED BOX(ES)]"), OwnedBoxes),
				FLinearColor(1.0f, 0.82f, 0.45f), X, Y);
			Y += LineHeight;
			Y += SectionGap;
		}
	}

	DrawText(FString::Printf(TEXT("Achievements  (%d)   click one for detail"),
		Achievements->GetUnlockedCount()), HeadingColour, X, Y);
	Y += LineHeight;

	if (Visible.IsEmpty())
	{
		DrawText(TEXT("  (no achievement table assigned)"), DimColour, X, Y);
		return Y + LineHeight;
	}

	// Unlocked first, then the closest to unlocking. A flat list would bury the
	// one the player is two kills away from under twenty they will never see.
	Visible.Sort([Achievements](const FDCCAchievementDef& A, const FDCCAchievementDef& B)
	{
		const bool bAUnlocked = Achievements->IsUnlocked(A.AchievementId);
		const bool bBUnlocked = Achievements->IsUnlocked(B.AchievementId);

		if (bAUnlocked != bBUnlocked)
		{
			return bAUnlocked;
		}

		const float AProgress = A.Threshold > 0
			? static_cast<float>(Achievements->GetStatTotal(A.Stat)) / A.Threshold : 0.0f;
		const float BProgress = B.Threshold > 0
			? static_cast<float>(Achievements->GetStatTotal(B.Stat)) / B.Threshold : 0.0f;

		return AProgress > BProgress;
	});

	int32 Shown = 0;
	for (const FDCCAchievementDef& Definition : Visible)
	{
		if (Shown++ >= 8)
		{
			DrawText(FString::Printf(TEXT("  ... and %d more"), Visible.Num() - 8), DimColour, X, Y);
			Y += LineHeight;
			break;
		}

		const bool bUnlocked = Achievements->IsUnlocked(Definition.AchievementId);
		const int32 Total = Achievements->GetStatTotal(Definition.Stat);
		const bool bSelected = SelectedAchievementId == Definition.AchievementId;

		// Registered fresh every frame - hit boxes are cleared between frames, so
		// this is a per-frame declaration rather than a one-off registration.
		constexpr float RowWidth = 420.0f;
		AddUiHitBox(FVector2D(X, Y), FVector2D(RowWidth, LineHeight),
			Definition.AchievementId, /*bConsumesInput=*/true, /*Priority=*/1);

		if (bSelected)
		{
			DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.85f), X - 4.0f, Y - 1.0f, RowWidth, LineHeight);
		}

		const FString Line = bUnlocked
			? FString::Printf(TEXT("  [X] %s"), *Definition.DisplayName.ToString())
			: FString::Printf(TEXT("  [ ] %-26s %d / %d"),
				*Definition.DisplayName.ToString(), FMath::Min(Total, Definition.Threshold), Definition.Threshold);

		DrawText(Line, bUnlocked ? HeadingColour : (bSelected ? BodyColour : DimColour), X, Y);
		Y += LineHeight;
	}

	return Y;
}

namespace
{
	/**
	 * Canvas DrawText does not wrap, so a two-sentence announcement would run off
	 * the panel and off the screen. Greedy word wrap at a character count rather
	 * than a measured width - the HUD font is fixed and this is a caption, not
	 * a layout engine.
	 */
	void WrapText(const FString& Source, int32 CharactersPerLine, TArray<FString>& OutLines)
	{
		OutLines.Reset();

		TArray<FString> Words;
		Source.ParseIntoArray(Words, TEXT(" "), /*CullEmpty=*/true);

		FString Current;
		for (const FString& Word : Words)
		{
			if (!Current.IsEmpty() && Current.Len() + 1 + Word.Len() > CharactersPerLine)
			{
				OutLines.Add(Current);
				Current.Reset();
			}

			Current += Current.IsEmpty() ? Word : TEXT(" ") + Word;
		}

		if (!Current.IsEmpty())
		{
			OutLines.Add(Current);
		}
	}

	FString DescribeAchievementStat(EDCCAchievementStat Stat)
	{
		switch (Stat)
		{
		case EDCCAchievementStat::Kills:             return TEXT("characters put down");
		case EDCCAchievementStat::EncountersCleared: return TEXT("encounters cleared");
		case EDCCAchievementStat::FloorsCleared:     return TEXT("floors cleared");
		case EDCCAchievementStat::DamageDealt:       return TEXT("damage dealt");
		case EDCCAchievementStat::DamageTaken:       return TEXT("damage taken");
		case EDCCAchievementStat::SkillRanksGained:  return TEXT("skill ranks gained");
		case EDCCAchievementStat::LevelsGained:      return TEXT("levels gained");
		case EDCCAchievementStat::MetresClimbed:     return TEXT("metres climbed");
		case EDCCAchievementStat::FistBumps:         return TEXT("fist bumps");
		case EDCCAchievementStat::Deaths:            return TEXT("deaths");
		default:                                     return TEXT("unknown");
		}
	}
}

void ADCCHUD::DrawAchievementDetail(ADCCCharacterBase* Crawler)
{
	if (SelectedAchievementId.IsNone() || !Crawler || !Canvas)
	{
		return;
	}

	UDCCAchievementComponent* Achievements = Crawler->Achievements;
	if (!Achievements)
	{
		return;
	}

	TArray<FDCCAchievementDef> Visible;
	Achievements->GetVisibleAchievements(Visible);

	const FDCCAchievementDef* Found = Visible.FindByPredicate(
		[this](const FDCCAchievementDef& Candidate)
		{
			return Candidate.AchievementId == SelectedAchievementId;
		});

	// A selected achievement can legitimately vanish from the visible list - a
	// secret one unlocks and re-sorts, or the crawler is replaced on respawn.
	// Silently dropping the card is better than drawing a stale one.
	if (!Found)
	{
		SelectedAchievementId = NAME_None;
		return;
	}

	const bool bUnlocked = Achievements->IsUnlocked(Found->AchievementId);
	const int32 Total = Achievements->GetStatTotal(Found->Stat);

	constexpr float PanelW = 400.0f;
	constexpr int32 WrapChars = 44;

	const float X = 500.0f;
	float Y = 28.0f;

	TArray<FString> AnnouncementLines;
	WrapText(Found->Announcement.ToString(), WrapChars, AnnouncementLines);

	// Measured before drawing, same as the quest tracker, so the card is exactly
	// as tall as its contents rather than a fixed slab.
	int32 Lines = 4 + AnnouncementLines.Num();
	if (Found->ExperienceReward > 0) { ++Lines; }
	if (Found->FavorReward != 0)     { ++Lines; }
	if (Found->bSecret)              { ++Lines; }

	DrawPolishedPanel(X - 12.0f, Y - 10.0f, PanelW + 24.0f, (Lines + 1) * LineHeight + 24.0f);

	DrawText(Found->DisplayName.ToString(), HeadingColour, X, Y);
	Y += LineHeight + 4.0f;

	DrawText(bUnlocked ? TEXT("UNLOCKED") : TEXT("Locked"),
		bUnlocked ? FLinearColor(0.45f, 0.85f, 0.45f) : DimColour, X, Y);
	Y += LineHeight;

	DrawText(FString::Printf(TEXT("%d / %d %s"),
		FMath::Min(Total, Found->Threshold), Found->Threshold,
		*DescribeAchievementStat(Found->Stat)), BodyColour, X, Y);
	Y += LineHeight;

	// The bar reuses DrawMeter so it matches every other meter on screen.
	const float Fraction = Found->Threshold > 0
		? static_cast<float>(Total) / Found->Threshold : 0.0f;
	DrawMeter(X, Y, PanelW - 8.0f, 10.0f, Fraction,
		bUnlocked ? FLinearColor(0.45f, 0.85f, 0.45f) : FLinearColor(0.35f, 0.55f, 0.85f), FString());
	Y += LineHeight;

	if (Found->ExperienceReward > 0)
	{
		DrawText(FString::Printf(TEXT("Pays %d XP"), Found->ExperienceReward), BodyColour, X, Y);
		Y += LineHeight;
	}

	if (Found->FavorReward != 0)
	{
		// Negative favor is the interesting case and should read as a penalty,
		// not as a smaller reward - hence the explicit sign and the red.
		DrawText(FString::Printf(TEXT("AI Favor %+d"), Found->FavorReward),
			Found->FavorReward < 0 ? FLinearColor(0.90f, 0.45f, 0.40f) : BodyColour, X, Y);
		Y += LineHeight;
	}

	if (Found->bSecret)
	{
		DrawText(TEXT("Secret - hidden until earned"), DimColour, X, Y);
		Y += LineHeight;
	}

	Y += 4.0f;
	for (const FString& Line : AnnouncementLines)
	{
		// The System AI's line, dimmed - it is flavour, not a stat.
		DrawText(Line, DimColour, X, Y);
		Y += LineHeight;
	}
}

void ADCCHUD::DrawDownedScreen(ADCCCharacterBase* Crawler)
{
	// Amber rather than the death screen's red. The colour is doing real work
	// here: this state is recoverable and the palette should say so before any
	// of the text is read.
	DrawRect(FLinearColor(0.35f, 0.20f, 0.02f, 0.40f), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);

	const float CentreX = Canvas->SizeX * 0.5f;
	const float CentreY = Canvas->SizeY * 0.5f;

	const FString Headline = TEXT("DOWN");

	float HeadW = 0.0f, HeadH = 0.0f;
	GetTextSize(Headline, HeadW, HeadH, GEngine->GetLargeFont(), 2.0f);
	DrawText(Headline, FLinearColor(1.0f, 0.90f, 0.70f),
		CentreX - HeadW * 0.5f, CentreY - 60.0f, GEngine->GetLargeFont(), 2.0f);

	// Pips rather than a countdown - death saves are a beat, not a timer, and
	// the tabletop rhythm is the point: three of one side ends the sequence,
	// however long that actually takes.
	auto BuildPips = [](int32 Count, int32 Needed) -> FString
	{
		FString Result;
		for (int32 Index = 0; Index < Needed; ++Index)
		{
			Result += Index < Count ? TEXT("● ") : TEXT("○ ");
		}
		return Result;
	};

	const int32 Successes = Crawler ? Crawler->GetDeathSaveSuccesses() : 0;
	const int32 Failures = Crawler ? Crawler->GetDeathSaveFailures() : 0;

	const FString SuccessLine = FString::Printf(TEXT("Successes   %s"),
		*BuildPips(Successes, Crawler ? Crawler->DeathSavesToStabilize : 3));
	const FString FailureLine = FString::Printf(TEXT("Failures    %s"),
		*BuildPips(Failures, Crawler ? Crawler->DeathSavesToExpire : 3));

	float SuccessW = 0.0f, SuccessH = 0.0f;
	GetTextSize(SuccessLine, SuccessW, SuccessH, GEngine->GetMediumFont(), 1.2f);
	DrawText(SuccessLine, FLinearColor(0.45f, 0.90f, 0.55f),
		CentreX - SuccessW * 0.5f, CentreY + 6.0f, GEngine->GetMediumFont(), 1.2f);

	float FailureW = 0.0f, FailureH = 0.0f;
	GetTextSize(FailureLine, FailureW, FailureH, GEngine->GetMediumFont(), 1.2f);
	DrawText(FailureLine, FLinearColor(0.90f, 0.40f, 0.35f),
		CentreX - FailureW * 0.5f, CentreY + 6.0f + SuccessH + 4.0f, GEngine->GetMediumFont(), 1.2f);

	const float Wait = Crawler ? Crawler->GetTimeUntilNextDeathSave() : 0.0f;
	const FString WaitLine = Wait > 0.1f
		? FString::Printf(TEXT("Next roll in %.0f s"), Wait)
		: TEXT("The next roll is coming.");
	float WaitW = 0.0f, WaitH = 0.0f;
	GetTextSize(WaitLine, WaitW, WaitH, GEngine->GetMediumFont(), 1.0f);
	const float WaitY = CentreY + 6.0f + SuccessH + FailureH + 18.0f;
	DrawText(WaitLine, FLinearColor(0.82f, 0.75f, 0.65f),
		CentreX - WaitW * 0.5f, WaitY, GEngine->GetMediumFont(), 1.0f);

	const FString Bleed = TEXT("SPACE  roll the death saves now");
	float BleedW = 0.0f, BleedH = 0.0f;
	GetTextSize(Bleed, BleedW, BleedH, GEngine->GetMediumFont(), 1.1f);
	const float BleedX = CentreX - (BleedW + 28.0f) * 0.5f;
	const float BleedY = WaitY + WaitH + 16.0f;
	DrawRect(FLinearColor(0.45f, 0.08f, 0.06f, 0.92f), BleedX, BleedY, BleedW + 28.0f, BleedH + 12.0f);
	DrawText(Bleed, FLinearColor(1.0f, 0.92f, 0.88f), BleedX + 14.0f, BleedY + 6.0f, GEngine->GetMediumFont(), 1.1f);
	AddUiHitBox(FVector2D(BleedX, BleedY), FVector2D(BleedW + 28.0f, BleedH + 12.0f),
		TEXT("Bleed|Go"), true, 3);

	// Somebody is already helping (2026-12-08, Zoe): say who, with a bar filling to the moment you stand.
	if (const ADCCCharacterBase* Rescuer = Crawler ? Crawler->GetRescuer() : nullptr)
	{
		FString Who = Rescuer->DisplayName.IsEmpty() ? Rescuer->GetActorNameOrLabel() : Rescuer->DisplayName.ToString();
		int32 Cut = INDEX_NONE;
		if (Who.FindChar(TEXT('\n'), Cut) && Cut > 0)
		{
			Who = Who.Left(Cut);
		}
		const FString Helping = FString::Printf(TEXT("%s is helping you up..."), *Who);
		float HelpW = 0.0f, HelpH = 0.0f;
		GetTextSize(Helping, HelpW, HelpH, GEngine->GetMediumFont(), 1.2f);
		const float HelpY = BleedY + BleedH + 22.0f;
		DrawText(Helping, FLinearColor(0.45f, 1.0f, 0.55f), CentreX - HelpW * 0.5f, HelpY, GEngine->GetMediumFont(), 1.2f);
		const float BarW = FMath::Max(260.0f, HelpW), BarH = 10.0f, BarY = HelpY + HelpH + 8.0f;
		DrawRect(FLinearColor(0.05f, 0.05f, 0.06f, 0.85f), CentreX - BarW * 0.5f - 2.0f, BarY - 2.0f, BarW + 4.0f, BarH + 4.0f);
		DrawRect(FLinearColor(0.45f, 1.0f, 0.55f), CentreX - BarW * 0.5f, BarY, BarW * Crawler->GetRescueFraction(), BarH);
		return;
	}

	const FString Footer = TEXT("Or wait. Any crawler may reach you and press E.");
	float FootW = 0.0f, FootH = 0.0f;
	GetTextSize(Footer, FootW, FootH, GEngine->GetMediumFont(), 1.0f);
	DrawText(Footer, FLinearColor(0.82f, 0.75f, 0.65f),
		CentreX - FootW * 0.5f, BleedY + BleedH + 22.0f, GEngine->GetMediumFont(), 1.0f);
}

void ADCCHUD::DrawDeathScreen()
{
	// Dim the whole screen rather than clear it: the fight carrying on behind the
	// overlay is the point, since the rest of the party is still in it.
	DrawRect(FLinearColor(0.35f, 0.02f, 0.02f, 0.45f), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);

	const float CentreX = Canvas->SizeX * 0.5f;
	const float CentreY = Canvas->SizeY * 0.5f;

	// Per the tone bible the System AI never breaks to sincerity - when something
	// genuinely bad happens it gets quieter and more corporate, and that contrast
	// does the emotional work.
	const FString Headline = TEXT("GAME OVER");
	const FString Subtitle = TEXT("Your viewership has ended. Thank you for participating.");
	const FString Footer   = TEXT("A complimentary difficulty adjustment has been scheduled.");

	float HeadW = 0.0f, HeadH = 0.0f;
	GetTextSize(Headline, HeadW, HeadH, GEngine->GetLargeFont(), 2.0f);

	DrawText(Headline, FLinearColor(1.0f, 0.92f, 0.92f),
		CentreX - HeadW * 0.5f, CentreY - 60.0f, GEngine->GetLargeFont(), 2.0f);

	float SubW = 0.0f, SubH = 0.0f;
	GetTextSize(Subtitle, SubW, SubH, GEngine->GetMediumFont(), 1.0f);
	DrawText(Subtitle, FLinearColor(0.95f, 0.85f, 0.85f),
		CentreX - SubW * 0.5f, CentreY + 10.0f, GEngine->GetMediumFont(), 1.0f);

	float FootW = 0.0f, FootH = 0.0f;
	GetTextSize(Footer, FootW, FootH, GEngine->GetMediumFont(), 1.0f);
	DrawText(Footer, FLinearColor(0.8f, 0.7f, 0.7f),
		CentreX - FootW * 0.5f, CentreY + 40.0f, GEngine->GetMediumFont(), 1.0f);
}

void ADCCHUD::DrawAwaitingOtherCrawlersScreen()
{
	// Solid, not dimmed - unlike DrawDeathScreen this is not "the fight
	// carries on behind you", there is genuinely nothing further to show.
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 1.0f), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);

	const float CentreX = Canvas->SizeX * 0.5f;
	const float CentreY = Canvas->SizeY * 0.5f;

	const FString Readout = TEXT("AWAITING OTHER CRAWLERS");

	float ReadoutW = 0.0f, ReadoutH = 0.0f;
	GetTextSize(Readout, ReadoutW, ReadoutH, GEngine->GetLargeFont(), 1.5f);

	DrawText(Readout, FLinearColor(0.85f, 0.85f, 0.90f),
		CentreX - ReadoutW * 0.5f, CentreY - ReadoutH * 0.5f, GEngine->GetLargeFont(), 1.5f);
}

void ADCCHUD::DrawInteractionPrompt(ADCCCharacterBase* Crawler)
{
	if (!Crawler || !GetWorld())
	{
		return;
	}

	// Three mutually exclusive states, checked most-committed first: already on a
	// wall, being asked about one, or looking for one.
	FString Prompt;
	FLinearColor Colour = HeadingColour;

	const ADCCClimbPoint* RopeNear = nullptr;
	if (!Crawler->IsClimbing())
	{
		for (TActorIterator<ADCCClimbPoint> It(GetWorld()); It; ++It)
		{
			if (It->bRope && It->IsWithinReach(Crawler))
			{
				RopeNear = *It;
				break;
			}
		}
	}
	if (Crawler->IsOnRope())
	{
		Prompt = TEXT("On the rope:  [W] climb   [S] slide down   [E] let go");
		Colour = BodyColour;
	}
	else if (RopeNear)
	{
		Prompt = TEXT("[E]  Climb the rope");
		Colour = FLinearColor(1.0f, 0.86f, 0.55f);
	}
	else if (const ADCCArcadeClimb* Climb = Cast<ADCCArcadeClimb>(GetArcadeArena()); Climb && Climb->NearMinerNote(Crawler))
	{
		// The old miner's note (2026-12-04): a prompt instead of a sign on posts, which stood in front of him.
		Prompt = TEXT("[E]  Read the old miner's note");
		Colour = FLinearColor(1.0f, 0.86f, 0.55f);
	}
	else if (Crawler->IsClimbing())
	{
		Prompt = TEXT("Keep holding [LMB] to climb.  Let go to drop.  [RMB] climbs down.");
		Colour = BodyColour;
	}
	else if (Crawler->IsClimbingEquipped())
	{
		Prompt = TEXT("Climbing ready: hold [LMB] and walk into a wall.");
		Colour = DimColour;
	}
	else if (const ADCCClimbPoint* Pending = Crawler->GetPendingClimbPoint())
	{
		// The question itself is authored on the climb point, so a particular
		// cliff can ask in its own voice.
		Prompt = FString::Printf(TEXT("%s   Click: yes   Right click: no"), *Pending->PromptText.ToString());
	}
	else if (Crawler->HasBeltArmed())
	{
		Prompt = FString::Printf(TEXT("%s ready: click to use it.  Right click puts it away."), *Crawler->GetArmedBeltName());
		Colour = FLinearColor(1.0f, 0.86f, 0.55f);
	}
	else if (!Crawler->GetSelectedSkillId().IsNone())
	{
		Prompt = TEXT("Click a surface to use the armed skill.");
		Colour = DimColour;
	}
	else
	{
		return;
	}

	float W = 0.0f, H = 0.0f;
	GetTextSize(Prompt, W, H, GEngine->GetMediumFont(), 1.0f);

	const float BoxX = Canvas->SizeX * 0.5f - W * 0.5f - 20.0f;
	const float BoxY = Canvas->SizeY * 0.62f;

	DrawRect(FLinearColor(0.02f, 0.03f, 0.06f, 0.78f), BoxX, BoxY - 8.0f, W + 40.0f, H + 20.0f);
	DrawText(Prompt, Colour, BoxX + 20.0f, BoxY, GEngine->GetMediumFont(), 1.0f);
}

void ADCCHUD::DrawStaminaBar(ADCCCharacterBase* Crawler)
{
	UDCCStatsComponent* Stats = Crawler ? Crawler->Stats : nullptr;
	if (!Stats || Stats->MaxStamina <= 0.0f)
	{
		return;
	}

	const float Fraction = Stats->GetStaminaFraction();
	// Fourteener's hunger (2026-11-15, Zoe: "have the hunger bar just steadily growing on the same bar as the stamina.
	// It just eats into the stamina"): hunger caps max stamina, so it is drawn as a dark band eating in from the right
	// end of this bar instead of a bar of its own. Cap is the share of the bar stamina can still fill.
	const UDCCWalletComponent* Wallet = Crawler->Wallet.Get();
	const bool bHunger = Wallet && Wallet->ClimbHunger >= 0.0f;
	const float Fed = bHunger ? FMath::Clamp(Wallet->ClimbHunger / 100.0f, 0.0f, 1.0f) : 1.0f;
	const float Cap = bHunger ? 0.35f + 0.65f * Fed : 1.0f;

	// Hidden at full stamina unless it is actively being spent. A bar that is
	// always there while nothing is draining it just teaches players to ignore it.
	// (Once hunger has bitten off a visible piece, it stays up, so you can see it coming.)
	// Full means full up to what hunger allows (2026-11-30: it read as always in use once hunger took a bite). It stays
	// up on its own only once you are properly hungry, as the warning.
	if (Fraction >= Cap - 0.01f && !Crawler->IsSprinting() && !Crawler->IsClimbing() && Fed >= 0.45f)
	{
		return;
	}

	constexpr float BarW = 260.0f;
	constexpr float BarH = 12.0f;

	const float BarX = Canvas->SizeX * 0.5f - BarW * 0.5f;
	const float BarY = Canvas->SizeY * 0.86f;

	DrawRect(FLinearColor(0.02f, 0.03f, 0.06f, 0.72f), BarX - 2.0f, BarY - 2.0f, BarW + 4.0f, BarH + 4.0f);

	// Reddens as it empties, so the "you are about to fall off this cliff"
	// warning is peripheral and does not need reading.
	const FLinearColor Fill = FMath::Lerp(
		FLinearColor(0.85f, 0.25f, 0.15f),
		FLinearColor(0.35f, 0.80f, 0.95f),
		FMath::Clamp(Fraction, 0.0f, 1.0f));

	DrawRect(Fill, BarX, BarY, BarW * FMath::Clamp(Fraction, 0.0f, 1.0f), BarH);
	if (bHunger && Cap < 0.999f)
	{
		// The bitten-off end: dark amber, with a bright edge where hunger meets what you can still use, and notches
		// so it reads as eaten rather than empty.
		const float HX = BarX + BarW * Cap;
		const float HW = BarW * (1.0f - Cap);
		const FLinearColor Hungry = Fed > 0.1f ? FLinearColor(0.55f, 0.32f, 0.08f, 0.95f) : FLinearColor(0.55f, 0.1f, 0.06f, 0.95f);
		DrawRect(Hungry, HX, BarY, HW, BarH);
		for (float N = HX + 6.0f; N < BarX + BarW - 2.0f; N += 9.0f)
		{
			DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.35f), N, BarY, 3.0f, BarH);
		}
		DrawRect(Fed > 0.1f ? FLinearColor(1.0f, 0.7f, 0.25f) : FLinearColor(1.0f, 0.3f, 0.2f), HX - 1.0f, BarY - 2.0f, 2.0f, BarH + 4.0f);
		const FString Note = Fed <= 0.1f ? TEXT("STARVING - eat something") : Fed < 0.45f ? TEXT("hungry") : TEXT("peckish");
		float NW = 0.0f, NH = 0.0f;
		GetTextSize(Note, NW, NH, GEngine->GetSmallFont(), 1.0f);
		DrawText(Note, Fed > 0.1f ? FLinearColor(1.0f, 0.72f, 0.3f) : FLinearColor(1.0f, 0.35f, 0.25f), BarX + BarW - NW, BarY - LineHeight);
	}
	DrawText(TEXT("Stamina"), DimColour, BarX, BarY - LineHeight);
}

float ADCCHUD::DrawStats(float X, float Y, ADCCCharacterBase* Crawler)
{
	UDCCStatsComponent* Stats = Crawler->Stats;
	if (!Stats)
	{
		return Y;
	}

	DrawText(TEXT("SCORES"), HeadingColour, X, Y);
	// Stat points (2026-11-22): a + under each score while there is one to spend.
	const int32 Unspent = Stats->GetUnspentStatPoints();
	if (Unspent > 0)
	{
		const float Pulse = GetWorld() ? 0.7f + 0.3f * FMath::Sin(GetWorld()->GetRealTimeSeconds() * 4.0f) : 1.0f;
		DrawText(FString::Printf(TEXT("%d STAT POINT%s TO SPEND"), Unspent, Unspent == 1 ? TEXT("") : TEXT("S")),
			FLinearColor(0.45f, 1.0f, 0.55f, Pulse), X + 90.0f, Y);
	}
	Y += LineHeight;

	static const TCHAR* Short[] = { TEXT("STR"), TEXT("INT"), TEXT("CON"), TEXT("DEX"), TEXT("CHA") };
	const float BoxW = 74.0f;
	const float Gap = 6.0f;
	for (int32 Index = 0; Index < static_cast<int32>(EDCCAbility::MAX) && Index < 5; ++Index)
	{
		const EDCCAbility Ability = static_cast<EDCCAbility>(Index);
		const int32 Score = Stats->GetEnhanced().GetScore(Ability);
		const int32 Modifier = Stats->GetAbilityModifier(Ability);
		const float BX = X + Index * (BoxW + Gap);
		DrawRect(FLinearColor(0.05f, 0.06f, 0.09f, 0.72f), BX, Y, BoxW, 52.0f);
		DrawText(Short[Index], DimColour, BX + 8.0f, Y + 2.0f, nullptr, 0.7f);
		DrawText(FString::Printf(TEXT("%d"), Score), BodyColour, BX + 8.0f, Y + 16.0f, nullptr, 1.05f);
		// A small token under the box for the banded modifier. Never a penalty.
		const float CX = BX + BoxW * 0.5f - 11.0f;
		const float CY = Y + 56.0f;
		DrawRect(FLinearColor(0.95f, 0.82f, 0.35f, 0.95f), CX + 3.0f, CY, 16.0f, 22.0f);
		DrawRect(FLinearColor(0.95f, 0.82f, 0.35f, 0.95f), CX, CY + 3.0f, 22.0f, 16.0f);
		DrawText(FString::Printf(TEXT("+%d"), Modifier), FLinearColor(0.12f, 0.08f, 0.02f), CX + 2.0f, CY + 4.0f, nullptr, 0.7f);
		if (Unspent > 0)
		{
			// The + button: top right of the score's box.
			const float PX = BX + BoxW - 26.0f, PY = Y + 4.0f;
			AddUiHitBox(FVector2D(PX, PY), FVector2D(22.0f, 22.0f), FName(*FString::Printf(TEXT("Stat|%d"), Index)), true, 3);
			DrawRect(FLinearColor(0.2f, 0.75f, 0.35f, 0.95f), PX, PY, 22.0f, 22.0f);
			DrawText(TEXT("+"), FLinearColor(0.02f, 0.08f, 0.03f), PX + 6.0f, PY + 1.0f, nullptr, 1.0f);
		}
	}
	Y += 84.0f;

	// What a point buys (2026-11-23, Zoe: "are stats currently actually tied to things ...?"). Every point above 4 adds
	// 5% to what its stat powers (UDCCRuleset::GetScorePowerMultiplier); the banded bonus to hit steps up less often.
	{
		static const TCHAR* Does[] = {
			TEXT("melee damage +5% a point"),
			TEXT("+1 mana a point, INT spells +5%"),
			TEXT("+2 health and +20 stamina a point"),
			TEXT("dodge, sprint and walk speed"),
			TEXT("CHA spells and heals +5% a point"),
		};
		for (int32 Index = 0; Index < 5; ++Index)
		{
			const EDCCAbility Ability = static_cast<EDCCAbility>(Index);
			const int32 Score = Stats->GetEnhanced().GetScore(Ability);
			const int32 Mod = Stats->GetAbilityModifier(Ability);
			int32 Next = Score + 1;
			UDCCRuleset* Rules = Stats->GetRuleset();
			while (Rules && Next < 400 && Rules->GetAbilityModifier(Next) <= Mod) { ++Next; }
			DrawText(Short[Index], HeadingColour, X, Y, nullptr, 0.9f);
			DrawText(Does[Index], BodyColour, X + 44.0f, Y, nullptr, 0.9f);
			DrawText(FString::Printf(TEXT("+%d at %d"), Mod + 1, Next), DimColour, X + 330.0f, Y, nullptr, 0.85f);
			Y += LineHeight;
		}
		Y += 6.0f;
	}

	DrawText(FString::Printf(TEXT("Health  %d / %d"), Stats->CurrentHitPoints, Stats->MaxHitPoints), BodyColour, X, Y);
	Y += LineHeight;
	DrawText(FString::Printf(TEXT("Mana    %d / %d"), Stats->CurrentManaPoints, Stats->MaxManaPoints), BodyColour, X, Y);
	Y += LineHeight;
	DrawText(FString::Printf(TEXT("Stamina %.0f / %.0f"), Stats->CurrentStamina, Stats->MaxStamina), BodyColour, X, Y);
	Y += LineHeight;

	UDCCRuleset* Ruleset = Stats->GetRuleset();
	const int32 EquipmentEvadeBonus = Crawler->Equipment ? Crawler->Equipment->GetEvadeBonus() : 0;
	const int32 Evade = Ruleset
		? Ruleset->GetDefenceValue(Stats->GetEnhanced(), Stats->Level, EquipmentEvadeBonus)
		: 0;
	DrawText(FString::Printf(TEXT("Evade   %d"), Evade), BodyColour, X, Y);
	Y += LineHeight;
	DrawText(Stats->IsAtMaxLevel() ? FString::Printf(TEXT("Level %d    MAX"), Stats->Level)
		: FString::Printf(TEXT("Level %d    %d / %d XP"), Stats->Level, Stats->ExperiencePoints, Stats->ExperienceToNextLevel), HeadingColour, X, Y);
	Y += LineHeight;

	Y += 6.0f;
	DrawText(TEXT("CLASS"), HeadingColour, X, Y);
	Y += LineHeight;
	if (const DCCBasicClasses::FClass* Class = DCCBasicClasses::Find(Crawler))
	{
		// One line, and the next thing it teaches if there is one (2026-11-21: the learned list is on SKILLS).
		DrawText(FString::Printf(TEXT("%s     %s"), Class->Name, *DCCBasicClasses::BonusLine(Crawler)), Class->Colour, X, Y);
		Y += LineHeight;
		if (const DCCBasicClasses::FNode* Next = DCCBasicClasses::NextLesson(Crawler))
		{
			DrawText(FString::Printf(TEXT("Next, at level %d: %s"), Next->Level, Next->Title), DimColour, X, Y);
			Y += LineHeight;
		}
		const int32 HaveLevel = Crawler->Stats ? Crawler->Stats->Level : 1;
		for (const DCCBasicClasses::FNode& Node : Class->Nodes)
		{
			if (Node.Level <= 0 || !Node.Title || !Node.Title[0])
			{
				continue;
			}
			const bool bKnow = HaveLevel >= Node.Level;
			const FString Detail = (Node.Line && Node.Line[0]) ? FString::Printf(TEXT("  %s"), Node.Line) : FString();
			DrawText(FString::Printf(TEXT("Lv %d  %s%s"), Node.Level, Node.Title, *Detail),
				bKnow ? BodyColour : DimColour, X, Y, nullptr, 0.85f);
			Y += LineHeight;
		}
	}
	else
	{
		DrawText(TEXT("Pick one. It stays with you, and each level teaches the next line."), DimColour, X, Y);
		Y += LineHeight + 4.0f;
		const TArray<DCCBasicClasses::FClass>& Classes = DCCBasicClasses::All();
		const float RowW = 400.0f;
		auto JobScore = [Crawler](const DCCBasicClasses::FClass& Job)
		{
			int32 Score = 0;
			if (!Crawler->Skills)
			{
				return 0;
			}
			for (const DCCBasicClasses::FNode& Node : Job.Nodes)
			{
				if (!Node.SkillId || !Node.SkillId[0])
				{
					continue;
				}
				for (const FDCCKnownSkill& Known : Crawler->Skills->KnownSkills)
				{
					if (Known.SkillId.ToString().Equals(Node.SkillId, ESearchCase::IgnoreCase))
					{
						Score += FMath::Max(1, Known.Rank);
					}
				}
			}
			return Score;
		};
		TArray<int32> Order;
		Order.Reserve(Classes.Num());
		for (int32 i = 0; i < Classes.Num(); ++i)
		{
			Order.Add(i);
		}
		Order.Sort([&](int32 A, int32 B) { return JobScore(Classes[A]) > JobScore(Classes[B]); });
		TSet<int32> Featured;
		for (int32 n = 0; n < Order.Num() && Featured.Num() < 2; ++n)
		{
			if (JobScore(Classes[Order[n]]) > 0)
			{
				Featured.Add(Order[n]);
			}
		}
		const FString Who = Crawler->GetPlayerState() ? Crawler->GetPlayerState()->GetPlayerName() : Crawler->GetName();
		FRandomStream Offer(GetTypeHash(Who) ^ 0x0DCC2026);
		TArray<int32> Rest;
		for (int32 i = 0; i < Classes.Num(); ++i)
		{
			if (!Featured.Contains(i))
			{
				Rest.Add(i);
			}
		}
		for (int32 n = Rest.Num() - 1; n > 0; --n)
		{
			Rest.Swap(n, Offer.RandRange(0, n));
		}
		for (int32 n = 0; n < Rest.Num() && Featured.Num() < 4; ++n)
		{
			Featured.Add(Rest[n]);
		}
		auto DrawJob = [&](int32 i, const TCHAR* Tag)
		{
			AddUiHitBox(FVector2D(X, Y), FVector2D(RowW, LineHeight + 4.0f),
				FName(*FString::Printf(TEXT("Class|%d"), i)), true, 2);
			DrawRect(Classes[i].Colour * 0.28f, X, Y, RowW, LineHeight + 4.0f);
			DrawText(Classes[i].Name, Classes[i].Colour, X + 8.0f, Y + 1.0f);
			DrawText(Tag ? FString::Printf(TEXT("%s  %s"), Tag, Classes[i].Blurb) : FString(Classes[i].Blurb), DimColour, X + 148.0f, Y + 1.0f, nullptr, 0.8f);
			Y += LineHeight + 6.0f;
		};
		for (int32 i = 0; i < Classes.Num(); ++i)
		{
			if (!Featured.Contains(i))
			{
				continue;
			}
			const bool bFit = JobScore(Classes[i]) > 0;
			DrawJob(i, bFit ? TEXT("FITS YOU") : TEXT("ALSO"));
		}
		for (int32 i = 0; i < Classes.Num(); ++i)
		{
			if (Featured.Contains(i))
			{
				continue;
			}
			DrawJob(i, nullptr);
		}
		DrawText(TEXT("A whole kind of action, not one trick."), DimColour, X, Y);
		Y += LineHeight;
	}
	if (Ruleset)
	{
		DrawText(FString::Printf(TEXT("Can lift %.0f kg"), Ruleset->GetCarryMassLimit(Stats->GetEnhanced())), DimColour, X, Y);
		Y += LineHeight;
	}

	const FName WeaponId = Crawler->Equipment
		? Crawler->Equipment->GetEquippedId(EDCCEquipmentSlot::MainHand)
		: NAME_None;
	const DCCAttackStyle::EStyle Style = DCCAttackStyle::FromId(WeaponId);
	FString ClipPath;
	float Rate = 1.0f;
	bool bBorrowed = true;
	DCCAttackStyle::ClipFor(Style, ClipPath, Rate, bBorrowed);
	Y += 4.0f;
	DrawText(TEXT("WEAPON"), HeadingColour, X, Y);
	Y += LineHeight;
	DrawText(FString::Printf(TEXT("%s   %s%s"),
		WeaponId.IsNone() ? TEXT("bare hands") : *WeaponId.ToString(),
		DCCAttackStyle::Name(Style),
		bBorrowed ? TEXT("  (stand-in clip)") : TEXT("")),
		BodyColour, X, Y);
	Y += LineHeight;

	return Y;
}

float ADCCHUD::DrawSkills(float X, float Y, ADCCCharacterBase* Crawler)
{
	UDCCSkillComponent* Skills = Crawler->Skills;
	if (!Skills)
	{
		return Y;
	}

	// The class perk tree (2026-11-22; cards 2026-11-23). Four levels, two perks each. You keep one. The first pick is
	// free; changing it later costs gold (DCCClassPerks::SwapFee), so a pick is a commitment you can buy back.
	if (const DCCBasicClasses::FClass* MyClass = DCCBasicClasses::Find(Crawler))
	{
		const int32 ClassIndex = DCCBasicClasses::IndexOf(Crawler);
		const int32 Level = Crawler->Stats ? Crawler->Stats->Level : 1;
		const int32 Gold = Crawler->Stats ? Crawler->Stats->Gold : 0;
		DrawText(FString::Printf(TEXT("%s PERKS"), *FString(MyClass->Name).ToUpper()), MyClass->Colour, X, Y, nullptr, 1.1f);
		if (const int32 Waiting = DCCClassPerks::Unpicked(Crawler))
		{
			const float Pulse = GetWorld() ? 0.7f + 0.3f * FMath::Sin(GetWorld()->GetRealTimeSeconds() * 4.0f) : 1.0f;
			DrawText(FString::Printf(TEXT("%d TO PICK"), Waiting), FLinearColor(0.45f, 1.0f, 0.55f, Pulse), X + 280.0f, Y, nullptr, 1.0f);
		}
		Y += LineHeight + 4.0f;
		DrawText(TEXT("Each level offers two perks. Click one to keep it."), DimColour, X, Y, nullptr, 0.9f);
		Y += LineHeight + 4.0f;
		const float RowW = 420.0f;
		for (int32 Tier = 0; Tier < DCCClassPerks::TierCount; ++Tier)
		{
			const int32 At = DCCClassPerks::TierLevel(Tier);
			const DCCClassPerks::FPerk* A = DCCClassPerks::Get(ClassIndex, Tier, 0);
			const DCCClassPerks::FPerk* B = DCCClassPerks::Get(ClassIndex, Tier, 1);
			if (Level < At)
			{
				DrawText(FString::Printf(TEXT("LEVEL %d (locked)   %s  or  %s"), At, A ? A->Name : TEXT("?"), B ? B->Name : TEXT("?")), DimColour, X, Y, nullptr, 0.85f);
				Y += LineHeight + 2.0f;
				continue;
			}
			const int32 Chosen = DCCClassPerks::Picked(Crawler, Tier);
			const int32 Fee = DCCClassPerks::SwapFee(Tier);
			DrawText(FString::Printf(TEXT("LEVEL %d"), At), HeadingColour, X, Y, nullptr, 1.0f);
			DrawText(Chosen < 0 ? FString(TEXT("pick one, free")) : FString::Printf(TEXT("changing costs %d gold"), Fee),
				Chosen < 0 ? FLinearColor(0.45f, 1.0f, 0.55f) : DimColour, X + 100.0f, Y + 1.0f, nullptr, 0.85f);
			Y += LineHeight + 2.0f;
			for (int32 Option = 0; Option < 2; ++Option)
			{
				const DCCClassPerks::FPerk* Perk = Option == 0 ? A : B;
				if (!Perk)
				{
					continue;
				}
				const bool bOn = Chosen == Option;
				const bool bCanSwap = Chosen < 0 || bOn || Gold >= Fee;
				const float RowH = 64.0f;
				AddUiHitBox(FVector2D(X, Y), FVector2D(RowW, RowH), FName(*FString::Printf(TEXT("Perk|%d|%d"), Tier, Option)), true, 3);
				DrawRect(bOn ? MyClass->Colour * 0.45f : FLinearColor(0.06f, 0.07f, 0.11f, 0.85f), X, Y, RowW, RowH);
				DrawRect(bOn ? MyClass->Colour : FLinearColor(0.3f, 0.32f, 0.4f, 0.8f), X, Y, 4.0f, RowH);
				DrawText(Perk->Name, bOn ? FLinearColor::White : Chosen >= 0 ? DimColour : BodyColour, X + 12.0f, Y + 4.0f, nullptr, 1.05f);
				DrawText(DCCClassPerks::EffectLine(*Perk), FLinearColor(0.55f, 1.0f, 0.65f, bOn || Chosen < 0 ? 1.0f : 0.75f), X + 12.0f, Y + 24.0f, nullptr, 0.9f);
				DrawText(Perk->Blurb, FLinearColor(0.78f, 0.75f, 0.85f, bOn ? 1.0f : 0.75f), X + 12.0f, Y + 42.0f, nullptr, 0.8f);
				// The verb, on the right.
				const FString Verb = bOn ? FString(TEXT("KEPT")) : Chosen < 0 ? FString(TEXT("PICK")) : FString::Printf(TEXT("SWAP %dg"), Fee);
				const FLinearColor VerbColour = bOn ? FLinearColor(0.5f, 1.0f, 0.6f) : bCanSwap ? FLinearColor(1.0f, 0.85f, 0.4f) : FLinearColor(0.7f, 0.4f, 0.35f);
				float VW = 0.0f, VH = 0.0f;
				GetTextSize(Verb, VW, VH, nullptr, 0.95f);
				DrawText(Verb, VerbColour, X + RowW - VW - 10.0f, Y + 4.0f, nullptr, 0.95f);
				Y += RowH + 4.0f;
			}
			Y += 4.0f;
		}
		Y += 8.0f;
	}

	DrawText(TEXT("Skills"), HeadingColour, X, Y);
	Y += LineHeight;

	if (Skills->KnownSkills.IsEmpty())
	{
		DrawText(TEXT("  (none yet - try something untrained)"), DimColour, X, Y);
		return Y + LineHeight;
	}

	for (int32 Index = 0; Index < Skills->KnownSkills.Num(); ++Index)
	{
		const FDCCKnownSkill& Known = Skills->KnownSkills[Index];

		FDCCSkillDef Definition;
		const bool bResolved = Skills->FindSkill(Known.SkillId, Definition);

		const FString Name = bResolved && !Definition.DisplayName.IsEmpty()
			? Definition.DisplayName.ToString()
			: Known.SkillId.ToString();

		// The number is the key that arms this skill, so the list doubles as the
		// keybind reference rather than needing a second one somewhere else.
		const FString Slot = Index < 9
			? FString::Printf(TEXT("[%d]"), Index + 1)
			: TEXT("   ");

		// The advancement mark is shown because it is otherwise invisible state
		// that decides whether this skill can rank up at the next interval.
		const int32 Mana = bResolved ? Definition.ManaCost : 0;
		const float Cool = bResolved ? Definition.CooldownSeconds : 0.0f;
		const FString Line = FString::Printf(TEXT("%s %s  R%d  %d mana  %.0fs %s"),
			*Slot, *Name, Known.Rank, Mana, Cool, Known.bAdvancementMark ? TEXT("*") : TEXT(""));

		const bool bArmed = Crawler->GetSelectedSkillId() == Known.SkillId;

		DrawText(Line, bArmed ? HeadingColour : BodyColour, X, Y);
		if (Index > 0)
		{
			AddUiHitBox(FVector2D(X + 330.0f, Y), FVector2D(52.0f, LineHeight),
				FName(*FString::Printf(TEXT("Belt|%d"), Index)), true, 3);
			DrawText(TEXT("BELT"), HeadingColour, X + 334.0f, Y);
		}
		Y += LineHeight;
	}

	DrawText(TEXT("  * used since last advancement"), DimColour, X, Y);
	Y += LineHeight;

	if (!Crawler->GetSelectedSkillId().IsNone())
	{
		DrawText(TEXT("  Armed - click a target in the world"), HeadingColour, X, Y);
		Y += LineHeight;
	}

	return Y;
}

float ADCCHUD::DrawInventory(float X, float Y, ADCCCharacterBase* Crawler)
{
	DrawText(TEXT("Inventory"), HeadingColour, X, Y);
	Y += LineHeight;

	// Held and stowed are genuinely different states - one is a physical object
	// in your hands that can be thrown, the other is a record in a bag - so the
	// menu shows them separately rather than pretending they are one list.
	if (UDCCCarryComponent* Carry = Crawler->Carry)
	{
		if (ADCCPickup* Held = Carry->CarriedPickup)
		{
			const FString Name = Held->DisplayName.IsEmpty()
				? Held->GetClass()->GetName()
				: Held->DisplayName.ToString();

			DrawText(FString::Printf(TEXT("  Holding: %s (%.0f kg)"), *Name, Held->MassKilograms),
				BodyColour, X, Y);
		}
		else
		{
			DrawText(TEXT("  Holding: nothing"), DimColour, X, Y);
		}
		Y += LineHeight;
	}

	// Previously shown nowhere except the vendor menu, which meant a player's
	// own gold total was invisible for the entire rest of the game - the
	// single most basic "what do I have" question this tab exists to answer.
	if (Crawler->Stats)
	{
		DrawText(FString::Printf(TEXT("  Gold: %d"), Crawler->Stats->Gold), BodyColour, X, Y);
		Y += LineHeight;
	}

	// KEY ITEMS (2026-12-04): the pet carrier. Zoe: "make sure I can put baby zophie in a carrier". Owning a pet comes with the
	// carrier; one button puts her in (she stops following you into games) or lets her out again. Kept in the profile.
	if (const UDCCWalletComponent* Wallet = Crawler->Wallet; Wallet && (Wallet->PetFlags & UDCCWalletComponent::PetHasZophie))
	{
		DrawText(TEXT("Key items"), HeadingColour, X, Y);
		Y += LineHeight;
		const bool bIn = (Wallet->PetFlags & UDCCWalletComponent::PetZophieCarried) != 0;
		DrawText(bIn ? TEXT("  Pet Carrier: Lil' Zophie is napping inside.") : TEXT("  Pet Carrier: empty. Lil' Zophie is out with you."),
			BodyColour, X, Y);
		Y += LineHeight;
		const FString Label = bIn ? TEXT("LET HER OUT") : TEXT("PUT HER IN THE CARRIER");
		float TW = 0.0f, TH = 0.0f;
		GetTextSize(Label, TW, TH, GEngine->GetSmallFont(), 1.1f);
		const float BW = TW + 36.0f, BH = 32.0f, BX = X + 16.0f;
		const FLinearColor Edge(1.0f, 0.75f, 0.85f);
		DrawStyledRect(FLinearColor(0.16f, 0.1f, 0.13f, 0.95f), BX, Y, BW, BH, 8.0f, Edge);
		DrawText(Label, Edge, BX + 18.0f, Y + (BH - TH) * 0.5f, GEngine->GetSmallFont(), 1.1f);
		AddUiHitBox(FVector2D(BX, Y), FVector2D(BW, BH), FName(bIn ? TEXT("PetCarrier|0") : TEXT("PetCarrier|1")), true, 5);
		Y += BH + 10.0f;
	}

	UDCCInventoryComponent* Inventory = Crawler->FindComponentByClass<UDCCInventoryComponent>();
	if (!Inventory)
	{
		return Y;
	}

	DrawText(FString::Printf(TEXT("  Stowed %d / %d  (%.0f kg)"),
		Inventory->Items.Num(), Inventory->Capacity, Inventory->GetTotalMass()), DimColour, X, Y);
	Y += LineHeight;

	for (int32 Index = 0; Index < Inventory->Items.Num(); ++Index)
	{
		const FDCCInventoryItem& Item = Inventory->Items[Index];
		const bool bIsGear = !Item.EquipmentItemId.IsNone();

		// DROP at the front of every row: sets the item down in front of you (2026-12-07, Zoe: a "drop here" for items).
		constexpr float DropW = 50.0f;
		DrawStyledRect(FLinearColor(0.12f, 0.1f, 0.09f, 0.95f), X + 4.0f, Y + 1.0f, DropW - 8.0f, LineHeight - 2.0f, 4.0f, DimColour);
		DrawText(TEXT("DROP"), DimColour, X + 8.0f, Y + 2.0f, GEngine->GetSmallFont(), 0.8f);
		AddUiHitBox(FVector2D(X + 4.0f, Y), FVector2D(DropW - 8.0f, LineHeight),
			FName(*FString::Printf(TEXT("Drop|%d|%s"), Index, *Item.EquipmentItemId.ToString())), true, 2);

		if (bIsGear)
		{
			constexpr float RowWidth = 330.0f;
			AddUiHitBox(FVector2D(X + DropW, Y), FVector2D(RowWidth, LineHeight),
				FName(*FString::Printf(TEXT("Equip|%d"), Index)), /*bConsumesInput=*/true, /*Priority=*/1);
		}

		DrawText(FString::Printf(TEXT("%d. %s (%.0f kg)%s"),
			Index + 1, *Item.DisplayName.ToString(), Item.MassKilograms,
			bIsGear ? TEXT("  [click to equip]") : TEXT("")), BodyColour, X + DropW, Y);
		Y += LineHeight;
	}

	// An empty bag with no explanation reads as broken rather than empty - see
	// ShowNotice's own doc comment on why this project treats silence as the
	// worst possible feedback.
	if (Inventory->Items.IsEmpty())
	{
		DrawText(TEXT("    Nothing stowed yet."), DimColour, X, Y);
		Y += LineHeight;
	}

	// Whole corpses or chests carried away via "Stow Body" rather than looted on
	// the spot. Click a row to empty it at your feet - the same "Loot All" verb
	// the loot menu itself offers, just reached from the pack instead of from
	// standing over the thing.
	if (!Inventory->StowedRemains.IsEmpty())
	{
		Y += 4.0f;
		DrawText(TEXT("  Stowed remains (click to dump in front of you)"), HeadingColour, X, Y);
		Y += LineHeight;

		for (int32 Index = 0; Index < Inventory->StowedRemains.Num(); ++Index)
		{
			const FDCCStowedRemains& Remains = Inventory->StowedRemains[Index];

			constexpr float RowWidth = 380.0f;
			AddUiHitBox(FVector2D(X, Y), FVector2D(RowWidth, LineHeight),
				FName(*FString::Printf(TEXT("Stow|%d"), Index)), /*bConsumesInput=*/true, /*Priority=*/1);

			const int32 ItemCount = Remains.Contents.Num();
			DrawText(FString::Printf(TEXT("    %s (%d item%s)"),
				*Remains.DisplayName.ToString(), ItemCount, ItemCount == 1 ? TEXT("") : TEXT("s")),
				BodyColour, X, Y);
			Y += LineHeight;
		}
	}

	// Drinks bought and stowed for later rather than drunk at the bar. Click a
	// row to drink one now - same click-to-act convention as Stowed Remains
	// above, just a different verb.
	if (!Inventory->StowedConsumables.IsEmpty())
	{
		Y += 4.0f;
		DrawText(TEXT("  Stowed drinks (click to drink)"), HeadingColour, X, Y);
		Y += LineHeight;

		for (int32 Index = 0; Index < Inventory->StowedConsumables.Num(); ++Index)
		{
			const FDCCStowedConsumable& Stowed = Inventory->StowedConsumables[Index];

			constexpr float RowWidth = 380.0f;
			AddUiHitBox(FVector2D(X, Y), FVector2D(RowWidth, LineHeight),
				FName(*FString::Printf(TEXT("Drink|%d"), Index)), /*bConsumesInput=*/true, /*Priority=*/1);

			DrawText(FString::Printf(TEXT("    %s x%d"), *Stowed.DisplayName.ToString(), Stowed.Quantity),
				BodyColour, X, Y);
			Y += LineHeight;
		}
	}

	return Y;
}

namespace
{
	/**
	 * A little pixel mouse with its middle button (the wheel) lit, the button-prompt symbol for "middle click"
	 * (2026-11-17, Zoe: "instead of mmb can you just show a diagram type symbol of the mmb like other games might").
	 * Drawn in code, 9 x 12 pixels; draw it at a whole multiple so it stays crisp.
	 */
	UTexture2D* MiddleMouseIcon()
	{
		static TStrongObjectPtr<UTexture2D> Cached;
		if (Cached.IsValid())
		{
			return Cached.Get();
		}
		static const TCHAR* Rows[] = {
			TEXT("..#####.."),
			TEXT(".#..W..#."),
			TEXT("#...W...#"),
			TEXT("#...W...#"),
			TEXT("#########"),
			TEXT("#.......#"),
			TEXT("#.......#"),
			TEXT("#.......#"),
			TEXT("#.......#"),
			TEXT("#.......#"),
			TEXT(".#.....#."),
			TEXT("..#####.."),
		};
		constexpr int32 W = 9, H = 12;
		UTexture2D* Texture = UTexture2D::CreateTransient(W, H, PF_B8G8R8A8);
		if (!Texture || !Texture->GetPlatformData() || Texture->GetPlatformData()->Mips.IsEmpty())
		{
			return nullptr;
		}
		Texture->Filter = TF_Nearest;
		Texture->SRGB = true;
		const FColor Body(215, 220, 235, 255), Fill(30, 34, 48, 230), Wheel(255, 205, 90, 255);
		TArray<FColor> Pixels;
		Pixels.Init(FColor(0, 0, 0, 0), W * H);
		for (int32 Y = 0; Y < H; ++Y)
		{
			// Inside the outline is a dark fill, so the shape reads on any background.
			int32 First = -1, Last = -1;
			for (int32 X = 0; X < W; ++X)
			{
				if (Rows[Y][X] != TEXT('.')) { First = First < 0 ? X : First; Last = X; }
			}
			for (int32 X = 0; X < W; ++X)
			{
				const TCHAR C = Rows[Y][X];
				Pixels[Y * W + X] = C == TEXT('#') ? Body : C == TEXT('W') ? Wheel : (X > First && X < Last ? Fill : FColor(0, 0, 0, 0));
			}
		}
		FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
		FMemory::Memcpy(Mip.BulkData.Lock(LOCK_READ_WRITE), Pixels.GetData(), W * H * sizeof(FColor));
		Mip.BulkData.Unlock();
		Texture->UpdateResource();
		Cached = TStrongObjectPtr<UTexture2D>(Texture);
		return Texture;
	}
}

void ADCCHUD::DrawHotbar(ADCCCharacterBase* Crawler)
{
	if (!Crawler || !Canvas)
	{
		return;
	}

	// The belt (2026-11-16): every slot the number keys reach, built from what this crawler has right now.
	TArray<FDCCBeltEntry> Belt;
	Crawler->GetBelt(Belt);
	if (Belt.IsEmpty())
	{
		return;
	}
	const int32 SlotCount = Belt.Num();
	const float Gap = 6.0f;
	const float SlotW = FMath::Min(108.0f, (Canvas->SizeX - 40.0f - (SlotCount - 1) * Gap) / SlotCount);
	constexpr float SlotH = 46.0f;
	const float TotalW = SlotCount * SlotW + (SlotCount - 1) * Gap;
	const float StartX = (Canvas->SizeX - TotalW) * 0.5f;
	const float Y = Canvas->SizeY - SlotH - 22.0f;
	const int32 Chars = FMath::Max(6, FMath::FloorToInt((SlotW - 24.0f) / 7.5f));
	UDCCSkillComponent* SkillComp = Crawler->Skills;
	const FName ArmedSkill = Crawler->GetSelectedSkillId();

	// Click, drag and drop (2026-12-07). Only while the cursor is out (Tab and the other menus): in play the mouse aims.
	// A press is caught by the slot's hit box (NotifyHitBoxClick, "Hot|"); here it is finished on release. A click picks
	// the slot (press 1-9 to move it), a drag onto another slot swaps the two, a drag up off the bar takes it off the belt.
	float MouseX = 0.0f, MouseY = 0.0f;
	const bool bMouse = PlayerOwner && PlayerOwner->bShowMouseCursor && PlayerOwner->GetMousePosition(MouseX, MouseY);
	auto SlotUnder = [&](float MX, float MY) -> int32
	{
		for (int32 i = 0; i < SlotCount; ++i)
		{
			const float SX = StartX + i * (SlotW + Gap);
			if (MX >= SX - Gap * 0.5f && MX <= SX + SlotW + Gap * 0.5f && MY >= Y - 6.0f && MY <= Y + SlotH + 6.0f)
			{
				return i;
			}
		}
		return INDEX_NONE;
	};
	if (HotDragFrom >= 0)
	{
		const bool bHeld = FSlateApplication::IsInitialized() && FSlateApplication::Get().GetPressedMouseButtons().Contains(EKeys::LeftMouseButton);
		if (!bMouse || !Belt.IsValidIndex(HotDragFrom))
		{
			HotDragFrom = -1;
		}
		else if (bHeld)
		{
			bHotDragMoved |= FVector2D::Distance(FVector2D(MouseX, MouseY), HotDragStart) > 8.0f;
		}
		else
		{
			const FDCCBeltEntry& From = Belt[HotDragFrom];
			const FString Key = ADCCCharacterBase::BeltPinKey(From);
			const int32 To = SlotUnder(MouseX, MouseY);
			if (!bHotDragMoved || To == HotDragFrom)
			{
				Crawler->PickForBelt(Key, From.Name);
			}
			else if (SkillComp && To != INDEX_NONE)
			{
				// Swap: what was there goes where the dragged one came from, sent first so the second does not undo it.
				const FString Displaced = ADCCCharacterBase::BeltPinKey(Belt[To]);
				if (!Displaced.IsEmpty() && Displaced != Key)
				{
					SkillComp->Server_SetBeltKey(Displaced, HotDragFrom + 1);
				}
				SkillComp->Server_SetBeltKey(Key, To + 1);
			}
			else if (SkillComp && MouseY < Y - 40.0f)
			{
				SkillComp->Server_SetBeltKey(Key, -1);
				Crawler->ShowLocalNotice(FText::FromString(FString::Printf(TEXT("%s is off the belt. Put it back from Tab, INVENTORY."), *From.Name)));
			}
			HotDragFrom = -1;
		}
	}

	for (int32 Index = 0; Index < SlotCount; ++Index)
	{
		const FDCCBeltEntry& E = Belt[Index];
		const float SlotX = StartX + Index * (SlotW + Gap);
		if (bMouse)
		{
			AddUiHitBox(FVector2D(SlotX, Y), FVector2D(SlotW, SlotH), FName(*FString::Printf(TEXT("Hot|%d"), Index)), true, 4);
		}
		const bool bLifted = HotDragFrom == Index && bHotDragMoved;
		const bool bPicked = Crawler->IsPickingForBelt() && Crawler->GetBeltPickName() == E.Name;
		const bool bArmed = E.Kind == EDCCBelt::Skill ? (!ArmedSkill.IsNone() && ArmedSkill == E.ItemId) : Crawler->IsBeltArmed(E);
		const bool bReady = E.Cooldown <= 0.0f && E.Count != 0;

		// Border: gold when armed, green when a switch is on, grey otherwise. Then the dark fill.
		const FLinearColor Border = bPicked || bLifted ? FLinearColor(0.45f, 0.85f, 1.0f, 1.0f)
			: bArmed ? FLinearColor(0.85f, 0.70f, 0.20f, 0.95f)
			: E.bOn ? FLinearColor(0.35f, 0.80f, 0.50f, 0.85f)
			: FLinearColor(0.42f, 0.44f, 0.52f, 0.55f);
		DrawRect(Border, SlotX - 2.0f, Y - 2.0f, SlotW + 4.0f, SlotH + 4.0f);
		if (HotDragFrom >= 0 && bHotDragMoved && Index != HotDragFrom && SlotUnder(MouseX, MouseY) == Index)
		{
			DrawRect(FLinearColor(0.45f, 0.85f, 1.0f, 0.9f), SlotX - 4.0f, Y - 4.0f, SlotW + 8.0f, SlotH + 8.0f); // the drop target
		}
		DrawRect(FLinearColor(0.02f, 0.03f, 0.06f, 0.85f), SlotX, Y, SlotW, SlotH);

		// A cooldown drains from the bottom up.
		float CooldownMax = 0.0f;
		if (E.Kind == EDCCBelt::Skill && SkillComp)
		{
			FDCCSkillDef Def;
			CooldownMax = SkillComp->FindSkill(E.ItemId, Def) ? Def.CooldownSeconds : 0.0f;
		}
		else if (E.Kind == EDCCBelt::Grapple && Crawler->Wallet)
		{
			CooldownMax = DCCChopShop::GrappleCooldown(Crawler->Wallet->ChopLevel(DCCChopShop::Grapple));
		}
		if (E.Cooldown > 0.0f && CooldownMax > 0.0f)
		{
			const float Fraction = FMath::Clamp(E.Cooldown / CooldownMax, 0.0f, 1.0f);
			DrawRect(FLinearColor(0.35f, 0.10f, 0.10f, 0.55f), SlotX, Y + SlotH * (1.0f - Fraction), SlotW, SlotH * Fraction);
		}

		DrawText(FString::Printf(TEXT("%d"), Index + 1), HeadingColour, SlotX + 5.0f, Y + 3.0f);

		// The skill's icon when its row has one; otherwise the name.
		UTexture2D* IconTexture = nullptr;
		if (E.Kind == EDCCBelt::Skill && SkillComp)
		{
			FDCCSkillDef Def;
			IconTexture = SkillComp->FindSkill(E.ItemId, Def) ? Def.Icon.LoadSynchronous() : nullptr;
		}
		if (IconTexture)
		{
			DrawTexture(IconTexture, SlotX + 19.0f, Y + 2.0f, 28.0f, 28.0f, 0.0f, 0.0f, 1.0f, 1.0f, bReady ? FLinearColor::White : FLinearColor(0.5f, 0.5f, 0.5f, 1.0f));
		}
		else
		{
			const FString Name = E.Name.Len() > Chars ? E.Name.Left(Chars - 1).TrimEnd() + TEXT(".") : E.Name;
			DrawText(Name, bReady ? BodyColour : DimColour, SlotX + 19.0f, Y + 3.0f);
		}

		// The second line: how long, how many, on or off, or how it is used.
		FString Detail;
		FLinearColor DetailColour = DimColour;
		bool bMouseHint = false;
		if (E.Cooldown > 0.0f)
		{
			Detail = FString::Printf(TEXT("%.0fs"), E.Cooldown);
			DetailColour = FLinearColor(0.90f, 0.55f, 0.45f);
		}
		else if (E.Kind == EDCCBelt::Lamp || E.Kind == EDCCBelt::BodyCam || E.Kind == EDCCBelt::Torch || E.Kind == EDCCBelt::Fly
			|| E.Kind == EDCCBelt::Boombox)
		{
			Detail = E.bOn ? (E.Kind == EDCCBelt::BodyCam ? TEXT("REC") : E.Kind == EDCCBelt::Boombox ? TEXT("playing") : TEXT("on")) : TEXT("off");
			DetailColour = E.bOn ? (E.Kind == EDCCBelt::BodyCam ? FLinearColor(1.0f, 0.35f, 0.3f) : FLinearColor(1.0f, 0.85f, 0.55f)) : DimColour;
		}
		else if (E.Choices > 1)
		{
			// The food slot with more than one kind: the middle mouse button picks.
			Detail = FString::Printf(TEXT("x%d   %d/%d"), E.Count, FMath::Max(1, Crawler->GetFoodIndex() + 1), E.Choices);
			bMouseHint = true;
		}
		else if (E.Count >= 0)
		{
			Detail = FString::Printf(TEXT("x%d"), E.Count);
		}
		else if (E.Kind == EDCCBelt::Skill && SkillComp)
		{
			const FDCCKnownSkill* Known = SkillComp->KnownSkills.FindByPredicate([&E](const FDCCKnownSkill& K) { return K.SkillId == E.ItemId; });
			Detail = Known ? FString::Printf(TEXT("R%d"), Known->Rank) : FString();
		}
		else if (E.bAimed)
		{
			Detail = bArmed ? TEXT("click!") : TEXT("aim");
			DetailColour = bArmed ? FLinearColor(1.0f, 0.86f, 0.55f) : DimColour;
		}
		else if (E.Kind == EDCCBelt::Grapple)
		{
			Detail = TEXT("ready");
			DetailColour = FLinearColor(0.75f, 0.9f, 1.0f);
		}
		DrawText(Detail, DetailColour, SlotX + 6.0f, Y + SlotH - 18.0f);
		// The food slot: a little mouse with the middle button lit, in the bottom right corner (middle click: next food).
		if (bMouseHint)
		{
			if (UTexture2D* Mouse = MiddleMouseIcon())
			{
				DrawTexture(Mouse, SlotX + SlotW - 22.0f, Y + SlotH - 27.0f, 18.0f, 24.0f, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor::White, BLEND_Translucent);
			}
		}
	}

	// What is being carried follows the mouse; and what a pick is waiting for is said over the bar.
	FString Hint;
	if (HotDragFrom >= 0 && bHotDragMoved && Belt.IsValidIndex(HotDragFrom))
	{
		const FString Name = Belt[HotDragFrom].Name;
		float TW = 0.0f, TH = 0.0f;
		GetTextSize(Name, TW, TH);
		DrawRect(FLinearColor(0.45f, 0.85f, 1.0f, 0.95f), MouseX + 12.0f, MouseY - 2.0f, TW + 16.0f, TH + 8.0f);
		DrawRect(FLinearColor(0.02f, 0.03f, 0.06f, 0.95f), MouseX + 14.0f, MouseY, TW + 12.0f, TH + 4.0f);
		DrawText(Name, FLinearColor::White, MouseX + 20.0f, MouseY + 2.0f);
		Hint = SlotUnder(MouseX, MouseY) != INDEX_NONE ? TEXT("Let go to swap") : MouseY < Y - 40.0f ? TEXT("Let go to take it off the belt") : FString();
	}
	else if (Crawler->IsPickingForBelt())
	{
		Hint = FString::Printf(TEXT("%s: press 1-9 to put it there"), *Crawler->GetBeltPickName());
	}
	else if (bMouse && bShowMenu)
	{
		Hint = TEXT("Click a slot, then a number to move it. Or drag it.");
	}
	if (!Hint.IsEmpty())
	{
		float HW = 0.0f, HH = 0.0f;
		GetTextSize(Hint, HW, HH);
		DrawText(Hint, Crawler->IsPickingForBelt() ? FLinearColor(0.55f, 0.9f, 1.0f) : DimColour, (Canvas->SizeX - HW) * 0.5f, Y - HH - 8.0f);
	}
}

void ADCCHUD::DrawInspectedGear(ADCCCharacterBase* Crawler)
{
	if (!Crawler || !Canvas)
	{
		return;
	}

	ADCCCharacterBase* Subject = Crawler->GetInspectedCharacter();
	if (!Subject)
	{
		return;
	}

	// Left of the conversation menu, which sits on the right - the two are read
	// together, so they must not overlap.
	if (Crawler->IsTrading())
	{
		DrawTradePanel(Crawler, Subject, Canvas->SizeX - 380.0f - 520.0f - 40.0f, Canvas->SizeY * 0.5f - 200.0f);
		return;
	}
	constexpr float PanelW = 330.0f;
	const float X = Canvas->SizeX - 380.0f - PanelW - 40.0f;
	float Y = Canvas->SizeY * 0.5f - 120.0f;

	static const TCHAR* SlotNames[] = { TEXT("Main"), TEXT("Off"), TEXT("Head"), TEXT("Body"), TEXT("Trinket"),
		TEXT("Back"), TEXT("Pauldrons"), TEXT("Numbers"), TEXT("Aura"), TEXT("Outfit") };
	static_assert(UE_ARRAY_COUNT(SlotNames) == int32(EDCCEquipmentSlot::MAX), "one name per equipment slot");

	UDCCEquipmentComponent* Gear = Subject->Equipment;
	UDCCInventoryComponent* Pack = Subject->Inventory;

	int32 Lines = 2 + static_cast<int32>(EDCCEquipmentSlot::MAX);
	Lines += Pack ? FMath::Max(1, Pack->Items.Num()) + 1 : 0;

	const float PanelH = Lines * LineHeight + 24.0f;

	DrawPolishedPanel(X - 12.0f, Y - 12.0f, PanelW + 24.0f, PanelH + 8.0f);

	const FString Name = Subject->DisplayName.IsEmpty()
		? Subject->GetActorNameOrLabel()
		: Subject->DisplayName.ToString();

	DrawText(FString::Printf(TEXT("%s - carrying"), *Name), HeadingColour, X, Y);
	Y += LineHeight + 4.0f;

	for (int32 Index = 0; Index < static_cast<int32>(EDCCEquipmentSlot::MAX); ++Index)
	{
		const EDCCEquipmentSlot Slot = static_cast<EDCCEquipmentSlot>(Index);

		FString Line = FString::Printf(TEXT("  %-8s -"), SlotNames[Index]);

		if (Gear)
		{
			const FName ItemId = Gear->GetEquippedId(Slot);

			FDCCEquipmentDef Def;
			if (!ItemId.IsNone() && Gear->FindItem(ItemId, Def))
			{
				// The die is the number that decides whether swapping is worth
				// arguing about, so it goes on the same line as the name.
				Line = Def.WeaponDamageDie > 0
					? FString::Printf(TEXT("  %-8s %s (d%d)"),
						SlotNames[Index], *Def.DisplayName.ToString(), Def.WeaponDamageDie)
					: FString::Printf(TEXT("  %-8s %s"),
						SlotNames[Index], *Def.DisplayName.ToString());
			}
		}

		DrawText(Line, BodyColour, X, Y);
		Y += LineHeight;
	}

	if (!Pack)
	{
		return;
	}

	Y += 4.0f;
	DrawText(TEXT("  Pack"), HeadingColour, X, Y);
	Y += LineHeight;

	if (Pack->Items.IsEmpty())
	{
		DrawText(TEXT("    (empty)"), DimColour, X, Y);
		return;
	}

	for (const FDCCInventoryItem& Item : Pack->Items)
	{
		DrawText(FString::Printf(TEXT("    %s (%.0f kg)"),
			*Item.DisplayName.ToString(), Item.MassKilograms), DimColour, X, Y);
		Y += LineHeight;
	}
}

void ADCCHUD::DrawInteractionMenu(ADCCCharacterBase* Crawler)
{
	if (!Crawler || !Canvas)
	{
		return;
	}

	ADCCCharacterBase* Target = Crawler->GetInteractionTarget();

	// The armed half of the mid-combat two-step. Without this the first E press
	// would appear to do nothing at all, which is worse than the problem the
	// confirmation was added to solve.
	if (!Target)
	{
		if (const ADCCCharacterBase* Pending = Crawler->GetPendingTalkTarget())
		{
			FString Name = Pending->DisplayName.IsEmpty()
				? Pending->GetActorNameOrLabel()
				: Pending->DisplayName.ToString();
			Name.Split(TEXT("\n"), &Name, nullptr); // a rival's tag is "Name / ROLE / job": the name alone here

			const FString Prompt = FString::Printf(TEXT("Press E again to talk to %s"), *Name);

			float PromptW = 0.0f, PromptH = 0.0f;
			GetTextSize(Prompt, PromptW, PromptH, GEngine->GetMediumFont(), 1.0f);

			const float PromptX = (Canvas->SizeX - PromptW) * 0.5f;
			const float PromptY = Canvas->SizeY * 0.62f;

			DrawRect(FLinearColor(0.02f, 0.03f, 0.06f, 0.75f),
				PromptX - 14.0f, PromptY - 6.0f, PromptW + 28.0f, PromptH + 12.0f);

			DrawText(Prompt, FLinearColor(1.0f, 0.88f, 0.60f),
				PromptX, PromptY, GEngine->GetMediumFont(), 1.0f);
		}

		return;
	}

	const TArray<FDCCInteractionEntry>& Options = Crawler->GetInteractionOptions();
	if (Options.IsEmpty())
	{
		return;
	}

	const int32 Selected = Crawler->GetInteractionIndex();

	constexpr float PanelW = 380.0f;
	const float X = Canvas->SizeX - PanelW - 40.0f;
	float Y = Canvas->SizeY * 0.5f - (Options.Num() * LineHeight) * 0.5f;

	// A rival's tag is several lines ("Wren / LINE COACH / lowers a rope"): drawn as one, the extra lines ran down over
	// the options (2026-11-30). The name on its own line, the rest dim on one line under it.
	FString Name = Target->DisplayName.IsEmpty()
		? Target->GetActorNameOrLabel()
		: Target->DisplayName.ToString();
	TArray<FString> NameLines;
	Name.ParseIntoArrayLines(NameLines, /*CullEmpty=*/true);
	Name = NameLines.Num() > 0 ? NameLines[0] : Name;
	NameLines.RemoveAt(0, FMath::Min(1, NameLines.Num()));
	const FString RoleLine = FString::Join(NameLines, TEXT("  ·  "));
	const float RoleLineH = RoleLine.IsEmpty() ? 0.0f : LineHeight;

	const float PanelH = (Options.Num() + 3) * LineHeight + 16.0f + RoleLineH;

	DrawPolishedPanel(X - 12.0f, Y - 32.0f - RoleLineH, PanelW + 24.0f, PanelH + 8.0f);

	DrawText(Name, HeadingColour, X, Y - 26.0f - RoleLineH);
	if (!RoleLine.IsEmpty())
	{
		DrawText(RoleLine, DimColour, X, Y - 26.0f, nullptr, 0.85f);
	}
	Y += 4.0f;

	for (int32 Index = 0; Index < Options.Num(); ++Index)
	{
		const FDCCInteractionEntry& Entry = Options[Index];
		const bool bSelected = Index == Selected;

		if (bSelected)
		{
			DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f), X - 6.0f, Y - 1.0f, PanelW + 4.0f, LineHeight);
		}

		FLinearColor Colour = DimColour;
		if (Entry.bAvailable)
		{
			Colour = bSelected ? FLinearColor(1.0f, 0.92f, 0.70f) : BodyColour;
		}

		DrawText(FString::Printf(TEXT("%s %s"),
			bSelected ? TEXT(">") : TEXT(" "), *Entry.Label.ToString()), Colour, X, Y);

		// The reason sits on the same row as the option it blocks, so the two are
		// never read apart.
		if (!Entry.bAvailable && !Entry.UnavailableReason.IsEmpty())
		{
			DrawText(Entry.UnavailableReason.ToString(),
				FLinearColor(0.55f, 0.45f, 0.40f), X + 210.0f, Y);
		}

		Y += LineHeight;
	}

	Y += 6.0f;
	DrawText(TEXT("Wheel to choose  ·  E to confirm  ·  Esc or Tab to close"), DimColour, X, Y);
}

void ADCCHUD::DrawNPCInteractionMenu(ADCCCharacterBase* Crawler)
{
	if (!Crawler || !Canvas)
	{
		return;
	}

	ADCCDialogueNPC* Target = Crawler->GetNPCInteractionTarget();
	if (!Target)
	{
		return;
	}

	const bool bShowingQuests = Crawler->IsNPCShowingQuests();
	const bool bCasinoShop = Crawler->IsCasinoShopOpen();
	const int32 Selected = Crawler->GetNPCInteractionIndex();

	TArray<FName> OfferableQuests;
	if (bShowingQuests)
	{
		Crawler->GetOfferableQuestIds(OfferableQuests);
	}

	const TArray<EDCCNPCInteractionOption>& Options = Crawler->GetNPCInteractionOptions();
	if (!bShowingQuests && !bCasinoShop && Options.IsEmpty())
	{
		return;
	}

	// +1 for the itemised page's trailing "Back" row - same count CycleNPCInteractionMenu uses.
	const int32 RowCount = bCasinoShop ? ADCCCasinoCascade::DrinkCount + 1
		: bShowingQuests ? FMath::Max(1, OfferableQuests.Num() + 1) : Options.Num();

	constexpr float PanelW = 380.0f;
	const float X = Canvas->SizeX - PanelW - 40.0f;
	float Y = Canvas->SizeY * 0.5f - (RowCount * LineHeight) * 0.5f;

	const float PanelH = (RowCount + 3) * LineHeight + 16.0f;

	DrawPolishedPanel(X - 12.0f, Y - 32.0f, PanelW + 24.0f, PanelH + 8.0f);

	const FString Name = Target->DisplayName.IsEmpty()
		? Target->GetActorNameOrLabel()
		: Target->DisplayName.ToString();

	DrawText(Name, HeadingColour, X, Y - 26.0f);
	Y += 4.0f;

	if (bCasinoShop)
	{
		for (int32 Index = 0; Index < ADCCCasinoCascade::DrinkCount; ++Index)
		{
			const bool bSelected = Index == Selected;
			if (bSelected)
			{
				DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f), X - 6.0f, Y - 1.0f, PanelW + 4.0f, LineHeight);
			}
			FString Label;
			int32 Price = 0;
			FString Spoken;
			ADCCCasinoCascade::DrinkInfo(Index, Label, Price, Spoken);
			DrawText(FString::Printf(TEXT("%s %s  (%d)"), bSelected ? TEXT(">") : TEXT(" "), *Label, Price),
				bSelected ? FLinearColor(1.0f, 0.92f, 0.70f) : BodyColour, X, Y);
			Y += LineHeight;
		}
		const bool bBackSelected = Selected >= ADCCCasinoCascade::DrinkCount;
		if (bBackSelected)
		{
			DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f), X - 6.0f, Y - 1.0f, PanelW + 4.0f, LineHeight);
		}
		DrawText(FString::Printf(TEXT("%s Back"), bBackSelected ? TEXT(">") : TEXT(" ")),
			bBackSelected ? FLinearColor(1.0f, 0.92f, 0.70f) : BodyColour, X, Y);
		Y += LineHeight;
	}
	else if (bShowingQuests)
	{
		const UDCCQuestComponent* QuestComp = UDCCQuestComponent::Get(Crawler);

		if (OfferableQuests.IsEmpty())
		{
			DrawText(TEXT("  (nothing to offer right now)"), DimColour, X, Y);
			Y += LineHeight;
		}

		for (int32 Index = 0; Index < OfferableQuests.Num(); ++Index)
		{
			const bool bSelected = Index == Selected;
			if (bSelected)
			{
				DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f), X - 6.0f, Y - 1.0f, PanelW + 4.0f, LineHeight);
			}

			FDCCQuestDef Def;
			const bool bFound = QuestComp && QuestComp->FindQuest(OfferableQuests[Index], Def);
			const FString Label = bFound ? Def.Title.ToString() : OfferableQuests[Index].ToString();

			DrawText(FString::Printf(TEXT("%s %s"), bSelected ? TEXT(">") : TEXT(" "), *Label),
				bSelected ? FLinearColor(1.0f, 0.92f, 0.70f) : BodyColour, X, Y);
			Y += LineHeight;
		}

		const bool bBackSelected = Selected == OfferableQuests.Num();
		if (bBackSelected)
		{
			DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f), X - 6.0f, Y - 1.0f, PanelW + 4.0f, LineHeight);
		}
		DrawText(FString::Printf(TEXT("%s Back"), bBackSelected ? TEXT(">") : TEXT(" ")),
			bBackSelected ? FLinearColor(1.0f, 0.92f, 0.70f) : BodyColour, X, Y);
		Y += LineHeight;
	}
	else
	{
		for (int32 Index = 0; Index < Options.Num(); ++Index)
		{
			const bool bSelected = Index == Selected;
			if (bSelected)
			{
				DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f), X - 6.0f, Y - 1.0f, PanelW + 4.0f, LineHeight);
			}

			const TCHAR* Label = TEXT("Leave");
			switch (Options[Index])
			{
			case EDCCNPCInteractionOption::Talk: Label = TEXT("Talk"); break;
			case EDCCNPCInteractionOption::Shop: Label = TEXT("Shop"); break;
			case EDCCNPCInteractionOption::Quests: Label = TEXT("Quests"); break;
			case EDCCNPCInteractionOption::RideLift: Label = TEXT("Ride the lift"); break;
			case EDCCNPCInteractionOption::RaceBet: Label = TEXT("Bet and start the race"); break;
			case EDCCNPCInteractionOption::PlayGame: Label = TEXT("Play game"); break;
			case EDCCNPCInteractionOption::RequestRules: Label = TEXT("Request rules"); break;
			case EDCCNPCInteractionOption::Pockets: Label = TEXT("Look at what they carry"); break;
			case EDCCNPCInteractionOption::PickPocket: Label = TEXT("Pick their pocket"); break;
			case EDCCNPCInteractionOption::AskAboutLeaving: Label = TEXT("\"If you think it's going to erupt... why not leave town?\""); break;
			case EDCCNPCInteractionOption::PersuadeToLeave: Label = TEXT("Talk them into leaving town (Charisma)"); break;
			default: break;
			}

			DrawText(FString::Printf(TEXT("%s %s"), bSelected ? TEXT(">") : TEXT(" "), Label),
				bSelected ? FLinearColor(1.0f, 0.92f, 0.70f) : BodyColour, X, Y);
			Y += LineHeight;
		}
	}

	Y += 6.0f;
	DrawText(TEXT("Wheel to choose  ·  E to confirm  ·  Esc or Tab to close"), DimColour, X, Y);
}

void ADCCHUD::DrawCasino(ADCCCharacterBase* Crawler)
{
	if (!Canvas || !GetWorld() || !PlayerOwner)
	{
		return;
	}
	ADCCCasinoCascade* Casino = ADCCCasinoCascade::Get(GetWorld());
	if (!Casino)
	{
		return;
	}

	static const TCHAR* Titles[] = {
		TEXT("Skee-Ball"), TEXT("Air Hockey"), TEXT("Roulette"), TEXT("Blackjack"), TEXT("The Wheel"),
	};
	static const TCHAR* Busy[] = {
		TEXT("playing skee-ball"), TEXT("playing air hockey"), TEXT("playing roulette"),
		TEXT("playing blackjack"), TEXT("spinning the wheel"),
	};
	const TArray<FDCCCasinoSeatNet>& Seats = Casino->GetSeats();
	auto FindSeat = [&Seats](const ADCCCharacterBase* Who, int32& Table, int32& Seat) -> bool
	{
		Table = -1;
		Seat = -1;
		const APlayerState* State = Who ? Who->GetPlayerState() : nullptr;
		const FString Name = State ? State->GetPlayerName() : FString();
		if (Name.IsEmpty())
		{
			return false;
		}
		for (int32 i = 0; i < Seats.Num(); ++i)
		{
			if (Seats[i].Name == Name)
			{
				Table = i / ADCCCasinoCascade::SeatCount;
				Seat = i % ADCCCasinoCascade::SeatCount;
				return true;
			}
		}
		return false;
	};

	const int32 Lit = 1 + (int32(GetWorld()->GetTimeSeconds() * 2.0) % 3);
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
	{
		int32 Table = -1;
		int32 Seat = -1;
		if (!FindSeat(*It, Table, Seat))
		{
			continue;
		}
		FVector2D Screen;
		if (!PlayerOwner->ProjectWorldLocationToScreen(It->GetActorLocation() + FVector(0.0f, 0.0f, 120.0f), Screen))
		{
			continue;
		}
		for (int32 i = 0; i < 3; ++i)
		{
			const float Alpha = i < Lit ? 1.0f : 0.22f;
			DrawRect(FLinearColor(1.0f, 0.82f, 0.28f, Alpha), Screen.X - 18.0f + float(i) * 14.0f, Screen.Y - 22.0f, 8.0f, 8.0f);
		}
		const TCHAR* What = Table >= 0 && Table < UE_ARRAY_COUNT(Busy) ? Busy[Table] : TEXT("playing");
		DrawText(What, FLinearColor(1.0f, 0.86f, 0.45f), Screen.X - 70.0f, Screen.Y - 8.0f, nullptr, 0.7f);
	}

	DrawScratchCard(Casino, Crawler);
	if (!Crawler || bShowMenu || bShowAdminPanel || SummonTube >= 0 || bScratchOpen || bTenOpen)
	{
		return;
	}
	int32 Table = -1;
	int32 Seat = -1;
	if (!FindSeat(Crawler, Table, Seat))
	{
		// In front of a slot machine or the card machine.
		const int32 Machine = Casino->SlotNear(Crawler->GetActorLocation());
		if (Machine >= 0 && GEngine && !Crawler->GetNPCInteractionTarget())
		{
			const FString Prompt = Machine == ADCCCasinoCascade::SlotCount
				? FString::Printf(TEXT("[E]  Buy a scratchcard   (%d gold)"), ADCCCasinoCascade::CardPrice)
				: FString::Printf(TEXT("[E]  Pull the lever   (%d gold)"), ADCCCasinoCascade::SlotStake);
			float W = 0.0f;
			float H = 0.0f;
			GetTextSize(Prompt, W, H, GEngine->GetMediumFont(), 1.0f);
			const float BoxX = Canvas->SizeX * 0.5f - W * 0.5f - 20.0f;
			const float BoxY = Canvas->SizeY * 0.70f;
			DrawRect(FLinearColor(0.05f, 0.02f, 0.04f, 0.88f), BoxX, BoxY - 8.0f, W + 40.0f, H + 20.0f);
			DrawText(Prompt, FLinearColor(1.0f, 0.92f, 0.70f), BoxX + 20.0f, BoxY, GEngine->GetMediumFont(), 1.0f);
			return;
		}
		if (Crawler->GetNPCInteractionTarget() || Crawler->GetVendorTarget() || Crawler->GetLootTarget()
			|| Crawler->GetInteractionTarget() || Crawler->GetOathgateTarget() || Crawler->IsEmoteMenuOpen()
			|| Crawler->IsDialogueNPCUnderCursor())
		{
			return;
		}
		const int32 NearTable = Casino->ClosestTable(Crawler->GetActorLocation());
		if (NearTable < 0 || NearTable >= UE_ARRAY_COUNT(Titles) || !GEngine)
		{
			return;
		}
		const FString Prompt = FString::Printf(TEXT("[E]  Play %s"), Titles[NearTable]);
		float W = 0.0f;
		float H = 0.0f;
		GetTextSize(Prompt, W, H, GEngine->GetMediumFont(), 1.0f);
		const float BoxX = Canvas->SizeX * 0.5f - W * 0.5f - 20.0f;
		const float BoxY = Canvas->SizeY * 0.70f;
		DrawRect(FLinearColor(0.05f, 0.02f, 0.04f, 0.88f), BoxX, BoxY - 8.0f, W + 40.0f, H + 20.0f);
		DrawText(Prompt, FLinearColor(1.0f, 0.92f, 0.70f), BoxX + 20.0f, BoxY, GEngine->GetMediumFont(), 1.0f);
		return;
	}
	if (!Casino->GetTables().IsValidIndex(Table) || !Seats.IsValidIndex(Table * ADCCCasinoCascade::SeatCount + Seat))
	{
		return;
	}
	const FDCCCasinoTableNet& Pit = Casino->GetTables()[Table];
	const FDCCCasinoSeatNet& Mine = Seats[Table * ADCCCasinoCascade::SeatCount + Seat];
	const TCHAR* Title = Table >= 0 && Table < UE_ARRAY_COUNT(Titles) ? Titles[Table] : TEXT("Casino");

	TArray<FString> Labels;
	TArray<int32> Ids;
	Casino->FillOptions(Crawler, Labels, Ids);
	const int32 Selected = Casino->LocalIndex(Crawler);
	const int32 Rows = 6 + Labels.Num();
	constexpr float PanelW = 560.0f;
	const float X = (Canvas->SizeX - PanelW) * 0.5f;
	float Y = Canvas->SizeY - 36.0f - float(Rows) * LineHeight;

	const float PanelH = (Rows + 1) * LineHeight + 16.0f;
	DrawRect(FLinearColor(0.45f, 0.28f, 0.08f, 0.45f), X - 14.0f, Y - 16.0f, PanelW + 28.0f, PanelH);
	DrawRect(FLinearColor(0.05f, 0.02f, 0.04f, 0.92f), X - 12.0f, Y - 14.0f, PanelW + 24.0f, PanelH - 4.0f);
	DrawText(Title, HeadingColour, X, Y);
	Y += LineHeight;
	DrawText(Table >= 2 ? TEXT("5 gold a hand. Broke is on the house.")
		: Table == 0 ? TEXT("Three balls. Gold is the score, split by ten.")
		: TEXT("First to 3. The empty side is the house."), DimColour, X, Y);
	Y += LineHeight;
	if (!Pit.Line.IsEmpty())
	{
		DrawText(Pit.Line, BodyColour, X, Y);
		Y += LineHeight;
	}
	if (Table == 3 && (Mine.Card0 != 0 || Pit.Dealer0 != 0))
	{
		const FString Yours = DCCCasinoHandText(Mine.Card0, Mine.Card1, Mine.Card2, Mine.Card3, Mine.Card4, false);
		const FString Dealer = DCCCasinoHandText(Pit.Dealer0, Pit.Dealer1, Pit.Dealer2, Pit.Dealer3, Pit.Dealer4, Pit.bShowDealer == 0);
		DrawText(FString::Printf(TEXT("You %s    June %s"), *Yours, *Dealer), BodyColour, X, Y);
		Y += LineHeight;
	}
	else if (Table == 1)
	{
		DrawText(FString::Printf(TEXT("Gold %d    Blue %d"), int32(Pit.ScoreA), int32(Pit.ScoreB)), BodyColour, X, Y);
		Y += LineHeight;
	}
	else if (Table == 0)
	{
		DrawText(FString::Printf(TEXT("Ball %d of 3    %d points"), FMath::Min(3, int32(Mine.Rolls) + 1), int32(Mine.Score)), BodyColour, X, Y);
		Y += LineHeight;
	}
	if ((Table == 0 || Table == 1) && Pit.Phase == 2)
	{
		const double At = ADCCCasinoCascade::Mark(Casino->EstimatedNow(), Table == 0 ? Seat : 0);
		constexpr float BarW = 280.0f;
		DrawRect(FLinearColor(0.15f, 0.12f, 0.10f, 1.0f), X, Y + 4.0f, BarW, 10.0f);
		if (Table == 0)
		{
			DrawRect(FLinearColor(0.85f, 0.65f, 0.15f, 1.0f), X + BarW * 0.45f, Y + 4.0f, BarW * 0.10f, 10.0f);
		}
		else
		{
			DrawRect(FLinearColor(0.85f, 0.65f, 0.15f, 1.0f), X + BarW * 0.18f, Y + 4.0f, BarW * 0.08f, 10.0f);
			DrawRect(FLinearColor(0.25f, 0.45f, 0.95f, 1.0f), X + BarW * 0.74f, Y + 4.0f, BarW * 0.08f, 10.0f);
		}
		DrawRect(FLinearColor::White, X + BarW * float(At) - 2.0f, Y + 2.0f, 4.0f, 14.0f);
		Y += LineHeight;
	}
	for (int32 i = 0; i < Labels.Num(); ++i)
	{
		const bool bSelected = i == Selected;
		if (bSelected)
		{
			DrawRect(FLinearColor(0.28f, 0.16f, 0.08f, 0.9f), X - 6.0f, Y - 1.0f, PanelW, LineHeight);
		}
		DrawText(FString::Printf(TEXT("%s %s"), bSelected ? TEXT(">") : TEXT(" "), *Labels[i]),
			bSelected ? FLinearColor(1.0f, 0.92f, 0.70f) : BodyColour, X, Y);
		Y += LineHeight;
	}
	DrawText(TEXT("Wheel to choose  ·  E to confirm  ·  Esc or Tab to stand"), DimColour, X, Y);
}

void ADCCHUD::DrawLootMenu(ADCCCharacterBase* Crawler)
{
	if (!Crawler || !Canvas)
	{
		return;
	}

	AActor* SourceActor = Crawler->GetLootTarget();
	IDCCLootSource* Source = Cast<IDCCLootSource>(SourceActor);
	if (!SourceActor || !Source)
	{
		return;
	}

	const bool bShowingItems = Crawler->IsShowingLootItems();
	const int32 Selected = Crawler->GetLootMenuIndex();
	const TArray<FDCCRolledLoot>& Items = Source->GetPendingLootItems();

	// +1 for the itemised page's trailing "Back" row - same count CycleLootMenu uses.
	const int32 RowCount = bShowingItems ? FMath::Max(1, Items.Num() + 1) : 4;

	constexpr float PanelW = 380.0f;
	const float X = Canvas->SizeX - PanelW - 40.0f;
	float Y = Canvas->SizeY * 0.5f - (RowCount * LineHeight) * 0.5f;

	const float PanelH = (RowCount + 3) * LineHeight + 16.0f;

	DrawPolishedPanel(X - 12.0f, Y - 32.0f, PanelW + 24.0f, PanelH + 8.0f);

	DrawText(Source->GetLootSourceName().ToString(), HeadingColour, X, Y - 26.0f);
	Y += 4.0f;

	if (bShowingItems)
	{
		if (Items.IsEmpty())
		{
			DrawText(TEXT("  (nothing left)"), DimColour, X, Y);
			Y += LineHeight;
		}

		for (int32 Index = 0; Index < Items.Num(); ++Index)
		{
			const bool bSelected = Index == Selected;
			if (bSelected)
			{
				DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f), X - 6.0f, Y - 1.0f, PanelW + 4.0f, LineHeight);
			}

			DrawText(FString::Printf(TEXT("%s %s"),
				bSelected ? TEXT(">") : TEXT(" "), *DescribeRolledLoot(Items[Index], Crawler)),
				bSelected ? FLinearColor(1.0f, 0.92f, 0.70f) : BodyColour, X, Y);
			Y += LineHeight;
		}

		const bool bBackSelected = Selected == Items.Num();
		if (bBackSelected)
		{
			DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f), X - 6.0f, Y - 1.0f, PanelW + 4.0f, LineHeight);
		}
		DrawText(FString::Printf(TEXT("%s Back"), bBackSelected ? TEXT(">") : TEXT(" ")),
			bBackSelected ? FLinearColor(1.0f, 0.92f, 0.70f) : BodyColour, X, Y);
		Y += LineHeight;
	}
	else
	{
		// Must stay in this order - HandleLootMenuConfirm's top-menu switch
		// indexes into this same layout by position.
		static const TCHAR* TopLabels[] = { TEXT("Check Inventory"), TEXT("Loot All"), TEXT("Stow"), TEXT("Leave") };
		const bool bHasLoot = Source->HasAnyLoot();

		for (int32 Index = 0; Index < 4; ++Index)
		{
			const bool bSelected = Index == Selected;

			// Stow (2) and Leave (3) always work; the other two need something
			// inside to be worth pressing.
			const bool bAvailable = (Index == 2 || Index == 3) || bHasLoot;

			FLinearColor Colour = DimColour;
			if (bAvailable)
			{
				Colour = bSelected ? FLinearColor(1.0f, 0.92f, 0.70f) : BodyColour;
			}

			if (bSelected)
			{
				DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f), X - 6.0f, Y - 1.0f, PanelW + 4.0f, LineHeight);
			}

			DrawText(FString::Printf(TEXT("%s %s"), bSelected ? TEXT(">") : TEXT(" "), TopLabels[Index]),
				Colour, X, Y);
			Y += LineHeight;
		}
	}

	Y += 6.0f;
	DrawText(TEXT("Wheel to choose  ·  E to confirm  ·  Esc or Tab to close"), DimColour, X, Y);
}

void ADCCHUD::DrawReactions()
{
	UWorld* World = GetWorld();
	if (!World || !Canvas)
	{
		return;
	}
	const float Now = World->GetTimeSeconds();
	const FVector Eye = PlayerOwner && PlayerOwner->PlayerCameraManager ? PlayerOwner->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		const ADCCCharacterBase* Who = *It;
		const float Age = Now - Who->GetReactionStart();
		if (Who->GetReaction() == DCCReactions::None || Age < 0.0f || Age > DCCReactions::Seconds || Who->IsHidden())
		{
			continue;
		}
		UTexture2D* Icon = DCCReactions::Icon(Who->GetReaction());
		const float HalfHeight = Who->GetCapsuleComponent() ? Who->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
		const FVector Head = Who->GetActorLocation() + FVector(0.0f, 0.0f, HalfHeight + 12.0f + Age * 10.0f); // just over the head, rising a little
		const FVector Screen = Project(Head);
		if (!Icon || Screen.Z <= 0.0f)
		{
			continue; // behind the camera
		}
		// Pops in big, settles, and fades out at the end; smaller with distance, never too small to read.
		const float Distance = FVector::Dist(Eye, Head);
		const float Base = FMath::Clamp(70.0f * 1100.0f / FMath::Max(Distance, 1.0f), 30.0f, 78.0f);
		const float Pop = Age < 0.12f ? FMath::Lerp(0.3f, 1.2f, Age / 0.12f) : Age < 0.24f ? FMath::Lerp(1.2f, 1.0f, (Age - 0.12f) / 0.12f) : 1.0f;
		const float Alpha = FMath::Clamp((DCCReactions::Seconds - Age) / 0.4f, 0.0f, 1.0f);
		const float Size = Base * Pop;
		DrawTexture(Icon, Screen.X - Size * 0.5f, Screen.Y - Size, Size, Size, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor(1.0f, 1.0f, 1.0f, Alpha), BLEND_Translucent);
	}
}

int32 ADCCHUD::EmoteWheelPick(const ADCCCharacterBase* Crawler) const
{
	if (!Crawler)
	{
		return -1;
	}
	const int32 Inner = DCCReactions::Count - 1;
	const int32 Outer = ADCCCharacterBase::EmoteCameraRows + Crawler->EmoteAnimations.Num();
	const float Dist = EmoteWheelCursor.Size();
	if (Dist < 45.0f)
	{
		return -1;
	}
	// Clockwise from straight up (Y up is mouse up).
	float Angle = FMath::RadiansToDegrees(FMath::Atan2(EmoteWheelCursor.X, EmoteWheelCursor.Y));
	Angle = FMath::Fmod(Angle + 360.0f, 360.0f);
	const bool bOuter = Dist >= 150.0f && Outer > 0;
	const int32 Slices = bOuter ? Outer : Inner;
	if (Slices <= 0)
	{
		return -1;
	}
	const int32 Slice = FMath::FloorToInt((Angle + 180.0f / Slices) / (360.0f / Slices)) % Slices;
	return bOuter ? Inner + Slice : Slice;
}

// The emote wheel (2026-11-30): reactions round the inner ring, the two cameras and the moves round the outer one. Hold B,
// flick toward one, let go. The gold dot shows where the flick has got to.
void ADCCHUD::DrawEmoteMenu(ADCCCharacterBase* Crawler)
{
	if (!Crawler || !Canvas || !Crawler->IsEmoteMenuOpen() || !GEngine)
	{
		return;
	}
	const TArray<TObjectPtr<UAnimationAsset>>& Emotes = Crawler->EmoteAnimations;
	const int32 Inner = DCCReactions::Count - 1;
	const int32 Cameras = ADCCCharacterBase::EmoteCameraRows;
	const int32 Outer = Cameras + Emotes.Num();
	const int32 Selected = Crawler->GetEmoteMenuIndex();
	// "A_DCC_HW_BoomDance" reads as "Boom Dance".
	auto MoveName = [](const UAnimationAsset* Asset) -> FString
	{
		if (!Asset)
		{
			return TEXT("(missing)");
		}
		FString Name = Asset->GetName();
		TArray<FString> Parts;
		Name.ParseIntoArray(Parts, TEXT("_"));
		Name = Parts.Num() > 0 ? Parts.Last() : Name;
		FString Spaced;
		for (int32 i = 0; i < Name.Len(); ++i)
		{
			if (i > 0 && FChar::IsUpper(Name[i]) && !FChar::IsUpper(Name[i - 1]))
			{
				Spaced.AppendChar(TEXT(' '));
			}
			Spaced.AppendChar(Name[i]);
		}
		return Spaced;
	};
	const float Scale = FMath::Clamp(Canvas->SizeY / 1080.0f, 0.75f, 2.0f);
	const FVector2D Mid(Canvas->SizeX * 0.5f, Canvas->SizeY * 0.5f);
	UFont* Font = GEngine->GetSmallFont();

	// Two faint rings, so the inner and outer choices read as rings.
	auto Ring = [&](float Radius, const FLinearColor& Colour)
	{
		for (int32 i = 0; i < 64; ++i)
		{
			const float A = 2.0f * PI * i / 64.0f;
			DrawRect(Colour, Mid.X + FMath::Sin(A) * Radius * Scale - 2.0f, Mid.Y - FMath::Cos(A) * Radius * Scale - 2.0f, 4.0f, 4.0f);
		}
	};
	Ring(45.0f, FLinearColor(1, 1, 1, 0.3f));
	Ring(150.0f, FLinearColor(1, 1, 1, 0.3f));

	auto Tile = [&](int32 Index, int32 Count, int32 k, float Radius, const FString& Label, UTexture2D* Icon)
	{
		const float A = 2.0f * PI * k / FMath::Max(1, Count);
		const FVector2D At(Mid.X + FMath::Sin(A) * Radius * Scale, Mid.Y - FMath::Cos(A) * Radius * Scale);
		const bool bSel = Index == Selected;
		float W = 0.0f, H = 0.0f;
		GetTextSize(Label, W, H, Font, 1.0f);
		const float IconSize = Icon ? 30.0f * Scale : 0.0f;
		const float BoxW = FMath::Max(W, IconSize) + 16.0f, BoxH = H + IconSize + 10.0f;
		DrawRect(bSel ? FLinearColor(0.85f, 0.62f, 0.2f, 0.95f) : FLinearColor(0.03f, 0.04f, 0.08f, 0.85f), At.X - BoxW * 0.5f, At.Y - BoxH * 0.5f, BoxW, BoxH);
		if (Icon)
		{
			DrawTexture(Icon, At.X - IconSize * 0.5f, At.Y - BoxH * 0.5f + 4.0f, IconSize, IconSize, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor::White, BLEND_Translucent);
		}
		DrawText(Label, bSel ? FLinearColor(0.05f, 0.04f, 0.03f) : BodyColour, At.X - W * 0.5f, At.Y - BoxH * 0.5f + IconSize + 5.0f, Font, 1.0f);
	};
	for (int32 k = 0; k < Inner; ++k)
	{
		Tile(k, Inner, k, 95.0f, DCCReactions::Info(uint8(k + 1)).Name, DCCReactions::Icon(uint8(k + 1)));
	}
	for (int32 k = 0; k < Outer; ++k)
	{
		const FString Label = k == 0 ? FString(TEXT("Selfie"))
			: k == 1 ? FString::Printf(TEXT("Face cam %s"), Crawler->IsFacingCamera() ? TEXT("off") : TEXT("on"))
			: MoveName(Emotes[k - Cameras]);
		Tile(Inner + k, Outer, k, 225.0f, Label, nullptr);
	}
	// Where the flick has got to.
	DrawRect(FLinearColor(1.0f, 0.92f, 0.70f), Mid.X + EmoteWheelCursor.X * Scale - 5.0f, Mid.Y - EmoteWheelCursor.Y * Scale - 5.0f, 10.0f, 10.0f);
	const FString Hint = bEmoteWheelHeld ? FString(TEXT("Flick toward one and let go of B.  Let go in the middle to cancel."))
		: FString(TEXT("Wheel to choose  -  E to perform  -  Esc to leave"));
	float HW = 0.0f, HH = 0.0f;
	GetTextSize(Hint, HW, HH, Font, 1.0f);
	DrawText(Hint, DimColour, Mid.X - HW * 0.5f, Mid.Y + 280.0f * Scale, Font, 1.0f);
}

void ADCCHUD::DrawOathgateMenu(ADCCCharacterBase* Crawler)
{
	if (!Crawler || !Canvas)
	{
		return;
	}

	if (!Crawler->GetOathgateTarget())
	{
		return;
	}

	const int32 Selected = Crawler->GetOathgateMenuIndex();
	static const TCHAR* Rows[] = { TEXT("Enter the gate"), TEXT("Turn away") };
	constexpr int32 RowCount = 2;

	constexpr float PanelW = 340.0f;
	const float X = (Canvas->SizeX - PanelW) * 0.5f;
	float Y = Canvas->SizeY * 0.5f - (RowCount * LineHeight) * 0.5f;

	const float PanelH = (RowCount + 3) * LineHeight + 16.0f;

	DrawPolishedPanel(X - 12.0f, Y - 32.0f, PanelW + 24.0f, PanelH + 8.0f);

	DrawText(TEXT("Enter the gate?"), HeadingColour, X, Y - 26.0f);
	Y += 4.0f;

	for (int32 Index = 0; Index < RowCount; ++Index)
	{
		const bool bSelected = Index == Selected;
		if (bSelected)
		{
			DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f), X - 6.0f, Y - 1.0f, PanelW + 4.0f, LineHeight);
		}

		DrawText(FString::Printf(TEXT("%s %s"), bSelected ? TEXT(">") : TEXT(" "), Rows[Index]),
			bSelected ? FLinearColor(1.0f, 0.92f, 0.70f) : BodyColour, X, Y);
		Y += LineHeight;
	}

	Y += 6.0f;
	DrawText(TEXT("Wheel to choose  ·  E to confirm  ·  Esc / walk away to turn back"), DimColour, X, Y);
}

void ADCCHUD::DrawVendorMenu(ADCCCharacterBase* Crawler)
{
	// The shop screen (UDCCShopWidget) replaced this list on 2026-11-13.
	if (IsShopOpen())
	{
		return;
	}

	if (!Crawler || !Canvas)
	{
		return;
	}

	const ADCCVendorNPC* Vendor = Cast<ADCCVendorNPC>(Crawler->GetVendorTarget());
	if (!Vendor)
	{
		return;
	}

	const int32 Gold = Crawler->Stats ? Crawler->Stats->Gold : 0;
	const int32 Selected = Crawler->GetVendorMenuIndex();

	constexpr float PanelW = 380.0f;
	const float X = Canvas->SizeX - PanelW - 40.0f;

	// The Drink Now/Stow sub-prompt replaces the whole list while it is open -
	// there is nothing useful to show behind it, and it is only ever two rows.
	if (Crawler->IsConfirmingVendorDrink())
	{
		FDCCConsumableDef Def;
		const bool bResolved = Crawler->Inventory && Crawler->Inventory->FindConsumable(Crawler->GetVendorPendingDrinkId(), Def);

		constexpr int32 RowCount = 2;
		float Y = Canvas->SizeY * 0.5f - (RowCount * LineHeight) * 0.5f;
		const float PanelH = (RowCount + 3) * LineHeight + 16.0f;

		DrawPolishedPanel(X - 12.0f, Y - 32.0f, PanelW + 24.0f, PanelH + 8.0f);

		DrawText(bResolved ? *Def.DisplayName.ToString() : TEXT("Drink"), HeadingColour, X, Y - 26.0f);
		Y += 4.0f;

		static const TCHAR* SubLabels[] = { TEXT("Drink it now"), TEXT("Stow it for later") };
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const bool bSelected = Index == Selected;
			if (bSelected)
			{
				DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f), X - 6.0f, Y - 1.0f, PanelW + 4.0f, LineHeight);
			}
			DrawText(FString::Printf(TEXT("%s %s"), bSelected ? TEXT(">") : TEXT(" "), SubLabels[Index]),
				bSelected ? FLinearColor(1.0f, 0.92f, 0.70f) : BodyColour, X, Y);
			Y += LineHeight;
		}

		Y += 6.0f;
		DrawText(TEXT("Wheel to choose  ·  E to confirm  ·  Esc or Tab to close"), DimColour, X, Y);
		return;
	}

	const int32 EquipCount = Vendor->SellableEquipmentIds.Num();
	const int32 DrinkCount = Vendor->SellableConsumableIds.Num();

	// +1 for the trailing Leave row - no itemised sub-page here, unlike the
	// loot menu, so the row count is just everything this vendor sells.
	const int32 RowCount = EquipCount + DrinkCount + 1;

	float Y = Canvas->SizeY * 0.5f - (RowCount * LineHeight) * 0.5f;
	const float PanelH = (RowCount + 3) * LineHeight + 16.0f;

	DrawPolishedPanel(X - 12.0f, Y - 32.0f, PanelW + 24.0f, PanelH + 8.0f);

	DrawText(FString::Printf(TEXT("%s (%dg)"), *Vendor->DisplayName.ToString(), Gold), HeadingColour, X, Y - 26.0f);
	Y += 4.0f;

	int32 RowIndex = 0;

	for (const FName& ItemId : Vendor->SellableEquipmentIds)
	{
		FDCCEquipmentDef Def;
		const bool bResolved = Crawler->Equipment && Crawler->Equipment->FindItem(ItemId, Def);
		const bool bAffordable = bResolved && Gold >= Def.GoldValue;
		const bool bSelected = RowIndex == Selected;

		if (bSelected)
		{
			DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f), X - 6.0f, Y - 1.0f, PanelW + 4.0f, LineHeight);
		}

		const FLinearColor Colour = !bAffordable ? DimColour
			: bSelected ? FLinearColor(1.0f, 0.92f, 0.70f) : BodyColour;

		DrawText(FString::Printf(TEXT("%s %s - %dg"), bSelected ? TEXT(">") : TEXT(" "),
			bResolved ? *Def.DisplayName.ToString() : *ItemId.ToString(),
			bResolved ? Def.GoldValue : 0),
			Colour, X, Y);
		Y += LineHeight;
		++RowIndex;
	}

	for (const FName& ItemId : Vendor->SellableConsumableIds)
	{
		FDCCConsumableDef Def;
		const bool bResolved = Crawler->Inventory && Crawler->Inventory->FindConsumable(ItemId, Def);
		const bool bAffordable = bResolved && Gold >= Def.GoldValue;
		const bool bSelected = RowIndex == Selected;

		if (bSelected)
		{
			DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f), X - 6.0f, Y - 1.0f, PanelW + 4.0f, LineHeight);
		}

		const FLinearColor Colour = !bAffordable ? DimColour
			: bSelected ? FLinearColor(1.0f, 0.92f, 0.70f) : BodyColour;

		DrawText(FString::Printf(TEXT("%s %s - %dg"), bSelected ? TEXT(">") : TEXT(" "),
			bResolved ? *Def.DisplayName.ToString() : *ItemId.ToString(),
			bResolved ? Def.GoldValue : 0),
			Colour, X, Y);
		Y += LineHeight;
		++RowIndex;
	}

	const bool bLeaveSelected = RowIndex == Selected;
	if (bLeaveSelected)
	{
		DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.9f), X - 6.0f, Y - 1.0f, PanelW + 4.0f, LineHeight);
	}
	DrawText(FString::Printf(TEXT("%s Leave"), bLeaveSelected ? TEXT(">") : TEXT(" ")),
		bLeaveSelected ? FLinearColor(1.0f, 0.92f, 0.70f) : BodyColour, X, Y);
	Y += LineHeight;

	Y += 6.0f;
	DrawText(TEXT("Wheel to choose  ·  E to buy  ·  Esc or Tab to close"), DimColour, X, Y);
}

bool ADCCHUD::PassesFeedFilter(const FDCCEventLogEntry& Entry, const ADCCCharacterBase* LocalCrawler) const
{
	switch (FeedFilter)
	{
	case EDCCFeedFilter::CombatOnly:
		return Entry.Category == EDCCLogCategory::Combat || Entry.Category == EDCCLogCategory::Death
			|| Entry.Category == EDCCLogCategory::Encounter;

	case EDCCFeedFilter::SkillsOnly:
		return Entry.Category == EDCCLogCategory::Skill || Entry.Category == EDCCLogCategory::Advancement;

	case EDCCFeedFilter::Milestones:
		return Entry.Category == EDCCLogCategory::Achievement || Entry.Category == EDCCLogCategory::Experience
			|| Entry.Category == EDCCLogCategory::Favor || Entry.Category == EDCCLogCategory::Announcement;

	case EDCCFeedFilter::MyRolls:
		return LocalCrawler && (Entry.Instigator == LocalCrawler || Entry.RollTarget == LocalCrawler);

	case EDCCFeedFilter::All:
	default:
		return true;
	}
}

FString ADCCHUD::GetFeedFilterLabel() const
{
	switch (FeedFilter)
	{
	case EDCCFeedFilter::CombatOnly: return TEXT("Combat");
	case EDCCFeedFilter::SkillsOnly: return TEXT("Skills");
	case EDCCFeedFilter::Milestones: return TEXT("Milestones");
	case EDCCFeedFilter::MyRolls:    return TEXT("My Rolls");
	case EDCCFeedFilter::All:
	default:                         return TEXT("All");
	}
}

void ADCCHUD::CycleFeedFilter()
{
	FeedFilter = static_cast<EDCCFeedFilter>(
		(static_cast<uint8>(FeedFilter) + 1) % static_cast<uint8>(EDCCFeedFilter::MAX));
}

void ADCCHUD::CycleFeedVisibility()
{
	FeedVisibility = static_cast<EDCCFeedVisibility>(
		(static_cast<uint8>(FeedVisibility) + 1) % static_cast<uint8>(EDCCFeedVisibility::MAX));
}

namespace
{
	/** Nat 20 green, nat 1 red, everything else the usual age-lerp - shared by
	 *  the always-on box and the Feed tab so the two never disagree. */
	FLinearColor FeedEntryColour(const FDCCEventLogEntry& Entry, float Age, const FLinearColor& InBodyColour, const FLinearColor& InDimColour)
	{
		if (Entry.bCriticalSuccess)
		{
			return FLinearColor(0.35f, 0.95f, 0.45f);
		}
		if (Entry.bCriticalFailure)
		{
			return FLinearColor(0.95f, 0.30f, 0.30f);
		}
		return FMath::Lerp(InBodyColour, InDimColour, Age);
	}
}

float ADCCHUD::DrawFeed(float X, float Y)
{
	const ADCCGameState* GameState = GetWorld() ? GetWorld()->GetGameState<ADCCGameState>() : nullptr;
	if (!GameState)
	{
		return Y;
	}

	const ADCCCharacterBase* LocalCrawler = GetOwningCrawler();
	const TArray<FDCCEventLogEntry>& Log = GameState->GetEventLog();

	// Walk backward from newest, keeping only lines the active preset allows,
	// until the box is full or the log runs out.
	TArray<const FDCCEventLogEntry*> Shown;
	Shown.Reserve(FeedLineCount);
	for (int32 Index = Log.Num() - 1; Index >= 0 && Shown.Num() < FeedLineCount; --Index)
	{
		if (PassesFeedFilter(Log[Index], LocalCrawler))
		{
			Shown.Add(&Log[Index]);
		}
	}

	// A fixed-height panel so the box does not hop around as lines fill in, with
	// a lighter border rect behind the dark fill for the outline the flat
	// background elsewhere in this file doesn't have.
	const float PanelWidth = 460.0f;
	const float PanelHeight = (FeedLineCount + 1) * LineHeight + 6.0f;
	DrawPolishedPanel(X - 8.0f, Y - 8.0f, PanelWidth + 16.0f, PanelHeight + 16.0f);

	DrawText(FString::Printf(TEXT("Log: %s   [L] cycle   [K] minimize"), *GetFeedFilterLabel()), DimColour, X, Y);
	Y += LineHeight;

	// Drawn oldest-to-newest top-to-bottom, dimming toward the top, so the eye
	// lands on what just happened at the bottom of the box.
	for (int32 ShownIndex = Shown.Num() - 1; ShownIndex >= 0; --ShownIndex)
	{
		const float Age = static_cast<float>(ShownIndex) / FMath::Max(1, Shown.Num() - 1);

		Y = DrawFeedLine(*Shown[ShownIndex], X, Y,
			FeedEntryColour(*Shown[ShownIndex], Age, BodyColour, DimColour), LocalCrawler, ShownIndex);
	}

	return Y;
}

float ADCCHUD::DrawFeedLine(const FDCCEventLogEntry& Entry, float X, float Y, const FLinearColor& Colour,
	const ADCCCharacterBase* LocalCrawler, int32 HitBoxIndex)
{
	// Only the local crawler's own rolls are inspectable - Zoe's own wording,
	// "only for their own rolls" - so a click on someone else's crit does
	// nothing rather than exposing a stranger's stat sheet.
	const bool bClickable = LocalCrawler && Entry.Instigator == LocalCrawler && Entry.CheckAbility != EDCCAbility::MAX;

	if (bClickable)
	{
		AddUiHitBox(FVector2D(X, Y), FVector2D(440.0f, LineHeight),
			FName(*FString::Printf(TEXT("RollBreak|%d|%d|%s"), HitBoxIndex,
				static_cast<int32>(Entry.CheckAbility), *Entry.CheckSkillId.ToString())),
			/*bConsumesInput=*/true, /*Priority=*/1);

		// A small marker so a clickable roll is discoverable without being
		// told - otherwise nothing on screen hints that this line is special.
		DrawText(TEXT("*"), HeadingColour, X - 12.0f, Y);
	}

	DrawText(Entry.Text.ToString(), Colour, X, Y);

	return Y + LineHeight;
}

void ADCCHUD::DrawRollBreakdown(ADCCCharacterBase* LocalCrawler)
{
	if (BreakdownAbility == EDCCAbility::MAX || !LocalCrawler || !Canvas || !LocalCrawler->Stats)
	{
		return;
	}

	UDCCRuleset* Ruleset = LocalCrawler->Stats->GetRuleset();
	if (!Ruleset)
	{
		return;
	}

	static const TCHAR* AbilityNames[] = { TEXT("Strength"), TEXT("Intelligence"), TEXT("Constitution"), TEXT("Dexterity"), TEXT("Charisma") };
	const int32 AbilityIndex = FMath::Clamp(static_cast<int32>(BreakdownAbility), 0, UE_ARRAY_COUNT(AbilityNames) - 1);

	const TArray<FDCCModifierSource> AbilitySources = LocalCrawler->GetAbilityScoreBreakdown(BreakdownAbility);
	const TArray<FDCCModifierSource> SkillSources = LocalCrawler->GetSkillRankBreakdown(BreakdownSkillId);

	int32 ScoreTotal = 0;
	for (const FDCCModifierSource& Source : AbilitySources)
	{
		ScoreTotal += Source.Amount;
	}

	const float PanelW = 380.0f;
	const int32 ExtraLines = SkillSources.Num() > 0 ? SkillSources.Num() + 2 : 0;
	const float PanelH = (AbilitySources.Num() + ExtraLines + 3) * LineHeight + 20.0f;
	const float PanelX = Canvas->SizeX - PanelW - 40.0f;
	const float PanelY = 120.0f;

	DrawPolishedPanel(PanelX - 8.0f, PanelY - 8.0f, PanelW + 16.0f, PanelH + 16.0f);

	float Y = PanelY;
	DrawText(FString::Printf(TEXT("%s  -  click the roll again to close"), AbilityNames[AbilityIndex]), HeadingColour, PanelX, Y);
	Y += LineHeight + 4.0f;

	for (const FDCCModifierSource& Source : AbilitySources)
	{
		DrawText(FString::Printf(TEXT("  %+d   %s"), Source.Amount, *Source.Label.ToString()), BodyColour, PanelX, Y);
		Y += LineHeight;
	}

	const int32 Modifier = Ruleset->GetAbilityModifier(ScoreTotal);
	DrawText(FString::Printf(TEXT("  = Score %d  ->  %+d to the roll"), ScoreTotal, Modifier), HeadingColour, PanelX, Y);
	Y += LineHeight;

	if (!SkillSources.IsEmpty())
	{
		Y += 4.0f;
		DrawText(FString::Printf(TEXT("Skill: %s"), *BreakdownSkillId.ToString()), HeadingColour, PanelX, Y);
		Y += LineHeight;

		for (const FDCCModifierSource& Source : SkillSources)
		{
			DrawText(FString::Printf(TEXT("  %+d   %s"), Source.Amount, *Source.Label.ToString()), BodyColour, PanelX, Y);
			Y += LineHeight;
		}
	}
}

float ADCCHUD::DrawFeedTab(float X, float Y)
{
	DrawText(TEXT("Feed  -  [L] cycle filter"), HeadingColour, X, Y);
	Y += LineHeight;

	if (FeedVisibility != EDCCFeedVisibility::Pinned)
	{
		AddUiHitBox(FVector2D(X, Y), FVector2D(200.0f, LineHeight), TEXT("FeedRePin"),
			/*bConsumesInput=*/true, /*Priority=*/1);
		DrawText(TEXT("  [click to re-pin the on-screen log]"), HeadingColour, X, Y);
		Y += LineHeight + 4.0f;
	}

	const ADCCGameState* GameState = GetWorld() ? GetWorld()->GetGameState<ADCCGameState>() : nullptr;
	if (!GameState)
	{
		return Y;
	}

	const ADCCCharacterBase* LocalCrawler = GetOwningCrawler();
	const TArray<FDCCEventLogEntry>& Log = GameState->GetEventLog();

	constexpr int32 TabFeedLineCount = 20;
	TArray<const FDCCEventLogEntry*> Shown;
	Shown.Reserve(TabFeedLineCount);
	for (int32 Index = Log.Num() - 1; Index >= 0 && Shown.Num() < TabFeedLineCount; --Index)
	{
		if (PassesFeedFilter(Log[Index], LocalCrawler))
		{
			Shown.Add(&Log[Index]);
		}
	}

	if (Shown.IsEmpty())
	{
		DrawText(TEXT("  (nothing yet)"), DimColour, X, Y);
		return Y + LineHeight;
	}

	for (int32 ShownIndex = Shown.Num() - 1; ShownIndex >= 0; --ShownIndex)
	{
		const float Age = static_cast<float>(ShownIndex) / FMath::Max(1, Shown.Num() - 1);
		// +10000 keeps this tab's hit box names from colliding with the
		// always-on box's, which can both be on screen in the same frame.
		Y = DrawFeedLine(*Shown[ShownIndex], X, Y,
			FeedEntryColour(*Shown[ShownIndex], Age, BodyColour, DimColour), LocalCrawler, 10000 + ShownIndex);
	}

	return Y;
}

float ADCCHUD::DrawChannelMessages(float X, float Y, EDCCChatChannel Channel, ADCCCharacterBase* Crawler,
	int32 LineCount, const FString& TargetFilter)
{
	// Same character-count approximation DrawAchievementDetail uses for its
	// own 400-wide card (44 chars), scaled to this panel's ~444 usable width
	// (the 460-wide tab panel, minus its X=32 left margin against a 16-unit
	// panel edge).
	constexpr int32 ChatWrapCharacters = 46;

	const ADCCGameState* GameState = GetWorld() ? GetWorld()->GetGameState<ADCCGameState>() : nullptr;
	if (!GameState)
	{
		return Y;
	}

	const FString LocalName = Crawler
		? (Crawler->DisplayName.IsEmpty() ? Crawler->GetActorNameOrLabel() : Crawler->DisplayName.ToString())
		: FString();

	const TArray<FDCCChatMessage>& AllMessages = GameState->GetChatMessages();

	TArray<const FDCCChatMessage*> Shown;
	Shown.Reserve(LineCount);
	for (int32 Index = AllMessages.Num() - 1; Index >= 0 && Shown.Num() < LineCount; --Index)
	{
		const FDCCChatMessage& Message = AllMessages[Index];
		if (Message.Channel != Channel)
		{
			continue;
		}

		// Whispers only ever show a conversation with one specific other
		// person - everyone else's whispers are filtered out here, which is
		// the entire privacy model (see AddChatMessage's own comment).
		if (Channel == EDCCChatChannel::Whispers)
		{
			if (TargetFilter.IsEmpty())
			{
				continue;
			}
			const bool bImSender = Message.SenderName == LocalName && Message.WhisperRecipientName == TargetFilter;
			const bool bImRecipient = Message.WhisperRecipientName == LocalName && Message.SenderName == TargetFilter;
			if (!bImSender && !bImRecipient)
			{
				continue;
			}
		}

		Shown.Add(&Message);
	}

	if (Shown.IsEmpty())
	{
		DrawText(TEXT("  (nothing yet)"), DimColour, X, Y);
		return Y + LineHeight;
	}

	FString LastHeaderedSender;
	for (int32 ShownIndex = Shown.Num() - 1; ShownIndex >= 0; --ShownIndex)
	{
		const FDCCChatMessage& Message = *Shown[ShownIndex];
		const bool bSenderDead = Message.SenderCharacter && Message.SenderCharacter->IsDead();

		// One header per run of consecutive messages from the same dead
		// sender, not one per line - it's a status marker, not noise.
		if (bSenderDead && LastHeaderedSender != Message.SenderName)
		{
			DrawText(TEXT("  -- message sent/received from a dead crawler --"),
				FLinearColor(0.6f, 0.35f, 0.35f), X, Y);
			Y += LineHeight;
			LastHeaderedSender = Message.SenderName;
		}
		else if (!bSenderDead)
		{
			LastHeaderedSender.Empty();
		}

		// Word-by-word, not one unbroken DrawText call - the panel is 460
		// units wide and an unwrapped "Sender: message" ran straight off its
		// right edge the instant either got long (same problem
		// DrawAchievementDetail's own WrapText exists to avoid), and this is
		// also what lets ":BORANT_W:"-style Emote-bucket tokens render as
		// real icons instead of literal bracketed text.
		const FString Line = FString::Printf(TEXT("  %s: %s"), *Message.SenderName, *Message.Text.ToString());
		Y = DrawChatLineWithEmotes(X, Y, X + ChatWrapCharacters * 9.1f, Line,
			Message.bModerated ? DimColour : BodyColour);
	}

	return Y;
}

float ADCCHUD::DrawChatLineWithEmotes(float X, float Y, float MaxX, const FString& Line, const FLinearColor& Colour)
{
	constexpr float IconSize = 20.0f;
	constexpr float WordGap = 6.0f;

	TArray<FString> Words;
	Line.ParseIntoArray(Words, TEXT(" "), /*CullEmpty=*/true);

	float CursorX = X;
	for (const FString& Word : Words)
	{
		UTexture2D* Icon = DCCChatter::FindEmoteIcon(Word);

		float AdvanceWidth;
		if (Icon)
		{
			AdvanceWidth = IconSize;
		}
		else
		{
			float TextW = 0.0f, TextH = 0.0f;
			GetTextSize(Word, TextW, TextH, GEngine->GetMediumFont(), 1.0f);
			AdvanceWidth = TextW;
		}

		// Wrap before drawing if this word would overrun the panel - but
		// never on the very first word of a line, or a single long word
		// would wrap forever against itself.
		if (CursorX > X && CursorX + AdvanceWidth > MaxX)
		{
			CursorX = X;
			Y += LineHeight;
		}

		if (Icon)
		{
			DrawTexture(Icon, CursorX, Y, IconSize, IconSize, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor::White);
		}
		else
		{
			DrawText(Word, Colour, CursorX, Y);
		}

		CursorX += AdvanceWidth + WordGap;
	}

	return Y + LineHeight;
}

float ADCCHUD::DrawChatSendRow(float X, float Y, EDCCChatChannel Channel, ADCCCharacterBase* Crawler,
	const FString& HitBoxSuffix)
{
	const bool bCanSend = Crawler && Crawler->CanSendChatMessage();

	AddUiHitBox(FVector2D(X, Y), FVector2D(300.0f, LineHeight),
		FName(*FString::Printf(TEXT("ChatOpen|%s"), *HitBoxSuffix)), /*bConsumesInput=*/bCanSend, /*Priority=*/1);

	if (!bCanSend)
	{
		DrawText(TEXT("  (that final message has already gone out)"), DimColour, X, Y);
	}
	else
	{
		DrawText(TEXT("  [click to type a message]"), DimColour, X, Y);
	}

	return Y + LineHeight;
}

float ADCCHUD::DrawChatterTab(float X, float Y)
{
	DrawText(TEXT("Chatter  -  the audience at home"), HeadingColour, X, Y);
	Y += LineHeight;

	return DrawChannelMessages(X, Y, EDCCChatChannel::Chatter, nullptr, 20);
}

float ADCCHUD::DrawAlliesTab(float X, float Y, ADCCCharacterBase* Crawler)
{
	DrawText(TEXT("Allies  -  everyone you've fist-bumped, still standing"), HeadingColour, X, Y);
	Y += LineHeight;

	UWorld* World = GetWorld();
	int32 Count = 0;
	if (World && Crawler)
	{
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			ADCCCharacterBase* Other = *It;
			if (!Other || Other == Crawler || !Other->IsBefriended() || !Other->IsAlive())
			{
				continue;
			}

			const FString Name = Other->DisplayName.IsEmpty()
				? Other->GetActorNameOrLabel()
				: Other->DisplayName.ToString();

			DrawText(FString::Printf(TEXT("  %s"), *Name), BodyColour, X, Y);
			Y += LineHeight;
			++Count;
		}
	}

	if (Count == 0)
	{
		DrawText(TEXT("  Nobody yet - go bump some fists."), DimColour, X, Y);
		Y += LineHeight;
	}

	Y += SectionGap;
	Y = DrawChannelMessages(X, Y, EDCCChatChannel::Allies, Crawler, 6);
	Y = DrawChatSendRow(X, Y, EDCCChatChannel::Allies, Crawler, TEXT("Allies"));

	return Y;
}

void ADCCHUD::OpenSocialFriend(const FString& Name)
{
	SocialFriend = Name;
	SocialView = 3;
	WhisperTargetName = Name;
	OpenMenuTab(EDCCMenuTab::Social);
	UE_LOG(LogTemp, Log, TEXT("[DCC Social] thread %s"), *Name);
}

float ADCCHUD::DrawSocial(float X, float Y, ADCCCharacterBase* Crawler)
{
	auto Pretty = [](int32 N)
	{
		if (N >= 1000)
		{
			return FString::Printf(TEXT("%.1fK"), N / 1000.0f);
		}
		return FString::FromInt(N);
	};
	auto Button = [this](float BX, float BY, float W, const FString& Label, const FString& Command)
	{
		AddUiHitBox(FVector2D(BX, BY), FVector2D(W, 18.0f), FName(*Command), true, 3);
		const DCCLook::FLook& K = DCCLook::Get();
		DrawRect(FLinearColor(K.Accent.R, K.Accent.G, K.Accent.B, 0.35f), BX - 1.0f, BY - 1.0f, W + 2.0f, 20.0f);
		DrawRect(K.Card, BX, BY, W, 18.0f);
		DrawText(Label, HeadingColour, BX + 6.0f, BY);
	};

	const FString Key = Crawler && Crawler->GetPlayerState()
		? DCCProfile::KeyFor(Crawler->GetPlayerState())
		: FString();
	const TArray<FDCCUpload>& Uploads = DCCProfile::GetUploads(Key);
	int32 Views = 0;
	int32 Likes = 0;
	int32 Best = 0;
	for (const FDCCUpload& Post : Uploads)
	{
		Views += Post.Views;
		Likes += Post.Likes;
		Best = FMath::Max(Best, Post.Views);
	}
	const int32 Subs = Views / 40 + Likes / 10;

	DrawText(TEXT("CHANNEL"), HeadingColour, X, Y);
	Y += LineHeight;
	DrawText(FString::Printf(TEXT("%s subscribers"), *Pretty(Subs)), BodyColour, X, Y);
	Y += LineHeight;
	DrawText(FString::Printf(TEXT("%s views    best post %s"), *Pretty(Views), *Pretty(Best)), DimColour, X, Y);
	Y += LineHeight + 4.0f;

	Button(X, Y, 90.0f, TEXT("PARTY"), TEXT("Soc|Party"));
	Button(X + 98.0f, Y, 90.0f, TEXT("ALLIES"), TEXT("Soc|Allies"));
	if (SocialView != 0)
	{
		Button(X + 196.0f, Y, 70.0f, TEXT("BACK"), TEXT("Soc|Back"));
	}
	Y += LineHeight + 6.0f;

	if (SocialView == 1)
	{
		DrawText(TEXT("Party"), HeadingColour, X, Y);
		Y += LineHeight;
		Y = DrawChannelMessages(X, Y, EDCCChatChannel::Party, Crawler, 8);
		return DrawChatSendRow(X, Y, EDCCChatChannel::Party, Crawler, TEXT("Party"));
	}
	if (SocialView == 2)
	{
		DrawText(TEXT("Allies"), HeadingColour, X, Y);
		Y += LineHeight;
		Y = DrawChannelMessages(X, Y, EDCCChatChannel::Allies, Crawler, 8);
		return DrawChatSendRow(X, Y, EDCCChatChannel::Allies, Crawler, TEXT("Allies"));
	}
	if (SocialView == 3 && !SocialFriend.IsEmpty())
	{
		DrawText(FString::Printf(TEXT("With %s"), *SocialFriend), HeadingColour, X, Y);
		Y += LineHeight;
		Y = DrawChannelMessages(X, Y, EDCCChatChannel::Whispers, Crawler, 8, SocialFriend);
		return DrawChatSendRow(X, Y, EDCCChatChannel::Whispers, Crawler, TEXT("WhisperMsg"));
	}
	auto DrawOnePost = [&](const FDCCUpload& Post) -> float
	{
		DrawText(Post.Title.IsEmpty() ? TEXT("Untitled") : Post.Title, HeadingColour, X, Y);
		Y += LineHeight;
		DrawText(FString::Printf(TEXT("%d views   %d likes   %d comments"), Post.Views, Post.Likes, Post.Comments), BodyColour, X, Y);
		Y += LineHeight;
		if (!Post.Moment.IsEmpty())
		{
			DrawText(Post.Moment, DimColour, X, Y);
			Y += LineHeight;
		}
		for (const FString& Line : Post.CommentLines)
		{
			DrawText(Line, BodyColour, X, Y);
			Y += LineHeight;
		}
		if (Post.CommentLines.Num() == 0)
		{
			DrawText(TEXT("No comments yet."), DimColour, X, Y);
			Y += LineHeight;
		}
		return Y;
	};
	if (SocialView == 4 && Uploads.IsValidIndex(SocialPost))
	{
		return DrawOnePost(Uploads[SocialPost]);
	}
	if ((SocialView == 5 || SocialView == 6) && !SocialFriend.IsEmpty())
	{
		const TArray<FDCCUpload>& Theirs = DCCProfile::GetUploads(SocialFriend);
		if (SocialView == 6 && Theirs.IsValidIndex(SocialPost))
		{
			DrawText(SocialFriend, DimColour, X, Y);
			Y += LineHeight;
			return DrawOnePost(Theirs[SocialPost]);
		}
		DrawText(FString::Printf(TEXT("%s"), *SocialFriend), HeadingColour, X, Y);
		Y += LineHeight;
		Button(X, Y, 110.0f, TEXT("WHISPER"), TEXT("Soc|Whisper"));
		Y += LineHeight + 6.0f;
		DrawText(TEXT("POSTS"), HeadingColour, X, Y);
		Y += LineHeight;
		if (Theirs.Num() == 0)
		{
			DrawText(TEXT("Nothing posted yet."), DimColour, X, Y);
			return Y + LineHeight;
		}
		const int32 TheirShown = FMath::Min(Theirs.Num(), 8);
		for (int32 i = 0; i < TheirShown; ++i)
		{
			const FDCCUpload& Post = Theirs[i];
			const FString Title = Post.Title.IsEmpty() ? TEXT("Untitled") : Post.Title;
			AddUiHitBox(FVector2D(X, Y), FVector2D(400.0f, LineHeight),
				FName(*FString::Printf(TEXT("Soc|Fu|%d"), i)), true, 2);
			DrawText(FString::Printf(TEXT("%s   %s"), *Title, *Pretty(Post.Views)), BodyColour, X, Y);
			Y += LineHeight;
		}
		return Y;
	}

	DrawText(TEXT("UPLOADS"), HeadingColour, X, Y);
	Y += LineHeight;
	if (Uploads.Num() == 0)
	{
		DrawText(TEXT("Nothing uploaded yet."), DimColour, X, Y);
		Y += LineHeight;
	}
	// Identical posts (same title, same views: repeated test rounds) fold into one row with a count (2026-11-21).
	int32 Rows = 0;
	TArray<FString> Seen;
	for (int32 i = 0; i < Uploads.Num() && Rows < 8; ++i)
	{
		const FDCCUpload& Post = Uploads[i];
		const FString Title = Post.Title.IsEmpty() ? TEXT("Untitled") : Post.Title;
		const FString Same = FString::Printf(TEXT("%s|%d"), *Title, Post.Views);
		if (Seen.Contains(Same))
		{
			continue;
		}
		Seen.Add(Same);
		int32 Copies = 0;
		for (const FDCCUpload& Other : Uploads)
		{
			Copies += (Other.Title.IsEmpty() ? FString(TEXT("Untitled")) : Other.Title) == Title && Other.Views == Post.Views ? 1 : 0;
		}
		AddUiHitBox(FVector2D(X, Y), FVector2D(400.0f, LineHeight),
			FName(*FString::Printf(TEXT("Soc|Up|%d"), i)), true, 2);
		DrawText(FString::Printf(TEXT("%s   %s%s"), *Title, *Pretty(Post.Views), Copies > 1 ? *FString::Printf(TEXT("   x%d"), Copies) : TEXT("")), BodyColour, X, Y);
		Y += LineHeight;
		++Rows;
	}

	if (MenuColumn2X > 0.0f)
	{
		X = MenuColumn2X; // inside the Steel window: friends and the chatter in the second column
		Y = MenuColumnTopY;
	}
	else
	{
		Y += 4.0f;
	}
	// The audience's chat, as a dropdown (2026-11-28, Zoe: "a dropdown button to let you view the chatter messages as
	// they scroll past"). While it is open the chatter keeps arriving (see bChatterShown in DrawHUDContents).
	Button(X, Y, 150.0f, bSocialChatterOpen ? TEXT("CHATTER  (hide)") : TEXT("CHATTER  (show)"), TEXT("Soc|Chatter"));
	Y += LineHeight + 6.0f;
	if (bSocialChatterOpen)
	{
		Y = DrawChannelMessages(X, Y, EDCCChatChannel::Chatter, nullptr, 12);
		Y += 8.0f;
	}
	DrawText(TEXT("FRIENDS"), HeadingColour, X, Y);
	Y += LineHeight;
	static const TCHAR* Roster[] = { TEXT("Zoe"), TEXT("Scott"), TEXT("CJ"), TEXT("Marcel"), TEXT("Vaughn"), TEXT("Kyle") };
	TSet<FString> Names;
	for (const TCHAR* One : Roster)
	{
		Names.Add(One);
	}
	if (UWorld* World = GetWorld())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			if (APlayerState* PS = It->Get() ? It->Get()->PlayerState : nullptr)
			{
				if (!PS->GetPlayerName().IsEmpty())
				{
					Names.Add(PS->GetPlayerName());
				}
			}
		}
	}
	for (const FString& Name : Names)
	{
		bool bOnline = false;
		if (UWorld* World = GetWorld())
		{
			for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
			{
				APlayerState* PS = It->Get() ? It->Get()->PlayerState : nullptr;
				if (PS && PS->GetPlayerName().Equals(Name, ESearchCase::IgnoreCase))
				{
					bOnline = true;
				}
			}
		}
		int32 TheirViews = 0;
		int32 TheirLikes = 0;
		for (const FDCCUpload& Post : DCCProfile::GetUploads(Name))
		{
			TheirViews += Post.Views;
			TheirLikes += Post.Likes;
		}
		const int32 TheirSubs = TheirViews / 40 + TheirLikes / 10;
		AddUiHitBox(FVector2D(X, Y), FVector2D(400.0f, LineHeight), FName(*FString::Printf(TEXT("Soc|Fr|%s"), *Name)), true, 2);
		DrawText(FString::Printf(TEXT("%s %s   %s"), bOnline ? TEXT("*") : TEXT("."), *Name, *Pretty(TheirSubs)),
			bOnline ? BodyColour : DimColour, X, Y);
		Y += LineHeight;
	}
	return Y;
}

float ADCCHUD::DrawWhispersTab(float X, float Y, ADCCCharacterBase* Crawler)
{
	DrawText(TEXT("Whispers  -  private, one name at a time"), HeadingColour, X, Y);
	Y += LineHeight;

	AddUiHitBox(FVector2D(X, Y), FVector2D(300.0f, LineHeight), TEXT("ChatOpen|WhisperTarget"),
		/*bConsumesInput=*/true, /*Priority=*/1);
	DrawText(FString::Printf(TEXT("  [click to set name]  Talking to: %s"),
		WhisperTargetName.IsEmpty() ? TEXT("(nobody yet)") : *WhisperTargetName),
		HeadingColour, X, Y);
	Y += LineHeight + SectionGap;

	if (WhisperTargetName.IsEmpty())
	{
		DrawText(TEXT("  Set a name above to open a conversation."), DimColour, X, Y);
		return Y + LineHeight;
	}

	Y = DrawChannelMessages(X, Y, EDCCChatChannel::Whispers, Crawler, 8, WhisperTargetName);
	Y = DrawChatSendRow(X, Y, EDCCChatChannel::Whispers, Crawler, TEXT("WhisperMsg"));

	return Y;
}

void ADCCHUD::OpenChatInputForChannel(EDCCChatChannel Channel, EDCCChatInputMode Mode, float X, float Y)
{
	if (!PlayerOwner)
	{
		return;
	}

	if (!ChatInputWidget)
	{
		ChatInputWidget = CreateWidget<UDCCChatInputWidget>(PlayerOwner, UDCCChatInputWidget::StaticClass());
		if (ChatInputWidget)
		{
			ChatInputWidget->OnSubmitted.AddDynamic(this, &ADCCHUD::HandleChatInputSubmitted);
			ChatInputWidget->OnCancelled.AddDynamic(this, &ADCCHUD::HandleChatInputCancelled);
		}
	}

	if (!ChatInputWidget)
	{
		return;
	}

	ActiveChatChannel = Channel;
	ChatInputMode = Mode;

	const FText Hint = Mode == EDCCChatInputMode::WhisperTarget
		? NSLOCTEXT("DCC", "WhisperTargetHint", "Type a crawler's name...")
		: NSLOCTEXT("DCC", "ChatMessageHint", "Type a message...");
	ChatInputWidget->SetHintText(Hint);

	if (!ChatInputWidget->IsInViewport())
	{
		ChatInputWidget->AddToViewport(100);
	}

	ChatInputWidget->SetPositionInViewport(FVector2D(X, Y), false);
	ChatInputWidget->SetDesiredSizeInViewport(FVector2D(300.0f, LineHeight + 8.0f));
	ChatInputWidget->FocusInput();
}

void ADCCHUD::CloseChatInput()
{
	if (ChatInputWidget && ChatInputWidget->IsInViewport())
	{
		ChatInputWidget->RemoveFromParent();
	}
	ChatInputMode = EDCCChatInputMode::None;
}

void ADCCHUD::HandleChatInputSubmitted(const FString& SubmittedText)
{
	ADCCCharacterBase* Crawler = GetOwningCrawler();

	if (ChatInputMode == EDCCChatInputMode::WhisperTarget)
	{
		WhisperTargetName = SubmittedText;
		CloseChatInput();

		// Straight into typing the actual message - a name on its own isn't
		// useful, so there's no reason to make that two separate clicks.
		OpenChatInputForChannel(EDCCChatChannel::Whispers, EDCCChatInputMode::Message, 32.0f,
			CachedViewportHeight - 90.0f);
		return;
	}

	if (Crawler)
	{
		const FString WhisperTarget = ActiveChatChannel == EDCCChatChannel::Whispers ? WhisperTargetName : FString();
		Crawler->Server_SendChatMessage(ActiveChatChannel, WhisperTarget, FText::FromString(SubmittedText));
	}

	CloseChatInput();
}

void ADCCHUD::HandleChatInputCancelled()
{
	CloseChatInput();
}

// ---------------------------------------------------------------------------
// Onboarding: HUD gating and the System window (2026-11-05)
// ---------------------------------------------------------------------------

bool ADCCHUD::IsHudFeatureUnlocked(EDCCHudFeature Feature) const
{
	const ADCCCharacterBase* Crawler = GetOwningCrawler();
	const UDCCOnboardingComponent* Onboarding = Crawler ? Crawler->Onboarding.Get() : nullptr;

	// No pawn (spectating, a rover) or no component: nothing is withheld.
	return !Onboarding || Onboarding->IsFeatureUnlocked(Feature);
}

bool ADCCHUD::IsMenuTabUnlocked(EDCCMenuTab Tab) const
{
	switch (Tab)
	{
	case EDCCMenuTab::Character:    return IsHudFeatureUnlocked(EDCCHudFeature::MenuCharacter);
	case EDCCMenuTab::Skills:       return IsHudFeatureUnlocked(EDCCHudFeature::MenuSkills);
	case EDCCMenuTab::Inventory:    return IsHudFeatureUnlocked(EDCCHudFeature::MenuInventory);
	case EDCCMenuTab::Feed:         return IsHudFeatureUnlocked(EDCCHudFeature::EventFeed);
	case EDCCMenuTab::Chatter:
	case EDCCMenuTab::Allies:
	case EDCCMenuTab::Whispers:     return false;
	case EDCCMenuTab::Settings:     return true; // your own keys are always yours to change
	case EDCCMenuTab::Social:       return true;
	case EDCCMenuTab::Crawlers:     return true;
	case EDCCMenuTab::Skins:        return true;
	case EDCCMenuTab::Quests:       return true;
	default:                        return IsHudFeatureUnlocked(EDCCHudFeature::MenuSocial);
	}
}

namespace
{
	FLinearColor SystemAccent(EDCCSystemWindowStyle Style)
	{
		switch (Style)
		{
		case EDCCSystemWindowStyle::Reward:
		case EDCCSystemWindowStyle::Toast:   return FLinearColor(1.0f, 0.78f, 0.22f);
		case EDCCSystemWindowStyle::Warning: return FLinearColor(1.0f, 0.28f, 0.25f);
		default:                             return FLinearColor(0.30f, 0.86f, 1.0f);
		}
	}
}

// A small gold card above the belt with a flare as it lands (2026-12-07, Vaughn: the level-up window "in combat is
// inconvenient ... a small flare and box on the bottom of the screen would be nicer"). No dimming, no key to close: it goes
// after 8 s (UDCCOnboardingComponent::GetActiveWindow) and the game keeps every key meanwhile.
void ADCCHUD::DrawLevelToast(const FDCCSystemWindowPayload& Window, float Age)
{
	if (!Canvas || !GEngine)
	{
		return;
	}
	constexpr float Life = 8.0f;
	const float Alpha = FMath::Clamp(Age / 0.2f, 0.0f, 1.0f) * FMath::Clamp((Life - Age) / 0.6f, 0.0f, 1.0f);
	if (Alpha <= 0.0f)
	{
		return;
	}
	const FLinearColor Gold(1.0f, 0.78f, 0.22f);
	UFont* TitleFont = GEngine->GetMediumFont();
	UFont* BodyFont = GEngine->GetSmallFont();
	const float W = FMath::Min(520.0f, Canvas->SizeX - 60.0f);
	constexpr float Pad = 12.0f;

	// The body, wrapped; '|' starts a new line.
	TArray<FString> Lines;
	TArray<FString> Paragraphs;
	Window.Body.ToString().ParseIntoArray(Paragraphs, TEXT("|"), true);
	for (const FString& Paragraph : Paragraphs)
	{
		TArray<FString> Words;
		Paragraph.TrimStartAndEnd().ParseIntoArray(Words, TEXT(" "), true);
		FString Current;
		for (const FString& Word : Words)
		{
			const FString Candidate = Current.IsEmpty() ? Word : Current + TEXT(" ") + Word;
			float TW = 0.0f, TH = 0.0f;
			GetTextSize(Candidate, TW, TH, BodyFont, 1.0f);
			if (TW > W - Pad * 2.0f && !Current.IsEmpty())
			{
				Lines.Add(Current);
				Current = Word;
			}
			else
			{
				Current = Candidate;
			}
		}
		if (!Current.IsEmpty())
		{
			Lines.Add(Current);
		}
	}
	constexpr float LineH = 16.0f;
	const float H = Pad + 26.0f + Lines.Num() * LineH + Pad;
	// Slides up a little as it arrives, and sits above the belt and its hint line.
	const float Rise = (1.0f - FMath::InterpEaseOut(0.0f, 1.0f, FMath::Clamp(Age / 0.3f, 0.0f, 1.0f), 3.0f)) * 30.0f;
	const float X = (Canvas->SizeX - W) * 0.5f;
	const float Y = Canvas->SizeY - 120.0f - H + Rise;

	// The flare: a gold burst that grows and fades over the first second and a half.
	if (Age < 1.5f)
	{
		const float T = Age / 1.5f;
		const float Grow = 6.0f + 60.0f * T;
		DrawRect(FLinearColor(Gold.R, Gold.G, Gold.B, 0.35f * (1.0f - T)), X - Grow, Y - Grow * 0.5f, W + Grow * 2.0f, H + Grow);
		for (int32 Ray = 0; Ray < 6; ++Ray)
		{
			const float RX = X + W * (Ray + 0.5f) / 6.0f;
			DrawRect(FLinearColor(1.0f, 0.92f, 0.6f, 0.6f * (1.0f - T)), RX - 1.5f, Y - 14.0f - 40.0f * T, 3.0f, 14.0f + 40.0f * T);
		}
	}
	for (int32 Ring = 3; Ring >= 1; --Ring)
	{
		DrawRect(FLinearColor(Gold.R, Gold.G, Gold.B, 0.12f * Alpha), X - Ring * 2.0f, Y - Ring * 2.0f, W + Ring * 4.0f, H + Ring * 4.0f);
	}
	DrawRect(FLinearColor(Gold.R, Gold.G, Gold.B, 0.9f * Alpha), X - 1.0f, Y - 1.0f, W + 2.0f, H + 2.0f);
	DrawRect(FLinearColor(0.03f, 0.03f, 0.05f, 0.94f * Alpha), X, Y, W, H);
	DrawRect(FLinearColor(Gold.R, Gold.G, Gold.B, Alpha), X, Y, 4.0f, H);

	const FString Title = FString::Printf(TEXT("%s   %s"), *Window.Header.ToString(), *Window.Title.ToString().ToUpper());
	DrawText(Title, FLinearColor(Gold.R, Gold.G, Gold.B, Alpha), X + Pad + 4.0f, Y + Pad - 2.0f, TitleFont, 1.0f);
	for (int32 i = 0; i < Lines.Num(); ++i)
	{
		DrawText(Lines[i], FLinearColor(0.92f, 0.9f, 0.85f, Alpha), X + Pad + 4.0f, Y + Pad + 26.0f + i * LineH, BodyFont, 1.0f);
	}
}

void ADCCHUD::DrawSystemWindow(ADCCCharacterBase* Crawler)
{
	UDCCOnboardingComponent* Onboarding = Crawler ? Crawler->Onboarding.Get() : nullptr;
	const FDCCSystemWindowPayload* Window = Onboarding ? Onboarding->GetActiveWindow() : nullptr;
	if (!Window || !Canvas || !GEngine)
	{
		return;
	}

	// The look is the bright, glassy "status window" of the isekai shows the
	// party already knows: a dark pane, a hard glowing frame, everything in
	// caps, and it unrolls instead of fading. Built from rects and text on
	// Canvas for the same reason the rest of this HUD is (see the header).
	const float Age = Onboarding->GetActiveWindowAge();
	if (Window->Style == EDCCSystemWindowStyle::Toast)
	{
		DrawLevelToast(*Window, Age);
		return;
	}
	const float Unroll = FMath::InterpEaseOut(0.0f, 1.0f, FMath::Clamp(Age / 0.28f, 0.0f, 1.0f), 3.0f);
	const float TextAlpha = FMath::Clamp((Age - 0.2f) / 0.25f, 0.0f, 1.0f);
	const FLinearColor Accent = SystemAccent(Window->Style);

	UFont* TitleFont = GEngine->GetLargeFont();
	UFont* BodyFont = GEngine->GetMediumFont();

	const float PanelW = FMath::Min(780.0f, Canvas->SizeX - 80.0f);
	const float Pad = 34.0f;

	// Body text, wrapped by measured width. '|' forces a paragraph break.
	TArray<FString> Lines;
	{
		TArray<FString> Paragraphs;
		Window->Body.ToString().ParseIntoArray(Paragraphs, TEXT("|"), /*CullEmpty=*/false);
		for (int32 P = 0; P < Paragraphs.Num(); ++P)
		{
			TArray<FString> Words;
			Paragraphs[P].TrimStartAndEnd().ParseIntoArray(Words, TEXT(" "), true);
			FString Current;
			for (const FString& Word : Words)
			{
				const FString Candidate = Current.IsEmpty() ? Word : Current + TEXT(" ") + Word;
				float W = 0.0f, H = 0.0f;
				GetTextSize(Candidate, W, H, BodyFont, 1.0f);
				if (W > PanelW - Pad * 2.0f && !Current.IsEmpty())
				{
					Lines.Add(Current);
					Current = Word;
				}
				else
				{
					Current = Candidate;
				}
			}
			Lines.Add(Current);
			if (P < Paragraphs.Num() - 1)
			{
				Lines.Add(FString());
			}
		}
	}

	const float BodyLineH = 24.0f;
	const float FullH = Pad + 22.0f + 46.0f + 18.0f + Lines.Num() * BodyLineH + 22.0f + 30.0f + Pad * 0.5f;
	const float PanelH = FMath::Max(6.0f, FullH * Unroll);
	const float X = (Canvas->SizeX - PanelW) * 0.5f;
	const float CentreY = Canvas->SizeY * 0.42f;
	const float Y = CentreY - PanelH * 0.5f;

	// Dim the world a little: the window is the only thing that matters right now.
	DrawRect(FLinearColor(0.0f, 0.0f, 0.02f, 0.35f * Unroll), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);

	// Outer glow: a few widening, fading frames.
	for (int32 Ring = 4; Ring >= 1; --Ring)
	{
		const float Grow = Ring * 3.0f;
		FLinearColor Glow = Accent;
		Glow.A = 0.10f * Unroll;
		DrawRect(Glow, X - Grow, Y - Grow, PanelW + Grow * 2.0f, PanelH + Grow * 2.0f);
	}

	DrawRect(FLinearColor(0.01f, 0.03f, 0.09f, 0.94f), X, Y, PanelW, PanelH);

	// Scanlines, faint.
	for (float LineY = Y + 3.0f; LineY < Y + PanelH; LineY += 5.0f)
	{
		DrawRect(FLinearColor(Accent.R, Accent.G, Accent.B, 0.035f), X, LineY, PanelW, 1.0f);
	}

	// Hard frame plus corner brackets.
	const float T = 2.0f;
	DrawRect(Accent, X, Y, PanelW, T);
	DrawRect(Accent, X, Y + PanelH - T, PanelW, T);
	DrawRect(Accent, X, Y, T, PanelH);
	DrawRect(Accent, X + PanelW - T, Y, T, PanelH);
	const float Bracket = 22.0f;
	const float BT = 5.0f;
	if (PanelH > Bracket * 2.0f)
	{
		DrawRect(Accent, X - 4.0f, Y - 4.0f, Bracket, BT);
		DrawRect(Accent, X - 4.0f, Y - 4.0f, BT, Bracket);
		DrawRect(Accent, X + PanelW + 4.0f - Bracket, Y - 4.0f, Bracket, BT);
		DrawRect(Accent, X + PanelW + 4.0f - BT, Y - 4.0f, BT, Bracket);
		DrawRect(Accent, X - 4.0f, Y + PanelH + 4.0f - BT, Bracket, BT);
		DrawRect(Accent, X - 4.0f, Y + PanelH + 4.0f - Bracket, BT, Bracket);
		DrawRect(Accent, X + PanelW + 4.0f - Bracket, Y + PanelH + 4.0f - BT, Bracket, BT);
		DrawRect(Accent, X + PanelW + 4.0f - BT, Y + PanelH + 4.0f - Bracket, BT, Bracket);
	}

	if (TextAlpha <= 0.0f)
	{
		return;
	}

	float CursorY = Y + Pad * 0.6f;

	// Header: [ NOTIFICATION ]
	{
		const FString Header = FString::Printf(TEXT("[ %s ]"),
			*(Window->Header.IsEmpty() ? FString(TEXT("NOTIFICATION")) : Window->Header.ToString().ToUpper()));
		float W = 0.0f, H = 0.0f;
		GetTextSize(Header, W, H, BodyFont, 1.0f);
		FLinearColor C = Accent;
		C.A = TextAlpha;
		DrawText(Header, C, X + (PanelW - W) * 0.5f, CursorY, BodyFont, 1.0f);
		CursorY += 30.0f;
	}

	// Title, large and centred.
	{
		const FString Title = Window->Title.ToString().ToUpper();
		const float Scale = 1.5f;
		float W = 0.0f, H = 0.0f;
		GetTextSize(Title, W, H, TitleFont, Scale);
		DrawText(Title, FLinearColor(1.0f, 1.0f, 1.0f, TextAlpha), X + (PanelW - W) * 0.5f, CursorY, TitleFont, Scale);
		CursorY += 46.0f;
	}

	// Divider.
	DrawRect(FLinearColor(Accent.R, Accent.G, Accent.B, 0.55f * TextAlpha), X + Pad, CursorY, PanelW - Pad * 2.0f, 1.0f);
	CursorY += 16.0f;

	for (const FString& Line : Lines)
	{
		DrawText(Line, FLinearColor(0.88f, 0.94f, 1.0f, TextAlpha), X + Pad, CursorY, BodyFont, 1.0f);
		CursorY += BodyLineH;
	}

	// Footer: the prompt pulses so it reads as live, plus how many are waiting.
	const float Pulse = 0.55f + 0.45f * FMath::Sin(GetWorld()->GetRealTimeSeconds() * 4.0f);
	FString Footer = TEXT("[E]  ACKNOWLEDGE");
	if (Onboarding->GetQueuedWindowCount() > 1)
	{
		Footer = FString::Printf(TEXT("%d MORE  -  %s"), Onboarding->GetQueuedWindowCount() - 1, *Footer);
	}
	float FW = 0.0f, FH = 0.0f;
	GetTextSize(Footer, FW, FH, BodyFont, 1.0f);
	FLinearColor FooterColour = Accent;
	FooterColour.A = TextAlpha * Pulse;
	DrawText(Footer, FooterColour, X + PanelW - Pad - FW, Y + PanelH - Pad * 0.5f - FH - 6.0f, BodyFont, 1.0f);
}
// ---------------------------------------------------------------------------
// Party menu (2026-11-12)
// ---------------------------------------------------------------------------

void ADCCHUD::BeginPlay()
{
	Super::BeginPlay();

	DCCSession::EnsureFailureHandlers();

	// The pose bench as its own program: open the bench as soon as there is a
	// body on the stage, and keep it open (closing it quits the program).
	bBenchTool = DCCArcade::IsBenchTool(GetWorld());
	if (bBenchTool)
	{
		GetWorldTimerManager().SetTimer(BenchToolTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (IsGearBenchOpen())
			{
				GetWorldTimerManager().ClearTimer(BenchToolTimer);
			}
			else if (GetOwningCrawler())
			{
				ToggleGearBench();
			}
		}), 0.25f, true);
		return;
	}

	// A launched game starts at the front door (character select), then the Den.
	if (DCCArcade::IsFrontDoor(GetWorld()))
	{
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			OpenCharacterSelect();
		}), 0.1f, false);
		return;
	}

	// PLAY travels with seamless travel. That swaps in a new controller and
	// destroys this HUD's predecessor only after the local player has already
	// moved, so the old EndPlay's SetInputMode never reaches the viewport.
	// The front door's menu leaves that viewport on SetIgnoreInput(true)
	// (UI-only). The Den then draws and ticks, and every key is dropped.
	if (PlayerOwner)
	{
		PlayerOwner->SetInputMode(FInputModeGameOnly());
		PlayerOwner->bShowMouseCursor = false;
	}
	if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
	{
		Viewport->SetIgnoreInput(false);
	}

	DCCArcade::MaybeStartInLobby(GetWorld());

	// The party menu opens on its own only when there is something to read in
	// it: why a join failed, or (once per hosting) the invite for a host who just
	// clicked HOST A PARTY and has nobody yet. It used to open on every level
	// load of a launched game, which meant at the start of every minigame; the
	// main menu (front door) now does the "what do you want to do" job.
	const UWorld* World = GetWorld();
	static bool bShownInviteForThisHosting = false;
	const bool bHosting = World && World->GetNetMode() == NM_ListenServer;
	const bool bLonelyHost = bHosting && !bShownInviteForThisHosting && World->GetGameState()
		&& World->GetGameState()->PlayerArray.Num() <= 1;
	if (!bHosting)
	{
		bShownInviteForThisHosting = false; // the next HOST A PARTY shows it again
	}
	if (bLonelyHost)
	{
		bShownInviteForThisHosting = true;
	}
	if (bLonelyHost || DCCSession::HasPendingError())
	{
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (!IsSessionMenuOpen())
			{
				ToggleSessionMenu();
			}
		}), 0.75f, false);
	}
}

bool ADCCHUD::IsSessionMenuOpen() const
{
	return SessionMenu && SessionMenu->IsInViewport();
}

bool ADCCHUD::IsPauseMenuOpen() const
{
	return PauseMenu && PauseMenu->IsInViewport();
}

void ADCCHUD::TogglePauseMenu()
{
	if (!PlayerOwner)
	{
		return;
	}
	if (IsPauseMenuOpen())
	{
		PauseMenu->RemoveFromParent();
		ApplyCursorForOpenPanels();
		return;
	}
	if (!PauseMenu)
	{
		PauseMenu = CreateWidget<UDCCPauseMenuWidget>(PlayerOwner, UDCCPauseMenuWidget::StaticClass());
		if (!PauseMenu)
		{
			return;
		}
		TWeakObjectPtr<ADCCHUD> WeakHud(this);
		auto Close = [WeakHud]() { if (WeakHud.IsValid() && WeakHud->IsPauseMenuOpen()) { WeakHud->TogglePauseMenu(); } };
		PauseMenu->OnResume = Close;
		PauseMenu->OnCharacterSheet = [WeakHud, Close]()
		{
			Close();
			if (WeakHud.IsValid()) { WeakHud->OpenMenuTab(EDCCMenuTab::Character); }
		};
		PauseMenu->OnSettings = [WeakHud, Close]()
		{
			Close();
			if (WeakHud.IsValid()) { WeakHud->OpenMenuTab(EDCCMenuTab::Settings); }
		};
		// The same two exits as the Tab menu's MAIN MENU / QUIT GAME buttons, already confirmed on the card.
		PauseMenu->OnLeave = [WeakHud, Close]()
		{
			APlayerController* PC = WeakHud.IsValid() ? WeakHud->PlayerOwner.Get() : nullptr;
			Close();
			if (PC) { DCCSession::Leave(PC); }
		};
		PauseMenu->OnQuit = [WeakHud]()
		{
			if (WeakHud.IsValid())
			{
				UKismetSystemLibrary::QuitGame(WeakHud->GetWorld(), WeakHud->PlayerOwner, EQuitPreference::Quit, false);
			}
		};
	}
	PauseMenu->Reset();
	PauseMenu->AddToViewport(60);
	ApplyCursorForOpenPanels();
}

void ADCCHUD::ToggleSessionMenu()
{
	if (!PlayerOwner)
	{
		return;
	}

	if (IsSessionMenuOpen())
	{
		SessionMenu->RemoveFromParent();
		ApplyCursorForOpenPanels();
		return;
	}

	if (!SessionMenu)
	{
		SessionMenu = CreateWidget<UDCCSessionMenuWidget>(PlayerOwner, UDCCSessionMenuWidget::StaticClass());
		if (!SessionMenu)
		{
			return;
		}
		TWeakObjectPtr<ADCCHUD> WeakHud(this);
		SessionMenu->OnCloseRequested = [WeakHud]()
		{
			if (WeakHud.IsValid() && WeakHud->IsSessionMenuOpen())
			{
				WeakHud->ToggleSessionMenu();
			}
		};
	}

	SessionMenu->AddToViewport(50);
	SessionMenu->Refresh();
	ApplyCursorForOpenPanels();
}

void ADCCHUD::ShowCharacterSheet(bool bShow)
{
	const bool bOpen = CharacterSheet && CharacterSheet->IsInViewport();
	if (bShow == bOpen || !PlayerOwner)
	{
		return;
	}
	if (!bShow)
	{
		CharacterSheet->RemoveFromParent();
		return;
	}
	if (!CharacterSheet)
	{
		CharacterSheet = CreateWidget<UDCCCharacterSheetWidget>(PlayerOwner, UDCCCharacterSheetWidget::StaticClass());
		if (!CharacterSheet)
		{
			return;
		}
		TWeakObjectPtr<ADCCHUD> WeakHud(this);
		CharacterSheet->OnTabRequested = [WeakHud](int32 Tab)
		{
			if (WeakHud.IsValid())
			{
				WeakHud->OpenMenuTab(static_cast<EDCCMenuTab>(Tab));
			}
		};
		CharacterSheet->OnCloseRequested = [WeakHud]()
		{
			if (WeakHud.IsValid() && WeakHud->IsMenuVisible())
			{
				WeakHud->ToggleMenu();
			}
		};
		CharacterSheet->OnHudCommand = [WeakHud](FName Command)
		{
			if (WeakHud.IsValid())
			{
				WeakHud->NotifyHitBoxClick(Command);
			}
		};
		CharacterSheet->OnQuickActions = [WeakHud](TArray<TPair<FString, FString>>& Out, FString& Hint)
		{
			if (WeakHud.IsValid())
			{
				WeakHud->GetQuickActions(Out, Hint);
			}
		};
		CharacterSheet->OnOpenLootBoxes = [WeakHud]()
		{
			if (WeakHud.IsValid())
			{
				if (WeakHud->IsMenuVisible())
				{
					WeakHud->ToggleMenu();
				}
				if (!WeakHud->IsLootBoxScreenOpen())
				{
					WeakHud->ToggleLootBoxScreen();
				}
			}
		};
	}
	CharacterSheet->AddToViewport(40);
}

void ADCCHUD::ShowBroadcast(const FString& Speaker, const FString& Text, float Seconds)
{
	BroadcastSpeaker = Speaker;
	BroadcastText = Text;
	BroadcastUntil = GetWorld() ? GetWorld()->GetRealTimeSeconds() + Seconds : 0.0;
}

bool ADCCHUD::IsEventPanelOpen() const
{
	return EventPanel && EventPanel->IsInViewport();
}

void ADCCHUD::ToggleEventPanel()
{
	if (!PlayerOwner)
	{
		return;
	}
	if (IsEventPanelOpen())
	{
		EventPanel->RemoveFromParent();
		EventPanel = nullptr; // built fresh each time it opens, so its numbers are current
		ApplyCursorForOpenPanels();
		return;
	}
	EventPanel = CreateWidget<UDCCEventPanelWidget>(PlayerOwner, UDCCEventPanelWidget::StaticClass());
	if (!EventPanel)
	{
		return;
	}
	TWeakObjectPtr<ADCCHUD> WeakHud(this);
	EventPanel->OnCloseRequested = [WeakHud]()
	{
		if (WeakHud.IsValid() && WeakHud->IsEventPanelOpen())
		{
			WeakHud->ToggleEventPanel();
		}
	};
	EventPanel->AddToViewport(64);
	ApplyCursorForOpenPanels();
}

bool ADCCHUD::IsCosmeticShopOpen() const
{
	return CosmeticShop && CosmeticShop->IsInViewport();
}

void ADCCHUD::OpenCosmeticShop(int32 Tab)
{
	if (!PlayerOwner || IsCosmeticShopOpen())
	{
		return;
	}
	if (!CosmeticShop)
	{
		CosmeticShop = CreateWidget<UDCCCosmeticShopWidget>(PlayerOwner, UDCCCosmeticShopWidget::StaticClass());
		if (!CosmeticShop)
		{
			return;
		}
		TWeakObjectPtr<ADCCHUD> WeakHud(this);
		CosmeticShop->OnCloseRequested = [WeakHud]()
		{
			if (WeakHud.IsValid())
			{
				WeakHud->CloseCosmeticShop();
			}
		};
	}
	CosmeticShop->OpenOn(Tab);
	CosmeticShop->AddToViewport(62);
	ApplyCursorForOpenPanels();
}

void ADCCHUD::CloseCosmeticShop()
{
	if (IsCosmeticShopOpen())
	{
		CosmeticShop->RemoveFromParent();
		ApplyCursorForOpenPanels();
	}
}

void ADCCHUD::UpdateRoundOver()
{
	const ADCCArcadeArena* Arena = nullptr;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ADCCArcadeArena> It(World); It; ++It)
		{
			Arena = *It;
			break;
		}
	}
	const bool bWant = Arena && Arena->bRoundOver && PlayerOwner;
	const bool bShowing = RoundOver && RoundOver->IsInViewport();
	if (bWant && !bShowing)
	{
		if (!RoundOver)
		{
			RoundOver = CreateWidget<UDCCRoundOverWidget>(PlayerOwner, UDCCRoundOverWidget::StaticClass());
		}
		if (RoundOver)
		{
			RoundOver->Arena = const_cast<ADCCArcadeArena*>(Arena);
			RoundOver->AddToViewport(55);
			ApplyCursorForOpenPanels();
		}
	}
	else if (!bWant && bShowing)
	{
		RoundOver->RemoveFromParent();
		ApplyCursorForOpenPanels();
	}

	// Dead Air's early ride up: shown while everyone standing is in the cage, to those standing in it.
	const ADCCArcadeHaunt* Haunt = Cast<ADCCArcadeHaunt>(Arena);
	const APawn* Me = PlayerOwner ? PlayerOwner->GetPawn() : nullptr;
	const bool bCage = Haunt && PlayerOwner && Haunt->bAllInCage && Haunt->ReelPhase == 0 && !Haunt->bRoundOver
		&& Me && Haunt->IsInCage(Me->GetActorLocation());
	const bool bCageShowing = CageVote && CageVote->IsInViewport();
	if (bCage && !bCageShowing)
	{
		if (!CageVote)
		{
			CageVote = CreateWidget<UDCCCageVoteWidget>(PlayerOwner, UDCCCageVoteWidget::StaticClass());
		}
		if (CageVote)
		{
			CageVote->Haunt = const_cast<ADCCArcadeHaunt*>(Haunt);
			CageVote->bVoted = false;
			CageVote->AddToViewport(54);
			ApplyCursorForOpenPanels();
		}
	}
	else if (!bCage && bCageShowing)
	{
		CageVote->RemoveFromParent();
		ApplyCursorForOpenPanels();
	}
}

void ADCCHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (EventPanel)
	{
		EventPanel->RemoveFromParent();
	}
	if (HudPaint.IsValid())
	{
		if (ULocalPlayer* LP = PlayerOwner ? PlayerOwner->GetLocalPlayer() : nullptr)
		{
			if (LP->ViewportClient)
			{
				LP->ViewportClient->RemoveViewportWidgetContent(HudPaint.ToSharedRef());
			}
		}
		HudPaint.Reset();
	}
	// Like the select screen, these belong to this level, not the next one.
	if (CosmeticShop)
	{
		CosmeticShop->RemoveFromParent();
	}
	if (RoundOver)
	{
		RoundOver->RemoveFromParent();
	}
	if (CageVote)
	{
		CageVote->RemoveFromParent();
	}
	if (StarterKit)
	{
		StarterKit->RemoveFromParent();
	}

	// The select screen must not follow into the Den. SetInputMode here only
	// works when this controller still owns the local player. Seamless travel
	// moves the player first and then destroys us, so the call no-ops and the
	// viewport stays on "ignore input" until the new HUD's BeginPlay.
	if (CharacterSelect)
	{
		CharacterSelect->RemoveFromParent();
		CharacterSelect = nullptr;
		if (PlayerOwner && PlayerOwner->Player)
		{
			PlayerOwner->SetInputMode(FInputModeGameOnly());
			PlayerOwner->bShowMouseCursor = false;
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ADCCHUD::OpenCharacterSelect()
{
	if (!PlayerOwner || CharacterSelect)
	{
		return;
	}
	CharacterSelect = CreateWidget<UDCCCharacterSelectWidget>(PlayerOwner, UDCCCharacterSelectWidget::StaticClass());
	if (!CharacterSelect)
	{
		return;
	}
	CharacterSelect->AddToViewport(60);
	CharacterSelect->Refresh();
	ApplyCursorForOpenPanels();
}

void ADCCHUD::ApplyCursorForOpenPanels()
{
	if (!PlayerOwner)
	{
		return;
	}

	// The event page is modal too.
	if (IsEventPanelOpen())
	{
		PlayerOwner->bShowMouseCursor = true;
		PlayerOwner->bEnableClickEvents = true;
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(EventPanel->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerOwner->SetInputMode(InputMode);
		return;
	}

	// The shop is modal: clicks buy things.
	if (IsCosmeticShopOpen())
	{
		PlayerOwner->bShowMouseCursor = true;
		PlayerOwner->bEnableClickEvents = true;
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(CosmeticShop->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerOwner->SetInputMode(InputMode);
		if (CharacterSelect)
		{
			CharacterSelect->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	// The main menu owns everything until it travels to the Den, except the
	// pose bench opened from it, which hides the menu while it is up.
	if (CharacterSelect)
	{
		CharacterSelect->SetVisibility(IsGearBenchOpen() ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
	if (CharacterSelect && CharacterSelect->IsInViewport() && !IsGearBenchOpen())
	{
		PlayerOwner->bShowMouseCursor = true;
		PlayerOwner->bEnableClickEvents = true;
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(CharacterSelect->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerOwner->SetInputMode(InputMode);
		return;
	}

	const bool bParty = IsSessionMenuOpen();
	const bool bWantsCursor = WantsCursorNow();
	bCursorWanted = bWantsCursor;

	PlayerOwner->bShowMouseCursor = bWantsCursor;
	PlayerOwner->bEnableClickEvents = bWantsCursor;
	PlayerOwner->bEnableMouseOverEvents = bWantsCursor;

	// The Esc menu is modal: keys go to it (Esc closes it), the game carries on behind.
	if (IsPauseMenuOpen())
	{
		PlayerOwner->bShowMouseCursor = true;
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(PauseMenu->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerOwner->SetInputMode(InputMode);
		return;
	}

	// The shop is modal: clicks buy things, they do not swing a sword.
	if (IsShopOpen())
	{
		PlayerOwner->bShowMouseCursor = true;
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(ShopWidget->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerOwner->SetInputMode(InputMode);
		return;
	}

	// The gear bench owns the mouse (orbit) and the keyboard (play, step).
	if (IsGearBenchOpen())
	{
		PlayerOwner->bShowMouseCursor = true;
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(GearBench->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerOwner->SetInputMode(InputMode);
		return;
	}

	// The loot box screen is modal: Space opens boxes rather than jumping.
	if (bLootScreenOpen && LootScreenInput)
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(LootScreenInput->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerOwner->SetInputMode(InputMode);
		return;
	}

	if (bWantsCursor)
	{
		// GameAndUI, as the other panels do: F2 still reaches the game to close it.
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false);
		if (bParty)
		{
			InputMode.SetWidgetToFocus(SessionMenu->TakeWidget());
		}
		PlayerOwner->SetInputMode(InputMode);
	}
	else
	{
		PlayerOwner->SetInputMode(FInputModeGameOnly());
	}
}

static void DCCPartyCommand(UWorld* World)
{
	if (!World)
	{
		return;
	}
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (PC && PC->IsLocalController())
		{
			if (ADCCHUD* Hud = Cast<ADCCHUD>(PC->GetHUD()))
			{
				Hud->ToggleSessionMenu();
			}
			return;
		}
	}
}

static FAutoConsoleCommandWithWorld GPartyCmd(
	TEXT("DCC.Party"),
	TEXT("Open or close the party menu (host, invite, join). Same as F2."),
	FConsoleCommandWithWorldDelegate::CreateStatic(&DCCPartyCommand));

// ---------------------------------------------------------------------------
// Gear bench (2026-11-13)
// ---------------------------------------------------------------------------

bool ADCCHUD::IsGearBenchOpen() const
{
	return GearBench && GearBench->IsInViewport();
}

void ADCCHUD::ToggleGearBench()
{
	if (!PlayerOwner)
	{
		return;
	}

	if (IsGearBenchOpen())
	{
		GearBench->End();
		GearBench->RemoveFromParent();
		ApplyCursorForOpenPanels();
		return;
	}

	ADCCCharacterBase* Crawler = GetOwningCrawler();
	if (!Crawler)
	{
		return;
	}
	if (!GearBench)
	{
		GearBench = CreateWidget<UDCCGearBenchWidget>(PlayerOwner, UDCCGearBenchWidget::StaticClass());
		if (!GearBench)
		{
			return;
		}
		GearBench->Hud = this;
	}

	GearBench->AddToViewport(58);
	GearBench->Begin(Crawler);
	ApplyCursorForOpenPanels();
}

static void DCCBenchCommand(UWorld* World)
{
	if (!World)
	{
		return;
	}
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (PC && PC->IsLocalController())
		{
			if (ADCCHUD* Hud = Cast<ADCCHUD>(PC->GetHUD()))
			{
				Hud->ToggleGearBench();
			}
			return;
		}
	}
}

static FAutoConsoleCommandWithWorld GBenchCmd(
	TEXT("DCC.Bench"),
	TEXT("Open or close the gear bench: nudge item grips, sockets and bones, and step through animations. Same as F3."),
	FConsoleCommandWithWorldDelegate::CreateStatic(&DCCBenchCommand));

// ---------------------------------------------------------------------------
// Shop screen (2026-11-13)
// ---------------------------------------------------------------------------

bool ADCCHUD::IsShopOpen() const
{
	return ShopWidget && ShopWidget->IsInViewport();
}

void ADCCHUD::CloseShop()
{
	if (IsShopOpen())
	{
		ShopWidget->RemoveFromParent();
		ApplyCursorForOpenPanels();
	}
}

void ADCCHUD::SyncShop(ADCCCharacterBase* Crawler)
{
	ADCCVendorNPC* Vendor = Crawler ? Cast<ADCCVendorNPC>(Crawler->GetVendorTarget()) : nullptr;
	if (!Vendor)
	{
		CloseShop();
		return;
	}
	if (IsShopOpen())
	{
		ShopWidget->TickShop();
		return;
	}
	if (!PlayerOwner)
	{
		return;
	}
	if (!ShopWidget)
	{
		ShopWidget = CreateWidget<UDCCShopWidget>(PlayerOwner, UDCCShopWidget::StaticClass());
		if (!ShopWidget)
		{
			return;
		}
		ShopWidget->Hud = this;
	}
	ShopWidget->AddToViewport(56);
	ShopWidget->Open(Vendor);
	ApplyCursorForOpenPanels();
}

// ---------------------------------------------------------------------------
// Arcade status (2026-11-13)
// ---------------------------------------------------------------------------

const ADCCArcadeArena* ADCCHUD::GetArcadeArena() const
{
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ADCCArcadeArena> It(World); It; ++It)
		{
			return *It;
		}
	}
	return nullptr;
}

void ADCCHUD::DrawClimbKit(ADCCCharacterBase* Crawler)
{
	const UDCCWalletComponent* Wallet = Crawler ? Crawler->Wallet.Get() : nullptr;
	// Hunger lives on the stamina bar now (DrawStaminaBar), eating into it from the right (2026-11-15).
	if (!Canvas || !Wallet)
	{
		return;
	}
	UFont* Font = GEngine->GetSmallFont();
	TArray<TPair<FString, FLinearColor>> Lines;
	// The grappling hook and the tools are slots on the belt now (2026-11-16, DrawHotbar); this panel keeps the rest.
	if (!Wallet->ClimbBoosts.IsEmpty())
	{
		Lines.Add({ Wallet->ClimbBoosts, FLinearColor(0.6f, 0.9f, 1.0f) });
	}
	for (const FName& Id : Wallet->CarriedArtifacts)
	{
		const DCCClimbItems::FItem* Artifact = DCCClimbItems::Find(Id);
		Lines.Add({ FString::Printf(TEXT("Carrying: %s"), Artifact ? Artifact->Name : TEXT("?")), FLinearColor(1.0f, 0.78f, 0.3f) });
	}

	float W = 0.0f, H = 0.0f;
	for (const TPair<FString, FLinearColor>& Line : Lines)
	{
		float LW = 0.0f;
		GetTextSize(Line.Key, LW, H, Font, 1.0f);
		W = FMath::Max(W, LW);
	}
	const float PanelW = W + 24.0f, PanelH = Lines.Num() * (H + 3.0f) + 14.0f;
	const float X = Canvas->SizeX - PanelW - 24.0f, Y = Canvas->SizeY - PanelH - 120.0f;
	DrawRect(FLinearColor(0.02f, 0.015f, 0.04f, 0.7f), X, Y, PanelW, PanelH);
	float LY = Y + 7.0f;
	for (const TPair<FString, FLinearColor>& Line : Lines)
	{
		DrawText(Line.Key, Line.Value, X + 12.0f, LY, Font, 1.0f);
		LY += H + 3.0f;
	}
}

void ADCCHUD::DrawLiveAudience()
{
	// The live audience (Arcade/DCCAudience, 2026-11-23): bottom right. LIVE and the viewer count, the hype bar, and
	// the last few chat lines rising above it, fading as they age.
	const ADCCGameState* State = GetWorld() ? GetWorld()->GetGameState<ADCCGameState>() : nullptr;
	if (!Canvas || !State || State->LiveViewers <= 0 || bShowMenu || IsSessionMenuOpen())
	{
		return;
	}
	UFont* Small = GEngine->GetSmallFont();
	const float W = 300.0f;
	const float X = Canvas->SizeX - W - 16.0f;
	float Y = Canvas->SizeY - 122.0f;
	const double Real = GetWorld()->GetRealTimeSeconds();
	const float Hot = FMath::Clamp(State->Hype, 0.0f, 1.0f);

	// Fame, under the badge (2026-11-23): this player's bar toward the next loot box.
	if (const ADCCCharacterBase* Me = GetOwningCrawler())
	{
		if (const UDCCWalletComponent* Wallet = Me->Wallet)
		{
			const int32 Need = DCCAudience::FameToNext(Wallet->FameLevel);
			const float Fill = FMath::Clamp(Wallet->Fame / float(FMath::Max(1, Need)), 0.0f, 1.0f);
			static const TCHAR* Names[] = { TEXT("?"), TEXT("Bronze"), TEXT("Silver"), TEXT("Gold"), TEXT("Platinum"), TEXT("Legendary"), TEXT("Celestial") };
			const uint8 Next = DCCAudience::FameReward(Wallet->FameLevel + 1);
			DrawRect(FLinearColor(0.03f, 0.02f, 0.06f, 0.78f), X, Y + 42.0f, W, 26.0f);
			DrawText(FString::Printf(TEXT("FAME %d"), Wallet->FameLevel), FLinearColor(1.0f, 0.85f, 0.4f), X + 10.0f, Y + 45.0f, Small, 0.85f);
			DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.5f), X + 70.0f, Y + 52.0f, 120.0f, 7.0f);
			DrawRect(FLinearColor(1.0f, 0.8f, 0.3f), X + 70.0f, Y + 52.0f, 120.0f * Fill, 7.0f);
			DrawText(FString::Printf(TEXT("next: %s box"), Names[FMath::Min<int32>(Next, 6)]), FLinearColor(0.85f, 0.83f, 0.92f), X + 198.0f, Y + 45.0f, Small, 0.8f);
		}
	}

	// The badge.
	DrawRect(FLinearColor(0.03f, 0.02f, 0.06f, 0.78f), X, Y, W, 40.0f);
	const float Blink = 0.6f + 0.4f * FMath::Sin(Real * 3.0);
	DrawRect(FLinearColor(1.0f, 0.15f, 0.2f, Blink), X + 10.0f, Y + 9.0f, 9.0f, 9.0f);
	DrawText(TEXT("LIVE"), FLinearColor(1.0f, 0.35f, 0.4f), X + 25.0f, Y + 4.0f, Small, 1.0f);
	const FString Count = State->LiveViewers >= 10000
		? FString::Printf(TEXT("%.1fK watching"), State->LiveViewers / 1000.0f)
		: FString::Printf(TEXT("%s watching"), *FText::AsNumber(State->LiveViewers).ToString());
	DrawText(Count, FLinearColor(0.95f, 0.93f, 1.0f), X + 72.0f, Y + 4.0f, Small, 1.0f);
	// Hype: cold blue to hot pink, with a flare at the top.
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.5f), X + 10.0f, Y + 26.0f, W - 20.0f, 7.0f);
	const FLinearColor HypeColour = FMath::Lerp(FLinearColor(0.3f, 0.6f, 1.0f), FLinearColor(1.0f, 0.3f, 0.75f), Hot);
	DrawRect(HypeColour, X + 10.0f, Y + 26.0f, (W - 20.0f) * Hot, 7.0f);
	if (Hot > 0.85f)
	{
		DrawText(TEXT("ON FIRE"), FLinearColor(1.0f, 0.75f, 0.3f, Blink), X + W - 70.0f, Y + 4.0f, Small, 0.9f);
	}

	// The chat, newest at the bottom: four lines from the last half minute when it is quiet; when the room is on fire (a boss
	// fight, 2026-12-04) up to ten, scrolling fast and gone in a few seconds, so the flood reads as a flood.
	const float Now = float(State->GetServerWorldTimeSeconds());
	const int32 MaxShown = 4 + FMath::RoundToInt(6.0f * Hot * Hot);
	const float Life = FMath::Lerp(30.0f, 9.0f, Hot * Hot);
	TArray<const FDCCChatMessage*> Shown;
	const TArray<FDCCChatMessage>& Messages = State->GetChatMessages();
	for (int32 i = Messages.Num() - 1; i >= 0 && Shown.Num() < MaxShown; --i)
	{
		// Moderated lines stay in the Chatter tab; on screen they read as blanks.
		if (Messages[i].Channel == EDCCChatChannel::Chatter && !Messages[i].bModerated && !Messages[i].SenderName.IsEmpty()
			&& Now - Messages[i].TimeSeconds < Life)
		{
			Shown.Add(&Messages[i]);
		}
	}
	for (const FDCCChatMessage* Message : Shown)
	{
		Y -= 22.0f;
		const float Age = Now - Message->TimeSeconds;
		const float A = FMath::Clamp((Life - Age) / FMath::Min(6.0f, Life * 0.4f), 0.0f, 1.0f) * 0.92f;
		const FString Handle = Message->SenderName.Left(16);
		DrawRect(FLinearColor(0.03f, 0.02f, 0.06f, 0.55f * A), X, Y - 1.0f, W, 20.0f);
		float HW = 0.0f, HH = 0.0f;
		GetTextSize(Handle + TEXT(":"), HW, HH, Small, 0.8f);
		DrawText(Handle + TEXT(":"), FLinearColor(0.6f, 0.85f, 1.0f, A), X + 6.0f, Y + 2.0f, Small, 0.8f);
		// Word by word, so ":BORANT_W:" and the other chat emotes show as their picture, not their name (2026-11-28).
		{
			TArray<FString> Words;
			Message->Text.ToString().ParseIntoArray(Words, TEXT(" "), true);
			float CX = X + 10.0f + HW;
			for (const FString& Word : Words)
			{
				if (CX > X + W - 12.0f)
				{
					break;
				}
				if (UTexture2D* Emote = DCCChatter::FindEmoteIcon(Word))
				{
					DrawTexture(Emote, CX, Y, 18.0f, 18.0f, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor(1.0f, 1.0f, 1.0f, A), BLEND_Translucent);
					CX += 21.0f;
					continue;
				}
				float WW = 0.0f, WH = 0.0f;
				GetTextSize(Word, WW, WH, Small, 0.8f);
				if (CX + WW > X + W - 6.0f)
				{
					DrawText(TEXT(".."), FLinearColor(0.95f, 0.95f, 1.0f, A), CX, Y + 2.0f, Small, 0.8f);
					break;
				}
				DrawText(Word, FLinearColor(0.95f, 0.95f, 1.0f, A), CX, Y + 2.0f, Small, 0.8f);
				CX += WW + 4.0f;
			}
		}
	}
}

void ADCCHUD::DrawRallyRing(const ADCCRover* Rover, float US)
{
	// The trick ring (2026-11-23): a target circle, and a ring closing on it. Press as they meet.
	if (!Canvas || !Rover || !GetWorld())
	{
		return;
	}
	const double Clock = Rover->RallyClock();
	const float Remain = float(Rover->RallyBeatAt - Clock);
	const float Length = FMath::Max(0.2f, Rover->RallyBeatLength);
	const float CX = Canvas->ClipX * 0.5f, CY = Canvas->ClipY * 0.42f;
	const float Target = 46.0f * US;
	auto Ring = [this, CX, CY](float R, float Thick, const FLinearColor& C)
	{
		const int32 Steps = 48;
		for (int32 i = 0; i < Steps; ++i)
		{
			const float A0 = 2.0f * PI * i / Steps, A1 = 2.0f * PI * (i + 1) / Steps;
			DrawLine(CX + FMath::Cos(A0) * R, CY + FMath::Sin(A0) * R, CX + FMath::Cos(A1) * R, CY + FMath::Sin(A1) * R, C, Thick);
		}
	};
	// The window: a soft band round the target, bright gold at its heart.
	Ring(Target, 10.0f * US, FLinearColor(1.0f, 0.82f, 0.3f, 0.25f));
	Ring(Target, 3.0f * US, FLinearColor(1.0f, 0.9f, 0.45f, 0.95f));
	if (Remain > -0.2f && Remain <= Length + 0.05f)
	{
		const float R = Target + FMath::Max(0.0f, Remain / Length) * 150.0f * US;
		const bool bInWindow = FMath::Abs(Remain) <= 0.17f;
		Ring(R, 4.0f * US, bInWindow ? FLinearColor(0.45f, 1.0f, 0.55f) : FLinearColor(1.0f, 1.0f, 1.0f, 0.85f));
	}
	// The next trick, in the middle.
	const int32 Rung = FMath::Min(Rover->RallyTrickChain, 6);
	const FString Next = FString(ADCCRover::RallyRungName(uint8(Rung + 1))).ToUpper();
	UFont* Small = GEngine->GetSmallFont();
	float NW = 0.0f, NH = 0.0f;
	GetTextSize(Next, NW, NH, Small, 1.0f * US);
	DrawText(Next, FLinearColor(1.0f, 0.95f, 0.8f), CX - NW * 0.5f, CY - NH * 0.5f - 6.0f * US, Small, 1.0f * US);
	const FString Worth = FString::Printf(TEXT("+%d"), ADCCRover::RallyRungPoints(Rung));
	GetTextSize(Worth, NW, NH, Small, 0.9f * US);
	DrawText(Worth, FLinearColor(0.55f, 1.0f, 0.65f), CX - NW * 0.5f, CY + 6.0f * US, Small, 0.9f * US);
	// The call, flashing for a moment after each press.
	const double Real = GetWorld()->GetRealTimeSeconds();
	if (Rover->RallyJudgeSerial != RallyJudgeSeen)
	{
		RallyJudgeSeen = Rover->RallyJudgeSerial;
		RallyJudgeAt = Real;
	}
	const float Age = float(Real - RallyJudgeAt);
	if (Rover->RallyJudge != 0 && Age < 0.8f)
	{
		const FString Call = Rover->RallyJudge == 2 ? TEXT("PERFECT!") : Rover->RallyJudge == 1 ? TEXT("NICE") : TEXT("MISS");
		const FLinearColor C = Rover->RallyJudge == 2 ? FLinearColor(1.0f, 0.85f, 0.25f) : Rover->RallyJudge == 1 ? FLinearColor(0.5f, 1.0f, 0.6f) : FLinearColor(1.0f, 0.35f, 0.3f);
		UFont* Big = GEngine->GetLargeFont();
		const float Pop = 1.0f + 0.4f * FMath::Max(0.0f, 0.15f - Age) / 0.15f;
		float CW = 0.0f, CH = 0.0f;
		GetTextSize(Call, CW, CH, Big, 1.6f * US * Pop);
		DrawText(Call, FLinearColor(C.R, C.G, C.B, FMath::Clamp((0.8f - Age) / 0.3f, 0.0f, 1.0f)), CX - CW * 0.5f, CY - Target - CH - 18.0f * US, Big, 1.6f * US * Pop);
	}
}

void ADCCHUD::DrawRallyKit(const ADCCRover* Rover)
{
	const ADCCArcadeKart* Kart = Cast<ADCCArcadeKart>(GetArcadeArena());
	const float Scale = Canvas ? Canvas->ClipY / 1080.0f : 1.0f;
	UFont* Medium = GEngine ? GEngine->GetMediumFont() : nullptr;
	const float T = GetWorld() ? float(GetWorld()->GetTimeSeconds()) : 0.0f;
	// Marks in the world (2026-11-14 polish): each one carries the same number and colour as its row on THE BOARD.
	// On screen: a pulsing diamond with a numbered tag. Off screen: a solid chevron on the edge with the number and
	// distance only, so several off-screen marks no longer pile their names on top of each other.
	const float US = Canvas ? FMath::Clamp(Canvas->SizeY / 1080.0f, 0.6f, 2.0f) : 1.0f;
	UFont* SmallF = GEngine ? GEngine->GetSmallFont() : nullptr;
	auto Chevron = [this](const FVector2D& At, const FVector2D& Dir, float Size, const FLinearColor& C)
	{
		const FVector2D Side(-Dir.Y, Dir.X);
		const FVector2D Tip = At + Dir * Size, L = At - Dir * Size * 0.4f + Side * Size * 0.8f, R = At - Dir * Size * 0.4f - Side * Size * 0.8f;
		FCanvasTriangleItem Tri(Tip, L, R, GWhiteTexture);
		Tri.SetColor(C);
		Tri.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Tri);
	};
	auto NumberTile = [this, SmallF, US](float X, float Y, int32 Number, const FLinearColor& C)
	{
		const float T = 22.0f * US;
		DrawRect(FLinearColor(0.03f, 0.015f, 0.05f, 0.85f), X, Y, T, T);
		DrawRect(FLinearColor(C.R, C.G, C.B, 0.35f), X, Y, T, T);
		DrawRect(C, X, Y + T - 2.0f * US, T, 2.0f * US);
		const FString N = Number > 0 ? FString::FromInt(Number) : FString(TEXT("?"));
		float W = 0.0f, H = 0.0f;
		RallyTextSize(N, W, H, SmallF, 1.3f * US);
		RallyText(N, FLinearColor::White, X + (T - W) * 0.5f, Y + (T - H) * 0.5f, SmallF, 1.3f * US);
		return T;
	};
	auto Place = [this](const FVector& World, FVector2D& OutP, FVector2D& OutDir)
	{
		const FVector Screen = Canvas->Project(World);
		const float CX = Canvas->ClipX * 0.5f, CY = Canvas->ClipY * 0.5f;
		const float M = 70.0f;
		const bool bOn = Screen.Z > 0.0f && Screen.X > M && Screen.X < Canvas->ClipX - M && Screen.Y > M && Screen.Y < Canvas->ClipY - M;
		OutP = FVector2D(Screen.X, Screen.Y);
		if (bOn)
		{
			return true;
		}
		FVector2D D(Screen.X - CX, Screen.Y - CY);
		if (Screen.Z <= 0.0f) { D = -D; }
		D.Normalize();
		const float K = FMath::Min((CX - M) / FMath::Max(0.001f, FMath::Abs(D.X)), (CY - M) / FMath::Max(0.001f, FMath::Abs(D.Y)));
		OutP = FVector2D(CX, CY) + D * K;
		OutDir = D;
		return false;
	};
	(void)Scale;
	(void)Medium;

	if (Canvas && Kart && Rover && Kart->IsShiftOn() && !Kart->bRoundOver)
	{
		TArray<FBox2D> PlacedTags;
		for (TActorIterator<ADCCRover> It(GetWorld()); It; ++It)
		{
			if (It->RallyDuty != 1)
			{
				continue;
			}
			int32 Number = 0;
			for (int32 b = 0; b < Kart->Board.Num(); ++b)
			{
				if (Kart->Board[b].Plate == It->RallyPlate) { Number = b + 1; break; }
			}
			if (Number > 0 && Kart->Board[Number - 1].State == 6)
			{
				continue; // already on somebody's bumper: no marker over the tow
			}
			FLinearColor C = ADCCArcadeKart::MarkColour(It->RallyPlate);
			const float Metres = FVector::Dist(It->GetActorLocation(), Rover->GetActorLocation()) / 100.0f;
			FVector2D P, Dir;
			if (Place(It->GetActorLocation() + FVector(0, 0, 220), P, Dir))
			{
				const float Pulse = 0.5f + 0.5f * FMath::Sin(T * 5.0f);
				const float R = (14.0f + 5.0f * Pulse) * US;
				const FLinearColor Ring(C.R, C.G, C.B, 0.95f);
				DrawLine(P.X, P.Y - R, P.X + R, P.Y, Ring, 2.5f * US);
				DrawLine(P.X + R, P.Y, P.X, P.Y + R, Ring, 2.5f * US);
				DrawLine(P.X, P.Y + R, P.X - R, P.Y, Ring, 2.5f * US);
				DrawLine(P.X - R, P.Y, P.X, P.Y - R, Ring, 2.5f * US);
				const float TX = P.X + 26.0f * US;
				float TY = P.Y - 11.0f * US;
				// Two marks near each other on screen (often, at the horizon): push the later tag down until it is clear.
				const float TagW = 240.0f * US, TagH = 25.0f * US;
				for (int32 Guard = 0; Guard < 6; ++Guard)
				{
					const FBox2D Mine(FVector2D(TX, TY), FVector2D(TX + TagW, TY + TagH));
					const FBox2D* Hit = PlacedTags.FindByPredicate([&Mine](const FBox2D& B) { return B.Intersect(Mine); });
					if (!Hit) { break; }
					TY = Hit->Max.Y + 2.0f * US;
				}
				PlacedTags.Add(FBox2D(FVector2D(TX, TY), FVector2D(TX + TagW, TY + TagH)));
				const float TileW = NumberTile(TX, TY, Number, C);
				RallyPill(TX + TileW + 3.0f * US, TY + 1.0f * US, FString::Printf(TEXT("%s  %.0f m"), *It->RallyPlate, Metres), C, US);
			}
			else
			{
				Chevron(P, Dir, 16.0f * US, FLinearColor(C.R, C.G, C.B, 0.95f));
				const FVector2D Back = P - Dir * 34.0f * US;
				const float Tile = NumberTile(Back.X - 11.0f * US, Back.Y - 11.0f * US, Number, C);
				const FString D = FString::Printf(TEXT("%.0fm"), Metres);
				float DW = 0.0f, DH = 0.0f;
				RallyTextSize(D, DW, DH, SmallF, 1.0f * US);
				RallyText(D, FLinearColor(1, 1, 1, 0.9f), Back.X - DW * 0.5f, Back.Y + Tile * 0.5f + 2.0f * US, SmallF, 1.0f * US);
			}
		}
	}

	// Low fuel: a green chevron to the nearest station (the stations also light up, FDCCRallyAmbience).
	if (Canvas && Kart && Rover && Rover->RallyFuel >= 0.0f && Rover->RallyFuel < 35.0f)
	{
		FVector Best = FVector::ZeroVector;
		float BestD = TNumericLimits<float>::Max();
		for (int32 g = 0; g < 2; ++g)
		{
			const FVector2D Off = ADCCArcadeKart::GasOffset(g);
			const FVector At = Kart->GetActorLocation() + FVector(Off.X, Off.Y, 300.0f);
			const float D = FVector::Dist(At, Rover->GetActorLocation());
			if (D < BestD) { BestD = D; Best = At; }
		}
		const FLinearColor Green(0.3f, 1.0f, 0.45f, 0.55f + 0.45f * FMath::Abs(FMath::Sin(T * 4.0f)));
		FVector2D P, Dir;
		const bool bOn = Place(Best, P, Dir);
		if (!bOn)
		{
			Chevron(P, Dir, 16.0f * US, Green);
			P -= Dir * 40.0f * US;
		}
		const FString Label = FString::Printf(TEXT("GAS  %.0f m"), BestD / 100.0f);
		float LW = 0.0f, LH = 0.0f;
		RallyTextSize(Label, LW, LH, SmallF, 1.05f * US);
		RallyPill(P.X - LW * 0.5f - 7.0f * US, P.Y - LH * 0.5f, Label, Green, US);
	}

	// While a car is on the line: one clear card, the key and what it does (2026-11-13, restyled 2026-11-14).
	if (Canvas && Rover && Rover->RallyTow)
	{
		const bool bPays = Rover->bRallyTowDocked && Rover->bRallyInYard && Rover->RallyTrick == 0;
		const bool bStruggle = Rover->RallyTrick == 1;
		const bool bFlip = Rover->RallyTrick == 2;
		const FString Main = bStruggle ? TEXT("HOLD STEADY")
			: bFlip ? (Rover->bRallyInYard ? TEXT("DROP IT") : TEXT("STYLE RUN"))
			: bPays ? TEXT("DROP IT")
			: Rover->bRallyTowDocked ? TEXT("LIFT IT")
			: TEXT("MAGNET LOCKED");
		FString Sub;
		if (bStruggle)
		{
			Sub = TEXT("A and D. Let it settle onto the hitch.");
		}
		else if (bFlip)
		{
			const int32 Style = Rover->RallyTrickScore;
			Sub = Rover->bRallyInYard
				? FString::Printf(TEXT("Style %d pays x%.2f. Q drops it."), Style, ADCCRover::RallyStyleMultiplier(Style))
				: FString::Printf(TEXT("SPACE as the ring closes. Style %d = x%.2f at the yard."), Style, ADCCRover::RallyStyleMultiplier(Style));
		}
		else if (bPays)
		{
			Sub = TEXT("In the yard - it pays.");
		}
		else if (Rover->bRallyTowDocked)
		{
			Sub = TEXT("Q lifts it overhead for tricks. The truck drives itself to the yard.");
		}
		else
		{
			Sub = TEXT("Q cuts it loose. No pay outside the yard.");
		}
		const FLinearColor Accent = bPays ? FLinearColor(0.45f, 1.0f, 0.6f) : FLinearColor(1.0f, 0.78f, 0.32f);
		UFont* Big = GEngine->GetLargeFont();
		float MW = 0.0f, MH = 0.0f, SW = 0.0f, SH = 0.0f;
		RallyTextSize(Main, MW, MH, Big, 1.7f * US);
		RallyTextSize(Sub, SW, SH, SmallF, 1.1f * US);
		const bool bShowQ = (bPays || Rover->bRallyTowDocked) && !bStruggle;
		const float KeyW = bShowQ ? 40.0f * US : 0.0f;
		const float W = FMath::Max(MW + KeyW, SW) + 40.0f * US;
		const float H = MH + SH + 24.0f * US;
		const float X = (Canvas->ClipX - W) * 0.5f, Y = Canvas->ClipY * 0.64f;
		RallyPanel(X, Y, W, H, Accent);
		float MX = X + (W - MW - KeyW) * 0.5f;
		if (bShowQ)
		{
			MX += RallyKey(MX, Y + 10.0f * US + (MH - 26.0f * US) * 0.5f, TEXT("Q"), US) + 10.0f * US;
		}
		RallyText(Main, Accent, MX, Y + 8.0f * US, Big, 1.7f * US);
		RallyText(Sub, FLinearColor(0.85f, 0.83f, 0.92f), X + (W - SW) * 0.5f, Y + 12.0f * US + MH, SmallF, 1.1f * US);
		if (bFlip && Rover->RallyBeatAt > 0.0 && !Rover->bRallyInYard)
		{
			DrawRallyRing(Rover, US);
		}
	}
	// The kit text that used to sit here is the YOUR TRUCK panel now (DrawRallyTruck, 2026-11-14).
	if (Canvas)
	{
		return;
	}
	UFont* Font = GEngine->GetSmallFont();
	TArray<TPair<FString, FLinearColor>> Lines;
	if (const FString Radio = Rover->GetRadioLine(); !Radio.IsEmpty())
	{
		Lines.Add({ Radio, FLinearColor(1.0f, 0.55f, 0.85f) });
	}
	if (!Rover->RallyTools.IsEmpty())
	{
		const int32 i = FMath::Clamp(Rover->RallyToolIndex, 0, Rover->RallyTools.Num() - 1);
		const DCCRallyItems::FItem* Tool = DCCRallyItems::Find(Rover->RallyTools[i]);
		Lines.Add({ FString::Printf(TEXT("[Q] %s"), Tool ? Tool->Name : TEXT("?")), FLinearColor(1.0f, 0.86f, 0.55f) });
		if (Rover->RallyTools.Num() > 1)
		{
			TArray<FString> Others;
			for (int32 k = 1; k < Rover->RallyTools.Num(); ++k)
			{
				const DCCRallyItems::FItem* Other = DCCRallyItems::Find(Rover->RallyTools[(i + k) % Rover->RallyTools.Num()]);
				Others.Add(Other ? Other->Name : TEXT("?"));
			}
			Lines.Add({ FString::Printf(TEXT("[F] next: %s"), *FString::Join(Others, TEXT(", "))), DimColour });
		}
	}
	if (!Rover->RallyStatus.IsEmpty())
	{
		Lines.Add({ Rover->RallyStatus, FLinearColor(0.55f, 0.85f, 1.0f) });
	}
	for (const FName& Id : Rover->RallyCargo)
	{
		const DCCRallyItems::FItem* Seized = DCCRallyItems::Find(Id);
		Lines.Add({ FString::Printf(TEXT("Carrying: %s"), Seized ? Seized->Name : TEXT("?")), FLinearColor(1.0f, 0.78f, 0.3f) });
	}

	float W = 0.0f, H = 0.0f;
	for (const TPair<FString, FLinearColor>& Line : Lines)
	{
		float LW = 0.0f;
		GetTextSize(Line.Key, LW, H, Font, 1.0f);
		W = FMath::Max(W, LW);
	}
	const float PanelW = W + 24.0f, PanelH = Lines.Num() * (H + 3.0f) + 14.0f;
	const float X = Canvas->SizeX - PanelW - 24.0f, Y = Canvas->SizeY - PanelH - 120.0f;
	DrawRect(FLinearColor(0.04f, 0.02f, 0.015f, 0.72f), X, Y, PanelW, PanelH);
	float LY = Y + 7.0f;
	for (const TPair<FString, FLinearColor>& Line : Lines)
	{
		DrawText(Line.Key, Line.Value, X + 12.0f, LY, Font, 1.0f);
		LY += H + 3.0f;
	}
}

void ADCCHUD::DrawRepoMinimap(const ADCCRover* Self)
{
	FCanvasOnly CanvasOnly(this); // triangles / additive pictures / render targets: see UI/DCCHudPaint.h
	// The city map (2026-11-14 polish): dark city blocks between neon streets, the yard in green, gas stations,
	// the marks as diamonds in their board colour and number, rival crews in red, angry owners as red dots,
	// and you as an arrow that points the way the truck faces. A legend inside the panel.
	const ADCCArcadeKart* Kart = Cast<ADCCArcadeKart>(GetArcadeArena());
	if (!Canvas || !Kart || !GetWorld())
	{
		return;
	}
	const float US = FMath::Clamp(Canvas->SizeY / 1080.0f, 0.6f, 2.0f);
	UFont* Small = GEngine->GetSmallFont();
	const FLinearColor Pink(1.0f, 0.32f, 0.82f), Cyan(0.3f, 0.9f, 1.0f), Green(0.4f, 1.0f, 0.55f), Red(1.0f, 0.3f, 0.3f);
	const FLinearColor Dim(0.66f, 0.62f, 0.76f);

	const float MS = 236.0f * US;                // the square map
	const float Head = 38.0f * US, Foot = 30.0f * US, Pad = 10.0f * US;
	const float W = MS + Pad * 2.0f, H = Head + MS + Foot;
	const float X = 24.0f, Y = Canvas->SizeY - H - 24.0f;
	RallyPanel(X, Y, W, H, Pink);
	RallyText(TEXT("CITY"), Pink, X + 14.0f * US, Y + 8.0f * US, GEngine->GetLargeFont(), 1.5f * US);
	const float MX = X + Pad, MY = Y + Head;
	DrawRect(FLinearColor(0.012f, 0.006f, 0.025f, 0.9f), MX, MY, MS, MS);

	const FVector O = Kart->GetActorLocation();
	const float Half = ADCCArcadeKart::MapHalf;
	auto ToMap = [&](float Wx, float Wy)
	{
		const float U = (Wx - O.X) / (Half * 2.0f) + 0.5f;
		const float V = (Wy - O.Y) / (Half * 2.0f) + 0.5f;
		return FVector2D(MX + FMath::Clamp(U, 0.0f, 1.0f) * MS, MY + (1.0f - FMath::Clamp(V, 0.0f, 1.0f)) * MS);
	};
	const float Sp = ADCCArcadeKart::StreetSpacing;
	const int32 R = ADCCArcadeKart::StreetRadius;

	// Blocks, then the streets between them.
	const float Inset = 2600.0f;
	for (int32 Ix = -R; Ix < R; ++Ix)
	{
		for (int32 Iy = -R; Iy < R; ++Iy)
		{
			const bool bYard = Ix == -R && Iy == -R;
			const FVector2D A = ToMap(O.X + Ix * Sp + Inset * 0.5f, O.Y + (Iy + 1) * Sp - Inset * 0.5f);
			const FVector2D B = ToMap(O.X + (Ix + 1) * Sp - Inset * 0.5f, O.Y + Iy * Sp + Inset * 0.5f);
			DrawRect(bYard ? FLinearColor(0.1f, 0.35f, 0.18f, 0.75f) : FLinearColor(0.16f, 0.08f, 0.24f, 0.9f), A.X, A.Y, B.X - A.X, B.Y - A.Y);
			if (bYard)
			{
				float TW = 0.0f, TH = 0.0f;
				RallyTextSize(TEXT("YARD"), TW, TH, Small, 0.9f * US);
				RallyText(TEXT("YARD"), Green, (A.X + B.X - TW) * 0.5f, (A.Y + B.Y - TH) * 0.5f, Small, 0.9f * US, false);
			}
		}
	}
	const float Span = R * Sp;
	for (int32 i = -R; i <= R; ++i)
	{
		const FLinearColor Line = (i % 2 == 0) ? FLinearColor(Pink.R, Pink.G, Pink.B, 0.45f) : FLinearColor(Cyan.R, Cyan.G, Cyan.B, 0.45f);
		const FVector2D A = ToMap(O.X - Span, O.Y + i * Sp), B = ToMap(O.X + Span, O.Y + i * Sp);
		DrawRect(Line, FMath::Min(A.X, B.X), A.Y - 0.5f * US, FMath::Abs(B.X - A.X), 1.0f * US);
		const FVector2D C = ToMap(O.X + i * Sp, O.Y - Span), D = ToMap(O.X + i * Sp, O.Y + Span);
		DrawRect(Line, C.X - 0.5f * US, FMath::Min(C.Y, D.Y), 1.0f * US, FMath::Abs(D.Y - C.Y));
	}

	auto Square = [&](const FVector2D& P, float Size, const FLinearColor& C)
	{
		DrawRect(C, P.X - Size * 0.5f, P.Y - Size * 0.5f, Size, Size);
	};
	auto Diamond = [&](const FVector2D& P, float Size, const FLinearColor& C)
	{
		for (float k = 0.0f; k <= Size; k += 1.0f)
		{
			const float Wd = (Size - k) * 2.0f;
			DrawRect(C, P.X - Wd * 0.5f, P.Y - k, Wd, 1.0f);
			DrawRect(C, P.X - Wd * 0.5f, P.Y + k, Wd, 1.0f);
		}
	};

	// Gas stations.
	for (int32 g = 0; g < 2; ++g)
	{
		const FVector2D Off = ADCCArcadeKart::GasOffset(g);
		const FVector2D P = ToMap(O.X + Off.X, O.Y + Off.Y);
		Square(P, 13.0f * US, FLinearColor(0.05f, 0.25f, 0.1f, 1.0f));
		Square(P, 11.0f * US, Green * 0.8f);
		float TW = 0.0f, TH = 0.0f;
		RallyTextSize(TEXT("G"), TW, TH, Small, 0.85f * US);
		RallyText(TEXT("G"), FLinearColor(0.02f, 0.1f, 0.04f), P.X - TW * 0.5f, P.Y - TH * 0.5f, Small, 0.85f * US, false);
	}

	// Traffic first (under everything), then crews, marks, owners and other players.
	for (TActorIterator<ADCCRover> It(GetWorld()); It; ++It)
	{
		const FVector2D P = ToMap(It->GetActorLocation().X, It->GetActorLocation().Y);
		if (It->RallyDuty == 2 || It->RallyDuty == 4)
		{
			Square(P, 2.5f * US, FLinearColor(0.6f, 0.55f, 0.7f, 0.45f));
		}
	}
	for (TActorIterator<ADCCRover> It(GetWorld()); It; ++It)
	{
		const FVector2D P = ToMap(It->GetActorLocation().X, It->GetActorLocation().Y);
		if (It->RallyDuty == 3)
		{
			Square(P, 7.0f * US, FLinearColor(0.2f, 0.0f, 0.0f, 1.0f));
			Square(P, 5.0f * US, Red);
		}
		else if (It->RallyDuty == 1)
		{
			int32 Number = 0;
			for (int32 b = 0; b < Kart->Board.Num(); ++b)
			{
				if (Kart->Board[b].Plate == It->RallyPlate) { Number = b + 1; break; }
			}
			const FLinearColor C = ADCCArcadeKart::MarkColour(It->RallyPlate);
			Diamond(P, 6.0f * US, FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
			Diamond(P, 5.0f * US, C);
			if (Number > 0)
			{
				RallyText(FString::FromInt(Number), FLinearColor::White, P.X + 6.0f * US, P.Y - 9.0f * US, Small, 0.85f * US);
			}
		}
		else if (It->RallyDuty == 0 && *It != Self && It->IsOccupied())
		{
			Square(P, 7.0f * US, Cyan);
		}
	}
	for (TActorIterator<ADCCRallyThug> It(GetWorld()); It; ++It)
	{
		if (It->Mood != ADCCRallyThug::Down)
		{
			Square(ToMap(It->GetActorLocation().X, It->GetActorLocation().Y), 4.0f * US, Red);
		}
	}
	if (Self)
	{
		const FVector2D P = ToMap(Self->GetActorLocation().X, Self->GetActorLocation().Y);
		const float Yaw = Self->GetActorRotation().Yaw;
		Square(P, 12.0f * US, FLinearColor(1.0f, 1.0f, 1.0f, 0.12f));
		RallyArrow(P.X, P.Y, 6.5f * US, 90.0f - Yaw, FLinearColor::White);
	}

	// Legend, in one row along the bottom of the panel.
	float LX = X + 12.0f * US;
	const float LY = Y + Head + MS + 8.0f * US;
	auto Key = [&](const FLinearColor& C, const TCHAR* Label, bool bDiamond)
	{
		const FVector2D P(LX + 5.0f * US, LY + 7.0f * US);
		if (bDiamond) { Diamond(P, 5.0f * US, C); } else { Square(P, 8.0f * US, C); }
		float TW = 0.0f, TH = 0.0f;
		RallyTextSize(Label, TW, TH, Small, 0.95f * US);
		RallyText(Label, Dim, LX + 14.0f * US, LY, Small, 0.95f * US, false);
		LX += 14.0f * US + TW + 12.0f * US;
	};
	Key(FLinearColor(1.0f, 0.75f, 0.3f), TEXT("mark"), true);
	Key(Red, TEXT("danger"), false);
	Key(Green, TEXT("gas"), false);
	Key(Cyan, TEXT("crew"), false);
}

void ADCCHUD::DrawHookReticle(const ADCCRover* Rover)
{
	if (!Canvas || !Rover || !Rover->bHookAim)
	{
		return;
	}
	const float CX = Canvas->SizeX * 0.5f;
	const float CY = Canvas->SizeY * 0.5f;
	const float T = GetWorld() ? static_cast<float>(GetWorld()->GetTimeSeconds()) : 0.0f;
	auto Ring = [this](float X, float Y, float Radius, const FLinearColor& C, float Thick)
	{
		const int32 Segments = 32;
		for (int32 i = 0; i < Segments; ++i)
		{
			const float A0 = 2.0f * PI * i / Segments, A1 = 2.0f * PI * (i + 1) / Segments;
			DrawLine(X + FMath::Cos(A0) * Radius, Y + FMath::Sin(A0) * Radius, X + FMath::Cos(A1) * Radius, Y + FMath::Sin(A1) * Radius, C, Thick);
		}
	};

	// The lock (2026-11-13: "a pulsing target indicator"): a marked car within a few degrees of the aim
	// and in range gets a pulsing ring, its plate and distance; Q now fires straight at it.
	FVector LockDir;
	if (const ADCCRover* Locked = Rover->FindHookLock(LockDir))
	{
		const FVector Screen = Canvas->Project(Locked->GetActorLocation() + FVector(0, 0, 60));
		if (Screen.Z > 0.0f)
		{
			const float Pulse = 0.5f + 0.5f * FMath::Sin(T * 7.0f);
			FLinearColor Lock = ADCCArcadeKart::MarkColour(Locked->RallyPlate);
			Lock.A = 0.95f;
			Ring(Screen.X, Screen.Y, 38.0f + 10.0f * Pulse, Lock, 3.0f);
			Ring(Screen.X, Screen.Y, 22.0f, FLinearColor(0.35f, 1.0f, 0.55f, 0.35f + 0.5f * Pulse), 2.0f);
			for (int32 k = 0; k < 4; ++k) // corner ticks closing in
			{
				const float A = PI * 0.25f + k * PI * 0.5f;
				const float R0 = 54.0f + 8.0f * (1.0f - Pulse), R1 = R0 + 14.0f;
				DrawLine(Screen.X + FMath::Cos(A) * R0, Screen.Y + FMath::Sin(A) * R0, Screen.X + FMath::Cos(A) * R1, Screen.Y + FMath::Sin(A) * R1, Lock, 3.0f);
			}
			const float Metres = FVector::Dist(Locked->GetActorLocation(), Rover->GetActorLocation()) / 100.0f;
			RallyPill(Screen.X + 66.0f, Screen.Y - 12.0f, FString::Printf(TEXT("LOCKED  %s  %.0f m   -   Q  HOOK"), *Locked->RallyPlate, Metres), Lock,
				FMath::Clamp(Canvas->SizeY / 1080.0f, 0.6f, 2.0f) * 1.15f);
			DrawLine(CX, CY, Screen.X, Screen.Y, FLinearColor(0.35f, 1.0f, 0.55f, 0.25f), 1.0f);
		}
	}
	const FLinearColor Colour(1.0f, 0.78f, 0.38f, 0.95f);
	Ring(CX, CY, 26.0f, FLinearColor(1.0f, 0.78f, 0.38f, 0.35f), 1.5f);
	DrawRect(Colour, CX - 16.0f, CY - 1.0f, 8.0f, 2.0f);
	DrawRect(Colour, CX + 8.0f, CY - 1.0f, 8.0f, 2.0f);
	DrawRect(Colour, CX - 1.0f, CY - 16.0f, 2.0f, 8.0f);
	DrawRect(Colour, CX - 1.0f, CY + 8.0f, 2.0f, 8.0f);
	DrawRect(Colour, CX - 1.5f, CY - 1.5f, 3.0f, 3.0f);
	DrawText(TEXT("HOOK"), Colour, CX + 18.0f, CY - 20.0f, GEngine->GetSmallFont(), 1.0f);
}

void ADCCHUD::DrawNPCSubtitle()
{
	const APawn* Pawn = PlayerOwner ? PlayerOwner->GetPawn() : nullptr;
	if (!Canvas || !Pawn || !GetWorld())
	{
		return;
	}
	// A broadcast (Hiss on PRIMETIME) wins over whoever is nearby.
	FString SpeakerKey, Name, LineText;
	FLinearColor SpeakerColour = FLinearColor(0.95f, 0.9f, 0.7f);
	if (GetWorld()->GetRealTimeSeconds() < BroadcastUntil && !BroadcastText.IsEmpty())
	{
		SpeakerKey = Name = BroadcastSpeaker;
		LineText = BroadcastText;
	}
	else
	{
		const ADCCDialogueNPC* Speaker = nullptr;
		float Best = 1500.0f * 1500.0f;
		for (TActorIterator<ADCCDialogueNPC> It(GetWorld()); It; ++It)
		{
			const float D = FVector::DistSquared(It->GetActorLocation(), Pawn->GetActorLocation());
			if (!It->GetCurrentLine().IsEmpty() && D < Best)
			{
				Best = D;
				Speaker = *It;
			}
		}
		if (!Speaker)
		{
			return;
		}
		SpeakerKey = Speaker->SpeakerId.ToString() + TEXT(" ") + Speaker->DisplayName.ToString();
		Name = Speaker->DisplayName.IsEmpty() ? Speaker->SpeakerId.ToString() : Speaker->DisplayName.ToString();
		LineText = Speaker->GetCurrentLine().ToString();
		SpeakerColour = Speaker->SpeechColour;
	}

	// Who is talking decides the box (2026-11-23, Zoe: "specific color boxes or design style based on who's speaking"):
	// a name tab in their colour over the line, their own box and edge, and for Hiss a TV lower third (UI/DCCLook.h).
	const DCCLook::FVoice Voice = DCCLook::VoiceFor(SpeakerKey, SpeakerColour);
	UFont* Font = GEngine->GetMediumFont();
	const float TextScale = 1.15f;
	TArray<FString> Words;
	LineText.ParseIntoArrayWS(Words);
	TArray<FString> Rows;
	FString Row;
	const float MaxW = FMath::Min(900.0f, Canvas->SizeX * 0.6f);
	for (const FString& Word : Words)
	{
		const FString Try = Row.IsEmpty() ? Word : Row + TEXT(" ") + Word;
		float W = 0.0f, H = 0.0f;
		GetTextSize(Try, W, H, Font, TextScale);
		if (W > MaxW && !Row.IsEmpty())
		{
			Rows.Add(Row);
			Row = Word;
		}
		else
		{
			Row = Try;
		}
	}
	Rows.Add(Row);

	float LineW = 0.0f, LineH = 0.0f;
	for (const FString& R : Rows)
	{
		float W = 0.0f;
		GetTextSize(R, W, LineH, Font, TextScale);
		LineW = FMath::Max(LineW, W);
	}
	float NameW = 0.0f, NameH = 0.0f, TagW = 0.0f, TagH = 0.0f;
	const FString NameUpper = Name.ToUpper();
	GetTextSize(NameUpper, NameW, NameH, GEngine->GetLargeFont(), 1.0f);
	const FString Tag = Voice.Tag;
	if (!Tag.IsEmpty())
	{
		GetTextSize(Tag, TagW, TagH, GEngine->GetSmallFont(), 1.0f);
	}
	const float Pad = 18.0f;
	const float BoxW = FMath::Max(LineW, NameW + TagW + 40.0f) + Pad * 2.0f;
	const float BoxH = Rows.Num() * (LineH + 3.0f) + Pad * 1.4f;
	const float TabH = NameH + 10.0f;

	if (Voice.bLowerThird)
	{
		// A lower third: a full-colour name bar over a black strip, hard edges, an accent stripe down the left.
		const float X = Canvas->SizeX * 0.5f - BoxW * 0.5f;
		const float Y = Canvas->SizeY - 160.0f - BoxH;
		DrawRect(Voice.Edge, X, Y - TabH, NameW + 28.0f, TabH);
		DrawText(NameUpper, FLinearColor(0.03f, 0.03f, 0.03f), X + 14.0f, Y - TabH + 5.0f, GEngine->GetLargeFont(), 1.0f);
		if (!Tag.IsEmpty())
		{
			// A blinking red dot before ON AIR.
			const bool bOn = FMath::Fmod(GetWorld()->GetTimeSeconds(), 1.2f) < 0.8f;
			const float TX = X + NameW + 40.0f;
			DrawRect(FLinearColor(0.85f, 0.08f, 0.08f, 0.95f), TX - 6.0f, Y - TabH + 4.0f, TagW + 30.0f, TabH - 8.0f);
			DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, bOn ? 1.0f : 0.25f), TX + 2.0f, Y - TabH * 0.5f - 3.0f, 6.0f, 6.0f);
			DrawText(Tag, FLinearColor::White, TX + 14.0f, Y - TabH * 0.5f - TagH * 0.5f, GEngine->GetSmallFont(), 1.0f);
		}
		DrawStyledRect(Voice.Box, X, Y, BoxW, BoxH, 0.0f, FLinearColor::Transparent); // hard edged, whatever the look
		DrawRect(Voice.Edge, X, Y, 5.0f, BoxH);
		float TY = Y + Pad * 0.7f;
		for (const FString& R : Rows)
		{
			DrawText(R, Voice.Text, X + Pad + 6.0f, TY, Font, TextScale);
			TY += LineH + 3.0f;
		}
		return;
	}

	// A box in the speaker's colours, with their name on a tab above its left edge.
	const float X = (Canvas->SizeX - BoxW) * 0.5f;
	const float Y = Canvas->SizeY - 160.0f - BoxH;
	DrawStyledRect(Voice.Box, X, Y, BoxW, BoxH, DCCLook::Get().Radius + 4.0f, FLinearColor(Voice.Edge.R, Voice.Edge.G, Voice.Edge.B, 0.55f));
	DrawRect(FLinearColor(Voice.Edge.R, Voice.Edge.G, Voice.Edge.B, 0.9f), X + 10.0f, Y + BoxH - 3.0f, BoxW - 20.0f, 3.0f);
	DrawRect(FLinearColor(Voice.Edge.R * 0.25f, Voice.Edge.G * 0.25f, Voice.Edge.B * 0.25f, 0.95f), X + 14.0f, Y - TabH + 4.0f, NameW + TagW + (Tag.IsEmpty() ? 24.0f : 44.0f), TabH);
	DrawText(NameUpper, Voice.Name, X + 26.0f, Y - TabH + 8.0f, GEngine->GetLargeFont(), 1.0f);
	if (!Tag.IsEmpty())
	{
		DrawText(Tag, FLinearColor(Voice.Edge.R, Voice.Edge.G, Voice.Edge.B, 0.8f), X + 26.0f + NameW + 16.0f, Y - TabH + 8.0f + (NameH - TagH) * 0.6f,
			GEngine->GetSmallFont(), 1.0f);
	}
	float TY = Y + Pad * 0.8f;
	for (const FString& R : Rows)
	{
		float W = 0.0f, H = 0.0f;
		GetTextSize(R, W, H, Font, TextScale);
		DrawText(R, Voice.Text, X + (BoxW - W) * 0.5f, TY, Font, TextScale);
		TY += LineH + 3.0f;
	}
}

void ADCCHUD::DrawSeriesQuestBanner(FName GameId, float MinY)
{
	if (!Canvas || GameId.IsNone() || !GetWorld() || GetWorld()->GetTimeSeconds() >= 80.0f)
	{
		return;
	}
	// One clear goal, and the prize for it. A finished line stays quiet.
	// The one-liner remains only when there is no player to read a profile from.
	const APlayerState* State = PlayerOwner ? PlayerOwner->PlayerState : nullptr;
	TArray<DCCArcade::FBoardStep> Steps;
	DCCArcade::BoardSteps(State, GameId, Steps);
	FString Quest = Steps.Num() > 0 ? Steps[0].Now : (State ? FString() : DCCArcade::SeriesQuestLine(GameId));
	if (Steps.Num() > 0)
	{
		if (const TCHAR* Prize = DCCArcade::ClearPrizeLine(GameId))
		{
			Quest = FString::Printf(TEXT("%s  %s"), *Steps[0].Now, Prize);
		}
	}
	if (Quest.IsEmpty())
	{
		return;
	}
	UFont* Medium = GEngine->GetMediumFont();
	float QW = 0.0f, QH = 0.0f;
	GetTextSize(Quest, QW, QH, Medium, 1.0f);
	const float QX = (Canvas->SizeX - QW - 28.0f) * 0.5f;
	// The title strip drops to y 84 while the health bar shows (DrawArcadeStatus), so the quest drops with it (2026-11-25).
	const float QY = FMath::Max(bHealthBarUp ? 124.0f : 68.0f, MinY);
	DrawRect(FLinearColor(0.05f, 0.04f, 0.02f, 0.82f), QX, QY, QW + 28.0f, QH + 12.0f);
	DrawRect(FLinearColor(1.0f, 0.78f, 0.35f), QX, QY, QW + 28.0f, 2.0f);
	DrawText(Quest, FLinearColor(1.0f, 0.86f, 0.45f), QX + 14.0f, QY + 6.0f, Medium, 1.0f);
}

void ADCCHUD::DrawArcadeStatus()
{
	if (!Canvas || !GetWorld())
	{
		return;
	}
	const ADCCArcadeArena* Arena = nullptr;
	for (TActorIterator<ADCCArcadeArena> It(GetWorld()); It; ++It)
	{
		Arena = *It;
		break;
	}
	if (!Arena)
	{
		return;
	}
	// Before the Kart and Den early-returns, so both of those still get the card.
	DrawQuestTracker();
	if (Arena->Title.IsEmpty())
	{
		return;
	}
	// The boss bar is the boss battle HUD now (UI/DCCHUD_Boss.cpp), fed by ADCCArcadeArena::GetBossPanel.
	// The quest line goes under the status strip and its alerts (2026-12-06: the eruption warning was printed over it);
	// the games that return early below draw it here.
	const bool bBannerLater = !Cast<ADCCArcadeKart>(Arena) && !Cast<ADCCArcadeLobby>(Arena) && !bBossPanelUp;
	if (!bBannerLater)
	{
		DrawSeriesQuestBanner(Arena->GetGameId());
	}
	// Gate Run's contracts (2026-11-22): three side goals for XP and tickets, top right, ticked off as they land.
	if (const ADCCArcadeGate* Gate = Cast<ADCCArcadeGate>(Arena))
	{
		const TArray<FString>& Lines = Gate->GetContractLines();
		UFont* Small = GEngine ? GEngine->GetSmallFont() : nullptr;
		if (Lines.Num() > 0 && Small)
		{
			float W = 0.0f, LineH = 0.0f;
			GetTextSize(TEXT("CONTRACTS"), W, LineH, Small, 1.0f);
			for (const FString& Line : Lines)
			{
				float LW = 0.0f, LH = 0.0f;
				GetTextSize(TEXT("[x]  ") + Line.RightChop(1), LW, LH, Small, 1.0f);
				W = FMath::Max(W, LW);
			}
			const float H = LineH * (Lines.Num() + 1) + 6.0f * Lines.Num();
			const float CX = Canvas->SizeX - W - 40.0f, CY = 18.0f;
			DrawRect(FLinearColor(0.02f, 0.015f, 0.04f, 0.62f), CX - 12.0f, CY - 6.0f, W + 24.0f, H + 12.0f);
			DrawRect(Arena->Accent, CX - 12.0f, CY - 6.0f, W + 24.0f, 2.0f);
			DrawText(TEXT("CONTRACTS"), Arena->Accent, CX, CY, Small, 1.0f);
			float Y = CY + LineH + 6.0f;
			for (const FString& Line : Lines)
			{
				const TCHAR State = Line.IsEmpty() ? TEXT('o') : Line[0];
				const FLinearColor Colour = State == TEXT('x') ? FLinearColor(0.45f, 1.0f, 0.55f)
					: State == TEXT('-') ? FLinearColor(0.55f, 0.5f, 0.55f) : FLinearColor(0.93f, 0.9f, 0.86f);
				const TCHAR* Box = State == TEXT('x') ? TEXT("[x]  ") : State == TEXT('-') ? TEXT("[-]  ") : TEXT("[ ]  ");
				DrawText(Box + Line.RightChop(1), Colour, CX, Y, Small, 1.0f);
				Y += LineH + 6.0f;
			}
		}
	}
	if (const ADCCArcadeKart* Kart = Cast<ADCCArcadeKart>(Arena))
	{
		DrawRallyScreens(Kart); // its own work order, board, crew, truck and report (DCCHUD_RallyMenus.cpp)
		return;
	}
	if (const ADCCArcadeLobby* Lobby = Cast<ADCCArcadeLobby>(Arena))
	{
		DrawDenStrip(Lobby);
		{
			FUiScaleScope Scale(this);
			DrawSummon(Lobby);
			DrawSummonTen();
		}
		return;
	}

	if (bBossPanelUp)
	{
		DrawArcadeTip(Arena); // the boss panel has the strip's slot
		return;
	}
	UFont* Large = GEngine->GetLargeFont();
	UFont* Small = GEngine->GetSmallFont();

	// One slim line (2026-11-21, Zoe: "this for example is way too much. So much text on top, on bottom"): the game's
	// name, then its first status line (each game puts its key numbers there), then any warnings ("!" lines) in an
	// amber strip under it. How-to text is a one-time tip (DrawArcadeTip), not a permanent panel.
	FString Head = Arena->Title;
	int32 Dash = INDEX_NONE;
	if (Head.FindChar(TEXT('-'), Dash) && Dash > 2)
	{
		Head = Head.Left(Dash).TrimEnd(); // "FOURTEENER  -  get everyone to the summit" -> "FOURTEENER"
	}
	FString Key;
	TArray<FString> Alerts;
	for (const FString& Line : Arena->StatusLines)
	{
		if (Line.StartsWith(TEXT("!")))
		{
			Alerts.Add(Line.RightChop(1).TrimStart());
		}
		else if (Key.IsEmpty())
		{
			Key = Line;
		}
	}
	const FString Strip = Key.IsEmpty() ? Head : Head + TEXT("     ") + Key;
	UFont* Medium = GEngine->GetMediumFont();
	float SW = 0.0f, SH = 0.0f;
	GetTextSize(Strip, SW, SH, Small, 1.0f);
	const float SX = (Canvas->SizeX - SW - 32.0f) * 0.5f, SY = bHealthBarUp && Arena->ShowsHealth() ? 84.0f : 14.0f; // under the health bar while it shows
	DrawRect(FLinearColor(0.02f, 0.015f, 0.04f, 0.62f), SX, SY, SW + 32.0f, SH + 10.0f);
	DrawRect(Arena->Accent, SX, SY, SW + 32.0f, 2.0f);
	float HW = 0.0f, HH = 0.0f;
	GetTextSize(Head, HW, HH, Small, 1.0f);
	DrawText(Head, Arena->Accent, SX + 16.0f, SY + 5.0f, Small, 1.0f);
	if (!Key.IsEmpty())
	{
		DrawText(TEXT("     ") + Key, FLinearColor(0.93f, 0.9f, 0.86f), SX + 16.0f + HW, SY + 5.0f, Small, 1.0f);
	}
	float AY = SY + SH + 16.0f;
	const float Pulse = 0.75f + 0.25f * FMath::Sin(GetWorld()->GetRealTimeSeconds() * 5.0f);
	for (const FString& Alert : Alerts)
	{
		float AW = 0.0f, AH = 0.0f;
		GetTextSize(Alert, AW, AH, Medium, 1.0f);
		const float AX = (Canvas->SizeX - AW - 32.0f) * 0.5f;
		DrawRect(FLinearColor(0.12f, 0.05f, 0.01f, 0.75f), AX, AY, AW + 32.0f, AH + 10.0f);
		DrawRect(FLinearColor(1.0f, 0.7f, 0.3f, Pulse), AX, AY, AW + 32.0f, 2.0f);
		DrawText(Alert, FLinearColor(1.0f, 0.86f, 0.55f), AX + 16.0f, AY + 5.0f, Medium, 1.0f);
		AY += AH + 14.0f;
	}
	DrawSeriesQuestBanner(Arena->GetGameId(), Alerts.IsEmpty() ? 0.0f : AY);
	DrawArcadeTip(Arena);
	(void)Large;
}

void ADCCHUD::DrawArcadeTip(const ADCCArcadeArena* Arena)
{
	// How to play, once per game per session, for ten seconds, low in the middle; then it is gone for good.
	const FString Tip = Arena ? Arena->GetTip() : FString();
	const FName Game = Arena ? Arena->GetGameId() : NAME_None;
	if (Tip.IsEmpty() || Game.IsNone() || !GetWorld())
	{
		return;
	}
	const double Now = GetWorld()->GetRealTimeSeconds();
	double& Shown = TipShownAt.FindOrAdd(Game, -1.0);
	if (Shown < 0.0)
	{
		Shown = Now;
	}
	const float Age = float(Now - Shown);
	if (Age > 10.0f)
	{
		return;
	}
	const float A = FMath::Clamp(Age / 0.4f, 0.0f, 1.0f) * FMath::Clamp((10.0f - Age) / 0.8f, 0.0f, 1.0f);
	UFont* Small = GEngine->GetSmallFont();
	float TW = 0.0f, TH = 0.0f;
	GetTextSize(Tip, TW, TH, Small, 1.1f);
	const float TX = (Canvas->SizeX - TW - 28.0f) * 0.5f, TY = Canvas->SizeY * 0.70f;
	DrawRect(FLinearColor(0.02f, 0.02f, 0.05f, 0.7f * A), TX, TY, TW + 28.0f, TH + 12.0f);
	DrawText(Tip, FLinearColor(1.0f, 1.0f, 1.0f, A), TX + 14.0f, TY + 6.0f, Small, 1.1f);
}

void ADCCHUD::DrawMineReel()
{
	FCanvasOnly CanvasOnly(this); // triangles / additive pictures / render targets: see UI/DCCHudPaint.h
	if (!Canvas || !GetWorld())
	{
		return;
	}
	const ADCCArcadeHaunt* Haunt = nullptr;
	for (TActorIterator<ADCCArcadeHaunt> It(GetWorld()); It; ++It)
	{
		Haunt = *It;
		break;
	}
	if (!Haunt || Haunt->ReelPhase == 0 || Haunt->ReelPhase == 3)
	{
		return;
	}
	UFont* Big = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	const float W = Canvas->SizeX, H = Canvas->SizeY;
	const double Now = Haunt->NowServer();

	if (Haunt->ReelPhase == 1)
	{
		// DATA EXTRACTION: a bar over each head in the cage; TAPE LOST over anyone who did not make it.
		const float P = FMath::Clamp(float((Now - Haunt->ExtractStart) / ADCCArcadeHaunt::ExtractSeconds), 0.0f, 1.0f);
		float TW = 0, TH = 0;
		const FString Banner = TEXT("DATA EXTRACTION");
		GetTextSize(Banner, TW, TH, Big, 1.4f);
		DrawText(Banner, FLinearColor(0.4f, 1.0f, 0.55f), (W - TW) * 0.5f, H * 0.16f, Big, 1.4f);
		for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
		{
			const ADCCCharacterBase* C = *It;
			const APlayerState* State = C->GetPlayerState();
			const FString Who = State ? State->GetPlayerName() : (bTrailerMinimal ? C->DisplayName.ToString() : FString());
			if (Who.IsEmpty() || C->IsA<ADCCEnemyCharacter>() || C->IsHidden())
			{
				continue;
			}
			const FVector Screen = Project(C->GetActorLocation() + FVector(0, 0, 150));
			if (Screen.Z <= 0.0f)
			{
				continue;
			}
			const bool bUp = Haunt->Uploaders.Contains(Who);
			const float BW = 150.0f, BX = Screen.X - BW * 0.5f, BY = Screen.Y - 30.0f;
			if (bUp)
			{
				DrawRect(FLinearColor(0, 0, 0, 0.7f), BX - 2, BY - 2, BW + 4, 14);
				DrawRect(FLinearColor(0.35f, 1.0f, 0.5f), BX, BY, BW * P, 10);
				DrawText(P >= 1.0f ? TEXT("UPLOADED") : FString::Printf(TEXT("EXTRACTING  %d%%"), FMath::RoundToInt(P * 100.0f)),
					FLinearColor(0.8f, 1.0f, 0.85f), BX, BY - 20.0f, Small, 1.0f);
			}
			else
			{
				DrawText(TEXT("TAPE LOST"), FLinearColor(1.0f, 0.3f, 0.25f), BX + 30.0f, BY - 10.0f, Small, 1.0f);
			}
		}
		return;
	}

	// THE SCROLLER: a phone in the middle of the screen, the post's video filling it, the feed's furniture over it.
	int32 Index = 0;
	double PlayTime = 0.0, Into = 0.0;
	DrawRect(FLinearColor(0.02f, 0.02f, 0.03f, 0.92f), 0, 0, W, H);
	if (!Haunt->CurrentClip(Index, PlayTime, Into))
	{
		return;
	}
	const FDCCReelClip& Post = Haunt->Reel[Index];
	const float PH = H * 0.9f, PW = PH * 9.0f / 16.0f;
	const float PX = (W - PW) * 0.5f, PY = (H - PH) * 0.5f;
	// The phone: a bezel, then the video.
	DrawRect(FLinearColor(0.08f, 0.08f, 0.1f), PX - 12, PY - 12, PW + 24, PH + 24);
	if (Haunt->ReelTargets.Num() > 0 && Haunt->ReelTargets[0] && Haunt->ReelTargets[0]->GetResource())
	{
		FCanvasTileItem Tile(FVector2D(PX, PY), Haunt->ReelTargets[0]->GetResource(), FVector2D(PW, PH), FLinearColor::White);
		Tile.BlendMode = SE_BLEND_Opaque;
		Canvas->DrawItem(Tile);
	}
	// Top: the app, the tabs.
	DrawRect(FLinearColor(0, 0, 0, 0.35f), PX, PY, PW, 54);
	DrawText(TEXT("Scroller"), FLinearColor(1, 1, 1), PX + 16, PY + 14, Big, 1.0f);
	DrawText(TEXT("Following   |   For You"), FLinearColor(1, 1, 1, 0.8f), PX + PW - 190, PY + 20, Small, 1.0f);
	// Trending badge.
	const FLinearColor RankColour = Post.Rank == 1 ? FLinearColor(1.0f, 0.8f, 0.2f) : Post.Rank == 2 ? FLinearColor(0.8f, 0.85f, 0.9f) : Post.Rank == 3 ? FLinearColor(0.85f, 0.55f, 0.3f) : FLinearColor(0.6f, 0.6f, 0.7f);
	DrawRect(RankColour * 0.9f, PX + 16, PY + 66, 150, 26);
	DrawText(Post.Rank == 1 ? TEXT("#1  TRENDING") : FString::Printf(TEXT("#%d  ON THE FEED"), Post.Rank), FLinearColor(0.05f, 0.05f, 0.08f), PX + 24, PY + 70, Small, 1.0f);
	// Right rail: the counts, ticking up while you watch.
	const float Grow = FMath::Clamp(float(Into / 3.0), 0.25f, 1.0f);
	auto Count = [&](const TCHAR* Label, int32 Value, float Y)
	{
		DrawRect(FLinearColor(0, 0, 0, 0.35f), PX + PW - 82, Y, 70, 58);
		DrawText(ADCCArcadeHaunt::CompactCount(FMath::RoundToInt(Value * Grow)), FLinearColor(1, 1, 1), PX + PW - 74, Y + 6, Big, 0.8f);
		DrawText(Label, FLinearColor(1, 1, 1, 0.7f), PX + PW - 74, Y + 36, Small, 0.9f);
	};
	Count(TEXT("likes"), Post.Likes, PY + PH * 0.42f);
	Count(TEXT("comments"), Post.Comments, PY + PH * 0.42f + 68);
	Count(TEXT("shares"), Post.Shares, PY + PH * 0.42f + 136);
	// A comment drifting up, now and then.
	static const TCHAR* Chatter[] = {
		TEXT("the way the lamp went BLUE"), TEXT("Mount Fourteener is NOT normal"), TEXT("ok who else heard three knocks"),
		TEXT("he's standing RIGHT THERE"), TEXT("the planks. the PLANKS"), TEXT("this is the most haunted hole in Colorado"),
		TEXT("Pip is my emotional support canary now"), TEXT("why is nobody talking about the cart"), TEXT("ratio'd by a ghost miner"),
		TEXT("not the Spookseekers flashback"), TEXT("someone get this crew better tanks"), TEXT("I paused at 0:03 and I'm not ok"),
	};
	// Comments load in one after another and stack up, newest at the bottom, older ones fading as they climb.
	{
		const float OnPost = float(FMath::Max(0.0, Now - Haunt->FeedSince));
		const float Every = 1.1f;
		const int32 Loaded = 1 + FMath::FloorToInt(OnPost / Every);
		const float Slide = FMath::Clamp(FMath::Fmod(OnPost, Every) / 0.25f, 0.0f, 1.0f);
		const int32 Shown = FMath::Min(Loaded, 5);
		for (int32 k = 0; k < Shown; ++k)
		{
			const int32 Nth = Loaded - 1 - k; // k = 0 is the newest
			const int32 Pick = (Index * 7 + Nth * 5) % UE_ARRAY_COUNT(Chatter);
			const float Y = PY + PH * 0.70f - k * 34.0f + (k == 0 ? (1.0f - Slide) * 24.0f : 0.0f);
			const float Alpha = (k == 0 ? Slide : 1.0f) * (1.0f - k * 0.17f);
			const FString Line = FString::Printf(TEXT("@viewer%d  %s"), 100 + (Pick * 37 + Nth * 11) % 900, Chatter[Pick]);
			float LW = 0, LH = 0;
			GetTextSize(Line, LW, LH, Small, 1.0f);
			DrawRect(FLinearColor(0, 0, 0, 0.45f * Alpha), PX + 12, Y - 3, FMath::Min(LW + 12, PW - 110), LH + 6);
			DrawText(Line, FLinearColor(1, 1, 1, 0.95f * Alpha), PX + 18, Y, Small, 1.0f);
		}
	}
	// Bottom: who posted it, the caption, the tags, and what the rank paid.
	DrawRect(FLinearColor(0, 0, 0, 0.45f), PX, PY + PH - 150, PW, 150);
	DrawText(FString::Printf(TEXT("@%s"), *Post.Cams[0]), FLinearColor(1, 1, 1), PX + 16, PY + PH - 140, Big, 1.0f);
	DrawText(Post.Title, FLinearColor(1.0f, 0.95f, 0.8f), PX + 16, PY + PH - 106, Small, 1.1f);
	DrawText(TEXT("#deadair  #mountfourteener  #luckytuesday  #found"), FLinearColor(0.6f, 0.85f, 1.0f), PX + 16, PY + PH - 80, Small, 1.0f);
	DrawText(FString::Printf(TEXT("+%d gold   +%d credits for #%d"), Post.Tickets, Post.Credits, Post.Rank), FLinearColor(0.5f, 1.0f, 0.6f), PX + 16, PY + PH - 50, Small, 1.0f);
	// The progress of this post, like the thin bar on a phone video.
	const float Len = FMath::Max(0.5f, float(Post.To - Post.From));
	DrawRect(FLinearColor(1, 1, 1, 0.25f), PX, PY + PH - 4, PW, 4);
	DrawRect(FLinearColor(1, 1, 1, 0.9f), PX, PY + PH - 4, PW * FMath::Fmod(float(Into), Len) / Len, 4);
	// Beside the phone: where you are in the feed, and how to flick.
	DrawText(FString::Printf(TEXT("%d / %d"), Index + 1, Haunt->Reel.Num()), FLinearColor(1, 1, 1, 0.8f), PX + PW + 40, PY + PH * 0.5f - 20, Big, 1.0f);
	DrawText(TEXT("scroll or arrows to flick"), FLinearColor(1, 1, 1, 0.55f), PX + PW + 40, PY + PH * 0.5f + 16, Small, 1.0f);
	if (!Post.Card.IsEmpty())
	{
		TArray<FString> CardLines;
		Post.Card.ParseIntoArray(CardLines, TEXT("\n"), false);
		const float CardH = 16.0f + CardLines.Num() * 18.0f;
		const float CardY = PY + PH - CardH - 8.0f;
		DrawRect(FLinearColor(0.03f, 0.04f, 0.07f, 0.88f), PX + PW + 28.0f, CardY, 230.0f, CardH);
		DrawRect(FLinearColor(0.95f, 0.78f, 0.28f, 0.95f), PX + PW + 28.0f, CardY, 230.0f, 2.0f);
		for (int32 Line = 0; Line < CardLines.Num(); ++Line)
		{
			DrawText(CardLines[Line], FLinearColor(0.92f, 0.9f, 0.82f), PX + PW + 40.0f, CardY + 8.0f + Line * 18.0f, Small, 0.85f);
		}
	}
}

void ADCCHUD::DrawMineNote()
{
	if (!Canvas || !GetWorld() || !GetWorld()->GetGameState())
	{
		return;
	}
	const ADCCArcadeHaunt* Haunt = nullptr;
	for (TActorIterator<ADCCArcadeHaunt> It(GetWorld()); It; ++It)
	{
		Haunt = *It;
		break;
	}
	const APlayerState* Me = PlayerOwner ? PlayerOwner->PlayerState : nullptr;
	const FDCCFootageEntry* Entry = Haunt && Me ? Haunt->FindEntry(Me->GetPlayerName()) : nullptr;
	const double Now = GetWorld()->GetGameState()->GetServerWorldTimeSeconds();

	// How filming works (2026-11-16, Zoe: "player's need an explanation of the camera system"): a card for the first
	// minute of a round, until you start recording.
	if (Haunt && Me && Haunt->ReelPhase == 0)
	{
		const ADCCCharacterBase* Self = PlayerOwner ? Cast<ADCCCharacterBase>(PlayerOwner->GetPawn()) : nullptr;
		const float Elapsed = ADCCArcadeHaunt::RoundSeconds - Haunt->TimeLeft;
		// The card is retired (2026-11-21): the one-line tip (ADCCArcadeHaunt::GetTip) says the same, once.
		if (false && Self && !Self->bRecordingFootage && Elapsed < 60.0f && Haunt->TimeLeft > 0.0f)
		{
			const TCHAR* Lines[] = {
				TEXT("YOUR BODY CAM"),
				TEXT("Press 1 to film. Ghosts, monsters and traps rate best."),
				TEXT("Be back in the cage when time runs out, or the tape stays down here."),
			};
			UFont* Small = GEngine->GetSmallFont();
			const float W = 640.0f, LH = 20.0f, X = (Canvas->SizeX - W) * 0.5f, Y = Canvas->SizeY * 0.58f;
			DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.62f), X - 14.0f, Y - 10.0f, W + 28.0f, LH * UE_ARRAY_COUNT(Lines) + 22.0f);
			for (int32 i = 0; i < UE_ARRAY_COUNT(Lines); ++i)
			{
				DrawText(Lines[i], i == 0 ? FLinearColor(1.0f, 0.35f, 0.3f) : FLinearColor(0.92f, 0.92f, 0.9f), X, Y + i * LH, Small, i == 0 ? 1.2f : 1.0f);
			}
		}
	}

	// Tape full: a banner that stays until the round ends, so nobody films on into nothing.
	if (Haunt && Entry && !Haunt->bPrimetime && Haunt->ReelPhase == 0 && Entry->Tape <= 0.0f && Haunt->TimeLeft > 0.0f)
	{
		UFont* Medium = GEngine->GetMediumFont();
		const FString Banner = TEXT("TAPE FULL  -  get it back to the cage");
		float BW = 0.0f, BH = 0.0f;
		GetTextSize(Banner, BW, BH, Medium, 1.0f);
		const float BX = (Canvas->SizeX - BW) * 0.5f, BY = Canvas->SizeY * 0.12f + 90.0f;
		DrawRect(FLinearColor(0.35f, 0.02f, 0.02f, 0.75f), BX - 16.0f, BY - 6.0f, BW + 32.0f, BH + 12.0f);
		DrawText(Banner, FLinearColor(1.0f, 0.85f, 0.8f), BX, BY, Medium, 1.0f);
	}

	// The mine's small HUD (2026-11-15): the lamp, the canary, bad air, and the knockers' ledge.
	if (Haunt && Me)
	{
		const APawn* Pawn = PlayerOwner ? PlayerOwner->GetPawn() : nullptr;
		UFont* Tiny = GEngine->GetSmallFont();
		const bool bLampOff = Haunt->IsLampOff(Me->GetPlayerName());
		const float BX = 40.0f, BY = Canvas->SizeY - 170.0f;
		if (Pawn && Haunt->IsInFiredamp(Pawn->GetActorLocation()) && !bLampOff)
		{
			DrawText(TEXT("Firedamp. Your lamp burns blue: lamp off, or get through fast."), FLinearColor(0.5f, 0.7f, 1.0f), BX, BY - 22.0f, Tiny, 1.0f);
		}
		// The air gauge, with the depth only once you are past where your tanks reach.
		const FDCCFootageEntry* Kit = Haunt->FindEntry(Me->GetPlayerName());
		if (Kit && Pawn)
		{
			const float Depth = Haunt->DepthAt(Pawn->GetActorLocation());
			const float Reach = DCCChopShop::AirReach(Kit->KitAir);
			const float GW = 180.0f;
			DrawRect(FLinearColor(0, 0, 0, 0.5f), BX, BY - 70.0f, GW, 10.0f);
			DrawRect(Kit->Air > 0.3f ? FLinearColor(0.4f, 0.8f, 1.0f) : FLinearColor(1.0f, 0.35f, 0.25f), BX, BY - 70.0f, GW * Kit->Air, 10.0f);
			DrawText(TEXT("AIR"), FLinearColor(0.8f, 0.9f, 1.0f), BX + GW + 8.0f, BY - 74.0f, Tiny, 1.0f);
			if (Depth > Reach)
			{
				DrawText(TEXT("Deeper than your tanks reach"), FLinearColor(1.0f, 0.55f, 0.4f), BX, BY - 92.0f, Tiny, 1.0f);
			}
			if (Kit->KitGas >= 1)
			{
				const float Gas = Haunt->NearestGas(Pawn->GetActorLocation());
				if (Gas < 1200.0f)
				{
					DrawText(Gas <= 0.0f ? FString(TEXT("GAS: firedamp here")) : FString::Printf(TEXT("GAS: firedamp %d m"), FMath::RoundToInt(Gas / 100.0f)),
						FLinearColor(0.5f, 0.7f, 1.0f), BX, BY - 48.0f, Tiny, 1.0f);
				}
			}
		}
		const float Bad = Haunt->LocalBadAirSeconds;
		if (Bad > 0.0f) // the canary only speaks up when something is wrong
		{
			DrawText(Bad > 8.0f ? TEXT("The canary has stopped. Bad air is hurting you. Get out.") : TEXT("The canary went quiet. Bad air."),
				FLinearColor(1.0f, 0.5f, 0.35f), BX, BY + 20.0f, Tiny, 1.0f);
		}
		if (Bad > 0.0f)
		{
			// The edges of the world going dark.
			const float A = FMath::Clamp(Bad / 10.0f, 0.15f, 0.55f);
			const float W = Canvas->SizeX, H = Canvas->SizeY;
			DrawRect(FLinearColor(0, 0, 0, A), 0, 0, W, H * 0.12f);
			DrawRect(FLinearColor(0, 0, 0, A), 0, H * 0.88f, W, H * 0.12f);
			DrawRect(FLinearColor(0, 0, 0, A), 0, 0, W * 0.1f, H);
			DrawRect(FLinearColor(0, 0, 0, A), W * 0.9f, 0, W * 0.1f, H);
		}
		if (Pawn && !Haunt->bCrustLeft && !Haunt->LedgeAt.IsZero() && FVector::Dist2D(Pawn->GetActorLocation(), Haunt->LedgeAt) < 260.0f)
		{
			DrawText(TEXT("A tin plate on a ledge, \"for the knockers\". Stand here a moment to leave something."), FLinearColor(0.9f, 0.85f, 0.7f), BX, BY - 44.0f, Tiny, 1.0f);
		}
	}

	if (!Entry || Entry->NoteText.IsEmpty() || Now > Entry->NoteUntil)
	{
		return;
	}
	// Fades in over the first half second and out over the last.
	const float Left = static_cast<float>(Entry->NoteUntil - Now);
	const float Alpha = FMath::Clamp(FMath::Min(Left, (10.0f - Left)) * 2.0f, 0.0f, 1.0f);

	UFont* Title = GEngine->GetMediumFont();
	UFont* Body = GEngine->GetSmallFont();
	const float W = FMath::Min(620.0f, Canvas->SizeX - 80.0f);
	const float Pad = 22.0f;

	// Word-wrap the note to the card.
	TArray<FString> Lines;
	{
		TArray<FString> Words;
		Entry->NoteText.ParseIntoArray(Words, TEXT(" "), true);
		FString Line;
		for (const FString& Word : Words)
		{
			const FString Try = Line.IsEmpty() ? Word : Line + TEXT(" ") + Word;
			float TW = 0, TH = 0;
			GetTextSize(Try, TW, TH, Body, 1.15f);
			if (TW > W - Pad * 2.0f && !Line.IsEmpty())
			{
				Lines.Add(Line);
				Line = Word;
			}
			else
			{
				Line = Try;
			}
		}
		if (!Line.IsEmpty())
		{
			Lines.Add(Line);
		}
	}
	const float LineH = 22.0f;
	const float H = Pad * 2.0f + 30.0f + Lines.Num() * LineH + 18.0f;
	const float X = (Canvas->SizeX - W) * 0.5f;
	const float Y = Canvas->SizeY - H - 150.0f;

	// Old paper: a warm card with a darker edge, slightly uneven.
	DrawRect(FLinearColor(0.12f, 0.09f, 0.05f, 0.85f * Alpha), X - 4, Y - 4, W + 8, H + 8);
	DrawRect(FLinearColor(0.78f, 0.7f, 0.52f, 0.96f * Alpha), X, Y, W, H);
	DrawRect(FLinearColor(0.68f, 0.6f, 0.43f, 0.6f * Alpha), X, Y + H - 10, W, 10);
	DrawText(Entry->NoteTitle.ToUpper(), FLinearColor(0.35f, 0.18f, 0.08f, Alpha), X + Pad, Y + Pad - 4, Title, 0.9f);
	for (int32 i = 0; i < Lines.Num(); ++i)
	{
		DrawText(Lines[i], FLinearColor(0.16f, 0.11f, 0.06f, Alpha), X + Pad, Y + Pad + 30.0f + i * LineH, Body, 1.15f);
	}
	DrawText(Entry->bRecording ? TEXT("read on camera  +footage") : TEXT("(not recording: V to film the next one)"),
		FLinearColor(0.35f, 0.25f, 0.15f, 0.8f * Alpha), X + Pad, Y + H - Pad - 4, Body, 0.9f);
}

void ADCCHUD::DrawBodyCam()
{
	const ADCCCharacterBase* Crawler = GetOwningCrawler();
	if (!Canvas || !GetWorld() || !Crawler || !Crawler->bRecordingFootage)
	{
		return;
	}
	const ADCCArcadeHaunt* Haunt = nullptr;
	for (TActorIterator<ADCCArcadeHaunt> It(GetWorld()); It; ++It)
	{
		Haunt = *It;
		break;
	}
	if (!Haunt)
	{
		return;
	}
	const APlayerState* Me = PlayerOwner ? PlayerOwner->PlayerState : nullptr;
	const FDCCFootageEntry* Entry = Me ? Haunt->FindEntry(Me->GetPlayerName()) : nullptr;

	const float SW = Canvas->SizeX, SH = Canvas->SizeY;
	const float Inset = 60.0f, Arm = 70.0f, Thick = 4.0f;
	const FLinearColor White(1.0f, 1.0f, 1.0f, 0.85f);

	// A faint green cast and the viewfinder corners.
	DrawRect(FLinearColor(0.1f, 0.3f, 0.12f, 0.08f), 0, 0, SW, SH);
	for (const FVector2D& Corner : { FVector2D(Inset, Inset), FVector2D(SW - Inset, Inset), FVector2D(Inset, SH - Inset), FVector2D(SW - Inset, SH - Inset) })
	{
		const float DX = Corner.X < SW * 0.5f ? 1.0f : -1.0f;
		const float DY = Corner.Y < SH * 0.5f ? 1.0f : -1.0f;
		DrawRect(White, DX > 0 ? Corner.X : Corner.X - Arm, Corner.Y - (DY > 0 ? 0 : Thick), Arm, Thick);
		DrawRect(White, Corner.X - (DX > 0 ? 0 : Thick), DY > 0 ? Corner.Y : Corner.Y - Arm, Thick, Arm);
	}
	// Centre cross.
	DrawRect(White, SW * 0.5f - 12, SH * 0.5f - 1, 24, 2);
	DrawRect(White, SW * 0.5f - 1, SH * 0.5f - 12, 2, 24);

	UFont* Medium = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	const bool bBlink = FMath::Fmod(GetWorld()->GetRealTimeSeconds(), 1.0) < 0.6;
	if (bBlink)
	{
		DrawRect(FLinearColor(1.0f, 0.1f, 0.1f), Inset + 20, Inset + 22, 16, 16);
	}
	DrawText(TEXT("REC"), FLinearColor(1.0f, 0.2f, 0.2f), Inset + 44, Inset + 18, Medium, 1.0f);

	if (Entry)
	{
		const int32 Tape = FMath::CeilToInt(Entry->Tape);
		// Low tape turns the counter red and blinks it.
		const bool bLow = Entry->Tape <= 30.0f;
		if (!bLow || bBlink)
		{
			DrawText(FString::Printf(TEXT("TAPE %d:%02d"), Tape / 60, Tape % 60), bLow ? FLinearColor(1.0f, 0.3f, 0.25f) : White, SW - Inset - 150, Inset + 18, Medium, 1.0f);
		}
		if (bLow)
		{
			DrawText(TEXT("TAPE LOW"), FLinearColor(1.0f, 0.3f, 0.25f), SW - Inset - 150, Inset + 46, Small, 1.0f);
		}

		// How good this shot is, right now.
		const float Quality = FMath::Clamp(Entry->LiveShot / 40.0f, 0.0f, 1.0f);
		const float BarW = 260.0f, BarX = (SW - BarW) * 0.5f, BarY = SH - Inset - 40;
		DrawText(Quality > 0.6f ? TEXT("INCREDIBLE FOOTAGE") : Quality > 0.25f ? TEXT("GOOD SHOT") : Quality > 0.02f ? TEXT("something there...") : TEXT("nothing in frame"),
			White, BarX, BarY - 22, Small, 1.0f);
		DrawRect(FLinearColor(1, 1, 1, 0.15f), BarX, BarY, BarW, 10);
		DrawRect(FLinearColor::LerpUsingHSV(FLinearColor(1.0f, 0.8f, 0.2f), FLinearColor(0.3f, 1.0f, 0.4f), Quality), BarX, BarY, BarW * Quality, 10);
		DrawText(FString::Printf(TEXT("%s views on tape"), *FText::AsNumber(FMath::RoundToInt(Entry->Footage * ADCCArcadeHaunt::ViewsPerPoint)).ToString()),
			White, Inset + 20, SH - Inset - 40, Small, 1.0f);
	}
}

void ADCCHUD::OpenStarterKit()
{
	if (!PlayerOwner || (StarterKit && StarterKit->IsInViewport()))
	{
		return;
	}
	if (!StarterKit)
	{
		StarterKit = CreateWidget<UDCCStarterKitWidget>(PlayerOwner, UDCCStarterKitWidget::StaticClass());
	}
	if (StarterKit)
	{
		TWeakObjectPtr<ADCCHUD> Self(this);
		StarterKit->OnClosed = [Self]()
		{
			if (Self.IsValid() && Self->StarterKit)
			{
				Self->StarterKit->RemoveFromParent();
				Self->ApplyCursorForOpenPanels();
			}
		};
		StarterKit->AddToViewport(60);
		ApplyCursorForOpenPanels();
	}
}

void ADCCHUD::DrawNewPlayerGuide(ADCCCharacterBase* Crawler)
{
	// New players (2026-11-16, Zoe: "have them open their menu, loot boxes, and then equipment like with guided menu
	// flashing or some other method. A red dot over the menu button"): one step at a time, a pulsing red dot and a
	// card, until each is done. In the Den and the dungeon, never over a minigame.
	if (!Canvas || !Crawler || !GetWorld() || CharacterSelect)
	{
		return;
	}
	const ADCCArcadeArena* Arena = GetArcadeArena();
	if (Arena && !Arena->IsA<ADCCArcadeLobby>())
	{
		return;
	}
	const FString Key = Crawler->GetPlayerState() ? Crawler->GetPlayerState()->GetPlayerName() : FString();
	if (Key.IsEmpty())
	{
		return;
	}
	if (Key != GuideKey)
	{
		GuideKey = Key;
		GuideStep = 0;
		GConfig->GetInt(TEXT("DCCGuide"), *Key, GuideStep, GGameUserSettingsIni);
		GuideGear.Reset();
	}
	if (GuideStep >= 3)
	{
		return;
	}
	auto Advance = [this, &Key]()
	{
		++GuideStep;
		GConfig->SetInt(TEXT("DCCGuide"), *Key, GuideStep, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	};
	// What is worn right now, as one string: the equipment step is done when it changes.
	FString Gear;
	if (Crawler->Equipment)
	{
		for (const EDCCEquipmentSlot Slot : { EDCCEquipmentSlot::MainHand, EDCCEquipmentSlot::OffHand, EDCCEquipmentSlot::Head, EDCCEquipmentSlot::Body, EDCCEquipmentSlot::Trinket })
		{
			Gear += Crawler->Equipment->GetEquippedId(Slot).ToString() + TEXT("|");
		}
	}
	if (GuideStep == 0 && bShowMenu) { Advance(); }
	else if (GuideStep == 1 && bLootScreenOpen) { Advance(); GuideGear = Gear; }
	else if (GuideStep == 2)
	{
		if (GuideGear.IsEmpty()) { GuideGear = Gear; }
		else if (Gear != GuideGear) { Advance(); }
	}
	if (GuideStep >= 3 || bLootScreenOpen || (bShowMenu && GuideStep != 2))
	{
		return;
	}

	static const TCHAR* Titles[] = { TEXT("Open your menu"), TEXT("Open your loot boxes"), TEXT("Equip something") };
	static const TCHAR* Lines[] = {
		TEXT("Press Tab. Everything about your crawler lives there."),
		TEXT("Press Tab, then click LOOT BOXES. Every box you have earned is waiting."),
		TEXT("Tab, then CHARACTER: click gear in your bag to wear it."),
	};
	UFont* Medium = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	const float Pulse = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetRealTimeSeconds() * 5.0f);
	// 2026-12-06 (Zoe: "the text is definitely going outside"): the card was a fixed 340 px and the loot box line is
	// longer than that. Now it is sized to its words, wrapped at a third of the screen, and scaled with the screen.
	const float US = FMath::Clamp(Canvas->SizeY / 1080.0f, 0.6f, 2.0f);
	const float Pad = 14.0f * US, Dot = 12.0f * US;
	const float MaxText = FMath::Max(260.0f * US, Canvas->SizeX * 0.33f);
	TArray<FString> Wrapped;
	{
		TArray<FString> Words;
		FString(Lines[GuideStep]).ParseIntoArray(Words, TEXT(" "));
		FString Row;
		for (const FString& Word : Words)
		{
			const FString Try = Row.IsEmpty() ? Word : Row + TEXT(" ") + Word;
			float TW = 0.0f, TH = 0.0f;
			GetTextSize(Try, TW, TH, Small, US);
			if (TW > MaxText && !Row.IsEmpty())
			{
				Wrapped.Add(Row);
				Row = Word;
			}
			else
			{
				Row = Try;
			}
		}
		if (!Row.IsEmpty())
		{
			Wrapped.Add(Row);
		}
	}
	float TextW = 0.0f, TitleH = 0.0f, LineH = 0.0f, Dummy = 0.0f;
	GetTextSize(Titles[GuideStep], TextW, TitleH, Medium, US);
	for (const FString& Row : Wrapped)
	{
		float RW = 0.0f;
		GetTextSize(Row, RW, LineH, Small, US);
		TextW = FMath::Max(TextW, RW);
	}
	float KickH = 0.0f;
	GetTextSize(TEXT("NEW"), Dummy, KickH, Small, US);
	const float W = Pad + TextW + Pad + Dot + Pad;
	const float H = Pad * 0.6f + KickH + TitleH + 4.0f * US + LineH * Wrapped.Num() + Pad * 0.8f;
	const float X = Canvas->SizeX - W - 24.0f * US, Y = Canvas->SizeY * 0.34f;
	DrawRect(FLinearColor(0.02f, 0.02f, 0.05f, 0.82f), X, Y, W, H);
	DrawRect(FLinearColor(1.0f, 0.25f, 0.2f, 0.35f + 0.5f * Pulse), X, Y, 4.0f * US, H);
	DrawRect(FLinearColor(1.0f, 0.15f, 0.1f, 0.6f + 0.4f * Pulse), X + W - Pad - Dot, Y + Pad * 0.7f, Dot, Dot);
	float At = Y + Pad * 0.6f;
	DrawText(FString::Printf(TEXT("NEW  %d/3"), GuideStep + 1), FLinearColor(1.0f, 0.4f, 0.35f), X + Pad, At, Small, US);
	At += KickH;
	DrawText(Titles[GuideStep], FLinearColor(1.0f, 0.95f, 0.85f), X + Pad, At, Medium, US);
	At += TitleH + 4.0f * US;
	for (const FString& Row : Wrapped)
	{
		DrawText(Row, FLinearColor(0.8f, 0.8f, 0.85f), X + Pad, At, Small, US);
		At += LineH;
	}
}

// ---- SETTINGS tab (2026-11-16) ----------------------------------------------------------------------------------

void ADCCHUD::PollRemappableKeys()
{
	if (!PlayerOwner)
	{
		return;
	}
	// Setting a key: the next key pressed (not a mouse click, which is how you got here) becomes the binding.
	if (CapturingAction >= 0)
	{
		static TArray<FKey> AllKeys;
		if (AllKeys.IsEmpty())
		{
			EKeys::GetAllKeys(AllKeys);
			AllKeys.RemoveAll([](const FKey& K)
			{
				return !K.IsValid() || K.IsMouseButton() || K.IsAxis1D() || K.IsAxis2D() || K.IsTouch() || K.IsGamepadKey()
					|| K.IsModifierKey() || K == EKeys::AnyKey;
			});
		}
		for (const FKey& Key : AllKeys)
		{
			if (!PlayerOwner->WasInputKeyJustPressed(Key))
			{
				continue;
			}
			const uint8 Action = uint8(CapturingAction);
			CapturingAction = -1;
			if (Key == EKeys::Escape)
			{
				return;
			}
			const FString Taken = DCCControls::TakenBy(Key);
			const uint8 Other = DCCControls::BoundTo(Key, Action);
			if (!Taken.IsEmpty())
			{
				ShowNotice(FText::FromString(FString::Printf(TEXT("%s is already %s. Pick another key."), *Key.GetDisplayName().ToString(), *Taken)), 3.0f);
			}
			else if (Other != DCCControls::Count)
			{
				ShowNotice(FText::FromString(FString::Printf(TEXT("%s is already set to %s. Clear that one first."), *Key.GetDisplayName().ToString(), DCCControls::Name(Other))), 3.0f);
			}
			else
			{
				DCCControls::Set(Action, Key);
			}
			return;
		}
		return; // nothing else reads keys while one is being set
	}

	auto Pressed = [this](uint8 Action)
	{
		const FKey Key = DCCControls::Get(Action);
		return Key.IsValid() && PlayerOwner->WasInputKeyJustPressed(Key);
	};
	// On foot the spray can is a belt slot (2026-11-16); this key is for spraying from a truck.
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(PlayerOwner->GetPawn());
	if (Pressed(DCCControls::Spray) && !Crawler)
	{
		DCCSpray::TryLocalSpray(PlayerOwner);
	}
	if (!Crawler)
	{
		return;
	}
	// The emote wheel (2026-11-30, Zoe: "hold b and drag a direction on the wheel"): hold the key, flick the mouse toward a
	// slice, let go to play it. Letting go in the middle plays nothing. The camera does not turn while the wheel is up.
	{
		const FKey WheelKey = DCCControls::Get(DCCControls::Reactions);
		const bool bDown = WheelKey.IsValid() && PlayerOwner->IsInputKeyDown(WheelKey);
		if (bDown && !bEmoteWheelHeld)
		{
			bEmoteWheelHeld = true;
			EmoteWheelCursor = FVector2D::ZeroVector;
			Crawler->OpenEmoteWheel();
			PlayerOwner->SetIgnoreLookInput(true);
		}
		else if (bDown && bEmoteWheelHeld)
		{
			float DX = 0.0f, DY = 0.0f;
			PlayerOwner->GetInputMouseDelta(DX, DY);
			EmoteWheelCursor += FVector2D(DX, DY) * 7.0f;
			if (EmoteWheelCursor.Size() > 250.0f)
			{
				EmoteWheelCursor = EmoteWheelCursor.GetSafeNormal() * 250.0f;
			}
			Crawler->SetEmoteMenuIndex(EmoteWheelPick(Crawler));
		}
		else if (!bDown && bEmoteWheelHeld)
		{
			bEmoteWheelHeld = false;
			PlayerOwner->ResetIgnoreLookInput();
			if (Crawler->IsEmoteMenuOpen())
			{
				Crawler->SetEmoteMenuIndex(EmoteWheelPick(Crawler));
				Crawler->ConfirmEmote();
			}
		}
	}
	for (uint8 n = 0; n < 8; ++n)
	{
		if (Pressed(uint8(DCCControls::QuickReact1 + n)))
		{
			Crawler->Server_RequestReaction(uint8(n + 1));
		}
	}
}

float ADCCHUD::DrawSettingsTab(float X, float Y, ADCCCharacterBase* Crawler)
{
	if (SettingsChoices.Num() != DCCReactions::MomentCount * 2)
	{
		SettingsChoices = DCCReactions::LoadChoices();
	}
	const float Row = 24.0f;
	// A raised button that is also a click target.
	auto Button = [this, Row](float BX, float BY, float W, const FString& Label, const FString& Command, bool bHot)
	{
		AddUiHitBox(FVector2D(BX, BY), FVector2D(W, Row - 4.0f), FName(*(FString(TEXT("Set|")) + Command)), true, 3);
		// The look's own colours (Steel since 2026-11-28): an accent edge, the accent filled when it is the pick.
		const DCCLook::FLook& K = DCCLook::Get();
		DrawRect(bHot ? K.Accent : FLinearColor(K.Accent.R, K.Accent.G, K.Accent.B, 0.35f), BX - 1.0f, BY - 1.0f, W + 2.0f, Row - 2.0f);
		DrawRect(bHot ? K.Accent : K.Card, BX, BY, W, Row - 4.0f);
		DrawText(Label, bHot ? FLinearColor(0.05f, 0.04f, 0.03f) : BodyColour, BX + 6.0f, BY + 1.0f);
	};

	DrawText(TEXT("VOLUME"), HeadingColour, X, Y);
	Y += LineHeight;
	{
		const int32 Volume = VolumeIndex();
		const TCHAR* Names[] = { TEXT("OFF"), TEXT("LOW"), TEXT("MED"), TEXT("HIGH"), TEXT("FULL") };
		for (int32 i = 0; i < 5; ++i)
		{
			Button(X + i * 88.0f, Y, 80.0f, Names[i], FString::Printf(TEXT("Vol|%d"), i), Volume == i);
		}
	}
	Y += Row + 4.0f;

	DrawText(TEXT("LOOK"), HeadingColour, X, Y);
	Y += LineHeight;
	{
		const int32 Style = UiStyle();
		const TCHAR* Names[] = { TEXT("GLASS"), TEXT("NEON"), TEXT("BROADCAST"), TEXT("STEEL") };
		for (int32 i = 0; i < 4; ++i)
		{
			Button(X + i * 100.0f, Y, 94.0f, Names[i], FString::Printf(TEXT("Style|%d"), i), Style == i);
		}
	}
	Y += Row + 4.0f;

	DrawText(TEXT("MENU SIZE"), HeadingColour, X, Y);
	Y += LineHeight;
	{
		const int32 Size = MenuSizeIndex();
		const TCHAR* Names[] = { TEXT("SMALL"), TEXT("NORMAL"), TEXT("LARGE"), TEXT("HUGE") };
		for (int32 i = 0; i < 4; ++i)
		{
			Button(X + i * 104.0f, Y, 96.0f, Names[i], FString::Printf(TEXT("MenuSize|%d"), i), Size == i);
		}
	}
	Y += Row + 4.0f;

	DrawText(TEXT("KEYS"), HeadingColour, X, Y);
	Y += LineHeight;
	DrawText(TEXT("Click a key, then press the new one (Esc cancels)."), DimColour, X, Y);
	Y += LineHeight + 2.0f;
	for (uint8 a = 0; a < DCCControls::Count; ++a)
	{
		if (!DCCControls::IsLive(a))
		{
			continue;
		}
		const bool bSetting = CapturingAction == a;
		const FKey Key = DCCControls::Get(a);
		// Quick reactions with no key stay out of the way until asked for (2026-11-21: eight empty rows pushed the rest
		// of the page off the bottom).
		if (a >= DCCControls::QuickReact1 && !Key.IsValid() && !bSetting && !bShowAllQuickKeys)
		{
			continue;
		}
		DrawText(DCCControls::Name(a), BodyColour, X, Y + 1.0f);
		Button(X + 300.0f, Y, 92.0f, bSetting ? FString(TEXT("press a key")) : Key.IsValid() ? Key.GetDisplayName().ToString() : FString(TEXT("-")),
			FString::Printf(TEXT("Key|%d"), a), bSetting);
		if (Key.IsValid() && a >= DCCControls::QuickReact1)
		{
			Button(X + 400.0f, Y, 24.0f, TEXT("x"), FString::Printf(TEXT("Clear|%d"), a), false);
		}
		Y += Row;
	}

	Button(X, Y, 220.0f, bShowAllQuickKeys ? FString(TEXT("Hide unused quick reactions")) : FString(TEXT("Set keys for quick reactions")), TEXT("QuickAll|0"), false);
	Y += Row;

	if (MenuColumn2X > 0.0f)
	{
		X = MenuColumn2X; // inside the Steel window: reactions and the rest in the second column
		Y = MenuColumnTopY;
	}
	else
	{
		Y += SectionGap;
	}
	DrawText(TEXT("REACTIONS"), HeadingColour, X, Y);
	Y += LineHeight;
	DrawText(TEXT("What pops over your head, and what you do, when..."), DimColour, X, Y);
	Y += LineHeight + 2.0f;
	const TArray<DCCReactions::FMove>& Moves = DCCReactions::Moves();
	for (uint8 m = 0; m < DCCReactions::MomentCount; ++m)
	{
		const uint8 Bubble = SettingsChoices[m * 2];
		const uint8 Move = SettingsChoices[m * 2 + 1];
		DrawText(DCCReactions::MomentName(m), BodyColour, X, Y + 1.0f);
		Button(X + 140.0f, Y, 120.0f, Bubble == DCCReactions::None ? FString(TEXT("no bubble")) : FString(TEXT("      ")) + DCCReactions::Info(Bubble).Name,
			FString::Printf(TEXT("Bub|%d"), m), false);
		if (UTexture2D* Icon = DCCReactions::Icon(Bubble))
		{
			DrawTexture(Icon, X + 143.0f, Y - 2.0f, 22.0f, 22.0f, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor::White, BLEND_Translucent);
		}
		Button(X + 268.0f, Y, 156.0f, Moves.IsValidIndex(Move) ? FString(Moves[Move].Name) : FString(TEXT("?")), FString::Printf(TEXT("Move|%d"), m), false);
		Y += Row;
	}
	Y += 6.0f;
	Button(X, Y, 150.0f, TEXT("Reset to defaults"), TEXT("Reset|0"), false);
	Y += Row;

	// Tools that used to sit in the menu's top row (2026-11-21): the pose bench, and the event feed's look.
	Y += SectionGap;
	DrawText(TEXT("MORE"), HeadingColour, X, Y);
	Y += LineHeight + 2.0f;
	const FString FeedLabel = FString::Printf(TEXT("Feed: %s"), FeedVisibility == EDCCFeedVisibility::Pinned ? TEXT("shown")
		: FeedVisibility == EDCCFeedVisibility::Minimized ? TEXT("small") : TEXT("hidden"));
	const FString LogLabel = FString::Printf(TEXT("Log: %s"), *GetFeedFilterLabel().ToLower());
	float BX = X;
	for (const TPair<FString, FString>& B : { TPair<FString, FString>(TEXT("Pose bench"), TEXT("Bench")),
		TPair<FString, FString>(FeedLabel, TEXT("Feed")), TPair<FString, FString>(LogLabel, TEXT("Log")),
		TPair<FString, FString>(bShowCredits ? TEXT("Hide credits") : TEXT("Credits"), TEXT("Credits")) })
	{
		float TW = 0.0f, TH = 0.0f;
		GetTextSize(B.Key, TW, TH);
		const float BW = TW + 16.0f;
		DrawRect(FLinearColor(0.30f, 0.32f, 0.42f, 0.7f), BX, Y - 1.0f, BW, LineHeight + 2.0f);
		DrawRect(FLinearColor(0.05f, 0.06f, 0.10f, 0.95f), BX + 1.0f, Y, BW - 2.0f, LineHeight);
		DrawText(B.Key, BodyColour, BX + 8.0f, Y);
		AddUiHitBox(FVector2D(BX, Y - 1.0f), FVector2D(BW, LineHeight + 2.0f), FName(*(FString(TEXT("Quick|")) + B.Value)), true, 2);
		BX += BW + 6.0f;
	}
	Y += Row;
	if (bShowCredits)
	{
		static TArray<FString> CreditLines;
		static bool bLoaded = false;
		if (!bLoaded)
		{
			bLoaded = true;
			const FString Path = FPaths::ProjectContentDir() / TEXT("DCC/Credits/credits.json");
			FString Text;
			TSharedPtr<FJsonObject> Root;
			if (FFileHelper::LoadFileToString(Text, *Path)
				&& FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) && Root.IsValid())
			{
				const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
				if (Root->TryGetArrayField(TEXT("lines"), Arr))
				{
					for (const TSharedPtr<FJsonValue>& Value : *Arr)
					{
						const FString Line = Value.IsValid() ? Value->AsString() : FString();
						if (!Line.IsEmpty())
						{
							CreditLines.Add(Line);
						}
					}
				}
			}
			if (CreditLines.IsEmpty())
			{
				CreditLines.Add(TEXT("Dungeon Crawler Denver"));
				CreditLines.Add(TEXT("Fab library packs. See each pack folder for its license."));
			}
		}
		for (const FString& Line : CreditLines)
		{
			DrawText(Line, BodyColour, X, Y);
			Y += LineHeight;
		}
	}
	return Y;
}

void ADCCHUD::HandleSettingsClick(const FString& Command)
{
	FString Kind, Arg;
	if (!Command.Split(TEXT("|"), &Kind, &Arg))
	{
		Kind = Command;
	}
	const int32 Index = FCString::Atoi(*Arg);
	if (Kind == TEXT("MenuSize"))
	{
		SetMenuSize(Index);
		return;
	}
	if (Kind == TEXT("Vol"))
	{
		SetVolume(Index, GetWorld());
		return;
	}
	if (Kind == TEXT("QuickAll"))
	{
		bShowAllQuickKeys = !bShowAllQuickKeys;
		return;
	}
	ADCCCharacterBase* Crawler = GetOwningCrawler();
	auto SendChoices = [this, Crawler]()
	{
		DCCReactions::SaveChoices(SettingsChoices);
		if (Crawler)
		{
			Crawler->Server_SetReactionChoices(SettingsChoices);
		}
	};
	if (Kind == TEXT("Key") && Index >= 0 && Index < DCCControls::Count)
	{
		CapturingAction = CapturingAction == Index ? -1 : Index;
	}
	else if (Kind == TEXT("Clear") && Index >= 0 && Index < DCCControls::Count)
	{
		DCCControls::Set(uint8(Index), FKey());
	}
	else if ((Kind == TEXT("Bub") || Kind == TEXT("Move")) && Index >= 0 && Index < DCCReactions::MomentCount
		&& SettingsChoices.Num() == DCCReactions::MomentCount * 2)
	{
		// Each click moves on to the next choice, round to "none" and back.
		const bool bBubble = Kind == TEXT("Bub");
		uint8& Value = SettingsChoices[Index * 2 + (bBubble ? 0 : 1)];
		const int32 Options = bBubble ? int32(DCCReactions::Count) : DCCReactions::Moves().Num();
		Value = uint8((Value + 1) % Options);
		SendChoices();
		// A preview of the bubble you just picked.
		if (Crawler && bBubble && Value != DCCReactions::None)
		{
			Crawler->Server_RequestReaction(Value);
		}
	}
	else if (Kind == TEXT("Style"))
	{
		SetUiStyle(Index);
		ShowNotice(Index == 1
			? NSLOCTEXT("DCC", "UiNeon", "Neon Arcade.")
			: Index == 2
			? NSLOCTEXT("DCC", "UiBroadcast", "Broadcast.")
			: Index == 3
			? NSLOCTEXT("DCC", "UiSteel", "Steel.")
			: NSLOCTEXT("DCC", "UiCrystal", "System glass."));
	}
	else if (Kind == TEXT("Reset"))
	{
		for (uint8 a = 0; a < DCCControls::Count; ++a)
		{
			DCCControls::Set(a, DCCControls::Default(a));
		}
		SettingsChoices.Reset();
		for (uint8 m = 0; m < DCCReactions::MomentCount; ++m)
		{
			const DCCReactions::FChoice Default = DCCReactions::DefaultFor(m);
			SettingsChoices.Add(Default.Bubble);
			SettingsChoices.Add(Default.Move);
		}
		SendChoices();
		ShowNotice(NSLOCTEXT("DCC", "SettingsReset", "Keys and reactions are back to how they started."));
	}
}

// ---- The Den's vote strip (2026-11-16) ---------------------------------------------------------------------------

// ---- The summoning tubes (2026-11-17, Arcade/DCCSummons.h) ----------------------------------------------------------

void ADCCHUD::SetScratchOpen(bool bOpen)
{
	if (bScratchOpen == bOpen)
	{
		return;
	}
	bScratchOpen = bOpen;
	if (PlayerOwner)
	{
		// Scratching is a held mouse button; it must not swing the camera round.
		PlayerOwner->SetIgnoreLookInput(bOpen);
	}
	ApplyCursorForOpenPanels();
}

void ADCCHUD::ClaimScratchCard()
{
	if (bScratchClaimSent)
	{
		return;
	}
	bScratchClaimSent = true;
	if (ADCCCharacterBase* Me = GetOwningCrawler())
	{
		if (Me->HasAuthority())
		{
			Me->Server_CasinoAction_Implementation(7, 0);
		}
		else
		{
			Me->Server_CasinoAction(7, 0);
		}
	}
}

void ADCCHUD::DrawScratchCard(ADCCCasinoCascade* Casino, ADCCCharacterBase* Crawler)
{
	const FDCCScratchNet* Card = (Casino && Crawler) ? Casino->CardFor(Crawler->GetPlayerState()) : nullptr;
	if (!Card || Card->Cells.Num() != 9 || !Canvas || !GEngine || !PlayerOwner)
	{
		SetScratchOpen(false);
		return;
	}
	if (Card->Serial != ScratchSerialSeen)
	{
		ScratchSerialSeen = Card->Serial;
		if (!Card->bClaimed)
		{
			FMemory::Memzero(ScratchMask, sizeof(ScratchMask));
			bScratchClaimSent = false;
			SetScratchOpen(true);
		}
	}
	if (!bScratchOpen)
	{
		return;
	}

	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();
	UFont* Large = GEngine->GetLargeFont();
	constexpr float Cell = 112.0f;
	constexpr float Gap = 10.0f;
	constexpr float PanelW = 420.0f;
	constexpr float PanelH = 560.0f;
	const float PX = (Canvas->SizeX - PanelW) * 0.5f;
	const float PY = (Canvas->SizeY - PanelH) * 0.5f;
	const FLinearColor Gold(1.0f, 0.78f, 0.25f);

	DrawRect(Gold, PX - 3.0f, PY - 3.0f, PanelW + 6.0f, PanelH + 6.0f);
	DrawRect(FLinearColor(0.05f, 0.16f, 0.15f, 0.98f), PX, PY, PanelW, PanelH);
	float TW = 0.0f, TH = 0.0f;
	GetTextSize(TEXT("MOTHER LODE"), TW, TH, Large, 1.4f);
	DrawText(TEXT("MOTHER LODE"), Gold, PX + (PanelW - TW) * 0.5f, PY + 14.0f, Large, 1.4f);
	const TCHAR* Rule = TEXT("Rub all nine. Three alike pays that many gold.");
	GetTextSize(Rule, TW, TH, Small, 1.0f);
	DrawText(Rule, FLinearColor(0.85f, 0.95f, 0.9f), PX + (PanelW - TW) * 0.5f, PY + 58.0f, Small, 1.0f);

	// The coating comes off under a held left button, a brush at a time.
	float MX = -1.0f, MY = -1.0f;
	const bool bRubbing = PlayerOwner->GetMousePosition(MX, MY) && PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton);
	const float GX = PX + (PanelW - (Cell * 3.0f + Gap * 2.0f)) * 0.5f;
	const float GY = PY + 86.0f;
	const float Patch = Cell / 4.0f;
	int32 Revealed = 0;
	for (int32 c = 0; c < 9; ++c)
	{
		const float CX = GX + (c % 3) * (Cell + Gap);
		const float CY = GY + (c / 3) * (Cell + Gap);
		if (bRubbing && MX > CX - 20.0f && MX < CX + Cell + 20.0f && MY > CY - 20.0f && MY < CY + Cell + 20.0f)
		{
			for (int32 p = 0; p < 16; ++p)
			{
				const float Cx = CX + ((p % 4) + 0.5f) * Patch;
				const float Cy = CY + ((p / 4) + 0.5f) * Patch;
				if (FMath::Square(Cx - MX) + FMath::Square(Cy - MY) < FMath::Square(26.0f))
				{
					ScratchMask[c] |= uint16(1u << p);
				}
			}
		}
		if (FMath::CountBits(ScratchMask[c]) >= 11)
		{
			ScratchMask[c] = 0xFFFF; // most of it off: the rest flakes away
		}
		const bool bOpen = ScratchMask[c] == 0xFFFF;
		Revealed += bOpen ? 1 : 0;
		const int32 Amount = ADCCCasinoCascade::CardAmount(Card->Cells[c]);
		const bool bWinner = Card->Prize > 0 && Amount == Card->Prize;
		// Under the coating: a nugget of ore and its number.
		DrawRect(FLinearColor(0.30f, 0.18f, 0.08f), CX, CY, Cell, Cell);
		DrawRect(FLinearColor(0.85f, 0.62f, 0.18f), CX + 30.0f, CY + 24.0f, Cell - 60.0f, Cell - 56.0f);
		const FString Number = FString::FromInt(Amount);
		GetTextSize(Number, TW, TH, Large, 1.5f);
		DrawText(Number, FLinearColor(0.15f, 0.06f, 0.02f), CX + (Cell - TW) * 0.5f, CY + (Cell - TH) * 0.5f - 4.0f, Large, 1.5f);
		GetTextSize(TEXT("gold"), TW, TH, Small, 0.8f);
		DrawText(TEXT("gold"), FLinearColor(1.0f, 0.9f, 0.7f), CX + (Cell - TW) * 0.5f, CY + Cell - 20.0f, Small, 0.8f);
		// The silver still on it.
		for (int32 p = 0; p < 16; ++p)
		{
			if (ScratchMask[c] & (1u << p))
			{
				continue;
			}
			const float Shade = 0.62f + 0.08f * float((p * 7 + c * 3) % 4) / 3.0f;
			DrawRect(FLinearColor(Shade, Shade, Shade + 0.04f), CX + (p % 4) * Patch, CY + (p / 4) * Patch, Patch + 0.5f, Patch + 0.5f);
		}
		if (Revealed == 9 || bOpen)
		{
			if (bWinner && bOpen)
			{
				const float B = 3.0f;
				DrawRect(Gold, CX - B, CY - B, Cell + B * 2.0f, B);
				DrawRect(Gold, CX - B, CY + Cell, Cell + B * 2.0f, B);
				DrawRect(Gold, CX - B, CY, B, Cell);
				DrawRect(Gold, CX + Cell, CY, B, Cell);
			}
		}
	}

	// The result, once every cell is open. The server already knows; this is when it pays.
	const float RY = GY + Cell * 3.0f + Gap * 2.0f + 14.0f;
	if (Revealed == 9)
	{
		ClaimScratchCard();
		const FString Result = Card->Prize > 0
			? FString::Printf(TEXT("THREE %dS!   +%d gold"), int32(Card->Prize), int32(Card->Prize))
			: FString(TEXT("No three alike."));
		GetTextSize(Result, TW, TH, Medium, 1.2f);
		DrawText(Result, Card->Prize > 0 ? Gold : FLinearColor(0.8f, 0.85f, 0.85f), PX + (PanelW - TW) * 0.5f, RY, Medium, 1.2f);
	}

	// Two buttons: rub the lot off at once, and put it away.
	auto CardButton = [&](float X, float W, const FString& Label, const TCHAR* Box)
	{
		const float BY = PY + PanelH - 52.0f;
		DrawRect(FLinearColor(0.35f, 0.28f, 0.10f), X, BY, W, 36.0f);
		DrawRect(FLinearColor(0.10f, 0.08f, 0.04f), X + 2.0f, BY + 2.0f, W - 4.0f, 32.0f);
		float LW = 0.0f, LH = 0.0f;
		GetTextSize(Label, LW, LH, Medium, 1.0f);
		DrawText(Label, Gold, X + (W - LW) * 0.5f, BY + (36.0f - LH) * 0.5f, Medium, 1.0f);
		AddUiHitBox(FVector2D(X, BY), FVector2D(W, 36.0f), FName(Box), true, 5);
	};
	if (Revealed < 9)
	{
		CardButton(PX + 30.0f, 170.0f, TEXT("SCRATCH ALL"), TEXT("Card|All"));
	}
	CardButton(PX + PanelW - 200.0f, 170.0f, Revealed < 9 ? FString(TEXT("LATER")) : FString(TEXT("DONE")), TEXT("Card|Close"));
}

void ADCCHUD::ToggleSummonPanel(int32 Tube)
{
	SummonTube = SummonTube == Tube ? -1 : Tube;
	ApplyCursorForOpenPanels();
}

void ADCCHUD::ShowSummonResult(FName Friend, uint8 Tier, uint8 Variant, const FString& WeaponName)
{
	// Shown as the friend lands at the bottom of the tube (about 1.5 s), so the tube gets to be the reveal.
	// Game time, not the wall clock: while an ad renders, the wall clock runs many times slower than the game.
	FSummonBanner Banner;
	Banner.Friend = Friend;
	Banner.Tier = Tier;
	Banner.Variant = Variant;
	Banner.Weapon = WeaponName;
	Banner.At = GetWorld() ? GetWorld()->GetTimeSeconds() + 1.45 : 0.0;
	SummonBanners.Add(Banner);
	if (SummonBanners.Num() > 8)
	{
		SummonBanners.RemoveAt(0);
	}
}

void ADCCHUD::DrawSummonBanner()
{
	if (!Canvas || !GetWorld())
	{
		return;
	}
	UFont* Medium = GEngine->GetMediumFont();
	UFont* Large = GEngine->GetLargeFont();
	// The reveal banner: the friend's name in their rarity's colour, then what kind of pull it was.
	// The newest banner whose friend has landed.
	const double Now = GetWorld()->GetTimeSeconds();
	const FSummonBanner* Shown = nullptr;
	for (const FSummonBanner& B : SummonBanners)
	{
		if (B.At <= Now) { Shown = &B; }
	}
	const float Age = Shown ? float(Now - Shown->At) : -1.0f;
	if (Shown && Age < 5.0f)
	{
		const FName SummonFriend = Shown->Friend;
		const uint8 SummonTier = Shown->Tier;
		const uint8 SummonVariant = Shown->Variant;
		const FString& SummonWeapon = Shown->Weapon;
		const FLinearColor C = DCCSummons::TierColour(SummonTier);
		const float A = FMath::Clamp(Age / 0.25f, 0.0f, 1.0f) * FMath::Clamp((5.0f - Age) / 0.6f, 0.0f, 1.0f);
		const float Pop = Age < 0.18f ? FMath::Lerp(1.6f, 1.0f, Age / 0.18f) : 1.0f;
		const FString Name = SummonFriend.ToString().ToUpper();
		const bool bShinyCard = SummonVariant == DCCSummons::Shiny;
		const bool bShadowCard = SummonVariant == DCCSummons::Shadow;
		float NW = 0.0f, NH = 0.0f;
		GetTextSize(Name, NW, NH, Large, 2.2f * Pop);
		const float BY = Canvas->SizeY * 0.2f;
		const float CW = 620.0f, CX = Canvas->SizeX * 0.5f - CW * 0.5f, CY = BY - 18.0f, CH = NH + 74.0f;
		const float NX = (Canvas->SizeX - NW) * 0.5f;
		FString Line = FString(DCCSummons::TierName(SummonTier)).ToUpper();
		if (!SummonWeapon.IsEmpty()) { Line += FString::Printf(TEXT("   armed with %s"), *SummonWeapon); }

		if (bShinyCard)
		{
			// A Shiny card (2026-11-17, Zoe: "make the name card for those variants appropriately themed"): warm gold,
			// a double gold rim that pulses, a glint sweeping across it, the name glowing, stars twinkling round it.
			const float Pulse = 0.65f + 0.35f * FMath::Sin(Age * 7.0f);
			DrawRect(FLinearColor(0.20f, 0.13f, 0.02f, 0.86f * A), CX, CY, CW, CH);
			DrawRect(FLinearColor(1.0f, 0.82f, 0.30f, 0.95f * A * Pulse), CX, CY, CW, 5.0f);
			DrawRect(FLinearColor(1.0f, 0.82f, 0.30f, 0.95f * A * Pulse), CX, CY + CH - 5.0f, CW, 5.0f);
			DrawRect(FLinearColor(1.0f, 0.95f, 0.75f, 0.6f * A), CX, CY + 8.0f, CW, 1.0f);
			DrawRect(FLinearColor(1.0f, 0.95f, 0.75f, 0.6f * A), CX, CY + CH - 9.0f, CW, 1.0f);
			// The glint: a bright band crossing the card every 1.2 s.
			const float Sweep = FMath::Fmod(Age, 1.2f) / 1.2f;
			for (int32 k = 0; k < 6; ++k)
			{
				DrawRect(FLinearColor(1.0f, 1.0f, 0.9f, 0.10f * A * (1.0f - k / 6.0f)), CX + Sweep * (CW + 120.0f) - 120.0f + k * 8.0f, CY, 8.0f, CH);
			}
			// The name, with a gold glow behind it.
			for (int32 k = 0; k < 8; ++k)
			{
				const FVector2D O = FVector2D(FMath::Cos(k * PI / 4.0f), FMath::Sin(k * PI / 4.0f)) * 3.0f;
				DrawText(Name, FLinearColor(1.0f, 0.75f, 0.2f, 0.35f * A), NX + O.X, BY + O.Y, Large, 2.2f * Pop);
			}
			DrawText(Name, FLinearColor(1.0f, 0.97f, 0.82f, A), NX, BY, Large, 2.2f * Pop);
			// Twinkling four-pointed stars round the name.
			for (int32 k = 0; k < 10; ++k)
			{
				const float Twinkle = FMath::Max(0.0f, FMath::Sin(Age * 6.0f + k * 1.9f));
				const float SX = CX + 24.0f + FMath::Fmod(k * 157.0f, CW - 48.0f);
				const float SY = CY + 10.0f + FMath::Fmod(k * 37.0f, CH - 20.0f);
				const float L = 4.0f + 9.0f * Twinkle;
				DrawRect(FLinearColor(1.0f, 0.96f, 0.8f, A * Twinkle), SX - L, SY - 1.0f, L * 2.0f, 2.0f);
				DrawRect(FLinearColor(1.0f, 0.96f, 0.8f, A * Twinkle), SX - 1.0f, SY - L, 2.0f, L * 2.0f);
			}
			Line = TEXT("*  S H I N Y  *   ") + Line;
			float LW = 0.0f, LH = 0.0f;
			GetTextSize(Line, LW, LH, Medium, 1.0f);
			DrawText(Line, FLinearColor(1.0f, 0.86f, 0.4f, A), (Canvas->SizeX - LW) * 0.5f, BY + NH + 8.0f, Medium, 1.0f);
		}
		else if (bShadowCard)
		{
			// A Shadow card: near black, a violet edge, scanlines, and the name glitching in red and blue.
			DrawRect(FLinearColor(0.012f, 0.0f, 0.025f, 0.92f * A), CX, CY, CW, CH);
			DrawRect(FLinearColor(0.55f, 0.2f, 1.0f, 0.9f * A), CX, CY, 4.0f, CH);
			DrawRect(FLinearColor(0.55f, 0.2f, 1.0f, 0.9f * A), CX + CW - 4.0f, CY, 4.0f, CH);
			DrawRect(FLinearColor(0.55f, 0.2f, 1.0f, 0.5f * A), CX, CY + CH - 2.0f, CW, 2.0f);
			for (float Y = CY; Y < CY + CH; Y += 5.0f)
			{
				DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.35f * A), CX, Y, CW, 2.0f);
			}
			// The glitch: the name doubled in magenta and cyan, jumping a little every few frames.
			const float Jit = FMath::Sin(FMath::FloorToFloat(Age * 14.0f) * 12.9898f) * 4.0f;
			DrawText(Name, FLinearColor(1.0f, 0.1f, 0.6f, 0.65f * A), NX - 4.0f + Jit, BY, Large, 2.2f * Pop);
			DrawText(Name, FLinearColor(0.1f, 0.9f, 1.0f, 0.55f * A), NX + 4.0f - Jit, BY + 1.0f, Large, 2.2f * Pop);
			DrawText(Name, FLinearColor(0.82f, 0.74f, 1.0f, A), NX, BY, Large, 2.2f * Pop);
			Line = TEXT("//  S H A D O W  //   ") + Line;
			float LW = 0.0f, LH = 0.0f;
			GetTextSize(Line, LW, LH, Medium, 1.0f);
			DrawText(Line, FLinearColor(0.72f, 0.5f, 1.0f, A), (Canvas->SizeX - LW) * 0.5f, BY + NH + 8.0f, Medium, 1.0f);
		}
		else
		{
			DrawRect(FLinearColor(0.02f, 0.01f, 0.04f, 0.72f * A), CX, CY, CW, CH);
			DrawRect(FLinearColor(C.R, C.G, C.B, 0.9f * A), CX, CY, CW, 4.0f);
			DrawText(Name, FLinearColor(C.R, C.G, C.B, A), NX, BY, Large, 2.2f * Pop);
			float LW = 0.0f, LH = 0.0f;
			GetTextSize(Line, LW, LH, Medium, 1.0f);
			DrawText(Line, FLinearColor(1.0f, 0.95f, 0.85f, A), (Canvas->SizeX - LW) * 0.5f, BY + NH + 8.0f, Medium, 1.0f);
		}
	}

}

void ADCCHUD::DrawSummon(const ADCCArcadeLobby* Lobby)
{
	ADCCCharacterBase* Me = GetOwningCrawler();
	if (!Lobby || !Me || !Canvas || !GetWorld())
	{
		return;
	}
	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();
	UFont* Large = GEngine->GetLargeFont();
	const int32 Podium = Lobby->PodiumNear(Me->GetActorLocation());
	const int32 Tickets = Me->Wallet ? Me->Wallet->Tickets : 0;
	const int32 FreePulls = Me->Wallet ? Me->Wallet->FreePulls : 0;
	if (SummonTube >= 0 && Podium != SummonTube)
	{
		ToggleSummonPanel(SummonTube); // walked away
	}

	DrawSummonBanner();

	// Standing at a podium with the panel closed: say how.
	if (Podium >= 0 && SummonTube < 0)
	{
		const FString Prompt = FreePulls > 0
			? FString::Printf(TEXT("E: SUMMON A FRIEND   (%d FREE)"), FreePulls)
			: FString::Printf(TEXT("E: SUMMON A FRIEND   (%d gold)"), DCCSummons::Price);
		float PW = 0.0f, PH = 0.0f;
		GetTextSize(Prompt, PW, PH, Medium, 1.0f);
		const float PX = (Canvas->SizeX - PW) * 0.5f, PY = Canvas->SizeY * 0.62f;
		DrawRect(FLinearColor(0.02f, 0.02f, 0.05f, 0.8f), PX - 16.0f, PY - 8.0f, PW + 32.0f, PH + 16.0f);
		DrawText(Prompt, FLinearColor(1.0f, 0.86f, 0.55f), PX, PY, Medium, 1.0f);
	}
	if (SummonTube < 0)
	{
		return;
	}

	// The panel: the odds, your tickets, your allies, and the button.
	const FString MyName = Me->GetPlayerState() ? Me->GetPlayerState()->GetPlayerName() : FString();
	const TArray<FName>& Friends = DCCSession::Roster();
	const TArray<float> Odds = DCCSummons::FriendOdds(Lobby->FriendTiers, MyName);
	int32 MyAllies = 0;
	for (TActorIterator<ADCCSummonedAlly> It(GetWorld()); It; ++It)
	{
		MyAllies += It->SummonerName == MyName && It->IsAlive() ? 1 : 0;
	}
	// The panel is as wide as its longest line, so a wider font can never push text past the edge.
	const FString ShinyLine = FString::Printf(TEXT("SHADOW (EPIC) %.0f%%:  dark, with lit edges.     SHINY (LEGENDARY) %.0f%%:  glowing gold."),
		DCCSummons::ShadowChance * 100.0f, DCCSummons::ShinyChance(0) * 100.0f);
	const FString ArmedLine = TEXT("Both come down wearing decent gear: a weapon and a piece of armour.");
	const FString AlliesLine = FString::Printf(TEXT("Allies with you: %d of %d. They follow you into every game, until they go down."), MyAllies, DCCSummons::MaxAllies);
	float W = 520.0f;
	for (const FString& L : { ShinyLine, ArmedLine, AlliesLine })
	{
		float LW = 0.0f, LH = 0.0f;
		GetTextSize(L, LW, LH, Small, 1.0f);
		W = FMath::Max(W, LW + 40.0f);
	}
	const float Row = 22.0f;
	const float H = 302.0f + Row + Friends.Num() * Row;
	const float X = (Canvas->SizeX - W) * 0.5f, Y0 = (Canvas->SizeY - H) * 0.5f;
	DrawRect(FLinearColor(1.0f, 0.75f, 0.25f, 0.8f), X - 2.0f, Y0 - 2.0f, W + 4.0f, H + 4.0f);
	DrawRect(FLinearColor(0.05f, 0.03f, 0.08f, 0.96f), X, Y0, W, H);
	float Y = Y0 + 14.0f;
	DrawText(FString::Printf(TEXT("F.I.A.T.  -  FRIEND IN A TUBE  -  TUBE %d"), SummonTube + 1), FLinearColor(1.0f, 0.8f, 0.4f), X + 18.0f, Y, Medium, 1.0f);
	Y += 30.0f;
	DrawText(FreePulls > 0
		? FString::Printf(TEXT("%d free pulls.  %d gold a pull.  You have %d."), FreePulls, DCCSummons::Price, Tickets)
		: FString::Printf(TEXT("%d gold a pull.  You have %d."), DCCSummons::Price, Tickets), BodyColour, X + 18.0f, Y, Small, 1.0f);
	Y += Row;
	DrawText(AlliesLine, DimColour, X + 18.0f, Y, Small, 1.0f);
	Y += Row + 8.0f;
	DrawText(TEXT("WHO MIGHT COME DOWN   (everyone is just as likely)"), HeadingColour, X + 18.0f, Y, Small, 1.0f);
	Y += Row;
	for (int32 i = 0; i < Friends.Num(); ++i)
	{
		const bool bMe = Friends[i].ToString() == MyName;
		const FLinearColor C = bMe ? DimColour : BodyColour;
		DrawRect(FLinearColor(C.R, C.G, C.B, 0.85f), X + 18.0f, Y + 4.0f, 8.0f, 12.0f);
		DrawText(Friends[i].ToString(), C, X + 34.0f, Y, Small, 1.0f);
		DrawText(bMe ? FString(TEXT("(you)")) : FString::Printf(TEXT("%.1f%%"), Odds.IsValidIndex(i) ? Odds[i] * 100.0f : 0.0f), BodyColour, X + 200.0f, Y, Small, 1.0f);
		Y += Row;
	}
	Y += 4.0f;
	DrawText(ShinyLine, DimColour, X + 18.0f, Y, Small, 1.0f);
	Y += Row;
	DrawText(ArmedLine, DimColour, X + 18.0f, Y, Small, 1.0f);
	Y += Row + 12.0f;

	// The buttons.
	const double Real = GetWorld()->GetRealTimeSeconds();
	const bool bCan = (FreePulls > 0 || Tickets >= DCCSummons::Price) && MyAllies < DCCSummons::MaxAllies && !Lobby->IsTubeBusy(SummonTube);
	const FString Go = MyAllies >= DCCSummons::MaxAllies ? FString(TEXT("YOUR PARTY IS FULL"))
		: Lobby->IsTubeBusy(SummonTube) ? FString(TEXT("THE TUBE IS BUSY"))
		: FreePulls > 0 ? FString::Printf(TEXT("SUMMON  -  FREE  (%d LEFT)"), FreePulls)
		: Tickets < DCCSummons::Price ? FString::Printf(TEXT("NEED %d GOLD"), DCCSummons::Price)
		: FString::Printf(TEXT("SUMMON  -  %d GOLD"), DCCSummons::Price);
	const float BW = 300.0f, BH = 40.0f;
	const float BX = X + 18.0f;
	const float Pulse = bCan ? 0.75f + 0.25f * FMath::Sin(Real * 5.0) : 0.3f;
	DrawRect(FLinearColor(1.0f, 0.75f, 0.25f, Pulse), BX, Y, BW, BH);
	DrawRect(FLinearColor(0.12f, 0.06f, 0.16f, 1.0f), BX + 2.0f, Y + 2.0f, BW - 4.0f, BH - 4.0f);
	float GW = 0.0f, GH = 0.0f;
	GetTextSize(Go, GW, GH, Medium, 1.0f);
	DrawText(Go, bCan ? FLinearColor(1.0f, 0.88f, 0.55f) : DimColour, BX + (BW - GW) * 0.5f, Y + (BH - GH) * 0.5f, Medium, 1.0f);
	if (bCan)
	{
		AddUiHitBox(FVector2D(BX, Y), FVector2D(BW, BH), TEXT("Summon|Go"), true, 4);
	}
	const float CX = X + W - 18.0f - 150.0f;
	DrawRect(FLinearColor(0.4f, 0.4f, 0.5f, 0.8f), CX, Y, 150.0f, BH);
	DrawRect(FLinearColor(0.08f, 0.08f, 0.12f, 1.0f), CX + 2.0f, Y + 2.0f, 146.0f, BH - 4.0f);
	float CW = 0.0f, CH = 0.0f;
	GetTextSize(TEXT("CLOSE"), CW, CH, Medium, 1.0f);
	DrawText(TEXT("CLOSE"), BodyColour, CX + (150.0f - CW) * 0.5f, Y + (BH - CH) * 0.5f, Medium, 1.0f);
	AddUiHitBox(FVector2D(CX, Y), FVector2D(150.0f, BH), TEXT("Summon|Close"), true, 4);

	// The ten-pull (2026-11-22): ten for the price of nine, one Rare or better guaranteed, keep what you like.
	Y += BH + 12.0f;
	const bool bCanTen = (FreePulls >= 10 || Tickets >= DCCSummons::TenPrice) && MyAllies < DCCSummons::MaxAllies;
	const FString Ten = MyAllies >= DCCSummons::MaxAllies ? FString(TEXT("TEN-PULL  (party full)"))
		: FreePulls >= 10 ? FString(TEXT("TEN-PULL  -  FREE  -  1 SHADOW OR SHINY"))
		: Tickets < DCCSummons::TenPrice ? FString::Printf(TEXT("TEN-PULL  -  NEED %d GOLD"), DCCSummons::TenPrice)
		: FString::Printf(TEXT("TEN-PULL  -  %d GOLD  -  1 SHADOW OR SHINY"), DCCSummons::TenPrice);
	const float TW = W - 36.0f;
	const float TenPulse = bCanTen ? 0.7f + 0.3f * FMath::Sin(Real * 3.3) : 0.3f;
	DrawRect(FLinearColor(0.78f, 0.38f, 1.0f, TenPulse), BX, Y, TW, BH);
	DrawRect(FLinearColor(0.10f, 0.04f, 0.16f, 1.0f), BX + 2.0f, Y + 2.0f, TW - 4.0f, BH - 4.0f);
	float TenW = 0.0f, TenH = 0.0f;
	GetTextSize(Ten, TenW, TenH, Medium, 1.0f);
	DrawText(Ten, bCanTen ? FLinearColor(0.92f, 0.78f, 1.0f) : DimColour, BX + (TW - TenW) * 0.5f, Y + (BH - TenH) * 0.5f, Medium, 1.0f);
	if (bCanTen)
	{
		AddUiHitBox(FVector2D(BX, Y), FVector2D(TW, BH), TEXT("Summon|Ten"), true, 4);
	}
	if (MyAllies > 0)
	{
		Y += BH + 8.0f;
		DrawRect(FLinearColor(0.45f, 0.28f, 0.28f, 0.9f), BX, Y, TW, 32.0f);
		DrawRect(FLinearColor(0.12f, 0.05f, 0.06f, 1.0f), BX + 2.0f, Y + 2.0f, TW - 4.0f, 28.0f);
		DrawText(TEXT("SEND ALLIES HOME"), FLinearColor(1.0f, 0.75f, 0.7f), BX + 12.0f, Y + 6.0f, Small, 1.0f);
		AddUiHitBox(FVector2D(BX, Y), FVector2D(TW, 32.0f), TEXT("Summon|Dismiss"), true, 4);
	}
}

void ADCCHUD::ShowSummonTen(const TArray<FName>& Friends, const TArray<uint8>& Tiers, const TArray<uint8>& Variants, const TArray<FString>& Weapons, int32 Slots)
{
	TenFriends = Friends;
	TenTiers = Tiers;
	TenVariants = Variants;
	TenWeapons = Weapons;
	TenSlots = FMath::Max(0, Slots);
	TenKeep.Init(false, Friends.Num());
	TenOpenedAt = GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.0;
	bTenOpen = Friends.Num() > 0;
	ApplyCursorForOpenPanels();
}

void ADCCHUD::DrawSummonTen()
{
	if (!bTenOpen || !Canvas || !GetWorld())
	{
		return;
	}
	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();
	const double Real = GetWorld()->GetRealTimeSeconds();
	const float Age = float(Real - TenOpenedAt);
	const int32 N = TenFriends.Num();
	const float CardW = 168.0f, CardH = 150.0f, Gap = 12.0f;
	const int32 PerRow = 5;
	const float W = PerRow * CardW + (PerRow - 1) * Gap + 48.0f;
	const float H = 2 * CardH + Gap + 170.0f;
	const float X = (Canvas->SizeX - W) * 0.5f, Y0 = (Canvas->SizeY - H) * 0.5f;
	DrawRect(FLinearColor(0.78f, 0.38f, 1.0f, 0.85f), X - 2.0f, Y0 - 2.0f, W + 4.0f, H + 4.0f);
	DrawRect(FLinearColor(0.04f, 0.02f, 0.07f, 0.97f), X, Y0, W, H);
	float Y = Y0 + 14.0f;
	DrawText(TEXT("F.I.A.T.  -  TEN IN THE TUBE"), FLinearColor(0.92f, 0.78f, 1.0f), X + 24.0f, Y, Medium, 1.0f);
	Y += 28.0f;
	int32 Chosen = 0;
	for (const bool b : TenKeep) { Chosen += b ? 1 : 0; }
	DrawText(FString::Printf(TEXT("Click who stays. You have room for %d. Everyone you leave evaporates."), TenSlots), BodyColour, X + 24.0f, Y, Small, 1.0f);
	Y += 30.0f;

	for (int32 i = 0; i < N; ++i)
	{
		// The cards flip in one after another, a beat apart.
		const float Reveal = FMath::Clamp((Age - i * 0.12f) / 0.25f, 0.0f, 1.0f);
		if (Reveal <= 0.0f)
		{
			continue;
		}
		const int32 Col = i % PerRow, RowIndex = i / PerRow;
		const float CX = X + 24.0f + Col * (CardW + Gap);
		const float CY = Y + RowIndex * (CardH + Gap);
		const uint8 Tier = TenTiers.IsValidIndex(i) ? TenTiers[i] : 0;
		const uint8 Variant = TenVariants.IsValidIndex(i) ? TenVariants[i] : 0;
		const FLinearColor C = DCCSummons::TierColour(Tier);
		const bool bKeep = TenKeep.IsValidIndex(i) && TenKeep[i];
		const float Glow = Tier >= 2 ? 0.75f + 0.25f * FMath::Sin(Real * 4.0 + i) : 1.0f;
		DrawRect(FLinearColor(C.R, C.G, C.B, (bKeep ? 1.0f : 0.55f) * Reveal * Glow), CX - 2.0f, CY - 2.0f, CardW + 4.0f, CardH + 4.0f);
		const FLinearColor Face = Variant == DCCSummons::Shadow ? FLinearColor(0.01f, 0.0f, 0.03f, Reveal)
			: Variant == DCCSummons::Shiny ? FLinearColor(0.2f, 0.13f, 0.02f, Reveal)
			: FLinearColor(0.07f, 0.05f, 0.1f, Reveal);
		DrawRect(bKeep ? FLinearColor(0.16f, 0.12f, 0.2f, Reveal) : Face, CX, CY, CardW, CardH);
		DrawText(TenFriends[i].ToString().ToUpper(), FLinearColor(C.R, C.G, C.B, Reveal), CX + 10.0f, CY + 10.0f, Medium, 1.0f);
		DrawText(FString(DCCSummons::TierName(Tier)).ToUpper(), FLinearColor(1.0f, 0.95f, 0.85f, Reveal), CX + 10.0f, CY + 40.0f, Small, 1.0f);
		if (Variant != DCCSummons::Plain)
		{
			DrawText(Variant == DCCSummons::Shiny ? TEXT("* SHINY *") : TEXT("// SHADOW //"),
				Variant == DCCSummons::Shiny ? FLinearColor(1.0f, 0.86f, 0.4f, Reveal) : FLinearColor(0.72f, 0.5f, 1.0f, Reveal), CX + 10.0f, CY + 60.0f, Small, 1.0f);
		}
		if (TenWeapons.IsValidIndex(i) && !TenWeapons[i].IsEmpty())
		{
			DrawText(TEXT("armed:"), DimColour, CX + 10.0f, CY + 82.0f, Small, 1.0f);
			DrawText(TenWeapons[i].Left(22), BodyColour, CX + 10.0f, CY + 98.0f, Small, 1.0f);
		}
		DrawText(bKeep ? TEXT("KEEPING") : TEXT("click to keep"), bKeep ? FLinearColor(0.5f, 1.0f, 0.6f, Reveal) : DimColour, CX + 10.0f, CY + CardH - 22.0f, Small, 1.0f);
		AddUiHitBox(FVector2D(CX, CY), FVector2D(CardW, CardH), FName(*FString::Printf(TEXT("Ten|%d"), i)), true, 5);
	}

	// The button.
	const float BY = Y + 2 * CardH + Gap + 24.0f;
	const float BW = 420.0f, BH = 44.0f;
	const float BX = X + (W - BW) * 0.5f;
	const FString Label = Chosen > 0
		? FString::Printf(TEXT("KEEP %d, EVAPORATE %d"), Chosen, N - Chosen)
		: FString(TEXT("KEEP NOBODY, EVAPORATE ALL TEN"));
	DrawRect(FLinearColor(0.78f, 0.38f, 1.0f, 0.75f + 0.25f * FMath::Sin(Real * 4.0)), BX, BY, BW, BH);
	DrawRect(FLinearColor(0.12f, 0.05f, 0.18f, 1.0f), BX + 2.0f, BY + 2.0f, BW - 4.0f, BH - 4.0f);
	float LW = 0.0f, LH = 0.0f;
	GetTextSize(Label, LW, LH, Medium, 1.0f);
	DrawText(Label, FLinearColor(0.95f, 0.85f, 1.0f), BX + (BW - LW) * 0.5f, BY + (BH - LH) * 0.5f, Medium, 1.0f);
	AddUiHitBox(FVector2D(BX, BY), FVector2D(BW, BH), TEXT("Ten|Keep"), true, 5);
}

void ADCCHUD::DrawDenStrip(const ADCCArcadeLobby* Lobby)
{
	if (!Lobby || !Canvas)
	{
		return;
	}
	if (!Lobby->UsesVotePads())
	{
		if (Lobby->CountdownLine.IsEmpty() || !GEngine)
		{
			return;
		}
		UFont* Small = GEngine->GetSmallFont();
		float W = 0.0f, H = 0.0f;
		GetTextSize(Lobby->CountdownLine, W, H, Small, 1.0f);
		DrawText(Lobby->CountdownLine, FLinearColor(1.0f, 0.86f, 0.45f), (Canvas->SizeX - W) * 0.5f, 120.0f, Small, 1.0f);
		return;
	}
	const TArray<DCCArcade::FGame>& Games = DCCArcade::Games();
	const int32 N = Games.Num();
	const float Tile = 52.0f, Gap = 18.0f;
	const float Total = N * Tile + (N - 1) * Gap;
	const float X0 = (Canvas->SizeX - Total) * 0.5f;
	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();
	const bool bCountdown = !Lobby->CountdownLine.IsEmpty();
	const float PanelH = Tile + 52.0f + (bCountdown ? 22.0f : 0.0f);
	// It comes down from off the top while anyone is on a pad (or a game is about to start) and rolls back up when
	// they all step off (2026-11-16).
	const bool bWanted = Lobby->IsSomeoneOnAPad() || bCountdown;
	DenStripShown = FMath::FInterpConstantTo(DenStripShown, bWanted ? 1.0f : 0.0f, GetWorld() ? GetWorld()->DeltaRealTimeSeconds : 0.016f, 3.0f);
	if (DenStripShown <= 0.0f)
	{
		return;
	}
	const float Eased = FMath::SmoothStep(0.0f, 1.0f, DenStripShown);
	const float Y0 = 112.0f - (112.0f + PanelH) * (1.0f - Eased); // 112: its resting place, under the health bar
	DrawRect(FLinearColor(0.02f, 0.015f, 0.04f, 0.62f), X0 - 18.0f, Y0 - 28.0f, Total + 36.0f, PanelH);
	DrawRect(Lobby->Accent, X0 - 18.0f, Y0 - 28.0f, Total + 36.0f, 2.0f);
	{
		const FString Head = TEXT("PICK THE NEXT GAME  -  stand on its pad");
		float W = 0.0f, H = 0.0f;
		GetTextSize(Head, W, H, Small, 1.0f);
		DrawText(Head, DimColour, (Canvas->SizeX - W) * 0.5f, Y0 - 22.0f, Small, 1.0f);
	}
	const float Pulse = 0.65f + 0.35f * FMath::Sin(GetWorld() ? GetWorld()->GetRealTimeSeconds() * 4.0f : 0.0f);
	for (int32 i = 0; i < N; ++i)
	{
		const DCCArcade::FGame& Game = Games[i];
		const float X = X0 + i * (Tile + Gap);
		const int32 Players = Lobby->PadVotes.IsValidIndex(i) ? Lobby->PadVotes[i] : 0;
		const bool bOpen = DCCArcade::IsSeriesOpen(PlayerOwner ? PlayerOwner->PlayerState : nullptr, Game.Id);
		// The leading game glows.
		if (i == Lobby->LeadingPad)
		{
			DrawRect(Game.Colour * Pulse, X - 3.0f, Y0 - 3.0f, Tile + 6.0f, Tile + 6.0f);
		}
		if (UTexture2D* Logo = DCCGameLogos::Logo(Game.Id, Game.Colour))
		{
			DrawTexture(Logo, X, Y0, Tile, Tile, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor(1.0f, 1.0f, 1.0f, !bOpen ? 0.35f : Players > 0 || Lobby->LeadingPad < 0 ? 1.0f : 0.55f), BLEND_Translucent);
		}
		float W = 0.0f, H = 0.0f;
		if (!bOpen)
		{
			const FString Lock = TEXT("LOCKED");
			GetTextSize(Lock, W, H, Small, 0.8f);
			DrawText(Lock, FLinearColor(1.0f, 0.45f, 0.4f), X + (Tile - W) * 0.5f, Y0 + Tile + 4.0f, Small, 0.8f);
		}
		else
		{
			const FString Count = FString::FromInt(Players);
			GetTextSize(Count, W, H, Medium, 1.0f);
			DrawText(Count, Players > 0 ? FLinearColor(1.0f, 0.86f, 0.45f) : DimColour, X + (Tile - W) * 0.5f, Y0 + Tile + 3.0f, Medium, 1.0f);
		}
	}
	if (bCountdown)
	{
		float W = 0.0f, H = 0.0f;
		GetTextSize(Lobby->CountdownLine, W, H, Small, 1.0f);
		DrawText(Lobby->CountdownLine, FLinearColor(1.0f, 0.86f, 0.45f), (Canvas->SizeX - W) * 0.5f, Y0 + Tile + 26.0f, Small, 1.0f);
	}
}

void ADCCHUD::DrawXpStrip(ADCCCharacterBase* Crawler)
{
	UDCCStatsComponent* Stats = Crawler ? Crawler->Stats.Get() : nullptr;
	if (!Stats || !Canvas || !GEngine || !GetWorld() || DCCArcade::IsFrontDoor(GetWorld()))
	{
		return;
	}
	const double Now = GetWorld()->GetRealTimeSeconds();
	// The gain since last frame, for a short "+120 XP" flash. A level-up resets the bar, so count across it.
	if (XpStripLastLevel >= 0 && (Stats->Level != XpStripLastLevel || Stats->ExperiencePoints != XpStripLastXp))
	{
		const int32 Gain = Stats->Level > XpStripLastLevel ? Stats->ExperiencePoints + 1 : Stats->ExperiencePoints - XpStripLastXp;
		if (Gain > 0)
		{
			XpStripGain = Now - XpStripGainAt < 2.5 ? XpStripGain + Gain : Gain;
			XpStripGainAt = Now;
		}
	}
	XpStripLastLevel = Stats->Level;
	XpStripLastXp = Stats->ExperiencePoints;

	UFont* Small = GEngine->GetSmallFont();
	const float W = FMath::Min(560.0f, Canvas->SizeX * 0.44f), H = 6.0f;
	const float X = (Canvas->SizeX - W) * 0.5f, Y = Canvas->SizeY - 13.0f;
	const float Fill = Stats->IsAtMaxLevel() ? 1.0f : Stats->GetExperienceFraction();
	const bool bFresh = Now - XpStripGainAt < 2.5;
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), X - 2.0f, Y - 2.0f, W + 4.0f, H + 4.0f);
	DrawRect(FLinearColor(0.16f, 0.13f, 0.06f, 0.85f), X, Y, W, H);
	DrawRect(bFresh ? FLinearColor(1.0f, 0.9f, 0.45f) : FLinearColor(0.9f, 0.72f, 0.25f), X, Y, W * Fill, H);

	const FString Left = FString::Printf(TEXT("LV %d"), Stats->Level);
	const FString Right = Stats->IsAtMaxLevel() ? FString(TEXT("MAX")) : FString::Printf(TEXT("%d / %d XP"), Stats->ExperiencePoints, Stats->ExperienceToNextLevel);
	float LW = 0.0f, LH = 0.0f, RW = 0.0f, RH = 0.0f;
	GetTextSize(Left, LW, LH, Small, 1.0f);
	GetTextSize(Right, RW, RH, Small, 1.0f);
	DrawText(Left, FLinearColor(1.0f, 0.85f, 0.4f), X - LW - 10.0f, Y - LH * 0.5f + H * 0.5f, Small, 1.0f);
	DrawText(Right, FLinearColor(0.85f, 0.82f, 0.75f, 0.85f), X + W + 10.0f, Y - RH * 0.5f + H * 0.5f, Small, 1.0f);
	if (bFresh && XpStripGain > 0)
	{
		const FString Gain = FString::Printf(TEXT("+%d XP"), XpStripGain);
		float GW = 0.0f, GH = 0.0f;
		GetTextSize(Gain, GW, GH, Small, 1.0f);
		const float Rise = float(Now - XpStripGainAt) * 8.0f;
		DrawText(Gain, FLinearColor(1.0f, 0.92f, 0.5f, FMath::Clamp(2.5f - float(Now - XpStripGainAt), 0.0f, 1.0f)),
			X + W * Fill - GW * 0.5f, Y - GH - 4.0f - Rise, Small, 1.0f);
	}
	const int32 PerksWaiting = DCCClassPerks::Unpicked(Crawler);
	// Sealed loot boxes and unclaimed achievement rewards get a red dot here too (2026-12-05), the same dot the menu's
	// ACHIEVEMENTS tab and LOOT BOXES button wear, so a player knows to press Tab at all.
	int32 Sealed = 0;
	if (Crawler->Inventory)
	{
		for (uint8 Tier = 1; Tier < uint8(EDCCLootBoxTier::MAX); ++Tier)
		{
			Sealed += Crawler->Inventory->GetLootBoxCount(EDCCLootBoxTier(Tier));
		}
	}
	int32 Unclaimed = 0;
	if (Crawler->Achievements)
	{
		TArray<FName> Pending;
		Crawler->Achievements->GetPendingRewardIds(Pending);
		Unclaimed = Pending.Num();
	}
	if (Stats->GetUnspentStatPoints() + PerksWaiting + Sealed + Unclaimed > 0)
	{
		const int32 StatPoints = Stats->GetUnspentStatPoints();
		FString Note = StatPoints > 0 ? FString::Printf(TEXT("%d STAT POINT%s"), StatPoints, StatPoints == 1 ? TEXT("") : TEXT("S")) : FString();
		auto Add = [&Note](const FString& Part) { Note += (Note.IsEmpty() ? TEXT("") : TEXT("  +  ")) + Part; };
		if (PerksWaiting > 0) { Add(TEXT("PERK READY")); }
		if (Unclaimed > 0) { Add(FString::Printf(TEXT("%d REWARD%s"), Unclaimed, Unclaimed == 1 ? TEXT("") : TEXT("S"))); }
		if (Sealed > 0) { Add(FString::Printf(TEXT("%d LOOT BOX%s"), Sealed, Sealed == 1 ? TEXT("") : TEXT("ES"))); }
		Note += TEXT("  [Tab]");
		float NX = X + W + 20.0f + RW;
		float NW = 0.0f, NH = 0.0f;
		GetTextSize(Note, NW, NH, Small, 1.0f);
		if (Sealed + Unclaimed > 0)
		{
			const float Dot = FMath::Max(8.0f, NH * 0.55f);
			DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.9f), NX - 1.0f, Y + H * 0.5f - Dot * 0.5f - 1.0f, Dot + 2.0f, Dot + 2.0f);
			DrawRect(FLinearColor(0.95f, 0.12f, 0.12f), NX, Y + H * 0.5f - Dot * 0.5f, Dot, Dot);
			NX += Dot + 8.0f;
		}
		DrawText(Note, FLinearColor(0.45f, 1.0f, 0.55f, 0.75f + 0.25f * FMath::Sin(float(Now) * 4.0f)),
			NX, Y - RH * 0.5f + H * 0.5f, Small, 1.0f);
	}
}

// ---- the HUD through Slate (UI/DCCHudPaint.h) -------------------------------------------------------------------

void ADCCHUD::EnsureHudPaint()
{
	if (HudPaint.IsValid() || !PlayerOwner || !PlayerOwner->IsLocalController())
	{
		return;
	}
	ULocalPlayer* LP = PlayerOwner->GetLocalPlayer();
	if (!LP || !LP->ViewportClient || !FSlateApplication::IsInitialized())
	{
		return;
	}
	HudPaint = SNew(SDCCHudPaint);
	// Under every menu widget (the sheet is 40, the shop 62), over the 3D view.
	LP->ViewportClient->AddViewportWidgetContent(HudPaint.ToSharedRef(), -10);
}

void ADCCHUD::PostRender()
{
	EnsureHudPaint();
	HudRecording.Reset();
	CanvasOnlyDepth = 0;
	Super::PostRender();
	if (bLootScreenOpen)
	{
		HudRecording.Reset(); // the loot box screen is drawn on the Canvas, under this layer: keep it clear
	}
	if (HudPaint.IsValid())
	{
		HudPaint->Publish(MoveTemp(HudRecording));
		HudRecording.Reset();
	}
}

bool ADCCHUD::IsPaintingThroughSlate() const
{
	return HudPaint.IsValid() && CanvasOnlyDepth == 0 && Canvas != nullptr;
}

void ADCCHUD::DrawRect(FLinearColor RectColor, float ScreenX, float ScreenY, float ScreenW, float ScreenH)
{
	if (!IsPaintingThroughSlate())
	{
		AHUD::DrawRect(RectColor, ScreenX, ScreenY, ScreenW, ScreenH);
		return;
	}
	if (RectColor.A <= 0.001f || ScreenW <= 0.0f || ScreenH <= 0.0f)
	{
		return;
	}
	const DCCLook::FLook& Look = DCCLook::Get();
	FDCCHudCmd& C = HudRecording.AddDefaulted_GetRef();
	C.Kind = FDCCHudCmd::KBox;
	C.Pos = FVector2f(ScreenX, ScreenY) * UiScale;
	C.Size = FVector2f(ScreenW, ScreenH) * UiScale;
	C.Colour = RectColor;
	const bool bFullScreen = Canvas && ScreenW >= Canvas->SizeX * 0.9f && ScreenH >= Canvas->SizeY * 0.9f;
	if (!bFullScreen && DCCHudPaint::IsPanel(RectColor, ScreenW, ScreenH))
	{
		// A panel: the look's window colour (keeping how see-through it was meant to be), rounded, with a fine edge.
		C.Colour = FLinearColor(Look.Fill.R, Look.Fill.G, Look.Fill.B, FMath::Min(0.96f, RectColor.A + 0.08f));
		C.Radius = Look.Radius * UiScale;
		C.Edge = FLinearColor(Look.Accent.R, Look.Accent.G, Look.Accent.B, 0.38f);
	}
	else if (ScreenW >= 6.0f && ScreenH >= 6.0f && !bFullScreen)
	{
		// Bars, chips and cards: softly rounded (pills for thin bars), never sharper than the look.
		C.Radius = FMath::Min(Look.Radius * 0.75f, FMath::Min(ScreenW, ScreenH) * 0.5f) * UiScale;
	}
}

void ADCCHUD::DrawStyledRect(const FLinearColor& Colour, float X, float Y, float W, float H, float Radius, const FLinearColor& Edge)
{
	if (!IsPaintingThroughSlate())
	{
		AHUD::DrawRect(Colour, X, Y, W, H);
		return;
	}
	FDCCHudCmd& C = HudRecording.AddDefaulted_GetRef();
	C.Kind = FDCCHudCmd::KBox;
	C.Pos = FVector2f(X, Y) * UiScale;
	C.Size = FVector2f(W, H) * UiScale;
	C.Colour = Colour;
	C.Radius = Radius * UiScale;
	C.Edge = Edge;
}

void ADCCHUD::DrawText(const FString& Text, FLinearColor TextColor, float ScreenX, float ScreenY, UFont* Font, float Scale, bool bScalePosition)
{
	if (!IsPaintingThroughSlate())
	{
		AHUD::DrawText(Text, TextColor, ScreenX, ScreenY, Font, Scale, bScalePosition);
		return;
	}
	if (Text.IsEmpty() || TextColor.A <= 0.001f)
	{
		return;
	}
	if (bScalePosition)
	{
		ScreenX *= Scale;
		ScreenY *= Scale;
	}
	DrawSlateText(Text, DCCHudPaint::FontFor(Font, Scale), TextColor, ScreenX, ScreenY, true);
}

void ADCCHUD::DrawSlateText(const FString& Text, const FSlateFontInfo& Font, const FLinearColor& Colour, float X, float Y, bool bShadow)
{
	if (Text.IsEmpty())
	{
		return;
	}
	if (!IsPaintingThroughSlate())
	{
		if (Canvas)
		{
			FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), Font, Colour);
			if (bShadow)
			{
				Item.EnableShadow(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f * Colour.A), FVector2D(1.0f, 1.0f));
			}
			Canvas->DrawItem(Item);
		}
		return;
	}
	FDCCHudCmd& C = HudRecording.AddDefaulted_GetRef();
	C.Kind = FDCCHudCmd::KText;
	C.Pos = FVector2f(X, Y) * UiScale;
	C.Colour = Colour;
	C.Text = Text;
	C.Font = Font;
	C.Font.Size = Font.Size * UiScale;
	C.bShadow = bShadow;
}

void ADCCHUD::GetTextSize(const FString& Text, float& OutWidth, float& OutHeight, UFont* Font, float Scale) const
{
	if (!IsPaintingThroughSlate())
	{
		AHUD::GetTextSize(Text, OutWidth, OutHeight, Font, Scale);
		return;
	}
	const FVector2D Size = DCCHudPaint::Measure(Text, DCCHudPaint::FontFor(Font, Scale));
	OutWidth = Size.X;
	OutHeight = Size.Y;
}

void ADCCHUD::DrawLine(float StartScreenX, float StartScreenY, float EndScreenX, float EndScreenY, FLinearColor LineColor, float LineThickness)
{
	if (!IsPaintingThroughSlate())
	{
		AHUD::DrawLine(StartScreenX, StartScreenY, EndScreenX, EndScreenY, LineColor, LineThickness);
		return;
	}
	FDCCHudCmd& C = HudRecording.AddDefaulted_GetRef();
	C.Kind = FDCCHudCmd::KLine;
	C.Pos = FVector2f(StartScreenX, StartScreenY) * UiScale;
	C.Size = FVector2f(EndScreenX, EndScreenY) * UiScale;
	C.Colour = LineColor;
	C.Radius = FMath::Max(1.0f, LineThickness) * UiScale;
}

void ADCCHUD::DrawTexture(UTexture* Texture, float ScreenX, float ScreenY, float ScreenW, float ScreenH, float TextureU, float TextureV,
	float TextureUWidth, float TextureVHeight, FLinearColor TintColor, EBlendMode BlendMode, float Scale, bool bScalePosition, float Rotation,
	FVector2D RotPivot)
{
	// Slate has no additive blend and no rotation here: those stay on the Canvas.
	if (!IsPaintingThroughSlate() || !Texture || BlendMode == BLEND_Additive || Rotation != 0.0f)
	{
		AHUD::DrawTexture(Texture, ScreenX, ScreenY, ScreenW, ScreenH, TextureU, TextureV, TextureUWidth, TextureVHeight, TintColor, BlendMode,
			Scale, bScalePosition, Rotation, RotPivot);
		return;
	}
	if (bScalePosition)
	{
		ScreenX *= Scale;
		ScreenY *= Scale;
	}
	FDCCHudCmd& C = HudRecording.AddDefaulted_GetRef();
	C.Kind = FDCCHudCmd::KImage;
	C.Pos = FVector2f(ScreenX, ScreenY) * UiScale;
	C.Size = FVector2f(ScreenW, ScreenH) * Scale * UiScale;
	C.Colour = TintColor;
	C.Brush.SetResourceObject(Texture);
	C.Brush.ImageSize = FVector2D(ScreenW, ScreenH);
	C.Brush.DrawAs = ESlateBrushDrawType::Image;
	C.Brush.SetUVRegion(FBox2f(FVector2f(TextureU, TextureV), FVector2f(TextureU + TextureUWidth, TextureV + TextureVHeight)));
}

// ---- The Mountain's cage stops: talking a rival crew out of the cage (2026-11-29) --------------------------------
// E at a stop a crew holds opens this (ADCCArcadeClimb::Use -> Client_OpenMineTalk). The roll and its result come back
// as a notice to everyone at the stop. The panel closes itself when you walk off or the crew stops holding the cage.
void ADCCHUD::DrawMineTalk()
{
	ADCCCharacterBase* Me = GetOwningCrawler();
	// The cage's seats (2026-12-03, Zoe): SEATS n/6 at the top of the screen whenever you are in the cage or at the shaft
	// beside it, green when it is empty through amber to red when it is full. The count is the server's (NPC riders included).
	if (Me && Canvas && GetWorld())
	{
		for (TActorIterator<ADCCArcadeClimb> It(GetWorld()); It; ++It)
		{
			if (It->NearCage(Me))
			{
				const int32 Cap = ADCCArcadeClimb::MineCageCapacity;
				const int32 Taken = FMath::Clamp(It->CageSeatsTaken(), 0, Cap);
				const float K = float(Taken) / float(Cap);
				const FLinearColor Col = K < 0.5f ? FMath::Lerp(FLinearColor(0.3f, 1.0f, 0.35f), FLinearColor(1.0f, 0.8f, 0.2f), K * 2.0f)
					: FMath::Lerp(FLinearColor(1.0f, 0.8f, 0.2f), FLinearColor(1.0f, 0.22f, 0.18f), (K - 0.5f) * 2.0f);
				FUiScaleScope Scale(this);
				UFont* Large = GEngine->GetLargeFont();
				const FString Line = FString::Printf(TEXT("CAGE SEATS  %d / %d%s"), Taken, Cap, Taken >= Cap ? TEXT("  FULL") : TEXT(""));
				float TW = 0.0f, TH = 0.0f;
				GetTextSize(Line, TW, TH, Large, 1.6f);
				const float X = Canvas->SizeX * 0.5f - TW * 0.5f, Y = Canvas->SizeY * 0.16f;
				DrawRect(FLinearColor(0.02f, 0.02f, 0.03f, 0.75f), X - 18.0f, Y - 8.0f, TW + 36.0f, TH + 16.0f);
				const float Pip = 18.0f, Gap = 8.0f, PX = Canvas->SizeX * 0.5f - (Cap * Pip + (Cap - 1) * Gap) * 0.5f;
				for (int32 i = 0; i < Cap; ++i)
				{
					DrawRect(i < Taken ? Col : FLinearColor(0.25f, 0.25f, 0.28f, 0.8f), PX + i * (Pip + Gap), Y + TH + 14.0f, Pip, Pip * 0.6f);
				}
				DrawText(Line, Col, X, Y, Large, 1.6f);
			}
			break;
		}
	}
	// And the same count as a plain n/6 over the car itself (2026-12-04, Zoe: "the stop should just have the number up above the
	// elevator like 1/6, 6/6"), green while there is room and red when full, readable from the landing as it pulls in.
	if (Me && Canvas && GetWorld() && PlayerOwner)
	{
		for (TActorIterator<ADCCArcadeClimb> It(GetWorld()); It; ++It)
		{
			const FVector Over = It->GetActorLocation() + FVector(0.0f, 0.0f, It->CageNow().Z + 380.0f);
			const float Dist = FVector::Dist(Me->GetActorLocation(), Over);
			FVector2D At;
			if ((It->NearCage(Me) || (Dist < 2500.0f && It->CageInService())) && PlayerOwner->ProjectWorldLocationToScreen(Over, At))
			{
				const int32 Cap = ADCCArcadeClimb::MineCageCapacity;
				const int32 Taken = FMath::Clamp(It->CageSeatsTaken(), 0, Cap);
				const FLinearColor Col = Taken >= Cap ? FLinearColor(1.0f, 0.2f, 0.16f) : FLinearColor(0.3f, 1.0f, 0.38f);
				UFont* Large = GEngine->GetLargeFont();
				const float Size = FMath::Clamp(900.0f / FMath::Max(Dist, 300.0f), 0.9f, 2.6f);
				const FString Line = FString::Printf(TEXT("%d/%d"), Taken, Cap);
				float TW = 0.0f, TH = 0.0f;
				GetTextSize(Line, TW, TH, Large, Size);
				DrawRect(FLinearColor(0.02f, 0.02f, 0.03f, 0.7f), At.X - TW * 0.5f - 10.0f, At.Y - TH * 0.5f - 4.0f, TW + 20.0f, TH + 8.0f);
				DrawText(Line, Col, At.X - TW * 0.5f, At.Y - TH * 0.5f, Large, Size);
			}
			break;
		}
	}
	UDCCWalletComponent* Wallet = Me ? Me->Wallet : nullptr;
	const ADCCArcadeClimb* Climb = nullptr;
	if (Wallet && Wallet->MineTalkGate >= 0 && GetWorld())
	{
		for (TActorIterator<ADCCArcadeClimb> It(GetWorld()); It; ++It)
		{
			Climb = *It;
			break;
		}
	}
	const int32 Gate = Wallet ? Wallet->MineTalkGate : -1;
	const bool bOpen = Climb && Canvas && Gate >= 0 && Climb->MineGateAtStop(Me) == Gate && Climb->MineCrewHolds(Gate);
	if (!bOpen)
	{
		if (Wallet)
		{
			Wallet->MineTalkGate = -1;
		}
		if (bMineCursor)
		{
			bMineCursor = false;
			ApplyCursorForOpenPanels();
		}
		return;
	}

	FUiScaleScope Scale(this);
	const float W = Canvas->SizeX, H = Canvas->SizeY;
	UFont* Large = GEngine->GetLargeFont();
	UFont* Small = GEngine->GetSmallFont();
	const FLinearColor Panel(0.03f, 0.02f, 0.015f, 0.92f);
	const FLinearColor Amber(1.0f, 0.68f, 0.25f);
	const FLinearColor Dim(0.82f, 0.78f, 0.72f);
	auto Centred = [this](const FString& Text, UFont* Font, const FLinearColor& Colour, float CX, float Y)
	{
		float TW = 0.0f, TH = 0.0f;
		GetTextSize(Text, TW, TH, Font, 1.0f);
		DrawText(Text, Colour, CX - TW * 0.5f, Y, Font, 1.0f);
	};

	// PERSUADE, three ways (2026-11-29, Zoe: "persuade -> bribe, charm, intimidate"), each with your own bonus on it.
	// Choice is what ADCCArcadeClimb::MineTalk takes: 0 intimidate, 1 charm, 2 bribe.
	struct FChoice { int32 Choice; FString Name; FString Line1; FString Line2; FLinearColor Colour; };
	const int32 DC = ADCCArcadeClimb::MineTalkDC(Gate);
	auto Signed = [](int32 V) { return V >= 0 ? FString::Printf(TEXT("+%d"), V) : FString::FromInt(V); };
	const int32 ChaMod = Me->Stats ? Me->Stats->GetAbilityModifier(EDCCAbility::Charisma) : 0;
	const int32 StrMod = Me->Stats ? Me->Stats->GetAbilityModifier(EDCCAbility::Strength) : 0;
	// Intimidation counts the crawlers standing with you, as the server does.
	int32 Backup = 0;
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
	{
		Backup += *It != Me && It->IsPlayerControlled() && It->IsAlive() && FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) < 900.0f ? 1 : 0;
	}
	// One person at a time (2026-12-06, Zoe): charm or pay whoever is at the front of the line; a stare-down is still the whole crew.
	const FString Front = Climb->MineLineFront.IsValidIndex(Gate) ? Climb->MineLineFront[Gate] : FString();
	const int32 Ahead = Climb->MineLineLeft.IsValidIndex(Gate) ? Climb->MineLineLeft[Gate] : 0;
	const FString Who = Front.IsEmpty() ? FString(TEXT("the one in front")) : Front;
	const FChoice Choices[] = {
		{ 2, TEXT("BRIBE"), FString::Printf(TEXT("%d gold to %s"), ADCCArcadeClimb::MineBribe(Gate), *Who), TEXT("Gives up their place"), FLinearColor(1.0f, 0.82f, 0.3f) },
		{ 1, FString::Printf(TEXT("CHARM  %s"), *Signed(ChaMod)), FString::Printf(TEXT("d20 %s (Charisma) vs %d"), *Signed(ChaMod), DC),
			FString::Printf(TEXT("%s steps aside"), *Who), FLinearColor(0.45f, 0.85f, 1.0f) },
		{ 0, FString::Printf(TEXT("INTIMIDATE  %s"), *Signed(StrMod + Backup)),
			Backup > 0 ? FString::Printf(TEXT("d20 %s (Strength) %s (crew) vs %d"), *Signed(StrMod), *Signed(Backup), DC)
				: FString::Printf(TEXT("d20 %s (Strength) vs %d"), *Signed(StrMod), DC),
			TEXT("The whole line. Fail and they fight"), FLinearColor(1.0f, 0.38f, 0.32f) },
	};
	float BW = 280.0f;
	for (const FChoice& Choice : Choices)
	{
		float TW = 0.0f, TH = 0.0f;
		GetTextSize(Choice.Line1, TW, TH, Small, 1.0f);
		BW = FMath::Max(BW, TW + 32.0f);
	}
	const float BH = 96.0f, Gap = 16.0f;
	const float TotalW = BW * 3.0f + Gap * 2.0f;
	const float X0 = (W - TotalW) * 0.5f, Y0 = H * 0.30f; // above Hiss's lower third and the tip line
	DrawStyledRect(Panel, X0 - 24.0f, Y0 - 70.0f, TotalW + 48.0f, BH + 136.0f, 12.0f, Amber);
	Centred(Ahead > 0 ? FString::Printf(TEXT("%d AHEAD OF YOU IN LINE  -  NEXT: %s"), Ahead, *Who.ToUpper()) : FString(TEXT("THE LINE FOR THE CAGE")),
		Large, Amber, W * 0.5f, Y0 - 58.0f);
	Centred(TEXT("Six to a cage. Talk them out of line one at a time: one charm each per crawler, or pay."), Small, Dim, W * 0.5f, Y0 - 26.0f);
	for (int32 i = 0; i < 3; ++i)
	{
		const float BX = X0 + i * (BW + Gap);
		const FLinearColor& C = Choices[i].Colour;
		DrawStyledRect(FLinearColor(C.R * 0.2f, C.G * 0.2f, C.B * 0.2f, 0.95f), BX, Y0, BW, BH, 10.0f, C);
		Centred(Choices[i].Name, Large, C, BX + BW * 0.5f, Y0 + 12.0f);
		Centred(Choices[i].Line1, Small, Dim, BX + BW * 0.5f, Y0 + 50.0f);
		Centred(Choices[i].Line2, Small, Dim, BX + BW * 0.5f, Y0 + 70.0f);
		AddUiHitBox(FVector2D(BX, Y0), FVector2D(BW, BH), FName(*FString::Printf(TEXT("Mine|%d"), Choices[i].Choice)), true, 200);
	}
	const float LW = 260.0f, LH = 34.0f, LX = (W - LW) * 0.5f, LY = Y0 + BH + 14.0f;
	DrawStyledRect(FLinearColor(0.1f, 0.1f, 0.1f, 0.9f), LX, LY, LW, LH, 8.0f, Dim);
	Centred(TEXT("WALK AWAY (fight them or wait)"), Small, Dim, W * 0.5f, LY + 9.0f);
	AddUiHitBox(FVector2D(LX, LY), FVector2D(LW, LH), FName(TEXT("Mine|9")), true, 200);

	if (!bMineCursor && PlayerOwner)
	{
		bMineCursor = true;
		PlayerOwner->bShowMouseCursor = true;
		PlayerOwner->bEnableClickEvents = true;
		PlayerOwner->bEnableMouseOverEvents = true;
	}
}


// The trade screen (2026-11-30, Zoe: "like a trade screen in fallout ... you can get a better rate, or see more of
// their items when you're closer"). Their goods on the left with a price and a BUY button, yours on the right with what
// they would pay and a SELL button. Closer shows more (their pack only at arm's length) and prices better.
void ADCCHUD::DrawTradePanel(ADCCCharacterBase* Crawler, ADCCCharacterBase* Subject, float X, float Y)
{
	constexpr float PanelW = 520.0f;
	const float Close = Crawler->TradeCloseness(Subject);
	const int32 Warm = Crawler->WarmthOf(Subject);
	UDCCEquipmentComponent* Theirs = Subject->Equipment;
	UDCCInventoryComponent* TheirPack = Subject->Inventory;
	UDCCInventoryComponent* MyPack = Crawler->Inventory;

	struct FLine { FName Id; FString Label; int32 Price; };
	TArray<FLine> Buy, Sell;
	static const TCHAR* SlotNames[] = { TEXT("Main"), TEXT("Off"), TEXT("Head"), TEXT("Body"), TEXT("Trinket"),
		TEXT("Back"), TEXT("Pauldrons"), TEXT("Numbers"), TEXT("Aura"), TEXT("Outfit") };
	static_assert(UE_ARRAY_COUNT(SlotNames) == int32(EDCCEquipmentSlot::MAX), "one name per equipment slot");
	int32 Hidden = 0;
	if (Theirs)
	{
		for (int32 Index = 0; Index < static_cast<int32>(EDCCEquipmentSlot::MAX); ++Index)
		{
			const FName Id = Theirs->GetEquippedId(static_cast<EDCCEquipmentSlot>(Index));
			FDCCEquipmentDef Def;
			if (Id.IsNone() || !Theirs->FindItem(Id, Def))
			{
				continue;
			}
			// Hands you can see from across the room; clothes and trinkets only from nearer.
			if (Close < 0.25f && Index > 1)
			{
				++Hidden;
				continue;
			}
			Buy.Add({ Id, FString::Printf(TEXT("%s (%s)"), *Def.DisplayName.ToString(), SlotNames[Index]), ADCCCharacterBase::TradeBuyPrice(Def.GoldValue, Close, Warm) });
		}
	}
	if (TheirPack)
	{
		for (const FDCCInventoryItem& Item : TheirPack->Items)
		{
			FDCCEquipmentDef Def;
			if (Item.EquipmentItemId.IsNone() || !Theirs || !Theirs->FindItem(Item.EquipmentItemId, Def))
			{
				continue;
			}
			if (Close < 0.6f)
			{
				++Hidden;
				continue;
			}
			Buy.Add({ Item.EquipmentItemId, FString::Printf(TEXT("%s (pack)"), *Def.DisplayName.ToString()), ADCCCharacterBase::TradeBuyPrice(Def.GoldValue, Close, Warm) });
		}
	}
	if (MyPack && Theirs)
	{
		for (const FDCCInventoryItem& Item : MyPack->Items)
		{
			FDCCEquipmentDef Def;
			if (!Item.EquipmentItemId.IsNone() && Theirs->FindItem(Item.EquipmentItemId, Def))
			{
				Sell.Add({ Item.EquipmentItemId, Def.DisplayName.ToString(), ADCCCharacterBase::TradeSellPrice(Def.GoldValue, Close, Warm) });
			}
		}
	}
	const int32 Rows = FMath::Max(Buy.Num(), Sell.Num());
	const float PanelH = (Rows + 6) * LineHeight + 58.0f;
	DrawPolishedPanel(X - 12.0f, Y - 12.0f, PanelW + 24.0f, PanelH + 8.0f);

	const FString Name = Subject->DisplayName.IsEmpty() ? Subject->GetActorNameOrLabel() : Subject->DisplayName.ToString();
	const FLinearColor Gold(1.0f, 0.78f, 0.22f);
	DrawText(TEXT("[ TRADE ]"), Gold, X, Y, GEngine->GetSmallFont(), 1.0f);
	Y += 18.0f;
	DrawText(Name.Left(Name.Find(TEXT("\n")) > 0 ? Name.Find(TEXT("\n")) : Name.Len()).ToUpper(), FLinearColor::White, X, Y, GEngine->GetMediumFont(), 1.1f);
	Y += 30.0f;
	DrawText(FString::Printf(TEXT("Your gold: %d     Closeness: %d%%     They think you're: %s"),
		Crawler->Stats ? Crawler->Stats->Gold : 0, FMath::RoundToInt(Close * 100.0f), *DCCDossier::StanceName(Warm)), DCCDossier::StanceColour(Warm), X, Y);
	Y += LineHeight + 6.0f;
	DrawText(TEXT("THEY HAVE"), Gold, X, Y, GEngine->GetSmallFont(), 1.0f);
	DrawText(TEXT("YOU HAVE"), Gold, X + PanelW * 0.5f + 10.0f, Y, GEngine->GetSmallFont(), 1.0f);
	DrawRect(FLinearColor(Gold.R, Gold.G, Gold.B, 0.45f), X, Y + 17.0f, PanelW, 1.0f);
	Y += LineHeight + 4.0f;

	auto Draw = [this, Gold](const FLine& Line, float RowX, float RowY, float W, bool bBuy)
	{
		// A row: the item on the left, its buttons on the right (BUY or SELL with the price, and STEAL on theirs).
		DrawRect(FLinearColor(0.07f, 0.09f, 0.15f, 0.9f), RowX - 3.0f, RowY - 1.0f, W, LineHeight - 2.0f);
		DrawRect(FLinearColor(Gold.R, Gold.G, Gold.B, 0.6f), RowX - 3.0f, RowY - 1.0f, 2.0f, LineHeight - 2.0f);
		DrawText(Line.Label.Left(15), BodyColour, RowX + 2.0f, RowY); // both sides have two buttons now
		const FString Deal = FString::Printf(TEXT("%s %dg"), bBuy ? TEXT("BUY") : TEXT("SELL"), Line.Price);
		AddUiHitBox(FVector2D(RowX + W - 94.0f, RowY), FVector2D(90.0f, LineHeight - 3.0f), FName(*FString::Printf(TEXT("Trade|%s|%s"), bBuy ? TEXT("B") : TEXT("S"), *Line.Id.ToString())), true, 2);
		DrawPolishedButton(RowX + W - 94.0f, RowY, 90.0f, LineHeight - 3.0f, Deal, Gold, true);
		if (bBuy)
		{
			// Or just take it: a coin flip, and whoever sees it remembers (DCCRivalDeeds).
			AddUiHitBox(FVector2D(RowX + W - 160.0f, RowY), FVector2D(62.0f, LineHeight - 3.0f), FName(*FString::Printf(TEXT("Trade|T|%s"), *Line.Id.ToString())), true, 3);
			DrawPolishedButton(RowX + W - 160.0f, RowY, 62.0f, LineHeight - 3.0f, TEXT("STEAL"), FLinearColor(1.0f, 0.45f, 0.35f), false);
		}
		else
		{
			// Or give it away (2026-12-07, Zoe: giving works whatever gold they have). Goodwill: they remember it.
			AddUiHitBox(FVector2D(RowX + W - 160.0f, RowY), FVector2D(62.0f, LineHeight - 3.0f), FName(*FString::Printf(TEXT("Trade|G|%s"), *Line.Id.ToString())), true, 3);
			DrawPolishedButton(RowX + W - 160.0f, RowY, 62.0f, LineHeight - 3.0f, TEXT("GIVE"), FLinearColor(0.45f, 0.9f, 0.55f), false);
		}
	};
	const float ColW = PanelW * 0.5f - 6.0f;
	for (int32 i = 0; i < Rows; ++i)
	{
		if (Buy.IsValidIndex(i)) { Draw(Buy[i], X, Y + i * LineHeight, ColW, true); }
		if (Sell.IsValidIndex(i)) { Draw(Sell[i], X + PanelW * 0.5f + 10.0f, Y + i * LineHeight, ColW, false); }
	}
	Y += FMath::Max(Rows, 1) * LineHeight;
	if (Buy.IsEmpty()) { DrawText(TEXT("(nothing you can see)"), DimColour, X, Y - LineHeight); }
	if (Hidden > 0)
	{
		DrawText(FString::Printf(TEXT("%d more you can't make out from here. Step closer."), Hidden), DimColour, X, Y + 4.0f);
		Y += LineHeight;
	}
	DrawText(TEXT("Esc closes. The Crawlers tab keeps what you learn."), DimColour, X, Y + 8.0f);
}

// An NPC's pockets (2026-12-04, Zoe: "it should look more similar to just pickpocketing a crawler. Right now it just shows their
// items in a text string"). The trade panel's look: a row per thing they carry, the purse last, each with a STEAL button. The
// roll is the server's (ADCCCharacterBase::Server_PickPocket): Dexterity against 12, or 17 when they are already wary of you.
// ---------------------------------------------------------------------------
// The party frame (2026-12-04, Zoe: "the classic but unintrusive 'see your party members and their current HP on a small
// menu on the screen'"). Left edge, a third of the way down: every other player, then your own followers (summoned allies
// and recruits). A name, a thin bar and the numbers; DOWN or OUT when they are. Hidden when you are alone or a menu is open.
// ---------------------------------------------------------------------------
void ADCCHUD::OpenPockets(ADCCDialogueNPC* Npc)
{
	PocketsNpc = Npc;
}

void ADCCHUD::DrawPartyFrame(ADCCCharacterBase* Me)
{
	if (!Canvas || !Me || !GetWorld() || !GEngine || WantsCursorNow())
	{
		return;
	}
	struct FRow { ADCCCharacterBase* Who; FString Name; bool bFollower; };
	TArray<FRow> Rows;
	const FString MyName = Me->GetPlayerState() ? Me->GetPlayerState()->GetPlayerName() : FString();
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
	{
		ADCCCharacterBase* C = *It;
		if (C == Me || !C->Stats)
		{
			continue;
		}
		if (C->GetPlayerState() && C->IsPlayerControlled())
		{
			Rows.Add({ C, C->GetPlayerState()->GetPlayerName(), false });
			continue;
		}
		const ADCCSummonedAlly* Summoned = Cast<ADCCSummonedAlly>(C);
		const ADCCEnemyCharacter* Recruit = Cast<ADCCEnemyCharacter>(C);
		const bool bMine = (Summoned && !MyName.IsEmpty() && Summoned->SummonerName == MyName)
			|| (Recruit && Recruit->PartyLeader == Me);
		if (bMine && C->IsAlive())
		{
			FString Name = C->DisplayName.ToString();
			int32 Cut = INDEX_NONE;
			if (Name.FindChar(TEXT('\n'), Cut)) { Name = Name.Left(Cut); }
			Rows.Add({ C, Name, true });
		}
	}
	if (Rows.IsEmpty())
	{
		return;
	}
	Rows.StableSort([](const FRow& A, const FRow& B) { return !A.bFollower && B.bFollower; });
	Rows.SetNum(FMath::Min(Rows.Num(), 8));

	UFont* Small = GEngine->GetSmallFont();
	const float W = 170.0f, RowH = 30.0f, BarH = 5.0f;
	const float X = 14.0f;
	float Y = Canvas->SizeY * 0.34f;
	DrawRect(FLinearColor(0.02f, 0.02f, 0.04f, 0.38f), X - 6.0f, Y - 6.0f, W + 12.0f, Rows.Num() * RowH + 8.0f);
	for (const FRow& R : Rows)
	{
		const UDCCStatsComponent* S = R.Who->Stats;
		const int32 Max = FMath::Max(1, S->MaxHitPoints);
		const int32 Cur = FMath::Clamp(S->CurrentHitPoints, 0, Max);
		const float F = float(Cur) / Max;
		const bool bDown = R.Who->IsDowned();
		const bool bOut = !bDown && !R.Who->IsAlive();
		const FLinearColor NameCol = bOut ? FLinearColor(0.55f, 0.55f, 0.58f, 0.8f)
			: R.bFollower ? FLinearColor(0.78f, 0.84f, 0.95f, 0.85f) : FLinearColor(0.96f, 0.94f, 0.9f, 0.95f);
		const FString Right = bDown ? FString(TEXT("DOWN")) : bOut ? FString(TEXT("OUT")) : FString::Printf(TEXT("%d/%d"), Cur, Max);
		DrawText(R.Name.Left(16), NameCol, X, Y, Small, 0.85f);
		float RW = 0.0f, RH = 0.0f;
		GetTextSize(Right, RW, RH, Small, 0.8f);
		DrawText(Right, bDown ? FLinearColor(1.0f, 0.5f, 0.35f) : FLinearColor(0.8f, 0.8f, 0.82f, 0.8f), X + W - RW, Y + 1.0f, Small, 0.8f);
		const float BY = Y + 18.0f;
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), X, BY, W, BarH);
		if (!bOut)
		{
			const FLinearColor Fill = bDown ? FLinearColor(0.9f, 0.3f, 0.2f)
				: FLinearColor::LerpUsingHSV(FLinearColor(0.9f, 0.22f, 0.16f), FLinearColor(0.3f, 0.85f, 0.38f), FMath::Clamp((F - 0.15f) / 0.6f, 0.0f, 1.0f));
			DrawRect(FLinearColor(Fill.R, Fill.G, Fill.B, 0.9f), X, BY, W * (bDown ? 1.0f : F), BarH);
		}
		Y += RowH;
	}
}

void ADCCHUD::DrawPocketsPanel(ADCCCharacterBase* Crawler)
{
	ADCCDialogueNPC* Npc = PocketsNpc.Get();
	if (!Npc)
	{
		PocketsNpc.Reset();
		return;
	}
	if (!Crawler || !Canvas || !GEngine || Npc->IsDead() || !Crawler->IsAlive()
		|| FVector::Dist(Crawler->GetActorLocation(), Npc->GetActorLocation()) > 600.0f
		|| (PlayerOwner && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)))
	{
		PocketsNpc.Reset();
		return;
	}
	constexpr float PanelW = 420.0f;
	const float X = Canvas->SizeX - 380.0f - PanelW - 40.0f;
	float Y = Canvas->SizeY * 0.5f - 200.0f;
	const FLinearColor Gold(1.0f, 0.78f, 0.22f);
	const FLinearColor Red(1.0f, 0.45f, 0.35f);

	struct FLine { FName Id; FString Label; FString Value; };
	TArray<FLine> Rows;
	for (const FName Item : Npc->Pockets)
	{
		FDCCEquipmentDef Def;
		const bool bKnown = Crawler->Equipment && Crawler->Equipment->FindItem(Item, Def);
		Rows.Add({ Item, bKnown ? Def.DisplayName.ToString() : Item.ToString(), bKnown ? FString::Printf(TEXT("~%dg"), Def.GoldValue) : FString() });
	}
	if (Npc->PocketGold > 0)
	{
		Rows.Add({ FName(TEXT("Gold")), Npc->PocketGold > 50 ? TEXT("Purse (fat)") : TEXT("Purse (a little cash)"), FString() });
	}

	const bool bWary = Npc->IsWaryOf(Crawler);
	const int32 Mod = Crawler->Stats ? Crawler->Stats->GetAbilityModifier(EDCCAbility::Dexterity) : 0;
	const int32 Difficulty = bWary ? 17 : 12;
	const int32 Odds = FMath::Clamp(FMath::RoundToInt((21 - (Difficulty - Mod)) / 20.0f * 100.0f), 5, 100);
	const float PanelH = (FMath::Max(Rows.Num(), 1) + 6) * LineHeight + 58.0f;
	DrawPolishedPanel(X - 12.0f, Y - 12.0f, PanelW + 24.0f, PanelH + 8.0f);

	DrawText(TEXT("[ POCKETS ]"), Red, X, Y, GEngine->GetSmallFont(), 1.0f);
	AddUiHitBox(FVector2D(X + PanelW - 70.0f, Y - 4.0f), FVector2D(70.0f, LineHeight - 3.0f), FName(TEXT("Pocket|Close")), true, 3);
	DrawPolishedButton(X + PanelW - 70.0f, Y - 4.0f, 70.0f, LineHeight - 3.0f, TEXT("CLOSE"), Gold, false);
	Y += 18.0f;
	DrawText(Npc->GetSpeakerName().ToUpper(), FLinearColor::White, X, Y, GEngine->GetMediumFont(), 1.1f);
	Y += 30.0f;
	DrawText(FString::Printf(TEXT("Dexterity %+d vs %d    About %d%% a try    %s"), Mod, Difficulty, Odds,
		bWary ? TEXT("They're watching you.") : TEXT("They haven't noticed you.")), bWary ? Red : FLinearColor(0.55f, 0.95f, 0.6f), X, Y);
	Y += LineHeight + 6.0f;
	DrawText(TEXT("THEY CARRY"), Gold, X, Y, GEngine->GetSmallFont(), 1.0f);
	DrawRect(FLinearColor(Gold.R, Gold.G, Gold.B, 0.45f), X, Y + 17.0f, PanelW, 1.0f);
	Y += LineHeight + 4.0f;

	for (const FLine& Line : Rows)
	{
		DrawRect(FLinearColor(0.07f, 0.09f, 0.15f, 0.9f), X - 3.0f, Y - 1.0f, PanelW, LineHeight - 2.0f);
		DrawRect(FLinearColor(Red.R, Red.G, Red.B, 0.6f), X - 3.0f, Y - 1.0f, 2.0f, LineHeight - 2.0f);
		DrawText(Line.Label.Left(30), BodyColour, X + 2.0f, Y);
		if (!Line.Value.IsEmpty())
		{
			DrawText(Line.Value, DimColour, X + PanelW - 150.0f, Y);
		}
		AddUiHitBox(FVector2D(X + PanelW - 80.0f, Y), FVector2D(76.0f, LineHeight - 3.0f), FName(*FString::Printf(TEXT("Pocket|%s"), *Line.Id.ToString())), true, 3);
		DrawPolishedButton(X + PanelW - 80.0f, Y, 76.0f, LineHeight - 3.0f, TEXT("STEAL"), Red, false);
		Y += LineHeight;
	}
	if (Rows.IsEmpty())
	{
		DrawText(TEXT("(empty pockets)"), DimColour, X, Y);
		Y += LineHeight;
	}
	DrawText(TEXT("Caught, they shout, and everyone watching remembers. Esc closes."), DimColour, X, Y + 8.0f);
}

#include "UI/DCCHUD_Crawlers.inl"
#include "UI/DCCHUD_Skins.inl"
#include "UI/DCCHUD_Quests.inl"
#include "UI/DCCHUD_Twinkles.inl"


// "Allies in range. Cast anyway?" (2026-11-30). Centre of the screen, small, three click targets.
void ADCCHUD::DrawFriendlyFirePrompt(ADCCCharacterBase* Crawler)
{
	if (!Crawler || !Canvas || !Crawler->IsFriendlyFirePromptOpen())
	{
		return;
	}
	constexpr float W = 460.0f, H = 168.0f;
	const float X = (Canvas->SizeX - W) * 0.5f;
	const float Y = Canvas->SizeY * 0.30f;
	DrawRect(FLinearColor(1.0f, 0.6f, 0.25f, 0.65f), X - 3.0f, Y - 3.0f, W + 6.0f, H + 6.0f);
	DrawRect(FLinearColor(0.03f, 0.04f, 0.07f, 0.96f), X, Y, W, H);
	DrawText(TEXT("ALLIES IN RANGE"), FLinearColor(1.0f, 0.75f, 0.35f), X + 16.0f, Y + 12.0f, GEngine->GetMediumFont(), 1.0f);
	DrawText(FString::Printf(TEXT("This will hurt: %s"), *Crawler->GetFriendlyFireNames().Left(60)), BodyColour, X + 16.0f, Y + 42.0f);
	DrawText(TEXT("Cast anyway?"), BodyColour, X + 16.0f, Y + 62.0f);

	// The box: stop asking for a while.
	AddUiHitBox(FVector2D(X + 14.0f, Y + 92.0f), FVector2D(W - 28.0f, 22.0f), FName(TEXT("FF|Mute")), true, 5);
	DrawRect(FLinearColor(0.5f, 0.55f, 0.7f, 1.0f), X + 16.0f, Y + 94.0f, 16.0f, 16.0f);
	DrawRect(FLinearColor(0.03f, 0.04f, 0.07f, 1.0f), X + 18.0f, Y + 96.0f, 12.0f, 12.0f);
	if (Crawler->IsFriendlyFireMuteChecked())
	{
		DrawRect(FLinearColor(0.55f, 1.0f, 0.6f, 1.0f), X + 20.0f, Y + 98.0f, 8.0f, 8.0f);
	}
	DrawText(TEXT("Don't ask again for 3 minutes"), DimColour, X + 40.0f, Y + 94.0f);

	// YES / NO.
	for (int32 i = 0; i < 2; ++i)
	{
		const bool bYes = i == 0;
		const float BX = X + 16.0f + i * 220.0f;
		AddUiHitBox(FVector2D(BX, Y + 124.0f), FVector2D(204.0f, 30.0f), FName(bYes ? TEXT("FF|Yes") : TEXT("FF|No")), true, 5);
		DrawRect(bYes ? FLinearColor(0.55f, 0.2f, 0.15f, 0.95f) : FLinearColor(0.15f, 0.3f, 0.2f, 0.95f), BX, Y + 124.0f, 204.0f, 30.0f);
		DrawText(bYes ? TEXT("YES, HURT THEM") : TEXT("NO, CANCEL"), FLinearColor::White, BX + 14.0f, Y + 130.0f);
	}
	// A real close box (2026-12-06, Zoe: "the x for closing it doesn't work"). Same as NO, and as Esc. Its own name: AHUD
	// refuses a second hit box with a name already in use, so a second "FF|No" was dropped and the X did nothing (2026-12-07).
	const float CX = X + W - 34.0f, CY = Y + 10.0f;
	AddUiHitBox(FVector2D(CX - 4.0f, CY - 4.0f), FVector2D(30.0f, 30.0f), FName(TEXT("FF|Close")), true, 6);
	DrawRect(FLinearColor(0.35f, 0.12f, 0.1f, 0.95f), CX, CY, 22.0f, 22.0f);
	float XW = 0.0f, XH = 0.0f;
	GetTextSize(TEXT("X"), XW, XH, GEngine->GetSmallFont(), 1.0f);
	DrawText(TEXT("X"), FLinearColor::White, CX + (22.0f - XW) * 0.5f, CY + (22.0f - XH) * 0.5f, GEngine->GetSmallFont(), 1.0f);
	DrawText(TEXT("Esc cancels"), DimColour, X + W - 130.0f, Y + 14.0f);
}


// A built workbench's recipe list (2026-11-30): name, what it makes, what it costs in salvage, and a MAKE button.
void ADCCHUD::DrawFeatureVote(ADCCCharacterBase* Crawler)
{
	// THE SUGGESTION BOX (2026-12-03). One vote per account; the host checks it and pays a Silver box and tickets.
	const ADCCArcadeLobby* Lobby = nullptr;
	for (TActorIterator<ADCCArcadeLobby> It(GetWorld()); It; ++It)
	{
		Lobby = *It;
	}
	if (!bFeatureVoteOpen || !Crawler || !Canvas || !Crawler->Wallet || !Lobby || !GEngine)
	{
		bFeatureVoteOpen = false;
		return;
	}
	// Walking away from the board, or Escape, closes it. (2026-12-04, Zoe: no mouse appeared and CLOSE did nothing: the
	// board was missing from WantsCursorNow, so there was no cursor to click with.)
	if (FVector::Dist2D(Crawler->GetActorLocation(), Lobby->FeatureSignSpot()) > 650.0f
		|| (PlayerOwner && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)))
	{
		bFeatureVoteOpen = false;
		return;
	}
	const TArray<DCCFeatureVote::FOption>& Options = DCCFeatureVote::Options();
	const int32 Mine = Crawler->Wallet->FeatureVote;
	int32 Total = 0;
	for (const int32 N : Lobby->FeatureVoteCounts) { Total += N; }
	constexpr float W = 980.0f;
	// Rows shrink a little as the ballot grows, so the whole box stays on screen (8 options since 2026-12-04).
	const float RowH = FMath::Clamp((Canvas->SizeY - 30.0f - 122.0f) / FMath::Max(1, Options.Num()), 68.0f, 80.0f);
	const float H = 122.0f + Options.Num() * RowH;
	const float X = (Canvas->SizeX - W) * 0.5f;
	const float Y = FMath::Max(10.0f, Canvas->SizeY * 0.5f - H * 0.5f);
	const FLinearColor Violet(0.65f, 0.45f, 1.0f);
	DrawRect(Violet * 0.8f, X - 3.0f, Y - 3.0f, W + 6.0f, H + 6.0f);
	DrawRect(FLinearColor(0.03f, 0.03f, 0.07f, 0.96f), X, Y, W, H);
	DrawText(TEXT("SUGGESTION BOX"), Violet, X + 18.0f, Y + 10.0f, GEngine->GetMediumFont(), 1.0f);
	DrawText(Mine > 0 && Options.IsValidIndex(Mine - 1)
			? FString::Printf(TEXT("You voted for %s. That vote is yours forever. The System has noted your preference."), Options[Mine - 1].Title)
			: FString::Printf(TEXT("What should we build next? One vote per account, and it is final: a Silver loot box + %d gold."), DCCFeatureVote::RewardTickets),
		DimColour, X + 18.0f, Y + 40.0f);
	DrawText(FString::Printf(TEXT("%d vote%s so far"), Total, Total == 1 ? TEXT("") : TEXT("s")), DimColour, X + 18.0f, Y + 62.0f, nullptr, 0.85f);
	AddUiHitBox(FVector2D(X + W - 92.0f, Y + 10.0f), FVector2D(78.0f, 28.0f), FName(TEXT("FVote|Close")), true, 5);
	DrawRect(FLinearColor(0.2f, 0.2f, 0.3f, 0.95f), X + W - 92.0f, Y + 10.0f, 78.0f, 28.0f);
	DrawText(TEXT("CLOSE"), FLinearColor::White, X + W - 77.0f, Y + 16.0f);
	float RowY = Y + 92.0f;
	for (int32 i = 0; i < Options.Num(); ++i)
	{
		const DCCFeatureVote::FOption& Option = Options[i];
		const int32 Votes = Lobby->FeatureVoteCounts.IsValidIndex(i) ? Lobby->FeatureVoteCounts[i] : 0;
		const bool bMine = Mine == i + 1;
		DrawRect(bMine ? FLinearColor(0.16f, 0.1f, 0.22f, 0.97f) : FLinearColor(0.07f, 0.07f, 0.12f, 0.95f), X + 12.0f, RowY, W - 24.0f, RowH - 6.0f);
		DrawRect(Option.Colour, X + 12.0f, RowY, 5.0f, RowH - 6.0f);
		// How the vote is going: a thin bar under each row, its share of all votes.
		if (Total > 0)
		{
			DrawRect(Option.Colour * FLinearColor(1, 1, 1, 0.55f), X + 22.0f, RowY + RowH - 12.0f, (W - 210.0f) * float(Votes) / float(Total), 3.0f);
		}
		DrawText(Option.Title, Option.Colour, X + 26.0f, RowY + 6.0f);
		DrawText(FString::Printf(TEXT("%d"), Votes), FLinearColor::White, X + W - 186.0f - 30.0f, RowY + 6.0f);
		float LW = 0.0f, LH = 0.0f;
		FString Pitch = Option.Pitch;
		GetTextSize(Pitch, LW, LH, nullptr, 0.8f);
		// Too long for the row: drop words until it fits, and say so.
		while (LW > W - 230.0f)
		{
			int32 Cut = INDEX_NONE;
			const FString Body = Pitch.EndsWith(TEXT("...")) ? Pitch.LeftChop(3) : Pitch;
			if (!Body.FindLastChar(TEXT(' '), Cut) || Cut <= 0)
			{
				break;
			}
			Pitch = Body.Left(Cut).TrimEnd() + TEXT("...");
			GetTextSize(Pitch, LW, LH, nullptr, 0.8f);
		}
		DrawText(Pitch, DimColour, X + 26.0f, RowY + 28.0f, nullptr, 0.8f);
		// Who voted for it, out loud.
		const FString Voters = Lobby->FeatureVoters.IsValidIndex(i) ? Lobby->FeatureVoters[i] : FString();
		DrawText(Voters.IsEmpty() ? FString(TEXT("No votes yet")) : TEXT("Voted: ") + Voters,
			Voters.IsEmpty() ? DimColour * FLinearColor(1, 1, 1, 0.6f) : Option.Colour, X + 26.0f, RowY + FMath::Min(47.0f, RowH - 30.0f), nullptr, 0.75f);
		const float BX = X + W - 170.0f, BY = RowY + 10.0f;
		if (Mine == 0)
		{
			AddUiHitBox(FVector2D(BX, BY), FVector2D(146.0f, 34.0f), FName(*FString::Printf(TEXT("FVote|%d"), i + 1)), true, 5);
			DrawRect(FLinearColor(0.32f, 0.2f, 0.5f, 0.97f), BX, BY, 146.0f, 34.0f);
			DrawText(TEXT("VOTE"), FLinearColor::White, BX + 52.0f, BY + 8.0f);
		}
		else if (bMine)
		{
			DrawText(TEXT("YOUR VOTE"), Violet, BX + 30.0f, BY + 8.0f);
		}
		RowY += RowH;
	}
}

void ADCCHUD::DrawBenchPanel(ADCCCharacterBase* Crawler)
{
	if (!Crawler || !Canvas || !Crawler->Wallet || Crawler->Wallet->OpenBench < 0)
	{
		return;
	}
	const int32 Bench = Crawler->Wallet->OpenBench;
	const FLinearColor Colour = DCCCrafting::BenchColour(Bench);
	TArray<const DCCCrafting::FRecipe*> Rows;
	for (const DCCCrafting::FRecipe& Recipe : DCCCrafting::All())
	{
		if (int32(Recipe.Bench) == Bench) { Rows.Add(&Recipe); }
	}
	const int32 Salvage = Crawler->GetPlayerState() ? FMath::RoundToInt(DCCProfile::Get(Crawler->GetPlayerState(), TEXT("Siege"), TEXT("Salvage"))) : 0;
	constexpr float W = 640.0f;
	const float H = 96.0f + Rows.Num() * 54.0f;
	const float X = (Canvas->SizeX - W) * 0.5f;
	const float Y = Canvas->SizeY * 0.5f - H * 0.5f;
	DrawRect(Colour * 0.8f, X - 3.0f, Y - 3.0f, W + 6.0f, H + 6.0f);
	DrawRect(FLinearColor(0.03f, 0.04f, 0.07f, 0.96f), X, Y, W, H);
	DrawText(DCCCrafting::BenchName(Bench), Colour, X + 16.0f, Y + 10.0f, GEngine->GetMediumFont(), 1.0f);
	DrawText(FString::Printf(TEXT("Salvage: %d     %s"), Salvage, DCCCrafting::BenchLine(Bench)), DimColour, X + 16.0f, Y + 38.0f);
	AddUiHitBox(FVector2D(X + W - 86.0f, Y + 8.0f), FVector2D(74.0f, 26.0f), FName(TEXT("Craft|Close")), true, 5);
	DrawRect(FLinearColor(0.2f, 0.22f, 0.3f, 0.95f), X + W - 86.0f, Y + 8.0f, 74.0f, 26.0f);
	DrawText(TEXT("CLOSE"), FLinearColor::White, X + W - 72.0f, Y + 13.0f);
	float RowY = Y + 70.0f;
	for (const DCCCrafting::FRecipe* Recipe : Rows)
	{
		const bool bAfford = Salvage >= Recipe->Salvage;
		DrawRect(FLinearColor(0.08f, 0.1f, 0.15f, 0.95f), X + 12.0f, RowY, W - 24.0f, 48.0f);
		DrawText(Recipe->Name, bAfford ? FLinearColor::White : DimColour, X + 22.0f, RowY + 5.0f);
		DrawText(Recipe->Line, DimColour, X + 22.0f, RowY + 26.0f, nullptr, 0.85f);
		AddUiHitBox(FVector2D(X + W - 170.0f, RowY + 8.0f), FVector2D(148.0f, 32.0f), FName(*(TEXT("Craft|") + Recipe->Id.ToString())), true, 5);
		DrawRect(bAfford ? FLinearColor(0.2f, 0.45f, 0.25f, 0.95f) : FLinearColor(0.25f, 0.2f, 0.2f, 0.95f), X + W - 170.0f, RowY + 8.0f, 148.0f, 32.0f);
		DrawText(FString::Printf(TEXT("MAKE  %d salvage"), Recipe->Salvage), bAfford ? FLinearColor::White : DimColour, X + W - 160.0f, RowY + 15.0f);
		RowY += 54.0f;
	}
}


bool ADCCHUD::DrawMountainIntro()
{
	ADCCArcadeClimb* Climb = nullptr;
	for (TActorIterator<ADCCArcadeClimb> It(GetWorld()); It; ++It)
	{
		Climb = *It;
		break;
	}
	if (!Climb || !Canvas || !Climb->IsIntroRunning() || !GEngine)
	{
		return false;
	}
	const float W = Canvas->SizeX, H = Canvas->SizeY;
	// The loading card before it starts (2026-12-06, Zoe: "wait for shaders and textures"): black, the show's name, and what
	// this machine is still waiting on.
	if (Climb->IsIntroLoading())
	{
		DrawRect(FLinearColor::Black, 0.0f, 0.0f, W, H);
		FUiScaleScope Scale(this);
		UFont* Large = GEngine->GetLargeFont();
		UFont* Small = GEngine->GetSmallFont();
		auto Centre = [this](const FString& Text, UFont* Font, float Size, const FLinearColor& Colour, float CX, float Y)
		{
			float TW = 0.0f, TH = 0.0f;
			GetTextSize(Text, TW, TH, Font, Size);
			DrawText(Text, Colour, CX - TW * 0.5f, Y, Font, Size);
		};
		const float CW = Canvas->SizeX, CH = Canvas->SizeY;
		Centre(TEXT("DUNGEON CRAWLER DENVER"), Large, 2.4f, FLinearColor(1.0f, 0.78f, 0.31f), CW * 0.5f, CH * 0.38f);
		Centre(TEXT("FLOOR ONE  -  THE MOUNTAIN"), Large, 1.2f, FLinearColor(0.92f, 0.86f, 1.0f), CW * 0.5f, CH * 0.38f + 64.0f);
		const int32 Dots = int32(GetWorld()->GetRealTimeSeconds() * 2.0) % 4;
		FString Waiting = Climb->bIntroReadySent ? TEXT("Waiting for the rest of the party") : TEXT("Getting the cameras ready");
		Waiting += FString::ChrN(Dots, TEXT('.'));
		Centre(Waiting, Small, 1.2f, FLinearColor(0.75f, 0.72f, 0.7f), CW * 0.5f, CH * 0.62f);
		if (!Climb->bIntroReadySent && (Climb->IntroShadersLeft > 0 || Climb->IntroTexturesLeft > 0))
		{
			Centre(FString::Printf(TEXT("shaders %d   textures %d"), Climb->IntroShadersLeft, Climb->IntroTexturesLeft), Small, 1.0f,
				FLinearColor(0.5f, 0.48f, 0.46f), CW * 0.5f, CH * 0.62f + 30.0f);
		}
		return true;
	}
	const float Bar = H * 0.11f * Climb->IntroBars;
	DrawRect(FLinearColor::Black, 0.0f, 0.0f, W, Bar);
	DrawRect(FLinearColor::Black, 0.0f, H - Bar, W, Bar);
	// Who is talking, and what he is saying, in the bottom bar.
	if (!Climb->IntroSubtitle.IsEmpty() && Climb->IntroBars > 0.5f)
	{
		UFont* Font = GEngine->GetMediumFont();
		TArray<FString> Lines;
		FString Current;
		TArray<FString> Words;
		Climb->IntroSubtitle.ParseIntoArray(Words, TEXT(" "));
		for (const FString& Word : Words)
		{
			float LW = 0.0f, LH = 0.0f;
			GetTextSize(Current + TEXT(" ") + Word, LW, LH, Font, 1.0f);
			if (!Current.IsEmpty() && LW > W * 0.7f)
			{
				Lines.Add(Current);
				Current.Reset();
			}
			Current += Current.IsEmpty() ? Word : TEXT(" ") + Word;
		}
		Lines.Add(Current);
		float Y = H - Bar + 12.0f;
		DrawText(TEXT("HISS CRANSON"), FLinearColor(1.0f, 0.75f, 0.3f), W * 0.15f, Y, GEngine->GetSmallFont(), 1.0f);
		Y += 20.0f;
		for (const FString& Line : Lines)
		{
			float LW = 0.0f, LH = 0.0f;
			GetTextSize(Line, LW, LH, Font, 1.0f);
			DrawText(Line, FLinearColor::White, (W - LW) * 0.5f, Y, Font, 1.0f);
			Y += LH + 2.0f;
		}
	}
	// Skipping: hold SPACE (a bar fills), then, in a party, how many more have to.
	{
		UFont* Small = GEngine->GetSmallFont();
		FString Prompt;
		float Fill = 0.0f;
		if (Climb->bIntroSkipSent)
		{
			const int32 Left = FMath::Max(0, Climb->IntroSkipNeeded - Climb->IntroSkipVotes);
			Prompt = Left > 0 ? FString::Printf(TEXT("SKIPPING ONCE %d MORE HOLD ENTER (OR THE HOST DOES)"), Left) : FString(TEXT("SKIPPING"));
			Fill = 1.0f;
		}
		else
		{
			Prompt = TEXT("HOLD ENTER TO SKIP");
			Fill = FMath::Clamp(Climb->IntroSkipHold / ADCCArcadeClimb::IntroSkipHoldSeconds, 0.0f, 1.0f);
		}
		// The time left, so nobody wonders whether it is stuck (2026-12-05, Zoe: "maybe you could do a visible countdown clock").
		{
			const int32 Left = FMath::Max(0, FMath::CeilToInt(float(Climb->IntroSecondsLeft())));
			Prompt += FString::Printf(TEXT("    %d:%02d"), Left / 60, Left % 60);
		}
		float PW = 0.0f, PH = 0.0f;
		GetTextSize(Prompt, PW, PH, Small, 1.0f);
		const float PX = W - PW - 40.0f, PY = FMath::Max(14.0f, Bar - PH - 18.0f);
		DrawText(Prompt, FLinearColor(1.0f, 1.0f, 1.0f, 0.75f), PX, PY, Small, 1.0f);
		DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.18f), PX, PY + PH + 3.0f, PW, 3.0f);
		DrawRect(FLinearColor(1.0f, 0.75f, 0.3f, 0.95f), PX, PY + PH + 3.0f, PW * Fill, 3.0f);
	}
	// FLOOR ONE, in the last shot: big, gold, with the floor's name under it (the same window follows when it ends).
	if (Climb->IntroCardAlpha > 0.01f)
	{
		const float A = Climb->IntroCardAlpha;
		UFont* Big = GEngine->GetLargeFont();
		const FString Head = TEXT("FLOOR ONE");
		const FString Sub = TEXT("THE MOUNTAIN");
		float HW = 0.0f, HH = 0.0f, SW = 0.0f, SH = 0.0f;
		GetTextSize(Head, HW, HH, Big, 3.2f);
		GetTextSize(Sub, SW, SH, GEngine->GetMediumFont(), 2.0f);
		const float CY = H * 0.36f;
		DrawRect(FLinearColor(0.02f, 0.02f, 0.05f, 0.88f * A), W * 0.5f - HW * 0.5f - 60.0f, CY - 24.0f, HW + 120.0f, HH + SH + 64.0f);
		DrawRect(FLinearColor(1.0f, 0.75f, 0.25f, A), W * 0.5f - HW * 0.5f - 60.0f, CY - 24.0f, HW + 120.0f, 4.0f);
		DrawText(Head, FLinearColor(1.0f, 0.82f, 0.35f, A), (W - HW) * 0.5f, CY, Big, 3.2f);
		DrawText(Sub, FLinearColor(1.0f, 1.0f, 1.0f, A), (W - SW) * 0.5f, CY + HH + 14.0f, GEngine->GetMediumFont(), 2.0f);
	}
	return true;
}


// The polished panel (2026-11-30, Zoe: "occasionally they resort to this gray, less polished version"). The System
// window's look (the level-up and FLOOR ONE windows): a soft glow, dark glass, faint scanlines, a hard gold frame and
// corner brackets. Every Canvas panel draws its frame with this; a new one should too.
void ADCCHUD::DrawPolishedPanel(float X, float Y, float W, float H, const FLinearColor& Accent)
{
	for (int32 Ring = 3; Ring >= 1; --Ring)
	{
		const float Grow = Ring * 3.0f;
		DrawRect(FLinearColor(Accent.R, Accent.G, Accent.B, 0.08f), X - Grow, Y - Grow, W + Grow * 2.0f, H + Grow * 2.0f);
	}
	DrawRect(FLinearColor(0.01f, 0.03f, 0.09f, 0.94f), X, Y, W, H);
	for (float LineY = Y + 3.0f; LineY < Y + H; LineY += 5.0f)
	{
		DrawRect(FLinearColor(Accent.R, Accent.G, Accent.B, 0.03f), X, LineY, W, 1.0f);
	}
	const float T = 2.0f;
	DrawRect(Accent, X, Y, W, T);
	DrawRect(Accent, X, Y + H - T, W, T);
	DrawRect(Accent, X, Y, T, H);
	DrawRect(Accent, X + W - T, Y, T, H);
	const float Bracket = FMath::Min(20.0f, FMath::Min(W, H) * 0.25f), BT = 4.0f;
	DrawRect(Accent, X - 4.0f, Y - 4.0f, Bracket, BT);
	DrawRect(Accent, X - 4.0f, Y - 4.0f, BT, Bracket);
	DrawRect(Accent, X + W + 4.0f - Bracket, Y - 4.0f, Bracket, BT);
	DrawRect(Accent, X + W + 4.0f - BT, Y - 4.0f, BT, Bracket);
	DrawRect(Accent, X - 4.0f, Y + H + 4.0f - BT, Bracket, BT);
	DrawRect(Accent, X - 4.0f, Y + H + 4.0f - Bracket, BT, Bracket);
	DrawRect(Accent, X + W + 4.0f - Bracket, Y + H + 4.0f - BT, Bracket, BT);
	DrawRect(Accent, X + W + 4.0f - BT, Y + H + 4.0f - Bracket, BT, Bracket);
}

// A button in that style: a dark pill with an accent edge, its label centred. Returns nothing; the caller registers the
// hit box (AddUiHitBox) with the same rectangle.
void ADCCHUD::DrawPolishedButton(float X, float Y, float W, float H, const FString& Label, const FLinearColor& Accent, bool bLit)
{
	DrawRect(bLit ? FLinearColor(Accent.R * 0.55f, Accent.G * 0.55f, Accent.B * 0.55f, 0.95f) : FLinearColor(0.06f, 0.08f, 0.13f, 0.95f), X, Y, W, H);
	DrawRect(Accent, X, Y, W, 1.5f);
	DrawRect(FLinearColor(Accent.R, Accent.G, Accent.B, 0.5f), X, Y + H - 1.5f, W, 1.5f);
	float LW = 0.0f, LH = 0.0f;
	GetTextSize(Label, LW, LH, GEngine ? GEngine->GetSmallFont() : nullptr, 1.0f);
	DrawText(Label, bLit ? FLinearColor(0.05f, 0.04f, 0.03f) : Accent, X + (W - LW) * 0.5f, Y + (H - LH) * 0.5f, GEngine ? GEngine->GetSmallFont() : nullptr, 1.0f);
}


// Does any open panel need the mouse? Asked every frame (DrawHUDContents), so a panel that opens from a server reply or a
// key the HUD never sees still gets the cursor (2026-11-30: the trade screen wanted clicks and never got a cursor). A new
// clickable panel adds its "is open" here, and nothing else.
bool ADCCHUD::WantsCursorNow() const
{
	const ADCCCharacterBase* Me = GetOwningCrawler();
	const bool bVoting = (RoundOver && RoundOver->IsInViewport()) || (CageVote && CageVote->IsInViewport()) || (StarterKit && StarterKit->IsInViewport());
	const bool bTrading = Me && (Me->IsTrading() || Me->IsFriendlyFirePromptOpen() || (Me->Wallet && Me->Wallet->OpenBench >= 0));
	return bTrading || IsSessionMenuOpen() || IsPauseMenuOpen() || bShowMenu || bShowAdminPanel || bLootScreenOpen || bVoting || SummonTube >= 0 || bCursorForDowned
		|| bScratchOpen || bTenOpen || bMineCursor || PocketsNpc.IsValid() || bFeatureVoteOpen || WantsPlayerTradeCursor() || WantsChallengeCursor();
}

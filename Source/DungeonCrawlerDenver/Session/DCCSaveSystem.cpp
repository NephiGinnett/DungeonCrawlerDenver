#include "Session/DCCSaveSystem.h"
#include "Arcade/DCCWalletComponent.h"
#include "Session/DCCSaveGame.h"

#include "Characters/DCCCharacterBase.h"
#include "Classes/DCCClassComponent.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "Favor/DCCFavorComponent.h"
#include "Items/DCCInventoryComponent.h"
#include "Onboarding/DCCOnboardingComponent.h"
#include "Progression/DCCAchievementComponent.h"
#include "Skills/DCCSkillComponent.h"
#include "Stats/DCCStatsComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UI/DCCItemVisuals.h"
#include "Session/DCCProfile.h"
#include "Session/DCCSession.h"
#include "Arcade/DCCArcade.h"
#include "Session/DCCCheatCheck.h"
#include "Session/DCCDm.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Stats/DCCRuleset.h"

namespace
{
	/** Which component, and which of its properties, make up a crawler's progress. */
	struct FSavedPart
	{
		const TCHAR* Key;
		UActorComponent* (*Get)(ADCCCharacterBase*);
		TArray<const TCHAR*> Properties;
	};

	const TArray<FSavedPart>& Parts()
	{
		static const TArray<FSavedPart> List = {
			{ TEXT("Stats"), [](ADCCCharacterBase* C) -> UActorComponent* { return C->Stats; },
				{ TEXT("AbilityScores"), TEXT("Level"), TEXT("ExperiencePoints"), TEXT("Gold"), TEXT("StatPointsSpent") } },
			{ TEXT("Skills"), [](ADCCCharacterBase* C) -> UActorComponent* { return C->Skills; },
				{ TEXT("KnownSkills"), TEXT("SeenPlaces"), TEXT("MetBook"), TEXT("BeltPins"), TEXT("bAutoPotions") } },
			{ TEXT("Favor"), [](ADCCCharacterBase* C) -> UActorComponent* { return C->Favor; },
				{ TEXT("Favor") } },
			{ TEXT("Inventory"), [](ADCCCharacterBase* C) -> UActorComponent* { return C->Inventory; },
				{ TEXT("Items"), TEXT("StowedConsumables"), TEXT("StowedRemains"), TEXT("LootBoxCounts") } },
			{ TEXT("Equipment"), [](ADCCCharacterBase* C) -> UActorComponent* { return C->Equipment; },
				{ TEXT("Equipped") } },
			{ TEXT("Achievements"), [](ADCCCharacterBase* C) -> UActorComponent* { return C->Achievements; },
				{ TEXT("Progress"), TEXT("StatTotals") } },
			{ TEXT("Class"), [](ADCCCharacterBase* C) -> UActorComponent* { return C->Class; },
				{ TEXT("SelectedClassId"), TEXT("Perks") } },
			{ TEXT("Wallet"), [](ADCCCharacterBase* C) -> UActorComponent* { return C->Wallet.Get(); },
				{ TEXT("SavedHunger"), TEXT("SavedFoods") } },
			{ TEXT("Onboarding"), [](ADCCCharacterBase* C) -> UActorComponent* { return C->Onboarding; },
				{ TEXT("Stage"), TEXT("UnlockedFeatures") } },
		};
		return List;
	}

	/** Save key -> the pawn allowed to write it (the one that loaded it). */
	TMap<FString, TWeakObjectPtr<ADCCCharacterBase>> GOwners;

	FString SlotFor(const FString& Key)
	{
		FString Safe = Key;
		for (TCHAR& C : Safe)
		{
			if (!FChar::IsAlnum(C) && C != TEXT('_') && C != TEXT('-'))
			{
				C = TEXT('_');
			}
		}
		return TEXT("DCC_") + Safe;
	}

	// --- Travel and the cheat check (2026-12-09) ---------------------------------------------------------------------

	/** The host's running record of a crawler in play: what travels with their save besides progress. */
	struct FLive
	{
		FDCCCrawlerMeta Meta;
		double LastCount = 0.0;  // FPlatformTime of the last play-time count
		bool bNoPush = false;    // their own copy never arrived: never overwrite it from here this visit
		bool bDm = false;        // opened as Zoe, proven (DCCDm): the cheat check never marks the DM
		FString LastExempt;      // last cheat reason written to the log for an exempt crawler
	};
	TMap<FString, FLive> GLive;
	/** Host: crawlers whose guest copy has been compared this visit. */
	TSet<FString> GDecided;
	/** Host: a guest's pawn waiting for its copy before loading. */
	TMap<FString, TWeakObjectPtr<ADCCCharacterBase>> GAwaiting;
	/** Host: a guest copy that arrived before the host knew which crawler the pawn is. */
	TMap<TWeakObjectPtr<ADCCCharacterBase>, TArray<uint8>> GEarly;

	constexpr int32 MaxRaw = 4 * 1024 * 1024;

	TArray<uint8> Pack(const TArray<uint8>& Raw)
	{
		TArray<uint8> Out;
		if (Raw.IsEmpty() || Raw.Num() > MaxRaw)
		{
			return Out;
		}
		int32 Bound = FCompression::CompressMemoryBound(NAME_Zlib, Raw.Num());
		Out.SetNumUninitialized(4 + Bound);
		const int32 Size = Raw.Num();
		FMemory::Memcpy(Out.GetData(), &Size, 4);
		if (!FCompression::CompressMemory(NAME_Zlib, Out.GetData() + 4, Bound, Raw.GetData(), Raw.Num()))
		{
			return TArray<uint8>();
		}
		Out.SetNum(4 + Bound);
		return Out;
	}

	bool Unpack(const TArray<uint8>& Packed, TArray<uint8>& Raw)
	{
		Raw.Reset();
		if (Packed.Num() <= 4)
		{
			return false;
		}
		int32 Size = 0;
		FMemory::Memcpy(&Size, Packed.GetData(), 4);
		if (Size <= 0 || Size > MaxRaw)
		{
			return false;
		}
		Raw.SetNumUninitialized(Size);
		if (!FCompression::UncompressMemory(NAME_Zlib, Raw.GetData(), Size, Packed.GetData() + 4, Packed.Num() - 4))
		{
			Raw.Reset();
			return false;
		}
		return true;
	}

	UDCCCrawlerSave* FromBytes(const TArray<uint8>& Raw)
	{
		return Raw.IsEmpty() ? nullptr : Cast<UDCCCrawlerSave>(UGameplayStatics::LoadGameFromMemory(Raw));
	}

	int32 SavedInt(const UDCCCrawlerSave* Save, const TCHAR* Name)
	{
		const FString* Text = Save ? Save->Values.Find(Name) : nullptr;
		return Text ? FCString::Atoi(**Text) : 0;
	}

	/**
	 * A guest's PC never counts play while visiting (only the host does, and sends its copy home), so a guest's copy can
	 * only be ahead of the host's in play time if they played somewhere else since. Any real lead counts.
	 */
	constexpr double PlayMargin = 5.0;

	/**
	 * True if the guest's copy should replace the host's. A reset's higher epoch first. Then, when both copies count play
	 * time, the guest's wins if it was played longer (somewhere else since this host last sent it home): a copy behind
	 * is just the last send-home, and the host's is the newer. A copy from before play time was
	 * counted (every save made before 2026-12-09) is judged by level, then XP; a tie keeps the host's.
	 */
	bool GuestWins(const UDCCCrawlerSave* Guest, const UDCCCrawlerSave* Host)
	{
		if (Guest->Meta.Epoch != Host->Meta.Epoch)
		{
			return Guest->Meta.Epoch > Host->Meta.Epoch;
		}
		if (Guest->Meta.PlaySeconds > 0.0 && Host->Meta.PlaySeconds > 0.0)
		{
			return Guest->Meta.PlaySeconds > Host->Meta.PlaySeconds + PlayMargin;
		}
		const int32 LevelG = SavedInt(Guest, TEXT("Stats.Level")), LevelH = SavedInt(Host, TEXT("Stats.Level"));
		if (LevelG != LevelH)
		{
			return LevelG > LevelH;
		}
		return SavedInt(Guest, TEXT("Stats.ExperiencePoints")) > SavedInt(Host, TEXT("Stats.ExperiencePoints"));
	}

	/** A guest's copy wins, but the cheat record is the host's to keep: a mark it holds is never dropped. */
	void KeepHostsMark(FDCCCrawlerMeta& Into, const FDCCCrawlerMeta& Host)
	{
		if (Host.Marks > Into.Marks)
		{
			Into.Marks = Host.Marks;
			Into.MarkReason = Host.MarkReason;
			Into.MarkedAt = Host.MarkedAt;
			Into.MarkedBy = Host.MarkedBy;
			if (Into.Backup.IsEmpty())
			{
				Into.Backup = Host.Backup;
				Into.BackupSize = Host.BackupSize;
				Into.BackupSummary = Host.BackupSummary;
			}
		}
		Into.Pardons = FMath::Min(FMath::Max(Into.Pardons, Host.Pardons), Into.Marks);
		Into.bTrusted = (Into.bTrusted || Host.bTrusted) && Into.Pardons >= Into.Marks && Into.Marks > 0;
	}

	FString Summarise(const UDCCCrawlerSave* Save)
	{
		return FString::Printf(TEXT("level %d, %d XP, %d gold"),
			SavedInt(Save, TEXT("Stats.Level")), SavedInt(Save, TEXT("Stats.ExperiencePoints")), SavedInt(Save, TEXT("Stats.Gold")));
	}

	void Kick(ADCCCharacterBase* Crawler, const FText& Why)
	{
		APlayerController* PC = Crawler ? Cast<APlayerController>(Crawler->GetController()) : nullptr;
		AGameModeBase* GameMode = Crawler && Crawler->GetWorld() ? Crawler->GetWorld()->GetAuthGameMode() : nullptr;
		if (PC && GameMode && GameMode->GameSession)
		{
			GameMode->GameSession->KickPlayer(PC, Why);
		}
	}

	/** The crawler's progress as it stands on the pawn, as a save object (not written). */
	UDCCCrawlerSave* Capture(ADCCCharacterBase* Crawler, const FString& Key, const FDCCCrawlerMeta& Meta)
	{
		UDCCCrawlerSave* SaveGame = Cast<UDCCCrawlerSave>(UGameplayStatics::CreateSaveGameObject(UDCCCrawlerSave::StaticClass()));
		if (!SaveGame)
		{
			return nullptr;
		}
		SaveGame->CrawlerId = FName(*Key);
		SaveGame->SavedAt = FDateTime::Now();
		SaveGame->Meta = Meta;
		for (const FSavedPart& Part : Parts())
		{
			UActorComponent* Component = Part.Get(Crawler);
			if (!Component)
			{
				continue;
			}
			for (const TCHAR* Name : Part.Properties)
			{
				if (FProperty* Property = Component->GetClass()->FindPropertyByName(Name))
				{
					FString Text;
					Property->ExportText_InContainer(0, Text, Component, nullptr, Component, PPF_None);
					SaveGame->Values.Add(FString::Printf(TEXT("%s.%s"), Part.Key, Name), Text);
				}
			}
		}
		return SaveGame;
	}

	/** Put a save's progress onto the pawn, then rebuild what follows from it. Returns how many values were applied. */
	int32 Apply(ADCCCharacterBase* Crawler, const UDCCCrawlerSave* SaveGame)
	{
		int32 Applied = 0;
		for (const FSavedPart& Part : Parts())
		{
			UActorComponent* Component = Part.Get(Crawler);
			if (!Component)
			{
				continue;
			}
			for (const TCHAR* Name : Part.Properties)
			{
				const FString* Text = SaveGame->Values.Find(FString::Printf(TEXT("%s.%s"), Part.Key, Name));
				FProperty* Property = Text ? Component->GetClass()->FindPropertyByName(Name) : nullptr;
				if (Property && Property->ImportText_InContainer(**Text, Component, Component, PPF_None))
				{
					++Applied;
				}
			}
		}
		// Derived values follow from what was restored: enhanced scores from
		// base plus gear, then HP, mana and the XP bar. Gear meshes rehang.
		if (Crawler->Stats)
		{
			Crawler->Stats->RecalculateEnhancedScores(/*bRefillToFull=*/true);
			Crawler->Stats->RefreshDerivedStats(/*bRefillToFull=*/true);
		}
		if (Crawler->Equipment)
		{
			Crawler->Equipment->RefreshAttachments();
		}
		return Applied;
	}

	/** Every saved property back to the crawler class's own default: a level 1 crawler with nothing. */
	void ResetToDefaults(ADCCCharacterBase* Crawler)
	{
		ADCCCharacterBase* Default = Crawler->GetClass()->GetDefaultObject<ADCCCharacterBase>();
		for (const FSavedPart& Part : Parts())
		{
			UActorComponent* Component = Part.Get(Crawler);
			UActorComponent* Fresh = Default ? Part.Get(Default) : nullptr;
			if (!Component || !Fresh || Fresh->GetClass() != Component->GetClass())
			{
				continue;
			}
			for (const TCHAR* Name : Part.Properties)
			{
				if (FProperty* Property = Component->GetClass()->FindPropertyByName(Name))
				{
					Property->CopyCompleteValue_InContainer(Component, Fresh);
				}
			}
		}
		if (Crawler->Stats)
		{
			Crawler->Stats->RecalculateEnhancedScores(/*bRefillToFull=*/true);
			Crawler->Stats->RefreshDerivedStats(/*bRefillToFull=*/true);
		}
		if (Crawler->Equipment)
		{
			Crawler->Equipment->RefreshAttachments();
		}
		if (Crawler->Skills)
		{
			Crawler->Skills->GrantSkill(FName(TEXT("Athletics")), 1);
		}
	}

	bool Write(ADCCCharacterBase* Crawler, const FString& Key, const FDCCCrawlerMeta& Meta)
	{
		UDCCCrawlerSave* SaveGame = Capture(Crawler, Key, Meta);
		const bool bSaved = SaveGame && UGameplayStatics::SaveGameToSlot(SaveGame, SlotFor(Key), 0);
		UE_LOG(LogTemp, Verbose, TEXT("[DCC Save] %s %s."), bSaved ? TEXT("Saved") : TEXT("FAILED to save"), *Key);
		return bSaved;
	}

	/**
	 * The safeguard Zoe asked for ("please make a safeguard screenshot of their account so it can be reinstated if we're
	 * wrong"): the whole account as it stood, kept three ways. Inside their save (it travels, so any host Zoe plays on
	 * has it for the REINSTATE button), as a .sav, and as a readable .txt, both in Saved/CheatBackups on this PC.
	 */
	void KeepBackup(ADCCCharacterBase* Crawler, const FString& Key, FLive& Live, const FString& Why)
	{
		FDCCCrawlerMeta Plain = Live.Meta;
		Plain.Backup.Reset();
		Plain.BackupSize = 0;
		UDCCCrawlerSave* Before = Capture(Crawler, Key, Plain);
		TArray<uint8> Raw;
		if (!Before || !UGameplayStatics::SaveGameToMemory(Before, Raw))
		{
			return;
		}
		Live.Meta.Backup = Pack(Raw);
		Live.Meta.BackupSize = Raw.Num();
		Live.Meta.BackupSummary = FString::Printf(TEXT("%s, %d skills"), *Summarise(Before),
			Crawler->Skills ? Crawler->Skills->GetKnownSkills().Num() : 0);

		const FString Stamp = FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"));
		const FString Dir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("CheatBackups"));
		IFileManager::Get().MakeDirectory(*Dir, true);
		const FString Base = FPaths::Combine(Dir, FString::Printf(TEXT("%s_%s"), *Key, *Stamp));
		FFileHelper::SaveArrayToFile(Raw, *(Base + TEXT(".sav")));

		FString Text = FString::Printf(TEXT("%s's account, as it stood before the cheat reset\r\nWhen: %s\r\nWhy: %s\r\n%s\r\n")
			TEXT("Zoe can put it back with REINSTATE in the DM panel (F1, Saves).\r\n\r\n"),
			*Key, *FDateTime::Now().ToString(), *Why, *Live.Meta.BackupSummary);
		TArray<FString> Names;
		Before->Values.GetKeys(Names);
		Names.Sort();
		for (const FString& Name : Names)
		{
			Text += FString::Printf(TEXT("%s = %s\r\n"), *Name, *Before->Values[Name]);
		}
		FFileHelper::SaveStringToFile(Text, *(Base + TEXT(".txt")), FFileHelper::EEncodingOptions::ForceUTF8);
		UE_LOG(LogTemp, Warning, TEXT("[DCC Cheat] %s's account backed up to %s.sav/.txt"), *Key, *Base);
	}

	void CheatReset(ADCCCharacterBase* Crawler, const FString& Key, FLive& Live, const FString& Why)
	{
		KeepBackup(Crawler, Key, Live, Why);
		ResetToDefaults(Crawler);
		// Level 1, as Zoe asked ("set back to level 1"), below even a brand-new crawler (the Blueprint starts them at 5).
		if (UDCCStatsComponent* Stats = Crawler->Stats)
		{
			Stats->Level = 1;
			Stats->ExperiencePoints = 0;
			Stats->StatPointsSpent = 0;
			Stats->RecalculateEnhancedScores(/*bRefillToFull=*/true);
			Stats->RefreshDerivedStats(/*bRefillToFull=*/true);
		}

		const APlayerController* HostPC = Crawler->GetWorld() ? Crawler->GetWorld()->GetFirstPlayerController() : nullptr;
		++Live.Meta.Marks;
		++Live.Meta.Epoch; // this copy beats every older one, on every PC
		Live.Meta.MarkReason = Why;
		Live.Meta.MarkedAt = FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M"));
		Live.Meta.MarkedBy = HostPC && HostPC->PlayerState ? HostPC->PlayerState->GetPlayerName() : FString(TEXT("the host"));
		Live.Meta.Snaps.Reset();
		Live.Meta.GoldReceived = 0;
		Live.bNoPush = false; // the reset must reach their own PC
		Write(Crawler, Key, Live.Meta);

		Crawler->NoteCheatStrikes(FMath::Max<int32>(Crawler->CheatStrikes, 3));
		if (Crawler->Onboarding)
		{
			Crawler->Onboarding->NotifyOwner(FText::Format(NSLOCTEXT("DCC", "CheatReset",
				"The System audited your account: {0}. That is not possible, so you are level 1 again, and marked. If the System got this wrong, Zoe can put your account back: it was kept."),
				FText::FromString(Why)));
		}
		DCCSession::Note(FString::Printf(TEXT("cheat %s: %s"), *Key, *Why));
		UE_LOG(LogTemp, Warning, TEXT("[DCC Cheat] %s marked and reset to level 1: %s"), *Key, *Why);
	}

	/** Runs the cheat check on a crawler about to be saved. True if it reset them (and saved). */
	bool RunCheck(ADCCCharacterBase* Crawler, const FString& Key, FLive& Live)
	{
		const UDCCStatsComponent* Stats = Crawler->Stats;
		if (!Stats)
		{
			return false;
		}
		const FDCCProgressSnap Now = DCCCheatCheck::Measure(Crawler, Live.Meta);
		FString Why = DCCCheatCheck::Impossible(Crawler);
		if (Why.IsEmpty())
		{
			const UDCCRuleset* Rules = Stats->GetRuleset();
			Why = DCCCheatCheck::TooFast(Now, Live.Meta, Stats->Level, Rules ? Rules->GetExperienceToNextLevel(Stats->Level) : 0);
		}
		if (Why.IsEmpty())
		{
			DCCCheatCheck::Remember(Now, Live.Meta);
			return false;
		}

		FString Exempt;
		if (Live.bDm)
		{
			Exempt = TEXT("the DM");
		}
		else if (Live.bNoPush)
		{
			Exempt = TEXT("their own copy never arrived, so this one may be stale");
		}
		else if (Live.Meta.bTrusted)
		{
			Exempt = TEXT("reinstated by Zoe");
		}
		else if (DCCDm::IsEditorFree())
		{
			Exempt = TEXT("editor build");
		}
		if (!Exempt.IsEmpty())
		{
			if (Live.LastExempt != Why)
			{
				Live.LastExempt = Why;
				UE_LOG(LogTemp, Warning, TEXT("[DCC Cheat] %s would be marked (%s), but is exempt: %s."), *Key, *Why, *Exempt);
			}
			// For Zoe (her DM grants) and anyone she reinstated, the rates start again from here, so this cannot read as
			// cheating later on a host that does not know them. Anyone else keeps the history: an exemption here (an
			// editor build, a stale copy) must not wash a jump out before a host that does check sees it.
			if (Live.bDm || Live.Meta.bTrusted)
			{
				Live.Meta.Snaps.Reset();
			}
			DCCCheatCheck::Remember(Now, Live.Meta);
			return false;
		}
		CheatReset(Crawler, Key, Live, Why);
		return true;
	}

	/** Load the host's copy (after any guest copy was settled) into the pawn, or start a fresh save. */
	void LoadNow(ADCCCharacterBase* Crawler, const FString& Key, bool bStale = false)
	{
		// This pawn is now the only one allowed to write this crawler's save.
		GOwners.Add(Key, Crawler);
		FLive& Live = GLive.FindOrAdd(Key);
		Live.LastCount = FPlatformTime::Seconds();
		Live.bNoPush = bStale; // their own copy never arrived: this one may be stale, so it is never sent home this visit
		// Only Zoe, proven, ever gets here with her key (Load and Decide refuse anyone else), so this sticks even while she
		// drives a rover and the crawler has no controller.
		Live.bDm = DCCDm::IsDmKey(Key) && DCCDm::IsProven(Crawler->GetController());

		UDCCCrawlerSave* SaveGame = Cast<UDCCCrawlerSave>(UGameplayStatics::LoadGameFromSlot(SlotFor(Key), 0));
		if (!SaveGame)
		{
			UE_LOG(LogTemp, Log, TEXT("[DCC Save] No save for %s yet; starting fresh."), *Key);
			Live.Meta = FDCCCrawlerMeta();
			DCCSave::Save(Crawler);
			Crawler->bSaveLoaded = true;
			DCCItemToast::NoteCarryIn(Crawler);
			return;
		}

		Live.Meta = SaveGame->Meta;
		const int32 Applied = Apply(Crawler, SaveGame);

		UE_LOG(LogTemp, Log, TEXT("[DCC Save] Loaded %s (%d values, saved %s, epoch %d, %.0f min played)."), *Key, Applied,
			*SaveGame->SavedAt.ToString(), Live.Meta.Epoch, Live.Meta.PlaySeconds / 60.0);
		Crawler->bSaveLoaded = true;
		// Everyone has Athletics (2026-12-04, Zoe: "athletics should be a skill as well ... I just couldn't see it in the game
		// under skills"). It drives stamina for every crawler, so it belongs on every sheet; a save from before gets it here.
		if (Crawler->Skills)
		{
			Crawler->Skills->GrantSkill(FName(TEXT("Athletics")), 1);
		}

		// The cheater mark is permanent: the nameplate says so in every game, on every PC.
		if (Live.Meta.Marks > Live.Meta.Pardons)
		{
			Crawler->NoteCheatStrikes(FMath::Max<int32>(Crawler->CheatStrikes, 3));
		}

		if (Crawler->Onboarding && Crawler->Stats)
		{
			int32 Boxes = 0;
			if (Crawler->Inventory)
			{
				for (const int32 Count : Crawler->Inventory->LootBoxCounts)
				{
					Boxes += Count;
				}
			}
			Crawler->Onboarding->NotifyOwner(FText::Format(
				NSLOCTEXT("DCC", "SaveWelcomeBack", "Welcome back, {0}. Level {1}, {2} gold, {3} sealed {3}|plural(one=box,other=boxes). The System kept your seat warm. It charged you for that."),
				FText::FromString(Key), FText::AsNumber(Crawler->Stats->Level), FText::AsNumber(Crawler->Stats->Gold), FText::AsNumber(Boxes)));
		}
		DCCItemToast::NoteCarryIn(Crawler);

		// Numbers the game cannot make are checked as soon as they arrive, not at the next autosave.
		DCCSave::Save(Crawler);
	}

	/** Host: settle a guest's copy against the host's own, then load the winner. */
	void Decide(ADCCCharacterBase* Crawler, const FString& Key, const TArray<uint8>& Packed)
	{
		GDecided.Add(Key);
		GAwaiting.Remove(Key);
		GEarly.Remove(Crawler);

		if (DCCDm::IsDmKey(Key) && !DCCDm::IsProven(Crawler->GetController()))
		{
			UE_LOG(LogTemp, Warning, TEXT("[DCC Dm] Refused a guest playing Zoe without her password."));
			GDecided.Remove(Key);
			Kick(Crawler, NSLOCTEXT("DCC", "ZoeLocked", "Zoe's crawler needs Zoe's password."));
			return;
		}

		TArray<uint8> Raw;
		UDCCCrawlerSave* Guest = Unpack(Packed, Raw) ? FromBytes(Raw) : nullptr;
		if (Guest && !Guest->CrawlerId.ToString().Equals(Key, ESearchCase::IgnoreCase))
		{
			UE_LOG(LogTemp, Warning, TEXT("[DCC Save] %s's guest copy is for %s; ignored."), *Key, *Guest->CrawlerId.ToString());
			Guest = nullptr;
		}
		UDCCCrawlerSave* Host = Cast<UDCCCrawlerSave>(UGameplayStatics::LoadGameFromSlot(SlotFor(Key), 0));
		if (Host && !Host->CrawlerId.ToString().Equals(Key, ESearchCase::IgnoreCase))
		{
			UE_LOG(LogTemp, Warning, TEXT("[DCC Save] This PC's %s save holds %s; ignored."), *Key, *Host->CrawlerId.ToString());
			Host = nullptr;
		}

		if (Guest && (!Host || GuestWins(Guest, Host)))
		{
			if (Host)
			{
				UGameplayStatics::SaveGameToSlot(Host, TEXT("DCCPrev_") + SlotFor(Key).RightChop(4), 0);
				KeepHostsMark(Guest->Meta, Host->Meta);
			}
			UGameplayStatics::SaveGameToSlot(Guest, SlotFor(Key), 0);
			UE_LOG(LogTemp, Log, TEXT("[DCC Save] %s brought their own copy (%s, epoch %d) and it is further along than this PC's (%s): using theirs."),
				*Key, *Summarise(Guest), Guest->Meta.Epoch, Host ? *Summarise(Host) : TEXT("none"));
		}
		else if (Guest)
		{
			UGameplayStatics::SaveDataToSlot(Raw, TEXT("DCCGuest_") + SlotFor(Key).RightChop(4), 0);
			UE_LOG(LogTemp, Log, TEXT("[DCC Save] %s: this PC's copy (%s, epoch %d) is further along than theirs (%s): using this one."),
				*Key, *Summarise(Host), Host->Meta.Epoch, *Summarise(Guest));
		}
		else
		{
			UE_LOG(LogTemp, Log, TEXT("[DCC Save] %s brought no copy of their own: using this PC's."), *Key);
		}

		LoadNow(Crawler, Key);

		// Their PC gets the settled copy straight away.
		FString SentKey;
		TArray<uint8> Out;
		if (Crawler->Wallet && DCCSave::PackForGuest(Crawler, SentKey, Out))
		{
			Crawler->Wallet->Client_ReceiveCrawler(SentKey, Out);
		}
	}
}

namespace DCCSave
{
	bool HasSave(const FString& Key)
	{
		return !Key.IsEmpty() && UGameplayStatics::DoesSaveGameExist(SlotFor(Key), 0);
	}

	FString SaveKeyFor(const ADCCCharacterBase* Crawler)
	{
		if (!Crawler || !Crawler->IsPlayerControlled())
		{
			return FString();
		}
		if (Crawler->Onboarding && !Crawler->Onboarding->CrawlerId.IsNone())
		{
			return Crawler->Onboarding->CrawlerId.ToString();
		}
		const APlayerState* PlayerState = Crawler->GetPlayerState();
		return PlayerState ? PlayerState->GetPlayerName() : FString();
	}

	void Load(ADCCCharacterBase* Crawler)
	{
		if (!Crawler || !Crawler->HasAuthority())
		{
			return;
		}
		const FString Key = SaveKeyFor(Crawler);
		if (Key.IsEmpty())
		{
			return;
		}
		const bool bGuest = !Crawler->IsLocallyControlled() && Crawler->GetNetMode() != NM_Standalone;

		// Zoe's crawler is hers alone (2026-12-09). On this PC that means her password; a guest proves it with their copy.
		if (!bGuest && DCCDm::IsDmKey(Key) && !DCCDm::IsProven(Crawler->GetController()))
		{
			UE_LOG(LogTemp, Warning, TEXT("[DCC Dm] Zoe's save stays shut: her password has not been given on this PC."));
			if (Crawler->Onboarding)
			{
				Crawler->Onboarding->NotifyOwner(NSLOCTEXT("DCC", "ZoeLockedLocal", "Zoe's crawler is locked. Type Zoe's password on the main menu."));
			}
			return;
		}

		if (bGuest && GDecided.Contains(Key) && DCCDm::IsDmKey(Key) && !DCCDm::IsProven(Crawler->GetController()))
		{
			Kick(Crawler, NSLOCTEXT("DCC", "ZoeLocked", "Zoe's crawler needs Zoe's password."));
			return;
		}
		// A guest's first load this visit waits for the copy their PC brings (UDCCWalletComponent::Server_SyncCrawler).
		if (bGuest && !GDecided.Contains(Key))
		{
			if (const TArray<uint8>* Early = GEarly.Find(Crawler))
			{
				const TArray<uint8> Copy = *Early;
				Decide(Crawler, Key, Copy);
			}
			else
			{
				GAwaiting.Add(Key, Crawler);
				Crawler->bSaveLoaded = false;
				UE_LOG(LogTemp, Log, TEXT("[DCC Save] %s joined: waiting for the copy their PC brings."), *Key);
			}
			return;
		}
		LoadNow(Crawler, Key);
	}

	bool Save(ADCCCharacterBase* Crawler)
	{
		if (!Crawler || !Crawler->HasAuthority() || Crawler->bSaveHeld)
		{
			return false; // bSaveHeld: on the Rift's round levels and loans, which must never be saved
		}
		FString Key = SaveKeyFor(Crawler);
		if (Key.IsEmpty())
		{
			// Unpossessed already (the game closing, a player who just left):
			// still the crawler that loaded this save, so still allowed to keep it.
			for (const TPair<FString, TWeakObjectPtr<ADCCCharacterBase>>& Pair : GOwners)
			{
				if (Pair.Value.Get() == Crawler)
				{
					Key = Pair.Key;
					break;
				}
			}
		}
		const TWeakObjectPtr<ADCCCharacterBase>* Owner = Key.IsEmpty() ? nullptr : GOwners.Find(Key);
		if (!Owner || Owner->Get() != Crawler)
		{
			return false;
		}

		// Play time, counted here on every save, capped so a long pause (HOLD stops the autosave timer) is not play.
		// The main menu and the pose bench are not play: their time would make a stale copy look newer.
		FLive& Live = GLive.FindOrAdd(Key);
		const double Now = FPlatformTime::Seconds();
		const UWorld* World = Crawler->GetWorld();
		const bool bPlaying = Crawler->bSaveLoaded && World && !DCCArcade::IsFrontDoor(World) && !DCCArcade::IsBenchTool(World);
		if (Live.LastCount > 0.0 && bPlaying)
		{
			Live.Meta.PlaySeconds += FMath::Clamp(Now - Live.LastCount, 0.0, 90.0);
		}
		Live.LastCount = Now;

		if (RunCheck(Crawler, Key, Live))
		{
			return true; // marked, reset and saved
		}
		return Write(Crawler, Key, Live.Meta);
	}

	void SaveAll(UWorld* World, const TCHAR* Reason)
	{
		if (!World || World->GetNetMode() == NM_Client)
		{
			return;
		}
		int32 Count = 0;
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			Count += Save(*It) ? 1 : 0;
		}
		if (Count > 0)
		{
			UE_LOG(LogTemp, Log, TEXT("[DCC Save] %s: saved %d crawler(s)."), Reason, Count);
		}
	}
}

namespace DCCSave
{
	void Release(ADCCCharacterBase* Crawler)
	{
		for (auto It = GOwners.CreateIterator(); It; ++It)
		{
			if (It->Value.Get() == Crawler)
			{
				It.RemoveCurrent();
			}
		}
	}

	TArray<uint8> PackLocal(const FString& Key)
	{
		TArray<uint8> Raw;
		if (Key.IsEmpty() || !UGameplayStatics::LoadDataFromSlot(Raw, SlotFor(Key), 0))
		{
			return TArray<uint8>();
		}
		return Pack(Raw);
	}

	void ReceiveGuestCopy(ADCCCharacterBase* Crawler, const TArray<uint8>& Packed)
	{
		if (!Crawler || !Crawler->HasAuthority())
		{
			return;
		}
		const FString Key = SaveKeyFor(Crawler);
		const TWeakObjectPtr<ADCCCharacterBase>* Waiting = Key.IsEmpty() ? nullptr : GAwaiting.Find(Key);
		if (Waiting && Waiting->Get() == Crawler)
		{
			Decide(Crawler, Key, Packed);
		}
		else if (Key.IsEmpty() || !GDecided.Contains(Key))
		{
			GEarly.Add(Crawler, Packed); // the pawn has no crawler yet: Load picks this up
		}
		else if (const FLive* Live = GLive.Find(Key); Live && Live->bNoPush && GOwners.FindRef(Key).Get() == Crawler)
		{
			UE_LOG(LogTemp, Log, TEXT("[DCC Save] %s's own copy arrived late: comparing it now."), *Key);
			Decide(Crawler, Key, Packed); // it timed out earlier: their copy may be the further-along one
		}
	}

	bool IsAwaitingGuest(const ADCCCharacterBase* Crawler)
	{
		const FString Key = SaveKeyFor(Crawler);
		const TWeakObjectPtr<ADCCCharacterBase>* Waiting = Key.IsEmpty() ? nullptr : GAwaiting.Find(Key);
		return Waiting && Waiting->Get() == Crawler;
	}

	void GuestCopyTimedOut(ADCCCharacterBase* Crawler)
	{
		if (!IsAwaitingGuest(Crawler))
		{
			return;
		}
		const FString Key = SaveKeyFor(Crawler);
		GAwaiting.Remove(Key);
		if (DCCDm::IsDmKey(Key))
		{
			Kick(Crawler, NSLOCTEXT("DCC", "ZoeLocked", "Zoe's crawler needs Zoe's password."));
			return;
		}
		GDecided.Add(Key);
		UE_LOG(LogTemp, Warning, TEXT("[DCC Save] %s's own copy never arrived: using this PC's, and not sending it back this visit."), *Key);
		LoadNow(Crawler, Key, /*bStale=*/true);
	}

	bool PackForGuest(ADCCCharacterBase* Crawler, FString& OutKey, TArray<uint8>& OutPacked)
	{
		if (!Crawler || !Crawler->HasAuthority() || Crawler->IsLocallyControlled() || !Crawler->bSaveLoaded || Crawler->bSaveHeld)
		{
			return false;
		}
		const FString Key = SaveKeyFor(Crawler);
		const FLive* Live = Key.IsEmpty() ? nullptr : GLive.Find(Key);
		if (!Live || Live->bNoPush || !Save(Crawler))
		{
			return false;
		}
		TArray<uint8> Raw;
		if (!UGameplayStatics::LoadDataFromSlot(Raw, SlotFor(Key), 0))
		{
			return false;
		}
		OutKey = Key;
		OutPacked = Pack(Raw);
		return !OutPacked.IsEmpty();
	}

	void AdoptFromHost(const FString& Key, const TArray<uint8>& Packed)
	{
		const FString Mine = DCCSession::GetJoinedCrawler().ToString();
		TArray<uint8> Raw;
		const UDCCCrawlerSave* Copy = Unpack(Packed, Raw) ? FromBytes(Raw) : nullptr;
		if (!Copy || !Key.Equals(Mine, ESearchCase::IgnoreCase) || !Copy->CrawlerId.ToString().Equals(Mine, ESearchCase::IgnoreCase))
		{
			UE_LOG(LogTemp, Warning, TEXT("[DCC Save] Ignored a crawler copy from the host for %s (this PC plays %s)."), *Key, *Mine);
			return;
		}
		// The host's copy replaces ours. If ours looks further along (it lost the comparison on the host), keep it aside
		// as DCCPrev_, so nothing is ever lost on this PC.
		if (const UDCCCrawlerSave* Ours = Cast<UDCCCrawlerSave>(UGameplayStatics::LoadGameFromSlot(SlotFor(Mine), 0));
			Ours && GuestWins(Ours, Copy))
		{
			UGameplayStatics::SaveGameToSlot(const_cast<UDCCCrawlerSave*>(Ours), TEXT("DCCPrev_") + SlotFor(Mine).RightChop(4), 0);
			UE_LOG(LogTemp, Warning, TEXT("[DCC Save] Kept this PC's copy of %s aside (%s) before taking the host's (%s)."),
				*Mine, *Summarise(Ours), *Summarise(Copy));
		}
		if (UGameplayStatics::SaveDataToSlot(Raw, SlotFor(Mine), 0))
		{
			UE_LOG(LogTemp, Verbose, TEXT("[DCC Save] Kept the host's copy of %s (%s)."), *Mine, *Summarise(Copy));
		}
	}

	void NoteLeft(const FString& Key)
	{
		GDecided.Remove(Key);
		GAwaiting.Remove(Key);
		GLive.Remove(Key);
	}

	void NoteGoldReceived(ADCCCharacterBase* Crawler, int32 Amount)
	{
		const FString Key = SaveKeyFor(Crawler);
		if (Amount > 0 && !Key.IsEmpty())
		{
			GLive.FindOrAdd(Key).Meta.GoldReceived += Amount;
		}
	}

	TArray<FMarkedCrawler> ListMarked()
	{
		TArray<FMarkedCrawler> Out;
		for (const FString& Key : DCCProfile::KeysOnDisk())
		{
			const UDCCCrawlerSave* Copy = HasSave(Key) ? Cast<UDCCCrawlerSave>(UGameplayStatics::LoadGameFromSlot(SlotFor(Key), 0)) : nullptr;
			if (!Copy || Copy->Meta.Marks <= 0)
			{
				continue;
			}
			FMarkedCrawler& Row = Out.AddDefaulted_GetRef();
			Row.Key = Key;
			Row.Reason = Copy->Meta.MarkReason;
			Row.When = Copy->Meta.MarkedAt;
			Row.Backup = Copy->Meta.Backup.IsEmpty() ? FString() : Copy->Meta.BackupSummary;
			Row.bPardoned = Copy->Meta.Pardons >= Copy->Meta.Marks;
		}
		return Out;
	}

	bool Reinstate(UWorld* World, const FString& Key, FString& OutWhy)
	{
		UDCCCrawlerSave* Current = HasSave(Key) ? Cast<UDCCCrawlerSave>(UGameplayStatics::LoadGameFromSlot(SlotFor(Key), 0)) : nullptr;
		TArray<uint8> Raw;
		UDCCCrawlerSave* Old = Current && Unpack(Current->Meta.Backup, Raw) ? FromBytes(Raw) : nullptr;
		if (!Old)
		{
			OutWhy = TEXT("there is no backup of that account on this PC");
			return false;
		}
		FDCCCrawlerMeta Meta = Current->Meta;
		Meta.Pardons = Meta.Marks;
		Meta.bTrusted = true;
		++Meta.Epoch; // beats the reset copy on every PC
		Meta.Snaps.Reset();
		Meta.Backup.Reset();
		Meta.BackupSize = 0;
		Meta.BackupSummary = FString::Printf(TEXT("reinstated %s"), *FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M")));
		Old->Meta = Meta;
		Old->SavedAt = FDateTime::Now();

		// In play now: put it straight onto them.
		const TWeakObjectPtr<ADCCCharacterBase>* Owner = GOwners.Find(Key);
		ADCCCharacterBase* Crawler = Owner ? Owner->Get() : nullptr;
		if (Crawler && Crawler->bSaveHeld)
		{
			OutWhy = TEXT("they are on a loaner in a lane duel round; try again when it ends");
			return false;
		}
		if (Crawler)
		{
			FLive& Live = GLive.FindOrAdd(Key);
			Live.Meta = Meta;
			Live.bNoPush = false;
			Apply(Crawler, Old);
			Crawler->NoteCheatStrikes(0);
			Write(Crawler, Key, Live.Meta);
			if (Crawler->Onboarding)
			{
				Crawler->Onboarding->NotifyOwner(NSLOCTEXT("DCC", "CheatReinstated", "Zoe looked at the audit and put your account back. The mark is gone. Sorry about that."));
			}
		}
		else
		{
			GLive.Remove(Key);
			UGameplayStatics::SaveGameToSlot(Old, SlotFor(Key), 0);
		}
		UE_LOG(LogTemp, Warning, TEXT("[DCC Cheat] %s reinstated (%s)."), *Key, *Summarise(Old));
		return true;
	}
}

// ---------------------------------------------------------------------------
// Autosave
// ---------------------------------------------------------------------------

bool UDCCSaveSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && (World->WorldType == EWorldType::Game || World->WorldType == EWorldType::PIE);
}

void UDCCSaveSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() == NM_Client)
	{
		return;
	}
	TWeakObjectPtr<UWorld> WeakWorld(&InWorld);
	InWorld.GetTimerManager().SetTimer(AutosaveTimer, FTimerDelegate::CreateLambda([WeakWorld]()
	{
		DCCSave::SaveAll(WeakWorld.Get(), TEXT("Autosave"));
	}), 60.0f, /*bLoop=*/true);
}

void UDCCSaveSubsystem::Deinitialize()
{
	DCCSave::SaveAll(GetWorld(), TEXT("World closing"));
	Super::Deinitialize();
}

void DCCSave::ResetCrawler(UWorld* World, const FString& Key)
{
	if (Key.IsEmpty())
	{
		return;
	}
	// The live pawn (if any) must not write it straight back on the next autosave.
	GOwners.Remove(Key);
	// A fresh crawler with nothing in it, one epoch on, so it beats the copy on the player's own PC when they next join
	// (saves travel, 2026-12-09). A cheater mark, its backup and the play time stay: the mark is permanent.
	{
		const UDCCCrawlerSave* Old = Cast<UDCCCrawlerSave>(UGameplayStatics::LoadGameFromSlot(SlotFor(Key), 0));
		UDCCCrawlerSave* Fresh = Cast<UDCCCrawlerSave>(UGameplayStatics::CreateSaveGameObject(UDCCCrawlerSave::StaticClass()));
		if (Fresh)
		{
			Fresh->CrawlerId = FName(*Key);
			Fresh->SavedAt = FDateTime::Now();
			if (Old)
			{
				Fresh->Meta = Old->Meta;
			}
			if (const FLive* Live = GLive.Find(Key); Live && Live->Meta.Epoch > Fresh->Meta.Epoch)
			{
				Fresh->Meta = Live->Meta;
			}
			Fresh->Meta.Epoch += 100; // far past any copy on other PCs (each of their events adds one), so the reset sticks
			Fresh->Meta.Snaps.Reset();
			Fresh->Meta.GoldReceived = 0;
			UGameplayStatics::SaveGameToSlot(Fresh, SlotFor(Key), 0);
		}
		GLive.Remove(Key);
	}
	DCCProfile::ResetForKey(Key);
	if (World)
	{
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			if (It->GetPlayerState() && It->GetPlayerState()->GetPlayerName() == Key && It->Wallet)
			{
				It->Wallet->Tickets = DCCProfile::GetTickets(Key);
			}
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("[DCC Save] %s reset: dungeon save emptied, arcade records wiped"), *Key);
}

int32 DCCSave::ResetAll(UWorld* World)
{
	TArray<FString> Keys = DCCProfile::KeysOnDisk();
	for (const FName& Name : DCCSession::Roster())
	{
		Keys.AddUnique(Name.ToString());
	}
	for (const FString& Key : Keys)
	{
		ResetCrawler(World, Key);
	}
	UGameplayStatics::DeleteGameInSlot(TEXT("Continue"), 0); // the saved crawl
	UE_LOG(LogTemp, Warning, TEXT("[DCC Save] ALL progress reset (%d crawlers)"), Keys.Num());
	if (World && World->GetNetMode() != NM_Client)
	{
		DCCArcade::Travel(World, TEXT("Lobby")); // everyone reloads, fresh
	}
	return Keys.Num();
}

// ---------------------------------------------------------------------------
// Console
// ---------------------------------------------------------------------------

static void DCCSaveNowCommand(UWorld* World)
{
	DCCSave::SaveAll(World, TEXT("DCC.Save"));
}

static void DCCWipeSaveCommand(const TArray<FString>& Args)
{
	if (Args.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[DCC Save] Usage: DCC.WipeSave <Crawler>, e.g. DCC.WipeSave CJ"));
		return;
	}
	const FString Slot = TEXT("DCC_") + Args[0];
	// The live pawn (if any) must not write it straight back on the next autosave.
	GOwners.Remove(Args[0]);
	const bool bDeleted = UGameplayStatics::DeleteGameInSlot(Slot, 0);
	UE_LOG(LogTemp, Warning, TEXT("[DCC Save] %s %s. Rejoin (or respawn) to start that crawler fresh."),
		bDeleted ? TEXT("Deleted") : TEXT("No save named"), *Slot);
}

static void DCCReinstateCommand(const TArray<FString>& Args, UWorld* World)
{
	FString Why;
	const bool bOk = Args.Num() > 0 && DCCSave::Reinstate(World, Args[0], Why);
	UE_LOG(LogTemp, Warning, TEXT("[DCC Cheat] DCC.Reinstate %s: %s"), Args.Num() > 0 ? *Args[0] : TEXT("(nobody)"), bOk ? TEXT("done") : *Why);
}

static FAutoConsoleCommandWithWorldAndArgs GReinstateCmd(
	TEXT("DCC.Reinstate"),
	TEXT("DCC.Reinstate <Crawler>: (DM, for tests) what the DM panel's REINSTATE button does."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DCCReinstateCommand));

static FAutoConsoleCommandWithWorld GSaveNowCmd(
	TEXT("DCC.Save"),
	TEXT("Save every crawler now (the game also saves every minute)."),
	FConsoleCommandWithWorldDelegate::CreateStatic(&DCCSaveNowCommand));

static FAutoConsoleCommand GWipeSaveCmd(
	TEXT("DCC.WipeSave"),
	TEXT("DCC.WipeSave <Crawler>: delete that crawler's save on this machine."),
	FConsoleCommandWithArgsDelegate::CreateStatic(&DCCWipeSaveCommand));

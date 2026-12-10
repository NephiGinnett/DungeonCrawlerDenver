#include "Session/DCCProfile.h"
#include "Session/DCCDm.h"
#include "Session/DCCSaveSystem.h"

#include "Session/DCCIntegrity.h"
#include "Characters/DCCCharacterBase.h"
#include "Stats/DCCStatsComponent.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/SecureHash.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

namespace
{
	TMap<FString, TObjectPtr<UDCCProfileSave>>& Cache()
	{
		static TMap<FString, TObjectPtr<UDCCProfileSave>> Map;
		return Map;
	}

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
		return TEXT("Profile_") + Safe;
	}

	UDCCProfileSave* Open(const FString& Key)
	{
		if (Key.IsEmpty())
		{
			return nullptr;
		}
		if (TObjectPtr<UDCCProfileSave>* Found = Cache().Find(Key))
		{
			if (*Found)
			{
				return *Found;
			}
		}
		UDCCProfileSave* Profile = Cast<UDCCProfileSave>(UGameplayStatics::LoadGameFromSlot(SlotFor(Key), 0));
		if (!Profile)
		{
			Profile = Cast<UDCCProfileSave>(UGameplayStatics::CreateSaveGameObject(UDCCProfileSave::StaticClass()));
			Profile->PlayerKey = Key;
		}
		Profile->AddToRoot(); // cached for the life of the process, across level travel
		Cache().Add(Key, Profile);
		return Profile;
	}

	TSet<FString>& Dirty()
	{
		static TSet<FString> Keys;
		return Keys;
	}

	void Write(UDCCProfileSave* Profile)
	{
		if (Profile)
		{
			UGameplayStatics::SaveGameToSlot(Profile, SlotFor(Profile->PlayerKey), 0);
			Dirty().Add(Profile->PlayerKey);
		}
	}

	FString BaseSlotFor(const FString& Key)
	{
		return TEXT("ProfileBase_") + SlotFor(Key).RightChop(8); // "Profile_" off the front
	}

	UDCCProfileSave* FromBytes(const TArray<uint8>& Bytes)
	{
		return Bytes.IsEmpty() ? nullptr : Cast<UDCCProfileSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
	}

	/** How a stat merges: 0 add the difference, 1 keep the higher, 2 keep the lower. */
	int32 MergeRule(const FString& StatName)
	{
		FString Game, Stat;
		StatName.Split(TEXT("."), &Game, &Stat);
		if (Stat.StartsWith(TEXT("Fastest")) || Stat.StartsWith(TEXT("Shortest")))
		{
			return 2;
		}
		if (Stat.StartsWith(TEXT("Best")))
		{
			return 1;
		}
		// Truck and mine upgrade levels: a level, not an amount (Scrap is the Chop Shop's money and adds).
		if (Game == TEXT("Chop") && Stat != TEXT("Scrap"))
		{
			return 1;
		}
		return 0;
	}

	FString StatKey(FName Game, FName Stat)
	{
		return Game.ToString() + TEXT(".") + Stat.ToString();
	}
}

namespace DCCProfile
{
	static void UnionUploads(TArray<FDCCUpload>& Into, const TArray<FDCCUpload>& Extra);

	FString KeyFor(const APlayerState* PlayerState)
	{
		return PlayerState ? PlayerState->GetPlayerName() : FString();
	}

	void ResetForKey(const FString& Key)
	{
		UDCCProfileSave* Profile = Open(Key);
		if (!Profile)
		{
			return;
		}
		// The Safe Room's feature vote is one per account, forever (Zoe, 2026-12-03): no reset clears it.
		const FString VoteKey = StatKey(TEXT("FeatureVote"), TEXT("Choice"));
		const float* KeptVote = Profile->Stats.Find(VoteKey);
		const float Vote = KeptVote ? *KeptVote : 0.0f;
		Profile->Stats.Reset();
		if (Vote > 0.0f)
		{
			Profile->Stats.Add(VoteKey, Vote);
		}
		Profile->Cosmetics.Reset();
		Profile->Wearing.Reset();
		Profile->Trophies.Reset();
		Profile->Uploads.Reset();
		Profile->Revision += 1;
		Write(Profile);
		UGameplayStatics::DeleteGameInSlot(BaseSlotFor(Key), 0);
		UE_LOG(LogTemp, Warning, TEXT("[DCC Profile] %s's arcade records reset"), *Key);
	}

	TArray<FString> KeysOnDisk()
	{
		TArray<FString> Files, Keys;
		IFileManager::Get().FindFiles(Files, *FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SaveGames"), TEXT("*.sav")), true, false);
		for (const FString& File : Files)
		{
			FString Key = FPaths::GetBaseFilename(File);
			if (Key.RemoveFromStart(TEXT("Profile_")) || Key.RemoveFromStart(TEXT("DCC_")))
			{
				Keys.AddUnique(Key);
			}
		}
		Keys.Sort();
		return Keys;
	}

	float Get(const APlayerState* PlayerState, FName Game, FName Stat, float Default)
	{
		return GetForKey(KeyFor(PlayerState), Game, Stat, Default);
	}

	float GetForKey(const FString& Key, FName Game, FName Stat, float Default)
	{
		const UDCCProfileSave* Profile = Open(Key);
		const float* Value = Profile ? Profile->Stats.Find(StatKey(Game, Stat)) : nullptr;
		return Value ? *Value : Default;
	}

	bool RecordBest(const APlayerState* PlayerState, FName Game, FName Stat, float Value, bool bHigherIsBetter)
	{
		UDCCProfileSave* Profile = Open(KeyFor(PlayerState));
		if (!Profile)
		{
			return false;
		}
		const FString Key = StatKey(Game, Stat);
		const float* Old = Profile->Stats.Find(Key);
		const bool bBetter = !Old || (bHigherIsBetter ? Value > *Old : Value < *Old);
		if (bBetter)
		{
			Profile->Stats.Add(Key, Value);
			Write(Profile);
		}
		return bBetter;
	}

	void Add(const APlayerState* PlayerState, FName Game, FName Stat, float Delta)
	{
		UDCCProfileSave* Profile = Open(KeyFor(PlayerState));
		if (!Profile)
		{
			return;
		}
		Profile->Stats.FindOrAdd(StatKey(Game, Stat)) += Delta;
		Write(Profile);
	}

	void SetForKey(const FString& Key, FName Game, FName Stat, float Value)
	{
		if (UDCCProfileSave* Profile = Open(Key))
		{
			Profile->Stats.Add(StatKey(Game, Stat), Value);
			Write(Profile);
		}
	}

	const TCHAR* const BasePassword = TEXT("bidet");

	FString HashPassword(const FString& Key, const FString& Password)
	{
		return FMD5::HashAnsiString(*FString::Printf(TEXT("dcc-crawler|%s|%s"), *Key.ToLower(), *Password));
	}

	bool CheckPassword(const FString& Key, const FString& Hash)
	{
		// Zoe's is checked against the game itself, never a profile file (2026-12-09): profiles travel, and one on a PC she
		// never used holds the base password.
		if (DCCDm::IsDmKey(Key))
		{
			return DCCDm::CheckDmHash(Hash);
		}
		const UDCCProfileSave* Profile = Open(Key);
		if (!Profile || Hash.IsEmpty())
		{
			return false;
		}
		const FString Stored = Profile->PasswordHash.IsEmpty() ? HashPassword(Key, BasePassword) : Profile->PasswordHash;
		return Stored.Equals(Hash, ESearchCase::IgnoreCase);
	}

	bool ChangePassword(const FString& Key, const FString& OldHash, const FString& NewHash)
	{
		UDCCProfileSave* Profile = Open(Key);
		if (!Profile || NewHash.IsEmpty() || DCCDm::IsDmKey(Key) || !CheckPassword(Key, OldHash))
		{
			return false;
		}
		Profile->PasswordHash = NewHash;
		Write(Profile);
		return true;
	}

	// --- Tickets are gold now (2026-12-05) ------------------------------------------------
	// Zoe: "remove tickets. switch every ticket item to gold values instead." Every game still pays through
	// AddTickets and every shop still charges through SpendTickets, so those calls now move the crawler's GOLD
	// (UDCCStatsComponent, saved with the crawler). The profile's old "Arcade.Tickets" balance is kept only as a
	// holding pot: old tickets, and anything paid while no live crawler can take it (not spawned yet, or held by the
	// lane duel's loaner self). It pours into gold, one for one, as soon as the crawler can take it.

	namespace
	{
		const TCHAR* const PotGame = TEXT("Arcade");
		const TCHAR* const PotStat = TEXT("Tickets");

		/** The live, loaded crawler whose profile is Key, in any game world on this machine. */
		ADCCCharacterBase* LiveCrawlerFor(const FString& Key, bool bMustOwnGold)
		{
			if (Key.IsEmpty() || !GEngine)
			{
				return nullptr;
			}
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				UWorld* World = Context.World();
				if (!World || !World->IsGameWorld())
				{
					continue;
				}
				for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
				{
					ADCCCharacterBase* Crawler = *It;
					if (!Crawler || !Crawler->Stats || !Crawler->IsPlayerControlled() || KeyFor(Crawler->GetPlayerState()) != Key)
					{
						continue;
					}
					// Moving gold needs the host's own copy, loaded from the save and not a loaner self.
					if (bMustOwnGold && (!Crawler->HasAuthority() || !Crawler->bSaveLoaded || Crawler->bSaveHeld))
					{
						continue;
					}
					return Crawler;
				}
			}
			return nullptr;
		}

		int32 PotOf(const FString& Key)
		{
			return FMath::Max(0, FMath::RoundToInt(GetForKey(Key, PotGame, PotStat, 0.0f)));
		}

		/** Pours the holding pot into the live crawler's gold. Returns how much moved. */
		int32 DrainPot(const FString& Key)
		{
			const int32 Pot = PotOf(Key);
			ADCCCharacterBase* Crawler = Pot > 0 ? LiveCrawlerFor(Key, true) : nullptr;
			if (!Crawler)
			{
				return 0;
			}
			SetForKey(Key, PotGame, PotStat, 0.0f);
			Crawler->Stats->AddGold(Pot);
			DCCSave::NoteGoldReceived(Crawler, Pot); // old savings, not this session's earnings (DCCCheatCheck)
			UE_LOG(LogTemp, Log, TEXT("[DCC Gold] %s: %d old tickets poured into gold"), *Key, Pot);
			return Pot;
		}
	}

	int32 GetTickets(const FString& Key)
	{
		DrainPot(Key);
		const ADCCCharacterBase* Crawler = LiveCrawlerFor(Key, false);
		return PotOf(Key) + (Crawler ? Crawler->Stats->Gold : 0);
	}

	int32 AddTickets(const FString& Key, int32 Delta)
	{
		UDCCProfileSave* Profile = Open(Key);
		if (!Profile)
		{
			return 0;
		}
		// Garnished winnings (DCCIntegrity): what a caught cheater earns goes to the house for a while.
		if (Delta > 0 && DCCIntegrity::IsGarnished(Key))
		{
			UE_LOG(LogTemp, Log, TEXT("[DCC Integrity] %s: %d gold garnished"), *Key, Delta);
			return GetTickets(Key);
		}
		if (Delta > 0)
		{
			Profile->Stats.FindOrAdd(StatKey(TEXT("Arcade"), TEXT("TicketsEarned"))) += Delta; // lifetime winnings, kept for records
			Write(Profile);
		}
		DrainPot(Key);
		if (ADCCCharacterBase* Crawler = LiveCrawlerFor(Key, true))
		{
			if (Delta > 0)
			{
				Crawler->Stats->AddGold(Delta);
			}
			else if (Delta < 0)
			{
				Crawler->Stats->StealGold(-Delta);
			}
		}
		else
		{
			SetForKey(Key, PotGame, PotStat, float(FMath::Max(0, PotOf(Key) + Delta)));
		}
		return GetTickets(Key);
	}

	bool SpendTickets(const FString& Key, int32 Price)
	{
		if (Price < 0 || GetTickets(Key) < Price)
		{
			return false;
		}
		AddTickets(Key, -Price);
		return true;
	}

	int32 ConvertTicketsToGold(const FString& Key)
	{
		return DrainPot(Key);
	}

	TArray<FName> GetCosmetics(const FString& Key)
	{
		const UDCCProfileSave* Profile = Open(Key);
		return Profile ? Profile->Cosmetics : TArray<FName>();
	}

	void GrantCosmetic(const FString& Key, FName CosmeticId)
	{
		UDCCProfileSave* Profile = Open(Key);
		if (Profile && !Profile->Cosmetics.Contains(CosmeticId))
		{
			Profile->Cosmetics.Add(CosmeticId);
			Write(Profile);
		}
	}

	TMap<FName, FName> GetWearing(const FString& Key)
	{
		const UDCCProfileSave* Profile = Open(Key);
		return Profile ? Profile->Wearing : TMap<FName, FName>();
	}

	void SetWearing(const FString& Key, FName Slot, FName CosmeticId)
	{
		UDCCProfileSave* Profile = Open(Key);
		if (!Profile)
		{
			return;
		}
		if (CosmeticId.IsNone())
		{
			Profile->Wearing.Remove(Slot);
		}
		else
		{
			Profile->Wearing.Add(Slot, CosmeticId);
		}
		Write(Profile);
	}

	TMap<FName, int32> GetTrophies(const FString& Key)
	{
		const UDCCProfileSave* Profile = Open(Key);
		return Profile ? Profile->Trophies : TMap<FName, int32>();
	}

	void AddTrophy(const FString& Key, FName Id, int32 Count)
	{
		if (UDCCProfileSave* Profile = Open(Key))
		{
			Profile->Trophies.FindOrAdd(Id) += Count;
			Write(Profile);
		}
	}

	bool TakeTrophy(const FString& Key, FName Id)
	{
		UDCCProfileSave* Profile = Open(Key);
		int32* Have = Profile ? Profile->Trophies.Find(Id) : nullptr;
		if (!Have || *Have <= 0)
		{
			return false;
		}
		if (--*Have == 0)
		{
			Profile->Trophies.Remove(Id);
		}
		Write(Profile);
		return true;
	}

	FString Leaderboard(UWorld* World, FName Game, FName Stat, bool bHigherIsBetter, TFunction<FString(float)> Format)
	{
		const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
		if (!GameState)
		{
			return FString();
		}
		TArray<TPair<FString, float>> Rows;
		for (const APlayerState* PlayerState : GameState->PlayerArray)
		{
			const UDCCProfileSave* Profile = Open(KeyFor(PlayerState));
			if (const float* Value = Profile ? Profile->Stats.Find(StatKey(Game, Stat)) : nullptr)
			{
				Rows.Add({ KeyFor(PlayerState), *Value });
			}
		}
		Rows.Sort([bHigherIsBetter](const TPair<FString, float>& A, const TPair<FString, float>& B)
		{
			return bHigherIsBetter ? A.Value > B.Value : A.Value < B.Value;
		});
		FString Out;
		for (const TPair<FString, float>& Row : Rows)
		{
			Out += FString::Printf(TEXT("%s%s "), Out.IsEmpty() ? TEXT("") : TEXT("   "), *Row.Key) + Format(Row.Value);
		}
		return Out.IsEmpty() ? FString(TEXT("no records yet")) : Out;
	}
}

namespace DCCProfile
{
	TArray<uint8> Export(const FString& Key)
	{
		TArray<uint8> Bytes;
		if (UDCCProfileSave* Profile = Open(Key))
		{
			// Zoe's password hash never leaves her PC in a profile (2026-12-09): hers is checked against the game itself.
			const FString Hash = Profile->PasswordHash;
			if (DCCDm::IsDmKey(Key))
			{
				Profile->PasswordHash.Reset();
			}
			UGameplayStatics::SaveGameToMemory(Profile, Bytes);
			Profile->PasswordHash = Hash;
		}
		return Bytes;
	}

	TArray<uint8> ExportBase(const FString& Key)
	{
		TArray<uint8> Bytes;
		if (!Key.IsEmpty())
		{
			if (USaveGame* Base = UGameplayStatics::LoadGameFromSlot(BaseSlotFor(Key), 0))
			{
				if (UDCCProfileSave* BaseProfile = Cast<UDCCProfileSave>(Base); BaseProfile && DCCDm::IsDmKey(Key))
				{
					BaseProfile->PasswordHash.Reset();
				}
				UGameplayStatics::SaveGameToMemory(Base, Bytes);
			}
		}
		return Bytes;
	}

	/** The most tickets a visiting profile may bring: on a first visit, and earned away from this PC since the last. */
	static constexpr float MaxBroughtTickets = 3000.0f;
	static constexpr float MaxAwayTickets = 1500.0f;

	void BumpRevision(const FString& Key, int32 By)
	{
		if (UDCCProfileSave* Profile = Open(Key))
		{
			Profile->Revision += By;
			Write(Profile);
		}
	}

	bool MergeFromClient(const FString& Key, const TArray<uint8>& CurrentBytes, const TArray<uint8>& BaseBytes, FString* OutSuspicion)
	{
		UDCCProfileSave* Host = Open(Key);
		const UDCCProfileSave* Visitor = FromBytes(CurrentBytes);
		const UDCCProfileSave* Base = FromBytes(BaseBytes);
		// A copy older than the base it was synced from was replaced or reset on their PC: the base is their real profile.
		// (2026-12-07: build 2026-12-07.1732 shipped test profiles in Saved/ and the itch app wrote them over everyone's.
		// After an ordinary sync the two revisions are equal, and nothing on a guest's PC ever lowers them.)
		if (Base && (!Visitor || Visitor->Revision < Base->Revision) && Base->PlayerKey.Equals(Key, ESearchCase::IgnoreCase))
		{
			UE_LOG(LogTemp, Warning, TEXT("[DCC Profile] %s: their copy (revision %d) is older than their last sync (%d); using the sync."),
				*Key, Visitor ? Visitor->Revision : -1, Base->Revision);
			Visitor = Base;
		}
		if (!Host || !Visitor || !Visitor->PlayerKey.Equals(Key, ESearchCase::IgnoreCase))
		{
			return false;
		}
		const bool bHostEmpty = Host->Stats.IsEmpty() && Host->Cosmetics.IsEmpty() && Host->Trophies.IsEmpty() && Host->Uploads.IsEmpty();
		const int32 BaseRevision = Base ? Base->Revision : 0;
		if (bHostEmpty || Host->Revision < BaseRevision)
		{
			// This PC's copy is new or stale (the crawler has been merged somewhere newer since): theirs wins outright.
			Host->Stats = Visitor->Stats;
			// A first visit brings the whole copy. Its tickets are capped at what a lot of honest play could earn.
			if (float* Brought = Host->Stats.Find(StatKey(TEXT("Arcade"), TEXT("Tickets"))))
			{
				if (*Brought > MaxBroughtTickets)
				{
					if (OutSuspicion) { *OutSuspicion = FString::Printf(TEXT("arriving with %d gold nobody saw them earn"), FMath::RoundToInt(*Brought)); }
					*Brought = MaxBroughtTickets;
				}
			}
			Host->Cosmetics = Visitor->Cosmetics;
			Host->Wearing = Visitor->Wearing;
			Host->Trophies = Visitor->Trophies;
			if (Host->PasswordHash.IsEmpty() && !DCCDm::IsDmKey(Key))
			{
				Host->PasswordHash = Visitor->PasswordHash;
			}
			Host->Uploads = Visitor->Uploads;
			if (Host->Uploads.Num() > 30) { Host->Uploads.SetNum(30); }
			UE_LOG(LogTemp, Log, TEXT("[DCC Profile] %s: took their own copy (this PC's was %s)."), *Key, bHostEmpty ? TEXT("empty") : TEXT("older"));
		}
		else
		{
			// Add what they did since the copy they last saw. With no base (the first sync), that is all of it.
			TSet<FString> Names;
			for (const TPair<FString, float>& Pair : Host->Stats) { Names.Add(Pair.Key); }
			for (const TPair<FString, float>& Pair : Visitor->Stats) { Names.Add(Pair.Key); }
			for (const FString& Name : Names)
			{
				const float* Mine = Host->Stats.Find(Name);
				const float* Theirs = Visitor->Stats.Find(Name);
				const float* Was = Base ? Base->Stats.Find(Name) : nullptr;
				const int32 Rule = MergeRule(Name);
				float Result = Mine ? *Mine : 0.0f;
				if (Rule == 1)
				{
					Result = FMath::Max(Mine ? *Mine : -FLT_MAX, Theirs ? *Theirs : -FLT_MAX);
				}
				else if (Rule == 2)
				{
					Result = FMath::Min(Mine ? *Mine : FLT_MAX, Theirs ? *Theirs : FLT_MAX);
				}
				else
				{
					float Gain = (Theirs ? *Theirs : 0.0f) - (Was ? *Was : 0.0f);
					// Tickets earned away from this PC: a long solo night is a few hundred, never thousands (DCCIntegrity).
					if (Name == StatKey(TEXT("Arcade"), TEXT("Tickets")) && Gain > MaxAwayTickets)
					{
						if (OutSuspicion) { *OutSuspicion = FString::Printf(TEXT("bringing in %d gold from their own PC"), FMath::RoundToInt(Gain)); }
						Gain = MaxAwayTickets;
					}
					Result += Gain;
					Result = FMath::Max(0.0f, Result);
				}
				Host->Stats.Add(Name, Result);
			}
			for (const FName& Id : Visitor->Cosmetics) { Host->Cosmetics.AddUnique(Id); }
			if (!Visitor->Wearing.IsEmpty()) { Host->Wearing = Visitor->Wearing; } // what they last chose to wear
			TSet<FName> Ids;
			for (const TPair<FName, int32>& Pair : Host->Trophies) { Ids.Add(Pair.Key); }
			for (const TPair<FName, int32>& Pair : Visitor->Trophies) { Ids.Add(Pair.Key); }
			for (const FName& Id : Ids)
			{
				const int32 Count = Host->Trophies.FindRef(Id) + Visitor->Trophies.FindRef(Id) - (Base ? Base->Trophies.FindRef(Id) : 0);
				if (Count > 0) { Host->Trophies.Add(Id, Count); } else { Host->Trophies.Remove(Id); }
			}
			UnionUploads(Host->Uploads, Visitor->Uploads);
			UE_LOG(LogTemp, Log, TEXT("[DCC Profile] %s: merged their changes since revision %d."), *Key, BaseRevision);
		}
		Host->Revision = FMath::Max(Host->Revision, Visitor->Revision) + 1;
		Write(Host);
		return true;
	}

	void AdoptFromHost(const TArray<uint8>& Merged)
	{
		UDCCProfileSave* Incoming = FromBytes(Merged);
		if (!Incoming || Incoming->PlayerKey.IsEmpty())
		{
			return;
		}
		UDCCProfileSave* Local = Open(Incoming->PlayerKey);
		if (!Local)
		{
			return;
		}
		Local->Stats = Incoming->Stats;
		Local->Cosmetics = Incoming->Cosmetics;
		Local->Wearing = Incoming->Wearing;
		Local->Trophies = Incoming->Trophies;
		Local->Uploads = Incoming->Uploads;
		Local->Revision = Incoming->Revision;
		if (!Incoming->PasswordHash.IsEmpty() && !DCCDm::IsDmKey(Local->PlayerKey))
		{
			Local->PasswordHash = Incoming->PasswordHash;
		}
		if (DCCDm::IsDmKey(Local->PlayerKey))
		{
			Incoming->PasswordHash.Reset();
		}
		UGameplayStatics::SaveGameToSlot(Local, SlotFor(Local->PlayerKey), 0);
		UGameplayStatics::SaveGameToSlot(Incoming, BaseSlotFor(Local->PlayerKey), 0);
	}

	bool TakeDirty(const FString& Key)
	{
		return !Key.IsEmpty() && Dirty().Remove(Key) > 0;
	}

	static void UnionUploads(TArray<FDCCUpload>& Into, const TArray<FDCCUpload>& Extra)
	{
		TSet<FString> Seen;
		TArray<FDCCUpload> Merged;
		auto Take = [&](const TArray<FDCCUpload>& List)
		{
			for (const FDCCUpload& Post : List)
			{
				if (Post.Id.IsEmpty() || Seen.Contains(Post.Id) || Merged.Num() >= 30)
				{
					continue;
				}
				Seen.Add(Post.Id);
				Merged.Add(Post);
			}
		};
		Take(Into);
		Take(Extra);
		Into = Merged;
	}

	void AddUpload(const APlayerState* PlayerState, const FDCCUpload& Post)
	{
		UDCCProfileSave* Profile = Open(KeyFor(PlayerState));
		if (!Profile || Post.Id.IsEmpty())
		{
			return;
		}
		Profile->Uploads.RemoveAll([&Post](const FDCCUpload& Have) { return Have.Id == Post.Id; });
		Profile->Uploads.Insert(Post, 0);
		if (Profile->Uploads.Num() > 30)
		{
			Profile->Uploads.SetNum(30);
		}
		Write(Profile);
		UE_LOG(LogTemp, Log, TEXT("[DCC Social] saved '%s' for %s (%d on file)"), *Post.Title, *Profile->PlayerKey, Profile->Uploads.Num());
	}

	const TArray<FDCCUpload>& GetUploads(const FString& Key)
	{
		static const TArray<FDCCUpload> Empty;
		const UDCCProfileSave* Profile = Open(Key);
		return Profile ? Profile->Uploads : Empty;
	}
}

// Dev only (2026-11-16): look at a profile and fix one record, for undoing what test runs wrote into a real crawler.
//   DCC.Profile <Key>                         list every record, the tickets, owned items and trophies
//   DCC.ProfileFix <Key> <Game.Stat> <Value>  set a record ("-" removes it; Arcade.Tickets is the ticket balance)
static FAutoConsoleCommand GProfileDump(TEXT("DCC.Profile"), TEXT("DCC.Profile <Key>: (dev) list a profile's records."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
	{
		UDCCProfileSave* Profile = Args.Num() > 0 ? Open(Args[0]) : nullptr;
		if (!Profile)
		{
			return;
		}
		TArray<FString> Keys;
		Profile->Stats.GetKeys(Keys);
		Keys.Sort();
		for (const FString& K : Keys)
		{
			UE_LOG(LogTemp, Display, TEXT("[DCC Profile] %s %s = %g"), *Args[0], *K, Profile->Stats[K]);
		}
		for (const FName& Id : Profile->Cosmetics) { UE_LOG(LogTemp, Display, TEXT("[DCC Profile] %s owns %s"), *Args[0], *Id.ToString()); }
		for (const TPair<FName, int32>& T : Profile->Trophies) { UE_LOG(LogTemp, Display, TEXT("[DCC Profile] %s trophy %s x%d"), *Args[0], *T.Key.ToString(), T.Value); }
		for (const FDCCUpload& Post : Profile->Uploads)
		{
			UE_LOG(LogTemp, Display, TEXT("[DCC Profile] %s upload %s | %s | %s | views %d likes %d"),
				*Args[0], *Post.Game, *Post.Title, *Post.When, Post.Views, Post.Likes);
		}
		UE_LOG(LogTemp, Display, TEXT("[DCC Profile] %s revision %d, %d uploads, done"), *Args[0], Profile->Revision, Profile->Uploads.Num());
	}));

static FAutoConsoleCommand GProfileFix(TEXT("DCC.ProfileFix"), TEXT("DCC.ProfileFix <Key> <Game.Stat> <Value|->: (dev) set or remove one record."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
	{
		UDCCProfileSave* Profile = Args.Num() > 2 ? Open(Args[0]) : nullptr;
		if (!Profile)
		{
			return;
		}
		if (Args[2] == TEXT("-"))
		{
			Profile->Stats.Remove(Args[1]);
		}
		else
		{
			Profile->Stats.Add(Args[1], FCString::Atof(*Args[2]));
		}
		Write(Profile);
		UE_LOG(LogTemp, Display, TEXT("[DCC Profile] %s %s -> %s"), *Args[0], *Args[1], *Args[2]);
	}));

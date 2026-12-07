#include "Arcade/DCCFeatureVote.h"

#include "Arcade/DCCArcadeGames.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "EngineUtils.h"
#include "Items/DCCInventoryComponent.h"
#include "Items/DCCLootBoxTypes.h"
#include "Session/DCCProfile.h"

namespace DCCFeatureVote
{
	const TArray<FOption>& Options()
	{
		// Votes are stored by position: add new options at the END, never reorder.
		static const TArray<FOption> All = {
			{ TEXT("Pets"), TEXT("PETS"),
				TEXT("A little companion that follows you into every game. Zophie's kitten is the first; more come from bosses and tubes."),
				FLinearColor(1.0f, 0.55f, 0.85f) },
			{ TEXT("Mounts"), TEXT("MOUNTS"),
				TEXT("Ride something through the World Dungeon. A llama with opinions, a shopping cart, a very patient elk."),
				FLinearColor(1.0f, 0.75f, 0.3f) },
			{ TEXT("Housing"), TEXT("YOUR OWN ROOM"),
				TEXT("A room off the Safe Room that is yours: trophies on the walls, a bed, a door you can lock on your friends."),
				FLinearColor(0.5f, 0.85f, 1.0f) },
			{ TEXT("Fishing"), TEXT("FISHING"),
				TEXT("A lake under the mine and a rod from the prize counter. Some of the fish fight back. One of them is a boss."),
				FLinearColor(0.35f, 0.9f, 0.6f) },
			{ TEXT("Duels"), TEXT("DUELS"),
				TEXT("Challenge a friend in the Safe Room's ring. The crowd bets gold and the System takes a cut."),
				FLinearColor(1.0f, 0.4f, 0.35f) },
			{ TEXT("Sponsors"), TEXT("SPONSOR GIFTS"),
				TEXT("Sponsors drop gifts into a run when the show is good. Every gift comes with a condition."),
				FLinearColor(0.85f, 0.7f, 1.0f) },
			{ TEXT("PhotoMode"), TEXT("PHOTO MODE"),
				TEXT("Freeze the game, pose the party, pick a filter, and post it to the show's feed for Fame."),
				FLinearColor(0.95f, 0.95f, 0.6f) },
			// Added 2026-12-04 at Zoe's request. Always add at the END: votes are stored by position.
			{ TEXT("Roguelike"), TEXT("MAKE IT A ROGUELIKE"),
				TEXT("Die once and start over. Every run a new deal, every floor a new mistake. The System is told this was a crowd favourite."),
				FLinearColor(1.0f, 0.45f, 0.35f) },
		};
		return All;
	}

	int32 VoteOf(const FString& Key)
	{
		return Key.IsEmpty() ? 0 : FMath::RoundToInt(DCCProfile::GetForKey(Key, TEXT("FeatureVote"), TEXT("Choice"), 0.0f));
	}

	TArray<int32> Tally(TArray<FString>* VotersOut)
	{
		TArray<int32> Counts;
		Counts.Init(0, Options().Num());
		if (VotersOut)
		{
			VotersOut->Init(FString(), Options().Num());
		}
		TArray<FString> Keys = DCCProfile::KeysOnDisk();
		Keys.Sort();
		for (const FString& Key : Keys)
		{
			const int32 Choice = VoteOf(Key);
			if (Counts.IsValidIndex(Choice - 1))
			{
				++Counts[Choice - 1];
				if (VotersOut)
				{
					FString& Names = (*VotersOut)[Choice - 1];
					Names += Names.IsEmpty() ? Key : TEXT(", ") + Key;
				}
			}
		}
		return Counts;
	}

	bool ServerCast(ADCCCharacterBase* Crawler, UDCCWalletComponent* Wallet, const FString& Key, int32 Choice)
	{
		if (!Crawler || !Wallet || Key.IsEmpty() || !Crawler->HasAuthority())
		{
			return false;
		}
		if (!Options().IsValidIndex(Choice - 1))
		{
			return false;
		}
		const int32 Before = VoteOf(Key);
		if (Before > 0)
		{
			Wallet->Tell(FString::Printf(TEXT("You already voted for %s. One vote per account."), Options()[Before - 1].Title));
			return false;
		}
		bool bAtBooth = false;
		for (TActorIterator<ADCCArcadeLobby> It(Crawler->GetWorld()); It; ++It)
		{
			bAtBooth |= !It->UsesVotePads() && FVector::Dist2D(Crawler->GetActorLocation(), It->FeatureBoothCenter()) < BoothReach;
		}
		if (!bAtBooth)
		{
			return false;
		}
		DCCProfile::SetForKey(Key, TEXT("FeatureVote"), TEXT("Choice"), float(Choice));
		Wallet->FeatureVote = uint8(Choice);
		DCCProfile::AddTickets(Key, RewardTickets);
		Wallet->Tickets = DCCProfile::GetTickets(Key);
		if (Crawler->Inventory)
		{
			Crawler->Inventory->GrantLootBox(EDCCLootBoxTier::Silver);
		}
		Wallet->Tell(FString::Printf(TEXT("Vote counted: %s. The System thanks you for your input and has filed it carefully. "
			"+%d gold and a Silver loot box."), Options()[Choice - 1].Title, RewardTickets));
		UE_LOG(LogTemp, Log, TEXT("[DCC FeatureVote] %s voted for %s"), *Key, Options()[Choice - 1].Id);
		return true;
	}
}

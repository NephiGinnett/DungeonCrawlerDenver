#pragma once

#include "CoreMinimal.h"

class ADCCCharacterBase;
class UDCCWalletComponent;

/**
 * THE SUGGESTION BOX (2026-12-03, Zoe: "a section in the safe room where players can vote once per account for the next
 * feature they'd like to see. Reward them for voting with a loot box or some tickets").
 *
 * A board on the Safe Room's west side (ADCCArcadeLobby::FeatureBoothCenter). Press E in front of it and the vote screen
 * opens (ADCCHUD::DrawFeatureVote), showing every option, its count, and who voted for it. One vote per account, FOREVER
 * (Zoe, 2026-12-03: "one time and permanent"): the choice is kept in the profile (Stats "FeatureVote.Choice", 1-based),
 * checked on the host, and no reset clears it (DCCProfile::ResetForKey keeps it, so the DM panel's resets do too).
 * The tally counts every profile on the host's disk. Voting pays a Silver loot box and RewardTickets tickets.
 *
 * To change the ballot: edit Options() below. Keep the order of existing entries, because votes are stored by position;
 * add new ones at the end.
 */
namespace DCCFeatureVote
{
	struct FOption
	{
		const TCHAR* Id;
		const TCHAR* Title;
		const TCHAR* Pitch;
		FLinearColor Colour;
	};

	const TArray<FOption>& Options();

	constexpr int32 RewardTickets = 50;
	/** How close to the booth's pad a vote must be cast from (cm). */
	constexpr float BoothReach = 900.0f;

	/** This account's vote, 1-based, or 0. Server (reads the host's profile). */
	int32 VoteOf(const FString& Key);

	/** Votes for each option, in Options() order, across every profile on this machine. Server. VotersOut, if given, gets
	 *  each option's voters as one comma-separated line of account names. */
	TArray<int32> Tally(TArray<FString>* VotersOut = nullptr);

	/** Server: cast Choice (1-based) for Crawler's account. Refused (with a notice) if they voted before, are not at the booth,
	 *  or the choice is out of range. Pays the reward. True when the vote counted. */
	bool ServerCast(ADCCCharacterBase* Crawler, UDCCWalletComponent* Wallet, const FString& Key, int32 Choice);
}

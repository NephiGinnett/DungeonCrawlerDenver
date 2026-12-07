#pragma once

#include "CoreMinimal.h"
#include "Arcade/DCCAudience.h"

/**
 * WHAT THE LIVE CHAT SAYS (2026-12-04, Zoe: "a much wider variety that can respond in the proper tone to what's going on
 * during the game ... when fighting the boss or getting close, the chat should start going crazy").
 *
 * Plain line pools, read by DCCAudience. Three kinds:
 *  - Moment lines: a reaction to one thing a crawler just did (a kill, a revive, a jackpot).
 *  - Mood lines: what the room sounds like right now (quiet, the boss is near, the boss fight, the boss nearly dead, the
 *    boss casting, the win, the wipe, someone on their last hit point). DCCAudience::Tick picks the mood and how fast chat
 *    talks in it; near and during a boss the chat floods.
 *  - Game lines: ambient chatter that belongs to one game (the Mountain, Repo Rally, the Ring, ...).
 *
 * Tokens: {Name} a crawler (who did it, or one picked to fit), {Boss} the boss's name. Lines are short, in the show's
 * voice, no em dashes, and original. Emotes are the drawn ones in Content/DCC/UI/Emotes, written :NAME:.
 */
namespace DCCAudienceLines
{
	enum class EMood : uint8
	{
		Idle,       // nothing much happening
		Approach,   // the crawlers are closing on a boss
		BossFight,  // the fight is on
		BossCast,   // the boss is winding up something big
		BossLow,    // the boss is nearly dead
		BossWon,    // the boss just fell
		BossLost,   // the boss won
		Clutch,     // a crawler is on almost no health
		Cute,       // Zophie's lair: nobody is fighting, chat is soft
	};

	const TArray<const TCHAR*>& ForMoment(DCCAudience::EMoment Kind);
	const TArray<const TCHAR*>& ForMood(EMood Mood);
	/** Ambient lines for one game (its ADCCArcadeArena::GetGameId), empty when it has none. */
	const TArray<const TCHAR*>& ForGame(FName GameId);
	/** Lines the whole chat copies at once when a boss is nearly dead or has just fallen: real chat's wall of one line. */
	const TArray<const TCHAR*>& Waves(EMood Mood);

	/** A viewer's handle: a fixed regular most of the time, a made-up one when the room is packed. */
	FString Handle(float Hype);
	/** Fills {Name} and {Boss}. */
	FString Fill(const TCHAR* Line, const FString& Name, const FString& Boss);
	/** Picks from a pool, avoiding lines said in the last minute or so. */
	const TCHAR* Pick(const TArray<const TCHAR*>& Pool);
}

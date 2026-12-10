#pragma once

#include "CoreMinimal.h"

class ADCCCharacterBase;
struct FDCCCrawlerMeta;
struct FDCCProgressSnap;

/**
 * The cheat check (2026-12-09, Zoe: "if anyone reaches an unreasonable amount of progress they will get a permanent
 * cheater mark and set back to level 1. Like, reaching max stats or max skills or money or something extremely
 * quickly").
 *
 * Two kinds of test, both run by the host on every save (DCCSave):
 *   - Impossible: numbers the game cannot produce at all (a level past the cap, more stat points than the level gives,
 *     a skill Rank past the cap, a fortune no game pays).
 *   - Too fast: XP, gold or skill Ranks gained faster than the most generous real play, measured against play time.
 *     Play time is counted by the host; the shortest window is 20 minutes, so one lucky jackpot is not a rate.
 *
 * The limits were set against the party's real saves (2026-12-09): nobody is near any of them. What happens on a
 * failed test (backup, reset, mark) is DCCSave's; this file only says whether, and why.
 */
namespace DCCCheatCheck
{
	/** Where the crawler stands now. */
	FDCCProgressSnap Measure(const ADCCCharacterBase* Crawler, const FDCCCrawlerMeta& Meta);

	/** A reason if the crawler holds a number the game cannot produce, else empty. */
	FString Impossible(const ADCCCharacterBase* Crawler);

	/** A reason if progress since any snapshot came faster than real play allows, else empty. */
	FString TooFast(const FDCCProgressSnap& Now, const FDCCCrawlerMeta& Meta, int32 Level, int32 XpToNext);

	/** Add a snapshot every ten minutes of play, and keep the last two hours of them. */
	void Remember(const FDCCProgressSnap& Now, FDCCCrawlerMeta& Meta);
}

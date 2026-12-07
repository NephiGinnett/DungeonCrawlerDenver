#pragma once

#include "CoreMinimal.h"

class ADCCCharacterBase;
class ADCCEnemyCharacter;

/**
 * The relationship web, phase 1 (2026-11-30; plan in Docs/relationship-web.md). A deed is reported once, at the moment it
 * happens; it is turned straight into what the rivals who saw it (and the friends they tell) think of the doer, and
 * forgotten. Opinion lives in the doer's MetBook as Warmth plus the last reason. Nothing here runs per frame.
 */
enum class EDCCDeed : uint8
{
	Traded,           // a fair sale either way
	Persuaded,        // talked them round
	PersuadeFailed,
	Intimidated,      // leaned on them and it worked: they comply, and remember
	IntimidateFailed,
	Stole,            // lifted something unseen by the owner (maybe), seen by others (maybe)
	StoleCaught,      // the owner noticed
	Gifted,           // gave them something for nothing (2026-12-07)
};

namespace DCCRivalDeeds
{
	/** Server. Value is the gold worth of whatever the deed involved (0 for talk). */
	void Report(ADCCCharacterBase* Doer, ADCCEnemyCharacter* Target, EDCCDeed Deed, int32 Value);

	/** Server. A rival's floor ended: bSurvived if they were still alive. Writes the ledger and every player's file on them. */
	void RecordFate(ADCCEnemyCharacter* Rival, bool bSurvived, const FString& Cause);
	/** Server. The floor is over: every rival still standing is recorded as having survived it. */
	void EndOfFloor(UWorld* World);

	/** A theft worth this much or more is confronted loudly (and announced); less is a calm word. */
	constexpr int32 LoudTheftValue = 60;
}

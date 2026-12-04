#pragma once

#include "CoreMinimal.h"
#include "Progression/DCCAchievementTypes.h"

class ADCCCharacterBase;
struct FDCCAchievementDef;

/**
 * What each crawler did on this floor, for the floor's superlative achievements (2026-12-03). Zoe first got an awards card
 * read out by Hiss, then asked for achievements instead: "Survived the first floor and soaked the most damage, etc".
 *
 * Fed by UDCCAchievementComponent::Record, so every counter the achievements already keep is counted here too, per floor.
 * Keyed by player name and kept on the host for the life of the process, because a crawler who dies is a new pawn with a new
 * component, and their deaths are exactly what these want to count. Reset when a fresh run starts.
 */
namespace DCCFloorTally
{
	DUNGEONCRAWLERDENVER_API void Reset();
	DUNGEONCRAWLERDENVER_API void Add(const AActor* Owner, EDCCAchievementStat Stat, int32 Amount);
	/** Dev: a score for a name with no pawn behind it. */
	DUNGEONCRAWLERDENVER_API void AddNamed(const FString& Name, EDCCAchievementStat Stat, int32 Amount);

	/** The superlatives as achievement rows (Stat is MAX: they never unlock from a counter, only from GrantFloorOne). */
	DUNGEONCRAWLERDENVER_API void AppendDefs(TArray<FDCCAchievementDef>& Out);

	/**
	 * Server, when Floor One's boss falls. For each superlative, the survivor (one of Survivors) with the highest count over
	 * the run, at or above its minimum, gets the achievement. Ties go to whoever got there first.
	 */
	DUNGEONCRAWLERDENVER_API void GrantFloorOne(const TArray<ADCCCharacterBase*>& Survivors);
}

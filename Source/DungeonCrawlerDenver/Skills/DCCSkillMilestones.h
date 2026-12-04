#pragma once

#include "CoreMinimal.h"

/**
 * Abilities by rank (2026-11-28, Zoe: "I'm looking forward to skills being more engaging", after Grok's skills mockup
 * listed what a skill unlocks at ranks 1, 3, 5, 7, 10 and 15).
 *
 * A rank still adds to the skill's d20 roll, as the books say. A milestone is something on top of that: at this rank
 * the skill starts doing a new thing. Each one here is real code (see where its constant is read); the SKILLS page
 * lists them and the crawler gets a notice the moment a rank unlocks one. Add an entry only when its code exists.
 *
 * Climbing is first because the Mountain is built on it.
 */
namespace DCCSkillMilestones
{
	struct FMilestone
	{
		int32 Rank = 1;
		const TCHAR* Name = TEXT("");
		const TCHAR* Line = TEXT("");
	};

	/** Every milestone for a skill, lowest rank first. Empty for a skill with none. */
	DUNGEONCRAWLERDENVER_API TArrayView<const FMilestone> For(FName SkillId);

	/** The milestone unlocked at exactly this rank, or null. */
	DUNGEONCRAWLERDENVER_API const FMilestone* At(FName SkillId, int32 Rank);

	// Climbing. Read in ADCCCharacterBase (TickStamina, Landed) and the Fourteener arena (gusts).
	constexpr int32 ClingRestRank = 3;          // hanging still 3 s or more costs half
	constexpr float ClingRestDelay = 3.0f;
	constexpr int32 SoftLandingRank = 5;        // falls are free 2 m further
	constexpr float SoftLandingMetres = 2.0f;
	constexpr int32 SecondGripRank = 7;         // once a minute, empty arms hang on with a fifth of the bar back
	constexpr float SecondGripCooldown = 60.0f;
	constexpr float SecondGripRefill = 0.2f;
	constexpr int32 DescentRank = 10;           // climbing down is free and half again as fast
	constexpr float DescentSpeedScale = 1.5f;
	constexpr int32 MountainLegsRank = 15;      // gusts push half as far, cost half, never tear you off
}

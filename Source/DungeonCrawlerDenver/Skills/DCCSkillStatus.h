#pragma once

#include "CoreMinimal.h"

struct FDCCSkillDef;

/**
 * Which skills actually do something in the game (2026-11-28, Zoe: "we might still have quite a few skills that are
 * loosely tied into the game or might even do nothing. Can you organize the skills so that we can start to fill those
 * in?"). The SKILLS page tags every skill with this and can filter to the ones still to fill in. The full audit, and
 * how it was done, is Docs/skills-audit.md.
 *
 * Keep this honest: when a skill gets real code, move it to Works here in the same change.
 */
namespace DCCSkillStatus
{
	enum class EStatus : uint8
	{
		Works,   // rolled or read by real gameplay code
		Partly,  // real code reads it, but only in one place or one game
		NotYet,  // nothing rolls it, or it casts with no effect written
	};

	struct FStatus
	{
		EStatus Status = EStatus::NotYet;
		const TCHAR* Note = TEXT("");
	};

	DUNGEONCRAWLERDENVER_API FStatus For(const FDCCSkillDef& Skill);
	DUNGEONCRAWLERDENVER_API const TCHAR* Label(EStatus Status);
}

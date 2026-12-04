#pragma once

#include "CoreMinimal.h"

class ADCCCharacterBase;

/**
 * Feedback for every hit, heal and cast (2026-11-28, Zoe: "make sure all damage or healing actions have some kind of
 * feedback, like a burst on the hit, a spell effect, a sound, all three, slight feedback from the one hit or the one
 * casting"). Cosmetic, on every machine, never on a dedicated server.
 *
 * Hung on the one place every health change passes through (ADCCCharacterBase::HandleHealthChangedForTicker), so a
 * swing, a spell, a thrown rock, an explosive, the lava and a fall all get it, with nothing to forget at a new source.
 * Sounds are made in code (DCCSynth), so there are no assets to import.
 */
namespace DCCFeedback
{
	/** Delta < 0: a thud and an impact burst, louder for a bigger share of health, and a small shake if it is you.
	 *  Delta > 0: a chime and a green sparkle. */
	void HealthChanged(ADCCCharacterBase* Who, int32 Delta);

	/** A skill went off: a whoosh at the caster, pitched by the kind of skill (EDCCSkillArchetype). */
	void Cast(ADCCCharacterBase* Caster, uint8 Archetype);

	/** Something set off (an explosive, fireworks): a bang at the spot, heard a long way. Sound only. */
	void Bang(UWorld* World, const FVector& At, float Size);
}

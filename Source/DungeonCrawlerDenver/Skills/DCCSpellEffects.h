#pragma once

#include "CoreMinimal.h"

class AActor;
class ADCCCharacterBase;
struct FDCCSkillDef;

/**
 * What a spell does besides its damage or healing (2026-12-08, Zoe: "spells that hook enemies and drag them, or blast them
 * away, spells that act as a giant shield or provide overheal for the party"). Each spell lists its extras here by id:
 * a hook that drags, a blast that throws, a root, fire, a chain that jumps, a mark, a taunt, a dash, a shield.
 * Server only; everything it changes reaches clients by the usual replication (movement, stats, burning).
 */
namespace DCCSpellEffects
{
	/** Who a shield goes to. */
	enum class EShield : uint8 { None, Caster, Party, Target };

	struct FEffect
	{
		const TCHAR* Id = nullptr;
		float Pull = 0.0f;          // drag foes hit to stand this far in front of the caster
		float Knock = 0.0f;         // throw foes hit away from the caster at this speed
		float RootSeconds = 0.0f;   // foes hit cannot move (monsters; a player only loses the attack bonus)
		float IgniteSeconds = 0.0f; // foes hit burn
		int32 Chain = 0;            // jumps on to this many more foes, each within 9 m of the last
		float MarkSeconds = 0.0f;   // foes hit take a third more from everything
		bool bTaunt = false;        // monsters hit turn on the caster
		float Dash = 0.0f;          // the caster lunges forward at this speed
		EShield ShieldTo = EShield::None;
		int32 Shield = 0;           // shield points (plus 2 a level of the caster)
		float ShieldSeconds = 12.0f;
		float Overheal = 0.0f;      // share of healing past full that becomes shield
		float FinishBelow = 0.0f;   // a foe left at or under this share of its health is hit a second time
		bool bRefundOnKill = false; // a kill with it puts it straight back off cooldown
	};

	const FEffect* Find(FName SkillId);

	/** Server, after a cast lands. Hits is who it was aimed at or caught; Each is a typical hit's size (for chains). Anyone
	 *  else it reaches (a chain's jumps) is added to Reached, in order. */
	void Apply(ADCCCharacterBase* Caster, const FDCCSkillDef& Skill, const TArray<ADCCCharacterBase*>& Hits, int32 Each,
		TArray<TObjectPtr<AActor>>& Reached);

	/** Share of healing past full that this caster's heal turns into shield (0 = none). A Line Coach always gets some. */
	float OverhealShare(const ADCCCharacterBase* Caster, FName SkillId);
}

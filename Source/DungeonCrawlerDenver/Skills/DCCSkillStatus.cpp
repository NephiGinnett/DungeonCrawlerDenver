#include "Skills/DCCSkillStatus.h"

#include "Skills/DCCSkillTypes.h"

namespace DCCSkillStatus
{
	FStatus For(const FDCCSkillDef& Skill)
	{
		// Skills real code reads by name. Found by searching Source/ for each id (Docs/skills-audit.md).
		struct FKnown { const TCHAR* Id; EStatus Status; const TCHAR* Note; };
		static const FKnown Known[] = {
			{ TEXT("Climbing"), EStatus::Works, TEXT("Hold to climb; rank makes it cheaper and faster, and unlocks abilities.") },
			{ TEXT("Athletics"), EStatus::Works, TEXT("Every rank makes sprinting cost less stamina.") },
			{ TEXT("HeavyArmorTraining"), EStatus::Works, TEXT("Every rank raises how much gear you wear before it slows stamina.") },
			{ TEXT("Throwing"), EStatus::Works, TEXT("Rank adds to the roll and the range of anything you throw.") },
			{ TEXT("GoblinExplosives"), EStatus::Works, TEXT("Handling goblin bombs: rank helps the throw; untrained is riskier.") },
			{ TEXT("ExplosivesHandling"), EStatus::Works, TEXT("Handling explosives that name it; untrained is risky.") },
			{ TEXT("IncendiaryDeviceHandling"), EStatus::Works, TEXT("Handling the two incendiaries that name it.") },
			{ TEXT("FirstImpressions"), EStatus::Works, TEXT("Intimidate: the talk menu rolls it.") },
			{ TEXT("QuickWit"), EStatus::Works, TEXT("Persuade: the talk menu rolls it.") },
			{ TEXT("FirstAid"), EStatus::Partly, TEXT("Only the Ring's Auditor checks it. No heal of its own yet.") },
			{ TEXT("Piloting"), EStatus::Partly, TEXT("Driving teaches and practises it, but rank does not change the car yet.") },
			{ TEXT("Axe"), EStatus::Works, TEXT("Attack skill: rank adds to hits with axes; rank 5 adds +1 to the die.") },
			{ TEXT("Club"), EStatus::Works, TEXT("Attack skill: rank adds to hits with clubs; rank 5 adds +1 to the die.") },
			{ TEXT("Dagger"), EStatus::Works, TEXT("Attack skill: rank adds to hits with knives; rank 5 adds +1 to the die.") },
			{ TEXT("Longsword"), EStatus::Works, TEXT("Attack skill: rank adds to hits with swords; rank 5 adds +1 to the die.") },
			{ TEXT("Polearm"), EStatus::Works, TEXT("Attack skill: rank adds to hits with polearms; rank 5 adds +1 to the die.") },
			{ TEXT("Warhammer"), EStatus::Works, TEXT("Attack skill: rank adds to hits with hammers; rank 5 adds +1 to the die.") },
			{ TEXT("ImprovisedWeapons"), EStatus::Works, TEXT("Attack skill: rank adds to hits with junk weapons; rank 5 adds +1 to the die.") },
		};
		for (const FKnown& K : Known)
		{
			if (Skill.SkillId == K.Id)
			{
				return { K.Status, K.Note };
			}
		}
		switch (Skill.Archetype)
		{
		case EDCCSkillArchetype::Damage:
			return { EStatus::Works, TEXT("Cast it from the belt: it rolls and deals damage.") };
		case EDCCSkillArchetype::Heal:
			return { EStatus::Works, TEXT("Cast it from the belt: it rolls and heals.") };
		case EDCCSkillArchetype::Check:
			return { EStatus::NotYet, TEXT("Nothing in the game rolls this check yet.") };
		// The skill handlers (2026-11-28, UDCCSkillComponent::ApplyArchetypeEffect): every kind does something now.
		case EDCCSkillArchetype::Buff:
			return { EStatus::Works, TEXT("You and friends nearby: + to attack rolls and take less damage, for a while.") };
		case EDCCSkillArchetype::Debuff:
			return { EStatus::Works, TEXT("Hostile targets: - to their attack rolls, and monsters slow down, for a while.") };
		case EDCCSkillArchetype::UtilityMovement:
			return { EStatus::Works, TEXT("A dash: launches you forward (Vault hops, Dive Roll stays low).") };
		case EDCCSkillArchetype::UtilityEnvironment:
			return { EStatus::Works, TEXT("A shove: knocks nearby hostiles back and staggers them.") };
		case EDCCSkillArchetype::Summon:
			return { EStatus::Works, TEXT("Calls one friend from the tubes (two from rank 5) to fight beside you for a while.") };
		default:
			return { EStatus::NotYet, TEXT("Casts and spends mana, but no effect is written yet.") };
		}
	}

	const TCHAR* Label(EStatus Status)
	{
		switch (Status)
		{
		case EStatus::Works: return TEXT("Works");
		case EStatus::Partly: return TEXT("Partly");
		default: return TEXT("Not yet");
		}
	}
}

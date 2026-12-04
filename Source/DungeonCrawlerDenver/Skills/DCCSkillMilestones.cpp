#include "Skills/DCCSkillMilestones.h"

namespace DCCSkillMilestones
{
	namespace
	{
		const FMilestone Climbing[] = {
			{ 1, TEXT("Hold to climb"), TEXT("Equip Climbing and hold left mouse at any rock face. Every rank makes it cheaper and faster.") },
			{ ClingRestRank, TEXT("Cling rest"), TEXT("Hold still on a face for 3 s and hanging there costs half the stamina.") },
			{ SoftLandingRank, TEXT("Soft landing"), TEXT("Falls are free up to 8 m instead of 6.") },
			{ SecondGripRank, TEXT("Second grip"), TEXT("Once a minute, when your arms give out on a face, you hang on with a fifth of your stamina back.") },
			{ DescentRank, TEXT("Controlled descent"), TEXT("Climbing down (hold right mouse) costs no stamina and goes half again as fast.") },
			{ MountainLegsRank, TEXT("Mountain legs"), TEXT("Gusts push you half as far, cost half as much, and never tear you off the wall.") },
		};
		const FMilestone Athletics[] = {
			{ 1, TEXT("Long stride"), TEXT("Every rank makes sprinting cost less stamina.") },
		};
		const FMilestone HeavyArmor[] = {
			{ 1, TEXT("Load bearer"), TEXT("Every rank raises how much gear you can wear before it slows your stamina coming back.") },
		};
	}

	TArrayView<const FMilestone> For(FName SkillId)
	{
		if (SkillId == TEXT("Climbing")) { return MakeArrayView(Climbing); }
		if (SkillId == TEXT("Athletics")) { return MakeArrayView(Athletics); }
		if (SkillId == TEXT("HeavyArmorTraining")) { return MakeArrayView(HeavyArmor); }
		return TArrayView<const FMilestone>();
	}

	const FMilestone* At(FName SkillId, int32 Rank)
	{
		for (const FMilestone& M : For(SkillId))
		{
			if (M.Rank == Rank)
			{
				return &M;
			}
		}
		return nullptr;
	}
}

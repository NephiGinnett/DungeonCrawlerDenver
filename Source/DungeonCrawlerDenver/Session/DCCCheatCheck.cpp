#include "Session/DCCCheatCheck.h"

#include "Characters/DCCCharacterBase.h"
#include "Session/DCCSaveGame.h"
#include "Skills/DCCSkillComponent.h"
#include "Stats/DCCAbilityTypes.h"
#include "Stats/DCCRuleset.h"
#include "Stats/DCCStatsComponent.h"

namespace
{
	// --- Limits. Every one is far past the party's real saves (Zoe L11 3144 gold, Vaughn L9, Athletics 12). ---------

	/** No game pays this much gold, and nobody is near it. */
	constexpr int64 GoldCeiling = 100000;
	/** Base scores may run this far past the points the level gives (old saves spent a point early). */
	constexpr int32 ScoreSlack = 2;

	/** The shortest window a rate is judged over: one lucky jackpot is not a rate. */
	constexpr double MinWindowSeconds = 20.0 * 60.0;
	/** Free XP, gold and Ranks before any rate counts (a quest turn-in, a boss, a chest). */
	constexpr double XpAllowance = 3000.0;
	constexpr double GoldAllowance = 2500.0;
	constexpr double RankAllowance = 8.0;
	/** Per hour of play. XP's limit grows with the level: six levels' worth an hour at the current level. */
	constexpr double XpPerHourFloor = 25000.0;
	constexpr double XpLevelsPerHour = 6.0;
	constexpr double GoldPerHour = 6000.0;
	constexpr double RanksPerHour = 40.0;

	constexpr double SnapEverySeconds = 10.0 * 60.0;
	constexpr int32 SnapsKept = 13; // two hours

	int32 AbilityCount()
	{
		return static_cast<int32>(EDCCAbility::MAX);
	}
}

namespace DCCCheatCheck
{
	FDCCProgressSnap Measure(const ADCCCharacterBase* Crawler, const FDCCCrawlerMeta& Meta)
	{
		FDCCProgressSnap Snap;
		Snap.PlaySeconds = Meta.PlaySeconds;
		if (!Crawler)
		{
			return Snap;
		}
		if (const UDCCStatsComponent* Stats = Crawler->Stats)
		{
			int64 Xp = FMath::Max(0, Stats->ExperiencePoints);
			const UDCCRuleset* Rules = Stats->GetRuleset();
			for (int32 L = 1; L < FMath::Clamp(Stats->Level, 1, 200); ++L)
			{
				Xp += Rules ? Rules->GetExperienceToNextLevel(L) : 0;
			}
			Snap.TotalXp = Xp;
			Snap.NetGold = static_cast<int64>(Stats->Gold) - Meta.GoldReceived;
		}
		if (const UDCCSkillComponent* Skills = Crawler->Skills)
		{
			for (const FDCCKnownSkill& Known : Skills->GetKnownSkills())
			{
				Snap.Ranks += FMath::Max(0, Known.Rank); // the earned Rank, never gear's bonus (GetSkillRank)
			}
		}
		return Snap;
	}

	FString Impossible(const ADCCCharacterBase* Crawler)
	{
		const UDCCStatsComponent* Stats = Crawler ? Crawler->Stats.Get() : nullptr;
		if (!Stats)
		{
			return FString();
		}
		if (Stats->Level < 1 || Stats->Level > Stats->MaxLevel)
		{
			return FString::Printf(TEXT("level %d (the cap is %d)"), Stats->Level, Stats->MaxLevel);
		}
		if (Stats->Gold < 0 || Stats->ExperiencePoints < 0)
		{
			return FString::Printf(TEXT("negative gold or XP (%d gold, %d XP)"), Stats->Gold, Stats->ExperiencePoints);
		}
		if (Stats->Gold > GoldCeiling)
		{
			return FString::Printf(TEXT("%d gold (no game pays that much)"), Stats->Gold);
		}

		// Base scores: the class's own start, plus the points the level gives.
		const ADCCCharacterBase* Default = Crawler->GetClass()->GetDefaultObject<ADCCCharacterBase>();
		const UDCCStatsComponent* DefaultStats = Default ? Default->Stats.Get() : nullptr;
		if (DefaultStats)
		{
			const int32 Earned = UDCCStatsComponent::StatPointsEarnedAt(Stats->Level);
			int32 Over = 0;
			for (int32 i = 0; i < AbilityCount(); ++i)
			{
				const EDCCAbility Ability = static_cast<EDCCAbility>(i);
				const int32 Score = Stats->AbilityScores.GetScore(Ability);
				const int32 Start = DefaultStats->AbilityScores.GetScore(Ability);
				if (Score < 0)
				{
					return FString::Printf(TEXT("a negative stat (%d)"), Score);
				}
				if (Score > Start + Earned + ScoreSlack)
				{
					return FString::Printf(TEXT("a stat of %d at level %d (start %d, %d points earned)"), Score, Stats->Level, Start, Earned);
				}
				Over += FMath::Max(0, Score - Start);
			}
			if (Over > Earned + ScoreSlack)
			{
				return FString::Printf(TEXT("%d stat points spent at level %d (%d earned)"), Over, Stats->Level, Earned);
			}
		}

		if (const UDCCSkillComponent* Skills = Crawler->Skills)
		{
			const UDCCRuleset* Rules = Stats->GetRuleset();
			const int32 MaxRank = Rules ? Rules->GetMaxSkillRank() : 15;
			for (const FDCCKnownSkill& Known : Skills->GetKnownSkills())
			{
				if (Known.Rank < 0 || Known.Rank > MaxRank)
				{
					return FString::Printf(TEXT("%s at Rank %d (the cap is %d)"), *Known.SkillId.ToString(), Known.Rank, MaxRank);
				}
			}
		}
		return FString();
	}

	FString TooFast(const FDCCProgressSnap& Now, const FDCCCrawlerMeta& Meta, int32 Level, int32 XpToNext)
	{
		const double XpPerHour = FMath::Max(XpPerHourFloor, XpLevelsPerHour * FMath::Max(1, XpToNext));
		for (const FDCCProgressSnap& Then : Meta.Snaps)
		{
			const double Played = Now.PlaySeconds - Then.PlaySeconds;
			if (Played < 0.0)
			{
				continue;
			}
			const double Hours = FMath::Max(Played, MinWindowSeconds) / 3600.0;
			const double Minutes = Played / 60.0;
			const double Xp = static_cast<double>(Now.TotalXp - Then.TotalXp);
			if ((Xp - XpAllowance) / Hours > XpPerHour)
			{
				return FString::Printf(TEXT("%.0f XP in %.0f minutes of play (level %d)"), Xp, Minutes, Level);
			}
			const double Gold = static_cast<double>(Now.NetGold - Then.NetGold);
			if ((Gold - GoldAllowance) / Hours > GoldPerHour)
			{
				return FString::Printf(TEXT("%.0f gold in %.0f minutes of play"), Gold, Minutes);
			}
			const double Ranks = static_cast<double>(Now.Ranks - Then.Ranks);
			if ((Ranks - RankAllowance) / Hours > RanksPerHour)
			{
				return FString::Printf(TEXT("%.0f skill Ranks in %.0f minutes of play"), Ranks, Minutes);
			}
		}
		return FString();
	}

	void Remember(const FDCCProgressSnap& Now, FDCCCrawlerMeta& Meta)
	{
		if (Meta.Snaps.IsEmpty() || Now.PlaySeconds - Meta.Snaps.Last().PlaySeconds >= SnapEverySeconds)
		{
			Meta.Snaps.Add(Now);
		}
		if (Meta.Snaps.Num() > SnapsKept)
		{
			Meta.Snaps.RemoveAt(0, Meta.Snaps.Num() - SnapsKept);
		}
	}
}

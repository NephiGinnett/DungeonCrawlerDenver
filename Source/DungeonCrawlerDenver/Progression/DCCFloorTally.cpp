#include "Progression/DCCFloorTally.h"

#include "Characters/DCCCharacterBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Progression/DCCAchievementComponent.h"

namespace
{
	struct FTally
	{
		TMap<FString, TMap<uint8, int32>> ByPlayer;
		TArray<FString> Order; // first seen first, for ties
	};

	FTally& Tally()
	{
		static FTally T;
		return T;
	}

	struct FSuperlative
	{
		EDCCAchievementStat Stat;
		const TCHAR* Id;
		const TCHAR* Name;
		const TCHAR* Line;
		int32 Minimum;
		int32 Experience;
		int32 Favor;
	};

	// "Survived Floor One and ..." The System's voice, per Docs/dungeon-tone-bible.md.
	const FSuperlative Superlatives[] = {
		{ EDCCAchievementStat::DamageTaken, TEXT("F1_PunchingBag"), TEXT("Human Punching Bag"),
			TEXT("Survived Floor One and soaked up more damage than anyone. Mostly with your face."), 50, 400, 20 },
		{ EDCCAchievementStat::DamageDealt, TEXT("F1_WreckingBall"), TEXT("The Wrecking Ball"),
			TEXT("Survived Floor One and dealt the most damage. The mountain has filed a complaint."), 50, 400, 20 },
		{ EDCCAchievementStat::Deaths, TEXT("F1_Respawn"), TEXT("Most Likely To Respawn"),
			TEXT("Survived Floor One, eventually. You died the most getting there. Our insurers have asked us to stop saying your name."), 1, 150, 15 },
		{ EDCCAchievementStat::Kills, TEXT("F1_Exterminator"), TEXT("The Exterminator"),
			TEXT("Survived Floor One with the most kills. The cave ecosystem will never recover. Good."), 3, 300, 15 },
		{ EDCCAchievementStat::FallsSurvived, TEXT("F1_Gravity"), TEXT("Gravity's Favourite"),
			TEXT("Survived Floor One and fell the most times doing it. Gravity is taking it personally."), 2, 150, 10 },
		{ EDCCAchievementStat::LavaDips, TEXT("F1_HotFeet"), TEXT("Hot Feet"),
			TEXT("Survived Floor One after standing in lava more than anyone. Lava is not a hot tub. We checked."), 1, 150, 10 },
		{ EDCCAchievementStat::ExplosivesThrown, TEXT("F1_Pyro"), TEXT("Certified Pyromaniac"),
			TEXT("Survived Floor One and threw the most explosives. Somewhere, a fire marshal sat bolt upright."), 1, 200, 15 },
		{ EDCCAchievementStat::RevivesGiven, TEXT("F1_Angel"), TEXT("Guardian Angel"),
			TEXT("Survived Floor One and picked the most crawlers back up off the floor. Get this one a halo."), 1, 300, 25 },
		{ EDCCAchievementStat::ChannelsBroken, TEXT("F1_UnionRep"), TEXT("Union Rep"),
			TEXT("Survived Floor One and broke the most golem channels. The hum would like a word."), 1, 250, 15 },
		{ EDCCAchievementStat::SpellsCast, TEXT("F1_Spammer"), TEXT("Spell Spammer"),
			TEXT("Survived Floor One and cast the most spells. Mana is a renewable resource, apparently."), 5, 200, 10 },
		{ EDCCAchievementStat::DrinksDowned, TEXT("F1_BarTab"), TEXT("The Bar Tab"),
			TEXT("Survived Floor One and drank the most on the job. Our sponsors salute you."), 2, 100, 10 },
		{ EDCCAchievementStat::ContainersLooted, TEXT("F1_Scavenger"), TEXT("Professional Scavenger"),
			TEXT("Survived Floor One and emptied the most crates. If it wasn't nailed down, it's in your bag."), 3, 150, 10 },
		{ EDCCAchievementStat::PocketsPicked, TEXT("F1_StickyFingers"), TEXT("Sticky Fingers"),
			TEXT("Survived Floor One and picked the most pockets. Everyone, check yours."), 1, 150, 10 },
		{ EDCCAchievementStat::NpcsKilled, TEXT("F1_PersonOfInterest"), TEXT("Person of Interest"),
			TEXT("Survived Floor One with the most locals on your conscience. They'll be back. They won't remember. We will."), 1, 0, 25 },
	};
}

void DCCFloorTally::Reset()
{
	Tally().ByPlayer.Reset();
	Tally().Order.Reset();
}

void DCCFloorTally::Add(const AActor* Owner, EDCCAchievementStat Stat, int32 Amount)
{
	const APawn* Pawn = Cast<APawn>(Owner);
	const APlayerState* PS = Pawn ? Pawn->GetPlayerState() : nullptr;
	if (!PS || Amount <= 0 || !Pawn->IsPlayerControlled())
	{
		return; // the party only: a rival's kills are not counted
	}
	AddNamed(PS->GetPlayerName(), Stat, Amount);
}

void DCCFloorTally::AddNamed(const FString& Name, EDCCAchievementStat Stat, int32 Amount)
{
	if (!Tally().ByPlayer.Contains(Name))
	{
		Tally().Order.Add(Name);
	}
	Tally().ByPlayer.FindOrAdd(Name).FindOrAdd(uint8(Stat)) += Amount;
}

void DCCFloorTally::AppendDefs(TArray<FDCCAchievementDef>& Out)
{
	for (const FSuperlative& S : Superlatives)
	{
		FDCCAchievementDef Row;
		Row.AchievementId = S.Id;
		Row.DisplayName = FText::FromString(S.Name);
		Row.Announcement = FText::FromString(S.Line);
		Row.Stat = EDCCAchievementStat::MAX;
		Row.Threshold = 1;
		Row.ExperienceReward = S.Experience;
		Row.FavorReward = S.Favor;
		Out.Add(Row);
	}
}

void DCCFloorTally::GrantFloorOne(const TArray<ADCCCharacterBase*>& Survivors)
{
	TMap<FString, ADCCCharacterBase*> ByName;
	for (ADCCCharacterBase* Crawler : Survivors)
	{
		if (Crawler && Crawler->GetPlayerState())
		{
			ByName.Add(Crawler->GetPlayerState()->GetPlayerName(), Crawler);
		}
	}
	for (const FSuperlative& S : Superlatives)
	{
		ADCCCharacterBase* Best = nullptr;
		int32 BestValue = 0;
		for (const FString& Name : Tally().Order)
		{
			ADCCCharacterBase* const* Crawler = ByName.Find(Name);
			const int32* Value = Tally().ByPlayer[Name].Find(uint8(S.Stat));
			if (Crawler && Value && *Value >= S.Minimum && *Value > BestValue)
			{
				Best = *Crawler;
				BestValue = *Value;
			}
		}
		if (UDCCAchievementComponent* Achievements = Best ? Best->FindComponentByClass<UDCCAchievementComponent>() : nullptr)
		{
			UE_LOG(LogTemp, Log, TEXT("[DCC Superlative] %s -> %s (%d)"), S.Id, *Best->GetPlayerState()->GetPlayerName(), BestValue);
			Achievements->Grant(FName(S.Id));
		}
	}
}

#include "Progression/DCCAchievementComponent.h"
#include "Characters/DCCEnemyCharacter.h"
#include "Progression/DCCFloorTally.h"
#include "Arcade/DCCAudience.h"
#include "Characters/DCCReactions.h"

#include "Characters/DCCCharacterBase.h"
#include "Stats/DCCStatsComponent.h"
#include "Favor/DCCFavorComponent.h"
#include "Items/DCCInventoryComponent.h"
#include "Combat/DCCGameState.h"
#include "Engine/DataTable.h"
#include "GameFramework/PlayerController.h"
#include "UI/DCCHUD.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Casino Cascade rows. They live here so a win counts before anyone reimports the DataTable. */
	void AppendCasinoAchievements(TArray<FDCCAchievementDef>& Out)
	{
		auto Add = [&Out](const TCHAR* Id, const TCHAR* Name, const TCHAR* Line, EDCCAchievementStat Stat, int32 Threshold, int32 Experience, int32 Favor)
		{
			for (const FDCCAchievementDef& Existing : Out)
			{
				if (Existing.AchievementId == Id)
				{
					return;
				}
			}
			FDCCAchievementDef Row;
			Row.AchievementId = Id;
			Row.DisplayName = FText::FromString(Name);
			Row.Announcement = FText::FromString(Line);
			Row.Stat = Stat;
			Row.Threshold = Threshold;
			Row.ExperienceReward = Experience;
			Row.FavorReward = Favor;
			Out.Add(Row);
		};

		Add(TEXT("OnTheBoard"), TEXT("On The Board"),
			TEXT("The house paid twenty-five gold. Someone in the booth wrote the name on a card."),
			EDCCAchievementStat::CasinoTicketsWon, 25, 40, 5);
		Add(TEXT("HotTable"), TEXT("Hot Table"),
			TEXT("One hundred gold, out of the pit and into a pocket. The floor manager is smiling. That is not a good sign."),
			EDCCAchievementStat::CasinoTicketsWon, 100, 80, 10);
		Add(TEXT("TheRoomNoticed"), TEXT("The Room Noticed"),
			TEXT("Five hundred gold. Casino Cascade has started introducing them as a regular. They did not agree to this."),
			EDCCAchievementStat::CasinoTicketsWon, 500, 150, 20);
		Add(TEXT("AgainstTheHouse"), TEXT("Against The House"),
			TEXT("A table lost. The audience made a noise. The house will remember the noise."),
			EDCCAchievementStat::CasinoWins, 1, 40, 8);
		Add(TEXT("RegularAtThePit"), TEXT("Regular At The Pit"),
			TEXT("Ten hands, taken off the house. June has stopped explaining the rules."),
			EDCCAchievementStat::CasinoWins, 10, 100, 15);
		// The Integrity Office's (2026-11-22, Zoe: "Can you also add an achievement for cheating"). The audience pays
		// favor for a villain. The XP is zero, because the System has some standards.
		Add(TEXT("TamperingWithTheEvidence"), TEXT("Tampering With The Evidence"),
			TEXT("Caught with a hand in the numbers. The audience has never been more engaged. Legal has been notified. Legal is also engaged."),
			EDCCAchievementStat::CheatsCaught, 1, 0, 25);
		Add(TEXT("RepeatOffender"), TEXT("Repeat Offender"),
			TEXT("Three strikes. In most places that means out. Here it means merchandise."),
			EDCCAchievementStat::CheatsCaught, 3, 0, 40);
		Add(TEXT("TheLoudOne"), TEXT("The Loud One"),
			TEXT("One spin paid fifty or more. The wheel is still moving in the replay. So is the chat."),
			EDCCAchievementStat::CasinoJackpot, 1, 80, 20);
	}

	/**
	 * The crawl's achievements (2026-12-03, Zoe: "if you can, think out quite a few more achievements"). Written in code like the
	 * casino's, so they need no table import. The System's voice: dry, delighted by suffering, always thinking about ratings
	 * (Docs/dungeon-tone-bible.md). Bigger milestones on the old stats, then the mine's own: loot boxes, explosives, drinks,
	 * revives, spells, falls, lava, rivals, cave creatures, the undead, golems, the hum, the old miner, and the Resinator.
	 */
	void AppendCrawlAchievements(TArray<FDCCAchievementDef>& Out)
	{
		auto Add = [&Out](const TCHAR* Id, const TCHAR* Name, const TCHAR* Line, EDCCAchievementStat Stat, int32 Threshold, int32 Experience, int32 Favor, bool bSecret = false)
		{
			for (const FDCCAchievementDef& Existing : Out)
			{
				if (Existing.AchievementId == Id)
				{
					return;
				}
			}
			FDCCAchievementDef Row;
			Row.AchievementId = Id;
			Row.DisplayName = FText::FromString(Name);
			Row.Announcement = FText::FromString(Line);
			Row.Stat = Stat;
			Row.Threshold = Threshold;
			Row.ExperienceReward = Experience;
			Row.FavorReward = Favor;
			Row.bSecret = bSecret;
			Out.Add(Row);
		};
		using S = EDCCAchievementStat;

		// Bigger numbers on the old stats.
		Add(TEXT("CancelledForViolence"), TEXT("Cancelled For Violence"), TEXT("Five hundred kills. Three sponsors have pulled out. Eleven have pulled in. The math favors you."), S::Kills, 500, 3000, 80);
		Add(TEXT("CleaningCrew"), TEXT("Cleaning Crew"), TEXT("Twenty-five rooms cleared. Facilities would like to know if you are hiring."), S::EncountersCleared, 25, 800, 30);
		Add(TEXT("Collateral"), TEXT("Collateral"), TEXT("Ten thousand points of damage dealt. Insurance has stopped returning our calls."), S::DamageDealt, 10000, 800, 25);
		Add(TEXT("DemolitionDerby"), TEXT("Demolition Derby"), TEXT("Fifty thousand damage. Somewhere, a structural engineer felt that."), S::DamageDealt, 50000, 2500, 60);
		Add(TEXT("LoadBearing"), TEXT("Load-Bearing"), TEXT("Ten thousand damage taken, and still upright. The audience has started a pool on how."), S::DamageTaken, 10000, 1500, 40);
		Add(TEXT("Polymath"), TEXT("Polymath"), TEXT("Twenty-five skill ranks. You are now good at several things, which in here mostly means several ways to die."), S::SkillRanksGained, 25, 1000, 30);
		Add(TEXT("DoubleDigits"), TEXT("Double Digits"), TEXT("Ten levels. The System has moved your file from the stack marked 'soon' to the stack marked 'later'."), S::LevelsGained, 10, 0, 40);
		Add(TEXT("PeakProgramming"), TEXT("Peak Programming"), TEXT("Level twenty. There is nowhere higher to go, which is exactly what we tell the ones who climb."), S::LevelsGained, 19, 0, 100);
		Add(TEXT("VerticalIntegration"), TEXT("Vertical Integration"), TEXT("A kilometre of climbing. Your hands have filed a complaint. It has been denied."), S::MetresClimbed, 1000, 1500, 40);
		Add(TEXT("HandSanitizer"), TEXT("Sponsored By Hand Sanitizer"), TEXT("Twenty-five fist bumps. A sponsor has noticed. It sells soap."), S::FistBumps, 25, 600, 50);
		Add(TEXT("FrequentFlyer"), TEXT("Frequent Flyer"), TEXT("Twenty-five deaths. You have earned a loyalty card. It does nothing. Neither, apparently, do you."), S::Deaths, 25, 0, 30, true);
		Add(TEXT("Hoarder"), TEXT("Hoarder"), TEXT("A hundred containers emptied. A reality show about your inventory is in development."), S::ContainersLooted, 100, 1200, 35);
		Add(TEXT("HighRoller"), TEXT("High Roller"), TEXT("Fifty hands off the house. The casino has assigned you a personal greeter. The greeter is armed."), S::CasinoWins, 50, 400, 30);
		Add(TEXT("WhaleWatching"), TEXT("Whale Watching"), TEXT("Twenty-five hundred gold won. The house has opened a file. It is thick already."), S::CasinoTicketsWon, 2500, 300, 40);
		// Granted only (Stat MAX): the whole party jumps into the World Dungeon's portal within 3 s (2026-12-06, Zoe).
		Add(TEXT("Cannonball"), TEXT("Cannonball!"), TEXT("The whole party hit the portal inside three seconds. The judges gave the splash a nine point four."), S::MAX, 1, 300, 40);
		// Granted only: Old Gus's hidden quest (2026-12-07). The whole of Fort Tiner talked out before the lava, and you out alive too.
		Add(TEXT("LiveUnboxing"), TEXT("Live Unboxing"), TEXT("Every box you had, opened on the big screen with five people watching. The comments are already arguing about your rolls."), S::MAX, 1, 300, 50);
		Add(TEXT("BasicTraining"), TEXT("Basic Training"), TEXT("Every station in the Training Grounds, done at least once. You are now qualified to die in the real thing."), S::MAX, 1, 200, 25);
		Add(TEXT("GetOutOfDodge"), TEXT("Get Out of Dodge"), TEXT("You asked the one question nobody in Fort Tiner ever had. The whole town walked out. So did the goat."), S::MAX, 1, 800, 60);

		// The boss.
		Add(TEXT("RockBottom"), TEXT("Rock Bottom"), TEXT("The Red Rock Resinator is gravel. Floor One has no landlord. Ratings for the hum segment were extraordinary."), S::BossesDefeated, 1, 1500, 60);
		Add(TEXT("BossRush"), TEXT("Boss Rush"), TEXT("Five bosses down. Management has started writing them smaller contracts."), S::BossesDefeated, 5, 4000, 100);
		Add(TEXT("RequiredReading"), TEXT("Required Reading"), TEXT("You read a dead man's note before the fight. Most crawlers read it after, as a ghost."), S::MinersNoteRead, 1, 100, 10);
		Add(TEXT("SignalJammer"), TEXT("Signal Jammer"), TEXT("A channel broken mid-hum. The golem looked betrayed. Golems do not have faces. It managed."), S::ChannelsBroken, 1, 150, 15);
		Add(TEXT("FeedbackLoop"), TEXT("Feedback Loop"), TEXT("Ten channels broken. The hum has started humming nervously."), S::ChannelsBroken, 10, 600, 30);
		Add(TEXT("RockPaperCrawler"), TEXT("Rock, Paper, Crawler"), TEXT("A golem, broken. Rock loses to you. We are updating the rules."), S::GolemsKilled, 1, 200, 15);
		Add(TEXT("QuarryForeman"), TEXT("Quarry Foreman"), TEXT("Five golems in pieces. You could build a nice patio out of what is left."), S::GolemsKilled, 5, 800, 30);

		// The people (2026-12-03: NPCs are targetable now, and they come back).
		Add(TEXT("MemoryHole"), TEXT("Memory Hole"), TEXT("You killed someone who was only ever trying to sell you things. They will be back. They will not remember. You will."), S::NpcsKilled, 1, 0, 25, true);
		Add(TEXT("NoWitnesses"), TEXT("No Witnesses"), TEXT("Five townsfolk. The System has reclassified you from 'contestant' to 'weather event'."), S::NpcsKilled, 5, 0, 40, true);
		Add(TEXT("LightFingers"), TEXT("Light Fingers"), TEXT("A pocket picked clean. The audience gasped, then checked its own pockets."), S::PocketsPicked, 1, 50, 10);
		Add(TEXT("CareerCriminal"), TEXT("Career Criminal"), TEXT("Ten pockets picked. Somewhere a sponsor that sells gloves just sat up."), S::PocketsPicked, 10, 400, 25);

		// The mine's residents.
		Add(TEXT("PestControl"), TEXT("Pest Control"), TEXT("Ten cave creatures cleared. The spiders have hired a lawyer."), S::CaveCreaturesKilled, 10, 300, 15);
		Add(TEXT("ExterminationContract"), TEXT("Extermination Contract"), TEXT("Fifty cave creatures. The ecosystem down there is now just you."), S::CaveCreaturesKilled, 50, 1200, 35);
		Add(TEXT("StillDead"), TEXT("Still Dead"), TEXT("You killed something that was already dead. It is now more dead. The paperwork is confusing."), S::UndeadKilled, 1, 120, 10);
		Add(TEXT("GraveShift"), TEXT("Grave Shift"), TEXT("Twenty-five of the mine's dead, put back down. The union would like a word about overtime."), S::UndeadKilled, 25, 900, 30);
		Add(TEXT("CompetitiveEdge"), TEXT("Competitive Edge"), TEXT("Another crawler, retired by your hand. Their fans are furious. Your fans are multiplying."), S::RivalsKilled, 1, 250, 20);
		Add(TEXT("ThinningTheHerd"), TEXT("Thinning The Herd"), TEXT("Ten rival crawlers. The System thanks you for helping with the budget."), S::RivalsKilled, 10, 1200, 45);

		// Your toys.
		Add(TEXT("UnboxingVideo"), TEXT("Unboxing Video"), TEXT("A loot box, opened on camera. The reaction shot is being cut into an ad."), S::LootBoxesOpened, 1, 50, 10);
		Add(TEXT("BrandLoyalty"), TEXT("Brand Loyalty"), TEXT("Ten loot boxes. The sponsors are thrilled. Your therapist will be too, eventually."), S::LootBoxesOpened, 10, 300, 20);
		Add(TEXT("GachaGremlin"), TEXT("Gacha Gremlin"), TEXT("Fifty boxes. You are no longer opening them. They are opening you."), S::LootBoxesOpened, 50, 1000, 40);
		Add(TEXT("FireInTheHole"), TEXT("Fire In The Hole"), TEXT("Something thrown, something exploded. Mining as it was always meant to be."), S::ExplosivesThrown, 1, 75, 10);
		Add(TEXT("PermitRevoked"), TEXT("Mining Permit Revoked"), TEXT("Twenty-five explosives thrown. The mine has asked you to stop improving it."), S::ExplosivesThrown, 25, 700, 30);
		Add(TEXT("HydrationCheck"), TEXT("Hydration Check"), TEXT("A drink, downed. Remember to stay hydrated between near-death experiences."), S::DrinksDowned, 1, 25, 5);
		Add(TEXT("TabOpen"), TEXT("Keep The Tab Open"), TEXT("Twenty drinks. The bartender knows your order. The bartender fears your order."), S::DrinksDowned, 20, 400, 20);
		Add(TEXT("HedgeWizard"), TEXT("Hedge Wizard"), TEXT("Ten spells cast. Not all of them on purpose."), S::SpellsCast, 10, 150, 10);
		Add(TEXT("ManaJunkie"), TEXT("Mana Junkie"), TEXT("A hundred spells. Your blood is mostly sparkles now. This is not covered."), S::SpellsCast, 100, 800, 30);
		Add(TEXT("ArcaneOverexposure"), TEXT("Arcane Overexposure"), TEXT("Five hundred spells. The System's lawyers have started using the word 'phenomenon'."), S::SpellsCast, 500, 2500, 60);

		// Your friends.
		Add(TEXT("NotOnMyWatch"), TEXT("Not On My Watch"), TEXT("A downed crawler, back on their feet because of you. The audience pretended not to cry."), S::RevivesGiven, 1, 150, 20);
		Add(TEXT("FieldMedic"), TEXT("Field Medic"), TEXT("Ten revivals. You are now the reason the death count is disappointing. Management is torn."), S::RevivesGiven, 10, 900, 45);

		// Your mistakes.
		Add(TEXT("GravitysRegular"), TEXT("Gravity's Regular"), TEXT("Ten falls that hurt and did not kill. Gravity is starting to take it personally."), S::FallsSurvived, 10, 300, 15);
		Add(TEXT("StuckTheLanding"), TEXT("Stuck The Landing"), TEXT("Fifteen metres, straight down, and you walked it off. Mostly walked."), S::BigFallsSurvived, 1, 250, 25, true);
		Add(TEXT("TheFloorWasLava"), TEXT("The Floor Was, In Fact, Lava"), TEXT("You stepped in lava. On purpose? The replay says no. The replay is being shown on loop."), S::LavaDips, 1, 0, 15, true);
		Add(TEXT("HeatResistant"), TEXT("Heat Resistant"), TEXT("Ten trips into the lava. You are not resistant. You are just stubborn."), S::LavaDips, 10, 0, 30, true);
	}

	void CollectAchievements(const UDataTable* Table, TArray<FDCCAchievementDef>& Out)
	{
		Out.Reset();
		if (Table)
		{
			static const FString Context(TEXT("DCCAchievementComponent"));
			TArray<FDCCAchievementDef*> Rows;
			Table->GetAllRows<FDCCAchievementDef>(Context, Rows);
			for (const FDCCAchievementDef* Row : Rows)
			{
				if (Row)
				{
					Out.Add(*Row);
				}
			}
		}
		AppendCasinoAchievements(Out);
		AppendCrawlAchievements(Out);
		DCCFloorTally::AppendDefs(Out); // the floor's superlatives (2026-12-03)
	}
}

UDCCAchievementComponent::UDCCAchievementComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	// Defaulted here rather than left for a per-Blueprint assignment because the
	// failure mode is silent: no table means no rows means nothing ever fires,
	// with nothing logged. A default that is right for this project beats an
	// empty slot nobody notices. Still overridable in the Details panel.
	static ConstructorHelpers::FObjectFinder<UDataTable> DefaultTable(
		TEXT("/Game/DCC/Progression/DT_DCCAchievements.DT_DCCAchievements"));
	if (DefaultTable.Succeeded())
	{
		AchievementTable = DefaultTable.Object;
	}
}

void UDCCAchievementComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UDCCAchievementComponent, Progress);
	DOREPLIFETIME(UDCCAchievementComponent, StatTotals);
}

void UDCCAchievementComponent::BeginPlay()
{
	Super::BeginPlay();

	// Achievements belong to players. They are global and personal - "put down 200
	// things", not "cleared room 3" - so a mob accumulating its own kill count is
	// replicated state nobody will ever read.
	//
	// Decided once here rather than checked in Record, because the answer cannot
	// change during a life and Record is called several times per swing.
	const ADCCCharacterBase* Character = Cast<ADCCCharacterBase>(GetOwner());
	// Players only (2026-12-04, Zoe: "the 'setback' one" fired over and over). Allies, rivals, summoned friends and
	// recruits are all ADCCEnemyCharacter and count as crawlers, so each one's first death announced Setback to
	// everyone; with nineteen rivals on the Mountain that was most of the feed. Their achievements were never saved
	// or shown anywhere, so nothing is lost.
	bTracksAchievements = Character && Character->IsCrawler() && !Character->IsA<ADCCEnemyCharacter>();

	if (!bTracksAchievements)
	{
		// Left empty rather than zero-filled, so a mob replicates two empty arrays
		// instead of a ten-element one.
		SetIsReplicated(false);
		return;
	}

	// Sized once so Record never has to grow it mid-fight, and so a stat added to
	// the enum later cannot index past the end of a save made before it existed.
	StatTotals.SetNumZeroed(static_cast<int32>(EDCCAchievementStat::MAX));
}

UDCCAchievementComponent* UDCCAchievementComponent::Find(AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UDCCAchievementComponent>() : nullptr;
}

void UDCCAchievementComponent::RecordFor(AActor* Actor, EDCCAchievementStat Stat, int32 Amount)
{
	if (UDCCAchievementComponent* Component = Find(Actor))
	{
		Component->Record(Stat, Amount);
	}
}

int32 UDCCAchievementComponent::GetStatTotal(EDCCAchievementStat Stat) const
{
	const int32 Index = static_cast<int32>(Stat);

	return StatTotals.IsValidIndex(Index) ? StatTotals[Index] : 0;
}

void UDCCAchievementComponent::Record(EDCCAchievementStat Stat, int32 Amount)
{
	if (GetOwnerRole() != ROLE_Authority || Amount <= 0 || !bTracksAchievements)
	{
		return;
	}

	const int32 Index = static_cast<int32>(Stat);
	if (!StatTotals.IsValidIndex(Index))
	{
		// BeginPlay has not run yet, or the enum grew. Either way, growing here is
		// safer than dropping the record on the floor.
		StatTotals.SetNumZeroed(static_cast<int32>(EDCCAchievementStat::MAX));

		if (!StatTotals.IsValidIndex(Index))
		{
			return;
		}
	}

	StatTotals[Index] += Amount;
	DCCFloorTally::Add(GetOwner(), Stat, Amount); // Hiss's floor awards

	EvaluateUnlocks(Stat);
}

FDCCAchievementProgress& UDCCAchievementComponent::FindOrAddProgress(FName AchievementId)
{
	for (FDCCAchievementProgress& Entry : Progress)
	{
		if (Entry.AchievementId == AchievementId)
		{
			return Entry;
		}
	}

	FDCCAchievementProgress NewEntry;
	NewEntry.AchievementId = AchievementId;

	return Progress[Progress.Add(NewEntry)];
}

void UDCCAchievementComponent::EvaluateUnlocks(EDCCAchievementStat Stat)
{
	const int32 Total = GetStatTotal(Stat);

	TArray<FDCCAchievementDef> Rows;
	CollectAchievements(AchievementTable, Rows);

	for (const FDCCAchievementDef& Row : Rows)
	{
		if (Row.Stat != Stat)
		{
			continue;
		}

		FDCCAchievementProgress& Entry = FindOrAddProgress(Row.AchievementId);
		Entry.Progress = Total;

		if (Entry.bUnlocked || Total < Row.Threshold)
		{
			continue;
		}

		Entry.bUnlocked = true;
		Entry.UnlockedAtSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

		Unlock(Row);
	}
}

void UDCCAchievementComponent::Grant(FName AchievementId)
{
	if (GetOwnerRole() != ROLE_Authority || !bTracksAchievements)
	{
		return;
	}
	TArray<FDCCAchievementDef> Rows;
	CollectAchievements(AchievementTable, Rows);
	for (const FDCCAchievementDef& Row : Rows)
	{
		if (Row.AchievementId != AchievementId)
		{
			continue;
		}
		FDCCAchievementProgress& Entry = FindOrAddProgress(Row.AchievementId);
		if (Entry.bUnlocked)
		{
			return;
		}
		Entry.Progress = Row.Threshold;
		Entry.bUnlocked = true;
		Entry.UnlockedAtSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		Unlock(Row);
		return;
	}
}

void UDCCAchievementComponent::Unlock(const FDCCAchievementDef& Achievement)
{
	AActor* Owner = GetOwner();

	// The announcement is the whole point. An achievement nobody sees fire is a
	// counter, and the fiction is a broadcast - the audience finds out.
	const FText Line = Achievement.Announcement.IsEmpty()
		? FText::Format(
			NSLOCTEXT("DCC", "AchievementGenericLine", "Achievement unlocked: {0}."),
			Achievement.DisplayName)
		: Achievement.Announcement;

	ADCCGameState::Log(Owner, EDCCLogCategory::Achievement, Line);

	// Unlocking is not paying out. XP and Favor wait for Server_ClaimReward, so
	// a session that unlocks six achievements mid-fight gets six things to open
	// afterward rather than six numbers that ticked up somewhere off-screen.
	OnAchievementUnlocked.Broadcast(this, Achievement);
	DCCAudience::Moment(this, Cast<ADCCCharacterBase>(GetOwner()), DCCAudience::EMoment::Achievement);
	if (ADCCCharacterBase* Achiever = Cast<ADCCCharacterBase>(GetOwner()))
	{
		Achiever->ReactTo(DCCReactions::MomentWin, false);
	}

	UE_LOG(LogTemp, Log, TEXT("DCCAchievement: %s unlocked '%s'."),
		*GetNameSafe(Owner), *Achievement.AchievementId.ToString());

	TArray<FString> Pay;
	if (Achievement.ExperienceReward > 0)
	{
		Pay.Add(FString::Printf(TEXT("+%d XP"), Achievement.ExperienceReward));
	}
	if (Achievement.FavorReward != 0)
	{
		Pay.Add(FString::Printf(TEXT("%+d favor"), Achievement.FavorReward));
	}
	if (Achievement.LootBoxReward != EDCCLootBoxTier::None)
	{
		const TCHAR* Box = TEXT("loot box");
		switch (Achievement.LootBoxReward)
		{
		case EDCCLootBoxTier::Bronze: Box = TEXT("Bronze loot box"); break;
		case EDCCLootBoxTier::Silver: Box = TEXT("Silver loot box"); break;
		case EDCCLootBoxTier::Gold: Box = TEXT("Gold loot box"); break;
		case EDCCLootBoxTier::Platinum: Box = TEXT("Platinum loot box"); break;
		case EDCCLootBoxTier::Legendary: Box = TEXT("Legendary loot box"); break;
		case EDCCLootBoxTier::Celestial: Box = TEXT("Celestial loot box"); break;
		default: break;
		}
		Pay.Add(Box);
	}
	const FString Reward = Pay.Num() > 0 ? FString::Join(Pay, TEXT("  ")) : TEXT("on the record");
	Client_PushAchievement(Achievement.DisplayName.ToString(), Reward);
}

void UDCCAchievementComponent::Client_PushAchievement_Implementation(const FString& Title, const FString& Reward)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC && GetWorld())
	{
		PC = GetWorld()->GetFirstPlayerController();
	}
	if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		Hud->PushAchievement(Title, Reward);
	}
}

void UDCCAchievementComponent::DebugAnnounce(const FString& Title, int32 Experience, int32 Favor)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	FDCCAchievementDef Row;
	Row.AchievementId = FName(*FString::Printf(TEXT("Dev_%s"), *Title));
	Row.DisplayName = FText::FromString(Title);
	Row.ExperienceReward = Experience;
	Row.FavorReward = Favor;
	Unlock(Row);
}

void UDCCAchievementComponent::GetPendingRewardIds(TArray<FName>& OutIds) const
{
	OutIds.Reset();

	for (const FDCCAchievementProgress& Entry : Progress)
	{
		if (Entry.bUnlocked && !Entry.bRewardClaimed)
		{
			OutIds.Add(Entry.AchievementId);
		}
	}
}

bool UDCCAchievementComponent::HasPendingRewards() const
{
	for (const FDCCAchievementProgress& Entry : Progress)
	{
		if (Entry.bUnlocked && !Entry.bRewardClaimed)
		{
			return true;
		}
	}

	return false;
}

void UDCCAchievementComponent::RequestClaimReward(FName AchievementId)
{
	if (GetOwnerRole() == ROLE_Authority)
	{
		Server_ClaimReward_Implementation(AchievementId);
		return;
	}

	Server_ClaimReward(AchievementId);
}

void UDCCAchievementComponent::Server_ClaimReward_Implementation(FName AchievementId)
{
	FDCCAchievementProgress* Entry = nullptr;
	for (FDCCAchievementProgress& Candidate : Progress)
	{
		if (Candidate.AchievementId == AchievementId)
		{
			Entry = &Candidate;
			break;
		}
	}

	// Not unlocked, or already opened - either way there is nothing to pay.
	// Re-checked here rather than trusted from the client, same reason every
	// other server entry point in this project re-checks its own gate.
	if (!Entry || !Entry->bUnlocked || Entry->bRewardClaimed)
	{
		return;
	}

	TArray<FDCCAchievementDef> Rows;
	CollectAchievements(AchievementTable, Rows);
	const FDCCAchievementDef* Row = Rows.FindByPredicate(
		[AchievementId](const FDCCAchievementDef& Candidate) { return Candidate.AchievementId == AchievementId; });
	if (!Row)
	{
		return;
	}

	Entry->bRewardClaimed = true;

	AActor* Owner = GetOwner();

	if (Row->ExperienceReward > 0)
	{
		if (UDCCStatsComponent* Stats = Owner ? Owner->FindComponentByClass<UDCCStatsComponent>() : nullptr)
		{
			Stats->AddExperience(Row->ExperienceReward);
		}
	}

	if (Row->FavorReward != 0)
	{
		if (UDCCFavorComponent* FavorComponent = Owner ? Owner->FindComponentByClass<UDCCFavorComponent>() : nullptr)
		{
			FavorComponent->AwardFavor(
				Row->FavorReward,
				EDCCFavorEvent::DirectorCall,
				Row->DisplayName);
		}
	}

	if (Row->LootBoxReward != EDCCLootBoxTier::None)
	{
		if (UDCCInventoryComponent* Inventory = Owner ? Owner->FindComponentByClass<UDCCInventoryComponent>() : nullptr)
		{
			Inventory->GrantLootBox(Row->LootBoxReward);
		}
	}

	ADCCGameState::Log(Owner, EDCCLogCategory::Achievement, FText::Format(
		NSLOCTEXT("DCC", "AchievementRewardClaimed", "{0} opens the reward for {1}."),
		FText::FromString(GetNameSafe(Owner)), Row->DisplayName));

	OnRewardClaimed.Broadcast(this, *Row);
}

bool UDCCAchievementComponent::IsUnlocked(FName AchievementId) const
{
	for (const FDCCAchievementProgress& Entry : Progress)
	{
		if (Entry.AchievementId == AchievementId)
		{
			return Entry.bUnlocked;
		}
	}

	return false;
}

int32 UDCCAchievementComponent::GetUnlockedCount() const
{
	int32 Count = 0;

	for (const FDCCAchievementProgress& Entry : Progress)
	{
		Count += Entry.bUnlocked ? 1 : 0;
	}

	return Count;
}

void UDCCAchievementComponent::GetVisibleAchievements(TArray<FDCCAchievementDef>& OutAchievements) const
{
	OutAchievements.Reset();

	TArray<FDCCAchievementDef> Rows;
	CollectAchievements(AchievementTable, Rows);

	for (const FDCCAchievementDef& Row : Rows)
	{
		// A secret stays off the list until it fires, so the surprise survives a
		// player reading the menu before they have earned anything.
		if (Row.bSecret && !IsUnlocked(Row.AchievementId))
		{
			continue;
		}

		OutAchievements.Add(Row);
	}
}

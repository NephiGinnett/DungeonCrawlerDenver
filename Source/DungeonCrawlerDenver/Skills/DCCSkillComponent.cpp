#include "Skills/DCCSkillComponent.h"
#include "Dialogue/DCCDialogueNPC.h"
#include "Skills/DCCSkillMilestones.h"
#include "Characters/DCCCrawlerDossier.h"
#include "Characters/DCCFeedback.h"
#include "GameFramework/PlayerState.h"
#include "Session/DCCSession.h"
#include "Characters/DCCAllyCharacters.h"
#include "Arcade/DCCSummons.h"
#include "Arcade/DCCWalletComponent.h"
#include "Skills/DCCSpellBook.h"
#include "Skills/DCCSpellFx.h"
#include "Classes/DCCClassPerks.h"

#include "Characters/DCCCharacterBase.h"
#include "Arcade/DCCSiegeHooks.h"
#include "Classes/DCCBasicClasses.h"
#include "Stats/DCCStatsComponent.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "Stats/DCCRuleset.h"
#include "Engine/World.h"
#include "Engine/DataTable.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "Components/SkeletalMeshComponent.h"
#include "Combat/DCCGameState.h"
#include "Quests/DCCQuestComponent.h"
#include "Progression/DCCAchievementComponent.h"
#include "UI/DCCEventLogTypes.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"
#include "Skills/DCCSpellEffects.h"

UDCCSkillComponent::UDCCSkillComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	// Defaulted for the same reason as the achievement/quest/dialogue/equipment
	// tables: an unassigned table fails silently. This one hid for longer than
	// the others precisely because the silence is total - GrantStartingSkills
	// returns 0, KnownSkills stays empty, and every character just melees
	// forever with no error anywhere. Still overridable per-Blueprint.
	static ConstructorHelpers::FObjectFinder<UDataTable> DefaultTable(
		TEXT("/Game/DCC/Skills/DT_DCCSkills.DT_DCCSkills"));
	if (DefaultTable.Succeeded())
	{
		SkillTable = DefaultTable.Object;
	}
}

void UDCCSkillComponent::BeginPlay()
{
	Super::BeginPlay();

	// Server only: KnownSkills is replicated, so granting on clients too would
	// briefly double every character's kit until the next update overwrote it.
	if (GetOwnerRole() == ROLE_Authority)
	{
		GrantStartingSkills();
	}
}

int32 UDCCSkillComponent::GrantStartingSkills()
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCSkillComponent::GrantStartingSkills called on a client; ignoring."));
		return 0;
	}

	if (!SkillTable || StartingSkillIds.IsEmpty())
	{
		return 0;
	}

	int32 GrantedCount = 0;

	for (const FName& SkillId : StartingSkillIds)
	{
		if (SkillId.IsNone())
		{
			continue;
		}

		// GrantSkill validates the id against the table and logs a missing row,
		// which is the single most likely authoring mistake here - a renamed row
		// leaves a character silently unable to do the thing they were built around.
		if (GrantSkill(SkillId, StartingSkillRank))
		{
			++GrantedCount;
		}
	}

	return GrantedCount;
}

void UDCCSkillComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UDCCSkillComponent, KnownSkills);
	DOREPLIFETIME_CONDITION(UDCCSkillComponent, MetBook, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCSkillComponent, BeltPins, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCSkillComponent, bAutoPotions, COND_OwnerOnly);
}

ADCCCharacterBase* UDCCSkillComponent::GetOwningCharacter() const
{
	return Cast<ADCCCharacterBase>(GetOwner());
}

UDCCStatsComponent* UDCCSkillComponent::GetOwnerStats() const
{
	const ADCCCharacterBase* Character = GetOwningCharacter();
	return Character ? Character->Stats : nullptr;
}

bool UDCCSkillComponent::FindSkill(FName SkillId, FDCCSkillDef& OutSkill) const
{
	if (SkillId.IsNone())
	{
		return false;
	}

	static const FString ContextString(TEXT("DCCSkillComponent::FindSkill"));

	// Resolved from the table rather than from KnownSkills so that an untrained
	// attempt can still find the definition it needs to roll against.
	const FDCCSkillDef* Row = SkillTable ? SkillTable->FindRow<FDCCSkillDef>(SkillId, ContextString, false) : nullptr;
	if (!Row)
	{
		// The class spell book (2026-11-22): spells defined in code. A table row of the same id wins.
		if (!DCCSpellBook::Find(SkillId, OutSkill))
		{
			return false;
		}
		DCCSpellBook::ApplyPresentation(OutSkill);
		DCCClassPerks::AdjustSkill(Cast<ADCCCharacterBase>(GetOwner()), OutSkill);
		return true;
	}

	OutSkill = *Row;

	if (OutSkill.SkillId.IsNone())
	{
		OutSkill.SkillId = SkillId;
	}
	// The Fab effect table wins over whatever the row was authored with (the old campfire, sparks and snow).
	DCCSpellBook::ApplyPresentation(OutSkill);
	// Class perks change a skill's cost, wait and area for whoever casts it.
	DCCClassPerks::AdjustSkill(Cast<ADCCCharacterBase>(GetOwner()), OutSkill);

	return true;
}

FDCCKnownSkill* UDCCSkillComponent::FindKnownSkill(FName SkillId)
{
	return KnownSkills.FindByPredicate(
		[SkillId](const FDCCKnownSkill& Known) { return Known.SkillId == SkillId; });
}

const FDCCKnownSkill* UDCCSkillComponent::FindKnownSkill(FName SkillId) const
{
	return KnownSkills.FindByPredicate(
		[SkillId](const FDCCKnownSkill& Known) { return Known.SkillId == SkillId; });
}

bool UDCCSkillComponent::IsSkillKnown(FName SkillId) const
{
	return FindKnownSkill(SkillId) != nullptr;
}

int32 UDCCSkillComponent::GetSkillRank(FName SkillId) const
{
	const FDCCKnownSkill* Known = FindKnownSkill(SkillId);
	int32 Rank = Known ? Known->Rank : 0;
	// Gear on top (the Ring's title belt). Advancement reads Known->Rank directly, so this never makes a skill
	// harder to level.
	if (const ADCCCharacterBase* Owner = Cast<ADCCCharacterBase>(GetOwner()))
	{
		if (Owner->Equipment)
		{
			Rank += Owner->Equipment->GetSkillRankBonus(SkillId);
		}
	}
	return FMath::Max(0, Rank);
}

bool UDCCSkillComponent::HasAdvancementMark(FName SkillId) const
{
	const FDCCKnownSkill* Known = FindKnownSkill(SkillId);
	return Known && Known->bAdvancementMark;
}

void UDCCSkillComponent::MarkSkillUsed(FName SkillId)
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		return;
	}

	if (FDCCKnownSkill* Known = FindKnownSkill(SkillId))
	{
		Known->bAdvancementMark = true;
		AddPractice(*Known);
	}
}

void UDCCSkillComponent::AddPractice(FDCCKnownSkill& Known)
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	double& Last = LastPracticeAt.FindOrAdd(Known.SkillId, -1000.0);
	if (Now - Last < PracticeInterval)
	{
		return;
	}
	Last = Now;

	GainPractice(Known, 1.0f / FMath::Max(1.0f, PracticeTicksBase + PracticeTicksPerRank * Known.Rank));
}

bool UDCCSkillComponent::NoticePlace(FName PlaceId, const FString& Label)
{
	if (GetOwnerRole() != ROLE_Authority || PlaceId.IsNone() || SeenPlaces.Contains(PlaceId))
	{
		return false;
	}
	SeenPlaces.Add(PlaceId);

	static const FName Perception(TEXT("Perception"));
	if (!IsSkillKnown(Perception) && SeenPlaces.Num() >= PlacesToLearn)
	{
		GrantSkill(Perception, 1); // enough different places: you start to notice things
		if (const ADCCCharacterBase* Who = Cast<ADCCCharacterBase>(GetOwner()))
		{
			if (Who->Wallet)
			{
				Who->Wallet->Tell(TEXT("You are starting to notice things. Seeing new places trains Perception."));
			}
		}
	}
	else if (FDCCKnownSkill* Known = FindKnownSkill(Perception))
	{
		GainPractice(*Known, 1.0f / FMath::Max(1.0f, PlacesPerRankBase + PlacesPerRankStep * Known->Rank));
	}
	if (!Label.IsEmpty())
	{
		if (const ADCCCharacterBase* Who = Cast<ADCCCharacterBase>(GetOwner()))
		{
			if (Who->Wallet)
			{
				Who->Wallet->Tell(FString::Printf(TEXT("Noticed: %s. (%d places seen)"), *Label, SeenPlaces.Num()));
			}
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Perception] %s notices '%s' (%d places, rank %d)"), *GetNameSafe(GetOwner()), *PlaceId.ToString(),
		SeenPlaces.Num(), GetSkillRank(Perception));
	return true;
}

bool UDCCSkillComponent::MeetCrawler(int32 Code, const FString& Name, const FString& Place)
{
	if (GetOwnerRole() != ROLE_Authority || Code <= 0)
	{
		return false;
	}
	for (FString& Line : MetBook)
	{
		DCCDossier::FMet Met;
		if (DCCDossier::Decode(Line, Met) && Met.Code == Code)
		{
			return false; // already in the book
		}
	}
	DCCDossier::FMet Fresh;
	Fresh.Code = Code;
	Fresh.Name = Name;
	Fresh.Place = Place;
	MetBook.Add(DCCDossier::Encode(Fresh));
	// A whole crowd comes into view at once at the foot of the rock: tell about the first, then stay quiet for a bit.
	static double LastTold = -100.0;
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	if (const ADCCCharacterBase* Who = Cast<ADCCCharacterBase>(GetOwner()))
	{
		if (Who->Wallet && Now - LastTold > 6.0)
		{
			LastTold = Now;
			Who->Wallet->Tell(FString::Printf(TEXT("You've met %s, and more will follow. (Tab > Crawlers)"), *Name));
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Met] %s meets %s (%d) at %s"), *GetNameSafe(GetOwner()), *Name, Code, *Place);
	return true;
}

int32 UDCCSkillComponent::GetBeltPin(FName SkillId) const
{
	for (const FString& Pin : BeltPins)
	{
		FString Id, Slot;
		if (Pin.Split(TEXT("|"), &Id, &Slot) && FName(*Id) == SkillId)
		{
			return FCString::Atoi(*Slot);
		}
	}
	return 0;
}

void UDCCSkillComponent::Server_SetBeltPin_Implementation(FName SkillId, int32 Slot)
{
	if (SkillId.IsNone() || !IsSkillKnown(SkillId))
	{
		return;
	}
	Slot = FMath::Clamp(Slot, 0, 9);
	// Whoever held that slot, and this skill's old pin, let go.
	BeltPins.RemoveAll([SkillId, Slot](const FString& Pin)
	{
		FString Id, S;
		return Pin.Split(TEXT("|"), &Id, &S) && (FName(*Id) == SkillId || (Slot > 0 && FCString::Atoi(*S) == Slot));
	});
	if (Slot > 0)
	{
		BeltPins.Add(FString::Printf(TEXT("%s|%d"), *SkillId.ToString(), Slot));
	}
}

void UDCCSkillComponent::Server_SetAutoPotions_Implementation(bool bOn)
{
	bAutoPotions = bOn;
}

void UDCCSkillComponent::Server_SetBeltKey_Implementation(const FString& Key, int32 Slot)
{
	// A skill must be one you know; anything else must be a belt kind's name ("#Torch", "#Tool:Piton"), short and plain.
	if (Key.IsEmpty() || Key.Len() > 64 || Key.Contains(TEXT("|")) || (!Key.StartsWith(TEXT("#")) && !IsSkillKnown(FName(*Key))))
	{
		return;
	}
	Slot = FMath::Clamp(Slot, -1, 9);
	BeltPins.RemoveAll([&Key, Slot](const FString& Pin)
	{
		FString Id, S;
		return Pin.Split(TEXT("|"), &Id, &S, ESearchCase::IgnoreCase, ESearchDir::FromEnd) && (Id == Key || (Slot > 0 && FCString::Atoi(*S) == Slot));
	});
	if (Slot != 0)
	{
		BeltPins.Add(FString::Printf(TEXT("%s|%d"), *Key, Slot));
	}
	if (BeltPins.Num() > 40)
	{
		BeltPins.RemoveAt(0, BeltPins.Num() - 40); // a long history of drags never grows the save without end
	}
}

int32 UDCCSkillComponent::GetWarmth(int32 Code) const
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	for (const FString& Line : MetBook)
	{
		DCCDossier::FMet Met;
		if (DCCDossier::Decode(Line, Met) && Met.Code == Code)
		{
			return DCCDossier::WarmthNow(Met, Now);
		}
	}
	return 0;
}

int32 UDCCSkillComponent::AddWarmth(int32 Code, const FString& Name, int32 Delta, const FString& Why)
{
	if (GetOwnerRole() != ROLE_Authority || Code <= 0)
	{
		return 0;
	}
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		for (FString& Line : MetBook)
		{
			DCCDossier::FMet Met;
			if (DCCDossier::Decode(Line, Met) && Met.Code == Code)
			{
				// Bring the fading part up to date first, then add: small things fade, big ones are kept.
				Met.Minor *= FMath::Pow(0.5f, FMath::Max(0.0f, Now - Met.Stamp) / DCCDossier::MinorHalfLifeSeconds);
				Met.Stamp = Now;
				if (FMath::Abs(Delta) >= DCCDossier::LastingDeed)
				{
					Met.Warmth = FMath::Clamp(Met.Warmth + Delta, -100, 100);
				}
				else
				{
					Met.Minor = FMath::Clamp(Met.Minor + Delta, -60.0f, 60.0f);
				}
				if (!Why.IsEmpty())
				{
					Met.Reason = Why;
				}
				Line = DCCDossier::Encode(Met);
				return DCCDossier::WarmthNow(Met, Now);
			}
		}
		MeetCrawler(Code, Name, TEXT("on the rock")); // someone who has seen you is someone you have met
	}
	return 0;
}

void UDCCSkillComponent::SetFate(int32 Code, const FString& Fate)
{
	if (GetOwnerRole() != ROLE_Authority || Code <= 0)
	{
		return;
	}
	for (FString& Line : MetBook)
	{
		DCCDossier::FMet Met;
		if (DCCDossier::Decode(Line, Met) && Met.Code == Code)
		{
			Met.Fate = Fate;
			Line = DCCDossier::Encode(Met);
			return;
		}
	}
}

void UDCCSkillComponent::LearnAbout(int32 Code, int32 Flags)
{
	if (GetOwnerRole() != ROLE_Authority || Code <= 0)
	{
		return;
	}
	for (FString& Line : MetBook)
	{
		DCCDossier::FMet Met;
		if (DCCDossier::Decode(Line, Met) && Met.Code == Code)
		{
			if ((Met.Flags & Flags) != Flags)
			{
				Met.Flags |= Flags;
				Line = DCCDossier::Encode(Met);
			}
			return;
		}
	}
}

void UDCCSkillComponent::GainPractice(FDCCKnownSkill& Known, float Amount)
{
	const UDCCStatsComponent* Stats = GetOwnerStats();
	const UDCCRuleset* Ruleset = Stats ? Stats->GetRuleset() : nullptr;
	const int32 MaxRank = Ruleset ? Ruleset->GetMaxSkillRank() : 15;
	if (Known.Rank >= MaxRank)
	{
		Known.Practice = 1.0f; // a full bar at the cap
		return;
	}

	Known.Practice += Amount;
	if (Known.Practice < 1.0f)
	{
		return;
	}

	// The bar filled: the Rank lands, through the same announcements as a rolled advancement.
	Known.Practice = 0.0f;
	Known.Rank = FMath::Min(Known.Rank + 1, MaxRank);
	OnSkillAdvanced.Broadcast(this, Known.SkillId, Known.Rank);
	Multicast_SkillAdvanced(Known.SkillId, Known.Rank);
	UDCCQuestComponent::NotifyEvent(this, EDCCObjectiveType::SkillRankGained, Known.SkillId, 1);
	if (AActor* SkillOwner = GetOwner())
	{
		if (UDCCStatsComponent* OwnerStats = SkillOwner->FindComponentByClass<UDCCStatsComponent>())
		{
			OwnerStats->AddExperience(ExperiencePerSkillRank * Known.Rank);
		}
	}
	ADCCGameState::Log(this, EDCCLogCategory::Advancement, FText::Format(
		NSLOCTEXT("DCC", "LogPractice", "{0} is now Rank {1} in {2}. Practice is permitted."),
		FText::FromString(GetNameSafe(GetOwner())),
		FText::AsNumber(Known.Rank),
		FText::FromName(Known.SkillId)));
	UE_LOG(LogTemp, Log, TEXT("DCCSkill '%s' practised to Rank %d for %s."),
		*Known.SkillId.ToString(), Known.Rank, *GetNameSafe(GetOwner()));
}

void UDCCSkillComponent::RecordUntrainedAttempt(FName SkillId)
{
	if (GetOwnerRole() != ROLE_Authority || IsSkillKnown(SkillId))
	{
		return;
	}

	UntrainedAttempts.Add(SkillId);

	// Learning by doing (2026-11-14): the arcade games never run the advancement roll that turns an untrained
	// attempt into a skill, so enough practice simply teaches it. Same rate limit as the practice bar.
	if (const UWorld* World = GetWorld())
	{
		const double Now = World->GetTimeSeconds();
		double& Last = LastPracticeAt.FindOrAdd(SkillId, -1000.0);
		if (Now - Last >= PracticeInterval)
		{
			Last = Now;
			if (++UntrainedTicks.FindOrAdd(SkillId) >= UntrainedTicksToLearn)
			{
				UntrainedTicks.Remove(SkillId);
				GrantSkill(SkillId, 1);
			}
		}
	}
}

int32 UDCCSkillComponent::RunSkillAdvancement()
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCSkillComponent::RunSkillAdvancement called on a client; ignoring."));
		return 0;
	}

	UDCCStatsComponent* Stats = GetOwnerStats();
	UDCCRuleset* Ruleset = Stats ? Stats->GetRuleset() : nullptr;
	if (!Ruleset)
	{
		return 0;
	}

	int32 AdvancedCount = 0;

	for (FDCCKnownSkill& Known : KnownSkills)
	{
		if (!Known.bAdvancementMark)
		{
			continue;
		}

		if (Ruleset->ResolveAdvancementCheck(Known.Rank))
		{
			Known.Rank = FMath::Min(Known.Rank + 1, Ruleset->GetMaxSkillRank());
			++AdvancedCount;

			OnSkillAdvanced.Broadcast(this, Known.SkillId, Known.Rank);
			Multicast_SkillAdvanced(Known.SkillId, Known.Rank);

			// The one funnel every Skill Rank gain passes through, same
			// reasoning as the XP payment two lines below - a "gain N Ranks
			// in Piloting" dev-goal quest hooks in here, not at whatever
			// gameplay code happened to mark the skill.
			UDCCQuestComponent::NotifyEvent(this, EDCCObjectiveType::SkillRankGained, Known.SkillId, 1);

			// Character XP is paid HERE - on the rank actually landing - and
			// nowhere else. Getting better at something is the achievement; the
			// practice that led to it is not, or every repeatable action in the
			// game turns into an XP faucet you can idle against.
			//
			// Scaled by the new Rank so late ranks, which are much harder to
			// roll, are worth more than the first one.
			if (AActor* SkillOwner = GetOwner())
			{
				if (UDCCStatsComponent* OwnerStats = SkillOwner->FindComponentByClass<UDCCStatsComponent>())
				{
					OwnerStats->AddExperience(ExperiencePerSkillRank * Known.Rank);
				}
			}

			ADCCGameState::Log(this, EDCCLogCategory::Advancement, FText::Format(
				NSLOCTEXT("DCC", "LogAdvance", "{0} is now Rank {1} in {2}. Growth is permitted."),
				FText::FromString(GetNameSafe(GetOwner())),
				FText::AsNumber(Known.Rank),
				FText::FromName(Known.SkillId)));

			UE_LOG(LogTemp, Log, TEXT("DCCSkill '%s' advanced to Rank %d for %s."),
				*Known.SkillId.ToString(), Known.Rank, *GetNameSafe(GetOwner()));
		}

		// Cleared whether or not the roll landed - a failed advancement check
		// consumes the mark, so progress needs fresh use rather than accumulating
		// attempts across encounters.
		Known.bAdvancementMark = false;
	}

	// One skill attempted untrained is learned outright. Exactly one, chosen at
	// random rather than "all of them", so flailing at every skill in the list is
	// not a strategy - which is the point of the published restriction.
	if (!UntrainedAttempts.IsEmpty())
	{
		TArray<FName> Candidates = UntrainedAttempts.Array();
		const FName Learned = Candidates[FMath::RandRange(0, Candidates.Num() - 1)];

		if (GrantSkill(Learned, 1))
		{
			++AdvancedCount;

			OnSkillAdvanced.Broadcast(this, Learned, 1);
			Multicast_SkillAdvanced(Learned, 1);

			UE_LOG(LogTemp, Log, TEXT("DCCSkill '%s' learned from untrained use by %s."),
				*Learned.ToString(), *GetNameSafe(GetOwner()));
		}

		UntrainedAttempts.Empty();
	}

	return AdvancedCount;
}

TArray<FDCCBackgroundDef> UDCCSkillComponent::GetBackgroundOptions(EDCCBackgroundStage Stage) const
{
	TArray<FDCCBackgroundDef> Options;

	if (!BackgroundTable)
	{
		return Options;
	}

	static const FString ContextString(TEXT("DCCSkillComponent::GetBackgroundOptions"));

	for (const FName& RowName : BackgroundTable->GetRowNames())
	{
		const FDCCBackgroundDef* Row = BackgroundTable->FindRow<FDCCBackgroundDef>(RowName, ContextString, false);
		if (!Row || Row->Stage != Stage)
		{
			continue;
		}

		FDCCBackgroundDef Background = *Row;
		if (Background.BackgroundId.IsNone())
		{
			Background.BackgroundId = RowName;
		}

		Options.Add(Background);
	}

	return Options;
}

int32 UDCCSkillComponent::ApplyBackground(FName BackgroundId, const TArray<FName>& ChosenSkillIds)
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCSkillComponent::ApplyBackground called on a client; ignoring."));
		return 0;
	}

	if (!BackgroundTable || BackgroundId.IsNone())
	{
		return 0;
	}

	static const FString ContextString(TEXT("DCCSkillComponent::ApplyBackground"));

	const FDCCBackgroundDef* Background = BackgroundTable->FindRow<FDCCBackgroundDef>(BackgroundId, ContextString, false);
	if (!Background)
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCSkillComponent::ApplyBackground: no background '%s'."),
			*BackgroundId.ToString());
		return 0;
	}

	int32 GrantedCount = 0;

	for (const FName& ChosenId : ChosenSkillIds)
	{
		// Never trust the choice: the client picks from the menu, it does not get
		// to invent menu items. Without this check a modified client could hand
		// itself any skill in the table at the background's Rank.
		if (!Background->SkillOptions.Contains(ChosenId))
		{
			UE_LOG(LogTemp, Warning,
				TEXT("DCCSkillComponent::ApplyBackground: '%s' is not offered by background '%s'; refused."),
				*ChosenId.ToString(), *BackgroundId.ToString());
			continue;
		}

		if (GrantedCount >= Background->SkillsToChoose)
		{
			break;
		}

		if (GrantSkill(ChosenId, Background->GrantRank))
		{
			++GrantedCount;
		}
	}

	return GrantedCount;
}

TArray<FDCCSkillRecommendation> UDCCSkillComponent::GetRecommendedSkills(int32 Count) const
{
	TArray<FDCCSkillRecommendation> Recommendations;

	const UDCCStatsComponent* Stats = GetOwnerStats();
	if (!SkillTable || !Stats)
	{
		return Recommendations;
	}

	// Which stat this character is actually best at, so the reason text can name
	// it rather than vaguely gesturing at "your stats".
	EDCCAbility BestAbility = EDCCAbility::Strength;
	int32 BestScore = TNumericLimits<int32>::Lowest();
	for (int32 Index = 0; Index < static_cast<int32>(EDCCAbility::MAX); ++Index)
	{
		const EDCCAbility Ability = static_cast<EDCCAbility>(Index);
		const int32 Score = Stats->GetEnhanced().GetScore(Ability);
		if (Score > BestScore)
		{
			BestScore = Score;
			BestAbility = Ability;
		}
	}

	const UEnum* AbilityEnum = StaticEnum<EDCCAbility>();
	static const FString ContextString(TEXT("DCCSkillComponent::GetRecommendedSkills"));

	for (const FName& RowName : SkillTable->GetRowNames())
	{
		const FDCCSkillDef* Row = SkillTable->FindRow<FDCCSkillDef>(RowName, ContextString, false);
		if (!Row || Row->bIsPassive)
		{
			continue;
		}

		const FName SkillId = Row->SkillId.IsNone() ? RowName : Row->SkillId;
		if (IsSkillKnown(SkillId))
		{
			continue;
		}

		const int32 CastingScore = Stats->GetEnhanced().GetScore(Row->CastingAbility);

		FDCCSkillRecommendation Recommendation;
		Recommendation.SkillId = SkillId;
		Recommendation.DisplayName = Row->DisplayName;

		// Scored on the raw score rather than the modifier: the banded modifier
		// table flattens 3, 4 and 5 all to +2, which would leave most of a
		// starting character's skills tied and the ordering arbitrary.
		Recommendation.Score = CastingScore * 10;

		const FText AbilityName = AbilityEnum
			? AbilityEnum->GetDisplayNameTextByValue(static_cast<int64>(Row->CastingAbility))
			: FText::GetEmpty();

		if (Row->CastingAbility == BestAbility)
		{
			Recommendation.Score += 25;
			Recommendation.Reason = FText::Format(
				NSLOCTEXT("DCC", "RecBest", "{0} is your strongest stat."), AbilityName);
		}
		else
		{
			Recommendation.Reason = FText::Format(
				NSLOCTEXT("DCC", "RecOk", "Uses {0}, where you score {1}."),
				AbilityName, FText::AsNumber(CastingScore));
		}

		// Flagged rather than filtered out. A spell you cannot afford yet is still
		// worth showing - it tells the player what raising Intelligence buys them.
		if (Row->ManaCost > Stats->MaxManaPoints)
		{
			Recommendation.bUnaffordable = true;
			Recommendation.Score -= 40;
			Recommendation.Reason = FText::Format(
				NSLOCTEXT("DCC", "RecCost", "Costs {0} Mana; your pool is {1}."),
				FText::AsNumber(Row->ManaCost), FText::AsNumber(Stats->MaxManaPoints));
		}

		Recommendations.Add(Recommendation);
	}

	Recommendations.Sort([](const FDCCSkillRecommendation& A, const FDCCSkillRecommendation& B)
	{
		return A.Score > B.Score;
	});

	if (Count > 0 && Recommendations.Num() > Count)
	{
		Recommendations.SetNum(Count);
	}

	return Recommendations;
}

void UDCCSkillComponent::Multicast_SkillAdvanced_Implementation(FName SkillId, int32 NewRank)
{
	// A rank that unlocks an ability says so, on the crawler's own screen (Skills/DCCSkillMilestones.h).
	if (const DCCSkillMilestones::FMilestone* New = DCCSkillMilestones::At(SkillId, NewRank))
	{
		const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
		if (Crawler && Crawler->IsLocallyControlled() && NewRank > 1)
		{
			Crawler->ShowLocalNotice(FText::Format(NSLOCTEXT("DCC", "SkillMilestone", "{0} rank {1}: {2}. {3}"),
				FText::FromName(SkillId), FText::AsNumber(NewRank), FText::FromString(New->Name), FText::FromString(New->Line)));
		}
	}

	// The server already broadcast locally inside RunSkillAdvancement; re-firing
	// there would double every announcement.
	if (GetOwnerRole() != ROLE_Authority)
	{
		OnSkillAdvanced.Broadcast(this, SkillId, NewRank);
	}
}

// ---- The skill handlers (2026-11-28) --------------------------------------------------------------------------------
// Zoe: "please build the skill handlers too". Buff, Debuff, Utility and Summon skills used to spend their mana and call
// BP_OnSkillEffect, which nothing implements, so 25 skills did nothing. One handler per kind now gives each of them a
// real effect; the row's numbers set how strong and how long. BP_OnSkillEffect still fires after, for any flavour on
// top. Skills with their own code elsewhere (Climbing, the social checks) are left alone.
//   Buff     you and friends in range: + to attack rolls, and take less damage, for a while.
//   Debuff   hostile targets: - to their attack rolls, and monsters slow down, for a while.
//   Utility  Movement: a dash (Vault hops, Dive Roll stays low). Environment: a shove that knocks hostiles back.
//   Summon   one or two friends from the tubes' roster, level 1, for a while, then they go.

void UDCCSkillComponent::ApplyArchetypeEffect(const FDCCSkillDef& Skill, const TArray<ADCCCharacterBase*>& Targets, int32 Rank, int32 AbilityModifier)
{
	ADCCCharacterBase* Caster = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Caster || !World || !Caster->HasAuthority())
	{
		return;
	}
	static const TSet<FName> HasOwnCode = { TEXT("Climbing"), TEXT("QuickWit") };
	if (HasOwnCode.Contains(Skill.SkillId))
	{
		return;
	}
	const int32 R = FMath::Max(1, Rank);
	switch (Skill.Archetype)
	{
	case EDCCSkillArchetype::Buff:
	{
		const float Seconds = Skill.EffectDuration > 0.0f ? Skill.EffectDuration : 10.0f;
		const int32 Bonus = 1 + R / 4 + FMath::Max(0, AbilityModifier) / 2;
		const float Keep = FMath::Max(0.6f, 0.9f - 0.01f * R);
		TArray<ADCCCharacterBase*> Who = Targets;
		Who.AddUnique(Caster);
		// A self-targeted buff still lifts friends standing close (it is a pep talk, not a pill).
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			if (*It != Caster && It->IsAlive() && !Caster->IsHostileTo(*It)
				&& FVector::Dist(It->GetActorLocation(), Caster->GetActorLocation()) <= FMath::Max(600.0f, Skill.Radius))
			{
				Who.AddUnique(*It);
			}
		}
		for (ADCCCharacterBase* One : Who)
		{
			if (One && One->IsAlive() && (One == Caster || !Caster->IsHostileTo(One)))
			{
				One->ApplySkillBuff(Bonus, Keep, Seconds);
			}
		}
		break;
	}
	case EDCCSkillArchetype::Debuff:
	{
		const float Seconds = Skill.EffectDuration > 0.0f ? Skill.EffectDuration : 8.0f;
		const int32 Penalty = 2 + R / 4;
		const float Slow = FMath::Max(0.35f, 0.7f - 0.02f * R);
		for (ADCCCharacterBase* One : Targets)
		{
			if (One && One != Caster && One->IsAlive() && Caster->CanHarm(One))
			{
				One->ApplySkillDebuff(Penalty, Slow, Seconds);
			}
		}
		break;
	}
	case EDCCSkillArchetype::UtilityMovement:
	{
		FVector Forward = Caster->GetActorForwardVector();
		Forward.Z = 0.0f;
		Forward = Forward.GetSafeNormal();
		const bool bLow = Skill.SkillId == TEXT("DiveRoll");
		const bool bHop = Skill.SkillId == TEXT("Vault");
		const float Push = 800.0f + 40.0f * R;
		Caster->LaunchCharacter(Forward * (bLow ? Push * 1.3f : Push) + FVector(0, 0, bHop ? 520.0f : bLow ? 120.0f : 300.0f), true, true);
		Caster->ForgetFall(1.5);
		break;
	}
	case EDCCSkillArchetype::UtilityEnvironment:
	{
		const float Reach = FMath::Max(450.0f, Skill.Radius);
		const FVector From = Caster->GetActorLocation();
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			ADCCCharacterBase* One = *It;
			if (One == Caster || !One->IsAlive() || !Caster->CanHarm(One) || FVector::Dist(One->GetActorLocation(), From) > Reach)
			{
				continue;
			}
			const FVector Away = (One->GetActorLocation() - From).GetSafeNormal2D();
			One->LaunchCharacter(Away * (700.0f + 30.0f * R) + FVector(0, 0, 250.0f), true, true);
			One->ApplySkillDebuff(2, 0.6f, 3.0f); // staggered
		}
		break;
	}
	case EDCCSkillArchetype::Summon:
	{
		const float Seconds = Skill.EffectDuration > 0.0f ? Skill.EffectDuration : 30.0f;
		const int32 Count = R >= 5 ? 2 : 1;
		const FString Me = Caster->GetPlayerState() ? Caster->GetPlayerState()->GetPlayerName() : FString();
		TArray<FName> Friends;
		for (const FName& Friend : DCCSession::Roster())
		{
			if (!Friend.ToString().Equals(Me, ESearchCase::IgnoreCase))
			{
				Friends.Add(Friend);
			}
		}
		for (int32 i = 0; i < Count && Friends.Num(); ++i)
		{
			DCCSummons::FSummon Call;
			Call.Friend = Friends[FMath::RandRange(0, Friends.Num() - 1)];
			const FVector Where = Caster->GetActorLocation() + Caster->GetActorRightVector() * (i == 0 ? 180.0f : -180.0f);
			if (ADCCSummonedAlly* Ally = DCCSummons::SpawnAlly(World, Call, Caster, Where, 0.0f))
			{
				Ally->SetLifeSpan(Seconds); // they came for this fight, not the whole run
			}
		}
		break;
	}
	default:
		break;
	}
}

void UDCCSkillComponent::Client_StartCooldown_Implementation(FName SkillId, float Seconds)
{
	if (const UWorld* World = GetWorld())
	{
		CooldownEndTimes.Add(SkillId, World->GetTimeSeconds() + Seconds);
	}
}

float UDCCSkillComponent::GetRemainingCooldown(FName SkillId) const
{
	const UWorld* World = GetWorld();
	const float* EndTime = CooldownEndTimes.Find(SkillId);

	if (!World || !EndTime)
	{
		return 0.0f;
	}

	return FMath::Max(0.0f, *EndTime - World->GetTimeSeconds());
}

float UDCCSkillComponent::GetEffectiveRange(const FDCCSkillDef& Skill) const
{
	if (Skill.RangePerRank <= 0.0f)
	{
		return DCCSkillReach::Base(Skill);
	}

	// Rank 0 (untrained) and Rank 1 both get the base range - untrained use is
	// already penalised with Disadvantage, and stacking a shorter throw on top
	// would punish the same attempt twice.
	const int32 Rank = GetSkillRank(Skill.SkillId);
	const int32 RanksAboveFirst = FMath::Max(0, Rank - 1);

	return DCCSkillReach::Base(Skill) + Skill.RangePerRank * RanksAboveFirst;
}

EDCCSkillFailure UDCCSkillComponent::CanActivate(FName SkillId, AActor* Target) const
{
	FDCCSkillDef Skill;
	if (!FindSkill(SkillId, Skill))
	{
		return EDCCSkillFailure::UnknownSkill;
	}

	// Attack and Utility Skills may be tried untrained, at Disadvantage. Spell
	// Skills and Passives may not - a crawler cannot bluff their way into casting
	// something they have never learned.
	if (!IsSkillKnown(SkillId) && (!Skill.bCanAttemptUntrained || Skill.bIsPassive))
	{
		return EDCCSkillFailure::RequiresTraining;
	}

	const ADCCCharacterBase* Character = GetOwningCharacter();
	if (!Character || !Character->IsAlive())
	{
		return EDCCSkillFailure::Dead;
	}

	if (GetRemainingCooldown(SkillId) > 0.0f)
	{
		return EDCCSkillFailure::OnCooldown;
	}

	const UDCCStatsComponent* Stats = GetOwnerStats();
	if (!Stats || !Stats->CanAffordMana(Skill.ManaCost))
	{
		return EDCCSkillFailure::NotEnoughMana;
	}

	// Self-targeted skills never need a target, and area skills fire from the
	// caster, so only single-target skills can fail on targeting.
	if (Skill.Targeting == EDCCSkillTargeting::SingleTarget)
	{
		if (!Target)
		{
			return EDCCSkillFailure::NoTarget;
		}

		// To the body, not its centre (2026-12-01, Zoe: "I can be standing right in front of him trying to cast a spell and it
		// doesn't seem to land"): the Resinator's centre is metres inside him.
		const ADCCCharacterBase* TargetBody = Cast<ADCCCharacterBase>(Target);
		const float Distance = TargetBody ? TargetBody->DistanceToBody(Character->GetActorLocation())
			: FVector::Dist(Character->GetActorLocation(), Target->GetActorLocation());
		if (Distance > GetEffectiveRange(Skill))
		{
			return EDCCSkillFailure::OutOfRange;
		}
	}

	return EDCCSkillFailure::None;
}

void UDCCSkillComponent::TryActivateSkill(FName SkillId, AActor* Target)
{
	if (GetOwnerRole() == ROLE_Authority)
	{
		FDCCSkillDef Skill;
		if (FindSkill(SkillId, Skill))
		{
			ActivateSkillInternal(Skill, Target);
		}
		return;
	}

	// Locally predicted refusals only stop obviously-doomed requests from
	// travelling; the server re-checks everything regardless.
	if (CanActivate(SkillId, Target) != EDCCSkillFailure::None)
	{
		return;
	}

	Server_ActivateSkill(SkillId, Target);
}

void UDCCSkillComponent::Server_ActivateSkill_Implementation(FName SkillId, AActor* Target)
{
	FDCCSkillDef Skill;
	if (!FindSkill(SkillId, Skill))
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCSkillComponent: '%s' requested unknown skill '%s'."),
			*GetNameSafe(GetOwner()), *SkillId.ToString());
		return;
	}

	ActivateSkillInternal(Skill, Target);
}

FDCCSkillResult UDCCSkillComponent::ActivateSkillInternal(const FDCCSkillDef& Skill, AActor* Target)
{
	FDCCSkillResult Result;
	Result.SkillId = Skill.SkillId;

	if (GetOwnerRole() != ROLE_Authority)
	{
		Result.Failure = EDCCSkillFailure::NotAuthoritative;
		return Result;
	}

	// Re-validated server-side on purpose: the client's own CanActivate is a
	// courtesy for its HUD, never a permission.
	const EDCCSkillFailure Failure = CanActivate(Skill.SkillId, Target);
	if (Failure != EDCCSkillFailure::None)
	{
		Result.Failure = Failure;
		return Result;
	}

	UDCCStatsComponent* Stats = GetOwnerStats();
	UDCCRuleset* Ruleset = Stats ? Stats->GetRuleset() : nullptr;
	UWorld* World = GetWorld();
	if (!Stats || !Ruleset || !World)
	{
		Result.Failure = EDCCSkillFailure::UnknownSkill;
		return Result;
	}

	// Cost is paid before resolution: in DCC a failed spell still burns the Mana,
	// which is what makes a bad roll hurt.
	if (!Stats->SpendMana(Skill.ManaCost))
	{
		Result.Failure = EDCCSkillFailure::NotEnoughMana;
		return Result;
	}
	if (Skill.ManaCost > 0)
	{
		UDCCAchievementComponent::RecordFor(GetOwner(), EDCCAchievementStat::SpellsCast);
	}

	Result.ManaSpent = Skill.ManaCost;
	CooldownEndTimes.Add(Skill.SkillId, World->GetTimeSeconds() + Skill.CooldownSeconds);
	if (const APawn* OwnerPawn = Cast<APawn>(GetOwner()); OwnerPawn && OwnerPawn->IsPlayerControlled() && !OwnerPawn->IsLocallyControlled()
		&& Skill.CooldownSeconds > 0.0f)
	{
		Client_StartCooldown(Skill.SkillId, Skill.CooldownSeconds); // a guest's HUD reads its own copy
	}

	// Rooted at the same moment the cost is paid, and deliberately before the
	// roll: the commitment is made by casting, not by succeeding. A fizzle that
	// left the caster free to run would make failure cheaper than success.
	if (ADCCCharacterBase* Caster = GetOwningCharacter())
	{
		Caster->BeginCastLock(Skill.CastTimeSeconds);
	}

	const bool bKnown = IsSkillKnown(Skill.SkillId);
	Result.bWasUntrained = !bKnown;
	Result.SkillRank = GetSkillRank(Skill.SkillId);

	// A DifficultyClass of 0 means the skill simply works once paid for.
	bool bSucceeded = true;
	if (Skill.DifficultyClass > 0)
	{
		Result.Check = Ruleset->ResolveSkillCheck(
			Stats->GetEnhanced(),
			Skill.CastingAbility,
			Result.SkillRank,
			Skill.DifficultyClass,
			Result.bWasUntrained);

		bSucceeded = Result.Check.bSuccess;

		// "Untrained Genius" - Result.bWasUntrained and Skill.DifficultyClass
		// were already exactly what this needed; no new tracking turned out to
		// be required here, just reading two values this call site already has.
		if (Result.bWasUntrained && bSucceeded && Skill.DifficultyClass >= 15)
		{
			UDCCAchievementComponent::RecordFor(GetOwner(), EDCCAchievementStat::UntrainedHighDCSuccess);
		}
	}

	// Marked on the attempt, pass or fail. Passive skills never mark, and an
	// untrained attempt has no entry to mark - it is recorded separately below as
	// a candidate for being learned outright.
	if (!Skill.bIsPassive)
	{
		if (bKnown)
		{
			MarkSkillUsed(Skill.SkillId);
		}
		else
		{
			UntrainedAttempts.Add(Skill.SkillId);
		}
	}

	Result.bActivated = true;

	if (bSucceeded)
	{
		// The Hot Mic (2026-11-23): a live mic amplifies this spell (40% harder, 30% wider) and plays the holder's clip.
		ADCCCharacterBase* MicHolder = GetOwningCharacter();
		const bool bAmped = MicHolder && MicHolder->Wallet && (Skill.Archetype == EDCCSkillArchetype::Damage || Skill.Archetype == EDCCSkillArchetype::Heal)
			&& MicHolder->Wallet->ConsumeHotMic();
		FDCCSkillDef Amped = Skill;
		if (bAmped)
		{
			Amped.Radius *= 1.3f;
			Amped.ConeHalfAngleDegrees = FMath::Min(80.0f, Amped.ConeHalfAngleDegrees * 1.2f);
			MicHolder->Multicast_HotMic(true);
		}
		TArray<ADCCCharacterBase*> Targets;
		GatherTargets(Amped, Target, Targets);

		const int32 AbilityModifier = Ruleset->GetAbilityModifier(Stats->GetEnhanced().GetScore(Skill.CastingAbility));
		const float PowerScale = Ruleset->GetScorePowerMultiplier(Stats->GetEnhanced().GetScore(Skill.CastingAbility)) * (bAmped ? 1.4f : 1.0f);

		for (ADCCCharacterBase* Affected : Targets)
		{
			UDCCStatsComponent* TargetStats = Affected ? Affected->Stats : nullptr;
			if (!TargetStats)
			{
				continue;
			}

			switch (Skill.Archetype)
			{
			case EDCCSkillArchetype::Damage:
			{
				// Rolled per target rather than once and shared, so an AoE reads
				// like several separate hits instead of a flat number.
				int32 Magnitude = FMath::Max(1, FMath::RoundToInt((FMath::RandRange(1, FMath::Max(1, Skill.PowerDie)) + AbilityModifier) * PowerScale));
				if (const ADCCCharacterBase* Caster = GetOwningCharacter())
				{
					const int32 Bonus = DCCBasicClasses::SpellPercent(Caster);
					if (Bonus > 0)
					{
						Magnitude = FMath::Max(1, FMath::RoundToInt(Magnitude * (100 + Bonus) / 100.0f));
					}
				}
				Magnitude = DCCSiegeHooks::AdjustSpell(GetOwningCharacter(), Affected, Magnitude);
				TargetStats->ApplyDamage(Magnitude);
				if (ADCCCharacterBase* Caster = GetOwningCharacter())
				{
					Caster->NoteDamageDealtTo(Affected, Magnitude);
				}
				Result.TotalMagnitude += Magnitude;
				Result.AffectedActors.Add(Affected);
				break;
			}
			case EDCCSkillArchetype::Heal:
			{
				int32 Magnitude = FMath::Max(1, FMath::RoundToInt((FMath::RandRange(1, FMath::Max(1, Skill.PowerDie)) + AbilityModifier) * PowerScale));
				if (const ADCCCharacterBase* Caster = GetOwningCharacter())
				{
					const int32 Bonus = DCCBasicClasses::HealPercent(Caster);
					if (Bonus > 0)
					{
						Magnitude = FMath::Max(1, FMath::RoundToInt(Magnitude * (100 + Bonus) / 100.0f));
					}
				}
				// Healing past full can spill into a shield (2026-12-08): a Line Coach always, some spells all of it.
				const float Over = DCCSpellEffects::OverhealShare(GetOwningCharacter(), Skill.SkillId);
				if (Over > 0.0f)
				{
					TargetStats->HealWithOverheal(Magnitude, Over, 12.0f);
				}
				else
				{
					TargetStats->Heal(Magnitude);
				}
				Result.TotalMagnitude += Magnitude;
				Result.AffectedActors.Add(Affected);
				break;
			}
			default:
				// Debuff / Buff / Utility / Summon have no single correct
				// mechanical meaning, so they are handed to Blueprint below
				// rather than guessed at here.
				Result.AffectedActors.Add(Affected);
				break;
			}
		}

		// People who are not crawlers are targets too (2026-12-03). The aimed one, or everyone in the cone or area.
		if (Skill.Archetype == EDCCSkillArchetype::Damage)
		{
			TArray<ADCCDialogueNPC*> Npcs;
			if (Amped.Targeting == EDCCSkillTargeting::SingleTarget)
			{
				if (ADCCDialogueNPC* Aimed = Cast<ADCCDialogueNPC>(Target))
				{
					Npcs.Add(Aimed);
				}
			}
			else if (Amped.Targeting != EDCCSkillTargeting::Self)
			{
				if (const ADCCCharacterBase* Caster = GetOwningCharacter())
				{
					ADCCDialogueNPC::FindInArea(GetWorld(), Caster->GetActorLocation(), Caster->GetActorForwardVector(), Amped.Radius,
						Amped.Targeting == EDCCSkillTargeting::Cone ? Amped.ConeHalfAngleDegrees : 180.0f, Npcs);
				}
			}
			for (ADCCDialogueNPC* Npc : Npcs)
			{
				const int32 Magnitude = FMath::Max(1, FMath::RoundToInt((FMath::RandRange(1, FMath::Max(1, Skill.PowerDie)) + AbilityModifier) * PowerScale));
				Npc->TakeHit(GetOwningCharacter(), Magnitude);
				Result.TotalMagnitude += Magnitude;
				Result.AffectedActors.Add(Npc);
			}
		}

		// The spell's extras: hooks, blasts, roots, fire, chains, marks, taunts, dashes, shields (Skills/DCCSpellEffects).
		{
			const int32 Each = Result.AffectedActors.Num() > 0 ? Result.TotalMagnitude / Result.AffectedActors.Num() : 0;
			const int32 Before = Result.AffectedActors.Num();
			DCCSpellEffects::Apply(GetOwningCharacter(), Amped, Targets, Each, Result.AffectedActors);
			for (int32 i = Before; i < Result.AffectedActors.Num(); ++i)
			{
				Result.TotalMagnitude += FMath::Max(1, FMath::RoundToInt(Each * 0.6f)); // a chain's jumps count toward the hit
			}
			// A kill with a finisher (Photo Finish) puts it straight back off cooldown.
			const DCCSpellEffects::FEffect* Fx = DCCSpellEffects::Find(Skill.SkillId);
			if (Fx && Fx->bRefundOnKill && Targets.ContainsByPredicate([](const ADCCCharacterBase* T) { return T && !T->IsAlive(); }))
			{
				CooldownEndTimes.Remove(Skill.SkillId);
				Client_StartCooldown(Skill.SkillId, 0.0f);
				UE_LOG(LogTemp, Log, TEXT("[DCC SpellFx] %s: a kill, cooldown refunded"), *Skill.SkillId.ToString());
			}
		}

		if (Skill.Archetype != EDCCSkillArchetype::Damage && Skill.Archetype != EDCCSkillArchetype::Heal)
		{
			ApplyArchetypeEffect(Skill, Targets, Result.SkillRank, AbilityModifier);
			TArray<AActor*> AsActors;
			AsActors.Reserve(Targets.Num());
			for (ADCCCharacterBase* Affected : Targets)
			{
				AsActors.Add(Affected);
			}

			BP_OnSkillEffect(Skill, AsActors);
		}
	}

	{
		const FText CasterName = FText::FromString(GetNameSafe(GetOwner()));
		const FText SkillName = Skill.DisplayName.IsEmpty()
			? FText::FromName(Skill.SkillId)
			: Skill.DisplayName;

		FText Line;
		if (!bSucceeded)
		{
			// A failed cast still burned the mana, which is the whole reason a bad
			// roll hurts - so the feed says so explicitly.
			Line = FText::Format(
				NSLOCTEXT("DCC", "LogSkillFail", "{0}'s {1} fizzles. {2} Mana, gone."),
				CasterName, SkillName, FText::AsNumber(Result.ManaSpent));
			// And to the caster, on screen, with the dice (2026-12-03, Zoe: "clearer failure feedback ... failed roll").
			if (ADCCCharacterBase* Caster = Cast<ADCCCharacterBase>(GetOwner()))
			{
				Caster->NotifyClimber(Result.Check.DifficultyClass > 0
					? FText::Format(NSLOCTEXT("DCC", "SkillFailRoll", "{0} failed: rolled {1} + {2} = {3}, needed {4}. The mana's spent."),
						SkillName, FText::AsNumber(Result.Check.Roll), FText::AsNumber(Result.Check.Modifier),
						FText::AsNumber(Result.Check.Total), FText::AsNumber(Result.Check.DifficultyClass))
					: FText::Format(NSLOCTEXT("DCC", "SkillFailPlain", "{0} failed. The mana's spent."), SkillName));
			}
		}
		else if (Result.TotalMagnitude > 0)
		{
			Line = FText::Format(
				NSLOCTEXT("DCC", "LogSkillHit", "{0} lands {1} for {2}."),
				CasterName, SkillName, FText::AsNumber(Result.TotalMagnitude));
		}
		else
		{
			Line = FText::Format(
				NSLOCTEXT("DCC", "LogSkillUse", "{0} uses {1}."),
				CasterName, SkillName);
		}

		if (Result.bWasUntrained)
		{
			Line = FText::Format(
				NSLOCTEXT("DCC", "LogSkillUntrained", "{0} (untrained, and it showed)"), Line);
		}

		ADCCGameState::Log(this, EDCCLogCategory::Skill, Line);
	}

	OnSkillActivated.Broadcast(this, Result);
	Multicast_SkillActivated(Result);

	UE_LOG(LogTemp, Log, TEXT("DCCSkill '%s' by %s: success=%d mana=%d magnitude=%d targets=%d"),
		*Skill.SkillId.ToString(), *GetNameSafe(GetOwner()), bSucceeded ? 1 : 0,
		Result.ManaSpent, Result.TotalMagnitude, Result.AffectedActors.Num());

	return Result;
}

void UDCCSkillComponent::GatherTargets(const FDCCSkillDef& Skill, AActor* Target, TArray<ADCCCharacterBase*>& OutTargets) const
{
	ADCCCharacterBase* Caster = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Caster || !World)
	{
		return;
	}

	switch (Skill.Targeting)
	{
	case EDCCSkillTargeting::Self:
		OutTargets.Add(Caster);
		return;

	case EDCCSkillTargeting::SingleTarget:
		if (ADCCCharacterBase* Single = Cast<ADCCCharacterBase>(Target))
		{
			OutTargets.Add(Single);
		}
		return;

	case EDCCSkillTargeting::Cone:
	case EDCCSkillTargeting::AreaOfEffect:
	{
		const FVector Origin = Caster->GetActorLocation();
		const FVector Forward = Caster->GetActorForwardVector();
		const float RadiusSquared = FMath::Square(Skill.Radius);
		const float CosHalfAngle = FMath::Cos(FMath::DegreesToRadians(Skill.ConeHalfAngleDegrees));

		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			ADCCCharacterBase* Candidate = *It;
			if (!Candidate || !Candidate->IsAlive())
			{
				continue;
			}

			// Damage archetypes should not catch the caster's own side in the
			// blast; support archetypes should not land on enemies. Hostility
			// already encodes both, so key off the archetype's intent.
			const bool bWantsHostile =
				Skill.Archetype == EDCCSkillArchetype::Damage ||
				Skill.Archetype == EDCCSkillArchetype::Debuff;

			// Harmful areas catch anyone who is not the caster (friendly fire; the Safe Room is the exception).
			// Helpful ones keep to the caster's side.
			if (bWantsHostile ? (Candidate == Caster || !Caster->CanHarm(Candidate)) : Caster->IsHostileTo(Candidate))
			{
				continue;
			}

			// Measured to the body (a big one is caught by its edge, not only its centre), and a body the caster is all but
			// touching is in the cone whichever way its centre lies.
			const FVector ToCandidate = Candidate->GetActorLocation() - Origin;
			const float ToBody = Candidate->DistanceToBody(Origin);
			if (FMath::Square(FMath::Max(0.0f, ToBody)) > RadiusSquared)
			{
				continue;
			}

			if (Skill.Targeting == EDCCSkillTargeting::Cone && ToBody > 250.0f)
			{
				const FVector Direction = ToCandidate.GetSafeNormal();
				if (!Direction.IsNearlyZero() && FVector::DotProduct(Forward, Direction) < CosHalfAngle)
				{
					continue;
				}
			}

			OutTargets.Add(Candidate);
		}
		return;
	}

	default:
		return;
	}
}

void UDCCSkillComponent::Multicast_SkillActivated_Implementation(const FDCCSkillResult& Result)
{
	// The server already broadcast locally; this is the clients' copy.
	if (GetOwnerRole() != ROLE_Authority)
	{
		OnSkillActivated.Broadcast(this, Result);
	}

	PlaySkillEffects(Result);

	BP_OnSkillPlayed(Result);
}

void UDCCSkillComponent::PlaySkillEffects(const FDCCSkillResult& Result)
{
	// Cosmetic only. A dedicated server has no business spawning particles, and
	// doing so would cost it work no one can see.
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	FDCCSkillDef Skill;
	if (!FindSkill(Result.SkillId, Skill))
	{
		return;
	}

	ADCCCharacterBase* Caster = GetOwningCharacter();
	DCCFeedback::Cast(Caster, uint8(Skill.Archetype)); // a whoosh at the caster (Characters/DCCFeedback)

	// The spell's own show (2026-11-22): shapes, colours, a word, on every machine.
	{
		TArray<AActor*> Hit;
		for (const TObjectPtr<AActor>& Affected : Result.AffectedActors) { Hit.Add(Affected.Get()); }
		ADCCSpellFx::Play(World, Caster, Skill, Hit);
	}

	float CastScale = 1.0f;
	float ImpactScale = 1.0f;
	DCCSpellBook::ScalesFor(Result.SkillId, CastScale, ImpactScale);

	if (Caster)
	{
		// LoadSynchronous rather than an async request: the effect is wanted on
		// this frame, and a spell whose flames arrive half a second late reads as
		// a bug. The systems involved are small, and the first cast warms them.
		if (UNiagaraSystem* CastSystem = Skill.CastEffect.LoadSynchronous())
		{
			USkeletalMeshComponent* Mesh = Caster->GetMesh();
			UNiagaraComponent* CastComp = nullptr;

			if (Mesh && !Skill.CastSocketName.IsNone() && Mesh->DoesSocketExist(Skill.CastSocketName))
			{
				CastComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
					CastSystem,
					Mesh,
					Skill.CastSocketName,
					FVector::ZeroVector,
					FRotator::ZeroRotator,
					EAttachLocation::SnapToTarget,
					true);
			}
			else
			{
				// No socket authored: fire from roughly chest height in front of
				// the caster, which reads acceptably for every archetype.
				const FVector Origin = Caster->GetActorLocation()
					+ Caster->GetActorForwardVector() * 60.0f
					+ FVector(0.0f, 0.0f, 40.0f);

				CastComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
					World, CastSystem, Origin, Caster->GetActorRotation(), FVector(CastScale), true);
			}
			if (CastComp)
			{
				CastComp->SetRelativeScale3D(FVector(CastScale));
				// Auras loop. Cut them off or the glow stays on the crawler.
				DCCSpellBook::StopAfter(CastComp, 1.4f);
			}
		}
	}

	if (UNiagaraSystem* ImpactSystem = Skill.ImpactEffect.LoadSynchronous())
	{
		for (const TObjectPtr<AActor>& Affected : Result.AffectedActors)
		{
			if (!Affected)
			{
				continue;
			}

			const FVector ImpactLocation =
				Affected->GetActorLocation() + FVector(0.0f, 0.0f, Skill.ImpactEffectZOffset);

			UNiagaraComponent* ImpactComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				World, ImpactSystem, ImpactLocation, FRotator::ZeroRotator, FVector(ImpactScale), true);
			DCCSpellBook::StopAfter(ImpactComp, 1.8f);
		}
	}
}

bool UDCCSkillComponent::GrantSkill(FName SkillId, int32 InitialRank)
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCSkillComponent::GrantSkill called on a client; ignoring."));
		return false;
	}

	if (SkillId.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCSkillComponent::GrantSkill refused a skill with no SkillId."));
		return false;
	}

	// Refuse ids the table cannot resolve. Otherwise a typo produces a skill the
	// character "knows" but can never use, which is far harder to diagnose than a
	// refusal at the moment of granting.
	FDCCSkillDef Definition;
	if (!FindSkill(SkillId, Definition))
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCSkillComponent::GrantSkill: '%s' is not a row in the skill table."),
			*SkillId.ToString());
		return false;
	}

	const int32 ClampedRank = FMath::Max(0, InitialRank);

	if (FDCCKnownSkill* Existing = FindKnownSkill(SkillId))
	{
		// Already known: promote rather than refuse, so a sponsor drop of a skill
		// the crawler already has is an upgrade instead of a wasted reward.
		if (ClampedRank > Existing->Rank)
		{
			Existing->Rank = ClampedRank;
			return true;
		}

		return false;
	}

	FDCCKnownSkill Known;
	Known.SkillId = SkillId;
	Known.Rank = ClampedRank;

	KnownSkills.Add(Known);
	return true;
}

bool UDCCSkillComponent::RemoveSkill(FName SkillId)
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCSkillComponent::RemoveSkill called on a client; ignoring."));
		return false;
	}

	return KnownSkills.RemoveAll([SkillId](const FDCCKnownSkill& Known) { return Known.SkillId == SkillId; }) > 0;
}

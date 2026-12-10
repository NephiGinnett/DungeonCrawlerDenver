#include "Stats/DCCStatsComponent.h"

#include "Session/DCCIntegrity.h"
#include "Stats/DCCRuleset.h"
#include "Stats/DCCNoDamage.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "Classes/DCCClassComponent.h"
#include "Skills/DCCSkillComponent.h"
#include "Net/UnrealNetwork.h"

UDCCStatsComponent::UDCCStatsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	bWantsInitializeComponent = true;
	SetIsReplicatedByDefault(true);

	RulesetClass = UDCCRuleset::StaticClass();
}

void UDCCStatsComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UDCCStatsComponent, AbilityScores);
	DOREPLIFETIME(UDCCStatsComponent, StatPointsSpent);
	DOREPLIFETIME(UDCCStatsComponent, EnhancedScores);
	DOREPLIFETIME(UDCCStatsComponent, DamageResistanceLevels);
	DOREPLIFETIME(UDCCStatsComponent, CurrentHitPoints);
	DOREPLIFETIME(UDCCStatsComponent, MaxHitPoints);
	DOREPLIFETIME(UDCCStatsComponent, CurrentManaPoints);
	DOREPLIFETIME(UDCCStatsComponent, MaxManaPoints);
	DOREPLIFETIME(UDCCStatsComponent, CurrentStamina);
	DOREPLIFETIME(UDCCStatsComponent, MaxStamina);
	DOREPLIFETIME(UDCCStatsComponent, bIsPlayerCharacter);
	DOREPLIFETIME(UDCCStatsComponent, bIsAllyCharacter);
	DOREPLIFETIME(UDCCStatsComponent, bInvulnerable);
	DOREPLIFETIME(UDCCStatsComponent, ShieldPoints);
	DOREPLIFETIME(UDCCStatsComponent, ShieldMax);
	DOREPLIFETIME(UDCCStatsComponent, bExposed);
	DOREPLIFETIME(UDCCStatsComponent, ExperiencePoints);
	DOREPLIFETIME(UDCCStatsComponent, ExperienceToNextLevel);
	DOREPLIFETIME(UDCCStatsComponent, Level); // was never replicated: a client's HUD and sheet showed level 1 (found 2026-12-04)
	DOREPLIFETIME(UDCCStatsComponent, Gold);
}

int32 UDCCStatsComponent::GetFullHealthSegments() const
{
	if (CurrentHitPoints <= 0 || MaxHitPoints <= 0)
	{
		return 0;
	}

	const float SegmentSize = GetRuleset()->GetHealthSegmentSize(MaxHitPoints);

	return FMath::FloorToInt32((CurrentHitPoints / SegmentSize) + KINDA_SMALL_NUMBER);
}

float UDCCStatsComponent::GetPartialHealthSegmentFraction() const
{
	if (CurrentHitPoints <= 0 || MaxHitPoints <= 0)
	{
		return 0.0f;
	}

	const float SegmentSize = GetRuleset()->GetHealthSegmentSize(MaxHitPoints);
	const float Filled = CurrentHitPoints - (GetFullHealthSegments() * SegmentSize);

	return FMath::Clamp(Filled / SegmentSize, 0.0f, 1.0f);
}

int32 UDCCStatsComponent::GetRegenCeiling() const
{
	return GetRuleset()->GetSegmentRegenCeiling(CurrentHitPoints, MaxHitPoints);
}

bool UDCCStatsComponent::IsRegenSuppressed() const
{
	return TimeSinceDamage < GetRuleset()->GetRegenDelaySeconds();
}

void UDCCStatsComponent::TickRegeneration(float DeltaSeconds)
{
	if (GetOwnerRole() != ROLE_Authority || DeltaSeconds <= 0.0f)
	{
		return;
	}

	PruneExpiredTimedAbilityModifiers();

	UDCCRuleset* Ruleset = GetRuleset();
	if (!Ruleset)
	{
		return;
	}

	TimeSinceDamage += DeltaSeconds;

	// Mana comes back regardless of recent damage. It is a casting resource, not a
	// wound, and gating it behind combat silence would mean a caster under
	// sustained pressure is exactly the caster who can never cast.
	if (CurrentManaPoints < MaxManaPoints)
	{
		ManaRegenCarry += Ruleset->GetManaRegenRate(MaxManaPoints) * DeltaSeconds;

		const int32 Whole = FMath::FloorToInt32(ManaRegenCarry);
		if (Whole > 0)
		{
			ManaRegenCarry -= Whole;
			RestoreMana(Whole);
		}
	}
	else
	{
		ManaRegenCarry = 0.0f;
	}

	if (!IsAlive() || IsRegenSuppressed())
	{
		// Carry is dropped rather than banked, so a long fight cannot store up a
		// burst of healing that lands the instant the party disengages.
		HealthRegenCarry = 0.0f;
		return;
	}

	const int32 Ceiling = GetRegenCeiling();
	if (CurrentHitPoints >= Ceiling)
	{
		HealthRegenCarry = 0.0f;
		return;
	}

	HealthRegenCarry += Ruleset->GetHealthRegenRate(MaxHitPoints) * DeltaSeconds;

	const int32 WholePoints = FMath::FloorToInt32(HealthRegenCarry);
	if (WholePoints <= 0)
	{
		return;
	}

	HealthRegenCarry -= WholePoints;

	// Clamped to the block ceiling, never to MaxHitPoints. This is the rule that
	// makes a lost block stay lost: regeneration finishes the block you are
	// standing in and then stops dead.
	const int32 PreviousHitPoints = CurrentHitPoints;
	CurrentHitPoints = FMath::Min(CurrentHitPoints + WholePoints, Ceiling);

	if (CurrentHitPoints != PreviousHitPoints)
	{
		OnHealthChanged.Broadcast(this, CurrentHitPoints, CurrentHitPoints - PreviousHitPoints);
	}
}

void UDCCStatsComponent::AddGold(int32 Amount)
{
	if (GetOwnerRole() != ROLE_Authority || Amount <= 0)
	{
		return;
	}

	Gold += Amount;
	OnGoldChanged.Broadcast(this, Amount);
}

bool UDCCStatsComponent::SpendGold(int32 Amount)
{
	if (GetOwnerRole() != ROLE_Authority || Amount <= 0 || Amount > Gold)
	{
		return false;
	}

	Gold -= Amount;
	OnGoldChanged.Broadcast(this, -Amount);

	return true;
}

int32 UDCCStatsComponent::StealGold(int32 Amount)
{
	if (GetOwnerRole() != ROLE_Authority || Amount <= 0 || Gold <= 0)
	{
		return 0;
	}

	// Takes what is there rather than failing. A bite that does nothing because
	// the victim is nearly broke reads as a bug; a bite that gets their last three
	// coins reads as the point.
	const int32 Taken = FMath::Min(Amount, Gold);

	Gold -= Taken;
	OnGoldChanged.Broadcast(this, -Taken);

	return Taken;
}

void UDCCStatsComponent::OnRep_Gold(int32 PreviousGold)
{
	OnGoldChanged.Broadcast(this, Gold - PreviousGold);
}

void UDCCStatsComponent::InitializeComponent()
{
	Super::InitializeComponent();

	// Only the server establishes starting values; clients get them by replication.
	if (GetOwnerRole() == ROLE_Authority)
	{
		// Seeded before anything derives from it. RecalculateDerivedStats reads
		// the Enhanced layer, so leaving this at its default would size Health and
		// Mana off a default score set rather than the authored one - and the
		// equipment component's own BeginPlay is too late, since it runs after
		// InitializeComponent and may not exist on this actor at all.
		EnhancedScores = AbilityScores;

		RecalculateDerivedStats(/*bRefillToFull=*/true);
	}
}

UDCCRuleset* UDCCStatsComponent::GetRuleset() const
{
	if (CachedRuleset)
	{
		return CachedRuleset;
	}

	// Both branches are spelled as TSubclassOf on purpose: a bare StaticClass()
	// returns UClass*, and the mixed ternary is ambiguous under MSVC.
	const TSubclassOf<UDCCRuleset> FallbackClass = UDCCRuleset::StaticClass();
	const TSubclassOf<UDCCRuleset> ClassToUse = RulesetClass ? RulesetClass : FallbackClass;

	// Const-cast is contained here so callers get a clean BlueprintPure getter.
	// The ruleset is stateless, so caching it lazily is safe.
	UDCCStatsComponent* MutableThis = const_cast<UDCCStatsComponent*>(this);
	MutableThis->CachedRuleset = NewObject<UDCCRuleset>(MutableThis, ClassToUse);

	return MutableThis->CachedRuleset;
}

int32 UDCCStatsComponent::GetAbilityModifier(EDCCAbility Ability) const
{
	// Enhanced: a modifier is what you roll with, and gear is part of that.
	return GetRuleset()->GetAbilityModifier(EnhancedScores.GetScore(Ability));
}

void UDCCStatsComponent::RecalculateEnhancedScores(bool bRefillToFull)
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCStatsComponent::RecalculateEnhancedScores called on a client; ignoring."));
		return;
	}

	// Start from the permanent layer every time rather than adjusting in place,
	// so removing an item can never leave a residue behind. Recomputing from base
	// is the only version of this that is correct after an arbitrary sequence of
	// equips and unequips.
	EnhancedScores = AbilityScores;

	TArray<int32> Bonuses;
	if (const UDCCEquipmentComponent* Equipment = UDCCEquipmentComponent::Find(GetOwner()))
	{
		Equipment->AccumulateAbilityBonuses(Bonuses);
	}

	// Class benefits fold in exactly like Equipment's - same array, summed in
	// place - so a class and a ring boosting the same Stat simply add.
	if (const UDCCClassComponent* Class = UDCCClassComponent::Find(GetOwner()))
	{
		TArray<int32> ClassBonuses;
		Class->AccumulateAbilityBonuses(ClassBonuses);

		Bonuses.SetNumZeroed(FMath::Max(Bonuses.Num(), ClassBonuses.Num()));
		for (int32 Index = 0; Index < ClassBonuses.Num(); ++Index)
		{
			Bonuses[Index] += ClassBonuses[Index];
		}
	}

	// A drink's temporary nudge folds in exactly like Equipment/Class's - same
	// array, summed in place - so it stacks or cancels with the rest rather
	// than needing its own special-cased pass.
	if (!TimedAbilityModifiers.IsEmpty())
	{
		Bonuses.SetNumZeroed(FMath::Max(Bonuses.Num(), static_cast<int32>(EDCCAbility::MAX)));
		for (const FDCCTimedAbilityModifier& Modifier : TimedAbilityModifiers)
		{
			const int32 Index = static_cast<int32>(Modifier.Ability);
			if (Bonuses.IsValidIndex(Index))
			{
				Bonuses[Index] += Modifier.Amount;
			}
		}
	}

	for (int32 Index = 0; Index < Bonuses.Num(); ++Index)
	{
		if (!EnhancedScores.Scores.IsValidIndex(Index) || Bonuses[Index] == 0)
		{
			continue;
		}

		// Floored at 1. A score of zero would divide the banded modifier table's
		// bottom rung out from under itself, and the books have no concept of a
		// zero stat anyway - cursed gear should make you bad at something, not
		// remove the something.
		EnhancedScores.Scores[Index] = FMath::Max(1, EnhancedScores.Scores[Index] + Bonuses[Index]);
	}

	// Constitution feeds Health and Intelligence feeds Mana, so a ring that moves
	// either has to move the pools with it or the numbers quietly disagree.
	// bRefillToFull is almost always false - see this function's header comment
	// for the one exception (the initial post-spawn call).
	RecalculateDerivedStats(bRefillToFull);

	RecalculateDamageResistances();
}

void UDCCStatsComponent::RecalculateDamageResistances()
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		return;
	}

	TArray<FDCCResistanceSource> Sources;
	if (const UDCCEquipmentComponent* Equipment = UDCCEquipmentComponent::Find(GetOwner()))
	{
		Equipment->AccumulateDamageResistances(Sources);
	}
	if (const UDCCClassComponent* Class = UDCCClassComponent::Find(GetOwner()))
	{
		Class->AccumulateDamageResistances(Sources);
	}
	Sources.Append(InnateResistances);

	// Counted rather than "last one wins", so a Resistant from Equipment and a
	// Vulnerable from a Class benefit on the same type cancel to Normal
	// regardless of which happened to be accumulated first - see
	// EDCCResistanceLevel's own comment for why that is the intended rule.
	TArray<int32> ResistantCount, VulnerableCount;
	TArray<bool> Immune;
	const int32 TypeCount = static_cast<int32>(EDCCDamageType::MAX);
	ResistantCount.SetNumZeroed(TypeCount);
	VulnerableCount.SetNumZeroed(TypeCount);
	Immune.SetNumZeroed(TypeCount);

	for (const FDCCResistanceSource& Source : Sources)
	{
		const int32 Index = static_cast<int32>(Source.Type);
		if (!ResistantCount.IsValidIndex(Index))
		{
			continue;
		}

		switch (Source.Level)
		{
		case EDCCResistanceLevel::Resistant:  ++ResistantCount[Index]; break;
		case EDCCResistanceLevel::Vulnerable: ++VulnerableCount[Index]; break;
		case EDCCResistanceLevel::Immune:     Immune[Index] = true; break;
		default: break;
		}
	}

	DamageResistanceLevels.SetNumZeroed(TypeCount);
	for (int32 Index = 0; Index < TypeCount; ++Index)
	{
		EDCCResistanceLevel Final = EDCCResistanceLevel::Normal;
		if (Immune[Index])
		{
			Final = EDCCResistanceLevel::Immune;
		}
		else if ((ResistantCount[Index] > 0) != (VulnerableCount[Index] > 0))
		{
			Final = ResistantCount[Index] > 0 ? EDCCResistanceLevel::Resistant : EDCCResistanceLevel::Vulnerable;
		}

		DamageResistanceLevels[Index] = static_cast<uint8>(Final);
	}
}

EDCCResistanceLevel UDCCStatsComponent::GetResistanceLevel(EDCCDamageType DamageType) const
{
	const int32 Index = static_cast<int32>(DamageType);
	return DamageResistanceLevels.IsValidIndex(Index)
		? static_cast<EDCCResistanceLevel>(DamageResistanceLevels[Index])
		: EDCCResistanceLevel::Normal;
}

void UDCCStatsComponent::SetInvulnerable(bool bNewInvulnerable)
{
	if (GetOwnerRole() == ROLE_Authority)
	{
		bInvulnerable = bNewInvulnerable;
	}
}

void UDCCStatsComponent::SetIsAllyCharacter(bool bNewIsAlly)
{
	if (GetOwnerRole() != ROLE_Authority || bIsAllyCharacter == bNewIsAlly)
	{
		return;
	}

	bIsAllyCharacter = bNewIsAlly;

	// Refilled, because this runs at spawn and a freshly promoted ally arriving
	// on a fraction of its new maximum would look like it had already been hurt.
	RecalculateDerivedStats(/*bRefillToFull=*/true);
}

void UDCCStatsComponent::RecalculateDerivedStats(bool bRefillToFull)
{
	const int32 PreviousHitPoints = CurrentHitPoints;
	const int32 PreviousManaPoints = CurrentManaPoints;

	MaxHitPoints = GetRuleset()->GetMaxHitPoints(EnhancedScores, Level);

	// The player's cushion is applied here rather than inside GetMaxHitPoints so
	// that the ruleset's own curve stays the honest answer to "how tough is this
	// character", and the concession to playability is visible as a separate step.
	if (bIsPlayerCharacter || bCrawlerToughness)
	{
		MaxHitPoints = FMath::Max(1,
			FMath::RoundToInt32(MaxHitPoints * GetRuleset()->GetPlayerToughnessMultiplier()));
	}
	else if (bIsAllyCharacter)
	{
		// Smaller cushion than a player's, for the same reason players get one at
		// all: an ally dying is a story beat, but an ally dying every fight is
		// just attrition the party cannot do anything about.
		MaxHitPoints = FMath::Max(1,
			FMath::RoundToInt32(MaxHitPoints * GetRuleset()->GetAllyToughnessMultiplier()));
	}

	CurrentHitPoints = bRefillToFull ? MaxHitPoints : FMath::Clamp(CurrentHitPoints, 0, MaxHitPoints);

	ExperienceToNextLevel = GetRuleset()->GetExperienceToNextLevel(Level);

	MaxManaPoints = GetRuleset()->GetMaxManaPoints(EnhancedScores, Level);
	CurrentManaPoints = bRefillToFull ? MaxManaPoints : FMath::Clamp(CurrentManaPoints, 0, MaxManaPoints);

	int32 AthleticsRank = 0;
	if (const UDCCSkillComponent* Skills = GetOwner() ? GetOwner()->FindComponentByClass<UDCCSkillComponent>() : nullptr)
	{
		AthleticsRank = Skills->GetSkillRank(TEXT("Athletics"));
	}

	MaxStamina = GetRuleset()->GetMaxStamina(EnhancedScores, Level, AthleticsRank);
	CurrentStamina = bRefillToFull ? MaxStamina : FMath::Clamp(CurrentStamina, 0.0f, MaxStamina);

	if (CurrentHitPoints != PreviousHitPoints)
	{
		OnHealthChanged.Broadcast(this, CurrentHitPoints, CurrentHitPoints - PreviousHitPoints);
	}

	if (CurrentManaPoints != PreviousManaPoints)
	{
		OnManaChanged.Broadcast(this, CurrentManaPoints, CurrentManaPoints - PreviousManaPoints);
	}
}

bool UDCCStatsComponent::SpendMana(int32 Amount)
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCStatsComponent::SpendMana called on a client; ignoring. Mana is server-authoritative."));
		return false;
	}

	if (Amount < 0 || !CanAffordMana(Amount))
	{
		return false;
	}

	const int32 PreviousManaPoints = CurrentManaPoints;
	CurrentManaPoints -= Amount;

	if (CurrentManaPoints != PreviousManaPoints)
	{
		OnManaChanged.Broadcast(this, CurrentManaPoints, CurrentManaPoints - PreviousManaPoints);
	}

	return true;
}

void UDCCStatsComponent::RestoreMana(int32 Amount)
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCStatsComponent::RestoreMana called on a client; ignoring. Mana is server-authoritative."));
		return;
	}

	if (Amount <= 0)
	{
		return;
	}

	const int32 PreviousManaPoints = CurrentManaPoints;
	CurrentManaPoints = FMath::Min(MaxManaPoints, CurrentManaPoints + Amount);

	if (CurrentManaPoints != PreviousManaPoints)
	{
		OnManaChanged.Broadcast(this, CurrentManaPoints, CurrentManaPoints - PreviousManaPoints);
	}
}

void UDCCStatsComponent::OnRep_CurrentManaPoints(int32 PreviousManaPoints)
{
	OnManaChanged.Broadcast(this, CurrentManaPoints, CurrentManaPoints - PreviousManaPoints);
}

bool UDCCStatsComponent::ConsumeStamina(float Amount)
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		return false;
	}

	if (CurrentStamina <= 0.0f)
	{
		return false;
	}

	CurrentStamina = FMath::Max(0.0f, CurrentStamina - FMath::Max(0.0f, Amount));

	// True while there is still something left to spend next frame, which is what
	// makes this usable directly as a "can keep going" test.
	return CurrentStamina > 0.0f;
}

void UDCCStatsComponent::RecoverStamina(float Amount)
{
	if (GetOwnerRole() != ROLE_Authority || Amount <= 0.0f)
	{
		return;
	}

	const float Top = MaxStamina * FMath::Clamp(StaminaCeiling, 0.0f, 1.0f);
	CurrentStamina = FMath::Max(CurrentStamina, FMath::Min(Top, CurrentStamina + Amount));
}

void UDCCStatsComponent::ApplyDamage(int32 Amount, EDCCDamageType DamageType)
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCStatsComponent::ApplyDamage called on a client; ignoring. Damage is server-authoritative."));
		return;
	}

	// Checked here because this is the one funnel every damage source shares -
	// melee, skills, the radiation aura and the boss charge all arrive through it.
	if (bInvulnerable || (!bIgnoreNoDamageZones && DCCNoDamage::Active(GetWorld(), GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector)))
	{
		return;
	}

	// Applied before the Amount<=0 early-out on purpose: Immune reducing a hit
	// to 0 should read as "no damage", the same outcome as any other 0-damage
	// hit, rather than needing a second special case.
	switch (GetResistanceLevel(DamageType))
	{
	case EDCCResistanceLevel::Resistant:  Amount = FMath::CeilToInt32(Amount * 0.5f); break;
	case EDCCResistanceLevel::Vulnerable: Amount *= 2; break;
	case EDCCResistanceLevel::Immune:     Amount = 0; break;
	default: break;
	}

	if (Amount <= 0 || !IsAlive())
	{
		return;
	}

	// Marked: every hit lands harder. Then a shield soaks what it can before hit points see any of it (2026-12-08).
	TickStatus();
	if (bExposed && ExposedScale > 1.0f)
	{
		Amount = FMath::CeilToInt32(Amount * ExposedScale);
	}
	if (ShieldPoints > 0)
	{
		const int32 Soaked = FMath::Min(ShieldPoints, Amount);
		ShieldPoints -= Soaked;
		Amount -= Soaked;
		if (ShieldPoints <= 0)
		{
			ShieldPoints = 0;
			ShieldMax = 0;
		}
		if (Amount <= 0)
		{
			TimeSinceDamage = 0.0f;
			return;
		}
	}

	const int32 PreviousHitPoints = CurrentHitPoints;
	CurrentHitPoints = FMath::Max(FMath::Clamp(HitPointFloor, 0, PreviousHitPoints), CurrentHitPoints - Amount);

	// Restarts the quiet period. Sustained pressure therefore suppresses
	// regeneration entirely, which is what stops a block refilling mid-exchange.
	TimeSinceDamage = 0.0f;
	HealthRegenCarry = 0.0f;

	// The server does not receive its own OnRep, so broadcast here. Clients get
	// the equivalent broadcast from OnRep_CurrentHitPoints.
	OnHealthChanged.Broadcast(this, CurrentHitPoints, CurrentHitPoints - PreviousHitPoints);

	if (CurrentHitPoints == 0 && PreviousHitPoints > 0)
	{
		OnDied.Broadcast(this);
	}
}

void UDCCStatsComponent::RaiseFromDown(int32 HitPoints)
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		return;
	}
	const int32 Previous = CurrentHitPoints;
	CurrentHitPoints = FMath::Clamp(FMath::Max(CurrentHitPoints, HitPoints), 1, FMath::Max(1, MaxHitPoints));
	if (CurrentHitPoints != Previous)
	{
		OnHealthChanged.Broadcast(this, CurrentHitPoints, CurrentHitPoints - Previous);
	}
}

void UDCCStatsComponent::Heal(int32 Amount)
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCStatsComponent::Heal called on a client; ignoring. Healing is server-authoritative."));
		return;
	}

	if (Amount <= 0 || !IsAlive())
	{
		return;
	}

	const int32 PreviousHitPoints = CurrentHitPoints;
	CurrentHitPoints = FMath::Min(MaxHitPoints, CurrentHitPoints + Amount);

	if (CurrentHitPoints != PreviousHitPoints)
	{
		OnHealthChanged.Broadcast(this, CurrentHitPoints, CurrentHitPoints - PreviousHitPoints);
	}
}

void UDCCStatsComponent::AddShield(int32 Amount, float Seconds, int32 Cap)
{
	const UWorld* World = GetWorld();
	if (GetOwnerRole() != ROLE_Authority || !World || Amount <= 0 || !IsAlive())
	{
		return;
	}
	TickStatus();
	const int32 Limit = Cap > 0 ? Cap : FMath::Max(1, MaxHitPoints);
	// Never trims a bigger shield already up: a small one on top only tops it toward the cap.
	ShieldPoints = FMath::Max(ShieldPoints, FMath::Min(Limit, ShieldPoints + Amount));
	ShieldMax = FMath::Max(ShieldPoints, FMath::Min(FMath::Max(Limit, ShieldMax), ShieldMax + Amount));
	ShieldUntil = FMath::Max(ShieldUntil, World->GetTimeSeconds() + FMath::Max(1.0f, Seconds));
}

int32 UDCCStatsComponent::HealWithOverheal(int32 Amount, float Share, float Seconds)
{
	if (GetOwnerRole() != ROLE_Authority || Amount <= 0 || !IsAlive())
	{
		return 0;
	}
	const int32 Room = FMath::Max(0, MaxHitPoints - CurrentHitPoints);
	const int32 Healed = FMath::Min(Room, Amount);
	if (Healed > 0)
	{
		Heal(Healed);
	}
	const int32 Over = FMath::RoundToInt((Amount - Healed) * Share);
	if (Over > 0)
	{
		// Overheal never stacks past half the body's health, or a coach could build a wall nobody can hurt.
		AddShield(Over, Seconds, FMath::Max(1, MaxHitPoints / 2));
	}
	return Healed;
}

void UDCCStatsComponent::Expose(float Scale, float Seconds)
{
	const UWorld* World = GetWorld();
	if (GetOwnerRole() != ROLE_Authority || !World || Seconds <= 0.0f || !IsAlive())
	{
		return;
	}
	ExposedScale = FMath::Max(bExposed ? ExposedScale : 1.0f, Scale);
	ExposedUntil = FMath::Max(ExposedUntil, World->GetTimeSeconds() + Seconds);
	bExposed = true;
}

void UDCCStatsComponent::TickStatus()
{
	const UWorld* World = GetWorld();
	if (GetOwnerRole() != ROLE_Authority || !World)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	if (ShieldPoints > 0 && Now >= ShieldUntil)
	{
		ShieldPoints = 0;
		ShieldMax = 0;
	}
	if (bExposed && (Now >= ExposedUntil || !IsAlive()))
	{
		bExposed = false;
		ExposedScale = 1.0f;
	}
}

void UDCCStatsComponent::ApplyTimedAbilityModifier(EDCCAbility Ability, int32 Amount, float DurationSeconds)
{
	if (GetOwnerRole() != ROLE_Authority || Amount == 0 || DurationSeconds <= 0.0f)
	{
		return;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FDCCTimedAbilityModifier& Modifier = TimedAbilityModifiers.AddDefaulted_GetRef();
	Modifier.Ability = Ability;
	Modifier.Amount = Amount;
	Modifier.ExpiryWorldTime = World->GetTimeSeconds() + DurationSeconds;

	RecalculateEnhancedScores();
}

void UDCCStatsComponent::PruneExpiredTimedAbilityModifiers()
{
	if (TimedAbilityModifiers.IsEmpty())
	{
		return;
	}

	const UWorld* World = GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.0f;

	const int32 RemovedCount = TimedAbilityModifiers.RemoveAll(
		[Now](const FDCCTimedAbilityModifier& Modifier) { return Now >= Modifier.ExpiryWorldTime; });

	if (RemovedCount > 0)
	{
		RecalculateEnhancedScores();
	}
}

FDCCCheckResult UDCCStatsComponent::ResolveCheck(EDCCAbility Ability, int32 DifficultyClass, int32 SituationalBonus)
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCStatsComponent::ResolveCheck called on a client; ignoring. Rolls are server-authoritative."));
		return FDCCCheckResult();
	}

	return GetRuleset()->ResolveCheck(EnhancedScores, Ability, DifficultyClass, SituationalBonus);
}

void UDCCStatsComponent::RefreshDerivedStats(bool bRefillToFull)
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		UE_LOG(LogTemp, Warning, TEXT("DCCStatsComponent::RefreshDerivedStats called on a client; ignoring. Derived stats are server-authoritative."));
		return;
	}

	// A ruleset swap or a stat change can both invalidate the cache.
	CachedRuleset = nullptr;

	RecalculateDerivedStats(bRefillToFull);
}

void UDCCStatsComponent::OnRep_CurrentHitPoints(int32 PreviousHitPoints)
{
	OnHealthChanged.Broadcast(this, CurrentHitPoints, CurrentHitPoints - PreviousHitPoints);

	if (CurrentHitPoints == 0 && PreviousHitPoints > 0)
	{
		OnDied.Broadcast(this);
	}
}

void UDCCStatsComponent::SetIsPlayerCharacter(bool bNewIsPlayerCharacter)
{
	if (GetOwnerRole() != ROLE_Authority || bIsPlayerCharacter == bNewIsPlayerCharacter)
	{
		return;
	}

	bIsPlayerCharacter = bNewIsPlayerCharacter;

	// The health fraction is preserved rather than refilled. Possession happens at
	// spawn where the two are the same, but a mid-match possession change - the DM
	// taking over an NPC, say - must not read as a free full heal.
	const float PreviousFraction = GetHealthFraction();

	RecalculateDerivedStats(/*bRefillToFull=*/false);

	CurrentHitPoints = FMath::Clamp(
		FMath::RoundToInt32(MaxHitPoints * PreviousFraction), 1, MaxHitPoints);
}

void UDCCStatsComponent::AddExperience(int32 Amount)
{
	if (GetOwnerRole() != ROLE_Authority || Amount <= 0)
	{
		return;
	}

	// Already capped: XP is not banked toward a level that cannot be reached.
	// Held at the threshold instead of accumulating, so the HUD bar reads full
	// and stays there rather than climbing forever behind a number that has
	// stopped meaning anything.
	if (IsAtMaxLevel())
	{
		ExperiencePoints = FMath::Max(ExperienceToNextLevel, 0);
		return;
	}

	ExperiencePoints += Amount;
	OnExperienceChanged.Broadcast(this, Amount);

	// Loop, because a floor-clear bonus can be worth more than one level and the
	// remainder has to carry rather than evaporate. Stops at MaxLevel - a single
	// large award cannot vault past the cap.
	while (!IsAtMaxLevel() && ExperienceToNextLevel > 0 && ExperiencePoints >= ExperienceToNextLevel)
	{
		ExperiencePoints -= ExperienceToNextLevel;
		++Level;

		// Levelling restores the character to full. It is the one moment the books
		// treat as a genuine reward rather than a number going up, and healing on
		// it is what makes clearing a floor feel like a checkpoint.
		RecalculateDerivedStats(/*bRefillToFull=*/true);

		OnLevelUp.Broadcast(this, Level);
	}

	// Landing exactly on the cap: park the bar full rather than leaving a
	// half-filled one that will never move again.
	if (IsAtMaxLevel())
	{
		ExperiencePoints = FMath::Max(ExperienceToNextLevel, 0);
	}
}

void UDCCStatsComponent::Server_RaiseAbility_Implementation(EDCCAbility Ability)
{
	if (!DCCIntegrity::Allow(GetOwner(), TEXT("stat point"), 6.0f, 10.0f))
	{
		return;
	}
	const int32 Index = static_cast<int32>(Ability);
	if (Index < 0 || Index >= static_cast<int32>(EDCCAbility::MAX) || GetUnspentStatPoints() <= 0)
	{
		return;
	}
	AbilityScores.SetScore(Ability, AbilityScores.GetScore(Ability) + 1);
	++StatPointsSpent;
	// A raise is not a rest: keep the current health and mana where they are, only the ceilings move.
	RecalculateEnhancedScores(false);
	UE_LOG(LogTemp, Log, TEXT("[DCC Stats] %s raised ability %d to %d (%d points left)"), *GetNameSafe(GetOwner()), Index,
		AbilityScores.GetScore(Ability), GetUnspentStatPoints());
}

void UDCCStatsComponent::OnRep_ExperiencePoints(int32 PreviousExperience)
{
	OnExperienceChanged.Broadcast(this, ExperiencePoints - PreviousExperience);
}

void UDCCStatsComponent::OnRep_AbilityScores()
{
	// Clients mirror the server's derived values rather than recomputing them,
	// so a ruleset change can never desync max HP between machines.
	CachedRuleset = nullptr;
}

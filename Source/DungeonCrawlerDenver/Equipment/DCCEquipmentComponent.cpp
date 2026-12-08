#include "Equipment/DCCEquipmentComponent.h"
#include "Arcade/DCCCosmetics.h"
#include "Misc/PackageName.h"

#include "Characters/DCCCharacterBase.h"
#include "Items/DCCInventoryComponent.h"
#include "Items/DCCPickup.h"
#include "Stats/DCCStatsComponent.h"
#include "Combat/DCCGameState.h"
#include "UI/DCCEventLogTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Engine/DataTable.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Bench/DCCBenchData.h"
#include "UObject/ConstructorHelpers.h"

UDCCEquipmentComponent::UDCCEquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	// Defaulted for the same reason as the other tables: an unassigned table
	// fails silently, and silence is the worst failure mode this project has.
	static ConstructorHelpers::FObjectFinder<UDataTable> DefaultTable(
		TEXT("/Game/DCC/Equipment/DT_DCCEquipment.DT_DCCEquipment"));
	if (DefaultTable.Succeeded())
	{
		EquipmentTable = DefaultTable.Object;
	}
}

void UDCCEquipmentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UDCCEquipmentComponent, Equipped);
}

void UDCCEquipmentComponent::BeginPlay()
{
	Super::BeginPlay();

	// Anything authored onto the actor before play starts still needs its meshes
	// built and its stats folded in.
	RebuildVisuals();

	if (GetOwner() && GetOwner()->HasAuthority())
	{
		// True here only: InitializeComponent already refilled Current to Max
		// against the UNENHANCED scores (equipment cannot be read that early),
		// so a character with stat-boosting starting gear would otherwise spawn
		// permanently pinned below the true, gear-inclusive max the moment this
		// recalculates it - clamped down next time, never refilled up. Every
		// other caller of NotifyStatsDirty leaves this false.
		NotifyStatsDirty(/*bRefillToFull=*/true);
	}
}

UDCCEquipmentComponent* UDCCEquipmentComponent::Find(AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UDCCEquipmentComponent>() : nullptr;
}

ADCCCharacterBase* UDCCEquipmentComponent::GetOwningCharacter() const
{
	return Cast<ADCCCharacterBase>(GetOwner());
}

bool UDCCEquipmentComponent::FindItem(FName ItemId, FDCCEquipmentDef& OutItem) const
{
	if (ItemId.IsNone())
	{
		return false;
	}

	static const FString Context(TEXT("DCCEquipment"));
	if (const FDCCEquipmentDef* Row = EquipmentTable ? EquipmentTable->FindRow<FDCCEquipmentDef>(ItemId, Context, false) : nullptr)
	{
		OutItem = *Row;
		if (OutItem.ItemId.IsNone())
		{
			OutItem.ItemId = ItemId;
		}
		FillPlaceholderMesh(OutItem);
		return true;
	}

	// The Prize Counter's pieces (2026-12-05): equipment rows built from the cosmetics catalogue.
	return DCCCosmetics::ToEquipmentDef(ItemId, OutItem);
}

void UDCCEquipmentComponent::FillPlaceholderMesh(FDCCEquipmentDef& Item)
{
	// A row with no worn mesh falls back to its own placeholder, /Game/DCC/Equipment/Placeholders/SM_<ItemId>, when one was
	// built (Tools/build_item_placeholders.py). 2026-12-04, Zoe: "I don't seem to see the bifocals in this version": the
	// table's Mesh links for every Head placeholder (bifocals, hard hat, headset, crown, halo) were lost in its Dec 3 save,
	// while the meshes themselves still shipped.
	if (!Item.Mesh.IsNull() || Item.ItemId.IsNone() || (Item.Slot != EDCCEquipmentSlot::Head && Item.Slot != EDCCEquipmentSlot::MainHand && Item.Slot != EDCCEquipmentSlot::OffHand))
	{
		return;
	}
	const FString Name = TEXT("SM_") + Item.ItemId.ToString();
	const FString Package = TEXT("/Game/DCC/Equipment/Placeholders/") + Name;
	static TMap<FString, bool> Exists;
	bool* Known = Exists.Find(Package);
	if (!Known)
	{
		Known = &Exists.Add(Package, FPackageName::DoesPackageExist(Package));
	}
	if (*Known)
	{
		Item.Mesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Package + TEXT(".") + Name));
	}
}

bool UDCCEquipmentComponent::FindCursedCombatStartEffect(FDCCEquipmentDef& OutItem) const
{
	for (const FDCCEquippedItem& Item : Equipped)
	{
		FDCCEquipmentDef Def;
		if (FindItem(Item.ItemId, Def) && Def.bIsCursed && Def.bForcesActionOnCombatStart)
		{
			OutItem = Def;
			return true;
		}
	}

	return false;
}

FName UDCCEquipmentComponent::GetEquippedId(EDCCEquipmentSlot Slot) const
{
	for (const FDCCEquippedItem& Item : Equipped)
	{
		if (Item.Slot == Slot)
		{
			return Item.ItemId;
		}
	}

	return NAME_None;
}

namespace
{
	// A piece you were wearing always fits in the bag, even when the bag was already full.
	// Equipping over it, or taking it off, must not delete it.
	void ReturnWornToBag(AActor* Owner, FName ItemId)
	{
		ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(Owner);
		if (!Crawler || !Crawler->Inventory || ItemId.IsNone())
		{
			UE_LOG(LogTemp, Log, TEXT("[DCC Equip] %s had nowhere to go back to"), *ItemId.ToString());
			return;
		}
		Crawler->Inventory->AddGearRecord(ItemId);
	}
}

bool UDCCEquipmentComponent::Equip(FName ItemId)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return false;
	}

	FDCCEquipmentDef Item;
	if (!FindItem(ItemId, Item))
	{
		return false;
	}

	// A cursed item already in this slot cannot be swapped out either -
	// otherwise "cannot be unequipped" would just be a speed bump, since
	// equipping something else into the same slot silently replaces it.
	for (const FDCCEquippedItem& Existing : Equipped)
	{
		if (Existing.Slot == Item.Slot)
		{
			FDCCEquipmentDef ExistingDef;
			if (FindItem(Existing.ItemId, ExistingDef) && ExistingDef.bIsCursed)
			{
				return false;
			}
			break;
		}
	}

	// Whatever the replaced item's container was holding must not simply
	// disappear with it - spilled into the world before the entry is removed.
	for (const FDCCEquippedItem& Existing : Equipped)
	{
		if (Existing.Slot == Item.Slot && !Existing.Contents.IsEmpty())
		{
			SpillContainerContents(Existing);
		}
	}

	// One item per slot: replacing is the normal case, so it is handled here
	// rather than making every caller unequip first. The piece that was there
	// goes back to the bag. Callers used to drop it on the floor of the function.
	const FName Previous = GetEquippedId(Item.Slot);
	Equipped.RemoveAll([&Item](const FDCCEquippedItem& Existing)
	{
		return Existing.Slot == Item.Slot;
	});
	if (!Previous.IsNone() && Previous != ItemId)
	{
		ReturnWornToBag(Owner, Previous);
	}

	FDCCEquippedItem Entry;
	Entry.Slot = Item.Slot;
	Entry.ItemId = ItemId;
	Equipped.Add(Entry);

	// The server does not receive its own OnRep, so both halves are driven here
	// explicitly. Everything below this line is what OnRep_Equipped does too.
	RebuildVisuals();
	NotifyStatsDirty();
	OnEquipmentChanged.Broadcast(this);

	// Equipping used to be silent - a slot swap with no confirmation reads
	// exactly like nothing happened, which is what "I picked it up but can't
	// find it" reports usually turn out to be. One line, same feed everything
	// else uses.
	ADCCGameState::Log(Owner, EDCCLogCategory::Experience, FText::Format(
		NSLOCTEXT("DCC", "LogEquipped", "{0} equips {1}."),
		FText::FromString(GetNameSafe(Owner)), Item.DisplayName));

	return true;
}

bool UDCCEquipmentComponent::Unequip(EDCCEquipmentSlot Slot)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return false;
	}

	// A cursed item cannot be voluntarily taken off - that is the whole point
	// of it being cursed. No removal mechanism exists anywhere in this project
	// yet, so this is currently a one-way door once something cursed is worn.
	for (const FDCCEquippedItem& Existing : Equipped)
	{
		if (Existing.Slot == Slot)
		{
			FDCCEquipmentDef Def;
			if (FindItem(Existing.ItemId, Def) && Def.bIsCursed)
			{
				return false;
			}
			break;
		}
	}

	// Same reasoning as Equip: spill before removing, or a container's contents
	// are simply gone the moment the container itself is taken off.
	const FName Was = GetEquippedId(Slot);
	for (const FDCCEquippedItem& Existing : Equipped)
	{
		if (Existing.Slot == Slot && !Existing.Contents.IsEmpty())
		{
			SpillContainerContents(Existing);
		}
	}

	// Into the bag before the slot forgets it, so a failed record cannot lose the piece.
	ReturnWornToBag(Owner, Was);

	const int32 Removed = Equipped.RemoveAll([Slot](const FDCCEquippedItem& Existing)
	{
		return Existing.Slot == Slot;
	});

	if (Removed <= 0)
	{
		return false;
	}

	RebuildVisuals();
	NotifyStatsDirty();
	OnEquipmentChanged.Broadcast(this);

	return true;
}

int32 UDCCEquipmentComponent::LiftCurses()
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority())
	{
		return 0;
	}
	TArray<EDCCEquipmentSlot> Cursed;
	for (const FDCCEquippedItem& Existing : Equipped)
	{
		FDCCEquipmentDef Def;
		if (FindItem(Existing.ItemId, Def) && Def.bIsCursed)
		{
			Cursed.Add(Existing.Slot);
		}
	}
	for (const EDCCEquipmentSlot Slot : Cursed)
	{
		ReturnWornToBag(Owner, GetEquippedId(Slot));
		Equipped.RemoveAll([Slot](const FDCCEquippedItem& Existing) { return Existing.Slot == Slot; });
	}
	if (Cursed.Num() > 0)
	{
		RebuildVisuals();
		NotifyStatsDirty();
		OnEquipmentChanged.Broadcast(this);
	}
	return Cursed.Num();
}

int32 UDCCEquipmentComponent::UseUpSlot(EDCCEquipmentSlot Slot)
{
	AActor* Owner = GetOwner();
	const FName Was = GetEquippedId(Slot);
	if (!Owner || !Owner->HasAuthority() || Was.IsNone())
	{
		return 0;
	}
	Equipped.RemoveAll([Slot](const FDCCEquippedItem& Existing) { return Existing.Slot == Slot; });

	// The next one off the stack, straight into the hand (2026-12-03, Zoe: explosives are single use).
	int32 Left = 0;
	int32 Next = INDEX_NONE;
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(Owner);
	if (Crawler && Crawler->Inventory)
	{
		for (int32 i = 0; i < Crawler->Inventory->Items.Num(); ++i)
		{
			if (Crawler->Inventory->Items[i].EquipmentItemId == Was)
			{
				++Left;
				Next = Next == INDEX_NONE ? i : Next;
			}
		}
	}
	if (Next != INDEX_NONE && Crawler->Inventory->EquipItem(Next))
	{
		return Left;
	}
	RebuildVisuals();
	NotifyStatsDirty();
	OnEquipmentChanged.Broadcast(this);
	return Left;
}

void UDCCEquipmentComponent::OnRep_Equipped()
{
	RebuildVisuals();
	OnEquipmentChanged.Broadcast(this);
}

void UDCCEquipmentComponent::AccumulateAbilityBonuses(TArray<int32>& OutBonuses) const
{
	OutBonuses.SetNumZeroed(static_cast<int32>(EDCCAbility::MAX));

	for (const FDCCEquippedItem& Entry : Equipped)
	{
		FDCCEquipmentDef Item;
		if (!FindItem(Entry.ItemId, Item))
		{
			continue;
		}

		// Indexed in the enum's declared order - Str, Int, Con, Dex, Cha - which
		// is the order the books list them in and the order the party's own
		// character sheet uses.
		const int32 Bonuses[] = {
			Item.BonusStrength,
			Item.BonusIntelligence,
			Item.BonusConstitution,
			Item.BonusDexterity,
			Item.BonusCharisma,
		};

		const int32 Count = FMath::Min(
			static_cast<int32>(UE_ARRAY_COUNT(Bonuses)), OutBonuses.Num());

		for (int32 Index = 0; Index < Count; ++Index)
		{
			OutBonuses[Index] += Bonuses[Index];
		}
	}
}

TArray<FDCCModifierSource> UDCCEquipmentComponent::GetAbilityBonusSources(EDCCAbility Ability) const
{
	TArray<FDCCModifierSource> Sources;

	for (const FDCCEquippedItem& Entry : Equipped)
	{
		FDCCEquipmentDef Item;
		if (!FindItem(Entry.ItemId, Item))
		{
			continue;
		}

		const int32 Bonuses[] = {
			Item.BonusStrength,
			Item.BonusIntelligence,
			Item.BonusConstitution,
			Item.BonusDexterity,
			Item.BonusCharisma,
		};

		const int32 Index = static_cast<int32>(Ability);
		const bool bValidIndex = Index >= 0 && Index < static_cast<int32>(UE_ARRAY_COUNT(Bonuses));
		if (bValidIndex && Bonuses[Index] != 0)
		{
			FDCCModifierSource& Source = Sources.AddDefaulted_GetRef();
			Source.Label = Item.DisplayName;
			Source.Amount = Bonuses[Index];
		}
	}

	return Sources;
}

int32 UDCCEquipmentComponent::GetSkillRankBonus(FName SkillId) const
{
	int32 Total = 0;
	if (SkillId.IsNone())
	{
		return Total;
	}
	for (const FDCCEquippedItem& Entry : Equipped)
	{
		FDCCEquipmentDef Item;
		if (FindItem(Entry.ItemId, Item) && Item.BonusSkillId == SkillId)
		{
			Total += Item.BonusSkillRanks;
		}
	}
	return Total;
}

float UDCCEquipmentComponent::GetTotalEquippedMass() const
{
	float Total = 0.0f;

	for (const FDCCEquippedItem& Entry : Equipped)
	{
		FDCCEquipmentDef Item;
		if (FindItem(Entry.ItemId, Item))
		{
			Total += Item.MassKilograms;
		}
	}

	return Total;
}

float UDCCEquipmentComponent::GetAttackRangeOverride() const
{
	float Best = 0.0f;

	// Longest wins, matching GetWeaponDamageDie's "best equipped" rule. Holding a
	// bow and a knife should let you shoot; being forced to the shorter of the
	// two would make picking up a sidearm a downgrade.
	for (const FDCCEquippedItem& Entry : Equipped)
	{
		FDCCEquipmentDef Item;
		if (FindItem(Entry.ItemId, Item))
		{
			Best = FMath::Max(Best, Item.AttackRangeOverride);
		}
	}

	return Best;
}

namespace
{
	/**
	 * Flat damage-die bonus for a rarity tier - the mechanical half of "better
	 * gear hits harder." None/Bronze add nothing (an unremarkable find should
	 * not need this system at all - its own authored WeaponDamageDie already
	 * does the job). Celestial skips a step at the top so the ceiling tier
	 * reads as a real jump, not just one more increment.
	 */
	int32 GetRarityDamageBonus(EDCCLootBoxTier Rarity)
	{
		switch (Rarity)
		{
		case EDCCLootBoxTier::Silver:    return 1;
		case EDCCLootBoxTier::Gold:      return 2;
		case EDCCLootBoxTier::Platinum:  return 3;
		case EDCCLootBoxTier::Legendary: return 4;
		case EDCCLootBoxTier::Celestial: return 6;
		default:                         return 0;
		}
	}
}

int32 UDCCEquipmentComponent::GetItemEffectiveDamageDie(const FDCCEquipmentDef& Item)
{
	// Zero for anything that isn't a weapon at all (WeaponDamageDie 0) -
	// rarity has nothing to add to a hat, and a rare hat should not
	// accidentally start dealing damage.
	return Item.WeaponDamageDie > 0 ? Item.WeaponDamageDie + GetRarityDamageBonus(Item.Rarity) : 0;
}

int32 UDCCEquipmentComponent::GetWeaponDamageDie() const
{
	int32 Best = 0;

	for (const FDCCEquippedItem& Entry : Equipped)
	{
		FDCCEquipmentDef Item;
		if (FindItem(Entry.ItemId, Item))
		{
			Best = FMath::Max(Best, GetItemEffectiveDamageDie(Item));
		}
	}

	return Best;
}

EDCCDamageType UDCCEquipmentComponent::GetWeaponDamageType() const
{
	int32 Best = 0;
	EDCCDamageType BestType = EDCCDamageType::Physical;

	// Tracks the die and its type together, so "best equipped" never reports
	// one weapon's die with a different weapon's type. Compared on the
	// EFFECTIVE die (rarity included), same as GetWeaponDamageDie above, so a
	// legendary dagger correctly outranks a mundane axe if its bonus pushes
	// it past the axe's raw number.
	for (const FDCCEquippedItem& Entry : Equipped)
	{
		FDCCEquipmentDef Item;
		const int32 Effective = FindItem(Entry.ItemId, Item) ? GetItemEffectiveDamageDie(Item) : 0;
		if (Effective > Best)
		{
			Best = Effective;
			BestType = Item.WeaponDamageType;
		}
	}

	return BestType;
}

float UDCCEquipmentComponent::GetWeaponIgniteSeconds() const
{
	// The same "best equipped" weapon GetWeaponDamageType picks, so the burn always comes from the axe doing the hitting.
	int32 Best = 0;
	float Seconds = 0.0f;
	for (const FDCCEquippedItem& Entry : Equipped)
	{
		FDCCEquipmentDef Item;
		const int32 Effective = FindItem(Entry.ItemId, Item) ? GetItemEffectiveDamageDie(Item) : 0;
		if (Effective > Best)
		{
			Best = Effective;
			Seconds = Item.IgniteSeconds;
		}
	}
	return Seconds;
}

void UDCCEquipmentComponent::AccumulateDamageResistances(TArray<FDCCResistanceSource>& OutSources) const
{
	for (const FDCCEquippedItem& Entry : Equipped)
	{
		FDCCEquipmentDef Item;
		if (FindItem(Entry.ItemId, Item) && Item.ResistanceLevel != EDCCResistanceLevel::Normal)
		{
			FDCCResistanceSource& Source = OutSources.AddDefaulted_GetRef();
			Source.Label = Item.DisplayName;
			Source.Type = Item.ResistanceDamageType;
			Source.Level = Item.ResistanceLevel;
			for (const EDCCDamageType Also : Item.AlsoResists)
			{
				if (Also != Item.ResistanceDamageType)
				{
					FDCCResistanceSource& More = OutSources.AddDefaulted_GetRef();
					More.Label = Item.DisplayName;
					More.Type = Also;
					More.Level = Item.ResistanceLevel;
				}
			}
		}
	}
}

bool UDCCEquipmentComponent::GrantsFlight() const
{
	for (const FDCCEquippedItem& Entry : Equipped)
	{
		FDCCEquipmentDef Item;
		if (FindItem(Entry.ItemId, Item) && Item.bGrantsFlight)
		{
			return true;
		}
	}
	return false;
}

int32 UDCCEquipmentComponent::GetEvadeBonus() const
{
	int32 Total = 0;

	for (const FDCCEquippedItem& Entry : Equipped)
	{
		FDCCEquipmentDef Item;
		if (FindItem(Entry.ItemId, Item))
		{
			Total += Item.EvadeBonus;
		}
	}

	return Total;
}

bool UDCCEquipmentComponent::CanStoreInContainer(EDCCEquipmentSlot Slot, const ADCCPickup* Item) const
{
	if (!Item)
	{
		return false;
	}

	const FDCCEquippedItem* Entry = Equipped.FindByPredicate(
		[Slot](const FDCCEquippedItem& Existing) { return Existing.Slot == Slot; });
	if (!Entry)
	{
		return false;
	}

	FDCCEquipmentDef Def;
	if (!FindItem(Entry->ItemId, Def) || !Def.bIsContainer)
	{
		return false;
	}

	if (Entry->Contents.Num() >= Def.ContainerSlots)
	{
		return false;
	}

	const bool bLiquidOk = Def.bContainerAcceptsLiquids && Item->ItemTags.Contains(TEXT("Liquid"));
	const bool bSizeOk = Item->MassKilograms <= Def.ContainerMaxItemMassKg;

	return bLiquidOk || bSizeOk;
}

bool UDCCEquipmentComponent::StoreInContainer(EDCCEquipmentSlot Slot, ADCCPickup* Item)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority() || !CanStoreInContainer(Slot, Item))
	{
		return false;
	}

	FDCCEquippedItem* Entry = Equipped.FindByPredicate(
		[Slot](const FDCCEquippedItem& Existing) { return Existing.Slot == Slot; });
	if (!Entry)
	{
		return false;
	}

	FDCCContainedItem Stored;
	Stored.PickupClass = Item->GetClass();
	Stored.DisplayName = Item->DisplayName;
	Stored.Gold = Item->GoldValue;
	Stored.EquipmentItemId = Item->EquipmentItemId;
	Stored.MassKilograms = Item->MassKilograms;
	Stored.ItemTags = Item->ItemTags;
	Entry->Contents.Add(Stored);

	// Consumed the same way a picked-up sword is: the world actor's job ends
	// the moment its identity is safely recorded somewhere else.
	Item->Destroy();

	OnEquipmentChanged.Broadcast(this);

	return true;
}

bool UDCCEquipmentComponent::TryStoreInAnyContainer(ADCCPickup* Item)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority() || !Item)
	{
		return false;
	}

	for (const FDCCEquippedItem& Entry : Equipped)
	{
		if (StoreInContainer(Entry.Slot, Item))
		{
			return true;
		}
	}

	return false;
}

ADCCPickup* UDCCEquipmentComponent::RetrieveFromContainer(EDCCEquipmentSlot Slot, int32 Index)
{
	AActor* Owner = GetOwner();
	ADCCCharacterBase* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Owner || !Owner->HasAuthority() || !Character || !World)
	{
		return nullptr;
	}

	FDCCEquippedItem* Entry = Equipped.FindByPredicate(
		[Slot](const FDCCEquippedItem& Existing) { return Existing.Slot == Slot; });
	if (!Entry || !Entry->Contents.IsValidIndex(Index))
	{
		return nullptr;
	}

	const FDCCContainedItem Stored = Entry->Contents[Index];
	Entry->Contents.RemoveAt(Index);
	OnEquipmentChanged.Broadcast(this);

	if (!Stored.PickupClass)
	{
		return nullptr;
	}

	// A step in front of the character rather than back in their hand - a
	// retrieved item re-enters the normal carry/throw loop through the
	// world, the same way anything else on the ground does.
	const FVector SpawnLocation = Character->GetActorLocation() + Character->GetActorForwardVector() * 80.0f;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	ADCCPickup* Spawned = World->SpawnActor<ADCCPickup>(Stored.PickupClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);
	if (Spawned)
	{
		Spawned->DisplayName = Stored.DisplayName;
		Spawned->GoldValue = Stored.Gold;
		Spawned->EquipmentItemId = Stored.EquipmentItemId;

		// Restored so the round trip is lossless - CanStoreInContainer's own
		// size/liquid check depends on both, and without this the item could
		// come back at the class default mass with no tags at all.
		if (Stored.MassKilograms > 0.0f)
		{
			Spawned->MassKilograms = Stored.MassKilograms;
		}
		Spawned->ItemTags = Stored.ItemTags;
	}

	return Spawned;
}

void UDCCEquipmentComponent::SpillContainerContents(const FDCCEquippedItem& Entry) const
{
	UWorld* World = GetWorld();
	const ADCCCharacterBase* Character = GetOwningCharacter();
	if (!World || !Character || Entry.Contents.IsEmpty())
	{
		return;
	}

	const FVector SpawnOrigin = Character->GetActorLocation() + Character->GetActorForwardVector() * 80.0f;

	for (const FDCCContainedItem& Stored : Entry.Contents)
	{
		if (!Stored.PickupClass)
		{
			continue;
		}

		// Lightly scattered rather than stacked on one point - the same
		// tight-circle shape DCCLoot::SpawnRolledLoot uses for the same reason.
		const FVector2D Offset = FMath::RandPointInCircle(60.0f);
		const FVector SpawnLocation = SpawnOrigin + FVector(Offset.X, Offset.Y, 0.0f);

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		ADCCPickup* Spawned = World->SpawnActor<ADCCPickup>(
			Stored.PickupClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);

		if (!Spawned)
		{
			continue;
		}

		Spawned->DisplayName = Stored.DisplayName;
		Spawned->GoldValue = Stored.Gold;
		Spawned->EquipmentItemId = Stored.EquipmentItemId;

		if (Stored.MassKilograms > 0.0f)
		{
			Spawned->MassKilograms = Stored.MassKilograms;
		}
		Spawned->ItemTags = Stored.ItemTags;
	}
}

void UDCCEquipmentComponent::NotifyStatsDirty(bool bRefillToFull)
{
	if (const ADCCCharacterBase* Character = GetOwningCharacter())
	{
		if (UDCCStatsComponent* Stats = Character->Stats)
		{
			Stats->RecalculateEnhancedScores(bRefillToFull);
		}
	}
}

void UDCCEquipmentComponent::RebuildVisuals()
{
	const ADCCCharacterBase* Character = GetOwningCharacter();
	USkeletalMeshComponent* CharacterMesh = Character ? Character->GetMesh() : nullptr;
	if (!CharacterMesh)
	{
		return;
	}

	// Bench socket overrides live on the body's mesh asset; make sure this
	// body has them before anything is hung from its sockets.
	DCCBench::ApplySockets(CharacterMesh->GetSkeletalMeshAsset());

	// Tear down first. Rebuilding wholesale rather than diffing keeps this
	// correct for the replicated case, where an array arrives changed without
	// any record of what it used to be.
	for (const TPair<EDCCEquipmentSlot, TObjectPtr<UStaticMeshComponent>>& Pair : SlotMeshes)
	{
		if (Pair.Value)
		{
			Pair.Value->DestroyComponent();
		}
	}
	SlotMeshes.Reset();

	for (const TPair<EDCCEquipmentSlot, TObjectPtr<UPointLightComponent>>& Pair : SlotLights)
	{
		if (Pair.Value)
		{
			Pair.Value->DestroyComponent();
		}
	}
	SlotLights.Reset();

	for (USceneComponent* Extra : SlotExtras)
	{
		if (Extra)
		{
			Extra->DestroyComponent();
		}
	}
	SlotExtras.Reset();

	for (const FDCCEquippedItem& Entry : Equipped)
	{
		FDCCEquipmentDef Item;
		if (!FindItem(Entry.ItemId, Item))
		{
			continue;
		}

		// The torch (2026-12-05, Zoe: "the torch, which is a diner lamp bigger than your head"). Its table row's mesh is the
		// diner's floor lamp. In the hand it is drawn as what Fort Tiner's rack hands out: a stick with a small fire on the
		// end, the same stick and fire the rack shows. Falls back to the row's mesh if the pack is missing.
		UStaticMesh* TorchStick = Entry.ItemId == FName(TEXT("Torch"))
			? LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ElderboomVillage/Meshes/SM_Worn_Wooden_Beam_tgmsdc0fa_lod3.SM_Worn_Wooden_Beam_tgmsdc0fa_lod3"))
			: nullptr;
		// The boombox (2026-12-07, Zoe): worn on the back as the model the Safe Room and the Boythrob video use, not the
		// row's kitchen prop. About 40 cm across, centred a little behind the spine socket. The bench (F3) can nudge it.
		UStaticMesh* BoomboxModel = Entry.ItemId == FName(TEXT("Boombox"))
			? LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DCC/Props/Boombox/Boombox/StaticMeshes/Boombox.Boombox"))
			: nullptr;
		UStaticMeshComponent* HeldMesh = nullptr;

		// Fall back to the mesh root when the socket is missing rather than
		// dropping the item, so a skeleton that has not had its sockets authored
		// yet shows the gear in the wrong place instead of not at all - a visible
		// wrong answer gets fixed, an invisible one does not.
		const FName Socket = CharacterMesh->DoesSocketExist(Item.AttachSocket)
			? Item.AttachSocket
			: NAME_None;

		if (TorchStick || BoomboxModel || !Item.Mesh.IsNull())
		{
			// Synchronous because equipping is a discrete, rare, player-initiated
			// event, and a sword that appears a frame late reads as a bug.
			if (UStaticMesh* LoadedMesh = TorchStick ? TorchStick : BoomboxModel ? BoomboxModel : Item.Mesh.LoadSynchronous())
			{
				if (UStaticMeshComponent* MeshComponent = NewObject<UStaticMeshComponent>(GetOwner()))
				{
					MeshComponent->SetStaticMesh(LoadedMesh);

					// Worn gear is scenery: it must never block movement, catch a
					// trace, or take part in a physics query. The character's own
					// capsule does all of that already.
					MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					MeshComponent->SetGenerateOverlapEvents(false);

					MeshComponent->RegisterComponent();
					MeshComponent->AttachToComponent(CharacterMesh,
						FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);

					// Applied AFTER the snap, in the socket's local space - this is
					// the per-item grip fix. Zero/zero (every item not yet tuned)
					// leaves the mesh exactly where SnapToTarget already put it.
					MeshComponent->SetRelativeLocation(Item.GripOffsetLocation);
					MeshComponent->SetRelativeRotation(Item.GripOffsetRotation);
					if (TorchStick)
					{
						// A stick 58 cm long and 5 thick, whatever the beam's own size, held a hand's width from its foot.
						const FBox Box = TorchStick->GetBoundingBox();
						const FVector Size = Box.GetSize().ComponentMax(FVector(1.0f));
						const FVector Scale(5.0f / Size.X, 5.0f / Size.Y, 58.0f / Size.Z);
						MeshComponent->SetRelativeScale3D(Scale);
						MeshComponent->SetRelativeLocation(FVector(-Box.GetCenter().X * Scale.X, -Box.GetCenter().Y * Scale.Y, -Box.Min.Z * Scale.Z - 16.0f));
						MeshComponent->SetRelativeRotation(FRotator::ZeroRotator);
					}
					if (BoomboxModel)
					{
						const FBox Box = BoomboxModel->GetBoundingBox();
						const float Across = FMath::Max3(float(Box.GetSize().X), float(Box.GetSize().Y), 1.0f);
						const float S = 40.0f / Across;
						MeshComponent->SetRelativeScale3D(FVector(S));
						MeshComponent->SetRelativeRotation(FRotator::ZeroRotator);
						MeshComponent->SetRelativeLocation(FVector(0.0f, 20.0f, 0.0f) - Box.GetCenter() * S);
					}

					// The gear bench (F3) wins over the table when it has a value:
					// this body's own grip first, then the every-body one.
					DCCBench::FNudge BenchGrip;
					const USkeletalMesh* BodyMesh = CharacterMesh->GetSkeletalMeshAsset();
					if (DCCBench::FindGrip(BodyMesh ? BodyMesh->GetPathName() : FString(), Item.ItemId, BenchGrip))
					{
						// The bench grip replaces the whole transform, scale included. For the torch that means the first
						// nudge shows the raw wooden beam, full size, until the bench scale brings it down: Zoe sized it
						// that way (2026-12-05, scale 0.24) and likes it, so it stays this way.
						MeshComponent->SetRelativeTransform(BenchGrip.ToTransform());
					}

					SlotMeshes.Add(Entry.Slot, MeshComponent);
					HeldMesh = MeshComponent;
				}
			}
		}

		// Independent of whether a mesh exists: a light-only item is a valid
		// shape even though nothing in the table currently uses it that way.
		// Not the flare gun (2026-12-04, Zoe: "equipping the flare gun has always made the player super bright but I don't think
		// it should"): its row carries a light from when it stood in for a lamp, and a light in the hand floods the holder.
		if (Item.bEmitsLight && Entry.ItemId != FName(TEXT("FlareGunEmergency")))
		{
			if (UPointLightComponent* LightComponent = NewObject<UPointLightComponent>(GetOwner()))
			{
				LightComponent->SetLightColor(Item.LightColor);
				LightComponent->SetIntensity(Item.LightIntensity);
				LightComponent->SetIntensityUnits(ELightUnits::Candelas);
				LightComponent->SetAttenuationRadius(Item.LightAttenuationRadius);
				LightComponent->SetCastShadows(false);
				// A soft source with little shine (2026-12-05). A hand light next to a glossy wall drew a hard white spot
				// in the wall that moved with the hand: Zoe's "light embedded in the wall that flickers" in the Safe Room.
				LightComponent->SetSourceRadius(14.0f);
				LightComponent->SetSpecularScale(0.15f);

				LightComponent->RegisterComponent();
				LightComponent->AttachToComponent(CharacterMesh,
					FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
				if (TorchStick && HeldMesh)
				{
					LightComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 50.0f)); // at the flame, not in the fist
				}

				SlotLights.Add(Entry.Slot, LightComponent);
			}
		}

		// A weapon that sets things alight burns itself (2026-12-08, the summit's Fire Axe): a small fire near the top of the
		// mesh, the head of an axe held the way the bench grips it.
		if (Item.IgniteSeconds > 0.0f && HeldMesh && HeldMesh->GetStaticMesh() && GetNetMode() != NM_DedicatedServer)
		{
			UNiagaraSystem* Fire = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/ElderboomVillage/Particles/NS_Fire_Small_Simple.NS_Fire_Small_Simple"));
			if (UNiagaraComponent* Flame = Fire ? NewObject<UNiagaraComponent>(GetOwner()) : nullptr)
			{
				const FBox Box = HeldMesh->GetStaticMesh()->GetBoundingBox();
				Flame->SetAsset(Fire);
				Flame->SetUsingAbsoluteRotation(true);
				Flame->SetUsingAbsoluteScale(true);
				Flame->RegisterComponent();
				Flame->AttachToComponent(HeldMesh, FAttachmentTransformRules::KeepRelativeTransform);
				Flame->SetRelativeLocation(FVector(Box.GetCenter().X, Box.GetCenter().Y, FMath::Lerp(Box.GetCenter().Z, Box.Max.Z, 0.75f)));
				Flame->SetRelativeScale3D(FVector(0.15f));
				Flame->Activate(true);
				SlotExtras.Add(Flame);
			}
		}

		// The torch's fire: on the end of the stick, burning straight up however the hand is turned.
		if (TorchStick && HeldMesh && GetNetMode() != NM_DedicatedServer)
		{
			UNiagaraSystem* Fire = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/ElderboomVillage/Particles/NS_Fire_Small_Simple.NS_Fire_Small_Simple"));
			if (UNiagaraComponent* Flame = Fire ? NewObject<UNiagaraComponent>(GetOwner()) : nullptr)
			{
				const FBox Box = TorchStick->GetBoundingBox();
				Flame->SetAsset(Fire);
				Flame->SetUsingAbsoluteRotation(true);
				Flame->SetUsingAbsoluteScale(true);
				Flame->RegisterComponent();
				Flame->AttachToComponent(HeldMesh, FAttachmentTransformRules::KeepRelativeTransform);
				Flame->SetRelativeLocation(FVector(Box.GetCenter().X, Box.GetCenter().Y, Box.Max.Z));
				Flame->SetRelativeScale3D(FVector(0.2f));
				Flame->Activate(true);
				SlotExtras.Add(Flame);
			}
		}
	}
}

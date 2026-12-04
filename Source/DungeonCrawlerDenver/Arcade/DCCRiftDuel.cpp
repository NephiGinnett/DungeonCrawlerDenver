#include "Arcade/DCCRiftDuel.h"

#include "Arcade/DCCRiftLane.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCAllyCharacters.h"
#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCEnemyCharacter.h"
#include "Characters/DCCEnemyCharacter_Unified.h"
#include "Characters/DCCRivalLook.h"
#include "Engine/DataTable.h"
#include "EngineUtils.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Items/DCCLootBoxTypes.h"
#include "Net/UnrealNetwork.h"
#include "Progression/DCCPopulationSubsystem.h"
#include "Session/DCCIntegrity.h"
#include "Session/DCCSaveSystem.h"
#include "Stats/DCCStatsComponent.h"

namespace
{
	const TCHAR* BotKey = TEXT("#bot");
	const TCHAR* TeamName(int32 Team) { return Team == 0 ? TEXT("RED") : TEXT("BLUE"); }
	FLinearColor TeamColour(int32 Team) { return Team == 0 ? FLinearColor(1.0f, 0.25f, 0.2f) : FLinearColor(0.25f, 0.5f, 1.0f); }

	// What the lane pays (Docs/floor-02-rift.md 3a). XP is a share of the level you are on, so a level comes every few
	// minions however high the curve climbs.
	constexpr int32 PointsLastHit = 20;
	constexpr int32 PointsNearby = 8;      // a minion that died next to you to something that does not report its hits (spells)
	constexpr int32 PointsTower = 150;
	constexpr int32 PointsFirstGame = 300; // enough for one loaner straight away: the point is to show them off
	constexpr int32 PointsLaterGame = 100;
	constexpr float XpMinion = 0.12f;
	constexpr float XpTower = 0.5f;
	constexpr float XpShareRange = 1400.0f;
	constexpr float FountainRange = 800.0f;

	int32 PriceFor(EDCCLootBoxTier Tier)
	{
		switch (Tier)
		{
		case EDCCLootBoxTier::Platinum:  return 300;
		case EDCCLootBoxTier::Legendary: return 550;
		case EDCCLootBoxTier::Celestial: return 900;
		default:                         return 250;
		}
	}

	const TCHAR* SlotName(EDCCEquipmentSlot Slot)
	{
		switch (Slot)
		{
		case EDCCEquipmentSlot::MainHand: return TEXT("weapon");
		case EDCCEquipmentSlot::OffHand:  return TEXT("off hand");
		case EDCCEquipmentSlot::Head:     return TEXT("head");
		case EDCCEquipmentSlot::Body:     return TEXT("body");
		default:                          return TEXT("trinket");
		}
	}

	const TCHAR* TierName(EDCCLootBoxTier Tier)
	{
		switch (Tier)
		{
		case EDCCLootBoxTier::Platinum:  return TEXT("Platinum");
		case EDCCLootBoxTier::Legendary: return TEXT("Legendary");
		case EDCCLootBoxTier::Celestial: return TEXT("Celestial");
		default:                         return TEXT("");
		}
	}
}

ADCCRiftDuel::ADCCRiftDuel()
{
	Wins = { 0, 0 };
	Points = { 0, 0 };
}

void ADCCRiftDuel::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCRiftDuel, Wins);
	DOREPLIFETIME(ADCCRiftDuel, Points);
	DOREPLIFETIME(ADCCRiftDuel, Stock);
	DOREPLIFETIME(ADCCRiftDuel, Prices);
	DOREPLIFETIME(ADCCRiftDuel, RedLoans);
	DOREPLIFETIME(ADCCRiftDuel, BlueLoans);
	DOREPLIFETIME(ADCCRiftDuel, GameNumber);
	DOREPLIFETIME(ADCCRiftDuel, bDuelOver);
}

void ADCCRiftDuel::EndPlay(const EEndPlayReason::Type Reason)
{
	if (DamageHandle.IsValid())
	{
		ADCCCharacterBase::OnAnyDamageLanded.Remove(DamageHandle);
		DamageHandle.Reset();
	}
	// Leaving mid-duel: nobody keeps their round self. Their saves were held, so the next level loads them as they were.
	Super::EndPlay(Reason);
}

ADCCArcadeArena::FSky ADCCRiftDuel::GetSky() const
{
	FSky Sky;
	Sky.SunPitch = -50.0f;
	Sky.SunIntensity = 7.0f;
	Sky.SunColour = FLinearColor(1.0f, 0.95f, 0.85f);
	Sky.FogColour = FLinearColor(0.45f, 0.6f, 0.55f);
	Sky.FogDensity = 0.006f;
	return Sky;
}

// The lane runs along X through the arena's origin: red's base at -3600, blue's at +3600 (ADCCRiftLane's own numbers).
FVector ADCCRiftDuel::KioskAt(int32 Team) const
{
	return GetActorLocation() + FVector(Team == 0 ? -3350.0f : 3350.0f, -560.0f, 0.0f);
}

bool ADCCRiftDuel::NearKiosk(const ADCCCharacterBase* Who) const
{
	return Who && !bDuelOver && (Who->TeamId == 0 || Who->TeamId == 1) && FVector::Dist2D(Who->GetActorLocation(), KioskAt(Who->TeamId)) < KioskReach;
}

bool ADCCRiftDuel::IsLoaned(int32 Team, FName Id) const
{
	return (Team == 0 ? RedLoans : BlueLoans).Contains(Id);
}

void ADCCRiftDuel::GetStartTransforms(TArray<FTransform>& Out) const
{
	const FVector O = GetActorLocation();
	Out.Add(FTransform(FRotator(0, 0, 0), O + FVector(-3150.0f, -300.0f, 130.0f)));
	Out.Add(FTransform(FRotator(0, 180, 0), O + FVector(3150.0f, -300.0f, 130.0f)));
	for (int32 i = 0; i < 8; ++i)
	{
		Out.Add(FTransform(FRotator(0, -90, 0), O + FVector((i - 3.5f) * 220.0f, 1350.0f, 330.0f)));
	}
}

void ADCCRiftDuel::BuildLocal()
{
	const FVector O = GetActorLocation();
	// Grass either side of the lane (the lane's own floor replicates from the server), and the stand people watch from.
	const FLinearColor Grass(0.12f, 0.24f, 0.1f), Stone(0.32f, 0.3f, 0.28f);
	Block(O + FVector(0, -1900.0f, -40.0f), FVector(9200.0f, 2200.0f, 40.0f), Grass);
	Block(O + FVector(0, 1900.0f, -40.0f), FVector(9200.0f, 2200.0f, 40.0f), Grass);
	Block(O + FVector(0, 1350.0f, 230.0f), FVector(2600.0f, 500.0f, 40.0f), Stone);
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		Block(O + FVector(Side * 1250.0f, 1350.0f, 105.0f), FVector(80.0f, 480.0f, 250.0f), Stone);
	}
	// Bushes along both edges, the river across the middle (paint only; you can walk through it).
	for (int32 i = 0; i < 12; ++i)
	{
		const float X = -3300.0f + i * 600.0f;
		Shape(TEXT("Sphere"), O + FVector(X, -950.0f - (i % 3) * 120.0f, 40.0f), FVector(320.0f, 260.0f, 160.0f), FLinearColor(0.1f, 0.3f, 0.12f), FRotator(0, i * 30.0f, 0), false);
	}
	Block(O + FVector(0, 0, 2.0f), FVector(500.0f, 1600.0f, 4.0f), FLinearColor(0.1f, 0.3f, 0.45f), 0.0f, false);
	// Each base: a fountain disc that heals, and the loaner kiosk.
	for (int32 Team = 0; Team < 2; ++Team)
	{
		const FLinearColor C = TeamColour(Team);
		const float EndX = Team == 0 ? -3600.0f : 3600.0f;
		Shape(TEXT("Cylinder"), O + FVector(EndX, 0.0f, 4.0f), FVector(FountainRange * 2.0f, FountainRange * 2.0f, 6.0f), C * 0.35f, FRotator::ZeroRotator, false);
		Light(O + FVector(EndX, 0.0f, 400.0f), C, 9000.0f, 1400.0f);
		const FVector K = KioskAt(Team);
		// On the lane's -Y edge, facing in (+Y), so it is in view from where you start.
		Block(K + FVector(0, 0, 60.0f), FVector(260.0f, 160.0f, 120.0f), FLinearColor(0.15f, 0.14f, 0.16f));
		Block(K + FVector(0, -60.0f, 220.0f), FVector(260.0f, 30.0f, 200.0f), C * 0.5f);
		Shape(TEXT("Sphere"), K + FVector(0, 0, 360.0f), FVector(70.0f), FLinearColor(1.0f, 0.85f, 0.4f), FRotator::ZeroRotator, false);
		Light(K + FVector(0, 150.0f, 300.0f), FLinearColor(1.0f, 0.85f, 0.5f), 4000.0f, 700.0f);
		Sign(K + FVector(0, 100.0f, 330.0f), 90.0f, TEXT("LOANER KIOSK"), FColor(255, 220, 140), 34.0f);
		Sign(K + FVector(0, 100.0f, 285.0f), 90.0f, TEXT("Lane points buy it. The lane takes it back."), FColor(230, 220, 200), 16.0f);
	}
	// The signs over the lane, with the credit where everyone sees it.
	Sign(O + FVector(0, 1590.0f, 620.0f), -90.0f, TEXT("THE RIFT  -  LANE DUEL"), FColor(255, 210, 120), 70.0f);
	Sign(O + FVector(0, 1590.0f, 545.0f), -90.0f, TEXT("A love letter to Summoner's Rift (League of Legends). Best of three."), FColor(220, 220, 235), 22.0f);
	Sign(O + FVector(0, 1590.0f, 505.0f), -90.0f, TEXT("Win a game: kill your opponent, or take their first tower."), FColor(220, 220, 235), 20.0f);
	Light(O + FVector(0, 0, 1200.0f), FLinearColor(1.0f, 0.95f, 0.85f), 20000.0f, 5000.0f);
}

void ADCCRiftDuel::ServerBegin()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	Title = TEXT("THE RIFT: LANE DUEL");
	StatusLines = { TEXT("Waiting for the champions...") };
	Lane = ADCCRiftLane::Create(World, GetActorLocation(), 18.0f);
	if (Lane.IsValid())
	{
		Lane->bRunning = false; // the first game starts it
	}
	Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/DCC/Equipment/DT_DCCEquipment.DT_DCCEquipment"));
	BuildStock();
	DamageHandle = ADCCCharacterBase::OnAnyDamageLanded.AddUObject(this, &ADCCRiftDuel::OnDamageLanded);
	PhaseEndsAt = ServerTime() + 3.0;
	AddNews(TEXT("The Rift is open. Two crawlers, one lane, and an Emperor who has seen better."));
	UE_LOG(LogTemp, Log, TEXT("[DCC RiftDuel] open, %d loaners in stock"), Stock.Num());
}

void ADCCRiftDuel::BuildStock()
{
	Stock.Reset();
	Prices.Reset();
	if (!Table)
	{
		UE_LOG(LogTemp, Warning, TEXT("[DCC RiftDuel] no equipment table, the kiosk is empty"));
		return;
	}
	// The epic tier, a few of each slot. A fresh pick every duel, so the kiosk is worth a look each time.
	TMap<EDCCEquipmentSlot, TArray<TPair<FName, const FDCCEquipmentDef*>>> BySlot;
	Table->ForeachRow<FDCCEquipmentDef>(TEXT("RiftStock"), [&BySlot](const FName& Id, const FDCCEquipmentDef& Def)
	{
		const bool bEpic = Def.Rarity == EDCCLootBoxTier::Platinum || Def.Rarity == EDCCLootBoxTier::Legendary || Def.Rarity == EDCCLootBoxTier::Celestial;
		if (bEpic && !Def.bIsCursed && Id != TEXT("UndisputedTitleBelt"))
		{
			BySlot.FindOrAdd(Def.Slot).Add({ Id, &Def });
		}
	});
	FRandomStream Pick(FMath::Rand());
	const TPair<EDCCEquipmentSlot, int32> Wanted[] = { { EDCCEquipmentSlot::MainHand, 3 }, { EDCCEquipmentSlot::OffHand, 1 }, { EDCCEquipmentSlot::Head, 1 },
		{ EDCCEquipmentSlot::Body, 1 }, { EDCCEquipmentSlot::Trinket, 2 } };
	bool bCelestial = false;
	for (const TPair<EDCCEquipmentSlot, int32>& W : Wanted)
	{
		TArray<TPair<FName, const FDCCEquipmentDef*>>* Rows = BySlot.Find(W.Key);
		for (int32 n = 0; Rows && n < W.Value && Rows->Num() > 0; ++n)
		{
			// At most one Celestial piece in the window.
			int32 Tries = 0, i = 0;
			do { i = Pick.RandRange(0, Rows->Num() - 1); } while (bCelestial && (*Rows)[i].Value->Rarity == EDCCLootBoxTier::Celestial && ++Tries < 10);
			const TPair<FName, const FDCCEquipmentDef*> Row = (*Rows)[i];
			Rows->RemoveAt(i);
			bCelestial |= Row.Value->Rarity == EDCCLootBoxTier::Celestial;
			Stock.Add(Row.Key);
			Prices.Add(PriceFor(Row.Value->Rarity));
		}
	}
}

bool ADCCRiftDuel::DescribeStock(int32 Index, FString& OutName, FString& OutLine) const
{
	if (!Stock.IsValidIndex(Index))
	{
		return false;
	}
	const UDataTable* T = Table ? Table.Get() : LoadObject<UDataTable>(nullptr, TEXT("/Game/DCC/Equipment/DT_DCCEquipment.DT_DCCEquipment"));
	const FDCCEquipmentDef* Def = T ? T->FindRow<FDCCEquipmentDef>(Stock[Index], TEXT("RiftStock")) : nullptr;
	if (!Def)
	{
		OutName = Stock[Index].ToString();
		OutLine = FString();
		return true;
	}
	OutName = Def->DisplayName.ToString();
	OutLine = FString::Printf(TEXT("%s %s"), TierName(Def->Rarity), SlotName(Def->Slot));
	if (Def->WeaponDamageDie > 0)
	{
		OutLine += FString::Printf(TEXT(", d%d"), Def->WeaponDamageDie);
	}
	const int32 Bonus = Def->BonusStrength + Def->BonusIntelligence + Def->BonusConstitution + Def->BonusDexterity + Def->BonusCharisma;
	if (Bonus > 0)
	{
		OutLine += FString::Printf(TEXT(", +%d stats"), Bonus);
	}
	if (Def->EvadeBonus > 0)
	{
		OutLine += FString::Printf(TEXT(", +%d Evade"), Def->EvadeBonus);
	}
	return true;
}

// ---- the round self -----------------------------------------------------------------------------------------------------

void ADCCRiftDuel::EnterRound(ADCCCharacterBase* Pawn, const FString& Key, bool bBot)
{
	if (!Pawn || !Pawn->Stats || Key.IsEmpty())
	{
		return;
	}
	FRoundCrawler* R = Round.Find(Key);
	if (!R)
	{
		// First time this round: set the real self aside, and start them at level 1 on their class's base scores.
		FRoundCrawler New;
		New.bBot = bBot;
		New.RealLevel = Pawn->Stats->Level;
		New.RealXP = Pawn->Stats->ExperiencePoints;
		New.RealSpent = Pawn->Stats->StatPointsSpent;
		New.RealScores = Pawn->Stats->AbilityScores;
		New.RealGear = Pawn->Equipment ? Pawn->Equipment->Equipped : TArray<FDCCEquippedItem>();
		New.Level = 1;
		New.XP = 0;
		New.Spent = 0;
		New.Scores = Pawn->Stats->AbilityScores;
		if (!bBot)
		{
			// A player's base scores are their class's defaults (nobody has per-crawler starting scores); the points they
			// spent levelling come back to them as they level here.
			const ADCCCharacterBase* Defaults = Pawn->GetClass()->GetDefaultObject<ADCCCharacterBase>();
			if (Defaults && Defaults->Stats)
			{
				New.Scores = Defaults->Stats->AbilityScores;
			}
		}
		New.Gear = New.RealGear;
		R = &Round.Add(Key, New);
		UE_LOG(LogTemp, Log, TEXT("[DCC RiftDuel] %s enters the round (really level %d), now level 1"), *Key, New.RealLevel);
	}
	if (R->Pawn.Get() != Pawn)
	{
		R->Pawn = Pawn;
		Pawn->bSaveHeld = true;
		ApplyRoundSelf(Pawn, *R);
	}
}

void ADCCRiftDuel::ApplyRoundSelf(ADCCCharacterBase* Pawn, const FRoundCrawler& R) const
{
	UDCCStatsComponent* S = Pawn ? Pawn->Stats.Get() : nullptr; // TObjectPtr
	if (!S)
	{
		return;
	}
	S->Level = R.Level;
	S->ExperiencePoints = R.XP;
	S->StatPointsSpent = R.Spent;
	S->AbilityScores = R.Scores;
	if (Pawn->Equipment)
	{
		Pawn->Equipment->Equipped = R.Gear;
		Pawn->Equipment->RefreshAttachments();
	}
	S->RecalculateEnhancedScores(/*bRefillToFull=*/true);
	S->RefreshDerivedStats(/*bRefillToFull=*/true);
}

void ADCCRiftDuel::CaptureRoundSelf()
{
	for (TPair<FString, FRoundCrawler>& Pair : Round)
	{
		FRoundCrawler& R = Pair.Value;
		const ADCCCharacterBase* Pawn = R.Pawn.Get();
		if (!Pawn || !Pawn->Stats || !Pawn->IsAlive())
		{
			continue;
		}
		R.Level = Pawn->Stats->Level;
		R.XP = Pawn->Stats->ExperiencePoints;
		R.Spent = Pawn->Stats->StatPointsSpent;
		R.Scores = Pawn->Stats->AbilityScores;
		if (Pawn->Equipment)
		{
			R.Gear = Pawn->Equipment->Equipped;
		}
	}
}

void ADCCRiftDuel::RestoreEveryone()
{
	for (TPair<FString, FRoundCrawler>& Pair : Round)
	{
		FRoundCrawler& R = Pair.Value;
		ADCCCharacterBase* Pawn = R.Pawn.Get();
		if (!Pawn || R.bBot || !Pawn->Stats)
		{
			continue;
		}
		UDCCStatsComponent* S = Pawn->Stats;
		S->Level = R.RealLevel;
		S->ExperiencePoints = R.RealXP;
		S->StatPointsSpent = R.RealSpent;
		S->AbilityScores = R.RealScores;
		if (Pawn->Equipment)
		{
			Pawn->Equipment->Equipped = R.RealGear;
			Pawn->Equipment->RefreshAttachments();
		}
		S->RecalculateEnhancedScores(true);
		S->RefreshDerivedStats(true);
		Pawn->bSaveHeld = false;
		if (Pawn->Wallet)
		{
			Pawn->Wallet->Tell(FString::Printf(TEXT("Rental period expired. The loaners go back to the kiosk. You are level %d again. You were always level %d. The Rift was a dream."),
				R.RealLevel, R.RealLevel));
		}
		UE_LOG(LogTemp, Log, TEXT("[DCC RiftDuel] %s restored to level %d"), *Pair.Key, R.RealLevel);
	}
}

// ---- who is playing -----------------------------------------------------------------------------------------------------

ADCCCharacterBase* ADCCRiftDuel::ChampionPawn(int32 Team) const
{
	if (Team < 0 || Team > 1 || Champion[Team].IsEmpty())
	{
		return nullptr;
	}
	const FRoundCrawler* R = Round.Find(Champion[Team]);
	return R ? R->Pawn.Get() : nullptr;
}

void ADCCRiftDuel::TrackPlayers()
{
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	for (APlayerController* PC : Players)
	{
		ADCCCharacterBase* Pawn = Cast<ADCCCharacterBase>(PC->GetPawn());
		const FString Key = DCCSave::SaveKeyFor(Pawn);
		// Wait for the save to load: the real self is what gets set aside, and a load after we start would undo the round.
		if (!Pawn || Key.IsEmpty() || bDuelOver || !Pawn->bSaveLoaded)
		{
			continue;
		}
		// The first two players are the champions; anyone after watches from the stand (no team, so nothing in the lane
		// touches them). Everyone in the round plays at round levels.
		if (Champion[0].IsEmpty())
		{
			Champion[0] = Key;
		}
		else if (Champion[1].IsEmpty() && Champion[0] != Key)
		{
			Champion[1] = Key;
		}
		Pawn->TeamId = Champion[0] == Key ? 0 : Champion[1] == Key ? 1 : -1;
		EnterRound(Pawn, Key, false);
	}
}

ADCCEnemyCharacter* ADCCRiftDuel::SpawnBot()
{
	UWorld* World = GetWorld();
	if (!World || !Lane.IsValid())
	{
		return nullptr;
	}
	if (BotCode == 0)
	{
		// Drafted from Floor 1's survivors (the newest one), as the design says; a fresh crawler if nobody has been through it.
		int32 Seed = FMath::RandRange(1000, 99999), ClassIndex = DCCRivalLook::ClassForRole(0, Seed);
		if (const UGameInstance* GI = World->GetGameInstance())
		{
			if (const UDCCPopulationSubsystem* Pop = GI->GetSubsystem<UDCCPopulationSubsystem>(); Pop && Pop->GetRivalSurvivors().Num() > 0)
			{
				DCCRivalLook::Unpack(Pop->GetRivalSurvivors().Last(), Seed, ClassIndex);
			}
		}
		BotCode = DCCRivalLook::Pack(Seed, ClassIndex);
		BotName = DCCRivalLook::NameFor(Seed);
	}
	int32 Seed = 0, ClassIndex = 0;
	DCCRivalLook::Unpack(BotCode, Seed, ClassIndex);
	const FTransform Where = Lane->StartFor(1, 2);
	ADCCEnemyCharacter* Bot = World->SpawnActorDeferred<ADCCEnemyCharacter>(ADCCAlly_OfficeAirplane::StaticClass(), Where, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Bot)
	{
		return nullptr;
	}
	Bot->bIsAlly = false;
	Bot->TeamId = 1;
	Bot->bSiegeMarch = true; // the duel drives it; its own AI idles
	Bot->bSiegeFight = false;
	Bot->AggroRadius = 0.0f;
	Bot->CorpseLifeSpan = 3.0f;
	Bot->DisplayName = FText::FromString(FString::Printf(TEXT("%s\nDrafted from Floor 1"), *BotName));
	Bot->FinishSpawning(Where);
	Bot->SetRivalLook(Seed, ClassIndex);
	if (Bot->Stats)
	{
		Bot->Stats->SetIsPlayerCharacter(true); // the same toughness a player gets, so the duel is even
	}
	if (UCharacterMovementComponent* Move = Bot->GetCharacterMovement())
	{
		Move->SetMovementMode(MOVE_Walking);
		Move->MaxWalkSpeed = 520.0f;
	}
	Lane->AddChampion(Bot);
	Champion[1] = BotKey;
	EnterRound(Bot, BotKey, true);
	UE_LOG(LogTemp, Log, TEXT("[DCC RiftDuel] bot %s (code %d) takes blue"), *BotName, BotCode);
	return Bot;
}

// ---- the games ----------------------------------------------------------------------------------------------------------

void ADCCRiftDuel::SeatChampion(int32 Team)
{
	ADCCCharacterBase* Pawn = ChampionPawn(Team);
	if (!Pawn || !Lane.IsValid())
	{
		return;
	}
	if (Pawn->IsDowned())
	{
		Pawn->ReviveQuietly(1.0f);
	}
	const FTransform At = Lane->StartFor(Team, 0); // beside the tower (Y -300), not behind it, so the camera sees the lane
	Pawn->TeleportTo(At.GetLocation(), At.GetRotation().Rotator(), false, true);
	if (AController* C = Pawn->GetController())
	{
		C->SetControlRotation(At.GetRotation().Rotator());
	}
	if (UCharacterMovementComponent* Move = Pawn->GetCharacterMovement())
	{
		Move->StopMovementImmediately();
	}
	if (Pawn->Stats)
	{
		Pawn->Stats->CurrentHitPoints = Pawn->Stats->MaxHitPoints;
		Pawn->Stats->CurrentManaPoints = Pawn->Stats->MaxManaPoints;
	}
	Pawn->TeamId = Team;
}

void ADCCRiftDuel::StartGame()
{
	if (!Lane.IsValid())
	{
		return;
	}
	++GameNumber;
	Lane->ResetLane(6.0f);
	Lane->bRunning = true;
	LastHits.Reset();
	Credited.Reset();
	for (int32 Team = 0; Team < 2; ++Team)
	{
		SeatChampion(Team);
		Points[Team] += GameNumber == 1 ? PointsFirstGame : PointsLaterGame;
		GamePoints[Team] = 0;
	}
	bBotRetreating = false;
	Phase = EPhase::Live;
	GameStartedAt = ServerTime();
	TellAll(FString::Printf(TEXT("GAME %d. Kill your opponent or take their first tower. Minions in 6 seconds."), GameNumber));
	UE_LOG(LogTemp, Log, TEXT("[DCC RiftDuel] game %d starts, points red %d blue %d"), GameNumber, Points[0], Points[1]);
}

void ADCCRiftDuel::EndGame(int32 Winner, const FString& Reason)
{
	if (Phase != EPhase::Live)
	{
		return;
	}
	Wins[Winner] += 1;
	if (Lane.IsValid())
	{
		Lane->bRunning = false;
	}
	const ADCCCharacterBase* WinnerPawn = ChampionPawn(Winner);
	const FString WinnerName = WinnerPawn ? WinnerPawn->DisplayName.ToString().Replace(TEXT("\n"), TEXT(" ")) : FString(TeamName(Winner));
	// The Emperor watches every game from his box, and passes judgement on the winner. Flavour for now (Docs/floor-02-rift.md).
	const bool bUp = FMath::FRand() < 0.7f;
	TellAll(FString::Printf(TEXT("%s takes game %d: %s.  %s %d - %d %s"), *WinnerName, GameNumber, *Reason, TeamName(0), Wins[0], Wins[1], TeamName(1)));
	TellAll(bUp ? TEXT("From his box above the Rift, the Emperor turns his thumb UP. The crowd loses its mind.")
		: TEXT("From his box above the Rift, the Emperor turns his thumb DOWN. He expected more. The crowd boos the winner anyway."));
	UE_LOG(LogTemp, Log, TEXT("[DCC RiftDuel] game %d to %s (%s), %d-%d, thumb %s"), GameNumber, TeamName(Winner), *Reason, Wins[0], Wins[1], bUp ? TEXT("up") : TEXT("down"));
	Phase = EPhase::Between;
	PhaseEndsAt = ServerTime() + 6.0;
}

void ADCCRiftDuel::FinishDuel()
{
	Phase = EPhase::Done;
	bDuelOver = true;
	const int32 Winner = Wins[0] >= WinsNeeded ? 0 : 1;
	CaptureRoundSelf();
	for (int32 Team = 0; Team < 2; ++Team)
	{
		ADCCCharacterBase* Pawn = ChampionPawn(Team);
		if (Pawn && Pawn->IsPlayerControlled())
		{
			UDCCWalletComponent::AwardTickets(Pawn->GetPlayerState(), Team == Winner ? 150 : 50, Team == Winner ? TEXT("won the lane duel") : TEXT("lost the lane duel, with dignity"));
		}
	}
	RestoreEveryone();
	RedLoans.Reset();
	BlueLoans.Reset();
	const ADCCCharacterBase* WinnerPawn = ChampionPawn(Winner);
	const FString Name = WinnerPawn ? WinnerPawn->DisplayName.ToString().Replace(TEXT("\n"), TEXT(" ")) : FString(TeamName(Winner));
	TellAll(FString::Printf(TEXT("%s wins the lane, %d - %d. One point for %s."), *Name, Wins[Winner], Wins[1 - Winner], Winner == 0 ? TEXT("the party") : TEXT("the draft")));
	AddNews(FString::Printf(TEXT("RIFT: %s wins the lane duel %d-%d."), *Name, Wins[Winner], Wins[1 - Winner]));
	UE_LOG(LogTemp, Log, TEXT("[DCC RiftDuel] duel over, %s wins %d-%d"), TeamName(Winner), Wins[0], Wins[1]);
	ReturnToLobbyIn(20.0f);
}

void ADCCRiftDuel::ServerTick(float DeltaSeconds)
{
	const double Now = ServerTime();
	TrackPlayers();
	if (Phase == EPhase::Done)
	{
		return;
	}
	if (Now >= NextCaptureAt)
	{
		NextCaptureAt = Now + 1.0;
		CaptureRoundSelf();
	}
	// Blue with no second player: the drafted bot. Brought back for every game it lost by dying.
	if (Phase != EPhase::Waiting && (Champion[1].IsEmpty() || Champion[1] == BotKey) && !ChampionPawn(1))
	{
		SpawnBot();
	}

	switch (Phase)
	{
	case EPhase::Waiting:
		if (ChampionPawn(0) && Now >= PhaseEndsAt)
		{
			Phase = EPhase::Countdown;
			PhaseEndsAt = Now + 4.0;
			if (!ChampionPawn(1))
			{
				SpawnBot();
			}
			TellAll(TEXT("The Emperor takes his seat. Best of three. Shop at the kiosk by your base: lane points buy loaners."));
		}
		break;
	case EPhase::Countdown:
		if (Now >= PhaseEndsAt && ChampionPawn(0) && ChampionPawn(1))
		{
			StartGame();
		}
		break;
	case EPhase::Live:
	{
		CreditKills();
		TickFountains(DeltaSeconds);
		ADCCCharacterBase* Red = ChampionPawn(0);
		ADCCCharacterBase* Blue = ChampionPawn(1);
		if (ADCCEnemyCharacter* Bot = Cast<ADCCEnemyCharacter>(Blue); Bot && Champion[1] == BotKey && Bot->IsAlive())
		{
			DriveBot(Bot);
			BotShop(Bot);
		}
		// A dead pawn is a game lost; a missing one (a player respawning) is not decided here.
		if (Red && !Red->IsAlive())
		{
			EndGame(1, TEXT("first blood"));
		}
		else if (Blue && !Blue->IsAlive())
		{
			EndGame(0, TEXT("first blood"));
		}
		else if (Lane.IsValid() && Lane->TowersStanding(0) < 2)
		{
			EndGame(1, TEXT("first tower"));
		}
		else if (Lane.IsValid() && Lane->TowersStanding(1) < 2)
		{
			EndGame(0, TEXT("first tower"));
		}
		else if (Now - GameStartedAt > GameSeconds)
		{
			EndGame(GamePoints[1] > GamePoints[0] ? 1 : 0, TEXT("the most lane points when time ran out"));
		}
		break;
	}
	case EPhase::Between:
		if (Now >= PhaseEndsAt)
		{
			if (Wins[0] >= WinsNeeded || Wins[1] >= WinsNeeded)
			{
				FinishDuel();
			}
			else if (ChampionPawn(0) && ChampionPawn(1))
			{
				StartGame();
			}
		}
		break;
	default:
		break;
	}
	UpdateStatus();
}

void ADCCRiftDuel::UpdateStatus()
{
	TArray<FString> Lines;
	if (Phase == EPhase::Waiting || Phase == EPhase::Countdown)
	{
		Lines.Add(TEXT("Best of three. Kill your opponent or take their first tower."));
	}
	else
	{
		Lines.Add(FString::Printf(TEXT("Game %d   RED %d - %d BLUE"), FMath::Max(1, GameNumber), Wins[0], Wins[1]));
		if (Phase == EPhase::Live)
		{
			const int32 Left = FMath::Max(0, FMath::CeilToInt(GameSeconds - (ServerTime() - GameStartedAt)));
			Lines.Add(FString::Printf(TEXT("%d:%02d left   Lane points: red %d, blue %d"), Left / 60, Left % 60, Points[0], Points[1]));
		}
	}
	Lines.Add(TEXT("Everyone plays at round levels. Your real level comes back after."));
	StatusLines = Lines;
}

// ---- pay, levels, healing -----------------------------------------------------------------------------------------------

void ADCCRiftDuel::OnDamageLanded(ADCCCharacterBase* Dealer, ADCCCharacterBase* Target, int32 Amount)
{
	if (Dealer && Target && Target->GetWorld() == GetWorld())
	{
		LastHits.Add(Target, { Dealer, ServerTime() });
	}
}

void ADCCRiftDuel::GiveXp(ADCCCharacterBase* Who, float FractionOfLevel)
{
	if (Who && Who->Stats && Who->IsAlive())
	{
		Who->Stats->AddExperience(FMath::Max(1, FMath::CeilToInt(Who->Stats->ExperienceToNextLevel * FractionOfLevel)));
	}
}

void ADCCRiftDuel::CreditKills()
{
	const double Now = ServerTime();
	for (auto It = Credited.CreateIterator(); It; ++It)
	{
		if (!It->IsValid())
		{
			It.RemoveCurrent();
		}
	}
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
	{
		ADCCCharacterBase* Dead = *It;
		const bool bMinion = Dead->IsA<ADCCEnemy_RiftMinion>();
		const bool bTower = Dead->IsA<ADCCRiftTower>();
		if ((!bMinion && !bTower) || Dead->IsAlive() || Credited.Contains(Dead) || (Dead->TeamId != 0 && Dead->TeamId != 1))
		{
			continue;
		}
		Credited.Add(Dead);
		const int32 Team = 1 - Dead->TeamId;
		ADCCCharacterBase* Mine = ChampionPawn(Team);
		if (!Mine || !Mine->IsAlive())
		{
			continue;
		}
		const float D = FVector::Dist2D(Mine->GetActorLocation(), Dead->GetActorLocation());
		if (bTower)
		{
			Points[Team] += PointsTower;
			GamePoints[Team] += PointsTower;
			GiveXp(Mine, XpTower);
			continue;
		}
		const FLastHit* Hit = LastHits.Find(Dead);
		const bool bLastHit = Hit && Hit->Dealer.Get() == Mine && Now - Hit->At < 1.5;
		const int32 Pay = bLastHit ? PointsLastHit : D < 700.0f ? PointsNearby : 0;
		Points[Team] += Pay;
		GamePoints[Team] += Pay;
		if (D < XpShareRange)
		{
			GiveXp(Mine, XpMinion);
		}
	}
	for (auto It = LastHits.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || Now - It.Value().At > 10.0)
		{
			It.RemoveCurrent();
		}
	}
}

void ADCCRiftDuel::TickFountains(float DeltaSeconds)
{
	if (!Lane.IsValid())
	{
		return;
	}
	for (int32 Team = 0; Team < 2; ++Team)
	{
		ADCCCharacterBase* Pawn = ChampionPawn(Team);
		if (!Pawn || !Pawn->IsAlive() || !Pawn->Stats || FVector::Dist2D(Pawn->GetActorLocation(), Lane->EndPoint(Team)) > FountainRange)
		{
			continue;
		}
		// Whole points only, carried between ticks, so a slow rate still adds up.
		static TMap<TWeakObjectPtr<ADCCCharacterBase>, float> Carry;
		float& Bank = Carry.FindOrAdd(Pawn);
		Bank += Pawn->Stats->MaxHitPoints * 0.08f * DeltaSeconds;
		if (Bank >= 1.0f && Pawn->Stats->CurrentHitPoints < Pawn->Stats->MaxHitPoints)
		{
			const int32 Whole = FMath::FloorToInt(Bank);
			Bank -= Whole;
			Pawn->Stats->Heal(Whole);
		}
		Pawn->Stats->RestoreMana(FMath::Max(1, FMath::RoundToInt(Pawn->Stats->MaxManaPoints * 0.1f * DeltaSeconds)));
	}
}

// ---- the kiosk ----------------------------------------------------------------------------------------------------------

bool ADCCRiftDuel::EquipLoan(ADCCCharacterBase* Who, FName Id)
{
	const FDCCEquipmentDef* Def = Table ? Table->FindRow<FDCCEquipmentDef>(Id, TEXT("RiftLoan")) : nullptr;
	if (!Who || !Who->Equipment || !Def)
	{
		return false;
	}
	// Straight onto the body: what was in that slot stays set aside (the round copy keeps it), never dropped in the bag.
	TArray<FDCCEquippedItem>& Worn = Who->Equipment->Equipped;
	Worn.RemoveAll([Def](const FDCCEquippedItem& E) { return E.Slot == Def->Slot; });
	FDCCEquippedItem Entry;
	Entry.Slot = Def->Slot;
	Entry.ItemId = Id;
	Worn.Add(Entry);
	Who->Equipment->RefreshAttachments();
	if (Who->Stats)
	{
		Who->Stats->RecalculateEnhancedScores(false);
	}
	return true;
}

void ADCCRiftDuel::Buy(ADCCCharacterBase* Who, int32 Index)
{
	if (!Who || !HasAuthority() || bDuelOver || !DCCIntegrity::Allow(Who, TEXT("rift kiosk"), 2.0f, 4.0f))
	{
		return;
	}
	const int32 Team = Who->TeamId;
	if ((Team != 0 && Team != 1) || !Stock.IsValidIndex(Index) || !Prices.IsValidIndex(Index))
	{
		return;
	}
	auto Say = [Who](const FString& Line) { if (Who->Wallet) { Who->Wallet->Tell(Line); } };
	if (!NearKiosk(Who))
	{
		Say(TEXT("The kiosk is back at your base."));
		return;
	}
	const FName Id = Stock[Index];
	if (IsLoaned(Team, Id))
	{
		Say(TEXT("You already have that one on loan."));
		return;
	}
	if (Points[Team] < Prices[Index])
	{
		Say(FString::Printf(TEXT("That is %d lane points. You have %d. Finish some minions."), Prices[Index], Points[Team]));
		return;
	}
	if (!EquipLoan(Who, Id))
	{
		return;
	}
	Points[Team] -= Prices[Index];
	(Team == 0 ? RedLoans : BlueLoans).Add(Id);
	FString Name, Line;
	DescribeStock(Index, Name, Line);
	Say(FString::Printf(TEXT("On loan: %s. Yours until the lane is over. Then it is the kiosk's again."), *Name));
	UE_LOG(LogTemp, Log, TEXT("[DCC RiftDuel] %s loans %s for %d (left %d)"), TeamName(Team), *Id.ToString(), Prices[Index], Points[Team]);
}

void ADCCRiftDuel::BotShop(ADCCCharacterBase* Bot)
{
	const double Now = ServerTime();
	if (Now < NextBotShopAt || !Lane.IsValid() || FVector::Dist2D(Bot->GetActorLocation(), Lane->EndPoint(1)) > FountainRange + 300.0f)
	{
		return;
	}
	NextBotShopAt = Now + 4.0;
	// The priciest thing it can afford and does not have.
	int32 Best = INDEX_NONE;
	for (int32 i = 0; i < Stock.Num(); ++i)
	{
		if (!IsLoaned(1, Stock[i]) && Prices[i] <= Points[1] && (Best == INDEX_NONE || Prices[i] > Prices[Best]))
		{
			Best = i;
		}
	}
	if (Best != INDEX_NONE && EquipLoan(Bot, Stock[Best]))
	{
		Points[1] -= Prices[Best];
		BlueLoans.Add(Stock[Best]);
		FString Name, Line;
		DescribeStock(Best, Name, Line);
		TellAll(FString::Printf(TEXT("%s rents the %s."), *BotName, *Name));
	}
}

// ---- the bot ------------------------------------------------------------------------------------------------------------

bool ADCCRiftDuel::UnderEnemyTower(int32 Team, const FVector& At) const
{
	if (!Lane.IsValid())
	{
		return false;
	}
	for (const TWeakObjectPtr<ADCCRiftTower>& W : Lane->GetTowers())
	{
		const ADCCRiftTower* Tower = W.Get();
		if (!Tower || !Tower->IsAlive() || Tower->TeamId == Team || FVector::Dist2D(At, Tower->GetActorLocation()) > ADCCRiftLane::TowerReach + 100.0f)
		{
			continue;
		}
		// Our own minions under it soak the shots: then it is safe to follow them in.
		bool bTanked = false;
		for (TActorIterator<ADCCEnemy_RiftMinion> It(GetWorld()); It && !bTanked; ++It)
		{
			bTanked = It->IsAlive() && It->TeamId == Team && FVector::Dist2D(It->GetActorLocation(), Tower->GetActorLocation()) < ADCCRiftLane::TowerReach - 150.0f;
		}
		if (!bTanked)
		{
			return true;
		}
	}
	return false;
}

void ADCCRiftDuel::DriveBot(ADCCEnemyCharacter* Bot)
{
	if (!Lane.IsValid() || !Bot->Stats || Bot->Stats->MaxHitPoints <= 0)
	{
		return;
	}
	const int32 Team = Bot->TeamId;
	const float Forward = Team == 0 ? 1.0f : -1.0f; // toward the enemy base
	const FVector Me = Bot->GetActorLocation();
	const float Health = float(Bot->Stats->CurrentHitPoints) / float(Bot->Stats->MaxHitPoints);
	auto MoveTo = [Bot, Me](const FVector& Goal, float Slack)
	{
		FVector To = Goal - Me;
		To.Z = 0.0f;
		if (To.Size() > Slack)
		{
			Bot->SetActorRotation(FRotator(0.0f, To.Rotation().Yaw, 0.0f));
			Bot->AddMovementInput(To.GetSafeNormal(), 1.0f);
		}
	};

	// Hurt: walk home to the fountain, and stay until mostly healed.
	if (Health < 0.3f)
	{
		bBotRetreating = true;
	}
	if (bBotRetreating)
	{
		if (Health > 0.85f)
		{
			bBotRetreating = false;
		}
		else
		{
			MoveTo(Lane->EndPoint(Team), 200.0f);
			return;
		}
	}

	// Pick a fight: the other champion when close and the trade looks good, otherwise the nearest enemy minion it can reach
	// without walking under an enemy tower alone.
	ADCCCharacterBase* Target = nullptr;
	ADCCCharacterBase* Foe = ChampionPawn(1 - Team);
	if (Foe && Foe->IsAlive() && Foe->Stats && Foe->Stats->MaxHitPoints > 0)
	{
		const float FoeHealth = float(Foe->Stats->CurrentHitPoints) / float(Foe->Stats->MaxHitPoints);
		if (FVector::Dist2D(Foe->GetActorLocation(), Me) < 650.0f && Health >= FoeHealth - 0.1f && !UnderEnemyTower(Team, Foe->GetActorLocation()))
		{
			Target = Foe;
		}
	}
	float FrontX = Lane->EndPoint(Team).X + Forward * 2300.0f; // in front of our outer tower
	bool bHaveMinions = false;
	if (!Target)
	{
		float Best = 900.0f;
		for (TActorIterator<ADCCEnemy_RiftMinion> It(GetWorld()); It; ++It)
		{
			if (!It->IsAlive())
			{
				continue;
			}
			if (It->TeamId == Team)
			{
				// Our wave's front edge, which the bot stays just behind.
				const float X = It->GetActorLocation().X;
				FrontX = bHaveMinions ? (Forward > 0.0f ? FMath::Max(FrontX, X) : FMath::Min(FrontX, X)) : X;
				bHaveMinions = true;
				continue;
			}
			const float D = FVector::Dist2D(It->GetActorLocation(), Me);
			if (D < Best && !UnderEnemyTower(Team, It->GetActorLocation()))
			{
				Best = D;
				Target = *It;
			}
		}
	}
	if (Target)
	{
		FVector To = Target->GetActorLocation() - Me;
		To.Z = 0.0f;
		Bot->SetActorRotation(FRotator(0.0f, To.Rotation().Yaw, 0.0f));
		if (!Bot->IsInAttackRange(Target))
		{
			Bot->AddMovementInput(To.GetSafeNormal(), 1.0f);
		}
		else if (Bot->IsAttackReady())
		{
			Bot->PerformAttack(Target);
		}
		return;
	}
	// Nothing to hit: hold just behind our own wave (or in front of our tower with no wave), never under theirs.
	FVector Hold(FrontX - Forward * (bHaveMinions ? 250.0f : 0.0f), Lane->GetLaneOrigin().Y + 150.0f, Me.Z);
	if (UnderEnemyTower(Team, Hold))
	{
		Hold.X = Me.X - Forward * 300.0f;
	}
	MoveTo(Hold, 120.0f);
}

void ADCCRiftDuel::TellAll(const FString& Line) const
{
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
	{
		if (It->IsPlayerControlled() && It->Wallet)
		{
			It->Wallet->Tell(Line);
		}
	}
}

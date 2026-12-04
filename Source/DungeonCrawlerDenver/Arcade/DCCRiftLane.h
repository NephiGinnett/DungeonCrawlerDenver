#pragma once

#include "CoreMinimal.h"
#include "Characters/DCCEnemyCharacter.h"
#include "GameFramework/Actor.h"
#include "DCCRiftLane.generated.h"

class ADCCEnemy_RiftMinion;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * One lane of the Rift (2026-11-30, Floor 2: Docs/floor-02-rift.md). Red minions walk from the red end, blue minions from
 * the blue end, a wave of each every WaveSeconds. They meet in the middle and fight; the side that wins walks on to the
 * other side's towers. Towers shoot. Everyone belongs to a TEAM (ADCCCharacterBase::TeamId, 0 red, 1 blue) and a team
 * is hostile to the other one and to nobody else.
 *
 * TARGETING, the same for a minion and a tower (Zoe's rule):
 *   1. an enemy minion in range, the nearest;
 *   2. otherwise an enemy PLAYER, but only one who hit one of OUR players within the last few seconds (provoked);
 *   3. (minions only) otherwise an enemy tower in range;
 *   4. otherwise carry on marching (a tower just waits).
 * A player who only hits minions is never chased. Hits are reported by ADCCCharacterBase::NoteDamageDealtTo.
 *
 * The manager moves and attacks its minions and towers itself (they idle on bSiegeMarch, the way tower defense's marchers
 * do), so none of the roaming AI runs on them. Server only; the floor, the minions and the towers replicate on their own.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCRiftFloor : public AActor
{
	GENERATED_BODY()

public:
	ADCCRiftFloor();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Full size in cm (X along the lane). Set before FinishSpawning; replicated. */
	UPROPERTY(ReplicatedUsing = OnRep_Size)
	FVector Size = FVector(8000.0f, 1600.0f, 40.0f);

	UFUNCTION()
	void OnRep_Size();

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Slab;
};

UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCRiftTower : public ADCCEnemyCharacter
{
	GENERATED_BODY()

public:
	ADCCRiftTower();
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void HandleDied(UDCCStatsComponent* InStats) override;
	virtual void OnTeamChanged() override;

	/** Where its shots come from (the top of the column). */
	FVector Muzzle() const { return GetActorLocation() + FVector(0, 0, 330.0f); }

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Column;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Crystal;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Paint;
	void Dress();
};

UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCRiftLane : public AActor
{
	GENERATED_BODY()

public:
	ADCCRiftLane();
	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;

	/** Builds a lane centred on Origin (the floor, four towers, the first wave) and returns it. Server. */
	static ADCCRiftLane* Create(UWorld* World, const FVector& Origin, float WaveSeconds = 18.0f);
	/** The running lane, if any. */
	static ADCCRiftLane* Active(const UWorld* World);

	/** Called when a character on one team damages one on the other. Only player-on-player hits provoke. */
	void NoteHit(ADCCCharacterBase* Attacker, ADCCCharacterBase* Victim);

	/** Where a team's players start: its end of the lane, facing the other. */
	FTransform StartFor(int32 Team, int32 Slot) const;
	/** Moves every player pawn onto its team's end, and puts them on that team. */
	void SeatPlayers(bool bMiddle = false);

	float WaveSeconds = 18.0f;
	int32 WaveSize = 4;
	float LaneLength = 7200.0f;
	int32 Wave = 0;

	/** How far a tower shoots. */
	static constexpr float TowerReach = 1100.0f;

	/** False holds the lane still: no waves, nobody moves or shoots (the duel, between games). */
	bool bRunning = true;

	/**
	 * Champions (2026-12-04, the lane duel): the players, plus any bot the duel registers here. Minions and towers treat a
	 * champion the way they treat a player (only when provoked), and ignore every other character.
	 */
	void AddChampion(ADCCCharacterBase* Who) { Champions.Add(Who); }
	bool IsChampion(const ADCCCharacterBase* Who) const;

	/** Server. Clears the lane for a new game: every minion and tower goes, both teams get fresh towers, the first wave
	 *  comes FirstWaveIn seconds from now. */
	void ResetLane(float FirstWaveIn = 5.0f);
	/** Towers still up on a team. */
	int32 TowersStanding(int32 Team) const;
	/** World position of a team's end of the lane (its base), at floor height. */
	FVector EndPoint(int32 Team) const { return LaneOrigin + FVector(EndX(Team), 0.0f, 0.0f); }
	FVector GetLaneOrigin() const { return LaneOrigin; }
	/** The towers, for the duel's bot (which keeps out of enemy tower range). */
	const TArray<TWeakObjectPtr<ADCCRiftTower>>& GetTowers() const { return Towers; }

private:
	TSet<TWeakObjectPtr<ADCCCharacterBase>> Champions;
	FVector LaneOrigin = FVector::ZeroVector;
	double NextWaveAt = 0.0;
	double NextThinkAt = 0.0;
	double NextReportAt = 0.0;
	struct FPending { int32 Team; double At; };
	TArray<FPending> Pending;
	TArray<TWeakObjectPtr<ADCCEnemy_RiftMinion>> Minions;
	TArray<TWeakObjectPtr<ADCCRiftTower>> Towers;
	struct FProvoke { int32 VictimTeam = -1; double At = 0.0; };
	TMap<TWeakObjectPtr<ADCCCharacterBase>, FProvoke> Provokes;

	float EndX(int32 Team) const { return Team == 0 ? -LaneLength * 0.5f : LaneLength * 0.5f; }
	void SpawnWave();
	void SpawnMinion(int32 Team);
	void SpawnTower(int32 Team, float FromEndFraction);
	bool IsProvoked(const ADCCCharacterBase* Player, int32 ByTeam) const;
	ADCCCharacterBase* PickTarget(const ADCCCharacterBase* Me, float Range, bool bMinion) const;
	void DriveMinion(ADCCEnemy_RiftMinion* Minion, double Now);
	void DriveTower(ADCCRiftTower* Tower, double Now);

	static TWeakObjectPtr<ADCCRiftLane> GActive;
};

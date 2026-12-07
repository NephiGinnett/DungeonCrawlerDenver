#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Characters/DCCEnemyCharacter_Corporate.h"
#include "DCCTraining.generated.h"

class ADCCArcadeLobby;
class ADCCCharacterBase;
class ADCCEnemyCharacter;
class ATextRenderActor;

/**
 * THE TRAINING GROUNDS (2026-12-06, Zoe: "players would benefit from a training ground ... so that people aren't just thrown
 * into combat / climbing / everything when there are such high stakes", and "there's gotta be a high score board").
 *
 * A hall built onto the Safe Room's south wall, through a doorway where the Chop Shop stood. Four stations:
 *   0 OBSTACLE RUN   a U-shaped lane: hurdles, a zigzag, stepping stones over a lava floor, vault walls. Fastest time.
 *   1 CLIMBING WALL  14 m to a bell. Fastest time.
 *   2 DUMMY LINE     the most damage in 20 seconds on the dummies (Stress Test's construct).
 *   3 SPARRING PIT   three waves of Unpaid Interns. Fastest clear. You cannot go down: at 1 HP the run ends.
 *   4 SHUTTLE RUN    to the far mat and back (round two, 2026-12-07). Fastest time: sprint and stamina.
 *   5 LONG JUMP      off the board into the sand. Longest jump.
 *
 * Round two (2026-12-07, Zoe's fix list #11/#14): the hall is 24 m longer, the obstacle run has stairs, a balance beam
 * and more vaults, the bell at the top of the climbing wall is rung with E (that finishes the climb), the pit has a
 * difficulty meter (E at the meter: EASY to NIGHTMARE), everything is more colourful, and finishing every station is the
 * Basic Training achievement.
 *
 * Nothing in the hall can hurt you except in the dummy line and the pit (ADCCArcadeLobby::IsHarmlessAt), so a fall from the
 * climbing wall is free. Each station's first finish ticks it off and pays half a level of XP; every later finish pays a
 * twentieth. Training XP stops at LevelCap (GiveTrainingXp): the levels are real, the grounds just cannot carry anyone past
 * it. 8 since 2026-12-06: the party was already level 6-10 when the grounds opened, so a cap of 5 paid nobody. Records live in the
 * arcade profile ("Training.Fastest*" / "Training.Best*", "Training.Done*"), and the board on the north wall shows the top
 * three on this host for each station.
 *
 * The World Dungeon door warns, never blocks: standing on it lists who is under LevelCap and has not finished the stations
 * (DoorWarning).
 *
 * Spawned by the Safe Room (ADCCArcadeLobby::ServerBegin, not the old voting Den). Builds its own hall on every machine from
 * the lobby's building blocks (a friend of ADCCArcadeArena, like the casino).
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCTrainingGrounds : public AActor
{
	GENERATED_BODY()

public:
	ADCCTrainingGrounds();

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static constexpr int32 StationCount = 6;
	/** Training XP stops here. */
	static constexpr int32 LevelCap = 8;
	/** Monsters the grounds spawn carry this tag: their kill XP goes through GiveTrainingXp. */
	static const FName TrainingTag;

	static ADCCTrainingGrounds* Get(const UWorld* World);

	// Geometry, relative to the lobby's origin (so the lobby can ask without the actor).
	/** The hall itself, floor to ceiling. */
	static bool InHall(const FVector& LobbyOrigin, const FVector& World);
	/** The dummy line and the pit: the only places in the Safe Room where damage is on. */
	static bool IsCombatZone(const FVector& LobbyOrigin, const FVector& World);
	/** The doorway cut in the Safe Room's south wall (X range, local). */
	static constexpr float DoorX = -2000.0f;
	static constexpr float DoorHalfWidth = 250.0f;
	static constexpr float DoorHeight = 500.0f;

	/** Server: XP for training, never past LevelCap. Returns what was given. Announces a level-up. */
	static int32 GiveTrainingXp(ADCCCharacterBase* Crawler, int32 Amount);
	/** Server: "CAUTION: level 8 suggested. Not trained yet: ..." for everyone in the Safe Room under LevelCap who has not
	 *  finished every station. Empty when nobody is. */
	static FString DoorWarning(UWorld* World);
	/** Has this player finished every station at least once? Server. */
	static bool HasFinishedAll(const FString& Key);

	/** The board, one column per station: "1  CJ  12.4 s\n2 ...". */
	UPROPERTY(Replicated)
	TArray<FString> BoardColumns;
	/** Under the board: who has finished every station. */
	UPROPERTY(Replicated)
	FString BoardFooter;
	/** Each station's live line: who is running and their clock. */
	UPROPERTY(Replicated)
	TArray<FString> LiveLines;

	/** The sparring pit's difficulty, 1 (EASY) to 5 (NIGHTMARE). Set at the meter by the pit. */
	UPROPERTY(Replicated)
	uint8 PitLevel = 2;
	static constexpr uint8 PitLevels = 5;
	static const TCHAR* PitLevelName(int32 Level);

	/** Counts up each time someone rings the bell on top of the climbing wall (every machine chimes). */
	UPROPERTY(ReplicatedUsing = OnRep_BellRings)
	uint8 BellRings = 0;
	UFUNCTION()
	void OnRep_BellRings();

	/** E in the hall: the bell, or the pit's meter. Asked on the pressing machine; Use runs on the server. */
	bool CanUse(const ADCCCharacterBase* Who) const;
	void Use(ADCCCharacterBase* Who);
	bool NearBell(const ADCCCharacterBase* Who) const;
	bool NearPitMeter(const ADCCCharacterBase* Who) const;

private:
	struct FRun
	{
		TWeakObjectPtr<ADCCCharacterBase> Who;
		FString Name;
		int32 Station = 0;
		/** World time it started; below 0 while armed on the start mat and not yet off it. */
		double Start = -1.0;
		bool bCheckpoint = false;
		bool bAssisted = false;
		int32 Score = 0;
		int32 Wave = 0;
		TArray<TWeakObjectPtr<ADCCEnemyCharacter>> Foes;
	};

	ADCCArcadeLobby* FindLobby() const;
	/** Every machine: the hall, the stations and the board. */
	void BuildHall(ADCCArcadeLobby* Lobby);
	void ServerTickRuns();
	void ClientTickSigns();
	void SpawnDummies();
	void KeepDummiesStanding();
	void SpawnWave(FRun& Run);
	void OnDamageLanded(ADCCCharacterBase* Dealer, ADCCCharacterBase* Target, int32 Amount);
	FRun* FindRun(const ADCCCharacterBase* Who, int32 Station);
	/** Ends a run: records, the checkmark, XP and the board. Value is seconds or damage. */
	void Finish(FRun& Run, float Value);
	void Cancel(FRun& Run, const FString& Why);
	void EndSpar(FRun& Run);
	void RefreshBoard();
	void Tell(ADCCCharacterBase* Who, const FString& Message) const;
	void RingBell(ADCCCharacterBase* Who);
	void TickLongJump();
	void PlayChime();
	/** The long jump, per crawler: when they were last on the board, and whether they are in the air off it. */
	struct FJump
	{
		double OnBoardAt = -100.0;
		float GroundX = 0.0f;
		bool bAirborne = false;
	};
	TMap<TWeakObjectPtr<ADCCCharacterBase>, FJump> Jumps;

	FVector Origin = FVector::ZeroVector;
	bool bBuilt = false;
	bool bServerReady = false;
	double NextServerTick = 0.0;
	double NextBoardAt = 0.0;
	TArray<FRun> Runs;
	/** When each player's last dummy round ended (a short breather before the next starts). */
	TMap<TWeakObjectPtr<ADCCCharacterBase>, double> DummyRestUntil;
	/** When each player was last told the pit is busy. */
	TMap<TWeakObjectPtr<ADCCCharacterBase>, double> ToldBusyAt;
	/** Seconds each player has stood on the pit's mat. */
	TMap<TWeakObjectPtr<ADCCCharacterBase>, float> PitMatTime;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ADCCEnemyCharacter>> Dummies;

	// Local: the text the client keeps current.
	TArray<TWeakObjectPtr<ATextRenderActor>> BoardTexts;
	TWeakObjectPtr<ATextRenderActor> FooterText;
	TArray<TWeakObjectPtr<ATextRenderActor>> LiveTexts;
	TArray<FString> BoardShown;
	FString FooterShown;
	TArray<FString> LiveShown;
	TArray<TWeakObjectPtr<AActor>> MeterLit;
	TWeakObjectPtr<ATextRenderActor> MeterText;
	uint8 MeterShown = 0;
	uint8 BellHeard = 0;
	bool bWasOnClimbMat = false;
	bool bGaveClimbing = false; // the mat, not the player, put Climbing in their hands
};

/** The sparring pit's intern: no purse (the pit is not a gold farm), tagged so its kill XP stops at LevelCap. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCTrainingIntern : public ADCCEnemyCharacter_Intern
{
	GENERATED_BODY()

public:
	ADCCTrainingIntern();
};

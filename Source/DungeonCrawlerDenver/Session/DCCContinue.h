#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "DCCContinue.generated.h"

/**
 * "Continue the crawl" (2026-11-30, Zoe: a door in the Safe Room "that puts you back out wherever you came from (that'll
 * need to be saved)"). Written by the host when the party goes to the Safe Room from a crawl, read when they take the
 * door back. It is a place and a clock, not a snapshot of the level: the floor is built again, and everyone is put
 * back where they stood, the round clock carries on from where it stopped, and rivals who had died stay dead.
 * One slot, on the host's machine: "Continue".
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API UDCCContinueSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 Version = 1;
	/** The game to go back to ("Mountain"). */
	UPROPERTY() FName GameId;
	/** Seconds the round had run. */
	UPROPERTY() double Elapsed = 0.0;
	/** Each player by save key, where they stood (local to the arena's origin) and which way they faced. */
	UPROPERTY() TArray<FString> Players;
	UPROPERTY() TArray<FVector> Spots;
	UPROPERTY() TArray<float> Yaws;
	/** Rival look codes who died on the floor so far. */
	UPROPERTY() TArray<int32> DeadRivals;
	UPROPERTY() FString SavedAt;
};

/** The Den's own memory: which workbenches have been built. One slot, on the host's machine. */
UCLASS()
class DUNGEONCRAWLERDENVER_API UDCCDenSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() uint8 BenchMask = 0;
};

namespace DCCDen
{
	uint8 LoadBenchMask();
	void SaveBenchMask(uint8 Mask);
}

namespace DCCContinue
{
	struct FState
	{
		FName GameId;
		double Elapsed = 0.0;
		TArray<FString> Players;
		TArray<FVector> Spots;
		TArray<float> Yaws;
		TArray<int32> DeadRivals;
		FString SavedAt;
		int32 IndexOf(const FString& Key) const { return Players.IndexOfByKey(Key); }
	};

	/** Host only. Writes where everyone stands. False if nothing was written. */
	bool Save(UWorld* World, FName GameId, const FVector& ArenaOrigin, double Elapsed);
	bool Exists();
	bool Load(FState& Out);
	void Clear();
}

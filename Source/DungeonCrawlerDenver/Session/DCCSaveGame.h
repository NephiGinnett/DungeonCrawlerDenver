#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/WorldSubsystem.h"
#include "DCCSaveGame.generated.h"

class ADCCCharacterBase;

/**
 * One crawler's progress, as saved on the host's machine
 * (Saved/SaveGames/DCC_<Crawler>.sav).
 *
 * Values maps "Component.Property" to that property's exported text, so the
 * save follows the components rather than a hand-written list of fields: a
 * field added to FDCCKnownSkill next month is saved without touching this.
 * Unknown keys are skipped on load and missing ones keep the pawn's default,
 * so old saves keep loading as the game grows. See Session/DCCSaveSystem.cpp
 * for exactly which properties are kept.
 */
/** Where a crawler stood at one moment of play (DCCCheatCheck). */
USTRUCT()
struct FDCCProgressSnap
{
	GENERATED_BODY()

	UPROPERTY()
	double PlaySeconds = 0.0;
	/** Every XP point ever earned: the levels' worth plus the bar. */
	UPROPERTY()
	int64 TotalXp = 0;
	/** Gold held, less gold other players handed over. */
	UPROPERTY()
	int64 NetGold = 0;
	/** Earned skill Ranks, all skills added up. */
	UPROPERTY()
	int32 Ranks = 0;
};

/**
 * What travels with a crawler's save besides their progress (2026-12-09: saves travel between PCs, and the cheat check).
 * Old saves have none of it and load with these defaults.
 */
USTRUCT()
struct FDCCCrawlerMeta
{
	GENERATED_BODY()

	/** Raised by every reset, audit, cheat reset and reinstate. A copy from a higher epoch always wins (DCCSave). */
	UPROPERTY()
	int32 Epoch = 0;

	/** Real seconds played as this crawler, on any PC, since this was added. Breaks ties between two copies. */
	UPROPERTY()
	double PlaySeconds = 0.0;

	/** Gold handed over by other players (trades, sales), so a big gift is not mistaken for cheating. */
	UPROPERTY()
	int64 GoldReceived = 0;

	/** Progress every ten minutes of play, the last two hours of it, for the cheat check's rates. */
	UPROPERTY()
	TArray<FDCCProgressSnap> Snaps;

	/** Zoe reinstated this crawler: the cheat check only writes to the log for them from now on. */
	UPROPERTY()
	bool bTrusted = false;

	/** The cheater mark: marked while Marks > Pardons. Every reset keeps it; only Zoe's reinstate pardons it. */
	UPROPERTY()
	int32 Marks = 0;
	UPROPERTY()
	int32 Pardons = 0;
	UPROPERTY()
	FString MarkReason;
	UPROPERTY()
	FString MarkedAt;
	UPROPERTY()
	FString MarkedBy;

	/** The account as it was the moment before the cheat reset (a whole crawler save, zlib), for Zoe's reinstate button. */
	UPROPERTY()
	TArray<uint8> Backup;
	UPROPERTY()
	int32 BackupSize = 0;
	/** One line for the DM panel: what the backup holds. */
	UPROPERTY()
	FString BackupSummary;
};

UCLASS()
class DUNGEONCRAWLERDENVER_API UDCCCrawlerSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 Version = 1;

	UPROPERTY()
	FName CrawlerId;

	UPROPERTY()
	FDateTime SavedAt;

	UPROPERTY()
	TMap<FString, FString> Values;

	UPROPERTY()
	FDCCCrawlerMeta Meta;
};

/**
 * Saves every crawler on a timer (every 60 s) and when the world shuts down.
 * Server only; does nothing on clients.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API UDCCSaveSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	FTimerHandle AutosaveTimer;
};

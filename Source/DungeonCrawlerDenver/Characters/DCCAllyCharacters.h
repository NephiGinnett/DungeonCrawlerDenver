#pragma once

#include "CoreMinimal.h"
#include "Characters/DCCEnemyCharacter.h"
#include "DCCAllyCharacters.generated.h"

// ---------------------------------------------------------------------------
// CJ, Scott, Kyle and Marcel's mesh/animation defaults, moved into C++.
//
// This exists because `ObjectTools.set_properties` cannot write Blueprint CDO
// properties - confirmed repeatedly this session - so `BP_DCCEnemy_HockeyWings`
// and friends could not be repointed to the shared skeleton and its animation
// set by automation. Reparenting each Blueprint to one of these (via
// `BlueprintTools.set_parent`) plus `ObjectTools.reset_properties` to clear the
// old baked-in mesh override lets the Blueprint inherit these defaults cleanly,
// which is a real, working path `set_properties` is not.
//
// DELIBERATELY NOT on the shared `ADCCEnemyCharacter` base. These clips are
// authored against `SK_DCCCrawler_Skeleton`; `ADCCEnemyCharacter` is also the
// parent of the Brute/Analyst/Courier mobs, which are still on the Mannequin
// skeleton (`SK_Mannequin`). Playing a crawler-skeleton clip on a Mannequin
// mesh is exactly the `SkeletonToCompactPose.IsValidIndex` ensure hit earlier
// this session - so each of these is its own class, one per crawler.
//
// The animation set is deliberately UNIFORM across all four - same walk, same
// run, same attack, same emote pool - because that was the explicit ask once
// the skeleton consolidation made it possible. It now lives in
// `DCCCrawlerAnimSet.h`, shared with the boss reskins on the same skeleton.
//
// SCOPE: animation and mesh ONLY. These classes deliberately do not touch
// `StartingSkillIds` or `SkillTable`, because the four Blueprints already carry
// curated per-character loadouts (CJ has FireFingers + MediaAnalyst at Rank 2;
// Kyle has ParkingLotSpecial + QuickWit; Marcel has MartialArts +
// FirstImpressions) and a Blueprint's explicitly-authored value wins over a C++
// CDO default. Setting them here could only ever be inert or wrong. The
// animation slots are the opposite case - every one of them reads `None` on all
// four Blueprints, which is the default, so these defaults do reach them. That
// asymmetry is the whole reason this class works at all.
// ---------------------------------------------------------------------------

/** CJ. Mesh unchanged - SK_HockeyWings was already on the shared skeleton. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCAlly_HockeyWings : public ADCCEnemyCharacter
{
	GENERATED_BODY()

public:
	ADCCAlly_HockeyWings();
};

/** Scott. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCAlly_OfficeAirplane : public ADCCEnemyCharacter
{
	GENERATED_BODY()

public:
	ADCCAlly_OfficeAirplane();
};

/** Kyle. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCAlly_ArmsOut : public ADCCEnemyCharacter
{
	GENERATED_BODY()

public:
	ADCCAlly_ArmsOut();
};

/** Marcel. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCAlly_DiceWinged : public ADCCEnemyCharacter
{
	GENERATED_BODY()

public:
	ADCCAlly_DiceWinged();
};

/**
 * Vaughn - the fifth crawler, added 2026-08-29.
 *
 * UPDATE 2026-08-31: the Compatible-Skeletons plan this comment originally
 * described was never actually exercised - `SK_Vaughn` was never imported,
 * so this constructor's FObjectFinder had been silently resolving to nothing
 * since the day this class was written. Fixed by re-importing Vaughn's FBX
 * (already sitting converted at `SourceArt/Vaughn/fbx/SK_Vaughn.fbx`) bound
 * directly to `SK_DCCCrawler_Skeleton` via `SkeletalMeshTools.import_file`'s
 * own `skeleton` parameter, as `SK_Vaughn_Shared` - the same direct-rebind
 * procedure ArmsOut/OfficeAirplane/DiceWinged already use below, not the
 * Compatible-Skeletons mechanism. Confirmed working: `get_skeleton` reports
 * `SK_DCCCrawler_Skeleton`, sockets were added
 * (`hand_rSocket`/`hand_lSocket`/`headSocket`/`spine_03Socket`), and a
 * viewport capture shows a clean, correctly-proportioned bind - not the
 * "both thighs on one hip" failure the four-way consolidation caused on
 * Kyle/Scott. `DCCCrawlerAnimSet::Apply` below now actually reaches him.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCAlly_Vaughn : public ADCCEnemyCharacter
{
	GENERATED_BODY()

public:
	ADCCAlly_Vaughn();
};

/**
 * A friend summoned from the Den's tubes (2026-11-17, Arcade/DCCSummons.h): a level 1 copy of one of the crew, in
 * their own body (the onboarding look), following whoever summoned it. Rarer pulls can be Shiny (a glow in the
 * rarity's colour) or Armed (a weapon in hand).
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCSummonedAlly : public ADCCEnemyCharacter
{
	GENERATED_BODY()

public:
	ADCCSummonedAlly();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(ReplicatedUsing = OnRep_Summon)
	FName Friend;
	UPROPERTY(Replicated)
	uint8 Tier = 0;
	/** DCCSummons::EVariant: 0 plain, 1 Shiny, 2 Shadow. */
	UPROPERTY(Replicated)
	uint8 Variant = 0;
	/** Which way it walks out of its tube (the cut-out in the glass). Server. */
	FVector ExitDirection = FVector(0.0f, 1.0f, 0.0f);
	/** Who summoned it (their player name), so each player's HUD can count their own allies. */
	UPROPERTY(Replicated)
	FString SummonerName;
	/** The friend's class (2026-12-08, Zoe: "allies should take on the same class as the players they represent"): their
	 *  starter kit's index, read from their profile on the host. INDEX_NONE when they have not picked one, or the host has
	 *  never seen them. DCCBasicClasses::IndexOf reads it, so the class's percent bonuses count for the copy too. */
	UPROPERTY(Replicated)
	int32 ClassIndex = INDEX_NONE;

	/** Server: take on the friend's class the way a crawler who picked that kit would: its gear, its skills, and its
	 *  lessons up to this copy's level. Returns the class's name, or empty if the friend has none yet. */
	FString TakeOnFriendsClass();

private:
	UFUNCTION()
	void OnRep_Summon();
	void ApplySummonLook();
	bool bSummonLookApplied = false;
};

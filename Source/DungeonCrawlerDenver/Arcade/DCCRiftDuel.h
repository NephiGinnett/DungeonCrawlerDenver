#pragma once

#include "CoreMinimal.h"
#include "Arcade/DCCArcadeArena.h"
#include "Equipment/DCCEquipmentTypes.h"
#include "Stats/DCCAbilityTypes.h"
#include "DCCRiftDuel.generated.h"

class ADCCCharacterBase;
class ADCCEnemyCharacter;
class ADCCRiftLane;
class UDataTable;

/**
 * FLOOR 2: THE LANE DUEL (2026-12-04, Docs/floor-02-rift.md section 3a). The first playable piece of the Rift, a love letter to
 * Summoner's Rift: one lane, two champions, best of three.
 *
 *   * Red is the first player. Blue is the second player, or, with only one, a crawler drafted from Floor 1's survivors
 *     (the rival ledger) driven by a simple bot: it farms minions, trades when it is winning, never dives a tower without
 *     its own minions in front, and walks home to heal when hurt.
 *   * A GAME is won by killing the other champion (first blood) or taking their first tower. Five minutes with neither:
 *     whoever earned more lane points that game. First to two games takes the duel.
 *   * ROUND LEVELS (Zoe: "I want everyone to start at level 1 at the beginning of the round. And to go back to normal after
 *     the floor is done"): every player is set to level 1, base scores and no stat points spent when they arrive, and levels
 *     fast from minions and towers. Their real level, scores and gear are set aside and put back when the duel ends, and
 *     the save is held the whole time (ADCCCharacterBase::bSaveHeld), so nothing from the round is ever saved.
 *   * LANE POINTS buy LOANERS at the kiosk by your base: Platinum, Legendary and one Celestial piece from DT_DCCEquipment,
 *     worn at once, kept across the three games, taken back when the duel ends. "Show off the epic tier without giving it away."
 *   * The Emperor gives the winner of every game his thumb (flavour for now; what it does is still open).
 *
 * A level of its own on /Engine/Maps/Entry, reached from the DM panel's Spawn tab (or DCC.Arcade RiftDuel) until Floor 1's
 * stairs lead here.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCRiftDuel : public ADCCArcadeArena
{
	GENERATED_BODY()
public:
	ADCCRiftDuel();
	virtual FName GetGameId() const override { return TEXT("RiftDuel"); }
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual bool ShowsSpellBelt() const override { return true; }
	virtual bool WantsNavmesh() const override { return false; }

	static constexpr int32 WinsNeeded = 2;
	static constexpr float KioskReach = 650.0f;
	static constexpr float GameSeconds = 300.0f;

	/** Games won, red then blue. */
	UPROPERTY(Replicated)
	TArray<int32> Wins;
	/** Lane points to spend, red then blue. */
	UPROPERTY(Replicated)
	TArray<int32> Points;
	/** The kiosk's stock and prices (the same for both teams). */
	UPROPERTY(Replicated)
	TArray<FName> Stock;
	UPROPERTY(Replicated)
	TArray<int32> Prices;
	/** What each team has on loan. */
	UPROPERTY(Replicated)
	TArray<FName> RedLoans;
	UPROPERTY(Replicated)
	TArray<FName> BlueLoans;
	UPROPERTY(Replicated)
	int32 GameNumber = 0;
	/** True once the duel is decided (the kiosk closes). */
	UPROPERTY(Replicated)
	bool bDuelOver = false;

	/** The kiosk by a team's base. Every machine can work this out (it is built from the arena's own location). */
	FVector KioskAt(int32 Team) const;
	bool NearKiosk(const ADCCCharacterBase* Who) const;
	bool IsLoaned(int32 Team, FName Id) const;
	/** Display name and slot of a stock item, for the HUD. */
	bool DescribeStock(int32 Index, FString& OutName, FString& OutLine) const;

	/** Server, from UDCCWalletComponent::Server_RiftBuy: Who buys stock item Index on loan. */
	void Buy(ADCCCharacterBase* Who, int32 Index);
	/** Dev and DM (DCC.RiftDuel win <team>): hands the running game to Team. */
	void DevWin(int32 Team) { if (Team == 0 || Team == 1) { EndGame(Team, TEXT("the DM's ruling")); } }

protected:
	virtual void BuildLocal() override;
	virtual void ServerBegin() override;
	virtual void ServerTick(float DeltaSeconds) override;
	virtual void GetStartTransforms(TArray<FTransform>& Out) const override;
	virtual FSky GetSky() const override;

private:
	/** One crawler in the round: their real self, set aside, and their round self. */
	struct FRoundCrawler
	{
		TWeakObjectPtr<ADCCCharacterBase> Pawn;
		bool bBot = false;
		int32 RealLevel = 1, RealXP = 0, RealSpent = 0;
		FDCCAbilityScoreSet RealScores;
		TArray<FDCCEquippedItem> RealGear;
		int32 Level = 1, XP = 0, Spent = 0;
		FDCCAbilityScoreSet Scores;
		TArray<FDCCEquippedItem> Gear;
	};
	TMap<FString, FRoundCrawler> Round;
	/** Save key of each team's champion ("#bot" for the bot). */
	FString Champion[2];

	enum class EPhase : uint8 { Waiting, Countdown, Live, Between, Done };
	EPhase Phase = EPhase::Waiting;
	double PhaseEndsAt = 0.0;
	double GameStartedAt = 0.0;
	int32 GamePoints[2] = { 0, 0 };
	double NextCaptureAt = 0.0;
	double NextBotShopAt = 0.0;
	bool bBotRetreating = false;
	int32 BotCode = 0;
	FString BotName;

	TWeakObjectPtr<ADCCRiftLane> Lane;
	UPROPERTY(Transient)
	TObjectPtr<UDataTable> Table;
	struct FLastHit { TWeakObjectPtr<ADCCCharacterBase> Dealer; double At = 0.0; };
	TMap<TWeakObjectPtr<ADCCCharacterBase>, FLastHit> LastHits;
	TSet<TWeakObjectPtr<ADCCCharacterBase>> Credited;
	FDelegateHandle DamageHandle;

	void OnDamageLanded(ADCCCharacterBase* Dealer, ADCCCharacterBase* Target, int32 Amount);
	void BuildStock();
	void EnterRound(ADCCCharacterBase* Pawn, const FString& Key, bool bBot);
	void ApplyRoundSelf(ADCCCharacterBase* Pawn, const FRoundCrawler& R) const;
	void CaptureRoundSelf();
	void RestoreEveryone();
	ADCCCharacterBase* ChampionPawn(int32 Team) const;
	void TrackPlayers();
	ADCCEnemyCharacter* SpawnBot();
	void StartGame();
	void SeatChampion(int32 Team);
	void EndGame(int32 Winner, const FString& Reason);
	void FinishDuel();
	void CreditKills();
	void GiveXp(ADCCCharacterBase* Who, float FractionOfLevel);
	void TickFountains(float DeltaSeconds);
	void DriveBot(ADCCEnemyCharacter* Bot);
	bool UnderEnemyTower(int32 Team, const FVector& At) const;
	void BotShop(ADCCCharacterBase* Bot);
	void TellAll(const FString& Line) const;
	void UpdateStatus();
	bool EquipLoan(ADCCCharacterBase* Who, FName Id);
};

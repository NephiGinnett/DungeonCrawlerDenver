#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Characters/DCCEnemyCharacter_Unified.h"
#include "DCCSupercanFight.generated.h"

class ADCCArcadeLobby;
class ADCCCharacterBase;
class UStaticMeshComponent;
struct FDCCBossPanel;

/**
 * THE SUPERCAN (2026-12-07, Zoe: "make the supercan an interactable item in the saferoom lobby after clearing the resinator
 * with all allies alive. And clicking on it starts the boss fight. Really you should just be getting the boss down to 1hp."
 * And: "Make him have a baseball bat that launches enemies back especially when charged. And make him have a lot of health.")
 *
 * Vaughn's Supercan body, 2.25 m tall, with a bat made of shapes in his right hand. Every hit he lands knocks you back; every
 * 9 to 12 seconds he stops, winds up for 1.6 s (the boss bar shows it) and swings for real: everyone in front of him within
 * 4 m is launched across the room. He cannot drop below 1 HP, and that is the win.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemy_Supercan : public ADCCEnemyCharacter_Unified
{
	GENERATED_BODY()

public:
	ADCCEnemy_Supercan();

	/** Server: the wound-up swing. Damage and a big launch to everyone in front, within reach. */
	void ChargedSwing();

	static constexpr float BodyHeightCm = 225.0f;
	static constexpr float SwingReach = 400.0f;

protected:
	virtual void BeginPlay() override;
	/** Every landed hit knocks the target back. */
	virtual void OnDamageDealt(ADCCCharacterBase* Target, int32 Damage) override;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> BatHandle;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> BatBarrel;
};

/**
 * The can in the Safe Room and the fight it starts. Spawned by ADCCArcadeLobby::ServerBegin (the Safe Room, not the voting
 * Den); builds its pedestal on every machine from the lobby's building blocks.
 *
 * The can stands on its pedestal while someone in the Safe Room has earned it (profile "Supercan.Earned", set when a party
 * beats the Resinator with everyone standing: DCCMountainCenter.cpp). E at the can starts the fight. While it runs, damage is
 * on in the Safe Room's main hall (ADCCArcadeLobby::IsHarmlessAt) and no crawler there can drop below 1 HP. At the Supercan's
 * 1 HP the fight is won: everyone watches the win video and Vaughn earns the Supercan skin (never worn for him); without
 * Vaughn there, it pays gold and says who it is for. The can comes back, and it can be fought again.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCSupercanFight : public AActor
{
	GENERATED_BODY()

public:
	ADCCSupercanFight();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	static ADCCSupercanFight* Get(const UWorld* World);
	/** (dev) Start the fight for Who wherever they stand (DCC.Supercan start). */
	void DevStart(ADCCCharacterBase* Who) { if (HasAuthority() && bBuilt && State == Idle && Who) { StartFight(Who); } }
	/** Dev: the fight ends as a win now (setting his HP to 1 raced his regeneration and sometimes never counted). */
	void DevWin() { if (HasAuthority() && State == Fighting) { EndFight(true); } }

	/** Where the can stands, from the lobby's origin: the north-east of the hall. */
	static FVector CanSpot(const FVector& LobbyOrigin) { return LobbyOrigin + FVector(4300.0f, 1050.0f, 0.0f); }

	enum : uint8 { Idle = 0, Fighting = 1, Won = 2 };

	/** Someone here has earned it: the can is on its pedestal. */
	UPROPERTY(ReplicatedUsing = OnRep_Shown)
	bool bCanShown = false;
	UPROPERTY(ReplicatedUsing = OnRep_Shown)
	uint8 State = Idle;
	UPROPERTY(Replicated)
	TObjectPtr<ADCCEnemy_Supercan> Boss;
	/** Server time the wind-up ends (0 when not winding up). */
	UPROPERTY(Replicated)
	float ChargeEndsAt = 0.0f;
	/** Counts up on every charged swing and on his entrance: each machine puffs smoke. */
	UPROPERTY(ReplicatedUsing = OnRep_Puffs)
	uint8 Puffs = 0;

	/** Damage is on here (the main hall, while a fight runs). */
	bool IsDamageOnAt(const FVector& World) const;
	/** E at the can. */
	bool CanUse(const ADCCCharacterBase* Who) const;
	void Use(ADCCCharacterBase* Who);
	/** The Safe Room's boss bar. */
	bool FillBossPanel(FDCCBossPanel& Out) const;

	static constexpr float WindUpSeconds = 1.6f;

private:
	UFUNCTION()
	void OnRep_Shown();
	UFUNCTION()
	void OnRep_Puffs();

	ADCCArcadeLobby* FindLobby() const;
	void Build(ADCCArcadeLobby* Lobby);
	void ServerTick();
	void StartFight(ADCCCharacterBase* Who);
	void EndFight(bool bWon);
	void Puff(const FVector& At, float Scale) const;
	/** Crawlers in the Safe Room's main hall. */
	void CrawlersInHall(TArray<ADCCCharacterBase*>& Out) const;
	bool InHall(const FVector& World) const;

	FVector Origin = FVector::ZeroVector;
	bool bBuilt = false;
	double NextServerTick = 0.0;
	double NextChargeAt = 0.0;
	double WonAt = 0.0;
	TArray<TWeakObjectPtr<AActor>> CanActors;
	TSet<TWeakObjectPtr<ADCCCharacterBase>> Floored;
};

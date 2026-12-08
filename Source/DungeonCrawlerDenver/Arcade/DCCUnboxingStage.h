#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Items/DCCLootBoxTypes.h"
#include "DCCUnboxingStage.generated.h"

class ADCCArcadeLobby;
class ADCCCharacterBase;
class ATextRenderActor;

/**
 * THE UNBOXING STAGE (2026-12-07, Zoe's fix list #12: "one player stands on a square and their boxes show on a wall
 * screen", seats, and an achievement for opening all your boxes with five people watching).
 *
 * At the Safe Room's west end: a big screen on the west wall, a gold square in front of it, and three rows of benches
 * facing it. Opening boxes (the loot box screen, O) while standing on the square puts them on the big screen for
 * everyone: who, how many, and each thing as it comes out, coloured by rarity, with a ding each. Opening every box you
 * have up there with five other crawlers in the room's west end is the Live Unboxing achievement.
 *
 * Spawned by the Safe Room (ADCCArcadeLobby::ServerBegin) beside the Training Grounds, and built on every machine
 * from the lobby's building blocks (a friend of ADCCArcadeArena).
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCUnboxingStage : public AActor
{
	GENERATED_BODY()

public:
	ADCCUnboxingStage();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static constexpr int32 WatchersForAchievement = 5;

	/** Server, after a crawler opened boxes: on the square, it goes up on the screen. bOpenedAll: none left afterwards. */
	static void OnBoxesOpened(ADCCCharacterBase* Opener, const FDCCLootBoxReveal& Reveal, bool bOpenedAll);

	UPROPERTY(Replicated)
	FString ShowWho;
	UPROPERTY(Replicated)
	FDCCLootBoxReveal ShowReveal;
	UPROPERTY(Replicated)
	int32 ShowWatchers = 0;
	/** Counts up with every show (clients start the reveal when it changes). */
	UPROPERTY(Replicated)
	int32 ShowSerial = 0;

private:
	ADCCArcadeLobby* FindLobby() const;
	void Build(ADCCArcadeLobby* Lobby);
	void ClientTickScreen(float DeltaSeconds);
	bool OnSquare(const AActor* Who) const;
	int32 CountWatchers(const ADCCCharacterBase* Opener) const;

	bool bBuilt = false;
	FVector Origin = FVector::ZeroVector;
	/** The room's west wall, local X. */
	float WestX = -5600.0f;

	TWeakObjectPtr<ATextRenderActor> TitleText;
	TArray<TWeakObjectPtr<ATextRenderActor>> LineTexts;
	TWeakObjectPtr<ATextRenderActor> FooterText;
	/** The square's sign: says how many boxes this machine's crawler has, and whether they are standing on it. */
	TWeakObjectPtr<ATextRenderActor> SquareSign;
	float SquareSignClock = 0.0f;
	int32 SerialShown = 0;
	float RevealClock = 0.0f;
	int32 LinesShown = 0;
	float IdleClock = 0.0f;
};

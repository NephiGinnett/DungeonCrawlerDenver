#pragma once

#include "CoreMinimal.h"
#include "Arcade/DCCArcadeArena.h"
#include "Items/DCCPickup.h"
#include "DCCZophie.generated.h"

class ADCCCharacterBase;

/**
 * ZOPHIE'S LAIR (2026-12-03, Zoe: "I need a hidden boss room. It doesn't have to be connected yet. I think we'll put it somewhere in
 * floor 2 but her name will be Zophie. She'll be a large spider kitty that grants a pet that's a smaller version of her after she's
 * defeated").
 *
 * NOT A FIGHT (same day, Zoe: "I don't really like Zophie being a fight. What if we just make the players feed her fish instead?
 * Maybe you have to throw the fish at her during the fight 'to do damage' but actually just reduce her health and make her more
 * friendly"). Fish barrels stand by the door: E takes a fish into your hands (ADCCPickup_Fish), and the belt's Throw lobs it. A
 * fish that hits her, or lands by her, is eaten: her bar (her real hit points, which nothing else can move) drops by one fish's
 * worth and she warms up (ADCCEnemyCharacter_Zophie::Friendliness: shy, then curious, then she comes over and purrs). At a third
 * and two thirds, her litter drops from the webs to beg; fish count for them too. Empty bar: she is your friend, everyone gets her
 * kitten as a pet (Arcade/DCCPets), a Gold loot box and tickets, and the party goes back to the Safe Room.
 *
 * A level of its own on /Engine/Maps/Entry, like the arcade games, but on no vote pad: for now the only way in is the DM panel
 * (Spawn tab, "Zophie's lair") or DCC.Arcade Zophie. When Floor 2 is built, its secret door calls DCCArcade::Travel(World, "Zophie").
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCZophieLair : public ADCCArcadeArena
{
	GENERATED_BODY()
public:
	virtual FName GetGameId() const override { return TEXT("Zophie"); }
	virtual bool GetBossPanel(const AActor* Viewer, FDCCBossPanel& Out) const override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual bool CanUse(const class ADCCCharacterBase* Who) const override;
	virtual void Use(class ADCCCharacterBase* Who) override;

	static constexpr int32 TicketPrize = 200;
	static constexpr float BarrelReach = 320.0f;

	UPROPERTY(Replicated)
	TObjectPtr<ADCCCharacterBase> Zophie;
	UPROPERTY(Replicated)
	TArray<TObjectPtr<ADCCCharacterBase>> Litter;
	/** Fish eaten, and how many fill her (more for a bigger party). */
	UPROPERTY(Replicated)
	int32 Fed = 0;
	UPROPERTY(Replicated)
	int32 FishNeeded = 10;
	/** 0 feeding, 1 befriended. */
	UPROPERTY(Replicated)
	uint8 Result = 0;

	/** Server: Kitty (Zophie or one of her litter) ate a fish Feeder threw or dropped. */
	void Feed(ADCCCharacterBase* Kitty, ADCCCharacterBase* Feeder);
	/** True for Zophie and her litter: who eats fish. */
	bool IsHungryKitty(const ADCCCharacterBase* Who) const;
	/** The fish barrels by the door. */
	static constexpr int32 BarrelCount = 3;
	FVector BarrelAt(int32 Index) const;

protected:
	virtual void BuildLocal() override;
	virtual void ServerBegin() override;
	virtual void ServerTick(float DeltaSeconds) override;
	virtual void GetStartTransforms(TArray<FTransform>& Out) const override;
	virtual FSky GetSky() const override;

private:
	int32 LittersDropped = 0;
	void DropLitter();
	void Win();
};

/** A fish, made of shapes. Carry it, throw it at Zophie. It never hurts anyone. Disappears a while after it is let go. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCPickup_Fish : public ADCCPickup
{
	GENERATED_BODY()
public:
	ADCCPickup_Fish();
	virtual void Tick(float DeltaSeconds) override;
	virtual bool HandleThrownHit(ADCCCharacterBase* Victim, ADCCCharacterBase* Thrower) override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Tail;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> EyeL;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> EyeR;
	TWeakObjectPtr<ADCCCharacterBase> Holder;
	double LetGoAt = -1.0;
	bool bEaten = false;
	bool TryFeed(ADCCCharacterBase* Kitty);
};

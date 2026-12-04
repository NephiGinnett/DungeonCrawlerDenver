#pragma once

#include "CoreMinimal.h"
#include "Characters/DCCEnemyCharacter.h"
#include "DCCEnemyCharacter_Cave.generated.h"

/**
 * The mine's wider cast (2026-12-03, Zoe: "can you find a wider variety of appropriate models?"). Animated creatures by
 * Quaternius (CC0 and CC-BY, via poly.pizza; sources in SourceArt/Creatures/Quaternius and CREDITS.txt), each on its own
 * skeleton with its own walk, attack and idle clips. DCCMineFoes picks among them for each kind of slot, so a level is
 * not three slag dogs every time. They are tinted and lit for the dark (DCCCreatureLook) in BeginPlay.
 */
UCLASS(Abstract)
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_CaveCreature : public ADCCEnemyCharacter
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;

protected:
	/** The tint and glow BeginPlay applies. Edge.A == 0 means no tint. */
	FLinearColor LookColour = FLinearColor(0, 0, 0, 0);
	FLinearColor LookEdge = FLinearColor(0, 0, 0, 0);
	FLinearColor GlowColour = FLinearColor(0, 0, 0, 0);
	float GlowHeight = 60.0f;
	/** See-through, in this colour (the ghosts). A == 0 means solid. */
	FLinearColor GhostColour = FLinearColor(0, 0, 0, 0);
};

/** A cave spider: quick, low, a nasty bite. A Hound. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_CaveSpider : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_CaveSpider();
};

/** The brood mother: the same spider, three times the size, slow and hard to kill. A Brute. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_BroodMother : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_BroodMother();
};

/** A shaft bat: flies at head height, fragile, fast. A Hound. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_ShaftBat : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_ShaftBat();
};

/** A tunnel rat, mine-sized. A Hound. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_TunnelRat : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_TunnelRat();
};

/** A rubble imp: a little floating rock that headbutts. A Stalker. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_RubbleImp : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_RubbleImp();
};

/** A dead miner, still on shift. A Stalker. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_DeadMiner : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_DeadMiner();
};

/** A slag crab: a squat armoured biter from the wet levels. A Stalker. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_SlagCrab : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_SlagCrab();
};

/** A claim jumper, still guarding a claim nobody wants. A Stalker. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_ClaimJumper : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_ClaimJumper();
};

/** A bloated prospector: a big, slow zombie that hits like a cave-in. A Brute. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_BloatedProspector : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_BloatedProspector();
};

/** What the last cave-in left of someone: half a zombie, dragging itself. A Stalker. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_CaveInCrawler : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_CaveInCrawler();
};

/** A mine ghost: see-through, drifting, cold. A Stalker. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_MineGhost : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_MineGhost();
};

/** A lantern skull: a flying skull that glows like a miner's lamp. A Hound. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_LanternSkull : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_LanternSkull();
};

/** A rattler: a desert snake, quick to strike. A Hound. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_Rattler : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_Rattler();
};

/** A saguaro bandit: a walking cactus with a grudge and a weapon. A Stalker. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_SaguaroBandit : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_SaguaroBandit();
};

/**
 * ZOPHIE (2026-12-03, Zoe: "a hidden boss room ... her name will be Zophie. She'll be a large spider kitty that grants a pet that's a
 * smaller version of her after she's defeated"). The cave spider's body, four times the size and lavender, wearing a cat's head
 * (ears, eyes, nose, whiskers) and a tail, all built from basic shapes on the spider's Head and Abdomen bones in BeginPlay, on
 * every machine. Her fight is Arcade/DCCZophie (her lair); her pet is a Spiderkitten following its crawler (Arcade/DCCPets).
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_Zophie : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_Zophie();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool IsPeaceful() const override { return true; }
	/** Her "health" bar, which is really her hunger: the lair sets it from the fish she has eaten. */
	int32 FightHitPoints = 2600;

	/**
	 * NOT A FIGHT (2026-12-03, Zoe: "I don't really like Zophie being a fight. What if we just make the players feed her fish
	 * instead? Maybe you have to throw the fish at her during the fight 'to do damage' but actually just reduce her health and
	 * make her more friendly"). She never attacks and nothing can hurt her (invulnerable, hostile to no one). Fish thrown at
	 * her (ADCCPickup_Fish, Arcade/DCCZophie) lower her bar; the lair sets Friendliness 0..1 from that. Shy at first, she keeps
	 * her distance and wanders her den; curious, she turns to watch you; friendly, she comes over and purrs.
	 */
	float Friendliness = 0.0f;

	/**
	 * Her bites (same day, Zoe: "It's okay if she does damage to them lol she would always bite my hand and sometimes scratch").
	 * Nobody can fight her, but now and then she goes for whoever is close: a scratch, or a bite that keeps hold, carries them
	 * off at a scamper for CarrySeconds and tosses them. A little damage either way, and never often.
	 */
	static constexpr float PounceReach = 520.0f;
	static constexpr float CarrySeconds = 1.8f;

private:
	TWeakObjectPtr<ADCCCharacterBase> Carried;
	double CarryEndsAt = 0.0;
	double NextPounceAt = 0.0;
	FVector RunTo = FVector::ZeroVector;
	void Pounce(ADCCCharacterBase* Who);
	void TickCarry(float DeltaSeconds);
	void Toss();
	FVector Den = FVector::ZeroVector;
	FVector WanderTo = FVector::ZeroVector;
	double NextWander = 0.0;
};

/** A spiderkitten: Zophie, small. Hostile in her lair (her litter); a pet when it follows a crawler who beat her. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_Spiderkitten : public ADCCEnemyCharacter_CaveCreature
{
	GENERATED_BODY()
public:
	ADCCEnemyCharacter_Spiderkitten();
	virtual void BeginPlay() override;
	/** Zophie's litter in her lair: they want fish, not a fight. False for a pet, which fights for its crawler. */
	bool bPeaceful = false;
	virtual bool IsPeaceful() const override { return bPeaceful; }
};

namespace DCCKitty
{
	/** Dress a spider body as a kitty: head, ears, eyes, nose, whiskers, tail. Size is the body's mesh scale. Local; any machine. */
	void Dress(ADCCCharacterBase* Who, float Size, const FLinearColor& Fur, const FLinearColor& Accent, const FLinearColor& Eyes);
}

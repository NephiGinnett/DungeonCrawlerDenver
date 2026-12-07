#pragma once

#include "CoreMinimal.h"
#include "Characters/DCCEnemyCharacter.h"
#include "DCCEnemyCharacter_Resinator.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;

/**
 * THE RED ROCK RESINATOR'S BODIES (2026-11-29, Zoe: "the red rock resinator. A red rock golem with several smaller golems ...
 * tanky, and pretty immobile ... an informative fight").
 *
 * Tanky and rooted: they never walk, and swing only at what stands in reach. Their danger is the hum (a channel the arena runs,
 * Arcade/DCCMountainCenter.cpp), which hurts everything near them and makes the lava come in faster, so the fight is about
 * staying out of reach and hitting them with the right kind of damage:
 *
 *   Vulnerable  Bludgeoning (rock cracks), Fire (the resin burns). Double damage.
 *   Resistant   Piercing (arrows and nails bounce), Cold (the resin sets hard). Half damage.
 *   Immune      Poison, Necrotic, Psychic (no blood, no mind).
 *
 * The bodies are made of engine shapes at BeginPlay (the project has no golem model), so they cost nothing to author and show
 * up on every machine. The boss is the same recipe at 2.4x with a hard hat and a back full of platinum.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_RedGolem : public ADCCEnemyCharacter
{
	GENERATED_BODY()

public:
	ADCCEnemyCharacter_RedGolem();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 0..1, set by the arena (server) while it channels: the telegraph ramps it up, the channel holds it. Drives the glow. */
	UPROPERTY(Replicated)
	float ChannelGlow = 0.0f;

	/** Its hit points for the fight (the stat block's own are for a normal fight). Server. */
	int32 FightHitPoints = 700;
	/** How far its hum reaches while it channels (cm). */
	float HumRadius = 900.0f;
	/** The share of its health a single channel can lose before the channel breaks. */
	float BreakFraction = 0.30f;
	/** The big one. */
	bool bBossGolem = false;
	/** The original body (2026-12-07, Zoe: "the original version of the resinator that you had made, before he had his new
	 *  models. He was like a handsome golem"): engine shapes at 2.4x with the hard hat and the platinum, never the Meshy or
	 *  rigged models, and none of the boss's burrows or sweeps (it fights as a golem: wanders a little, swings, throws rock). */
	bool bClassicBody = false;

	/** Short names for the HUD's intel line and the arena's messages. */
	static const TCHAR* DamageTypeName(EDCCDamageType Type);

	// ---- Moving rock (2026-11-30, Zoe: "I wish they could move around during the fight! ... a bit at least"). ----
	/** Server clock: the boss went under (burrow), where it comes up, and when it did (the flash and the shockwave). */
	UPROPERTY(Replicated)
	float BurrowAt = -100.0f;
	UPROPERTY(Replicated)
	FVector_NetQuantize EmergeAt;
	UPROPERTY(Replicated)
	float EmergedAt = -100.0f;
	static constexpr float BurrowDown = 1.4f;   // sinking
	static constexpr float BurrowUnder = 4.0f;  // travelling under the floor (2026-12-01: was 2.4; longer, so the warning where it surfaces can be read)
	static constexpr float ShockRadius = 1100.0f;
	/** Under the floor (the HUD bar and the arena's targeting leave it alone). */
	bool IsBurrowed() const;
	/** The server clock every machine agrees on. */
	float SharedNow() const;
	/** A strike: the rock lunges (every machine, from the attack multicast). */
	virtual void OnAttackVisual() override;

	// ---- The beast (2026-11-30, Zoe: "rig the boss the same way we rigged Hiss Cranson ... it needs some really emissive
	// glow ... This is still just too stationary. He also always had his back to me. He doesn't have any kind of roar or thrum
	// or any recognition of the player ... He could have great, slow sweeping strikes"). The boss's body is the rigged amethyst
	// colossus (Tools/rig_hiss.py's method: joints placed by eye, weights by nearest bone, Tools/weight_by_bones.py), posed in
	// code on its own sculpted stance: it breathes, stalks its prey with a heavy knuckle-walk, turns to face it, rears up and
	// roars when it first sees you (and after a burrow, and at two thirds and one third), and swings slow, readable sweeps. ----
	/** Server clock: the roar started, a sweep started (and with which arm: 0 left, 1 right). */
	UPROPERTY(Replicated)
	float RoarAt = -100.0f;
	UPROPERTY(Replicated)
	float StrikeAt = -100.0f;
	UPROPERTY(Replicated)
	uint8 StrikeArm = 0;
	static constexpr float RoarSeconds = 2.8f;
	static constexpr float StrikeWindup = 1.5f;
	static constexpr float StrikeSweep = 0.45f;
	static constexpr float StrikeRecover = 0.9f;
	static constexpr float StrikeReach = 900.0f;
	/** A sweep, swipe or throw is winding up or swinging right now (the rivals use it to back off). */
	bool IsWindingUp() const;
	/** Its body, not its capsule: the nearest point of HitBox (the model's bounds, a little inside the spikes). */
	virtual float DistanceToBody(const FVector& From) const override;
	/** A box the shape of the body: aimed shots and the crosshair hit it anywhere (it blocks only Visibility traces). Sized
	 *  from the model on every machine, server included, so reach is the same everywhere; off while it is under the floor. */
	UPROPERTY()
	TObjectPtr<class UBoxComponent> HitBox;
	void FitHitBox(bool bMoltenForm);

	/** The fight's music, on this machine, while its player is near (2026-12-01): the amethyst phase plays Matthew Pablo's
	 *  Blackmoor Colossus (loop, no vocals); the molten phase nene's Boss Battle #8 Metal (its opening, then its loop); it fades
	 *  out when it falls. /Game/Songs/Boss, credited in CREDITS.txt. */
	UPROPERTY()
	TObjectPtr<class UAudioComponent> BossSong;
	int32 BossSongState = 0; // 0 none, 1 amethyst, 2 molten opening, 3 molten loop, 9 over
	void TickBossMusic();
	/** Dev: make it act now (server). 0 roar, 1/2 a sweep, 3 transform, 4 throw, 5 low swipe. */
	void DevAct(int32 What);

	// ---- The transformation (2026-11-30, Zoe: "it can be amethyst before, and slowly absorb the energy and transforming after
	// tunneling under ground ... gone a bit longer, and the fight could almost pause, players could have an opportunity to
	// attack the pillars. Then it bursts from the floor ... but also makes a wide, low swipe. Maybe it could shoot slow moving
	// rocks at the crawlers too"). At half health it goes under in the middle of the cavern for TransformUnder seconds; the
	// floor there glows hotter and rumbles; it comes up molten (Zoe's Molten Lava Colossus, rigged the same way), healed for
	// every golem still standing, with a low swipe that can be jumped; molten, it also lobs slow lava rocks. ----
	UPROPERTY(ReplicatedUsing = OnRep_Molten)
	bool bMolten = false;
	/** Local: this frame it is under the floor transforming (the music fades out through it, and the molten theme hits as it rises). */
	bool bTransformingLocal = false;
	UFUNCTION()
	void OnRep_Molten();
	/** How long the current burrow keeps it under (the transformation's is long). */
	UPROPERTY(Replicated)
	float UnderSeconds = 4.0f;
	/** The current strike: 0 the sweep, 1 the low swipe, 2 a thrown lava rock. */
	UPROPERTY(Replicated)
	uint8 StrikeKind = 0;
	/** It turns by stepping (2026-11-30, Zoe: "it glide pivots right or left like it's on a lazy Susan. Slower, bulkier movement
	 *  only happening when it pivots a foot"): a step lifts a foot, swings it about PivotStep degrees, and stomps it down. */
	UPROPERTY(Replicated)
	float PivotAt = -100.0f;
	UPROPERTY(Replicated)
	float PivotFrom = 0.0f;
	UPROPERTY(Replicated)
	float PivotTo = 0.0f;
	static constexpr float PivotStep = 24.0f;
	float PivotSeconds() const { return bMolten ? 0.75f : 0.95f; }
	float SeenPivotStomp = -100.0f;
	static constexpr float TransformUnder = 12.0f;
	static constexpr float LowSwipeReach = 1450.0f;

protected:
	void BuildBody();

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	struct FPartInfo
	{
		FVector Base = FVector::ZeroVector;   // at scale 1, relative to the actor's centre
		FVector Scale = FVector::OneVector;
		float OrbitRadius = 0.0f;
		float OrbitSpeed = 0.0f;
		float Phase = 0.0f;
		float Height = 0.0f;
	};
	TArray<FPartInfo> Info;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> GlowLight;
	/** The body: a Meshy model (red rock for the golems, the amethyst colossus for the boss), moved in code. */
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Rock;
	FVector RockBase = FVector::ZeroVector;
	FVector RockScale = FVector::OneVector;
	float RockHeight = 400.0f;
	/** Server: its post, where it wanders to and when it next does; when it next burrows (the boss). */
	FVector Home = FVector::ZeroVector;
	FVector WanderTo = FVector::ZeroVector;
	bool bWandering = false;
	double NextWanderAt = 0.0;
	double NextBurrowAt = 0.0;
	bool bShockDealt = true;
	/** Local: last position (for the walking sway), the strike, the last purple pulse, the flash and wave seen. */
	FVector LastSeenAt = FVector::ZeroVector;
	float WalkSway = 0.0f;
	float LungeAt = -100.0f;
	float LastPulseAt = -100.0f;
	float SeenEmerge = -100.0f;
	float SeenBurrow = -100.0f;
	void ServerTickMoves(float DeltaSeconds);

	/** The beast's body and its glow; the rest pose (bone space, and component-space rotations) it is posed from. */
	UPROPERTY()
	TObjectPtr<class UPoseableMeshComponent> Beast;
	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> BeastGlow;
	UPROPERTY()
	TObjectPtr<class UNiagaraComponent> BeastAura;
	TArray<FTransform> BeastRest;
	TArray<FQuat> BeastRestCS;
	FVector BeastBase = FVector::ZeroVector;
	float BeastHeight = 820.0f;
	float StridePhase = 0.0f;
	float SeenRoar = -100.0f;
	float SeenStrikeHit = -100.0f;
	bool BuildBeast();
	void ApplyBeastForm(bool bMoltenForm);
	void StrikeTimes(uint8 Kind, float& Windup, float& Swing, float& Recover) const;
	bool TickTransformVisuals(float Time, float Shared);
	void TellCavern(const FString& Message);
	void StartTransform(float Now);
	void FinishTransform(float Now);
	void ThrowLavaRock(class ADCCCharacterBase* At);
	bool bTransformBurrow = false;
	float PendingRoarAt = -1.0f;
	double NextThrowAt = 0.0;
	float SeenTransform = -100.0f;
	float LastRumble = -100.0f;
	void PoseBeast(float DeltaSeconds, float Time, float Shared, float Walk);
	/** Turn one bone by Degrees about an axis given in the body's rest frame (component space). */
	void TurnBone(FName Bone, const FVector& Axis, float Degrees);
	/** Server: whom it hunts, its slow facing, when it may swing next, which roars it has had. */
	void ServerTickBeast(float DeltaSeconds, float Now, bool bQuiet);
	TWeakObjectPtr<class ADCCCharacterBase> Prey;
	float BeastYaw = 0.0f;
	bool bBeastYawSet = false;
	double NextStrikeAt = 0.0;
	bool bStrikeDealt = true;
	int32 RoarStage = 0;
	float LastEmergeRoared = -100.0f;
	/** The boss: when it next splits the floor with geodes. */
	double NextGeodesAt = 0.0;
	void ServerEruptGeodes(float Now);

	float DeathSeconds = 0.0f;
	float BodyScale = 1.0f;
};

/** The boss: the same body, 2.4x, with a hard hat. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_Resinator : public ADCCEnemyCharacter_RedGolem
{
	GENERATED_BODY()

public:
	ADCCEnemyCharacter_Resinator();
};

/** The hidden boss (Arcade/DCCMountainGrotto.cpp): the Resinator as first cast, in his original body. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCEnemyCharacter_PilotResinator : public ADCCEnemyCharacter_RedGolem
{
	GENERATED_BODY()

public:
	ADCCEnemyCharacter_PilotResinator();
};


/**
 * An AMETHYST GEODE (2026-11-30, Zoe: "he can cause the geodes to erupt out of the ground, shaking the screen and damaging
 * anyone in the aoe when they come out (broadcast by the ground starting to crack) then they'll come up out of the ground and
 * act as a darker channel ... drain stamina and do a bit of damage ... or just an additional source of channel").
 *
 * The boss calls them up near crawlers and rivals. For CrackSeconds the floor cracks (purple light through dark rock, dust,
 * a rumble); then it erupts: a shockwave that hurts and throws whoever is close, and a shake for anyone near. Standing, it
 * hums dark purple: inside its ring stamina drains and a little health goes, and each one standing makes the lava run faster
 * (the arena counts them into the channel's power). Rock: weak to blunt, like the golems. It crumbles after a while, or with
 * its boss. Its body is Zoe's geode model once it is imported to /Game/DCC/Characters/Golems/Geode, crystals until then.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCAmethystGeode : public ADCCEnemyCharacter
{
	GENERATED_BODY()

public:
	ADCCAmethystGeode();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual int32 ModifyIncomingDamage(int32 Damage, ADCCCharacterBase* From) override;
	virtual bool ShowsHealthBar() const override { return IsUp(); }

	/** Server clock when it comes up (the cracks run until then). Set before FinishSpawning. */
	UPROPERTY(Replicated)
	float EruptAt = 0.0f;

	static constexpr float CrackSeconds = 4.0f; // 2026-12-01: was 2.6 (Zoe: more telegraph before it erupts)
	static constexpr float BlastRadius = 450.0f;
	static constexpr float AuraRadius = 650.0f;
	static constexpr float LifeSeconds = 45.0f;

	/** Up out of the floor and humming. */
	bool IsUp() const;
	float SharedNow() const;

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Crystals;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Cracks;
	UPROPERTY() TObjectPtr<class UNiagaraComponent> Aura;
	float BodyHeight = 260.0f;
	bool bBlastDealt = false;
	bool bSeenErupt = false;
	float LastDust = -100.0f;
	float NextAuraTick = 0.0f;
	float DeathSeconds = 0.0f;
	float LastDrop = 0.0f;
	void BuildBody();
};

/** A lava rock the molten Resinator lobs: slow, glowing, its landing marked on the floor, so it can be dodged. Every machine flies
 *  it from the same launch (Start, Velocity, LaunchedAt on the server clock); the server lands it and deals the blast. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCLavaRock : public AActor
{
	GENERATED_BODY()
public:
	ADCCLavaRock();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	UPROPERTY(Replicated) FVector_NetQuantize Start;
	UPROPERTY(Replicated) FVector_NetQuantize Velocity;
	UPROPERTY(Replicated) FVector_NetQuantize LandAt;
	UPROPERTY(Replicated) float LaunchedAt = 0.0f;
	UPROPERTY(Replicated) float LandedAt = -1.0f;
	static constexpr float Gravity = -500.0f;
	static constexpr float BlastRadius = 300.0f;
	float SharedNow() const;
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Marker;
	bool bSeenLand = false;
};

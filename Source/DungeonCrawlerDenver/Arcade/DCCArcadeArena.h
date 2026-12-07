#pragma once

#include "CoreMinimal.h"
#include "Session/DCCContinue.h"
#include "GameFramework/Actor.h"
#include "Arcade/DCCBossPanel.h"
#include "DCCArcadeArena.generated.h"

class APlayerController;
class UStaticMesh;
class UMaterialInterface;
class ADCCCasinoCascade;

/**
 * Base for an arcade game's world. The GameMode spawns one in InitGame on an
 * empty map; it builds the place at runtime (like the hub and the dungeon),
 * lights it, provides PlayerStarts, runs the game on the server, and tells
 * every player what is going on through two replicated fields the HUD draws:
 * a Title and a few StatusLines.
 *
 * Geometry is built locally on every machine in BeginPlay and is deterministic,
 * so nothing but the status, the cars and the players needs replicating.
 */
UCLASS(Abstract)
class DUNGEONCRAWLERDENVER_API ADCCArcadeArena : public AActor
{
	GENERATED_BODY()

	friend class ADCCCasinoCascade;
	friend class ADCCTrainingGrounds; // builds its hall onto the Safe Room with these building blocks
	friend class ADCCUnboxingStage; // the big screen, the square and the seats
	friend class ADCCSupercanFight; // the can's pedestal and sign

public:
	ADCCArcadeArena();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server, from the GameMode's InitGame: PlayerStarts must exist before anyone logs in. */
	void SpawnStarts();

	UPROPERTY(Replicated)
	FString Title;

	UPROPERTY(Replicated)
	TArray<FString> StatusLines;

	UPROPERTY(Replicated)
	FLinearColor Accent = FLinearColor(1.0f, 0.8f, 0.4f);

	/**
	 * Server. The round is over. Games with a GetGameId() put up the end-of-round
	 * choice (PLAY AGAIN / BACK TO THE DEN, 2026-11-13): everyone votes with a
	 * button, majority wins, a tie or no votes goes to the Den, and it is decided
	 * the moment everyone has voted or after Seconds (at least 20). Without a game
	 * id it is the old countdown back to the lobby.
	 */
	void ReturnToLobbyIn(float Seconds);

	/** Server, from UDCCWalletComponent::Server_ArcadeVote. Changing your mind is allowed. */
	void CastVote(APlayerController* PC, bool bPlayAgain);

	/** The end-of-round choice is up. The HUD shows the vote buttons while this is true. */
	UPROPERTY(Replicated)
	bool bRoundOver = false;
	/** Resume state: read once from the continue slot when this level opened with ?Resume=1. */
	DCCContinue::FState ResumeState;
	bool bResumeChecked = false;
	bool bResuming = false;
	double ResumeStartedAt = -1.0;
	TSet<FString> ResumePlaced;
	void TickResume();

	UPROPERTY(Replicated)
	int32 SecondsToDecide = 0;

	UPROPERTY(Replicated)
	int32 VotesAgain = 0;

	UPROPERTY(Replicated)
	int32 VotesDen = 0;

	UPROPERTY(Replicated)
	int32 VotersExpected = 0;

	/** A boss bar across the screen (2026-11-15, Gate Run's Gatekeeper). Empty name or health below 0 hides it. */
	UPROPERTY(Replicated)
	FString BossName;
	UPROPERTY(Replicated)
	float BossHealth = -1.0f;

	/** Latest Safe Room headlines, newest first. The server fills this. The wall TVs read it. */
	UPROPERTY(Replicated)
	TArray<FString> NewsLines;

	/** Server. Keeps the newest 10 lines and mirrors them to Saved/TVNews.json through DCCNews::Post. */
	void AddNews(const FString& Line);

	/** What the HUD shows in this game (2026-11-13: only what players need). */
	virtual bool ShowsHealth() const { return true; }
	/** Weapons and other hand-held gear are drawn. On everywhere since 2026-11-15 (Zoe: "we don't need to hide weapons
	 *  anymore. I just didn't want them distracting in the beginning"). A game can still return false to hide them. */
	virtual bool ShowsHeldGear() const { return true; }
	/** The skill hotbar, stamina and the climbing-kit panel. */
	virtual bool ShowsClimbHud() const { return false; }
	/** Gear flight (the Supercan) is allowed here. The climbing games say no: flying up the mountain is not climbing it. */
	virtual bool AllowsFlight() const { return true; }
	/** Combat games put the crawler's newest spells on the belt (2026-11-22). Gate Run does. */
	virtual bool ShowsSpellBelt() const { return false; }

	/** Keep the full status panel up for the whole round. Other games fold to alert lines after a minute. */
	virtual bool KeepsStatusPanel() const { return false; }

	/** Server: a player who died has just been given a new body. Fourteener moves them to their checkpoint. */
	virtual void OnRespawned(APlayerController* PC) {}
	/** Server: a crawler's spray tag (DCCSpray) went up at At. A game can make a spot mean something. */
	virtual void OnTagged(class ADCCCharacterBase* Painter, const FVector& At) {}
	/** A character's sound (an attack, a hit) played at At. Dead Air logs them for its reel (2026-11-22). Every machine. */
	virtual void OnWorldSound(class USoundBase* Sound, const FVector& At) {}
	/** Tell the arena in WorldContext's world, if there is one, that Sound played at At. */
	static void NoteWorldSound(const UObject* WorldContext, class USoundBase* Sound, const FVector& At);
	/** Every machine: Attacker swung at Target (bHit: it landed). Dead Air gives its monsters a voice (2026-11-22). */
	virtual void OnAttackSeen(class ADCCCharacterBase* Attacker, class ADCCCharacterBase* Target, bool bHit) {}
	static void NoteAttack(class ADCCCharacterBase* Attacker, class ADCCCharacterBase* Target, bool bHit);

	/** This game's id in DCCArcade::Games() ("Climb"...), for PLAY AGAIN. None for the lobby and the front door. */
	virtual FName GetGameId() const { return NAME_None; }
	/**
	 * Server. Which place this crawler is in, for Perception (UDCCSkillComponent::NoticePlace): a stable id, and a short
	 * name to show the first time. The default is "this game"; an arena with real places in it overrides this.
	 */
	virtual FName PlaceFor(const class ADCCCharacterBase* Who, FString& OutLabel) const;
	/** How to play, in one line, shown once per session as the game starts (the HUD's DrawArcadeTip). */
	virtual FString GetTip() const { return FString(); }
	/**
	 * The boss battle HUD's feed (Arcade/DCCBossPanel.h, drawn by UI/DCCHUD_Boss.cpp): fill Out and return true while a boss
	 * fight is on for this viewer. The default turns BossName and BossHealth (Siege's wall) into a plain panel, so every game
	 * that already had a boss bar gets the new look; a game with a real fight overrides this.
	 */
	virtual bool GetBossPanel(const AActor* Viewer, FDCCBossPanel& Out) const;
	/** The live chat (Arcade/DCCAudience, 2026-12-04): how close this viewer is to a boss fight that has not started, 0..1 (1 at its
	 *  door), and that boss's name. Chat gets louder and more nervous as it climbs. 0 when no boss is ahead. */
	virtual float BossNearness(const AActor* Viewer, FString& OutBoss) const { return 0.0f; }
	/** The live chat: false when the arena's boss bar is something the crawlers defend (Siege's wall), so chat never cheers it down. */
	virtual bool BossBarIsEnemy() const { return true; }

	/** Client and server. True when E should talk to this arena instead of the room. */
	virtual bool CanUse(const class ADCCCharacterBase* Who) const { return false; }
	/** Server. The player pressed E on something this arena owns. */
	virtual void Use(class ADCCCharacterBase* Who) {}
	/** The Safe Room (the Den) and the front door: nothing in them can be damaged, by anyone, by anything (2026-11-30). */
	virtual bool IsHarmless() const { return false; }
	/** The same, for one spot: a room inside a game (the mine's Safe Room). Defaults to the whole arena's answer. */
	virtual bool IsHarmlessAt(const FVector& World) const { return IsHarmless(); }
	/** Server: an NPC crawler joined somebody's party (2026-12-03). Drop them from every list this game steers them by. */
	virtual void ReleaseFollower(class ADCCCharacterBase* Who) {}

	// ---- Continue the crawl (Session/DCCContinue) ----------------------------------------------------------------------
	/** True while this game's round can be left for the Safe Room and picked up again. */
	virtual bool CanContinueLater() const { return false; }
	virtual FName ContinueGameId() const { return NAME_None; }
	/** Seconds the round has run, saved so the clock carries on. */
	virtual double ContinueElapsed() const { return 0.0; }
	/** Server. Writes the continue slot if this game can be continued. */
	bool SaveContinue();
	/** True when this level was opened by CONTINUE THE CRAWL; the saved state is read once and kept. */
	bool IsResuming();
	double ResumeElapsed() const { return ResumeState.Elapsed; }
	/** True only while these two players are the live pair in an arena duel. */
	virtual bool PlayersMayFight(const class ADCCCharacterBase* A, const class ADCCCharacterBase* B) const { return false; }
	/** The rooms' walking grid, for characters that cannot use a navmesh here (Gate Run, Dead Air). */
	virtual class UDCCDungeonGrid* GetChaseGrid() const { return nullptr; }

	/**
	 * Runtime navmesh (2026-11-22). A few seconds after the arena is built, and again while it grows (the Gate dungeon
	 * arrives with its seed), the server wraps the arena's own geometry in navmesh bounds and the navigation system
	 * builds a mesh over it. The driving games say no: their maps are huge and their AI drive.
	 */
	virtual bool WantsNavmesh() const { return true; }
	/** Server: measure the arena's geometry and (re)register navmesh bounds around it. Called on a timer. */
	void UpdateNavBounds();

protected:
	/** Server, before the PlayerStarts are placed (a seed, say, that decides where they go). */
	virtual void PrepareServer() {}
	virtual void BuildLocal() {}
	virtual void ServerBegin() {}
	virtual void ServerTick(float DeltaSeconds) {}
	virtual void ClientTick(float DeltaSeconds) {}
	virtual void GetStartTransforms(TArray<FTransform>& Out) const;

	struct FSky
	{
		float SunPitch = -40.0f;
		float SunIntensity = 8.0f;
		FLinearColor SunColour = FLinearColor::White;
		float SkyIntensity = 1.0f;
		FLinearColor FogColour = FLinearColor(0.45f, 0.55f, 0.7f);
		float FogDensity = 0.01f;
		/** Metres-ish before the haze starts. 0 leaves the fog as it was. Fourteener sets this so the climb stays clear. */
		float FogStart = 0.0f;
		/**
		 * Character shade correction (2026-11-14, Zoe: characters "look like washed out grayscale characters because
		 * they are so much brighter and fluorescent than their surroundings"). Every character in the arena gets
		 * M_CharacterShade as an overlay: it multiplies them darker and toward the scene's own colour, sparing the edges.
		 * Negative means automatic: the darker the scene (SunIntensity), the stronger the blend; tint and rim come
		 * from FogColour. 0 turns it off.
		 */
		float ShadeStrength = -1.0f;
		float ShadeRimStrength = -1.0f;
	};
	virtual FSky GetSky() const { return FSky(); }

	// Local, non-replicated building blocks.
	/** bCollide false for scenery nothing should ever bump into (cheaper, too). */
	AActor* Block(const FVector& Center, const FVector& Size, const FLinearColor& Colour, float Yaw = 0.0f, bool bCollide = true);

	/**
	 * A real model from the installed packs (2026-11-13), e.g. "/Game/Viking_village/Meshes/Architecture/SM_Cabin_01".
	 * Base is where the bottom middle of the model goes. Fit is the box to fit it in: components left at 0 are
	 * ignored, and the model keeps its proportions (the smallest ratio wins) unless bStretch, which fits each axis.
	 * Fit all zero keeps the model's own size, times Scale. Returns null (and logs) if the mesh is missing, so a
	 * pack that is not installed costs decoration, never a crash.
	 */
	AActor* Prop(const TCHAR* MeshPath, const FVector& Base, float Yaw, const FVector& Fit, bool bCollide = false,
		bool bStretch = false, float Scale = 1.0f);

	/** Swaps the material on something Block/Shape/Prop made, e.g. a rock material on the mountain. */
	static void Paint(AActor* Actor, const TCHAR* MaterialPath);
	/**
	 * Paint, with the material's "Tile" scaled to the block's size (2026-12-05, Zoe's "giant gray blocks"). Paint stretches
	 * the texture once across each face, so a 9 m rock ledge showed one blurred texture and read as a plain grey box, and
	 * the tall walls streaked. Here the texture repeats about every PatchCm. A material with no Tile parameter is painted
	 * as Paint does.
	 */
	static void PaintTiled(AActor* Actor, const TCHAR* MaterialPath, float PatchCm = 500.0f);
	/**
	 * A painted slab built from Patch-sized blocks (2026-11-21). Paint stretches a texture once across the whole cube,
	 * so one big floor showed a single tile blown up to the size of a room. Patches make it repeat at its real scale.
	 * Splits along X and Y, and along Z too when bSplitZ (walls and towers).
	 */
	void TiledBlock(const FVector& Center, const FVector& Size, const FLinearColor& Colour, const TCHAR* MaterialPath, float Patch,
		bool bCollide = true, bool bSplitZ = false);

	/** Like Block, for any engine basic shape ("Cylinder", "Cone", "Sphere", "Cube"), with full rotation. */
	AActor* Shape(const TCHAR* ShapeName, const FVector& Center, const FVector& Size, const FLinearColor& Colour,
		const FRotator& Rotation = FRotator::ZeroRotator, bool bCollide = true);
	/** World text. Mounted on a dark board behind it unless bBoard is false (2026-11-16, Zoe: text floating in the air read as
	 *  amateurish); pass false only for text that is painted onto a surface the caller places it flush against. */
	class ATextRenderActor* Sign(const FVector& Location, float Yaw, const FString& Text, const FColor& Colour, float Size, bool bBoard = true);
	void Light(const FVector& Location, const FLinearColor& Colour, float Intensity, float Radius);
	/** A looping Niagara effect, local like Light (2026-12-05, the graphics pass: real fire in place of glowing cones), e.g.
	 *  "/Game/ElderboomVillage/Particles/NS_Fire_Small_Simple". Null (and logged) if the system is missing. */
	class UNiagaraComponent* Flame(const TCHAR* SystemPath, const FVector& Location, float Scale = 1.0f);
	/** Local: a box where the camera's exposure drops by ExposureBias stops (negative: darker) and bloom rises, so lamps and
	 *  glowing things carry the light. For caverns and tunnels under an open sky (2026-11-30, the Center and the mine). */
	void Gloom(const FBox& Box, float ExposureBias, float Bloom, float Vignette, float Priority = 1.0f);
	/** The same, with the exposure pinned to an EV100 read from a console variable (Kind 0 DCC.CenterExposure, 1 DCC.MineExposure),
	 *  so a dark place stays dark instead of auto exposure brightening it back up. Changing the variable updates it live. */
	/** How many local actors have been built so far (a mark for CastShadowsSince). */
	int32 LocalMark() const { return BlockSink ? BlockSink->Num() : LocalActors.Num(); }
	/** Turn shadows on for every block built since Mark. Blocks cast none by default (cheap, and fine in the open); a roof or
	 *  the rock round a tunnel must, or the sun shines straight through it (2026-11-30, the Center was lit like noon). */
	void CastShadowsSince(int32 Mark);
	void GloomPinned(const FBox& Box, int32 Kind, float Bloom, float Vignette, float Priority = 1.0f);
	/** Local: a fog volume (an ellipsoid with these radii) of this colour and density, glowing faintly with Emissive. */
	void Haze(const FVector& Center, const FVector& Radii, const FLinearColor& Albedo, float Density, const FLinearColor& Emissive);
	void DestroyLocal(TArray<TObjectPtr<AActor>>& Actors);

	/** Every connected player controller (server). */
	void GetPlayers(TArray<APlayerController*>& Out) const;

	double ServerTime() const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> LocalActors;

	/** The navmesh bounds volumes this arena spawned (UpdateNavBounds), and what they cover. Server. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> NavVolumes;
	FBox NavBox = FBox(ForceInit);
	int32 NavChecks = 0;
	FTimerHandle NavTimer;

	/** This machine's character shade (see FSky::ShadeStrength), shared by every character. */
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> CharacterShade;
	float NextShadeCheck = 0.0f;
	double NextPlaceCheck = 0.0;
	void ApplyCharacterShade();

	/** Blocks spawned by Block() land here unless redirected (Neon streams its own). */
	TArray<TObjectPtr<AActor>>* BlockSink = nullptr;

private:
	void SetupSky();

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> ShapeMaterial;

	double ReturnAt = -1.0;
	bool bTravelling = false;

	TMap<TWeakObjectPtr<APlayerController>, bool> RoundVotes;
	void TickRoundOver();

	/** Players without a pawn (died) since when; they respawn at a start after a few seconds. */
	TMap<TWeakObjectPtr<APlayerController>, double> NoPawnSince;
};

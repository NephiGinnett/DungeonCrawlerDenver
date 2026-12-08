#pragma once

#include "CoreMinimal.h"
#include "Arcade/DCCArcadeArena.h"
#include "DCCArcadeGames.generated.h"

class ADCCRover;
class APlayerState;

/**
 * The voting Den (2026-11-13). Players call it the Safe Room and stand on a game's pad to vote.
 * Kept in the build. The game sends everyone to ADCCDescentDen instead. Open this one with
 * DCC.Arcade VotingDen.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCArcadeLobby : public ADCCArcadeArena
{
	friend class FDCCDenDecor; // Arcade/DCCDenDecor.cpp: each vote pad dressed as its game
	GENERATED_BODY()
public:
	virtual bool IsHarmless() const override { return true; } // the Safe Room
	/** Harmless everywhere but the Training Grounds' dummy line and sparring pit (2026-12-06, Arcade/DCCTraining.h). */
	virtual bool IsHarmlessAt(const FVector& World) const override;
protected:
	virtual void BuildLocal() override;
	virtual void ServerBegin() override;
	virtual void ServerTick(float DeltaSeconds) override;
	virtual void ClientTick(float DeltaSeconds) override;
	virtual void GetStartTransforms(TArray<FTransform>& Out) const override;
	virtual FSky GetSky() const override;
public:
	/** Nothing can hurt you in the Den, so no health bar; except in the Training Grounds, which has a fight in it. */
	virtual bool ShowsHealth() const override;
	/** The Supercan's fight (Arcade/DCCSupercanFight.h), when one is on. */
	virtual bool GetBossPanel(const AActor* Viewer, FDCCBossPanel& Out) const override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** False on the Safe Room players enter. The vote pads stay on this class. */
	virtual bool UsesVotePads() const { return true; }
	/** The one pad on the Safe Room, in the middle of where the vote row used to be. */
	FVector DungeonDoorCenter() const { return GetActorLocation() + FVector(0.0f, 900.0f, 0.0f); }
	// --- Workbenches and the food station (2026-11-30, Arcade/DCCDenBenches.cpp) ---------------------------------------
	/** Built benches, a bit each (DCCCrafting::EBench order). Saved with the Den. */
	UPROPERTY(Replicated)
	uint8 BenchMask = 0;
	FVector BenchCenter(int32 Index) const;
	FVector FoodStationCenter() const;
	int32 BenchNear(const class ADCCCharacterBase* Who) const;
	bool NearFoodStation(const class ADCCCharacterBase* Who) const;
	virtual bool CanUse(const class ADCCCharacterBase* Who) const override;
	virtual void Use(class ADCCCharacterBase* Who) override;
	void RefreshBenches();
	void BuildFoodStation();
	TArray<TObjectPtr<AActor>> BenchActors[3];
	uint8 BenchesDrawnMask = 0;
	bool bBenchesDrawn = false;

	/** THE SUGGESTION BOX (2026-12-03, Arcade/DCCFeatureVote.h): a board on the Safe Room's west side; press E at it. Safe Room only. */
	FVector FeatureBoothCenter() const { return GetActorLocation() + FVector(-3400.0f, 1050.0f, 0.0f); }
	/** Votes for each option, in DCCFeatureVote::Options() order, over every profile on the host. */
	UPROPERTY(Replicated)
	TArray<int32> FeatureVoteCounts;
	/** Who voted for each option (comma-separated account names), in Options() order. Shown on the vote screen. */
	UPROPERTY(Replicated)
	TArray<FString> FeatureVoters;
	/** Where to stand to use the board: in front of it, beside the ballot box. */
	FVector FeatureSignSpot() const { return FeatureBoothCenter() + FVector(0.0f, 300.0f, 0.0f); }
	/** Close enough to the board for E to open the vote screen (Safe Room only). */
	bool NearFeatureSign(const class ADCCCharacterBase* Who) const;

	/** CONTINUE THE CRAWL (2026-11-30): beside the World Dungeon door. Stand on it to go back where the last crawl left off. */
	FVector ContinueDoorCenter() const { return GetActorLocation() + FVector(1100.0f, 900.0f, 0.0f); }

	/** The vote strip (2026-11-16, Zoe: "just add a small logo for each game and the number of players underneath"):
	 *  players standing on each game's pad, in DCCArcade::Games() order. */
	UPROPERTY(Replicated)
	TArray<uint8> PadVotes;
	/** Each game's record ("Zoe 5,480 views"), shown on its pad's board rather than in a long list on screen. */
	UPROPERTY(Replicated)
	TArray<FString> PadRecords;
	/** "Starting Dead Air in 12 s (3 of 4 voted)", or empty. */
	UPROPERTY(Replicated)
	FString CountdownLine;
	/** The game with the most players on its pad, or -1 when nobody is on one. */
	UPROPERTY(Replicated)
	int32 LeadingPad = -1;
	/** Someone is standing on a game's pad right now (this machine's own view, so it is instant): the HUD's vote
	 *  strip comes down while this is true and rolls back up when it is not. */
	bool IsSomeoneOnAPad() const { return bSomeoneOnPad; }

	// --- The summoning tubes (2026-11-17, Arcade/DCCSummons.h) -------------------------------------------------
	static constexpr int32 TubeCount = 4;
	FVector TubeCenter(int32 Tube) const { return GetActorLocation() + FVector((Tube - (TubeCount - 1) * 0.5f) * 600.0f, -1450.0f, 0.0f); }
	/** Front and to the right of its tube, so whoever stands there watches the tube rather than standing in front of it. */
	FVector PodiumCenter(int32 Tube) const { return TubeCenter(Tube) + FVector(250.0f, 300.0f, 0.0f); }
	/** The podium a crawler at Location is standing at, or -1. */
	int32 PodiumNear(const FVector& Location) const;
	/** Which way a friend walks out of Tube: through the cut-out in the glass, toward the room. */
	FVector TubeExit(int32 Tube) const { return FVector(0.0f, 1.0f, 0.0f); }
	/** Server: light Tube for a pull of this rarity. False while it is still busy with the last one, unless bForce
	 *  (the gacha ad lights the same tube again before the last pull has finished). */
	bool StartTube(int32 Tube, uint8 Tier, bool bForce = false);
	bool IsTubeBusy(int32 Tube) const;
	/** Each friend's rarity, in DCCSession::Roster() order (the podium's odds table). */
	UPROPERTY(Replicated)
	TArray<uint8> FriendTiers;
	/** When each tube last lit (server time; 0 = never) and the rarity it lit for. */
	UPROPERTY(Replicated)
	TArray<double> TubeStarted;
	UPROPERTY(Replicated)
	TArray<uint8> TubeTiers;
private:
	void BuildTubes();
	void TickTubes();
	/** Local: each tube's light and its energy beam. */
	TArray<TWeakObjectPtr<class UPointLightComponent>> TubeLights;
	TArray<TWeakObjectPtr<AActor>> TubeBeams;
	TArray<FVector> TubeBeamScale;
	double NextTiersAt = 0.0;
	FVector PadCenter(int32 Index) const;
	/** The prize counter: stand on it and the Den shop opens (on your machine only). */
	FVector ShopPadCenter() const { return GetActorLocation() + FVector(2000.0f, -1050.0f, 0.0f); }
	/** The Chop Shop (2026-11-14): the same counter screen, opened on its upgrades tab. */
	FVector ChopPadCenter() const { return GetActorLocation() + FVector(-2000.0f, -1050.0f, 0.0f); }
	/** South doorway, east of the prize counter. The middle of that wall is the FIAT tubes. */
	FVector OtherRoomDoorCenter() const { return GetActorLocation() + FVector(3600.0f, -1380.0f, 0.0f); }
	/** PRIMETIME (Arcade/DCCTalkShowHost, 2026-11-23): Hiss Cranson's stage at the west end of the room, facing east. */
	FVector TalkShowCenter() const;
	void BuildTalkShow();
	void TickTalkShow();
	TWeakObjectPtr<class ATextRenderActor> FameBoard;
	double NextBoardAt = 0.0;
	bool bWasOnShopPad = false;
	/** The Den's music (2026-11-16): our songs in turn, quiet. Silent inside Casino Cascade. Local. */
	TWeakObjectPtr<class UAudioComponent> DenSong;
	double NextDenSong = 0.0;
	int32 DenSongIndex = -1;
	/** Casino Cascade's own track. Plays only while the local pawn is in the pit. */
	TWeakObjectPtr<class UAudioComponent> CasinoSong;
	bool bLoggedDenVolume = false;
	bool bCasinoSongWarned = false;
	bool bWasOnChopPad = false;
	double NextTallyAt = 0.0;
	TWeakObjectPtr<class ATextRenderActor> TallySign;
	FString TallyShown;
	void BuildFeatureBooth();
	double CountdownEndsAt = -1.0;
	bool bAllVotedCountdown = false;
	/** When a locked pad last told this player to step off. */
	TMap<TWeakObjectPtr<APlayerState>, double> LockedToldAt;
	bool bLeaving = false;
	/** Which doorway owns the countdown. 0 none, 1 the World Dungeon, 2 the old lobby, 3 back to the Safe Room. */
	int32 LeavingFor = 0;
	float RefreshTimer = 0.0f;
	/** The pads press down under whoever stands on them (2026-11-16, Zoe: "make it so that the platforms depress when
	 *  you stand on them"). Each pad and the dressing lying on it, with where each started; how far each is pressed. */
	TArray<TWeakObjectPtr<AActor>> PadTops;
	TArray<TArray<TPair<TWeakObjectPtr<AActor>, FVector>>> PadRiders;
	TArray<float> PadSink;
	bool bSomeoneOnPad = false;
	void TickPads(float DeltaSeconds);
	/** Safe Room only. Standing on the gold pad takes the party into the World Dungeon. */
	void TickDungeonDoor();
	/** Server: who has jumped into the World Dungeon's ring, and when (2026-12-06, Zoe: run into the portal; all within 3 s
	 *  is the "Cannonball!" achievement). A jumper is hidden and held until the party goes. */
	TMap<TWeakObjectPtr<APlayerState>, double> PortalJumped;
	void PortalJump(class ACharacter* Body, APlayerState* PS);
	bool bPortalAllIn = false;
	/** The south doorway, in both rooms. */
	void BuildOtherRoomDoor();
	/** Shared 20 s / 5 s countdown for a doorway. Choice 0 clears it. */
	void TickDoorChoice(int32 Choice, int32 Standing, int32 Present, const TCHAR* Line, FName TravelId);
	/** The record line on each pad's board (local), and what it last said. */
	TArray<TWeakObjectPtr<class ATextRenderActor>> RecordSigns;
	TArray<FString> RecordShown;
};

/**
 * The Safe Room players enter (2026-11-27). Same room as the voting Den: casino, prize counter,
 * Chop Shop, summoning tubes and Hiss. No minigame pads. One door reads ENTER THE WORLD DUNGEON.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCDescentDen : public ADCCArcadeLobby
{
	GENERATED_BODY()
public:
	virtual bool UsesVotePads() const override { return false; }
};

/** A falling rock in Fourteener. Replicated as where and when, so every machine draws the same fall. */
USTRUCT()
struct FDCCRockfall
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Id = 0;

	UPROPERTY()
	FVector Start = FVector::ZeroVector;

	/** Server clock. Before it, the rock sits at the top glowing (the warning); after it, it falls. */
	UPROPERTY()
	double StartTime = 0.0;

	/** Where it comes to rest: a ledge, High Camp, or the ground. */
	UPROPERTY()
	float StopZ = 0.0f;
};

/**
 * Fourteener: co-op climbing up a peak, starting from Fort Tiner, the base camp
 * at its foot (2026-11-13).
 *
 * The mountain: a wide lower block (to High Camp, halfway) and a narrow upper
 * block (to the summit). Four faces, two kinds of route:
 *   - the EXPRESS face (toward the fort): ledges only every 12 m, no ice, and it
 *     takes twice the rockfall. Fast and exposed.
 *   - the three SWITCHBACK faces: a ledge every 6 m, but icy patches.
 * High Camp (the shelf where the mountain narrows) is a checkpoint: die above
 * it and you come back there.
 *
 * Hazards: rockfall (a glowing rock at the top for 1.5 s, then it falls, and
 * ledges stop it, so they are shelter), gusts (warned, then three times the
 * climbing stamina cost on one face for a few seconds), and ice (twice the cost).
 *
 * Co-op: stand on a ledge above a climbing teammate and they are ROPED IN
 * (cheaper climbing, no fall damage, points for you). Two or more resting on
 * the same ledge for a few seconds PITCH A CAMP: faster rest there, and it
 * becomes everyone's respawn point.
 *
 * Rewards are gold, paid the moment they are earned (2026-12-05; they were points that became tickets at the end).
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCArcadeClimb : public ADCCArcadeArena
{
	GENERATED_BODY()
public:
	virtual FName GetGameId() const override { return TEXT("Climb"); }
	virtual FString GetTip() const override { return TEXT("Press 1 for Climbing, then hold left mouse on a wall to climb. Let go to drop."); }

	// ---- The first floor's opening: Hiss, the mountain, the crowd (Arcade/DCCMountainIntro.cpp, 2026-11-30) ----
	/** Server clock when it started (-1: none this round), and how long it runs (from Hiss's recordings). */
	UPROPERTY(Replicated)
	double IntroStartedAt = -1.0;
	UPROPERTY(Replicated)
	float IntroSeconds = 0.0f;
	bool IsIntroRunning() const;
	/** Skipping (2026-11-30, Zoe: "let players hold space during hiss's cutscene at the start to skip through it"): holding
	 *  SPACE for a second votes to skip; it ends once every crawler in the round has voted (at once, playing alone).
	 *  2026-12-04: ENTER now, and the host alone or half the party is enough. */
	UPROPERTY(Replicated)
	int32 IntroSkipVotes = 0;
	UPROPERTY(Replicated)
	int32 IntroSkipNeeded = 0;
	/** Server: a crawler asked to skip (from UDCCWalletComponent::Server_SkipIntro). */
	void VoteSkipIntro(class APlayerState* Who);
	TSet<FString> IntroSkippers;
	/** Local: how long SPACE has been held (seconds), and whether this machine has voted. */
	float IntroSkipHold = 0.0f;
	bool bIntroSkipSent = false;
	static constexpr float IntroSkipHoldSeconds = 1.0f;
	double IntroEndsAt() const { return IntroStartedAt + IntroSeconds; }
	/** Seconds of the intro left, for the HUD's countdown. */
	double IntroSecondsLeft() const { return IntroEndsAt() - ServerTime(); }
	/** The whole intro's length: each shot as long as its voice line (at least a few seconds). */
	static float IntroLength();
	/** Local, for the HUD: the line being said, the letterbox (0..1), the FLOOR ONE card (0..1). */
	FString IntroSubtitle;
	float IntroBars = 0.0f;
	float IntroCardAlpha = 0.0f;
	void TickIntroClient(float DeltaSeconds);
	void TickIntroServer();
	/** The loading screen before the intro (2026-12-06, Zoe): the server holds the intro's start (pushes IntroStartedAt on)
	 *  until every machine says its shaders and textures are ready, or 25 s pass. Clients show a card meanwhile. */
	bool IsIntroLoading() const { return IntroStartedAt >= 0.0 && ServerTime() < IntroStartedAt; }
	void IntroReady(class APlayerState* Who);
	void TickIntroLoad();
	bool bIntroLoadWait = false;
	double IntroLoadSince = 0.0;
	TSet<FString> IntroReadyNames;
	/** Local: this machine's loading state, for the card, and whether it told the server. */
	bool bIntroReadySent = false;
	double IntroLocalLoadSince = -1.0;
	int32 IntroShadersLeft = 0;
	int32 IntroTexturesLeft = 0;
	void BuildIntroStudio();
	int32 IntroShot = -1;
	bool bIntroLocked = false;
	bool bIntroStudioBuilt = false;
	bool bIntroEnded = false;
	TWeakObjectPtr<class ACameraActor> IntroCam;
	TWeakObjectPtr<AActor> IntroHiss;
	TWeakObjectPtr<class UAudioComponent> IntroVoice;
	/** Where Hiss stands in the studio, and the way he faces (the camera's side). Set when the Studio set is in. */
	FVector IntroStudioSpot = FVector::ZeroVector;
	FVector IntroStudioFace = FVector(1, 0, 0);
	/** The studio set, and what we placed in it. Shown only in the studio shots and unloaded after the intro (2026-12-06:
	 *  seen from the summit it was a grey box floating in the haze). */
	TWeakObjectPtr<class ULevelStreamingDynamic> IntroStudioSet;
	TArray<TWeakObjectPtr<AActor>> IntroStudioExtras;
	int8 IntroStudioShown = -1;
	void ShowIntroStudio(bool bShow, bool bUnload = false);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnRespawned(APlayerController* PC) override;
	virtual bool ShowsClimbHud() const override { return true; }
	virtual bool AllowsFlight() const override { return false; }
	/** A tag in the top tenth of the mountain: an achievement, once a round each. */
	virtual void OnTagged(class ADCCCharacterBase* Painter, const FVector& At) override;
	TSet<FString> SummitTaggers;

	/** Server: hand a Fourteener item (DCCClimbItems) to a crawler. */
	void GiveItem(class ADCCCharacterBase* Crawler, FName ItemId, bool bQuiet);
	/** Server: the outfitter's crate. One of every tool and boost, then the same notice the crate shows. */
	void GiveFullKit(class ADCCCharacterBase* Crawler);
	/** Server: use the tool the belt selected (UseToolId sets which one first). */
	void UseTool(class ADCCCharacterBase* Crawler);
	/** Server: the belt grappling hook (DCCChopShop::Grapple). Always there; winds back in after use. */
	void BeltGrapple(class ADCCCharacterBase* Crawler);
	/** Server: yank a climbing crawler up the wall by Reach (stops at a ledge). False if they are not on a wall. */
	bool GrappleUp(class ADCCCharacterBase* Crawler, float Reach);
	TMap<TWeakObjectPtr<APlayerState>, double> GrappleReadyAt;
	/** Server: use this particular tool. The belt calls this. */
	void UseToolId(class ADCCCharacterBase* Crawler, FName ToolId);
	/** Fort Tiner's Trading Post (2026-11-15): stand on its pad to buy climbing kit with tickets. */
	FVector TradingPostPad() const { return FortCenter() + FVector(250.0f, 1200.0f - 330.0f - 420.0f, 0.0f); }
	/** Ma Ore's bar in front of the Trading Post (2026-12-05): its middle, turned to face the campfire. */
	FTransform TradingPostBar() const;
	bool IsAtTradingPost(const FVector& Location) const { return FVector::Dist2D(Location, TradingPostPad()) < 700.0f && FMath::Abs(Location.Z - TradingPostPad().Z) < 500.0f; }

	/**
	 * The Mountain's eruption (2026-11-28, the first cut of NARROW_THE_BASE's Floor 1). Server: someone pressed the Big
	 * Red Button on the summit (Who null: a rival crew, at 18:00 if nobody else has). From then the lava comes down the
	 * outside of the mountain; the three doors shelter you until each one floods.
	 */
	void PressButton(APlayerState* Who, const FString& Name);
	double GetButtonPressedAt() const { return ButtonPressedAt; }
	/** The button has been pressed. (A time, not a sign: the dev skip can push the press time below zero.) */
	bool IsErupting() const { return ButtonPressedAt > -1.0e8; }
	/** Dev (DCC.Mountain): move the eruption clock on, and a door's pad for standing a crawler on it. */
	void DebugSkipEruption(float Seconds) { if (IsErupting()) { ButtonPressedAt -= Seconds; } }
	FVector DebugGatePad(int32 Gate) const { return GatePad(Gate); }
	static float DebugTopZ() { return TopZ; }
	/** Dev: a spot in a mine corridor, as a world transform. Spot 0 the mouth, 1..N a level's stope, 8 in the cage, 9 the cage stop. */
	FTransform DebugMineSpot(int32 Gate, int32 Spot) const;
	/** Dev: a rival crew takes this corridor's cage stop now, eruption or not. */
	void DebugMineCrew(int32 Gate, int32 Size = 0);
	int32 DebugCrewSize = 0;
	/** Dev: that corridor's monsters (not its crew) are gone, and will not come back this round. */
	void DebugClearMineFoes(int32 Gate);
	/** E at a cage stop a crew holds: opens the talk panel (Intimidate, Persuade, Bribe). Distance only, so it works on clients. */
	virtual bool CanUse(const class ADCCCharacterBase* Who) const override;
	virtual void Use(class ADCCCharacterBase* Who) override;
	/** Server (UDCCWalletComponent::Server_MineTalk): 0 intimidate (Strength), 1 persuade (Charisma), 2 bribe (round points). */
	void MineTalk(class ADCCCharacterBase* Who, uint8 Choice);
	/** For the HUD: the cage stop this crawler stands at (-1 none), and whether a crew there still means to ride first. */
	int32 MineGateAtStop(const class ADCCCharacterBase* Who) const;
	bool MineCrewHolds(int32 Gate) const { const uint8 B = uint8(1 << Gate); return (MineCrewMask & B) && !(MineCrewAngry & B) && !(MineCrewYield & B); }
	FString MineCrewName(int32 Gate) const;
	static int32 MineTalkDC(int32 Gate);
	static int32 MineBribe(int32 Gate);
	static constexpr int32 MineCageCapacity = 6;

	/**
	 * The cage (2026-11-29, Zoe: "there's only one cage, and it doesn't even start until someone makes it to the top ...
	 * The elevator starts at the top, plummets to the bottom safely, with doors closed. Then, it raises, with doors
	 * opening on every floor to let crawlers in / let them attack you or if you're too late, let the lava in. Hiss can
	 * announce all of this like it's a game show"). One car in the central shaft on a fixed loop that every machine works
	 * out from the replicated start time: parked at the summit until a crawler stands in it for 2 s (or the rival crew
	 * reaches the top at 18:00); then down to the Junction with its bars shut, and up again with them open, docking at
	 * Lucky Tuesday, High Camp, Upper Workings and the summit, then down again. Six to a cage. Arcade/DCCMountainMine.cpp.
	 */
	struct FCageNow
	{
		float Z = 0.0f;          // the car's floor, local to the mountain
		bool bRunning = false;
		bool bClosed = false;    // bars shut: the drop
		int32 Dock = 4;          // 0..2 a mine stop, 3 the Junction, 4 the summit; -1 moving
		int32 Leg = -1;          // which leg since the start (a new number every leg, lap after lap)
		float LegT = 0.0f;       // seconds into this leg
		float LegLen = 0.0f;
		bool bLavaIn = false;    // docked at a flooded stop with its gate open
		bool bGoingUp = false;
	};
	FCageNow CageNow() const;
	/** Is this actor standing in the cage (every machine). */
	bool IsCageRider(const AActor* Who) const;
	/** Every machine, for the HUD (2026-12-03, Zoe: "elevator seat indicator, 1/6 green ... 6/6 red"): crawlers on their feet in
	 *  the cage, and whether this actor is in it or standing at the shaft beside it (so the count shows before boarding). */
	int32 CageSeatsTaken() const;
	bool NearCage(const AActor* Who) const;
	/** Is there a cage at all (a Mountain run, not a plain Fourteener). */
	bool CageInService() const;
	/** Is the stop's gate open (the cage docked there, or passing it on the way up). */
	bool StopGateOpen(int32 Gate, const FCageNow& Cage) const;
	static float StopZ(int32 Gate);
	/**
	 * THE CENTER (2026-11-29, Arcade/DCCMountainCenter.cpp). Below the Junction: a cavern with the Red Rock Resinator, a red rock
	 * golem boss, and four smaller golems. They are rooted. Every so often they CHANNEL: a hum that hurts everything inside the
	 * red rings round them, shakes the screen, and makes the lava come in three times as fast. The team breaks a channel by
	 * hitting its golem hard enough while it runs. The lava fills four channels along the walls, then floods in from the edges
	 * toward the island under the boss. The stairs are a plate in the Junction. An old miner's skeleton has a pack of dynamite
	 * and a note that says what the golems are weak to.
	 */
	static constexpr float CenterZ = -6000.0f;       // the cavern's floor, local to the mountain's centre
	static constexpr float CenterHalf = 3500.0f;     // half its width
	static constexpr float CenterIsland = 700.0f;    // half the island under the boss: the lava stops here
	/** Dev: go down and start the fight; channel now; hit the boss with fire; read the miner's note. */
	void DebugCenter(class ADCCCharacterBase* Who, int32 Spot = 0);
	void DebugCenterChannel();
	void DebugCenterLava(float Seconds) { CenterLavaClock += Seconds; }
	void DebugCenterHurt(int32 Amount, uint8 DamageType);
	void DebugCenterBrief(class ADCCCharacterBase* Who);
	/** How hard the hum shakes this viewer's screen, 0..1. Every machine. */
	float CenterShimmerFor(const AActor* Viewer) const;
	/** The same, for any Resinator hum this viewer is near: the Center's, or the hidden boss's in his grotto. */
	float HumShimmerFor(const AActor* Viewer) const;
	/** Is this viewer down in the Center. */
	bool InCenter(const AActor* Who) const;
	/** In the fight itself: down in the Center and past the threshold, not up the hall (the lobby) behind it. */
	bool InArena(const AActor* Who) const;
	virtual FName PlaceFor(const class ADCCCharacterBase* Who, FString& OutLabel) const override;
	/** The boss, if the fight has started (every machine finds it by class). */
	class ADCCEnemyCharacter_Resinator* CenterBoss() const;
	bool IsBriefed(const FString& PlayerName) const { return CenterBriefed.Contains(PlayerName); }
	/** What the hum is doing: 0 quiet, 1 warning, 2 channelling; and how long until the phase changes. */
	uint8 CenterPhaseNow() const { return CenterPhase; }
	float CenterPhaseLeft() const;
	bool CenterEngaged() const { return bCenterEngaged; }
	bool CenterFloorDone() const { return bCenterFloorDone; }
	uint8 CenterResultNow() const { return CenterResult; }
	virtual bool GetBossPanel(const AActor* Viewer, FDCCBossPanel& Out) const override;
	/** The live chat gets loud on the walk down the hall toward the Resinator. */
	virtual float BossNearness(const AActor* Viewer, FString& OutBoss) const override;

	/** Dev: start the cage now; move its clock on; give a crawler round points. */
	void DebugStartCage();
	void DebugSkipCage(float Seconds) { if (CageStartedAt > -1.0e8) { CageStartedAt -= Seconds; } }
	void DebugGivePoints(class ADCCCharacterBase* Who, int32 Amount);
	/** The rival crawlers (DCCArcadeGames.cpp, TickMountainRivals) hand themselves over at a gate or the summit. */
	void AdmitRivalToMine(class ADCCEnemyCharacter* Body, int32 Gate, const FString& Name);
	/** A rival crawler speaks (lines: SourceArt/Voice/NPC/rival_lines.json, by tag). Heard within 45 m. bForce skips the
	 *  per-speaker pause and the shared one, but never talks over Hiss. */
	void RivalSay(const class ADCCEnemyCharacter* Body, const TCHAR* Tag, bool bForce = false);
	void AdmitRivalToSummit(class ADCCEnemyCharacter* Body, const FString& Name);
	/** The first rival standing on the summit, or empty. */
	FString SummitRivalName() const;
	float RivalLavaFront() const { return LavaZ(); }
	/** A gate a rival may still make for: not flooded, and not flooding in the next 20 s. */
	bool RivalGateOpen(int32 Gate) const;
	/** Riders in the cage and crawlers on the landing it is open to may hit each other. */
	virtual bool PlayersMayFight(const class ADCCCharacterBase* A, const class ADCCCharacterBase* B) const override;
	/** The crawl can be saved and picked up again from the Safe Room (Session/DCCContinue). */
	virtual bool CanContinueLater() const override;
	virtual FName ContinueGameId() const override { return TEXT("Mountain"); }
	virtual double ContinueElapsed() const override;
protected:
	virtual void BuildLocal() override;
	virtual void ServerBegin() override;
	virtual void ServerTick(float DeltaSeconds) override;
	virtual void ClientTick(float DeltaSeconds) override;
	virtual void GetStartTransforms(TArray<FTransform>& Out) const override;
	virtual FSky GetSky() const override;
private:
	friend class FDCCClimbAmbience; // Arcade/DCCClimbAmbience.cpp: sound and feel
	/** Arcade/DCCClimbStrands.cpp: winding spires and rock layers round the trunk. */
	void BuildStrands();
	UPROPERTY(Replicated)
	TArray<FDCCRockfall> Rocks;

	/** The face a gust is warned for or hitting (0 east/express, 1 north, 2 west, 3 south), or -1. */
	UPROPERTY(Replicated)
	int32 GustFace = -1;

	UPROPERTY(Replicated)
	bool bGustActive = false;

	/** The eruption: when the button went down (server clock, -1 before) and who pressed it. */
	UPROPERTY(Replicated)
	double ButtonPressedAt = -1.0e9;
	UPROPERTY(Replicated)
	FString ButtonPresser;
	/** Height of the lava front above the mountain's base, from ButtonPressedAt and the clock: the same on every machine. */
	float LavaZ() const;
	/** Seconds after the button when a door floods: 0 Lucky Tuesday Adit, 1 High Camp, 2 Upper Workings. */
	/** Seconds after the button that the lava reaches this gate's cage stop: the whole corridor is lost then. */
	float GateFloodSeconds(int32 Gate) const;
	/** Seconds after the button that the outside lava comes down to this gate's mouth and starts in. */
	float GateLavaArrives(int32 Gate) const;
	/** A door's pad, in the world. */
	FVector GatePad(int32 Gate) const;
	/** Server, twice a second: the button, the lava catching climbers, the doors sheltering them, the end of the round. */
	void TickEruption();
	TMap<TWeakObjectPtr<APlayerState>, double> LavaCaughtAt;
	TMap<TWeakObjectPtr<APlayerState>, int32> Sheltered;
	bool bEruptionOver = false;
	/** Every machine: the lava, two boxes (the wide lower block and the narrow upper one) whose bottom edge falls. */
	/** Four walls each (a shell 50 cm into the rock and 70 cm out), so the mine and the shaft inside stay clear of it. */
	TWeakObjectPtr<AActor> LavaUpper[5];  // four walls and the summit
	TWeakObjectPtr<AActor> SummitLava[3]; // with LavaUpper[4], the summit skin as a ring round the deck
	/** The raised deck round the shaft mouth on the summit (2026-11-30): half width, height. Safe from the lava. */
	static constexpr float SummitDeckHalf = 600.0f;
	static constexpr float SummitDeckHeight = 40.0f;
	TWeakObjectPtr<AActor> LavaLower[8];  // four walls and High Camp's shelf (a ring round the narrow block)

	/**
	 * The express elevator (2026-11-28, Zoe: "build the elevator and the shaft down in the center of the mountain"). A
	 * shaft through the middle of the Mountain from the summit to the Junction, a room at its foot. The car is the
	 * shaft's floor at the summit until 30 s after the button, then makes its one trip down; a hatch closes the top
	 * behind it. Moved on every machine from the replicated button time, so riders stand on the same floor everywhere.
	 */
	float ElevatorZ() const;
	/** The red eruption sky, on every machine. */
	TWeakObjectPtr<class ADirectionalLight> EruptionSun;
	TWeakObjectPtr<class AExponentialHeightFog> EruptionFog;
	float SunBefore = 8.0f;
	float FogBefore = 0.003f;
	bool bSkyRed = false;
	TWeakObjectPtr<AActor> ElevatorCar;
	TWeakObjectPtr<AActor> ShaftHatch;
	/** Where the Big Red Button is (off the shaft, toward the fort). */
	FVector ButtonSpot() const;

	/** Crawlers in or just out of the lava, for the flames on every machine. Server: when each stops burning. */
	UPROPERTY(Replicated)
	TArray<TObjectPtr<AActor>> Burning;
	TMap<TWeakObjectPtr<APlayerState>, double> BurnUntil;
	TMap<TWeakObjectPtr<AActor>, TWeakObjectPtr<class UNiagaraComponent>> FireFx;

	/**
	 * Summoned allies climb with you (2026-11-28, Zoe: "please make the allies climb alongside you"). Server. While their
	 * summoner is on the wall, each ally holds the face beside them, a little above, which also works as a rope (see
	 * AllyRopeScale). Off the wall, inside a door or in the Junction, they come back to the summoner's side.
	 */
	void TickClimbingAllies(float DeltaSeconds);
	/** Server: a climbable point on every rival's rope (2026-11-30). */
	void TickRopePoints();
	/** Rivals who rode the cage down step off onto the Junction landing and stand there (2026-11-30), not vanish. */
	struct FJunctionWalker { TWeakObjectPtr<class ADCCEnemyCharacter> Body; FVector Goal = FVector::ZeroVector; double Since = 0.0; };
	TArray<FJunctionWalker> JunctionWalkers;
	void StepOffAtJunction(class ADCCEnemyCharacter* Body);
	void TickJunctionWalkers();
	TArray<TWeakObjectPtr<class ADCCClimbPoint>> RopePoints;
	/** The rope in reach of this crawler, if any (any machine). */
	class ADCCClimbPoint* RopeInReach(const ADCCCharacterBase* Who) const;
	TSet<TWeakObjectPtr<AActor>> AlliesOnWall;
public:
	/** A friend of yours on the wall just above you: climbing costs half (0.5), else 1. */
	static float AllyRopeScale(const class ADCCCharacterBase* Crawler);
private:

	/** Camps pitched by the crew this round. */
	UPROPERTY(Replicated)
	TArray<FVector> Camps;

	void BuildMountain();
	void BuildFort();

	/**
	 * The mine inside the Mountain (2026-11-29, Arcade/DCCMountainMine.cpp; plan: NARROW_THE_BASE.md "The central
	 * corridor"). Behind each of the three gates a corridor spirals down round the central shaft, a level per flat side
	 * (a stope on each), ramps between, and ends at a cage stop on the shaft. The cage takes you down to the Junction.
	 * Lucky Tuesday has 4 levels, High Camp 3, Upper Workings 2. Each corridor floods when its gate does.
	 */
public: // plain layout data, used by helpers in DCCMountainMine.cpp
	struct FMineBox { FVector Min; FVector Max; bool bFloor = true; }; // bFloor false: headroom over a ramp, no floor of its own
	struct FMineRamp { FVector Low; FVector High; float Width; };
	/** A door of the mine's Safe Room (2026-11-30): three entrances, one on a level of each gate, and the way back out. */
	struct FSafeDoor { FVector Local; float Yaw = 0.0f; int32 Gate = -1; bool bExit = false; };
	struct FMineCorridor
	{
		int32 Gate = 0;
		const TCHAR* Name = TEXT("");
		float BandMin = 0.0f, BandMax = 0.0f; // the slice of mountain this corridor is carved from (local Z)
		TArray<FMineBox> Carve;               // empty space, local to the mountain's centre
		TArray<FMineRamp> Ramps;              // ramp surfaces (local floor points at each end)
		TArray<FVector> Levels;               // a point on each level's floor, at its stope
		FVector Station;                      // the cage stop's floor, by the shaft
		FVector StationOut;                   // unit direction from the shaft out into the station
		FVector Portal;                       // the corridor's mouth on the face (floor, local)
		float StopeOut = 0.0f;                // how far a stope reaches past the tunnel's outer wall
		float StopeIn = 0.0f;                 // and how far it reaches in toward the shaft
		TArray<FVector> Spine;                // the walking line, mouth to cage stop (local floor points); foes follow it
		TArray<FVector> Galleries;            // side branches: each dead-end gallery's floor centre (local), 2026-12-03
		TArray<FVector> GalleryIn;            // and the way into it from the level (unit, flat)
	};
private:
	static const TArray<FMineCorridor>& MineCorridors();
public:
	/** True when a world point is inside one of the mine's carved tunnels, stopes or galleries (the cave ambience asks). */
	bool IsInMine(const FVector& WorldPoint) const;
private:
	/** Every machine: builds the rock of each corridor's band (BuildMountain hollows the rest) and dresses the corridors. */
	void BuildMine();
	/** Every machine: clutter along the levels, the Safe Room's doors and furniture (Arcade/DCCMountainMineDressing.cpp). */
	void BuildMineDressing();
	/** A timber set across a drift (graphics pass, 2026-12-05): two worn posts and a cap from the Old Mine pack, painted
	 *  blocks if the pack is missing. Base is the floor at the middle of the drift; Across points from one post to the other. */
	void TimberSet(const FVector& Base, const FVector& Across, float HalfSpan, float Height, float Thick);
public:
	/** Dev: stand 130 cm in front of a Safe Room door (0-2 the entrances, 3 the way out). */
	void DebugGoToSafeDoor(ADCCCharacterBase* Who, int32 Index);
private:
	/** Server: a chest in the back of each stope and one in the Safe Room. */
	void SpawnMineLoot();
	static const TArray<FSafeDoor>& SafeDoors();
	int32 SafeDoorNear(const ADCCCharacterBase* Who) const;
	void UseSafeDoor(ADCCCharacterBase* Who, int32 DoorIndex);
	bool bSafeRoomLeaving = false;
	double SafeDoorConfirmUntil = 0.0;
	/** The corridor whose band holds this point (local to the mountain), inside the rock; -1 if none. */
	int32 MineCorridorAt(const FVector& Local) const;
	/** How far along a corridor's route (cm from its mouth) the lava has crept; negative before it gets in. */
	float MineLavaS(int32 Gate) const;
	/** Is this point (local to the mountain) in a corridor's lava. */
	bool MineLavaAt(int32 Gate, const FVector& Local) const;
	/** The route's length, mouth to cage stop (cm). */
	static float MineRouteLength(int32 Gate);
	uint8 MineLavaTold = 0; // bit per gate: crawlers inside were told the lava is in
	/** Server: the cages at the stations. */
	void TickMine();
	/** A gate's mouth on the face toward the fort overlaps this patch of face (lateral = Y, heights local), so dressing keeps clear. */
	bool PortalOverlaps(int32 Face, float Z0, float Z1, float Lat0, float Lat1) const;
	TMap<TWeakObjectPtr<APlayerState>, float> CageWait;
	TArray<TWeakObjectPtr<AActor>> MineLava[3];

	/**
	 * Who is in the mine (2026-11-29, Zoe: entering low is the safe escape but costs time in fights; entering at 75% is
	 * little competition). Each corridor's foes come out when a crawler first nears its gate, pitched at the party's
	 * level: Lucky Tuesday is crowded and hard, High Camp middling, Upper Workings a couple of stragglers. Once the
	 * eruption starts, a rival crew may reach a cage stop first (likeliest at the top, where the monsters are fewest).
	 * Cages take six. A crew demands the cage and boards first unless talked out of it (E: intimidate, persuade or
	 * bribe), beaten, or waited out.
	 */
	struct FMineFoe
	{
		TWeakObjectPtr<class ADCCEnemyCharacter> Body;
		int32 Gate = 0;
		bool bCrew = false;
		bool bCounted = false;
		int32 Worth = 0;
		float Speed = 300.0f;
		int32 LastHp = 0;
		bool bArrived = true;   // a rival still walking the corridor to the stop is not part of its crew yet
		float BestS = 0.0f;     // furthest along the corridor so far, and when it last got further (stuck walkers step on)
		double ProgressAt = 0.0;
		FString Name;
		/** The line at a cage stop (2026-12-06, Zoe: "persuade each person in line one by one"): talked or paid out of the
		 *  line, they stand aside and ride after the crawlers if there is room. Who has already tried their charm on them. */
		bool bAside = false;
		TArray<TWeakObjectPtr<APlayerState>> Charmed;
	};
	/** The queue at a cage stop: spot Index (0 the front) of the line along the left wall, and the six marked spots on the
	 *  car's floor (local to the car's centre). */
	FVector MineLineSpot(int32 Gate, int32 Index) const;
	static FVector CageSpot(int32 Index) { return FVector((Index % 3 - 1) * 115.0f, (Index / 3 == 0 ? -1.0f : 1.0f) * 80.0f, 0.0f); }
	static constexpr int32 MineLineLength = 6;
public:
	/** Per gate, replicated for the talk panel: the name of whoever is at the front of the line, and how many are still in it. */
	UPROPERTY(Replicated)
	TArray<FString> MineLineFront;
	UPROPERTY(Replicated)
	TArray<uint8> MineLineLeft;
private:
	/** Server: the crew still in line at a stop, front first. */
	void MineLine(int32 Gate, TArray<FMineFoe*>& Out);
	/**
	 * The line at each cage stop, crawlers and rival crews together (2026-12-07, Zoe: "when you interact with the cage line
	 * you should be taking your spot in line ... numbers appear over the players head as they cross the threshold"). Whoever
	 * crosses the painted threshold into the stop takes the next number, shown over their head (ADCCCharacterBase::LinePlace);
	 * stepping back out, boarding or dying gives it up. A crew's members stand on the circles of their own numbers, and none
	 * of them boards while a crawler ahead of them in the line has not. Server only.
	 */
	TArray<TWeakObjectPtr<ADCCCharacterBase>> CageQueue[3];
	/** How far out from the cage the stop's line reaches: the threshold, painted across the floor. */
	static constexpr float CageQueueDepth = 150.0f + (MineLineLength + 1) * 105.0f + 60.0f;
	/** A local point is inside a stop's line (past its threshold, on its landing). Slack widens it, for stepping back out. */
	bool InCageQueue(int32 Gate, const FVector& Local, float Slack = 0.0f) const;
	/** 0 when not in that stop's line, else the number (1 the front). */
	int32 CageQueuePlace(int32 Gate, const ADCCCharacterBase* Who) const;
	/** A crawler (a player) is ahead of Who in its stop's line. */
	bool CrawlerAheadInQueue(int32 Gate, const ADCCCharacterBase* Who) const;
	void TickCageQueue();
	/** Who was given a number last tick, so a number can be taken off again. */
	TArray<TWeakObjectPtr<ADCCCharacterBase>> CageQueueNumbered;
	TArray<FMineFoe> MineFoes;
	uint8 MineFoesOut = 0;     // bit per gate: its foes have spawned
	uint8 MineCrewRolled = 0;  // bit per gate: the crew dice were rolled
	/** Bits per gate, replicated so E and the talk panel work on clients: a crew is at the stop, it is fighting, it lets
	 *  the players ride first. */
	UPROPERTY(Replicated)
	uint8 MineCrewMask = 0;
	UPROPERTY(Replicated)
	uint8 MineCrewAngry = 0;
	UPROPERTY(Replicated)
	uint8 MineCrewYield = 0;
	UPROPERTY(Replicated)
	TArray<FString> MineCrewNames;
	uint8 MineCrewShare = 0;   // bit per gate: they agreed to share the next ride, if it fits
	int32 MineCrewPurse[3] = { 0, 0, 0 };
	TMap<TWeakObjectPtr<APlayerState>, uint8> MineTalkTried; // bit gate*2 + 0 intimidate, + 1 persuade

	/** The cage's clock: when it left the summit the first time (replicated; -1e9 while it waits there). */
	UPROPERTY(Replicated)
	double CageStartedAt = -1.0e9;
	/** Server: the cage's leg last tick, who boarded on which leg, who has been standing in it at the summit. */
	int32 CageLastLeg = -1;
	TMap<TWeakObjectPtr<AActor>, int32> CageBoarded;
	/** Every machine: who has been on the moving car since it left its last stop. One who slips off it (out through the bars,
	 *  or under the floor) is put back on it, not left to fall down the shaft (2026-12-07, Vaughn took three falls). */
	TSet<TWeakObjectPtr<AActor>> CageRidersHere;
	/** Seats taken right now, counted by the server (2026-12-04, Zoe: "the npcs don't seem to take up a spot"): crawlers, a crew
	 *  riding its stop, summit rivals and party recruits all take one. Replicated so the banner and the number agree everywhere. */
	UPROPERTY(Replicated)
	uint8 CageSeatsNet = 0;
	/** Server: does this body take one of the six seats (and so ride rather than being set back on the landing). */
	bool TakesCageSeat(const class ADCCCharacterBase* Body) const;
	TMap<TWeakObjectPtr<APlayerState>, double> CageSummitSince;
	/** Every machine: the bars round the car, and each mine stop's gate on the shaft. */
	TArray<TWeakObjectPtr<AActor>> CageBarParts;
	TArray<FVector> CageBarOffsets;           // local to the mountain's centre, above the car's floor
	TArray<TWeakObjectPtr<AActor>> StopGateParts[3];
	void TickCage();
	void ClientTickCage();
	void StartCage(APlayerState* Who, const FString& RivalName = FString());
	void CageArrives(int32 Dock, const FCageNow& Cage);
	void CageDeparts(int32 Dock, int32 Leg);
	FVector CageLanding(int32 Dock, int32 Slot) const;
	/** Hiss on every speaker: a line with this tag from talkshow_lines.json (MC_*). Quiet ones are dropped while he talks. */
	void CageHiss(const TCHAR* Tag, bool bForce = false);
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_CageHiss(const FString& Row, const FString& Text);
	double HissQuietUntil = 0.0;
	/** Hiss never talks over himself (2026-12-04, Zoe: "make sure that multiple hiss lines can't go through"): a line that must be
	 *  said waits here until he has finished, and is dropped if it waited too long to still make sense. */
	struct FHissQueued { FString Tag; double At = 0.0; };
	TArray<FHissQueued> HissQueue;
	void DrainHissQueue();
	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_RivalSays(const FString& Name, const FString& Text, const FVector& At);
	TMap<TWeakObjectPtr<const AActor>, double> RivalNextSay;
	double RivalQuietUntil = 0.0;
	TSet<FString> RivalUsed;
	/** The first living crew member at a stop (the boss, or whoever is left), or null. */
	class ADCCEnemyCharacter* MineCrewSpeaker(int32 Gate) const;
	TSet<FString> HissUsed;
	/** Rivals who made the summit: they take the cage (and start it, if it is still parked there). */
	TArray<TWeakObjectPtr<class ADCCEnemyCharacter>> SummitRivals;
	TMap<TWeakObjectPtr<AActor>, double> SummitRivalSince;
	void TickSummitRivals(const FCageNow& Cage);
	bool IsSummitRival(const AActor* Who) const;
	TMap<TWeakObjectPtr<APlayerState>, double> MineToldAt;
	/**
	 * The miners' canteen (2026-12-03, Zoe: "a miners canteen would be nice! A neutral spot on the level? Maybe you could
	 * imply that some crawlers are there drinking bc they know they won't make it up or don't believe it's real"). Lucky
	 * Tuesday's first stope and a back room carved behind it: nobody gets hurt in there (IsHarmlessAt) until the lava
	 * reaches it, and the mine's monsters will not follow you in. A few rival crawlers drink at the bar and do not leave.
	 */
	static FBox CanteenBox();               // local to the mountain's centre
	bool InCanteen(const FVector& Local) const;
	struct FCanteenSeat
	{
		TWeakObjectPtr<class ADCCEnemyCharacter> Body;
		float Yaw = 0.0f;
		bool bLavaSaid = false;
		double GoneAt = 0.0;
	};
	TArray<FCanteenSeat> CanteenSeats;
	void SpawnCanteenDrinkers();
	void TickCanteen();
public:
	virtual bool IsHarmlessAt(const FVector& World) const override;
	virtual void ReleaseFollower(class ADCCCharacterBase* Who) override;
private:
	/** Server, every frame: spawn, walk and pay out the mine's foes and crews. */
	void TickMineFoes(float DeltaSeconds);
	void SpawnMineFoes(int32 Gate);
	void SpawnMineCrew(int32 Gate);
	void AngerMineCrew(int32 Gate, const TCHAR* Why);
	void RemoveMineCrew(int32 Gate);
	int32 MineCrewCount(int32 Gate) const;
	/** How far along a corridor's spine this local point is (cm), and which segment it is nearest. */
	float MineSpineS(int32 Gate, const FVector& Local, float* OffLine = nullptr) const;
	FVector MineSpineAt(int32 Gate, float S) const;
	int32 MinePartyLevel() const;
	// ---- The Center's state (Arcade/DCCMountainCenter.cpp) ----
	UPROPERTY(Replicated)
	bool bCenterEngaged = false;
	/** Server: when the end of the round first waited for a crawler at the Junction (on the way to the stairs); -1 none. */
	double JunctionHoldSince = -1.0;
	bool bHumExplained = false;
	float CenterBossKept = 1.0f;   // the Resinator's health share left after a wipe; it comes back no healthier
	    // the hum is explained once a fight; after that the boss panel's cast bar says it
	UPROPERTY(Replicated)
	uint8 CenterPhase = 0;          // 0 quiet, 1 warning, 2 channelling
	UPROPERTY(Replicated)
	int32 CenterPhaseSerial = 0;    // a new number every phase change, so every machine can react once
	UPROPERTY(Replicated)
	double CenterPhaseStart = 0.0;
	UPROPERTY(Replicated)
	float CenterPower = 0.0f;       // how many of its channelers are still going, 0..1
	UPROPERTY(Replicated)
	float CenterLavaClock = 0.0f;   // the lava's clock: seconds at its own pace, which a channel speeds up
	UPROPERTY(Replicated)
	float CenterLavaRate = 1.0f;
	UPROPERTY(Replicated)
	double CenterLavaClockAt = 0.0;
	UPROPERTY(Replicated)
	uint8 CenterResult = 0;         // 0 fighting, 1 won, 2 wiped
	UPROPERTY(Replicated)
	int32 CenterBossStartHp = 0;    // the boss's hit points when the warning began, for the break meter
	UPROPERTY(Replicated)
	double CenterWonAt = 0.0;       // server time the Resinator fell: the hatch opens, the applause starts
	TSet<TWeakObjectPtr<APlayerState>> CenterThrough; // who has taken the stairs down
	double CenterDoneAt = 0.0;      // when the floor ends: everyone through, or a minute after the win
	bool bCenterFloorDone = false;
	/** Hiss has called the boss at half and near the end (this fight). */
	double LastGeodeCallAt = -100.0;
	bool bBossHalfSaid = false;
	/** The island's disc, drawn over the hatch: hidden as the hatch opens (2026-11-30: it looked as if nothing opened). */
	TWeakObjectPtr<AActor> CenterIslandDisc;
	bool bBossLowSaid = false;
	/** Nobody left fighting: clear the cavern so the next one down starts fresh (2026-11-30: late crawlers were locked out). */
	void CenterReset();
	/** Rivals who took the stairs and are fighting down here (they count as somebody still fighting). */
	TArray<TWeakObjectPtr<class ADCCEnemyCharacter>> CenterRivals;
	/** Who has crossed into this fight: the threshold will not let them back up the hall until it ends (2026-12-03). */
	TSet<TWeakObjectPtr<APlayerState>> CenterFighters;
	TMap<TWeakObjectPtr<APlayerState>, double> CenterSealToldAt;
	/** The threshold's glow: amber while the way is open, red while a fight holds it shut. */
	TWeakObjectPtr<AActor> CenterThreshold[2];
	bool bLandingCheered = false;
public:
	/** Server: a rival at the stair plate goes down to the fight (or waits by it once it is won). */
	bool RivalTakesStairs(class ADCCEnemyCharacter* Body);
private:
	TWeakObjectPtr<AActor> CenterHatch[2];
	TWeakObjectPtr<AActor> CenterStairGlow;
	int32 CenterSeenResult = 0;
	void CenterTickStairs(const TArray<class ADCCCharacterBase*>& Down);
	FVector CenterLanding() const { return FVector(0.0f, 0.0f, -3300.0f); } // local to the Center's floor centre: Floor 2's landing
	UPROPERTY(Replicated)
	TArray<FString> CenterBriefed;  // who read the miner's note
	double CenterResolvedAt = 0.0;
	double CenterNextChannelAt = 0.0;
	double CenterWipeSince = -1.0;
	TArray<TWeakObjectPtr<class ADCCEnemyCharacter_RedGolem>> CenterFoes;
	/** The Resinator this fight spawned, and when (2026-12-05). The fight is won only when this one is dead: a boss that went
	 *  missing (fell out, cleaned up) used to read as "no boss left" and paid out the floor in under a second. */
	TWeakObjectPtr<class ADCCEnemyCharacter_RedGolem> SpawnedCenterBoss;
	double LastCageRideLog = 0.0; // ClientTickCage's rider log
	double CenterStartedAt = -1.0;
	TMap<TWeakObjectPtr<class ADCCEnemyCharacter_RedGolem>, int32> CenterStartHp;
	TSet<TWeakObjectPtr<class ADCCEnemyCharacter_RedGolem>> CenterBroken;
	TMap<TWeakObjectPtr<APlayerState>, float> CenterHumAcc;
	TMap<TWeakObjectPtr<APlayerState>, double> CenterStairHold;
	bool bCenterEverHad = false;     // somebody was down there
	bool bCenterPackSpawned = false;
	// Every machine: the lava boxes, the red rings, and the screen.
	TArray<TWeakObjectPtr<AActor>> CenterLavaParts;
	TMap<TWeakObjectPtr<AActor>, TArray<TWeakObjectPtr<AActor>>> CenterRings;
	int32 CenterSeenSerial = -1;
	bool bCenterPpOn = false;
	bool bGrottoHumHeard = false; // this machine has played the hidden boss's current hum
	void BuildCenter();
	void StartCenter();
	void TickCenter(float DeltaSeconds);
	void ClientTickCenter(float DeltaSeconds);
	void CenterDescend(class ADCCCharacterBase* Who, int32 Spot = 0);
	void CenterBrief(class ADCCCharacterBase* Who);
	void CenterResolve(uint8 Result);
	void CenterSetPhase(uint8 Phase);
	void CenterSetLavaRate(float Rate);
	float CenterLavaNow() const;
	/** Is this point (local to the Center's floor centre, x and y) in lava right now. */
	bool CenterLavaAt(const FVector& CenterLocal) const;
	FVector CenterStairPlate() const { return FVector(560.0f, 0.0f, 0.0f); }   // in the Junction, local to the mountain's centre
	// The old miner sits in the hall above the cavern now, against its west wall, just outside the fight (2026-12-03, Zoe: "move
	// the skeleton to the lobby just outside the boss battle"). Local to the Center's floor centre; z is the hall's floor there.
	FVector CenterMinerNote() const { return FVector(-1450.0f, -6100.0f, 260.0f); }
public:
	/** Standing by the old miner in the Center: E reads his note (the HUD says so). */
	bool NearMinerNote(const AActor* Who) const;
	/** Fort Tiner's torch rack (2026-12-05, Zoe: "we need torches available at the base camp"): E takes one, two each.
	 *  Just inside the gate, beside the way out to the mountain (moved off the Trading Post wall the same day). */
	FVector TorchRackSpot() const { return FortCenter() + FVector(-950.0f, 500.0f, 0.0f); }
	bool NearTorchRack(const AActor* Who) const;
	/** Dev (DCC.Mountain camp): pitch a camp on High Camp's shelf and stand Who 5 m from it, looking at it. */
	void DebugPitchCamp(class ADCCCharacterBase* Who);
	void TakeTorch(class ADCCCharacterBase* Who);
	/** A rival crawler as tough as the party: their level, a crawler's health cushion, their class's skills. */
	void ToughenRival(class ADCCEnemyCharacter* Body) const;

	// ---- The meadow, the lava over the town, and Gus's hidden quest (2026-12-07, Arcade/DCCMountainMeadow.cpp) ----
	/** How far out from the foot of the mountain the lava has spread over the meadow (0 until it gets down there). */
	float TownLavaReach() const;
	/** A ground spot (local to the arena) under the town lava. */
	bool InTownLava(const FVector& Local) const;
	/** Gus's hidden quest (Zoe: "why not leave town?"): 0 nobody asked, 1 asked (talk the rest round), 2 paid out. */
	UPROPERTY(Replicated)
	uint8 EvacStage = 0;
	/** Townsfolk who agreed to go, and those the lava caught: a bit each, by EvacIndex. */
	UPROPERTY(Replicated)
	uint8 EvacAgreed = 0;
	UPROPERTY(Replicated)
	uint8 EvacLost = 0;
	/** Herb patches in the meadow that have been picked (a bit each). */
	UPROPERTY(Replicated)
	int32 HerbsTaken = 0;
	static int32 EvacIndex(FName Who);
	static constexpr int32 EvacCount = 4;
	/** Where the evacuees wait it out, at the meadow's far edge beyond the fort, past where the lava stops. */
	FVector EvacCamp() const { return GetActorLocation() + FVector(9800.0f, 2600.0f, 0.0f); }
	/** The meadow's river, as a line along Y (local X of its middle). The woods keep out of it too. */
	static float MeadowRiverX(float Y) { return -7200.0f + 700.0f * FMath::Sin(Y / 2600.0f + 0.6f); }
	/** The NPC menu's extra row for this townsperson and crawler: 0 none, 1 ask Gus, 2 persuade to leave. Every machine. */
	int32 EvacOption(const class ADCCFortTinerNPC* Who) const;
	/** The meadow's herb patches still to pick, for the HUD's twinkles. Every machine. */
	void GetUnpickedHerbs(TArray<FVector>& Out) const;
	/** Server: Choice 1 asks Gus, 2 tries to talk someone into leaving (Charisma). */
	void TownTalk(class ADCCCharacterBase* Crawler, class ADCCFortTinerNPC* Who, uint8 Choice);

	// ---- The hidden boss (2026-12-07, Arcade/DCCMountainGrotto.cpp) ----
	/** The Resinator as first cast (the pilot), once a crawler has walked into his grotto. */
	UPROPERTY(Replicated)
	TObjectPtr<class ADCCEnemyCharacter> GrottoBoss;
	/** 0 asleep (nobody has found it), 1 awake, 2 beaten. */
	UPROPERTY(Replicated)
	uint8 GrottoResult = 0;
	/** Inside the grotto: the tunnel past its mouth, or the chamber. Every machine. */
	bool InGrotto(const AActor* Who) const;
private:
	void BuildGrotto();
	/** Server, twice a second: wake him when someone walks in, pay out when he falls. */
	void TickGrotto();
	bool GetGrottoPanel(const AActor* Viewer, struct FDCCBossPanel& Out) const;
	/** His hum, run from TickGrotto: 0 quiet, 1 the warning, 2 humming; when the next phase starts; his health as it began. */
	uint8 GrottoHumPhase = 0;
	double GrottoHumAt = 0.0;
	int32 GrottoHumHp = 0;
	bool bGrottoHumExplained = false;
	void TickGrottoHum(const TArray<APlayerController*>& Players);
	void BuildMeadow();
	/** Server, twice a second: herbs, the meadow's wildlife, the evacuees and the lava reaching the town. */
	void TickMeadow();
	/** Every machine: the lava sheet over the meadow, and the fort catching fire. */
	void ClientTickTownLava();
	/** Server, as the round ends: the reward if the whole town got out and you did too. */
	void PayEvacuation();
	TWeakObjectPtr<AActor> TownLava[4];
	TArray<TWeakObjectPtr<AActor>> MeadowHerbs;
	TArray<FVector> HerbSpots;
	TArray<TWeakObjectPtr<class ADCCEnemyCharacter>> MeadowWildlife;
	double NextWildlifeAt = 0.0;
	TMap<TWeakObjectPtr<APlayerState>, uint8> EvacTried;
	double EvacLeaveAt[EvacCount] = { -1.0, -1.0, -1.0, -1.0 };
	uint8 EvacMoved = 0;
	bool bWrenFled = false;
	TArray<FVector> FortFireSpots;
	int32 FortFiresLit = 0;
	void SpawnTownsfolk();
	/** Pays gold now (2026-12-05, Zoe: the points readout is gone). The HUD's gold toast shows it. */
	void AddPoints(APlayerState* PlayerState, int32 Gold, const TCHAR* Why);
	void PayOut();
	bool bWasOnTradingPad = false;
	FVector FortCenter() const { return GetActorLocation() + FVector(WideHalf + 3400.0f, 0.0f, 0.0f); }

	// Mountain geometry, shared by building, hazards and checks.
	static FVector FaceNormal(int32 Face);
	static FVector FaceAlong(int32 Face);
	static FString FaceName(int32 Face);
	int32 FaceOf(const FVector& Location) const;
	static float HalfWidthAt(float Z) { return Z < MidZ ? WideHalf : NarrowHalf; }
	/** Ledge heights on a face: every 12 m on the express face, every 6 m on the switchbacks, none at High Camp. */
	static TArray<float> LedgeHeights(int32 Face);
	static bool IsExpress(int32 Face) { return Face == 0; }

	struct FIce { int32 Face; float ZMin; float ZMax; float Lateral; float Width; };
	static const TArray<FIce>& IcePatches();

	// Server hazards and co-op.
	void TickRocks();
	void TickHazardsAndTeam(float DeltaSeconds);
	void QueueRock();
	void Warn(int32 Face, const FString& Message);
	bool IsStanding(const class ADCCCharacterBase* Crawler) const;

	/** A player's Fourteener kit for this round: tools in hand, boosts, artifacts carried. */
	struct FClimbKit
	{
		TArray<FName> Tools;
		int32 Selected = 0;
		double ChalkUntil = 0.0;
		bool bCrampons = false;
		bool bWindCloak = false;
		int32 HardHats = 0;
		int32 SafetyLines = 0;
		TArray<FName> Artifacts;
		/** 100 fed .. 0 starving. Drains over the round, faster on the wall. Caps max stamina (TickKits). */
		float Hunger = 100.0f;
		int32 HungerTold = 0;
		/** Hunger and rations carried in from the Wallet have been applied (once). */
		bool bSeeded = false;
	};
	TMap<TWeakObjectPtr<APlayerState>, FClimbKit> Kits;
	FClimbKit* KitOf(const class ADCCCharacterBase* Crawler);
	void SyncKit(class ADCCCharacterBase* Crawler);
	void TickKits(float StepSeconds);
	void SpawnChests();

	TMap<TWeakObjectPtr<APlayerState>, float> SessionBest;
	TMap<TWeakObjectPtr<APlayerState>, int32> Points; // gold paid this round, for the best-round record
	TMap<TWeakObjectPtr<APlayerState>, float> BelayCredit;
	TMap<TWeakObjectPtr<APlayerState>, FVector> Checkpoints;
	TSet<TWeakObjectPtr<APlayerState>> Summited;
	TSet<TWeakObjectPtr<APlayerState>> RodeCageUp; // the Mountain: seen in the cage before the summit, so the summit prize is not theirs
	TSet<TWeakObjectPtr<APlayerState>> ReachedHighCamp;
	TSet<uint64> RockHits;
	TMap<FIntVector, float> CampProgress;
	FString HazardLine;
	double HazardLineUntil = 0.0;
	double NextRockAt = 0.0;
	double NextGustAt = 0.0;
	double GustStartsAt = 0.0;
	double GustEndsAt = 0.0;
	int32 NextRockId = 1;
	bool bFirstSummitTaken = false;
	bool bTeamBonusPaid = false;
	bool bPaidOut = false;
	double StartedAt = 0.0;
	float RefreshTimer = 0.0f;
	float TeamTimer = 0.0f;

	// Local visuals.
	TWeakObjectPtr<class APointLight> Campfire;
	TMap<int32, TWeakObjectPtr<AActor>> RockVisuals;

	/**
	 * Sky raptors (2026-11-14, Zoe: "giant birds that fly around and dive bomb or throw rocks at the players").
	 * Arcade/DCCClimbBirds.cpp. Two circle the peak; now and then one screams, paints a red line at a climber and
	 * dives along it (step off the line and it misses), or flies over a climber and drops a rock (a hard hat still
	 * stops it). Off while dcc.ClimbHazards is 0.
	 */
	struct FBird
	{
		TWeakObjectPtr<class ADCCMountainBird> Actor;
		float Angle = 0.0f;       // around the peak
		float Height = 0.0f;      // circling height, above the arena origin
		float Phase = 0.0f;
		double NextAttackAt = 0.0;
		double StateUntil = 0.0;
		FVector From = FVector::ZeroVector, To = FVector::ZeroVector;
		TWeakObjectPtr<class ADCCCharacterBase> Prey;
		int32 PreyFace = 0;
		bool bHit = false;
		/** Shots it can still take. Two hits drop it. */
		int32 Health = 2;
		bool bDead = false;
	};
	TArray<FBird> Birds;
public:
	/** Dev check (DCC.BirdAttack): the first bird dives (or drops, if bDrop) at the local player now, wherever they are. */
	void DebugBirdAttack(bool bDrop);
	/**
	 * Server. The first thing along this crawler's aim, out to Range, is a raptor.
	 * A hit staggers it. The second drops it out of the sky. False when the shot
	 * meets a wall, a crawler, or empty air, so the caller can still swing at those.
	 */
	bool TryShootBird(class ADCCCharacterBase* Shooter, float Range);
private:
	void SpawnBirds();
	void TickBirds(float DeltaSeconds);
	TArray<TWeakObjectPtr<AActor>> GustStreaks;
	TArray<TWeakObjectPtr<AActor>> RopeVisuals;
	int32 CampsBuilt = 0;

	// The mountain's size. Everything on it is laid out from these.
	// 2026-11-28: 260 m and wider. Was 160 m / 24 m across. Zoe asked for a bigger mountain.
	static constexpr float TopZ = 26000.0f;     // 260 m
	static constexpr float MidZ = 13000.0f;     // High Camp, halfway
	static constexpr float WideHalf = 1900.0f;  // lower block: 38 m across
	static constexpr float NarrowHalf = 1100.0f; // upper block: 22 m across
	static constexpr float SummitFeet = 14115.0f;
	static constexpr float TrailheadFeet = 9000.0f;
	static constexpr float RoundSeconds = 900.0f; // fifteen minutes: a slower climb up a taller mountain
	static constexpr float Gravity = 980.0f;
};

/** A net on the asphalt. Replicated as where and until when, so every machine draws the same patch. */
USTRUCT()
struct FDCCRallyBoot
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Id = 0;

	UPROPERTY()
	FVector At = FVector::ZeroVector;

	UPROPERTY()
	double Until = 0.0;

	/** Who dropped it. They can drive back over it. */
	UPROPERTY()
	FString Owner;
};

/** One truck's line on the Repo Rally board and shift report (2026-11-14). Server fills, everyone reads. */
USTRUCT()
struct FDCCRallyCrewRow
{
	GENERATED_BODY()

	UPROPERTY() FString Name;
	UPROPERTY() float Score = 0.0f;
	UPROPERTY() int32 Nabs = 0;
	UPROPERTY() float Ledger = 0.0f;
	UPROPERTY() float Fuel = 100.0f;
	UPROPERTY() int32 Fines = 0;
	/** Paid at the end of the shift; 0 until then. */
	UPROPERTY() int32 Tickets = 0;
	/** 0 stock, 1 runner, 2 net, 3 winch, 4 tank. */
	UPROPERTY() int32 Role = 0;
	/** Seconds of the quickest drop, 0 if none. */
	UPROPERTY() float BestNab = 0.0f;
	/** 100 is a sound truck, 0 is wrecked (2026-11-14). Sitting at a gas station repairs it. */
	UPROPERTY() float Hull = 100.0f;
	UPROPERTY() bool bRepairing = false;
};

/** One mark on the board (2026-11-14). */
USTRUCT()
struct FDCCRallyMarkRow
{
	GENERATED_BODY()

	UPROPERTY() FString Plate;
	/** 0 parked, 1 boxed in, 2 running, 3 skittish, 4 spooked (in the air), 5 on a line, 6 on a bumper, 7 respawning. */
	UPROPERTY() uint8 State = 0;
	/** 0..1 how far the reel has it. */
	UPROPERTY() float Strain = 0.0f;
	/** 0 clean .. 100 wrecked. */
	UPROPERTY() float Damage = 0.0f;
	/** The truck with the line on it, if any. */
	UPROPERTY() FString Tower;
};

class ATextRenderActor;

/**
 * Repo Rally: a shift on the streets, racing the other trucks to the marks
 * (2026-11-13). Every player drives a wrecker. Right mouse aims the hook, Q
 * fires it. The line reels the marked car onto the back bumper, and the truck
 * tows it to the yard. The drop pays for how fast the trip was and how clean
 * the car still is. A hook in the wrong car is a fine.
 *
 * The shift gets harder as it goes: parked, then boxed in by other cars, then
 * driving, then cars that leave the ground when a truck gets close or a hook
 * misses them. One line per mark. A second truck can net a runner or take a
 * different car. Splitting up covers more of the city.
 *
 * Gas is on the tab. The tab can go red. In debt, the other repo crews hunt
 * you, and the yard pump closes. They do not take marks.
 *
 * Roles, bought at the yard bays and bolted on for this shift only:
 *   Runner  faster, a shorter hook
 *   Net     throws a net that slows a mark so the reel bites
 *   Winch   a longer shot and a harder reel
 *   Tank    fuel lasts, boosts last
 *
 * The city is dressed from the synthwave and cyberpunk packs (DressCity,
 * DressStreetLife, BuildStreetFun). Nothing here is written into the DCD
 * character save.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCArcadeKart : public ADCCArcadeArena
{
	GENERATED_BODY()
public:
	virtual bool WantsNavmesh() const override { return false; } // a city to drive, not walk
	virtual FName GetGameId() const override { return TEXT("Kart"); }
	virtual bool KeepsStatusPanel() const override { return true; }
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/**
	 * Practice (2026-11-23, Zoe: "an endless practice mode"): no shift clock, no fuel to buy, no tickets or scrap.
	 * Marks keep coming. Set by ADCCArcadeKartPractice; replicated so the HUD can say so.
	 */
	UPROPERTY(Replicated)
	bool bPractice = false;

	/** Server: [Q] and [F] from the car. FireHook is the aimed shot; UseTool is everything else Q does. */
	void UseTool(class ADCCRover* Car);
	void FireHook(class ADCCRover* Car, FVector Dir);
	void CycleTool(class ADCCRover* Car);
	/** A player truck hit something solid. Speed is cm/s at the contact. Plating scales it. */
	void NoteImpact(class ADCCRover* Car, float SpeedCms);

	/** Streets are indices -StreetRadius..StreetRadius. The minimap reads these.
	 *  2026-11-14: a bigger grid, and wider asphalt (RoadHalf). Towers stay inside the block. */
	static constexpr float StreetSpacing = 24000.0f;
	static constexpr int32 StreetRadius = 3;
	static constexpr float MapHalf = 86000.0f;
	static constexpr float RoadHalf = 1800.0f;
	/** Tower footprint and how far its centre sits from the middle of the block. The sidewalk is what is left. */
	static constexpr float TowerFit = 6400.0f;
	static constexpr float TowerInset = 4600.0f;
	static constexpr float ShiftSeconds = 180.0f;

	/** Relative to the arena origin. 0 and 1 are the two street stations. */
	static FVector2D GasOffset(int32 Index);
	static FVector2D YardOffset();

protected:
	virtual void BuildLocal() override;
	virtual void ServerBegin() override;
	virtual void ServerTick(float DeltaSeconds) override;
	virtual void ClientTick(float DeltaSeconds) override;
	virtual void GetStartTransforms(TArray<FTransform>& Out) const override;
	virtual FSky GetSky() const override;

private:
	struct FTruck
	{
		TWeakObjectPtr<ADCCRover> Car;
		FString Name;
		bool bPlayer = false;
		/** 0 stock, 1 runner, 2 net, 3 winch, 4 tank. Rivals stay 0 and pull harder in code. */
		int32 Role = 0;
		float Fuel = 100.0f;
		float Ledger = 48.0f;
		float Score = 0.0f;
		int32 Nabs = 0;
		int32 Fines = 0;
		int32 Tickets = 0;
		float BestNab = 0.0f;
		int32 Place = 0;
		/** Index into Marks, or -1. */
		int32 HookedId = -1;
		float BasePace = 0.52f;
		double HitUntil = 0.0;
		double NextTell = 0.0;
		double NetReadyAt = 0.0;
		double NextBark = 0.0;
		bool bDebt = false;
		bool bHunting = false;
		bool bLimpTold = false;
		/** 100 sound, 0 wrecked: owners, shots and rams take it, a gas station gives it back (2026-11-14). */
		float Hull = 100.0f;
		bool bRepairing = false;
		double NextHurtTell = 0.0;
		/** Chop Shop levels (DCCChopShop), read from the driver's profile when they are seated. */
		int32 ChopPlating = 0, ChopTank = 0, ChopEngine = 0, ChopLine = 0, ChopPit = 0;
		/** Spare cans bought from Jan. One dumps itself when the tank hits empty. */
		int32 Cans = 0;
		int32 Route = 0;
		TArray<FName> Tools;
		int32 Selected = 0;
		/** Traffic: the crossing it is heading for, and the one it came from (TickTraffic). */
		FIntPoint To = FIntPoint(0, 0), From = FIntPoint(0, 0);

		/** A F.I.A.T. companion driving its own wrecker (2026-11-21). TickCompanions is its head. */
		bool bCompanion = false;
		/** The player it came with. Its lines go to their truck; its tows earn them tickets at the end. */
		FString Boss;
		TWeakObjectPtr<class ADCCCharacterBase> Rider;
		/** The mark it is after (an index into Marks), or -1. */
		int32 BotGoal = -1;
		/** 0 hunting, 1 on the line, 2 towing home. */
		int32 BotLeg = 0;
		double BotThink = 0.0;
		double BotStuckAt = 0.0;
		FVector BotLastPos = FVector::ZeroVector;
		int32 BotStuck = 0;
		/** Where the current route was planned to; a mark that has moved well away from it gets a new route. */
		FVector BotPlannedTo = FVector::ZeroVector;
		double BotPlannedAt = 0.0;
	};

	struct FMark
	{
		TWeakObjectPtr<ADCCRover> Car;
		FString Name;
		/** 0 parked alone, 1 boxed in, 2 driving, 3 spooks and leaves the ground. */
		int32 Kind = 0;
		/** 0 clean, 100 wrecked. The drop pays less as this climbs. */
		float Damage = 0.0f;
		float BasePace = 0.46f;
		double HookedAt = -1.0;
		double RespawnAt = 0.0;
		int32 Route = 0;
		/** The truck that owns the line. One line per mark. */
		TWeakObjectPtr<ADCCRover> Tower;
		bool bDocked = false;
		bool bAlerted = false;
		/** 0 on the street, 1 at hover height. Kind 3 only, and only once it spooks. */
		float Hover = 0.0f;
		/** How many scar warnings this mark has already given its tower. */
		int32 ScarTold = 0;
		TArray<TWeakObjectPtr<ADCCRover>> Blockers;
		/** A driver who stays in and shoots at the truck that has the line (2026-11-14). */
		bool bShootsBack = false;
		double NextShot = 0.0;
		/** The once-a-shift coach. Heavy on the bumper, pays PayMul, does not come back. */
		bool bHeavy = false;
		bool bRetired = false;
		bool bHeavyTold = false;
		float PayMul = 1.0f;
	};

	/** An owner who came out of the building to fight for the car (Arcade/DCCRallyThugs.cpp). */
	struct FThug
	{
		TWeakObjectPtr<class ADCCRallyThug> Actor;
		TWeakObjectPtr<ADCCRover> Target;
		double GiveUpAt = 0.0;
		double NextHit = 0.0;
		/** When it is removed, once it has been knocked flat or given up. 0 while it is still angry. */
		double GoneAt = 0.0;
	};
	TArray<FThug> Thugs;
	/** The two gas station roofs, hidden on this machine while its own truck is under one (the chase camera is above it). */
	TArray<TWeakObjectPtr<AActor>> Canopies;
	/** Server: the angry owners and the drivers who shoot back. Called from ServerTick. */
	void TickThugs(float DeltaSeconds);
	/** Server: roll for trouble when a hook lands on a mark. */
	void RollTrouble(int32 Slot, FTruck& Truck);
	/** bYellOnly: they come out screaming and do not swing or shoot. */
	void SpawnOwner(int32 Slot, FTruck& Truck, bool bYellOnly);
	/** Server: knock some hull off a player's truck. At 0 it is wrecked and drops its tow. */
	void HurtTruck(FTruck& Truck, float Amount, const TCHAR* Why);
	/** Everyone sees and hears it. HitKind 0 punch, 1 shot that hit, 2 shot that missed. */
	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_RallyHit(FVector_NetQuantize From, FVector_NetQuantize To, uint8 HitKind);
	/** Everyone near At hears an owner line. The row is a Voice Studio id (RR_Pryce_01 and friends). */
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_RallyYell(FName Speaker, FName Row, FVector_NetQuantize At);

	struct FBeacon
	{
		TWeakObjectPtr<AActor> Beam;
		TWeakObjectPtr<ATextRenderActor> Sign;
	};

	FVector Crossing(int32 Ix, int32 Iy) const;
	void FillRoute(int32 Which, TArray<FVector>& Out) const;
	FTransform GridSlot(int32 Index) const;
	FVector ParkSpot(int32 Slot) const;
	FVector Bumper(const ADCCRover* Truck) const;
	bool InYard(const ADCCRover* Car) const;
	void DressCity();
	void SeatPlayers();
	/** Server: each summoned companion in the shift gets its own wrecker beside its player's (2026-11-21). */
	void SeatCompanions();
	/** Server: the companions' heads. Pick a mark, drive the streets to it, hook it, hold it, tow it home, drop it. */
	void TickCompanions();
	/** Server: autopilot along the streets (row, then column) to Goal, or to the yard's drop pad when bToYard. */
	void CompanionDrive(FTruck& Truck, const FVector& Goal, bool bToYard);
	/** Server: a short line from a companion, on its player's truck radio. */
	void CompanionSay(const FTruck& Truck, const FString& Line);
	TSet<TWeakObjectPtr<AActor>> SeatedCompanions;
	void SpawnStaff();
	void SpawnMark(int32 Slot);
	/** One heavy coach per shift, after the flag. Worth more. A stronger engine tows it faster. */
	void SpawnBonus();
	void TickCity(float DeltaSeconds);
	void Release(int32 Slot, bool bTell);
	void Deliver(int32 Slot);
	void AlertMark(int32 Slot, FTruck* Who);
	void NoteDebt(FTruck& Truck, float Before);
	void ThrowNet(FTruck& Truck, const FVector& At);
	void BuyRole(FTruck& Truck, int32 RoleId);
	void SyncKit(FTruck& Truck);
	void Tell(ADCCRover* Car, const FString& Message);
	FTruck* TruckFor(ADCCRover* Car);
	int32 MarkIndex(const ADCCRover* Car) const;
	float HookLine(const FTruck& Truck) const;
	float HookMul(const FTruck& Truck) const;
	ATextRenderActor* Label(const FVector& At, float Yaw, const FString& Text, const FColor& Colour, float Size);

	TArray<FTruck> Trucks;
	TArray<FMark> Marks;
	TSet<TWeakObjectPtr<APlayerController>> Seated;
	/** "name|role" while that truck is standing in the bay, so a bay pays once per visit. */
	TSet<FString> BayInside;

	UPROPERTY(Replicated)
	TArray<FDCCRallyBoot> Nets;

	bool bPaid = false;
	bool bGo = false;
	double GoAt = 0.0;
	double ShiftEnd = 0.0;
	int32 NextNetId = 1;
	int32 NamesUsed = 0;
	/** 0 parked, 1 boxed, 2 driving, 3 skittish. Climbs on a timer through the shift. */
	int32 Wave = 0;

	TMap<TWeakObjectPtr<ADCCRover>, FBeacon> Beacons;
	TMap<int32, TWeakObjectPtr<AActor>> NetVisuals;

	// 2026-11-13 (Claude, taking Repo Rally over from Grok):
	friend class FDCCRallyAmbience; // Arcade/DCCRallyAmbience.cpp: city sound, boost pads, the song
	/** Server clock when the shift ends; 0 before the flag. The song is timed to end on it. */
	UPROPERTY(Replicated)
	double ShiftEndsAt = 0.0;
	/** Boost pads on the streets and the skyway descents, built locally with the city. */
	TArray<FBox> BoostPads;
	bool bWarned30 = false;
	/** Dispatch on the truck radio, if the line is recorded (ADCCRover::Client_RallyRadio). */
	void Radio(ADCCRover* Car, const TCHAR* Row);
	/** Night sky, ramps, skyways and boost pads: added to the city in DressCity. */
	void BuildStreetFun();
	/** Courtyards, the gap between the towers, the yard fence. Off the lanes, and nothing here collides. */
	void DressStreetLife();
	/** Shopfront rows, wall signs, AC units, junk and overhead wires, instanced (DCCRallyClutter.cpp, 2026-11-14). */
	void DressUrbanClutter();
	/** NPC Forge people walking the sidewalks, local to each machine; they hurry when a truck comes close. */
	void SpawnWalkers();
	void TickWalkers(float DeltaSeconds);
	struct FWalker
	{
		TWeakObjectPtr<class USkeletalMeshComponent> Body;
		FVector Line = FVector::ZeroVector;
		FVector Along = FVector::ForwardVector;
		float Half = 0.0f;
		float D = 0.0f;
		float Dir = 1.0f;
		float Pace = 150.0f;
		bool bHurry = false;
	};
	TArray<FWalker> Walkers;
	UPROPERTY(Transient)
	TObjectPtr<class UAnimSequence> WalkAnim;
	UPROPERTY(Transient)
	TObjectPtr<class UAnimSequence> JogAnim;
	/** Traffic drives the grid: right-hand lane, a new turn at every crossing, never a U-turn. Server. */
	void TickTraffic();
	bool bBriefed = false;
	bool bBonusSpawned = false;
public:
	/** For the HUD's briefing and low-fuel arrow. */
	double GetShiftEndsAt() const { return ShiftEndsAt; }
	double GetNow() const { return ServerTime(); }
	/** A mark's own colour, from its plate (2026-11-14): its outline, briefing marker and hook lock share it. */
	static FLinearColor MarkColour(const FString& Plate);
private:
	/** Each mark's edge glow (M_MarkGlow as an overlay material), this machine only. */
	TMap<TWeakObjectPtr<ADCCRover>, TWeakObjectPtr<class UMaterialInstanceDynamic>> MarkGlows;
public:
	bool IsShiftOn() const { return ShiftEndsAt > 0.0; }
	/** Dev check (DCC.RallyTrouble): "brawler"/"shooter" spawns an owner by the first truck, "hurt" takes 30 hull. */
	void DebugTrouble(const FString& What);
	/** Dev check (DCC.RallyPose): "struggle", "flip" or "drop" puts the first mark on the first truck. */
	void DebugPose(const FString& What);

	// The board, the briefing and the shift report (2026-11-14, "nice full menus, clear organization").
	// Filled on the server every tick in RefreshBoard; the HUD draws them (UI/DCCHUD_RallyMenus.cpp).
	/** Player trucks, best first. */
	UPROPERTY(Replicated)
	TArray<FDCCRallyCrewRow> Crew;
	UPROPERTY(Replicated)
	TArray<FDCCRallyMarkRow> Board;
	/** Server clock when the flag drops (the briefing counts down to it). */
	UPROPERTY(Replicated)
	double FlagAt = 0.0;
	/** 0 parked, 1 boxed, 2 running, 3 skittish: what the city is throwing at you now. */
	UPROPERTY(Replicated)
	int32 RallyWave = 0;

	/** Bit i set means street gas can i is still there. Cleared on the server when a truck takes it. */
	UPROPERTY(Replicated)
	int32 GasCanBits = 255;
private:
	void RefreshBoard();
};

/** Repo Rally, endless, for learning the hook and the trick ring (2026-11-23). */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCArcadeKartPractice : public ADCCArcadeKart
{
	GENERATED_BODY()
public:
	ADCCArcadeKartPractice() { bPractice = true; }
};
/** Neon Mile: endless synthwave highway. Distance before a crash, per player. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCArcadeNeon : public ADCCArcadeArena
{
	GENERATED_BODY()
public:
	virtual bool WantsNavmesh() const override { return false; } // a city to drive, not walk
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
public:
	virtual FName GetGameId() const override { return TEXT("Neon"); }
	virtual FString GetTip() const override { return TEXT("W drives, A and D steer, click to boost. Chevrons boost you too."); }
protected:
	virtual void ServerBegin() override;
	virtual void ServerTick(float DeltaSeconds) override;
	virtual void ClientTick(float DeltaSeconds) override;
	virtual void GetStartTransforms(TArray<FTransform>& Out) const override;
	virtual FSky GetSky() const override;
	virtual void BuildLocal() override;
private:
	/** Tickets paid out for the runs still going at the buzzer. */
	bool bPaid = false;
	UPROPERTY(Replicated)
	int32 Seed = 0;

	/** The striped retro sun at the end of the road; follows the leading car. */
	TArray<TWeakObjectPtr<AActor>> SunStripes;
	TArray<FVector> SunOffsets;

	struct FChunk
	{
		TArray<TObjectPtr<AActor>> Actors;
		/** Boost pads in this stretch (world space). Built on every machine from the seed. */
		TArray<FBox> Pads;
	};
	void BuildChunk(int32 Index);
	void BuildBoostPad(FChunk& Chunk, const FVector& At);
	void BuildScenery(int32 Index, const FVector& O);
	void CheckBoostPads();

	/** Server: keeps moving traffic flowing up the road ahead of every car. */
	void UpdateTraffic();
	bool HasTrafficIn(int32 ChunkIndex) const;
	void SeedTraffic(int32 ChunkIndex);

	TArray<TWeakObjectPtr<class ADCCNeonTrafficCar>> Traffic;
	TMap<int32, double> LastSeeded;
	TMap<TWeakObjectPtr<ADCCRover>, double> PadCooldown;
	float TrafficTimer = 0.0f;
	void SeatPlayers();
	void Crash(ADCCRover* Car, const TCHAR* Why);

	TMap<int32, FChunk> Chunks;
	TSet<TWeakObjectPtr<APlayerController>> Seated;
	TMap<TWeakObjectPtr<ADCCRover>, double> CrashCooldown;
	double StartedAt = 0.0;
	float RefreshTimer = 0.0f;
	static constexpr float ChunkLength = 2000.0f;
	// Wide lanes: the rover handles loosely, so it needs room to wander (2026-11-13).
	static constexpr float RoadHalfWidth = 1150.0f;
	static constexpr float LaneWidth = 680.0f;
	/** Traffic cruises at about 50 km/h; the rover does about 200, 400 boosting. */
	static constexpr float TrafficSpeed = 1400.0f;
	static constexpr float TimeLimit = 150.0f;
};

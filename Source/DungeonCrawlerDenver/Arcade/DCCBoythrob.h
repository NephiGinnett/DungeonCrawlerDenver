#pragma once

#include "CoreMinimal.h"
#include "Arcade/DCCArcadeArena.h"
#include "DCCBoythrob.generated.h"

class ACameraActor;
class ASkeletalMeshActor;
class ASpotLight;
class UAudioComponent;
class UAnimationAsset;

/**
 * BOYTHROB (2026-12-03, Zoe: "I made us all skin variants so we can be in a 'boyband' together ... Hiss Cranson is interviewing
 * the players right after the first floor and telling them that they've been chosen to do a special form of earth presentation.
 * He snaps his fingers and poof, we are all wearing our costumes and have to go out on stage to perform for a huge crowd").
 *
 * A show nobody plays: the six crawlers in their Boythrob skins (pink velour tracksuits, /Game/DCC/Characters/Boythrob) perform
 * "Five One - If the Mountain" (/Game/Songs/Boythrob) on the Venue Stage for Great Events (/Game/DCC/Sets/Venue). Everything
 * runs off the song's clock: SourceArt/Boythrob/lyrics.json gives the sections and who sings each line, and this file holds the
 * same timeline as code (Cues()). A line's singer stays in place and their spotlight comes up while the rest sing backup; a group
 * line is the whole band dancing the same clip, and in a chorus the line breaks into moves (crosses, slides, flips, a circle;
 * see Choreo()) and comes back to it. CJ has no lines, so he gets dance features (FCue::Featured). The camera cuts between wide shots from the house, close-ups on the singer and side
 * angles; magic bursts on the choruses and a "poof" when the costumes appear.
 *
 * Run it: ?game=/Script/DungeonCrawlerDenver.DCCBoythrobGameMode on /Engine/Maps/Entry; ?t=<seconds> starts partway through (for
 * stills). Local only: every machine plays it from its own clock (it is a cutscene, not a game).
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCBoythrobShow : public ADCCArcadeArena
{
	GENERATED_BODY()

public:
	ADCCBoythrobShow();
	virtual bool IsHarmless() const override { return true; }
	virtual bool ShowsHealth() const override { return false; }
	virtual bool ShowsHeldGear() const override { return false; }
	virtual bool WantsNavmesh() const override { return false; }

	/** A line of the song: from when, who sings it (empty: everyone), and what they do. */
	struct FCue
	{
		float At = 0.0f;
		TArray<FName> Singers;   // empty = the whole band
		FName Featured;          // a dance feature: their light, the camera and a flip/slide solo, no line (CJ, 2026-12-03)
		int32 Section = 0;       // index into Sections()
	};
	struct FSection
	{
		const TCHAR* Name;
		float At;
		const TCHAR* GroupClip;  // what the band dances in this section's group lines
		int32 Shot;              // the section's main camera: 0 wide, 1 low hero, 2 side, 3 crane
	};
	static const TArray<FSection>& Sections();
	static const TArray<FCue>& Cues();
	static const TArray<FName>& Band();

	/** Server: a crawler held SPACE; it ends once everyone has (at once, alone). */
	void VoteSkip(class APlayerState* Who);
	static constexpr float SongSeconds = 214.9f;

	// "ELSEWHERE..." (2026-12-04, Zoe: play the Emperor video right after the Boythrob show). When the song ends (or everyone
	// skips it), the Emperor's Grok cut (Content/Movies/Cutscenes/Elsewhere.mp4, 32 s, with sound) plays full screen on every
	// machine, then everyone goes back to the Safe Room. Holding SPACE skips it the same way the song is skipped.
	static constexpr float ElsewhereSeconds = 33.0f;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

protected:
	virtual void BuildLocal() override;
	virtual void ClientTick(float DeltaSeconds) override;
	virtual void GetStartTransforms(TArray<FTransform>& Out) const override;
	virtual FSky GetSky() const override;

private:
	struct FPerformer
	{
		FName Name;
		TWeakObjectPtr<ASkeletalMeshActor> Actor;
		TWeakObjectPtr<ASpotLight> Spot;
		FVector Home = FVector::ZeroVector;   // their place in the formation
		FVector At = FVector::ZeroVector;     // where they stand now (eased toward their goal)
		UAnimationAsset* Playing = nullptr;
		float Seed = 0.0f;
		float Yaw = 0.0f;                     // which way they face, before the groove's sway is added
		float Energy = 0.5f;                  // how hard they bounce now, eased toward the section's
		FVector Mirror = FVector::ZeroVector; // the home of whoever stands opposite (the cross swaps them)
	};
	TArray<FPerformer> Performers;
	TWeakObjectPtr<ACameraActor> Cam;
	TWeakObjectPtr<UAudioComponent> Song;
	TArray<TWeakObjectPtr<ASpotLight>> Washes;

	/** Found by measuring the venue: the middle of the stage's front edge, the way the audience lies, the stage's top. */
	FVector StageFront = FVector::ZeroVector;
	FVector ToAudience = FVector(-1, 0, 0);
	FVector Across = FVector(0, 1, 0);
	float StageZ = 0.0f;
	float StageDepth = 900.0f;
	void MeasureVenue(const FBox& Bounds);

	double StartedAt = -1.0;  // this machine's world time when the song started
	float StartOffset = 0.0f; // ?t=
	int32 LastCue = -1;
	int32 LastSection = -1;
	float ShotStarted = 0.0f;
	int32 Shot = 0;
	bool bPoofed = false;
	TSet<FString> Skippers;
	float SkipHold = 0.0f;
	bool bSkipSent = false;
	bool bLeaving = false;
	TWeakObjectPtr<class UTextRenderComponent> SkipPrompt;
	virtual void ServerTick(float DeltaSeconds) override;
	void Leave();

	/** True once the song is over and the Emperor's cut is playing (everyone sees it). */
	UPROPERTY(Replicated)
	bool bElsewhere = false;
	double ElsewhereEndsAt = 0.0;      // server
	bool bElsewhereStarted = false;    // this machine has opened the video
	float ElsewhereClock = 0.0f;       // this machine: seconds since it opened
	UPROPERTY(Transient)
	TObjectPtr<class UMediaPlayer> CutPlayer;
	UPROPERTY(Transient)
	TObjectPtr<class UMediaTexture> CutTexture;
	UPROPERTY(Transient)
	TObjectPtr<class UFileMediaSource> CutSource;
	UPROPERTY(Transient)
	TObjectPtr<class UMediaSoundComponent> CutSound;
	TSharedPtr<struct FSlateBrush> CutBrush;
	TSharedPtr<class SWidget> CutOverlay;
	TSharedPtr<class STextBlock> CutSkipText;
	static FString ElsewherePath();
	void StartElsewhere();             // server
	void TickElsewhere(class APlayerController* PC, float DeltaSeconds); // every machine with a player
	void CloseElsewhere();

	float Now() const;
	void StartShow();
	void Play(FPerformer& P, const TCHAR* Clip, float Rate = 1.0f);
	void Burst(const TCHAR* System, const FVector& Where, float Scale);
	void TickPerformers(float DeltaSeconds, float T);
	void TickCamera(float DeltaSeconds, float T);
	void TickLights(float T);
	/** Where performer i is in the formation now, as an offset from Home plus a flip (degrees), a lift and whether they are
	 *  travelling (walk clip). The line is the stand-in every move starts and ends on. */
	struct FPose { FVector Off = FVector::ZeroVector; float Spin = 0.0f; float Lift = 0.0f; bool bTravel = false; };
	FPose Choreo(int32 i, const FCue& Cue, float T) const;

	// The stage screen (2026-12-03, Zoe: "change the screen in the background of the stage area ... black it out and then play
	// some graphics over it, even a logo"). Its two screen slots go near black and pulse on the beat; in front of the main one
	// a logo (Zoe's, from /Game/DCC/Sets/Venue/Logo/T_FiveOneLogo once she supplies it; until then glowing FIVE ONE text) and
	// a row of equaliser bars that bounce on the beat in the band's colours.
	void BuildScreen(class UStaticMeshComponent* Venue);
	void TickScreen(float T);
	// UPROPERTY so the garbage collector keeps them: without it the backdrop textures were freed mid-show (crash, 2026-12-03).
	UPROPERTY()
	TArray<TObjectPtr<class UMaterialInstanceDynamic>> ScreenMids;
	TArray<TWeakObjectPtr<class UStaticMeshComponent>> Bars;
	// UPROPERTY so the garbage collector keeps them: without it the backdrop textures were freed mid-show (crash, 2026-12-03).
	UPROPERTY()
	TArray<TObjectPtr<class UMaterialInstanceDynamic>> BarMids;
	TWeakObjectPtr<class UTextRenderComponent> LogoText;
	TWeakObjectPtr<class UTextRenderComponent> BandSign;   // BOYTHROB in lights above the screen
	TWeakObjectPtr<class UPointLightComponent> BandSignGlow;
	TWeakObjectPtr<class UStaticMeshComponent> LogoPlane;
	FVector ScreenCentre = FVector::ZeroVector;
	FVector2D ScreenSize = FVector2D(1190.0f, 575.0f);
	// Zoe's backdrops (/Game/DCC/Sets/Venue/Backdrops, 2026-12-03): one per section in turn, crossfading, drifting slowly.
	TWeakObjectPtr<class UStaticMeshComponent> Backdrop;
	// UPROPERTY so the garbage collector keeps them: without it the backdrop textures were freed mid-show (crash, 2026-12-03).
	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> BackdropMid;
	// UPROPERTY so the garbage collector keeps them: without it the backdrop textures were freed mid-show (crash, 2026-12-03).
	UPROPERTY()
	TArray<TObjectPtr<class UTexture>> Backdrops;
	int32 BackdropSection = -1;
	float BackdropFadeAt = -100.0f;

	// The crowd (2026-12-03, Zoe: "I'd also really like if there was a crowd in there"): the forged townsfolk bodies (they share
	// the crawler skeleton, so they dance the crawler clips) packed in the pit in front of the stage and up the seating, facing
	// the band, each on its own clip, rate and phase; they pick a new move each section and go wild on the group lines.
	struct FFan
	{
		TWeakObjectPtr<ASkeletalMeshActor> Actor;
		UAnimationAsset* Playing = nullptr;
		int32 Seed = 0;
		FVector Base = FVector::ZeroVector;   // where they stand; the bounce is added on top
		FRotator Facing = FRotator::ZeroRotator;
		bool bPit = false;                    // the pit jumps on the choruses; the seats just bob
	};
	TArray<FFan> Crowd;
	int32 CrowdSection = -1;
	bool CrowdGroup = false;
	void BuildCrowd(const FBox& Bounds);
	void TickCrowd(float T);
};

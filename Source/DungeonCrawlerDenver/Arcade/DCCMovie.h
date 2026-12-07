#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DCCMovie.generated.h"

class AHUD;
class UFileMediaSource;
class UMediaPlayer;
class UMediaSoundComponent;
class UMediaTexture;

/**
 * A full-screen video on this machine (2026-12-07, Zoe: "please play the supercan winvid for players after vaughn defeats
 * the supercan and earns his skin"). The files are mp4s in Content/Movies (staged as plain files, see DefaultGame.ini),
 * played by Windows' own decoder (WmfMedia) into a texture the HUD draws over everything, with its sound in 2D. Click,
 * Space or Esc skips it. Only this machine plays it: the server sends UDCCWalletComponent::Client_PlayMovie to each player.
 */
UCLASS(NotPlaceable, Transient)
class DUNGEONCRAWLERDENVER_API ADCCMoviePlayer : public AActor
{
	GENERATED_BODY()

public:
	ADCCMoviePlayer();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Plays Content/Movies/<Name>.mp4 on this machine, over everything. */
	static void Play(UWorld* World, const FString& Name);

	/** The HUD, first thing each frame: draws the video if one is playing, and returns true so nothing else draws. */
	static bool DrawIfPlaying(AHUD* Hud, class UCanvas* Canvas);

private:
	void Start(const FString& Path);
	void Stop();

	UPROPERTY(Transient) TObjectPtr<UMediaPlayer> Player;
	UPROPERTY(Transient) TObjectPtr<UMediaTexture> Texture;
	UPROPERTY(Transient) TObjectPtr<UFileMediaSource> Source;
	UPROPERTY(Transient) TObjectPtr<UMediaSoundComponent> Sound;
	double StartedAt = 0.0;
	bool bSawPlaying = false;
};

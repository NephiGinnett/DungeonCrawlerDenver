#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DCCBoombox.generated.h"

class ADCCCharacterBase;
class UDCCWalletComponent;
class UStaticMeshComponent;

/**
 * The boombox (2026-12-07, Zoe's fix list #10: "plays any uploaded mp3, the way sprays work; low volume, only nearby").
 *
 * Bought at the Prize Counter like the spray can: buying opens the Windows file picker, and the song is copied to
 * Saved/Boombox/Mine_<name>.song on the buyer's own PC.
 *
 * Worn, not set down (2026-12-07, evening, Zoe: "I'd like if it was just a wearable item like before. In the trinket
 * slot"). Buying it puts the Boombox trinket in your bag; worn in the trinket slot it rides on your back and loops your
 * song quietly, and only people near you hear it. Its belt slot switches the music off and on (or puts it on, from the
 * bag). An ADCCBoombox actor is the speaker: invisible (the equipment draws the boombox on the back), attached to the
 * wearer, and gone when the trinket comes off.
 *
 * The song is decoded by Windows Media Foundation into plain sound and played by the game itself (DecodeSong). The
 * engine's media player was the first way, and it never played a note: this engine's Windows media plug-in does not
 * take .mp3 files at all ("none of the enabled media player plug-ins support it").
 *
 * The song travels the way a spray's picture does, from the owner's PC, but an mp3 is megabytes rather than a few
 * kilobytes, so it goes in paced chunks: the owner uploads it to the host once, the host keeps it in
 * Saved/Boombox/Cache/<key>, and every other player asks for it and gets it in chunks too (~48 KB/s, half of a
 * connection's default budget, so the game does not stutter). The key is the file's CRC, size and type, so a song
 * already heard is never sent again. The owner hears it at once; the others hear it when it has arrived.
 */
namespace DCCBoombox
{
	inline const FName Id(TEXT("Boombox"));
	constexpr int32 Price = 80;
	constexpr int32 MaxBytes = 6 * 1024 * 1024;
	constexpr int32 ChunkBytes = 12 * 1024;
	constexpr float ChunkEvery = 0.25f;
	constexpr float PickUpReach = 350.0f;

	/** Client: the Windows file picker for a song (mp3, wav, m4a, wma), kept as this crawler's song. False if cancelled
	 *  or unusable (Error says why). */
	bool PickSong(const FString& ProfileKey, FString& Error);

	/** Client: make the song at Path this crawler's song (what PickSong does after the dialog). */
	bool UseSong(const FString& ProfileKey, const FString& Path, FString& Error);

	/** Client: this crawler's song key ("<crc>_<size>.<ext>") and title, if one has been picked on this machine. */
	bool MySong(const FString& ProfileKey, FString& OutKey, FString& OutTitle);

	/** Client: the bytes of this crawler's song. */
	bool LoadMine(const FString& ProfileKey, TArray<uint8>& OutBytes);

	/** Every machine: where a song with this key is kept once it has arrived. */
	FString CachePath(const FString& Key);
	bool HaveCached(const FString& Key);

	/** A key is CRC_size.ext and nothing else (it becomes a file name on every PC). */
	bool ValidKey(const FString& Key);

	/** Client, from the belt: put the boombox on from the bag, or switch its music off and on while it is worn. */
	void Use(ADCCCharacterBase* Crawler);

	/** Client, every tick of the local crawler's wallet (throttled inside): keeps the worn boombox playing this PC's song,
	 *  and asks for the trinket if the boombox is owned but the crawler has none. */
	void TickWorn(ADCCCharacterBase* Crawler);

	/** Client: 0 while this PC can hear a boombox up close (the wearer always can), else 1. Background music multiplies its
	 *  volume by this (Zoe, 2026-12-07: "the background music needs to be muted while you have the boombox on"). */
	float MusicScale();

	/** Client: this PC's crawler sees a boss fight's HUD. Every boombox it can hear goes quiet until the fight ends. */
	bool BossFightOn(const UWorld* World);

	/** The crawler wears the Boombox trinket. */
	bool IsWearing(const ADCCCharacterBase* Crawler);
	/** The crawler has the Boombox trinket, worn or in the bag. */
	bool HasGear(const ADCCCharacterBase* Crawler);

	/** Any thread: the whole song as mono 16-bit sound (Windows Media Foundation: mp3, wav, m4a, wma). */
	bool DecodeSong(const FString& Path, TArray<int16>& OutPcm, int32& OutRate, FString& Error);

	/** Client: a chunk of someone's song has arrived (UDCCWalletComponent::Client_BoomboxChunk). */
	void ReceiveChunk(const FString& Key, int32 Offset, int32 Total, const TArray<uint8>& Data);
}

/** A decoded song, looped by the audio thread (it alone moves Cursor). */
struct FDCCSongLoop
{
	TArray<int16> Pcm;
	int64 Cursor = 0;
};

UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCBoombox : public AActor
{
	GENERATED_BODY()

public:
	ADCCBoombox();

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** The song: "<crc>_<size>.<ext>". */
	UPROPERTY(Replicated)
	FString SongKey;

	/** The file's name, for the belt and the notices. */
	UPROPERTY(Replicated)
	FString SongTitle;

	/** The host has the whole song, so anyone may ask for it. */
	UPROPERTY(Replicated)
	bool bSongReady = false;

	/** On the wearer's back: the box itself is not drawn (the worn trinket is). */
	UPROPERTY(ReplicatedUsing = OnRep_Worn)
	bool bWorn = false;
	UFUNCTION()
	void OnRep_Worn();

	/** The boombox a crawler has set down, or null. */
	static ADCCBoombox* FindFor(const AActor* Crawler);

	/** Server: play SongKey from this crawler's worn boombox (an empty key switches it off). A crawler who owns the
	 *  boombox but has no trinket gets one in the bag. */
	static void ServerUse(ADCCCharacterBase* Crawler, const FString& Key, const FString& Title);

	/** Server: a chunk of the owner's song. */
	void ServerChunk(int32 Offset, int32 Total, const TArray<uint8>& Data);

	/** Server: someone who does not have the song yet asked for it. */
	void ServerWant(UDCCWalletComponent* Wallet);

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Body;
	/** A small pink light in front, pulsing while it plays, so the speakers read in a dark room. */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<class UPointLightComponent> Glow;
	float PulseClock = 0.0f;
	/** A boss fight is on for this PC's crawler: the song is paused. */
	bool bBossHush = false;
	float BossCheckClock = 0.0f;

	/** The song playing (a procedural wave fed from Song, looping). */
	UPROPERTY(Transient)
	TObjectPtr<class UAudioComponent> Voice;
	TSharedPtr<FDCCSongLoop, ESPMode::ThreadSafe> Song;

	void BuildLooks();
	void ApplyWorn();
	void StartPlaying();
	void PlayLoop(const TSharedPtr<FDCCSongLoop, ESPMode::ThreadSafe>& Loop, int32 Rate);
	void StopPlaying();
	void TickClient(float DeltaSeconds);
	void TickServer(float DeltaSeconds);

	/** The song now playing here (it changes when the owner picks another). */
	FString PlayingKey;
	bool bAsked = false;
	bool bModel = false;
	bool bLooksBuilt = false;

	/** Owner's PC: how much of the song has gone up. */
	int32 UploadCursor = 0;
	TArray<uint8> UploadBytes;
	FString UploadKey;
	float UploadClock = 0.0f;

	/** Host: the owner's song as it arrives. */
	TArray<uint8> Incoming;

	struct FSending
	{
		TWeakObjectPtr<UDCCWalletComponent> Wallet;
		int32 Offset = 0;
	};
	/** Host: who is getting the song, and how far along. */
	TArray<FSending> Sending;
	TArray<uint8> SendBytes;
	float SendClock = 0.0f;
};

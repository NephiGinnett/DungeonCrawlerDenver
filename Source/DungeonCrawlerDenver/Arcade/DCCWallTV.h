#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DCCWallTV.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class UNiagaraSystem;
class UMediaPlayer;
class UMediaTexture;
class UFileMediaSource;

/** A bezel, a screen that plays crawl footage (Content/Movies/TV/*.mp4, silent, one after another), and a news ticker
 *  along its bottom. With no clips on disk it is the old dark screen and caption. */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCWallTV : public AActor
{
	GENERATED_BODY()

public:
	ADCCWallTV();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void LoadLines();
	void ApplyColour(UStaticMeshComponent* Mesh, const FLinearColor& Colour);

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Bezel;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Screen;
	UPROPERTY()
	TObjectPtr<UTextRenderComponent> Caption;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Ticker;

	// The footage (2026-12-03). Created at runtime, on machines that draw.
	void StartVideo();
	void PlayNextClip();
	UPROPERTY()
	TObjectPtr<UMediaPlayer> Player;
	UPROPERTY()
	TObjectPtr<UMediaTexture> VideoTexture;
	UPROPERTY()
	TObjectPtr<UFileMediaSource> Source;
	TArray<FString> Clips;
	int32 ClipIndex = 0;
	float VideoCheck = 0.0f;

	TArray<FString> Lines;
	int32 Index = 0;
	float NextSwap = 0.0f;
	bool bPushedNews = false;
};

/** Breaking news for the Safe Room sets. The file is the record. The arena replicates the latest lines. */
namespace DCCNews
{
	void Post(UWorld* World, const FString& Line);
}

/** Arena announcer. One line per moment, from Content/DCC/Announcers/announcers.json, with a short fallback. */
namespace DCCAnnouncer
{
	/** Server. Plays on every machine through the caller's multicast. Returns the sound path, or empty. */
	FString PathFor(const FString& Moment);
	void PlayLocal(const UObject* WorldContext, const FString& Moment);
}

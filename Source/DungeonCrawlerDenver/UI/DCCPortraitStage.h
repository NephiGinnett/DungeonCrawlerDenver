#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DCCPortraitStage.generated.h"

class UPointLightComponent;
class USceneCaptureComponent2D;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

/**
 * A little photo booth for a crawler's face (2026-11-30). The Crawlers page shows who you met as a bust, rebuilt from
 * their look code, so there is nothing to save but the number. Same pattern as ADCCLootStage: far above the world,
 * only this machine has one, its camera shows only its own subject and runs only while the page is open.
 */
UCLASS(NotPlaceable, Transient)
class DUNGEONCRAWLERDENVER_API ADCCPortraitStage : public AActor
{
	GENERATED_BODY()

public:
	ADCCPortraitStage();
	virtual void Tick(float DeltaSeconds) override;

	/** Puts this body in the booth (index into DCCRivalLook::BodyPath) at this size and colour, and takes a fresh picture. */
	void Show(int32 BodyIndex, float Height, float Girth, const FLinearColor& Wash);

	/** Any body, head to toe and slowly turning (2026-12-07, the SKINS page). bFullBody false gives the bust. */
	void ShowMesh(class USkeletalMesh* Mesh, float Height, float Girth, bool bFullBody);

	/** The camera runs while the page is open and not at all otherwise. */
	void SetActive(bool bActive);

	UTextureRenderTarget2D* Image() const { return Target; }
	bool HasSubject() const { return bShowing; }

private:
	void Build();

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Camera;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Target;
	UPROPERTY() TObjectPtr<UPointLightComponent> Key;
	UPROPERTY() TObjectPtr<UPointLightComponent> Fill;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Backdrop;
	bool bBuilt = false;
	bool bShowing = false;
	bool bActive = false;
	double LastAsked = 0.0;
	TWeakObjectPtr<class USkeletalMesh> ShownMesh;
	bool bSpin = false;
	FVector SpinAim = FVector::ZeroVector;
	float SpinDistance = 0.0f;
	float SpinRise = 0.0f;
	float SpinYaw = 0.0f;
};

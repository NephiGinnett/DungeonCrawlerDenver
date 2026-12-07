#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DCCFloatingText.generated.h"

class UTextRenderComponent;

// -----------------------------------------------------------------------------
// FLOATING COMBAT TEXT
//
// Damage and healing numbers that rise off a character and fade.
//
// Built on UTextRenderComponent rather than a UMG widget on purpose. A widget
// ticker needs a WBP asset authored through the UMG toolset, which is fiddly to
// drive over MCP - its own docs require list_properties before every set and warn
// that guessed property names fail silently. TextRender needs no asset at all, so
// this works the moment it compiles. Swapping to UMG later only changes this
// class, not any call site.
//
// PURELY COSMETIC AND NEVER REPLICATED. Each machine spawns its own, because the
// event that drives it (UDCCStatsComponent::OnHealthChanged) already fires on
// every machine - the server through ApplyDamage, clients through OnRep. Sending
// these over the wire would duplicate them.
// -----------------------------------------------------------------------------

UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCFloatingText : public AActor
{
	GENERATED_BODY()

public:
	ADCCFloatingText();

	virtual void Tick(float DeltaSeconds) override;

	/**
	 * Spawns a number at a world location. Returns null on a dedicated server or
	 * when the amount is zero, so callers do not need to guard either case.
	 *
	 * Positive Delta reads as healing, negative as damage - the same sign
	 * convention OnHealthChanged already uses, so callers pass it straight through.
	 */
	static ADCCFloatingText* Spawn(
		const UObject* WorldContext,
		const FVector& Location,
		int32 Delta,
		bool bOnCrawler);

	/**
	 * Damage with its dealer known (2026-11-23): coloured for the player who dealt it (their summoned allies too),
	 * bigger when it is yours, and drawn in their damage skin (UI/DCCDamageSkins). The plain number from the health
	 * change and this tagged one are matched up, so a hit never shows twice: whichever arrives second restyles or
	 * skips. Target is who was hit. Dealer null is the plain number.
	 */
	static void SpawnDamage(AActor* Target, const FVector& Location, int32 Amount, bool bOnCrawler, const class ADCCCharacterBase* Dealer, bool bCrit = false);

	/** A damage skin for a dealer that is not a player (a trailer's stand-ins, ADCCTrainingTrailerDirector): its numbers
	 *  are drawn in that skin as if a player wore it. Not a plain UPROPERTY map, so keys are weak; nothing in play sets it. */
	static inline TMap<TWeakObjectPtr<const AActor>, FName> ForcedSkins;

	/** Picture-skin numbers (DCCDamageSkins FSkin::Digits) are drawn by the HUD, on top of the world, from here. */
	static void DrawSprites(class UCanvas* Canvas, const class APlayerController* Viewer);

	/** The glow behind the number (a skin's second colour). */
	UPROPERTY()
	TObjectPtr<UTextRenderComponent> Glow;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FloatingText")
	TObjectPtr<UTextRenderComponent> Text;

	/** How long the number lives before it is destroyed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "FloatingText", meta = (ClampMin = "0.1"))
	float LifeSeconds = 1.2f;

	/** Units per second the number drifts upward. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "FloatingText")
	float RiseSpeed = 90.0f;

protected:
	virtual void BeginPlay() override;

private:
	/** Seconds since spawn, for the rise and fade curves. */
	float ElapsedSeconds = 0.0f;

	FLinearColor BaseColor = FLinearColor::White;
	FLinearColor GlowColor = FLinearColor(0, 0, 0, 0);
	uint8 Motion = 0;
	float BaseSize = 52.0f;
	FVector Origin = FVector::ZeroVector;
	float Seed = 0.0f;
	void ApplyStyle(const class ADCCCharacterBase* Dealer, int32 Amount);

	/** A critical hit (2026-12-05, Zoe: "make the crits larger or have a brighter or different background"): bigger,
	 *  with a burst behind it. Text numbers get a bright glow and a "!"; picture numbers a tinted star. */
	void MarkCrit();
	bool bCrit = false;

	// A picture skin: the ten digits, the number, and what Tick last worked out (size in world units, fade).
	TArray<class UTexture2D*> DigitSet;
	int32 SpriteAmount = 0;
	float SpriteSize = 0.0f;
	float SpriteAlpha = 1.0f;
	uint8 Entrance = 0; // DCCDamageSkins::EEntrance

	// The HUD draws picture numbers on top of the world, so it hides them itself the way the world hid the text
	// (2026-12-06, Zoe): gone behind a wall, faint when your own body is in front. Who was hit, and the smoothed fade.
	TWeakObjectPtr<AActor> HitActor;
	mutable float SeenAlpha = -1.0f;
};

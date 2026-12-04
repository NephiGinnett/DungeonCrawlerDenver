#pragma once

#include "CoreMinimal.h"

class ADCCCharacterBase;
class USoundAttenuation;
class UWorld;

/**
 * Sounds made in code, played safely (2026-11-23).
 *
 * A USoundWaveProcedural never ends by itself: every one started with PlaySoundAtLocation keeps a voice open forever,
 * and frequent ones (footsteps, hits) pile up until they steal the room's song (the casino found this first). PlayPcm
 * spawns the sound and stops it when its samples run out.
 */
namespace DCCSynth
{
	/** Play 16-bit mono samples at Rate. At == null plays it 2D (to this machine's ears). Att may be null. */
	DUNGEONCRAWLERDENVER_API void PlayPcm(UWorld* World, const TArray<int16>& Pcm, int32 Rate, const FVector* At, float Volume, float Pitch,
		USoundAttenuation* Att = nullptr);

	/** A sphere falloff that lives for the whole game (one per Inner/Distance pair, made once and reused). */
	DUNGEONCRAWLERDENVER_API USoundAttenuation* Falloff(float Inner, float Distance);

	/**
	 * Play a recorded sound from /Game/DCC/Audio/Cave (2026-12-03, CC0 rock and cave sounds from OpenGameArt; see CREDITS.txt).
	 * Name is the asset name without a variant suffix; with Variants > 0 one of Name_01..Name_<Variants> is picked at random.
	 * At == null plays it 2D. Cosmetic: does nothing on a dedicated server or when the asset is missing.
	 */
	DUNGEONCRAWLERDENVER_API void PlayCave(UWorld* World, const TCHAR* Name, int32 Variants, const FVector* At, float Volume, float Pitch,
		USoundAttenuation* Att = nullptr);
}

/**
 * Footsteps for everyone, in every game (2026-11-23, Zoe: "a quiet walking sound"). A soft scuff every stride on the
 * ground, louder for big bodies, quieter for your own. Cosmetic, on every machine, within earshot of this one's player.
 */
namespace DCCFootsteps
{
	void Tick(ADCCCharacterBase* Character, float DeltaSeconds);
}

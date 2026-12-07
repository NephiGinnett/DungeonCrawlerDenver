#pragma once

#include "CoreMinimal.h"

/**
 * How a swing looks. Derived from the gear row's name. One line in ClipFor() is a new animation.
 * Stab, slash, overhead and blunt use the Mixamo clips baked onto the shared crawler (2026-11-19).
 * Shoot and throw still borrow the archery shot. Punch borrows the boxing warm-up.
 * Swords walk with the sword-and-shield set. Axes and hammers keep the body's own loops.
 */
namespace DCCAttackStyle
{
	enum EStyle : uint8
	{
		Stab,
		Slash,
		Overhead,
		Blunt,
		Punch,
		Shoot,
		Throw,
		/** A one-handed chop or bash (hatchet, hammer, pan, mace): the one-handed slash, with the body's own loops. */
		Chop
	};

	EStyle FromId(FName ItemId);
	const TCHAR* Name(EStyle Style);
	/** Asset path and the play rate. bBorrowed is false when the clip is one of the baked Mixamo swings. */
	void ClipFor(EStyle Style, FString& OutPath, float& OutRate, bool& bBorrowed);

	/**
	 * Where in its clip a swing starts, lands and ends, in clip seconds (2026-12-06, Zoe: "damage appears automatically,
	 * and then my swing goes through 1-2 seconds later"). Impact is where the right hand moves fastest, measured by
	 * Tools/measure_swing_impacts.py; the clip starts a short windup before it and stops a beat after. Damage, numbers and
	 * sparks wait for Impact, so what you see and what you get are the same moment.
	 */
	struct FSwingTiming
	{
		float Start = 0.0f;
		float Impact = 0.0f;
		float End = 0.0f;
	};
	FSwingTiming Timing(EStyle Style);
	/** The held-button power attack (A_DCC_DW_ChargedSlash). */
	FSwingTiming ChargedTiming();
	const TCHAR* ChargedClipPath();
	/** The guard held while blocking with a shield. */
	const TCHAR* BlockClipPath();
	/** The rate a swing plays at: the clip's own, faster for a player (Zoe, 2026-11-30). */
	float PlayRate(EStyle Style, bool bPlayer);
	/** Seconds from the click to the blow landing. */
	inline float ImpactDelay(const FSwingTiming& T, float Rate) { return Rate > 0.0f ? FMath::Max(0.0f, T.Impact - T.Start) / Rate : 0.0f; }
}

class UAnimationAsset;

namespace DCCAttackStyle
{
	/** Idle, walk and run for a two-hander or a sword. Empty when this weapon keeps the body's own loops. */
	void WeaponLoops(EStyle Style, UAnimationAsset*& Idle, UAnimationAsset*& Walk, UAnimationAsset*& Run);
	/** Loads a combat clip once. A miss is remembered, so a missing file is not looked up every frame. */
	UAnimationAsset* FindClip(const TCHAR* Path);
	UAnimationAsset* HitClip();
	UAnimationAsset* CastClip();
	UAnimationAsset* WaveClip();
}

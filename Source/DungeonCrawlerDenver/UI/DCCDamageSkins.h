#pragma once

#include "CoreMinimal.h"

/**
 * Damage numbers you can tell apart (2026-11-23, Zoe: "color code the damage numbers or find some way of
 * differentiating people's damage ... maybe we could even have 'damage skins' ... It's just a cosmetic").
 *
 * Every player's numbers come out in their own colour (PlayerColour), and your own are a size bigger. A damage skin
 * is a Den prize-counter cosmetic in the "Numbers" slot (DCCCosmetics): it changes how your numbers look and move
 * for everyone. Purely cosmetic. Drawn by ADCCFloatingText.
 */
namespace DCCDamageSkins
{
	enum class EMotion : uint8
	{
		Rise,     // straight up
		Flicker,  // up fast, shimmering (fire)
		Drift,    // slow, sinking a little at the end (ice)
		Wobble,   // side to side (toxic)
		Pop,      // bursts big, settles (gold)
		Glitch,   // jumps about (static)
		Stamp,    // slams down, holds, fades (the repo notice)
	};

	/** How a picture skin's number arrives (2026-12-05, Zoe: "some slight effect when they show up ... slightly glowing for
	 *  the lava or an emphasis on the stamped ones"). Drawn by ADCCFloatingText::DrawSprites. */
	enum class EEntrance : uint8
	{
		None,
		LavaGlow,     // a slow orange pulse behind it, embers drifting up
		Stamp,        // tilted, slams down, the number shakes, a puff of dust on impact
		Shine,        // a sparkle sweeps across it, warm glow
		NeonFlicker,  // stutters on like a sign warming up, then hums
		Frost,        // a cold white flash, snow specks drifting down
	};

	struct FSkin
	{
		FName Id;
		const TCHAR* Name;
		const TCHAR* Blurb;
		int32 Price = 0;
		FLinearColor Main;
		FLinearColor Glow;
		float Scale = 1.0f;
		const TCHAR* Prefix = TEXT("");
		const TCHAR* Suffix = TEXT("");
		EMotion Motion = EMotion::Rise;
		/** A picture skin (2026-12-05): the folder under /Game/DCC/UI/DamageDigits holding T_<Digits>_0..9, cut from a
		 *  sheet by Tools/cut_damage_digits.py and imported by Tools/import_damage_digits.py. Drawn by the HUD instead of
		 *  text (ADCCFloatingText::DrawSprites). Null is a text skin. Prefix and Suffix are not drawn on a picture skin. */
		const TCHAR* Digits = nullptr;
		EEntrance Entrance = EEntrance::None;
	};

	/** The ten digit textures of a picture skin, loaded once and kept. Empty if the folder is missing (text is drawn). */
	const TArray<class UTexture2D*>& DigitTextures(const TCHAR* Digits);
	/** A white picture from /Game/DCC/UI/DamageDigits, tinted by the caller: T_DamageBurst (a crit's star), T_DamageGlow,
	 *  T_DamageRing, T_DamageSparkle (the entrances). Null if missing. */
	class UTexture2D* FxTexture(const TCHAR* Name);

	const TArray<FSkin>& All();
	const FSkin* Find(FName Id);

	/** A player's own colour: the roster's are fixed (CJ orange, Scott blue...), anyone else gets one from their name. */
	FLinearColor PlayerColour(const FString& Name);
}

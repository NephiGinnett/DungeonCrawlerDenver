#pragma once

#include "CoreMinimal.h"

class ADCCCharacterBase;

/**
 * THE BOSS BATTLE HUD'S INPUT (2026-11-29, Zoe: "set up some kind of professional looking boss battle system ... rely on what
 * we have rather than drawing it new").
 *
 * An arena describes its boss fight with one of these (ADCCArcadeArena::GetBossPanel), every frame, for the viewer, and the
 * HUD (UI/DCCHUD_Boss.cpp) draws it in the game's own look: DCCLook's fonts and palette, the same panel treatment as the
 * other HUD panels, the segmented bar the player's own health uses, and the intro card. A boss fight therefore costs one
 * override and no drawing code. The Red Rock Resinator is the first; Siege's wall already goes through it by default.
 *
 * Plain data. Colours are the boss's accent; the rest (the panel, the text, the bar sockets) come from the look.
 */
struct FDCCBossChip
{
	FString Text;                 // "FIRE x2"
	FLinearColor Colour = FLinearColor::White;
	int32 MinTier = 0;            // the intel tier the viewer needs to see it (see ADCCHUD::IntelTierFor)
	FString Prefix;               // "WEAK", "RESISTS", "IMMUNE"
};

struct FDCCBossAdd
{
	TWeakObjectPtr<ADCCCharacterBase> Body;
	float Glow = 0.0f;            // 0..1: channelling, charging, enraged
};

struct FDCCBossMeter
{
	FString Label;                // "LAVA"
	FString Value;                // "38%"
	float Fraction = 0.0f;
	FLinearColor Colour = FLinearColor::White;
};

struct FDCCBossPanel
{
	bool bActive = false;

	FString Kicker;               // "FLOOR BOSS"
	FString Name;                 // "THE RED ROCK RESINATOR"
	FString Title;                // a line under it
	int32 Level = 0;
	FLinearColor Accent = FLinearColor(1.0f, 0.45f, 0.15f);

	/** Its body: the bar is the game's segmented bar off its stats, and the HUD shows exact numbers by intel tier. */
	TWeakObjectPtr<ADCCCharacterBase> Boss;
	/** No body (a wall, a cart): the bar is this fraction. Negative: use Boss. */
	float Fraction = -1.0f;
	/** Notches on the bar, 0..1: phases. */
	TArray<float> Marks;

	/** A cast, channel or telegraph: a labelled bar, and how close it is to being broken (-1 for none). */
	FString CastLabel;
	float CastFraction = -1.0f;
	FLinearColor CastColour = FLinearColor(1.0f, 0.6f, 0.2f);
	FString CastNote;             // "2s"
	float BreakFraction = -1.0f;

	FString AddsLabel;            // "GOLEMS"
	TArray<FDCCBossAdd> Adds;
	TArray<FDCCBossChip> Chips;
	TArray<FDCCBossMeter> Meters;

	/** 0 fighting, 1 won, 2 lost. */
	uint8 Result = 0;
	FString WonLine = TEXT("DEFEATED");
	FString LostLine = TEXT("THE FIGHT IS LOST");
	/** A line under the name on the victory card ("Floor 1 cleared"). Empty: no card. */
	FString WonTitle;
	/** The small line over the name on the victory card. */
	FString WonKicker = TEXT("LEVEL BOSS DEFEATED");

	/** Show the big name card the first time this boss is seen. */
	bool bIntro = true;
	/** The panel takes the slot of the arena's status strip (the strip is hidden while it is up). */
	bool bTakesTopSlot = true;
};

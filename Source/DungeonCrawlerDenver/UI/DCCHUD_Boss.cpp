// THE BOSS BATTLE HUD (2026-11-29). Zoe: "set up some kind of professional looking boss battle system ... rely on what we have
// rather than drawing it new."
//
// Nothing here is new design language. It is assembled from what the other menus already use:
//   * UI/DCCLook      the fonts (Head, Caps, Body) and the palette (Fill, Panel, Ink, Dim, Radius) of the player's chosen look,
//                     so it follows SETTINGS > STYLE with every other panel;
//   * UI/DCCHudPaint  the panel treatment: a dark box with an Edge colour is drawn by Slate as the look's rounded window;
//   * DrawSegmentedBar the game's own block health bar, the one the player's vitals use, so a boss's health reads the same;
//   * FDCCUiScaleScope grows the whole panel with the screen and the MENU SIZE setting, like every other panel;
//   * the old LEVEL BOSS card's slot, restyled: one intro card for every boss.
// An arena only fills a FDCCBossPanel (Arcade/DCCBossPanel.h); this file draws it.
//
// Layout (revised the same day, Zoe: it should float above the boss like a bigger health bar, only while you look at it):
//   a slim one-line strip in the arena status strip's slot carries the fight's numbers (the hum, the adds, the lava), and the
//   panel below floats above the boss's head while it is on screen:
//
//   FLOOR BOSS  .  LV 9                                      [WEAK FIRE x2] [WEAK BLUNT x2] [RESISTS ...]
//   THE RED ROCK RESINATOR
//   Platinum mine, meltdown in progress
//   [##########][##########][######    ][          ]   the segmented bar (notches mark phases)
//   =============================--------               a trailing strip: what the last hit took (it eases off)
//   3,200 / 3,200
//   THE HUM  2s   [#######-----]    BREAK [###---] 40%
//   GOLEMS 4/4  [bar][bar][bar][bar]                       LAVA [######----] 38%

#include "UI/DCCHUD.h"

#include "Arcade/DCCArcadeArena.h"
#include "Arcade/DCCArcadeGames.h"
#include "Characters/DCCCharacterBase.h"
#include "Components/CapsuleComponent.h"
#include "Characters/DCCEnemyCharacter_Resinator.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"
#include "Skills/DCCSkillComponent.h"
#include "Stats/DCCStatsComponent.h"
#include "UI/DCCHudPaint.h"
#include "UI/DCCLook.h"

namespace
{
	FLinearColor WithA(FLinearColor C, float A)
	{
		C.A = A;
		return C;
	}
	const FLinearColor Mint(0.45f, 1.0f, 0.6f);
	const FLinearColor Red(1.0f, 0.38f, 0.35f);
}

ADCCArcadeArena* ADCCHUD::FindArcadeArena()
{
	if (!CachedArena.IsValid() && GetWorld() && GetWorld()->GetTimeSeconds() >= NextArenaLookup)
	{
		NextArenaLookup = GetWorld()->GetTimeSeconds() + 1.0f;
		for (TActorIterator<ADCCArcadeArena> It(GetWorld()); It; ++It)
		{
			CachedArena = *It;
			break;
		}
	}
	return CachedArena.Get();
}

int32 ADCCHUD::IntelTierFor(ADCCCharacterBase* Viewer, ADCCCharacterBase* Target)
{
	// Perception rank 1+: exact hit points. 3+: weaknesses. 6+: resistances and immunities. The old miner's note in the Center
	// counts as 3 for the golems and the Resinator.
	int32 Tier = 0;
	if (Viewer && Viewer->Skills)
	{
		const int32 Rank = Viewer->Skills->GetSkillRank(TEXT("Perception"));
		Tier = Rank >= 6 ? 3 : Rank >= 3 ? 2 : Rank >= 1 ? 1 : 0;
	}
	if (Viewer && Target && Cast<ADCCEnemyCharacter_RedGolem>(Target) && Viewer->GetPlayerState())
	{
		const ADCCArcadeClimb* Climb = FindClimbArena();
		if (Climb && Climb->IsBriefed(Viewer->GetPlayerState()->GetPlayerName()))
		{
			Tier = FMath::Max(Tier, 3);
		}
	}
	return Tier;
}

/** The card that announces a boss: the kicker, its name, a line under it, between two rules that grow out from the middle. */
void ADCCHUD::DrawBossIntroCard(const FString& Kicker, const FString& Name, const FString& Title, const FLinearColor& Accent, float Alpha, float Grow)
{
	if (!Canvas || Alpha <= 0.01f)
	{
		return;
	}
	FDCCUiScaleScope Scale(this);
	const DCCLook::FLook& L = DCCLook::Get();
	const FSlateFontInfo KickerFont = DCCLook::Caps(12.0f);
	const FSlateFontInfo NameFont = DCCLook::Head(40.0f);
	const FSlateFontInfo TitleFont = DCCLook::Body(14.0f);
	const float KW = DCCHudPaint::Measure(Kicker, KickerFont).X, NW = DCCHudPaint::Measure(Name, NameFont).X;
	const float TW = DCCHudPaint::Measure(Title, TitleFont).X;
	const float CardW = FMath::Max3(KW, NW, TW) + 150.0f;
	const float CardH = Title.IsEmpty() ? 112.0f : 138.0f;
	const float CX = Canvas->SizeX * 0.5f;
	const float X = CX - CardW * 0.5f, Y = Canvas->SizeY * 0.17f - (1.0f - Alpha) * 12.0f;

	DrawStyledRect(WithA(L.Fill, 0.88f * Alpha), X, Y, CardW, CardH, L.Radius, WithA(Accent, 0.6f * Alpha));
	const float RuleW = (CardW - 40.0f) * FMath::Clamp(Grow, 0.0f, 1.0f);
	DrawStyledRect(WithA(Accent, 0.95f * Alpha), CX - RuleW * 0.5f, Y + 2.0f, RuleW, 2.0f, 0.0f, FLinearColor::Transparent);
	DrawStyledRect(WithA(Accent, 0.95f * Alpha), CX - RuleW * 0.5f, Y + CardH - 4.0f, RuleW, 2.0f, 0.0f, FLinearColor::Transparent);
	DrawSlateText(Kicker, KickerFont, WithA(Accent, Alpha), CX - KW * 0.5f, Y + 16.0f);
	DrawSlateText(Name, NameFont, WithA(L.Ink, Alpha), CX - NW * 0.5f, Y + 36.0f);
	if (!Title.IsEmpty())
	{
		DrawSlateText(Title, TitleFont, WithA(L.Dim, Alpha), CX - TW * 0.5f, Y + 94.0f);
	}
}

void ADCCHUD::DrawBossBattle()
{
	bBossPanelUp = false;
	if (!Canvas || !GetWorld() || !PlayerOwner)
	{
		return;
	}
	ADCCArcadeArena* Arena = FindArcadeArena();
	ADCCCharacterBase* Viewer = GetOwningCrawler();
	FDCCBossPanel P;
	if (!Arena || !Viewer || !Arena->GetBossPanel(Viewer, P) || !P.bActive)
	{
		BossIntroKey.Reset();
		return;
	}
	bBossPanelUp = P.bTakesTopSlot;

	const double Now = GetWorld()->GetRealTimeSeconds();
	const float Dt = FMath::Clamp(float(Now - BossLastTick), 0.0f, 0.1f);
	BossLastTick = Now;
	if (BossIntroKey != P.Name)
	{
		BossIntroKey = P.Name;
		BossIntroAt = Now;
		BossPanelAt = Now;
		BossChip = -1.0f;
		BossLastFrac = -1.0f;
	}

	// How much health is left, for the bar's trailing strip and the hit flash.
	ADCCCharacterBase* Boss = P.Boss.Get();
	float Frac = FMath::Clamp(P.Fraction, 0.0f, 1.0f);
	if (Boss && Boss->Stats)
	{
		Frac = Boss->Stats->MaxHitPoints > 0 ? FMath::Clamp(float(Boss->Stats->CurrentHitPoints) / Boss->Stats->MaxHitPoints, 0.0f, 1.0f) : 0.0f;
	}
	if (BossLastFrac >= 0.0f && Frac < BossLastFrac - 0.0004f)
	{
		BossFlashAt = Now;
		BossChipHoldUntil = Now + 0.45;
	}
	if (BossChip < 0.0f || Frac > BossChip)
	{
		BossChip = Frac;
	}
	else if (Now > BossChipHoldUntil)
	{
		BossChip = FMath::Max(Frac, BossChip - 0.4f * Dt);
	}
	BossLastFrac = Frac;

	const int32 Tier = Boss ? IntelTierFor(Viewer, Boss) : 0;

	// The intro card, the first few seconds a boss is on screen.
	if (P.bIntro)
	{
		const float Age = float(Now - BossIntroAt);
		constexpr float Hold = 4.8f;
		if (Age < Hold)
		{
			DrawBossIntroCard(P.Kicker.IsEmpty() ? TEXT("BOSS") : P.Kicker, P.Name, P.Title, P.Accent,
				FMath::Min(FMath::Clamp(Age / 0.5f, 0.0f, 1.0f), FMath::Clamp((Hold - Age) / 0.8f, 0.0f, 1.0f)), FMath::Clamp(Age / 0.9f, 0.0f, 1.0f));
			if (Age < Hold - 0.6f)
			{
				BossPanelAt = Now; // the panel waits for the card to finish, then slides in
				return;
			}
		}
	}

	FDCCUiScaleScope Scale(this);
	const DCCLook::FLook& L = DCCLook::Get();
	const float Ui = FMath::Max(UiScale, 0.01f);
	const float W = Canvas->SizeX, H = Canvas->SizeY;
	const float T = FMath::Clamp(float(Now - BossPanelAt) / 0.35f, 0.0f, 1.0f);
	// It steps back when nothing is happening (2026-12-04, Zoe: "it's also just way too much ... the health bar and weaknesses are
	// okay if they fade out a bit"): full strength for a few seconds after a hit or while the boss is casting, then about half.
	const double LastBusy = FMath::Max(BossFlashAt, BossPanelAt);
	const float Quiet = P.CastFraction >= 0.0f ? 0.0f : FMath::Clamp(float(Now - LastBusy - 3.0) / 1.5f, 0.0f, 1.0f);
	const float Alpha = (1.0f - FMath::Pow(1.0f - T, 3.0f)) * FMath::Lerp(1.0f, 0.5f, Quiet);
	// The weakness chips have said their piece after the first few seconds: they fade further, and come back on a hit.
	const float ChipFade = FMath::Lerp(1.0f, 0.45f, FMath::Clamp(float(Now - BossPanelAt - 6.0) / 2.0f, 0.0f, 1.0f) * Quiet);

	const FSlateFontInfo NameFont = DCCLook::Head(15.0f);
	const FSlateFontInfo SmallCaps = DCCLook::Caps(8.0f);
	const FSlateFontInfo LabelFont = DCCLook::Caps(9.0f);
	const FSlateFontInfo NumFont = DCCLook::Body(10.0f);
	auto Width = [](const FString& S, const FSlateFontInfo& F) { return float(DCCHudPaint::Measure(S, F).X); };
	auto Say = [&](const FString& S, const FSlateFontInfo& F, const FLinearColor& C, float X, float Y) { DrawSlateText(S, F, WithA(C, C.A * Alpha), X, Y); };

	// The slim strip that takes the arena status strip's slot: the fight's own numbers, one line. (The boss's own panel is
	// anchored to the boss below.)
	const bool bStripSlot = Arena->ShowsHealth() && bHealthBarUp;
	const float StripY = (bStripSlot ? 84.0f : 14.0f) / Ui;
	if (P.bTakesTopSlot)
	{
		FString Line;
		FLinearColor LineColour = L.Ink;
		if (P.Result == 1) { Line = P.WonLine; LineColour = Mint; }
		else if (P.Result == 2) { Line = P.LostLine; LineColour = Red; }
		else
		{
			Line = P.Name;
			if (P.CastFraction >= 0.0f)
			{
				Line += TEXT("      ") + P.CastLabel + (P.CastNote.IsEmpty() ? FString() : TEXT("  ") + P.CastNote);
			}
			if (P.Adds.Num() > 0)
			{
				int32 Alive = 0;
				for (const FDCCBossAdd& Add : P.Adds)
				{
					const ADCCCharacterBase* Body = Add.Body.Get();
					Alive += Body && Body->IsAlive() ? 1 : 0;
				}
				Line += FString::Printf(TEXT("      %s %d/%d"), *P.AddsLabel, Alive, P.Adds.Num());
			}
			for (const FDCCBossMeter& M : P.Meters)
			{
				Line += FString::Printf(TEXT("      %s %s"), *M.Label, *M.Value);
			}
		}
		const float LW = Width(Line, LabelFont);
		const float SX = (W - LW - 36.0f) * 0.5f;
		DrawStyledRect(WithA(L.Fill, 0.82f * Alpha), SX, StripY, LW + 36.0f, 26.0f, L.Radius, WithA(P.Accent, 0.45f * Alpha));
		DrawStyledRect(WithA(P.Accent, 0.9f * Alpha), SX + L.Radius, StripY, LW + 36.0f - 2.0f * L.Radius, 2.0f, 0.0f, FLinearColor::Transparent);
		const bool bCasting = P.Result == 0 && P.CastFraction >= 0.0f;
		Say(Line, LabelFont, bCasting ? P.CastColour : LineColour, SX + 18.0f, StripY + 7.0f);
		BossPanelBottom = (StripY + 26.0f) * Ui;
	}
	if (P.Result == 1 && !P.WonTitle.IsEmpty())
	{
		// The victory card: the same card as the intro, in green, for a few seconds.
		if (BossWonAt < 0.0)
		{
			BossWonAt = Now;
		}
		const float Age = float(Now - BossWonAt);
		constexpr float Hold = 6.5f;
		if (Age < Hold)
		{
			DrawBossIntroCard(P.WonKicker, P.Name, P.WonTitle, Mint,
				FMath::Min(FMath::Clamp(Age / 0.5f, 0.0f, 1.0f), FMath::Clamp((Hold - Age) / 0.8f, 0.0f, 1.0f)), FMath::Clamp(Age / 0.9f, 0.0f, 1.0f));
		}
	}
	else if (P.Result == 0)
	{
		BossWonAt = -1.0;
	}
	if (P.Result != 0)
	{
		return; // over: the strip says how it ended
	}

	// Where the panel goes: above the boss's head while the boss is on screen, like a larger health bar; with no body to
	// anchor to (a wall), under the strip. Looking away hides it.
	const float PW = 290.0f, Pad = 12.0f; // narrower (2026-11-30: it covered the Resinator's face)
	float PX = (W - PW) * 0.5f, PY = StripY + 36.0f;
	if (Boss)
	{
		const UCapsuleComponent* Capsule = Boss->GetCapsuleComponent();
		const float HalfH = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 200.0f;
		const FVector Centre = Boss->GetActorLocation();
		// The top of the body, not of the capsule: the Resinator is far taller than his capsule, so the bar sat on his face.
		const float TopZ = Boss->GetMesh() ? FMath::Max(Boss->GetMesh()->Bounds.GetBox().Max.Z, Centre.Z + HalfH) : Centre.Z + HalfH;
		FVector2D HeadScreen, CentreScreen;
		const bool bHead = PlayerOwner->ProjectWorldLocationToScreen(FVector(Centre.X, Centre.Y, TopZ + 120.0f), HeadScreen, false);
		const bool bCentre = PlayerOwner->ProjectWorldLocationToScreen(Centre, CentreScreen, false);
		const float Distance = FVector::Dist(Viewer->GetActorLocation(), Centre);
		const bool bSeen = bHead && bCentre && Distance < 9000.0f && CentreScreen.X > 0.0f && CentreScreen.X < W * Ui && CentreScreen.Y > 0.0f && CentreScreen.Y < H * Ui;
		if (!bSeen)
		{
			return;
		}
		PX = FMath::Clamp(HeadScreen.X / Ui - PW * 0.5f, 8.0f, W - PW - 8.0f);
		PY = HeadScreen.Y / Ui; // fixed up below, once the height is known
	}

	// What goes in it.
	struct FPill { FString Text; FLinearColor Colour; float Wd; };
	TArray<FPill> Pills;
	bool bAnyHidden = false;
	for (const FDCCBossChip& Chip : P.Chips)
	{
		if (Chip.MinTier <= Tier)
		{
			const FString Text = Chip.Prefix.IsEmpty() ? Chip.Text : Chip.Prefix + TEXT("  ") + Chip.Text;
			Pills.Add({ Text, Chip.Colour, Width(Text, SmallCaps) + 16.0f });
		}
		else
		{
			bAnyHidden = true;
		}
	}
	if (bAnyHidden && Tier < 2)
	{
		Pills.Add({ TEXT("WEAKNESSES UNKNOWN"), L.Dim, Width(TEXT("WEAKNESSES UNKNOWN"), SmallCaps) + 16.0f });
	}
	FString Hp = FString::Printf(TEXT("%d%%"), FMath::CeilToInt(Frac * 100.0f));
	if (Boss && Boss->Stats && Tier >= 1)
	{
		Hp = FString::Printf(TEXT("%s / %s"), *FText::AsNumber(Boss->Stats->CurrentHitPoints).ToString(), *FText::AsNumber(Boss->Stats->MaxHitPoints).ToString());
	}
	const float HpW = Width(Hp, NumFont);
	// Chips go in rows under the bar, to the left of the hit points on the first row.
	TArray<int32> RowOf;
	int32 Rows = Pills.Num() > 0 ? 1 : 0;
	{
		float X = 0.0f;
		for (int32 i = 0; i < Pills.Num(); ++i)
		{
			const float Budget = PW - Pad * 2.0f - (Rows <= 1 ? HpW + 12.0f : 0.0f);
			if (X > 0.0f && X + Pills[i].Wd > Budget)
			{
				++Rows;
				X = 0.0f;
			}
			RowOf.Add(Rows - 1);
			X += Pills[i].Wd + 5.0f;
		}
	}
	const bool bCast = P.CastFraction >= 0.0f;
	const float NameH = 24.0f, BarBlockH = 36.0f, RowH = 21.0f;
	const float PH = 8.0f + NameH + BarBlockH + FMath::Max(1, Rows) * RowH + (bCast ? 24.0f : 0.0f) + 6.0f;
	if (Boss)
	{
		// Above the head; when the head is too high on screen for that, docked at the top (it used to slide down over him).
		const float Top = (bStripSlot ? 112.0f : 50.0f) / Ui;
		PY = PY - PH - 4.0f >= Top ? PY - PH - 4.0f : Top;
	}
	const float Y0 = PY - (1.0f - Alpha) * 14.0f;

	DrawStyledRect(WithA(L.Fill, 0.88f * Alpha), PX, Y0, PW, PH, L.Radius, WithA(P.Accent, 0.55f * Alpha));
	DrawStyledRect(WithA(P.Accent, 0.95f * Alpha), PX + L.Radius, Y0, PW - 2.0f * L.Radius, 2.0f, 0.0f, FLinearColor::Transparent);

	// The name, and its level on the right.
	Say(P.Name, NameFont, L.Ink, PX + Pad, Y0 + 7.0f);
	if (P.Level > 0)
	{
		const FString Lv = FString::Printf(TEXT("LV %d"), P.Level);
		Say(Lv, SmallCaps, P.Accent, PX + PW - Pad - Width(Lv, SmallCaps), Y0 + 12.0f);
	}

	// The bar: the game's segmented bar off the boss's stats, or the same blocks off a fraction; notches, a flash when hit, and
	// a strip under it that shows what the last hit took.
	const float BarW = PW - Pad * 2.0f - 16.0f, BarX = PX + Pad + 8.0f, BarTop = Y0 + 8.0f + NameH + 6.0f, BarH = 12.0f;
	if (Boss && Boss->Stats)
	{
		DrawSegmentedBar(Boss->Stats, PX + PW * 0.5f, BarTop, BarW, BarH, WithA(P.Accent, Alpha), false);
	}
	else
	{
		constexpr int32 Blocks = 10;
		constexpr float Gap = 4.0f;
		const float SegW = (BarW - Gap * (Blocks - 1)) / Blocks;
		DrawStyledRect(FLinearColor(0.02f, 0.03f, 0.06f, 0.7f * Alpha), BarX - 8.0f, BarTop - 8.0f, BarW + 16.0f, BarH + 16.0f, 0.0f, FLinearColor::Transparent);
		for (int32 i = 0; i < Blocks; ++i)
		{
			const float SX = BarX + i * (SegW + Gap);
			DrawStyledRect(FLinearColor(0.10f, 0.11f, 0.15f, 0.95f * Alpha), SX, BarTop, SegW, BarH, 0.0f, FLinearColor::Transparent);
			const float Part = FMath::Clamp(Frac * Blocks - i, 0.0f, 1.0f);
			if (Part > 0.0f)
			{
				DrawStyledRect(WithA(P.Accent, Alpha), SX, BarTop, SegW * Part, BarH, 0.0f, FLinearColor::Transparent);
			}
		}
	}
	for (const float Mark : P.Marks)
	{
		DrawStyledRect(WithA(FLinearColor::White, 0.5f * Alpha), BarX + BarW * Mark - 1.0f, BarTop - 4.0f, 2.0f, BarH + 8.0f, 0.0f, FLinearColor::Transparent);
	}
	const float SinceHit = float(Now - BossFlashAt);
	if (SinceHit < 0.22f)
	{
		DrawStyledRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.38f * (1.0f - SinceHit / 0.22f) * Alpha), BarX, BarTop, BarW, BarH, 0.0f, FLinearColor::Transparent);
	}
	const float TrailY = BarTop + BarH + 10.0f;
	DrawStyledRect(WithA(L.Panel, 0.9f * Alpha), BarX, TrailY, BarW, 3.0f, 0.0f, FLinearColor::Transparent);
	DrawStyledRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.55f * Alpha), BarX, TrailY, BarW * BossChip, 3.0f, 0.0f, FLinearColor::Transparent);
	DrawStyledRect(WithA(P.Accent, 0.95f * Alpha), BarX, TrailY, BarW * Frac, 3.0f, 0.0f, FLinearColor::Transparent);

	// Under it: weakness chips, and the hit points at the right of the first row.
	const float RowsTop = TrailY + 10.0f;
	{
		TArray<float> RowX;
		RowX.Init(0.0f, FMath::Max(1, Rows));
		for (int32 i = 0; i < Pills.Num(); ++i)
		{
			const int32 R = RowOf[i];
			const float PxX = PX + Pad + RowX[R], PyY = RowsTop + R * RowH;
			DrawStyledRect(WithA(Pills[i].Colour, 0.16f * Alpha * ChipFade), PxX, PyY, Pills[i].Wd, 17.0f, 8.5f, WithA(Pills[i].Colour, 0.6f * Alpha * ChipFade));
			Say(Pills[i].Text, SmallCaps, WithA(Pills[i].Colour, ChipFade), PxX + 8.0f, PyY + 4.0f);
			RowX[R] += Pills[i].Wd + 5.0f;
		}
	}
	Say(Hp, NumFont, L.Ink, PX + PW - Pad - HpW, RowsTop + 1.0f);

	// A cast: its label and time, its bar, and how close it is to breaking.
	if (bCast)
	{
		const float Y = RowsTop + FMath::Max(1, Rows) * RowH + 2.0f;
		const FString Label = P.CastNote.IsEmpty() ? P.CastLabel : P.CastLabel + TEXT("  ") + P.CastNote;
		Say(Label, LabelFont, P.CastColour, PX + Pad, Y);
		const float LabelW = FMath::Max(Width(Label, LabelFont) + 10.0f, 112.0f);
		const float BreakBlock = P.BreakFraction >= 0.0f ? 112.0f : 0.0f;
		const float CastW = FMath::Max(24.0f, PW - Pad * 2.0f - LabelW - BreakBlock);
		DrawStyledRect(WithA(L.Panel, 0.9f * Alpha), PX + Pad + LabelW, Y + 3.0f, CastW, 7.0f, 3.5f, FLinearColor::Transparent);
		DrawStyledRect(WithA(P.CastColour, 0.95f * Alpha), PX + Pad + LabelW, Y + 3.0f, CastW * FMath::Clamp(P.CastFraction, 0.0f, 1.0f), 7.0f, 3.5f, FLinearColor::Transparent);
		if (P.BreakFraction >= 0.0f)
		{
			const float BX = PX + PW - Pad - BreakBlock + 8.0f;
			const float Br = FMath::Clamp(P.BreakFraction, 0.0f, 1.0f);
			Say(TEXT("BREAK"), SmallCaps, L.Dim, BX, Y + 1.0f);
			DrawStyledRect(WithA(L.Panel, 0.9f * Alpha), BX + 34.0f, Y + 3.0f, 52.0f, 7.0f, 3.5f, FLinearColor::Transparent);
			DrawStyledRect(WithA(Br >= 1.0f ? Mint : FLinearColor(1.0f, 0.82f, 0.3f), 0.95f * Alpha), BX + 34.0f, Y + 3.0f, 52.0f * Br, 7.0f, 3.5f, FLinearColor::Transparent);
		}
	}
}


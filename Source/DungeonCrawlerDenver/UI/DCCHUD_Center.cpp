// The Center's HUD (2026-11-29): the intel line under an enemy's health bar, the Resinator's boss bar and warnings, and the
// shimmer over the whole screen while the hum runs. The arena (Arcade/DCCMountainCenter.cpp) does the rest of the screen's
// work (the camera shake and the fringing); this is the layer drawn on top.
//
// INTEL (Zoe: "one of our perception style skills can provide Intel about enemies like HP or weaknesses at higher levels"):
//   Perception rank 1+   exact hit points
//   rank 3+              what they are Vulnerable to
//   rank 6+              what they Resist and are Immune to
//   The old miner's note in the Center gives rank 3 for the golems and the Resinator, to whoever read it.
// Resistances replicate (UDCCStatsComponent::DamageResistanceLevels), so this reads the same on every machine.

#include "UI/DCCHUD.h"

#include "Arcade/DCCArcadeGames.h"
#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCEnemyCharacter_Resinator.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Skills/DCCSkillComponent.h"
#include "Stats/DCCDamageTypes.h"
#include "Stats/DCCStatsComponent.h"

namespace
{
	const FLinearColor Dim(0.82f, 0.78f, 0.72f);
	const FLinearColor Panel(0.03f, 0.02f, 0.015f, 0.82f);
	const FLinearColor Amber(1.0f, 0.68f, 0.25f);
}

ADCCArcadeClimb* ADCCHUD::FindClimbArena()
{
	if (!CachedClimb.IsValid() && GetWorld() && GetWorld()->GetTimeSeconds() >= NextClimbLookup)
	{
		NextClimbLookup = GetWorld()->GetTimeSeconds() + 1.0f;
		for (TActorIterator<ADCCArcadeClimb> It(GetWorld()); It; ++It)
		{
			CachedClimb = *It;
			break;
		}
	}
	return CachedClimb.Get();
}

void ADCCHUD::DrawIntelFor(ADCCCharacterBase* Viewer, ADCCCharacterBase* Target, const FVector2D& BarPos, float BarWidth)
{
	if (!Viewer || !Target || !Target->Stats || !Canvas || !Viewer->IsHostileTo(Target))
	{
		return;
	}
	const int32 Tier = IntelTierFor(Viewer, Target);
	if (Tier <= 0)
	{
		return;
	}

	UFont* Font = GEngine->GetSmallFont();
	float Y = BarPos.Y + 14.0f;
	auto Line = [&](const FString& Text, const FLinearColor& Colour)
	{
		float W = 0.0f, H = 0.0f;
		GetTextSize(Text, W, H, Font, 0.9f);
		DrawText(Text, Colour, BarPos.X - W * 0.5f, Y, Font, 0.9f);
		Y += H + 1.0f;
	};

	Line(FString::Printf(TEXT("%s / %s"), *FText::AsNumber(Target->Stats->CurrentHitPoints).ToString(), *FText::AsNumber(Target->Stats->MaxHitPoints).ToString()),
		FLinearColor(1.0f, 1.0f, 1.0f));

	FString Weak, Resists, Immune;
	for (int32 i = 1; i < static_cast<int32>(EDCCDamageType::MAX); ++i)
	{
		const EDCCDamageType Type = static_cast<EDCCDamageType>(i);
		const TCHAR* Name = ADCCEnemyCharacter_RedGolem::DamageTypeName(Type);
		switch (Target->Stats->GetResistanceLevel(Type))
		{
		case EDCCResistanceLevel::Vulnerable: Weak += (Weak.IsEmpty() ? TEXT("") : TEXT(", ")) + FString(Name); break;
		case EDCCResistanceLevel::Resistant: Resists += (Resists.IsEmpty() ? TEXT("") : TEXT(", ")) + FString(Name); break;
		case EDCCResistanceLevel::Immune: Immune += (Immune.IsEmpty() ? TEXT("") : TEXT(", ")) + FString(Name); break;
		default: break;
		}
	}
	if (Tier >= 2 && !Weak.IsEmpty())
	{
		Line(FString::Printf(TEXT("WEAK  %s  x2"), *Weak), FLinearColor(1.0f, 0.62f, 0.2f));
	}
	if (Tier >= 3 && !Resists.IsEmpty())
	{
		Line(FString::Printf(TEXT("RESISTS  %s  x0.5"), *Resists), FLinearColor(0.6f, 0.75f, 0.95f));
	}
	if (Tier >= 3 && !Immune.IsEmpty())
	{
		Line(FString::Printf(TEXT("IMMUNE  %s"), *Immune), FLinearColor(0.62f, 0.62f, 0.66f));
	}
}

void ADCCHUD::DrawCenterFx()
{
	if (!Canvas || !GetWorld() || !PlayerOwner)
	{
		return;
	}
	ADCCArcadeClimb* Climb = FindClimbArena();
	const APawn* Pawn = PlayerOwner->GetPawn();
	// The Center's fight, or the hidden boss's grotto (2026-12-08): HumShimmerFor is 0 anywhere else.
	if (!Climb || !Pawn || !((Climb->CenterEngaged() && Climb->InCenter(Pawn)) || Climb->InGrotto(Pawn)))
	{
		return;
	}
	const float W = Canvas->SizeX, H = Canvas->SizeY;
	const float T = GetWorld()->GetTimeSeconds();
	UFont* Large = GEngine->GetLargeFont();
	UFont* Small = GEngine->GetSmallFont();
	auto Centred = [this](const FString& Text, UFont* Font, const FLinearColor& Colour, float CX, float Y)
	{
		float TW = 0.0f, TH = 0.0f;
		GetTextSize(Text, TW, TH, Font, 1.0f);
		DrawText(Text, Colour, CX - TW * 0.5f, Y, Font, 1.0f);
	};

	// The shimmer: thin pale bands drifting down the whole screen and kinking sideways, over a flush of heat at the edges.
	const float Shimmer = Climb->HumShimmerFor(Pawn);
	if (Shimmer > 0.01f)
	{
		constexpr int32 Bands = 16;
		for (int32 k = 0; k < Bands; ++k)
		{
			const float Y = FMath::Fmod(T * (70.0f + 90.0f * Shimmer) + k * (H / Bands), H);
			const float Shift = FMath::Sin(T * 9.0f + k * 1.3f) * 26.0f * Shimmer;
			const float Thick = 3.0f + 9.0f * Shimmer * (0.5f + 0.5f * FMath::Sin(T * 5.0f + k));
			DrawStyledRect(FLinearColor(1.0f, 0.82f, 0.62f, 0.07f * Shimmer + 0.02f), Shift, Y, W, Thick, 0.0f, FLinearColor::Transparent);
		}
		const float Heat = 0.10f + 0.16f * Shimmer * (0.6f + 0.4f * FMath::Sin(T * 12.0f));
		DrawStyledRect(FLinearColor(0.9f, 0.15f, 0.04f, Heat), 0.0f, 0.0f, W, 46.0f, 0.0f, FLinearColor::Transparent);
		DrawStyledRect(FLinearColor(0.9f, 0.15f, 0.04f, Heat), 0.0f, H - 46.0f, W, 46.0f, 0.0f, FLinearColor::Transparent);
		DrawStyledRect(FLinearColor(0.9f, 0.15f, 0.04f, Heat), 0.0f, 0.0f, 40.0f, H, 0.0f, FLinearColor::Transparent);
		DrawStyledRect(FLinearColor(0.9f, 0.15f, 0.04f, Heat), W - 40.0f, 0.0f, 40.0f, H, 0.0f, FLinearColor::Transparent);
	}
}

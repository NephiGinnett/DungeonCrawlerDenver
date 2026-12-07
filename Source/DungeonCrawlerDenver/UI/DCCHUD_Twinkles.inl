// Included at the end of DCCHUD.cpp. Twinkles (2026-12-07, Zoe's fix list #28: "a twinkle on points of interest (herbs,
// for example)"): a small four-pointed glint, drawn by this machine alone, over things worth walking to: the meadow's
// herbs, gear lying on the ground, chests with something left for you, and bodies that still have loot. The list is
// gathered twice a second (typed actor iterators, cheap), and only what is within 30 m and in front of the camera draws.
#include "Arcade/DCCArcadeGames.h"
#include "Arcade/DCCSupplyChest.h"
#include "Items/DCCLootContainer.h"
#include "Items/DCCPickup.h"

void ADCCHUD::DrawTwinkles(ADCCCharacterBase* Crawler)
{
	UWorld* World = GetWorld();
	APlayerController* PC = GetOwningPlayerController();
	if (!World || !Canvas || !PC || !Crawler || IsMenuVisible())
	{
		return;
	}
	constexpr float Reach = 3000.0f;
	const double Now = World->GetTimeSeconds();
	const FVector Me = Crawler->GetActorLocation();
	if (Now >= TwinkleListAt)
	{
		TwinkleListAt = Now + 0.5;
		TwinkleSpots.Reset();
		const FString MyName = Crawler->GetPlayerState() ? Crawler->GetPlayerState()->GetPlayerName() : FString();
		auto Near = [&Me](const FVector& At) { return FVector::DistSquared(Me, At) < FMath::Square(Reach); };
		for (TActorIterator<ADCCArcadeClimb> It(World); It; ++It)
		{
			TArray<FVector> Herbs;
			It->GetUnpickedHerbs(Herbs);
			for (const FVector& At : Herbs)
			{
				if (Near(At)) { TwinkleSpots.Add(At + FVector(0.0f, 0.0f, 60.0f)); }
			}
		}
		for (TActorIterator<ADCCPickup> It(World); It; ++It)
		{
			if (!It->IsHeld() && !It->EquipmentItemId.IsNone() && !It->IsHidden() && Near(It->GetActorLocation()))
			{
				TwinkleSpots.Add(It->GetActorLocation() + FVector(0.0f, 0.0f, 30.0f));
			}
		}
		for (TActorIterator<ADCCSupplyChest> It(World); It; ++It)
		{
			if (!It->LootedBy.Contains(MyName) && !It->IsHidden() && Near(It->GetActorLocation()))
			{
				TwinkleSpots.Add(It->GetActorLocation() + FVector(0.0f, 0.0f, 90.0f));
			}
		}
		for (TActorIterator<ADCCLootContainer> It(World); It; ++It)
		{
			if (It->HasAnyLoot() && Near(It->GetActorLocation()))
			{
				TwinkleSpots.Add(It->GetActorLocation() + FVector(0.0f, 0.0f, 90.0f));
			}
		}
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			if (*It != Crawler && !It->IsAlive() && It->HasAnyLoot() && Near(It->GetActorLocation()))
			{
				TwinkleSpots.Add(It->GetActorLocation() + FVector(0.0f, 0.0f, 40.0f));
			}
		}
	}
	if (TwinkleSpots.IsEmpty())
	{
		return;
	}
	FVector CamAt;
	FRotator CamRot;
	PC->GetPlayerViewPoint(CamAt, CamRot);
	const FVector Ahead = CamRot.Vector();
	for (int32 i = 0; i < TwinkleSpots.Num(); ++i)
	{
		const FVector& At = TwinkleSpots[i];
		const FVector To = At - CamAt;
		const float Dist = To.Size();
		if (Dist < 150.0f || FVector::DotProduct(To / Dist, Ahead) < 0.2f)
		{
			continue;
		}
		const FVector Screen = Project(At, false);
		if (Screen.Z <= 0.0f || Screen.X < 0.0f || Screen.Y < 0.0f || Screen.X > Canvas->SizeX || Screen.Y > Canvas->SizeY)
		{
			continue;
		}
		// Each glint has its own beat, so a field of herbs shimmers rather than blinking in step.
		const float Beat = 0.5f + 0.5f * FMath::Sin(float(Now) * 3.2f + i * 1.7f);
		const float Fade = 1.0f - FMath::Clamp((Dist - Reach * 0.6f) / (Reach * 0.4f), 0.0f, 1.0f);
		const float Size = FMath::Lerp(5.0f, 13.0f, Beat) * FMath::Clamp(900.0f / Dist, 0.55f, 1.4f);
		const FLinearColor Glint(1.0f, 0.93f, 0.62f, (0.35f + 0.6f * Beat) * Fade);
		const float X = Screen.X, Y = Screen.Y;
		DrawLine(X - Size, Y, X + Size, Y, Glint, 1.5f);
		DrawLine(X, Y - Size * 1.3f, X, Y + Size * 1.3f, Glint, 1.5f);
		const float Small = Size * 0.45f;
		DrawLine(X - Small, Y - Small, X + Small, Y + Small, Glint, 1.0f);
		DrawLine(X - Small, Y + Small, X + Small, Y - Small, Glint, 1.0f);
		DrawRect(FLinearColor(1.0f, 1.0f, 0.9f, Glint.A), X - 1.5f, Y - 1.5f, 3.0f, 3.0f);
	}
}

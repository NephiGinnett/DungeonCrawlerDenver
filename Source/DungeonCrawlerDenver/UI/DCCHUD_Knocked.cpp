// The knocked-teammate marker (2026-12-05, Zoe: "CJ had trouble finding me after I was knocked ... something to show him
// where my body is"). Every downed crawler who is on your side gets a pulsing red cross over the body, seen through walls at
// any distance, with their name, how far, and their death-save pips. Look away and it becomes an arrow on the screen's
// edge pointing the way. Inside InteractionRange it says what E does. All of it reads replicated state (bIsDowned, the
// save counts), so a guest sees exactly what the host sees.

#include "UI/DCCHUD.h"

#include "Camera/PlayerCameraManager.h"
#include "Characters/DCCCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

namespace
{
	const FLinearColor KnockRed(1.0f, 0.24f, 0.2f);
	const FLinearColor KnockInk(0.96f, 0.97f, 1.0f);
	const FLinearColor KnockGreen(0.45f, 1.0f, 0.55f);
	const FLinearColor KnockDim(0.3f, 0.3f, 0.34f, 0.85f);

	FString KnockName(const ADCCCharacterBase* Who)
	{
		FString Name = Who->DisplayName.IsEmpty() ? Who->GetActorNameOrLabel() : Who->DisplayName.ToString();
		int32 Cut = INDEX_NONE;
		if (Name.FindChar(TEXT('\n'), Cut) && Cut > 0)
		{
			Name = Name.Left(Cut);
		}
		return Name;
	}
}

void ADCCHUD::DrawKnockedTeammates(ADCCCharacterBase* Crawler)
{
	UWorld* World = GetWorld();
	if (!Crawler || !World || !PlayerOwner || !Canvas || !PlayerOwner->PlayerCameraManager)
	{
		return;
	}

	const float W = Canvas->SizeX, H = Canvas->SizeY;
	const float S = FMath::Max(0.75f, H / 1080.0f);
	const float Time = World->GetRealTimeSeconds();
	const float Pulse = 0.65f + 0.35f * FMath::Sin(Time * 5.0f);
	const FVector CamLoc = PlayerOwner->PlayerCameraManager->GetCameraLocation();
	const FRotator CamRot = PlayerOwner->PlayerCameraManager->GetCameraRotation();
	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();

	auto Centered = [this](const FString& Text, const FLinearColor& Col, float CX, float Y, UFont* Font, float Scale)
	{
		float TW = 0.0f, TH = 0.0f;
		GetTextSize(Text, TW, TH, Font, Scale);
		DrawText(Text, Col, CX - TW * 0.5f, Y, Font, Scale);
		return TH;
	};
	// The medical cross on a dark square: what "a teammate is down here" looks like.
	auto Cross = [this](float CX, float CY, float Size, float Alpha)
	{
		const float Half = Size * 0.5f, Bar = Size * 0.24f, Arm = Size * 0.36f;
		DrawRect(FLinearColor(0.05f, 0.02f, 0.02f, 0.75f * Alpha), CX - Half, CY - Half, Size, Size);
		DrawRect(FLinearColor(KnockRed.R, KnockRed.G, KnockRed.B, Alpha), CX - Half + 2.0f, CY - Half + 2.0f, Size - 4.0f, Size - 4.0f);
		DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, Alpha), CX - Bar * 0.5f, CY - Arm, Bar, Arm * 2.0f);
		DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, Alpha), CX - Arm, CY - Bar * 0.5f, Arm * 2.0f, Bar);
	};

	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		ADCCCharacterBase* Down = *It;
		if (!Down || Down == Crawler || !Down->IsDowned() || Down->IsDead() || Down->IsHostileTo(Crawler))
		{
			continue;
		}

		// Over the body, not the capsule: a downed crawler's mesh lies a metre or two from where the capsule stands, and the
		// first test drew the cross over empty floor beside her. The mesh's bounds follow the pose.
		FVector Mark = Down->GetActorLocation() + FVector(0.0f, 0.0f, 60.0f);
		if (const USkeletalMeshComponent* Body = Down->GetMesh())
		{
			// 45 cm over the body from far away, 12 cm close up (2026-12-05): a fixed 45 cm is a third of the screen when the
			// body lies at the camera's feet, and the cross floated well above her.
			const FBoxSphereBounds B = Body->Bounds;
			const float Lift = FMath::GetMappedRangeValueClamped(FVector2D(300.0f, 1500.0f), FVector2D(12.0f, 45.0f), FVector::Dist(CamLoc, B.Origin));
			Mark = B.Origin + FVector(0.0f, 0.0f, B.BoxExtent.Z + Lift);
		}
		// To the body, not the capsule it slid away from (2026-12-08), the same measure E uses.
		const float Metres = Crawler->DistanceToBody(Down) / 100.0f;
		const bool bInReach = Crawler->DistanceToBody(Down) <= Crawler->InteractionRange;
		const FString Name = KnockName(Down);
		const ADCCCharacterBase* Rescuer = Down->GetRescuer();

		// Helping them up yourself: a bar in the middle of the screen, wherever the body is (2026-12-08, Zoe: "Assisting...").
		if (Rescuer == Crawler)
		{
			const FString Assist = FString::Printf(TEXT("ASSISTING %s..."), *Name.ToUpper());
			float AW = 0.0f, AH = 0.0f;
			GetTextSize(Assist, AW, AH, Medium, 1.1f * S);
			const float AY = H * 0.62f;
			const float BarW = FMath::Max(280.0f * S, AW + 20.0f * S), BarH = 12.0f * S, BarY = AY + AH + 6.0f * S;
			DrawRect(FLinearColor(0.02f, 0.03f, 0.03f, 0.75f), W * 0.5f - BarW * 0.5f - 10.0f * S, AY - 6.0f * S, BarW + 20.0f * S, AH + BarH + 22.0f * S);
			Centered(Assist, KnockGreen, W * 0.5f, AY, Medium, 1.1f * S);
			DrawRect(KnockDim, W * 0.5f - BarW * 0.5f, BarY, BarW, BarH);
			DrawRect(KnockGreen, W * 0.5f - BarW * 0.5f, BarY, BarW * Down->GetRescueFraction(), BarH);
		}

		// In front of the camera and inside the screen with a margin: the full marker over the body.
		const FVector Local = CamRot.UnrotateVector(Mark - CamLoc);   // X forward, Y right, Z up
		FVector2D At;
		const float Margin = 60.0f * S;
		const bool bOnScreen = Local.X > 10.0f && PlayerOwner->ProjectWorldLocationToScreen(Mark, At)
			&& At.X > Margin && At.X < W - Margin && At.Y > Margin && At.Y < H - Margin;

		if (bOnScreen)
		{
			// A little bigger close up, never smaller than readable far away.
			const float Size = S * FMath::GetMappedRangeValueClamped(FVector2D(5.0f, 60.0f), FVector2D(46.0f, 32.0f), Metres);
			Cross(At.X, At.Y, Size, Pulse);
			float Y = At.Y + Size * 0.5f + 6.0f * S;
			Y += Centered(Name, KnockInk, At.X, Y, Small, 1.05f * S) + 1.0f;
			Y += Centered(FString::Printf(TEXT("KNOCKED  %d m"), FMath::RoundToInt(Metres)), KnockRed, At.X, Y, Small, 0.95f * S) + 3.0f;

			// Death saves: three green to stabilise, three red to bleed out. Filled pips are the ones rolled.
			const float Pip = 9.0f * S, Gap = 3.0f * S;
			const int32 NeedOk = FMath::Max(1, Down->DeathSavesToStabilize), NeedBad = FMath::Max(1, Down->DeathSavesToExpire);
			const float Total = (NeedOk + NeedBad) * Pip + (NeedOk + NeedBad - 1) * Gap + 8.0f * S;
			float PX = At.X - Total * 0.5f;
			for (int32 i = 0; i < NeedOk; ++i, PX += Pip + Gap)
			{
				DrawRect(i < Down->GetDeathSaveSuccesses() ? KnockGreen : KnockDim, PX, Y, Pip, Pip);
			}
			PX += 8.0f * S;
			for (int32 i = 0; i < NeedBad; ++i, PX += Pip + Gap)
			{
				DrawRect(i < Down->GetDeathSaveFailures() ? KnockRed : KnockDim, PX, Y, Pip, Pip);
			}
			Y += Pip + 5.0f * S;

			if (Rescuer)
			{
				// Someone is on it: say who, with the same bar small under the body, instead of offering E.
				const FString Line = Rescuer == Crawler ? FString(TEXT("ASSISTING...")) : FString::Printf(TEXT("%s IS HELPING"), *KnockName(Rescuer).ToUpper());
				Y += Centered(Line, KnockGreen, At.X, Y, Medium, 0.85f * S) + 3.0f * S;
				const float BarW = 90.0f * S, BarH = 6.0f * S;
				DrawRect(KnockDim, At.X - BarW * 0.5f, Y, BarW, BarH);
				DrawRect(KnockGreen, At.X - BarW * 0.5f, Y, BarW * Down->GetRescueFraction(), BarH);
			}
			else if (bInReach && !Crawler->IsDowned())
			{
				Centered(TEXT("E: HELP THEM UP"), KnockGreen, At.X, Y, Medium, 0.9f * S);
			}
			continue;
		}

		// Off screen or behind: an arrow at the screen's edge, in the direction to turn.
		FVector2D Dir(Local.Y, -Local.Z);
		if (Local.X <= 10.0f && Dir.SizeSquared() < 1.0f)
		{
			Dir = FVector2D(0.0f, 1.0f);   // straight behind: point down, "turn around"
		}
		Dir.Normalize();
		const FVector2D Centre(W * 0.5f, H * 0.5f);
		const float EdgeX = W * 0.5f - 90.0f * S, EdgeY = H * 0.5f - 90.0f * S;
		const float Reach = FMath::Min(Dir.X != 0.0f ? EdgeX / FMath::Abs(Dir.X) : BIG_NUMBER, Dir.Y != 0.0f ? EdgeY / FMath::Abs(Dir.Y) : BIG_NUMBER);
		const FVector2D P = Centre + Dir * Reach;

		const float Size = 30.0f * S;
		Cross(P.X, P.Y, Size, Pulse);
		// The arrowhead just outside the cross, toward the body.
		const FVector2D Tip = P + Dir * (Size * 0.5f + 22.0f * S);
		const FVector2D Back = P + Dir * (Size * 0.5f + 6.0f * S);
		const FVector2D Side(-Dir.Y, Dir.X);
		const FLinearColor ArrowCol(KnockRed.R, KnockRed.G, KnockRed.B, Pulse);
		DrawLine(Back.X + Side.X * 11.0f * S, Back.Y + Side.Y * 11.0f * S, Tip.X, Tip.Y, ArrowCol, 4.0f * S);
		DrawLine(Back.X - Side.X * 11.0f * S, Back.Y - Side.Y * 11.0f * S, Tip.X, Tip.Y, ArrowCol, 4.0f * S);
		// Label on the side of the cross facing the middle of the screen, so it never runs off the edge.
		const float LabelY = P.Y + (Dir.Y > 0.5f ? -(Size * 0.5f + 40.0f * S) : Size * 0.5f + 4.0f * S);
		float LY = LabelY;
		LY += Centered(Name, KnockInk, P.X, LY, Small, 0.95f * S) + 1.0f;
		Centered(FString::Printf(TEXT("KNOCKED  %d m"), FMath::RoundToInt(Metres)), KnockRed, P.X, LY, Small, 0.85f * S);
	}
}

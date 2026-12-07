// Games against another player on the HUD (2026-12-05): the challenge popup, the duel's countdown and clock, and Look Away's
// four arrows. All state is the server's (UDCCChallengeComponent, replicated); this file only draws it and forwards clicks.

#include "UI/DCCHUD.h"

#include "CanvasItem.h"
#include "Characters/DCCChallengeComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Items/DCCPlayerTradeComponent.h"
#include "Stats/DCCStatsComponent.h"

namespace
{
	const FLinearColor ChalGold(1.0f, 0.78f, 0.22f);
	const FLinearColor ChalGreen(0.45f, 1.0f, 0.55f);
	const FLinearColor ChalRed(1.0f, 0.42f, 0.35f);
	const FLinearColor ChalInk(0.92f, 0.94f, 1.0f);
	const FLinearColor ChalDim(0.62f, 0.66f, 0.78f);

	FString ChalHudName(const ADCCCharacterBase* Who)
	{
		if (!Who)
		{
			return TEXT("?");
		}
		FString Name = Who->DisplayName.IsEmpty() ? Who->GetActorNameOrLabel() : Who->DisplayName.ToString();
		int32 Cut = INDEX_NONE;
		if (Name.FindChar(TEXT('\n'), Cut) && Cut > 0)
		{
			Name = Name.Left(Cut);
		}
		return Name;
	}

	/** A solid arrow pointing Dir (DCCChallenge::EDir), centred on (CX, CY). */
	void ChalArrow(UCanvas* Canvas, float CX, float CY, float Size, int32 Dir, const FLinearColor& Colour)
	{
		if (!Canvas || Dir < 0)
		{
			return;
		}
		// Built from tiles, not triangles: a triangle batch renders under the panel's tiles, so arrows drawn on a
		// panel vanished. Pointing up, the head is a stack of thin strips narrowing to the tip, then the shaft.
		const float Head = Size * 0.5f, Shaft = Size * 0.18f;
		const bool bVertical = Dir == DCCChallenge::Up || Dir == DCCChallenge::Down;
		const float Sign = (Dir == DCCChallenge::Up || Dir == DCCChallenge::Left) ? -1.0f : 1.0f;
		// Along = distance from centre toward the tip; Across = half width at that point.
		auto Strip = [&](float Along0, float Along1, float HalfAcross)
		{
			const float A0 = FMath::Min(Along0, Along1) , A1 = FMath::Max(Along0, Along1);
			float X0, Y0, SW, SH;
			if (bVertical) { X0 = CX - HalfAcross; SW = HalfAcross * 2.0f; Y0 = CY + Sign * (Sign < 0 ? A1 : A0); SH = A1 - A0; }
			else { Y0 = CY - HalfAcross; SH = HalfAcross * 2.0f; X0 = CX + Sign * (Sign < 0 ? A1 : A0); SW = A1 - A0; }
			FCanvasTileItem Tile(FVector2D(X0, Y0), GWhiteTexture, FVector2D(SW, SH), Colour);
			Tile.BlendMode = SE_BLEND_Translucent;
			Canvas->DrawItem(Tile);
		};
		Strip(-Head, 0.0f, Shaft);                                  // the shaft
		const int32 Steps = FMath::Max(4, FMath::RoundToInt(Head / 2.0f));
		for (int32 i = 0; i < Steps; ++i)
		{
			const float T0 = (float)i / Steps, T1 = (float)(i + 1) / Steps;
			Strip(T0 * Head, T1 * Head, Head * (1.0f - T0));        // the head, narrowing to the tip
		}
	}
}

bool ADCCHUD::WantsChallengeCursor() const
{
	const UDCCChallengeComponent* C = UDCCChallengeComponent::Of(GetOwningCrawler());
	if (!C)
	{
		return false;
	}
	// The popup, and Look Away while it is being played. A duel's fight keeps the mouse for fighting.
	return (IsValid(C->InviteFrom) && !C->IsBusy()) || (C->Kind == DCCChallenge::LookAway && C->Phase != DCCChallenge::Idle);
}

bool ADCCHUD::HandleChallengeClick(const FString& Click)
{
	if (!Click.StartsWith(TEXT("Chal|")))
	{
		return false;
	}
	UDCCChallengeComponent* C = UDCCChallengeComponent::Of(GetOwningCrawler());
	if (!C)
	{
		return true;
	}
	const FString Verb = Click.Mid(5);
	if (Verb == TEXT("Yes")) { C->RespondToInvite(true); }
	else if (Verb == TEXT("No")) { C->RespondToInvite(false); }
	else if (Verb == TEXT("Quit")) { C->RequestForfeit(); }
	else if (Verb.StartsWith(TEXT("Pick")))
	{
		const int32 Dir = FCString::Atoi(*Verb.Mid(4));
		if (C->Phase == DCCChallenge::Choose && C->LocalPickRound != C->Round)
		{
			C->RequestPick(uint8(FMath::Clamp(Dir, 0, 3)));
		}
	}
	return true;
}

void ADCCHUD::DrawChallenge(ADCCCharacterBase* Crawler)
{
	UDCCChallengeComponent* C = UDCCChallengeComponent::Of(Crawler);
	if (!C || !Canvas || !GEngine)
	{
		return;
	}
	FDCCUiScaleScope Scale(this);
	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();
	UFont* Large = GEngine->GetLargeFont();
	const float W = Canvas->SizeX, H = Canvas->SizeY;
	const AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	const double Now = GS ? GS->GetServerWorldTimeSeconds() : 0.0;
	const float Left = FMath::Max(0.0f, float(C->PhaseEndsAt - Now));
	auto Centered = [this](const FString& Text, const FLinearColor& Col, float CX, float Y, UFont* Font, float S)
	{
		float TW = 0.0f, TH = 0.0f;
		GetTextSize(Text, TW, TH, Font, S);
		DrawText(Text, Col, CX - TW * 0.5f, Y, Font, S);
	};

	// ---- The popup --------------------------------------------------------------------------------------------------
	if (!C->IsBusy() && IsValid(C->InviteFrom))
	{
		const int32 Secs = FMath::Max(0, FMath::CeilToInt(float(C->InviteExpiresAt - Now)));
		constexpr float PW = 440.0f, PH = 130.0f;
		const UDCCPlayerTradeComponent* Trade = UDCCPlayerTradeComponent::Of(Crawler);
		const float X = (W - PW) * 0.5f, Y = H * 0.18f + (Trade && IsValid(Trade->InviteFrom) ? 130.0f : 0.0f);
		const bool bDuel = C->InviteKind == DCCChallenge::Duel;
		DrawPolishedPanel(X, Y, PW, PH, bDuel ? ChalRed : ChalGold);
		DrawText(bDuel ? TEXT("[ DUEL ]") : TEXT("[ LOOK AWAY ]"), bDuel ? ChalRed : ChalGold, X + 16.0f, Y + 10.0f, Small, 1.0f);
		DrawText(FString::Printf(TEXT("%s challenges you to %s."), *ChalHudName(C->InviteFrom), DCCChallenge::KindName(C->InviteKind)),
			FLinearColor::White, X + 16.0f, Y + 28.0f, Medium, 1.0f);
		DrawText(bDuel ? TEXT("First knocked to 1 HP loses. Nobody really gets hurt.") : TEXT("Point and look. Look where they point and you get slapped."),
			ChalDim, X + 16.0f, Y + 56.0f, Small, 1.0f);
		DrawText(FString::Printf(TEXT("%ds"), Secs), ChalDim, X + PW - 44.0f, Y + 10.0f, Small, 1.0f);
		const float BY = Y + PH - 42.0f, BW = (PW - 48.0f) * 0.5f;
		DrawPolishedButton(X + 16.0f, BY, BW, 30.0f, TEXT("ACCEPT"), ChalGreen, true);
		AddUiHitBox(FVector2D(X + 16.0f, BY), FVector2D(BW, 30.0f), FName(TEXT("Chal|Yes")), true, 6);
		DrawPolishedButton(X + 32.0f + BW, BY, BW, 30.0f, TEXT("NO THANKS"), ChalRed, false);
		AddUiHitBox(FVector2D(X + 32.0f + BW, BY), FVector2D(BW, 30.0f), FName(TEXT("Chal|No")), true, 6);
		return;
	}
	if (!C->IsBusy())
	{
		return;
	}

	const FString Them = ChalHudName(C->GetOpponent());

	// ---- The result -------------------------------------------------------------------------------------------------
	if (C->Phase == DCCChallenge::Over)
	{
		const FString Big = C->Result > 0 ? TEXT("YOU WIN") : C->Result < 0 ? TEXT("YOU LOSE") : TEXT("DRAW");
		const FLinearColor Col = C->Result > 0 ? ChalGold : C->Result < 0 ? ChalRed : ChalInk;
		const float PW = 560.0f, PH = 120.0f, X = (W - PW) * 0.5f, Y = H * 0.2f;
		DrawPolishedPanel(X, Y, PW, PH, Col);
		Centered(Big, Col, W * 0.5f, Y + 14.0f, Large, 1.6f);
		Centered(C->Banner, ChalInk, W * 0.5f, Y + 78.0f, Medium, 1.0f);
		// The two arrows that ended it, if Look Away ended on a slap.
		if (C->Kind == DCCChallenge::LookAway && C->ShownMine >= 0 && C->ShownMine == C->ShownTheirs)
		{
			ChalArrow(Canvas, X - 50.0f, Y + PH * 0.5f, 60.0f, C->ShownMine, Col);
			ChalArrow(Canvas, X + PW + 50.0f, Y + PH * 0.5f, 60.0f, C->ShownTheirs, Col);
		}
		return;
	}

	// ---- The duel ---------------------------------------------------------------------------------------------------
	if (C->Kind == DCCChallenge::Duel)
	{
		if (C->Phase == DCCChallenge::Countdown)
		{
			Centered(FString::Printf(TEXT("%d"), FMath::Max(1, FMath::CeilToInt(Left))), ChalRed, W * 0.5f, H * 0.28f, Large, 3.0f);
			Centered(FString::Printf(TEXT("DUEL vs %s"), *Them), ChalInk, W * 0.5f, H * 0.28f - 40.0f, Medium, 1.2f);
			return;
		}
		const int32 Secs = FMath::CeilToInt(Left);
		const float PW = 420.0f, PH = 54.0f, X = (W - PW) * 0.5f, Y = 96.0f;
		DrawPolishedPanel(X, Y, PW, PH, ChalRed);
		DrawText(FString::Printf(TEXT("DUEL vs %s"), *Them), ChalRed, X + 14.0f, Y + 8.0f, Medium, 1.0f);
		DrawText(FString::Printf(TEXT("%d:%02d"), Secs / 60, Secs % 60), ChalInk, X + PW - 70.0f, Y + 8.0f, Medium, 1.0f);
		DrawText(TEXT("First knocked to 1 HP loses. Walk far away to call it off."), ChalDim, X + 14.0f, Y + 32.0f, Small, 1.0f);
		return;
	}

	// ---- Look Away --------------------------------------------------------------------------------------------------
	const float PW = 460.0f, PH = 330.0f, X = (W - PW) * 0.5f, Y = H - PH - 120.0f;
	DrawPolishedPanel(X, Y, PW, PH, ChalGold);
	DrawText(FString::Printf(TEXT("LOOK AWAY  -  ROUND %d  vs %s"), C->Round, *Them), ChalGold, X + 16.0f, Y + 10.0f, Small, 1.1f);

	if (C->Phase == DCCChallenge::Choose)
	{
		const bool bPicked = C->LocalPickRound == C->Round && C->LocalPick >= 0;
		Centered(C->bLeader ? TEXT("YOU POINT") : TEXT("YOU LOOK"), C->bLeader ? ChalRed : ChalGreen, W * 0.5f, Y + 32.0f, Large, 1.0f);
		Centered(C->bLeader ? FString::Printf(TEXT("Guess where %s will look."), *Them) : FString::Printf(TEXT("Look anywhere %s won't point."), *Them),
			ChalDim, W * 0.5f, Y + 68.0f, Small, 1.05f);

		// The clock.
		const float BarW = PW - 32.0f;
		DrawRect(FLinearColor(1, 1, 1, 0.08f), X + 16.0f, Y + 92.0f, BarW, 6.0f);
		DrawRect(ChalGold, X + 16.0f, Y + 92.0f, BarW * FMath::Clamp(Left / UDCCChallengeComponent::ChooseSeconds, 0.0f, 1.0f), 6.0f);

		// Four arrows in a cross.
		const float CX = W * 0.5f, CY = Y + 200.0f, B = 70.0f, Step = 78.0f;
		const FVector2D Spots[4] = { FVector2D(0, -Step), FVector2D(-Step, 0), FVector2D(Step, 0), FVector2D(0, Step) };
		for (int32 Dir = 0; Dir < 4; ++Dir)
		{
			const float BX = CX + Spots[Dir].X - B * 0.5f, BY = CY + Spots[Dir].Y - B * 0.5f;
			const bool bMine = bPicked && C->LocalPick == Dir;
			const FLinearColor Edge = bMine ? ChalGold : bPicked ? FLinearColor(0.3f, 0.3f, 0.35f) : ChalInk;
			DrawStyledRect(FLinearColor(Edge.R * 0.15f, Edge.G * 0.15f, Edge.B * 0.15f, 0.95f), BX, BY, B, B, 10.0f, Edge);
			ChalArrow(Canvas, CX + Spots[Dir].X, CY + Spots[Dir].Y, 40.0f, Dir, Edge);
			if (!bPicked)
			{
				AddUiHitBox(FVector2D(BX, BY), FVector2D(B, B), FName(*FString::Printf(TEXT("Chal|Pick%d"), Dir)), true, 6);
			}
		}
		Centered(bPicked ? TEXT("Locked in. Waiting for them...") : FString::Printf(TEXT("%.1f"), Left), bPicked ? ChalDim : ChalInk, CX, CY - 10.0f, Small, 1.1f);
	}
	else if (C->Phase == DCCChallenge::Reveal)
	{
		const float CX = W * 0.5f, CY = Y + 170.0f;
		const bool bSame = C->ShownMine >= 0 && C->ShownMine == C->ShownTheirs;
		Centered(C->bLeader ? TEXT("YOU POINTED") : TEXT("YOU LOOKED"), ChalDim, CX - 110.0f, Y + 50.0f, Small, 1.1f);
		Centered(C->bLeader ? FString::Printf(TEXT("%s LOOKED"), *Them.ToUpper()) : FString::Printf(TEXT("%s POINTED"), *Them.ToUpper()), ChalDim, CX + 110.0f, Y + 50.0f, Small, 1.1f);
		const FLinearColor Col = bSame ? ChalRed : ChalInk;
		ChalArrow(Canvas, CX - 110.0f, CY, 110.0f, C->ShownMine, Col);
		ChalArrow(Canvas, CX + 110.0f, CY, 110.0f, C->ShownTheirs, Col);
		Centered(bSame ? TEXT("SAME WAY!") : TEXT("MISSED. SWAP!"), bSame ? ChalRed : ChalGreen, CX, Y + 260.0f, Large, 1.0f);
	}

	// Give up.
	const float QW = 110.0f, QX = X + PW - QW - 12.0f, QY = Y + PH - 40.0f;
	DrawPolishedButton(QX, QY, QW, 28.0f, TEXT("GIVE UP"), ChalRed, false);
	AddUiHitBox(FVector2D(QX, QY), FVector2D(QW, 28.0f), FName(TEXT("Chal|Quit")), true, 6);
}

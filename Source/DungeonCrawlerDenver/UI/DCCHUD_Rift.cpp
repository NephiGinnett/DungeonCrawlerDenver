// Floor 2's lane duel on the HUD (2026-12-04): the loaner kiosk. It opens by itself while you stand at your own team's kiosk
// (no key, Zoe: buttons, not typing), lists the epic-tier loaners with their price, and each BUY is a button. Everything
// else the duel shows (the score, the clock, the points) is in the arena's StatusLines.

#include "UI/DCCHUD.h"

#include "Arcade/DCCRiftDuel.h"
#include "Characters/DCCCharacterBase.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

void ADCCHUD::DrawRiftKiosk()
{
	ADCCCharacterBase* Me = GetOwningCrawler();
	const ADCCRiftDuel* Duel = nullptr;
	if (Me && GetWorld())
	{
		for (TActorIterator<ADCCRiftDuel> It(GetWorld()); It; ++It)
		{
			Duel = *It;
			break;
		}
	}
	const bool bOpen = Duel && Canvas && Me->IsAlive() && Duel->NearKiosk(Me) && Duel->Stock.Num() > 0;
	if (!bOpen)
	{
		if (bRiftCursor)
		{
			bRiftCursor = false;
			ApplyCursorForOpenPanels();
		}
		return;
	}

	FDCCUiScaleScope Scale(this);
	const int32 Team = Me->TeamId;
	const int32 Have = Duel->Points.IsValidIndex(Team) ? Duel->Points[Team] : 0;
	UFont* Large = GEngine->GetLargeFont();
	UFont* Small = GEngine->GetSmallFont();
	const FLinearColor Gold(1.0f, 0.82f, 0.4f), Ink(0.92f, 0.9f, 0.86f), Dim(0.6f, 0.58f, 0.55f);
	const FLinearColor TeamCol = Team == 0 ? FLinearColor(1.0f, 0.35f, 0.3f) : FLinearColor(0.35f, 0.6f, 1.0f);

	const int32 Rows = Duel->Stock.Num();
	const float RowH = 46.0f, PanelW = 560.0f, Header = 84.0f;
	const float PanelH = Header + Rows * RowH + 40.0f;
	const float X0 = 40.0f, Y0 = FMath::Max(120.0f, (Canvas->SizeY - PanelH) * 0.5f); // left: the right side is Chatter
	DrawStyledRect(FLinearColor(0.03f, 0.03f, 0.04f, 0.92f), X0, Y0, PanelW, PanelH, 12.0f, TeamCol);
	DrawText(TEXT("LOANER KIOSK"), Gold, X0 + 20.0f, Y0 + 12.0f, Large, 1.0f);
	DrawText(FString::Printf(TEXT("Lane points: %d"), Have), Ink, X0 + 20.0f, Y0 + 44.0f, Small, 1.2f);
	DrawText(TEXT("Worn at once. Kept for the whole duel. Taken back after."), Dim, X0 + 210.0f, Y0 + 48.0f, Small, 1.0f);

	for (int32 i = 0; i < Rows; ++i)
	{
		FString Name, Line;
		Duel->DescribeStock(i, Name, Line);
		const int32 Price = Duel->Prices.IsValidIndex(i) ? Duel->Prices[i] : 0;
		const bool bOwned = Duel->IsLoaned(Team, Duel->Stock[i]);
		const bool bAfford = Have >= Price;
		const float Y = Y0 + Header + i * RowH;
		DrawText(Name, bOwned ? Dim : Ink, X0 + 20.0f, Y + 2.0f, Small, 1.25f);
		DrawText(Line, Dim, X0 + 20.0f, Y + 22.0f, Small, 1.0f);
		const float BW = 130.0f, BH = 36.0f, BX = X0 + PanelW - BW - 20.0f;
		const FLinearColor Edge = bOwned ? Dim : bAfford ? Gold : FLinearColor(0.45f, 0.3f, 0.25f);
		DrawStyledRect(FLinearColor(Edge.R * 0.18f, Edge.G * 0.18f, Edge.B * 0.18f, 0.95f), BX, Y, BW, BH, 8.0f, Edge);
		const FString Label = bOwned ? FString(TEXT("ON LOAN")) : FString::Printf(TEXT("RENT  %d"), Price);
		float TW = 0.0f, TH = 0.0f;
		GetTextSize(Label, TW, TH, Small, 1.1f);
		DrawText(Label, Edge, BX + (BW - TW) * 0.5f, Y + (BH - TH) * 0.5f, Small, 1.1f);
		if (!bOwned)
		{
			AddUiHitBox(FVector2D(BX, Y), FVector2D(BW, BH), FName(*FString::Printf(TEXT("Rift|%d"), i)), true, 200);
		}
	}

	if (!bRiftCursor && PlayerOwner)
	{
		bRiftCursor = true;
		PlayerOwner->bShowMouseCursor = true;
		PlayerOwner->bEnableClickEvents = true;
		PlayerOwner->bEnableMouseOverEvents = true;
	}
}

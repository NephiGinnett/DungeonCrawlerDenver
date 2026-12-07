// Floor 2's lane duel on the HUD (2026-12-04): the loaner kiosk. It opens by itself while you stand at your own team's kiosk
// (no key, Zoe: buttons, not typing), lists the epic-tier loaners with their price, and each BUY is a button. Everything
// else the duel shows (the score, the clock, the points) is in the arena's StatusLines.

#include "UI/DCCHUD.h"

#include "Arcade/DCCRiftDuel.h"
#include "Engine/DataTable.h"
#include "Equipment/DCCEquipmentTypes.h"
#include "UI/DCCItemVisuals.h"
#include "UI/DCCMenuStyle.h"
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

	// Item boxes, like the inventory (Zoe, 2026-12-05): the name on top, the picture in the middle, the price at the bottom.
	// Hover a box for what it does.
	static TWeakObjectPtr<UDataTable> GTable;
	if (!GTable.IsValid())
	{
		GTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/DCC/Equipment/DT_DCCEquipment.DT_DCCEquipment"));
	}
	const int32 Count = Duel->Stock.Num();
	const int32 Cols = FMath::Min(4, Count);
	const int32 RowsN = (Count + Cols - 1) / Cols;
	const float Tile = 150.0f, TileH = 176.0f, Gap = 12.0f, Pad = 20.0f, Header = 84.0f, Footer = 58.0f;
	const float PanelW = Pad * 2.0f + Cols * Tile + (Cols - 1) * Gap;
	const float PanelH = Header + RowsN * TileH + (RowsN - 1) * Gap + Footer;
	const float X0 = 40.0f, Y0 = FMath::Max(110.0f, (Canvas->SizeY - PanelH) * 0.5f); // left: the right side is Chatter
	DrawStyledRect(FLinearColor(0.03f, 0.03f, 0.04f, 0.92f), X0, Y0, PanelW, PanelH, 12.0f, TeamCol);
	DrawText(TEXT("LOANER KIOSK"), Gold, X0 + Pad, Y0 + 12.0f, Large, 1.0f);
	DrawText(FString::Printf(TEXT("Lane points: %d"), Have), Ink, X0 + Pad, Y0 + 44.0f, Small, 1.2f);
	DrawText(TEXT("Worn at once. Kept for the whole duel. Taken back after."), Dim, X0 + 200.0f, Y0 + 48.0f, Small, 1.0f);

	float MX = -1.0f, MY = -1.0f;
	if (PlayerOwner && PlayerOwner->GetMousePosition(MX, MY))
	{
		MX /= FMath::Max(0.01f, UiScale);
		MY /= FMath::Max(0.01f, UiScale);
	}

	// Two lines at most, broken at spaces; a word that still does not fit is cut with "..".
	auto Wrap = [this, Small](const FString& Text, float Width, float TextScale, TArray<FString>& Out)
	{
		TArray<FString> Words;
		Text.ParseIntoArray(Words, TEXT(" "));
		FString Line;
		for (const FString& W : Words)
		{
			const FString Try = Line.IsEmpty() ? W : Line + TEXT(" ") + W;
			float TW = 0.0f, TH = 0.0f;
			GetTextSize(Try, TW, TH, Small, TextScale);
			if (TW > Width && !Line.IsEmpty())
			{
				Out.Add(Line);
				Line = W;
			}
			else
			{
				Line = Try;
			}
		}
		if (!Line.IsEmpty())
		{
			Out.Add(Line);
		}
		if (Out.Num() > 2)
		{
			Out.SetNum(2);
			Out[1] += TEXT("..");
		}
	};

	FString HoverLine;
	for (int32 i = 0; i < Count; ++i)
	{
		FString Name, Line;
		Duel->DescribeStock(i, Name, Line);
		const FDCCEquipmentDef* Def = GTable.IsValid() ? GTable->FindRow<FDCCEquipmentDef>(Duel->Stock[i], TEXT("RiftKiosk")) : nullptr;
		const int32 Price = Duel->Prices.IsValidIndex(i) ? Duel->Prices[i] : 0;
		const bool bOwned = Duel->IsLoaned(Team, Duel->Stock[i]);
		const bool bAfford = Have >= Price;
		const FLinearColor Rarity = Def ? DCCItemToast::RarityColour(Def->Rarity) : Gold;

		const float TX = X0 + Pad + (i % Cols) * (Tile + Gap);
		const float TY = Y0 + Header + (i / Cols) * (TileH + Gap);
		const bool bHover = MX >= TX && MX <= TX + Tile && MY >= TY && MY <= TY + TileH;
		if (bHover)
		{
			HoverLine = FString::Printf(TEXT("%s  -  %s"), *Name, *Line);
		}
		const FLinearColor Edge = bOwned ? Dim : bHover && bAfford ? FLinearColor::White : Rarity;
		const float Fill = bHover ? 0.22f : 0.12f;
		DrawStyledRect(FLinearColor(Rarity.R * Fill, Rarity.G * Fill, Rarity.B * Fill, 0.95f), TX, TY, Tile, TileH, 8.0f, Edge);

		// The name, on top.
		TArray<FString> NameLines;
		Wrap(Name.ToUpper(), Tile - 14.0f, 0.95f, NameLines);
		for (int32 L = 0; L < NameLines.Num(); ++L)
		{
			float TW = 0.0f, TH = 0.0f;
			GetTextSize(NameLines[L], TW, TH, Small, 0.95f);
			DrawText(NameLines[L], bOwned ? Dim : Ink, TX + (Tile - TW) * 0.5f, TY + 6.0f + L * 15.0f, Small, 0.95f);
		}

		// The picture.
		const float Icon = 84.0f, IX = TX + (Tile - Icon) * 0.5f, IY = TY + 42.0f;
		const float Fade = bOwned ? 0.4f : 1.0f;
		if (UTexture2D* Picture = DCCMenu::IconTexture(Duel->Stock[i]))
		{
			DrawTexture(Picture, IX, IY, Icon, Icon, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor(Fade, Fade, Fade, 1.0f), BLEND_Translucent);
		}
		else
		{
			DrawItemIcon(Def ? DCCItemToast::IconForSlot(Def->Slot) : 0, IX, IY, Icon, Rarity, Fade);
		}

		// The price, at the bottom.
		const FString Cost = bOwned ? FString(TEXT("ON LOAN")) : FString::Printf(TEXT("%d PTS"), Price);
		const FLinearColor CostCol = bOwned ? Dim : bAfford ? Gold : FLinearColor(0.75f, 0.35f, 0.3f);
		float CW = 0.0f, CH = 0.0f;
		GetTextSize(Cost, CW, CH, Small, 1.2f);
		DrawText(Cost, CostCol, TX + (Tile - CW) * 0.5f, TY + TileH - CH - 8.0f, Small, 1.2f);

		if (!bOwned)
		{
			AddUiHitBox(FVector2D(TX, TY), FVector2D(Tile, TileH), FName(*FString::Printf(TEXT("Rift|%d"), i)), true, 200);
		}
	}

	const float FY = Y0 + PanelH - Footer + 14.0f;
	DrawText(HoverLine.IsEmpty() ? FString(TEXT("Click a box to rent it.")) : HoverLine, HoverLine.IsEmpty() ? Dim : Ink, X0 + Pad, FY, Small, 1.05f);

	if (!bRiftCursor && PlayerOwner)
	{
		bRiftCursor = true;
		PlayerOwner->bShowMouseCursor = true;
		PlayerOwner->bEnableClickEvents = true;
		PlayerOwner->bEnableMouseOverEvents = true;
	}
}

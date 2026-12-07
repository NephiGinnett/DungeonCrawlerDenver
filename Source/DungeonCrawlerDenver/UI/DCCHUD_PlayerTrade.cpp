// The player-to-player trade window and its invite popup (2026-12-05, RuneScape style).
//
// Two columns: YOUR OFFER and THEIR OFFER, each with its gold and an ACCEPTED light. Under them, your pack, each row with an
// OFFER button (a row already on the table reads ON THE TABLE). Gold goes up in buttons, never typed. ACCEPT sends the deal
// revision this screen is showing, so a change that lands a moment before the click is never accepted unseen. Every change
// by either side clears both accepts, and the line above the buttons says who changed what.
//
// All state is the server's (UDCCPlayerTradeComponent, replicated); this file only draws it and forwards clicks.

#include "UI/DCCHUD.h"

#include "Characters/DCCCharacterBase.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Items/DCCInventoryComponent.h"
#include "Items/DCCPickup.h"
#include "Items/DCCPlayerTradeComponent.h"
#include "Stats/DCCStatsComponent.h"

namespace
{
	constexpr float PTradeRowH = 22.0f;
	const FLinearColor PTradeGold(1.0f, 0.78f, 0.22f);
	const FLinearColor PTradeGreen(0.45f, 1.0f, 0.55f);
	const FLinearColor PTradeRed(1.0f, 0.45f, 0.35f);
	const FLinearColor PTradeInk(0.92f, 0.94f, 1.0f);
	const FLinearColor PTradeDim(0.62f, 0.66f, 0.78f);

	FString PTradeHudName(const ADCCCharacterBase* Who)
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

	bool PTradeHudSameRow(const FDCCInventoryItem& A, const FDCCInventoryItem& B)
	{
		return A.PickupClass == B.PickupClass && A.EquipmentItemId == B.EquipmentItemId && A.DisplayName.EqualTo(B.DisplayName);
	}
}

void ADCCHUD::DrawPlayerTrade(ADCCCharacterBase* Crawler)
{
	UDCCPlayerTradeComponent* Trade = UDCCPlayerTradeComponent::Of(Crawler);
	if (!Trade || !Canvas || !GEngine)
	{
		return;
	}
	FDCCUiScaleScope Scale(this);
	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();
	const float W = Canvas->SizeX, H = Canvas->SizeY;

	// ---- The invite popup ---------------------------------------------------------------------------------------------
	if (!Trade->IsTrading() && IsValid(Trade->InviteFrom))
	{
		const AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
		const double Now = GS ? GS->GetServerWorldTimeSeconds() : 0.0;
		const int32 Left = FMath::Max(0, FMath::CeilToInt(float(Trade->InviteExpiresAt - Now)));
		constexpr float PW = 420.0f, PH = 112.0f;
		const float X = (W - PW) * 0.5f, Y = H * 0.18f;
		DrawPolishedPanel(X, Y, PW, PH, PTradeGold);
		DrawText(TEXT("[ TRADE ]"), PTradeGold, X + 16.0f, Y + 10.0f, Small, 1.0f);
		DrawText(FString::Printf(TEXT("%s wants to trade."), *PTradeHudName(Trade->InviteFrom)), FLinearColor::White, X + 16.0f, Y + 28.0f, Medium, 1.0f);
		DrawText(FString::Printf(TEXT("%ds"), Left), PTradeDim, X + PW - 44.0f, Y + 10.0f, Small, 1.0f);
		const float BY = Y + PH - 42.0f, BW = (PW - 48.0f) * 0.5f;
		DrawPolishedButton(X + 16.0f, BY, BW, 30.0f, TEXT("TRADE"), PTradeGreen, true);
		AddUiHitBox(FVector2D(X + 16.0f, BY), FVector2D(BW, 30.0f), FName(TEXT("PTrade|Yes")), true, 6);
		DrawPolishedButton(X + 32.0f + BW, BY, BW, 30.0f, TEXT("NO THANKS"), PTradeRed, false);
		AddUiHitBox(FVector2D(X + 32.0f + BW, BY), FVector2D(BW, 30.0f), FName(TEXT("PTrade|No")), true, 6);
		return;
	}

	ADCCCharacterBase* Them = Trade->GetPartner();
	UDCCPlayerTradeComponent* Theirs = Trade->PartnerTrade();
	if (!Them || !Theirs)
	{
		return;
	}

	// ---- The window ---------------------------------------------------------------------------------------------------
	const TArray<FDCCInventoryItem> Empty;
	const TArray<FDCCInventoryItem>& Pack = Crawler->Inventory ? Crawler->Inventory->Items : Empty;
	constexpr float PW = 760.0f, ColGap = 20.0f;
	const float ColW = (PW - 32.0f - ColGap) * 0.5f;
	const int32 OfferRows = FMath::Max3(Trade->Offer.Num(), Theirs->Offer.Num(), 1);
	const int32 PackRows = FMath::Max(1, (Pack.Num() + 1) / 2);
	const float PH = 70.0f + (OfferRows + 2) * PTradeRowH + 34.0f + 30.0f + PackRows * PTradeRowH + 26.0f + 70.0f;
	const float X0 = (W - PW) * 0.5f;
	float Y = FMath::Max(20.0f, (H - PH) * 0.5f);
	DrawPolishedPanel(X0, Y, PW, PH, PTradeGold);
	const float X = X0 + 16.0f;
	Y += 10.0f;
	DrawText(TEXT("[ TRADE ]"), PTradeGold, X, Y, Small, 1.0f);
	DrawText(FString::Printf(TEXT("Your gold: %d"), Crawler->Stats ? Crawler->Stats->Gold : 0), PTradeDim, X0 + PW - 150.0f, Y, Small, 1.0f);
	Y += 18.0f;
	DrawText(FString::Printf(TEXT("YOU  <>  %s"), *PTradeHudName(Them).ToUpper()), FLinearColor::White, X, Y, Medium, 1.0f);
	Y += 34.0f;

	// Two offer columns.
	auto Column = [&](const UDCCPlayerTradeComponent* Side, bool bMine, float CX)
	{
		float CY = Y;
		DrawText(bMine ? TEXT("YOUR OFFER") : TEXT("THEIR OFFER"), PTradeGold, CX, CY, Small, 1.0f);
		DrawText(Side->bAccepted ? TEXT("ACCEPTED") : TEXT("not accepted"), Side->bAccepted ? PTradeGreen : PTradeDim, CX + ColW - 90.0f, CY, Small, 1.0f);
		DrawRect(FLinearColor(PTradeGold.R, PTradeGold.G, PTradeGold.B, 0.45f), CX, CY + 17.0f, ColW, 1.0f);
		CY += PTradeRowH;
		for (int32 i = 0; i < Side->Offer.Num(); ++i)
		{
			DrawRect(FLinearColor(0.07f, 0.09f, 0.15f, 0.9f), CX, CY, ColW, PTradeRowH - 3.0f);
			DrawText(Side->Offer[i].DisplayName.ToString().Left(bMine ? 24 : 34), PTradeInk, CX + 6.0f, CY + 2.0f, Small, 1.0f);
			if (bMine)
			{
				DrawPolishedButton(CX + ColW - 96.0f, CY, 96.0f, PTradeRowH - 3.0f, TEXT("TAKE BACK"), PTradeRed, false);
				AddUiHitBox(FVector2D(CX + ColW - 96.0f, CY), FVector2D(96.0f, PTradeRowH - 3.0f), FName(*FString::Printf(TEXT("PTrade|Remove|%d"), i)), true, 6);
			}
			CY += PTradeRowH;
		}
		if (Side->Offer.IsEmpty())
		{
			DrawText(TEXT("(no items)"), PTradeDim, CX + 6.0f, CY + 2.0f, Small, 1.0f);
		}
		CY = Y + (OfferRows + 1) * PTradeRowH;
		DrawText(FString::Printf(TEXT("Gold: %d"), Side->OfferGold), Side->OfferGold > 0 ? PTradeGold : PTradeDim, CX + 6.0f, CY + 2.0f, Medium, 0.8f);
	};
	Column(Trade, true, X);
	Column(Theirs, false, X + ColW + ColGap);
	Y += (OfferRows + 2) * PTradeRowH + 4.0f;

	// Gold buttons: only ever whole steps, never typed.
	{
		struct FGoldButton { const TCHAR* Label; int32 Delta; };
		const int32 MyGold = Crawler->Stats ? Crawler->Stats->Gold : 0;
		const FGoldButton Buttons[] = { { TEXT("+10"), 10 }, { TEXT("+100"), 100 }, { TEXT("+1000"), 1000 }, { TEXT("-100"), -100 }, { TEXT("ALL"), -1 }, { TEXT("NONE"), -2 } };
		float BX = X;
		DrawText(TEXT("YOUR GOLD:"), PTradeDim, BX, Y + 6.0f, Small, 1.0f);
		BX += 84.0f;
		for (const FGoldButton& B : Buttons)
		{
			const int32 Target = B.Delta == -1 ? MyGold : B.Delta == -2 ? 0 : FMath::Clamp(Trade->OfferGold + B.Delta, 0, MyGold);
			DrawPolishedButton(BX, Y, 66.0f, 26.0f, B.Label, PTradeGold, false);
			AddUiHitBox(FVector2D(BX, Y), FVector2D(66.0f, 26.0f), FName(*FString::Printf(TEXT("PTrade|Gold|%d"), Target)), true, 6);
			BX += 72.0f;
		}
	}
	Y += 34.0f;

	// Your pack, two across.
	DrawText(TEXT("YOUR PACK  (click OFFER to put it on the table)"), PTradeGold, X, Y, Small, 1.0f);
	DrawRect(FLinearColor(PTradeGold.R, PTradeGold.G, PTradeGold.B, 0.45f), X, Y + 17.0f, PW - 32.0f, 1.0f);
	Y += 24.0f;
	for (int32 i = 0; i < Pack.Num(); ++i)
	{
		// The k-th copy of a row is on the table when at least k+1 copies are offered.
		int32 Before = 0, Offered = 0;
		for (int32 j = 0; j < i; ++j) { Before += PTradeHudSameRow(Pack[j], Pack[i]) ? 1 : 0; }
		for (const FDCCInventoryItem& O : Trade->Offer) { Offered += PTradeHudSameRow(O, Pack[i]) ? 1 : 0; }
		const bool bOnTable = Before < Offered;
		const float RX = X + (i % 2) * (ColW + ColGap), RY = Y + (i / 2) * PTradeRowH;
		DrawRect(FLinearColor(0.07f, 0.09f, 0.15f, 0.9f), RX, RY, ColW, PTradeRowH - 3.0f);
		DrawText(Pack[i].DisplayName.ToString().Left(bOnTable ? 24 : 26), bOnTable ? PTradeDim : PTradeInk, RX + 6.0f, RY + 2.0f, Small, 1.0f);
		if (bOnTable)
		{
			DrawText(TEXT("ON THE TABLE"), PTradeDim, RX + ColW - 96.0f, RY + 2.0f, Small, 1.0f);
		}
		else
		{
			DrawPolishedButton(RX + ColW - 80.0f, RY, 80.0f, PTradeRowH - 3.0f, TEXT("OFFER"), PTradeGold, false);
			AddUiHitBox(FVector2D(RX + ColW - 80.0f, RY), FVector2D(80.0f, PTradeRowH - 3.0f), FName(*FString::Printf(TEXT("PTrade|Offer|%d"), i)), true, 6);
		}
	}
	if (Pack.IsEmpty())
	{
		DrawText(TEXT("(your pack is empty; worn gear has to come off first)"), PTradeDim, X, Y + 2.0f, Small, 1.0f);
	}
	Y += PackRows * PTradeRowH + 6.0f;

	// What just changed, and the two buttons.
	const bool bCleared = Trade->Notice.Contains(TEXT("cleared"));
	DrawText(Trade->Notice.IsEmpty() ? FString(TEXT("Both must accept. Any change clears both accepts. A gift is fine: their side can stay empty.")) : Trade->Notice.Left(90),
		bCleared ? PTradeRed : PTradeDim, X, Y, Small, 1.0f);
	Y += 24.0f;
	const float BW = (PW - 48.0f) * 0.5f;
	DrawPolishedButton(X, Y, BW, 34.0f, Trade->bAccepted ? FString(TEXT("ACCEPTED - WAITING FOR THEM")) : FString(TEXT("ACCEPT")), PTradeGreen, Trade->bAccepted);
	if (!Trade->bAccepted)
	{
		AddUiHitBox(FVector2D(X, Y), FVector2D(BW, 34.0f), FName(TEXT("PTrade|Accept")), true, 6);
	}
	DrawPolishedButton(X + BW + 16.0f, Y, BW, 34.0f, TEXT("CANCEL TRADE"), PTradeRed, false);
	AddUiHitBox(FVector2D(X + BW + 16.0f, Y), FVector2D(BW, 34.0f), FName(TEXT("PTrade|Cancel")), true, 6);
}

bool ADCCHUD::HandlePlayerTradeClick(const FString& Click)
{
	if (!Click.StartsWith(TEXT("PTrade|")))
	{
		return false;
	}
	UDCCPlayerTradeComponent* Trade = UDCCPlayerTradeComponent::Of(GetOwningCrawler());
	if (!Trade)
	{
		return true;
	}
	TArray<FString> Parts;
	Click.ParseIntoArray(Parts, TEXT("|"));
	const FString Verb = Parts.IsValidIndex(1) ? Parts[1] : FString();
	const int32 Arg = Parts.IsValidIndex(2) ? FCString::Atoi(*Parts[2]) : 0;
	if (Verb == TEXT("Yes")) { Trade->RespondToInvite(true); }
	else if (Verb == TEXT("No")) { Trade->RespondToInvite(false); }
	else if (Verb == TEXT("Offer")) { Trade->RequestOfferItem(Arg); }
	else if (Verb == TEXT("Remove")) { Trade->RequestRemoveOffer(Arg); }
	else if (Verb == TEXT("Gold")) { Trade->RequestSetGold(Arg); }
	else if (Verb == TEXT("Accept")) { Trade->RequestAccept(); }
	else if (Verb == TEXT("Cancel")) { Trade->RequestCancel(); }
	return true;
}

bool ADCCHUD::WantsPlayerTradeCursor() const
{
	const UDCCPlayerTradeComponent* Trade = UDCCPlayerTradeComponent::Of(GetOwningCrawler());
	return Trade && (Trade->IsTrading() || IsValid(Trade->InviteFrom));
}

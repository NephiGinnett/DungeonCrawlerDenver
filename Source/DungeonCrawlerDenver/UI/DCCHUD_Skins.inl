// Included at the end of DCCHUD.cpp, after DCCHUD_Crawlers.inl (it borrows that file's Wrapped() and the photo booth).
// The SKINS page of the Tab menu (2026-12-07, Zoe: "I don't think they should be in the shop ... Just a small viewer
// that let's you scroll through your discovered skins"). Every skin you own, turning slowly head to toe in the photo
// booth, with what wearing it does and a WEAR / TAKE OFF button. Skins you can still earn are listed under it with
// only the hint. A red dot marks a skin you own and have not looked at yet (kept on this machine, DCCCosmetics::SkinSeen).
#include "Arcade/DCCCosmetics.h"
#include "Arcade/DCCWalletComponent.h"

namespace
{
	FString SkinPlayerName(const ADCCCharacterBase* Crawler)
	{
		return Crawler && Crawler->GetPlayerState() ? Crawler->GetPlayerState()->GetPlayerName() : FString();
	}
}

void ADCCHUD::HandleSkinsClick(const FString& Id)
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwningPawn());
	UDCCWalletComponent* Wallet = Crawler ? Crawler->Wallet.Get() : nullptr;
	if (!Wallet)
	{
		return;
	}
	TArray<FName> Mine;
	for (const DCCCosmetics::FSkinInfo& Skin : DCCCosmetics::Skins())
	{
		if (Wallet->Owns(Skin.Id))
		{
			Mine.Add(Skin.Id);
		}
	}
	if (Id == TEXT("Prev") || Id == TEXT("Next"))
	{
		if (Mine.Num() > 0)
		{
			const int32 At = FMath::Max(0, Mine.IndexOfByKey(SkinPick));
			SkinPick = Mine[(At + (Id == TEXT("Next") ? 1 : Mine.Num() - 1)) % Mine.Num()];
		}
		return;
	}
	if (Id == TEXT("Wear"))
	{
		if (Wallet->Owns(SkinPick))
		{
			Wallet->Server_Wear(SkinPick);
		}
		return;
	}
	if (Id == TEXT("Off"))
	{
		Wallet->Server_TakeOff(DCCCosmetics::Look);
		return;
	}
	if (Id.StartsWith(TEXT("Pick|")))
	{
		const FName Want(*Id.RightChop(5));
		if (Wallet->Owns(Want))
		{
			SkinPick = Want;
		}
	}
}

float ADCCHUD::DrawSkins(float X, float Y, ADCCCharacterBase* Crawler)
{
	DrawText(TEXT("Skins"), HeadingColour, X, Y);
	Y += LineHeight + 4.0f;
	const float TopY = Y;
	const UDCCWalletComponent* Wallet = Crawler ? Crawler->Wallet.Get() : nullptr;
	const FString Me = SkinPlayerName(Crawler);
	if (!Wallet || Me.IsEmpty())
	{
		DrawText(TEXT("Nothing to show yet."), DimColour, X, Y);
		return Y + LineHeight;
	}

	TArray<const DCCCosmetics::FSkinInfo*> Mine, ToEarn;
	for (const DCCCosmetics::FSkinInfo& Skin : DCCCosmetics::Skins())
	{
		if (Wallet->Owns(Skin.Id))
		{
			Mine.Add(&Skin);
		}
		else if (DCCCosmetics::SkinFor(Skin, Me))
		{
			ToEarn.Add(&Skin);
		}
	}
	const FName Wearing = Wallet->WornIn(DCCCosmetics::Look);
	if (!Mine.ContainsByPredicate([this](const DCCCosmetics::FSkinInfo* S) { return S->Id == SkinPick; }))
	{
		// Open on a new one if there is one, else on what you have on, else the first.
		SkinPick = NAME_None;
		for (const DCCCosmetics::FSkinInfo* S : Mine)
		{
			if (!DCCCosmetics::SkinSeen(Me, S->Id))
			{
				SkinPick = S->Id;
				break;
			}
		}
		if (SkinPick.IsNone())
		{
			SkinPick = Mine.ContainsByPredicate([Wearing](const DCCCosmetics::FSkinInfo* S) { return S->Id == Wearing; }) ? Wearing
				: Mine.Num() > 0 ? Mine[0]->Id : NAME_None;
		}
	}

	// ---- the list ---------------------------------------------------------------------------------------------------
	constexpr float ListW = 300.0f;
	DrawText(FString::Printf(TEXT("YOURS (%d)"), Mine.Num()), DimColour, X, Y);
	Y += LineHeight;
	if (Mine.IsEmpty())
	{
		Y = Wrapped(this, TEXT("No skins yet. They are earned, never sold: see below for how."), DimColour, X, Y, ListW, LineHeight);
	}
	for (const DCCCosmetics::FSkinInfo* Skin : Mine)
	{
		const DCCCosmetics::FItem* Item = DCCCosmetics::Find(Skin->Id);
		const bool bSel = Skin->Id == SkinPick;
		AddUiHitBox(FVector2D(X, Y), FVector2D(ListW, LineHeight), FName(*(TEXT("Skin|Pick|") + Skin->Id.ToString())), true, 1);
		if (bSel)
		{
			DrawRect(FLinearColor(0.06f, 0.07f, 0.12f, 0.92f), X - 4.0f, Y - 1.0f, ListW, LineHeight);
		}
		DrawText(FString::Printf(TEXT(" %s"), Item ? Item->Name : *Skin->Id.ToString()), bSel ? HeadingColour : BodyColour, X, Y);
		const bool bNew = !DCCCosmetics::SkinSeen(Me, Skin->Id);
		const FString Tag = Skin->Id == Wearing ? TEXT("wearing") : bNew ? TEXT("new") : TEXT("");
		if (!Tag.IsEmpty())
		{
			float W = 0.0f, H = 0.0f;
			GetTextSize(Tag, W, H);
			DrawText(Tag, Skin->Id == Wearing ? FLinearColor(0.55f, 0.9f, 0.6f) : FLinearColor(1.0f, 0.45f, 0.40f), X + ListW - W - 24.0f, Y);
		}
		if (bNew)
		{
			// The red dot (Zoe: "when a player hasn't seen a skin they've unlocked, they see a red dot").
			DrawRect(FLinearColor(0.95f, 0.12f, 0.12f), X + ListW - 16.0f, Y + LineHeight * 0.5f - 5.0f, 10.0f, 10.0f);
		}
		Y += LineHeight;
	}
	if (ToEarn.Num() > 0)
	{
		Y += 10.0f;
		DrawText(TEXT("STILL OUT THERE"), DimColour, X, Y);
		Y += LineHeight;
		for (const DCCCosmetics::FSkinInfo* Skin : ToEarn)
		{
			const DCCCosmetics::FItem* Item = DCCCosmetics::Find(Skin->Id);
			DrawText(FString::Printf(TEXT(" %s"), Item ? Item->Name : *Skin->Id.ToString()), DimColour, X, Y);
			Y += LineHeight;
			Y = Wrapped(this, Skin->HowToGet, FLinearColor(0.55f, 0.58f, 0.66f), X + 14.0f, Y, ListW - 14.0f, LineHeight);
			Y += 4.0f;
		}
	}

	// ---- the viewer -----------------------------------------------------------------------------------------------------
	const DCCCosmetics::FSkinInfo* const* PickPtr = Mine.FindByPredicate([this](const DCCCosmetics::FSkinInfo* S) { return S->Id == SkinPick; });
	if (!PickPtr)
	{
		return Y;
	}
	const DCCCosmetics::FSkinInfo* Pick = *PickPtr;
	const DCCCosmetics::FItem* Item = DCCCosmetics::Find(Pick->Id);
	const float DX = X + ListW + 34.0f;
	float DY = TopY;
	constexpr float PicW = 256.0f, PicH = 320.0f;
	if (ADCCPortraitStage* Stage = GetPortraitStage())
	{
		const FString Key = TEXT("Skin|") + Pick->Id.ToString() + TEXT("|") + Me;
		if (PortraitShownKey != Key)
		{
			PortraitShownKey = Key;
			const FString Path = DCCCosmetics::SkinMeshPath(Pick->Id, Me);
			Stage->ShowMesh(Path.IsEmpty() ? nullptr : LoadObject<USkeletalMesh>(nullptr, *Path), 1.0f, 1.0f, true);
		}
		Stage->SetActive(true);
		DrawRect(FLinearColor(0.42f, 0.44f, 0.52f, 0.55f), DX - 2.0f, DY - 2.0f, PicW + 4.0f, PicH + 4.0f);
		if (UTextureRenderTarget2D* Picture = Stage->HasSubject() ? Stage->Image() : nullptr)
		{
			DrawTexture(Picture, DX, DY, PicW, PicH, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor::White, BLEND_Opaque);
		}
		else
		{
			DrawText(TEXT("(no picture yet)"), DimColour, DX + 60.0f, DY + PicH * 0.5f);
		}
	}
	// Looked at: the red dot for this one goes.
	DCCCosmetics::MarkSkinSeen(Me, Pick->Id);

	// Scroll buttons under the picture: < 2 / 5 >.
	const float BY = DY + PicH + 10.0f;
	auto Button = [this](const FString& Label, const TCHAR* Id, float BX, float BYIn, bool bLit) -> float
	{
		float TW = 0.0f, TH = 0.0f;
		GetTextSize(Label, TW, TH);
		const float BW = TW + 24.0f;
		AddUiHitBox(FVector2D(BX, BYIn), FVector2D(BW, LineHeight + 4.0f), FName(*(FString(TEXT("Skin|")) + Id)), true, 1);
		DrawRect(bLit ? FLinearColor(0.05f, 0.14f, 0.07f, 0.95f) : FLinearColor(0.05f, 0.06f, 0.10f, 0.92f), BX, BYIn, BW, LineHeight + 2.0f);
		DrawText(Label, bLit ? HeadingColour : BodyColour, BX + 12.0f, BYIn + 1.0f);
		return BW;
	};
	if (Mine.Num() > 1)
	{
		const int32 At = Mine.IndexOfByKey(Pick);
		float BX = DX;
		BX += Button(TEXT("<"), TEXT("Prev"), BX, BY, false) + 8.0f;
		const FString Count = FString::Printf(TEXT("%d / %d"), At + 1, Mine.Num());
		float CW = 0.0f, CH = 0.0f;
		GetTextSize(Count, CW, CH);
		DrawText(Count, DimColour, BX + 6.0f, BY + 1.0f);
		BX += CW + 20.0f;
		Button(TEXT(">"), TEXT("Next"), BX, BY, false);
	}

	// The words, beside the picture.
	const float TextX = DX + PicW + 24.0f;
	const float TextW = FMath::Max(240.0f, (MenuColumn2X > 0.0f ? MenuColumn2X + 400.0f : X + 820.0f) - TextX);
	DrawText(Item ? Item->Name : Pick->Id.ToString(), HeadingColour, TextX, DY, GEngine->GetMediumFont(), 1.0f);
	DY += LineHeight + 8.0f;
	if (Item && Item->Blurb && *Item->Blurb)
	{
		DY = Wrapped(this, Item->Blurb, BodyColour, TextX, DY, TextW, LineHeight);
		DY += 6.0f;
	}
	DrawText(TEXT("WEARING IT"), DimColour, TextX, DY);
	DY += LineHeight;
	DY = Wrapped(this, Pick->Effect, FLinearColor(1.0f, 0.78f, 0.45f), TextX + 14.0f, DY, TextW - 14.0f, LineHeight);
	DY += 6.0f;
	DrawText(TEXT("EARNED BY"), DimColour, TextX, DY);
	DY += LineHeight;
	DY = Wrapped(this, Pick->HowToGet, BodyColour, TextX + 14.0f, DY, TextW - 14.0f, LineHeight);
	DY += 14.0f;
	if (Wearing == Pick->Id)
	{
		Button(TEXT("TAKE OFF"), TEXT("Off"), TextX, DY, false);
	}
	else
	{
		Button(TEXT("WEAR"), TEXT("Wear"), TextX, DY, true);
	}
	DY += LineHeight + 12.0f;
	return FMath::Max(Y, FMath::Max(DY, BY + LineHeight + 8.0f));
}

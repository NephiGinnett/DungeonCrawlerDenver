// Included at the end of DCCHUD.cpp, after DCCHUD_Crawlers.inl (it borrows that file's Wrapped()).
// The QUESTS page of the Tab menu (2026-12-07, Zoe: "I think we need a quest tab too"). One place for every goal the
// arcade already keeps, each read from what the host replicates: what this game wants of you right now (the arena's own
// status lines), Hiss's Fame quest, the bounties (with CLAIM, the same as the Prize Counter's), the skins still to earn,
// and the Safe Room's challenge. Nothing here is new state; a new kind of goal adds a section, not a save field.
#include "Arcade/DCCArcadeArena.h"
#include "Arcade/DCCAudience.h"
#include "Arcade/DCCBounties.h"
#include "Arcade/DCCCosmetics.h"
#include "Arcade/DCCSupercanFight.h"
#include "Arcade/DCCWalletComponent.h"

void ADCCHUD::HandleQuestsClick(const FString& Id)
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwningPawn());
	if (Crawler && Crawler->Wallet && Id.StartsWith(TEXT("Claim|")))
	{
		Crawler->Wallet->Server_ClaimBounty(FName(*Id.RightChop(6)));
	}
}

int32 ADCCHUD::UnclaimedBounties(const ADCCCharacterBase* Crawler)
{
	const UDCCWalletComponent* Wallet = Crawler ? Crawler->Wallet.Get() : nullptr;
	int32 Count = 0;
	if (Wallet)
	{
		for (const DCCBounties::FBounty& B : DCCBounties::All())
		{
			Count += (Wallet->BountyDone(B.Id) && !Wallet->BountyPaid(B.Id)) ? 1 : 0;
		}
	}
	return Count;
}

float ADCCHUD::DrawQuests(float X, float Y, ADCCCharacterBase* Crawler)
{
	DrawText(TEXT("Quests"), HeadingColour, X, Y);
	Y += LineHeight + 4.0f;
	const UDCCWalletComponent* Wallet = Crawler ? Crawler->Wallet.Get() : nullptr;
	const FString Me = Crawler && Crawler->GetPlayerState() ? Crawler->GetPlayerState()->GetPlayerName() : FString();
	const float Right = MenuColumn2X > 0.0f ? MenuColumn2X + 400.0f : X + 900.0f;
	const float W = FMath::Max(420.0f, Right - X);
	const FLinearColor Done(0.55f, 0.9f, 0.6f), Gold(1.0f, 0.8f, 0.35f);
	auto Heading = [this, X, &Y](const FString& Text)
	{
		Y += 8.0f;
		DrawText(Text, DimColour, X, Y);
		Y += LineHeight;
		DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.06f), X, Y - 3.0f, 520.0f, 1.0f);
	};
	auto Bar = [this](float BX, float BY, float BW, float Fill, const FLinearColor& Colour)
	{
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.5f), BX, BY, BW, 8.0f);
		DrawRect(Colour, BX, BY, BW * FMath::Clamp(Fill, 0.0f, 1.0f), 8.0f);
	};

	// ---- this game: the arena's own goals (what the top-left panel says, kept here too) ----
	const ADCCArcadeArena* Arena = nullptr;
	for (TActorIterator<ADCCArcadeArena> It(GetWorld()); It; ++It) { Arena = *It; break; }
	if (Arena && (!Arena->Title.IsEmpty() || Arena->StatusLines.Num() > 0))
	{
		Heading(Arena->Title.IsEmpty() ? FString(TEXT("RIGHT NOW")) : FString::Printf(TEXT("RIGHT NOW: %s"), *Arena->Title.ToUpper()));
		for (const FString& Line : Arena->StatusLines)
		{
			if (!Line.IsEmpty())
			{
				Y = Wrapped(this, Line, BodyColour, X + 14.0f, Y, W - 14.0f, LineHeight);
			}
		}
	}

	// ---- Old Gus's quest, once someone has asked him (2026-12-08, Zoe: "I'd like if the quest did actually show up after
	// talking to ol gus, that way players know they should talk the rest into leaving") ----
	if (const ADCCArcadeClimb* Mountain = Cast<ADCCArcadeClimb>(Arena); Mountain && Mountain->EvacStage == 1)
	{
		Heading(TEXT("OLD GUS'S QUEST: GET OUT OF DODGE"));
		// In ADCCArcadeClimb::EvacIndex order (Arcade/DCCMountainMeadow.cpp).
		const TCHAR* Names[] = { TEXT("Sheriff Dusty"), TEXT("Ma Ore"), TEXT("Old Gus"), TEXT("Banjo Bea") };
		for (int32 i = 0; i < ADCCArcadeClimb::EvacCount; ++i)
		{
			const bool bLost = (Mountain->EvacLost & (1 << i)) != 0;
			const bool bAgreed = (Mountain->EvacAgreed & (1 << i)) != 0;
			DrawText(FString::Printf(TEXT(" %s"), Names[i]), bLost ? DimColour : bAgreed ? Done : BodyColour, X, Y);
			const FString Tag = bLost ? FString(TEXT("caught by the lava")) : bAgreed ? FString(TEXT("leaving")) : FString(TEXT("talk them round"));
			float TW = 0.0f, TH = 0.0f;
			GetTextSize(Tag, TW, TH);
			DrawText(Tag, bLost ? FLinearColor(1.0f, 0.4f, 0.3f) : bAgreed ? Done : Gold, X + W - TW, Y);
			Y += LineHeight;
		}
		Y = Wrapped(this, TEXT("Talk to each of them in Fort Tiner (E, then the persuade row; Charisma). Someone who turns you down will still hear a friend out. "
			"Then get out alive yourselves: 600 gold each, paid when the floor ends, to everyone still standing."), DimColour, X + 14.0f, Y, W - 14.0f, LineHeight);
	}

	// ---- Hiss's quest: Fame ----
	if (Wallet)
	{
		Heading(TEXT("HISS CRANSON'S QUEST"));
		const bool bSuit = Wallet->Owns(DCCCosmetics::BoythrobLook);
		DrawText(FString::Printf(TEXT(" Reach Fame %d for the Boythrob outfit"), DCCCosmetics::SuitFame), bSuit ? Done : BodyColour, X, Y);
		if (bSuit)
		{
			DrawText(TEXT("DONE"), Done, X + W - 60.0f, Y);
		}
		Y += LineHeight;
		if (!bSuit)
		{
			const int32 Need = DCCAudience::FameToNext(Wallet->FameLevel);
			const float Within = Wallet->Fame / float(FMath::Max(1, Need));
			Bar(X + 14.0f, Y + 4.0f, 300.0f, (Wallet->FameLevel + Within) / float(DCCCosmetics::SuitFame), Gold);
			DrawText(FString::Printf(TEXT("Fame %d of %d"), Wallet->FameLevel, DCCCosmetics::SuitFame), DimColour, X + 330.0f, Y - 2.0f);
			Y += LineHeight;
			Y = Wrapped(this, TEXT("Fame comes from viewers: fights, stunts, emotes (more near a boss), music playing and sprays on the walls."), DimColour, X + 14.0f, Y, W - 14.0f, LineHeight);
		}
	}

	// ---- bounties ----
	if (Wallet)
	{
		const int32 Waiting = UnclaimedBounties(Crawler);
		Heading(Waiting > 0 ? FString::Printf(TEXT("BOUNTIES  (%d to claim)"), Waiting) : FString(TEXT("BOUNTIES")));
		for (const DCCBounties::FBounty& B : DCCBounties::All())
		{
			const bool bDone = Wallet->BountyDone(B.Id);
			const bool bPaid = Wallet->BountyPaid(B.Id);
			DrawText(FString::Printf(TEXT(" %s"), B.Name), bPaid ? DimColour : bDone ? Done : BodyColour, X, Y);
			const FString Tag = bPaid ? FString(TEXT("claimed")) : FString::Printf(TEXT("%d gold"), B.Reward);
			float TW = 0.0f, TH = 0.0f;
			GetTextSize(Tag, TW, TH);
			if (bDone && !bPaid)
			{
				const float BW = 74.0f;
				const float BX = X + W - BW;
				AddUiHitBox(FVector2D(BX, Y), FVector2D(BW, LineHeight), FName(*FString::Printf(TEXT("Quest|Claim|%s"), *B.Id.ToString())), true, 1);
				DrawRect(FLinearColor(0.05f, 0.14f, 0.07f, 0.95f), BX, Y, BW, LineHeight - 2.0f);
				DrawText(TEXT("CLAIM"), HeadingColour, BX + 14.0f, Y);
				DrawText(Tag, Gold, BX - TW - 12.0f, Y);
			}
			else
			{
				DrawText(Tag, bPaid ? DimColour : Gold, X + W - TW, Y);
			}
			Y += LineHeight;
			if (!bPaid)
			{
				Y = Wrapped(this, FString::Printf(TEXT("%s  (%s)"), B.Blurb, B.Where), DimColour, X + 14.0f, Y, W - 120.0f, LineHeight);
			}
		}
	}

	// ---- skins still to earn ----
	if (Wallet)
	{
		bool bAny = false;
		for (const DCCCosmetics::FSkinInfo& Skin : DCCCosmetics::Skins())
		{
			if (Wallet->Owns(Skin.Id) || !DCCCosmetics::SkinFor(Skin, Me) || Skin.Id == DCCCosmetics::BoythrobLook)
			{
				continue; // the Boythrob outfit is Hiss's quest, above
			}
			if (!bAny)
			{
				Heading(TEXT("SKINS TO EARN"));
				bAny = true;
			}
			const DCCCosmetics::FItem* Item = DCCCosmetics::Find(Skin.Id);
			DrawText(FString::Printf(TEXT(" %s"), Item ? Item->Name : *Skin.Id.ToString()), BodyColour, X, Y);
			Y += LineHeight;
			Y = Wrapped(this, Skin.HowToGet, DimColour, X + 14.0f, Y, W - 14.0f, LineHeight);
		}
	}

	// ---- the Safe Room's challenge ----
	if (const ADCCSupercanFight* Fight = ADCCSupercanFight::Get(GetWorld()); Fight && Fight->bCanShown)
	{
		Heading(TEXT("SAFE ROOM CHALLENGE"));
		DrawText(TEXT(" The Supercan"), BodyColour, X, Y);
		Y += LineHeight;
		Y = Wrapped(this, TEXT("The can on the pedestal at the far end of the hall. Bring Vaughn, open it with E, and knock the Supercan down to his last hit point. Nobody dies in there."),
			DimColour, X + 14.0f, Y, W - 14.0f, LineHeight);
	}
	return Y;
}

// Included at the end of DCCHUD.cpp (it shares that file's line height and colours).
// The CRAWLERS page of the Tab menu (2026-11-30): the party's own five on top, then everyone you have met, each with a
// bust (rebuilt from their look code, UI/DCCPortraitStage), where you met them and what you have learned about them.
// What a page shows grows with what you did: seeing them gives a face and a name, talking gives the basics, asking about
// their past gives the whole file, and the System's note follows once you have spoken. The System is crude on purpose.
#include "UI/DCCHUD.h"

#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCCrawlerDossier.h"
#include "Characters/DCCRivalLook.h"
#include "Characters/DCCEnemyCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "Items/DCCInventoryComponent.h"
#include "Skills/DCCSkillComponent.h"
#include "Stats/DCCStatsComponent.h"
#include "UI/DCCPortraitStage.h"
#include "Characters/DCCAllyCharacters.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"

namespace
{
	/** Draws Text wrapped to Width and returns the Y under it. */
	float Wrapped(ADCCHUD* Hud, const FString& Text, const FLinearColor& Colour, float X, float Y, float Width, float LineH)
	{
		TArray<FString> Words;
		Text.ParseIntoArray(Words, TEXT(" "));
		FString Line;
		for (const FString& Word : Words)
		{
			const FString Try = Line.IsEmpty() ? Word : Line + TEXT(" ") + Word;
			float W = 0.0f, H = 0.0f;
			Hud->GetTextSize(Try, W, H);
			if (W > Width && !Line.IsEmpty())
			{
				Hud->DrawText(Line, Colour, X, Y);
				Y += LineH;
				Line = Word;
			}
			else
			{
				Line = Try;
			}
		}
		if (!Line.IsEmpty())
		{
			Hud->DrawText(Line, Colour, X, Y);
			Y += LineH;
		}
		return Y;
	}

	FString FirstLine(const FString& Text)
	{
		int32 Cut = INDEX_NONE;
		Text.FindChar(TEXT('\n'), Cut);
		return Cut > 0 ? Text.Left(Cut) : Text;
	}
}

ADCCPortraitStage* ADCCHUD::GetPortraitStage()
{
	if (!PortraitStage && GetWorld())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Params.ObjectFlags |= RF_Transient;
		// Well away from the loot studio (which hangs at 200000), and high, never below the world (fog).
		PortraitStage = GetWorld()->SpawnActor<ADCCPortraitStage>(ADCCPortraitStage::StaticClass(), FTransform(FVector(60000.0f, 0.0f, 240000.0f)), Params);
	}
	return PortraitStage;
}

void ADCCHUD::OpenCrawlerPage(ADCCCharacterBase* Who)
{
	const ADCCEnemyCharacter* Rival = Cast<ADCCEnemyCharacter>(Who);
	if (Rival && Rival->RivalLookCode > 0)
	{
		CrawlerPick = FString::Printf(TEXT("M%d"), Rival->RivalLookCode);
	}
	else if (Who)
	{
		const int32 Body = DCCDossier::PartyBody(Who->DisplayName.ToString());
		if (Body >= 0)
		{
			CrawlerPick = FString::Printf(TEXT("P%s"), *DCCDossier::PartyNames()[Body == 0 ? 0 : Body == 1 ? 1 : Body == 2 ? 3 : Body == 3 ? 2 : 4]);
		}
	}
	OpenMenuTab(EDCCMenuTab::Crawlers);
}

void ADCCHUD::HandleCrawlersClick(const FString& Id)
{
	if (Id == TEXT("Lang"))
	{
		DCCDossier::SetClean(!DCCDossier::IsClean());
		return;
	}
	// Ord|<row>|<order>: an order to someone in your party (0 follow, 1 wait, 2 leave the party).
	if (Id.StartsWith(TEXT("Ord|")))
	{
		TArray<FString> Parts;
		Id.ParseIntoArray(Parts, TEXT("|"));
		ADCCCharacterBase* Me = Cast<ADCCCharacterBase>(GetOwningPawn());
		const int32 Row = Parts.Num() == 3 ? FCString::Atoi(*Parts[1]) : -1;
		ADCCEnemyCharacter* Member = PartyRows.IsValidIndex(Row) ? PartyRows[Row].Get() : nullptr;
		if (Me && Member)
		{
			Me->Server_PartyOrder(Member, uint8(FCString::Atoi(*Parts[2])));
		}
		return;
	}
	CrawlerPick = Id;
}

float ADCCHUD::DrawCrawlers(float X, float Y, ADCCCharacterBase* Crawler)
{
	DrawText(TEXT("Crawlers"), HeadingColour, X, Y);
	Y += LineHeight + 4.0f;
	const float TopY = Y;

	struct FRow
	{
		FString Key;
		FString Label;
		FString Sub;
		int32 Code = 0;       // 0 for the party
		FString PartyName;
		DCCDossier::FMet Met;
	};
	// Who is actually here (2026-12-03, the party): players in this game, and the NPC crawlers in your party.
	TArray<FString> PlayersHere;
	TArray<ADCCEnemyCharacter*> Followers;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			ADCCEnemyCharacter* Npc = Cast<ADCCEnemyCharacter>(*It);
			if (Npc)
			{
				if (Crawler && Npc->IsInPartyOf(Crawler) && Npc->IsAlive())
				{
					Followers.Add(Npc);
				}
			}
			else if (*It != Crawler && It->GetPlayerState())
			{
				PlayersHere.Add(It->GetPlayerState()->GetPlayerName());
			}
		}
	}

	TArray<FRow> Rows;
	for (const FString& Name : DCCDossier::PartyNames())
	{
		FRow Row;
		Row.Key = TEXT("P") + Name;
		Row.Label = Name;
		const bool bSelf = Crawler && Crawler->GetPlayerState() && Crawler->GetPlayerState()->GetPlayerName() == Name;
		const bool bPlayer = PlayersHere.Contains(Name);
		const bool bCopy = Followers.ContainsByPredicate([&Name](const ADCCEnemyCharacter* F) { return FirstLine(F->DisplayName.ToString()).EndsWith(Name); });
		Row.Sub = bSelf ? TEXT("you") : bPlayer ? TEXT("here") : bCopy ? TEXT("with you") : TEXT("not here");
		Row.PartyName = Name;
		Rows.Add(Row);
	}
	if (Crawler && Crawler->Skills)
	{
		for (int32 i = Crawler->Skills->MetBook.Num() - 1; i >= 0; --i) // newest first
		{
			FRow Row;
			if (DCCDossier::Decode(Crawler->Skills->MetBook[i], Row.Met))
			{
				Row.Code = Row.Met.Code;
				Row.Key = FString::Printf(TEXT("M%d"), Row.Code);
				Row.Label = Row.Met.Name;
				Row.Sub = Row.Met.Place;
				Rows.Add(Row);
			}
		}
	}
	if (CrawlerPick.IsEmpty() || !Rows.ContainsByPredicate([this](const FRow& R) { return R.Key == CrawlerPick; }))
	{
		// A pick that is not here yet (asked a second ago, the server's reply is still coming) is kept; otherwise the first.
		if (CrawlerPick.IsEmpty() || !CrawlerPick.StartsWith(TEXT("M")))
		{
			CrawlerPick = Rows.Num() > 0 ? Rows[0].Key : FString();
		}
	}

	// ---- with you now: players here, and your party's NPC crawlers with their orders ------------------------------------
	constexpr float ListW = 300.0f;
	PartyRows.Reset();
	DrawText(TEXT("WITH YOU NOW"), DimColour, X, Y);
	Y += LineHeight;
	if (PlayersHere.IsEmpty() && Followers.IsEmpty())
	{
		Y = Wrapped(this, TEXT("Nobody yet. Persuade a crawler, then ask them to join your party."), DimColour, X, Y, ListW, LineHeight);
	}
	for (const FString& Name : PlayersHere)
	{
		DrawText(FString::Printf(TEXT(" %s"), *Name), BodyColour, X, Y);
		float W = 0.0f, H = 0.0f;
		GetTextSize(TEXT("player"), W, H);
		DrawText(TEXT("player"), FLinearColor(0.55f, 0.9f, 0.6f), X + ListW - W - 12.0f, Y);
		Y += LineHeight;
	}
	for (ADCCEnemyCharacter* Member : Followers)
	{
		const int32 Index = PartyRows.Add(Member);
		const UDCCStatsComponent* MemberStats = Member->Stats;
		const FString State = Member->IsDowned() ? TEXT("down") : Member->bHoldingPosition ? TEXT("waiting") : TEXT("following");
		DrawText(FString::Printf(TEXT(" %s"), *FirstLine(Member->DisplayName.ToString())), BodyColour, X, Y);
		const FString Tag = MemberStats ? FString::Printf(TEXT("%d/%d  %s"), MemberStats->CurrentHitPoints, MemberStats->MaxHitPoints, *State) : State;
		float W = 0.0f, H = 0.0f;
		GetTextSize(Tag, W, H);
		DrawText(Tag, Member->bHoldingPosition ? FLinearColor(1.0f, 0.8f, 0.4f) : FLinearColor(0.55f, 0.9f, 0.6f), X + ListW - W - 12.0f, Y);
		Y += LineHeight;
		// The orders, as buttons.
		const TCHAR* Orders[] = { TEXT("Follow"), TEXT("Wait"), TEXT("Leave party") };
		const int32 OrderCount = Member->IsA<ADCCSummonedAlly>() ? 2 : 3;
		float BX = X + 12.0f;
		for (int32 o = 0; o < OrderCount; ++o)
		{
			float TW = 0.0f, TH = 0.0f;
			GetTextSize(Orders[o], TW, TH);
			const float BW = TW + 16.0f;
			const bool bLit = (o == 0 && !Member->bHoldingPosition) || (o == 1 && Member->bHoldingPosition);
			AddUiHitBox(FVector2D(BX, Y), FVector2D(BW, LineHeight), FName(*FString::Printf(TEXT("Crawl|Ord|%d|%d"), Index, o)), true, 1);
			DrawRect(bLit ? FLinearColor(0.22f, 0.32f, 0.24f, 0.9f) : FLinearColor(0.12f, 0.14f, 0.20f, 0.85f), BX, Y, BW, LineHeight - 2.0f);
			DrawText(Orders[o], bLit ? HeadingColour : BodyColour, BX + 8.0f, Y);
			BX += BW + 6.0f;
		}
		Y += LineHeight + 4.0f;
	}
	Y += 8.0f;

	// ---- the list ---------------------------------------------------------------------------------------------------
	const int32 MaxRows = FMath::Max(6, FMath::FloorToInt((Canvas->SizeY / FMath::Max(UiScale, 0.01f) - Y - 80.0f) / LineHeight));
	DrawText(TEXT("YOUR PARTY"), DimColour, X, Y);
	Y += LineHeight;
	int32 Shown = 0;
	bool bMetHeading = false;
	for (const FRow& Row : Rows)
	{
		if (Row.Code != 0 && !bMetHeading)
		{
			Y += 6.0f;
			DrawText(FString::Printf(TEXT("MET (%d)"), Rows.Num() - DCCDossier::PartyNames().Num()), DimColour, X, Y);
			Y += LineHeight;
			bMetHeading = true;
		}
		if (++Shown > MaxRows + DCCDossier::PartyNames().Num())
		{
			DrawText(TEXT("  ..."), DimColour, X, Y);
			Y += LineHeight;
			break;
		}
		const bool bSel = Row.Key == CrawlerPick;
		AddUiHitBox(FVector2D(X, Y), FVector2D(ListW, LineHeight), FName(*(TEXT("Crawl|") + Row.Key)), true, 1);
		if (bSel)
		{
			DrawRect(FLinearColor(0.16f, 0.18f, 0.26f, 0.85f), X - 4.0f, Y - 1.0f, ListW, LineHeight);
		}
		DrawText(FString::Printf(TEXT(" %s"), *FirstLine(Row.Label)), bSel ? HeadingColour : BodyColour, X, Y);
		if (!Row.Sub.IsEmpty())
		{
			// A stance other than neutral shows beside the name, so a list of forty tells you who is off you.
			const int32 Now = DCCDossier::WarmthNow(Row.Met, GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f);
			FString Tag = (Row.Code != 0 && DCCDossier::StanceName(Now) != TEXT("Neutral")) ? DCCDossier::StanceName(Now) : Row.Sub;
			FLinearColor TagColour = Row.Code != 0 ? DCCDossier::StanceColour(Now)
				: (Row.Sub == TEXT("here") || Row.Sub == TEXT("with you")) ? FLinearColor(0.55f, 0.9f, 0.6f) : DimColour;
			if (Row.Code != 0 && Row.Met.Fate.StartsWith(TEXT("Died")))
			{
				Tag = TEXT("dead");
				TagColour = FLinearColor(1.0f, 0.5f, 0.45f);
			}
			float W = 0.0f, H = 0.0f;
			GetTextSize(Tag, W, H);
			DrawText(Tag, TagColour, X + ListW - W - 12.0f, Y);
		}
		Y += LineHeight;
	}
	if (!bMetHeading)
	{
		Y += 6.0f;
		DrawText(TEXT("Nobody met yet. Get close to a crawler."), DimColour, X, Y);
		Y += LineHeight;
	}

	// Language of the System's notes: a button, never a console command.
	Y += 10.0f;
	AddUiHitBox(FVector2D(X, Y), FVector2D(ListW, LineHeight), FName(TEXT("Crawl|Lang")), true, 1);
	DrawRect(FLinearColor(0.12f, 0.14f, 0.20f, 0.85f), X - 4.0f, Y - 1.0f, ListW, LineHeight);
	DrawText(FString::Printf(TEXT(" SYSTEM LANGUAGE: %s"), DCCDossier::IsClean() ? TEXT("CLEAN") : TEXT("CRUDE")), BodyColour, X, Y);

	// ---- the page -------------------------------------------------------------------------------------------------------
	const FRow* Pick = Rows.FindByPredicate([this](const FRow& R) { return R.Key == CrawlerPick; });
	const float DX = X + ListW + 34.0f;
	float DY = TopY;
	const float TextW = FMath::Max(260.0f, (MenuColumn2X > 0.0f ? MenuColumn2X + 400.0f : X + 760.0f) - (DX + 230.0f));
	const float TextX = DX + 224.0f;
	if (!Pick)
	{
		if (CrawlerPick.StartsWith(TEXT("M")))
		{
			DrawText(TEXT("Reading their file..."), DimColour, DX, DY);
		}
		return Y;
	}

	DCCDossier::FDossier Dossier;
	int32 BodyIndex = 0;
	float Height = 1.0f, Girth = 1.0f;
	int32 Flags = 0xFF;
	int32 Warmth = 0;
	FString KitLine;
	// The party's own current body (2026-12-07): the rival list's index is their OLD body, which only rivals still wear.
	USkeletalMesh* PartyMesh = nullptr;
	if (Pick->Code == 0)
	{
		DCCDossier::ForParty(Pick->PartyName, Dossier);
		BodyIndex = FMath::Max(0, DCCDossier::PartyBody(Pick->PartyName));
		const ADCCCharacterBase* Me = Cast<ADCCCharacterBase>(GetOwningPawn());
		if (Me && Me->Onboarding)
		{
			if (const TSoftObjectPtr<USkeletalMesh>* Wanted = Me->Onboarding->CrawlerMeshes.Find(FName(*Pick->PartyName)))
			{
				PartyMesh = Wanted->LoadSynchronous();
			}
		}
	}
	else
	{
		int32 Seed = 0, Class = 0;
		DCCRivalLook::Unpack(Pick->Code, Seed, Class);
		const DCCRivalLook::FLook Look = DCCRivalLook::Make(Seed, Class);
		Dossier = DCCDossier::ForRival(Seed, Class, FirstLine(Pick->Met.Name));
		BodyIndex = Look.Body;
		Height = Look.Height;
		Girth = Look.Girth;
		Flags = Pick->Met.Flags;
		Warmth = DCCDossier::WarmthNow(Pick->Met, GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f);
		KitLine = FString::Printf(TEXT("%s%s%s"), Look.MainHand.IsNone() ? TEXT("") : *Look.MainHand.ToString(),
			Look.OffHand.IsNone() ? TEXT("") : *FString(TEXT(", ") + Look.OffHand.ToString()),
			Look.Hat.IsNone() ? TEXT("") : *FString(TEXT(", ") + Look.Hat.ToString()));
	}
	const bool bTalked = (Flags & DCCDossier::MetTalked) != 0;
	const bool bHistory = (Flags & DCCDossier::MetHistory) != 0;
	const bool bGear = (Flags & DCCDossier::MetGear) != 0;

	// The bust.
	if (ADCCPortraitStage* Stage = GetPortraitStage())
	{
		const FString Key = FString::Printf(TEXT("%s|%d"), *CrawlerPick, BodyIndex);
		if (PortraitShownKey != Key)
		{
			PortraitShownKey = Key;
			if (PartyMesh)
			{
				Stage->ShowMesh(PartyMesh, Height, Girth, false);
			}
			else
			{
				Stage->Show(BodyIndex, Height, Girth, FLinearColor::White);
			}
		}
		Stage->SetActive(true);
		DrawRect(FLinearColor(0.42f, 0.44f, 0.52f, 0.55f), DX - 2.0f, DY - 2.0f, 212.0f, 264.0f);
		if (UTextureRenderTarget2D* Picture = Stage->Image())
		{
			DrawTexture(Picture, DX, DY, 208.0f, 260.0f, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor::White, BLEND_Opaque);
		}
	}

	DrawText(Dossier.Name.IsEmpty() ? FirstLine(Pick->Label) : Dossier.Name, HeadingColour, TextX, DY, GEngine->GetMediumFont(), 1.0f);
	DY += LineHeight + 6.0f;
	DrawText(Dossier.Title, DimColour, TextX, DY);
	DY += LineHeight + 4.0f;

	auto Field = [&](const TCHAR* Label, const FString& Value, bool bKnown)
	{
		DrawText(Label, DimColour, TextX, DY);
		DY += LineHeight;
		DY = Wrapped(this, bKnown ? Value : FString(TEXT("???  (talk to them)")), bKnown ? BodyColour : DimColour, TextX + 14.0f, DY, TextW, LineHeight);
		DY += 3.0f;
	};

	if (Pick->Code != 0)
	{
		Field(TEXT("MET"), FString::Printf(TEXT("%s. %s"), *Pick->Met.Place, Pick->Met.Met > 1 ? *FString::Printf(TEXT("Run into %d times."), Pick->Met.Met) : TEXT("")), true);
	}
	Field(TEXT("AGE / FROM"), Dossier.Age > 0 ? FString::Printf(TEXT("%d, from %s"), Dossier.Age, *Dossier.Hometown) : Dossier.Hometown, bTalked);
	TArray<FString> JobsShown = Dossier.Jobs;
	if (!bHistory && JobsShown.Num() > 1)
	{
		JobsShown.SetNum(1); // a first chat gives the current job; the rest of the career is the history
	}
	Field(TEXT("WORK"), FString::Join(JobsShown, TEXT(";  ")), (bTalked || Pick->Code == 0) && JobsShown.Num() > 0);
	Field(TEXT("ON THE SIDE"), Dossier.Hobby, bHistory);
	Field(TEXT("FAMILY"), Dossier.Family, bHistory);
	Field(TEXT("HOW THEY GOT HERE"), Dossier.Arrival, bHistory);
	Field(TEXT("SAYS"), Dossier.Funny, bHistory);
	if (Pick->Code != 0)
	{
		Field(TEXT("CARRYING"), KitLine, bGear);
	}
	if (Pick->Code != 0)
	{
		// What they think of you, and why: the web's one visible output (an opinion with no reason reads as random).
		DY += 2.0f;
		DrawText(TEXT("THINKS OF YOU"), DimColour, TextX, DY);
		DY += LineHeight;
		DrawText(DCCDossier::StanceName(Warmth), DCCDossier::StanceColour(Warmth), TextX + 14.0f, DY);
		DY += LineHeight;
		if (!Pick->Met.Fate.IsEmpty())
		{
			DrawText(TEXT("FATE"), DimColour, TextX, DY);
			DY += LineHeight;
			DY = Wrapped(this, Pick->Met.Fate, Pick->Met.Fate.StartsWith(TEXT("Died")) ? FLinearColor(1.0f, 0.5f, 0.45f) : FLinearColor(0.55f, 0.95f, 0.60f), TextX + 14.0f, DY, TextW, LineHeight);
		}
		if (!Pick->Met.Reason.IsEmpty())
		{
			DY = Wrapped(this, FString::Printf(TEXT("Because you %s."), *Pick->Met.Reason), DimColour, TextX + 14.0f, DY, TextW, LineHeight);
		}
	}
	DY += 4.0f;
	DrawText(TEXT("THE SYSTEM NOTES"), HeadingColour, TextX, DY);
	DY += LineHeight;
	DY = Wrapped(this, bTalked || Pick->Code == 0 ? DCCDossier::Filter(Dossier.SystemNote) : FString(TEXT("The System has not been introduced. It will be, and it'll have notes.")),
		bTalked || Pick->Code == 0 ? FLinearColor(1.0f, 0.78f, 0.45f) : DimColour, TextX + 14.0f, DY, TextW, LineHeight);
	return FMath::Max(Y, DY);
}

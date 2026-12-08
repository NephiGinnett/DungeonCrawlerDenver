#include "Arcade/DCCUnboxingStage.h"

#include "Arcade/DCCArcadeGames.h"
#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCSynthAudio.h"
#include "Combat/DCCGameState.h"
#include "Components/TextRenderComponent.h"
#include "Engine/TextRenderActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "Equipment/DCCEquipmentTypes.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Items/DCCInventoryComponent.h"
#include "Net/UnrealNetwork.h"
#include "Progression/DCCAchievementComponent.h"
#include "UI/DCCEventLogTypes.h"
#include "UI/DCCItemVisuals.h"

namespace
{
	// In the Safe Room's south-west, between Hiss's talk show (west end) and the Training Grounds door (x -2000):
	// the screen on the south wall, the square in front of it, three rows of benches facing south.
	constexpr float ScreenX = -3500.0f;
	constexpr float SouthWallY = -1700.0f;
	constexpr float ScreenW = 1500.0f, ScreenH = 620.0f, ScreenZ = 520.0f;
	const FVector SquareMid(-3500.0f, -1180.0f, 0.0f);
	constexpr float SquareHalf = 210.0f;
	constexpr int32 MaxLines = 9;
	constexpr float LineEvery = 0.55f;

	/** A short ding, brighter for rarer things. */
	const TArray<int16>& DingPcm()
	{
		static TArray<int16> Pcm;
		if (Pcm.IsEmpty())
		{
			constexpr int32 Rate = 22050;
			const int32 N = Rate * 6 / 10;
			Pcm.SetNumUninitialized(N);
			for (int32 i = 0; i < N; ++i)
			{
				const float T = float(i) / Rate;
				const float V = (FMath::Sin(2.0f * PI * 1318.5f * T) + 0.4f * FMath::Sin(2.0f * PI * 2637.0f * T)) * FMath::Exp(-7.0f * T);
				Pcm[i] = int16(FMath::Clamp(V * 0.35f * FMath::Min(1.0f, T * 600.0f), -1.0f, 1.0f) * 32000.0f);
			}
		}
		return Pcm;
	}
}

ADCCUnboxingStage::ADCCUnboxingStage()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(false);
	SetNetUpdateFrequency(5.0f);
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void ADCCUnboxingStage::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCUnboxingStage, ShowWho);
	DOREPLIFETIME(ADCCUnboxingStage, ShowReveal);
	DOREPLIFETIME(ADCCUnboxingStage, ShowWatchers);
	DOREPLIFETIME(ADCCUnboxingStage, ShowSerial);
}

ADCCArcadeLobby* ADCCUnboxingStage::FindLobby() const
{
	for (TActorIterator<ADCCArcadeLobby> It(GetWorld()); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

void ADCCUnboxingStage::Build(ADCCArcadeLobby* Lobby)
{
	bBuilt = true;
	Origin = Lobby->GetActorLocation();
	ADCCArcadeArena* A = Lobby;
	const FVector O = Origin;
	const FLinearColor Gold(1.0f, 0.75f, 0.25f), Pink(1.0f, 0.3f, 0.75f), Ink(0.02f, 0.02f, 0.035f), Plum(0.2f, 0.08f, 0.26f);

	// The screen, against the south wall, facing the room (+Y), in a gold frame.
	const FVector Screen = O + FVector(ScreenX, SouthWallY + 25.0f, ScreenZ);
	A->Block(Screen, FVector(ScreenW, 20.0f, ScreenH), Ink, 0.0f, false);
	A->Block(Screen + FVector(0, -6.0f, ScreenH * 0.5f + 15.0f), FVector(ScreenW + 60.0f, 14.0f, 30.0f), Gold, 0.0f, false);
	A->Block(Screen + FVector(0, -6.0f, -ScreenH * 0.5f - 15.0f), FVector(ScreenW + 60.0f, 14.0f, 30.0f), Gold, 0.0f, false);
	A->Block(Screen + FVector(-ScreenW * 0.5f - 15.0f, -6.0f, 0), FVector(30.0f, 14.0f, ScreenH + 60.0f), Gold, 0.0f, false);
	A->Block(Screen + FVector(ScreenW * 0.5f + 15.0f, -6.0f, 0), FVector(30.0f, 14.0f, ScreenH + 60.0f), Gold, 0.0f, false);
	const FVector Face = Screen + FVector(0, 14.0f, 0);
	TitleText = A->Sign(Face + FVector(0, 0, ScreenH * 0.5f - 70.0f), 90.0f, TEXT("THE UNBOXING STAGE"), FColor(255, 214, 120), 46.0f, false);
	for (int32 i = 0; i < MaxLines; ++i)
	{
		LineTexts.Add(A->Sign(Face + FVector(0, 0, ScreenH * 0.5f - 140.0f - i * 46.0f), 90.0f, TEXT(" "), FColor(235, 235, 240), 30.0f, false));
	}
	FooterText = A->Sign(Face + FVector(0, 0, -ScreenH * 0.5f + 40.0f), 90.0f, TEXT(" "), FColor(255, 160, 220), 24.0f, false);
	A->Light(Screen + FVector(0, 500.0f, 0), FLinearColor(0.7f, 0.75f, 1.0f), 5000.0f, 1200.0f);

	// The square: a gold mat on a low riser, with a pink edge, and its sign on the front.
	A->Block(O + SquareMid + FVector(0, 0, 8.0f), FVector(SquareHalf * 2.0f + 40.0f, SquareHalf * 2.0f + 40.0f, 16.0f), Pink * 0.8f);
	A->Block(O + SquareMid + FVector(0, 0, 17.0f), FVector(SquareHalf * 2.0f, SquareHalf * 2.0f, 2.0f), Gold * 0.9f, 0.0f, false);
	SquareSign = A->Sign(O + SquareMid + FVector(0, SquareHalf + 24.0f, 45.0f), 90.0f, TEXT("STAND HERE, THEN TAB > OPEN BOXES"), FColor(255, 230, 170), 16.0f, false);
	A->Light(O + SquareMid + FVector(0, 200.0f, 600.0f), Gold, 6000.0f, 900.0f);

	// The seats: three rows of benches, each a step higher, facing the screen.
	for (int32 Row = 0; Row < 3; ++Row)
	{
		const float Y = -600.0f + Row * 260.0f;
		const float Lift = Row * 30.0f;
		A->Block(O + FVector(ScreenX, Y, 25.0f + Lift * 0.5f), FVector(1300.0f, 110.0f, 50.0f + Lift), Plum);           // the seat
		A->Block(O + FVector(ScreenX, Y + 70.0f, 70.0f + Lift), FVector(1300.0f, 20.0f, 90.0f), Plum * 0.7f);           // its back
		A->Block(O + FVector(ScreenX, Y - 54.0f, 50.0f + Lift + 1.0f), FVector(1300.0f, 4.0f, 4.0f), Pink * 1.5f, 0.0f, false); // a neon lip
	}
	SerialShown = ShowSerial; // whatever was on before this machine arrived is old news
	UE_LOG(LogTemp, Log, TEXT("[DCC Unboxing] stage built at %s"), *Origin.ToCompactString());
}

bool ADCCUnboxingStage::OnSquare(const AActor* Who) const
{
	if (!Who || !bBuilt)
	{
		return false;
	}
	const FVector L = Who->GetActorLocation() - Origin - SquareMid;
	return FMath::Abs(L.X) <= SquareHalf + 30.0f && FMath::Abs(L.Y) <= SquareHalf + 30.0f && L.Z < 300.0f;
}

int32 ADCCUnboxingStage::CountWatchers(const ADCCCharacterBase* Opener) const
{
	int32 Count = 0;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		const ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		if (!Crawler || Crawler == Opener || !Crawler->IsAlive())
		{
			continue;
		}
		const FVector L = Crawler->GetActorLocation() - Origin;
		if (L.X > ScreenX - 1400.0f && L.X < ScreenX + 1400.0f && L.Y > SouthWallY && L.Y < 400.0f && L.Z < 500.0f)
		{
			++Count;
		}
	}
	return Count;
}

void ADCCUnboxingStage::OnBoxesOpened(ADCCCharacterBase* Opener, const FDCCLootBoxReveal& Reveal, bool bOpenedAll)
{
	UWorld* World = Opener ? Opener->GetWorld() : nullptr;
	if (!World || Reveal.BoxCount <= 0)
	{
		return;
	}
	ADCCUnboxingStage* Stage = nullptr;
	for (TActorIterator<ADCCUnboxingStage> It(World); It; ++It)
	{
		Stage = *It;
		break;
	}
	if (!Stage || !Stage->HasAuthority() || !Stage->OnSquare(Opener))
	{
		return;
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Unboxing] %s opened %d boxes on the square (%d things, all %d)"), *GetNameSafe(Opener), Reveal.BoxCount, Reveal.Entries.Num(), bOpenedAll ? 1 : 0);
	const APlayerState* PS = Opener->GetPlayerState();
	Stage->ShowWho = PS ? PS->GetPlayerName() : Opener->GetName();
	Stage->ShowReveal = Reveal;
	if (Stage->ShowReveal.Entries.Num() > 40)
	{
		Stage->ShowReveal.Entries.SetNum(40); // the screen shows the last few anyway
	}
	Stage->ShowWatchers = Stage->CountWatchers(Opener);
	++Stage->ShowSerial;
	Stage->ForceNetUpdate();
	if (Stage->GetNetMode() != NM_DedicatedServer)
	{
		Stage->RevealClock = 0.0f; // the host's own screen starts too (ClientTickScreen sees the serial change)
	}
	ADCCGameState::Log(Stage, EDCCLogCategory::Announcement, FText::FromString(FString::Printf(TEXT("%s is unboxing on the big screen: %d %s, %d watching."),
		*Stage->ShowWho, Reveal.BoxCount, Reveal.BoxCount == 1 ? TEXT("box") : TEXT("boxes"), Stage->ShowWatchers)));
	if (bOpenedAll && Stage->ShowWatchers >= WatchersForAchievement && Opener->Achievements)
	{
		Opener->Achievements->Grant(FName(TEXT("LiveUnboxing")));
	}
}

void ADCCUnboxingStage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bBuilt)
	{
		ADCCArcadeLobby* Lobby = FindLobby();
		if (!Lobby || !Lobby->HasActorBegunPlay())
		{
			return;
		}
		Build(Lobby);
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		ClientTickScreen(DeltaSeconds);
	}
}

void ADCCUnboxingStage::ClientTickScreen(float DeltaSeconds)
{
	auto Set = [](TWeakObjectPtr<ATextRenderActor>& Text, const FString& Line, const FColor& Colour)
	{
		if (ATextRenderActor* T = Text.Get())
		{
			T->GetTextRender()->SetText(FText::FromString(Line.IsEmpty() ? FString(TEXT(" ")) : Line));
			T->GetTextRender()->SetTextRenderColor(Colour);
		}
	};
	// The square's sign, for whoever is looking (2026-12-07, Zoe: "that wording never seems to update even when you have
	// lootboxes"): how many boxes you have, and whether you are standing in the right place.
	SquareSignClock -= DeltaSeconds;
	if (SquareSignClock <= 0.0f)
	{
		SquareSignClock = 0.5f;
		const APlayerController* LocalPC = GetWorld()->GetFirstPlayerController();
		const ADCCCharacterBase* Mine = LocalPC ? Cast<ADCCCharacterBase>(LocalPC->GetPawn()) : nullptr;
		int32 Boxes = 0;
		if (Mine && Mine->Inventory)
		{
			for (int32 t = 1; t <= 6; ++t)
			{
				Boxes += Mine->Inventory->GetLootBoxCount(EDCCLootBoxTier(t));
			}
		}
		const FString Plural = Boxes == 1 ? TEXT("BOX") : TEXT("BOXES");
		// About as long as the old line: the sign is only as wide as the mat.
		// There is no O key for opening (Zoe: "pressing O didn't seem to let you open lootboxes"): it is the OPEN BOXES
		// button on Tab's INVENTORY page.
		const FString Line = Boxes <= 0 ? FString(TEXT("NO BOXES YET. OPEN THEM HERE LATER"))
			: OnSquare(Mine) ? FString::Printf(TEXT("%d %s! TAB > INVENTORY > OPEN BOXES"), Boxes, *Plural)
			: FString::Printf(TEXT("YOU HAVE %d %s: STAND HERE, THEN TAB"), Boxes, *Plural);
		if (ATextRenderActor* T = SquareSign.Get())
		{
			if (!T->GetTextRender()->Text.ToString().Equals(Line))
			{
				T->GetTextRender()->SetText(FText::FromString(Line));
				T->GetTextRender()->SetTextRenderColor(Boxes > 0 ? FColor(255, 214, 120) : FColor(200, 190, 170));
			}
		}
	}
	if (SerialShown != ShowSerial)
	{
		SerialShown = ShowSerial;
		RevealClock = 0.0f;
		LinesShown = 0;
		IdleClock = 0.0f;
		const FLinearColor TierColour = DCCItemToast::RarityColour(ShowReveal.Tier);
		Set(TitleText, FString::Printf(TEXT("%s OPENS %d %s"), *ShowWho.ToUpper(), ShowReveal.BoxCount, ShowReveal.BoxCount == 1 ? TEXT("BOX") : TEXT("BOXES")),
			(TierColour * 0.7f + FLinearColor::White * 0.3f).ToFColor(true));
		for (TWeakObjectPtr<ATextRenderActor>& Line : LineTexts)
		{
			Set(Line, FString(), FColor::White);
		}
		Set(FooterText, ShowWatchers > 0 ? FString::Printf(TEXT("%d WATCHING"), ShowWatchers) : FString(TEXT("NOBODY WATCHING. TELL YOUR FRIENDS.")),
			FColor(255, 160, 220));
	}
	if (ShowSerial == 0)
	{
		return;
	}
	RevealClock += DeltaSeconds;
	const int32 Want = FMath::Min(ShowReveal.Entries.Num(), FMath::FloorToInt32(RevealClock / LineEvery));
	if (Want <= LinesShown)
	{
		return;
	}
	LinesShown = Want;
	// The newest MaxLines things, newest at the bottom.
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const ADCCCharacterBase* Me = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
	const int32 First = FMath::Max(0, LinesShown - MaxLines);
	EDCCLootBoxTier NewestRarity = EDCCLootBoxTier::None;
	for (int32 i = 0; i < MaxLines; ++i)
	{
		const int32 Index = First + i;
		if (!ShowReveal.Entries.IsValidIndex(Index) || Index >= LinesShown)
		{
			Set(LineTexts[i], FString(), FColor::White);
			continue;
		}
		const FDCCLootRevealEntry& E = ShowReveal.Entries[Index];
		FString Text;
		FLinearColor Colour(0.92f, 0.92f, 0.95f);
		FDCCEquipmentDef Def;
		if (E.Kind == EDCCLootRevealKind::Gold)
		{
			Text = FString::Printf(TEXT("%d GOLD"), E.Amount);
			Colour = FLinearColor(1.0f, 0.82f, 0.3f);
		}
		else if (!E.ItemId.IsNone() && Me && Me->Equipment && Me->Equipment->FindItem(E.ItemId, Def))
		{
			Text = FString::Printf(TEXT("%s  (%s)"), *(Def.DisplayName.IsEmpty() ? E.ItemId.ToString() : Def.DisplayName.ToString()), *DCCItemToast::RarityName(Def.Rarity));
			Colour = DCCItemToast::RarityColour(Def.Rarity);
			if (Index == LinesShown - 1)
			{
				NewestRarity = Def.Rarity;
			}
		}
		else
		{
			Text = E.Name.IsEmpty() ? E.ItemId.ToString() : E.Name.ToString();
		}
		Set(LineTexts[i], Text.Left(46), Colour.ToFColor(true));
	}
	const FVector At = Origin + FVector(ScreenX, SouthWallY + 300.0f, 300.0f);
	DCCSynth::PlayPcm(GetWorld(), DingPcm(), 22050, &At, 0.7f, 1.0f + 0.12f * float(uint8(NewestRarity)), DCCSynth::Falloff(1200.0f, 5000.0f));
}

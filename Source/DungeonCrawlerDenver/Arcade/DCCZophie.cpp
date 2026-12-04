#include "Arcade/DCCZophie.h"

#include "Arcade/DCCBossPanel.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Items/DCCCarryComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Arcade/DCCPets.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCEnemyCharacter_Cave.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Items/DCCInventoryComponent.h"
#include "Items/DCCLootBoxTypes.h"
#include "Net/UnrealNetwork.h"
#include "Session/DCCProfile.h"
#include "Stats/DCCStatsComponent.h"

namespace
{
	const FLinearColor Lavender(0.6f, 0.45f, 0.85f);
	const FLinearColor Pink(1.0f, 0.45f, 0.75f);
	const FLinearColor Web(0.85f, 0.85f, 0.9f);
	constexpr float R = 2200.0f;  // half the room
	constexpr float H = 1300.0f;  // ceiling
	FVector ZophieHome() { return FVector(0.0f, 900.0f, 0.0f); }

	void TellAll(ADCCArcadeArena* Arena, const FString& Line)
	{
		for (TActorIterator<ADCCCharacterBase> It(Arena->GetWorld()); It; ++It)
		{
			if (It->IsPlayerControlled() && It->Wallet)
			{
				It->Wallet->Tell(Line);
			}
		}
	}
}

void ADCCZophieLair::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCZophieLair, Zophie);
	DOREPLIFETIME(ADCCZophieLair, Litter);
	DOREPLIFETIME(ADCCZophieLair, Fed);
	DOREPLIFETIME(ADCCZophieLair, FishNeeded);
	DOREPLIFETIME(ADCCZophieLair, Result);
}

ADCCArcadeArena::FSky ADCCZophieLair::GetSky() const
{
	FSky Sky;
	Sky.SunPitch = -70.0f;
	Sky.SunIntensity = 0.6f;
	Sky.SunColour = FLinearColor(0.8f, 0.6f, 1.0f);
	Sky.SkyIntensity = 0.15f;
	Sky.FogColour = FLinearColor(0.18f, 0.1f, 0.25f);
	Sky.FogDensity = 0.02f;
	return Sky;
}

void ADCCZophieLair::GetStartTransforms(TArray<FTransform>& Out) const
{
	for (int32 i = 0; i < 8; ++i)
	{
		Out.Add(FTransform(FRotator(0.0f, 90.0f, 0.0f), GetActorLocation() + FVector((i - 3.5f) * 220.0f, -R + 500.0f, 120.0f)));
	}
}

void ADCCZophieLair::BuildLocal()
{
	const FVector O = GetActorLocation();
	const FLinearColor Stone(0.07f, 0.05f, 0.09f), Dark(0.03f, 0.02f, 0.04f);
	// Floor, ceiling and four walls: a cellar that was never on the map.
	// A soft green moss floor (Zoe, 2026-12-03): tiles of slightly different greens, so it reads as growth rather than paint.
	// Plain colours on purpose: the packs' moss materials came out brown, and colours need nothing cooked. Fixed seed, so
	// every machine grows the same moss.
	const FLinearColor Moss(0.11f, 0.3f, 0.08f);
	{
		FRandomStream Growth(1203);
		constexpr int32 Tiles = 11;
		const float Tile = R * 2.0f / Tiles;
		for (int32 TX = 0; TX < Tiles; ++TX)
		{
			for (int32 TY = 0; TY < Tiles; ++TY)
			{
				const float Shade = Growth.FRandRange(0.8f, 1.15f), Yellow = Growth.FRandRange(-0.03f, 0.04f);
				const FLinearColor C(Moss.R * Shade + Yellow, Moss.G * Shade, Moss.B * Shade);
				Block(O + FVector(-R + (TX + 0.5f) * Tile, -R + (TY + 0.5f) * Tile, -20.0f), FVector(Tile, Tile, 40.0f), C);
			}
		}
	}
	Block(O + FVector(0, 0, H + 20), FVector(R * 2, R * 2, 40), Dark);
	Block(O + FVector(0, R + 20, H * 0.5f), FVector(R * 2 + 80, 40, H), Stone);
	Block(O + FVector(0, -R - 20, H * 0.5f), FVector(R * 2 + 80, 40, H), Stone);
	Block(O + FVector(R + 20, 0, H * 0.5f), FVector(40, R * 2, H), Stone);
	Block(O + FVector(-R - 20, 0, H * 0.5f), FVector(40, R * 2, H), Stone);
	// Her bed: thicker, brighter moss in soft mounds where she sleeps, and darker damp patches around the room.
	const FLinearColor MossBright(0.16f, 0.4f, 0.1f), MossDeep(0.06f, 0.18f, 0.05f);
	for (int32 Ring = 0; Ring < 3; ++Ring)
	{
		const float Size = 1500.0f - Ring * 420.0f;
		Shape(TEXT("Sphere"), O + ZophieHome(), FVector(Size, Size, 30.0f + Ring * 12.0f),
			FMath::Lerp(Moss, MossBright, 0.45f + Ring * 0.25f), FRotator(0, Ring * 25.0f, 0), false);
	}
	const FVector2D Patches[] = { { -1500, -1400 }, { 1300, -1500 }, { -1800, 700 }, { 1750, 900 }, { 200, -1800 }, { -700, -300 }, { 600, 200 } };
	for (int32 i = 0; i < UE_ARRAY_COUNT(Patches); ++i)
	{
		const float Size = 380.0f + (i % 3) * 140.0f;
		Shape(TEXT("Sphere"), O + FVector(Patches[i].X, Patches[i].Y, -4.0f), FVector(Size, Size * 0.8f, 16.0f),
			i % 2 ? MossDeep : MossBright * 0.8f, FRotator(0, i * 37.0f, 0), false);
	}
	// Webs: long white strands corner to corner across the ceiling, and sheets in the corners.
	for (int32 k = 0; k < 10; ++k)
	{
		const float Yaw = k * 18.0f;
		Shape(TEXT("Cube"), O + FVector(0, 0, H - 60.0f - (k % 3) * 40.0f), FVector(R * 2.6f, 4.0f, 4.0f), Web * 0.8f, FRotator(0, Yaw, 0), false);
	}
	for (int32 Corner = 0; Corner < 4; ++Corner)
	{
		const FVector C(Corner & 1 ? R - 150.0f : -R + 150.0f, Corner & 2 ? R - 150.0f : -R + 150.0f, H - 250.0f);
		for (int32 k = 0; k < 6; ++k)
		{
			Shape(TEXT("Cube"), O + C, FVector(700.0f - k * 60.0f, 3.0f, 3.0f), Web, FRotator(k * 14.0f - 35.0f, Corner * 90.0f + 45.0f, 0), false);
		}
	}
	// Silk cocoons hanging from the webs: whoever found this room first.
	const FVector2D Cocoons[] = { { -1500, 1300 }, { 1450, 1500 }, { -1700, -200 }, { 1700, 200 }, { -600, 1900 }, { 900, 1850 } };
	for (int32 i = 0; i < UE_ARRAY_COUNT(Cocoons); ++i)
	{
		const FVector At = O + FVector(Cocoons[i].X, Cocoons[i].Y, H - 380.0f - (i % 3) * 90.0f);
		Shape(TEXT("Sphere"), At, FVector(0.8f, 0.8f, 1.9f) * 100.0f, Web * 0.9f, FRotator(0, i * 40.0f, 6.0f), false);
		Shape(TEXT("Cube"), At + FVector(0, 0, 200.0f + (i % 3) * 45.0f), FVector(3, 3, 300.0f), Web, FRotator::ZeroRotator, false);
	}
	// Yarn balls the size of boulders, and two scratching posts. Solid, so they are cover from the hairball's line of sight.
	const FVector2D Yarn[] = { { -1100, 200 }, { 1150, 350 }, { -400, -900 }, { 700, -1100 } };
	for (int32 i = 0; i < UE_ARRAY_COUNT(Yarn); ++i)
	{
		const FLinearColor C = i % 2 ? Pink : FLinearColor(0.4f, 0.8f, 0.95f);
		Shape(TEXT("Sphere"), O + FVector(Yarn[i].X, Yarn[i].Y, 150.0f), FVector(300, 300, 300), C, FRotator(0, i * 30.0f, 0), true);
		Shape(TEXT("Cylinder"), O + FVector(Yarn[i].X + 160.0f, Yarn[i].Y - 120.0f, 8.0f), FVector(400, 6, 6), C, FRotator(90, i * 50.0f, 0), false);
	}
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		const FVector Post = O + FVector(Side * 1700.0f, -1300.0f, 0.0f);
		Shape(TEXT("Cylinder"), Post + FVector(0, 0, 350), FVector(120, 120, 700), FLinearColor(0.5f, 0.38f, 0.22f), FRotator::ZeroRotator, true);
		Block(Post + FVector(0, 0, 20), FVector(320, 320, 40), Lavender * 0.4f);
		Block(Post + FVector(0, 0, 710), FVector(260, 260, 30), Lavender * 0.4f);
	}
	// Her food bowl, with her name on it, against the back wall.
	Shape(TEXT("Cylinder"), O + FVector(0, R - 350.0f, 60.0f), FVector(600, 600, 120), Pink * 0.8f, FRotator::ZeroRotator, true);
	Shape(TEXT("Cylinder"), O + FVector(0, R - 350.0f, 122.0f), FVector(500, 500, 6), FLinearColor(0.35f, 0.2f, 0.1f), FRotator::ZeroRotator, false);
	Sign(O + FVector(0, R - 655.0f, 70.0f), -90.0f, TEXT("ZOPHIE"), FColor(255, 160, 220), 40.0f, false);
	// The signs.
	Sign(O + FVector(0, R - 40.0f, 900.0f), -90.0f, TEXT("ZOPHIE'S LAIR"), FColor(255, 150, 225), 90.0f);
	Sign(O + FVector(0, R - 40.0f, 800.0f), -90.0f, TEXT("You were not supposed to find this. She has been waiting anyway."), FColor(220, 200, 240), 24.0f);
	Sign(O + FVector(0, -R + 40.0f, 600.0f), 90.0f, TEXT("FLOOR 2   -   SECTOR [REDACTED]"), FColor(200, 190, 220), 26.0f);
	Sign(O + FVector(0, -R + 40.0f, 540.0f), 90.0f, TEXT("Hidden boss. She is not angry, she is HUNGRY. Feed her and she lets you keep one of her kittens."), FColor(255, 220, 150), 20.0f);
	// The fish barrels by the door: E takes a fish.
	for (int32 i = 0; i < BarrelCount; ++i)
	{
		const FVector B = BarrelAt(i);
		Shape(TEXT("Cylinder"), B + FVector(0, 0, 60), FVector(150, 150, 120), FLinearColor(0.42f, 0.27f, 0.13f), FRotator::ZeroRotator, true);
		Shape(TEXT("Cylinder"), B + FVector(0, 0, 30), FVector(156, 156, 10), FLinearColor(0.2f, 0.2f, 0.22f), FRotator::ZeroRotator, false);
		Shape(TEXT("Cylinder"), B + FVector(0, 0, 95), FVector(156, 156, 10), FLinearColor(0.2f, 0.2f, 0.22f), FRotator::ZeroRotator, false);
		Shape(TEXT("Cylinder"), B + FVector(0, 0, 121), FVector(130, 130, 4), FLinearColor(0.15f, 0.35f, 0.55f), FRotator::ZeroRotator, false);
		for (int32 k = 0; k < 4; ++k)
		{
			// Fish heaped on top, tails out.
			const FRotator Rot(0.0f, k * 95.0f + i * 30.0f, 8.0f);
			const FVector At = B + FVector(0, 0, 130.0f + (k % 2) * 8.0f) + Rot.Vector() * 15.0f;
			Shape(TEXT("Sphere"), At, FVector(50, 20, 26), FLinearColor(0.6f, 0.7f, 0.8f), Rot, false);
			Shape(TEXT("Cone"), At - Rot.Vector() * 34.0f, FVector(26, 6, 20), FLinearColor(0.42f, 0.52f, 0.72f), Rot + FRotator(-90.0f, 0.0f, 0.0f), false);
		}
		Sign(B + FVector(0, 120, 230), 90.0f, TEXT("FISH  -  press E"), FColor(170, 220, 255), 24.0f);
		Light(B + FVector(0, 0, 260), FLinearColor(0.5f, 0.75f, 1.0f), 2500.0f, 450.0f);
	}
	// Light: low, pink and violet, with a cold green over the bowl like her eyes.
	Light(O + ZophieHome() + FVector(0, 0, 900.0f), Pink, 12000.0f, 2600.0f);
	Light(O + FVector(0, -1200.0f, 800.0f), Lavender, 9000.0f, 2200.0f);
	Light(O + FVector(0, R - 400.0f, 500.0f), FLinearColor(0.4f, 1.0f, 0.5f), 5000.0f, 1200.0f);
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		Light(O + FVector(Side * 1500.0f, 0.0f, 700.0f), Lavender, 5000.0f, 1600.0f);
	}
}

void ADCCZophieLair::ServerBegin()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	Title = TEXT("ZOPHIE'S LAIR");
	StatusLines = { TEXT("She is not angry. She is HUNGRY."), TEXT("Grab a fish from a barrel (E), then THROW it at her (the belt's Throw, then click).") };
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	if (ADCCEnemyCharacter_Zophie* Boss = World->SpawnActor<ADCCEnemyCharacter_Zophie>(GetActorLocation() + ZophieHome() + FVector(0, 0, 200.0f),
		FRotator(0.0f, -90.0f, 0.0f), Params))
	{
		Boss->bIsAlly = false;
		Zophie = Boss;
	}
	AddNews(TEXT("Somebody found Zophie's lair. The System would like to state that it was not hidden very well."));
	UE_LOG(LogTemp, Log, TEXT("[DCC Zophie] the lair is open"));
}

void ADCCZophieLair::DropLitter()
{
	UWorld* World = GetWorld();
	if (!World || !Zophie)
	{
		return;
	}
	++LittersDropped;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	for (int32 k = 0; k < 3; ++k)
	{
		const FVector At = Zophie->GetActorLocation() + FRotator(0.0f, k * 120.0f + LittersDropped * 40.0f, 0.0f).Vector() * 500.0f + FVector(0, 0, 250.0f);
		if (ADCCEnemyCharacter_Spiderkitten* Kitten = World->SpawnActor<ADCCEnemyCharacter_Spiderkitten>(At, FRotator::ZeroRotator, Params))
		{
			Kitten->bIsAlly = false;
			Kitten->bPeaceful = true;
			if (Kitten->Stats)
			{
				Kitten->Stats->SetInvulnerable(true);
			}
			Litter.Add(Kitten);
		}
	}
	TellAll(this, LittersDropped == 1 ? TEXT("Zophie: \"Kids! Dinner!\" A litter of spiderkittens drops from the webs. They want fish too.")
		: TEXT("Zophie calls the rest of the litter. They are hungry and they are adorable. Fish for them counts."));
	UE_LOG(LogTemp, Log, TEXT("[DCC Zophie] litter %d"), LittersDropped);
}


void ADCCZophieLair::ServerTick(float DeltaSeconds)
{
	if (!Zophie || !Zophie->Stats)
	{
		return;
	}
	Litter.RemoveAll([](const TObjectPtr<ADCCCharacterBase>& K) { return !K || !K->IsAlive(); });
	if (Result != 0)
	{
		return;
	}
	// How much fish fills her: more for a bigger party, never less than she has already eaten.
	int32 Players = 0;
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
	{
		Players += It->IsPlayerControlled() ? 1 : 0;
	}
	FishNeeded = FMath::Max(Fed + 1, 10 + 4 * FMath::Max(0, Players - 1));
	// Her bar is her hunger. Nothing else can move it (she is invulnerable); the lair writes it straight from the fish.
	const float Full = float(Fed) / float(FishNeeded);
	Zophie->Stats->CurrentHitPoints = FMath::Max(1, FMath::RoundToInt(Zophie->Stats->MaxHitPoints * (1.0f - Full)));
	if (ADCCEnemyCharacter_Zophie* Cat = Cast<ADCCEnemyCharacter_Zophie>(Zophie))
	{
		Cat->Friendliness = Full;
	}
	if ((LittersDropped == 0 && Full >= 0.34f) || (LittersDropped == 1 && Full >= 0.67f))
	{
		DropLitter();
	}
}

bool ADCCZophieLair::IsHungryKitty(const ADCCCharacterBase* Who) const
{
	return Who && (Who == Zophie || Litter.Contains(Who));
}

FVector ADCCZophieLair::BarrelAt(int32 Index) const
{
	static const FVector Spots[BarrelCount] = { FVector(-1150.0f, -1450.0f, 0.0f), FVector(1150.0f, -1450.0f, 0.0f), FVector(0.0f, -2000.0f, 0.0f) };
	return GetActorLocation() + Spots[FMath::Clamp(Index, 0, BarrelCount - 1)];
}

bool ADCCZophieLair::CanUse(const ADCCCharacterBase* Who) const
{
	if (!Who || Result != 0)
	{
		return false;
	}
	for (int32 i = 0; i < BarrelCount; ++i)
	{
		if (FVector::Dist2D(Who->GetActorLocation(), BarrelAt(i)) < BarrelReach)
		{
			return true;
		}
	}
	return false;
}

void ADCCZophieLair::Use(ADCCCharacterBase* Who)
{
	UWorld* World = GetWorld();
	if (!World || !Who || !CanUse(Who) || !Who->Carry || Who->Carry->IsCarrying())
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ADCCPickup_Fish* Fish = World->SpawnActor<ADCCPickup_Fish>(Who->GetActorLocation() + Who->GetActorForwardVector() * 60.0f + FVector(0, 0, 40),
		Who->GetActorRotation(), Params))
	{
		Who->Carry->DoPickup(Fish);
		if (Fed == 0 && Who->Wallet)
		{
			Who->Wallet->Tell(TEXT("A fish. Throw it at her: the belt's Throw, then click on Zophie."));
		}
	}
}

void ADCCZophieLair::Feed(ADCCCharacterBase* Kitty, ADCCCharacterBase* Feeder)
{
	if (Result != 0 || !IsHungryKitty(Kitty))
	{
		return;
	}
	++Fed;
	const bool bMum = Kitty == Zophie;
	UE_LOG(LogTemp, Log, TEXT("[DCC Zophie] %s fed %s (%d of %d)"), Feeder ? *Feeder->GetName() : TEXT("someone"),
		bMum ? TEXT("Zophie") : TEXT("a kitten"), Fed, FishNeeded);
	if (Feeder && Feeder->Wallet)
	{
		Feeder->Wallet->Tell(bMum ? TEXT("Nom. Zophie eats it in one bite.") : TEXT("A spiderkitten catches it and runs off with it. That counts."));
	}
	const int32 Quarter = FMath::Max(1, FishNeeded / 4);
	if (Fed == Quarter)
	{
		TellAll(this, TEXT("Zophie stops hissing. She is watching the fish."));
	}
	else if (Fed == Quarter * 2)
	{
		TellAll(this, TEXT("Zophie sits down and wraps her tail around her legs. She is waiting for the next one."));
	}
	else if (Fed == Quarter * 3)
	{
		TellAll(this, TEXT("Zophie is PURRING. The webs are shaking. She comes closer."));
	}
	if (Fed >= FishNeeded)
	{
		Win();
	}
}

void ADCCZophieLair::Win()
{
	Result = 1;
	if (Zophie && Zophie->Stats)
	{
		Zophie->Stats->CurrentHitPoints = 1;
	}
	if (ADCCEnemyCharacter_Zophie* Cat = Cast<ADCCEnemyCharacter_Zophie>(Zophie))
	{
		Cat->Friendliness = 1.0f;
	}
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
	{
		ADCCCharacterBase* Crawler = *It;
		if (!Crawler->IsPlayerControlled() || !Crawler->GetPlayerState())
		{
			continue;
		}
		const FString Key = DCCProfile::KeyFor(Crawler->GetPlayerState());
		const bool bHad = DCCPets::Has(Key, DCCPets::Zophie);
		DCCPets::Grant(Key, DCCPets::Zophie);
		DCCProfile::AddTickets(Key, TicketPrize);
		if (Crawler->Wallet)
		{
			Crawler->Wallet->Tickets = DCCProfile::GetTickets(Key);
			Crawler->Wallet->Tell(bHad
				? FString::Printf(TEXT("Zophie is full and happy again. Your kitten looks smug. +%d tickets and a Gold loot box."), TicketPrize)
				: FString::Printf(TEXT("Zophie is full. She rolls over, purrs, and nudges a kitten toward you. LIL' ZOPHIE now follows you everywhere. +%d tickets and a Gold loot box."), TicketPrize));
		}
		if (Crawler->Inventory)
		{
			Crawler->Inventory->GrantLootBox(EDCCLootBoxTier::Gold);
		}
		UE_LOG(LogTemp, Log, TEXT("[DCC Zophie] %s befriended her (pet %s)"), *Key, bHad ? TEXT("already had") : TEXT("granted"));
	}
	AddNews(TEXT("ZOPHIE HAS BEEN BEFRIENDED. With fish. The System had a whole fight planned."));
	StatusLines = { TEXT("Zophie is full and napping. Back to the Safe Room in 30 seconds.") };
	ReturnToLobbyIn(30.0f);
}

bool ADCCZophieLair::GetBossPanel(const AActor* Viewer, FDCCBossPanel& Out) const
{
	if (!Zophie)
	{
		return false;
	}
	Out.bActive = true;
	Out.Kicker = TEXT("HIDDEN BOSS");
	Out.Name = TEXT("ZOPHIE");
	Out.Title = Result == 0 ? FString::Printf(TEXT("HUNGRY. Fed %d of %d fish. Throw them at her."), Fed, FishNeeded) : FString(TEXT("Full."));
	Out.Accent = Pink;
	Out.Boss = Zophie;
	Out.Level = Zophie->Stats ? Zophie->Stats->Level : 0;
	Out.Marks = { 0.33f, 0.66f };
	Out.Result = Result;
	Out.WonLine = TEXT("ZOPHIE IS YOUR FRIEND");
	Out.WonTitle = TEXT("A kitten follows you home.");
	Out.WonKicker = TEXT("HIDDEN BOSS BEFRIENDED");
	if (Litter.Num() > 0)
	{
		Out.AddsLabel = TEXT("SPIDERKITTENS (also hungry)");
		for (const TObjectPtr<ADCCCharacterBase>& Kitten : Litter)
		{
			FDCCBossAdd Add;
			Add.Body = Kitten.Get();
			Out.Adds.Add(Add);
		}
	}
	return true;
}

// ---- The fish -------------------------------------------------------------------------------------------------------

ADCCPickup_Fish::ADCCPickup_Fish()
{
	PrimaryActorTick.bCanEverTick = true;
	DisplayName = NSLOCTEXT("DCC", "FishName", "Fish");
	MassKilograms = 1.0f;
	ImpactDamageDie = 1;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (Mesh && SphereMesh.Succeeded())
	{
		Mesh->SetStaticMesh(SphereMesh.Object);
		Mesh->SetRelativeScale3D(FVector(0.5f, 0.2f, 0.28f));
	}
	auto Part = [this](const TCHAR* Name, UStaticMesh* Shape, const FVector& Local, const FRotator& Rot, const FVector& WorldScale)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Mesh);
		C->SetStaticMesh(Shape);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetUsingAbsoluteScale(true);
		C->SetRelativeLocationAndRotation(Local, Rot);
		C->SetRelativeScale3D(WorldScale);
		return C;
	};
	// Parts sit in the body's scaled space (X x0.5, Y x0.2, Z x0.28), so these offsets are about 35, 8 and 5 cm.
	Tail = Part(TEXT("Tail"), ConeMesh.Object, FVector(-70.0f, 0.0f, 0.0f), FRotator(-90.0f, 0.0f, 0.0f), FVector(0.28f, 0.06f, 0.22f));
	EyeL = Part(TEXT("EyeL"), SphereMesh.Object, FVector(34.0f, 42.0f, 18.0f), FRotator::ZeroRotator, FVector(0.05f));
	EyeR = Part(TEXT("EyeR"), SphereMesh.Object, FVector(34.0f, -42.0f, 18.0f), FRotator::ZeroRotator, FVector(0.05f));
}

void ADCCPickup_Fish::BeginPlay()
{
	Super::BeginPlay();
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	auto Colour = [this, Base](UStaticMeshComponent* C, const FLinearColor& Tint)
	{
		if (C && Base)
		{
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, this);
			Mid->SetVectorParameterValue(TEXT("Color"), Tint);
			C->SetMaterial(0, Mid);
		}
	};
	Colour(Mesh, FLinearColor(0.62f, 0.72f, 0.82f));
	Colour(Tail, FLinearColor(0.38f, 0.5f, 0.75f));
	Colour(EyeL, FLinearColor(0.02f, 0.02f, 0.02f));
	Colour(EyeR, FLinearColor(0.02f, 0.02f, 0.02f));
}

bool ADCCPickup_Fish::TryFeed(ADCCCharacterBase* Kitty)
{
	if (bEaten || !Kitty)
	{
		return false;
	}
	for (TActorIterator<ADCCZophieLair> It(GetWorld()); It; ++It)
	{
		if (It->IsHungryKitty(Kitty) && It->Result == 0)
		{
			bEaten = true;
			It->Feed(Kitty, Holder.Get());
			Destroy();
			return true;
		}
	}
	return false;
}

bool ADCCPickup_Fish::HandleThrownHit(ADCCCharacterBase* Victim, ADCCCharacterBase* Thrower)
{
	if (Thrower)
	{
		Holder = Thrower;
	}
	TryFeed(Victim);
	return true; // a fish never hurts anyone
}

void ADCCPickup_Fish::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* World = GetWorld();
	if (!HasAuthority() || !World || bEaten)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	if (bIsHeld)
	{
		Holder = Cast<ADCCCharacterBase>(GetAttachParentActor());
		LetGoAt = -1.0;
		return;
	}
	if (LetGoAt < 0.0)
	{
		LetGoAt = Now;
	}
	// Close is good enough: a fish that lands by her face (or a kitten's) is eaten, so a near miss still counts.
	if (Now - LetGoAt < 4.0)
	{
		for (TActorIterator<ADCCZophieLair> It(World); It; ++It)
		{
			TArray<ADCCCharacterBase*> Kitties;
			Kitties.Add(It->Zophie.Get());
			for (const TObjectPtr<ADCCCharacterBase>& K : It->Litter)
			{
				Kitties.Add(K.Get());
			}
			for (ADCCCharacterBase* Kitty : Kitties)
			{
				if (Kitty && FVector::Dist(GetActorLocation(), Kitty->GetActorLocation())
					< Kitty->GetCapsuleComponent()->GetScaledCapsuleRadius() + Kitty->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 0.5f + 90.0f
					&& TryFeed(Kitty))
				{
					return;
				}
			}
		}
	}
	if (Now - LetGoAt > 15.0)
	{
		Destroy(); // nobody wanted it
	}
}

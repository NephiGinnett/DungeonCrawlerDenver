// THE HIDDEN BOSS (2026-12-07). Zoe's fix list, #8: "a gate that leads into the old boss chamber we aren't using anymore. Make
// that boss only spawn after a player enters the area so it doesn't interfere with the game. It'll just be a fun easter egg",
// then, on where: "hidden in any part of the far mountains. Not the main Fort Tiner mountain but the far boundary mountain. I
// just wanted it hidden but findable if they explored", and on who: "the original version of the resinator that you had made,
// before he had his new models. He was like a handsome golem."
//
// So: the Red Rock Resinator as first cast, the PILOT, in his original body (engine shapes, hard hat, head lamp, platinum on his
// back; ADCCEnemyCharacter_PilotResinator). The System recast him for the season and dumped the pilot's set out here: a rocky
// outcrop at the foot of the west range, straight behind the peak from Fort Tiner (so nobody sees it from the town or the
// trail), with a cave mouth facing the meadow, a short tunnel, and the old set inside (a pool of set resin, studio benches,
// two set lights). A faint warm glow in the tunnel is the only hint.
//
// Nothing here runs until a crawler walks 7 m into the tunnel: then he wakes (TickGrotto), Hiss notices, and the boss panel
// comes up for whoever is inside. He fights as a golem (slow, a heavy swing, thrown rock) and hums the way he used to: a
// warning, then a ring that hurts whoever stands in it, which breaks if he is hit hard enough during it. Beat him: everyone
// standing gets 500 gold and a Gold loot box, and Scott gets his Lava skin (Zoe: "Unlock scott's Lava skin either by having
// scott jump into the lava after beating the boss, or by defeating the hidden boss"). Once per run.
//
// Building is local on every machine (fixed numbers and a fixed seed); the boss, his glow and the result replicate.

#include "Arcade/DCCArcadeGames.h"
#include "Arcade/DCCBossPanel.h"
#include "Arcade/DCCCosmetics.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCEnemyCharacter.h"
#include "Characters/DCCEnemyCharacter_Resinator.h"
#include "Combat/DCCGameState.h"
#include "Items/DCCInventoryComponent.h"
#include "Items/DCCLootBoxTypes.h"
#include "Stats/DCCStatsComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

namespace DCCGrotto
{
	// Local to the arena (which stands at the mountain's foot). The meadow ends at x -10500; the west range is placed at
	// x -30000 and rises away from the meadow; the river runs at x ~ -7200. The cave faces +X, toward the peak.
	constexpr float MX = -17000.0f;   // the mouth (the outcrop's east face)
	constexpr float MY = 1800.0f;
	constexpr float F = -45.0f;       // the grotto's floor (the valley's top is at -50)
	constexpr float TW = 260.0f;      // the tunnel's half width
	constexpr float TH = 480.0f;      // and its height
	constexpr float TL = 1400.0f;     // from the mouth to the chamber
	constexpr float CH = 1400.0f;     // the chamber's half size
	constexpr float RH = 1500.0f;     // and its height (he is 10 m with his hat)
	constexpr float WT = 300.0f;      // wall thickness
	constexpr float CX = MX - TL - CH; // the chamber's centre
	constexpr float WakeX = MX - 700.0f; // 7 m in, he wakes
	constexpr int32 GoldPrize = 500;
	// His hum, as the Center's used to be: a quiet spell, a warning, the hum. Hit him for BreakFraction of his health during it
	// and it cracks.
	constexpr double HumQuiet = 16.0, HumWarn = 2.5, HumLength = 6.0;
	constexpr float HumHurt = 0.03f; // of a crawler's max health, every half second inside the ring

	const TCHAR* CliffMat = TEXT("/Game/Legendary_Forge/Materials/Mi_rock_cliff_02");
	const TCHAR* GroundMat = TEXT("/Game/Legendary_Forge/Materials/MI_ground");
	const TCHAR* BigRocks[] = { TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockBig_001.SM_RockBig_001"),
		TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockBig_003.SM_RockBig_003"), TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockBig_004.SM_RockBig_004"),
		TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_Crag_003.SM_Crag_003"), TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_Crag_001.SM_Crag_001") };
	const TCHAR* MidRocks[] = { TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockMid_001.SM_RockMid_001"),
		TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockMid_003.SM_RockMid_003"), TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockMid_004.SM_RockMid_004") };
	const TCHAR* Stalactites[] = { TEXT("/Game/Cave_Camp/Meshes/Rocks/SM_stalactic_01.SM_stalactic_01"),
		TEXT("/Game/Cave_Camp/Meshes/Rocks/SM_stalactic_03.SM_stalactic_03"), TEXT("/Game/Cave_Camp/Meshes/Rocks/SM_stalactic_05.SM_stalactic_05") };
}

bool ADCCArcadeClimb::InGrotto(const AActor* Who) const
{
	using namespace DCCGrotto;
	if (!Who)
	{
		return false;
	}
	const FVector L = Who->GetActorLocation() - GetActorLocation();
	return L.X < MX - 200.0f && L.X > CX - CH - WT && FMath::Abs(L.Y - MY) < CH + WT && L.Z < F + RH + 200.0f && L.Z > F - 400.0f;
}

void ADCCArcadeClimb::BuildGrotto()
{
	using namespace DCCGrotto;
	const FVector O = GetActorLocation();
	auto At = [&O](float X, float Y, float Z) { return O + FVector(X, Y, Z); };
	const FLinearColor Rock(0.3f, 0.27f, 0.24f), Stone(0.42f, 0.4f, 0.36f), Wood(0.3f, 0.18f, 0.1f);

	// Where the west range's foot actually is, for the log (SM_mountain is a leaning sheet; see BuildMountain's Range).
	if (UStaticMesh* RangeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Viking_village/Meshes/Mountains/SM_mountain.SM_mountain")))
	{
		const FVector Size = RangeMesh->GetBoundingBox().GetSize();
		const float S = 16000.0f / FMath::Max(1.0f, Size.Z);
		UE_LOG(LogTemp, Log, TEXT("[DCC Grotto] west range: %.0f x %.0f x %.0f cm, its foot at local x %.0f; the mouth is at x %.0f"),
			Size.X * S, Size.Y * S, Size.Z * S, -30000.0f + Size.X * S * 0.5f, MX);
	}

	// The floor, a hair over the valley's.
	Paint(Block(At((MX + CX - CH - WT) * 0.5f + 100.0f, MY, F - 15.0f), FVector(MX - (CX - CH - WT) + 200.0f, CH * 2 + WT * 2, 30.0f), Stone), GroundMat);

	// The rock: the chamber's four walls and roof, the tunnel's two walls and roof, and the lintel over the way in.
	const int32 Mark = LocalMark();
	const float EastX = MX - TL; // the chamber's east wall's inner face
	TiledBlock(At(CX - CH - WT * 0.5f, MY, F + RH * 0.5f), FVector(WT, CH * 2 + WT * 2, RH), Rock, CliffMat, 600.0f, true, true);
	TiledBlock(At(CX, MY + CH + WT * 0.5f, F + RH * 0.5f), FVector(CH * 2, WT, RH), Rock, CliffMat, 600.0f, true, true);
	TiledBlock(At(CX, MY - CH - WT * 0.5f, F + RH * 0.5f), FVector(CH * 2, WT, RH), Rock, CliffMat, 600.0f, true, true);
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		const float Inner = TW, Outer = CH + WT;
		TiledBlock(At(EastX + WT * 0.5f, MY + Side * (Inner + Outer) * 0.5f, F + RH * 0.5f), FVector(WT, Outer - Inner, RH), Rock, CliffMat, 600.0f, true, true);
		TiledBlock(At((EastX + WT + MX) * 0.5f, MY + Side * (TW + WT * 0.5f), F + TH * 0.5f), FVector(MX - EastX - WT, WT, TH), Rock, CliffMat, 600.0f, true, true);
	}
	TiledBlock(At(EastX + WT * 0.5f, MY, F + (TH + RH) * 0.5f), FVector(WT, TW * 2, RH - TH), Rock, CliffMat, 600.0f, true, true);
	TiledBlock(At((CX - CH - WT + EastX + WT) * 0.5f, MY, F + RH + WT * 0.5f), FVector(EastX + WT - (CX - CH - WT), CH * 2 + WT * 2, WT), Rock, CliffMat, 800.0f);
	TiledBlock(At((EastX + WT + MX) * 0.5f, MY, F + TH + WT * 0.5f), FVector(MX - EastX - WT, TW * 2 + WT * 2, WT), Rock, CliffMat, 600.0f);
	// The tunnel's shoulders: rock over the tunnel's roof up to the chamber's height, so outside it reads as one hill.
	TiledBlock(At((EastX + WT + MX) * 0.5f - 200.0f, MY, F + TH + WT + (RH - TH - WT) * 0.5f), FVector(MX - EastX - WT - 400.0f, TW * 2 + WT * 2, RH - TH - WT), Rock, CliffMat, 600.0f, false);
	CastShadowsSince(Mark);

	// The outcrop: big rocks round the box and over its roof, so from outside it is a knuckle of the range, not a building.
	// Turned in quarter turns (a little off), pushed out half their width: their collision never reaches through a wall.
	FRandomStream Rng(1987);
	auto Boulder = [&](float X, float Y, float W, float H, bool bCollide)
	{
		const float Yaw = 90.0f * Rng.RandRange(0, 3) + Rng.FRandRange(-8.0f, 8.0f);
		Prop(BigRocks[Rng.RandRange(0, UE_ARRAY_COUNT(BigRocks) - 1)], At(X, Y, F - 150.0f), Yaw, FVector(W, W, H), bCollide, true);
	};
	const float West = CX - CH - WT, North = MY + CH + WT, South = MY - CH - WT;
	for (int32 i = 0; i < 4; ++i)
	{
		const float T = (i + 0.5f) / 4.0f;
		const float W = Rng.FRandRange(1500.0f, 2000.0f);
		Boulder(West - W * 0.5f, FMath::Lerp(South, North, T), W, Rng.FRandRange(1300.0f, 1800.0f), true);
	}
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		const float Edge = Side > 0 ? North : South;
		for (int32 i = 0; i < 4; ++i)
		{
			const float W = Rng.FRandRange(1400.0f, 1900.0f);
			Boulder(FMath::Lerp(West, MX - 300.0f, (i + 0.5f) / 4.0f), Edge + Side * W * 0.5f, W, Rng.FRandRange(1100.0f, 1700.0f), true);
		}
		// Flanking the mouth, clear of the tunnel.
		const float W = 1100.0f;
		Boulder(MX + 100.0f, MY + Side * (TW + WT + W * 0.5f + 80.0f), W, Rng.FRandRange(900.0f, 1300.0f), true);
		Boulder(EastX + 200.0f, MY + Side * (TW + WT + 700.0f), 1300.0f, Rng.FRandRange(1300.0f, 1600.0f), true);
	}
	for (int32 i = 0; i < 6; ++i) // the crown
	{
		const FVector P(Rng.FRandRange(West + 400.0f, EastX), Rng.FRandRange(South + 400.0f, North - 400.0f), 0.0f);
		const float W = Rng.FRandRange(1200.0f, 1900.0f);
		Prop(BigRocks[Rng.RandRange(0, UE_ARRAY_COUNT(BigRocks) - 1)], At(P.X, P.Y, F + RH - 100.0f), Rng.FRandRange(0.0f, 360.0f), FVector(W, W, Rng.FRandRange(500.0f, 1000.0f)), false, true);
	}

	// Inside: rubble along the walls, stalactites, and the dark.
	for (int32 i = 0; i < 10; ++i)
	{
		const int32 Wall = i % 3;
		const float T = Rng.FRandRange(0.1f, 0.9f);
		const FVector P = Wall == 0 ? FVector(CX - CH + 120.0f, FMath::Lerp(MY - CH, MY + CH, T), 0.0f)
			: FVector(FMath::Lerp(CX - CH, CX + CH - 300.0f, T), Wall == 1 ? MY + CH - 120.0f : MY - CH + 120.0f, 0.0f);
		Prop(MidRocks[Rng.RandRange(0, UE_ARRAY_COUNT(MidRocks) - 1)], At(P.X, P.Y, F - 30.0f), Rng.FRandRange(0.0f, 360.0f), FVector(0, 0, Rng.FRandRange(150.0f, 380.0f)));
	}
	for (int32 i = 0; i < 14; ++i)
	{
		const FVector P(Rng.FRandRange(CX - CH + 200.0f, CX + CH - 200.0f), Rng.FRandRange(MY - CH + 200.0f, MY + CH - 200.0f), 0.0f);
		const float Len = Rng.FRandRange(200.0f, 550.0f);
		if (FVector::Dist2D(P, FVector(CX, MY, 0.0f)) < 1100.0f)
		{
			continue; // not over him: the roof frames him, it does not stab his hat
		}
		Prop(Stalactites[Rng.RandRange(0, UE_ARRAY_COUNT(Stalactites) - 1)], At(P.X, P.Y, F + RH + 20.0f - Len), Rng.FRandRange(0.0f, 360.0f), FVector(0, 0, Len));
	}
	GloomPinned(FBox(At(CX - CH - WT, MY - CH - WT, F - 100.0f), At(MX - 150.0f, MY + CH + WT, F + RH + 100.0f)), 1, 1.6f, 0.7f, 2.0f);

	// The pilot's set: a pool of set resin he stands in, studio benches down both sides, two set lights, lamps in the corners.
	{
		const float PX0 = CX - 700.0f, PX1 = CX + 700.0f, PHalfY = 500.0f, Rim = 60.0f, RimH = 60.0f;
		const float PMid = (PX0 + PX1) * 0.5f, PLen = PX1 - PX0;
		Paint(Block(At(PMid, MY + PHalfY + Rim * 0.5f, F + RimH * 0.5f), FVector(PLen + Rim * 2, Rim, RimH), Stone), GroundMat);
		Paint(Block(At(PMid, MY - PHalfY - Rim * 0.5f, F + RimH * 0.5f), FVector(PLen + Rim * 2, Rim, RimH), Stone), GroundMat);
		Paint(Block(At(PX0 - Rim * 0.5f, MY, F + RimH * 0.5f), FVector(Rim, PHalfY * 2, RimH), Stone), GroundMat);
		Paint(Block(At(PX1 + Rim * 0.5f, MY, F + RimH * 0.5f), FVector(Rim, PHalfY * 2, RimH), Stone), GroundMat);
		// Set hard, dark: you can walk on it. Only a seam of it still glows, inside the rim. (All of it glowing lit him orange
		// from below, platinum and all: the first shots, 2026-12-07.)
		Block(At(PMid, MY, F + 20.0f), FVector(PLen, PHalfY * 2, 40.0f), FLinearColor(0.06f, 0.025f, 0.02f));
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			Block(At(PMid, MY + Side * (PHalfY - 15.0f), F + 42.0f), FVector(PLen, 30.0f, 4.0f), FLinearColor(2.5f, 0.6f, 0.06f), 0.0f, false);
			Block(At(PMid + Side * (PLen * 0.5f - 15.0f), MY, F + 42.0f), FVector(30.0f, PHalfY * 2 - 60.0f, 4.0f), FLinearColor(2.5f, 0.6f, 0.06f), 0.0f, false);
		}
		// Key lights, white, high and in front of him, so the red rock, the hat and the platinum read as their own colours.
		Light(At(CX + 1000.0f, MY + 700.0f, F + 1100.0f), FLinearColor(0.95f, 0.95f, 1.0f), 20000.0f, 2800.0f);
		Light(At(CX + 1000.0f, MY - 700.0f, F + 1100.0f), FLinearColor(0.95f, 0.95f, 1.0f), 20000.0f, 2800.0f);
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			for (int32 Row = 0; Row < 2; ++Row)
			{
				const float Y = MY + Side * (PHalfY + 380.0f + Row * 260.0f);
				Block(At(PMid, Y, F + 45.0f + Row * 40.0f), FVector(1300, 70, 18), Wood);
				Block(At(PMid - 560.0f, Y, F + 20.0f + Row * 20.0f), FVector(40, 60, 40 + Row * 40.0f), Wood);
				Block(At(PMid + 560.0f, Y, F + 20.0f + Row * 20.0f), FVector(40, 60, 40 + Row * 40.0f), Wood);
			}
			// A set light on a stand by the way in, its head turned on the pool.
			const FVector Foot = At(CX + CH - 350.0f, MY + Side * 950.0f, F);
			Shape(TEXT("Cylinder"), Foot + FVector(0, 0, 160), FVector(14, 14, 320), FLinearColor(0.05f, 0.05f, 0.06f), FRotator::ZeroRotator, false);
			Shape(TEXT("Cube"), Foot + FVector(-20, -Side * 20.0f, 340), FVector(90, 70, 70), FLinearColor(0.08f, 0.08f, 0.09f), FRotator(-20.0f, Side > 0 ? -135.0f : 135.0f, 0.0f), false);
			Shape(TEXT("Cube"), Foot + FVector(-55, -Side * 55.0f, 330), FVector(10, 60, 60), FLinearColor(6.0f, 5.5f, 4.5f), FRotator(-20.0f, Side > 0 ? -135.0f : 135.0f, 0.0f), false);
			Light(Foot + FVector(-200, -Side * 200.0f, 300), FLinearColor(1.0f, 0.95f, 0.85f), 3500.0f, 1400.0f);
		}
		// Lamps in the corners, warm, a little sad.
		for (int32 i = 0; i < 4; ++i)
		{
			const float X = (i % 2) ? CX + CH - 250.0f : CX - CH + 250.0f;
			const float Y = (i / 2) ? MY + CH - 250.0f : MY - CH + 250.0f;
			Block(At(X, Y, F + 110.0f), FVector(16, 16, 220), FLinearColor(0.08f, 0.08f, 0.09f), 0.0f, false);
			Shape(TEXT("Sphere"), At(X, Y, F + 235.0f), FVector(34, 34, 34), FLinearColor(3.0f, 1.9f, 0.8f), FRotator::ZeroRotator, false);
			Light(At(X, Y, F + 260.0f), FLinearColor(1.0f, 0.7f, 0.4f), 2200.0f, 900.0f);
		}
		// The banner on the back wall, facing the way in.
		Sign(At(CX - CH + 15.0f, MY, F + 840.0f), 0.0f, TEXT("THE PILOT"), FColor(255, 170, 110), 70.0f);
		Sign(At(CX - CH + 15.0f, MY, F + 740.0f), 0.0f, TEXT("The Red Rock Resinator, as first cast. Recast for the season. He took it personally."), FColor(235, 230, 220), 18.0f);
	}

	// The way in: a small weathered sign over the mouth, and a glow a little way down the tunnel. That is the whole hint.
	Sign(At(MX + 15.0f, MY, F + TH + 150.0f), 0.0f, TEXT("CLOSED SET"), FColor(200, 190, 170), 20.0f);
	Light(At(MX - 650.0f, MY, F + 300.0f), FLinearColor(1.0f, 0.72f, 0.42f), 2600.0f, 800.0f);
}

void ADCCArcadeClimb::TickGrotto()
{
	using namespace DCCGrotto;
	UWorld* World = GetWorld();
	if (!World || !HasAuthority() || GrottoResult == 2)
	{
		return;
	}
	const FVector O = GetActorLocation();
	TArray<APlayerController*> Players;
	GetPlayers(Players);

	if (GrottoResult == 0)
	{
		ADCCCharacterBase* Finder = nullptr;
		for (APlayerController* PC : Players)
		{
			ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			if (Crawler && Crawler->IsAlive() && InGrotto(Crawler) && Crawler->GetActorLocation().X - O.X < WakeX)
			{
				Finder = Crawler;
				break;
			}
		}
		if (!Finder)
		{
			return;
		}
		const FTransform Spawn(FRotator::ZeroRotator, O + FVector(CX - 200.0f, MY, F + 560.0f));
		ADCCEnemyCharacter_PilotResinator* Boss = World->SpawnActorDeferred<ADCCEnemyCharacter_PilotResinator>(
			ADCCEnemyCharacter_PilotResinator::StaticClass(), Spawn, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (!Boss)
		{
			UE_LOG(LogTemp, Warning, TEXT("[DCC Grotto] the pilot would not spawn"));
			return;
		}
		Boss->FightHitPoints = 1500 + 450 * FMath::Max(1, Players.Num()); // tougher for a bigger party
		Boss->bIsAlly = false;
		if (Boss->Stats)
		{
			Boss->Stats->Level = FMath::Max(8, MinePartyLevel() + 1);
		}
		Boss->FinishSpawning(Spawn);
		GrottoHumPhase = 0;
		GrottoHumAt = ServerTime() + 8.0;
		GrottoBoss = Boss;
		GrottoResult = 1;
		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(FString::Printf(
			TEXT("Hiss Cranson: Hold on, folks, we're getting a signal from out past the range. %s just walked onto a closed set. Oh, no. Oh, YES. It's the PILOT. The original Red Rock Resinator, before the recast. And he has NOT been taking it well!"),
			*Finder->DisplayName.ToString())));
		UE_LOG(LogTemp, Log, TEXT("[DCC Grotto] %s found it; the pilot wakes at level %d with %d hit points"), *Finder->DisplayName.ToString(),
			Boss->Stats ? Boss->Stats->Level : 0, Boss->Stats ? Boss->Stats->MaxHitPoints : 0);
		return;
	}

	// Awake: his hum, while he stands and someone is in with him.
	if (GrottoBoss && GrottoBoss->IsAlive())
	{
		TickGrottoHum(Players);
		return;
	}
	if (ADCCEnemyCharacter_RedGolem* Golem = Cast<ADCCEnemyCharacter_RedGolem>(GrottoBoss))
	{
		Golem->ChannelGlow = 0.0f;
	}
	GrottoResult = 2;
	const FVector Chamber = O + FVector(CX, MY, F);
	int32 Paid = 0;
	for (APlayerController* PC : Players)
	{
		ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		if (!Crawler || !Crawler->IsAlive() || !PC->PlayerState || FVector::Dist2D(Crawler->GetActorLocation(), Chamber) > 6000.0f)
		{
			continue; // for the ones who were there for it
		}
		AddPoints(PC->PlayerState, GoldPrize, TEXT("beat the hidden boss"));
		if (Crawler->Inventory)
		{
			Crawler->Inventory->GrantLootBox(EDCCLootBoxTier::Gold);
		}
		if (Crawler->Wallet)
		{
			Crawler->Wallet->Tell(FString::Printf(TEXT("HIDDEN BOSS: the pilot Resinator is cancelled. +%d gold and a Gold loot box."), GoldPrize));
			Crawler->Wallet->GrantSkin(DCCCosmetics::ScottLavaLook); // Scott only (GrantSkin checks); the others get nothing extra
		}
		++Paid;
	}
	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(
		TEXT("Hiss Cranson: And the pilot is CANCELLED! A secret boss, folks, on a set nobody was supposed to find. The System would like it known that it was always meant to be found. It was not.")));
	UE_LOG(LogTemp, Log, TEXT("[DCC Grotto] the pilot is down; paid %d crawlers"), Paid);
}

bool ADCCArcadeClimb::GetGrottoPanel(const AActor* Viewer, FDCCBossPanel& Out) const
{
	if (GrottoResult == 0 || !GrottoBoss || !InGrotto(Viewer))
	{
		return false;
	}
	Out.bActive = true;
	Out.Kicker = TEXT("HIDDEN BOSS");
	Out.Name = TEXT("THE RED ROCK RESINATOR (PILOT)");
	Out.Title = TEXT("As first cast. Recast for the season. He took it personally.");
	Out.Accent = FLinearColor(1.0f, 0.55f, 0.2f);
	Out.Boss = GrottoBoss.Get();
	Out.Level = GrottoBoss->Stats ? GrottoBoss->Stats->Level : 0;
	Out.Result = GrottoResult == 2 ? 1 : 0;
	Out.WonKicker = TEXT("HIDDEN BOSS DEFEATED");
	Out.WonLine = TEXT("CANCELLED");
	Out.WonTitle = TEXT("You found the secret. Nobody was supposed to.");
	if (const ADCCEnemyCharacter_RedGolem* Golem = Cast<ADCCEnemyCharacter_RedGolem>(GrottoBoss.Get()); Golem && Golem->ChannelGlow > 0.01f && GrottoResult == 1)
	{
		Out.CastLabel = Golem->ChannelGlow < 0.99f ? TEXT("THE HUM IS COMING") : TEXT("HUMMING  -  get out of the ring, or hit him hard");
		Out.CastFraction = Golem->ChannelGlow;
		Out.CastColour = FLinearColor(1.0f, 0.55f, 0.2f);
	}
	return true;
}

void ADCCArcadeClimb::TickGrottoHum(const TArray<APlayerController*>& Players)
{
	using namespace DCCGrotto;
	ADCCEnemyCharacter_RedGolem* Golem = Cast<ADCCEnemyCharacter_RedGolem>(GrottoBoss);
	if (!Golem || !Golem->Stats)
	{
		return;
	}
	TArray<ADCCCharacterBase*> Inside;
	for (APlayerController* PC : Players)
	{
		ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		if (Crawler && Crawler->IsAlive() && InGrotto(Crawler))
		{
			Inside.Add(Crawler);
		}
	}
	const double Now = ServerTime();
	if (Inside.IsEmpty())
	{
		// Nobody in with him: he stops, and starts over when someone comes back.
		GrottoHumPhase = 0;
		GrottoHumAt = Now + 6.0;
		Golem->ChannelGlow = 0.0f;
		return;
	}
	if (GrottoHumPhase == 0)
	{
		Golem->ChannelGlow = 0.0f;
		if (Now >= GrottoHumAt)
		{
			GrottoHumPhase = 1;
			GrottoHumAt = Now + HumWarn;
			GrottoHumHp = Golem->Stats->CurrentHitPoints;
			if (!bGrottoHumExplained)
			{
				bGrottoHumExplained = true;
				for (ADCCCharacterBase* Crawler : Inside)
				{
					if (Crawler->Wallet)
					{
						Crawler->Wallet->Tell(TEXT("He starts to HUM. Get out of his ring, or hit him hard enough to crack it. Blunt and Fire hurt him most."));
					}
				}
			}
		}
		return;
	}
	if (GrottoHumPhase == 1)
	{
		Golem->ChannelGlow = 0.3f * float(FMath::Clamp(1.0 - (GrottoHumAt - Now) / HumWarn, 0.0, 1.0));
		if (Now >= GrottoHumAt)
		{
			GrottoHumPhase = 2;
			GrottoHumAt = Now + HumLength;
		}
		return;
	}
	// Humming: a ring that hurts, until it ends or he is cracked.
	Golem->ChannelGlow = 1.0f;
	const bool bCracked = GrottoHumHp - Golem->Stats->CurrentHitPoints >= FMath::RoundToInt(Golem->Stats->MaxHitPoints * Golem->BreakFraction);
	if (bCracked || Now >= GrottoHumAt)
	{
		if (bCracked)
		{
			for (ADCCCharacterBase* Crawler : Inside)
			{
				if (Crawler->Wallet)
				{
					Crawler->Wallet->Tell(TEXT("CRACKED! The hum breaks."));
				}
			}
		}
		GrottoHumPhase = 0;
		GrottoHumAt = Now + HumQuiet;
		Golem->ChannelGlow = 0.0f;
		return;
	}
	for (ADCCCharacterBase* Crawler : Inside)
	{
		const FVector D = Crawler->GetActorLocation() - Golem->GetActorLocation();
		if (Crawler->Stats && D.Size2D() < Golem->HumRadius && FMath::Abs(D.Z) < 700.0f)
		{
			Crawler->Stats->ApplyDamage(FMath::Max(1, FMath::RoundToInt(Crawler->Stats->MaxHitPoints * HumHurt)));
		}
	}
}

// The meadow round the Mountain, the lava that comes over it, and Old Gus's hidden quest (2026-12-07).
//
// Zoe's fix list: "#4 the meadow: occasional mobs and NPCs, herbs, a river, more detail, better grass", and "#7 lava
// overflowing the town; a hidden quest: ask Ol' Gus '...if you think it's going to erupt... why not leave town?', then
// persuade each townsperson with a check; a big reward, only if the players get out of the level".
//
// Building is local on every machine from fixed seeds (instanced, one component per mesh, like DCCRallyClutter), so it
// matches everywhere without replication. The quest, the herbs, the wildlife and the lava's reach are the server's; the
// lava sheet is drawn on every machine from the replicated button time, like the lava on the mountain itself.
//
// Where things are (local to the arena, which stands at the mountain's foot):
//   the mountain  |x|,|y| < 1900          the fort   x 4100..6500, |y| < 1200
//   the trail     x 1900..4100, |y| < 300  the river  x = MeadowRiverX(y), 3.8 m wide, west of the mountain
//   the overflow camp (EvacCamp) at (9800, 2600): past where the lava stops (8600 out)

#include "Arcade/DCCArcadeGames.h"
#include "Arcade/DCCFortTiner.h"
#include "Arcade/DCCClimbItems.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCEnemyCharacter.h"
#include "Characters/DCCEnemyCharacter_Cave.h"
#include "Characters/DCCEnemyCharacter_DeadAir.h"
#include "Characters/DCCEnemyCharacter_Unified.h"
#include "Combat/DCCGameState.h"
#include "Progression/DCCAchievementComponent.h"
#include "Stats/DCCStatsComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

namespace
{
	// As DCCArcadeGames.cpp's: a Mountain run has ?Mountain= on its URL.
	bool DCCMountainRun(const UWorld* World)
	{
		const TCHAR* Value = World ? World->URL.GetOption(TEXT("Mountain="), nullptr) : nullptr;
		return Value && Value[0] != TEXT('\0');
	}
}

namespace DCCMeadow
{
	const TCHAR* FieldGrass = TEXT("/Game/KiteDemo/Environments/Foliage/Grass/FieldGrass/SM_FieldGrass_01");
	const TCHAR* Buttercup = TEXT("/Game/KiteDemo/Environments/Foliage/Flowers/Buttercup/SM_Buttercup_Patch_01");
	const TCHAR* Scabious = TEXT("/Game/KiteDemo/Environments/Foliage/Flowers/FieldScabious/SM_FieldScabious_01");
	const TCHAR* Heather = TEXT("/Game/KiteDemo/Environments/Foliage/Flowers/Heather/SM_Heather_Mesh_Clumps2");
	const TCHAR* Yarrow = TEXT("/Game/KiteDemo/Environments/Foliage/Flowers/Yarrow/SM_Yarrow");
	const TCHAR* Ferns[] = {
		TEXT("/Game/KiteDemo/Environments/Foliage/Ferns/SM_Fern_01"),
		TEXT("/Game/KiteDemo/Environments/Foliage/Ferns/SM_Fern_02"),
		TEXT("/Game/KiteDemo/Environments/Foliage/Ferns/SM_Fern_03"),
	};
	const TCHAR* RiverRock = TEXT("/Game/KiteDemo/Environments/Rocks/River_Rock_01/SM_River_Rock_01");
	const TCHAR* Stump = TEXT("/Game/KiteDemo/Environments/Trees/Tree_Stump_01/Tree_Stump_01");
	const TCHAR* Myrtle = TEXT("/Game/KiteDemo/Environments/Foliage/BogMyrtle_01/BogMyrtle_01");
	const TCHAR* Ground = TEXT("/Game/DCC/Materials/M_DCCMeadowGround");
	const TCHAR* Water = TEXT("/Game/DCC/Materials/M_DCCRiver");
	const TCHAR* Bank = TEXT("/Game/KiteDemo/Environments/GroundTiles/PebblyRiverbank/MI_PSM_PebblyRiverbank_Tile");
	const TCHAR* FireBig = TEXT("/Game/ElderboomVillage/Particles/NS_Fire_Medium_Smoke");
	const TCHAR* FireSmall = TEXT("/Game/ElderboomVillage/Particles/NS_Fire_Small_Simple");

	constexpr float WideHalf = 1900.0f;
	constexpr float MeadowX = 10800.0f, MeadowY = 8300.0f;
	constexpr float RiverHalf = 190.0f;
	constexpr float TownLavaMax = 6700.0f; // stops 86 m out, short of the overflow camp
	constexpr float TownLavaSpeed = 45.0f; // cm a second over the grass
	constexpr int32 HerbCount = 24;

	/** One instanced component per mesh, as DCCRallyClutter's FClutterSet. */
	struct FScatter
	{
		AActor* Owner = nullptr;
		TMap<FString, UHierarchicalInstancedStaticMeshComponent*> Parts;
		TMap<FString, FBox> Bounds;
		int32 Added = 0;

		UHierarchicalInstancedStaticMeshComponent* Get(const TCHAR* MeshPath, bool bCollide, float CullEnd, FBox& OutBounds)
		{
			const FString Key(MeshPath);
			if (UHierarchicalInstancedStaticMeshComponent** Found = Parts.Find(Key))
			{
				OutBounds = Bounds[Key];
				return *Found;
			}
			const FString Path(MeshPath);
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *(Path + TEXT(".") + FPaths::GetBaseFilename(Path)));
			if (!Mesh || !Owner)
			{
				UE_LOG(LogTemp, Warning, TEXT("[DCC Meadow] missing mesh %s"), MeshPath);
				Parts.Add(Key, nullptr);
				Bounds.Add(Key, FBox(ForceInit));
				return nullptr;
			}
			UHierarchicalInstancedStaticMeshComponent* Comp = NewObject<UHierarchicalInstancedStaticMeshComponent>(Owner);
			Comp->SetStaticMesh(Mesh);
			Comp->SetMobility(EComponentMobility::Static);
			Comp->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
			Comp->SetCastShadow(bCollide); // grass and flowers cast none: thousands of them, and the sun is high
			if (CullEnd > 0.0f)
			{
				Comp->SetCullDistances(int32(CullEnd * 0.7f), int32(CullEnd));
			}
			Comp->SetupAttachment(Owner->GetRootComponent());
			Comp->RegisterComponent();
			Owner->AddInstanceComponent(Comp);
			Parts.Add(Key, Comp);
			Bounds.Add(Key, Mesh->GetBoundingBox());
			OutBounds = Mesh->GetBoundingBox();
			return Comp;
		}

		/** Base is the bottom middle (world). Height fits the mesh's height; 0 keeps its own size. */
		void Add(const TCHAR* MeshPath, const FVector& Base, float Yaw, float Height, bool bCollide = false, float CullEnd = 0.0f, float Sink = 0.0f)
		{
			FBox B;
			UHierarchicalInstancedStaticMeshComponent* Comp = Get(MeshPath, bCollide, CullEnd, B);
			if (!Comp)
			{
				return;
			}
			const FVector Size = B.GetSize().ComponentMax(FVector(1.0f));
			const float S = Height > 0.0f ? Height / Size.Z : 1.0f;
			const FRotator Rot(0.0f, Yaw, 0.0f);
			const FVector Center = B.GetCenter() * S;
			const FVector Loc = Base - Rot.RotateVector(FVector(Center.X, Center.Y, 0.0f)) - FVector(0, 0, B.Min.Z * S + Sink);
			Comp->AddInstance(FTransform(Rot, Loc, FVector(S)), true);
			++Added;
		}
	};

	/** Somewhere nothing should grow: the mountain, the fort, the trail, the river, the overflow camp. */
	bool Kept(const FVector& L, float FortX, float Pad = 0.0f, bool bRiverToo = true)
	{
		if (FMath::Abs(L.X) < WideHalf + 120.0f + Pad && FMath::Abs(L.Y) < WideHalf + 120.0f + Pad) { return true; }
		if (FMath::Abs(L.X - FortX) < 1300.0f + Pad && FMath::Abs(L.Y) < 1300.0f + Pad) { return true; }
		if (L.X > WideHalf && L.X < FortX && FMath::Abs(L.Y) < 260.0f + Pad) { return true; }
		if (bRiverToo && FMath::Abs(L.X - ADCCArcadeClimb::MeadowRiverX(L.Y)) < RiverHalf + 60.0f + Pad) { return true; }
		if (FVector::Dist2D(L, FVector(9800.0f, 2600.0f, 0.0f)) < 800.0f + Pad) { return true; }
		return false;
	}

	/** The herb patches: half along the river's banks (wild sage likes water), half out in the grass. Every machine. */
	TArray<FVector> HerbSpots(float FortX)
	{
		TArray<FVector> Out;
		FRandomStream R(1861);
		for (int32 Tries = 0; Tries < 400 && Out.Num() < HerbCount; ++Tries)
		{
			FVector L;
			if (Out.Num() % 2 == 0)
			{
				const float Y = R.FRandRange(-MeadowY + 600.0f, MeadowY - 600.0f);
				L = FVector(ADCCArcadeClimb::MeadowRiverX(Y) + (R.FRand() < 0.5f ? -1.0f : 1.0f) * R.FRandRange(RiverHalf + 160.0f, RiverHalf + 420.0f), Y, 0.0f);
			}
			else
			{
				L = FVector(R.FRandRange(-MeadowX + 600.0f, MeadowX - 600.0f), R.FRandRange(-MeadowY + 600.0f, MeadowY - 600.0f), 0.0f);
			}
			if (Kept(L, 5300.0f, 150.0f) || Out.ContainsByPredicate([&L](const FVector& P) { return FVector::Dist2D(P, L) < 900.0f; }))
			{
				continue;
			}
			Out.Add(L);
		}
		return Out;
	}

	const TCHAR* EvacIds[] = { TEXT("Dusty"), TEXT("MaOre"), TEXT("Gus"), TEXT("Bea") };
	const TCHAR* EvacNames[] = { TEXT("Sheriff Dusty"), TEXT("Ma Ore"), TEXT("Old Gus"), TEXT("Banjo Bea") };
	/** How hard each one is to move. Dusty is the law and stays put; Bea has been wanting a reason. Easier once it blows. */
	const int32 EvacDC[] = { 14, 13, 0, 11 };
	const TCHAR* EvacYes[] = {
		TEXT("...Fine. A sheriff with no town is a man in a hat. I'll walk 'em out. Don't tell the goat."),
		TEXT("The bar's insured. Mostly. I'll take the good bottles and the till. You're buying the first round out there."),
		TEXT(""),
		TEXT("You had me at 'leave'. Been writing a song about this place. Better ending if I'm alive for it."),
	};
	const TCHAR* EvacNo[] = {
		TEXT("Thirty years I've kept this fort. A mountain grumbling is just a Tuesday. Nice try, crawler."),
		TEXT("And leave my bar to the lava? Who's gonna pour for the lava? Nobody. That's who. No."),
		TEXT(""),
		TEXT("Nah. Every time I pack up, the show sends someone worse. I'll take the devil I know."),
	};
	const TCHAR* Wren = TEXT("Wren");
}

// ---------------------------------------------------------------------------------------------------------------------
// Building (every machine)

void ADCCArcadeClimb::BuildMeadow()
{
	using namespace DCCMeadow;
	const FVector O = GetActorLocation();
	const float FortX = (FortCenter() - O).X;
	const bool bMountainRun = DCCMountainRun(GetWorld());

	// The ground: one big block, now in a world-tiled meadow material (two grasses blended by a slow pattern) instead
	// of flat green. The same block BuildLocal used to lay.
	if (AActor* Meadow = Block(O + FVector(0, 0, -20.0f), FVector(22000.0f, 17000.0f, 40), FLinearColor(0.25f, 0.33f, 0.2f)))
	{
		Paint(Meadow, Ground);
	}

	// One actor carries every instanced piece of the meadow.
	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	AActor* Holder = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform(O), Params);
	if (!Holder)
	{
		return;
	}
	USceneComponent* Root = NewObject<USceneComponent>(Holder, TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	Holder->SetRootComponent(Root);
	Root->RegisterComponent();
	FScatter S;
	S.Owner = Holder;

	// The river: a winding strip of water on a pebbly bed, west of the mountain, north to south across the meadow.
	// Segments alternate a few millimetres in height so where two overlap they never share a plane (flicker).
	{
		const float Y0 = -MeadowY - 200.0f, Y1 = MeadowY + 200.0f;
		const int32 Segs = 44;
		FRandomStream R(1862);
		for (int32 i = 0; i < Segs; ++i)
		{
			const float YA = FMath::Lerp(Y0, Y1, float(i) / Segs), YB = FMath::Lerp(Y0, Y1, float(i + 1) / Segs);
			const FVector A(MeadowRiverX(YA), YA, 0.0f), B(MeadowRiverX(YB), YB, 0.0f);
			const FVector Mid = (A + B) * 0.5f, Dir = (B - A).GetSafeNormal();
			const float Len = FVector::Dist(A, B), Yaw = Dir.Rotation().Yaw;
			const float Lift = (i % 2) * 0.4f;
			PaintTiled(Block(O + FVector(Mid.X, Mid.Y, 1.0f + Lift), FVector(Len + 80.0f, RiverHalf * 2 + 300.0f, 2.0f), FLinearColor(0.4f, 0.37f, 0.3f), Yaw, false), Bank, 400.0f);
			Paint(Block(O + FVector(Mid.X, Mid.Y, 4.0f + Lift), FVector(Len + 80.0f, RiverHalf * 2, 2.0f), FLinearColor(0.05f, 0.1f, 0.12f), Yaw, false), Water);
			const FVector Across(-Dir.Y, Dir.X, 0.0f);
			for (int32 k = 0; k < 3; ++k)
			{
				const float Side = R.FRand() < 0.5f ? -1.0f : 1.0f;
				const FVector P = Mid + Dir * R.FRandRange(-Len * 0.5f, Len * 0.5f) + Across * Side * R.FRandRange(RiverHalf + 20.0f, RiverHalf + 150.0f);
				S.Add(RiverRock, O + P, R.FRandRange(0, 360), R.FRandRange(25.0f, 80.0f), false, 9000.0f, 8.0f);
			}
			if (R.FRand() < 0.3f)
			{
				// A stepping stone or two in the stream itself.
				S.Add(RiverRock, O + Mid + Across * R.FRandRange(-RiverHalf * 0.5f, RiverHalf * 0.5f), R.FRandRange(0, 360), R.FRandRange(30.0f, 55.0f), false, 9000.0f, 10.0f);
			}
		}
	}

	// Grass: KiteDemo's field grass in drifts (denser in clumps than between them), never on the paths, the river or the fort.
	{
		FRandomStream R(1863);
		TArray<FVector> Drifts;
		for (int32 i = 0; i < 90; ++i)
		{
			Drifts.Add(FVector(R.FRandRange(-MeadowX, MeadowX), R.FRandRange(-MeadowY, MeadowY), 0.0f));
		}
		for (const FVector& D : Drifts)
		{
			const int32 N = R.RandRange(40, 90);
			const float Spread = R.FRandRange(500.0f, 1100.0f);
			for (int32 k = 0; k < N; ++k)
			{
				const FVector L = D + FVector(R.FRandRange(-Spread, Spread), R.FRandRange(-Spread, Spread), 0.0f);
				if (FMath::Abs(L.X) > MeadowX || FMath::Abs(L.Y) > MeadowY || Kept(L, FortX))
				{
					continue;
				}
				S.Add(FieldGrass, O + L, R.FRandRange(0, 360), R.FRandRange(55.0f, 95.0f), false, 7000.0f, 2.0f);
			}
		}
		// And a thin scatter everywhere else, so no stretch reads as bare lawn.
		for (int32 k = 0; k < 2600; ++k)
		{
			const FVector L(R.FRandRange(-MeadowX, MeadowX), R.FRandRange(-MeadowY, MeadowY), 0.0f);
			if (!Kept(L, FortX))
			{
				S.Add(FieldGrass, O + L, R.FRandRange(0, 360), R.FRandRange(40.0f, 70.0f), false, 6000.0f, 2.0f);
			}
		}
	}

	// Wildflowers in patches: buttercups, scabious, heather, yarrow. Each patch is one kind, as they grow.
	{
		FRandomStream R(1864);
		const TCHAR* Kinds[] = { Buttercup, Scabious, Heather, Yarrow };
		const float Heights[] = { 30.0f, 55.0f, 40.0f, 50.0f };
		for (int32 p = 0; p < 70; ++p)
		{
			const int32 Kind = R.RandRange(0, 3);
			const FVector C(R.FRandRange(-MeadowX, MeadowX), R.FRandRange(-MeadowY, MeadowY), 0.0f);
			const int32 N = R.RandRange(8, 22);
			for (int32 k = 0; k < N; ++k)
			{
				const FVector L = C + FVector(R.FRandRange(-350.0f, 350.0f), R.FRandRange(-350.0f, 350.0f), 0.0f);
				if (!Kept(L, FortX))
				{
					S.Add(Kinds[Kind], O + L, R.FRandRange(0, 360), Heights[Kind] * R.FRandRange(0.7f, 1.3f), false, 5000.0f, 1.0f);
				}
			}
		}
	}

	// Ferns and bog myrtle where it is damp (along the river) and at the edges of the woods; stumps where trees were cut.
	{
		FRandomStream R(1865);
		for (int32 k = 0; k < 260; ++k)
		{
			const float Y = R.FRandRange(-MeadowY, MeadowY);
			const FVector L(MeadowRiverX(Y) + (R.FRand() < 0.5f ? -1.0f : 1.0f) * R.FRandRange(RiverHalf + 120.0f, RiverHalf + 900.0f), Y, 0.0f);
			if (Kept(L, FortX))
			{
				continue;
			}
			if (R.FRand() < 0.75f)
			{
				S.Add(Ferns[R.RandRange(0, 2)], O + L, R.FRandRange(0, 360), R.FRandRange(60.0f, 120.0f), false, 6000.0f, 2.0f);
			}
			else
			{
				S.Add(Myrtle, O + L, R.FRandRange(0, 360), R.FRandRange(70.0f, 130.0f), false, 6000.0f, 2.0f);
			}
		}
		for (int32 k = 0; k < 200; ++k)
		{
			// The outer ring of the meadow, under the trees.
			const float A = R.FRandRange(0.0f, 2.0f * PI);
			const FVector L(FMath::Cos(A) * MeadowX * R.FRandRange(0.65f, 0.98f), FMath::Sin(A) * MeadowY * R.FRandRange(0.65f, 0.98f), 0.0f);
			if (!Kept(L, FortX))
			{
				S.Add(Ferns[R.RandRange(0, 2)], O + L, R.FRandRange(0, 360), R.FRandRange(60.0f, 110.0f), false, 6000.0f, 2.0f);
			}
		}
		for (int32 k = 0; k < 28; ++k)
		{
			const FVector L(R.FRandRange(-MeadowX, MeadowX), R.FRandRange(-MeadowY, MeadowY), 0.0f);
			if (!Kept(L, FortX, 200.0f))
			{
				S.Add(Stump, O + L, R.FRandRange(0, 360), R.FRandRange(45.0f, 80.0f), true, 12000.0f, 4.0f);
			}
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Meadow] %d pieces of grass, flowers, ferns and rock in %d instanced meshes"), S.Added, S.Parts.Num());

	if (!bMountainRun)
	{
		return;
	}

	// The herb patches (wild sage, with yarrow round it): walk through one to pick it (TickMeadow). Hidden once picked.
	HerbSpots = DCCMeadow::HerbSpots(FortX);
	MeadowHerbs.Reset();
	for (int32 i = 0; i < HerbSpots.Num(); ++i)
	{
		MeadowHerbs.Add(Prop(Scabious, O + HerbSpots[i], i * 37.0f, FVector(0, 0, 70.0f)));
		MeadowHerbs.Add(Prop(Yarrow, O + HerbSpots[i] + FVector(40, 25, 0), i * 53.0f, FVector(0, 0, 55.0f)));
	}

	// The overflow camp: where the townsfolk wait it out if somebody talks them into leaving. A wagon, two tents, a fire.
	{
		const FVector C = EvacCamp() - O;
		Prop(TEXT("/Game/Desert_cave/Meshes/Cart/SM_cart_02"), O + C + FVector(-300, -380, 0), 20.0f, FVector(0, 0, 180), true);
		Prop(TEXT("/Game/Cave_Camp/Meshes/Props_02/SM_tent_01"), O + C + FVector(250, 380, 0), 200.0f, FVector(0, 0, 260), true);
		Prop(TEXT("/Game/Cave_Camp/Meshes/Props_02/SM_tent_05"), O + C + FVector(420, -160, 0), 250.0f, FVector(0, 0, 240), true);
		Prop(TEXT("/Game/ElderboomVillage/Meshes/SM_Campfire_uenpfeifa_lod3_Var1"), O + C, 0.0f, FVector(0, 0, 45));
		Flame(FireSmall, O + C + FVector(0, 0, 20), 0.6f);
		Prop(TEXT("/Game/Viking_village/Meshes/Small_props/SM_crate_group_01"), O + C + FVector(-120, 420, 0), 70.0f, FVector(0, 0, 120), true);
		Sign(O + C + FVector(-700, 0, 260), 180.0f, TEXT("FORT TINER  (OVERFLOW)"), FColor(255, 214, 120), 26.0f);
		Light(O + C + FVector(0, 0, 160), FLinearColor(1.0f, 0.6f, 0.3f), 3000.0f, 1200.0f);
	}

	// What catches fire when the lava reaches the fort: the cabins, the gate, the towers, the bar (ClientTickTownLava).
	{
		const FVector F = FortCenter() - O;
		const FVector Spots[] = {
			F + FVector(-1150, 500, 150), F + FVector(-1150, -500, 150), F + FVector(-900, 900, 300), F + FVector(-900, -900, 300),
			F + FVector(0, 1000, 220), F + FVector(250, 870, 200), F + FVector(0, -1000, 220), F + FVector(900, 0, 220),
			F + FVector(1150, 900, 300), F + FVector(1150, -900, 300), F + FVector(400, -300, 120),
		};
		FortFireSpots.Reset();
		for (const FVector& Spot : Spots)
		{
			FortFireSpots.Add(Spot);
		}
		FortFireSpots.Sort([](const FVector& A, const FVector& B) { return FMath::Max(FMath::Abs(A.X), FMath::Abs(A.Y)) < FMath::Max(FMath::Abs(B.X), FMath::Abs(B.Y)); });
		FortFiresLit = 0;
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// The lava over the town

float ADCCArcadeClimb::TownLavaReach() const
{
	if (!IsErupting() || !DCCMountainRun(GetWorld()))
	{
		return 0.0f;
	}
	// LavaZ reaches the foot of the mountain 30 s + (TopZ / its speed) after the button: 250 s. Then it spreads.
	const float Speed = TopZ * 0.75f / 165.0f;
	const float AtFoot = 30.0f + TopZ / Speed;
	const float Since = float(ServerTime() - ButtonPressedAt) - AtFoot;
	return Since <= 0.0f ? 0.0f : FMath::Min(DCCMeadow::TownLavaMax, Since * DCCMeadow::TownLavaSpeed);
}

bool ADCCArcadeClimb::InTownLava(const FVector& Local) const
{
	const float Reach = TownLavaReach();
	if (Reach <= 0.0f || Local.Z > 250.0f || Local.Z < -200.0f)
	{
		return false;
	}
	const float Out = FMath::Max(FMath::Abs(Local.X), FMath::Abs(Local.Y));
	return Out > DCCMeadow::WideHalf - 60.0f && Out < DCCMeadow::WideHalf + Reach;
}

void ADCCArcadeClimb::ClientTickTownLava()
{
	using namespace DCCMeadow;
	const FVector O = GetActorLocation();

	// Herbs someone picked.
	for (int32 i = 0; i < MeadowHerbs.Num(); ++i)
	{
		if (AActor* Herb = MeadowHerbs[i].Get())
		{
			const bool bTaken = (HerbsTaken & (1 << (i / 2))) != 0;
			if (Herb->IsHidden() != bTaken)
			{
				Herb->SetActorHiddenInGame(bTaken);
			}
		}
	}

	// The sheet: a square ring from the foot of the mountain out to the front, four slabs edge to edge (never overlapping:
	// two tops in one plane flicker). 40 cm deep, so it swallows the short grass and reads as a flood, not a stain.
	const float Reach = TownLavaReach();
	const float R = WideHalf + Reach, In = WideHalf - 40.0f;
	const bool bShow = Reach > 1.0f;
	auto SetBox = [this, &O, bShow](TWeakObjectPtr<AActor>& Box, const FVector& Min, const FVector& Max)
	{
		if (!Box.IsValid())
		{
			if (!bShow)
			{
				return;
			}
			Box = Shape(TEXT("Cube"), O, FVector(100.0f), FLinearColor(3.0f, 0.6f, 0.05f), FRotator::ZeroRotator, false);
			Paint(Box.Get(), TEXT("/Game/DCC/Materials/M_DCCLavaWorld"));
		}
		if (AActor* Actor = Box.Get())
		{
			Actor->SetActorHiddenInGame(!bShow);
			if (bShow)
			{
				Actor->SetActorScale3D((Max - Min).ComponentMax(FVector(1.0f)) / 100.0f);
				Actor->SetActorLocation(O + (Min + Max) * 0.5f);
			}
		}
	};
	const float Z0 = -25.0f, Z1 = 38.0f;
	SetBox(TownLava[0], FVector(-R, In, Z0), FVector(R, R, Z1));
	SetBox(TownLava[1], FVector(-R, -R, Z0), FVector(R, -In, Z1));
	SetBox(TownLava[2], FVector(In, -In, Z0), FVector(R, In, Z1));
	SetBox(TownLava[3], FVector(-R, -In, Z0), FVector(-In, In, Z1));

	// The fort burns as the front passes each building.
	while (bShow && FortFireSpots.IsValidIndex(FortFiresLit))
	{
		const FVector& Spot = FortFireSpots[FortFiresLit];
		if (FMath::Max(FMath::Abs(Spot.X), FMath::Abs(Spot.Y)) > R)
		{
			break;
		}
		Flame(FireBig, O + Spot, 2.5f);
		++FortFiresLit;
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Server: herbs, wildlife, the townsfolk

int32 ADCCArcadeClimb::EvacIndex(FName Who)
{
	for (int32 i = 0; i < EvacCount; ++i)
	{
		if (Who == FName(DCCMeadow::EvacIds[i]))
		{
			return i;
		}
	}
	return INDEX_NONE;
}

int32 ADCCArcadeClimb::EvacOption(const ADCCFortTinerNPC* Who) const
{
	const int32 Index = Who ? EvacIndex(Who->Who) : INDEX_NONE;
	if (Index == INDEX_NONE || !DCCMountainRun(GetWorld()) || (EvacLost & (1 << Index)) || EvacStage >= 2)
	{
		return 0;
	}
	if (Who->Who == FName(TEXT("Gus")))
	{
		return EvacStage == 0 ? 1 : 0;
	}
	return EvacStage == 1 && !(EvacAgreed & (1 << Index)) ? 2 : 0;
}

void ADCCArcadeClimb::TownTalk(ADCCCharacterBase* Crawler, ADCCFortTinerNPC* Who, uint8 Choice)
{
	using namespace DCCMeadow;
	if (!HasAuthority() || !Crawler || !Who || !Crawler->IsAlive() || FVector::Dist(Crawler->GetActorLocation(), Who->GetActorLocation()) > 700.0f)
	{
		return;
	}
	const int32 Index = EvacIndex(Who->Who);
	if (Index == INDEX_NONE || EvacOption(Who) != Choice)
	{
		return;
	}
	APlayerState* PS = Crawler->GetPlayerState();
	const FString Name = PS ? PS->GetPlayerName() : FString(TEXT("A crawler"));

	if (Choice == 1)
	{
		// Asking is the whole trick: Gus has been waiting thirty years for someone to say it out loud.
		EvacStage = 1;
		EvacAgreed |= 1 << Index;
		EvacLeaveAt[Index] = ServerTime() + 6.0;
		Who->Multicast_Say(TEXT("...Leave? Huh. Nobody ever asked. Forty years I've been saying she'll blow, and nobody ever once said 'so go'. "
			"Alright. I'll go. But I ain't going alone. Talk the others round: Dusty, Ma, Bea. They won't listen to me."), Crawler->GetActorLocation());
		for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
		{
			if (It->IsPlayerControlled() && It->Wallet)
			{
				It->Wallet->Tell(FString::Printf(TEXT("HIDDEN QUEST: GET OUT OF DODGE. %s asked Old Gus why he doesn't just leave. "
					"Talk Sheriff Dusty, Ma Ore and Banjo Bea into going (Charisma), then get out alive yourselves. It is on your QUESTS page (Tab)."), *Name));
			}
		}
		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(
			TEXT("Hiss Cranson: Oh, a humanitarian. How off-brand. Fine. Let's see if Fort Tiner can be talked into a road trip.")));
		UE_LOG(LogTemp, Log, TEXT("[DCC Evac] %s asked Gus; the quest is open"), *Name);
		return;
	}

	// Choice 2: one pitch per crawler per townsperson. A friend can try where you failed.
	uint8& Tried = EvacTried.FindOrAdd(PS);
	if (Tried & (1 << Index))
	{
		if (Crawler->Wallet)
		{
			Crawler->Wallet->Tell(FString::Printf(TEXT("%s has heard your pitch. Somebody else will have to try."), EvacNames[Index]));
		}
		return;
	}
	Tried |= 1 << Index;
	const int32 Mod = Crawler->Stats ? Crawler->Stats->GetAbilityModifier(EDCCAbility::Charisma) : 0;
	const int32 Die = FMath::RandRange(1, 20);
	// Once the sky is red it is an easier sell.
	const int32 DC = EvacDC[Index] - (IsErupting() ? 3 : 0);
	const bool bYes = Die == 20 || (Die != 1 && Die + Mod >= DC);
	if (Crawler->Wallet)
	{
		Crawler->Wallet->Tell(FString::Printf(TEXT("Persuade %s: d20 %d %s%d (Charisma) = %d vs %d. %s"), EvacNames[Index], Die, Mod >= 0 ? TEXT("+") : TEXT(""), Mod,
			Die + Mod, DC, bYes ? TEXT("They'll go.") : TEXT("They won't budge.")));
	}
	if (!bYes)
	{
		Who->Multicast_Say(EvacNo[Index], Crawler->GetActorLocation());
		UE_LOG(LogTemp, Log, TEXT("[DCC Evac] %s failed to persuade %s (%d+%d vs %d)"), *Name, EvacNames[Index], Die, Mod, DC);
		return;
	}
	EvacAgreed |= 1 << Index;
	EvacLeaveAt[Index] = ServerTime() + 6.0;
	Who->Multicast_Say(EvacYes[Index], Crawler->GetActorLocation());
	UE_LOG(LogTemp, Log, TEXT("[DCC Evac] %s persuaded %s (%d+%d vs %d)"), *Name, EvacNames[Index], Die, Mod, DC);
	if (EvacAgreed == (1 << EvacCount) - 1)
	{
		for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
		{
			if (It->IsPlayerControlled() && It->Wallet)
			{
				It->Wallet->Tell(TEXT("Fort Tiner is packing up. Everyone's headed for the overflow camp east of the fort. Now get yourselves out alive: the reward waits at the end."));
			}
		}
		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(
			TEXT("Hiss Cranson: The whole of Fort Tiner, population four and one goat, is walking out. On MY show. Somebody check the ratings.")));
	}
}

void ADCCArcadeClimb::TickMeadow()
{
	using namespace DCCMeadow;
	UWorld* World = GetWorld();
	if (!World || !HasAuthority() || !DCCMountainRun(World))
	{
		return;
	}
	const FVector O = GetActorLocation();
	const double Now = ServerTime();
	if (HerbSpots.IsEmpty())
	{
		HerbSpots = DCCMeadow::HerbSpots((FortCenter() - O).X); // a dedicated server never builds the meadow's looks
	}
	TArray<APlayerController*> Players;
	GetPlayers(Players);

	// Herbs: walk through a patch to pick it.
	for (APlayerController* PC : Players)
	{
		ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		if (!Crawler || !Crawler->IsAlive())
		{
			continue;
		}
		const FVector L = Crawler->GetActorLocation() - O;
		if (L.Z > 400.0f)
		{
			continue;
		}
		for (int32 i = 0; i < HerbSpots.Num(); ++i)
		{
			if (!(HerbsTaken & (1 << i)) && FVector::Dist2D(L, HerbSpots[i]) < 170.0f)
			{
				HerbsTaken |= 1 << i;
				GiveItem(Crawler, DCCClimbItems::WildSage, false);
			}
		}
	}

	// Wildlife: now and then something comes out of the long grass, away from everyone. Up to three at a time, and
	// none once the mountain blows (they have the sense to run).
	MeadowWildlife.RemoveAll([](const TWeakObjectPtr<ADCCEnemyCharacter>& Body) { return !Body.IsValid() || !Body->IsAlive(); });
	if (NextWildlifeAt <= 0.0)
	{
		NextWildlifeAt = Now + 40.0;
	}
	if (!IsErupting() && Now >= NextWildlifeAt && !IsIntroRunning() && MeadowWildlife.Num() < 3 && !Players.IsEmpty())
	{
		NextWildlifeAt = Now + FMath::FRandRange(45.0f, 80.0f);
		for (int32 Tries = 0; Tries < 30; ++Tries)
		{
			const FVector L(FMath::FRandRange(-MeadowX + 500.0f, MeadowX - 500.0f), FMath::FRandRange(-MeadowY + 500.0f, MeadowY - 500.0f), 0.0f);
			if (Kept(L, (FortCenter() - O).X, 300.0f))
			{
				continue;
			}
			float Nearest = TNumericLimits<float>::Max();
			for (APlayerController* PC : Players)
			{
				if (const APawn* Pawn = PC ? PC->GetPawn() : nullptr)
				{
					Nearest = FMath::Min(Nearest, FVector::Dist2D(Pawn->GetActorLocation() - O, L));
				}
			}
			if (Nearest < 2500.0f || Nearest > 9000.0f)
			{
				continue;
			}
			UClass* Pick[] = { ADCCEnemyCharacter_Rattler::StaticClass(), ADCCEnemyCharacter_SlagDog::StaticClass(),
				ADCCEnemy_MushroomDemon::StaticClass(), ADCCEnemyCharacter_TunnelRat::StaticClass() };
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			ADCCEnemyCharacter* Body = World->SpawnActor<ADCCEnemyCharacter>(Pick[FMath::RandRange(0, UE_ARRAY_COUNT(Pick) - 1)],
				O + L + FVector(0, 0, 110.0f), FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), Params);
			if (!Body)
			{
				break;
			}
			Body->bIsAlly = false;
			Body->AggroRadius = 900.0f;
			Body->LeashRadius = 3500.0f;
			Body->CorpseLifeSpan = 8.0f;
			if (Body->Stats)
			{
				Body->Stats->Level = FMath::Max(1, MinePartyLevel() - 1);
				Body->Stats->RefreshDerivedStats(true);
			}
			MeadowWildlife.Add(Body);
			UE_LOG(LogTemp, Log, TEXT("[DCC Meadow] %s wanders out of the grass at %s"), *Body->GetClass()->GetName(), *L.ToString());
			break;
		}
	}

	// The townsfolk who agreed to go walk out to the overflow camp; the ones who didn't are caught when the lava comes.
	for (TActorIterator<ADCCFortTinerNPC> It(World); It; ++It)
	{
		ADCCFortTinerNPC* NPC = *It;
		const int32 Index = EvacIndex(NPC->Who);
		const FVector L = NPC->GetActorLocation() - O;
		if (Index != INDEX_NONE && (EvacAgreed & (1 << Index)) && !(EvacMoved & (1 << Index)) && EvacLeaveAt[Index] > 0.0 && Now >= EvacLeaveAt[Index])
		{
			EvacMoved |= 1 << Index;
			NPC->SetReplicatingMovement(true);
			const FVector To = EvacCamp() + FVector(-260.0f + Index * 30.0f, -420.0f + Index * 260.0f, 100.0f);
			NPC->TeleportTo(To, FRotator(0.0f, 180.0f, 0.0f), false, true);
			UE_LOG(LogTemp, Log, TEXT("[DCC Evac] %s walked out to the overflow camp"), EvacNames[Index]);
			continue;
		}
		if (NPC->Who == FName(Wren) && IsErupting() && !bWrenFled)
		{
			// Wren has the sense to go the moment the sky turns.
			bWrenFled = true;
			NPC->SetReplicatingMovement(true);
			NPC->TeleportTo(EvacCamp() + FVector(300.0f, 0.0f, 100.0f), FRotator(0.0f, 180.0f, 0.0f), false, true);
			continue;
		}
		if (Index != INDEX_NONE && !(EvacLost & (1 << Index)) && InTownLava(FVector(L.X, L.Y, 0.0f)))
		{
			EvacLost |= 1 << Index;
			NPC->Multicast_Say(TEXT("No. No no no no NO-"), FVector::ZeroVector);
			NPC->SetLifeSpan(1.5f);
			ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(FString::Printf(
				TEXT("Hiss Cranson: And there goes %s. Fort Tiner's population just went down by one. We'll have a moment of silence after the break."), EvacNames[Index])));
		}
	}
}

void ADCCArcadeClimb::PayEvacuation()
{
	using namespace DCCMeadow;
	if (!HasAuthority() || EvacStage != 1)
	{
		return;
	}
	EvacStage = 2;
	const bool bAll = EvacAgreed == (1 << EvacCount) - 1 && EvacLost == 0;
	if (!bAll)
	{
		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(
			TEXT("Hiss Cranson: Somebody tried to save Fort Tiner. Somebody did not finish the job. Points for effort. Zero points, but for effort.")));
		return;
	}
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	int32 Paid = 0;
	for (APlayerController* PC : Players)
	{
		ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		if (!Crawler || !Crawler->IsAlive() || !PC->PlayerState)
		{
			continue; // the reward is for getting the town out AND getting yourself out
		}
		AddPoints(PC->PlayerState, 600, TEXT("got Fort Tiner out"));
		if (Crawler->Achievements)
		{
			Crawler->Achievements->Grant(FName(TEXT("GetOutOfDodge")));
		}
		if (Crawler->Wallet)
		{
			Crawler->Wallet->Tell(TEXT("GET OUT OF DODGE: the whole town walked out, and so did you. +600 gold."));
		}
		++Paid;
	}
	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(FString::Printf(
		TEXT("Hiss Cranson: Fort Tiner lives! Every last citizen, and %d crawler%s who thought to ask. The goat has agreed to an interview."), Paid, Paid == 1 ? TEXT("") : TEXT("s"))));
	UE_LOG(LogTemp, Log, TEXT("[DCC Evac] paid %d crawlers"), Paid);
}

void ADCCArcadeClimb::GetUnpickedHerbs(TArray<FVector>& Out) const
{
	// One per patch (the sage; the yarrow beside it is the same patch), while it is still there to pick.
	for (int32 i = 0; i < MeadowHerbs.Num(); i += 2)
	{
		const AActor* Herb = MeadowHerbs[i].Get();
		if (Herb && !Herb->IsHidden() && (HerbsTaken & (1 << (i / 2))) == 0)
		{
			Out.Add(Herb->GetActorLocation());
		}
	}
}

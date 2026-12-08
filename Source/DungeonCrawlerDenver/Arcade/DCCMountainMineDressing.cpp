// The mine, furnished (2026-11-30, Zoe: "the mines need to be built out a bit more. We need clutter, chests, a safe room door
// or two (make sure players have a way back to where they came from too)").
//
//  * CLUTTER: crates, barrels, timber, rubble, ore carts and lamps along the walls of every flat level, the same on every
//    machine (a seed per corridor and level). It keeps to the walls, so the four-metre walk stays clear.
//  * CHESTS: a loot container in the back of each stope, and one in the Safe Room. Server only (they hold state).
//  * SAFE ROOM DOORS: one on a level of each gate. A door takes the whole party to the Safe Room (the Den) after a second
//    press, and saves where everyone stood (Session/DCCContinue). The Den's CONTINUE THE CRAWL pad brings them back here.
//    They lock when the mountain goes.

#include "Arcade/DCCArcadeGames.h"

#include "Arcade/DCCArcade.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Items/DCCLootContainer.h"
#include "Items/DCCLootContainerVariants.h"
#include "Items/DCCPickup_Equipment.h"
#include "Combat/DCCGameState.h"
#include "Stats/DCCStatsComponent.h"
#include "UI/DCCEventLogTypes.h"

namespace DCCMineDress
{
	constexpr float HalfW = 200.0f;
	constexpr float TunnelHt = 450.0f;
	constexpr float Reach = 230.0f; // how close E has to be to a door

	const TCHAR* CliffMat = TEXT("/Game/Legendary_Forge/Materials/Mi_rock_cliff_02");
	const TCHAR* Wood = TEXT("/Game/Cave_Camp/Materials/MI_table");
	const TCHAR* Metal = TEXT("/Game/Ice_Station/Materials/MI_trim_2_metal");
	const FLinearColor Timber(0.15f, 0.09f, 0.045f);
	const FLinearColor Crate(0.30f, 0.20f, 0.10f);
	const FLinearColor Iron(0.22f, 0.22f, 0.24f);
	const FLinearColor Rock(0.32f, 0.29f, 0.26f);

	// Stands a long tool against the nearest wall instead of balancing it on its end (2026-12-06, Zoe: "lean it against the
	// wall"). Looks round for a wall at shoulder height, slides the foot out to the right distance and tips the top onto it.
	// Nothing near: it stays where it was, upright.
	void LeanOnWall(UWorld* World, AActor* Thing, const FVector& Foot, float Height)
	{
		if (!World || !Thing)
		{
			return;
		}
		constexpr float Tilt = 18.0f;
		const FVector Probe = Foot + FVector(0, 0, Height * 0.85f);
		FCollisionQueryParams Params(TEXT("DCCLean"), false, Thing);
		float BestDist = 260.0f;
		FVector ToWall = FVector::ZeroVector;
		for (int32 i = 0; i < 16; ++i)
		{
			const float A = i * 2.0f * PI / 16.0f;
			const FVector Dir(FMath::Cos(A), FMath::Sin(A), 0.0f);
			FHitResult Hit;
			if (World->LineTraceSingleByChannel(Hit, Probe, Probe + Dir * 260.0f, ECC_Visibility, Params) && Hit.Distance < BestDist
				&& FMath::Abs(Hit.ImpactNormal.Z) < 0.4f)
			{
				BestDist = Hit.Distance;
				ToWall = -FVector(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, 0.0f).GetSafeNormal();
			}
		}
		if (ToWall.IsNearlyZero())
		{
			return;
		}
		// The top lands on the wall when the foot stands Height * sin(Tilt) out from it.
		const float Out = Height * 0.85f * FMath::Sin(FMath::DegreesToRadians(Tilt)) + 4.0f;
		const FVector NewFoot = Foot + ToWall * FMath::Max(0.0f, BestDist - Out);
		const FQuat Q(FVector::CrossProduct(FVector::UpVector, ToWall).GetSafeNormal(), FMath::DegreesToRadians(Tilt));
		const FVector Offset = Thing->GetActorLocation() - Foot;
		Thing->SetActorLocationAndRotation(NewFoot + Q.RotateVector(Offset), Q * Thing->GetActorQuat());
	}

	// Real cave litter (2026-12-03, Zoe: "filled with different types of cave litter"). Prop() returns null if a pack is
	// missing, and every use falls back to the old painted blocks.
	const TCHAR* LanternMesh = TEXT("/Game/Forest_village/Meshes/Lantern/SM_lantern.SM_lantern");
	const TCHAR* CrateMeshes[] = { TEXT("/Game/Cave_Camp/Meshes/Props_02/SM_crate_01.SM_crate_01"), TEXT("/Game/Cave_Camp/Meshes/Props_02/SM_crate_02.SM_crate_02"),
		TEXT("/Game/Cave_Camp/Meshes/Props_02/SM_crate_03.SM_crate_03"), TEXT("/Game/Cave_Camp/Meshes/Props_02/SM_crate_group_01.SM_crate_group_01") };
	const TCHAR* BarrelMeshes[] = { TEXT("/Game/Cave_Camp/Meshes/Props_02/SM_barrel_01.SM_barrel_01"), TEXT("/Game/Cave_Camp/Meshes/Props_02/SM_barrel_02.SM_barrel_02"),
		TEXT("/Game/Cave_Camp/Meshes/Props_02/SM_barrel_03.SM_barrel_03") };
	const TCHAR* RockMeshes[] = { TEXT("/Game/Cave_Camp/Meshes/Rocks/SM_rock_01.SM_rock_01"), TEXT("/Game/Cave_Camp/Meshes/Rocks/SM_rock_03.SM_rock_03"),
		TEXT("/Game/Cave_Camp/Meshes/Rocks/SM_rock_05.SM_rock_05"), TEXT("/Game/Cave_Camp/Meshes/Small_rocks/SM_rock_01.SM_rock_01") };
	const TCHAR* StalactiteMeshes[] = { TEXT("/Game/Cave_Camp/Meshes/Rocks/SM_stalactic_01.SM_stalactic_01"), TEXT("/Game/Cave_Camp/Meshes/Rocks/SM_stalactic_03.SM_stalactic_03"),
		TEXT("/Game/Cave_Camp/Meshes/Rocks/SM_stalactic_05.SM_stalactic_05") };
	const TCHAR* OldMine = TEXT("/Game/Scene_OldMine/Assets/Megascans/3D_Assets/");
	FString MineMesh(const TCHAR* Folder, const TCHAR* Name) { return FString::Printf(TEXT("%s%s/%s.%s"), OldMine, Folder, Name, Name); }
}

const TArray<ADCCArcadeClimb::FSafeDoor>& ADCCArcadeClimb::SafeDoors()
{
	static const TArray<FSafeDoor> Doors = []()
	{
		using namespace DCCMineDress;
		TArray<FSafeDoor> Out;
		const TArray<FMineCorridor>& Corridors = MineCorridors();
		// One entrance on a level of each gate: Lucky Tuesday level 2, High Camp level 1, Upper Workings level 1.
		const int32 Levels[3] = { 1, 0, 0 };
		for (int32 Gate = 0; Gate < 3 && Gate < Corridors.Num(); ++Gate)
		{
			const FMineCorridor& C = Corridors[Gate];
			if (!C.Levels.IsValidIndex(Levels[Gate]))
			{
				continue;
			}
			const FVector P = C.Levels[Levels[Gate]];
			const FVector Dir = FVector(P.X, P.Y, 0.0f).GetSafeNormal(); // out from the shaft, toward the stope's outer wall
			FSafeDoor D;
			// In the stope's inner wall, facing out into the tunnel.
			D.Local = FVector(P.X, P.Y, P.Z) - Dir * (HalfW + C.StopeIn - 14.0f);
			D.Yaw = Dir.Rotation().Yaw;
			D.Gate = Gate;
			D.bExit = false;
			Out.Add(D);
		}
		return Out;
	}();
	return Doors;
}

int32 ADCCArcadeClimb::SafeDoorNear(const ADCCCharacterBase* Who) const
{
	if (!Who)
	{
		return -1;
	}
	const FVector Local = Who->GetActorLocation() - GetActorLocation();
	const TArray<FSafeDoor>& Doors = SafeDoors();
	for (int32 i = 0; i < Doors.Num(); ++i)
	{
		if (FVector::Dist2D(Doors[i].Local, Local) < DCCMineDress::Reach && FMath::Abs(Doors[i].Local.Z - Local.Z) < 220.0f)
		{
			return i;
		}
	}
	return -1;
}

void ADCCArcadeClimb::DebugGoToSafeDoor(ADCCCharacterBase* Who, int32 Index)
{
	const TArray<FSafeDoor>& Doors = SafeDoors();
	if (Who && Doors.IsValidIndex(Index))
	{
		const FSafeDoor& D = Doors[Index];
		Who->TeleportTo(GetActorLocation() + D.Local + FRotator(0.0f, D.Yaw, 0.0f).Vector() * 130.0f + FVector(0, 0, 30.0f), FRotator(0.0f, D.Yaw + 180.0f, 0.0f), false, true);
	}
}

void ADCCArcadeClimb::UseSafeDoor(ADCCCharacterBase* Who, int32 DoorIndex)
{
	if (!Who || !SafeDoors().IsValidIndex(DoorIndex) || bSafeRoomLeaving)
	{
		return;
	}
	if (IsErupting() || bPaidOut)
	{
		if (Who->Wallet)
		{
			Who->Wallet->Tell(TEXT("The door is locked. The mountain is going, and so is the System's break."));
		}
		return;
	}
	const double Now = ServerTime();
	if (Now > SafeDoorConfirmUntil)
	{
		// The whole party goes (one level is one level for everyone), so the first press only asks.
		SafeDoorConfirmUntil = Now + 6.0;
		if (Who->Wallet)
		{
			Who->Wallet->Tell(TEXT("The Safe Room. Everyone goes, and CONTINUE THE CRAWL brings you back here. Press E again to go."));
		}
		return;
	}
	bSafeRoomLeaving = true;
	SaveContinue();
	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(
		TEXT("Hiss Cranson: The crawlers are taking a break. The crawl will be right here when they get back. It is not going anywhere. That is the problem.")));
	DCCArcade::Travel(GetWorld(), TEXT("Lobby"));
}

// ---- Local dressing -----------------------------------------------------------------------------------------------------

void ADCCArcadeClimb::TimberSet(const FVector& Base, const FVector& Across, float HalfSpan, float Height, float Thick)
{
	using namespace DCCMineDress;
	static const FString Post = MineMesh(TEXT("His_Med_Beam_Wood_Worn_02"), TEXT("SM_His_Med_Beam_Wood_Worn_02"));
	static const FString Cap = MineMesh(TEXT("Ind_Min_Beam_Square_Wood_Worn_04"), TEXT("SM_Ind_Min_Beam_Square_Wood_Worn_04"));
	const FVector A = Across.GetSafeNormal2D();
	const float Yaw = A.Rotation().Yaw;
	for (float S : { -1.0f, 1.0f })
	{
		const FVector Foot = Base + A * S * (HalfSpan - Thick * 0.5f);
		if (!Prop(*Post, Foot, Yaw + S * 90.0f, FVector(Thick, Thick, Height - Thick), false, true))
		{
			Paint(Block(Foot + FVector(0, 0, Height * 0.5f), FVector(Thick, Thick, Height), Timber, Yaw, false), Wood);
		}
	}
	if (!Prop(*Cap, Base + FVector(0, 0, Height - Thick), Yaw, FVector(HalfSpan * 2.0f + 30.0f, Thick + 6.0f, Thick), false, true))
	{
		Paint(Block(Base + FVector(0, 0, Height - Thick * 0.5f), FVector(HalfSpan * 2.0f + 30.0f, Thick, Thick), Timber, Yaw, false), Wood);
	}
}

void ADCCArcadeClimb::BuildMineDressing()
{
	using namespace DCCMineDress;
	const FVector O = GetActorLocation();

	// 1. Clutter, along the flat sides of every corridor.
	auto Crates = [&](const FVector& At, float Yaw, FRandomStream& R)
	{
		const int32 N = R.RandRange(1, 3);
		for (int32 i = 0; i < N; ++i)
		{
			const float S = R.FRandRange(60.0f, 105.0f);
			const FVector Off(R.FRandRange(-35.0f, 35.0f), R.FRandRange(-35.0f, 35.0f), 0.0f);
			Paint(Block(At + Off + FVector(0, 0, S * 0.5f + i * 8.0f), FVector(S, S, S), Crate, Yaw + R.FRandRange(-25.0f, 25.0f), true), Wood);
			if (R.FRand() < 0.4f)
			{
				Paint(Block(At + Off + FVector(R.FRandRange(-8.0f, 8.0f), R.FRandRange(-8.0f, 8.0f), S * 1.5f + 3.0f), FVector(S * 0.8f, S * 0.8f, S * 0.8f), Crate, Yaw + R.FRandRange(-40.0f, 40.0f), true), Wood);
				break;
			}
		}
	};
	auto Barrel = [&](const FVector& At, FRandomStream& R)
	{
		Paint(Shape(TEXT("Cylinder"), At + FVector(0, 0, 45.0f), FVector(60.0f, 60.0f, 90.0f), Timber, FRotator::ZeroRotator, true), Wood);
		if (R.FRand() < 0.5f)
		{
			Paint(Shape(TEXT("Cylinder"), At + FVector(R.FRandRange(60.0f, 75.0f), R.FRandRange(-15.0f, 15.0f), 45.0f), FVector(60.0f, 60.0f, 90.0f), Timber, FRotator::ZeroRotator, true), Wood);
		}
	};
	auto Timbers = [&](const FVector& At, float Yaw, FRandomStream& R)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			Paint(Block(At + FVector(0, (i - 1) * 24.0f, 12.0f + (i == 1 ? 22.0f : 0.0f)), FVector(220.0f, 20.0f, 20.0f), Timber, Yaw + R.FRandRange(-6.0f, 6.0f), true), Wood);
		}
	};
	auto Rubble = [&](const FVector& At, FRandomStream& R)
	{
		const int32 N = R.RandRange(3, 6);
		for (int32 i = 0; i < N; ++i)
		{
			const float S = R.FRandRange(25.0f, 60.0f);
			Paint(Shape(TEXT("Cube"), At + FVector(R.FRandRange(-60.0f, 60.0f), R.FRandRange(-45.0f, 45.0f), S * 0.4f), FVector(S, S * R.FRandRange(0.7f, 1.2f), S * 0.7f),
				Rock, FRotator(R.FRandRange(-12.0f, 12.0f), R.FRandRange(0.0f, 360.0f), R.FRandRange(-12.0f, 12.0f)), false), CliffMat);
		}
	};
	auto Cart = [&](const FVector& At, float Yaw)
	{
		const FRotator Rot(0.0f, Yaw, 0.0f);
		auto Loc = [&](const FVector& Off) { return At + Rot.RotateVector(Off); };
		Paint(Block(Loc(FVector(0, 0, 55.0f)), FVector(170.0f, 95.0f, 55.0f), Iron, Yaw, true), Metal);
		Paint(Block(Loc(FVector(0, 0, 95.0f)), FVector(150.0f, 75.0f, 14.0f), Rock, Yaw, false), CliffMat); // the ore heaped in it
		for (float X : { -55.0f, 55.0f })
		{
			for (float Y : { -52.0f, 52.0f })
			{
				Paint(Shape(TEXT("Cylinder"), Loc(FVector(X, Y, 22.0f)), FVector(44.0f, 44.0f, 8.0f), Iron, FRotator(90.0f, Yaw, 0.0f), false), Metal);
			}
		}
	};
	// A lantern on a timber post (2026-12-03: it was a crate with a glowing ball on it, "just a cube with a light circle
	// on top"). The lantern is a real model; the light sits in it.
	auto Lantern = [&](const FVector& At)
	{
		// No collision (2026-12-07): an 18 cm pole in a dim tunnel stopped Vaughn dead ("invisible walls"), and Zoe glitched
		// into one. You brush past a lantern post.
		Paint(Block(At + FVector(0, 0, 80.0f), FVector(18.0f, 18.0f, 160.0f), Timber, 0.0f, false), Wood);
		Paint(Block(At + FVector(14.0f, 0, 158.0f), FVector(46.0f, 10.0f, 8.0f), Timber, 0.0f, false), Wood); // the arm
		if (!Prop(LanternMesh, At + FVector(32.0f, 0, 108.0f), 0.0f, FVector(0, 0, 48.0f)))
		{
			Shape(TEXT("Sphere"), At + FVector(32.0f, 0, 130.0f), FVector(18.0f, 18.0f, 22.0f), FLinearColor(1.0f, 0.7f, 0.3f), FRotator::ZeroRotator, false);
		}
		Light(At + FVector(32.0f, 0, 132.0f), FLinearColor(1.0f, 0.62f, 0.3f), 1800.0f, 900.0f);
	};
	// The same litter, as real models. Each falls back to the painted version if its pack is not there.
	auto CratesReal = [&](const FVector& At, float Yaw, FRandomStream& R)
	{
		const int32 Pick = R.RandRange(0, UE_ARRAY_COUNT(CrateMeshes) - 1);
		if (!Prop(CrateMeshes[Pick], At, Yaw + R.FRandRange(-20.0f, 20.0f), FVector(0, 0, Pick == 3 ? 150.0f : R.FRandRange(70.0f, 105.0f)), true))
		{
			Crates(At, Yaw, R);
		}
	};
	auto BarrelReal = [&](const FVector& At, FRandomStream& R)
	{
		if (!Prop(BarrelMeshes[R.RandRange(0, UE_ARRAY_COUNT(BarrelMeshes) - 1)], At, R.FRandRange(0.0f, 360.0f), FVector(0, 0, 100.0f), true))
		{
			Barrel(At, R);
			return;
		}
		if (R.FRand() < 0.5f)
		{
			Prop(BarrelMeshes[R.RandRange(0, UE_ARRAY_COUNT(BarrelMeshes) - 1)], At + FVector(R.FRandRange(65.0f, 80.0f), R.FRandRange(-15.0f, 15.0f), 0.0f),
				R.FRandRange(0.0f, 360.0f), FVector(0, 0, 100.0f), true);
		}
	};
	auto RubbleReal = [&](const FVector& At, FRandomStream& R)
	{
		const int32 N = R.RandRange(2, 4);
		bool bAny = false;
		for (int32 i = 0; i < N; ++i)
		{
			// Fitted on every side (2026-12-05, Zoe: hallways "definitely filled with rocks"). It was fitted on width alone, and
			// the cave pack's rocks are tall spires: one 110 cm wide stood 4 m high and plugged the tunnel.
			const float Big = R.FRandRange(50.0f, 110.0f);
			bAny |= Prop(RockMeshes[R.RandRange(0, UE_ARRAY_COUNT(RockMeshes) - 1)], At + FVector(R.FRandRange(-60.0f, 60.0f), R.FRandRange(-40.0f, 40.0f), -5.0f),
				R.FRandRange(0.0f, 360.0f), FVector(Big, Big, Big * 0.8f)) != nullptr;
		}
		if (!bAny)
		{
			Rubble(At, R);
		}
	};
	auto CartReal = [&](const FVector& At, float Yaw)
	{
		if (!Prop(*MineMesh(TEXT("Ind_Min_Cart_Metal_Old_02"), TEXT("SM_Ind_Min_Cart_Metal_Old_02")), At, Yaw + 90.0f, FVector(0, 0, 150.0f), true))
		{
			Cart(At, Yaw);
		}
	};
	// Tools left where a shift ended: a pickaxe against the wall, a shovel, a hard hat.
	auto Tools = [&](const FVector& At, float Yaw, FRandomStream& R)
	{
		LeanOnWall(GetWorld(), Prop(*MineMesh(TEXT("His_Med_Tools_Pickaxe_Metal_Old_03"), TEXT("SM_His_Med_Tools_Pickaxe_Metal_Old_03")), At,
			Yaw + R.FRandRange(-20.0f, 20.0f), FVector(0, 0, 90.0f)), At, 90.0f);
		Prop(*MineMesh(TEXT("Ind_Min_Tool_Shovel_Old_01"), TEXT("SM_Ind_Min_Tool_Shovel_Old_01")), At + FVector(R.FRandRange(-60.0f, 60.0f), R.FRandRange(-30.0f, 30.0f), 0.0f),
			Yaw + R.FRandRange(-60.0f, 60.0f), FVector(110.0f, 0, 0));
		if (R.FRand() < 0.6f)
		{
			Prop(*MineMesh(TEXT("Ind_Con_Gear_HardHat_Plastic_Yellow_01"), TEXT("SM_Ind_Con_Gear_HardHat_Plastic_Yellow_01")),
				At + FVector(R.FRandRange(-50.0f, 50.0f), R.FRandRange(-30.0f, 30.0f), 0.0f), R.FRandRange(0.0f, 360.0f), FVector(32.0f, 0, 0));
		}
	};
	auto Stalactites = [&](const FVector& Ceiling, FRandomStream& R)
	{
		const int32 N = R.RandRange(2, 4);
		for (int32 i = 0; i < N; ++i)
		{
			const FVector At = Ceiling + FVector(R.FRandRange(-150.0f, 150.0f), R.FRandRange(-120.0f, 120.0f), 0.0f);
			const float Len = R.FRandRange(60.0f, 140.0f);
			// Hung point down: the model stands point up, so it is flipped and its base is its top.
			if (AActor* S = Prop(StalactiteMeshes[R.RandRange(0, UE_ARRAY_COUNT(StalactiteMeshes) - 1)], At - FVector(0, 0, Len), R.FRandRange(0.0f, 360.0f), FVector(Len * 1.4f, Len * 1.4f, Len)))
			{
				S->SetActorRotation(FRotator(180.0f, R.FRandRange(0.0f, 360.0f), 0.0f));
				S->SetActorLocation(At);
			}
		}
	};

	for (const FMineCorridor& C : MineCorridors())
	{
		FRandomStream R(7100 + C.Gate * 131);
		// The corners of the spiral, rebuilt from the spine: flat sides run between consecutive spine points at one height.
		for (int32 i = 0; i + 1 < C.Spine.Num(); ++i)
		{
			const FVector A = C.Spine[i], B = C.Spine[i + 1];
			if (FMath::Abs(A.Z - B.Z) > 5.0f)
			{
				continue; // a ramp
			}
			const FVector Run = B - A;
			const float Len = Run.Size2D();
			if (Len < 700.0f)
			{
				continue;
			}
			const FVector Along = FVector(Run.X, Run.Y, 0.0f).GetSafeNormal();
			const FVector Side(-Along.Y, Along.X, 0.0f);
			const float Yaw = Along.Rotation().Yaw;
			const int32 Count = FMath::Clamp(FMath::RoundToInt(Len / 380.0f), 2, 9);
			for (int32 n = 0; n < Count; ++n)
			{
				const float S = R.FRandRange(260.0f, Len - 260.0f);
				const float Lat = (R.FRand() < 0.5f ? -1.0f : 1.0f) * (HalfW - 62.0f);
				const FVector At = O + FVector(A.X, A.Y, A.Z) + Along * S + Side * Lat;
				if (InCanteen(At - O))
				{
					continue; // the canteen is furnished on its own (section 3)
				}
				const int32 Roll = R.RandRange(0, 7);
				if (i == 0)
				{
					// The entrance run, mouth to first corner, stays clear of anything solid (2026-12-07, Zoe: "this shouldn't
					// be a gate or a wall"): lanterns and loose rock only, neither of which blocks. Every machine runs the same
					// seed, so host and guests still agree on where things are.
					if (n % 2 == 0) { Lantern(At); } else { RubbleReal(At, R); }
					continue;
				}
				switch (Roll)
				{
				case 0: CratesReal(At, Yaw, R); break;
				case 1: BarrelReal(At, R); break;
				case 2: Timbers(At, Yaw, R); break;
				case 3: RubbleReal(At, R); break;
				case 4: CartReal(At + Side * FMath::Sign(Lat) * -20.0f, Yaw); break;
				case 5: Tools(At, Yaw, R); break;
				case 6: Stalactites(At - Side * Lat + FVector(0, 0, TunnelHt - 5.0f), R); RubbleReal(At, R); break;
				default: if (n % 3 == 0) { Lantern(At); } else { RubbleReal(At, R); } break;
				}
			}
			// Rails down the middle of the longer runs, flat and not in the way. Graphics pass (2026-12-05): real track, ties
			// and all, in 2.5 m lengths; it was two painted iron bars.
			if (Len > 1500.0f)
			{
				static const FString Track[] = {
					MineMesh(TEXT("Ind_Min_Rail_Tracks_Wood_Modular_01"), TEXT("SM_Ind_Min_Rail_Tracks_Wood_Modular_01_B")),
					MineMesh(TEXT("Ind_Min_Rail_Tracks_Wood_Modular_01"), TEXT("SM_Ind_Min_Rail_Tracks_Wood_Modular_01_C")) };
				const int32 Pieces = FMath::FloorToInt32((Len - 500.0f) / 250.0f);
				bool bReal = Pieces > 0;
				for (int32 p = 0; p < Pieces && bReal; ++p)
				{
					const FVector Mid = O + FVector(A.X, A.Y, A.Z + 1.0f) + Along * (250.0f + 125.0f + p * 250.0f);
					bReal = Prop(*Track[p % 2], Mid, Yaw, FVector(251.0f, 130.0f, 14.0f), false, true) != nullptr;
				}
				if (!bReal)
				{
					for (float Y : { -45.0f, 45.0f })
					{
						Paint(Block(O + FVector(A.X, A.Y, A.Z + 4.0f) + Along * (Len * 0.5f) + Side * Y, FVector(Len - 500.0f, 6.0f, 6.0f), Iron, Yaw, false), Metal);
					}
				}
			}
		}
	}

	// 1b. The galleries off Lucky Tuesday's levels (2026-12-03): dead ends somebody camped in. A bedroll, a cold fire
	//     still giving off a little light, crates, tools, a cart, rock fall, stalactites. Their cache is SpawnMineLoot's.
	for (const FMineCorridor& C : MineCorridors())
	{
		FRandomStream R(9300 + C.Gate * 57);
		for (int32 g = 0; g < C.Galleries.Num(); ++g)
		{
			const FVector At = O + C.Galleries[g];
			const FVector In = C.GalleryIn[g];
			const FVector Across(-In.Y, In.X, 0.0f);
			const float Yaw = In.Rotation().Yaw;
			// The fire: a ring of stones and embers.
			const FVector Fire = At + In * 20.0f + Across * 60.0f;
			for (int32 k = 0; k < 7; ++k)
			{
				const float A = k * 2.0f * PI / 7.0f;
				if (!Prop(RockMeshes[3], Fire + FVector(FMath::Cos(A) * 45.0f, FMath::Sin(A) * 45.0f, -3.0f), k * 50.0f, FVector(28.0f, 28.0f, 24.0f)))
				{
					Shape(TEXT("Sphere"), Fire + FVector(FMath::Cos(A) * 45.0f, FMath::Sin(A) * 45.0f, 8.0f), FVector(26.0f, 22.0f, 18.0f), Rock, FRotator::ZeroRotator, false);
				}
			}
			// Still burning low (graphics pass, 2026-12-05: it was a flat orange disc).
			if (!Flame(TEXT("/Game/ElderboomVillage/Particles/NS_Fire_Small_Simple"), Fire, 0.6f))
			{
				Shape(TEXT("Cylinder"), Fire + FVector(0, 0, 3.0f), FVector(60.0f, 60.0f, 6.0f), FLinearColor(0.9f, 0.25f, 0.05f), FRotator::ZeroRotator, false);
			}
			Light(Fire + FVector(0, 0, 40.0f), FLinearColor(1.0f, 0.4f, 0.12f), 700.0f, 620.0f);
			// The bedroll and the camper's things.
			Prop(TEXT("/Game/Cave_Camp/Meshes/SM_bed.SM_bed"), At - In * 90.0f - Across * 90.0f, Yaw + 90.0f, FVector(200.0f, 0, 0));
			Prop(TEXT("/Game/Cave_Camp/Meshes/Props_02/SM_bag.SM_bag"), At - In * 40.0f - Across * 170.0f, Yaw + R.FRandRange(0.0f, 360.0f), FVector(0, 0, 55.0f));
			Prop(TEXT("/Game/Cave_Camp/Meshes/SM_bottle.SM_bottle"), Fire + Across * 70.0f + In * 30.0f, 0.0f, FVector(0, 0, 30.0f));
			CratesReal(At + In * 140.0f - Across * 150.0f, Yaw, R);
			BarrelReal(At + In * 150.0f + Across * 150.0f, R);
			Tools(At - In * 120.0f + Across * 140.0f, Yaw, R);
			if (g % 2 == 0)
			{
				CartReal(At - In * 40.0f + Across * 150.0f, Yaw + 90.0f);
			}
			RubbleReal(At - In * 150.0f - Across * 10.0f, R);
			Stalactites(At + FVector(0, 0, TunnelHt + 55.0f), R);
			// The drift in: two timber sets, so it reads as a working and not a crack.
			for (float D : { 330.0f, 560.0f })
			{
				TimberSet(At + In * -D, Across, 197.0f, TunnelHt, 30.0f);
			}
		}
	}

	// 2. The Safe Room: its doors, and the chamber's furniture.
	for (const FSafeDoor& D : SafeDoors())
	{
		const FVector At = O + D.Local;
		const FRotator Rot(0.0f, D.Yaw, 0.0f);
		const FVector Out = Rot.Vector();
		const FVector Side(-Out.Y, Out.X, 0.0f);
		// Frame, a steel door, a green lamp over it, and what it is.
		TimberSet(At + Out * 14.0f, Side, 108.0f, 251.0f, 26.0f);
		Paint(Block(At + Out * 6.0f + FVector(0, 0, 105.0f), FVector(12.0f, 166.0f, 210.0f), Iron, D.Yaw, false), Metal);
		Shape(TEXT("Sphere"), At + Out * 24.0f + FVector(0, 0, 270.0f), FVector(20.0f, 20.0f, 20.0f), FLinearColor(0.2f, 1.0f, 0.4f), FRotator::ZeroRotator, false);
		Light(At + Out * 60.0f + FVector(0, 0, 270.0f), FLinearColor(0.3f, 1.0f, 0.5f), 1500.0f, 600.0f);
		Sign(At + Out * 22.0f + FVector(0, 0, 215.0f), D.Yaw, TEXT("SAFE ROOM"), FColor(150, 255, 170), 26.0f);
		Sign(At + Out * 22.0f + FVector(0, 0, 178.0f), D.Yaw,
			TEXT("E twice: the whole party goes to the Den. CONTINUE THE CRAWL brings you back. Locks when the mountain goes."),
			FColor(235, 230, 220), 12.0f);
	}

	// 3. The miners' canteen (2026-12-03): Lucky Tuesday's level 1 and the back room behind it. A bar along the back wall,
	//    two tables out in the stope, lamps, bottles. Its regulars are spawned by the server (SpawnCanteenDrinkers).
	{
		const FMineCorridor& C = MineCorridors()[0];
		const FVector P = C.Levels[0];
		const FVector Out = FVector(P.X, P.Y, 0.0f).GetSafeNormal();
		const FVector Along(-Out.Y, Out.X, 0.0f);
		const float AlongYaw = Along.Rotation().Yaw;
		const FVector Base = O + FVector(0.0f, 0.0f, P.Z);
		auto At = [&](float Radius, float Lat, float Z) { return Base + Out * Radius + Along * Lat + FVector(0, 0, Z); };
		const TCHAR* Bottle = TEXT("/Game/Cave_Camp/Meshes/SM_bottle.SM_bottle");
		FRandomStream R(4471);

		// The bar: a plank counter, its top, and two shelves of bottles on the wall behind.
		Paint(Block(At(545.0f, 0.0f, 55.0f), FVector(600.0f, 70.0f, 110.0f), Timber, AlongYaw, true), Wood);
		Paint(Block(At(550.0f, 0.0f, 115.0f), FVector(640.0f, 95.0f, 10.0f), Crate, AlongYaw, true), Wood);
		for (float Z : { 160.0f, 215.0f })
		{
			Paint(Block(At(470.0f, 0.0f, Z), FVector(560.0f, 34.0f, 8.0f), Timber, AlongYaw, false), Wood);
			for (float Lat = -250.0f; Lat <= 250.0f; Lat += R.FRandRange(30.0f, 60.0f))
			{
				Prop(Bottle, At(470.0f, Lat, Z + 4.0f), R.FRandRange(0.0f, 360.0f), FVector(0, 0, R.FRandRange(24.0f, 34.0f)));
			}
		}
		// What the regulars are drinking, and what the last ones left.
		for (float Lat : { -150.0f, -110.0f, 170.0f, 205.0f, 20.0f })
		{
			Prop(Bottle, At(560.0f + R.FRandRange(-15.0f, 15.0f), Lat, 120.0f), R.FRandRange(0.0f, 360.0f), FVector(0, 0, 30.0f));
		}
		BarrelReal(At(500.0f, -365.0f, 0.0f), R);
		CratesReal(At(560.0f, 360.0f, 0.0f), AlongYaw, R);
		Sign(At(452.0f, 0.0f, 345.0f), Out.Rotation().Yaw, TEXT("MINERS' CANTEEN"), FColor(255, 200, 110), 30.0f);
		Sign(At(452.0f, 0.0f, 298.0f), Out.Rotation().Yaw, TEXT("NO FIGHTING  -  NO CREDIT  -  NO WAY UP"), FColor(235, 225, 205), 13.0f);
		Light(At(700.0f, 0.0f, 420.0f), FLinearColor(1.0f, 0.58f, 0.28f), 6000.0f, 1100.0f);
		Light(At(600.0f, -250.0f, 250.0f), FLinearColor(1.0f, 0.45f, 0.2f), 2200.0f, 520.0f);
		Light(At(600.0f, 250.0f, 250.0f), FLinearColor(1.0f, 0.45f, 0.2f), 2200.0f, 520.0f);
		Lantern(At(660.0f, -390.0f, 0.0f));

		// Over the way in, readable from the tunnel.
		Sign(At(856.0f, 0.0f, 585.0f), Out.Rotation().Yaw, TEXT("CANTEEN  -  NEUTRAL GROUND"), FColor(255, 214, 120), 18.0f);

		// Two tables out in the stope, stools, and their bottles.
		for (float Lat : { -300.0f, 290.0f })
		{
			const FVector Top = At(1540.0f, Lat, 0.0f);
			Paint(Block(Top + FVector(0, 0, 84.0f), FVector(130.0f, 85.0f, 8.0f), Crate, AlongYaw, true), Wood);
			Paint(Block(Top + FVector(0, 0, 40.0f), FVector(16.0f, 16.0f, 80.0f), Timber, AlongYaw, true), Wood);
			for (float S : { -1.0f, 1.0f })
			{
				Paint(Shape(TEXT("Cylinder"), Top + Along * S * 95.0f + FVector(0, 0, 24.0f), FVector(38.0f, 38.0f, 48.0f), Timber, FRotator::ZeroRotator, true), Wood);
			}
			for (int32 k = 0; k < 3; ++k)
			{
				Prop(Bottle, Top + Along * R.FRandRange(-45.0f, 45.0f) + Out * R.FRandRange(-25.0f, 25.0f) + FVector(0, 0, 89.0f), R.FRandRange(0.0f, 360.0f), FVector(0, 0, 30.0f));
			}
		}
		Lantern(At(1620.0f, -470.0f, 0.0f));
		Lantern(At(1620.0f, 470.0f, 0.0f));
	}
}

// ---- Chests (server) ----------------------------------------------------------------------------------------------------

void ADCCArcadeClimb::SpawnMineLoot()
{
	UWorld* World = GetWorld();
	if (!World || !HasAuthority())
	{
		return;
	}
	const FVector O = GetActorLocation();
	// Cave loot only (2026-12-03): powder boxes in the stopes, campers' packs in the galleries. Deeper gates add more
	// explosives (and the better ones); every drop past the first of each kind is a coin flip, so no two boxes match.
	int32 Placed = 0;
	auto Put = [&](const FVector& Local, float Yaw, UClass* Kind, int32 Depth)
	{
		const FTransform Where(FRotator(0.0f, Yaw, 0.0f), O + Local);
		ADCCLootContainer* Chest = World->SpawnActorDeferred<ADCCLootContainer>(Kind, Where, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Chest)
		{
			return;
		}
		auto Add = [Chest](const TCHAR* Id, float Chance)
		{
			FDCCLootDrop Drop;
			Drop.PickupClass = ADCCPickup_Equipment::StaticClass();
			Drop.EquipmentItemId = Id;
			Drop.Chance = Chance;
			Chest->LootTable.Add(Drop);
		};
		if (Depth >= 1)
		{
			Add(TEXT("DynamiteBundledSingle"), 0.6f);
			Add(TEXT("PipeBombHardwareSpecial"), 0.35f);
		}
		if (Depth >= 2)
		{
			Add(TEXT("GoblinBombProbablyStable"), 0.3f);
			Add(TEXT("DemolitionChargeUnion"), 0.15f);
		}
		Chest->FinishSpawning(Where);
		++Placed;
	};
	for (const FMineCorridor& C : MineCorridors())
	{
		// One in the back of every flat level's stope. The deeper the gate, the better the box.
		for (int32 k = 0; k + 1 < C.Levels.Num(); ++k)
		{
			const FVector P = C.Levels[k];
			const FVector Dir = FVector(P.X, P.Y, 0.0f).GetSafeNormal();
			const FVector At = P + Dir * (DCCMineDress::HalfW + C.StopeOut - 55.0f) + FVector(0, 0, 4.0f);
			Put(At, (-Dir).Rotation().Yaw, ADCCLootContainer_PowderBox::StaticClass(), C.Gate + k / 2);
		}
		// And a pack at the back of every gallery.
		for (int32 g = 0; g < C.Galleries.Num(); ++g)
		{
			const FVector In = C.GalleryIn[g];
			Put(C.Galleries[g] + In * 120.0f + FVector(0, 0, 4.0f), (-In).Rotation().Yaw, ADCCLootContainer_CampersPack::StaticClass(), g / 2);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Mine] %d chests placed"), Placed);
}

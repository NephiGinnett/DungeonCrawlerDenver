// The mine inside the Mountain (2026-11-29, Zoe: "start on the interior mine spaces next. They should all feed into the
// central shaft"). Plan: NARROW_THE_BASE.md, "The central corridor" and "Entry height sets the difficulty".
//
// Behind each gate on the face toward Fort Tiner, an adit runs into the rock and joins a square spiral round the
// central shaft. Each flat side of the spiral is a LEVEL (with a stope, a wider, taller room, in its middle); a ramp
// (a decline) drops to the next level on the following side. The last level ends at a CAGE STOP: a landing on the
// shaft behind a gate. Every corridor feeds the same shaft, and the one cage (bottom of this file) docks at every stop
// on its way up.
//
//   Lucky Tuesday Adit (25%)  4 levels, the long way round (a 24 m spiral, 6 m drops), floods last
//   High Camp (50%)           3 levels (13 m spiral, 4.5 m drops)
//   Upper Workings (75%)      2 levels, floods first
//
// The rock round each corridor is rebuilt as blocks (BuildMine), at most 6 m a side so the cliff texture repeats at
// rock scale. BuildMountain hollows the rest of the mountain round the shaft as before.

#include "Arcade/DCCArcadeGames.h"
#include "Characters/DCCEnemyCharacter_Cave.h"
#include "Characters/DCCCharacterBase.h"
#include "Arcade/DCCWalletComponent.h"
#include "Combat/DCCGameState.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Characters/DCCEnemyCharacter.h"
#include "Characters/DCCEnemyCharacter_Unified.h"
#include "Characters/DCCEnemyCharacter_DeadAir.h"
#include "Characters/DCCEnemyCharacter_Corporate.h"
#include "Characters/DCCAllyCharacters.h"
#include "Characters/DCCRivalLook.h"
#include "Characters/DCCRivalDeeds.h"
#include "Stats/DCCStatsComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Rooms/DCCClimbPoint.h"
#include "Session/DCCProfile.h"
#include "Dialogue/DCCVoiceLines.h"
#include "UI/DCCHUD.h"
#include "Camera/PlayerCameraManager.h"
#include "EngineUtils.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace DCCCage { bool Seated(const ADCCCharacterBase* Body); } // defined with the cage, lower down

namespace DCCMineArt
{
	constexpr float HalfW = 200.0f;        // tunnels are 4 m wide
	constexpr float TunnelHt = 450.0f;     // and 4.5 m high
	constexpr float StopeHt = 650.0f;      // stopes and stations are 6.5 m high
	constexpr float Shaft = 200.0f;        // the central shaft's half width (DCCArcadeGames.cpp: ShaftHalf)
	constexpr float BlockCap = 600.0f;     // the biggest rock block, so the texture repeats at rock scale
	const TCHAR* CliffMat = TEXT("/Game/Legendary_Forge/Materials/Mi_rock_cliff_02");
	const TCHAR* Wood = TEXT("/Game/Cave_Camp/Materials/MI_table");
	const TCHAR* Ground = TEXT("/Game/Legendary_Forge/Materials/MI_ground");
	const TCHAR* Metal = TEXT("/Game/Ice_Station/Materials/MI_trim_2_metal");
	const FLinearColor Rock(0.32f, 0.29f, 0.26f);
	const FLinearColor Timber(0.15f, 0.09f, 0.045f);
}

namespace
{
	using FBoxL = ADCCArcadeClimb::FMineBox;

	FBoxL SegmentBox(const FVector2D& A, const FVector2D& B, float Z, float Height)
	{
		using namespace DCCMineArt;
		return { FVector(FMath::Min(A.X, B.X) - HalfW, FMath::Min(A.Y, B.Y) - HalfW, Z),
				 FVector(FMath::Max(A.X, B.X) + HalfW, FMath::Max(A.Y, B.Y) + HalfW, Z + Height) };
	}

	FBoxL Around(const FVector2D& P, const FVector2D& Along, const FVector2D& Out, float AlongHalf, float InDepth, float OutDepth,
		float Z, float Height)
	{
		const FVector2D C0 = P - Along * AlongHalf - Out * InDepth;
		const FVector2D C1 = P + Along * AlongHalf + Out * OutDepth;
		return { FVector(FMath::Min(C0.X, C1.X), FMath::Min(C0.Y, C1.Y), Z), FVector(FMath::Max(C0.X, C1.X), FMath::Max(C0.Y, C1.Y), Z + Height) };
	}

	/**
	 * One corridor: an adit from the face at Z0 to the spiral's east side, half that side north to its corner, then
	 * round anticlockwise (north, west, south, east, ...): a flat side per level, a ramp side between levels. The last
	 * level runs half a side, then a stub turns in to the shaft and widens into the cage stop.
	 */
	ADCCArcadeClimb::FMineCorridor MakeCorridor(int32 Gate, const TCHAR* Name, float Z0, int32 Levels, float R, float Drop,
		float FaceHalf, float StopeLen, float StopeIn, float StopeOut)
	{
		using namespace DCCMineArt;
		ADCCArcadeClimb::FMineCorridor C;
		C.Gate = Gate;
		C.Name = Name;
		C.Portal = FVector(FaceHalf, 0.0f, Z0);
		C.StopeOut = StopeOut;
		C.StopeIn = StopeIn;
		const FVector2D Corner[4] = { { R, R }, { -R, R }, { -R, -R }, { R, -R } };

		// The walking line foes follow: in from the mouth, then each corner, ramp end and the stop.
		C.Spine.Add(FVector(FaceHalf - 150.0f, 0.0f, Z0));
		C.Spine.Add(FVector(R, 0.0f, Z0));
		C.Spine.Add(FVector(Corner[0], Z0));

		// The adit, carved a little past the face so the mouth is open.
		C.Carve.Add({ FVector(R - HalfW, -HalfW, Z0), FVector(FaceHalf + 80.0f, HalfW, Z0 + TunnelHt) });
		// Half the east side, up to the first corner.
		C.Carve.Add(SegmentBox(FVector2D(R, 0.0f), Corner[0], Z0, TunnelHt));

		float Z = Z0;
		int32 Side = 0;
		for (int32 Level = 0; Level < Levels; ++Level)
		{
			const FVector2D A = Corner[Side % 4], B = Corner[(Side + 1) % 4];
			const FVector2D Along = (B - A).GetSafeNormal();
			const FVector2D Mid = (A + B) * 0.5f;
			const FVector2D Out = Mid.GetSafeNormal();
			if (Level < Levels - 1)
			{
				// A level: the whole side, its stope in the middle.
				C.Carve.Add(SegmentBox(A, B, Z, TunnelHt));
				C.Carve.Add(Around(Mid, Along, Out, StopeLen * 0.5f, HalfW + StopeIn, HalfW + StopeOut, Z, StopeHt));
				C.Levels.Add(FVector(Mid, Z));
				C.Spine.Add(FVector(B, Z));

				// Side branches (2026-12-03, Zoe: "Make cave entrances have a few different branches"): a short drift in
				// from the level's inner wall either side of the stope, ending in a dead-end gallery. Only where the
				// spiral leaves room between it and the shaft (the wide lower block; the upper gates are too tight).
				const float Wall = R - HalfW;
				if (Wall >= 900.0f) // the gallery stays clear of the shaft: it sits 520+ cm to one side of it
				{
					for (float SideSign : { -1.0f, 1.0f })
					{
						const float Ac = SideSign * 740.0f;
						auto Rect = [&](float A0, float A1, float D0, float D1, float Height)
						{
							const FVector2D P0 = Along * A0 + Out * D0, P1 = Along * A1 + Out * D1;
							return FBoxL{ FVector(FMath::Min(P0.X, P1.X), FMath::Min(P0.Y, P1.Y), Z),
								FVector(FMath::Max(P0.X, P1.X), FMath::Max(P0.Y, P1.Y), Z + Height) };
						};
						C.Carve.Add(Rect(Ac - 200.0f, Ac + 200.0f, Wall - 440.0f, Wall + 40.0f, TunnelHt));      // the drift
						C.Carve.Add(Rect(Ac - 220.0f, Ac + 220.0f, Wall - 740.0f, Wall - 380.0f, TunnelHt + 60.0f)); // the gallery
						C.Galleries.Add(FVector(Along * Ac + Out * (Wall - 560.0f), Z));
						C.GalleryIn.Add(FVector(-Out, 0.0f));
					}
				}
				++Side;

				// A ramp down the next side, between its corner squares (those belong to the flat sides). Carved as six
				// steps of headroom over the slope, so a tunnel crossing above or below keeps its rock.
				const FVector2D RA = Corner[Side % 4], RB = Corner[(Side + 1) % 4];
				const FVector2D RD = (RB - RA).GetSafeNormal();
				const float Len = (RB - RA).Size();
				const float S0 = HalfW, S1 = Len - HalfW;
				auto Surface = [&](float S) { return Z - Drop * (S - S0) / (S1 - S0); };
				constexpr int32 Steps = 6;
				for (int32 i = 0; i < Steps; ++i)
				{
					const float Sa = S0 + (S1 - S0) * i / Steps, Sb = S0 + (S1 - S0) * (i + 1) / Steps;
					const FVector2D Pa = RA + RD * Sa, Pb = RA + RD * Sb;
					FBoxL Box = SegmentBox(Pa, Pb, Surface(Sb) - 40.0f, Surface(Sa) - Surface(Sb) + 40.0f + TunnelHt);
					// SegmentBox pads both ends by HalfW; trim that along the ramp so the steps do not reach the corners.
					if (FMath::Abs(RD.X) > 0.5f) { Box.Min.X = FMath::Min(Pa.X, Pb.X); Box.Max.X = FMath::Max(Pa.X, Pb.X); }
					else { Box.Min.Y = FMath::Min(Pa.Y, Pb.Y); Box.Max.Y = FMath::Max(Pa.Y, Pb.Y); }
					Box.bFloor = false;
					C.Carve.Add(Box);
				}
				C.Ramps.Add({ FVector(RA + RD * S1, Z - Drop), FVector(RA + RD * S0, Z), HalfW * 2.0f });
				C.Spine.Add(FVector(RA + RD * S0, Z));
				C.Spine.Add(FVector(RA + RD * S1, Z - Drop));
				C.Spine.Add(FVector(RB, Z - Drop));
				Z -= Drop;
				++Side;
			}
			else
			{
				// The last level: half the side, then in to the shaft, and the cage stop there.
				C.Carve.Add(SegmentBox(A, Mid, Z, TunnelHt));
				// In to the shaft's wall and no further (a floor tile must not hang in the shaft).
				const FVector2D Across(-Out.Y, Out.X);
				const FVector2D S0 = Out * Shaft - Across * HalfW, S1 = Mid + Out * HalfW + Across * HalfW;
				C.Carve.Add({ FVector(FMath::Min(S0.X, S1.X), FMath::Min(S0.Y, S1.Y), Z), FVector(FMath::Max(S0.X, S1.X), FMath::Max(S0.Y, S1.Y), Z + TunnelHt) });
				C.Carve.Add(Around(Out * Shaft, Along, Out, 400.0f, 0.0f, 500.0f, Z, StopeHt));
				C.Levels.Add(FVector(Mid, Z));
				C.Station = FVector(Out * (Shaft + 250.0f), Z);
				C.Spine.Add(FVector(Mid, Z));
				C.Spine.Add(C.Station);
				C.StationOut = FVector(Out, 0.0f);
			}
		}
		float Lo = TNumericLimits<float>::Max(), Hi = -TNumericLimits<float>::Max();
		for (const FBoxL& Box : C.Carve)
		{
			Lo = FMath::Min(Lo, Box.Min.Z);
			Hi = FMath::Max(Hi, Box.Max.Z);
		}
		C.BandMin = Lo - 150.0f;
		C.BandMax = Hi + 150.0f;
		return C;
	}
}

const TArray<ADCCArcadeClimb::FMineCorridor>& ADCCArcadeClimb::MineCorridors()
{
	// Gates as GatePad numbers them: 0 Lucky Tuesday (25%), 1 High Camp (50%), 2 Upper Workings (75%). The two upper
	// ones are on the narrow block (22 m across), so their spiral is small and their stopes widen only a little.
	static const TArray<FMineCorridor> Corridors = []()
	{
		TArray<FMineCorridor> Out;
		Out.Add(MakeCorridor(0, TEXT("LUCKY TUESDAY ADIT"), TopZ * 0.25f, 4, 1200.0f, 600.0f, WideHalf, 1000.0f, 150.0f, 300.0f));
		// The canteen's back room (2026-12-03): carved in behind level 1's stope, toward the shaft, between its galleries.
		{
			ADCCArcadeClimb::FMineCorridor& Lucky = Out.Last();
			const FVector P = Lucky.Levels[0];
			const FVector2D OutDir = FVector2D(P.X, P.Y).GetSafeNormal();
			const FVector2D Along(-OutDir.Y, OutDir.X);
			const float R = FVector2D(P.X, P.Y).Size();
			Lucky.Carve.Add(Around(FVector2D(P.X, P.Y), Along, OutDir, 400.0f, R - 450.0f, -(R - 900.0f) , P.Z, 520.0f));
		}
		Out.Add(MakeCorridor(1, TEXT("HIGH CAMP"), MidZ + 40.0f, 3, 650.0f, 450.0f, NarrowHalf, 800.0f, 125.0f, 125.0f));
		Out.Add(MakeCorridor(2, TEXT("UPPER WORKINGS"), TopZ * 0.75f, 2, 650.0f, 450.0f, NarrowHalf, 800.0f, 125.0f, 125.0f));
		return Out;
	}();
	return Corridors;
}

bool ADCCArcadeClimb::IsInMine(const FVector& WorldPoint) const
{
	const FVector L = WorldPoint - GetActorLocation();
	for (const FMineCorridor& C : MineCorridors())
	{
		if (L.Z < C.BandMin || L.Z > C.BandMax)
		{
			continue;
		}
		for (const FMineBox& B : C.Carve)
		{
			if (L.X > B.Min.X - 50.0f && L.X < B.Max.X + 50.0f && L.Y > B.Min.Y - 50.0f && L.Y < B.Max.Y + 50.0f && L.Z > B.Min.Z - 120.0f && L.Z < B.Max.Z + 50.0f)
			{
				return true;
			}
		}
	}
	return false;
}

void ADCCArcadeClimb::BuildMine()
{
	using namespace DCCMineArt;
	const FVector O = GetActorLocation();
	int32 Blocks = 0;

	for (const FMineCorridor& C : MineCorridors())
	{
		const int32 RockMark = LocalMark();
		// 1. The rock: the band's slab of mountain minus the shaft and the carved boxes. Cut into horizontal slices
		//    wherever any box starts or stops; in each slice, merge solid cells into rectangles; stack rectangles that
		//    repeat in the slice above into one taller block.
		TArray<float> Zs = { C.BandMin, C.BandMax };
		if (MidZ > C.BandMin && MidZ < C.BandMax) { Zs.Add(MidZ); }
		for (const FMineBox& B : C.Carve)
		{
			Zs.Add(FMath::Clamp(B.Min.Z, C.BandMin, C.BandMax));
			Zs.Add(FMath::Clamp(B.Max.Z, C.BandMin, C.BandMax));
		}
		Zs.Sort();
		struct FRect { float X0, Y0, X1, Y1; bool operator==(const FRect& O2) const { return X0 == O2.X0 && Y0 == O2.Y0 && X1 == O2.X1 && Y1 == O2.Y1; } };
		TArray<TPair<FRect, float>> Open; // rectangles carried up from below, and the Z each started at
		auto Emit = [&](const FRect& Rc, float Z0, float Z1)
		{
			// Split anything bigger than BlockCap so the texture keeps its scale.
			const int32 Nx = FMath::Max(1, FMath::CeilToInt((Rc.X1 - Rc.X0) / BlockCap));
			const int32 Ny = FMath::Max(1, FMath::CeilToInt((Rc.Y1 - Rc.Y0) / BlockCap));
			const int32 Nz = FMath::Max(1, FMath::CeilToInt((Z1 - Z0) / BlockCap));
			const FVector Size((Rc.X1 - Rc.X0) / Nx, (Rc.Y1 - Rc.Y0) / Ny, (Z1 - Z0) / Nz);
			for (int32 i = 0; i < Nx; ++i)
				for (int32 j = 0; j < Ny; ++j)
					for (int32 k = 0; k < Nz; ++k)
					{
						const FVector Center = O + FVector(Rc.X0 + Size.X * (i + 0.5f), Rc.Y0 + Size.Y * (j + 0.5f), Z0 + Size.Z * (k + 0.5f));
						Paint(Block(Center, Size, Rock), CliffMat);
						++Blocks;
					}
		};
		for (int32 s = 0; s + 1 < Zs.Num(); ++s)
		{
			const float Za = Zs[s], Zb = Zs[s + 1];
			if (Zb - Za < 1.0f)
			{
				continue;
			}
			const float Zm = (Za + Zb) * 0.5f;
			const float Half = HalfWidthAt(Zm);
			TArray<const FMineBox*> Here;
			for (const FMineBox& B : C.Carve)
			{
				if (B.Min.Z < Zm && B.Max.Z > Zm) { Here.Add(&B); }
			}
			TArray<float> Xs = { -Half, Half, -Shaft, Shaft }, Ys = { -Half, Half, -Shaft, Shaft };
			for (const FMineBox* B : Here)
			{
				Xs.Add(FMath::Clamp(B->Min.X, -Half, Half)); Xs.Add(FMath::Clamp(B->Max.X, -Half, Half));
				Ys.Add(FMath::Clamp(B->Min.Y, -Half, Half)); Ys.Add(FMath::Clamp(B->Max.Y, -Half, Half));
			}
			auto Unique = [](TArray<float>& V) { V.Sort(); for (int32 i = V.Num() - 1; i > 0; --i) { if (V[i] - V[i - 1] < 0.5f) { V.RemoveAt(i); } } };
			Unique(Xs);
			Unique(Ys);
			const int32 NX = Xs.Num() - 1, NY = Ys.Num() - 1;
			TArray<uint8> Solid;
			Solid.SetNumZeroed(NX * NY);
			for (int32 i = 0; i < NX; ++i)
				for (int32 j = 0; j < NY; ++j)
				{
					const float Cx = (Xs[i] + Xs[i + 1]) * 0.5f, Cy = (Ys[j] + Ys[j + 1]) * 0.5f;
					bool bRock = FMath::Abs(Cx) < Half && FMath::Abs(Cy) < Half && !(FMath::Abs(Cx) < Shaft && FMath::Abs(Cy) < Shaft);
					for (const FMineBox* B : Here)
					{
						if (bRock && Cx > B->Min.X && Cx < B->Max.X && Cy > B->Min.Y && Cy < B->Max.Y) { bRock = false; }
					}
					Solid[i * NY + j] = bRock ? 1 : 0;
				}
			// Greedy rectangles: run along Y, then grow along X while the whole run is solid.
			TArray<FRect> Rects;
			for (int32 i = 0; i < NX; ++i)
				for (int32 j = 0; j < NY; ++j)
				{
					if (!Solid[i * NY + j]) { continue; }
					int32 j1 = j;
					while (j1 + 1 < NY && Solid[i * NY + j1 + 1]) { ++j1; }
					int32 i1 = i;
					for (bool bGrow = true; bGrow && i1 + 1 < NX;)
					{
						for (int32 jj = j; jj <= j1; ++jj) { if (!Solid[(i1 + 1) * NY + jj]) { bGrow = false; break; } }
						if (bGrow) { ++i1; }
					}
					for (int32 ii = i; ii <= i1; ++ii) for (int32 jj = j; jj <= j1; ++jj) { Solid[ii * NY + jj] = 0; }
					Rects.Add({ Xs[i], Ys[j], Xs[i1 + 1], Ys[j1 + 1] });
				}
			// Carry on the ones that continue from below; close the rest.
			TArray<TPair<FRect, float>> Next;
			for (const FRect& Rc : Rects)
			{
				const int32 Found = Open.IndexOfByPredicate([&Rc](const TPair<FRect, float>& P) { return P.Key == Rc; });
				Next.Add({ Rc, Found != INDEX_NONE ? Open[Found].Value : Za });
				if (Found != INDEX_NONE) { Open.RemoveAt(Found); }
			}
			for (const TPair<FRect, float>& P : Open) { Emit(P.Key, P.Value, Za); }
			Open = MoveTemp(Next);
		}
		for (const TPair<FRect, float>& P : Open) { Emit(P.Key, P.Value, C.BandMax); }

		CastShadowsSince(RockMark); // the rock keeps the sun out of the tunnels

		// The tunnels are dark except near their lamps (2026-11-30, Zoe: "The hallways down can be darker too except near the
		// lights. Just not too dark to see").
		for (const FMineBox& B : C.Carve)
		{
			GloomPinned(FBox(O + B.Min - FVector(60.0f), O + B.Max + FVector(60.0f)), 1, 1.6f, 0.7f, 2.0f);
		}

		// 2. Floors: ground tiles 3 m square over every floor (a big rock block stretches its texture into spots), each
		//    box a hair higher than the last so overlapping floors do not flicker.
		for (int32 i = 0; i < C.Carve.Num(); ++i)
		{
			const FMineBox& B = C.Carve[i];
			if (!B.bFloor)
			{
				continue;
			}
			const FVector Size(B.Max.X - B.Min.X, B.Max.Y - B.Min.Y, 2.0f);
			TiledBlock(O + FVector((B.Min.X + B.Max.X) * 0.5f, (B.Min.Y + B.Max.Y) * 0.5f, B.Min.Z + 1.0f + i * 0.2f), Size, Rock, Ground, 300.0f, false);
		}

		// 3. Ramps: slabs whose top runs from one level's floor down to the next, in 3 m pieces for the same reason.
		for (const FMineRamp& R : C.Ramps)
		{
			const FVector Up = R.High - R.Low;
			const FRotator Rot = Up.Rotation();
			const FVector Normal = Rot.RotateVector(FVector::UpVector);
			const int32 Pieces = FMath::Max(1, FMath::CeilToInt(Up.Size() / 300.0f));
			for (int32 k = 0; k < Pieces; ++k)
			{
				const FVector At = R.Low + Up * ((k + 0.5f) / Pieces);
				Paint(Shape(TEXT("Cube"), O + At - Normal * 25.0f, FVector(Up.Size() / Pieces + 30.0f, R.Width, 50.0f), Rock, Rot, true), Ground);
			}
			Light(O + (R.Low + R.High) * 0.5f + FVector(0, 0, 330.0f), FLinearColor(1.0f, 0.62f, 0.32f), 2500.0f, 1300.0f);
		}

		// 4. Dressing. The mouth: a timber frame on the face, the name over it, and a lamp just inside.
		const FVector Mouth = O + C.Portal;
		for (float Side : { -1.0f, 1.0f })
		{
			Paint(Block(Mouth + FVector(25.0f, Side * 225.0f, TunnelHt * 0.5f + 10.0f), FVector(40, 40, TunnelHt + 20.0f), Timber, 0.0f, false), Wood);
		}
		Paint(Block(Mouth + FVector(25.0f, 0.0f, TunnelHt + 30.0f), FVector(50, 520, 45), Timber, 0.0f, false), Wood);
		Sign(Mouth + FVector(-150.0f, 0.0f, 330.0f), 0.0f, FString::Printf(TEXT("%d LEVEL%s TO THE JUNCTION"), C.Levels.Num(), C.Levels.Num() == 1 ? TEXT("") : TEXT("S")),
			FColor(235, 220, 190), 18.0f);
		Light(Mouth + FVector(-250.0f, 0.0f, 360.0f), FLinearColor(1.0f, 0.62f, 0.32f), 3000.0f, 1200.0f);

		// Each level: a lamp in its stope, timber sets either side, and a board on the outer wall.
		for (int32 k = 0; k < C.Levels.Num(); ++k)
		{
			const FVector P = O + C.Levels[k];
			const FVector Out = FVector(C.Levels[k].X, C.Levels[k].Y, 0.0f).GetSafeNormal();
			const FVector Along(-Out.Y, Out.X, 0.0f);
			const bool bLast = k == C.Levels.Num() - 1;
			Light(P + FVector(0, 0, bLast ? 380.0f : 500.0f), FLinearColor(1.0f, 0.6f, 0.3f), 3500.0f, 1600.0f);
			if (bLast)
			{
				continue; // the last level is the walk in to the cage stop
			}
			Sign(P + Out * (HalfW + C.StopeOut - 15.0f) + FVector(0, 0, 330.0f), (-Out).Rotation().Yaw,
				FString::Printf(TEXT("LEVEL %d"), k + 1), FColor(255, 214, 120), 26.0f);
			for (float Side : { -1.0f, 1.0f })
			{
				const FVector Set = P + Along * Side * 520.0f;
				for (float Wall : { -1.0f, 1.0f })
				{
					Paint(Block(Set + Out * Wall * (HalfW - 25.0f) + FVector(0, 0, TunnelHt * 0.5f), FVector(34, 34, TunnelHt), Timber, 0.0f, false), Wood);
				}
				Paint(Block(Set + FVector(0, 0, TunnelHt - 25.0f), FVector(FMath::Abs(Out.X) * HalfW * 2.0f + 40.0f, FMath::Abs(Out.Y) * HalfW * 2.0f + 40.0f, 40.0f), Timber, 0.0f, false), Wood);
			}
		}

		// The cage stop: a gate of bars on the shaft (open only while the cage is there), a lamp and the board.
		{
			const FVector S = O + C.Station;
			const FVector Out = C.StationOut;
			const FVector Along(-Out.Y, Out.X, 0.0f);
			const FVector Edge = O + FVector(Out.X * Shaft, Out.Y * Shaft, C.Station.Z) + Out * 12.0f;
			for (float A = -HalfW + 25.0f; A <= HalfW - 24.0f; A += 50.0f)
			{
				AActor* Bar = Block(Edge + Along * A + FVector(0, 0, TunnelHt * 0.5f), FVector(10, 10, TunnelHt), FLinearColor(0.3f, 0.3f, 0.32f));
				Paint(Bar, Metal);
				StopGateParts[C.Gate].Add(Bar);
			}
			for (float H : { 120.0f, TunnelHt - 20.0f })
			{
				AActor* Rail = Block(Edge + FVector(0, 0, H), FVector(FMath::Abs(Along.X) * HalfW * 2.0f + 14.0f, FMath::Abs(Along.Y) * HalfW * 2.0f + 14.0f, 14.0f),
					FLinearColor(0.3f, 0.3f, 0.32f));
				Paint(Rail, Metal);
				StopGateParts[C.Gate].Add(Rail);
			}
			Sign(S + Out * 230.0f + FVector(0, 0, 470.0f), (-Out).Rotation().Yaw, TEXT("CAGE STOP"), FColor(255, 214, 120), 26.0f);
			Sign(S + Out * 230.0f + FVector(0, 0, 420.0f), (-Out).Rotation().Yaw, TEXT("Opens when the cage comes up. Six to a cage. Up to the summit, then down."),
				FColor(235, 230, 220), 14.0f);
			Light(S + FVector(0, 0, 560.0f), FLinearColor(1.0f, 0.7f, 0.4f), 4000.0f, 1500.0f);
		}
	}

	// The cage's bars: posts round the car's edge every 50 cm and a rail on top. They ride with the car (ClientTickCage)
	// and are only there on the drop.
	{
		const float E = Shaft - 14.0f;
		auto Post = [&](const FVector& Off, const FVector& Size)
		{
			AActor* Part = Block(O + Off + FVector(0, 0, TopZ), Size, FLinearColor(0.28f, 0.28f, 0.3f));
			Paint(Part, Metal);
			CageBarParts.Add(Part);
			CageBarOffsets.Add(Off);
		};
		for (float A = -E; A <= E + 1.0f; A += 50.0f)
		{
			Post(FVector(E, A, 150.0f), FVector(8, 8, 300));
			Post(FVector(-E, A, 150.0f), FVector(8, 8, 300));
			Post(FVector(A, E, 150.0f), FVector(8, 8, 300));
			Post(FVector(A, -E, 150.0f), FVector(8, 8, 300));
		}
		for (float Sgn : { -1.0f, 1.0f })
		{
			Post(FVector(Sgn * E, 0.0f, 300.0f), FVector(10, E * 2.0f + 10.0f, 10));
			Post(FVector(0.0f, Sgn * E, 300.0f), FVector(E * 2.0f + 10.0f, 10, 10));
		}
	}

	BuildMineDressing();
	UE_LOG(LogTemp, Log, TEXT("[DCC Mine] built %d corridors, %d rock blocks"), MineCorridors().Num(), Blocks);
}

bool ADCCArcadeClimb::PortalOverlaps(int32 Face, float Z0, float Z1, float Lat0, float Lat1) const
{
	if ((Face & 3) != 0)
	{
		return false; // the gates are all on the face toward the fort
	}
	for (const FMineCorridor& C : MineCorridors())
	{
		const float PZ0 = C.Portal.Z - 40.0f, PZ1 = C.Portal.Z + DCCMineArt::TunnelHt + 80.0f;
		if (Z1 > PZ0 && Z0 < PZ1 && Lat1 > -DCCMineArt::HalfW - 60.0f && Lat0 < DCCMineArt::HalfW + 60.0f)
		{
			return true;
		}
	}
	return false;
}

int32 ADCCArcadeClimb::MineCorridorAt(const FVector& Local) const
{
	const float Out = FMath::Max(FMath::Abs(Local.X), FMath::Abs(Local.Y));
	if (FMath::Abs(Local.X) < DCCMineArt::Shaft && FMath::Abs(Local.Y) < DCCMineArt::Shaft)
	{
		return -1; // in the shaft itself
	}
	for (const FMineCorridor& C : MineCorridors())
	{
		if (Local.Z >= C.BandMin && Local.Z <= C.BandMax && Out < HalfWidthAt(Local.Z) - 30.0f)
		{
			return C.Gate;
		}
	}
	return -1;
}

// The mine floods from its mouths inward (2026-11-29, Zoe: "after the lava reaches the correct height, it begins to slowly
// fill the mountain starting at the gate entrances, to simulate needing to move deeper into the mountain before you're
// caught"). The outside front comes down the mountain (LavaZ); when it reaches a gate's mouth, lava starts along that
// corridor's route at MineLavaCreep, a walking crawler outpaces it easily, and a corridor is lost when it reaches the cage
// stop. With the route lengths that is Upper Workings about 2:40 after the button, High Camp 4:20, Lucky Tuesday 8:15.
namespace
{
	constexpr float MineLavaCreep = 60.0f; // cm/s along the route
}

float ADCCArcadeClimb::MineRouteLength(int32 Gate)
{
	if (!MineCorridors().IsValidIndex(Gate))
	{
		return 0.0f;
	}
	const TArray<FVector>& Spine = MineCorridors()[Gate].Spine;
	float Len = 0.0f;
	for (int32 i = 0; i + 1 < Spine.Num(); ++i)
	{
		Len += FVector::Dist(Spine[i], Spine[i + 1]);
	}
	return Len;
}

float ADCCArcadeClimb::GateLavaArrives(int32 Gate) const
{
	if (!MineCorridors().IsValidIndex(Gate))
	{
		return 0.0f;
	}
	// LavaZ: held at the summit for 30 s, then down at TopZ * 0.75 per 165 s. It is in when it is halfway up the mouth.
	const float Speed = TopZ * 0.75f / 165.0f;
	const float MouthZ = MineCorridors()[Gate].Portal.Z + 200.0f;
	return 30.0f + FMath::Max(0.0f, TopZ - MouthZ) / Speed;
}

float ADCCArcadeClimb::GateFloodSeconds(int32 Gate) const
{
	return GateLavaArrives(Gate) + MineRouteLength(Gate) / MineLavaCreep;
}

float ADCCArcadeClimb::MineLavaS(int32 Gate) const
{
	if (!IsErupting() || !MineCorridors().IsValidIndex(Gate))
	{
		return -1.0f;
	}
	const float In = float(ServerTime() - ButtonPressedAt) - GateLavaArrives(Gate);
	return In < 0.0f ? -1.0f : In * MineLavaCreep;
}

bool ADCCArcadeClimb::MineLavaAt(int32 Gate, const FVector& Local) const
{
	const float LavaS = MineLavaS(Gate);
	return LavaS >= 0.0f && MineSpineS(Gate, Local) <= LavaS;
}

// ---- The miners' canteen (2026-12-03) ------------------------------------------------------------------------------------
// Lucky Tuesday's level 1: the stope the tunnel runs through, and the back room carved behind it. Neutral ground. The house
// rule is painted over the bar and the System honours it, right up until the lava comes in, which it does not argue with.

FBox ADCCArcadeClimb::CanteenBox()
{
	static const FBox Box = []()
	{
		const FMineCorridor& C = MineCorridors()[0];
		const FVector P = C.Levels[0];
		const FVector2D Out = FVector2D(P.X, P.Y).GetSafeNormal();
		const FVector2D Along(-Out.Y, Out.X);
		const float R = FVector2D(P.X, P.Y).Size();
		const FVector2D Mid(P.X, P.Y);
		const FVector2D A = Mid - Along * 500.0f + Out * (450.0f - R);
		const FVector2D B = Mid + Along * 500.0f + Out * (DCCMineArt::HalfW + C.StopeOut);
		return FBox(FVector(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y), P.Z - 80.0f), FVector(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y), P.Z + DCCMineArt::StopeHt));
	}();
	return Box;
}

bool ADCCArcadeClimb::InCanteen(const FVector& Local) const
{
	return CanteenBox().IsInsideOrOn(Local);
}

bool ADCCArcadeClimb::IsHarmlessAt(const FVector& World) const
{
	const UWorld* W = GetWorld();
	const TCHAR* Run = W ? W->URL.GetOption(TEXT("Mountain="), nullptr) : nullptr;
	if (!Run || Run[0] == 0)
	{
		return Super::IsHarmlessAt(World);
	}
	const FVector Local = World - GetActorLocation();
	// Neutral until the lava gets there. The mountain does not observe house rules.
	return (InCanteen(Local) && !MineLavaAt(0, Local)) || Super::IsHarmlessAt(World);
}

namespace DCCCanteen
{
	struct FDrinker
	{
		const TCHAR* Name;
		const TCHAR* Tag;   // under their name
		int32 Seed;
		int32 Role;         // DCCRivalLook::ClassForRole
		float AlongOff;     // where they stand, along the level
		float Radius;       // and how far out from the shaft
		bool bAtBar;        // facing the bar (in toward the shaft), or a table (out)
	};
	// Four who stopped here. Original people, in the books' spirit.
	const FDrinker Drinkers[] = {
		{ TEXT("Rhonda Vail"),    TEXT("Third round. Not counting."),       40411, 0, -150.0f, 790.0f, true },
		{ TEXT("Deshawn Pruitt"), TEXT("Thinks it's a TV set."),            51973, 1,  170.0f, 790.0f, true },
		{ TEXT("Old Mags"),       TEXT("Has seen the cage go up. Twice."),  60029, 2, -300.0f, 1450.0f, false },
		{ TEXT("Tobiah Kring"),   TEXT("Waiting for the producers."),       72617, 0,  290.0f, 1450.0f, false },
	};
}

void ADCCArcadeClimb::SpawnCanteenDrinkers()
{
	UWorld* World = GetWorld();
	if (!World || !HasAuthority() || CanteenSeats.Num() > 0)
	{
		return;
	}
	const FMineCorridor& C = MineCorridors()[0];
	const FVector P = C.Levels[0];
	const FVector Out = FVector(P.X, P.Y, 0.0f).GetSafeNormal();
	const FVector Along(-Out.Y, Out.X, 0.0f);
	const FVector Base(0.0f, 0.0f, P.Z);
	// Not the HockeyWings class: standing still at the bar, its body drew a good half metre above where it stood.
	UClass* Bodies[] = {
		ADCCAlly_DiceWinged::StaticClass(),
		ADCCAlly_OfficeAirplane::StaticClass(),
		ADCCAlly_ArmsOut::StaticClass(),
		ADCCAlly_OfficeAirplane::StaticClass(),
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(DCCCanteen::Drinkers); ++i)
	{
		const DCCCanteen::FDrinker& D = DCCCanteen::Drinkers[i];
		const FVector Local = Base + Out * D.Radius + Along * D.AlongOff;
		const float Yaw = (D.bAtBar ? -Out : Out).Rotation().Yaw;
		const FTransform Where(FRotator(0.0f, Yaw, 0.0f), GetActorLocation() + Local + FVector(0, 0, 100.0f));
		ADCCEnemyCharacter* Body = World->SpawnActorDeferred<ADCCEnemyCharacter>(Bodies[i % UE_ARRAY_COUNT(Bodies)], Where, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (!Body)
		{
			continue;
		}
		Body->bIsAlly = false;
		Body->bRivalHostile = false;
		Body->bSiegeMarch = true;
		Body->bSiegeFight = false;
		Body->AggroRadius = 0.0f;
		Body->LeashRadius = 200.0f;
		Body->CorpseLifeSpan = 60.0f;
		Body->DisplayName = FText::FromString(FString::Printf(TEXT("%s\n%s"), D.Name, D.Tag));
		Body->FinishSpawning(Where);
		Body->SetRivalLook(D.Seed, DCCRivalLook::ClassForRole(D.Role, D.Seed));
		if (UCharacterMovementComponent* Move = Body->GetCharacterMovement())
		{
			// Walking, so they settle onto the floor (frozen, one spawned on the bar). Nothing tells them to go anywhere.
			Move->SetMovementMode(MOVE_Walking);
			Move->StopMovementImmediately();
		}
		FCanteenSeat Seat;
		Seat.Body = Body;
		Seat.Yaw = Yaw;
		CanteenSeats.Add(Seat);
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Canteen] %d crawlers drinking in the canteen"), CanteenSeats.Num());
}

void ADCCArcadeClimb::TickCanteen()
{
	if (CanteenSeats.IsEmpty())
	{
		return;
	}
	const FVector O = GetActorLocation();
	const double Now = ServerTime();
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	for (int32 i = CanteenSeats.Num() - 1; i >= 0; --i)
	{
		FCanteenSeat& Seat = CanteenSeats[i];
		ADCCEnemyCharacter* Body = Seat.Body.Get();
		if (!Body || !Body->IsAlive())
		{
			continue; // kept, so the canteen is not filled again
		}
		const FVector Here = Body->GetActorLocation() - O - FVector(0, 0, 90.0f);
		// The lava: they saw it coming and stayed anyway. One last line, and they are gone when it reaches them.
		if (MineLavaAt(0, Here))
		{
			if (!Seat.bLavaSaid)
			{
				Seat.bLavaSaid = true;
				Seat.GoneAt = Now + 4.0;
				RivalSay(Body, TEXT("CANTEEN_LAVA"), true);
			}
			else if (Now >= Seat.GoneAt)
			{
				UE_LOG(LogTemp, Log, TEXT("[DCC Canteen] %s stayed for the lava"), *Body->DisplayName.ToString().Replace(TEXT("\n"), TEXT(" / ")));
				DCCRivalDeeds::RecordFate(Body, false, TEXT("Stayed in the canteen when the lava came"));
				if (Body->Stats)
				{
					Body->Stats->bInvulnerable = false;
					Body->Stats->ApplyDamage(Body->Stats->CurrentHitPoints + 999, EDCCDamageType::Fire);
				}
				if (Body->IsAlive())
				{
					Body->Destroy(); // something still shielded them: the lava takes them anyway
				}
			}
			continue;
		}
		// Somebody walks in: they look up, and maybe say something. Otherwise back to the drink.
		const APawn* Near = nullptr;
		float Best = 650.0f;
		for (APlayerController* PC : Players)
		{
			const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
			const float D = Pawn ? FVector::Dist(Pawn->GetActorLocation(), Body->GetActorLocation()) : Best;
			if (D < Best)
			{
				Best = D;
				Near = Pawn;
			}
		}
		const float Want = Near ? (Near->GetActorLocation() - Body->GetActorLocation()).Rotation().Yaw : Seat.Yaw;
		Body->SetActorRotation(FRotator(0.0f, FMath::FixedTurn(Body->GetActorRotation().Yaw, Want, 4.0f), 0.0f));
		if (Near && !Body->bRivalHostile)
		{
			RivalSay(Body, TEXT("CANTEEN"));
		}
	}
}

void ADCCArcadeClimb::TickMine()
{
	// Every half second: what a crawler at a cage stop is told. The cage itself is TickCage (every frame).
	const FVector O = GetActorLocation();
	const double Now = ServerTime();
	const FCageNow Cage = CageNow();
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	// The lava gets in at a mouth: everyone in that corridor hears it once.
	for (const FMineCorridor& C : MineCorridors())
	{
		const uint8 Bit = uint8(1 << C.Gate);
		if ((MineLavaTold & Bit) || MineLavaS(C.Gate) < 0.0f)
		{
			continue;
		}
		MineLavaTold |= Bit;
		UE_LOG(LogTemp, Log, TEXT("[DCC Mine] the lava is in the %s (its stop floods in %.0f s)"), C.Name, GateFloodSeconds(C.Gate) - GateLavaArrives(C.Gate));
		for (APlayerController* PC : Players)
		{
			ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			if (Crawler && Crawler->Wallet && MineCorridorAt(Crawler->GetActorLocation() - O - FVector(0, 0, 90.0f)) == C.Gate)
			{
				const int32 Left = FMath::RoundToInt(GateFloodSeconds(C.Gate) - GateLavaArrives(C.Gate));
				Crawler->Wallet->Tell(FString::Printf(TEXT("LAVA AT THE MOUTH. It's coming down the tunnel behind you. Get deeper: it reaches the cage stop in %d:%02d."),
					Left / 60, Left % 60));
			}
		}
	}
	for (APlayerController* PC : Players)
	{
		ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		APlayerState* PS = PC ? PC->PlayerState : nullptr;
		if (!Crawler || !PS || !Crawler->IsAlive() || !Crawler->Wallet)
		{
			continue;
		}
		const FVector Feet = Crawler->GetActorLocation() - O - FVector(0, 0, 90.0f);
		for (const FMineCorridor& C : MineCorridors())
		{
			if (FVector::Dist2D(Feet, C.Station) > 900.0f || FMath::Abs(Feet.Z - C.Station.Z) > 250.0f)
			{
				continue;
			}
			double& Told = MineToldAt.FindOrAdd(PS, -100.0);
			if (Now - Told < 15.0)
			{
				continue;
			}
			Told = Now;
			if (MineCrewHolds(C.Gate))
			{
				Crawler->Wallet->Tell(FString::Printf(TEXT("%s: \"Cage is ours. We get in first.\" Press E to talk them out of it, fight them for it, or let them have it."),
					*MineCrewName(C.Gate)));
			}
			else if (!Cage.bRunning)
			{
				Crawler->Wallet->Tell(TEXT("The cage isn't running. It starts when somebody reaches the summit and stands in it."));
			}
			else
			{
				Crawler->Wallet->Tell(TEXT("Cage stop. The gate opens when the cage comes up the shaft: six to a cage, and it goes up to the summit before it drops."));
			}
		}
	}
}

FTransform ADCCArcadeClimb::DebugMineSpot(int32 Gate, int32 Spot) const
{
	const FVector O = GetActorLocation();
	if (!MineCorridors().IsValidIndex(Gate))
	{
		return FTransform(O);
	}
	const FMineCorridor& C = MineCorridors()[Gate];
	if (Spot <= 0)
	{
		return FTransform(FRotator(0.0f, 180.0f, 0.0f), O + C.Portal + FVector(-300.0f, 0.0f, 100.0f));
	}
	if ((Spot == 5 || Spot == 6) && C.Galleries.IsValidIndex(Spot - 5))
	{
		// At the mouth of a gallery's drift, looking in (2026-12-03).
		const FVector In = C.GalleryIn[Spot - 5];
		return FTransform(In.Rotation(), O + C.Galleries[Spot - 5] - In * 330.0f + FVector(0, 0, 100.0f));
	}
	if (Spot == 7)
	{
		return FTransform(C.StationOut.Rotation(), O + FVector(0.0f, 0.0f, CageNow().Z + 100.0f)); // in the cage, wherever it is
	}
	if (Spot == 8)
	{
		return FTransform((-C.StationOut).Rotation(), O + C.Station - C.StationOut * 180.0f + FVector(0, 0, 100.0f)); // at the gate
	}
	if (Spot >= 9 || !C.Levels.IsValidIndex(Spot - 1))
	{
		return FTransform((-C.StationOut).Rotation(), O + C.Station + C.StationOut * 180.0f + FVector(0, 0, 100.0f));
	}
	const FVector P = C.Levels[Spot - 1];
	const FVector Out = FVector(P.X, P.Y, 0.0f).GetSafeNormal();
	const FVector Along(-Out.Y, Out.X, 0.0f);
	return FTransform(Along.Rotation(), O + P - Along * 450.0f + FVector(0, 0, 100.0f));
}

// ---- Who is in the mine (2026-11-29) ------------------------------------------------------------------------------
// Zoe: "entering the mine early lets you escape the lava more surely, but you might lose time in fighting the very
// difficult enemies. Entering at 75% should put it on you against relatively little competition. Maybe the difficulty
// could be other crawlers? ... a random % chance for there to be other crawlers that show up and demand to be able to
// use that elevator or pay their way through."
//
// So: monsters by gate (Lucky Tuesday crowded and above the party's level, High Camp at it, Upper Workings two
// stragglers below it), and after the button a rival crew may come up the shaft and take a cage stop, likeliest at the
// top. A crew is the price of the fast door. Cages take six. A crew demands the cage and boards first; E opens the talk
// panel (2026-11-29, Zoe: "they'd demand the elevator and you'd have to make a check to persuade them either
// intimidatingly or by paying them"): Intimidate (Strength, +1 per teammate beside you; a failure starts a fight),
// Persuade (Charisma; they share the next ride if it fits), Bribe (round points, always works). Or fight, or wait.
//
// No navmesh in the rock, so foes walk the corridor's spine (MakeCorridor) toward whoever they chase, and their own AI
// only takes over for the swing (bSiegeMarch/bSiegeFight, as the face rivals and the tower defense do).

namespace DCCMineFoes
{
	enum class EKind : uint8 { Hound, Stalker, Brute, Clerk };
	struct FSlot { int32 Level; EKind Kind; };  // Level: an index into FMineCorridor::Levels, or -1 for the cage stop

	const FSlot Lucky[] = {
		{ 0, EKind::Hound }, { 0, EKind::Hound }, { 0, EKind::Clerk },
		{ 1, EKind::Stalker }, { 1, EKind::Hound }, { 1, EKind::Hound },
		{ 2, EKind::Brute }, { 2, EKind::Stalker }, { 2, EKind::Hound },
		{ 3, EKind::Stalker }, { 3, EKind::Stalker },
		{ -1, EKind::Brute }, { -1, EKind::Hound },
	};
	const FSlot High[] = {
		{ 0, EKind::Hound }, { 0, EKind::Clerk },
		{ 1, EKind::Stalker }, { 1, EKind::Hound },
		{ 2, EKind::Brute },
		{ -1, EKind::Hound },
	};
	const FSlot Upper[] = {
		{ 0, EKind::Clerk },
		{ 1, EKind::Hound },
	};
	// Per gate: levels over the party, health scale, points a kill pays, the crew's odds and toll.
	const int32 LevelBonus[3] = { 2, 0, -1 };
	const float HpScale[3] = { 1.4f, 1.0f, 0.7f };
	const int32 KillPoints[3] = { 15, 10, 6 };
	const float CrewChance[3] = { 0.25f, 0.40f, 0.60f };
	const int32 TalkDC[3] = { 11, 13, 15 };    // the top crews want the fast door most
	const int32 Bribe[3] = { 30, 45, 60 };
	const TCHAR* CrewBosses[] = { TEXT("Dutch"), TEXT("Marlowe"), TEXT("Ida Bell"), TEXT("Kessler"), TEXT("Sunny Okafor") };

	// Each kind of slot draws from a few bodies (2026-12-03, Zoe: "a wider variety"), so no two levels look alike.
	UClass* ClassFor(EKind Kind)
	{
		switch (Kind)
		{
		case EKind::Hound:
		{
			UClass* Pick[] = { ADCCEnemyCharacter_SlagDog::StaticClass(), ADCCEnemyCharacter_CaveSpider::StaticClass(),
				ADCCEnemyCharacter_TunnelRat::StaticClass(), ADCCEnemyCharacter_ShaftBat::StaticClass(),
				ADCCEnemyCharacter_Rattler::StaticClass(), ADCCEnemyCharacter_LanternSkull::StaticClass() };
			return Pick[FMath::RandRange(0, UE_ARRAY_COUNT(Pick) - 1)];
		}
		case EKind::Stalker:
		{
			UClass* Pick[] = { ADCCEnemy_MushroomDemon::StaticClass(), ADCCEnemyCharacter_DeadMiner::StaticClass(),
				ADCCEnemyCharacter_RubbleImp::StaticClass(), ADCCEnemyCharacter_SlagCrab::StaticClass(),
				ADCCEnemyCharacter_ClaimJumper::StaticClass(), ADCCEnemyCharacter_CaveInCrawler::StaticClass(),
				ADCCEnemyCharacter_MineGhost::StaticClass(), ADCCEnemyCharacter_SaguaroBandit::StaticClass() };
			return Pick[FMath::RandRange(0, UE_ARRAY_COUNT(Pick) - 1)];
		}
		case EKind::Brute:
		{
			UClass* Pick[] = { ADCCEnemy_DemonBull::StaticClass(), ADCCEnemyCharacter_BroodMother::StaticClass(),
				ADCCEnemyCharacter_BloatedProspector::StaticClass() };
			return Pick[FMath::RandRange(0, UE_ARRAY_COUNT(Pick) - 1)];
		}
		default: return ADCCEnemyCharacter_Intern::StaticClass();
		}
	}
	float SpeedFor(EKind Kind)
	{
		switch (Kind)
		{
		case EKind::Hound: return 430.0f;
		case EKind::Stalker: return 330.0f;
		case EKind::Brute: return 260.0f;
		default: return 300.0f;
		}
	}
}

int32 ADCCArcadeClimb::MinePartyLevel() const
{
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	int32 Sum = 0, Count = 0;
	for (APlayerController* PC : Players)
	{
		if (const ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr)
		{
			if (Crawler->Stats)
			{
				Sum += Crawler->Stats->Level;
				++Count;
			}
		}
	}
	return Count > 0 ? FMath::Max(1, FMath::RoundToInt(float(Sum) / Count)) : 1;
}

float ADCCArcadeClimb::MineSpineS(int32 Gate, const FVector& Local, float* OffLine) const
{
	if (!MineCorridors().IsValidIndex(Gate))
	{
		return 0.0f;
	}
	const TArray<FVector>& Spine = MineCorridors()[Gate].Spine;
	float Run = 0.0f, BestS = 0.0f, BestD = TNumericLimits<float>::Max();
	for (int32 i = 0; i + 1 < Spine.Num(); ++i)
	{
		const FVector A = Spine[i], B = Spine[i + 1];
		const FVector P = FMath::ClosestPointOnSegment(Local, A, B);
		// Height counts double, so a tunnel crossing above or below never wins over the one you stand in.
		const FVector D = Local - P;
		const float Dist = FMath::Sqrt(D.X * D.X + D.Y * D.Y + 4.0f * D.Z * D.Z);
		if (Dist < BestD)
		{
			BestD = Dist;
			BestS = Run + FVector::Dist(A, P);
		}
		Run += FVector::Dist(A, B);
	}
	if (OffLine)
	{
		*OffLine = BestD;
	}
	return BestS;
}

FVector ADCCArcadeClimb::MineSpineAt(int32 Gate, float S) const
{
	if (!MineCorridors().IsValidIndex(Gate) || MineCorridors()[Gate].Spine.Num() == 0)
	{
		return FVector::ZeroVector;
	}
	const TArray<FVector>& Spine = MineCorridors()[Gate].Spine;
	S = FMath::Max(0.0f, S);
	for (int32 i = 0; i + 1 < Spine.Num(); ++i)
	{
		const float Len = FVector::Dist(Spine[i], Spine[i + 1]);
		if (S <= Len)
		{
			return FMath::Lerp(Spine[i], Spine[i + 1], Len > 1.0f ? S / Len : 0.0f);
		}
		S -= Len;
	}
	return Spine.Last();
}

void ADCCArcadeClimb::SpawnMineFoes(int32 Gate)
{
	using namespace DCCMineFoes;
	UWorld* World = GetWorld();
	if (!World || !MineCorridors().IsValidIndex(Gate) || (MineFoesOut & (1 << Gate)))
	{
		return;
	}
	MineFoesOut |= 1 << Gate;
	if (Gate == 0)
	{
		SpawnCanteenDrinkers();
	}
	const FMineCorridor& C = MineCorridors()[Gate];
	const FVector O = GetActorLocation();
	const FSlot* Slots = Gate == 0 ? Lucky : Gate == 1 ? High : Upper;
	const int32 Num = Gate == 0 ? UE_ARRAY_COUNT(Lucky) : Gate == 1 ? UE_ARRAY_COUNT(High) : UE_ARRAY_COUNT(Upper);
	const int32 Level = FMath::Clamp(MinePartyLevel() + LevelBonus[Gate], 1, 20);
	TMap<int32, int32> PerSpot;
	int32 Spawned = 0;
	for (int32 i = 0; i < Num; ++i)
	{
		const FSlot& Slot = Slots[i];
		const int32 K = PerSpot.FindOrAdd(Slot.Level)++;
		FVector Local;
		if (Gate == 0 && Slot.Level == 0 && C.Spine.Num() > 2)
		{
			// Level 1's stope is the canteen (2026-12-03): its pack waits in the tunnel before it instead.
			Local = FMath::Lerp(C.Spine[1], C.Spine[2], 0.35f + 0.18f * K);
		}
		else if (Slot.Level < 0 || !C.Levels.IsValidIndex(Slot.Level))
		{
			const FVector Across(-C.StationOut.Y, C.StationOut.X, 0.0f);
			Local = C.Station + C.StationOut * 180.0f + Across * ((K - 0.5f) * 220.0f);
		}
		else
		{
			const FVector P = C.Levels[Slot.Level];
			const FVector Out = FVector(P.X, P.Y, 0.0f).GetSafeNormal();
			const FVector Along(-Out.Y, Out.X, 0.0f);
			const bool bStope = Slot.Level < C.Levels.Num() - 1; // the last level is plain tunnel
			Local = P + Along * ((K - 1) * 260.0f) + Out * (bStope ? 120.0f : 0.0f);
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		ADCCEnemyCharacter* Body = World->SpawnActor<ADCCEnemyCharacter>(ClassFor(Slot.Kind), O + Local + FVector(0, 0, 110.0f),
			FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), Params);
		if (!Body)
		{
			continue;
		}
		Body->bIsAlly = false;
		Body->bSiegeMarch = true;
		Body->bSiegeFight = false;
		Body->AggroRadius = 500.0f;
		Body->LeashRadius = 4000.0f;
		Body->CorpseLifeSpan = 8.0f;
		if (Body->Stats)
		{
			Body->Stats->Level = Level + (Slot.Kind == EKind::Brute ? 1 : 0);
			Body->Stats->RefreshDerivedStats(true);
			Body->Stats->MaxHitPoints = FMath::Max(1, FMath::RoundToInt(Body->Stats->MaxHitPoints * HpScale[Gate]));
			Body->Stats->CurrentHitPoints = Body->Stats->MaxHitPoints;
		}
		FMineFoe Foe;
		Foe.Body = Body;
		Foe.Gate = Gate;
		Foe.Worth = KillPoints[Gate] * (Slot.Kind == EKind::Brute ? 2 : 1);
		Foe.Speed = SpeedFor(Slot.Kind);
		Foe.LastHp = Body->Stats ? Body->Stats->CurrentHitPoints : 0;
		MineFoes.Add(Foe);
		++Spawned;
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Mine] %s: %d foes out at level %d"), C.Name, Spawned, Level);
}

int32 ADCCArcadeClimb::MineTalkDC(int32 Gate)
{
	return DCCMineFoes::TalkDC[FMath::Clamp(Gate, 0, 2)];
}

int32 ADCCArcadeClimb::MineBribe(int32 Gate)
{
	return DCCMineFoes::Bribe[FMath::Clamp(Gate, 0, 2)];
}

FString ADCCArcadeClimb::MineCrewName(int32 Gate) const
{
	return MineCrewNames.IsValidIndex(Gate) ? MineCrewNames[Gate] : FString();
}

int32 ADCCArcadeClimb::MineCrewCount(int32 Gate) const
{
	int32 N = 0;
	for (const FMineFoe& Foe : MineFoes)
	{
		N += Foe.bCrew && Foe.Gate == Gate && Foe.Body.IsValid() && Foe.Body->IsAlive() ? 1 : 0;
	}
	return N;
}

int32 ADCCArcadeClimb::MineGateAtStop(const ADCCCharacterBase* Who) const
{
	if (!Who)
	{
		return -1;
	}
	const FVector Feet = Who->GetActorLocation() - GetActorLocation() - FVector(0, 0, 90.0f);
	for (const FMineCorridor& C : MineCorridors())
	{
		if (FVector::Dist2D(Feet, C.Station + C.StationOut * 200.0f) < 560.0f && FMath::Abs(Feet.Z - C.Station.Z) < 250.0f)
		{
			return C.Gate;
		}
	}
	return -1;
}

void ADCCArcadeClimb::RemoveMineCrew(int32 Gate)
{
	for (int32 i = MineFoes.Num() - 1; i >= 0; --i)
	{
		if (MineFoes[i].bCrew && MineFoes[i].Gate == Gate)
		{
			if (ADCCEnemyCharacter* Body = MineFoes[i].Body.Get())
			{
				Body->Destroy();
			}
			MineFoes.RemoveAt(i);
		}
	}
	const uint8 Bit = uint8(1 << Gate);
	MineCrewMask &= ~Bit;
	MineCrewAngry &= ~Bit;
	MineCrewYield &= ~Bit;
	MineCrewShare &= ~Bit;
}

void ADCCArcadeClimb::SpawnMineCrew(int32 Gate)
{
	using namespace DCCMineFoes;
	UWorld* World = GetWorld();
	const uint8 Bit = uint8(1 << Gate);
	if (!World || !MineCorridors().IsValidIndex(Gate) || (MineCrewMask & Bit))
	{
		return;
	}
	const FMineCorridor& C = MineCorridors()[Gate];
	const FVector O = GetActorLocation();
	UClass* Bodies[] = {
		ADCCAlly_HockeyWings::StaticClass(),
		ADCCAlly_OfficeAirplane::StaticClass(),
		ADCCAlly_ArmsOut::StaticClass(),
		ADCCAlly_DiceWinged::StaticClass(),
		ADCCAlly_Vaughn::StaticClass(),
	};
	const TCHAR* Boss = CrewBosses[FMath::RandRange(0, UE_ARRAY_COUNT(CrewBosses) - 1)];
	const int32 Level = FMath::Clamp(MinePartyLevel() + 1, 1, 20);
	const FVector Across(-C.StationOut.Y, C.StationOut.X, 0.0f);
	const int32 First = FMath::RandRange(0, UE_ARRAY_COUNT(Bodies) - 1);
	const int32 Size = DebugCrewSize > 0 ? FMath::Clamp(DebugCrewSize, 1, 5) : FMath::RandRange(3, 5);
	DebugCrewSize = 0;
	// The boss in front of the cage, the crew round the landing behind.
	const FVector2D Spots[5] = { { 160.0f, 0.0f }, { 320.0f, -230.0f }, { 320.0f, 230.0f }, { 470.0f, -110.0f }, { 470.0f, 110.0f } };
	int32 Spawned = 0;
	for (int32 i = 0; i < Size; ++i)
	{
		const FVector Local = C.Station + C.StationOut * Spots[i].X + Across * Spots[i].Y;
		const FVector At = O + Local + FVector(0, 0, 110.0f);
		const FTransform Where(FRotator(0.0f, C.StationOut.Rotation().Yaw, 0.0f), At);
		ADCCEnemyCharacter* Body = World->SpawnActorDeferred<ADCCEnemyCharacter>(Bodies[(First + i) % UE_ARRAY_COUNT(Bodies)], Where, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (!Body)
		{
			continue;
		}
		Body->bIsAlly = false;
		Body->bSiegeMarch = true;
		Body->bSiegeFight = false;
		Body->AggroRadius = 500.0f;
		Body->LeashRadius = 4000.0f;
		Body->CorpseLifeSpan = 8.0f;
		Body->DisplayName = FText::FromString(i == 0 ? FString::Printf(TEXT("%s\nCREW BOSS"), Boss) : FString::Printf(TEXT("%s's crew"), Boss));
		Body->FinishSpawning(Where);
		if (Body->Stats)
		{
			Body->Stats->Level = Level;
			Body->Stats->RefreshDerivedStats(true);
			Body->Stats->MaxHitPoints = FMath::Max(1, FMath::RoundToInt(Body->Stats->MaxHitPoints * 1.3f));
			Body->Stats->CurrentHitPoints = Body->Stats->MaxHitPoints;
		}
		FMineFoe Foe;
		Foe.Body = Body;
		Foe.Gate = Gate;
		Foe.bCrew = true;
		Foe.Worth = 25;
		Foe.Speed = 380.0f;
		Foe.LastHp = Body->Stats ? Body->Stats->CurrentHitPoints : 0;
		MineFoes.Add(Foe);
		++Spawned;
	}
	if (Spawned == 0)
	{
		return;
	}
	MineCrewMask |= Bit;
	MineCrewAngry &= ~Bit;
	MineCrewYield &= ~Bit;
	MineCrewShare &= ~Bit;
	if (MineCrewNames.Num() < 3)
	{
		MineCrewNames.SetNum(3);
	}
	MineCrewNames[Gate] = Boss;
	MineCrewPurse[Gate] = 0;
	UE_LOG(LogTemp, Log, TEXT("[DCC Mine] %s's crew of %d holds the %s cage stop"), Boss, Spawned, C.Name);
	CageHiss(TEXT("MC_CREW"));
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	for (APlayerController* PC : Players)
	{
		if (ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr)
		{
			if (Crawler->Wallet)
			{
				Crawler->Wallet->Tell(FString::Printf(TEXT("Rival crawlers reached the %s cage stop: %s and a crew of %d. They mean to be first into the cage when it comes up."),
					C.Name, Boss, Spawned - 1));
			}
		}
	}
}

void ADCCArcadeClimb::AngerMineCrew(int32 Gate, const TCHAR* Why)
{
	const uint8 Bit = uint8(1 << Gate);
	if (!(MineCrewMask & Bit) || (MineCrewAngry & Bit))
	{
		return;
	}
	MineCrewAngry |= Bit;
	MineCrewYield &= ~Bit;
	MineCrewShare &= ~Bit;
	UE_LOG(LogTemp, Log, TEXT("[DCC Mine] %s's crew fights (%s)"), *MineCrewName(Gate), Why);
	// Rivals are friendly until given a reason (Zoe, 2026-11-30); a crew that turns on you is the reason, so they now count as hostile.
	for (FMineFoe& Foe : MineFoes)
	{
		if (Foe.bCrew && Foe.Gate == Gate && Foe.Body.IsValid())
		{
			Foe.Body->bRivalHostile = true;
		}
	}
	// With the lava close to their stop they do not want this fight: they plead. Otherwise they snarl.
	{
		const float LavaS = MineLavaS(Gate);
		const bool bDesperate = LavaS >= 0.0f && MineRouteLength(Gate) - LavaS < 4500.0f;
		RivalSay(MineCrewSpeaker(Gate), bDesperate ? TEXT("NO_FIGHT") : TEXT("ANGRY"), true);
	}
	const FVector O = GetActorLocation();
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	for (APlayerController* PC : Players)
	{
		ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		if (Crawler && Crawler->Wallet && MineCorridorAt(Crawler->GetActorLocation() - O - FVector(0, 0, 90.0f)) == Gate)
		{
			Crawler->Wallet->Tell(FString::Printf(TEXT("%s: \"%s\" The crew comes for you."), *MineCrewName(Gate), Why));
		}
	}
}

void ADCCArcadeClimb::DebugMineCrew(int32 Gate, int32 Size)
{
	if (MineCorridors().IsValidIndex(Gate))
	{
		DebugCrewSize = Size;
		MineCrewRolled |= 1 << Gate;
		SpawnMineCrew(Gate);
	}
}

void ADCCArcadeClimb::DebugClearMineFoes(int32 Gate)
{
	MineFoesOut |= 1 << Gate;
	if (Gate == 0)
	{
		SpawnCanteenDrinkers(); // the canteen's regulars are not foes: a cleared mine still has them
	}
	for (int32 i = MineFoes.Num() - 1; i >= 0; --i)
	{
		if (!MineFoes[i].bCrew && MineFoes[i].Gate == Gate)
		{
			if (ADCCEnemyCharacter* Body = MineFoes[i].Body.Get())
			{
				Body->Destroy();
			}
			MineFoes.RemoveAt(i);
		}
	}
}

bool ADCCArcadeClimb::CanUse(const ADCCCharacterBase* Who) const
{
	if (Who && (Who->IsOnRope() || (!Who->IsClimbing() && RopeInReach(Who))))
	{
		return true; // take a rope, or let go of one
	}
	// The old miner's note in the Center (Arcade/DCCMountainCenter.cpp).
	if (NearMinerNote(Who))
	{
		return true;
	}
	if (SafeDoorNear(Who) >= 0)
	{
		return true; // a Safe Room door
	}
	const int32 Gate = MineGateAtStop(Who);
	return Gate >= 0 && MineCrewHolds(Gate);
}

void ADCCArcadeClimb::Use(ADCCCharacterBase* Who)
{
	if (Who && Who->IsOnRope())
	{
		Who->ForceReleaseClimb();
		return;
	}
	if (Who && !Who->IsClimbing())
	{
		if (ADCCClimbPoint* Rope = RopeInReach(Who))
		{
			Who->TakeRope(Rope);
			return;
		}
	}
	if (const int32 Door = SafeDoorNear(Who); Door >= 0)
	{
		UseSafeDoor(Who, Door);
		return;
	}
	if (NearMinerNote(Who))
	{
		CenterBrief(Who);
		return;
	}
	const int32 Gate = MineGateAtStop(Who);
	if (Who && Who->Wallet && Gate >= 0 && MineCrewHolds(Gate))
	{
		Who->Wallet->Client_OpenMineTalk(Gate); // the talk panel: Intimidate, Persuade, Bribe
	}
}

void ADCCArcadeClimb::MineTalk(ADCCCharacterBase* Who, uint8 Choice)
{
	const int32 Gate = MineGateAtStop(Who);
	APlayerState* PS = Who ? Who->GetPlayerState() : nullptr;
	if (!PS || !Who->Wallet || !Who->Stats || Gate < 0)
	{
		return;
	}
	const uint8 Bit = uint8(1 << Gate);
	const FString Boss = MineCrewName(Gate);
	if (!(MineCrewMask & Bit))
	{
		return;
	}
	if (MineCrewAngry & Bit)
	{
		Who->Wallet->Tell(FString::Printf(TEXT("%s is past talking."), *Boss));
		return;
	}
	if (MineCrewYield & Bit)
	{
		Who->Wallet->Tell(TEXT("They're already letting you in first."));
		return;
	}
	const double Now = ServerTime();
	const FVector O = GetActorLocation();
	// Everyone at the stop hears how it went.
	auto TellStop = [this, Gate, &O](const FString& Message)
	{
		TArray<APlayerController*> Players;
		GetPlayers(Players);
		for (APlayerController* PC : Players)
		{
			ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			if (Crawler && Crawler->Wallet && MineCorridorAt(Crawler->GetActorLocation() - O - FVector(0, 0, 90.0f)) == Gate)
			{
				Crawler->Wallet->Tell(Message);
			}
		}
	};
	auto LetUsFirst = [this, Bit]()
	{
		MineCrewYield |= Bit; // until the cage next leaves this stop (CageDeparts)
	};
	// Hiss comments after the crew has had its say, not over it.
	auto HissSoon = [this](const TCHAR* HissTag)
	{
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this, HissTag]() { CageHiss(HissTag, true); }), 3.5f, false);
	};
	uint8& Tried = MineTalkTried.FindOrAdd(PS);
	const int32 DC = MineTalkDC(Gate);
	const FString Me = PS->GetPlayerName();
	if (Choice == 0 || Choice == 1)
	{
		const uint8 Mark = uint8(1 << (Gate * 2 + Choice));
		if (Tried & Mark)
		{
			Who->Wallet->Tell(Choice == 0 ? TEXT("They've seen that act. Try something else.") : TEXT("They've had your charm already. Try something else."));
			return;
		}
		Tried |= Mark;
		int32 Bonus = 0;
		if (Choice == 0)
		{
			// Intimidation counts the crawlers standing behind you.
			TArray<APlayerController*> Players;
			GetPlayers(Players);
			for (APlayerController* PC : Players)
			{
				const ADCCCharacterBase* Mate = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
				Bonus += Mate && Mate != Who && Mate->IsAlive() && FVector::Dist(Mate->GetActorLocation(), Who->GetActorLocation()) < 900.0f ? 1 : 0;
			}
		}
		const FDCCCheckResult Roll = Who->Stats->ResolveCheck(Choice == 0 ? EDCCAbility::Strength : EDCCAbility::Charisma, DC, Bonus);
		const FString Sum = FString::Printf(TEXT("d20 %d + %d = %d vs %d"), Roll.Roll, Roll.Modifier, Roll.Total, DC);
		UE_LOG(LogTemp, Log, TEXT("[DCC Mine] %s %s %s: %s %s"), *Me, Choice == 0 ? TEXT("intimidates") : TEXT("charms"), *Boss, *Sum,
			Roll.bSuccess ? TEXT("success") : TEXT("fail"));
		if (Choice == 0)
		{
			if (Roll.bSuccess)
			{
				LetUsFirst();
				TellStop(FString::Printf(TEXT("%s stares %s down (%s). The crew backs off: you get in first."), *Me, *Boss, *Sum));
				RivalSay(MineCrewSpeaker(Gate), TEXT("YIELD_SCARED"), true);
				HissSoon(TEXT("MC_TALK_WIN"));
			}
			else
			{
				TellStop(FString::Printf(TEXT("%s tries to stare %s down (%s). They laugh."), *Me, *Boss, *Sum));
				CageHiss(TEXT("MC_TALK_LOSE"), true);
				AngerMineCrew(Gate, TEXT("Was that a threat?"));
			}
		}
		else if (Roll.bSuccess)
		{
			LetUsFirst();
			MineCrewShare |= Bit;
			TellStop(FString::Printf(TEXT("%s charms %s (%s): \"Fine. You first, we squeeze in after.\" If the cage is too full, they wait for the next one."),
				*Me, *Boss, *Sum));
			RivalSay(MineCrewSpeaker(Gate), TEXT("YIELD_CHARM"), true);
			HissSoon(TEXT("MC_TALK_WIN"));
		}
		else
		{
			TellStop(FString::Printf(TEXT("%s turns on the charm for %s (%s). \"Get in line.\""), *Me, *Boss, *Sum));
		}
		return;
	}
	if (Choice == 2)
	{
		const int32 Price = MineBribe(Gate);
		int32& Have = Points.FindOrAdd(PS);
		if (Have < Price)
		{
			Who->Wallet->Tell(FString::Printf(TEXT("%s wants %d points to step aside. You have %d."), *Boss, Price, Have));
			return;
		}
		Have -= Price;
		MineCrewPurse[Gate] += Price;
		LetUsFirst();
		UE_LOG(LogTemp, Log, TEXT("[DCC Mine] %s paid %s %d points"), *Me, *Boss, Price);
		TellStop(FString::Printf(TEXT("%s pays %s %d points. The crew steps aside: you get in first."), *Me, *Boss, Price));
		RivalSay(MineCrewSpeaker(Gate), TEXT("YIELD_PAID"), true);
		HissSoon(TEXT("MC_BRIBE"));
	}
}

void ADCCArcadeClimb::TickMineFoes(float DeltaSeconds)
{
	using namespace DCCMineFoes;
	UWorld* World = GetWorld();
	if (!World || bPaidOut)
	{
		return;
	}
	const FVector O = GetActorLocation();
	const double Now = ServerTime();
	const FCageNow Cage = CageNow();
	TickCanteen();

	TArray<APlayerController*> Players;
	GetPlayers(Players);
	struct FWho { ADCCCharacterBase* Crawler; FVector Local; int32 Gate; };
	TArray<FWho> Living;
	for (APlayerController* PC : Players)
	{
		ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		if (Crawler && Crawler->IsAlive())
		{
			const FVector Local = Crawler->GetActorLocation() - O - FVector(0, 0, 90.0f);
			int32 Gate = MineCorridorAt(Local);
			// In the cage with a stop's gate open to it: that floor's monsters can reach you.
			if (Gate < 0 && IsCageRider(Crawler))
			{
				for (int32 g = 0; g < 3; ++g)
				{
					Gate = StopGateOpen(g, Cage) ? g : Gate;
				}
			}
			Living.Add({ Crawler, Local, Gate });
		}
	}

	for (const FMineCorridor& C : MineCorridors())
	{
		const uint8 Bit = uint8(1 << C.Gate);
		// A corridor's foes come out when somebody nears its gate (so a round nobody goes in costs nothing).
		if (!(MineFoesOut & Bit))
		{
			for (const FWho& W : Living)
			{
				if (W.Gate == C.Gate || FVector::Dist(W.Local, C.Portal) < 2500.0f)
				{
					SpawnMineFoes(C.Gate);
					break;
				}
			}
		}
	}

	// Is every seat in the cage taken (crawlers on their feet, player or rival; down or dead do not count)? Worked out once, on
	// first use, because it walks every character.
	int32 SeatsTaken = -1;
	auto CageFull = [&]() -> bool
	{
		if (SeatsTaken < 0)
		{
			SeatsTaken = 0;
			for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
			{
				ADCCCharacterBase* Rider = *It;
				if (!DCCCage::Seated(Rider) || !IsCageRider(Rider))
				{
					continue;
				}
				const FMineFoe* Mate = MineFoes.FindByPredicate([Rider](const FMineFoe& F) { return F.Body.Get() == Rider; });
				SeatsTaken += Rider->IsPlayerControlled() || (Mate && Mate->bCrew) || IsSummitRival(Rider) ? 1 : 0;
			}
		}
		return SeatsTaken >= MineCageCapacity;
	};

	for (int32 i = MineFoes.Num() - 1; i >= 0; --i)
	{
		if (i >= MineFoes.Num())
		{
			continue; // a crew left the list under us (RemoveMineCrew)
		}
		FMineFoe& Foe = MineFoes[i];
		ADCCEnemyCharacter* Body = Foe.Body.Get();
		const uint8 Bit = uint8(1 << Foe.Gate);
		if (!Body)
		{
			MineFoes.RemoveAt(i);
			continue;
		}
		const FVector Here = Body->GetActorLocation() - O - FVector(0, 0, 90.0f);
		const bool bRiding = IsCageRider(Body);
		// The lava takes whoever is still in a flooding corridor. No points for that.
		if (!bRiding && MineCorridorAt(Here) == Foe.Gate && MineLavaAt(Foe.Gate, Here))
		{
			const bool bCrew = Foe.bCrew;
			const int32 Gate = Foe.Gate;
			Body->Destroy();
			MineFoes.RemoveAt(i);
			if (bCrew && MineCrewCount(Gate) == 0)
			{
				RemoveMineCrew(Gate);
			}
			continue;
		}
		if (!Body->IsAlive())
		{
			// Points to everyone fighting in that corridor; a crew's last body also hands over its purse.
			TArray<ADCCCharacterBase*> Near;
			for (const FWho& W : Living)
			{
				if (FVector::Dist(W.Local, Here) < 2200.0f)
				{
					Near.Add(W.Crawler);
				}
			}
			for (ADCCCharacterBase* Crawler : Near)
			{
				AddPoints(Crawler->GetPlayerState(), Foe.Worth, Foe.bCrew ? TEXT("beat a rival crawler") : TEXT("a mine kill"));
				// Salvage for the Den's workbenches (2026-11-30).
				DCCProfile::Add(Crawler->GetPlayerState(), TEXT("Siege"), TEXT("Salvage"), 1.0f);
				if (Crawler->Wallet)
				{
					Crawler->Wallet->Tell(TEXT("+1 salvage."));
				}
			}
			const bool bCrew = Foe.bCrew;
			const int32 Gate = Foe.Gate;
			MineFoes.RemoveAt(i);
			if (bCrew && MineCrewCount(Gate) == 0)
			{
				const FString Boss = MineCrewName(Gate);
				const int32 Share = Near.Num() > 0 ? MineCrewPurse[Gate] / Near.Num() : 0;
				UE_LOG(LogTemp, Log, TEXT("[DCC Mine] %s's crew is down at the %s stop (purse %d)"), *Boss, MineCorridors()[Gate].Name, MineCrewPurse[Gate]);
				for (ADCCCharacterBase* Crawler : Near)
				{
					if (Share > 0)
					{
						AddPoints(Crawler->GetPlayerState(), Share, TEXT("a rival crew's purse"));
					}
					if (Crawler->Wallet)
					{
						Crawler->Wallet->Tell(Share > 0
							? FString::Printf(TEXT("%s's crew is down. Their purse is yours: %d points. The cage is free."), *Boss, Share)
							: FString::Printf(TEXT("%s's crew is down. The cage is free."), *Boss));
					}
				}
				MineCrewPurse[Gate] = 0;
				RemoveMineCrew(Gate);
			}
			continue;
		}

		// Hitting a crew member starts the fight with all of them.
		const int32 Hp = Body->Stats ? Body->Stats->CurrentHitPoints : 0;
		if (Foe.bCrew && Hp < Foe.LastHp)
		{
			AngerMineCrew(Foe.Gate, TEXT("You'll pay for that."));
		}
		Foe.LastHp = Hp;

		// A rival with a monster on them fights it (2026-11-30): stop walking, let the AI swing, then carry on.
		if (Foe.bCrew && !bRiding)
		{
			bool bBeset = false;
			for (const FMineFoe& Other : MineFoes)
			{
				const ADCCEnemyCharacter* M = Other.Body.Get();
				if (!Other.bCrew && Other.Gate == Foe.Gate && M && M->IsAlive() && FVector::Dist(M->GetActorLocation(), Body->GetActorLocation()) < 320.0f)
				{
					bBeset = true;
					break;
				}
			}
			if (bBeset)
			{
				Body->bSiegeFight = true;
				continue;
			}
		}
		// Crew waiting at a stop: pleading when the lava is closing on them, begging a seat while the cage is open to them.
		if (Foe.bCrew && Foe.bArrived && !bRiding)
		{
			const float LavaS = MineLavaS(Foe.Gate);
			// The cage is open to them, it is full, and the lava is in their tunnel: they take a seat by force, however they
			// stood before (even a crew that was charmed or paid to wait). The plea they shout is NO_FIGHT (AngerMineCrew).
			if (Cage.Dock == Foe.Gate && StopGateOpen(Foe.Gate, Cage) && LavaS >= 0.0f && !(MineCrewAngry & Bit) && Cage.LegT > 1.5f && CageFull())
			{
				AngerMineCrew(Foe.Gate, TEXT("The cage is full and the lava's in our tunnel. Seats or no seats, we're not burning for you!"));
			}
			else if (Cage.Dock != Foe.Gate && LavaS >= 0.0f && MineRouteLength(Foe.Gate) - LavaS < 4500.0f)
			{
				RivalSay(Body, TEXT("STOP_LAVA"));
			}
			else if (Cage.Dock == Foe.Gate && StopGateOpen(Foe.Gate, Cage) && Cage.LegT > 1.5f && (MineCrewYield & Bit))
			{
				RivalSay(Body, TEXT("BEG_RIDE"));
			}
		}
		// A rival who came in through the gate walks the corridor to the cage stop, and joins whoever is waiting there.
		if (Foe.bCrew && !Foe.bArrived && !(MineCrewAngry & Bit) && MineCorridors().IsValidIndex(Foe.Gate))
		{
			const FMineCorridor& C = MineCorridors()[Foe.Gate];
			Body->bSiegeFight = false;
			Body->ForgetTarget();
			if (FVector::Dist2D(Here, C.Station) < 320.0f && FMath::Abs(Here.Z - C.Station.Z) < 160.0f)
			{
				Foe.bArrived = true;
				const bool bFirst = !(MineCrewMask & Bit);
				MineCrewMask |= Bit;
				if (MineCrewNames.Num() < 3)
				{
					MineCrewNames.SetNum(3);
				}
				if (bFirst)
				{
					MineCrewNames[Foe.Gate] = Foe.Name;
					MineCrewPurse[Foe.Gate] = 0;
					Body->DisplayName = FText::FromString(FString::Printf(TEXT("%s\nCREW BOSS"), *Foe.Name));
					CageHiss(TEXT("MC_CREW"));
					RivalSay(Body, TEXT("CREW_WAIT"), true);
				}
				UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] %s waits at the %s cage stop (%d there)"), *Foe.Name, C.Name, MineCrewCount(Foe.Gate));
				for (const FWho& W : Living)
				{
					if (W.Crawler->Wallet && (W.Gate == Foe.Gate || bFirst))
					{
						W.Crawler->Wallet->Tell(bFirst
							? FString::Printf(TEXT("%s reached the %s cage stop. They mean to be first into the cage."), *Foe.Name, C.Name)
							: FString::Printf(TEXT("%s joins %s's crew at the %s cage stop."), *Foe.Name, *MineCrewName(Foe.Gate), C.Name));
					}
				}
				continue;
			}
			const float SF = MineSpineS(Foe.Gate, Here);
			static TMap<TWeakObjectPtr<AActor>, double> WalkLogAt;
			double& LogAt = WalkLogAt.FindOrAdd(Body, Now + 8.0);
			if (Now >= LogAt)
			{
				LogAt = Now + 8.0;
				UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] %s walking %s: %.0f m of %.0f, at %s"), *Foe.Name, C.Name, SF / 100.0f,
					MineSpineS(Foe.Gate, C.Station) / 100.0f, *Here.ToCompactString());
			}
			// Stuck (a jam of crawlers in a tunnel, a corner of rock): 3 s with no progress and they step on along the route.
			if (Foe.ProgressAt <= 0.0 || SF > Foe.BestS + 40.0f)
			{
				Foe.BestS = FMath::Max(Foe.BestS, SF);
				Foe.ProgressAt = Now;
			}
			else if (Now - Foe.ProgressAt > 3.0)
			{
				const FVector Step = MineSpineAt(Foe.Gate, Foe.BestS + 200.0f);
				UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] %s was stuck at %s in %s; steps on to %.0f m"), *Foe.Name, *Here.ToCompactString(), C.Name,
					(Foe.BestS + 200.0f) / 100.0f);
				Body->TeleportTo(GetActorLocation() + Step + FVector(0, 0, 110.0f), Body->GetActorRotation(), false, true);
				Body->ForgetFall(2.0);
				Foe.BestS += 200.0f;
				Foe.ProgressAt = Now;
				continue;
			}
			FVector Goal = MineSpineAt(Foe.Gate, SF + 260.0f);
			if (FVector::Dist2D(Here, C.Station) < 500.0f)
			{
				Goal = C.Station;
			}
			const FVector Dir = FVector(Goal.X - Here.X, Goal.Y - Here.Y, 0.0f).GetSafeNormal();
			if (!Dir.IsNearlyZero())
			{
				Body->SetMovementSpeedOverride(Foe.Speed);
				Body->AddMovementInput(Dir, 1.0f);
				Body->SetActorRotation(FRotator(0.0f, Dir.Rotation().Yaw, 0.0f));
			}
			continue;
		}
		// A crew that holds its stop walks into the cage while it is docked there (one talked into waiting only once the
		// crawlers are in, if it agreed to share). Riding, it just stands there.
		const bool bHolds = Foe.bCrew && !(MineCrewAngry & Bit);
		// Crawlers already in the cage keep it (2026-11-30, Zoe: rivals "try to board the elevator even if there are players
		// there already"). A crew that holds its stop waits on the landing for the next one, unless it agreed to share.
		bool bPlayersIn = false;
		for (const FWho& W : Living)
		{
			bPlayersIn |= IsCageRider(W.Crawler);
		}
		const bool bMayBoard = !bPlayersIn || (MineCrewShare & Bit);
		if (bHolds && Foe.bArrived && (bRiding || (bMayBoard && Cage.Dock == Foe.Gate && StopGateOpen(Foe.Gate, Cage) && (!(MineCrewYield & Bit) || (MineCrewShare & Bit)))))
		{
			Body->bSiegeFight = false;
			Body->ForgetTarget();
			const FVector In = FVector(0.0f, 0.0f, Cage.Z) - Here;
			if (!bRiding || In.Size2D() > 110.0f)
			{
				const FVector Dir = FVector(In.X, In.Y, 0.0f).GetSafeNormal();
				Body->SetMovementSpeedOverride(Foe.Speed);
				Body->AddMovementInput(Dir, 1.0f);
				Body->SetActorRotation(FRotator(0.0f, Dir.Rotation().Yaw, 0.0f));
			}
			continue;
		}
		// Who it is after: the nearest crawler in its corridor. A crew stays at its stop until a fight starts.
		const FWho* Target = nullptr;
		float Best = bHolds ? 0.0f : 2600.0f;
		for (const FWho& W : Living)
		{
			const float D = FVector::Dist(W.Local, Here);
			if (W.Gate == Foe.Gate && D < Best && !InCanteen(W.Local))
			{
				Best = D;
				Target = &W;
			}
		}
		// A monster goes for rival crawlers in its tunnel too (2026-11-30), whichever is nearer.
		FWho RivalWho{ nullptr, FVector::ZeroVector, -1 };
		if (!Foe.bCrew)
		{
			for (const FMineFoe& Other : MineFoes)
			{
				ADCCEnemyCharacter* R = Other.Body.Get();
				if (!Other.bCrew || Other.Gate != Foe.Gate || !R || !R->IsAlive() || IsCageRider(R))
				{
					continue;
				}
				const FVector L = R->GetActorLocation() - O - FVector(0, 0, 90.0f);
				const float D = FVector::Dist(L, Here);
				if (D < Best)
				{
					Best = D;
					RivalWho = { R, L, Foe.Gate };
					Target = &RivalWho;
				}
			}
		}
		if (!Target)
		{
			Body->bSiegeFight = false;
			Body->ForgetTarget();
			if (bHolds)
			{
				// Face whoever walks up to the stop.
				for (const FWho& W : Living)
				{
					if (FVector::Dist(W.Local, Here) < 900.0f)
					{
						Body->SetActorRotation(FRotator(0.0f, (W.Local - Here).Rotation().Yaw, 0.0f));
					}
				}
			}
			continue;
		}
		const FVector To = Target->Local - Here;
		const bool bReach = To.Size2D() < 260.0f && FMath::Abs(To.Z) < 170.0f;
		Body->bSiegeFight = bReach;
		if (bReach && To.Size2D() < Body->AttackRange * 0.7f)
		{
			continue; // close enough: the AI swings
		}
		FVector Goal = Target->Local;
		const float SF = MineSpineS(Foe.Gate, Here), SP = MineSpineS(Foe.Gate, Target->Local);
		if (FMath::Abs(SF - SP) > 350.0f && !bReach)
		{
			Goal = MineSpineAt(Foe.Gate, SF + FMath::Sign(SP - SF) * 260.0f);
		}
		const FVector Dir = FVector(Goal.X - Here.X, Goal.Y - Here.Y, 0.0f).GetSafeNormal();
		if (!Dir.IsNearlyZero())
		{
			Body->SetMovementSpeedOverride(Foe.Speed);
			Body->AddMovementInput(Dir, 1.0f);
			Body->SetActorRotation(FRotator(0.0f, Dir.Rotation().Yaw, 0.0f));
		}
	}
}

// ---- The cage (2026-11-29) -------------------------------------------------------------------------------------------
// Zoe: "there's only one cage, and it doesn't even start until someone makes it to the top. The eruption goes off either
// way. And the cage bars are 'open' on the way up, and 'closed' on the way down. So other players who are waiting for the
// cage or monsters on the other floors can attack you as you pass by and when the cage opens on their floor. The elevator
// starts at the top, plummets to the bottom safely, with doors closed. Then, it raises, with doors opening on every floor
// to let crawlers in / let them attack you or if you're too late, let the lava in. Hiss can announce all of this like
// it's a game show or sporting event."
//
// A fixed loop every machine works out from CageStartedAt (replicated), so riders stand on the same floor everywhere:
//   the drop, summit to Junction, bars shut (30 s) - the Junction (10 s) - up to Lucky Tuesday - its stop (7 s) - up to
//   High Camp - its stop - up to the Upper Workings - its stop - up to the summit - the summit (12 s) - the drop again.
// A stop's gate opens while the cage is docked there, and for a moment as it passes on the way up. A flooded stop opens
// for 2 s and lets the lava in. Six to a cage: whoever got in at this stop past six is put back on the landing as it
// leaves. A crew that still holds its stop gets in first.

namespace DCCCage
{
	struct FLeg { float Z0; float Z1; float Len; int32 Dock; bool bClosed; };
	constexpr float DropSeconds = 30.0f;
	constexpr float JunctionDock = 10.0f;
	constexpr float StopDock = 7.0f;
	constexpr float SummitDock = 12.0f;
	constexpr float UpSpeed = 650.0f;   // cm/s
	constexpr float LavaOpenSeconds = 2.0f;
	constexpr double SummitHold = 2.0;  // standing in it at the summit this long starts it

	/** The Mountain round (?Mountain=1), as DCCArcadeGames.cpp tells it. */
	bool MountainRun(const UWorld* World)
	{
		const TCHAR* Value = World ? World->URL.GetOption(TEXT("Mountain="), nullptr) : nullptr;
		return Value && Value[0] != TEXT('\0');
	}

	const TArray<FLeg>& Legs()
	{
		static const TArray<FLeg> L = []()
		{
			TArray<FLeg> Out;
			const float Top = ADCCArcadeClimb::StopZ(4);
			Out.Add({ Top, 0.0f, DropSeconds, -1, true });
			Out.Add({ 0.0f, 0.0f, JunctionDock, 3, false });
			float Z = 0.0f;
			for (int32 g = 0; g < 3; ++g)
			{
				const float Next = ADCCArcadeClimb::StopZ(g);
				Out.Add({ Z, Next, (Next - Z) / UpSpeed + 1.5f, -1, false });
				Out.Add({ Next, Next, StopDock, g, false });
				Z = Next;
			}
			Out.Add({ Z, Top, (Top - Z) / UpSpeed + 1.5f, -1, false });
			Out.Add({ Top, Top, SummitDock, 4, false });
			return Out;
		}();
		return L;
	}

	float LapSeconds()
	{
		float T = 0.0f;
		for (const FLeg& Leg : Legs())
		{
			T += Leg.Len;
		}
		return T;
	}

	const TCHAR* DockName(int32 Dock)
	{
		switch (Dock)
		{
		case 0: return TEXT("Lucky Tuesday");
		case 1: return TEXT("High Camp");
		case 2: return TEXT("the Upper Workings");
		case 3: return TEXT("the Junction");
		default: return TEXT("the summit");
		}
	}

	struct FHissLine { FString Row, Tag, Text; };
	const TArray<FHissLine>& HissLines()
	{
		static TArray<FHissLine> Lines;
		static bool bLoaded = false;
		if (bLoaded)
		{
			return Lines;
		}
		bLoaded = true;
		const FString Candidates[] = {
			FPaths::Combine(FPaths::ProjectDir(), TEXT("SourceArt/Voice/NPC/talkshow_lines.json")),
			FPaths::Combine(FPaths::ProjectDir(), TEXT("Voice/NPC/talkshow_lines.json")),
		};
		for (const FString& Path : Candidates)
		{
			FString Raw;
			TSharedPtr<FJsonObject> Root;
			if (FFileHelper::LoadFileToString(Raw, *Path) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw), Root) && Root.IsValid())
			{
				for (const TSharedPtr<FJsonValue>& Value : Root->GetArrayField(TEXT("lines")))
				{
					const TSharedPtr<FJsonObject> O = Value->AsObject();
					if (O.IsValid() && O->GetStringField(TEXT("tag")).StartsWith(TEXT("MC_")))
					{
						Lines.Add({ O->GetStringField(TEXT("row")), O->GetStringField(TEXT("tag")), O->GetStringField(TEXT("text")) });
					}
				}
				break;
			}
		}
		UE_LOG(LogTemp, Log, TEXT("[DCC Cage] %d Hiss lines"), Lines.Num());
		return Lines;
	}

	float LineSeconds(const FString& Text)
	{
		TArray<FString> Words;
		Text.ParseIntoArrayWS(Words);
		return FMath::Max(2.8f, Words.Num() / 2.6f) + 0.6f;
	}

	/** Takes a seat: on their feet. A crawler who is down (unconscious, rolling death saves) or dead does not count toward
	 *  the cage's six, so nobody is kept out by a body (Zoe, 2026-11-29). */
	bool Seated(const ADCCCharacterBase* Body)
	{
		return Body && Body->IsAlive() && !Body->IsDowned() && !Body->IsDead();
	}
}

float ADCCArcadeClimb::StopZ(int32 Gate)
{
	if (Gate >= 0 && Gate < 3 && MineCorridors().IsValidIndex(Gate))
	{
		return MineCorridors()[Gate].Station.Z;
	}
	return Gate == 3 ? 0.0f : TopZ;
}

ADCCArcadeClimb::FCageNow ADCCArcadeClimb::CageNow() const
{
	FCageNow N;
	if (CageStartedAt < -1.0e8)
	{
		N.Z = TopZ;
		N.Dock = 4;
		return N;
	}
	N.bRunning = true;
	const TArray<DCCCage::FLeg>& Legs = DCCCage::Legs();
	const float Lap = DCCCage::LapSeconds();
	const double T = FMath::Max(0.0, ServerTime() - CageStartedAt);
	const int64 LapN = int64(T / Lap);
	float t = float(T - double(LapN) * Lap);
	for (int32 i = 0; i < Legs.Num(); ++i)
	{
		const DCCCage::FLeg& Leg = Legs[i];
		if (t < Leg.Len || i == Legs.Num() - 1)
		{
			N.Leg = int32(LapN * Legs.Num() + i);
			N.LegT = FMath::Min(t, Leg.Len);
			N.LegLen = Leg.Len;
			N.Dock = Leg.Dock;
			N.bClosed = Leg.bClosed;
			if (Leg.Dock >= 0)
			{
				N.Z = Leg.Z0;
			}
			else
			{
				// Eased at both ends, so riders are not thrown off when it starts and stops.
				const float A = FMath::Clamp(N.LegT / Leg.Len, 0.0f, 1.0f);
				N.Z = FMath::Lerp(Leg.Z0, Leg.Z1, A * A * (3.0f - 2.0f * A));
				N.bGoingUp = Leg.Z1 > Leg.Z0;
			}
			break;
		}
		t -= Leg.Len;
	}
	if (N.Dock >= 0 && N.Dock < 3 && IsErupting() && ServerTime() - ButtonPressedAt >= GateFloodSeconds(N.Dock))
	{
		N.bLavaIn = N.LegT < DCCCage::LavaOpenSeconds;
	}
	return N;
}

bool ADCCArcadeClimb::StopGateOpen(int32 Gate, const FCageNow& Cage) const
{
	if (!Cage.bRunning)
	{
		return false;
	}
	const bool bFlooded = IsErupting() && ServerTime() - ButtonPressedAt >= GateFloodSeconds(Gate);
	if (Cage.Dock == Gate)
	{
		return !bFlooded || Cage.bLavaIn;
	}
	return Cage.bGoingUp && !bFlooded && FMath::Abs(Cage.Z - StopZ(Gate)) < 250.0f;
}

bool ADCCArcadeClimb::IsCageRider(const AActor* Who) const
{
	if (!Who || !DCCCage::MountainRun(GetWorld()))
	{
		return false;
	}
	const FVector Local = Who->GetActorLocation() - GetActorLocation();
	const float Feet = Local.Z - 90.0f;
	const float Z = CageNow().Z;
	return FMath::Abs(Local.X) < DCCMineArt::Shaft - 5.0f && FMath::Abs(Local.Y) < DCCMineArt::Shaft - 5.0f && Feet > Z - 60.0f && Feet < Z + 320.0f;
}

bool ADCCArcadeClimb::NearMinerNote(const AActor* Who) const
{
	if (!Who)
	{
		return false;
	}
	const FVector D = Who->GetActorLocation() - (GetActorLocation() + FVector(0.0f, 0.0f, CenterZ) + CenterMinerNote());
	return FVector::Dist2D(D, FVector::ZeroVector) < 330.0f && FMath::Abs(D.Z) < 300.0f;
}

int32 ADCCArcadeClimb::CageSeatsTaken() const
{
	int32 N = 0;
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
	{
		N += (It->IsCrawler() && DCCCage::Seated(*It) && IsCageRider(*It)) ? 1 : 0;
	}
	return N;
}

bool ADCCArcadeClimb::NearCage(const AActor* Who) const
{
	if (!Who || !DCCCage::MountainRun(GetWorld()))
	{
		return false;
	}
	const FVector Local = Who->GetActorLocation() - GetActorLocation();
	const float Feet = Local.Z - 90.0f;
	const float Z = CageNow().Z;
	return FMath::Abs(Local.X) < DCCMineArt::Shaft + 700.0f && FMath::Abs(Local.Y) < DCCMineArt::Shaft + 700.0f
		&& Feet > Z - 150.0f && Feet < Z + 400.0f;
}

FVector ADCCArcadeClimb::CageLanding(int32 Dock, int32 Slot) const
{
	const FVector O = GetActorLocation();
	if (Dock >= 0 && Dock < 3 && MineCorridors().IsValidIndex(Dock))
	{
		const FMineCorridor& C = MineCorridors()[Dock];
		const FVector Across(-C.StationOut.Y, C.StationOut.X, 0.0f);
		return O + C.Station + C.StationOut * (260.0f + (Slot / 3) * 90.0f) + Across * ((Slot % 3 - 1) * 110.0f) + FVector(0, 0, 110.0f);
	}
	if (Dock == 3)
	{
		return O + FVector(-200.0f + Slot * 80.0f, -450.0f, 110.0f);
	}
	return O + FVector(DCCMineArt::Shaft + 220.0f, (Slot - 2) * 80.0f, TopZ + 110.0f);
}

void ADCCArcadeClimb::DebugStartCage()
{
	if (CageStartedAt < -1.0e8)
	{
		StartCage(nullptr);
	}
}

void ADCCArcadeClimb::DebugGivePoints(ADCCCharacterBase* Who, int32 Amount)
{
	if (Who)
	{
		AddPoints(Who->GetPlayerState(), Amount, TEXT("dev"));
	}
}

bool ADCCArcadeClimb::PlayersMayFight(const ADCCCharacterBase* A, const ADCCCharacterBase* B) const
{
	if (!A || !B || !DCCCage::MountainRun(GetWorld()))
	{
		return false;
	}
	const FCageNow Cage = CageNow();
	if (!Cage.bRunning || Cage.bClosed)
	{
		return false;
	}
	const bool bRideA = IsCageRider(A), bRideB = IsCageRider(B);
	if (bRideA == bRideB || FVector::Dist(A->GetActorLocation(), B->GetActorLocation()) > 800.0f)
	{
		return false;
	}
	// Somebody in the cage and somebody on a landing whose gate is open to it.
	const int32 Gate = MineGateAtStop(bRideA ? B : A);
	return Gate >= 0 && StopGateOpen(Gate, Cage);
}

void ADCCArcadeClimb::CageHiss(const TCHAR* Tag, bool bForce)
{
	const double Now = ServerTime();
	if (!bForce && Now < HissQuietUntil)
	{
		return;
	}
	TArray<const DCCCage::FHissLine*> Pool;
	for (const DCCCage::FHissLine& Line : DCCCage::HissLines())
	{
		if (Line.Tag == Tag && !HissUsed.Contains(Line.Row))
		{
			Pool.Add(&Line);
		}
	}
	if (Pool.IsEmpty())
	{
		for (const DCCCage::FHissLine& Line : DCCCage::HissLines())
		{
			if (Line.Tag == Tag)
			{
				HissUsed.Remove(Line.Row);
				Pool.Add(&Line);
			}
		}
	}
	if (Pool.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[DCC Cage] no Hiss line tagged %s"), Tag);
		return;
	}
	const DCCCage::FHissLine* Line = Pool[FMath::RandRange(0, Pool.Num() - 1)];
	HissUsed.Add(Line->Row);
	HissQuietUntil = Now + DCCCage::LineSeconds(Line->Text);
	UE_LOG(LogTemp, Log, TEXT("[DCC Cage] Hiss %s: %s"), *Line->Row, *Line->Text);
	Multicast_CageHiss(Line->Row, Line->Text);
}

void ADCCArcadeClimb::Multicast_CageHiss_Implementation(const FString& Row, const FString& Text)
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	// On every speaker on the mountain, right at the listener.
	const FString Wav = DCCVoice::FindLine(TEXT("Hiss"), FName(*Row));
	if (!Wav.IsEmpty() && PC->PlayerCameraManager)
	{
		DCCVoice::PlayAt(this, Wav, PC->PlayerCameraManager->GetCameraLocation(), 1.4f);
	}
	if (ADCCHUD* Hud = Cast<ADCCHUD>(PC->GetHUD()))
	{
		Hud->ShowBroadcast(TEXT("Hiss Cranson"), Text, DCCCage::LineSeconds(Text) + 0.8f);
	}
}

void ADCCArcadeClimb::StartCage(APlayerState* Who, const FString& RivalName)
{
	CageStartedAt = ServerTime();
	CageLastLeg = -1;
	CageBoarded.Reset();
	CageSummitSince.Reset();
	CageHiss(Who ? TEXT("MC_START") : TEXT("MC_RIVAL"), true);
	const FString Name = Who ? Who->GetPlayerName() : (RivalName.IsEmpty() ? FString(TEXT("A rival crew")) : RivalName);
	UE_LOG(LogTemp, Log, TEXT("[DCC Cage] %s started the cage"), *Name);
	if (Who)
	{
		AddPoints(Who, 100, TEXT("started the cage"));
	}
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	for (APlayerController* PC : Players)
	{
		if (ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr)
		{
			if (Crawler->Wallet)
			{
				Crawler->Wallet->Tell(FString::Printf(TEXT("%s reached the summit and started the cage. It drops to the Junction, then climbs back up, opening at every stop."),
					*Name));
			}
		}
	}
}

void ADCCArcadeClimb::TickCage()
{
	UWorld* World = GetWorld();
	if (!World || bPaidOut)
	{
		return;
	}
	const FCageNow Cage = CageNow();
	const double Now = ServerTime();
	TArray<APlayerController*> Players;
	GetPlayers(Players);

	TickSummitRivals(Cage);
	if (CageStartedAt > -1.0e8 && !Cage.bRunning)
	{
		return; // a rival just started it
	}
	if (!Cage.bRunning)
	{
		// Parked at the summit: whoever stands in it for 2 s sends it down.
		for (APlayerController* PC : Players)
		{
			ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			APlayerState* PS = PC ? PC->PlayerState : nullptr;
			if (!Crawler || !PS || !DCCCage::Seated(Crawler) || !IsCageRider(Crawler))
			{
				CageSummitSince.Remove(PS);
				continue;
			}
			if (!CageSummitSince.Contains(PS))
			{
				CageSummitSince.Add(PS, Now);
				if (Crawler->Wallet)
				{
					Crawler->Wallet->Tell(TEXT("You're in the cage. Hold still: it drops in 2 seconds, and everyone in it rides to the Junction."));
				}
			}
			else if (Now - CageSummitSince[PS] >= DCCCage::SummitHold)
			{
				StartCage(PS);
				return;
			}
		}
		return;
	}

	if (Cage.Leg != CageLastLeg)
	{
		const TArray<DCCCage::FLeg>& Legs = DCCCage::Legs();
		if (CageLastLeg >= 0)
		{
			const int32 Was = Legs[CageLastLeg % Legs.Num()].Dock;
			if (Was >= 0)
			{
				CageDeparts(Was, CageLastLeg);
			}
		}
		const bool bFirst = CageLastLeg < 0;
		CageLastLeg = Cage.Leg;
		if (Cage.Dock >= 0)
		{
			CageArrives(Cage.Dock, Cage);
		}
		else if (Cage.bClosed && !bFirst)
		{
			CageHiss(TEXT("MC_DROP"));
		}
		else if (Cage.Leg % Legs.Num() == 2)
		{
			CageHiss(TEXT("MC_UP"));
		}
	}

	// Who is aboard, and since which leg (so the six-seat rule puts back the last ones in). Riders never take fall damage.
	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		ADCCCharacterBase* Body = *It;
		if (DCCCage::Seated(Body) && IsCageRider(Body))
		{
			CageBoarded.FindOrAdd(Body, Cage.Leg);
			Body->ForgetFall(1.0); // the cage is not a fall, for crawlers or rivals

		}
		else
		{
			CageBoarded.Remove(Body);
		}
	}
}

void ADCCArcadeClimb::CageArrives(int32 Dock, const FCageNow& Cage)
{
	UE_LOG(LogTemp, Log, TEXT("[DCC Cage] docks at %s%s"), DCCCage::DockName(Dock), Cage.bLavaIn ? TEXT(" (flooded)") : TEXT(""));
	const FVector O = GetActorLocation();
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	auto TellNear = [&](const FString& Message)
	{
		for (APlayerController* PC : Players)
		{
			ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			if (!Crawler || !Crawler->Wallet)
			{
				continue;
			}
			const FVector Local = Crawler->GetActorLocation() - O - FVector(0, 0, 90.0f);
			if (IsCageRider(Crawler) || (Dock < 3 && MineCorridorAt(Local) == Dock))
			{
				Crawler->Wallet->Tell(Message);
			}
		}
	};
	if (Dock == 3)
	{
		CageHiss(TEXT("MC_JUNCTION"), true);
		TellNear(TEXT("The Junction. Step off: you're safe down here. Stay on and it takes you back up."));
		// Rivals who rode down from the summit run off toward the Center.
		for (int32 i = SummitRivals.Num() - 1; i >= 0; --i)
		{
			ADCCEnemyCharacter* Body = SummitRivals[i].Get();
			if (Body && IsCageRider(Body))
			{
				UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] %s rode down from the summit and got off at the Junction"), *Body->DisplayName.ToString().Replace(TEXT("\n"), TEXT(" ")));
				SummitRivals.RemoveAt(i);
				StepOffAtJunction(Body);
			}
		}
		// A crew that rode down runs off toward the Center.
		for (int32 i = MineFoes.Num() - 1; i >= 0; --i)
		{
			if (!MineFoes.IsValidIndex(i))
			{
				continue;
			}
			const FMineFoe Foe = MineFoes[i];
			ADCCEnemyCharacter* Body = Foe.Body.Get();
			if (Foe.bCrew && Body && IsCageRider(Body))
			{
				UE_LOG(LogTemp, Log, TEXT("[DCC Cage] %s gets off at the Junction"), *Body->DisplayName.ToString().Replace(TEXT("\n"), TEXT(" ")));
				MineFoes.RemoveAt(i);
				StepOffAtJunction(Body);
				if (MineCrewCount(Foe.Gate) == 0)
				{
					RemoveMineCrew(Foe.Gate);
				}
			}
		}
		return;
	}
	if (Dock == 4)
	{
		CageHiss(TEXT("MC_SUMMIT"));
		TellNear(FString::Printf(TEXT("The summit. It drops in %d seconds, bars shut, straight to the Junction."), int32(DCCCage::SummitDock)));
		return;
	}
	if (Cage.bLavaIn)
	{
		CageHiss(TEXT("MC_LAVA"), true);
		TellNear(FString::Printf(TEXT("The cage opens on %s. The floor is lava, and so is the cage for a moment."), DCCCage::DockName(Dock)));
		return;
	}
	CageHiss(MineCrewHolds(Dock) ? TEXT("MC_CREW_BOARD") : TEXT("MC_DOORS"));
	TellNear(FString::Printf(TEXT("The cage is at %s. Doors open for %d seconds. Six to a cage."), DCCCage::DockName(Dock), int32(DCCCage::StopDock)));
}

void ADCCArcadeClimb::CageDeparts(int32 Dock, int32 Leg)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	// Monsters do not ride. Whoever followed a crawler in is put back on the landing.
	int32 Slot = 0;
	struct FAboard { ADCCCharacterBase* Body; bool bPlayer; bool bCrewHere; bool bNew; };
	TArray<FAboard> Aboard;
	int32 Unseated = 0; // crawlers lying in the cage, down or dead: no seat, so they never push anyone out
	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		ADCCCharacterBase* Body = *It;
		if (!IsCageRider(Body))
		{
			continue;
		}
		const FMineFoe* Foe = MineFoes.FindByPredicate([Body](const FMineFoe& F) { return F.Body.Get() == Body; });
		const bool bPlayer = Body->IsPlayerControlled();
		const bool bSummitRival = IsSummitRival(Body);
		if (!DCCCage::Seated(Body))
		{
			Unseated += bPlayer || (Foe && Foe->bCrew) || bSummitRival ? 1 : 0;
			continue;
		}
		if (!bPlayer && !(Foe && Foe->bCrew) && !bSummitRival)
		{
			Body->TeleportTo(CageLanding(Dock, Slot++), Body->GetActorRotation(), false, true);
			continue;
		}
		const int32* Since = CageBoarded.Find(Body);
		Aboard.Add({ Body, bPlayer, (Foe && Foe->bCrew && Foe->Gate == Dock) || (Dock == 4 && bSummitRival), !Since || *Since >= Leg });
	}
	// Six to a cage. The ones who got in at this stop go back out, crawlers before a crew that holds its stop, and the
	// crew first when it was talked, paid or scared into waiting.
	int32 Over = Aboard.Num() - MineCageCapacity;
	if (Over > 0)
	{
		// At the summit, the crawlers who climbed it keep their seats before any rival.
		const bool bCrewWaits = Dock == 4 || (Dock < 3 && ((MineCrewYield | MineCrewShare) & (1 << Dock)));
		Aboard.Sort([bCrewWaits](const FAboard& A, const FAboard& B)
		{
			if (A.bNew != B.bNew) return A.bNew;                 // newcomers first
			if (A.bCrewHere != B.bCrewHere) return bCrewWaits ? A.bCrewHere : B.bCrewHere;
			return false;
		});
		int32 Put = 0;
		for (const FAboard& A : Aboard)
		{
			if (Over <= 0 || !A.bNew)
			{
				break;
			}
			A.Body->ForgetFall(3.0);
			A.Body->TeleportTo(CageLanding(Dock, Slot++), A.Body->GetActorRotation(), false, true);
			if (A.bPlayer && A.Body->Wallet)
			{
				A.Body->Wallet->Tell(TEXT("Six to a cage, and you were seventh. You're back on the landing. It comes round again."));
			}
			--Over;
			++Put;
		}
		if (Put > 0)
		{
			CageHiss(TEXT("MC_FULL"), true);
			UE_LOG(LogTemp, Log, TEXT("[DCC Cage] full at %s: %d put back"), DCCCage::DockName(Dock), Put);
		}
	}
	// A crew talked out of this ride gets in next time round.
	if (Dock < 3)
	{
		MineCrewYield &= ~uint8(1 << Dock);
		MineCrewShare &= ~uint8(1 << Dock);
	}
	// Anyone from the crew left standing on the landing with the lava in the tunnel screams after it.
	if (Dock < 3 && MineLavaS(Dock) >= 0.0f)
	{
		for (const FMineFoe& Foe : MineFoes)
		{
			ADCCEnemyCharacter* Left = Foe.Body.Get();
			if (Foe.bCrew && Foe.Gate == Dock && Foe.bArrived && Left && Left->IsAlive() && !IsCageRider(Left))
			{
				RivalSay(Left, TEXT("LEFT_BEHIND"), true);
				break;
			}
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Cage] leaves %s with %d aboard (%d down or dead in it, not counted)"), DCCCage::DockName(Dock),
		FMath::Min(Aboard.Num(), MineCageCapacity), Unseated);
}

void ADCCArcadeClimb::ClientTickCage()
{
	const FCageNow Cage = CageNow();
	const FVector O = GetActorLocation();
	if (AActor* Car = ElevatorCar.Get())
	{
		const FVector Want = O + FVector(0.0f, 0.0f, Cage.Z - 20.0f);
		if (!Car->GetActorLocation().Equals(Want, 0.5f))
		{
			Car->SetActorLocation(Want);
		}
	}
	auto Show = [](AActor* Part, bool bOn)
	{
		if (Part && Part->IsHidden() == bOn)
		{
			Part->SetActorHiddenInGame(!bOn);
			Part->SetActorEnableCollision(bOn);
		}
	};
	// The bars ride with the car, shut only on the drop.
	for (int32 i = 0; i < CageBarParts.Num() && i < CageBarOffsets.Num(); ++i)
	{
		if (AActor* Part = CageBarParts[i].Get())
		{
			const FVector Want = O + CageBarOffsets[i] + FVector(0.0f, 0.0f, Cage.Z);
			if (!Part->GetActorLocation().Equals(Want, 0.5f))
			{
				Part->SetActorLocation(Want);
			}
			Show(Part, Cage.bClosed);
		}
	}
	// The hatch over the shaft's mouth whenever the car is not up there.
	Show(ShaftHatch.Get(), Cage.bRunning && Cage.Z < TopZ - 400.0f);
	for (int32 g = 0; g < 3; ++g)
	{
		const bool bOpen = StopGateOpen(g, Cage);
		for (const TWeakObjectPtr<AActor>& Part : StopGateParts[g])
		{
			Show(Part.Get(), !bOpen);
		}
	}
}

// ---- Rivals arriving (2026-11-29) -------------------------------------------------------------------------------------
// The nineteen rival crawlers climb in DCCArcadeGames.cpp (TickMountainRivals) and hand themselves over here: through a
// gate they walk the corridor to its cage stop and wait there as its crew (TickMineFoes); at the top they take the cage,
// and start it if nobody has. Nobody is ever spawned to replace a rival who died on the way.

bool ADCCArcadeClimb::RivalGateOpen(int32 Gate) const
{
	return !IsErupting() || ServerTime() - ButtonPressedAt < GateFloodSeconds(Gate) - 20.0;
}

void ADCCArcadeClimb::AdmitRivalToMine(ADCCEnemyCharacter* Body, int32 Gate, const FString& Name)
{
	if (!Body || !MineCorridors().IsValidIndex(Gate))
	{
		return;
	}
	const FMineCorridor& C = MineCorridors()[Gate];
	RivalSay(Body, TEXT("GOT_IN")); // at the pad, where the crawlers behind them can hear
	Body->bPoseClimbing = false;
	Body->RestartLoopAnimation();
	Body->TeleportTo(GatePad(Gate) + FVector(-150.0f, 0.0f, 110.0f), FRotator(0.0f, 180.0f, 0.0f), false, true);
	Body->ForgetFall(2.0);
	Body->bSiegeMarch = true;
	Body->bSiegeFight = false;
	Body->AggroRadius = 500.0f;
	Body->LeashRadius = 4000.0f;
	FMineFoe Foe;
	Foe.Body = Body;
	Foe.Gate = Gate;
	Foe.bCrew = true;
	Foe.bArrived = false;
	Foe.Name = Name;
	Foe.Worth = 25;
	Foe.Speed = 360.0f;
	Foe.LastHp = Body->Stats ? Body->Stats->CurrentHitPoints : 0;
	MineFoes.Add(Foe);
	UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] %s went in at the %s gate"), *Name, C.Name);
	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(FString::Printf(TEXT("Hiss Cranson: %s ducks into %s. Smart. Or scared. Same thing."), *Name, C.Name)));
}

void ADCCArcadeClimb::AdmitRivalToSummit(ADCCEnemyCharacter* Body, const FString& Name)
{
	if (!Body)
	{
		return;
	}
	const FVector O = GetActorLocation();
	const FVector At = O + FVector(FMath::FRandRange(-700.0f, -380.0f), FMath::FRandRange(-500.0f, 500.0f), TopZ + 110.0f);
	Body->TeleportTo(At, FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), false, true);
	Body->ForgetFall(2.0);
	Body->bSiegeMarch = true;
	Body->bSiegeFight = false;
	SummitRivals.Add(Body);
	Body->bPoseClimbing = false;
	Body->RestartLoopAnimation();
	RivalSay(Body, TEXT("REACH_TOP"), true);
	UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] %s made the summit"), *Name);
	// First to the top presses the button and goes (2026-11-29, Zoe: "if the NPCs get there first that's fine").
	if (!IsErupting())
	{
		PressButton(nullptr, Name);
	}
	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(FString::Printf(TEXT("Hiss Cranson: %s is on top of the mountain! A rival, folks. Boo. Respectfully."), *Name)));
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	for (APlayerController* PC : Players)
	{
		if (ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr)
		{
			if (Crawler->Wallet)
			{
				Crawler->Wallet->Tell(FString::Printf(TEXT("%s, a rival, made the summit."), *Name));
			}
		}
	}
}

bool ADCCArcadeClimb::IsSummitRival(const AActor* Who) const
{
	return Who && SummitRivals.ContainsByPredicate([Who](const TWeakObjectPtr<ADCCEnemyCharacter>& R) { return R.Get() == Who; });
}

FString ADCCArcadeClimb::SummitRivalName() const
{
	for (const TWeakObjectPtr<ADCCEnemyCharacter>& R : SummitRivals)
	{
		if (const ADCCEnemyCharacter* Body = R.Get())
		{
			if (Body->IsAlive())
			{
				FString Name = Body->DisplayName.ToString();
				int32 Cut = INDEX_NONE;
				if (Name.FindChar(TEXT('\n'), Cut))
				{
					Name.LeftInline(Cut);
				}
				return Name;
			}
		}
	}
	return FString();
}

void ADCCArcadeClimb::TickSummitRivals(const FCageNow& Cage)
{
	const FVector O = GetActorLocation();
	const double Now = ServerTime();
	for (int32 i = SummitRivals.Num() - 1; i >= 0; --i)
	{
		ADCCEnemyCharacter* Body = SummitRivals[i].Get();
		if (!Body || !Body->IsAlive())
		{
			SummitRivals.RemoveAt(i);
			continue;
		}
		const bool bRider = IsCageRider(Body);
		if (bRider)
		{
			// In the cage. Parked up here, two seconds of that sends it down, the same as for a crawler.
			if (!Cage.bRunning)
			{
				const double Since = SummitRivalSince.FindOrAdd(Body, Now);
				if (Now - Since >= DCCCage::SummitHold)
				{
					FString Name = Body->DisplayName.ToString();
					int32 Cut = INDEX_NONE;
					if (Name.FindChar(TEXT('\n'), Cut))
					{
						Name.LeftInline(Cut);
					}
					StartCage(nullptr, Name);
					return;
				}
			}
			continue;
		}
		SummitRivalSince.Remove(Body);
		// Into the cage whenever it is up here (parked, or docked between laps).
		if (!Cage.bRunning || Cage.Dock == 4)
		{
			// Beside the shaft: in, onto the cage's floor (2026-11-30: walking in, they ended up on the cage's roof, never counted
			// as riding, and stood up there for good).
			const FVector Here = Body->GetActorLocation() - O;
			if (FVector::Dist2D(Here, FVector::ZeroVector) < 650.0f)
			{
				const FVector Seat = O + FVector(FMath::FRandRange(-90.0f, 90.0f), FMath::FRandRange(-90.0f, 90.0f), Cage.Z + 110.0f);
				Body->TeleportTo(Seat, Body->GetActorRotation(), false, true);
				Body->ForgetFall(2.0);
				continue;
			}
			const FVector To = O + FVector(0.0f, 0.0f, TopZ) - Body->GetActorLocation();
			const FVector Dir = FVector(To.X, To.Y, 0.0f).GetSafeNormal();
			if (!Dir.IsNearlyZero())
			{
				Body->SetMovementSpeedOverride(300.0f);
				Body->AddMovementInput(Dir, 1.0f);
				Body->SetActorRotation(FRotator(0.0f, Dir.Rotation().Yaw, 0.0f));
			}
		}
	}
}

// ---- What the rivals say (2026-11-29) ---------------------------------------------------------------------------------
// Zoe: NPCs "screaming to let them in", "they don't want to fight but you can't leave them here in the lava". The lines
// live in SourceArt/Voice/NPC/rival_lines.json, by tag (LET_US_IN, SLIP, LAVA_BURN, GOT_IN, REACH_TOP, CREW_WAIT, STOP_LAVA,
// NO_FIGHT, LEFT_BEHIND, BEG_RIDE, YIELD_CHARM / _SCARED / _PAID, ANGRY), read once per round. They come up as the
// speaker's subtitle, to crawlers within 45 m. Not voiced yet.

namespace DCCRivalLines
{
	struct FLine { FString Tag, Text; };

	const TArray<FLine>& All()
	{
		static TArray<FLine> Lines;
		static bool bLoaded = false;
		if (bLoaded)
		{
			return Lines;
		}
		bLoaded = true;
		const FString Candidates[] = {
			FPaths::Combine(FPaths::ProjectDir(), TEXT("SourceArt/Voice/NPC/rival_lines.json")),
			FPaths::Combine(FPaths::ProjectDir(), TEXT("Voice/NPC/rival_lines.json")),
		};
		for (const FString& Path : Candidates)
		{
			FString Raw;
			TSharedPtr<FJsonObject> Root;
			if (FFileHelper::LoadFileToString(Raw, *Path) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw), Root) && Root.IsValid())
			{
				for (const TSharedPtr<FJsonValue>& Value : Root->GetArrayField(TEXT("lines")))
				{
					const TSharedPtr<FJsonObject> O = Value->AsObject();
					if (O.IsValid())
					{
						Lines.Add({ O->GetStringField(TEXT("tag")), O->GetStringField(TEXT("text")) });
					}
				}
				break;
			}
		}
		UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] %d lines of speech"), Lines.Num());
		return Lines;
	}
}

ADCCEnemyCharacter* ADCCArcadeClimb::MineCrewSpeaker(int32 Gate) const
{
	for (const FMineFoe& Foe : MineFoes)
	{
		ADCCEnemyCharacter* Body = Foe.Body.Get();
		if (Foe.bCrew && Foe.Gate == Gate && Foe.bArrived && Body && Body->IsAlive())
		{
			return Body;
		}
	}
	return nullptr;
}

void ADCCArcadeClimb::RivalSay(const ADCCEnemyCharacter* Body, const TCHAR* Tag, bool bForce)
{
	if (!Body || !HasAuthority())
	{
		return;
	}
	const double Now = ServerTime();
	if (!bForce)
	{
		if (Now < RivalQuietUntil || Now < HissQuietUntil)
		{
			return;
		}
		double& Next = RivalNextSay.FindOrAdd(Body, 0.0);
		if (Now < Next)
		{
			return;
		}
		Next = Now + FMath::FRandRange(9.0, 16.0);
	}
	TArray<const DCCRivalLines::FLine*> Pool;
	for (const DCCRivalLines::FLine& Line : DCCRivalLines::All())
	{
		if (Line.Tag == Tag && !RivalUsed.Contains(Line.Text))
		{
			Pool.Add(&Line);
		}
	}
	if (Pool.IsEmpty())
	{
		for (const DCCRivalLines::FLine& Line : DCCRivalLines::All())
		{
			if (Line.Tag == Tag)
			{
				RivalUsed.Remove(Line.Text);
				Pool.Add(&Line);
			}
		}
	}
	if (Pool.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[DCC Rivals] no line tagged %s"), Tag);
		return;
	}
	const DCCRivalLines::FLine* Line = Pool[FMath::RandRange(0, Pool.Num() - 1)];
	RivalUsed.Add(Line->Text);
	FString Name = Body->DisplayName.ToString();
	int32 Cut = INDEX_NONE;
	if (Name.FindChar(TEXT('\n'), Cut))
	{
		Name.LeftInline(Cut);
	}
	RivalQuietUntil = Now + 1.6; // two rivals do not shout over each other
	UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] %s (%s): %s"), *Name, Tag, *Line->Text);
	Multicast_RivalSays(Name, Line->Text, Body->GetActorLocation());
}

void ADCCArcadeClimb::Multicast_RivalSays_Implementation(const FString& Name, const FString& Text, const FVector& At)
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = PC && PC->IsLocalController() ? PC->GetPawn() : nullptr;
	if (!Pawn || FVector::Dist(Pawn->GetActorLocation(), At) > 4500.0f)
	{
		return;
	}
	if (ADCCHUD* Hud = Cast<ADCCHUD>(PC->GetHUD()))
	{
		Hud->ShowBroadcast(Name, Text, DCCCage::LineSeconds(Text) + 0.5f);
	}
}


// ---- Perception: the places of the mountain ------------------------------------------------------------------------------

FName ADCCArcadeClimb::PlaceFor(const ADCCCharacterBase* Who, FString& OutLabel) const
{
	const UWorld* World = GetWorld();
	const TCHAR* Run = World ? World->URL.GetOption(TEXT("Mountain="), nullptr) : nullptr;
	if (!Who || !Run || Run[0] == 0)
	{
		return Super::PlaceFor(Who, OutLabel);
	}
	const FVector Local = Who->GetActorLocation() - GetActorLocation();
	if (InCenter(Who))
	{
		OutLabel = TEXT("the Center");
		return TEXT("mtn_center");
	}
	const int32 Gate = MineCorridorAt(Local);
	if (Gate >= 0 && MineCorridors().IsValidIndex(Gate))
	{
		// A corridor is several places: the level you are nearest to.
		const FMineCorridor& C = MineCorridors()[Gate];
		int32 Best = 0;
		float BestD = TNumericLimits<float>::Max();
		for (int32 i = 0; i < C.Levels.Num(); ++i)
		{
			const float D = FVector::DistSquared(C.Levels[i], Local);
			if (D < BestD)
			{
				BestD = D;
				Best = i;
			}
		}
		OutLabel = FString::Printf(TEXT("%s, level %d"), C.Name, Best + 1);
		return FName(*FString::Printf(TEXT("mtn_mine%d_%d"), Gate, Best));
	}
	if (Local.Z > TopZ * 0.965f)
	{
		OutLabel = TEXT("the summit");
		return TEXT("mtn_summit");
	}
	// Out on the rock: a band every tenth of the climb, which you only see by being up there.
	const int32 Band = FMath::Clamp(int32(Local.Z / (TopZ * 0.1f)), 0, 9);
	OutLabel = FString::Printf(TEXT("the mountain at %d m"), int32(Band * TopZ * 0.1f / 100.0f));
	return FName(*FString::Printf(TEXT("mtn_band%d"), Band));
}


ADCCClimbPoint* ADCCArcadeClimb::RopeInReach(const ADCCCharacterBase* Who) const
{
	if (!Who || !GetWorld())
	{
		return nullptr;
	}
	for (TActorIterator<ADCCClimbPoint> It(GetWorld()); It; ++It)
	{
		if (It->bRope && !It->IsHidden() && It->IsWithinReach(Who))
		{
			return *It;
		}
	}
	return nullptr;
}

// Ropes you can climb (2026-11-30, Zoe: "We also need ropes to be climbable by players"). A rival who lowers a rope hangs
// 16 m of it below them while they hold the rock (drawn in ClientTick). Here each such rope gets a thin climb point from its
// foot to just under the holder, moved with them as they climb, so E puts a crawler on it with the ordinary climbing
// movement, pose and stamina. A rope whose holder lets go drops whoever is on it.
void ADCCArcadeClimb::TickRopePoints()
{
	UWorld* World = GetWorld();
	if (!World || !HasAuthority())
	{
		return;
	}
	const FVector O = GetActorLocation();
	TArray<FVector> Tops;
	TArray<FVector> Outs;
	for (TActorIterator<ADCCEnemyCharacter> It(World); It; ++It)
	{
		ADCCEnemyCharacter* Holder = *It;
		if (Holder->IsPlayerControlled() || !Holder->IsAlive() || !Holder->bPoseClimbing || !Holder->DisplayName.ToString().Contains(TEXT("rope")))
		{
			continue;
		}
		// The holder faces the rock; the rope hangs 1.3 m out from it, clear of ledges.
		const FVector Away = (-Holder->GetActorForwardVector()).GetSafeNormal2D();
		const FVector Top = Holder->GetActorLocation() + Away * 60.0f + FVector(0, 0, 40);
		if (Top.Z - O.Z >= 500.0f)
		{
			Tops.Add(Top);
			Outs.Add(Away);
		}
	}
	for (int32 i = 0; i < FMath::Max(Tops.Num(), RopePoints.Num()); ++i)
	{
		ADCCClimbPoint* Point = RopePoints.IsValidIndex(i) ? RopePoints[i].Get() : nullptr;
		if (i >= Tops.Num())
		{
			if (Point && !Point->IsHidden())
			{
				// The rope went with its holder: whoever was on it falls.
				for (TActorIterator<ADCCCharacterBase> C(World); C; ++C)
				{
					if (C->ActiveClimbPoint == Point)
					{
						C->ForceReleaseClimb();
					}
				}
				Point->SetActorHiddenInGame(true);
				Point->SetActorLocation(O - FVector(0, 0, 50000.0f));
			}
			continue;
		}
		if (!Point)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Point = World->SpawnActor<ADCCClimbPoint>(ADCCClimbPoint::StaticClass(), FTransform(Tops[i]), Params);
			if (!Point)
			{
				continue;
			}
			Point->bRope = true;
			Point->SetReplicateMovement(true);
			Point->ReachDistance = 170.0f;
			Point->ClimbSkillId = TEXT("Climbing");
			if (Point->Marker)
			{
				Point->Marker->SetVisibility(false);
			}
			RopePoints.SetNum(FMath::Max(RopePoints.Num(), i + 1));
			RopePoints[i] = Point;
		}
		const FVector Top = Tops[i];
		FVector Foot = Top - FVector(0, 0, 1600.0f);
		FHitResult Ground;
		if (World->LineTraceSingleByObjectType(Ground, Top - FVector(0, 0, 150.0f), Foot, FCollisionObjectQueryParams(ECC_WorldStatic)))
		{
			Foot = Ground.ImpactPoint;
		}
		const float Half = FMath::Max(100.0f, (Top.Z - Foot.Z) * 0.5f);
		Point->SetActorHiddenInGame(false);
		Point->SetActorLocation(FVector(Top.X, Top.Y, (Top.Z + Foot.Z) * 0.5f));
		if (Point->Surface)
		{
			Point->Surface->SetBoxExtent(FVector(30.0f, 30.0f, Half));
		}
		Point->ClimbTopZ = Top.Z - 120.0f;  // just under the holder's feet
		Point->ClimbBottomZ = Foot.Z;
		Point->WallNormal = Outs[i];        // a facing: climbers hang in front of the rope, looking at the rock
		Point->WallPoint = FVector(Top.X, Top.Y, (Top.Z + Foot.Z) * 0.5f);
	}
}

// Off the cage at the bottom (2026-11-30, Zoe: "the npcs just disappear when they reach the bottom... it'd be nice if they could
// walk onto the pad just for continuity"). They walk out onto the Junction landing in rows, done with the round and no threat
// to anyone (the Junction is safe), and stand there. Tidied away only after a minute and a half with no crawler near.
void ADCCArcadeClimb::StepOffAtJunction(ADCCEnemyCharacter* Body)
{
	if (!Body)
	{
		return;
	}
	const int32 N = JunctionWalkers.Num();
	FJunctionWalker Walker;
	Walker.Body = Body;
	// To the stairs down to the Center (the plate in the Junction), a little spread so they do not stack.
	Walker.Goal = GetActorLocation() + CenterStairPlate() + FVector(FMath::FRandRange(-60.0f, 60.0f), FMath::FRandRange(-60.0f, 60.0f), 110.0f);
	(void)N;
	Walker.Since = ServerTime();
	JunctionWalkers.Add(Walker);
	Body->bRivalHostile = false;
	Body->bSiegeMarch = true;
	Body->bSiegeFight = false;
	Body->ForgetTarget();
	Body->bPoseClimbing = false;
	Body->RestartLoopAnimation();
	if (UCharacterMovementComponent* Move = Body->GetCharacterMovement())
	{
		Move->SetMovementMode(MOVE_Walking);
		Move->GravityScale = 1.0f;
	}
}

void ADCCArcadeClimb::TickJunctionWalkers()
{
	UWorld* World = GetWorld();
	if (!World || !HasAuthority() || JunctionWalkers.IsEmpty())
	{
		return;
	}
	const double Now = ServerTime();
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	for (int32 i = JunctionWalkers.Num() - 1; i >= 0; --i)
	{
		FJunctionWalker& W = JunctionWalkers[i];
		ADCCEnemyCharacter* Body = W.Body.Get();
		if (!Body || !Body->IsAlive())
		{
			JunctionWalkers.RemoveAt(i);
			continue;
		}
		const FVector Here = Body->GetActorLocation();
		const FVector To(W.Goal.X - Here.X, W.Goal.Y - Here.Y, 0.0f);
		// On the plate: down to the fight.
		if (To.Size() <= 150.0f && RivalTakesStairs(Body))
		{
			JunctionWalkers.RemoveAt(i);
			continue;
		}
		if (To.Size() > 90.0f && Now - W.Since < 40.0)
		{
			Body->SetMovementSpeedOverride(230.0f);
			Body->AddMovementInput(To.GetSafeNormal(), 1.0f);
			Body->SetActorRotation(FRotator(0.0f, To.Rotation().Yaw, 0.0f));
		}
		bool bWatched = false;
		for (APlayerController* PC : Players)
		{
			const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
			bWatched |= Pawn && FVector::Dist(Pawn->GetActorLocation(), Here) < 2500.0f;
		}
		if (!bWatched && Now - W.Since > 90.0)
		{
			Body->Destroy();
			JunctionWalkers.RemoveAt(i);
		}
	}
}

// THE CENTER (2026-11-29). Zoe: "make it the red rock resinator. A red rock golem with several smaller golems. When they
// channel, there should be a horrible hum and some on screen effects like a ripple or shimmer over the whole screen, to imply
// the players are struggling with the vibration. And of course the lava will flow faster as that happens. Make sure that after
// the lava fills the channels, it starts to flow into the boss area. They should be tanky, and pretty immobile. This would be a
// good place for an informative fight. Maybe an old miner skeleton with dynamite in his pack? Certain damage types ... could do
// more damage. I think it'd be nice if the channel also did some damage to the players in a certain aoe to teach them to fight
// from a distance using good damage types."
//
// The shape of it:
//   * The stairs are a plate in the Junction (CenterStairPlate). Stand on it for 1.5 s and you go down, to the top of the HALL:
//     60 m of gently sloping cavern running south out of the boss's square, with the old miner in it (2026-12-03). A line of
//     light across its mouth is the threshold: the first crawler over it starts the fight, and nobody who has crossed can walk
//     back up until it ends (InArena; the push-back is in TickCenter). Everyone up the hall is a spectator.
//   * The cavern is a square, 70 m a side, below the mountain. Two rooted golems and the Resinator stand in it.
//   * The CHANNEL, every ~20 s: a 2.5 s warning (red pillars mark each channeler's ring, its glow climbs, the hum swells), then
//     7 s of hum: everyone inside a ring takes damage, the screen shakes and shimmers, and the lava runs 1 + 2 x power times
//     faster. Hit a channeler for ~30% of a golem's health (6% of the Resinator's) during the warning or the hum and its
//     channel breaks. Every golem alive adds to the power, so killing them first makes the hum weaker.
//   * The LAVA, on its own clock: it fills four channels along the walls (45 s), then floods in from every edge toward the
//     island under the boss (about 300 s at its own pace). On the island there is nowhere to stand outside the hum.
//   * Damage types are the lesson: the golems are Vulnerable to Bludgeoning and Fire, Resistant to Piercing and Cold, Immune to
//     Poison, Necrotic and Psychic (Characters/DCCEnemyCharacter_Resinator.h). The old miner's note says so, and his pack is
//     three sticks of dynamite, a thrown Fire blast. The HUD's intel line (UI/DCCHUD_Center.cpp) shows it to a crawler with
//     Perception, or one who has read the note.
//
// Everything every machine needs is replicated as a few numbers (phase, power, the lava clock and its rate); the bodies are
// ordinary replicated characters. Nothing here ticks until somebody takes the stairs.

#include "Progression/DCCFloorTally.h"
#include "Arcade/DCCArcadeGames.h"
#include "Session/DCCProfile.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Arcade/DCCAudience.h"
#include "Arcade/DCCFireworks.h"
#include "Arcade/DCCWalletComponent.h"
#include "Arcade/DCCCosmetics.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/TextRenderActor.h"
#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCEnemyCharacter_Resinator.h"
#include "Components/CapsuleComponent.h"
#include "Characters/DCCReactions.h"
#include "Progression/DCCAchievementComponent.h"
#include "Characters/DCCSynthAudio.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Items/DCCLootContainerVariants.h"
#include "Items/DCCInventoryComponent.h"
#include "Session/DCCStarterKits.h"
#include "Stats/DCCStatsComponent.h"

// Which way the Meshy skeleton miner faces once imported (its legs should point out into the cavern, +X).
static constexpr float MinerSkeletonYaw = -90.0f;

namespace DCCCage { bool Seated(const ADCCCharacterBase* Body); } // DCCMountainMine.cpp

namespace DCCCenter
{
	constexpr float WarnSeconds = 2.5f;
	constexpr float ChannelSeconds = 7.0f;
	constexpr float QuietSeconds = 20.0f;
	constexpr float ChannelFill = 45.0f;     // lava seconds to fill the four channels
	constexpr float FloodSeconds = 300.0f;   // lava seconds from the walls to the island
	constexpr float StripWidth = 450.0f;     // the channels
	constexpr double StairSeconds = 1.5;
	const TCHAR* CliffMat = TEXT("/Game/Legendary_Forge/Materials/Mi_rock_cliff_02");
	const TCHAR* GroundMat = TEXT("/Game/Legendary_Forge/Materials/MI_ground");
	// The hall (2026-12-03, Zoe: "combine the two areas ... a slowly sloping long rectangular lobby with an invisible wall that
	// keeps the sections separate ... less of a walled off cage fight and more of a big open cavern"). The stairs now bring you to
	// the top of a long hall that runs south out of the cavern and slopes gently down into it, so you walk down looking at the
	// Resinator. A glowing line at the bottom is the threshold: cross it and the fight starts, and once you are in, you stay in
	// until it ends. The old miner and his pack wait in the hall.
	constexpr float HallHalf = 1900.0f;   // half its width (x)
	constexpr float HallLen = 6000.0f;    // from the cavern's south edge to the top (y)
	constexpr float HallRise = 600.0f;    // how much higher the top is than the cavern floor
	constexpr float BridgeHalf = 800.0f;  // the stone the south channel never covers, where the hall comes in
	/** The hall's floor height at Y (local to the Center's floor centre). */
	float HallFloorZ(float Y)
	{
		return HallRise * FMath::Clamp((-3500.0f - Y) / HallLen, 0.0f, 1.0f);
	}
	const TCHAR* BigRocks[] = { TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockBig_001.SM_RockBig_001"),
		TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockBig_003.SM_RockBig_003"), TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockBig_004.SM_RockBig_004"),
		TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_Crag_003.SM_Crag_003"), TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockMid_002.SM_RockMid_002"),
		TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_Crag_001.SM_Crag_001") };
	const TCHAR* MidRocks[] = { TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockMid_001.SM_RockMid_001"),
		TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockMid_003.SM_RockMid_003"), TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockMid_004.SM_RockMid_004"),
		TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockSmall_001.SM_RockSmall_001"), TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockSmall_002.SM_RockSmall_002") };
	const TCHAR* FlatStones[] = { TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_Stone_001.SM_Stone_001"),
		TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_Stone_003.SM_Stone_003"), TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_Stone_005.SM_Stone_005"),
		TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_Stone_006.SM_Stone_006"), TEXT("/Game/Inferno_World_Free/Meshes/Rocks/SM_RockSmall_004.SM_RockSmall_004") };
	const TCHAR* Stalactites[] = { TEXT("/Game/Cave_Camp/Meshes/Rocks/SM_stalactic_01.SM_stalactic_01"),
		TEXT("/Game/Cave_Camp/Meshes/Rocks/SM_stalactic_03.SM_stalactic_03"), TEXT("/Game/Cave_Camp/Meshes/Rocks/SM_stalactic_05.SM_stalactic_05"),
		TEXT("/Game/Cave_Camp/Meshes/Rocks/SM_stalactic_06.SM_stalactic_06") };

	/** A brass fanfare: a rising call, then the chord held. About 3.2 s. */
	TArray<int16> FanfarePcm(int32 Rate)
	{
		struct FNote { float At, Len, Hz; };
		const FNote Notes[] = { { 0.00f, 0.22f, 392.0f }, { 0.24f, 0.22f, 523.25f }, { 0.48f, 0.22f, 659.25f }, { 0.72f, 0.42f, 783.99f },
			{ 1.20f, 0.18f, 659.25f }, { 1.40f, 1.80f, 783.99f }, { 1.40f, 1.80f, 523.25f }, { 1.40f, 1.80f, 392.0f }, { 1.40f, 1.80f, 261.63f } };
		const float Secs = 3.3f;
		const int32 N = int32(Rate * Secs);
		TArray<float> Buf;
		Buf.Init(0.0f, N);
		for (const FNote& Note : Notes)
		{
			const int32 Start = int32(Note.At * Rate), Len = int32(Note.Len * Rate);
			for (int32 j = 0; j < Len && Start + j < N; ++j)
			{
				const float T = float(j) / Rate;
				const float Env = FMath::Min(1.0f, T / 0.03f) * FMath::Clamp((Note.Len - T) / 0.12f, 0.0f, 1.0f);
				const float Vib = 1.0f + 0.004f * FMath::Sin(2.0f * PI * 5.5f * T) * FMath::Min(1.0f, T / 0.4f);
				float V = 0.0f; // brass: the odd and even harmonics of a bright saw, rolled off
				for (int32 H = 1; H <= 7; ++H)
				{
					V += FMath::Sin(2.0f * PI * Note.Hz * Vib * H * T) / (H * 1.25f);
				}
				Buf[Start + j] += V * Env * 0.22f;
			}
		}
		float Peak = 0.01f;
		for (float V : Buf) { Peak = FMath::Max(Peak, FMath::Abs(V)); }
		TArray<int16> Pcm;
		Pcm.SetNumUninitialized(N);
		for (int32 i = 0; i < N; ++i)
		{
			Pcm[i] = int16(FMath::Clamp(Buf[i] / Peak * 0.8f, -1.0f, 1.0f) * 30000.0f);
		}
		return Pcm;
	}

	/** A crowd on its feet: a few hundred claps scattered through a swelling and fading envelope, over a low roar. About 8 s. */
	TArray<int16> ApplausePcm(int32 Rate, float Secs)
	{
		FRandomStream Rng(1893);
		const int32 N = int32(Rate * Secs);
		TArray<float> Buf;
		Buf.Init(0.0f, N);
		float Roar = 0.0f;
		for (int32 i = 0; i < N; ++i)
		{
			const float T = float(i) / Rate;
			const float Env = FMath::Pow(FMath::Sin(PI * FMath::Clamp(T / Secs, 0.0f, 1.0f)), 1.4f);
			Roar = Roar * 0.97f + (Rng.FRand() * 2.0f - 1.0f) * 0.03f; // a low-passed hiss: the crowd's body
			Buf[i] += Roar * 1.6f * Env;
		}
		const int32 Claps = int32(Secs * 340.0f);
		for (int32 c = 0; c < Claps; ++c)
		{
			const float T = Rng.FRand() * Secs;
			const float Env = FMath::Pow(FMath::Sin(PI * T / Secs), 1.4f);
			if (Rng.FRand() > Env)
			{
				continue;
			}
			const int32 Start = int32(T * Rate), Len = int32(Rate * Rng.FRandRange(0.012f, 0.035f));
			const float Amp = 0.25f + 0.75f * Rng.FRand();
			for (int32 j = 0; j < Len && Start + j < N; ++j)
			{
				Buf[Start + j] += Amp * (Rng.FRand() * 2.0f - 1.0f) * FMath::Exp(-4.5f * float(j) / Len);
			}
		}
		float Peak = 0.01f;
		for (float V : Buf) { Peak = FMath::Max(Peak, FMath::Abs(V)); }
		TArray<int16> Pcm;
		Pcm.SetNumUninitialized(N);
		for (int32 i = 0; i < N; ++i)
		{
			Pcm[i] = int16(FMath::Clamp(Buf[i] / Peak * 0.85f, -1.0f, 1.0f) * 30000.0f);
		}
		return Pcm;
	}

	/** The hum: two low tones beating against each other, an octave and a fifth over them, and a shudder. About 9.5 s.
	 *  2026-12-08 (Zoe could not notice it): the beating pair is at 46 Hz, below what laptop speakers and most headsets play,
	 *  and it set the loudness, so the parts you can hear were quiet. The pair is still there for a subwoofer; the octaves
	 *  above it now carry the hum, and a growl at 184 Hz keeps it rough. */
	TArray<int16> HumPcm(int32 Rate, float Warn = WarnSeconds, float Channel = ChannelSeconds)
	{
		const float Secs = Warn + Channel;
		const int32 N = int32(Rate * Secs);
		TArray<int16> Pcm;
		Pcm.SetNumUninitialized(N);
		for (int32 i = 0; i < N; ++i)
		{
			const float T = float(i) / Rate;
			const float Swell = T < Warn ? FMath::Pow(T / Warn, 1.6f) * 0.7f : 0.78f + 0.22f * FMath::Sin(T * 2.4f);
			const float Fade = FMath::Clamp((Secs - T) / 0.7f, 0.0f, 1.0f);
			const float Shudder = 0.72f + 0.28f * FMath::Sin(T * 2.0f * PI * 6.5f);
			float V = 0.3f * FMath::Sin(2.0f * PI * 46.0f * T) + 0.3f * FMath::Sin(2.0f * PI * 48.6f * T);
			V += 0.5f * FMath::Sin(2.0f * PI * 92.0f * T) + 0.2f * FMath::Sin(2.0f * PI * 97.2f * T); // the beat, an octave up
			V += 0.45f * FMath::Sin(2.0f * PI * 138.0f * T + 1.7f * FMath::Sin(T * 7.0f));
			V += 0.3f * FMath::Sin(2.0f * PI * 184.0f * T + 2.2f * FMath::Sin(T * 5.0f));
			V += 0.2f * FMath::Sin(2.0f * PI * 277.0f * T + 3.0f * FMath::Sin(T * 11.0f));
			Pcm[i] = int16(FMath::Clamp(V * 0.42f * Swell * Fade * Shudder, -1.0f, 1.0f) * 30000.0f);
		}
		return Pcm;
	}
}

// ---- the lava ----------------------------------------------------------------------------------------------------------

float ADCCArcadeClimb::CenterLavaNow() const
{
	if (!bCenterEngaged)
	{
		return 0.0f;
	}
	return CenterLavaClock + float(ServerTime() - CenterLavaClockAt) * CenterLavaRate;
}

bool ADCCArcadeClimb::CenterLavaAt(const FVector& P) const
{
	using namespace DCCCenter;
	if (!bCenterEngaged)
	{
		return false;
	}
	const float L = CenterLavaNow();
	const float F1 = FMath::Clamp(L / ChannelFill, 0.0f, 1.0f);
	const float F2 = FMath::Clamp((L - ChannelFill) / FloodSeconds, 0.0f, 1.0f);
	if (P.Y < -CenterHalf)
	{
		return false; // the hall
	}
	const float X = FMath::Abs(P.X), Y = FMath::Abs(P.Y);
	// The channels: lava creeps along each edge strip from its middle outward.
	if (X >= CenterHalf - StripWidth && Y <= F1 * CenterHalf)
	{
		return true;
	}
	if (Y >= CenterHalf - StripWidth && X <= F1 * CenterHalf && !(P.Y < 0.0f && X < BridgeHalf))
	{
		return true; // (not the stone where the hall comes in, until the flood)
	}
	// Then it floods inward from every edge toward the island.
	const float H = CenterHalf - F2 * (CenterHalf - CenterIsland);
	return F2 > 0.0f && (X >= H || Y >= H);
}

void ADCCArcadeClimb::CenterSetLavaRate(float Rate)
{
	if (FMath::IsNearlyEqual(Rate, CenterLavaRate, 0.001f))
	{
		return;
	}
	CenterLavaClock = CenterLavaNow();
	CenterLavaClockAt = ServerTime();
	CenterLavaRate = Rate;
}

// ---- where, who, how hard ----------------------------------------------------------------------------------------------

bool ADCCArcadeClimb::InCenter(const AActor* Who) const
{
	return Who && Who->GetActorLocation().Z < GetActorLocation().Z + CenterZ + 1800.0f;
}

bool ADCCArcadeClimb::InArena(const AActor* Who) const
{
	// (and not Floor 2's landing, far below)
	return InCenter(Who) && Who->GetActorLocation().Y - GetActorLocation().Y > -CenterHalf - 30.0f
		&& Who->GetActorLocation().Z > GetActorLocation().Z + CenterZ - 1200.0f;
}

ADCCEnemyCharacter_Resinator* ADCCArcadeClimb::CenterBoss() const
{
	if (!bCenterEngaged || !GetWorld())
	{
		return nullptr;
	}
	for (TActorIterator<ADCCEnemyCharacter_Resinator> It(GetWorld()); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

float ADCCArcadeClimb::CenterPhaseLeft() const
{
	using namespace DCCCenter;
	const float Since = float(ServerTime() - CenterPhaseStart);
	if (CenterPhase == 1)
	{
		return FMath::Max(0.0f, WarnSeconds - Since);
	}
	if (CenterPhase == 2)
	{
		return FMath::Max(0.0f, ChannelSeconds - Since);
	}
	return -1.0f;
}

float ADCCArcadeClimb::CenterShimmerFor(const AActor* Viewer) const
{
	using namespace DCCCenter;
	if (!bCenterEngaged || CenterResult != 0 || !InArena(Viewer))
	{
		return 0.0f;
	}
	const float Since = float(ServerTime() - CenterPhaseStart);
	if (CenterPhase == 1)
	{
		return 0.3f * FMath::Clamp(Since / WarnSeconds, 0.0f, 1.0f);
	}
	return CenterPhase == 2 ? FMath::Clamp(CenterPower, 0.3f, 1.0f) : 0.0f;
}

float ADCCArcadeClimb::HumShimmerFor(const AActor* Viewer) const
{
	float Shimmer = CenterShimmerFor(Viewer);
	// The hidden boss (2026-12-08): his hum had the damage and the bar and nothing else. His glow is 0..0.3 while it builds
	// and 1 while it hums (Arcade/DCCMountainGrotto.cpp, TickGrottoHum).
	const ADCCEnemyCharacter_RedGolem* Pilot = Cast<ADCCEnemyCharacter_RedGolem>(GrottoBoss.Get());
	if (Pilot && GrottoResult == 1 && Pilot->IsAlive() && Pilot->ChannelGlow > 0.01f && InGrotto(Viewer))
	{
		Shimmer = FMath::Max(Shimmer, Pilot->ChannelGlow < 0.99f ? Pilot->ChannelGlow : 0.8f);
	}
	return Shimmer;
}

// ---- building ----------------------------------------------------------------------------------------------------------

void ADCCArcadeClimb::BuildCenter()
{
	using namespace DCCCenter;
	const FVector C = GetActorLocation() + FVector(0.0f, 0.0f, CenterZ);
	const float H = CenterHalf, WallH = 3200.0f;
	const FLinearColor Rock(0.34f, 0.13f, 0.09f);

	// The cavern: floor, four walls, a ceiling. Tiled so the textures repeat at rock scale.
	// Dark basalt, in four pieces round the stairs' shaft at the centre, where the boss stands: the hatch over it opens when he falls.
	const FLinearColor Basalt(0.035f, 0.014f, 0.011f);
	const float E = H + 500.0f, HoleX = 320.0f, HoleY = 400.0f;
	Block(C + FVector(-(E + HoleX) * 0.5f, 0, -25), FVector(E - HoleX, E * 2, 50), Basalt);
	Block(C + FVector((E + HoleX) * 0.5f, 0, -25), FVector(E - HoleX, E * 2, 50), Basalt);
	Block(C + FVector(0, -(E + HoleY) * 0.5f, -25), FVector(HoleX * 2, E - HoleY, 50), Basalt);
	Block(C + FVector(0, (E + HoleY) * 0.5f, -25), FVector(HoleX * 2, E - HoleY, 50), Basalt);
	const int32 RoofMark = LocalMark();
	TiledBlock(C + FVector(0, H + 250, WallH * 0.5f), FVector(H * 2 + 1000, 500, WallH), Rock, CliffMat, 800.0f, true, true);
	// The south wall stands either side of the hall's mouth: the hall is the cavern carrying on, under the same roof.
	{
		const float Piece = H + 500.0f - HallHalf;
		TiledBlock(C + FVector(-(HallHalf + Piece * 0.5f), -H - 250, WallH * 0.5f), FVector(Piece, 500, WallH), Rock, CliffMat, 800.0f, true, true);
		TiledBlock(C + FVector(HallHalf + Piece * 0.5f, -H - 250, WallH * 0.5f), FVector(Piece, 500, WallH), Rock, CliffMat, 800.0f, true, true);
	}
	TiledBlock(C + FVector(H + 250, 0, WallH * 0.5f), FVector(500, H * 2, WallH), Rock, CliffMat, 800.0f, true, true);
	TiledBlock(C + FVector(-H - 250, 0, WallH * 0.5f), FVector(500, H * 2, WallH), Rock, CliffMat, 800.0f, true, true);
	TiledBlock(C + FVector(0, 0, WallH + 250), FVector(H * 2 + 1000, H * 2 + 1000, 500), Rock, CliffMat, 1000.0f, true);
	// The hall: two long walls, the end wall, the roof carried on.
	{
		const float MidY = -H - HallLen * 0.5f;
		TiledBlock(C + FVector(-HallHalf - 250, MidY, WallH * 0.5f), FVector(500, HallLen, WallH), Rock, CliffMat, 800.0f, true, true);
		TiledBlock(C + FVector(HallHalf + 250, MidY, WallH * 0.5f), FVector(500, HallLen, WallH), Rock, CliffMat, 800.0f, true, true);
		TiledBlock(C + FVector(0, -H - HallLen - 250, WallH * 0.5f), FVector(HallHalf * 2 + 1000, 500, WallH), Rock, CliffMat, 800.0f, true, true);
		TiledBlock(C + FVector(0, MidY - 250, WallH + 250), FVector(HallHalf * 2 + 1000, HallLen + 500, 500), Rock, CliffMat, 1000.0f, true);
	}
	CastShadowsSince(RoofMark); // the walls and roof keep the sun out

	// The hall's floor: a gentle ramp of ground tiles, highest at the top where the stairs bring you in.
	{
		const float Slope = HallRise / HallLen, Ang = FMath::Atan(Slope);
		const FRotator Tilt = FQuat(FVector(1, 0, 0), -Ang).Rotator(); // +Y (toward the cavern) runs downhill
		const int32 Across = 4, Along = 6;
		const float TileX = HallHalf * 2.0f / Across, TileY = HallLen / Along;
		for (int32 iy = 0; iy < Along; ++iy)
		{
			const float Y = -H - TileY * (iy + 0.5f);
			for (int32 ix = 0; ix < Across; ++ix)
			{
				const float X = -HallHalf + TileX * (ix + 0.5f);
				AActor* Tile = Shape(TEXT("Cube"), C + FVector(X, Y, HallFloorZ(Y) - 25.0f / FMath::Cos(Ang)),
					FVector(TileX + 4.0f, TileY / FMath::Cos(Ang) + 8.0f, 50.0f), FLinearColor(0.2f, 0.12f, 0.1f), Tilt, true);
				Paint(Tile, GroundMat);
			}
		}
		// Where the hall meets the cavern, a stone apron over the south channel: the lava never takes it until the flood.
		AActor* Apron = Block(C + FVector(0, -H + StripWidth * 0.5f - 10.0f, 6), FVector(BridgeHalf * 2, StripWidth + 40.0f, 12), FLinearColor(0.2f, 0.13f, 0.1f), 0.0f, false);
		Paint(Apron, GroundMat);
	}

	// The threshold: a line of light across the hall's mouth. Amber: the way is open. Red: a fight holds it shut.
	CenterThreshold[0] = Block(C + FVector(0, -H - 40.0f, 6), FVector(HallHalf * 2 - 60.0f, 40, 10), FLinearColor(3.0f, 1.9f, 0.5f), 0.0f, false);
	CenterThreshold[1] = Block(C + FVector(0, -H - 40.0f, 6), FVector(HallHalf * 2 - 60.0f, 40, 10), FLinearColor(4.0f, 0.25f, 0.08f), 0.0f, false);
	if (AActor* Red = CenterThreshold[1].Get()) { Red->SetActorHiddenInGame(true); }
	// The signs hang on stone (2026-12-04, Zoe: "the signs really are a bit out of place"): they used to stand free on six thin
	// poles in the open. A rock lintel now carries the cavern wall across the top of the hall's mouth, under the roof, and the
	// three boards sit flat on its face, so Sign finds the wall behind them and builds no posts.
	{
		const float LintelBottom = 1180.0f;
		TiledBlock(C + FVector(0, -H + 160.0f, (LintelBottom + WallH) * 0.5f), FVector(HallHalf * 2 + 200.0f, 300.0f, WallH - LintelBottom),
			Rock, CliffMat, 800.0f, true, true);
	}
	Sign(C + FVector(0, -H - 20.0f, 1560), -90.0f, TEXT("THE CENTER"), FColor(255, 214, 120), 60.0f);
	Sign(C + FVector(0, -H - 20.0f, 1420), -90.0f, TEXT("PLATINUM MINE  -  RED ROCK RESINATOR"), FColor(255, 150, 120), 26.0f);
	Sign(C + FVector(0, -H - 20.0f, 1320), -90.0f, TEXT("Cross the line to begin. There is no walking back out."), FColor(235, 230, 220), 18.0f);

	// Rock (2026-12-03, Zoe: "the floor and walls in the boss chamber could be a little more rocky and abnormal"): boulders and
	// crags half sunk into every wall, outcrops up high, four pillars of rock from floor to roof, flat stones heaved up through
	// the floor, and stalactites. Seeded, so every machine builds the same cavern.
	{
		FRandomStream RockRng(4410);
		auto WallRocks = [&](const FVector& From, const FVector& To, const FVector& Out, int32 Count, bool bHall)
		{
			for (int32 i = 0; i < Count; ++i)
			{
				const float T = (i + RockRng.FRandRange(0.15f, 0.85f)) / Count;
				const FVector Along = FMath::Lerp(From, To, T);
				const bool bHigh = RockRng.FRand() < 0.3f;
				const float Height = bHigh ? RockRng.FRandRange(500.0f, 1100.0f) : RockRng.FRandRange(700.0f, 2200.0f);
				const float Floor = bHall ? HallFloorZ(Along.Y) : 0.0f;
				const float Up = bHigh ? RockRng.FRandRange(900.0f, 2400.0f) : Floor - 120.0f;
				const FVector Base = C + Along + Out * (Height * RockRng.FRandRange(0.2f, 0.35f)) + FVector(0, 0, Up);
				Prop(BigRocks[RockRng.RandRange(0, UE_ARRAY_COUNT(BigRocks) - 1)], Base, RockRng.FRandRange(0.0f, 360.0f), FVector(0, 0, Height), !bHigh);
			}
		};
		WallRocks(FVector(-H, H, 0), FVector(H, H, 0), FVector(0, 1, 0), 9, false);
		WallRocks(FVector(H, -H, 0), FVector(H, H, 0), FVector(1, 0, 0), 9, false);
		WallRocks(FVector(-H, -H, 0), FVector(-H, H, 0), FVector(-1, 0, 0), 9, false);
		WallRocks(FVector(-H, -H, 0), FVector(-HallHalf - 200.0f, -H, 0), FVector(0, -1, 0), 3, false);
		WallRocks(FVector(HallHalf + 200.0f, -H, 0), FVector(H, -H, 0), FVector(0, -1, 0), 3, false);
		WallRocks(FVector(-HallHalf, -H - 300.0f, 0), FVector(-HallHalf, -H - HallLen, 0), FVector(-1, 0, 0), 7, true);
		WallRocks(FVector(HallHalf, -H - 300.0f, 0), FVector(HallHalf, -H - HallLen, 0), FVector(1, 0, 0), 7, true);
		// Pillars where a wall met the floor and kept going: on the diagonals, clear of the golems and the island.
		for (int32 i = 0; i < 4; ++i)
		{
			const float A = PI * 0.25f + PI * 0.5f * i;
			const FVector At = C + FVector(FMath::Cos(A) * 3300.0f, FMath::Sin(A) * 3300.0f, -100.0f);
			Prop(BigRocks[i % 3], At, RockRng.FRandRange(0.0f, 360.0f), FVector(1100.0f, 1100.0f, WallH + 300.0f), true, true);
		}
		// Heaved stones in the floor, low enough to walk over, between the channels and the island.
		for (int32 i = 0; i < 34; ++i)
		{
			const float R = RockRng.FRandRange(CenterIsland + 400.0f, H - StripWidth - 300.0f);
			const float A = RockRng.FRandRange(0.0f, 2.0f * PI);
			const FVector At(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.0f);
			if (FMath::Abs(At.X) < BridgeHalf + 200.0f && At.Y < -H + 1500.0f)
			{
				continue; // keep the way in from the hall clear
			}
			if (AActor* Stone = Prop(FlatStones[RockRng.RandRange(0, UE_ARRAY_COUNT(FlatStones) - 1)], C + At + FVector(0, 0, -45.0f), RockRng.FRandRange(0.0f, 360.0f), FVector::ZeroVector, false, false, RockRng.FRandRange(0.7f, 1.5f)))
			{
				Stone->SetActorScale3D(Stone->GetActorScale3D() * FVector(1.0f, 1.0f, 0.7f));
			}
		}
		// Rubble along the hall's walls.
		for (int32 i = 0; i < 22; ++i)
		{
			const float Side = (i % 2) ? 1.0f : -1.0f;
			const float Y = -H - RockRng.FRandRange(300.0f, HallLen - 300.0f);
			const FVector At(Side * (HallHalf - RockRng.FRandRange(80.0f, 320.0f)), Y, HallFloorZ(Y) - 30.0f);
			Prop(MidRocks[RockRng.RandRange(0, UE_ARRAY_COUNT(MidRocks) - 1)], C + At, RockRng.FRandRange(0.0f, 360.0f), FVector(0, 0, RockRng.FRandRange(90.0f, 320.0f)));
		}
		// Stalactites, long ones in the cavern, shorter in the hall.
		for (int32 i = 0; i < 46; ++i)
		{
			const bool bHall = i >= 32;
			const FVector At = bHall ? FVector(RockRng.FRandRange(-HallHalf + 200.0f, HallHalf - 200.0f), -H - RockRng.FRandRange(200.0f, HallLen - 200.0f), 0.0f)
				: FVector(RockRng.FRandRange(-H + 300.0f, H - 300.0f), RockRng.FRandRange(-H + 300.0f, H - 300.0f), 0.0f);
			if (!bHall && At.Size2D() < CenterIsland + 500.0f)
			{
				continue; // not over the Resinator: he comes up through the floor and the roof should frame him, not hide him
			}
			const float Len = bHall ? RockRng.FRandRange(250.0f, 700.0f) : RockRng.FRandRange(500.0f, 1500.0f);
			Prop(Stalactites[RockRng.RandRange(0, UE_ARRAY_COUNT(Stalactites) - 1)], C + At + FVector(0, 0, WallH + 30.0f - Len), RockRng.FRandRange(0.0f, 360.0f), FVector(0, 0, Len));
		}
	}

	// The four channels along the walls (dark grooves; the lava fills them), and the island under the boss.
	const FLinearColor Groove(0.06f, 0.02f, 0.015f);
	Block(C + FVector(0, H - StripWidth * 0.5f, 3), FVector(H * 2, StripWidth, 6), Groove, 0.0f, false);
	Block(C + FVector(0, -H + StripWidth * 0.5f, 3), FVector(H * 2, StripWidth, 6), Groove, 0.0f, false);
	Block(C + FVector(H - StripWidth * 0.5f, 0, 3), FVector(StripWidth, H * 2 - StripWidth * 2, 6), Groove, 0.0f, false);
	Block(C + FVector(-H + StripWidth * 0.5f, 0, 3), FVector(StripWidth, H * 2 - StripWidth * 2, 6), Groove, 0.0f, false);
	CenterIslandDisc = Shape(TEXT("Cylinder"), C + FVector(0, 0, 4), FVector(CenterIsland * 2, CenterIsland * 2, 8), FLinearColor(0.16f, 0.06f, 0.05f), FRotator::ZeroRotator, false);

	// Platinum in the walls: bright, pale veins, because this is a platinum mine and the System wants you to notice.
	FRandomStream Rng(1893);
	for (int32 i = 0; i < 44; ++i)
	{
		const int32 Wall = Rng.RandRange(0, 3);
		const float Along = Rng.FRandRange(-H + 300.0f, H - 300.0f);
		const float Up = Rng.FRandRange(250.0f, 2800.0f);
		const FVector Out = Wall == 0 ? FVector(0, 1, 0) : Wall == 1 ? FVector(0, -1, 0) : Wall == 2 ? FVector(1, 0, 0) : FVector(-1, 0, 0);
		const FVector Side(-Out.Y, Out.X, 0.0f);
		if (Wall == 1 && FMath::Abs(Along) < HallHalf + 150.0f)
		{
			continue; // the hall's mouth: no wall there
		}
		const FVector At = C + Out * (H - 20.0f) + Side * Along + FVector(0, 0, Up);
		Shape(TEXT("Cube"), At, FVector(Rng.FRandRange(50.0f, 130.0f), Rng.FRandRange(50.0f, 130.0f), Rng.FRandRange(120.0f, 420.0f)),
			FLinearColor(1.8f, 1.85f, 2.1f), FRotator(Rng.FRandRange(-30.0f, 30.0f), Rng.FRandRange(0.0f, 360.0f), Rng.FRandRange(-30.0f, 30.0f)), false);
	}

	// Light (2026-11-30, Zoe: "the room needs to be dark, and filled with fog or smoke"): a few dim lamps in the corners, the
	// lava's red low by each channel, and the boss's own purple; the rest is dark, hazy and a little smoky. The gloom pulls the
	// camera's exposure down so lit things glow and the dark stays dark; the bloom makes the boss's crystals bleed light.
	for (int32 i = 0; i < 4; ++i)
	{
		const float A = 2.0f * PI * (i + 0.5f) / 4.0f;
		Light(C + FVector(FMath::Cos(A) * 2800.0f, FMath::Sin(A) * 2800.0f, 1500.0f), FLinearColor(1.0f, 0.5f, 0.2f), 3500.0f, 2600.0f);
	}
	GloomPinned(FBox(C + FVector(-H - 300.0f, -H - HallLen - 300.0f, -700.0f), C + FVector(H + 300.0f, H + 300.0f, WallH)), 0, 3.0f, 0.75f, 5.0f);
	// The hall's lamps: miners' lanterns on the walls, warm and few, so the cavern's red glow ahead is what you walk toward.
	for (int32 i = 0; i < 4; ++i)
	{
		const float Y = -H - 900.0f - 1400.0f * i;
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			const FVector At = C + FVector(Side * (HallHalf - 60.0f), Y, HallFloorZ(Y) + 260.0f);
			Shape(TEXT("Sphere"), At, FVector(28, 28, 36), FLinearColor(3.0f, 2.1f, 0.9f), FRotator::ZeroRotator, false);
			Light(At + FVector(-Side * 60.0f, 0, 0), FLinearColor(1.0f, 0.7f, 0.35f), 2200.0f, 1300.0f);
		}
	}
	// Dark smoke, not white mist (the first pass was a pink haze): it swallows light rather than catching it.
	// Thinner since the hall opened onto it (2026-12-03): at 0.55 the smoke was a wall, and the point of the hall is to see him.
	Haze(C + FVector(0, 0, 600.0f), FVector(H * 1.2f, H * 1.2f, 1900.0f), FLinearColor(0.06f, 0.035f, 0.08f), 0.3f, FLinearColor(0.004f, 0.001f, 0.006f));
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector Dir = i == 0 ? FVector(1, 0, 0) : i == 1 ? FVector(-1, 0, 0) : i == 2 ? FVector(0, 1, 0) : FVector(0, -1, 0);
		Light(C + Dir * (H - 250.0f) + FVector(0, 0, 220), FLinearColor(1.0f, 0.2f, 0.05f), 9000.0f, 2600.0f);
	}


	// The stairs plate in the Junction.
	{
		const FVector P = GetActorLocation() + CenterStairPlate();
		Block(P + FVector(0, 0, 5), FVector(330, 330, 10), FLinearColor(0.04f, 0.03f, 0.03f), 0.0f, false);
		Block(P + FVector(0, 0, 11), FVector(250, 250, 4), FLinearColor(0.14f, 0.12f, 0.1f), 0.0f, false);
		Block(P + FVector(0, 0, 14), FVector(170, 170, 4), FLinearColor(0.22f, 0.19f, 0.16f), 0.0f, false);
		Sign(P + FVector(150, 0, 230), 180.0f, TEXT("STAIRS TO THE CENTER"), FColor(255, 214, 120), 24.0f);
		Sign(P + FVector(150, 0, 175), 180.0f, TEXT("Stand on the plate."), FColor(235, 230, 220), 16.0f);
	}

	// The old miner, sitting against the south-west wall with his bag, and his note. The Meshy skeleton (2026-12-04, Zoe: "I
	// thought we were going to replace this guy with the skeleton miner model"), dynamite poking out of his bag, his lamp still
	// lit. No sign: the note is read with E when you stand by him (the HUD prompt says so).
	{
		const FVector M = C + CenterMinerNote() + FVector(-200, 0, 0);
		Prop(TEXT("/Game/DCC/Props/MinerSkeleton/MinerSkeleton_Game/StaticMeshes/MinerSkeleton_Game.MinerSkeleton_Game"),
			M, MinerSkeletonYaw, FVector(0, 0, 125), false);
		// A bundle of sticks out of the bag on his left, and two loose on the floor by his hand.
		const FLinearColor Red(0.85f, 0.1f, 0.07f), Fuse(0.9f, 0.85f, 0.7f);
		const FVector Bag = M + FVector(10, 62, 0);
		for (int32 i = 0; i < 4; ++i)
		{
			const FVector At = Bag + FVector(-6 + 8 * (i % 2), -8 + 6 * i, 62 + 4 * (i % 2));
			Shape(TEXT("Cylinder"), At, FVector(7, 7, 30), Red, FRotator(0, 0, 12 - 8 * i), false);
			Shape(TEXT("Cylinder"), At + FVector(0, 0, 19), FVector(1.5f, 1.5f, 10), Fuse, FRotator::ZeroRotator, false);
		}
		Shape(TEXT("Cylinder"), M + FVector(55, 70, 5), FVector(7, 7, 30), Red, FRotator(90, 30, 0), false);
		Shape(TEXT("Cylinder"), M + FVector(62, 52, 5), FVector(7, 7, 30), Red, FRotator(90, 70, 0), false);
		Shape(TEXT("Cylinder"), M + FVector(48, 48, 10), FVector(6, 6, 9), FLinearColor(0.35f, 0.35f, 0.38f), FRotator::ZeroRotator, false); // a grenade's cap
		Shape(TEXT("Sphere"), M + FVector(48, 48, 6), FVector(14, 14, 14), FLinearColor(0.18f, 0.24f, 0.12f), FRotator::ZeroRotator, false); // and its body
		Light(M + FVector(40, 0, 160), FLinearColor(1.0f, 0.75f, 0.4f), 2500.0f, 600.0f);
	}

	// The staircase down (2026-11-29): eight steps in a short shaft under the boss, closed by a hatch of two doors that rise and
	// slide apart once he is down (ClientTickCenter). A warm light waits at the bottom. Walk down it and you are through.
	{
		const FLinearColor StepColour(0.2f, 0.17f, 0.15f), ShaftColour(0.03f, 0.025f, 0.02f);
		for (int32 i = 0; i < 8; ++i)
		{
			Block(C + FVector(0, -HoleY + 50.0f + 100.0f * i, -40.0f * (i + 1) - 200.0f), FVector(HoleX * 2, 100, 400), StepColour);
		}
		Block(C + FVector(HoleX + 10.0f, 0, -300), FVector(20, HoleY * 2 + 40, 600), ShaftColour);
		Block(C + FVector(-HoleX - 10.0f, 0, -300), FVector(20, HoleY * 2 + 40, 600), ShaftColour);
		Block(C + FVector(0, HoleY + 10.0f, -300), FVector(HoleX * 2 + 40, 20, 600), ShaftColour);
		for (int32 i = 0; i < 2; ++i)
		{
			CenterHatch[i] = Block(C + FVector((i == 0 ? -1.0f : 1.0f) * HoleX * 0.5f, 0, -15), FVector(HoleX, HoleY * 2, 30), FLinearColor(0.1f, 0.1f, 0.12f));
		}
		CenterStairGlow = Shape(TEXT("Cube"), C + FVector(0, 150, -332), FVector(HoleX * 2 - 40.0f, 340, 6), FLinearColor(3.0f, 2.4f, 1.4f), FRotator::ZeroRotator, false);
		if (AActor* Glow = CenterStairGlow.Get()) { Glow->SetActorHiddenInGame(true); }
		Light(C + FVector(0, 150, -150), FLinearColor(1.0f, 0.85f, 0.55f), 7000.0f, 900.0f);
		// No signs over the hole (2026-12-07, Zoe: "2 signs, right in the center of the boss arena ... just in the way"): the
		// opening hatch and the lit stairs say it.
	}

	// Floor 2's landing, far below the cavern, where those who take the stairs wait for the rest of the party. Dressed as the way
	// into an arena (2026-12-03, Zoe: "decorate the waiting area for the next floor like the arena. Wide, light panels, columns,
	// fanfare, etc. just to lead into things"): a polished hall, panels of light, columns with gold caps, the show's colours on
	// banners, spotlights, and a fanfare and the crowd when you walk in (ClientTickCenter). It is the players' tunnel before a show.
	{
		const FVector L = C + CenterLanding();
		const float Half = 2000.0f, Tall = 1300.0f;
		const FLinearColor Floor(0.05f, 0.045f, 0.06f), FloorB(0.09f, 0.08f, 0.11f), WallCol(0.06f, 0.05f, 0.08f), Gold(1.6f, 1.05f, 0.3f);
		// A checked floor, polished dark.
		for (int32 ix = 0; ix < 8; ++ix)
		{
			for (int32 iy = 0; iy < 8; ++iy)
			{
				Block(L + FVector(-Half + 250.0f + 500.0f * ix, -Half + 250.0f + 500.0f * iy, -25), FVector(500, 500, 50), (ix + iy) % 2 ? Floor : FloorB);
			}
		}
		Block(L + FVector(0, 0, Tall + 25), FVector(Half * 2 + 100, Half * 2 + 100, 50), WallCol);
		Block(L + FVector(Half + 25, 0, Tall * 0.5f), FVector(50, Half * 2, Tall), WallCol);
		Block(L + FVector(-Half - 25, 0, Tall * 0.5f), FVector(50, Half * 2, Tall), WallCol);
		Block(L + FVector(0, Half + 25, Tall * 0.5f), FVector(Half * 2 + 100, 50, Tall), WallCol);
		Block(L + FVector(0, -Half - 25, Tall * 0.5f), FVector(Half * 2 + 100, 50, Tall), WallCol);
		// A runway of light down the middle toward the far wall, where the next floor's doors will be.
		Block(L + FVector(0, 0, 2), FVector(700, Half * 2 - 300, 4), FLinearColor(0.16f, 0.1f, 0.03f), 0.0f, false);
		for (int32 i = 0; i < 2; ++i)
		{
			Block(L + FVector(i ? 360.0f : -360.0f, 0, 4), FVector(16, Half * 2 - 300, 6), Gold, 0.0f, false);
		}
		// Columns down both sides, panels of light between them, banners in the show's colours over them.
		const FLinearColor Banners[] = { FLinearColor(1.2f, 0.08f, 0.5f), FLinearColor(0.1f, 0.5f, 1.3f), FLinearColor(1.3f, 0.75f, 0.05f) };
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			for (int32 i = 0; i < 5; ++i)
			{
				const float Y = -Half + 400.0f + 800.0f * i;
				const FVector Col = L + FVector(Side * (Half - 260.0f), Y, 0.0f);
				Shape(TEXT("Cylinder"), Col + FVector(0, 0, Tall * 0.5f), FVector(140, 140, Tall), FLinearColor(0.75f, 0.72f, 0.8f));
				Shape(TEXT("Cylinder"), Col + FVector(0, 0, 40), FVector(190, 190, 80), Gold, FRotator::ZeroRotator, false);
				Shape(TEXT("Cylinder"), Col + FVector(0, 0, Tall - 40), FVector(190, 190, 80), Gold, FRotator::ZeroRotator, false);
				if (i < 4)
				{
					const FVector Panel = L + FVector(Side * (Half - 8.0f), Y + 400.0f, Tall * 0.45f);
					Block(Panel, FVector(12, 460, Tall * 0.62f), FLinearColor(2.2f, 2.1f, 2.4f), 0.0f, false);
					Block(L + FVector(Side * (Half - 40.0f), Y + 400.0f, Tall - 230.0f), FVector(8, 300, 380), Banners[(i + (Side > 0)) % 3], 0.0f, false);
				}
				Light(Col + FVector(-Side * 300.0f, 0, Tall - 150.0f), FLinearColor(1.0f, 0.85f, 0.7f), 4500.0f, 1400.0f);
			}
		}
		// The far wall: the show's name in lights, a great door that is not open yet.
		Block(L + FVector(0, Half - 30.0f, 520), FVector(1100, 20, 1040), FLinearColor(0.12f, 0.09f, 0.05f));
		Block(L + FVector(0, Half - 45.0f, 520), FVector(40, 10, 1040), Gold, 0.0f, false);
		Block(L + FVector(0, Half - 45.0f, 1050), FVector(1160, 12, 30), Gold, 0.0f, false);
		Light(L + FVector(0, Half - 600.0f, 900), FLinearColor(1.0f, 0.75f, 0.4f), 16000.0f, 2400.0f);
		Light(L + FVector(0, 0, Tall - 100.0f), FLinearColor(0.95f, 0.9f, 1.0f), 9000.0f, 2600.0f);
		Sign(L + FVector(0, Half - 70.0f, 1180), -90.0f, TEXT("FLOOR 2"), FColor(255, 214, 120), 80.0f);
		Sign(L + FVector(-900, Half - 70.0f, 700), -90.0f, TEXT("The next episode."), FColor(235, 230, 220), 24.0f);
		Sign(L + FVector(-900, Half - 70.0f, 630), -90.0f, TEXT("It is not built yet."), FColor(235, 230, 220), 20.0f);
		Sign(L + FVector(900, Half - 70.0f, 700), -90.0f, TEXT("Wait here for the rest"), FColor(235, 230, 220), 24.0f);
		Sign(L + FVector(900, Half - 70.0f, 630), -90.0f, TEXT("of your party."), FColor(235, 230, 220), 20.0f);
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Center] built"));
}

// ---- going down, starting it -------------------------------------------------------------------------------------------

void ADCCArcadeClimb::StartCenter()
{
	using namespace DCCCenter;
	UWorld* World = GetWorld();
	if (!World || bCenterEngaged)
	{
		return;
	}
	const double Now = ServerTime();
	const FVector C = GetActorLocation() + FVector(0.0f, 0.0f, CenterZ);
	bCenterEngaged = true;
	CenterStartedAt = Now;
	SpawnedCenterBoss = nullptr;
	bHumExplained = false;
	CenterResult = 0;
	CenterLavaClock = 0.0f;
	CenterLavaRate = 1.0f;
	CenterLavaClockAt = Now;
	CenterNextChannelAt = Now + 16.0;
	CenterWipeSince = -1.0;
	CenterSetPhase(0);
	bBossHalfSaid = false;
	bBossLowSaid = false;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	// The boss in the middle, facing the way in; four golems round him.
	if (ADCCEnemyCharacter_Resinator* Boss = World->SpawnActor<ADCCEnemyCharacter_Resinator>(C + FVector(0, 0, 500), FRotator(0, -90, 0), Params))
	{
		Boss->bIsAlly = false;
		CenterFoes.Add(Boss);
		SpawnedCenterBoss = Boss;
		// What the last attempt took off it stays off (2026-12-04): a wipe brings the golems back, not its health.
		if (Boss->Stats && CenterBossKept < 1.0f)
		{
			Boss->Stats->CurrentHitPoints = FMath::Max(1, FMath::RoundToInt(Boss->Stats->MaxHitPoints * CenterBossKept));
		}
	}
	// Two golems, one each side (2026-12-01, Zoe: "maybe we just need 2 of the red rock resonators, because the HP pool is quite
	// high"; it was four).
	const FVector2D Spots[2] = { { -1600, 300 }, { 1600, 300 } };
	for (const FVector2D& Spot : Spots)
	{
		const FVector At = C + FVector(Spot.X, Spot.Y, 220);
		const FRotator Face((FVector(0, 0, 0) - FVector(Spot.X, Spot.Y, 0)).Rotation());
		if (ADCCEnemyCharacter_RedGolem* Golem = World->SpawnActor<ADCCEnemyCharacter_RedGolem>(At, FRotator(0, Face.Yaw, 0), Params))
		{
			Golem->bIsAlly = false;
			CenterFoes.Add(Golem);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Center] the fight starts: %d bodies"), CenterFoes.Num());
}

void ADCCArcadeClimb::CenterDescend(ADCCCharacterBase* Who, int32 Spot)
{
	if (!Who)
	{
		return;
	}
	if (CenterResult == 2)
	{
		if (Who->Wallet)
		{
			Who->Wallet->Tell(TEXT("There is nothing left down the stairs but lava."));
		}
		return;
	}
	const FVector C = GetActorLocation() + FVector(0.0f, 0.0f, CenterZ);
	if (!bCenterPackSpawned && HasAuthority())
	{
		bCenterPackSpawned = true; // the old miner's pack, beside him in the hall
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		GetWorld()->SpawnActor<ADCCLootContainer_OldMinersPack>(C + CenterMinerNote() + FVector(-120.0f, 150.0f, 10.0f), FRotator(0, 20, 0), Params);
	}
	Who->ForgetFall(3.0);
	if (Spot <= 0)
	{
		// The stairs bring you to the top of the hall, looking down it at the cavern. The fight starts when someone crosses the line.
		const float Y = -CenterHalf - DCCCenter::HallLen + 600.0f;
		Who->TeleportTo(C + FVector(FMath::FRandRange(-700.0f, 700.0f), Y, DCCCenter::HallFloorZ(Y) + 110.0f), FRotator(0, 90, 0), false, true);
		if (APlayerController* Pc = Cast<APlayerController>(Who->GetController()))
		{
			Pc->ClientSetRotation(FRotator(-4.0f, 90.0f, 0.0f));
		}
		if (Who->Wallet)
		{
			Who->Wallet->Tell(bCenterEngaged && CenterResult == 0
				? TEXT("Down the stairs: the Center. The fight has started at the bottom of the hall. Cross the glowing line to join it.")
				: TEXT("Down the stairs: the Center. The Resinator is at the bottom of the hall. Gather your party, read the old miner's note, then cross the glowing line."));
		}
		CageHiss(TEXT("MC_CENTER_DOWN"), true);
		UE_LOG(LogTemp, Log, TEXT("[DCC Center] %s comes down into the hall"), *Who->GetName());
		return;
	}
	const bool bFresh = !bCenterEngaged;
	StartCenter();
	bCenterEverHad = true;
	// Dev spots, straight into the fight: 1 mid-way, 2 by a golem, 3 on the island.
	const FVector Spots[6] = { FVector(FMath::FRandRange(-500.0f, 500.0f), -CenterHalf + 900.0f, 110.0f), FVector(0.0f, -1900.0f, 110.0f),
		FVector(-900.0f, -1200.0f, 110.0f), FVector(0.0f, -900.0f, 110.0f), FVector(0.0f, -700.0f, 110.0f), FVector(0.0f, 330.0f, -225.0f) };
	Who->TeleportTo(C + Spots[FMath::Clamp(Spot, 0, 5)], FRotator(0, 90, 0), false, true);
	if (APlayerController* Pc = Cast<APlayerController>(Who->GetController()))
	{
		Pc->ClientSetRotation(FRotator(-6.0f, 90.0f, 0.0f)); // the stairs come down facing the Resinator
	}
	if (Who->Wallet)
	{
		Who->Wallet->Tell(TEXT("Down the stairs: the Center. Four golems and the Resinator, rooted and humming. Stay out of the red rings and hit them with what they are weak to."));
	}
	CageHiss(bFresh ? TEXT("MC_BOSS_START") : TEXT("MC_CENTER_DOWN"), true); // B-B-B-BOSS BATTLE when it begins
	UE_LOG(LogTemp, Log, TEXT("[DCC Center] %s goes down"), *Who->GetName());
}

void ADCCArcadeClimb::DebugCenter(ADCCCharacterBase* Who, int32 Spot)
{
	CenterDescend(Who, Spot);
}

void ADCCArcadeClimb::DebugCenterChannel()
{
	CenterNextChannelAt = ServerTime();
}

void ADCCArcadeClimb::DebugCenterHurt(int32 Amount, uint8 DamageType)
{
	if (ADCCEnemyCharacter_Resinator* Boss = CenterBoss())
	{
		if (Boss->Stats)
		{
			const int32 Before = Boss->Stats->CurrentHitPoints;
			Boss->Stats->ApplyDamage(Amount, static_cast<EDCCDamageType>(DamageType));
			UE_LOG(LogTemp, Log, TEXT("[DCC Center] boss hit: %d of type %d -> took %d (%d left, resistance level %d)"), Amount, int32(DamageType),
				Before - Boss->Stats->CurrentHitPoints, Boss->Stats->CurrentHitPoints, int32(Boss->Stats->GetResistanceLevel(static_cast<EDCCDamageType>(DamageType))));
		}
	}
}

void ADCCArcadeClimb::DebugCenterBrief(ADCCCharacterBase* Who)
{
	CenterBrief(Who);
}

void ADCCArcadeClimb::CenterBrief(ADCCCharacterBase* Who)
{
	APlayerState* PS = Who ? Who->GetPlayerState() : nullptr;
	if (!PS)
	{
		return;
	}
	const FString Me = PS->GetPlayerName();
	const bool bFirst = !CenterBriefed.Contains(Me);
	CenterBriefed.AddUnique(Me);
	const FVector At = GetActorLocation() + FVector(0.0f, 0.0f, CenterZ) + CenterMinerNote() + FVector(-200, 0, 100);
	// His note, a line at a time (the subtitles last about four seconds each).
	const TCHAR* Lines[] = {
		TEXT("Kid, that's the Red Rock Resinator. When it hums, everything near it shakes apart, and the lava comes down three times as fast."),
		TEXT("Red rock cracks under a hammer, and resin burns. Arrows and nails bounce off it, and the cold sets it hard. It has no mind and no blood to poison."),
		TEXT("Don't stand in the hum. Throw my sticks from outside the red ring, and hit a glowing one hard enough to break its channel. Good luck. I didn't have any."),
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(Lines); ++i)
	{
		const FString Text = Lines[i];
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this, Text, At]() { Multicast_RivalSays(TEXT("Old Miner"), Text, At); }),
			0.05f + 5.5f * i, false);
	}
	if (bFirst)
	{
		UDCCAchievementComponent::RecordFor(Who, EDCCAchievementStat::MinersNoteRead);
	}
	if (bFirst && Who->Wallet)
	{
		Who->Wallet->Tell(TEXT("You've read the miner's note. Weaknesses now show on the golems' health bars."));
	}
}

// ---- the fight, every frame, on the server -----------------------------------------------------------------------------

void ADCCArcadeClimb::CenterSetPhase(uint8 Phase)
{
	CenterPhase = Phase;
	++CenterPhaseSerial;
	CenterPhaseStart = ServerTime();
}

void ADCCArcadeClimb::CenterResolve(uint8 Result)
{
	if (CenterResult != 0)
	{
		return;
	}
	CenterResult = Result;
	CenterResolvedAt = ServerTime();
	CenterSetPhase(0);
	CenterPower = 0.0f;
	CenterSetLavaRate(0.0f); // the lava stops where it is
	for (const TWeakObjectPtr<ADCCEnemyCharacter_RedGolem>& W : CenterFoes)
	{
		if (ADCCEnemyCharacter_RedGolem* G = W.Get())
		{
			G->ChannelGlow = 0.0f;
			if (Result == 1 && G->Stats && G->IsAlive())
			{
				G->Stats->ApplyDamage(99999); // the rest crumble with their boss
			}
		}
	}
	if (Result == 1)
	{
		for (TActorIterator<ADCCAmethystGeode> It(GetWorld()); It; ++It)
		{
			if (It->Stats && It->IsAlive())
			{
				It->Stats->ApplyDamage(99999); // and the geodes with them
			}
		}
	}
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	// The Supercan (2026-12-07, Zoe: "make the supercan an interactable item in the saferoom lobby after clearing the
	// resinator with all allies alive"): a win with every crawler still standing marks each of them, and the can stands
	// in the Safe Room for any party with one of them in it (ADCCSupercanFight).
	bool bAllStanding = Result == 1;
	for (APlayerController* PC : Players)
	{
		const ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		bAllStanding &= Crawler && Crawler->IsAlive() && !Crawler->IsDowned();
	}
	for (APlayerController* PC : Players)
	{
		ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		if (Result == 1 && Crawler && Crawler->Wallet)
		{
			Crawler->Wallet->GrantSkin(DCCCosmetics::ScottPirateLook); // Scott only (GrantSkin checks)
			if (bAllStanding && PC->PlayerState)
			{
				DCCProfile::SetForKey(DCCProfile::KeyFor(PC->PlayerState), TEXT("Supercan"), TEXT("Won"), 1.0f);
				Crawler->Wallet->Tell(TEXT("Everyone made it. Something is waiting for you in the Safe Room."));
				UE_LOG(LogTemp, Log, TEXT("[DCC Supercan] %s cleared the Resinator with the whole party standing"), *DCCProfile::KeyFor(PC->PlayerState));
			}
		}
		if (!Crawler || !InCenter(Crawler))
		{
			continue;
		}
		if (Result == 1 && DCCCage::Seated(Crawler))
		{
			AddPoints(PC->PlayerState, 500, TEXT("beat the Red Rock Resinator"));
			if (Crawler->Stats)
			{
				Crawler->Stats->AddExperience(400);
			}
			if (Crawler->Wallet)
			{
				Crawler->Wallet->Tell(TEXT("The Red Rock Resinator comes apart. +500 gold."));
			}
		}
	}
	CageHiss(Result == 1 ? TEXT("MC_CENTER_WIN") : TEXT("MC_CENTER_WIPE"), true);
	if (Result == 1)
	{
		// A level boss is down. Applause (every machine, from CenterWonAt), three firework shows, the audience going wild, a
		// "level boss" achievement for everyone who was there, and, a few seconds on, the hatch opens on the stairs down.
		CenterWonAt = ServerTime();
		CenterDoneAt = 0.0;
		bCenterFloorDone = false;
		const FVector Centre = GetActorLocation() + FVector(0.0f, 0.0f, CenterZ);
		auto Show = [this, Centre](const FString& Banner, float Z)
		{
			if (ADCCFireworks* Fire = GetWorld()->SpawnActorDeferred<ADCCFireworks>(ADCCFireworks::StaticClass(), FTransform(Centre + FVector(0, 0, Z)), nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				Fire->Seed = FMath::Rand();
				Fire->Banner = Banner;
				Fire->FinishSpawning(FTransform(Centre + FVector(0, 0, Z)));
			}
		};
		Show(TEXT("The party broke the Red Rock Resinator!"), 2300.0f);
		FTimerHandle H1, H2, H3;
		GetWorldTimerManager().SetTimer(H1, FTimerDelegate::CreateWeakLambda(this, [Show]() { Show(TEXT("Floor 1 cleared!"), 2100.0f); }), 3.5f, false);
		GetWorldTimerManager().SetTimer(H2, FTimerDelegate::CreateWeakLambda(this, [Show]() { Show(TEXT("Everybody take the stairs!"), 2400.0f); }), 7.0f, false);
		GetWorldTimerManager().SetTimer(H3, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			CageHiss(TEXT("MC_CENTER_STAIRS"), true);
			TArray<APlayerController*> Everyone;
			GetPlayers(Everyone);
			for (APlayerController* PC : Everyone)
			{
				ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
				if (Crawler && Crawler->Wallet && InCenter(Crawler))
				{
					Crawler->Wallet->Tell(TEXT("The hatch is open. The stairs down take everyone: walk in."));
				}
			}
		}), 3.6f, false);
		TArray<ADCCCharacterBase*> Survivors;
		for (APlayerController* PC : Players)
		{
			ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			if (!Crawler || !InCenter(Crawler) || !DCCCage::Seated(Crawler))
			{
				continue;
			}
			Survivors.Add(Crawler);
			UDCCAchievementComponent::RecordFor(Crawler, EDCCAchievementStat::BossesDefeated);
			UDCCAchievementComponent::RecordFor(Crawler, EDCCAchievementStat::FloorsCleared);
			// Kept for good (2026-12-03): once three of the six have it, Hiss has a surprise in the Safe Room.
			DCCProfile::SetForKey(DCCProfile::KeyFor(Crawler->GetPlayerState()), TEXT("Mountain"), TEXT("FloorOneCleared"), 1.0f);
			DCCAudience::Moment(this, Crawler, DCCAudience::EMoment::BossDown);
			DCCAudience::Moment(this, Crawler, DCCAudience::EMoment::RoomClear);
			Crawler->ReactTo(DCCReactions::MomentWin, false);
			// A floor boss pays a class kit: the box for the job they chose (the Walker Kit if they have not chosen).
			if (Crawler->Inventory)
			{
				const EDCCLootBoxTier Box = DCCStarterKits::BoxFor(Crawler);
				Crawler->Inventory->GrantLootBox(Box);
				if (Crawler->Wallet)
				{
					Crawler->Wallet->Tell(FString::Printf(TEXT("The Resinator dropped a %s. Open it in a Safe Room."),
						*StaticEnum<EDCCLootBoxTier>()->GetDisplayNameTextByValue(int64(Box)).ToString()));
				}
			}
		}
		// The floor's superlatives (2026-12-03, Zoe: "Survived the first floor and soaked the most damage, etc"), once the
		// boss's own cards have had their moment.
		TArray<TWeakObjectPtr<ADCCCharacterBase>> Weak(Survivors);
		FTimerHandle Superlatives;
		GetWorldTimerManager().SetTimer(Superlatives, FTimerDelegate::CreateWeakLambda(this, [Weak]()
		{
			TArray<ADCCCharacterBase*> Alive;
			for (const TWeakObjectPtr<ADCCCharacterBase>& W : Weak)
			{
				if (W.IsValid())
				{
					Alive.Add(W.Get());
				}
			}
			DCCFloorTally::GrantFloorOne(Alive);
		}), 9.0f, false);
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Center] resolved: %s"), Result == 1 ? TEXT("the Resinator is down") : TEXT("nobody left standing"));
}

void ADCCArcadeClimb::TickCenter(float DeltaSeconds)
{
	using namespace DCCCenter;
	UWorld* World = GetWorld();
	if (!World || bPaidOut)
	{
		return;
	}
	const double Now = ServerTime();
	const FVector O = GetActorLocation();
	const FVector C = O + FVector(0.0f, 0.0f, CenterZ);
	TArray<APlayerController*> Players;
	GetPlayers(Players);

	// The stairs: stand on the plate in the Junction.
	if (CenterResult != 2)
	{
		const FVector Plate = O + CenterStairPlate();
		for (APlayerController* PC : Players)
		{
			ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			APlayerState* PS = PC ? PC->PlayerState : nullptr;
			if (!Crawler || !PS || !DCCCage::Seated(Crawler))
			{
				if (PS) { CenterStairHold.Remove(PS); }
				continue;
			}
			const FVector D = Crawler->GetActorLocation() - Plate;
			if (FMath::Abs(D.X) < 170.0f && FMath::Abs(D.Y) < 170.0f && D.Z > -50.0f && D.Z < 220.0f)
			{
				const double* Since = CenterStairHold.Find(PS);
				if (!Since)
				{
					CenterStairHold.Add(PS, Now);
					if (Crawler->Wallet)
					{
						Crawler->Wallet->Tell(TEXT("The stairs take a moment. Hold still."));
					}
				}
				else if (Now - *Since >= StairSeconds)
				{
					CenterStairHold.Remove(PS);
					CenterDescend(Crawler);
				}
			}
			else
			{
				CenterStairHold.Remove(PS);
			}
		}
	}
	if (bCenterEngaged && CenterResult == 1 && !bCenterFloorDone)
	{
		TArray<ADCCCharacterBase*> Here;
		for (APlayerController* PC : Players)
		{
			ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			if (Crawler && InCenter(Crawler) && DCCCage::Seated(Crawler))
			{
				Here.Add(Crawler);
			}
		}
		CenterTickStairs(Here);
	}
	// The threshold. Crossing it starts the fight; once you have crossed into a fight, it will not let you back up the hall.
	if (CenterResult == 0)
	{
		for (APlayerController* PC : Players)
		{
			ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			APlayerState* PS = PC ? PC->PlayerState : nullptr;
			if (!Crawler || !PS || !InCenter(Crawler) || !DCCCage::Seated(Crawler))
			{
				continue;
			}
			if (InArena(Crawler))
			{
				if (!bCenterEngaged && (CenterStartedAt < 0.0 || Now - CenterStartedAt > 8.0)) // a reset fight waits a moment
				{
					UE_LOG(LogTemp, Log, TEXT("[DCC Center] %s crossed the line at %s"), *PS->GetPlayerName(), *Crawler->GetActorLocation().ToCompactString());
					StartCenter();
					bCenterEverHad = true;
					CageHiss(TEXT("MC_BOSS_START"), true); // B-B-B-BOSS BATTLE
				}
				if (!CenterFighters.Contains(PS))
				{
					CenterFighters.Add(PS);
					if (Crawler->Wallet)
					{
						Crawler->Wallet->Tell(TEXT("Across the line. Stay out of the red rings and hit them with what they are weak to."));
					}
				}
			}
			else if (bCenterEngaged && CenterFighters.Contains(PS))
			{
				// Back over the line: the invisible wall puts them back in.
				FVector At = Crawler->GetActorLocation();
				At.Y = GetActorLocation().Y - CenterHalf + 80.0f;
				Crawler->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
				if (UCharacterMovementComponent* Move = Crawler->GetCharacterMovement())
				{
					Move->Velocity = FVector::ZeroVector;
				}
				double& Told = CenterSealToldAt.FindOrAdd(PS);
				if (Now - Told > 6.0 && Crawler->Wallet)
				{
					Told = Now;
					Crawler->Wallet->Tell(TEXT("The way back is sealed until the Resinator falls."));
				}
			}
		}
	}
	if (!bCenterEngaged || CenterResult != 0)
	{
		return;
	}

	// Who is in the fight and on their feet (not those still up the hall).
	TArray<ADCCCharacterBase*> Down;
	for (APlayerController* PC : Players)
	{
		ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		if (Crawler && InArena(Crawler) && DCCCage::Seated(Crawler))
		{
			Down.Add(Crawler);
		}
	}
	auto TellDown = [&Down](const FString& Message)
	{
		for (ADCCCharacterBase* Crawler : Down)
		{
			if (Crawler->Wallet)
			{
				Crawler->Wallet->Tell(Message);
			}
		}
	};

	// Resolution: the boss falls, or nobody is left standing down here.
	ADCCEnemyCharacter_RedGolem* Boss = nullptr;
	int32 GolemsAlive = 0;
	for (const TWeakObjectPtr<ADCCEnemyCharacter_RedGolem>& W : CenterFoes)
	{
		ADCCEnemyCharacter_RedGolem* G = W.Get();
		if (G && G->IsAlive())
		{
			if (G->bBossGolem) { Boss = G; } else { ++GolemsAlive; }
		}
	}
	if (!Boss)
	{
		// Won only on a real kill (2026-12-05, Zoe: the Resinator was "defeated" moments after a fight began, twice). The boss
		// this fight spawned must still exist and be at 0 HP. Anything else (it fell out of the world, was cleaned up, never
		// spawned) ends the fight unresolved: the foes go, and the next crawler over the line starts it fresh.
		const ADCCEnemyCharacter_RedGolem* Spawned = SpawnedCenterBoss.Get();
		const bool bKilled = Spawned && Spawned->Stats && Spawned->Stats->CurrentHitPoints <= 0;
		if (bKilled)
		{
			CenterResolve(1);
			return;
		}
		UE_LOG(LogTemp, Warning, TEXT("[DCC Center] the Resinator went missing %.1f s into the fight (%s): not a win; resetting the fight"),
			float(Now - CenterStartedAt), Spawned ? *FString::Printf(TEXT("at %s, %d HP"), *Spawned->GetActorLocation().ToCompactString(),
			Spawned->Stats ? Spawned->Stats->CurrentHitPoints : -1) : TEXT("gone"));
		for (const TWeakObjectPtr<ADCCEnemyCharacter_RedGolem>& W : CenterFoes)
		{
			if (ADCCEnemyCharacter_RedGolem* G = W.Get())
			{
				G->Destroy();
			}
		}
		CenterFoes.Reset();
		SpawnedCenterBoss = nullptr;
		CenterFighters.Reset();
		bCenterEngaged = false;
		return;
	}
	// Rivals down here (2026-11-30, Zoe: "all the crawlers need to move out of the vibration zone, and stay away from the lava!
	// ... they didn't really move at all"): a ring that is warming up or humming, or lava under their feet, and they get out,
	// then go back to the fight.
	for (const TWeakObjectPtr<ADCCEnemyCharacter>& Weak : CenterRivals)
	{
		ADCCEnemyCharacter* R = Weak.Get();
		if (!R || !R->IsAlive() || !InCenter(R))
		{
			continue;
		}
		const FVector At = R->GetActorLocation();
		FVector Flee = FVector::ZeroVector;
		if (CenterPhase != 0)
		{
			for (const TWeakObjectPtr<ADCCEnemyCharacter_RedGolem>& W : CenterFoes)
			{
				const ADCCEnemyCharacter_RedGolem* G = W.Get();
				if (G && G->IsAlive() && !CenterBroken.Contains(W))
				{
					const FVector D = At - G->GetActorLocation();
					if (D.Size2D() < G->HumRadius + 250.0f)
					{
						Flee += D.GetSafeNormal2D() * (G->HumRadius + 250.0f - D.Size2D());
					}
				}
			}
		}
		for (TActorIterator<ADCCAmethystGeode> It(World); It; ++It)
		{
			const FVector D = At - It->GetActorLocation();
			if (It->IsAlive() && D.Size2D() < ADCCAmethystGeode::AuraRadius + 200.0f)
			{
				Flee += D.GetSafeNormal2D() * (ADCCAmethystGeode::AuraRadius + 200.0f - D.Size2D());
			}
		}
		const FVector Local = At - O;
		if (CenterLavaAt(FVector(Local.X, Local.Y, 0.0f)) || CenterLavaAt(FVector(Local.X * 1.15f, Local.Y * 1.15f, 0.0f)))
		{
			Flee += -FVector(Local.X, Local.Y, 0.0f).GetSafeNormal() * 1000.0f; // inward, toward the island
		}
		// Too close to the Resinator itself while it is winding up a swing or about to surface: back off a little too.
		if (Boss && Boss->IsAlive())
		{
			const FVector D = At - Boss->GetActorLocation();
			const float Keep = 900.0f;
			if (D.Size2D() < Keep && Boss->IsWindingUp())
			{
				Flee += D.GetSafeNormal2D() * (Keep - D.Size2D());
			}
		}
		if (!Flee.IsNearlyZero())
		{
			// A real order (ADCCEnemyCharacter::FleeToward): the old push was undone every frame by the AI's own StopMovement.
			FVector Safe = At + Flee.GetSafeNormal2D() * 700.0f;
			const FVector SafeLocal = Safe - O;
			if (CenterLavaAt(FVector(SafeLocal.X, SafeLocal.Y, 0.0f)))
			{
				Safe = At - FVector(Local.X, Local.Y, 0.0f).GetSafeNormal() * 700.0f; // the island, not more lava
			}
			R->ForgetTarget();
			R->FleeToward(Safe, 1.2f);
			R->bSiegeMarch = false;
			R->bSiegeFight = true;
		}
		else
		{
			R->bSiegeMarch = false;
			R->bSiegeFight = true;
		}
	}

	// Hiss when the floor cracks (no more than every 20 s).
	for (TActorIterator<ADCCAmethystGeode> It(World); It; ++It)
	{
		if (It->IsAlive() && !It->IsUp() && Now - LastGeodeCallAt > 20.0)
		{
			LastGeodeCallAt = Now;
			CageHiss(TEXT("MC_BOSS_GEODE"), true);
			break;
		}
	}
	// Hiss at half and near the end.
	if (Boss->Stats && Boss->Stats->MaxHitPoints > 0)
	{
		const float Frac = float(Boss->Stats->CurrentHitPoints) / float(Boss->Stats->MaxHitPoints);
		if (!bBossHalfSaid && Frac <= 0.5f) { bBossHalfSaid = true; CageHiss(TEXT("MC_BOSS_HALF"), true); }
		if (!bBossLowSaid && Frac <= 0.2f) { bBossLowSaid = true; CageHiss(TEXT("MC_BOSS_LOW"), true); }
	}
	int32 RivalsDown = 0;
	for (const TWeakObjectPtr<ADCCEnemyCharacter>& R : CenterRivals)
	{
		RivalsDown += R.IsValid() && R->IsAlive() && InCenter(R.Get()) ? 1 : 0;
	}
	if (Down.Num() > 0 || RivalsDown > 0)
	{
		CenterWipeSince = -1.0;
	}
	else if (bCenterEverHad)
	{
		if (CenterWipeSince < 0.0)
		{
			CenterWipeSince = Now;
		}
		else if (Now - CenterWipeSince > 8.0)
		{
			// Nobody left fighting: not the end of the Center, just of this attempt. Whoever comes down next starts over.
			CageHiss(TEXT("MC_CENTER_WIPE"), true);
			CenterReset();
			return;
		}
	}

	// Who is channelling, and how strongly.
	auto Going = [this](ADCCEnemyCharacter_RedGolem* G, const TWeakObjectPtr<ADCCEnemyCharacter_RedGolem>& W)
	{
		return G && G->IsAlive() && !CenterBroken.Contains(W);
	};
	auto ComputePower = [&]()
	{
		float P = 0.0f;
		// Each geode standing is a little more channel (2026-11-30): the lava runs faster while they hum.
		for (TActorIterator<ADCCAmethystGeode> It(World); It; ++It)
		{
			P += It->IsUp() ? 0.12f : 0.0f;
		}
		for (const TWeakObjectPtr<ADCCEnemyCharacter_RedGolem>& W : CenterFoes)
		{
			ADCCEnemyCharacter_RedGolem* G = W.Get();
			P += Going(G, W) ? (G->bBossGolem ? 0.40f : 0.15f) : 0.0f;
		}
		return FMath::Min(P, 1.0f);
	};

	const float Since = float(Now - CenterPhaseStart);
	if (CenterPhase == 0)
	{
		if (Down.Num() == 0)
		{
			CenterNextChannelAt = FMath::Max(CenterNextChannelAt, Now + 6.0);
		}
		else if (Now >= CenterNextChannelAt)
		{
			CenterBroken.Reset();
			CenterStartHp.Reset();
			for (const TWeakObjectPtr<ADCCEnemyCharacter_RedGolem>& W : CenterFoes)
			{
				if (ADCCEnemyCharacter_RedGolem* G = W.Get(); G && G->Stats && G->IsAlive())
				{
					CenterStartHp.Add(W, G->Stats->CurrentHitPoints);
					if (G->bBossGolem)
					{
						CenterBossStartHp = G->Stats->CurrentHitPoints;
					}
				}
			}
			CenterPower = ComputePower();
			CenterSetPhase(1);
			if (!bHumExplained)
			{
				bHumExplained = true;
				TellDown(TEXT("THE HUM IS COMING. Get out of the red rings, or hit a glowing golem hard enough to break its channel."));
			}
			CageHiss(TEXT("MC_CENTER_CHANNEL"));
			UE_LOG(LogTemp, Log, TEXT("[DCC Center] warning: power %.2f, %d golems"), CenterPower, GolemsAlive);
		}
	}
	else
	{
		// Breaks: a channeler that has lost enough health since the warning stops.
		for (const TWeakObjectPtr<ADCCEnemyCharacter_RedGolem>& W : CenterFoes)
		{
			ADCCEnemyCharacter_RedGolem* G = W.Get();
			const int32* Start = CenterStartHp.Find(W);
			if (!Going(G, W) || !Start || !G->Stats)
			{
				continue;
			}
			if (*Start - G->Stats->CurrentHitPoints >= FMath::RoundToInt(G->BreakFraction * G->Stats->MaxHitPoints))
			{
				CenterBroken.Add(W);
				G->ChannelGlow = 0.0f;
				for (ADCCCharacterBase* Crawler : Down)
				{
					UDCCAchievementComponent::RecordFor(Crawler, EDCCAchievementStat::ChannelsBroken); // the whole party broke it
				}
				TellDown(G->bBossGolem ? FString(TEXT("THE RESINATOR'S CHANNEL BREAKS!")) : FString(TEXT("A golem's channel cracks apart.")));
				CageHiss(TEXT("MC_CENTER_BREAK"));
				UE_LOG(LogTemp, Log, TEXT("[DCC Center] a channel breaks (%s)"), G->bBossGolem ? TEXT("the boss") : TEXT("a golem"));
			}
		}
		CenterPower = ComputePower();
		const float Glow = CenterPhase == 1 ? 0.15f + 0.55f * FMath::Clamp(Since / WarnSeconds, 0.0f, 1.0f) : 1.0f;
		for (const TWeakObjectPtr<ADCCEnemyCharacter_RedGolem>& W : CenterFoes)
		{
			if (ADCCEnemyCharacter_RedGolem* G = W.Get())
			{
				G->ChannelGlow = Going(G, W) ? Glow : 0.0f;
			}
		}

		if (CenterPower <= 0.0f)
		{
			// Every channel broken: it ends early.
			for (const TWeakObjectPtr<ADCCEnemyCharacter_RedGolem>& W : CenterFoes)
			{
				if (ADCCEnemyCharacter_RedGolem* G = W.Get()) { G->ChannelGlow = 0.0f; }
			}
			CenterSetLavaRate(1.0f);
			CenterSetPhase(0);
			CenterNextChannelAt = Now + QuietSeconds * 0.6;
		}
		else if (CenterPhase == 1 && Since >= WarnSeconds)
		{
			CenterSetPhase(2);
			CenterSetLavaRate(1.0f + 2.0f * CenterPower);
		}
		else if (CenterPhase == 2)
		{
			// The hum hurts everyone in a ring: the boss's is wide and hard, a golem's small.
			for (ADCCCharacterBase* Crawler : Down)
			{
				if (!Crawler->Stats || !Crawler->GetPlayerState())
				{
					continue;
				}
				float Rate = 0.0f; // share of max health a second
				for (const TWeakObjectPtr<ADCCEnemyCharacter_RedGolem>& W : CenterFoes)
				{
					ADCCEnemyCharacter_RedGolem* G = W.Get();
					if (Going(G, W) && FVector::Dist2D(G->GetActorLocation(), Crawler->GetActorLocation()) < G->HumRadius)
					{
						Rate += G->bBossGolem ? 0.06f : 0.04f;
					}
				}
				if (Rate > 0.0f)
				{
					float& Acc = CenterHumAcc.FindOrAdd(Crawler->GetPlayerState());
					Acc += Rate * DeltaSeconds * Crawler->Stats->MaxHitPoints;
					const int32 Chunk = FMath::FloorToInt(Acc);
					if (Chunk >= 1)
					{
						Acc -= Chunk;
						Crawler->Stats->ApplyDamage(Chunk);
					}
				}
			}
			if (Since >= ChannelSeconds)
			{
				for (const TWeakObjectPtr<ADCCEnemyCharacter_RedGolem>& W : CenterFoes)
				{
					if (ADCCEnemyCharacter_RedGolem* G = W.Get()) { G->ChannelGlow = 0.0f; }
				}
				CenterSetLavaRate(1.0f);
				CenterSetPhase(0);
				CenterPower = 0.0f;
				CenterNextChannelAt = Now + QuietSeconds;
			}
		}
	}
}

// ---- what every machine sees and hears ---------------------------------------------------------------------------------

void ADCCArcadeClimb::ClientTickCenter(float DeltaSeconds)
{
	using namespace DCCCenter;
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const FVector C = GetActorLocation() + FVector(0.0f, 0.0f, CenterZ);

	// The lava: strips along the walls, then slabs from every edge.
	auto SetBox = [this, &C](TWeakObjectPtr<AActor>& Box, const FVector& Min, const FVector& Max, bool bShow)
	{
		if (!Box.IsValid())
		{
			if (!bShow)
			{
				return;
			}
			Box = Shape(TEXT("Cube"), C, FVector(100.0f), FLinearColor(3.0f, 0.6f, 0.05f), FRotator::ZeroRotator, false);
			Paint(Box.Get(), TEXT("/Game/DCC/Materials/M_DCCLavaWorld")); // world-aligned: the sides wear the top's texture (2026-12-06)
		}
		if (AActor* Actor = Box.Get())
		{
			bShow = bShow && Max.X - Min.X > 5.0f && Max.Y - Min.Y > 5.0f;
			Actor->SetActorHiddenInGame(!bShow);
			if (bShow)
			{
				Actor->SetActorScale3D((Max - Min) / 100.0f);
				Actor->SetActorLocation(C + (Min + Max) * 0.5f);
			}
		}
	};
	CenterLavaParts.SetNum(9);
	{
		const float L = CenterLavaNow();
		const float F1 = FMath::Clamp(L / ChannelFill, 0.0f, 1.0f);
		const float F2 = FMath::Clamp((L - ChannelFill) / FloodSeconds, 0.0f, 1.0f);
		const bool bOn = bCenterEngaged;
		const float Half = CenterHalf, W = StripWidth, Len = F1 * Half;
		// Channels: along the north and south walls (x runs both ways from the middle), and the east and west (y).
		SetBox(CenterLavaParts[0], FVector(-Len, Half - W, 0), FVector(Len, Half, 30), bOn && F1 > 0.0f);
		// The south channel goes round the stone apron where the hall comes in.
		SetBox(CenterLavaParts[1], FVector(-Len, -Half, 0), FVector(-BridgeHalf, -Half + W, 30), bOn && Len > BridgeHalf);
		SetBox(CenterLavaParts[8], FVector(BridgeHalf, -Half, 0), FVector(Len, -Half + W, 30), bOn && Len > BridgeHalf);
		SetBox(CenterLavaParts[2], FVector(Half - W, -Len, 0), FVector(Half, Len, 30), bOn && F1 > 0.0f);
		SetBox(CenterLavaParts[3], FVector(-Half, -Len, 0), FVector(-Half + W, Len, 30), bOn && F1 > 0.0f);
		// The flood: four slabs closing in, each a centimetre higher than the last so the corners do not flicker.
		const float H = Half - F2 * (Half - CenterIsland);
		const bool bFlood = bOn && F2 > 0.0f;
		SetBox(CenterLavaParts[4], FVector(-Half, H, 0), FVector(Half, Half, 60), bFlood);
		SetBox(CenterLavaParts[5], FVector(-Half, -Half, 1), FVector(Half, -H, 61), bFlood);
		SetBox(CenterLavaParts[6], FVector(H, -Half, 2), FVector(Half, Half, 62), bFlood);
		SetBox(CenterLavaParts[7], FVector(-Half, -Half, 3), FVector(-H, Half, 63), bFlood);
	}

	// The rings (2026-12-03, Zoe: "adding a gausian(?) blur or transparent ripple in the air that's not visible inside it, but
	// you can see from the outside ... it seems like they might not be centered on the channeling baddies. Or that we might have
	// extra"). They were pillars placed once where a golem first glowed, so they stayed behind when it moved, and a golem that
	// died left its ring up. Now: a one-sided cylinder of rising red ripples (M_HumWall) round every channeler, moved onto it
	// every frame and faded with its charge; from inside you see nothing, from outside a wall of shimmer. Rings whose golem is
	// gone are hidden.
	{
		UMaterialInterface* WallMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DCC/Characters/Golems/M_HumWall.M_HumWall"));
		UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		for (auto It = CenterRings.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				for (const TWeakObjectPtr<AActor>& Old : It.Value())
				{
					if (AActor* P = Old.Get())
					{
						P->Destroy();
					}
				}
				It.RemoveCurrent();
			}
		}
		for (TActorIterator<ADCCEnemyCharacter_RedGolem> It(World); It; ++It)
		{
			ADCCEnemyCharacter_RedGolem* G = *It;
			TArray<TWeakObjectPtr<AActor>>& Ring = CenterRings.FindOrAdd(TWeakObjectPtr<AActor>(G));
			// The grotto's pilot gets one too while he hums (2026-12-08); the Center's fight never drives him.
			const bool bPilot = G->bClassicBody && G == GrottoBoss.Get() && GrottoResult == 1;
			const bool bShow = (bPilot || (!G->bClassicBody && bCenterEngaged && CenterPhase >= 1)) && G->IsAlive() && G->ChannelGlow > 0.05f;
			if (Ring.Num() == 0 && bShow && WallMat && Cyl)
			{
				FActorSpawnParameters P;
				P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				if (AStaticMeshActor* Wall = World->SpawnActor<AStaticMeshActor>(G->GetActorLocation(), FRotator::ZeroRotator, P))
				{
					UStaticMeshComponent* M = Wall->GetStaticMeshComponent();
					M->SetMobility(EComponentMobility::Movable);
					M->SetStaticMesh(Cyl);
					M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					M->SetCastShadow(false);
					M->SetMaterial(0, UMaterialInstanceDynamic::Create(WallMat, Wall));
					LocalActors.Add(Wall);
					Ring.Add(Wall);
				}
			}
			for (const TWeakObjectPtr<AActor>& Piece : Ring)
			{
				AActor* Wall = Piece.Get();
				if (!Wall)
				{
					continue;
				}
				Wall->SetActorHiddenInGame(!bShow);
				if (!bShow)
				{
					continue;
				}
				// 4 m tall, from just under the floor, centred on the golem wherever it is now.
				const FVector At = G->GetActorLocation();
				const float FloorZ = bPilot ? At.Z - G->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : C.Z; // his grotto is up the mountain
				Wall->SetActorLocation(FVector(At.X, At.Y, FloorZ + 180.0f));
				Wall->SetActorScale3D(FVector(G->HumRadius * 2.0f / 100.0f, G->HumRadius * 2.0f / 100.0f, 4.0f));
				if (UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(Cast<AStaticMeshActor>(Wall)->GetStaticMeshComponent()->GetMaterial(0)))
				{
					Mid->SetScalarParameterValue(TEXT("Strength"), FMath::Clamp(G->ChannelGlow, 0.0f, 1.0f));
					// The cavern's exposure is pinned dark, so any real glow blazes: keep it a faint red shimmer.
					// His grotto is dark and not pinned, and at 0.22 his ring barely read (2026-12-08): brighter there.
					Mid->SetScalarParameterValue(TEXT("Glow"), bPilot ? 0.9f : 0.22f);
					Mid->SetVectorParameterValue(TEXT("Colour"), FLinearColor(1.0f, 0.07f, 0.04f));
				}
			}
		}
	}

	// The threshold: red while a fight holds it shut.
	{
		const bool bShut = bCenterEngaged && CenterResult == 0;
		if (AActor* Amber = CenterThreshold[0].Get()) { Amber->SetActorHiddenInGame(bShut); }
		if (AActor* Red = CenterThreshold[1].Get()) { Red->SetActorHiddenInGame(!bShut); }
	}
	// The landing: a fanfare and the crowd as you walk into the tunnel.
	if (APlayerController* Local = World->GetFirstPlayerController(); Local && Local->IsLocalController())
	{
		const APawn* Body = Local->GetPawn();
		const FVector D = Body ? Body->GetActorLocation() - (C + CenterLanding()) : FVector(1e6f);
		const bool bThere = FMath::Abs(D.X) < 2100.0f && FMath::Abs(D.Y) < 2100.0f && FMath::Abs(D.Z) < 900.0f;
		if (bThere && !bLandingCheered)
		{
			DCCSynth::PlayPcm(World, FanfarePcm(22050), 22050, nullptr, 0.9f, 1.0f);
			DCCSynth::PlayPcm(World, ApplausePcm(22050, 6.0f), 22050, nullptr, 0.6f, 1.0f);
		}
		bLandingCheered = bThere;
	}

	// The win: the hatch rises and slides apart, the stairs light up, the signs come on; applause for whoever is down here.
	{
		const float Open = (bCenterEngaged && CenterResult == 1 && CenterWonAt > 0.0) ? float(ServerTime() - CenterWonAt) - 3.0f : -1.0f;
		const float Rise = FMath::Clamp(Open / 1.0f, 0.0f, 1.0f);
		const float SlideT = FMath::Clamp((Open - 1.0f) / 2.0f, 0.0f, 1.0f);
		const float Slide = SlideT * SlideT * (3.0f - 2.0f * SlideT);
		if (AActor* Disc = CenterIslandDisc.Get())
		{
			Disc->SetActorHiddenInGame(Open >= 0.0f); // it sat over the hatch: nothing seemed to open
		}
		for (int32 i = 0; i < 2; ++i)
		{
			if (AActor* Door = CenterHatch[i].Get())
			{
				const float Side = i == 0 ? -1.0f : 1.0f;
				Door->SetActorLocation(C + FVector(Side * (160.0f + 340.0f * Slide), 0.0f, -15.0f + 36.0f * Rise));
			}
		}
		if (AActor* Glow = CenterStairGlow.Get())
		{
			Glow->SetActorHiddenInGame(Open < 1.5f);
		}
	}
	if (CenterResult != CenterSeenResult)
	{
		CenterSeenResult = CenterResult;
		APlayerController* Listener = World->GetFirstPlayerController();
		const APawn* Body = Listener && Listener->IsLocalController() ? Listener->GetPawn() : nullptr;
		if (CenterResult == 1 && Body && InCenter(Body))
		{
			DCCSynth::PlayPcm(World, ApplausePcm(22050, 8.5f), 22050, nullptr, 1.0f, 1.0f);
		}
	}

	// The hum and the shake, for the machine whose player is down here.
	APlayerController* PC = World->GetFirstPlayerController();
	APawn* Pawn = PC && PC->IsLocalController() ? PC->GetPawn() : nullptr;
	const float Shimmer = HumShimmerFor(Pawn);
	if (CenterPhaseSerial != CenterSeenSerial)
	{
		CenterSeenSerial = CenterPhaseSerial;
		if (bCenterEngaged && CenterPhase == 1 && Pawn && InArena(Pawn))
		{
			DCCSynth::PlayPcm(World, HumPcm(22050), 22050, nullptr, 1.0f, 1.0f);
			UE_LOG(LogTemp, Log, TEXT("[DCC Center] the hum plays here"));
		}
	}
	// The hidden boss's hum, heard once each time it starts building (his is 2.5 s of warning and 6 s of hum: DCCGrotto).
	if (const ADCCEnemyCharacter_RedGolem* Pilot = Cast<ADCCEnemyCharacter_RedGolem>(GrottoBoss.Get()))
	{
		const bool bBuilding = GrottoResult == 1 && Pilot->IsAlive() && Pilot->ChannelGlow > 0.01f;
		if (!bBuilding)
		{
			bGrottoHumHeard = false;
		}
		else if (!bGrottoHumHeard && Pawn && InGrotto(Pawn))
		{
			bGrottoHumHeard = true;
			DCCSynth::PlayPcm(World, HumPcm(22050, 2.5f, 6.0f), 22050, nullptr, 1.0f, 1.0f);
			UE_LOG(LogTemp, Log, TEXT("[DCC Grotto] the hum plays here"));
		}
	}
	if (ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(Pawn))
	{
		if (Shimmer > 0.01f)
		{
			Crawler->AddScreenShake(0.5f * Shimmer, 0.22f);
		}
		// The picture itself: fringing at the edges and a heavy vignette, over the whole screen.
		TArray<UCameraComponent*> Cams;
		Crawler->GetComponents<UCameraComponent>(Cams);
		if (Shimmer > 0.01f)
		{
			const float Pulse = 0.5f + 0.5f * FMath::Sin(float(World->GetTimeSeconds()) * 2.0f * PI * 6.0f);
			for (UCameraComponent* Cam : Cams)
			{
				Cam->PostProcessBlendWeight = 1.0f;
				Cam->PostProcessSettings.bOverride_SceneFringeIntensity = true;
				Cam->PostProcessSettings.SceneFringeIntensity = (1.5f + 3.5f * Pulse) * Shimmer;
				Cam->PostProcessSettings.bOverride_VignetteIntensity = true;
				Cam->PostProcessSettings.VignetteIntensity = 0.45f + 0.5f * Shimmer;
			}
			bCenterPpOn = true;
		}
		else if (bCenterPpOn)
		{
			for (UCameraComponent* Cam : Cams)
			{
				Cam->PostProcessSettings.bOverride_SceneFringeIntensity = false;
				Cam->PostProcessSettings.bOverride_VignetteIntensity = false;
			}
			bCenterPpOn = false;
		}
	}
}


// ---- the live chat's nerves (2026-12-04) --------------------------------------------------------------------------------
// The hall slopes down toward the Resinator. At its top chat starts whispering; at the glowing threshold it is screaming.

float ADCCArcadeClimb::BossNearness(const AActor* Viewer, FString& OutBoss) const
{
	using namespace DCCCenter;
	if (!Viewer || bCenterEngaged || bCenterFloorDone || !InCenter(Viewer))
	{
		return 0.0f;
	}
	const float Y = Viewer->GetActorLocation().Y - GetActorLocation().Y;
	// 0 at the top of the hall (-3500 - HallLen), 1 at the threshold (-3500) and beyond.
	const float Down = FMath::Clamp(1.0f - (-3500.0f - Y) / HallLen, 0.0f, 1.0f);
	OutBoss = TEXT("the Resinator");
	return 0.45f + 0.55f * Down;
}

// ---- the boss battle HUD's feed ----------------------------------------------------------------------------------------

bool ADCCArcadeClimb::GetBossPanel(const AActor* Viewer, FDCCBossPanel& Out) const
{
	using namespace DCCCenter;
	if (GetGrottoPanel(Viewer, Out))
	{
		return true; // the hidden boss (DCCMountainGrotto.cpp)
	}
	if (!bCenterEngaged || !InCenter(Viewer))
	{
		return Super::GetBossPanel(Viewer, Out);
	}
	ADCCEnemyCharacter_Resinator* Boss = CenterBoss();
	Out.bActive = true;
	Out.Kicker = TEXT("FLOOR BOSS");
	Out.Name = TEXT("THE RED ROCK RESINATOR");
	Out.Title = TEXT("Platinum mine. Meltdown in progress.");
	Out.Accent = FLinearColor(1.0f, 0.42f, 0.14f);
	Out.Boss = Boss;
	Out.Level = Boss && Boss->Stats ? Boss->Stats->Level : 0;
	Out.Result = CenterResult;
	Out.WonLine = TEXT("THE RESINATOR IS DOWN");
	Out.LostLine = TEXT("THE CENTER KEEPS ITS OWN");
	Out.WonTitle = TEXT("Floor 1 cleared. The stairs down are open.");

	// What it is weak to, resists and is immune to: shown by the viewer's intel tier (ADCCHUD::IntelTierFor).
	if (Boss && Boss->Stats)
	{
		for (int32 i = 1; i < static_cast<int32>(EDCCDamageType::MAX); ++i)
		{
			const EDCCDamageType Type = static_cast<EDCCDamageType>(i);
			const FString Name = FString(ADCCEnemyCharacter_RedGolem::DamageTypeName(Type)).ToUpper();
			FDCCBossChip Chip;
			switch (Boss->Stats->GetResistanceLevel(Type))
			{
			case EDCCResistanceLevel::Vulnerable: Chip.Prefix = TEXT("WEAK"); Chip.Text = Name + TEXT(" x2"); Chip.Colour = FLinearColor(1.0f, 0.62f, 0.2f); Chip.MinTier = 2; break;
			case EDCCResistanceLevel::Resistant: Chip.Prefix = TEXT("RESISTS"); Chip.Text = Name; Chip.Colour = FLinearColor(0.6f, 0.75f, 0.95f); Chip.MinTier = 3; break;
			case EDCCResistanceLevel::Immune: Chip.Prefix = TEXT("IMMUNE"); Chip.Text = Name; Chip.Colour = FLinearColor(0.62f, 0.62f, 0.68f); Chip.MinTier = 3; break;
			default: continue;
			}
			Out.Chips.Add(Chip);
		}
	}

	// The hum: its warning fills, its channel drains, and the break meter shows how close the team is to cracking it.
	const float Since = float(ServerTime() - CenterPhaseStart);
	if (CenterResult == 0 && CenterPhase == 1)
	{
		Out.CastLabel = TEXT("THE HUM IS COMING");
		Out.CastFraction = FMath::Clamp(Since / WarnSeconds, 0.0f, 1.0f);
		Out.CastNote = FString::Printf(TEXT("%ds"), FMath::CeilToInt(FMath::Max(0.0f, WarnSeconds - Since)));
		Out.CastColour = FLinearColor(1.0f, 0.68f, 0.25f);
	}
	else if (CenterResult == 0 && CenterPhase == 2)
	{
		Out.CastLabel = TEXT("HUMMING");
		Out.CastFraction = FMath::Clamp(1.0f - Since / ChannelSeconds, 0.0f, 1.0f);
		Out.CastNote = FString::Printf(TEXT("%ds"), FMath::CeilToInt(FMath::Max(0.0f, ChannelSeconds - Since)));
		Out.CastColour = FLinearColor(1.0f, 0.32f, 0.22f);
	}
	if (Out.CastFraction >= 0.0f && Boss && Boss->Stats && CenterBossStartHp > 0)
	{
		const float Need = FMath::Max(1.0f, Boss->BreakFraction * Boss->Stats->MaxHitPoints);
		Out.BreakFraction = Boss->ChannelGlow < 0.05f ? 1.0f : FMath::Clamp(float(CenterBossStartHp - Boss->Stats->CurrentHitPoints) / Need, 0.0f, 1.0f);
		if (Boss->ChannelGlow < 0.05f)
		{
			Out.CastLabel = TEXT("CHANNEL BROKEN");
			Out.CastColour = FLinearColor(0.45f, 1.0f, 0.6f);
		}
	}

	// The golems, each glowing while it channels.
	Out.AddsLabel = TEXT("GOLEMS");
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ADCCEnemyCharacter_RedGolem> It(World); It; ++It)
		{
			if (!It->bBossGolem && !It->bClassicBody) // the grotto's pilot is not one of the Center's golems
			{
				FDCCBossAdd Add;
				Add.Body = *It;
				Add.Glow = It->ChannelGlow;
				Out.Adds.Add(Add);
			}
		}
	}

	// The lava, as a share of the way from the walls to the island.
	FDCCBossMeter Lava;
	Lava.Label = TEXT("LAVA");
	Lava.Fraction = FMath::Clamp(CenterLavaNow() / (ChannelFill + FloodSeconds), 0.0f, 1.0f);
	Lava.Value = FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Lava.Fraction * 100.0f));
	Lava.Colour = FLinearColor(1.0f, 0.36f, 0.08f);
	Out.Meters.Add(Lava);
	return true;
}

// ---- after the win: the stairs down ------------------------------------------------------------------------------------
// Anyone who walks to the bottom of the shaft is through. There is no seat count and no key: every crawler on their feet is
// let through (Zoe: "a staircase down that appears and lets all crawlers through"). Floor 2 is not built, so the stairs end at
// its landing, a small room where they wait; the floor ends when everyone alive is through, or a minute after the win.

void ADCCArcadeClimb::CenterTickStairs(const TArray<ADCCCharacterBase*>& Down)
{
	const double Now = ServerTime();
	const FVector C = GetActorLocation() + FVector(0.0f, 0.0f, CenterZ);
	if (Now - CenterWonAt > 3.5)
	{
		for (ADCCCharacterBase* Crawler : Down)
		{
			APlayerState* PS = Crawler->GetPlayerState();
			const FVector D = Crawler->GetActorLocation() - C;
			const float Feet = D.Z - 90.0f;
			if (!PS || CenterThrough.Contains(PS) || FMath::Abs(D.X) > 340.0f || D.Y < -420.0f || D.Y > 420.0f || Feet > -150.0f)
			{
				continue;
			}
			CenterThrough.Add(PS);
			AddPoints(PS, 250, TEXT("took the stairs down"));
			Crawler->ForgetFall(3.0);
			Crawler->TeleportTo(C + CenterLanding() + FVector(FMath::FRandRange(-500.0f, 500.0f), -1500.0f, 110.0f), FRotator(0, 90, 0), false, true);
			if (Crawler->Wallet)
			{
				Crawler->Wallet->Tell(TEXT("Through. Floor 2 is not built yet: wait here for the rest of your party."));
			}
			UE_LOG(LogTemp, Log, TEXT("[DCC Center] %s takes the stairs (%d through)"), *PS->GetPlayerName(), CenterThrough.Num());
			if (CenterThrough.Num() == 1)
			{
				CageHiss(TEXT("MC_CENTER_THROUGH"), true);
			}
		}
	}
	if (CenterDoneAt <= 0.0)
	{
		TArray<APlayerController*> Everyone;
		GetPlayers(Everyone);
		int32 Waiting = 0;
		for (APlayerController* PC : Everyone)
		{
			ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			APlayerState* PS = PC ? PC->PlayerState : nullptr;
			Waiting += Crawler && PS && DCCCage::Seated(Crawler) && !CenterThrough.Contains(PS) ? 1 : 0;
		}
		if ((CenterThrough.Num() > 0 && Waiting == 0) || Now - CenterResolvedAt > 75.0)
		{
			CenterDoneAt = Now + 6.0;
			UE_LOG(LogTemp, Log, TEXT("[DCC Center] the floor ends in 6 s (%d through, %d waiting)"), CenterThrough.Num(), Waiting);
		}
	}
	else if (Now >= CenterDoneAt)
	{
		bCenterFloorDone = true;
	}
}


// Nobody is left fighting (2026-11-30, Zoe: "make sure that players who come later can still enter the boss fight"). It used
// to end the Center for good ("nothing left down the stairs but lava"); now the cavern is cleared and the lava drained, and the
// next crawler or rival down the stairs starts a fresh fight.
void ADCCArcadeClimb::CenterReset()
{
	for (const TWeakObjectPtr<ADCCEnemyCharacter_RedGolem>& W : CenterFoes)
	{
		if (ADCCEnemyCharacter_RedGolem* G = W.Get())
		{
			if (G->bBossGolem && G->IsAlive() && G->Stats && G->Stats->MaxHitPoints > 0)
			{
				CenterBossKept = FMath::Min(CenterBossKept, float(G->Stats->CurrentHitPoints) / G->Stats->MaxHitPoints);
			}
			G->Destroy();
		}
	}
	CenterFoes.Reset();
	CenterBroken.Reset();
	CenterRivals.Reset();
	CenterFighters.Reset();
	for (TActorIterator<ADCCAmethystGeode> It(GetWorld()); It; ++It)
	{
		It->Destroy();
	}
	bCenterEngaged = false;
	bCenterEverHad = false;
	CenterResult = 0;
	CenterWipeSince = -1.0;
	CenterPower = 0.0f;
	CenterSetPhase(0);
	CenterLavaClock = 0.0f;
	CenterLavaClockAt = ServerTime();
	CenterSetLavaRate(0.0f);
	bBossHalfSaid = false;
	bBossLowSaid = false;
	UE_LOG(LogTemp, Log, TEXT("[DCC Center] nobody left fighting: the cavern resets for the next one down"));
}

// A rival at the stair plate (2026-11-30, Zoe: "NPCs did not correctly path to the exit staircase, and none were able to make
// it to the boss fight"): down they go, into the fight, against the golems (rivals and monsters are always enemies).
bool ADCCArcadeClimb::RivalTakesStairs(ADCCEnemyCharacter* Body)
{
	if (!Body || !HasAuthority() || CenterResult != 0)
	{
		return false; // won: they wait by the hatch with everyone else
	}
	const bool bFresh = !bCenterEngaged;
	StartCenter();
	bCenterEverHad = true;
	const FVector C = GetActorLocation() + FVector(0.0f, 0.0f, CenterZ);
	Body->TeleportTo(C + FVector(FMath::FRandRange(-600.0f, 600.0f), -CenterHalf + 900.0f, 110.0f), FRotator(0, 90, 0), false, true);
	Body->ForgetFall(3.0);
	Body->bSiegeMarch = false; // their own fighting AI: the nearest golem
	Body->bSiegeFight = true;
	Body->AggroRadius = 6000.0f;
	Body->LeashRadius = 9000.0f;
	CenterRivals.Add(Body);
	if (bFresh)
	{
		CageHiss(TEXT("MC_BOSS_START"), true);
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Center] rival %s goes down"), *Body->DisplayName.ToString().Replace(TEXT("\n"), TEXT(" ")));
	return true;
}

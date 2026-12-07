#include "Arcade/DCCTraining.h"

#include "Arcade/DCCArcadeAudit.h"
#include "Arcade/DCCArcadeGames.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCSynthAudio.h"
#include "Progression/DCCAchievementComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCEnemyCharacter.h"
#include "Combat/DCCGameState.h"
#include "Components/TextRenderComponent.h"
#include "Engine/TextRenderActor.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Session/DCCProfile.h"
#include "Stats/DCCStatsComponent.h"
#include "UI/DCCEventLogTypes.h"

const FName ADCCTrainingGrounds::TrainingTag(TEXT("DCCTraining"));

ADCCTrainingIntern::ADCCTrainingIntern()
{
	// No purse: a pit you can farm for gold would be the only thing anyone did in the Safe Room.
	LootTable.Reset();
	Tags.Add(ADCCTrainingGrounds::TrainingTag);
	AggroRadius = 2600.0f;
	LeashRadius = 4000.0f;
	DisplayName = NSLOCTEXT("DCC", "TrainingInternName", "Sparring Intern");
}

namespace
{
	const FName Game(TEXT("Training"));

	/** A box on the floor plan, relative to the lobby's origin. */
	struct FRect
	{
		float X0, X1, Y0, Y1;
		bool Has(const FVector& L) const { return L.X >= X0 && L.X <= X1 && L.Y >= Y0 && L.Y <= Y1; }
		FVector Mid() const { return FVector((X0 + X1) * 0.5f, (Y0 + Y1) * 0.5f, 0.0f); }
		FVector Size() const { return FVector(X1 - X0, Y1 - Y0, 0.0f); }
	};

	// The hall: south of the Safe Room's south wall (whose south face is at y = -1740), 58 m by 80 m, 18 m to the ceiling.
	// Round two (2026-12-07) took the south wall from -7300 to -9700 for a longer run and two more stations.
	constexpr float HallX0 = -4900.0f, HallX1 = 900.0f, HallY0 = -9700.0f, HallY1 = -1740.0f, HallH = 1800.0f;
	constexpr FRect Hall{ HallX0, HallX1, HallY0, HallY1 };
	// North-west: the dummy line. North-east: the pit. South-west: the obstacle lane. South-east: the climbing wall.
	constexpr FRect DummyZone{ HallX0, -2500.0f, -3935.0f, HallY1 };
	constexpr FRect PitZone{ -1300.0f, 700.0f, -4300.0f, -2300.0f };
	constexpr FRect PitMat{ -1230.0f, -930.0f, -3450.0f, -3150.0f };
	constexpr FRect Lane{ HallX0, -2400.0f, HallY0, -3965.0f };
	constexpr FRect LaneStart{ -4540.0f, -4040.0f, -4650.0f, -4250.0f };
	constexpr FRect LaneFinish{ -3300.0f, -2800.0f, -4650.0f, -4250.0f };
	constexpr FRect Lava{ -4550.0f, -3250.0f, -9690.0f, -8610.0f };
	constexpr float LaneCheckpointY = -8700.0f;
	// The balance beam's lava, across the west leg.
	constexpr FRect BeamLava{ -4880.0f, -3700.0f, -8200.0f, -7600.0f };
	constexpr float BeamX = -4290.0f;
	constexpr FRect ClimbZone{ -1500.0f, HallX1, -7300.0f, -4500.0f };
	constexpr FRect ClimbMat{ -550.0f, -50.0f, -6700.0f, -6300.0f };
	constexpr FRect ClimbTop{ -1100.0f, 500.0f, -7300.0f, -6900.0f };
	constexpr float ClimbHeight = 1400.0f;
	const FVector BellSpot(-300.0f, -7240.0f, 1400.0f);
	// 4: the shuttle run, along the south wall.
	constexpr FRect ShuttleZone{ -2400.0f, HallX1, HallY0, -8500.0f };
	constexpr FRect ShuttleStart{ -2250.0f, -1950.0f, -9300.0f, -8900.0f };
	constexpr FRect ShuttleFar{ 450.0f, 750.0f, -9300.0f, -8900.0f };
	// 5: the long jump: a runway, the board (its far edge is the foul line), and the sand.
	constexpr FRect Runway{ -2350.0f, -500.0f, -8250.0f, -7750.0f };
	constexpr float FoulX = -500.0f;
	constexpr FRect Sand{ -500.0f, 820.0f, -8350.0f, -7650.0f };
	// The pit's difficulty meter, on the outside of its west wall south of the way in.
	const FVector MeterSpot(-1345.0f, -3850.0f, 0.0f);

	constexpr double RunLimit = 180.0;
	constexpr double DummySeconds = 20.0;
	// A share of the crawler's current level, so the four first finishes are about two levels at any level
	// (a flat 300 was nothing to a level-6 crawler, who needs 2,100 for the next one).
	constexpr float FirstLevelShare = 0.5f;
	constexpr float RepeatLevelShare = 0.05f;
	constexpr int32 OrientationGold = 100;

	struct FStation
	{
		const TCHAR* Title;
		const TCHAR* Stat;
		const TCHAR* Done;
		bool bHigher;
		int32 Unit; // 0 seconds, 1 damage, 2 metres
	};
	const FStation Stations[ADCCTrainingGrounds::StationCount] = {
		{ TEXT("OBSTACLE RUN"), TEXT("FastestRun"), TEXT("DoneRun"), false, 0 },
		{ TEXT("CLIMBING WALL"), TEXT("FastestClimb"), TEXT("DoneClimb"), false, 0 },
		{ TEXT("DUMMY LINE"), TEXT("BestDummy"), TEXT("DoneDummy"), true, 1 },
		{ TEXT("SPARRING PIT"), TEXT("FastestPit"), TEXT("DonePit"), false, 0 },
		{ TEXT("SHUTTLE RUN"), TEXT("FastestShuttle"), TEXT("DoneShuttle"), false, 0 },
		{ TEXT("LONG JUMP"), TEXT("BestJump"), TEXT("DoneJump"), true, 2 },
	};

	FString Score(int32 Station, float Value)
	{
		switch (Stations[Station].Unit)
		{
		case 1: return FString::Printf(TEXT("%d dmg"), FMath::RoundToInt(Value));
		case 2: return FString::Printf(TEXT("%.2f m"), Value);
		default: return FString::Printf(TEXT("%.1f s"), Value);
		}
	}

	/** A bell, made in code: a struck tone with inharmonic partials, ringing out over three seconds. */
	const TArray<int16>& BellPcm()
	{
		static TArray<int16> Pcm;
		if (Pcm.IsEmpty())
		{
			constexpr int32 Rate = 22050;
			const int32 N = Rate * 3;
			Pcm.SetNumUninitialized(N);
			const float Partials[][3] = { { 523.0f, 1.0f, 1.1f }, { 1046.0f, 0.5f, 1.6f }, { 1250.0f, 0.35f, 2.2f }, { 1572.0f, 0.3f, 2.8f }, { 2093.0f, 0.18f, 3.6f } };
			for (int32 i = 0; i < N; ++i)
			{
				const float T = float(i) / Rate;
				float V = 0.0f;
				for (const auto& P : Partials)
				{
					V += P[1] * FMath::Sin(2.0f * PI * P[0] * T) * FMath::Exp(-P[2] * T);
				}
				const float Attack = FMath::Min(1.0f, T * 400.0f);
				Pcm[i] = int16(FMath::Clamp(V * Attack * 0.33f, -1.0f, 1.0f) * 32000.0f);
			}
		}
		return Pcm;
	}

	FString NameOf(const ADCCCharacterBase* Who)
	{
		if (const APlayerState* PS = Who ? Who->GetPlayerState() : nullptr)
		{
			return PS->GetPlayerName();
		}
		return Who ? Who->GetName() : FString();
	}

	FVector LocalOf(const AActor* Actor, const FVector& Origin)
	{
		return Actor ? Actor->GetActorLocation() - Origin : FVector(BIG_NUMBER);
	}
}

ADCCTrainingGrounds::ADCCTrainingGrounds()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(false);
	SetNetUpdateFrequency(10.0f);
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	BoardColumns.Init(FString(), StationCount);
	LiveLines.Init(FString(), StationCount);
}

void ADCCTrainingGrounds::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCTrainingGrounds, BoardColumns);
	DOREPLIFETIME(ADCCTrainingGrounds, BoardFooter);
	DOREPLIFETIME(ADCCTrainingGrounds, LiveLines);
	DOREPLIFETIME(ADCCTrainingGrounds, PitLevel);
	DOREPLIFETIME(ADCCTrainingGrounds, BellRings);
}

const TCHAR* ADCCTrainingGrounds::PitLevelName(int32 Level)
{
	static const TCHAR* Names[] = { TEXT("EASY"), TEXT("NORMAL"), TEXT("HARD"), TEXT("BRUTAL"), TEXT("NIGHTMARE") };
	return Names[FMath::Clamp(Level, 1, int32(PitLevels)) - 1];
}

bool ADCCTrainingGrounds::NearBell(const ADCCCharacterBase* Who) const
{
	return Who && bBuilt && FVector::Dist(Who->GetActorLocation(), Origin + BellSpot + FVector(0, 0, 90.0f)) < 300.0f;
}

bool ADCCTrainingGrounds::NearPitMeter(const ADCCCharacterBase* Who) const
{
	return Who && bBuilt && FVector::Dist2D(Who->GetActorLocation(), Origin + MeterSpot + FVector(-150.0f, 0, 0)) < 260.0f
		&& FMath::Abs(Who->GetActorLocation().Z - Origin.Z) < 400.0f;
}

bool ADCCTrainingGrounds::CanUse(const ADCCCharacterBase* Who) const
{
	return NearBell(Who) || NearPitMeter(Who);
}

void ADCCTrainingGrounds::Use(ADCCCharacterBase* Who)
{
	if (!HasAuthority() || !Who)
	{
		return;
	}
	if (NearBell(Who))
	{
		RingBell(Who);
		return;
	}
	if (NearPitMeter(Who))
	{
		if (Runs.ContainsByPredicate([](const FRun& R) { return R.Station == 3; }))
		{
			Tell(Who, TEXT("SPARRING PIT: not mid-bout. Wait for it to end."));
			return;
		}
		PitLevel = PitLevel >= PitLevels ? 1 : PitLevel + 1;
		Tell(Who, FString::Printf(TEXT("SPARRING PIT: %s.%s"), PitLevelName(PitLevel),
			PitLevel < 2 ? TEXT(" (EASY bouts are not on the board.)") : TEXT("")));
	}
}

void ADCCTrainingGrounds::RingBell(ADCCCharacterBase* Who)
{
	++BellRings;
	if (GetNetMode() != NM_DedicatedServer)
	{
		OnRep_BellRings();
	}
	// Ringing it is how the climb ends.
	if (FRun* Run = FindRun(Who, 1))
	{
		if (Run->Start >= 0.0)
		{
			const float T = static_cast<float>(GetWorld()->GetTimeSeconds() - Run->Start);
			Finish(*Run, T);
			Runs.RemoveAll([Who](const FRun& R) { return R.Station == 1 && R.Who.Get() == Who; });
			return;
		}
	}
	Tell(Who, TEXT("DING."));
}

void ADCCTrainingGrounds::OnRep_BellRings()
{
	if (BellHeard != BellRings)
	{
		BellHeard = BellRings;
		PlayChime();
	}
}

void ADCCTrainingGrounds::PlayChime()
{
	if (!bBuilt)
	{
		return;
	}
	const FVector At = Origin + BellSpot + FVector(0, 0, 190.0f);
	DCCSynth::PlayPcm(GetWorld(), BellPcm(), 22050, &At, 0.9f, 1.0f, DCCSynth::Falloff(1500.0f, 9000.0f));
}

ADCCTrainingGrounds* ADCCTrainingGrounds::Get(const UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<ADCCTrainingGrounds> It(const_cast<UWorld*>(World)); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

bool ADCCTrainingGrounds::InHall(const FVector& LobbyOrigin, const FVector& World)
{
	const FVector L = World - LobbyOrigin;
	return Hall.Has(L) && L.Z > -300.0f && L.Z < HallH + 200.0f;
}

bool ADCCTrainingGrounds::IsCombatZone(const FVector& LobbyOrigin, const FVector& World)
{
	const FVector L = World - LobbyOrigin;
	return (DummyZone.Has(L) || PitZone.Has(L)) && L.Z > -300.0f && L.Z < HallH;
}

ADCCArcadeLobby* ADCCTrainingGrounds::FindLobby() const
{
	for (TActorIterator<ADCCArcadeLobby> It(GetWorld()); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

void ADCCTrainingGrounds::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ADCCCharacterBase::OnAnyDamageLanded.RemoveAll(this);
	// Only when the hall alone goes away; a level change takes the interns with it.
	if (HasAuthority() && EndPlayReason == EEndPlayReason::Destroyed)
	{
		for (FRun& Run : Runs)
		{
			if (Run.Station == 3)
			{
				EndSpar(Run);
			}
		}
	}
	Runs.Reset();
	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------------------------------------------------------------
// The hall
// ---------------------------------------------------------------------------------------------------------------------

void ADCCTrainingGrounds::BuildHall(ADCCArcadeLobby* Lobby)
{
	bBuilt = true;
	Origin = Lobby->GetActorLocation();
	ADCCArcadeArena* A = Lobby; // its building blocks: we are a friend of the arena, like the casino
	const FVector O = Origin;
	auto At = [&O](float X, float Y, float Z) { return O + FVector(X, Y, Z); };

	const FLinearColor WallTint(0.075f, 0.075f, 0.095f), Ink(0.05f, 0.04f, 0.07f);
	const FLinearColor Red(0.95f, 0.22f, 0.18f), Blue(0.3f, 0.6f, 1.0f), Green(0.35f, 1.0f, 0.5f), Orange(1.0f, 0.55f, 0.15f), Gold(1.0f, 0.78f, 0.3f);
	const TCHAR* WallMat = TEXT("/Game/Ice_Station/Materials/MI_concrete_block");
	const float MidX = (HallX0 + HallX1) * 0.5f;

	// The shell. It casts shadows, or the sun lights the room straight through the ceiling.
	const int32 ShellMark = A->LocalMark();
	A->Block(At(MidX, (HallY0 + -1700.0f) * 0.5f, -20.0f), FVector(HallX1 - HallX0, -1700.0f - HallY0, 40.0f), FLinearColor(0.05f, 0.05f, 0.06f));
	if (AActor* W = A->Block(At(HallX0 - 20.0f, (HallY0 - 40.0f + HallY1) * 0.5f, HallH * 0.5f), FVector(40.0f, HallY1 - HallY0 + 40.0f, HallH), WallTint)) { ADCCArcadeArena::PaintTiled(W, WallMat, 600.0f); }
	if (AActor* E = A->Block(At(HallX1 + 20.0f, (HallY0 - 40.0f + HallY1) * 0.5f, HallH * 0.5f), FVector(40.0f, HallY1 - HallY0 + 40.0f, HallH), WallTint)) { ADCCArcadeArena::PaintTiled(E, WallMat, 600.0f); }
	if (AActor* S = A->Block(At(MidX, HallY0 - 20.0f, HallH * 0.5f), FVector(HallX1 - HallX0, 40.0f, HallH), WallTint)) { ADCCArcadeArena::PaintTiled(S, WallMat, 600.0f); }
	// Above the Safe Room's 9 m wall, the hall's own north wall to the ceiling.
	if (AActor* N = A->Block(At(MidX, -1720.0f, 900.0f + (HallH - 900.0f) * 0.5f), FVector(HallX1 - HallX0 + 80.0f, 40.0f, HallH - 900.0f), WallTint)) { ADCCArcadeArena::PaintTiled(N, WallMat, 600.0f); }
	A->Block(At(MidX, (HallY0 - 40.0f + -1700.0f) * 0.5f, HallH + 20.0f), FVector(HallX1 - HallX0 + 80.0f, -1700.0f - HallY0 + 40.0f, 40.0f), FLinearColor(0.03f, 0.03f, 0.04f));
	A->CastShadowsSince(ShellMark);
	// Concrete tiles over the slab, so the floor does not read as one stretched texture.
	A->TiledBlock(At(MidX, (HallY0 + -1700.0f) * 0.5f, 1.0f), FVector(HallX1 - HallX0, -1700.0f - HallY0, 2.0f), FLinearColor::White,
		TEXT("/Game/Abandonned_Brutalist/Materials/MI_concrete_tile"), 600.0f, false);
	// Round two's colour (2026-12-07, Zoe: "more colour"): a neon band round the walls at head height and one near the top,
	// each wall its own colour, and every station's floor tinted to match its sign.
	{
		const FLinearColor Bands[] = { FLinearColor(1.0f, 0.2f, 0.6f), FLinearColor(0.2f, 0.85f, 1.0f), FLinearColor(1.0f, 0.75f, 0.15f), FLinearColor(0.4f, 1.0f, 0.45f) };
		for (const float Z : { 320.0f, 1500.0f })
		{
			A->Block(At(HallX0 + 4.0f, (HallY0 + HallY1) * 0.5f, Z), FVector(8.0f, HallY1 - HallY0, 30.0f), Bands[0] * 3.0f, 0.0f, false);
			A->Block(At(HallX1 - 4.0f, (HallY0 + HallY1) * 0.5f, Z), FVector(8.0f, HallY1 - HallY0, 30.0f), Bands[1] * 3.0f, 0.0f, false);
			A->Block(At(MidX, HallY0 + 4.0f, Z), FVector(HallX1 - HallX0, 8.0f, 30.0f), Bands[2] * 3.0f, 0.0f, false);
			A->Block(At(MidX, -1765.0f, Z + 600.0f), FVector(HallX1 - HallX0, 8.0f, 30.0f), Bands[3] * 3.0f, 0.0f, false);
		}
		for (int32 k = 0; k < 4; ++k)
		{
			A->Light(At(HallX0 + 300.0f, -3000.0f - k * 1800.0f, 420.0f), Bands[0], 2200.0f, 900.0f);
			A->Light(At(HallX1 - 300.0f, -3000.0f - k * 1800.0f, 420.0f), Bands[1], 2200.0f, 900.0f);
		}
		auto Floor = [&](const FRect& R, const FLinearColor& C)
		{
			A->Block(At(R.Mid().X, R.Mid().Y, 2.5f), FVector(R.Size().X, R.Size().Y, 1.0f), C, 0.0f, false);
		};
		Floor(FRect{ HallX0 + 20.0f, -2420.0f, -8600.0f, -3980.0f }, FLinearColor(0.05f, 0.09f, 0.2f));  // the obstacle lane, blue
		Floor(FRect{ -1480.0f, HallX1 - 20.0f, -7300.0f, -4520.0f }, FLinearColor(0.05f, 0.16f, 0.07f)); // the climbing corner, green
		Floor(ShuttleZone, FLinearColor(0.16f, 0.05f, 0.14f));                                           // the shuttle run, magenta
		Floor(FRect{ -2380.0f, HallX1 - 20.0f, -8480.0f, -7520.0f }, FLinearColor(0.17f, 0.11f, 0.03f)); // the long jump, amber
	}

	for (int32 IX = 0; IX < 3; ++IX)
	{
		for (int32 IY = 0; IY < 5; ++IY)
		{
			A->Light(At(-4000.0f + IX * 2000.0f, -2800.0f - IY * 1700.0f, 1600.0f), FLinearColor(0.85f, 0.85f, 1.0f), 14000.0f, 2800.0f);
		}
	}

	// Seen from the Safe Room: the name over the doorway.
	A->Sign(At(DoorX, -1690.0f, 650.0f), 90.0f, TEXT("TRAINING GROUNDS"), FColor(140, 255, 170), 34.0f);
	A->Light(At(DoorX, -1500.0f, 520.0f), Green, 3000.0f, 600.0f);

	// Inside, west of the door: what this place is.
	A->Sign(At(-3700.0f, -1765.0f, 700.0f), -90.0f, TEXT("TRAINING GROUNDS"), FColor(140, 255, 170), 64.0f);
	A->Sign(At(-3700.0f, -1765.0f, 545.0f), -90.0f,
		TEXT("Six stations. Finish each once for your orientation.\nTraining XP stops at level 8.\nNothing in here can hurt you, except the dummy line and the pit."),
		FColor(225, 230, 235), 22.0f);

	// A station's sign: title, how to play, and its live line (who is running, their clock).
	auto Panel = [&](float X, float Y, float Yaw, float Width, const TCHAR* Title, const TCHAR* How, const FLinearColor& Colour)
	{
		const FVector Face = FRotator(0.0f, Yaw, 0.0f).Vector();
		const FVector Mid = At(X, Y, 300.0f);
		const bool bAlongX = FMath::Abs(Face.Y) > 0.5f;
		A->Block(Mid - Face * 10.0f, bAlongX ? FVector(Width, 20.0f, 360.0f) : FVector(20.0f, Width, 360.0f), Ink * 1.6f);
		A->Block(Mid - Face * 4.0f + FVector(0, 0, 172.0f), bAlongX ? FVector(Width, 8.0f, 12.0f) : FVector(8.0f, Width, 12.0f), Colour, 0.0f, false);
		A->Sign(Mid + Face * 6.0f + FVector(0, 0, 115.0f), Yaw, Title, (Colour * 1.1f).ToFColor(true), 42.0f, false);
		A->Sign(Mid + Face * 6.0f + FVector(0, 0, 20.0f), Yaw, How, FColor(220, 222, 230), 19.0f, false);
		LiveTexts.Add(A->Sign(Mid + Face * 6.0f + FVector(0, 0, -105.0f), Yaw, TEXT(" "), FColor(255, 225, 150), 30.0f, false));
		A->Light(Mid + Face * 250.0f + FVector(0, 0, 200.0f), Colour, 2500.0f, 700.0f);
	};
	auto Mat = [&](const FRect& R, const FLinearColor& Colour)
	{
		A->Block(At(R.Mid().X, R.Mid().Y, 4.0f), FVector(R.Size().X, R.Size().Y, 2.0f), Colour, 0.0f, false);
	};

	// --- 0. OBSTACLE RUN: down the west leg, across the lava on stones, back up the east leg ------------------------------
	const FLinearColor Hazard(1.0f, 0.75f, 0.1f);
	A->Block(At(-3700.0f, -3950.0f, 50.0f), FVector(2400.0f, 30.0f, 100.0f), Ink * 2.0f);          // the rail between the dummies and the lane
	A->Block(At(-3650.0f, -6450.0f, 125.0f), FVector(100.0f, 4300.0f, 250.0f), WallTint * 1.4f);  // the divider between the legs
	A->Block(At(-2490.0f, -7150.0f, 60.0f), FVector(20.0f, 5100.0f, 120.0f), Ink * 2.0f);         // the rail along the aisle
	Mat(LaneStart, FLinearColor(0.15f, 0.7f, 0.25f));
	Mat(LaneFinish, Gold * 0.8f);
	for (const float Y : { -4900.0f, -5250.0f })
	{
		A->Block(At(-4290.0f, Y, 30.0f), FVector(1180.0f, 30.0f, 60.0f), Hazard); // hurdles
	}
	A->Block(At(-4490.0f, -5600.0f, 125.0f), FVector(780.0f, 40.0f, 250.0f), WallTint * 1.6f); // the zigzag
	A->Block(At(-4090.0f, -5950.0f, 125.0f), FVector(780.0f, 40.0f, 250.0f), WallTint * 1.6f);
	// Round two, the west leg's new half: a staircase up and a drop, the balance beam over lava, and a last hurdle.
	const FLinearColor StepCols[] = { FLinearColor(0.2f, 0.75f, 1.0f), FLinearColor(0.55f, 0.4f, 1.0f), FLinearColor(1.0f, 0.3f, 0.7f) };
	for (int32 k = 0; k < 3; ++k)
	{
		const float H = 50.0f * (k + 1);
		A->Block(At(-4290.0f, -6450.0f - k * 250.0f, H * 0.5f), FVector(1180.0f, 250.0f, H), StepCols[k]);
	}
	A->Block(At(BeamLava.Mid().X, BeamLava.Mid().Y, 4.0f), FVector(BeamLava.Size().X, BeamLava.Size().Y, 2.0f), FLinearColor(1.0f, 0.2f, 0.02f), 0.0f, false);
	A->Block(At(BeamX, BeamLava.Mid().Y, 20.0f), FVector(70.0f, BeamLava.Size().Y + 120.0f, 40.0f), FLinearColor(0.85f, 0.85f, 0.9f)); // the beam
	A->Light(At(BeamX, BeamLava.Mid().Y, 250.0f), FLinearColor(1.0f, 0.35f, 0.05f), 5000.0f, 1100.0f);
	A->Block(At(-4290.0f, -8450.0f, 30.0f), FVector(1180.0f, 30.0f, 60.0f), Hazard);
	// ...and the east leg's: two more vault walls and a pyramid to go over.
	for (const float Y : { -6600.0f, -7400.0f })
	{
		A->Block(At(-3050.0f, Y, 42.5f), FVector(1100.0f, 40.0f, 85.0f), Hazard * 0.8f);
	}
	for (int32 k = 0; k < 3; ++k)
	{
		const float H = k == 1 ? 110.0f : 55.0f;
		A->Block(At(-3050.0f, -7950.0f - k * 220.0f, H * 0.5f), FVector(1100.0f, 220.0f, H), k == 1 ? FLinearColor(1.0f, 0.45f, 0.1f) : FLinearColor(0.95f, 0.8f, 0.2f));
	}
	A->Block(At(Lava.Mid().X, Lava.Mid().Y, 4.0f), FVector(Lava.Size().X, Lava.Size().Y, 2.0f), FLinearColor(1.0f, 0.2f, 0.02f), 0.0f, false);
	for (const float X : { -4300.0f, -3900.0f, -3500.0f })
	{
		A->Block(At(X, Lava.Mid().Y, 30.0f), FVector(250.0f, Lava.Size().Y - 40.0f, 60.0f), FLinearColor(0.35f, 0.33f, 0.32f)); // stepping stones
	}
	A->Light(At(Lava.Mid().X, Lava.Mid().Y, 250.0f), FLinearColor(1.0f, 0.35f, 0.05f), 6000.0f, 1300.0f);
	for (const float Y : { -5800.0f, -5200.0f })
	{
		A->Block(At(-3050.0f, Y, 42.5f), FVector(1100.0f, 40.0f, 85.0f), Hazard * 0.8f); // vault walls
	}
	A->Sign(At(-4290.0f, -3990.0f, 175.0f), -90.0f, TEXT("START"), FColor(140, 255, 160), 30.0f);
	A->Sign(At(-3050.0f, -3990.0f, 175.0f), -90.0f, TEXT("FINISH"), FColor(255, 214, 120), 30.0f);
	Panel(-3650.0f, -3975.0f, -90.0f, 900.0f, TEXT("OBSTACLE RUN"),
		TEXT("Stand on START, then go. Down the lane, up the stairs,\nalong the beam, over the lava on the stones,\nback up the other side, and onto FINISH. Fastest time."), Blue);

	// --- 1. CLIMBING WALL: 14 m to the bell ---------------------------------------------------------------------------------
	if (AActor* Wall = A->Block(At(ClimbTop.Mid().X, (ClimbTop.Y0 + ClimbTop.Y1) * 0.5f + 10.0f, ClimbHeight * 0.5f),
		FVector(ClimbTop.Size().X, ClimbTop.Size().Y - 20.0f, ClimbHeight), FLinearColor(0.2f, 0.18f, 0.16f)))
	{
		ADCCArcadeArena::PaintTiled(Wall, TEXT("/Game/Ice_Station/Materials/MI_concrete_block1"), 400.0f);
	}
	// Coloured holds on the face, for looks (any wall climbs).
	for (int32 k = 0; k < 42; ++k)
	{
		const float HX = ClimbTop.X0 + 120.0f + FMath::Fmod(k * 389.0f, ClimbTop.Size().X - 240.0f);
		const float HZ = 120.0f + FMath::Fmod(k * 157.0f, ClimbHeight - 200.0f);
		const FLinearColor C = k % 3 == 0 ? Green : k % 3 == 1 ? Orange : Blue;
		A->Shape(TEXT("Sphere"), At(HX, ClimbTop.Y1 + 6.0f, HZ), FVector(26.0f, 18.0f, 22.0f), C, FRotator::ZeroRotator, false);
	}
	// The bell, on a post at the back of the top, out of the way of whoever hauls over the lip; its sign on the wall above.
	A->Block(At(ClimbTop.Mid().X, -7240.0f, ClimbHeight + 110.0f), FVector(16.0f, 16.0f, 220.0f), FLinearColor(0.2f, 0.2f, 0.22f));
	A->Shape(TEXT("Cone"), At(ClimbTop.Mid().X, -7240.0f, ClimbHeight + 190.0f), FVector(70.0f, 70.0f, 70.0f), Gold, FRotator::ZeroRotator, false);
	A->Light(At(ClimbTop.Mid().X, -7000.0f, ClimbHeight + 250.0f), Gold, 5000.0f, 900.0f);
	// The wall stands free since round two, so the sign has its own board along the back of the top.
	A->Block(At(ClimbTop.Mid().X, ClimbTop.Y0 + 10.0f, ClimbHeight + 330.0f), FVector(ClimbTop.Size().X, 20.0f, 200.0f), Ink * 1.6f);
	A->Sign(At(ClimbTop.Mid().X, ClimbTop.Y0 + 24.0f, ClimbHeight + 330.0f), 90.0f, TEXT("RING THE BELL  [E]"), FColor(255, 214, 120), 40.0f, false);
	Mat(ClimbMat, FLinearColor(0.15f, 0.7f, 0.25f));
	Panel(885.0f, -5800.0f, 180.0f, 900.0f, TEXT("CLIMBING WALL"),
		TEXT("Stand on the green mat: Climbing goes on your belt.\nStep off, hold left mouse and walk into the wall.\nTop out and ring the bell (E). A fall in here does not hurt."), Green);

	// --- 2. DUMMY LINE ---------------------------------------------------------------------------------------------------------
	Mat(DummyZone, FLinearColor(0.28f, 0.05f, 0.05f));
	Panel(-3700.0f, -3925.0f, 90.0f, 900.0f, TEXT("DUMMY LINE"),
		TEXT("Hit any dummy to start your 20 seconds.\nFists, weapons, spells and throws all count. Most damage wins."), Red);

	// --- 3. SPARRING PIT ---------------------------------------------------------------------------------------------------------
	const FLinearColor PitWall(0.32f, 0.22f, 0.14f);
	A->Block(At(PitZone.Mid().X, PitZone.Y1, 60.0f), FVector(PitZone.Size().X + 30.0f, 30.0f, 120.0f), PitWall);
	A->Block(At(PitZone.Mid().X, PitZone.Y0, 60.0f), FVector(PitZone.Size().X + 30.0f, 30.0f, 120.0f), PitWall);
	A->Block(At(PitZone.X1, PitZone.Mid().Y, 60.0f), FVector(30.0f, PitZone.Size().Y - 30.0f, 120.0f), PitWall);
	// The west wall has the way in, facing the aisle.
	A->Block(At(PitZone.X0, (PitZone.Y0 + 15.0f + PitMat.Y0) * 0.5f, 60.0f), FVector(30.0f, PitMat.Y0 - PitZone.Y0 - 15.0f, 120.0f), PitWall);
	A->Block(At(PitZone.X0, (PitMat.Y1 + PitZone.Y1 - 15.0f) * 0.5f, 60.0f), FVector(30.0f, PitZone.Y1 - 15.0f - PitMat.Y1, 120.0f), PitWall);
	A->Block(At(PitZone.Mid().X, PitZone.Mid().Y, 3.0f), FVector(PitZone.Size().X - 30.0f, PitZone.Size().Y - 30.0f, 2.0f), FLinearColor(0.42f, 0.34f, 0.22f), 0.0f, false);
	Mat(PitMat, Orange * 0.8f);
	Panel(-1345.0f, -2750.0f, 180.0f, 700.0f, TEXT("SPARRING PIT"),
		TEXT("Stand on the orange mat inside for a second.\nThree waves of interns. Fastest clear.\nYou cannot go down: at 1 HP the run ends."), Orange);
	// The difficulty meter (#14): five bars, lit up to the level; E in front of it turns it up (and round to EASY).
	{
		const FVector M = At(MeterSpot.X, MeterSpot.Y, 0.0f);
		A->Block(M + FVector(10.0f, 0, 260.0f), FVector(20.0f, 520.0f, 420.0f), Ink * 1.6f);
		A->Sign(M + FVector(-6.0f, 0, 430.0f), 180.0f, TEXT("PIT DIFFICULTY  [E]"), FColor(255, 190, 120), 26.0f, false);
		const FLinearColor Steps[] = { FLinearColor(0.3f, 1.0f, 0.4f), FLinearColor(0.7f, 1.0f, 0.3f), FLinearColor(1.0f, 0.85f, 0.2f), FLinearColor(1.0f, 0.45f, 0.1f), FLinearColor(1.0f, 0.1f, 0.15f) };
		for (int32 k = 0; k < PitLevels; ++k)
		{
			// Facing west, +Y is on the reader's right: EASY on the left (-Y), NIGHTMARE on the right.
			const FVector Bar = M + FVector(-4.0f, -180.0f + k * 90.0f, 150.0f + k * 25.0f);
			const FVector Size(8.0f, 60.0f, 60.0f + k * 50.0f);
			A->Block(Bar, Size, FLinearColor(0.04f, 0.04f, 0.05f), 0.0f, false);
			MeterLit.Add(A->Block(Bar + FVector(-3.0f, 0, 0), Size, Steps[k] * 2.0f, 0.0f, false));
		}
		MeterText = A->Sign(M + FVector(-6.0f, 0, 70.0f), 180.0f, TEXT(" "), FColor(255, 235, 200), 30.0f, false);
		A->Light(M + FVector(-200.0f, 0, 300.0f), FLinearColor(1.0f, 0.6f, 0.3f), 1800.0f, 600.0f);
	}

	// --- 4. SHUTTLE RUN: to the far mat and back ---------------------------------------------------------------------------
	Mat(ShuttleStart, FLinearColor(0.15f, 0.7f, 0.25f));
	Mat(ShuttleFar, FLinearColor(1.0f, 0.3f, 0.75f));
	for (int32 k = 1; k < 6; ++k)
	{
		// A white line every 5 m.
		A->Block(At(ShuttleStart.X1 + k * 400.0f, ShuttleStart.Mid().Y, 4.0f), FVector(12.0f, 400.0f, 1.0f), FLinearColor(0.9f, 0.9f, 0.95f), 0.0f, false);
	}
	Panel(-750.0f, HallY0 + 15.0f, 90.0f, 900.0f, TEXT("SHUTTLE RUN"),
		TEXT("Stand on the green mat, then go: touch the pink mat\nat the far end and come back. Sprint (Shift), but your\nstamina has to last both ways. Fastest time."), FLinearColor(1.0f, 0.3f, 0.75f));

	// --- 5. LONG JUMP: down the runway, off the board, into the sand ---------------------------------------------------------
	A->Block(At(Runway.Mid().X, Runway.Mid().Y, 3.5f), FVector(Runway.Size().X, Runway.Size().Y, 3.0f), FLinearColor(0.55f, 0.12f, 0.08f), 0.0f, false);
	A->Block(At(FoulX - 60.0f, Runway.Mid().Y, 4.5f), FVector(120.0f, Runway.Size().Y, 3.0f), FLinearColor(0.95f, 0.95f, 0.95f), 0.0f, false); // the board
	A->Block(At(Sand.Mid().X, Sand.Mid().Y, 4.0f), FVector(Sand.Size().X, Sand.Size().Y, 3.0f), FLinearColor(0.85f, 0.7f, 0.42f), 0.0f, false);
	for (int32 m = 2; m <= 12; m += 2)
	{
		A->Block(At(FoulX + m * 100.0f, Sand.Y1 + 25.0f, 6.0f), FVector(8.0f, 50.0f, 6.0f), FLinearColor(1, 1, 1), 0.0f, false);
		A->Sign(At(FoulX + m * 100.0f, Sand.Y1 + 70.0f, 30.0f), -90.0f, FString::Printf(TEXT("%d m"), m), FColor(255, 235, 200), 20.0f, false);
	}
	Panel(HallX1 - 15.0f, -8000.0f, 180.0f, 900.0f, TEXT("LONG JUMP"),
		TEXT("Run up the red runway and jump off the white board.\nOver the board's far edge is a foul. Where you land\nin the sand is your jump. Longest wins."), FLinearColor(1.0f, 0.7f, 0.2f));

	// --- The board, on the north wall over the pit -------------------------------------------------------------------------
	const float BoardX = -500.0f;
	A->Block(At(BoardX, -1755.0f, 780.0f), FVector(2700.0f, 30.0f, 760.0f), Ink * 1.4f);
	A->Block(At(BoardX, -1772.0f, 1150.0f), FVector(2700.0f, 6.0f, 14.0f), Gold, 0.0f, false);
	A->Sign(At(BoardX, -1775.0f, 1085.0f), -90.0f, TEXT("HIGH SCORES"), FColor(255, 214, 120), 58.0f, false);
	for (int32 i = 0; i < StationCount; ++i)
	{
		// Facing south, +X is on the reader's left: the first station sits furthest east.
		const float X = BoardX + 1100.0f - i * 440.0f;
		A->Sign(At(X, -1775.0f, 985.0f), -90.0f, Stations[i].Title, FColor(160, 230, 255), 26.0f, false);
		BoardTexts.Add(A->Sign(At(X, -1775.0f, 860.0f), -90.0f, TEXT(" "), FColor(235, 235, 240), 21.0f, false));
	}
	FooterText = A->Sign(At(BoardX, -1775.0f, 470.0f), -90.0f, TEXT(" "), FColor(140, 255, 170), 22.0f, false);
	A->Light(At(BoardX, -2300.0f, 900.0f), Gold, 7000.0f, 1500.0f);

	BoardShown.Init(FString(), StationCount);
	LiveShown.Init(FString(), StationCount);
	UE_LOG(LogTemp, Log, TEXT("[DCC Training] hall built at %s"), *Origin.ToCompactString());
}

// ---------------------------------------------------------------------------------------------------------------------
// Ticking
// ---------------------------------------------------------------------------------------------------------------------

void ADCCTrainingGrounds::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	if (!bBuilt)
	{
		ADCCArcadeLobby* Lobby = FindLobby();
		if (!Lobby || !Lobby->HasActorBegunPlay())
		{
			return;
		}
		BuildHall(Lobby);
	}
	if (HasAuthority())
	{
		if (!bServerReady)
		{
			bServerReady = true;
			SpawnDummies();
			ADCCCharacterBase::OnAnyDamageLanded.AddUObject(this, &ADCCTrainingGrounds::OnDamageLanded);
			RefreshBoard();
		}
		const double Now = World->GetTimeSeconds();
		TickLongJump();
		if (Now >= NextServerTick)
		{
			NextServerTick = Now + 0.1;
			ServerTickRuns();
		}
		if (Now >= NextBoardAt)
		{
			RefreshBoard();
		}
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		ClientTickSigns();
	}
}

void ADCCTrainingGrounds::ClientTickSigns()
{
	auto Show = [](TWeakObjectPtr<ATextRenderActor>& Text, FString& Shown, const FString& Want)
	{
		const FString Line = Want.IsEmpty() ? FString(TEXT(" ")) : Want;
		if (Shown != Line && Text.IsValid())
		{
			Shown = Line;
			Text->GetTextRender()->SetText(FText::FromString(Line));
		}
	};
	for (int32 i = 0; i < BoardTexts.Num() && i < BoardColumns.Num() && i < BoardShown.Num(); ++i)
	{
		Show(BoardTexts[i], BoardShown[i], BoardColumns[i]);
	}
	Show(FooterText, FooterShown, BoardFooter);
	if (MeterShown != PitLevel && MeterText.IsValid())
	{
		MeterShown = PitLevel;
		for (int32 k = 0; k < MeterLit.Num(); ++k)
		{
			if (AActor* Bar = MeterLit[k].Get())
			{
				Bar->SetActorHiddenInGame(k >= PitLevel);
			}
		}
		MeterText->GetTextRender()->SetText(FText::FromString(PitLevelName(PitLevel)));
	}
	for (int32 i = 0; i < LiveTexts.Num() && i < LiveLines.Num() && i < LiveShown.Num(); ++i)
	{
		Show(LiveTexts[i], LiveShown[i], LiveLines[i]);
	}

	// Stepping onto the climbing wall's mat puts Climbing in your hands (the selection is local, like pressing its belt slot).
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	ADCCCharacterBase* Me = PC && PC->IsLocalController() ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
	const FVector L = LocalOf(Me, Origin);
	const bool bOnMat = Me && ClimbMat.Has(L) && L.Z < 300.0f;
	if (bOnMat && !bWasOnClimbMat && !Me->IsClimbingEquipped())
	{
		Me->SelectSkill(TEXT("Climbing"));
		bGaveClimbing = true;
	}
	bWasOnClimbMat = bOnMat;
	// ...and leaving the climbing corner takes back what the mat handed you, so it does not
	// follow you into the pit or the Safe Room. Climbing you picked yourself is left alone.
	if (bGaveClimbing && Me && !Me->IsClimbing() && !ClimbZone.Has(L))
	{
		if (Me->IsClimbingEquipped())
		{
			Me->SelectSkill(NAME_None);
		}
		bGaveClimbing = false;
	}
}

void ADCCTrainingGrounds::SpawnDummies()
{
	UWorld* World = GetWorld();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (const float X : { -4400.0f, -3700.0f, -3000.0f })
	{
		// Facing north, toward whoever walks up to them.
		ADCCAuditConstruct* Dummy = World->SpawnActor<ADCCAuditConstruct>(ADCCAuditConstruct::StaticClass(), Origin + FVector(X, -3300.0f, 110.0f), FRotator(0.0f, 90.0f, 0.0f), Params);
		if (Dummy)
		{
			Dummy->DisplayName = NSLOCTEXT("DCC", "TrainingDummyName", "Training Dummy");
			Dummy->Tags.Add(TrainingTag);
			Dummies.Add(Dummy);
		}
	}
	KeepDummiesStanding();
}

void ADCCTrainingGrounds::KeepDummiesStanding()
{
	constexpr int32 Plenty = 1000000;
	for (ADCCEnemyCharacter* Dummy : Dummies)
	{
		UDCCStatsComponent* Stats = Dummy ? Dummy->Stats : nullptr;
		if (!Stats)
		{
			continue;
		}
		if (Stats->MaxHitPoints != Plenty)
		{
			Stats->MaxHitPoints = Plenty;
		}
		if (Stats->CurrentHitPoints < Plenty / 2)
		{
			Stats->CurrentHitPoints = Plenty;
		}
		// A dummy never goes down, however big the hit.
		Stats->HitPointFloor = Plenty / 4;
	}
}

ADCCTrainingGrounds::FRun* ADCCTrainingGrounds::FindRun(const ADCCCharacterBase* Who, int32 Station)
{
	for (FRun& Run : Runs)
	{
		if (Run.Station == Station && Run.Who.Get() == Who)
		{
			return &Run;
		}
	}
	return nullptr;
}

void ADCCTrainingGrounds::Tell(ADCCCharacterBase* Who, const FString& Message) const
{
	if (Who && Who->Wallet)
	{
		Who->Wallet->Tell(Message);
	}
}

void ADCCTrainingGrounds::OnDamageLanded(ADCCCharacterBase* Dealer, ADCCCharacterBase* Target, int32 Amount)
{
	if (!Dealer || !Target || Amount <= 0 || !Dealer->IsPlayerControlled() || !Dummies.Contains(Cast<ADCCEnemyCharacter>(Target)))
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	FRun* Run = FindRun(Dealer, 2);
	if (!Run)
	{
		if (Now < DummyRestUntil.FindRef(Dealer))
		{
			return;
		}
		Run = &Runs.AddDefaulted_GetRef();
		Run->Who = Dealer;
		Run->Name = NameOf(Dealer);
		Run->Station = 2;
		Run->Start = Now;
		Tell(Dealer, TEXT("DUMMY LINE: 20 seconds. Everything you land counts."));
	}
	Run->Score += Amount;
}

void ADCCTrainingGrounds::SpawnWave(FRun& Run)
{
	static const FVector Spots[] = {
		FVector(450.0f, -2700.0f, 110.0f), FVector(450.0f, -3300.0f, 110.0f), FVector(450.0f, -3900.0f, 110.0f),
		FVector(150.0f, -2900.0f, 110.0f), FVector(150.0f, -3700.0f, 110.0f),
	};
	static const int32 Counts[] = { 2, 3, 4 };
	// The meter (#14): one intern fewer or more per wave for each step from NORMAL, and two levels tougher each.
	const int32 Step = int32(PitLevel) - 2;
	const int32 Count = FMath::Clamp(Counts[FMath::Clamp(Run.Wave, 0, 2)] + Step, 1, 7);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	for (int32 k = 0; k < Count; ++k)
	{
		ADCCTrainingIntern* Foe = GetWorld()->SpawnActor<ADCCTrainingIntern>(ADCCTrainingIntern::StaticClass(), Origin + Spots[k % UE_ARRAY_COUNT(Spots)],
			FRotator(0.0f, 180.0f, 0.0f), Params);
		if (Foe)
		{
			if (!Foe->GetController())
			{
				Foe->SpawnDefaultController();
			}
			if (Foe->Stats && Step != 0)
			{
				Foe->Stats->Level = FMath::Max(1, Foe->Stats->Level + Step * 2);
				Foe->Stats->bCrawlerToughness = PitLevel >= 4;
				Foe->Stats->RefreshDerivedStats(true);
			}
			Run.Foes.Add(Foe);
		}
	}
	Tell(Run.Who.Get(), FString::Printf(TEXT("SPARRING PIT (%s): wave %d of 3."), PitLevelName(PitLevel), Run.Wave + 1));
}

void ADCCTrainingGrounds::EndSpar(FRun& Run)
{
	for (TWeakObjectPtr<ADCCEnemyCharacter>& Foe : Run.Foes)
	{
		if (Foe.IsValid())
		{
			Foe->Destroy();
		}
	}
	Run.Foes.Reset();
	if (ADCCCharacterBase* Who = Run.Who.Get())
	{
		if (Who->IsDowned())
		{
			Who->ReviveQuietly(1.0f);
		}
		if (Who->Stats)
		{
			Who->Stats->HitPointFloor = 0;
			Who->Stats->Heal(Who->Stats->MaxHitPoints); // training is free
		}
	}
}

void ADCCTrainingGrounds::Cancel(FRun& Run, const FString& Why)
{
	if (Run.Station == 3)
	{
		EndSpar(Run);
	}
	if (!Why.IsEmpty())
	{
		Tell(Run.Who.Get(), FString::Printf(TEXT("%s: %s"), Stations[Run.Station].Title, *Why));
	}
}

void ADCCTrainingGrounds::ServerTickRuns()
{
	UWorld* World = GetWorld();
	const double Now = World->GetTimeSeconds();
	KeepDummiesStanding();

	TArray<ADCCCharacterBase*> Crawlers;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		if (Crawler && (Crawler->IsAlive() || Crawler->IsDowned())) // downed: the pit's run ends with a word, not silently
		{
			Crawlers.Add(Crawler);
		}
	}
	for (int32 i = Runs.Num() - 1; i >= 0; --i)
	{
		if (!Runs[i].Who.IsValid() || !Crawlers.Contains(Runs[i].Who.Get()))
		{
			if (Runs[i].Station == 3)
			{
				EndSpar(Runs[i]);
			}
			Runs.RemoveAt(i);
		}
	}

	// The two mat stations: standing on the mat arms the run, stepping off starts the clock, coming back starts over.
	for (ADCCCharacterBase* Crawler : Crawlers)
	{
		const FVector L = LocalOf(Crawler, Origin);
		auto MatStation = [&](int32 Station, const FRect& StartMat, const TCHAR* Ready)
		{
			FRun* Run = FindRun(Crawler, Station);
			if (StartMat.Has(L) && L.Z < 300.0f)
			{
				if (!Run)
				{
					FRun& New = Runs.AddDefaulted_GetRef();
					New.Who = Crawler;
					New.Name = NameOf(Crawler);
					New.Station = Station;
					Tell(Crawler, Ready);
				}
				else if (Run->Start >= 0.0 && !(Station == 4 && Run->bCheckpoint)) // the shuttle finishes on its start mat
				{
					Run->Start = -1.0;
					Run->bCheckpoint = false;
				}
			}
			else if (Run && Run->Start < 0.0)
			{
				Run->Start = Now;
			}
		};
		MatStation(0, LaneStart, TEXT("OBSTACLE RUN: the clock starts when you step off the mat."));
		MatStation(1, ClimbMat, TEXT("CLIMBING WALL: Climbing is in your hands. The clock starts when you step off the mat."));
		MatStation(4, ShuttleStart, TEXT("SHUTTLE RUN: the clock starts when you step off the mat. Touch the pink mat and come back."));

		// The pit: a second on its mat, if nobody else is in a bout.
		const bool bOnPitMat = PitMat.Has(L) && L.Z < 300.0f;
		if (!bOnPitMat)
		{
			PitMatTime.Remove(Crawler);
			continue;
		}
		float& Stood = PitMatTime.FindOrAdd(Crawler);
		Stood += 0.1f;
		if (Stood < 1.0f || FindRun(Crawler, 3))
		{
			continue;
		}
		const FRun* Busy = Runs.FindByPredicate([](const FRun& R) { return R.Station == 3; });
		if (Busy)
		{
			if (Now - ToldBusyAt.FindRef(Crawler) > 8.0)
			{
				ToldBusyAt.Add(Crawler, Now);
				Tell(Crawler, FString::Printf(TEXT("SPARRING PIT: %s is in a bout. Wait for them to finish."), *Busy->Name));
			}
			continue;
		}
		Stood = -1000.0f; // one bout per stand: step off the mat to go again
		FRun& New = Runs.AddDefaulted_GetRef();
		New.Who = Crawler;
		New.Name = NameOf(Crawler);
		New.Station = 3;
		New.Start = Now;
		if (Crawler->Stats)
		{
			Crawler->Stats->HitPointFloor = 1;
		}
		SpawnWave(New);
	}

	// Each run, in turn.
	for (int32 i = Runs.Num() - 1; i >= 0; --i)
	{
		FRun& Run = Runs[i];
		ADCCCharacterBase* Who = Run.Who.Get();
		const FVector L = LocalOf(Who, Origin);
		const double T = Run.Start >= 0.0 ? Now - Run.Start : 0.0;
		bool bDone = false;
		switch (Run.Station)
		{
		case 0:
			if (!Lane.Has(L))
			{
				Cancel(Run, Run.Start >= 0.0 ? TEXT("you left the lane. Stand on START to go again.") : TEXT(""));
				bDone = true;
			}
			else if (Run.Start >= 0.0 && T > RunLimit)
			{
				Cancel(Run, TEXT("out of time. Stand on START to go again."));
				bDone = true;
			}
			else if (Run.Start >= 0.0)
			{
				const UCharacterMovementComponent* Move = Who->GetCharacterMovement();
				if (Lava.Has(L) && L.Z < 130.0f && !(Move && Move->IsFalling()))
				{
					Who->TeleportTo(Origin + FVector(-4720.0f, Lava.Mid().Y, 110.0f), FRotator(0.0f, 0.0f, 0.0f));
					Tell(Who, TEXT("The floor is lava. Back to the edge."));
				}
				else if (BeamLava.Has(L) && L.Z < 70.0f && !(Move && Move->IsFalling()))
				{
					Who->TeleportTo(Origin + FVector(BeamX, BeamLava.Y1 + 120.0f, 110.0f), FRotator(0.0f, -90.0f, 0.0f));
					Tell(Who, TEXT("Off the beam is lava. Back to the start of it."));
				}
				if (L.Y < LaneCheckpointY)
				{
					Run.bCheckpoint = true;
				}
				if (Run.bCheckpoint && LaneFinish.Has(L))
				{
					Finish(Run, static_cast<float>(T));
					bDone = true;
				}
			}
			break;
		case 1:
			if (!ClimbZone.Has(L))
			{
				Cancel(Run, Run.Start >= 0.0 ? TEXT("you left the wall. Stand on the green mat to go again.") : TEXT(""));
				bDone = true;
			}
			else if (Run.Start >= 0.0 && T > RunLimit)
			{
				Cancel(Run, TEXT("out of time. Stand on the green mat to go again."));
				bDone = true;
			}
			else if (Run.Start >= 0.0 && ClimbTop.Has(L) && L.Z >= ClimbHeight + 40.0f && !Run.bCheckpoint)
			{
				Run.bCheckpoint = true; // told once; ringing the bell (Use) finishes it
				Tell(Who, TEXT("CLIMBING WALL: you are up. Ring the bell: walk to it and press E."));
			}
			break;
		case 4:
			if (!ShuttleZone.Has(L))
			{
				Cancel(Run, Run.Start >= 0.0 ? TEXT("you left the track. Stand on the green mat to go again.") : TEXT(""));
				bDone = true;
			}
			else if (Run.Start >= 0.0 && T > RunLimit)
			{
				Cancel(Run, TEXT("out of time. Stand on the green mat to go again."));
				bDone = true;
			}
			else if (Run.Start >= 0.0 && !Run.bCheckpoint && ShuttleFar.Has(L))
			{
				Run.bCheckpoint = true;
				Tell(Who, TEXT("SHUTTLE RUN: touched. Now back!"));
			}
			else if (Run.Start >= 0.0 && Run.bCheckpoint && ShuttleStart.Has(L))
			{
				Finish(Run, static_cast<float>(T));
				bDone = true;
			}
			break;
		case 2:
			if (T >= DummySeconds)
			{
				Finish(Run, static_cast<float>(Run.Score));
				DummyRestUntil.Add(Run.Who, Now + 3.0);
				bDone = true;
			}
			break;
		case 3:
		{
			Run.Foes.RemoveAll([](const TWeakObjectPtr<ADCCEnemyCharacter>& Foe) { return !Foe.IsValid() || !Foe->IsAlive(); });
			for (TWeakObjectPtr<ADCCEnemyCharacter>& Foe : Run.Foes)
			{
				// Nobody leaves the pit: an intern that wanders out is put back.
				const FVector FL = LocalOf(Foe.Get(), Origin);
				if (!PitZone.Has(FL))
				{
					Foe->TeleportTo(Origin + FVector(450.0f, -3300.0f, 110.0f), FRotator(0.0f, 180.0f, 0.0f));
				}
			}
			for (ADCCCharacterBase* Other : Crawlers)
			{
				if (Other != Who && PitZone.Has(LocalOf(Other, Origin)))
				{
					Run.bAssisted = true;
				}
			}
			if (!PitZone.Has(L))
			{
				Cancel(Run, TEXT("you left the pit. The interns go home."));
				bDone = true;
			}
			else if (Who->IsDowned() || (Who->Stats && Who->Stats->CurrentHitPoints <= 1))
			{
				Cancel(Run, TEXT("you would have gone down. In the dungeon a friend picks you up; here we patch you up. Try again."));
				bDone = true;
			}
			else if (T > RunLimit)
			{
				Cancel(Run, TEXT("out of time."));
				bDone = true;
			}
			else if (Run.Foes.IsEmpty())
			{
				if (++Run.Wave >= 3)
				{
					EndSpar(Run);
					Finish(Run, static_cast<float>(T));
					bDone = true;
				}
				else
				{
					SpawnWave(Run);
				}
			}
			break;
		}
		default:
			bDone = true;
			break;
		}
		if (bDone)
		{
			Runs.RemoveAt(i);
		}
	}

	// The live lines over each station.
	TArray<FString> Live;
	Live.Init(FString(), StationCount);
	for (const FRun& Run : Runs)
	{
		const double T = Run.Start >= 0.0 ? Now - Run.Start : 0.0;
		FString Piece;
		switch (Run.Station)
		{
		case 2: Piece = FString::Printf(TEXT("%s  %d dmg  (%.0f s left)"), *Run.Name, Run.Score, FMath::Max(0.0, DummySeconds - T)); break;
		case 3: Piece = FString::Printf(TEXT("%s  wave %d of 3  %s  %.1f s"), *Run.Name, FMath::Min(Run.Wave + 1, 3), PitLevelName(PitLevel), T); break;
		default: Piece = Run.Start < 0.0 ? FString::Printf(TEXT("%s  ready"), *Run.Name) : FString::Printf(TEXT("%s  %.1f s"), *Run.Name, T); break;
		}
		FString& Line = Live[Run.Station];
		Line += Line.IsEmpty() ? Piece : TEXT("     ") + Piece;
	}
	if (Live != LiveLines)
	{
		LiveLines = Live;
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Scores
// ---------------------------------------------------------------------------------------------------------------------

// Every frame on the server (a sprinting jumper covers most of a metre in one of the runs' 0.1 s ticks).
void ADCCTrainingGrounds::TickLongJump()
{
	UWorld* World = GetWorld();
	const double Now = World->GetTimeSeconds();
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		if (!Crawler || !Crawler->IsAlive())
		{
			continue;
		}
		const FVector L = LocalOf(Crawler, Origin);
		const bool bNear = L.X > Runway.X0 - 200.0f && L.X < Sand.X1 + 300.0f && L.Y > Sand.Y0 - 200.0f && L.Y < Sand.Y1 + 200.0f && L.Z < 600.0f;
		if (!bNear)
		{
			Jumps.Remove(Crawler);
			continue;
		}
		FJump& J = Jumps.FindOrAdd(Crawler);
		const UCharacterMovementComponent* Move = Crawler->GetCharacterMovement();
		const bool bFalling = Move && Move->IsFalling();
		if (!bFalling)
		{
			if (J.bAirborne)
			{
				J.bAirborne = false;
				if (Sand.Has(L))
				{
					const float Metres = FMath::Max(0.0f, L.X - FoulX) / 100.0f;
					FRun Jump;
					Jump.Who = Crawler;
					Jump.Name = NameOf(Crawler);
					Jump.Station = 5;
					Finish(Jump, Metres);
				}
				else
				{
					Tell(Crawler, TEXT("LONG JUMP: that landed outside the sand. Again!"));
				}
			}
			J.GroundX = L.X;
			// On the board: the last 2.2 m of runway before the foul line.
			if (L.X >= FoulX - 220.0f && L.X <= FoulX && L.Y >= Runway.Y0 && L.Y <= Runway.Y1)
			{
				J.OnBoardAt = Now;
			}
		}
		else if (!J.bAirborne && Now - J.OnBoardAt < 0.25)
		{
			J.OnBoardAt = -100.0;
			if (J.GroundX > FoulX + 30.0f)
			{
				Tell(Crawler, TEXT("LONG JUMP: FOUL. Take off before the far edge of the white board."));
			}
			else
			{
				J.bAirborne = true; // took off from the board
			}
		}
	}
}

bool ADCCTrainingGrounds::HasFinishedAll(const FString& Key)
{
	if (Key.IsEmpty())
	{
		return false;
	}
	for (const FStation& Station : Stations)
	{
		if (DCCProfile::GetForKey(Key, Game, FName(Station.Done), 0.0f) <= 0.0f)
		{
			return false;
		}
	}
	return true;
}

int32 ADCCTrainingGrounds::GiveTrainingXp(ADCCCharacterBase* Crawler, int32 Amount)
{
	UDCCStatsComponent* Stats = Crawler ? Crawler->Stats : nullptr;
	if (!Stats || !Crawler->HasAuthority() || Amount <= 0)
	{
		return 0;
	}
	const int32 LevelBefore = Stats->Level;
	int32 Given = 0;
	int32 Left = Amount;
	// A level at a time, so one award can never carry past the cap.
	for (int32 Guard = 0; Left > 0 && Stats->Level < LevelCap && !Stats->IsAtMaxLevel() && Guard < 32; ++Guard)
	{
		const int32 Step = FMath::Min(Left, FMath::Max(1, Stats->ExperienceToNextLevel - Stats->ExperiencePoints));
		Stats->AddExperience(Step);
		Given += Step;
		Left -= Step;
	}
	if (Stats->Level > LevelBefore)
	{
		Crawler->AnnounceLevelUp(LevelBefore);
	}
	return Given;
}

void ADCCTrainingGrounds::Finish(FRun& Run, float Value)
{
	ADCCCharacterBase* Who = Run.Who.Get();
	APlayerState* PS = Who ? Who->GetPlayerState() : nullptr;
	if (!PS)
	{
		return;
	}
	const FStation& Station = Stations[Run.Station];
	const FString Key = DCCProfile::KeyFor(PS);
	const bool bAllBefore = HasFinishedAll(Key);
	const bool bFirst = DCCProfile::GetForKey(Key, Game, FName(Station.Done), 0.0f) <= 0.0f;
	bool bBest = false;
	const bool bEasyPit = Run.Station == 3 && PitLevel < 2;
	if (!Run.bAssisted && !bEasyPit)
	{
		bBest = DCCProfile::RecordBest(PS, Game, FName(Station.Stat), Value, Station.bHigher);
	}
	if (bFirst)
	{
		DCCProfile::SetForKey(Key, Game, FName(Station.Done), 1.0f);
	}
	DCCProfile::Add(PS, Game, TEXT("Runs"), 1.0f);
	const int32 LevelXp = Who->Stats ? FMath::Max(100, Who->Stats->ExperienceToNextLevel) : 100;
	const int32 Xp = GiveTrainingXp(Who, FMath::RoundToInt32(LevelXp * (bFirst ? FirstLevelShare : RepeatLevelShare)));

	FString Message = FString::Printf(TEXT("%s  %s"), Station.Title, *Score(Run.Station, Value));
	if (bBest)
	{
		Message += TEXT("  NEW BEST!");
	}
	if (Run.bAssisted)
	{
		Message += TEXT("  (you had help, so it is not on the board)");
	}
	else if (bEasyPit)
	{
		Message += TEXT("  (EASY bouts are not on the board)");
	}
	if (bFirst)
	{
		Message += TEXT("  Station done.");
	}
	if (Xp > 0)
	{
		Message += FString::Printf(TEXT("  +%d XP"), Xp);
	}
	else if (Who->Stats && Who->Stats->Level >= LevelCap)
	{
		Message += FString::Printf(TEXT("  (training XP stops at level %d)"), LevelCap);
	}
	Tell(Who, Message);
	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(FString::Printf(TEXT("%s: %s, %s%s"),
		*Run.Name, Station.Title, *Score(Run.Station, Value), bBest ? TEXT(" (a new best)") : TEXT(""))));
	UE_LOG(LogTemp, Log, TEXT("[DCC Training] %s finished %s: %s (first %d, best %d, assisted %d, +%d XP)"), *Run.Name, Station.Title,
		*Score(Run.Station, Value), bFirst ? 1 : 0, bBest ? 1 : 0, Run.bAssisted ? 1 : 0, Xp);

	if (!bAllBefore && HasFinishedAll(Key))
	{
		Tell(Who, FString::Printf(TEXT("ORIENTATION COMPLETE. Every station done. +%d gold. The World Dungeon is through the gold door."), OrientationGold));
		if (Who->Achievements)
		{
			Who->Achievements->Grant(FName(TEXT("BasicTraining")));
		}
		UDCCWalletComponent::AwardTickets(PS, OrientationGold, TEXT("orientation complete"));
		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(FString::Printf(TEXT("%s finished orientation."), *Run.Name)));
	}
	RefreshBoard();
}

void ADCCTrainingGrounds::RefreshBoard()
{
	if (!HasAuthority())
	{
		return;
	}
	NextBoardAt = GetWorld()->GetTimeSeconds() + 60.0;
	const TArray<FString> Keys = DCCProfile::KeysOnDisk();
	TArray<FString> Columns;
	for (int32 i = 0; i < StationCount; ++i)
	{
		const FStation& Station = Stations[i];
		TArray<TPair<FString, float>> Rows;
		for (const FString& Key : Keys)
		{
			const float Value = DCCProfile::GetForKey(Key, Game, FName(Station.Stat), 0.0f);
			if (Value > 0.0f)
			{
				Rows.Add({ Key, Value });
			}
		}
		Rows.Sort([&Station](const TPair<FString, float>& A, const TPair<FString, float>& B)
		{
			return Station.bHigher ? A.Value > B.Value : A.Value < B.Value;
		});
		FString Text;
		for (int32 r = 0; r < Rows.Num() && r < 3; ++r)
		{
			Text += FString::Printf(TEXT("%s%d  %s  %s"), Text.IsEmpty() ? TEXT("") : TEXT("\n"), r + 1, *Rows[r].Key, *Score(i, Rows[r].Value));
		}
		Columns.Add(Text.IsEmpty() ? FString(TEXT("Nobody yet.\nBe the first.")) : Text);
	}
	TArray<FString> Done;
	for (const FString& Key : Keys)
	{
		if (HasFinishedAll(Key))
		{
			Done.Add(Key);
		}
	}
	const FString Footer = Done.IsEmpty() ? FString(TEXT("Finish all six stations to put your name here."))
		: FString::Printf(TEXT("ORIENTATION COMPLETE:  %s"), *FString::Join(Done, TEXT(", ")));
	if (Columns != BoardColumns)
	{
		BoardColumns = Columns;
	}
	if (Footer != BoardFooter)
	{
		BoardFooter = Footer;
	}
}

FString ADCCTrainingGrounds::DoorWarning(UWorld* World)
{
	if (!World)
	{
		return FString();
	}
	TArray<FString> Names;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		const ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		if (!Crawler || !Crawler->Stats || !PC->PlayerState)
		{
			continue;
		}
		if (Crawler->Stats->Level < LevelCap && !HasFinishedAll(DCCProfile::KeyFor(PC->PlayerState)))
		{
			Names.Add(FString::Printf(TEXT("%s (level %d)"), *PC->PlayerState->GetPlayerName(), Crawler->Stats->Level));
		}
	}
	if (Names.IsEmpty())
	{
		return FString();
	}
	return FString::Printf(TEXT("CAUTION: level %d suggested. Not trained yet: %s. Training Grounds: the south door."), LevelCap, *FString::Join(Names, TEXT(", ")));
}

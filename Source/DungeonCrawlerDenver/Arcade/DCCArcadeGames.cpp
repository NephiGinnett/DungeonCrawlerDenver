#include "Arcade/DCCArcadeGames.h"
#include "Arcade/DCCBoombox.h"
#include "Progression/DCCFloorTally.h"
#include "Session/DCCContinue.h"
#include "Progression/DCCPopulationSubsystem.h"
#include "Engine/GameInstance.h"
#include "DrawDebugHelpers.h"
#include "Characters/DCCRivalLook.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/LightComponent.h"
#include "Engine/DirectionalLight.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Skills/DCCSkillMilestones.h"
#include "Arcade/DCCAudience.h"
#include "Arcade/DCCSummons.h"
#include "Characters/DCCAllyCharacters.h"
#include "Components/PointLightComponent.h"
#include "Characters/DCCReactions.h"
#include "Progression/DCCAchievementComponent.h"
#include "Arcade/DCCBounties.h"
#include "Combat/DCCGameState.h"
#include "Sound/SoundBase.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"

#include "Arcade/DCCArcade.h"
#include "Arcade/DCCWallTV.h"
#include "Components/CapsuleComponent.h"
#include "Rooms/DCCClimbPoint.h"
#include "Arcade/DCCClimbItems.h"
#include "Arcade/DCCRallyItems.h"
#include "Arcade/DCCImpoundNPC.h"
#include "Arcade/DCCSupplyChest.h"
#include "Stats/DCCStatsComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Arcade/DCCWalletComponent.h"
#include "Arcade/DCCCosmetics.h"
#include "Arcade/DCCChopShop.h"
#include "Arcade/DCCTraining.h"
#include "Arcade/DCCFeatureVote.h"
#include "Arcade/DCCTalkShowHost.h"
#include "Arcade/DCCShopkeeperNPC.h"
#include "Arcade/DCCFortTiner.h"
#include "UI/DCCHUD.h"
#include "Arcade/DCCNeonTraffic.h"
#include "Characters/DCCCharacterBase.h"
#include "Session/DCCProfile.h"
#include "Vehicles/DCCRover.h"
#include "Engine/TextRenderActor.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "EngineUtils.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Arcade/DCCFireworks.h"
#include "Arcade/DCCClimbAmbience.h"
#include "Arcade/DCCDenDecor.h"
#include "Arcade/DCCCasino.h"
#include "Arcade/DCCUnboxingStage.h"
#include "Arcade/DCCSupercanFight.h"
#include "Arcade/DCCBossPanel.h"
#include "Arcade/DCCChopShop.h"
#include "Arcade/DCCRallyAmbience.h"
#include "Stats/DCCStatsComponent.h"
#include "Skills/DCCSkillComponent.h"

namespace
{
	FColor ToColor(const FLinearColor& C)
	{
		return C.ToFColor(true);
	}

	FString PlayerName(const APlayerState* PlayerState)
	{
		return PlayerState ? PlayerState->GetPlayerName() : FString(TEXT("?"));
	}
}

// ===========================================================================
// The Den (lobby)
// ===========================================================================

ADCCArcadeArena::FSky ADCCArcadeLobby::GetSky() const
{
	FSky Sky;
	Sky.SunPitch = -55.0f;
	Sky.SunIntensity = 3.0f;
	Sky.FogColour = FLinearColor(0.35f, 0.2f, 0.5f);
	Sky.FogDensity = 0.02f;
	return Sky;
}

FVector ADCCArcadeLobby::PadCenter(int32 Index) const
{
	const int32 Count = DCCArcade::Games().Num();
	return GetActorLocation() + FVector((Index - (Count - 1) * 0.5f) * 1000.0f, 900.0f, 0.0f);
}

void ADCCArcadeLobby::GetStartTransforms(TArray<FTransform>& Out) const
{
	for (int32 i = 0; i < 8; ++i)
	{
		Out.Add(FTransform(FRotator(0, 90, 0), GetActorLocation() + FVector((i - 3.5f) * 260.0f, -900.0f, 120.0f)));
	}
}

void ADCCArcadeLobby::BuildLocal()
{
	const FVector O = GetActorLocation();
	// Pads are a metre apart in a row. Six games need a wider room than the original five.
	const int32 PadCount = DCCArcade::Games().Num();
	const float L = FMath::Max(2600.0f, (PadCount - 1) * 500.0f + 1100.0f), W = 1700.0f, H = 900.0f;
	Block(O + FVector(0, 0, -20), FVector(L * 2, W * 2, 40), FLinearColor(0.06f, 0.04f, 0.10f));
	// Carpet, the ceiling, and the east door into Casino Cascade are Dress(), at the end of this function.
	if (AActor* North = Block(O + FVector(0, W + 20, H * 0.5f), FVector(L * 2 + 80, 40, H), FLinearColor(0.08f, 0.06f, 0.12f))) { Paint(North, TEXT("/Game/Synthwave_city/Material/MI_synthwave_wall")); }
	// South wall, solid (2026-12-05). It had a doorway to the other room, and players walked through it and fell out of the
	// world. The door back to the Safe Room is now a frame against this wall, with its pad inside the room
	// (BuildOtherRoomDoor, the old Den only).
	// The Safe Room's south wall has one doorway (2026-12-06), where the Chop Shop stood: into the Training Grounds, a closed
	// hall built against this wall (ADCCTrainingGrounds), so there is floor and a room on the other side of it.
	if (UsesVotePads())
	{
		if (AActor* South = Block(O + FVector(0, -W - 20.0f, H * 0.5f), FVector(L * 2 + 80, 40.0f, H), FLinearColor(0.08f, 0.06f, 0.12f)))
		{
			Paint(South, TEXT("/Game/Synthwave_city/Material/MI_synthwave_wall1"));
		}
	}
	else
	{
		const float DoorW = ADCCTrainingGrounds::DoorX - ADCCTrainingGrounds::DoorHalfWidth, DoorE = ADCCTrainingGrounds::DoorX + ADCCTrainingGrounds::DoorHalfWidth;
		const float WestEnd = -L - 40.0f, EastEnd = L + 40.0f;
		const float LintelH = H - ADCCTrainingGrounds::DoorHeight;
		for (const FVector& Piece : { FVector((WestEnd + DoorW) * 0.5f, DoorW - WestEnd, H), FVector((DoorE + EastEnd) * 0.5f, EastEnd - DoorE, H) })
		{
			if (AActor* South = Block(O + FVector(Piece.X, -W - 20.0f, Piece.Z * 0.5f), FVector(Piece.Y, 40.0f, Piece.Z), FLinearColor(0.08f, 0.06f, 0.12f)))
			{
				Paint(South, TEXT("/Game/Synthwave_city/Material/MI_synthwave_wall1"));
			}
		}
		if (AActor* Lintel = Block(O + FVector(ADCCTrainingGrounds::DoorX, -W - 20.0f, H - LintelH * 0.5f), FVector(DoorE - DoorW, 40.0f, LintelH), FLinearColor(0.08f, 0.06f, 0.12f)))
		{
			Paint(Lintel, TEXT("/Game/Synthwave_city/Material/MI_synthwave_wall1"));
		}
		// A frame round the opening, so it reads as a door and not a hole.
		const FLinearColor Frame(0.35f, 1.0f, 0.5f);
		for (const float Side : { DoorW - 15.0f, DoorE + 15.0f })
		{
			Block(O + FVector(Side, -W + 8.0f, ADCCTrainingGrounds::DoorHeight * 0.5f), FVector(30.0f, 16.0f, ADCCTrainingGrounds::DoorHeight + 30.0f), Frame * 0.5f, 0.0f, false);
		}
		Block(O + FVector(ADCCTrainingGrounds::DoorX, -W + 8.0f, ADCCTrainingGrounds::DoorHeight + 15.0f), FVector(DoorE - DoorW + 60.0f, 16.0f, 30.0f), Frame * 0.5f, 0.0f, false);
	}
	if (AActor* West = Block(O + FVector(-L - 20, 0, H * 0.5f), FVector(40, W * 2, H), FLinearColor(0.08f, 0.06f, 0.12f))) { Paint(West, TEXT("/Game/Synthwave_city/Material/MI_synthwave_wall3")); }

	// Text faces +X at yaw 0; the north wall's signs turn to face the room (-Y).
	Sign(O + FVector(0, W - 40, 780), -90.0f, TEXT("THE SAFE ROOM"), FColor(255, 120, 230), 90.0f);
	// The Safe Room has no line under its name (2026-12-06, Zoe: too many signs): the gate below carries its own name.
	if (UsesVotePads())
	{
		Sign(O + FVector(0, W - 40, 680), -90.0f, TEXT("Stand on a game to vote. Majority wins. Everyone goes together."), FColor(200, 190, 220), 30.0f);
	}

	if (UsesVotePads())
	{
		const TArray<DCCArcade::FGame>& Games = DCCArcade::Games();
		for (int32 i = 0; i < Games.Num(); ++i)
		{
			const DCCArcade::FGame& Game = Games[i];
			const FVector Pad = PadCenter(i);
			// No collision: you stand on the floor, and the pad sinks under your feet (TickPads).
			// 14 cm tall (it was 6) so it can press 10 cm and still show; TickPads lifts the dressing on it to match.
			PadTops.Add(Block(Pad + FVector(0, 0, 7), FVector(700, 700, 14), Game.Colour * 0.6f, 0.0f, false));
			Block(Pad + FVector(0, 520, 220), FVector(420, 180, 440), Game.Colour * 0.35f);
			Sign(Pad + FVector(0, 420, 520), -90.0f, FString(Game.Title).ToUpper(), ToColor(Game.Colour), 44.0f);
			// (The one-line pitch under the name came off on 2026-11-21: less to read. The name and the record stay.)
			// The game's record, on its own board where you vote for it (2026-11-16: it used to be a long list on screen).
			RecordSigns.Add(Sign(Pad + FVector(0, 420, 428), -90.0f, TEXT(" "), FColor(255, 214, 120), 22.0f, false));
			RecordShown.Add(FString());
			Light(Pad + FVector(0, 0, 400), Game.Colour, 9000.0f, 900.0f);
			FDCCDenDecor::Dress(this, Game.Id, Pad, Game.Colour);
		}
	}
	else
	{
		// A door is a real gate now (graphics pass, 2026-12-05): Gate Run's ring with its lit surface, standing behind the
		// pad, its name over it. It was a plain coloured block. The block stays as the fallback if the pack is missing.
		auto Door = [this](const FVector& DoorPad, const FLinearColor& Colour, const TCHAR* Name, const FColor& NameColour, const TCHAR* Under)
		{
			const FVector At = DoorPad + FVector(0, 540, 0);
			constexpr float Tall = 500.0f;
			if (Prop(TEXT("/Game/Alien_Portal/Meshes/Portal/SM_portal"), At, 0.0f, FVector(0, 0, Tall), true))
			{
				Paint(Prop(TEXT("/Game/Alien_Portal/Meshes/SM_portal_FX"), At, 0.0f, FVector(0, 0, Tall)), TEXT("/Game/Alien_Portal/Material/MI_portal"));
				Light(At + FVector(0, -140, Tall * 0.5f), Colour, 7000.0f, 700.0f);
				Sign(At + FVector(0, -130, Tall + 78.0f), -90.0f, Name, NameColour, 32.0f);
				if (Under)
				{
					Sign(At + FVector(0, -130, Tall + 36.0f), -90.0f, Under, FColor(200, 230, 225), 18.0f);
				}
				return;
			}
			Block(DoorPad + FVector(0, 520, 220), FVector(640, 180, 440), Colour * 0.35f);
			Sign(DoorPad + FVector(0, 420, 540), -90.0f, Name, NameColour, 32.0f);
			if (Under)
			{
				Sign(DoorPad + FVector(0, 420, 470), -90.0f, Under, FColor(200, 230, 225), 18.0f);
			}
		};
		const FVector Pad = DungeonDoorCenter();
		const FLinearColor Gold(1.0f, 0.75f, 0.3f);
		PadTops.Add(Block(Pad + FVector(0, 0, 7), FVector(900, 900, 14), Gold * 0.7f, 0.0f, false));
		// One short line; standing on the pad says who has not trained and where the grounds are (DoorWarning).
		const FString Suggested = FString::Printf(TEXT("Level %d suggested"), ADCCTrainingGrounds::LevelCap);
		Door(Pad, Gold, TEXT("ENTER THE WORLD DUNGEON"), FColor(255, 214, 120), *Suggested);
		Light(Pad + FVector(0, 0, 400), Gold, 9000.0f, 1100.0f);
		BuildFoodStation();
		BuildFeatureBooth();
		// The way back (2026-11-30): a pad beside the dungeon door that returns the party to where the last crawl stopped.
		const FVector Back = ContinueDoorCenter();
		const FLinearColor Teal(0.3f, 0.9f, 0.8f);
		PadTops.Add(Block(Back + FVector(0, 0, 7), FVector(900, 900, 14), Teal * 0.7f, 0.0f, false));
		Door(Back, Teal, TEXT("CONTINUE THE CRAWL"), FColor(140, 255, 235), TEXT("Back out wherever you came from."));
		Light(Back + FVector(0, 0, 400), Teal, 9000.0f, 1100.0f);
	}
	BuildOtherRoomDoor();
	for (int32 i = -2; i <= 2; ++i)
	{
		Light(O + FVector(i * 1000.0f, -400, H - 100), FLinearColor(0.8f, 0.6f, 1.0f), 3000.0f, 1600.0f);
	}

	// The prize counter (2026-11-13; rebuilt 2026-11-14 as a proper booth): a gold pad in front of a counter with
	// a striped awning, three lit shelves of prizes, a marquee of bulbs and a ticket-roll on the counter.
	const FVector Shop = ShopPadCenter();
	const FLinearColor Prize(1.0f, 0.75f, 0.25f), Plum(0.22f, 0.1f, 0.28f), Rose(1.0f, 0.3f, 0.75f), Aqua(0.3f, 0.9f, 1.0f);
	Block(Shop + FVector(0, 0, 3), FVector(600, 600, 6), Prize * 0.7f, 0.0f, false);
	Block(Shop + FVector(0, 0, 5), FVector(520, 520, 4), FLinearColor(0.12f, 0.07f, 0.03f), 0.0f, false);
	Block(Shop + FVector(0, 0, 7), FVector(440, 440, 4), Prize * 0.9f, 0.0f, false);
	// Counter: a plum front with a gold top and a kick strip of light.
	Block(Shop + FVector(0, -540, 60), FVector(820, 140, 120), Plum);
	Block(Shop + FVector(0, -540, 126), FVector(850, 170, 12), Prize);
	if (AActor* Kick = Block(Shop + FVector(0, -468, 12), FVector(820, 6, 14), Rose, 0.0f, false)) { Paint(Kick, TEXT("/Game/Synthwave_city/Material/MI_neon_1")); }
	// Back wall, side posts and three shelves. The back wall stands against the room's south wall (its inside face is
	// 650 cm south of the pad). It used to be 30 cm further back, inside that wall and never seen, with the shelves and
	// prizes half buried in it (2026-12-05).
	Block(Shop + FVector(0, -642, 360), FVector(860, 20, 600), FLinearColor(0.10f, 0.05f, 0.13f));
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		Block(Shop + FVector(Side * 430.0f, -600, 360), FVector(24, 180, 600), Plum);
	}
	for (int32 Row = 0; Row < 3; ++Row)
	{
		const float Z = 210.0f + Row * 130.0f;
		Block(Shop + FVector(0, -600, Z), FVector(820, 70, 8), Prize * 0.8f, 0.0f, false);
		for (int32 k = -3; k <= 3; ++k)
		{
			// Prizes: the shop's own shapes, a different mix on each shelf.
			const int32 Pick = (k + 3 + Row * 2) % 4;
			const FLinearColor C = Pick == 0 ? Rose : Pick == 1 ? Aqua : Pick == 2 ? Prize : FLinearColor(0.5f, 1.0f, 0.4f);
			const TCHAR* ShapeName = Pick == 0 ? TEXT("Cone") : Pick == 1 ? TEXT("Sphere") : Pick == 2 ? TEXT("Cylinder") : TEXT("Cube");
			Shape(ShapeName, Shop + FVector(k * 112.0f, -598, Z + 40.0f), FVector(46, 46, 62), C, FRotator(0, k * 20.0f, 0), false);
		}
		Light(Shop + FVector(0, -560, Z + 70.0f), Row % 2 ? Aqua : Rose, 1500.0f, 500.0f);
	}
	// Awning: stripes in the two prize colours, tilted out over the counter.
	for (int32 k = -4; k <= 4; ++k)
	{
		Shape(TEXT("Cube"), Shop + FVector(k * 98.0f, -500, 640), FVector(98, 300, 10), k % 2 ? Prize : Rose, FRotator(0, 0, -18.0f), false);
	}
	// Marquee bulbs along the awning's front edge.
	for (int32 k = -8; k <= 8; ++k)
	{
		if (AActor* Bulb = Shape(TEXT("Sphere"), Shop + FVector(k * 52.0f, -352, 592), FVector(18, 18, 18), FLinearColor(3.0f, 2.4f, 1.0f), FRotator::ZeroRotator, false))
		{
			Paint(Bulb, TEXT("/Game/Synthwave_city/Material/MI_light"));
		}
	}
	// A roll of tickets on the counter.
	Shape(TEXT("Cylinder"), Shop + FVector(-300, -520, 160), FVector(70, 70, 40), Rose, FRotator(90, 0, 0), false);
	Block(Shop + FVector(-190, -520, 136), FVector(160, 40, 4), Rose, 0.0f, false);
	// Text faces +X at yaw 0; the south wall's signs turn to face the room (+Y).
	Sign(Shop + FVector(0, -340, 720), 90.0f, TEXT("PRIZE COUNTER"), FColor(255, 200, 90), 74.0f);
	Sign(Shop + FVector(0, -465, 90), 90.0f, TEXT("STAND ON THE GOLD PAD"), FColor(255, 225, 150), 26.0f);
	Sign(Shop + FVector(0, -465, 56), 90.0f, TEXT("gold from every game buy looks"), FColor(220, 210, 230), 16.0f);
	Light(Shop + FVector(0, -200, 520), Prize, 9000.0f, 1300.0f);

	// The Chop Shop (2026-11-14): the same counter screen on its upgrades tab. A cyan pad in front of a garage
	// bay: a roll-up door frame, a tyre stack, an engine on a stand, a pegboard of tools.
	// Closed for now (DCCChopShop::bShopOpen): nothing is built, and its pad opens nothing.
	if (DCCChopShop::bShopOpen)
	{
	const FVector Chop = ChopPadCenter();
	const FLinearColor Steel(0.2f, 0.22f, 0.26f), Rubber(0.03f, 0.03f, 0.035f), Hazard(1.0f, 0.75f, 0.1f);
	Block(Chop + FVector(0, 0, 3), FVector(600, 600, 6), Aqua * 0.6f, 0.0f, false);
	Block(Chop + FVector(0, 0, 5), FVector(520, 520, 4), FLinearColor(0.02f, 0.06f, 0.08f), 0.0f, false);
	for (int32 k = -2; k <= 2; ++k)
	{
		// hazard chevrons across the pad
		Shape(TEXT("Cube"), Chop + FVector(k * 100.0f, 0, 8), FVector(40, 420, 3), k % 2 ? Hazard : Rubber, FRotator(0, 35.0f, 0), false);
	}
	Block(Chop + FVector(0, -642, 360), FVector(860, 20, 600), FLinearColor(0.06f, 0.08f, 0.1f)); // against the wall, not in it
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		Block(Chop + FVector(Side * 430.0f, -600, 360), FVector(30, 180, 600), Steel);
	}
	Block(Chop + FVector(0, -600, 650), FVector(890, 180, 30), Steel);
	for (int32 k = 0; k < 6; ++k)
	{
		// the roll-up door, half open
		Block(Chop + FVector(0, -520, 620.0f - k * 34.0f), FVector(820, 10, 28), k % 2 ? Steel * 1.3f : Steel * 0.9f, 0.0f, false);
	}
	Block(Chop + FVector(0, -540, 60), FVector(820, 140, 120), Steel);
	Block(Chop + FVector(0, -540, 126), FVector(850, 170, 12), Hazard);
	if (AActor* Kick = Block(Chop + FVector(0, -468, 12), FVector(820, 6, 14), Aqua, 0.0f, false)) { Paint(Kick, TEXT("/Game/Synthwave_city/Material/MI_neon_4")); }
	for (int32 k = 0; k < 4; ++k)
	{
		Shape(TEXT("Cylinder"), Chop + FVector(330, -330, 30.0f + k * 52.0f), FVector(150, 150, 50), Rubber, FRotator(0, k * 17.0f, 0), true); // tyres
	}
	// An engine block on a stand.
	Block(Chop + FVector(-300, -360, 60), FVector(120, 120, 120), Steel * 0.7f);
	Block(Chop + FVector(-300, -360, 165), FVector(170, 130, 90), FLinearColor(0.5f, 0.12f, 0.08f), 0.0f, false);
	for (int32 k = -1; k <= 1; ++k)
	{
		Shape(TEXT("Cylinder"), Chop + FVector(-300 + k * 50.0f, -360, 230), FVector(30, 30, 50), Steel * 1.6f, FRotator::ZeroRotator, false);
	}
	// Pegboard: wrenches as bars and a few sockets.
	Block(Chop + FVector(0, -630, 330), FVector(560, 6, 260), FLinearColor(0.16f, 0.12f, 0.08f), 0.0f, false);
	for (int32 k = -3; k <= 3; ++k)
	{
		// Tilted in the board's own plane (pitch). They were rolled, which leaned them out of the board.
		Shape(TEXT("Cube"), Chop + FVector(k * 70.0f, -623, 340.0f + (k % 2) * 30.0f), FVector(14, 6, 130.0f - FMath::Abs(k) * 12.0f), Steel * 2.0f, FRotator(k * 6.0f, 0, 0), false);
	}
	Sign(Chop + FVector(0, -505, 700), 90.0f, TEXT("THE CHOP SHOP"), FColor(90, 230, 255), 74.0f);
	Sign(Chop + FVector(0, -465, 90), 90.0f, TEXT("STAND ON THE CYAN PAD"), FColor(170, 240, 255), 26.0f);
	Sign(Chop + FVector(0, -465, 56), 90.0f, TEXT("scrap from the driving games buys truck upgrades"), FColor(220, 225, 235), 16.0f);
	Light(Chop + FVector(0, -200, 520), Aqua, 9000.0f, 1300.0f);
	Light(Chop + FVector(-300, -360, 320), FLinearColor(1.0f, 0.5f, 0.2f), 2500.0f, 500.0f);
	}

	if (UWorld* World = GetWorld())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		for (int32 i = 0; i < 3; ++i)
		{
			const FVector At = O + FVector(-800.0f + i * 800.0f, -W + 80.0f, 420.0f);
			World->SpawnActor<ADCCWallTV>(At, FRotator(0.0f, 90.0f, 0.0f), Params);
		}
	}

	BuildTubes();
	BuildTalkShow();
	ADCCCasinoCascade::Dress(this);
}

void ADCCArcadeLobby::ServerBegin()
{
	UWorld* World = GetWorld();
	if (!World || !HasAuthority())
	{
		return;
	}
	BenchMask = DCCDen::LoadBenchMask(); // the benches built so far
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	World->SpawnActor<ADCCCasinoCascade>(GetActorLocation(), FRotator::ZeroRotator, Params);
	// Hiss Cranson, behind his desk, facing the room.
	World->SpawnActor<ADCCTalkShowHost>(TalkShowCenter() + FVector(-250.0f, -230.0f, 120.0f), FRotator::ZeroRotator, Params);
	// Cillinan, behind the prize counter, facing the gold pad (2026-11-23).
	World->SpawnActor<ADCCShopkeeperNPC>(ShopPadCenter() + FVector(160.0f, -615.0f, 122.0f) /* on a step behind the counter */, FRotator(0.0f, 90.0f, 0.0f), Params);
	// The Training Grounds (2026-12-06), through the south door. It builds its own hall on every machine.
	if (!UsesVotePads())
	{
		World->SpawnActor<ADCCTrainingGrounds>(GetActorLocation(), FRotator::ZeroRotator, Params);
		// The unboxing stage (2026-12-07), in the south-west corner.
		World->SpawnActor<ADCCUnboxingStage>(GetActorLocation(), FRotator::ZeroRotator, Params);
		// The Supercan's can (2026-12-07), in the north-east of the hall, for parties that earned it.
		World->SpawnActor<ADCCSupercanFight>(GetActorLocation(), FRotator::ZeroRotator, Params);
	}
}

bool ADCCArcadeLobby::IsHarmlessAt(const FVector& World) const
{
	if (UsesVotePads())
	{
		return true;
	}
	if (const ADCCSupercanFight* Supercan = ADCCSupercanFight::Get(GetWorld()); Supercan && Supercan->IsDamageOnAt(World))
	{
		return false;
	}
	return !ADCCTrainingGrounds::IsCombatZone(GetActorLocation(), World);
}

bool ADCCArcadeLobby::ShowsHealth() const
{
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = PC && PC->IsLocalController() ? PC->GetPawn() : nullptr;
	if (Pawn && !UsesVotePads())
	{
		if (const ADCCSupercanFight* Supercan = ADCCSupercanFight::Get(World); Supercan && Supercan->IsDamageOnAt(Pawn->GetActorLocation()))
		{
			return true;
		}
	}
	return Pawn && !UsesVotePads() && ADCCTrainingGrounds::InHall(GetActorLocation(), Pawn->GetActorLocation());
}

bool ADCCArcadeLobby::GetBossPanel(const AActor* Viewer, FDCCBossPanel& Out) const
{
	if (const ADCCSupercanFight* Supercan = ADCCSupercanFight::Get(GetWorld()); Supercan && Supercan->FillBossPanel(Out))
	{
		return true;
	}
	return Super::GetBossPanel(Viewer, Out);
}

void ADCCArcadeLobby::TickPads(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	const int32 Count = UsesVotePads() ? DCCArcade::Games().Num() : PadTops.Num();
	if (!World || Count == 0 || PadTops.Num() != Count)
	{
		return;
	}
	auto CentreFor = [this](int32 Index)
	{
		return UsesVotePads() ? PadCenter(Index) : DungeonDoorCenter();
	};
	// The first time: everything lying on each pad (its colour slab and the dressing on top of it) rides down with it.
	if (PadRiders.IsEmpty())
	{
		PadRiders.SetNum(Count);
		PadSink.Init(0.0f, Count);
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* Actor = *It;
			if (!Actor || Actor == this || Cast<APawn>(Actor) || !Actor->GetRootComponent())
			{
				continue;
			}
			const FVector L = Actor->GetActorLocation();
			for (int32 i = 0; i < Count; ++i)
			{
				const FVector D = L - CentreFor(i);
				if (FMath::Abs(D.X) <= 360.0f && FMath::Abs(D.Y) <= 360.0f && D.Z > -5.0f && D.Z < 40.0f)
				{
					Actor->GetRootComponent()->SetMobility(EComponentMobility::Movable);
					// The dressing was placed for the old 6 cm pad: lift it onto the 14 cm one.
					const FVector Rest = Actor == PadTops[i].Get() ? L : L + FVector(0.0f, 0.0f, 8.0f);
					Actor->SetActorLocation(Rest);
					PadRiders[i].Add({ Actor, Rest });
					break;
				}
			}
		}
	}
	bSomeoneOnPad = false;
	for (int32 i = 0; i < Count; ++i)
	{
		// Anyone standing on it (crawlers only: a player's pawn has a PlayerState).
		bool bOccupied = false;
		for (TActorIterator<APawn> It(World); It && !bOccupied; ++It)
		{
			const FVector D = It->GetActorLocation() - CentreFor(i);
			bOccupied = It->GetPlayerState() && FMath::Abs(D.X) <= 350.0f && FMath::Abs(D.Y) <= 350.0f && FMath::Abs(D.Z) < 250.0f;
		}
		bSomeoneOnPad |= bOccupied;
		// Down 10 cm quickly (its top stays just above the floor), back up a little slower, like a plate on a spring.
		const float Target = bOccupied ? 10.0f : 0.0f;
		const float Was = PadSink[i];
		PadSink[i] = FMath::FInterpConstantTo(PadSink[i], Target, DeltaSeconds, bOccupied ? 70.0f : 35.0f);
		if (PadSink[i] != Was)
		{
			for (const TPair<TWeakObjectPtr<AActor>, FVector>& Rider : PadRiders[i])
			{
				if (AActor* Actor = Rider.Key.Get())
				{
					Actor->SetActorLocation(Rider.Value - FVector(0.0f, 0.0f, PadSink[i]));
				}
			}
		}
	}
}

// ---- The summoning tubes (2026-11-17, Arcade/DCCSummons.h) -----------------------------------------------------------
// Four glass tubes along the south wall between the Prize Counter and the Chop Shop, hanging from a neon canopy (the Den
// has no ceiling of its own), each on a big tiered base with a podium in front. A pull lights the tube in its rarity's
// colour, a beam runs down it, and the friend floats down inside (DCCSummons::SpawnAlly) and steps out.

void ADCCArcadeLobby::BuildTubes()
{
	const FLinearColor Gold(1.0f, 0.75f, 0.25f), Plum(0.22f, 0.1f, 0.28f), Violet(0.62f, 0.35f, 1.0f), Ink(0.05f, 0.03f, 0.08f);
	const FVector Mid = (TubeCenter(0) + TubeCenter(TubeCount - 1)) * 0.5f;
	const float Span = FVector::Dist(TubeCenter(0), TubeCenter(TubeCount - 1)) + 700.0f;

	// The canopy: a dark slab with a gold edge and a neon strip underneath, held up by two pillars at the wall.
	Block(Mid + FVector(0, 0, 860), FVector(Span, 520, 40), Ink, 0.0f, false);
	Block(Mid + FVector(0, 262, 860), FVector(Span, 10, 56), Gold, 0.0f, false);
	if (AActor* Strip = Block(Mid + FVector(0, 240, 836), FVector(Span - 40, 14, 6), Violet, 0.0f, false))
	{
		Paint(Strip, TEXT("/Game/Synthwave_city/Material/MI_neon_1"));
	}
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		Block(Mid + FVector(Side * (Span * 0.5f - 40.0f), -180, 430), FVector(60, 60, 860), Plum);
	}
	// Zoe (2026-11-17): "Don't call it the summoning tubes, maybe more like, FIAT - Friend in a tube".
	Sign(Mid + FVector(0, 262, 975), 90.0f, TEXT("F.I.A.T."), FColor(255, 205, 110), 96.0f);

	TubeLights.Reset();
	TubeBeams.Reset();
	TubeBeamScale.Reset();
	for (int32 i = 0; i < TubeCount; ++i)
	{
		const FVector C = TubeCenter(i);
		// The base: three tiers, plum, gold, then a glowing disc the friend lands on.
		Shape(TEXT("Cylinder"), C + FVector(0, 0, 20), FVector(380, 380, 40), Plum, FRotator::ZeroRotator, true);
		Shape(TEXT("Cylinder"), C + FVector(0, 0, 50), FVector(320, 320, 20), Gold, FRotator::ZeroRotator, true);
		if (AActor* Disc = Shape(TEXT("Cylinder"), C + FVector(0, 0, 63), FVector(250, 250, 6), Violet, FRotator::ZeroRotator, false))
		{
			Paint(Disc, TEXT("/Game/Synthwave_city/Material/MI_neon_1"));
		}
		for (int32 k = 0; k < 8; ++k)
		{
			// Gold studs round the rim.
			const FVector Rim = FRotator(0, k * 45.0f, 0).Vector() * 172.0f;
			Shape(TEXT("Sphere"), C + Rim + FVector(0, 0, 66), FVector(22, 22, 22), Gold, FRotator::ZeroRotator, false);
		}
		// The tube: curved glass from the base up into the canopy, with a door-shaped gap cut out of the side facing the
		// room (2026-11-17, Zoe: "come out of a cut out in the glass"). Fourteen panes round a circle, three left out,
		// gold posts either side of the gap. A gold collar at each end.
		const FVector Out = TubeExit(i);
		const float Radius = 112.0f;
		constexpr int32 Panes = 14;
		for (int32 k = 0; k < Panes; ++k)
		{
			const float Angle = 360.0f * k / Panes;
			const FVector Dir = FRotator(0.0f, Angle, 0.0f).Vector();
			if (FVector::DotProduct(Dir, Out) > 0.78f)
			{
				continue; // the cut-out
			}
			if (AActor* Pane = Shape(TEXT("Cube"), C + Dir * Radius + FVector(0, 0, 452), FVector(4.0f, 2.0f * PI * Radius / Panes + 2.0f, 760.0f),
				FLinearColor(0.6f, 0.7f, 1.0f), FRotator(0.0f, Angle, 0.0f), false))
			{
				Paint(Pane, TEXT("/Game/Beach_house/Material/MI_glass"));
			}
		}
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			const FVector Edge = FRotator(0.0f, Out.Rotation().Yaw + Side * 40.0f, 0.0f).Vector() * Radius;
			Shape(TEXT("Cylinder"), C + Edge + FVector(0, 0, 452), FVector(14, 14, 760), Gold, FRotator::ZeroRotator, false);
		}
		// A lintel over the doorway.
		Block(C + Out * (Radius - 4.0f) + FVector(0, 0, 330), FVector(150, 10, 14), Gold, Out.Rotation().Yaw + 90.0f, false);
		Shape(TEXT("Cylinder"), C + FVector(0, 0, 80), FVector(240, 240, 24), Gold, FRotator::ZeroRotator, false);
		Shape(TEXT("Cylinder"), C + FVector(0, 0, 826), FVector(260, 260, 40), Gold, FRotator::ZeroRotator, false);
		// The beam (hidden until a pull lights it).
		if (AActor* Beam = Shape(TEXT("Cylinder"), C + FVector(0, 0, 452), FVector(70, 70, 760), FLinearColor::White, FRotator::ZeroRotator, false))
		{
			Paint(Beam, TEXT("/Game/Synthwave_city/Material/MI_light"));
			TubeBeamScale.Add(Beam->GetActorScale3D());
			Beam->SetActorHiddenInGame(true);
			TubeBeams.Add(Beam);
		}
		else
		{
			TubeBeamScale.Add(FVector::OneVector);
			TubeBeams.Add(nullptr);
		}
		// The light inside, soft violet while it waits.
		UPointLightComponent* Glow = NewObject<UPointLightComponent>(this);
		Glow->SetupAttachment(GetRootComponent());
		Glow->SetMobility(EComponentMobility::Movable);
		Glow->SetWorldLocation(C + FVector(0, 0, 420));
		Glow->SetIntensity(1200.0f);
		Glow->SetAttenuationRadius(700.0f);
		Glow->SetLightColor(Violet);
		Glow->SetCastShadows(false);
		Glow->RegisterComponent();
		TubeLights.Add(Glow);

		// The podium: a post with a slanted top and a lit screen. Both face the room (+Y), where the player walks up from;
		// they faced the tube until 2026-12-04 (Zoe: "the fiat pedestals are also backwards").
		const FVector P = PodiumCenter(i);
		Shape(TEXT("Cylinder"), P + FVector(0, 0, 55), FVector(70, 70, 110), Plum, FRotator::ZeroRotator, true);
		Block(P + FVector(0, 0, 118), FVector(130, 90, 14), Gold, 0.0f, false);
		if (AActor* Screen = Shape(TEXT("Cube"), P + FVector(0, 6, 130), FVector(100, 60, 4), Violet, FRotator(0, 0, 22.0f), false))
		{
			Paint(Screen, TEXT("/Game/Synthwave_city/Material/MI_neon_1"));
		}
		Sign(P + FVector(0, 48, 72), 90.0f, TEXT("PRESS E"), FColor(255, 220, 150), 14.0f, false);
	}
	// Hangs under the canopy's front edge, not on top of it: at 905 it sat in the Den's ceiling (2026-12-05, Zoe).
	Sign(Mid + FVector(0, 280, 770), 90.0f, FString::Printf(TEXT("FRIEND IN A TUBE   -   %d gold: a friend comes down to fight beside you"), DCCSummons::Price), FColor(225, 215, 240), 20.0f);
}

int32 ADCCArcadeLobby::PodiumNear(const FVector& Location) const
{
	for (int32 i = 0; i < TubeCount; ++i)
	{
		if (FVector::Dist2D(Location, PodiumCenter(i)) <= 190.0f && FMath::Abs(Location.Z - PodiumCenter(i).Z) < 300.0f)
		{
			return i;
		}
	}
	return -1;
}

bool ADCCArcadeLobby::IsTubeBusy(int32 Tube) const
{
	return TubeStarted.IsValidIndex(Tube) && TubeStarted[Tube] > 0.0 && ServerTime() - TubeStarted[Tube] < 2.8;
}

bool ADCCArcadeLobby::StartTube(int32 Tube, uint8 Tier, bool bForce)
{
	if (TubeStarted.Num() != TubeCount)
	{
		TubeStarted.Init(0.0, TubeCount);
		TubeTiers.Init(0, TubeCount);
	}
	if (!HasAuthority() || !TubeStarted.IsValidIndex(Tube) || (IsTubeBusy(Tube) && !bForce))
	{
		return false;
	}
	TubeStarted[Tube] = ServerTime();
	TubeTiers[Tube] = Tier;
	ForceNetUpdate();
	return true;
}

void ADCCArcadeLobby::TickTubes()
{
	const double Now = ServerTime();
	for (int32 i = 0; i < TubeLights.Num(); ++i)
	{
		UPointLightComponent* Glow = TubeLights[i].Get();
		AActor* Beam = TubeBeams.IsValidIndex(i) ? TubeBeams[i].Get() : nullptr;
		const double Started = TubeStarted.IsValidIndex(i) ? TubeStarted[i] : 0.0;
		const float T = Started > 0.0 ? float(Now - Started) : -1.0f;
		const bool bLit = T >= 0.0f && T < 2.8f;
		if (Glow)
		{
			if (bLit)
			{
				// Ramps up in the rarity's colour, pulses while the friend comes down, flashes as they land.
				const FLinearColor Colour = DCCSummons::TierColour(TubeTiers.IsValidIndex(i) ? TubeTiers[i] : 0);
				const float Ramp = FMath::Clamp(T / 0.5f, 0.0f, 1.0f) * FMath::Clamp((2.8f - T) / 0.8f, 0.0f, 1.0f);
				const float Pulse = 0.75f + 0.25f * FMath::Sin(T * 18.0f);
				const float Flash = FMath::Max(0.0f, 1.0f - FMath::Abs(T - 1.45f) / 0.3f); // the friend hits the bottom
				Glow->SetLightColor(Colour);
				Glow->SetIntensity(1200.0f + Ramp * Pulse * 16000.0f + Flash * 40000.0f);
			}
			else
			{
				Glow->SetLightColor(FLinearColor(0.62f, 0.35f, 1.0f));
				Glow->SetIntensity(1200.0f + 300.0f * FMath::Sin(Now * 1.3 + i));
			}
		}
		if (Beam)
		{
			Beam->SetActorHiddenInGame(!bLit);
			if (bLit)
			{
				// Thin to full width as it lights, back to a thread as it fades.
				const float Width = FMath::Clamp(T / 0.4f, 0.05f, 1.0f) * FMath::Clamp((2.8f - T) / 0.9f, 0.05f, 1.0f);
				const FVector Base = TubeBeamScale.IsValidIndex(i) ? TubeBeamScale[i] : FVector::OneVector;
				Beam->SetActorScale3D(FVector(Base.X * Width, Base.Y * Width, Base.Z));
			}
		}
	}
}

void ADCCArcadeLobby::ClientTick(float DeltaSeconds)
{
	// The suggestion box's board: what is winning.
	if (ATextRenderActor* Tally = TallySign.Get())
	{
		const TArray<DCCFeatureVote::FOption>& Options = DCCFeatureVote::Options();
		int32 Best = -1, Total = 0;
		for (int32 i = 0; i < FeatureVoteCounts.Num() && i < Options.Num(); ++i)
		{
			Total += FeatureVoteCounts[i];
			Best = (FeatureVoteCounts[i] > 0 && (Best < 0 || FeatureVoteCounts[i] > FeatureVoteCounts[Best])) ? i : Best;
		}
		const FString Line = Best < 0 ? FString(TEXT("No votes yet. Be the first."))
			: FString::Printf(TEXT("LEADING: %s  (%d of %d vote%s)"), Options[Best].Title, FeatureVoteCounts[Best], Total, Total == 1 ? TEXT("") : TEXT("s"));
		if (Line != TallyShown)
		{
			TallyShown = Line;
			Tally->GetTextRender()->SetText(FText::FromString(Line));
		}
	}
	RefreshBenches();
	TickTubes();
	TickTalkShow();
	TickPads(DeltaSeconds);
	// Each pad's board shows its game's record, kept current as people play.
	for (int32 i = 0; i < RecordSigns.Num() && i < PadRecords.Num(); ++i)
	{
		if (RecordShown[i] != PadRecords[i])
		{
			RecordShown[i] = PadRecords[i];
			if (ATextRenderActor* Text = RecordSigns[i].Get())
			{
				Text->GetTextRender()->SetText(FText::FromString(PadRecords[i]));
			}
		}
	}
	// The Den's playlist, quiet. Inside Casino Cascade only that room's song plays.
	if (UWorld* MusicWorld = GetWorld(); MusicWorld && MusicWorld->GetNetMode() != NM_DedicatedServer)
	{
		constexpr float DenMusicVolume = 0.10f;
		constexpr float CasinoMusicVolume = 0.34f;
		const double Now = MusicWorld->GetTimeSeconds();
		if (!bLoggedDenVolume)
		{
			bLoggedDenVolume = true;
			UE_LOG(LogTemp, Log, TEXT("[DCC Den] music volume %.2f"), DenMusicVolume);
		}
		bool bInCasino = false;
		const APlayerController* MusicPC = MusicWorld->GetFirstPlayerController();
		const APawn* MusicPawn = MusicPC && MusicPC->IsLocalController() ? MusicPC->GetPawn() : nullptr;
		if (MusicPawn)
		{
			if (const ADCCCasinoCascade* Casino = ADCCCasinoCascade::Get(MusicWorld))
			{
				bInCasino = Casino->Contains(MusicPawn->GetActorLocation());
			}
		}
		if (bInCasino)
		{
			if (DenSong.IsValid() && DenSong->IsPlaying())
			{
				DenSong->SetVolumeMultiplier(0.0f);
			}
			// Hold the playlist so a finished Den song does not start under the pit.
			if (NextDenSong < Now + 60.0)
			{
				NextDenSong = Now + 3600.0;
			}
			if (CasinoSong.IsValid() && CasinoSong->IsPlaying())
			{
				CasinoSong->SetVolumeMultiplier(CasinoMusicVolume * DCCBoombox::MusicScale()); // silent under a boombox
			}
			if (!CasinoSong.IsValid() || !CasinoSong->IsPlaying())
			{
				if (USoundBase* Song = LoadObject<USoundBase>(nullptr, TEXT("/Game/Songs/Casino_Cascade.Casino_Cascade")))
				{
					CasinoSong = UGameplayStatics::SpawnSound2D(MusicWorld, Song, CasinoMusicVolume, 1.0f, 0.0f, nullptr, false, true);
					UE_LOG(LogTemp, Log, TEXT("[DCC Casino] song on (%s, %.0f s, volume %.2f)"),
						*Song->GetName(), Song->GetDuration(), CasinoMusicVolume);
				}
				else if (!bCasinoSongWarned)
				{
					bCasinoSongWarned = true;
					UE_LOG(LogTemp, Warning, TEXT("[DCC Casino] /Game/Songs/Casino_Cascade is not imported."));
				}
			}
		}
		else
		{
			if (CasinoSong.IsValid() && CasinoSong->IsPlaying())
			{
				CasinoSong->Stop();
				UE_LOG(LogTemp, Log, TEXT("[DCC Casino] song off"));
			}
			if (DenSong.IsValid() && DenSong->IsPlaying())
			{
				DenSong->SetVolumeMultiplier(DenMusicVolume * DCCBoombox::MusicScale()); // silent under a boombox
			}
			if (NextDenSong > Now + 60.0)
			{
				NextDenSong = Now;
			}
			if (Now >= NextDenSong && (!DenSong.IsValid() || !DenSong->IsPlaying()))
			{
				// Just Chizz's "Freaks" (Zoe, 2026-12-05: "my friends are tired of the other song in the lobby ... just play the
				// chizz song instead"). Platinum Dust Mine was the only track here that was ever imported; the MUS_Lobby_1..8
				// slots it shared the list with never were. Freaks is the rover radio's song too.
				static const TCHAR* Playlist[] = {
					TEXT("/Game/DCC/Audio/Freaks.Freaks"),
				};
				if (DenSongIndex < 0)
				{
					DenSongIndex = FMath::RandRange(0, UE_ARRAY_COUNT(Playlist) - 1);
				}
				NextDenSong = Now + 5.0;
				for (int32 Try = 0; Try < UE_ARRAY_COUNT(Playlist); ++Try)
				{
					DenSongIndex = (DenSongIndex + 1) % UE_ARRAY_COUNT(Playlist);
					if (USoundBase* Song = LoadObject<USoundBase>(nullptr, Playlist[DenSongIndex], nullptr, LOAD_Quiet | LOAD_NoWarn))
					{
						DenSong = UGameplayStatics::SpawnSound2D(MusicWorld, Song, DenMusicVolume, 1.0f, 0.0f, nullptr, false, true);
						NextDenSong = Now + FMath::Max(20.0f, Song->GetDuration()) + 4.0;
						UE_LOG(LogTemp, Log, TEXT("[DCC Den] song %s at volume %.2f"), *Song->GetName(), DenMusicVolume);
						break;
					}
				}
			}
		}
	}

	// Opens the shop on stepping onto the counter's pad, not every frame while
	// standing there: DONE closes it, and it stays closed until you step off and on.
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = PC && PC->IsLocalController() ? PC->GetPawn() : nullptr;
	if (!Pawn)
	{
		return;
	}
	auto OnPad = [Pawn](const FVector& Centre)
	{
		const FVector D = Pawn->GetActorLocation() - Centre;
		return FMath::Abs(D.X) <= 300.0f && FMath::Abs(D.Y) <= 300.0f && FMath::Abs(D.Z) < 400.0f;
	};
	const bool bOnPad = OnPad(ShopPadCenter());
	const bool bOnChop = DCCChopShop::bShopOpen && OnPad(ChopPadCenter());
	if ((bOnPad && !bWasOnShopPad) || (bOnChop && !bWasOnChopPad))
	{
		if (ADCCHUD* Hud = Cast<ADCCHUD>(PC->GetHUD()))
		{
			Hud->OpenCosmeticShop(bOnChop ? 2 : 0);
		}
	}
	bWasOnShopPad = bOnPad;
	bWasOnChopPad = bOnChop;
}

void ADCCArcadeLobby::BuildFeatureBooth()
{
	// THE SUGGESTION BOX (2026-12-03): a violet pad, a ballot box on a plinth, and the board against the north wall.
	const FVector At = FeatureBoothCenter();
	const FLinearColor Violet(0.65f, 0.4f, 1.0f), Ink(0.08f, 0.05f, 0.14f);
	// A mat in front of the board marks where to stand; press E there (ADCCArcadeLobby::NearFeatureSign).
	const FVector Mat = FeatureSignSpot();
	Block(Mat + FVector(0, 0, 3), FVector(700, 360, 6), Violet * 0.7f, 0.0f, false);
	Block(Mat + FVector(0, 0, 5), FVector(640, 300, 4), Ink, 0.0f, false);
	Block(Mat + FVector(0, 0, 7), FVector(580, 240, 4), Violet * 0.9f, 0.0f, false);
	// The ballot box: a plinth, the box, its slot, and a stack of ballots beside it.
	Block(At + FVector(0, 480, 50), FVector(260, 160, 100), Ink);
	Block(At + FVector(0, 480, 170), FVector(200, 140, 140), Violet * 0.6f);
	Block(At + FVector(0, 480, 241), FVector(120, 14, 4), FLinearColor(0.02f, 0.02f, 0.03f), 0.0f, false);
	for (int32 k = 0; k < 5; ++k)
	{
		Block(At + FVector(150, 470, 102.0f + k * 3.0f), FVector(60, 80, 2), FLinearColor(0.95f, 0.93f, 0.85f), k * 9.0f, false);
	}
	// The board against the north wall (the wall is at W = 1700; the pad is 650 cm from it).
	Block(At + FVector(0, 620, 380), FVector(900, 20, 520), Ink * 1.4f);
	Sign(At + FVector(0, 600, 590), -90.0f, TEXT("SUGGESTION BOX"), FColor(205, 160, 255), 56.0f);
	Sign(At + FVector(0, 600, 525), -90.0f, TEXT("One vote per account, forever. The System pays for your opinion."), FColor(225, 215, 240), 26.0f);
	Sign(At + FVector(0, 600, 465), -90.0f, FString::Printf(TEXT("PRESS E AT THE BOARD   -   a Silver loot box + %d gold"), DCCFeatureVote::RewardTickets),
		FColor(255, 225, 150), 26.0f);
	TallySign = Sign(At + FVector(0, 600, 390), -90.0f, TEXT(" "), FColor(255, 200, 240), 34.0f, false);
	Light(At + FVector(0, 0, 420), Violet, 9000.0f, 1100.0f);
	Light(At + FVector(0, 450, 300), FLinearColor(1.0f, 0.6f, 0.9f), 2500.0f, 500.0f);
}

void ADCCArcadeLobby::BuildOtherRoomDoor()
{
	// The old Den's way back to the Safe Room. The Safe Room itself has no door here any more: its pad to the old lobby
	// did nothing (the Tab menu's OLD LOBBY button is the way), and the opening let players fall out of the room.
	if (!UsesVotePads())
	{
		return;
	}
	const FVector Pad = OtherRoomDoorCenter();
	const FLinearColor Colour(1.0f, 0.45f, 0.75f);
	Block(Pad + FVector(0, 0, 7), FVector(560, 560, 14), Colour * 0.75f, 0.0f, false);
	// A frame flat against the south wall (its inside face is 320 cm south of the pad), with a dark door in it.
	Block(Pad + FVector(-300, -300, 220), FVector(36, 36, 440), Colour * 0.45f);
	Block(Pad + FVector(300, -300, 220), FVector(36, 36, 440), Colour * 0.45f);
	Block(Pad + FVector(0, -300, 456), FVector(636, 36, 36), Colour * 0.55f);
	Block(Pad + FVector(0, -310, 219), FVector(564, 12, 438), FLinearColor(0.02f, 0.015f, 0.04f));
	Sign(Pad + FVector(0, -270, 530), 90.0f, TEXT("THE SAFE ROOM"), FColor(235, 220, 255), 28.0f);
	Light(Pad + FVector(0, 0, 340), Colour, 5000.0f, 700.0f);
}

void ADCCArcadeLobby::TickDoorChoice(int32 Choice, int32 Standing, int32 Present, const TCHAR* Line, FName TravelId)
{
	const double Now = ServerTime();
	if (LeavingFor != Choice)
	{
		LeavingFor = Choice;
		CountdownEndsAt = -1.0;
		bAllVotedCountdown = false;
	}
	if (Standing <= 0 || Choice == 0)
	{
		CountdownEndsAt = -1.0;
		bAllVotedCountdown = false;
		LeavingFor = 0;
		CountdownLine.Reset();
		return;
	}

	if (Standing >= Present && Present > 0 && !bAllVotedCountdown)
	{
		bAllVotedCountdown = true;
		CountdownEndsAt = CountdownEndsAt < 0.0 ? Now + 5.0 : FMath::Min(CountdownEndsAt, Now + 5.0);
	}
	else if (CountdownEndsAt < 0.0)
	{
		CountdownEndsAt = Now + 20.0;
	}
	if (Standing < Present)
	{
		bAllVotedCountdown = false;
	}

	const int32 Left = FMath::Max(0, FMath::CeilToInt(CountdownEndsAt - Now));
	CountdownLine = FString::Printf(TEXT("%s in %d s"), Line, Left);
	StatusLines.Add(CountdownLine);
	if (Now >= CountdownEndsAt && !bLeaving)
	{
		bLeaving = true;
		DCCArcade::Travel(GetWorld(), TravelId);
	}
}

void ADCCArcadeLobby::PortalJump(ACharacter* Body, APlayerState* PS)
{
	if (!Body || !PS || PortalJumped.Contains(PS))
	{
		return;
	}
	PortalJumped.Add(PS, ServerTime());
	// Gone into the light: hidden on every machine, held still, and out of everyone's way until the party travels.
	Body->SetActorHiddenInGame(true);
	Body->SetActorEnableCollision(false);
	if (UCharacterMovementComponent* Move = Body->GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->DisableMovement();
	}
	if (ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(Body))
	{
		if (Crawler->Wallet)
		{
			Crawler->Wallet->Tell(TEXT("You're through. The rest of the party has to jump too."));
		}
		DCCAudience::Moment(this, Crawler, DCCAudience::EMoment::Trick);
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Lobby] %s jumped into the World Dungeon's portal"), *PS->GetPlayerName());
}

void ADCCArcadeLobby::TickDungeonDoor()
{
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	int32 Present = 0;
	int32 OnDoor = 0;
	int32 OnContinue = 0;
	for (APlayerController* PC : Players)
	{
		const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn)
		{
			continue;
		}
		if (const ADCCCasinoCascade* Casino = ADCCCasinoCascade::Get(GetWorld()))
		{
			if (Casino->IsSeatedState(PC->PlayerState))
			{
				continue;
			}
		}
		++Present;
		const FVector At = Pawn->GetActorLocation();
		const FVector Dungeon = At - DungeonDoorCenter();
		const FVector Continue = At - ContinueDoorCenter();
		// The pad, and the ring behind it (2026-12-06): the gate stands 540 past the pad's middle, and a crawler who walks
		// INTO the glowing ring (found by the real-keys gate test) was past the pad and nothing happened.
		auto OnIt = [](const FVector& D) { return FMath::Abs(D.X) <= 400.0f && D.Y >= -400.0f && D.Y <= 760.0f; };
		// Into the ring itself: you jump in, vanish, and wait inside for the party (2026-12-06, Zoe).
		const bool bJumped = PortalJumped.Contains(PC->PlayerState);
		if (!bJumped && FMath::Abs(Dungeon.X) <= 260.0f && Dungeon.Y >= 470.0f && Dungeon.Y <= 720.0f)
		{
			PortalJump(Cast<ACharacter>(PC->GetPawn()), PC->PlayerState);
		}
		if (bJumped || OnIt(Dungeon))
		{
			++OnDoor;
		}
		else if (OnIt(Continue))
		{
			++OnContinue;
		}
	}

	Title = TEXT("THE SAFE ROOM");
	Accent = FLinearColor(1.0f, 0.75f, 0.3f);
	StatusLines.Reset();
	CountdownLine.Reset();
	PadVotes.Reset();
	LeadingPad = -1;
	if (OnDoor > 0)
	{
		TickDoorChoice(1, OnDoor, Present, TEXT("Entering the World Dungeon"), FName(TEXT("Mountain")));
		// Everyone is in the ring: go now, not when the clock says. All in within 3 s of each other is a Cannonball.
		int32 Jumped = 0;
		double First = TNumericLimits<double>::Max(), Last = -TNumericLimits<double>::Max();
		for (const TPair<TWeakObjectPtr<APlayerState>, double>& J : PortalJumped)
		{
			if (J.Key.IsValid())
			{
				++Jumped;
				First = FMath::Min(First, J.Value);
				Last = FMath::Max(Last, J.Value);
			}
		}
		if (Jumped >= Present && Present > 0 && CountdownEndsAt > 0.0 && !bLeaving)
		{
			const bool bFirstTime = !bPortalAllIn;
			bPortalAllIn = true;
			CountdownEndsAt = FMath::Min(CountdownEndsAt, ServerTime() + 1.5);
			if (bFirstTime && Present >= 2 && Last - First <= 3.0)
			{
				for (APlayerController* PC : Players)
				{
					if (ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr)
					{
						if (Crawler->Achievements)
						{
							Crawler->Achievements->Grant(FName(TEXT("Cannonball")));
						}
					}
				}
				UE_LOG(LogTemp, Log, TEXT("[DCC Lobby] Cannonball: %d crawlers into the portal within %.1f s"), Present, Last - First);
			}
		}
		// It warns, never blocks (2026-12-06): who is under level 8 (LevelCap) and has not been through the Training Grounds.
		const FString Warning = ADCCTrainingGrounds::DoorWarning(GetWorld());
		if (!Warning.IsEmpty())
		{
			StatusLines.Add(Warning);
		}
	}
	else if (OnContinue > 0)
	{
		if (DCCContinue::Exists())
		{
			TickDoorChoice(5, OnContinue, Present, TEXT("Continuing the crawl"), FName(TEXT("Continue")));
		}
		else
		{
			TickDoorChoice(0, 0, Present, TEXT(""), NAME_None);
			StatusLines.Add(TEXT("No crawl to continue. Take the gold door to start one."));
		}
	}
	else
	{
		TickDoorChoice(0, 0, Present, TEXT(""), NAME_None);
	}
}

void ADCCArcadeLobby::ServerTick(float DeltaSeconds)
{
	RefreshTimer -= DeltaSeconds;
	if (RefreshTimer > 0.0f || bLeaving)
	{
		return;
	}
	RefreshTimer = 0.25f;
	if (!UsesVotePads() && ServerTime() >= NextTallyAt)
	{
		NextTallyAt = ServerTime() + 4.0;
		TArray<FString> Voters;
		const TArray<int32> Counts = DCCFeatureVote::Tally(&Voters);
		if (Counts != FeatureVoteCounts)
		{
			FeatureVoteCounts = Counts;
		}
		if (Voters != FeatureVoters)
		{
			FeatureVoters = Voters;
		}
	}

	// The podium's odds: everyone's rarity from their popularity, refreshed now and then (it reads the profiles).
	if (ServerTime() >= NextTiersAt)
	{
		NextTiersAt = ServerTime() + 10.0;
		DCCSummons::ComputeTiers(FriendTiers);
	}
	if (TubeStarted.Num() != TubeCount)
	{
		TubeStarted.Init(0.0, TubeCount);
		TubeTiers.Init(0, TubeCount);
	}

	if (!UsesVotePads())
	{
		TickDungeonDoor();
		return;
	}

	const TArray<DCCArcade::FGame>& Games = DCCArcade::Games();
	TArray<int32> Votes;
	Votes.Init(0, Games.Num());

	TArray<APlayerController*> Players;
	GetPlayers(Players);
	int32 Present = 0;
	int32 Voted = 0;
	int32 OnSafeRoom = 0;
	for (APlayerController* PC : Players)
	{
		const APawn* Pawn = PC->GetPawn();
		if (!Pawn)
		{
			continue;
		}
		// A seat at Casino Cascade is not a vote, and it does not hold the room's countdown.
		if (const ADCCCasinoCascade* Casino = ADCCCasinoCascade::Get(GetWorld()))
		{
			if (Casino->IsSeatedState(PC->PlayerState))
			{
				continue;
			}
		}
		++Present;
		const FVector Door = Pawn->GetActorLocation() - OtherRoomDoorCenter();
		if (FMath::Abs(Door.X) <= 450.0f && FMath::Abs(Door.Y) <= 450.0f)
		{
			++OnSafeRoom;
			continue;
		}
		for (int32 i = 0; i < Games.Num(); ++i)
		{
			const FVector D = Pawn->GetActorLocation() - PadCenter(i);
			if (FMath::Abs(D.X) <= 350.0f && FMath::Abs(D.Y) <= 350.0f)
			{
				if (DCCArcade::IsSeriesOpen(PC->PlayerState, Games[i].Id))
				{
					++Votes[i];
					++Voted;
				}
				else if (ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(PC->GetPawn()))
				{
					double& Told = LockedToldAt.FindOrAdd(PC->PlayerState);
					if (ServerTime() >= Told && Crawler->Wallet)
					{
						Told = ServerTime() + 5.0;
						Crawler->Wallet->Tell(DCCArcade::SeriesLockLine(PC->PlayerState, Games[i].Id));
						UE_LOG(LogTemp, Log, TEXT("[DCC Quest] %s stood on locked %s"),
							*DCCProfile::KeyFor(PC->PlayerState), *Games[i].Id.ToString());
					}
				}
				break;
			}
		}
	}

	int32 Leader = 0;
	for (int32 i = 1; i < Votes.Num(); ++i)
	{
		if (Votes[i] > Votes[Leader])
		{
			Leader = i;
		}
	}

	// Everyone voted: 5 seconds. Anyone voted: 20 seconds for the rest to choose.
	// The south doorway has its own countdown and must not be cleared by "nobody voted".
	const double Now = ServerTime();
	if (OnSafeRoom == 0)
	{
		if (Voted == 0)
		{
			CountdownEndsAt = -1.0;
			bAllVotedCountdown = false;
		}
		else if (Voted >= Present && !bAllVotedCountdown)
		{
			bAllVotedCountdown = true;
			CountdownEndsAt = CountdownEndsAt < 0.0 ? Now + 5.0 : FMath::Min(CountdownEndsAt, Now + 5.0);
		}
		else if (CountdownEndsAt < 0.0)
		{
			CountdownEndsAt = Now + 20.0;
		}
		if (Voted < Present)
		{
			bAllVotedCountdown = false;
		}
	}

	Title = TEXT("THE SAFE ROOM  -  pick the next game");
	Accent = FLinearColor(1.0f, 0.45f, 0.9f);
	StatusLines.Reset();
	// The HUD draws the Den as a strip of game logos with the players on each (ADCCHUD::DrawDenStrip); the records go
	// on the pads' boards (ClientTick). Nothing here is a long list any more.
	PadVotes.SetNum(Games.Num());
	PadRecords.SetNum(Games.Num());
	for (int32 i = 0; i < Games.Num(); ++i)
	{
		const DCCArcade::FGame& Game = Games[i];
		const DCCArcade::FGame* GamePtr = &Game;
		PadVotes[i] = uint8(FMath::Clamp(Votes[i], 0, 255));
		PadRecords[i] = FString::Printf(TEXT("%s: %s"), Game.RecordLabel,
			*DCCProfile::Leaderboard(GetWorld(), Game.Id, Game.RecordStat, Game.bHigherIsBetter,
				[GamePtr](float V) { return DCCArcade::FormatRecord(*GamePtr, V); }));
	}
	LeadingPad = Voted > 0 ? Leader : -1;
	CountdownLine.Reset();
	if (OnSafeRoom > 0)
	{
		StatusLines.Reset();
		TickDoorChoice(3, OnSafeRoom, Present, TEXT("The Safe Room"), FName(TEXT("Lobby")));
	}
	else if (LeavingFor == 3)
	{
		LeavingFor = 0;
		CountdownEndsAt = -1.0;
		bAllVotedCountdown = false;
	}
	if (OnSafeRoom == 0 && CountdownEndsAt > 0.0)
	{
		const int32 Left = FMath::Max(0, FMath::CeilToInt(CountdownEndsAt - Now));
		CountdownLine = FString::Printf(TEXT("Starting %s in %d s  (%d of %d voted)"), Games[Leader].Title, Left, Voted, Present);
		StatusLines.Add(CountdownLine);
		if (Now >= CountdownEndsAt)
		{
			bLeaving = true;
			DCCArcade::Travel(GetWorld(), Games[Leader].Id);
		}
	}
}

void ADCCArcadeLobby::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCArcadeLobby, PadVotes);
	DOREPLIFETIME(ADCCArcadeLobby, FeatureVoteCounts);
	DOREPLIFETIME(ADCCArcadeLobby, FeatureVoters);
	DOREPLIFETIME(ADCCArcadeLobby, BenchMask);
	DOREPLIFETIME(ADCCArcadeLobby, PadRecords);
	DOREPLIFETIME(ADCCArcadeLobby, CountdownLine);
	DOREPLIFETIME(ADCCArcadeLobby, LeadingPad);
	DOREPLIFETIME(ADCCArcadeLobby, FriendTiers);
	DOREPLIFETIME(ADCCArcadeLobby, TubeStarted);
	DOREPLIFETIME(ADCCArcadeLobby, TubeTiers);
}

// ===========================================================================
// Fourteener (co-op climbing)
// ===========================================================================

ADCCArcadeArena::FSky ADCCArcadeClimb::GetSky() const
{
	FSky Sky;
	Sky.SunPitch = -35.0f;
	Sky.SunIntensity = 4.0f; // was 9: auto exposure washed the crawlers out (Zoe, 2026-11-13)
	Sky.FogColour = FLinearColor(0.6f, 0.7f, 0.85f);
	// Was 0.008, then SetupSky multiplies by 0.3, so the air was 0.0024 and the far range had no haze.
	// 0.045 becomes 0.0135 after that multiply. FogStart keeps the rock itself clear.
	Sky.FogDensity = 0.045f;
	Sky.FogStart = 14000.0f;
	static bool bLogged = false;
	if (!bLogged)
	{
		bLogged = true;
		UE_LOG(LogTemp, Log, TEXT("[DCC Range] fog density 0.045 (0.0135 in the volume), starts at 14000. Each range mountain is two shells back to back (SM_mountain is one-sided)."));
	}
	return Sky;
}

void ADCCArcadeClimb::GetStartTransforms(TArray<FTransform>& Out) const
{
	// Around the campfire in the middle of Fort Tiner, facing the gate and the peak.
	for (int32 i = 0; i < 8; ++i)
	{
		const float A = PI * (0.25f + 1.5f * i / 7.0f); // a horseshoe, open toward the gate
		Out.Add(FTransform(FRotator(0, 180, 0), FortCenter() + FVector(-FMath::Cos(A) * 520.0f, FMath::Sin(A) * 520.0f, 120.0f)));
	}
}

namespace
{
	// FURL::GetOption returns const TCHAR*, not FString. Null means the option is absent.
	bool DCCMountainRun(const UWorld* World)
	{
		if (!World)
		{
			return false;
		}
		const TCHAR* Value = World->URL.GetOption(TEXT("Mountain="), nullptr);
		return Value && Value[0] != TEXT('\0');
	}
}

namespace
{
	// The Mountain's insides (2026-11-28): a 4 m shaft from the summit to the Junction, a 16 m room 8 m high at the foot.
	constexpr float ShaftHalf = 200.0f;
	constexpr float JunctionHalf = 800.0f;
	constexpr float JunctionHeight = 800.0f;
}

void ADCCArcadeClimb::BuildLocal()
{
	BuildMeadow(); // the ground, the river, grass and flowers (Arcade/DCCMountainMeadow.cpp, 2026-12-07)
	BuildMountain();
	BuildFort();

	// Floor 1, the Mountain (NARROW_THE_BASE). The same peak, with the three doors on the face
	// toward Fort Tiner. Corridors behind them are the next cut. This is not the Fourteener round.
	if (!DCCMountainRun(GetWorld()))
	{
		return;
	}
	const FVector O = GetActorLocation();
	BuildCenter(); // the cavern under the Junction, the stairs plate, the old miner (Arcade/DCCMountainCenter.cpp)
	BuildGrotto(); // the hidden boss, in the far range behind the peak (Arcade/DCCMountainGrotto.cpp)
	struct FGate
	{
		const TCHAR* Name;
		const TCHAR* Risk;
		float Z;
		float Half;
	};
	const FGate Gates[] = {
		{ TEXT("LUCKY TUESDAY ADIT"), TEXT("ILL-ADVISED"), TopZ * 0.25f, WideHalf },
		{ TEXT("HIGH CAMP"), TEXT("SPICY"), MidZ + 40.0f, WideHalf },
		{ TEXT("UPPER WORKINGS"), TEXT("SENSIBLE"), TopZ * 0.75f, NarrowHalf },
	};
	for (const FGate& Gate : Gates)
	{
		const FVector Pad = O + FVector(Gate.Half + 260.0f, 0.0f, Gate.Z);
		Block(Pad, FVector(560, 560, 36), FLinearColor(0.42f, 0.28f, 0.16f));
		// Over the mine's mouth (2026-11-29: the corridors are open now, so the boards no longer stand in the doorway).
		Sign(Pad + FVector(-200.0f, 0.0f, 640.0f), 0.0f, Gate.Name, FColor(255, 214, 120), 26.0f);
		Sign(Pad + FVector(-200.0f, 0.0f, 575.0f), 0.0f, Gate.Risk, FColor(220, 170, 140), 20.0f);
	}
	// The Big Red Button on the summit (2026-11-28). Walk onto it to press it. The Mayor is not built yet.
	{
		const FVector Top = ButtonSpot();
		Block(Top + FVector(0, 0, 20), FVector(260, 260, 40), FLinearColor(0.12f, 0.12f, 0.13f));
		Shape(TEXT("Cylinder"), Top + FVector(0, 0, 55), FVector(170, 170, 30), FLinearColor(1.2f, 0.05f, 0.04f), FRotator::ZeroRotator, false);
		Sign(Top + FVector(200.0f, 0.0f, 260.0f), 0.0f, TEXT("BIG RED BUTTON"), FColor(255, 90, 80), 34.0f);
		Sign(Top + FVector(200.0f, 0.0f, 205.0f), 0.0f, TEXT("Stand on it. Then run."), FColor(235, 230, 220), 18.0f);
	}
	// The express elevator's car (the floor of the shaft's mouth until it leaves) and the hatch that closes after it.
	{
		const FVector Mouth = O + FVector(0.0f, 0.0f, TopZ);
		ElevatorCar = Block(Mouth + FVector(0, 0, -20), FVector(ShaftHalf * 2 - 8, ShaftHalf * 2 - 8, 40), FLinearColor(0.25f, 0.22f, 0.2f));
		Paint(ElevatorCar.Get(), TEXT("/Game/Ice_Station/Materials/MI_trim_2_metal"));
		// Six marked spots on the floor, numbered (2026-12-06, Zoe: "assigned spots on the elevator"). They ride with the car;
		// CageDeparts puts each rider on one.
		if (AActor* Car = ElevatorCar.Get())
		{
			for (int32 k = 0; k < MineCageCapacity; ++k)
			{
				const FVector Spot = Mouth + CageSpot(k);
				TArray<AActor*> Parts;
				Parts.Add(Shape(TEXT("Cylinder"), Spot + FVector(0, 0, 1.5f), FVector(76.0f, 76.0f, 2.0f), FLinearColor(0.95f, 0.72f, 0.12f), FRotator::ZeroRotator, false));
				Parts.Add(Shape(TEXT("Cylinder"), Spot + FVector(0, 0, 2.0f), FVector(62.0f, 62.0f, 2.0f), FLinearColor(0.07f, 0.06f, 0.05f), FRotator::ZeroRotator, false));
				if (ATextRenderActor* Num = Sign(Spot + FVector(0, 0, 4.0f), 0.0f, FString::FromInt(k + 1), FColor(255, 200, 90), 32.0f, false))
				{
					Num->SetActorRotation(FRotator(90.0f, 0.0f, 0.0f));
					Parts.Add(Num);
				}
				for (AActor* Part : Parts)
				{
					if (Part)
					{
						Part->AttachToActor(Car, FAttachmentTransformRules::KeepWorldTransform);
					}
				}
			}
		}
		ShaftHatch = Block(Mouth + FVector(0, 0, -6), FVector(ShaftHalf * 2, ShaftHalf * 2, 12), FLinearColor(0.35f, 0.08f, 0.05f), 0.0f, true);
		if (AActor* Hatch = ShaftHatch.Get())
		{
			Hatch->SetActorHiddenInGame(true);
			Hatch->SetActorEnableCollision(false);
		}
		// One short line on the cage's own rail, low, where you step in.
		Sign(Mouth + FVector(ShaftHalf + 30.0f, 0.0f, 70.0f), 0.0f, TEXT("THE CAGE  -  stand in it to ride down"), FColor(255, 190, 150), 16.0f);
	}
	// (THE MOUNTAIN / RACE TO THE CENTER stood here; removed 2026-12-03, Zoe: one sign too many in front of the mountain.)
}

FVector ADCCArcadeClimb::FaceNormal(int32 Face)
{
	switch (Face & 3)
	{
	case 0: return FVector(1, 0, 0);
	case 1: return FVector(0, 1, 0);
	case 2: return FVector(-1, 0, 0);
	default: return FVector(0, -1, 0);
	}
}

FVector ADCCArcadeClimb::FaceAlong(int32 Face)
{
	const FVector N = FaceNormal(Face);
	return FVector(-N.Y, N.X, 0.0f);
}

FString ADCCArcadeClimb::FaceName(int32 Face)
{
	switch (Face & 3)
	{
	case 0: return TEXT("EXPRESS (east)");
	case 1: return TEXT("north");
	case 2: return TEXT("west");
	default: return TEXT("south");
	}
}

int32 ADCCArcadeClimb::FaceOf(const FVector& Location) const
{
	const FVector D = Location - GetActorLocation();
	return FMath::Abs(D.X) >= FMath::Abs(D.Y) ? (D.X >= 0.0f ? 0 : 2) : (D.Y >= 0.0f ? 1 : 3);
}

const TArray<ADCCArcadeClimb::FIce>& ADCCArcadeClimb::IcePatches()
{
	// Ice on the switchback faces only: the express face is fast enough already.
	// Spread up the whole face, so a taller mountain is not bare above High Camp.
	static const TArray<FIce> Ice = []()
	{
		TArray<FIce> Out;
		const float Bands[] = { 0.08f, 0.18f, 0.32f, 0.46f, 0.62f, 0.78f };
		for (int32 Face = 1; Face < 4; ++Face)
		{
			for (int32 i = 0; i < UE_ARRAY_COUNT(Bands); ++i)
			{
				const float Z = Bands[i] * TopZ;
				const float Span = 380.0f + (i % 2) * 80.0f;
				const float Lateral = ((i % 2) ? -1.0f : 1.0f) * (160.0f + Face * 50.0f + (i % 3) * 70.0f);
				Out.Add({ Face, Z, Z + Span, Lateral, 500.0f + (i % 2) * 90.0f });
			}
		}
		return Out;
	}();
	return Ice;
}

TArray<float> ADCCArcadeClimb::LedgeHeights(int32 Face)
{
	TArray<float> Heights;
	const float Step = IsExpress(Face) ? 1500.0f : 800.0f; // longer pitches: each one costs most of a novice's stamina
	for (float Z = Step; Z < TopZ - 300.0f; Z += Step)
	{
		if (FMath::Abs(Z - MidZ) > 100.0f)
		{
			Heights.Add(Z);
		}
	}
	return Heights;
}

namespace FortTinerArt
{
	// Models from the installed packs. A missing one costs decoration, never a crash (ADCCArcadeArena::Prop).
	const TCHAR* CliffMat = TEXT("/Game/Legendary_Forge/Materials/Mi_rock_cliff_02");
	const TCHAR* RockA = TEXT("/Game/Legendary_Forge/Meshes/Rocks/Large_rocks/SM_Large_rock_01");
	const TCHAR* RockB = TEXT("/Game/Legendary_Forge/Meshes/Rocks/Large_rocks/SM_large_rock_02");
	const TCHAR* RockPile = TEXT("/Game/Legendary_Forge/Meshes/Rocks/Small_rocks/SM_rock_assembly_01");
	const TCHAR* SmallRockA = TEXT("/Game/Viking_village/Meshes/Small_rocks/SM_rock_01");
	const TCHAR* SmallRockB = TEXT("/Game/Viking_village/Meshes/Small_rocks/SM_rock_03");
	const TCHAR* RangeA = TEXT("/Game/Viking_village/Meshes/Mountains/SM_mountain");
	const TCHAR* RangeB = TEXT("/Game/Viking_village/Meshes/Mountains/SM_mountain_02");
	const TCHAR* PineA = TEXT("/Game/Viking_village/Biome/Meshes/Tree/SM_pine_tree_Var_01");
	const TCHAR* PineB = TEXT("/Game/Viking_village/Biome/Meshes/Tree/SM_pine_tree_Var_03");
	const TCHAR* Tree = TEXT("/Game/Viking_village/Biome/Meshes/Tree/SM_Forest_tree_01");
	const TCHAR* Bush = TEXT("/Game/Viking_village/Biome/Meshes/Vegetation/SM_bush_01");
	const TCHAR* Grass = TEXT("/Game/Viking_village/Meshes/Grasss_02/SM_grass_01");
	const TCHAR* Cabin1 = TEXT("/Game/Viking_village/Meshes/Architecture/SM_Cabin_01");
	const TCHAR* Cabin2 = TEXT("/Game/Viking_village/Meshes/Architecture/SM_Cabin_02");
	const TCHAR* Bench = TEXT("/Game/Viking_village/Meshes/Table/SM_bench_01");
	const TCHAR* Barrels = TEXT("/Game/Viking_village/Meshes/Small_props/SM_barrel_group_01");
	const TCHAR* Crates = TEXT("/Game/Viking_village/Meshes/Small_props/SM_crate_group_01");
	const TCHAR* Sack = TEXT("/Game/Viking_village/Meshes/Small_props/SM_bag");
	const TCHAR* Firewood = TEXT("/Game/Viking_village/Meshes/Architecture/SM_small_wood");
	const TCHAR* Pulley = TEXT("/Game/Viking_village/Meshes/Drakkar/SM_pulley__01");
	const TCHAR* Forge = TEXT("/Game/Legendary_Forge/Meshes/Forge/SM_forge_02");
	const TCHAR* Anvil = TEXT("/Game/Legendary_Forge/Meshes/Anvil_02/SM_anvil_02");
	const TCHAR* Bellows = TEXT("/Game/Legendary_Forge/Meshes/Bellows/SM_bellows");
	const TCHAR* Grinder = TEXT("/Game/Legendary_Forge/Meshes/Grinding_wheel/SM_grinding_wheel");
	const TCHAR* Rack = TEXT("/Game/Legendary_Forge/Meshes/Tool_holder/SM_weapon_holder");
	const TCHAR* Brazier = TEXT("/Game/Legendary_Forge/Meshes/Brasero/SM_brasero_01");
	const TCHAR* Ladder = TEXT("/Game/Legendary_Forge/Meshes/Ladder/SM_ladder");
	const TCHAR* Tower = TEXT("/Game/Desert_cave/Meshes/Wood_structures/SM_wood_tower_01");
	const TCHAR* CartA = TEXT("/Game/Desert_cave/Meshes/Cart/SM_cart_01");
	const TCHAR* CartB = TEXT("/Game/Desert_cave/Meshes/Cart/SM_cart_02");
	const TCHAR* Flag = TEXT("/Game/Kingdom_Capital/Meshes/Flags/SM_flag_01");
	const TCHAR* Tent = TEXT("/Game/Cave_Camp/Meshes/Props_02/SM_tent_01");
	const TCHAR* TentB = TEXT("/Game/Cave_Camp/Meshes/Props_02/SM_tent_05");
	const TCHAR* Tents = TEXT("/Game/Cave_Camp/Meshes/Props_02/SM_tent_group");
	const TCHAR* Tables = TEXT("/Game/Cave_Camp/Meshes/Props_02/SM_table_group_01");
	const TCHAR* CampCrates = TEXT("/Game/Cave_Camp/Meshes/Props_02/SM_crate_group_02");
	// The graphics pass (2026-12-05): pieces that replace drawn cylinders, cones and spheres.
	const TCHAR* FortLog = TEXT("/Game/Forest_village/Meshes/Wood_modules/SM_beam_circular");
	const TCHAR* FortRail = TEXT("/Game/Forest_village/Meshes/Kit/SM_wood_beam");
	const TCHAR* FortLantern = TEXT("/Game/Forest_village/Meshes/Lantern/SM_lantern");
	const TCHAR* FortWell = TEXT("/Game/ElderboomVillage/Meshes/SM_Old_Stone_Well_ufhoagrfa_lod0_Var1");
	const TCHAR* FortWellRoof = TEXT("/Game/ElderboomVillage/Meshes/SM_Japanese_Wooden_Well_Roof_ui2jbif_lod0");
	const TCHAR* FortCampfire = TEXT("/Game/ElderboomVillage/Meshes/SM_Campfire_uenpfeifa_lod3_Var1");
	const TCHAR* FortBarrel = TEXT("/Game/ElderboomVillage/Meshes/SM_Wooden_Barrel_uc2ichvqx_lod3");
	const TCHAR* FortStick = TEXT("/Game/ElderboomVillage/Meshes/SM_Worn_Wooden_Beam_tgmsdc0fa_lod3");
	const TCHAR* FireBig = TEXT("/Game/ElderboomVillage/Particles/NS_Fire_Medium_Smoke");
	const TCHAR* FireSmall = TEXT("/Game/ElderboomVillage/Particles/NS_Fire_Small_Simple");
	// Ma Ore's bar (2026-12-05), from the saloon pack.
	const TCHAR* BarPiece = TEXT("/Game/Scene_Saloon/Assets/MS/3D/His_Sal_Bar_Wood_Pack_01/SM_His_Sal_Bar_Wood_Pack_01_B");
	const TCHAR* BarStool = TEXT("/Game/Scene_Saloon/Assets/MS/3D/Res_Fur_Stool_Wood_Armless_01/SM_Res_Fur_Stool_Wood_Armless_01");
	const TCHAR* BarShelf = TEXT("/Game/Scene_Saloon/Assets/MS/3D/Ind_Old_Furniture_Shelf_Wood_Worn_01/SM_Ind_Old_Furniture_Shelf_Wood_Worn_01");
	const TCHAR* BarBottle = TEXT("/Game/Scene_Saloon/Assets/Custom/His_Sal_Bottle_Glass_01/SM_His_Sal_Bottle_Glass_01");
	const TCHAR* BarGlass = TEXT("/Game/Scene_Saloon/Assets/Custom/His_Sal_Glass_01/SM_His_Sal_Glass_01");

	/**
	 * Where a cabin's front is, measured from its model: BuildFort fits the cabin to a footprint and turns its +Y side to
	 * the campfire, so how far the front (roof included) reaches toward the fire is half the fitted model's depth.
	 * False when the pack is missing (the drawn box cabin is used then).
	 */
	bool CabinReach(const TCHAR* MeshPath, const FVector& Fit, float& OutReach, float& OutHalfWidth, float& OutHeight)
	{
		const FString Path(MeshPath);
		const UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *(Path + TEXT(".") + FPaths::GetBaseFilename(Path)));
		if (!Mesh)
		{
			return false;
		}
		const FVector Size = Mesh->GetBoundingBox().GetSize().ComponentMax(FVector(1.0f));
		const float Scale = FMath::Min(Fit.X / Size.X, Fit.Y / Size.Y); // as ADCCArcadeArena::Prop fits it
		OutReach = Size.Y * Scale * 0.5f;
		OutHalfWidth = Size.X * Scale * 0.5f;
		OutHeight = Size.Z * Scale;
		return true;
	}
}

FTransform ADCCArcadeClimb::TradingPostBar() const
{
	// The bar stands a metre and a half out from the Trading Post's front, across the way to the campfire. Ma Ore
	// stands between it and the cabin (SpawnTownsfolk), so both ask this one function where that is.
	const FVector C = FortCenter();
	const FVector P = C + FVector(250.0f, 1200.0f - 330.0f, 0.0f);
	const FVector ToFire = (C - P).GetSafeNormal2D();
	float Reach = 310.0f, HalfWidth = 430.0f, Height = 400.0f;
	FortTinerArt::CabinReach(FortTinerArt::Cabin1, FVector(700.0f + 160.0f, 460.0f + 160.0f, 0.0f), Reach, HalfWidth, Height);
	return FTransform(ToFire.Rotation(), P + ToFire * (Reach + 150.0f));
}

void ADCCArcadeClimb::BuildMountain()
{
	using namespace FortTinerArt;
	const FVector O = GetActorLocation();
	const FLinearColor Rock(0.32f, 0.29f, 0.26f);
	const FLinearColor Ledge(0.46f, 0.41f, 0.33f);

	// The peak: a wide lower block up to High Camp, a narrow one to the summit,
	// in the forge pack's mountain rock. No slab on top: the top of the narrow
	// block is the summit, so the last face rounds straight onto it with no
	// overhang to pull up under (Zoe, 2026-11-13: "a roof they have to clip through").
	const bool bShaft = DCCMountainRun(GetWorld());
	if (!bShaft)
	{
		// Painted since 2026-12-05: the rock skin below has gaps, and through them these showed as plain grey slabs.
		PaintTiled(Block(O + FVector(0, 0, TopZ * 0.5f), FVector(NarrowHalf * 2, NarrowHalf * 2, TopZ), Rock), CliffMat);
		PaintTiled(Block(O + FVector(0, 0, MidZ * 0.5f), FVector(WideHalf * 2, WideHalf * 2, MidZ), Rock * 0.9f), CliffMat);
	}
	else
	{
		// The same outside, hollow in the middle: four walls round a square hole, so every face climbs as before.
		auto Hollow = [this, &O](float Z0, float Z1, float Half, float Hole, const FLinearColor& Colour)
		{
			// Painted rock (2026-12-05). The clad tiles cover the outside, but wherever a wall's end or underside shows
			// (beside a mine mouth, under a band, from a camera pushed into the rock) it was a bare grey box: Zoe's
			// "giant gray blocks". Stretched rock reads far better than flat grey.
			const float H = Z1 - Z0, Zc = (Z0 + Z1) * 0.5f, Thick = Half - Hole;
			PaintTiled(Block(O + FVector((Hole + Half) * 0.5f, 0, Zc), FVector(Thick, Half * 2, H), Colour), FortTinerArt::CliffMat);
			PaintTiled(Block(O + FVector(-(Hole + Half) * 0.5f, 0, Zc), FVector(Thick, Half * 2, H), Colour), FortTinerArt::CliffMat);
			PaintTiled(Block(O + FVector(0, (Hole + Half) * 0.5f, Zc), FVector(Hole * 2, Thick, H), Colour), FortTinerArt::CliffMat);
			PaintTiled(Block(O + FVector(0, -(Hole + Half) * 0.5f, Zc), FVector(Hole * 2, Thick, H), Colour), FortTinerArt::CliffMat);
		};
		// Round the shaft, everywhere but the mine's bands (2026-11-29): BuildMine builds those slices itself, tunnels and all.
		TArray<TPair<float, float>> Spans = { { JunctionHeight, MidZ }, { MidZ, TopZ } };
		for (const FMineCorridor& C : MineCorridors())
		{
			TArray<TPair<float, float>> Cut;
			for (const TPair<float, float>& S : Spans)
			{
				if (C.BandMax <= S.Key || C.BandMin >= S.Value) { Cut.Add(S); continue; }
				if (C.BandMin > S.Key) { Cut.Add({ S.Key, C.BandMin }); }
				if (C.BandMax < S.Value) { Cut.Add({ C.BandMax, S.Value }); }
			}
			Spans = MoveTemp(Cut);
		}
		for (const TPair<float, float>& S : Spans)
		{
			const bool bUpper = S.Key >= MidZ - 1.0f;
			Hollow(S.Key, S.Value, bUpper ? NarrowHalf : WideHalf, ShaftHalf, bUpper ? Rock : Rock * 0.9f);
		}
		Hollow(0.0f, JunctionHeight, WideHalf, JunctionHalf, Rock * 0.9f);
		// The summit deck (2026-11-30, Zoe: "a slightly raised platform at the top... so that players who reach the top via
		// the elevator don't get covered in lava"): a low collar round the shaft mouth, one step up from the cage floor.
		// The lava skin on the summit stops at its edge and sits below its top, and the deck counts as safe (TickLava).
		Hollow(TopZ, TopZ + SummitDeckHeight, SummitDeckHalf, ShaftHalf, Ledge);
		BuildMine();
		// The Junction: a floor, its light, and what is (not yet) below.
		PaintTiled(Block(O + FVector(0, 0, -10), FVector(JunctionHalf * 2, JunctionHalf * 2, 20), Ledge), CliffMat);
		Light(O + FVector(0, 0, JunctionHeight - 120), FLinearColor(1.0f, 0.55f, 0.25f), 9000.0f, 2400.0f);
		Sign(O + FVector(JunctionHalf - 20, 0, 420), 180.0f, TEXT("THE JUNCTION"), FColor(255, 214, 120), 40.0f);
		Sign(O + FVector(JunctionHalf - 20, 0, 350), 180.0f, TEXT("The stairs to the Center: stand on the plate."), FColor(235, 230, 220), 18.0f);
		Sign(O + FVector(-JunctionHalf + 20, 0, 420), 0.0f, TEXT("THE CAGE  -  DOWN SHUT, UP OPEN"), FColor(255, 150, 120), 28.0f);
		// Work lights down the shaft, so the ride is not in the dark.
		for (float Z = JunctionHeight + 1500.0f; Z < TopZ - 500.0f; Z += 3000.0f)
		{
			Light(O + FVector(ShaftHalf - 30.0f, 0, Z), FLinearColor(1.0f, 0.8f, 0.5f), 2500.0f, 1400.0f);
		}
	}

	// Rock skin: 3 m tiles of cliff rock over every face and top, so the texture
	// repeats at rock scale instead of one image stretched over a 24 m face.
	// Paper-thin and collision-free, a centimetre proud of the wall: climbing
	// never touches them.
	auto Clad = [this, &O](const FVector& Center, const FVector& Size)
	{
		if (AActor* Tile = Block(Center, Size, FLinearColor(0.4f, 0.37f, 0.33f), 0.0f, false))
		{
			PaintTiled(Tile, CliffMat);
		}
	};
	for (int32 Face = 0; Face < 4; ++Face)
	{
		const FVector N = FaceNormal(Face), T = FaceAlong(Face);
		struct FBand { float Half; float Z0; float Z1; };
		for (const FBand& Band : { FBand{ WideHalf, 0.0f, MidZ }, FBand{ NarrowHalf, MidZ, TopZ } })
		{
			const int32 Across = FMath::CeilToInt(Band.Half * 2.0f / 600.0f);
			const float TileW = Band.Half * 2.0f / Across;
			for (float Z = Band.Z0; Z < Band.Z1 - 1.0f; Z += 600.0f)
			{
				const float TileH = FMath::Min(600.0f, Band.Z1 - Z);
				for (int32 i = 0; i < Across; ++i)
				{
					const float Lateral = -Band.Half + TileW * (i + 0.5f);
					if (bShaft && PortalOverlaps(Face, Z, Z + TileH, Lateral - TileW * 0.5f, Lateral + TileW * 0.5f))
					{
						continue; // a mine gate's mouth
					}
					const FVector Center = O + N * (Band.Half + 1.0f) + T * Lateral + FVector(0, 0, Z + TileH * 0.5f);
					Clad(Center, FVector(N.X != 0 ? 2.0f : TileW, N.Y != 0 ? 2.0f : TileW, TileH));
				}
			}
		}
	}
	// Flat tops, tiled to fit their rectangle exactly (2026-12-03). They used fixed 400/350 tiles from the -X/-Y corner,
	// which do not divide the rock's width, so the last row ran 2-2.5 m past the +X and +Y edges: the "overhanging edges
	// near the top" Zoe saw.
	auto TileRect = [&](float X0, float X1, float Y0, float Y1, float Z, float Step, TFunctionRef<bool(float, float, float, float)> Skip)
	{
		const int32 NX = FMath::Max(1, FMath::RoundToInt((X1 - X0) / Step)), NY = FMath::Max(1, FMath::RoundToInt((Y1 - Y0) / Step));
		const float W = (X1 - X0) / NX, D = (Y1 - Y0) / NY;
		for (int32 i = 0; i < NX; ++i)
		{
			for (int32 j = 0; j < NY; ++j)
			{
				const float CX = X0 + W * (i + 0.5f), CY = Y0 + D * (j + 0.5f);
				if (!Skip(CX, CY, W, D))
				{
					Clad(O + FVector(CX, CY, Z), FVector(W, D, 2));
				}
			}
		}
	};
	auto Never = [](float, float, float, float) { return false; };
	// High Camp's shelf: the ring between the narrow peak and the wide block, as four strips.
	TileRect(NarrowHalf, WideHalf, -WideHalf, WideHalf, MidZ + 1.0f, 400.0f, Never);
	TileRect(-WideHalf, -NarrowHalf, -WideHalf, WideHalf, MidZ + 1.0f, 400.0f, Never);
	TileRect(-NarrowHalf, NarrowHalf, NarrowHalf, WideHalf, MidZ + 1.0f, 400.0f, Never);
	TileRect(-NarrowHalf, NarrowHalf, -WideHalf, -NarrowHalf, MidZ + 1.0f, 400.0f, Never);
	// The summit, minus the shaft's mouth (the elevator car is the floor there).
	TileRect(-NarrowHalf, NarrowHalf, -NarrowHalf, NarrowHalf, TopZ + 1.0f, 350.0f, [&](float CX, float CY, float W, float D)
	{
		return bShaft && FMath::Abs(CX) - W * 0.5f < ShaftHalf && FMath::Abs(CY) - D * 0.5f < ShaftHalf;
	});

	// Ledges are rounded rock outcrops (2026-11-13). What you stand on is a hidden
	// flat slab inside each rock, so landing, resting and the climb's mantle stay
	// exact while the rock shape is free to bulge. The express face gets one every
	// 12 m; the switchbacks one every 6 m, staggered so a dropped climber always
	// has one close below.
	const TCHAR* Outcrops[] = { RockA, RockB, RockPile };
	for (int32 Face = 0; Face < 4; ++Face)
	{
		const FVector N = FaceNormal(Face), T = FaceAlong(Face);
		const TArray<float> Heights = LedgeHeights(Face);
		for (int32 k = 0; k < Heights.Num(); ++k)
		{
			const float Z = Heights[k];
			if (bShaft && PortalOverlaps(Face, Z - 400.0f, Z + 400.0f, -1300.0f, 1300.0f))
			{
				continue; // the gate's pad is the ledge here
			}
			const float Lateral = ((k % 3) - 1) * 300.0f;
			const FVector Center = O + N * (HalfWidthAt(Z) + 200.0f) + T * Lateral + FVector(0, 0, Z - 20.0f);
			// As deep as the boulder, so a climber meets its underside where they can
			// see it, then crawls out, around and over (ADCCCharacterBase::BeginLedgeCrawl).
			// 4.2 m deep since 2026-11-13 (was 3.2): a longer, harder crawl out and over.
			// Bigger again (2026-11-13): 5.6 m deep, 9 m wide.
			// The slab is what you stand on. It used to be hidden, and the decorative rock
			// did not cover it, so climbers met a stump they could not see (2026-11-19).
			if (AActor* Slab = Block(Center + N * 70.0f + FVector(0, 0, -80.0f), FVector(N.X != 0 ? 560 : 900, N.Y != 0 ? 560 : 900, 200), Ledge))
			{
				PaintTiled(Slab, CliffMat);
			}
			// Was HalfWidth+150 and Fit (640, 980, 260) with bStretch, which pancaked the rock into a dirt band
			// floating off the face. Uniform height, sunk into the wall. Collision slab above is unchanged.
			const FVector RockBase = O + N * (HalfWidthAt(Z) + 20.0f) + T * Lateral + FVector(0, 0, Z - 90.0f);
			UE_LOG(LogTemp, Log, TEXT("[DCC Slab] face %d ledge z=%.0f was floating at +150 stretch (640,980,260), now sunk at %s height 320"),
				Face, Z, *RockBase.ToString());
			if (!Prop(Outcrops[(Face + k) % 3], RockBase, N.Rotation().Yaw + (k % 2) * 180.0f, FVector(0, 0, 320), false, false))
			{
				// No rock pack installed: show the slab so the ledge is still visible.
				Shape(TEXT("Sphere"), Center + FVector(0, 0, -40), FVector(N.X != 0 ? 340 : 660, N.Y != 0 ? 340 : 660, 150), Ledge, FRotator::ZeroRotator, false);
			}
		}
	}

	BuildStrands();

	// Overhangs (2026-11-13: "more pronounced, so the mountain is harder to climb").
	// One between every pair of ledges: a 5 m wide wedge of rock jutting 1.6 m out,
	// its underside and top both steep. Unlike a ledge it cannot be crawled over
	// (BeginLedgeCrawl needs a flat top), so a climber under it has to traverse
	// sideways around it - slower, and on stamina. Placed off-centre from the ledge
	// line so the route zigzags.
	for (int32 Face = 0; Face < 4; ++Face)
	{
		const FVector N = FaceNormal(Face), T = FaceAlong(Face);
		const TArray<float> Heights = LedgeHeights(Face);
		for (int32 k = 0; k + 1 < Heights.Num(); ++k)
		{
			const float Z = (Heights[k] + Heights[k + 1]) * 0.5f;
			if (FMath::Abs(Z - MidZ) < 500.0f || Z > TopZ - 600.0f)
			{
				continue;
			}
			const float Half = HalfWidthAt(Z);
			const float Lateral = FMath::Fmod(Face * 173.0f + k * 397.0f, FMath::Max(1.0f, (Half - 300.0f) * 2.0f)) - (Half - 300.0f);
			if (bShaft && PortalOverlaps(Face, Z - 400.0f, Z + 300.0f, Lateral - 450.0f, Lateral + 450.0f))
			{
				continue;
			}
			const FVector Center = O + N * (Half + 70.0f) + T * Lateral + FVector(0, 0, Z);
			// The wedge: a block whose long side runs along the face, rolled 45 degrees
			// about that axis, so both faces you could meet are slopes, not a floor or a roof.
			// 2.2 m square rolled 45 degrees: juts 1.6 m and leaves 2.4 m over the ledge below, room to stand.
			if (AActor* Jut = Shape(TEXT("Cube"), Center + N * 20.0f, FVector(720, 220, 220), Ledge, FRotator(0.0f, T.Rotation().Yaw, 45.0f), true))
			{
				PaintTiled(Jut, CliffMat);
			}
			// Was a stretched pancake with nothing under it. Uniform rock, plus a second rock holding it up.
			const FVector Over = Center + N * -30.0f - FVector(0, 0, 40.0f);
			UE_LOG(LogTemp, Log, TEXT("[DCC Slab] face %d overhang z=%.0f was stretch (740,740,420) with no support at %s"), Face, Z, *Over.ToString());
			Prop(Outcrops[(Face + k + 1) % 3], Over, N.Rotation().Yaw + 90.0f, FVector(0, 0, 380), false, false);
			Prop(Outcrops[(Face + k) % 3], Center - FVector(0, 0, 220.0f), N.Rotation().Yaw, FVector(0, 0, 240), false, false);
		}
	}

	// Ice: pale patches on the rock face, no collision of their own.
	for (const FIce& Ice : IcePatches())
	{
		const FVector N = FaceNormal(Ice.Face), T = FaceAlong(Ice.Face);
		const float MidHeight = (Ice.ZMin + Ice.ZMax) * 0.5f;
		// A flattened sphere half sunk into the rock and painted with real ice, so it
		// reads as a glaze with soft edges rather than a blank panel (Zoe, 2026-11-13).
		const FVector Center = O + N * HalfWidthAt(MidHeight) + T * Ice.Lateral + FVector(0, 0, MidHeight);
		const FVector Size(N.X != 0 ? 40 : Ice.Width * 1.15f, N.Y != 0 ? 40 : Ice.Width * 1.15f, (Ice.ZMax - Ice.ZMin) * 1.1f);
		if (AActor* Glaze = Shape(TEXT("Sphere"), Center, Size, FLinearColor(0.75f, 0.92f, 1.0f), FRotator::ZeroRotator, false))
		{
			Paint(Glaze, TEXT("/Game/Ice_Station/Materials/Ice/MI_ice_01"));
		}
	}

	// High Camp: the shelf where the mountain narrows. Tents and supplies in its
	// corners, a flag and the sign on the fort side.
	const float Shelf = (WideHalf + NarrowHalf) * 0.5f; // the middle of High Camp's shelf
	Prop(Tent, O + FVector(Shelf, Shelf, MidZ), 225.0f, FVector(320, 320, 0), true);
	Prop(TentB, O + FVector(-Shelf, -Shelf, MidZ), 45.0f, FVector(320, 320, 0), true);
	Prop(Barrels, O + FVector(-Shelf, Shelf, MidZ), 0.0f, FVector(0, 0, 130), true);
	Prop(CampCrates, O + FVector(Shelf, -Shelf, MidZ), 30.0f, FVector(0, 0, 130), true);
	Shape(TEXT("Cylinder"), O + FVector(Shelf, 300, MidZ + 200), FVector(14, 14, 400), FLinearColor(0.85f, 0.85f, 0.85f), FRotator::ZeroRotator, false);
	Block(O + FVector(Shelf, 230, MidZ + 360), FVector(6, 130, 80), FLinearColor(1.0f, 0.55f, 0.1f), 0.0f, false);
	Sign(O + FVector(WideHalf + 10, 0, MidZ + 160), 0.0f, TEXT("HIGH CAMP  11,560 FT"), FColor(255, 214, 140), 40.0f);
	Sign(O + FVector(WideHalf + 10, 0, MidZ + 110), 0.0f, TEXT("Checkpoint. Fall above here and you come back here."), FColor(235, 230, 220), 16.0f);

	// The summit: the top of the peak itself, with a cairn, a brazier, the flag and its sign.
	Prop(RockPile, O + FVector(220, 220, TopZ), 30.0f, FVector(0, 0, 140), true);
	Prop(Brazier, O + FVector(-260, -260, TopZ), 0.0f, FVector(0, 0, 120), true);
	Light(O + FVector(-260, -260, TopZ + 180), FLinearColor(1.0f, 0.6f, 0.25f), 6000.0f, 900.0f);
	Shape(TEXT("Cylinder"), O + FVector(0, 0, TopZ + 300), FVector(24, 24, 600), FLinearColor(0.9f, 0.9f, 0.9f), FRotator::ZeroRotator, false);
	Block(O + FVector(80, 0, TopZ + 520), FVector(140, 10, 90), FLinearColor(0.9f, 0.2f, 0.2f), 0.0f, false);
	// A small plaque on the cairn, turned to face the cage where everyone gathers, not a billboard in the middle of the
	// peak (2026-12-03, Zoe: "IRL the signs would be placed occasionally, and strategically").
	Sign(O + FVector(430, 150, TopZ + 150), 200.0f, TEXT("SUMMIT  14,115 FT"), FColor(255, 245, 225), 30.0f);
	Light(O + FVector(0, 0, TopZ + 700), FLinearColor(1.0f, 0.9f, 0.6f), 9000.0f, 4000.0f);

	// Boulders at the foot of the four corners, scree around the base.
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector Corner(i % 2 ? WideHalf + 150.0f : -WideHalf - 150.0f, i / 2 ? WideHalf + 150.0f : -WideHalf - 150.0f, 0.0f);
		Prop(i % 2 ? RockA : RockB, O + Corner, i * 77.0f, FVector(0, 0, 700), true, false);
	}
	FRandomStream Scree(14115);
	for (int32 i = 0; i < 40; ++i)
	{
		const float A = Scree.FRandRange(0.0f, 2.0f * PI);
		const float R = Scree.FRandRange(WideHalf + 300.0f, WideHalf + 1100.0f);
		Prop(i % 2 ? SmallRockA : SmallRockB, O + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 0), Scree.FRandRange(0, 360), FVector(0, 0, Scree.FRandRange(40, 120)), true);
	}

	// The trail from the fort gate to the foot of the rock, and the route board.
	// It stops at the fort's own yard (12 m short of the fort's middle). It used to run on to the campfire at the same
	// height as the yard's soil, and the two flickered through each other all the way in from the gate (2026-12-05).
	constexpr float TrailLength = 3400.0f - 1200.0f;
	for (int32 Step = 0; Step < 6; ++Step)
	{
		Paint(Block(O + FVector(WideHalf + (Step + 0.5f) * (TrailLength / 6.0f), 0, 1), FVector(TrailLength / 6.0f, 360, 4), FLinearColor(0.42f, 0.32f, 0.2f)), TEXT("/Game/Dam_city/Materials/Tiled_materials/MI_soil"));
	}
	// Footpaths in from the meadow (2026-12-06, Zoe: "dirt paths into the camp"): two worn tracks that wander in from the
	// north and south and meet the trail outside the gate, a little lower than it so the two never share a plane, with
	// stones kicked to their edges.
	{
		const FVector Gate = FortCenter() - O - FVector(1200.0f + 300.0f, 0, 0);
		FRandomStream Track(1860);
		for (const float SideY : { -1.0f, 1.0f })
		{
			FVector P = Gate + FVector(0, SideY * 200.0f, 0);
			float Heading = SideY * 105.0f; // out to the side along the front wall, bending away from it
			for (int32 Seg = 0; Seg < 9; ++Seg)
			{
				const FVector Dir = FRotator(0, Heading, 0).Vector();
				const float Len = 380.0f;
				const FVector Mid = P + Dir * Len * 0.5f;
				Paint(Block(O + FVector(Mid.X, Mid.Y, -1), FVector(Len + 60.0f, 240.0f - Seg * 8.0f, 4), FLinearColor(0.42f, 0.32f, 0.2f), Heading),
					TEXT("/Game/Dam_city/Materials/Tiled_materials/MI_soil"));
				for (const float Edge : { -1.0f, 1.0f })
				{
					if (Track.FRand() < 0.6f)
					{
						const FVector Across(-Dir.Y, Dir.X, 0.0f);
						Prop(Track.FRand() < 0.5f ? SmallRockA : SmallRockB, O + Mid + Across * Edge * Track.FRandRange(135.0f, 175.0f) + Dir * Track.FRandRange(-150.0f, 150.0f),
							Track.FRandRange(0, 360), FVector(0, 0, Track.FRandRange(14, 30)));
					}
				}
				P += Dir * Len;
				Heading += SideY * Track.FRandRange(-4.0f, 12.0f);
			}
		}
	}
	// The Fourteener sign and its route board belong to the old climbing game. A Mountain run does not show them
	// (2026-12-03, Zoe: remove the extra signs in front of the mountain; keep High Camp and the summit).
	if (!DCCMountainRun(GetWorld()))
	{
		// Faces the fort (+X), where everyone arrives; it used to face the rock (Zoe, 2026-11-13).
		Sign(O + FVector(WideHalf + 600, 0, 340), 0.0f, TEXT("FOURTEENER  ->  SUMMIT 14,115 FT"), FColor(220, 235, 255), 50.0f);
		const float Board = WideHalf + 350.0f;
		Paint(Block(O + FVector(Board - 15, -520, 200), FVector(20, 620, 300), FLinearColor(0.3f, 0.19f, 0.1f)), TEXT("/Game/Beach_house/Material/MI_wood_exterior"));
		Sign(O + FVector(Board, -520, 320), 0.0f, TEXT("THE ROUTES"), FColor(255, 214, 140), 34.0f, false);
		Sign(O + FVector(Board, -520, 280), 0.0f, TEXT("EXPRESS (this face): ledges every 12 m, double rockfall"), FColor(255, 160, 140), 13.0f, false);
		Sign(O + FVector(Board, -520, 255), 0.0f, TEXT("SWITCHBACKS (other faces): ledges every 6 m, watch the ice"), FColor(170, 220, 255), 13.0f, false);
		Sign(O + FVector(Board, -520, 225), 0.0f, TEXT("Equip Climbing. HOLD left mouse to climb, let go to drop."), FColor(235, 230, 220), 13.0f, false);
		Sign(O + FVector(Board, -520, 200), 0.0f, TEXT("Chests on the ledges hold climbing gear. Tools go on your belt: press their number."), FColor(235, 230, 220), 13.0f, false);
		Sign(O + FVector(Board, -520, 175), 0.0f, TEXT("Rope in a friend from above. Rest together to pitch a camp."), FColor(235, 230, 220), 13.0f, false);
		Sign(O + FVector(Board, -520, 150), 0.0f, TEXT("Other crews are on the rock. A rope helps. A shove knocks you off."), FColor(235, 230, 220), 13.0f, false);
		Sign(O + FVector(Board, -520, 125), 0.0f, TEXT("Shoot the birds. A shot or a hit makes another crawler lose the wall."), FColor(235, 230, 220), 13.0f, false);
	}
	Prop(CartA, O + FVector(WideHalf + 900, 420, 0), 15.0f, FVector(0, 0, 160), true);

	// The wider world: a mountain range on three sides, a forest across the meadow.
	// Each range mountain is placed twice, the second turned half round (2026-12-05). SM_mountain is a one-sided shell,
	// open at the back, so from the climb you saw straight through it; the plain grey boxes that used to fill it stood out
	// of its slopes, and those were Zoe's "giant gray blocks" (screenshot at 10,072 ft). Two shells back to back close
	// each other.
	// The "ribbons in the sky" (2026-12-06, Zoe: "the mountains are still an issue ... clipping? not loading?"). Measured
	// (vertex heights in bands): SM_mountain is not a mountain but a tilted sheet. Its foot runs along local -X and its crest
	// along +X, 33 km further on, so it leans hard one way. Placed twice back to back, one copy always leaned out over the
	// meadow and you saw its underside hanging in the sky. Now one copy each, turned so it rises AWAY from the meadow: from
	// anywhere on the mountain you look at its face, foot near and crest far.
	auto Range = [&](const TCHAR* Mesh, const FVector& Base, float /*OldYaw*/, float Height)
	{
		const float Away = FMath::RadiansToDegrees(FMath::Atan2(Base.Y, Base.X));
		Prop(Mesh, O + Base, Away, FVector(0, 0, Height));
	};
	// The ranges stood on nothing (2026-12-06, Zoe: from High Camp they looked like floating islands). The meadow is 220 x
	// 170 m and they stand 200-300 m out, so their cut-off bases and undersides hung over empty haze. Now a valley floor
	// runs out to 4 km (at 750 m its edge drew a hard green horizon; the haze hides it this far), as a ring round the meadow so it never crosses the mine or the
	// cavern under the peak, and each range sinks 15 m into it.
	{
		const FLinearColor Valley(0.21f, 0.28f, 0.17f);
		constexpr float Out = 400000.0f, MeadowX = 10500.0f, MeadowY = 8000.0f, Z = -70.0f, Thick = 40.0f; // top at -50, under the meadow's -40
		Block(O + FVector(0, (Out + MeadowY) * 0.5f, Z), FVector(Out * 2, Out - MeadowY, Thick), Valley);
		Block(O + FVector(0, -(Out + MeadowY) * 0.5f, Z), FVector(Out * 2, Out - MeadowY, Thick), Valley);
		// Edge to edge with the long strips, never overlapping them: two tops in one plane flicker.
		Block(O + FVector((Out + MeadowX) * 0.5f, 0, Z), FVector(Out - MeadowX, MeadowY * 2, Thick), Valley);
		Block(O + FVector(-(Out + MeadowX) * 0.5f, 0, Z), FVector(Out - MeadowX, MeadowY * 2, Thick), Valley);
	}
	Range(RangeA, FVector(-30000, 0, -1500), 0.0f, 16000.0f);
	Range(RangeB, FVector(-20000, 25000, -1500), 60.0f, 12000.0f);
	Range(RangeA, FVector(-18000, -26000, -1500), 140.0f, 13000.0f);
	Range(RangeB, FVector(12000, -30000, -1500), 200.0f, 10000.0f);
	Range(RangeA, FVector(15000, 29000, -1500), 300.0f, 11000.0f);

	FRandomStream Woods(1859);
	int32 Placed = 0;
	for (int32 Tries = 0; Tries < 600 && Placed < 120; ++Tries)
	{
		const FVector P(Woods.FRandRange(-10500.0f, 10500.0f), Woods.FRandRange(-8000.0f, 8000.0f), 0.0f);
		const FVector Fort = FortCenter() - O;
		const bool bNearMountain = FMath::Abs(P.X) < WideHalf + 1100.0f && FMath::Abs(P.Y) < WideHalf + 1100.0f;
		const bool bNearFort = FMath::Abs(P.X - Fort.X) < 2100.0f && FMath::Abs(P.Y) < 2000.0f;
		const bool bOnTrail = P.X > WideHalf && P.X < Fort.X && FMath::Abs(P.Y) < 700.0f;
		const bool bInRiver = FMath::Abs(P.X - MeadowRiverX(P.Y)) < 650.0f; // the river and its banks (2026-12-07)
		const bool bAtCamp = FVector::Dist2D(P, EvacCamp() - O) < 1100.0f;
		if (bNearMountain || bNearFort || bOnTrail || bInRiver || bAtCamp)
		{
			continue;
		}
		const int32 Kind = Woods.RandRange(0, 9);
		const TCHAR* Mesh = Kind < 5 ? PineA : Kind < 8 ? PineB : Kind < 9 ? Tree : Bush;
		const float Height = Mesh == Bush ? Woods.FRandRange(120, 220) : Woods.FRandRange(1000, 1800);
		Prop(Mesh, O + P, Woods.FRandRange(0, 360), FVector(0, 0, Height), Mesh != Bush);
		++Placed;
	}
	// The meadow's grass and flowers are KiteDemo's now, instanced (BuildMeadow); the Viking grass props are gone.
}

void ADCCArcadeClimb::BuildFort()
{
	// Fort Tiner: a log palisade with its gate toward the peak, two watchtowers,
	// three cabins, a campfire, a flag and a goat. All local, all cosmetic, built
	// from engine shapes so it needs no imported art.
	const FVector C = FortCenter();
	const float Half = 1200.0f;
	const FLinearColor Log(0.36f, 0.22f, 0.11f), DarkLog(0.22f, 0.13f, 0.07f);
	const FLinearColor Dirt(0.45f, 0.34f, 0.21f), Roof(0.3f, 0.1f, 0.08f);

	// Texture pass (2026-11-16): packed soil in 4 m tiles, so the texture keeps its scale (one 24 m block smeared it).
	for (int32 TX = 0; TX < 6; ++TX)
	{
		for (int32 TY = 0; TY < 6; ++TY)
		{
			Paint(Block(C + FVector(-Half + 200.0f + TX * 400.0f, -Half + 200.0f + TY * 400.0f, 1), FVector(400, 400, 4), Dirt), TEXT("/Game/Dam_city/Materials/Tiled_materials/MI_soil"));
		}
	}

	// The palisade, with a gap for the gate on the side facing the peak (-X). Graphics pass (2026-12-05): real round
	// logs from the forest village, shoulder to shoulder, with a rail along the inside; it was bark-painted cylinders
	// with gaps between them and orange cones on top. The drawn version stays as the fallback if the pack is missing.
	using namespace FortTinerArt;
	for (int32 SideIndex = 0; SideIndex < 4; ++SideIndex)
	{
		const float Step = 62.0f;
		for (float T = -Half; T <= Half + 1.0f; T += Step)
		{
			FVector P = SideIndex == 0 ? FVector(-Half, T, 0) : SideIndex == 1 ? FVector(Half, T, 0)
				: SideIndex == 2 ? FVector(T, -Half, 0) : FVector(T, Half, 0);
			if (SideIndex == 0 && FMath::Abs(T) < 350.0f)
			{
				continue; // the gate
			}
			const float H = 400.0f + 35.0f * FMath::Sin(T * 0.37f + SideIndex) + 15.0f * FMath::Sin(T * 1.7f);
			// In bark: the beam's own wood went flat tan when stretched to a log's girth (first after-shots, 2026-12-05).
			if (AActor* PalisadeLog = Prop(FortLog, C + P, FMath::Fmod(T * 7.3f + SideIndex * 50.0f, 360.0f), FVector(66, 66, H), true, true))
			{
				Paint(PalisadeLog, TEXT("/Game/Ancient_civilization/Materials/MI_tree_bark"));
			}
			else
			{
				Paint(Shape(TEXT("Cylinder"), C + P + FVector(0, 0, H * 0.5f), FVector(70, 70, H), Log), TEXT("/Game/Ancient_civilization/Materials/MI_tree_bark"));
			}
		}
		// The rail that binds the logs, on the inside face, in lengths that overlap.
		const FVector Inward = SideIndex == 0 ? FVector(1, 0, 0) : SideIndex == 1 ? FVector(-1, 0, 0) : SideIndex == 2 ? FVector(0, 1, 0) : FVector(0, -1, 0);
		for (float T = -Half + 250.0f; T < Half; T += 480.0f)
		{
			if (SideIndex == 0 && FMath::Abs(T) < 600.0f)
			{
				continue; // either side of the gate
			}
			const FVector Along = SideIndex < 2 ? FVector(0, T, 0) : FVector(T, 0, 0);
			const FVector Edge = SideIndex == 0 ? FVector(-Half, 0, 0) : SideIndex == 1 ? FVector(Half, 0, 0) : SideIndex == 2 ? FVector(0, -Half, 0) : FVector(0, Half, 0);
			Prop(FortRail, C + Edge + Along + Inward * 46.0f + FVector(0, 0, 290), SideIndex < 2 ? 90.0f : 0.0f, FVector(520, 26, 30), false, true);
		}
	}

	// The gate: two tall posts, a crossbeam, and the town's name.
	for (const float Y : { -380.0f, 380.0f })
	{
		if (AActor* Post = Prop(FortLog, C + FVector(-Half, Y, 0), Y * 0.3f, FVector(95, 95, 640), true, true))
		{
			Paint(Post, TEXT("/Game/Ancient_civilization/Materials/MI_tree_bark"));
		}
		else
		{
			Paint(Shape(TEXT("Cylinder"), C + FVector(-Half, Y, 300), FVector(90, 90, 600), DarkLog), TEXT("/Game/Ancient_civilization/Materials/MI_tree_bark"));
		}
	}
	if (!Prop(FortRail, C + FVector(-Half, 0, 525), 90.0f, FVector(880, 60, 70), true, true))
	{
		Paint(Block(C + FVector(-Half, 0, 560), FVector(60, 860, 70), Log), TEXT("/Game/Beach_house/Material/MI_wood_exterior"));
	}
	// The gate sign faces into the fort, where everyone spawns (2026-11-13). The old outward-facing
	// copy showed through backwards from inside, so it is gone.
	Sign(C + FVector(-Half + 10, 0, 760), 0.0f, TEXT("FORT TINER"), FColor(255, 214, 140), 60.0f);
	Sign(C + FVector(-Half + 10, 0, 700), 0.0f, TEXT("est. 1859   pop. 6 (and a goat)"), FColor(235, 220, 200), 20.0f);
	// The inside of the gate, for crawlers setting out from the campfire. Sign text
	// shows mirrored from behind, so the outward ones need a board between them and
	// these.
	Paint(Block(C + FVector(-Half + 10, 0, 520), FVector(16, 700, 200), FLinearColor(0.3f, 0.19f, 0.1f), 0.0f, false), TEXT("/Game/Beach_house/Material/MI_wood_exterior"));
	// (TO THE SUMMIT / "Rest on the ledges" hung on the gate under FORT TINER; removed 2026-12-03 as clutter. The
	// mountain is the only thing out that gate.)

	// Watchtowers on the two front corners, with flags, and braziers at the gate.
	using namespace FortTinerArt;
	for (const float Y : { -Half, Half })
	{
		// Just OUTSIDE the camp, against the side wall by the front corner (2026-12-07, Zoe: "these stands were moved just
		// outside of the camp"). It was centred on the corner post, half over the wall; a first fix wrongly pulled it inside.
		// Outside the side wall rather than the front, so it stays clear of the footpaths that leave the gate sideways.
		const FVector T = C + FVector(-Half + 290.0f, Y + FMath::Sign(Y) * 290.0f, 0);
		if (!Prop(Tower, T, Y > 0 ? 0.0f : 180.0f, FVector(0, 0, 820), true))
		{
			for (const FVector Leg : { FVector(-90, -90, 0), FVector(90, -90, 0), FVector(-90, 90, 0), FVector(90, 90, 0) })
			{
				Shape(TEXT("Cylinder"), T + Leg + FVector(0, 0, 350), FVector(40, 40, 700), DarkLog);
			}
			Paint(Block(T + FVector(0, 0, 640), FVector(280, 280, 30), Log), TEXT("/Game/Beach_house/Material/MI_wood_exterior"));
			Shape(TEXT("Cone"), T + FVector(0, 0, 820), FVector(360, 360, 220), Roof, FRotator::ZeroRotator, false);
		}
		Prop(Flag, T + FVector(0, 0, 820), 90.0f, FVector(0, 0, 320));
		Prop(Brazier, C + FVector(-Half - 220, Y > 0 ? 470.0f : -470.0f, 0), 0.0f, FVector(0, 0, 130), true);
		Light(C + FVector(-Half - 220, Y > 0 ? 470.0f : -470.0f, 200), FLinearColor(1.0f, 0.55f, 0.2f), 5000.0f, 800.0f);
	}

	// Cabins: the trading post, the bunkhouse and the assay office.
	struct FCabin { FVector At; FVector Size; float Yaw; const TCHAR* Name; };
	const FCabin Cabins[] = {
		{ FVector(250, Half - 330, 0), FVector(700, 460, 320), 0.0f, TEXT("TRADING POST") },
		{ FVector(Half - 330, 0, 0), FVector(460, 800, 300), 0.0f, TEXT("BUNKHOUSE") },
		{ FVector(250, -Half + 330, 0), FVector(600, 460, 300), 0.0f, TEXT("ASSAY OFFICE") },
	};
	int32 CabinIndex = 0;
	for (const FCabin& Cabin : Cabins)
	{
		const FVector P = C + Cabin.At;
		const FVector ToFireDir = (C - P).GetSafeNormal2D();
		// A real log cabin from the Viking pack, facing the fire; the old box
		// cabin only if the pack is missing.
		const TCHAR* CabinMesh = CabinIndex++ % 2 ? Cabin2 : Cabin1;
		const FVector CabinFit(Cabin.Size.X + 160, Cabin.Size.Y + 160, 0);
		if (Prop(CabinMesh, P, ToFireDir.Rotation().Yaw - 90.0f, CabinFit, true))
		{
			// The name stands on its own signpost at a front corner, clear of the cabin (2026-12-05, Zoe: "a sign in the
			// fort tiner base camp that intersects with the building it's describing"). It hung at a guessed distance from
			// the cabin's middle, which was inside the roof; the front is measured from the model now.
			float Reach = 310.0f, HalfWidth = 400.0f, Height = 400.0f;
			CabinReach(CabinMesh, CabinFit, Reach, HalfWidth, Height);
			const float SignYaw = ToFireDir.Rotation().Yaw;
			const FVector Side(-ToFireDir.Y, ToFireDir.X, 0.0f);
			const FVector PostFoot = P + ToFireDir * (Reach + 45.0f) + Side * (HalfWidth * 0.62f);
			const float BoardHalf = FCString::Strlen(Cabin.Name) * 30.0f * 0.3f + 22.0f;
			for (const float Along : { -BoardHalf - 10.0f, BoardHalf + 10.0f })
			{
				if (!Prop(FortStick, PostFoot + Side * Along, 0.0f, FVector(12, 12, 285), false, true))
				{
					Shape(TEXT("Cylinder"), PostFoot + Side * Along + FVector(0, 0, 142), FVector(12, 12, 285), DarkLog, FRotator::ZeroRotator, false);
				}
			}
			Sign(PostFoot + ToFireDir * 8.0f + FVector(0, 0, 250), SignYaw, Cabin.Name, FColor(255, 225, 170), 30.0f);
			continue;
		}
		Block(P + FVector(0, 0, Cabin.Size.Z * 0.5f), Cabin.Size, Log);
		// A pitched roof from two tilted slabs along the cabin's long side.
		const bool bLongX = Cabin.Size.X >= Cabin.Size.Y;
		const float Span = bLongX ? Cabin.Size.Y : Cabin.Size.X;
		for (const float Side : { -1.0f, 1.0f })
		{
			const FVector Offset = bLongX ? FVector(0, Side * Span * 0.25f, 0) : FVector(Side * Span * 0.25f, 0, 0);
			const FRotator Tilt = bLongX ? FRotator(0, 0, -Side * 28.0f) : FRotator(Side * 28.0f, 0, 0);
			const FVector Size = bLongX ? FVector(Cabin.Size.X + 60, Span * 0.62f, 24) : FVector(Span * 0.62f, Cabin.Size.Y + 60, 24);
			Shape(TEXT("Cube"), P + Offset + FVector(0, 0, Cabin.Size.Z + Span * 0.13f), Size, Roof, Tilt);
		}
		// A door facing the campfire, and the name over it.
		const FVector ToFire = (C - P).GetSafeNormal2D();
		const FVector DoorAt = P + FVector(ToFire.X * Cabin.Size.X * 0.5f, ToFire.Y * Cabin.Size.Y * 0.5f, 110);
		Block(DoorAt, FVector(FMath::Abs(ToFire.X) > 0.5f ? 12 : 120, FMath::Abs(ToFire.Y) > 0.5f ? 12 : 120, 220), DarkLog, 0.0f, false);
		const float SignYaw = ToFire.Rotation().Yaw;
		Sign(DoorAt + ToFire * 20.0f + FVector(0, 0, 170), SignYaw, Cabin.Name, FColor(255, 225, 170), 30.0f);
	}

	// Ma Ore's bar (2026-12-05, Zoe: the shop "could just be an npc sitting behind a bar offering to sell you things").
	// It was a gold pad at the Trading Post's door that opened the counter when you stepped on it (2026-11-15). Now Ma Ore
	// keeps a saloon bar out front: press E on her and choose Shop (ADCCCharacterBase::BuildNPCInteractionOptions).
	{
		const FTransform Bar = TradingPostBar();
		const FVector At = Bar.GetLocation();
		const FVector Out = Bar.GetRotation().GetForwardVector(); // toward the campfire, the customers' side
		const FVector Side(-Out.Y, Out.X, 0.0f);
		const float Yaw = Side.Rotation().Yaw;
		bool bReal = true;
		for (const float Along : { -150.0f, 0.0f, 150.0f })
		{
			bReal = Prop(BarPiece, At + Side * Along, Yaw, FVector::ZeroVector, true) != nullptr && bReal;
		}
		if (!bReal)
		{
			Paint(Block(At + FVector(0, 0, 53), FVector(70, 450, 106), FLinearColor(0.36f, 0.22f, 0.11f), Out.Rotation().Yaw), TEXT("/Game/Beach_house/Material/MI_wood_exterior"));
		}
		// Three stools on the customers' side, bottles and glasses on the top, a shelf behind her, a lantern on the end.
		for (const float Along : { -150.0f, 0.0f, 150.0f })
		{
			Prop(BarStool, At + Out * 78.0f + Side * (Along + 12.0f), Yaw + Along * 0.2f, FVector::ZeroVector, true);
		}
		const float Top = 106.0f;
		Prop(BarBottle, At + Side * -170.0f + Out * -8.0f + FVector(0, 0, Top), 20.0f, FVector::ZeroVector);
		Prop(BarBottle, At + Side * -150.0f + Out * 6.0f + FVector(0, 0, Top), 140.0f, FVector::ZeroVector);
		Prop(BarBottle, At + Side * 60.0f + Out * -10.0f + FVector(0, 0, Top), 75.0f, FVector::ZeroVector);
		Prop(BarGlass, At + Side * -120.0f + Out * 14.0f + FVector(0, 0, Top), 0.0f, FVector::ZeroVector);
		Prop(BarGlass, At + Side * 20.0f + Out * 12.0f + FVector(0, 0, Top), 0.0f, FVector::ZeroVector);
		Prop(BarGlass, At + Side * 85.0f + Out * 2.0f + FVector(0, 0, Top), 0.0f, FVector::ZeroVector);
		Prop(BarShelf, At - Out * 128.0f + Side * 150.0f, Yaw, FVector::ZeroVector, true);
		Prop(FortLantern, At + Side * 195.0f + FVector(0, 0, Top), 0.0f, FVector(0, 0, 46));
		Light(At + Side * 195.0f + FVector(0, 0, Top + 40.0f), FLinearColor(1.0f, 0.68f, 0.32f), 1800.0f, 520.0f);
		Light(At - Out * 40.0f + FVector(0, 0, 250), FLinearColor(1.0f, 0.7f, 0.35f), 2200.0f, 650.0f);
		// One small board on the bar's front: what she sells and how to ask.
		Sign(At + Out * 44.0f + FVector(0, 0, 62), Out.Rotation().Yaw, TEXT("MA ORE'S  -  SUPPLIES"), FColor(255, 214, 140), 15.0f);
	}

	// The torch rack (2026-12-05, Zoe: "we need torches available at the base camp"): a barrel of torches just inside the
	// gate, three of them burning. E takes one (ADCCArcadeClimb::TakeTorch), two to a crawler. The mine is dark. It stood
	// against the Trading Post's wall at first, where the camera ended up inside the cabin; now it is by the way out.
	{
		const FVector TorchAt = TorchRackSpot();
		if (!Prop(FortBarrel, TorchAt, 30.0f, FVector(0, 0, 100), true))
		{
			Paint(Shape(TEXT("Cylinder"), TorchAt + FVector(0, 0, 50), FVector(72, 72, 100), FLinearColor(0.3f, 0.18f, 0.09f)), TEXT("/Game/Beach_house/Material/MI_wood_exterior"));
		}
		for (int32 i = 0; i < 6; ++i)
		{
			const float A = 2.0f * PI * i / 6.0f;
			const FVector Foot = TorchAt + FVector(FMath::Cos(A) * 16.0f, FMath::Sin(A) * 16.0f, 40.0f);
			const float Tall = 105.0f + 12.0f * (i % 3);
			if (!Prop(FortStick, Foot, i * 60.0f, FVector(7, 7, Tall), false, true))
			{
				Shape(TEXT("Cylinder"), Foot + FVector(0, 0, Tall * 0.5f), FVector(7, 7, Tall), FLinearColor(0.22f, 0.13f, 0.06f), FRotator::ZeroRotator, false);
			}
			// Two burning, small (2026-12-06, Zoe: the signs overlapped "and I can't see any of it, anyways, because the
			// torches are a little too intensive"). They were three at a quarter scale, right under the sign.
			// One now, smaller again (2026-12-06 pass two: the two flames still merged into one blaze under the sign).
			if (i == 4 && !Flame(FireSmall, Foot + FVector(0, 0, Tall), 0.07f))
			{
				Shape(TEXT("Cone"), Foot + FVector(0, 0, Tall + 8.0f), FVector(9, 9, 16), FLinearColor(3.0f, 1.3f, 0.25f), FRotator::ZeroRotator, false);
			}
		}
		// A post behind it for the sign, which faces into the fort, the way crawlers walk up to it. One sign, above the
		// flames, so nothing overlaps; the light sits low and to the side so it does not wash the words out.
		const FVector PostAt = TorchAt + FVector(-70, 0, 0);
		if (!Prop(FortStick, PostAt, 0.0f, FVector(16, 16, 330), true, true))
		{
			Shape(TEXT("Cylinder"), PostAt + FVector(0, 0, 165), FVector(16, 16, 330), FLinearColor(0.22f, 0.13f, 0.06f));
		}
		Light(TorchAt + FVector(40, 90, 120), FLinearColor(1.0f, 0.55f, 0.2f), 700.0f, 420.0f);
		Sign(PostAt + FVector(12, 0, 305), 0.0f, TEXT("TORCHES  -  E TAKES ONE"), FColor(255, 214, 150), 15.0f);
	}

	// The campfire, a light that flickers, and real fire on it (graphics pass, 2026-12-05: it was two glowing cones).
	if (!Prop(FortCampfire, C, 0.0f, FVector(240, 240, 0)))
	{
		for (int32 i = 0; i < 10; ++i)
		{
			const float A = 2.0f * PI * i / 10.0f;
			if (!Prop(i % 2 ? SmallRockA : SmallRockB, C + FVector(FMath::Cos(A) * 115.0f, FMath::Sin(A) * 115.0f, 0), i * 37.0f, FVector(0, 0, 45)))
			{
				Shape(TEXT("Sphere"), C + FVector(FMath::Cos(A) * 110.0f, FMath::Sin(A) * 110.0f, 18), FVector(55, 55, 40), FLinearColor(0.35f, 0.34f, 0.33f), FRotator::ZeroRotator, false);
			}
		}
		if (!Prop(Firewood, C, 0.0f, FVector(170, 170, 0)))
		{
			Shape(TEXT("Cylinder"), C + FVector(0, 0, 25), FVector(26, 26, 170), DarkLog, FRotator(90, 0, 0), false);
			Shape(TEXT("Cylinder"), C + FVector(0, 0, 32), FVector(26, 26, 170), DarkLog, FRotator(90, 90, 0), false);
		}
	}
	if (!Flame(FireBig, C + FVector(0, 0, 15), 1.6f))
	{
		Shape(TEXT("Cone"), C + FVector(0, 0, 80), FVector(90, 90, 120), FLinearColor(3.0f, 1.0f, 0.15f), FRotator::ZeroRotator, false);
		Shape(TEXT("Cone"), C + FVector(15, 10, 70), FVector(50, 50, 80), FLinearColor(3.0f, 2.2f, 0.4f), FRotator::ZeroRotator, false);
	}
	if (UWorld* World = GetWorld())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (APointLight* Fire = World->SpawnActor<APointLight>(C + FVector(0, 0, 160), FRotator::ZeroRotator, Params))
		{
			Fire->SetMobility(EComponentMobility::Movable);
			Fire->PointLightComponent->SetLightColor(FLinearColor(1.0f, 0.55f, 0.2f));
			Fire->PointLightComponent->SetIntensity(14000.0f);
			Fire->PointLightComponent->SetAttenuationRadius(1500.0f);
			Fire->PointLightComponent->SetCastShadows(false);
			LocalActors.Add(Fire);
			Campfire = Fire;
		}
	}
	// Log benches around the fire, leaving the gate side open.
	for (const float A : { 0.0f, 90.0f, 270.0f })
	{
		const FVector Dir = FRotator(0, A, 0).Vector();
		if (!Prop(Bench, C + Dir * 310.0f, A + 90.0f, FVector(300, 300, 0), true))
		{
			Shape(TEXT("Cylinder"), C + Dir * 300.0f + FVector(0, 0, 25), FVector(50, 50, 260), Log, FRotator(90, A + 90.0f, 0));
		}
	}

	// The blacksmith, by the assay office: forge, anvil, bellows, grinding wheel, the tool rack.
	Prop(Forge, C + FVector(820, -620, 0), 180.0f, FVector(0, 0, 280), true);
	Light(C + FVector(820, -620, 160), FLinearColor(1.0f, 0.45f, 0.15f), 4000.0f, 600.0f);
	Prop(Anvil, C + FVector(620, -470, 0), 30.0f, FVector(0, 0, 90), true);
	Prop(Bellows, C + FVector(990, -460, 0), 270.0f, FVector(0, 0, 110), true);
	Prop(Grinder, C + FVector(560, -780, 0), 0.0f, FVector(0, 0, 140), true);
	Prop(Rack, C + FVector(1080, -780, 0), 270.0f, FVector(0, 0, 210), true);

	// Supplies and camp life.
	Prop(Barrels, C + FVector(-120, 860, 0), 20.0f, FVector(0, 0, 130), true);
	Prop(Crates, C + FVector(640, 860, 0), 75.0f, FVector(0, 0, 140), true);
	Prop(Tables, C + FVector(-760, -200, 0), 0.0f, FVector(320, 320, 0), true); // clear of the start ring around the fire
	Prop(Tents, C + FVector(-620, -880, 0), 60.0f, FVector(460, 460, 0), true);
	Prop(Sack, C + FVector(700, 640, 0), 0.0f, FVector(0, 0, 70));
	Prop(Sack, C + FVector(760, 690, 0), 40.0f, FVector(0, 0, 60));
	Prop(CampCrates, C + FVector(Half - 220, -250, 0), 90.0f, FVector(0, 0, 130), true);
	Prop(CartB, C + FVector(-700, 870, 0), 20.0f, FVector(0, 0, 170), true);
	for (const float Y : { 450.0f, -450.0f })
	{
		Prop(Ladder, C + FVector(Half - 90, Y, 0), 180.0f, FVector(0, 0, 420));
	}

	// The flag, the well and the goat. Graphics pass (2026-12-05): a log pole with the towers' cloth flag on it, and a
	// stone well under a timber roof. They were a white cylinder with a red box, and a grey cylinder with a plank.
	if (AActor* Pole = Prop(FortLog, C + FVector(-500, -650, 0), 0.0f, FVector(26, 26, 620), true, true))
	{
		Paint(Pole, TEXT("/Game/Ancient_civilization/Materials/MI_tree_bark"));
		Prop(Flag, C + FVector(-500, -650, 600), 90.0f, FVector(0, 0, 320));
	}
	else
	{
		Shape(TEXT("Cylinder"), C + FVector(-500, -650, 450), FVector(18, 18, 900), FLinearColor(0.8f, 0.8f, 0.8f));
		Block(C + FVector(-500, -560, 820), FVector(6, 180, 110), FLinearColor(0.7f, 0.12f, 0.12f), 0.0f, false);
	}
	if (Prop(FortWell, C + FVector(-450, 650, 0), 20.0f, FVector::ZeroVector, true, false, 0.85f))
	{
		Prop(FortWellRoof, C + FVector(-450, 650, 0), 20.0f, FVector::ZeroVector, false, false, 0.85f);
	}
	else
	{
		Paint(Shape(TEXT("Cylinder"), C + FVector(-450, 650, 60), FVector(160, 160, 120), FLinearColor(0.45f, 0.44f, 0.42f)), TEXT("/Game/Abandonned_Brutalist/Materials/MI_stones"));
		Paint(Block(C + FVector(-450, 650, 260), FVector(200, 30, 20), Log, 0.0f, false), TEXT("/Game/Beach_house/Material/MI_wood_exterior"));
		// A ship's pulley, the size of one (2026-11-28: it was fitted to 2.6 m, "a weirdly gigantic rope reel").
		Prop(Pulley, C + FVector(-450, 650, 0), 0.0f, FVector(0, 0, 70), true);
	}
	{
		const FVector G = C + FVector(Half - 320, Half - 300, 0);
		const FLinearColor Goat(0.9f, 0.88f, 0.82f);
		Block(G + FVector(0, 0, 70), FVector(110, 50, 50), Goat);
		Block(G + FVector(65, 0, 105), FVector(40, 32, 40), Goat, 0.0f, false);
		for (const FVector Leg : { FVector(-40, -18, 0), FVector(40, -18, 0), FVector(-40, 18, 0), FVector(40, 18, 0) })
		{
			Shape(TEXT("Cylinder"), G + Leg + FVector(0, 0, 25), FVector(12, 12, 50), Goat * 0.8f, FRotator::ZeroRotator, false);
		}
		Shape(TEXT("Cone"), G + FVector(70, -10, 135), FVector(8, 8, 26), FLinearColor(0.3f, 0.25f, 0.2f), FRotator(0, 0, -15), false);
		Shape(TEXT("Cone"), G + FVector(70, 10, 135), FVector(8, 8, 26), FLinearColor(0.3f, 0.25f, 0.2f), FRotator(0, 0, 15), false);
		Sign(G + FVector(0, 0, 190), 180.0f, TEXT("THE MAYOR"), FColor(255, 240, 200), 18.0f);
	}

	// Lanterns on posts along the inside of the walls (the forest village's post lantern since 2026-12-05).
	for (const FVector P : { FVector(-Half + 200, -700, 0), FVector(-Half + 200, 700, 0), FVector(Half - 200, -900, 0), FVector(Half - 200, 900, 0) })
	{
		if (!Prop(FortLantern, C + P, (-P).Rotation().Yaw, FVector(0, 0, 280), true))
		{
			Shape(TEXT("Cylinder"), C + P + FVector(0, 0, 130), FVector(16, 16, 260), DarkLog, FRotator::ZeroRotator, false);
			Shape(TEXT("Sphere"), C + P + FVector(0, 0, 270), FVector(30, 30, 36), FLinearColor(3.0f, 2.0f, 0.6f), FRotator::ZeroRotator, false);
		}
		Light(C + P + FVector(0, 0, 250), FLinearColor(1.0f, 0.75f, 0.4f), 2500.0f, 700.0f);
	}
}

void ADCCArcadeClimb::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCArcadeClimb, Rocks);
	DOREPLIFETIME(ADCCArcadeClimb, CageSeatsNet);
	DOREPLIFETIME(ADCCArcadeClimb, GustFace);
	DOREPLIFETIME(ADCCArcadeClimb, bGustActive);
	DOREPLIFETIME(ADCCArcadeClimb, ButtonPressedAt);
	DOREPLIFETIME(ADCCArcadeClimb, ButtonPresser);
	DOREPLIFETIME(ADCCArcadeClimb, Burning);
	DOREPLIFETIME(ADCCArcadeClimb, Camps);
	DOREPLIFETIME(ADCCArcadeClimb, MineCrewMask);
	DOREPLIFETIME(ADCCArcadeClimb, MineCrewAngry);
	DOREPLIFETIME(ADCCArcadeClimb, MineCrewYield);
	DOREPLIFETIME(ADCCArcadeClimb, MineLineFront);
	DOREPLIFETIME(ADCCArcadeClimb, MineLineLeft);
	DOREPLIFETIME(ADCCArcadeClimb, MineCrewNames);
	DOREPLIFETIME(ADCCArcadeClimb, CageStartedAt);
	DOREPLIFETIME(ADCCArcadeClimb, bCenterEngaged);
	DOREPLIFETIME(ADCCArcadeClimb, CenterPhase);
	DOREPLIFETIME(ADCCArcadeClimb, CenterPhaseSerial);
	DOREPLIFETIME(ADCCArcadeClimb, CenterPhaseStart);
	DOREPLIFETIME(ADCCArcadeClimb, CenterPower);
	DOREPLIFETIME(ADCCArcadeClimb, CenterLavaClock);
	DOREPLIFETIME(ADCCArcadeClimb, CenterLavaRate);
	DOREPLIFETIME(ADCCArcadeClimb, CenterLavaClockAt);
	DOREPLIFETIME(ADCCArcadeClimb, CenterResult);
	DOREPLIFETIME(ADCCArcadeClimb, CenterBossStartHp);
	DOREPLIFETIME(ADCCArcadeClimb, CenterWonAt);
	DOREPLIFETIME(ADCCArcadeClimb, CenterBriefed);
	DOREPLIFETIME(ADCCArcadeClimb, IntroStartedAt);
	DOREPLIFETIME(ADCCArcadeClimb, IntroSeconds);
	DOREPLIFETIME(ADCCArcadeClimb, IntroSkipVotes);
	DOREPLIFETIME(ADCCArcadeClimb, IntroSkipNeeded);
	DOREPLIFETIME(ADCCArcadeClimb, EvacStage);
	DOREPLIFETIME(ADCCArcadeClimb, GrottoBoss);
	DOREPLIFETIME(ADCCArcadeClimb, GrottoResult);
	DOREPLIFETIME(ADCCArcadeClimb, EvacAgreed);
	DOREPLIFETIME(ADCCArcadeClimb, EvacLost);
	DOREPLIFETIME(ADCCArcadeClimb, HerbsTaken);
}

void ADCCArcadeClimb::ClientTick(float DeltaSeconds)
{
	TickIntroClient(DeltaSeconds);
	// The lava (2026-11-28): two boxes round the mountain, the narrow upper block and the wide lower one, from the lava
	// front up to the summit. Computed from the replicated button time, so every machine draws the same wave.
	if (DCCMountainRun(GetWorld()))
	{
		ClientTickTownLava(); // the lava over the meadow, the fort burning, picked herbs (Arcade/DCCMountainMeadow.cpp)
		const float Front = LavaZ();
		const FVector O = GetActorLocation();
		// A shell, not a solid box (2026-11-29): the mine and the shaft are inside the rock now, and a solid box filled them.
		// Each wall runs from 50 cm into the rock to 70 cm out; the summit and High Camp's shelf get a skin on top.
		auto SetBox = [this, &O](TWeakObjectPtr<AActor>& Box, const FVector& Min, const FVector& Max, bool bShow)
		{
			if (!Box.IsValid())
			{
				if (!bShow)
				{
					return;
				}
				Box = Shape(TEXT("Cube"), O, FVector(100.0f), FLinearColor(3.0f, 0.6f, 0.05f), FRotator::ZeroRotator, false);
				Paint(Box.Get(), TEXT("/Game/DCC/Materials/M_DCCLavaWorld")); // world-aligned: the sides wear the top's texture (2026-12-06)
			}
			AActor* Actor = Box.Get();
			if (!Actor)
			{
				return;
			}
			bShow = bShow && Max.Z - Min.Z > 10.0f;
			Actor->SetActorHiddenInGame(!bShow);
			if (bShow)
			{
				Actor->SetActorScale3D((Max - Min) / 100.0f);
				Actor->SetActorLocation(O + (Min + Max) * 0.5f);
			}
		};
		auto Walls = [&SetBox](TWeakObjectPtr<AActor>* Boxes, float Bottom, float Top, float Half, bool bShow)
		{
			const float In = Half - 50.0f, Out = Half + 70.0f;
			SetBox(Boxes[0], FVector(In, -Out, Bottom), FVector(Out, Out, Top), bShow);
			SetBox(Boxes[1], FVector(-Out, -Out, Bottom), FVector(-In, Out, Top), bShow);
			SetBox(Boxes[2], FVector(-In, In, Bottom), FVector(In, Out, Top), bShow);
			SetBox(Boxes[3], FVector(-In, -Out, Bottom), FVector(In, -In, Top), bShow);
		};
		const bool bLava = IsErupting() && Front < TopZ;
		Walls(LavaUpper, FMath::Max(Front, MidZ), TopZ + 60.0f, NarrowHalf, bLava);
		{
			// The summit skin, a ring round the deck: the cage no longer rides up through it, and it lies below the deck's top.
			const float S = NarrowHalf + 70.0f, D = SummitDeckHalf, Z0 = TopZ - 20.0f, Z1 = TopZ + SummitDeckHeight * 0.5f;
			SetBox(LavaUpper[4], FVector(D, -S, Z0), FVector(S, S, Z1), bLava);
			SetBox(SummitLava[0], FVector(-S, -S, Z0), FVector(-D, S, Z1), bLava);
			SetBox(SummitLava[1], FVector(-D, D, Z0), FVector(D, S, Z1), bLava);
			SetBox(SummitLava[2], FVector(-D, -S, Z0), FVector(D, -D, Z1), bLava);
		}
		Walls(LavaLower, FMath::Max(Front, 0.0f), FMath::Max(Front, MidZ), WideHalf, bLava && Front < MidZ);
		{
			const float W = WideHalf + 70.0f, N = NarrowHalf - 50.0f, Z0 = MidZ - 40.0f, Z1 = MidZ + 40.0f;
			const bool bShelf = bLava && Front < Z1;
			SetBox(LavaLower[4], FVector(N, -W, Z0), FVector(W, W, Z1), bShelf);
			SetBox(LavaLower[5], FVector(-W, -W, Z0), FVector(-N, W, Z1), bShelf);
			SetBox(LavaLower[6], FVector(-N, N, Z0), FVector(N, W, Z1), bShelf);
			SetBox(LavaLower[7], FVector(-N, -W, Z0), FVector(N, -N, Z1), bShelf);
		}
		// The mine floods from its mouths inward (2026-11-29): a 50 cm floor of lava along each corridor's route up to the
		// front (MineLavaS), and each stope or cage stop once the front passes its middle.
		for (const FMineCorridor& C : MineCorridors())
		{
			const float LavaS = MineLavaS(C.Gate);
			TArray<TWeakObjectPtr<AActor>>& Boxes = MineLava[C.Gate];
			const int32 Segs = FMath::Max(0, C.Spine.Num() - 1);
			TArray<int32, TInlineAllocator<8>> Wide;
			for (int32 k = 0; k < C.Carve.Num(); ++k)
			{
				const FMineBox& B = C.Carve[k];
				if (B.bFloor && B.Max.X - B.Min.X > 450.0f && B.Max.Y - B.Min.Y > 450.0f)
				{
					Wide.Add(k);
				}
			}
			Boxes.SetNum(Segs + Wide.Num());
			float Run = 0.0f;
			for (int32 i = 0; i < Segs; ++i)
			{
				const FVector A = C.Spine[i], B = C.Spine[i + 1];
				const float Len = FVector::Dist(A, B);
				const FVector E = Len > 1.0f ? FMath::Lerp(A, B, FMath::Clamp((LavaS - Run) / Len, 0.0f, 1.0f)) : B;
				const float H = 200.0f; // the tunnel's half width
				SetBox(Boxes[i], FVector(FMath::Min(A.X, E.X) - H, FMath::Min(A.Y, E.Y) - H, FMath::Min(A.Z, E.Z) - 5.0f),
					FVector(FMath::Max(A.X, E.X) + H, FMath::Max(A.Y, E.Y) + H, FMath::Max(A.Z, E.Z) + 50.0f), LavaS > Run);
				Run += Len;
			}
			for (int32 w = 0; w < Wide.Num(); ++w)
			{
				const FMineBox& B = C.Carve[Wide[w]];
				const FVector Mid((B.Min.X + B.Max.X) * 0.5f, (B.Min.Y + B.Max.Y) * 0.5f, B.Min.Z);
				SetBox(Boxes[Segs + w], FVector(B.Min.X, B.Min.Y, B.Min.Z - 5.0f), FVector(B.Max.X, B.Max.Y, B.Min.Z + 50.0f),
					LavaS >= 0.0f && MineSpineS(C.Gate, Mid) <= LavaS);
			}
		}

		// The sky goes red (2026-11-28, Zoe: "the reddish sky or the eclipse"): over the first 10 s of the eruption the
		// sun dims to an eclipse red and the haze turns to smoke. Cached once; the arena spawned these itself.
		if (IsErupting())
		{
			const float Red = FMath::Clamp(float(ServerTime() - ButtonPressedAt) / 10.0f, 0.0f, 1.0f);
			if (!EruptionSun.IsValid() || !EruptionFog.IsValid())
			{
				for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It) { EruptionSun = *It; break; }
				for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It) { EruptionFog = *It; break; }
				if (ADirectionalLight* Sun = EruptionSun.Get())
				{
					SunBefore = Sun->GetLightComponent() ? Sun->GetLightComponent()->Intensity : 8.0f;
				}
				if (AExponentialHeightFog* Fog = EruptionFog.Get())
				{
					FogBefore = Fog->GetComponent() ? Fog->GetComponent()->FogDensity : 0.003f;
				}
			}
			if (Red < 1.0f || !bSkyRed)
			{
				bSkyRed = Red >= 1.0f;
				if (ADirectionalLight* Sun = EruptionSun.Get())
				{
					if (ULightComponent* L = Sun->GetLightComponent())
					{
						L->SetLightColor(FMath::Lerp(FLinearColor::White, FLinearColor(1.0f, 0.28f, 0.12f), Red));
						L->SetIntensity(FMath::Lerp(SunBefore, SunBefore * 0.45f, Red));
					}
				}
				if (AExponentialHeightFog* Fog = EruptionFog.Get())
				{
					if (UExponentialHeightFogComponent* F = Fog->GetComponent())
					{
						F->SetFogInscatteringColor(FMath::Lerp(FLinearColor(0.45f, 0.55f, 0.7f), FLinearColor(0.55f, 0.12f, 0.05f), Red));
						F->SetFogDensity(FMath::Lerp(FogBefore, FMath::Max(FogBefore * 3.0f, 0.01f), Red));
					}
				}
			}
		}

		// The cage, its bars, the hatch and the stop gates: the same on every machine (Arcade/DCCMountainMine.cpp).
		ClientTickCage();
		ClientTickCenter(DeltaSeconds);

		// Flames on whoever the lava got.
		static TWeakObjectPtr<UNiagaraSystem> FireSystem;
		if (!FireSystem.IsValid())
		{
			FireSystem = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Legendary_Forge/Fx/Fire/NS_fire.NS_fire"));
		}
		for (const TObjectPtr<AActor>& Who : Burning)
		{
			if (Who && !FireFx.Contains(Who.Get()) && FireSystem.IsValid())
			{
				if (USceneComponent* Root = Who->GetRootComponent())
				{
					FireFx.Add(Who.Get(), UNiagaraFunctionLibrary::SpawnSystemAttached(FireSystem.Get(), Root, NAME_None,
						FVector(0, 0, -40), FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true));
				}
			}
		}
		for (auto It = FireFx.CreateIterator(); It; ++It)
		{
			const bool bStill = It.Key().IsValid() && Burning.Contains(It.Key().Get());
			if (!bStill)
			{
				if (UNiagaraComponent* Fx = It.Value().Get())
				{
					Fx->DestroyComponent();
				}
				It.RemoveCurrent();
			}
		}
		(void)O;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	FDCCClimbAmbience::Tick(this, DeltaSeconds);
	const double Clock = ADCCNeonTrafficCar::ClockOf(World);
	const float T = static_cast<float>(World->GetTimeSeconds());

	if (APointLight* Fire = Campfire.Get())
	{
		const float Flicker = 0.8f + 0.12f * FMath::Sin(T * 9.0f) + 0.08f * FMath::Sin(T * 23.0f + 1.3f);
		Fire->PointLightComponent->SetIntensity(14000.0f * Flicker);
	}

	// Rocks: glowing at the top until their time, then falling to where they stop.
	TSet<int32> Live;
	for (const FDCCRockfall& Rock : Rocks)
	{
		Live.Add(Rock.Id);
		TWeakObjectPtr<AActor>& Visual = RockVisuals.FindOrAdd(Rock.Id);
		if (!Visual.IsValid())
		{
			Visual = Shape(TEXT("Sphere"), Rock.Start, FVector(120, 110, 100), FLinearColor(0.38f, 0.33f, 0.3f), FRotator::ZeroRotator, false);
		}
		AActor* Actor = Visual.Get();
		if (!Actor)
		{
			continue;
		}
		const float Age = static_cast<float>(Clock - Rock.StartTime);
		if (Age < 0.0f)
		{
			// The warning: it shakes in place at the top.
			Actor->SetActorLocation(Rock.Start + FVector(FMath::Sin(T * 40.0f) * 8.0f, FMath::Cos(T * 33.0f) * 8.0f, 0.0f));
		}
		else
		{
			const float Z = FMath::Max(Rock.StopZ, Rock.Start.Z - 0.5f * Gravity * Age * Age);
			Actor->SetActorLocationAndRotation(FVector(Rock.Start.X, Rock.Start.Y, Z), FRotator(Age * 200.0f, Age * 90.0f, 0.0f));
		}
	}
	for (auto It = RockVisuals.CreateIterator(); It; ++It)
	{
		if (!Live.Contains(It.Key()))
		{
			if (AActor* Actor = It.Value().Get())
			{
				Actor->Destroy();
			}
			It.RemoveCurrent();
		}
	}

	// Gust: white streaks sweeping across the face it is hitting.
	const bool bShowGust = bGustActive && GustFace >= 0;
	if (bShowGust && GustStreaks.IsEmpty())
	{
		for (int32 i = 0; i < 14; ++i)
		{
			GustStreaks.Add(Shape(TEXT("Cube"), GetActorLocation(), FVector(10, 10, 10), FLinearColor(2.0f, 2.0f, 2.2f), FRotator::ZeroRotator, false));
		}
	}
	else if (!bShowGust && !GustStreaks.IsEmpty())
	{
		for (TWeakObjectPtr<AActor>& Streak : GustStreaks)
		{
			if (AActor* Actor = Streak.Get()) { Actor->Destroy(); }
		}
		GustStreaks.Reset();
	}
	if (bShowGust)
	{
		const FVector N = FaceNormal(GustFace), Along = FaceAlong(GustFace);
		for (int32 i = 0; i < GustStreaks.Num(); ++i)
		{
			AActor* Actor = GustStreaks[i].Get();
			if (!Actor) { continue; }
			const float Z = 300.0f + (i * 680.0f + 140.0f * FMath::Sin(T + i));
			const float Phase = FMath::Fmod(T * 1400.0f + i * 517.0f, WideHalf * 2.0f) - WideHalf;
			const FVector At = GetActorLocation() + N * (HalfWidthAt(FMath::Fmod(Z, TopZ)) + 140.0f + (i % 3) * 60.0f) + Along * Phase + FVector(0, 0, FMath::Fmod(Z, TopZ));
			Actor->SetActorLocation(At);
			Actor->SetActorRotation(Along.Rotation());
			Actor->SetActorScale3D(FVector(3.2f, 0.06f, 0.06f));
		}
	}

	// Camps (two crawlers resting together on a ledge pitch one): a tent against the rock, a small fire, a flag.
	// Graphics pass (2026-12-05): real pieces. It was a glowing orange cone, which read as a campfire appearing out of
	// nowhere (Zoe: "a small campfire would frequently spawn" while climbing with CJ).
	for (; CampsBuilt < Camps.Num(); ++CampsBuilt)
	{
		using namespace FortTinerArt;
		const FVector At = Camps[CampsBuilt];
		const FVector Local = At - GetActorLocation();
		const FVector CampOut = FMath::Abs(Local.X) >= FMath::Abs(Local.Y) ? FVector(FMath::Sign(Local.X), 0, 0) : FVector(0, FMath::Sign(Local.Y), 0);
		const FVector CampSide(-CampOut.Y, CampOut.X, 0.0f);
		const bool bTent = Prop(TentB, At - CampSide * 170.0f - CampOut * 40.0f, CampOut.Rotation().Yaw, FVector(230, 230, 0)) != nullptr;
		const FVector FireAt = At + CampSide * 90.0f + CampOut * 50.0f;
		Prop(FortCampfire, FireAt, 0.0f, FVector(100, 100, 0));
		if (!Flame(FireSmall, FireAt + FVector(0, 0, 5), 0.5f) && !bTent)
		{
			Shape(TEXT("Cone"), At + FVector(0, 0, 70), FVector(180, 180, 140), FLinearColor(1.0f, 0.45f, 0.1f), FRotator::ZeroRotator, false);
		}
		if (!Prop(Flag, At + CampSide * 200.0f - CampOut * 60.0f, CampOut.Rotation().Yaw + 90.0f, FVector(0, 0, 240)))
		{
			Shape(TEXT("Cylinder"), At + FVector(80, 60, 110), FVector(6, 6, 220), FLinearColor(0.85f, 0.85f, 0.85f), FRotator::ZeroRotator, false);
			Block(At + FVector(80, 25, 200), FVector(4, 70, 40), FLinearColor(0.2f, 0.8f, 0.4f), 0.0f, false);
		}
		Light(FireAt + FVector(0, 0, 120), FLinearColor(1.0f, 0.6f, 0.3f), 3000.0f, 600.0f);
	}

	// Ropes: drawn on every machine from what it can already see (who is
	// climbing, who is standing), by the same rule the server uses.
	TArray<TPair<FVector, FVector>> Pairs;
	TArray<ADCCCharacterBase*> Crawlers;
	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		if (It->IsPlayerControlled() || It->GetPlayerState())
		{
			Crawlers.Add(*It);
		}
	}
	for (ADCCCharacterBase* Climber : Crawlers)
	{
		if (!Climber->IsClimbing())
		{
			continue;
		}
		for (ADCCCharacterBase* Belayer : Crawlers)
		{
			const FVector D = Belayer->GetActorLocation() - Climber->GetActorLocation();
			if (Belayer != Climber && IsStanding(Belayer) && D.Z > 150.0f && D.Z < 1200.0f && D.Size2D() < 500.0f)
			{
				Pairs.Add({ Belayer->GetActorLocation() + FVector(0, 0, 30), Climber->GetActorLocation() + FVector(0, 0, 50) });
				break;
			}
		}
	}
	// NPC ropes. The name is replicated, so every machine can hang the line. They only
	// draw it while the helper is still on the wall (flying). A fall takes the rope with them.
	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		if (It->IsPlayerControlled() || !It->DisplayName.ToString().Contains(TEXT("rope")))
		{
			continue;
		}
		const UCharacterMovementComponent* Move = It->GetCharacterMovement();
		if (!Move || Move->MovementMode != MOVE_Flying)
		{
			continue;
		}
		const FVector From = It->GetActorLocation() + FVector(0, 0, 40);
		if (From.Z - GetActorLocation().Z < 500.0f)
		{
			continue;
		}
		Pairs.Add({ From, From - FVector(0, 0, 1600.0f) });
	}
	while (RopeVisuals.Num() < Pairs.Num())
	{
		RopeVisuals.Add(Shape(TEXT("Cylinder"), GetActorLocation(), FVector(5, 5, 100), FLinearColor(0.95f, 0.75f, 0.2f), FRotator::ZeroRotator, false));
	}
	for (int32 i = 0; i < RopeVisuals.Num(); ++i)
	{
		AActor* Rope = RopeVisuals[i].Get();
		if (!Rope) { continue; }
		Rope->SetActorHiddenInGame(i >= Pairs.Num());
		if (i < Pairs.Num())
		{
			const FVector From = Pairs[i].Key, To = Pairs[i].Value;
			const FVector Dir = (To - From);
			Rope->SetActorLocationAndRotation((From + To) * 0.5f, FRotationMatrix::MakeFromZ(Dir.GetSafeNormal()).Rotator());
			Rope->SetActorScale3D(FVector(0.05f, 0.05f, Dir.Size() / 100.0f));
		}
	}
}

bool ADCCArcadeClimb::IsStanding(const ADCCCharacterBase* Crawler) const
{
	const UCharacterMovementComponent* Movement = Crawler ? Crawler->GetCharacterMovement() : nullptr;
	return Crawler && Crawler->IsAlive() && !Crawler->IsClimbing() && Movement && Movement->IsMovingOnGround();
}

void ADCCArcadeClimb::Warn(int32 Face, const FString& Message)
{
	// Hazards are heard now, not read (Zoe, 2026-11-13): FDCCClimbAmbience plays the
	// rock cracking loose where it is and the gust whooshing past, and shakes the
	// screen when a rock lands close. Logged for debugging only.
	UE_LOG(LogTemp, Verbose, TEXT("[DCC Climb] face %d: %s"), Face, *Message);
}

void ADCCArcadeClimb::QueueRock()
{
	// Twice as likely on the express face. Half from the summit, half from
	// High Camp's lip, so both halves of the climb get them.
	const int32 Face = FMath::FRand() < 0.4f ? 0 : 1 + FMath::RandRange(0, 2);
	const bool bUpper = FMath::FRand() < 0.5f;
	const float TopOfFall = bUpper ? TopZ + 120.0f : MidZ + 120.0f;
	const FVector N = FaceNormal(Face), T = FaceAlong(Face);
	const float Out = (bUpper ? NarrowHalf : WideHalf) + 75.0f;
	const float Halfspan = (bUpper ? NarrowHalf : WideHalf) - 70.0f;
	const FVector Start = GetActorLocation() + N * Out + T * FMath::FRandRange(-Halfspan, Halfspan) + FVector(0, 0, TopOfFall);

	// Where it will stop: the first thing below it (a ledge, High Camp, the ground).
	float StopZ = GetActorLocation().Z + 55.0f;
	FHitResult Hit;
	FCollisionQueryParams Params;
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		Params.AddIgnoredActor(*It);
	}
	if (GetWorld()->SweepSingleByChannel(Hit, Start, Start - FVector(0, 0, TopOfFall + 500.0f), FQuat::Identity, ECC_WorldStatic,
		FCollisionShape::MakeSphere(45.0f), Params))
	{
		StopZ = Hit.Location.Z + 10.0f;
	}

	FDCCRockfall Rock;
	Rock.Id = NextRockId++;
	Rock.Start = Start;
	Rock.StartTime = ADCCNeonTrafficCar::ClockOf(GetWorld()) + 1.5; // 1.5 s of shaking at the top first
	Rock.StopZ = StopZ;
	Rocks.Add(Rock);
	Warn(Face, FString::Printf(TEXT("ROCKFALL on the %s face! Get under a ledge."), *FaceName(Face)));
}

void ADCCArcadeClimb::TickRocks()
{
	const double Clock = ADCCNeonTrafficCar::ClockOf(GetWorld());
	for (int32 i = Rocks.Num() - 1; i >= 0; --i)
	{
		const FDCCRockfall& Rock = Rocks[i];
		const float Age = static_cast<float>(Clock - Rock.StartTime);
		if (Age < 0.0f)
		{
			continue;
		}
		const float Z = Rock.Start.Z - 0.5f * Gravity * Age * Age;
		if (Z <= Rock.StopZ)
		{
			if (Age > FMath::Sqrt(2.0f * FMath::Max(0.0f, Rock.Start.Z - Rock.StopZ) / Gravity) + 1.5f)
			{
				Rocks.RemoveAt(i); // rested a moment, gone
			}
			continue;
		}
		const FVector At(Rock.Start.X, Rock.Start.Y, Z);
		for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
		{
			ADCCCharacterBase* Crawler = *It;
			const uint64 Key = (uint64(Rock.Id) << 32) | uint64(Crawler->GetUniqueID());
			if (!Crawler->IsPlayerControlled() || !Crawler->IsAlive() || RockHits.Contains(Key)
				|| FVector::Dist(Crawler->GetActorLocation(), At) > 120.0f)
			{
				continue;
			}
			RockHits.Add(Key);
			FClimbKit* Kit = Crawler->GetPlayerState() ? Kits.Find(Crawler->GetPlayerState()) : nullptr;
			if (Kit && Kit->HardHats > 0)
			{
				--Kit->HardHats;
				SyncKit(Crawler);
				Crawler->NotifyClimber(NSLOCTEXT("DCC", "RockHat", "CLONK. The rock bounces off your hard hat. You keep your grip."));
				continue;
			}
			if (Crawler->Stats)
			{
				Crawler->Stats->ApplyDamage(FMath::Max(1, FMath::CeilToInt(Crawler->Stats->MaxHitPoints * 0.15f)));
			}
			Crawler->ForceReleaseClimb();
			Crawler->NotifyClimber(NSLOCTEXT("DCC", "RockHit", "A rock clips you and knocks you off the wall!"));
		}
	}
}

static TAutoConsoleVariable<int32> CVarClimbHazards(TEXT("dcc.ClimbHazards"), 1,
	TEXT("Fourteener rockfall and gusts: 1 on, 0 off. DCC.ClimbTest turns them off while it runs."));

namespace
{
	/** 1 unless this climber is on a crew rope. Defined with the rival crew, below. */
	float MountainRopeStaminaScale(const ADCCCharacterBase* Crawler);
}

void ADCCArcadeClimb::TickHazardsAndTeam(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	const double Now = ServerTime();
	const bool bHazards = CVarClimbHazards.GetValueOnGameThread() != 0;

	// --- schedule hazards ---------------------------------------------------
	if (bHazards && Now >= NextRockAt)
	{
		QueueRock();
		NextRockAt = Now + FMath::FRandRange(6.0f, 10.0f);
	}
	if (bHazards && GustFace < 0 && Now >= NextGustAt)
	{
		GustFace = FMath::RandRange(0, 3);
		bGustActive = false;
		GustStartsAt = Now + 3.0;
		GustEndsAt = GustStartsAt + 4.0;
		Warn(GustFace, FString::Printf(TEXT("A GUST is coming for the %s face in 3 s. Find a ledge!"), *FaceName(GustFace)));
	}
	if (GustFace >= 0 && !bGustActive && Now >= GustStartsAt)
	{
		bGustActive = true;
		// Heard, not read (2026-11-13): FDCCClimbAmbience plays the whoosh and raises the wind.
	}
	if (GustFace >= 0 && bGustActive && Now >= GustEndsAt)
	{
		GustFace = -1;
		bGustActive = false;
		NextGustAt = Now + FMath::FRandRange(18.0f, 32.0f);
	}

	// --- per player: multipliers, belays, checkpoints -----------------------
	TArray<ADCCCharacterBase*> Crawlers;
	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		if (It->IsPlayerControlled() && It->IsAlive())
		{
			Crawlers.Add(*It);
			// Another 15% on the 2026-11-14 ease (0.85 -> 0.74). The first ledge was still
			// out of reach. Ice, gusts, a belay and chalk stack on this same baseline.
			// And down to 0.5 (2026-11-16, Zoe: "I still can't reliably make it up to the first step").
			It->ClimbStaminaMultiplier = 0.5f;
			It->StaminaRegenMultiplier = 1.0f;
			It->ClimbStaminaReferenceMax = 120.0f; // the fair bar: see ADCCCharacterBase::ClimbStaminaReferenceMax
		}
	}

	for (ADCCCharacterBase* Crawler : Crawlers)
	{
		const FVector At = Crawler->GetActorLocation();
		const FVector Local = At - GetActorLocation();
		const int32 Face = FaceOf(At);
		APlayerState* PlayerState = Crawler->GetPlayerState();

		if (Crawler->IsClimbing())
		{
			// Ice.
			const FVector T = FaceAlong(Face);
			const float Lateral = FVector::DotProduct(Local, T);
			for (const FIce& Ice : IcePatches())
			{
				if (Ice.Face == Face && Local.Z >= Ice.ZMin - 80.0f && Local.Z <= Ice.ZMax + 80.0f && FMath::Abs(Lateral - Ice.Lateral) <= Ice.Width * 0.5f + 40.0f)
				{
					const FClimbKit* Kit = PlayerState ? Kits.Find(PlayerState) : nullptr;
					Crawler->ClimbStaminaMultiplier *= Kit && Kit->bCrampons ? 1.0f : 2.0f;
					break;
				}
			}
			// Gust.
			if (bGustActive && Face == GustFace)
			{
				const FClimbKit* Kit = PlayerState ? Kits.Find(PlayerState) : nullptr;
				const bool bCloak = Kit && Kit->bWindCloak;
				// Mountain legs (Climbing rank 15): half the cost, and the wind never tears you off.
				const bool bLegs = Crawler->Skills && Crawler->Skills->GetSkillRank(TEXT("Climbing")) >= DCCSkillMilestones::MountainLegsRank;
				Crawler->ClimbStaminaMultiplier *= bCloak ? 1.0f : bLegs ? 1.5f : 3.0f;
				// The shove itself is applied on the server AND the climber's machine (FDCCClimbAmbience),
				// so prediction does not erase it. Here: a tired climber can be torn off the wall.
				if (!bCloak && !bLegs && Crawler->Stats && Crawler->Stats->MaxStamina > 0.0f
					&& Crawler->Stats->CurrentStamina < Crawler->Stats->MaxStamina * 0.3f && FMath::FRand() < World->GetDeltaSeconds() * 0.8f)
				{
					Crawler->ForceReleaseClimb();
				}
			}
			// Roped in by someone standing above.
			for (ADCCCharacterBase* Belayer : Crawlers)
			{
				const FVector D = Belayer->GetActorLocation() - At;
				if (Belayer != Crawler && IsStanding(Belayer) && D.Z > 150.0f && D.Z < 1200.0f && D.Size2D() < 500.0f)
				{
					Crawler->ClimbStaminaMultiplier *= 0.6f;
					Crawler->FallSafeUntil = World->GetTimeSeconds() + 0.8; // still caught for a moment after letting go
					if (APlayerState* BelayerState = Belayer->GetPlayerState())
					{
						float& Credit = BelayCredit.FindOrAdd(BelayerState);
						Credit += DeltaSeconds;
						if (Credit >= 2.0f)
						{
							Credit -= 2.0f;
							AddPoints(BelayerState, 1, TEXT("belaying a teammate"));
						}
					}
					break;
				}
			}
			// A crew rope hanging past this climber. Same drain cut the player's own belay uses, and steeper.
			Crawler->ClimbStaminaMultiplier *= MountainRopeStaminaScale(Crawler);
			// Your own summoned friend just above you holds a rope too.
			Crawler->ClimbStaminaMultiplier *= AllyRopeScale(Crawler);
		}

		// High Camp: standing on the shelf where the mountain narrows.
		const float Ring = FMath::Max(FMath::Abs(Local.X), FMath::Abs(Local.Y));
		if (PlayerState && IsStanding(Crawler) && Local.Z > MidZ - 20.0f && Local.Z < MidZ + 300.0f && Ring > NarrowHalf && Ring < WideHalf + 20.0f)
		{
			if (!ReachedHighCamp.Contains(PlayerState))
			{
				ReachedHighCamp.Add(PlayerState);
				AddPoints(PlayerState, 20, TEXT("High Camp"));
				Crawler->NotifyClimber(NSLOCTEXT("DCC", "HighCamp", "High Camp! Fall from here on and you come back here."));
			}
			const FVector* Current = Checkpoints.Find(PlayerState);
			if (!Current || Current->Z < At.Z - 50.0f)
			{
				Checkpoints.Add(PlayerState, At);
			}
		}

		// Camp rest.
		for (const FVector& Camp : Camps)
		{
			if (FVector::Dist(Camp, At) < 450.0f && IsStanding(Crawler))
			{
				Crawler->StaminaRegenMultiplier = 2.0f;
				break;
			}
		}
	}

	TickKits(DeltaSeconds);

	// --- camps: two or more resting together on a ledge for a few seconds ---
	TSet<FIntVector> Touched;
	for (int32 i = 0; i < Crawlers.Num(); ++i)
	{
		ADCCCharacterBase* A = Crawlers[i];
		if (!IsStanding(A) || A->GetActorLocation().Z - GetActorLocation().Z < 400.0f)
		{
			continue; // the ground and the fort do not count
		}
		for (int32 j = i + 1; j < Crawlers.Num(); ++j)
		{
			ADCCCharacterBase* B = Crawlers[j];
			const FVector D = B->GetActorLocation() - A->GetActorLocation();
			if (!IsStanding(B) || D.Size2D() > 400.0f || FMath::Abs(D.Z) > 100.0f)
			{
				continue;
			}
			const FVector Mid = (A->GetActorLocation() + B->GetActorLocation()) * 0.5f;
			const FIntVector Cell(FMath::RoundToInt(Mid.X / 300.0f), FMath::RoundToInt(Mid.Y / 300.0f), FMath::RoundToInt(Mid.Z / 300.0f));
			Touched.Add(Cell);
			const bool bNearCamp = Camps.ContainsByPredicate([&Mid](const FVector& C) { return FVector::Dist(C, Mid) < 600.0f; });
			if (bNearCamp || Camps.Num() >= 6)
			{
				continue;
			}
			float& Progress = CampProgress.FindOrAdd(Cell);
			Progress += DeltaSeconds;
			if (Progress >= 3.0f)
			{
				const FVector CampAt = Mid - FVector(0, 0, 88.0f); // on the ledge, not at the hips
				Camps.Add(CampAt);
				for (ADCCCharacterBase* Camper : Crawlers)
				{
					APlayerState* PlayerState = Camper->GetPlayerState();
					if (PlayerState && FVector::Dist(Camper->GetActorLocation(), Mid) < 500.0f)
					{
						AddPoints(PlayerState, 25, TEXT("pitched a camp"));
						Camper->NotifyClimber(NSLOCTEXT("DCC", "CampPitched", "Camp pitched! Rest here twice as fast, and the crew respawns here."));
					}
				}
				// A camp is everyone's checkpoint if it is higher than theirs.
				for (ADCCCharacterBase* Anyone : Crawlers)
				{
					if (APlayerState* PlayerState = Anyone->GetPlayerState())
					{
						const FVector* Current = Checkpoints.Find(PlayerState);
						if (!Current || Current->Z < CampAt.Z)
						{
							Checkpoints.Add(PlayerState, CampAt + FVector(120, 0, 100));
						}
					}
				}
			}
		}
	}
	for (auto It = CampProgress.CreateIterator(); It; ++It)
	{
		if (!Touched.Contains(It.Key()))
		{
			It.RemoveCurrent();
		}
	}
}

void ADCCArcadeClimb::OnRespawned(APlayerController* PC)
{
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const FVector* Checkpoint = PC && PC->PlayerState ? Checkpoints.Find(PC->PlayerState) : nullptr;
	if (Pawn && !Checkpoint && InTownLava(Pawn->GetActorLocation() - GetActorLocation() - FVector(0, 0, 90)))
	{
		// The fort is under the lava (2026-12-07): come back at the overflow camp, not into a death loop.
		Pawn->TeleportTo(EvacCamp() + FVector(-500, 0, 120), FRotator(0, 180, 0), false, true);
		return;
	}
	if (!Pawn || !Checkpoint)
	{
		return;
	}
	Pawn->TeleportTo(*Checkpoint + FVector(0, 0, 100), FRotator(0, 180, 0), false, true);
	if (ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(Pawn))
	{
		Crawler->FallSafeUntil = GetWorld()->GetTimeSeconds() + 3.0;
		Crawler->NotifyClimber(NSLOCTEXT("DCC", "Checkpoint", "Back at your checkpoint. Careful this time."));
	}
}

void ADCCArcadeClimb::SpawnTownsfolk()
{
	struct FPlace { const TCHAR* Who; FVector At; float Yaw; };
	const FVector C = FortCenter();
	const FPlace Places[] = {
		// By the gate, but 4 m from the torch barrel (TorchRackSpot): E within 2.3 m of the barrel takes a torch, so where he
		// stood (half a metre from it) nobody could talk to him (Zoe, 2026-12-07; she checked he can be reached here).
		{ TEXT("Dusty"), C + FVector(-1020, 900, 100), 330.0f },
		{ TEXT("MaOre"), TradingPostBar().GetLocation() - TradingPostBar().GetRotation().GetForwardVector() * 82.0f + FVector(0, 0, 100),
			float(TradingPostBar().Rotator().Yaw) },             // behind her bar, facing the customers (BuildFort)
		{ TEXT("Gus"), C + FVector(250, -280, 100), 150.0f },     // at the campfire
		{ TEXT("Bea"), C + FVector(-1000, -520, 100), 160.0f },   // by the gate, the other side
	};
	for (const FPlace& Place : Places)
	{
		const FTransform Where(FRotator(0, Place.Yaw, 0), Place.At);
		if (ADCCFortTinerNPC* NPC = GetWorld()->SpawnActorDeferred<ADCCFortTinerNPC>(ADCCFortTinerNPC::StaticClass(), Where,
			nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn))
		{
			NPC->Who = FName(Place.Who);
			NPC->FinishSpawning(Where);
		}
	}
	// Wren gathers herbs by the river (2026-12-07, Zoe: "occasional NPCs" in the meadow). She knows which flowers heal.
	if (DCCMountainRun(GetWorld()))
	{
		const float Y = 1500.0f;
		const FVector At = GetActorLocation() + FVector(MeadowRiverX(Y) + 520.0f, Y, 100.0f);
		const FTransform Where(FRotator(0, 200.0f, 0), At);
		if (ADCCFortTinerNPC* NPC = GetWorld()->SpawnActorDeferred<ADCCFortTinerNPC>(ADCCFortTinerNPC::StaticClass(), Where,
			nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn))
		{
			NPC->Who = FName(TEXT("Wren"));
			NPC->FinishSpawning(Where);
		}
	}
}

void ADCCArcadeClimb::ServerBegin()
{
	StartedAt = ServerTime();
	if (!IsResuming())
	{
		DCCFloorTally::Reset(); // a fresh run: Hiss's awards count from here
	}
	if (IsResuming())
	{
		StartedAt = ServerTime() - ResumeElapsed(); // the round clock carries on from where it stopped
	}
	// A fresh Mountain run opens with Hiss's intro (Arcade/DCCMountainIntro.cpp); the round clock starts when it ends.
	// ?NoIntro on the URL skips it (test runs).
	if (!IsResuming() && DCCMountainRun(GetWorld()) && !GetWorld()->URL.HasOption(TEXT("NoIntro")) && IntroLength() > 0.0f)
	{
		IntroSeconds = IntroLength();
		// Held behind a loading card until every machine is ready (TickIntroLoad): it starts a moment from now and is pushed on.
		IntroStartedAt = ServerTime() + 1.0;
		StartedAt += IntroSeconds + 1.0;
		bIntroLoadWait = true;
		IntroLoadSince = ServerTime();
		UE_LOG(LogTemp, Log, TEXT("[DCC Intro] starts: %.1f s"), IntroSeconds);
	}
	NextRockAt = StartedAt + 20.0;   // a calm start, so people can leave the fort
	NextGustAt = StartedAt + 35.0;
	SpawnTownsfolk();
	SpawnChests();
	if (DCCMountainRun(GetWorld()))
	{
		SpawnMineLoot();
	}
	SpawnBirds();
	if (DCCMountainRun(GetWorld()))
	{
		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(
			TEXT("Hiss Cranson: Good evening, Denver. Tonight, a race to the center of the mountain. Climb to the top, or take a door on the way up. The center is where the prize is.")));
	}
}

// ---------------------------------------------------------------------------
// Fourteener's items (2026-11-13): chests, tools, boosts, artifacts
// ---------------------------------------------------------------------------

void ADCCArcadeClimb::SpawnChests()
{
	UWorld* World = GetWorld();
	const FVector O = GetActorLocation();
	auto Spawn = [World](const FVector& At, float Yaw, EDCCChestKind Kind, FName Artifact)
	{
		const FTransform Where(FRotator(0, Yaw, 0), At);
		if (ADCCSupplyChest* Chest = World->SpawnActorDeferred<ADCCSupplyChest>(ADCCSupplyChest::StaticClass(), Where,
			nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Chest->Kind = Kind;
			Chest->ArtifactId = Artifact;
			Chest->FinishSpawning(Where);
		}
	};

	// (The Outfitter's Crate, "one of everything", was a dev chest: removed 2026-11-16 at Zoe's request. The Trading
	// Post sells kit for tickets instead.)
	// Food at the fort: a burrito for everyone before the climb (2026-11-13: "plenty of food").
	const TArray<FName> Foods = DCCClimbItems::FoodPool();
	for (int32 f = 0; f < 3 && Foods.Num() > 0; ++f)
	{
		Spawn(FortCenter() + FVector(-300 + f * 300.0f, -620, 0), 160.0f, EDCCChestKind::Supply, f == 0 ? DCCClimbItems::GreenChileBurrito : Foods[f % Foods.Num()]);
	}

	// Supply chests on the ledges: every third switchback ledge, every other express one,
	// sitting out toward the ledge's edge so the crawl-over never lands in one.
	struct FSpot { FVector At; float Yaw; int32 Face; float Z; };
	TArray<FSpot> UpperSpots;
	for (int32 Face = 0; Face < 4; ++Face)
	{
		const FVector N = FaceNormal(Face), T = FaceAlong(Face);
		const TArray<float> Heights = LedgeHeights(Face);
		for (int32 k = 0; k < Heights.Num(); ++k)
		{
			const float Z = Heights[k];
			const float Lateral = ((k % 3) - 1) * 300.0f;
			const FVector Spot = O + N * (HalfWidthAt(Z) + 230.0f) + T * (Lateral + 200.0f) + FVector(0, 0, Z);
			const bool bChest = IsExpress(Face) ? (k % 2 == 0) : (k % 3 == 1);
			if (bChest)
			{
				Spawn(Spot, N.Rotation().Yaw + 180.0f, EDCCChestKind::Supply, NAME_None);
			}
			else if (Foods.Num() > 0)
			{
				// Every other ledge carries food, so a hungry climber is never more than a pitch from a meal.
				Spawn(Spot, N.Rotation().Yaw + 180.0f, EDCCChestKind::Supply, Foods[(Face * 7 + k) % Foods.Num()]);
			}
			if (!bChest && Z > MidZ)
			{
				UpperSpots.Add({ O + N * (HalfWidthAt(Z) + 230.0f) + T * (Lateral - 180.0f) + FVector(0, 0, Z), float(N.Rotation().Yaw + 180.0f), Face, float(Z) });
			}
		}
	}
	// Two at High Camp.
	const float Shelf = (WideHalf + NarrowHalf) * 0.5f;
	Spawn(O + FVector(Shelf, -300, MidZ), 90.0f, EDCCChestKind::Supply, NAME_None);
	Spawn(O + FVector(-Shelf, 300, MidZ), 270.0f, EDCCChestKind::Supply, NAME_None);

	// Artifact caches, somewhere different every round: platinum on the exposed express
	// face, the knife on a high switchback ledge, and one more keepsake up top.
	auto Pick = [&UpperSpots](TFunction<bool(const FSpot&)> Want) -> const FSpot*
	{
		TArray<const FSpot*> Matches;
		for (const FSpot& Spot : UpperSpots)
		{
			if (Want(Spot)) { Matches.Add(&Spot); }
		}
		return Matches.IsEmpty() ? nullptr : Matches[FMath::RandRange(0, Matches.Num() - 1)];
	};
	if (const FSpot* Spot = Pick([](const FSpot& S) { return IsExpress(S.Face); }))
	{
		Spawn(Spot->At, Spot->Yaw, EDCCChestKind::Artifact, DCCClimbItems::PlatinumOre);
	}
	if (const FSpot* Spot = Pick([](const FSpot& S) { return !IsExpress(S.Face) && S.Z > TopZ * 0.7f; }))
	{
		Spawn(Spot->At, Spot->Yaw, EDCCChestKind::Artifact, DCCClimbItems::CeremonialKnife);
	}
	const FName Keepsake = FMath::RandBool() ? DCCClimbItems::AssayLedger : DCCClimbItems::ClaimLantern;
	const FVector Corner(FMath::RandBool() ? NarrowHalf - 170.0f : -(NarrowHalf - 170.0f), FMath::RandBool() ? NarrowHalf - 170.0f : -(NarrowHalf - 170.0f), TopZ);
	Spawn(O + Corner, FMath::FRandRange(0.0f, 360.0f), EDCCChestKind::Artifact, Keepsake);
}

ADCCArcadeClimb::FClimbKit* ADCCArcadeClimb::KitOf(const ADCCCharacterBase* Crawler)
{
	APlayerState* PlayerState = Crawler ? Crawler->GetPlayerState() : nullptr;
	return PlayerState ? &Kits.FindOrAdd(PlayerState) : nullptr;
}

void ADCCArcadeClimb::SyncKit(ADCCCharacterBase* Crawler)
{
	FClimbKit* Kit = KitOf(Crawler);
	UDCCWalletComponent* Wallet = Crawler ? Crawler->Wallet.Get() : nullptr;
	if (!Kit || !Wallet)
	{
		return;
	}
	Wallet->ClimbTools = Kit->Tools;
	Wallet->CarriedArtifacts = Kit->Artifacts;
	TArray<FString> Boosts;
	const double Now = ServerTime();
	if (Now < Kit->ChalkUntil) { Boosts.Add(FString::Printf(TEXT("Chalk %d s"), FMath::CeilToInt(Kit->ChalkUntil - Now))); }
	if (Kit->bCrampons) { Boosts.Add(TEXT("Crampons")); }
	if (Kit->bWindCloak) { Boosts.Add(TEXT("Wind Cloak")); }
	if (Kit->HardHats > 0) { Boosts.Add(Kit->HardHats > 1 ? FString::Printf(TEXT("Hard Hat x%d"), Kit->HardHats) : FString(TEXT("Hard Hat"))); }
	if (Kit->SafetyLines > 0) { Boosts.Add(Kit->SafetyLines > 1 ? FString::Printf(TEXT("Safety Line x%d"), Kit->SafetyLines) : FString(TEXT("Safety Line"))); }
	Wallet->ClimbBoosts = FString::Join(Boosts, TEXT("   "));
}

void ADCCArcadeClimb::GiveFullKit(ADCCCharacterBase* Crawler)
{
	if (!Crawler)
	{
		return;
	}
	for (const FName& Id : DCCClimbItems::ChestPool())
	{
		GiveItem(Crawler, Id, /*bQuiet=*/true);
	}
	Crawler->NotifyClimber(NSLOCTEXT("DCC", "OutfitterTaken", "Outfitted: one of every tool and boost. They are on your belt: press a tool's number."));
}

void ADCCArcadeClimb::GiveItem(ADCCCharacterBase* Crawler, FName ItemId, bool bQuiet)
{
	FClimbKit* Kit = KitOf(Crawler);
	const DCCClimbItems::FItem* Item = DCCClimbItems::Find(ItemId);
	if (!Kit || !Item)
	{
		return;
	}
	FString Message;
	switch (Item->Kind)
	{
	case DCCClimbItems::EKind::Tool:
		// Everyone has a hook on their belt now: a spare one in a chest winds yours straight back in.
		if (ItemId == DCCClimbItems::GrapplingHook)
		{
			GrappleReadyAt.Add(Crawler->GetPlayerState(), 0.0);
			if (Crawler->Wallet) { Crawler->Wallet->Client_GrappleThrown(0.0f); }
			Message = TEXT("Found a spare line: your grappling hook is ready again.");
			break;
		}
		Kit->Tools.Add(ItemId);
		Kit->Selected = Kit->Tools.Num() - 1;
		Crawler->OfferQuickItem(ItemId);
		Message = FString::Printf(TEXT("Found: %s. %s  (on your belt)"), Item->Name, Item->Blurb);
		break;
	case DCCClimbItems::EKind::Boost:
		if (ItemId == DCCClimbItems::ChalkBag) { Kit->ChalkUntil = FMath::Max(Kit->ChalkUntil, ServerTime()) + 90.0; }
		else if (ItemId == DCCClimbItems::Crampons) { Kit->bCrampons = true; }
		else if (ItemId == DCCClimbItems::WindCloak) { Kit->bWindCloak = true; }
		else if (ItemId == DCCClimbItems::HardHat) { ++Kit->HardHats; }
		else if (ItemId == DCCClimbItems::SafetyLine) { ++Kit->SafetyLines; }
		Message = FString::Printf(TEXT("%s: %s"), Item->Name, Item->Blurb);
		break;
	case DCCClimbItems::EKind::Artifact:
		Kit->Artifacts.Add(ItemId);
		Message = FString::Printf(TEXT("ARTIFACT: %s! Keep it safe: lose it if you die. Alive at the end of the round, it's yours."), Item->Name);
		AddPoints(Crawler->GetPlayerState(), 30, TEXT("found an artifact"));
		break;
	}
	if (!bQuiet && Crawler->Wallet)
	{
		Crawler->Wallet->Tell(Message);
	}
	SyncKit(Crawler);
}

void ADCCArcadeClimb::UseToolId(ADCCCharacterBase* Crawler, FName ToolId)
{
	FClimbKit* Kit = KitOf(Crawler);
	const int32 Index = Kit ? Kit->Tools.IndexOfByKey(ToolId) : INDEX_NONE;
	if (Index == INDEX_NONE)
	{
		return;
	}
	Kit->Selected = Index;
	UseTool(Crawler);
}

void ADCCArcadeClimb::UseTool(ADCCCharacterBase* Crawler)
{
	FClimbKit* Kit = KitOf(Crawler);
	if (!Kit || Kit->Tools.IsEmpty() || !Crawler->IsAlive())
	{
		return;
	}
	Kit->Selected = FMath::Clamp(Kit->Selected, 0, Kit->Tools.Num() - 1);
	const FName Tool = Kit->Tools[Kit->Selected];
	UWorld* World = GetWorld();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DCCClimbTool), false, Crawler);
	bool bUsed = false;

	if (Tool == DCCClimbItems::GrapplingHook)
	{
		// An old one from before the belt hook: it works like a level-0 throw.
		if (!GrappleUp(Crawler, DCCChopShop::GrappleReach(0)))
		{
			return;
		}
		bUsed = true;
	}
	else if (Tool == DCCClimbItems::Piton)
	{
		// Your respawn point: the first solid footing below where you are.
		FVector Probe = Crawler->GetActorLocation();
		if (Crawler->ActiveClimbPoint && Crawler->ActiveClimbPoint->IsWallPlane())
		{
			Probe += Crawler->ActiveClimbPoint->WallNormal * 150.0f;
		}
		FHitResult Floor;
		if (!World->LineTraceSingleByChannel(Floor, Probe, Probe - FVector(0, 0, 20000.0f), ECC_WorldStatic, Params)
			|| Floor.ImpactPoint.Z - GetActorLocation().Z < 300.0f)
		{
			Crawler->Wallet->Tell(TEXT("Too close to the ground to bother with a piton. Get higher first."));
			return;
		}
		if (APlayerState* PlayerState = Crawler->GetPlayerState())
		{
			Checkpoints.Add(PlayerState, Floor.ImpactPoint + FVector(0, 0, 100.0f));
		}
		Crawler->Wallet->Tell(TEXT("Piton set. If you fall, you come back to the ledge below it."));
		bUsed = true;
	}
	else if (const DCCClimbItems::FItem* Food = DCCClimbItems::Find(Tool); Food && Food->Food > 0.0f)
	{
		Kit->Hunger = FMath::Min(100.0f, Kit->Hunger + Food->Food);
		if (Crawler->Stats && Tool == DCCClimbItems::WildSage)
		{
			Crawler->Stats->Heal(FMath::Max(1, FMath::RoundToInt(Crawler->Stats->MaxHitPoints * 0.2f))); // the meadow's herb heals
		}
		if (Crawler->Stats)
		{
			// Trail mix is a full second wind; other food a little.
			Crawler->Stats->RecoverStamina(Tool == DCCClimbItems::TrailMix ? Crawler->Stats->MaxStamina : Crawler->Stats->MaxStamina * 0.2f);
		}
		Crawler->Wallet->Tell(FString::Printf(TEXT("%s. Hunger %d%%."), Food->Name, FMath::RoundToInt(100.0f - Kit->Hunger)));
		bUsed = true;
	}

	if (bUsed)
	{
		Kit->Tools.RemoveAt(Kit->Selected);
		Kit->Selected = Kit->Tools.IsEmpty() ? 0 : Kit->Selected % Kit->Tools.Num();
		SyncKit(Crawler);
	}
}

bool ADCCArcadeClimb::GrappleUp(ADCCCharacterBase* Crawler, float Reach)
{
	ADCCClimbPoint* Point = nullptr;
	if (Crawler)
	{
		Point = Crawler->ActiveClimbPoint;
	}
	UCapsuleComponent* Capsule = Crawler ? Crawler->GetCapsuleComponent() : nullptr;
	UWorld* World = GetWorld();
	if (!Point || !Capsule || !World)
	{
		if (Crawler && Crawler->Wallet) { Crawler->Wallet->Tell(TEXT("The hook needs a wall: use it while you're climbing.")); }
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DCCGrapple), false, Crawler);
	const FVector From = Crawler->GetActorLocation();
	const float TargetZ = FMath::Min(From.Z + Reach, Point->GetTopZ() - 40.0f);
	FVector To = Point->GetAttachLocationFor(Crawler, TargetZ);
	FHitResult Hit;
	if (World->SweepSingleByChannel(Hit, From, To, FQuat::Identity, ECC_Pawn,
		FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius() - 2.0f, Capsule->GetScaledCapsuleHalfHeight() - 2.0f), Params))
	{
		To = From + (To - From) * FMath::Max(0.0f, Hit.Time - 0.02f); // up to the ledge, then crawl over it as usual
	}
	Crawler->SnapTo(To);
	return true;
}

void ADCCArcadeClimb::BeltGrapple(ADCCCharacterBase* Crawler)
{
	APlayerState* PlayerState = Crawler ? Crawler->GetPlayerState() : nullptr;
	if (!PlayerState || !Crawler->IsAlive() || !Crawler->Wallet)
	{
		return;
	}
	const double Now = ServerTime();
	double& Ready = GrappleReadyAt.FindOrAdd(PlayerState);
	if (Now < Ready)
	{
		Crawler->Wallet->Tell(FString::Printf(TEXT("The line is still winding in: %d s."), FMath::CeilToInt(Ready - Now)));
		return;
	}
	const int32 Level = DCCChopShop::GetLevel(DCCProfile::KeyFor(PlayerState), DCCChopShop::Grapple);
	if (!GrappleUp(Crawler, DCCChopShop::GrappleReach(Level)))
	{
		return;
	}
	const float Cooldown = DCCChopShop::GrappleCooldown(Level);
	Ready = Now + Cooldown;
	UE_LOG(LogTemp, Log, TEXT("[DCC Grapple] %s, level %d: now at z=%.0f, back in %.0f s"), *PlayerState->GetPlayerName(), Level, Crawler->GetActorLocation().Z, Cooldown);
	Crawler->Wallet->Client_GrappleThrown(Cooldown);
	Crawler->Wallet->Tell(TEXT("The hook bites. Up you go."));
}

void ADCCArcadeClimb::TickKits(float StepSeconds)
{
	UWorld* World = GetWorld();
	// Everyone gets a kit from the start, not at their first pickup, so hunger runs for all (2026-11-13).
	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		if (It->IsPlayerControlled() && It->IsAlive())
		{
			KitOf(*It);
		}
	}
	for (auto It = Kits.CreateIterator(); It; ++It)
	{
		APlayerState* PlayerState = It.Key().Get();
		if (!PlayerState)
		{
			It.RemoveCurrent();
			continue;
		}
		FClimbKit& Kit = It.Value();
		ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(PlayerState->GetPawn());
		// Cold up high: now and then, a snowflake over anyone above High Camp.
		if (Crawler && Crawler->IsAlive() && Crawler->GetActorLocation().Z - GetActorLocation().Z > MidZ && FMath::FRand() < StepSeconds / 50.0f)
		{
			Crawler->ReactTo(DCCReactions::MomentCold);
		}

		// Dead: artifacts stay on the mountain.
		if ((!Crawler || !Crawler->IsAlive()) && !Kit.Artifacts.IsEmpty())
		{
			if (Crawler && Crawler->Wallet)
			{
				Crawler->Wallet->Tell(TEXT("Your artifacts tumble down the mountain without you. Gone."));
			}
			Kit.Artifacts.Reset();
		}
		if (!Crawler || !Crawler->IsAlive())
		{
			continue;
		}

		// What you carried in from the Den or the last level: your hunger and your rations (2026-11-30).
		if (!Kit.bSeeded && Crawler->Wallet)
		{
			Kit.bSeeded = true;
			if (Crawler->Wallet->SavedHunger >= 0.0f)
			{
				Kit.Hunger = Crawler->Wallet->SavedHunger;
			}
			for (const FName& Ration : Crawler->Wallet->SavedFoods)
			{
				Kit.Tools.Add(Ration);
			}
		}
		// Hunger (2026-11-13): about 6 minutes from fed to starving, twice as fast on the wall.
		// It caps max stamina at 35%..100%; starving also halves recovery. Food lifts it.
		{
			// The step since the last call (this runs four times a second, not every frame). It used to read the
			// frame's delta, so hunger drained about fifteen times slower than meant (fixed 2026-11-15).
			const float Dt = StepSeconds;
			// Halved with the hunger-rate fix (2026-11-16): at the real rate it ate the stamina bar too fast.
			Kit.Hunger = FMath::Max(0.0f, Kit.Hunger - Dt * (Crawler->IsClimbing() ? 0.2f : 0.1f));
			if (Crawler->Stats && Crawler->Stats->MaxStamina > 0.0f)
			{
				const float Cap = Crawler->Stats->MaxStamina * (0.35f + 0.65f * Kit.Hunger / 100.0f);
				// Recovery stops at the cap (StaminaCeiling); this only trims what was there before hunger rose.
				Crawler->Stats->StaminaCeiling = Cap / Crawler->Stats->MaxStamina;
				if (Crawler->Stats->CurrentStamina > Cap + 0.5f)
				{
					Crawler->Stats->ConsumeStamina(Crawler->Stats->CurrentStamina - Cap);
				}
			}
			if (Kit.Hunger <= 0.0f)
			{
				Crawler->StaminaRegenMultiplier *= 0.5f;
			}
			if (Kit.HungerTold == 0 && Kit.Hunger < 45.0f) { Kit.HungerTold = 1; Crawler->Wallet->Tell(TEXT("Your stomach growls. Hungry climbers tire fast: eat something.")); }
			if (Kit.HungerTold == 1 && Kit.Hunger < 10.0f) { Kit.HungerTold = 2; Crawler->Wallet->Tell(TEXT("Starving. Your arms are shaking. Find food.")); }
			if (Kit.Hunger > 60.0f) { Kit.HungerTold = 0; }
			if (Crawler->Wallet && FMath::Abs(Crawler->Wallet->ClimbHunger - Kit.Hunger) > 0.5f)
			{
				Crawler->Wallet->ClimbHunger = Kit.Hunger;
			}
			if (Crawler->Wallet)
			{
				// Mirrored back so a trip to the Safe Room (or the next level) keeps them.
				Crawler->Wallet->SavedHunger = Kit.Hunger;
				TArray<FName> Foods;
				for (const FName& Tool : Kit.Tools)
				{
					const DCCClimbItems::FItem* Item = DCCClimbItems::Find(Tool);
					if (Item && Item->Food > 0.0f)
					{
						Foods.Add(Tool);
					}
				}
				if (Foods != Crawler->Wallet->SavedFoods)
				{
					Crawler->Wallet->SavedFoods = Foods;
				}
			}
		}

		// Chalk.
		if (ServerTime() < Kit.ChalkUntil && Crawler->IsClimbing())
		{
			Crawler->ClimbStaminaMultiplier *= 0.6f;
		}
		// Safety line: a real fall (not a hop) is caught.
		const UCharacterMovementComponent* Movement = Crawler->GetCharacterMovement();
		if (Kit.SafetyLines > 0 && Movement && Movement->IsFalling() && !Crawler->IsClimbing() && Crawler->GetVelocity().Z < -900.0f
			&& World->GetTimeSeconds() >= Crawler->FallSafeUntil)
		{
			--Kit.SafetyLines;
			Crawler->FallSafeUntil = World->GetTimeSeconds() + 4.0;
			Crawler->Wallet->Tell(TEXT("Your safety line snaps taut. That fall won't hurt."));
		}
		SyncKit(Crawler);
	}
}


void ADCCArcadeClimb::AddPoints(APlayerState* PlayerState, int32 Amount, const TCHAR* Why)
{
	if (!PlayerState || Amount <= 0)
	{
		return;
	}
	// Gold on the spot (2026-12-05). These were points paid out as tickets when the round ended; tickets became gold,
	// so the points were a second number for the same thing.
	Points.FindOrAdd(PlayerState) += Amount;
	const FString Key = DCCProfile::KeyFor(PlayerState);
	const int32 Balance = Key.IsEmpty() ? 0 : DCCProfile::AddTickets(Key, Amount);
	UDCCWalletComponent* Wallet = PlayerState->GetPawn() ? PlayerState->GetPawn()->FindComponentByClass<UDCCWalletComponent>() : nullptr;
	if (Wallet && !Key.IsEmpty())
	{
		Wallet->Tickets = Balance;
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Climb] %s +%d gold (%s)"), *PlayerName(PlayerState), Amount, Why);
}

void ADCCArcadeClimb::PayOut()
{
	if (bPaidOut)
	{
		return;
	}
	bPaidOut = true;

	// Artifacts come home with anyone still alive.
	for (TPair<TWeakObjectPtr<APlayerState>, FClimbKit>& Pair : Kits)
	{
		APlayerState* PlayerState = Pair.Key.Get();
		ADCCCharacterBase* Crawler = PlayerState ? Cast<ADCCCharacterBase>(PlayerState->GetPawn()) : nullptr;
		if (!Crawler || !Crawler->IsAlive() || Pair.Value.Artifacts.IsEmpty())
		{
			continue;
		}
		TArray<FString> Names;
		for (const FName& Id : Pair.Value.Artifacts)
		{
			DCCProfile::AddTrophy(DCCProfile::KeyFor(PlayerState), Id);
			if (const DCCClimbItems::FItem* Item = DCCClimbItems::Find(Id)) { Names.Add(Item->Name); }
		}
		Pair.Value.Artifacts.Reset();
		if (Crawler->Wallet)
		{
			Crawler->Wallet->RefreshTrophies();
			Crawler->Wallet->Tell(FString::Printf(TEXT("Brought home: %s. They're in your trophy vault at the Prize Counter."), *FString::Join(Names, TEXT(", "))));
		}
		SyncKit(Crawler);
	}

	for (const TPair<TWeakObjectPtr<APlayerState>, int32>& Pair : Points)
	{
		if (APlayerState* PlayerState = Pair.Key.Get())
		{
			DCCProfile::RecordBest(PlayerState, TEXT("Climb"), TEXT("BestPoints"), float(Pair.Value)); // already paid, as it was earned
		}
	}
}

namespace
{
	// The rival crawlers (2026-11-29 rework, Zoe: make them real competitors, "it would really show if our players killed
	// every rival crawler at the start", "there might be many NPCs waiting at your gate, or none might show up if they're
	// unable to climb", "make sure they take fall damage"). Nineteen of them, spawned once at the foot of the faces and
	// never replaced. Each has a goal: one of the three gates (on the face toward the fort) or the summit. They climb
	// their face, work round the corners toward the gates' face, and now and then slip: a slip (or a hit) is a real fall,
	// gravity and fall damage (ADCCCharacterBase::Landed), and a long one kills. A survivor gets back on the rock where it
	// landed. At a gate they go in, walk the corridor to its cage stop and wait there as that stop's crew
	// (ADCCArcadeClimb::AdmitRivalToMine). At the top they take the cage (AdmitRivalToSummit). Once the button is pressed,
	// whoever is still on the rock makes for the highest gate below them that is not flooding, and the lava takes the slow.
	struct FMountainRival
	{
		TWeakObjectPtr<ADCCEnemyCharacter> Body;
		/** Round the mountain: 0..4, a face per unit (0 the gates' face), its middle at x.5. */
		float P = 0.5f;
		float Speed = 80.0f;
		/** Height up the face while they still have the rock. The actor Z is a lie once they fall. */
		float GripZ = 0.0f;
		/** 0..2 a gate, 3 the summit. */
		int32 Goal = 0;
		/** 0 climbs, 1 lowers a rope, 2 shoves. */
		int32 Role = 0;
		/** Chance a minute of losing the rock on their own. */
		float SlipPerMinute = 0.02f;
		const TCHAR* Name = TEXT("");
		bool bGripping = true;
		int32 LastHp = 0;
		double ShoveReadyAt = 0.0;
		double ShoveCooldownUntil = 0.0;
		double GroundedAt = 0.0;
		double RopeToldUntil = 0.0;
		double NextSlipRoll = 0.0;
		double NextShout = 0.0;
		double LavaBurnAt = 0.0;
		/** They rest like a crawler whose stamina ran out: 15 s after every ~45 s on the rock (not once it blows). */
		double NextRestAt = 0.0;
		double RestUntil = 0.0;
		/** A Call Sign or Mile Runner carries a gun and uses it (2026-11-30, Zoe: climbing, running, shooting). */
		bool bRanged = false;
		double NextShotAt = 0.0;
		bool bAuthoredHostile = false;
		/** Where on the gate's mouth they aim, cm off its middle, so a crowd does not climb one line (2026-11-30). */
		float GateLat = 0.0f;
		/** Since when someone just above has held them up (0: nobody). After a few seconds they climb past anyway. */
		double BlockedSince = 0.0;
	};

	struct FMountainRivalRun
	{
		TArray<FMountainRival> Crew;
		TWeakObjectPtr<UWorld> World;
		bool bSpawned = false;
		bool bMeltdown = false;
		bool bAnnounced = false;
		int32 Outside = 0;
	};

	FMountainRivalRun& MountainRivals()
	{
		static FMountainRivalRun Run;
		return Run;
	}

	// The first rival up presses the button on arrival (AdmitRivalToSummit). Nobody by 18:00: the mountain goes anyway.
	constexpr double MountainMeltdownSeconds = 18.0 * 60.0;

	/** The face's half width at this height, eased over High Camp's shelf so nobody jumps 8 m sideways. */
	float RivalHalf(float Z, float MidZ, float WideHalf, float NarrowHalf)
	{
		return FMath::Lerp(WideHalf, NarrowHalf, FMath::Clamp((Z - (MidZ - 60.0f)) / 360.0f, 0.0f, 1.0f));
	}

	FVector RivalNormal(int32 Face)
	{
		switch (Face & 3)
		{
		case 0: return FVector(1, 0, 0);
		case 1: return FVector(0, 1, 0);
		case 2: return FVector(-1, 0, 0);
		default: return FVector(0, -1, 0);
		}
	}

	FVector RivalAlong(int32 Face)
	{
		const FVector N = RivalNormal(Face);
		return FVector(-N.Y, N.X, 0.0f);
	}

	int32 RivalFace(float P) { return FMath::FloorToInt(FMath::Fmod(P + 4.0f, 4.0f)) & 3; }

	/** A point on the rock (1.8 m off it) at this place round the mountain and height. */
	FVector RivalSpot(const FVector& Origin, float P, float Z, float MidZ, float WideHalf, float NarrowHalf)
	{
		P = FMath::Fmod(P + 4.0f, 4.0f);
		const int32 Face = RivalFace(P);
		const float Lat = (P - Face) * 2.0f - 1.0f;
		const float Half = RivalHalf(Z, MidZ, WideHalf, NarrowHalf);
		return Origin + RivalNormal(Face) * (Half + 180.0f) + RivalAlong(Face) * (Lat * Half) + FVector(0, 0, Z);
	}

	/**
	 * The real rock, not the face's flat outline (2026-11-30, Zoe: rivals "show up inside the mountain, or at random heights").
	 * The faces carry ledges, slabs and overhangs that stand out of the plain block; a body put 1.8 m off the outline was
	 * inside them. Traced in from 7 m out at that height, and Off centimetres out from what it hits.
	 */
	FVector RockPoint(UWorld* World, const FVector& FacePoint, const FVector& N, float Off)
	{
		FHitResult Hit;
		const FCollisionObjectQueryParams Rock(ECC_WorldStatic);
		if (World && World->LineTraceSingleByObjectType(Hit, FacePoint + N * 700.0f, FacePoint - N * 500.0f, Rock))
		{
			return Hit.ImpactPoint + N * Off;
		}
		return FacePoint + N * Off;
	}

	/** RivalSpot on the real rock: 70 cm off whatever the face has at that height. */
	FVector RivalOnRock(UWorld* World, const FVector& Origin, float P, float Z, float MidZ, float WideHalf, float NarrowHalf)
	{
		P = FMath::Fmod(P + 4.0f, 4.0f);
		const int32 Face = RivalFace(P);
		const float Lat = (P - Face) * 2.0f - 1.0f;
		const float Half = RivalHalf(Z, MidZ, WideHalf, NarrowHalf);
		const FVector N = RivalNormal(Face);
		return RockPoint(World, Origin + N * Half + RivalAlong(Face) * (Lat * Half) + FVector(0, 0, Z), N, 70.0f);
	}

	/** Shortest way round from A to B (positive anticlockwise). */
	float RivalWay(float A, float B)
	{
		float D = FMath::Fmod(B - A + 6.0f, 4.0f) - 2.0f;
		return D;
	}

	void MountainRivalStatus(bool& bMeltdown, int32& Outside, int32& SecondsLeft, double Elapsed)
	{
		const FMountainRivalRun& Run = MountainRivals();
		bMeltdown = Run.bMeltdown;
		Outside = Run.Outside;
		SecondsLeft = FMath::Max(0, FMath::CeilToInt(float(MountainMeltdownSeconds - Elapsed)));
	}

	float MountainRopeStaminaScale(const ADCCCharacterBase* Crawler)
	{
		if (!Crawler || !Crawler->IsClimbing())
		{
			return 1.0f;
		}
		const FVector At = Crawler->GetActorLocation();
		for (const FMountainRival& Rival : MountainRivals().Crew)
		{
			const ADCCEnemyCharacter* Body = Rival.Body.Get();
			if (!Body || Rival.Role != 1 || !Rival.bGripping)
			{
				continue;
			}
			const float Drop = Body->GetActorLocation().Z - At.Z;
			if (Drop >= 40.0f && Drop <= 1700.0f && FVector::Dist2D(Body->GetActorLocation(), At) <= 220.0f)
			{
				return 0.35f;
			}
		}
		return 1.0f;
	}

	/** Off the rock: falling now, with gravity, collision and the fall damage that comes with them. */
	void RivalLetGo(FMountainRival& Rival, ADCCEnemyCharacter* Body, const FVector& Push)
	{
		Rival.bGripping = false;
		Body->bPoseClimbing = false;
		Body->RestartLoopAnimation();
		Rival.GroundedAt = 0.0;
		Body->bSiegeFight = false;
		Body->ForgetTarget();
		if (UCapsuleComponent* Capsule = Body->GetCapsuleComponent())
		{
			Capsule->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		}
		if (UCharacterMovementComponent* Move = Body->GetCharacterMovement())
		{
			Move->GravityScale = 1.0f;
			Move->SetMovementMode(MOVE_Falling);
			Move->StopMovementImmediately();
		}
		Body->LaunchCharacter(Push, true, true);
	}

	void TickMountainRivals(ADCCArcadeClimb* Arena, float DeltaSeconds, double Elapsed, float TopZ, float MidZ, float WideHalf, float NarrowHalf)
	{
		UWorld* World = Arena ? Arena->GetWorld() : nullptr;
		if (!World || !DCCMountainRun(World))
		{
			return;
		}
		FMountainRivalRun& Run = MountainRivals();
		if (Run.World.Get() != World)
		{
			for (const FMountainRival& Old : Run.Crew)
			{
				if (ADCCEnemyCharacter* Body = Old.Body.Get())
				{
					Body->Destroy();
				}
			}
			Run = FMountainRivalRun();
			Run.World = World;
		}
		const FVector Origin = Arena->GetActorLocation();
		const double Now = World->GetTimeSeconds();
		if (!Run.bSpawned)
		{
			Run.bSpawned = true;
			UDCCPopulationSubsystem* Ledger = Arena->GetGameInstance() ? Arena->GetGameInstance()->GetSubsystem<UDCCPopulationSubsystem>() : nullptr;
			if (Ledger && !Arena->IsResuming())
			{
				Ledger->ClearRivalLedger(); // a new crawl starts with nobody dead
			}
			UClass* Bodies[] = {
				ADCCAlly_HockeyWings::StaticClass(),
				ADCCAlly_OfficeAirplane::StaticClass(),
				ADCCAlly_ArmsOut::StaticClass(),
				ADCCAlly_DiceWinged::StaticClass(),
				ADCCAlly_Vaughn::StaticClass(),
			};
			// Role: 0 climbs, 1 lowers a rope, 2 shoves. Goal: 0 Lucky Tuesday, 1 High Camp, 2 Upper Workings, 3 the summit.
			// Slip: chance a minute of falling off on their own (the good ones almost never do).
			struct FWho
			{
				const TCHAR* Name;
				const TCHAR* Line;
				int32 Face;
				float LateralFrac;
				float Speed;
				int32 Role;
				int32 Goal;
				float Slip;
			};
			const FWho Who[] = {
				{ TEXT("Peck"), TEXT("REPO DRIVER\nshoves"), 0, -0.40f, 68.0f, 2, 1, 0.03f },
				{ TEXT("Vesper"), TEXT(""), 0, 0.22f, 70.0f, 0, 3, 0.02f },
				{ TEXT("Juniper"), TEXT("LINE COACH\nlowers a rope"), 0, -0.08f, 58.0f, 1, 0, 0.01f },
				{ TEXT("Holt"), TEXT("MILE RUNNER"), 0, 0.40f, 80.0f, 0, 3, 0.04f },
				{ TEXT("Fern"), TEXT(""), 0, -0.30f, 74.0f, 0, 0, 0.05f },
				{ TEXT("Sal"), TEXT("GATE WARDEN\nshoves"), 0, 0.10f, 64.0f, 2, 2, 0.02f },
				{ TEXT("Nia"), TEXT("RIDGE HAND\nlowers a rope"), 0, -0.22f, 62.0f, 1, 2, 0.01f },
				{ TEXT("Rook"), TEXT("shoves"), 0, 0.28f, 70.0f, 2, 1, 0.03f },
				{ TEXT("Tess"), TEXT(""), 1, 0.18f, 82.0f, 0, 2, 0.04f },
				{ TEXT("Wren"), TEXT("LINE COACH\nlowers a rope"), 1, -0.32f, 58.0f, 1, 0, 0.02f },
				{ TEXT("Ives"), TEXT("CALL SIGN"), 1, 0.24f, 74.0f, 0, 3, 0.03f },
				{ TEXT("Calder"), TEXT(""), 1, -0.12f, 72.0f, 0, 1, 0.06f },
				{ TEXT("Marrow"), TEXT(""), 2, 0.16f, 70.0f, 0, 0, 0.05f },
				{ TEXT("Pilar"), TEXT("RIDGE HAND\nlowers a rope"), 2, -0.36f, 60.0f, 1, 1, 0.02f },
				{ TEXT("Sable"), TEXT("FLOOR WALKER"), 2, 0.26f, 76.0f, 0, 2, 0.03f },
				{ TEXT("Ott"), TEXT(""), 3, -0.22f, 74.0f, 0, 0, 0.07f },
				{ TEXT("Brin"), TEXT(""), 3, 0.34f, 76.0f, 0, 2, 0.04f },
				{ TEXT("Moss"), TEXT("lowers a rope"), 3, -0.14f, 60.0f, 1, 1, 0.02f },
				{ TEXT("Huck"), TEXT("shoves"), 3, 0.12f, 64.0f, 2, 3, 0.03f },
			};
			int32 Goals[4] = { 0, 0, 0, 0 };
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(Who); ++Index)
			{
				const FWho& One = Who[Index];
				if (Ledger && Ledger->IsRivalDead(DCCRivalLook::Pack(Index * 7919 + 17, DCCRivalLook::ClassForRole(One.Role, Index * 7919 + 17))))
				{
					continue; // they died before the break and stay dead
				}
				// Everyone starts at the foot of the rock (2026-11-28, Zoe: "they spawned near the top, I didn't see them at
				// the base"), staggered a few metres, and their own speeds spread them up the faces as the round goes.
				// On the ground (2026-11-30, Zoe: "the rival crawlers don't seem to start on the ground"): a few metres out from
				// their own bit of rock, standing. They walk to it and start up one by one (the grounded branch below).
				const float Z = 60.0f;
				// In groups round all four sides (2026-11-30, Zoe: "a big string of npcs all climb the same rope... stick more to
				// groups of like, 3-6... go on all sides of the mountain"). By goal: Lucky Tuesday's lot on the gates' face, High
				// Camp's on the right of it, the Upper Workings' on the left (they work round the corner as they climb, and those
				// gates are high), the summit's on the back. Spread across their face, a few metres apart.
				const int32 GroupFace = One.Goal == 0 ? 0 : One.Goal == 1 ? 1 : One.Goal == 2 ? 3 : 2;
				int32 InGroup = 0, GroupSize = 0;
				for (int32 k = 0; k < UE_ARRAY_COUNT(Who); ++k)
				{
					if (Who[k].Goal == One.Goal)
					{
						InGroup += k < Index ? 1 : 0;
						++GroupSize;
					}
				}
				const float Lat = GroupSize > 1 ? -0.55f + 1.1f * float(InGroup) / float(GroupSize - 1) : 0.0f;
				const float P = float(GroupFace) + (Lat + 1.0f) * 0.5f;
				const FVector N = RivalNormal(GroupFace);
				FVector At = RivalOnRock(World, Origin, P, 150.0f, MidZ, WideHalf, NarrowHalf) + N * (250.0f + float(Index % 3) * 110.0f);
				{
					FHitResult Ground;
					if (World->LineTraceSingleByObjectType(Ground, At + FVector(0, 0, 600.0f), At - FVector(0, 0, 3000.0f), FCollisionObjectQueryParams(ECC_WorldStatic)))
					{
						At.Z = Ground.ImpactPoint.Z + 100.0f;
					}
				}
				const FTransform Where(FRotator(0.0f, (-N).Rotation().Yaw, 0.0f), At);
				ADCCEnemyCharacter* Body = World->SpawnActorDeferred<ADCCEnemyCharacter>(Bodies[Index % UE_ARRAY_COUNT(Bodies)], Where, nullptr, nullptr,
					ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				if (!Body)
				{
					continue;
				}
				Body->bIsAlly = false;
				// Most of the crowd is not out to get you (Zoe, 2026-11-30): two start hostile, the rest only with a reason
				// (a bad name with them, or the lava coming and you in the way).
				Body->bRivalHostile = Index == 0 || Index == 3;
				Body->bSiegeMarch = true;
				Body->bSiegeFight = false;
				Body->AggroRadius = 900.0f;
				Body->LeashRadius = 1400.0f;
				Body->CorpseLifeSpan = 20.0f;
				FString Label = One.Name;
				if (One.Line && One.Line[0] != 0)
				{
					Label += TEXT("\n");
					Label += One.Line;
				}
				Body->DisplayName = FText::FromString(Label);
				Body->FinishSpawning(Where);
				// Their own look (Characters/DCCRivalLook.h): body, size, colour, hat, vest and gear from a seed and a class.
				{
					const int32 LookSeed = Index * 7919 + 17;
					Body->SetRivalLook(LookSeed, DCCRivalLook::ClassForRole(One.Role, LookSeed));
					Arena->ToughenRival(Body);
				}
				if (UCharacterMovementComponent* Move = Body->GetCharacterMovement())
				{
					Move->SetMovementMode(MOVE_Walking);
					Move->GravityScale = 1.0f;
					Move->MaxFlySpeed = 420.0f;
					Move->StopMovementImmediately();
				}
				FMountainRival Rival;
				Rival.Body = Body;
				Rival.P = P;
				Rival.Speed = One.Speed;
				Rival.GripZ = Z;
				Rival.Role = One.Role;
				Rival.bAuthoredHostile = Body->bRivalHostile;
				{
					const int32 ClassIndex = DCCRivalLook::ClassForRole(One.Role, Index * 7919 + 17);
					Rival.bRanged = ClassIndex == 2 || ClassIndex == 4;
					UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] #%d %s is class %d%s"), Index, One.Name, ClassIndex, Rival.bRanged ? TEXT(" (armed)") : TEXT(""));
					Rival.NextShotAt = Now + FMath::FRandRange(8.0, 20.0);
				}
				Rival.Goal = One.Goal;
				// Their own pace (2026-11-30, Zoe: "they all move at the same pace"): the table's speed, give or take a lot.
				Rival.Speed = One.Speed * FMath::FRandRange(0.7f, 1.5f);
				// Some money of their own (2026-11-30, Zoe: "enough to buy an item or two").
				if (Body->Stats)
				{
					Body->Stats->Gold = FMath::RandRange(60, 180);
				}
				Rival.GateLat = float(Index % 5 - 2) * 70.0f;
				Rival.SlipPerMinute = One.Slip;
				Rival.Name = One.Name;
				Rival.LastHp = Body->Stats ? Body->Stats->CurrentHitPoints : 0;
				Rival.NextSlipRoll = Now + FMath::FRandRange(5.0, 15.0);
				Rival.NextRestAt = Now + FMath::FRandRange(35.0, 55.0);
				// Standing, not gripping: the grounded branch walks them in. Staggered so they do not all go at once.
				Rival.bGripping = false;
				Rival.GroundedAt = FMath::Max(Now, Arena->IntroEndsAt()) - 1.0 + Index * 1.3 + FMath::FRandRange(0.0, 3.0);
				Run.Crew.Add(Rival);
				++Goals[One.Goal];
			}
			UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] %d crawlers at the foot: %d for Lucky Tuesday, %d High Camp, %d Upper Workings, %d the summit"),
				Run.Crew.Num(), Goals[0], Goals[1], Goals[2], Goals[3]);
		}

		// At 18:00, if nobody has pressed the button: a rival at the summit does, or the mountain goes on its own.
		if (Elapsed >= MountainMeltdownSeconds && !Arena->IsErupting())
		{
			const FString Up = Arena->SummitRivalName();
			Arena->PressButton(nullptr, Up.IsEmpty() ? FString(TEXT("The mountain itself")) : Up);
		}
		const bool bWasMeltdown = Run.bMeltdown;
		Run.bAnnounced = Arena->IsErupting();
		Run.bMeltdown = Arena->IsErupting();
		const float GateZ[3] = { TopZ * 0.25f, MidZ + 40.0f, TopZ * 0.75f };
		const float LavaFront = Arena->RivalLavaFront();

		if (Arena->IsIntroRunning())
		{
			return; // at base camp for the camera, until Hiss is done
		}
		for (int32 i = Run.Crew.Num() - 1; i >= 0; --i)
		{
			FMountainRival& Rival = Run.Crew[i];
			ADCCEnemyCharacter* Body = Rival.Body.Get();
			if (!Body)
			{
				Run.Crew.RemoveAt(i);
				continue;
			}
			const int32 Hp = Body->Stats ? Body->Stats->CurrentHitPoints : 0;
			const int32 Face = RivalFace(Rival.P);
			// Any hit while they are on the rock knocks them off it. The fall does the rest.
			if (Rival.bGripping && Rival.LastHp > 0 && Hp < Rival.LastHp && Hp > 0)
			{
				RivalLetGo(Rival, Body, RivalNormal(Face) * 720.0f + FVector(0, 0, 240.0f));
				UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] %s is knocked off the wall at %.0f m"), Rival.Name, (Body->GetActorLocation().Z - Origin.Z) / 100.0f);
				Arena->RivalSay(Body, TEXT("SLIP"), true);
				ADCCGameState::Log(Arena, EDCCLogCategory::Combat, FText::FromString(FString::Printf(TEXT("%s loses the wall."), Rival.Name)));
			}
			Rival.LastHp = Hp;
			if (!Body->IsAlive())
			{
				UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] %s is dead (%d still outside)"), Rival.Name, Run.Crew.Num() - 1);
				Run.Crew.RemoveAt(i);
				continue;
			}
			const FVector Here = Body->GetActorLocation();
			const float HereZ = Here.Z - Origin.Z;

			// The lava: on the rock above the front, they burn (about three seconds to die), still climbing down.
			if (Run.bMeltdown && HereZ >= LavaFront && Now >= Rival.LavaBurnAt && Body->Stats)
			{
				Rival.LavaBurnAt = Now + 1.0;
				Body->Stats->ApplyDamage(FMath::Max(1, FMath::RoundToInt(Body->Stats->MaxHitPoints * 0.35f)));
				Rival.LastHp = Body->Stats->CurrentHitPoints;
				if (Body->IsAlive())
				{
					Arena->RivalSay(Body, TEXT("LAVA_BURN"), true);
				}
				if (!Body->IsAlive())
				{
					UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] the lava took %s at %.0f m"), Rival.Name, HereZ / 100.0f);
					ADCCGameState::Log(Arena, EDCCLogCategory::Announcement, FText::FromString(FString::Printf(TEXT("Hiss Cranson: The lava caught %s. Ooh."), Rival.Name)));
					continue;
				}
			}

			// Off the rock: wait to land (Landed does the fall damage), then get back on where they are.
			if (!Rival.bGripping)
			{
				const UCharacterMovementComponent* Move = Body->GetCharacterMovement();
				if (Move && Move->IsMovingOnGround())
				{
					if (Rival.GroundedAt <= 0.0)
					{
						Rival.GroundedAt = Now;
					}
					// Walk to the rock first, then take it at the bottom (they used to pop from the path onto the wall at 3 m).
					bool bWalking = false;
					if (Now - Rival.GroundedAt >= 3.0 && Now - Rival.GroundedAt < 12.0)
					{
						const FVector RockAt = RivalOnRock(World, Origin, Rival.P, FMath::Max(HereZ, 60.0f), MidZ, WideHalf, NarrowHalf);
						const FVector ToRock(RockAt.X - Here.X, RockAt.Y - Here.Y, 0.0f);
						if (ToRock.Size() > 150.0f)
						{
							Body->AddMovementInput(ToRock.GetSafeNormal(), 1.0f);
							Body->SetActorRotation(FRotator(0.0f, ToRock.Rotation().Yaw, 0.0f));
							bWalking = true;
						}
					}
					if (!bWalking && Now - Rival.GroundedAt >= 3.0)
					{
						Rival.bGripping = true;
						Rival.GripZ = FMath::Clamp(HereZ - 40.0f, 60.0f, TopZ - 300.0f);
						Rival.LastHp = Hp;
						Rival.GroundedAt = 0.0;
						Rival.NextSlipRoll = Now + 10.0;
						UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] %s gets back on the rock at %.0f m"), Rival.Name, Rival.GripZ / 100.0f);
					}
				}
				else if (Rival.GroundedAt <= Now) // a start still waiting its turn keeps it
				{
					Rival.GroundedAt = 0.0;
				}
				if (!Rival.bGripping)
				{
					continue;
				}
				if (UCapsuleComponent* Capsule = Body->GetCapsuleComponent())
				{
					Capsule->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore);
				}
				if (UCharacterMovementComponent* Fly = Body->GetCharacterMovement())
				{
					Fly->SetMovementMode(MOVE_Flying);
					Fly->GravityScale = 0.0f;
					Fly->StopMovementImmediately();
				}
			}

			// The climbing loop while they hold the rock (2026-11-30: they used to stand in their idle pose on the wall).
			if (!Body->bPoseClimbing)
			{
				Body->bPoseClimbing = true;
				Body->RestartLoopAnimation();
			}
			// Screaming to be let in: once the button goes, those still on the rock beg for a door now and then.
			if (Run.bMeltdown && Now >= Rival.NextShout)
			{
				Rival.NextShout = Now + FMath::FRandRange(7.0, 14.0);
				if (FMath::FRand() < 0.7f)
				{
					Arena->RivalSay(Body, TEXT("LET_US_IN"));
				}
			}

			// Once the button goes: the highest gate below them that is not flooding (or the lowest open one).
			if ((Run.bMeltdown && !bWasMeltdown) || (Run.bMeltdown && Rival.Goal < 3 && !Arena->RivalGateOpen(Rival.Goal)) || (Run.bMeltdown && Rival.Goal == 3))
			{
				int32 Pick = -1;
				for (int32 g = 2; g >= 0; --g)
				{
					if (Arena->RivalGateOpen(g) && GateZ[g] <= Rival.GripZ + 300.0f)
					{
						Pick = g;
						break;
					}
				}
				if (Pick < 0)
				{
					for (int32 g = 0; g < 3; ++g)
					{
						if (Arena->RivalGateOpen(g))
						{
							Pick = g;
							break;
						}
					}
				}
				if (Pick >= 0 && Pick != Rival.Goal)
				{
					UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] %s makes for gate %d"), Rival.Name, Pick);
					Rival.Goal = Pick;
				}
			}

			// A slip: their own mistake, now and then. Higher on the rock, the fall is worse.
			if (Now >= Rival.NextSlipRoll)
			{
				Rival.NextSlipRoll = Now + 1.0;
				if (FMath::FRand() < Rival.SlipPerMinute / 60.0f)
				{
					RivalLetGo(Rival, Body, RivalNormal(Face) * 260.0f);
					UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] %s slips at %.0f m"), Rival.Name, HereZ / 100.0f);
					Arena->RivalSay(Body, TEXT("SLIP"), true);
					ADCCGameState::Log(Arena, EDCCLogCategory::Combat, FText::FromString(FString::Printf(TEXT("%s slips."), Rival.Name)));
					continue;
				}
			}

			// Where they are going: a gate's mouth (the gates' face, its middle) or the summit straight up.
			const bool bSummit = Rival.Goal == 3;
			const float WantZ = bSummit ? TopZ : GateZ[Rival.Goal];
			const float WantP = bSummit ? Rival.P : 0.5f + Rival.GateLat / FMath::Max(400.0f, 2.0f * RivalHalf(WantZ, MidZ, WideHalf, NarrowHalf));
			const float Pace = Run.bMeltdown ? 1.8f : 1.0f; // they hurry once it blows
			const float Half = RivalHalf(Rival.GripZ, MidZ, WideHalf, NarrowHalf);
			const float Way = RivalWay(Rival.P, WantP);
			const float StepP = (110.0f * Pace * DeltaSeconds) / FMath::Max(400.0f, Half * 2.0f);
			const float DZ = WantZ - Rival.GripZ;
			float StepZ = (DZ > 0.0f ? Rival.Speed : 160.0f) * Pace * DeltaSeconds;
			float SideStep = 0.0f;
			// Room on the rock (2026-11-30, "they just crawl all over each other"): nobody shares a spot. Someone just above
			// you on your line: wait, and edge sideways round them.
			// (2026-11-30: the sidestep and the pull toward their goal cancelled out exactly, so a rival with someone above
			// and its goal past them hung there for good, and everyone below queued behind it. Now a blocked rival steps
			// aside twice as hard and lets the goal wait; after 4 s held up they climb past anyway.)
			bool bHeldUp = false;
			{
				const FVector Mine = Body->GetActorLocation();
				for (const FMountainRival& Other : Run.Crew)
				{
					const ADCCEnemyCharacter* OB = Other.Body.Get();
					if (&Other == &Rival || !OB || !Other.bGripping)
					{
						continue;
					}
					const FVector D = OB->GetActorLocation() - Mine;
					if (D.Size() < 160.0f)
					{
						if (D.Z > -30.0f && DZ > 0.0f)
						{
							bHeldUp = true;
						}
						const float Away = FVector::DotProduct(D, RivalAlong(Face));
						SideStep += (Away >= 0.0f ? -2.0f : 2.0f) * StepP;
					}
				}
			}
			if (bHeldUp)
			{
				Rival.BlockedSince = Rival.BlockedSince > 0.0 ? Rival.BlockedSince : Now;
				if (Now - Rival.BlockedSince < 4.0)
				{
					StepZ = 0.0f;
				}
			}
			else
			{
				Rival.BlockedSince = 0.0;
				SideStep = 0.0f;
			}

			// Arrived: in through the gate, or up onto the summit.
			if (FMath::Abs(DZ) < 60.0f && FMath::Abs(Way) * Half * 2.0f < 260.0f)
			{
				if (UCapsuleComponent* Capsule = Body->GetCapsuleComponent())
				{
					Capsule->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
				}
				if (UCharacterMovementComponent* Walk = Body->GetCharacterMovement())
				{
					Walk->GravityScale = 1.0f;
					Walk->SetMovementMode(MOVE_Walking);
					Walk->StopMovementImmediately();
				}
				Body->bSiegeFight = false;
				Body->ForgetTarget();
				if (bSummit)
				{
					Arena->AdmitRivalToSummit(Body, Rival.Name);
				}
				else
				{
					Arena->AdmitRivalToMine(Body, Rival.Goal, Rival.Name);
				}
				Run.Crew.RemoveAt(i);
				continue;
			}

			// Players nearby: the old jobs still apply on the way (ropes help, shovers shove, climbers punch).
			const FVector N = RivalNormal(Face);
			bool bSwing = false;
			ADCCCharacterBase* NearestWarmthCrawler = nullptr;
			{
				TArray<ADCCCharacterBase*, TInlineAllocator<8>> Shove;
				float Nearest = TNumericLimits<float>::Max();
				ADCCCharacterBase* NearestCrawler = nullptr;
				for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
				{
					ADCCCharacterBase* Crawler = It->Get() ? Cast<ADCCCharacterBase>(It->Get()->GetPawn()) : nullptr;
					if (!Crawler || !Crawler->IsAlive())
					{
						continue;
					}
					const float Dist = FVector::Dist(Here, Crawler->GetActorLocation());
					if (Dist < Nearest)
					{
						Nearest = Dist;
						NearestCrawler = Crawler;
					}
					// Right next to you only (2026-11-30, Zoe): an arm's length, about level.
					if (Rival.Role == 2 && Crawler->IsClimbing() && FVector::Dist2D(Here, Crawler->GetActorLocation()) < 150.0f
						&& FMath::Abs(Here.Z - Crawler->GetActorLocation().Z) < 120.0f)
					{
						Shove.Add(Crawler);
					}
					if (Rival.Role == 1 && Crawler->IsClimbing() && Crawler->WarmthOf(Body) > -10) // no rope for someone they have gone off
					{
						const float Drop = Here.Z - Crawler->GetActorLocation().Z;
						if (Drop >= 40.0f && Drop <= 1700.0f && FVector::Dist2D(Here, Crawler->GetActorLocation()) <= 220.0f)
						{
							if (Crawler->Stats)
							{
								Crawler->Stats->RecoverStamina(28.0f * DeltaSeconds);
							}
							if (Now >= Rival.RopeToldUntil)
							{
								Rival.RopeToldUntil = Now + 12.0;
								Crawler->NotifyClimber(FText::FromString(FString::Printf(TEXT("%s lowers a rope. It takes your weight."), Rival.Name)));
							}
						}
					}
				}
				// Hostile ones fight; so does anyone in a hurry with you in the way once the mountain goes.
				const bool bHostileNow = Body->bRivalHostile || (Run.bMeltdown && Nearest < 300.0f);
				if (Rival.Role == 2 && Shove.Num() > 0 && bHostileNow)
				{
					if (Rival.ShoveReadyAt <= 0.0 && Now >= Rival.ShoveCooldownUntil)
					{
						Rival.ShoveReadyAt = Now + 0.7;
						Body->Multicast_PlayShove(); // the wind-up is the warning you can see
						for (ADCCCharacterBase* Crawler : Shove)
						{
							Crawler->NotifyClimber(FText::FromString(FString::Printf(TEXT("%s braces to shove you."), Rival.Name)));
						}
					}
					else if (Rival.ShoveReadyAt > 0.0 && Now >= Rival.ShoveReadyAt)
					{
						for (ADCCCharacterBase* Crawler : Shove)
						{
							// Still in reach when the hands land? Climbed away during the brace, you are safe.
							if (FVector::Dist(Body->GetActorLocation(), Crawler->GetActorLocation()) > 200.0f)
							{
								continue;
							}
							Crawler->ForceReleaseClimb();
							Crawler->LaunchCharacter(N * 1100.0f + FVector(0, 0, 180.0f), true, true);
							Crawler->NotifyClimber(FText::FromString(FString::Printf(TEXT("%s shoves you off the wall."), Rival.Name)));
						}
						Rival.ShoveReadyAt = 0.0;
						Rival.ShoveCooldownUntil = Now + 5.0;
					}
				}
				else
				{
					Rival.ShoveReadyAt = 0.0;
				}
				// The ones with guns take a shot at a crawler they can see: short, hurts a little, and the mountain tells you who.
				if (Rival.bRanged && NearestCrawler && Body->bRivalHostile && !Run.bMeltdown && Now >= Rival.NextShotAt && Nearest > 250.0f && Nearest < 2200.0f)
				{
					Rival.NextShotAt = Now + FMath::FRandRange(6.0, 11.0);
					FCollisionQueryParams Sight(SCENE_QUERY_STAT(RivalShot), false);
					Sight.AddIgnoredActor(Body);
					Sight.AddIgnoredActor(NearestCrawler);
					const FVector Muzzle = Here + FVector(0, 0, 70.0f) + N * 40.0f;
					const FVector Aim = NearestCrawler->GetActorLocation() + FVector(0, 0, 30.0f);
					FHitResult Cover;
					if (!World->LineTraceSingleByChannel(Cover, Muzzle, Aim, ECC_Visibility, Sight))
					{
						Body->SetActorRotation(FRotator(0.0f, (Aim - Here).Rotation().Yaw, 0.0f));
						if (FMath::FRand() < 0.6f && NearestCrawler->Stats)
						{
							NearestCrawler->Stats->ApplyDamage(FMath::RandRange(3, 7));
							NearestCrawler->NotifyClimber(FText::FromString(FString::Printf(TEXT("%s takes a shot at you. It hits."), Rival.Name)));
						}
						else
						{
							NearestCrawler->NotifyClimber(FText::FromString(FString::Printf(TEXT("%s takes a shot at you. It misses, barely."), Rival.Name)));
						}
						DrawDebugLine(World, Muzzle, Aim, FColor(255, 210, 90), false, 0.25f, 0, 4.0f);
						UE_LOG(LogTemp, Log, TEXT("[DCC Rivals] %s shoots at %s from %.0f m"), Rival.Name, *NearestCrawler->GetName(), Nearest / 100.0f);
					}
				}
				// A climber who runs into a crawler on the rock takes a swing. They do not leave their route to hunt.
				bSwing = Rival.Role != 1 && Nearest < 180.0f && bHostileNow;
				NearestWarmthCrawler = NearestCrawler;
				if (bSwing && NearestCrawler)
				{
					Body->SetActorRotation(FRotator(0.0f, (NearestCrawler->GetActorLocation() - Here).Rotation().Yaw, 0.0f));
				}
			}

			// Someone saw you steal and has come over to say so: they walk or run up, then carry on.
			if (Body->TickConfront(DeltaSeconds))
			{
				continue;
			}
			// A grudge that was only small things fades, and so does the fight (the two authored ones stay as they are).
			if (Body->bRivalHostile && !Rival.bAuthoredHostile && NearestWarmthCrawler && NearestWarmthCrawler->WarmthOf(Body) > -15)
			{
				Body->bRivalHostile = false;
			}
			Body->bSiegeMarch = true;
			Body->bSiegeFight = bSwing;
			if (bSwing)
			{
				continue; // holding on and punching
			}
			Body->ForgetTarget();
			// Resting: hanging on, catching their breath. The summit takes the fastest of them about 7 minutes.
			if (!Run.bMeltdown)
			{
				if (Now >= Rival.NextRestAt)
				{
					Rival.RestUntil = Now + FMath::FRandRange(8.0, 20.0);
					Rival.NextRestAt = Rival.RestUntil + FMath::FRandRange(30.0, 60.0);
				}
				if (Now < Rival.RestUntil)
				{
					continue;
				}
			}
			Rival.GripZ += FMath::Clamp(DZ, -StepZ, StepZ);
			Rival.GripZ = FMath::Clamp(Rival.GripZ, 60.0f, TopZ); // from the foot now, not 3 m up
			Rival.P = FMath::Fmod(Rival.P + (SideStep != 0.0f ? SideStep : FMath::Clamp(Way, -StepP, StepP)) + 4.0f, 4.0f);
			const FVector Goal = RivalOnRock(World, Origin, Rival.P, Rival.GripZ, MidZ, WideHalf, NarrowHalf);
			if (UCharacterMovementComponent* Move = Body->GetCharacterMovement())
			{
				if (Move->MovementMode != MOVE_Flying)
				{
					Move->SetMovementMode(MOVE_Flying);
					Move->GravityScale = 0.0f;
				}
				Move->StopMovementImmediately();
			}
			// Eased toward the spot: the traced rock is rough, and a corner or a ledge would otherwise snap them about.
			Body->SetActorLocation(FMath::VInterpTo(Body->GetActorLocation(), Goal, DeltaSeconds, 8.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Body->SetActorRotation(FRotator(0.0f, (-RivalNormal(RivalFace(Rival.P))).Rotation().Yaw, 0.0f));
		}
		Run.Outside = Run.Crew.Num();
	}
}

// A rival who joins a crawler's party (2026-12-03) is theirs now: off every list the Mountain steers its rivals by.
void ADCCArcadeClimb::ReleaseFollower(ADCCCharacterBase* Who)
{
	ADCCEnemyCharacter* Body = Cast<ADCCEnemyCharacter>(Who);
	if (!Body)
	{
		return;
	}
	MountainRivals().Crew.RemoveAll([Body](const FMountainRival& R) { return R.Body.Get() == Body; });
	MineFoes.RemoveAll([Body](const FMineFoe& F) { return F.Body.Get() == Body; });
	JunctionWalkers.RemoveAll([Body](const FJunctionWalker& W) { return W.Body.Get() == Body; });
	CanteenSeats.RemoveAll([Body](const FCanteenSeat& S) { return S.Body.Get() == Body; });
	SummitRivals.RemoveAll([Body](const TWeakObjectPtr<ADCCEnemyCharacter>& R) { return R.Get() == Body; });
	CenterRivals.RemoveAll([Body](const TWeakObjectPtr<ADCCEnemyCharacter>& R) { return R.Get() == Body; });
	RivalNextSay.Remove(Body);
}

// ---- The eruption (2026-11-28) ----------------------------------------------------------------------------------
// NARROW_THE_BASE's timeline, from the press (T): T+30 s the lava starts down from the summit; it passes the top door
// (75%) near T+2:00 and the bottom door (25%) near T+6:00. The doors flood at T+6, T+9 and T+12 minutes (top first).
// Caught outside above the lava: knocked down to Fort Tiner with a quarter of your health. Inside a door that has not
// flooded: safe, and paid by how low the door is. The round ends at T+12:30. Not built yet: the corridors behind the
// doors, the Mayor, the elevator, bosses.

float ADCCArcadeClimb::LavaZ() const
{
	if (!IsErupting())
	{
		return TopZ + 1000.0f;
	}
	const float Since = float(ServerTime() - ButtonPressedAt);
	if (Since < 30.0f)
	{
		return TopZ + 60.0f;
	}
	// Twice the first cut's pace (2026-11-28, Zoe: "I wish it would go a little faster"): past the 25% door at T+3:15.
	const float Speed = TopZ * 0.75f / 165.0f;
	return FMath::Max(-100.0f, TopZ - (Since - 30.0f) * Speed);
}

float ADCCArcadeClimb::ElevatorZ() const
{
	return CageNow().Z; // the one cage (Arcade/DCCMountainMine.cpp)
}

FVector ADCCArcadeClimb::ButtonSpot() const
{
	return GetActorLocation() + FVector(NarrowHalf - 350.0f, 0.0f, TopZ);
}

FVector ADCCArcadeClimb::GatePad(int32 Gate) const
{
	const float Z = Gate == 0 ? TopZ * 0.25f : Gate == 1 ? MidZ + 40.0f : TopZ * 0.75f;
	return GetActorLocation() + FVector(HalfWidthAt(Z) + 260.0f, 0.0f, Z);
}

void ADCCArcadeClimb::PressButton(APlayerState* Who, const FString& Name)
{
	if (IsErupting())
	{
		return;
	}
	ButtonPressedAt = ServerTime();
	ButtonPresser = Name;
	UE_LOG(LogTemp, Log, TEXT("[DCC Mountain] %s pressed the Big Red Button"), *Name);
	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(Who
		? FString::Printf(TEXT("Hiss Cranson: %s just pressed the Big Red Button! Denver, the mountain is erupting. Everyone outside, get inside. Now."), *Name)
		: Name == TEXT("The mountain itself")
			? FString(TEXT("Hiss Cranson: Nobody pressed it, so the mountain pressed itself. That's the eruption, Denver. Everyone outside, get inside."))
			: FString::Printf(TEXT("Hiss Cranson: %s, a rival, has pressed the button. The mountain is coming apart. If you are still outside, take the nearest door."), *Name)));
	if (Who)
	{
		AddPoints(Who, 200, TEXT("pressed the Big Red Button"));
		if (ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(Who->GetPawn()))
		{
			if (Crawler->Stats) { Crawler->Stats->AddExperience(150); }
			if (Crawler->Wallet) { Crawler->Wallet->Tell(TEXT("You pressed it. +200 gold. The lava starts down in 30 seconds. RUN.")); }
			Crawler->ReactTo(DCCReactions::MomentWin, false);
		}
	}
	HazardLine = TEXT("THE MOUNTAIN IS ERUPTING. Get to a door before the lava does.");
	HazardLineUntil = ServerTime() + 25.0;
}

void ADCCArcadeClimb::TickEruption()
{
	UWorld* World = GetWorld();
	if (!World || bEruptionOver)
	{
		return;
	}
	const FVector O = GetActorLocation();
	TArray<APlayerController*> Players;
	GetPlayers(Players);

	// The button: anyone standing on it.
	if (!IsErupting())
	{
		for (APlayerController* PC : Players)
		{
			const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
			if (Pawn && PC->PlayerState && FVector::Dist2D(Pawn->GetActorLocation(), ButtonSpot()) < 220.0f
				&& FMath::Abs(Pawn->GetActorLocation().Z - (O.Z + TopZ + 90.0f)) < 250.0f)
			{
				PressButton(PC->PlayerState, PlayerName(PC->PlayerState));
				break;
			}
		}
		return;
	}

	const double Since = ServerTime() - ButtonPressedAt;
	const float Front = LavaZ();
	static const TCHAR* GateNames[] = { TEXT("the Lucky Tuesday Adit"), TEXT("High Camp"), TEXT("the Upper Workings"), TEXT("the Junction") };
	static const int32 GatePoints[] = { 200, 150, 120, 150 }; // x2, x1.5, x1.2 Fame on the gate panel; the Junction by elevator
	const double Now = ServerTime();
	for (APlayerController* PC : Players)
	{
		ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
		APlayerState* PS = PC ? PC->PlayerState : nullptr;
		if (!Crawler || !PS || !Crawler->IsAlive())
		{
			continue;
		}
		const FVector At = Crawler->GetActorLocation();
		const FVector Local = At - O;
		const float Z = Local.Z - 90.0f;
		const float Out = FMath::Max(FMath::Abs(Local.X), FMath::Abs(Local.Y));

		// Inside a door that has not flooded, or down in the Junction: safe, and paid once.
		int32 Door = -1;
		for (int32 g = 0; g < 3; ++g)
		{
			if (FVector::Dist(At, GatePad(g)) < 450.0f && Since < GateLavaArrives(g))
			{
				Door = g;
			}
		}
		// Inside a corridor behind a gate (2026-11-29): the same shelter as standing in its mouth, until it floods.
		const int32 Mine = MineCorridorAt(FVector(Local.X, Local.Y, Z));
		const bool bMineLava = Mine >= 0 && MineLavaAt(Mine, FVector(Local.X, Local.Y, Z));
		if (Mine >= 0 && !bMineLava)
		{
			Door = Mine;
		}
		if (Z < JunctionHeight - 100.0f && Out < JunctionHalf)
		{
			Door = 3;
		}
		if (Door >= 0 && !Sheltered.Contains(PS))
		{
			Sheltered.Add(PS, Door);
			AddPoints(PS, GatePoints[Door], TEXT("made it inside"));
			if (Crawler->Wallet)
			{
				Crawler->Wallet->Tell(FString::Printf(TEXT("Inside %s. Safe from the lava. +%d gold."), GateNames[Door], GatePoints[Door]));
			}
			ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(Door == 3
				? FString::Printf(TEXT("Hiss Cranson: %s rode the express all the way down to the Junction. First class, Denver."), *PlayerName(PS))
				: FString::Printf(TEXT("Hiss Cranson: %s is inside %s. Sensible. Boring, but sensible."), *PlayerName(PS), GateNames[Door])));
		}
		if (const int32* Was = Sheltered.Find(PS))
		{
			if (*Was < 3 && ((Since >= GateLavaArrives(*Was) && FVector::Dist(At, GatePad(*Was)) < 450.0f) || (Mine == *Was && bMineLava)))
			{
				Sheltered.Remove(PS); // a door that flooded with you in it does not keep you
			}
		}

		// The lava (2026-11-28, Zoe: "you shouldn't get sent back to camp, just massively damaged and on fire. It should
		// be possible to survive if you spam healing but otherwise you should die"). Outside the rock (on a face, a
		// ledge, a door's pad or the summit) and above the front: 30% of max health on touching it, then 8% a second
		// while in it. Out of it you burn for 4 s more at 3% a second. Get below the front, then heal.
		// The shaft counts as inside below the summit, and on the car at its mouth until the hatch shuts (so riders are not
		// burned in the first second of the ride, and nobody can stand on the closed hatch to wait the lava out).
		const bool bInShaft = Out < ShaftHalf + 50.0f && (Z < TopZ - 50.0f || IsCageRider(Crawler));
		const bool bInsideRock = bInShaft || (Out < HalfWidthAt(FMath::Max(Z, 0.0f)) - 100.0f && Z < TopZ - 50.0f);
		const bool bOutsideOnMountain = !bInsideRock && Z > 150.0f
			&& Out <= HalfWidthAt(FMath::Max(Z, 0.0f)) + 400.0f && Door < 0;
		const bool bCenterLava = InCenter(Crawler) && CenterLavaAt(FVector(Local.X, Local.Y, 0.0f)); // the Center's channels and flood
		// On the summit deck round the shaft mouth: safe, whatever the front is doing (2026-11-30).
		const bool bOnDeck = FMath::Abs(Local.X) < SummitDeckHalf && FMath::Abs(Local.Y) < SummitDeckHalf && Z > TopZ - 40.0f && Z < TopZ + 600.0f;
		// Over the meadow too, once it has come down (2026-12-07): Fort Tiner is not safe forever.
		const bool bTownLava = !bInsideRock && !InCenter(Crawler) && InTownLava(FVector(Local.X, Local.Y, Z));
		const bool bInLava = (bOutsideOnMountain && Z >= Front && !bOnDeck) || bMineLava || bCenterLava || bTownLava
			|| (CageNow().bLavaIn && IsCageRider(Crawler)); // the cage opened on a flooded floor
		double& Until = BurnUntil.FindOrAdd(PS, -1000.0);
		const bool bWasIn = LavaCaughtAt.Contains(PS) && Now - LavaCaughtAt[PS] < 0.75;
		if (!Crawler->Stats)
		{
			continue;
		}
		// Scott's Lava skin (2026-12-07, Zoe: "Unlock scott's Lava skin ... by having scott jump into the lava after
		// beating the boss"). The skin then makes him immune: he wades through it and does not catch fire.
		if (bInLava && !bWasIn && CenterResult == 1 && Crawler->Wallet)
		{
			Crawler->Wallet->GrantSkin(DCCCosmetics::ScottLavaLook);
		}
		if (Crawler->Stats->GetResistanceLevel(EDCCDamageType::Fire) == EDCCResistanceLevel::Immune)
		{
			Until = -1000.0;
			continue;
		}
		const int32 MaxHp = FMath::Max(1, Crawler->Stats->MaxHitPoints);
		int32 Burn = 0;
		if (bInLava)
		{
			Burn = bWasIn ? FMath::Max(1, FMath::RoundToInt(MaxHp * 0.08f * 0.5f)) : FMath::Max(1, FMath::RoundToInt(MaxHp * 0.30f));
			LavaCaughtAt.Add(PS, Now);
			Until = Now + 4.0;
			if (!bWasIn)
			{
				UDCCAchievementComponent::RecordFor(Crawler, EDCCAchievementStat::LavaDips);
				if (Crawler->Wallet)
				{
					Crawler->Wallet->Tell(Mine >= 0 ? TEXT("THE CORRIDOR IS FLOODING. Heal, and get out of it.")
						: TEXT("YOU'RE IN THE LAVA. Get below it, now, and heal."));
				}
				ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(
					FString::Printf(TEXT("Hiss Cranson: %s is IN the lava! Somebody get that crawler a hose."), *PlayerName(PS))));
				UE_LOG(LogTemp, Log, TEXT("[DCC Mountain] lava burns %s at %.0f m (front %.0f m)"), *PlayerName(PS), Z / 100.0f, Front / 100.0f);
			}
		}
		else if (Now < Until)
		{
			Burn = FMath::Max(1, FMath::RoundToInt(MaxHp * 0.03f * 0.5f)); // on fire
		}
		if (Burn > 0)
		{
			Crawler->Stats->ApplyDamage(Burn, EDCCDamageType::Fire);
		}
	}

	// Who is on fire, for the flames on every machine.
	{
		TArray<TObjectPtr<AActor>> NowBurning;
		for (APlayerController* PC : Players)
		{
			APawn* Pawn = PC ? PC->GetPawn() : nullptr;
			const double* Until = PC && PC->PlayerState ? BurnUntil.Find(PC->PlayerState) : nullptr;
			if (Pawn && Until && Now < *Until)
			{
				NowBurning.Add(Pawn);
			}
		}
		if (NowBurning != Burning)
		{
			Burning = NowBurning;
		}
	}

	// The end of the round: 30 s after the lava reaches the last cage stop (Lucky Tuesday's, about T+8:15).
	// Held while the Center fight runs, and after a win until everyone has taken the stairs (or a minute has gone); a loss
	// lingers 14 s. A cleared floor ends as soon as everyone is through, not at the lava's own time.
	const bool bCenterHolds = bCenterEngaged && (CenterResult == 0 || (CenterResult == 1 && !bCenterFloorDone) || (CenterResult == 2 && ServerTime() - CenterResolvedAt < 14.0));
	// Someone alive in the Junction is on their way to the stairs: wait for them, up to 90 s (2026-12-07, Zoe: the round ended
	// while she stood on the plate "waiting to land on the boss room"; the cage had dropped her there 20 s before the end).
	bool bJunctionHolds = false;
	if (!bCenterEngaged && CenterResult == 0)
	{
		const FVector Plate = GetActorLocation() + CenterStairPlate();
		for (APlayerController* PC : Players)
		{
			const ADCCCharacterBase* Body = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			if (Body && Body->IsAlive() && !Body->IsDowned() && !IsCageRider(Body))
			{
				const FVector D = Body->GetActorLocation() - Plate;
				bJunctionHolds |= D.Size2D() < 2500.0f && FMath::Abs(D.Z) < 500.0f;
			}
		}
		if (bJunctionHolds && JunctionHoldSince < 0.0)
		{
			JunctionHoldSince = Now;
		}
		bJunctionHolds = bJunctionHolds && Now - JunctionHoldSince < 90.0;
	}
	if ((Since >= FMath::Max3(GateFloodSeconds(0), GateFloodSeconds(1), GateFloodSeconds(2)) + 30.0 && !bCenterHolds && !bJunctionHolds) || (bCenterEngaged && CenterResult == 1 && bCenterFloorDone))
	{
		bEruptionOver = true;
		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(
			FString::Printf(TEXT("Hiss Cranson: And that's the mountain. %d crawler%s made it inside. The corridors below are coming in a future episode."),
				Sheltered.Num(), Sheltered.Num() == 1 ? TEXT("") : TEXT("s"))));
		PayEvacuation(); // Gus's hidden quest: only for the crawlers still standing at the end
		PayOut();
		ReturnToLobbyIn(25.0f);
	}
}

// ---- Summoned allies on the wall (2026-11-28) ------------------------------------------------------------------------

float ADCCArcadeClimb::AllyRopeScale(const ADCCCharacterBase* Crawler)
{
	UWorld* World = Crawler ? Crawler->GetWorld() : nullptr;
	if (!World || !Crawler->IsClimbing() || !Crawler->GetPlayerState())
	{
		return 1.0f;
	}
	const FString Me = Crawler->GetPlayerState()->GetPlayerName();
	const FVector At = Crawler->GetActorLocation();
	for (TActorIterator<ADCCSummonedAlly> It(World); It; ++It)
	{
		if (It->IsAlive() && It->SummonerName.Equals(Me, ESearchCase::IgnoreCase))
		{
			const float Up = It->GetActorLocation().Z - At.Z;
			if (Up >= 40.0f && Up <= 600.0f && FVector::Dist2D(It->GetActorLocation(), At) <= 400.0f)
			{
				return 0.5f;
			}
		}
	}
	return 1.0f;
}

void ADCCArcadeClimb::TickClimbingAllies(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const FVector O = GetActorLocation();
	int32 Slot = 0;
	TMap<FString, int32> SlotsUsed;
	for (TActorIterator<ADCCSummonedAlly> It(World); It; ++It)
	{
		ADCCSummonedAlly* Ally = *It;
		if (!Ally || !Ally->IsAlive())
		{
			AlliesOnWall.Remove(Ally);
			continue;
		}
		// Whose ally: the summoner's pawn in this game.
		ADCCCharacterBase* Summoner = nullptr;
		for (FConstPlayerControllerIterator P = World->GetPlayerControllerIterator(); P; ++P)
		{
			APlayerController* PC = P->Get();
			if (PC && PC->PlayerState && PC->PlayerState->GetPlayerName().Equals(Ally->SummonerName, ESearchCase::IgnoreCase))
			{
				Summoner = Cast<ADCCCharacterBase>(PC->GetPawn());
			}
		}
		UCharacterMovementComponent* Move = Ally->GetCharacterMovement();
		UCapsuleComponent* Capsule = Ally->GetCapsuleComponent();
		const bool bWasOn = AlliesOnWall.Contains(Ally);
		const bool bWantOn = Summoner && Summoner->IsAlive() && Summoner->IsClimbing();
		if (bWantOn)
		{
			Slot = SlotsUsed.FindOrAdd(Ally->SummonerName)++;
			const FVector Here = Summoner->GetActorLocation();
			const int32 Face = FaceOf(Here);
			const FVector N = FaceNormal(Face), T = FaceAlong(Face);
			const FVector Local = Here - O;
			const float Z = Local.Z;
			const float Half = HalfWidthAt(FMath::Clamp(Z, 0.0f, TopZ));
			const float Lateral = FVector::DotProduct(Local, T) + (Slot % 2 == 0 ? 250.0f : -250.0f);
			const float Clamped = FMath::Clamp(Lateral, -Half + 80.0f, Half - 80.0f);
			// A little above you, which is where a rope helps; never above the top of the face.
			const float WantZ = FMath::Min(Z + 220.0f + 80.0f * (Slot / 2), Z >= MidZ ? TopZ : MidZ - 60.0f);
			const FVector Want = RockPoint(World, O + N * Half + T * Clamped + FVector(0.0f, 0.0f, WantZ), N, 60.0f);
			if (!Ally->bPoseClimbing)
			{
				Ally->bPoseClimbing = true;
				Ally->RestartLoopAnimation();
			}
			if (!bWasOn)
			{
				AlliesOnWall.Add(Ally);
				Ally->bSiegeMarch = true; // the arena moves it; its own AI stands down
				Ally->bSiegeFight = false;
				if (Move)
				{
					Move->SetMovementMode(MOVE_Flying);
					Move->StopMovementImmediately();
				}
				if (Capsule)
				{
					Capsule->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore);
				}
				// From the ground or a ledge: take the wall right below you, not a teleport up to your hip.
				Ally->SetActorLocation(FVector(Want.X, Want.Y, FMath::Min(Ally->GetActorLocation().Z, Want.Z)));
			}
			// Climb toward the spot at a climber's pace, quicker when far behind.
			const FVector Now = Ally->GetActorLocation();
			const FVector To = Want - Now;
			const float Speed = FMath::Clamp(To.Size() * 1.5f, 80.0f, 900.0f);
			const FVector Step = To.GetClampedToMaxSize(Speed * DeltaSeconds);
			Ally->SetActorLocation(Now + Step);
			Ally->SetActorRotation(FRotator(0.0f, (-N).Rotation().Yaw, 0.0f));
			continue;
		}
		if (bWasOn)
		{
			// Off the wall with you: down beside you (or straight down if you are gone), landing softly.
			AlliesOnWall.Remove(Ally);
			Ally->bPoseClimbing = false;
			Ally->RestartLoopAnimation();
			Ally->bSiegeMarch = false;
			if (Capsule)
			{
				Capsule->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
			}
			if (Move)
			{
				Move->SetMovementMode(MOVE_Falling);
			}
			Ally->ForgetFall(6.0);
			if (Summoner && Summoner->IsAlive())
			{
				const FVector Side = Summoner->GetActorLocation() + Summoner->GetActorRightVector() * (Slot % 2 == 0 ? 150.0f : -150.0f) + FVector(0, 0, 60);
				Ally->TeleportTo(Side, Summoner->GetActorRotation(), false, true);
			}
		}
	}
}

void ADCCArcadeClimb::ServerTick(float DeltaSeconds)
{
	TickIntroLoad();
	TickIntroServer();
	if (IsIntroRunning())
	{
		TickBirds(DeltaSeconds); // the raptors circle in the shots
		if (DCCMountainRun(GetWorld()))
		{
			TickMountainRivals(this, DeltaSeconds, ServerTime() - StartedAt, TopZ, MidZ, WideHalf, NarrowHalf); // spawns them, then waits
		}
		return;
	}
	if (!bPaidOut)
	{
		TickRocks();
		TickBirds(DeltaSeconds);
		TeamTimer -= DeltaSeconds;
		if (TeamTimer <= 0.0f)
		{
			TickHazardsAndTeam(0.25f - TeamTimer);
			TeamTimer = 0.25f;
		}
	}

	if (DCCMountainRun(GetWorld()))
	{
		TickMountainRivals(this, DeltaSeconds, ServerTime() - StartedAt, TopZ, MidZ, WideHalf, NarrowHalf);
		TickMineFoes(DeltaSeconds);
		TickCage();
		TickCenter(DeltaSeconds);
	}
	TickClimbingAllies(DeltaSeconds);
	TickRopePoints();
	TickJunctionWalkers();

	RefreshTimer -= DeltaSeconds;
	if (RefreshTimer > 0.0f)
	{
		return;
	}
	RefreshTimer = 0.5f;

	const float Elapsed = static_cast<float>(ServerTime() - StartedAt);
	const bool bMountain = DCCMountainRun(GetWorld());
	if (bMountain)
	{
		TickEruption();
		TickMine();
		TickMeadow();
		TickGrotto();
	}
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	TArray<FString> Rows;
	int32 Present = 0;
	for (APlayerController* PC : Players)
	{
		const APawn* Pawn = PC->GetPawn();
		APlayerState* PlayerState = PC->PlayerState;
		if (!Pawn || !PlayerState)
		{
			continue;
		}
		++Present;
		if (!SessionBest.Contains(PlayerState))
		{
			UE_LOG(LogTemp, Verbose, TEXT("[DCC Climb] %s starts at %s (fort centre %s), facing %.0f"), *PlayerName(PlayerState),
				*Pawn->GetActorLocation().ToCompactString(), *FortCenter().ToCompactString(), Pawn->GetActorRotation().Yaw);
		}
		const float Height = FMath::Clamp(Pawn->GetActorLocation().Z - GetActorLocation().Z - 90.0f, 0.0f, TopZ);
		float Feet = TrailheadFeet + (SummitFeet - TrailheadFeet) * Height / TopZ; // the trailhead is not at sea level

		// A point for every new 100 ft of your best this round.
		float& Best = SessionBest.FindOrAdd(PlayerState, TrailheadFeet);
		if (IsCageRider(Pawn))
		{
			Feet = FMath::Min(Feet, Best); // riding the cage up is not climbing
		}
		const int32 OldBuckets = FMath::FloorToInt((Best - TrailheadFeet) / 100.0f);
		const int32 NewBuckets = FMath::FloorToInt((Feet - TrailheadFeet) / 100.0f);
		if (NewBuckets > OldBuckets)
		{
			AddPoints(PlayerState, NewBuckets - OldBuckets, TEXT("height"));
			// Climbing experience: a little for every new 100 ft, so it climbs as you do.
			if (const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(Pawn); Crawler && Crawler->Stats)
			{
				Crawler->Stats->AddExperience(2 * (NewBuckets - OldBuckets));
			}
		}
		if (Feet > Best)
		{
			if (Feet > Best + 50.0f)
			{
				DCCProfile::RecordBest(PlayerState, TEXT("Climb"), TEXT("BestHeight"), FMath::RoundToFloat(Feet));
			}
			Best = Feet;
		}

		// The Mountain's summit pays its first-clear prize too (2026-12-08): the banner promised the fire axe there and
		// nothing gave it. Climbing counts; riding the cage up does not, so anyone seen in the cage before the top is out.
		if (bMountain && IsCageRider(Pawn) && !Summited.Contains(PlayerState))
		{
			RodeCageUp.Add(PlayerState);
		}
		if (bMountain && Height >= TopZ - 60.0f && !Summited.Contains(PlayerState) && !RodeCageUp.Contains(PlayerState))
		{
			Summited.Add(PlayerState);
			DCCProfile::Add(PlayerState, TEXT("Climb"), TEXT("Summits"), 1.0f);
			UE_LOG(LogTemp, Log, TEXT("[DCC Climb] %s stands on the Mountain's summit"), *PlayerName(PlayerState));
			if (ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(PlayerState->GetPawn()))
			{
				Crawler->ReactTo(DCCReactions::MomentWin, false);
				if (Crawler->Wallet)
				{
					Crawler->Wallet->Tell(TEXT("SUMMIT!"));
				}
			}
			DCCArcade::CompleteSeriesQuest(PlayerState, TEXT("Climb"), DCCArcade::SeriesQuestXp());
		}
		if (!bMountain && Height >= TopZ - 60.0f && !Summited.Contains(PlayerState))
		{
			Summited.Add(PlayerState);
			if (ADCCCharacterBase* Climber = Cast<ADCCCharacterBase>(PlayerState->GetPawn()))
			{
				Climber->ReactTo(DCCReactions::MomentWin, false);
			}
			DCCProfile::Add(PlayerState, TEXT("Climb"), TEXT("Summits"), 1.0f);
			DCCProfile::RecordBest(PlayerState, TEXT("Climb"), TEXT("FastestSummit"), Elapsed, /*bHigherIsBetter=*/false);
			AddPoints(PlayerState, 100, TEXT("summit"));
			if (!bFirstSummitTaken)
			{
				bFirstSummitTaken = true;
				AddPoints(PlayerState, 50, TEXT("first to the top"));
			}
			AddPoints(PlayerState, FMath::Max(0, FMath::RoundToInt((RoundSeconds - Elapsed) / 4.0f)), TEXT("beat the clock"));

			// The celebration: fanfare, banner and fireworks over the peak, for everyone.
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (ADCCFireworks* Show = GetWorld()->SpawnActorDeferred<ADCCFireworks>(ADCCFireworks::StaticClass(),
				FTransform(GetActorLocation() + FVector(0, 0, TopZ + 200.0f)), nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				Show->Seed = FMath::Rand();
				Show->Climber = PlayerName(PlayerState);
				Show->FinishSpawning(FTransform(GetActorLocation() + FVector(0, 0, TopZ + 200.0f)));
			}
			if (const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(Pawn))
			{
				if (Crawler->Stats)
				{
					Crawler->Stats->AddExperience(150);
				}
				if (Crawler->Skills)
				{
					Crawler->Skills->MarkSkillUsed(TEXT("Climbing"));
				}
				if (Crawler->Wallet)
				{
					Crawler->Wallet->Tell(TEXT("SUMMIT!  +150 climbing XP"));
				}
				if (DCCArcade::CompleteSeriesQuest(PlayerState, TEXT("Climb"), DCCArcade::SeriesQuestXp()))
				{
					// First time up: the camp finds the mine while you are still on the peak.
					HazardLine = TEXT("Camp radio: Vaughn followed a drone into a mine under the pasture. Ask Fort Tiner.");
					HazardLineUntil = ServerTime() + 20.0;
				}
			}
		}
		Rows.Add(FString::Printf(TEXT("%s %s ft%s"), *PlayerName(PlayerState), *FText::AsNumber(FMath::RoundToInt(Feet)).ToString(),
			Summited.Contains(PlayerState) ? TEXT(" (SUMMIT)") : TEXT("")));
	}

	const bool bEveryoneUp = Present > 0 && Summited.Num() >= Present;
	if (bEveryoneUp && !bTeamBonusPaid && Present > 1)
	{
		bTeamBonusPaid = true;
		for (const TWeakObjectPtr<APlayerState>& Climber : Summited)
		{
			AddPoints(Climber.Get(), 50, TEXT("the whole crew made it"));
		}
	}

	Title = bMountain ? TEXT("THE MOUNTAIN  -  race to the center") : TEXT("FOURTEENER  -  get everyone to the summit");
	Accent = FLinearColor(0.55f, 0.85f, 1.0f);
	StatusLines.Reset();
	// The key line (the HUD shows only this one): heights, then the time left.
	// On the Mountain the doors on the face replace the daylight clock.
	FString GateHere;
	if (bMountain)
	{
		const FVector O = GetActorLocation();
		struct FGate { const TCHAR* Name; const TCHAR* Risk; const TCHAR* Fame; float Z; float Half; };
		const FGate Gates[] = {
			{ TEXT("Lucky Tuesday Adit"), TEXT("ILL-ADVISED"), TEXT("x2 Fame"), TopZ * 0.25f, WideHalf },
			{ TEXT("High Camp"), TEXT("SPICY"), TEXT("x1.5 Fame"), MidZ + 40.0f, WideHalf },
			{ TEXT("Upper Workings"), TEXT("SENSIBLE"), TEXT("x1.2 Fame"), TopZ * 0.75f, NarrowHalf },
		};
		for (APlayerController* PC : Players)
		{
			const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
			if (!Pawn)
			{
				continue;
			}
			for (const FGate& Gate : Gates)
			{
				const FVector Pad = O + FVector(Gate.Half + 260.0f, 0.0f, Gate.Z);
				if (FVector::Dist(Pawn->GetActorLocation(), Pad) < 450.0f)
				{
					const int32 Index = int32(&Gate - Gates);
					const double Since = IsErupting() ? ServerTime() - ButtonPressedAt : -1.0;
					if (Since >= 0.0)
					{
						const int32 Left = FMath::Max(0, FMath::CeilToInt(GateLavaArrives(Index) - float(Since)));
						const int32 Stop = FMath::Max(0, FMath::CeilToInt(GateFloodSeconds(Index) - float(Since)));
						GateHere = Left > 0
							? FString::Printf(TEXT("%s. Safe inside. %s. Lava at this door in %d:%02d: then it fills the tunnel, mouth first."), Gate.Name, Gate.Fame, Left / 60, Left % 60)
							: Stop > 0 ? FString::Printf(TEXT("%s: lava in the tunnel. It reaches the cage stop in %d:%02d."), Gate.Name, Stop / 60, Stop % 60)
							: FString::Printf(TEXT("%s is flooded. Find another way down."), Gate.Name);
					}
					else
					{
						const int32 Levels = MineCorridors().IsValidIndex(Index) ? MineCorridors()[Index].Levels.Num() : 0;
						GateHere = FString::Printf(TEXT("%s. %s. %s. Inside: %d levels down to a cage stop on the shaft."),
							Gate.Name, Gate.Risk, Gate.Fame, Levels);
					}
				}
			}
		}
	}
	if (!GateHere.IsEmpty())
	{
		StatusLines.Add(GateHere);
	}
	else if (bMountain)
	{
		bool bMeltdown = false;
		int32 Rivals = 0;
		int32 MeltdownIn = 0;
		MountainRivalStatus(bMeltdown, Rivals, MeltdownIn, Elapsed);
		if (IsErupting())
		{
			const float Lava = LavaZ();
			const float LavaFeet = TrailheadFeet + (SummitFeet - TrailheadFeet) * FMath::Clamp(Lava, 0.0f, TopZ) / TopZ;
			StatusLines.Add(Lava >= TopZ
				? FString::Printf(TEXT("ERUPTION. %s pressed the button. The lava is coming. Get to a door."), *ButtonPresser)
				: FString::Printf(TEXT("ERUPTION. Lava at %s ft and falling. Outside above it is out. Get to a door."), *FText::AsNumber(FMath::RoundToInt(LavaFeet)).ToString()));
		}
		else
		{
			StatusLines.Add(FString::Printf(TEXT("%s     %d other crawlers. The button is on the summit. A rival crew presses it in %d:%02d"),
				*FString::Join(Rows, TEXT("     ")), Rivals, MeltdownIn / 60, MeltdownIn % 60));
		}
	}
	else
	{
		const float ClimbLeft = FMath::Max(0.0f, RoundSeconds - Elapsed);
		StatusLines.Add(FString::Printf(TEXT("%s     %d:%02d left"), *FString::Join(Rows, TEXT("     ")),
			FMath::FloorToInt(ClimbLeft / 60.0f), FMath::FloorToInt(FMath::Fmod(ClimbLeft, 60.0f))));
	}
	if (!HazardLine.IsEmpty() && ServerTime() < HazardLineUntil)
	{
		StatusLines.Add(TEXT("!") + HazardLine); // "!" = an alert: it shows even after the status box steps aside
	}
	// Old Gus's quest, once asked (2026-12-08): who is still to talk round. The QUESTS page has the whole of it.
	if (EvacStage == 1)
	{
		const TCHAR* Names[] = { TEXT("Dusty"), TEXT("Ma Ore"), TEXT("Gus"), TEXT("Bea") }; // EvacIndex order
		TArray<FString> Left;
		int32 Going = 0;
		for (int32 i = 0; i < EvacCount; ++i)
		{
			if (EvacAgreed & (1 << i))
			{
				++Going;
			}
			else if (!(EvacLost & (1 << i)))
			{
				Left.Add(Names[i]);
			}
		}
		StatusLines.Add(Left.IsEmpty()
			? FString::Printf(TEXT("GET OUT OF DODGE: %d of %d leaving. Now get out alive."), Going, EvacCount)
			: FString::Printf(TEXT("GET OUT OF DODGE: %d of %d leaving. Talk round: %s."), Going, EvacCount, *FString::Join(Left, TEXT(", "))));
	}

	if (!bMountain && (bEveryoneUp || Elapsed >= RoundSeconds))
	{
		StatusLines.Add(bEveryoneUp ? TEXT("!Everyone made the summit!") : TEXT("!Out of daylight."));
		PayOut();
		ReturnToLobbyIn(25.0f);
	}
}

// ===========================================================================
// Repo Rally (a shift in the city: aim the hook, tow the mark to the yard)
// ===========================================================================

namespace
{
	struct FRepoRole
	{
		const TCHAR* Name;
		float Cost;
		float Pace;
		float Engine;
		float Hook;
		float Line;
		float Burn;
		float BoostExtra;
		bool bNet;
	};

	const FRepoRole& RepoRole(int32 Role)
	{
		static const FRepoRole Roles[] = {
			// Hook is reel speed. Line is how far the aimed shot reaches.
			{ TEXT("Stock"),  0.0f,  0.52f, 1.00f, 1.00f, 4500.0f, 1.00f, 0.0f, false },
			{ TEXT("Runner"), 22.0f, 0.52f, 1.22f, 0.72f, 3200.0f, 1.15f, 0.0f, false },
			{ TEXT("Net"),    22.0f, 0.48f, 1.00f, 1.00f, 4200.0f, 1.00f, 0.0f, true },
			{ TEXT("Winch"),  28.0f, 0.48f, 1.00f, 1.50f, 6500.0f, 1.00f, 0.0f, false },
			{ TEXT("Tank"),   16.0f, 0.50f, 1.00f, 1.00f, 4500.0f, 0.55f, 0.8f, false },
		};
		return Roles[FMath::Clamp(Role, 0, 4)];
	}

	const TCHAR* MarkNames[] = {
		TEXT("Hot Check"), TEXT("Unpaid Tab"), TEXT("Skip Week"), TEXT("Courtesy Car"),
		TEXT("Broken Lease"), TEXT("No Insurance"), TEXT("Cash Only"), TEXT("Final Notice"),
		TEXT("Short Pay"), TEXT("After Hours"),
	};
}

FVector2D ADCCArcadeKart::GasOffset(int32 Index)
{
	// Just off the intersection, on the shoulder, clear of the wider asphalt.
	const float Off = RoadHalf + 1600.0f;
	return Index == 0
		? FVector2D(StreetSpacing + Off, -StreetSpacing + Off)
		: FVector2D(-StreetSpacing - Off, StreetSpacing - Off);
}

FVector2D ADCCArcadeKart::YardOffset()
{
	// The southwest block, between the outer streets. That block is the yard.
	const float At = (-StreetRadius + 0.5f) * StreetSpacing;
	return FVector2D(At, At);
}

ADCCArcadeArena::FSky ADCCArcadeKart::GetSky() const
{
	FSky Sky;
	// Night, with the last of a synthwave sunset on the horizon (2026-11-13: "a nice night sky"): the sun
	// just down, a deep violet sky, low purple haze. Stars and a moon are built in BuildStreetFun.
	Sky.SunPitch = 7.0f; // just below the horizon: a glow on the skyline, a dark sky above
	Sky.SunIntensity = 1.1f;
	Sky.SunColour = FLinearColor(1.0f, 0.35f, 0.55f);
	// 2026-11-14 ("it is still really dark"): the sky fill is what lights the streets between the neon. The
	// captured night sky is dim, so this is high; the exposure is pinned in BuildStreetFun (DCC.RallyExposure).
	Sky.SkyIntensity = 2.6f;
	Sky.FogColour = FLinearColor(0.36f, 0.14f, 0.48f);
	Sky.FogDensity = 0.004f;
	return Sky;
}

FVector ADCCArcadeKart::Crossing(int32 Ix, int32 Iy) const
{
	const FVector O = GetActorLocation();
	return O + FVector(Ix * StreetSpacing, Iy * StreetSpacing, 160.0f);
}

void ADCCArcadeKart::FillRoute(int32 Which, TArray<FVector>& Out) const
{
	Out.Reset();
	const int32 R = StreetRadius;
	auto Add = [&](int32 X, int32 Y) { Out.Add(Crossing(X, Y)); };
	switch (Which & 3)
	{
	case 0: // the long way around the outside
		Add(-R, -R); Add(R, -R); Add(R, R); Add(-R, R);
		break;
	case 1: // north-south snake, off the yard
		Add(-R, -1); Add(R, -1); Add(R, 0); Add(-R, 0); Add(-R, 1); Add(R, 1);
		break;
	case 2:
		Add(-1, -R); Add(-1, R); Add(0, R); Add(0, -R); Add(1, -R); Add(1, R);
		break;
	default:
		Add(-1, -1); Add(1, -1); Add(1, 1); Add(-1, 1);
		break;
	}
}

FTransform ADCCArcadeKart::GridSlot(int32 Index) const
{
	const FVector Yard = GetActorLocation() + FVector(YardOffset().X, YardOffset().Y, 160.0f);
	const int32 Row = Index / 2;
	const float Side = (Index % 2 == 0) ? -460.0f : 460.0f;
	return FTransform(FRotator::ZeroRotator, Yard + FVector(-1600.0f - Row * 820.0f, Side, 0.0f));
}

void ADCCArcadeKart::GetStartTransforms(TArray<FTransform>& Out) const
{
	// Behind your truck, not inside it (2026-11-13: the view opened inside the car for a few seconds
	// until you were seated). The truck itself still spawns on GridSlot.
	for (int32 i = 0; i < 8; ++i)
	{
		FTransform Slot = GridSlot(i);
		Slot.AddToTranslation(FVector(-1100.0f, 0.0f, 120.0f));
		Out.Add(Slot);
	}
}

ATextRenderActor* ADCCArcadeKart::Label(const FVector& At, float Yaw, const FString& Text, const FColor& Colour, float Size)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}
	const FTransform Transform(FRotator(0.0f, Yaw, 0.0f), At);
	ATextRenderActor* Actor = World->SpawnActorDeferred<ATextRenderActor>(ATextRenderActor::StaticClass(), Transform);
	if (!Actor)
	{
		return nullptr;
	}
	Actor->SetReplicates(false);
	if (UTextRenderComponent* Render = Actor->GetTextRender())
	{
		Render->SetText(FText::FromString(Text));
		Render->SetTextRenderColor(Colour);
		Render->SetHorizontalAlignment(EHTA_Center);
		Render->SetVerticalAlignment(EVRTA_TextCenter);
		Render->SetWorldSize(Size);
	}
	Actor->FinishSpawning(Transform);
	LocalActors.Add(Actor);
	return Actor;
}

void ADCCArcadeKart::BuildLocal()
{
	DressCity();
	DressStreetLife();
	DressUrbanClutter();
	BuildStreetFun();
	SpawnWalkers();

	// Eight loose cans on the crossings. They are not the station pumps, and they do not touch the tab.
	const FLinearColor CanGreen(0.20f, 0.85f, 0.28f);
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector At = Crossing((i % 4) - 1, (i / 4) * 2 - 1) + FVector(700.0f, 280.0f, 30.0f);
		if (AActor* Can = Block(At, FVector(36.0f, 24.0f, 46.0f), CanGreen, 18.0f, false))
		{
			Can->Tags.Add(FName(*FString::Printf(TEXT("GasCan%d"), i)));
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Drive] gas cans: 8 placed, +28 fuel, cap 1.6x the rated tank"));
}

void ADCCArcadeKart::DressCity()
{
	// A vaporwave city at dusk (2026-11-13, Zoe: "our cool futuristic vaporwave city style", "much more highly
	// decorated"). Real models from Synthwave_city / Cyberpunk_City / Sci_Fi_city; neon from Synthwave's MI_neon_*.
	// The grid, the yard, the bays, the pumps and the stations are where the shift's code expects them.
	const FVector O = GetActorLocation();
	const FLinearColor Ground(0.035f, 0.02f, 0.05f);
	const FLinearColor Asphalt(0.03f, 0.03f, 0.045f);
	const FLinearColor Night(0.06f, 0.04f, 0.09f);
	const FLinearColor Magenta(1.0f, 0.2f, 0.85f);
	const FLinearColor Cyan(0.2f, 0.9f, 1.0f);
	const FLinearColor Amber(1.0f, 0.6f, 0.2f);
	static const TCHAR* NeonA = TEXT("/Game/Synthwave_city/Material/MI_neon_1");
	static const TCHAR* NeonB = TEXT("/Game/Synthwave_city/Material/MI_neon_4");
	static const TCHAR* Buildings[] = {
		TEXT("/Game/Synthwave_city/Meshes/Buildings/SM_building_01"), TEXT("/Game/Synthwave_city/Meshes/Buildings/SM_building_03"),
		TEXT("/Game/Synthwave_city/Meshes/Buildings/SM_building_05"), TEXT("/Game/Synthwave_city/Meshes/Buildings/SM_building_07"),
		TEXT("/Game/Synthwave_city/Meshes/Buildings/SM_building_09"), TEXT("/Game/Synthwave_city/Meshes/Buildings/SM_building_11"),
		TEXT("/Game/Cyberpunk_City/Meshes/Background_buildings/SM_building_05"), TEXT("/Game/Cyberpunk_City/Meshes/Background_buildings/SM_building_08"),
		TEXT("/Game/Cyberpunk_City/Meshes/Background_buildings/SM_building_11"), TEXT("/Game/Synthwave_city/Meshes/Buildings/SM_dome_building"),
	};
	static const TCHAR* Adverts[] = {
		TEXT("/Game/Synthwave_city/Meshes/Advertisements/SM_advertisement_02"), TEXT("/Game/Synthwave_city/Meshes/Advertisements/SM_advertisement_05"),
		TEXT("/Game/Synthwave_city/Meshes/Advertisements/SM_advertisement_08"),
	};
	static const TCHAR* Holos[] = {
		TEXT("/Game/Cyberpunk_City/Meshes/Hologram/SM_hologram_02"), TEXT("/Game/Cyberpunk_City/Meshes/Hologram/SM_hologram_05"),
		TEXT("/Game/Cyberpunk_City/Meshes/Hologram/SM_hologram_09"),
	};
	static const TCHAR* Parked[] = {
		TEXT("/Game/Synthwave_city/Meshes/Car/SM_car_B"), TEXT("/Game/Synthwave_city/Meshes/Car/SM_car_B1"),
		TEXT("/Game/Synthwave_city/Meshes/Car/SM_car_B2"), TEXT("/Game/Synthwave_city/Meshes/Car/SM_car_02"),
	};
	static const TCHAR* Palm = TEXT("/Game/Synthwave_city/Meshes/Tree/SM_palm_tree_01");
	static const TCHAR* Palm2 = TEXT("/Game/Synthwave_city/Meshes/Tree/SM_palm_tree_02");
	static const TCHAR* Lamp = TEXT("/Game/Synthwave_city/Meshes/Street_lamp/SM_street_lamp");
	FRandomStream R(1985);

	Block(O + FVector(0, 0, -50), FVector(MapHalf * 2.0f, MapHalf * 2.0f, 80), Ground);
	// A low wall so a truck that leaves the map bumps, instead of driving off the slab.
	const float Wall = MapHalf - 1500.0f;
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		if (AActor* W = Block(O + FVector(0, Side * Wall, 120), FVector(MapHalf * 2.0f, 400, 280), Night)) { Paint(W, NeonA); }
		if (AActor* W = Block(O + FVector(Side * Wall, 0, 120), FVector(400, MapHalf * 2.0f, 280), Night)) { Paint(W, NeonB); }
	}

	// The far horizon: the big striped sun and a range of wireframe-ish mountains, beyond the wall.
	Prop(TEXT("/Game/Synthwave_city/Meshes/Sun/SM_sun"), O + FVector(MapHalf + 30000.0f, 0, -2000), 90.0f, FVector(0, 0, 36000));
	for (int32 m = -2; m <= 2; ++m)
	{
		Prop(m % 2 ? TEXT("/Game/Synthwave_city/Meshes/Mountain/SM_mountain") : TEXT("/Game/Synthwave_city/Meshes/Mountain/SM_mountain_02"),
			O + FVector(MapHalf + 12000.0f, m * 22000.0f, -200), 90.0f, FVector(0, 26000, 9000));
	}

	// Roads: dark asphalt, a glowing edge on each side, dashes down the middle, lamps and palms on the curb.
	const float RoadLen = (StreetRadius * 2) * StreetSpacing + 6000.0f;
	int32 LampCount = 0;
	for (int32 i = -StreetRadius; i <= StreetRadius; ++i)
	{
		const float At = i * StreetSpacing;
		for (int32 Axis = 0; Axis < 2; ++Axis)
		{
			const FVector Along = Axis == 0 ? FVector(1, 0, 0) : FVector(0, 1, 0);
			const FVector Across = Axis == 0 ? FVector(0, 1, 0) : FVector(1, 0, 0);
			const FVector Mid = O + Across * At;
			Block(Mid + FVector(0, 0, 8), Axis == 0 ? FVector(RoadLen, RoadHalf * 2.0f, 16) : FVector(RoadHalf * 2.0f, RoadLen, 16), Asphalt);
			for (int32 Edge = -1; Edge <= 1; Edge += 2)
			{
				const FVector EdgeAt = Mid + Across * (Edge * (RoadHalf - 50.0f)) + FVector(0, 0, 18);
				if (AActor* Strip = Block(EdgeAt, Axis == 0 ? FVector(RoadLen, 40, 6) : FVector(40, RoadLen, 6), Edge < 0 ? Magenta : Cyan, 0.0f, false))
				{
					Paint(Strip, Edge < 0 ? NeonA : NeonB);
				}
			}
			for (float D = -RoadLen * 0.5f + 1500.0f; D < RoadLen * 0.5f; D += 2400.0f)
			{
				Block(Mid + Along * D + FVector(0, 0, 18), Axis == 0 ? FVector(700, 40, 4) : FVector(40, 700, 4), FLinearColor(0.9f, 0.85f, 1.0f), 0.0f, false);
			}
			// Curb dressing every 5 m along both sides, skipping the crossings.
			for (float D = -RoadLen * 0.5f + 2500.0f; D < RoadLen * 0.5f - 2500.0f; D += 5000.0f)
			{
				const float ToCrossing = FMath::Abs(FMath::Fmod(D + StreetSpacing * 10.0f, StreetSpacing) - StreetSpacing * 0.5f);
				if (ToCrossing > StreetSpacing * 0.5f - (RoadHalf + 1200.0f))
				{
					continue;
				}
				for (int32 Edge = -1; Edge <= 1; Edge += 2)
				{
					const FVector Curb = Mid + Along * D + Across * (Edge * (RoadHalf + 500.0f));
					const bool bLamp = (FMath::RoundToInt(D / 5000.0f) + Edge) % 2 == 0;
					if (bLamp)
					{
						Prop(Lamp, Curb, (Across * -Edge).Rotation().Yaw, FVector(0, 0, 900));
						if (LampCount++ % 4 == 0)
						{
							Light(Curb + FVector(0, 0, 820) - Across * Edge * 300.0f, Edge < 0 ? Magenta : Cyan, 5000.0f, 2600.0f);
						}
					}
					else
					{
						Prop(R.FRand() < 0.5f ? Palm : Palm2, Curb, R.FRandRange(0.0f, 360.0f), FVector(0, 0, R.FRandRange(900.0f, 1400.0f)));
					}
				}
			}
			// Parked and abandoned cars in the lanes: you steer around them.
			for (int32 Seg = -StreetRadius; Seg < StreetRadius; ++Seg)
			{
				for (int32 c = 0; c < 2; ++c)
				{
					const float D = (Seg + 0.5f) * StreetSpacing + R.FRandRange(-6000.0f, 6000.0f);
					// Shoulder, inside the asphalt and outside the lane traffic uses (±550).
					const float Lane = (R.FRand() < 0.5f ? -1.0f : 1.0f) * R.FRandRange(RoadHalf - 750.0f, RoadHalf - 450.0f);
					const FVector Spot = Mid + Along * D + Across * Lane;
					const FVector2D Local(Spot.X - O.X, Spot.Y - O.Y);
					const FVector2D YardAt = YardOffset();
					bool bClear = FVector2D::Distance(Local, YardAt) > 9000.0f;
					for (int32 g = 0; g < 2; ++g)
					{
						bClear = bClear && FVector2D::Distance(Local, GasOffset(g)) > 4000.0f;
					}
					if (!bClear)
					{
						continue;
					}
					const float Yaw = Along.Rotation().Yaw + R.FRandRange(-25.0f, 25.0f) + (R.FRand() < 0.5f ? 180.0f : 0.0f);
					Prop(Parked[R.RandRange(0, UE_ARRAY_COUNT(Parked) - 1)], Spot, Yaw, FVector(640, 360, 0));
					if (AActor* Hit = Block(Spot + FVector(0, 0, 90), FVector(620, 300, 180), Asphalt, Yaw, true))
					{
						Hit->SetActorHiddenInGame(true);
					}
				}
			}
		}
	}

	// The blocks: towers and domes, billboards, holograms on the corners.
	for (int32 Ix = -StreetRadius; Ix < StreetRadius; ++Ix)
	{
		for (int32 Iy = -StreetRadius; Iy < StreetRadius; ++Iy)
		{
			if (Ix == -StreetRadius && Iy == -StreetRadius)
			{
				continue; // the yard
			}
			const FVector Cell = O + FVector((Ix + 0.5f) * StreetSpacing, (Iy + 0.5f) * StreetSpacing, 0);
			const float Lot = StreetSpacing - (RoadHalf + 700.0f) * 2.0f;
			Block(Cell + FVector(0, 0, 4), FVector(Lot, Lot, 10), Night, 0.0f, false);
			for (int32 q = 0; q < 4; ++q)
			{
				if (R.FRand() < 0.15f)
				{
					continue; // a gap, so the skyline is not a wall
				}
				const FVector Spot = Cell + FVector((q % 2 ? 1 : -1) * TowerInset, (q / 2 ? 1 : -1) * TowerInset, 0);
				const float H = R.FRandRange(6000.0f, 16000.0f);
				Prop(Buildings[R.RandRange(0, UE_ARRAY_COUNT(Buildings) - 1)], Spot, R.RandRange(0, 3) * 90.0f, FVector(TowerFit, TowerFit, H), true);
			}
			const float Walk = StreetSpacing * 0.5f - RoadHalf - 700.0f;
			Prop(Adverts[R.RandRange(0, UE_ARRAY_COUNT(Adverts) - 1)], Cell + FVector(-Walk, R.FRandRange(-4000.0f, 4000.0f), 0), 90.0f, FVector(0, 0, 2200));
			Prop(Holos[R.RandRange(0, UE_ARRAY_COUNT(Holos) - 1)], Cell + FVector(Walk * 0.55f, Walk * 0.55f, 0), R.FRandRange(0.0f, 360.0f), FVector(0, 0, 1400));
			Light(Cell + FVector(Walk * 0.55f, Walk * 0.55f, 900), (Ix + Iy) % 2 ? Magenta : Cyan, 6000.0f, 2400.0f);
		}
	}

	// Two street stations. The canopy does not collide: you drive under it and sit.
	for (int32 g = 0; g < 2; ++g)
	{
		const FVector2D Off = GasOffset(g);
		const FVector At = O + FVector(Off.X, Off.Y, 0);
		Block(At + FVector(0, 0, 20), FVector(2800, 2200, 20), Night, 0.0f, false);
		if (AActor* Canopy = Block(At + FVector(0, 0, 520), FVector(3000, 2400, 80), Magenta, 0.0f, false)) { Paint(Canopy, NeonA); Canopies.Add(Canopy); }
		for (int32 c = 0; c < 4; ++c)
		{
			Block(At + FVector(c % 2 ? 1100 : -1100, c / 2 ? 900 : -900, 260), FVector(80, 80, 520), Night, 0.0f, false);
		}
		Label(At + FVector(0, -1400, 700), 180.0f, TEXT("GAS"), FColor(120, 240, 255), 160.0f);
		Label(At + FVector(0, -1400, 520), 180.0f, TEXT("ON THE TAB"), FColor(255, 140, 230), 48.0f);
		Light(At + FVector(0, 0, 460), Cyan, 5000.0f, 1800.0f);
	}

	// The yard: dispatch, the bays, the gate.
	const FVector Yard = O + FVector(YardOffset().X, YardOffset().Y, 0);
	Block(Yard + FVector(0, 0, 4), FVector(13000, 13000, 10), FLinearColor(0.07f, 0.04f, 0.1f), 0.0f, false);
	Prop(TEXT("/Game/Cyberpunk_City/Meshes/Buildings_modules/SM_street_building_01"), Yard + FVector(-2800, 3200, 0), 180.0f, FVector(2400, 1800, 0), true);
	Label(Yard + FVector(-2800, 2200, 620), 90.0f, TEXT("MILE HIGH RECOVERY"), FColor(255, 140, 230), 70.0f);
	Label(Yard + FVector(-2800, 2200, 500), 90.0f, TEXT("DISPATCH"), FColor(120, 240, 255), 40.0f);
	Block(Yard + FVector(-2200, 2600, 40), FVector(900, 700, 50), FLinearColor(0.15f, 0.5f, 0.3f), 0.0f, false);
	Label(Yard + FVector(-2200, 2100, 160), 90.0f, TEXT("YARD PUMP"), FColor(160, 255, 190), 36.0f);
	Block(Yard + FVector(-1400, 1400, 16), FVector(900, 700, 12), FLinearColor(1.0f, 0.8f, 0.3f) * 0.45f, 0.0f, false);
	Label(Yard + FVector(-1400, 1000, 160), 90.0f, TEXT("SPARE CAN"), FColor(255, 210, 80), 36.0f);
	Label(Yard + FVector(-1400, 1000, 100), 90.0f, TEXT("TAB  14"), FColor(210, 200, 230), 28.0f);
	Label(Yard + FVector(-2200, 2100, 100), 90.0f, TEXT("FREE UNTIL YOU OWE"), FColor(200, 220, 230), 28.0f);
	Light(Yard + FVector(-2200, 2400, 500), Magenta, 5000.0f, 2400.0f);

	const int32 BayRole[] = { 1, 2, 3, 4 };
	const FLinearColor BayColour[] = { FLinearColor(1.0f, 0.85f, 0.2f), Magenta, Cyan, FLinearColor(0.3f, 1.0f, 0.5f) };
	for (int32 b = 0; b < 4; ++b)
	{
		const float Side = b < 2 ? -5200.0f + b * 1600.0f : 3600.0f + (b - 2) * 1600.0f;
		const FVector Bay = Yard + FVector(1400.0f, Side, 16);
		const FRepoRole& BayJob = RepoRole(BayRole[b]);
		Block(Bay, FVector(1400, 1100, 16), BayColour[b] * 0.45f, 0.0f, false);
		Light(Bay + FVector(0, 0, 400), BayColour[b], 2500.0f, 900.0f);
		Label(Bay + FVector(-900, 0, 180), 180.0f, BayJob.Name, FColor(240, 235, 255), 56.0f);
		Label(Bay + FVector(-900, 0, 100), 180.0f, FString::Printf(TEXT("TAB  %.0f"), BayJob.Cost), FColor(210, 200, 230), 32.0f);
	}

	// The gate faces the grid (the trucks point +X, toward the city): a neon arch.
	const FVector Gate = Yard + FVector(5200, 0, 0);
	Prop(TEXT("/Game/Synthwave_city/Meshes/Arch/SM_arch"), Gate, 0.0f, FVector(600, 3600, 0));
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		Block(Gate + FVector(0, Side * 1600.0f, 400), FVector(80, 80, 800), Night);
	}
	if (AActor* Bar = Block(Gate + FVector(0, 0, 860), FVector(80, 3400, 100), Magenta, 0.0f, false)) { Paint(Bar, NeonA); }
	Label(Gate + FVector(-60, 0, 1000), 180.0f, TEXT("REPO RALLY"), FColor(255, 140, 230), 90.0f);
	Label(Gate + FVector(-60, 0, 720), 180.0f, TEXT("HOOK. TOW. DROP."), FColor(120, 240, 255), 40.0f);
	Label(Yard + FVector(2800, 0, 180), 180.0f, TEXT("DROP TOWS HERE"), FColor(160, 255, 190), 44.0f);
	if (AActor* Drop = Block(Yard + FVector(2800, 0, 14), FVector(2200, 2200, 6), FLinearColor(0.3f, 1.0f, 0.5f), 0.0f, false)) { Paint(Drop, NeonB); }

	const FVector RulesBoard = Yard + FVector(3600, -2400, 0);
	Block(RulesBoard + FVector(0, 0, 280), FVector(40, 1500, 560), FLinearColor(0.04f, 0.02f, 0.06f));
	const TCHAR* Rules[] = {
		TEXT("RIGHT MOUSE aims.  Q fires the magnet."),
		TEXT("It locks on and yanks the car in."),
		TEXT("Drive it here and Q to drop it."),
		TEXT("Quick and clean pays. A scarred car pays worse."),
		TEXT("A hook in the wrong car is a fine."),
		TEXT("GAS is on the tab. The tab can go red."),
		TEXT("In debt, other crews hunt you."),
		TEXT("Bays: runner, net, winch, tank."),
	};
	for (int32 i = 0; i < 8; ++i)
	{
		Label(RulesBoard + FVector(-40, 0, 500 - i * 52), 180.0f, Rules[i], FColor(230, 220, 255), 26.0f);
	}
	for (int32 i = 0; i < 5; ++i)
	{
		Prop(TEXT("/Game/Sci_Fi_city/Meshes/Crates/SM_crate_03"), Yard + FVector(-4600, -2000 + i * 700, 0), 15.0f * i, FVector(0, 0, 160));
	}
}

void ADCCArcadeKart::ServerBegin()
{
	GoAt = ServerTime() + 18.0;
	SpawnStaff();
	for (int32 i = 0; i < 4; ++i)
	{
		SpawnMark(i);
	}

	// Two other crews. They work the marks until somebody owes money.
	const TCHAR* RivalNames[] = { TEXT("Night Shift"), TEXT("Other Crew") };
	for (int32 i = 0; i < 2; ++i)
	{
		const FTransform Where(FRotator::ZeroRotator, Crossing(StreetRadius - i, StreetRadius));
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (ADCCRover* Car = GetWorld()->SpawnActor<ADCCRover>(ADCCRover::StaticClass(), Where, Params))
		{
			Car->RallyDuty = 3;
			Car->SetWrecker(true);
			Car->RallyPlate = RivalNames[i];
			Car->bAutoPilotBoostOnLaunch = false;
			Car->AutoPilotAcceptanceRadius = 900.0f;
			Car->SetRacePace(0.50f);
			FTruck Rival;
			Rival.Car = Car;
			Rival.Name = RivalNames[i];
			Rival.BasePace = 0.50f;
			Rival.Route = i;
			Rival.Fuel = 100.0f;
			Trucks.Add(Rival);
		}
	}

	// Traffic is a ghost. It slows you when you drive through it, and it does not jam the grid into a parking lot.
	for (int32 i = -StreetRadius; i <= StreetRadius; ++i)
	{
		for (int32 Axis = 0; Axis < 2; ++Axis)
		{
			const FVector A = Axis == 0 ? Crossing(-StreetRadius, i) : Crossing(i, -StreetRadius);
			const FVector B = Axis == 0 ? Crossing(StreetRadius, i) : Crossing(i, StreetRadius);
			const FVector Dir = (B - A).GetSafeNormal2D();
			const FRotator Face = Dir.Rotation();
			// Six per street, in the lanes (shoulders stay for the parked cars). Solid to trucks,
			// still passing through each other, and never dropped into a block.
			const float Span = FVector::Dist2D(A, B);
			const FVector Right = FVector(-Dir.Y, Dir.X, 0.0f);
			const float Laterals[] = { -900.0f, -300.0f, 300.0f, 900.0f, -600.0f, 600.0f };
			for (int32 Lane = 0; Lane < 6; ++Lane)
			{
			const float Along = Span * ((Lane + 0.5f) / 6.0f);
			const float Lateral = Laterals[Lane];
			const FVector At = A + Dir * Along + Right * Lateral + FVector(0, 0, 0);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (ADCCRover* Car = GetWorld()->SpawnActor<ADCCRover>(ADCCRover::StaticClass(), FTransform(Face, At), Params))
			{
				Car->RallyDuty = 2;
				Car->RallyPlate = TEXT("Traffic");
				Car->bAutoPilotBoostOnLaunch = false;
				Car->AutoPilotAcceptanceRadius = 800.0f;
				Car->SetRacePace(0.30f + (Axis == 0 ? 0.0f : 0.04f));
				FTruck Traffic;
				Traffic.Car = Car;
				Traffic.Name = TEXT("Traffic");
				Traffic.BasePace = Car->RaceSpeedScale;
				Traffic.Route = 100 + (Axis * 10) + (i + StreetRadius);
				// Heading for the next crossing along its street (TickTraffic takes it from there).
				const int32 Step = Lane % 2 == 0 ? 1 : -1;
				const int32 Next = FMath::Clamp(FMath::RoundToInt(((Axis == 0 ? At.X : At.Y) - (Axis == 0 ? GetActorLocation().X : GetActorLocation().Y)) / StreetSpacing) + Step, -StreetRadius, StreetRadius);
				Traffic.To = Axis == 0 ? FIntPoint(Next, i) : FIntPoint(i, Next);
				Traffic.From = Axis == 0 ? FIntPoint(Next - Step, i) : FIntPoint(i, Next - Step);
				Car->bAutoPilotActive = false;
				Traffic.BasePace = 0.30f + 0.04f * ((i + Lane + Axis) % 4);
				Trucks.Add(Traffic);
			}
			}
		}
	}
}

FVector ADCCArcadeKart::ParkSpot(int32 Slot) const
{
	// On the sidewalk, off the middle of the face (that is where the storefront stands) and
	// clear of the towers. The old spot sat 62 m from the block centre, which is inside a tower.
	const int32 Which = Slot & 3;
	const int32 StreetY[4] = { -1, 0, -1, 1 };
	const int32 BlockX[4] = { -1, 0, 0, -1 };
	const float AlongFrac[4] = { 0.28f, 0.72f, 0.30f, 0.70f };
	const float Side = (Which & 1) ? 1.0f : -1.0f;
	const float X = (BlockX[Which] + AlongFrac[Which]) * StreetSpacing;
	const float Y = StreetY[Which] * StreetSpacing + Side * (RoadHalf + 780.0f);
	return GetActorLocation() + FVector(X, Y, 160.0f);
}

FVector ADCCArcadeKart::Bumper(const ADCCRover* Truck) const
{
	// Where a locked mark is pulled to. A wrecker's magnet hangs about 640 cm
	// behind the cab, so the mark ends up under the disc. A plain car still
	// uses the old hitch, just behind its own bumper.
	if (!Truck)
	{
		return FVector::ZeroVector;
	}
	const float Back = Truck->bWrecker ? 700.0f : 780.0f;
	return Truck->GetActorLocation() - Truck->GetActorForwardVector() * Back;
}

bool ADCCArcadeKart::InYard(const ADCCRover* Car) const
{
	if (!Car)
	{
		return false;
	}
	const FVector Yard = GetActorLocation() + FVector(YardOffset().X, YardOffset().Y, 0.0f);
	return FVector::Dist2D(Car->GetActorLocation(), Yard) < 7200.0f;
}

void ADCCArcadeKart::SpawnMark(int32 Slot)
{
	if (!Marks.IsValidIndex(Slot))
	{
		Marks.SetNum(Slot + 1);
	}
	FMark& Mark = Marks[Slot];
	for (FTruck& Truck : Trucks)
	{
		if (Truck.HookedId == Slot)
		{
			Truck.HookedId = -1;
		}
	}
	if (ADCCRover* Old = Mark.Car.Get())
	{
		Old->bRallyHeld = false;
		Old->StopAutoPilot();
		Old->Destroy();
	}
	for (const TWeakObjectPtr<ADCCRover>& Block : Mark.Blockers)
	{
		if (ADCCRover* Box = Block.Get())
		{
			Box->Destroy();
		}
	}
	Mark.Blockers.Reset();
	Mark.Name = MarkNames[NamesUsed % 10];
	++NamesUsed;
	Mark.Kind = FMath::Clamp(Wave, 0, 3);
	Mark.Damage = 0.0f;
	Mark.HookedAt = -1.0;
	Mark.bShootsBack = false;
	Mark.Tower = nullptr;
	Mark.bDocked = false;
	Mark.bAlerted = false;
	Mark.Hover = 0.0f;
	Mark.ScarTold = 0;
	Mark.bHeavy = false;
	Mark.bRetired = false;
	Mark.bHeavyTold = false;
	Mark.PayMul = 1.0f;
	Mark.Route = (Slot + NamesUsed) % 4;
	Mark.BasePace = Mark.Kind >= 2 ? 0.38f + (Slot % 4) * 0.04f : 0.0f;
	if (Mark.Kind == 3)
	{
		Mark.BasePace += 0.06f;
	}

	TArray<FVector> Route;
	FillRoute(Mark.Route, Route);
	const bool bParked = Mark.Kind < 2;
	const FVector At = bParked ? ParkSpot(Slot) : (Route.Num() > 0 ? Route[0] : Crossing(0, 0));
	const FRotator Face = bParked ? FRotator(0.0f, (Slot * 40) % 180, 0.0f) : FRotator::ZeroRotator;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	if (ADCCRover* Car = GetWorld()->SpawnActor<ADCCRover>(ADCCRover::StaticClass(), FTransform(Face, At), Params))
	{
		Car->RallyDuty = 1;
		Car->RallyPlate = Mark.Name;
		Car->RallyStrain = 0.0f;
		Car->bRallyHeld = false;
		Car->bAutoPilotBoostOnLaunch = false;
		Car->AutoPilotAcceptanceRadius = 1100.0f;
		Car->SetRacePace(bParked ? 0.20f : Mark.BasePace);
		Mark.Car = Car;
		if (!bParked && bGo)
		{
			Car->StartAutoPilotRoute(Route, true);
		}
	}

	// Boxed-in: four parked cars around the mark. Rover-vs-rover does not block (both are pawns),
	// so the scrape is checked by distance while the line is pulling. A straight yank hits one.
	// A diagonal pull threads the gap.
	if (Mark.Kind == 1)
	{
		// Along the curb, not into the tower or out into the lane.
		const FVector Offsets[] = {
			FVector(1200, 0, 0), FVector(-1200, 0, 0), FVector(2400, 280, 0), FVector(-2400, -280, 0),
		};
		for (int32 i = 0; i < 4; ++i)
		{
			FActorSpawnParameters BoxParams;
			BoxParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			const FTransform Where(FRotator(0.0f, 20.0f * i, 0.0f), At + Offsets[i]);
			if (ADCCRover* Box = GetWorld()->SpawnActor<ADCCRover>(ADCCRover::StaticClass(), Where, BoxParams))
			{
				Box->RallyDuty = 4;
				Box->RallyPlate = TEXT("Parked");
				Box->bAutoPilotBoostOnLaunch = false;
				Box->SetRacePace(0.20f);
				Mark.Blockers.Add(Box);
			}
		}
	}
}

void ADCCArcadeKart::SpawnBonus()
{
	if (bBonusSpawned)
	{
		return;
	}
	bBonusSpawned = true;
	const int32 Slot = Marks.Num();
	SpawnMark(Slot);
	if (!Marks.IsValidIndex(Slot))
	{
		return;
	}
	FMark& Mark = Marks[Slot];
	Mark.bHeavy = true;
	Mark.PayMul = 2.6f;
	Mark.Name = TEXT("Arrears Coach");
	Mark.Kind = 2;
	Mark.BasePace = 0.34f;
	if (ADCCRover* Car = Mark.Car.Get())
	{
		Car->RallyPlate = Mark.Name;
		Car->SetActorScale3D(FVector(1.85f, 1.35f, 1.15f));
		Car->SetRacePace(Mark.BasePace);
		TArray<FVector> Route;
		FillRoute(Mark.Route, Route);
		if (bGo && Route.Num() > 0)
		{
			Car->SetActorLocation(Route[0] + FVector(0.0f, 0.0f, 40.0f));
			Car->StartAutoPilotRoute(Route, true);
		}
	}
	for (FTruck& Truck : Trucks)
	{
		if (Truck.bPlayer)
		{
			Tell(Truck.Car.Get(), TEXT("Bonus on the board. The Arrears Coach pays big, and it is heavy. A bored-out engine is what keeps your speed."));
		}
	}
}

void ADCCArcadeKart::SeatPlayers()
{
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	for (APlayerController* PC : Players)
	{
		ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(PC->GetPawn());
		if (!Crawler || Seated.Contains(PC))
		{
			continue;
		}
		const FTransform Slot = GridSlot(Seated.Num());
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (ADCCRover* Car = GetWorld()->SpawnActor<ADCCRover>(ADCCRover::StaticClass(), Slot, Params))
		{
			// Beside the truck, not in it. E gets in (the same interact every rover already has).
			// The shift report puts them back on their feet.
			const FVector Beside = Slot.GetLocation() + FVector(-900.0f, 0.0f, 80.0f);
			Crawler->SetActorLocation(Beside);
			Car->RallyDuty = 0;
			Car->SetWrecker(true);
			Car->bAutoPilotBoostOnLaunch = false;
			Car->SetRacePace(0.52f);
			FTruck Truck;
			Truck.Car = Car;
			Truck.Name = PlayerName(PC->PlayerState);
			Truck.bPlayer = true;
			Truck.Tools.Add(DCCRallyItems::Hook);
			Truck.BasePace = 0.52f;
			Truck.Ledger = 48.0f;
			{
				// What this driver has bolted on at the Chop Shop.
				const FString ChopKey = DCCProfile::KeyFor(PC->PlayerState);
				Truck.ChopPlating = DCCChopShop::GetLevel(ChopKey, DCCChopShop::Plating);
				Truck.ChopTank = DCCChopShop::GetLevel(ChopKey, DCCChopShop::Tank);
				Truck.ChopEngine = DCCChopShop::GetLevel(ChopKey, DCCChopShop::Engine);
				Truck.ChopLine = DCCChopShop::GetLevel(ChopKey, DCCChopShop::Line);
				Truck.ChopPit = DCCChopShop::GetLevel(ChopKey, DCCChopShop::PitCrew);
			}
			const float Rated = DCCChopShop::TankCapacity(Truck.ChopTank);
			Truck.Fuel = Rated * 1.6f;
			UE_LOG(LogTemp, Log, TEXT("[DCC Drive] fuel: start %.0f -> %.0f (x1.6 of the rated tank, capacity stays %.0f)"),
				Rated, Truck.Fuel, Rated);
			Car->RallyPlate = Truck.Name;
			// KMHR comes up as you sit down, already in the middle of Repo Rally.
			// [T] tunes out, or back in on a random song, still mid-file.
			Car->TuneIn(0);
			Trucks.Add(Truck);
			Seated.Add(PC);
			SyncKit(Trucks.Last());
		}
	}
}

// ---- Companions on the job (2026-11-21, Zoe: "I've seen the bots join a game of repo rally with me but I'm not sure
// they have proper controls and like, guidance to play through each game"). Each summoned friend drives a wrecker of
// its own and works the marks the way a player does, through the same FireHook / UseTool / Deliver as everyone.

void ADCCArcadeKart::SeatCompanions()
{
	if (Seated.Num() == 0)
	{
		return; // their players first, so the bays fill in order
	}
	for (TActorIterator<ADCCSummonedAlly> It(GetWorld()); It; ++It)
	{
		ADCCSummonedAlly* Ally = *It;
		if (!Ally || !Ally->IsAlive() || SeatedCompanions.Contains(Ally))
		{
			continue;
		}
		int32 Taken = 0;
		for (const FTruck& Truck : Trucks)
		{
			Taken += (Truck.bPlayer || Truck.bCompanion) ? 1 : 0;
		}
		const FTransform Slot = GridSlot(Taken);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		ADCCRover* Car = GetWorld()->SpawnActor<ADCCRover>(ADCCRover::StaticClass(), Slot, Params);
		if (!Car)
		{
			continue;
		}
		Car->RallyDuty = 0;
		Car->SetWrecker(true);
		Car->bAutoPilotBoostOnLaunch = false;
		Car->SetRacePace(0.48f);
		Car->SpawnDefaultController(); // runtime rovers need one to move (see TickTraffic)
		const FString FriendName = Ally->Friend.IsNone() ? Ally->DisplayName.ToString() : Ally->Friend.ToString();
		FTruck Truck;
		Truck.Car = Car;
		Truck.Name = FriendName;
		Truck.bCompanion = true;
		Truck.Boss = Ally->SummonerName;
		Truck.Rider = Ally;
		Truck.BasePace = 0.48f;
		Truck.Fuel = 100.0f;
		Truck.Tools.Add(DCCRallyItems::Hook);
		Car->RallyPlate = FriendName;
		// In the cab: the body rides along out of sight, and its walking brain rests until the shift is over.
		Ally->SetActorEnableCollision(false);
		Ally->SetActorHiddenInGame(true);
		Ally->AttachToActor(Car, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		Trucks.Add(Truck);
		SeatedCompanions.Add(Ally);
		CompanionSay(Trucks.Last(), TEXT("I've got a truck. I'll work the marks too."));
		UE_LOG(LogTemp, Log, TEXT("[DCC Rally] %s (with %s) took bay %d"), *FriendName, *Truck.Boss, Taken);
	}
}

void ADCCArcadeKart::CompanionSay(const FTruck& Truck, const FString& Line)
{
	for (const FTruck& Other : Trucks)
	{
		if (Other.bPlayer && Other.Name == Truck.Boss)
		{
			Tell(Other.Car.Get(), FString::Printf(TEXT("%s: %s"), *Truck.Name, *Line));
			return;
		}
	}
}

void ADCCArcadeKart::CompanionDrive(FTruck& Truck, const FVector& Goal, bool bToYard)
{
	ADCCRover* Car = Truck.Car.Get();
	if (!Car)
	{
		return;
	}
	const FVector O = GetActorLocation();
	const int32 R = StreetRadius;
	auto Cell = [&](const FVector& P)
	{
		return FIntPoint(FMath::Clamp(FMath::RoundToInt((P.X - O.X) / StreetSpacing), -R, R),
			FMath::Clamp(FMath::RoundToInt((P.Y - O.Y) / StreetSpacing), -R, R));
	};
	const FVector Here = Car->GetActorLocation();
	const FIntPoint A = Cell(Here);
	TArray<FVector> Tail;
	FIntPoint B;
	if (bToYard)
	{
		// The yard's gate faces east, onto the street one block in. Up that street, through the gate, onto the pad.
		const FVector Yard = O + FVector(YardOffset().X, YardOffset().Y, 160.0f);
		B = FIntPoint(-R + 1, FMath::Abs(A.Y - (-R)) <= FMath::Abs(A.Y - (-R + 1)) ? -R : -R + 1);
		Tail.Add(FVector(O.X + (-R + 1) * StreetSpacing, Yard.Y, 160.0f));
		Tail.Add(Yard + FVector(5800.0f, 0.0f, 0.0f));
		Tail.Add(Yard + FVector(2800.0f, 0.0f, 0.0f));
	}
	else
	{
		B = Cell(Goal);
		Tail.Add(Goal);
	}
	// Row first, then column, crossing to crossing: every leg is a street, so it never cuts through a tower.
	TArray<FVector> Route;
	auto Push = [&Route](const FVector& P)
	{
		if (Route.IsEmpty() || FVector::Dist2D(Route.Last(), P) > 600.0f)
		{
			Route.Add(P);
		}
	};
	FIntPoint From = A;
	if (InYard(Car) && !bToYard)
	{
		// Inside the fence: out through the gate onto the street east of the yard first.
		const FVector Yard = O + FVector(YardOffset().X, YardOffset().Y, 160.0f);
		const FVector Street(O.X + (-R + 1) * StreetSpacing, Yard.Y, 160.0f);
		Push(Yard + FVector(2800.0f, 0.0f, 0.0f));
		Push(Yard + FVector(5800.0f, 0.0f, 0.0f));
		Push(Street);
		From = Cell(Street);
	}
	else if (FVector::Dist2D(Here, Crossing(A.X, A.Y)) > 2500.0f || A != B)
	{
		Push(Crossing(A.X, A.Y));
	}
	const FIntPoint A2 = From;
	Push(Crossing(A2.X, A2.Y));
	Push(Crossing(B.X, A2.Y));
	Push(Crossing(B.X, B.Y));
	for (const FVector& P : Tail)
	{
		Push(P);
	}
	// Already at the first point: skip it, so it does not turn round for a crossing it is standing on.
	if (Route.Num() > 1 && FVector::Dist2D(Here, Route[0]) < 1200.0f)
	{
		Route.RemoveAt(0);
	}
	Car->AutoPilotAcceptanceRadius = 700.0f;
	Car->StartAutoPilotRoute(Route, false);
	Truck.BotPlannedTo = bToYard ? Tail.Last() : Goal;
	Truck.BotPlannedAt = ServerTime();
}

void ADCCArcadeKart::TickCompanions()
{
	const double Now = ServerTime();
	for (int32 ti = 0; ti < Trucks.Num(); ++ti)
	{
		FTruck& Truck = Trucks[ti];
		ADCCRover* Car = Truck.Car.Get();
		if (!Truck.bCompanion || !Car)
		{
			continue;
		}
		if (!bGo || bPaid)
		{
			// Before the flag, and once the shift is over: parked.
			if (Car->bAutoPilotActive)
			{
				Car->StopAutoPilot();
			}
			if (bPaid)
			{
				if (ADCCCharacterBase* Rider = Truck.Rider.Get(); Rider && Rider->GetAttachParentActor() == Car)
				{
					Rider->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
					Rider->SetActorLocation(Car->GetActorLocation() + FVector(0.0f, 0.0f, 160.0f) - Car->GetActorRightVector() * 300.0f);
					Rider->SetActorHiddenInGame(false);
					Rider->SetActorEnableCollision(true);
				}
			}
			continue;
		}

		// Stuck against something for a while: back to the nearest crossing and try again.
		if (Now >= Truck.BotStuckAt)
		{
			const bool bMoving = FVector::Dist2D(Car->GetActorLocation(), Truck.BotLastPos) > 250.0f;
			const bool bMeantToMove = Car->bAutoPilotActive;
			Truck.BotStuck = (!bMoving && bMeantToMove) ? Truck.BotStuck + 1 : 0;
			Truck.BotLastPos = Car->GetActorLocation();
			Truck.BotStuckAt = Now + 2.0;
			if (Truck.BotStuck >= 2)
			{
				// Wedged (a ramp lip, a pillar, a knot of traffic): hop 15 m on along its own route, past whatever it is.
				const FVector Here = Car->GetActorLocation();
				FVector Next = Here + Car->GetActorForwardVector() * 1500.0f;
				if (Car->AutoPilotWaypoints.IsValidIndex(Car->AutoPilotWaypointIndex))
				{
					const FVector Way = Car->AutoPilotWaypoints[Car->AutoPilotWaypointIndex];
					const FVector Dir = (Way - Here).GetSafeNormal2D();
					Next = Here + Dir * FMath::Min(2500.0f, FMath::Max(0.0f, FVector::Dist2D(Way, Here) - 200.0f));
					Car->SetActorRotation(FRotator(0.0f, Dir.Rotation().Yaw, 0.0f));
				}
				Next.Z = Here.Z + 120.0f;
				Car->SetActorLocation(Next, false, nullptr, ETeleportType::TeleportPhysics);
				Truck.BotStuck = 0;
				UE_LOG(LogTemp, Log, TEXT("[DCC Rally] %s was stuck; hopped on along its route"), *Truck.Name);
			}
		}

		if (Now >= Truck.NextBark)
		{
			// Where each companion is and what it is doing, every 10 s, for test runs ([DCC Rally]).
			Truck.NextBark = Now + 10.0;
			const ADCCRover* GoalCar = Marks.IsValidIndex(Truck.BotGoal) ? Marks[Truck.BotGoal].Car.Get() : nullptr;
			UE_LOG(LogTemp, Log, TEXT("[DCC Rally] companion %s: leg %d, goal %d (%.0f away, kind %d), hooked %d, in yard %d, speed %.0f, autopilot %d at %d/%d, stuck %d, %d nabs, at %s"),
				*Truck.Name, Truck.BotLeg, Truck.BotGoal, GoalCar ? FVector::Dist2D(GoalCar->GetActorLocation(), Car->GetActorLocation()) : -1.0f,
				Marks.IsValidIndex(Truck.BotGoal) ? Marks[Truck.BotGoal].Kind : -1, Truck.HookedId, InYard(Car) ? 1 : 0,
				Car->GetVelocity().Size2D(), Car->bAutoPilotActive ? 1 : 0, Car->AutoPilotWaypointIndex, Car->AutoPilotWaypoints.Num(),
				Truck.BotStuck, Truck.Nabs, *(Car->GetActorLocation() - GetActorLocation()).ToCompactString());
		}

		// On the line.
		if (Truck.HookedId >= 0 && Marks.IsValidIndex(Truck.HookedId))
		{
			FMark& Mark = Marks[Truck.HookedId];
			if (!Mark.bDocked)
			{
				// Reeling: the magnet draws it to the rear bumper, so crawl away from it and let it trail in
				// (facing it, the truck itself was in the way and it never clamped).
				if (!Car->bAutoPilotActive && Mark.Car.IsValid())
				{
					const FVector Away = (Car->GetActorLocation() - Mark.Car->GetActorLocation()).GetSafeNormal2D();
					Car->AutoPilotAcceptanceRadius = 400.0f;
					Car->StartAutoPilotRoute({ Car->GetActorLocation() + Away * 2600.0f }, false);
				}
				Car->SetRacePace(0.22f);
				if (Truck.BotLeg != 1)
				{
					Truck.BotLeg = 1;
					CompanionSay(Truck, FString::Printf(TEXT("Hooked %s."), *Mark.Name));
				}
				continue;
			}
			if (Car->RallyTrick == 1)
			{
				// Clamped and fighting it: hold still and hold on.
				if (Car->bAutoPilotActive)
				{
					Car->StopAutoPilot();
				}
				if (Truck.BotLeg != 1)
				{
					Truck.BotLeg = 1;
					CompanionSay(Truck, FString::Printf(TEXT("Hooked %s."), *Mark.Name));
				}
				continue;
			}
			if (InYard(Car))
			{
				UE_LOG(LogTemp, Log, TEXT("[DCC Rally] companion %s dropped %s at the yard"), *Truck.Name, *Mark.Name);
				UseTool(Car); // the drop (Deliver)
				CompanionSay(Truck, FString::Printf(TEXT("Dropped %s at the yard."), *Mark.Name));
				Truck.BotLeg = 0;
				Truck.BotGoal = -1;
				Truck.BotThink = 0.0;
				continue;
			}
			if (Truck.BotLeg != 2 || Now >= Truck.BotThink || !Car->bAutoPilotActive)
			{
				if (Truck.BotLeg != 2)
				{
					CompanionSay(Truck, TEXT("It's on the hitch. Taking it to the yard."));
				}
				Truck.BotLeg = 2;
				Car->SetRacePace(0.46f);
				CompanionDrive(Truck, FVector::ZeroVector, true);
				Truck.BotThink = Now + 15.0;
			}
			continue;
		}
		if (Truck.BotLeg != 0)
		{
			Truck.BotLeg = 0;
			Truck.BotGoal = -1;
		}

		// Hunting: the nearest mark nobody has a line on and no other companion has called.
		auto Free = [&](int32 i)
		{
			if (!Marks.IsValidIndex(i))
			{
				return false;
			}
			const FMark& Mark = Marks[i];
			return Mark.Car.IsValid() && !Mark.Tower.IsValid() && !Mark.bRetired && Mark.Hover < 0.3f;
		};
		// Each replan, a much nearer free mark wins over the one it was chasing across town.
		if (Free(Truck.BotGoal) && Now >= Truck.BotThink)
		{
			const float Current = FVector::Dist2D(Car->GetActorLocation(), Marks[Truck.BotGoal].Car->GetActorLocation());
			for (int32 i = 0; i < Marks.Num(); ++i)
			{
				if (i != Truck.BotGoal && Free(i)
					&& FVector::Dist2D(Car->GetActorLocation(), Marks[i].Car->GetActorLocation()) < Current * 0.6f)
				{
					Truck.BotGoal = -1; // pick again below
					break;
				}
			}
		}
		if (!Free(Truck.BotGoal))
		{
			Truck.BotGoal = -1;
			float Best = TNumericLimits<float>::Max();
			for (int32 i = 0; i < Marks.Num(); ++i)
			{
				if (!Free(i))
				{
					continue;
				}
				bool bCalled = false;
				for (const FTruck& Other : Trucks)
				{
					bCalled |= (&Other != &Truck && Other.bCompanion && Other.BotGoal == i);
				}
				const float D = FVector::Dist2D(Car->GetActorLocation(), Marks[i].Car->GetActorLocation()) + (bCalled ? 40000.0f : 0.0f);
				if (D < Best)
				{
					Best = D;
					Truck.BotGoal = i;
				}
			}
			Truck.BotThink = 0.0;
			if (Truck.BotGoal >= 0)
			{
				CompanionSay(Truck, FString::Printf(TEXT("Going after %s."), *Marks[Truck.BotGoal].Name));
			}
		}
		if (Truck.BotGoal < 0)
		{
			if (!Car->bAutoPilotActive)
			{
				TArray<FVector> Route;
				FillRoute(ti, Route);
				Car->StartAutoPilotRoute(Route, true);
			}
			continue;
		}
		// Lead a running mark: where it will be in a couple of seconds, not where it was.
		const ADCCRover* Quarry = Marks[Truck.BotGoal].Car.Get();
		const FVector MarkNow = Quarry->GetActorLocation();
		const FVector MarkAt = MarkNow + Quarry->GetVelocity().GetSafeNormal2D() * FMath::Min(Quarry->GetVelocity().Size2D() * 2.0f, 6000.0f);
		const float Dist = FVector::Dist2D(Car->GetActorLocation(), MarkNow);

		if (Dist < HookLine(Truck) * 0.85f && Now >= Truck.NetReadyAt)
		{
			Truck.NetReadyAt = Now + 1.5; // a miss (a lamp post, a bus) waits a beat before the next try
			FireHook(Car, MarkNow - Car->GetActorLocation());
			continue;
		}
		Car->SetRacePace(Dist < 3500.0f ? 0.30f : 0.48f);
		// A new route only when this one is done, the mark has moved off it, or a long while has passed:
		// replanning from the nearest crossing every few seconds kept turning it round.
		// At least 4 s between routes: a fast mark's lead point moves every frame, and replanning every frame kept it
		// circling the yard on the first leg out.
		const bool bMoved = FVector::Dist2D(MarkAt, Truck.BotPlannedTo) > FMath::Max(3000.0f, Dist * 0.3f);
		if (!Car->bAutoPilotActive || ((bMoved || Now >= Truck.BotThink) && Now - Truck.BotPlannedAt > 4.0))
		{
			CompanionDrive(Truck, MarkAt, false);
			Truck.BotThink = Now + 14.0;
		}
	}
}

void ADCCArcadeKart::SpawnStaff()
{
	const FVector Yard = GetActorLocation() + FVector(YardOffset().X, YardOffset().Y, 90.0f);
	struct FPlace { const TCHAR* Who; FVector At; float Yaw; float Radius; };
	const FPlace Places[] = {
		{ TEXT("Rhee"), Yard + FVector(-1800, 4600, 0), -90.0f, 2400.0f },
		{ TEXT("Jan"),  Yard + FVector(-4200, 1800, 0), 0.0f, 2000.0f },
		{ TEXT("Diaz"), Yard + FVector(3600, -1800, 0), 180.0f, 2000.0f },
	};
	for (const FPlace& Place : Places)
	{
		const FTransform Where(FRotator(0.0f, Place.Yaw, 0.0f), Place.At);
		if (ADCCImpoundNPC* NPC = GetWorld()->SpawnActorDeferred<ADCCImpoundNPC>(ADCCImpoundNPC::StaticClass(), Where,
			nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			NPC->Who = FName(Place.Who);
			NPC->TalkRadius = Place.Radius;
			NPC->FinishSpawning(Where);
		}
	}
}

void ADCCArcadeKart::ServerTick(float DeltaSeconds)
{
	SeatPlayers();
	SeatCompanions();
	TickTraffic();
	TickThugs(DeltaSeconds);
	const double Now = ServerTime();

	// The briefing on the radio, while the countdown runs (the HUD shows the marks at the same time).
	if (!bGo && !bBriefed && Now >= GoAt - 15.0 && Seated.Num() > 0)
	{
		bBriefed = true;
		for (FTruck& Truck : Trucks)
		{
			if (Truck.bPlayer)
			{
				Radio(Truck.Car.Get(), TEXT("RR_Disp_Brief"));
			}
		}
	}

	if (!bGo && Now >= GoAt)
	{
		bGo = true;
		ShiftEnd = Now + (bPractice ? 1.0e7 : ShiftSeconds); // practice never clocks out
		ShiftEndsAt = ShiftEnd;
		for (int32 i = 0; i < Marks.Num(); ++i)
		{
			ADCCRover* Car = Marks[i].Car.Get();
			if (Car && Marks[i].Kind >= 2)
			{
				TArray<FVector> Route;
				FillRoute(Marks[i].Route, Route);
				Car->StartAutoPilotRoute(Route, true);
			}
		}
		for (FTruck& Truck : Trucks)
		{
			ADCCRover* Car = Truck.Car.Get();
			if (!Car || Truck.bPlayer)
			{
				continue;
			}
			if (Car->RallyDuty == 2 && false)
			{
				const int32 Code = Truck.Route - 100;
				const int32 Axis = Code / 10;
				const int32 Index = (Code % 10) - StreetRadius;
				TArray<FVector> Route;
				if (Axis == 0)
				{
					Route.Add(Crossing(-StreetRadius, Index));
					Route.Add(Crossing(StreetRadius, Index));
				}
				else
				{
					Route.Add(Crossing(Index, -StreetRadius));
					Route.Add(Crossing(Index, StreetRadius));
				}
				Car->StartAutoPilotRoute(Route, true);
			}
			else if (Car->RallyDuty == 3)
			{
				TArray<FVector> Route;
				FillRoute(Truck.Route, Route);
				Car->StartAutoPilotRoute(Route, true);
			}
		}
		for (FTruck& Truck : Trucks)
		{
			if (Truck.bPlayer)
			{
				Tell(Truck.Car.Get(), TEXT("Flag's down. Right mouse aims the hook. Amber columns are the marks."));
				Radio(Truck.Car.Get(), TEXT("RR_Disp_Go"));
			}
		}
	}

	if (bGo && !bPaid)
	{
		TickCity(DeltaSeconds);
	}
	TickCompanions();
	RefreshBoard();

	Title = TEXT("REPO RALLY  -  hook, tow, drop");
	Accent = FLinearColor(0.85f, 0.55f, 0.28f);
	StatusLines.Reset();
	if (!bGo)
	{
		// The briefing panel (HUD) carries the instructions now; this is just the countdown.
		StatusLines.Add(FString::Printf(TEXT("Shift starts in %d"), FMath::Max(0, FMath::CeilToInt(GoAt - Now))));
	}
	else
	{
		const int32 Left = FMath::Max(0, FMath::CeilToInt(ShiftEnd - Now));
		StatusLines.Add(FString::Printf(TEXT("Shift  %d:%02d"), Left / 60, Left % 60));
		FString MarksLine;
		for (const FMark& Mark : Marks)
		{
			if (!Mark.Car.IsValid())
			{
				continue;
			}
			FString State;
			if (Mark.bDocked)
			{
				State = TEXT("TOW");
			}
			else if (Mark.Tower.IsValid())
			{
				State = FString::Printf(TEXT("%d%%"), FMath::RoundToInt(FMath::Clamp(Mark.Car->RallyStrain, 0.0f, 1.0f) * 100.0f));
			}
			else if (Mark.bAlerted)
			{
				State = TEXT("UP");
			}
			else if (Mark.Kind == 0)
			{
				State = TEXT("parked");
			}
			else if (Mark.Kind == 1)
			{
				State = TEXT("boxed");
			}
			else
			{
				State = TEXT("running");
			}
			MarksLine += FString::Printf(TEXT("%s%s %s"), MarksLine.IsEmpty() ? TEXT("") : TEXT("    "), *Mark.Name, *State);
		}
		if (!MarksLine.IsEmpty())
		{
			StatusLines.Add(MarksLine);
		}
		FString Debt;
		for (const FTruck& Truck : Trucks)
		{
			if (Truck.bPlayer && Truck.Ledger < 0.0f)
			{
				Debt += FString::Printf(TEXT("%s%s %.0f"), Debt.IsEmpty() ? TEXT("") : TEXT(", "), *Truck.Name, Truck.Ledger);
			}
		}
		if (!Debt.IsEmpty())
		{
			StatusLines.Add(TEXT("! IN DEBT  ") + Debt + TEXT("  — other crews are hunting"));
		}
	}

	TArray<const FTruck*> Order;
	for (const FTruck& Truck : Trucks)
	{
		if (Truck.bPlayer)
		{
			Order.Add(&Truck);
		}
	}
	Order.Sort([](const FTruck& A, const FTruck& B)
	{
		if (A.Score != B.Score) { return A.Score > B.Score; }
		return A.Nabs > B.Nabs;
	});
	FString Standings;
	for (int32 i = 0; i < Order.Num(); ++i)
	{
		Standings += FString::Printf(TEXT("%s%d. %s  %.0f"), i ? TEXT("    ") : TEXT(""), i + 1, *Order[i]->Name, Order[i]->Score);
	}
	if (!Standings.IsEmpty())
	{
		StatusLines.Add(Standings);
	}
	const DCCArcade::FGame* Game = DCCArcade::Find(TEXT("Kart"));
	StatusLines.Add(FString::Printf(TEXT("Best shifts ever: %s"), *DCCProfile::Leaderboard(GetWorld(), TEXT("Kart"), TEXT("BestScore"), true,
		[Game](float V) { return Game ? DCCArcade::FormatRecord(*Game, V) : FString::SanitizeFloat(V); })));

	if (bGo && !bPaid && !bWarned30 && ShiftEnd - Now <= 30.0)
	{
		bWarned30 = true;
		for (FTruck& Truck : Trucks)
		{
			if (Truck.bPlayer)
			{
				Radio(Truck.Car.Get(), TEXT("RR_Disp_Last30"));
			}
		}
	}

	if (bGo && !bPaid && Now >= ShiftEnd)
	{
		bPaid = true;
		for (int32 i = 0; i < Order.Num(); ++i)
		{
			const FTruck* Truck = Order[i];
			ADCCRover* Car = Truck->Car.Get();
			APlayerState* PlayerState = Car ? Car->GetPlayerState() : nullptr;
			if (!PlayerState)
			{
				continue;
			}
			int32 Tickets = Truck->Score <= 0.0f ? 8 : i == 0 ? 70 : i == 1 ? 50 : i == 2 ? 36 : 24;
			Tickets += FMath::Clamp(FMath::RoundToInt(Truck->Score / 5.0f), 0, 40);
			const_cast<FTruck*>(Truck)->Tickets = Tickets; // the shift report shows it
			FString Why = FString::Printf(TEXT("Repo Rally, %d nab%s, banked %.0f"),
				Truck->Nabs, Truck->Nabs == 1 ? TEXT("") : TEXT("s"), Truck->Score);
			if (Truck->Ledger < 0.0f)
			{
				Why += TEXT(". Finished on the tab");
			}
			DCCProfile::Add(PlayerState, TEXT("Kart"), TEXT("Shifts"), 1.0f);
			DCCProfile::Add(PlayerState, TEXT("Kart"), TEXT("Nabs"), Truck->Nabs);
			if (i == 0 && Truck->Score > 0.0f)
			{
				DCCProfile::Add(PlayerState, TEXT("Kart"), TEXT("Wins"), 1.0f);
			}
			DCCProfile::RecordBest(PlayerState, TEXT("Kart"), TEXT("BestScore"), Truck->Score, true);
			if (Truck->BestNab > 0.0f)
			{
				DCCProfile::RecordBest(PlayerState, TEXT("Kart"), TEXT("BestNab"), Truck->BestNab, false);
			}
			UDCCWalletComponent::AwardTickets(PlayerState, Tickets, Why);
		}
		// A companion's tows are its player's: 4 tickets a drop.
		for (FTruck& Helper : Trucks)
		{
			if (!Helper.bCompanion || Helper.Nabs <= 0)
			{
				continue;
			}
			for (FTruck& BossTruck : Trucks)
			{
				ADCCRover* BossCar = BossTruck.Car.Get();
				if (BossTruck.bPlayer && BossTruck.Name == Helper.Boss && BossCar && BossCar->GetPlayerState())
				{
					Helper.Tickets = Helper.Nabs * 4;
					UDCCWalletComponent::AwardTickets(BossCar->GetPlayerState(), Helper.Tickets,
						FString::Printf(TEXT("%s brought in %d"), *Helper.Name, Helper.Nabs));
				}
			}
		}
		ReturnToLobbyIn(15.0f);
	}
}

void ADCCArcadeKart::TickCity(float DeltaSeconds)
{
	const double Now = ServerTime();
	const FVector O = GetActorLocation();
	const FVector Yard = O + FVector(YardOffset().X, YardOffset().Y, 0);

	Nets.RemoveAll([Now](const FDCCRallyBoot& Net) { return Net.Until <= Now; });

	// The shift starts with parked cars and gets meaner on a clock, whether or not anyone has dropped one.
	{
		const double Elapsed = Now - (ShiftEnd - ShiftSeconds);
		const int32 Want = Elapsed >= 130.0 ? 3 : Elapsed >= 85.0 ? 2 : Elapsed >= 40.0 ? 1 : 0;
		if (Want > Wave)
		{
			Wave = Want;
			const TCHAR* Line = Wave == 1
				? TEXT("The easy ones are gone. These are boxed in. Yanking one out scars it.")
				: Wave == 2
				? TEXT("They're running. Hook one, get it on the bumper, bring it home.")
				: TEXT("Some of them spook. Get close, or miss the hook, and they leave the ground.");
			TArray<int32> Upgrade;
			for (int32 i = 0; i < Marks.Num(); ++i)
			{
				if (!Marks[i].bHeavy && !Marks[i].Tower.IsValid() && Marks[i].Kind < Wave)
				{
					Upgrade.Add(i);
				}
			}
			for (int32 Slot : Upgrade)
			{
				SpawnMark(Slot);
			}
			for (FTruck& Truck : Trucks)
			{
				if (Truck.bPlayer)
				{
					Tell(Truck.Car.Get(), Line);
					Radio(Truck.Car.Get(), Wave == 1 ? TEXT("RR_Disp_Wave1") : Wave == 2 ? TEXT("RR_Disp_Wave2") : TEXT("RR_Disp_Wave3"));
				}
			}
		}
		if (!bBonusSpawned && Elapsed >= 28.0)
		{
			SpawnBonus();
		}
	}

	for (FTruck& Truck : Trucks)
	{
		ADCCRover* Car = Truck.Car.Get();
		if (!Truck.bPlayer || !Car)
		{
			continue;
		}
		const float Cap = DCCChopShop::TankCapacity(Truck.ChopTank);
		const float Speed = Car->GetVelocity().Size2D();
		if (Speed > 250.0f)
		{
			const float Cruise = RepoRole(Truck.Role).Pace * RepoRole(Truck.Role).Engine * 5600.0f;
			const float Fast = Speed > Cruise * 1.25f ? 2.2f : 1.0f;
			if (!bPractice) { Truck.Fuel = FMath::Max(0.0f, Truck.Fuel - 1.55f * RepoRole(Truck.Role).Burn * DCCChopShop::FuelBurn(Truck.ChopTank) * Fast * DeltaSeconds); }
		}

		bool bAtStreet = false;
		for (int32 g = 0; g < 2; ++g)
		{
			const FVector2D Off = GasOffset(g);
			if (FVector::Dist2D(Car->GetActorLocation(), O + FVector(Off.X, Off.Y, 0)) < 900.0f && Speed < 700.0f)
			{
				bAtStreet = true;
			}
		}
		const FVector Company = Yard + FVector(-2200, 2600, 0);
		const bool bAtYard = FVector::Dist2D(Car->GetActorLocation(), Company) < 800.0f && Speed < 700.0f;
		if (bAtYard && Truck.Ledger >= 0.0f && Truck.Fuel < Cap)
		{
			Truck.Fuel = FMath::Min(Cap, Truck.Fuel + 22.0f * DCCChopShop::PitSpeed(Truck.ChopPit) * DeltaSeconds);
		}
		else if (bAtYard && Truck.Ledger < 0.0f && Now > Truck.NextTell)
		{
			Tell(Car, TEXT("Yard pump is closed. Jan does not fuel a truck that's on the tab."));
			Truck.NextTell = Now + 6.0;
		}
		else if (bAtStreet && Truck.Fuel < Cap)
		{
			const float Before = Truck.Ledger;
			const float Gain = FMath::Min(40.0f * DCCChopShop::PitSpeed(Truck.ChopPit) * DeltaSeconds, Cap - Truck.Fuel);
			Truck.Fuel += Gain;
			Truck.Ledger -= Gain * 0.08f;
			if (Before >= 0.0f && Truck.Ledger < 0.0f)
			{
				Truck.bDebt = true;
				Tell(Car, TEXT("The tab went red. Other crews will treat you like a skip."));
				Radio(Car, TEXT("RR_Disp_Debt"));
			}
		}

		// Sitting at a station patches the hull (2026-11-14, Zoe: "damage to the vehicle restored when you stay
		// in the gas station"). Free at the street stations; the yard does it too unless you owe.
		Truck.bRepairing = false;
		if ((bAtStreet || (bAtYard && Truck.Ledger >= 0.0f)) && Truck.Hull < 100.0f)
		{
			Truck.bRepairing = true;
			Truck.Hull = FMath::Min(100.0f, Truck.Hull + 20.0f * DCCChopShop::PitSpeed(Truck.ChopPit) * DeltaSeconds);
			if (Truck.Hull >= 100.0f)
			{
				Tell(Car, TEXT("Patched up. Hull's back to full."));
			}
		}

		if (GasCanBits != 0)
		{
			const float BonusCap = Cap * 1.6f;
			for (int32 Can = 0; Can < 8; ++Can)
			{
				if ((GasCanBits & (1 << Can)) == 0)
				{
					continue;
				}
				const FVector At = Crossing((Can % 4) - 1, (Can / 4) * 2 - 1) + FVector(700.0f, 280.0f, 0.0f);
				if (FVector::Dist2D(Car->GetActorLocation(), At) < 220.0f)
				{
					GasCanBits &= ~(1 << Can);
					const float BeforeFuel = Truck.Fuel;
					Truck.Fuel = FMath::Min(BonusCap, Truck.Fuel + 28.0f);
					Tell(Car, TEXT("Gas can."));
					UE_LOG(LogTemp, Log, TEXT("[DCC Drive] gas can %d fuel %.0f -> %.0f (cap %.0f)"),
						Can, BeforeFuel, Truck.Fuel, BonusCap);
				}
			}
		}

		if (Truck.Fuel <= 0.0f && Truck.Cans > 0)
		{
			Truck.Cans = 0;
			Truck.Fuel = Cap;
			Truck.bLimpTold = false;
			Tell(Car, TEXT("Spare can. The tank is full."));
		}
		if (Truck.Fuel <= 0.0f && !Truck.bLimpTold)
		{
			Truck.bLimpTold = true;
			Tell(Car, TEXT("Empty. You're limping. Find a station, or Jan if you still have tab."));
		}
		if (Truck.Fuel > 8.0f)
		{
			Truck.bLimpTold = false;
		}

		const int32 BayRoles[] = { 1, 2, 3, 4 };
		for (int32 b = 0; b < 4; ++b)
		{
			const float Side = b < 2 ? -5200.0f + b * 1600.0f : 3600.0f + (b - 2) * 1600.0f;
			const FVector Bay = Yard + FVector(1400.0f, Side, 0);
			const FString Key = FString::Printf(TEXT("%s|%d"), *Truck.Name, BayRoles[b]);
			const bool bIn = FVector::Dist2D(Car->GetActorLocation(), Bay) < 560.0f;
			if (bIn && !BayInside.Contains(Key))
			{
				BayInside.Add(Key);
				BuyRole(Truck, BayRoles[b]);
			}
			else if (!bIn)
			{
				BayInside.Remove(Key);
			}
		}

		// Jan's spare can. One in the bed at a time, fourteen on the tab.
		{
			const FVector CanPad = Yard + FVector(-1400.0f, 1400.0f, 0.0f);
			const FString CanKey = Truck.Name + TEXT("|can");
			const bool bOnCan = FVector::Dist2D(Car->GetActorLocation(), CanPad) < 520.0f;
			if (bOnCan && !BayInside.Contains(CanKey))
			{
				BayInside.Add(CanKey);
				if (Truck.Cans > 0)
				{
					Tell(Car, TEXT("There is already a can in the bed."));
				}
				else if (Truck.Ledger < 0.0f)
				{
					Tell(Car, TEXT("Jan wants the tab clear before she hands you a can."));
				}
				else
				{
					const float Before = Truck.Ledger;
					Truck.Ledger -= 14.0f;
					Truck.Cans = 1;
					Tell(Car, TEXT("Spare can in the bed. Fourteen on the tab. It dumps itself when you run dry."));
					if (Before >= 0.0f && Truck.Ledger < 0.0f)
					{
						Truck.bDebt = true;
						Tell(Car, TEXT("That put you on the tab. The yard pump is closed, and other crews will hunt you."));
						Radio(Car, TEXT("RR_Disp_Debt"));
					}
				}
			}
			else if (!bOnCan)
			{
				BayInside.Remove(CanKey);
			}
		}

		float Pace = RepoRole(Truck.Role).Pace * DCCChopShop::Pace(Truck.ChopEngine);
		if (Truck.HookedId >= 0 && Marks.IsValidIndex(Truck.HookedId))
		{
			const FMark& Hooked = Marks[Truck.HookedId];
			if (Hooked.bHeavy && Hooked.bDocked)
			{
				const float Eng = FMath::Clamp(Truck.ChopEngine / 3.0f, 0.0f, 1.0f);
				Pace *= FMath::Lerp(0.46f, 0.94f, Eng);
			}
		}
		if (Truck.Fuel <= 0.0f)
		{
			Pace *= 0.42f;
		}
		if (Now < Truck.HitUntil)
		{
			Pace = FMath::Min(Pace, 0.34f);
		}
		if (Truck.Hull <= 0.0f)
		{
			Pace = FMath::Min(Pace, 0.30f); // wrecked: limping to a station
		}
		else if (Truck.Hull < 50.0f)
		{
			Pace *= FMath::Lerp(0.72f, 1.0f, Truck.Hull / 50.0f);
		}
		Car->SetRacePace(Pace);

		const bool bNearYard = FVector::Dist2D(Car->GetActorLocation(), Yard) < 3800.0f;
		if (Truck.Ledger < 0.0f && bNearYard && Now > Truck.NextBark)
		{
			Tell(Car, TEXT("Rhee will not look at you. Diaz is already on the radio with the other crews."));
			Truck.NextBark = Now + 14.0;
		}
		if (Truck.Ledger >= 0.0f)
		{
			Truck.bDebt = false;
		}
	}

	// Rivals: hunt whoever owes, otherwise stay on a mark.
	for (FTruck& Rival : Trucks)
	{
		ADCCRover* Car = Rival.Car.Get();
		if (!Car || Car->RallyDuty != 3)
		{
			continue;
		}
		TArray<FTruck*> Debtors;
		for (FTruck& Truck : Trucks)
		{
			if (Truck.bPlayer && Truck.Ledger < 0.0f && Truck.Car.IsValid())
			{
				Debtors.Add(&Truck);
			}
		}
		Debtors.Sort([](const FTruck& A, const FTruck& B) { return A.Ledger < B.Ledger; });
		// Night Shift (route 0) peels off for the worst tab. The other crew stays on the marks
		// until a second truck owes, then it takes that one.
		FTruck* Prey = nullptr;
		if (Debtors.Num() > 0 && (Rival.Route == 0 || Debtors.Num() > 1))
		{
			Prey = Debtors[FMath::Min(Rival.Route, Debtors.Num() - 1)];
		}
		const bool bThisOneHunts = Prey != nullptr;
		if (bThisOneHunts)
		{
			const FVector Goal = Prey->Car->GetActorLocation();
			if (!Rival.bHunting || !Car->bAutoPilotActive)
			{
				Car->AutoPilotAcceptanceRadius = 280.0f;
				Car->StartAutoPilotRoute({ Goal }, true);
				Rival.bHunting = true;
			}
			else if (Car->AutoPilotWaypoints.Num() > 0)
			{
				Car->AutoPilotWaypoints[0] = Goal;
				Car->AutoPilotWaypointIndex = 0;
			}
			Rival.HookedId = -1;
			if (FVector::Dist2D(Car->GetActorLocation(), Goal) < 560.0f && Now > Rival.NextTell)
			{
				Prey->HitUntil = Now + 1.5;
				HurtTruck(*Prey, 12.0f, nullptr);
				Multicast_RallyHit(Car->GetActorLocation(), Prey->Car->GetActorLocation(), 0);
				const float Before = Prey->Ledger;
				Prey->Ledger -= 6.0f;
				Prey->bDebt = true;
				Tell(Prey->Car.Get(), FString::Printf(TEXT("%s clipped you. The tab got worse."), *Rival.Name));
				if (Before >= 0.0f)
				{
					Tell(Prey->Car.Get(), TEXT("You're on the tab now."));
				}
				Rival.NextTell = Now + 5.0;
			}
		}
		else
		{
			if (Rival.bHunting || !Car->bAutoPilotActive)
			{
				TArray<FVector> Route;
				FillRoute(Rival.Route, Route);
				Car->AutoPilotAcceptanceRadius = 900.0f;
				Car->StartAutoPilotRoute(Route, true);
				Rival.bHunting = false;
			}
			// Crews hunt debtors. They do not take marks. A mark is the players' job.
			Rival.HookedId = -1;
		}
		Car->SetRacePace(0.50f);
	}

	for (int32 mi = 0; mi < Marks.Num(); ++mi)
	{
		FMark& Mark = Marks[mi];
		ADCCRover* Car = Mark.Car.Get();
		if (!Car)
		{
			if (!Mark.bRetired && bGo && Now >= Mark.RespawnAt)
			{
				SpawnMark(mi);
			}
			continue;
		}

		bool bNet = false;
		for (const FDCCRallyBoot& Net : Nets)
		{
			if (FVector::Dist2D(Car->GetActorLocation(), Net.At) < 700.0f)
			{
				bNet = true;
				break;
			}
		}
		bool bTraffic = false;
		for (const FTruck& Truck : Trucks)
		{
			const ADCCRover* Other = Truck.Car.Get();
			if (Other && Other->RallyDuty == 2 && FVector::Dist2D(Car->GetActorLocation(), Other->GetActorLocation()) < 420.0f)
			{
				bTraffic = true;
				break;
			}
		}

		ADCCRover* TowerCar = Mark.Tower.Get();
		FTruck* Tower = TowerCar ? TruckFor(TowerCar) : nullptr;
		if (!Tower || Tower->HookedId != mi)
		{
			Tower = nullptr;
			TowerCar = nullptr;
			Mark.Tower = nullptr;
			Mark.bDocked = false;
		}

		// A skittish car bolts when a truck gets close, unless somebody already has a line on it.
		if (Mark.Kind == 3 && !Mark.bAlerted && !Tower)
		{
			for (FTruck& Truck : Trucks)
			{
				const ADCCRover* Who = Truck.Car.Get();
				if (Truck.bPlayer && Who && FVector::Dist(Who->GetActorLocation(), Car->GetActorLocation()) < 2200.0f)
				{
					AlertMark(mi, &Truck);
					break;
				}
			}
		}

		float Scale = Mark.BasePace;
		if (bNet) { Scale *= 0.40f; }
		if (bTraffic) { Scale *= 0.70f; }

		if (Tower && TowerCar)
		{
			const float SpeedNow = Car->GetVelocity().Size2D();
			const float Free = FMath::Max(400.0f, Mark.BasePace * 5600.0f * 0.85f);
			const float Ratio = Mark.Kind < 2 ? 0.0f : SpeedNow / Free;
			const float Ease = FMath::Lerp(1.7f, 0.45f, FMath::Clamp(Ratio, 0.0f, 1.0f));
			const FVector Goal = Bumper(TowerCar);
			const FVector Pos = Car->GetActorLocation();
			const float Dist = FVector::Dist(Pos, Goal);

			if (!Mark.bDocked && Dist < 240.0f)
			{
				Mark.bDocked = true;
				TowerCar->RallyTrick = 1;
				TowerCar->RallyBalance = 0.0f;
				TowerCar->RallyOffBalance = 0.0f;
				TowerCar->RallyTrickUntil = Now + 3.5;
				TowerCar->RallyClampUntil = Now + 1.5;
				Tell(TowerCar, TEXT("CLAMPED! A and D hold the line."));
				UE_LOG(LogTemp, Log, TEXT("[DCC Drive] clamp: camera 1.5s, struggle 3.5s"));
				Radio(TowerCar, TEXT("RR_Disp_Bumper"));
				if (Mark.bHeavy && !Mark.bHeavyTold)
				{
					Mark.bHeavyTold = true;
					Tell(TowerCar, Tower->ChopEngine >= 3
						? TEXT("Heavy coach. This engine is pulling its weight.")
						: TEXT("Heavy coach. A stock engine crawls. The bored-out one keeps up."));
				}
			}

			float Drag = 1.0f;
			if (Mark.bDocked && TowerCar->RallyTrick == 1)
			{
				const float Wander = Mark.Kind >= 1 ? 0.85f : 0.45f;
				TowerCar->RallyBalance += FMath::Sin(static_cast<float>(Now) * (Mark.Kind >= 1 ? 3.2f : 1.8f)) * Wander * DeltaSeconds;
				TowerCar->RallyBalance = FMath::Clamp(
					TowerCar->RallyBalance - TowerCar->GetSteerInput() * 2.4f * DeltaSeconds, -1.6f, 1.6f);
				if (Tower && Tower->bCompanion)
				{
					// A companion keeps a steady hand: the line still wobbles where you can see it, and holds.
					TowerCar->RallyBalance = FMath::Clamp(TowerCar->RallyBalance, -0.7f, 0.7f);
				}
				if (FMath::Abs(TowerCar->RallyBalance) > 1.0f)
				{
					TowerCar->RallyOffBalance += DeltaSeconds;
					if (TowerCar->RallyOffBalance > 0.35f)
					{
						UE_LOG(LogTemp, Log, TEXT("[DCC Drive] struggle lost balance %.2f"), TowerCar->RallyBalance);
						Release(mi, true);
						Tell(TowerCar, TEXT("It got away."));
						continue;
					}
				}
				else
				{
					TowerCar->RallyOffBalance = 0.0f;
				}
				if (Now >= TowerCar->RallyTrickUntil && TowerCar->RallyTrick == 1)
				{
					TowerCar->RallyTrick = 0;
					TowerCar->RallyBalance = 0.0f;
					Tell(TowerCar, TEXT("It's on the hitch."));
					UE_LOG(LogTemp, Log, TEXT("[DCC Drive] struggle held"));
				}
			}

			if (Mark.bDocked && TowerCar->RallyTrick == 2)
			{
				TowerCar->RallyMagnet = FMath::Clamp(
					TowerCar->RallyMagnet + TowerCar->GetSteerInput() * 1.6f * DeltaSeconds, -1.0f, 1.0f);
				// The trick ring (2026-11-23). The car stays level now: the tilt that could drop it is gone, and the
				// skill is the timing. See ADCCRover's ring notes.
				TowerCar->RallyTilt = 0.0f;
				const double Clock = TowerCar->RallyClock();
				auto NextRing = [&](float Breath)
				{
					TowerCar->RallyBeatLength = ADCCRover::RallyRungSeconds(TowerCar->RallyTrickChain);
					TowerCar->RallyBeatAt = Clock + Breath + TowerCar->RallyBeatLength;
				};
				auto Judge = [&](uint8 Call)
				{
					TowerCar->RallyJudge = Call;
					++TowerCar->RallyJudgeSerial;
				};
				if (TowerCar->RallyBeatAt <= 0.0)
				{
					NextRing(0.6f);
				}
				const bool bCompanionTruck = Tower && Tower->bCompanion;
				if (bCompanionTruck && !TowerCar->bRallyPressed && Clock >= TowerCar->RallyBeatAt - 0.02)
				{
					// A companion presses on the beat, mostly well.
					TowerCar->bRallyPressed = true;
					TowerCar->RallyPressOffset = FMath::FRandRange(-0.14f, 0.12f);
				}
				if (TowerCar->bRallyPressed)
				{
					TowerCar->bRallyPressed = false;
					// The driver's own screen decides, within reason: a guest's press can be up to 300 ms older than
					// the host's clock says, never earlier than the host saw it (DCCIntegrity spirit: no free Perfects).
					const float Seen = float(Clock - TowerCar->RallyBeatAt);
					const float Off = FMath::Clamp(TowerCar->RallyPressOffset, Seen - 0.3f, Seen + 0.02f);
					if (Off < -0.45f)
					{
						// Far too early: the ring is still wide. Ignored, so mashing does not count as a miss either.
					}
					else if (FMath::Abs(Off) <= 0.17f)
					{
						const bool bPerfect = FMath::Abs(Off) <= 0.07f;
						const int32 Rung = TowerCar->RallyTrickChain;
						const int32 Points = FMath::RoundToInt(ADCCRover::RallyRungPoints(Rung) * (bPerfect ? 1.5f : 1.0f));
						TowerCar->RallyTrickScore += Points;
						TowerCar->RallyTrickChain = FMath::Min(Rung + 1, 50);
						TowerCar->RallyTrickMove = uint8(FMath::Min(Rung, 6) + 1);
						TowerCar->RallyTrickPhase = 0.0f;
						Judge(bPerfect ? 2 : 1);
						NextRing(0.8f);
						if (ADCCCharacterBase* Driver = TowerCar->Driver)
						{
							DCCAudience::Moment(this, Driver, bPerfect && Rung >= 3 ? DCCAudience::EMoment::PerfectTrick : DCCAudience::EMoment::Trick);
						}
						UE_LOG(LogTemp, Log, TEXT("[DCC Drive] ring %s %s +%d style %d (off %.3f)"), bPerfect ? TEXT("PERFECT") : TEXT("good"),
							TowerCar->RallyTrickLabel(), Points, TowerCar->RallyTrickScore, Off);
					}
					else
					{
						TowerCar->RallyTrickChain = 0;
						Judge(3);
						NextRing(1.0f);
						UE_LOG(LogTemp, Log, TEXT("[DCC Drive] ring miss (off %.3f) style %d"), Off, TowerCar->RallyTrickScore);
					}
				}
				else if (Clock > TowerCar->RallyBeatAt + 0.17 + 0.35)
				{
					// Let it pass: the ladder starts over. The points stay.
					TowerCar->RallyTrickChain = 0;
					Judge(3);
					NextRing(0.6f);
				}
				if (TowerCar->RallyTrickPhase < 1.0f)
				{
					TowerCar->RallyTrickPhase = FMath::Min(1.0f, TowerCar->RallyTrickPhase + DeltaSeconds / 0.75f);
				}
				const bool bFlipping = TowerCar->RallyTrickPhase < 1.0f && TowerCar->RallyTrickMove != 0;
				TowerCar->RallySpin += DeltaSeconds * (bFlipping ? 40.0f : 120.0f);
				float ExtraPitch = 0.0f;
				float ExtraRoll = 0.0f;
				if (bFlipping)
				{
					const float Arc = TowerCar->RallyTrickPhase * 360.0f;
					switch (TowerCar->RallyTrickMove)
					{
					case 1: ExtraPitch = Arc; break;
					case 2: ExtraRoll = Arc; break;
					case 3: ExtraPitch = -Arc; break;
					case 4: ExtraPitch = Arc; ExtraRoll = Arc; break;
					case 5: ExtraPitch = Arc * 2.0f; ExtraRoll = Arc * 2.0f; break;
					case 6: TowerCar->RallySpin += DeltaSeconds * 900.0f; ExtraPitch = FMath::Sin(Arc * PI / 180.0f) * 30.0f; break;
					default: ExtraPitch = Arc * 2.0f; ExtraRoll = -Arc * 2.0f; TowerCar->RallySpin += DeltaSeconds * 600.0f; break;
					}
				}
				const FVector Overhead = TowerCar->GetActorLocation()
					+ FVector::UpVector * 280.0f
					+ TowerCar->GetActorRightVector() * TowerCar->RallyMagnet * 80.0f;
				Car->SetActorLocation(Overhead, false, nullptr, ETeleportType::TeleportPhysics);
				Car->SetActorRotation(FRotator(
					TowerCar->RallyTilt + ExtraPitch,
					TowerCar->GetActorRotation().Yaw + TowerCar->RallySpin,
					TowerCar->RallyMagnet * 18.0f + ExtraRoll));
				TowerCar->RallyOffBalance = 0.0f;
			}
			else if (Mark.bDocked)
			{
				// A trailer, not a rigid boom (2026-11-14: "they just kind of clip into the side of a building").
				// It used to be snapped to one point 7 m behind the truck, so every turn swung it straight through
				// whatever was beside the road. Now its nose hangs under the magnet and its body trails along the
				// truck's own path, the way a towed car does, and it slides along walls instead of entering them.
				const FVector TFwd = TowerCar->GetActorForwardVector().GetSafeNormal2D();
				const FVector Hitch = TowerCar->GetActorLocation() - TFwd * (TowerCar->bWrecker ? 460.0f : 520.0f);
				FVector Trail = (Hitch - Pos).GetSafeNormal2D();
				if (Trail.IsNearlyZero())
				{
					Trail = TFwd;
				}
				const float TrailBack = Mark.bHeavy ? 640.0f : 250.0f;
				FVector Want = Hitch - Trail * TrailBack;
				Want.Z = Goal.Z;
				if (TowerCar->RallyTrick == 1)
				{
					Want += TowerCar->GetActorRightVector() * TowerCar->RallyBalance * 180.0f;
				}
				FHitResult Hit;
				Car->SetActorLocation(Want, true, &Hit);
				if (Hit.bBlockingHit && !Hit.bStartPenetrating)
				{
					// Slide along the wall for the rest of the move.
					const FVector Left = Want - Car->GetActorLocation();
					const FVector Slide = FVector::VectorPlaneProject(Left, Hit.Normal.GetSafeNormal2D());
					Car->SetActorLocation(Car->GetActorLocation() + Slide, true);
				}
				else if (Hit.bStartPenetrating)
				{
					// Already inside something (spawned that way, or a ramp): let it out rather than pin it.
					Car->SetActorLocation(Want, false, nullptr, ETeleportType::TeleportPhysics);
				}
				// Snagged far behind on a corner: pop it back under the magnet if that spot is clear.
				if (FVector::Dist2D(Car->GetActorLocation(), Hitch) > 900.0f)
				{
					Car->SetActorLocation(Goal, true);
				}
				Car->SetActorRotation(FRotator(0.0f, Trail.Rotation().Yaw, 0.0f));
				const float Cruise = RepoRole(Tower->Role).Pace * RepoRole(Tower->Role).Engine * 5600.0f;
				if (TowerCar->GetVelocity().Size2D() > Cruise * 1.25f)
				{
					Mark.Damage = FMath::Min(100.0f, Mark.Damage + 16.0f * DeltaSeconds);
				}
			}
			else
			{
				// Rover versus rover does not block, so a boxed-in pull is a distance check.
				// Straight through a parked car is slow and scars the mark. A gap does not.
				bool bScraping = false;
				auto Near = [&](const ADCCRover* Other)
				{
					if (!Other || Other == TowerCar || Other == Car || Other->RallyDuty == 2)
					{
						return;
					}
					if (FVector::Dist2D(Pos, Other->GetActorLocation()) < 520.0f)
					{
						bScraping = true;
					}
				};
				for (const TWeakObjectPtr<ADCCRover>& Block : Mark.Blockers)
				{
					Near(Block.Get());
				}
				for (const FTruck& Other : Trucks)
				{
					Near(Other.Car.Get());
				}
				if (bScraping)
				{
					Drag = 0.30f;
					Mark.Damage = FMath::Min(100.0f, Mark.Damage + 36.0f * DeltaSeconds);
				}
				// The magnet yanks. 2800 cm/s is a hard pull; the winch role is still 1.5x on top.
				// The coach is heavier. Engine levels get that yank back.
				const float Yank = Mark.bHeavy
					? FMath::Lerp(0.55f, 1.0f, FMath::Clamp(Tower->ChopEngine / 3.0f, 0.0f, 1.0f))
					: 1.0f;
				FVector Step = (Goal - Pos).GetSafeNormal() * (2800.0f * HookMul(*Tower) * Ease * Drag * Yank * DeltaSeconds);
				if (Step.SizeSquared() > FMath::Square(Dist))
				{
					Step = Goal - Pos;
				}
				// Swept, and sliding: the reel drags it around a corner, not through it (2026-11-14).
				FHitResult Hit;
				Car->SetActorLocation(Pos + Step, true, &Hit);
				if (Hit.bBlockingHit && !Hit.bStartPenetrating)
				{
					const FVector Slide = FVector::VectorPlaneProject(Pos + Step - Car->GetActorLocation(), Hit.Normal.GetSafeNormal2D());
					Car->SetActorLocation(Car->GetActorLocation() + Slide, true);
				}
				else if (Hit.bStartPenetrating)
				{
					Car->SetActorLocation(Pos + Step, false, nullptr, ETeleportType::TeleportPhysics);
				}
			}
			if (Car->Movement)
			{
				Car->Movement->StopMovementImmediately();
			}
			Car->bRallyHeld = true;
			Car->StopAutoPilot();
			Car->SetRacePace(0.20f);
			const float Line = FMath::Max(800.0f, HookLine(*Tower));
			Car->RallyStrain = Mark.bDocked ? 1.0f : FMath::Clamp(1.0f - (Dist - 220.0f) / Line, 0.0f, 1.0f);

			if (Mark.ScarTold < 1 && Mark.Damage >= 40.0f)
			{
				Mark.ScarTold = 1;
				Tell(TowerCar, TEXT("You're scarring it. The yard pays less for a beat-up car."));
			}
			else if (Mark.ScarTold < 2 && Mark.Damage >= 80.0f)
			{
				Mark.ScarTold = 2;
				Tell(TowerCar, TEXT("That one's wrecked. It will barely pay."));
			}
		}
		else if (Mark.bAlerted)
		{
			Mark.Hover = FMath::Min(1.0f, Mark.Hover + DeltaSeconds * 0.40f);
			FVector P = Car->GetActorLocation();
			const float GroundZ = GetActorLocation().Z + 160.0f;
			P.Z = FMath::FInterpTo(P.Z, GroundZ + Mark.Hover * 2600.0f, DeltaSeconds, 2.2f);
			Car->SetActorLocation(P);
			Car->bRallyHeld = true;

			const ADCCRover* Nearest = nullptr;
			float NearestDist = 0.0f;
			for (const FTruck& Truck : Trucks)
			{
				const ADCCRover* Who = Truck.Car.Get();
				if (!Truck.bPlayer || !Who)
				{
					continue;
				}
				const float D = FVector::Dist2D(Who->GetActorLocation(), P);
				if (!Nearest || D < NearestDist)
				{
					Nearest = Who;
					NearestDist = D;
				}
			}
			FVector Away = Nearest
				? (P - Nearest->GetActorLocation()).GetSafeNormal2D()
				: Car->GetActorForwardVector().GetSafeNormal2D();
			if (Away.IsNearlyZero())
			{
				Away = FVector(1, 0, 0);
			}
			FVector Goal = P + Away * 9000.0f;
			const FVector Centre = GetActorLocation();
			Goal.X = FMath::Clamp(Goal.X, Centre.X - MapHalf + 4000.0f, Centre.X + MapHalf - 4000.0f);
			Goal.Y = FMath::Clamp(Goal.Y, Centre.Y - MapHalf + 4000.0f, Centre.Y + MapHalf - 4000.0f);
			Goal.Z = P.Z;
			if (!Car->bAutoPilotActive || Car->AutoPilotWaypoints.Num() == 0)
			{
				Car->AutoPilotAcceptanceRadius = 500.0f;
				Car->StartAutoPilotRoute({ Goal }, true);
			}
			else
			{
				Car->AutoPilotWaypoints[0] = Goal;
				Car->AutoPilotWaypointIndex = 0;
			}
			Car->SetRacePace(FMath::Max(0.42f, Scale * 1.15f));
			Car->RallyStrain = 0.0f;
		}
		else
		{
			Car->bRallyHeld = false;
			Car->SetRacePace(Mark.Kind < 2 ? 0.20f : FMath::Max(0.22f, Scale));
			Car->RallyStrain = 0.0f;
			// A mark the shift has outgrown (cut loose after the wave moved on) comes back as the new kind.
			if (Mark.Kind < Wave)
			{
				for (const TWeakObjectPtr<ADCCRover>& Block : Mark.Blockers)
				{
					if (ADCCRover* Box = Block.Get())
					{
						Box->Destroy();
					}
				}
				Mark.Blockers.Reset();
				Car->Destroy();
				Mark.Car = nullptr;
				Mark.RespawnAt = Now;
			}
		}
	}

	for (FTruck& Truck : Trucks)
	{
		ADCCRover* Car = Truck.Car.Get();
		if (!Truck.bPlayer || !Car)
		{
			continue;
		}
		for (const FTruck& Other : Trucks)
		{
			const ADCCRover* Traffic = Other.Car.Get();
			if (!Traffic || Traffic->RallyDuty != 2)
			{
				continue;
			}
			if (FVector::Dist2D(Car->GetActorLocation(), Traffic->GetActorLocation()) < 400.0f)
			{
				Truck.HitUntil = FMath::Max(Truck.HitUntil, Now + 0.7);
				if (Now > Truck.NextTell)
				{
					Tell(Car, TEXT("Traffic. You lost your speed."));
					Truck.NextTell = Now + 4.0;
				}
				break;
			}
		}
		SyncKit(Truck);
	}
}

void ADCCArcadeKart::Release(int32 Slot, bool bTell)
{
	if (!Marks.IsValidIndex(Slot))
	{
		return;
	}
	FMark& Mark = Marks[Slot];
	if (ADCCRover* TowerCar = Mark.Tower.Get())
	{
		TowerCar->RallyTrick = 0;
		TowerCar->RallyBalance = 0.0f;
		TowerCar->RallyTilt = 0.0f;
		TowerCar->RallySpin = 0.0f;
		TowerCar->RallyMagnet = 0.0f;
		TowerCar->RallyTrickScore = 0;
		TowerCar->RallyOffBalance = 0.0f;
		TowerCar->ClearOverheadTrick();
		if (bTell)
		{
			Tell(TowerCar, TEXT("Line cut. No drop, no pay."));
			Radio(TowerCar, TEXT("RR_Disp_Cut"));
		}
	}
	for (FTruck& Truck : Trucks)
	{
		if (Truck.HookedId == Slot)
		{
			Truck.HookedId = -1;
		}
	}
	Mark.Tower = nullptr;
	Mark.bDocked = false;
	if (ADCCRover* Car = Mark.Car.Get())
	{
		Car->bRallyHeld = Mark.bAlerted;
		Car->StopAutoPilot();
		if (Mark.Kind >= 2 && !Mark.bAlerted && bGo)
		{
			TArray<FVector> Route;
			FillRoute(Mark.Route, Route);
			Car->SetRacePace(Mark.BasePace);
			Car->StartAutoPilotRoute(Route, true);
		}
		else if (!Mark.bAlerted)
		{
			Car->SetRacePace(0.20f);
		}
	}
}

void ADCCArcadeKart::Deliver(int32 Slot)
{
	if (!Marks.IsValidIndex(Slot))
	{
		return;
	}
	FMark& Mark = Marks[Slot];
	ADCCRover* TowerCar = Mark.Tower.Get();
	FTruck* Tower = TowerCar ? TruckFor(TowerCar) : nullptr;
	const double Now = ServerTime();
	const float Seconds = Mark.HookedAt > 0.0 ? static_cast<float>(Now - Mark.HookedAt) : 40.0f;
	const float Damage = FMath::Clamp(Mark.Damage, 0.0f, 100.0f);
	const float TimePay = FMath::Max(0.0f, 40.0f - Seconds);
	const float Clean = (100.0f - Damage) * 0.45f;
	float Pay = (40.0f + TimePay + Clean) * Mark.PayMul;
	// The style multiplier is paid here, at the turn-in, and only here (2026-11-23).
	int32 Style = 0;
	float StyleMul = 1.0f;
	if (TowerCar && TowerCar->RallyTrickScore > 0)
	{
		Style = TowerCar->RallyTrickScore;
		StyleMul = ADCCRover::RallyStyleMultiplier(Style);
		Pay *= StyleMul;
		UE_LOG(LogTemp, Log, TEXT("[DCC Drive] style %d pay x%.2f -> %.0f"), Style, StyleMul, Pay);
	}
	if (TowerCar)
	{
		TowerCar->RallyTrickMul = 1.0f;
	}
	if (TowerCar)
	{
		TowerCar->RallyTrick = 0;
		TowerCar->RallyTrickScore = 0;
		TowerCar->RallyTilt = 0.0f;
		TowerCar->RallySpin = 0.0f;
		TowerCar->ClearOverheadTrick();
	}
	const bool bWreck = Damage >= 80.0f;
	if (bWreck)
	{
		Pay *= 0.35f;
	}

	if (Tower)
	{
		const float Before = Tower->Ledger;
		Tower->Score += Pay;
		Tower->Ledger += 18.0f;
		++Tower->Nabs;
		if (Tower->bPlayer && Tower->Nabs == 10 && TowerCar && !bPractice)
		{
			DCCArcade::CompleteSeriesQuest(TowerCar->GetPlayerState(), TEXT("Kart"), DCCArcade::SeriesQuestXp());
		}
		if (Tower->BestNab <= 0.0f || Seconds < Tower->BestNab)
		{
			Tower->BestNab = Seconds;
		}
		Tower->HookedId = -1;
		// Scrap for the Chop Shop: every drop pays, a quick clean one pays more.
		if (TowerCar && !bPractice)
		{
			const int32 Scrap = Mark.bHeavy ? (bWreck ? 12 : 28) : (bWreck ? 4 : Seconds < 25.0f ? 15 : 10);
			UDCCWalletComponent::AwardScrap(TowerCar->GetPlayerState(), Scrap,
				Mark.bHeavy ? TEXT("the coach") : bWreck ? TEXT("a wreck is still parts") : TEXT("a clean drop"));
		}
		if (bWreck)
		{
			Tell(TowerCar, FString::Printf(TEXT("Dropped %s. %.0f points. You brought it in wrecked."), *Mark.Name, Pay));
			Radio(TowerCar, TEXT("RR_Disp_DropWreck"));
		}
		else
		{
			Tell(TowerCar, Style > 0
				? FString::Printf(TEXT("Dropped %s in %.0f seconds. Style %d, pay x%.2f. %.0f points."), *Mark.Name, Seconds, Style, StyleMul, Pay)
				: FString::Printf(TEXT("Dropped %s in %.0f seconds. %.0f points."), *Mark.Name, Seconds, Pay));
			Radio(TowerCar, TEXT("RR_Disp_Drop"));
		}
		if (Before < 0.0f && Tower->Ledger >= 0.0f)
		{
			Tower->bDebt = false;
			Tell(TowerCar, TEXT("Tab's clear. The yard pump is open."));
		}
		SyncKit(*Tower);
	}
	for (FTruck& Truck : Trucks)
	{
		if (Truck.HookedId == Slot)
		{
			Truck.HookedId = -1;
		}
	}
	if (ADCCRover* Car = Mark.Car.Get())
	{
		Car->bRallyHeld = false;
		Car->StopAutoPilot();
		Car->Destroy();
	}
	for (const TWeakObjectPtr<ADCCRover>& Block : Mark.Blockers)
	{
		if (ADCCRover* Box = Block.Get())
		{
			Box->Destroy();
		}
	}
	Mark.Blockers.Reset();
	Mark.Car = nullptr;
	Mark.Tower = nullptr;
	Mark.bDocked = false;
	Mark.HookedAt = -1.0;
	Mark.Damage = 0.0f;
	if (Mark.bHeavy)
	{
		Mark.bRetired = true;
		Mark.RespawnAt = Now + 100000.0;
	}
	else
	{
		Mark.RespawnAt = Now + 6.0;
	}
}

void ADCCArcadeKart::AlertMark(int32 Slot, FTruck* Who)
{
	if (!Marks.IsValidIndex(Slot))
	{
		return;
	}
	FMark& Mark = Marks[Slot];
	if (Mark.bAlerted || Mark.Kind != 3 || Mark.Tower.IsValid())
	{
		return;
	}
	Mark.bAlerted = true;
	if (ADCCRover* Car = Mark.Car.Get())
	{
		Car->bRallyHeld = true;
		Car->StopAutoPilot();
	}
	if (Who)
	{
		Tell(Who->Car.Get(), FString::Printf(TEXT("%s spooked. It's leaving the ground."), *Mark.Name));
	}
}

void ADCCArcadeKart::NoteDebt(FTruck& Truck, float Before)
{
	if (Before >= 0.0f && Truck.Ledger < 0.0f)
	{
		Truck.bDebt = true;
		Tell(Truck.Car.Get(), TEXT("The tab went red. Other crews will treat you like a skip."));
	}
}

void ADCCArcadeKart::ThrowNet(FTruck& Truck, const FVector& At)
{
	ADCCRover* Car = Truck.Car.Get();
	if (!Car)
	{
		return;
	}
	const double Now = ServerTime();
	if (Now < Truck.NetReadyAt)
	{
		Tell(Car, TEXT("The net is packing back up."));
		return;
	}
	FDCCRallyBoot Net;
	Net.Id = NextNetId++;
	Net.At = At;
	Net.At.Z = GetActorLocation().Z + 20.0f;
	Net.Until = Now + 7.0;
	Net.Owner = Truck.Name;
	Nets.Add(Net);
	Truck.NetReadyAt = Now + 9.0;
	Tell(Car, TEXT("Net's out. A slow car is easier to reel onto the bumper."));
}

void ADCCArcadeKart::BuyRole(FTruck& Truck, int32 RoleId)
{
	ADCCRover* Car = Truck.Car.Get();
	if (!Car)
	{
		return;
	}
	const FRepoRole& Def = RepoRole(RoleId);
	if (Truck.Role == RoleId)
	{
		Tell(Car, FString::Printf(TEXT("Already the %s truck."), Def.Name));
		return;
	}
	const float Before = Truck.Ledger;
	Truck.Ledger -= Def.Cost;
	Truck.Role = RoleId;
	Truck.BasePace = Def.Pace;
	Car->RallyEngine = Def.Engine;
	Car->RallyBoostExtra = Def.BoostExtra;
	Truck.Tools.Reset();
	Truck.Tools.Add(DCCRallyItems::Hook);
	if (Def.bNet)
	{
		Truck.Tools.Add(DCCRallyItems::Net);
	}
	Truck.Selected = 0;
	Car->SetRacePace(Def.Pace);
	FString Note = FString::Printf(TEXT("%s bolted on. Tab is %.0f."), Def.Name, Truck.Ledger);
	if (Def.bNet)
	{
		Note += TEXT(" [F] then [Q] throws the net.");
	}
	Tell(Car, Note);
	if (Before >= 0.0f && Truck.Ledger < 0.0f)
	{
		Truck.bDebt = true;
		Tell(Car, TEXT("That put you on the tab. Other crews are treating you like a skip, and the yard pump is closed."));
	}
	SyncKit(Truck);
}

void ADCCArcadeKart::SyncKit(FTruck& Truck)
{
	ADCCRover* Car = Truck.Car.Get();
	if (!Car)
	{
		return;
	}
	Car->RallyTools = Truck.Tools;
	if (!FMath::IsNearlyEqual(Car->RallyFuel, Truck.Fuel, 0.5f))
	{
		Car->RallyFuel = Truck.Fuel;
	}
	if (!FMath::IsNearlyEqual(Car->RallyHookRange, HookLine(Truck)))
	{
		Car->RallyHookRange = HookLine(Truck);
	}
	Car->RallyToolIndex = Truck.Tools.Num() > 0 ? FMath::Clamp(Truck.Selected, 0, Truck.Tools.Num() - 1) : 0;
	{
		const bool bHooked = Truck.HookedId >= 0 && Marks.IsValidIndex(Truck.HookedId) && Marks[Truck.HookedId].Car.IsValid();
		ADCCRover* Tow = bHooked ? Marks[Truck.HookedId].Car.Get() : nullptr;
		const bool bDocked = bHooked && Marks[Truck.HookedId].bDocked;
		const bool bYard = InYard(Car);
		if (Car->RallyTow != Tow) { Car->RallyTow = Tow; }
		if (Car->bRallyTowDocked != bDocked) { Car->bRallyTowDocked = bDocked; }
		if (Car->bRallyInYard != bYard) { Car->bRallyInYard = bYard; }
	}
	Car->RallyCargo.Reset();

	TArray<FString> Bits;
	Bits.Add(RepoRole(Truck.Role).Name);
	Bits.Add(FString::Printf(TEXT("Fuel %.0f%s"), Truck.Fuel, Truck.Cans > 0 ? TEXT("  CAN") : TEXT("")));
	if (Truck.Ledger < 0.0f)
	{
		Bits.Add(FString::Printf(TEXT("IN DEBT %.0f"), Truck.Ledger));
	}
	else
	{
		Bits.Add(FString::Printf(TEXT("Tab %.0f"), Truck.Ledger));
	}
	if (Truck.HookedId >= 0 && Marks.IsValidIndex(Truck.HookedId) && Marks[Truck.HookedId].Car.IsValid())
	{
		const FMark& Mark = Marks[Truck.HookedId];
		if (Mark.bDocked)
		{
			Bits.Add(FString::Printf(TEXT("ON THE BUMPER  %s"), *Mark.Name));
		}
		else
		{
			const int32 Pct = FMath::RoundToInt(FMath::Clamp(Mark.Car->RallyStrain, 0.0f, 1.0f) * 100.0f);
			Bits.Add(FString::Printf(TEXT("MAGNET %s %d%%"), *Mark.Name, Pct));
		}
	}
	else
	{
		Bits.Add(TEXT("[RMB] aim   [Q] hook"));
	}
	Bits.Add(FString::Printf(TEXT("Bank %.0f"), Truck.Score));
	const FString Status = FString::Join(Bits, TEXT("   "));
	if (Car->RallyStatus != Status)
	{
		Car->RallyStatus = Status;
	}
}

void ADCCArcadeKart::TickTraffic()
{
	// Every AI-driven car needs a controller (2026-11-13): the rover's floating-pawn movement only applies
	// input when a local controller possesses it, and cars spawned at runtime get none - so traffic, the
	// rival crews and running marks were all flooring a throttle nothing listened to.
	for (TActorIterator<ADCCRover> It(GetWorld()); It; ++It)
	{
		const uint8 Duty = It->RallyDuty;
		if ((Duty == 1 || Duty == 2 || Duty == 3) && !It->GetController())
		{
			It->SpawnDefaultController();
		}
	}

	// Where the first traffic car is, every 15 s: proof it is moving, in the log ([DCC Rally]).
	static double NextTrafficLog = 0.0;
	if (ServerTime() >= NextTrafficLog)
	{
		NextTrafficLog = ServerTime() + 15.0;
		for (const FTruck& Truck : Trucks)
		{
			if (const ADCCRover* Car = Truck.Car.Get(); Car && Car->RallyDuty == 2)
			{
				UE_LOG(LogTemp, Log, TEXT("[DCC Rally] traffic at %s heading for crossing %d,%d, speed %.0f"),
					*Car->GetActorLocation().ToCompactString(), Truck.To.X, Truck.To.Y, Car->GetVelocity().Size());
				break;
			}
		}
	}
	for (FTruck& Truck : Trucks)
	{
		ADCCRover* Car = Truck.Car.Get();
		if (!Car || Car->RallyDuty != 2)
		{
			continue;
		}
		const FVector Target = Crossing(Truck.To.X, Truck.To.Y);
		const bool bArrived = FVector::Dist2D(Car->GetActorLocation(), Target) < 1500.0f;
		if (Car->bAutoPilotActive && !bArrived)
		{
			continue;
		}
		if (bArrived)
		{
			// Pick the next crossing: straight on most of the time, a turn otherwise, never back.
			const FIntPoint Dir = Truck.To - Truck.From;
			TArray<FIntPoint> Options;
			const FIntPoint Straight = Truck.To + Dir;
			const FIntPoint Left = Truck.To + FIntPoint(-Dir.Y, Dir.X);
			const FIntPoint Right = Truck.To + FIntPoint(Dir.Y, -Dir.X);
			auto OnGrid = [](const FIntPoint& P) { return FMath::Abs(P.X) <= StreetRadius && FMath::Abs(P.Y) <= StreetRadius; };
			if (OnGrid(Straight)) { Options.Add(Straight); Options.Add(Straight); }
			if (OnGrid(Left)) { Options.Add(Left); }
			if (OnGrid(Right)) { Options.Add(Right); }
			if (Options.IsEmpty()) { Options.Add(Truck.From); } // a dead end: the only way back
			Truck.From = Truck.To;
			Truck.To = Options[FMath::RandRange(0, Options.Num() - 1)];
		}
		// Aim down the right-hand lane toward the next crossing.
		const FVector A = Crossing(Truck.From.X, Truck.From.Y), B = Crossing(Truck.To.X, Truck.To.Y);
		const FVector Heading = (B - A).GetSafeNormal2D();
		const FVector RightLane = FVector(-Heading.Y, Heading.X, 0.0f) * 700.0f;
		Car->AutoPilotAcceptanceRadius = 900.0f;
		Car->StartAutoPilotRoute({ B + RightLane }, false); // straight for the next crossing's lane: never back toward one behind
		Car->SetRacePace(Truck.BasePace);
	}
}

FLinearColor ADCCArcadeKart::MarkColour(const FString& Plate)
{
	static const FLinearColor Palette[] = {
		FLinearColor(1.0f, 0.55f, 0.08f), // amber
		FLinearColor(0.35f, 1.0f, 0.25f), // lime
		FLinearColor(0.2f, 0.85f, 1.0f),  // cyan
		FLinearColor(0.75f, 0.35f, 1.0f), // violet
		FLinearColor(1.0f, 0.25f, 0.6f),  // hot pink
		FLinearColor(1.0f, 0.95f, 0.3f),  // yellow
	};
	return Palette[GetTypeHash(Plate) % UE_ARRAY_COUNT(Palette)];
}

void ADCCArcadeKart::Radio(ADCCRover* Car, const TCHAR* Row)
{
	if (Car && Car->GetPlayerState())
	{
		Car->Client_RallyRadio(FName(Row));
	}
}

void ADCCArcadeKart::Tell(ADCCRover* Car, const FString& Message)
{
	if (Car)
	{
		Car->Client_RallyNote(Message);
	}
}

ADCCArcadeKart::FTruck* ADCCArcadeKart::TruckFor(ADCCRover* Car)
{
	for (FTruck& Truck : Trucks)
	{
		if (Truck.Car.Get() == Car)
		{
			return &Truck;
		}
	}
	return nullptr;
}

int32 ADCCArcadeKart::MarkIndex(const ADCCRover* Car) const
{
	if (!Car)
	{
		return -1;
	}
	for (int32 i = 0; i < Marks.Num(); ++i)
	{
		if (Marks[i].Car.Get() == Car)
		{
			return i;
		}
	}
	return -1;
}

float ADCCArcadeKart::HookLine(const FTruck& Truck) const
{
	if (Truck.bCompanion)
	{
		return 2200.0f; // about what a player gets from a line upgrade
	}
	if (!Truck.bPlayer)
	{
		return 1600.0f;
	}
	return RepoRole(Truck.Role).Line * DCCChopShop::HookLine(Truck.ChopLine);
}

float ADCCArcadeKart::HookMul(const FTruck& Truck) const
{
	if (!Truck.bPlayer)
	{
		return 1.15f;
	}
	return RepoRole(Truck.Role).Hook;
}

void ADCCArcadeKart::UseTool(ADCCRover* Car)
{
	FTruck* Truck = TruckFor(Car);
	if (!Truck || !Car)
	{
		return;
	}
	if (!bGo)
	{
		Tell(Car, TEXT("Wait for the flag. The bays are open if you want a different truck."));
		return;
	}
	const int32 Index = Truck->Tools.Num() > 0 ? FMath::Clamp(Truck->Selected, 0, Truck->Tools.Num() - 1) : 0;
	const FName Tool = Truck->Tools.IsValidIndex(Index) ? Truck->Tools[Index] : DCCRallyItems::Hook;
	if (Tool == DCCRallyItems::Net)
	{
		ThrowNet(*Truck, Car->GetActorLocation() + Car->GetActorForwardVector() * 1200.0f);
		return;
	}

	// Q without the aim camera is the tow, not the shot. The shot comes in through FireHook.
	if (Truck->HookedId >= 0 && Marks.IsValidIndex(Truck->HookedId))
	{
		FMark& Mark = Marks[Truck->HookedId];
		if (Mark.bDocked && Car->RallyTrick == 1)
		{
			Tell(Car, TEXT("Still fighting the line."));
			return;
		}
		if (Mark.bDocked && Car->RallyTrick == 2 && !InYard(Car))
		{
			// No mid-tow banking any more (2026-11-23): the tricks pay at the turn-in.
			Tell(Car, TEXT("Keep it up there. Q drops it once you are in the yard."));
			return;
		}
		if (Mark.bDocked && InYard(Car))
		{
			Deliver(Truck->HookedId);
			return;
		}
		if (Mark.bDocked && Car->RallyTrick == 0)
		{
			Car->RallyTrick = 2;
			Car->RallyTilt = 0.0f;
			Car->RallyMagnet = 0.0f;
			Car->RallySpin = 0.0f;
			Car->RallyTrickScore = 0;
			Car->RallyOffBalance = 0.0f;
			Car->ClearOverheadTrick();
			Tell(Car, TEXT("Overhead. The truck drives itself to the yard. Press SPACE as the ring closes. Each hit is a bigger trick, and the yard pays for style."));
			UE_LOG(LogTemp, Log, TEXT("[DCC Drive] hoist"));
			SyncKit(*Truck);
			return;
		}
		Release(Truck->HookedId, true);
		SyncKit(*Truck);
		return;
	}
	Tell(Car, TEXT("Right mouse aims the magnet. [Q] fires it."));
}

void ADCCArcadeKart::FireHook(ADCCRover* Car, FVector Dir)
{
	FTruck* Truck = TruckFor(Car);
	if (!Truck || !Car)
	{
		return;
	}
	if (!bGo)
	{
		Tell(Car, TEXT("Wait for the flag. The bays are open if you want a different truck."));
		return;
	}
	Dir = Dir.GetSafeNormal();
	if (Dir.IsNearlyZero())
	{
		Dir = Car->GetActorForwardVector();
	}
	// A downward aim is flattened. The street slab is the first thing a dipped shot would hit,
	// and the mark's body sits at the truck's own height. Upward aim is kept, for the ones that fly.
	if (Dir.Z < 0.12f)
	{
		Dir.Z = 0.0f;
		Dir = Dir.GetSafeNormal();
	}

	const int32 Index = Truck->Tools.Num() > 0 ? FMath::Clamp(Truck->Selected, 0, Truck->Tools.Num() - 1) : 0;
	const FName Tool = Truck->Tools.IsValidIndex(Index) ? Truck->Tools[Index] : DCCRallyItems::Hook;
	if (Tool == DCCRallyItems::Net)
	{
		ThrowNet(*Truck, Car->GetActorLocation() + Dir * 1200.0f);
		return;
	}
	if (Truck->Hull <= 0.0f)
	{
		Tell(Car, TEXT("Too wrecked to run the magnet. Sit under a gas station canopy to patch up."));
		return;
	}
	if (Truck->HookedId >= 0)
	{
		Tell(Car, TEXT("The magnet's already locked. Right mouse off, then [Q] lifts it, or drops it in the yard."));
		return;
	}

	const float Line = HookLine(*Truck);
	const FVector Start = Car->GetActorLocation() + FVector(0.0f, 0.0f, 20.0f);
	const FVector End = Start + Dir * Line;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(RepoHook), false, Car);
	const bool bHit = GetWorld()->SweepSingleByChannel(
		Hit, Start, End, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(70.0f), Params);

	// A miss that passes close to a skittish car is enough to spook it.
	auto AlertAlongShot = [&]()
	{
		const FVector Span = End - Start;
		const float SpanLenSq = Span.SizeSquared();
		for (int32 i = 0; i < Marks.Num(); ++i)
		{
			ADCCRover* MarkCar = Marks[i].Car.Get();
			if (!MarkCar || Marks[i].Kind != 3 || Marks[i].bAlerted || Marks[i].Tower.IsValid() || SpanLenSq < 1.0f)
			{
				continue;
			}
			const float T = FMath::Clamp(FVector::DotProduct(MarkCar->GetActorLocation() - Start, Span) / SpanLenSq, 0.0f, 1.0f);
			const FVector Closest = Start + Span * T;
			if (FVector::Dist(Closest, MarkCar->GetActorLocation()) < 900.0f)
			{
				AlertMark(i, Truck);
			}
		}
	};

	ADCCRover* HitCar = bHit ? Cast<ADCCRover>(Hit.GetActor()) : nullptr;
	// A near miss still locks. The magnet grabs a mark within a few metres of the beam.
	if (!HitCar || HitCar->RallyDuty != 1)
	{
		const FVector Span = End - Start;
		const float SpanLenSq = Span.SizeSquared();
		ADCCRover* Near = nullptr;
		float Best = 520.0f;
		for (int32 i = 0; i < Marks.Num(); ++i)
		{
			ADCCRover* MarkCar = Marks[i].Car.Get();
			if (!MarkCar || Marks[i].Tower.IsValid() || SpanLenSq < 1.0f)
			{
				continue;
			}
			const float T = FMath::Clamp(FVector::DotProduct(MarkCar->GetActorLocation() - Start, Span) / SpanLenSq, 0.0f, 1.0f);
			const float Off = FVector::Dist(Start + Span * T, MarkCar->GetActorLocation());
			if (Off < Best)
			{
				Best = Off;
				Near = MarkCar;
			}
		}
		if (Near)
		{
			HitCar = Near;
		}
	}
	if (!HitCar || HitCar->RallyDuty != 1)
	{
		AlertAlongShot();
		if (HitCar)
		{
			const float Before = Truck->Ledger;
			Truck->Score -= 15.0f;
			Truck->Ledger -= 12.0f;
			++Truck->Fines;
			Tell(Car, TEXT("That's not your mark. Fine. The magnet scarred somebody else's car."));
			Radio(Car, TEXT("RR_Disp_Wrong"));
			NoteDebt(*Truck, Before);
			SyncKit(*Truck);
		}
		else
		{
			Tell(Car, bHit ? TEXT("The magnet hit a wall.") : TEXT("Magnet missed."));
		}
		return;
	}

	const int32 Slot = MarkIndex(HitCar);
	if (Slot < 0)
	{
		Tell(Car, TEXT("Magnet missed."));
		return;
	}
	if (Marks[Slot].Tower.IsValid())
	{
		Tell(Car, FString::Printf(TEXT("%s is already locked."), *Marks[Slot].Name));
		return;
	}

	FMark& Mark = Marks[Slot];
	Truck->HookedId = Slot;
	Mark.Tower = Car;
	Mark.HookedAt = ServerTime();
	Mark.bDocked = false;
	HitCar->bRallyHeld = true;
	HitCar->StopAutoPilot();
	if (HitCar->Movement)
	{
		HitCar->Movement->StopMovementImmediately();
	}
	Tell(Car, FString::Printf(TEXT("Locked %s. The magnet's got it."), *Mark.Name));
	Radio(Car, TEXT("RR_Disp_Hooked"));
	RollTrouble(Slot, *Truck);
	SyncKit(*Truck);
}

void ADCCArcadeKart::CycleTool(ADCCRover* Car)
{
	FTruck* Truck = TruckFor(Car);
	if (!Truck || Truck->Tools.Num() < 2)
	{
		return;
	}
	Truck->Selected = (Truck->Selected + 1) % Truck->Tools.Num();
	SyncKit(*Truck);
	const FName Tool = Truck->Tools[Truck->Selected];
	const DCCRallyItems::FItem* Item = DCCRallyItems::Find(Tool);
	Tell(Car, FString::Printf(TEXT("%s ready."), Item ? Item->Name : TEXT("Hook")));
}

void ADCCArcadeKart::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCArcadeKart, Nets);
	DOREPLIFETIME(ADCCArcadeKart, ShiftEndsAt);
	DOREPLIFETIME(ADCCArcadeKart, bPractice);
	DOREPLIFETIME(ADCCArcadeKart, Crew);
	DOREPLIFETIME(ADCCArcadeKart, Board);
	DOREPLIFETIME(ADCCArcadeKart, FlagAt);
	DOREPLIFETIME(ADCCArcadeKart, RallyWave);
	DOREPLIFETIME(ADCCArcadeKart, GasCanBits);
}

void ADCCArcadeKart::DebugPose(const FString& What)
{
	FTruck* Truck = nullptr;
	for (FTruck& One : Trucks)
	{
		if (One.bPlayer && One.Car.IsValid())
		{
			Truck = &One;
			break;
		}
	}
	if (!Truck || Marks.Num() == 0 || !Marks[0].Car.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[DCC Drive] pose %s refused (truck %d marks %d)"),
			*What, Truck ? 1 : 0, Marks.Num());
		return;
	}
	FMark& Mark = Marks[0];
	ADCCRover* Car = Truck->Car.Get();
	ADCCRover* Tow = Mark.Car.Get();
	Truck->HookedId = 0;
	Mark.Tower = Car;
	Mark.bDocked = true;
	Car->bRallyDevHold = false;
	Tow->bRallyHeld = true;
	Tow->StopAutoPilot();
	const FString Kind = What.ToLower();
	const bool bRamps = Kind.StartsWith(TEXT("ramp"));
	if (Kind.StartsWith(TEXT("flip")) || Kind.StartsWith(TEXT("road")) || bRamps)
	{
		if (Kind.StartsWith(TEXT("road")) || bRamps)
		{
			// Seat the driver, then put the truck on a street so the yard run has somewhere to go.
			// "ramp" starts on the north-south skyway street, facing the yard, so the run has to pass the deck.
			if (UWorld* World = GetWorld())
			{
				if (APlayerController* PC = World->GetFirstPlayerController())
				{
					if (ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(PC->GetPawn()))
					{
						Car->EnterRover(Crawler);
					}
				}
			}
			const FVector Far = bRamps ? Crossing(1, 2) : Crossing(-2, -1);
			Car->SetActorLocation(Far);
			Car->SetActorRotation(FRotator(0.0f, -90.0f, 0.0f));
			if (Car->Movement)
			{
				Car->Movement->StopMovementImmediately();
			}
			UE_LOG(LogTemp, Log, TEXT("[DCC Drive] pose %s driver %s at %s"),
				bRamps ? TEXT("ramp") : TEXT("road"),
				Car->Driver ? *Car->Driver->GetName() : TEXT("none"), *Far.ToCompactString());
		}
		Car->RallyTrick = 2;
		Car->RallyTilt = 8.0f;
		Car->RallyMagnet = 0.25f;
		Car->RallySpin = 40.0f;
		Car->RallyTrickScore = 24;
		Car->ClearOverheadTrick();
		Car->bRallyDevHold = bRamps;
		Tow->SetActorLocation(Car->GetActorLocation() + FVector(40.0f, 0.0f, 280.0f));
		Tow->SetActorRotation(FRotator(8.0f, Car->GetActorRotation().Yaw + 40.0f, 4.0f));
	}
	else if (Kind.StartsWith(TEXT("drop")))
	{
		Car->RallyTrick = 2;
		Car->RallyTilt = 82.0f;
		Car->RallyMagnet = -0.8f;
		Car->RallySpin = 90.0f;
		Car->RallyOffBalance = -3.0f;
		Tow->SetActorLocation(Car->GetActorLocation() + FVector(120.0f, 0.0f, 180.0f));
		Tow->SetActorRotation(FRotator(82.0f, Car->GetActorRotation().Yaw, -20.0f));
	}
	else
	{
		Car->RallyTrick = 1;
		Car->RallyBalance = 0.35f;
		Car->RallyTrickUntil = ServerTime() + 8.0;
		Car->RallyClampUntil = ServerTime() + 2.0;
		Tow->SetActorLocation(Car->GetActorLocation() - Car->GetActorForwardVector() * 520.0f
			+ Car->GetActorRightVector() * 70.0f);
	}
	SyncKit(*Truck);
	UE_LOG(LogTemp, Log, TEXT("[DCC Drive] pose %s trick %d tilt %.0f truck %s"),
		*What, Car->RallyTrick, Car->RallyTilt, *Car->GetActorLocation().ToString());
}

void ADCCArcadeKart::RefreshBoard()
{
	FlagAt = GoAt;
	RallyWave = Wave;

	TArray<const FTruck*> Order;
	for (const FTruck& Truck : Trucks)
	{
		if (Truck.bPlayer || Truck.bCompanion)
		{
			Order.Add(&Truck);
		}
	}
	Order.Sort([](const FTruck& A, const FTruck& B)
	{
		if (A.Score != B.Score) { return A.Score > B.Score; }
		return A.Nabs > B.Nabs;
	});
	TArray<FDCCRallyCrewRow> NewCrew;
	for (const FTruck* Truck : Order)
	{
		FDCCRallyCrewRow& Row = NewCrew.AddDefaulted_GetRef();
		Row.Name = Truck->Name;
		Row.Score = FMath::RoundToFloat(Truck->Score);
		Row.Nabs = Truck->Nabs;
		Row.Ledger = FMath::RoundToFloat(Truck->Ledger);
		{
			const float Cap = DCCChopShop::TankCapacity(Truck->ChopTank);
			Row.Fuel = Cap > 1.0f ? FMath::Clamp(Truck->Fuel / Cap * 100.0f, 0.0f, 100.0f) : 0.0f;
		}
		Row.Fines = Truck->Fines;
		Row.Tickets = Truck->Tickets;
		Row.Role = Truck->Role;
		Row.BestNab = Truck->BestNab;
		Row.Hull = FMath::RoundToFloat(Truck->Hull);
		Row.bRepairing = Truck->bRepairing;
	}
	auto SameCrew = [](const FDCCRallyCrewRow& A, const FDCCRallyCrewRow& B)
	{
		return A.Name == B.Name && A.Score == B.Score && A.Nabs == B.Nabs && A.Ledger == B.Ledger && A.Fuel == B.Fuel
			&& A.Fines == B.Fines && A.Tickets == B.Tickets && A.Role == B.Role && A.BestNab == B.BestNab
			&& A.Hull == B.Hull && A.bRepairing == B.bRepairing;
	};
	bool bCrewSame = NewCrew.Num() == Crew.Num();
	for (int32 i = 0; bCrewSame && i < NewCrew.Num(); ++i) { bCrewSame = SameCrew(NewCrew[i], Crew[i]); }
	if (!bCrewSame) { Crew = MoveTemp(NewCrew); }

	TArray<FDCCRallyMarkRow> NewBoard;
	for (const FMark& Mark : Marks)
	{
		FDCCRallyMarkRow& Row = NewBoard.AddDefaulted_GetRef();
		Row.Plate = Mark.Name;
		ADCCRover* Car = Mark.Car.Get();
		if (!Car)
		{
			Row.State = 7;
			continue;
		}
		Row.Damage = FMath::RoundToFloat(Mark.Damage);
		if (const ADCCRover* Tower = Mark.Tower.Get())
		{
			Row.State = Mark.bDocked ? 6 : 5;
			Row.Strain = FMath::RoundToFloat(FMath::Clamp(Car->RallyStrain, 0.0f, 1.0f) * 20.0f) / 20.0f;
			for (const FTruck& Truck : Trucks)
			{
				if (Truck.Car.Get() == Tower) { Row.Tower = Truck.Name; break; }
			}
		}
		else if (Mark.bAlerted)
		{
			Row.State = 4;
		}
		else
		{
			Row.State = uint8(FMath::Clamp(Mark.Kind, 0, 3));
		}
	}
	auto SameMark = [](const FDCCRallyMarkRow& A, const FDCCRallyMarkRow& B)
	{
		return A.Plate == B.Plate && A.State == B.State && A.Strain == B.Strain && A.Damage == B.Damage && A.Tower == B.Tower;
	};
	bool bBoardSame = NewBoard.Num() == Board.Num();
	for (int32 i = 0; bBoardSame && i < NewBoard.Num(); ++i) { bBoardSame = SameMark(NewBoard[i], Board[i]); }
	if (!bBoardSame) { Board = MoveTemp(NewBoard); }
}

void ADCCArcadeKart::ClientTick(float DeltaSeconds)
{
	// Hide a taken can once, when the replicated bits change. A full actor scan every frame is the whole city.
	{
		static int32 ShownBits = 255;
		if (ShownBits != GasCanBits)
		{
			ShownBits = GasCanBits;
			if (UWorld* World = GetWorld())
			{
				for (TActorIterator<AActor> It(World); It; ++It)
				{
					for (const FName& Tag : It->Tags)
					{
						const FString Label = Tag.ToString();
						if (!Label.StartsWith(TEXT("GasCan")))
						{
							continue;
						}
						const int32 Index = FCString::Atoi(*Label.RightChop(6));
						if (Index >= 0 && Index < 8 && (GasCanBits & (1 << Index)) == 0)
						{
							It->SetActorHiddenInGame(true);
							It->SetActorEnableCollision(false);
						}
					}
				}
			}
		}
	}
	FDCCRallyAmbience::Tick(this, DeltaSeconds);
	TickWalkers(DeltaSeconds);
	const double Now = ServerTime();

	// The chase camera sits above a station roof, so the roof would hide your own truck while it fuels and repairs.
	if (UWorld* World = GetWorld())
	{
		const APlayerController* Local = World->GetFirstPlayerController();
		const APawn* Mine = Local ? Local->GetPawn() : nullptr;
		for (const TWeakObjectPtr<AActor>& Canopy : Canopies)
		{
			if (AActor* Roof = Canopy.Get())
			{
				const bool bUnder = Mine && FMath::Abs(Mine->GetActorLocation().X - Roof->GetActorLocation().X) < 1900.0f
					&& FMath::Abs(Mine->GetActorLocation().Y - Roof->GetActorLocation().Y) < 1600.0f;
				if (Roof->IsHidden() != bUnder)
				{
					Roof->SetActorHiddenInGame(bUnder);
				}
			}
		}
	}

	TSet<const ADCCRover*> Live;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ADCCRover> It(World); It; ++It)
		{
			const bool bMark = It->RallyDuty == 1;
			const bool bRival = It->RallyDuty == 3;
			if (!bMark && !bRival)
			{
				continue;
			}
			Live.Add(*It);
			const TWeakObjectPtr<ADCCRover> Key(*It);
			const FVector P = It->GetActorLocation();
			const float Strain = FMath::Clamp(It->RallyStrain, 0.0f, 1.0f);
			// Marks stay visible the whole shift as an edge outline in their plate colour (2026-11-14:
			// the full-body gold wash and the column over the roof were too much). Strength stays under 1
			// so the Fresnel reads as a rim. The reel still thickens it a little.
			if (bMark && It->Body)
			{
				TWeakObjectPtr<UMaterialInstanceDynamic>& Glow = MarkGlows.FindOrAdd(Key);
				if (!Glow.IsValid())
				{
					if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DCC/Vehicles/RepoTruck/M_MarkGlow.M_MarkGlow")))
					{
						UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, It->Body);
						It->Body->SetOverlayMaterial(Mid);
						Glow = Mid;
					}
				}
				if (UMaterialInstanceDynamic* Mid = Glow.Get())
				{
					Mid->SetVectorParameterValue(TEXT("Color"), MarkColour(It->RallyPlate));
					Mid->SetScalarParameterValue(TEXT("Strength"), 0.38f + 0.22f * Strain);
				}
			}
			if (bMark)
			{
				if (FBeacon* Existing = Beacons.Find(Key))
				{
					if (AActor* Beam = Existing->Beam.Get()) { Beam->Destroy(); }
					if (AActor* Sign = Existing->Sign.Get()) { Sign->Destroy(); }
					Beacons.Remove(Key);
				}
				continue;
			}
			// Rival wreckers keep a short red column. Marks do not.
			const FLinearColor Colour(0.72f, 0.10f, 0.08f);
			FBeacon& Beacon = Beacons.FindOrAdd(Key);
			const float HalfH = 900.0f;
			if (!Beacon.Beam.IsValid())
			{
				Beacon.Beam = Shape(TEXT("Cylinder"), P + FVector(0, 0, HalfH),
					FVector(110.0f, 110.0f, HalfH * 2.0f),
					Colour, FRotator::ZeroRotator, false);
			}
			if (AActor* Beam = Beacon.Beam.Get())
			{
				Beam->SetActorLocation(P + FVector(0, 0, HalfH));
				if (UStaticMeshComponent* Mesh = Beam->FindComponentByClass<UStaticMeshComponent>())
				{
					if (UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0)))
					{
						Mid->SetVectorParameterValue(TEXT("Color"), Colour);
						Mid->SetVectorParameterValue(TEXT("BaseColor"), Colour);
					}
				}
			}
			if (AActor* Sign = Beacon.Sign.Get())
			{
				Sign->Destroy();
				Beacon.Sign = nullptr;
			}
		}
	}
	for (auto It = Beacons.CreateIterator(); It; ++It)
	{
		if (Live.Contains(It.Key().Get()))
		{
			continue;
		}
		if (AActor* Beam = It.Value().Beam.Get())
		{
			Beam->Destroy();
		}
		if (AActor* Sign = It.Value().Sign.Get())
		{
			Sign->Destroy();
		}
		It.RemoveCurrent();
	}

	TSet<int32> LiveNets;
	for (const FDCCRallyBoot& Net : Nets)
	{
		if (Net.Until <= Now)
		{
			continue;
		}
		LiveNets.Add(Net.Id);
		TWeakObjectPtr<AActor>& Visual = NetVisuals.FindOrAdd(Net.Id);
		if (!Visual.IsValid())
		{
			Visual = Shape(TEXT("Cylinder"), Net.At + FVector(0, 0, 20), FVector(1400, 1400, 30),
				FLinearColor(0.85f, 0.42f, 0.12f), FRotator::ZeroRotator, false);
		}
		if (AActor* Actor = Visual.Get())
		{
			Actor->SetActorLocation(Net.At + FVector(0, 0, 24));
		}
	}
	for (auto It = NetVisuals.CreateIterator(); It; ++It)
	{
		if (!LiveNets.Contains(It.Key()))
		{
			if (AActor* Actor = It.Value().Get())
			{
				Actor->Destroy();
			}
			It.RemoveCurrent();
		}
	}
}

// ===========================================================================
// Neon Mile (endless synthwave driving)
// ===========================================================================

void ADCCArcadeNeon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCArcadeNeon, Seed);
}

ADCCArcadeArena::FSky ADCCArcadeNeon::GetSky() const
{
	FSky Sky;
	Sky.SunPitch = -6.0f; // a low sun on the horizon, the synthwave way
	Sky.SunIntensity = 2.5f;
	Sky.SunColour = FLinearColor(1.0f, 0.35f, 0.6f);
	Sky.SkyIntensity = 0.4f;
	Sky.FogColour = FLinearColor(0.5f, 0.1f, 0.5f);
	Sky.FogDensity = 0.012f; // thin enough to see the skyline and the sun
	return Sky;
}

void ADCCArcadeNeon::GetStartTransforms(TArray<FTransform>& Out) const
{
	for (int32 i = 0; i < 8; ++i)
	{
		Out.Add(FTransform(FRotator::ZeroRotator, GetActorLocation() + FVector(-600.0f - (i / 3) * 400.0f, ((i % 3) - 1) * LaneWidth, 140.0f)));
	}
}

void ADCCArcadeNeon::BuildLocal()
{
	// A striped retro sun at the end of the road. Horizontal bars of a disc,
	// yellow at the top to hot pink at the bottom, thinner toward the horizon.
	// ClientTick keeps it a fixed distance ahead of the leader.
	const int32 Bars = 9;
	const float Radius = 5200.0f;
	for (int32 i = 0; i < Bars; ++i)
	{
		const float T = (i + 0.5f) / Bars;                       // 0 top .. 1 bottom
		const float Y = Radius * (1.0f - 2.0f * T);              // height from the centre
		const float HalfWidth = FMath::Sqrt(FMath::Max(0.0f, Radius * Radius - Y * Y));
		const float Thickness = (2.0f * Radius / Bars) * (1.0f - 0.45f * T);
		const FLinearColor Colour = FMath::Lerp(FLinearColor(1.0f, 0.85f, 0.25f), FLinearColor(1.0f, 0.15f, 0.55f), T);
		const FVector Offset(0.0f, 0.0f, 2600.0f + Y);
		if (AActor* Bar = Block(GetActorLocation() + Offset, FVector(50.0f, HalfWidth * 2.0f, Thickness), Colour * 3.0f, 0.0f, false))
		{
			SunStripes.Add(Bar);
			SunOffsets.Add(Offset);
		}
	}
}

void ADCCArcadeNeon::BuildBoostPad(FChunk& Chunk, const FVector& At)
{
	// A glowing plate with three yellow chevrons pointing up the road.
	Block(At + FVector(0, 0, 3.0f), FVector(620.0f, 460.0f, 6.0f), FLinearColor(0.1f, 0.7f, 1.0f) * 1.5f, 0.0f, false);
	const FLinearColor Chevron(3.0f, 2.4f, 0.4f);
	const float Arm = 220.0f;
	const float Cos = FMath::Cos(FMath::DegreesToRadians(35.0f)), Sin = FMath::Sin(FMath::DegreesToRadians(35.0f));
	for (int32 k = -1; k <= 1; ++k)
	{
		const FVector Tip = At + FVector(k * 170.0f + 110.0f, 0.0f, 8.0f);
		Block(Tip + FVector(-Cos * Arm * 0.5f, Sin * Arm * 0.5f, 0.0f), FVector(Arm, 44.0f, 8.0f), Chevron, -35.0f, false);
		Block(Tip + FVector(-Cos * Arm * 0.5f, -Sin * Arm * 0.5f, 0.0f), FVector(Arm, 44.0f, 8.0f), Chevron, 35.0f, false);
	}
	const FVector Size(620.0f, 460.0f, 500.0f);
	Chunk.Pads.Add(FBox(At - FVector(Size.X, Size.Y, 0.0f) * 0.5f, At + FVector(Size.X * 0.5f, Size.Y * 0.5f, Size.Z)));
}

void ADCCArcadeNeon::BuildScenery(int32 Index, const FVector& O)
{
	// Scenery is cosmetic and never collides. Its own stream, so it never
	// changes where the traffic goes.
	FRandomStream Deco(Seed * 31 + Index * 977 + 5);
	const FLinearColor Magenta(1.0f, 0.2f, 0.9f), Cyan(0.15f, 0.9f, 1.0f);
	const FLinearColor Night(0.025f, 0.012f, 0.05f);
	const float L = ChunkLength;

	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		const FLinearColor Neon = Side < 0 ? Cyan : Magenta;

		// Dark ground with a glowing grid, out to the skyline.
		Block(O + FVector(L * 0.5f, Side * (RoadHalfWidth + 3500.0f), -40.0f), FVector(L + 2.0f, 7000.0f, 20.0f), Night, 0.0f, false);
		for (int32 k = 0; k < 5; ++k)
		{
			Block(O + FVector(L * 0.5f, Side * (RoadHalfWidth + 500.0f + k * 1300.0f), -28.0f), FVector(L + 2.0f, 24.0f, 4.0f), Neon * 1.6f, 0.0f, false);
		}
		for (int32 k = 0; k < 2; ++k)
		{
			Block(O + FVector(k * L * 0.5f, Side * (RoadHalfWidth + 3500.0f), -28.0f), FVector(24.0f, 7000.0f, 4.0f), Neon * 1.6f, 0.0f, false);
		}

		// Light posts along the edge, glowing caps.
		for (int32 k = 0; k < 2; ++k)
		{
			const FVector Post = O + FVector(k * L * 0.5f + 250.0f, Side * (RoadHalfWidth + 120.0f), 150.0f);
			Block(Post, FVector(36.0f, 36.0f, 300.0f), FLinearColor(0.08f, 0.06f, 0.12f), 0.0f, false);
			Block(Post + FVector(0, 0, 170.0f), FVector(70.0f, 70.0f, 40.0f), Neon * 3.0f, 0.0f, false);
		}

		// A palm: tall trunk, a star of fronds.
		{
			const FVector Base = O + FVector(Deco.FRandRange(200.0f, L - 200.0f), Side * (RoadHalfWidth + Deco.FRandRange(700.0f, 1400.0f)), 0.0f);
			const float Height = Deco.FRandRange(600.0f, 900.0f);
			if (AActor* Trunk = Block(Base + FVector(0, 0, Height * 0.5f), FVector(50.0f, 50.0f, Height), FLinearColor(0.12f, 0.05f, 0.15f), 0.0f, false))
			{
				Paint(Trunk, TEXT("/Game/Synthwave_city/Material/MI_tree_bark"));
			}
			const float Spin = Deco.FRandRange(0.0f, 60.0f);
			for (int32 f = 0; f < 3; ++f)
			{
				Block(Base + FVector(0, 0, Height + 10.0f), FVector(560.0f, 80.0f, 18.0f), Neon * 0.9f, Spin + f * 60.0f, false);
			}
		}

		// The skyline: dark towers with a neon rim on top.
		for (int32 k = 0; k < 3; ++k)
		{
			const FVector Size(Deco.FRandRange(600.0f, 1400.0f), Deco.FRandRange(600.0f, 1400.0f), Deco.FRandRange(1500.0f, 5500.0f));
			const FVector Base = O + FVector(Deco.FRandRange(0.0f, L), Side * Deco.FRandRange(5200.0f, 8000.0f), 0.0f);
			if (AActor* Tower = Block(Base + FVector(0, 0, Size.Z * 0.5f), Size, FLinearColor(0.05f, 0.025f, 0.09f), 0.0f, false))
			{
				Paint(Tower, (k % 2) ? TEXT("/Game/Synthwave_city/Material/MI_synthwave_wall")
					: TEXT("/Game/Synthwave_city/Material/MI_synthwave_wall1"));
			}
			Block(Base + FVector(0, 0, Size.Z + 20.0f), FVector(Size.X + 20.0f, Size.Y + 20.0f, 40.0f), (Deco.FRand() < 0.5f ? Cyan : Magenta) * 2.0f, 0.0f, false);
		}
	}

	// A neon arch over the road every 1 km, carrying the distance.
	if (Index % 5 == 0 && Index > 0)
	{
		const float H = 950.0f;
		Block(O + FVector(0, RoadHalfWidth + 220.0f, H * 0.5f), FVector(140.0f, 140.0f, H), FLinearColor(0.08f, 0.05f, 0.12f), 0.0f, false);
		Block(O + FVector(0, -RoadHalfWidth - 220.0f, H * 0.5f), FVector(140.0f, 140.0f, H), FLinearColor(0.08f, 0.05f, 0.12f), 0.0f, false);
		Block(O + FVector(0, 0, H), FVector(140.0f, RoadHalfWidth * 2.0f + 580.0f, 90.0f), Magenta * 3.0f, 0.0f, false);
		Block(O + FVector(0, 0, H - 80.0f), FVector(100.0f, RoadHalfWidth * 2.0f + 440.0f, 20.0f), Cyan * 3.0f, 0.0f, false);
		Sign(O + FVector(-80.0f, 0, H - 230.0f), 180.0f, FString::Printf(TEXT("%d M"), FMath::RoundToInt(Index * ChunkLength / 100.0f)), FColor(255, 120, 230), 120.0f);
	}
}

void ADCCArcadeNeon::BuildChunk(int32 Index)
{
	if (Chunks.Contains(Index) || Seed == 0)
	{
		return;
	}
	FChunk& Chunk = Chunks.Add(Index);
	BlockSink = &Chunk.Actors;

	const FVector O = GetActorLocation() + FVector(Index * ChunkLength, 0, 0);
	const FVector Mid = O + FVector(ChunkLength * 0.5f, 0, -15.0f);
	Block(Mid, FVector(ChunkLength + 2, RoadHalfWidth * 2, 30), FLinearColor(0.03f, 0.02f, 0.06f));
	// 4 m tiles so the synthwave floor does not smear across the whole stretch.
	static const TCHAR* RoadMat = TEXT("/Game/Synthwave_city/Material/MI_synthwave_floor");
	for (float X = 0.0f; X < ChunkLength; X += 400.0f)
	{
		for (float Y = -RoadHalfWidth + 200.0f; Y < RoadHalfWidth; Y += 400.0f)
		{
			if (AActor* Tile = Block(O + FVector(X + 200.0f, Y, 2.0f), FVector(396.0f, 396.0f, 4.0f), FLinearColor::White, 0.0f, false))
			{
				Paint(Tile, RoadMat);
			}
		}
	}
	Block(Mid + FVector(0, RoadHalfWidth - 20, 25), FVector(ChunkLength + 2, 40, 20), FLinearColor(1.0f, 0.2f, 0.9f) * 2.0f);
	Block(Mid + FVector(0, -RoadHalfWidth + 20, 25), FVector(ChunkLength + 2, 40, 20), FLinearColor(0.1f, 0.9f, 1.0f) * 2.0f);
	for (int32 Dash = 0; Dash < 4; ++Dash)
	{
		const float X = O.X + Dash * 500.0f + 120.0f;
		Block(FVector(X, O.Y - LaneWidth * 0.5f, O.Z + 2.0f), FVector(240, 16, 4), FLinearColor(0.8f, 0.8f, 1.0f), 0.0f, false);
		Block(FVector(X, O.Y + LaneWidth * 0.5f, O.Z + 2.0f), FVector(240, 16, 4), FLinearColor(0.8f, 0.8f, 1.0f), 0.0f, false);
	}
	Light(O + FVector(0, (Index % 2) ? 1200.0f : -1200.0f, 300), (Index % 2) ? FLinearColor(1.0f, 0.2f, 0.8f) : FLinearColor(0.2f, 0.8f, 1.0f), 9000.0f, 2600.0f);

	BuildScenery(Index, O);

	// Boost pads: about two in five stretches, in a random lane. Same seed,
	// same pads on every machine. Traffic is no longer part of the road: it
	// is moving cars the server spawns (UpdateTraffic).
	if (Index >= 2)
	{
		FRandomStream Pads(Seed * 104729 + Index);
		if (Pads.FRand() < 0.4f)
		{
			const int32 Lane = Pads.RandRange(-1, 1);
			BuildBoostPad(Chunk, O + FVector(Pads.FRandRange(400.0f, ChunkLength - 400.0f), Lane * LaneWidth, 0.0f));
		}
	}
	BlockSink = nullptr;
}

void ADCCArcadeNeon::ClientTick(float DeltaSeconds)
{
	// Stream the road around every car, on every machine.
	if (Seed == 0)
	{
		return;
	}
	float MinX = 0.0f, MaxX = 0.0f;
	for (TActorIterator<ADCCRover> It(GetWorld()); It; ++It)
	{
		const float X = It->GetActorLocation().X - GetActorLocation().X;
		MinX = FMath::Min(MinX, X);
		MaxX = FMath::Max(MaxX, X);
	}
	CheckBoostPads();

	// The sun stays out at the end of the road.
	for (int32 i = 0; i < SunStripes.Num(); ++i)
	{
		if (AActor* Bar = SunStripes[i].Get())
		{
			Bar->SetActorLocation(GetActorLocation() + FVector(MaxX + 26000.0f, 0.0f, 0.0f) + SunOffsets[i]);
		}
	}

	const int32 Low = FMath::Max(-1, FMath::FloorToInt(MinX / ChunkLength) - 1);
	const int32 High = FMath::FloorToInt(MaxX / ChunkLength) + 10;
	for (int32 i = Low; i <= High; ++i)
	{
		BuildChunk(i);
	}
	TArray<int32> Old;
	for (const TPair<int32, FChunk>& Pair : Chunks)
	{
		if (Pair.Key < Low - 1 || Pair.Key > High + 2)
		{
			Old.Add(Pair.Key);
		}
	}
	for (const int32 Index : Old)
	{
		DestroyLocal(Chunks[Index].Actors);
		Chunks.Remove(Index);
	}
}

void ADCCArcadeNeon::ServerBegin()
{
	Seed = FMath::RandRange(1, 1 << 20);
	StartedAt = ServerTime();
}

void ADCCArcadeNeon::SeatPlayers()
{
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	for (APlayerController* PC : Players)
	{
		ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(PC->GetPawn());
		if (!Crawler || Seated.Contains(PC))
		{
			continue;
		}
		const int32 Slot = Seated.Num();
		const FTransform At(FRotator::ZeroRotator, GetActorLocation() + FVector(200.0f - (Slot / 3) * 600.0f, ((Slot % 3) - 1) * LaneWidth, 140.0f));
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (ADCCRover* Car = GetWorld()->SpawnActor<ADCCRover>(ADCCRover::StaticClass(), At, Params))
		{
			Crawler->SetActorLocation(At.GetLocation() + FVector(-700.0f, 280.0f, 40.0f));
			Seated.Add(PC);
		}
	}
}

void ADCCArcadeNeon::Crash(ADCCRover* Car, const TCHAR* Why)
{
	const double Now = ServerTime();
	if (const double* Until = CrashCooldown.Find(Car))
	{
		if (Now < *Until)
		{
			return;
		}
	}
	CrashCooldown.Add(Car, Now + 2.0);

	const float Metres = FMath::Max(0.0f, (Car->GetActorLocation().X - GetActorLocation().X) / 100.0f);
	if (APlayerState* PlayerState = Car->GetPlayerState())
	{
		DCCProfile::RecordBest(PlayerState, TEXT("Neon"), TEXT("BestDistance"), FMath::RoundToFloat(Metres));
		DCCProfile::Add(PlayerState, TEXT("Neon"), TEXT("Runs"), 1.0f);
		if (Metres >= 500.0f)
		{
			DCCArcade::CompleteSeriesQuest(PlayerState, TEXT("Neon"), DCCArcade::SeriesQuestXp());
		}
		// A ticket for every 25 m of the run, paid at the crash.
		UDCCWalletComponent::AwardTickets(PlayerState, FMath::FloorToInt(Metres / 25.0f), FString::Printf(TEXT("%d m on Neon Mile"), FMath::RoundToInt(Metres)));
	}

	// Back to the start line for another go.
	if (UFloatingPawnMovement* Movement = Car->FindComponentByClass<UFloatingPawnMovement>())
	{
		Movement->StopMovementImmediately();
	}
	Car->TeleportTo(GetActorLocation() + FVector(200.0f, 0.0f, 140.0f), FRotator::ZeroRotator, false, true);
	UE_LOG(LogTemp, Log, TEXT("[DCC Neon] %s %s at %.0f m"), *PlayerName(Car->GetPlayerState()), Why, Metres);
}

void ADCCArcadeNeon::ServerTick(float DeltaSeconds)
{
	SeatPlayers();

	// Crashes: hit traffic, or leave the road.
	for (TActorIterator<ADCCRover> It(GetWorld()); It; ++It)
	{
		ADCCRover* Car = *It;
		if (!Car->GetPlayerState())
		{
			continue;
		}
		const FVector At = Car->GetActorLocation();
		const FVector Local = At - GetActorLocation();
		if (FMath::Abs(Local.Y) > RoadHalfWidth + 150.0f || Local.Z < -400.0f)
		{
			Crash(Car, TEXT("left the road"));
			continue;
		}
		for (const TWeakObjectPtr<ADCCNeonTrafficCar>& Weak : Traffic)
		{
			const ADCCNeonTrafficCar* Other = Weak.Get();
			// A forgiving margin: the rover is loose, a scrape is not a crash.
			if (Other && Other->GetCrashBox().ExpandBy(FVector(130, 100, 100)).IsInside(At))
			{
				Crash(Car, TEXT("hit traffic"));
				break;
			}
		}
	}

	TrafficTimer -= DeltaSeconds;
	if (TrafficTimer <= 0.0f)
	{
		TrafficTimer = 0.2f;
		UpdateTraffic();
	}

	RefreshTimer -= DeltaSeconds;
	if (RefreshTimer > 0.0f)
	{
		return;
	}
	RefreshTimer = 0.25f;

	TArray<FString> Now;
	for (TActorIterator<ADCCRover> It(GetWorld()); It; ++It)
	{
		if (APlayerState* PlayerState = It->GetPlayerState())
		{
			const float Metres = FMath::Max(0.0f, (It->GetActorLocation().X - GetActorLocation().X) / 100.0f);
			Now.Add(FString::Printf(TEXT("%s %s m"), *PlayerName(PlayerState),
				*FText::AsNumber(FMath::RoundToInt(Metres)).ToString()));
			if (Metres >= 500.0f)
			{
				DCCArcade::CompleteSeriesQuest(PlayerState, TEXT("Neon"), DCCArcade::SeriesQuestXp());
			}
		}
	}
	const float Elapsed = static_cast<float>(ServerTime() - StartedAt);
	Title = TEXT("NEON MILE  -  how far can you get?");
	Accent = FLinearColor(1.0f, 0.3f, 0.9f);
	StatusLines.Reset();
	StatusLines.Add(FString::Printf(TEXT("%s     %d s left"), *FString::Join(Now, TEXT("     ")), FMath::Max(0, FMath::CeilToInt(TimeLimit - Elapsed))));

	if (Elapsed >= TimeLimit)
	{
		// Count everyone's current run too, so a good run is not lost to the clock.
		for (TActorIterator<ADCCRover> It(GetWorld()); It; ++It)
		{
			if (APlayerState* PlayerState = It->GetPlayerState())
			{
				const float Metres = FMath::Max(0.0f, (It->GetActorLocation().X - GetActorLocation().X) / 100.0f);
				DCCProfile::RecordBest(PlayerState, TEXT("Neon"), TEXT("BestDistance"), FMath::RoundToFloat(Metres));
				if (Metres >= 500.0f)
				{
					DCCArcade::CompleteSeriesQuest(PlayerState, TEXT("Neon"), DCCArcade::SeriesQuestXp());
				}
				if (!bPaid)
				{
					UDCCWalletComponent::AwardTickets(PlayerState, FMath::FloorToInt(Metres / 25.0f), FString::Printf(TEXT("%d m on Neon Mile"), FMath::RoundToInt(Metres)));
					UDCCWalletComponent::AwardScrap(PlayerState, FMath::FloorToInt(Metres / 120.0f), TEXT("Neon Mile distance"));
				}
			}
		}
		bPaid = true;
		ReturnToLobbyIn(12.0f);
	}
}

void ADCCArcadeNeon::CheckBoostPads()
{
	// On the driver's own machine (the rover moves there, so the shove is felt
	// at once) and on the server (which owns the result). Both call GrantBoost.
	const double Now = ServerTime();
	for (TActorIterator<ADCCRover> It(GetWorld()); It; ++It)
	{
		ADCCRover* Car = *It;
		if (!Car->GetPlayerState() || !(Car->IsLocallyControlled() || HasAuthority()))
		{
			continue;
		}
		if (const double* Until = PadCooldown.Find(Car))
		{
			if (Now < *Until)
			{
				continue;
			}
		}
		const FVector At = Car->GetActorLocation();
		const int32 Index = FMath::FloorToInt((At.X - GetActorLocation().X) / ChunkLength);
		const FChunk* Chunk = Chunks.Find(Index);
		if (!Chunk)
		{
			continue;
		}
		for (const FBox& Pad : Chunk->Pads)
		{
			if (Pad.IsInsideXY(At) && At.Z < Pad.Max.Z)
			{
				Car->GrantBoost();
				PadCooldown.Add(Car, Now + 1.0);
				break;
			}
		}
	}
}

bool ADCCArcadeNeon::HasTrafficIn(int32 ChunkIndex) const
{
	const float Low = GetActorLocation().X + ChunkIndex * ChunkLength - 500.0f;
	const float High = GetActorLocation().X + (ChunkIndex + 1) * ChunkLength + 500.0f;
	for (const TWeakObjectPtr<ADCCNeonTrafficCar>& Weak : Traffic)
	{
		if (const ADCCNeonTrafficCar* Car = Weak.Get())
		{
			const float X = Car->GetActorLocation().X;
			if (X >= Low && X <= High)
			{
				return true;
			}
		}
	}
	return false;
}

void ADCCArcadeNeon::SeedTraffic(int32 ChunkIndex)
{
	// Spaced for loose handling (2026-11-13): at most one car per 1000-unit
	// slot, so about 750+ units between cars, and never all three lanes shut.
	// Busier the further up the road; from 1.2 km a slot can hold two cars side
	// by side with one lane open. Every car drives at the same speed, so the
	// gaps it was spawned with are the gaps it keeps.
	LastSeeded.Add(ChunkIndex, ServerTime());
	const FVector O = GetActorLocation() + FVector(ChunkIndex * ChunkLength, 0, 0);
	const float Fill = FMath::Clamp(0.3f + ChunkIndex * 0.02f, 0.3f, 0.75f);
	const double Now = ADCCNeonTrafficCar::ClockOf(GetWorld());

	auto Spawn = [this, Now](const FVector& At)
	{
		const FTransform Where(FRotator::ZeroRotator, At);
		ADCCNeonTrafficCar* Car = GetWorld()->SpawnActorDeferred<ADCCNeonTrafficCar>(ADCCNeonTrafficCar::StaticClass(), Where,
			nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Car)
		{
			Car->Init(At, Now, TrafficSpeed, FMath::FRand() < 0.5f);
			Car->FinishSpawning(Where);
			Traffic.Add(Car);
		}
	};

	for (int32 SlotIndex = 0; SlotIndex < 2; ++SlotIndex)
	{
		if (FMath::FRand() > Fill)
		{
			continue;
		}
		const float X = SlotIndex * 1000.0f + 500.0f + FMath::FRandRange(-120.0f, 120.0f);
		const int32 Lane = FMath::RandRange(-1, 1);
		Spawn(O + FVector(X, Lane * LaneWidth, 110.0f));
		if (ChunkIndex >= 6 && FMath::FRand() < 0.3f)
		{
			const int32 Other = Lane == 0 ? (FMath::FRand() < 0.5f ? -1 : 1) : 0;
			Spawn(O + FVector(X, Other * LaneWidth, 110.0f));
		}
	}
}

void ADCCArcadeNeon::UpdateTraffic()
{
	float MinX = TNumericLimits<float>::Max(), MaxX = -TNumericLimits<float>::Max();
	TArray<int32> Ahead;
	for (TActorIterator<ADCCRover> It(GetWorld()); It; ++It)
	{
		if (!It->GetPlayerState())
		{
			continue;
		}
		const float X = It->GetActorLocation().X - GetActorLocation().X;
		MinX = FMath::Min(MinX, X);
		MaxX = FMath::Max(MaxX, X);
		Ahead.AddUnique(FMath::FloorToInt(X / ChunkLength));
	}
	if (Ahead.IsEmpty())
	{
		return;
	}

	// Gone: fallen well behind everyone, or wandered far ahead of everyone.
	for (int32 i = Traffic.Num() - 1; i >= 0; --i)
	{
		ADCCNeonTrafficCar* Car = Traffic[i].Get();
		const float X = Car ? Car->GetActorLocation().X - GetActorLocation().X : 0.0f;
		if (!Car || X < MinX - 3.0f * ChunkLength || X > MaxX + 16.0f * ChunkLength)
		{
			if (Car)
			{
				Car->Destroy();
			}
			Traffic.RemoveAtSwap(i);
		}
	}

	// New: fill empty stretches out ahead of each car, far enough out (140 m+)
	// that they appear in the haze, not in your face. Never in the first 60 m.
	const double Now = ServerTime();
	for (const int32 Chunk : Ahead)
	{
		for (int32 Index = FMath::Max(3, Chunk + 7); Index <= Chunk + 11; ++Index)
		{
			const double* Last = LastSeeded.Find(Index);
			const bool bRecentlySeeded = Last && (Now - *Last) * TrafficSpeed < ChunkLength + 1000.0f;
			if (!bRecentlySeeded && !HasTrafficIn(Index))
			{
				SeedTraffic(Index);
			}
		}
	}
}

void ADCCArcadeClimb::OnTagged(ADCCCharacterBase* Painter, const FVector& At)
{
	const APlayerState* State = Painter ? Painter->GetPlayerState() : nullptr;
	// The top tenth of the climb: 144 m and up, where only the people who earned it stand.
	if (!State || At.Z - GetActorLocation().Z < TopZ * 0.9f || SummitTaggers.Contains(State->GetPlayerName()))
	{
		return;
	}
	SummitTaggers.Add(State->GetPlayerName());
	DCCBounties::Flag(State, TEXT("SummitTag")); // the bounty, even for someone who already has the achievement
	// Once ever, not once a round (Zoe, 2026-11-16): a crawler who already has Proof of Summit gets nothing new, and the
	// mountain does not announce it again.
	if (Painter->Achievements && Painter->Achievements->IsUnlocked(TEXT("ProofOfSummit")))
	{
		return;
	}
	UDCCAchievementComponent::RecordFor(Painter, EDCCAchievementStat::TaggedTheSummit);
	ADCCGameState::Log(this, EDCCLogCategory::Announcement,
		FText::FromString(FString::Printf(TEXT("%s put their tag on the top of Fourteener. Proof."), *State->GetPlayerName())));
}


bool ADCCArcadeClimb::CanContinueLater() const
{
	return DCCMountainRun(GetWorld()) && !IsErupting() && !bPaidOut;
}

double ADCCArcadeClimb::ContinueElapsed() const
{
	return FMath::Max(0.0, ServerTime() - StartedAt);
}

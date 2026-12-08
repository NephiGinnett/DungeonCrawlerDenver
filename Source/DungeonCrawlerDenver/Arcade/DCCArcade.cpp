#include "Arcade/DCCArcade.h"
#include "Session/DCCContinue.h"

#include "Session/DCCSaveSystem.h"
#include "Session/DCCSession.h"
#include "Session/DCCProfile.h"
#include "Arcade/DCCArcadeGameModes.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "Items/DCCInventoryComponent.h"
#include "Onboarding/DCCOnboardingComponent.h"
#include "Stats/DCCStatsComponent.h"
#include "Vehicles/DCCRover.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"

namespace DCCArcade
{
	const TArray<FGame>& Games()
	{
		static const TArray<FGame> List = {
			{ TEXT("Crawler"), TEXT("Dungeon Crawler Denver"),
				TEXT("Roguelike runs through the gates. Shop in Concourse Zero, then go down as far as you dare."),
				TEXT("/Game/ThirdPerson/Lvl_ThirdPerson?Hub=1"),
				TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode.BP_ThirdPersonGameMode_C"),
				TEXT("BestDepth"), true, TEXT("deepest floor"), TEXT("floor"), FLinearColor(1.0f, 0.75f, 0.3f) },
			{ TEXT("Haunt"), TEXT("Dead Air"),
				TEXT("Film the ghosts of the Lucky Tuesday, a silver mine deep inside Mount Fourteener, for a paranormal stream. Best footage gets the views. Be in the cage when it goes up."),
				TEXT("/Engine/Maps/Entry"), TEXT("/Script/DungeonCrawlerDenver.DCCHauntGameMode"),
				TEXT("BestViews"), true, TEXT("most views"), TEXT("views"), FLinearColor(0.45f, 1.0f, 0.55f) },
			{ TEXT("Climb"), TEXT("Fourteener"),
				TEXT("Co-op climbing. Click the rock to climb it, rest on ledges, reach the summit."),
				TEXT("/Engine/Maps/Entry"), TEXT("/Script/DungeonCrawlerDenver.DCCClimbGameMode"),
				TEXT("BestHeight"), true, TEXT("highest"), TEXT("ft"), FLinearColor(0.55f, 0.85f, 1.0f) },
			{ TEXT("Kart"), TEXT("Repo Rally"),
				TEXT("A shift in the city. Drive a wrecker, aim the hook, and tow marked cars back to the yard. Quick and clean pays. Don't hook the wrong car."),
				TEXT("/Engine/Maps/Entry"), TEXT("/Script/DungeonCrawlerDenver.DCCKartGameMode"),
				TEXT("BestScore"), true, TEXT("best shift"), TEXT("pts"), FLinearColor(0.85f, 0.5f, 0.25f) },
			{ TEXT("RallyPractice"), TEXT("Rally Practice"),
				TEXT("Repo Rally with no clock and no pay. Learn the hook and the trick ring. Leave from the Tab menu."),
				TEXT("/Engine/Maps/Entry"), TEXT("/Script/DungeonCrawlerDenver.DCCKartPracticeGameMode"),
				TEXT("PracticeStyle"), true, TEXT("best style"), TEXT("style"), FLinearColor(0.55f, 0.4f, 0.2f) },
			{ TEXT("Neon"), TEXT("Neon Mile"),
				TEXT("Endless synthwave highway. Go as far as you can without hitting anything."),
				TEXT("/Engine/Maps/Entry"), TEXT("/Script/DungeonCrawlerDenver.DCCNeonGameMode"),
				TEXT("BestDistance"), true, TEXT("furthest"), TEXT("m"), FLinearColor(1.0f, 0.3f, 0.9f) },
			{ TEXT("Audit"), TEXT("Stress Test"),
				TEXT("Forty seconds on the construct. Fists, weapons and spells all count. The sponsor is taking notes."),
				TEXT("/Engine/Maps/Entry"), TEXT("/Script/DungeonCrawlerDenver.DCCAuditGameMode"),
				TEXT("BestDamage"), true, TEXT("hardest showing"), TEXT("dmg"), FLinearColor(1.0f, 0.55f, 0.15f) },
			{ TEXT("Gate"), TEXT("Gate Run"),
				TEXT("A gate opens over Denver. Walk in, clear 3 to 10 rooms of fights, trials and vaults, and drop the Gatekeeper before it collapses."),
				TEXT("/Engine/Maps/Entry"), TEXT("/Script/DungeonCrawlerDenver.DCCGateGameMode"),
				TEXT("BestScore"), true, TEXT("best run"), TEXT("pts"), FLinearColor(0.6f, 0.4f, 1.0f) },
			{ TEXT("Siege"), TEXT("Dungeon Crawler Tower Defense"),
				TEXT("You are the towers. Hold the wall. Step into the road and they have to fight you."),
				TEXT("/Engine/Maps/Entry"), TEXT("/Script/DungeonCrawlerDenver.DCCSiegeGameMode"),
				TEXT("BestWave"), true, TEXT("best wave"), TEXT("wave"), FLinearColor(0.95f, 0.45f, 0.2f) },
			{ TEXT("Ring"), TEXT("The Champions' Ring"),
				TEXT("Clear the ladder, or step onto the east pad for a tournament. Only the two in the ring can hit each other."),
				TEXT("/Engine/Maps/Entry"), TEXT("/Script/DungeonCrawlerDenver.DCCRingGameMode"),
				TEXT("BestStage"), true, TEXT("best stage"), TEXT("stage"), FLinearColor(0.85f, 0.70f, 0.25f) },
		};
		return List;
	}

	const FGame* Find(FName Id)
	{
		return Games().FindByPredicate([Id](const FGame& Game) { return Game.Id == Id; });
	}

	FString FormatRecord(const FGame& Game, float Value)
	{
		if (FCString::Strcmp(Game.Unit, TEXT("s")) == 0)
		{
			const int32 Minutes = FMath::FloorToInt(Value / 60.0f);
			return FString::Printf(TEXT("%d:%04.1f"), Minutes, Value - Minutes * 60.0f);
		}
		if (FCString::Strcmp(Game.Unit, TEXT("floor")) == 0)
		{
			return FString::Printf(TEXT("floor %d"), FMath::RoundToInt(Value));
		}
		return FString::Printf(TEXT("%s %s"), *FText::AsNumber(FMath::RoundToInt(Value)).ToString(), Game.Unit);
	}

	static bool IsZoe(const APlayerState* Player)
	{
		return Player && Player->GetPlayerName().Equals(TEXT("Zoe"), ESearchCase::IgnoreCase);
	}

	bool IsSeriesOpen(const APlayerState* Player, FName GameId)
	{
		if (GameId == TEXT("Crawler") || GameId == TEXT("Neon") || GameId == TEXT("Climb") || GameId == TEXT("RallyPractice")
			|| GameId == TEXT("Siege") || GameId == TEXT("Ring") || GameId.IsNone())
		{
			return true;
		}
		if (IsZoe(Player))
		{
			return true;
		}
		const FString Key = DCCProfile::KeyFor(Player);
		const bool bSummit = DCCProfile::GetForKey(Key, TEXT("Climb"), TEXT("Summits")) >= 1.0f;
		if (GameId == TEXT("Haunt") || GameId == TEXT("Audit"))
		{
			return bSummit;
		}
		const bool bFilmed = bSummit && DCCProfile::GetForKey(Key, TEXT("Haunt"), TEXT("BestViews")) > 0.0f;
		const bool bHit = bFilmed && DCCProfile::GetForKey(Key, TEXT("Audit"), TEXT("BestDamage")) > 0.0f;
		if (GameId == TEXT("Gate") || GameId == TEXT("Kart"))
		{
			return bHit;
		}
		return true;
	}

	FString SeriesLockLine(const APlayerState* Player, FName GameId)
	{
		if (IsSeriesOpen(Player, GameId))
		{
			return FString();
		}
		const FString Key = DCCProfile::KeyFor(Player);
		const bool bSummit = DCCProfile::GetForKey(Key, TEXT("Climb"), TEXT("Summits")) >= 1.0f;
		if (!bSummit || GameId == TEXT("Haunt") || GameId == TEXT("Audit"))
		{
			return TEXT("Locked. Reach the Fourteener summit to open this.");
		}
		const bool bFilmed = DCCProfile::GetForKey(Key, TEXT("Haunt"), TEXT("BestViews")) > 0.0f;
		const bool bHit = DCCProfile::GetForKey(Key, TEXT("Audit"), TEXT("BestDamage")) > 0.0f;
		if (!bFilmed && !bHit)
		{
			return TEXT("Locked. Finish Dead Air and Stress Test to open this.");
		}
		if (!bFilmed)
		{
			return TEXT("Locked. Film Dead Air and bring the tape up.");
		}
		return TEXT("Locked. Land your hits in Stress Test.");
	}

	FString SeriesQuestLine(FName GameId)
	{
		if (GameId == TEXT("Climb")) { return TEXT("Reach the summit. Prize: a fire axe that is actually on fire."); }
		if (GameId == TEXT("Haunt")) { return TEXT("Film the dark and bring the tape up. Prize: a nail gun."); }
		if (GameId == TEXT("Audit")) { return TEXT("Land your hits before the clock runs out. Prize: the complaint folder."); }
		if (GameId == TEXT("Gate")) { return TEXT("Clear the rooms and drop the Gatekeeper. Prize: a ceremonial sword."); }
		if (GameId == TEXT("Kart")) { return TEXT("Tow 10 cars to the yard. Prize: a loss-prevention sidearm."); }
		if (GameId == TEXT("Neon")) { return TEXT("Drive 500 metres. Prize: a bar gun."); }
		if (GameId == TEXT("Crawler")) { return TEXT("Clear a floor. Prize: a chef's knife."); }
		if (GameId == TEXT("Siege")) { return TEXT("Hold the wall through wave 5. Prize: a shield."); }
		if (GameId == TEXT("Ring")) { return TEXT("Climb the ladder. The House pays a mallet."); }
		return FString();
	}

	namespace
	{
		float Stat(const APlayerState* Player, const TCHAR* Game, const TCHAR* Name)
		{
			return Player ? DCCProfile::Get(Player, FName(Game), FName(Name)) : 0.0f;
		}

		void Step(TArray<FBoardStep>& Out, const TCHAR* Line, const TCHAR* Now, const TCHAR* Then)
		{
			FBoardStep& Added = Out.AddDefaulted_GetRef();
			Added.Line = Line;
			Added.Now = Now;
			Added.Then = Then ? Then : TEXT("");
		}

		// The current step, or false when that line is finished.
		bool Ascent(const APlayerState* Player, TArray<FBoardStep>& Out)
		{
			if (Stat(Player, TEXT("Climb"), TEXT("Summits")) >= 1.0f)
			{
				return false;
			}
			const float Height = Stat(Player, TEXT("Climb"), TEXT("BestHeight"));
			if (Height < 9100.0f)
			{
				Step(Out, TEXT("THE ASCENT"), TEXT("Walk out of Fort Tiner and start up the trail."), TEXT("High Camp, then the summit."));
			}
			else if (Height < 11500.0f)
			{
				Step(Out, TEXT("THE ASCENT"), TEXT("Reach High Camp. The board reads about 11,560."), TEXT("Then stand on the summit."));
			}
			else
			{
				Step(Out, TEXT("THE ASCENT"), TEXT("Stand on the summit."), TEXT("The mine opens after that."));
			}
			return true;
		}

		bool Tape(const APlayerState* Player, TArray<FBoardStep>& Out)
		{
			if (Stat(Player, TEXT("Haunt"), TEXT("BestViews")) > 0.0f)
			{
				return false;
			}
			if (Stat(Player, TEXT("Haunt"), TEXT("Plays")) < 1.0f)
			{
				Step(Out, TEXT("THE TAPE"), TEXT("Clock in at the Lucky Tuesday and take a shift."), TEXT("Bring the footage back to the cage."));
			}
			else
			{
				Step(Out, TEXT("THE TAPE"), TEXT("Get back to the cage alive. A wipe uploads nothing."), nullptr);
			}
			return true;
		}

		bool Audit(const APlayerState* Player, TArray<FBoardStep>& Out)
		{
			if (Stat(Player, TEXT("Audit"), TEXT("BestDamage")) > 0.0f)
			{
				return false;
			}
			if (Stat(Player, TEXT("Audit"), TEXT("Runs")) < 1.0f)
			{
				Step(Out, TEXT("THE AUDIT"), TEXT("Step onto The Quarterly in Stress Test."), TEXT("Land a hit. Fists count."));
			}
			else
			{
				Step(Out, TEXT("THE AUDIT"), TEXT("Land a hit before the clock runs out."), nullptr);
			}
			return true;
		}

		bool Gate(const APlayerState* Player, TArray<FBoardStep>& Out)
		{
			if (Stat(Player, TEXT("Quest"), TEXT("Gate")) >= 1.0f || Stat(Player, TEXT("Gate"), TEXT("Clears")) >= 1.0f)
			{
				return false;
			}
			if (Stat(Player, TEXT("Gate"), TEXT("Runs")) < 1.0f)
			{
				Step(Out, TEXT("THE GATE"), TEXT("Walk a gate and clear the rooms you can."), TEXT("Then drop the Gatekeeper."));
			}
			else
			{
				Step(Out, TEXT("THE GATE"), TEXT("Drop the Gatekeeper and take the way home."), nullptr);
			}
			return true;
		}

		bool Yard(const APlayerState* Player, TArray<FBoardStep>& Out)
		{
			if (Stat(Player, TEXT("Quest"), TEXT("Kart")) >= 1.0f)
			{
				return false;
			}
			if (Stat(Player, TEXT("Kart"), TEXT("Nabs")) < 1.0f)
			{
				Step(Out, TEXT("THE YARD"), TEXT("Hook one marked car and drop it in the yard."), TEXT("Then ten cars in one shift."));
			}
			else
			{
				Step(Out, TEXT("THE YARD"), TEXT("Tow 10 cars in one shift."), nullptr);
			}
			return true;
		}

		bool Strip(const APlayerState* Player, TArray<FBoardStep>& Out)
		{
			if (Stat(Player, TEXT("Quest"), TEXT("Neon")) >= 1.0f)
			{
				return false;
			}
			if (Stat(Player, TEXT("Neon"), TEXT("Runs")) < 1.0f && Stat(Player, TEXT("Neon"), TEXT("BestDistance")) < 50.0f)
			{
				Step(Out, TEXT("THE STRIP"), TEXT("Take the Neon Mile. Just drive."), TEXT("Then hold it for 500 metres."));
			}
			else
			{
				Step(Out, TEXT("THE STRIP"), TEXT("Hold the lane for 500 metres."), nullptr);
			}
			return true;
		}

		bool Run(const APlayerState* Player, TArray<FBoardStep>& Out)
		{
			if (Stat(Player, TEXT("Quest"), TEXT("Crawler")) >= 1.0f)
			{
				return false;
			}
			if (Stat(Player, TEXT("Crawler"), TEXT("Runs")) < 1.0f)
			{
				Step(Out, TEXT("THE RUN"), TEXT("Take Departures and go down one floor."), TEXT("Then clear a floor."));
			}
			else
			{
				Step(Out, TEXT("THE RUN"), TEXT("Clear a floor and take the stairs."), nullptr);
			}
			return true;
		}
	}

	void BoardSteps(const APlayerState* Player, FName GameId, TArray<FBoardStep>& Out)
	{
		Out.Reset();
		const bool bSummit = Stat(Player, TEXT("Climb"), TEXT("Summits")) >= 1.0f;
		const bool bFilmed = Stat(Player, TEXT("Haunt"), TEXT("BestViews")) > 0.0f;
		const bool bHit = Stat(Player, TEXT("Audit"), TEXT("BestDamage")) > 0.0f;

		if (GameId == TEXT("Climb"))
		{
			if (!Ascent(Player, Out) && (!bFilmed || !bHit))
			{
				Step(Out, TEXT("THE ASCENT"), TEXT("Summit logged."), bFilmed ? TEXT("Stress Test is the other door.") : TEXT("Dead Air is open. Take a shift."));
			}
			return;
		}
		if (GameId == TEXT("Haunt"))
		{
			if (!Tape(Player, Out) && !bHit)
			{
				Step(Out, TEXT("THE TAPE"), TEXT("The tape is up."), TEXT("Stress Test opens the gates and the yard."));
			}
			return;
		}
		if (GameId == TEXT("Audit"))
		{
			if (!Audit(Player, Out) && !bFilmed)
			{
				Step(Out, TEXT("THE AUDIT"), TEXT("They have your number."), TEXT("The tape still has to come up."));
			}
			return;
		}
		if (GameId == TEXT("Gate")) { Gate(Player, Out); return; }
		if (GameId == TEXT("Kart")) { Yard(Player, Out); return; }
		if (GameId == TEXT("Neon")) { Strip(Player, Out); return; }
		if (GameId == TEXT("Crawler")) { Run(Player, Out); return; }
		if (GameId == TEXT("Siege"))
		{
			if (Stat(Player, TEXT("Quest"), TEXT("Siege")) < 1.0f)
			{
				Step(Out, TEXT("THE WALL"), TEXT("Hold the wall through wave 5."), TEXT("Prize: a load-bearing shield."));
			}
			return;
		}
		if (GameId == TEXT("Ring"))
		{
			const float Best = Stat(Player, TEXT("Ring"), TEXT("BestStage"));
			if (Best < 50.0f)
			{
				Step(Out, TEXT("THE RING"),
					Best < 1.0f ? TEXT("Clear the first stage.") : TEXT("Keep climbing."),
					nullptr);
			}
			return;
		}

		// The Den, the front door, anywhere that is not already inside a game.
		if (Ascent(Player, Out))
		{
			// A short one beside the mountain, so the first session has more than one door.
			if (Stat(Player, TEXT("Neon"), TEXT("Runs")) < 1.0f && Stat(Player, TEXT("Neon"), TEXT("BestDistance")) < 50.0f)
			{
				Step(Out, TEXT("THE STRIP"), TEXT("Take the Neon Mile. Just drive."), nullptr);
			}
			if (Stat(Player, TEXT("Crawler"), TEXT("Runs")) < 1.0f)
			{
				Step(Out, TEXT("THE RUN"), TEXT("Take Departures and go down one floor."), nullptr);
			}
			return;
		}
		const bool bTape = Tape(Player, Out);
		const bool bAudit = Audit(Player, Out);
		if (bTape || bAudit)
		{
			return;
		}
		Gate(Player, Out);
		Yard(Player, Out);
	}

	const TCHAR* ClearPrizeLine(FName GameId)
	{
		if (GameId == TEXT("Climb")) { return TEXT("Prize: a fire axe, actually on fire."); }
		if (GameId == TEXT("Haunt")) { return TEXT("Prize: a nail gun."); }
		if (GameId == TEXT("Audit")) { return TEXT("Prize: the complaint folder."); }
		if (GameId == TEXT("Gate")) { return TEXT("Prize: a ceremonial sword."); }
		if (GameId == TEXT("Kart")) { return TEXT("Prize: a loss-prevention sidearm."); }
		if (GameId == TEXT("Neon")) { return TEXT("Prize: a bar gun."); }
		if (GameId == TEXT("Crawler")) { return TEXT("Prize: a chef's knife."); }
		if (GameId == TEXT("Siege")) { return TEXT("Prize: a shield."); }
		if (GameId == TEXT("Ring")) { return TEXT("The House pays a mallet."); }
		return nullptr;
	}

	int32 SeriesQuestXp()
	{
		// 250 since the level cap went to 20 (2026-11-22): at 100 a first clear was a fifteenth of a level.
		return 250;
	}

	bool CompleteSeriesQuest(APlayerState* Player, FName GameId, int32 Xp)
	{
		if (!Player || GameId.IsNone() || Xp <= 0)
		{
			return false;
		}
		const FString Key = DCCProfile::KeyFor(Player);
		if (Key.IsEmpty() || DCCProfile::GetForKey(Key, TEXT("Quest"), GameId) >= 1.0f)
		{
			return false;
		}
		DCCProfile::SetForKey(Key, TEXT("Quest"), GameId, 1.0f);
		// Driving possesses the rover, so the crawler is the car's Driver, not the pawn.
		ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(Player->GetPawn());
		if (!Crawler)
		{
			if (const ADCCRover* Rover = Cast<ADCCRover>(Player->GetPawn()))
			{
				Crawler = Rover->Driver;
			}
		}
		if (Crawler && Crawler->Stats)
		{
			Crawler->Stats->AddExperience(Xp);
		}
		// One existing piece of gear, once, for clearing the game. The Ring's prize is the
		// mallet at stage 50, so it is not in this list.
		FName PrizeId = NAME_None;
		const TCHAR* PrizeName = nullptr;
		// A fire axe that is actually on fire (2026-12-08, Zoe): its own row, so the Gate Warden's starter axe stays a plain axe.
		if (GameId == TEXT("Climb")) { PrizeId = TEXT("SummitFireAxe"); PrizeName = TEXT("Fire Axe, Actually On Fire"); }
		else if (GameId == TEXT("Haunt")) { PrizeId = TEXT("NailGunPro"); PrizeName = TEXT("Cordless Nail Gun"); }
		else if (GameId == TEXT("Audit")) { PrizeId = TEXT("ComplaintFolderOverstuffed"); PrizeName = TEXT("Complaint Folder"); }
		else if (GameId == TEXT("Gate")) { PrizeId = TEXT("WallSword"); PrizeName = TEXT("Ceremonial Sword"); }
		else if (GameId == TEXT("Kart")) { PrizeId = TEXT("SecuritySidearm"); PrizeName = TEXT("Loss Prevention Sidearm"); }
		else if (GameId == TEXT("Neon")) { PrizeId = TEXT("SodaGun"); PrizeName = TEXT("Bar Gun"); }
		else if (GameId == TEXT("Siege")) { PrizeId = TEXT("FeatureWallShield"); PrizeName = TEXT("Load-Bearing Shield"); }
		else if (GameId == TEXT("Crawler")) { PrizeId = TEXT("ChefsKnife"); PrizeName = TEXT("Chef's Knife"); }
		if (!PrizeId.IsNone() && Crawler && Crawler->Inventory)
		{
			Crawler->Inventory->AddGearRecord(PrizeId);
		}
		// The prize gets its own gold window (2026-12-08, Zoe: "some kind of alert that lets you know you've won the axe").
		// A Reward window does not stop you moving; it waits for E or a click, so it cannot be missed under the fireworks.
		if (PrizeName && Crawler && Crawler->Onboarding)
		{
			TArray<FString> Lines;
			FDCCEquipmentDef Def;
			if (Crawler->Equipment && Crawler->Equipment->FindItem(PrizeId, Def))
			{
				FString Does;
				if (Def.WeaponDamageDie > 0)
				{
					Does = FString::Printf(TEXT("1d%d %s damage"), Def.WeaponDamageDie, *UEnum::GetDisplayValueAsText(Def.WeaponDamageType).ToString());
				}
				if (Def.IgniteSeconds > 0.0f)
				{
					Does += FString::Printf(TEXT(", and whatever it hits burns for %.0f seconds"), Def.IgniteSeconds);
				}
				if (!Does.IsEmpty())
				{
					Lines.Add(Does + TEXT("."));
				}
			}
			Lines.Add(TEXT("It is in your bag: Tab, then click it to equip."));
			Lines.Add(FString::Printf(TEXT("+%d XP for the first clear."), Xp));
			FDCCSystemWindowPayload Window;
			Window.Header = FText::FromString(TEXT("PRIZE"));
			Window.Title = FText::FromString(PrizeName);
			Window.Body = FText::FromString(FString::Join(Lines, TEXT("|")));
			Window.Style = EDCCSystemWindowStyle::Reward;
			Crawler->Onboarding->ShowWindow(Window);
		}
		if (Crawler && Crawler->Wallet)
		{
			Crawler->Wallet->Tell(PrizeName
				? FString::Printf(TEXT("CLEARED  +%d XP   %s"), Xp, PrizeName)
				: FString::Printf(TEXT("CLEARED  +%d XP"), Xp));
		}
		UE_LOG(LogTemp, Log, TEXT("[DCC Quest] %s finished %s  +%d XP%s"), *Key, *GameId.ToString(), Xp,
			PrizeName ? *FString::Printf(TEXT("  prize %s"), PrizeName) : TEXT(""));
		return true;
	}

	bool IsArcadeWorld(const UWorld* World)
	{
		return World && World->GetAuthGameMode() && World->GetAuthGameMode()->IsA<ADCCArcadeGameMode>();
	}

	bool CanLeaveForLobby(const UWorld* World)
	{
		const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
		const UClass* Mode = GameState ? GameState->GameModeClass.Get() : nullptr;
		if (!Mode)
		{
			return false;
		}
		const FString Name = Mode->GetName();
		return !Name.Contains(TEXT("Lobby")) && !Name.Contains(TEXT("FrontDoor")) && !Name.Contains(TEXT("Bench"));
	}

	bool IsFrontDoor(const UWorld* World)
	{
		return World && World->GetAuthGameMode() && World->GetAuthGameMode()->IsA<ADCCFrontDoorGameMode>();
	}

	bool IsBenchTool(const UWorld* World)
	{
		return World && World->GetAuthGameMode() && World->GetAuthGameMode()->IsA<ADCCBenchGameMode>();
	}

	void MaybeStartInLobby(UWorld* World)
	{
		// The packaged game starts at the front door already (GameDefaultMap +
		// LocalMapOptions in DefaultEngine.ini). This catches a launch on any
		// other level, which still goes through character select first.
		static bool bDone = false;
		if (bDone || !World || World->WorldType != EWorldType::Game || World->GetNetMode() != NM_Standalone
			|| IsArcadeWorld(World) || FParse::Param(FCommandLine::Get(), TEXT("nolobby")))
		{
			return;
		}
		bDone = true;
		Travel(World, FName(FrontDoorId));
	}

	bool Travel(UWorld* World, FName GameId)
	{
		if (!World || World->GetNetMode() == NM_Client)
		{
			return false;
		}

		// 2026-11-28: the old voting Den still has a "Dungeon Crawler Denver" pad. Its map (Lvl_ThirdPerson) hands
		// out the first bedroom, so a party that wandered onto it arrived as CJ. The World Dungeon is The Mountain
		// now; every way into "Crawler" goes there. DCC.EnterTale still opens the old generated floor for testing.
		if (GameId == TEXT("Crawler"))
		{
			GameId = TEXT("Mountain");
		}
		// F2's FORT TINER button (2026-12-06, Zoe: a reliable way past the cutscene if it ever breaks): a fresh Floor One
		// run with Hiss's intro skipped, everyone standing in the fort.
		bool bSkipIntro = false;
		if (GameId == TEXT("FortTiner"))
		{
			GameId = TEXT("Mountain");
			bSkipIntro = true;
		}
		// CONTINUE THE CRAWL (2026-11-30): back to the saved game, with everyone put where they stood.
		bool bResume = false;
		if (GameId == TEXT("Continue"))
		{
			DCCContinue::FState Saved;
			if (!DCCContinue::Load(Saved))
			{
				return false;
			}
			GameId = Saved.GameId;
			bResume = true;
		}
		else if (GameId == TEXT("Mountain"))
		{
			DCCContinue::Clear(); // a fresh crawl replaces any saved one
		}

		FString Map = TEXT("/Engine/Maps/Entry");
		FString Mode = TEXT("/Script/DungeonCrawlerDenver.DCCLobbyGameMode");
		if (GameId == FName(FrontDoorId))
		{
			Mode = TEXT("/Script/DungeonCrawlerDenver.DCCFrontDoorGameMode");
		}
		else if (GameId == TEXT("FiveOne"))
		{
			// BOYTHROB (2026-12-03): Hiss's snap sends the party to the stage; the show sends them back to the Den.
			Mode = TEXT("/Script/DungeonCrawlerDenver.DCCBoythrobGameMode");
		}
		else if (GameId == TEXT("RiftDuel"))
		{
			// Floor 2's lane duel (2026-12-04). Not on a vote pad: the DM panel's Spawn tab goes here until the stairs do.
			Mode = TEXT("/Script/DungeonCrawlerDenver.DCCRiftDuelGameMode");
		}
		else if (GameId == TEXT("Zophie"))
		{
			// The hidden boss (2026-12-03). Not connected to any floor yet: the DM panel's Spawn tab goes here.
			Mode = TEXT("/Script/DungeonCrawlerDenver.DCCZophieGameMode");
		}
		else if (GameId == TEXT("VotingDen"))
		{
			Mode = TEXT("/Script/DungeonCrawlerDenver.DCCVotingDenGameMode");
		}
		else if (GameId == TEXT("Mountain"))
		{
			// Floor 1 of the World Dungeon. Same empty map as the other arcade games, so seamless
			// travel keeps the crawler. The old crawler map hands out the first bedroom (CJ).
			Mode = TEXT("/Script/DungeonCrawlerDenver.DCCClimbGameMode");
		}
		else if (const FGame* Game = Find(GameId))
		{
			Map = Game->Map;
			Mode = Game->GameMode;
		}

		// Everyone's progress is on disk before the level goes away.
		DCCSave::SaveAll(World, TEXT("Travelling"));

		FString Extra;
		if (GameId == TEXT("Mountain"))
		{
			Extra = TEXT("?Mountain=1");
			if (bResume)
			{
				Extra += TEXT("?Resume=1");
			}
			if (bSkipIntro)
			{
				Extra += TEXT("?NoIntro");
			}
			if (const APlayerController* Host = World->GetFirstPlayerController())
			{
				if (const APlayerState* State = Host->PlayerState)
				{
					Extra += FString::Printf(TEXT("?Crawler=%s"), *State->GetPlayerName());
				}
			}
		}
		const FString Url = FString::Printf(TEXT("%s?game=%s%s%s"), *Map, *Mode, *Extra,
			World->GetNetMode() == NM_ListenServer ? TEXT("?listen") : TEXT(""));
		UE_LOG(LogTemp, Warning, TEXT("[DCC Arcade] Travelling to %s"), *Url);
		DCCSession::Note(FString::Printf(TEXT("travel %s  %s"), *GameId.ToString(), *Url));
		return World->ServerTravel(Url, /*bAbsolute=*/true);
	}
}

static void DCCArcadeCommand(const TArray<FString>& Args, UWorld* World)
{
	DCCArcade::Travel(World, Args.IsEmpty() ? FName(TEXT("Lobby")) : FName(*Args[0]));
}

static FAutoConsoleCommandWithWorldAndArgs GArcadeCmd(
	TEXT("DCC.Arcade"),
	TEXT("DCC.Arcade [Crawler|Haunt|Climb|Kart|Neon|Audit|Gate|Siege|Ring|VotingDen]: take everyone to the Safe Room, into a game, or to the old voting Den."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DCCArcadeCommand));

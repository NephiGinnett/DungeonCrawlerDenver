// Dev-only console commands for checking screens from a script (2026-11-14). Players never need these: every
// one of these things has a button or happens by playing. Each takes an optional trailing delay in seconds, so a
// command line (-ExecCmds) can fire them after the level has loaded.
//   DCC.Counter <0|1|2> [delay]     open the Den counter on PRIZES / TROPHIES / CHOP SHOP
//   DCC.SkillTick <Skill> [delay]   one practice tick on a skill of the local crawler (grants it if unknown)
//   DCC.Scrap <amount> [delay]      give the local player scrap

#include "Session/DCCOnline.h"
#include "Session/DCCSession.h"
#include "Engine/SkeletalMesh.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Components/TextRenderComponent.h"
#include "Engine/TextRenderActor.h"
#include "Animation/SkeletalMeshActor.h"
#include "Classes/DCCClassComponent.h"
#include "Stats/DCCStatsComponent.h"
#include "Arcade/DCCSpray.h"
#include "Session/DCCProfile.h"
#include "Arcade/DCCRiftLane.h"
#include "Arcade/DCCWalletComponent.h"
#include "Arcade/DCCCosmetics.h"
#include "Arcade/DCCSummons.h"
#include "Characters/DCCEnemyCharacter_Resinator.h"
#include "Bench/DCCGearBenchWidget.h"
#include "CoreMinimal.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWindow.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Containers/Ticker.h"
#include "UnrealClient.h"
#include "Arcade/DCCZophie.h"
#include "Arcade/DCCRiftDuel.h"
#include "GameFramework/PlayerController.h"
#include "Characters/DCCCharacterBase.h"
#include "Skills/DCCSkillComponent.h"
#include "Arcade/DCCWalletComponent.h"
#include "Vehicles/DCCRover.h"
#include "UI/DCCHUD.h"
#include "UI/DCCCharacterSheetWidget.h"
#include "UObject/UObjectIterator.h"
#include "Arcade/DCCArcadeArena.h"
#include "Progression/DCCFloorTally.h"
#include "Dialogue/DCCDialogueNPC.h"
#include "Arcade/DCCArcade.h"
#include "Arcade/DCCArcadeGames.h"
#include "Arcade/DCCTalkShowHost.h"
#include "Arcade/DCCFortTiner.h"
#include "Arcade/DCCCasino.h"
#include "Arcade/DCCArcadeGate.h"
#include "Arcade/DCCArcadeHaunt.h"
#include "Items/DCCPickupVariants.h"
#include "Camera/CameraActor.h"
#include "EngineUtils.h"
#include "Characters/DCCEnemyCharacter.h"
#include "Characters/DCCAllyCharacters.h"
#include "Characters/DCCRivalLook.h"
#include "Session/DCCStarterKits.h"
#include "Items/DCCInventoryComponent.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "Skills/DCCSpellBook.h"
#include "GameFramework/PlayerState.h"
#include "Engine/DataTable.h"
#include "Misc/FileHelper.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Misc/Paths.h"
#include "Progression/DCCAchievementComponent.h"
#include "Characters/DCCAttackStyle.h"
#include "UI/DCCChatTypes.h"
#include "UI/DCCLook.h"
#include "UI/DCCEventPanelWidget.h"

namespace
{
	void After(UWorld* World, float Delay, TFunction<void(UWorld*)> Run)
	{
		if (!World)
		{
			return;
		}
		if (Delay <= 0.0f)
		{
			Run(World);
			return;
		}
		FTimerHandle Handle;
		TWeakObjectPtr<UWorld> Weak(World);
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([Weak, Run]() { if (Weak.IsValid()) { Run(Weak.Get()); } }), Delay, false);
	}

	ADCCCharacterBase* LocalCrawler(UWorld* World)
	{
		APlayerController* PC = World->GetFirstPlayerController();
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (ADCCRover* Rover = Cast<ADCCRover>(Pawn))
		{
			return Rover->Driver;
		}
		return Cast<ADCCCharacterBase>(Pawn);
	}
}

static FAutoConsoleCommandWithWorldAndArgs GDevFloorAwards(TEXT("DCC.FloorAwards"),
	TEXT("DCC.FloorAwards [fake] [delay]: (dev) hand out Floor One's superlative achievements now. 'fake' gives you a score first."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const bool bFake = Args.Num() > 0 && Args[0].Equals(TEXT("fake"), ESearchCase::IgnoreCase);
		After(World, Args.Num() > 0 ? FCString::Atof(*Args.Last()) : 0.0f, [bFake](UWorld* W)
		{
			TArray<ADCCCharacterBase*> Everyone;
			for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
			{
				if (ADCCCharacterBase* Crawler = It->Get() ? Cast<ADCCCharacterBase>(It->Get()->GetPawn()) : nullptr)
				{
					Everyone.Add(Crawler);
					if (bFake && Crawler->GetPlayerState())
					{
						DCCFloorTally::AddNamed(Crawler->GetPlayerState()->GetPlayerName(), EDCCAchievementStat::DamageTaken, 960);
						DCCFloorTally::AddNamed(Crawler->GetPlayerState()->GetPlayerName(), EDCCAchievementStat::Deaths, 2);
					}
				}
			}
			DCCFloorTally::GrantFloorOne(Everyone);
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevHitNpc(TEXT("DCC.HitNpc"),
	TEXT("DCC.HitNpc <times> [damage] [delay]: (dev) walk up to the nearest NPC and hit them, as if you swung."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Times = Args.Num() > 0 ? FMath::Max(1, FCString::Atoi(*Args[0])) : 1;
		const int32 Damage = Args.Num() > 1 ? FMath::Max(0, FCString::Atoi(*Args[1])) : 8; // 0 = a real aimed swing
		After(World, Args.Num() > 2 ? FCString::Atof(*Args[2]) : 0.0f, [Times, Damage](UWorld* W)
		{
			APlayerController* PC = W->GetFirstPlayerController();
			ADCCCharacterBase* Me = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			if (!Me)
			{
				return;
			}
			ADCCDialogueNPC* Best = nullptr;
			float BestDist = TNumericLimits<float>::Max();
			for (TActorIterator<ADCCDialogueNPC> It(W); It; ++It)
			{
				const float D = FVector::Dist(It->GetActorLocation(), Me->GetActorLocation());
				if (!It->IsDead() && D < BestDist)
				{
					BestDist = D;
					Best = *It;
				}
			}
			if (!Best)
			{
				return;
			}
			// Off to one side, so the chase camera sees them past the crawler's shoulder.
			const FVector Front = Best->GetActorLocation() + Best->GetActorForwardVector() * (Damage == 0 ? 120.0f : 300.0f)
				+ Best->GetActorRightVector() * (Damage == 0 ? 0.0f : 170.0f);
			Me->TeleportTo(Front, (Best->GetActorLocation() - Front).Rotation());
			PC->SetControlRotation(FRotator(-12.0f, (Best->GetActorLocation() - Front).Rotation().Yaw, 0.0f));
			if (Damage == 0)
			{
				// The real thing: the swing aims down the camera, like a left click with nothing hostile in reach.
				TWeakObjectPtr<ADCCCharacterBase> WeakMe(Me);
				FTimerHandle Swing;
				W->GetTimerManager().SetTimer(Swing, FTimerDelegate::CreateLambda([WeakMe]()
				{
					if (ADCCCharacterBase* Self = WeakMe.Get())
					{
						UE_LOG(LogTemp, Log, TEXT("[DCC Npc] real swing took the NPC: %d"), Self->TryHitNpc(Self->GetEffectiveAttackRange() + 60.0f) ? 1 : 0);
					}
				}), 0.3f, false);
				return;
			}
			for (int32 i = 0; i < Times; ++i)
			{
				Best->TakeHit(Me, Damage);
			}
			UE_LOG(LogTemp, Log, TEXT("[DCC Npc] dev hit %s x%d: %d/%d, dead=%d"), *Best->GetSpeakerName(), Times, Best->Health, Best->MaxHealth, Best->IsDead() ? 1 : 0);
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevCounter(TEXT("DCC.Counter"), TEXT("DCC.Counter <tab 0-2> [delay]: (dev) open the Den counter."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Tab = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Tab](UWorld* W)
		{
			APlayerController* PC = W->GetFirstPlayerController();
			if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
			{
				Hud->CloseCosmeticShop();
				Hud->OpenCosmeticShop(Tab);
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevSkillTick(TEXT("DCC.SkillTick"), TEXT("DCC.SkillTick <Skill> [delay]: (dev) one practice tick."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1)
		{
			return;
		}
		const FName Skill(*Args[0]);
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Skill](UWorld* W)
		{
			if (ADCCCharacterBase* Crawler = LocalCrawler(W))
			{
				if (Crawler->Skills)
				{
					if (Crawler->Skills->GetSkillRank(Skill) <= 0)
					{
						Crawler->Skills->GrantSkill(Skill, 1);
					}
					Crawler->Skills->MarkSkillUsed(Skill);
				}
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevScrap(TEXT("DCC.Scrap"), TEXT("DCC.Scrap <amount> [delay]: (dev) give the local player scrap."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Amount = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 100;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Amount](UWorld* W)
		{
			APlayerController* PC = W->GetFirstPlayerController();
			if (PC && PC->PlayerState)
			{
				UDCCWalletComponent::AwardScrap(PC->PlayerState, Amount, TEXT("dev"));
			}
		});
	}));

// Record frames for footage (2026-12-03, for the wall TVs' crawl reel). Run the game with -benchmark -fps=30 so each frame is
// 1/30 s of game time; every frame is a HighResShot PNG, which Tools/make_tv_reel.py turns into a clip. Windows' own screen
// capture sees a DirectX window as black, so the engine has to do it.
static FAutoConsoleCommandWithWorldAndArgs GDevRecord(TEXT("DCC.Record"),
	TEXT("DCC.Record <dir> <seconds> [width] [height]: (dev) save every frame as a PNG for that many seconds (30 a second)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 2 || !World)
		{
			return;
		}
		const FString Dir = Args[0];
		const int32 Frames = FMath::Max(1, FMath::RoundToInt(FCString::Atof(*Args[1]) * 30.0f));
		const int32 W = Args.Num() > 2 ? FCString::Atoi(*Args[2]) : 1280;
		const int32 H = Args.Num() > 3 ? FCString::Atoi(*Args[3]) : 720;
		TWeakObjectPtr<UWorld> WeakWorld = World;
		TSharedRef<int32> Done = MakeShared<int32>(0);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakWorld, Dir, Frames, W, H, Done](float)
		{
			UWorld* Here = WeakWorld.Get();
			APlayerController* PC = Here ? Here->GetFirstPlayerController() : nullptr;
			if (!PC || *Done >= Frames)
			{
				UE_LOG(LogTemp, Display, TEXT("[DCC Record] done, %d frames"), *Done);
				return false;
			}
			PC->ConsoleCommand(FString::Printf(TEXT("HighResShot %dx%d filename=%s/frame_%05d.png"), W, H, *Dir, (*Done)++));
			return true;
		}));
		UE_LOG(LogTemp, Display, TEXT("[DCC Record] recording %d frames to %s"), Frames, *Dir);
	}));

// A still camera for checking a place by eye (screenshots) and for trailer framing. Coordinates are relative to the
// running arcade arena's origin, so "DCC.Peek 12000 2600 300 90 -5 30" is the same spot in any Repo Rally round.
static FAutoConsoleCommandWithWorldAndArgs GDevPeek(TEXT("DCC.Peek"),
	TEXT("DCC.Peek <x> <y> <z> <yaw> [pitch] [delay]: (dev) look from a point relative to the arena. DCC.Peek off: back to the player."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const bool bOff = Args.Num() > 0 && Args[0].Equals(TEXT("off"), ESearchCase::IgnoreCase);
		const FVector Rel = Args.Num() > 2 ? FVector(FCString::Atof(*Args[0]), FCString::Atof(*Args[1]), FCString::Atof(*Args[2])) : FVector::ZeroVector;
		const FRotator Rot(Args.Num() > 4 ? FCString::Atof(*Args[4]) : 0.0f, Args.Num() > 3 ? FCString::Atof(*Args[3]) : 0.0f, 0.0f);
		After(World, Args.Num() > 5 ? FCString::Atof(*Args[5]) : 0.0f, [bOff, Rel, Rot](UWorld* W)
		{
			APlayerController* PC = W->GetFirstPlayerController();
			if (!PC)
			{
				return;
			}
			static TWeakObjectPtr<ACameraActor> Cam;
			if (bOff)
			{
				PC->SetViewTargetWithBlend(PC->GetPawn(), 0.0f);
				return;
			}
			FVector Origin = FVector::ZeroVector;
			for (TActorIterator<ADCCArcadeArena> It(W); It; ++It)
			{
				Origin = It->GetActorLocation();
				break;
			}
			if (!Cam.IsValid())
			{
				Cam = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform(Rot, Origin + Rel));
			}
			if (Cam.IsValid())
			{
				Cam->SetActorLocationAndRotation(Origin + Rel, Rot);
				PC->SetViewTargetWithBlend(Cam.Get(), 0.0f);
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevGateIn(TEXT("DCC.GateIn"), TEXT("DCC.GateIn [room] [delay]: (dev) in Gate Run, open the gate and send everyone in. Room 100+ is a hazard (100 the first)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Room = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Room](UWorld* W)
		{
			for (TActorIterator<ADCCArcadeGate> It(W); It; ++It)
			{
				It->DebugEnterAll(Room);
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevGateClear(TEXT("DCC.GateClear"), TEXT("DCC.GateClear <room|-1> [delay]: (dev) in Gate Run, knock out a room's foes and open its vault."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Room = Args.Num() > 0 && !Args[0].Equals(TEXT("all"), ESearchCase::IgnoreCase) ? FCString::Atoi(*Args[0]) : -1;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Room](UWorld* W)
		{
			for (TActorIterator<ADCCArcadeGate> It(W); It; ++It)
			{
				It->DebugClearRoom(Room);
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevMineGo(TEXT("DCC.MineGo"), TEXT("DCC.MineGo <room|driftN> [delay]: (dev) in Dead Air, put everyone in a stope (3) or a tunnel (drift2)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const FString Where = Args.Num() > 0 ? Args[0] : FString(TEXT("1"));
		const bool bDrift = Where.StartsWith(TEXT("drift"));
		static const TMap<FString, int32> Traps = { { TEXT("plank"), -4 }, { TEXT("cart"), -5 }, { TEXT("crate"), -6 }, { TEXT("gas"), -7 }, { TEXT("ledge"), -8 }, { TEXT("badair"), -9 }, { TEXT("stick"), -10 }, { TEXT("end"), -11 } };
		const int32* Trap = Traps.Find(Where.ToLower());
		const int32 Index = Trap ? *Trap : Where.Equals(TEXT("ghost"), ESearchCase::IgnoreCase) ? -1 : Where.Equals(TEXT("body"), ESearchCase::IgnoreCase) ? -2 : Where.Equals(TEXT("readall"), ESearchCase::IgnoreCase) ? -3
			: FCString::Atoi(bDrift ? *Where.Mid(5) : *Where);
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Index, bDrift](UWorld* W)
		{
			for (TActorIterator<ADCCArcadeHaunt> It(W); It; ++It)
			{
				It->DebugGoTo(Index, bDrift);
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevCredits(TEXT("DCC.Credits"), TEXT("DCC.Credits <amount> [delay]: (dev) give the local player Mine Outfitters credits."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Amount = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 100;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Amount](UWorld* W)
		{
			APlayerController* PC = W->GetFirstPlayerController();
			if (PC && PC->PlayerState)
			{
				UDCCWalletComponent::AwardCredits(PC->PlayerState, Amount, TEXT("dev"));
			}
		});
	}));

// Put the local player somewhere, relative to the running arcade arena's origin (2026-11-15: testing the Trading Post
// pad and Gate Run rooms without walking there).
static FAutoConsoleCommandWithWorldAndArgs GDevPerk(TEXT("DCC.Perk"),
	TEXT("DCC.Perk <tier> <option> [delay]: (dev) pick a class perk for the local crawler."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 2)
		{
			return;
		}
		const int32 Tier = FCString::Atoi(*Args[0]);
		const int32 Option = FCString::Atoi(*Args[1]);
		After(World, Args.Num() > 2 ? FCString::Atof(*Args[2]) : 0.0f, [Tier, Option](UWorld* W)
		{
			APlayerController* PC = W->GetFirstPlayerController();
			ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			if (UDCCClassComponent* Comp = Crawler ? Crawler->FindComponentByClass<UDCCClassComponent>() : nullptr)
			{
				Comp->Server_PickPerk(Tier, Option);
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevShowFx(TEXT("DCC.ShowFx"),
	TEXT("DCC.ShowFx <Niagara path> [delay]: (dev) spawn that effect 3 m in front of the camera."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1)
		{
			return;
		}
		float Delay = 0.0f;
		int32 PathCount = Args.Num();
		if (Args.Num() >= 2 && Args.Last().IsNumeric())
		{
			Delay = FCString::Atof(*Args.Last());
			PathCount = Args.Num() - 1;
		}
		FString Path;
		for (int32 i = 0; i < PathCount; ++i)
		{
			if (i > 0) { Path += TEXT(" "); }
			Path += Args[i];
		}
		After(World, Delay, [Path](UWorld* W)
		{
			FString LoadPath = Path;
			if (!LoadPath.Contains(TEXT(".")))
			{
				LoadPath += TEXT(".") + FPaths::GetBaseFilename(LoadPath);
			}
			UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, *LoadPath);
			APlayerController* PC = W->GetFirstPlayerController();
			if (!PC)
			{
				return;
			}
			FVector View;
			FRotator Rot;
			PC->GetPlayerViewPoint(View, Rot);
			// On the body when there is one. Three metres in front of this bench camera lands behind her.
			const FVector At = PC->GetPawn()
				? PC->GetPawn()->GetActorLocation() + FVector(0.0f, 0.0f, 90.0f)
				: View + Rot.Vector() * 300.0f;
			if (System)
			{
				UNiagaraComponent* Comp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(W, System, At, Rot, FVector(1.0f), true);
				DCCSpellBook::StopAfter(Comp, 2.2f);
				UE_LOG(LogTemp, Display, TEXT("[DCC ShowFx] %s"), *LoadPath);
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("[DCC ShowFx] failed to load %s"), *LoadPath);
			}
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			FRotator Face = Rot;
			Face.Pitch = 0.0f;
			Face.Yaw += 180.0f;
			const FVector LabelAt = At + FVector(0.0f, 0.0f, 110.0f) - Rot.Vector() * 70.0f;
			if (ATextRenderActor* Label = W->SpawnActor<ATextRenderActor>(LabelAt, Face, Params))
			{
				Label->SetReplicates(false);
				if (UTextRenderComponent* Text = Label->GetTextRender())
				{
					Text->SetText(FText::FromString(FPaths::GetBaseFilename(LoadPath)));
					Text->SetHorizontalAlignment(EHTA_Center);
					Text->SetWorldSize(8.0f);
					Text->SetTextRenderColor(FColor::White);
				}
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevCast(TEXT("DCC.Cast"),
	TEXT("DCC.Cast <SkillId> [delay] [any]: (dev) teach the local crawler a skill, fill its mana, and cast it at the nearest foe (or, with any, the nearest anyone)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1)
		{
			return;
		}
		const FName SkillId(*Args[0]);
		const bool bAnyone = Args.Num() > 2 && Args[2] == TEXT("any");
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [SkillId, bAnyone](UWorld* W)
		{
			APlayerController* PC = W->GetFirstPlayerController();
			ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			if (!Crawler || !Crawler->Skills || !Crawler->Stats)
			{
				return;
			}
			Crawler->Skills->GrantSkill(SkillId, 1);
			Crawler->Stats->RestoreMana(Crawler->Stats->MaxManaPoints);
			AActor* Nearest = nullptr;
			float Best = 3000.0f;
			for (TActorIterator<ADCCCharacterBase> It(W); It; ++It)
			{
				if (*It != Crawler && It->IsAlive() && (bAnyone ? Crawler->CanHarm(*It) : Crawler->IsHostileTo(*It)))
				{
					const float D = FVector::Dist(It->GetActorLocation(), Crawler->GetActorLocation());
					if (D < Best) { Best = D; Nearest = *It; }
				}
			}
			if (Nearest)
			{
				Crawler->SetActorRotation(FRotator(0.0f, (Nearest->GetActorLocation() - Crawler->GetActorLocation()).Rotation().Yaw, 0.0f));
			}
			if (const ADCCCharacterBase* Mark = Cast<ADCCCharacterBase>(Nearest))
			{
				UE_LOG(LogTemp, Log, TEXT("[DCC Target] cast %s at %s: HP before %d"), *SkillId.ToString(), *Mark->GetName(), Mark->Stats ? Mark->Stats->CurrentHitPoints : -1);
				TWeakObjectPtr<const ADCCCharacterBase> WeakMark(Mark);
				FTimerHandle Later;
				W->GetTimerManager().SetTimer(Later, FTimerDelegate::CreateLambda([WeakMark, SkillId]()
				{
					if (const ADCCCharacterBase* M = WeakMark.Get())
					{
						UE_LOG(LogTemp, Log, TEXT("[DCC Target] %s: HP after %d"), *SkillId.ToString(), M->Stats ? M->Stats->CurrentHitPoints : -1);
					}
				}), 1.0f, false);
			}
			Crawler->DevCastSkill(SkillId, Nearest);
		});
	}));

// DCC.Rift [wave seconds] [delay] [mid]: (dev) build one lane of the Rift high above the local player (a floor, four towers, waves of
// red and blue minions on a timer) and put every player at its red end.
static FAutoConsoleCommandWithWorldAndArgs GDevRift(TEXT("DCC.Rift"), TEXT("DCC.Rift [wave seconds] [delay]: (dev) build a Rift lane and stand on it."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const float WaveSeconds = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 18.0f;
		const bool bMid = Args.Num() > 2 && Args[2] == TEXT("mid");
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [WaveSeconds, bMid](UWorld* W)
		{
			ADCCCharacterBase* Crawler = LocalCrawler(W);
			if (!Crawler) { return; }
			if (ADCCRiftLane* Lane = ADCCRiftLane::Create(W, Crawler->GetActorLocation() + FVector(0, 0, 50000.0f), WaveSeconds))
			{
				FTimerHandle Handle;
				W->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([Lane, bMid]() { Lane->SeatPlayers(bMid); }), 0.7f, false);
			}
		});
	}));

// DCC.Salvage <n> [delay]: (dev) add salvage to the local crawler's profile (it saves: on this PC that is Zoe's).
static FAutoConsoleCommandWithWorldAndArgs GDevSalvage(TEXT("DCC.Salvage"), TEXT("DCC.Salvage <n> [delay]: (dev) add salvage to the profile."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const float Amount = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Amount](UWorld* W)
		{
			if (ADCCCharacterBase* Crawler = LocalCrawler(W))
			{
				DCCProfile::Add(Crawler->GetPlayerState(), TEXT("Siege"), TEXT("Salvage"), Amount);
			}
		});
	}));

// DCC.Pin <SkillId> <Slot 0-9> [delay]: (dev) put a skill on a belt number (what the Skills page's number buttons do).
static FAutoConsoleCommandWithWorldAndArgs GDevPin(TEXT("DCC.Pin"), TEXT("DCC.Pin <SkillId> <Slot 0-9> [delay]: (dev) pin a skill to a belt number."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 2) { return; }
		const FName SkillId(*Args[0]);
		const int32 Slot = FCString::Atoi(*Args[1]);
		After(World, Args.Num() > 2 ? FCString::Atof(*Args[2]) : 0.0f, [SkillId, Slot](UWorld* W)
		{
			if (ADCCCharacterBase* Crawler = LocalCrawler(W))
			{
				if (Crawler->Skills)
				{
					Crawler->Skills->GrantSkill(SkillId, 1);
					Crawler->Skills->Server_SetBeltPin(SkillId, Slot);
				}
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevXp(TEXT("DCC.Xp"),
	TEXT("DCC.Xp <amount> [delay]: (dev) give the local crawler XP (it saves: on this PC that is Zoe's crawler)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Amount = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Amount](UWorld* W)
		{
			APlayerController* PC = W->GetFirstPlayerController();
			ADCCCharacterBase* Crawler = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			if (Crawler && Crawler->Stats && Amount > 0)
			{
				Crawler->Stats->AddExperience(Amount);
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevTp(TEXT("DCC.Tp"),
	TEXT("DCC.Tp <x> <y> <z> [yaw] [delay]: (dev) move the local player to a point relative to the arena."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 3)
		{
			return;
		}
		const FVector Rel(FCString::Atof(*Args[0]), FCString::Atof(*Args[1]), FCString::Atof(*Args[2]));
		const float Yaw = Args.Num() > 3 ? FCString::Atof(*Args[3]) : 0.0f;
		After(World, Args.Num() > 4 ? FCString::Atof(*Args[4]) : 0.0f, [Rel, Yaw](UWorld* W)
		{
			APlayerController* PC = W->GetFirstPlayerController();
			APawn* Pawn = PC ? PC->GetPawn() : nullptr;
			if (!Pawn)
			{
				return;
			}
			FVector Origin = FVector::ZeroVector;
			for (TActorIterator<ADCCArcadeArena> It(W); It; ++It)
			{
				Origin = It->GetActorLocation();
				break;
			}
			Pawn->TeleportTo(Origin + Rel, FRotator(0.0f, Yaw, 0.0f));
			PC->SetControlRotation(FRotator(-15.0f, Yaw, 0.0f));
		});
	}));

// Spray tags without the picture dialog, for testing (2026-11-16): DCC.Spray <picture> <yaw> <pitch> [delay]. Grants the
// can on this (host) profile, uses the picture, turns the view, and sprays.
static FAutoConsoleCommandWithWorldAndArgs GDevSpray(TEXT("DCC.Spray"), TEXT("DCC.Spray <picture path> <yaw> <pitch> [delay]: (dev) spray a tag from a file."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 3)
		{
			return;
		}
		const FString Path = Args[0];
		const float Yaw = FCString::Atof(*Args[1]);
		const float Pitch = FCString::Atof(*Args[2]);
		After(World, Args.Num() > 3 ? FCString::Atof(*Args[3]) : 0.0f, [Path, Yaw, Pitch](UWorld* W)
		{
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			if (!PC || !PC->PlayerState)
			{
				return;
			}
			const FString Key = DCCProfile::KeyFor(PC->PlayerState);
			DCCProfile::GrantCosmetic(Key, DCCSpray::CanId);
			if (ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(PC->GetPawn()))
			{
				if (Crawler->Wallet) { Crawler->Wallet->Owned = DCCProfile::GetCosmetics(Key); }
			}
			FString Error;
			if (!DCCSpray::UsePicture(Key, Path, Error))
			{
				UE_LOG(LogTemp, Warning, TEXT("[DCC Spray] %s"), *Error);
				return;
			}
			PC->SetControlRotation(FRotator(Pitch, Yaw, 0.0f));
			After(W, 0.5f, [PC](UWorld*) { DCCSpray::TryLocalSpray(PC); UE_LOG(LogTemp, Log, TEXT("[DCC Spray] sprayed (dev)")); });
		});
	}));

// Reactions and the belt grapple without the keys, for testing (2026-11-16).
//   DCC.React <1-8> [delay]   the local crawler reacts (1 cheer, 2 alert, 3 ?, 4 heart, 5 sweat, 6 skull, 7 note, 8 cold)
//   DCC.Grapple [delay]       throw the belt grappling hook (Fourteener, while climbing)
static FAutoConsoleCommandWithWorldAndArgs GDevReact(TEXT("DCC.React"), TEXT("DCC.React <1-8> [delay]: (dev) the local crawler reacts."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Reaction = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Reaction](UWorld* W)
		{
			if (ADCCCharacterBase* Crawler = LocalCrawler(W)) { Crawler->React(uint8(Reaction), false); }
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevGrapple(TEXT("DCC.Grapple"), TEXT("DCC.Grapple [delay]: (dev) throw the belt grappling hook."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [](UWorld* W)
		{
			if (ADCCCharacterBase* Crawler = LocalCrawler(W))
			{
				const float Before = Crawler->GetActorLocation().Z;
				Crawler->ThrowGrapple();
				UE_LOG(LogTemp, Log, TEXT("[DCC Grapple] thrown from z=%.0f"), Before);
			}
		});
	}));

// DCC.MenuTab <index> [delay]: (dev) open the Tab menu on a page (10 is SETTINGS).
static FAutoConsoleCommandWithWorldAndArgs GDevMenuTab(TEXT("DCC.MenuTab"), TEXT("DCC.MenuTab <index> [delay]: (dev) open the Tab menu on a page."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Tab = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Tab](UWorld* W)
		{
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
			{
				Hud->OpenMenuTab(static_cast<EDCCMenuTab>(FMath::Clamp(Tab, 0, int32(EDCCMenuTab::MAX) - 1)));
			}
		});
	}));

// DCC.PetCarrier <1 in|0 out> [delay]: (dev) the Inventory's pet carrier button, for tests.
static FAutoConsoleCommandWithWorldAndArgs GDevPetCarrier(TEXT("DCC.PetCarrier"), TEXT("DCC.PetCarrier <1 in|0 out> [delay]: (dev) the pet carrier button."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const bool bIn = Args.Num() > 0 && FCString::Atoi(*Args[0]) != 0;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [bIn](UWorld* W)
		{
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			if (ADCCCharacterBase* Me = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr; Me && Me->Wallet)
			{
				Me->Wallet->Server_SetPetCarried(bIn);
			}
		});
	}));

// DCC.SheetLook <0-2> [delay]: (dev) the CHARACTER page's look: 0 SYSTEM GLASS, 1 NEON ARCADE, 2 BROADCAST.
static FAutoConsoleCommandWithWorldAndArgs GDevSheetLook(TEXT("DCC.SheetLook"), TEXT("DCC.SheetLook <0-2> [delay]: (dev) the character sheet's look."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Look = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Look](UWorld*)
		{
			DCCLook::Set(Look);
		});
	}));

// DCC.EventPanel [delay] [lines]: (dev) open the OPEN MIC WEEK page, optionally showing a made-up line count.
static FAutoConsoleCommandWithWorldAndArgs GDevEventPanel(TEXT("DCC.EventPanel"), TEXT("DCC.EventPanel [delay]: (dev) open the OPEN MIC WEEK page."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Preview = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : -1;
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [Preview](UWorld* W)
		{
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
			{
				UDCCEventPanelWidget::PreviewLines = Preview;
				Hud->ToggleEventPanel();
			}
		});
	}));

// DCC.Primetime <what> [delay]: (dev) 0 skips the opening, 1 ends the level cleared, 2 failed, 3 skips the couch.
static FAutoConsoleCommandWithWorldAndArgs GDevPrimetime(TEXT("DCC.Primetime"), TEXT("DCC.Primetime <0-3> [delay]: (dev) push PRIMETIME along."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 What = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [What](UWorld* W)
		{
			for (TActorIterator<ADCCArcadeHaunt> It(W); It; ++It)
			{
				It->DebugShow(What);
				break;
			}
		});
	}));

// DCC.Answer <0-2> [delay]: (dev) answer Hiss on the couch as if the button was clicked.
static FAutoConsoleCommandWithWorldAndArgs GDevAnswer(TEXT("DCC.Answer"), TEXT("DCC.Answer <0-2> [delay]: (dev) Charm, Banter or Defy."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 What = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [What](UWorld* W)
		{
			if (ADCCCharacterBase* Crawler = LocalCrawler(W))
			{
				if (Crawler->Wallet) { Crawler->Wallet->Server_PrimetimeAnswer(uint8(What)); }
			}
		});
	}));

// DCC.SpawnEnemy <Class> [count] [delay]: (dev) spawn enemies of a C++ class (e.g. DCCEnemy_DemonBull) 7 m in front of you.
static FAutoConsoleCommandWithWorldAndArgs GDevSpawnEnemy(TEXT("DCC.SpawnEnemy"), TEXT("DCC.SpawnEnemy <Class> [count] [delay]: (dev) spawn enemies in front of you."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1)
		{
			return;
		}
		const FString ClassName = Args[0];
		const int32 Count = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 1, 12) : 1;
		After(World, Args.Num() > 2 ? FCString::Atof(*Args[2]) : 0.0f, [ClassName, Count](UWorld* W)
		{
			UClass* Class = LoadClass<ADCCEnemyCharacter>(nullptr, *FString::Printf(TEXT("/Script/DungeonCrawlerDenver.%s"), *ClassName));
			ADCCCharacterBase* Me = LocalCrawler(W);
			if (!Class || !Me)
			{
				UE_LOG(LogTemp, Warning, TEXT("[DCC Dev] SpawnEnemy: no class %s (or no player)"), *ClassName);
				return;
			}
			const FVector Fwd = Me->GetActorForwardVector().GetSafeNormal2D();
			for (int32 i = 0; i < Count; ++i)
			{
				const FVector Side = FVector::CrossProduct(Fwd, FVector::UpVector) * ((i - (Count - 1) * 0.5f) * 260.0f);
				const FVector At = Me->GetActorLocation() + Fwd * 700.0f + Side + FVector(0, 0, 60);
				FActorSpawnParameters P;
				P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
				W->SpawnActor<ADCCEnemyCharacter>(Class, At, (-Fwd).Rotation(), P);
			}
			UE_LOG(LogTemp, Log, TEXT("[DCC Dev] spawned %d x %s"), Count, *ClassName);
		});
	}));

// DCC.LineUp <Class,Class,...> [delay]: (dev) enemies standing still in a row 6.5 m ahead of you, facing you, to look at.
static FAutoConsoleCommandWithWorldAndArgs GDevLineUp(TEXT("DCC.LineUp"), TEXT("DCC.LineUp <Class,Class,...> [delay]: (dev) a row of still enemies ahead of you, facing you."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1)
		{
			return;
		}
		TArray<FString> Names;
		Args[0].ParseIntoArray(Names, TEXT(";"));
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Names](UWorld* W)
		{
			ADCCCharacterBase* Me = LocalCrawler(W);
			if (!Me)
			{
				return;
			}
			const FVector Fwd = Me->GetActorForwardVector().GetSafeNormal2D();
			const FVector Right = FVector::CrossProduct(FVector::UpVector, Fwd);
			for (int32 i = 0; i < Names.Num(); ++i)
			{
				UClass* Class = LoadClass<ADCCEnemyCharacter>(nullptr, *FString::Printf(TEXT("/Script/DungeonCrawlerDenver.%s"), *Names[i]));
				if (!Class)
				{
					UE_LOG(LogTemp, Warning, TEXT("[DCC Dev] LineUp: no class %s"), *Names[i]);
					continue;
				}
				const float Off = (i - (Names.Num() - 1) * 0.5f) * 240.0f;
				FActorSpawnParameters P;
				P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
				if (ADCCEnemyCharacter* Foe = W->SpawnActor<ADCCEnemyCharacter>(Class, Me->GetActorLocation() + Fwd * 650.0f + Right * Off + FVector(0, 0, 80), (-Fwd).Rotation(), P))
				{
					Foe->AggroRadius = 1.0f;
					Foe->bSiegeMarch = true; // nothing to march to: it stands
				}
			}
		});
	}));

// DCC.Belt <slot 1-9> [delay]: (dev) press a belt number key. DCC.Click [delay]: (dev) a left click.
// DCC.Emotes [delay]: (dev) open the B menu. For checking the belt (2026-11-16) in automated runs.
static FAutoConsoleCommandWithWorldAndArgs GDevBelt(TEXT("DCC.Belt"), TEXT("DCC.Belt <1-9> [delay]: (dev) press a belt number key."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Slot = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Slot](UWorld* W)
		{
			if (ADCCCharacterBase* Crawler = LocalCrawler(W)) { Crawler->BeltKey(Slot - 1); }
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevWheel(TEXT("DCC.Wheel"), TEXT("DCC.Wheel <1|-1> [delay]: (dev) scroll the wheel. 1 is wheel-down."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Delta = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Delta](UWorld* W)
		{
			if (ADCCCharacterBase* Crawler = LocalCrawler(W)) { Crawler->DevWheel(Delta); }
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevClick(TEXT("DCC.Click"), TEXT("DCC.Click [delay]: (dev) a left click."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [](UWorld* W)
		{
			if (ADCCCharacterBase* Crawler = LocalCrawler(W)) { Crawler->DevClick(); }
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevOutfit(TEXT("DCC.Outfit"), TEXT("DCC.Outfit [delay]: (dev) in Fourteener, give one of every tool and boost."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [](UWorld* W)
		{
			ADCCCharacterBase* Crawler = LocalCrawler(W);
			ADCCArcadeClimb* Climb = nullptr;
			for (TActorIterator<ADCCArcadeClimb> It(W); It; ++It) { Climb = *It; break; }
			if (!Crawler || !Climb)
			{
				UE_LOG(LogTemp, Warning, TEXT("[DCC Outfit] Fourteener is not running."));
				return;
			}
			Climb->GiveFullKit(Crawler);
			TArray<FDCCBeltEntry> Belt;
			Crawler->GetBelt(Belt);
			for (int32 i = 0; i < Belt.Num(); ++i)
			{
				UE_LOG(LogTemp, Log, TEXT("[DCC Outfit] slot %d: %s x%d"), i + 1, *Belt[i].Name, Belt[i].Count);
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevEsc(TEXT("DCC.Esc"), TEXT("DCC.Esc [delay]: (dev) press Esc for the local crawler."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [](UWorld* W)
		{
			ADCCCharacterBase* Crawler = LocalCrawler(W);
			if (!Crawler)
			{
				return;
			}
			APlayerController* PC = Cast<APlayerController>(Crawler->GetController());
			ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr;
			const ADCCCasinoCascade* Casino = ADCCCasinoCascade::Get(W);
			const int32 MenuBefore = Hud && Hud->IsMenuVisible() ? 1 : 0;
			const int32 SideBefore = Crawler->HasSideMenu() ? 1 : 0;
			const int32 SeatBefore = Casino && Casino->IsSeated(Crawler) ? 1 : 0;
			Crawler->CloseInteraction();
			const int32 MenuAfter = Hud && Hud->IsMenuVisible() ? 1 : 0;
			const int32 SideAfter = Crawler->HasSideMenu() ? 1 : 0;
			const int32 SeatAfter = Casino && Casino->IsSeated(Crawler) ? 1 : 0;
			UE_LOG(LogTemp, Log, TEXT("[DCC Esc] menu %d->%d side %d->%d seat %d->%d"),
				MenuBefore, MenuAfter, SideBefore, SideAfter, SeatBefore, SeatAfter);
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevTab(TEXT("DCC.Tab"), TEXT("DCC.Tab [delay]: (dev) press Tab for the local crawler."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [](UWorld* W)
		{
			ADCCCharacterBase* Crawler = LocalCrawler(W);
			if (!Crawler)
			{
				return;
			}
			APlayerController* PC = Cast<APlayerController>(Crawler->GetController());
			ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr;
			const ADCCCasinoCascade* Casino = ADCCCasinoCascade::Get(W);
			const int32 MenuBefore = Hud && Hud->IsMenuVisible() ? 1 : 0;
			const int32 SideBefore = Crawler->HasSideMenu() ? 1 : 0;
			const int32 SeatBefore = Casino && Casino->IsSeated(Crawler) ? 1 : 0;
			Crawler->ToggleCharacterMenu();
			const int32 MenuAfter = Hud && Hud->IsMenuVisible() ? 1 : 0;
			const int32 SideAfter = Crawler->HasSideMenu() ? 1 : 0;
			const int32 SeatAfter = Casino && Casino->IsSeated(Crawler) ? 1 : 0;
			UE_LOG(LogTemp, Log, TEXT("[DCC Tab] menu %d->%d side %d->%d seat %d->%d"),
				MenuBefore, MenuAfter, SideBefore, SideAfter, SeatBefore, SeatAfter);
		});
	}));

// The party (2026-12-03): recruit the nearest friendly NPC crawler without the dice, or order your party about.
static FAutoConsoleCommandWithWorldAndArgs GDevParty(TEXT("DCC.Follower"), TEXT("DCC.Follower join|follow|wait|leave|face|where [delay]: (dev) the nearest NPC crawler joins your party, or an order to it."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const FString What = Args.Num() > 0 ? Args[0].ToLower() : FString(TEXT("join"));
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [What](UWorld* W)
		{
			ADCCCharacterBase* Me = LocalCrawler(W);
			if (!Me)
			{
				return;
			}
			if (What == TEXT("where"))
			{
				for (TActorIterator<ADCCEnemyCharacter> It(W); It; ++It)
				{
					if (It->IsInPartyOf(Me))
					{
						UE_LOG(LogTemp, Log, TEXT("[DCC Party] where: %s is %.0f cm from you (holding %d, alive %d)"), *It->GetActorNameOrLabel(),
							FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()), It->bHoldingPosition ? 1 : 0, It->IsAlive() ? 1 : 0);
					}
				}
				return;
			}
			ADCCEnemyCharacter* Best = nullptr;
			float BestDist = TNumericLimits<float>::Max();
			for (TActorIterator<ADCCEnemyCharacter> It(W); It; ++It)
			{
				const bool bMine = It->IsInPartyOf(Me);
				const bool bWant = What == TEXT("join") ? (It->RivalLookCode > 0 && !It->bRivalHostile && !It->PartyLeader) : bMine;
				const float D = FVector::Dist(It->GetActorLocation(), Me->GetActorLocation());
				if (bWant && It->IsAlive() && D < BestDist)
				{
					BestDist = D;
					Best = *It;
				}
			}
			if (!Best)
			{
				UE_LOG(LogTemp, Warning, TEXT("[DCC Party] nobody for '%s'"), *What);
				return;
			}
			if (What == TEXT("join"))
			{
				Best->JoinParty(Me);
			}
			else if (What == TEXT("face"))
			{
				// Stand 1.5 m in front of them and look at them (for the talk menu).
				const FVector At = Best->GetActorLocation() + Best->GetActorForwardVector() * 150.0f;
				const FRotator Face = (Best->GetActorLocation() - At).Rotation();
				Me->TeleportTo(FVector(At.X, At.Y, Best->GetActorLocation().Z), FRotator(0, Face.Yaw, 0), false, true);
				if (APlayerController* PC = Cast<APlayerController>(Me->GetController()))
				{
					PC->SetControlRotation(FRotator(-5.0f, Face.Yaw, 0.0f));
				}
			}
			else
			{
				Me->PartyOrder(Best, What == TEXT("follow") ? 0 : What == TEXT("wait") ? 1 : 2);
			}
			UE_LOG(LogTemp, Log, TEXT("[DCC Party] %s: %s (leader %s, ally %d, holding %d)"), *What, *Best->GetActorNameOrLabel(),
				Best->PartyLeader ? *Best->PartyLeader->GetActorNameOrLabel() : TEXT("none"), Best->bIsAlly ? 1 : 0, Best->bHoldingPosition ? 1 : 0);
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevInteract(TEXT("DCC.Interact"), TEXT("DCC.Interact [delay]: (dev) press E for the local crawler."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [](UWorld* W)
		{
			if (ADCCCharacterBase* Crawler = LocalCrawler(W)) { Crawler->HandleInteractPressed(); }
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevThrow(TEXT("DCC.Throw"), TEXT("DCC.Throw [delay]: (dev) throw what the local crawler is holding."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [](UWorld* W)
		{
			if (ADCCCharacterBase* Crawler = LocalCrawler(W)) { Crawler->AttemptThrow(); }
		});
	}));

// The only pickup Gate Run places is the keg, at 70 kg. A Strength 4 crawler lifts 60 kg, so the
// throw and stow check uses a bottle instead. Dev only. It does not pay gold.
static FAutoConsoleCommandWithWorldAndArgs GDevBottle(TEXT("DCC.Bottle"), TEXT("DCC.Bottle [delay]: (dev) put a bottle on the ground in front of the local crawler."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [](UWorld* W)
		{
			ADCCCharacterBase* Crawler = LocalCrawler(W);
			if (!Crawler)
			{
				return;
			}
			const FVector At = Crawler->GetActorLocation() + Crawler->GetActorForwardVector() * 120.0f + FVector(0.0f, 0.0f, 40.0f);
			W->SpawnActor<ADCCPickup_Bottle>(ADCCPickup_Bottle::StaticClass(), FTransform(At));
			UE_LOG(LogTemp, Log, TEXT("[DCC Bottle] on the ground at %s"), *At.ToString());
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevEmotes(TEXT("DCC.Emotes"), TEXT("DCC.Emotes [delay]: (dev) open the B menu."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [](UWorld* W)
		{
			if (ADCCCharacterBase* Crawler = LocalCrawler(W)) { Crawler->ToggleEmoteMenu(); }
		});
	}));

// DCC.NextFood [delay]: (dev) the middle mouse button: the belt's food slot moves on to the next food.
static FAutoConsoleCommandWithWorldAndArgs GDevNextFood(TEXT("DCC.NextFood"), TEXT("DCC.NextFood [delay]: (dev) pick the next food on the belt."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [](UWorld* W)
		{
			if (ADCCCharacterBase* Crawler = LocalCrawler(W)) { Crawler->CycleFood(); }
		});
	}));

// DCC.Fight <seconds> [delay]: (dev) for automated fight checks (2026-11-17). For <seconds>, the local crawler keeps
// turning to the nearest living enemy, walks up to it, and attacks about twice a second, as a player would. Scripted
// clicks alone fired a ranged weapon at nothing, because a gun shoots where the camera points.
static FAutoConsoleCommandWithWorldAndArgs GDevFight(TEXT("DCC.Fight"), TEXT("DCC.Fight <seconds> [delay]: (dev) fight the nearest enemies."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const float Seconds = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 30.0f;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Seconds](UWorld* W)
		{
			struct FState { double Until = 0.0; double NextSwing = 0.0; };
			TSharedRef<FState> State = MakeShared<FState>();
			State->Until = W->GetTimeSeconds() + Seconds;
			TWeakObjectPtr<UWorld> Weak(W);
			TSharedRef<FTimerHandle> Handle = MakeShared<FTimerHandle>();
			W->GetTimerManager().SetTimer(*Handle, FTimerDelegate::CreateLambda([Weak, State, Handle]()
			{
				UWorld* World = Weak.Get();
				if (!World)
				{
					return;
				}
				ADCCCharacterBase* Me = LocalCrawler(World);
				APlayerController* PC = World->GetFirstPlayerController();
				if (!Me || !PC || !Me->IsAlive() || World->GetTimeSeconds() >= State->Until)
				{
					World->GetTimerManager().ClearTimer(*Handle);
					return;
				}
				ADCCEnemyCharacter* Target = nullptr;
				float Best = 6000.0f;
				for (TActorIterator<ADCCEnemyCharacter> It(World); It; ++It)
				{
					if (It->IsAlive() && !It->bIsAlly)
					{
						const float D = FVector::Dist(It->GetActorLocation(), Me->GetActorLocation());
						if (D < Best) { Best = D; Target = *It; }
					}
				}
				if (!Target)
				{
					return;
				}
				const FVector To = Target->GetActorLocation() + FVector(0, 0, 40) - Me->GetActorLocation();
				PC->SetControlRotation(To.Rotation());
				if (Best > 200.0f)
				{
					Me->AddMovementInput(To.GetSafeNormal2D(), 1.0f);
				}
				if (World->GetTimeSeconds() >= State->NextSwing)
				{
					State->NextSwing = World->GetTimeSeconds() + 0.5;
					Me->DevClick();
				}
			}), 0.03f, true);
		});
	}));

// DCC.Podium <tube 1-4> [delay]: (dev) stand the local crawler at a summoning tube's podium and open its panel.
// DCC.SummonFree <tube 1-4> [delay]: (dev) a pull at that tube that costs no tickets (so tests leave the profile alone).
static FAutoConsoleCommandWithWorldAndArgs GDevPodium(TEXT("DCC.Podium"), TEXT("DCC.Podium <tube 1-4> [delay]: (dev) go to a F.I.A.T. podium."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Tube = FMath::Clamp(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1, 1, ADCCArcadeLobby::TubeCount) - 1;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Tube](UWorld* W)
		{
			ADCCCharacterBase* Me = LocalCrawler(W);
			APlayerController* PC = W->GetFirstPlayerController();
			for (TActorIterator<ADCCArcadeLobby> It(W); It && Me && PC; ++It)
			{
				const FVector At = It->PodiumCenter(Tube) + FVector(60, 130, 100);
				Me->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
				PC->SetControlRotation((It->TubeCenter(Tube) + FVector(0, 0, 300) - At).Rotation());
				if (ADCCHUD* Hud = Cast<ADCCHUD>(PC->GetHUD())) { Hud->ToggleSummonPanel(Tube); }
			}
		});
	}));

// DCC.SummonShow <Friend> <variant 0 plain|1 shiny|2 shadow> [delay]: (dev) a summoned ally standing in front of you, to look at.
static FAutoConsoleCommandWithWorldAndArgs GDevSummonShow(TEXT("DCC.SummonShow"), TEXT("DCC.SummonShow <Friend> <0|1|2> [delay]: (dev) a summon to look at."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		DCCSummons::FSummon Summon;
		Summon.Friend = FName(Args.Num() > 0 ? *Args[0] : TEXT("CJ"));
		Summon.Variant = uint8(FMath::Clamp(Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 2, 0, 2));
		Summon.Tier = 2;
		After(World, Args.Num() > 2 ? FCString::Atof(*Args[2]) : 0.0f, [Summon](UWorld* W)
		{
			if (ADCCCharacterBase* Me = LocalCrawler(W))
			{
				// The one asked for on the right, a plain one of the same friend on the left to compare; both stay put.
				const FVector Ahead = Me->GetActorLocation() + Me->GetActorForwardVector() * 520.0f - FVector(0, 0, 90);
				DCCSummons::FSummon Plain = Summon;
				Plain.Variant = 0;
				const DCCSummons::FSummon* Both[] = { &Summon, &Plain };
				for (int32 i = 0; i < 2; ++i)
				{
					if (ADCCSummonedAlly* Ally = DCCSummons::SpawnAlly(W, *Both[i], Me, Ahead + Me->GetActorRightVector() * (i == 0 ? 170.0f : -170.0f), 0.0f))
					{
						Ally->SetPartyLeader(nullptr);
					}
				}
			}
		});
	}));

// DCC.BenchEyes [body] [delay]: (dev) with the bench open, select the Shadow eyes socket on that body so the eyes show.
static FAutoConsoleCommandWithWorldAndArgs GDevBenchEyes(TEXT("DCC.BenchEyes"), TEXT("DCC.BenchEyes [body] [delay]: (dev) the bench on the Shadow eyes."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const FName BodyId = Args.Num() > 0 ? FName(*Args[0]) : NAME_None;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [BodyId](UWorld* W)
		{
			for (TObjectIterator<UDCCGearBenchWidget> It; It; ++It)
			{
				if (It->GetWorld() == W && It->IsInViewport())
				{
					It->DevShowWraithEyes(BodyId);
				}
			}
		});
	}));

// DCC.BossAct <0 roar | 1 left sweep | 2 right sweep> [delay]: (dev) the Resinator does it now.
static FAutoConsoleCommandWithWorldAndArgs GDevBossAct(TEXT("DCC.BossAct"), TEXT("DCC.BossAct <0 roar|1 left|2 right> [delay]: (dev) the Resinator acts."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 What = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [What](UWorld* W)
		{
			for (TActorIterator<ADCCEnemyCharacter_Resinator> It(W); It; ++It)
			{
				It->DevAct(What);
			}
		});
	}));

// DCC.Later <seconds> <command ...>: (dev, tests) run any console command after a delay, e.g. "DCC.Later 20 DCC.CenterExposure -1".
static FAutoConsoleCommandWithWorldAndArgs GDevLater(TEXT("DCC.Later"), TEXT("DCC.Later <seconds> <command ...>: run a console command later."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 2)
		{
			return;
		}
		const float Delay = FCString::Atof(*Args[0]);
		FString Cmd;
		for (int32 i = 1; i < Args.Num(); ++i)
		{
			Cmd += (i > 1 ? TEXT(" ") : TEXT("")) + Args[i];
		}
		After(World, Delay, [Cmd](UWorld* W)
		{
			if (GEngine)
			{
				GEngine->Exec(W, *Cmd);
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevSummonFree(TEXT("DCC.SummonFree"), TEXT("DCC.SummonFree <tube 1-4> [delay]: (dev) a free summon."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Tube = FMath::Clamp(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1, 1, ADCCArcadeLobby::TubeCount) - 1;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Tube](UWorld* W)
		{
			ADCCCharacterBase* Me = LocalCrawler(W);
			APlayerController* PC = W->GetFirstPlayerController();
			if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
			{
				if (Hud->IsSummonPanelOpen()) { Hud->ToggleSummonPanel(Tube); }
			}
			if (Me && Me->Wallet) { Me->Wallet->DoSummon(uint8(Tube), true); }
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevSummonTenFree(TEXT("DCC.SummonTenFree"), TEXT("DCC.SummonTenFree <tube 1-4> [delay]: (dev) a free ten-pull."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Tube = FMath::Clamp(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1, 1, ADCCArcadeLobby::TubeCount) - 1;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Tube](UWorld* W)
		{
			ADCCCharacterBase* Me = LocalCrawler(W);
			APlayerController* PC = W->GetFirstPlayerController();
			if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
			{
				if (Hud->IsSummonPanelOpen() && !Hud->IsTenPickOpen()) { Hud->ToggleSummonPanel(Tube); }
			}
			if (Me && Me->Wallet) { Me->Wallet->DoSummonTen(uint8(Tube), true); }
		});
	}));

// DCC.Equip <Row> [delay]: (dev) wear a gear row. DCC.Hit <BoxName> [delay]: (dev) press a canvas button by name.
static FAutoConsoleCommandWithWorldAndArgs GDevEquip(TEXT("DCC.Equip"), TEXT("DCC.Equip <RowName> [delay]: (dev) equip a gear row on the local crawler."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1) { return; }
		const FString Id = Args[0];
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Id](UWorld* W)
		{
			if (ADCCCharacterBase* Crawler = LocalCrawler(W)) { Crawler->DCCEquip(Id); }
		});
	}));

// DCC.Mountain press|skip <s>|gate <0-2> [delay]: (dev) the Mountain's eruption (needs ?Mountain=1). press: the local
// crawler presses the Big Red Button. skip: the eruption clock jumps on. gate: stand on a door (0 Adit, 1 High Camp, 2 Upper).
static FAutoConsoleCommandWithWorldAndArgs GDevMountain(TEXT("DCC.Mountain"), TEXT("DCC.Mountain press|skip <s>|gate <0-2>|mine <gate*10+spot>|crew <0-2>|use|talk <0-2>|clear <gate>|cage|cageskip <s>|points <n> [delay]: (dev) the Mountain's eruption and mine."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const FString What = Args.Num() > 0 ? Args[0].ToLower() : FString(TEXT("press"));
		const float Value = Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f;
		const float Delay = What == TEXT("press") ? (Args.Num() > 1 ? Value : 0.0f) : (Args.Num() > 2 ? FCString::Atof(*Args[2]) : 0.0f);
		After(World, Delay, [What, Value](UWorld* W)
		{
			ADCCArcadeClimb* Arena = nullptr;
			for (TActorIterator<ADCCArcadeClimb> It(W); It; ++It) { Arena = *It; }
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			ADCCCharacterBase* C = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			if (!Arena || !PC)
			{
				return;
			}
			if (What == TEXT("press"))
			{
				Arena->PressButton(PC->PlayerState, PC->PlayerState ? PC->PlayerState->GetPlayerName() : FString(TEXT("Someone")));
			}
			else if (What == TEXT("skip"))
			{
				Arena->DebugSkipEruption(Value);
			}
			else if (What == TEXT("summit") && C)
			{
				// On the elevator car at the shaft's mouth.
				C->ForceReleaseClimb();
				C->TeleportTo(Arena->GetActorLocation() + FVector(0, 0, Arena->DebugTopZ() + 120.0f), C->GetActorRotation(), false, true);
			}
			else if (What == TEXT("npc") && C)
			{
				// Face one of Fort Tiner's people from 1.5 m away (0 Dusty, 1 MaOre, 2 Gus, 3 Bea).
				int32 n = 0;
				for (TActorIterator<ADCCFortTinerNPC> It(W); It; ++It, ++n)
				{
					if (n != FMath::Clamp(int32(Value), 0, 3)) { continue; }
					const FVector At = It->GetActorLocation() + It->GetActorForwardVector() * 150.0f;
					const FRotator Face = (It->GetActorLocation() - At).Rotation();
					C->TeleportTo(FVector(At.X, At.Y, It->GetActorLocation().Z), FRotator(0, Face.Yaw, 0), false, true);
					PC->SetControlRotation(FRotator(-5.0f, Face.Yaw, 0.0f));
					break;
				}
			}
			else if (What == TEXT("mine") && C)
			{
				// Inside a mine corridor: the value is gate * 10 + spot (spot 0 the mouth, 1-4 a level, 9 the cage stop).
				const FTransform Spot = Arena->DebugMineSpot(int32(Value) / 10, int32(Value) % 10);
				C->ForceReleaseClimb();
				C->ForgetFall(3.0); // a teleport is not a fall
				C->TeleportTo(Spot.GetLocation(), FRotator(0.0f, Spot.Rotator().Yaw, 0.0f), false, true);
				PC->SetControlRotation(FRotator(-8.0f, Spot.Rotator().Yaw, 0.0f));
			}
			else if (What == TEXT("crew"))
			{
				Arena->DebugMineCrew(int32(Value) % 10, int32(Value) / 10); // a crew takes that gate's stop now: <size*10 + gate>, size 0 random
			}
			else if (What == TEXT("use") && C)
			{
				if (Arena->CanUse(C)) { Arena->Use(C); } // E, for a test run
			}
			else if (What == TEXT("cage"))
			{
				Arena->DebugStartCage(); // the cage starts now, as if somebody stood in it at the summit
			}
			else if (What == TEXT("cageskip"))
			{
				Arena->DebugSkipCage(Value); // move the cage's clock on
			}
			else if (What == TEXT("points") && C)
			{
				Arena->DebugGivePoints(C, int32(Value));
			}
			else if (What == TEXT("center") && C)
			{
				Arena->DebugCenter(C, int32(Value)); // down the stairs and start the Resinator fight; the value picks a dev spot 0-3
			}
			else if (What == TEXT("box") && C && C->Inventory)
			{
				// Give a loot box by tier index (1 Bronze .. 6 Celestial, 7 Brawler .. 13 Walker kit); 0 gives your own class kit.
				const EDCCLootBoxTier Tier = Value < 0.5f ? DCCStarterKits::BoxFor(C) : static_cast<EDCCLootBoxTier>(FMath::Clamp(int32(Value), 1, int32(EDCCLootBoxTier::MAX) - 1));
				C->Inventory->GrantLootBox(Tier, 1);
			}
			else if (What == TEXT("openbox") && C && C->Inventory)
			{
				// Open one box of that tier now (the same path as the menu). 0 is your own class kit.
				const EDCCLootBoxTier Tier = Value < 0.5f ? DCCStarterKits::BoxFor(C) : static_cast<EDCCLootBoxTier>(FMath::Clamp(int32(Value), 1, int32(EDCCLootBoxTier::MAX) - 1));
				// Straight to the table, so it works outside a Safe Room too, and the result goes to the log.
				FDCCOpenedLootBoxResult Opened;
				const bool bOk = C->Inventory->TryOpenLootBox(Tier, C->GetActorLocation(), Opened, C);
				FString Gear;
				for (const FDCCRolledLoot& Loot : Opened.Items)
				{
					Gear += (Loot.EquipmentItemId.IsNone() ? FString::Printf(TEXT("%dg"), Loot.Gold) : Loot.EquipmentItemId.ToString()) + TEXT(", ");
				}
				FString Blessings;
				for (const FDCCBoonDef& Boon : Opened.Boons)
				{
					Blessings += Boon.DisplayName.ToString() + TEXT(", ");
				}
				UE_LOG(LogTemp, Log, TEXT("[DCC Mountain] dev rolled %s (%s): %s | boons: %s"), *StaticEnum<EDCCLootBoxTier>()->GetNameStringByValue(int64(Tier)),
					bOk ? TEXT("ok") : TEXT("refused"), *Gear, *Blessings);
			}
			else if (What == TEXT("perc") && C && C->Skills)
			{
				// Notice N made-up places, to watch Perception train.
				for (int32 i = 0; i < int32(Value); ++i)
				{
					C->Skills->NoticePlace(FName(*FString::Printf(TEXT("dev_place_%d"), C->Skills->SeenPlaces.Num())), FString());
				}
			}
			else if (What == TEXT("safedoor") && C)
			{
				Arena->DebugGoToSafeDoor(C, int32(Value));
			}
			else if (What == TEXT("steal") && C && C->Equipment)
			{
				// Lift the main-hand item of the nearest rival (or ally with a look) in reach, as the STEAL button would.
				ADCCEnemyCharacter* Mark = nullptr;
				float Best = 450.0f;
				for (TActorIterator<ADCCEnemyCharacter> It(W); It; ++It)
				{
					const float D = FVector::Dist(It->GetActorLocation(), C->GetActorLocation());
					if (It->RivalLookCode > 0 && D < Best) { Best = D; Mark = *It; }
				}
				if (Mark && Mark->Equipment)
				{
					const FName Item = Mark->Equipment->GetEquippedId(EDCCEquipmentSlot::MainHand);
					UE_LOG(LogTemp, Log, TEXT("[DCC Web] dev steal of %s from %s"), *Item.ToString(), *Mark->DisplayName.ToString().Replace(TEXT("\n"), TEXT(" / ")));
					C->RequestSteal(Mark, Item);
				}
			}
			else if (What == TEXT("tprival") && C)
			{
				// Stand 220 units in front of rival number Value (in the order they were spawned), to talk, trade or be shot.
				int32 Seen = 0;
				for (TActorIterator<ADCCEnemyCharacter> It(W); It; ++It)
				{
					if (It->RivalLookCode > 0 && Seen++ == int32(Value))
					{
						// The rival faces the rock, so "in front of the person" is behind them: out in the open, looking at them.
						C->SetActorLocation(It->GetActorLocation() - It->GetActorForwardVector() * 220.0f);
						C->SetActorRotation(FRotator(0.0f, It->GetActorForwardVector().Rotation().Yaw, 0.0f));
						UE_LOG(LogTemp, Log, TEXT("[DCC Mountain] dev: stood in front of rival %d (%s)"), int32(Value), *It->DisplayName.ToString().Replace(TEXT("\n"), TEXT(" / ")));
						break;
					}
				}
			}
			else if (What == TEXT("meet") && C)
			{
				// One crawler 200 units ahead, with the conversation already open on them: for testing Ask, Trade and the
				// Crawlers page without a rock to climb. Value = the seed (default 5).
				const FVector Fwd = C->GetActorForwardVector().GetSafeNormal2D();
				const FVector Spot = C->GetActorLocation() + Fwd * 200.0f;
				const FTransform Where(FRotator(0.0f, (-Fwd).Rotation().Yaw, 0.0f), Spot);
				ADCCEnemyCharacter* Body = W->SpawnActorDeferred<ADCCEnemyCharacter>(ADCCAlly_Vaughn::StaticClass(), Where, nullptr, nullptr,
					ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				if (Body)
				{
					const int32 Seed = Value > 0 ? int32(Value) : 5;
					Body->bIsAlly = true;
					Body->DisplayName = FText::FromString(TEXT("Ives\nCALL SIGN"));
					Body->FinishSpawning(Where);
					Body->SetRivalLook(Seed, 2);
					if (C->Skills)
					{
						C->Skills->MeetCrawler(Body->RivalLookCode, TEXT("Ives"), TEXT("the test stage"));
					}
					C->OpenChat(Body);
				}
			}
			else if (What == TEXT("lookat") && C)
			{
				// One rival in front of a camera of its own, for judging a body up close. Value = the camera angle in degrees
				// round the rival (0 front, 90 its left, 180 back). The body comes from dcc.RivalForceBody.
				const FVector Fwd = C->GetActorForwardVector().GetSafeNormal2D();
				const FVector Spot = C->GetActorLocation() + Fwd * 450.0f;
				const FTransform Where(FRotator(0.0f, (-Fwd).Rotation().Yaw, 0.0f), Spot);
				ADCCEnemyCharacter* Body = W->SpawnActorDeferred<ADCCEnemyCharacter>(ADCCAlly_Vaughn::StaticClass(), Where, nullptr, nullptr,
					ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				if (Body)
				{
					Body->bIsAlly = true;
					Body->DisplayName = FText::GetEmpty();
					Body->FinishSpawning(Where);
					Body->SetRivalLook(3, 1);
					const FVector Facing = Body->GetActorForwardVector().GetSafeNormal2D();
					// The first angle round the rival (from the asked one) where the camera has clear air and a clear view.
					FVector CamAt = Spot + Facing * 330.0f + FVector(0.0f, 0.0f, 20.0f);
					for (int32 Try = 0; Try < 12; ++Try)
					{
						const FVector Around = Facing.RotateAngleAxis(Value + 30.0f * Try, FVector::UpVector);
						const FVector Candidate = Spot + Around * 330.0f + FVector(0.0f, 0.0f, 20.0f);
						FHitResult Hit;
						const bool bBlocked = W->LineTraceSingleByChannel(Hit, Spot + FVector(0, 0, 20.0f), Candidate, ECC_Visibility)
							|| W->OverlapBlockingTestByChannel(Candidate, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(45.0f));
						if (!bBlocked)
						{
							CamAt = Candidate;
							UE_LOG(LogTemp, Log, TEXT("[DCC Mountain] lookat camera at %.0f degrees"), Value + 30.0f * Try);
							break;
						}
					}
					FActorSpawnParameters Params;
					ACameraActor* Cam = W->SpawnActor<ACameraActor>(CamAt, (Spot + FVector(0, 0, -10.0f) - CamAt).Rotation(), Params);
					if (Cam)
					{
						PC->SetViewTarget(Cam);
					}
				}
			}
			else if (What == TEXT("parade") && C)
			{
				// A line of rivals in front of you, seeds 1..N, for looking at the procedural looks. Value = how many (default 12);
				// the class cycles 0-6 so every kit shows.
				const int32 Count = Value > 0.5f ? FMath::Clamp(int32(Value), 1, 40) : 12;
				const bool bShowcase = Value > 0.5f && Value < 8.5f; // 1-8: a tight row close to the camera, and your own body hidden
				if (bShowcase && C->GetMesh())
				{
					C->GetMesh()->SetVisibility(false, true);
				}
				const FVector Fwd = C->GetActorForwardVector().GetSafeNormal2D();
				const FVector Side = FVector::CrossProduct(FVector::UpVector, Fwd);
				for (int32 i = 0; i < Count; ++i)
				{
					const FVector At = bShowcase ? C->GetActorLocation() + Fwd * 650.0f + Side * (330.0f + float(i) * 150.0f)
						: C->GetActorLocation() + Fwd * (700.0f + 300.0f * (i / 8)) + Side * (float(i % 8) - 3.5f) * 260.0f;
					const FTransform Where(FRotator(0.0f, (-Fwd).Rotation().Yaw, 0.0f), At);
					ADCCEnemyCharacter* Body = W->SpawnActorDeferred<ADCCEnemyCharacter>(ADCCAlly_Vaughn::StaticClass(), Where, nullptr, nullptr,
						ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
					if (!Body)
					{
						continue;
					}
					Body->bIsAlly = true;
					const FString Nick = DCCRivalLook::NameFor(i + 1);
					Body->DisplayName = FText::FromString(Nick);
					Body->FinishSpawning(Where);
					Body->SetRivalLook(i + 1, i % DCCRivalLook::ClassCount);
				}
			}
			else if (What == TEXT("lavaskip"))
			{
				Arena->DebugCenterLava(Value); // the Center's lava clock jumps on by this many seconds
			}
			else if (What == TEXT("channel"))
			{
				Arena->DebugCenterChannel(); // the Resinator channels at the next tick
			}
			else if (What == TEXT("bosshit"))
			{
				Arena->DebugCenterHurt(int32(Value) % 1000, uint8(int32(Value) / 1000)); // <type*1000 + amount>: type 0 physical, 1 fire, 2 cold, 7 blunt, 8 pierce
			}
			else if (What == TEXT("brief") && C)
			{
				Arena->DebugCenterBrief(C);
			}
			else if (What == TEXT("down") && C && C->Stats)
			{
				C->Stats->ApplyDamage(99999); // knock this crawler down (0 HP, rolling death saves), as lava or a fall would
			}
			else if (What == TEXT("clear"))
			{
				Arena->DebugClearMineFoes(int32(Value)); // that corridor's monsters gone, for testing the cage
			}
			else if (What == TEXT("talk") && C)
			{
				Arena->MineTalk(C, uint8(Value)); // a talk panel button: 0 intimidate, 1 persuade, 2 bribe
			}
			else if (What == TEXT("gate") && C)
			{
				C->ForceReleaseClimb();
				C->ForgetFall(3.0);
				C->TeleportTo(Arena->DebugGatePad(FMath::Clamp(int32(Value), 0, 2)) + FVector(0, 0, 120), C->GetActorRotation(), false, true);
			}
			UE_LOG(LogTemp, Display, TEXT("[DCC Mountain] dev %s %.0f"), *What, Value);
		});
	}));

// DCC.FaceHiss [delay] [clip]: (dev) stand in front of the Den's talk-show host, facing him (to check his body). With a
// clip name from Shared/AnimsFixed (e.g. A_DCC_DW_Walking), he plays it on a loop.
static FAutoConsoleCommandWithWorldAndArgs GDevFaceHiss(TEXT("DCC.FaceHiss"), TEXT("DCC.FaceHiss [delay] [clip]: (dev) stand in front of Hiss Cranson."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const FString Clip = Args.Num() > 1 ? Args[1] : FString();
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [Clip](UWorld* W)
		{
			if (!Clip.IsEmpty())
			{
				for (TActorIterator<ADCCTalkShowHost> It(W); It; ++It)
				{
					if (USkeletalMeshComponent* Body = It->FindComponentByClass<USkeletalMeshComponent>())
					{
						if (UAnimationAsset* Anim = LoadObject<UAnimationAsset>(nullptr, *FString::Printf(TEXT("/Game/DCC/Characters/Shared/AnimsFixed/%s.%s"), *Clip, *Clip)))
						{
							Body->PlayAnimation(Anim, true);
						}
					}
				}
			}
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			ADCCCharacterBase* C = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			for (TActorIterator<ADCCTalkShowHost> It(W); It && C; ++It)
			{
				// In front and off to one side, so the camera behind you sees him past your shoulder.
				const FVector Front = It->GetActorLocation() + It->GetActorForwardVector() * 320.0f + It->GetActorRightVector() * 170.0f;
				const FRotator Face = (It->GetActorLocation() - Front).Rotation();
				C->TeleportTo(Front + FVector(0, 0, 20), FRotator(0, Face.Yaw, 0), false, true);
				PC->SetControlRotation(FRotator(-6.0f, Face.Yaw - 22.0f, 0.0f)); // he sits beside you on screen, not behind you
				break;
			}
		});
	}));

// DCC.TalkHiss [delay]: (dev) press Talk on the Den's talk-show host (with his "!" up, that starts BOYTHROB).
static FAutoConsoleCommandWithWorldAndArgs GDevTalkHiss(TEXT("DCC.TalkHiss"), TEXT("DCC.TalkHiss [delay]: (dev) talk to Hiss Cranson."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [](UWorld* W)
		{
			for (TActorIterator<ADCCTalkShowHost> It(W); It; ++It)
			{
				It->PlayerTalk();
			}
		});
	}));

// DCC.FiveOneReset: (dev) forget that BOYTHROB happened (every crawler's FiveOneShown back to 0), so Hiss's "!" can come back.
// Test runs play as Zoe and write her real profile.
static FAutoConsoleCommandWithWorld GDevFiveOneReset(TEXT("DCC.FiveOneReset"), TEXT("DCC.FiveOneReset: (dev) Hiss's Five One event can happen again."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		for (const FName& Crawler : DCCSession::Roster())
		{
			DCCProfile::SetForKey(Crawler.ToString(), TEXT("Arcade"), TEXT("FiveOneShown"), 0.0f);
		}
		UE_LOG(LogTemp, Log, TEXT("[DCC FiveOne] reset: the event can happen again"));
	}));

// DCC.DumpSkills: (dev) every skill the local crawler could know (the table plus the class spell book) to
// Saved/DCCSkills.csv, for the skills audit (Docs/skills-audit.md).
static FAutoConsoleCommandWithWorldAndArgs GDevDumpSkills(TEXT("DCC.DumpSkills"), TEXT("DCC.DumpSkills [delay]: (dev) write every skill to Saved/DCCSkills.csv."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [](UWorld* W)
		{
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			ADCCCharacterBase* C = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			if (!C || !C->Skills)
			{
				return;
			}
			TArray<FName> Ids;
			if (C->Skills->SkillTable)
			{
				Ids = C->Skills->SkillTable->GetRowNames();
			}
			for (const FDCCSkillDef& Spell : DCCSpellBook::All())
			{
				Ids.AddUnique(Spell.SkillId);
			}
			FString Out = TEXT("SkillId,DisplayName,Archetype,Targeting,Ability,Mana,Cooldown,PowerDie,EffectTag,Passive,Untrained,FromTable\n");
			for (const FName& Id : Ids)
			{
				FDCCSkillDef D;
				if (!C->Skills->FindSkill(Id, D))
				{
					continue;
				}
				const bool bTable = C->Skills->SkillTable && C->Skills->SkillTable->FindRowUnchecked(Id) != nullptr;
				Out += FString::Printf(TEXT("%s,\"%s\",%s,%s,%s,%d,%.1f,%d,%s,%d,%d,%d\n"), *Id.ToString(), *D.DisplayName.ToString().Replace(TEXT("\""), TEXT("'")),
					*UEnum::GetValueAsName(D.Archetype).ToString(), *UEnum::GetValueAsName(D.Targeting).ToString(), *UEnum::GetValueAsName(D.CastingAbility).ToString(),
					D.ManaCost, D.CooldownSeconds, D.PowerDie, *D.EffectTag.ToString(), D.bIsPassive ? 1 : 0, D.bCanAttemptUntrained ? 1 : 0, bTable ? 1 : 0);
			}
			const FString Path = FPaths::ProjectSavedDir() / TEXT("DCCSkills.csv");
			FFileHelper::SaveStringToFile(Out, *Path);
			UE_LOG(LogTemp, Display, TEXT("[DCC DumpSkills] %d skills to %s"), Ids.Num(), *Path);
		});
	}));

// DCC.SkillCard <SkillId> [delay]: (dev) open the SKILLS page on one skill's card (the Slate menu ignores DCC.ClickAt).
static FAutoConsoleCommandWithWorldAndArgs GDevSkillCard(TEXT("DCC.SkillCard"), TEXT("DCC.SkillCard <SkillId> [delay]: (dev) open SKILLS on a skill."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const FName Skill = Args.Num() > 0 ? FName(*Args[0]) : FName(TEXT("Climbing"));
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Skill](UWorld* W)
		{
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
			{
				Hud->OpenMenuTab(EDCCMenuTab::Skills);
			}
			for (TObjectIterator<UDCCCharacterSheetWidget> It; It; ++It)
			{
				if (It->GetWorld() == W)
				{
					It->SelectSkill(Skill);
				}
			}
		});
	}));

// DCC.ClickAt <x> <y> [delay]: (dev) a left click at a canvas position, through the same hit test the mouse uses.
static FAutoConsoleCommandWithWorldAndArgs GDevClickAt(TEXT("DCC.ClickAt"), TEXT("DCC.ClickAt <x> <y> [delay]: (dev) click the canvas at x,y."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 2) { return; }
		const FVector2D At(FCString::Atof(*Args[0]), FCString::Atof(*Args[1]));
		After(World, Args.Num() > 2 ? FCString::Atof(*Args[2]) : 0.0f, [At](UWorld* W)
		{
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			if (AHUD* Hud = PC ? PC->GetHUD() : nullptr)
			{
				UE_LOG(LogTemp, Log, TEXT("[DCC ClickAt] %s, any box there: %d"), *At.ToString(), Hud->AnyCurrentHitBoxHits() ? 1 : 0);
				Hud->UpdateHitBoxCandidates(TArray<FVector2D>{ At });
				Hud->UpdateAndDispatchHitBoxClickEvents(At, IE_Pressed);
				Hud->UpdateAndDispatchHitBoxClickEvents(At, IE_Released);
			}
		});
	}));

// DCC.TrySkin <SkinId> [delay]: (dev) wear a damage skin for this session only. Nothing is bought or saved.
static FAutoConsoleCommandWithWorldAndArgs GDevTrySkin(TEXT("DCC.TrySkin"), TEXT("DCC.TrySkin <SkinId> [delay]: (dev) wear a damage skin, unsaved."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1) { return; }
		const FName Id(*Args[0]);
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Id](UWorld* W)
		{
			ADCCCharacterBase* Me = LocalCrawler(W);
			if (!Me || !Me->Wallet) { return; }
			Me->Wallet->Worn.RemoveAll([](const FDCCWornCosmetic& Each) { return Each.Slot == DCCCosmetics::Numbers; });
			FDCCWornCosmetic Entry;
			Entry.Slot = DCCCosmetics::Numbers;
			Entry.Id = Id;
			Me->Wallet->Worn.Add(Entry);
			UE_LOG(LogTemp, Log, TEXT("[DCC Skin] trying %s"), *Id.ToString());
		});
	}));

// DCC.ImportCompare [delay] [mesh A] [mesh B]: (dev, 2026-11-23) the same model imported two ways, side by side in front
// of you, with a neutral light: on the left the old road (a colour-only material), on the right Unreal's glTF importer
// with every PBR map (Tools/import_glb_pbr.py --compare).
static FAutoConsoleCommandWithWorldAndArgs GDevImportCompare(TEXT("DCC.ImportCompare"), TEXT("DCC.ImportCompare [delay] [old mesh] [new mesh]: (dev) old vs new import, side by side."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const FString OldPath = Args.Num() > 1 ? Args[1] : TEXT("/Game/DCC/ImportTest/Alchemist_OldWay/Meshy_AI_Character_output_OldWay.Meshy_AI_Character_output_OldWay") /* recreate with import_glb_pbr.py --compare */;
		const FString NewPath = Args.Num() > 2 ? Args[2] : TEXT("/Game/DCC/Characters/Cillinan/Meshy_AI_Character_output/SkeletalMeshes/Meshy_AI_Character_output.Meshy_AI_Character_output");
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [OldPath, NewPath](UWorld* W)
		{
			ADCCCharacterBase* Me = LocalCrawler(W);
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			if (!Me || !PC)
			{
				return;
			}
			const FRotator Facing(0.0f, PC->GetControlRotation().Yaw, 0.0f);
			const FVector Fwd = Facing.Vector();
			const FVector Right = FRotationMatrix(Facing).GetUnitAxis(EAxis::Y);
			const FVector Feet = Me->GetActorLocation() - FVector(0, 0, 90.0f) + Fwd * 330.0f;
			auto Place = [&](const FString& Path, float Side, const TCHAR* Label)
			{
				USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *Path);
				if (!Mesh)
				{
					UE_LOG(LogTemp, Warning, TEXT("[DCC ImportCompare] missing %s"), *Path);
					return;
				}
				const FVector At = Feet + Right * Side;
				ASkeletalMeshActor* Actor = W->SpawnActor<ASkeletalMeshActor>(At, Facing + FRotator(0.0f, 90.0f, 0.0f)); // glTF faces +Y
				if (Actor && Actor->GetSkeletalMeshComponent())
				{
					Actor->GetSkeletalMeshComponent()->SetSkeletalMesh(Mesh);
				}
				if (ATextRenderActor* Sign = W->SpawnActor<ATextRenderActor>(At + FVector(0, 0, 230.0f), Facing + FRotator(0.0f, 180.0f, 0.0f)))
				{
					Sign->GetTextRender()->SetText(FText::FromString(Label));
					Sign->GetTextRender()->SetHorizontalAlignment(EHTA_Center);
					Sign->GetTextRender()->SetWorldSize(22.0f);
					Sign->GetTextRender()->SetTextRenderColor(FColor(255, 230, 160));
				}
				UE_LOG(LogTemp, Log, TEXT("[DCC ImportCompare] %s: %s, bounds %s"), Label, *Mesh->GetName(), *Mesh->GetBounds().BoxExtent.ToString());
			};
			// Both to the right of you, so your own crawler does not stand in front of either.
			Place(OldPath, 120.0f, TEXT("OLD WAY: colour only"));
			Place(NewPath, 330.0f, TEXT("NEW: glTF, full PBR"));
			// A plain white key light over both, so the room's colours do not decide the comparison.
			if (APointLight* Key = W->SpawnActor<APointLight>(Feet + Fwd * -150.0f + FVector(0, 0, 320.0f), FRotator::ZeroRotator))
			{
				Key->PointLightComponent->SetIntensity(60000.0f);
				Key->PointLightComponent->SetAttenuationRadius(1400.0f);
				Key->PointLightComponent->SetLightColor(FLinearColor::White);
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevHit(TEXT("DCC.Hit"), TEXT("DCC.Hit <BoxName> [delay]: (dev) click a canvas hit box by name, e.g. Off|0."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1) { return; }
		const FString Box = Args[0];
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Box](UWorld* W)
		{
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
			{
				Hud->NotifyHitBoxClick(FName(*Box));
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevAchieve(TEXT("DCC.Achieve"), TEXT("DCC.Achieve [delay]: (dev) queue two achievement cards, one after the other."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [](UWorld* W)
		{
			ADCCCharacterBase* Crawler = LocalCrawler(W);
			UDCCAchievementComponent* Achievements = Crawler ? UDCCAchievementComponent::Find(Crawler) : nullptr;
			if (!Achievements)
			{
				UE_LOG(LogTemp, Warning, TEXT("[DCC Achieve] no component"));
				return;
			}
			Achievements->DebugAnnounce(TEXT("First Light"), 40, 0);
			Achievements->DebugAnnounce(TEXT("Still Standing"), 25, 2);
		});
	}));

// DCC.Style <Row|none> [delay]: (dev) equip, then swing, so the log names the style and the clip.
static FAutoConsoleCommandWithWorldAndArgs GDevStyle(TEXT("DCC.Style"), TEXT("DCC.Style <RowName|none> [delay]: (dev) equip and swing."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const FString Row = Args.Num() > 0 ? Args[0] : TEXT("none");
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Row](UWorld* W)
		{
			ADCCCharacterBase* Crawler = LocalCrawler(W);
			if (!Crawler)
			{
				UE_LOG(LogTemp, Warning, TEXT("[DCC Style] no crawler"));
				return;
			}
			if (Row.Equals(TEXT("none"), ESearchCase::IgnoreCase) || Row.Equals(TEXT("hands"), ESearchCase::IgnoreCase))
			{
				Crawler->DCCUnequipSlot(0);
			}
			else
			{
				Crawler->DCCEquip(Row);
			}
			const FName Id = (Row.Equals(TEXT("none"), ESearchCase::IgnoreCase) || Row.Equals(TEXT("hands"), ESearchCase::IgnoreCase))
				? NAME_None : FName(*Row);
			FString Path;
			float Rate = 1.0f;
			bool bBorrowed = false;
			const DCCAttackStyle::EStyle Style = DCCAttackStyle::FromId(Id);
			DCCAttackStyle::ClipFor(Style, Path, Rate, bBorrowed);
			UE_LOG(LogTemp, Log, TEXT("[DCC Style] ask %s -> %s rate %.2f %s"),
				*Row, DCCAttackStyle::Name(Style), Rate, bBorrowed ? TEXT("borrowed") : TEXT("own clip"));
			Crawler->DebugSwing();
		});
	}));

// DCC.Whisper <Name> <Text> [delay]: (dev) a private line, and open that friend's thread.
static FAutoConsoleCommandWithWorldAndArgs GDevWhisper(TEXT("DCC.Whisper"), TEXT("DCC.Whisper <Name> <Text> [delay]: (dev) send a whisper and open the thread."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const FString Name = Args.Num() > 0 ? Args[0] : TEXT("Scott");
		FString Text = Args.Num() > 1 ? Args[1] : TEXT("You up?");
		float Delay = 0.0f;
		if (Args.Num() > 2 && Args.Last().IsNumeric())
		{
			Delay = FCString::Atof(*Args.Last());
			Text.Empty();
			for (int32 i = 1; i < Args.Num() - 1; ++i)
			{
				if (!Text.IsEmpty()) { Text += TEXT(" "); }
				Text += Args[i];
			}
		}
		else if (Args.Num() > 2)
		{
			for (int32 i = 2; i < Args.Num(); ++i) { Text += TEXT(" "); Text += Args[i]; }
		}
		After(World, Delay, [Name, Text](UWorld* W)
		{
			ADCCCharacterBase* Crawler = LocalCrawler(W);
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr;
			if (Hud) { Hud->OpenSocialFriend(Name); }
			if (Crawler)
			{
				Crawler->Server_SendChatMessage(EDCCChatChannel::Whispers, Name, FText::FromString(Text));
				UE_LOG(LogTemp, Log, TEXT("[DCC Social] whisper to %s: %s"), *Name, *Text);
			}
		});
	}));

// DCC.RallyTrick <1-4> [delay]: (dev) queue a trick on the local truck. 1 front, 2 barrel, 3 back, 4 corkscrew.
static FAutoConsoleCommandWithWorldAndArgs GDevRallyTrick(TEXT("DCC.RallyTrick"), TEXT("DCC.RallyTrick <1-4> [delay]: (dev) queue an overhead trick."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const uint8 Move = static_cast<uint8>(FMath::Clamp(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1, 1, 20));
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Move](UWorld* W)
		{
			ADCCRover* Truck = nullptr;
			if (APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr)
			{
				Truck = Cast<ADCCRover>(PC->GetPawn());
			}
			if (!Truck)
			{
				for (TActorIterator<ADCCRover> It(W); It; ++It)
				{
					if (It->RallyTrick == 2)
					{
						Truck = *It;
						break;
					}
				}
			}
			if (!Truck)
			{
				UE_LOG(LogTemp, Warning, TEXT("[DCC Drive] trick button %d: no truck"), Move);
				return;
			}
			// The ring (2026-11-23): Move is how many presses to make, each on the beat. A 5th and later press is
			// deliberately late, so a test sees a miss too.
			struct FAuto { TWeakObjectPtr<ADCCRover> Truck; int32 Left = 0; int32 Done = 0; double LastBeat = 0.0; };
			TSharedRef<FAuto> State = MakeShared<FAuto>();
			State->Truck = Truck;
			State->Left = Move;
			TSharedRef<FTimerHandle> Handle = MakeShared<FTimerHandle>();
			W->GetTimerManager().SetTimer(*Handle, FTimerDelegate::CreateLambda([State, Handle, W]()
			{
				ADCCRover* T = State->Truck.Get();
				if (!T || State->Left <= 0)
				{
					W->GetTimerManager().ClearTimer(*Handle);
					return;
				}
				const double Clock = T->RallyClock();
				if (T->RallyBeatAt > 0.0 && T->RallyBeatAt != State->LastBeat && Clock >= T->RallyBeatAt - 0.01)
				{
					State->LastBeat = T->RallyBeatAt;
					T->Server_RallyPress(float(Clock - T->RallyBeatAt));
					--State->Left;
				}
			}), 0.01f, true);
			UE_LOG(LogTemp, Log, TEXT("[DCC Drive] auto-pressing %d beats"), Move);
		});
	}));

// DCC.RallyPose <struggle|flip|drop|road|ramp> [delay]: (dev) put a mark on the first truck.
static FAutoConsoleCommandWithWorldAndArgs GDevRallyPose(TEXT("DCC.RallyPose"), TEXT("DCC.RallyPose <struggle|flip|drop|road|ramp> [delay]: (dev) pose a tow."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const FString What = Args.Num() > 0 ? Args[0] : TEXT("flip");
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [What](UWorld* W)
		{
			for (TActorIterator<ADCCArcadeKart> It(W); It; ++It)
			{
				It->DebugPose(What);
				return;
			}
			UE_LOG(LogTemp, Warning, TEXT("[DCC Drive] pose %s: no rally"), *What);
		});
	}));

// DCC.GoTo <Game> [delay]: (dev) DCC.Arcade with a delay, for tests that travel mid-run (summoned allies following).
static FAutoConsoleCommandWithWorldAndArgs GDevGoTo(TEXT("DCC.GoTo"), TEXT("DCC.GoTo <Haunt|Climb|Kart|Neon|Gate|...> [delay]: (dev) travel to a game."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const FName Game = Args.Num() > 0 ? FName(*Args[0]) : NAME_None;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [Game](UWorld* W) { DCCArcade::Travel(W, Game); });
	}));

// DCC.Host [delay]: (dev) what HOST A PARTY does, from the place you are: open this game to others and list it with
// Epic Online Services when signed in (2026-11-25, for testing the EOS net driver and its IP fallback).
static FAutoConsoleCommandWithWorldAndArgs GDevHost(TEXT("DCC.Host"), TEXT("DCC.Host [delay]: (dev) host this game, as HOST A PARTY does."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [](UWorld* W)
		{
			FString Error;
			APlayerController* PC = W->GetFirstPlayerController();
			const bool bOk = DCCSession::StartHosting(W, PC, Error);
			UE_LOG(LogTemp, Log, TEXT("[DCC Host] %s %s"), bOk ? TEXT("hosting") : TEXT("failed:"), *Error);
			if (bOk)
			{
				DCCOnline::HostParty(DCCSession::GetPreferredCrawler().ToString());
			}
		});
	}));


// DCC.SlateClick <x> <y> [delay]: (dev) a real left click on the game window at a fraction of its client area (0-1), through
// Slate, so menu buttons can be pressed in a test run (2026-11-30: chasing "the unequip buttons don't do anything").
static FAutoConsoleCommandWithWorldAndArgs GDevSlateClick(TEXT("DCC.SlateClick"), TEXT("DCC.SlateClick <x 0-1> <y 0-1> [delay]: (dev) click the game window through Slate."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 2)
		{
			return;
		}
		const float FX = FCString::Atof(*Args[0]), FY = FCString::Atof(*Args[1]);
		// An optional fourth number: hover there this many seconds first, the way a hand does (tooltips open, the page ticks).
		const float Hover = Args.Num() > 3 ? FCString::Atof(*Args[3]) : 0.0f;
		const float Delay = Args.Num() > 2 ? FCString::Atof(*Args[2]) : 0.0f;
		if (Hover > 0.0f)
		{
			After(World, Delay, [FX, FY](UWorld* W)
			{
				UGameViewportClient* VC = W ? W->GetGameViewport() : nullptr;
				TSharedPtr<SWindow> Win = VC ? VC->GetWindow() : nullptr;
				if (Win.IsValid() && FSlateApplication::IsInitialized())
				{
					const FSlateRect R = Win->GetClientRectInScreen();
					const FVector2D Pos(R.Left + (R.Right - R.Left) * FX, R.Top + (R.Bottom - R.Top) * FY);
					FSlateApplication::Get().SetCursorPos(Pos);
					FSlateApplication::Get().ProcessMouseMoveEvent(FPointerEvent(0, Pos, Pos, TSet<FKey>(), EKeys::Invalid, 0.0f, FModifierKeysState()));
					UE_LOG(LogTemp, Log, TEXT("[DCC Dev] hovering at %.2f %.2f"), FX, FY);
				}
			});
		}
		After(World, Delay + Hover, [FX, FY](UWorld* W)
		{
			UGameViewportClient* VC = W ? W->GetGameViewport() : nullptr;
			TSharedPtr<SWindow> Win = VC ? VC->GetWindow() : nullptr;
			if (!Win.IsValid() || !FSlateApplication::IsInitialized())
			{
				return;
			}
			const FSlateRect R = Win->GetClientRectInScreen();
			const FVector2D Pos(R.Left + (R.Right - R.Left) * FX, R.Top + (R.Bottom - R.Top) * FY);
			FSlateApplication& App = FSlateApplication::Get();
			{
				// What is under the click, innermost last (diagnosing buttons that do not answer).
				const FWidgetPath Under = App.LocateWindowUnderMouse(Pos, App.GetInteractiveTopLevelWindows());
				FString Chain;
				for (int32 i = FMath::Max(0, Under.Widgets.Num() - 6); i < Under.Widgets.Num(); ++i)
				{
					Chain += Under.Widgets[i].Widget->GetTypeAsString() + TEXT(" > ");
				}
				UE_LOG(LogTemp, Log, TEXT("[DCC Dev] under the click: %s"), *Chain);
			}
			TSet<FKey> None;
			TSet<FKey> Held;
			Held.Add(EKeys::LeftMouseButton);
			App.ProcessMouseMoveEvent(FPointerEvent(0, Pos, Pos, None, EKeys::Invalid, 0.0f, FModifierKeysState()));
			const bool bDownHandled = App.ProcessMouseButtonDownEvent(nullptr, FPointerEvent(0, Pos, Pos, Held, EKeys::LeftMouseButton, 0.0f, FModifierKeysState()));
			const bool bCaptured = App.HasAnyMouseCaptor();
			const bool bUpHandled = App.ProcessMouseButtonUpEvent(FPointerEvent(0, Pos, Pos, None, EKeys::LeftMouseButton, 0.0f, FModifierKeysState()));
			UE_LOG(LogTemp, Log, TEXT("[DCC Dev] down %s, mouse captured after down: %s, up %s; viewport has mouse capture: %s, ignores input: %s, cursor shown: %s"),
				bDownHandled ? TEXT("handled") : TEXT("not handled"), bCaptured ? TEXT("yes") : TEXT("no"), bUpHandled ? TEXT("handled") : TEXT("not handled"),
				(VC->Viewport && VC->Viewport->HasMouseCapture()) ? TEXT("yes") : TEXT("no"), VC->IgnoreInput() ? TEXT("yes") : TEXT("no"),
				(W->GetFirstPlayerController() && W->GetFirstPlayerController()->bShowMouseCursor) ? TEXT("yes") : TEXT("no"));
			UE_LOG(LogTemp, Log, TEXT("[DCC Dev] Slate click at %.2f %.2f (%.0f, %.0f)"), FX, FY, Pos.X, Pos.Y);
		});
	}));


// DCC.Aim <0|1> [delay]: (dev) hold or let go of right mouse; closes the Tab menu first. DCC.Fire [delay]: a shot while aiming.
static FAutoConsoleCommandWithWorldAndArgs GDevAim(TEXT("DCC.Aim"), TEXT("DCC.Aim <0|1> [delay]: (dev) hold or release aim."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const bool bOn = Args.Num() > 0 ? FCString::Atoi(*Args[0]) != 0 : true;
		After(World, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.0f, [bOn](UWorld* W)
		{
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
			{
				if (Hud->IsMenuVisible()) { Hud->ToggleMenu(); }
			}
			if (ADCCCharacterBase* Crawler = LocalCrawler(W)) { Crawler->DevAim(bOn); }
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevFire(TEXT("DCC.Fire"), TEXT("DCC.Fire [delay]: (dev) fire while aiming."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		After(World, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.0f, [](UWorld* W)
		{
			if (ADCCCharacterBase* Crawler = LocalCrawler(W))
			{
				Crawler->DevFire();
				UE_LOG(LogTemp, Log, TEXT("[DCC Aim] fired: sight %d, settle %.2f"), Crawler->GetSightTier(), Crawler->GetAimSettle());
			}
		});
	}));

// Frame capture for any scene (2026-12-03, recording the Five One show: window capture cannot read this renderer). Run the game with
// -benchmark -fps=30 so every frame is 1/30 s of game time, then: DCC.CaptureFrames <dir> <frames>. Writes frame_00000.png ... and
// quits when done. The log line "[DCC Capture] start at <game seconds>" lets ffmpeg line a song up with the frames.
static FAutoConsoleCommandWithWorldAndArgs GDevCaptureFrames(TEXT("DCC.CaptureFrames"),
	TEXT("DCC.CaptureFrames <dir> <frames>: (dev) save every frame as a PNG (no HUD), then quit. Use with -benchmark -fps=30."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (!World || Args.Num() < 2)
		{
			return;
		}
		const FString Dir = Args[0];
		const int32 Frames = FMath::Max(1, FCString::Atoi(*Args[1]));
		TSharedRef<int32> Frame = MakeShared<int32>(0);
		TWeakObjectPtr<UWorld> WeakWorld = World;
		UE_LOG(LogTemp, Log, TEXT("[DCC Capture] start at %.4f, %d frames to %s"), World->GetTimeSeconds(), Frames, *Dir);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Dir, Frames, Frame, WeakWorld](float)
		{
			UWorld* W = WeakWorld.Get();
			if (!W)
			{
				return false;
			}
			if (*Frame >= Frames)
			{
				UE_LOG(LogTemp, Log, TEXT("[DCC Capture] done, %d frames"), *Frame);
				if (APlayerController* PC = W->GetFirstPlayerController())
				{
					PC->ConsoleCommand(TEXT("quit"));
				}
				return false;
			}
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s/frame_%05d.png"), *Dir, (*Frame)++), false, false);
			return true;
		}));
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevWarp(TEXT("DCC.Warp"),
	TEXT("DCC.Warp <x> <y> <z> [yaw] [delay]: (dev) put your crawler at a point relative to the arena (the Safe Room's suggestion box is -3400 1050 120)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 3)
		{
			return;
		}
		const FVector Rel(FCString::Atof(*Args[0]), FCString::Atof(*Args[1]), FCString::Atof(*Args[2]));
		const float Yaw = Args.Num() > 3 ? FCString::Atof(*Args[3]) : 90.0f;
		After(World, Args.Num() > 4 ? FCString::Atof(*Args[4]) : 0.0f, [Rel, Yaw](UWorld* W)
		{
			ADCCCharacterBase* Me = LocalCrawler(W);
			FVector Origin = FVector::ZeroVector;
			for (TActorIterator<ADCCArcadeArena> It(W); It; ++It)
			{
				Origin = It->GetActorLocation();
				break;
			}
			if (Me)
			{
				Me->TeleportTo(Origin + Rel, FRotator(0.0f, Yaw, 0.0f), false, true);
				if (APlayerController* PC = Cast<APlayerController>(Me->GetController()))
				{
					PC->SetControlRotation(FRotator(-10.0f, Yaw, 0.0f));
				}
				UE_LOG(LogTemp, Log, TEXT("[DCC Warp] %s"), *(Origin + Rel).ToCompactString());
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevRiftDuel(TEXT("DCC.RiftDuel"),
	TEXT("DCC.RiftDuel win <0 red|1 blue> [delay] | buy <index> [delay]: (dev) in Floor 2's lane duel, end the running game for a team, or rent kiosk item <index> for the first player."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const FString Verb = Args.Num() > 0 ? Args[0] : FString();
		const int32 N = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 0;
		After(World, Args.Num() > 2 ? FCString::Atof(*Args[2]) : 0.0f, [Verb, N](UWorld* W)
		{
			for (TActorIterator<ADCCRiftDuel> It(W); It; ++It)
			{
				if (Verb == TEXT("win"))
				{
					It->DevWin(N);
				}
				else if (Verb == TEXT("buy"))
				{
					APlayerController* PC = W->GetFirstPlayerController();
					It->Buy(PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr, N);
				}
			}
		});
	}));

static FAutoConsoleCommandWithWorldAndArgs GDevZophie(TEXT("DCC.Zophie"),
	TEXT("DCC.Zophie feed <fish> [delay]: (dev) in her lair, feed Zophie that many fish (enough fills her and befriends her)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const int32 Fish = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 1;
		After(World, Args.Num() > 2 ? FCString::Atof(*Args[2]) : 0.0f, [Fish](UWorld* W)
		{
			for (TActorIterator<ADCCZophieLair> It(W); It; ++It)
			{
				for (int32 i = 0; i < Fish; ++i)
				{
					It->Feed(It->Zophie, nullptr);
				}
			}
		});
	}));

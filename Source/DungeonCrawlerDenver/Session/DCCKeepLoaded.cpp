// Keep what the game loads mid-play, and load it ahead of time next visit (2026-12-08, the polish pass on guest lag).
//
// A lot of this game loads assets by path when it needs them: a swing loads its clip, a skill its effect, a menu its icons.
// That is a load from disk on the game thread, and nothing kept the result, so it could be thrown away at the next garbage
// collection and loaded again on the next swing (20 such loads followed "[DCC Swing] practice" in one night's log). On the
// host, every one of those stalls is a stall for every guest too.
//
// So every asset loaded that way is kept until the level ends, and logged once as "[DCC Preload] <package>". When the level
// ends, the list is added to Saved/Preload/<map>_<game>.txt, and the next arrival in the same game loads that list in the
// background before anyone swings. The corner line ("Getting ready") shows what this machine is still preparing.
#include "Session/DCCKeepLoaded.h"

#include "Arcade/DCCArcadeArena.h"
#include "ContentStreaming.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/CoreDelegates.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PipelineStateCache.h"
#include "ShaderPipelineCache.h"
#include "UObject/GCObject.h"
#include "UObject/Package.h"
#include "UObject/UObjectHash.h"

namespace DCCKeepLoaded
{
	// How long the corner line may show after an arrival, at most, and how long it waits before showing at all (streaming
	// requests take a moment to register, and a line that blinks for half a second is noise).
	static constexpr double MaxShowSeconds = 45.0;
	static constexpr double GraceSeconds = 1.5;
	// A few textures always want something as the camera moves; that is not "still loading".
	static constexpr int32 TexturesCountAsDone = 6;
	// A list that only ever grows is trimmed to this many lines (oldest first).
	static constexpr int32 MaxListLines = 600;

	class FHolder : public FGCObject
	{
	public:
		TArray<TObjectPtr<UObject>> Kept;
		TSet<FString> Logged;
		TArray<FString> Pending;

		// This level.
		TWeakObjectPtr<UWorld> World;
		uint32 Generation = 0;
		double ArrivedAt = 0.0;
		FString Key;            // Saved/Preload/<Key>.txt, decided once the game's arena is known
		TSet<FString> Seen;     // packages sync-loaded in this level
		int32 AsyncLeft = 0;    // learned packages still loading
		bool bCaughtUp = false;
		// Counted from play starting, not from the world appearing: an arena builds itself in one long first frame, and
		// nothing has asked to stream yet while it does (the first try read "caught up after 1.8 s" with nothing counted).
		double BegunAt = -1.0;
		int32 FramesSinceBegun = 0;
		double LastSavedAt = 0.0; // the list is also written every minute, so a crash or a forced quit still keeps it

		virtual void AddReferencedObjects(FReferenceCollector& Collector) override
		{
			Collector.AddReferencedObjects(Kept);
		}
		virtual FString GetReferencerName() const override
		{
			return TEXT("DCCKeepLoaded");
		}
	};

	static FHolder* Holder = nullptr;

	static FString ListPath(const FString& Key)
	{
		return FPaths::ProjectSavedDir() / TEXT("Preload") / (Key + TEXT(".txt"));
	}

	static void KeepPackage(UPackage* Package)
	{
		bool bMap = false;
		TArray<UObject*> Assets;
		ForEachObjectWithPackage(Package, [&](UObject* Object)
		{
			if (Object->IsA<UWorld>())
			{
				bMap = true;
			}
			else if (Object->IsAsset())
			{
				Assets.Add(Object);
			}
			return true;
		}, false);
		if (!bMap) // levels stream on their own terms
		{
			Holder->Kept.Append(Assets);
		}
	}

	static UWorld* CurrentGameWorld()
	{
		if (!GEngine)
		{
			return nullptr;
		}
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::Game && Context.World())
			{
				return Context.World();
			}
		}
		return nullptr;
	}

	// The key names the game, not only the map: every arcade game runs on the same empty Entry map.
	static FString KeyFor(UWorld* World)
	{
		FString Game = TEXT("Level");
		for (TActorIterator<ADCCArcadeArena> It(World); It; ++It)
		{
			Game = It->GetClass()->GetName();
			break;
		}
		FString Key = World->GetMapName() + TEXT("_") + Game;
		for (TCHAR& C : Key)
		{
			if (!FChar::IsAlnum(C) && C != TEXT('_'))
			{
				C = TEXT('_');
			}
		}
		return Key;
	}

	static void StartPreload()
	{
		TArray<FString> Lines;
		if (!FFileHelper::LoadFileToStringArray(Lines, *ListPath(Holder->Key)))
		{
			return;
		}
		const uint32 Generation = Holder->Generation;
		int32 Started = 0;
		for (const FString& Line : Lines)
		{
			const FString Name = Line.TrimStartAndEnd();
			if (!Name.StartsWith(TEXT("/Game/")))
			{
				continue;
			}
			if (UPackage* Already = FindPackage(nullptr, *Name))
			{
				KeepPackage(Already);
				continue;
			}
			++Holder->AsyncLeft;
			++Started;
			LoadPackageAsync(Name, FLoadPackageAsyncDelegate::CreateLambda(
				[Generation](const FName&, UPackage* Package, EAsyncLoadingResult::Type)
				{
					if (!Holder || Holder->Generation != Generation)
					{
						return; // the level it was for has gone
					}
					Holder->AsyncLeft = FMath::Max(0, Holder->AsyncLeft - 1);
					if (Package)
					{
						KeepPackage(Package);
					}
				}));
		}
		UE_LOG(LogTemp, Log, TEXT("[DCC Ready] %s: loading %d learned assets ahead of time"), *Holder->Key, Started);
	}

	// Adds this level's mid-play loads to its game's list.
	static void SaveList()
	{
		if (Holder->Key.IsEmpty() || Holder->Seen.IsEmpty())
		{
			return;
		}
		const FString Path = ListPath(Holder->Key);
		TArray<FString> Lines;
		FFileHelper::LoadFileToStringArray(Lines, *Path);
		const int32 Before = Lines.Num();
		for (const FString& Name : Holder->Seen)
		{
			Lines.AddUnique(Name);
		}
		if (Lines.Num() == Before)
		{
			return;
		}
		if (Lines.Num() > MaxListLines)
		{
			Lines.RemoveAt(0, Lines.Num() - MaxListLines);
		}
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
		FFileHelper::SaveStringArrayToFile(Lines, *Path);
		UE_LOG(LogTemp, Log, TEXT("[DCC Ready] %s: learned %d more assets (%d in the list)"), *Holder->Key, Lines.Num() - Before, Lines.Num());
	}

	int32 ShadersLeft()
	{
		return int32(FShaderPipelineCache::NumPrecompilesRemaining()) + int32(PipelineStateCache::NumActivePrecacheRequests());
	}

	int32 TexturesLeft()
	{
		// No texture streamer without a renderer (a -nullrhi test host): asking for one asserts.
		return IStreamingManager::Get().IsRenderAssetStreamingEnabled(EStreamableRenderAssetType::None)
			? int32(IStreamingManager::Get().GetRenderAssetStreamingManager().GetNumWantingResources()) : 0;
	}

	int32 AssetsLeft()
	{
		return Holder ? Holder->AsyncLeft : 0;
	}

	FString ReadyLine(UWorld* World)
	{
		if (!Holder || !World || Holder->World.Get() != World || Holder->bCaughtUp || Holder->BegunAt < 0.0
			|| Holder->FramesSinceBegun < 30 || FPlatformTime::Seconds() - Holder->BegunAt < GraceSeconds)
		{
			return FString();
		}
		TArray<FString> Parts;
		if (const int32 S = ShadersLeft())
		{
			Parts.Add(FString::Printf(TEXT("shaders %d"), S));
		}
		const int32 T = TexturesLeft();
		if (T > TexturesCountAsDone)
		{
			Parts.Add(FString::Printf(TEXT("textures %d"), T));
		}
		if (const int32 A = AssetsLeft())
		{
			Parts.Add(FString::Printf(TEXT("assets %d"), A));
		}
		return Parts.IsEmpty() ? FString() : TEXT("Getting ready:  ") + FString::Join(Parts, TEXT("   "));
	}

	static bool Tick(float)
	{
		if (!Holder)
		{
			return true;
		}
		const double Now = FPlatformTime::Seconds();

		// A new level: start over.
		UWorld* World = CurrentGameWorld();
		if (World != Holder->World.Get())
		{
			Holder->World = World;
			++Holder->Generation;
			Holder->ArrivedAt = Now;
			Holder->Key.Reset();
			Holder->Seen.Reset();
			Holder->AsyncLeft = 0;
			Holder->bCaughtUp = false;
			Holder->BegunAt = -1.0;
			Holder->FramesSinceBegun = 0;
		}
		if (World && World->HasBegunPlay())
		{
			if (Holder->BegunAt < 0.0)
			{
				Holder->BegunAt = Now;
			}
			++Holder->FramesSinceBegun;
		}

		// Name the game once its arena has turned up (or after a few seconds, for a level that has none), then load what it
		// needed last time.
		if (World && Holder->Key.IsEmpty() && World->HasBegunPlay())
		{
			bool bArena = false;
			for (TActorIterator<ADCCArcadeArena> It(World); It; ++It)
			{
				bArena = true;
				break;
			}
			if (bArena || Now - Holder->ArrivedAt > 6.0)
			{
				Holder->Key = KeyFor(World);
				StartPreload();
			}
		}

		// Caught up: everything at once, or out of time. Either way the line stays hidden until the next level.
		if (World && !Holder->bCaughtUp && Holder->BegunAt >= 0.0 && Holder->FramesSinceBegun >= 30 && Now - Holder->BegunAt > GraceSeconds)
		{
			const int32 S = ShadersLeft(), T = TexturesLeft(), A = AssetsLeft();
			const bool bDone = S == 0 && T <= TexturesCountAsDone && A == 0;
			if (bDone || Now - Holder->BegunAt > MaxShowSeconds)
			{
				Holder->bCaughtUp = true;
				UE_LOG(LogTemp, Log, TEXT("[DCC Ready] %s after %.1f s (shaders %d, textures %d, assets %d)"),
					bDone ? TEXT("caught up") : TEXT("stopped waiting"), Now - Holder->ArrivedAt, S, T, A);
			}
		}

		if (!Holder->Key.IsEmpty() && Now - Holder->LastSavedAt > 60.0)
		{
			Holder->LastSavedAt = Now;
			SaveList();
		}

		// Mid-play loads (the delegate fires before the load, so the package is looked up here, on the next tick).
		if (!Holder->Pending.IsEmpty())
		{
			TArray<FString> Names = MoveTemp(Holder->Pending);
			Holder->Pending.Reset();
			for (const FString& Name : Names)
			{
				UPackage* Package = FindPackage(nullptr, *Name);
				if (!Package)
				{
					continue; // a path that does not exist (a missing icon): nothing to keep
				}
				bool bMap = false;
				ForEachObjectWithPackage(Package, [&](UObject* Object)
				{
					bMap |= Object->IsA<UWorld>();
					return !bMap;
				}, false);
				if (bMap)
				{
					continue;
				}
				KeepPackage(Package);
				Holder->Seen.Add(Name);
				if (!Holder->Logged.Contains(Name))
				{
					Holder->Logged.Add(Name);
					UE_LOG(LogTemp, Log, TEXT("[DCC Preload] %s"), *Name);
				}
			}
		}
		return true;
	}

	static FDelayedAutoRegisterHelper GStart(EDelayedRegisterRunPhase::EndOfEngineInit, []()
	{
		if (IsRunningCommandlet() || IsRunningDedicatedServer() || GIsEditor)
		{
			return;
		}
		Holder = new FHolder();
		FCoreDelegates::OnSyncLoadPackage.AddLambda([](const FString& Name)
		{
			if (Holder && Name.StartsWith(TEXT("/Game/")))
			{
				Holder->Pending.Add(Name);
			}
		});
		// Write down what this level needed and let go of it, so a long night does not keep every set it ever visited.
		FWorldDelegates::OnWorldCleanup.AddLambda([](UWorld* World, bool, bool)
		{
			if (Holder && World && World->IsGameWorld() && World == Holder->World.Get())
			{
				SaveList();
				Holder->Kept.Reset();
				Holder->Seen.Reset();
			}
		});
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick));
	});
}

#include "Session/DCCHold.h"

#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"

namespace
{
	bool GHeld = false;
	TArray<FString> GDropped;

	bool IsHere(const UWorld* World, const FString& Name)
	{
		const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
		if (!GameState)
		{
			return false;
		}
		for (const APlayerState* State : GameState->PlayerArray)
		{
			if (State && State->GetPlayerName().Equals(Name, ESearchCase::IgnoreCase))
			{
				return true;
			}
		}
		return false;
	}
}

namespace DCCHold
{
	bool Hold(UWorld* World)
	{
		AGameModeBase* Mode = World ? World->GetAuthGameMode() : nullptr;
		APlayerController* Host = World ? World->GetFirstPlayerController() : nullptr;
		if (!Mode || !Host || !Host->IsLocalController())
		{
			return false;
		}
		GHeld = true;
		// The unpause check asks us, so only Resume lifts it.
		if (!Mode->SetPause(Host, FCanUnpause::CreateLambda([]() { return !GHeld; })))
		{
			GHeld = false;
			UE_LOG(LogTemp, Warning, TEXT("[DCC Hold] the game refused to pause"));
			return false;
		}
		UE_LOG(LogTemp, Log, TEXT("[DCC Hold] held by the host (%d missing)"), StillMissing(World).Num());
		return true;
	}

	void Resume(UWorld* World)
	{
		GHeld = false;
		GDropped.Reset();
		if (AGameModeBase* Mode = World ? World->GetAuthGameMode() : nullptr)
		{
			Mode->ClearPause();
		}
		UE_LOG(LogTemp, Log, TEXT("[DCC Hold] resumed"));
	}

	bool IsHeld(const UWorld* World)
	{
		const AWorldSettings* Settings = World ? World->GetWorldSettings() : nullptr;
		return Settings && Settings->GetPauserPlayerState() != nullptr;
	}

	void NoteLeft(const UWorld* World, const FString& Name)
	{
		if (!World || World->GetNetMode() != NM_ListenServer || Name.IsEmpty())
		{
			return;
		}
		GDropped.Remove(Name);
		GDropped.Add(Name);
		UE_LOG(LogTemp, Log, TEXT("[DCC Hold] %s left"), *Name);
	}

	TArray<FString> StillMissing(const UWorld* World)
	{
		TArray<FString> Out;
		for (const FString& Name : GDropped)
		{
			if (!IsHere(World, Name))
			{
				Out.Add(Name);
			}
		}
		return Out;
	}

	TArray<FString> Returned(const UWorld* World)
	{
		TArray<FString> Out;
		for (const FString& Name : GDropped)
		{
			if (IsHere(World, Name))
			{
				Out.Add(Name);
			}
		}
		return Out;
	}
}

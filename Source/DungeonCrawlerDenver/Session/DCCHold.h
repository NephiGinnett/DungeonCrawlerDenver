#pragma once

#include "CoreMinimal.h"

class UWorld;

/**
 * HOLD FOR REJOIN (2026-12-06, Zoe: "pause the game until (I decide) all players have rejoined post crash").
 *
 * The host freezes the whole game with the engine's own pause, which every guest's world follows (the pauser is
 * replicated on the World Settings). Players can still join while it is held. Only the host's RESUME ends it: the
 * pause's unpause check asks this file, so nothing else (a stray "pause" key, a guest) can lift it early.
 *
 * Timers stop while paused too, so anything a rejoining crawler waits on (a delayed save load, a spawn spot) runs the
 * moment the host resumes. That is fine: the point is that nobody is fighting while a friend is still loading.
 *
 * Who dropped is remembered by player name, host only, for the F2 list ("Scott: back", "CJ: not back").
 */
namespace DCCHold
{
	/** Host: freeze the game for everyone. False on a guest or when the game refuses to pause. */
	bool Hold(UWorld* World);
	/** Host: unfreeze. Also forgets the drop list, so the next crash starts clean. */
	void Resume(UWorld* World);
	/** True on every machine while the host's hold is on. */
	bool IsHeld(const UWorld* World);

	/** Host: someone left this game (ADCCGameMode::Logout). */
	void NoteLeft(const UWorld* World, const FString& Name);
	/** Host: who left and has not come back, in the order they left. */
	TArray<FString> StillMissing(const UWorld* World);
	/** Host: who left and is back again. */
	TArray<FString> Returned(const UWorld* World);
}

#pragma once

#include "CoreMinimal.h"

/**
 * A loading screen drawn on its own thread while the game thread is busy (2026-12-07, Zoe: entering the Mountain showed
 * "just a dark screen that looked like it was lagging for like 10-15 seconds"). An arena builds its whole world in one frame
 * (ADCCArcadeArena::BeginPlay); the Mountain's took 19 s, and nothing the HUD draws can show during it. The engine's movie
 * player keeps drawing a Slate widget on another thread, so the screen says it is loading instead of looking frozen.
 *
 * Begin before the heavy work, End after it, on every machine that builds. In the editor (PIE) it does nothing.
 */
namespace DCCLoading
{
	void Begin(const FString& Title, const FString& Subtitle);
	void End();
}

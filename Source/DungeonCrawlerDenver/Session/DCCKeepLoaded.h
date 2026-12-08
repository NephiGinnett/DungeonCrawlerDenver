// What this machine is still getting ready after arriving somewhere (2026-12-08), for the corner line and the Mountain's card.
#pragma once

#include "CoreMinimal.h"

namespace DCCKeepLoaded
{
	/** Shader pipelines still being prepared on this machine (the remembered ones from last night, and what the level asked for). */
	DUNGEONCRAWLERDENVER_API int32 ShadersLeft();
	/** Textures still streaming in. 0 with no renderer. */
	DUNGEONCRAWLERDENVER_API int32 TexturesLeft();
	/** Assets this game loaded mid-play last time, still loading ahead of time now. */
	DUNGEONCRAWLERDENVER_API int32 AssetsLeft();

	/** The corner line, or empty once this machine has caught up with this level (it then stays hidden until the next level). */
	DUNGEONCRAWLERDENVER_API FString ReadyLine(UWorld* World);
}

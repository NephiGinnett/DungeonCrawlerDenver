#pragma once

#include "CoreMinimal.h"

class UWorld;

/**
 * Whether damage is switched off where this world is (the Safe Room and the front door). Declared here so Stats/ can ask
 * without knowing what an arena is; the answer comes from Arcade/DCCArcadeArena.cpp.
 */
namespace DCCNoDamage
{
	bool Active(const UWorld* World, const FVector& Where);
}

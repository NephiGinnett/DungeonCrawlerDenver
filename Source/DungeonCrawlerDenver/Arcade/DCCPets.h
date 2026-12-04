#pragma once

#include "CoreMinimal.h"

class ADCCArcadeArena;
class UWorld;

/**
 * PETS (2026-12-03). A pet is won (Zophie's kitten is the first) and then follows its crawler into every game: the Safe Room, the
 * arcade games and the World Dungeon. It is a small ally on the follow code the party uses (ADCCEnemyCharacter::FollowOwner), and it
 * nips at whatever its crawler fights. If it goes down it comes back RespawnSeconds later, or in the next game.
 *
 * Owned pets live in the profile (Stats "Pets/<Id>" = 1), so a reset of the crawler clears them. Server only.
 */
namespace DCCPets
{
	extern const FName Zophie;
	constexpr float RespawnSeconds = 30.0f;

	bool Has(const FString& Key, FName Pet);
	void Grant(const FString& Key, FName Pet);
	/** The pet carrier (2026-12-04): a carried pet stays home (no body in any game) until it is let out. Profile "PetCarried/<Id>". */
	bool IsCarried(const FString& Key, FName Pet);
	void SetCarried(const FString& Key, FName Pet, bool bCarried);
	/** Server: apply carrier changes on the next arena tick instead of up to two seconds later. */
	void Refresh(UWorld* World);
	/** Server, every arena tick: make sure each crawler who owns a pet has it beside them. */
	void TickArena(ADCCArcadeArena* Arena);
}

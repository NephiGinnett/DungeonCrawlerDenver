#pragma once

#include "CoreMinimal.h"

class ADCCCharacterBase;
class UWorld;
struct FDCCCrawlerMeta;

/**
 * Crawler saves (2026-11-13). Before this, levels, gold, gear, skills and loot
 * boxes all vanished when the game closed.
 *
 * The host keeps everyone's save, keyed by crawler (CJ, Scott...), so a player
 * is themselves whenever they join that host. Server only throughout.
 *
 *   Load    when a crawler's identity is restored on possession
 *           (UDCCOnboardingComponent), before anything can save over it.
 *   Save    every 60 s, on leaving, when a run ends, after a shop trade, when
 *           the pawn is destroyed, and when the world shuts down.
 *
 * A pawn only ever saves if it was the one that loaded that crawler. That stops
 * a fresh, empty pawn overwriting a good save, and a dying corpse overwriting
 * the new pawn's progress after a respawn.
 *
 * Console: DCC.Save (save everyone now), DCC.WipeSave <Crawler> (start over).
 */
namespace DCCSave
{
	/** Load this crawler's save into the pawn (or start fresh), and mark the pawn as its owner. */
	void Load(ADCCCharacterBase* Crawler);

	/** Save one crawler. False if it has no save identity or is not the owning pawn. */
	bool Save(ADCCCharacterBase* Crawler);

	/** Save every player crawler in the world. */
	void SaveAll(UWorld* World, const TCHAR* Reason);

	/**
	 * Dev panel (2026-12-03): this crawler starts from nothing. Deletes their dungeon save and wipes their arcade records
	 * (DCCProfile::ResetForKey), on this machine. A crawler in play now is not saved again this session: rejoining, or the
	 * next game load, brings them back fresh.
	 */
	void ResetCrawler(UWorld* World, const FString& Key);
	/** Every crawler with a save here, the five and Zoe, and the saved crawl. Then everyone goes to the Den, fresh. */
	int32 ResetAll(UWorld* World);

	/** True if this crawler has a save on this machine. */
	bool HasSave(const FString& Key);

	/** "CJ", or the player's name when no crawler identity is set. Empty for non-players. */
	FString SaveKeyFor(const ADCCCharacterBase* Crawler);

	/** The pawn no longer owns any save (it is switching crawlers: DCCSession::SwitchCrawler). */
	void Release(ADCCCharacterBase* Crawler);

	// --- Saves travel (2026-12-09, Zoe: "It's very important that progress carry over") -------------------------------
	// A guest brings their own copy of their crawler when they join (UDCCWalletComponent::Server_SyncCrawler); the host
	// keeps whichever copy is further along (a reset's higher Epoch first, then the one played longer) and sends its copy
	// back every few seconds while they play, so the guest's PC always holds their latest progress for the next host.

	/** This PC's own copy of a crawler, packed to send. Empty if there is none. */
	TArray<uint8> PackLocal(const FString& Key);
	/** Host: the guest's copy arrived (Packed may be empty: they have none). Decides and loads, if the pawn is waiting. */
	void ReceiveGuestCopy(ADCCCharacterBase* Crawler, const TArray<uint8>& Packed);
	/** Host: true while a guest's pawn waits for its copy before loading. */
	bool IsAwaitingGuest(const ADCCCharacterBase* Crawler);
	/** Host: the guest's copy never came. Loads the host's own copy and never sends it back this visit. */
	void GuestCopyTimedOut(ADCCCharacterBase* Crawler);
	/** Host: save a guest's crawler and pack it to send home. False if it should not go (not loaded, held, timed out). */
	bool PackForGuest(ADCCCharacterBase* Crawler, FString& OutKey, TArray<uint8>& OutPacked);
	/** Guest: keep the host's copy of our crawler. Refuses anything not for this PC's crawler. */
	void AdoptFromHost(const FString& Key, const TArray<uint8>& Packed);
	/** Host: a guest left. Their next visit starts by comparing copies again. */
	void NoteLeft(const FString& Key);

	/** Gold another player handed over (trades), so the cheat check does not count it as earned. */
	void NoteGoldReceived(ADCCCharacterBase* Crawler, int32 Amount);

	// --- The cheat check (Session/DCCCheatCheck, 2026-12-09) ----------------------------------------------------------

	/** One crawler with a cheater mark, for the DM panel. */
	struct FMarkedCrawler
	{
		FString Key;
		FString Reason;
		FString When;
		FString Backup; // one line: what the backup holds
		bool bPardoned = false;
	};
	/** Every crawler on this PC with a mark (pardoned ones too). */
	TArray<FMarkedCrawler> ListMarked();
	/** Zoe's button: put the account back as it was before the cheat reset, and pardon it. */
	bool Reinstate(UWorld* World, const FString& Key, FString& OutWhy);
}

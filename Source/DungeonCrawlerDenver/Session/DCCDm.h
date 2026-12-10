#pragma once

#include "CoreMinimal.h"

class AController;
class ADCCCharacterBase;
class UPlayer;
class UWorld;

/**
 * The DM is Zoe, and only Zoe (2026-12-09, Zoe: "put the dm panel to zoe only and make sure that my account is properly
 * password protected by my current password").
 *
 * Before this, every DM power (the F1 panel, the console's DCC.* commands, the bench's free gear) answered to whoever was
 * hosting, which included every friend playing alone. That was harmless while saves stayed on the PC that made them. Now
 * crawler saves travel between PCs (Session/DCCSaveSystem), so a solo game's numbers reach everyone else's.
 *
 * Zoe's password is checked against a one-way check value built into the game, never against a profile file: a profile
 * on a PC she never used falls back to the base password, and profiles travel. The value is derived from her password
 * hash (DCCProfile::HashPassword), so her saved password keeps working; the hash itself is not in the game.
 *
 * Proof lasts for the process (the host) or the connection (a guest), never on disk:
 *   - Her own PC: the main menu's password check (UDCCCharacterSelectWidget::RequireUnlocked).
 *   - As a guest: the proof rides in the crawler sync (UDCCWalletComponent::Server_SyncCrawler), not the join URL, because
 *     the engine writes the join URL to the log and crash reports send the log to Discord.
 *
 * Editor builds (PIE and the -game test runs) count as proven, so dev tools keep working there.
 */
namespace DCCDm
{
	/** "Zoe", any case. */
	bool IsDmKey(const FString& Key);

	/** True if this password hash (DCCProfile::HashPassword("Zoe", password)) is Zoe's. */
	bool CheckDmHash(const FString& WireHash);

	/** This process's own player typed (or had saved) Zoe's password on the main menu. */
	void SetLocalProven(bool bProven);
	bool IsLocalProven();

	/** A guest connection proved Zoe's password. Lasts for the connection (survives level changes). */
	void MarkRemoteProven(UPlayer* Connection);
	bool IsRemoteProven(const UPlayer* Connection);

	/** The controller's player has proven Zoe's password: the local one by the menu, a remote one by its connection. */
	bool IsProven(const AController* Controller);

	/** The DM's own crawler: the host's own pawn, playing as Zoe, proven. Any host's own pawn in an editor build. */
	bool IsDmCrawler(const ADCCCharacterBase* Crawler);

	/** DCC.* console commands and engine cheats. Editor builds, or Zoe proven on this PC. */
	bool AllowDevCommands();

	/** An editor build without dcc.Dm.Strict 1: the DM tools are open to the host and the cheat check only logs. */
	bool IsEditorFree();
}

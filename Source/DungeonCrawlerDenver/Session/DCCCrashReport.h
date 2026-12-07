#pragma once

#include "CoreMinimal.h"

/**
 * CRASH REPORTS (2026-12-04, Zoe: "can you add a crash report for players who crash?").
 *
 * The game leaves a marker file (Saved/DCCRunning.txt) while it runs and removes it on a clean quit. If the next launch
 * finds the marker and the previous run's log (Saved/Logs/<Project>-backup-*.log, rotated by the engine at startup)
 * shows a crash, the main menu offers SEND CRASH REPORT. Sending posts the log's tail, the crash dump (if the engine
 * wrote one) and the build/crawler to the Discord webhook in DefaultGame.ini:
 *
 *     [DCC.CrashReport]
 *     Webhook=https://discord.com/api/webhooks/...
 *
 * Nothing is sent without the player pressing the button. A game killed from Task Manager leaves the marker but no
 * crash in its log, so it is not offered. Editor and commandlet runs are ignored.
 */
namespace DCCCrashReport
{
	/** Module startup: look for last run's crash, then mark this run as running. */
	void Startup();
	/** A clean exit: this run did not crash. */
	void CleanExit();

	/** Last run crashed and the player has not sent or dismissed it yet. */
	DUNGEONCRAWLERDENVER_API bool HasPending();
	/** One line for the menu: the error the crash reported. */
	DUNGEONCRAWLERDENVER_API FString PendingSummary();
	/** Sends it (game thread). Done(bOk, Message) runs on the game thread when the webhook answers. */
	DUNGEONCRAWLERDENVER_API void Send(TFunction<void(bool, const FString&)> Done);
	DUNGEONCRAWLERDENVER_API void Dismiss();
	/** A send is in flight. */
	DUNGEONCRAWLERDENVER_API bool IsSending();
}

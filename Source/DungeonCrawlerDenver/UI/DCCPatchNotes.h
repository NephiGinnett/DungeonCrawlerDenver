#pragma once

#include "CoreMinimal.h"

/**
 * Content/DCC/Data/PatchNotes.json, newest first (the main menu's NOTES button and the Esc menu's PATCH NOTES).
 * Defined in DCCCharacterSelectWidget.cpp, where it started.
 */
namespace DCCPatchNotes
{
	struct FEntry
	{
		FString Id, Title;
		TArray<FString> Lines;
	};

	/** Read once. */
	const TArray<FEntry>& All();
	/** The newest id this PC has opened (GameUserSettings.ini). */
	FString LastRead();
	bool HasUnread();
	void MarkRead();
}

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DCCPauseMenuWidget.generated.h"

class SWidgetSwitcher;

/**
 * The Esc menu (2026-12-06, Zoe: "we need an escape to open main menu ... make it look pretty though").
 *
 * Esc with nothing else open brings it up: RESUME, CHARACTER SHEET, SETTINGS, PATCH NOTES, LEAVE TO MAIN MENU,
 * CLOSE GAME. The game keeps running behind it (it is multiplayer; one player's menu never freezes the party), blurred
 * and dimmed. Leaving and closing ask once on a matching card. Plain Slate in a UUserWidget, like the party menu, in the
 * one menu look (UI/DCCMenuStyle.h). The HUD owns opening and closing (ADCCHUD::TogglePauseMenu).
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API UDCCPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	TFunction<void()> OnResume;
	TFunction<void()> OnCharacterSheet;
	TFunction<void()> OnSettings;
	TFunction<void()> OnLeave;
	TFunction<void()> OnQuit;

	/** Back to the main card, faded in from nothing. Call when it opens. */
	void Reset();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

private:
	/** 0 the buttons, 1 "leave?", 2 "close the game?", 3 the patch notes. */
	void Show(int32 Card);
	TSharedRef<SWidget> BuildMain();
	TSharedRef<SWidget> BuildConfirm(bool bQuit);
	TSharedRef<SWidget> BuildNotes();
	FText FooterText() const;

	TSharedPtr<SWidgetSwitcher> Switcher;
	float Opened = 0.0f;
};

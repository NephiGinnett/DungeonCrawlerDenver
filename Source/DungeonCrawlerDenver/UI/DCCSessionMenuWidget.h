#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Session/DCCSession.h"
#include "DCCSessionMenuWidget.generated.h"

class SEditableTextBox;
class SVerticalBox;

/**
 * The party menu (F2): pick your crawler, host, invite, join, see who is here,
 * and (host only) start the run for everyone.
 *
 * Plain C++ Slate inside a UUserWidget, like UDCCChatInputWidget, so there is
 * no Widget Blueprint to author or keep in sync. Everything it shows is read
 * live (Text_Lambda / Visibility_Lambda), so it never shows stale state after a
 * join or a host.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API UDCCSessionMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Called by the Close button. The HUD owns opening and closing. */
	TFunction<void()> OnCloseRequested;

	/** Re-reads addresses and any connection error. Call when the menu opens. */
	void Refresh();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	int32 SeenUPnPVersion = -1;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

private:
	ENetMode GetNetModeSafe() const;
	bool IsSolo() const { return GetNetModeSafe() == NM_Standalone; }
	bool IsHost() const { return GetNetModeSafe() == NM_ListenServer; }
	bool IsClient() const { return GetNetModeSafe() == NM_Client; }

	FText GetStatusText() const;
	FText GetPartyText() const;
	/** Host tools: who dropped and whether they are back (Session/DCCHold). */
	FText GetHoldText() const;
	FText GetHoldLabel() const;

	void PickCrawler(FName CrawlerId);
	/** Sends the host a password change for the crawler you are (hashes only). */
	void ChangePassword();
	FText GetPasswordNote() const;
	TSharedPtr<SEditableTextBox> OldPasswordBox;
	TSharedPtr<SEditableTextBox> NewPasswordBox;
	void Host();
	void JoinFromBox();
	void JoinFromClipboard();
	/** First click asks. The second takes everyone to Fort Tiner on a fresh Floor One, past Hiss's intro. */
	void GoToFortTiner();
	double FortArmedUntil = 0.0;
	/** Host: freeze the game until RESUME, for a friend who crashed. */
	void ToggleHold();
	void Leave();
	/** First click asks. The second click quits the program. */
	void QuitGame();
	double QuitArmedUntil = 0.0;
	/** Not the Safe Room, the front door, or the pose bench. */
	bool CanBail() const;
	/** First click asks. The second click takes the party back to the Safe Room. */
	void BailToLobby();
	double BailArmedUntil = 0.0;
	void CopyInvite(const DCCSession::FHostAddress& Address);
	void RebuildInviteList();

	TSharedPtr<SEditableTextBox> JoinBox;
	TSharedPtr<SVerticalBox> InviteList;
	TArray<DCCSession::FHostAddress> Addresses;
	FString Message;
	bool bMessageIsError = false;
};

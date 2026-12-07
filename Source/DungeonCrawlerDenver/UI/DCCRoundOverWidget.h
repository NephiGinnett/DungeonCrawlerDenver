#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DCCRoundOverWidget.generated.h"

class ADCCArcadeArena;

/**
 * End of an arcade round (2026-11-13): two big buttons, PLAY AGAIN and BACK TO
 * THE DEN, with the live vote count and the time left. Majority wins; see
 * ADCCArcadeArena::ReturnToLobbyIn. The HUD shows it while the arena's
 * bRoundOver is set.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API UDCCRoundOverWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	TWeakObjectPtr<ADCCArcadeArena> Arena;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void Vote(bool bPlayAgain);
	/** Sends MyVote; false when there is nothing to send it from (no body yet: dead, waiting to respawn). */
	bool SendVote();
	/** A vote clicked while bodiless (2026-12-04, Zoe: "after dying, I'm always stuck in a menu that won't actually work"):
	 *  kept, and sent the moment a body is back. */
	bool bVoteOwed = false;

	/** 0 not voted, 1 again, 2 Den. Local, for highlighting. */
	int32 MyVote = 0;
};

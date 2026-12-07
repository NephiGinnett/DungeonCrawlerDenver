#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DCCCosmeticShopWidget.generated.h"

class UDCCWalletComponent;

/**
 * The Den's counter (2026-11-13; one tabbed screen since 2026-11-14): PRIZES (cosmetics for tickets), TROPHIES
 * (what you brought home, some sell) and CHOP SHOP (truck upgrades for scrap). Opened by standing on the gold
 * Prize Counter pad or the cyan Chop Shop pad in the Den, or PRIZES on the main menu. Plain C++ Slate in the
 * System's window style (UI/DCCMenuStyle): tiles with pictures, and a panel showing whatever you hover.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API UDCCCosmeticShopWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	TFunction<void()> OnCloseRequested;

	/** 0 PRIZES, 1 TROPHIES, 2 CHOP SHOP, 3 OUTFITTERS, 4 TRADING POST, 5 ACHIEVEMENTS, 6 SELL. The tab buttons change it. */
	int32 Tab = 0;

	/** The tab it was opened on. Which tabs show depends on where you are (2026-12-06, Zoe: at Fort Tiner it is only
	 *  TROPHIES and TRADING POST; Dead Air's outfitters keep OUTFITTERS; the Safe Room has the rest). */
	int32 OpenedWith = 0;

	/** Set the tab to open on, corrected for where you are. Call before it is shown. */
	void OpenOn(int32 InTab);

	/** What the right-hand panel shows: the tile under the mouse, else the one last clicked on each tab. */
	FName HoverId;
	FName SelectedId[7];

	/** SELL asks twice for anything rare or expensive: the first click arms that row for a few seconds. */
	int32 SellArmedIndex = INDEX_NONE;
	double SellArmedAt = 0.0;

	/** CLEAR ALL SPRAYS asks twice: the first click arms it for a few seconds. */
	double ClearArmedAt = 0.0;

protected:
	virtual void NativeOnInitialized() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	UDCCWalletComponent* GetWallet() const;
};

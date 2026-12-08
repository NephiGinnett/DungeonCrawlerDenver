#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DCCCharacterSheetWidget.generated.h"

class ADCCCharacterBase;
class SBox;

/**
 * The Tab menu's CHARACTER, SKILLS and INVENTORY pages, in Slate (one full-screen shell since 2026-11-28, from Grok's
 * "Broadcast Steel" mockups; the other tabs are still the Canvas menu). Originally the CHARACTER page, rebuilt in Slate (2026-11-23, Zoe: "I feel that the game is still quite far from a AAA
 * style game when it comes to HUDs ... port one screen and send me a list of style kits ... or just try them out and
 * show me screenshots").
 *
 * The first screen off the Canvas HUD. Same data and the same actions as the Canvas page (raise a stat, equip from the
 * bag, unequip), laid out properly: a header with name, class, level and the XP bar; vitals as bars; the five scores as
 * cards with their + buttons; what a point buys; the gear on you with icons; the bag. It slides in when it opens.
 *
 * Three looks to choose from (Look, set by DCC.SheetLook <0-2> for now): 0 SYSTEM GLASS (the prize counter's own style,
 * Roboto), 1 NEON ARCADE (Oxanium and Chakra Petch, pink and cyan), 2 BROADCAST (Bebas Neue and Barlow Condensed, gold
 * on black, a TV lower-third). Fonts are OFL files in Content/DCC/UI/Fonts, loaded straight from disk.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API UDCCCharacterSheetWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** The HUD asks for a tab when one of the other tab buttons is clicked. */
	TFunction<void(int32 Tab)> OnTabRequested;
	TFunction<void()> OnCloseRequested;

	/** Rebuild now (the look changed). */
	void Refresh();
	/** The per-frame work: fade, rebuild on change, where the Canvas page goes. The HUD calls it every frame. */
	void Pump(float InDeltaTime);
	uint64 LastPumpFrame = 0;

	/**
	 * Which page the shell shows (EDCCMenuTab values): 0 CHARACTER, 1 SKILLS, 2 INVENTORY, 5 ACHIEVEMENTS are Slate;
	 * 10 SETTINGS and 11 SOCIAL leave a see-through "hole" under the nav that the Canvas HUD draws its page into.
	 */
	void SetPage(int32 InPage);
	int32 GetPage() const { return Page; }

	/** Show one skill's card on the SKILLS page (DCC.SkillCard, and anything that wants to point at a skill). */
	void SelectSkill(FName SkillId) { SelectedSkill = SkillId; SkillFilter = 0; Refresh(); }

	/** The HUD opens the loot box screen (O) for the INVENTORY page's OPEN BOXES button. */
	TFunction<void()> OnOpenLootBoxes;

	/** Runs one of the HUD's own click commands ("Quick|Bench", "Set|Vol|2" ...): the old Canvas handlers, reused. */
	TFunction<void(FName)> OnHudCommand;
	/** The quick buttons under the tabs (label, command after "Quick|") and a line under them ("Click again ..."). */
	TFunction<void(TArray<TPair<FString, FString>>&, FString&)> OnQuickActions;

	/** True when the page is a Canvas one: where to draw it, in viewport pixels. Valid after the first paint. */
	bool GetCanvasHole(FVector2D& OutPixelPos, FVector2D& OutPixelSize) const;
	static bool IsCanvasPage(int32 InPage) { return InPage == 10 || InPage == 11 || InPage == 12 || InPage == 13 || InPage == 14; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeConstruct() override;

private:
	TSharedRef<SWidget> BuildContent();
	TSharedRef<SWidget> BuildNav();
	TSharedRef<SWidget> BuildCharacterPage(ADCCCharacterBase* C);
	TSharedRef<SWidget> BuildSkillsPage(ADCCCharacterBase* C);
	TSharedRef<SWidget> BuildInventoryPage(ADCCCharacterBase* C);
	TSharedRef<SWidget> BuildClassPanel(ADCCCharacterBase* C);
	TSharedRef<SWidget> BuildAchievementsPage(ADCCCharacterBase* C);
	TSharedRef<SWidget> BuildCrawlerCard(ADCCCharacterBase* C, bool bCompact);
	FString Signature() const;
	ADCCCharacterBase* Crawler() const;

	TSharedPtr<SBox> Root;
	/** The page the current widgets were built for: scroll positions carry over a rebuild of the same page. */
	int32 BuiltPage = -1;
	FString LastSignature;
	int32 BuiltLook = -1;
	float Opened = 0.0f;

	// Page state (2026-11-28, the full-screen Steel menu). Not saved; a fresh open starts on the first known skill.
	int32 Page = 0;
	int32 SkillFilter = 0;      // 0 all, 1 trained, 2 unlearned
	int32 BagSlotFilter = -1;   // INVENTORY: the bag shows only gear for this equipment slot (a slot clicked), -1 all
	FName SelectedSkill;
	int32 ClassPreview = -1;    // a class card shown in full before picking
	FName SelectedAchievement;
	/** What the last claim paid, shown on the rewards panel for a few seconds (2026-12-06, Zoe: "was there even anything in there?"). */
	FString LastClaimSummary;
	double LastClaimAt = -100.0;
	/** INVENTORY: clicking bag gear gives it to this ally instead of equipping it. */
	TWeakObjectPtr<ADCCCharacterBase> GiveTo;
	FString QuickSignature;     // the quick buttons change the nav (OLD LOBBY / GO NOW)

	// The Canvas page's hole (SETTINGS, SOCIAL) and where it was on screen last tick.
	TSharedPtr<SWidget> Hole;
	FVector2D HolePixelPos = FVector2D::ZeroVector;
	FVector2D HolePixelSize = FVector2D::ZeroVector;
};

#include "UI/DCCCharacterSheetWidget.h"

#include "Algo/Count.h"
#include "Arcade/DCCCosmetics.h"
#include "Arcade/DCCWalletComponent.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Characters/DCCAllyCharacters.h"
#include "EngineUtils.h"
#include "Progression/DCCAchievementComponent.h"
#include "Progression/DCCAchievementTypes.h"
#include "Characters/DCCCharacterBase.h"
#include "Classes/DCCBasicClasses.h"
#include "Classes/DCCClassComponent.h"
#include "Classes/DCCClassPerks.h"
#include "Engine/DataTable.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "Equipment/DCCEquipmentTypes.h"
#include "Fonts/CompositeFont.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Items/DCCCarryComponent.h"
#include "Items/DCCInventoryComponent.h"
#include "Items/DCCPickup.h"
#include "Misc/Paths.h"
#include "Skills/DCCSkillComponent.h"
#include "Skills/DCCSkillMilestones.h"
#include "Skills/DCCSkillStatus.h"
#include "Skills/DCCSpellBook.h"
#include "Skills/DCCSkillTypes.h"
#include "Stats/DCCRuleset.h"
#include "Stats/DCCStatsComponent.h"
#include "Styling/SlateTypes.h"
#include "UI/DCCHUD.h"
#include "UI/DCCItemVisuals.h"
#include "UI/DCCLook.h"
#include "UI/DCCMenuStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SCompoundWidget.h"
#include "Input/DragAndDrop.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SToolTip.h"
#include "Widgets/Text/STextBlock.h"

/*
 * The full-screen Tab menu (2026-11-28, Zoe: "give me your take on making our menus more like the ones you see here"
 * about Grok's "Broadcast Steel" mockups; then "inventory is needed ... the improved skills page and better info about
 * classes would be a huge improvement").
 *
 * One shell, three pages: CHARACTER (who you are, your scores, your class: its lessons, spells and perks), SKILLS
 * (every skill in the table, learned or not, with what it does at your rank, how far the practice bar is, and which
 * class teaches it) and INVENTORY (the five gear slots, the bag as a grid with compare tooltips, drinks, stowed bodies,
 * loot boxes, carry weight). The other tabs are still the Canvas menu.
 *
 * What the mockups showed that is NOT here, on purpose: per-skill "abilities by rank" (no such data yet; Grok marked
 * them PROPOSED), sponsor stamps (no SponsorId field yet), and E/Q/F key hints (Q and E switch tabs, and Zoe wants
 * buttons, not new keys). Every action here is a click.
 */

namespace
{
	using DCCLook::FLook;
	const FLook& L() { return DCCLook::Get(); }
	FSlateFontInfo Head(int32 Size, int32 Spacing = 40) { return DCCLook::Head(Size, Spacing); }
	FSlateFontInfo Body(int32 Size, int32 Spacing = 0) { return DCCLook::Body(Size, Spacing); }
	FSlateFontInfo Caps(int32 Size) { return DCCLook::Caps(Size); }

	// Mockup tokens that are not part of a look: upgrade, downgrade, warning, live.
	const FLinearColor UpColour(FColor(0x7F, 0xDB, 0x8E));
	const FLinearColor DownColour(FColor(0xF2, 0x6B, 0x63));
	const FLinearColor WarnColour(FColor(0xF2, 0xB6, 0x32));
	const FLinearColor LiveColour(FColor(0xE5, 0x39, 0x2E));
	const FLinearColor GoldColour(FColor(0xFF, 0xD3, 0x6B));

	const FSlateBrush* Box(const FLinearColor& Fill, const FLinearColor& Edge = FLinearColor::Transparent, float EdgeWidth = 0.0f)
	{
		return DCCMenu::Rounded(Fill, L().Radius, Edge, EdgeWidth);
	}

	TSharedRef<SWidget> Text(const TAttribute<FText>& T, const FSlateFontInfo& Font, const FLinearColor& Colour, bool bWrap = false)
	{
		return SNew(STextBlock).Text(T).Font(Font).ColorAndOpacity(FSlateColor(Colour)).AutoWrapText(bWrap);
	}

	TSharedRef<SWidget> Str(const FString& S, const FSlateFontInfo& Font, const FLinearColor& Colour, bool bWrap = false)
	{
		return Text(FText::FromString(S), Font, Colour, bWrap);
	}

	TSharedRef<SWidget> Label(const FString& S, const FLinearColor& Colour, int32 Size = 10)
	{
		return Text(FText::FromString(S.ToUpper()), Caps(Size), Colour);
	}

	TSharedRef<SWidget> Hairline(float Alpha = 0.08f)
	{
		return SNew(SBox).HeightOverride(1.0f)[ SNew(SImage).Image(Box(DCCMenu::WithAlpha(L().Ink, Alpha))) ];
	}

	/** A titled panel: a kicker in the accent, an optional caption on the right, a hairline, then the content. */
	TSharedRef<SWidget> Section(const FString& Title, const TSharedRef<SWidget>& Content, const FLinearColor& Accent, const FString& Right = FString())
	{
		const FLook& K = L();
		return SNew(SBorder).BorderImage(Box(K.Panel, DCCMenu::WithAlpha(K.Ink, 0.06f), 1.0f)).Padding(FMargin(18.0f, 14.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
					[
						SNew(SBox).WidthOverride(K.bSlantBars ? 6.0f : 3.0f).HeightOverride(14.0f)
						[ SNew(SImage).Image(Box(Accent)) ]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)[ Label(Title, Accent, 11) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Label(Right, K.Dim, 9) ]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 10)[ Hairline() ]
				+ SVerticalBox::Slot().AutoHeight()[ Content ]
			];
	}

	/** The belt's drag and drop (2026-12-07, Zoe: "when it's already assigned can we just drag something on/off a slot to
	 *  assign it?"): what is being carried, and the slot it came from (1-9, or -1 for the tray under the belt). */
	class FDCCBeltDrag : public FDragDropOperation
	{
	public:
		DRAG_DROP_OPERATOR_TYPE(FDCCBeltDrag, FDragDropOperation)
		FString Key;
		FString Name;
		int32 From = 0;

		static TSharedRef<FDCCBeltDrag> Make(const FString& InKey, const FString& InName, int32 InFrom)
		{
			TSharedRef<FDCCBeltDrag> Op = MakeShared<FDCCBeltDrag>();
			Op->Key = InKey;
			Op->Name = InName;
			Op->From = InFrom;
			Op->Construct();
			return Op;
		}

		virtual TSharedPtr<SWidget> GetDefaultDecorator() const override
		{
			const FLook& K = L();
			return SNew(SBorder).BorderImage(Box(K.Card, K.Accent, 2.0f)).Padding(FMargin(12.0f, 8.0f))
				[ Str(Name, Body(15), K.Ink) ];
		}
	};

	/** One belt slot (or the tray): picks up what it shows when dragged, takes whatever is dropped on it. */
	class SDCCBeltCell : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SDCCBeltCell) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
			SLATE_ARGUMENT(FString, Key)
			SLATE_ARGUMENT(FString, Name)
			SLATE_ARGUMENT(int32, Slot)
		SLATE_END_ARGS()

		/** Called with what was dropped here and the slot it came from. */
		TFunction<void(const FString& Key, int32 From)> OnDropped;

		void Construct(const FArguments& Args)
		{
			Key = Args._Key;
			Name = Args._Name;
			Slot = Args._Slot;
			ChildSlot
			[
				SNew(SBorder)
				.BorderImage(Box(FLinearColor::White, FLinearColor::Transparent, 0.0f))
				.BorderBackgroundColor_Lambda([this]()
				{
					return FSlateColor(bHover ? DCCMenu::WithAlpha(L().Accent, 0.35f) : FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
				})
				.Padding(2.0f)
				[ Args._Content.Widget ]
			];
			if (!Key.IsEmpty())
			{
				SetToolTipText(FText::FromString(Slot > 0 ? TEXT("Click, then press 1-9 to move it there. Or drag to another slot to swap, or down to the tray to take it off the belt.")
					: TEXT("Click, then press 1-9 to put it in that slot. Or drag it onto a belt slot.")));
			}
		}

		/** A click with no drag (2026-12-07, Zoe: "press to assign ... then press that number to slot it in"). */
		TFunction<void()> OnPicked;

		virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			if (!Key.IsEmpty() && Event.GetEffectingButton() == EKeys::LeftMouseButton)
			{
				bPressed = true;
				return FReply::Handled().DetectDrag(SharedThis(this), EKeys::LeftMouseButton);
			}
			return FReply::Unhandled();
		}

		virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			if (bPressed && Event.GetEffectingButton() == EKeys::LeftMouseButton)
			{
				bPressed = false;
				if (OnPicked)
				{
					OnPicked();
				}
				return FReply::Handled();
			}
			return FReply::Unhandled();
		}

		virtual void OnMouseLeave(const FPointerEvent& Event) override
		{
			SCompoundWidget::OnMouseLeave(Event);
			if (!Event.IsMouseButtonDown(EKeys::LeftMouseButton))
			{
				bPressed = false;
			}
		}

		virtual FReply OnDragDetected(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			bPressed = false;
			return Key.IsEmpty() ? FReply::Unhandled() : FReply::Handled().BeginDragDrop(FDCCBeltDrag::Make(Key, Name, Slot));
		}

		virtual void OnDragEnter(const FGeometry& Geometry, const FDragDropEvent& Event) override
		{
			bHover = Event.GetOperationAs<FDCCBeltDrag>().IsValid();
		}

		virtual void OnDragLeave(const FDragDropEvent& Event) override
		{
			bHover = false;
		}

		virtual FReply OnDrop(const FGeometry& Geometry, const FDragDropEvent& Event) override
		{
			bHover = false;
			const TSharedPtr<FDCCBeltDrag> Op = Event.GetOperationAs<FDCCBeltDrag>();
			if (!Op.IsValid())
			{
				return FReply::Unhandled();
			}
			if (OnDropped && !(Op->From == Slot && Op->Key == Key))
			{
				OnDropped(Op->Key, Op->From);
			}
			return FReply::Handled();
		}

	private:
		FString Key;
		FString Name;
		int32 Slot = 0;
		bool bHover = false;
		bool bPressed = false;
	};

	/**
	 * A card button in the look's own colours (DCCMenu::CardStyle is the SYSTEM GLASS lavender, which washed out on
	 * Steel). Hard corners when the look has them; the accent only shows on the edge until hovered or selected.
	 */
	const FButtonStyle* TileStyle(const FLinearColor& Accent, bool bSelected)
	{
		const FLook& K = L();
		static TMap<FString, TUniquePtr<FButtonStyle>> Cache;
		const FString Key = FString::Printf(TEXT("%s|%s|%d|%s"), K.Name, *Accent.ToString(), bSelected ? 1 : 0, *K.Card.ToString());
		if (TUniquePtr<FButtonStyle>* Found = Cache.Find(Key))
		{
			return Found->Get();
		}
		FButtonStyle Style;
		const FLinearColor Rest = bSelected ? FMath::Lerp(K.Card, DCCMenu::WithAlpha(Accent, 1.0f), 0.14f) : K.Card;
		Style.SetNormal(*Box(Rest, DCCMenu::WithAlpha(Accent, bSelected ? 0.95f : 0.22f), bSelected ? 2.0f : 1.0f));
		Style.SetHovered(*Box(FMath::Lerp(K.Card, DCCMenu::WithAlpha(Accent, 1.0f), 0.1f), DCCMenu::WithAlpha(Accent, 0.9f), bSelected ? 2.0f : 1.0f));
		Style.SetPressed(*Box(FMath::Lerp(K.Card, DCCMenu::WithAlpha(Accent, 1.0f), 0.2f), Accent, 2.0f));
		Style.SetDisabled(*Box(DCCMenu::WithAlpha(K.Card, 0.6f), DCCMenu::WithAlpha(K.Ink, 0.05f), 1.0f));
		Style.SetNormalPadding(FMargin(0.0f));
		Style.SetPressedPadding(FMargin(0.0f));
		return Cache.Add(Key, MakeUnique<FButtonStyle>(Style)).Get();
	}

	/** A flat button (the nav tabs): nothing at rest, a faint plate on hover. */
	const FButtonStyle* FlatStyle()
	{
		const FLook& K = L();
		static TMap<FString, TUniquePtr<FButtonStyle>> Cache;
		if (TUniquePtr<FButtonStyle>* Found = Cache.Find(K.Name))
		{
			return Found->Get();
		}
		FButtonStyle Style;
		Style.SetNormal(*Box(FLinearColor::Transparent));
		Style.SetHovered(*Box(DCCMenu::WithAlpha(K.Ink, 0.05f)));
		Style.SetPressed(*Box(DCCMenu::WithAlpha(K.Ink, 0.1f)));
		Style.SetDisabled(*Box(FLinearColor::Transparent));
		Style.SetNormalPadding(FMargin(0.0f));
		Style.SetPressedPadding(FMargin(0.0f));
		return Cache.Add(K.Name, MakeUnique<FButtonStyle>(Style)).Get();
	}

	/** A live bar with its number on it: health, mana, stamina, XP. */
	TSharedRef<SWidget> Bar(const FString& Name, TAttribute<TOptional<float>> Fill, TAttribute<FText> Value, const FLinearColor& Colour, float Height = 12.0f)
	{
		const FLook& K = L();
		static FProgressBarStyle Styles[8];
		static int32 Next = 0;
		FProgressBarStyle& Style = Styles[Next++ & 7];
		Style = FProgressBarStyle()
			.SetBackgroundImage(*Box(FLinearColor(0.0f, 0.0f, 0.0f, 0.5f)))
			.SetFillImage(*Box(Colour))
			.SetMarqueeImage(*Box(Colour));
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 3)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Bottom)[ Label(Name, K.Dim) ]
				+ SHorizontalBox::Slot().AutoWidth()[ Text(Value, Head(16, 0), K.Ink) ]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).HeightOverride(Height)
				[ SNew(SProgressBar).Style(&Style).Percent(Fill).BarFillType(EProgressBarFillType::LeftToRight) ]
			];
	}

	/** A static bar (rebuilt with the page): two images, so any number of colours can share a screen. */
	TSharedRef<SWidget> MiniBar(float Fraction, const FLinearColor& Colour, float Height = 4.0f)
	{
		Fraction = FMath::Clamp(Fraction, 0.0f, 1.0f);
		return SNew(SBox).HeightOverride(Height)
			[
				SNew(SBorder).BorderImage(Box(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f))).Padding(0)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(FMath::Max(Fraction, 0.0001f))[ SNew(SImage).Image(Box(Colour)) ]
					+ SHorizontalBox::Slot().FillWidth(FMath::Max(1.0f - Fraction, 0.0001f))[ SNew(SSpacer) ]
				]
			];
	}

	/** A small button in an accent. */
	TSharedRef<SWidget> Action(const FString& S, const FLinearColor& Accent, FOnClicked OnClicked, bool bPrimary = false)
	{
		return SNew(SButton)
			.ButtonStyle(DCCMenu::ButtonStyle(Accent, bPrimary))
			.ContentPadding(FMargin(12.0f, 5.0f))
			.OnClicked(OnClicked)
			[ Text(FText::FromString(S.ToUpper()), Caps(9), bPrimary ? FLinearColor(0.05f, 0.04f, 0.03f) : Accent) ];
	}

	/** Six small squares, lit up to the item's rarity rank (rarity is never colour alone). */
	TSharedRef<SWidget> Pips(EDCCLootBoxTier Tier)
	{
		const int32 Rank = int32(Tier);
		const FLinearColor C = DCCItemToast::RarityColour(Tier);
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		for (int32 i = 1; i <= 6; ++i)
		{
			Row->AddSlot().AutoWidth().Padding(0, 0, 3, 0)
			[ SNew(SBox).WidthOverride(7.0f).HeightOverride(7.0f)[ SNew(SImage).Image(Box(i <= Rank ? C : DCCMenu::WithAlpha(L().Ink, 0.12f))) ] ];
		}
		return Row;
	}

	/** An item picture on a recessed well with a rarity glow; no circle plate, so it suits the hard Steel corners. */
	TSharedRef<SWidget> ItemArt(FName ItemId, float Size, const FLinearColor& Rarity)
	{
		const FSlateBrush* Brush = DCCMenu::IconBrush(ItemId);
		return SNew(SBox).WidthOverride(Size).HeightOverride(Size)
			[
				SNew(SBorder).BorderImage(Box(FLinearColor(FColor(0x07, 0x09, 0x0C)), DCCMenu::WithAlpha(Rarity, 0.55f), 1.0f)).Padding(Size * 0.08f)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[ SNew(SImage).Image(Box(DCCMenu::WithAlpha(Rarity, 0.12f))) ]
					+ SOverlay::Slot()[ Brush ? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Brush)) : StaticCastSharedRef<SWidget>(SNew(SSpacer)) ]
				]
			];
	}

	const TCHAR* AbilityShort(EDCCAbility A)
	{
		static const TCHAR* Short[] = { TEXT("STR"), TEXT("INT"), TEXT("CON"), TEXT("DEX"), TEXT("CHA") };
		const int32 i = int32(A);
		return i >= 0 && i < 5 ? Short[i] : TEXT("");
	}

	const TCHAR* SlotName(EDCCEquipmentSlot Slot)
	{
		static const TCHAR* Names[] = { TEXT("Main hand"), TEXT("Off hand"), TEXT("Head"), TEXT("Body"), TEXT("Trinket"),
			TEXT("Back"), TEXT("Pauldrons"), TEXT("Numbers"), TEXT("Aura"), TEXT("Outfit") };
		const int32 i = int32(Slot);
		return i >= 0 && i < UE_ARRAY_COUNT(Names) ? Names[i] : TEXT("Gear");
	}

	/** The same rough worth the pickup toasts use: bonuses, half the weapon die, Evade twice. */
	int32 GearScore(const FDCCEquipmentDef& D)
	{
		return D.BonusStrength + D.BonusIntelligence + D.BonusConstitution + D.BonusDexterity + D.BonusCharisma
			+ D.WeaponDamageDie / 2 + D.EvadeBonus * 2;
	}

	FString BonusText(const FDCCEquipmentDef& D)
	{
		TArray<FString> Bits;
		if (D.WeaponDamageDie > 0) { Bits.Add(FString::Printf(TEXT("1d%d"), D.WeaponDamageDie)); }
		auto Add = [&Bits](int32 V, const TCHAR* N) { if (V) { Bits.Add(FString::Printf(TEXT("%+d %s"), V, N)); } };
		Add(D.BonusStrength, TEXT("STR")); Add(D.BonusIntelligence, TEXT("INT")); Add(D.BonusConstitution, TEXT("CON"));
		Add(D.BonusDexterity, TEXT("DEX")); Add(D.BonusCharisma, TEXT("CHA")); Add(D.EvadeBonus, TEXT("Evade"));
		return FString::Join(Bits, TEXT(" · "));
	}

	bool FindGear(const ADCCCharacterBase* C, FName Id, FDCCEquipmentDef& Out)
	{
		return C && C->Equipment && !Id.IsNone() && C->Equipment->FindItem(Id, Out);
	}

	/** The item card shown on hover: header, the weapon strip, a stat table against what is worn, a verdict. */
	TSharedRef<SWidget> ItemCard(const FDCCEquipmentDef& Def, FName Id, const FDCCEquipmentDef* Worn, const FString& Footer)
	{
		const FLook& K = L();
		const FLinearColor RC = DCCItemToast::RarityColour(Def.Rarity);
		const FString RarityWord = Def.Rarity == EDCCLootBoxTier::None ? FString(TEXT("Common")) : DCCItemToast::RarityName(Def.Rarity);
		TSharedRef<SVerticalBox> Card = SNew(SVerticalBox);
		Card->AddSlot().AutoHeight()[ SNew(SBox).HeightOverride(5.0f)[ SNew(SImage).Image(Box(RC)) ] ];
		Card->AddSlot().AutoHeight().Padding(16, 14, 16, 8)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 14, 0)[ ItemArt(Id, 84.0f, RC) ]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Str(Def.DisplayName.ToString().ToUpper(), Head(24, 20), RC, true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 6)[ Label(FString::Printf(TEXT("%s · %s"), *RarityWord, SlotName(Def.Slot)), K.Dim, 9) ]
				+ SVerticalBox::Slot().AutoHeight()[ Pips(Def.Rarity) ]
			]
		];
		if (Def.WeaponDamageDie > 0)
		{
			const FString Type = UEnum::GetDisplayValueAsText(Def.WeaponDamageType).ToString().ToUpper();
			const FString Reach = Def.AttackRangeOverride > 0.0f ? FString::Printf(TEXT("REACH %.1f M"), Def.AttackRangeOverride / 100.0f) : FString();
			Card->AddSlot().AutoHeight().Padding(16, 2, 16, 8)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)[ Str(FString::Printf(TEXT("1D%d"), Def.WeaponDamageDie), Head(40, 0), K.Ink) ]
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Label(Type + TEXT(" DAMAGE"), K.Ink, 9) ]
					+ SVerticalBox::Slot().AutoHeight()[ Label(FString::Printf(TEXT("avg %.1f   %s"), (Def.WeaponDamageDie + 1) * 0.5f, *Reach), K.Dim, 9) ]
				]
			];
		}

		// The stat table: only rows this item or the worn one touches.
		struct FRow { const TCHAR* Name; float This; float Was; bool bLowerIsBetter; bool bKg; };
		const FDCCEquipmentDef Empty;
		const FDCCEquipmentDef& W = Worn ? *Worn : Empty;
		const FRow Rows[] = {
			{ TEXT("Weapon die"), float(Def.WeaponDamageDie), float(W.WeaponDamageDie), false, false },
			{ TEXT("STR"), float(Def.BonusStrength), float(W.BonusStrength), false, false },
			{ TEXT("INT"), float(Def.BonusIntelligence), float(W.BonusIntelligence), false, false },
			{ TEXT("CON"), float(Def.BonusConstitution), float(W.BonusConstitution), false, false },
			{ TEXT("DEX"), float(Def.BonusDexterity), float(W.BonusDexterity), false, false },
			{ TEXT("CHA"), float(Def.BonusCharisma), float(W.BonusCharisma), false, false },
			{ TEXT("Evade"), float(Def.EvadeBonus), float(W.EvadeBonus), false, false },
			{ TEXT("Weight"), Def.MassKilograms, W.MassKilograms, true, true },
		};
		TSharedRef<SVerticalBox> Table = SNew(SVerticalBox);
		Table->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f)[ SNew(SSpacer) ]
			+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(70.0f).HAlign(HAlign_Right)[ Label(TEXT("This"), K.Dim, 8) ] ]
			+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(80.0f).HAlign(HAlign_Right)[ Label(Worn ? TEXT("Worn") : TEXT(""), K.Dim, 8) ] ]
			+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(60.0f).HAlign(HAlign_Right)[ Label(Worn ? TEXT("Change") : TEXT(""), K.Dim, 8) ] ]
		];
		for (const FRow& R : Rows)
		{
			if (R.This == 0.0f && R.Was == 0.0f)
			{
				continue;
			}
			auto Fmt = [&R](float V) { return V == 0.0f ? FString(TEXT("-")) : R.bKg ? FString::Printf(TEXT("%.1f kg"), V) : FString::Printf(TEXT("%g"), V); };
			const float Delta = R.This - R.Was;
			const bool bBetter = R.bLowerIsBetter ? Delta < 0.0f : Delta > 0.0f;
			const FLinearColor DC = Delta == 0.0f ? K.Dim : bBetter ? UpColour : DownColour;
			Table->AddSlot().AutoHeight().Padding(0, 2)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f)[ Label(R.Name, K.Dim, 9) ]
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(70.0f).HAlign(HAlign_Right)[ Str(Fmt(R.This), Body(14), K.Ink) ] ]
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(80.0f).HAlign(HAlign_Right)[ Str(Worn ? Fmt(R.Was) : FString(), Body(14), K.Dim) ] ]
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(60.0f).HAlign(HAlign_Right)[ Str(Worn && Delta != 0.0f ? (R.bKg ? FString::Printf(TEXT("%+.1f"), Delta) : FString::Printf(TEXT("%+g"), Delta)) : FString(), Body(14), DC) ] ]
			];
		}
		Card->AddSlot().AutoHeight().Padding(16, 4, 16, 8)[ Table ];

		// The change, as one number: green when it is better than what you wear (or the slot is empty), red when worse
		// (2026-11-28, Zoe: "just show the plus numbers in green and the subtractive numbers in red").
		const int32 Delta = GearScore(Def) - (Worn ? GearScore(*Worn) : 0);
		const FLinearColor DeltaColour = Delta > 0 ? UpColour : Delta < 0 ? DownColour : K.Dim;
		Card->AddSlot().AutoHeight().Padding(16, 0, 16, 8)
		[ Str(Delta == 0 ? FString(TEXT("+0")) : FString::Printf(TEXT("%+d"), Delta), Head(30, 0), DeltaColour) ];
		if (Def.bIsCursed)
		{
			Card->AddSlot().AutoHeight().Padding(16, 0, 16, 8)
			[
				SNew(SBorder).BorderImage(Box(DCCMenu::WithAlpha(DownColour, 0.15f), DownColour, 1.0f)).Padding(FMargin(10.0f, 6.0f))
				[ Str(TEXT("CURSED. Once it is on, it has opinions."), Body(13), DownColour, true) ]
			];
		}
		if (!Def.Description.IsEmpty())
		{
			Card->AddSlot().AutoHeight().Padding(16, 0, 16, 8)[ Str(FString::Printf(TEXT("\"%s\""), *Def.Description.ToString()), Body(13), K.Dim, true) ];
		}
		Card->AddSlot().AutoHeight().Padding(16, 0, 16, 12)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f)[ Label(FString::Printf(TEXT("%.1f kg   %d G"), Def.MassKilograms, Def.GoldValue), K.Dim, 9) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Label(Footer, K.Accent, 9) ]
		];
		return SNew(SBox).WidthOverride(440.0f)[ Card ];
	}

	TSharedRef<SToolTip> CardTip(const TSharedRef<SWidget>& Content)
	{
		const FLook& K = L();
		return SNew(SToolTip)
			.BorderImage(Box(K.Fill, DCCMenu::WithAlpha(K.Accent, 0.6f), 1.0f))
			.TextMargin(FMargin(0.0f))
			[ Content ];
	}

	// ---- skills --------------------------------------------------------------------------------------------------

	FString SkillCode(const FString& Name)
	{
		TArray<FString> Words;
		Name.ParseIntoArray(Words, TEXT(" "));
		FString Code;
		for (const FString& W : Words)
		{
			if (!W.IsEmpty() && FChar::IsAlpha(W[0]) && Code.Len() < 2)
			{
				Code.AppendChar(W[0]);
			}
		}
		if (Code.Len() < 2 && Name.Len() >= 2)
		{
			Code = Name.Left(2);
		}
		return Code.ToUpper();
	}

	int32 GroupOf(EDCCSkillArchetype A)
	{
		switch (A)
		{
		case EDCCSkillArchetype::Damage:
		case EDCCSkillArchetype::Debuff:
			return 0;
		case EDCCSkillArchetype::Heal:
		case EDCCSkillArchetype::Buff:
		case EDCCSkillArchetype::Summon:
			return 1;
		case EDCCSkillArchetype::UtilityMovement:
		case EDCCSkillArchetype::UtilityEnvironment:
			return 2;
		default:
			return 3;
		}
	}
	const TCHAR* GroupName(int32 Group)
	{
		static const TCHAR* Names[] = { TEXT("Attacks & dirty tricks"), TEXT("Support & summons"), TEXT("Movement & the world"), TEXT("Checks & lore") };
		return Names[FMath::Clamp(Group, 0, 3)];
	}

	/** "Repo Driver, level 3" for every class that teaches this skill. */
	TArray<FString> TaughtBy(FName SkillId)
	{
		TArray<FString> Out;
		for (const DCCBasicClasses::FClass& Job : DCCBasicClasses::All())
		{
			for (const DCCBasicClasses::FNode& Node : Job.Nodes)
			{
				if (Node.Level > 0 && Node.SkillId && SkillId.ToString().Equals(Node.SkillId, ESearchCase::IgnoreCase))
				{
					Out.Add(FString::Printf(TEXT("%s, level %d"), Job.Name, Node.Level));
				}
			}
		}
		return Out;
	}

	/** Classes ranked for this crawler: the ones whose lessons they already use first. Same rule as the Canvas page. */
	int32 JobScore(const ADCCCharacterBase* C, const DCCBasicClasses::FClass& Job)
	{
		int32 Score = 0;
		if (!C || !C->Skills)
		{
			return 0;
		}
		for (const DCCBasicClasses::FNode& Node : Job.Nodes)
		{
			if (!Node.SkillId || !Node.SkillId[0])
			{
				continue;
			}
			for (const FDCCKnownSkill& Known : C->Skills->KnownSkills)
			{
				if (Known.SkillId.ToString().Equals(Node.SkillId, ESearchCase::IgnoreCase))
				{
					Score += FMath::Max(1, Known.Rank);
				}
			}
		}
		return Score;
	}

	FString PerLevelLine(const DCCBasicClasses::FClass& Job)
	{
		TArray<FString> Bits;
		auto Add = [&Bits](int32 V, const TCHAR* N) { if (V) { Bits.Add(FString::Printf(TEXT("%s +%d%%"), N, V)); } };
		Add(Job.MeleePerLevel, TEXT("Melee")); Add(Job.RangedPerLevel, TEXT("Ranged")); Add(Job.SpellPerLevel, TEXT("Spells"));
		Add(Job.HealPerLevel, TEXT("Heals"));
		if (Job.TakenPerLevel) { Bits.Add(FString::Printf(TEXT("Damage taken -%d%%"), Job.TakenPerLevel)); }
		return Bits.Num() ? FString::Join(Bits, TEXT("   ")) + TEXT(" per level") : FString();
	}
}

void UDCCCharacterSheetWidget::NativeConstruct()
{
	Super::NativeConstruct();
	Opened = 0.0f;
	LastSignature.Reset();
	BuiltPage = -1; // a fresh open starts at the top
	ClassPreview = -1;
}

ADCCCharacterBase* UDCCCharacterSheetWidget::Crawler() const
{
	const APlayerController* PC = GetOwningPlayer();
	return PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
}

TSharedRef<SWidget> UDCCCharacterSheetWidget::RebuildWidget()
{
	SAssignNew(Root, SBox);
	Refresh();
	return Root.ToSharedRef();
}

namespace
{
	/** Every scroll box under Root, in tree order (the same order each time a page is built). */
	void GatherScrolls(const TSharedRef<SWidget>& Widget, TArray<TSharedRef<SScrollBox>>& Out)
	{
		if (Widget->GetType() == FName(TEXT("SScrollBox")))
		{
			Out.Add(StaticCastSharedRef<SScrollBox>(Widget));
		}
		FChildren* Children = Widget->GetChildren();
		for (int32 i = 0; Children && i < Children->Num(); ++i)
		{
			GatherScrolls(Children->GetChildAt(i), Out);
		}
	}
}

void UDCCCharacterSheetWidget::Refresh()
{
	if (Root.IsValid())
	{
		// A click rebuilds the page, and a new scroll box starts at the top: clicking an achievement low in the list
		// threw you back up every time (2026-11-30). Same page, same boxes in the same order, so put each back.
		TArray<float> Offsets;
		if (BuiltPage == Page)
		{
			TArray<TSharedRef<SScrollBox>> Old;
			GatherScrolls(Root.ToSharedRef(), Old);
			for (const TSharedRef<SScrollBox>& Scroll : Old)
			{
				Offsets.Add(Scroll->GetScrollOffset());
			}
		}
		BuiltLook = DCCLook::Index();
		LastSignature = Signature();
		BuiltPage = Page;
		Root->SetContent(BuildContent());
		if (Offsets.Num())
		{
			TArray<TSharedRef<SScrollBox>> Fresh;
			GatherScrolls(Root.ToSharedRef(), Fresh);
			for (int32 i = 0; i < Fresh.Num() && i < Offsets.Num(); ++i)
			{
				Fresh[i]->SetScrollOffset(Offsets[i]);
			}
		}
	}
}

bool UDCCCharacterSheetWidget::GetCanvasHole(FVector2D& OutPixelPos, FVector2D& OutPixelSize) const
{
	OutPixelPos = HolePixelPos;
	OutPixelSize = HolePixelSize;
	return IsCanvasPage(Page) && Hole.IsValid() && HolePixelSize.X > 50.0f && HolePixelSize.Y > 50.0f;
}

void UDCCCharacterSheetWidget::SetPage(int32 InPage)
{
	if (!(InPage == 0 || InPage == 1 || InPage == 2 || InPage == 5 || IsCanvasPage(InPage)))
	{
		InPage = 0;
	}
	if (InPage != Page)
	{
		Page = InPage;
		ClassPreview = -1;
		Refresh();
	}
}

FString UDCCCharacterSheetWidget::Signature() const
{
	// What changes the layout (not the live bars): the page and its picks, scores, points, class, perks, gear, the bag,
	// skills, drinks, stowed bodies and loot boxes.
	const ADCCCharacterBase* C = Crawler();
	if (!C || !C->Stats)
	{
		return TEXT("-");
	}
	FString S = FString::Printf(TEXT("P%d|F%d|B%d|%s|V%d|%d|%d|%d|C%d|"), Page, SkillFilter, BagSlotFilter, *SelectedSkill.ToString(), ClassPreview,
		C->Stats->Level, C->Stats->GetUnspentStatPoints(), C->Stats->Gold, DCCBasicClasses::IndexOf(C));
	// The "Claimed" card appears and goes away on its own clock.
	S += (FPlatformTime::Seconds() - LastClaimAt < 10.0) ? TEXT("K1|") : TEXT("K0|");
	S += C->Skills && C->Skills->bAutoPotions ? TEXT("A1|") : TEXT("A0|"); // the auto-drink button's label
	S += SelectedAchievement.ToString() + TEXT("|");
	for (int32 i = 0; i < int32(EDCCAbility::MAX); ++i)
	{
		S += FString::Printf(TEXT("%d,"), C->Stats->GetEnhanced().GetScore(EDCCAbility(i)));
	}
	for (int32 Tier = 0; Tier < DCCClassPerks::TierCount; ++Tier)
	{
		S += FString::Printf(TEXT("p%d"), DCCClassPerks::Picked(C, Tier));
	}
	if (C->Equipment)
	{
		for (int32 i = 0; i < int32(EDCCEquipmentSlot::MAX); ++i)
		{
			S += C->Equipment->GetEquippedId(EDCCEquipmentSlot(i)).ToString() + TEXT(",");
		}
	}
	if (C->Inventory)
	{
		S += FString::Printf(TEXT("|%d|%d|%d"), C->Inventory->Items.Num(), C->Inventory->StowedConsumables.Num(), C->Inventory->StowedRemains.Num());
		for (const FDCCInventoryItem& Item : C->Inventory->Items)
		{
			S += Item.EquipmentItemId.ToString();
		}
		for (const FDCCStowedConsumable& Drink : C->Inventory->StowedConsumables)
		{
			S += FString::Printf(TEXT("d%d"), Drink.Quantity);
		}
		for (int32 Count : C->Inventory->LootBoxCounts)
		{
			S += FString::Printf(TEXT("b%d"), Count);
		}
	}
	if (C->Wallet)
	{
		S += FString::Printf(TEXT("pet%d"), int32(C->Wallet->PetFlags)); // the pet carrier's button
	}
	if (Page == 1 && C->Skills)
	{
		for (const FString& Pin : C->Skills->BeltPins)
		{
			S += Pin;
		}
		for (const FDCCKnownSkill& Known : C->Skills->KnownSkills)
		{
			S += FString::Printf(TEXT("%s%d%d%d"), *Known.SkillId.ToString(), Known.Rank, Known.bAdvancementMark ? 1 : 0, FMath::FloorToInt(Known.Practice * 50.0f));
		}
	}
	if (C->Carry && C->Carry->CarriedPickup)
	{
		S += TEXT("|held") + C->Carry->CarriedPickup->GetName();
	}
	if (Page == 5 && C->Achievements)
	{
		TArray<FName> Pending;
		C->Achievements->GetPendingRewardIds(Pending);
		S += FString::Printf(TEXT("|A%d|%d|%s"), C->Achievements->GetUnlockedCount(), Pending.Num(), *SelectedAchievement.ToString());
		const UEnum* Stats = StaticEnum<EDCCAchievementStat>();
		for (int32 i = 0; Stats && i < Stats->NumEnums() - 1; ++i)
		{
			S += FString::Printf(TEXT(",%d"), C->Achievements->GetStatTotal(EDCCAchievementStat(Stats->GetValueByIndex(i))));
		}
	}
	if (Page == 2 && C->GetWorld())
	{
		for (TActorIterator<ADCCSummonedAlly> It(C->GetWorld()); It; ++It)
		{
			if (C->IsMyAllyInReach(*It) && It->Equipment)
			{
				S += It->GetName();
				for (int32 i = 0; i < int32(EDCCEquipmentSlot::MAX); ++i)
				{
					S += It->Equipment->GetEquippedId(EDCCEquipmentSlot(i)).ToString();
				}
			}
		}
		S += GiveTo.IsValid() ? GiveTo->GetName() : FString(TEXT("-"));
	}
	S += QuickSignature;
	return S;
}

void UDCCCharacterSheetWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Pump(InDeltaTime);
}

// The sheet's per-frame work (2026-11-30). It lived in NativeTick, but a C++ UUserWidget is not promised a tick: in Zoe's
// game it stopped after the menu was rebuilt, so gear changes never redrew, the CRAWLERS / SOCIAL / SETTINGS pages
// (drawn into the hole measured here) vanished, and clicks on stale buttons did nothing. The HUD now calls this every frame
// the sheet is up (ADCCHUD::DrawHUDContents); NativeTick still calls it too, and it runs at most once a frame.
void UDCCCharacterSheetWidget::Pump(float InDeltaTime)
{
	if (LastPumpFrame == GFrameCounter)
	{
		return;
	}
	LastPumpFrame = GFrameCounter;
	// It fades up and settles over a fifth of a second.
	Opened = FMath::Min(1.0f, Opened + InDeltaTime / 0.2f);
	const float Ease = 1.0f - FMath::Square(1.0f - Opened);
	SetRenderOpacity(Ease);
	SetRenderTranslation(FVector2D(0.0f, 16.0f * (1.0f - Ease)));
	if (OnQuickActions)
	{
		TArray<TPair<FString, FString>> Quick;
		FString Hint;
		OnQuickActions(Quick, Hint);
		FString Q = Hint;
		for (const TPair<FString, FString>& B : Quick) { Q += B.Key; }
		QuickSignature = Q;
	}
	if (BuiltLook != DCCLook::Index() || Signature() != LastSignature)
	{
		// How often the page rebuilds, and what changed (a page that rebuilds every frame eats clicks).
		static double LastSaid = 0.0;
		static int32 Rebuilds = 0;
		++Rebuilds;
		const double NowT = FPlatformTime::Seconds();
		if (NowT - LastSaid > 1.0)
		{
			const FString Fresh = Signature();
			int32 At = 0;
			while (At < Fresh.Len() && At < LastSignature.Len() && Fresh[At] == LastSignature[At]) { ++At; }
			UE_LOG(LogTemp, Log, TEXT("[DCC Sheet] %d rebuilds in the last %.1f s; changed at %d: '%s' was '%s'"), Rebuilds, NowT - LastSaid, At,
				*Fresh.Mid(FMath::Max(0, At - 10), 40), *LastSignature.Mid(FMath::Max(0, At - 10), 40));
			LastSaid = NowT;
			Rebuilds = 0;
		}
		Refresh();
	}
	// Where the Canvas page goes this frame (SETTINGS, SOCIAL), in viewport pixels.
	if (Hole.IsValid() && IsCanvasPage(Page))
	{
		const FGeometry& G = Hole->GetTickSpaceGeometry();
		FVector2D TopLeft, BottomRight, Unused;
		USlateBlueprintLibrary::AbsoluteToViewport(this, G.GetAbsolutePosition(), TopLeft, Unused);
		USlateBlueprintLibrary::AbsoluteToViewport(this, G.GetAbsolutePosition() + G.GetAbsoluteSize(), BottomRight, Unused);
		HolePixelPos = TopLeft;
		HolePixelSize = BottomRight - TopLeft;
	}
	else
	{
		HolePixelSize = FVector2D::ZeroVector;
	}
}

namespace
{
	// The red dots (Zoe, 2026-12-05: "a little red dot on the menus when you have an unclaimed achievement or unopened
	// lootboxes"): on the ACHIEVEMENTS tab while a reward waits to be claimed, on LOOT BOXES while a box is sealed.
	int32 SealedBoxes(const ADCCCharacterBase* C)
	{
		int32 Boxes = 0;
		if (C && C->Inventory)
		{
			for (uint8 Tier = 1; Tier < uint8(EDCCLootBoxTier::MAX); ++Tier)
			{
				Boxes += C->Inventory->GetLootBoxCount(EDCCLootBoxTier(Tier));
			}
		}
		return Boxes;
	}

	int32 UnclaimedRewards(const ADCCCharacterBase* C)
	{
		TArray<FName> Pending;
		if (C && C->Achievements)
		{
			C->Achievements->GetPendingRewardIds(Pending);
		}
		return Pending.Num();
	}

	/** Skins earned and not looked at yet (the SKINS tab's red dot). */
	int32 UnseenSkins(const ADCCCharacterBase* C)
	{
		if (!C || !C->Wallet || !C->GetPlayerState())
		{
			return 0;
		}
		return DCCCosmetics::UnseenSkins(C->GetPlayerState()->GetPlayerName(), C->Wallet->Owned);
	}

	/** A small red dot for a button's top-right corner, shown while When() holds. */
	TSharedRef<SWidget> RedDot(TFunction<bool()> When)
	{
		return SNew(SBox).WidthOverride(12.0f).HeightOverride(12.0f)
			.Visibility_Lambda([When]() { return When() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				SNew(SBorder).BorderImage(DCCMenu::Rounded(FLinearColor(0.95f, 0.12f, 0.12f), 6.0f, FLinearColor(1, 1, 1, 0.9f), 1.5f))
			];
	}
}

TSharedRef<SWidget> UDCCCharacterSheetWidget::BuildNav()
{
	const FLook& K = L();
	TWeakObjectPtr<UDCCCharacterSheetWidget> Self(this);
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 40, 0)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[ Str(TEXT("DUNGEON CRAWLER "), Head(22, 80), K.Ink) ]
		+ SHorizontalBox::Slot().AutoWidth()[ Str(TEXT("DENVER"), Head(22, 80), K.Accent) ]
	];
	struct FTab { int32 Index; const TCHAR* Name; };
	static const FTab TabList[] = { { 0, TEXT("CHARACTER") }, { 1, TEXT("SKILLS") }, { 2, TEXT("INVENTORY") },
		{ 11, TEXT("SOCIAL") }, { 12, TEXT("CRAWLERS") }, { 14, TEXT("QUESTS") }, { 13, TEXT("SKINS") }, { 5, TEXT("ACHIEVEMENTS") }, { 10, TEXT("SETTINGS") } };
	for (const FTab& T : TabList)
	{
		const bool bOn = T.Index == Page;
		const int32 Index = T.Index;
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SButton)
				.ButtonStyle(FlatStyle())
				.ContentPadding(FMargin(12.0f, 4.0f))
				.OnClicked_Lambda([Self, Index]()
				{
					if (Self.IsValid() && Self->OnTabRequested) { Self->OnTabRequested(Index); }
					return FReply::Handled();
				})
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Str(T.Name, Head(17, 60), bOn ? K.Ink : K.Dim) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
					[ SNew(SBox).HeightOverride(3.0f)[ SNew(SImage).Image(Box(bOn ? K.Accent : FLinearColor::Transparent)) ] ]
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top)
			[
				RedDot([Self, Index]() { return Self.IsValid() && ((Index == 5 && UnclaimedRewards(Self->Crawler()) > 0) || (Index == 13 && UnseenSkins(Self->Crawler()) > 0)
					|| (Index == 14 && ADCCHUD::UnclaimedBounties(Self->Crawler()) > 0)); })
			]
		];
	}
	Row->AddSlot().FillWidth(1.0f)[ SNew(SSpacer) ];
	Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)
	[
		SNew(SBorder).BorderImage(Box(LiveColour)).Padding(FMargin(10.0f, 3.0f))[ Str(TEXT("LIVE"), Head(15, 80), FLinearColor::White) ]
	];
	Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
	[
		Action(TEXT("Close  [Tab]"), K.Dim, FOnClicked::CreateLambda([Self]()
		{
			if (Self.IsValid() && Self->OnCloseRequested) { Self->OnCloseRequested(); }
			return FReply::Handled();
		}))
	];
	// The rare actions that used to have keys (LOOT BOXES, PARTY, CHAT, POSE BENCH ...), as on the old menu's top row.
	TSharedRef<SHorizontalBox> QuickRow = SNew(SHorizontalBox);
	FString QuickHint;
	if (OnQuickActions)
	{
		TArray<TPair<FString, FString>> Quick;
		OnQuickActions(Quick, QuickHint);
		for (const TPair<FString, FString>& B : Quick)
		{
			const FName Command(*(FString(TEXT("Quick|")) + B.Value));
			const bool bHot = B.Key.Contains(TEXT("NOW"));
			const bool bBoxes = B.Value == TEXT("Loot");
			QuickRow->AddSlot().AutoWidth().Padding(0, 0, 8, 0)
			[
				SNew(SOverlay)
				+ SOverlay::Slot().Padding(0, 4, 4, 0)
				[
					Action(B.Key, bHot ? WarnColour : K.Accent, FOnClicked::CreateLambda([Self, Command]()
					{
						if (Self.IsValid() && Self->OnHudCommand) { Self->OnHudCommand(Command); }
						return FReply::Handled();
					}), bHot)
				]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top)
				[
					RedDot([Self, bBoxes]() { return bBoxes && Self.IsValid() && SealedBoxes(Self->Crawler()) > 0; })
				]
			];
		}
	}
	QuickRow->AddSlot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(8, 0, 0, 0)[ Str(QuickHint, Body(13), WarnColour) ];
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[ Row ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[ QuickRow ]
		+ SVerticalBox::Slot().AutoHeight()[ Hairline(0.1f) ];
}

TSharedRef<SWidget> UDCCCharacterSheetWidget::BuildCrawlerCard(ADCCCharacterBase* C, bool bCompact)
{
	const FLook& K = L();
	TWeakObjectPtr<ADCCCharacterBase> Weak(C);
	UDCCStatsComponent* Stats = C->Stats;
	const DCCBasicClasses::FClass* MyClass = DCCBasicClasses::Find(C);
	const FString Name = C->DisplayName.IsEmpty() ? (C->GetPlayerState() ? C->GetPlayerState()->GetPlayerName() : TEXT("Crawler")) : C->DisplayName.ToString();
	const FString ClassLine = FString::Printf(TEXT("%s · LEVEL %d"), MyClass ? *FString(MyClass->Name).ToUpper() : TEXT("NO CLASS YET"), Stats->Level);

	auto Vital = [Weak](int32 Which)
	{
		return TAttribute<TOptional<float>>::CreateLambda([Weak, Which]() -> TOptional<float>
		{
			const ADCCCharacterBase* P = Weak.Get();
			if (!P || !P->Stats) { return 0.0f; }
			const UDCCStatsComponent* S = P->Stats;
			return Which == 0 ? float(S->CurrentHitPoints) / FMath::Max(1, S->MaxHitPoints)
				: Which == 1 ? float(S->CurrentManaPoints) / FMath::Max(1, S->MaxManaPoints)
				: Which == 2 ? S->CurrentStamina / FMath::Max(1.0f, S->MaxStamina)
				: (S->ExperienceToNextLevel > 0 ? float(S->ExperiencePoints) / S->ExperienceToNextLevel : 1.0f);
		});
	};
	auto VitalText = [Weak](int32 Which)
	{
		return TAttribute<FText>::CreateLambda([Weak, Which]()
		{
			const ADCCCharacterBase* P = Weak.Get();
			if (!P || !P->Stats) { return FText(); }
			const UDCCStatsComponent* S = P->Stats;
			return FText::FromString(Which == 0 ? FString::Printf(TEXT("%d / %d"), S->CurrentHitPoints, S->MaxHitPoints)
				: Which == 1 ? FString::Printf(TEXT("%d / %d"), S->CurrentManaPoints, S->MaxManaPoints)
				: Which == 2 ? FString::Printf(TEXT("%.0f / %.0f"), S->CurrentStamina, S->MaxStamina)
				: S->IsAtMaxLevel() ? FString(TEXT("MAX")) : FString::Printf(TEXT("%d / %d XP"), S->ExperiencePoints, S->ExperienceToNextLevel));
		});
	};

	TSharedRef<SVerticalBox> Out = SNew(SVerticalBox);
	Out->AddSlot().AutoHeight().Padding(0, 0, 0, 12)
	[
		SNew(SBorder).BorderImage(Box(K.Panel, DCCMenu::WithAlpha(K.Ink, 0.06f), 1.0f)).Padding(FMargin(20.0f, 16.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Label(TEXT("Crawler"), K.Dim) ]
			+ SVerticalBox::Slot().AutoHeight()[ Str(Name.ToUpper(), Head(bCompact ? 34 : 44, 40), K.Ink) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[ Str(ClassLine, Head(17, 60), MyClass ? MyClass->Colour : K.Accent) ]
			+ SVerticalBox::Slot().AutoHeight()[ Bar(TEXT("Experience"), Vital(3), VitalText(3), K.Accent, 8.0f) ]
		]
	];
	Out->AddSlot().AutoHeight().Padding(0, 0, 0, 12)
	[
		SNew(SBorder).BorderImage(Box(K.Panel, DCCMenu::WithAlpha(K.Ink, 0.06f), 1.0f)).Padding(FMargin(20.0f, 14.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[ Bar(TEXT("Health"), Vital(0), VitalText(0), FLinearColor(FColor(0xE5, 0x48, 0x3E))) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[ Bar(TEXT("Mana"), Vital(1), VitalText(1), FLinearColor(FColor(0x4F, 0x7B, 0xE8))) ]
			+ SVerticalBox::Slot().AutoHeight()[ Bar(TEXT("Stamina"), Vital(2), VitalText(2), FLinearColor(FColor(0x5F, 0xC4, 0x7A))) ]
		]
	];
	return Out;
}

TSharedRef<SWidget> UDCCCharacterSheetWidget::BuildContent()
{
	const FLook& K = L();
	ADCCCharacterBase* C = Crawler();
	if (!C || !C->Stats)
	{
		return SNew(SSpacer);
	}

	if (IsCanvasPage(Page))
	{
		// SETTINGS and SOCIAL: the nav on its own fill, then a see-through hole the Canvas HUD draws the page into
		// (ADCCHUD::DrawHUDContents fills the hole first, so the two read as one window). Clicks pass through it.
		SAssignNew(Hole, SBox).Visibility(EVisibility::HitTestInvisible);
		return SNew(SBox).Padding(FMargin(28.0f, 24.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBorder).BorderImage(Box(K.Fill, DCCMenu::WithAlpha(K.Accent, 0.35f), 1.0f)).Padding(FMargin(30.0f, 20.0f, 30.0f, 12.0f))
					[ BuildNav() ]
				]
				+ SVerticalBox::Slot().FillHeight(1.0f)[ Hole.ToSharedRef() ]
			];
	}
	Hole.Reset();

	TSharedRef<SWidget> PageBody = Page == 1 ? BuildSkillsPage(C) : Page == 2 ? BuildInventoryPage(C) : Page == 5 ? BuildAchievementsPage(C) : BuildCharacterPage(C);

	TSharedRef<SWidget> Window = SNew(SBorder)
		.BorderImage(Box(K.Fill, DCCMenu::WithAlpha(K.Accent, 0.35f), 1.0f))
		.Padding(FMargin(30.0f, 20.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 18)[ BuildNav() ]
			+ SVerticalBox::Slot().FillHeight(1.0f)[ PageBody ]
		];

	// The whole screen, with a margin, so a page has room for three columns.
	return SNew(SBox).Padding(FMargin(28.0f, 24.0f))[ Window ];
}

// ---- CHARACTER ------------------------------------------------------------------------------------------------------

TSharedRef<SWidget> UDCCCharacterSheetWidget::BuildCharacterPage(ADCCCharacterBase* C)
{
	const FLook& K = L();
	TWeakObjectPtr<ADCCCharacterBase> Weak(C);
	UDCCStatsComponent* Stats = C->Stats;
	UDCCRuleset* Rules = Stats->GetRuleset();

	// ---- the scores: the number, where it comes from, what it does on a roll ----
	static const TCHAR* Does[] = { TEXT("Melee hits, lifting"), TEXT("Mana, spells"), TEXT("Health"), TEXT("Evade, speed"), TEXT("Charm, heals") };
	const int32 Unspent = Stats->GetUnspentStatPoints();
	TSharedRef<SVerticalBox> Scores = SNew(SVerticalBox);
	if (Unspent > 0)
	{
		Scores->AddSlot().AutoHeight().Padding(0, 0, 0, 10)
		[ Str(FString::Printf(TEXT("%d stat point%s to spend"), Unspent, Unspent == 1 ? TEXT("") : TEXT("s")), Body(16), UpColour) ];
	}
	for (int32 i = 0; i < 5; ++i)
	{
		const EDCCAbility Ability = EDCCAbility(i);
		const int32 Score = Stats->GetEnhanced().GetScore(Ability);
		const int32 Base = Stats->AbilityScores.GetScore(Ability);
		const int32 Extra = Score - Base;
		const int32 Mod = Stats->GetAbilityModifier(Ability);
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(74.0f)[ Str(AbilityShort(Ability), Head(30, 40), K.Accent) ] ]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Str(Does[i], Body(16), K.Ink) ]
				+ SVerticalBox::Slot().AutoHeight()[ Str(Extra ? FString::Printf(TEXT("%d base  %+d gear & buffs"), Base, Extra) : FString::Printf(TEXT("%d base"), Base), Body(12), Extra > 0 ? UpColour : Extra < 0 ? DownColour : K.Dim) ]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0)[ Str(FString::FromInt(Score), Head(40, 0), K.Ink) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(64.0f).HAlign(HAlign_Right)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[ Str(FString::Printf(TEXT("+%d"), Mod), Head(22, 0), UpColour) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[ Label(TEXT("to rolls"), K.Dim, 8) ]
				]
			];
		if (Unspent > 0)
		{
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(12, 0, 0, 0)
			[
				Action(TEXT("+ Raise"), UpColour, FOnClicked::CreateLambda([Weak, Ability]()
				{
					if (ADCCCharacterBase* P = Weak.Get()) { if (P->Stats) { P->Stats->Server_RaiseAbility(Ability); } }
					return FReply::Handled();
				}), true)
			];
		}
		Scores->AddSlot().AutoHeight().Padding(0, 4)[ Row ];
		Scores->AddSlot().AutoHeight().Padding(0, 4)[ Hairline(0.05f) ];
	}
	const int32 Evade = Rules ? Rules->GetDefenceValue(Stats->GetEnhanced(), Stats->Level, C->Equipment ? C->Equipment->GetEvadeBonus() : 0) : 0;
	const float Lift = Rules ? Rules->GetCarryMassLimit(Stats->GetEnhanced()) : 0.0f;
	auto Fact = [&K](const FString& Name, const FString& Value, const FLinearColor& Colour)
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Label(Name, K.Dim, 9) ]
			+ SVerticalBox::Slot().AutoHeight()[ Str(Value, Head(28, 20), Colour) ];
	};
	Scores->AddSlot().AutoHeight().Padding(0, 12, 0, 0)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f)[ Fact(TEXT("Evade"), FString::FromInt(Evade), K.Ink) ]
		+ SHorizontalBox::Slot().FillWidth(1.0f)[ Fact(TEXT("Lifts"), FString::Printf(TEXT("%.0f KG"), Lift), K.Ink) ]
		+ SHorizontalBox::Slot().FillWidth(1.0f)[ Fact(TEXT("Gold"), FString::Printf(TEXT("%d G"), Stats->Gold), GoldColour) ]
	];
	Scores->AddSlot().AutoHeight().Padding(0, 12, 0, 0)
	[ Str(TEXT("A score's modifier is what gets added to a d20. Low scores never subtract: they just stop helping."), Body(12), K.Dim, true) ];

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(0.85f).Padding(0, 0, 16, 0)[ SNew(SScrollBox) + SScrollBox::Slot()[ BuildCrawlerCard(C, false) ] ]
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 16, 0)[ SNew(SScrollBox) + SScrollBox::Slot()[ Section(TEXT("Scores"), Scores, K.Accent, TEXT("base + gear")) ] ]
		+ SHorizontalBox::Slot().FillWidth(1.35f)[ SNew(SScrollBox) + SScrollBox::Slot()[ BuildClassPanel(C) ] ];
}

TSharedRef<SWidget> UDCCCharacterSheetWidget::BuildClassPanel(ADCCCharacterBase* C)
{
	const FLook& K = L();
	TWeakObjectPtr<ADCCCharacterBase> Weak(C);
	TWeakObjectPtr<UDCCCharacterSheetWidget> Self(this);
	const TArray<DCCBasicClasses::FClass>& Classes = DCCBasicClasses::All();
	const int32 Mine = DCCBasicClasses::IndexOf(C);
	const int32 Level = C->Stats ? C->Stats->Level : 1;

	// One class's lessons and spells, as a ladder: what you have, what is next, what is locked.
	auto Ladder = [&K, Level](const DCCBasicClasses::FClass& Job, bool bMine)
	{
		TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		bool bShownNext = false;
		for (const DCCBasicClasses::FNode& Node : Job.Nodes)
		{
			if (Node.Level <= 0)
			{
				continue;
			}
			const bool bHave = bMine && Level >= Node.Level;
			const bool bNext = bMine && !bHave && !bShownNext;
			bShownNext |= bNext;
			const FString Kind = Node.Level >= 7 ? TEXT("SPELL") : TEXT("LESSON");
			const FString State = !bMine ? Kind : bHave ? FString(TEXT("LEARNED")) : bNext ? FString(TEXT("NEXT")) : FString(TEXT("LOCKED"));
			const FLinearColor StateColour = !bMine ? K.Dim : bHave ? UpColour : bNext ? K.Accent : DCCMenu::WithAlpha(K.Dim, 0.6f);
			Rows->AddSlot().AutoHeight().Padding(0, 3)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0, 0, 12, 0)
				[
					SNew(SBox).WidthOverride(46.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Label(TEXT("Level"), K.Dim, 7) ]
						+ SVerticalBox::Slot().AutoHeight()[ Str(FString::FromInt(Node.Level), Head(24, 0), bHave || !bMine ? K.Ink : K.Dim) ]
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Str(Node.Title, Body(16), bHave || !bMine ? K.Ink : K.Dim) ]
					+ SVerticalBox::Slot().AutoHeight()[ Str(Node.Line ? Node.Line : TEXT(""), Body(12), K.Dim, true) ]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)[ Label(State, StateColour, 8) ]
			];
		}
		return Rows;
	};

	TSharedRef<SVerticalBox> Out = SNew(SVerticalBox);
	if (Mine >= 0 && Classes.IsValidIndex(Mine))
	{
		const DCCBasicClasses::FClass& Job = Classes[Mine];
		TSharedRef<SVerticalBox> Top = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Str(FString(Job.Name).ToUpper(), Head(40, 40), Job.Colour) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 8)[ Str(Job.Blurb, Body(15), K.Ink, true) ]
			+ SVerticalBox::Slot().AutoHeight()[ Str(DCCBasicClasses::BonusLine(C), Head(18, 30), UpColour, true) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)[ Str(PerLevelLine(Job) + TEXT(" (full rate to level 5, half after)"), Body(12), K.Dim, true) ];
		if (const DCCBasicClasses::FNode* Next = DCCBasicClasses::NextLesson(C))
		{
			Top->AddSlot().AutoHeight().Padding(0, 10, 0, 0)
			[ Str(FString::Printf(TEXT("Next: %s at level %d."), Next->Title, Next->Level), Body(14), K.Accent) ];
		}
		Out->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[ Section(TEXT("Your class"), Top, Job.Colour, TEXT("one per crawler")) ];
		Out->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[ Section(TEXT("Lessons and spells"), Ladder(Job, true), Job.Colour, TEXT("lessons 1-5 · spells 7-20")) ];

		// Perks: four tiers, two cards each. The first pick is free; changing it costs gold.
		TSharedRef<SVerticalBox> Perks = SNew(SVerticalBox);
		const int32 Gold = C->Stats ? C->Stats->Gold : 0;
		for (int32 Tier = 0; Tier < DCCClassPerks::TierCount; ++Tier)
		{
			const int32 At = DCCClassPerks::TierLevel(Tier);
			const int32 Chosen = DCCClassPerks::Picked(C, Tier);
			const int32 Fee = DCCClassPerks::SwapFee(Tier);
			const bool bOpen = Level >= At;
			Perks->AddSlot().AutoHeight().Padding(0, 6, 0, 4)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)[ Label(FString::Printf(TEXT("Level %d"), At), bOpen ? K.Accent : K.Dim, 10) ]
				+ SHorizontalBox::Slot().FillWidth(1.0f)
				[ Label(!bOpen ? FString(TEXT("locked")) : Chosen < 0 ? FString(TEXT("pick one, free")) : FString::Printf(TEXT("changing costs %d gold"), Fee), !bOpen ? K.Dim : Chosen < 0 ? UpColour : K.Dim, 9) ]
			];
			TSharedRef<SUniformGridPanel> Pair = SNew(SUniformGridPanel).SlotPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
			for (int32 Option = 0; Option < 2; ++Option)
			{
				const DCCClassPerks::FPerk* Perk = DCCClassPerks::Get(Mine, Tier, Option);
				if (!Perk)
				{
					continue;
				}
				const bool bOn = Chosen == Option;
				const bool bCanPick = bOpen && !bOn && (Chosen < 0 || Gold >= Fee);
				const FString Verb = !bOpen ? FString(TEXT("LOCKED")) : bOn ? FString(TEXT("KEPT")) : Chosen < 0 ? FString(TEXT("PICK")) : FString::Printf(TEXT("SWAP %dG"), Fee);
				const int32 T = Tier, O = Option;
				Pair->AddSlot(Option, 0)
				[
					SNew(SButton)
					.ButtonStyle(TileStyle(Job.Colour, bOn))
					.ContentPadding(FMargin(12.0f, 10.0f))
					.IsEnabled(bCanPick || bOn)
					.OnClicked_Lambda([Weak, T, O]()
					{
						if (ADCCCharacterBase* P = Weak.Get())
						{
							if (UDCCClassComponent* Comp = P->FindComponentByClass<UDCCClassComponent>()) { Comp->Server_PickPerk(T, O); }
						}
						return FReply::Handled();
					})
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f)[ Str(Perk->Name, Body(16), bOpen ? K.Ink : K.Dim) ]
							+ SHorizontalBox::Slot().AutoWidth()[ Label(Verb, bOn ? UpColour : bCanPick ? K.Accent : K.Dim, 8) ]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ Str(DCCClassPerks::EffectLine(*Perk), Body(13), bOpen ? UpColour : K.Dim, true) ]
						+ SVerticalBox::Slot().AutoHeight()[ Str(Perk->Blurb, Body(12), K.Dim, true) ]
					]
				];
			}
			Perks->AddSlot().AutoHeight()[ Pair ];
		}
		const int32 Waiting = DCCClassPerks::Unpicked(C);
		Out->AddSlot().AutoHeight()[ Section(TEXT("Perks"), Perks, Job.Colour, Waiting > 0 ? FString::Printf(TEXT("%d to pick"), Waiting) : FString(TEXT("levels 4 · 8 · 12 · 16"))) ];
		return Out;
	}

	// ---- no class yet: every class as a card, the ones that match what you already do first ----
	TArray<int32> Order;
	for (int32 i = 0; i < Classes.Num(); ++i)
	{
		Order.Add(i);
	}
	Order.StableSort([C, &Classes](int32 A, int32 B) { return JobScore(C, Classes[A]) > JobScore(C, Classes[B]); });

	TSharedRef<SVerticalBox> Cards = SNew(SVerticalBox);
	Cards->AddSlot().AutoHeight().Padding(0, 0, 0, 10)
	[ Str(TEXT("A class is a whole kind of action, not one trick. It stays with you. Levels 1-5 teach its lessons (real skills), 7-20 its spells, and 4, 8, 12 and 16 offer a perk."), Body(14), K.Ink, true) ];
	for (int32 i : Order)
	{
		const DCCBasicClasses::FClass& Job = Classes[i];
		const bool bFits = JobScore(C, Job) > 0;
		const bool bOpen = ClassPreview == i;
		const int32 Index = i;
		TSharedRef<SVerticalBox> CardBody = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f)[ Str(FString(Job.Name).ToUpper(), Head(26, 40), Job.Colour) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Label(bFits ? TEXT("Fits what you do") : TEXT(""), UpColour, 8) ]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[ Str(Job.Blurb, Body(14), K.Ink, true) ]
			+ SVerticalBox::Slot().AutoHeight()[ Str(PerLevelLine(Job), Body(12), UpColour, true) ];
		if (bOpen)
		{
			CardBody->AddSlot().AutoHeight().Padding(0, 10, 0, 6)[ Hairline() ];
			CardBody->AddSlot().AutoHeight()[ Ladder(Job, false) ];
			CardBody->AddSlot().AutoHeight().Padding(0, 10, 0, 0).HAlign(HAlign_Left)
			[
				Action(FString::Printf(TEXT("Become a %s"), Job.Name), Job.Colour, FOnClicked::CreateLambda([Weak, Self, Index]()
				{
					if (ADCCCharacterBase* P = Weak.Get()) { if (P->Wallet) { P->Wallet->Server_ChooseStarterKit(Index); } }
					if (Self.IsValid()) { Self->ClassPreview = -1; }
					return FReply::Handled();
				}), true)
			];
		}
		else
		{
			TArray<FString> Names;
			for (const DCCBasicClasses::FNode& Node : Job.Nodes)
			{
				if (Node.Level > 0) { Names.Add(Node.Title); }
			}
			CardBody->AddSlot().AutoHeight().Padding(0, 4, 0, 0)[ Str(FString::Printf(TEXT("Teaches: %s"), *FString::Join(Names, TEXT(", "))), Body(12), K.Dim, true) ];
		}
		Cards->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
		[
			SNew(SButton)
			.ButtonStyle(TileStyle(Job.Colour, bOpen))
			.ContentPadding(FMargin(14.0f, 10.0f))
			.OnClicked_Lambda([Self, Index]()
			{
				if (Self.IsValid()) { Self->ClassPreview = Self->ClassPreview == Index ? -1 : Index; Self->Refresh(); }
				return FReply::Handled();
			})
			[ CardBody ]
		];
	}
	Out->AddSlot().AutoHeight()[ Section(TEXT("Pick a class"), Cards, K.Accent, TEXT("click one to see it all")) ];
	return Out;
}

// ---- SKILLS ---------------------------------------------------------------------------------------------------------

TSharedRef<SWidget> UDCCCharacterSheetWidget::BuildSkillsPage(ADCCCharacterBase* C)
{
	const FLook& K = L();
	TWeakObjectPtr<ADCCCharacterBase> Weak(C);
	TWeakObjectPtr<UDCCCharacterSheetWidget> Self(this);
	UDCCSkillComponent* Skills = C->Skills;
	if (!Skills)
	{
		return Str(TEXT("No skills on this body."), Body(16), K.Dim);
	}
	UDCCRuleset* Rules = C->Stats ? C->Stats->GetRuleset() : nullptr;
	const int32 Cap = Rules ? Rules->GetMaxSkillRank() : 15;

	// Every skill: the table's rows, plus anything known that is not in it.
	struct FEntry { FName Id; FDCCSkillDef Def; const FDCCKnownSkill* Known = nullptr; int32 KnownIndex = -1; };
	TArray<FEntry> Entries;
	TSet<FName> Seen;
	if (Skills->SkillTable)
	{
		for (const FName& Row : Skills->SkillTable->GetRowNames())
		{
			FEntry E;
			E.Id = Row;
			if (Skills->FindSkill(Row, E.Def))
			{
				Entries.Add(E);
				Seen.Add(Row);
			}
		}
	}
	// The class spells live in code (Skills/DCCSpellBook), not the table; list them too, or Feedback Loop and the rest
	// only appear once someone already knows them.
	for (const FDCCSkillDef& Spell : DCCSpellBook::All())
	{
		if (!Seen.Contains(Spell.SkillId))
		{
			FEntry E;
			E.Id = Spell.SkillId;
			Skills->FindSkill(Spell.SkillId, E.Def);
			Entries.Add(E);
			Seen.Add(Spell.SkillId);
		}
	}
	for (int32 i = 0; i < Skills->KnownSkills.Num(); ++i)
	{
		const FDCCKnownSkill& Known = Skills->KnownSkills[i];
		if (!Seen.Contains(Known.SkillId))
		{
			FEntry E;
			E.Id = Known.SkillId;
			Skills->FindSkill(Known.SkillId, E.Def);
			Entries.Add(E);
			Seen.Add(Known.SkillId);
		}
	}
	int32 Trained = 0;
	const FEntry* Best = nullptr;
	for (FEntry& E : Entries)
	{
		for (int32 i = 0; i < Skills->KnownSkills.Num(); ++i)
		{
			if (Skills->KnownSkills[i].SkillId == E.Id)
			{
				E.Known = &Skills->KnownSkills[i];
				E.KnownIndex = i;
			}
		}
		if (E.Known)
		{
			++Trained;
			Best = !Best || E.Known->Rank > Best->Known->Rank ? &E : Best;
		}
	}
	const int32 Unlearned = Entries.Num() - Trained;
	int32 NotHooked = 0;
	for (const FEntry& E : Entries)
	{
		NotHooked += DCCSkillStatus::For(E.Def).Status != DCCSkillStatus::EStatus::Works ? 1 : 0;
	}
	auto NameOf = [](const FEntry& E) { return E.Def.DisplayName.IsEmpty() ? E.Id.ToString() : E.Def.DisplayName.ToString(); };

	// The selection: what was clicked, else the first known skill, else the first row.
	const FEntry* Selected = nullptr;
	for (const FEntry& E : Entries)
	{
		Selected = E.Id == SelectedSkill ? &E : Selected;
	}
	if (!Selected)
	{
		for (const FEntry& E : Entries)
		{
			if (E.Known) { Selected = &E; break; }
		}
	}
	if (!Selected && Entries.Num())
	{
		Selected = &Entries[0];
	}

	// ---- the header: title and filters ----
	auto Filter = [this, Self, &K](int32 Which, const FString& Caption)
	{
		const bool bOn = SkillFilter == Which;
		return SNew(SButton)
			.ButtonStyle(DCCMenu::ButtonStyle(K.Accent, bOn))
			.ContentPadding(FMargin(14.0f, 5.0f))
			.OnClicked_Lambda([Self, Which]() { if (Self.IsValid()) { Self->SkillFilter = Which; Self->Refresh(); } return FReply::Handled(); })
			[ Label(Caption, bOn ? FLinearColor(0.05f, 0.04f, 0.03f) : K.Ink, 10) ];
	};
	TSharedRef<SWidget> Header = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 20, 0)[ Str(TEXT("SKILLS"), Head(40, 40), K.Ink) ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)[ Filter(0, FString::Printf(TEXT("All · %d"), Entries.Num())) ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)[ Filter(1, FString::Printf(TEXT("Trained · %d"), Trained)) ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)[ Filter(2, FString::Printf(TEXT("Unlearned · %d"), Unlearned)) ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Filter(3, FString::Printf(TEXT("To fill in · %d"), NotHooked)) ];

	// ---- the grid, by group ----
	TSharedRef<SScrollBox> Grid = SNew(SScrollBox);
	for (int32 Group = 0; Group < 4; ++Group)
	{
		TArray<const FEntry*> InGroup;
		int32 Learned = 0;
		for (const FEntry& E : Entries)
		{
			if (GroupOf(E.Def.Archetype) != Group) { continue; }
			Learned += E.Known ? 1 : 0;
			if ((SkillFilter == 1 && !E.Known) || (SkillFilter == 2 && E.Known)
				|| (SkillFilter == 3 && DCCSkillStatus::For(E.Def).Status == DCCSkillStatus::EStatus::Works)) { continue; }
			InGroup.Add(&E);
		}
		if (InGroup.IsEmpty())
		{
			continue;
		}
		// Known first, highest rank first; then the rest by name.
		InGroup.StableSort([&NameOf](const FEntry& A, const FEntry& B)
		{
			if (!!A.Known != !!B.Known) { return !!A.Known; }
			if (A.Known && B.Known && A.Known->Rank != B.Known->Rank) { return A.Known->Rank > B.Known->Rank; }
			return NameOf(A) < NameOf(B);
		});
		Grid->AddSlot().Padding(0, 6, 0, 6)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f)[ Label(GroupName(Group), K.Accent, 11) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Label(FString::Printf(TEXT("%d / %d learned"), Learned, Learned + (int32)Algo::CountIf(Entries, [Group](const FEntry& E) { return !E.Known && GroupOf(E.Def.Archetype) == Group; })), K.Dim, 9) ]
		];
		TSharedRef<SUniformGridPanel> Tiles = SNew(SUniformGridPanel).SlotPadding(FMargin(0.0f, 0.0f, 8.0f, 8.0f));
		for (int32 n = 0; n < InGroup.Num(); ++n)
		{
			const FEntry& E = *InGroup[n];
			const bool bKnown = E.Known != nullptr;
			const bool bSel = Selected && Selected->Id == E.Id;
			const FName Id = E.Id;
			const FString Name = NameOf(E);
			const FString Sub = bKnown
				? FString::Printf(TEXT("%s · Rank %d / %d"), AbilityShort(E.Def.CastingAbility), E.Known->Rank, Cap)
				: FString::Printf(TEXT("%s · %s"), AbilityShort(E.Def.CastingAbility), E.Def.bCanAttemptUntrained ? TEXT("unlearned, can try") : TEXT("unlearned"));
			TSharedRef<SVerticalBox> Tile = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)
					[
						SNew(SBox).WidthOverride(42.0f).HeightOverride(42.0f)
						[
							SNew(SBorder).BorderImage(Box(K.Fill, DCCMenu::WithAlpha(bKnown ? K.Accent : K.Dim, 0.45f), 1.0f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
							[ Str(SkillCode(Name), Head(18, 20), bKnown ? K.Accent : K.Dim) ]
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Str(Name, Body(16), bKnown ? K.Ink : K.Dim) ]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth()[ Label(Sub, K.Dim, 8) ]
							+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0, 0, 0)
							[
								Label(DCCSkillStatus::For(E.Def).Status == DCCSkillStatus::EStatus::Works ? FString() : FString(TEXT("· ")) + DCCSkillStatus::Label(DCCSkillStatus::For(E.Def).Status),
									DCCSkillStatus::For(E.Def).Status == DCCSkillStatus::EStatus::Partly ? WarnColour : DownColour, 8)
							]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[ Str(bKnown ? FString::Printf(TEXT("%02d"), E.Known->Rank) : FString(), Head(30, 0), K.Accent) ]
				];
			if (bKnown)
			{
				Tile->AddSlot().AutoHeight().Padding(0, 6, 0, 0)[ MiniBar(E.Known->Practice, K.Accent, 3.0f) ];
			}
			Tiles->AddSlot(n % 3, n / 3)
			[
				SNew(SButton)
				.ButtonStyle(TileStyle(K.Accent, bSel))
				.ContentPadding(FMargin(10.0f, 8.0f))
				.OnClicked_Lambda([Self, Id]() { if (Self.IsValid()) { Self->SelectedSkill = Id; Self->Refresh(); } return FReply::Handled(); })
				[ Tile ]
			];
		}
		// Keep three columns even when a group has one or two skills.
		for (int32 n = InGroup.Num(); n < 3; ++n)
		{
			Tiles->AddSlot(n, 0)[ SNew(SSpacer) ];
		}
		Grid->AddSlot()[ Tiles ];
	}

	// ---- the detail card ----
	TSharedRef<SVerticalBox> Detail = SNew(SVerticalBox);
	if (Selected)
	{
		const FEntry& E = *Selected;
		const FDCCSkillDef& D = E.Def;
		const bool bKnown = E.Known != nullptr;
		const int32 Rank = bKnown ? E.Known->Rank : 0;
		const FString Name = NameOf(E);
		const FString Kind = FString::Printf(TEXT("%s · %s · %s"),
			*UEnum::GetDisplayValueAsText(D.Archetype).ToString(), *UEnum::GetDisplayValueAsText(D.Targeting).ToString(), AbilityShort(D.CastingAbility));
		Detail->AddSlot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)
			[
				SNew(SBox).WidthOverride(64.0f).HeightOverride(64.0f)
				[
					SNew(SBorder).BorderImage(Box(K.Fill, DCCMenu::WithAlpha(K.Accent, 0.6f), 1.0f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
					[ Str(SkillCode(Name), Head(28, 20), bKnown ? K.Accent : K.Dim) ]
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Str(Name.ToUpper(), Head(34, 30), K.Ink, true) ]
				+ SVerticalBox::Slot().AutoHeight()[ Label(Kind, K.Dim, 9) ]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
			[
				SNew(SBorder).BorderImage(Box(bKnown ? K.Accent : DCCMenu::WithAlpha(K.Dim, 0.4f))).Padding(FMargin(10.0f, 3.0f))
				[ Label(bKnown ? FString::Printf(TEXT("Rank %d / %d"), Rank, Cap) : FString(TEXT("Unlearned")), FLinearColor(0.05f, 0.04f, 0.03f), 9) ]
			]
		];
		if (!D.FlavorText.IsEmpty())
		{
			Detail->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[ Str(D.FlavorText.ToString(), Body(14), K.Dim, true) ];
		}
		// What it really does in the game today (Skills/DCCSkillStatus, Docs/skills-audit.md).
		{
			const DCCSkillStatus::FStatus Status = DCCSkillStatus::For(D);
			const FLinearColor SC = Status.Status == DCCSkillStatus::EStatus::Works ? UpColour : Status.Status == DCCSkillStatus::EStatus::Partly ? WarnColour : DownColour;
			Detail->AddSlot().AutoHeight().Padding(0, 12, 0, 0)
			[
				SNew(SBorder).BorderImage(Box(DCCMenu::WithAlpha(SC, 0.08f), DCCMenu::WithAlpha(SC, 0.5f), 1.0f)).Padding(FMargin(10.0f, 6.0f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)[ Label(FString(TEXT("In game: ")) + DCCSkillStatus::Label(Status.Status), SC, 9) ]
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)[ Str(Status.Note, Body(13), K.Ink, true) ]
				]
			];
		}

		// The belt number (2026-11-30): pick which key this skill is on, like a WoW action bar.
		if (bKnown && !D.bIsPassive && D.Archetype != EDCCSkillArchetype::Check)
		{
			const int32 Pinned = Skills->GetBeltPin(E.Id);
			const FName SkillId = E.Id;
			TSharedRef<SHorizontalBox> Keys = SNew(SHorizontalBox);
			auto KeyButton = [&](const FString& Caption, int32 Key)
			{
				const bool bOn = Pinned == Key;
				Keys->AddSlot().AutoWidth().Padding(0, 0, 4, 0)
				[
					SNew(SButton)
					.ButtonStyle(DCCMenu::ButtonStyle(K.Accent, bOn))
					.ContentPadding(FMargin(Key == 0 ? 10.0f : 9.0f, 4.0f))
					.OnClicked_Lambda([Weak, Self, SkillId, Key]()
					{
						if (Weak.IsValid() && Weak->Skills) { Weak->Skills->Server_SetBeltPin(SkillId, Key); }
						if (Self.IsValid()) { Self->Refresh(); }
						return FReply::Handled();
					})
					[ Label(Caption, bOn ? FLinearColor(0.05f, 0.04f, 0.03f) : K.Ink, 10) ]
				];
			};
			KeyButton(TEXT("AUTO"), 0);
			for (int32 Number = 1; Number <= 9; ++Number)
			{
				KeyButton(FString::FromInt(Number), Number);
			}
			Detail->AddSlot().AutoHeight().Padding(0, 12, 0, 0)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Label(TEXT("Belt key"), K.Dim, 9) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)[ Keys ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)[ Str(TEXT("The number you press for it. AUTO leaves it where the belt puts it; picking a number someone else holds swaps them back."), Body(12), K.Dim, true) ]
			];
		}

		// Practice: real numbers from the component (ticks per rank = base + per-rank x rank, one tick per interval).
		if (bKnown)
		{
			const float Ticks = FMath::Max(1.0f, Skills->PracticeTicksBase + Skills->PracticeTicksPerRank * Rank);
			const int32 Left = FMath::CeilToInt((1.0f - E.Known->Practice) * Ticks);
			const bool bCapped = Rank >= Cap;
			Detail->AddSlot().AutoHeight().Padding(0, 14, 0, 4)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f)[ Label(TEXT("Practice"), K.Dim, 9) ]
				+ SHorizontalBox::Slot().AutoWidth()[ Str(bCapped ? FString(TEXT("At the rank cap")) : FString::Printf(TEXT("%d%% · about %d more uses to Rank %d"), FMath::FloorToInt(E.Known->Practice * 100.0f), Left, Rank + 1), Body(14), K.Ink) ]
			];
			Detail->AddSlot().AutoHeight()[ MiniBar(bCapped ? 1.0f : E.Known->Practice, K.Accent, 10.0f) ];
			Detail->AddSlot().AutoHeight().Padding(0, 4, 0, 0)
			[ Str(FString::Printf(TEXT("One use counts every %.0f s. Rank %d to %d needs %.0f uses."), Skills->PracticeInterval, Rank, Rank + 1, Ticks), Body(12), K.Dim, true) ];
			if (E.Known->bAdvancementMark)
			{
				Detail->AddSlot().AutoHeight().Padding(0, 4, 0, 0)
				[ Str(TEXT("Marked: you used it this floor, so clearing a fight rolls a d20 for a free rank."), Body(12), UpColour, true) ];
			}
		}

		// What it does at this rank.
		TSharedRef<SVerticalBox> Facts = SNew(SVerticalBox);
		auto Fact = [&Facts, &K](const FString& Name, const FString& Value, const FString& Note = FString())
		{
			Facts->AddSlot().AutoHeight().Padding(0, 3)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)[ Label(Name, K.Dim, 9) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Str(Value, Head(20, 0), K.Ink) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(110.0f).HAlign(HAlign_Right)[ Str(Note, Body(12), UpColour) ] ]
			];
			Facts->AddSlot().AutoHeight()[ Hairline(0.05f) ];
		};
		if (D.bIsPassive) { Fact(TEXT("Passive"), TEXT("ALWAYS ON")); }
		if (D.ManaCost > 0) { Fact(TEXT("Mana"), FString::FromInt(D.ManaCost)); }
		if (D.CooldownSeconds > 0.0f) { Fact(TEXT("Cooldown"), FString::Printf(TEXT("%.0f s"), D.CooldownSeconds)); }
		if (D.CastTimeSeconds > 0.0f) { Fact(TEXT("Cast time (rooted)"), FString::Printf(TEXT("%.1f s"), D.CastTimeSeconds)); }
		if (D.Targeting != EDCCSkillTargeting::Self && D.Range > 0.0f)
		{
			const float Now = DCCSkillReach::Base(D) + D.RangePerRank * FMath::Max(0, Rank - 1);
			Fact(TEXT("Range"), FString::Printf(TEXT("%.1f m"), Now / 100.0f), D.RangePerRank > 0.0f ? FString::Printf(TEXT("+%.1f m a rank"), D.RangePerRank / 100.0f) : FString());
		}
		if (D.Targeting != EDCCSkillTargeting::Self && D.Targeting != EDCCSkillTargeting::SingleTarget && D.Radius > 0.0f)
		{
			Fact(TEXT("Area"), FString::Printf(TEXT("%.1f m"), D.Radius / 100.0f));
		}
		if ((D.Archetype == EDCCSkillArchetype::Damage || D.Archetype == EDCCSkillArchetype::Heal) && D.PowerDie > 0)
		{
			Fact(D.Archetype == EDCCSkillArchetype::Heal ? TEXT("Heals") : TEXT("Damage"), FString::Printf(TEXT("1D%d + %s"), D.PowerDie, AbilityShort(D.CastingAbility)));
		}
		if (D.EffectDuration > 0.0f) { Fact(TEXT("Lasts"), FString::Printf(TEXT("%.0f s"), D.EffectDuration)); }
		if (D.DifficultyClass > 0) { Fact(TEXT("Difficulty"), FString::FromInt(D.DifficultyClass)); }
		const int32 Mod = C->Stats ? C->Stats->GetAbilityModifier(D.CastingAbility) : 0;
		Fact(TEXT("Your roll"), bKnown ? FString::Printf(TEXT("D20 + %d + %d"), Mod, Rank) : FString::Printf(TEXT("2D20 LOW + %d"), Mod),
			bKnown ? FString(TEXT("stat + rank")) : FString(TEXT("untrained")));
		Detail->AddSlot().AutoHeight().Padding(0, 16, 0, 4)[ Label(bKnown ? FString::Printf(TEXT("At rank %d"), Rank) : FString(TEXT("What it does")), K.Accent, 10) ];
		Detail->AddSlot().AutoHeight()[ Facts ];

		// Abilities by rank (Skills/DCCSkillMilestones.h): what this skill starts doing at a rank, on top of the roll.
		const TArrayView<const DCCSkillMilestones::FMilestone> Milestones = DCCSkillMilestones::For(E.Id);
		if (Milestones.Num())
		{
			Detail->AddSlot().AutoHeight().Padding(0, 16, 0, 4)[ Label(TEXT("Abilities by rank"), K.Accent, 10) ];
			bool bShownNext = false;
			for (const DCCSkillMilestones::FMilestone& M : Milestones)
			{
				const bool bHave = Rank >= M.Rank;
				const bool bNext = !bHave && !bShownNext;
				bShownNext |= bNext;
				Detail->AddSlot().AutoHeight().Padding(0, 4)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0, 0, 12, 0)
					[
						SNew(SBox).WidthOverride(40.0f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ Label(TEXT("Rank"), K.Dim, 7) ]
							+ SVerticalBox::Slot().AutoHeight()[ Str(FString::FromInt(M.Rank), Head(24, 0), bHave ? K.Accent : K.Dim) ]
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Str(M.Name, Body(16), bHave ? K.Ink : K.Dim) ]
						+ SVerticalBox::Slot().AutoHeight()[ Str(M.Line, Body(12), K.Dim, true) ]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)
					[ Label(bHave ? TEXT("Yours") : bNext ? TEXT("Next") : TEXT("Locked"), bHave ? UpColour : bNext ? K.Accent : DCCMenu::WithAlpha(K.Dim, 0.6f), 8) ]
				];
			}
		}

		// How to get it, or more of it.
		const TArray<FString> Teachers = TaughtBy(E.Id);
		TArray<FString> Ways;
		if (!bKnown)
		{
			Ways.Add(D.bCanAttemptUntrained
				? FString::Printf(TEXT("Try it. Untrained attempts roll at Disadvantage; %d of them and it is yours at Rank 1."), Skills->UntrainedTicksToLearn)
				: FString(TEXT("A spell: it cannot be tried untrained. A class, a book or a boon has to teach it.")));
		}
		if (Teachers.Num())
		{
			Ways.Add(FString::Printf(TEXT("Taught by: %s."), *FString::Join(Teachers, TEXT("; "))));
		}
		if (Ways.Num())
		{
			Detail->AddSlot().AutoHeight().Padding(0, 14, 0, 4)[ Label(bKnown ? TEXT("Also taught by") : TEXT("How to learn"), K.Accent, 10) ];
			for (const FString& W : Ways)
			{
				Detail->AddSlot().AutoHeight().Padding(0, 2)[ Str(W, Body(14), K.Ink, true) ];
			}
		}

		// Put it on the belt (1-9). Slot 0 is the basic attack, which is always there.
		if (bKnown && E.KnownIndex > 0 && !D.bIsPassive)
		{
			const int32 KnownIndex = E.KnownIndex;
			Detail->AddSlot().AutoHeight().Padding(0, 16, 0, 0).HAlign(HAlign_Left)
			[
				Action(TEXT("Put on the belt"), K.Accent, FOnClicked::CreateLambda([Weak, KnownIndex]()
				{
					if (ADCCCharacterBase* P = Weak.Get()) { P->DCCPutSkillOnBelt(KnownIndex); }
					return FReply::Handled();
				}), true)
			];
		}
	}

	// ---- the side column: the summary and how growth works ----
	const float T1 = Skills->PracticeTicksBase + Skills->PracticeTicksPerRank * 1.0f;
	const float T14 = Skills->PracticeTicksBase + Skills->PracticeTicksPerRank * float(FMath::Max(1, Cap - 1));
	TSharedRef<SWidget> Summary = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ Str(FString::FromInt(Trained), Head(48, 0), K.Ink) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[ Label(TEXT("Trained"), K.Dim, 10) ]
		+ SVerticalBox::Slot().AutoHeight()[ Str(FString::FromInt(Unlearned), Head(48, 0), K.Ink) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[ Label(TEXT("Unlearned"), K.Dim, 10) ]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Str(Best ? FString::Printf(TEXT("R%d"), Best->Known->Rank) : FString(TEXT("-")), Head(28, 0), K.Accent) ]
				+ SVerticalBox::Slot().AutoHeight()[ Label(Best ? FString::Printf(TEXT("Best · %s"), *NameOf(*Best)) : FString(TEXT("Best")), K.Dim, 8) ]
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Str(FString::Printf(TEXT("R%d"), Cap), Head(28, 0), K.Accent) ]
				+ SVerticalBox::Slot().AutoHeight()[ Label(TEXT("Rank cap"), K.Dim, 8) ]
			]
		];
	TSharedRef<SWidget> Growth = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[ Str(FString::Printf(TEXT("Use it. Every use fills the practice bar a little (once every %.0f s). A full bar is a rank."), Skills->PracticeInterval), Body(14), K.Ink, true) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[ Str(FString::Printf(TEXT("Higher ranks need more. Rank 1 to 2 takes %.0f uses; rank %d to %d takes %.0f."), T1, Cap - 1, Cap, T14), Body(14), K.Ink, true) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[ Str(TEXT("Clear a fight. A skill you used that floor rolls a d20 against its rank for a free one."), Body(14), K.Ink, true) ]
		+ SVerticalBox::Slot().AutoHeight()[ Str(TEXT("Try the unknown. Untrained attempts are allowed (at Disadvantage), except spells."), Body(14), K.Ink, true) ];
	TSharedRef<SWidget> Note = SNew(SBorder).BorderImage(Box(K.Panel)).Padding(FMargin(16.0f, 12.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Label(TEXT("System · note"), K.Accent2, 9) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
			[ Str(FString::Printf(TEXT("You have learned %d thing%s. The audience has noticed the other %d."), Trained, Trained == 1 ? TEXT("") : TEXT("s"), Unlearned), Body(15), K.Ink, true) ]
		];

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.9f).Padding(0, 0, 16, 0)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[ Header ]
			+ SVerticalBox::Slot().FillHeight(1.0f)[ Grid ]
		]
		+ SHorizontalBox::Slot().FillWidth(1.25f).Padding(0, 0, 16, 0)
		[ SNew(SScrollBox) + SScrollBox::Slot()[ Section(TEXT("Skill"), Detail, K.Accent) ] ]
		+ SHorizontalBox::Slot().FillWidth(0.75f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot().Padding(0, 0, 0, 12)[ Section(TEXT("Crawler"), Summary, K.Accent) ]
			+ SScrollBox::Slot().Padding(0, 0, 0, 12)[ Section(TEXT("How skills grow"), Growth, K.Accent) ]
			+ SScrollBox::Slot()[ Note ]
		];
}

// ---- INVENTORY ------------------------------------------------------------------------------------------------------

TSharedRef<SWidget> UDCCCharacterSheetWidget::BuildInventoryPage(ADCCCharacterBase* C)
{
	const FLook& K = L();
	TWeakObjectPtr<ADCCCharacterBase> Weak(C);
	TWeakObjectPtr<UDCCCharacterSheetWidget> Self(this);
	UDCCInventoryComponent* Inv = C->Inventory;
	UDCCRuleset* Rules = C->Stats->GetRuleset();
	const float Lift = Rules ? Rules->GetCarryMassLimit(C->Stats->GetEnhanced()) : 0.0f;

	// ---- equipped: five slots and the weapon summary ----
	float WornMass = 0.0f;
	auto SlotTile = [&](EDCCEquipmentSlot EquipSlot, float ArtSize = 112.0f)
	{
		const FName Id = C->Equipment ? C->Equipment->GetEquippedId(EquipSlot) : NAME_None;
		FDCCEquipmentDef Def;
		const bool bHas = FindGear(C, Id, Def);
		WornMass += bHas ? Def.MassKilograms : 0.0f;
		const FLinearColor RC = bHas ? DCCItemToast::RarityColour(Def.Rarity) : K.Dim;
		const uint8 SlotIndex = uint8(EquipSlot);
		TSharedRef<SVerticalBox> Col = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 6)[ Label(SlotName(EquipSlot), K.Accent, 9) ];
		// Click a slot to show only gear for it in the bag; click it again for everything (2026-12-07, Vaughn's idea).
		const bool bFiltering = BagSlotFilter == int32(SlotIndex);
		TSharedRef<SButton> Art = SNew(SButton)
			.ButtonStyle(TileStyle(RC, bFiltering))
			.ContentPadding(FMargin(2.0f))
			.OnClicked_Lambda([Self, SlotIndex]()
			{
				if (Self.IsValid())
				{
					Self->BagSlotFilter = Self->BagSlotFilter == int32(SlotIndex) ? -1 : int32(SlotIndex);
					Self->Refresh();
				}
				return FReply::Handled();
			})
			[ ItemArt(Id, ArtSize, RC) ];
		if (bHas)
		{
			Art->SetToolTip(TSharedPtr<IToolTip>(CardTip(ItemCard(Def, Id, nullptr, bFiltering ? TEXT("worn · click to show the whole bag") : TEXT("worn · click to show only this slot in the bag")))));
		}
		else
		{
			Art->SetToolTipText(FText::FromString(bFiltering ? TEXT("Click to show the whole bag.") : TEXT("Click to show only gear for this slot in your bag.")));
		}
		Col->AddSlot().AutoHeight().HAlign(HAlign_Center)[ Art ];
		Col->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 0)[ Str(bHas ? Def.DisplayName.ToString() : FString(TEXT("empty")), Body(15), bHas ? RC : K.Dim, true) ];
		Col->AddSlot().AutoHeight().HAlign(HAlign_Center)[ Str(bHas ? BonusText(Def) : FString(), Body(12), K.Dim) ];
		if (bHas)
		{
			Col->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 0)
			[
				Action(TEXT("Unequip"), K.Dim, FOnClicked::CreateLambda([Weak, SlotIndex]()
				{
					UE_LOG(LogTemp, Log, TEXT("[DCC Equip] sheet: Unequip clicked, slot %d (%s)"), SlotIndex, Weak.IsValid() ? TEXT("crawler ok") : TEXT("no crawler"));
					if (ADCCCharacterBase* P = Weak.Get()) { P->DCCUnequipSlot(SlotIndex); }
					return FReply::Handled();
				}))
			];
		}
		return SNew(SBox).Padding(FMargin(4.0f, 6.0f))[ Col ];
	};
	FDCCEquipmentDef Weapon;
	const bool bWeapon = FindGear(C, C->Equipment ? C->Equipment->GetEquippedId(EDCCEquipmentSlot::MainHand) : NAME_None, Weapon) && Weapon.WeaponDamageDie > 0;
	FString WeaponSkill = Weapon.WeaponSkillId.ToString();
	FDCCSkillDef WeaponSkillDef;
	if (!Weapon.WeaponSkillId.IsNone() && C->Skills && C->Skills->FindSkill(Weapon.WeaponSkillId, WeaponSkillDef) && !WeaponSkillDef.DisplayName.IsEmpty())
	{
		WeaponSkill = WeaponSkillDef.DisplayName.ToString();
	}
	TSharedRef<SWidget> WeaponCard = SNew(SBorder).BorderImage(Box(K.Card, DCCMenu::WithAlpha(K.Ink, 0.08f), 1.0f)).Padding(FMargin(12.0f, 14.0f)).HAlign(HAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Label(TEXT("Weapon"), K.Accent, 9) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Str(bWeapon ? FString::Printf(TEXT("1D%d"), Weapon.WeaponDamageDie) : FString(TEXT("FISTS")), Head(44, 0), K.Ink) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Label(bWeapon ? UEnum::GetDisplayValueAsText(Weapon.WeaponDamageType).ToString() : FString(TEXT("bare hands")), K.Dim, 9) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Str(bWeapon ? FString::Printf(TEXT("avg %.1f%s"), (Weapon.WeaponDamageDie + 1) * 0.5f, Weapon.WeaponSkillId.IsNone() ? TEXT("") : *FString::Printf(TEXT(" · %s"), *WeaponSkill)) : FString(), Body(12), K.Accent2) ]
		];
	// In your hands: a carried pickup is not equipped, so it gets its own tile (2026-11-28).
	TSharedRef<SWidget> Hands = SNew(SSpacer);
	if (C->Carry && C->Carry->CarriedPickup)
	{
		const ADCCPickup* P = C->Carry->CarriedPickup;
		FDCCEquipmentDef HeldDef;
		const bool bGear = FindGear(C, P->EquipmentItemId, HeldDef);
		const FLinearColor RC = bGear ? DCCItemToast::RarityColour(HeldDef.Rarity) : K.Accent2;
		const FString HeldName = P->DisplayName.IsEmpty() ? P->GetClass()->GetName() : P->DisplayName.ToString();
		TSharedRef<SHorizontalBox> Buttons = SNew(SHorizontalBox);
		if (bGear)
		{
			Buttons->AddSlot().AutoWidth().Padding(0, 0, 6, 0)
			[
				Action(TEXT("Equip"), UpColour, FOnClicked::CreateLambda([Weak]()
				{
					if (ADCCCharacterBase* Pawn = Weak.Get()) { Pawn->Server_EquipCarried(); }
					return FReply::Handled();
				}), true)
			];
		}
		Buttons->AddSlot().AutoWidth().Padding(0, 0, 6, 0)
		[
			Action(TEXT("Stow in bag"), K.Accent, FOnClicked::CreateLambda([Weak]()
			{
				if (ADCCCharacterBase* Pawn = Weak.Get()) { Pawn->AttemptStow(); }
				return FReply::Handled();
			}))
		];
		Buttons->AddSlot().AutoWidth()
		[
			Action(TEXT("Drop"), K.Dim, FOnClicked::CreateLambda([Weak]()
			{
				if (ADCCCharacterBase* Pawn = Weak.Get()) { Pawn->Server_DropCarried(); }
				return FReply::Handled();
			}))
		];
		TSharedRef<SWidget> Art = ItemArt(P->EquipmentItemId, 64.0f, RC);
		if (bGear)
		{
			Art->SetToolTip(TSharedPtr<IToolTip>(CardTip(ItemCard(HeldDef, P->EquipmentItemId, nullptr, TEXT("in your hands")))));
		}
		Hands = SNew(SBorder).BorderImage(Box(K.Card, DCCMenu::WithAlpha(RC, 0.6f), 1.0f)).Padding(FMargin(12.0f, 10.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)[ Art ]
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Label(TEXT("In your hands (carried, not equipped)"), K.Accent, 9) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 6)[ Str(HeldName, Body(16), RC, true) ]
					+ SVerticalBox::Slot().AutoHeight()[ Buttons ]
				]
			];
	}

	TSharedRef<SWidget> Equipped = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ SlotTile(EDCCEquipmentSlot::Head) ]
			+ SVerticalBox::Slot().AutoHeight()[ SlotTile(EDCCEquipmentSlot::Body) ]
			+ SVerticalBox::Slot().AutoHeight()[ SlotTile(EDCCEquipmentSlot::Trinket) ]
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ SlotTile(EDCCEquipmentSlot::MainHand) ]
			+ SVerticalBox::Slot().AutoHeight()[ SlotTile(EDCCEquipmentSlot::OffHand) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(8, 10)[ WeaponCard ]
		]
		// The Prize Counter's pieces (2026-12-05): smaller tiles, one column.
		+ SHorizontalBox::Slot().FillWidth(0.7f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ SlotTile(EDCCEquipmentSlot::Back, 52.0f) ]
			+ SVerticalBox::Slot().AutoHeight()[ SlotTile(EDCCEquipmentSlot::Pauldron, 52.0f) ]
			+ SVerticalBox::Slot().AutoHeight()[ SlotTile(EDCCEquipmentSlot::Aura, 52.0f) ]
			+ SVerticalBox::Slot().AutoHeight()[ SlotTile(EDCCEquipmentSlot::Numbers, 52.0f) ]
			+ SVerticalBox::Slot().AutoHeight()[ SlotTile(EDCCEquipmentSlot::Outfit, 52.0f) ]
		];

	// ---- the bag: a grid of Capacity cells ----
	TSharedRef<SUniformGridPanel> Bag = SNew(SUniformGridPanel).SlotPadding(FMargin(0.0f, 0.0f, 10.0f, 10.0f));
	// Drinks and stowed bodies are tiles in the same grid after the items, and take slots too (2026-12-03).
	// Same gear stacks into one tile (2026-12-03): Tiles holds the first bag index of each stack.
	TArray<int32> Tiles;
	TMap<FName, int32> StackSize;
	const bool bBagFiltered = BagSlotFilter >= 0;
	if (Inv)
	{
		for (int32 j = 0; j < Inv->Items.Num(); ++j)
		{
			const FName Id = Inv->Items[j].EquipmentItemId;
			if (bBagFiltered)
			{
				FDCCEquipmentDef FilterDef;
				if (!FindGear(C, Id, FilterDef) || int32(FilterDef.Slot) != BagSlotFilter)
				{
					continue; // filtered to one slot: only gear that goes there
				}
			}
			if (Id.IsNone() || !StackSize.Contains(Id))
			{
				Tiles.Add(j);
			}
			if (!Id.IsNone())
			{
				StackSize.FindOrAdd(Id) += 1;
			}
		}
	}
	const int32 NumItems = Tiles.Num();
	const int32 NumDrinks = Inv && !bBagFiltered ? Inv->StowedConsumables.Num() : 0;
	const int32 NumBodies = Inv && !bBagFiltered ? Inv->StowedRemains.Num() : 0;
	// Filtered, the grid holds just the matches (at least one row, so "nothing for this slot" still has a place).
	const int32 Capacity = !Inv ? 0 : bBagFiltered ? FMath::Max(NumItems, 1) : FMath::Max(Inv->Capacity, Inv->UsedSlots());
	constexpr int32 Columns = 4;
	for (int32 i = 0; i < Capacity; ++i)
	{
		const bool bFilled = Inv && Tiles.IsValidIndex(i);
		const int32 DrinkIndex = i - NumItems;
		const int32 BodyIndex = i - NumItems - NumDrinks;
		if (Inv && DrinkIndex >= 0 && DrinkIndex < NumDrinks)
		{
			const FDCCStowedConsumable& Drink = Inv->StowedConsumables[DrinkIndex];
			const int32 Index = DrinkIndex;
			Bag->AddSlot(i % Columns, i / Columns)
			[
				SNew(SButton).ButtonStyle(TileStyle(K.Accent2, false)).ContentPadding(FMargin(8.0f))
				.ToolTipText(FText::FromString(TEXT("Click to drink. It is also on your belt.")))
				.OnClicked_Lambda([Weak, Index]() { if (ADCCCharacterBase* P = Weak.Get()) { P->DCCConsumeStowedDrink(Index); } return FReply::Handled(); })
				[
					SNew(SBox).HeightOverride(154.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f)[ Label(TEXT("DRINK"), K.Accent2, 9) ]
							+ SHorizontalBox::Slot().AutoWidth()[ Str(FString::Printf(TEXT("x%d"), Drink.Quantity), Head(18, 0), K.Accent) ]
						]
						+ SVerticalBox::Slot().FillHeight(1.0f).VAlign(VAlign_Center)[ Str(Drink.DisplayName.ToString(), Body(13), K.Ink, true) ]
						+ SVerticalBox::Slot().AutoHeight()[ Label(TEXT("click to drink"), K.Dim, 8) ]
					]
				]
			];
			continue;
		}
		if (Inv && BodyIndex >= 0 && BodyIndex < NumBodies)
		{
			const FDCCStowedRemains& Remains = Inv->StowedRemains[BodyIndex];
			const int32 Index = BodyIndex;
			Bag->AddSlot(i % Columns, i / Columns)
			[
				SNew(SButton).ButtonStyle(TileStyle(K.Dim, false)).ContentPadding(FMargin(8.0f))
				.ToolTipText(FText::FromString(TEXT("A stowed body. Click to dump it here; loot it where it lands.")))
				.OnClicked_Lambda([Weak, Index]() { if (ADCCCharacterBase* P = Weak.Get()) { P->DCCEmptyStowedRemains(Index); } return FReply::Handled(); })
				[
					SNew(SBox).HeightOverride(154.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Label(TEXT("STOWED"), K.Dim, 9) ]
						+ SVerticalBox::Slot().FillHeight(1.0f).VAlign(VAlign_Center)[ Str(FString::Printf(TEXT("%s (%d item%s)"), *Remains.DisplayName.ToString(), Remains.Contents.Num(), Remains.Contents.Num() == 1 ? TEXT("") : TEXT("s")), Body(13), K.Ink, true) ]
						+ SVerticalBox::Slot().AutoHeight()[ Label(TEXT("click to dump here"), K.Dim, 8) ]
					]
				]
			];
			continue;
		}
		TSharedRef<SWidget> Cell = SNew(SSpacer);
		if (bFilled)
		{
			const FDCCInventoryItem& Item = Inv->Items[Tiles[i]];
			const int32 Stack = Item.EquipmentItemId.IsNone() ? 1 : StackSize.FindRef(Item.EquipmentItemId);
			FDCCEquipmentDef Def;
			const bool bGear = FindGear(C, Item.EquipmentItemId, Def);
			const FLinearColor RC = bGear ? DCCItemToast::RarityColour(Def.Rarity) : K.Dim;
			FDCCEquipmentDef Worn;
			const bool bWorn = bGear && FindGear(C, C->Equipment->GetEquippedId(Def.Slot), Worn);
			const int32 Delta = bGear ? GearScore(Def) - (bWorn ? GearScore(Worn) : 0) : 0;
			FString Tag;
			FLinearColor TagColour = UpColour;
			if (bGear && Def.bIsCursed) { Tag = TEXT("CURSED"); TagColour = DownColour; }
			else if (bGear && Delta > 0) { Tag = FString::Printf(TEXT("+%d"), Delta); }
			else if (bGear && Delta < 0) { Tag = FString::Printf(TEXT("%d"), Delta); TagColour = DownColour; }
			const int32 Index = Tiles[i];
			TSharedRef<SWidget> Button = SNew(SButton)
				.ButtonStyle(TileStyle(RC, false))
				.ContentPadding(FMargin(8.0f))
				.IsEnabled(bGear)
				.OnClicked_Lambda([Weak, Self, Index]()
				{
					ADCCCharacterBase* P = Weak.Get();
					ADCCCharacterBase* Ally = Self.IsValid() ? Self->GiveTo.Get() : nullptr;
					UE_LOG(LogTemp, Log, TEXT("[DCC Equip] sheet: bag tile %d clicked%s"), Index, Ally ? TEXT(" (give to ally)") : TEXT(""));
					if (P && Ally && P->IsMyAllyInReach(Ally))
					{
						P->Server_GiveToAlly(Ally, Index);
					}
					else if (P)
					{
						P->DCCEquipItem(Index);
					}
					return FReply::Handled();
				})
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f)[ Label(Tag, TagColour, 9) ]
						+ SHorizontalBox::Slot().AutoWidth()[ Stack > 1 ? StaticCastSharedRef<SWidget>(Str(FString::Printf(TEXT("x%d"), Stack), Head(16, 0), K.Accent))
							: StaticCastSharedRef<SWidget>(Label(FString::Printf(TEXT("%.1f kg"), Item.MassKilograms), K.Dim, 8)) ]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4)[ ItemArt(Item.EquipmentItemId, 84.0f, RC) ]
					+ SVerticalBox::Slot().AutoHeight()[ SNew(SBox).HeightOverride(44.0f).VAlign(VAlign_Top)[ Str(Item.DisplayName.ToString(), Body(12), bGear ? K.Ink : K.Dim, true) ] ]
				];
			if (bGear)
			{
				Button->SetToolTip(TSharedPtr<IToolTip>(CardTip(ItemCard(Def, Item.EquipmentItemId, bWorn ? &Worn : nullptr, TEXT("click to equip")))));
			}
			// "Drop here" under every bag item, gear or not (2026-12-07, Zoe). One of a stack at a time.
			const FName ItemId = Item.EquipmentItemId;
			Cell = SNew(SVerticalBox)
				+ SVerticalBox::Slot().FillHeight(1.0f)[ Button ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4, 0, 0)
				[
					Action(TEXT("Drop here"), K.Dim, FOnClicked::CreateLambda([Weak, Index, ItemId]()
					{
						if (ADCCCharacterBase* P = Weak.Get()) { P->DCCDropItem(Index, ItemId); }
						return FReply::Handled();
					}))
				];
		}
		else
		{
			Cell = SNew(SBox).HeightOverride(170.0f)[ SNew(SBorder).BorderImage(Box(FLinearColor(FColor(0x07, 0x09, 0x0C, 0xC0)), DCCMenu::WithAlpha(K.Ink, 0.05f), 1.0f)) ];
		}
		Bag->AddSlot(i % Columns, i / Columns)[ Cell ];
	}

	// ---- loot boxes (drinks and stowed bodies moved into the bag grid, 2026-12-03) ----
	TSharedRef<SUniformGridPanel> Boxes = SNew(SUniformGridPanel).SlotPadding(FMargin(4.0f));
	int32 BoxTotal = 0;
	for (int32 t = 1; t <= 6; ++t)
	{
		const EDCCLootBoxTier Tier = EDCCLootBoxTier(t);
		const int32 Count = Inv ? Inv->GetLootBoxCount(Tier) : 0;
		BoxTotal += Count;
		const FLinearColor RC = DCCItemToast::RarityColour(Tier);
		Boxes->AddSlot((t - 1) % 3, (t - 1) / 3)
		[
			SNew(SBorder).BorderImage(Box(DCCMenu::WithAlpha(RC, Count ? 0.12f : 0.03f), DCCMenu::WithAlpha(RC, Count ? 0.6f : 0.15f), 1.0f)).Padding(FMargin(6.0f, 6.0f)).HAlign(HAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Str(FString::FromInt(Count), Head(26, 0), Count ? RC : DCCMenu::WithAlpha(RC, 0.35f)) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Label(DCCItemToast::RarityName(Tier), Count ? RC : DCCMenu::WithAlpha(RC, 0.35f), 8) ]
			]
		];
	}
	TSharedRef<SVerticalBox> BoxPanel = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[ Boxes ];
	if (BoxTotal > 0)
	{
		BoxPanel->AddSlot().AutoHeight().Padding(0, 8, 0, 0).HAlign(HAlign_Left)
		[
			Action(TEXT("Open boxes"), K.Accent, FOnClicked::CreateLambda([Self]()
			{
				if (Self.IsValid() && Self->OnOpenLootBoxes) { Self->OnOpenLootBoxes(); }
				return FReply::Handled();
			}), true)
		];
	}

	// ---- the bottom strip: carry weight, what is in your hands, gold ----
	const float Carried = (Inv ? Inv->GetTotalMass() : 0.0f) + WornMass;
	const float Fill = Lift > 0.0f ? Carried / Lift : 0.0f;
	FString Held;
	if (C->Carry && C->Carry->CarriedPickup)
	{
		const ADCCPickup* P = C->Carry->CarriedPickup;
		Held = FString::Printf(TEXT("Holding: %s (%.0f kg)"), P->DisplayName.IsEmpty() ? *P->GetClass()->GetName() : *P->DisplayName.ToString(), P->MassKilograms);
	}
	TSharedRef<SWidget> Strip = SNew(SBorder).BorderImage(Box(K.Panel, DCCMenu::WithAlpha(K.Ink, 0.06f), 1.0f)).Padding(FMargin(20.0f, 12.0f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(0, 0, 30, 0)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f)[ Label(TEXT("Carry weight"), K.Dim, 9) ]
					+ SHorizontalBox::Slot().AutoWidth()[ Str(FString::Printf(TEXT("%.1f / %.0f kg"), Carried, Lift), Head(18, 0), Fill >= 0.85f ? WarnColour : K.Ink) ]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)[ MiniBar(Fill, Fill >= 0.85f ? WarnColour : K.Accent, 8.0f) ]
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)[ Str(Held, Body(14), K.Ink) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Str(FString::Printf(TEXT("%d G"), C->Stats->Gold), Head(34, 20), GoldColour) ]
		];

	// ---- your summoned allies within reach: what they wear, give and take back ----
	TSharedRef<SVerticalBox> Allies = SNew(SVerticalBox);
	int32 AlliesNear = 0;
	if (C->GetWorld())
	{
		for (TActorIterator<ADCCSummonedAlly> It(C->GetWorld()); It; ++It)
		{
			ADCCSummonedAlly* Ally = *It;
			if (!C->IsMyAllyInReach(Ally) || !Ally->Equipment)
			{
				continue;
			}
			++AlliesNear;
			TWeakObjectPtr<ADCCCharacterBase> WeakAlly(Ally);
			const bool bGiving = GiveTo.Get() == Ally;
			const FString Name = Ally->Friend.IsNone() ? Ally->DisplayName.ToString() : Ally->Friend.ToString();
			TSharedRef<SHorizontalBox> Worn = SNew(SHorizontalBox);
			for (int32 i = 0; i < int32(EDCCEquipmentSlot::MAX); ++i)
			{
				const FName Id = Ally->Equipment->GetEquippedId(EDCCEquipmentSlot(i));
				FDCCEquipmentDef Def;
				const bool bHas = !Id.IsNone() && Ally->Equipment->FindItem(Id, Def);
				const uint8 SlotIndex = uint8(i);
				TSharedRef<SWidget> Piece = SNew(SButton)
					.ButtonStyle(TileStyle(bHas ? DCCItemToast::RarityColour(Def.Rarity) : K.Dim, false))
					.ContentPadding(FMargin(3.0f))
					.IsEnabled(bHas)
					.OnClicked_Lambda([Weak, WeakAlly, SlotIndex]()
					{
						if (ADCCCharacterBase* P = Weak.Get()) { P->Server_TakeFromAlly(WeakAlly.Get(), SlotIndex); }
						return FReply::Handled();
					})
					[ ItemArt(Id, 44.0f, bHas ? DCCItemToast::RarityColour(Def.Rarity) : K.Dim) ];
				if (bHas)
				{
					Piece->SetToolTip(TSharedPtr<IToolTip>(CardTip(ItemCard(Def, Id, nullptr, TEXT("click to take it back")))));
				}
				Worn->AddSlot().AutoWidth().Padding(0, 0, 4, 0)[ Piece ];
			}
			Allies->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)[ Str(Name.ToUpper(), Head(20, 30), K.Ink) ]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						Action(bGiving ? TEXT("Cancel") : TEXT("Give"), bGiving ? WarnColour : K.Accent, FOnClicked::CreateLambda([Self, WeakAlly, bGiving]()
						{
							if (Self.IsValid()) { Self->GiveTo = bGiving ? nullptr : WeakAlly; Self->Refresh(); }
							return FReply::Handled();
						}), bGiving)
					]
				]
				+ SVerticalBox::Slot().AutoHeight()[ Worn ]
			];
		}
	}
	if (GiveTo.IsValid() && !C->IsMyAllyInReach(GiveTo.Get()))
	{
		GiveTo.Reset(); // walked off, or it went down
	}

	// ---- key items (2026-12-04): the pet carrier. Zoe: "make sure I can put baby zophie in a carrier ... a key item type of
	// thing". Owning a pet comes with the carrier; the button puts her in (she stays home from every game) or lets her out.
	TSharedRef<SWidget> KeyItems = SNew(SSpacer);
	const uint8 PetFlags = C->Wallet ? C->Wallet->PetFlags : 0;
	if (PetFlags & UDCCWalletComponent::PetHasZophie)
	{
		const bool bIn = (PetFlags & UDCCWalletComponent::PetZophieCarried) != 0;
		TSharedRef<SVerticalBox> Carrier = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Str(TEXT("PET CARRIER"), Head(20, 30), K.Ink) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 8)
			[
				Str(bIn ? FString(TEXT("Lil' Zophie is napping inside. She stays home until you let her out."))
					: FString(TEXT("Empty. Lil' Zophie is out, following you into every game.")), Body(13), K.Dim)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
			[
				Action(bIn ? TEXT("Let her out") : TEXT("Put her in the carrier"), K.Accent, FOnClicked::CreateLambda([Weak, bIn]()
				{
					if (ADCCCharacterBase* P = Weak.Get(); P && P->Wallet) { P->Wallet->Server_SetPetCarried(!bIn); }
					return FReply::Handled();
				}), true)
			];
		KeyItems = Section(TEXT("Key items"), Carrier, K.Accent2, TEXT("kept for good"));
	}

	// ---- the belt (2026-12-07): nine slots you drag things between, and a tray for what is off the belt ----
	TArray<FDCCBeltEntry> OnBelt, OffBelt;
	C->GetBelt(OnBelt, &OffBelt);
	auto Move = [Weak](const FString& Key, int32 From, int32 To, const FString& Displaced)
	{
		ADCCCharacterBase* P = Weak.Get();
		if (!P || !P->Skills)
		{
			return;
		}
		// Slot to slot swaps: what was in the target goes where the dragged one came from (sent first, so the second
		// call's "whoever held that slot lets go" does not undo it).
		if (To > 0 && From > 0 && !Displaced.IsEmpty() && Displaced != Key)
		{
			P->Skills->Server_SetBeltKey(Displaced, From);
		}
		P->Skills->Server_SetBeltKey(Key, To);
	};
	// Wraps onto a second row when the panel is narrow, so all nine show (a sideways scroll hid 8 and 9).
	TSharedRef<SWrapBox> BeltRow = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6.0f, 6.0f));
	for (int32 i = 0; i < 9; ++i)
	{
		const bool bHas = OnBelt.IsValidIndex(i);
		const FString Key = bHas ? ADCCCharacterBase::BeltPinKey(OnBelt[i]) : FString();
		const FString Name = bHas ? OnBelt[i].Name : FString();
		const int32 SlotNo = i + 1;
		TSharedRef<SDCCBeltCell> Cell = SNew(SDCCBeltCell).Key(Key).Name(Name).Slot(SlotNo)
			[
				SNew(SBorder).BorderImage(Box(bHas ? K.Card : FLinearColor(FColor(0x07, 0x09, 0x0C, 0xC0)), DCCMenu::WithAlpha(bHas ? K.Accent : K.Ink, bHas ? 0.45f : 0.08f), 1.0f))
				.Padding(FMargin(6.0f, 4.0f))
				[
					SNew(SBox).WidthOverride(84.0f).HeightOverride(54.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Str(FString::FromInt(SlotNo), Head(15, 0), K.Accent) ]
						+ SVerticalBox::Slot().FillHeight(1.0f).VAlign(VAlign_Center)[ Str(bHas ? Name : FString(TEXT("empty")), Body(11), bHas ? K.Ink : K.Dim, true) ]
					]
				]
			];
		Cell->OnDropped = [Move, Key, SlotNo](const FString& Dropped, int32 From) { Move(Dropped, From, SlotNo, Key); };
		Cell->OnPicked = [Weak, Key, Name]() { if (ADCCCharacterBase* P = Weak.Get()) { P->PickForBelt(Key, Name); } };
		BeltRow->AddSlot()[ Cell ];
	}
	TSharedRef<SWrapBox> Tray = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6.0f, 6.0f));
	for (const FDCCBeltEntry& E : OffBelt)
	{
		const FString Key = ADCCCharacterBase::BeltPinKey(E);
		TSharedRef<SDCCBeltCell> Chip = SNew(SDCCBeltCell).Key(Key).Name(E.Name).Slot(-1)
			[
				SNew(SBorder).BorderImage(Box(K.Card, DCCMenu::WithAlpha(K.Ink, 0.15f), 1.0f)).Padding(FMargin(10.0f, 5.0f))
				[ Str(E.Name, Body(12), K.Ink) ]
			];
		Chip->OnDropped = [Move](const FString& Dropped, int32 From) { if (From > 0) { Move(Dropped, From, -1, FString()); } };
		Chip->OnPicked = [Weak, Key, Name = E.Name]() { if (ADCCCharacterBase* P = Weak.Get()) { P->PickForBelt(Key, Name); } };
		Tray->AddSlot()[ Chip ];
	}
	if (OffBelt.IsEmpty())
	{
		Tray->AddSlot()[ Str(TEXT("Drag a slot here to take it off the belt."), Body(12), K.Dim) ];
	}
	TSharedRef<SDCCBeltCell> TrayCell = SNew(SDCCBeltCell).Slot(-1)
		[
			SNew(SBorder).BorderImage(Box(FLinearColor(FColor(0x07, 0x09, 0x0C, 0x90)), DCCMenu::WithAlpha(K.Ink, 0.06f), 1.0f)).Padding(FMargin(8.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[ Label(TEXT("Off the belt"), K.Dim, 9) ]
				+ SVerticalBox::Slot().AutoHeight()[ Tray ]
			]
		];
	TrayCell->OnDropped = [Move](const FString& Dropped, int32 From) { if (From > 0) { Move(Dropped, From, -1, FString()); } };
	TSharedRef<SWidget> BeltPanel = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ BeltRow ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)[ TrayCell ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0).HAlign(HAlign_Left)
		[
			// Auto-drink (2026-12-07): in a fight, a potion from the pack when health or mana runs low, 20 s apart.
			Action(C->Skills && !C->Skills->bAutoPotions ? TEXT("Auto-drink potions: OFF") : TEXT("Auto-drink potions: ON"),
				C->Skills && !C->Skills->bAutoPotions ? K.Dim : K.Accent, FOnClicked::CreateLambda([Weak]()
			{
				ADCCCharacterBase* P = Weak.Get();
				if (P && P->Skills)
				{
					P->Skills->Server_SetAutoPotions(!P->Skills->bAutoPotions);
				}
				return FReply::Handled();
			}))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0).HAlign(HAlign_Left)
		[
			Action(TEXT("Reset belt"), K.Dim, FOnClicked::CreateLambda([Weak]()
			{
				ADCCCharacterBase* P = Weak.Get();
				if (P && P->Skills)
				{
					for (const FString& Pin : P->Skills->BeltPins)
					{
						FString Id, S;
						if (Pin.Split(TEXT("|"), &Id, &S, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
						{
							P->Skills->Server_SetBeltKey(Id, 0);
						}
					}
				}
				return FReply::Handled();
			}))
		];

	const FString BagCount = Inv ? FString::Printf(TEXT("%d / %d slots"), Inv->UsedSlots(), Inv->Capacity) : FString();
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1.0f).Padding(0, 0, 0, 12)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.75f).Padding(0, 0, 16, 0)[ SNew(SScrollBox) + SScrollBox::Slot()[ BuildCrawlerCard(C, true) ] + SScrollBox::Slot().Padding(0, 12, 0, 0)[ KeyItems ] ]
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 16, 0)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot().Padding(0, 0, 0, 12)[ Hands ]
				+ SScrollBox::Slot()[ Section(TEXT("Equipped"), Equipped, K.Accent, TEXT("hover for details")) ]
			]
			+ SHorizontalBox::Slot().FillWidth(1.45f)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot().Padding(0, 0, 0, 12)[ Section(TEXT("Belt"), BeltPanel, K.Accent, TEXT("drag to move · keys 1-9")) ]
				+ SScrollBox::Slot().Padding(0, 0, 0, 12)[ Section(TEXT("Bag"), Bag, GiveTo.IsValid() ? WarnColour : K.Accent,
					BagCount + (GiveTo.IsValid() ? FString(TEXT(" · click gear to GIVE it")) : FString(TEXT(" · click gear to equip")))
					+ (BagSlotFilter >= 0 ? FString::Printf(TEXT(" · only %s gear (click the slot again for all)"), SlotName(EDCCEquipmentSlot(BagSlotFilter))) : FString())) ]
				+ SScrollBox::Slot()[ Section(TEXT("Loot boxes"), BoxPanel, K.Accent, TEXT("safe room only")) ]
				+ SScrollBox::Slot().Padding(0, 12, 0, 0)
				[
					AlliesNear > 0
						? StaticCastSharedRef<SWidget>(Section(TEXT("Your allies"), Allies, K.Accent2, TEXT("within 8 m · click a worn piece to take it back")))
						: StaticCastSharedRef<SWidget>(SNew(SSpacer))
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight()[ Strip ];
}

// ---- ACHIEVEMENTS ---------------------------------------------------------------------------------------------------

TSharedRef<SWidget> UDCCCharacterSheetWidget::BuildAchievementsPage(ADCCCharacterBase* C)
{
	const FLook& K = L();
	TWeakObjectPtr<ADCCCharacterBase> Weak(C);
	TWeakObjectPtr<UDCCCharacterSheetWidget> Self(this);
	UDCCAchievementComponent* Ach = C->Achievements;
	if (!Ach)
	{
		return Str(TEXT("No achievements on this body."), Body(16), K.Dim);
	}
	TArray<FDCCAchievementDef> Visible;
	Ach->GetVisibleAchievements(Visible);
	TArray<FName> Pending;
	Ach->GetPendingRewardIds(Pending);
	Visible.Sort([Ach](const FDCCAchievementDef& A, const FDCCAchievementDef& B)
	{
		const bool bA = Ach->IsUnlocked(A.AchievementId), bB = Ach->IsUnlocked(B.AchievementId);
		if (bA != bB) { return !bA; } // the ones still to get first, nearest first
		const float PA = A.Threshold > 0 ? float(Ach->GetStatTotal(A.Stat)) / A.Threshold : 0.0f;
		const float PB = B.Threshold > 0 ? float(Ach->GetStatTotal(B.Stat)) / B.Threshold : 0.0f;
		return PA > PB;
	});
	const FDCCAchievementDef* Selected = nullptr;
	for (const FDCCAchievementDef& D : Visible)
	{
		Selected = D.AchievementId == SelectedAchievement ? &D : Selected;
	}
	if (!Selected && Visible.Num())
	{
		Selected = &Visible[0];
	}
	auto StatName = [](EDCCAchievementStat Stat) { return UEnum::GetDisplayValueAsText(Stat).ToString().ToLower(); };

	// ---- rewards waiting ----
	int32 Boxes = 0;
	if (C->Inventory)
	{
		for (int32 t = 1; t <= 6; ++t) { Boxes += C->Inventory->GetLootBoxCount(EDCCLootBoxTier(t)); }
	}
	TSharedRef<SVerticalBox> Rewards = SNew(SVerticalBox);
	// What a list of achievements pays, in one line: "2 Bronze boxes, 1 Silver box, 900 XP, +16 AI Favor" (2026-12-06, Zoe:
	// "sometimes it just makes me feel like oh, was there even anything in there?").
	auto PaysLine = [](const TArray<const FDCCAchievementDef*>& Defs)
	{
		int32 Xp = 0, Favor = 0;
		TMap<EDCCLootBoxTier, int32> BoxCounts;
		for (const FDCCAchievementDef* D : Defs)
		{
			Xp += D->ExperienceReward;
			Favor += D->FavorReward;
			if (D->LootBoxReward != EDCCLootBoxTier::None) { BoxCounts.FindOrAdd(D->LootBoxReward)++; }
		}
		TArray<FString> Parts;
		for (int32 t = 6; t >= 1; --t)
		{
			if (const int32* N = BoxCounts.Find(EDCCLootBoxTier(t)))
			{
				Parts.Add(FString::Printf(TEXT("%d %s box%s"), *N, *DCCItemToast::RarityName(EDCCLootBoxTier(t)), *N == 1 ? TEXT("") : TEXT("es")));
			}
		}
		if (Xp > 0) { Parts.Add(FString::Printf(TEXT("%d XP"), Xp)); }
		if (Favor != 0) { Parts.Add(FString::Printf(TEXT("%+d AI Favor"), Favor)); }
		return Parts.IsEmpty() ? FString(TEXT("bragging rights")) : FString::Join(Parts, TEXT(", "));
	};
	// The last claim, for a few seconds, so a click always shows what landed.
	if (FPlatformTime::Seconds() - LastClaimAt < 10.0 && !LastClaimSummary.IsEmpty())
	{
		Rewards->AddSlot().AutoHeight().Padding(0, 0, 0, 10)
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(UpColour.R, UpColour.G, UpColour.B, 0.16f))
			.Padding(FMargin(10.0f, 8.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Label(TEXT("Claimed"), UpColour, 10) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)[ Str(LastClaimSummary, Body(15), K.Ink, true) ]
			]
		];
	}
	TArray<const FDCCAchievementDef*> PendingDefs;
	for (const FName& Id : Pending)
	{
		const FDCCAchievementDef* Def = Visible.FindByPredicate([Id](const FDCCAchievementDef& D) { return D.AchievementId == Id; });
		if (!Def) { continue; }
		PendingDefs.Add(Def);
		const FString Pays = PaysLine({ Def });
		const FString Name = Def->DisplayName.ToString();
		const bool bSel = Selected && Selected->AchievementId == Id;
		Rewards->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(0, 0, 8, 0)
			[
				// Clicking the name shows it in the middle panel: what it is for and what earned it (2026-12-06).
				SNew(SButton)
				.ButtonStyle(TileStyle(GoldColour, bSel))
				.ContentPadding(FMargin(8.0f, 4.0f))
				.OnClicked_Lambda([Self, Id]() { if (Self.IsValid()) { Self->SelectedAchievement = Id; Self->Refresh(); } return FReply::Handled(); })
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Str(Name, Body(16), GoldColour) ]
					+ SVerticalBox::Slot().AutoHeight()[ Str(Pays, Body(12), K.Dim, true) ]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				Action(TEXT("Claim"), GoldColour, FOnClicked::CreateLambda([Weak, Self, Id, Name, Pays]()
				{
					if (ADCCCharacterBase* P = Weak.Get()) { if (P->Achievements) { P->Achievements->RequestClaimReward(Id); } }
					if (Self.IsValid())
					{
						Self->LastClaimSummary = FString::Printf(TEXT("%s: %s"), *Name, *Pays);
						Self->LastClaimAt = FPlatformTime::Seconds();
						Self->SelectedAchievement = Id;
					}
					return FReply::Handled();
				}), true)
			]
		];
	}
	if (Pending.Num() || Boxes > 0)
	{
		const FString AllPays = PaysLine(PendingDefs);
		if (PendingDefs.Num() > 1)
		{
			Rewards->AddSlot().AutoHeight().Padding(0, 4, 0, 0)[ Str(FString::Printf(TEXT("All %d: %s"), PendingDefs.Num(), *AllPays), Body(13), GoldColour, true) ];
		}
		const int32 PendingCount = PendingDefs.Num();
		Rewards->AddSlot().AutoHeight().Padding(0, 6, 0, 0).HAlign(HAlign_Left)
		[
			// Zoe (2026-12-05): "it says 3 loot boxes to open ... when you click open it just doesn't react". It ran the
			// old in-world reveal, which lines the boxes up in front of you, behind this full-screen menu. Now it claims
			// everything here and opens the loot box screen, the same one LOOT BOXES opens.
			Action(Boxes > 0 || Pending.Num() > 0
				? (Pending.Num() > 0 ? FString(TEXT("Claim all and open loot boxes")) : FString::Printf(TEXT("Open %d loot box%s"), Boxes, Boxes == 1 ? TEXT("") : TEXT("es")))
				: FString(TEXT("Open loot boxes")), K.Accent, FOnClicked::CreateLambda([Weak, Self, AllPays, PendingCount]()
			{
				if (ADCCCharacterBase* P = Weak.Get(); P && P->Achievements)
				{
					TArray<FName> Waiting;
					P->Achievements->GetPendingRewardIds(Waiting);
					for (const FName& Id : Waiting)
					{
						P->Achievements->RequestClaimReward(Id);
					}
				}
				if (Self.IsValid() && PendingCount > 0)
				{
					Self->LastClaimSummary = FString::Printf(TEXT("%d reward%s: %s"), PendingCount, PendingCount == 1 ? TEXT("") : TEXT("s"), *AllPays);
					Self->LastClaimAt = FPlatformTime::Seconds();
				}
				if (Self.IsValid() && Self->OnOpenLootBoxes) { Self->OnOpenLootBoxes(); }
				return FReply::Handled();
			}), true)
		];
		Rewards->AddSlot().AutoHeight().Padding(0, 6, 0, 0)[ Str(TEXT("Claiming pays anywhere. Boxes open in a Safe Room."), Body(12), K.Dim, true) ];
	}
	else
	{
		Rewards->AddSlot().AutoHeight()[ Str(TEXT("Nothing waiting. Go do something the audience can clip."), Body(14), K.Dim, true) ];
	}

	// ---- the list ----
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (const FDCCAchievementDef& D : Visible)
	{
		const bool bDone = Ach->IsUnlocked(D.AchievementId);
		const int32 Total = FMath::Min(Ach->GetStatTotal(D.Stat), D.Threshold);
		const float Frac = D.Threshold > 0 ? float(Total) / D.Threshold : 1.0f;
		const bool bSel = Selected && Selected->AchievementId == D.AchievementId;
		const FName Id = D.AchievementId;
		List->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
		[
			SNew(SButton)
			.ButtonStyle(TileStyle(bDone ? UpColour : K.Accent, bSel))
			.ContentPadding(FMargin(12.0f, 8.0f))
			.OnClicked_Lambda([Self, Id]() { if (Self.IsValid()) { Self->SelectedAchievement = Id; Self->Refresh(); } return FReply::Handled(); })
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f)[ Str(D.DisplayName.ToString(), Body(16), bDone ? K.Ink : K.Ink) ]
					+ SHorizontalBox::Slot().AutoWidth()[ Label(bDone ? FString(TEXT("Unlocked")) : FString::Printf(TEXT("%d / %d"), Total, D.Threshold), bDone ? UpColour : K.Dim, 9) ]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)[ MiniBar(Frac, bDone ? UpColour : K.Accent, 4.0f) ]
			]
		];
	}
	if (Visible.IsEmpty())
	{
		List->AddSlot().AutoHeight()[ Str(TEXT("No achievement table on this build."), Body(14), K.Dim) ];
	}

	// ---- the detail ----
	TSharedRef<SVerticalBox> Detail = SNew(SVerticalBox);
	if (Selected)
	{
		const FDCCAchievementDef& D = *Selected;
		const bool bDone = Ach->IsUnlocked(D.AchievementId);
		const int32 Total = FMath::Min(Ach->GetStatTotal(D.Stat), D.Threshold);
		Detail->AddSlot().AutoHeight()[ Str(D.DisplayName.ToString().ToUpper(), Head(34, 30), bDone ? UpColour : K.Ink, true) ];
		Detail->AddSlot().AutoHeight().Padding(0, 2, 0, 10)[ Label(bDone ? TEXT("Unlocked") : TEXT("Not yet"), bDone ? UpColour : K.Dim, 10) ];
		if (!D.Announcement.IsEmpty())
		{
			Detail->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[ Str(D.Announcement.ToString(), Body(15), K.Ink, true) ];
		}
		Detail->AddSlot().AutoHeight()[ Str(FString::Printf(TEXT("%d / %d %s"), Total, D.Threshold, *StatName(D.Stat)), Head(22, 0), K.Accent) ];
		Detail->AddSlot().AutoHeight().Padding(0, 6, 0, 12)[ MiniBar(D.Threshold > 0 ? float(Total) / D.Threshold : 1.0f, bDone ? UpColour : K.Accent, 8.0f) ];
		Detail->AddSlot().AutoHeight().Padding(0, 0, 0, 4)[ Label(TEXT("Pays"), K.Accent, 10) ];
		if (D.ExperienceReward > 0) { Detail->AddSlot().AutoHeight()[ Str(FString::Printf(TEXT("%d XP"), D.ExperienceReward), Body(16), K.Ink) ]; }
		if (D.FavorReward != 0) { Detail->AddSlot().AutoHeight()[ Str(FString::Printf(TEXT("AI Favor %+d"), D.FavorReward), Body(16), D.FavorReward > 0 ? UpColour : DownColour) ]; }
		if (D.LootBoxReward != EDCCLootBoxTier::None)
		{
			Detail->AddSlot().AutoHeight()[ Str(FString::Printf(TEXT("A %s box"), *DCCItemToast::RarityName(D.LootBoxReward)), Body(16), DCCItemToast::RarityColour(D.LootBoxReward)) ];
		}
		if (D.bSecret)
		{
			Detail->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[ Str(TEXT("Secret: hidden from everyone who has not earned it."), Body(13), K.Dim, true) ];
		}
		if (Pending.Contains(D.AchievementId))
		{
			const FName Id = D.AchievementId;
			const FString Name = D.DisplayName.ToString();
			const FString Pays = PaysLine({ &D });
			Detail->AddSlot().AutoHeight().Padding(0, 14, 0, 0).HAlign(HAlign_Left)
			[
				Action(TEXT("Claim it"), GoldColour, FOnClicked::CreateLambda([Weak, Self, Id, Name, Pays]()
				{
					if (ADCCCharacterBase* P = Weak.Get()) { if (P->Achievements) { P->Achievements->RequestClaimReward(Id); } }
					if (Self.IsValid())
					{
						Self->LastClaimSummary = FString::Printf(TEXT("%s: %s"), *Name, *Pays);
						Self->LastClaimAt = FPlatformTime::Seconds();
					}
					return FReply::Handled();
				}), true)
			];
		}
	}

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.4f).Padding(0, 0, 16, 0)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 18, 0)[ Str(TEXT("ACHIEVEMENTS"), Head(40, 40), K.Ink) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Label(FString::Printf(TEXT("%d of %d unlocked"), Ach->GetUnlockedCount(), Visible.Num()), K.Dim, 11) ]
			]
			+ SVerticalBox::Slot().FillHeight(1.0f)[ SNew(SScrollBox) + SScrollBox::Slot()[ List ] ]
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 16, 0)[ SNew(SScrollBox) + SScrollBox::Slot()[ Section(TEXT("Achievement"), Detail, K.Accent) ] ]
		+ SHorizontalBox::Slot().FillWidth(0.8f)[ SNew(SScrollBox) + SScrollBox::Slot()[ Section(TEXT("Rewards waiting"), Rewards, GoldColour, Pending.Num() ? FString::Printf(TEXT("%d"), Pending.Num()) : FString()) ] ];
}

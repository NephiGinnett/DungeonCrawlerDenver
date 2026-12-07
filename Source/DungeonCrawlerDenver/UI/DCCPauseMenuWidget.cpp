#include "UI/DCCPauseMenuWidget.h"

#include "UI/DCCMenuStyle.h"
#include "UI/DCCPatchNotes.h"
#include "Characters/DCCCharacterBase.h"
#include "Stats/DCCStatsComponent.h"
#include "Session/DCCBuildStamp.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float MenuWidth = 440.0f;

	/** One row of the menu: a coloured tick, the name in spaced capitals, a dim line under it. Lights up on hover. */
	TSharedRef<SWidget> Row(const FText& Label, const FText& Sub, const FLinearColor& Accent, TFunction<void()> OnClick, bool bPrimary = false,
		TAttribute<EVisibility> Dot = EVisibility::Collapsed)
	{
		return SNew(SBox).HeightOverride(58.0f)
			[
				SNew(SButton)
				.ButtonStyle(DCCMenu::CardStyle(Accent, bPrimary))
				.ContentPadding(FMargin(0.0f))
				.OnClicked_Lambda([OnClick]() { if (OnClick) { OnClick(); } return FReply::Handled(); })
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 10.0f, 14.0f, 10.0f)
					[
						SNew(SBox).WidthOverride(3.0f)[ SNew(SBorder).BorderImage(DCCMenu::Solid()).BorderBackgroundColor(Accent) ]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth()[ SNew(STextBlock).Text(Label).Font(DCCMenu::Caps(14, 220)).ColorAndOpacity(DCCMenu::Ink) ]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(6.0f, 1.0f, 0.0f, 0.0f)
							[
								SNew(SBox).WidthOverride(8.0f).HeightOverride(8.0f).Visibility(Dot)
								[
									SNew(SBorder).BorderImage(DCCMenu::Rounded(DCCMenu::Red, 4.0f))
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 0.0f)
						[
							SNew(STextBlock).Text(Sub).Font(DCCMenu::Font(10, "Light")).ColorAndOpacity(DCCMenu::Dim)
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 16.0f, 0.0f)
					[
						SNew(STextBlock).Text(FText::FromString(FString::Chr(0x203A))).Font(DCCMenu::Font(20, "Light")).ColorAndOpacity(DCCMenu::WithAlpha(Accent, 0.8f))
					]
				]
			];
	}
}

void UDCCPauseMenuWidget::Reset()
{
	Opened = 0.0f;
	SetRenderOpacity(0.0f);
	Show(0);
}

void UDCCPauseMenuWidget::Show(int32 Card)
{
	if (Switcher.IsValid())
	{
		Switcher->SetActiveWidgetIndex(Card);
	}
	if (Card == 3)
	{
		DCCPatchNotes::MarkRead();
	}
}

FText UDCCPauseMenuWidget::FooterText() const
{
	FString Who;
	if (const APlayerController* PC = GetOwningPlayer())
	{
		if (const ADCCCharacterBase* Me = Cast<ADCCCharacterBase>(PC->GetPawn()))
		{
			Who = Me->DisplayName.ToString();
			int32 Cut = INDEX_NONE;
			if (Who.FindChar(TEXT('\n'), Cut)) { Who.LeftInline(Cut); }
			if (Me->Stats) { Who += FString::Printf(TEXT("  -  LEVEL %d"), Me->Stats->Level); }
		}
	}
	const FString Build = DCCBuildStamp::IsDev() ? FString(TEXT("DEV BUILD")) : FString::Printf(TEXT("BUILD %s"), *DCCBuildStamp::Get());
	return FText::FromString(Who.IsEmpty() ? Build : Who.ToUpper() + TEXT("  -  ") + Build);
}

TSharedRef<SWidget> UDCCPauseMenuWidget::BuildMain()
{
	TWeakObjectPtr<UDCCPauseMenuWidget> Self(this);
	auto Call = [Self](TFunction<void()> UDCCPauseMenuWidget::* Member)
	{
		return [Self, Member]() { if (Self.IsValid() && (Self.Get()->*Member)) { (Self.Get()->*Member)(); } };
	};
	auto Go = [Self](int32 Card) { return [Self, Card]() { if (Self.IsValid()) { Self->Show(Card); } }; };
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 18.0f)
		[
			DCCMenu::Header(NSLOCTEXT("DCC", "PauseKicker", "DUNGEON CRAWLER DENVER  /  SYSTEM"), NSLOCTEXT("DCC", "PauseTitle", "BREAK ROOM"), FSlateColor(DCCMenu::Ink))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
		[ Row(NSLOCTEXT("DCC", "PauseResume", "RESUME"), NSLOCTEXT("DCC", "PauseResumeSub", "Back to it. The cameras never stopped."), DCCMenu::Cyan, Call(&UDCCPauseMenuWidget::OnResume), true) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
		[ Row(NSLOCTEXT("DCC", "PauseSheet", "CHARACTER SHEET"), NSLOCTEXT("DCC", "PauseSheetSub", "Scores, gear, skills, achievements."), DCCMenu::Mint, Call(&UDCCPauseMenuWidget::OnCharacterSheet)) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
		[ Row(NSLOCTEXT("DCC", "PauseSettings", "SETTINGS"), NSLOCTEXT("DCC", "PauseSettingsSub", "Sound, menu size, keys and controls."), DCCMenu::Gold, Call(&UDCCPauseMenuWidget::OnSettings)) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
		[
			Row(NSLOCTEXT("DCC", "PauseNotes", "PATCH NOTES"), NSLOCTEXT("DCC", "PauseNotesSub", "What changed since last time."), DCCMenu::Pink, Go(3), false,
				TAttribute<EVisibility>::CreateLambda([]() { return DCCPatchNotes::HasUnread() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; }))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 10.0f, 0.0f, 10.0f)[ DCCMenu::Rule() ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
		[ Row(NSLOCTEXT("DCC", "PauseLeave", "LEAVE TO MAIN MENU"), NSLOCTEXT("DCC", "PauseLeaveSub", "Your crawler is saved. The party carries on."), DCCMenu::Dim, Go(1)) ]
		+ SVerticalBox::Slot().AutoHeight()
		[ Row(NSLOCTEXT("DCC", "PauseQuit", "CLOSE GAME"), NSLOCTEXT("DCC", "PauseQuitSub", "Saves and quits to the desktop."), DCCMenu::Red, Go(2)) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 18.0f, 0.0f, 0.0f).HAlign(HAlign_Center)
		[
			SNew(STextBlock).Text_UObject(this, &UDCCPauseMenuWidget::FooterText).Font(DCCMenu::Caps(9, 200)).ColorAndOpacity(DCCMenu::Dim)
		];
}

TSharedRef<SWidget> UDCCPauseMenuWidget::BuildConfirm(bool bQuit)
{
	TWeakObjectPtr<UDCCPauseMenuWidget> Self(this);
	const FLinearColor Accent = bQuit ? DCCMenu::Red : DCCMenu::Gold;
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 14.0f)
		[
			DCCMenu::Header(bQuit ? NSLOCTEXT("DCC", "QuitKicker", "SYSTEM  /  ARE YOU SURE") : NSLOCTEXT("DCC", "LeaveKicker", "SYSTEM  /  ARE YOU SURE"),
				bQuit ? NSLOCTEXT("DCC", "QuitTitle", "CLOSE THE GAME?") : NSLOCTEXT("DCC", "LeaveTitle", "LEAVE FOR THE MAIN MENU?"), FSlateColor(Accent))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 22.0f)
		[
			SNew(STextBlock).AutoWrapText(true).Font(DCCMenu::Font(13)).ColorAndOpacity(DCCMenu::Ink)
			.Text(bQuit ? NSLOCTEXT("DCC", "QuitBody", "Your crawler is saved. The audience will be told you stepped out for a moment, which is more than most crawlers get.")
				: NSLOCTEXT("DCC", "LeaveBody", "Your crawler is saved, and you can pick it up again from the main menu. The party keeps going without you."))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0.0f, 0.0f, 8.0f, 0.0f)
			[
				DCCMenu::Button(bQuit ? NSLOCTEXT("DCC", "QuitYes", "YES, CLOSE IT") : NSLOCTEXT("DCC", "LeaveYes", "YES, LEAVE"), Accent,
					FOnClicked::CreateLambda([Self, bQuit]()
					{
						if (Self.IsValid())
						{
							const TFunction<void()>& Do = bQuit ? Self->OnQuit : Self->OnLeave;
							if (Do) { Do(); }
						}
						return FReply::Handled();
					}), true, true, 12, FMargin(18.0f, 12.0f))
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f)
			[
				DCCMenu::Button(NSLOCTEXT("DCC", "ConfirmStay", "STAY"), DCCMenu::Cyan,
					FOnClicked::CreateLambda([Self]() { if (Self.IsValid()) { Self->Show(0); } return FReply::Handled(); }), false, true, 12, FMargin(18.0f, 12.0f))
			]
		];
}

TSharedRef<SWidget> UDCCPauseMenuWidget::BuildNotes()
{
	TWeakObjectPtr<UDCCPauseMenuWidget> Self(this);
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	const TArray<DCCPatchNotes::FEntry>& Entries = DCCPatchNotes::All();
	for (int32 i = 0; i < Entries.Num() && i < 12; ++i)
	{
		const DCCPatchNotes::FEntry& E = Entries[i];
		List->AddSlot().AutoHeight().Padding(0.0f, i ? 16.0f : 0.0f, 0.0f, 4.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f)[ SNew(STextBlock).Text(FText::FromString(E.Title.ToUpper())).Font(DCCMenu::Caps(12, 140)).ColorAndOpacity(i == 0 ? DCCMenu::Pink : DCCMenu::Ink) ]
			+ SHorizontalBox::Slot().AutoWidth()[ SNew(STextBlock).Text(FText::FromString(E.Id)).Font(DCCMenu::Font(9, "Light")).ColorAndOpacity(DCCMenu::Dim) ]
		];
		for (const FString& Line : E.Lines)
		{
			List->AddSlot().AutoHeight().Padding(10.0f, 3.0f, 0.0f, 0.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 8.0f, 0.0f)[ SNew(STextBlock).Text(FText::FromString(FString::Chr(0x2022))).Font(DCCMenu::Font(11)).ColorAndOpacity(DCCMenu::Dim) ]
				+ SHorizontalBox::Slot().FillWidth(1.0f)[ SNew(STextBlock).Text(FText::FromString(Line)).AutoWrapText(true).Font(DCCMenu::Font(11)).ColorAndOpacity(DCCMenu::Ink) ]
			];
		}
	}
	if (Entries.IsEmpty())
	{
		List->AddSlot().AutoHeight()[ SNew(STextBlock).Text(NSLOCTEXT("DCC", "NoNotes", "No notes on this build.")).Font(DCCMenu::Font(12)).ColorAndOpacity(DCCMenu::Dim) ];
	}
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 14.0f)
		[
			DCCMenu::Header(NSLOCTEXT("DCC", "NotesKicker", "SYSTEM  /  CHANGELOG"), NSLOCTEXT("DCC", "NotesTitle", "PATCH NOTES"), FSlateColor(DCCMenu::Ink))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).HeightOverride(460.0f)
			[
				SNew(SBorder).BorderImage(DCCMenu::Rounded(DCCMenu::Well, 6.0f)).Padding(FMargin(14.0f, 12.0f))
				[
					SNew(SScrollBox) + SScrollBox::Slot()[ List ]
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 14.0f, 0.0f, 0.0f).HAlign(HAlign_Left)
		[
			DCCMenu::Button(NSLOCTEXT("DCC", "NotesBack", "BACK"), DCCMenu::Cyan,
				FOnClicked::CreateLambda([Self]() { if (Self.IsValid()) { Self->Show(0); } return FReply::Handled(); }), false, true, 11, FMargin(22.0f, 10.0f))
		];
}

TSharedRef<SWidget> UDCCPauseMenuWidget::RebuildWidget()
{
	SetIsFocusable(true);
	return SNew(SOverlay)
		// The game, softly out of focus and darker toward the edges.
		+ SOverlay::Slot()[ SNew(SBackgroundBlur).BlurStrength(8.0f) ]
		+ SOverlay::Slot()[ SNew(SBorder).BorderImage(DCCMenu::Solid()).BorderBackgroundColor(FLinearColor(0.01f, 0.01f, 0.03f, 0.55f)) ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(MenuWidth + 60.0f)
			[
				DCCMenu::Window(DCCMenu::Cyan,
					SAssignNew(Switcher, SWidgetSwitcher)
					+ SWidgetSwitcher::Slot()[ BuildMain() ]
					+ SWidgetSwitcher::Slot()[ BuildConfirm(false) ]
					+ SWidgetSwitcher::Slot()[ BuildConfirm(true) ]
					+ SWidgetSwitcher::Slot()[ BuildNotes() ],
					FMargin(30.0f, 26.0f))
			]
		];
}

FReply UDCCPauseMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		// From a card, back to the buttons; from the buttons, back to the game.
		if (Switcher.IsValid() && Switcher->GetActiveWidgetIndex() != 0)
		{
			Show(0);
		}
		else if (OnResume)
		{
			OnResume();
		}
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UDCCPauseMenuWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	// Fades up and grows into place over a fifth of a second.
	Opened = FMath::Min(1.0f, Opened + InDeltaTime / 0.2f);
	const float Ease = 1.0f - FMath::Square(1.0f - Opened);
	SetRenderOpacity(Ease);
	FWidgetTransform T;
	T.Scale = FVector2D(0.96f + 0.04f * Ease);
	SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	SetRenderTransform(T);
}

void UDCCPauseMenuWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Switcher.Reset();
}

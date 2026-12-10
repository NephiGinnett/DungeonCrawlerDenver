#include "UI/DCCCharacterSelectWidget.h"
#include "Session/DCCDm.h"
#include "UI/DCCPatchNotes.h"
#include "Session/DCCCrashReport.h"

#include "Arcade/DCCArcade.h"
#include "Session/DCCProfile.h"
#include "Session/DCCSession.h"
#include "UI/DCCHUD.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "UI/DCCMenuStyle.h"
#include "Session/DCCBuildStamp.h"
#include "Session/DCCOnline.h"
#include "Dom/JsonObject.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SOverlay.h"

namespace DCCPatchNotes
{
	/** Content/DCC/Data/PatchNotes.json, newest first. Read once. (Declared in UI/DCCPatchNotes.h.) */
	const TArray<FEntry>& All()
	{
		static TArray<FEntry> Entries;
		static bool bLoaded = false;
		if (!bLoaded)
		{
			bLoaded = true;
			FString Text;
			TSharedPtr<FJsonObject> Root;
			if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("DCC/Data/PatchNotes.json")))
				&& FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) && Root.IsValid())
			{
				const TArray<TSharedPtr<FJsonValue>>* Notes = nullptr;
				if (Root->TryGetArrayField(TEXT("notes"), Notes))
				{
					for (const TSharedPtr<FJsonValue>& V : *Notes)
					{
						const TSharedPtr<FJsonObject> O = V.IsValid() ? V->AsObject() : nullptr;
						if (!O.IsValid())
						{
							continue;
						}
						FEntry E;
						E.Id = O->GetStringField(TEXT("id"));
						E.Title = O->GetStringField(TEXT("title"));
						const TArray<TSharedPtr<FJsonValue>>* Lines = nullptr;
						if (O->TryGetArrayField(TEXT("lines"), Lines))
						{
							for (const TSharedPtr<FJsonValue>& L : *Lines)
							{
								E.Lines.Add(L.IsValid() ? L->AsString() : FString());
							}
						}
						Entries.Add(MoveTemp(E));
					}
				}
			}
		}
		return Entries;
	}

	FString LastRead()
	{
		FString Id;
		GConfig->GetString(TEXT("DCC.PatchNotes"), TEXT("LastRead"), Id, GGameUserSettingsIni);
		return Id;
	}

	bool HasUnread()
	{
		const TArray<FEntry>& E = All();
		return E.Num() > 0 && E[0].Id != LastRead();
	}

	void MarkRead()
	{
		const TArray<FEntry>& E = All();
		if (E.Num() > 0)
		{
			GConfig->SetString(TEXT("DCC.PatchNotes"), TEXT("LastRead"), *E[0].Id, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}
}

namespace
{
	const FLinearColor Gold(1.0f, 0.83f, 0.42f);
	const FLinearColor Pink(1.0f, 0.45f, 0.9f);
	const FLinearColor Ink(0.94f, 0.91f, 0.86f);
	const FLinearColor Dim(0.62f, 0.60f, 0.66f);
	const FLinearColor Good(0.45f, 0.95f, 0.45f);
	const FLinearColor Bad(1.0f, 0.45f, 0.40f);

	FSlateFontInfo Font(int32 Size, bool bBold = false)
	{
		return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
	}

	/**
	 * A big menu button: a coloured bar on the left, a title, and a line under
	 * it saying what happens. Not keyboard-focusable, so Enter always means Play
	 * rather than "press whatever was clicked last".
	 */
	TSharedRef<SWidget> BigButton(const FText& Title, const FText& Subtitle, const FLinearColor& Colour,
		int32 TitleSize, TAttribute<bool> Enabled, TFunction<void()> OnClick)
	{
		// A glass card (UI/DCCMenuStyle): a neon bar on the left, the title in light spaced type, and an edge that
		// lights up in the card's colour on hover.
		return SNew(SButton)
			.IsFocusable(false)
			.IsEnabled(Enabled)
			.ContentPadding(FMargin(0.0f))
			.ButtonStyle(DCCMenu::CardStyle(Colour, false))
			.OnClicked_Lambda([OnClick]() { OnClick(); return FReply::Handled(); })
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(10.0f, 12.0f, 0.0f, 12.0f))
				[
					SNew(SBox).WidthOverride(3.0f)[ SNew(SBorder).BorderImage(DCCMenu::Rounded(Colour, 1.5f)) ]
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(16.0f, 12.0f, 18.0f, 12.0f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(Title).Font(DCCMenu::Font(TitleSize, "Light", 60)).ColorAndOpacity(Colour)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 0.0f)
					[
						SNew(STextBlock).Text(Subtitle).Font(Font(10)).ColorAndOpacity(Dim).AutoWrapText(true)
					]
				]
			];
	}
}

void UDCCCharacterSelectWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	// The main menu means "not in a party": stop listing or leave any EOS party, then make sure we are signed in.
	DCCOnline::EndParty();
	DCCOnline::Start();
}

void UDCCCharacterSelectWidget::Refresh()
{
	if (DCCSession::HasPendingError())
	{
		SetMessage(DCCSession::TakeLastError(), true);
	}
	// Put the remembered crawler on the stage.
	DCCSession::SwitchCrawler(GetOwningPlayer(), DCCSession::GetPreferredCrawler());
}

void UDCCCharacterSelectWidget::SetMessage(const FString& Text, bool bError)
{
	Message = Text;
	bMessageIsError = bError;
}

FText UDCCCharacterSelectWidget::RecordsFor(FName CrawlerId) const
{
	TArray<FString> Parts;
	for (const DCCArcade::FGame& Game : DCCArcade::Games())
	{
		const float Value = DCCProfile::GetForKey(CrawlerId.ToString(), Game.Id, Game.RecordStat, -1.0f);
		if (Value > 0.0f)
		{
			Parts.Add(FString::Printf(TEXT("%s  %s"), Game.Title, *DCCArcade::FormatRecord(Game, Value)));
		}
	}
	return FText::FromString(Parts.IsEmpty()
		? FString(TEXT("No records yet. Go set some."))
		: FString::Join(Parts, TEXT("     ")));
}

TSharedRef<SWidget> UDCCCharacterSelectWidget::RebuildWidget()
{
	TWeakObjectPtr<UDCCCharacterSelectWidget> Self(this);
	const TAttribute<bool> NotLeaving = TAttribute<bool>::CreateLambda([Self]() { return Self.IsValid() && !Self->bLeaving; });

	// Crawlers: a 3 x 2 grid of name chips, the chosen one lit gold.
	TSharedRef<SUniformGridPanel> Crawlers = SNew(SUniformGridPanel).SlotPadding(FMargin(4.0f));
	const TArray<FName>& Roster = DCCSession::Roster();
	for (int32 i = 0; i < Roster.Num(); ++i)
	{
		const FName Id = Roster[i];
		Crawlers->AddSlot(i % 3, i / 3)
		[
			SNew(SButton)
			.IsFocusable(false)
			.ContentPadding(FMargin(0.0f))
			.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
			.IsEnabled(NotLeaving)
			.OnClicked_Lambda([Self, Id]()
			{
				if (Self.IsValid())
				{
					Self->Pick(Id);
				}
				return FReply::Handled();
			})
			[
				// A flat fill rather than a button tint: the default button image is
				// dark grey, so tinting it gold came out a muddy brown.
				SNew(SBorder)
				.HAlign(HAlign_Center)
				.Padding(FMargin(8.0f, 10.0f))
				.BorderImage_Lambda([Id]()
				{
					return DCCSession::GetPreferredCrawler() == Id
						? DCCMenu::Rounded(DCCMenu::WithAlpha(DCCMenu::Gold, 0.92f), 6.0f, DCCMenu::Gold, 1.0f)
						: DCCMenu::Rounded(DCCMenu::Card, 6.0f, FLinearColor(1.0f, 1.0f, 1.0f, 0.1f), 1.0f);
				})
				[
					SNew(STextBlock).Text(FText::FromName(Id)).Font(DCCMenu::Font(15, "Bold", 40))
					.ColorAndOpacity_Lambda([Id]()
					{
						return DCCSession::GetPreferredCrawler() == Id ? FSlateColor(FLinearColor(0.08f, 0.05f, 0.02f)) : FSlateColor(Ink);
					})
				]
			]
		];
	}

	// "Rejoin K7M2Q-9TB4X": only when there is a last party to go back to.
	const FString LastJoin = DCCSession::GetLastJoinTarget();

	TSharedRef<SVerticalBox> Panel = SNew(SVerticalBox)

		// Title
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Text(NSLOCTEXT("DCC", "MenuKicker", "SYSTEM  /  DUNGEON CRAWLER DENVER")).Font(DCCMenu::Caps(9, 260)).ColorAndOpacity(DCCMenu::Cyan)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 22.0f)
		[
			SNew(STextBlock).Text(NSLOCTEXT("DCC", "MenuTitle", "THE ARCADE")).Font(DCCMenu::Font(40, "Light", 80)).ColorAndOpacity(DCCMenu::Ink)
		]

		// Who you are
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Text(NSLOCTEXT("DCC", "MenuYouAre", "YOU ARE")).Font(DCCMenu::Caps(9, 240)).ColorAndOpacity(DCCMenu::Cyan)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(-4.0f, 4.0f, -4.0f, 4.0f)
		[
			Crawlers
		]
		// (The line of minigame records that sat here was taken off the main menu, 2026-11-30, Zoe. RecordsFor still exists.)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
		[
			SNew(SBox).HeightOverride(4.0f)
		]

		// Password: one box, a lock state, and CHANGE. A PC that has typed it once remembers it.
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 10.0f, 0.0f)
			[
				SNew(STextBlock).Font(Font(11, true))
				.Text_Lambda([Self]() { return Self.IsValid() && Self->IsUnlocked() ? NSLOCTEXT("DCC", "MenuUnlocked", "UNLOCKED") : NSLOCTEXT("DCC", "MenuLocked", "LOCKED"); })
				.ColorAndOpacity_Lambda([Self]() { return FSlateColor(Self.IsValid() && Self->IsUnlocked() ? Good : Bad); })
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SAssignNew(PasswordBox, SEditableTextBox)
				.Style(DCCMenu::TextBoxStyle())
				.Font(Font(12))
				.IsPassword(true)
				.IsEnabled(NotLeaving)
				.HintText_Lambda([]()
				{
					return DCCSession::GetSavedPasswordHash(DCCSession::GetPreferredCrawler()).IsEmpty()
						? FText::Format(NSLOCTEXT("DCC", "MenuPwHint", "{0}'s password"), FText::FromName(DCCSession::GetPreferredCrawler()))
						: NSLOCTEXT("DCC", "MenuPwSaved", "remembered on this PC");
				})
				.OnTextCommitted_Lambda([Self](const FText&, ETextCommit::Type Commit)
				{
					if (Self.IsValid() && Commit == ETextCommit::OnEnter) { Self->Play(); }
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SButton)
				.IsFocusable(false)
				.ContentPadding(FMargin(10.0f, 4.0f))
				.IsEnabled(NotLeaving)
				.ButtonStyle(DCCMenu::ButtonStyle(DCCMenu::Cyan, false))
				.OnClicked_Lambda([Self]()
				{
					if (Self.IsValid() && Self->RequireUnlocked()) { Self->bChangingPassword = !Self->bChangingPassword; }
					return FReply::Handled();
				})
				[
					SNew(STextBlock).Text(NSLOCTEXT("DCC", "MenuPwChange", "CHANGE")).Font(DCCMenu::Caps(9, 160)).ColorAndOpacity(Ink)
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 16.0f)
		[
			SNew(SHorizontalBox)
			.Visibility_Lambda([Self]() { return Self.IsValid() && Self->bChangingPassword ? EVisibility::Visible : EVisibility::Collapsed; })
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SAssignNew(NewPasswordBox, SEditableTextBox)
				.Style(DCCMenu::TextBoxStyle())
				.Font(Font(12))
				.IsPassword(true)
				.HintText(NSLOCTEXT("DCC", "MenuPwNew", "new password"))
				.OnTextCommitted_Lambda([Self](const FText&, ETextCommit::Type Commit)
				{
					if (Self.IsValid() && Commit == ETextCommit::OnEnter) { Self->SaveNewPassword(); }
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SButton)
				.IsFocusable(false)
				.ContentPadding(FMargin(10.0f, 4.0f))
				.ButtonStyle(DCCMenu::ButtonStyle(DCCMenu::Mint, false))
				.OnClicked_Lambda([Self]() { if (Self.IsValid()) { Self->SaveNewPassword(); } return FReply::Handled(); })
				[
					SNew(STextBlock).Text(NSLOCTEXT("DCC", "MenuPwSave", "SAVE")).Font(DCCMenu::Caps(9, 160)).ColorAndOpacity(Ink)
				]
			]
		]

		// The big three
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
		[
			BigButton(NSLOCTEXT("DCC", "MenuPlay", "PLAY"),
				NSLOCTEXT("DCC", "MenuPlaySub", "Into the Safe Room. Stand on a game to vote for it."),
				Pink, 30, NotLeaving, [Self]() { if (Self.IsValid()) { Self->Play(); } })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
		[
			BigButton(NSLOCTEXT("DCC", "MenuHost", "HOST A PARTY"),
				NSLOCTEXT("DCC", "MenuHostSub", "Open the Safe Room to your friends. They will see your party under JOIN A PARTY."),
				Gold, 20, NotLeaving, [Self]() { if (Self.IsValid()) { Self->HostParty(); } })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
		[
			BigButton(NSLOCTEXT("DCC", "MenuJoin", "JOIN A PARTY"),
				NSLOCTEXT("DCC", "MenuJoinSub", "See your friends' open parties and pick one."),
				FLinearColor(0.45f, 0.85f, 1.0f), 20, NotLeaving, [Self]() { if (Self.IsValid()) { Self->JoinParty(); } })
		]
		// The party list (EOS), under JOIN A PARTY once it is clicked.
		+ SVerticalBox::Slot().AutoHeight().Padding(12.0f, 0.0f, 0.0f, 10.0f)
		[
			SNew(SVerticalBox)
			.Visibility_Lambda([Self]() { return Self.IsValid() && Self->bPartyPicker ? EVisibility::Visible : EVisibility::Collapsed; })
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
			[
				SNew(STextBlock).Font(Font(11)).ColorAndOpacity(Dim).AutoWrapText(true)
				.Text_Lambda([Self]() { return Self.IsValid() ? FText::FromString(Self->PartyNote) : FText::GetEmpty(); })
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SAssignNew(PartyList, SVerticalBox)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 0.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 8.0f, 0.0f)
				[
					SNew(SButton).IsFocusable(false).ContentPadding(FMargin(12.0f, 5.0f))
					.ButtonStyle(DCCMenu::ButtonStyle(DCCMenu::Cyan, false))
					.IsEnabled_Lambda([Self]() { return Self.IsValid() && !Self->bSearching && !Self->bLeaving; })
					.OnClicked_Lambda([Self]() { if (Self.IsValid()) { Self->RefreshParties(); } return FReply::Handled(); })
					[ SNew(STextBlock).Text(NSLOCTEXT("DCC", "MenuPartyRefresh", "REFRESH")).Font(DCCMenu::Caps(9, 160)).ColorAndOpacity(Ink) ]
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SButton).IsFocusable(false).ContentPadding(FMargin(12.0f, 5.0f))
					.ButtonStyle(DCCMenu::ButtonStyle(DCCMenu::Cyan, false))
					.IsEnabled_Lambda([Self]() { return Self.IsValid() && !Self->bLeaving; })
					.OnClicked_Lambda([Self]() { if (Self.IsValid()) { Self->JoinFromInvite(); } return FReply::Handled(); })
					[ SNew(STextBlock).Text(NSLOCTEXT("DCC", "MenuPartyInvite", "USE A COPIED INVITE")).Font(DCCMenu::Caps(9, 160)).ColorAndOpacity(Ink) ]
				]
			]
		];

	if (!LastJoin.IsEmpty())
	{
		Panel->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
		[
			BigButton(NSLOCTEXT("DCC", "MenuRejoin", "REJOIN LAST PARTY"),
				FText::FromString(LastJoin),
				FLinearColor(0.55f, 0.75f, 0.85f), 14, NotLeaving, [Self]() { if (Self.IsValid()) { Self->RejoinLast(); } })
		];
	}

	// Last run crashed (Session/DCCCrashReport): offer to send it to Zoe. Nothing goes anywhere unless they press SEND.
	Panel->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
	[
		SNew(SBorder)
		.Visibility_Lambda([]() { return DCCCrashReport::HasPending() ? EVisibility::Visible : EVisibility::Collapsed; })
		.BorderImage(DCCMenu::Rounded(FLinearColor(0.25f, 0.03f, 0.06f, 0.85f), 4.0f))
		.Padding(FMargin(12.0f, 10.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Font(DCCMenu::Caps(10, 160)).ColorAndOpacity(DCCMenu::Pink)
				.Text(NSLOCTEXT("DCC", "CrashTitle", "THE GAME CRASHED LAST TIME"))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 8.0f)
			[
				SNew(STextBlock).Font(Font(10)).ColorAndOpacity(Dim).AutoWrapText(true)
				.Text_Lambda([]() { return FText::FromString(FString::Printf(TEXT("%s\nSending gives Zoe the game's log from that run, so she can fix it."), *DCCCrashReport::PendingSummary())); })
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 8.0f, 0.0f)
				[
					SNew(SButton).IsFocusable(false).ContentPadding(FMargin(12.0f, 5.0f))
					.ButtonStyle(DCCMenu::ButtonStyle(DCCMenu::Pink, false))
					.IsEnabled_Lambda([]() { return !DCCCrashReport::IsSending(); })
					.OnClicked_Lambda([Self]()
					{
						DCCCrashReport::Send([Self](bool bOk, const FString& Result)
						{
							if (Self.IsValid())
							{
								Self->SetMessage(Result, !bOk);
							}
						});
						return FReply::Handled();
					})
					[
						SNew(STextBlock).Font(DCCMenu::Caps(9, 160)).ColorAndOpacity(Ink)
						.Text_Lambda([]() { return DCCCrashReport::IsSending() ? NSLOCTEXT("DCC", "CrashSending", "SENDING...") : NSLOCTEXT("DCC", "CrashSend", "SEND CRASH REPORT"); })
					]
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SButton).IsFocusable(false).ContentPadding(FMargin(12.0f, 5.0f))
					.ButtonStyle(DCCMenu::ButtonStyle(DCCMenu::Cyan, false))
					.IsEnabled_Lambda([]() { return !DCCCrashReport::IsSending(); })
					.OnClicked_Lambda([]() { DCCCrashReport::Dismiss(); return FReply::Handled(); })
					[ SNew(STextBlock).Text(NSLOCTEXT("DCC", "CrashSkip", "NO THANKS")).Font(DCCMenu::Caps(9, 160)).ColorAndOpacity(Ink) ]
				]
			]
		]
	];

	Panel->AddSlot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 8.0f)
	[
		SNew(STextBlock).Font(Font(12, true)).AutoWrapText(true)
		.Text_Lambda([Self]() { return Self.IsValid() ? FText::FromString(Self->Message) : FText::GetEmpty(); })
		.ColorAndOpacity_Lambda([Self]() { return FSlateColor(Self.IsValid() && Self->bMessageIsError ? Bad : Good); })
		.Visibility_Lambda([Self]() { return Self.IsValid() && !Self->Message.IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed; })
	];

	// Whether Epic Online Services is signed in (parties work) or not (invite codes still do).
	Panel->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
	[
		SNew(STextBlock).Font(Font(10)).ColorAndOpacity(Dim).AutoWrapText(true)
		.Text_Lambda([]() { return FText::FromString(DCCOnline::GetStatusText()); })
	];

	Panel->AddSlot().FillHeight(1.0f)[ SNew(SSpacer) ];

	Panel->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
		[
			// Which build this is. Everyone in a party needs the same one (Session/DCCBuildStamp).
			SNew(STextBlock).Font(DCCMenu::Caps(7, 160)).ColorAndOpacity(DCCMenu::Dim)
			.Text(FText::FromString(FString::Printf(TEXT("BUILD  %s"), *DCCBuildStamp::Get().ToUpper())))
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 8.0f, 0.0f)
		[
			SNew(SButton)
			.IsFocusable(false)
			.ContentPadding(FMargin(14.0f, 6.0f))
			.IsEnabled(NotLeaving)
			.ButtonStyle(DCCMenu::ButtonStyle(DCCMenu::Gold, false))
			.OnClicked_Lambda([Self]() { if (Self.IsValid()) { Self->OpenShop(); } return FReply::Handled(); })
			[
				SNew(STextBlock).Text(NSLOCTEXT("DCC", "MenuShop", "PRIZES")).Font(DCCMenu::Caps(9, 160)).ColorAndOpacity(Ink)
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 8.0f, 0.0f)
		[
			SNew(SButton)
			.IsFocusable(false)
			.ContentPadding(FMargin(14.0f, 6.0f))
			.IsEnabled(NotLeaving)
			.ButtonStyle(DCCMenu::ButtonStyle(DCCMenu::Cyan, false))
			.OnClicked_Lambda([Self]() { if (Self.IsValid()) { Self->OpenPoseBench(); } return FReply::Handled(); })
			[
				SNew(STextBlock).Text(NSLOCTEXT("DCC", "MenuBench", "POSE BENCH")).Font(DCCMenu::Caps(9, 160)).ColorAndOpacity(Ink)
			]
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SButton)
			.IsFocusable(false)
			.ContentPadding(FMargin(18.0f, 6.0f))
			.ButtonStyle(DCCMenu::ButtonStyle(DCCMenu::Pink, false))
			.OnClicked_Lambda([Self]() { if (Self.IsValid()) { Self->Quit(); } return FReply::Handled(); })
			[
				SNew(STextBlock).Text(NSLOCTEXT("DCC", "MenuQuit", "QUIT")).Font(DCCMenu::Caps(9, 160)).ColorAndOpacity(Ink)
			]
		]
	];

	TSharedRef<SWidget> Menu =
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox)
			.WidthOverride(500.0f)
			[
				SNew(SBorder)
				.BorderImage(DCCMenu::Rounded(FLinearColor(0.012f, 0.01f, 0.03f, 0.9f), 0.0f))
				.Padding(FMargin(40.0f, 44.0f, 40.0f, 28.0f))
				[
					Panel
				]
			]
		]
		// A neon edge down the panel's right side, in the System's colour.
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox).WidthOverride(2.0f)[ SNew(SBorder).BorderImage(DCCMenu::Rounded(DCCMenu::WithAlpha(DCCMenu::Cyan, 0.55f), 0.0f)) ]
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		[
			SNew(SSpacer)
		];

	// Patch notes: the button top right (a red dot while there is something unread), and the panel under it.
	return SNew(SOverlay)
		+ SOverlay::Slot()[ Menu ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(FMargin(0.0f, 28.0f, 32.0f, 0.0f))
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SButton)
				.IsFocusable(false)
				.ContentPadding(FMargin(16.0f, 8.0f))
				.ButtonStyle(DCCMenu::ButtonStyle(DCCMenu::Cyan, false))
				.OnClicked_Lambda([Self]() { if (Self.IsValid()) { Self->ToggleNotes(); } return FReply::Handled(); })
				[
					SNew(STextBlock).Text(NSLOCTEXT("DCC", "MenuNotes", "PATCH NOTES")).Font(DCCMenu::Caps(9, 160)).ColorAndOpacity(Ink)
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(FMargin(0.0f, -5.0f, -5.0f, 0.0f))
			[
				SNew(SBox).WidthOverride(14.0f).HeightOverride(14.0f)
				.Visibility_Lambda([]() { return DCCPatchNotes::HasUnread() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				[
					SNew(SBorder).BorderImage(DCCMenu::Rounded(FLinearColor(0.95f, 0.12f, 0.12f), 7.0f, FLinearColor(1, 1, 1, 0.9f), 1.5f))
				]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Fill).Padding(FMargin(0.0f, 76.0f, 32.0f, 40.0f))
		[
			SNew(SBox).WidthOverride(560.0f)
			.Visibility_Lambda([Self]() { return Self.IsValid() && Self->bNotesOpen ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				BuildNotesPanel()
			]
		];
}

void UDCCCharacterSelectWidget::ToggleNotes()
{
	bNotesOpen = !bNotesOpen;
	if (bNotesOpen)
	{
		DCCPatchNotes::MarkRead();
	}
}

TSharedRef<SWidget> UDCCCharacterSelectWidget::BuildNotesPanel()
{
	TWeakObjectPtr<UDCCCharacterSelectWidget> Self(this);
	TSharedRef<SScrollBox> Scroll = SNew(SScrollBox);
	const TArray<DCCPatchNotes::FEntry>& Entries = DCCPatchNotes::All();
	if (Entries.Num() == 0)
	{
		Scroll->AddSlot()[ SNew(STextBlock).Font(Font(11)).ColorAndOpacity(Dim).Text(NSLOCTEXT("DCC", "NotesNone", "No patch notes yet.")) ];
	}
	for (const DCCPatchNotes::FEntry& E : Entries)
	{
		Scroll->AddSlot().Padding(0.0f, 4.0f, 0.0f, 2.0f)
		[
			SNew(STextBlock).Font(DCCMenu::Caps(12, 120)).ColorAndOpacity(DCCMenu::Gold).Text(FText::FromString(E.Title.ToUpper()))
		];
		Scroll->AddSlot().Padding(0.0f, 0.0f, 0.0f, 6.0f)
		[
			SNew(STextBlock).Font(DCCMenu::Caps(7, 160)).ColorAndOpacity(DCCMenu::Dim).Text(FText::FromString(E.Id))
		];
		for (const FString& Line : E.Lines)
		{
			Scroll->AddSlot().Padding(8.0f, 0.0f, 8.0f, 6.0f)
			[
				SNew(STextBlock).Font(Font(11)).ColorAndOpacity(Ink).AutoWrapText(true).Text(FText::FromString(TEXT("\u2022  ") + Line))
			];
		}
		Scroll->AddSlot()[ SNew(SSpacer).Size(FVector2D(1.0f, 14.0f)) ];
	}

	return SNew(SBorder)
		.BorderImage(DCCMenu::Rounded(FLinearColor(0.012f, 0.01f, 0.03f, 0.94f), 10.0f, DCCMenu::WithAlpha(DCCMenu::Cyan, 0.55f), 1.5f))
		.Padding(FMargin(24.0f, 20.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(NSLOCTEXT("DCC", "NotesTitle", "PATCH NOTES")).Font(DCCMenu::Caps(16, 200)).ColorAndOpacity(DCCMenu::Cyan)
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SButton)
					.IsFocusable(false)
					.ContentPadding(FMargin(14.0f, 6.0f))
					.ButtonStyle(DCCMenu::ButtonStyle(DCCMenu::Pink, false))
					.OnClicked_Lambda([Self]() { if (Self.IsValid()) { Self->ToggleNotes(); } return FReply::Handled(); })
					[
						SNew(STextBlock).Text(NSLOCTEXT("DCC", "NotesClose", "CLOSE")).Font(DCCMenu::Caps(9, 160)).ColorAndOpacity(Ink)
					]
				]
			]
			+ SVerticalBox::Slot().FillHeight(1.0f)[ Scroll ]
		];
}

FReply UDCCCharacterSelectWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Up || Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_DPad_Left)
	{
		Step(-1);
		return FReply::Handled();
	}
	if (Key == EKeys::Down || Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_DPad_Right)
	{
		Step(1);
		return FReply::Handled();
	}
	if (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom)
	{
		if (!InKeyEvent.IsRepeat())
		{
			Play();
		}
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UDCCCharacterSelectWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// A click on the stage side keeps keyboard focus here, so Enter still works.
	return FReply::Handled().SetUserFocus(TakeWidget());
}

void UDCCCharacterSelectWidget::Step(int32 Direction)
{
	const TArray<FName>& Roster = DCCSession::Roster();
	const int32 Current = FMath::Max(0, Roster.IndexOfByKey(DCCSession::GetPreferredCrawler()));
	Pick(Roster[(Current + Direction + Roster.Num()) % Roster.Num()]);
}

void UDCCCharacterSelectWidget::Pick(FName CrawlerId)
{
	if (!bLeaving)
	{
		if (CrawlerId != DCCSession::GetPreferredCrawler())
		{
			// A different crawler: whatever was typed was for the last one.
			if (PasswordBox.IsValid()) { PasswordBox->SetText(FText::GetEmpty()); }
			if (NewPasswordBox.IsValid()) { NewPasswordBox->SetText(FText::GetEmpty()); }
			bChangingPassword = false;
		}
		DCCSession::SwitchCrawler(GetOwningPlayer(), CrawlerId);
	}
}

void UDCCCharacterSelectWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	PasswordBox.Reset();
	NewPasswordBox.Reset();
}

FString UDCCCharacterSelectWidget::PasswordHash() const
{
	const FName Crawler = DCCSession::GetPreferredCrawler();
	const FString Typed = PasswordBox.IsValid() ? PasswordBox->GetText().ToString() : FString();
	return Typed.IsEmpty() ? DCCSession::GetSavedPasswordHash(Crawler) : DCCProfile::HashPassword(Crawler.ToString(), Typed);
}

bool UDCCCharacterSelectWidget::IsUnlocked() const
{
	return DCCProfile::CheckPassword(DCCSession::GetPreferredCrawler().ToString(), PasswordHash());
}

bool UDCCCharacterSelectWidget::RequireUnlocked()
{
	const FName Crawler = DCCSession::GetPreferredCrawler();
	if (!IsUnlocked())
	{
		SetMessage(FString::Printf(TEXT("%s is locked. Type %s's password in the box under the crawlers."), *Crawler.ToString(), *Crawler.ToString()), true);
		return false;
	}
	DCCSession::SavePasswordHash(Crawler, PasswordHash());
	if (DCCDm::IsDmKey(Crawler.ToString()))
	{
		DCCDm::SetLocalProven(true); // the DM panel and her save open for this run (DCCDm)
	}
	return true;
}

void UDCCCharacterSelectWidget::SaveNewPassword()
{
	const FName Crawler = DCCSession::GetPreferredCrawler();
	const FString New = NewPasswordBox.IsValid() ? NewPasswordBox->GetText().ToString() : FString();
	if (New.Len() < 3)
	{
		SetMessage(TEXT("A new password needs at least 3 characters."), true);
		return;
	}
	if (DCCDm::IsDmKey(Crawler.ToString()))
	{
		SetMessage(TEXT("Zoe's password is built into the game itself. Changing it needs a new build."), true);
		return;
	}
	if (!RequireUnlocked())
	{
		return;
	}
	const FString NewHash = DCCProfile::HashPassword(Crawler.ToString(), New);
	if (DCCProfile::ChangePassword(Crawler.ToString(), PasswordHash(), NewHash))
	{
		DCCSession::SavePasswordHash(Crawler, NewHash);
		if (PasswordBox.IsValid()) { PasswordBox->SetText(FText::GetEmpty()); }
		if (NewPasswordBox.IsValid()) { NewPasswordBox->SetText(FText::GetEmpty()); }
		bChangingPassword = false;
		SetMessage(FString::Printf(TEXT("%s's password is changed. This PC will remember it."), *Crawler.ToString()), false);
	}
	else
	{
		SetMessage(TEXT("Could not change the password."), true);
	}
}

void UDCCCharacterSelectWidget::Play()
{
	if (bLeaving || !RequireUnlocked())
	{
		return;
	}
	bLeaving = DCCArcade::Travel(GetWorld(), TEXT("Lobby"));
	SetMessage(bLeaving ? TEXT("Opening the Safe Room...") : TEXT("Could not open the Safe Room. Try again."), !bLeaving);
}

void UDCCCharacterSelectWidget::HostParty()
{
	if (bLeaving || !RequireUnlocked())
	{
		return;
	}
	// Open this world to the network, then travel: Travel adds ?listen for a
	// listen server, so the Den comes up hosted. The party menu opens there
	// with the invite ready to copy.
	FString Error;
	if (!DCCSession::StartHosting(GetWorld(), GetOwningPlayer(), Error))
	{
		SetMessage(Error, true);
		return;
	}
	bLeaving = DCCArcade::Travel(GetWorld(), TEXT("Lobby"));
	if (bLeaving)
	{
		DCCOnline::HostParty(DCCSession::GetPreferredCrawler().ToString()); // friends see it under JOIN A PARTY
	}
	SetMessage(bLeaving ? TEXT("Hosting. Opening the Safe Room...") : TEXT("Could not open the Safe Room. Try again."), !bLeaving);
}

bool UDCCCharacterSelectWidget::ReadyToJoin()
{
	if (bLeaving)
	{
		return false;
	}
	// The host has the saves, so the host decides whether the password is right. Send what was typed (or what
	// this PC remembers); a wrong one comes back here as an error.
	if (PasswordHash().IsEmpty())
	{
		SetMessage(FString::Printf(TEXT("Type %s's password in the box under the crawlers first."), *DCCSession::GetPreferredCrawler().ToString()), true);
		return false;
	}
	// Zoe's is checked here, against the game itself (DCCDm): a typo must not replace the good one this PC remembers.
	if (DCCDm::IsDmKey(DCCSession::GetPreferredCrawler().ToString()))
	{
		return RequireUnlocked();
	}
	DCCSession::SavePasswordHash(DCCSession::GetPreferredCrawler(), PasswordHash());
	return true;
}

void UDCCCharacterSelectWidget::JoinParty()
{
	if (bLeaving)
	{
		return;
	}
	// Signed in to Epic: show the open parties. Not: the invite on the clipboard, as before.
	if (!DCCOnline::IsOnline())
	{
		JoinFromInvite();
		return;
	}
	bPartyPicker = !bPartyPicker;
	if (bPartyPicker)
	{
		RefreshParties();
	}
}

void UDCCCharacterSelectWidget::JoinFromInvite()
{
	if (!ReadyToJoin())
	{
		return;
	}
	FString Target;
	if (!DCCSession::JoinFromClipboard(GetOwningPlayer(), Target))
	{
		SetMessage(TEXT("No invite found. Copy the whole message your host sent (Ctrl+C), then click again."), true);
		return;
	}
	bLeaving = true;
	SetMessage(FString::Printf(TEXT("Joining the party at %s..."), *Target), false);
}

void UDCCCharacterSelectWidget::RefreshParties()
{
	if (bSearching)
	{
		return;
	}
	bSearching = true;
	PartyNote = TEXT("Looking for parties...");
	if (PartyList.IsValid())
	{
		PartyList->ClearChildren();
	}
	TWeakObjectPtr<UDCCCharacterSelectWidget> Self(this);
	DCCOnline::FindParties([Self](const TArray<DCCOnline::FParty>& Parties, const FString& Error)
	{
		UDCCCharacterSelectWidget* W = Self.Get();
		if (!W)
		{
			return;
		}
		W->bSearching = false;
		if (!W->PartyList.IsValid())
		{
			return;
		}
		W->PartyList->ClearChildren();
		if (!Error.IsEmpty())
		{
			W->PartyNote = Error;
			return;
		}
		W->PartyNote = Parties.Num() == 0
			? TEXT("No open parties right now. Ask a friend to click HOST A PARTY, then REFRESH.")
			: TEXT("Pick a party:");
		for (int32 i = 0; i < Parties.Num(); ++i)
		{
			const DCCOnline::FParty& Party = Parties[i];
			const FString Title = FString::Printf(TEXT("%s's party"), *Party.HostName);
			const FString Sub = FString::Printf(TEXT("%s  -  %d of %d crawlers"), Party.Place.IsEmpty() ? TEXT("Safe Room") : *Party.Place,
				Party.Players, Party.MaxPlayers);
			W->PartyList->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
			[
				BigButton(FText::FromString(Title), FText::FromString(Sub), FLinearColor(0.45f, 0.85f, 1.0f), 16,
					TAttribute<bool>::CreateLambda([Self]() { return Self.IsValid() && !Self->bLeaving; }),
					[Self, i]() { if (Self.IsValid()) { Self->JoinOnline(i); } })
			];
		}
	});
}

void UDCCCharacterSelectWidget::JoinOnline(int32 Index)
{
	if (!ReadyToJoin())
	{
		return;
	}
	bLeaving = true;
	SetMessage(TEXT("Joining the party..."), false);
	TWeakObjectPtr<UDCCCharacterSelectWidget> Self(this);
	DCCOnline::JoinParty(Index, [Self](const FString& Address, const FString& Error)
	{
		UDCCCharacterSelectWidget* W = Self.Get();
		if (!W)
		{
			return;
		}
		if (!Error.IsEmpty())
		{
			W->bLeaving = false;
			W->SetMessage(Error, true);
			return;
		}
		DCCSession::Join(W->GetOwningPlayer(), Address);
	});
}

void UDCCCharacterSelectWidget::RejoinLast()
{
	const FString LastJoin = DCCSession::GetLastJoinTarget();
	if (bLeaving || LastJoin.IsEmpty())
	{
		return;
	}
	if (PasswordHash().IsEmpty())
	{
		SetMessage(FString::Printf(TEXT("Type %s's password in the box under the crawlers first."), *DCCSession::GetPreferredCrawler().ToString()), true);
		return;
	}
	DCCSession::SavePasswordHash(DCCSession::GetPreferredCrawler(), PasswordHash());
	bLeaving = true;
	SetMessage(FString::Printf(TEXT("Rejoining %s..."), *LastJoin), false);
	DCCSession::Join(GetOwningPlayer(), LastJoin);
}

void UDCCCharacterSelectWidget::OpenPoseBench()
{
	APlayerController* PC = GetOwningPlayer();
	if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		if (!Hud->IsGearBenchOpen())
		{
			Hud->ToggleGearBench(); // its own Close (or F3) brings the menu back
		}
	}
}

void UDCCCharacterSelectWidget::OpenShop()
{
	if (!RequireUnlocked())
	{
		return; // the counter spends this crawler's tickets
	}
	APlayerController* PC = GetOwningPlayer();
	if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		Hud->OpenCosmeticShop(); // its DONE button brings the menu back
	}
}

void UDCCCharacterSelectWidget::Quit()
{
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->ConsoleCommand(TEXT("quit"));
	}
}

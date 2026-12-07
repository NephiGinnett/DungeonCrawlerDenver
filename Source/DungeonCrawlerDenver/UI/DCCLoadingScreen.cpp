#include "UI/DCCLoadingScreen.h"

#include "MoviePlayer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	bool GShowing = false;
}

void DCCLoading::Begin(const FString& Title, const FString& Subtitle)
{
	if (GShowing || GIsEditor || !IsMoviePlayerEnabled())
	{
		return;
	}
	IGameMoviePlayer* Player = GetMoviePlayer();
	if (!Player || Player->IsMovieCurrentlyPlaying())
	{
		return;
	}
	// The same card the HUD draws afterwards (UI/DCCHUD.cpp, the intro's loading card): black, the show's name, gold.
	FLoadingScreenAttributes Screen;
	Screen.bAutoCompleteWhenLoadingCompletes = true; // ends when End() says the loading is done
	Screen.MinimumLoadingScreenDisplayTime = 0.0f;
	Screen.WidgetLoadingScreen =
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor::Black)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 0.0f, 0.0f, 10.0f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Title))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 44))
				.ColorAndOpacity(FLinearColor(1.0f, 0.78f, 0.31f))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 0.0f, 0.0f, 36.0f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Subtitle))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 22))
				.ColorAndOpacity(FLinearColor(0.92f, 0.86f, 1.0f))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SThrobber)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 14.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("Building the set...")))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
				.ColorAndOpacity(FLinearColor(0.75f, 0.72f, 0.7f))
			]
		];
	Player->SetupLoadingScreen(Screen);
	GShowing = Player->PlayMovie();
	UE_LOG(LogTemp, Log, TEXT("[DCC Loading] %s"), GShowing ? TEXT("screen up") : TEXT("the movie player would not start"));
}

void DCCLoading::End()
{
	if (!GShowing)
	{
		return;
	}
	GShowing = false;
	if (IGameMoviePlayer* Player = GetMoviePlayer())
	{
		Player->WaitForMovieToFinish();
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Loading] screen down"));
}

#include "UI/DCCHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Misc/ConfigCacheIni.h"

void ADCCHUD::PushAchievement(const FString& Title, const FString& Reward)
{
	FAchieveToast Toast;
	Toast.Title = Title.IsEmpty() ? TEXT("Achievement") : Title;
	Toast.Reward = Reward.IsEmpty() ? TEXT("on the record") : Reward;
	AchieveToasts.Add(Toast);
	UE_LOG(LogTemp, Log, TEXT("[DCC Achieve] queued '%s' (%s)  depth %d"), *Toast.Title, *Toast.Reward, AchieveToasts.Num());
}

// Achievement unlocked (restyled 2026-11-30, Zoe: "they could use some polish to look more like the floor one and level up
// announcements"). The System window's look, smaller and up top so play goes on under it: an outer glow, faint scanlines,
// a gold frame with corner brackets, "[ ACHIEVEMENT UNLOCKED ]", the title large, a gold rule, what it paid. It unrolls,
// a light sweeps across it as it lands, it holds, and it lifts away. Queued ones follow one by one ("2 MORE").
void ADCCHUD::DrawAchievementPopups()
{
	if (!Canvas || AchieveToasts.Num() == 0 || !GEngine)
	{
		return;
	}

	const double Now = GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.0;
	FAchieveToast& Toast = AchieveToasts[0];
	if (Toast.StartedAt < 0.0)
	{
		Toast.StartedAt = Now;
	}
	const float Age = float(Now - Toast.StartedAt);
	constexpr float Hold = 4.6f, Leave = 0.45f;
	if (Age >= Hold + Leave)
	{
		UE_LOG(LogTemp, Log, TEXT("[DCC Achieve] done '%s'"), *Toast.Title);
		AchieveToasts.RemoveAt(0);
		return;
	}

	// Unroll like the System window, then lift and fade at the end.
	const float Unroll = FMath::InterpEaseOut(0.0f, 1.0f, FMath::Clamp(Age / 0.28f, 0.0f, 1.0f), 3.0f);
	const float Out = FMath::Clamp((Age - Hold) / Leave, 0.0f, 1.0f);
	const float Alpha = 1.0f - Out;
	const float TextAlpha = FMath::Clamp((Age - 0.2f) / 0.25f, 0.0f, 1.0f) * Alpha;
	const FLinearColor Accent(1.0f, 0.78f, 0.22f); // the Reward gold the level-up window uses

	UFont* TitleFont = GEngine->GetLargeFont();
	UFont* BodyFont = GEngine->GetMediumFont();
	const FString Header = TEXT("[ ACHIEVEMENT UNLOCKED ]");
	const FString Title = Toast.Title.ToUpper();
	const FString Reward = Toast.Reward;
	float HW = 0.0f, HH = 0.0f, TW = 0.0f, TH = 0.0f, RW = 0.0f, RH = 0.0f;
	GetTextSize(Header, HW, HH, BodyFont, 1.0f);
	GetTextSize(Title, TW, TH, TitleFont, 1.3f);
	GetTextSize(Reward, RW, RH, BodyFont, 1.0f);

	const float Pad = 28.0f;
	const float PanelW = FMath::Clamp(FMath::Max3(HW, TW, RW) + Pad * 2.0f + 40.0f, 460.0f, FMath::Min(760.0f, Canvas->SizeX - 80.0f));
	const float FullH = Pad * 0.6f + 28.0f + 40.0f + 14.0f + 26.0f + Pad * 0.6f;
	const float PanelH = FMath::Max(6.0f, FullH * Unroll);
	const float X = (Canvas->SizeX - PanelW) * 0.5f;
	const float Y = Canvas->SizeY * 0.11f - 40.0f * Out;

	// Outer glow.
	for (int32 Ring = 4; Ring >= 1; --Ring)
	{
		const float Grow = Ring * 3.0f;
		DrawRect(FLinearColor(Accent.R, Accent.G, Accent.B, 0.10f * Unroll * Alpha), X - Grow, Y - Grow, PanelW + Grow * 2.0f, PanelH + Grow * 2.0f);
	}
	DrawRect(FLinearColor(0.01f, 0.03f, 0.09f, 0.94f * Alpha), X, Y, PanelW, PanelH);
	for (float LineY = Y + 3.0f; LineY < Y + PanelH; LineY += 5.0f)
	{
		DrawRect(FLinearColor(Accent.R, Accent.G, Accent.B, 0.035f * Alpha), X, LineY, PanelW, 1.0f);
	}

	// The sweep: a soft bright band crossing once as it lands.
	const float Sweep = (Age - 0.3f) / 0.7f;
	if (Sweep > 0.0f && Sweep < 1.0f)
	{
		const float SX = X - 120.0f + (PanelW + 240.0f) * Sweep;
		for (int32 k = 0; k < 6; ++k)
		{
			const float BandX = SX + k * 14.0f;
			const float BandW = 14.0f;
			const float Left = FMath::Max(X, BandX), Right = FMath::Min(X + PanelW, BandX + BandW);
			if (Right > Left)
			{
				DrawRect(FLinearColor(1.0f, 0.95f, 0.8f, 0.05f * (3.0f - FMath::Abs(k - 2.5f)) * Alpha), Left, Y, Right - Left, PanelH);
			}
		}
	}

	// Hard frame plus corner brackets.
	const FLinearColor Frame(Accent.R, Accent.G, Accent.B, Alpha);
	const float T = 2.0f;
	DrawRect(Frame, X, Y, PanelW, T);
	DrawRect(Frame, X, Y + PanelH - T, PanelW, T);
	DrawRect(Frame, X, Y, T, PanelH);
	DrawRect(Frame, X + PanelW - T, Y, T, PanelH);
	const float Bracket = 20.0f, BT = 5.0f;
	if (PanelH > Bracket * 2.0f)
	{
		DrawRect(Frame, X - 4.0f, Y - 4.0f, Bracket, BT);
		DrawRect(Frame, X - 4.0f, Y - 4.0f, BT, Bracket);
		DrawRect(Frame, X + PanelW + 4.0f - Bracket, Y - 4.0f, Bracket, BT);
		DrawRect(Frame, X + PanelW + 4.0f - BT, Y - 4.0f, BT, Bracket);
		DrawRect(Frame, X - 4.0f, Y + PanelH + 4.0f - BT, Bracket, BT);
		DrawRect(Frame, X - 4.0f, Y + PanelH + 4.0f - Bracket, BT, Bracket);
		DrawRect(Frame, X + PanelW + 4.0f - Bracket, Y + PanelH + 4.0f - BT, Bracket, BT);
		DrawRect(Frame, X + PanelW + 4.0f - BT, Y + PanelH + 4.0f - Bracket, BT, Bracket);
	}
	if (TextAlpha <= 0.0f)
	{
		return;
	}

	float CursorY = Y + Pad * 0.6f;
	DrawText(Header, FLinearColor(Accent.R, Accent.G, Accent.B, TextAlpha), X + (PanelW - HW) * 0.5f, CursorY, BodyFont, 1.0f);
	CursorY += 28.0f;
	// The title lands a touch large and settles.
	const float Pop = 1.0f + 0.12f * FMath::Clamp(1.0f - (Age - 0.2f) / 0.3f, 0.0f, 1.0f);
	GetTextSize(Title, TW, TH, TitleFont, 1.3f * Pop);
	DrawText(Title, FLinearColor(1.0f, 1.0f, 1.0f, TextAlpha), X + (PanelW - TW) * 0.5f, CursorY - (Pop - 1.0f) * 20.0f, TitleFont, 1.3f * Pop);
	CursorY += 40.0f;
	DrawRect(FLinearColor(Accent.R, Accent.G, Accent.B, 0.55f * TextAlpha), X + Pad, CursorY, PanelW - Pad * 2.0f, 1.0f);
	CursorY += 14.0f;
	DrawText(Reward, FLinearColor(0.88f, 0.94f, 1.0f, TextAlpha), X + (PanelW - RW) * 0.5f, CursorY, BodyFont, 1.0f);
	if (AchieveToasts.Num() > 1)
	{
		const FString More = FString::Printf(TEXT("%d MORE"), AchieveToasts.Num() - 1);
		float MW = 0.0f, MH = 0.0f;
		GetTextSize(More, MW, MH, GEngine->GetSmallFont(), 1.0f);
		DrawText(More, FLinearColor(Accent.R, Accent.G, Accent.B, 0.8f * TextAlpha), X + PanelW - MW - 12.0f, Y + PanelH - MH - 6.0f, GEngine->GetSmallFont(), 1.0f);
	}
}

#include "Arcade/DCCAudience.h"

#include "Arcade/DCCAudienceLines.h"
#include "Arcade/DCCArcadeArena.h"
#include "Arcade/DCCBossPanel.h"
#include "Stats/DCCStatsComponent.h"

#include "Session/DCCProfile.h"

#include "Items/DCCLootBoxTypes.h"

#include "Items/DCCInventoryComponent.h"

#include "Arcade/DCCWalletComponent.h"
#include "Arcade/DCCBoombox.h"
#include "Arcade/DCCCosmetics.h"
#include "Arcade/DCCSprayTag.h"
#include "Characters/DCCCharacterBase.h"
#include "Combat/DCCGameState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Favor/DCCFavorComponent.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformTime.h"

namespace
{
	/** How big a moment is: viewers gained, hype gained, favor earned, how likely chat is to react at all. */
	void Size(DCCAudience::EMoment Kind, int32& Viewers, float& Hype, int32& Favor, float& Talk)
	{
		using EM = DCCAudience::EMoment;
		switch (Kind)
		{
		case EM::Kill:         Viewers = 180;  Hype = 0.06f; Favor = 1; Talk = 0.35f; break;
		case EM::BossDown:     Viewers = 2500; Hype = 0.5f;  Favor = 6; Talk = 1.0f;  break;
		case EM::Downed:       Viewers = 600;  Hype = 0.12f; Favor = 0; Talk = 0.9f;  break;
		case EM::Revive:       Viewers = 900;  Hype = 0.18f; Favor = 3; Talk = 0.9f;  break;
		case EM::Trick:        Viewers = 250;  Hype = 0.07f; Favor = 1; Talk = 0.3f;  break;
		case EM::PerfectTrick: Viewers = 600;  Hype = 0.14f; Favor = 2; Talk = 0.6f;  break;
		case EM::Jackpot:      Viewers = 1200; Hype = 0.25f; Favor = 2; Talk = 1.0f;  break;
		case EM::Achievement:  Viewers = 400;  Hype = 0.08f; Favor = 1; Talk = 0.7f;  break;
		case EM::LevelUp:      Viewers = 500;  Hype = 0.1f;  Favor = 1; Talk = 0.8f;  break;
		case EM::RoomClear:    Viewers = 700;  Hype = 0.15f; Favor = 2; Talk = 0.6f;  break;
		case EM::Emote:        Viewers = 120;  Hype = 0.03f; Favor = 0; Talk = 0.3f;  break;
		case EM::BossEmote:    Viewers = 700;  Hype = 0.12f; Favor = 2; Talk = 0.9f;  break;
		case EM::Music:        Viewers = 40;   Hype = 0.01f; Favor = 0; Talk = 0.0f;  break;
		case EM::Spray:        Viewers = 30;   Hype = 0.0f;  Favor = 0; Talk = 0.0f;  break;
		default:               Viewers = 300;  Hype = 0.08f; Favor = 0; Talk = 0.7f;  break;
		}
	}

	TMap<FString, double>& TipAt()
	{
		static TMap<FString, double> Map;
		return Map;
	}

	FString NameOf(const ADCCCharacterBase* Who)
	{
		if (!Who)
		{
			return TEXT("someone");
		}
		return Who->DisplayName.IsEmpty() ? Who->GetName() : Who->DisplayName.ToString();
	}
}

namespace
{
	int32 FameFor(DCCAudience::EMoment Kind)
	{
		using EM = DCCAudience::EMoment;
		switch (Kind)
		{
		case EM::Kill: return 3;
		case EM::BossDown: return 40;
		case EM::Revive: return 12;
		case EM::Trick: return 3;
		case EM::PerfectTrick: return 8;
		case EM::Jackpot: return 10;
		case EM::Achievement: return 8;
		case EM::LevelUp: return 10;
		case EM::RoomClear: return 6;
		case EM::Emote: return 4;
		case EM::BossEmote: return 10;
		case EM::Music: return 2;
		case EM::Spray: return 1;
		default: return 0;
		}
	}

	struct FFameWindow
	{
		double Start = 0.0;
		int32 Earned = 0;
	};

	void GiveFame(ADCCCharacterBase* Who, DCCAudience::EMoment Kind, float Hype)
	{
		APlayerState* Player = Who ? Who->GetPlayerState() : nullptr;
		if (!Player || !Who->IsPlayerControlled())
		{
			return;
		}
		int32 Gain = FMath::RoundToInt(FameFor(Kind) * (1.0f + FMath::Clamp(Hype, 0.0f, 1.0f)));
		if (Gain <= 0)
		{
			return;
		}
		const FString Key = DCCProfile::KeyFor(Player);
		// At most 150 a minute: the audience rewards a show, not a grind.
		static TMap<FString, FFameWindow> Windows;
		FFameWindow& Window = Windows.FindOrAdd(Key);
		const double Now = FPlatformTime::Seconds();
		if (Now - Window.Start > 60.0)
		{
			Window.Start = Now;
			Window.Earned = 0;
		}
		Gain = FMath::Min(Gain, 150 - Window.Earned);
		if (Gain <= 0)
		{
			return;
		}
		Window.Earned += Gain;

		static const TCHAR* Names[] = { TEXT("?"), TEXT("Bronze"), TEXT("Silver"), TEXT("Gold"), TEXT("Platinum"), TEXT("Legendary"), TEXT("Celestial") };
		int32 Fame = FMath::RoundToInt(DCCProfile::GetForKey(Key, TEXT("Audience"), TEXT("Fame"), 0.0f)) + Gain;
		int32 Level = FMath::RoundToInt(DCCProfile::GetForKey(Key, TEXT("Audience"), TEXT("FameLevel"), 0.0f));
		while (Fame >= DCCAudience::FameToNext(Level))
		{
			Fame -= DCCAudience::FameToNext(Level);
			++Level;
			const uint8 Tier = DCCAudience::FameReward(Level);
			if (Who->Inventory)
			{
				Who->Inventory->GrantLootBox(static_cast<EDCCLootBoxTier>(Tier));
			}
			if (Who->Wallet)
			{
				Who->Wallet->Client_FameLevel(Level, Tier);
			}
			if (ADCCGameState* State = Who->GetWorld() ? Who->GetWorld()->GetGameState<ADCCGameState>() : nullptr)
			{
				State->AddChatMessage(EDCCChatChannel::Chatter, TEXT("SponsorDesk"), nullptr, FString(),
					FText::FromString(FString::Printf(TEXT("%s hit Fame %d. A %s box is on its way."), *NameOf(Who), Level, Names[FMath::Min<int32>(Tier, 6)])), false);
			}
			UE_LOG(LogTemp, Log, TEXT("[DCC Fame] %s reached Fame %d: %s box"), *Key, Level, Names[FMath::Min<int32>(Tier, 6)]);
		}
		DCCProfile::SetForKey(Key, TEXT("Audience"), TEXT("Fame"), float(Fame));
		DCCProfile::SetForKey(Key, TEXT("Audience"), TEXT("FameLevel"), float(Level));
		if (Who->Wallet)
		{
			Who->Wallet->Fame = Fame;
			Who->Wallet->FameLevel = Level;
			Who->Wallet->GrantSuitIfEarned(Key); // Hiss's suit quest (DCCCosmetics::SuitFame)
		}
	}
}

namespace
{
	/** What the room is watching right now: DCCAudience::Tick reads it twice a second. */
	struct FRoom
	{
		DCCAudienceLines::EMood Mood = DCCAudienceLines::EMood::Idle;
		FName GameId;
		FString Boss;             // "The Red Rock Resinator"
		float BossHealth = 1.0f;  // 0..1
		float Near = 0.0f;        // 0..1, how close the nearest crawler is to a boss fight
		bool Clutch = false;      // a crawler is on almost nothing
		FString ClutchName;
		double WonAt = -1000.0;
		TArray<FString> Names;    // living crawlers
	};

	/** "THE RED ROCK RESINATOR" -> "The Red Rock Resinator": chat does not shout every name. */
	FString Calm(const FString& Name)
	{
		TArray<FString> Words;
		Name.ToLower().ParseIntoArray(Words, TEXT(" "), true);
		for (FString& Word : Words)
		{
			Word[0] = FChar::ToUpper(Word[0]);
		}
		return FString::Join(Words, TEXT(" "));
	}

	FRoom ReadRoom(ADCCGameState* State)
	{
		using DCCAudienceLines::EMood;
		FRoom Room;
		UWorld* World = State->GetWorld();
		ADCCArcadeArena* Arena = nullptr;
		for (TActorIterator<ADCCArcadeArena> It(World); It; ++It)
		{
			Arena = *It;
			break;
		}
		Room.GameId = Arena ? Arena->GetGameId() : NAME_None;

		bool bFight = false, bCast = false, bWon = false, bLost = false;
		float LowestHp = 1.0f;
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			ADCCCharacterBase* Crawler = *It;
			if (!Crawler || !Crawler->IsPlayerControlled())
			{
				continue;
			}
			const bool bAlive = Crawler->IsAlive();
			if (bAlive)
			{
				Room.Names.Add(NameOf(Crawler));
				const float Hp = Crawler->Stats ? Crawler->Stats->GetHealthFraction() : 1.0f;
				if (Hp < 0.2f && Hp < LowestHp)
				{
					LowestHp = Hp;
					Room.Clutch = true;
					Room.ClutchName = NameOf(Crawler);
				}
			}
			if (!Arena)
			{
				continue;
			}
			FString Ahead;
			const float Near = Arena->BossNearness(Crawler, Ahead);
			if (Near > Room.Near)
			{
				Room.Near = Near;
				Room.Boss = Ahead;
			}
			FDCCBossPanel Panel;
			if (!Arena->BossBarIsEnemy() || !Arena->GetBossPanel(Crawler, Panel) || !Panel.bActive)
			{
				continue;
			}
			Room.Boss = Calm(Panel.Name);
			const ADCCCharacterBase* Body = Panel.Boss.Get();
			const float Health = Body && Body->Stats ? Body->Stats->GetHealthFraction() : FMath::Clamp(Panel.Fraction, 0.0f, 1.0f);
			if (Body && Body->IsPeaceful())
			{
				continue; // Zophie: there is no fight to get loud about
			}
			bWon |= Panel.Result == 1 || (Body && !Body->IsAlive());
			bLost |= Panel.Result == 2;
			bFight |= Panel.Result == 0;
			bCast |= Panel.Result == 0 && Panel.CastFraction >= 0.0f && Panel.BreakFraction < 1.0f;
			Room.BossHealth = FMath::Min(Room.BossHealth, Health);
		}

		// The win is loud for a while after the boss falls, however the arena reports it afterwards.
		static TWeakObjectPtr<UWorld> WonWorld;
		static double WonAt = -1000.0;
		const double Now = World->GetTimeSeconds();
		if (bWon && (WonWorld.Get() != World || Now - WonAt > 120.0))
		{
			WonWorld = World;
			WonAt = Now;
		}
		Room.WonAt = WonWorld.Get() == World ? WonAt : -1000.0;
		const bool bRecentWin = Now - Room.WonAt < 40.0;

		if (Room.GameId == FName(TEXT("Zophie")))
		{
			Room.Mood = EMood::Cute;
		}
		else if (bRecentWin)
		{
			Room.Mood = EMood::BossWon;
		}
		else if (bLost)
		{
			Room.Mood = EMood::BossLost;
		}
		else if (bFight && Room.BossHealth < 0.25f)
		{
			Room.Mood = EMood::BossLow;
		}
		else if (bCast)
		{
			Room.Mood = EMood::BossCast;
		}
		else if (bFight)
		{
			Room.Mood = EMood::BossFight;
		}
		else if (Room.Near > 0.2f)
		{
			Room.Mood = EMood::Approach;
		}
		else if (Room.Clutch)
		{
			Room.Mood = EMood::Clutch;
		}
		return Room;
	}
}

namespace DCCAudience
{
	void Moment(const UObject* WorldContext, ADCCCharacterBase* Who, EMoment Kind)
	{
		UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		ADCCGameState* State = World ? World->GetGameState<ADCCGameState>() : nullptr;
		if (!State || !State->HasAuthority())
		{
			return;
		}
		int32 Viewers = 0, Favor = 0;
		float Hype = 0.0f, Talk = 0.0f;
		Size(Kind, Viewers, Hype, Favor, Talk);
		// Only the crawlers' moments are the show. A mob killing a mob is not content.
		const bool bCrawler = Who && Who->IsCrawler();
		if (!bCrawler && Kind != EMoment::BossDown)
		{
			return;
		}
		State->LiveViewers += FMath::RoundToInt(Viewers * FMath::FRandRange(0.7f, 1.3f) * DCCCosmetics::BoythrobViewerMultiplier(World));
		State->Hype = FMath::Min(1.0f, State->Hype + Hype);
		if (Kind == EMoment::BossDown)
		{
			// The peak of the show: the room fills to the top and stays there for a while before it starts to drift off.
			State->Hype = 1.0f;
			State->HypeHoldUntil = World->GetTimeSeconds() + 45.0;
		}

		if (Who && Who->Favor && Favor > 0)
		{
			Who->Favor->AwardFavor(Favor, EDCCFavorEvent::DirectorCall, FText::FromString(TEXT("The audience liked that.")));
		}
		if (FMath::FRand() < Talk)
		{
			if (const TCHAR* Line = DCCAudienceLines::Pick(DCCAudienceLines::ForMoment(Kind)))
			{
				State->AddChatMessage(EDCCChatChannel::Chatter, DCCAudienceLines::Handle(State->Hype), nullptr, FString(),
					FText::FromString(DCCAudienceLines::Fill(Line, NameOf(Who), FString())), false);
			}
		}

		GiveFame(Who, Kind, State->Hype);
	}

	void Emoted(ADCCCharacterBase* Who)
	{
		UWorld* World = Who ? Who->GetWorld() : nullptr;
		if (!World || !Who->HasAuthority() || !Who->IsPlayerControlled())
		{
			return;
		}
		// Near a boss (or in its fight) an emote is a taunt: it always counts, and it clears the minute's wait.
		bool bBoss = false;
		for (TActorIterator<ADCCArcadeArena> It(World); It; ++It)
		{
			FString Ahead;
			FDCCBossPanel Panel;
			bBoss = It->BossNearness(Who, Ahead) > 0.5f
				|| (It->BossBarIsEnemy() && It->GetBossPanel(Who, Panel) && Panel.bActive && Panel.Result == 0);
			break;
		}
		static TMap<TWeakObjectPtr<ADCCCharacterBase>, double> NextAt, NextTauntAt;
		const double Now = World->GetTimeSeconds();
		double& Next = NextAt.FindOrAdd(Who);
		if (bBoss)
		{
			double& NextTaunt = NextTauntAt.FindOrAdd(Who);
			if (Now < NextTaunt)
			{
				return; // a short gap still, so mashing the wheel is not a Fame tap
			}
			NextTaunt = Now + 5.0;
			Next = 0.0; // the minute's wait is cleared
			Moment(Who, Who, EMoment::BossEmote);
			return;
		}
		if (Now < Next)
		{
			return;
		}
		Next = Now + 60.0;
		Moment(Who, Who, EMoment::Emote);
	}

	int32 FameToNext(int32 Level)
	{
		return 100 + 60 * FMath::Max(0, Level);
	}

	uint8 FameReward(int32 Level)
	{
		// Bronze, Bronze, Silver, Silver, Gold, Silver, Gold, Platinum, Gold, Legendary; then a Celestial every tenth
		// level, a Legendary every fifth, and Platinum or Gold between.
		using T = EDCCLootBoxTier;
		static const T Early[] = { T::Bronze, T::Bronze, T::Silver, T::Silver, T::Gold, T::Silver, T::Gold, T::Platinum, T::Gold, T::Legendary };
		if (Level >= 1 && Level <= 10)
		{
			return uint8(Early[Level - 1]);
		}
		if (Level % 10 == 0) { return uint8(T::Celestial); }
		if (Level % 5 == 0) { return uint8(T::Legendary); }
		return uint8(Level % 2 == 0 ? T::Platinum : T::Gold);
	}

	void Tick(ADCCGameState* State, float DeltaSeconds)
	{
		if (!State || !State->HasAuthority() || !State->GetWorld())
		{
			return;
		}
		int32 Crawlers = 0;
		for (TActorIterator<ADCCCharacterBase> It(State->GetWorld()); It; ++It)
		{
			Crawlers += It->IsPlayerControlled() ? 1 : 0;
		}
		if (Crawlers == 0)
		{
			return;
		}
		// Hype cools. Viewers drift toward what the hype deserves: a quiet room still has its regulars.
		if (State->GetWorld()->GetTimeSeconds() >= State->HypeHoldUntil)
		{
			State->Hype = FMath::Max(0.0f, State->Hype - 0.025f * DeltaSeconds);
		}
		// Boythrobs in the room multiply the audience (2026-12-07): x1.33 for one, x3 for six.
		const float Target = 900.0f * Crawlers * (1.0f + 5.0f * State->Hype) * DCCCosmetics::BoythrobViewerMultiplier(State->GetWorld());
		const float Drift = (Target - State->LiveViewers) * FMath::Min(1.0f, 0.08f * DeltaSeconds);
		State->LiveViewers = FMath::Max(37, State->LiveViewers + FMath::RoundToInt(Drift + FMath::FRandRange(-6.0f, 6.0f) * Crawlers));

		// The show's background (2026-12-07): a boombox playing near a crawler, and sprays on the walls, keep a little Fame
		// coming in (GiveFame's 150-a-minute cap still holds).
		static double NextMusicFame = 0.0, NextSprayFame = 0.0;
		const double Clock = State->GetWorld()->GetTimeSeconds();
		const bool bMusicTurn = Clock >= NextMusicFame || NextMusicFame - Clock > 60.0;
		const bool bSprayTurn = Clock >= NextSprayFame || NextSprayFame - Clock > 60.0;
		if (bMusicTurn || bSprayTurn)
		{
			bool bSprays = false;
			if (bSprayTurn)
			{
				NextSprayFame = Clock + 15.0;
				TActorIterator<ADCCSprayTag> Spray(State->GetWorld());
				bSprays = (bool)Spray;
			}
			TArray<FVector> Music;
			if (bMusicTurn)
			{
				NextMusicFame = Clock + 10.0;
				for (TActorIterator<ADCCBoombox> Box(State->GetWorld()); Box; ++Box)
				{
					if (!Box->SongKey.IsEmpty())
					{
						Music.Add(Box->GetActorLocation());
					}
				}
			}
			for (TActorIterator<ADCCCharacterBase> It(State->GetWorld()); It; ++It)
			{
				ADCCCharacterBase* Crawler = *It;
				if (!Crawler->IsPlayerControlled() || !Crawler->IsAlive())
				{
					continue;
				}
				if (bSprays)
				{
					GiveFame(Crawler, EMoment::Spray, State->Hype);
				}
				const FVector At = Crawler->GetActorLocation();
				if (Music.ContainsByPredicate([&At](const FVector& Box) { return FVector::DistSquared(Box, At) < FMath::Square(1600.0f); }))
				{
					GiveFame(Crawler, EMoment::Music, State->Hype);
				}
			}
		}

		// The chat never quite stops, and what it says follows the room (2026-12-04, Zoe: "when fighting the boss or getting
		// close, the chat should start going crazy"). Quiet: a line every few seconds. Near a boss: faster and nervous. In the
		// fight: a flood, faster as the boss's bar empties, with the whole room copying one line at the big moments.
		using DCCAudienceLines::EMood;
		const FRoom Room = ReadRoom(State);
		const double Now = State->GetWorld()->GetTimeSeconds();

		// The room heats up on its own near a boss, so the counter and the hype bar climb with the chat.
		float Floor = 0.0f;
		switch (Room.Mood)
		{
		case EMood::Approach: Floor = 0.25f + 0.45f * Room.Near; break;
		case EMood::BossFight: Floor = 0.7f; break;
		case EMood::BossCast: Floor = 0.85f; break;
		case EMood::BossLow: Floor = 1.0f; break;
		case EMood::BossWon: Floor = 1.0f; break;
		default: break;
		}
		State->Hype = FMath::Max(State->Hype, Floor);

		float Gap = 0.0f;
		int32 Burst = 1;
		switch (Room.Mood)
		{
		case EMood::Approach:  Gap = FMath::Lerp(4.5f, 1.2f, Room.Near); break;
		case EMood::BossFight: Gap = FMath::Lerp(0.9f, 0.45f, 1.0f - Room.BossHealth); Burst = FMath::RandRange(1, 2); break;
		case EMood::BossCast:  Gap = 0.35f; Burst = FMath::RandRange(1, 2); break;
		case EMood::BossLow:   Gap = 0.22f; Burst = FMath::RandRange(2, 3); break;
		case EMood::BossWon:   Gap = Now - Room.WonAt < 15.0 ? 0.2f : 1.4f; Burst = Now - Room.WonAt < 15.0 ? FMath::RandRange(2, 3) : 1; break;
		case EMood::BossLost:  Gap = 0.9f; break;
		case EMood::Clutch:    Gap = 1.6f; break;
		case EMood::Cute:      Gap = 3.0f; break;
		default:               Gap = FMath::Lerp(9.0f, 2.5f, State->Hype); break;
		}

		// Changing mood speaks at once rather than waiting out a slow quiet-room timer.
		static EMood LastMood = EMood::Idle;
		if (Room.Mood != LastMood)
		{
			State->NextAudienceChat = FMath::Min(State->NextAudienceChat, 0.15f);
			LastMood = Room.Mood;
		}
		State->NextAudienceChat -= DeltaSeconds;
		if (State->NextAudienceChat > 0.0f)
		{
			return;
		}
		State->NextAudienceChat = Gap * FMath::FRandRange(0.7f, 1.3f);

		// A wave: for a few seconds a big share of the room types the same thing.
		static const TCHAR* WaveLine = nullptr;
		static double WaveUntil = 0.0;
		const TArray<const TCHAR*>& WavePool = DCCAudienceLines::Waves(Room.Mood);
		if (Now > WaveUntil)
		{
			WaveLine = nullptr;
			if (!WavePool.IsEmpty() && FMath::FRand() < (Room.Mood == EMood::BossFight ? 0.03f : 0.12f))
			{
				WaveLine = WavePool[FMath::RandRange(0, WavePool.Num() - 1)];
				WaveUntil = Now + FMath::FRandRange(3.0f, 6.0f);
			}
		}

		for (int32 i = 0; i < Burst; ++i)
		{
			const TCHAR* Line = nullptr;
			if (WaveLine && FMath::FRand() < 0.55f)
			{
				Line = WaveLine;
			}
			else if (Room.Mood == EMood::Idle)
			{
				// Quiet: the Chatter table's regulars and their running gags, with this game's own chatter mixed in.
				const TArray<const TCHAR*>& Game = DCCAudienceLines::ForGame(Room.GameId);
				const float Roll = FMath::FRand();
				if (Roll < 0.45f)
				{
					State->RollChatterBatch(1);
					continue;
				}
				Line = DCCAudienceLines::Pick(Roll < 0.75f && !Game.IsEmpty() ? Game : DCCAudienceLines::ForMood(EMood::Idle));
			}
			else
			{
				// Mostly the mood; a crawler hanging on by a thread gets shouted at even mid-fight; now and then a game line.
				const float Roll = FMath::FRand();
				if (Room.Clutch && Room.Mood != EMood::Clutch && Roll < 0.18f)
				{
					Line = DCCAudienceLines::Pick(DCCAudienceLines::ForMood(EMood::Clutch));
				}
				else if (Roll > 0.92f && Room.Mood == EMood::Approach)
				{
					Line = DCCAudienceLines::Pick(DCCAudienceLines::ForGame(Room.GameId));
				}
				if (!Line)
				{
					Line = DCCAudienceLines::Pick(DCCAudienceLines::ForMood(Room.Mood));
				}
			}
			if (!Line)
			{
				continue;
			}
			const FString Name = Room.Mood == EMood::Clutch || (Room.Clutch && FMath::FRand() < 0.5f) ? Room.ClutchName
				: (Room.Names.IsEmpty() ? FString(TEXT("crawler")) : Room.Names[FMath::RandRange(0, Room.Names.Num() - 1)]);
			State->AddChatMessage(EDCCChatChannel::Chatter, DCCAudienceLines::Handle(State->Hype), nullptr, FString(),
				FText::FromString(DCCAudienceLines::Fill(Line, Name, Room.Boss)), false);
		}
	}
}

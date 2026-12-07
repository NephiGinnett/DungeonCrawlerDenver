#include "Characters/DCCChallengeComponent.h"

#include "Arcade/DCCAudience.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCSynthAudio.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Items/DCCPlayerTradeComponent.h"
#include "Net/UnrealNetwork.h"
#include "Session/DCCIntegrity.h"
#include "Stats/DCCStatsComponent.h"
#include "TimerManager.h"

namespace
{
	FString ChalName(const ADCCCharacterBase* Who)
	{
		if (!Who)
		{
			return TEXT("Someone");
		}
		FString Name = Who->DisplayName.IsEmpty() ? Who->GetActorNameOrLabel() : Who->DisplayName.ToString();
		int32 Cut = INDEX_NONE;
		if (Name.FindChar(TEXT('\n'), Cut) && Cut > 0)
		{
			Name = Name.Left(Cut);
		}
		return Name;
	}

	/** A slap, made in code: a sharp crack of noise over a short low thump. */
	const TArray<int16>& SlapPcm()
	{
		static TArray<int16> Pcm;
		if (Pcm.Num() == 0)
		{
			constexpr int32 Rate = 22050;
			const int32 N = Rate * 18 / 100;
			Pcm.SetNumUninitialized(N);
			FRandomStream Rng(2026);
			float Low = 0.0f;
			for (int32 i = 0; i < N; ++i)
			{
				const float T = float(i) / Rate;
				const float Noise = Rng.FRandRange(-1.0f, 1.0f);
				Low += (Noise - Low) * 0.08f; // a softer copy for body
				const float Crack = Noise * FMath::Exp(-T * 70.0f);
				const float Thump = FMath::Sin(2.0f * PI * 140.0f * T) * FMath::Exp(-T * 28.0f) * 0.6f + Low * FMath::Exp(-T * 30.0f) * 1.5f;
				Pcm[i] = int16(FMath::Clamp((Crack * 0.85f + Thump * 0.5f) * 30000.0f, -32000.0f, 32000.0f));
			}
		}
		return Pcm;
	}
}

const TCHAR* DCCChallenge::DirName(int32 Dir)
{
	switch (Dir)
	{
	case Up: return TEXT("UP");
	case Left: return TEXT("LEFT");
	case Right: return TEXT("RIGHT");
	case Down: return TEXT("DOWN");
	default: return TEXT("?");
	}
}

const TCHAR* DCCChallenge::KindName(int32 InKind)
{
	return InKind == Duel ? TEXT("a duel") : InKind == LookAway ? TEXT("Look Away") : TEXT("a game");
}

UDCCChallengeComponent::UDCCChallengeComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickInterval = 0.1f;
}

void UDCCChallengeComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UDCCChallengeComponent, Opponent);
	DOREPLIFETIME(UDCCChallengeComponent, Kind);
	DOREPLIFETIME(UDCCChallengeComponent, Phase);
	DOREPLIFETIME(UDCCChallengeComponent, PhaseEndsAt);
	DOREPLIFETIME(UDCCChallengeComponent, Round);
	DOREPLIFETIME(UDCCChallengeComponent, bLeader);
	DOREPLIFETIME(UDCCChallengeComponent, ShownMine);
	DOREPLIFETIME(UDCCChallengeComponent, ShownTheirs);
	DOREPLIFETIME(UDCCChallengeComponent, Banner);
	DOREPLIFETIME(UDCCChallengeComponent, Result);
	DOREPLIFETIME(UDCCChallengeComponent, InviteFrom);
	DOREPLIFETIME(UDCCChallengeComponent, InviteKind);
	DOREPLIFETIME(UDCCChallengeComponent, InviteExpiresAt);
}

UDCCChallengeComponent* UDCCChallengeComponent::Of(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UDCCChallengeComponent>() : nullptr;
}

bool UDCCChallengeComponent::Dueling(const ADCCCharacterBase* A, const ADCCCharacterBase* B)
{
	if (!A || !B || A == B)
	{
		return false;
	}
	const UDCCChallengeComponent* C = Of(A);
	return C && C->Kind == DCCChallenge::Duel && C->Phase == DCCChallenge::Fight && C->Opponent.Get() == B;
}

ADCCCharacterBase* UDCCChallengeComponent::Crawler() const
{
	return Cast<ADCCCharacterBase>(GetOwner());
}

ADCCCharacterBase* UDCCChallengeComponent::GetOpponent() const
{
	return IsValid(Opponent) ? Opponent.Get() : nullptr;
}

UDCCChallengeComponent* UDCCChallengeComponent::Theirs() const
{
	return Of(GetOpponent());
}

double UDCCChallengeComponent::Now() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	return GS ? GS->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
}

void UDCCChallengeComponent::Tell(const FString& Message) const
{
	if (const ADCCCharacterBase* Me = Crawler())
	{
		if (Me->Wallet)
		{
			Me->Wallet->Tell(Message);
		}
	}
}

void UDCCChallengeComponent::UpdateTicking()
{
	if (GetOwnerRole() == ROLE_Authority)
	{
		SetComponentTickEnabled(IsBusy() || IsValid(InviteFrom) || bDuelRulesOn);
	}
}

// ---- Buttons --------------------------------------------------------------------------------------------------------

void UDCCChallengeComponent::RequestInvite(ADCCCharacterBase* Target, uint8 InKind) { Server_Invite(Target, InKind); }
void UDCCChallengeComponent::RespondToInvite(bool bYes) { Server_Respond(bYes); }
void UDCCChallengeComponent::RequestPick(uint8 Dir)
{
	LocalPick = int8(Dir);
	LocalPickRound = Round;
	Server_Pick(Dir);
}
void UDCCChallengeComponent::RequestForfeit() { Server_Forfeit(); }

void UDCCChallengeComponent::Server_Invite_Implementation(ADCCCharacterBase* Target, uint8 InKind) { DoInvite(Target, InKind); }
void UDCCChallengeComponent::Server_Respond_Implementation(bool bYes) { DoRespond(bYes); }

void UDCCChallengeComponent::Server_Pick_Implementation(uint8 Dir)
{
	// Only while choosing, once per round, and only a real direction.
	if (Kind != DCCChallenge::LookAway || Phase != DCCChallenge::Choose || Dir > DCCChallenge::Down || PendingPick >= 0)
	{
		return;
	}
	PendingPick = int8(Dir);
	UDCCChallengeComponent* Other = Theirs();
	// Both in: reveal straight away rather than waiting out the clock.
	if (Other && Other->PendingPick >= 0)
	{
		(bDriver ? this : Other)->RevealRound();
	}
}

void UDCCChallengeComponent::Server_Forfeit_Implementation()
{
	if (IsValid(InviteFrom) && !IsBusy())
	{
		DoRespond(false);
		return;
	}
	if (!IsBusy() || Phase == DCCChallenge::Over)
	{
		return;
	}
	ADCCCharacterBase* Other = GetOpponent();
	UDCCChallengeComponent* Driver = bDriver ? this : Theirs();
	if (Driver)
	{
		Driver->EndMatch(Other, FString::Printf(TEXT("%s gave up."), *ChalName(Crawler())));
	}
	else
	{
		Cancel(TEXT("It's over."));
	}
}

// ---- Server ---------------------------------------------------------------------------------------------------------

FString UDCCChallengeComponent::WhyNot(const ADCCCharacterBase* Other, float Range) const
{
	const ADCCCharacterBase* Me = Crawler();
	if (!IsValid(Me) || !IsValid(Other) || Other == Me)
	{
		return TEXT("They're gone.");
	}
	if (!Me->IsAlive() || Me->IsDowned())
	{
		return TEXT("Get up first.");
	}
	if (!Other->IsAlive() || Other->IsDowned())
	{
		return FString::Printf(TEXT("%s is down."), *ChalName(Other));
	}
	if (!Me->IsPlayerControlled() || !Other->IsPlayerControlled() || !Me->GetController() || !Other->GetController())
	{
		return FString::Printf(TEXT("%s left."), *ChalName(Other));
	}
	if (FVector::Dist(Me->GetActorLocation(), Other->GetActorLocation()) > Range)
	{
		return FString::Printf(TEXT("%s is too far away."), *ChalName(Other));
	}
	return FString();
}

void UDCCChallengeComponent::DoInvite(ADCCCharacterBase* Target, uint8 InKind)
{
	ADCCCharacterBase* Me = Crawler();
	UDCCChallengeComponent* Other = Of(Target);
	if (!Me || !Other || (InKind != DCCChallenge::Duel && InKind != DCCChallenge::LookAway)
		|| !DCCIntegrity::Allow(Me, TEXT("challenge-invite"), 0.5f, 3.0f))
	{
		return;
	}
	if (IsBusy())
	{
		Tell(TEXT("Finish the game you're in first."));
		return;
	}
	const FString Why = WhyNot(Target, Me->InteractionRange * 1.15f);
	if (!Why.IsEmpty())
	{
		Tell(Why);
		return;
	}
	if (Me->bSaveHeld || Target->bSaveHeld)
	{
		Tell(TEXT("Not in the middle of a match."));
		return;
	}
	// They already asked us to the same thing: asking back says yes.
	if (InviteFrom == Target && InviteKind == InKind)
	{
		DoRespond(true);
		return;
	}
	if (Other->IsBusy())
	{
		Tell(FString::Printf(TEXT("%s is busy playing."), *ChalName(Target)));
		return;
	}
	Other->InviteFrom = Me;
	Other->InviteKind = InKind;
	Other->InviteExpiresAt = Now() + InviteSeconds;
	Other->UpdateTicking();
	Other->Tell(FString::Printf(TEXT("%s challenges you to %s."), *ChalName(Me), DCCChallenge::KindName(InKind)));
	Tell(FString::Printf(TEXT("Challenged %s to %s."), *ChalName(Target), DCCChallenge::KindName(InKind)));
	UE_LOG(LogTemp, Log, TEXT("[DCC Challenge] %s invited %s to %s"), *ChalName(Me), *ChalName(Target), DCCChallenge::KindName(InKind));
}

void UDCCChallengeComponent::DoRespond(bool bYes)
{
	ADCCCharacterBase* Me = Crawler();
	ADCCCharacterBase* From = IsValid(InviteFrom) ? InviteFrom.Get() : nullptr;
	const uint8 AskedKind = InviteKind;
	InviteFrom = nullptr;
	InviteKind = 0;
	InviteExpiresAt = 0.0;
	UpdateTicking();
	UDCCChallengeComponent* Other = Of(From);
	if (!Me || !From || !Other)
	{
		return;
	}
	if (!bYes)
	{
		Other->Tell(FString::Printf(TEXT("%s doesn't want to play."), *ChalName(Me)));
		return;
	}
	const FString Why = WhyNot(From, Me->InteractionRange * 1.75f);
	if (!Why.IsEmpty() || IsBusy() || Other->IsBusy())
	{
		Tell(!Why.IsEmpty() ? Why : FString::Printf(TEXT("%s is busy."), *ChalName(From)));
		return;
	}
	Other->Start(Me, AskedKind);
}

// Runs on the challenger's component: it drives the match.
void UDCCChallengeComponent::Start(ADCCCharacterBase* Challenged, uint8 InKind)
{
	ADCCCharacterBase* Me = Crawler();
	UDCCChallengeComponent* Other = Of(Challenged);
	if (!Me || !Other)
	{
		return;
	}
	// Neither of them trades while playing.
	for (ADCCCharacterBase* Who : { Me, Challenged })
	{
		if (UDCCPlayerTradeComponent* Trade = UDCCPlayerTradeComponent::Of(Who))
		{
			if (Trade->IsTrading())
			{
				Trade->RequestCancel();
			}
		}
	}
	ClearLocal();
	Other->ClearLocal();
	bDriver = true;
	Opponent = Challenged;
	Other->Opponent = Me;
	Kind = Other->Kind = InKind;
	InviteFrom = nullptr;
	Other->InviteFrom = nullptr;
	if (InKind == DCCChallenge::Duel)
	{
		SetPhase(DCCChallenge::Countdown, CountdownSeconds);
	}
	else
	{
		Round = Other->Round = 1;
		bLeader = FMath::RandBool();
		Other->bLeader = !bLeader;
		SetPhase(DCCChallenge::Choose, ChooseSeconds);
	}
	UpdateTicking();
	Other->UpdateTicking();
	UE_LOG(LogTemp, Log, TEXT("[DCC Challenge] start %s: %s vs %s"), DCCChallenge::KindName(InKind), *ChalName(Me), *ChalName(Challenged));
}

void UDCCChallengeComponent::SetPhase(uint8 NewPhase, float Seconds)
{
	UDCCChallengeComponent* Other = Theirs();
	Phase = NewPhase;
	PhaseEndsAt = Now() + Seconds;
	PendingPick = -1;
	if (Other)
	{
		Other->Phase = Phase;
		Other->PhaseEndsAt = PhaseEndsAt;
		Other->PendingPick = -1;
	}
	if (Kind == DCCChallenge::Duel)
	{
		SetDuelRules(NewPhase == DCCChallenge::Fight);
	}
}

// Both duellers: no-damage zones do not protect them from each other, and neither drops below 1 HP. The start health is
// taken when the rules go on and given back when they come off.
void UDCCChallengeComponent::SetDuelRules(bool bOn)
{
	UDCCChallengeComponent* Other = Theirs();
	for (UDCCChallengeComponent* Side : { this, Other })
	{
		if (!Side)
		{
			continue;
		}
		ADCCCharacterBase* Who = Side->Crawler();
		UDCCStatsComponent* Stats = Who ? Who->Stats : nullptr;
		if (!Stats || Side->bDuelRulesOn == bOn)
		{
			continue;
		}
		Side->bDuelRulesOn = bOn;
		if (bOn)
		{
			Side->StartHitPoints = Stats->CurrentHitPoints;
			Stats->HitPointFloor = 1;
			Stats->bIgnoreNoDamageZones = true;
		}
		else
		{
			Stats->HitPointFloor = 0;
			Stats->bIgnoreNoDamageZones = false;
			if (Stats->IsAlive() && Side->StartHitPoints > Stats->CurrentHitPoints)
			{
				Stats->RaiseFromDown(Side->StartHitPoints);
			}
		}
		Side->UpdateTicking();
	}
}

void UDCCChallengeComponent::RevealRound()
{
	UDCCChallengeComponent* Other = Theirs();
	if (!Other || Kind != DCCChallenge::LookAway || Phase != DCCChallenge::Choose)
	{
		return;
	}
	// Whoever did not pick in time gets a random direction (dithering is not a strategy).
	if (PendingPick < 0)
	{
		PendingPick = int8(FMath::RandRange(0, 3));
	}
	if (Other->PendingPick < 0)
	{
		Other->PendingPick = int8(FMath::RandRange(0, 3));
	}
	ShownMine = PendingPick;
	ShownTheirs = Other->PendingPick;
	Other->ShownMine = Other->PendingPick;
	Other->ShownTheirs = PendingPick;
	UE_LOG(LogTemp, Log, TEXT("[DCC Challenge] look away round %d: %s %s %s, %s %s %s"), Round,
		*ChalName(Crawler()), bLeader ? TEXT("points") : TEXT("looks"), DCCChallenge::DirName(ShownMine),
		*ChalName(GetOpponent()), Other->bLeader ? TEXT("points") : TEXT("looks"), DCCChallenge::DirName(Other->ShownMine));
	SetPhase(DCCChallenge::Reveal, RevealSeconds);
}

void UDCCChallengeComponent::Drive()
{
	UDCCChallengeComponent* Other = Theirs();
	ADCCCharacterBase* Me = Crawler();
	ADCCCharacterBase* Them = GetOpponent();
	if (!Other || !Me || !Them || Other->Opponent.Get() != Me)
	{
		Cancel(TEXT("They're gone."));
		return;
	}
	const double T = Now();

	if (Phase == DCCChallenge::Over)
	{
		if (T >= PhaseEndsAt)
		{
			Other->ClearLocal();
			ClearLocal();
		}
		return;
	}

	// Walking off ends it (a duel has the room to move; Look Away is face to face).
	const float Range = Kind == DCCChallenge::Duel ? 4000.0f : 900.0f;
	FString Why = WhyNot(Them, Range);
	if (Why.IsEmpty())
	{
		Why = Other->WhyNot(Me, Range);
	}
	if (!Why.IsEmpty())
	{
		// Downed by something else in a duel is a loss, not a cancel.
		Cancel(Why);
		return;
	}

	if (Kind == DCCChallenge::Duel)
	{
		if (Phase == DCCChallenge::Countdown && T >= PhaseEndsAt)
		{
			SetPhase(DCCChallenge::Fight, DuelSeconds);
			Tell(TEXT("FIGHT!"));
			Other->Tell(TEXT("FIGHT!"));
		}
		else if (Phase == DCCChallenge::Fight)
		{
			const UDCCStatsComponent* A = Me->Stats;
			const UDCCStatsComponent* B = Them->Stats;
			const bool bAOut = A && A->CurrentHitPoints <= 1;
			const bool bBOut = B && B->CurrentHitPoints <= 1;
			if (bAOut || bBOut)
			{
				ADCCCharacterBase* Winner = bAOut && !bBOut ? Them : (bBOut && !bAOut ? Me : nullptr);
				EndMatch(Winner, Winner ? FString::Printf(TEXT("%s wins the duel."), *ChalName(Winner)) : FString(TEXT("A double knockout. Nobody wins.")));
			}
			else if (T >= PhaseEndsAt)
			{
				const float FA = A && A->MaxHitPoints > 0 ? float(A->CurrentHitPoints) / A->MaxHitPoints : 0.0f;
				const float FB = B && B->MaxHitPoints > 0 ? float(B->CurrentHitPoints) / B->MaxHitPoints : 0.0f;
				ADCCCharacterBase* Winner = FMath::IsNearlyEqual(FA, FB, 0.01f) ? nullptr : (FA > FB ? Me : Them);
				EndMatch(Winner, Winner ? FString::Printf(TEXT("Time. %s is still standing taller."), *ChalName(Winner)) : FString(TEXT("Time. A draw.")));
			}
		}
		return;
	}

	// Look Away.
	if (Phase == DCCChallenge::Choose && T >= PhaseEndsAt)
	{
		RevealRound();
	}
	else if (Phase == DCCChallenge::Reveal && T >= PhaseEndsAt)
	{
		UDCCChallengeComponent* LeaderSide = bLeader ? this : Other;
		UDCCChallengeComponent* FollowerSide = bLeader ? Other : this;
		if (LeaderSide->ShownMine >= 0 && LeaderSide->ShownMine == FollowerSide->ShownMine)
		{
			ADCCCharacterBase* Leader = LeaderSide->Crawler();
			FollowerSide->Multicast_Slapped(Leader);
			EndMatch(Leader, FString::Printf(TEXT("%s called it. SLAP."), *ChalName(Leader)));
		}
		else if (Round >= MaxRounds)
		{
			EndMatch(nullptr, TEXT("Nobody blinked. A draw."));
		}
		else
		{
			Round = Other->Round = Round + 1;
			bLeader = !bLeader;
			Other->bLeader = !Other->bLeader;
			SetPhase(DCCChallenge::Choose, ChooseSeconds);
		}
	}
}

void UDCCChallengeComponent::EndMatch(ADCCCharacterBase* Winner, const FString& Line)
{
	UDCCChallengeComponent* Other = Theirs();
	ADCCCharacterBase* Me = Crawler();
	SetDuelRules(false);
	SetPhase(DCCChallenge::Over, OverSeconds);
	for (UDCCChallengeComponent* Side : { this, Other })
	{
		if (Side)
		{
			Side->Banner = Line;
			Side->Result = !Winner ? 0 : (Side->Crawler() == Winner ? 1 : -1);
			Side->Tell(Line);
		}
	}
	if (Winner)
	{
		DCCAudience::Moment(Me, Winner, DCCAudience::EMoment::Trick);
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Challenge] over: %s"), *Line);
}

void UDCCChallengeComponent::Cancel(const FString& Why)
{
	UDCCChallengeComponent* Other = Theirs();
	const bool bWas = IsBusy();
	SetDuelRules(false);
	ClearLocal();
	if (bWas)
	{
		Tell(FString::Printf(TEXT("Game off. %s"), *Why));
		UE_LOG(LogTemp, Log, TEXT("[DCC Challenge] cancelled: %s"), *Why);
	}
	if (Other && Other->Opponent.Get() == GetOwner())
	{
		Other->ClearLocal();
		Other->Tell(FString::Printf(TEXT("Game off. %s"), *Why));
	}
}

void UDCCChallengeComponent::ClearLocal()
{
	if (bDuelRulesOn)
	{
		SetDuelRules(false);
	}
	Opponent = nullptr;
	Kind = DCCChallenge::None;
	Phase = DCCChallenge::Idle;
	PhaseEndsAt = 0.0;
	Round = 0;
	bLeader = false;
	ShownMine = ShownTheirs = -1;
	Banner.Reset();
	Result = 0;
	bDriver = false;
	PendingPick = -1;
	UpdateTicking();
}

void UDCCChallengeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (GetOwnerRole() != ROLE_Authority)
	{
		return;
	}
	if (InviteFrom || InviteExpiresAt > 0.0)
	{
		const ADCCCharacterBase* Me = Crawler();
		if (!IsValid(InviteFrom) || Now() > InviteExpiresAt || !Me || !WhyNot(InviteFrom, Me->InteractionRange * 1.75f).IsEmpty())
		{
			InviteFrom = nullptr;
			InviteKind = 0;
			InviteExpiresAt = 0.0;
			UpdateTicking();
		}
	}
	if (bDriver && IsBusy())
	{
		Drive();
	}
	else if (IsBusy() && !IsValid(Opponent))
	{
		// The driver vanished without telling us (should not happen: its EndPlay cancels).
		ClearLocal();
	}
}

void UDCCChallengeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetOwnerRole() == ROLE_Authority && IsBusy())
	{
		Cancel(FString::Printf(TEXT("%s left."), *ChalName(Crawler())));
	}
	Super::EndPlay(EndPlayReason);
}

void UDCCChallengeComponent::Multicast_Slapped_Implementation(ADCCCharacterBase* Slapper)
{
	ADCCCharacterBase* Me = Crawler();
	if (!Me || !GetWorld() || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (IsValid(Slapper))
	{
		Slapper->SetActorRotation((Me->GetActorLocation() - Slapper->GetActorLocation()).GetSafeNormal2D().Rotation());
		Slapper->PlayOneShotAnimation(Slapper->AttackAnimation);
	}
	const FVector At = Me->GetActorLocation() + FVector(0, 0, 60);
	DCCSynth::PlayPcm(GetWorld(), SlapPcm(), 22050, Me->IsLocallyControlled() ? nullptr : &At, 0.9f, FMath::FRandRange(0.95f, 1.1f),
		Me->IsLocallyControlled() ? nullptr : DCCSynth::Falloff(400.0f, 3000.0f));
	if (Me->IsLocallyControlled())
	{
		Me->ShakeView(6.0f, 0.35f);
	}
}

// ---- Dev: drive the buttons from a test run ---------------------------------------------------------------------------
// DCC.Challenge <duel|look|yes|no|pick N|gather|swing|forfeit|state> [delay], as the local player, through the same calls the buttons make.
// duel/look challenge the nearest other player. "pick random" picks a random direction.
static FAutoConsoleCommandWithWorldAndArgs GDevChallengeCmd(TEXT("DCC.Challenge"),
	TEXT("DCC.Challenge <duel|look|yes|no|pick N|gather|swing|forfeit|state> [delay]: (dev) the challenge buttons."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1 || !World)
		{
			return;
		}
		const FString Step = Args[0].ToLower();
		const bool bHasArg = Step == TEXT("pick");
		const FString Arg = bHasArg && Args.Num() > 1 ? Args[1] : FString();
		const int32 DelayAt = bHasArg ? 2 : 1;
		const float Delay = Args.Num() > DelayAt ? FCString::Atof(*Args[DelayAt]) : 0.0f;
		auto Run = [Step, Arg](UWorld* W)
		{
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			ADCCCharacterBase* Me = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			UDCCChallengeComponent* Mine = UDCCChallengeComponent::Of(Me);
			if (!Mine)
			{
				return;
			}
			if (Step == TEXT("duel") || Step == TEXT("look"))
			{
				ADCCCharacterBase* Best = nullptr;
				float BestD = TNumericLimits<float>::Max();
				for (TActorIterator<ADCCCharacterBase> It(W); It; ++It)
				{
					if (*It != Me && It->IsPlayerControlled())
					{
						const float D = FVector::DistSquared(It->GetActorLocation(), Me->GetActorLocation());
						if (D < BestD) { BestD = D; Best = *It; }
					}
				}
				if (Best)
				{
					Mine->RequestInvite(Best, Step == TEXT("duel") ? DCCChallenge::Duel : DCCChallenge::LookAway);
				}
			}
			else if (Step == TEXT("yes") || Step == TEXT("no"))
			{
				Mine->RespondToInvite(Step == TEXT("yes"));
			}
			else if (Step == TEXT("pick"))
			{
				Mine->RequestPick(uint8(Arg == TEXT("random") ? FMath::RandRange(0, 3) : FMath::Clamp(FCString::Atoi(*Arg), 0, 3)));
			}
			else if (Step == TEXT("gather"))
			{
				// Host: stand every other player 1.5 m in front of this one, facing them.
				int32 N = 0;
				for (TActorIterator<ADCCCharacterBase> It(W); It; ++It)
				{
					if (*It != Me && It->IsPlayerControlled() && Me->HasAuthority())
					{
						const FVector At = Me->GetActorLocation() + Me->GetActorForwardVector() * 150.0f + Me->GetActorRightVector() * (N++ * 120.0f);
						It->TeleportTo(At, (Me->GetActorLocation() - At).GetSafeNormal2D().Rotation(), false, true);
					}
				}
			}
			else if (Step == TEXT("swing"))
			{
				Me->AttemptAttackNearest();
			}
			else if (Step == TEXT("forfeit"))
			{
				Mine->RequestForfeit();
			}
			UE_LOG(LogTemp, Log, TEXT("[DCC Challenge] state %s: kind %d phase %d round %d leader %d mine %d theirs %d result %d hp %d banner '%s'"),
				*Me->GetName(), Mine->Kind, Mine->Phase, Mine->Round, Mine->bLeader ? 1 : 0, Mine->ShownMine, Mine->ShownTheirs, Mine->Result,
				Me->Stats ? Me->Stats->CurrentHitPoints : -1, *Mine->Banner);
		};
		if (Delay <= 0.0f)
		{
			Run(World);
			return;
		}
		TWeakObjectPtr<UWorld> Weak(World);
		FTimerHandle Handle;
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([Weak, Run]() { Run(Weak.Get()); }), Delay, false);
	}));

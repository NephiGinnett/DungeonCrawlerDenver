// Player-vs-player challenges (2026-12-05, Zoe: "give players the ability to play games against each other").
//
// E on another player -> "Challenge to a duel" or "Play Look Away". They get a popup (ACCEPT / NO THANKS, 30 s). Then:
//
//  * DUEL: a 3-second countdown, then the two of them (and only them) can hurt each other, anywhere, the Safe Room included.
//    Neither can drop below 1 HP; the first one knocked to 1 HP loses. Two minutes at most (then the healthier one wins).
//    Both get back the health they started with. Nothing is lost, nothing is paid out: it is for bragging rights and the crowd.
//
//  * LOOK AWAY: the two face off. Each round both have 3 seconds to pick a direction (up, down, left, right). The LEADER
//    points; the FOLLOWER looks. If the follower looks where the leader pointed, the leader called it: SLAP, and the leader
//    wins. Otherwise they swap roles and go again. Picks stay on the server until both are in, so nobody can read the
//    other's choice off the wire.
//
// Server-authoritative, modelled on UDCCPlayerTradeComponent (Docs/multiplayer-pitfalls.md): clients only ask; the inviter's
// component drives the match and writes both sides; either side leaving, dying or walking off ends it for both; the
// timeline is in server time (GetServerWorldTimeSeconds), never a local clock.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DCCChallengeComponent.generated.h"

class ADCCCharacterBase;

namespace DCCChallenge
{
	enum EKind : uint8 { None = 0, Duel = 1, LookAway = 2 };
	enum EPhase : uint8 { Idle = 0, Countdown = 1, Fight = 2, Choose = 3, Reveal = 4, Over = 5 };
	/** Look Away directions. */
	enum EDir : uint8 { Up = 0, Left = 1, Right = 2, Down = 3 };
	const TCHAR* DirName(int32 Dir);
	const TCHAR* KindName(int32 Kind);
}

UCLASS(ClassGroup = (DCC), meta = (BlueprintSpawnableComponent))
class DUNGEONCRAWLERDENVER_API UDCCChallengeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDCCChallengeComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	static UDCCChallengeComponent* Of(const AActor* Actor);

	/** True on every machine while A and B are in a live duel with each other (the fight phase): they may hurt each other. */
	static bool Dueling(const ADCCCharacterBase* A, const ADCCCharacterBase* B);

	// ---- Replicated ------------------------------------------------------------------------------------------------
	UPROPERTY(Replicated)
	TObjectPtr<ADCCCharacterBase> Opponent;

	/** DCCChallenge::EKind. */
	UPROPERTY(Replicated)
	uint8 Kind = 0;

	/** DCCChallenge::EPhase. */
	UPROPERTY(Replicated)
	uint8 Phase = 0;

	/** Server time the current phase ends. */
	UPROPERTY(Replicated)
	double PhaseEndsAt = 0.0;

	/** Look Away: the round number (1 up), and whether this side points this round. */
	UPROPERTY(Replicated)
	int32 Round = 0;

	UPROPERTY(Replicated)
	bool bLeader = false;

	/** Look Away reveal: what this side and the other side picked last round (-1 = none yet). */
	UPROPERTY(Replicated)
	int8 ShownMine = -1;

	UPROPERTY(Replicated)
	int8 ShownTheirs = -1;

	/** The result line once it is over ("Marcel called it. SLAP."). */
	UPROPERTY(Replicated)
	FString Banner;

	/** 1 this side won, -1 lost, 0 a draw or not over. */
	UPROPERTY(Replicated)
	int8 Result = 0;

	UPROPERTY(Replicated)
	TObjectPtr<ADCCCharacterBase> InviteFrom;

	UPROPERTY(Replicated)
	uint8 InviteKind = 0;

	UPROPERTY(Replicated)
	double InviteExpiresAt = 0.0;

	/** Local only: the arrow this player clicked this round (the HUD lights it). */
	int8 LocalPick = -1;
	int32 LocalPickRound = -1;

	bool IsBusy() const { return Kind != DCCChallenge::None; }
	ADCCCharacterBase* GetOpponent() const;

	// ---- What the buttons call (local player) ----------------------------------------------------------------------
	void RequestInvite(ADCCCharacterBase* Target, uint8 InKind);
	void RespondToInvite(bool bYes);
	void RequestPick(uint8 Dir);
	void RequestForfeit();

	static constexpr float InviteSeconds = 30.0f;
	static constexpr float CountdownSeconds = 3.0f;
	static constexpr float DuelSeconds = 120.0f;
	static constexpr float ChooseSeconds = 3.0f;
	static constexpr float RevealSeconds = 1.6f;
	static constexpr float OverSeconds = 5.0f;
	static constexpr int32 MaxRounds = 30;

protected:
	UFUNCTION(Server, Reliable)
	void Server_Invite(ADCCCharacterBase* Target, uint8 InKind);
	UFUNCTION(Server, Reliable)
	void Server_Respond(bool bYes);
	UFUNCTION(Server, Reliable)
	void Server_Pick(uint8 Dir);
	UFUNCTION(Server, Reliable)
	void Server_Forfeit();

	/** Every machine: the slap (the swing, the sound, the shake on the one who got it). Sent from the loser's component. */
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_Slapped(ADCCCharacterBase* Slapper);

private:
	ADCCCharacterBase* Crawler() const;
	UDCCChallengeComponent* Theirs() const;
	double Now() const;
	void Tell(const FString& Message) const;
	void UpdateTicking();
	FString WhyNot(const ADCCCharacterBase* Other, float Range) const;

	// Server.
	void DoInvite(ADCCCharacterBase* Target, uint8 InKind);
	void DoRespond(bool bYes);
	void Start(ADCCCharacterBase* Challenger, uint8 InKind);
	void SetPhase(uint8 NewPhase, float Seconds);
	void Drive();
	void EndMatch(ADCCCharacterBase* Winner, const FString& Line);
	void Cancel(const FString& Why);
	void ClearLocal();
	void SetDuelRules(bool bOn);
	void RevealRound();

	/** Server only: this side drives the match (the challenger). */
	bool bDriver = false;
	/** Server only: this round's pick, kept off the wire until both are in. */
	int8 PendingPick = -1;
	/** Server only: health at the start of a duel, given back at the end. */
	int32 StartHitPoints = 0;
	bool bDuelRulesOn = false;
};

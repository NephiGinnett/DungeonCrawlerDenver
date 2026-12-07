// Player-to-player trade, RuneScape style (2026-12-05).
//
// Two crawlers open a trade. Each puts pack items and gold on their side; both see both sides. Each presses ACCEPT, and the
// swap happens only when both have accepted. ANY change by either player clears both acceptances, and an accept names the
// deal revision the player was looking at, so a last-second swap can never be accepted by accident.
//
// Server-authoritative, with the multiplayer pitfalls in mind (Docs/multiplayer-pitfalls.md):
//  * Clients only ask (the Server_ RPCs). Every request is re-checked on the server: ownership, range, alive, rate limit.
//  * The swap re-validates everything at completion (both still own every item and the gold, both bags have room), and
//    is done in one go: new item arrays are built first and assigned only when both are good.
//  * The partner is a UPROPERTY, always checked with IsValid. The server watches the trade every tick and cancels when
//    either side walks away, dies, goes down, loses their controller, or their pawn ends play (level change, leaving).
//  * Both crawlers are saved through DCCSave::Save after a trade.
//
// Started from the E menu on another player (Trade), or by answering the invite popup. No keys.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Items/DCCInventoryComponent.h"
#include "DCCPlayerTradeComponent.generated.h"

class ADCCCharacterBase;

UCLASS(ClassGroup = (DCC), meta = (BlueprintSpawnableComponent))
class DUNGEONCRAWLERDENVER_API UDCCPlayerTradeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDCCPlayerTradeComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	static UDCCPlayerTradeComponent* Of(const AActor* Actor);

	// ---- Replicated state (everyone sees both sides; nothing here is secret) ----------------------------------------

	/** Who this crawler is trading with right now. Set on both sides together. */
	UPROPERTY(Replicated)
	TObjectPtr<ADCCCharacterBase> Partner;

	/** Someone asking to trade with this crawler (the invite popup). */
	UPROPERTY(Replicated)
	TObjectPtr<ADCCCharacterBase> InviteFrom;

	/** Server world time the invite lapses (the popup counts down from GameState's server clock). */
	UPROPERTY(Replicated)
	double InviteExpiresAt = 0.0;

	/** What this side has put up: copies of pack rows. Matched against the pack again at completion. */
	UPROPERTY(Replicated)
	TArray<FDCCInventoryItem> Offer;

	UPROPERTY(Replicated)
	int32 OfferGold = 0;

	UPROPERTY(Replicated)
	bool bAccepted = false;

	/** Bumped on both sides by any change to the deal. An accept must name the revision it saw. */
	UPROPERTY(Replicated)
	int32 DealRevision = 0;

	/** Why the last acceptance was cleared ("Marcel changed their offer"), shown on the panel. */
	UPROPERTY(Replicated)
	FString Notice;

	bool IsTrading() const;
	ADCCCharacterBase* GetPartner() const;
	UDCCPlayerTradeComponent* PartnerTrade() const;

	// ---- What the buttons call (local player). Each forwards to the server. -----------------------------------------
	void RequestInvite(ADCCCharacterBase* Target);
	void RespondToInvite(bool bYes);
	void RequestOfferItem(int32 PackIndex);
	void RequestRemoveOffer(int32 OfferIndex);
	void RequestSetGold(int32 Amount);
	void RequestAccept();
	void RequestCancel();

	/** How long an invite waits for an answer. */
	static constexpr float InviteSeconds = 30.0f;

protected:
	UFUNCTION(Server, Reliable)
	void Server_Invite(ADCCCharacterBase* Target);
	UFUNCTION(Server, Reliable)
	void Server_RespondInvite(bool bYes);
	UFUNCTION(Server, Reliable)
	void Server_OfferItem(int32 PackIndex);
	UFUNCTION(Server, Reliable)
	void Server_RemoveOffer(int32 OfferIndex);
	UFUNCTION(Server, Reliable)
	void Server_SetGold(int32 Amount);
	UFUNCTION(Server, Reliable)
	void Server_Accept(int32 SeenRevision);
	UFUNCTION(Server, Reliable)
	void Server_Cancel();

private:
	ADCCCharacterBase* Crawler() const;

	// Server.
	void DoInvite(ADCCCharacterBase* Target);
	void DoRespond(bool bYes);
	void DoOfferItem(int32 PackIndex);
	void DoRemoveOffer(int32 OfferIndex);
	void DoSetGold(int32 Amount);
	void DoAccept(int32 SeenRevision);
	void Open(ADCCCharacterBase* With);
	/** Ends the trade on both sides and tells both why. */
	void CancelTrade(const FString& Why);
	void ClearLocal();
	/** A change to the deal: both acceptances cleared, revision bumped on both sides. */
	void Changed(const FString& Why);
	/** Both accepted: re-check everything and swap, or cancel with the reason. */
	void Complete();
	/** Server. Can these two still be trading (alive, standing, near, both still controlled)? Empty when yes. */
	FString WhyNot(const ADCCCharacterBase* Other, float RangeScale) const;
	void Tell(const FString& Message) const;
	void UpdateTicking();
	/** Server. How many of this exact row are already on the offer. */
	int32 CountOffered(const FDCCInventoryItem& Row) const;
	/** Server. Finds a distinct pack row for every offered row; false if any is missing. */
	bool MatchOffer(const UDCCInventoryComponent* Pack, TArray<int32>& OutPackIndices) const;
};

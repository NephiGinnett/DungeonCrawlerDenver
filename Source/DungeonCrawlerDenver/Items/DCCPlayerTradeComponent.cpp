#include "Items/DCCPlayerTradeComponent.h"
#include "Items/DCCPickup.h"

#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "Combat/DCCGameState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Net/UnrealNetwork.h"
#include "Session/DCCIntegrity.h"
#include "Session/DCCSaveSystem.h"
#include "Stats/DCCStatsComponent.h"
#include "TimerManager.h"

namespace
{
	/** Walk away past this many talking ranges and the trade ends. A little slack so a step back does not cancel it. */
	constexpr float PTradeWalkAwayScale = 1.75f;

	bool PTradeSameRow(const FDCCInventoryItem& A, const FDCCInventoryItem& B)
	{
		return A.PickupClass == B.PickupClass && A.EquipmentItemId == B.EquipmentItemId && A.DisplayName.EqualTo(B.DisplayName);
	}

	/** UDCCInventoryComponent::UsedSlots, for a pack that does not exist yet (the pack after the swap). */
	int32 PTradeSlotsFor(const UDCCInventoryComponent* Pack, const TArray<FDCCInventoryItem>& Items)
	{
		int32 Used = Pack->StowedConsumables.Num() + Pack->StowedRemains.Num();
		TSet<FName> Stacks;
		for (const FDCCInventoryItem& Row : Items)
		{
			if (Row.EquipmentItemId.IsNone())
			{
				++Used;
			}
			else if (!Stacks.Contains(Row.EquipmentItemId))
			{
				Stacks.Add(Row.EquipmentItemId);
				++Used;
			}
		}
		return Used;
	}

	FString PTradeName(const ADCCCharacterBase* Who)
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

	double PTradeServerNow(const UWorld* World)
	{
		const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
		return GS ? GS->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
	}
}

UDCCPlayerTradeComponent::UDCCPlayerTradeComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickInterval = 0.25f;
}

void UDCCPlayerTradeComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UDCCPlayerTradeComponent, Partner);
	DOREPLIFETIME(UDCCPlayerTradeComponent, InviteFrom);
	DOREPLIFETIME(UDCCPlayerTradeComponent, InviteExpiresAt);
	DOREPLIFETIME(UDCCPlayerTradeComponent, Offer);
	DOREPLIFETIME(UDCCPlayerTradeComponent, OfferGold);
	DOREPLIFETIME(UDCCPlayerTradeComponent, bAccepted);
	DOREPLIFETIME(UDCCPlayerTradeComponent, DealRevision);
	DOREPLIFETIME(UDCCPlayerTradeComponent, Notice);
}

UDCCPlayerTradeComponent* UDCCPlayerTradeComponent::Of(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UDCCPlayerTradeComponent>() : nullptr;
}

ADCCCharacterBase* UDCCPlayerTradeComponent::Crawler() const
{
	return Cast<ADCCCharacterBase>(GetOwner());
}

bool UDCCPlayerTradeComponent::IsTrading() const
{
	return IsValid(Partner);
}

ADCCCharacterBase* UDCCPlayerTradeComponent::GetPartner() const
{
	return IsValid(Partner) ? Partner.Get() : nullptr;
}

UDCCPlayerTradeComponent* UDCCPlayerTradeComponent::PartnerTrade() const
{
	return Of(GetPartner());
}

void UDCCPlayerTradeComponent::Tell(const FString& Message) const
{
	if (const ADCCCharacterBase* Me = Crawler())
	{
		if (Me->Wallet)
		{
			Me->Wallet->Tell(Message);
		}
	}
}

void UDCCPlayerTradeComponent::UpdateTicking()
{
	if (GetOwnerRole() == ROLE_Authority)
	{
		SetComponentTickEnabled(IsValid(Partner) || IsValid(InviteFrom));
	}
}

// ---- Buttons --------------------------------------------------------------------------------------------------------

void UDCCPlayerTradeComponent::RequestInvite(ADCCCharacterBase* Target) { Server_Invite(Target); }
void UDCCPlayerTradeComponent::RespondToInvite(bool bYes) { Server_RespondInvite(bYes); }
void UDCCPlayerTradeComponent::RequestOfferItem(int32 PackIndex) { Server_OfferItem(PackIndex); }
void UDCCPlayerTradeComponent::RequestRemoveOffer(int32 OfferIndex) { Server_RemoveOffer(OfferIndex); }
void UDCCPlayerTradeComponent::RequestSetGold(int32 Amount) { Server_SetGold(Amount); }
void UDCCPlayerTradeComponent::RequestAccept() { Server_Accept(DealRevision); }
void UDCCPlayerTradeComponent::RequestCancel() { Server_Cancel(); }

// A server RPC from the owning client, or a direct call on a listen host: both land in the Do* functions.
void UDCCPlayerTradeComponent::Server_Invite_Implementation(ADCCCharacterBase* Target) { DoInvite(Target); }
void UDCCPlayerTradeComponent::Server_RespondInvite_Implementation(bool bYes) { DoRespond(bYes); }
void UDCCPlayerTradeComponent::Server_OfferItem_Implementation(int32 PackIndex) { DoOfferItem(PackIndex); }
void UDCCPlayerTradeComponent::Server_RemoveOffer_Implementation(int32 OfferIndex) { DoRemoveOffer(OfferIndex); }
void UDCCPlayerTradeComponent::Server_SetGold_Implementation(int32 Amount) { DoSetGold(Amount); }
void UDCCPlayerTradeComponent::Server_Accept_Implementation(int32 SeenRevision) { DoAccept(SeenRevision); }
void UDCCPlayerTradeComponent::Server_Cancel_Implementation()
{
	if (IsValid(Partner))
	{
		CancelTrade(FString::Printf(TEXT("%s closed the trade."), *PTradeName(Crawler())));
	}
	else if (IsValid(InviteFrom))
	{
		DoRespond(false);
	}
}

// ---- Server ---------------------------------------------------------------------------------------------------------

FString UDCCPlayerTradeComponent::WhyNot(const ADCCCharacterBase* Other, float RangeScale) const
{
	const ADCCCharacterBase* Me = Crawler();
	if (!IsValid(Me) || !IsValid(Other) || Other == Me)
	{
		return TEXT("They're gone.");
	}
	if (!Me->IsAlive() || Me->IsDowned())
	{
		return TEXT("You can't trade from the floor.");
	}
	if (!Other->IsAlive() || Other->IsDowned())
	{
		return FString::Printf(TEXT("%s is down."), *PTradeName(Other));
	}
	if (!Me->IsPlayerControlled() || !Other->IsPlayerControlled() || !Me->GetController() || !Other->GetController())
	{
		return FString::Printf(TEXT("%s left."), *PTradeName(Other));
	}
	if (Me->bSaveHeld || Other->bSaveHeld)
	{
		return TEXT("No trading on loaner gear.");
	}
	if (FVector::Dist(Me->GetActorLocation(), Other->GetActorLocation()) > Me->InteractionRange * RangeScale)
	{
		return FString::Printf(TEXT("%s is too far away."), *PTradeName(Other));
	}
	return FString();
}

void UDCCPlayerTradeComponent::DoInvite(ADCCCharacterBase* Target)
{
	ADCCCharacterBase* Me = Crawler();
	UDCCPlayerTradeComponent* Theirs = Of(Target);
	if (!Me || !Theirs || !DCCIntegrity::Allow(Me, TEXT("ptrade-invite"), 0.5f, 3.0f))
	{
		return;
	}
	if (IsValid(Partner))
	{
		Tell(TEXT("Finish the trade you're in first."));
		return;
	}
	const FString Why = WhyNot(Target, 1.15f);
	if (!Why.IsEmpty())
	{
		Tell(Why);
		return;
	}
	// They already asked us: saying it back opens the trade.
	if (InviteFrom == Target)
	{
		DoRespond(true);
		return;
	}
	if (Theirs->IsTrading())
	{
		Tell(FString::Printf(TEXT("%s is already trading."), *PTradeName(Target)));
		return;
	}
	Theirs->InviteFrom = Me;
	Theirs->InviteExpiresAt = PTradeServerNow(GetWorld()) + InviteSeconds;
	Theirs->UpdateTicking();
	Theirs->Tell(FString::Printf(TEXT("%s wants to trade."), *PTradeName(Me)));
	Tell(FString::Printf(TEXT("Asked %s to trade."), *PTradeName(Target)));
	UE_LOG(LogTemp, Log, TEXT("[DCC PTrade] %s invited %s"), *PTradeName(Me), *PTradeName(Target));
}

void UDCCPlayerTradeComponent::DoRespond(bool bYes)
{
	ADCCCharacterBase* Me = Crawler();
	ADCCCharacterBase* From = IsValid(InviteFrom) ? InviteFrom.Get() : nullptr;
	InviteFrom = nullptr;
	InviteExpiresAt = 0.0;
	UpdateTicking();
	if (!Me || !From)
	{
		return;
	}
	UDCCPlayerTradeComponent* Theirs = Of(From);
	if (!bYes)
	{
		if (Theirs)
		{
			Theirs->Tell(FString::Printf(TEXT("%s doesn't want to trade."), *PTradeName(Me)));
		}
		return;
	}
	const FString Why = WhyNot(From, 1.15f);
	if (!Theirs || !Why.IsEmpty() || IsValid(Partner) || Theirs->IsTrading())
	{
		Tell(!Why.IsEmpty() ? Why : FString::Printf(TEXT("%s is busy."), *PTradeName(From)));
		return;
	}
	Open(From);
}

void UDCCPlayerTradeComponent::Open(ADCCCharacterBase* With)
{
	UDCCPlayerTradeComponent* Theirs = Of(With);
	ADCCCharacterBase* Me = Crawler();
	if (!Theirs || !Me)
	{
		return;
	}
	ClearLocal();
	Theirs->ClearLocal();
	Partner = With;
	Theirs->Partner = Me;
	// An invite either of them had out to someone else is answered by this.
	Theirs->InviteFrom = nullptr;
	DealRevision = Theirs->DealRevision = FMath::Max(DealRevision, Theirs->DealRevision) + 1;
	UpdateTicking();
	Theirs->UpdateTicking();
	UE_LOG(LogTemp, Log, TEXT("[DCC PTrade] open %s <-> %s"), *PTradeName(Me), *PTradeName(With));
}

void UDCCPlayerTradeComponent::ClearLocal()
{
	Partner = nullptr;
	Offer.Reset();
	OfferGold = 0;
	bAccepted = false;
	Notice.Reset();
	++DealRevision;
	UpdateTicking();
}

void UDCCPlayerTradeComponent::CancelTrade(const FString& Why)
{
	UDCCPlayerTradeComponent* Theirs = PartnerTrade();
	const bool bWas = IsValid(Partner);
	ClearLocal();
	if (bWas)
	{
		Tell(FString::Printf(TEXT("Trade cancelled. %s"), *Why));
		UE_LOG(LogTemp, Log, TEXT("[DCC PTrade] cancelled: %s"), *Why);
	}
	if (Theirs && Theirs->Partner.Get() == GetOwner())
	{
		Theirs->ClearLocal();
		Theirs->Tell(FString::Printf(TEXT("Trade cancelled. %s"), *Why));
	}
}

void UDCCPlayerTradeComponent::Changed(const FString& Why)
{
	UDCCPlayerTradeComponent* Theirs = PartnerTrade();
	const bool bHadAccept = bAccepted || (Theirs && Theirs->bAccepted);
	bAccepted = false;
	Notice = bHadAccept ? Why + TEXT(" Both accepts cleared.") : Why;
	if (Theirs)
	{
		Theirs->bAccepted = false;
		Theirs->Notice = Notice;
		DealRevision = Theirs->DealRevision = FMath::Max(DealRevision, Theirs->DealRevision) + 1;
	}
	else
	{
		++DealRevision;
	}
	if (bHadAccept)
	{
		UE_LOG(LogTemp, Log, TEXT("[DCC PTrade] acceptance cleared: %s"), *Why);
	}
}

int32 UDCCPlayerTradeComponent::CountOffered(const FDCCInventoryItem& Row) const
{
	int32 N = 0;
	for (const FDCCInventoryItem& O : Offer)
	{
		N += PTradeSameRow(O, Row) ? 1 : 0;
	}
	return N;
}

bool UDCCPlayerTradeComponent::MatchOffer(const UDCCInventoryComponent* Pack, TArray<int32>& OutPackIndices) const
{
	OutPackIndices.Reset();
	if (!Pack)
	{
		return Offer.IsEmpty();
	}
	for (const FDCCInventoryItem& O : Offer)
	{
		int32 Found = INDEX_NONE;
		for (int32 i = 0; i < Pack->Items.Num(); ++i)
		{
			if (!OutPackIndices.Contains(i) && PTradeSameRow(Pack->Items[i], O))
			{
				Found = i;
				break;
			}
		}
		if (Found == INDEX_NONE)
		{
			return false;
		}
		OutPackIndices.Add(Found);
	}
	return true;
}

void UDCCPlayerTradeComponent::DoOfferItem(int32 PackIndex)
{
	ADCCCharacterBase* Me = Crawler();
	if (!Me || !IsValid(Partner) || !Me->Inventory || !DCCIntegrity::Allow(Me, TEXT("ptrade"), 6.0f, 12.0f))
	{
		return;
	}
	const TArray<FDCCInventoryItem>& Items = Me->Inventory->Items;
	if (!Items.IsValidIndex(PackIndex))
	{
		return; // the pack changed under the click; nothing to do
	}
	const FDCCInventoryItem& Row = Items[PackIndex];
	if (!Row.PickupClass && Row.EquipmentItemId.IsNone())
	{
		return;
	}
	// Never more copies on the table than the pack holds.
	int32 Held = 0;
	for (const FDCCInventoryItem& Other : Items)
	{
		Held += PTradeSameRow(Other, Row) ? 1 : 0;
	}
	if (CountOffered(Row) >= Held || Offer.Num() >= 24)
	{
		return;
	}
	Offer.Add(Row);
	Changed(FString::Printf(TEXT("%s added %s."), *PTradeName(Me), *Row.DisplayName.ToString()));
}

void UDCCPlayerTradeComponent::DoRemoveOffer(int32 OfferIndex)
{
	ADCCCharacterBase* Me = Crawler();
	if (!Me || !IsValid(Partner) || !Offer.IsValidIndex(OfferIndex) || !DCCIntegrity::Allow(Me, TEXT("ptrade"), 6.0f, 12.0f))
	{
		return;
	}
	const FString What = Offer[OfferIndex].DisplayName.ToString();
	Offer.RemoveAt(OfferIndex);
	Changed(FString::Printf(TEXT("%s took back %s."), *PTradeName(Me), *What));
}

void UDCCPlayerTradeComponent::DoSetGold(int32 Amount)
{
	ADCCCharacterBase* Me = Crawler();
	if (!Me || !IsValid(Partner) || !Me->Stats || !DCCIntegrity::Allow(Me, TEXT("ptrade"), 6.0f, 12.0f))
	{
		return;
	}
	if (Amount < 0)
	{
		// The buttons never send this: a hand-made packet trying to pay in negative gold.
		DCCIntegrity::Flag(Me, TEXT("offering negative gold in a trade"));
		return;
	}
	const int32 Clamped = FMath::Min(Amount, Me->Stats->Gold);
	if (Clamped == OfferGold)
	{
		return;
	}
	OfferGold = Clamped;
	Changed(FString::Printf(TEXT("%s now offers %d gold."), *PTradeName(Me), OfferGold));
}

void UDCCPlayerTradeComponent::DoAccept(int32 SeenRevision)
{
	ADCCCharacterBase* Me = Crawler();
	UDCCPlayerTradeComponent* Theirs = PartnerTrade();
	if (!Me || !Theirs || Theirs->Partner != Me || !DCCIntegrity::Allow(Me, TEXT("ptrade"), 6.0f, 12.0f))
	{
		return;
	}
	if (SeenRevision != DealRevision)
	{
		// They pressed ACCEPT on a deal that has since changed. Say so rather than accept what they never saw.
		Tell(TEXT("The deal changed just before you accepted. Check it again."));
		return;
	}
	bAccepted = true;
	UE_LOG(LogTemp, Log, TEXT("[DCC PTrade] %s accepted (rev %d)"), *PTradeName(Me), DealRevision);
	if (Theirs->bAccepted)
	{
		Complete();
	}
}

void UDCCPlayerTradeComponent::Complete()
{
	ADCCCharacterBase* A = Crawler();
	ADCCCharacterBase* B = GetPartner();
	UDCCPlayerTradeComponent* Theirs = PartnerTrade();
	if (!A || !B || !Theirs || Theirs->Partner != A || !bAccepted || !Theirs->bAccepted)
	{
		return;
	}
	// Everything again, now: a limit checked only when the offer was made is a limit that can be dodged.
	FString Why = WhyNot(B, PTradeWalkAwayScale);
	if (Why.IsEmpty() && (!A->bSaveLoaded || !B->bSaveLoaded))
	{
		Why = TEXT("Someone is still arriving. Try again in a moment.");
	}
	if (Why.IsEmpty() && (!A->Inventory || !B->Inventory || !A->Stats || !B->Stats))
	{
		Why = TEXT("Nothing to trade with.");
	}
	TArray<int32> FromA, FromB;
	if (Why.IsEmpty() && !MatchOffer(A->Inventory, FromA))
	{
		Why = FString::Printf(TEXT("%s no longer has everything they offered."), *PTradeName(A));
	}
	if (Why.IsEmpty() && !Theirs->MatchOffer(B->Inventory, FromB))
	{
		Why = FString::Printf(TEXT("%s no longer has everything they offered."), *PTradeName(B));
	}
	if (Why.IsEmpty() && (OfferGold < 0 || Theirs->OfferGold < 0 || A->Stats->Gold < OfferGold || B->Stats->Gold < Theirs->OfferGold))
	{
		Why = TEXT("Someone no longer has the gold they offered.");
	}

	// The bags after the swap, built before anything moves.
	TArray<FDCCInventoryItem> NewA, NewB;
	if (Why.IsEmpty())
	{
		for (int32 i = 0; i < A->Inventory->Items.Num(); ++i)
		{
			if (!FromA.Contains(i)) { NewA.Add(A->Inventory->Items[i]); }
		}
		for (int32 i = 0; i < B->Inventory->Items.Num(); ++i)
		{
			if (!FromB.Contains(i)) { NewB.Add(B->Inventory->Items[i]); }
		}
		for (int32 i : FromB) { NewA.Add(B->Inventory->Items[i]); }
		for (int32 i : FromA) { NewB.Add(A->Inventory->Items[i]); }
		if (PTradeSlotsFor(A->Inventory, NewA) > FMath::Max(A->Inventory->Capacity, A->Inventory->UsedSlots()))
		{
			Why = FString::Printf(TEXT("%s's bag can't fit it all."), *PTradeName(A));
		}
		else if (PTradeSlotsFor(B->Inventory, NewB) > FMath::Max(B->Inventory->Capacity, B->Inventory->UsedSlots()))
		{
			Why = FString::Printf(TEXT("%s's bag can't fit it all."), *PTradeName(B));
		}
	}
	if (!Why.IsEmpty())
	{
		// The deal as it stands can't go through: both accepts cleared, the trade stays open to fix it.
		Changed(Why);
		Tell(Why);
		Theirs->Tell(Why);
		UE_LOG(LogTemp, Log, TEXT("[DCC PTrade] refused at completion: %s"), *Why);
		return;
	}

	// The swap. Nothing between here and the saves can fail: every check above already passed this frame.
	const int32 GoldA = OfferGold, GoldB = Theirs->OfferGold;
	const int32 ItemsA = FromA.Num(), ItemsB = FromB.Num();
	A->Inventory->Items = MoveTemp(NewA);
	B->Inventory->Items = MoveTemp(NewB);
	A->Inventory->OnInventoryChanged.Broadcast(A->Inventory);
	B->Inventory->OnInventoryChanged.Broadcast(B->Inventory);
	// Gold from another player is a gift, not earnings: the cheat check leaves it out (DCCSave::NoteGoldReceived).
	if (GoldA > 0) { A->Stats->SpendGold(GoldA); B->Stats->AddGold(GoldA); DCCSave::NoteGoldReceived(B, GoldA); }
	if (GoldB > 0) { B->Stats->SpendGold(GoldB); A->Stats->AddGold(GoldB); DCCSave::NoteGoldReceived(A, GoldB); }

	const FString NameA = PTradeName(A), NameB = PTradeName(B);
	ClearLocal();
	Theirs->ClearLocal();
	DCCSave::Save(A);
	DCCSave::Save(B);

	Tell(FString::Printf(TEXT("Trade done with %s: gave %d item%s and %d gold, got %d item%s and %d gold."),
		*NameB, ItemsA, ItemsA == 1 ? TEXT("") : TEXT("s"), GoldA, ItemsB, ItemsB == 1 ? TEXT("") : TEXT("s"), GoldB));
	Theirs->Tell(FString::Printf(TEXT("Trade done with %s: gave %d item%s and %d gold, got %d item%s and %d gold."),
		*NameA, ItemsB, ItemsB == 1 ? TEXT("") : TEXT("s"), GoldB, ItemsA, ItemsA == 1 ? TEXT("") : TEXT("s"), GoldA));
	ADCCGameState::Log(A, EDCCLogCategory::Announcement, FText::FromString(
		FString::Printf(TEXT("%s and %s shake on a trade. The System takes no cut. This time."), *NameA, *NameB)));
	UE_LOG(LogTemp, Log, TEXT("[DCC PTrade] COMPLETE %s gave %d items + %d gold, %s gave %d items + %d gold"),
		*NameA, ItemsA, GoldA, *NameB, ItemsB, GoldB);
}

void UDCCPlayerTradeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (GetOwnerRole() != ROLE_Authority)
	{
		return;
	}
	// An invite lapses, or its sender walked off.
	if (InviteFrom || InviteExpiresAt > 0.0)
	{
		if (!IsValid(InviteFrom) || PTradeServerNow(GetWorld()) > InviteExpiresAt || !WhyNot(InviteFrom, PTradeWalkAwayScale).IsEmpty())
		{
			InviteFrom = nullptr;
			InviteExpiresAt = 0.0;
		}
	}
	// The trade itself: either side gone, down, away or uncontrolled ends it for both.
	if (Partner)
	{
		UDCCPlayerTradeComponent* Theirs = PartnerTrade();
		if (!IsValid(Partner) || !Theirs || Theirs->Partner.Get() != GetOwner())
		{
			CancelTrade(TEXT("They're gone."));
		}
		else
		{
			const FString Why = WhyNot(Partner, PTradeWalkAwayScale);
			if (!Why.IsEmpty())
			{
				CancelTrade(Why);
			}
		}
	}
	UpdateTicking();
}

void UDCCPlayerTradeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Leaving, a level change, or the pawn being swapped: the other side must not be left holding a trade with nobody.
	if (GetOwnerRole() == ROLE_Authority && IsValid(Partner))
	{
		CancelTrade(FString::Printf(TEXT("%s left."), *PTradeName(Crawler())));
	}
	Super::EndPlay(EndPlayReason);
}

// ---- Dev: drive the buttons from a test run (Tools/run_test.py; two copies) -----------------------------------------
// DCC.PTrade <step> [arg] [delay], as the local player, through the same calls the buttons make (so a guest's goes over
// the network). Steps: invite (the nearest other player), yes, no, offer <pack index>, remove <offer index>,
// gold <amount>, accept, cancel. Host-only test setup: give <EquipmentRowId> (the host's own pack), giveothers <Row>
// (every other player's pack), fund <gold> (gold to every player). "offer" also takes a row name (the last copy in the pack).
static FAutoConsoleCommandWithWorldAndArgs GDevPlayerTradeCmd(TEXT("DCC.PTrade"),
	TEXT("DCC.PTrade <invite|yes|no|offer N/Row|remove N|gold N|accept|cancel|give Row|giveothers Row|fund N> [delay]: (dev) the player-trade buttons."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1 || !World)
		{
			return;
		}
		const FString Step = Args[0].ToLower();
		const bool bHasArg = Step == TEXT("offer") || Step == TEXT("remove") || Step == TEXT("gold") || Step == TEXT("give")
			|| Step == TEXT("giveothers") || Step == TEXT("fund");
		const FString Arg = bHasArg && Args.Num() > 1 ? Args[1] : FString();
		const int32 DelayAt = bHasArg ? 2 : 1;
		const float Delay = Args.Num() > DelayAt ? FCString::Atof(*Args[DelayAt]) : 0.0f;
		auto Run = [Step, Arg](UWorld* W)
		{
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			ADCCCharacterBase* Me = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			UDCCPlayerTradeComponent* Trade = UDCCPlayerTradeComponent::Of(Me);
			if (!Trade)
			{
				UE_LOG(LogTemp, Warning, TEXT("[DCC PTrade] dev: no local crawler"));
				return;
			}
			UE_LOG(LogTemp, Log, TEXT("[DCC PTrade] dev step %s %s"), *Step, *Arg);
			if (Step == TEXT("invite"))
			{
				ADCCCharacterBase* Best = nullptr;
				float BestD = TNumericLimits<float>::Max();
				for (TActorIterator<ADCCCharacterBase> It(W); It; ++It)
				{
					if (*It != Me && It->IsPlayerControlled() && It->IsAlive())
					{
						const float D = FVector::Dist(It->GetActorLocation(), Me->GetActorLocation());
						if (D < BestD) { BestD = D; Best = *It; }
					}
				}
				if (Best && BestD > Me->InteractionRange && Me->HasAuthority())
				{
					// Dev: bring them to arm's length so the test does not depend on where the spawns put them.
					Best->SetActorLocation(Me->GetActorLocation() + Me->GetActorForwardVector() * 180.0f);
				}
				if (Best) { Trade->RequestInvite(Best); }
			}
			else if (Step == TEXT("yes")) { Trade->RespondToInvite(true); }
			else if (Step == TEXT("no")) { Trade->RespondToInvite(false); }
			else if (Step == TEXT("offer"))
			{
				int32 Index = FCString::Atoi(*Arg);
				if (!Arg.IsNumeric() && Me->Inventory)
				{
					Index = Me->Inventory->Items.FindLastByPredicate([&Arg](const FDCCInventoryItem& Row) { return Row.EquipmentItemId == FName(*Arg); });
				}
				Trade->RequestOfferItem(Index);
			}
			else if (Step == TEXT("remove")) { Trade->RequestRemoveOffer(FCString::Atoi(*Arg)); }
			else if (Step == TEXT("gold")) { Trade->RequestSetGold(FCString::Atoi(*Arg)); }
			else if (Step == TEXT("accept")) { Trade->RequestAccept(); }
			else if (Step == TEXT("cancel")) { Trade->RequestCancel(); }
			else if ((Step == TEXT("give") || Step == TEXT("giveothers") || Step == TEXT("fund")) && Me->HasAuthority())
			{
				// Dev only: test setup, so both sides have something to put up.
				for (TActorIterator<ADCCCharacterBase> It(W); It; ++It)
				{
					if (!It->IsPlayerControlled())
					{
						continue;
					}
					if (Step == TEXT("fund") && It->Stats)
					{
						It->Stats->AddGold(FCString::Atoi(*Arg));
					}
					else if (It->Inventory && ((Step == TEXT("give")) == (*It == Me)))
					{
						It->Inventory->AddGearRecord(FName(*Arg));
					}
				}
			}
			if (Me->Inventory)
			{
				FString Pack;
				for (const FDCCInventoryItem& Row : Me->Inventory->Items) { Pack += Row.DisplayName.ToString() + TEXT(", "); }
				UE_LOG(LogTemp, Log, TEXT("[DCC PTrade] dev: %s pack [%s] gold %d"), *PTradeName(Me), *Pack, Me->Stats ? Me->Stats->Gold : -1);
			}
		};
		if (Delay <= 0.0f)
		{
			Run(World);
			return;
		}
		FTimerHandle Handle;
		TWeakObjectPtr<UWorld> WeakWorld(World);
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([WeakWorld, Run]() { if (WeakWorld.IsValid()) { Run(WeakWorld.Get()); } }), Delay, false);
	}));

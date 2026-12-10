#include "Arcade/DCCWalletComponent.h"
#include "Arcade/DCCBoombox.h"
#include "Arcade/DCCFeatureVote.h"
#include "Arcade/DCCPets.h"
#include "Arcade/DCCTalkShowHost.h"
#include "Arcade/DCCBoythrob.h"
#include "Arcade/DCCCosmetics.h"
#include "Arcade/DCCFortTiner.h"
#include "Arcade/DCCMovie.h"
#include "Characters/DCCRetargetFix.h"
#include "GameFramework/Character.h"
#include "Characters/DCCCharacterBase.h"
#include "GameFramework/PlayerState.h"
#include "Items/DCCInventoryComponent.h"
#include "Items/DCCLootBoxTypes.h"
#include "Session/DCCIntegrity.h"
#include "Session/DCCProfile.h"
#include "Session/DCCDm.h"
#include "Session/DCCSaveSystem.h"
#include "Session/DCCSession.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

/**
 * Voice Drop credits (2026-11-22, Zoe: "players to be able to upload their voice lines and even friends who haven't
 * played the game ... have the game award those tickets ... when the voice line is shipped"). Friends record on the
 * VoiceDrop site; Tools/voice_inbox.py brings approved takes into the game and writes Content/DCC/VoiceCredits/
 * credits.json. Here, on the host, each credit is paid once to the player whose name matches, the first time they play.
 */
namespace DCCVoiceCredits
{
	struct FCredit
	{
		FString Id;
		FString Player;
		FString Speaker;
		FString Text;
		int32 Tickets = 0;
		/** Besides tickets (2026-11-23): a loot box tier, a nameplate title, an item ("HotMic"). */
		FString Box;
		FString Title;
		FString Item;
	};

	const TArray<FCredit>& All()
	{
		static TArray<FCredit> Credits;
		static bool bLoaded = false;
		if (bLoaded)
		{
			return Credits;
		}
		bLoaded = true;
		FString Text;
		const FString Path = FPaths::ProjectContentDir() / TEXT("DCC/VoiceCredits/credits.json");
		TSharedPtr<FJsonObject> Root;
		const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
		if (FFileHelper::LoadFileToString(Text, *Path) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root)
			&& Root.IsValid() && Root->TryGetArrayField(TEXT("credits"), Rows))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Rows)
			{
				const TSharedPtr<FJsonObject> Row = Value.IsValid() ? Value->AsObject() : nullptr;
				if (!Row.IsValid())
				{
					continue;
				}
				FCredit Credit;
				Credit.Id = Row->GetStringField(TEXT("id"));
				Credit.Player = Row->GetStringField(TEXT("player")).TrimStartAndEnd();
				Credit.Speaker = Row->GetStringField(TEXT("speaker"));
				Credit.Text = Row->GetStringField(TEXT("text"));
				Credit.Tickets = static_cast<int32>(Row->GetNumberField(TEXT("tickets")));
				Row->TryGetStringField(TEXT("box"), Credit.Box);
				Row->TryGetStringField(TEXT("title"), Credit.Title);
				Row->TryGetStringField(TEXT("item"), Credit.Item);
				if (!Credit.Id.IsEmpty() && !Credit.Player.IsEmpty()
					&& (Credit.Tickets > 0 || !Credit.Box.IsEmpty() || !Credit.Title.IsEmpty() || !Credit.Item.IsEmpty()))
				{
					Credits.Add(Credit);
				}
			}
		}
		UE_LOG(LogTemp, Log, TEXT("[DCC Voice] %d shipped voice line credit(s) on file."), Credits.Num());
		return Credits;
	}

	/** Server: pay this player any credit of theirs not paid yet. The profile remembers which were paid. */
	void PayOut(APlayerState* State, const FString& Key)
	{
		for (const FCredit& Credit : All())
		{
			if (!Credit.Player.Equals(Key, ESearchCase::IgnoreCase))
			{
				continue;
			}
			const FName Stat(*FString::Printf(TEXT("Credit_%s"), *Credit.Id));
			if (DCCProfile::GetForKey(Key, TEXT("Voice"), Stat, 0.0f) > 0.5f)
			{
				continue;
			}
			DCCProfile::SetForKey(Key, TEXT("Voice"), Stat, 1.0f);
			const FString Quote = Credit.Text.Len() > 50 ? Credit.Text.Left(47) + TEXT("...") : Credit.Text;
			if (Credit.Tickets > 0)
			{
				UDCCWalletComponent::AwardTickets(State, Credit.Tickets,
					FString::Printf(TEXT("your voice line shipped (%s: \"%s\")"), *Credit.Speaker, *Quote));
			}
			ADCCCharacterBase* Crawler = State ? Cast<ADCCCharacterBase>(State->GetPawn()) : nullptr;
			if (!Credit.Box.IsEmpty() && Crawler && Crawler->Inventory)
			{
				static const TCHAR* Tiers[] = { TEXT("None"), TEXT("Bronze"), TEXT("Silver"), TEXT("Gold"), TEXT("Platinum"), TEXT("Legendary"), TEXT("Celestial") };
				for (int32 t = 1; t < UE_ARRAY_COUNT(Tiers); ++t)
				{
					if (Credit.Box.Equals(Tiers[t], ESearchCase::IgnoreCase))
					{
						Crawler->Inventory->GrantLootBox(static_cast<EDCCLootBoxTier>(t));
						if (Crawler->Wallet)
						{
							Crawler->Wallet->Tell(FString::Printf(TEXT("%s: a %s loot box. Open it from Tab, LOOT BOXES."), *Credit.Speaker, Tiers[t]));
						}
					}
				}
			}
			if (!Credit.Title.IsEmpty())
			{
				DCCProfile::SetForKey(Key, TEXT("Titles"), FName(*Credit.Title), 1.0f);
				if (Crawler && Crawler->Wallet)
				{
					Crawler->Wallet->NameTitle = Credit.Title;
					Crawler->RefreshNameplateNow();
					Crawler->Wallet->Tell(FString::Printf(TEXT("New nameplate title: %s"), *Credit.Title));
				}
			}
			if (Credit.Item.Equals(TEXT("HotMic"), ESearchCase::IgnoreCase))
			{
				DCCProfile::GrantCosmetic(Key, UDCCWalletComponent::HotMicId);
				if (Crawler && Crawler->Wallet)
				{
					Crawler->Wallet->RefreshFromProfile();
					Crawler->Wallet->Tell(TEXT("THE HOT MIC (Epic) is yours: you are the voice of Hiss Cranson. It is on your belt."));
				}
			}
			UE_LOG(LogTemp, Log, TEXT("[DCC Voice] paid %s %d gold for %s %s"), *Key, Credit.Tickets, *Credit.Speaker, *Credit.Id);
		}
	}
}
#include "Combat/DCCGameState.h"
#include "Arcade/DCCAudience.h"
#include "GameFramework/GameStateBase.h"
#include "Characters/DCCAllyCharacters.h"
#include "Arcade/DCCSummons.h"
#include "Characters/DCCReactions.h"
#include "UI/DCCHUD.h"
#include "Session/DCCStarterKits.h"

#include "Bench/DCCBenchData.h"
#include "AnimationRuntime.h"
#include "Engine/SkeletalMesh.h"
#include "Arcade/DCCArcadeArena.h"
#include "Arcade/DCCArcadeHaunt.h"
#include "Arcade/DCCArcadeGames.h"
#include "Arcade/DCCClimbItems.h"
#include "Arcade/DCCRallyItems.h"
#include "Vehicles/DCCRover.h"
#include "Characters/DCCCharacterBase.h"
#include "Session/DCCProfile.h"
#include "Session/DCCSession.h"
#include "Arcade/DCCChopShop.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "Equipment/DCCEquipmentTypes.h"
#include "Items/DCCInventoryComponent.h"
#include "Items/DCCPickup_Equipment.h"
#include "Session/DCCSaveSystem.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Arcade/DCCSpray.h"
#include "Arcade/DCCBounties.h"
#include "GameFramework/PlayerState.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Arcade/DCCRiftDuel.h"
#include "TimerManager.h"

namespace
{
	UStaticMesh* ShapeMesh(const TCHAR* Shape)
	{
		static TMap<FString, TWeakObjectPtr<UStaticMesh>> Cache;
		const FString Key(Shape);
		if (const TWeakObjectPtr<UStaticMesh>* Found = Cache.Find(Key))
		{
			if (Found->IsValid())
			{
				return Found->Get();
			}
		}
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape));
		Cache.Add(Key, Mesh);
		return Mesh;
	}
}

UDCCWalletComponent::UDCCWalletComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // only while wearing something
	SetIsReplicatedByDefault(true);
}

void UDCCWalletComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Tickets and what you own matter only to you; what you wear, everyone sees.
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, Tickets, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, FeatureVote, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, PetFlags, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, FreePulls, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, Fame, COND_OwnerOnly);
	DOREPLIFETIME(UDCCWalletComponent, FameLevel); // everyone: the talk show board and the host read it
	DOREPLIFETIME(UDCCWalletComponent, NameTitle);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, HotMicLiveUntil, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, HotMicReadyAt, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, Owned, COND_OwnerOnly);
	DOREPLIFETIME(UDCCWalletComponent, Worn);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, ClimbTools, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, ClimbBoosts, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, CarriedArtifacts, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, ClimbHunger, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, TrophyIds, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, BountiesDone, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, BountiesPaid, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, TrophyCounts, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, Scrap, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, ChopLevels, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDCCWalletComponent, MineCredits, COND_OwnerOnly);
}

void UDCCWalletComponent::BeginPlay()
{
	Super::BeginPlay();
	// Prize Counter pieces are equipment (2026-12-05): every machine redraws them when the equipment list changes.
	if (ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner()); Crawler && Crawler->Equipment)
	{
		Crawler->Equipment->OnEquipmentChanged.AddUniqueDynamic(this, &UDCCWalletComponent::OnGearChanged);
	}
	// Bounties are read off the profile every couple of seconds on the server: cheap, and nothing has to remember to
	// call it. A timer, not the tick, because the tick is switched off when nothing cosmetic is worn.
	if (GetOwner() && GetOwner()->HasAuthority() && GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(BountyTimer, this, &UDCCWalletComponent::RefreshBounties, 2.0f, true, 1.0f);
	}
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		// The pawn is possessed (and has a name) a moment after it spawns.
		GetWorld()->GetTimerManager().SetTimer(LoadRetry, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			const APawn* Pawn = Cast<APawn>(GetOwner());
			if (Pawn && Pawn->GetPlayerState() && !Pawn->GetPlayerState()->GetPlayerName().IsEmpty())
			{
				LoadFromProfile();
			}
			if (!LoadedKey.IsEmpty() || ++LoadAttempts > 40)
			{
				GetWorld()->GetTimerManager().ClearTimer(LoadRetry);
			}
		}), 0.5f, true, 0.2f);
		// Every few seconds: if this visitor's profile changed here, send them the new copy (their PC keeps it).
		GetWorld()->GetTimerManager().SetTimer(SyncTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			const APawn* Pawn = Cast<APawn>(GetOwner());
			if (!bProfileSent || !Pawn || Pawn->IsLocallyControlled())
			{
				return; // not synced yet, or the host's own crawler (already on this PC)
			}
			const FString Key = ProfileKey();
			if (DCCProfile::TakeDirty(Key))
			{
				Client_ReceiveProfile(DCCProfile::Export(Key));
			}
		}), 4.0f, true, 4.0f);
		// A guest's crawler (DCCSave): wait for the copy their PC brings, then send the host's copy home every 15 s.
		GetWorld()->GetTimerManager().SetTimer(CrawlerTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
			if (!Crawler || Crawler->IsLocallyControlled() || !Crawler->GetController())
			{
				return;
			}
			if (DCCSave::IsAwaitingGuest(Crawler))
			{
				if (++AwaitSeconds > 25)
				{
					DCCSave::GuestCopyTimedOut(Crawler);
				}
				return;
			}
			if (++CrawlerTicks >= 15)
			{
				CrawlerTicks = 0;
				FString Key;
				TArray<uint8> Packed;
				if (DCCSave::PackForGuest(Crawler, Key, Packed))
				{
					Client_ReceiveCrawler(Key, Packed);
				}
			}
		}), 1.0f, true, 1.0f);
	}
	else if (GetNetMode() == NM_Client)
	{
		// A visitor: first our own copy of our crawler (DCCSave), as soon as this pawn is ours.
		GetWorld()->GetTimerManager().SetTimer(CrawlerTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			const APawn* Pawn = Cast<APawn>(GetOwner());
			if (Pawn && Pawn->IsLocallyControlled())
			{
				const FString Key = DCCSession::GetJoinedCrawler().ToString();
				const FString Proof = DCCDm::IsDmKey(Key) ? DCCSession::GetSavedPasswordHash(FName(*Key)) : FString();
				const TArray<uint8> Packed = DCCSave::PackLocal(Key);
				Server_SyncCrawler(Proof, Packed);
				UE_LOG(LogTemp, Log, TEXT("[DCC Save] sent %s's copy to the host (%d bytes)."), *Key, Packed.Num());
				bCrawlerSent = true;
				GetWorld()->GetTimerManager().ClearTimer(CrawlerTimer);
			}
			else if (++CrawlerTicks > 60)
			{
				GetWorld()->GetTimerManager().ClearTimer(CrawlerTimer);
			}
		}), 0.5f, true, 0.3f);
		// Then, once our crawler has its name, carry our profile to the host (DCCProfile::MergeFromClient).
		GetWorld()->GetTimerManager().SetTimer(SyncTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			const APawn* Pawn = Cast<APawn>(GetOwner());
			if (bCrawlerSent && Pawn && Pawn->IsLocallyControlled() && Pawn->GetPlayerState() && !Pawn->GetPlayerState()->GetPlayerName().IsEmpty())
			{
				const FString Key = Pawn->GetPlayerState()->GetPlayerName();
				Server_SyncProfile(DCCProfile::Export(Key), DCCProfile::ExportBase(Key));
				UE_LOG(LogTemp, Log, TEXT("[DCC Profile] sent %s's profile to the host."), *Key);
				GetWorld()->GetTimerManager().ClearTimer(SyncTimer);
			}
			else if (++SyncAttempts > 60)
			{
				GetWorld()->GetTimerManager().ClearTimer(SyncTimer);
			}
		}), 0.5f, true, 0.5f);
	}
}

void UDCCWalletComponent::Server_SyncProfile_Implementation(const TArray<uint8>& Current, const TArray<uint8>& Base)
{
	const FString Key = ProfileKey();
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (Key.IsEmpty() || !Pawn || Pawn->IsLocallyControlled() || Current.Num() > 256 * 1024 || Base.Num() > 256 * 1024)
	{
		return;
	}
	// Zoe's profile is hers alone: only a connection that proved her password may send it (DCCDm).
	if (DCCDm::IsDmKey(Key) && !DCCDm::IsProven(Pawn->GetController()))
	{
		UE_LOG(LogTemp, Warning, TEXT("[DCC Dm] Ignored Zoe's profile from a guest without her password."));
		return;
	}
	FString Suspicion;
	if (DCCProfile::MergeFromClient(Key, Current, Base, &Suspicion))
	{
		if (!Suspicion.IsEmpty())
		{
			DCCIntegrity::Flag(Cast<ADCCCharacterBase>(GetOwner()), Suspicion);
		}
		PushToClients(Key); // tickets, items and the rest, now including what they earned away from this PC
		bProfileSent = true;
		DCCProfile::TakeDirty(Key);
		Client_ReceiveProfile(DCCProfile::Export(Key));
	}
}

void UDCCWalletComponent::Server_SyncCrawler_Implementation(const FString& DmProof, const TArray<uint8>& Packed)
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	if (!Crawler || Crawler->IsLocallyControlled() || Packed.Num() > 1024 * 1024)
	{
		return;
	}
	if (!DmProof.IsEmpty() && ProofTries++ < 2)
	{
		APlayerController* PC = Cast<APlayerController>(Crawler->GetController());
		if (PC && DCCDm::CheckDmHash(DmProof))
		{
			DCCDm::MarkRemoteProven(PC->Player);
			UE_LOG(LogTemp, Log, TEXT("[DCC Dm] Zoe proved her password from a guest PC."));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[DCC Dm] A guest sent a wrong password for Zoe."));
		}
	}
	DCCSave::ReceiveGuestCopy(Crawler, Packed);
}

void UDCCWalletComponent::Client_ReceiveCrawler_Implementation(const FString& Key, const TArray<uint8>& Packed)
{
	if (GetNetMode() == NM_Client)
	{
		DCCSave::AdoptFromHost(Key, Packed);
	}
}

void UDCCWalletComponent::Client_ReceiveProfile_Implementation(const TArray<uint8>& Merged)
{
	if (GetNetMode() == NM_Client)
	{
		DCCProfile::AdoptFromHost(Merged);
	}
}

void UDCCWalletComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (FLivePart& Live : LiveParts)
	{
		if (UStaticMeshComponent* Part = Live.Component.Get())
		{
			Part->DestroyComponent();
		}
	}
	LiveParts.Reset();
	Super::EndPlay(EndPlayReason);
}

FString UDCCWalletComponent::ProfileKey() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn && Pawn->IsPlayerControlled() ? DCCProfile::KeyFor(Pawn->GetPlayerState()) : FString();
}

FName UDCCWalletComponent::WornIn(FName Slot) const
{
	// Worn is now only for bodies dressed by hand (NPCs, the gear bench, the dev panel's skin preview), so it wins.
	if (const FDCCWornCosmetic* Found = Worn.FindByPredicate([Slot](const FDCCWornCosmetic& W) { return W.Slot == Slot; }))
	{
		return Found->Id;
	}
	// Everyone else wears Prize Counter pieces as equipment (2026-12-05). The gameplay hooks (the pack's climb, the
	// helmet lamp, the jetpack, the plates, the cape, the auras, damage-number skins) all ask through here.
	const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	return Crawler && Crawler->Equipment ? Crawler->Equipment->GetEquippedId(DCCCosmetics::EquipSlotFor(Slot)) : NAME_None;
}

namespace
{
	constexpr float MaintenancePullGrant = 20261128.f;

	int32 StoredFreePulls(const FString& Key)
	{
		return FMath::Max(0, FMath::RoundToInt(DCCProfile::GetForKey(Key, TEXT("Summon"), TEXT("FreePulls"), 0.f)));
	}

	void StoreFreePulls(const FString& Key, int32 Count)
	{
		DCCProfile::SetForKey(Key, TEXT("Summon"), TEXT("FreePulls"), float(FMath::Max(0, Count)));
	}
}

void UDCCWalletComponent::PushToClients(const FString& Key)
{
	Tickets = DCCProfile::GetTickets(Key);
	FreePulls = StoredFreePulls(Key);
	if (DCCProfile::GetForKey(Key, TEXT("Titles"), TEXT("OPEN MIC"), 0.0f) > 0.5f)
	{
		NameTitle = TEXT("OPEN MIC");
	}
	else if (DCCProfile::GetForKey(Key, TEXT("Titles"), TEXT("CHAMPION OF THE RING"), 0.0f) > 0.5f)
	{
		NameTitle = TEXT("CHAMPION OF THE RING");
	}
	Fame = FMath::RoundToInt(DCCProfile::GetForKey(Key, TEXT("Audience"), TEXT("Fame"), 0.0f));
	FameLevel = FMath::RoundToInt(DCCProfile::GetForKey(Key, TEXT("Audience"), TEXT("FameLevel"), 0.0f));
	GrantSuitIfEarned(Key);
	Owned = DCCProfile::GetCosmetics(Key);
	// What is worn is the equipment list now (2026-12-05); the profile's old "wearing" record is only read once, by
	// EnsureCounterPieces, to put on what a player had on before.
	Worn.Reset();
	OnRep_Worn(); // the server draws too
	RefreshTrophies();
	Scrap = DCCChopShop::GetScrap(Key);
	MineCredits = DCCChopShop::GetCredits(Key);
	ChopLevels.Reset();
	for (const DCCChopShop::FUpgrade& Upgrade : DCCChopShop::All())
	{
		ChopLevels.Add(uint8(DCCChopShop::GetLevel(Key, Upgrade.Id)));
	}
}

void UDCCWalletComponent::RefreshTrophies()
{
	const FString Key = ProfileKey();
	TrophyIds.Reset();
	TrophyCounts.Reset();
	if (Key.IsEmpty())
	{
		return;
	}
	for (const TPair<FName, int32>& Pair : DCCProfile::GetTrophies(Key))
	{
		TrophyIds.Add(Pair.Key);
		TrophyCounts.Add(Pair.Value);
	}
}

void UDCCWalletComponent::Server_SellTrophy_Implementation(FName ArtifactId)
{
	if (!DCCIntegrity::Allow(Cast<ADCCCharacterBase>(GetOwner()), TEXT("shop"), 5.0f, 10.0f))
	{
		return;
	}
	const FString Key = ProfileKey();
	int32 Value = 0;
	const TCHAR* Name = nullptr;
	if (const DCCClimbItems::FItem* Climb = DCCClimbItems::Find(ArtifactId))
	{
		if (Climb->Kind == DCCClimbItems::EKind::Artifact && Climb->SellValue > 0)
		{
			Value = Climb->SellValue;
			Name = Climb->Name;
		}
	}
	if (!Name)
	{
		if (const DCCRallyItems::FItem* Rally = DCCRallyItems::Find(ArtifactId))
		{
			if (Rally->Kind == DCCRallyItems::EKind::Seized && Rally->SellValue > 0)
			{
				Value = Rally->SellValue;
				Name = Rally->Name;
			}
		}
	}
	if (Key.IsEmpty() || !Name || !DCCProfile::TakeTrophy(Key, ArtifactId))
	{
		return;
	}
	Tickets = DCCProfile::AddTickets(Key, Value);
	RefreshTrophies();
	Client_Message(FString::Printf(TEXT("Sold %s for %d gold."), Name, Value), false);
}

void UDCCWalletComponent::LoadFromProfile()
{
	const FString Key = ProfileKey();
	if (Key.IsEmpty())
	{
		return;
	}
	LoadedKey = Key;
	FeatureVote = uint8(FMath::Clamp(DCCFeatureVote::VoteOf(Key), 0, 255));
	// One maintenance gift. Bump MaintenancePullGrant the next time everyone should get another ten.
	if (DCCProfile::GetForKey(Key, TEXT("Maint"), TEXT("FreePullGrant"), 0.f) + 0.5f < MaintenancePullGrant)
	{
		StoreFreePulls(Key, StoredFreePulls(Key) + 10);
		DCCProfile::SetForKey(Key, TEXT("Maint"), TEXT("FreePullGrant"), MaintenancePullGrant);
		Tell(TEXT("Maintenance: 10 free pulls at the tubes. They spend before gold."));
	}
	PushToClients(Key);
	// Once the crawler save is in (and not while a lane duel holds it), make sure bought counter pieces are there.
	PieceAttempts = 0;
	GetWorld()->GetTimerManager().SetTimer(PieceTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		// Copy the capture first: ClearTimer destroys this lambda mid-call, and the captured `this` with it. Using it
		// after the clear crashed every launch of 2026-12-07.1228 on load.
		UDCCWalletComponent* Self = this;
		const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(Self->GetOwner());
		if (Crawler && Crawler->bSaveLoaded && !Crawler->bSaveHeld)
		{
			Self->GetWorld()->GetTimerManager().ClearTimer(Self->PieceTimer);
			Self->EnsureCounterPieces();
		}
		else if (++Self->PieceAttempts > 120)
		{
			Self->GetWorld()->GetTimerManager().ClearTimer(Self->PieceTimer);
		}
	}), 0.5f, true, 0.5f);
}

void UDCCWalletComponent::Server_Spray_Implementation(FVector At, FVector Normal, FVector ViewDir, const TArray<uint8>& RGB)
{
	APawn* Crawler = Cast<APawn>(GetOwner());
	DCCSpray::ServerSpray(Crawler, Crawler ? Crawler->GetPlayerState() : nullptr, At, Normal, ViewDir, RGB);
}

void UDCCWalletComponent::Server_Boombox_Implementation(const FString& SongKey, const FString& Title)
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	if (!DCCIntegrity::Allow(Crawler, TEXT("boombox"), 1.0f, 3.0f))
	{
		return;
	}
	ADCCBoombox::ServerUse(Crawler, SongKey, Title);
}

void UDCCWalletComponent::Server_BoomboxChunk_Implementation(const FString& SongKey, int32 Offset, int32 Total, const TArray<uint8>& Data)
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	if (Data.Num() > DCCBoombox::ChunkBytes || !DCCIntegrity::Allow(Crawler, TEXT("boomboxchunk"), 8.0f, 16.0f))
	{
		return;
	}
	ADCCBoombox* Box = ADCCBoombox::FindFor(Crawler);
	if (Box && Box->SongKey == SongKey)
	{
		Box->ServerChunk(Offset, Total, Data);
	}
}

void UDCCWalletComponent::Server_BoomboxWant_Implementation(const FString& SongKey)
{
	if (!DCCIntegrity::Allow(Cast<ADCCCharacterBase>(GetOwner()), TEXT("boomboxwant"), 2.0f, 10.0f) || !GetWorld())
	{
		return;
	}
	for (TActorIterator<ADCCBoombox> It(GetWorld()); It; ++It)
	{
		if (It->SongKey == SongKey)
		{
			It->ServerWant(this);
			return;
		}
	}
}

void UDCCWalletComponent::Client_BoomboxChunk_Implementation(const FString& SongKey, int32 Offset, int32 Total, const TArray<uint8>& Data)
{
	DCCBoombox::ReceiveChunk(SongKey, Offset, Total, Data);
}

void UDCCWalletComponent::Server_Buy_Implementation(FName CosmeticId)
{
	// The boombox (DCCBoombox): bought like the spray can; the song is picked on the buyer's own PC first.
	if (CosmeticId == DCCBoombox::Id)
	{
		const FString BoxKey = ProfileKey();
		if (BoxKey.IsEmpty() || !DCCIntegrity::Allow(Cast<ADCCCharacterBase>(GetOwner()), TEXT("shop"), 5.0f, 10.0f))
		{
			return;
		}
		if (DCCProfile::GetCosmetics(BoxKey).Contains(CosmeticId))
		{
			Client_Message(TEXT("New song saved. Your boombox plays it while you wear it in the trinket slot."), false);
			ADCCBoombox::ServerUse(Cast<ADCCCharacterBase>(GetOwner()), FString(), FString()); // a trinket, if it went missing
			return;
		}
		if (!DCCProfile::SpendTickets(BoxKey, DCCBoombox::Price))
		{
			Client_Message(FString::Printf(TEXT("The boombox costs %d gold. You have %d."), DCCBoombox::Price, DCCProfile::GetTickets(BoxKey)), false);
			return;
		}
		Tickets = DCCProfile::GetTickets(BoxKey);
		DCCProfile::GrantCosmetic(BoxKey, CosmeticId);
		Owned = DCCProfile::GetCosmetics(BoxKey);
		Client_Message(TEXT("Bought a boombox. It is in your bag: wear it in the trinket slot and it plays your song. Only people near you hear it."), false);
		ADCCBoombox::ServerUse(Cast<ADCCCharacterBase>(GetOwner()), FString(), FString()); // the trinket, into the bag
		return;
	}
	if (!DCCIntegrity::Allow(Cast<ADCCCharacterBase>(GetOwner()), TEXT("shop"), 5.0f, 10.0f))
	{
		return;
	}
	const FString Key = ProfileKey();
	if (Key.IsEmpty())
	{
		return;
	}
	// The spray can (DCCSpray): owned on the profile like a cosmetic, but worn by nobody. The picture is picked on the
	// buyer's own PC before this is sent.
	if (CosmeticId == DCCSpray::CanId)
	{
		if (DCCProfile::GetCosmetics(Key).Contains(CosmeticId))
		{
			Client_Message(TEXT("New picture saved. Spray it from your belt: press its number, then click."), false);
			return;
		}
		if (!DCCProfile::SpendTickets(Key, DCCSpray::Price))
		{
			Client_Message(FString::Printf(TEXT("The spray can costs %d gold. You have %d."), DCCSpray::Price, DCCProfile::GetTickets(Key)), false);
			return;
		}
		Tickets = DCCProfile::GetTickets(Key);
		DCCProfile::GrantCosmetic(Key, CosmeticId);
		Owned = DCCProfile::GetCosmetics(Key);
		Client_Message(TEXT("Bought a spray can. It is on your belt: press its number, then click whatever you are looking at. From a truck, press Z."), false);
		return;
	}
	// Cillinan's potions (2026-12-03): tickets for a drink in the pack, as many as you like.
	if (const DCCCosmetics::FBoothWeapon* Potion = DCCCosmetics::CounterPotions().FindByPredicate(
		[CosmeticId](const DCCCosmetics::FBoothWeapon& Row) { return Row.Id == CosmeticId; }))
	{
		ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
		FDCCConsumableDef Def;
		if (!Crawler || !Crawler->Inventory || !Crawler->Inventory->FindConsumable(CosmeticId, Def))
		{
			Client_Message(FString::Printf(TEXT("%s is not on the shelf yet."), Potion->Name), false);
			return;
		}
		if (!DCCProfile::SpendTickets(Key, Potion->Price))
		{
			Client_Message(FString::Printf(TEXT("A %s costs %d gold. You have %d."), Potion->Name, Potion->Price, DCCProfile::GetTickets(Key)), false);
			return;
		}
		Tickets = DCCProfile::GetTickets(Key);
		Crawler->Inventory->AddConsumable(CosmeticId, 1);
		DCCSave::Save(Crawler);
		Client_Message(FString::Printf(TEXT("Bought a %s. It is in your pack: drink it from the belt."), Potion->Name), false);
		return;
	}
	if (const DCCCosmetics::FBoothWeapon* Gun = DCCCosmetics::BoothWeapons().FindByPredicate(
		[CosmeticId](const DCCCosmetics::FBoothWeapon& Row) { return Row.Id == CosmeticId; }))
	{
		ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
		if (!Crawler || !Crawler->Inventory || !Crawler->Equipment)
		{
			return;
		}
		auto OwnsIt = [Crawler, CosmeticId]()
		{
			if (Crawler->Equipment->GetEquippedId(EDCCEquipmentSlot::MainHand) == CosmeticId)
			{
				return true;
			}
			for (const FDCCInventoryItem& Row : Crawler->Inventory->Items)
			{
				if (Row.EquipmentItemId == CosmeticId)
				{
					return true;
				}
			}
			return false;
		};
		// These are ordinary weapons (2026-11-28). They used to equip on buy and live as a cosmetic,
		// which replaced whatever was in the hands and confused the bag. A gun already in the bag
		// or the hands is not charged again.
		if (OwnsIt())
		{
			Client_Message(FString::Printf(TEXT("The %s is already in your bag."), Gun->Name), false);
			return;
		}
		FDCCEquipmentDef Def;
		if (!Crawler->Equipment->FindItem(CosmeticId, Def))
		{
			Client_Message(FString::Printf(TEXT("%s is not on the shelf yet."), Gun->Name), false);
			return;
		}
		// An older buy marked it as a cosmetic and never put a bag row down. That one is owed.
		const bool bAlreadyPaid = DCCProfile::GetCosmetics(Key).Contains(CosmeticId);
		if (!bAlreadyPaid && !DCCProfile::SpendTickets(Key, Gun->Price))
		{
			Client_Message(FString::Printf(TEXT("%s costs %d gold. You have %d."), Gun->Name, Gun->Price, DCCProfile::GetTickets(Key)), false);
			return;
		}
		if (!bAlreadyPaid)
		{
			Tickets = DCCProfile::GetTickets(Key);
		}
		Crawler->Inventory->AddGearRecord(CosmeticId);
		DCCSave::Save(Crawler);
		Client_Message(bAlreadyPaid
			? FString::Printf(TEXT("The %s is in your bag. Equip it from the Character tab. Right mouse aims, left click shoots."), Gun->Name)
			: FString::Printf(TEXT("Bought %s. It's in your bag. Equip it from the Character tab. Right mouse aims, left click shoots."), Gun->Name), false);
		return;
	}
	// Everything else on the counter is an equipment piece (2026-12-05), bought with gold. The profile keeps the
	// receipt; the piece itself goes in the bag and straight on, like any gear.
	const DCCCosmetics::FItem* Item = DCCCosmetics::Find(CosmeticId);
	if (!Item)
	{
		return;
	}
	if (DCCProfile::GetCosmetics(Key).Contains(CosmeticId))
	{
		Server_Wear_Implementation(CosmeticId);
		return;
	}
	if (Item->Price < 0)
	{
		Client_Message(FString::Printf(TEXT("%s is not for sale. %s"), Item->Name, Item->Blurb), false);
		return;
	}
	ADCCCharacterBase* Buyer = Cast<ADCCCharacterBase>(GetOwner());
	if (!Buyer || !Buyer->Inventory || !Buyer->Equipment)
	{
		return;
	}
	if (!DCCProfile::SpendTickets(Key, Item->Price))
	{
		Client_Message(FString::Printf(TEXT("%s costs %d gold. You have %d."), Item->Name, Item->Price, DCCProfile::GetTickets(Key)), false);
		return;
	}
	DCCProfile::GrantCosmetic(Key, CosmeticId);
	Buyer->Inventory->AddGearRecord(CosmeticId);
	WearPiece(CosmeticId); // bought it, so put it on
	DCCSave::Save(Buyer);
	PushToClients(Key);
	Client_Message(FString::Printf(TEXT("Bought %s. You're wearing it (%s slot, on the Character tab)."), Item->Name,
		*DCCCosmetics::SlotLabel(Item->Slot)), false);
}

bool UDCCWalletComponent::WearPiece(FName Id)
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	if (!Crawler || !Crawler->HasAuthority() || !Crawler->Inventory || !Crawler->Equipment || !DCCCosmetics::Find(Id))
	{
		return false;
	}
	for (int32 Slot = 0; Slot < int32(EDCCEquipmentSlot::MAX); ++Slot)
	{
		if (Crawler->Equipment->GetEquippedId(EDCCEquipmentSlot(Slot)) == Id)
		{
			return true; // already on
		}
	}
	int32 At = Crawler->Inventory->Items.IndexOfByPredicate([Id](const FDCCInventoryItem& Row) { return Row.EquipmentItemId == Id; });
	if (At == INDEX_NONE)
	{
		// Bought, but this crawler's save has no copy (an older buy, or it was dropped): the receipt brings it back.
		Crawler->Inventory->AddGearRecord(Id);
		At = Crawler->Inventory->Items.IndexOfByPredicate([Id](const FDCCInventoryItem& Row) { return Row.EquipmentItemId == Id; });
	}
	// EquipItem takes it out of the bag; whatever held the slot (a helmet, another hat) goes back in.
	return At != INDEX_NONE && Crawler->Inventory->EquipItem(At);
}

void UDCCWalletComponent::Server_Wear_Implementation(FName CosmeticId)
{
	const FString Key = ProfileKey();
	const DCCCosmetics::FItem* Item = DCCCosmetics::Find(CosmeticId);
	if (Key.IsEmpty() || !Item || !DCCProfile::GetCosmetics(Key).Contains(CosmeticId))
	{
		return;
	}
	if (!WearPiece(CosmeticId))
	{
		Client_Message(FString::Printf(TEXT("Could not put on %s."), Item->Name), false);
		return;
	}
	if (ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner()))
	{
		DCCSave::Save(Crawler);
	}
	PushToClients(Key);
	Client_Message(FString::Printf(TEXT("Wearing %s."), Item->Name), false);
}

void UDCCWalletComponent::OnGearChanged(UDCCEquipmentComponent* Changed)
{
	RebuildVisuals();
}

void UDCCWalletComponent::EnsureCounterPieces()
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	const FString Key = ProfileKey();
	if (!Crawler || !Crawler->HasAuthority() || Key.IsEmpty() || !Crawler->Inventory || !Crawler->Equipment)
	{
		return;
	}
	// Old tickets become gold, one for one (Zoe, 2026-12-05: "remove tickets").
	const int32 Converted = DCCProfile::ConvertTicketsToGold(Key);
	if (Converted > 0)
	{
		Tell(FString::Printf(TEXT("Tickets are gone. Your %d tickets are now %d gold."), Converted, Converted));
	}
	// Every piece this player bought is on the body or in the bag. Older buys lived only on the profile.
	const TMap<FName, FName> WasWearing = DCCProfile::GetWearing(Key);
	TArray<FString> Moved;
	for (const FName& Id : DCCProfile::GetCosmetics(Key))
	{
		const DCCCosmetics::FItem* Item = DCCCosmetics::Find(Id);
		if (!Item)
		{
			continue; // the spray can, booth guns: not catalogue pieces
		}
		bool bHas = Crawler->Inventory->Items.ContainsByPredicate([Id](const FDCCInventoryItem& Row) { return Row.EquipmentItemId == Id; });
		for (int32 Slot = 0; !bHas && Slot < int32(EDCCEquipmentSlot::MAX); ++Slot)
		{
			bHas = Crawler->Equipment->GetEquippedId(EDCCEquipmentSlot(Slot)) == Id;
		}
		if (bHas)
		{
			continue;
		}
		Crawler->Inventory->AddGearRecord(Id);
		Moved.Add(Item->Name);
		// It was on before the move: put it on again, unless that slot already holds something.
		if (WasWearing.FindRef(Item->Slot) == Id && Crawler->Equipment->GetEquippedId(DCCCosmetics::EquipSlotFor(Item->Slot)).IsNone())
		{
			WearPiece(Id);
		}
	}
	if (!Moved.IsEmpty())
	{
		DCCSave::Save(Crawler);
		Tell(FString::Printf(TEXT("Prize Counter items are gear now. In your bag or on you: %s. Wear them from the Character tab."),
			*FString::Join(Moved, TEXT(", "))));
	}
	Tickets = DCCProfile::GetTickets(Key);
}

void UDCCWalletComponent::Server_TakeOff_Implementation(FName Slot)
{
	const FString Key = ProfileKey();
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	if (Key.IsEmpty() || !Crawler || !Crawler->Equipment)
	{
		return;
	}
	// Into the bag, like taking off any gear.
	if (Crawler->Equipment->Unequip(DCCCosmetics::EquipSlotFor(Slot)))
	{
		DCCSave::Save(Crawler);
	}
	PushToClients(Key);
	Client_Message(FString::Printf(TEXT("Took off your %s. It is in your bag."), *DCCCosmetics::SlotLabel(Slot).ToLower()), false);
}

void UDCCWalletComponent::Server_SetMineLamp_Implementation(bool bOn)
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerState* State = Pawn ? Pawn->GetPlayerState() : nullptr;
	if (!State)
	{
		return;
	}
	for (TActorIterator<ADCCArcadeHaunt> It(GetWorld()); It; ++It)
	{
		It->SetLamp(State->GetPlayerName(), bOn);
	}
	Client_Message(bOn ? TEXT("Lamp on.") : TEXT("Lamp off. Walk carefully."), true);
}

void UDCCWalletComponent::Server_SetPetCarried_Implementation(bool bCarried)
{
	if (!DCCIntegrity::Allow(GetOwner(), TEXT("PetCarrier"), 0.5f, 4.0f))
	{
		return;
	}
	const FString Key = ProfileKey();
	if (Key.IsEmpty() || !DCCPets::Has(Key, DCCPets::Zophie))
	{
		return;
	}
	DCCPets::SetCarried(Key, DCCPets::Zophie, bCarried);
	PetFlags = PetHasZophie | (bCarried ? PetZophieCarried : 0);
	DCCPets::Refresh(GetWorld());
	Tell(bCarried ? TEXT("Lil' Zophie curls up in her carrier for a nap.") : TEXT("Lil' Zophie hops out of her carrier and pads after you."));
}

void UDCCWalletComponent::Server_FeatureVote_Implementation(uint8 Choice)
{
	if (!DCCIntegrity::Allow(GetOwner(), TEXT("FeatureVote"), 0.5f, 3.0f))
	{
		return;
	}
	DCCFeatureVote::ServerCast(Cast<ADCCCharacterBase>(GetOwner()), this, ProfileKey(), Choice);
}

void UDCCWalletComponent::Server_ArcadeVote_Implementation(bool bPlayAgain)
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC)
	{
		return;
	}
	for (TActorIterator<ADCCArcadeArena> It(GetWorld()); It; ++It)
	{
		It->CastVote(PC, bPlayAgain);
	}
}

void UDCCWalletComponent::AwardTickets(APlayerState* PlayerState, int32 Amount, const FString& Why)
{
	const FString Key = DCCProfile::KeyFor(PlayerState);
	if (Key.IsEmpty() || Amount <= 0)
	{
		return;
	}
	const int32 Balance = DCCProfile::AddTickets(Key, Amount);
	const FString Line = FString::Printf(TEXT("+%d gold: %s"), Amount, *Why);
	if (APawn* Pawn = PlayerState->GetPawn())
	{
		if (UDCCWalletComponent* Wallet = Pawn->FindComponentByClass<UDCCWalletComponent>())
		{
			Wallet->Tickets = Balance;
			Wallet->Client_Message(Line, true);
		}
		else if (ADCCRover* Rover = Cast<ADCCRover>(Pawn))
		{
			// Seated: the crawler is unpossessed, so a wallet RPC on them never arrives.
			// The car is what the driver is possessing.
			if (Rover->Driver && Rover->Driver->Wallet)
			{
				Rover->Driver->Wallet->Tickets = Balance;
			}
			Rover->Client_RallyNote(Line);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Gold] %s +%d (%s) = %d"), *Key, Amount, *Why, Balance);
}

void UDCCWalletComponent::Client_PlayMovie_Implementation(const FString& Name)
{
	ADCCMoviePlayer::Play(GetWorld(), Name);
}

void UDCCWalletComponent::Client_Message_Implementation(const FString& Message, bool bNotice)
{
	ShopMessage = Message;
	if (const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner()))
	{
		Crawler->ShowLocalNotice(FText::FromString(Message));
	}
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------

void UDCCWalletComponent::OnRep_Worn()
{
	RebuildVisuals();
}

void UDCCWalletComponent::ApplyOutfit(const TArray<FName>& CosmeticIds)
{
	Worn.Reset();
	for (const FName& Id : CosmeticIds)
	{
		if (const DCCCosmetics::FItem* Item = DCCCosmetics::Find(Id))
		{
			Worn.Add({ Item->Slot, Id });
		}
	}
	RebuildVisuals();
}

bool UDCCWalletComponent::GrantSuitIfEarned(const FString& Key)
{
	// Hiss's quest (2026-12-04): reach Fame SuitFame and the Boythrob outfit is yours. Granted, not worn: the shop's
	// Outfit tile and Hiss both say so.
	if (Key.IsEmpty() || !GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}
	const int32 SavedFame = FMath::RoundToInt(DCCProfile::GetForKey(Key, TEXT("Audience"), TEXT("FameLevel"), 0.0f));
	if (SavedFame >= 10)
	{
		GrantSkin(DCCCosmetics::ScottKenLook); // Scott only (GrantSkin checks): a fan favourite at Fame 10
	}
	if (DCCProfile::GetCosmetics(Key).Contains(DCCCosmetics::BoythrobLook) || SavedFame < DCCCosmetics::SuitFame)
	{
		return false;
	}
	DCCProfile::GrantCosmetic(Key, DCCCosmetics::BoythrobLook);
	Owned = DCCProfile::GetCosmetics(Key);
	if (const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner()); Crawler && Crawler->bSaveLoaded && !Crawler->bSaveHeld)
	{
		EnsureCounterPieces(); // into the bag now
	}
	Client_Message(FString::Printf(TEXT("FAME %d. Hiss kept his word: the Boythrob outfit is yours. Put it on from the Tab menu's SKINS page."), DCCCosmetics::SuitFame), false);
	return true;
}

bool UDCCWalletComponent::GrantSkin(FName SkinId)
{
	const FString Key = ProfileKey();
	const DCCCosmetics::FSkinInfo* Skin = DCCCosmetics::FindSkin(SkinId);
	const DCCCosmetics::FItem* Item = DCCCosmetics::Find(SkinId);
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const FString Name = Pawn && Pawn->GetPlayerState() ? Pawn->GetPlayerState()->GetPlayerName() : FString();
	if (Key.IsEmpty() || !Skin || !Item || !GetOwner()->HasAuthority() || !DCCCosmetics::SkinFor(*Skin, Name)
		|| DCCProfile::GetCosmetics(Key).Contains(SkinId))
	{
		return false;
	}
	DCCProfile::GrantCosmetic(Key, SkinId);
	Owned = DCCProfile::GetCosmetics(Key);
	if (const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner()); Crawler && Crawler->bSaveLoaded && !Crawler->bSaveHeld)
	{
		EnsureCounterPieces();
	}
	Client_Message(FString::Printf(TEXT("NEW SKIN: %s. Put it on from the Tab menu's SKINS page."), Item->Name), false);
	UE_LOG(LogTemp, Log, TEXT("[DCC Skins] %s earned %s"), *Key, *SkinId.ToString());
	return true;
}

USkeletalMesh* UDCCWalletComponent::LookMesh(FName LookId) const
{
	// Every skin's body (DCCCosmetics::Skins); the Boythrob outfit is each band member's own.
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const FString Name = Pawn && Pawn->GetPlayerState() ? Pawn->GetPlayerState()->GetPlayerName() : FString();
	const FString Path = DCCCosmetics::SkinMeshPath(LookId, Name);
	return Path.IsEmpty() ? nullptr : LoadObject<USkeletalMesh>(nullptr, *Path);
}

void UDCCWalletComponent::ApplyLook()
{
	ACharacter* Body = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Mesh = Body ? Body->GetMesh() : nullptr;
	if (!Mesh)
	{
		return;
	}
	const FName LookId = DCCCosmetics::Find(WornIn(DCCCosmetics::Look)) ? WornIn(DCCCosmetics::Look) : NAME_None;
	USkeletalMesh* Want = LookId.IsNone() ? nullptr : LookMesh(LookId);
	if (Want)
	{
		if (Mesh->GetSkeletalMeshAsset() != Want)
		{
			if (Mesh->GetSkeletalMeshAsset() != LookSwapped.Get())
			{
				OwnMesh = Mesh->GetSkeletalMeshAsset(); // the crawler's own body (or a new one set since), to put back
			}
			Mesh->SetSkeletalMeshAsset(Want);
			DCCRetarget::EnsureForMesh(Mesh);
		}
		LookSwapped = Want;
	}
	else if (LookSwapped.IsValid())
	{
		if (Mesh->GetSkeletalMeshAsset() == LookSwapped.Get() && OwnMesh.IsValid())
		{
			Mesh->SetSkeletalMeshAsset(OwnMesh.Get());
			DCCRetarget::EnsureForMesh(Mesh);
		}
		LookSwapped = nullptr;
	}
}

void UDCCWalletComponent::RebuildVisuals()
{
	ApplyLook();
	for (FLivePart& Live : LiveParts)
	{
		if (UStaticMeshComponent* Part = Live.Component.Get())
		{
			Part->DestroyComponent();
		}
	}
	LiveParts.Reset();

	AActor* Owner = GetOwner();
	if (!Owner || (GetWorld() && GetWorld()->GetNetMode() == NM_DedicatedServer))
	{
		return;
	}

	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	// What to draw: bodies dressed by hand (Worn), then the counter pieces in the equipment slots, one per slot.
	TArray<FDCCWornCosmetic> Drawn = Worn;
	if (const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(Owner); Crawler && Crawler->Equipment)
	{
		for (const FDCCEquippedItem& Gear : Crawler->Equipment->Equipped)
		{
			const DCCCosmetics::FItem* Piece = DCCCosmetics::Find(Gear.ItemId);
			if (Piece && !Drawn.ContainsByPredicate([Piece](const FDCCWornCosmetic& W) { return W.Slot == Piece->Slot; }))
			{
				Drawn.Add({ Piece->Slot, Gear.ItemId });
			}
		}
	}
	for (const FDCCWornCosmetic& Entry : Drawn)
	{
		const DCCCosmetics::FItem* Item = DCCCosmetics::Find(Entry.Id);
		if (!Item)
		{
			continue;
		}
		for (const DCCCosmetics::FPart& Part : Item->Parts)
		{
			UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(Owner);
			Component->SetStaticMesh(ShapeMesh(Part.Shape));
			Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Component->SetCastShadow(false);
			Component->SetGenerateOverlapEvents(false);
			Component->SetUsingAbsoluteLocation(true);
			Component->SetUsingAbsoluteRotation(true);
			Component->SetUsingAbsoluteScale(true);
			Component->SetupAttachment(Owner->GetRootComponent());
			Component->RegisterComponent();
			Component->SetWorldScale3D(Part.Size / 100.0f);
			if (Base)
			{
				UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, Component);
				Mid->SetVectorParameterValue(TEXT("Color"), Part.Colour);
				Mid->SetVectorParameterValue(TEXT("BaseColor"), Part.Colour);
				Component->SetMaterial(0, Mid);
			}
			LiveParts.Add({ Component, Part, Item->Anchor, Item->Slot == DCCCosmetics::Aura, FName(*(FString(TEXT("Cosmetic.")) + Entry.Id.ToString())) });
		}
	}
	// A worn look keeps ticking: something else (a respawn, the crawler's own look) may put the old body back.
	SetComponentTickEnabled(!LiveParts.IsEmpty() || LookSwapped.IsValid());
	UpdateVisuals();
}

void UDCCWalletComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (LookSwapped.IsValid())
	{
		ApplyLook();
	}
	UpdateVisuals();
}

bool UDCCWalletComponent::BountyDone(FName Id) const
{
	const int32 i = DCCBounties::All().IndexOfByPredicate([Id](const DCCBounties::FBounty& B) { return B.Id == Id; });
	return i != INDEX_NONE && (BountiesDone & (1 << i)) != 0;
}

bool UDCCWalletComponent::BountyPaid(FName Id) const
{
	const int32 i = DCCBounties::All().IndexOfByPredicate([Id](const DCCBounties::FBounty& B) { return B.Id == Id; });
	return i != INDEX_NONE && (BountiesPaid & (1 << i)) != 0;
}

void UDCCWalletComponent::RefreshBounties()
{
	const FString Key = ProfileKey();
	if (Key.IsEmpty())
	{
		return;
	}
	Tickets = DCCProfile::GetTickets(Key); // the gold balance, for the HUD and the counter (gold moves everywhere)
	// Shipped voice lines (DCCVoiceCredits above). A visitor only once their profile has merged here, so the payment
	// cannot be overwritten by the copy their PC brings.
	if (const APawn* Pawn = Cast<APawn>(GetOwner()); Pawn && (Pawn->IsLocallyControlled() || bProfileSent))
	{
		DCCVoiceCredits::PayOut(Pawn->GetPlayerState(), Key);
	}
	int32 Done = 0, Paid = 0;
	const TArray<DCCBounties::FBounty>& All = DCCBounties::All();
	for (int32 i = 0; i < All.Num() && i < 31; ++i)
	{
		if (DCCBounties::IsDone(Key, All[i].Id)) { Done |= 1 << i; }
		if (DCCBounties::IsPaid(Key, All[i].Id)) { Paid |= 1 << i; }
	}
	// Tell them the moment one finishes (not on the first read, or every join would announce old ones).
	if (bBountiesRead)
	{
		const int32 New = Done & ~BountiesDone & ~Paid;
		for (int32 i = 0; i < All.Num() && i < 31; ++i)
		{
			if (New & (1 << i))
			{
				Tell(FString::Printf(TEXT("Bounty done: %s (+%d gold). Claim it at the Prize Counter, BOUNTIES tab."), All[i].Name, All[i].Reward));
				if (ADCCCharacterBase* Owner = Cast<ADCCCharacterBase>(GetOwner()))
				{
					Owner->ReactTo(DCCReactions::MomentWin, false);
				}
			}
		}
	}
	bBountiesRead = true;
	BountiesDone = Done;
	BountiesPaid = Paid;
}

void UDCCWalletComponent::Server_ClaimBounty_Implementation(FName BountyId)
{
	if (!DCCIntegrity::Allow(Cast<ADCCCharacterBase>(GetOwner()), TEXT("shop"), 5.0f, 10.0f))
	{
		return;
	}
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (Pawn && DCCBounties::Claim(Pawn->GetPlayerState(), BountyId))
	{
		Tickets = DCCProfile::GetTickets(ProfileKey());
		RefreshBounties();
	}
}

void UDCCWalletComponent::UpdateVisuals()
{
	const AActor* Owner = GetOwner();
	if (!Owner || LiveParts.IsEmpty())
	{
		return;
	}

	// Anchors follow the bones (so a hat bobs with the head), but every part is
	// placed in the character's own facing, never the bone's: the Meshy bodies'
	// bones all point different ways.
	const USkeletalMeshComponent* Mesh = Owner->FindComponentByClass<USkeletalMeshComponent>();
	const FVector Root = Owner->GetActorLocation();
	auto SocketOr = [Mesh](FName Socket, const FVector& Fallback)
	{
		return Mesh && Mesh->DoesSocketExist(Socket) ? Mesh->GetSocketLocation(Socket) : Fallback;
	};
	// How far the head (and upper back) have turned from their rest pose, in
	// world space (2026-11-13: the crown used to stay level while the head turned).
	// A delta from rest rather than the bone's own rotation, because each Meshy
	// body's bones point a different way at rest.
	const USkeletalMesh* RestAsset = Mesh ? Mesh->GetSkeletalMeshAsset() : nullptr;
	if (RestAsset != RefAsset.Get())
	{
		RefAsset = RestAsset;
		HeadBone = Mesh ? Mesh->GetSocketBoneName(TEXT("headSocket")) : NAME_None;
		BackBone = Mesh ? Mesh->GetSocketBoneName(TEXT("spine_03Socket")) : NAME_None;
		RefHead = RefBack = FQuat::Identity;
		if (RestAsset)
		{
			const FReferenceSkeleton& Ref = RestAsset->GetRefSkeleton();
			const int32 H = Ref.FindBoneIndex(HeadBone), B = Ref.FindBoneIndex(BackBone);
			if (H != INDEX_NONE) { RefHead = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, H).GetRotation(); }
			if (B != INDEX_NONE) { RefBack = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, B).GetRotation(); }
		}
	}
	auto TurnedFromRest = [Mesh](FName Bone, const FQuat& Rest) -> FQuat
	{
		if (!Mesh || Bone.IsNone() || Mesh->GetBoneIndex(Bone) == INDEX_NONE)
		{
			return FQuat::Identity;
		}
		const FQuat Now = Mesh->GetSocketTransform(Bone, RTS_Component).GetRotation();
		const FQuat Component = Mesh->GetComponentQuat();
		return Component * (Now * Rest.Inverse()) * Component.Inverse();
	};
	const FQuat HeadTurn = TurnedFromRest(HeadBone, RefHead);
	const FQuat BackTurn = TurnedFromRest(BackBone, RefBack);
	const FVector HeadTop = SocketOr(TEXT("headSocket"), Root + FVector(0, 0, 70)) + HeadTurn.RotateVector(FVector(0, 0, 18));
	const FVector UpperBack = SocketOr(TEXT("spine_03Socket"), Root + FVector(0, 0, 40));
	const FRotator Facing(0.0f, Owner->GetActorRotation().Yaw, 0.0f);
	const FQuat FacingQuat(Facing);
	const float Spin = GetWorld() ? static_cast<float>(GetWorld()->GetTimeSeconds()) * 70.0f : 0.0f;
	const USkeletalMesh* BodyAsset = Mesh ? Mesh->GetSkeletalMeshAsset() : nullptr;
	const FString BodyPath = BodyAsset ? BodyAsset->GetPathName() : FString();

	for (const FLivePart& Live : LiveParts)
	{
		UStaticMeshComponent* Component = Live.Component.Get();
		if (!Component)
		{
			continue;
		}
		FVector Offset = Live.Part.Offset;
		if (Live.bSpins)
		{
			Offset = FRotator(0.0f, Spin, 0.0f).RotateVector(Offset);
		}
		const bool bHead = Live.Anchor == DCCCosmetics::EAnchor::HeadTop;
		const FVector Anchor = bHead ? HeadTop : UpperBack;
		// Auras circle the body and stay level; everything else turns with its bone.
		const FQuat Turn = Live.bSpins ? FQuat::Identity : (bHead ? HeadTurn : BackTurn);

		// The gear bench's nudge for this item (this body first, then every body):
		// moves, turns and scales the whole item about its anchor, in the character's facing.
		DCCBench::FNudge Nudge;
		DCCBench::FindGrip(BodyPath, Live.BenchKey, Nudge);
		const FQuat NudgeQuat(Nudge.Rotation);
		const FVector Local = Nudge.Location + NudgeQuat.RotateVector(Offset * Nudge.Scale);
		Component->SetWorldScale3D(Live.Part.Size / 100.0f * Nudge.Scale);
		Component->SetWorldLocationAndRotation(Anchor + Turn.RotateVector(FacingQuat.RotateVector(Local)), Turn * FacingQuat * NudgeQuat * FQuat(Live.Part.Rotation));
	}
}

// ---------------------------------------------------------------------------
// The Chop Shop and the crawler password (2026-11-14)
// ---------------------------------------------------------------------------

int32 UDCCWalletComponent::ChopLevel(FName UpgradeId) const
{
	const TArray<DCCChopShop::FUpgrade>& All = DCCChopShop::All();
	for (int32 i = 0; i < All.Num(); ++i)
	{
		if (All[i].Id == UpgradeId)
		{
			return ChopLevels.IsValidIndex(i) ? ChopLevels[i] : 0;
		}
	}
	return 0;
}

void UDCCWalletComponent::Server_BuyChop_Implementation(FName UpgradeId)
{
	if (!DCCIntegrity::Allow(Cast<ADCCCharacterBase>(GetOwner()), TEXT("shop"), 5.0f, 10.0f))
	{
		return;
	}
	const FString Key = ProfileKey();
	if (Key.IsEmpty())
	{
		return;
	}
	FString Message;
	DCCChopShop::BuyNext(Key, UpgradeId, Message);
	PushToClients(Key);
	if (!Message.IsEmpty())
	{
		Client_Message(Message, false);
	}
}

void UDCCWalletComponent::AwardCredits(APlayerState* PlayerState, int32 Amount, const FString& Why)
{
	const FString Key = DCCProfile::KeyFor(PlayerState);
	if (Key.IsEmpty() || Amount <= 0)
	{
		return;
	}
	const int32 Balance = DCCChopShop::AddCredits(Key, Amount);
	if (APawn* Pawn = PlayerState->GetPawn())
	{
		if (UDCCWalletComponent* Wallet = Pawn->FindComponentByClass<UDCCWalletComponent>())
		{
			Wallet->MineCredits = Balance;
			Wallet->Client_Message(FString::Printf(TEXT("+%d credits: %s"), Amount, *Why), true);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Credits] %s +%d (%s) = %d"), *Key, Amount, *Why, Balance);
}

void UDCCWalletComponent::Server_ThrowLightstick_Implementation(FVector Eye, FVector Dir)
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerState* State = Pawn ? Pawn->GetPlayerState() : nullptr;
	if (!State)
	{
		return;
	}
	for (TActorIterator<ADCCArcadeHaunt> It(GetWorld()); It; ++It)
	{
		It->ThrowLightstick(State->GetPlayerName(), Eye, Dir.GetSafeNormal());
	}
}

void UDCCWalletComponent::AwardScrap(APlayerState* PlayerState, int32 Amount, const FString& Why)
{
	const FString Key = DCCProfile::KeyFor(PlayerState);
	if (Key.IsEmpty() || Amount <= 0)
	{
		return;
	}
	const int32 Balance = DCCChopShop::AddScrap(Key, Amount);
	const FString Line = FString::Printf(TEXT("+%d scrap: %s"), Amount, *Why);
	if (APawn* Pawn = PlayerState->GetPawn())
	{
		if (UDCCWalletComponent* Wallet = Pawn->FindComponentByClass<UDCCWalletComponent>())
		{
			Wallet->Scrap = Balance;
			Wallet->Client_Message(Line, true);
		}
		else if (ADCCRover* Rover = Cast<ADCCRover>(Pawn))
		{
			// Seated: the crawler is unpossessed, so the note goes through the car (see AwardTickets).
			if (Rover->Driver && Rover->Driver->Wallet)
			{
				Rover->Driver->Wallet->Scrap = Balance;
			}
			Rover->Client_RallyNote(Line);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Scrap] %s +%d (%s) = %d"), *Key, Amount, *Why, Balance);
}

void UDCCWalletComponent::Server_ChangePassword_Implementation(const FString& OldHash, const FString& NewHash)
{
	const FString Key = ProfileKey();
	const bool bChanged = !Key.IsEmpty() && DCCProfile::ChangePassword(Key, OldHash, NewHash);
	UE_LOG(LogTemp, Log, TEXT("[DCC Crawlers] password change for %s: %s"), *Key, bChanged ? TEXT("done") : TEXT("refused"));
	Client_PasswordResult(bChanged, bChanged ? NewHash : FString());
}

void UDCCWalletComponent::Client_PasswordResult_Implementation(bool bChanged, const FString& NewHash)
{
	bPasswordChanged = bChanged;
	PasswordMessage = bChanged ? TEXT("Password changed. This PC will remember it.") : TEXT("That is not your current password.");
	if (bChanged)
	{
		// What this PC sends the host from now on.
		DCCSession::SavePasswordHash(DCCSession::GetPreferredCrawler(), NewHash);
	}
}

void UDCCWalletComponent::Server_BuySupply_Implementation(FName ItemId)
{
	if (!DCCIntegrity::Allow(Cast<ADCCCharacterBase>(GetOwner()), TEXT("shop"), 5.0f, 10.0f))
	{
		return;
	}
	const FString Key = ProfileKey();
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	const DCCClimbItems::FItem* Item = DCCClimbItems::Find(ItemId);
	const int32 Price = DCCClimbItems::SupplyPrice(ItemId);
	ADCCArcadeClimb* Climb = nullptr;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ADCCArcadeClimb> It(World); It; ++It) { Climb = *It; break; }
	}
	if (Key.IsEmpty() || !Crawler || !Item || Price <= 0)
	{
		return;
	}
	if (!Climb)
	{
		Client_Message(TEXT("The Trading Post is in Fort Tiner, in a Fourteener round."), true);
		return;
	}
	if (!Climb->IsAtTradingPost(Crawler->GetActorLocation()))
	{
		Client_Message(TEXT("Walk back to the Trading Post in Fort Tiner to buy."), true);
		return;
	}
	if (!DCCProfile::SpendTickets(Key, Price))
	{
		Client_Message(FString::Printf(TEXT("%s is %d gold. Not enough."), Item->Name, Price), true);
		return;
	}
	Tickets = DCCProfile::GetTickets(Key);
	Climb->GiveItem(Crawler, ItemId, true);
	Client_Message(FString::Printf(TEXT("Bought: %s (-%d gold). %s"), Item->Name, Price, Item->Blurb), false);
}

void UDCCWalletComponent::Server_CageVote_Implementation(bool bUp)
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	for (TActorIterator<ADCCArcadeHaunt> It(GetWorld()); It; ++It)
	{
		It->VoteCageUp(PC, bUp);
		break;
	}
}

void UDCCWalletComponent::Server_RiftBuy_Implementation(uint8 Index)
{
	if (ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner()))
	{
		for (TActorIterator<ADCCRiftDuel> It(GetWorld()); It; ++It)
		{
			It->Buy(Crawler, Index);
			break;
		}
	}
}

void UDCCWalletComponent::Server_MineTalk_Implementation(uint8 Choice)
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	if (!Crawler || Choice > 2)
	{
		return;
	}
	for (TActorIterator<ADCCArcadeClimb> It(GetWorld()); It; ++It)
	{
		It->MineTalk(Crawler, Choice);
		break;
	}
}

void UDCCWalletComponent::Server_TownTalk_Implementation(ADCCFortTinerNPC* Who, uint8 Choice)
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	if (!Crawler || !Who || (Choice != 1 && Choice != 2) || !DCCIntegrity::Allow(Crawler, TEXT("TownTalk"), 2.0f, 4.0f))
	{
		return;
	}
	for (TActorIterator<ADCCArcadeClimb> It(GetWorld()); It; ++It)
	{
		It->TownTalk(Crawler, Who, Choice);
		break;
	}
}

void UDCCWalletComponent::Client_OpenMineTalk_Implementation(int32 Gate)
{
	MineTalkGate = Gate;
}

void UDCCWalletComponent::Server_PrimetimeAnswer_Implementation(uint8 Answer)
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	for (TActorIterator<ADCCArcadeHaunt> It(GetWorld()); It; ++It)
	{
		It->AnswerCouch(PC, Answer);
		break;
	}
}

void UDCCWalletComponent::Client_OfferStarterKit_Implementation()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		Hud->OpenStarterKit();
	}
}

void UDCCWalletComponent::Server_ChooseStarterKit_Implementation(int32 Index)
{
	DCCStarterKits::Grant(Cast<ADCCCharacterBase>(GetOwner()), Index);
}

void UDCCWalletComponent::Server_Grapple_Implementation()
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	for (TActorIterator<ADCCArcadeClimb> It(GetWorld()); It && Crawler; ++It)
	{
		It->BeltGrapple(Crawler);
		return;
	}
}

void UDCCWalletComponent::Client_GrappleThrown_Implementation(float Seconds)
{
	GrappleReadyLocal = GetWorld() ? GetWorld()->GetTimeSeconds() + Seconds : 0.0f;
}

// ---- The summoning tubes (2026-11-17, Arcade/DCCSummons.h) ----------------------------------------------------------

void UDCCWalletComponent::Server_Summon_Implementation(uint8 Tube)
{
	if (!DCCIntegrity::Allow(Cast<ADCCCharacterBase>(GetOwner()), TEXT("summon"), 1.0f, 3.0f))
	{
		return;
	}
	DoSummon(Tube, false);
}

void UDCCWalletComponent::DoSummon(uint8 Tube, bool bFree)
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	UWorld* World = GetWorld();
	if (!Crawler || !World || !Crawler->IsAlive())
	{
		return;
	}
	ADCCArcadeLobby* Lobby = nullptr;
	for (TActorIterator<ADCCArcadeLobby> It(World); It; ++It) { Lobby = *It; break; }
	if (!Lobby || Tube >= ADCCArcadeLobby::TubeCount || (!bFree && Lobby->PodiumNear(Crawler->GetActorLocation()) != int32(Tube)))
	{
		return; // only at that tube's podium
	}
	const FString Key = DCCProfile::KeyFor(Crawler->GetPlayerState());
	TArray<DCCSummons::FSummon>& Mine = DCCSummons::Party().FindOrAdd(Key);
	if (Mine.Num() >= DCCSummons::MaxAllies)
	{
		Client_Message(FString::Printf(TEXT("You already have %d allies with you. One has to fall before another comes down."), DCCSummons::MaxAllies), false);
		return;
	}
	if (Lobby->IsTubeBusy(Tube))
	{
		Client_Message(TEXT("That tube is still busy. Give it a second."), false);
		return;
	}
	bool bFromFree = false;
	if (!bFree)
	{
		const int32 Have = StoredFreePulls(Key);
		if (Have > 0)
		{
			StoreFreePulls(Key, Have - 1);
			bFromFree = true;
		}
		else if (!DCCProfile::SpendTickets(Key, DCCSummons::Price))
		{
			Client_Message(FString::Printf(TEXT("A summon costs %d gold. You have %d."), DCCSummons::Price, DCCProfile::GetTickets(Key)), false);
			return;
		}
	}
	Tickets = DCCProfile::GetTickets(Key);
	FreePulls = StoredFreePulls(Key);

	TArray<uint8> Tiers = Lobby->FriendTiers;
	if (Tiers.IsEmpty())
	{
		DCCSummons::ComputeTiers(Tiers);
	}
	const DCCSummons::FSummon Pull = DCCSummons::Roll(Tiers, Key, Crawler->Equipment ? Crawler->Equipment->EquipmentTable.Get() : nullptr);
	if (Pull.Friend.IsNone())
	{
		if (bFromFree) { StoreFreePulls(Key, StoredFreePulls(Key) + 1); }
		else if (!bFree) { DCCProfile::AddTickets(Key, DCCSummons::Price); } // nobody to summon: give the tickets back
		Tickets = DCCProfile::GetTickets(Key);
		FreePulls = StoredFreePulls(Key);
		return;
	}
	Lobby->StartTube(Tube, Pull.Tier);
	if (ADCCSummonedAlly* Ally = DCCSummons::SpawnAlly(World, Pull, Crawler, Lobby->TubeCenter(Tube) + FVector(0, 0, 70.0f), 640.0f, Lobby->TubeExit(Tube)))
	{
		Mine.Add(Pull);
		DCCSummons::Track(World, Key, Ally);
	}
	Client_SummonResult(Pull.Friend, Pull.Tier, Pull.Variant, Pull.Weapon);
	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(FString::Printf(TEXT("%s pulled a %s%s %s out of F.I.A.T."),
		*Key, Pull.Variant ? *FString(DCCSummons::VariantName(Pull.Variant)).ToUpper().Append(TEXT(" ")) : TEXT(""), DCCSummons::TierName(Pull.Tier), *Pull.Friend.ToString())));
}

const FName UDCCWalletComponent::HotMicId(TEXT("HotMic"));

void UDCCWalletComponent::RefreshFromProfile()
{
	PushToClients(ProfileKey());
}

void UDCCWalletComponent::Server_StartFiveOne_Implementation()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	for (TActorIterator<ADCCTalkShowHost> It(GetWorld()); It && Pawn; ++It)
	{
		if (FVector::Dist(It->GetActorLocation(), Pawn->GetActorLocation()) < 2500.0f)
		{
			It->ServerStartFiveOne();
		}
	}
}

void UDCCWalletComponent::Server_SkipShow_Implementation()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerState* Who = Pawn ? Pawn->GetPlayerState() : nullptr;
	for (TActorIterator<ADCCBoythrobShow> It(GetWorld()); It && Who; ++It)
	{
		It->VoteSkip(Who);
	}
}

void UDCCWalletComponent::Server_SkipIntro_Implementation()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerState* Who = Pawn ? Pawn->GetPlayerState() : nullptr;
	for (TActorIterator<ADCCArcadeClimb> It(GetWorld()); It && Who; ++It)
	{
		It->VoteSkipIntro(Who);
	}
}

void UDCCWalletComponent::Server_IntroReady_Implementation()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerState* Who = Pawn ? Pawn->GetPlayerState() : nullptr;
	for (TActorIterator<ADCCArcadeClimb> It(GetWorld()); It && Who; ++It)
	{
		It->IntroReady(Who);
	}
}

void UDCCWalletComponent::Server_HotMic_Implementation()
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	UWorld* World = GetWorld();
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	if (!Crawler || !GS || !Owns(HotMicId) || !Crawler->IsAlive())
	{
		return;
	}
	const double Now = GS->GetServerWorldTimeSeconds();
	if (Now < HotMicReadyAt)
	{
		return;
	}
	HotMicLiveUntil = Now + 8.0;
	HotMicReadyAt = Now + 45.0;
	Crawler->Multicast_HotMic(false);
	DCCAudience::Moment(Crawler, Crawler, DCCAudience::EMoment::Trick);
}

bool UDCCWalletComponent::ConsumeHotMic()
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	if (!GS || HotMicLiveUntil <= 0.0 || GS->GetServerWorldTimeSeconds() > HotMicLiveUntil)
	{
		return false;
	}
	HotMicLiveUntil = 0.0;
	return true;
}

void UDCCWalletComponent::Client_FameLevel_Implementation(int32 Level, uint8 Tier)
{
	const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	const APlayerController* PC = Crawler ? Cast<APlayerController>(Crawler->GetController()) : nullptr;
	if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		static const TCHAR* Names[] = { TEXT("?"), TEXT("Bronze"), TEXT("Silver"), TEXT("Gold"), TEXT("Platinum"), TEXT("Legendary"), TEXT("Celestial") };
		Hud->PushAchievement(FString::Printf(TEXT("FAME LEVEL %d"), Level),
			FString::Printf(TEXT("%s loot box. Open it from Tab, LOOT BOXES."), Names[FMath::Clamp<int32>(Tier, 0, 6)]));
	}
}

void UDCCWalletComponent::Server_SummonTen_Implementation(uint8 Tube)
{
	DoSummonTen(Tube, false);
}

void UDCCWalletComponent::DoSummonTen(uint8 Tube, bool bFree)
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	UWorld* World = GetWorld();
	if (!Crawler || !World || !Crawler->IsAlive() || !DCCIntegrity::Allow(Crawler, TEXT("summon"), 1.0f, 3.0f))
	{
		return;
	}
	ADCCArcadeLobby* Lobby = nullptr;
	for (TActorIterator<ADCCArcadeLobby> It(World); It; ++It) { Lobby = *It; break; }
	if (!Lobby || Tube >= ADCCArcadeLobby::TubeCount || (!bFree && Lobby->PodiumNear(Crawler->GetActorLocation()) != int32(Tube)))
	{
		return;
	}
	const FString Key = DCCProfile::KeyFor(Crawler->GetPlayerState());
	const int32 Free = DCCSummons::MaxAllies - DCCSummons::Party().FindOrAdd(Key).Num();
	if (Free <= 0)
	{
		Client_Message(TEXT("Your party is full. One has to fall before another comes down."), false);
		return;
	}
	if (TenTube >= 0)
	{
		Client_Message(TEXT("Ten friends are already waiting in the tube. Pick who stays first."), false);
		return;
	}
	bool bFromFree = false;
	if (!bFree)
	{
		const int32 Have = StoredFreePulls(Key);
		if (Have >= 10)
		{
			StoreFreePulls(Key, Have - 10);
			bFromFree = true;
		}
		else if (!DCCProfile::SpendTickets(Key, DCCSummons::TenPrice))
		{
			Client_Message(FString::Printf(TEXT("A ten-pull costs %d gold. You have %d."), DCCSummons::TenPrice, DCCProfile::GetTickets(Key)), false);
			return;
		}
	}
	Tickets = DCCProfile::GetTickets(Key);
	FreePulls = StoredFreePulls(Key);

	TArray<uint8> Tiers = Lobby->FriendTiers;
	if (Tiers.IsEmpty())
	{
		DCCSummons::ComputeTiers(Tiers);
	}
	const UDataTable* Table = Crawler->Equipment ? Crawler->Equipment->EquipmentTable.Get() : nullptr;
	TArray<DCCSummons::FSummon> Pulls;
	bool bRare = false;
	for (int32 i = 0; i < 10; ++i)
	{
		Pulls.Add(DCCSummons::Roll(Tiers, Key, Table));
		bRare |= Pulls.Last().Tier >= 1;
	}
	// The guarantee: if nothing came up Rare or better, the last one is rerolled until it does.
	for (int32 Try = 0; !bRare && Try < 400; ++Try)
	{
		Pulls[9] = DCCSummons::Roll(Tiers, Key, Table);
		bRare = Pulls[9].Tier >= 1;
	}
	if (Pulls[0].Friend.IsNone())
	{
		if (bFromFree) { StoreFreePulls(Key, StoredFreePulls(Key) + 10); }
		else if (!bFree) { DCCProfile::AddTickets(Key, DCCSummons::TenPrice); } // nobody to summon: the tickets back
		Tickets = DCCProfile::GetTickets(Key);
		FreePulls = StoredFreePulls(Key);
		return;
	}
	TenFriends.Reset(); TenTiers.Reset(); TenVariants.Reset(); TenWeapons.Reset();
	for (const DCCSummons::FSummon& P : Pulls)
	{
		TenFriends.Add(P.Friend);
		TenTiers.Add(P.Tier);
		TenVariants.Add(P.Variant);
		TenWeapons.Add(P.Weapon);
	}
	TenTube = Tube;
	Client_SummonTen(TenFriends, TenTiers, TenVariants, TenWeapons, Free);
	const FString Notice = bFromFree
		? FString::Printf(TEXT("%s used 10 free pulls at F.I.A.T. Ten friends are crammed in the tube, waiting to hear who gets to stay."), *Key)
		: FString::Printf(TEXT("%s fed F.I.A.T. %d gold at once. Ten friends are crammed in the tube, waiting to hear who gets to stay."), *Key, DCCSummons::TenPrice);
	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(Notice));
}

void UDCCWalletComponent::Server_KeepSummons_Implementation(const TArray<uint8>& Keep)
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	UWorld* World = GetWorld();
	if (!Crawler || !World || TenTube < 0 || TenFriends.Num() != 10)
	{
		return;
	}
	ADCCArcadeLobby* Lobby = nullptr;
	for (TActorIterator<ADCCArcadeLobby> It(World); It; ++It) { Lobby = *It; break; }
	const uint8 Tube = uint8(TenTube);
	TenTube = -1;
	const FString Key = DCCProfile::KeyFor(Crawler->GetPlayerState());
	TArray<DCCSummons::FSummon>& Mine = DCCSummons::Party().FindOrAdd(Key);
	TSet<uint8> Picked;
	uint8 Best = 0;
	int32 Kept = 0;
	for (const uint8 Index : Keep)
	{
		if (Index >= 10 || Picked.Contains(Index) || Mine.Num() >= DCCSummons::MaxAllies || !Lobby)
		{
			continue;
		}
		Picked.Add(Index);
		DCCSummons::FSummon Pull;
		Pull.Friend = TenFriends[Index];
		Pull.Tier = TenTiers[Index];
		Pull.Variant = TenVariants[Index];
		Pull.Weapon = TenWeapons[Index];
		const FVector Spot = Lobby->TubeCenter(Tube) + FVector(0, 0, 70.0f) + FVector(Kept * 90.0f, 0.0f, 0.0f);
		if (ADCCSummonedAlly* Ally = DCCSummons::SpawnAlly(World, Pull, Crawler, Spot, 640.0f + Kept * 200.0f, Lobby->TubeExit(Tube)))
		{
			Mine.Add(Pull);
			DCCSummons::Track(World, Key, Ally);
			Client_SummonResult(Pull.Friend, Pull.Tier, Pull.Variant, Pull.Weapon);
			Best = FMath::Max(Best, Pull.Tier);
			++Kept;
		}
	}
	if (Lobby && Kept > 0)
	{
		Lobby->StartTube(Tube, Best);
	}
	const int32 Gone = 10 - Kept;
	ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(Kept > 0
		? FString::Printf(TEXT("%s kept %d. The other %d evaporated with a small, polite pop. The tube smells like ozone and regret."), *Key, Kept, Gone)
		: FString::Printf(TEXT("%s kept nobody. All ten evaporated. The audience is not sure whether that was cold or strategic."), *Key)));
	TenFriends.Reset(); TenTiers.Reset(); TenVariants.Reset(); TenWeapons.Reset();
}

void UDCCWalletComponent::Server_DismissSummons_Implementation()
{
	ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	UWorld* World = GetWorld();
	if (!Crawler || !World)
	{
		return;
	}
	const FString Key = DCCProfile::KeyFor(Crawler->GetPlayerState());
	DCCSummons::Dismiss(World, Key);
	Client_Message(TEXT("Your allies went home. The tubes will not bring those ones back."), false);
}

void UDCCWalletComponent::Client_SummonTen_Implementation(const TArray<FName>& Friends, const TArray<uint8>& Tiers, const TArray<uint8>& Variants,
	const TArray<FName>& Weapons, int32 Slots)
{
	const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	const APlayerController* PC = Crawler ? Cast<APlayerController>(Crawler->GetController()) : nullptr;
	if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		TArray<FString> WeaponNames;
		for (const FName& Weapon : Weapons)
		{
			FDCCEquipmentDef Def;
			WeaponNames.Add(!Weapon.IsNone() && Crawler->Equipment && Crawler->Equipment->FindItem(Weapon, Def)
				? (Def.DisplayName.IsEmpty() ? Weapon.ToString() : Def.DisplayName.ToString()) : FString());
		}
		Hud->ShowSummonTen(Friends, Tiers, Variants, WeaponNames, Slots);
	}
}

void UDCCWalletComponent::Client_SummonResult_Implementation(FName Friend, uint8 Tier, uint8 Variant, FName Weapon)
{
	const ADCCCharacterBase* Crawler = Cast<ADCCCharacterBase>(GetOwner());
	const APlayerController* PC = Crawler ? Cast<APlayerController>(Crawler->GetController()) : nullptr;
	if (ADCCHUD* Hud = PC ? Cast<ADCCHUD>(PC->GetHUD()) : nullptr)
	{
		FString WeaponName;
		FDCCEquipmentDef Def;
		if (!Weapon.IsNone() && Crawler->Equipment && Crawler->Equipment->FindItem(Weapon, Def))
		{
			WeaponName = Def.DisplayName.IsEmpty() ? Weapon.ToString() : Def.DisplayName.ToString();
		}
		Hud->ShowSummonResult(Friend, Tier, Variant, WeaponName);
	}
}

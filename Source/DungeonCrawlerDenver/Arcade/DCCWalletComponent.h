#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Arcade/DCCCosmetics.h"
#include "DCCWalletComponent.generated.h"

class APlayerState;
class UDCCEquipmentComponent;
class UStaticMeshComponent;

/** One worn cosmetic, replicated so every machine can draw it. */
USTRUCT()
struct FDCCWornCosmetic
{
	GENERATED_BODY()

	UPROPERTY()
	FName Slot;

	UPROPERTY()
	FName Id;
};

/**
 * A crawler's arcade wallet (2026-11-13): tickets, the cosmetics they own, and
 * what they are wearing. On every ADCCCharacterBase; only player-controlled
 * ones ever load anything.
 *
 * The truth lives in the host's arcade profile (DCCProfile, keyed by player
 * name). This component mirrors it for the HUD and draws the worn cosmetics on
 * every machine. Buying and wearing are requests (Server_*), checked on the host
 * against the profile, so a client can never hand itself tickets.
 *
 * Also carries the end-of-round vote (Server_ArcadeVote), because it is a
 * player-owned component the server will accept an RPC from in every game.
 */
UCLASS(ClassGroup = (DCC), meta = (BlueprintSpawnableComponent))
class DUNGEONCRAWLERDENVER_API UDCCWalletComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDCCWalletComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** The wallet's balance as the HUD and the Prize Counter show it. Since 2026-12-05 (Zoe: "remove tickets. switch
	 *  every ticket item to gold values instead") this is the crawler's GOLD, mirrored from the stats component: the
	 *  name stayed so the many readers did not all have to change. DCCProfile's ticket calls spend and pay gold. */
	UPROPERTY(Replicated)
	int32 Tickets = 0;

	/** Tube pulls that spend before tickets. One maintenance grant fills this, once per crawler. */
	UPROPERTY(Replicated)
	int32 FreePulls = 0;

	UPROPERTY(Replicated)
	TArray<FName> Owned;

	UPROPERTY(ReplicatedUsing = OnRep_Worn)
	TArray<FDCCWornCosmetic> Worn;

	// --- Fourteener kit (mirrored from ADCCArcadeClimb for the HUD) ---------
	UPROPERTY(Replicated)
	TArray<FName> ClimbTools;

	/** "Chalk Bag 45 s   Crampons   Hard Hat" */
	UPROPERTY(Replicated)
	FString ClimbBoosts;

	UPROPERTY(Replicated)
	TArray<FName> CarriedArtifacts;

	/**
	 * Hunger and rations that go with the crawler between levels and into the Safe Room (2026-11-30, Zoe: the food and
	 * stamina struggle continues everywhere in the dungeon). SavedHunger is -1 until a crawl starts, then the last value
	 * (100 fed); the Food Station refills it. SavedFoods are the rations you carry, up to four. Both are saved with the crawler.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hunger")
	float SavedHunger = -1.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hunger")
	TArray<FName> SavedFoods;

	// ---- The Den's workbenches (Arcade/DCCCrafting) ----
	/** E at a built bench opens its recipe list on this screen. */
	UFUNCTION(Client, Reliable)
	void Client_OpenBench(int32 Bench);
	/** Client_OpenBench with this opens the suggestion box's vote screen instead of a bench. */
	static constexpr int32 FeatureVoteScreen = 100;
	/** Local: the bench whose list is open, or -1. */
	int32 OpenBench = -1;
	/** Make a recipe at the bench you stand at. The server checks the bench, the salvage and the pack. */
	UFUNCTION(Server, Reliable)
	void Server_Craft(FName RecipeId);

	/** Fourteener hunger, 0-100 (100 = fed). -1 outside Fourteener. Caps max stamina. */
	UPROPERTY(Replicated)
	float ClimbHunger = -1.0f;

	// --- Trophy vault (from the profile) ----------------------------------
	UPROPERTY(Replicated)
	TArray<FName> TrophyIds;

	UPROPERTY(Replicated)
	TArray<int32> TrophyCounts;

	int32 TrophyCount(FName Id) const { const int32 i = TrophyIds.IndexOfByKey(Id); return i == INDEX_NONE ? 0 : TrophyCounts[i]; }

	// --- The Chop Shop (2026-11-14): scrap and truck upgrade levels, from the profile ------
	UPROPERTY(Replicated)
	int32 Scrap = 0;

	/** One level per DCCChopShop::All() entry, in that order. */
	UPROPERTY(Replicated)
	TArray<uint8> ChopLevels;

	int32 ChopLevel(FName UpgradeId) const;

	/** Buy the next level of a truck upgrade with scrap. */
	UFUNCTION(Server, Reliable)
	void Server_BuyChop(FName UpgradeId);

	/** Profile sync (DCCProfile::MergeFromClient): a visiting crawler's copy of their profile, and the copy they last got. */
	UFUNCTION(Server, Reliable)
	void Server_SyncProfile(const TArray<uint8>& Current, const TArray<uint8>& Base);
	/** The host's merged copy, for the visitor's own PC. */
	UFUNCTION(Client, Reliable)
	void Client_ReceiveProfile(const TArray<uint8>& Merged);

	/**
	 * Crawler saves travel (2026-12-09, DCCSave): a guest's own copy of their crawler, packed (empty if they have none),
	 * and, for Zoe only, her password hash, which proves her for this connection (DCCDm). It rides here rather than in
	 * the join URL because the engine writes the join URL into the log.
	 */
	UFUNCTION(Server, Reliable)
	void Server_SyncCrawler(const FString& DmProof, const TArray<uint8>& Packed);
	/** The host's copy of this guest's crawler, for their own PC (DCCSave::AdoptFromHost). */
	UFUNCTION(Client, Reliable)
	void Client_ReceiveCrawler(const FString& Key, const TArray<uint8>& Packed);

	/** Fourteener: buy a climbing item at Fort Tiner's Trading Post with tickets. It goes in this round's kit. */
	UFUNCTION(Server, Reliable)
	void Server_BuySupply(FName ItemId);

	/** Spray tags (DCCSpray): paint this crawler's picture where they are looking. The picture travels with the
	 *  request because it lives on the painter's own PC. From the truck, ADCCRover::Server_Spray does the same. */
	UFUNCTION(Server, Reliable)
	void Server_Spray(FVector At, FVector Normal, FVector ViewDir, const TArray<uint8>& RGB);

	/** The boombox (Arcade/DCCBoombox, 2026-12-07): set it down playing this song, move it here, or pick it up. */
	UFUNCTION(Server, Reliable)
	void Server_Boombox(const FString& SongKey, const FString& Title);
	/** The owner's PC sends its song up to the host, a chunk at a time. */
	UFUNCTION(Server, Reliable)
	void Server_BoomboxChunk(const FString& SongKey, int32 Offset, int32 Total, const TArray<uint8>& Data);
	/** This PC does not have a boombox's song yet: send it, please. */
	UFUNCTION(Server, Reliable)
	void Server_BoomboxWant(const FString& SongKey);
	/** A chunk of a boombox's song, for this PC. */
	UFUNCTION(Client, Reliable)
	void Client_BoomboxChunk(const FString& SongKey, int32 Offset, int32 Total, const TArray<uint8>& Data);

	/** Dead Air: send the cage up early (everyone still standing must agree). */
	UFUNCTION(Server, Reliable)
	void Server_CageVote(bool bUp);

	/** PRIMETIME's couch (2026-11-23): 0 Charm, 1 Banter, 2 Defy. Only the guest in the hot seat is heard. */
	UFUNCTION(Server, Reliable)
	void Server_PrimetimeAnswer(uint8 Answer);

	/** The Mountain's cage stops (2026-11-29): talk a rival crew out of the cage. 0 intimidate, 1 persuade, 2 bribe. */
	UFUNCTION(Server, Reliable)
	void Server_MineTalk(uint8 Choice);

	/** Fort Tiner (2026-12-07): ask Gus why he doesn't leave (1), or talk a townsperson into going (2). */
	UFUNCTION(Server, Reliable)
	void Server_TownTalk(class ADCCFortTinerNPC* Who, uint8 Choice);

	/** Floor 2's lane duel (2026-12-04): rent kiosk item Index with lane points. The duel checks you are at your kiosk. */
	UFUNCTION(Server, Reliable)
	void Server_RiftBuy(uint8 Index);
	/** E at a stop a crew holds opens the talk panel on this crawler's screen (-1 closes it). */
	UFUNCTION(Client, Reliable)
	void Client_OpenMineTalk(int32 Gate);
	/** Local: the stop whose talk panel is open, or -1. */
	int32 MineTalkGate = -1;

	/** Starter kits (Session/DCCStarterKits): the host offers the choice once, the player picks one. */
	UFUNCTION(Client, Reliable)
	void Client_OfferStarterKit();
	UFUNCTION(Server, Reliable)
	void Server_ChooseStarterKit(int32 Index);

	/** Server: pay a player scrap (the driving games), keep the profile and wallet in step, and tell them. */
	static void AwardScrap(APlayerState* PlayerState, int32 Amount, const FString& Why);

	// --- Mine Outfitters (2026-11-15): Dead Air's credits ------------------------------------
	UPROPERTY(Replicated)
	int32 MineCredits = 0;

	static void AwardCredits(APlayerState* PlayerState, int32 Amount, const FString& Why);

	/** Dead Air: throw a lightstick from Eye along Dir. The lightstick is a belt slot. The server checks you have one left. */
	UFUNCTION(Server, Reliable)
	void Server_ThrowLightstick(FVector Eye, FVector Dir);

	// --- Crawler password (2026-11-14) ----------------------------------------
	/** Change this crawler's password. Hashes only (DCCProfile::HashPassword); the host checks the old one. */
	UFUNCTION(Server, Reliable)
	void Server_ChangePassword(const FString& OldHash, const FString& NewHash);

	/** What the last password change said, and whether it worked. Local. */
	FString PasswordMessage;
	bool bPasswordChanged = false;

	/** The belt grappling hook (Fourteener). */
	UFUNCTION(Server, Reliable)
	void Server_Grapple();

	/** A pull at a summoning tube's podium in the Den (2026-11-17, DCCSummons): 100 tickets, one friend comes down. */
	UFUNCTION(Server, Reliable)
	void Server_Summon(uint8 Tube);
	/** Server: the pull itself. bFree skips the tickets and the podium check (dev tests, DCC.SummonFree). */
	void DoSummon(uint8 Tube, bool bFree);
	/** Who came down, for this player's reveal banner. */
	UFUNCTION(Client, Reliable)
	void Client_SummonResult(FName Friend, uint8 Tier, uint8 Variant, FName Weapon);

	/**
	 * The ten-pull (2026-11-22, Zoe: "Like a real gacha where a batch of 10 guarantees a rare or higher and you can just
	 * select which ones you keep and the rest get evaporated"). Ten friends for the price of nine, at least one Rare or
	 * better. They wait in the tube while the player picks up to their free ally slots. The rest evaporate.
	 */
	UFUNCTION(Server, Reliable)
	void Server_SummonTen(uint8 Tube);
	/** Server: the ten-pull itself. bFree skips the tickets and the podium (DCC.SummonTenFree). */
	void DoSummonTen(uint8 Tube, bool bFree);
	/** Which of the ten to keep, by index. Everything else evaporates. */
	UFUNCTION(Server, Reliable)
	void Server_KeepSummons(const TArray<uint8>& Keep);
	/** Send this player's summoned allies home. They are not brought back on the next game. */
	UFUNCTION(Server, Reliable)
	void Server_DismissSummons();
	/** A title under the name on the nameplate, earned off the arcade (OPEN MIC from OPEN MIC WEEK). Everyone sees it. */
	UPROPERTY(Replicated)
	FString NameTitle;

	// --- The Hot Mic (2026-11-23): Epic, only for the chosen voice of Hiss Cranson (Voice Drop). A belt item: press it to
	// go live for 8 s; the next spell in that time hits 40% harder over a 30% wider area and plays its holder's clip
	// (SourceArt/Voice/NPC/_Clips/<name>.wav, from Voice Drop) for everyone. 45 s between uses.
	static const FName HotMicId;
	/** Server: send this player their profile again (an item or title just arrived). */
	void RefreshFromProfile();
	UFUNCTION(Server, Reliable)
	void Server_HotMic();
	/** Hiss's opening on the Mountain: this crawler votes to skip it (held SPACE). */
	UFUNCTION(Server, Reliable)
	void Server_SkipIntro();
	/** This machine has finished preparing shaders and streaming textures: the intro may start (2026-12-06, Zoe: a loading
	 *  screen before the cutscene, so it does not play half-loaded). */
	UFUNCTION(Server, Reliable)
	void Server_IntroReady();
	/** BOYTHROB: this crawler talked to Hiss while his "!" was up; the host starts the event for the room. */
	UFUNCTION(Server, Reliable)
	void Server_StartFiveOne();
	/** BOYTHROB: this crawler held SPACE through the show; it ends once everyone has. */
	UFUNCTION(Server, Reliable)
	void Server_SkipShow();
	/** Server clock. Live until then (the next spell is amplified), ready again at HotMicReadyAt. */
	UPROPERTY(Replicated)
	double HotMicLiveUntil = 0.0;
	UPROPERTY(Replicated)
	double HotMicReadyAt = 0.0;
	/** Server: true (once) if the Hot Mic is live now; it is spent by asking. */
	bool ConsumeHotMic();

	/** Fame (Arcade/DCCAudience, 2026-11-23): this player's progress on the audience track, for their own HUD. */
	UPROPERTY(Replicated)
	int32 Fame = 0;
	UPROPERTY(Replicated)
	int32 FameLevel = 0;
	/** A Fame level was reached: the toast, with the box it paid. */
	UFUNCTION(Client, Reliable)
	void Client_FameLevel(int32 Level, uint8 Tier);

	/** The ten, for this player's pick screen, and how many they can keep. */
	UFUNCTION(Client, Reliable)
	void Client_SummonTen(const TArray<FName>& Friends, const TArray<uint8>& Tiers, const TArray<uint8>& Variants, const TArray<FName>& Weapons, int32 Slots);
	/** Server: the ten waiting in the tube. */
	TArray<FName> TenFriends, TenWeapons;
	TArray<uint8> TenTiers, TenVariants;
	int32 TenTube = -1;
	/** The server threw your hook: it is back in Seconds. The HUD counts down from here, on this PC's own clock. */
	UFUNCTION(Client, Reliable)
	void Client_GrappleThrown(float Seconds);
	/** This PC's clock: when the hook is ready again. */
	float GrappleReadyLocal = 0.0f;

	/** Sell one artifact at the Prize Counter (those with a ticket value). */
	UFUNCTION(Server, Reliable)
	void Server_SellTrophy(FName ArtifactId);

	/** Server: re-read the trophy vault into TrophyIds/TrophyCounts. */
	void RefreshTrophies();

	/** Bounties (DCCBounties), one bit each in DCCBounties::All() order: finished, and paid. Yours only. */
	UPROPERTY(Replicated)
	int32 BountiesDone = 0;
	UPROPERTY(Replicated)
	int32 BountiesPaid = 0;
	bool BountyDone(FName Id) const;
	bool BountyPaid(FName Id) const;
	/** Server: re-read the bounties; tells the player about any that just finished. */
	void RefreshBounties();
	/** Pay a finished bounty (the BOUNTIES tab's CLAIM). */
	UFUNCTION(Server, Reliable)
	void Server_ClaimBounty(FName BountyId);

	bool Owns(FName Id) const { return Owned.Contains(Id); }
	FName WornIn(FName Slot) const;

	UFUNCTION(Server, Reliable)
	void Server_Buy(FName CosmeticId);

	UFUNCTION(Server, Reliable)
	void Server_Wear(FName CosmeticId);

	UFUNCTION(Server, Reliable)
	void Server_TakeOff(FName Slot);

	/** End-of-round choice in an arcade game: true to play again, false for the Den. */
	UFUNCTION(Server, Reliable)
	void Server_ArcadeVote(bool bPlayAgain);

	/** The Safe Room's suggestion box (Arcade/DCCFeatureVote.h): this account's vote, 1-based, or 0 if it has not voted. */
	UPROPERTY(Replicated)
	uint8 FeatureVote = 0;
	/** Cast this account's one feature vote (1-based). Checked and paid on the host. */
	UFUNCTION(Server, Reliable)
	void Server_FeatureVote(uint8 Choice);

	/** Pets this account owns and which are in the carrier (Arcade/DCCPets.h), for the Inventory's key items. Kept by DCCPets. */
	static constexpr uint8 PetHasZophie = 1;
	static constexpr uint8 PetZophieCarried = 2;
	UPROPERTY(Replicated)
	uint8 PetFlags = 0;
	/** The pet carrier button: true puts Lil' Zophie in (she stops following), false lets her out. */
	UFUNCTION(Server, Reliable)
	void Server_SetPetCarried(bool bCarried);

	/** Server: re-read tickets, cosmetics and outfit from the profile (spawn, crawler switch). */
	void LoadFromProfile();

	/**
	 * Server: pay a player tickets, keep the profile and their live wallet in step,
	 * and tell them why ("+120 tickets: summit!").
	 */
	static void AwardTickets(APlayerState* PlayerState, int32 Amount, const FString& Why);

	/** The last thing the shop said to this player (bought, too poor...). Local. */
	FString ShopMessage;

	/** Draws Worn as cosmetics on the owner. Also used for NPCs, which wear things without a wallet. */
	void ApplyOutfit(const TArray<FName>& CosmeticIds);

private:
	UFUNCTION()
	void OnRep_Worn();
	/** Looks (2026-12-04): swap the whole body for a worn Look cosmetic, and put the crawler's own back when it comes off. */
	void ApplyLook();
	class USkeletalMesh* LookMesh(FName LookId) const;
	TWeakObjectPtr<class USkeletalMesh> OwnMesh;
	TWeakObjectPtr<class USkeletalMesh> LookSwapped;
public:
	/** Server: Hiss's suit quest. Grants the Boythrob outfit once the profile's Fame level reaches DCCCosmetics::SuitFame. */
	bool GrantSuitIfEarned(const FString& Key);

	/** Server: give this crawler a skin (DCCCosmetics::Skins) if it is theirs to have and they lack it. Never worn for
	 *  them (Zoe: "Don't auto assign it"); the SKINS page shows a red dot until they have looked. True if it was new. */
	bool GrantSkin(FName SkinId);
private:

	/** The crawler's equipment changed (every machine): redraw the Prize Counter pieces it wears. Since 2026-12-05
	 *  those are equipment, so a hat and a helmet share the Head slot on their own. */
	UFUNCTION()
	void OnGearChanged(UDCCEquipmentComponent* Changed);
	/** Server, once the crawler save is loaded: every Prize Counter piece this player bought is on the body or in the
	 *  bag (older buys lived only on the profile), and old tickets become gold. */
	void EnsureCounterPieces();
	/** Server: put bought piece Id on, from the bag (re-adding it first if the save lacks it). */
	bool WearPiece(FName Id);
	FTimerHandle PieceTimer;
	int32 PieceAttempts = 0;

	UFUNCTION(Client, Reliable)
	void Client_Message(const FString& Message, bool bNotice);

	UFUNCTION(Client, Reliable)
	void Client_PasswordResult(bool bChanged, const FString& NewHash);

public:
	/** Dead Air: switch your helmet lamp on or off (L). Off walks you through firedamp safely, in the dark. */
	UFUNCTION(Server, Reliable)
	void Server_SetMineLamp(bool bOn);

	/** Server: a notice on the owner's screen. */
	void Tell(const FString& Message) { Client_Message(Message, true); }

	/** Play Content/Movies/<Name>.mp4 full screen on the owner's machine (ADCCMoviePlayer). The Supercan's win video. */
	UFUNCTION(Client, Reliable)
	void Client_PlayMovie(const FString& Name);

private:

	FString ProfileKey() const;
	void PushToClients(const FString& Key);
	void RebuildVisuals();
	void UpdateVisuals();

	struct FLivePart
	{
		TWeakObjectPtr<UStaticMeshComponent> Component;
		DCCCosmetics::FPart Part;
		DCCCosmetics::EAnchor Anchor = DCCCosmetics::EAnchor::HeadTop;
		bool bSpins = false;
		/** "Cosmetic.<Id>": the gear bench's grip key for this item (Bench/DCCBenchData.h). */
		FName BenchKey;
	};
	TArray<FLivePart> LiveParts;

	// The anchor bones' reference-pose rotations (component space), so a hat can
	// turn by how far the head has turned from rest. Re-read when the body changes.
	TWeakObjectPtr<const class USkeletalMesh> RefAsset;
	FName HeadBone, BackBone;
	FQuat RefHead = FQuat::Identity, RefBack = FQuat::Identity;

	FTimerHandle LoadRetry;
	FTimerHandle SyncTimer;
	int32 SyncAttempts = 0;
	bool bProfileSent = false;
	int32 LoadAttempts = 0;
	FString LoadedKey;
	// Crawler save travel (DCCSave): the guest's send, and the host's wait and send-home.
	FTimerHandle CrawlerTimer;
	int32 CrawlerTicks = 0;
	int32 AwaitSeconds = 0;
	bool bCrawlerSent = false;
	int32 ProofTries = 0;
private:
	FTimerHandle BountyTimer;
	bool bBountiesRead = false;
};

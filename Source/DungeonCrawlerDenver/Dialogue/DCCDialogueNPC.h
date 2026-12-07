#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Dialogue/DCCDialogueTypes.h"
#include "DCCDialogueNPC.generated.h"

class UCapsuleComponent;
class USkeletalMeshComponent;
class USphereComponent;
class UTextRenderComponent;
class UAnimationAsset;
class UDataTable;
class ADCCCharacterBase;

/**
 * Someone who talks and does not fight.
 *
 * Deliberately NOT derived from ADCCCharacterBase. That class assumes combat all the
 * way down - it carries stats, skills, favor, carry, inventory and achievement
 * components, it is hunted by IsHostileTo, and it is counted as a room occupant that
 * can arm an encounter. A bartender inheriting all of that would be a combatant we
 * had to keep remembering to exclude, in every system, forever.
 *
 * A plain AActor with a mesh and a trigger is a smaller, safer thing, and nothing
 * that fights can see it.
 *
 * The speech bubble is a UTextRenderComponent rather than UMG, matching the
 * nameplates and quest markers: no asset to author, works the moment it compiles,
 * and it is legible in world space where the conversation actually is.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCDialogueNPC : public AActor
{
	GENERATED_BODY()

public:
	ADCCDialogueNPC();

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;

	/** Where this NPC's lines come from. Rows are matched on SpeakerId. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TObjectPtr<UDataTable> DialogueTable;

	/** Matches FDCCDialogueLine::SpeakerId. Nothing is said without one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FName SpeakerId;

	/** Shown above the head when nobody is listening. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FText DisplayName;

	/** Fallback duration for lines that do not set their own. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue", meta = (ClampMin = "0.5"))
	float DefaultLineSeconds = 5.0f;

	/** Gap between lines, so a monologue does not read as a wall of text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue", meta = (ClampMin = "0.0"))
	float PauseBetweenLinesSeconds = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue", meta = (ClampMin = "50.0"))
	float TalkRadius = 400.0f;

	/**
	 * Whether the NPC starts over once it has said everything.
	 *
	 * On by default (changed 2026-08-30 - see DISPATCH.md). The line-index state
	 * this drives is per-actor, not per-player, and dialogue also auto-advances
	 * ambiently just from a player standing nearby (HandleTalkOverlapBegin/Tick) -
	 * with five players and no cross-session save data, a finite non-looping
	 * script gets walked to its end within minutes of play just from people
	 * wandering past, and then goes permanently silent with zero feedback:
	 * TryPlayerInteract's "if (HasMoreToSay() || bLoopWhenExhausted)" guard means
	 * E stops doing anything at all, which reads exactly like a broken E key
	 * rather than "this NPC has nothing left to say." A one-time story beat that
	 * really should go quiet for good can still set this false per-instance.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	bool bLoopWhenExhausted = true;

	/**
	 * Quests this NPC can hand out - offered through ADCCCharacterBase's own
	 * Talk/Shop/Quests/Leave menu (EDCCNPCInteractionOption::Quests), not
	 * through TryPlayerInteract or the ambient script. Deliberately on the
	 * base class rather than ADCCVendorNPC - a guild mentor handing out floor
	 * objectives needs this with no shop attached, so gating it behind being
	 * a vendor would be wrong for that case.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Quests")
	TArray<FName> OfferedQuestIds;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TObjectPtr<UCapsuleComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TObjectPtr<USkeletalMeshComponent> Mesh;

	/** The proximity that starts them talking. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TObjectPtr<USphereComponent> TalkTrigger;

	/** The speech bubble, and the resting nameplate between lines. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TObjectPtr<UTextRenderComponent> Speech;

	/** Looping idle. Played through AnimationSingleNode, like the enemies. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Animation")
	TObjectPtr<UAnimationAsset> IdleAnimation;

	/** Optional gesture, played once as each line begins. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Animation")
	TObjectPtr<UAnimationAsset> TalkAnimation;

	/** Colour of the speech text. Warm by default - these are the friendly ones. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FLinearColor SpeechColour = FLinearColor(0.95f, 0.90f, 0.70f);

	/** Says the next unsaid line immediately, if there is one. Virtual so a camp can hold a line back. */
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	virtual void SayNextLine();

	/** A player chose Talk (the E menu). Usually the same as SayNextLine; an NPC can treat a deliberate Talk differently from
	 *  someone walking up (Hiss's BOYTHROB event starts only from a Talk). */
	virtual void PlayerTalk() { SayNextLine(); }

	/** Everything this speaker has left to say, in table order. */
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void GetRemainingLines(TArray<FDCCDialogueLine>& OutLines) const;

	UFUNCTION(BlueprintPure, Category = "Dialogue")
	bool HasMoreToSay() const;

	/** The line being said right now, or empty. The HUD shows it as a subtitle (2026-11-13). */
	const FText& GetCurrentLine() const { return CurrentLineText; }

	/**
	 * Advances the script one line, same as walking up already does via
	 * HandleTalkOverlapBegin - but on demand, and a line already showing gets
	 * skipped ahead rather than waited out. Purely local, like the rest of
	 * this class - see BeginPlay's comment on why nothing here is
	 * server-authoritative.
	 *
	 * NOT what a player's E press calls any more (changed 2026-08-30, see
	 * DISPATCH.md) - E now opens ADCCCharacterBase's own Talk/Shop/Leave menu
	 * (NPCInteractionTarget), whose Talk row calls SayNextLine() directly so
	 * that virtual dispatch to ADCCVendorNPC's override below cannot make
	 * "Talk" secretly open the shop instead. This is left as a plain
	 * BlueprintCallable entry point for anything else that wants to make an
	 * NPC say its next line programmatically (a trigger, a cutscene beat).
	 *
	 * Virtual, and takes the interactor, so ADCCVendorNPC can still override
	 * it for whatever else calls it - the base implementation ignores the
	 * parameter, since ambient dialogue has nobody in particular to address.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	virtual void TryPlayerInteract(ADCCCharacterBase* Interactor);

	// ---- Targetable, like a crawler (2026-12-03, Zoe: "NPCs should be targetable. In Dungeon Crawler Carl a lot of the book
	// is about it being wrong to choose who's valid as a target and who isn't. And later on it's implied that all the NPCs are
	// living creatures and have just had their memories shortened.")
	//
	// Still not an ADCCCharacterBase (see the class comment): monsters and allies never pick an NPC as a target. Only a crawler
	// who aims at one and swings, shoots, casts or throws can hurt them, by the same rules as hurting another crawler: nothing
	// bleeds in the Safe Room. Hurt them and they, and everyone who saw it, remember you for the rest of the visit. Kill them and
	// their pockets drop. They are back next time the place loads, with the gap where you were.

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(EditAnywhere, Category = "Dialogue|Body", meta = (ClampMin = "1"))
	int32 MaxHealth = 30;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Dialogue|Body")
	int32 Health = 30;

	UPROPERTY(ReplicatedUsing = OnRep_Dead, BlueprintReadOnly, Category = "Dialogue|Body")
	bool bDead = false;

	/** The System's own staff (Hiss). Hits land and do nothing; he finds it funny. */
	UPROPERTY(EditAnywhere, Category = "Dialogue|Body")
	bool bSystemProtected = false;

	/** What they carry: DT_DCCEquipment rows. Filled by job when the server spawns them (DefaultPockets). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Dialogue|Body")
	TArray<FName> Pockets;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Dialogue|Body")
	int32 PocketGold = 0;

	/** Player names this person will not deal with: they hurt someone here, robbed them, or were seen doing it. */
	UPROPERTY(Replicated)
	TArray<FString> WaryOf;

	/** Player names that killed this person on an earlier visit. They do not remember. Not quite. */
	UPROPERTY(Replicated)
	TArray<FString> FaintlyRemembers;

	bool IsDead() const { return bDead; }
	bool IsWaryOf(const ADCCCharacterBase* Who) const;
	FString GetSpeakerName() const;

	/** Server. A crawler hit this person for Damage. */
	void TakeHit(ADCCCharacterBase* By, int32 Damage);

	/** Server. Someone tried their pockets for Want ("Gold" the purse, None anything). Returns what was taken, or NAME_None. */
	FName PickPocket(ADCCCharacterBase* By, bool bSucceeded, FName Want = NAME_None);

	/** The living NPC under By's crosshair within Range (measured to the capsule's edge), or null. */
	static ADCCDialogueNPC* FindUnderCrosshair(const ADCCCharacterBase* By, float Range);

	/** Living NPCs in a radius (and a cone, if HalfAngleDeg < 180) around Origin. */
	static void FindInArea(const UWorld* World, const FVector& Origin, const FVector& Forward, float Radius, float HalfAngleDeg,
		TArray<ADCCDialogueNPC*>& Out);

	/** A line made up on the spot, shown like a table line. This machine only. */
	void SayLocal(const FString& Line);

	/** Says a one-off line (not from the table), on every machine. */
	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_Say(const FString& Line, FVector LookAt);

protected:
	UFUNCTION()
	void OnRep_Dead();

	/** Server: fill Pockets/PocketGold for this person's job. */
	virtual void DefaultPockets();

	/** Server: everyone nearby saw By do it. */
	void Witnessed(ADCCCharacterBase* By, bool bKilled);

	void Die(ADCCCharacterBase* By);


	float ToppleAlpha = -1.0f;
	bool bSaidDejaVu = false;
	double LastColdLineAt = -100.0;
	/** Mid-line, or in the pause after one. */
	bool IsBusyTalking() const { return bSpeaking || LineTimeRemaining > 0.0f; }
	UFUNCTION()
	void HandleTalkOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& Sweep);

	UFUNCTION()
	void HandleTalkOverlapEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	/** Collects this speaker's rows from the table, in order, hints last. Subclasses may supply their own. */
	virtual void BuildScript();

	void ShowLine(const FDCCDialogueLine& Line);

	/** Falls back to the display name, or hides the bubble entirely. */
	void ShowIdleText();

	/**
	 * The recording for a line, played from SourceArt/Voice/NPC/<SpeakerId>/VO_<LineId>.wav if
	 * it exists (Voice Studio exports, DCCVoiceLines.h). Silent, never an error, when it doesn't.
	 */
	virtual void PlayVoiceFor(const FDCCDialogueLine& Line);

	/** This speaker's lines, ordered. Built once at BeginPlay. */
	UPROPERTY(Transient)
	TArray<FDCCDialogueLine> Script;

	/** How far through Script we are. Never rewinds unless bLoopWhenExhausted. */
	int32 NextLineIndex = 0;

	TWeakObjectPtr<class UAudioComponent> CurrentVoice;

	FText CurrentLineText;

	/**
	 * Someone is close enough to be spoken to.
	 *
	 * A count rather than a bool: with five players, one walking away must not
	 * silence a conversation the other four are still standing in. The impound
	 * staff set this from distance, because a rover's box does not trip the
	 * talk sphere the way a crawler on foot does.
	 */
	int32 ListenerCount = 0;

private:
	/** Seconds left on the current line, or on the gap after it. */
	float LineTimeRemaining = 0.0f;

	bool bSpeaking = false;
};

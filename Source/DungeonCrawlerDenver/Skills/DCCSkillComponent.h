#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Skills/DCCSkillTypes.h"
#include "Skills/DCCBackgroundTypes.h"
#include "DCCSkillComponent.generated.h"

class ADCCCharacterBase;
class UDCCStatsComponent;
class UDCCSkillComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDCCSkillActivated, UDCCSkillComponent*, Skills, const FDCCSkillResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FDCCSkillAdvanced, UDCCSkillComponent*, Skills, FName, SkillId, int32, NewRank);

/**
 * A character's known skills, and the single place they are spent.
 *
 * Server-authoritative in the same shape as the rest of the game: a client may
 * ASK to use a skill, but cost, cooldown, targeting and the roll are all decided
 * here on the server, and the client learns the outcome. A modified client can
 * request anything it likes and still cannot cast what it cannot afford.
 *
 * The component resolves the archetypes with unambiguous mechanics itself
 * (Damage, Heal) and hands everything else to Blueprint through OnSkillEffect,
 * which is the deliberate split: mechanical resolution stays deterministic in
 * C++, while the "anything is possible" half stays authorable by the DM.
 */
UCLASS(ClassGroup = (DCC), meta = (BlueprintSpawnableComponent))
class DUNGEONCRAWLERDENVER_API UDCCSkillComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDCCSkillComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/**
	 * Skills this character knows, with their Ranks.
	 *
	 * Replicated so the owning client's HUD can show ranks, costs and
	 * greying-out without asking the server what it is allowed to press.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Skills")
	TArray<FDCCKnownSkill> KnownSkills;

	/**
	 * The skill library this character draws its starting kit from.
	 *
	 * Skills live in a DataTable rather than being authored per character so that
	 * adding a skill mid-session is one new row plus one name, with no recompile
	 * and no copy of the same numbers pasted onto five different enemies. That
	 * matters because the tabletop game invents skills at the table.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skills")
	TObjectPtr<UDataTable> SkillTable;

	/**
	 * Row names granted from SkillTable when play begins.
	 *
	 * Names rather than embedded definitions, so retuning a skill's damage means
	 * editing one table row and every character that knows it is retuned too.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skills")
	TArray<FName> StartingSkillIds;

	/**
	 * Character XP awarded when a skill gains a Rank, multiplied by the new
	 * Rank. Paid only on the rank landing - never for practising.
	 *
	 * This is the ONLY place skill progress converts into character XP. Paying
	 * per use instead would make any repeatable action an idle-able XP faucet;
	 * paying on advancement means the reward tracks the thing that was actually
	 * hard, and the 1d20-vs-Rank roll already makes later ranks rare.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills", meta = (ClampMin = "0"))
	int32 ExperiencePerSkillRank = 25;

	/** Rank each starting skill is granted at. Enemies can be tuned by raising this alone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skills", meta = (ClampMin = "0"))
	int32 StartingSkillRank = 1;

	/** Selectable life-stage backgrounds, for character creation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skills|Creation")
	TObjectPtr<UDataTable> BackgroundTable;

	/** Every background authored for one life stage, for the creation UI to offer. */
	UFUNCTION(BlueprintCallable, Category = "Skills|Creation")
	TArray<FDCCBackgroundDef> GetBackgroundOptions(EDCCBackgroundStage Stage) const;

	/**
	 * Server only. Grants the chosen skills from a background at its Rank.
	 *
	 * Only ids the background actually offers are honoured, and no more than it
	 * allows - the client picks, but it cannot pick something that was never on
	 * the menu. Returns how many were granted.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills|Creation")
	int32 ApplyBackground(FName BackgroundId, const TArray<FName>& ChosenSkillIds);

	/**
	 * Skills that suit this character's stats, best fit first, each with a
	 * player-facing reason.
	 *
	 * The reason matters as much as the ordering: a recommendation a new player
	 * does not understand is just a default, and the point of suggesting by stats
	 * is to teach them what their numbers are for.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills|Creation")
	TArray<FDCCSkillRecommendation> GetRecommendedSkills(int32 Count = 4) const;

	/**
	 * Server only. Grants everything in StartingSkillIds from SkillTable.
	 *
	 * Public so a level-up, a sponsor drop or the DM client can re-run it after
	 * changing the list, rather than this being a one-shot at BeginPlay.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills")
	int32 GrantStartingSkills();

	/** Fires on the server and on every client that receives the activation. */
	UPROPERTY(BlueprintAssignable, Category = "Skills")
	FDCCSkillActivated OnSkillActivated;

	/**
	 * Fires when a skill gains a Rank. The announcement moment - the System AI
	 * telling the crawler they have got better at something is exactly the beat
	 * the tone bible wants, so it is surfaced rather than left implicit.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Skills")
	FDCCSkillAdvanced OnSkillAdvanced;

	/** Looks the definition up in SkillTable. Works for skills this character does not know. */
	UFUNCTION(BlueprintPure, Category = "Skills")
	bool FindSkill(FName SkillId, FDCCSkillDef& OutSkill) const;

	UFUNCTION(BlueprintPure, Category = "Skills")
	bool IsSkillKnown(FName SkillId) const;

	/** This character's Rank in the skill, or 0 if untrained. */
	UFUNCTION(BlueprintPure, Category = "Skills")
	int32 GetSkillRank(FName SkillId) const;

	UFUNCTION(BlueprintPure, Category = "Skills")
	bool HasAdvancementMark(FName SkillId) const;

	/**
	 * Server only. Marks a skill as used so it is eligible for advancement.
	 *
	 * Marks on attempt, not on success - failing at something is how you learn it,
	 * and the published rule is explicit that both outcomes count.
	 *
	 * Public because skill checks happen outside this component too: a climb
	 * point rolls Climbing and has to mark it, and any future trap, lock or
	 * social check will need the same.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills")
	void MarkSkillUsed(FName SkillId);

	/**
	 * Server only. Registers an untrained attempt at a Skill this character does
	 * not know, so it becomes a candidate to be learned outright on the next
	 * RunSkillAdvancement - the external-caller half of the untrained-attempt
	 * flow ActivateSkillInternal already does for cast Skills. A social check,
	 * a trap, a lock: anything resolved outside this component calls this
	 * instead of MarkSkillUsed when the Skill isn't already known.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills")
	void RecordUntrainedAttempt(FName SkillId);

	/**
	 * Server only. Rolls advancement for every marked skill, then clears all
	 * marks - including on skills that failed their roll, exactly as the
	 * published rule specifies.
	 *
	 * Called when an encounter is cleared. That is this game's stand-in for the
	 * tabletop's "every two hours of play / end of each floor", chosen because it
	 * is a beat the players already feel as an ending and it keeps progress
	 * visible within a single session.
	 *
	 * Returns how many skills gained a Rank.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills")
	int32 RunSkillAdvancement();

	/** Seconds until usable again, or 0 if ready. Valid on server and owning client. */
	UFUNCTION(BlueprintPure, Category = "Skills")
	float GetRemainingCooldown(FName SkillId) const;

	/** Full pre-flight check. Use this to drive HUD state. */
	UFUNCTION(BlueprintPure, Category = "Skills")
	EDCCSkillFailure CanActivate(FName SkillId, AActor* Target) const;

	/**
	 * This character's actual reach with a skill: the authored Range plus
	 * RangePerRank for every Rank above the first.
	 *
	 * Public because the HUD wants it too - a throw whose range grows with
	 * practice is only satisfying if the player can SEE it grow, so the skill
	 * menu shows the number this returns rather than the row's raw Range.
	 */
	UFUNCTION(BlueprintPure, Category = "Skills")
	float GetEffectiveRange(const FDCCSkillDef& Skill) const;

	/**
	 * Ask to use a skill. Safe to call from a client - it routes to the server
	 * rather than resolving locally. This is what input and the phone HUD call.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills")
	void TryActivateSkill(FName SkillId, AActor* Target);

	/**
	 * Server only. Grants a skill at runtime - sponsor drops, level ups, DM fiat,
	 * or earning it by having attempted it untrained.
	 *
	 * Granting a skill already known raises it to InitialRank if that is higher,
	 * rather than failing or stacking a duplicate entry.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills")
	bool GrantSkill(FName SkillId, int32 InitialRank = 1);

	UFUNCTION(BlueprintCallable, Category = "Skills")
	bool RemoveSkill(FName SkillId);

protected:
	virtual void BeginPlay() override;

	UFUNCTION(Server, Reliable)
	void Server_ActivateSkill(FName SkillId, AActor* Target);

	/** Server only. Does the actual work once the request has been validated. */
	FDCCSkillResult ActivateSkillInternal(const FDCCSkillDef& Skill, AActor* Target);

	/** Everyone the skill lands on, given its targeting mode. */
	friend class ADCCCharacterBase; // the friendly-fire check asks who a spell would catch
	void GatherTargets(const FDCCSkillDef& Skill, AActor* Target, TArray<ADCCCharacterBase*>& OutTargets) const;

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_SkillActivated(const FDCCSkillResult& Result);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_SkillAdvanced(FName SkillId, int32 NewRank);

	/** The owner's own copy of a cooldown the host just started (2026-12-07: guests saw no cooldowns at all; the comment
	 *  on CooldownEndTimes said the client derives its copy, but nothing ever did). */
	UFUNCTION(Client, Reliable)
	void Client_StartCooldown(FName SkillId, float Seconds);

	/** Finds this character's entry for a skill, or null. */
	FDCCKnownSkill* FindKnownSkill(FName SkillId);
	const FDCCKnownSkill* FindKnownSkill(FName SkillId) const;

	/** Server: the effect of a Buff, Debuff, Utility or Summon skill (the skill handlers, 2026-11-28). */
	void ApplyArchetypeEffect(const FDCCSkillDef& Skill, const TArray<class ADCCCharacterBase*>& Targets, int32 Rank, int32 AbilityModifier);

	/** Server: one tick of practice on a known skill (see FDCCKnownSkill::Practice). Rate-limited per skill. */
	void AddPractice(FDCCKnownSkill& Known);
	/** Server: add this much of a Rank's practice bar and land the Rank if it fills. No rate limit; callers decide. */
	void GainPractice(FDCCKnownSkill& Known, float Amount);
	/** Server clock of the last practice tick, per skill. */
	TMap<FName, double> LastPracticeAt;
	/** Practice ticks on a skill not known yet. Enough of them and it is learned at Rank 1 (learning by doing). */
	TMap<FName, int32> UntrainedTicks;

public:
	/** Seconds between practice ticks on one skill, and how many ticks a Rank takes: Base + PerRank x Rank. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skills|Practice")
	float PracticeInterval = 2.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skills|Practice")
	float PracticeTicksBase = 10.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skills|Practice")
	float PracticeTicksPerRank = 8.0f;
	/** Untrained practice ticks before a skill is simply learned (driving a car teaches Piloting). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skills|Practice")
	int32 UntrainedTicksToLearn = 5;

	/**
	 * Server. Perception is trained by seeing new places (2026-11-29). Tell this component the crawler is somewhere; the
	 * first time it is somewhere with this id, ever (the list is saved), that is a step of Perception practice. The skill
	 * itself is learned after PlacesToLearn different places. Returns true if the place was new.
	 * Label is shown to the player when given ("Noticed: Upper Workings").
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills")
	bool NoticePlace(FName PlaceId, const FString& Label = FString());

	/** Every place this crawler has noticed, across sessions (part of the save). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Skills|Perception")
	TArray<FName> SeenPlaces;
	/**
	 * The crawlers this one has met, one encoded string each (DCCDossier::Encode). Part of the save, and sent to the
	 * owner only so the Crawlers page can read it. Rival crawlers are a number, so a line here rebuilds the whole
	 * person: look, name, history.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Skills|Met")
	TArray<FString> MetBook;

	/** Server. First sight of a rival crawler adds them with where you were; each later one counts a re-meeting. True if new. */
	bool MeetCrawler(int32 Code, const FString& Name, const FString& Place);
	/** Server. Marks what you now know about them (DCCDossier::EMetFlags). */
	void LearnAbout(int32 Code, int32 Flags);
	/** What this crawler (by rival look code) thinks of you, -100..100; 0 if you have never met. Readable on the owner too. */
	int32 GetWarmth(int32 Code) const;
	/** Server. Moves it, remembers why, and creates the entry if they have not been met. Returns the new value. */
	int32 AddWarmth(int32 Code, const FString& Name, int32 Delta, const FString& Why);
	/**
	 * Which belt slot (1-9) a skill is pinned to, as "SkillId|Slot" (2026-11-30, Zoe: "let the player change the skill's
	 * button number on the hot bar, kind of like WoW"). Saved, and sent to the owner. A skill with no pin takes the belt's
	 * usual order; a pinned one sits at its number (or the end of the belt, if the belt is shorter).
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Skills|Belt")
	TArray<FString> BeltPins;

	/** The slot a skill is pinned to, 0 if none. */
	int32 GetBeltPin(FName SkillId) const;
	/** Pin SkillId to Slot (1-9); 0 clears it. Whoever held that slot is unpinned (they swap back to the belt's order). */
	UFUNCTION(Server, Reliable)
	void Server_SetBeltPin(FName SkillId, int32 Slot);
	/** Pin anything on the belt (ADCCCharacterBase::BeltPinKey) to Slot 1-9; 0 lets it go back to the usual order and -1
	 *  takes it off the belt (2026-12-07, drag and drop on the inventory page). Whoever held that slot is unpinned. */
	UFUNCTION(Server, Reliable)
	void Server_SetBeltKey(const FString& Key, int32 Slot);

	/** Potions drink themselves in a fight (ADCCCharacterBase::TickAutoPotions). Saved; the button is by the belt. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Skills|Belt")
	bool bAutoPotions = true;
	UFUNCTION(Server, Reliable)
	void Server_SetAutoPotions(bool bOn);

	/** Server. How they ended up ("Died on the Mountain", "Alive when the floor ended"). */
	void SetFate(int32 Code, const FString& Fate);

	/** How many different places teach Perception at all. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skills|Perception")
	int32 PlacesToLearn = 3;
	/** New places a Rank takes: Base + Step x Rank. Rank 1 is 5 more, Rank 3 another 9. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skills|Perception")
	float PlacesPerRankBase = 3.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skills|Perception")
	float PlacesPerRankStep = 2.0f;

	/** Every known skill, for the HUD's practice bar. */
	const TArray<FDCCKnownSkill>& GetKnownSkills() const { return KnownSkills; }

protected:

	/**
	 * Archetypes this component does not resolve itself land here, with the
	 * definition and the gathered targets already worked out. Implement in
	 * Blueprint per EffectTag.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Skills", meta = (DisplayName = "On Skill Effect"))
	void BP_OnSkillEffect(const FDCCSkillDef& Skill, const TArray<AActor*>& Targets);

	/** Cosmetic hook - montages, VFX, sound. Runs on every machine. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Skills", meta = (DisplayName = "On Skill Played"))
	void BP_OnSkillPlayed(const FDCCSkillResult& Result);

	/**
	 * Spawns the skill's authored cast and impact Niagara systems.
	 *
	 * Purely cosmetic and skipped entirely on a dedicated server. Called from the
	 * multicast so every machine plays it, rather than from the server-side
	 * resolution where only the host would see anything.
	 */
	void PlaySkillEffects(const FDCCSkillResult& Result);

private:
	ADCCCharacterBase* GetOwningCharacter() const;
	UDCCStatsComponent* GetOwnerStats() const;

	/**
	 * Cooldown end times keyed by skill, in world seconds.
	 *
	 * Server-side truth. Not replicated as a map: a guest's own copy arrives by
	 * Client_StartCooldown when the host starts one.
	 */
	TMap<FName, float> CooldownEndTimes;

	/**
	 * Skills attempted untrained since the last advancement roll.
	 *
	 * Server-side only. This is how a crawler *earns* a skill they were never
	 * given: try something you cannot do, and one of those attempts may stick.
	 * Deliberately cleared alongside the advancement marks, because the published
	 * rule is explicit that untrained attempts cannot be banked between sessions.
	 */
	TSet<FName> UntrainedAttempts;
};

#pragma once

#include "CoreMinimal.h"
#include "Dialogue/DCCDialogueNPC.h"
#include "DCCTalkShowHost.generated.h"

/**
 * Hiss Cranson, host of PRIMETIME, at his desk in the Den (2026-11-23, Zoe: "a talk show NPC with many voice
 * lines and they can introduce the players and show them the fame meter and everything like that").
 *
 * Walk up to the stage and he runs a segment: an opener, each crawler in the room introduced by name with a reaction
 * to their Fame (or their Integrity strikes), two explainers about the LIVE corner and the Fame track, a tip about
 * something new, and a sign-off. Between segments an idle quip, then a fresh segment if anyone is still there.
 * Lines and tags come from SourceArt/Voice/NPC/talkshow_lines.json (Tools/gen_talkshow_lines.py), voices from
 * SourceArt/Voice/NPC/Hiss/VO_<row>.wav. The script is built on each machine for its own player, like the impound
 * staff. Spawned by ADCCArcadeLobby::ServerBegin; the set and the FAME BOARD are ADCCArcadeLobby::BuildTalkShow.
 */
UCLASS()
class DUNGEONCRAWLERDENVER_API ADCCTalkShowHost : public ADCCDialogueNPC
{
	GENERATED_BODY()

public:
	ADCCTalkShowHost();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BuildScript() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:
	/** Talk (E). With his "!" up it starts BOYTHROB; after it, "can I keep the suit?". */
	virtual void SayNextLine() override;
	virtual void PlayerTalk() override;
	// ---- BOYTHROB (2026-12-03, Zoe: "make it so that he has some notification above his head after the first floor is
	// marked as completed by at least 3/6 players. Then when we go talk to him it plays some dialogue ... telling us
	// congratulations on getting past the first floor, and that occasionally sponsors ask to see us show a little pizzaz
	// before they take us on. This time... He isn't asking. He snaps and in a cloud of dust or smoke ... we are transformed
	// into our outfits, looking at our hands and then at each other. No equipment ... Afterwards give him a dialogue for the
	// 'can I keep the suit' but he makes it clear you don't have nearly enough fame / viewers"). ----
	/** Server, every few seconds: three of the six have cleared Floor One (profiles), and it has not happened yet. */
	UPROPERTY(Replicated)
	bool bFiveOneReady = false;
	/** It has happened for this party (the suit question opens). */
	UPROPERTY(Replicated)
	bool bFiveOneDone = false;
	/** Server clock when he started it; every machine plays the talk, the snap and the change from it. */
	UPROPERTY(Replicated)
	float FiveOneAt = -1.0f;
	/** Server: start it (a crawler pressed Talk while the "!" was up). */
	void ServerStartFiveOne();
protected:

private:
	/** 0 waiting, 1 a full segment is playing, 2 an idle quip is playing. */
	uint8 Phase = 0;
	double NextSegmentAt = 0.0;
	double NextIdleAt = 0.0;
	/** Build an idle quip instead of a segment on the next BuildScript. */
	bool bIdleNext = false;
	UPROPERTY()
	TObjectPtr<class UTextRenderComponent> FiveOneMark;
	double NextReadyCheck = 0.0;
	bool bSeenFiveOne = false;
	bool bSnapped = false;
	bool bLookedAround = false;
	bool bSuitAsked = false;
	bool bTravelled = false;
	float SnapAt = 0.0f; // seconds after FiveOneAt: the end of his three lines
	float SharedNow() const;
	void TickFiveOne();
	void BuildFiveOneScript();
	void BuildSuitScript(class ADCCCharacterBase* Asker);
};

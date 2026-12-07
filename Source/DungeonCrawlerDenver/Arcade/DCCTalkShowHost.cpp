#include "Arcade/DCCTalkShowHost.h"
#include "Arcade/DCCHissHead.h"
#include "Components/StaticMeshComponent.h"
#include "Dialogue/DCCVoiceLines.h"
#include "GameFramework/GameStateBase.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Characters/DCCSynthAudio.h"
#include "Characters/DCCRetargetFix.h"
#include "Arcade/DCCCosmetics.h"
#include "Session/DCCSession.h"
#include "Session/DCCProfile.h"
#include "Net/UnrealNetwork.h"
#include "Materials/MaterialInterface.h"

#include "Arcade/DCCArcade.h"
#include "Arcade/DCCArcadeGames.h"
#include "Arcade/DCCAudience.h"
#include "Arcade/DCCWalletComponent.h"
#include "Animation/AnimationAsset.h"
#include "Characters/DCCCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/TextRenderActor.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	struct FShowLine
	{
		FString Row, Tag, Text;
	};

	/** talkshow_lines.json, read once per run (it is small). */
	const TArray<FShowLine>& ShowLines()
	{
		static TArray<FShowLine> Lines;
		if (!Lines.IsEmpty())
		{
			return Lines;
		}
		const FString Candidates[] = {
			FPaths::Combine(FPaths::ProjectDir(), TEXT("SourceArt/Voice/NPC/talkshow_lines.json")),
			FPaths::Combine(FPaths::ProjectDir(), TEXT("Voice/NPC/talkshow_lines.json")),
		};
		for (const FString& Path : Candidates)
		{
			FString Text;
			TSharedPtr<FJsonObject> Root;
			if (!FFileHelper::LoadFileToString(Text, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
			{
				continue;
			}
			for (const TSharedPtr<FJsonValue>& Value : Root->GetArrayField(TEXT("lines")))
			{
				const TSharedPtr<FJsonObject> O = Value->AsObject();
				Lines.Add({ O->GetStringField(TEXT("row")), O->GetStringField(TEXT("tag")), O->GetStringField(TEXT("text")) });
			}
			if (!Lines.IsEmpty())
			{
				break;
			}
		}
		if (Lines.IsEmpty())
		{
			// No file: he still opens and closes the show, in text.
			Lines.Add({ TEXT("TS_Open_01"), TEXT("OPEN"), TEXT("Good evening, Denver, and welcome to Primetime!") });
			Lines.Add({ TEXT("TS_Fame_02"), TEXT("FAME"), TEXT("Under the viewer count is your Fame bar. Fill it up and a loot box shows up.") });
			Lines.Add({ TEXT("TS_Close_01"), TEXT("CLOSE"), TEXT("That's our show! Stand on a pad to vote for the next game.") });
		}
		return Lines;
	}

	/** A random line with this tag that is not already in Used, or null. */
	const FShowLine* Pick(const FString& Tag, TSet<FString>& Used)
	{
		TArray<const FShowLine*> Pool;
		for (const FShowLine& Line : ShowLines())
		{
			if (Line.Tag == Tag && !Used.Contains(Line.Row))
			{
				Pool.Add(&Line);
			}
		}
		if (Pool.IsEmpty())
		{
			return nullptr;
		}
		const FShowLine* Chosen = Pool[FMath::RandRange(0, Pool.Num() - 1)];
		Used.Add(Chosen->Row);
		return Chosen;
	}
}

ADCCTalkShowHost::ADCCTalkShowHost()
{
	DialogueTable = nullptr; // lines from talkshow_lines.json
	SpeakerId = TEXT("Hiss");
	DisplayName = FText::FromString(TEXT("HISS CRANSON"));
	TalkRadius = 1300.0f;
	PauseBetweenLinesSeconds = 0.6f;
	bLoopWhenExhausted = false;
	SpeechColour = FLinearColor(1.0f, 0.85f, 0.45f);

	// The real Hiss (2026-11-28): the lizard, rigged onto the shared crawler skeleton (Tools/rig_hiss.py, then
	// unify_rig.py, then rebind_mesh_to_shared_frames.py onto CJ's bone axes and repose_to_shared_rest.py into CJ's rest
	// pose, so clips neither twist him nor turn his arms inside out. He idles in his own hunch and talks with his own
	// loop (head nods, a hand gestures), both made on his sculpted pose; HISS_RIG_REPORT.md),
	// so every crawler clip plays on him. A crawler idle at rest and a nod when he
	// talks. The office worker stays as the fallback if the rigged body is missing.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Lizard(TEXT("/Game/DCC/Characters/Hiss/Rigged/SK_HissCranson_Ready.SK_HissCranson_Ready"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> LizardSkin(TEXT("/Game/DCC/Characters/Hiss/SM_HissLizard/Materials/Hiss_Lizard.Hiss_Lizard"));
	static ConstructorHelpers::FObjectFinder<UAnimationAsset> LizardIdle(TEXT("/Game/DCC/Characters/Hiss/Rigged/A_Hiss_Hunch_Anim.A_Hiss_Hunch_Anim"));
	static ConstructorHelpers::FObjectFinder<UAnimationAsset> LizardTalk(TEXT("/Game/DCC/Characters/Hiss/Rigged/A_Hiss_Talk_Anim.A_Hiss_Talk_Anim"));
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(TEXT("/Game/DCC/Characters/NPCs/NPC_office_311/SK_NPC_office_311.SK_NPC_office_311"));
	static ConstructorHelpers::FObjectFinder<UAnimationAsset> Idle(TEXT("/Game/DCC/Characters/NPCs/Anims/NPC_MM_Idle.NPC_MM_Idle"));
	if (Lizard.Succeeded() && Mesh)
	{
		Mesh->SetSkeletalMeshAsset(Lizard.Object);
		if (LizardSkin.Succeeded())
		{
			Mesh->SetMaterial(0, LizardSkin.Object); // the full PBR set; the rig's own import kept only colour and normal
		}
		// His idle is his own sculpted hunch, as a one-pose clip (Tools/repose_to_shared_rest.py): his rest pose is now
		// CJ's arms-out pose, so the shared clips move his limbs the way they move a crawler's.
		IdleAnimation = LizardIdle.Succeeded() ? LizardIdle.Object : nullptr;
		TalkAnimation = LizardTalk.Succeeded() ? LizardTalk.Object : nullptr;
	}
	else
	{
		if (Body.Succeeded() && Mesh)
		{
			Mesh->SetSkeletalMeshAsset(Body.Object);
		}
		if (Idle.Succeeded())
		{
			IdleAnimation = Idle.Object;
		}
	}
}

void ADCCTalkShowHost::BeginPlay()
{
	Super::BeginPlay();
	DCCHissHead::Attach(Mesh); // gentler nods, and now and then a look into the camera (2026-12-06)
	Script.Reset(); // nothing until somebody walks up
	NextLineIndex = 0;
}

void ADCCTalkShowHost::Tick(float DeltaSeconds)
{
	TickFiveOne();
	// With his "!" up he waits to be talked to (his show segments would start it on their own), and once it starts his three
	// lines run by themselves.
	if (bFiveOneReady && FiveOneAt < 0.0f)
	{
		// The dialogue NPC's own tick talks to whoever walks up; Hiss waits for Talk instead.
		ADCCDialogueNPC::Super::Tick(DeltaSeconds);
		return;
	}
	if (FiveOneAt >= 0.0f && !bTravelled)
	{
		// His three lines run on their own; the show's segments wait.
		Super::Tick(DeltaSeconds);
		return;
	}
	// Each machine listens with its own player, like the impound staff.
	int32 Near = 0;
	const UWorld* World = GetWorld();
	if (World)
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			const APawn* Pawn = It->Get() ? It->Get()->GetPawn() : nullptr;
			if (Pawn && Pawn->IsLocallyControlled() && FVector::Dist2D(Pawn->GetActorLocation(), GetActorLocation()) <= TalkRadius)
			{
				++Near;
			}
		}
	}
	ListenerCount = Near;

	const double Now = World ? World->GetTimeSeconds() : 0.0;
	const bool bQuiet = !IsBusyTalking() && !HasMoreToSay();
	if (bQuiet && Phase != 0)
	{
		// A segment ended: a quip in half a minute, the next full segment in a minute and a quarter.
		if (Phase == 1)
		{
			NextIdleAt = Now + 30.0;
			NextSegmentAt = Now + 75.0;
		}
		Phase = 0;
	}
	if (bQuiet && Phase == 0 && Near > 0)
	{
		if (Now >= NextSegmentAt)
		{
			bIdleNext = false;
			BuildScript();
			Phase = 1;
		}
		else if (NextIdleAt > 0.0 && Now >= NextIdleAt)
		{
			NextIdleAt = 0.0;
			bIdleNext = true;
			BuildScript();
			Phase = 2;
		}
	}
	Super::Tick(DeltaSeconds);
}

void ADCCTalkShowHost::BuildScript()
{
	Script.Reset();
	NextLineIndex = 0;
	TSet<FString> Used;
	auto Say = [this](const FShowLine* Line, const FString& Shown)
	{
		if (!Line)
		{
			return;
		}
		FDCCDialogueLine Entry;
		Entry.LineId = FName(*Line->Row);
		Entry.SpeakerId = SpeakerId;
		Entry.Text = FText::FromString(Shown.IsEmpty() ? Line->Text : Shown);
		TArray<FString> Words;
		Line->Text.ParseIntoArrayWS(Words);
		Entry.DisplaySeconds = FMath::Max(3.5f, Words.Num() / 2.6f);
		Script.Add(Entry);
	};

	if (bIdleNext)
	{
		Say(Pick(TEXT("IDLE"), Used), FString());
		return;
	}

	Say(Pick(TEXT("OPEN"), Used), FString());

	// The crawlers in the room, introduced one by one, with what the Fame board says about them.
	int32 Introduced = 0;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ADCCCharacterBase> It(World); It && Introduced < 5; ++It)
		{
			ADCCCharacterBase* Crawler = *It;
			if (!Crawler || !Crawler->IsPlayerControlled() || !Crawler->GetPlayerState())
			{
				continue;
			}
			const FString Name = Crawler->GetPlayerState()->GetPlayerName();
			const FShowLine* Intro = Pick(FString(TEXT("INTRO_")) + Name, Used);
			if (!Intro)
			{
				Intro = Pick(TEXT("INTRO_ANY"), Used);
			}
			Say(Intro, FString());
			const int32 Fame = Crawler->Wallet ? Crawler->Wallet->FameLevel : 0;
			const TCHAR* Tag = Crawler->CheatStrikes > 0 ? TEXT("CHEAT") : Fame < 2 ? TEXT("FAME_LOW") : Fame < 6 ? TEXT("FAME_MID") : TEXT("FAME_HIGH");
			if (const FShowLine* Reaction = Pick(Tag, Used))
			{
				// The words he says, with the number on the card under them.
				Say(Reaction, FString::Printf(TEXT("%s  [%s: FAME %d]"), *Reaction->Text, *Name, Fame));
			}
			++Introduced;
		}
	}

	Say(Pick(TEXT("FAME"), Used), FString());
	Say(Pick(TEXT("FAME"), Used), FString());
	Say(Pick(TEXT("TIP"), Used), FString());
	Say(Pick(TEXT("CLOSE"), Used), FString());
}

// ---- The set, in the Den (built on every machine) and the FAME BOARD behind the desk -------------------------------

FVector ADCCArcadeLobby::TalkShowCenter() const
{
	const float L = FMath::Max(2600.0f, (DCCArcade::Games().Num() - 1) * 500.0f + 1100.0f);
	return GetActorLocation() + FVector(-L + 520.0f, -350.0f, 0.0f);
}

void ADCCArcadeLobby::BuildTalkShow()
{
	const FVector C = TalkShowCenter();
	const FLinearColor Plum(0.18f, 0.06f, 0.22f);
	const FLinearColor Gold(1.0f, 0.75f, 0.25f);
	// A low stage, a back wall, the desk, the guest couch.
	Block(C + FVector(0, 0, 15), FVector(900, 1100, 30), Plum);
	Block(C + FVector(-430, 0, 260), FVector(40, 1100, 520), FLinearColor(0.07f, 0.03f, 0.1f));
	Block(C + FVector(-405, 0, 6), FVector(20, 1100, 12), Gold, 0.0f, false);
	Prop(TEXT("/Game/Dam_city/Meshes/Desk/SM_desk.SM_desk"), C + FVector(-120, -230, 30), 90.0f, FVector(220, 110, 0), true);
	Prop(TEXT("/Game/Beach_house/Meshes/Furniture/Couch/SM_couch.SM_couch"), C + FVector(-80, 250, 30), -90.0f, FVector(260, 110, 0), true);
	// The show's name and the ON AIR light, facing the room (+X).
	Sign(C + FVector(-405, 0, 470), 0.0f, TEXT("PRIMETIME"), FColor(255, 200, 80), 70.0f);
	Sign(C + FVector(-405, 380, 400), 0.0f, TEXT("ON AIR"), FColor(255, 60, 70), 30.0f);
	// The board: everyone's Fame, kept current in TickTalkShow.
	Block(C + FVector(-408, 0, 250), FVector(6, 620, 200), FLinearColor(0.02f, 0.02f, 0.04f), 0.0f, false);
	Sign(C + FVector(-402, 0, 330), 0.0f, TEXT("FAME BOARD"), FColor(255, 214, 120), 26.0f, false);
	FameBoard = Sign(C + FVector(-402, 0, 240), 0.0f, TEXT(" "), FColor(235, 230, 255), 20.0f, false);
	Light(C + FVector(200, 0, 520), FLinearColor(1.0f, 0.85f, 0.6f), 9000.0f, 1400.0f);
	Light(C + FVector(-300, -400, 300), FLinearColor(1.0f, 0.3f, 0.6f), 3000.0f, 700.0f);
	Light(C + FVector(-300, 400, 300), FLinearColor(0.3f, 0.6f, 1.0f), 3000.0f, 700.0f);
}

void ADCCArcadeLobby::TickTalkShow()
{
	const double Now = GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.0;
	ATextRenderActor* Board = FameBoard.Get();
	if (!Board || Now < NextBoardAt)
	{
		return;
	}
	NextBoardAt = Now + 1.0;
	TArray<TPair<int32, FString>> Rows;
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
	{
		if (It->IsPlayerControlled() && It->GetPlayerState() && It->Wallet)
		{
			Rows.Add({ It->Wallet->FameLevel, It->GetPlayerState()->GetPlayerName() });
		}
	}
	Rows.Sort([](const TPair<int32, FString>& A, const TPair<int32, FString>& B) { return A.Key > B.Key; });
	FString Text;
	for (int32 i = 0; i < Rows.Num() && i < 6; ++i)
	{
		Text += FString::Printf(TEXT("%d. %s   FAME %d\n"), i + 1, *Rows[i].Value, Rows[i].Key);
	}
	if (Text.IsEmpty())
	{
		Text = TEXT("nobody famous yet");
	}
	if (UTextRenderComponent* Render = Board->GetTextRender())
	{
		Render->SetText(FText::FromString(Text.TrimEnd()));
	}
}


// ---- BOYTHROB: the "!", his talk, the snap, the costumes, off to the stage (2026-12-03) -----------------------------------

namespace DCCFiveOne
{
	// A finger snap made in code: a sharp click and a little ring.
	const TArray<int16>& Snap()
	{
		static TArray<int16> Pcm;
		if (Pcm.IsEmpty())
		{
			const int32 Rate = 22050;
			Pcm.SetNumUninitialized(int32(Rate * 0.35f));
			FRandomStream Rng(51);
			float Ph = 0.0f;
			for (int32 i = 0; i < Pcm.Num(); ++i)
			{
				const float T = float(i) / Rate;
				Ph += 2.0f * PI * 2400.0f / Rate;
				const float Click = Rng.FRandRange(-1.0f, 1.0f) * FMath::Exp(-T * 90.0f);
				const float Ring = FMath::Sin(Ph) * 0.25f * FMath::Exp(-T * 18.0f);
				Pcm[i] = int16(FMath::Clamp((Click + Ring) * 26000.0f, -32767.0f, 32767.0f));
			}
		}
		return Pcm;
	}

	/** The band member's skin for a crawler (player name), Scott's if they are not in the band. */
	USkeletalMesh* SkinFor(const FString& Name)
	{
		static const TCHAR* Band[] = { TEXT("CJ"), TEXT("Scott"), TEXT("Marcel"), TEXT("Vaughn"), TEXT("Kyle"), TEXT("Zoe") };
		FString Who = TEXT("Scott");
		for (const TCHAR* B : Band)
		{
			if (Name.Equals(B, ESearchCase::IgnoreCase)) { Who = B; }
		}
		return LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/DCC/Characters/Boythrob/%s/SK_Boythrob_%s.SK_Boythrob_%s"), *Who, *Who, *Who));
	}
}

void ADCCTalkShowHost::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCTalkShowHost, bFiveOneReady);
	DOREPLIFETIME(ADCCTalkShowHost, bFiveOneDone);
	DOREPLIFETIME(ADCCTalkShowHost, FiveOneAt);
}

float ADCCTalkShowHost::SharedNow() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? float(State->GetServerWorldTimeSeconds()) : (World ? World->GetTimeSeconds() : 0.0f);
}

void ADCCTalkShowHost::ServerStartFiveOne()
{
	if (!HasAuthority() || !bFiveOneReady || FiveOneAt >= 0.0f)
	{
		return;
	}
	FiveOneAt = SharedNow();
	bFiveOneReady = false;
	bFiveOneDone = true;
	// Everyone in the room has now been in Five One.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (const APlayerController* PC = It->Get())
		{
			DCCProfile::SetForKey(DCCProfile::KeyFor(PC->PlayerState), TEXT("Arcade"), TEXT("FiveOneShown"), 1.0f);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC FiveOne] Hiss starts it"));
}

// Talk: with his "!" up, it asks the host to start the event; after it, "can I keep the suit?"; otherwise his show as before.
void ADCCTalkShowHost::SayNextLine()
{
	if (FiveOneAt < 0.0f && bFiveOneReady)
	{
		return; // with his "!" up he waits for Talk (PlayerTalk); walking up does not start it
	}
	Super::SayNextLine();
}

void ADCCTalkShowHost::PlayerTalk()
{
	if (FiveOneAt < 0.0f && bFiveOneReady)
	{
		if (const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
		{
			if (ADCCCharacterBase* Me = Cast<ADCCCharacterBase>(PC->GetPawn()))
			{
				if (Me->Wallet)
				{
					Me->Wallet->Server_StartFiveOne();
				}
			}
		}
		return;
	}
	// The first Talk after the show: "can I keep the suit?" (once per visit to the Safe Room), whatever he was saying.
	if (FiveOneAt < 0.0f && bFiveOneDone && !bSuitAsked)
	{
		bSuitAsked = true;
		const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
		BuildSuitScript(PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr);
		Phase = 1;
		Super::SayNextLine();
		return;
	}
	SayNextLine();
}

void ADCCTalkShowHost::BuildFiveOneScript()
{
	Script.Reset();
	NextLineIndex = 0;
	SnapAt = 0.0f;
	auto Line = [this](const TCHAR* Row, const TCHAR* Text)
	{
		FDCCDialogueLine Entry;
		Entry.LineId = Row;
		Entry.SpeakerId = SpeakerId;
		Entry.Text = FText::FromString(Text);
		const FString Wav = DCCVoice::FindLine(SpeakerId, Entry.LineId);
		const float Voiced = Wav.IsEmpty() ? 0.0f : DCCVoice::LineSeconds(Wav);
		TArray<FString> Words;
		FString(Text).ParseIntoArrayWS(Words);
		Entry.DisplaySeconds = Voiced > 0.5f ? Voiced + 0.3f : FMath::Max(3.0f, Words.Num() / 2.6f);
		Script.Add(Entry);
		return Entry.DisplaySeconds + PauseBetweenLinesSeconds;
	};
	SnapAt += Line(TEXT("TS_FiveOne_01"), TEXT("Well, well, well. Look who crawled out of the Mountain! Congratulations, crawlers. You made it past Floor One, and the ratings are absolutely glowing."));
	SnapAt += Line(TEXT("TS_FiveOne_02"), TEXT("Now, every so often a sponsor likes to see a little pizzazz before they take you on. A little song. A little dance. A little light emotional damage. Usually, I ask nicely."));
	SnapAt += Line(TEXT("TS_FiveOne_03"), TEXT("This time? I'm not asking."));
	Line(TEXT("TS_FiveOne_04"), TEXT("Places, everyone! You're on in five... one!"));
}

void ADCCTalkShowHost::BuildSuitScript(ADCCCharacterBase* Asker)
{
	Script.Reset();
	NextLineIndex = 0;
	const FString Name = Asker && Asker->GetPlayerState() ? Asker->GetPlayerState()->GetPlayerName() : FString(TEXT("A crawler"));
	const int32 Fame = Asker && Asker->Wallet ? Asker->Wallet->FameLevel : 0;
	FDCCDialogueLine Ask;
	Ask.LineId = NAME_None; // the crawler asks; no voice
	Ask.SpeakerId = SpeakerId;
	Ask.Text = FText::FromString(FString::Printf(TEXT("%s: \"Can I keep the suit?\""), *Name));
	Ask.DisplaySeconds = 2.5f;
	Script.Add(Ask);
	static const TCHAR* Rows[] = { TEXT("TS_Suit_01"), TEXT("TS_Suit_02"), TEXT("TS_Suit_03") };
	static const TCHAR* Texts[] = {
		TEXT("Keep the suit? With those numbers? Sweetheart, that tracksuit has more fans than you do."),
		TEXT("The suit belongs to the network. You want merch, you need a Fame level I can say out loud without laughing."),
		TEXT("Ha! No. Come back when ten thousand people tune in to watch you tie your shoes.") };
	// The quest (2026-12-04): reach FAME SuitFame and the suit is yours. He says it every time, with where you stand.
	const int32 Need = DCCCosmetics::SuitFame;
	if (Fame >= Need)
	{
		FDCCDialogueLine Yes;
		Yes.LineId = NAME_None;
		Yes.SpeakerId = SpeakerId;
		Yes.Text = FText::FromString(FString::Printf(TEXT("FAME %d? Fine. FINE. The network says it is yours. Try not to sweat through it on camera.  [The Boythrob outfit is yours: wear it from the shop, under Outfit.]"), Fame));
		Yes.DisplaySeconds = 6.5f;
		Script.Add(Yes);
		return;
	}
	const int32 Pick = FMath::RandRange(0, 2);
	FDCCDialogueLine No;
	No.LineId = Rows[Pick];
	No.SpeakerId = SpeakerId;
	// The words, with the numbers he is laughing at.
	No.Text = FText::FromString(FString::Printf(TEXT("%s  [%s: FAME %d of %d]"), Texts[Pick], *Name, Fame, Need));
	No.DisplaySeconds = 6.0f;
	Script.Add(No);
	FDCCDialogueLine Deal;
	Deal.LineId = NAME_None;
	Deal.SpeakerId = SpeakerId;
	Deal.Text = FText::FromString(FString::Printf(TEXT("But. Hit FAME %d and the suit is yours. I'll even have it dry-cleaned.  [QUEST: KEEP THE SUIT. Every Fame level counts. %d to go.]"), Need, Need - Fame));
	Deal.DisplaySeconds = 6.0f;
	Script.Add(Deal);
}

// Every machine: his "!" (once three of the six have cleared Floor One), and the event itself, from its replicated start.
void ADCCTalkShowHost::TickFiveOne()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const double Real = World->GetTimeSeconds();
	if (HasAuthority() && Real >= NextReadyCheck && FiveOneAt < 0.0f)
	{
		NextReadyCheck = Real + 3.0;
		int32 Cleared = 0, Shown = 0;
		for (const FName& Crawler : DCCSession::Roster())
		{
			Cleared += DCCProfile::GetForKey(Crawler.ToString(), TEXT("Mountain"), TEXT("FloorOneCleared")) >= 1.0f ? 1 : 0;
			Shown += DCCProfile::GetForKey(Crawler.ToString(), TEXT("Arcade"), TEXT("FiveOneShown")) >= 1.0f ? 1 : 0;
		}
		const bool bDev = World->URL.HasOption(TEXT("FiveOneReady")); // dev: show the "!" now
		bFiveOneReady = (Cleared >= 3 || bDev) && (Shown == 0 || bDev);
		bFiveOneDone = Shown > 0;
	}

	// The "!": gold, bobbing over his head.
	if (GetNetMode() != NM_DedicatedServer)
	{
		if (!FiveOneMark)
		{
			FiveOneMark = NewObject<UTextRenderComponent>(this);
			FiveOneMark->SetupAttachment(GetRootComponent());
			FiveOneMark->SetText(FText::FromString(TEXT("!")));
			FiveOneMark->SetHorizontalAlignment(EHTA_Center);
			FiveOneMark->SetVerticalAlignment(EVRTA_TextCenter);
			FiveOneMark->SetWorldSize(90.0f);
			FiveOneMark->SetTextRenderColor(FColor(255, 205, 60));
			FiveOneMark->RegisterComponent();
		}
		const bool bShow = bFiveOneReady && FiveOneAt < 0.0f;
		FiveOneMark->SetVisibility(bShow);
		if (bShow)
		{
			FiveOneMark->SetRelativeLocation(FVector(0.0f, 0.0f, 230.0f + 12.0f * FMath::Sin(Real * 3.0f)));
			if (const APlayerController* PC = World->GetFirstPlayerController())
			{
				FVector Eye;
				FRotator Rot;
				PC->GetPlayerViewPoint(Eye, Rot);
				FiveOneMark->SetWorldRotation(FRotator(0.0f, (Eye - FiveOneMark->GetComponentLocation()).Rotation().Yaw, 0.0f));
			}
		}
	}

	if (FiveOneAt < 0.0f)
	{
		return;
	}
	const float Since = SharedNow() - FiveOneAt;
	if (!bSeenFiveOne)
	{
		bSeenFiveOne = true;
		BuildFiveOneScript();
		Phase = 1;
		ADCCDialogueNPC::SayNextLine();
	}
	// The snap: a click, a cloud on every crawler in the room, and they are in costume, gear gone, looking at their hands.
	if (!bSnapped && Since >= SnapAt)
	{
		bSnapped = true;
		const FVector Here = GetActorLocation();
		DCCSynth::PlayPcm(World, DCCFiveOne::Snap(), 22050, &Here, 1.4f, 1.0f, DCCSynth::Falloff(800.0f, 4000.0f));
		UAnimationAsset* Hands = LoadObject<UAnimationAsset>(nullptr, TEXT("/Game/DCC/Characters/Shared/AnimsFixed/A_DCC_Cast.A_DCC_Cast"));
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			ADCCCharacterBase* Crawler = *It;
			if (!Crawler->IsPlayerControlled() || !Crawler->GetPlayerState() || FVector::Dist(Crawler->GetActorLocation(), Here) > 4000.0f)
			{
				continue;
			}
			const FVector At = Crawler->GetActorLocation();
			if (UNiagaraSystem* Dust = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/NiagaraExamples/FX_Explosions/NS_Dirt_Explosion_Medium.NS_Dirt_Explosion_Medium")))
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Dust, At - FVector(0, 0, 60), FRotator::ZeroRotator, FVector(1.1f));
			}
			if (UNiagaraSystem* Sparkle = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1.NS_Free_Magic_Hit1")))
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Sparkle, At + FVector(0, 0, 40), FRotator::ZeroRotator, FVector(1.3f));
			}
			if (USkeletalMeshComponent* Body = Crawler->GetMesh())
			{
				if (USkeletalMesh* Skin = DCCFiveOne::SkinFor(Crawler->GetPlayerState()->GetPlayerName()))
				{
					Body->SetSkeletalMeshAsset(Skin);
					Body->SetOverlayMaterial(nullptr);
					DCCRetarget::EnsureForMesh(Body);
				}
				// No equipment: everything hung on the body is hidden.
				TArray<USceneComponent*> Hung;
				Body->GetChildrenComponents(true, Hung);
				for (USceneComponent* Child : Hung)
				{
					if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Child))
					{
						Prim->SetVisibility(false, true);
					}
				}
			}
			Crawler->PlayOneShotAnimation(Hands, 2.6f);
		}
	}
	// Then they look at each other.
	if (bSnapped && !bLookedAround && Since >= SnapAt + 2.8f)
	{
		bLookedAround = true;
		UAnimationAsset* Look = LoadObject<UAnimationAsset>(nullptr, TEXT("/Game/DCC/Characters/Shared/AnimsFixed/A_DCC_OA_Alert.A_DCC_OA_Alert"));
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			if (It->IsPlayerControlled() && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 4000.0f)
			{
				It->PlayOneShotAnimation(Look, 3.0f);
			}
		}
	}
	// And out on stage.
	if (HasAuthority() && !bTravelled && Since >= SnapAt + 6.5f)
	{
		bTravelled = true;
		UE_LOG(LogTemp, Log, TEXT("[DCC FiveOne] the party goes on stage"));
		DCCArcade::Travel(World, TEXT("FiveOne"));
	}
}

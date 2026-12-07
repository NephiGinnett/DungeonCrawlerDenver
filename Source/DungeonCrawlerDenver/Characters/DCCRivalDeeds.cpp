#include "Characters/DCCRivalDeeds.h"

#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCCrawlerDossier.h"
#include "Characters/DCCEnemyCharacter.h"
#include "Characters/DCCRivalLook.h"
#include "Combat/DCCGameState.h"
#include "Engine/GameInstance.h"
#include "Progression/DCCPopulationSubsystem.h"
#include "EngineUtils.h"
#include "Skills/DCCSkillComponent.h"
#include "UI/DCCEventLogTypes.h"

namespace
{
	FString FirstName(const ADCCEnemyCharacter* Who)
	{
		const FString Full = Who->DisplayName.ToString();
		int32 Cut = INDEX_NONE;
		Full.FindChar(TEXT('\n'), Cut);
		return Cut > 0 ? Full.Left(Cut) : Full;
	}

	/** The line in front of them in the roster: friends are the crawlers either side of you in the line (rival seeds step by 7919). */
	int32 LineIndex(const ADCCEnemyCharacter* Who)
	{
		int32 Seed = 0, Class = 0;
		DCCRivalLook::Unpack(Who->RivalLookCode, Seed, Class);
		return (Seed - 17) / 7919;
	}

	void Apply(ADCCCharacterBase* Doer, ADCCEnemyCharacter* Who, int32 Delta, const FString& Why)
	{
		if (!Doer->Skills || !Who || Who->RivalLookCode <= 0)
		{
			return;
		}
		const int32 Now = Doer->Skills->AddWarmth(Who->RivalLookCode, FirstName(Who), Delta, Why);
		UE_LOG(LogTemp, Log, TEXT("[DCC Web] %s now %d (%+d): %s"), *FirstName(Who), Now, Delta, *Why);
		if (Now <= DCCDossier::HostileWarmth && !Who->bRivalHostile)
		{
			Who->bRivalHostile = true; // a bad reputation with them: now they will fight you
			if (Doer->Wallet)
			{
				Doer->Wallet->Tell(FString::Printf(TEXT("%s has had enough of you."), *FirstName(Who)));
			}
		}
	}
}

void DCCRivalDeeds::Report(ADCCCharacterBase* Doer, ADCCEnemyCharacter* Target, EDCCDeed Deed, int32 Value)
{
	if (!Doer || !Target || !Doer->HasAuthority() || !Doer->Skills)
	{
		return;
	}
	const FString TargetName = FirstName(Target);
	int32 Delta = 0;
	FString Why;
	bool bTheft = false;
	switch (Deed)
	{
	case EDCCDeed::Traded:           Delta = 2;   Why = TEXT("dealt fairly with them"); break;
	case EDCCDeed::Persuaded:        Delta = 10;  Why = TEXT("talked them round"); break;
	case EDCCDeed::PersuadeFailed:   Delta = -2;  Why = TEXT("tried a line on them that did not land"); break;
	case EDCCDeed::Intimidated:      Delta = -6;  Why = TEXT("leaned on them"); break;
	case EDCCDeed::IntimidateFailed: Delta = -14; Why = TEXT("tried to scare them and failed"); break;
	case EDCCDeed::Stole:            Delta = -(10 + Value / 6); Why = TEXT("robbed them"); bTheft = true; break;
	case EDCCDeed::StoleCaught:      Delta = -(12 + Value / 6); Why = TEXT("got caught with a hand in their things"); bTheft = true; break;
	case EDCCDeed::Gifted:           Delta = 4 + FMath::Min(12, Value / 20); Why = TEXT("gave them something for nothing"); break;
	}
	// The one it happened to: always knows for talk and a failed theft, usually not for a clean one.
	const bool bTargetKnows = Deed != EDCCDeed::Stole || FMath::FRand() < 0.35f;
	if (bTargetKnows)
	{
		Apply(Doer, Target, Delta, Why);
	}

	if (!bTheft)
	{
		return;
	}

	// Who else saw: crawlers with a clear line to the doer (Skyrim's rule: a crime exists only if it was witnessed).
	const bool bLoud = Value >= LoudTheftValue;
	UWorld* World = Doer->GetWorld();
	TArray<ADCCEnemyCharacter*> Saw;
	for (TActorIterator<ADCCEnemyCharacter> It(World); It; ++It)
	{
		ADCCEnemyCharacter* Who = *It;
		if (Who == Target || Who->RivalLookCode <= 0 || Who->bIsAlly || !Who->IsAlive())
		{
			continue;
		}
		if (FVector::DistSquared(Who->GetActorLocation(), Doer->GetActorLocation()) > FMath::Square(1800.0f) || FMath::FRand() > 0.75f)
		{
			continue;
		}
		FCollisionQueryParams Sight(SCENE_QUERY_STAT(WitnessDeed), false);
		Sight.AddIgnoredActor(Who);
		Sight.AddIgnoredActor(Doer);
		FHitResult Blocked;
		if (World->LineTraceSingleByChannel(Blocked, Who->GetActorLocation() + FVector(0, 0, 60), Doer->GetActorLocation() + FVector(0, 0, 60), ECC_Visibility, Sight))
		{
			continue;
		}
		Saw.Add(Who);
	}
	if (bTargetKnows)
	{
		Saw.AddUnique(Target);
	}

	static const TCHAR* CalmLines[] = {
		TEXT("Hey. I saw that. Put it back next time."),
		TEXT("That was theirs. I'm not going to make a thing of it. This time."),
		TEXT("Easy. We all saw. Don't."),
	};
	TSet<const ADCCEnemyCharacter*> Told; // second-hand news reaches a friend once, however many of their friends saw it
	for (ADCCEnemyCharacter* Who : Saw)
	{
		if (Who != Target)
		{
			Apply(Doer, Who, Delta, FString::Printf(TEXT("saw you rob %s"), *TargetName));
		}
		// Their word to you. Small theft is a calm confrontation; a big one is loud, and the whole rock hears it.
		if (Doer->Wallet)
		{
			if (bLoud)
			{
				Doer->Wallet->Tell(FString::Printf(TEXT("%s: \"THIEF! HEY! THAT WASN'T YOURS!\""), *FirstName(Who).ToUpper()));
			}
			else
			{
				Doer->Wallet->Tell(FString::Printf(TEXT("%s: \"%s\""), *FirstName(Who), CalmLines[FMath::Abs(Who->RivalLookCode) % UE_ARRAY_COUNT(CalmLines)]));
			}
		}
		// One hop: the friends either side of them hear it second-hand, at half.
		const int32 Mine = LineIndex(Who);
		for (TActorIterator<ADCCEnemyCharacter> Friend(World); Friend; ++Friend)
		{
			if (*Friend != Who && Friend->RivalLookCode > 0 && !Friend->bIsAlly && FMath::Abs(LineIndex(*Friend) - Mine) == 1 && !Saw.Contains(*Friend) && !Told.Contains(*Friend))
			{
				Told.Add(*Friend);
				Apply(Doer, *Friend, Delta / 2, FString::Printf(TEXT("heard from %s what you did"), *FirstName(Who)));
			}
		}
	}
	// Then somebody comes over (2026-11-30, Zoe): a small theft is a calm word from the nearest witness, who walks up;
	// a big one brings the three nearest, running. They go back to their climb when they have said it.
	if (Saw.Num() > 0)
	{
		Saw.Sort([Doer](const ADCCEnemyCharacter& A, const ADCCEnemyCharacter& B)
		{
			return FVector::DistSquared(A.GetActorLocation(), Doer->GetActorLocation()) < FVector::DistSquared(B.GetActorLocation(), Doer->GetActorLocation());
		});
		const int32 Coming = bLoud ? 3 : 1;
		for (int32 i = 0; i < Saw.Num() && i < Coming; ++i)
		{
			Saw[i]->BeginConfront(Doer, bLoud, bLoud ? 9.0f : 7.0f);
		}
	}
	if (bLoud && Saw.Num() > 0)
	{
		ADCCGameState::Log(Doer, EDCCLogCategory::Announcement, FText::FromString(FString::Printf(
			TEXT("%s was seen lifting %d gold of someone's things. %d crawlers saw. Ratings are up, which is the only reason this is legal."),
			*Doer->GetActorNameOrLabel(), Value, Saw.Num())));
	}
}

void DCCRivalDeeds::RecordFate(ADCCEnemyCharacter* Rival, bool bSurvived, const FString& Cause)
{
	if (!Rival || Rival->RivalLookCode <= 0 || !Rival->HasAuthority())
	{
		return;
	}
	const FString Name = FirstName(Rival);
	if (UGameInstance* GI = Rival->GetGameInstance())
	{
		if (UDCCPopulationSubsystem* Population = GI->GetSubsystem<UDCCPopulationSubsystem>())
		{
			Population->RecordRivalFate(Rival->RivalLookCode, Name, bSurvived, Cause);
		}
	}
	// Every player's file on them says how it ended, so the Crawlers page can tell you who made it.
	for (FConstPlayerControllerIterator It = Rival->GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ADCCCharacterBase* Crawler = It->Get() ? Cast<ADCCCharacterBase>(It->Get()->GetPawn()) : nullptr;
		if (Crawler && Crawler->Skills)
		{
			Crawler->Skills->SetFate(Rival->RivalLookCode, Cause);
		}
	}
}

void DCCRivalDeeds::EndOfFloor(UWorld* World)
{
	if (!World)
	{
		return;
	}
	for (TActorIterator<ADCCEnemyCharacter> It(World); It; ++It)
	{
		if (It->RivalLookCode > 0 && !It->bIsAlly && It->IsAlive())
		{
			RecordFate(*It, true, TEXT("Alive when the floor ended."));
		}
	}
}

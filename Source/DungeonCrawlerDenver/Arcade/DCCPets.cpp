#include "Arcade/DCCPets.h"

#include "Arcade/DCCArcadeArena.h"
#include "Arcade/DCCBoythrob.h"
#include "Arcade/DCCArcadeFrontDoor.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCEnemyCharacter_Cave.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"
#include "Session/DCCProfile.h"

namespace DCCPets
{
	const FName Zophie(TEXT("Zophie"));

	namespace
	{
		struct FPetState
		{
			TWeakObjectPtr<ADCCEnemyCharacter> Body;
			double DiedAt = -1.0;
		};
		TMap<FString, FPetState>& Live()
		{
			static TMap<FString, FPetState> Map;
			return Map;
		}
		double NextCheck = 0.0;
	}

	bool Has(const FString& Key, FName Pet)
	{
		return !Key.IsEmpty() && DCCProfile::GetForKey(Key, TEXT("Pets"), Pet, 0.0f) > 0.5f;
	}

	void Grant(const FString& Key, FName Pet)
	{
		if (!Key.IsEmpty())
		{
			DCCProfile::SetForKey(Key, TEXT("Pets"), Pet, 1.0f);
		}
	}

	bool IsCarried(const FString& Key, FName Pet)
	{
		return !Key.IsEmpty() && DCCProfile::GetForKey(Key, TEXT("PetCarried"), Pet, 0.0f) > 0.5f;
	}

	void SetCarried(const FString& Key, FName Pet, bool bCarried)
	{
		if (!Key.IsEmpty())
		{
			DCCProfile::SetForKey(Key, TEXT("PetCarried"), Pet, bCarried ? 1.0f : 0.0f);
		}
	}

	void Refresh(UWorld* World)
	{
		NextCheck = 0.0;
	}

	void TickArena(ADCCArcadeArena* Arena)
	{
		UWorld* World = Arena ? Arena->GetWorld() : nullptr;
		if (!World || !Arena->HasAuthority() || Arena->IsA<ADCCBoythrobShow>() || Arena->IsA<ADCCArcadeFrontDoor>())
		{
			return;
		}
		const double Now = World->GetTimeSeconds();
		if (Now < NextCheck && NextCheck - Now < 5.0)
		{
			return;
		}
		NextCheck = Now + 2.0;
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			ADCCCharacterBase* Crawler = *It;
			if (!Crawler->IsPlayerControlled() || !Crawler->IsAlive() || !Crawler->GetPlayerState())
			{
				continue;
			}
			const FString Key = DCCProfile::KeyFor(Crawler->GetPlayerState());
			const bool bOwned = Has(Key, Zophie);
			const bool bCarried = bOwned && IsCarried(Key, Zophie);
			if (Crawler->Wallet)
			{
				Crawler->Wallet->PetFlags = (bOwned ? UDCCWalletComponent::PetHasZophie : 0) | (bCarried ? UDCCWalletComponent::PetZophieCarried : 0);
			}
			if (!bOwned)
			{
				continue;
			}
			FPetState& State = Live().FindOrAdd(Key);
			if (bCarried)
			{
				// In the carrier: no body in this game. One that is out goes away (into the carrier), not killed.
				if (ADCCEnemyCharacter* Out = State.Body.Get())
				{
					Out->Destroy();
				}
				State.Body.Reset();
				State.DiedAt = -1.0;
				continue;
			}
			ADCCEnemyCharacter* Pet = State.Body.Get();
			if (Pet && Pet->GetWorld() == World)
			{
				if (Pet->IsAlive())
				{
					State.DiedAt = -1.0;
					Pet->FollowOwner = Crawler;
					continue;
				}
				if (State.DiedAt < 0.0)
				{
					State.DiedAt = Now;
				}
				if (Now - State.DiedAt < RespawnSeconds)
				{
					continue;
				}
			}
			// A new world (the last one went with the level) or a long enough nap: she comes back beside them.
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			const FVector At = Crawler->GetActorLocation() - Crawler->GetActorForwardVector() * 160.0f + Crawler->GetActorRightVector() * 90.0f;
			ADCCEnemyCharacter_Spiderkitten* Kitten = World->SpawnActorDeferred<ADCCEnemyCharacter_Spiderkitten>(
				ADCCEnemyCharacter_Spiderkitten::StaticClass(), FTransform(Crawler->GetActorRotation(), At), nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
			if (!Kitten)
			{
				continue;
			}
			Kitten->bIsAlly = true;
			Kitten->FollowOwner = Crawler;
			Kitten->DisplayName = FText::FromString(FString::Printf(TEXT("Lil' Zophie (%s's)"), *Key));
			Kitten->LeashRadius = FMath::Max(Kitten->LeashRadius, 3000.0f);
			Kitten->FinishSpawning(FTransform(Crawler->GetActorRotation(), At));
			if (!Kitten->GetController())
			{
				Kitten->SpawnDefaultController();
			}
			State.Body = Kitten;
			State.DiedAt = -1.0;
			UE_LOG(LogTemp, Log, TEXT("[DCC Pets] Lil' Zophie joins %s"), *Key);
		}
	}
}

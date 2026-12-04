#include "Session/DCCContinue.h"

#include "Characters/DCCCharacterBase.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/DateTime.h"
#include "Progression/DCCPopulationSubsystem.h"
#include "Session/DCCSaveSystem.h"

namespace
{
	const TCHAR* ContinueSlot = TEXT("Continue");
}

namespace DCCContinue
{
	bool Save(UWorld* World, FName GameId, const FVector& ArenaOrigin, double Elapsed)
	{
		if (!World || World->GetNetMode() == NM_Client)
		{
			return false;
		}
		UDCCContinueSave* Data = Cast<UDCCContinueSave>(UGameplayStatics::CreateSaveGameObject(UDCCContinueSave::StaticClass()));
		if (!Data)
		{
			return false;
		}
		Data->GameId = GameId;
		Data->Elapsed = Elapsed;
		Data->SavedAt = FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M"));
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			const ADCCCharacterBase* Pawn = It->Get() ? Cast<ADCCCharacterBase>(It->Get()->GetPawn()) : nullptr;
			if (!Pawn)
			{
				continue;
			}
			Data->Players.Add(DCCSave::SaveKeyFor(Pawn));
			Data->Spots.Add(Pawn->GetActorLocation() - ArenaOrigin);
			Data->Yaws.Add(Pawn->GetActorRotation().Yaw);
		}
		if (UGameInstance* GI = World->GetGameInstance())
		{
			if (const UDCCPopulationSubsystem* Population = GI->GetSubsystem<UDCCPopulationSubsystem>())
			{
				Data->DeadRivals = Population->GetRivalDead();
			}
		}
		const bool bOk = UGameplayStatics::SaveGameToSlot(Data, ContinueSlot, 0);
		UE_LOG(LogTemp, Log, TEXT("[DCC Continue] saved %s at %.0f s with %d players: %s"), *GameId.ToString(), Elapsed, Data->Players.Num(), bOk ? TEXT("ok") : TEXT("FAILED"));
		return bOk;
	}

	bool Exists()
	{
		return UGameplayStatics::DoesSaveGameExist(ContinueSlot, 0);
	}

	bool Load(FState& Out)
	{
		const UDCCContinueSave* Data = Exists() ? Cast<UDCCContinueSave>(UGameplayStatics::LoadGameFromSlot(ContinueSlot, 0)) : nullptr;
		if (!Data || Data->GameId.IsNone())
		{
			return false;
		}
		Out.GameId = Data->GameId;
		Out.Elapsed = Data->Elapsed;
		Out.Players = Data->Players;
		Out.Spots = Data->Spots;
		Out.Yaws = Data->Yaws;
		Out.DeadRivals = Data->DeadRivals;
		Out.SavedAt = Data->SavedAt;
		return true;
	}

	void Clear()
	{
		if (Exists())
		{
			UGameplayStatics::DeleteGameInSlot(ContinueSlot, 0);
		}
	}
}


namespace DCCDen
{
	uint8 LoadBenchMask()
	{
		const UDCCDenSave* Data = UGameplayStatics::DoesSaveGameExist(TEXT("Den"), 0) ? Cast<UDCCDenSave>(UGameplayStatics::LoadGameFromSlot(TEXT("Den"), 0)) : nullptr;
		return Data ? Data->BenchMask : 0;
	}

	void SaveBenchMask(uint8 Mask)
	{
		if (UDCCDenSave* Data = Cast<UDCCDenSave>(UGameplayStatics::CreateSaveGameObject(UDCCDenSave::StaticClass())))
		{
			Data->BenchMask = Mask;
			UGameplayStatics::SaveGameToSlot(Data, TEXT("Den"), 0);
		}
	}
}

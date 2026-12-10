#include "Session/DCCDm.h"

#include "Characters/DCCCharacterBase.h"
#include "Engine/LocalPlayer.h"
#include "Engine/NetConnection.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CoreMisc.h"
#include "Misc/SecureHash.h"
#include "Session/DCCSaveSystem.h"
#include "Session/DCCSession.h"

namespace
{
	/**
	 * A one-way check value of Zoe's password hash: SHA-1 applied 20000 times to "dcc-dm-v1|<hash>". Written by a script
	 * from the PasswordHash in her itch install's Profile_Zoe.sav (2026-12-09), so neither the password nor the hash is in
	 * the game. A new password needs a new value here: it cannot be changed from the main menu.
	 */
	const TCHAR* const ZoeCheck = TEXT("b9e026e7d93adefb943486299f730203c10d4d86");

	/** dcc.Dm.Strict 1: an editor build behaves like the friend build (no automatic DM, cheats enforced). For tests. */
	TAutoConsoleVariable<int32> CVarStrict(TEXT("dcc.Dm.Strict"), 0,
		TEXT("1: in an editor build, treat the DM and the cheat checks as the packaged game does (for testing)."));

	bool GLocalProven = false;
	bool GCheckedSaved = false;

	bool CheckValueMatches(const FString& WireHash);

	/** Proof on this PC: typed on the main menu this run, or the password this PC remembers for Zoe (saved only after it
	 *  was typed right, by UDCCCharacterSelectWidget::RequireUnlocked). Checked once, lazily. */
	bool LocalProof()
	{
		if (!GLocalProven && !GCheckedSaved)
		{
			GCheckedSaved = true;
			GLocalProven = CheckValueMatches(DCCSession::GetSavedPasswordHash(FName(TEXT("Zoe"))));
			if (GLocalProven)
			{
				UE_LOG(LogTemp, Log, TEXT("[DCC Dm] Zoe's saved password checks out on this PC."));
			}
		}
		return GLocalProven;
	}

	TSet<TWeakObjectPtr<const UPlayer>>& RemoteProven()
	{
		static TSet<TWeakObjectPtr<const UPlayer>> Set;
		return Set;
	}

	bool EditorFree()
	{
#if WITH_EDITOR
		return CVarStrict.GetValueOnGameThread() == 0;
#else
		return false;
#endif
	}

	FString CheckValue(const FString& WireHash)
	{
		FString D = TEXT("dcc-dm-v1|") + WireHash.ToLower();
		uint8 Digest[FSHA1::DigestSize];
		for (int32 i = 0; i < 20000; ++i)
		{
			const FTCHARToUTF8 Utf8(*D);
			FSHA1::HashBuffer(Utf8.Get(), Utf8.Length(), Digest);
			D = BytesToHex(Digest, FSHA1::DigestSize).ToLower();
		}
		return D;
	}

	bool CheckValueMatches(const FString& WireHash)
	{
		const FString Hash = WireHash.TrimStartAndEnd().ToLower();
		if (Hash.Len() != 32)
		{
			return false;
		}
		// The check is slow on purpose; the main menu asks every frame. Remember the last few answers.
		static TMap<FString, bool> Known;
		if (const bool* Seen = Known.Find(Hash))
		{
			return *Seen;
		}
		if (Known.Num() > 16)
		{
			Known.Reset();
		}
		return Known.Add(Hash, CheckValue(Hash).Equals(ZoeCheck, ESearchCase::IgnoreCase));
	}

	/** Stock engine commands that cheat (the friend build is a Development build, so they exist). */
	bool IsEngineCheat(const FString& Word)
	{
		static const TCHAR* const Cheats[] = {
			TEXT("EnableCheats"), TEXT("Cheat"), TEXT("ServerCheat"), TEXT("ke"), TEXT("KismetEvent"), TEXT("ce"),
			TEXT("CauseEvent"), TEXT("SetName"), TEXT("Summon"), TEXT("God"), TEXT("Fly"), TEXT("Ghost"), TEXT("Walk"),
			TEXT("Teleport"), TEXT("Slomo"), TEXT("ChangeSize"), TEXT("DestroyTarget"), TEXT("DestroyAll"),
			TEXT("DestroyAllPawnsExceptTarget"), TEXT("DestroyPawns"), TEXT("PlayersOnly"), TEXT("ViewActor"), TEXT("ToggleDebugCamera"),
		};
		for (const TCHAR* Cheat : Cheats)
		{
			if (Word.Equals(Cheat, ESearchCase::IgnoreCase))
			{
				return true;
			}
		}
		return false;
	}

	/** Every console command passes here before the console runs it (UEngine::Exec asks these first). */
	bool GateDevCommands(UWorld* /*World*/, const TCHAR* Cmd, FOutputDevice& Ar)
	{
		const TCHAR* Stream = Cmd;
		const FString Word = FParse::Token(Stream, false);
		const bool bGuarded = (Word.StartsWith(TEXT("DCC."), ESearchCase::IgnoreCase) && !Word.Equals(TEXT("dcc.Dm.Strict"), ESearchCase::IgnoreCase))
			|| IsEngineCheat(Word);
		if (bGuarded && !DCCDm::AllowDevCommands())
		{
			Ar.Log(TEXT("The DCC commands are the DM's."));
			UE_LOG(LogTemp, Warning, TEXT("[DCC Dm] Refused the console command %s: not the DM."), *Word);
			return true; // handled: nothing else runs it
		}
		return false;
	}
	FStaticSelfRegisteringExec GDevCommandGate(&GateDevCommands);
}

namespace DCCDm
{
	bool IsDmKey(const FString& Key)
	{
		return Key.Equals(TEXT("Zoe"), ESearchCase::IgnoreCase);
	}

	bool CheckDmHash(const FString& WireHash)
	{
		return CheckValueMatches(WireHash);
	}

	void SetLocalProven(bool bProven)
	{
		if (GLocalProven != bProven)
		{
			UE_LOG(LogTemp, Log, TEXT("[DCC Dm] Zoe %s on this PC."), bProven ? TEXT("proven") : TEXT("no longer proven"));
		}
		GLocalProven = bProven;
		GCheckedSaved = true;
	}

	bool IsLocalProven()
	{
		return LocalProof() || EditorFree();
	}

	void MarkRemoteProven(UPlayer* Connection)
	{
		if (Connection)
		{
			RemoteProven().Add(Connection);
		}
	}

	bool IsRemoteProven(const UPlayer* Connection)
	{
		return Connection && RemoteProven().Contains(Connection);
	}

	bool IsProven(const AController* Controller)
	{
		const APlayerController* PC = Cast<APlayerController>(Controller);
		if (!PC)
		{
			return false;
		}
		if (PC->IsLocalController())
		{
			return IsLocalProven();
		}
		return IsRemoteProven(PC->Player);
	}

	bool IsDmCrawler(const ADCCCharacterBase* Crawler)
	{
		if (!Crawler || !Crawler->HasAuthority() || !Crawler->IsLocallyControlled())
		{
			return false;
		}
		if (EditorFree())
		{
			return true;
		}
		return LocalProof() && IsDmKey(DCCSave::SaveKeyFor(Crawler));
	}

	bool AllowDevCommands()
	{
		return IsLocalProven();
	}

	bool IsEditorFree()
	{
		return EditorFree();
	}
}

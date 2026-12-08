#include "Arcade/DCCBoombox.h"

#include "Arcade/DCCWalletComponent.h"
#include "Arcade/DCCArcadeArena.h"
#include "Arcade/DCCBossPanel.h"
#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCSynthAudio.h"
#include "Session/DCCIntegrity.h"
#include "Session/DCCProfile.h"

#include "Async/Async.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "Items/DCCInventoryComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Net/UnrealNetwork.h"
#include "Widgets/SWindow.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <commdlg.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogDCCBoombox, Log, All);

namespace DCCBoombox
{
	namespace
	{
		FString Dir() { return FPaths::ProjectSavedDir() / TEXT("Boombox"); }

		FString Safe(const FString& Key)
		{
			FString Out;
			for (const TCHAR C : Key)
			{
				Out.AppendChar(FChar::IsAlnum(C) ? C : TEXT('_'));
			}
			return Out.IsEmpty() ? FString(TEXT("Crawler")) : Out;
		}

		FString MineSong(const FString& ProfileKey) { return Dir() / FString::Printf(TEXT("Mine_%s.song"), *Safe(ProfileKey)); }
		FString MineInfo(const FString& ProfileKey) { return Dir() / FString::Printf(TEXT("Mine_%s.txt"), *Safe(ProfileKey)); }

		bool GoodExt(const FString& Ext)
		{
			return Ext == TEXT("mp3") || Ext == TEXT("wav") || Ext == TEXT("m4a") || Ext == TEXT("wma");
		}

		FString MakeKey(const TArray<uint8>& Bytes, const FString& Ext)
		{
			return FString::Printf(TEXT("%08x_%d.%s"), FCrc::MemCrc32(Bytes.GetData(), Bytes.Num()), Bytes.Num(), *Ext);
		}

		/** Songs arriving on this machine, by key. */
		TMap<FString, TArray<uint8>>& Arriving()
		{
			static TMap<FString, TArray<uint8>> Map;
			return Map;
		}

		APlayerController* LocalPC(UWorld* World)
		{
			return World ? World->GetFirstPlayerController() : nullptr;
		}

		/** Until when (FPlatformTime) background music stays down: a playing boombox near this PC's crawler pushes it on. */
		double GMusicDownUntil = 0.0;

		UDCCWalletComponent* LocalWallet(UWorld* World)
		{
			const APlayerController* PC = LocalPC(World);
			const ADCCCharacterBase* Me = PC ? Cast<ADCCCharacterBase>(PC->GetPawn()) : nullptr;
			return Me ? Me->FindComponentByClass<UDCCWalletComponent>() : nullptr;
		}

		/** Save a finished song into the cache, if its bytes are what its key says. */
		bool SaveToCache(const FString& Key, const TArray<uint8>& Bytes)
		{
			FString Ext;
			Key.Split(TEXT("."), nullptr, &Ext, ESearchCase::IgnoreCase, ESearchDir::FromEnd);
			if (MakeKey(Bytes, Ext) != Key)
			{
				UE_LOG(LogDCCBoombox, Warning, TEXT("[DCC Boombox] %s arrived damaged; dropped"), *Key);
				return false;
			}
			IFileManager::Get().MakeDirectory(*(Dir() / TEXT("Cache")), true);
			return FFileHelper::SaveArrayToFile(Bytes, *CachePath(Key));
		}
	}

	FString CachePath(const FString& Key)
	{
		return FPaths::ConvertRelativePathToFull(Dir() / TEXT("Cache") / Key);
	}

	bool HaveCached(const FString& Key)
	{
		return ValidKey(Key) && IFileManager::Get().FileSize(*CachePath(Key)) > 0;
	}

	bool ValidKey(const FString& Key)
	{
		if (Key.Len() < 12 || Key.Len() > 40)
		{
			return false;
		}
		FString Left, Ext;
		if (!Key.Split(TEXT("."), &Left, &Ext, ESearchCase::IgnoreCase, ESearchDir::FromEnd) || !GoodExt(Ext))
		{
			return false;
		}
		for (const TCHAR C : Left)
		{
			if (!FChar::IsHexDigit(C) && C != TEXT('_'))
			{
				return false;
			}
		}
		return true;
	}

	bool PickSong(const FString& ProfileKey, FString& Error)
	{
		FString Path;
#if PLATFORM_WINDOWS
		WCHAR File[2048] = { 0 };
		OPENFILENAMEW Dialog;
		FMemory::Memzero(Dialog);
		Dialog.lStructSize = sizeof(Dialog);
		if (GEngine && GEngine->GameViewport)
		{
			if (TSharedPtr<SWindow> Window = GEngine->GameViewport->GetWindow())
			{
				if (Window->GetNativeWindow().IsValid())
				{
					Dialog.hwndOwner = (HWND)Window->GetNativeWindow()->GetOSWindowHandle();
				}
			}
		}
		Dialog.lpstrFilter = L"Songs (*.mp3, *.wav, *.m4a, *.wma)\0*.mp3;*.wav;*.m4a;*.wma\0\0";
		Dialog.lpstrFile = File;
		Dialog.nMaxFile = UE_ARRAY_COUNT(File);
		Dialog.lpstrTitle = L"Pick a song for your boombox";
		Dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
		if (!GetOpenFileNameW(&Dialog))
		{
			return false; // cancelled
		}
		Path = File;
#else
		Error = TEXT("Picking a song needs Windows.");
		return false;
#endif
		return UseSong(ProfileKey, Path, Error);
	}

	bool UseSong(const FString& ProfileKey, const FString& Path, FString& Error)
	{
		const FString Ext = FPaths::GetExtension(Path).ToLower();
		if (!GoodExt(Ext))
		{
			Error = TEXT("The boombox plays mp3, wav, m4a and wma files.");
			return false;
		}
		const int64 Size = IFileManager::Get().FileSize(*Path);
		if (Size <= 0 || Size > MaxBytes)
		{
			Error = FString::Printf(TEXT("That song is too big for the boombox (it takes up to %d MB, so everyone can hear it)."), MaxBytes / (1024 * 1024));
			return false;
		}
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *Path))
		{
			Error = TEXT("That song could not be read.");
			return false;
		}
		IFileManager::Get().MakeDirectory(*Dir(), true);
		const FString Key = MakeKey(Bytes, Ext);
		const FString Title = FPaths::GetBaseFilename(Path).Left(48);
		if (!FFileHelper::SaveArrayToFile(Bytes, *MineSong(ProfileKey))
			|| !FFileHelper::SaveStringToFile(Key + TEXT("\n") + Title, *MineInfo(ProfileKey), FFileHelper::EEncodingOptions::ForceUTF8))
		{
			Error = TEXT("Could not save the song.");
			return false;
		}
		// Your own PC plays your song from the cache like anyone else's, so it starts at once.
		SaveToCache(Key, Bytes);
		return true;
	}

	bool MySong(const FString& ProfileKey, FString& OutKey, FString& OutTitle)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *MineInfo(ProfileKey)))
		{
			return false;
		}
		if (!Text.Split(TEXT("\n"), &OutKey, &OutTitle))
		{
			OutKey = Text;
		}
		OutKey.TrimStartAndEndInline();
		OutTitle.TrimStartAndEndInline();
		return ValidKey(OutKey) && IFileManager::Get().FileSize(*MineSong(ProfileKey)) > 0;
	}

	bool LoadMine(const FString& ProfileKey, TArray<uint8>& OutBytes)
	{
		return FFileHelper::LoadFileToArray(OutBytes, *MineSong(ProfileKey));
	}

	namespace
	{
		/** This PC switched its worn boombox's music off from the belt. */
		bool GMuted = false;
	}

	bool IsWearing(const ADCCCharacterBase* Crawler)
	{
		return Crawler && Crawler->Equipment && Crawler->Equipment->GetEquippedId(EDCCEquipmentSlot::Trinket) == Id;
	}

	bool HasGear(const ADCCCharacterBase* Crawler)
	{
		if (IsWearing(Crawler))
		{
			return true;
		}
		const UDCCInventoryComponent* Bag = Crawler ? Crawler->Inventory.Get() : nullptr;
		return Bag && Bag->Items.ContainsByPredicate([](const FDCCInventoryItem& Item) { return Item.EquipmentItemId == Id; });
	}

	/** Client: this PC's song, cached so the host can be sent it. False (with a notice) when none has been picked here. */
	bool SongToPlay(ADCCCharacterBase* Crawler, const APlayerController* PC, FString& OutKey, FString& OutTitle, bool bTell)
	{
		const FString Key = DCCProfile::KeyFor(PC->PlayerState);
		if (!MySong(Key, OutKey, OutTitle))
		{
			if (bTell)
			{
				Crawler->ShowLocalNotice(NSLOCTEXT("DCC", "BoomboxNoSong", "Your boombox has no song on this PC. Pick one at the Prize Counter (CHANGE SONG)."));
			}
			return false;
		}
		// Make sure the cache has it (a song picked before the cache existed, or a cleared cache).
		if (!HaveCached(OutKey))
		{
			TArray<uint8> Bytes;
			if (LoadMine(Key, Bytes))
			{
				SaveToCache(OutKey, Bytes);
			}
		}
		return true;
	}

	void Use(ADCCCharacterBase* Crawler)
	{
		APlayerController* PC = Crawler ? Cast<APlayerController>(Crawler->GetController()) : nullptr;
		UDCCWalletComponent* Wallet = Crawler ? Crawler->FindComponentByClass<UDCCWalletComponent>() : nullptr;
		if (!PC || !Wallet)
		{
			return;
		}
		// Worn: the belt switches the music off and on.
		if (IsWearing(Crawler))
		{
			GMuted = !GMuted;
			if (GMuted)
			{
				Wallet->Server_Boombox(FString(), FString());
				Crawler->ShowLocalNotice(NSLOCTEXT("DCC", "BoomboxOff", "Boombox off."));
				return;
			}
			FString SongKey, Title;
			if (SongToPlay(Crawler, PC, SongKey, Title, true))
			{
				Wallet->Server_Boombox(SongKey, Title);
				Crawler->ShowLocalNotice(FText::Format(NSLOCTEXT("DCC", "BoomboxOn", "Boombox on: {0}."), FText::FromString(Title)));
			}
			return;
		}
		// In the bag: put it on (the trinket slot).
		if (const UDCCInventoryComponent* Bag = Crawler->Inventory)
		{
			const int32 At = Bag->Items.IndexOfByPredicate([](const FDCCInventoryItem& Item) { return Item.EquipmentItemId == Id; });
			if (At != INDEX_NONE)
			{
				GMuted = false;
				Crawler->DCCEquipItem(At);
				Crawler->ShowLocalNotice(NSLOCTEXT("DCC", "BoomboxWorn", "Boombox on your back. It plays your song; only people near you hear it."));
				return;
			}
		}
		// Owned but nowhere: the host hands a new one over (ServerUse).
		Wallet->Server_Boombox(FString(), FString());
	}

	float MusicScale()
	{
		return FPlatformTime::Seconds() < GMusicDownUntil ? 0.0f : 1.0f;
	}

	bool BossFightOn(const UWorld* World)
	{
		const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		const APawn* Viewer = PC ? PC->GetPawn() : nullptr;
		if (!Viewer)
		{
			return false;
		}
		for (TActorIterator<ADCCArcadeArena> It(const_cast<UWorld*>(World)); It; ++It)
		{
			FDCCBossPanel Panel;
			if (It->GetBossPanel(Viewer, Panel) && Panel.bActive)
			{
				return true;
			}
		}
		return false;
	}

	void TickWorn(ADCCCharacterBase* Crawler)
	{
		if (!Crawler || !Crawler->IsLocallyControlled() || !Crawler->IsPlayerControlled() || !Crawler->GetWorld())
		{
			return;
		}
		static TWeakObjectPtr<ADCCCharacterBase> Last;
		static double NextAt = 0.0;
		const double Now = Crawler->GetWorld()->GetRealTimeSeconds();
		if (Last.Get() != Crawler)
		{
			Last = Crawler;
			NextAt = Now + 2.0; // a new body: its save and gear arrive first
		}
		if (Now < NextAt)
		{
			return;
		}
		NextAt = Now + 3.0;
		UDCCWalletComponent* Wallet = Crawler->Wallet;
		APlayerController* PC = Cast<APlayerController>(Crawler->GetController());
		if (!Wallet || !PC || !Wallet->Owns(Id) || !Crawler->bSaveLoaded || Crawler->bSaveHeld)
		{
			return;
		}
		if (!HasGear(Crawler))
		{
			// Bought before it was a trinket (or lost): the host puts one in the bag.
			Wallet->Server_Boombox(FString(), FString());
			NextAt = Now + 5.0;
			return;
		}
		if (!IsWearing(Crawler) || GMuted)
		{
			return; // the host takes the speaker away by itself once the trinket comes off
		}
		FString SongKey, Title;
		if (!SongToPlay(Crawler, PC, SongKey, Title, false))
		{
			return;
		}
		const ADCCBoombox* Box = ADCCBoombox::FindFor(Crawler);
		if (!Box || Box->SongKey != SongKey)
		{
			Wallet->Server_Boombox(SongKey, Title);
		}
	}

	bool DecodeSong(const FString& Path, TArray<int16>& OutPcm, int32& OutRate, FString& Error)
	{
		OutPcm.Reset();
		OutRate = 0;
#if PLATFORM_WINDOWS
		// Media Foundation, the part of Windows that plays music: it reads the file and hands back plain 16-bit sound,
		// which is mixed down to one channel here (the boombox is one speaker, heard from where it is).
		const HRESULT Co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
		bool bOk = false;
		if (SUCCEEDED(MFStartup(MF_VERSION, MFSTARTUP_LITE)))
		{
			IMFSourceReader* Reader = nullptr;
			if (SUCCEEDED(MFCreateSourceReaderFromURL(*Path, nullptr, &Reader)) && Reader)
			{
				Reader->SetStreamSelection(DWORD(MF_SOURCE_READER_ALL_STREAMS), 0);
				Reader->SetStreamSelection(DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM), 1);
				IMFMediaType* Want = nullptr;
				HRESULT Set = MFCreateMediaType(&Want);
				if (SUCCEEDED(Set) && Want)
				{
					Want->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
					Want->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
					Want->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
					Set = Reader->SetCurrentMediaType(DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM), nullptr, Want);
					Want->Release();
				}
				IMFMediaType* Got = nullptr;
				if (SUCCEEDED(Set) && SUCCEEDED(Reader->GetCurrentMediaType(DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM), &Got)) && Got)
				{
					UINT32 Channels = 0, Rate = 0, Bits = 0;
					Got->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &Channels);
					Got->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &Rate);
					Got->GetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, &Bits);
					Got->Release();
					if (Channels >= 1 && Channels <= 8 && Rate >= 8000 && Rate <= 192000 && Bits == 16)
					{
						OutRate = int32(Rate);
						const int64 Cap = int64(Rate) * 60 * 10; // ten minutes is plenty for a loop
						while (OutPcm.Num() < Cap)
						{
							DWORD Flags = 0;
							IMFSample* Sample = nullptr;
							if (FAILED(Reader->ReadSample(DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM), 0, nullptr, &Flags, nullptr, &Sample)))
							{
								break;
							}
							if (Sample)
							{
								IMFMediaBuffer* Buffer = nullptr;
								if (SUCCEEDED(Sample->ConvertToContiguousBuffer(&Buffer)) && Buffer)
								{
									BYTE* Data = nullptr;
									DWORD Len = 0;
									if (SUCCEEDED(Buffer->Lock(&Data, nullptr, &Len)) && Data)
									{
										const int16* In = reinterpret_cast<const int16*>(Data);
										const int32 Frames = int32(Len / (2 * Channels));
										const int32 At = OutPcm.Num();
										OutPcm.AddUninitialized(Frames);
										for (int32 f = 0; f < Frames; ++f)
										{
											int32 Sum = 0;
											for (UINT32 c = 0; c < Channels; ++c)
											{
												Sum += In[f * Channels + c];
											}
											OutPcm[At + f] = int16(Sum / int32(Channels));
										}
										Buffer->Unlock();
									}
									Buffer->Release();
								}
								Sample->Release();
							}
							if (Flags & (MF_SOURCE_READERF_ENDOFSTREAM | MF_SOURCE_READERF_ERROR))
							{
								break;
							}
						}
						bOk = OutPcm.Num() > OutRate / 4;
						if (!bOk)
						{
							Error = TEXT("the song had no sound in it");
						}
					}
					else
					{
						Error = FString::Printf(TEXT("an odd sound format (%u channels, %u Hz, %u bit)"), Channels, Rate, Bits);
					}
				}
				else
				{
					Error = TEXT("Windows could not turn it into sound");
				}
				Reader->Release();
			}
			else
			{
				Error = TEXT("Windows could not open the file");
			}
			MFShutdown();
		}
		else
		{
			Error = TEXT("Windows media playback is not available on this PC");
		}
		if (SUCCEEDED(Co))
		{
			CoUninitialize();
		}
		return bOk;
#else
		Error = TEXT("songs only play on Windows");
		return false;
#endif
	}

	void ReceiveChunk(const FString& Key, int32 Offset, int32 Total, const TArray<uint8>& Data)
	{
		if (!ValidKey(Key) || Total <= 0 || Total > MaxBytes || HaveCached(Key))
		{
			return;
		}
		TArray<uint8>& Buf = Arriving().FindOrAdd(Key);
		// A send from the start begins again (2026-12-07, Vaughn never heard Zoe's song): the host starts over whenever the
		// boombox is put on again, and the half a song kept from the first send refused every chunk of the new one.
		if (Offset == 0)
		{
			Buf.Reset();
		}
		if (Offset != Buf.Num() || Offset + Data.Num() > Total)
		{
			Arriving().Remove(Key); // out of step: drop it, so the next send from the start is taken
			return;
		}
		Buf.Append(Data);
		if (Buf.Num() == Total)
		{
			SaveToCache(Key, Buf);
			Arriving().Remove(Key);
			UE_LOG(LogDCCBoombox, Log, TEXT("[DCC Boombox] song %s arrived (%d bytes)"), *Key, Total);
		}
	}
}

ADCCBoombox::ADCCBoombox()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicatingMovement(true);
	bAlwaysRelevant = false;
	SetNetCullDistanceSquared(FMath::Square(9000.0f));

	// A plain root, so the model can be turned inside the actor (its speakers face its own Y; the actor faces along X).
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Body->SetCanEverAffectNavigation(false);
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(RootComponent);
	Glow->SetRelativeLocation(FVector(70.0f, 0.0f, 25.0f));
	Glow->SetLightColor(FLinearColor(1.0f, 0.35f, 0.75f));
	Glow->SetIntensity(0.0f);
	Glow->SetAttenuationRadius(260.0f);
	Glow->SetCastShadows(false);
	Glow->bUseInverseSquaredFalloff = false;
	Glow->SetLightFalloffExponent(2.0f);
	// The model (Zoe's, made with Hunyuan3D; imported with Tools/import_glb_pbr.py on 2026-12-07). Without it, a box of
	// basic shapes stands in (BuildLooks).
	if (UStaticMesh* Model = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DCC/Props/Boombox/Boombox/StaticMeshes/Boombox.Boombox")))
	{
		Body->SetStaticMesh(Model);
		bModel = true;
		// About 60 cm across, whatever size it was made at.
		const FBox Box = Model->GetBoundingBox();
		const float Across = FMath::Max3(float(Box.GetSize().X), float(Box.GetSize().Y), 1.0f);
		Body->SetRelativeScale3D(FVector(60.0f / Across));
		Body->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	}
	else if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
	{
		Body->SetStaticMesh(Cube);
		// 56 x 22 x 30 cm: a carry-it-on-your-shoulder size. The engine cube is 100 cm.
		Body->SetRelativeScale3D(FVector(0.22f, 0.56f, 0.30f));
	}
}

void ADCCBoombox::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCBoombox, SongKey);
	DOREPLIFETIME(ADCCBoombox, SongTitle);
	DOREPLIFETIME(ADCCBoombox, bSongReady);
	DOREPLIFETIME(ADCCBoombox, bWorn);
}

void ADCCBoombox::OnRep_Worn()
{
	ApplyWorn();
}

void ADCCBoombox::ApplyWorn()
{
	// Worn, the trinket on the back is what people see (UDCCEquipmentComponent); this is only the speaker.
	Body->SetHiddenInGame(bWorn);
	Body->SetCollisionEnabled(bWorn ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	Glow->SetVisibility(!bWorn);
}

// A placeholder made of basic shapes until the boombox model is imported: a dark body, two speaker cones, a handle.
void ADCCBoombox::BuildLooks()
{
	bLooksBuilt = true;
	if (bModel)
	{
		return;
	}
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	auto Paint = [Base](UStaticMeshComponent* Mesh, const FLinearColor& Colour)
	{
		if (UMaterialInstanceDynamic* Mid = Base ? UMaterialInstanceDynamic::Create(Base, Mesh) : nullptr)
		{
			Mid->SetVectorParameterValue(TEXT("Color"), Colour);
			Mesh->SetMaterial(0, Mid);
		}
	};
	Paint(Body, FLinearColor(0.03f, 0.03f, 0.035f));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	auto Part = [this, &Paint](UStaticMesh* Mesh, const FVector& At, const FRotator& Rot, const FVector& Size, const FLinearColor& Colour)
	{
		if (!Mesh)
		{
			return;
		}
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(Mesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetupAttachment(Body);
		C->SetUsingAbsoluteScale(true);
		C->RegisterComponent();
		// At is in centimetres from the body's centre, along its facing (the body is scaled; the parts are not).
		C->SetWorldLocation(GetActorLocation() + GetActorRotation().RotateVector(At));
		C->SetRelativeRotation(Rot);
		C->SetWorldScale3D(Size);
		Paint(C, Colour);
	};
	const FLinearColor Grille(0.12f, 0.12f, 0.13f);
	const FLinearColor Chrome(0.55f, 0.55f, 0.6f);
	const FLinearColor Neon(1.0f, 0.15f, 0.55f);
	for (const float Y : { -16.0f, 16.0f })
	{
		Part(Cylinder, FVector(11.5f, Y, -1.0f), FRotator(90.0f, 0.0f, 0.0f), FVector(0.2f, 0.2f, 0.02f), Grille);
		Part(Cylinder, FVector(12.5f, Y, -1.0f), FRotator(90.0f, 0.0f, 0.0f), FVector(0.07f, 0.07f, 0.02f), Chrome);
	}
	Part(Cube, FVector(11.5f, 0.0f, 8.0f), FRotator::ZeroRotator, FVector(0.02f, 0.12f, 0.05f), Neon);       // the tape window
	Part(Cube, FVector(0.0f, 0.0f, 21.0f), FRotator::ZeroRotator, FVector(0.03f, 0.42f, 0.03f), Chrome);       // the handle bar
	Part(Cube, FVector(0.0f, -19.5f, 17.0f), FRotator::ZeroRotator, FVector(0.03f, 0.03f, 0.08f), Chrome);
	Part(Cube, FVector(0.0f, 19.5f, 17.0f), FRotator::ZeroRotator, FVector(0.03f, 0.03f, 0.08f), Chrome);
}

ADCCBoombox* ADCCBoombox::FindFor(const AActor* Crawler)
{
	if (!Crawler || !Crawler->GetWorld())
	{
		return nullptr;
	}
	for (TActorIterator<ADCCBoombox> It(Crawler->GetWorld()); It; ++It)
	{
		if (It->GetOwner() == Crawler && !It->IsActorBeingDestroyed())
		{
			return *It;
		}
	}
	return nullptr;
}

void ADCCBoombox::ServerUse(ADCCCharacterBase* Crawler, const FString& Key, const FString& Title)
{
	if (!Crawler || !Crawler->HasAuthority())
	{
		return;
	}
	UDCCWalletComponent* Wallet = Crawler->FindComponentByClass<UDCCWalletComponent>();
	if (!Wallet || !Wallet->Owns(DCCBoombox::Id))
	{
		return;
	}
	// Owned, but no trinket anywhere (bought before it was worn, or sold): one goes in the bag. Only once the crawler's own
	// save is in, so the save's bag cannot land on top of it, and never on loaner gear.
	if (!DCCBoombox::HasGear(Crawler))
	{
		if (Crawler->bSaveLoaded && !Crawler->bSaveHeld && Crawler->Inventory && Crawler->Inventory->AddGearRecord(DCCBoombox::Id))
		{
			Wallet->Tell(TEXT("Your boombox is in your bag. Wear it in the trinket slot (Tab, INVENTORY) and it plays your song."));
		}
		return;
	}
	ADCCBoombox* Box = FindFor(Crawler);
	if (Key.IsEmpty() || !DCCBoombox::IsWearing(Crawler))
	{
		if (Box)
		{
			Box->Destroy(); // switched off, or taken off
		}
		return;
	}
	if (!DCCBoombox::ValidKey(Key))
	{
		return;
	}
	if (!Box)
	{
		FActorSpawnParameters Spawn;
		Spawn.Owner = Crawler;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Box = Crawler->GetWorld()->SpawnActor<ADCCBoombox>(ADCCBoombox::StaticClass(), Crawler->GetActorLocation(), Crawler->GetActorRotation(), Spawn);
		if (!Box)
		{
			return;
		}
		// The speaker rides on the upper back, where the worn boombox is drawn.
		Box->bWorn = true;
		Box->ApplyWorn();
		Box->AttachToComponent(Crawler->GetRootComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		Box->SetActorRelativeLocation(FVector(-25.0f, 0.0f, 45.0f));
	}
	if (Box->SongKey != Key)
	{
		Box->SongKey = Key;
		Box->SongTitle = Title.Left(48);
		Box->Incoming.Reset();
		Box->Sending.Reset();
		Box->SendBytes.Reset();
		// The host may already have it: its own song, or one heard before.
		Box->bSongReady = DCCBoombox::HaveCached(Key);
		Wallet->Tell(Box->bSongReady
			? FString::Printf(TEXT("Boombox playing: %s."), *Box->SongTitle)
			: FString::Printf(TEXT("Boombox playing: %s. You hear it now; the others once the song has reached them."), *Box->SongTitle));
	}
	Box->ForceNetUpdate();
}

void ADCCBoombox::ServerChunk(int32 Offset, int32 Total, const TArray<uint8>& Data)
{
	if (bSongReady || Total <= 0 || Total > DCCBoombox::MaxBytes || Offset != Incoming.Num() || Offset + Data.Num() > Total)
	{
		return;
	}
	Incoming.Append(Data);
	if (Incoming.Num() < Total)
	{
		return;
	}
	if (DCCBoombox::SaveToCache(SongKey, Incoming))
	{
		bSongReady = true;
		ForceNetUpdate();
		UE_LOG(LogDCCBoombox, Log, TEXT("[DCC Boombox] host has %s (%d bytes)"), *SongKey, Total);
	}
	Incoming.Reset();
}

void ADCCBoombox::ServerWant(UDCCWalletComponent* Wallet)
{
	if (!Wallet || !bSongReady || Sending.ContainsByPredicate([Wallet](const FSending& S) { return S.Wallet.Get() == Wallet; }))
	{
		return;
	}
	FSending S;
	S.Wallet = Wallet;
	Sending.Add(S);
}

void ADCCBoombox::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		TickServer(DeltaSeconds);
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		TickClient(DeltaSeconds);
	}
}

void ADCCBoombox::TickServer(float DeltaSeconds)
{
	if (!IsValid(GetOwner()))
	{
		Destroy(); // its owner left
		return;
	}
	if (bWorn && !DCCBoombox::IsWearing(Cast<ADCCCharacterBase>(GetOwner())))
	{
		Destroy(); // the trinket came off
		return;
	}
	if (Sending.IsEmpty())
	{
		SendBytes.Reset();
		return;
	}
	SendClock += DeltaSeconds;
	if (SendClock < DCCBoombox::ChunkEvery)
	{
		return;
	}
	SendClock = 0.0f;
	if (SendBytes.IsEmpty() && !FFileHelper::LoadFileToArray(SendBytes, *DCCBoombox::CachePath(SongKey)))
	{
		Sending.Reset();
		return;
	}
	for (int32 i = Sending.Num() - 1; i >= 0; --i)
	{
		FSending& S = Sending[i];
		UDCCWalletComponent* W = S.Wallet.Get();
		if (!W || S.Offset >= SendBytes.Num())
		{
			Sending.RemoveAt(i);
			continue;
		}
		const int32 N = FMath::Min(DCCBoombox::ChunkBytes, SendBytes.Num() - S.Offset);
		TArray<uint8> Chunk(SendBytes.GetData() + S.Offset, N);
		W->Client_BoomboxChunk(SongKey, S.Offset, SendBytes.Num(), Chunk);
		S.Offset += N;
	}
}

void ADCCBoombox::TickClient(float DeltaSeconds)
{
	if (!bLooksBuilt)
	{
		BuildLooks();
	}
	APlayerController* PC = DCCBoombox::LocalPC(GetWorld());
	const bool bMine = PC && GetOwner() && GetOwner() == PC->GetPawn();
	// The owner's PC sends its song up (a guest's; the host's own song is already in the host's cache).
	if (bMine && !HasAuthority() && !bSongReady)
	{
		if (UploadKey != SongKey)
		{
			UploadKey = SongKey;
			UploadCursor = 0;
			UploadBytes.Reset();
			FFileHelper::LoadFileToArray(UploadBytes, *DCCBoombox::CachePath(SongKey));
		}
		UploadClock += DeltaSeconds;
		if (UploadClock >= DCCBoombox::ChunkEvery && UploadCursor < UploadBytes.Num())
		{
			UploadClock = 0.0f;
			if (UDCCWalletComponent* W = DCCBoombox::LocalWallet(GetWorld()))
			{
				const int32 N = FMath::Min(DCCBoombox::ChunkBytes, UploadBytes.Num() - UploadCursor);
				W->Server_BoomboxChunk(SongKey, UploadCursor, UploadBytes.Num(), TArray<uint8>(UploadBytes.GetData() + UploadCursor, N));
				UploadCursor += N;
			}
		}
	}
	// The glow: a slow breath while it plays, off while it waits for its song.
	PulseClock += DeltaSeconds;
	// Quiet through a boss fight (Zoe, 2026-12-07): paused, and it picks up where it stopped once the fight is over.
	BossCheckClock -= DeltaSeconds;
	if (BossCheckClock <= 0.0f)
	{
		BossCheckClock = 0.5f;
		bBossHush = DCCBoombox::BossFightOn(GetWorld());
		if (Voice)
		{
			Voice->SetPaused(bBossHush);
		}
	}
	const bool bPlaying = Voice && Voice->IsPlaying() && !bBossHush;
	// Up close (the wearer always is), the game's own music steps aside for it.
	if (bPlaying && PC && PC->GetPawn() && FVector::DistSquared(PC->GetPawn()->GetActorLocation(), GetActorLocation()) < FMath::Square(900.0f))
	{
		DCCBoombox::GMusicDownUntil = FPlatformTime::Seconds() + 0.6;
	}
	Glow->SetIntensity(bPlaying ? 6.0f + 4.0f * FMath::Abs(FMath::Sin(PulseClock * PI * 1.85f)) : 1.5f);
	if (SongKey.IsEmpty())
	{
		return;
	}
	if (PlayingKey != SongKey)
	{
		if (!PlayingKey.IsEmpty())
		{
			StopPlaying();
			bAsked = false;
		}
		if (DCCBoombox::HaveCached(SongKey))
		{
			StartPlaying();
		}
		else if (bSongReady && !bAsked)
		{
			if (UDCCWalletComponent* W = DCCBoombox::LocalWallet(GetWorld()))
			{
				bAsked = true;
				W->Server_BoomboxWant(SongKey);
			}
		}
	}
}

void ADCCBoombox::StartPlaying()
{
	PlayingKey = SongKey;
	// Decoded off the game thread (a few seconds of work for a long song), then played from memory.
	const FString Path = FPaths::ConvertRelativePathToFull(DCCBoombox::CachePath(SongKey));
	const FString Key = SongKey;
	TWeakObjectPtr<ADCCBoombox> Weak(this);
	Async(EAsyncExecution::ThreadPool, [Weak, Path, Key]()
	{
		TSharedPtr<FDCCSongLoop, ESPMode::ThreadSafe> Loop = MakeShared<FDCCSongLoop, ESPMode::ThreadSafe>();
		int32 Rate = 0;
		FString Error;
		const bool bOk = DCCBoombox::DecodeSong(Path, Loop->Pcm, Rate, Error);
		AsyncTask(ENamedThreads::GameThread, [Weak, Loop, Rate, bOk, Error, Key]()
		{
			ADCCBoombox* Box = Weak.Get();
			UE_LOG(LogDCCBoombox, Log, TEXT("[DCC Boombox] decoded %s: %s"), *Key,
				bOk ? *FString::Printf(TEXT("%.1f s at %d Hz"), float(Loop->Pcm.Num()) / FMath::Max(1, Rate), Rate) : *FString::Printf(TEXT("FAILED (%s)"), *Error));
			if (!Box || Box->PlayingKey != Key)
			{
				return;
			}
			if (!bOk)
			{
				APlayerController* PC = DCCBoombox::LocalPC(Box->GetWorld());
				if (ADCCCharacterBase* Owner = Cast<ADCCCharacterBase>(Box->GetOwner()); Owner && PC && Owner == PC->GetPawn())
				{
					Owner->ShowLocalNotice(FText::FromString(FString::Printf(TEXT("Your boombox could not play that song: %s. Try another (CHANGE SONG at the Prize Counter)."), *Error)));
				}
				return;
			}
			Box->PlayLoop(Loop, Rate);
		});
	});
}

void ADCCBoombox::PlayLoop(const TSharedPtr<FDCCSongLoop, ESPMode::ThreadSafe>& Loop, int32 Rate)
{
	if (Voice)
	{
		Voice->Stop();
		Voice = nullptr;
	}
	Song = Loop;
	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
	Wave->SetSampleRate(Rate);
	Wave->NumChannels = 1;
	Wave->Duration = INDEFINITELY_LOOPING_DURATION;
	Wave->SoundGroup = SOUNDGROUP_Music;
	Wave->bLooping = false;
	// The audio thread asks for more as it plays; the song wraps round to its start, so it loops with no gap.
	Wave->OnSoundWaveProceduralUnderflow = FOnSoundWaveProceduralUnderflow::CreateLambda([Loop](USoundWaveProcedural* W, int32 Samples)
	{
		const int32 N = Loop->Pcm.Num();
		if (N <= 0 || Samples <= 0)
		{
			return;
		}
		TArray<int16> Buf;
		Buf.SetNumUninitialized(Samples);
		int64 C = Loop->Cursor;
		for (int32 i = 0; i < Samples; ++i)
		{
			Buf[i] = Loop->Pcm[int32(C)];
			C = (C + 1) % N;
		}
		Loop->Cursor = C;
		W->QueueAudio(reinterpret_cast<const uint8*>(Buf.GetData()), Samples * sizeof(int16));
	});
	// Quiet, and only nearby (Zoe: "low volume, only nearby"): full volume within 4.5 m, gone by about 23 m.
	static USoundAttenuation* Near = DCCSynth::Falloff(450.0f, 1800.0f);
	Voice = UGameplayStatics::SpawnSoundAttached(Wave, Body, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset,
		true, 0.5f, 1.0f, 0.0f, Near, nullptr, true);
	UE_LOG(LogDCCBoombox, Log, TEXT("[DCC Boombox] playing %s: %s"), *PlayingKey, Voice ? TEXT("ok") : TEXT("FAILED (no voice)"));
}

void ADCCBoombox::StopPlaying()
{
	if (Voice)
	{
		Voice->Stop();
		Voice = nullptr;
	}
	Song.Reset();
	PlayingKey.Reset();
}

void ADCCBoombox::EndPlay(const EEndPlayReason::Type Reason)
{
	StopPlaying();
	Super::EndPlay(Reason);
}

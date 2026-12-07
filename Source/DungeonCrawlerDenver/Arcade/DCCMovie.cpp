#include "Arcade/DCCMovie.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "FileMediaSource.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "MediaPlayer.h"
#include "MediaSoundComponent.h"
#include "MediaTexture.h"
#include "Misc/Paths.h"

namespace
{
	TWeakObjectPtr<ADCCMoviePlayer> GCurrent;
}

ADCCMoviePlayer::ADCCMoviePlayer()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	bReplicates = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void ADCCMoviePlayer::Play(UWorld* World, const FString& Name)
{
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Movies") / (Name + TEXT(".mp4")));
	if (!IFileManager::Get().FileExists(*Path))
	{
		UE_LOG(LogTemp, Warning, TEXT("[DCC Movie] no file at %s"), *Path);
		return;
	}
	if (ADCCMoviePlayer* Old = GCurrent.Get())
	{
		Old->Destroy();
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;
	if (ADCCMoviePlayer* Movie = World->SpawnActor<ADCCMoviePlayer>(ADCCMoviePlayer::StaticClass(), FTransform::Identity, Params))
	{
		GCurrent = Movie;
		Movie->Start(Path);
	}
}

void ADCCMoviePlayer::Start(const FString& Path)
{
	Player = NewObject<UMediaPlayer>(this);
	Player->PlayOnOpen = true;
	Player->SetLooping(false);
	Texture = NewObject<UMediaTexture>(this);
	Texture->AutoClear = true;
	Texture->ClearColor = FLinearColor::Black;
	Texture->SetMediaPlayer(Player);
	Texture->UpdateResource();
	Sound = NewObject<UMediaSoundComponent>(this);
	Sound->Channels = EMediaSoundChannels::Stereo;
	Sound->bIsUISound = true;
	Sound->bAllowSpatialization = false;
	Sound->SetMediaPlayer(Player);
	Sound->SetupAttachment(GetRootComponent());
	Sound->RegisterComponent();
	Sound->Start();
	Source = NewObject<UFileMediaSource>(this);
	Source->SetFilePath(Path);
	StartedAt = FPlatformTime::Seconds();
	const bool bOpened = Player->OpenSource(Source);
	UE_LOG(LogTemp, Log, TEXT("[DCC Movie] playing %s: %s"), *Path, bOpened ? TEXT("ok") : TEXT("FAILED"));
	if (!bOpened)
	{
		Destroy();
	}
}

void ADCCMoviePlayer::Stop()
{
	if (Player)
	{
		Player->Close();
	}
	if (Sound)
	{
		Sound->Stop();
	}
}

void ADCCMoviePlayer::EndPlay(const EEndPlayReason::Type Reason)
{
	Stop();
	Super::EndPlay(Reason);
}

void ADCCMoviePlayer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Player)
	{
		return;
	}
	bSawPlaying |= Player->IsPlaying();
	const double Age = FPlatformTime::Seconds() - StartedAt;
	// Done: it played and stopped, or it never started in 8 s, or something held it for 10 minutes.
	if ((bSawPlaying && !Player->IsPlaying() && !Player->IsPreparing()) || (!bSawPlaying && Age > 8.0) || Age > 600.0)
	{
		UE_LOG(LogTemp, Log, TEXT("[DCC Movie] finished after %.1f s"), Age);
		Destroy();
	}
}

bool ADCCMoviePlayer::DrawIfPlaying(AHUD* Hud, UCanvas* Canvas)
{
	ADCCMoviePlayer* Movie = GCurrent.Get();
	if (!Movie || !Hud || !Canvas || Movie->GetWorld() != Hud->GetWorld())
	{
		return false;
	}
	// Skip: a click, Space or Esc (only while it plays; the rest of the game's keys are not touched).
	if (APlayerController* PC = Hud->GetOwningPlayerController())
	{
		if (FPlatformTime::Seconds() - Movie->StartedAt > 1.0
			&& (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) || PC->WasInputKeyJustPressed(EKeys::SpaceBar) || PC->WasInputKeyJustPressed(EKeys::Escape)))
		{
			Movie->Destroy();
			return false;
		}
	}
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	Hud->DrawRect(FLinearColor::Black, 0.0f, 0.0f, W, H);
	if (Movie->Texture && Movie->bSawPlaying)
	{
		// Letterboxed to the video's own shape.
		const float VW = FMath::Max(1.0f, Movie->Texture->GetWidth()), VH = FMath::Max(1.0f, Movie->Texture->GetHeight());
		const float Scale = FMath::Min(W / VW, H / VH);
		const float DW = VW * Scale, DH = VH * Scale;
		Hud->DrawTexture(Movie->Texture, (W - DW) * 0.5f, (H - DH) * 0.5f, DW, DH, 0.0f, 0.0f, 1.0f, 1.0f, FLinearColor::White, BLEND_Opaque);
	}
	if (GEngine)
	{
		Hud->DrawText(TEXT("SKIP  [click]"), FLinearColor(1.0f, 1.0f, 1.0f, 0.55f), W - 150.0f, H - 40.0f, GEngine->GetSmallFont(), 1.0f);
	}
	return true;
}

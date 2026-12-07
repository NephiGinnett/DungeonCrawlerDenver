#include "Arcade/DCCArcadeArena.h"
#include "UI/DCCLoadingScreen.h"
#include "GameFramework/GameStateBase.h"
#include "Arcade/DCCPets.h"
#include "Skills/DCCSkillComponent.h"
#include "Arcade/DCCSummons.h"
#include "Arcade/DCCSpray.h"
#include "NavigationSystem.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "Components/BrushComponent.h"
#include "PhysicsEngine/BodySetup.h"
#include "TimerManager.h"
#include "PhysicsEngine/BodySetup.h"
#include "Components/BoxComponent.h"

#include "Arcade/DCCArcade.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "NiagaraActor.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Engine/SkyLight.h"
#include "Engine/PostProcessVolume.h"
#include "Components/PostProcessComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Engine/LocalFogVolume.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextRenderActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Characters/DCCEnemyCharacter.h"
#include "Stats/DCCNoDamage.h"
#include "Engine/GameInstance.h"
#include "GameFramework/GameModeBase.h"
#include "Kismet/GameplayStatics.h"
#include "Progression/DCCPopulationSubsystem.h"
#include "Session/DCCSaveSystem.h"
#include "Arcade/DCCWalletComponent.h"
#include "Characters/DCCRivalDeeds.h"
#include "Characters/DCCCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Misc/Paths.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/GameModeBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Algo/Sort.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Dialogue/DCCDialogueNPC.h"
#include "Arcade/DCCRallyThug.h"
#include "Vehicles/DCCRover.h"

ADCCArcadeArena::ADCCArcadeArena()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.0f;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(false);
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	CubeMesh = Cube.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	ShapeMaterial = Mat.Object;
}

void ADCCArcadeArena::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCArcadeArena, Title);
	DOREPLIFETIME(ADCCArcadeArena, StatusLines);
	DOREPLIFETIME(ADCCArcadeArena, Accent);
	DOREPLIFETIME(ADCCArcadeArena, bRoundOver);
	DOREPLIFETIME(ADCCArcadeArena, SecondsToDecide);
	DOREPLIFETIME(ADCCArcadeArena, VotesAgain);
	DOREPLIFETIME(ADCCArcadeArena, VotesDen);
	DOREPLIFETIME(ADCCArcadeArena, VotersExpected);
	DOREPLIFETIME(ADCCArcadeArena, BossName);
	DOREPLIFETIME(ADCCArcadeArena, BossHealth);
	DOREPLIFETIME(ADCCArcadeArena, NewsLines);
}

void ADCCArcadeArena::AddNews(const FString& Line)
{
	if (!HasAuthority() || Line.IsEmpty())
	{
		return;
	}
	NewsLines.Remove(Line);
	NewsLines.Insert(Line, 0);
	while (NewsLines.Num() > 10)
	{
		NewsLines.RemoveAt(NewsLines.Num() - 1);
	}
}

void ADCCArcadeArena::BeginPlay()
{
	Super::BeginPlay();
	if (!CubeMesh)
	{
		CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	}
	if (!ShapeMaterial)
	{
		ShapeMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	// The whole world is built in this one frame (the Mountain's took 19 s): a loading screen on its own thread meanwhile.
	{
		const DCCArcade::FGame* Game = DCCArcade::Find(GetGameId());
		DCCLoading::Begin(TEXT("DUNGEON CRAWLER DENVER"), Game && Game->Title ? FString(Game->Title).ToUpper() : FString(TEXT("THE SAFE ROOM")));
	}
	SetupSky();
	BuildLocal();
	if (HasAuthority())
	{
		ServerBegin();
		DCCSpray::Restore(this); // the host keeps everyone's tags between sessions
		if (WantsNavmesh())
		{
			GetWorldTimerManager().SetTimer(NavTimer, this, &ADCCArcadeArena::UpdateNavBounds, 4.0f, true, 3.0f);
		}
	}
	DCCLoading::End();
}

void ADCCArcadeArena::NoteWorldSound(const UObject* WorldContext, USoundBase* Sound, const FVector& At)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World || !Sound)
	{
		return;
	}
	for (TActorIterator<ADCCArcadeArena> It(World); It; ++It)
	{
		It->OnWorldSound(Sound, At);
		return;
	}
}

void ADCCArcadeArena::NoteAttack(ADCCCharacterBase* Attacker, ADCCCharacterBase* Target, bool bHit)
{
	UWorld* World = Attacker ? Attacker->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	for (TActorIterator<ADCCArcadeArena> It(World); It; ++It)
	{
		It->OnAttackSeen(Attacker, Target, bHit);
		return;
	}
}

void ADCCArcadeArena::UpdateNavBounds()
{
	// The geometry settles in the first half minute (the casino floor, the Gate dungeon once its seed lands).
	if (++NavChecks >= 10)
	{
		GetWorldTimerManager().ClearTimer(NavTimer);
	}
	UWorld* World = GetWorld();
	UNavigationSystemV1* Nav = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
	if (!Nav)
	{
		if (NavChecks == 1)
		{
			UE_LOG(LogTemp, Warning, TEXT("[DCC Nav] no navigation system in %s: AI keeps to grids and straight lines."), *GetClass()->GetName());
		}
		return;
	}
	// Everything this arena built, except the sky and ground planes far bigger than anywhere anyone walks.
	FBox Box(ForceInit);
	for (const TObjectPtr<AActor>& Piece : LocalActors)
	{
		if (!Piece)
		{
			continue;
		}
		const FBox Bounds = Piece->GetComponentsBoundingBox(true);
		if (Bounds.IsValid && Bounds.GetExtent().GetMax() < 30000.0f)
		{
			Box += Bounds;
		}
	}
	if (!Box.IsValid)
	{
		return;
	}
	Box = Box.ExpandBy(FVector(400.0f, 400.0f, 600.0f));
	if (NavBox.IsValid && NavBox.IsInsideOrOn(Box.Min) && NavBox.IsInsideOrOn(Box.Max))
	{
		return; // already covered
	}
	NavBox = NavBox.IsValid ? NavBox + Box : Box;

	for (const TObjectPtr<AActor>& Old : NavVolumes)
	{
		if (ANavMeshBoundsVolume* Volume = Cast<ANavMeshBoundsVolume>(Old.Get()))
		{
			Nav->OnNavigationBoundsRemoved(Volume);
			Volume->Destroy();
		}
	}
	NavVolumes.Reset();

	// A bounds volume's size normally comes from a brush built in the editor. At runtime there is none, so it gets a
	// box collision shape instead, which is what the brush component measures when it has no brush.
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ANavMeshBoundsVolume* Volume = World->SpawnActor<ANavMeshBoundsVolume>(NavBox.GetCenter(), FRotator::ZeroRotator, Params);
	UBrushComponent* Brush = Volume ? Volume->GetBrushComponent() : nullptr;
	if (!Brush)
	{
		return;
	}
	UBodySetup* Shape = NewObject<UBodySetup>(Brush);
	const FVector Size = NavBox.GetSize();
	Shape->AggGeom.BoxElems.Add(FKBoxElem(Size.X, Size.Y, Size.Z));
	Brush->BrushBodySetup = Shape;
	Brush->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Brush->UpdateBounds();
	NavVolumes.Add(Volume);
	Nav->OnNavigationBoundsUpdated(Volume);
	UE_LOG(LogTemp, Log, TEXT("[DCC Nav] %s: navmesh bounds %s (%.0f x %.0f x %.0f)"), *GetClass()->GetName(),
		*NavBox.GetCenter().ToCompactString(), Size.X, Size.Y, Size.Z);
}

void ADCCArcadeArena::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// Hands start empty in the arcade games (Zoe, 2026-11-13). Gear held in the
	// main game stays equipped in the save; it just is not drawn here, where it
	// does nothing. Cosmetics are not on hand sockets, so they still show.
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It && !ShowsHeldGear(); ++It)
	{
		if (USkeletalMeshComponent* Body = It->GetMesh())
		{
			for (USceneComponent* Child : Body->GetAttachChildren())
			{
				const FName Socket = Child ? Child->GetAttachSocketName() : NAME_None;
				if (Socket == TEXT("hand_rSocket") || Socket == TEXT("hand_lSocket"))
				{
					if (!Child->bHiddenInGame)
					{
						Child->SetHiddenInGame(true, true);
					}
				}
			}
		}
	}
	ApplyCharacterShade();
	ClientTick(DeltaSeconds);
	if (!HasAuthority())
	{
		return;
	}
	ServerTick(DeltaSeconds);
	// Perception is trained by seeing new places: once a second, tell each living player's skills where they are.
	TickResume();
	if (ServerTime() >= NextPlaceCheck)
	{
		NextPlaceCheck = ServerTime() + 1.0;
		for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
		{
			if (It->IsPlayerControlled() && It->Skills && It->IsAlive())
			{
				FString Label;
				const FName Place = PlaceFor(*It, Label);
				if (!Place.IsNone())
				{
					It->Skills->NoticePlace(Place, Label);
				}
				// Crawlers you can see are crawlers you have met (the Crawlers page keeps where, and rebuilds their face).
				for (TActorIterator<ADCCEnemyCharacter> Other(GetWorld()); Other; ++Other)
				{
					if (Other->RivalLookCode <= 0 || !Other->IsAlive() || FVector::DistSquared(Other->GetActorLocation(), It->GetActorLocation()) > FMath::Square(4000.0f))
					{
						continue;
					}
					// Met means seen: a clear line between you, the way a witness would need one.
					FCollisionQueryParams Sight(SCENE_QUERY_STAT(MeetRival), false);
					Sight.AddIgnoredActor(*It);
					Sight.AddIgnoredActor(*Other);
					FHitResult Blocked;
					if (GetWorld()->LineTraceSingleByChannel(Blocked, It->GetActorLocation() + FVector(0, 0, 60), Other->GetActorLocation() + FVector(0, 0, 60), ECC_Visibility, Sight))
					{
						continue;
					}
					const FString Full = Other->DisplayName.ToString();
					int32 Cut = INDEX_NONE;
					Full.FindChar(TEXT('\n'), Cut);
					It->Skills->MeetCrawler(Other->RivalLookCode, Cut > 0 ? Full.Left(Cut) : Full, Label.IsEmpty() ? Title : Label);
				}
			}
		}
	}
	DCCSummons::TickArena(this); // the allies summoned in the Den follow their crawler into the next game
	DCCPets::TickArena(this); // pets won from bosses follow their crawler everywhere (2026-12-03)

	// Minigames respawn the dead: nothing else in the project does, and a
	// player stuck with no body for the rest of a round is not a minigame.
	{
		TArray<APlayerController*> Players;
		GetPlayers(Players);
		for (APlayerController* PC : Players)
		{
			if (PC->GetPawn())
			{
				NoPawnSince.Remove(PC);
				continue;
			}
			const double Since = NoPawnSince.FindOrAdd(PC, ServerTime());
			if (ServerTime() - Since > 6.0)
			{
				NoPawnSince.Remove(PC);
				if (AGameModeBase* Mode = GetWorld()->GetAuthGameMode())
				{
					Mode->RestartPlayer(PC);
					OnRespawned(PC);
				}
			}
		}
	}

	if (bRoundOver)
	{
		TickRoundOver();
	}
	else if (ReturnAt > 0.0 && !bTravelling && ServerTime() >= ReturnAt)
	{
		bTravelling = true;
		DCCArcade::Travel(GetWorld(), TEXT("Lobby"));
	}
	else if (ReturnAt > 0.0 && !bTravelling)
	{
		const int32 Left = FMath::CeilToInt(ReturnAt - ServerTime());
		const FString Line = FString::Printf(TEXT("Back to the lobby in %d s"), Left);
		if (StatusLines.IsEmpty() || !StatusLines.Last().StartsWith(TEXT("Back to the lobby")))
		{
			StatusLines.Add(Line);
		}
		else
		{
			StatusLines.Last() = Line;
		}
	}
}

void ADCCArcadeArena::ReturnToLobbyIn(float Seconds)
{
	if (ReturnAt >= 0.0)
	{
		return;
	}
	if (GetGameId().IsNone())
	{
		ReturnAt = ServerTime() + Seconds;
		return;
	}
	ReturnAt = ServerTime() + FMath::Max(20.0f, Seconds);
	bRoundOver = true;
	DCCRivalDeeds::EndOfFloor(GetWorld()); // who made it, for the ledger and every player's Crawlers page
	DCCContinue::Clear();                  // the crawl is over: nothing to continue
	for (TActorIterator<ADCCRover> It(GetWorld()); It; ++It)
	{
		if (It->IsOccupied())
		{
			It->ExitRover();
		}
	}
	RoundVotes.Reset();
	TickRoundOver();
}

void ADCCArcadeArena::CastVote(APlayerController* PC, bool bPlayAgain)
{
	if (bRoundOver && PC && !bTravelling)
	{
		RoundVotes.Add(PC, bPlayAgain);
		TickRoundOver();
	}
}

void ADCCArcadeArena::TickRoundOver()
{
	if (bTravelling)
	{
		return;
	}
	TArray<APlayerController*> Players;
	GetPlayers(Players);
	VotersExpected = Players.Num();
	VotesAgain = 0;
	VotesDen = 0;
	for (APlayerController* PC : Players)
	{
		if (const bool* Vote = RoundVotes.Find(PC))
		{
			(*Vote ? VotesAgain : VotesDen)++;
		}
	}
	SecondsToDecide = FMath::Max(0, FMath::CeilToInt(ReturnAt - ServerTime()));

	const bool bEveryoneVoted = VotersExpected > 0 && VotesAgain + VotesDen >= VotersExpected;
	if (bEveryoneVoted || ServerTime() >= ReturnAt)
	{
		bTravelling = true;
		const bool bAgain = VotesAgain > VotesDen;
		DCCArcade::Travel(GetWorld(), bAgain ? GetGameId() : FName(TEXT("Lobby")));
	}
}

FName ADCCArcadeArena::PlaceFor(const ADCCCharacterBase* Who, FString& OutLabel) const
{
	(void)Who;
	const FName Game = GetGameId();
	OutLabel = Title;
	return Game.IsNone() ? FName(*FString::Printf(TEXT("place_%s"), *GetClass()->GetName())) : FName(*FString::Printf(TEXT("place_%s"), *Game.ToString()));
}

double ADCCArcadeArena::ServerTime() const
{
	// The HOST's clock on every machine (2026-12-05). This used to be each machine's own world clock, which restarts on
	// every level change and drifts whenever one machine hitches: a two-copy test had a guest's cage 17 s ahead of the
	// host's, so the car had left before they boarded (CJ "fell through"), and intros ran on different times. The game
	// state replicates the server's clock; GetServerWorldTimeSeconds is the local clock plus that offset.
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0;
	}
	const AGameStateBase* GS = World->GetGameState();
	return GS ? GS->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
}

void ADCCArcadeArena::GetStartTransforms(TArray<FTransform>& Out) const
{
	for (int32 i = 0; i < 8; ++i)
	{
		Out.Add(FTransform(FRotator::ZeroRotator, GetActorLocation() + FVector(0.0f, (i - 3.5f) * 250.0f, 120.0f)));
	}
}

void ADCCArcadeArena::SpawnStarts()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	PrepareServer();
	TArray<FTransform> Starts;
	GetStartTransforms(Starts);
	// /Engine/Maps/Entry ships with a PlayerStart of its own near the origin. With
	// nobody in the world yet every start is equally "far from other crawlers", so
	// that one won and every arcade game spawned players at it - inside the
	// mountain, in Fourteener (found 2026-11-13). Only the arena's starts count.
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		It->Destroy();
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	int32 Made = 0;
	for (const FTransform& Start : Starts)
	{
		Made += World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), Start, Params) ? 1 : 0;
	}
	UE_LOG(LogTemp, Verbose, TEXT("[DCC Arcade] %s placed %d of %d player starts (first at %s)."), *GetClass()->GetName(), Made, Starts.Num(),
		Starts.IsEmpty() ? TEXT("-") : *Starts[0].GetLocation().ToCompactString());
}

void ADCCArcadeArena::GetPlayers(TArray<APlayerController*>& Out) const
{
	Out.Reset();
	if (const UWorld* World = GetWorld())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			if (APlayerController* PC = It->Get())
			{
				Out.Add(PC);
			}
		}
	}
}

void ADCCArcadeArena::SetupSky()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const FSky Sky = GetSky();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// The empty map has nothing: no sun, no sky, no fog. Each game brings its own.
	if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(Sky.SunPitch, 35.0f, 0.0f), Params))
	{
		Sun->SetReplicates(false);
		if (UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
		{
			Light->SetMobility(EComponentMobility::Movable);
			// Shading pass (2026-11-13, Zoe: "characters look faded out under harsh
			// light"): the sun carries more of the light and the sky fill less, so
			// faces and folds get real shadow instead of flat, even brightness.
			Light->SetIntensity(Sky.SunIntensity * 1.5f);
			Light->SetLightColor(Sky.SunColour);
			Light->SetAtmosphereSunLight(true);
		}
		LocalActors.Add(Sun);
	}
	if (AActor* Atmosphere = World->SpawnActor<ASkyAtmosphere>(ASkyAtmosphere::StaticClass(), FTransform::Identity, Params))
	{
		Atmosphere->SetReplicates(false);
		LocalActors.Add(Atmosphere);
	}
	const FTransform SkyTransform(FRotator::ZeroRotator, FVector(0, 0, 500));
	if (ASkyLight* SkyLight = World->SpawnActorDeferred<ASkyLight>(ASkyLight::StaticClass(), SkyTransform))
	{
		SkyLight->SetReplicates(false);
		if (USkyLightComponent* Light = SkyLight->GetLightComponent())
		{
			Light->SetMobility(EComponentMobility::Movable);
			Light->bRealTimeCapture = true;
			Light->SetIntensity(Sky.SkyIntensity * 0.55f);
		}
		SkyLight->FinishSpawning(SkyTransform);
		LocalActors.Add(SkyLight);
	}
	if (AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(FVector(0, 0, 0), FRotator::ZeroRotator, Params))
	{
		Fog->SetReplicates(false);
		if (UExponentialHeightFogComponent* Component = Fog->GetComponent())
		{
			Component->SetFogDensity(Sky.FogDensity * 0.3f); // the old haze bleached everything past a few metres
			Component->SetFogInscatteringColor(Sky.FogColour);
			if (Sky.FogStart > 0.0f)
			{
				// StartDistance is ignored while volumetric fog is on, so the band would bleach the climb.
				Component->SetVolumetricFog(false);
				Component->SetStartDistance(Sky.FogStart);
			}
		}
		LocalActors.Add(Fog);
	}

	// One unbound post-process volume for the whole arena: a touch darker and
	// more contrasty than auto exposure picks, much less bloom (the glare), a
	// little more colour. Values are gentle on purpose; tune here, not per game.
	if (APostProcessVolume* Grade = World->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator, Params))
	{
		Grade->SetReplicates(false);
		Grade->bUnbound = true;
		FPostProcessSettings& S = Grade->Settings;
		S.bOverride_AutoExposureBias = true;
		S.AutoExposureBias = -0.4f;
		S.bOverride_AutoExposureSpeedUp = true;
		S.AutoExposureSpeedUp = 1.5f;
		S.bOverride_AutoExposureSpeedDown = true;
		S.AutoExposureSpeedDown = 1.0f;
		S.bOverride_BloomIntensity = true;
		S.BloomIntensity = 0.25f;
		S.bOverride_ColorContrast = true;
		S.ColorContrast = FVector4(1.08f, 1.08f, 1.08f, 1.0f);
		S.bOverride_ColorSaturation = true;
		S.ColorSaturation = FVector4(1.1f, 1.1f, 1.1f, 1.0f);
		S.bOverride_VignetteIntensity = true;
		S.VignetteIntensity = 0.3f;
		LocalActors.Add(Grade);
	}
}

AActor* ADCCArcadeArena::Block(const FVector& Center, const FVector& Size, const FLinearColor& Colour, float Yaw, bool bCollide)
{
	UWorld* World = GetWorld();
	if (!World || !CubeMesh)
	{
		return nullptr;
	}
	const FBoxSphereBounds Bounds = CubeMesh->GetBounds();
	const FVector MeshSize = Bounds.BoxExtent * 2.0f;
	const FVector Scale(Size.X / MeshSize.X, Size.Y / MeshSize.Y, Size.Z / MeshSize.Z);
	const FRotator Rotation(0.0f, Yaw, 0.0f);
	const FTransform Transform(Rotation, Center - Rotation.RotateVector(Bounds.Origin * Scale), Scale);

	AStaticMeshActor* Actor = World->SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Transform);
	if (!Actor)
	{
		return nullptr;
	}
	Actor->SetReplicates(false);
	if (UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent())
	{
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetStaticMesh(CubeMesh);
		Mesh->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
		Mesh->SetCastShadow(false);
		if (ShapeMaterial)
		{
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(ShapeMaterial, Mesh);
			Mid->SetVectorParameterValue(TEXT("Color"), Colour);
			Mid->SetVectorParameterValue(TEXT("BaseColor"), Colour);
			Mesh->SetMaterial(0, Mid);
		}
	}
	Actor->FinishSpawning(Transform);
	(BlockSink ? *BlockSink : LocalActors).Add(Actor);
	return Actor;
}

AActor* ADCCArcadeArena::Prop(const TCHAR* MeshPath, const FVector& Base, float Yaw, const FVector& Fit, bool bCollide,
	bool bStretch, float Scale)
{
	UWorld* World = GetWorld();
	const FString Path(MeshPath);
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *(Path + TEXT(".") + FPaths::GetBaseFilename(Path)));
	if (!World || !Mesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("[DCC Arcade] prop mesh not found: %s"), MeshPath);
		return nullptr;
	}
	const FBox Bounds = Mesh->GetBoundingBox();
	const FVector Size = Bounds.GetSize().ComponentMax(FVector(1.0f));
	FVector S(Scale);
	if (bStretch)
	{
		S = FVector(Fit.X > 0 ? Fit.X / Size.X : 1.0f, Fit.Y > 0 ? Fit.Y / Size.Y : 1.0f, Fit.Z > 0 ? Fit.Z / Size.Z : 1.0f) * Scale;
	}
	else if (!Fit.IsNearlyZero())
	{
		float Uniform = TNumericLimits<float>::Max();
		if (Fit.X > 0) { Uniform = FMath::Min(Uniform, Fit.X / Size.X); }
		if (Fit.Y > 0) { Uniform = FMath::Min(Uniform, Fit.Y / Size.Y); }
		if (Fit.Z > 0) { Uniform = FMath::Min(Uniform, Fit.Z / Size.Z); }
		S = FVector(Uniform * Scale);
	}
	const FRotator Rotation(0.0f, Yaw, 0.0f);
	const FVector Center = Bounds.GetCenter() * S;
	const FVector Location = Base - Rotation.RotateVector(FVector(Center.X, Center.Y, 0.0f)) - FVector(0, 0, Bounds.Min.Z * S.Z);
	const FTransform Transform(Rotation, Location, S);

	AStaticMeshActor* Actor = World->SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Transform);
	if (!Actor)
	{
		return nullptr;
	}
	Actor->SetReplicates(false);
	if (UStaticMeshComponent* Component = Actor->GetStaticMeshComponent())
	{
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetStaticMesh(Mesh);
		Component->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
		Component->SetCanEverAffectNavigation(bCollide);
		Component->SetCastShadow(true);
	}
	Actor->FinishSpawning(Transform);
	// Many pack meshes ship with no collision shape, so "BlockAll" on them blocks nothing and players walk through
	// rocks and carts (2026-11-15). Those get an invisible box the size of the mesh.
	if (bCollide && (!Mesh->GetBodySetup() || Mesh->GetBodySetup()->AggGeom.GetElementCount() == 0))
	{
		if (UStaticMeshComponent* Component = Actor->GetStaticMeshComponent())
		{
			UBoxComponent* Box = NewObject<UBoxComponent>(Actor, TEXT("SolidBox"));
			Box->SetupAttachment(Component);
			Box->SetRelativeLocation(Bounds.GetCenter());
			Box->SetBoxExtent(Bounds.GetExtent() * 0.92f, false);
			Box->SetCollisionProfileName(TEXT("BlockAll"));
			Box->SetCanEverAffectNavigation(false);
			Box->RegisterComponent();
			Actor->AddInstanceComponent(Box);
		}
		static TSet<FString> Logged;
		if (!Logged.Contains(Mesh->GetName()))
		{
			Logged.Add(Mesh->GetName());
			UE_LOG(LogTemp, Display, TEXT("[DCC Solid] %s has no collision shape; gave it a box"), *Mesh->GetName());
		}
	}
	(BlockSink ? *BlockSink : LocalActors).Add(Actor);
	return Actor;
}

void ADCCArcadeArena::Paint(AActor* Actor, const TCHAR* MaterialPath)
{
	const FString Path(MaterialPath);
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *(Path + TEXT(".") + FPaths::GetBaseFilename(Path)));
	UStaticMeshComponent* Component = Actor ? Actor->FindComponentByClass<UStaticMeshComponent>() : nullptr;
	if (Material && Component)
	{
		Component->SetMaterial(0, Material);
	}
}

void ADCCArcadeArena::PaintTiled(AActor* Actor, const TCHAR* MaterialPath, float PatchCm)
{
	const FString Path(MaterialPath);
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *(Path + TEXT(".") + FPaths::GetBaseFilename(Path)));
	UStaticMeshComponent* Component = Actor ? Actor->FindComponentByClass<UStaticMeshComponent>() : nullptr;
	if (!Material || !Component)
	{
		return;
	}
	float BaseTile = 0.0f;
	if (!Material->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Tile")), BaseTile) || BaseTile <= 0.0f)
	{
		Component->SetMaterial(0, Material);
		return;
	}
	// Blocks and shapes are the engine's 1 m basic shapes, scaled: the scale is the size in metres. One Tile serves every
	// face, so it is set by the two longest sides (their geometric mean): a tall wall is squeezed a little one way and
	// stretched a little the other, instead of either a lot.
	FVector S = Component->GetComponentScale().GetAbs() * 100.0f;
	float Sides[3] = { S.X, S.Y, S.Z };
	Algo::Sort(Sides);
	const float Longest = FMath::Sqrt(Sides[1] * Sides[2]);
	const float Tile = BaseTile * FMath::Max(1.0f, Longest / FMath::Max(50.0f, PatchCm));
	UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Material, Component);
	Mid->SetScalarParameterValue(TEXT("Tile"), Tile);
	Component->SetMaterial(0, Mid);
	static bool bLogged = false;
	if (!bLogged)
	{
		bLogged = true;
		UE_LOG(LogTemp, Log, TEXT("[DCC Paint] %s base Tile %.2f, a %.0f cm block gets %.2f"), *FPaths::GetBaseFilename(Path), BaseTile, Longest, Tile);
	}
}

void ADCCArcadeArena::TiledBlock(const FVector& Center, const FVector& Size, const FLinearColor& Colour, const TCHAR* MaterialPath,
	float Patch, bool bCollide, bool bSplitZ)
{
	const float Step = FMath::Max(50.0f, Patch);
	const int32 NX = FMath::Max(1, FMath::RoundToInt(Size.X / Step));
	const int32 NY = FMath::Max(1, FMath::RoundToInt(Size.Y / Step));
	const int32 NZ = bSplitZ ? FMath::Max(1, FMath::RoundToInt(Size.Z / Step)) : 1;
	const FVector Piece(Size.X / NX, Size.Y / NY, Size.Z / NZ);
	const FVector Corner = Center - Size * 0.5f;
	for (int32 X = 0; X < NX; ++X)
	{
		for (int32 Y = 0; Y < NY; ++Y)
		{
			for (int32 Z = 0; Z < NZ; ++Z)
			{
				const FVector At = Corner + FVector((X + 0.5f) * Piece.X, (Y + 0.5f) * Piece.Y, (Z + 0.5f) * Piece.Z);
				Paint(Block(At, Piece, Colour, 0.0f, bCollide), MaterialPath);
			}
		}
	}
}

AActor* ADCCArcadeArena::Shape(const TCHAR* ShapeName, const FVector& Center, const FVector& Size, const FLinearColor& Colour,
	const FRotator& Rotation, bool bCollide)
{
	UWorld* World = GetWorld();
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), ShapeName, ShapeName));
	if (!World || !Mesh)
	{
		return nullptr;
	}
	const FBoxSphereBounds Bounds = Mesh->GetBounds();
	const FVector MeshSize = Bounds.BoxExtent * 2.0f;
	const FVector Scale(Size.X / MeshSize.X, Size.Y / MeshSize.Y, Size.Z / MeshSize.Z);
	const FTransform Transform(Rotation, Center - Rotation.RotateVector(Bounds.Origin * Scale), Scale);

	AStaticMeshActor* Actor = World->SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Transform);
	if (!Actor)
	{
		return nullptr;
	}
	Actor->SetReplicates(false);
	if (UStaticMeshComponent* Component = Actor->GetStaticMeshComponent())
	{
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetStaticMesh(Mesh);
		Component->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
		Component->SetCanEverAffectNavigation(bCollide);
		Component->SetCastShadow(false);
		if (ShapeMaterial)
		{
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(ShapeMaterial, Component);
			Mid->SetVectorParameterValue(TEXT("Color"), Colour);
			Mid->SetVectorParameterValue(TEXT("BaseColor"), Colour);
			Component->SetMaterial(0, Mid);
		}
	}
	Actor->FinishSpawning(Transform);
	(BlockSink ? *BlockSink : LocalActors).Add(Actor);
	return Actor;
}

ATextRenderActor* ADCCArcadeArena::Sign(const FVector& Location, float Yaw, const FString& Text, const FColor& Colour, float Size, bool bBoard)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}
	// Long lines wrap at a word (2026-12-03, Zoe: the signs "are starting to cut out"). A line of about 34 big letters or
	// 46 small ones is the most a board reads well at; anything longer used to run off its board.
	FString Wrapped;
	{
		const int32 MaxLine = Size >= 30.0f ? 34 : 46;
		// Greedy wrap at a given width.
		auto WrapAt = [](const TArray<FString>& Words, int32 Limit)
		{
			TArray<FString> Out;
			FString Run;
			for (const FString& Word : Words)
			{
				if (!Run.IsEmpty() && Run.Len() + 1 + Word.Len() > Limit)
				{
					Out.Add(Run);
					Run.Reset();
				}
				Run += Run.IsEmpty() ? Word : TEXT(" ") + Word;
			}
			if (!Run.IsEmpty())
			{
				Out.Add(Run);
			}
			return Out;
		};
		TArray<FString> Lines;
		Text.ParseIntoArray(Lines, TEXT("\n"), false);
		for (int32 L = 0; L < Lines.Num(); ++L)
		{
			FString Piece = Lines[L]; // deliberate double spaces ("THE CAGE  -  DOWN") survive when no wrap is needed
			if (Lines[L].Len() > MaxLine)
			{
				TArray<FString> Words;
				Lines[L].ParseIntoArray(Words, TEXT(" "), true);
				// Even lines, not a full line and a lonely last word: the narrowest width that needs no more lines than
				// the widest allowed one does.
				const int32 Need = WrapAt(Words, MaxLine).Num();
				TArray<FString> Best;
				for (int32 Limit = FMath::DivideAndRoundUp(Lines[L].Len(), Need); Limit <= MaxLine; ++Limit)
				{
					Best = WrapAt(Words, Limit);
					if (Best.Num() <= Need)
					{
						break;
					}
				}
				Piece = FString::Join(Best, TEXT("\n"));
			}
			Wrapped += Piece + (L + 1 < Lines.Num() ? TEXT("\n") : TEXT(""));
		}
	}
	const FTransform Transform(FRotator(0.0f, Yaw, 0.0f), Location);
	ATextRenderActor* Actor = World->SpawnActorDeferred<ATextRenderActor>(ATextRenderActor::StaticClass(), Transform);
	if (!Actor)
	{
		return nullptr;
	}
	Actor->SetReplicates(false);
	UTextRenderComponent* Render = Actor->GetTextRender();
	if (Render)
	{
		Render->SetText(FText::FromString(Wrapped));
		Render->SetTextRenderColor(Colour);
		Render->SetHorizontalAlignment(EHTA_Center);
		Render->SetVerticalAlignment(EVRTA_TextCenter);
		Render->SetWorldSize(Size);
		// Letters glow softly instead of taking the scene's light, so a sign facing away from the sun or into a dark
		// tunnel reads the same as one in full light (they went grey and muddy before). Kept low: the mine and the
		// cavern pin their exposure, and a strong glow there blazes.
		static TWeakObjectPtr<UMaterialInterface> GlowText;
		if (!GlowText.IsValid())
		{
			GlowText = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DCC/Sets/Venue/Backdrops/M_FiveOneText.M_FiveOneText"));
		}
		if (UMaterialInterface* Mat = GlowText.Get())
		{
			if (UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Mat, Actor))
			{
				Mid->SetScalarParameterValue(TEXT("Glow"), 1.0f);
				Render->SetTextMaterial(Mid);
			}
		}
	}
	Actor->FinishSpawning(Transform);
	(BlockSink ? *BlockSink : LocalActors).Add(Actor);
	if (!bBoard)
	{
		return Actor;
	}

	// The plaque: sized to the text as it actually renders (falls back to a letter-count guess), a dark panel, a thin
	// frame in a dimmed shade of the text colour, and a brighter bar along the top. Text faces along its own +X.
	int32 Lines = 1, Longest = 0, Run = 0;
	for (const TCHAR C : Wrapped)
	{
		if (C == TEXT('\n')) { ++Lines; Run = 0; continue; }
		Longest = FMath::Max(Longest, ++Run);
	}
	float TextW = Longest * Size * 0.56f;
	float TextH = Lines * Size * 1.15f;
	if (Render)
	{
		const FVector Measured = Render->GetTextLocalSize();
		if (Measured.Y > 1.0f && Measured.Z > 1.0f)
		{
			TextW = Measured.Y;
			TextH = Measured.Z;
		}
	}
	const float Pad = Size * 0.55f;
	const float Width = TextW + Pad * 2.0f;
	const float Height = TextH + Pad * 1.3f;
	const FVector Back = FRotator(0.0f, Yaw, 0.0f).Vector();
	const FVector Side = FRotator(0.0f, Yaw + 90.0f, 0.0f).Vector();
	// Set back in proportion to the text, so a title's board and its subtitle's board never share a plane (no flicker
	// where stacked signs overlap; they read as one panel).
	const FVector BoardAt = Location - Back * (4.0f + Size * 0.06f);
	Block(BoardAt, FVector(4.0f, Width, Height), FLinearColor(0.035f, 0.032f, 0.04f), Yaw, false);
	const FLinearColor Ink = FLinearColor(Colour);
	const FLinearColor Trim = Ink * 0.35f + FLinearColor(0.02f, 0.02f, 0.02f);
	const float Bar = FMath::Clamp(Size * 0.07f, 1.5f, 6.0f);
	const FVector FrameAt = BoardAt + Back * 2.5f;
	for (const float S : { -1.0f, 1.0f })
	{
		Block(FrameAt + Side * S * (Width * 0.5f - Bar * 0.5f), FVector(1.5f, Bar, Height), Trim, Yaw, false);
		Block(FrameAt + FVector(0.0f, 0.0f, S * (Height * 0.5f - Bar * 0.5f)), FVector(1.5f, Width, Bar), S > 0.0f ? Ink * 0.8f : Trim, Yaw, false);
	}
	// Standing free? Then it stands on two posts down to whatever is below, rather than hanging in the air. A board
	// already against a wall or resting on something finds the ground close and gets none.
	const FVector Bottom = BoardAt - Back * 6.0f - FVector(0.0f, 0.0f, Height * 0.5f);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DCCSignPosts), false);
	FHitResult Wall;
	const bool bOnWall = World->LineTraceSingleByChannel(Wall, BoardAt, BoardAt - Back * 80.0f, ECC_WorldStatic, Params);
	if (!bOnWall && World->LineTraceSingleByChannel(Hit, Bottom, Bottom - FVector(0.0f, 0.0f, 1500.0f), ECC_WorldStatic, Params) && Hit.Distance > 25.0f)
	{
		const float Post = Hit.Distance + Height * 0.6f;
		for (const float S : { -1.0f, 1.0f })
		{
			const FVector Foot = Bottom + Side * S * (Width * 0.5f - 12.0f);
			Block(FVector(Foot.X, Foot.Y, Hit.ImpactPoint.Z + Post * 0.5f), FVector(9.0f, 9.0f, Post), FLinearColor(0.045f, 0.035f, 0.03f), Yaw, false);
		}
	}
	return Actor;
}

namespace DCCGloom
{
	TArray<TWeakObjectPtr<UPostProcessComponent>> Pinned[2];
	void Repin(int32 Kind, float Ev)
	{
		for (const TWeakObjectPtr<UPostProcessComponent>& W : Pinned[Kind])
		{
			if (UPostProcessComponent* Post = W.Get())
			{
				Post->Settings.AutoExposureMinBrightness = Ev;
				Post->Settings.AutoExposureMaxBrightness = Ev;
			}
		}
	}
	// EV100: lower is a brighter picture. Repo Rally's night city is -0.5.
	TAutoConsoleVariable<float> CVarCenter(TEXT("DCC.CenterExposure"), -2.5f, TEXT("The Center cavern's pinned exposure, EV100 (lower is brighter)."),
		FConsoleVariableDelegate::CreateLambda([](IConsoleVariable* Var) { Repin(0, Var->GetFloat()); }), ECVF_Default);
	TAutoConsoleVariable<float> CVarMine(TEXT("DCC.MineExposure"), 0.4f, /* darker since 2026-12-03 (was -2.0): carry a torch; darker again
		2026-12-06 (was -1.0), Zoe: "caves too bright" */ TEXT("The mine tunnels' pinned exposure, EV100 (lower is brighter)."),
		FConsoleVariableDelegate::CreateLambda([](IConsoleVariable* Var) { Repin(1, Var->GetFloat()); }), ECVF_Default);
}

void ADCCArcadeArena::CastShadowsSince(int32 Mark)
{
	TArray<TObjectPtr<AActor>>& Sink = BlockSink ? *BlockSink : LocalActors;
	for (int32 i = FMath::Max(0, Mark); i < Sink.Num(); ++i)
	{
		if (AActor* Actor = Sink[i].Get())
		{
			TArray<UStaticMeshComponent*> Meshes;
			Actor->GetComponents<UStaticMeshComponent>(Meshes);
			for (UStaticMeshComponent* Mesh : Meshes)
			{
				Mesh->SetCastShadow(true);
				Mesh->bCastFarShadow = false;
			}
		}
	}
}

void ADCCArcadeArena::GloomPinned(const FBox& Box, int32 Kind, float Bloom, float Vignette, float Priority)
{
	const int32 Before = LocalActors.Num() + (BlockSink ? BlockSink->Num() : 0);
	Gloom(Box, 0.0f, Bloom, Vignette, Priority);
	TArray<TObjectPtr<AActor>>& Sink = BlockSink ? *BlockSink : LocalActors;
	if (Sink.Num() == 0 || LocalActors.Num() + (BlockSink ? BlockSink->Num() : 0) == Before)
	{
		return;
	}
	if (UPostProcessComponent* Post = Sink.Last() ? Sink.Last()->FindComponentByClass<UPostProcessComponent>() : nullptr)
	{
		const float Ev = (Kind == 0 ? DCCGloom::CVarCenter : DCCGloom::CVarMine).GetValueOnGameThread();
		Post->Settings.bOverride_AutoExposureMinBrightness = true;
		Post->Settings.AutoExposureMinBrightness = Ev;
		Post->Settings.bOverride_AutoExposureMaxBrightness = true;
		Post->Settings.AutoExposureMaxBrightness = Ev;
		DCCGloom::Pinned[FMath::Clamp(Kind, 0, 1)].Add(Post);
	}
}

void ADCCArcadeArena::Gloom(const FBox& Box, float ExposureBias, float Bloom, float Vignette, float Priority)
{
	UWorld* World = GetWorld();
	if (!World || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Actor = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(Box.GetCenter()), Params);
	if (!Actor)
	{
		return;
	}
	// A post-process component takes its bounds from the shape it is attached to.
	UBoxComponent* Shape = NewObject<UBoxComponent>(Actor);
	Shape->SetBoxExtent(Box.GetExtent());
	// A post-process component asks its shape how far the camera is from its collision, so the shape needs a body: query
	// only, ignoring every channel (with no collision at all it reads as "outside" everywhere and does nothing).
	Shape->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
	Shape->SetGenerateOverlapEvents(false);
	Shape->SetCanEverAffectNavigation(false);
	Shape->SetHiddenInGame(true);
	Actor->SetRootComponent(Shape);
	Shape->RegisterComponent();
	Actor->SetActorLocation(Box.GetCenter());
	UPostProcessComponent* Post = NewObject<UPostProcessComponent>(Actor);
	Post->SetupAttachment(Shape);
	Post->bUnbound = false;
	Post->BlendRadius = 400.0f;
	Post->BlendWeight = 1.0f;
	Post->Priority = Priority;
	Post->Settings.bOverride_AutoExposureBias = true;
	Post->Settings.AutoExposureBias = ExposureBias;
	Post->Settings.bOverride_BloomIntensity = true;
	Post->Settings.BloomIntensity = Bloom;
	Post->Settings.bOverride_VignetteIntensity = true;
	Post->Settings.VignetteIntensity = Vignette;
	Post->RegisterComponent();
	(BlockSink ? *BlockSink : LocalActors).Add(Actor);
}

void ADCCArcadeArena::Haze(const FVector& Center, const FVector& Radii, const FLinearColor& Albedo, float Density, const FLinearColor& Emissive)
{
	UWorld* World = GetWorld();
	if (!World || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const float Base = ULocalFogVolumeComponent::GetBaseVolumeSize();
	ALocalFogVolume* Fog = World->SpawnActor<ALocalFogVolume>(ALocalFogVolume::StaticClass(), FTransform(FRotator::ZeroRotator, Center, Radii / Base), Params);
	if (!Fog)
	{
		return;
	}
	if (ULocalFogVolumeComponent* Comp = Fog->FindComponentByClass<ULocalFogVolumeComponent>())
	{
		Comp->SetMobility(EComponentMobility::Movable);
		Comp->SetRadialFogExtinction(Density);
		Comp->SetHeightFogExtinction(Density * 1.6f);
		Comp->SetHeightFogFalloff(600.0f);
		Comp->SetHeightFogOffset(-0.4f);
		Comp->SetFogAlbedo(Albedo);
		Comp->SetFogEmissive(Emissive);
		Comp->SetFogPhaseG(0.35f);
	}
	Fog->SetActorScale3D(Radii / Base);
	(BlockSink ? *BlockSink : LocalActors).Add(Fog);
}

void ADCCArcadeArena::Light(const FVector& Location, const FLinearColor& Colour, float Intensity, float Radius)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (APointLight* Actor = World->SpawnActor<APointLight>(Location, FRotator::ZeroRotator, Params))
	{
		Actor->SetReplicates(false);
		if (UPointLightComponent* Comp = Cast<UPointLightComponent>(Actor->GetLightComponent()))
		{
			Comp->SetMobility(EComponentMobility::Movable);
			Comp->SetIntensity(Intensity);
			Comp->SetAttenuationRadius(Radius);
			Comp->SetLightColor(Colour);
			Comp->SetCastShadows(false);
		}
		(BlockSink ? *BlockSink : LocalActors).Add(Actor);
	}
}

UNiagaraComponent* ADCCArcadeArena::Flame(const TCHAR* SystemPath, const FVector& Location, float Scale)
{
	UWorld* World = GetWorld();
	if (!World || GetNetMode() == NM_DedicatedServer)
	{
		return nullptr;
	}
	const FString Path(SystemPath);
	UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, *(Path + TEXT(".") + FPaths::GetBaseFilename(Path)));
	if (!System)
	{
		UE_LOG(LogTemp, Warning, TEXT("[DCC Arcade] effect not found: %s"), SystemPath);
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ANiagaraActor* Actor = World->SpawnActor<ANiagaraActor>(Location, FRotator::ZeroRotator, Params);
	UNiagaraComponent* Fx = Actor ? Actor->GetNiagaraComponent() : nullptr;
	if (!Fx)
	{
		return nullptr;
	}
	Actor->SetReplicates(false);
	Actor->SetActorScale3D(FVector(Scale));
	Fx->SetAsset(System);
	Fx->Activate(true);
	(BlockSink ? *BlockSink : LocalActors).Add(Actor);
	return Fx;
}

void ADCCArcadeArena::DestroyLocal(TArray<TObjectPtr<AActor>>& Actors)
{
	for (AActor* Actor : Actors)
	{
		if (IsValid(Actor))
		{
			Actor->Destroy();
		}
	}
	Actors.Reset();
}

void ADCCArcadeArena::ApplyCharacterShade()
{
	UWorld* World = GetWorld();
	if (!World || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const float Now = World->GetTimeSeconds();
	if (Now < NextShadeCheck)
	{
		return;
	}
	NextShadeCheck = Now + 0.5f; // new arrivals (players, owners, staff) pick it up within half a second

	if (!CharacterShade)
	{
		const FSky Sky = GetSky();
		// Automatic: a dark scene blends its characters more; a bright day barely touches them.
		const float Strength = Sky.ShadeStrength >= 0.0f ? Sky.ShadeStrength : FMath::Clamp(0.4f - Sky.SunIntensity * 0.06f, 0.1f, 0.38f);
		const float Rim = Sky.ShadeRimStrength >= 0.0f ? Sky.ShadeRimStrength : FMath::Clamp(Strength * 1.3f, 0.15f, 0.5f);
		if (Strength <= 0.0f)
		{
			NextShadeCheck = TNumericLimits<float>::Max();
			return;
		}
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DCC/Materials/M_CharacterShade.M_CharacterShade"));
		if (!Base)
		{
			NextShadeCheck = TNumericLimits<float>::Max();
			return;
		}
		CharacterShade = UMaterialInstanceDynamic::Create(Base, this);
		// The scene's own colour, darkened, as the blend; the same hue, brightened, as the rim light.
		const FLinearColor Fog = Sky.FogColour;
		const float Peak = FMath::Max3(Fog.R, Fog.G, Fog.B);
		const FLinearColor Hue = Peak > 0.001f ? FLinearColor(Fog.R / Peak, Fog.G / Peak, Fog.B / Peak) : FLinearColor::White;
		// The material MULTIPLIES what is behind it (Modulate), so it can only darken and tint, whatever the
		// exposure is doing. The first version added light at the edges, which made a character in a dim room
		// (the main menu) glow paler instead (2026-11-14). Tint is the multiplier in the middle of the body; the
		// edges are spared by RimStrength, which reads as a soft rim without adding any light.
		const float K = FMath::Clamp(Strength * 2.0f, 0.2f, 0.8f);
		const FLinearColor Multiplier = FMath::Lerp(FLinearColor::White, Hue * 0.45f, K);
		CharacterShade->SetVectorParameterValue(TEXT("Tint"), FLinearColor(Multiplier.R, Multiplier.G, Multiplier.B, 1.0f));
		CharacterShade->SetVectorParameterValue(TEXT("Edge"), FLinearColor::White);
		CharacterShade->SetScalarParameterValue(TEXT("RimStrength"), Rim);
		UE_LOG(LogTemp, Log, TEXT("[DCC Arcade] character shade: strength %.2f, rim %.2f"), Strength, Rim);
	}

	auto Shade = [this](AActor* Actor)
	{
		TArray<USkeletalMeshComponent*> Bodies;
		Actor->GetComponents<USkeletalMeshComponent>(Bodies);
		for (USkeletalMeshComponent* Body : Bodies)
		{
			// Leave anything that already wears an overlay (a mark's glow) alone.
			if (Body && Body->GetOverlayMaterial() == nullptr)
			{
				Body->SetOverlayMaterial(CharacterShade);
			}
		}
	};
	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It) { Shade(*It); }
	for (TActorIterator<ADCCDialogueNPC> It(World); It; ++It) { Shade(*It); }
	for (TActorIterator<ADCCRallyThug> It(World); It; ++It) { Shade(*It); }
}

bool ADCCArcadeArena::GetBossPanel(const AActor* Viewer, FDCCBossPanel& Out) const
{
	if (BossName.IsEmpty() || BossHealth < 0.0f)
	{
		return false;
	}
	Out.bActive = true;
	Out.Kicker = TEXT("BOSS");
	Out.Name = BossName;
	Out.Fraction = FMath::Clamp(BossHealth, 0.0f, 1.0f);
	Out.Accent = Accent;
	Out.Marks = { 0.33f, 0.66f };
	Out.bIntro = false;
	Out.bTakesTopSlot = false; // the game's own status strip stays
	return true;
}


bool DCCNoDamage::Active(const UWorld* World, const FVector& Where)
{
	if (!World)
	{
		return false;
	}
	for (TActorIterator<ADCCArcadeArena> It(const_cast<UWorld*>(World)); It; ++It)
	{
		return It->IsHarmlessAt(Where);
	}
	return false;
}


bool ADCCArcadeArena::SaveContinue()
{
	if (!HasAuthority() || !CanContinueLater())
	{
		return false;
	}
	return DCCContinue::Save(GetWorld(), ContinueGameId(), GetActorLocation(), ContinueElapsed());
}

bool ADCCArcadeArena::IsResuming()
{
	if (!bResumeChecked)
	{
		bResumeChecked = true;
		const AGameModeBase* Mode = GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr;
		if (Mode && UGameplayStatics::HasOption(Mode->OptionsString, TEXT("Resume")) && DCCContinue::Load(ResumeState) && ResumeState.GameId == ContinueGameId())
		{
			bResuming = true;
			// Rivals who died before the break stay dead (the ledger outlives a level load, but not an app restart).
			if (UGameInstance* GI = GetGameInstance())
			{
				if (UDCCPopulationSubsystem* Population = GI->GetSubsystem<UDCCPopulationSubsystem>())
				{
					Population->SetRivalDead(ResumeState.DeadRivals);
				}
			}
			UE_LOG(LogTemp, Log, TEXT("[DCC Continue] resuming %s at %.0f s, %d players"), *ResumeState.GameId.ToString(), ResumeState.Elapsed, ResumeState.Players.Num());
		}
	}
	return bResuming;
}

void ADCCArcadeArena::TickResume()
{
	if (!IsResuming())
	{
		return;
	}
	if (ResumeStartedAt < 0.0)
	{
		ResumeStartedAt = ServerTime();
	}
	if (ServerTime() - ResumeStartedAt > 40.0)
	{
		return; // anyone who joins later than this just starts where the floor starts
	}
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
	{
		if (!It->IsPlayerControlled() || !It->IsAlive())
		{
			continue;
		}
		const FString Key = DCCSave::SaveKeyFor(*It);
		const int32 At = ResumeState.IndexOf(Key);
		if (At == INDEX_NONE || ResumePlaced.Contains(Key) || ServerTime() - ResumeStartedAt < 1.5)
		{
			continue;
		}
		ResumePlaced.Add(Key);
		It->TeleportTo(GetActorLocation() + ResumeState.Spots[At] + FVector(0, 0, 20.0f), FRotator(0.0f, ResumeState.Yaws[At], 0.0f), false, true);
		It->ForgetFall(2.0);
		if (It->Wallet)
		{
			It->Wallet->Tell(TEXT("Back where you left off."));
		}
	}
}

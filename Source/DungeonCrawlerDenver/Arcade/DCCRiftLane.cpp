#include "Arcade/DCCRiftLane.h"

#include "Animation/AnimationAsset.h"
#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCEnemyCharacter_Unified.h"
#include "Combat/DCCGameState.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "Stats/DCCStatsComponent.h"
#include "UI/DCCEventLogTypes.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float ProvokeSeconds = 6.0f;   // how long hitting one of our players keeps you a target
	constexpr float MinionSight = 800.0f;    // how far a minion notices a target
	constexpr float TowerRange = 1100.0f;

	FLinearColor TeamColour(int32 Team)
	{
		return Team == 0 ? FLinearColor(1.0f, 0.25f, 0.2f) : FLinearColor(0.25f, 0.5f, 1.0f);
	}
}

TWeakObjectPtr<ADCCRiftLane> ADCCRiftLane::GActive;

// ---- the floor ----------------------------------------------------------------------------------------------------------

ADCCRiftFloor::ADCCRiftFloor()
{
	bReplicates = true;
	SetReplicateMovement(false);
	Slab = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Slab"));
	RootComponent = Slab;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Slab->SetStaticMesh(Cube.Object);
	}
	Slab->SetMobility(EComponentMobility::Movable);
	Slab->SetCollisionProfileName(TEXT("BlockAll"));
}

void ADCCRiftFloor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCRiftFloor, Size);
}

void ADCCRiftFloor::OnRep_Size()
{
	if (Slab)
	{
		Slab->SetRelativeScale3D(Size / 100.0f); // the cube is a metre across
	}
}

// ---- a tower ------------------------------------------------------------------------------------------------------------

ADCCRiftTower::ADCCRiftTower()
{
	DisplayName = NSLOCTEXT("DCC", "RiftTowerName", "Compliance Tower");
	bUseRagdollOnDeath = false;
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->InitCapsuleSize(120.0f, 250.0f);
	}
	if (USkeletalMeshComponent* Body = GetMesh())
	{
		Body->SetVisibility(false); // the body is the column below
	}
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Column = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Column"));
	Column->SetupAttachment(GetCapsuleComponent());
	Column->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Column->SetRelativeScale3D(FVector(2.2f, 2.2f, 5.0f));
	Crystal = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Crystal"));
	Crystal->SetupAttachment(GetCapsuleComponent());
	Crystal->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Crystal->SetRelativeLocation(FVector(0, 0, 330.0f));
	Crystal->SetRelativeScale3D(FVector(1.3f));
	if (Cylinder.Succeeded()) { Column->SetStaticMesh(Cylinder.Object); }
	if (Sphere.Succeeded()) { Crystal->SetStaticMesh(Sphere.Object); }
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = 0.0f;
	}
	// It stands still and shoots; the lane manager drives it (the same hand-off tower defense's marchers use).
	bSiegeMarch = true;
	bSiegeFight = false;
	WeaponDamageDie = 8;
	AttackCooldownSeconds = 1.6f;
	AttackRange = TowerRange;
}

void ADCCRiftTower::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}

void ADCCRiftTower::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority() && Stats)
	{
		Stats->MaxHitPoints = 600;
		Stats->CurrentHitPoints = 600;
	}
	Dress();
}

void ADCCRiftTower::Dress()
{
	if (!Column || TeamId < 0)
	{
		return;
	}
	// The Paragon Props turrets (2026-11-30, Zoe: "use the towers from the paragon monolith pack"): Dusk's dark tower for red,
	// Dawn's light one for blue, animated. If the pack is not installed the plain column below stays.
	{
		const TCHAR* MeshPath = TeamId == 0 ? TEXT("/Game/ParagonProps/Turrets/Turrets_inhibitors/Meshes/Turret_Dark_GDC.Turret_Dark_GDC")
			: TEXT("/Game/ParagonProps/Turrets/Turrets_inhibitors/Meshes/Turret_Light_GDC.Turret_Light_GDC");
		const FString Anims = TEXT("/Game/ParagonProps/Turrets/Turrets_inhibitors/Animations/");
		USkeletalMesh* Body = LoadObject<USkeletalMesh>(nullptr, MeshPath);
		USkeletalMeshComponent* Comp = GetMesh();
		if (Body && Comp)
		{
			Comp->SetSkeletalMesh(Body);
			Comp->SetVisibility(true);
			const float Height = FMath::Max(1.0f, Body->GetBounds().BoxExtent.Z * 2.0f);
			const float Fit = 700.0f / Height; // about seven metres tall
			Comp->SetRelativeScale3D(FVector(Fit));
			Comp->SetRelativeLocationAndRotation(FVector(0, 0, -250.0f), FRotator(0.0f, -90.0f, 0.0f));
			if (Column) { Column->SetVisibility(false); }
			if (Crystal) { Crystal->SetVisibility(false); }
			IdleAnimation = LoadObject<UAnimationAsset>(nullptr, *(Anims + TEXT("Attacking_Idle.Attacking_Idle")));
			AttackAnimation = LoadObject<UAnimationAsset>(nullptr, *(Anims + TEXT("Recoil.Recoil")));
			HitReactionAnimation = LoadObject<UAnimationAsset>(nullptr, *(Anims + TEXT("Hit_React.Hit_React")));
			RestartLoopAnimation();
			return;
		}
	}
	if (!Paint)
	{
		Paint = Column->CreateAndSetMaterialInstanceDynamic(0);
	}
	if (Paint)
	{
		Paint->SetVectorParameterValue(TEXT("Color"), TeamColour(TeamId) * 0.45f);
	}
	// The crystal on top glows in the team's colour (the emissive master the spell effects use).
	if (Crystal)
	{
		if (UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Megastructure_Scifi_World/Materials/Master/M_emissive.M_emissive")))
		{
			if (UMaterialInstanceDynamic* Lit = UMaterialInstanceDynamic::Create(Glow, this))
			{
				Lit->SetVectorParameterValue(TEXT("Emissive Color"), TeamColour(TeamId) * 4.0f);
				Crystal->SetMaterial(0, Lit);
			}
		}
	}
}

void ADCCRiftTower::OnTeamChanged()
{
	Dress();
}

void ADCCRiftTower::HandleDied(UDCCStatsComponent* InStats)
{
	Super::HandleDied(InStats);
	if (HasAuthority())
	{
		ADCCGameState::Log(this, EDCCLogCategory::Announcement, FText::FromString(FString::Printf(TEXT("A %s Compliance Tower has fallen."), TeamId == 0 ? TEXT("red") : TEXT("blue"))));
		SetLifeSpan(5.0f);
	}
	// Paragon's tower plays its own collapse; the plain column just disappears.
	if (UAnimationAsset* Fall = LoadObject<UAnimationAsset>(nullptr, TEXT("/Game/ParagonProps/Turrets/Turrets_inhibitors/Animations/Death_A.Death_A")))
	{
		if (USkeletalMeshComponent* Comp = GetMesh(); Comp && Comp->GetSkeletalMeshAsset())
		{
			Comp->PlayAnimation(Fall, false);
			return;
		}
	}
	if (Column) { Column->SetVisibility(false); }
	if (Crystal) { Crystal->SetVisibility(false); }
}

// ---- the lane -----------------------------------------------------------------------------------------------------------

ADCCRiftLane::ADCCRiftLane()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

ADCCRiftLane* ADCCRiftLane::Active(const UWorld* World)
{
	return GActive.IsValid() && GActive->GetWorld() == World ? GActive.Get() : nullptr;
}

ADCCRiftLane* ADCCRiftLane::Create(UWorld* World, const FVector& Origin, float WaveSeconds)
{
	if (!World || World->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADCCRiftLane* Lane = World->SpawnActor<ADCCRiftLane>(ADCCRiftLane::StaticClass(), FTransform(Origin), Params);
	if (!Lane)
	{
		return nullptr;
	}
	Lane->LaneOrigin = Origin;
	Lane->WaveSeconds = WaveSeconds;
	GActive = Lane;

	const FTransform FloorAt(FRotator::ZeroRotator, Origin - FVector(0, 0, 20.0f));
	if (ADCCRiftFloor* Floor = World->SpawnActorDeferred<ADCCRiftFloor>(ADCCRiftFloor::StaticClass(), FloorAt, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		Floor->Size = FVector(Lane->LaneLength + 800.0f, 1600.0f, 40.0f);
		Floor->FinishSpawning(FloorAt);
		Floor->OnRep_Size(); // the server's copy too
	}
	for (int32 Team = 0; Team < 2; ++Team)
	{
		Lane->SpawnTower(Team, 2100.0f);  // the outer one, near the middle
		Lane->SpawnTower(Team, 800.0f);   // the inner one, by the base
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Rift] lane built at %s, a wave every %.0f s, %d towers"), *Origin.ToString(), WaveSeconds, Lane->Towers.Num());
	return Lane;
}

void ADCCRiftLane::BeginPlay()
{
	Super::BeginPlay();
	NextWaveAt = GetWorld() ? GetWorld()->GetTimeSeconds() + 3.0 : 0.0;
}

FTransform ADCCRiftLane::StartFor(int32 Team, int32 Slot) const
{
	const float X = EndX(Team) + (Team == 0 ? 450.0f : -450.0f);
	return FTransform(FRotator(0.0f, Team == 0 ? 0.0f : 180.0f, 0.0f), LaneOrigin + FVector(X, (Slot - 2) * 150.0f, 130.0f));
}

void ADCCRiftLane::SeatPlayers(bool bMiddle)
{
	int32 Slot = 0;
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
	{
		if (!It->IsPlayerControlled())
		{
			continue;
		}
		It->TeamId = 0; // everyone starts on red; a second team of players is a later step
		FTransform At = StartFor(0, Slot++);
		if (bMiddle)
		{
			At = FTransform(FRotator(0.0f, 180.0f, 0.0f), LaneOrigin + FVector(-300.0f, (Slot - 3) * 150.0f, 130.0f)); // beside where the waves meet, looking back at the red tower
		}
		It->TeleportTo(At.GetLocation(), At.GetRotation().Rotator(), false, true);
		if (AController* C = It->GetController())
		{
			C->SetControlRotation(At.GetRotation().Rotator());
		}
	}
}

void ADCCRiftLane::SpawnTower(int32 Team, float FromEnd)
{
	UWorld* World = GetWorld();
	const float X = EndX(Team) + (Team == 0 ? FromEnd : -FromEnd);
	const FTransform Where(FRotator::ZeroRotator, LaneOrigin + FVector(X, 0, 260.0f));
	ADCCRiftTower* Tower = World->SpawnActorDeferred<ADCCRiftTower>(ADCCRiftTower::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Tower)
	{
		return;
	}
	Tower->TeamId = Team;
	Tower->bIsAlly = false;
	Tower->FinishSpawning(Where);
	Towers.Add(Tower);
}

void ADCCRiftLane::SpawnMinion(int32 Team)
{
	UWorld* World = GetWorld();
	const FTransform Where = StartFor(Team, 2);
	UClass* Class = Team == 0 ? ADCCEnemy_RiftMinion::StaticClass() : ADCCEnemy_RiftMinionBlue::StaticClass();
	// The lane is red on the left, so the red team uses the red model, the blue team the blue one.
	ADCCEnemy_RiftMinion* Minion = World->SpawnActorDeferred<ADCCEnemy_RiftMinion>(Class, FTransform(Where.GetRotation(), Where.GetLocation() + FVector(0, FMath::FRandRange(-250.0f, 250.0f), 0)),
		nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Minion)
	{
		return;
	}
	Minion->TeamId = Team;
	Minion->bIsAlly = false;
	Minion->bSiegeMarch = true;  // the lane moves it; its own AI idles
	Minion->bSiegeFight = false;
	Minion->CorpseLifeSpan = 4.0f;
	Minion->FinishSpawning(FTransform(Where.GetRotation(), Where.GetLocation() + FVector(0, FMath::FRandRange(-250.0f, 250.0f), 0)));
	if (UCharacterMovementComponent* Move = Minion->GetCharacterMovement())
	{
		Move->MaxWalkSpeed = 280.0f;
	}
	Minions.Add(Minion);
	UE_LOG(LogTemp, Log, TEXT("[DCC Rift] %s team %d: hp %d, die d%d, range %.0f, cooldown %.2f, speed %.0f"), *Minion->GetName(), Team, Minion->Stats ? Minion->Stats->MaxHitPoints : -1,
		Minion->WeaponDamageDie, Minion->AttackRange, Minion->AttackCooldownSeconds, Minion->GetCharacterMovement() ? Minion->GetCharacterMovement()->MaxWalkSpeed : -1.0f);
}

void ADCCRiftLane::SpawnWave()
{
	++Wave;
	const double Now = GetWorld()->GetTimeSeconds();
	for (int32 i = 0; i < WaveSize; ++i)
	{
		for (int32 Team = 0; Team < 2; ++Team)
		{
			Pending.Add({ Team, Now + i * 1.1 });
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Rift] wave %d"), Wave);
}

bool ADCCRiftLane::IsChampion(const ADCCCharacterBase* Who) const
{
	return Who && (Who->IsPlayerControlled() || Champions.Contains(const_cast<ADCCCharacterBase*>(Who)));
}

int32 ADCCRiftLane::TowersStanding(int32 Team) const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<ADCCRiftTower>& W : Towers)
	{
		if (const ADCCRiftTower* T = W.Get(); T && T->IsAlive() && T->TeamId == Team)
		{
			++Count;
		}
	}
	return Count;
}

void ADCCRiftLane::ResetLane(float FirstWaveIn)
{
	for (const TWeakObjectPtr<ADCCEnemy_RiftMinion>& W : Minions)
	{
		if (ADCCEnemy_RiftMinion* M = W.Get())
		{
			M->Destroy();
		}
	}
	for (const TWeakObjectPtr<ADCCRiftTower>& W : Towers)
	{
		if (ADCCRiftTower* T = W.Get())
		{
			T->Destroy();
		}
	}
	Minions.Reset();
	Towers.Reset();
	Pending.Reset();
	Provokes.Reset();
	Wave = 0;
	for (int32 Team = 0; Team < 2; ++Team)
	{
		SpawnTower(Team, 2100.0f);
		SpawnTower(Team, 800.0f);
	}
	NextWaveAt = GetWorld()->GetTimeSeconds() + FirstWaveIn;
	UE_LOG(LogTemp, Log, TEXT("[DCC Rift] lane reset, %d towers, first wave in %.0f s"), Towers.Num(), FirstWaveIn);
}

void ADCCRiftLane::NoteHit(ADCCCharacterBase* Attacker, ADCCCharacterBase* Victim)
{
	if (!Attacker || !Victim || !IsChampion(Attacker) || !IsChampion(Victim) || Attacker->TeamId == Victim->TeamId)
	{
		return;
	}
	FProvoke& P = Provokes.FindOrAdd(Attacker);
	P.VictimTeam = Victim->TeamId;
	P.At = GetWorld()->GetTimeSeconds();
}

bool ADCCRiftLane::IsProvoked(const ADCCCharacterBase* Player, int32 ByTeam) const
{
	const FProvoke* P = Provokes.Find(Player);
	return P && P->VictimTeam == ByTeam && GetWorld()->GetTimeSeconds() - P->At < ProvokeSeconds;
}

ADCCCharacterBase* ADCCRiftLane::PickTarget(const ADCCCharacterBase* Me, float Range, bool bMinion) const
{
	ADCCCharacterBase* BestMinion = nullptr;
	ADCCCharacterBase* BestPlayer = nullptr;
	ADCCCharacterBase* BestTower = nullptr;
	float DMinion = Range, DPlayer = Range, DTower = Range;
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
	{
		ADCCCharacterBase* C = *It;
		if (C == Me || !C->IsAlive() || C->TeamId < 0 || C->TeamId == Me->TeamId)
		{
			continue;
		}
		const float D = FVector::Dist2D(C->GetActorLocation(), Me->GetActorLocation());
		if (C->IsA<ADCCEnemy_RiftMinion>())
		{
			if (D < DMinion) { DMinion = D; BestMinion = C; }
		}
		else if (C->IsA<ADCCRiftTower>())
		{
			if (bMinion && D < DTower) { DTower = D; BestTower = C; }
		}
		else if (IsChampion(C))
		{
			// Only a champion (a player, or the duel's bot) who has just hit one of OUR champions.
			if (D < DPlayer && IsProvoked(C, Me->TeamId)) { DPlayer = D; BestPlayer = C; }
		}
	}
	// Minions first, then a provoking player, then (minions only) a tower.
	return BestMinion ? BestMinion : BestPlayer ? BestPlayer : BestTower;
}

void ADCCRiftLane::DriveMinion(ADCCEnemy_RiftMinion* Minion, double Now)
{
	ADCCCharacterBase* Target = PickTarget(Minion, MinionSight, true);
	const float Dir = Minion->TeamId == 0 ? 1.0f : -1.0f;
	if (Target)
	{
		FVector To = Target->GetActorLocation() - Minion->GetActorLocation();
		To.Z = 0.0f;
		Minion->SetActorRotation(FRotator(0.0f, To.Rotation().Yaw, 0.0f));
		if (!Minion->IsInAttackRange(Target))
		{
			Minion->AddMovementInput(To.GetSafeNormal(), 1.0f);
		}
		else if (Minion->IsAttackReady())
		{
			Minion->PerformAttack(Target);
		}
		return;
	}
	// Nothing to fight: walk on toward the other end.
	const float GoalX = LaneOrigin.X + EndX(Minion->TeamId == 0 ? 1 : 0) + (Minion->TeamId == 0 ? -500.0f : 500.0f);
	if ((GoalX - Minion->GetActorLocation().X) * Dir > 0.0f)
	{
		Minion->SetActorRotation(FRotator(0.0f, Dir > 0.0f ? 0.0f : 180.0f, 0.0f));
		Minion->AddMovementInput(FVector(Dir, 0.0f, 0.0f), 1.0f);
	}
}

void ADCCRiftLane::DriveTower(ADCCRiftTower* Tower, double Now)
{
	ADCCCharacterBase* Target = PickTarget(Tower, TowerRange, false);
	if (!Target)
	{
		return;
	}
	FVector To = Target->GetActorLocation() - Tower->GetActorLocation();
	Tower->SetActorRotation(FRotator(0.0f, To.Rotation().Yaw, 0.0f));
	if (Tower->IsAttackReady() && Tower->IsInAttackRange(Target))
	{
		Tower->PerformAttack(Target);
		DrawDebugLine(GetWorld(), Tower->Muzzle(), Target->GetActorLocation() + FVector(0, 0, 40.0f), TeamColour(Tower->TeamId).ToFColor(true), false, 0.3f, 0, 6.0f);
	}
}

void ADCCRiftLane::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* World = GetWorld();
	if (!World || !HasAuthority())
	{
		return;
	}
	if (!bRunning)
	{
		return;
	}
	if (const ADCCGameState* GS = World->GetGameState<ADCCGameState>(); GS && GS->IsCombatPaused())
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	if (Now >= NextWaveAt)
	{
		NextWaveAt = Now + WaveSeconds;
		SpawnWave();
	}
	for (int32 i = Pending.Num() - 1; i >= 0; --i)
	{
		if (Now >= Pending[i].At)
		{
			SpawnMinion(Pending[i].Team);
			Pending.RemoveAt(i);
		}
	}
	if (Now >= NextReportAt)
	{
		NextReportAt = Now + 4.0;
		int32 Alive[2] = { 0, 0 };
		float Lo[2] = { 1e9f, 1e9f }, Hi[2] = { -1e9f, -1e9f };
		for (const TWeakObjectPtr<ADCCEnemy_RiftMinion>& W : Minions)
		{
			if (const ADCCEnemy_RiftMinion* M = W.Get(); M && M->IsAlive() && M->TeamId >= 0 && M->TeamId < 2)
			{
				++Alive[M->TeamId];
				const float X = M->GetActorLocation().X - LaneOrigin.X;
				Lo[M->TeamId] = FMath::Min(Lo[M->TeamId], X);
				Hi[M->TeamId] = FMath::Max(Hi[M->TeamId], X);
			}
		}
		int32 TowersUp[2] = { 0, 0 };
		for (const TWeakObjectPtr<ADCCRiftTower>& W : Towers)
		{
			if (const ADCCRiftTower* T = W.Get(); T && T->IsAlive()) { ++TowersUp[T->TeamId & 1]; }
		}
		UE_LOG(LogTemp, Log, TEXT("[DCC Rift] red %d (x %.0f..%.0f)  blue %d (x %.0f..%.0f)  towers red %d blue %d"), Alive[0], Lo[0], Hi[0], Alive[1], Lo[1], Hi[1], TowersUp[0], TowersUp[1]);
	}
	for (int32 i = Minions.Num() - 1; i >= 0; --i)
	{
		ADCCEnemy_RiftMinion* M = Minions[i].Get();
		if (!M)
		{
			Minions.RemoveAt(i);
			continue;
		}
		if (M->IsAlive())
		{
			DriveMinion(M, Now);
		}
	}
	for (int32 i = Towers.Num() - 1; i >= 0; --i)
	{
		ADCCRiftTower* T = Towers[i].Get();
		if (!T)
		{
			Towers.RemoveAt(i);
			continue;
		}
		if (T->IsAlive())
		{
			DriveTower(T, Now);
		}
	}
}

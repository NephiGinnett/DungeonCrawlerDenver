#include "Characters/DCCEnemyCharacter_Resinator.h"

#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "Stats/DCCDamageTypes.h"
#include "Stats/DCCStatsComponent.h"
#include "NiagaraComponent.h"
#include "GameFramework/GameStateBase.h"
#include "EngineUtils.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Engine/SkeletalMesh.h"
#include "Characters/DCCSynthAudio.h"
#include "Arcade/DCCWalletComponent.h"
#include "GameFramework/PlayerController.h"

ADCCEnemyCharacter_RedGolem::ADCCEnemyCharacter_RedGolem()
{
	PrimaryActorTick.bCanEverTick = true;
	DisplayName = NSLOCTEXT("DCC", "RedGolemName", "Redrock Golem");

	// No skeleton: the body is shapes (BuildBody). The mesh component stays, empty and hidden, because the base class expects it.
	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->SetVisibility(false);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->InitCapsuleSize(120.0f, 200.0f);
	}

	if (Stats)
	{
		Stats->Level = 7;
		Stats->AbilityScores.SetScore(EDCCAbility::Strength, 6);
		Stats->AbilityScores.SetScore(EDCCAbility::Intelligence, 1);
		Stats->AbilityScores.SetScore(EDCCAbility::Constitution, 6);
		Stats->AbilityScores.SetScore(EDCCAbility::Dexterity, 1);
		Stats->AbilityScores.SetScore(EDCCAbility::Charisma, 1);

		auto Made = [this](EDCCDamageType Type, EDCCResistanceLevel Level)
		{
			FDCCResistanceSource Source;
			Source.Label = NSLOCTEXT("DCC", "RedRockMaterial", "Red rock and resin");
			Source.Type = Type;
			Source.Level = Level;
			Stats->InnateResistances.Add(Source);
		};
		Made(EDCCDamageType::Bludgeoning, EDCCResistanceLevel::Vulnerable); // rock cracks
		Made(EDCCDamageType::Fire, EDCCResistanceLevel::Vulnerable);        // the resin burns
		Made(EDCCDamageType::Piercing, EDCCResistanceLevel::Resistant);     // arrows and nails bounce
		Made(EDCCDamageType::Cold, EDCCResistanceLevel::Resistant);         // the resin sets hard
		Made(EDCCDamageType::Poison, EDCCResistanceLevel::Immune);
		Made(EDCCDamageType::Necrotic, EDCCResistanceLevel::Immune);
		Made(EDCCDamageType::Psychic, EDCCResistanceLevel::Immune);
	}

	WeaponDamageDie = 10;
	AttackCooldownSeconds = 3.0f;
	AttackRange = 380.0f;
	AggroRadius = 2200.0f;
	LeashRadius = 6000.0f;
	CorpseLifeSpan = 6.0f;
	HitStaggerStrength = 0.0f; // rock does not get pushed about

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = 0.0f;
		Move->MaxAcceleration = 0.0f;
		Move->bOrientRotationToMovement = false;
	}
}

void ADCCEnemyCharacter_RedGolem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCEnemyCharacter_RedGolem, ChannelGlow);
	DOREPLIFETIME(ADCCEnemyCharacter_RedGolem, BurrowAt);
	DOREPLIFETIME(ADCCEnemyCharacter_RedGolem, EmergeAt);
	DOREPLIFETIME(ADCCEnemyCharacter_RedGolem, EmergedAt);
	DOREPLIFETIME(ADCCEnemyCharacter_RedGolem, RoarAt);
	DOREPLIFETIME(ADCCEnemyCharacter_RedGolem, StrikeAt);
	DOREPLIFETIME(ADCCEnemyCharacter_RedGolem, StrikeArm);
	DOREPLIFETIME(ADCCEnemyCharacter_RedGolem, bMolten);
	DOREPLIFETIME(ADCCEnemyCharacter_RedGolem, UnderSeconds);
	DOREPLIFETIME(ADCCEnemyCharacter_RedGolem, StrikeKind);
	DOREPLIFETIME(ADCCEnemyCharacter_RedGolem, PivotAt);
	DOREPLIFETIME(ADCCEnemyCharacter_RedGolem, PivotFrom);
	DOREPLIFETIME(ADCCEnemyCharacter_RedGolem, PivotTo);
}

const TCHAR* ADCCEnemyCharacter_RedGolem::DamageTypeName(EDCCDamageType Type)
{
	switch (Type)
	{
	case EDCCDamageType::Fire: return TEXT("Fire");
	case EDCCDamageType::Cold: return TEXT("Cold");
	case EDCCDamageType::Electric: return TEXT("Shock");
	case EDCCDamageType::Poison: return TEXT("Poison");
	case EDCCDamageType::Necrotic: return TEXT("Necrotic");
	case EDCCDamageType::Psychic: return TEXT("Mind");
	case EDCCDamageType::Bludgeoning: return TEXT("Blunt");
	case EDCCDamageType::Piercing: return TEXT("Pierce");
	default: return TEXT("Physical");
	}
}

void ADCCEnemyCharacter_RedGolem::BeginPlay()
{
	Super::BeginPlay();
	BodyScale = (bBossGolem || bClassicBody) ? 2.4f : 1.0f;

	if (HasAuthority() && Stats)
	{
		Stats->RecalculateDamageResistances();
		Stats->RefreshDerivedStats(false);
		Stats->MaxHitPoints = FMath::Max(1, FightHitPoints);
		Stats->CurrentHitPoints = Stats->MaxHitPoints;
		UE_LOG(LogTemp, Log, TEXT("[DCC Center] %s: %d hit points; Fire %d, Blunt %d, Pierce %d, Poison %d (0 normal, 1 resistant, 2 vulnerable, 3 immune)"),
			*DisplayName.ToString(), Stats->MaxHitPoints, int32(Stats->GetResistanceLevel(EDCCDamageType::Fire)), int32(Stats->GetResistanceLevel(EDCCDamageType::Bludgeoning)),
			int32(Stats->GetResistanceLevel(EDCCDamageType::Piercing)), int32(Stats->GetResistanceLevel(EDCCDamageType::Poison)));
	}
	if (bBossGolem)
	{
		FitHitBox(false);
	}
	Home = GetActorLocation();
	NextWanderAt = SharedNow() + FMath::FRandRange(6.0, 14.0);
	// Slower (2026-12-01, Zoe: "he should tunnel on a slower cooldown"); geodes wait for their health gate (ServerEruptGeodes).
	NextBurrowAt = SharedNow() + FMath::FRandRange(50.0, 62.0);
	NextGeodesAt = SharedNow() + FMath::FRandRange(14.0, 20.0);
	if (GetNetMode() != NM_DedicatedServer)
	{
		BuildBody();
	}
}

void ADCCEnemyCharacter_RedGolem::BuildBody()
{
	if (bBossGolem && BuildBeast())
	{
		return;
	}
	// The Meshy bodies (2026-11-30): the Crimson Colossus for the golems, the Amethyst Crystalline Colossus for the boss.
	if (!bClassicBody)
	{
		const TCHAR* Path = bBossGolem
			? TEXT("/Game/DCC/Characters/Golems/Amethyst/Amethyst_Game/StaticMeshes/Amethyst_Game.Amethyst_Game")
			: TEXT("/Game/DCC/Characters/Golems/Crimson/Crimson_Game/StaticMeshes/Crimson_Game.Crimson_Game");
		if (UStaticMesh* Model = LoadObject<UStaticMesh>(nullptr, Path))
		{
			const UCapsuleComponent* Capsule = GetCapsuleComponent();
			const float Half = Capsule ? Capsule->GetUnscaledCapsuleHalfHeight() : 200.0f;
			RockHeight = bBossGolem ? 820.0f : 380.0f;
			const FBox B = Model->GetBoundingBox();
			const float Fit = RockHeight / FMath::Max(1.0f, B.GetSize().Z);
			Rock = NewObject<UStaticMeshComponent>(this);
			Rock->SetStaticMesh(Model);
			Rock->SetMobility(EComponentMobility::Movable);
			Rock->SetupAttachment(GetRootComponent());
			Rock->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Rock->RegisterComponent();
			RockScale = FVector(Fit);
			// Feet on the floor (the capsule's bottom), centred on the capsule; the models face -Y, the actor +X.
			RockBase = FVector(-B.GetCenter().X * Fit, -B.GetCenter().Y * Fit, -Half - B.Min.Z * Fit);
			// Faces: the imported glTF faces +Y in Unreal, so -90 turns it to the actor's forward (+X). It was +90, which
			// is why the boss always showed Zoe his back (2026-11-30).
			RockBase = FRotator(0.0f, -90.0f, 0.0f).RotateVector(RockBase);
			Rock->SetRelativeScale3D(RockScale);
			Rock->SetRelativeLocationAndRotation(RockBase, FRotator(0.0f, -90.0f, 0.0f));
			GlowLight = NewObject<UPointLightComponent>(this);
			GlowLight->SetupAttachment(GetRootComponent());
			GlowLight->SetRelativeLocation(FVector(Half * 0.6f, 0.0f, Half * 0.4f));
			GlowLight->SetCastShadows(false);
			GlowLight->SetLightColor(bBossGolem ? FLinearColor(0.6f, 0.25f, 1.0f) : FLinearColor(1.0f, 0.45f, 0.12f));
			GlowLight->SetAttenuationRadius(bBossGolem ? 2600.0f : 1400.0f);
			GlowLight->SetIntensity(1800.0f);
			GlowLight->RegisterComponent();
			return;
		}
	}
	UMaterialInterface* Flat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInterface* Lava = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Legendary_Forge/Materials/MI_lava.MI_lava"));
	if (!Flat)
	{
		return;
	}
	const float S = BodyScale;

	// Materials: 0 red rock, 1 dark rock, 2 resin (lava), 3 platinum, 4 hard-hat yellow.
	auto Material = [&](int32 Kind, UStaticMeshComponent* Part)
	{
		if (Kind == 2 && Lava)
		{
			Part->SetMaterial(0, Lava);
			return;
		}
		static const FLinearColor Colours[] = {
			FLinearColor(0.42f, 0.085f, 0.05f), FLinearColor(0.2f, 0.045f, 0.035f), FLinearColor(3.0f, 0.6f, 0.05f),
			FLinearColor(0.9f, 0.93f, 1.0f), FLinearColor(1.0f, 0.78f, 0.08f) };
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Flat, Part);
		Mid->SetVectorParameterValue(TEXT("Color"), Colours[FMath::Clamp(Kind, 0, 4)]);
		Mid->SetVectorParameterValue(TEXT("BaseColor"), Colours[FMath::Clamp(Kind, 0, 4)]);
		Part->SetMaterial(0, Mid);
	};

	// One part: a basic shape of this size (cm, at scale 1) at this place (relative to the actor's centre, feet at -200).
	auto Add = [&](const TCHAR* Shape, FVector At, FRotator Rot, FVector Size, int32 Kind, float OrbitRadius = 0.0f, float OrbitSpeed = 0.0f,
		float Phase = 0.0f, float Height = 0.0f)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape));
		if (!Mesh)
		{
			return;
		}
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetStaticMesh(Mesh);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetupAttachment(GetRootComponent());
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->RegisterComponent();
		const FBoxSphereBounds B = Mesh->GetBounds();
		FPartInfo P;
		P.Base = At;
		P.Scale = FVector(Size.X / (B.BoxExtent.X * 2.0f), Size.Y / (B.BoxExtent.Y * 2.0f), Size.Z / (B.BoxExtent.Z * 2.0f));
		P.OrbitRadius = OrbitRadius;
		P.OrbitSpeed = OrbitSpeed;
		P.Phase = Phase;
		P.Height = Height;
		Part->SetRelativeScale3D(P.Scale * S);
		Part->SetRelativeLocationAndRotation(At * S, Rot);
		Material(Kind, Part);
		Parts.Add(Part);
		Info.Add(P);
	};

	// The body, at scale 1: legs, torso, chest, shoulders, arms, fists, head, eyes, resin veins, orbiting platinum.
	Add(TEXT("Cube"), FVector(0, 55, -135), FRotator::ZeroRotator, FVector(70, 70, 130), 1);
	Add(TEXT("Cube"), FVector(0, -55, -135), FRotator::ZeroRotator, FVector(70, 70, 130), 1);
	Add(TEXT("Cube"), FVector(0, 0, 10), FRotator::ZeroRotator, FVector(210, 170, 150), 0);
	Add(TEXT("Cube"), FVector(5, 0, 62), FRotator(0, 0, 0), FVector(235, 150, 80), 0);
	Add(TEXT("Sphere"), FVector(0, 135, 70), FRotator::ZeroRotator, FVector(115, 115, 115), 0);
	Add(TEXT("Sphere"), FVector(0, -135, 70), FRotator::ZeroRotator, FVector(115, 115, 115), 0);
	Add(TEXT("Cube"), FVector(15, 150, -15), FRotator(0, 0, 8), FVector(62, 62, 170), 0);
	Add(TEXT("Cube"), FVector(15, -150, -15), FRotator(0, 0, -8), FVector(62, 62, 170), 0);
	Add(TEXT("Sphere"), FVector(25, 160, -115), FRotator::ZeroRotator, FVector(100, 100, 100), 1);
	Add(TEXT("Sphere"), FVector(25, -160, -115), FRotator::ZeroRotator, FVector(100, 100, 100), 1);
	Add(TEXT("Sphere"), FVector(35, 0, 155), FRotator::ZeroRotator, FVector(120, 105, 105), 0);
	Add(TEXT("Sphere"), FVector(88, 32, 165), FRotator::ZeroRotator, FVector(24, 24, 24), 2);
	Add(TEXT("Sphere"), FVector(88, -32, 165), FRotator::ZeroRotator, FVector(24, 24, 24), 2);
	Add(TEXT("Cube"), FVector(108, 0, 12), FRotator::ZeroRotator, FVector(8, 14, 130), 2);
	Add(TEXT("Cube"), FVector(108, 40, 40), FRotator(0, 0, 35), FVector(8, 12, 90), 2);
	Add(TEXT("Cube"), FVector(108, -40, 40), FRotator(0, 0, -35), FVector(8, 12, 90), 2);
	Add(TEXT("Cube"), FVector(0, 155, -20), FRotator::ZeroRotator, FVector(66, 10, 120), 2);
	Add(TEXT("Cube"), FVector(0, -155, -20), FRotator::ZeroRotator, FVector(66, 10, 120), 2);
	for (int32 i = 0; i < 3; ++i)
	{
		Add(TEXT("Cube"), FVector::ZeroVector, FRotator(20 * i, 30 * i, 45), FVector(28, 28, 64), 3, 215.0f, 70.0f, i * 120.0f, 20.0f);
	}
	if (bBossGolem || bClassicBody)
	{
		// The hard hat, with its lamp, and a back full of platinum: this is, after all, a platinum mine.
		Add(TEXT("Cone"), FVector(35, 0, 238), FRotator::ZeroRotator, FVector(150, 150, 60), 4);
		Add(TEXT("Sphere"), FVector(95, 0, 232), FRotator::ZeroRotator, FVector(32, 32, 32), 2);
		for (int32 i = 0; i < 7; ++i)
		{
			const float Side = (i % 2 == 0) ? 1.0f : -1.0f;
			Add(TEXT("Cube"), FVector(-115, Side * (20 + 25 * i), 40 + 14 * i), FRotator(15 * i, 25 * i, 30 + 9 * i), FVector(38, 38, 170 + 10 * i), 3);
		}
		for (int32 i = 3; i < 6; ++i)
		{
			Add(TEXT("Cube"), FVector::ZeroVector, FRotator(20 * i, 30 * i, 45), FVector(34, 34, 80), 3, 290.0f, -55.0f, i * 120.0f, 120.0f);
		}
	}

	GlowLight = NewObject<UPointLightComponent>(this);
	GlowLight->SetupAttachment(GetRootComponent());
	GlowLight->SetRelativeLocation(FVector(70.0f, 0.0f, 100.0f) * S);
	GlowLight->SetCastShadows(false);
	GlowLight->SetLightColor(FLinearColor(1.0f, 0.45f, 0.12f));
	GlowLight->SetAttenuationRadius(1500.0f * S);
	GlowLight->SetIntensity(1800.0f);
	GlowLight->RegisterComponent();
}

void ADCCEnemyCharacter_RedGolem::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Rooted: it never walks, whatever the AI or the stat block would like.
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = 0.0f;
		Move->MaxAcceleration = 0.0f;
		if (HasAuthority())
		{
			Move->Velocity = FVector(0.0f, 0.0f, Move->Velocity.Z);
		}
	}

	if (HasAuthority())
	{
		ServerTickMoves(DeltaSeconds);
	}
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	const bool bDown = !IsAlive();
	if (bDown && DeathSeconds <= 0.0f)
	{
		// It crumbles: stone breaking, then the pile settling (2026-12-03, recorded rock sounds).
		const FVector Here = GetActorLocation();
		DCCSynth::PlayCave(GetWorld(), TEXT("Cave_CaveIn"), 0, &Here, Beast ? 2.0f : 1.3f, Beast ? 0.7f : 0.95f, DCCSynth::Falloff(1800.0f, 8000.0f));
		DCCSynth::PlayCave(GetWorld(), TEXT("Cave_Crumble"), 3, &Here, 1.6f, Beast ? 0.65f : FMath::FRandRange(0.85f, 1.0f), DCCSynth::Falloff(1500.0f, 7000.0f));
	}
	DeathSeconds = bDown ? DeathSeconds + DeltaSeconds : 0.0f;
	if (Rock || Beast)
	{
		const float Shared = SharedNow();
		const float S = RockScale.X;
		// Walking: how far it moved this frame becomes a lumbering sway.
		const float Moved = FVector::Dist2D(GetActorLocation(), LastSeenAt);
		LastSeenAt = GetActorLocation();
		WalkSway = FMath::FInterpTo(WalkSway, DeltaSeconds > 0.0f && Moved / DeltaSeconds > 15.0f && Moved < 500.0f ? 1.0f : 0.0f, DeltaSeconds, 4.0f);
		FVector Offset = FVector(0.0f, 0.0f, FMath::Abs(FMath::Sin(Time * 3.2f)) * 0.03f * RockHeight * WalkSway);
		FRotator Tilt(FMath::Sin(Time * 1.6f) * 2.0f * WalkSway, 0.0f, FMath::Sin(Time * 3.2f) * 4.0f * WalkSway);
		// Breathing, and the shudder of a channel.
		float Breath = 1.0f + 0.015f * FMath::Sin(Time * 1.3f + Home.X);
		if (ChannelGlow > 0.01f)
		{
			Offset += FVector(FMath::FRandRange(-1.0f, 1.0f), FMath::FRandRange(-1.0f, 1.0f), 0.0f) * 0.012f * RockHeight * ChannelGlow;
			Tilt.Pitch -= 6.0f * ChannelGlow; // leans in to it
		}
		// A strike: a lunge forward and back over half a second.
		const float Lunge = Time - LungeAt;
		if (Lunge >= 0.0f && Lunge < 0.55f)
		{
			const float K = FMath::Sin(Lunge / 0.55f * PI);
			Tilt.Pitch -= 16.0f * K;
			Offset.X += 0.12f * RockHeight * K;
		}
		// The burrow: down into the floor, gone, then up through it.
		float Sink = 0.0f;
		const float SinceBurrow = Shared - BurrowAt;
		const float SinceEmerge = Shared - EmergedAt;
		if (SinceBurrow >= 0.0f && SinceBurrow < BurrowDown + UnderSeconds && EmergedAt < BurrowAt)
		{
			Sink = FMath::Clamp(SinceBurrow / BurrowDown, 0.0f, 1.0f);
			Offset += FVector(FMath::FRandRange(-1.0f, 1.0f), FMath::FRandRange(-1.0f, 1.0f), 0.0f) * 12.0f;
		}
		else if (SinceEmerge >= 0.0f && SinceEmerge < 0.5f)
		{
			Sink = 1.0f - SinceEmerge / 0.5f;
		}
		if (SeenBurrow != BurrowAt && SinceBurrow >= 0.0f && SinceBurrow < 1.0f)
		{
			SeenBurrow = BurrowAt;
			{
				const FVector Hole = GetActorLocation() - FVector(0, 0, RockHeight * 0.45f);
				DCCSynth::PlayCave(GetWorld(), TEXT("Cave_Rumble"), 0, &Hole, 1.4f, 0.8f, DCCSynth::Falloff(2000.0f, 9000.0f));
				DCCSynth::PlayCave(GetWorld(), TEXT("Cave_Crumble"), 3, &Hole, 1.6f, FMath::FRandRange(0.6f, 0.75f), DCCSynth::Falloff(1500.0f, 7000.0f));
			}
			if (UNiagaraSystem* Dirt = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/NiagaraExamples/FX_Explosions/NS_Dirt_Explosion_Medium.NS_Dirt_Explosion_Medium")))
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Dirt, GetActorLocation() - FVector(0, 0, RockHeight * 0.45f), FRotator::ZeroRotator, FVector(3.0f));
			}
		}
		if (SeenEmerge != EmergedAt && SinceEmerge >= 0.0f && SinceEmerge < 1.0f)
		{
			SeenEmerge = EmergedAt;
			const FVector Ground = GetActorLocation() - FVector(0, 0, RockHeight * 0.45f);
			DCCSynth::PlayCave(GetWorld(), TEXT("Cave_CaveIn"), 0, &Ground, 1.8f, 0.75f, DCCSynth::Falloff(2000.0f, 9000.0f));
			DCCSynth::PlayCave(GetWorld(), TEXT("Cave_BoulderDrop"), 0, &Ground, 1.6f, 0.6f, DCCSynth::Falloff(1500.0f, 7000.0f));
			if (UNiagaraSystem* Wave = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave")))
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Wave, Ground, FRotator::ZeroRotator, FVector(ShockRadius / 150.0f));
			}
			if (UNiagaraSystem* Dirt = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/NiagaraExamples/FX_Explosions/NS_Dirt_Explosion.NS_Dirt_Explosion")))
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Dirt, Ground, FRotator::ZeroRotator, FVector(4.0f));
			}
		}
		// Purple pulses while it channels: the hum made visible, out to the edge of its ring.
		if (ChannelGlow > 0.3f && Time - LastPulseAt > 0.9f && !bDown)
		{
			LastPulseAt = Time;
			if (UNiagaraSystem* Wave = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave")))
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Wave, GetActorLocation() - FVector(0, 0, RockHeight * 0.45f), FRotator::ZeroRotator, FVector(HumRadius / 150.0f));
			}
		}
		const float Crumbled = bDown ? FMath::Clamp(1.0f - DeathSeconds / 2.2f, 0.0f, 1.0f) : 1.0f;
		if (Beast)
		{
			// The beast: posed by its bones; the component only sinks (burrow, death) and shakes (a channel).
			const FVector Shake = ChannelGlow > 0.01f ? FVector(Offset.X, Offset.Y, 0.0f) : FVector::ZeroVector;
			Beast->SetVisibility(Sink < 0.98f && Crumbled > 0.0f);
			if (HitBox)
			{
				HitBox->SetCollisionEnabled(Sink < 0.5f && Crumbled > 0.5f ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
			}
			Beast->SetRelativeLocation(BeastBase + Shake - FVector(0, 0, BeastHeight * (Sink + (1.0f - Crumbled) * 0.8f)));
			PoseBeast(DeltaSeconds, Time, Shared, WalkSway);
			TickBossMusic();
			if (TickTransformVisuals(Time, Shared))
			{
				return;
			}
			if (GlowLight)
			{
				const float Roar = FMath::Clamp(1.0f - FMath::Abs((Shared - RoarAt) / RoarSeconds - 0.4f) * 2.2f, 0.0f, 1.0f);
				GlowLight->SetIntensity(Crumbled <= 0.0f || Sink > 0.5f ? 0.0f : (2500.0f + 800.0f * FMath::Sin(Time * 1.2f) + 30000.0f * ChannelGlow + 40000.0f * Roar) * Crumbled);
			}
			return;
		}
		Rock->SetVisibility(Sink < 0.98f && Crumbled > 0.0f);
		Rock->SetRelativeLocation(RockBase + FRotator(0, 0, 0).RotateVector(Offset) - FVector(0, 0, RockHeight * (Sink + (1.0f - Crumbled))));
		Rock->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f) + Tilt);
		Rock->SetRelativeScale3D(FVector(RockScale.X, RockScale.Y, RockScale.Z * Breath) * FMath::Max(0.05f, Crumbled));
		(void)S;
		if (GlowLight)
		{
			GlowLight->SetIntensity(Crumbled <= 0.0f || Sink > 0.5f ? 0.0f : (1800.0f + 60000.0f * ChannelGlow) * Crumbled);
		}
		return;
	}
	// A dead golem crumbles: every piece shrinks into the floor over two seconds.
	const float Crumble = bDown ? FMath::Clamp(1.0f - DeathSeconds / 2.2f, 0.0f, 1.0f) : 1.0f;
	const float FloorZ = -200.0f * BodyScale;

	for (int32 i = 0; i < Parts.Num() && i < Info.Num(); ++i)
	{
		UStaticMeshComponent* Part = Parts[i];
		if (!Part)
		{
			continue;
		}
		const FPartInfo& P = Info[i];
		FVector At = P.Base * BodyScale;
		if (P.OrbitRadius > 0.0f)
		{
			const float A = FMath::DegreesToRadians(P.Phase + Time * P.OrbitSpeed);
			At = FVector(FMath::Cos(A) * P.OrbitRadius, FMath::Sin(A) * P.OrbitRadius, P.Height) * BodyScale;
			Part->SetRelativeRotation(FRotator(Time * 40.0f + P.Phase, Time * 55.0f, 45.0f));
		}
		At.Z = FMath::Lerp(FloorZ, At.Z, Crumble);
		Part->SetRelativeLocation(At);
		Part->SetRelativeScale3D(P.Scale * BodyScale * Crumble);
	}
	if (GlowLight)
	{
		GlowLight->SetIntensity(Crumble <= 0.0f ? 0.0f : (1800.0f + 70000.0f * ChannelGlow) * Crumble);
		GlowLight->SetLightColor(FLinearColor::LerpUsingHSV(FLinearColor(1.0f, 0.45f, 0.12f), FLinearColor(1.0f, 0.85f, 0.55f), ChannelGlow));
	}
	if (bClassicBody)
	{
		TickBossMusic(); // his old theme, the amethyst one, for whoever is in the cave with him
	}
}

ADCCEnemyCharacter_Resinator::ADCCEnemyCharacter_Resinator()
{
	DisplayName = NSLOCTEXT("DCC", "ResinatorName", "The Red Rock Resinator");
	bBossGolem = true;
	FightHitPoints = 3200;
	HumRadius = 1400.0f;
	BreakFraction = 0.06f; // of a very large number
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->InitCapsuleSize(260.0f, 480.0f);
	}
	if (Stats)
	{
		Stats->Level = 9;
		Stats->AbilityScores.SetScore(EDCCAbility::Strength, 8);
		Stats->AbilityScores.SetScore(EDCCAbility::Constitution, 9);
	}
	WeaponDamageDie = 20;
	AttackCooldownSeconds = 4.0f;
	AttackRange = 1.0f; // it never takes the ordinary swing: its sweeps are its own (ServerTickBeast)
	AggroRadius = 3200.0f;
	CorpseLifeSpan = 8.0f;
}

ADCCEnemyCharacter_PilotResinator::ADCCEnemyCharacter_PilotResinator()
{
	DisplayName = NSLOCTEXT("DCC", "PilotResinatorName", "The Red Rock Resinator (Pilot)");
	bClassicBody = true;
	FightHitPoints = 2400; // the grotto sets it for the party's size before he finishes spawning
	HumRadius = 1300.0f;
	BreakFraction = 0.12f;
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->InitCapsuleSize(260.0f, 480.0f);
	}
	if (Stats)
	{
		Stats->Level = 8;
		Stats->AbilityScores.SetScore(EDCCAbility::Strength, 7);
		Stats->AbilityScores.SetScore(EDCCAbility::Constitution, 8);
	}
	WeaponDamageDie = 16;
	AttackCooldownSeconds = 3.2f;
	AttackRange = 430.0f;
	bThrowsRocks = true; // so a crawler out of reach is not safe
	AggroRadius = 2800.0f;
	LeashRadius = 2600.0f;
	CorpseLifeSpan = 10.0f;
}

float ADCCEnemyCharacter_RedGolem::SharedNow() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? float(State->GetServerWorldTimeSeconds()) : (World ? World->GetTimeSeconds() : 0.0f);
}

bool ADCCEnemyCharacter_RedGolem::IsBurrowed() const
{
	const float Since = SharedNow() - BurrowAt;
	return EmergedAt < BurrowAt && Since >= BurrowDown * 0.6f && Since < BurrowDown + UnderSeconds;
}

void ADCCEnemyCharacter_RedGolem::OnAttackVisual()
{
	LungeAt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
}

// Server: a golem lumbers to a new spot near its post now and then (never while it channels); the boss also burrows, travels
// under the floor and bursts up near a crawler, with a flash and a shockwave that hurts whoever it catches.
void ADCCEnemyCharacter_RedGolem::ServerTickMoves(float DeltaSeconds)
{
	if (!IsAlive())
	{
		return;
	}
	const float Now = SharedNow();
	const bool bQuiet = ChannelGlow < 0.01f;

	// The burrow (the boss).
	if (bBossGolem)
	{
		const float Since = Now - BurrowAt;
		const bool bUnder = EmergedAt < BurrowAt && Since >= 0.0f;
		if (bUnder && Since >= BurrowDown && GetActorLocation() != FVector(EmergeAt))
		{
			SetActorLocation(EmergeAt, false, nullptr, ETeleportType::TeleportPhysics); // travels under
		}
		if (bUnder && Since >= BurrowDown + UnderSeconds)
		{
			EmergedAt = Now;
			bShockDealt = false;
			if (bTransformBurrow)
			{
				FinishTransform(Now);
			}
			else
			{
				Home = GetActorLocation();
			}
		}
		if (!bShockDealt && Now - EmergedAt >= 0.15f)
		{
			bShockDealt = true;
			for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
			{
				ADCCCharacterBase* Who = *It;
				if (Who == this || !Who->IsAlive() || Cast<ADCCEnemyCharacter_RedGolem>(Who) || !Who->Stats)
				{
					continue;
				}
				const FVector D = Who->GetActorLocation() - GetActorLocation();
				if (D.Size2D() < ShockRadius && FMath::Abs(D.Z) < 600.0f)
				{
					Who->Stats->ApplyDamage(14, EDCCDamageType::Bludgeoning);
					Who->LaunchCharacter(D.GetSafeNormal2D() * 900.0f + FVector(0, 0, 450.0f), true, true);
				}
			}
		}
		if (!bUnder && bQuiet && Now >= NextGeodesAt && Now - EmergedAt > 6.0f && Now < NextBurrowAt - 8.0f)
		{
			ServerEruptGeodes(Now);
		}
		const bool bBusy = (Now - StrikeAt < 2.9f && Now >= StrikeAt) || (Now - RoarAt < RoarSeconds && Now >= RoarAt);
		// At half health: under, to transform (once).
		if (!bMolten && !bTransformBurrow && !bUnder && !bBusy && Stats && Stats->MaxHitPoints > 0
			&& float(Stats->CurrentHitPoints) / Stats->MaxHitPoints < 0.5f)
		{
			StartTransform(Now);
			return;
		}
		if (!bUnder && bQuiet && !bBusy && Now >= NextBurrowAt && Now - EmergedAt > 8.0f)
		{
			// Somebody to come up under: a crawler or a rival near enough, else back to its post.
			TArray<FVector> Near;
			for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
			{
				if (*It != this && It->IsAlive() && !Cast<ADCCEnemyCharacter_RedGolem>(*It) && FVector::Dist2D(It->GetActorLocation(), Home) < 3200.0f
					&& FMath::Abs(It->GetActorLocation().Z - GetActorLocation().Z) < 800.0f)
				{
					Near.Add(It->GetActorLocation());
				}
			}
			FVector Goal = Near.Num() > 0 ? Near[FMath::RandRange(0, Near.Num() - 1)] : Home;
			Goal.Z = GetActorLocation().Z;
			Goal += FVector(FMath::FRandRange(-250.0f, 250.0f), FMath::FRandRange(-250.0f, 250.0f), 0.0f); // close, not on top
			EmergeAt = Goal;
			BurrowAt = Now;
			NextBurrowAt = Now + FMath::FRandRange(60.0, 80.0);
			return;
		}
		if (bUnder)
		{
			return;
		}
		ServerTickBeast(DeltaSeconds, Now, bQuiet);
		return;
	}

	// Wandering: a few metres from its post, slowly, when it is not humming.
	if (!bQuiet)
	{
		bWandering = false;
		return;
	}
	if (!bWandering && Now >= NextWanderAt)
	{
		const float Reach = bBossGolem ? 600.0f : 450.0f;
		WanderTo = Home + FVector(FMath::FRandRange(-Reach, Reach), FMath::FRandRange(-Reach, Reach), 0.0f);
		WanderTo.Z = GetActorLocation().Z;
		bWandering = true;
	}
	if (bWandering)
	{
		const FVector To = WanderTo - GetActorLocation();
		const float Step = (bBossGolem ? 70.0f : 90.0f) * DeltaSeconds;
		if (To.Size2D() <= Step)
		{
			bWandering = false;
			NextWanderAt = Now + FMath::FRandRange(8.0, 16.0);
		}
		else
		{
			const FVector Dir = To.GetSafeNormal2D();
			SetActorLocation(GetActorLocation() + Dir * Step, true);
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.0f, Dir.Rotation().Yaw, 0.0f), DeltaSeconds, 1.5f));
		}
	}
}


// The boss splits the floor: two or three geodes under crawlers and rivals near it (at most four standing at once).
void ADCCEnemyCharacter_RedGolem::ServerEruptGeodes(float Now)
{
	NextGeodesAt = Now + FMath::FRandRange(30.0f, 40.0f);
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	int32 Standing = 0;
	for (TActorIterator<ADCCAmethystGeode> It(World); It; ++It)
	{
		Standing += It->IsAlive() ? 1 : 0;
	}
	TArray<FVector> Under;
	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		if (*It != this && It->IsAlive() && !Cast<ADCCEnemyCharacter_RedGolem>(*It) && !Cast<ADCCAmethystGeode>(*It)
			&& FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 3400.0f && FMath::Abs(It->GetActorLocation().Z - GetActorLocation().Z) < 900.0f)
		{
			Under.Add(It->GetActorLocation());
		}
	}
	if (Under.IsEmpty())
	{
		return;
	}
	// Gated by its health (2026-12-01, Zoe: "the spires should only come like, 1 at a time a quarter of the way through, and 2 at
	// a time halfway through"): none until it has lost a quarter, then one at a time, then two below half; never more than
	// three standing.
	const float Health = Stats && Stats->MaxHitPoints > 0 ? float(Stats->CurrentHitPoints) / Stats->MaxHitPoints : 1.0f;
	const int32 Want = FMath::Min(Health < 0.5f ? 2 : Health < 0.75f ? 1 : 0, 3 - Standing);
	if (Want <= 0)
	{
		return;
	}
	const float FloorZ = GetActorLocation().Z - (GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 480.0f);
	for (int32 i = 0; i < Want; ++i)
	{
		FVector At = Under[FMath::RandRange(0, Under.Num() - 1)] + FVector(FMath::FRandRange(-180.0f, 180.0f), FMath::FRandRange(-180.0f, 180.0f), 0.0f);
		At.Z = FloorZ + 130.0f;
		// Stand it on the real floor under that spot, not on a height guessed from the boss (who may be half burrowed).
		FHitResult Hit;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(GeodeFloor), false, this);
		if (World->LineTraceSingleByObjectType(Hit, FVector(At.X, At.Y, FloorZ + 600.0f), FVector(At.X, At.Y, FloorZ - 1500.0f), FCollisionObjectQueryParams(ECC_WorldStatic), Query))
		{
			At.Z = Hit.ImpactPoint.Z + 130.0f;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ADCCAmethystGeode* Geode = World->SpawnActorDeferred<ADCCAmethystGeode>(ADCCAmethystGeode::StaticClass(), FTransform(At), nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Geode->EruptAt = Now + ADCCAmethystGeode::CrackSeconds;
			Geode->FinishSpawning(FTransform(At));
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Center] the floor cracks: %d geodes coming"), Want);
}

// ---- the geode ----

ADCCAmethystGeode::ADCCAmethystGeode()
{
	PrimaryActorTick.bCanEverTick = true;
	DisplayName = NSLOCTEXT("DCC", "GeodeName", "Amethyst Geode");
	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->SetVisibility(false);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->InitCapsuleSize(110.0f, 130.0f);
	}
	if (Stats)
	{
		Stats->Level = 6;
		auto Made = [this](EDCCDamageType Type, EDCCResistanceLevel Level)
		{
			FDCCResistanceSource Source;
			Source.Label = NSLOCTEXT("DCC", "GeodeMaterial", "Amethyst and rock");
			Source.Type = Type;
			Source.Level = Level;
			Stats->InnateResistances.Add(Source);
		};
		Made(EDCCDamageType::Bludgeoning, EDCCResistanceLevel::Vulnerable);
		Made(EDCCDamageType::Piercing, EDCCResistanceLevel::Resistant);
		Made(EDCCDamageType::Poison, EDCCResistanceLevel::Immune);
		Made(EDCCDamageType::Necrotic, EDCCResistanceLevel::Immune);
		Made(EDCCDamageType::Psychic, EDCCResistanceLevel::Immune);
	}
	bSiegeMarch = true; // it never walks or swings: the hum is its attack
	bSiegeFight = false;
	AttackRange = 0.0f;
	AggroRadius = 0.0f;
	CorpseLifeSpan = 3.0f;
	HitStaggerStrength = 0.0f;
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = 0.0f;
		Move->GravityScale = 0.0f;
		Move->SetMovementMode(MOVE_Flying);
		Move->DefaultLandMovementMode = MOVE_Flying;
	}
}

void ADCCAmethystGeode::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCAmethystGeode, EruptAt);
}

float ADCCAmethystGeode::SharedNow() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? float(State->GetServerWorldTimeSeconds()) : (World ? World->GetTimeSeconds() : 0.0f);
}

bool ADCCAmethystGeode::IsUp() const
{
	return IsAlive() && SharedNow() >= EruptAt;
}

int32 ADCCAmethystGeode::ModifyIncomingDamage(int32 Damage, ADCCCharacterBase* From)
{
	return IsUp() ? Super::ModifyIncomingDamage(Damage, From) : 0; // nothing to hit while it is still under the floor
}

void ADCCAmethystGeode::BeginPlay()
{
	Super::BeginPlay();
	// A geode is set in the floor: no walking, no gravity, no fall to take damage from. (The character base puts every
	// pawn back on its feet at BeginPlay, which made the constructor's flying mode fall 59 m and break on landing.)
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->GravityScale = 0.0f;
		Move->Velocity = FVector::ZeroVector;
		Move->DisableMovement();
	}
	if (HasAuthority() && Stats)
	{
		Stats->RecalculateDamageResistances();
		Stats->RefreshDerivedStats(false);
		Stats->MaxHitPoints = 160;
		Stats->CurrentHitPoints = 160;
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		BuildBody();
	}
}

void ADCCAmethystGeode::BuildBody()
{
	const float Half = GetCapsuleComponent() ? GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() : 130.0f;
	UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Megastructure_Scifi_World/Materials/Master/M_emissive.M_emissive"));
	UMaterialInterface* Flat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	auto Part = [this](UStaticMesh* PartMesh) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* P = NewObject<UStaticMeshComponent>(this);
		P->SetStaticMesh(PartMesh);
		P->SetMobility(EComponentMobility::Movable);
		P->SetupAttachment(GetRootComponent());
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->RegisterComponent();
		return P;
	};
	// Zoe's geode once it is imported; crystals until then.
	if (UStaticMesh* Model = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DCC/Characters/Golems/Geode/Geode_Game/StaticMeshes/Geode_Game.Geode_Game")))
	{
		const FBox Box = Model->GetBoundingBox();
		const float Fit = BodyHeight / FMath::Max(1.0f, Box.GetSize().Z);
		Body = Part(Model);
		Body->SetRelativeScale3D(FVector(Fit));
		Body->SetRelativeLocation(FVector(-Box.GetCenter().X * Fit, -Box.GetCenter().Y * Fit, -Half - Box.Min.Z * Fit));
	}
	else if (UStaticMesh* Cone = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone")))
	{
		for (int32 i = 0; i < 7; ++i)
		{
			UStaticMeshComponent* C = Part(Cone);
			const float A = i * 2.0f * PI / 6.0f;
			const bool bMiddle = i == 6;
			const float Tall = bMiddle ? 2.6f : FMath::FRandRange(1.2f, 1.9f);
			C->SetRelativeScale3D(FVector(bMiddle ? 0.9f : 0.55f, bMiddle ? 0.9f : 0.55f, Tall));
			C->SetRelativeLocationAndRotation(bMiddle ? FVector(0, 0, -Half + Tall * 50.0f) : FVector(FMath::Cos(A) * 70.0f, FMath::Sin(A) * 70.0f, -Half + Tall * 40.0f),
				bMiddle ? FRotator::ZeroRotator : FRotator(FMath::Cos(A) * 25.0f, 0.0f, FMath::Sin(A) * -25.0f));
			if (Glow)
			{
				UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Glow, C);
				Mid->SetVectorParameterValue(TEXT("Emissive Color"), FLinearColor(0.55f, 0.12f, 1.0f) * 3.0f);
				C->SetMaterial(0, Mid);
			}
			Crystals.Add(C);
		}
	}
	// The cracks: a dark scar and purple light running out through it, until it erupts.
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Cyl && Flat)
	{
		UStaticMeshComponent* Scar = Part(Cyl);
		Scar->SetRelativeScale3D(FVector(BlastRadius / 50.0f, BlastRadius / 50.0f, 0.02f));
		Scar->SetRelativeLocation(FVector(0, 0, -Half + 2.0f));
		UMaterialInstanceDynamic* Dark = UMaterialInstanceDynamic::Create(Flat, Scar);
		Dark->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.02f, 0.01f, 0.025f));
		Scar->SetMaterial(0, Dark);
		Cracks.Add(Scar);
	}
	if (Cube && Glow)
	{
		for (int32 i = 0; i < 9; ++i)
		{
			UStaticMeshComponent* Line = Part(Cube);
			const float Yaw = i * 40.0f + FMath::FRandRange(-12.0f, 12.0f);
			Line->SetRelativeRotation(FRotator(0.0f, Yaw, 0.0f));
			Line->SetRelativeLocation(FRotator(0.0f, Yaw, 0.0f).RotateVector(FVector(BlastRadius * 0.45f, 0.0f, -Half + 4.0f)));
			Line->SetRelativeScale3D(FVector(0.01f, 0.06f, 0.02f));
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Glow, Line);
			Mid->SetVectorParameterValue(TEXT("Emissive Color"), FLinearColor(0.6f, 0.15f, 1.0f) * 6.0f);
			Line->SetMaterial(0, Mid);
			Cracks.Add(Line);
		}
	}
}

void ADCCAmethystGeode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Now = SharedNow();
	const float Since = Now - EruptAt;   // negative while the floor cracks
	const float Half = GetCapsuleComponent() ? GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() : 130.0f;
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Server: the blast as it comes up, then the hum, then the end of it.
	if (HasAuthority() && IsAlive())
	{
		if (!bBlastDealt && Since >= 0.0f)
		{
			bBlastDealt = true;
			NextAuraTick = Now + 0.5f;
			for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
			{
				ADCCCharacterBase* Who = *It;
				if (Who == this || !Who->IsAlive() || !Who->Stats || Cast<ADCCEnemyCharacter_RedGolem>(Who) || Cast<ADCCAmethystGeode>(Who))
				{
					continue;
				}
				const FVector D = Who->GetActorLocation() - GetActorLocation();
				if (D.Size2D() < BlastRadius && FMath::Abs(D.Z) < 400.0f)
				{
					Who->Stats->ApplyDamage(10, EDCCDamageType::Piercing); // 2026-12-01: was 18
					Who->LaunchCharacter(D.GetSafeNormal2D() * 700.0f + FVector(0, 0, 550.0f), true, true);
				}
			}
		}
		if (bBlastDealt && Now >= NextAuraTick)
		{
			NextAuraTick = Now + 0.5f;
			for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
			{
				ADCCCharacterBase* Who = *It;
				if (Who == this || !Who->IsAlive() || !Who->Stats || Cast<ADCCEnemyCharacter_RedGolem>(Who) || Cast<ADCCAmethystGeode>(Who))
				{
					continue;
				}
				if (FVector::Dist2D(Who->GetActorLocation(), GetActorLocation()) < AuraRadius && FMath::Abs(Who->GetActorLocation().Z - GetActorLocation().Z) < 400.0f)
				{
					Who->Stats->ConsumeStamina(Who->Stats->MaxStamina * 0.03f); // the dark hum takes your breath (was 6%)
					Who->Stats->ApplyDamage(1, EDCCDamageType::Psychic);
				}
			}
		}
		if (Since > LifeSeconds && Stats)
		{
			Stats->ApplyDamage(99999); // it cracks apart on its own
		}
	}

	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// The cracks: spread and brighten until it erupts, then gone.
	const float Crack = FMath::Clamp(1.0f + Since / CrackSeconds, 0.0f, 1.0f);
	for (int32 i = 0; i < Cracks.Num(); ++i)
	{
		if (UStaticMeshComponent* C = Cracks[i])
		{
			C->SetVisibility(Since < 0.4f);
			if (i > 0)
			{
				C->SetRelativeScale3D(FVector(0.01f + Crack * BlastRadius / 100.0f * 0.9f, 0.06f, 0.02f));
			}
		}
	}
	if (Since < 0.0f && World->GetTimeSeconds() - LastDust > 0.45f)
	{
		LastDust = World->GetTimeSeconds();
		if (UNiagaraSystem* Dirt = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/NiagaraExamples/FX_Explosions/NS_Dirt_Explosion_Small.NS_Dirt_Explosion_Small")))
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Dirt, GetActorLocation() + FVector(FMath::FRandRange(-1.0f, 1.0f) * BlastRadius * 0.6f, FMath::FRandRange(-1.0f, 1.0f) * BlastRadius * 0.6f, -Half), FRotator::ZeroRotator, FVector(0.6f));
		}
	}
	// The eruption: dirt, a purple shockwave, the dark hum, and a shake for whoever is near.
	if (!bSeenErupt && Since >= 0.0f && Since < 1.5f)
	{
		bSeenErupt = true;
		const FVector Ground = GetActorLocation() - FVector(0, 0, Half);
		if (UNiagaraSystem* Dirt = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/NiagaraExamples/FX_Explosions/NS_Dirt_Explosion_Medium.NS_Dirt_Explosion_Medium")))
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Dirt, Ground, FRotator::ZeroRotator, FVector(1.6f));
		}
		if (UNiagaraSystem* Wave = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave")))
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Wave, Ground, FRotator::ZeroRotator, FVector(BlastRadius / 150.0f));
		}
		if (UNiagaraSystem* Hum = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/AbsorbtionFX/FX/NS_Absorption_Purple.NS_Absorption_Purple")))
		{
			Aura = UNiagaraFunctionLibrary::SpawnSystemAttached(Hum, GetRootComponent(), NAME_None, FVector(0, 0, -Half * 0.3f), FRotator::ZeroRotator,
				FVector(2.2f), EAttachLocation::KeepRelativeOffset, true, ENCPoolMethod::None);
		}
		if (const APlayerController* PC = World->GetFirstPlayerController())
		{
			if (ADCCCharacterBase* Me = Cast<ADCCCharacterBase>(PC->GetPawn()))
			{
				const float D = FVector::Dist(Me->GetActorLocation(), GetActorLocation());
				if (D < 1800.0f)
				{
					Me->ShakeView(FMath::Lerp(1.0f, 0.3f, D / 1800.0f), 0.5f); // gentler (was 2.2)
				}
			}
		}
	}
	// Rising out of the floor, then holding; crumbling when it breaks.
	const bool bDown = !IsAlive();
	if (bDown && DeathSeconds <= 0.0f)
	{
		const FVector Here = GetActorLocation();
		DCCSynth::PlayCave(GetWorld(), TEXT("Cave_Crumble"), 3, &Here, 1.3f, FMath::FRandRange(1.1f, 1.3f), DCCSynth::Falloff(1000.0f, 5000.0f));
	}
	DeathSeconds = bDown ? DeathSeconds + DeltaSeconds : 0.0f;
	const float Rise = FMath::Clamp(Since / 0.45f, 0.0f, 1.0f);
	const float Crumble = bDown ? FMath::Clamp(1.0f - DeathSeconds / 1.5f, 0.0f, 1.0f) : 1.0f;
	const float Drop = (1.0f - Rise * Crumble) * BodyHeight;
	// Moved by the change in drop since last frame, so each part keeps its own resting place.
	const float Delta = LastDrop - Drop;
	LastDrop = Drop;
	if (Body)
	{
		Body->SetVisibility(Since >= 0.0f && Crumble > 0.0f);
		Body->SetRelativeLocation(Body->GetRelativeLocation() + FVector(0, 0, Delta));
	}
	for (UStaticMeshComponent* C : Crystals)
	{
		if (C)
		{
			C->SetVisibility(Since >= 0.0f && Crumble > 0.0f);
			C->SetRelativeLocation(C->GetRelativeLocation() + FVector(0, 0, Delta));
		}
	}
	if (Aura && bDown)
	{
		Aura->Deactivate();
	}
}


// ---- the beast -----------------------------------------------------------------------------------------------------------

namespace DCCBeastSound
{
	// A roar made in code (no pack has one): two low, detuned growls falling in pitch, rough with noise, clipped warm.
	const TArray<int16>& Roar()
	{
		static TArray<int16> Pcm;
		if (Pcm.Num() == 0)
		{
			const int32 Rate = 22050;
			const float Seconds = 2.6f;
			const int32 N = int32(Rate * Seconds);
			Pcm.SetNumUninitialized(N);
			FRandomStream Rng(4242);
			float P1 = 0.0f, P2 = 0.0f, P3 = 0.0f, Rough = 0.0f;
			for (int32 i = 0; i < N; ++i)
			{
				const float T = float(i) / Rate;
				const float U = T / Seconds;
				const float Env = FMath::Min(1.0f, T / 0.25f) * FMath::Pow(1.0f - U, 0.6f);
				const float Fall = FMath::Lerp(1.0f, 0.72f, U);
				P1 += 2.0f * PI * 62.0f * Fall / Rate;
				P2 += 2.0f * PI * 93.5f * Fall / Rate;
				P3 += 2.0f * PI * 31.0f * Fall / Rate;
				Rough = FMath::Lerp(Rough, Rng.FRandRange(-1.0f, 1.0f), 0.08f);
				const float Growl = (1.0f + 0.5f * FMath::Sin(2.0f * PI * 23.0f * T)) * 0.5f;
				float V = 0.55f * FMath::Sin(P1) * (0.7f + 0.6f * Growl) + 0.35f * FMath::Sin(P2 + FMath::Sin(P1) * 1.4f) + 0.45f * FMath::Sin(P3)
					+ 0.55f * Rough * (0.5f + Growl);
				V = FMath::Tanh(V * 1.8f) * Env;
				Pcm[i] = int16(FMath::Clamp(V * 30000.0f, -32767.0f, 32767.0f));
			}
		}
		return Pcm;
	}

	// The sweep's whoosh, then a thud.
	const TArray<int16>& Sweep()
	{
		static TArray<int16> Pcm;
		if (Pcm.Num() == 0)
		{
			const int32 Rate = 22050;
			const int32 N = int32(Rate * 0.9f);
			Pcm.SetNumUninitialized(N);
			FRandomStream Rng(77);
			float Low = 0.0f, Ph = 0.0f;
			for (int32 i = 0; i < N; ++i)
			{
				const float T = float(i) / Rate;
				Low = FMath::Lerp(Low, Rng.FRandRange(-1.0f, 1.0f), FMath::Lerp(0.25f, 0.04f, FMath::Min(1.0f, T / 0.45f)));
				const float Whoosh = Low * FMath::Sin(PI * FMath::Min(1.0f, T / 0.45f));
				Ph += 2.0f * PI * FMath::Lerp(70.0f, 38.0f, FMath::Clamp((T - 0.4f) / 0.4f, 0.0f, 1.0f)) / Rate;
				const float Thud = T > 0.4f ? FMath::Sin(Ph) * FMath::Exp(-(T - 0.4f) * 9.0f) : 0.0f;
				Pcm[i] = int16(FMath::Clamp(FMath::Tanh((Whoosh * 0.9f + Thud * 1.3f) * 1.5f) * 28000.0f, -32767.0f, 32767.0f));
			}
		}
		return Pcm;
	}

	// The ground under it: a long, low rumble (the transformation).
	const TArray<int16>& Rumble()
	{
		static TArray<int16> Pcm;
		if (Pcm.Num() == 0)
		{
			const int32 Rate = 22050;
			const int32 N = int32(Rate * 2.0f);
			Pcm.SetNumUninitialized(N);
			FRandomStream Rng(9);
			float Low = 0.0f, Ph = 0.0f;
			for (int32 i = 0; i < N; ++i)
			{
				const float T = float(i) / Rate;
				Low = FMath::Lerp(Low, Rng.FRandRange(-1.0f, 1.0f), 0.02f);
				Ph += 2.0f * PI * 34.0f / Rate;
				const float Env = FMath::Sin(PI * T / 2.0f);
				Pcm[i] = int16(FMath::Clamp(FMath::Tanh((Low * 2.5f + 0.5f * FMath::Sin(Ph)) * 1.4f) * Env * 26000.0f, -32767.0f, 32767.0f));
			}
		}
		return Pcm;
	}
}

void ADCCEnemyCharacter_RedGolem::StrikeTimes(uint8 Kind, float& Windup, float& Swing, float& Recover) const
{
	switch (Kind)
	{
	case 1: Windup = 0.7f; Swing = 0.55f; Recover = 1.0f; break;   // the low swipe as it bursts up
	case 2: Windup = 1.1f; Swing = 0.35f; Recover = 0.8f; break;   // a lava rock, thrown
	default:
		Windup = bMolten ? 1.15f : StrikeWindup; Swing = bMolten ? 0.38f : StrikeSweep; Recover = bMolten ? 0.7f : StrikeRecover;
		break;
	}
}

bool ADCCEnemyCharacter_RedGolem::BuildBeast()
{
	if (!LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/DCC/Characters/Golems/AmethystRigged/SK_Amethyst.SK_Amethyst")))
	{
		return false;
	}
	Beast = NewObject<UPoseableMeshComponent>(this);
	Beast->SetupAttachment(GetRootComponent());
	Beast->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beast->SetBoundsScale(1.6f);
	Beast->RegisterComponent();
	GlowLight = NewObject<UPointLightComponent>(this);
	GlowLight->SetupAttachment(GetRootComponent());
	GlowLight->SetCastShadows(false);
	GlowLight->SetAttenuationRadius(3200.0f);
	GlowLight->SetIntensity(9000.0f);
	GlowLight->RegisterComponent();
	ApplyBeastForm(bMolten);
	return true;
}

// The amethyst colossus, or (after the transformation) the molten one: the same rig, its own sculpt and colours.
void ADCCEnemyCharacter_RedGolem::ApplyBeastForm(bool bMoltenForm)
{
	USkeletalMesh* Model = LoadObject<USkeletalMesh>(nullptr, bMoltenForm
		? TEXT("/Game/DCC/Characters/Golems/MoltenRigged/SK_Molten.SK_Molten")
		: TEXT("/Game/DCC/Characters/Golems/AmethystRigged/SK_Amethyst.SK_Amethyst"));
	if (!Beast || !Model)
	{
		return;
	}
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float Half = Capsule ? Capsule->GetUnscaledCapsuleHalfHeight() : 480.0f;
	BeastHeight = bMoltenForm ? 900.0f : 820.0f; // it comes back up bigger
	RockHeight = BeastHeight;
	const FBox B = Model->GetImportedBounds().GetBox();
	const float Fit = BeastHeight / FMath::Max(1.0f, B.GetSize().Z);
	Beast->SetSkinnedAssetAndUpdate(Model);
	Beast->SetRelativeScale3D(FVector(Fit));
	// Faces +Y in its own space, like every body on the shared skeleton: -90 turns it to the actor's forward.
	BeastBase = FVector(0.0f, 0.0f, -Half - B.Min.Z * Fit);
	Beast->SetRelativeLocationAndRotation(BeastBase, FRotator(0.0f, -90.0f, 0.0f));

	// Its own material, made to glow: the veins' emissive pushed hard (and pulsed in PoseBeast). The molten form's lava flows
	// (M_DCC_MoltenFlow, Tools/make_molten_material.py: its own maps plus noise panning through a lava mask).
	BeastGlow = nullptr;
	UMaterialInterface* Flow = bMoltenForm ? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DCC/Characters/Golems/MoltenRigged/M_DCC_MoltenFlow.M_DCC_MoltenFlow")) : nullptr;
	if (UMaterialInterface* Skin = Flow ? Flow : (Model->GetMaterials().Num() > 0 ? Model->GetMaterials()[0].MaterialInterface.Get() : nullptr))
	{
		BeastGlow = UMaterialInstanceDynamic::Create(Skin, this);
		BeastGlow->SetScalarParameterValue(TEXT("EmissiveStrength"), 6.0f);
		for (int32 Slot = 0; Slot < Beast->GetNumMaterials(); ++Slot)
		{
			Beast->SetMaterial(Slot, BeastGlow);
		}
	}

	// The rest pose: bone space, and each bone's rotation in the component (to turn bones about the body's own axes).
	const FReferenceSkeleton& Ref = Model->GetRefSkeleton();
	BeastRest = Ref.GetRefBonePose();
	BeastRestCS.SetNum(BeastRest.Num());
	for (int32 i = 0; i < BeastRest.Num(); ++i)
	{
		const int32 Parent = Ref.GetParentIndex(i);
		BeastRestCS[i] = Parent >= 0 ? BeastRestCS[Parent] * BeastRest[i].GetRotation() : BeastRest[i].GetRotation();
	}
	if (GlowLight)
	{
		GlowLight->SetRelativeLocation(FVector(Half * 0.7f, 0.0f, Half * 0.3f));
		GlowLight->SetLightColor(bMoltenForm ? FLinearColor(1.0f, 0.38f, 0.08f) : FLinearColor(0.55f, 0.2f, 1.0f));
	}
	if (BeastAura)
	{
		BeastAura->DestroyComponent();
		BeastAura = nullptr;
	}
	if (UNiagaraSystem* Hum = LoadObject<UNiagaraSystem>(nullptr, bMoltenForm ? TEXT("/Game/Legendary_Forge/Fx/Fire/NS_fire.NS_fire")
		: TEXT("/Game/AbsorbtionFX/FX/NS_Absorption_Purple.NS_Absorption_Purple")))
	{
		BeastAura = UNiagaraFunctionLibrary::SpawnSystemAttached(Hum, GetRootComponent(), NAME_None, FVector(Half * 0.3f, 0.0f, bMoltenForm ? Half * 0.6f : Half * 0.1f),
			FRotator::ZeroRotator, FVector(bMoltenForm ? 3.0f : 4.0f), EAttachLocation::KeepRelativeOffset, false, ENCPoolMethod::None);
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Center] the Resinator's %s body: %d bones, %.0f cm tall (x%.2f)"), bMoltenForm ? TEXT("molten") : TEXT("amethyst"),
		BeastRest.Num(), BeastHeight, Fit);
}

void ADCCEnemyCharacter_RedGolem::FitHitBox(bool bMoltenForm)
{
	USkeletalMesh* Model = LoadObject<USkeletalMesh>(nullptr, bMoltenForm
		? TEXT("/Game/DCC/Characters/Golems/MoltenRigged/SK_Molten.SK_Molten")
		: TEXT("/Game/DCC/Characters/Golems/AmethystRigged/SK_Amethyst.SK_Amethyst"));
	if (!Model)
	{
		return;
	}
	if (!HitBox)
	{
		HitBox = NewObject<UBoxComponent>(this);
		HitBox->SetupAttachment(GetRootComponent());
		HitBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		HitBox->SetCollisionObjectType(ECC_WorldDynamic);
		HitBox->SetCollisionResponseToAllChannels(ECR_Ignore);
		HitBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		HitBox->SetGenerateOverlapEvents(false);
		HitBox->SetCanEverAffectNavigation(false);
		HitBox->SetHiddenInGame(true);
		HitBox->RegisterComponent();
	}
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float Half = Capsule ? Capsule->GetUnscaledCapsuleHalfHeight() : 480.0f;
	const float Height = bMoltenForm ? 900.0f : 820.0f;
	const FBox B = Model->GetImportedBounds().GetBox();
	const float Fit = Height / FMath::Max(1.0f, B.GetSize().Z);
	// The model faces +Y in its own space; the actor faces +X. Its depth is along the actor's X, its width along Y. A little
	// inside the bounds, so the tips of the spikes do not count as body.
	const FVector Ext(B.GetExtent().Y * Fit * 0.85f, B.GetExtent().X * Fit * 0.85f, B.GetExtent().Z * Fit * 0.95f);
	HitBox->SetBoxExtent(Ext);
	HitBox->SetRelativeLocation(FVector(0.0f, 0.0f, -Half + Ext.Z));
}

float ADCCEnemyCharacter_RedGolem::DistanceToBody(const FVector& From) const
{
	if (!HitBox)
	{
		return Super::DistanceToBody(From);
	}
	const FTransform T = HitBox->GetComponentTransform();
	const FVector Local = T.InverseTransformPositionNoScale(From);
	const FVector Ext = HitBox->GetUnscaledBoxExtent();
	const FVector Clamped(FMath::Clamp(Local.X, -Ext.X, Ext.X), FMath::Clamp(Local.Y, -Ext.Y, Ext.Y), FMath::Clamp(Local.Z, -Ext.Z, Ext.Z));
	return FVector::Dist(Local, Clamped);
}

void ADCCEnemyCharacter_RedGolem::TickBossMusic()
{
	UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Me = PC ? PC->GetPawn() : nullptr;
	const bool bNear = Me && FVector::Dist2D(Me->GetActorLocation(), GetActorLocation()) < (bClassicBody ? 3000.0f : 9000.0f)
		&& FMath::Abs(Me->GetActorLocation().Z - GetActorLocation().Z) < 1800.0f;
	auto Start = [&](const TCHAR* Path, int32 State, float Volume)
	{
		if (BossSong)
		{
			BossSong->FadeOut(1.2f, 0.0f);
		}
		BossSong = nullptr;
		if (USoundBase* Song = LoadObject<USoundBase>(nullptr, Path))
		{
			BossSong = UGameplayStatics::SpawnSound2D(this, Song, Volume, 1.0f, 0.0f, nullptr, false, false);
			if (BossSong)
			{
				BossSong->FadeIn(State == 1 ? 2.5f : 0.3f, Volume);
			}
		}
		BossSongState = State;
	};
	if (!IsAlive() || !bNear)
	{
		if (BossSong && BossSongState != 9)
		{
			BossSong->FadeOut(IsAlive() ? 2.0f : 4.0f, 0.0f);
			BossSong = nullptr;
		}
		BossSongState = IsAlive() ? 0 : 9;
		return;
	}
	// Between the forms (Zoe, 2026-12-03: "boss music transition between phases"): while it is under the floor transforming,
	// the amethyst theme sinks away over most of the burrow, leaving the rumbles; the molten theme's opening hits as it rises.
	if (!bMolten && bTransformingLocal && BossSongState == 1)
	{
		if (BossSong)
		{
			BossSong->FadeOut(TransformUnder * 0.75f, 0.0f);
		}
		BossSong = nullptr;
		BossSongState = 5;
	}
	else if (!bMolten && BossSongState != 1 && BossSongState != 5)
	{
		Start(TEXT("/Game/Songs/Boss/MUS_BlackmoorColossus_Loop.MUS_BlackmoorColossus_Loop"), 1, 0.5f);
	}
	else if (bMolten && (BossSongState < 2 || BossSongState == 5))
	{
		Start(TEXT("/Game/Songs/Boss/MUS_BossBattle8Metal_Opening.MUS_BossBattle8Metal_Opening"), 2, 0.6f);
	}
	else if (bMolten && BossSongState == 2 && (!BossSong || !BossSong->IsPlaying()))
	{
		Start(TEXT("/Game/Songs/Boss/MUS_BossBattle8Metal_Loop.MUS_BossBattle8Metal_Loop"), 3, 0.6f);
	}
}

void ADCCEnemyCharacter_RedGolem::OnRep_Molten()
{
	FitHitBox(bMolten);
	if (Beast && GetNetMode() != NM_DedicatedServer)
	{
		ApplyBeastForm(bMolten);
	}
}

void ADCCEnemyCharacter_RedGolem::TurnBone(FName Bone, const FVector& Axis, float Degrees)
{
	if (!Beast || FMath::IsNearlyZero(Degrees, 0.01f))
	{
		return;
	}
	const USkinnedAsset* Asset = Beast->GetSkinnedAsset();
	const int32 Index = Asset ? Asset->GetRefSkeleton().FindBoneIndex(Bone) : INDEX_NONE;
	if (Index == INDEX_NONE || !Beast->BoneSpaceTransforms.IsValidIndex(Index) || !BeastRestCS.IsValidIndex(Index))
	{
		return;
	}
	const int32 Parent = Asset->GetRefSkeleton().GetParentIndex(Index);
	const FQuat ParentCS = Parent >= 0 ? BeastRestCS[Parent] : FQuat::Identity;
	// The turn, given in the body's rest frame, carried into the parent's frame and applied on top of the bone's own.
	const FQuat Turn(Axis.GetSafeNormal(), FMath::DegreesToRadians(Degrees));
	FTransform& Local = Beast->BoneSpaceTransforms[Index];
	Local.SetRotation((ParentCS.Inverse() * Turn * ParentCS) * Local.GetRotation());
}

// Every machine: the pose for this frame, from the rest pose. Axes in the body's own frame: it faces +Y, up is +Z, and its
// right hand side is -X. Pitch (about the right axis) tips the top of a bone forward; for a hanging arm or leg that swings it
// back, so a forward reach is a negative pitch. Yaw turns toward its right; Roll tips the top toward its left.
void ADCCEnemyCharacter_RedGolem::PoseBeast(float DeltaSeconds, float Time, float Shared, float Walk)
{
	if (!Beast || BeastRest.Num() == 0 || Beast->BoneSpaceTransforms.Num() != BeastRest.Num())
	{
		return;
	}
	Beast->BoneSpaceTransforms = BeastRest;
	const FVector RightAxis(-1, 0, 0), UpAxis(0, 0, 1), FwdAxis(0, 1, 0);
	auto Pitch = [&](const TCHAR* B, float D) { TurnBone(B, RightAxis, D); };
	auto Yaw = [&](const TCHAR* B, float D) { TurnBone(B, UpAxis, D); };
	auto Roll = [&](const TCHAR* B, float D) { TurnBone(B, FwdAxis, D); };
	auto Ease = [](float X) { X = FMath::Clamp(X, 0.0f, 1.0f); return X * X * (3.0f - 2.0f * X); };
	UWorld* World = GetWorld();
	ADCCCharacterBase* Me = nullptr;
	if (const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr)
	{
		Me = Cast<ADCCCharacterBase>(PC->GetPawn());
	}

	// Breathing, and a head that looks about.
	Pitch(TEXT("Spine01"), 2.5f * FMath::Sin(Time * 1.1f));
	Pitch(TEXT("Head"), 4.0f * FMath::Sin(Time * 0.8f + 1.0f));
	Yaw(TEXT("Head"), 9.0f * FMath::Sin(Time * 0.33f));
	Roll(TEXT("Spine"), 1.5f * FMath::Sin(Time * 0.6f));

	// The stalk: a slow, heavy knuckle-walk; arms and legs swing opposite, the hips roll, the shoulders twist.
	StridePhase += DeltaSeconds * 2.6f * Walk;
	const float P = StridePhase;
	if (Walk > 0.01f)
	{
		Pitch(TEXT("LeftUpLeg"), -18.0f * FMath::Sin(P) * Walk);
		Pitch(TEXT("RightUpLeg"), 18.0f * FMath::Sin(P) * Walk);
		Pitch(TEXT("LeftLeg"), 14.0f * FMath::Max(0.0f, FMath::Sin(P + 1.3f)) * Walk);
		Pitch(TEXT("RightLeg"), 14.0f * FMath::Max(0.0f, FMath::Sin(P + 1.3f + PI)) * Walk);
		Pitch(TEXT("LeftArm"), 16.0f * FMath::Sin(P) * Walk);
		Pitch(TEXT("RightArm"), -16.0f * FMath::Sin(P) * Walk);
		Roll(TEXT("Hips"), 4.0f * FMath::Sin(P) * Walk);
		Yaw(TEXT("Spine02"), 6.0f * FMath::Sin(P) * Walk);
	}
	float Lift = FMath::Abs(FMath::Sin(P)) * 0.025f * Walk;

	// A pivot step: the foot on the side it turns toward lifts and swings round, the hips and shoulders lag behind and then
	// follow, and the foot comes down with a stomp.
	const float SincePivot = Shared - PivotAt;
	if (SincePivot >= 0.0f && SincePivot < PivotSeconds())
	{
		const float K = SincePivot / PivotSeconds();
		const float Up = FMath::Sin(PI * FMath::Clamp(K * 1.15f, 0.0f, 1.0f));
		const bool bRightTurn = PivotTo > PivotFrom; // +yaw is toward its right
		const TCHAR* Thigh = bRightTurn ? TEXT("RightUpLeg") : TEXT("LeftUpLeg");
		const TCHAR* Shin = bRightTurn ? TEXT("RightLeg") : TEXT("LeftLeg");
		const float Side = bRightTurn ? 1.0f : -1.0f;
		Pitch(Thigh, -30.0f * Up);
		Pitch(Shin, 26.0f * Up);
		Roll(TEXT("Hips"), Side * 5.0f * Up);
		// The body lags the turn a little: the chest and head still looking where they were, catching up as the foot lands.
		const float Lag = (PivotTo - PivotFrom) * (1.0f - K) * 0.35f * Up;
		Yaw(TEXT("Spine02"), -Lag * 0.5f);
		Yaw(TEXT("Head"), -Lag * 0.6f);
		Pitch(TEXT("Spine01"), 4.0f * Up);
		Lift += 0.015f * Up;
		if (SeenPivotStomp != PivotAt && K > 0.86f)
		{
			SeenPivotStomp = PivotAt;
			const FVector Foot = GetActorLocation() + GetActorRightVector() * Side * BeastHeight * 0.18f - FVector(0, 0, BeastHeight * 0.5f);
			DCCSynth::PlayPcm(World, DCCBeastSound::Sweep(), 22050, &Foot, 0.9f, 0.55f, DCCSynth::Falloff(1200.0f, 6000.0f));
			if (UNiagaraSystem* Dirt = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/NiagaraExamples/FX_Explosions/NS_Dirt_Explosion_Small.NS_Dirt_Explosion_Small")))
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Dirt, Foot, FRotator::ZeroRotator, FVector(2.0f));
			}
			if (Me && FVector::Dist(Me->GetActorLocation(), Foot) < 3000.0f)
			{
				Me->ShakeView(0.7f, 0.3f);
			}
		}
	}

	// The roar: it rears up, arms flung wide, head thrown back, shaking.
	const float SinceRoar = Shared - RoarAt;
	if (SinceRoar >= 0.0f && SinceRoar < RoarSeconds)
	{
		const float E = Ease(SinceRoar / 0.55f) * Ease((RoarSeconds - SinceRoar) / 0.7f);
		const float Tremble = 3.0f * FMath::Sin(Time * 38.0f) * E;
		if (bMolten)
		{
			// The molten body's face sits low in its chest, so bending the spine and throwing the head back tore the chest
			// open (2026-12-07, Zoe: "When it raises its arms the body is still cut into"). It rears from the hips instead,
			// the whole torso one rigid block, the legs turned back so the feet stay down; the spine and head barely bend.
			Pitch(TEXT("Hips"), -10.0f * E + Tremble * 0.5f);
			Pitch(TEXT("LeftUpLeg"), 10.0f * E);
			Pitch(TEXT("RightUpLeg"), 10.0f * E);
			Pitch(TEXT("Spine02"), -3.0f * E);
			Pitch(TEXT("Spine01"), -2.0f * E);
			Pitch(TEXT("neck"), -2.0f * E);
			Pitch(TEXT("Head"), -5.0f * E + Tremble * 0.5f);
		}
		else
		{
			Pitch(TEXT("Spine02"), -12.0f * E);
			Pitch(TEXT("Spine01"), -12.0f * E);
			Pitch(TEXT("Spine"), -10.0f * E + Tremble);
			Pitch(TEXT("neck"), -14.0f * E);
			Pitch(TEXT("Head"), -26.0f * E + Tremble);
		}
		Roll(TEXT("LeftArm"), -48.0f * E);
		Roll(TEXT("RightArm"), 48.0f * E);
		Pitch(TEXT("LeftArm"), -28.0f * E);
		Pitch(TEXT("RightArm"), -28.0f * E);
		Pitch(TEXT("LeftForeArm"), -25.0f * E);
		Pitch(TEXT("RightForeArm"), -25.0f * E);
		Lift += 0.07f * E;
		// Heard and felt once: the roar itself, a shake for whoever is near, a wave.
		if (SeenRoar != RoarAt)
		{
			SeenRoar = RoarAt;
			const FVector Mouth = GetActorLocation() + GetActorForwardVector() * BeastHeight * 0.35f;
			DCCSynth::PlayPcm(World, DCCBeastSound::Roar(), 22050, &Mouth, 1.6f, bMolten ? 0.82f : FMath::FRandRange(0.92f, 1.0f), DCCSynth::Falloff(1500.0f, 9000.0f));
			if (Me)
			{
				const float D = FVector::Dist(Me->GetActorLocation(), GetActorLocation());
				if (D < 6000.0f)
				{
					Me->ShakeView(FMath::Lerp(2.6f, 0.8f, D / 6000.0f), 2.0f);
				}
			}
			if (UNiagaraSystem* Wave = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave")))
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Wave, GetActorLocation() - FVector(0, 0, BeastHeight * 0.5f), FRotator::ZeroRotator, FVector(14.0f));
			}
		}
	}

	// A strike. 0 the sweep: a long wind-up (the arm rises and draws back, the body twists away and rears), then the arm comes
	// down and across in front. 1 the low swipe: crouched, the arm flung wide and low across the floor. 2 a throw: the arm
	// goes up over the head and hurls forward.
	const float SinceStrike = Shared - StrikeAt;
	float Wind, Swing, Recover;
	StrikeTimes(StrikeKind, Wind, Swing, Recover);
	if (SinceStrike >= 0.0f && SinceStrike < Wind + Swing + Recover)
	{
		const float S = StrikeArm == 0 ? 1.0f : -1.0f; // the left arm is on the +X side
		const TCHAR* Arm = StrikeArm == 0 ? TEXT("LeftArm") : TEXT("RightArm");
		const TCHAR* Fore = StrikeArm == 0 ? TEXT("LeftForeArm") : TEXT("RightForeArm");
		// Each kind: the pose at the top of its wind-up (A) and at the end of its swing (B): arm pitch, arm roll, twist, rear, bend.
		float A[5], B[5];
		if (StrikeKind == 1)
		{
			const float a[5] = { -40.0f, -S * 75.0f, -S * 35.0f, 12.0f, -10.0f }, b[5] = { -45.0f, S * 80.0f, S * 40.0f, 18.0f, -5.0f };
			FMemory::Memcpy(A, a, sizeof(A)); FMemory::Memcpy(B, b, sizeof(B));
		}
		else if (StrikeKind == 2)
		{
			const float a[5] = { -150.0f, -S * 15.0f, -S * 15.0f, -14.0f, -60.0f }, b[5] = { -20.0f, 0.0f, S * 15.0f, 10.0f, 0.0f };
			FMemory::Memcpy(A, a, sizeof(A)); FMemory::Memcpy(B, b, sizeof(B));
		}
		else
		{
			const float a[5] = { -75.0f, -S * 45.0f, -S * 22.0f, -10.0f, -35.0f }, b[5] = { 25.0f, S * 40.0f, S * 30.0f, 14.0f, -5.0f };
			FMemory::Memcpy(A, a, sizeof(A)); FMemory::Memcpy(B, b, sizeof(B));
		}
		float Q[5];
		for (int32 k = 0; k < 5; ++k)
		{
			if (SinceStrike < Wind)
			{
				Q[k] = A[k] * Ease(SinceStrike / Wind);
			}
			else
			{
				Q[k] = FMath::Lerp(A[k], B[k], Ease((SinceStrike - Wind) / Swing));
				if (SinceStrike > Wind + Swing)
				{
					Q[k] *= 1.0f - Ease((SinceStrike - Wind - Swing) / Recover);
				}
			}
		}
		if (bMolten && StrikeKind == 2)
		{
			// The overhead throw: a full 150 degrees at the arm webbed the armpit into the chest (2026-12-07). The molten arm
			// goes up to about 120, a fifth of it from the shoulder, which stretches the join far less.
			Pitch(StrikeArm == 0 ? TEXT("LeftShoulder") : TEXT("RightShoulder"), Q[0] * 0.13f);
			Pitch(Arm, Q[0] * 0.67f);
		}
		else
		{
			Pitch(Arm, Q[0]);
		}
		Roll(Arm, Q[1]);
		Pitch(Fore, Q[4]);
		if (bMolten)
		{
			// Molten: the twist and the rear come from the hips, the torso one block (see the roar), legs turned back.
			Yaw(TEXT("Hips"), Q[2] * 0.8f);
			Yaw(TEXT("LeftUpLeg"), -Q[2] * 0.8f);
			Yaw(TEXT("RightUpLeg"), -Q[2] * 0.8f);
			Yaw(TEXT("Spine02"), Q[2] * 0.2f);
			Pitch(TEXT("Hips"), Q[3] * 0.8f);
			Pitch(TEXT("LeftUpLeg"), -Q[3] * 0.8f);
			Pitch(TEXT("RightUpLeg"), -Q[3] * 0.8f);
			Pitch(TEXT("Spine01"), Q[3] * 0.2f);
		}
		else
		{
			Yaw(TEXT("Spine02"), Q[2] * 0.6f);
			Yaw(TEXT("Spine"), Q[2] * 0.4f);
			Pitch(TEXT("Spine01"), Q[3]);
		}
		if (StrikeKind == 1)
		{
			Pitch(TEXT("LeftUpLeg"), -12.0f * Ease(SinceStrike / Wind) * (SinceStrike < Wind + Swing ? 1.0f : 1.0f - Ease((SinceStrike - Wind - Swing) / Recover)));
			Pitch(TEXT("RightUpLeg"), -12.0f * Ease(SinceStrike / Wind) * (SinceStrike < Wind + Swing ? 1.0f : 1.0f - Ease((SinceStrike - Wind - Swing) / Recover)));
		}
		if (StrikeKind != 2 && SeenStrikeHit != StrikeAt && SinceStrike >= Wind + Swing * 0.5f)
		{
			SeenStrikeHit = StrikeAt;
			const float Reach = StrikeKind == 1 ? LowSwipeReach : StrikeReach;
			const FVector Hand = GetActorLocation() + GetActorForwardVector() * Reach * 0.6f - FVector(0, 0, BeastHeight * 0.45f);
			DCCSynth::PlayPcm(World, DCCBeastSound::Sweep(), 22050, &Hand, 1.4f, StrikeKind == 1 ? 0.8f : FMath::FRandRange(0.9f, 1.05f), DCCSynth::Falloff(1200.0f, 7000.0f));
			if (UNiagaraSystem* Dirt = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/NiagaraExamples/FX_Explosions/NS_Dirt_Explosion_Medium.NS_Dirt_Explosion_Medium")))
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Dirt, Hand, FRotator::ZeroRotator, FVector(StrikeKind == 1 ? 3.0f : 2.2f));
			}
			if (StrikeKind == 1)
			{
				if (UNiagaraSystem* Wave = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave")))
				{
					UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Wave, GetActorLocation() - FVector(0, 0, BeastHeight * 0.5f), FRotator::ZeroRotator, FVector(LowSwipeReach / 150.0f));
				}
			}
			if (Me && FVector::Dist(Me->GetActorLocation(), Hand) < 2500.0f)
			{
				Me->ShakeView(StrikeKind == 1 ? 2.0f : 1.4f, 0.45f);
			}
		}
	}
	Beast->MarkRefreshTransformDirty();
	Beast->AddRelativeLocation(FVector(0.0f, 0.0f, Lift * BeastHeight));

	// The glow: always a slow pulse, much brighter as it roars or channels.
	if (BeastGlow)
	{
		const float Roaring = SinceRoar >= 0.0f && SinceRoar < RoarSeconds ? 1.0f : 0.0f;
		// Calm at rest (2026-11-30, Zoe: "way too much going on ... okay for the height of the battle and after channeling"):
		// a dim, slow pulse; the full blaze only while it channels or roars.
		BeastGlow->SetScalarParameterValue(TEXT("EmissiveStrength"), (bMolten ? 2.5f : 1.6f) + 0.6f * FMath::Sin(Time * 1.2f) + 16.0f * ChannelGlow + 16.0f * Roaring);
	}
	// The spark aura, likewise: only for the hum and the roar (the molten fire stays).
	if (BeastAura && !bMolten)
	{
		const bool bLoud = ChannelGlow > 0.25f || (SinceRoar >= 0.0f && SinceRoar < RoarSeconds);
		if (bLoud != BeastAura->IsActive())
		{
			bLoud ? BeastAura->Activate(true) : BeastAura->Deactivate();
		}
	}
}

// Every machine, while it is under the floor transforming: the floor where it went down glows hotter and hotter, cracks and
// rumbles. Returns true when this frame was one of those (the caller leaves its light alone).
bool ADCCEnemyCharacter_RedGolem::TickTransformVisuals(float Time, float Shared)
{
	const float Since = Shared - BurrowAt;
	bTransformingLocal = false;
	if (!(EmergedAt < BurrowAt && Since >= BurrowDown && Since < BurrowDown + UnderSeconds))
	{
		return false;
	}
	// Every burrow now warns where it will come up (2026-12-01, Zoe: "there should be more telegraph before he erupts"):
	// purple light growing out of the floor, rumbles, dust, and a ring pulsing out to the edge of its shockwave. The
	// transformation's long burrow glows orange-hot instead.
	const bool bTransforming = UnderSeconds > BurrowUnder + 1.0f;
	bTransformingLocal = bTransforming;
	const float K = FMath::Clamp((Since - BurrowDown) / UnderSeconds, 0.0f, 1.0f);
	const FVector Ground = GetActorLocation() - FVector(0, 0, (GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 480.0f) - 40.0f);
	if (GlowLight)
	{
		GlowLight->SetLightColor(bTransforming ? FLinearColor::LerpUsingHSV(FLinearColor(0.55f, 0.2f, 1.0f), FLinearColor(1.0f, 0.38f, 0.08f), K)
			: FLinearColor(0.6f, 0.2f, 1.0f));
		GlowLight->SetIntensity((bTransforming ? 6000.0f + 90000.0f * K * K : 4000.0f + 50000.0f * K * K) * (0.8f + 0.2f * FMath::Sin(Time * 9.0f)));
	}
	UWorld* World = GetWorld();
	if (SeenTransform != BurrowAt && bTransforming)
	{
		SeenTransform = BurrowAt;
		if (UNiagaraSystem* Fire = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Legendary_Forge/Fx/Fire/NS_fire.NS_fire")))
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Fire, Ground, FRotator::ZeroRotator, FVector(5.0f));
		}
	}
	if (Time - LastRumble > (bTransforming ? 1.6f - K : 0.9f - 0.4f * K))
	{
		LastRumble = Time;
		if (!bTransforming)
		{
			if (UNiagaraSystem* Wave = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave.NS_Free_Spells_Shockwave")))
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Wave, Ground, FRotator::ZeroRotator, FVector(ShockRadius / 150.0f));
			}
		}
		if (UNiagaraSystem* Dirt = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/NiagaraExamples/FX_Explosions/NS_Dirt_Explosion_Medium.NS_Dirt_Explosion_Medium")))
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Dirt, Ground + FVector(FMath::FRandRange(-500.0f, 500.0f), FMath::FRandRange(-500.0f, 500.0f), 0.0f),
				FRotator::ZeroRotator, FVector(1.5f + 2.0f * K));
		}
		DCCSynth::PlayPcm(World, DCCBeastSound::Rumble(), 22050, &Ground, 0.7f + 0.8f * K, 0.8f, DCCSynth::Falloff(2000.0f, 9000.0f));
		DCCSynth::PlayCave(World, TEXT("Cave_Trickle"), 5, &Ground, 0.8f + 0.8f * K, FMath::FRandRange(0.6f, 0.9f), DCCSynth::Falloff(2000.0f, 9000.0f));
		if (const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr)
		{
			if (ADCCCharacterBase* Me = Cast<ADCCCharacterBase>(PC->GetPawn()))
			{
				if (FVector::Dist(Me->GetActorLocation(), Ground) < 6000.0f)
				{
					Me->ShakeView(bTransforming ? 0.4f + 1.0f * K : 0.25f + 0.5f * K, 0.6f);
				}
			}
		}
	}
	return true;
}

// Server: tell every crawler in the cavern something (the transformation's beats).
void ADCCEnemyCharacter_RedGolem::TellCavern(const FString& Message)
{
	for (TActorIterator<ADCCCharacterBase> It(GetWorld()); It; ++It)
	{
		if (It->IsPlayerControlled() && It->Wallet && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 9000.0f)
		{
			It->Wallet->Tell(Message);
		}
	}
}

// Server: at half health it goes under in the middle of the cavern and stays there, drinking the golems' heat.
void ADCCEnemyCharacter_RedGolem::StartTransform(float Now)
{
	bTransformBurrow = true;
	UnderSeconds = TransformUnder;
	FVector Goal = Home;
	EmergeAt = FVector(Goal.X, Goal.Y, GetActorLocation().Z);
	BurrowAt = Now;
	NextBurrowAt = Now + TransformUnder + 40.0f;
	TellCavern(TEXT("The Resinator sinks into the floor. It's coming back molten. Use the time: break the golems while it's under!"));
	UE_LOG(LogTemp, Log, TEXT("[DCC Center] the Resinator goes under to transform"));
}

// Server: it comes up molten, healed for each golem that lived, and swipes low and wide as it bursts out.
void ADCCEnemyCharacter_RedGolem::FinishTransform(float Now)
{
	bTransformBurrow = false;
	UnderSeconds = BurrowUnder;
	bMolten = true;
	OnRep_Molten();
	DisplayName = NSLOCTEXT("DCC", "ResinatorMolten", "The Molten Resinator");
	int32 Standing = 0;
	for (TActorIterator<ADCCEnemyCharacter_RedGolem> It(GetWorld()); It; ++It)
	{
		Standing += (*It != this && It->IsAlive()) ? 1 : 0;
	}
	// No healing (2026-12-04, Zoe: "the resonator shouldn't heal back up. He's already so tanky compared to what we can
	// do"). It used to heal 7% for each golem still standing.
	StrikeKind = 1;
	StrikeArm = FMath::RandBool() ? 1 : 0;
	StrikeAt = Now + 0.15f;
	bStrikeDealt = false;
	LastEmergeRoared = EmergedAt;
	float Wind, Swing, Recover;
	StrikeTimes(1, Wind, Swing, Recover);
	PendingRoarAt = Now + 0.15f + Wind + Swing + Recover;
	NextThrowAt = Now + 8.0f;
	TellCavern(TEXT("It's back, and it's MOLTEN. Jump the swipe! Dodge the rocks!"));
	UE_LOG(LogTemp, Log, TEXT("[DCC Center] the Resinator comes up molten (%d golems fed it)"), Standing);
}

// Server: a lava rock, lobbed slowly at where its prey stands now (so it can be dodged).
void ADCCEnemyCharacter_RedGolem::ThrowLavaRock(ADCCCharacterBase* At)
{
	UWorld* World = GetWorld();
	if (!World || !At)
	{
		return;
	}
	const float S = StrikeArm == 0 ? -1.0f : 1.0f; // the left arm is on its left (-right)
	const FVector From = GetActorLocation() + GetActorForwardVector() * 300.0f + GetActorRightVector() * S * 220.0f + FVector(0, 0, BeastHeight * 0.35f);
	FVector To = At->GetActorLocation() - FVector(0, 0, 60.0f);
	FHitResult Floor;
	FCollisionQueryParams FloorQuery(SCENE_QUERY_STAT(LavaFloor), false, this);
	if (World->LineTraceSingleByObjectType(Floor, To + FVector(0, 0, 200), To - FVector(0, 0, 1500), FCollisionObjectQueryParams(ECC_WorldStatic), FloorQuery))
	{
		To = Floor.ImpactPoint + FVector(0, 0, 40);
	}
	const float Flight = FMath::Clamp(FVector::Dist(From, To) / 1100.0f, 1.3f, 3.2f);
	const FVector Gravity(0, 0, ADCCLavaRock::Gravity);
	const FVector Velocity = (To - From - 0.5f * Gravity * Flight * Flight) / Flight;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.Owner = this;
	if (ADCCLavaRock* Rock2 = World->SpawnActorDeferred<ADCCLavaRock>(ADCCLavaRock::StaticClass(), FTransform(From), this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		Rock2->Start = From;
		Rock2->Velocity = Velocity;
		Rock2->LaunchedAt = SharedNow();
		Rock2->LandAt = To - FVector(0, 0, 40);
		Rock2->FinishSpawning(FTransform(From));
	}
}

// Server: hunt the nearest crawler or rival, turning slowly to face it; stalk it when it is out of reach; roar when it first sees
// one, after a burrow, and at two thirds and one third health; swing a slow sweep at whatever stands in front and in reach;
// molten, also lob lava rocks at whoever keeps their distance.
void ADCCEnemyCharacter_RedGolem::ServerTickBeast(float DeltaSeconds, float Now, bool bQuiet)
{
	UWorld* World = GetWorld();
	if (!World || !Stats)
	{
		return;
	}
	if (!bBeastYawSet)
	{
		bBeastYawSet = true;
		BeastYaw = GetActorRotation().Yaw;
	}
	// The prey: the nearest living thing that is not rock.
	ADCCCharacterBase* Best = nullptr;
	float BestD = 3800.0f;
	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		ADCCCharacterBase* Who = *It;
		if (Who == this || !Who->IsAlive() || Cast<ADCCEnemyCharacter_RedGolem>(Who) || Cast<ADCCAmethystGeode>(Who)
			|| FMath::Abs(Who->GetActorLocation().Z - GetActorLocation().Z) > 900.0f)
		{
			continue;
		}
		const float D = FVector::Dist2D(Who->GetActorLocation(), GetActorLocation());
		if (D < BestD)
		{
			BestD = D;
			Best = Who;
		}
	}
	Prey = Best;
	SetActorRotation(FRotator(0.0f, BeastYaw, 0.0f));
	auto DoRoar = [&]()
	{
		RoarAt = Now;
		NextStrikeAt = FMath::Max(NextStrikeAt, double(Now + RoarSeconds + 0.6f));
		UE_LOG(LogTemp, Log, TEXT("[DCC Center] the Resinator roars"));
	};
	if (PendingRoarAt > 0.0f && Now >= PendingRoarAt)
	{
		PendingRoarAt = -1.0f;
		DoRoar();
	}

	float Wind, Swing, Recover;
	StrikeTimes(StrikeKind, Wind, Swing, Recover);
	const float Total = Wind + Swing + Recover;
	const float SinceStrike = Now - StrikeAt;
	const bool bStriking = SinceStrike >= 0.0f && SinceStrike < Total;

	// The strike lands halfway through its swing (or the rock leaves the hand).
	if (bStriking && !bStrikeDealt && SinceStrike >= Wind + Swing * (StrikeKind == 2 ? 0.4f : 0.5f))
	{
		bStrikeDealt = true;
		if (StrikeKind == 2)
		{
			ThrowLavaRock(Best);
		}
		else
		{
			const FVector Fwd = GetActorForwardVector();
			const FVector Across = GetActorRightVector() * (StrikeArm == 0 ? 1.0f : -1.0f); // the left arm sweeps toward its right
			const bool bLow = StrikeKind == 1;
			for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
			{
				ADCCCharacterBase* Who = *It;
				if (Who == this || !Who->IsAlive() || !Who->Stats || Cast<ADCCEnemyCharacter_RedGolem>(Who) || Cast<ADCCAmethystGeode>(Who))
				{
					continue;
				}
				const FVector D = Who->GetActorLocation() - GetActorLocation();
				const float Reach = bLow ? LowSwipeReach : StrikeReach;
				if (D.Size2D() < Reach + 120.0f && FMath::Abs(D.Z) < 600.0f && FVector::DotProduct(D.GetSafeNormal2D(), Fwd) > (bLow ? -0.55f : -0.15f))
				{
					// The low swipe skims the floor: whoever is in the air when it passes is not there.
					if (bLow && Who->GetCharacterMovement() && Who->GetCharacterMovement()->IsFalling())
					{
						continue;
					}
					Who->Stats->ApplyDamage(bLow ? 22 : 26, EDCCDamageType::Bludgeoning);
					Who->LaunchCharacter(Across * 1000.0f + Fwd * 450.0f + FVector(0, 0, 480.0f), true, true);
				}
			}
		}
	}
	if (!Best)
	{
		return;
	}
	const float Health = Stats->MaxHitPoints > 0 ? float(Stats->CurrentHitPoints) / Stats->MaxHitPoints : 1.0f;
	if (RoarStage == 0) { RoarStage = 1; DoRoar(); }
	else if (RoarStage == 1 && Health < 0.75f) { RoarStage = 2; DoRoar(); }
	else if (RoarStage == 2 && bMolten && Health < 0.25f) { RoarStage = 3; DoRoar(); }
	else if (EmergedAt > LastEmergeRoared && Now - EmergedAt > 0.7f) { LastEmergeRoared = EmergedAt; DoRoar(); }

	const bool bRoaring = Now - RoarAt < RoarSeconds && Now >= RoarAt;
	const FVector To = Best->GetActorLocation() - GetActorLocation();
	const float WantYaw = To.Rotation().Yaw;

	// Facing: only by stepping. A step turns it PivotStep degrees as a foot lifts and stomps; then it settles before the next.
	// Never while it roars or swings; and a small angle is not worth a step at all.
	const float SincePivot = Now - PivotAt;
	const bool bPivoting = SincePivot >= 0.0f && SincePivot < PivotSeconds();
	if (bPivoting)
	{
		const float K = FMath::Clamp(SincePivot / PivotSeconds(), 0.0f, 1.0f);
		BeastYaw = PivotFrom + (PivotTo - PivotFrom) * (K * K * (3.0f - 2.0f * K));
	}
	else if (SincePivot >= 0.0f && SincePivot < PivotSeconds() + 0.2f)
	{
		BeastYaw = PivotTo;
	}
	SetActorRotation(FRotator(0.0f, BeastYaw, 0.0f));
	if (bRoaring || bStriking || SinceStrike < 0.0f || bPivoting)
	{
		return;
	}
	const float Delta = FMath::FindDeltaAngleDegrees(BeastYaw, WantYaw);
	const float Facing = FMath::Abs(Delta);
	if (Facing > 26.0f && SincePivot > PivotSeconds() + (bMolten ? 0.25f : 0.55f))
	{
		PivotFrom = BeastYaw;
		PivotTo = BeastYaw + FMath::Clamp(Delta, -PivotStep, PivotStep);
		PivotAt = Now;
		return;
	}
	// Molten: a lava rock at whoever keeps their distance.
	if (bMolten && Now >= NextThrowAt && BestD > 700.0f && Facing < 40.0f)
	{
		StrikeKind = 2;
		StrikeAt = Now;
		StrikeArm = StrikeArm == 0 ? 1 : 0;
		bStrikeDealt = false;
		NextThrowAt = Now + FMath::FRandRange(5.5f, 8.5f);
		return;
	}
	// A sweep when its prey is in reach and in front.
	if (BestD < StrikeReach && Now >= NextStrikeAt && Facing < 35.0f)
	{
		StrikeKind = 0;
		StrikeTimes(0, Wind, Swing, Recover);
		StrikeAt = Now;
		StrikeArm = StrikeArm == 0 ? 1 : 0;
		bStrikeDealt = false;
		NextStrikeAt = Now + Wind + Swing + Recover + FMath::FRandRange(bMolten ? 0.8f : 1.2f, bMolten ? 2.2f : 3.0f);
		return;
	}
	// The stalk, when it is not humming: toward its prey until it is close enough to swing.
	if (bQuiet && BestD > StrikeReach * 0.7f && Facing < 30.0f)
	{
		const FVector Dir = To.GetSafeNormal2D();
		SetActorLocation(GetActorLocation() + Dir * (bMolten ? 190.0f : 150.0f) * DeltaSeconds, true);
	}
}

void ADCCEnemyCharacter_RedGolem::DevAct(int32 What)
{
	const float Now = SharedNow();
	switch (What)
	{
	case 0: RoarAt = Now; break;
	case 3: StartTransform(Now); break;
	case 4: StrikeKind = 2; StrikeAt = Now; bStrikeDealt = false; break;
	case 5: StrikeKind = 1; StrikeAt = Now; bStrikeDealt = false; break;
	default: StrikeKind = 0; StrikeAt = Now; StrikeArm = What == 1 ? 0 : 1; bStrikeDealt = false; break;
	}
}

// ---- a lava rock -----------------------------------------------------------------------------------------------------------

ADCCLavaRock::ADCCLavaRock()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicatingMovement(false); // every machine flies it from the same launch
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void ADCCLavaRock::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCLavaRock, Start);
	DOREPLIFETIME(ADCCLavaRock, Velocity);
	DOREPLIFETIME(ADCCLavaRock, LaunchedAt);
	DOREPLIFETIME(ADCCLavaRock, LandedAt);
	DOREPLIFETIME(ADCCLavaRock, LandAt);
}

float ADCCLavaRock::SharedNow() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? float(State->GetServerWorldTimeSeconds()) : (World ? World->GetTimeSeconds() : 0.0f);
}

void ADCCLavaRock::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	{
		// The wrench as the rock leaves its hand (recorded stone grinding, pitched down for its size).
		const FVector From = GetActorLocation();
		DCCSynth::PlayCave(GetWorld(), TEXT("Cave_BoulderMove"), 0, &From, 1.5f, FMath::FRandRange(0.55f, 0.7f), DCCSynth::Falloff(1500.0f, 7000.0f));
	}
	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* Lava = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Legendary_Forge/Materials/MI_lava.MI_lava"));
	if (Ball)
	{
		Body = NewObject<UStaticMeshComponent>(this);
		Body->SetStaticMesh(Ball);
		Body->SetupAttachment(GetRootComponent());
		Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Body->SetRelativeScale3D(FVector(1.5f, 1.3f, 1.4f));
		if (Lava)
		{
			Body->SetMaterial(0, Lava);
		}
		Body->RegisterComponent();
	}
	UPointLightComponent* Glow = NewObject<UPointLightComponent>(this);
	Glow->SetupAttachment(GetRootComponent());
	Glow->SetLightColor(FLinearColor(1.0f, 0.4f, 0.08f));
	Glow->SetIntensity(30000.0f);
	Glow->SetAttenuationRadius(1100.0f);
	Glow->SetCastShadows(false);
	Glow->RegisterComponent();
	if (UNiagaraSystem* Fire = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Legendary_Forge/Fx/Fire/NS_fire.NS_fire")))
	{
		UNiagaraFunctionLibrary::SpawnSystemAttached(Fire, GetRootComponent(), NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.2f),
			EAttachLocation::KeepRelativeOffset, true, ENCPoolMethod::None);
	}
	// Where it will land: a glowing ring on the floor, so it can be dodged.
	if (UStaticMesh* Disc = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")))
	{
		Marker = NewObject<UStaticMeshComponent>(this);
		Marker->SetStaticMesh(Disc);
		Marker->SetUsingAbsoluteLocation(true);
		Marker->SetUsingAbsoluteRotation(true);
		Marker->SetUsingAbsoluteScale(true);
		Marker->SetupAttachment(GetRootComponent());
		Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Marker->SetCastShadow(false);
		Marker->RegisterComponent();
		Marker->SetWorldLocationAndRotation(FVector(LandAt) + FVector(0, 0, 4), FRotator::ZeroRotator);
		Marker->SetWorldScale3D(FVector(BlastRadius / 50.0f, BlastRadius / 50.0f, 0.02f));
		if (UMaterialInterface* GlowMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Megastructure_Scifi_World/Materials/Master/M_emissive.M_emissive")))
		{
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(GlowMat, Marker);
			Mid->SetVectorParameterValue(TEXT("Emissive Color"), FLinearColor(1.0f, 0.25f, 0.03f) * 3.0f);
			Marker->SetMaterial(0, Mid);
		}
	}
}

void ADCCLavaRock::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const float Now = SharedNow();
	if (LandedAt > 0.0f)
	{
		if (!bSeenLand && GetNetMode() != NM_DedicatedServer)
		{
			bSeenLand = true;
			if (Body) { Body->SetVisibility(false); }
			if (Marker) { Marker->SetVisibility(false); }
			if (UNiagaraSystem* Boom = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/NiagaraExamples/FX_Explosions/NS_Dirt_Explosion_Medium.NS_Dirt_Explosion_Medium")))
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Boom, GetActorLocation(), FRotator::ZeroRotator, FVector(2.4f));
			}
			if (UNiagaraSystem* Fire = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Legendary_Forge/Fx/Fire/NS_fire.NS_fire")))
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Fire, GetActorLocation(), FRotator::ZeroRotator, FVector(2.0f));
			}
			const FVector Where = GetActorLocation();
			DCCSynth::PlayPcm(World, DCCBeastSound::Sweep(), 22050, &Where, 1.2f, 0.7f, DCCSynth::Falloff(1200.0f, 6000.0f));
			DCCSynth::PlayCave(World, TEXT("Cave_BoulderDrop"), 0, &Where, 1.6f, FMath::FRandRange(0.8f, 0.95f), DCCSynth::Falloff(1200.0f, 6000.0f));
			DCCSynth::PlayCave(World, TEXT("Cave_RockHit_02"), 0, &Where, 1.2f, FMath::FRandRange(0.7f, 0.85f), DCCSynth::Falloff(1200.0f, 6000.0f));
			if (const APlayerController* PC = World->GetFirstPlayerController())
			{
				if (ADCCCharacterBase* Me = Cast<ADCCCharacterBase>(PC->GetPawn()))
				{
					if (FVector::Dist(Me->GetActorLocation(), Where) < 1800.0f)
					{
						Me->ShakeView(1.2f, 0.4f);
					}
				}
			}
		}
		if (HasAuthority() && Now - LandedAt > 1.5f)
		{
			Destroy();
		}
		return;
	}
	const float T = Now - LaunchedAt;
	const FVector Was = GetActorLocation();
	const FVector At = FVector(Start) + FVector(Velocity) * T + 0.5f * FVector(0, 0, Gravity) * T * T;
	SetActorLocation(At);
	if (Body)
	{
		Body->AddLocalRotation(FRotator(240.0f * DeltaSeconds, 160.0f * DeltaSeconds, 0.0f));
	}
	if (!HasAuthority())
	{
		return;
	}
	// Server: it lands on the first rock or crawler in its path (or gives up after a while).
	FHitResult Hit;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(LavaRock), false, this);
	if (AActor* From = GetOwner()) { Query.AddIgnoredActor(From); }
	const bool bHit = T > 0.15f && World->SweepSingleByChannel(Hit, Was, At, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(70.0f), Query);
	if (bHit || T > 8.0f)
	{
		const FVector Where = bHit ? FVector(Hit.ImpactPoint) : At;
		SetActorLocation(Where);
		LandedAt = Now;
		for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
		{
			ADCCCharacterBase* Who = *It;
			if (!Who->IsAlive() || !Who->Stats || Cast<ADCCEnemyCharacter_RedGolem>(Who) || Cast<ADCCAmethystGeode>(Who))
			{
				continue;
			}
			const FVector D = Who->GetActorLocation() - Where;
			if (D.Size() < BlastRadius + 60.0f)
			{
				Who->Stats->ApplyDamage(18, EDCCDamageType::Fire);
				Who->LaunchCharacter(D.GetSafeNormal2D() * 650.0f + FVector(0, 0, 420.0f), true, true);
			}
		}
	}
}

bool ADCCEnemyCharacter_RedGolem::IsWindingUp() const
{
	const UWorld* W = GetWorld();
	return W && W->GetTimeSeconds() - StrikeAt < StrikeWindup + StrikeSweep;
}

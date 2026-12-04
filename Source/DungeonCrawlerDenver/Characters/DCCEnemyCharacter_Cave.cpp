#include "Characters/DCCEnemyCharacter_Cave.h"

#include "Characters/DCCCreatureLook.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Stats/DCCStatsComponent.h"
#include "Arcade/DCCWalletComponent.h"
#include "AIController.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"
#include "HAL/IConsoleManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	/** Where Tools/import_glb_pbr.py put each creature: /Game/DCC/Characters/Cave/<Folder>/<Folder>/SkeletalMeshes/<Mesh>, clips <Prefix><Clip>. */
	struct FCaveBody
	{
		const TCHAR* Folder;
		const TCHAR* Mesh;
		const TCHAR* Prefix;
		const TCHAR* Idle;
		const TCHAR* Walk;
		const TCHAR* Run;
		const TCHAR* Attack;
		const TCHAR* Hit;
	};

	FString ClipPath(const FCaveBody& B, const TCHAR* Clip)
	{
		const FString Name = FString::Printf(TEXT("%s%s"), B.Prefix, Clip);
		return FString::Printf(TEXT("/Game/DCC/Characters/Cave/%s/%s/SkeletalMeshes/%s.%s"), B.Folder, B.Folder, *Name, *Name);
	}

	UAnimSequence* Clip(const FCaveBody& B, const TCHAR* Name)
	{
		if (!Name)
		{
			return nullptr;
		}
		// FObjectFinder loads now (the Optional one keeps a pointer to this temporary string and reads it later).
		const FString Path = ClipPath(B, Name);
		ConstructorHelpers::FObjectFinder<UAnimSequence> Found(*Path);
		return Found.Object;
	}

	/**
	 * Put a body on: mesh, clips, size. Scale is the mesh's scale; the capsule is sized from Radius/HalfHeight, and the body
	 * sits on the capsule's feet (Yaw turns a glTF body, which faces +Y, to face the capsule's +X).
	 */
	void Wear(ADCCCharacterBase* Who, const FCaveBody& B, float Scale, float Radius, float HalfHeight, float Lift = 0.0f)
	{
		const FString MeshPath = FString::Printf(TEXT("/Game/DCC/Characters/Cave/%s/%s/SkeletalMeshes/%s.%s"), B.Folder, B.Folder, B.Mesh, B.Mesh);
		ConstructorHelpers::FObjectFinder<USkeletalMesh> Mesh(*MeshPath);
		if (UCapsuleComponent* Capsule = Who->GetCapsuleComponent())
		{
			Capsule->InitCapsuleSize(Radius, HalfHeight);
		}
		if (USkeletalMeshComponent* Body = Who->GetMesh())
		{
			if (Mesh.Object)
			{
				Body->SetSkeletalMesh(Mesh.Object);
			}
			// Sized in Blender (Tools/normalize_glb_creature.py), so Scale is 1 unless a body is a bigger cousin. A glTF
			// body faces +Y once imported; the yaw turns it to the capsule's +X (checked
			// with DCC.CaveTurn and DCC.LineUp, 2026-12-03).
			Body->SetRelativeScale3D(FVector(Scale));
			Body->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -HalfHeight + Lift), FRotator(0.0f, -90.0f, 0.0f));
		}
		Who->IdleAnimation = Clip(B, B.Idle);
		Who->WalkAnimation = Clip(B, B.Walk);
		Who->RunAnimation = Clip(B, B.Run ? B.Run : B.Walk);
		Who->AttackAnimation = Clip(B, B.Attack);
		if (B.Hit)
		{
			Who->HitReactionAnimation = Clip(B, B.Hit);
		}
	}

	TAutoConsoleVariable<FString> CVarCaveTurn(TEXT("DCC.CaveTurn"), TEXT(""),
		TEXT("(dev) \"pitch yaw roll\": override how the cave creatures' bodies are turned, to find the right one without a rebuild."));

	void Scores(ADCCCharacterBase* Who, int32 Str, int32 Con, int32 Dex)
	{
		if (UDCCStatsComponent* Stats = Who ? Who->Stats.Get() : nullptr)
		{
			Stats->AbilityScores.SetScore(EDCCAbility::Strength, Str);
			Stats->AbilityScores.SetScore(EDCCAbility::Constitution, Con);
			Stats->AbilityScores.SetScore(EDCCAbility::Dexterity, Dex);
			Stats->AbilityScores.SetScore(EDCCAbility::Intelligence, 1);
			Stats->AbilityScores.SetScore(EDCCAbility::Charisma, 1);
		}
	}

	void Speed(ADCCCharacterBase* Who, float Walk)
	{
		if (UCharacterMovementComponent* Move = Who ? Who->GetCharacterMovement() : nullptr)
		{
			Move->MaxWalkSpeed = Walk;
		}
	}

	const FCaveBody SpiderBody{ TEXT("Spider"), TEXT("Spider"), TEXT("Spider"), TEXT("Spider_Idle"), TEXT("Spider_Walk"), nullptr, TEXT("Spider_Attack"), nullptr };
	const FCaveBody BatBody{ TEXT("Bat"), TEXT("Bat"), TEXT("Bat"), TEXT("Bat_Flying"), TEXT("Bat_Flying"), nullptr, TEXT("Bat_Attack"), TEXT("Bat_Hit") };
	const FCaveBody RatBody{ TEXT("Rat"), TEXT("Rat"), TEXT("Rat"), TEXT("Rat_Idle"), TEXT("Rat_Walk"), TEXT("Rat_Run"), TEXT("Rat_Attack"), nullptr };
	const FCaveBody ImpBody{ TEXT("Goleling"), TEXT("Goleling"), TEXT("Goleling"), TEXT("Flying_Idle"), TEXT("Fast_Flying"), nullptr, TEXT("Headbutt"), TEXT("HitReact") };
	const FCaveBody MinerBody{ TEXT("Miner"), TEXT("Miner"), TEXT("Miner"), TEXT("Idle"), TEXT("Walk"), TEXT("Run"), TEXT("Sword"), TEXT("HitReact") };
	const FCaveBody CrabBody{ TEXT("CrabEnemy"), TEXT("CrabEnemy"), TEXT("CrabEnemy"), TEXT("Idle"), TEXT("Walk"), nullptr, TEXT("Bite_Front"), TEXT("HitRecieve") };
	// Batch two (2026-12-03, Zoe: "ghosts, zombies, whatever might fit in a haunted mine in the desert").
	const FCaveBody ZombieBody{ TEXT("Zombie"), TEXT("Zombie"), TEXT("Zombie"), TEXT("Idle"), TEXT("Walk"), TEXT("Run"), TEXT("Run_Attack"), TEXT("HitReact") };
	const FCaveBody ChubbyBody{ TEXT("ZombieB"), TEXT("ZombieB"), TEXT("ZombieB"), TEXT("Idle"), TEXT("Walk"), nullptr, TEXT("Punch"), TEXT("HitReact") };
	const FCaveBody HalfBody{ TEXT("ZombieHalf"), TEXT("ZombieHalf"), TEXT("ZombieHalf"), TEXT("Idle"), TEXT("Crawl"), nullptr, TEXT("HitReact"), nullptr };
	const FCaveBody GhostBody{ TEXT("Ghost"), TEXT("Ghost"), TEXT("Ghost"), TEXT("Flying_Idle"), TEXT("Fast_Flying"), nullptr, TEXT("Punch"), TEXT("HitReact") };
	const FCaveBody SkullBody{ TEXT("GhostSkull"), TEXT("GhostSkull"), TEXT("GhostSkull"), TEXT("Flying_Idle"), TEXT("Fast_Flying"), nullptr, TEXT("Headbutt"), TEXT("HitReact") };
	const FCaveBody SnakeBody{ TEXT("Snake"), TEXT("Snake"), TEXT("Snake"), TEXT("Snake_Idle"), TEXT("Snake_Walk"), nullptr, TEXT("Snake_Attack"), nullptr };
	const FCaveBody CactoroBody{ TEXT("Cactoro"), TEXT("Cactoro"), TEXT("Cactoro"), TEXT("Idle"), TEXT("Walk"), TEXT("Run"), TEXT("Weapon"), TEXT("HitReact") };
}

void ADCCEnemyCharacter_CaveCreature::BeginPlay()
{
	Super::BeginPlay();
	const FString Turn = CVarCaveTurn.GetValueOnGameThread();
	TArray<FString> Parts;
	if (Turn.ParseIntoArrayWS(Parts) == 3 && GetMesh())
	{
		GetMesh()->SetRelativeRotation(FRotator(FCString::Atof(*Parts[0]), FCString::Atof(*Parts[1]), FCString::Atof(*Parts[2])));
	}
	if (LookEdge.A > 0.0f)
	{
		DCCCreatureLook::Tint(this, LookColour, LookEdge, 1.0f);
	}
	if (GhostColour.A > 0.0f)
	{
		DCCCreatureLook::Hologram(this, GhostColour, 2.0f);
	}
	if (GlowColour.A > 0.0f)
	{
		DCCCreatureLook::Aura(this, GlowColour, 500.0f, 220.0f, GlowHeight);
	}
}

ADCCEnemyCharacter_CaveSpider::ADCCEnemyCharacter_CaveSpider()
{
	DisplayName = NSLOCTEXT("DCC", "CaveSpiderName", "Cave Spider");
	Wear(this, SpiderBody, 1.0f, 60.0f, 45.0f);
	Scores(this, 3, 2, 6);
	WeaponDamageDie = 4;
	AttackRange = 170.0f;
	AttackCooldownSeconds = 1.2f;
	AggroRadius = 2000.0f;
	Speed(this, 600.0f);
	GlowColour = FLinearColor(0.5f, 1.0f, 0.3f, 1.0f); // a sickly green glint, so it reads in the dark
	GlowHeight = 40.0f;
}

ADCCEnemyCharacter_BroodMother::ADCCEnemyCharacter_BroodMother()
{
	DisplayName = NSLOCTEXT("DCC", "BroodMotherName", "Brood Mother");
	Wear(this, SpiderBody, 2.6f, 140.0f, 100.0f);
	Scores(this, 7, 8, 3);
	WeaponDamageDie = 10;
	AttackRange = 300.0f;
	AttackCooldownSeconds = 2.2f;
	AggroRadius = 1800.0f;
	Speed(this, 330.0f);
	LookColour = FLinearColor(0.12f, 0.05f, 0.1f);
	LookEdge = FLinearColor(0.9f, 0.2f, 0.5f, 1.0f);
	GlowColour = FLinearColor(0.9f, 0.2f, 0.5f, 1.0f);
	GlowHeight = 120.0f;
}

ADCCEnemyCharacter_ShaftBat::ADCCEnemyCharacter_ShaftBat()
{
	DisplayName = NSLOCTEXT("DCC", "ShaftBatName", "Shaft Bat");
	// It flies: the body rides a metre up its capsule, so it bites at head height.
	Wear(this, BatBody, 1.0f, 45.0f, 90.0f, 140.0f);
	Scores(this, 2, 1, 7);
	WeaponDamageDie = 3;
	AttackRange = 170.0f;
	AttackCooldownSeconds = 1.0f;
	AggroRadius = 2400.0f;
	Speed(this, 680.0f);
}

ADCCEnemyCharacter_TunnelRat::ADCCEnemyCharacter_TunnelRat()
{
	DisplayName = NSLOCTEXT("DCC", "TunnelRatName", "Tunnel Rat");
	Wear(this, RatBody, 1.0f, 50.0f, 40.0f);
	Scores(this, 2, 3, 6);
	WeaponDamageDie = 4;
	AttackRange = 160.0f;
	AttackCooldownSeconds = 1.1f;
	AggroRadius = 2000.0f;
	Speed(this, 620.0f);
}

ADCCEnemyCharacter_RubbleImp::ADCCEnemyCharacter_RubbleImp()
{
	DisplayName = NSLOCTEXT("DCC", "RubbleImpName", "Rubble Imp");
	Wear(this, ImpBody, 1.0f, 55.0f, 80.0f, 40.0f);
	Scores(this, 5, 5, 3);
	WeaponDamageDie = 6;
	AttackRange = 190.0f;
	AttackCooldownSeconds = 1.6f;
	AggroRadius = 1800.0f;
	Speed(this, 380.0f);
	GlowColour = FLinearColor(1.0f, 0.45f, 0.1f, 1.0f); // warm, like the ore in it
	GlowHeight = 90.0f;
}

ADCCEnemyCharacter_DeadMiner::ADCCEnemyCharacter_DeadMiner()
{
	DisplayName = NSLOCTEXT("DCC", "DeadMinerName", "Dead Miner");
	Wear(this, MinerBody, 1.0f, 40.0f, 90.0f);
	Scores(this, 5, 4, 4);
	WeaponDamageDie = 6;
	AttackRange = 190.0f;
	AttackCooldownSeconds = 1.5f;
	AggroRadius = 1800.0f;
	Speed(this, 360.0f);
	GlowColour = FLinearColor(0.4f, 0.8f, 1.0f, 1.0f); // a cold lamp-glow off old bones
	GlowHeight = 150.0f;
}

ADCCEnemyCharacter_SlagCrab::ADCCEnemyCharacter_SlagCrab()
{
	DisplayName = NSLOCTEXT("DCC", "SlagCrabName", "Slag Crab");
	Wear(this, CrabBody, 1.0f, 70.0f, 50.0f);
	Scores(this, 5, 6, 3);
	WeaponDamageDie = 6;
	AttackRange = 190.0f;
	AttackCooldownSeconds = 1.6f;
	AggroRadius = 1600.0f;
	Speed(this, 340.0f);
	LookColour = FLinearColor(0.2f, 0.12f, 0.08f);
	LookEdge = FLinearColor(1.0f, 0.4f, 0.1f, 1.0f);
}

ADCCEnemyCharacter_ClaimJumper::ADCCEnemyCharacter_ClaimJumper()
{
	DisplayName = NSLOCTEXT("DCC", "ClaimJumperName", "Claim Jumper");
	Wear(this, ZombieBody, 1.0f, 40.0f, 90.0f);
	Scores(this, 5, 5, 3);
	WeaponDamageDie = 6;
	AttackRange = 180.0f;
	AttackCooldownSeconds = 1.6f;
	AggroRadius = 1800.0f;
	Speed(this, 340.0f);
	LookColour = FLinearColor(0.35f, 0.3f, 0.2f);
	LookEdge = FLinearColor(0.6f, 0.9f, 0.3f, 1.0f);
}

ADCCEnemyCharacter_BloatedProspector::ADCCEnemyCharacter_BloatedProspector()
{
	DisplayName = NSLOCTEXT("DCC", "BloatedProspectorName", "Bloated Prospector");
	Wear(this, ChubbyBody, 1.35f, 80.0f, 120.0f);
	Scores(this, 8, 8, 2);
	WeaponDamageDie = 10;
	AttackRange = 240.0f;
	AttackCooldownSeconds = 2.2f;
	AggroRadius = 1600.0f;
	Speed(this, 260.0f);
	LookColour = FLinearColor(0.3f, 0.35f, 0.2f);
	LookEdge = FLinearColor(0.7f, 1.0f, 0.2f, 1.0f);
}

ADCCEnemyCharacter_CaveInCrawler::ADCCEnemyCharacter_CaveInCrawler()
{
	DisplayName = NSLOCTEXT("DCC", "CaveInCrawlerName", "Cave-In Crawler");
	Wear(this, HalfBody, 1.0f, 50.0f, 45.0f);
	Scores(this, 4, 4, 2);
	WeaponDamageDie = 6;
	AttackRange = 160.0f;
	AttackCooldownSeconds = 1.4f;
	AggroRadius = 1400.0f;
	Speed(this, 240.0f); // it drags itself, but it never stops
	LookColour = FLinearColor(0.3f, 0.25f, 0.2f);
	LookEdge = FLinearColor(0.8f, 0.5f, 0.2f, 1.0f);
}

ADCCEnemyCharacter_MineGhost::ADCCEnemyCharacter_MineGhost()
{
	DisplayName = NSLOCTEXT("DCC", "MineGhostName", "Mine Ghost");
	Wear(this, GhostBody, 1.0f, 45.0f, 90.0f, 50.0f);
	Scores(this, 4, 3, 6);
	WeaponDamageDie = 6;
	AttackRange = 190.0f;
	AttackCooldownSeconds = 1.5f;
	AggroRadius = 2200.0f;
	Speed(this, 420.0f);
	GhostColour = FLinearColor(0.45f, 0.85f, 1.0f, 1.0f);
	GlowColour = FLinearColor(0.45f, 0.85f, 1.0f, 1.0f);
	GlowHeight = 120.0f;
}

ADCCEnemyCharacter_LanternSkull::ADCCEnemyCharacter_LanternSkull()
{
	DisplayName = NSLOCTEXT("DCC", "LanternSkullName", "Lantern Skull");
	Wear(this, SkullBody, 1.0f, 40.0f, 90.0f, 110.0f);
	Scores(this, 3, 2, 7);
	WeaponDamageDie = 4;
	AttackRange = 170.0f;
	AttackCooldownSeconds = 1.1f;
	AggroRadius = 2400.0f;
	Speed(this, 600.0f);
	GlowColour = FLinearColor(1.0f, 0.75f, 0.3f, 1.0f); // a miner's lamp, still lit
	GlowHeight = 150.0f;
}

ADCCEnemyCharacter_Rattler::ADCCEnemyCharacter_Rattler()
{
	DisplayName = NSLOCTEXT("DCC", "RattlerName", "Rattler");
	Wear(this, SnakeBody, 1.0f, 50.0f, 35.0f);
	Scores(this, 3, 2, 7);
	WeaponDamageDie = 5;
	AttackRange = 190.0f;
	AttackCooldownSeconds = 1.2f;
	AggroRadius = 1800.0f;
	Speed(this, 560.0f);
	LookColour = FLinearColor(0.55f, 0.42f, 0.28f);
	LookEdge = FLinearColor(0.9f, 0.7f, 0.4f, 1.0f);
}

ADCCEnemyCharacter_SaguaroBandit::ADCCEnemyCharacter_SaguaroBandit()
{
	DisplayName = NSLOCTEXT("DCC", "SaguaroBanditName", "Saguaro Bandit");
	Wear(this, CactoroBody, 1.0f, 50.0f, 95.0f);
	Scores(this, 6, 6, 3);
	WeaponDamageDie = 8;
	AttackRange = 200.0f;
	AttackCooldownSeconds = 1.8f;
	AggroRadius = 1800.0f;
	Speed(this, 330.0f);
}

// ---- Zophie and the spiderkittens (2026-12-03) ---------------------------------------------------------------------------

namespace DCCKitty
{
	void Dress(ADCCCharacterBase* Who, float Size, const FLinearColor& Fur, const FLinearColor& Accent, const FLinearColor& Eyes)
	{
		USkeletalMeshComponent* Body = Who ? Who->GetMesh() : nullptr;
		if (!Body || !Body->GetSkeletalMeshAsset() || Who->GetNetMode() == NM_DedicatedServer)
		{
			return;
		}
		UMaterialInterface* Solid = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Megastructure_Scifi_World/Materials/Master/M_emissive.M_emissive"));
		const FName HeadBone = Body->GetBoneIndex(TEXT("Head")) != INDEX_NONE ? FName(TEXT("Head")) : NAME_None;
		const FName TailBone = Body->GetBoneIndex(TEXT("Abdomen")) != INDEX_NONE ? FName(TEXT("Abdomen")) : NAME_None;
		const FVector Fwd = Who->GetActorForwardVector(), Right = Who->GetActorRightVector(), Up = FVector::UpVector;
		const FVector Head = HeadBone.IsNone() ? Who->GetActorLocation() + Fwd * 40.0f * Size : Body->GetBoneLocation(HeadBone);
		const FVector Tail = TailBone.IsNone() ? Who->GetActorLocation() - Fwd * 40.0f * Size : Body->GetBoneLocation(TailBone);
		const float S = Size; // centimetres below are for a size-1 spider (a 60 cm capsule)
		auto Part = [&](const TCHAR* ShapeName, const FVector& At, const FVector& Scale, const FRotator& Rot, const FLinearColor& Colour,
			bool bGlow, FName Bone)
		{
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), ShapeName, ShapeName));
			if (!Mesh)
			{
				return;
			}
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Who);
			C->ComponentTags.Add(TEXT("Kitty"));
			C->SetStaticMesh(Mesh);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(!bGlow);
			C->SetWorldLocationAndRotation(At, Rot);
			C->SetWorldScale3D(Scale);
			C->RegisterComponent();
			C->AttachToComponent(Body, FAttachmentTransformRules::KeepWorldTransform, Bone);
			if (UMaterialInterface* Base = bGlow ? Glow : Solid)
			{
				UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, C);
				Mid->SetVectorParameterValue(TEXT("Color"), Colour);
				Mid->SetVectorParameterValue(TEXT("BaseColor"), Colour);
				Mid->SetVectorParameterValue(TEXT("Emissive Color"), Colour * 30.0f);
				C->SetMaterial(0, Mid);
			}
		};
		// Fur: the spider's own two materials repainted, lavender and a deeper plum (the overlay tint can only darken).
		if (Solid)
		{
			for (int32 Slot = 0; Slot < Body->GetNumMaterials(); ++Slot)
			{
				UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Solid, Body);
				const FLinearColor C = Slot == 0 ? Fur : Fur * 0.55f;
				Mid->SetVectorParameterValue(TEXT("Color"), C);
				Mid->SetVectorParameterValue(TEXT("BaseColor"), C);
				Body->SetMaterial(Slot, Mid);
			}
		}
		const FRotator Face = Who->GetActorRotation();
		// The head: a round, slightly wide face sitting forward and up from the spider's own head.
		const FVector H = Head + Fwd * 14.0f * S + Up * 16.0f * S;
		Part(TEXT("Sphere"), H, FVector(0.46f, 0.52f, 0.44f) * S, Face, Fur, false, HeadBone);
		// Cheeks and muzzle.
		Part(TEXT("Sphere"), H + Fwd * 18.0f * S - Up * 7.0f * S, FVector(0.2f, 0.28f, 0.16f) * S, Face, Fur * 1.25f, false, HeadBone);
		// Ears: a cone each, with a pink cone inside.
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			const FVector Ear = H + Right * Side * 14.0f * S + Up * 20.0f * S;
			const FRotator Tilt = Face + FRotator(0.0f, 0.0f, Side * 18.0f);
			Part(TEXT("Cone"), Ear, FVector(0.16f, 0.14f, 0.2f) * S, Tilt, Fur, false, HeadBone);
			Part(TEXT("Cone"), Ear + Fwd * 3.0f * S - Up * 1.0f * S, FVector(0.09f, 0.06f, 0.14f) * S, Tilt, Accent, false, HeadBone);
			// Big glowing eyes.
			Part(TEXT("Sphere"), H + Fwd * 20.0f * S + Right * Side * 9.0f * S + Up * 4.0f * S, FVector(0.09f, 0.08f, 0.11f) * S, Face, Eyes, true, HeadBone);
			// Whiskers: three a side, fanned.
			for (int32 k = -1; k <= 1; ++k)
			{
				const FVector Root = H + Fwd * 24.0f * S + Right * Side * 8.0f * S - Up * 5.0f * S;
				const FRotator Fan = Face + FRotator(k * 8.0f, Side * 90.0f + Side * k * -12.0f, 0.0f);
				Part(TEXT("Cube"), Root + Fan.Vector() * 11.0f * S, FVector(0.22f, 0.006f, 0.006f) * S, Fan, FLinearColor(0.95f, 0.95f, 0.95f), false, HeadBone);
			}
		}
		// A pink nose.
		Part(TEXT("Sphere"), H + Fwd * 26.0f * S - Up * 2.0f * S, FVector(0.05f, 0.06f, 0.04f) * S, Face, Accent, false, HeadBone);
		// The tail: a curl of cylinders rising off the abdomen.
		FVector P = Tail - Fwd * 22.0f * S + Up * 10.0f * S;
		float Pitch = 30.0f;
		for (int32 k = 0; k < 6; ++k)
		{
			const FRotator Seg = Face + FRotator(Pitch, 180.0f, 0.0f);
			const FVector Dir = FRotationMatrix(Seg).GetUnitAxis(EAxis::X);
			const float Len = 13.0f * S;
			// Cylinders stand on Z: turn the segment so its long axis follows Dir.
			Part(TEXT("Cylinder"), P + Dir * Len * 0.5f, FVector(0.08f, 0.08f, Len / 100.0f) * (1.0f - k * 0.06f) * FVector(S, S, 1.0f),
				FRotationMatrix::MakeFromZ(Dir).Rotator(), k == 5 ? Accent : Fur, false, TailBone);
			P += Dir * Len;
			Pitch += 16.0f;
		}
	}
}

ADCCEnemyCharacter_Zophie::ADCCEnemyCharacter_Zophie()
{
	DisplayName = NSLOCTEXT("DCC", "ZophieName", "Zophie");
	Wear(this, SpiderBody, 4.0f, 200.0f, 150.0f);
	Scores(this, 8, 9, 5);
	if (Stats)
	{
		Stats->Level = 12;
	}
	WeaponDamageDie = 12;
	AttackRange = 420.0f;
	AttackCooldownSeconds = 2.0f;
	AggroRadius = 4000.0f;
	Speed(this, 380.0f);
	LookEdge = FLinearColor(0, 0, 0, 0); // no darkening overlay: DCCKitty::Dress paints the fur
	GlowColour = FLinearColor(1.0f, 0.5f, 0.9f, 1.0f);
	GlowHeight = 220.0f;
}

void ADCCEnemyCharacter_Zophie::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority() && Stats)
	{
		Stats->RefreshDerivedStats(false);
		Stats->MaxHitPoints = FMath::Max(1, FightHitPoints);
		Stats->CurrentHitPoints = Stats->MaxHitPoints;
	}
	DCCKitty::Dress(this, 4.0f, FLinearColor(0.55f, 0.45f, 0.72f), FLinearColor(1.0f, 0.45f, 0.7f), FLinearColor(0.4f, 1.0f, 0.5f));
	Den = GetActorLocation();
	if (HasAuthority() && Stats)
	{
		Stats->SetInvulnerable(true); // fish are the only thing that moves her bar, and the lair does that
	}
	NextPounceAt = GetWorld() ? GetWorld()->GetTimeSeconds() + 8.0 : 0.0;
}

void ADCCEnemyCharacter_Zophie::Pounce(ADCCCharacterBase* Who)
{
	UWorld* World = GetWorld();
	if (!World || !Who || !Who->Stats)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	NextPounceAt = Now + FMath::FRandRange(11.0f, 17.0f);
	const FVector ToWho = (Who->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	SetActorRotation(FRotator(0.0f, ToWho.Rotation().Yaw, 0.0f));
	Multicast_PlayAttack(Who, true);
	// One time in three, a scratch and nothing more.
	if (FMath::RandRange(0, 2) == 0)
	{
		Who->Stats->ApplyDamage(FMath::RandRange(2, 6), EDCCDamageType::Physical);
		if (Who->Wallet)
		{
			Who->Wallet->Tell(TEXT("Zophie scratches you. She means it in the nicest way."));
		}
		UE_LOG(LogTemp, Log, TEXT("[DCC Zophie] scratched %s"), *Who->GetName());
		return;
	}
	// A bite, and she keeps hold.
	Who->Stats->ApplyDamage(FMath::RandRange(4, 10), EDCCDamageType::Piercing);
	if (!Who->IsAlive())
	{
		return;
	}
	Carried = Who;
	CarryEndsAt = Now + CarrySeconds;
	RunTo = Den + FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f).Vector() * 800.0f;
	MoveIgnoreActorAdd(Who);
	Who->MoveIgnoreActorAdd(this);
	if (UCharacterMovementComponent* Move = Who->GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->DisableMovement();
	}
	if (Who->Wallet)
	{
		Who->Wallet->Tell(TEXT("Zophie bites you and does not let go. You are hers now. Briefly."));
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Zophie] bit %s and carried them off"), *Who->GetName());
}

void ADCCEnemyCharacter_Zophie::TickCarry(float DeltaSeconds)
{
	ADCCCharacterBase* Prey = Carried.Get();
	UWorld* World = GetWorld();
	if (!Prey || !World || !Prey->IsAlive() || World->GetTimeSeconds() >= CarryEndsAt)
	{
		Toss();
		return;
	}
	// Scamper off with them, a new spot when she gets there.
	if (FVector::Dist2D(GetActorLocation(), RunTo) < 200.0f)
	{
		RunTo = Den + (Den - GetActorLocation()).GetSafeNormal2D().RotateAngleAxis(40.0f, FVector::UpVector) * 800.0f;
	}
	const FVector Dir = (RunTo - GetActorLocation()).GetSafeNormal2D();
	if (!Dir.IsNearlyZero())
	{
		AddMovementInput(Dir, 1.0f);
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.0f, Dir.Rotation().Yaw, 0.0f), DeltaSeconds, 7.0f));
	}
	// Held in her jaws: in front of her face, feet off the ground, facing her.
	const FVector Fwd = GetActorForwardVector();
	const float Reach = GetCapsuleComponent()->GetScaledCapsuleRadius() + Prey->GetCapsuleComponent()->GetScaledCapsuleRadius() + 10.0f;
	const FVector Mouth = GetActorLocation() + Fwd * Reach
		+ FVector(0.0f, 0.0f, -GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + Prey->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 70.0f);
	Prey->SetActorLocationAndRotation(Mouth, FRotator(0.0f, (-Fwd).Rotation().Yaw, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
}

void ADCCEnemyCharacter_Zophie::Toss()
{
	ADCCCharacterBase* Prey = Carried.Get();
	Carried.Reset();
	if (!Prey)
	{
		return;
	}
	MoveIgnoreActorRemove(Prey);
	Prey->MoveIgnoreActorRemove(this);
	if (UCharacterMovementComponent* Move = Prey->GetCharacterMovement())
	{
		Move->SetMovementMode(MOVE_Falling);
	}
	if (Prey->IsAlive())
	{
		// A toss of the head: away from her and up.
		Prey->LaunchCharacter(GetActorForwardVector() * 750.0f + FVector(0.0f, 0.0f, 500.0f), true, true);
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Zophie] tossed %s"), *Prey->GetName());
}

void ADCCEnemyCharacter_Zophie::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* World = GetWorld();
	if (!HasAuthority() || !World || !IsAlive())
	{
		return;
	}
	if (Carried.IsValid())
	{
		TickCarry(DeltaSeconds);
		return;
	}
	// The nearest crawler.
	ADCCCharacterBase* Near = nullptr;
	float Best = BIG_NUMBER;
	for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
	{
		if (It->IsPlayerControlled() && It->IsAlive())
		{
			const float D = FVector::Dist2D(It->GetActorLocation(), GetActorLocation());
			if (D < Best) { Best = D; Near = *It; }
		}
	}
	const double Now = World->GetTimeSeconds();
	// Ready to pounce and someone is near: she stalks them, whatever her mood, and pounces in reach.
	const bool bStalking = Near && Best < 1100.0f && Now >= NextPounceAt;
	if (bStalking && Best < PounceReach)
	{
		Pounce(Near);
		return;
	}
	FVector Goal = GetActorLocation();
	FVector Look = Near ? Near->GetActorLocation() : GetActorLocation() + GetActorForwardVector();
	if (Friendliness >= 0.7f && Near)
	{
		// Friendly: she comes to you, and stops close enough to be petted.
		Goal = Best > 520.0f ? Near->GetActorLocation() : GetActorLocation();
	}
	else if (Friendliness >= 0.35f && !bStalking)
	{
		// Curious: she stays put in her den and watches whoever has the fish.
		Goal = Den;
	}
	else if (bStalking)
	{
		Goal = Near->GetActorLocation();
	}
	else
	{
		// Shy: she paces her den, and backs off from anyone who comes too close.
		if (Now >= NextWander || FVector::Dist2D(GetActorLocation(), WanderTo) < 150.0f)
		{
			NextWander = Now + FMath::FRandRange(4.0f, 7.0f);
			WanderTo = Den + FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f).Vector() * FMath::FRandRange(200.0f, 700.0f);
		}
		Goal = WanderTo;
		if (Near && Best < 650.0f)
		{
			Goal = GetActorLocation() + (GetActorLocation() - Near->GetActorLocation()).GetSafeNormal2D() * 400.0f;
		}
		Look = Goal;
	}
	const FVector To = (Goal - GetActorLocation()) * FVector(1, 1, 0);
	if (To.Size() > 120.0f)
	{
		AddMovementInput(To.GetSafeNormal(), Friendliness >= 0.7f ? 0.8f : 0.55f);
		Look = Goal;
	}
	const FVector Face = (Look - GetActorLocation()).GetSafeNormal2D();
	if (!Face.IsNearlyZero())
	{
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.0f, Face.Rotation().Yaw, 0.0f), DeltaSeconds, 4.0f));
	}
}

ADCCEnemyCharacter_Spiderkitten::ADCCEnemyCharacter_Spiderkitten()
{
	DisplayName = NSLOCTEXT("DCC", "SpiderkittenName", "Spiderkitten");
	Wear(this, SpiderBody, 0.8f, 50.0f, 36.0f);
	Scores(this, 2, 3, 6);
	WeaponDamageDie = 4;
	AttackRange = 150.0f;
	AttackCooldownSeconds = 1.1f;
	AggroRadius = 2500.0f;
	Speed(this, 620.0f);
	LookEdge = FLinearColor(0, 0, 0, 0); // no darkening overlay: DCCKitty::Dress paints the fur
	GlowColour = FLinearColor(1.0f, 0.5f, 0.9f, 1.0f);
	GlowHeight = 40.0f;
}

void ADCCEnemyCharacter_Spiderkitten::BeginPlay()
{
	Super::BeginPlay();
	DCCKitty::Dress(this, 0.8f, FLinearColor(0.55f, 0.45f, 0.72f), FLinearColor(1.0f, 0.45f, 0.7f), FLinearColor(0.4f, 1.0f, 0.5f));
}

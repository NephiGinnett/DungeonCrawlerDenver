#include "Characters/DCCAllyCharacters.h"

#include "Characters/DCCCrawlerAnimSet.h"
#include "Characters/DCCCreatureLook.h"
#include "Arcade/DCCSummons.h"
#include "Classes/DCCBasicClasses.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "Session/DCCProfile.h"
#include "Session/DCCStarterKits.h"
#include "Skills/DCCSkillComponent.h"
#include "Stats/DCCStatsComponent.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/CapsuleComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "UObject/ConstructorHelpers.h"

ADCCAlly_HockeyWings::ADCCAlly_HockeyWings()
{
	// No mesh override needed - SK_HockeyWings was already on the shared
	// skeleton before this session's consolidation even started.
	DCCCrawlerAnimSet::Apply(*this);

	// CJ is the party's designated healer, per Zoe's own call - a caster is
	// the natural pick, and this is what makes "the one with the mana pool
	// also knows first aid" a real, checkable fact rather than a headcanon.
	bHasFirstAid = true;
}

ADCCAlly_OfficeAirplane::ADCCAlly_OfficeAirplane()
{
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshAsset(
		TEXT("/Game/DCC/Characters/OfficeAirplane/SK_OfficeAirplane_Rebound.SK_OfficeAirplane_Rebound"));
	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		if (MeshAsset.Succeeded())
		{
			MeshComponent->SetSkeletalMesh(MeshAsset.Object);
		}
	}

	DCCCrawlerAnimSet::Apply(*this);
}

ADCCAlly_ArmsOut::ADCCAlly_ArmsOut()
{
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshAsset(
		TEXT("/Game/DCC/Characters/ArmsOut/SK_ArmsOut_Rebound.SK_ArmsOut_Rebound"));
	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		if (MeshAsset.Succeeded())
		{
			MeshComponent->SetSkeletalMesh(MeshAsset.Object);
		}
	}

	DCCCrawlerAnimSet::Apply(*this);
}

ADCCAlly_DiceWinged::ADCCAlly_DiceWinged()
{
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshAsset(
		TEXT("/Game/DCC/Characters/DiceWinged/SK_DiceWinged_Rebound.SK_DiceWinged_Rebound"));
	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		if (MeshAsset.Succeeded())
		{
			MeshComponent->SetSkeletalMesh(MeshAsset.Object);
		}
	}

	DCCCrawlerAnimSet::Apply(*this);
}

ADCCAlly_Vaughn::ADCCAlly_Vaughn()
{
	// _Shared, like the other three below - see this class's header comment
	// on why the original "own skeleton, Compatible-marked" plan was replaced.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshAsset(
		TEXT("/Game/DCC/Characters/Vaughn/SK_Vaughn_Rebound.SK_Vaughn_Rebound"));
	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		if (MeshAsset.Succeeded())
		{
			MeshComponent->SetSkeletalMesh(MeshAsset.Object);
		}
	}

	// Same shared skeleton as ArmsOut/OfficeAirplane/DiceWinged now, so this
	// reaches him for real - confirmed, not the speculative call it used to be.
	DCCCrawlerAnimSet::Apply(*this);
}

// ---- Summoned from the Den's tubes (2026-11-17) ----------------------------------------------------------------------

ADCCSummonedAlly::ADCCSummonedAlly()
{
	// Set up like Gate Run's code-spawned creatures (DCCForgeBody): feet on the floor, facing forward, and the crawler
	// clips played one at a time. Without single-clip mode it stood in a T-pose.
	if (USkeletalMeshComponent* Body = GetMesh())
	{
		Body->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
		Body->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		if (const UCapsuleComponent* Capsule = GetCapsuleComponent())
		{
			Body->SetRelativeLocation(FVector(0.0f, 0.0f, -Capsule->GetUnscaledCapsuleHalfHeight()));
		}
	}
	DCCCrawlerAnimSet::Apply(*this);
	bIsAlly = true;
	bReplicates = true;
}

void ADCCSummonedAlly::BeginPlay()
{
	Super::BeginPlay();
	ApplySummonLook();
}

void ADCCSummonedAlly::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Variant != DCCSummons::Shiny)
	{
		return;
	}
	USkeletalMeshComponent* Body = GetMesh();
	UMaterialInstanceDynamic* Sheen = Body ? Cast<UMaterialInstanceDynamic>(Body->GetOverlayMaterial()) : nullptr;
	if (!Sheen || !GetWorld())
	{
		return;
	}
	const float T = GetWorld()->GetTimeSeconds();
	const float Wave = 0.5f + 0.5f * FMath::Sin(T * 9.0f);
	const float Spark = FMath::Fmod(T, 2.3f) < 0.08f ? 1.0f : 0.0f;
	Sheen->SetScalarParameterValue(TEXT("RimStrength"), 1.5f + Wave * 1.6f + Spark * 3.0f);
	Sheen->SetVectorParameterValue(TEXT("Edge"), FLinearColor(1.0f, 0.82f + 0.16f * Wave, 0.40f + 0.35f * Spark, 1.0f));
}

void ADCCSummonedAlly::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADCCSummonedAlly, Friend);
	DOREPLIFETIME(ADCCSummonedAlly, Tier);
	DOREPLIFETIME(ADCCSummonedAlly, Variant);
	DOREPLIFETIME(ADCCSummonedAlly, SummonerName);
	DOREPLIFETIME(ADCCSummonedAlly, ClassIndex);
}

FString ADCCSummonedAlly::TakeOnFriendsClass()
{
	if (!HasAuthority() || Friend.IsNone())
	{
		return FString();
	}
	// The class is the starter kit, kept in the friend's profile. The host has a profile for everyone who has played on
	// it, so a friend who has never joined this host has no class here yet and stays a plain crawler.
	const int32 Kit = FMath::RoundToInt(DCCProfile::GetForKey(Friend.ToString(), TEXT("Dungeon"), TEXT("StarterKit"), 0.0f)) - 1;
	if (!DCCStarterKits::All().IsValidIndex(Kit))
	{
		return FString();
	}
	ClassIndex = Kit;
	const DCCStarterKits::FKit& Chosen = DCCStarterKits::All()[Kit];
	if (Equipment)
	{
		for (const FName& Id : Chosen.Gear)
		{
			Equipment->Equip(Id);
		}
	}
	if (Skills)
	{
		for (const FName& Id : Chosen.Skills)
		{
			Skills->GrantSkill(Id, 1);
		}
	}
	DCCBasicClasses::ApplyLearned(this, false);
	if (Stats)
	{
		Stats->RecalculateEnhancedScores();
	}
	FString Known;
	if (Skills)
	{
		for (const FDCCKnownSkill& Skill : Skills->KnownSkills)
		{
			Known += Skill.SkillId.ToString() + TEXT(" ");
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[DCC Summons] %s's copy takes on %s: knows %s"), *Friend.ToString(), Chosen.Name, *Known);
	return Chosen.Name;
}

void ADCCSummonedAlly::OnRep_Summon()
{
	ApplySummonLook();
}

void ADCCSummonedAlly::ApplySummonLook()
{
	if (bSummonLookApplied || Friend.IsNone())
	{
		return;
	}
	bSummonLookApplied = true;
	// The regular model with an overlay on top (Zoe: "just the regular models but with a shiny overlay"). A Shiny
	// wears a glowing shimmer in its rarity's colour; a Shadow goes near black with lit edges and a violet light. Every
	// other ally carries a faint light of its rarity, so you can tell whose side it is on in the dark (Dead Air).
	const FLinearColor Colour = DCCSummons::TierColour(Tier);
	if (Variant == DCCSummons::Shiny)
	{
		// Louder (2026-11-17, Zoe: "make the shiny variant more pronounced"): a bright shimmer, a strong light in the
		// rarity's colour, and a halo of white-gold light over the head.
		DCCCreatureLook::Shimmer(this, FMath::Lerp(Colour, FLinearColor(1.0f, 0.95f, 0.7f), 0.5f), 14.0f);
		DCCCreatureLook::Aura(this, Colour, 9000.0f, 520.0f, 110.0f);
		DCCCreatureLook::Aura(this, FLinearColor(1.0f, 0.92f, 0.65f), 5000.0f, 260.0f, 230.0f);
	}
	else if (Variant == DCCSummons::Shadow && Friend == FName(TEXT("Kyle")))
	{
		// SHADOW KYLE (2026-12-04, Zoe: "kyle's genuine shadow version", her Meshy model, rigged onto the shared skeleton):
		// not a darkened Kyle but his own body, the denim jacket and grin, with the shadow's low violet glow at his feet. His
		// crawler look is put on just after spawn (and again when it replicates), so the body is set a few times over the
		// first seconds until it sticks.
		DCCCreatureLook::Aura(this, FLinearColor(0.45f, 0.15f, 1.0f), 260.0f, 200.0f, -40.0f);
		if (USkeletalMesh* Shadow = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/DCC/Characters/ShadowKyle/SK_ShadowKyle.SK_ShadowKyle")))
		{
			auto PutOn = [this, Shadow]()
			{
				if (USkeletalMeshComponent* Body = GetMesh(); Body && Body->GetSkeletalMeshAsset() != Shadow)
				{
					Body->SetSkeletalMesh(Shadow);
					Body->EmptyOverrideMaterials();
				}
			};
			PutOn();
			for (const float Delay : { 0.4f, 1.0f, 2.0f, 4.0f })
			{
				FTimerHandle Handle;
				GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, PutOn), Delay, false);
			}
		}
	}
	else if (Variant == DCCSummons::Shadow)
	{
		// A wraith (2026-11-30, Zoe: "more wraith like or dark"): the body all but black, only a thin violet edge (the old
		// rim let half the real colours through at the silhouette), dark smoke curling off it, and two violet eyes.
		DCCCreatureLook::Tint(this, FLinearColor(0.35f, 0.25f, 0.5f), FLinearColor(0.45f, 0.25f, 0.8f), 0.6f); // violet at the edges of the dark body
		DCCCreatureLook::Aura(this, FLinearColor(0.45f, 0.15f, 1.0f), 260.0f, 200.0f, -40.0f); // a low glow at the feet, not a lamp on it
		// The smoke and eyes a moment later: the crawler's own body is put on after this runs, and the eyes sit on its head.
		FTimerHandle WraithTimer;
		GetWorldTimerManager().SetTimer(WraithTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { DCCCreatureLook::Wraith(this); }), 0.4f, false);
	}
	else if (Tier > 0)
	{
		DCCCreatureLook::Aura(this, Colour, 700.0f, 220.0f, 110.0f);
	}
}

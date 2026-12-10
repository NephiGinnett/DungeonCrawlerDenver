#include "Skills/DCCSpellEffects.h"

#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCEnemyCharacter.h"
#include "Classes/DCCBasicClasses.h"
#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Skills/DCCSkillTypes.h"
#include "Stats/DCCStatsComponent.h"

namespace DCCSpellEffects
{
	namespace
	{
		FEffect Make(const TCHAR* Id)
		{
			FEffect E;
			E.Id = Id;
			return E;
		}

		const TArray<FEffect>& Table()
		{
			static const TArray<FEffect> List = []()
			{
				TArray<FEffect> L;
				auto Add = [&L](const TCHAR* Id) -> FEffect& { return L.Add_GetRef(Make(Id)); };
				// Repo Driver: the hook, the mark, the vortex.
				Add(TEXT("LienEnforcement")).Pull = 170.0f;
				Add(TEXT("MarkAndCollect")).MarkSeconds = 8.0f;
				{ FEffect& E = Add(TEXT("WritOfSeizure")); E.MarkSeconds = 10.0f; E.RootSeconds = 2.0f; }
				Add(TEXT("TotalRepossession")).Pull = 220.0f;
				// Hostile Takeover and Final Notice stay plain hits (2026-12-08, Zoe: "too many skills for now").
				// The front line: Hold the Line throws them back, turns them on you, and braces you.
				{ FEffect& E = Add(TEXT("HoldTheLine")); E.Knock = 650.0f; E.bTaunt = true; E.ShieldTo = EShield::Caster; E.Shield = 20; }
				// Ridge Hand: the avalanche, the whiteout, the snow fort.
				Add(TEXT("AvalancheWarning")).Knock = 1100.0f;
				Add(TEXT("Whiteout")).RootSeconds = 3.0f;
				{ FEffect& E = Add(TEXT("SnowFort")); E.ShieldTo = EShield::Party; E.Shield = 30; E.ShieldSeconds = 14.0f; }
				{ FEffect& E = Add(TEXT("ReservedSeating")); E.ShieldTo = EShield::Target; E.Shield = 35; E.ShieldSeconds = 14.0f; }
				// Call Sign: lightning that jumps, static that shoves, silence that freezes.
				Add(TEXT("BallLightning")).Chain = 3;
				Add(TEXT("Interference")).Knock = 1100.0f;
				Add(TEXT("RadioSilence")).RootSeconds = 2.5f;
				// Line Coach: every heal spills into a shield; these spill all of it.
				{ FEffect& E = Add(TEXT("Timeout")); E.Overheal = 1.0f; E.ShieldTo = EShield::Party; E.Shield = 15; }
				Add(TEXT("TwoMinuteDrill")).Overheal = 1.0f;
				{ FEffect& E = Add(TEXT("HalftimeSpeech")); E.Overheal = 1.0f; E.ShieldTo = EShield::Party; E.Shield = 30; }
				Add(TEXT("PenaltyFlag")).Knock = 1300.0f;
				Add(TEXT("SecondWind")).Overheal = 0.5f;
				// Mile Runner: fire down the line, a lunge, the photo.
				Add(TEXT("HotLap")).IgniteSeconds = 4.0f;
				Add(TEXT("Slipstream")).Dash = 2400.0f;
				// The finisher (2026-12-08, Zoe: "photo finish should do more"): marks them, shoots a hurt one twice, and a kill
				// reloads it, so a Mile Runner can run down a whole wounded pack.
				{ FEffect& E = Add(TEXT("PhotoFinish")); E.MarkSeconds = 8.0f; E.FinishBelow = 0.35f; E.bRefundOnKill = true; }
				// Gate Warden: nobody leaves, and they all want you.
				{ FEffect& E = Add(TEXT("Lockdown")); E.RootSeconds = 4.0f; E.bTaunt = true; }
				// Floor Walker: the mop, the service, the fireworks.
				Add(TEXT("CleanUpAisleFive")).Knock = 700.0f;
				Add(TEXT("CustomerService")).Overheal = 1.0f;
				Add(TEXT("GrandReopening")).IgniteSeconds = 3.0f;
				return L;
			}();
			return List;
		}

		/** Too big to throw around: a boss, a golem. */
		bool Movable(const ADCCCharacterBase* Who)
		{
			const UCapsuleComponent* Capsule = Who ? Who->GetCapsuleComponent() : nullptr;
			return Who && Who->GetCharacterMovement() && (!Capsule || Capsule->GetScaledCapsuleHalfHeight() <= 160.0f);
		}

		/** Moves Who to To over Seconds along a little arc, sweeping so a wall stops them, then lets them fall. */
		void Drag(ADCCCharacterBase* Who, const FVector& To, float Seconds, float Arc = 70.0f)
		{
			UWorld* World = Who ? Who->GetWorld() : nullptr;
			UCharacterMovementComponent* Move = Who ? Who->GetCharacterMovement() : nullptr;
			if (!World || !Move)
			{
				return;
			}
			Move->StopMovementImmediately();
			Move->SetMovementMode(MOVE_Flying);
			Who->ForgetFall(3.0);
			const FVector Start = Who->GetActorLocation();
			TWeakObjectPtr<ADCCCharacterBase> Weak(Who);
			TSharedRef<FTimerHandle> Handle = MakeShared<FTimerHandle>();
			TSharedRef<float> Age = MakeShared<float>(0.0f);
			World->GetTimerManager().SetTimer(*Handle, FTimerDelegate::CreateLambda([Weak, Start, To, Seconds, Handle, Age, World, Arc]()
			{
				ADCCCharacterBase* Self = Weak.Get();
				*Age += 0.016f;
				const float A = FMath::Clamp(*Age / Seconds, 0.0f, 1.0f);
				if (Self && Self->IsAlive())
				{
					const float Ease = 1.0f - FMath::Square(1.0f - A);
					const FVector At = FMath::Lerp(Start, To, Ease) + FVector(0.0f, 0.0f, FMath::Sin(A * PI) * Arc);
					FHitResult Hit;
					Self->SetActorLocation(At, true, &Hit);
					if (Hit.bBlockingHit && Cast<APawn>(Hit.GetActor()))
					{
						Self->SetActorLocation(At, false); // through the crowd being reeled in with them; they sort themselves out
					}
					else if (Hit.bBlockingHit)
					{
						// A rise in the ground: lift over it. Only something they cannot clear stops them.
						FHitResult Over;
						Self->SetActorLocation(At + FVector(0.0f, 0.0f, 90.0f), true, &Over);
						if (Over.bBlockingHit && !Cast<APawn>(Over.GetActor()) && Over.ImpactNormal.Z < 0.5f)
						{
							*Age = Seconds; // a wall: stop where it caught them
						}
					}
				}
				if (!Self || !Self->IsAlive() || *Age >= Seconds)
				{
					if (Self && Self->GetCharacterMovement())
					{
						Self->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
					}
					// Copied first: clearing the timer destroys this lambda and its captures mid-call.
					const TSharedRef<FTimerHandle> Keep = Handle;
					UWorld* const KeepWorld = World;
					KeepWorld->GetTimerManager().ClearTimer(*Keep);
				}
			}), 0.016f, true);
		}

		bool IsFoe(const ADCCCharacterBase* Caster, const ADCCCharacterBase* Who)
		{
			return Who && Who != Caster && Who->IsAlive() && !Who->IsPeaceful() && Caster->CanHarm(Who);
		}
	}

	const FEffect* Find(FName SkillId)
	{
		for (const FEffect& E : Table())
		{
			if (SkillId == E.Id)
			{
				return &E;
			}
		}
		return nullptr;
	}

	float OverhealShare(const ADCCCharacterBase* Caster, FName SkillId)
	{
		const FEffect* E = Find(SkillId);
		float Share = E ? E->Overheal : 0.0f;
		// The Line Coach's trait: half of any heal past full stays on as a shield.
		const DCCBasicClasses::FClass* Class = DCCBasicClasses::Find(Caster);
		if (Class && FCString::Strcmp(Class->Name, TEXT("Line Coach")) == 0)
		{
			Share = FMath::Max(Share, 0.5f);
		}
		return Share;
	}

	void Apply(ADCCCharacterBase* Caster, const FDCCSkillDef& Skill, const TArray<ADCCCharacterBase*>& Hits, int32 Each,
		TArray<TObjectPtr<AActor>>& Reached)
	{
		const FEffect* E = Find(Skill.SkillId);
		UWorld* World = Caster ? Caster->GetWorld() : nullptr;
		if (!E || !World || !Caster->HasAuthority())
		{
			return;
		}
		const FVector From = Caster->GetActorLocation();
		const int32 Level = Caster->Stats ? Caster->Stats->Level : 1;

		TArray<ADCCCharacterBase*> Foes;
		for (ADCCCharacterBase* Hit : Hits)
		{
			if (IsFoe(Caster, Hit))
			{
				Foes.Add(Hit);
			}
		}

		// A chain first, so everything below (fire, marks) lands on the jumps too.
		const int32 ReachedBefore = Reached.Num();
		if (E->Chain > 0 && Foes.Num() > 0)
		{
			ADCCCharacterBase* Last = Foes[0];
			const int32 Jump = FMath::Max(1, FMath::RoundToInt(Each * 0.6f));
			for (int32 i = 0; i < E->Chain && Last; ++i)
			{
				ADCCCharacterBase* Next = nullptr;
				float Best = FMath::Square(900.0f);
				for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
				{
					const float D = FVector::DistSquared(It->GetActorLocation(), Last->GetActorLocation());
					if (D < Best && !Foes.Contains(*It) && IsFoe(Caster, *It))
					{
						Best = D;
						Next = *It;
					}
				}
				if (!Next || !Next->Stats)
				{
					break;
				}
				Next->Stats->ApplyDamage(Jump);
				Caster->NoteDamageDealtTo(Next, Jump);
				Foes.Add(Next);
				Reached.Add(Next);
				Last = Next;
			}
		}

		for (ADCCCharacterBase* Foe : Foes)
		{
			if (!Foe->IsAlive())
			{
				continue;
			}
			if (E->FinishBelow > 0.0f && Foe->Stats && Each > 0 && Foe->Stats->MaxHitPoints > 0
				&& Foe->Stats->CurrentHitPoints <= FMath::CeilToInt(Foe->Stats->MaxHitPoints * E->FinishBelow))
			{
				Foe->Stats->ApplyDamage(Each); // the second frame
				Caster->NoteDamageDealtTo(Foe, Each);
				UE_LOG(LogTemp, Log, TEXT("[DCC SpellFx] %s: finisher on %s for %d"), *Skill.SkillId.ToString(), *Foe->GetName(), Each);
				if (!Foe->IsAlive())
				{
					continue;
				}
			}
			const FVector At = Foe->GetActorLocation();
			if (E->Pull > 0.0f && Movable(Foe))
			{
				// The hook: reeled in along a low arc to just in front of the caster. A steady drag, not a throw: a throw
				// landed short whenever the ground or the monster's own legs argued with it.
				FVector Line = (At - From).GetSafeNormal2D();
				if (Line.IsNearlyZero())
				{
					Line = Caster->GetActorForwardVector();
				}
				FVector To = From + Line * E->Pull;
				To.Z = From.Z + 20.0f;
				Drag(Foe, To, FMath::Clamp(FVector::Dist2D(At, To) / 2400.0f, 0.18f, 0.45f));
			}
			if (E->Knock > 0.0f && Movable(Foe))
			{
				FVector Away = (At - From).GetSafeNormal2D();
				if (Away.IsNearlyZero())
				{
					Away = Caster->GetActorForwardVector().GetSafeNormal2D();
				}
				// Thrown along a high arc, a set distance: a launch went a quarter as far as it should on anything with
				// heavy feet. Knock 1000 is about 6 m.
				FVector To = At + Away * E->Knock * 0.6f;
				To.Z = At.Z + 10.0f;
				Drag(Foe, To, 0.4f, 120.0f + E->Knock * 0.08f);
			}
			if (E->RootSeconds > 0.0f && E->Pull <= 0.0f && E->Knock <= 0.0f)
			{
				Foe->ApplySkillDebuff(2, 0.0f, E->RootSeconds);
			}
			if (E->IgniteSeconds > 0.0f)
			{
				Foe->SetOnFire(E->IgniteSeconds, 3, Caster);
			}
			if (E->MarkSeconds > 0.0f && Foe->Stats)
			{
				Foe->Stats->Expose(1.33f, E->MarkSeconds);
			}
			if (E->bTaunt)
			{
				if (ADCCEnemyCharacter* Monster = Cast<ADCCEnemyCharacter>(Foe))
				{
					Monster->Taunt(Caster);
				}
			}
		}

		// One line per cast, and where the foes ended up a moment later (moved, frozen, burning, marked).
		{
			UE_LOG(LogTemp, Log, TEXT("[DCC SpellFx] %s by %s: %d foes, %d chained"), *Skill.SkillId.ToString(), *Caster->GetName(),
				Foes.Num(), Reached.Num() - ReachedBefore);
			TArray<TWeakObjectPtr<ADCCCharacterBase>> Watch;
			TArray<float> Before;
			for (ADCCCharacterBase* Foe : Foes)
			{
				Watch.Add(Foe);
				Before.Add(FVector::Dist2D(Foe->GetActorLocation(), From));
			}
			TWeakObjectPtr<ADCCCharacterBase> WeakCaster(Caster);
			const FName Id = Skill.SkillId;
			FTimerHandle Later;
			World->GetTimerManager().SetTimer(Later, FTimerDelegate::CreateLambda([Watch, Before, WeakCaster, Id, CasterFrom = From]()
			{
				const ADCCCharacterBase* C = WeakCaster.Get();
				for (int32 i = 0; i < Watch.Num() && C; ++i)
				{
					if (const ADCCCharacterBase* F = Watch[i].Get())
					{
						UE_LOG(LogTemp, Log, TEXT("[DCC SpellFx] %s: %s %.0f -> %.0f from the caster, hp %d, burning %d, marked %d"),
							*Id.ToString(), *F->GetName(), Before[i], FVector::Dist2D(F->GetActorLocation(), C->GetActorLocation()),
							F->Stats ? F->Stats->CurrentHitPoints : -1, F->IsBurning() ? 1 : 0, F->Stats && F->Stats->bExposed ? 1 : 0);
					}
				}
				if (C && C->Stats)
				{
					UE_LOG(LogTemp, Log, TEXT("[DCC SpellFx] %s: caster shield %d, moved %.0f"), *Id.ToString(), C->Stats->ShieldPoints,
						FVector::Dist2D(C->GetActorLocation(), CasterFrom));
				}
			}), 1.5f, false);
		}

		if (E->Dash > 0.0f && Caster->IsAlive())
		{
			// After the cast's root, which stops all movement and would eat the lunge.
			TWeakObjectPtr<ADCCCharacterBase> WeakDasher(Caster);
			const float Speed = E->Dash;
			auto Lunge = [WeakDasher, Speed]()
			{
				if (ADCCCharacterBase* Dasher = WeakDasher.Get(); Dasher && Dasher->IsAlive())
				{
					const FVector Forward = Dasher->GetActorForwardVector().GetSafeNormal2D();
					Dasher->LaunchCharacter(Forward * Speed + FVector(0.0f, 0.0f, 420.0f), true, true); // a leap: long enough in the air to carry
					Dasher->ForgetFall(2.0);
				}
			};
			if (Skill.CastTimeSeconds > 0.0f)
			{
				FTimerHandle Later;
				World->GetTimerManager().SetTimer(Later, FTimerDelegate::CreateLambda(Lunge), Skill.CastTimeSeconds + 0.03f, false);
			}
			else
			{
				Lunge();
			}
		}

		if (E->ShieldTo != EShield::None && E->Shield > 0)
		{
			const int32 Amount = E->Shield + 2 * FMath::Max(1, Level);
			TArray<ADCCCharacterBase*> Who;
			if (E->ShieldTo == EShield::Caster)
			{
				Who.Add(Caster);
			}
			else if (E->ShieldTo == EShield::Target)
			{
				for (ADCCCharacterBase* Hit : Hits)
				{
					if (Hit && Hit->IsAlive() && !Caster->IsHostileTo(Hit))
					{
						Who.Add(Hit);
					}
				}
				if (Who.Num() == 0)
				{
					Who.Add(Caster); // aimed at nobody: it lands on the caster
				}
			}
			else
			{
				const float Reach = FMath::Max(700.0f, Skill.Radius);
				for (TActorIterator<ADCCCharacterBase> It(World); It; ++It)
				{
					if (It->IsAlive() && (*It == Caster || !Caster->IsHostileTo(*It))
						&& FVector::Dist(It->GetActorLocation(), From) <= Reach)
					{
						Who.Add(*It);
					}
				}
			}
			for (ADCCCharacterBase* One : Who)
			{
				if (One->Stats)
				{
					One->Stats->AddShield(Amount, E->ShieldSeconds, Amount); // a recast refreshes it, never stacks it
				}
			}
		}
	}
}

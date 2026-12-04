#include "Characters/DCCFeedback.h"

#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCSynthAudio.h"
#include "NiagaraSystem.h"
#include "Skills/DCCSpellBook.h"
#include "Stats/DCCDamageTypes.h"
#include "Stats/DCCStatsComponent.h"

namespace
{
	constexpr int32 Rate = 22050;

	/** A short low thump with a crack of noise on top. */
	const TArray<int16>& Thud()
	{
		static TArray<int16> Pcm;
		if (Pcm.IsEmpty())
		{
			const int32 N = int32(Rate * 0.14f);
			Pcm.SetNum(N);
			FRandomStream Noise(77);
			float Low = 0.0f;
			for (int32 i = 0; i < N; ++i)
			{
				const float T = float(i) / Rate;
				Low += (Noise.FRandRange(-1.0f, 1.0f) - Low) * 0.25f; // a rough low-pass
				const float Body = FMath::Sin(2.0f * PI * (95.0f - 40.0f * T) * T) * FMath::Exp(-T * 26.0f);
				const float Crack = Low * FMath::Exp(-T * 60.0f);
				Pcm[i] = int16(FMath::Clamp((Body * 0.8f + Crack * 0.6f) * 26000.0f, -32000.0f, 32000.0f));
			}
		}
		return Pcm;
	}

	/** Two bright notes, rising. */
	const TArray<int16>& Chime()
	{
		static TArray<int16> Pcm;
		if (Pcm.IsEmpty())
		{
			const int32 N = int32(Rate * 0.42f);
			Pcm.SetNum(N);
			for (int32 i = 0; i < N; ++i)
			{
				const float T = float(i) / Rate;
				const float A = FMath::Sin(2.0f * PI * 880.0f * T) * FMath::Exp(-T * 9.0f);
				const float B = T > 0.12f ? FMath::Sin(2.0f * PI * 1320.0f * (T - 0.12f)) * FMath::Exp(-(T - 0.12f) * 8.0f) : 0.0f;
				Pcm[i] = int16(FMath::Clamp((A * 0.5f + B * 0.5f) * 16000.0f, -32000.0f, 32000.0f));
			}
		}
		return Pcm;
	}

	/** Air rushing past: noise swelling and falling away. */
	const TArray<int16>& Whoosh()
	{
		static TArray<int16> Pcm;
		if (Pcm.IsEmpty())
		{
			const int32 N = int32(Rate * 0.32f);
			Pcm.SetNum(N);
			FRandomStream Noise(311);
			float Band = 0.0f, Prev = 0.0f;
			for (int32 i = 0; i < N; ++i)
			{
				const float T = float(i) / Rate;
				const float Env = FMath::Sin(PI * FMath::Clamp(T / 0.32f, 0.0f, 1.0f));
				const float White = Noise.FRandRange(-1.0f, 1.0f);
				Band += (White - Band) * (0.08f + 0.25f * Env); // brighter at the swell
				const float High = Band - Prev;
				Prev = Band;
				Pcm[i] = int16(FMath::Clamp((Band * 0.7f + High * 2.0f) * Env * 22000.0f, -32000.0f, 32000.0f));
			}
		}
		return Pcm;
	}

	/** A bang: a sharp crack and a long low rumble. */
	const TArray<int16>& BangPcm()
	{
		static TArray<int16> Pcm;
		if (Pcm.IsEmpty())
		{
			const int32 N = int32(Rate * 0.9f);
			Pcm.SetNum(N);
			FRandomStream Noise(1893);
			float Low = 0.0f;
			for (int32 i = 0; i < N; ++i)
			{
				const float T = float(i) / Rate;
				const float White = Noise.FRandRange(-1.0f, 1.0f);
				Low += (White - Low) * 0.06f;
				const float Crack = White * FMath::Exp(-T * 45.0f);
				const float Rumble = Low * 3.0f * FMath::Exp(-T * 4.5f);
				Pcm[i] = int16(FMath::Clamp((Crack * 0.7f + Rumble) * 24000.0f, -32000.0f, 32000.0f));
			}
		}
		return Pcm;
	}

	bool Cosmetic(const UWorld* World)
	{
		return World && World->GetNetMode() != NM_DedicatedServer;
	}
}

void DCCFeedback::HealthChanged(ADCCCharacterBase* Who, int32 Delta)
{
	UWorld* World = Who ? Who->GetWorld() : nullptr;
	if (!Cosmetic(World) || Delta == 0)
	{
		return;
	}
	static USoundAttenuation* Near = DCCSynth::Falloff(300.0f, 2500.0f);
	const FVector At = Who->GetActorLocation() + FVector(0.0f, 0.0f, 60.0f);
	const int32 MaxHp = Who->Stats ? FMath::Max(1, Who->Stats->MaxHitPoints) : 100;
	const float Share = FMath::Clamp(float(FMath::Abs(Delta)) / MaxHp, 0.0f, 1.0f);

	// One burst per character per 0.15 s: a damage-over-time tick or a spray of small hits does not carpet the screen.
	static TMap<TWeakObjectPtr<ADCCCharacterBase>, double> LastBurst;
	const double Now = World->GetTimeSeconds();
	double& Last = LastBurst.FindOrAdd(Who, -10.0);
	const bool bBurst = Now - Last >= 0.15;
	if (bBurst)
	{
		Last = Now;
	}

	if (Delta < 0)
	{
		DCCSynth::PlayPcm(World, Thud(), Rate, &At, 0.35f + 0.6f * FMath::Min(Share * 4.0f, 1.0f), FMath::FRandRange(0.85f, 1.15f) - Share * 0.3f, Near);
		if (bBurst)
		{
			if (UNiagaraSystem* Puff = LoadObject<UNiagaraSystem>(nullptr, DCCSpellBook::HitPuffPath(EDCCDamageType::Physical)))
			{
				DCCSpellBook::SpawnPuff(Who, Puff, At, 0.18f + 0.3f * FMath::Min(Share * 3.0f, 1.0f), 0.6f, 2500.0f);
			}
		}
		if (Who->IsLocallyControlled())
		{
			Who->AddScreenShake(FMath::Min(0.15f + Share * 3.0f, 1.2f), 0.18f); // you felt that
		}
	}
	else
	{
		DCCSynth::PlayPcm(World, Chime(), Rate, &At, 0.3f + 0.4f * FMath::Min(Share * 4.0f, 1.0f), FMath::FRandRange(0.97f, 1.03f), Near);
		if (bBurst)
		{
			if (UNiagaraSystem* Sparkle = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Healing.NS_Free_Spells_Buff_Healing")))
			{
				DCCSpellBook::SpawnPuff(Who, Sparkle, Who->GetActorLocation(), 0.5f, 0.9f, 2500.0f);
			}
		}
	}
}

void DCCFeedback::Cast(ADCCCharacterBase* Caster, uint8 Archetype)
{
	UWorld* World = Caster ? Caster->GetWorld() : nullptr;
	if (!Cosmetic(World))
	{
		return;
	}
	static USoundAttenuation* Near = DCCSynth::Falloff(300.0f, 2800.0f);
	// Damage low and heavy, heals and buffs bright, the rest in between.
	static const float Pitches[] = { 0.8f, 1.35f, 0.95f, 1.25f, 1.1f, 0.9f, 1.05f, 1.0f };
	const FVector At = Caster->GetActorLocation() + FVector(0.0f, 0.0f, 80.0f);
	DCCSynth::PlayPcm(World, Whoosh(), Rate, &At, 0.55f, Pitches[FMath::Min<int32>(Archetype, 7)] * FMath::FRandRange(0.95f, 1.05f), Near);
	if (Caster->IsLocallyControlled())
	{
		Caster->AddScreenShake(0.12f, 0.12f);
	}
}

void DCCFeedback::Bang(UWorld* World, const FVector& At, float Size)
{
	if (!Cosmetic(World))
	{
		return;
	}
	static USoundAttenuation* Far = DCCSynth::Falloff(600.0f, 6000.0f);
	DCCSynth::PlayPcm(World, BangPcm(), Rate, &At, FMath::Clamp(0.5f + Size * 0.3f, 0.4f, 1.0f), FMath::FRandRange(0.9f, 1.1f) / FMath::Max(0.6f, Size), Far);
}

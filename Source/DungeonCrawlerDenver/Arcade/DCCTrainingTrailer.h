#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DCCTrainingTrailer.generated.h"

class ACameraActor;
class ACharacter;
class ADCCArcadeLobby;
class ADCCCharacterBase;
class ASkeletalMeshActor;
class AStaticMeshActor;
class UAnimSequence;

/**
 * The Training Grounds video (2026-12-07, Zoe: "a video with Hiss Cranson moving from his spot in the safe room while
 * the group members use the practice room ... The camera follows him from a high pov as he walks into the room and
 * talks about the changes").
 *
 *    0-10 s  Hiss leaves his desk; a high camera follows him through the south door into the hall
 *   10-19 s  Zoe and Vaughn at the dummy line, their damage skins (Neon Mile, Ore Vein) on every hit
 *   19-28 s  Marcel and Kyle race up the climbing wall; Kyle rings the bell first
 *   28-41 s  the pit: three mushrooms, Scott looks left and right, then two puffs of smoke: Ken Scott and Lava Scott.
 *            The three of them charge
 *   41-51 s  CJ rounds the obstacle run's last corner in his Boythrob outfit, stops on the pyramid, poses; the boombox
 *            at his feet drops the beat and he dances
 *   51-56 s  Hiss signs off as the camera rises over the hall
 *
 * Everyone is a stand-in moved by hand, like the F.I.A.T. ad (DCCGachaTrailer): no AI, nothing saved. The voice,
 * the bell, the beat, the title and the Supercan warning are laid on by Tools/make_trailer.py --training, timed to
 * the beats above (Tools/make_training_trailer_vo.py makes Hiss's lines). Run in the Safe Room:
 * "DCC.TrainingTrailer [capture <dir>]".
 */
UCLASS(NotPlaceable)
class DUNGEONCRAWLERDENVER_API ADCCTrainingTrailerDirector : public AActor
{
	GENERATED_BODY()

public:
	ADCCTrainingTrailerDirector();
	virtual void Tick(float DeltaSeconds) override;

	bool bCapture = false;
	FString CaptureDir;
	/** Start the clock here instead of at 0 (a quick look at one beat without the whole run). */
	float StartAt = 0.0f;
	static constexpr float Length = 56.0f;
	static constexpr float PreRoll = 4.0f;

private:
	void Setup();
	ADCCCharacterBase* Puppet(const TCHAR* Who, const TCHAR* SkinMesh);
	ACharacter* Mold(int32 Index);
	void Clip(ACharacter* Who, const TCHAR* Path, bool bLoop = true, float Rate = 1.0f);
	void Put(ACharacter* Who, const FVector& FloorAt, float Yaw);
	void PutHiss(const FVector& FeetAt, float Yaw, const TCHAR* Anim, float Rate = 1.0f);
	void Hits(ACharacter* Who, AActor* Target, float From, float To, float T, int32 Low, int32 High, int32 Seed);
	void Puff(const FVector& At, float Scale);
	void Act(float T);
	void Shoot(float T);
	FVector Rel(float X, float Y, float Z) const;
	void Aim(const FVector& From, const FVector& At, float Fov);

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> Camera;
	UPROPERTY(Transient)
	TObjectPtr<ASkeletalMeshActor> Hiss;
	UPROPERTY(Transient)
	TObjectPtr<ADCCCharacterBase> Zoe;
	UPROPERTY(Transient)
	TObjectPtr<ADCCCharacterBase> Vaughn;
	UPROPERTY(Transient)
	TObjectPtr<ADCCCharacterBase> Marcel;
	UPROPERTY(Transient)
	TObjectPtr<ADCCCharacterBase> Kyle;
	UPROPERTY(Transient)
	TObjectPtr<ADCCCharacterBase> Scott;
	UPROPERTY(Transient)
	TObjectPtr<ADCCCharacterBase> KenScott;
	UPROPERTY(Transient)
	TObjectPtr<ADCCCharacterBase> LavaScott;
	UPROPERTY(Transient)
	TObjectPtr<ADCCCharacterBase> CJ;
	UPROPERTY(Transient)
	TArray<TObjectPtr<ACharacter>> Molds;
	UPROPERTY(Transient)
	TObjectPtr<AStaticMeshActor> Boombox;

	TWeakObjectPtr<ADCCArcadeLobby> Lobby;
	TWeakObjectPtr<AActor> RealHiss;
	TWeakObjectPtr<AActor> DummyA;
	TWeakObjectPtr<AActor> DummyB;
	/** Each stand-in's clip and when it started, so hits land on the swing (Hits). */
	TMap<TWeakObjectPtr<ACharacter>, TPair<const UAnimSequence*, float>> Playing;
	/** Hits already shown, per (who, swing). */
	TSet<FString> Landed;
	TSet<int32> Fired;
	/** Smoke puffs and when each is switched off. */
	TArray<TPair<TWeakObjectPtr<class UNiagaraComponent>, float>> Clouds;
	FVector Origin = FVector::ZeroVector;
	FVector HissDesk = FVector::ZeroVector; // his feet at the desk
	FRotator HissMeshRot = FRotator::ZeroRotator;
	FVector HissMeshScale = FVector::OneVector;
	const UObject* HissAnim = nullptr;
	float Clock = 0.0f;
	float Elapsed = 0.0f;
	int32 Frame = 0;
	bool bSetUp = false;
	bool bDone = false;
};

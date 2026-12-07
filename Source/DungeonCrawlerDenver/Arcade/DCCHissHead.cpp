#include "Arcade/DCCHissHead.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

namespace DCCHissHead
{
	namespace
	{
		struct FState
		{
			FQuat SmoothNeck = FQuat::Identity;
			FQuat SmoothHead = FQuat::Identity;
			bool bInit = false;
			double LastTime = 0.0;
			double NextGlance = 0.0;
			double GlanceStart = -1.0;
			double GlanceEnd = -1.0;
		};
		TMap<TWeakObjectPtr<USkeletalMeshComponent>, FState> GStates;

		TAutoConsoleVariable<int32> CVarHissHead(TEXT("DCC.HissHead"), 1,
			TEXT("Hiss's softened head and his looks into the camera: 1 on, 0 his clip as it is (to compare)."));
		constexpr float Keep = 0.35f;        // how much of the clip's quick motion survives (1 = all of it)
		constexpr float SmoothSeconds = 0.6f; // how slowly the smoothed head follows the clip
		constexpr float MaxTurn = 60.0f;     // degrees he will turn his head toward the camera (from where his face points)

		void Apply(TWeakObjectPtr<USkeletalMeshComponent> Weak)
		{
			USkeletalMeshComponent* Mesh = Weak.Get();
			USkeletalMesh* Asset = Mesh ? Mesh->GetSkeletalMeshAsset() : nullptr;
			UWorld* World = Mesh ? Mesh->GetWorld() : nullptr;
			if (!Asset || !World || Mesh->IsSimulatingPhysics() || CVarHissHead.GetValueOnGameThread() == 0)
			{
				return;
			}
			const FReferenceSkeleton& Ref = Asset->GetRefSkeleton();
			const int32 Neck = Ref.FindBoneIndex(TEXT("neck"));
			const int32 Head = Ref.FindBoneIndex(TEXT("Head"));
			TArray<FTransform>& Space = const_cast<TArray<FTransform>&>(Mesh->GetComponentSpaceTransforms());
			const int32 Count = Ref.GetNum();
			if (Head == INDEX_NONE || Space.Num() != Count)
			{
				return;
			}
			// Each bone's local transform, from the final pose in mesh space. (The bone-space buffer is not this frame's
			// pose when the animation runs on a worker thread: reading it put his head back in its hunched rest pose.)
			const TArray<FTransform> Final = Space;
			auto LocalOf = [&](int32 Bone)
			{
				const int32 Parent = Ref.GetParentIndex(Bone);
				return Parent == INDEX_NONE ? Final[Bone] : Final[Bone].GetRelativeTransform(Final[Parent]);
			};
			FState& S = GStates.FindOrAdd(Weak);
			const double Now = World->GetTimeSeconds();
			const float Dt = S.bInit ? FMath::Clamp(float(Now - S.LastTime), 0.0f, 0.1f) : 0.0f;
			S.LastTime = Now;
			if (!S.bInit)
			{
				S.bInit = true;
				S.SmoothNeck = Neck != INDEX_NONE ? LocalOf(Neck).GetRotation() : FQuat::Identity;
				S.SmoothHead = LocalOf(Head).GetRotation();
				S.NextGlance = Now + FMath::FRandRange(3.0, 6.0);
			}
			const float Follow = 1.0f - FMath::Exp(-Dt / SmoothSeconds);

			// The glance: in for 0.35 s, held, out for 0.45 s; then 5-10 s before the next.
			if (S.GlanceEnd < 0.0 && Now >= S.NextGlance)
			{
				S.GlanceStart = Now;
				S.GlanceEnd = Now + FMath::FRandRange(1.6, 2.6);
				UE_LOG(LogTemp, Log, TEXT("[DCC Hiss] a look into the camera (%s)"), *Mesh->GetOwner()->GetName());
			}
			float Look = 0.0f;
			if (S.GlanceEnd >= 0.0)
			{
				if (Now >= S.GlanceEnd + 0.45)
				{
					S.GlanceEnd = -1.0;
					S.NextGlance = Now + FMath::FRandRange(5.0, 10.0);
				}
				else
				{
					const float In = FMath::Clamp(float(Now - S.GlanceStart) / 0.35f, 0.0f, 1.0f);
					const float Out = FMath::Clamp(1.0f - float(Now - S.GlanceEnd) / 0.45f, 0.0f, 1.0f);
					Look = FMath::SmoothStep(0.0f, 1.0f, FMath::Min(In, Out));
				}
			}

			// One forward pass from the neck (or the head): each bone from its own local pose, the neck and head softened.
			const int32 First = Neck != INDEX_NONE ? FMath::Min(Neck, Head) : Head;
			for (int32 Bone = First; Bone < Count; ++Bone)
			{
				FTransform L = LocalOf(Bone);
				if (Bone == Neck || Bone == Head)
				{
					FQuat& Smooth = Bone == Neck ? S.SmoothNeck : S.SmoothHead;
					Smooth = FQuat::Slerp(Smooth, L.GetRotation(), Follow).GetNormalized();
					L.SetRotation(FQuat::Slerp(Smooth, L.GetRotation(), Keep).GetNormalized());
				}
				const int32 Parent = Ref.GetParentIndex(Bone);
				if (Parent == INDEX_NONE)
				{
					Space[Bone] = L;
					continue;
				}
				// Only bones under the neck/head chain change; the rest keep the pose they already have.
				if (Bone == Neck || Bone == Head || Ref.BoneIsChildOf(Bone, First))
				{
					Space[Bone] = L * Space[Parent];
				}
				if (Bone == Head && Look > 0.0f)
				{
					// Turn the head (in the mesh's space) from where the body faces toward this machine's camera.
					const APlayerController* PC = World->GetFirstPlayerController();
					const APlayerCameraManager* Cam = PC ? PC->PlayerCameraManager.Get() : nullptr;
					const AActor* Owner = Mesh->GetOwner();
					if (Cam && Owner)
					{
						const FTransform& ToWorld = Mesh->GetComponentTransform();
						const FVector HeadAt = ToWorld.TransformPosition(Space[Head].GetLocation());
						const FVector ToCamera = (Cam->GetCameraLocation() - HeadAt).GetSafeNormal();
						const FVector Facing = Mesh->GetComponentTransform().TransformVectorNoScale(FVector(0.0f, 1.0f, 0.0f)).GetSafeNormal2D(); // bodies face +Y
						if (FVector::DotProduct(ToCamera, Facing) > 0.1f && FVector::Dist(Cam->GetCameraLocation(), HeadAt) < 3000.0f)
						{
							// From where his FACE points now, not where his body faces: his talk pose hangs the head forward and down, so
							// a turn from the body's facing left him looking at the floor (2026-12-06 shots). Imported bodies face +Y in
							// the reference pose, so the face's axis in the head bone's own space is the ref pose's +Y brought into it.
							FQuat RefHead = FQuat::Identity;
							for (int32 Up = Head; Up != INDEX_NONE; Up = Ref.GetParentIndex(Up))
							{
								RefHead = Ref.GetRefBonePose()[Up].GetRotation() * RefHead;
							}
							const FVector FaceInBone = RefHead.Inverse().RotateVector(FVector(0.0f, 1.0f, 0.0f));
							const FVector A = Space[Head].GetRotation().RotateVector(FaceInBone).GetSafeNormal();
							const FVector B = ToWorld.InverseTransformVectorNoScale(ToCamera).GetSafeNormal();
							FQuat Turn = FQuat::FindBetweenNormals(A, B);
							FVector Axis;
							float Angle;
							Turn.ToAxisAndAngle(Axis, Angle);
							Angle = FMath::Min(Angle, FMath::DegreesToRadians(MaxTurn)) * Look;
							Turn = FQuat(Axis, Angle);
							Space[Head].SetRotation((Turn * Space[Head].GetRotation()).GetNormalized());
						}
					}
				}
			}
		}
	}

	void Attach(USkeletalMeshComponent* Mesh)
	{
		if (!Mesh || !Mesh->GetWorld() || Mesh->GetWorld()->GetNetMode() == NM_DedicatedServer)
		{
			return;
		}
		for (auto It = GStates.CreateIterator(); It; ++It)
		{
			if (!It->Key.IsValid())
			{
				It.RemoveCurrent();
			}
		}
		if (GStates.Contains(Mesh))
		{
			return;
		}
		GStates.Add(Mesh, FState());
		TWeakObjectPtr<USkeletalMeshComponent> Weak(Mesh);
		Mesh->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateLambda([Weak]() { Apply(Weak); }));
	}
}

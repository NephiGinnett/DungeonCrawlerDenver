#include "Characters/DCCRivalLook.h"

#include "AnimationRuntime.h"
#include "Characters/DCCCharacterBase.h"
#include "Characters/DCCCreatureLook.h"
#include "Characters/DCCRetargetFix.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Equipment/DCCEquipmentComponent.h"
#include "HAL/IConsoleManager.h"

namespace DCCRivalLook
{
	namespace
	{
		// Bodies made with the NPC Forge (MakeHuman), re-bound to the crawler skeleton by Tools/unify_rig.py and
		// Tools/import_unified.py. Add a path here and it joins the pool; the five above are the party's own.
		const TCHAR* ForgedPaths[] = {
			TEXT("/Game/DCC/Characters/Rivals/R400/SK_Rival_400.SK_Rival_400"),
			TEXT("/Game/DCC/Characters/Rivals/R401/SK_Rival_401.SK_Rival_401"),
			TEXT("/Game/DCC/Characters/Rivals/R402/SK_Rival_402.SK_Rival_402"),
			TEXT("/Game/DCC/Characters/Rivals/R403/SK_Rival_403.SK_Rival_403"),
			TEXT("/Game/DCC/Characters/Rivals/R404/SK_Rival_404.SK_Rival_404"),
			TEXT("/Game/DCC/Characters/Rivals/R405/SK_Rival_405.SK_Rival_405"),
			TEXT("/Game/DCC/Characters/Rivals/R406/SK_Rival_406.SK_Rival_406"),
			TEXT("/Game/DCC/Characters/Rivals/R407/SK_Rival_407.SK_Rival_407"),
			TEXT("/Game/DCC/Characters/Rivals/R408/SK_Rival_408.SK_Rival_408"),
			TEXT("/Game/DCC/Characters/Rivals/R409/SK_Rival_409.SK_Rival_409"),
			TEXT("/Game/DCC/Characters/Rivals/R411/SK_Rival_411.SK_Rival_411"),
			TEXT("/Game/DCC/Characters/Rivals/R412/SK_Rival_412.SK_Rival_412"),
			TEXT("/Game/DCC/Characters/Rivals/R413/SK_Rival_413.SK_Rival_413"),
			TEXT("/Game/DCC/Characters/Rivals/R414/SK_Rival_414.SK_Rival_414"),
			TEXT("/Game/DCC/Characters/Rivals/R415/SK_Rival_415.SK_Rival_415"),
			TEXT("/Game/DCC/Characters/Rivals/R417/SK_Rival_417.SK_Rival_417"),
			TEXT("/Game/DCC/Characters/Rivals/R418/SK_Rival_418.SK_Rival_418"),
			TEXT("/Game/DCC/Characters/Rivals/R419/SK_Rival_419.SK_Rival_419"),
			TEXT("/Game/DCC/Characters/Rivals/R420/SK_Rival_420.SK_Rival_420"),
		};
		constexpr int32 PartyBodies = 5;
		constexpr int32 ForgedBodies = UE_ARRAY_COUNT(ForgedPaths);

		static int32 GForceBody = -1;
		static FAutoConsoleVariableRef CVarForceBody(TEXT("dcc.RivalForceBody"), GForceBody,
			TEXT("Make every procedural rival wear this body index (0-4 party, 5+ forged), -1 for the usual mix."));

		/** The top of a body's head in its own mesh space: straight above the head bone, at the top of the mesh. */
		bool CrownOf(const USkeletalMesh* Mesh, FName HeadBone, FTransform& OutHead, FVector& OutCrown)
		{
			const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
			const int32 Bone = Ref.FindBoneIndex(HeadBone);
			if (Bone == INDEX_NONE)
			{
				return false;
			}
			OutHead = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Bone);
			OutCrown = FVector(OutHead.GetLocation().X, OutHead.GetLocation().Y, Mesh->GetImportedBounds().GetBox().Max.Z);
			return OutCrown.Z > OutHead.GetLocation().Z; // no usable bounds: leave the socket alone
		}

		/** Old Gus's miner's helmet floated a hand's width over his hair (Zoe's screenshot, 2026-12-05): the borrowed head
		 *  socket kept CJ's offset from the head bone, and a forged body's head bone sits at a different height inside its
		 *  head. So the socket keeps CJ's offset from the CROWN instead, and CJ's facing, whatever this body's bone does.
		 *  Hats fitted on CJ then fit every forged body; the gear bench can still nudge one body on top. */
		void FitToCrown(const USkeletalMesh* Model, const USkeletalMesh* Body, USkeletalMeshSocket& Sock)
		{
			FTransform ModelHead, BodyHead;
			FVector ModelCrown, BodyCrown;
			if (!Model || !Body || !CrownOf(Model, Sock.BoneName, ModelHead, ModelCrown) || !CrownOf(Body, Sock.BoneName, BodyHead, BodyCrown))
			{
				return;
			}
			const FTransform OnModel = FTransform(Sock.RelativeRotation, Sock.RelativeLocation) * ModelHead;   // in CJ's mesh space
			const FTransform Want(OnModel.GetRotation(), BodyCrown + (OnModel.GetLocation() - ModelCrown));
			const FTransform Local = Want.GetRelativeTransform(BodyHead);
			UE_LOG(LogTemp, Log, TEXT("[DCC Sockets] %s headSocket fitted to the crown: %s (CJ's offset was %s)"), *Body->GetName(),
				*Local.GetLocation().ToCompactString(), *Sock.RelativeLocation.ToCompactString());
			Sock.RelativeLocation = Local.GetLocation();
			Sock.RelativeRotation = Local.Rotator();
		}

		/** Forged meshes carry no sockets of their own (the Python API cannot add them), so hang the four gear sockets
		 *  on first use, copied from CJ's mesh: same skeleton, same bone names. */
		void EnsureSockets(USkeletalMesh* Body)
		{
			static const TCHAR* Names[] = { TEXT("hand_rSocket"), TEXT("hand_lSocket"), TEXT("headSocket"), TEXT("spine_03Socket") };
			if (!Body || Body->FindSocket(TEXT("hand_rSocket")))
			{
				return;
			}
			const USkeletalMesh* Model = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/DCC/Characters/HockeyWings/SK_HockeyWings.SK_HockeyWings"));
			for (const TCHAR* Name : Names)
			{
				const USkeletalMeshSocket* From = Model ? Model->FindSocket(Name) : nullptr;
				if (!From || Body->FindSocket(Name))
				{
					continue;
				}
				USkeletalMeshSocket* Sock = NewObject<USkeletalMeshSocket>(Body);
				// A socket made at runtime on a mesh asset must be rooted (2026-12-04 crash, Scott and Kyle, loading and on the pose
				// bench): a packaged game loads some meshes into the never-collected "disregard for GC" pool, and the engine stops
				// the game if one of those points at an object that is not in the root set.
				Sock->AddToRoot();
				Sock->SocketName = From->SocketName;
				Sock->BoneName = From->BoneName;
				Sock->RelativeLocation = From->RelativeLocation;
				Sock->RelativeRotation = From->RelativeRotation;
				Sock->RelativeScale = From->RelativeScale;
				if (Sock->SocketName == TEXT("headSocket"))
				{
					FitToCrown(Model, Body, *Sock);
				}
#if WITH_EDITOR
				Body->AddSocket(Sock);
#else
				Body->GetMeshOnlySocketList().Add(Sock); // AddSocket is editor-only; a packaged game adds to the list itself
#endif
			}
#if !WITH_EDITOR
			// A packaged game finds sockets through a map built when the mesh loaded, so a socket only added to the list was
			// never found, and every piece of gear on the 2026-12 bodies hung at the feet (2026-12-07, Zoe: "all of vaughn's
			// equipment slots are like, on the ground"). The editor searches the list, which is why it looked fine there.
			Body->RebuildSocketMap();
#endif
		}

		// The five bodies on the shared skeleton (the same fitted meshes ApplyCrawlerLook uses).
		const TCHAR* BodyPath(int32 Index)
		{
			static const TCHAR* Paths[] = {
				TEXT("/Game/DCC/Characters/HockeyWings/SK_HockeyWings.SK_HockeyWings"),
				TEXT("/Game/DCC/Characters/OfficeAirplane/SK_OfficeAirplane_Rebound.SK_OfficeAirplane_Rebound"),
				TEXT("/Game/DCC/Characters/ArmsOut/SK_ArmsOut_Rebound.SK_ArmsOut_Rebound"),
				TEXT("/Game/DCC/Characters/DiceWinged/SK_DiceWinged_Rebound.SK_DiceWinged_Rebound"),
				TEXT("/Game/DCC/Characters/Vaughn/SK_Vaughn_Rebound.SK_Vaughn_Rebound"),
			};
			return Index >= PartyBodies ? ForgedPaths[FMath::Clamp(Index - PartyBodies, 0, ForgedBodies - 1)]
				: Paths[FMath::Clamp(Index, 0, int32(UE_ARRAY_COUNT(Paths)) - 1)];
		}

		// Per class: what they carry. An empty string is "nothing". Order is the basic classes.
		struct FKitList
		{
			const TCHAR* Main[3];
			const TCHAR* Off[2];
		};
		const FKitList& KitFor(int32 ClassIndex)
		{
			static const FKitList Kits[ClassCount] = {
				{ { TEXT("WallSword"), TEXT("FireAxe"), TEXT("TenderiserMallet") }, { TEXT("ServiceTray"), TEXT("") } },                          // Repo Driver
				{ { TEXT("CastIronSkillet"), TEXT("TenderiserMallet"), TEXT("CastIronSkillet") }, { TEXT("FeatureWallShield"), TEXT("ServiceTray") } }, // Ridge Hand
				{ { TEXT("FlareGunEmergency"), TEXT("SodaGun"), TEXT("FlareGunEmergency") }, { TEXT("ComplaintFolderOverstuffed"), TEXT("") } },   // Call Sign
				{ { TEXT("SodaGun"), TEXT("ChefsKnife"), TEXT("SodaGun") }, { TEXT("ComplaintFolderOverstuffed"), TEXT("") } },                  // Line Coach
				{ { TEXT("SecuritySidearm"), TEXT("ConfiscatedSMG"), TEXT("SecuritySidearm") }, { TEXT(""), TEXT("") } },                        // Mile Runner
				{ { TEXT("FireAxe"), TEXT("WallSword"), TEXT("FireAxe") }, { TEXT("ServiceTray"), TEXT("FeatureWallShield") } },                 // Gate Warden
				{ { TEXT("TenderiserMallet"), TEXT("ChefsKnife"), TEXT("CastIronSkillet") }, { TEXT(""), TEXT("") } },                           // Floor Walker
			};
			return Kits[FMath::Clamp(ClassIndex, 0, ClassCount - 1)];
		}
	}

	int32 Pack(int32 Seed, int32 ClassIndex)
	{
		return 1 + (Seed & 0xFFFFFF) * 8 + FMath::Clamp(ClassIndex, 0, ClassCount - 1);
	}

	void Unpack(int32 Code, int32& OutSeed, int32& OutClass)
	{
		const int32 Raw = FMath::Max(0, Code - 1);
		OutClass = Raw % 8;
		OutSeed = Raw / 8;
	}

	FLook Make(int32 Seed, int32 ClassIndex)
	{
		FRandomStream Rand(Seed * 7919 + 13);
		FLook Look;
		// Rivals are their own people (2026-11-29): a forged body, never one of the party's. The party's five stay in the
		// table only as the fallback when a forged body fails to load (see Apply).
		// Dealt, not drawn (2026-11-30, Zoe: "3-5 copies of each character... just 1 of each npc to be more believable"):
		// seeds a whole number of steps apart land on different bodies, so a crowd of up to 19 (the Mountain's seeds are
		// Index * 7919 + 17, and 7919 shares no factor with 19) has nobody twice. The draw is kept so the rest of the look
		// (height, hat, gear) stays what it was for every seed.
		const int32 Drawn = Rand.RandRange(0, ForgedBodies - 1);
		(void)Drawn;
		Look.Body = GForceBody >= 0 ? FMath::Clamp(GForceBody, 0, PartyBodies + ForgedBodies - 1) : PartyBodies + (Seed % ForgedBodies + ForgedBodies) % ForgedBodies;
		// Two dice each, so most people are near average and a few stand out.
		Look.Height = 0.86f + 0.14f * (Rand.FRand() + Rand.FRand());
		Look.Girth = 0.88f + 0.14f * (Rand.FRand() + Rand.FRand());

		// A wash over the body (the overlay multiplies, so it tints and darkens, never glows). A fifth are left natural.
		const bool bForged = Look.Body >= PartyBodies;
		if (bForged || Rand.FRand() < 0.2f)
		{
			// Forged bodies already differ (skin, hair, clothes) and a wash would turn their skin green.
			Look.Wash = FLinearColor::White;
		}
		else
		{
			const FLinearColor Hsv(Rand.FRand() * 360.0f, 0.40f + 0.40f * Rand.FRand(), 0.62f + 0.38f * Rand.FRand(), 1.0f);
			Look.Wash = Hsv.HSVToLinearRGB();
			Look.Wash.A = 1.0f;
		}

		static const TCHAR* Hats[] = { TEXT("PatioSunHat"), TEXT("DecorativeHardHat"), TEXT("SomeoneElsesBifocals"), TEXT("HistoricallyInaccurateHelm"),
			TEXT("NoiseCancellingHeadset"), TEXT("ChieftainsHelmRental"), TEXT("DecorativeHardHat") };
		static const TCHAR* Vests[] = { TEXT("HighVisibilitySafetyVest"), TEXT("GreaseApron"), TEXT("ManagersBlazer"), TEXT("BrandedFleeceVest"),
			TEXT("MonogrammedExecutiveFleece"), TEXT("HighVisibilitySafetyVest") };
		const FName Hat(Hats[Rand.RandRange(0, int32(UE_ARRAY_COUNT(Hats)) - 1)]);
		const FName Vest(Vests[Rand.RandRange(0, int32(UE_ARRAY_COUNT(Vests)) - 1)]);
		Look.Hat = Rand.FRand() < 0.7f ? Hat : NAME_None;
		Look.Vest = Rand.FRand() < 0.6f ? Vest : NAME_None;

		const FKitList& Kit = KitFor(ClassIndex);
		Look.MainHand = FName(Kit.Main[Rand.RandRange(0, 2)]);
		const TCHAR* Off = Kit.Off[Rand.RandRange(0, 1)];
		Look.OffHand = (Off && Off[0]) ? FName(Off) : NAME_None;
		return Look;
	}

	void Apply(ADCCCharacterBase* Who, int32 Code)
	{
		if (!Who || Code <= 0)
		{
			return;
		}
		int32 Seed = 0, Class = 0;
		Unpack(Code, Seed, Class);
		const FLook Look = Make(Seed, Class);

		if (USkeletalMeshComponent* Mesh = Who->GetMesh())
		{
			USkeletalMesh* Body = LoadObject<USkeletalMesh>(nullptr, BodyPath(Look.Body));
			if (Body && Mesh->GetSkeletalMeshAsset() != Body)
			{
				EnsureSockets(Body);
				Mesh->SetSkeletalMesh(Body, /*bReinitPose=*/true);
				DCCRetarget::EnsureForMesh(Mesh);
				Who->RestartLoopAnimation();
				if (Who->Equipment)
				{
					Who->Equipment->RefreshAttachments(); // sockets belong to a mesh
				}
			}
			Mesh->SetRelativeScale3D(FVector(Look.Girth, Look.Girth, Look.Height));
		}
		// The wash goes on every machine; the arena's own shade only fills an empty overlay slot, so this is kept.
		DCCCreatureLook::Tint(Who, Look.Wash, FLinearColor::White, 0.3f);

		if (Who->HasAuthority() && Who->Equipment)
		{
			const FName Gear[4] = { Look.MainHand, Look.OffHand, Look.Hat, Look.Vest };
			for (const FName& Id : Gear)
			{
				if (!Id.IsNone())
				{
					Who->Equipment->Equip(Id);
				}
			}
		}
	}

	USkeletalMesh* LoadBody(int32 BodyIndex)
	{
		USkeletalMesh* Body = LoadObject<USkeletalMesh>(nullptr, BodyPath(BodyIndex));
		EnsureSockets(Body);
		return Body;
	}

	FString NameFor(int32 Seed)
	{
		static const TCHAR* First[] = { TEXT("Ash"), TEXT("Bea"), TEXT("Cormac"), TEXT("Dale"), TEXT("Edda"), TEXT("Finn"), TEXT("Gus"), TEXT("Hattie"),
			TEXT("Ines"), TEXT("Jory"), TEXT("Kit"), TEXT("Lorne"), TEXT("Mabel"), TEXT("Nell"), TEXT("Orrin"), TEXT("Pim"), TEXT("Quill"), TEXT("Rudy"),
			TEXT("Sidra"), TEXT("Tobin"), TEXT("Una"), TEXT("Vic"), TEXT("Wick"), TEXT("Xan"), TEXT("Yara"), TEXT("Zeb"), TEXT("Birdie"), TEXT("Cleo"),
			TEXT("Dex"), TEXT("Ezra"), TEXT("Flo"), TEXT("Grit"), TEXT("Hank"), TEXT("Ivy"), TEXT("Jude"), TEXT("Kasey"), TEXT("Lou"), TEXT("Mona"),
			TEXT("Ned"), TEXT("Opal"), TEXT("Pike"), TEXT("Rae"), TEXT("Sully"), TEXT("Tam"), TEXT("Uri"), TEXT("Val"), TEXT("Wes"), TEXT("Yuri") };
		static const TCHAR* Nick[] = { TEXT(""), TEXT(""), TEXT(""), TEXT(""), TEXT(" the Late"), TEXT(" Two-Boots"), TEXT(" from Accounting"),
			TEXT(" Never-Sleeps"), TEXT(" the Younger"), TEXT(" Nine-Lives"), TEXT(" Big Hat"), TEXT(" of Aurora") };
		FRandomStream Rand(Seed * 104729 + 7);
		const int32 F = Rand.RandRange(0, int32(UE_ARRAY_COUNT(First)) - 1);
		const int32 N = Rand.RandRange(0, int32(UE_ARRAY_COUNT(Nick)) - 1);
		return FString(First[F]) + Nick[N];
	}

	int32 ClassForRole(int32 Role, int32 Seed)
	{
		FRandomStream Rand(Seed * 31 + 5);
		if (Role == 1)
		{
			return 3; // a rope is a Line Coach's job
		}
		if (Role == 2)
		{
			return Rand.FRand() < 0.5f ? 0 : 5; // shovers: Repo Driver or Gate Warden
		}
		static const int32 Climbers[] = { 1, 2, 4, 6, 1, 4 };
		return Climbers[Rand.RandRange(0, int32(UE_ARRAY_COUNT(Climbers)) - 1)];
	}
}


void DCCRivalLook::EnsureGearSockets(USkeletalMesh* Body)
{
	EnsureSockets(Body);
}

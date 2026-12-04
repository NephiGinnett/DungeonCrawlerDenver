#pragma once

#include "CoreMinimal.h"

class ADCCCharacterBase;
class USkeletalMesh;

/**
 * Procedural crawler looks (2026-11-29). A rival crawler is not an asset, it is a number.
 *
 * One int32 code (a seed and a class) rebuilds the same person on every machine: which of the five crawler bodies,
 * how tall and broad, a colour wash over the whole body, a hat, a vest, a weapon and an off-hand that suit the class.
 * Only the code replicates. That is what makes hundreds of them cheap: no per-rival asset, no per-rival network state,
 * and a new variety is a new line in a table here, not a new import.
 *
 * Body, size and colour are drawn on every machine from the code. Gear goes through the ordinary equipment component
 * (authority only; equipment replicates), so it hangs from the same sockets and bench nudges as anyone's gear and
 * counts in their stats, which is how a "tank" rival is actually a little tankier.
 */
namespace DCCRivalLook
{
	constexpr int32 ClassCount = 7; // the basic classes, in DCCBasicClasses::All() order

	struct FLook
	{
		int32 Body = 0;                          // index into the five shared-skeleton bodies
		float Height = 1.0f;                     // mesh scale, Z
		float Girth = 1.0f;                      // mesh scale, X and Y
		FLinearColor Wash = FLinearColor::White; // the multiplier laid over the body
		FName Hat, Vest, MainHand, OffHand;      // DT_DCCEquipment ids, none for empty
	};

	/** 0 means "no look". */
	int32 Pack(int32 Seed, int32 ClassIndex);
	void Unpack(int32 Code, int32& OutSeed, int32& OutClass);

	/** Deterministic: the same seed and class give the same look everywhere. */
	FLook Make(int32 Seed, int32 ClassIndex);

	/** Dress this character. Visuals on every machine; gear only where there is authority. Safe to call twice. */
	void Apply(ADCCCharacterBase* Who, int32 Code);

	/** The mesh for a body index (0-4 the party's five, then the forged crowd), with its gear sockets. Null if it will not load. */
	USkeletalMesh* LoadBody(int32 BodyIndex);

	/** Hang the four gear sockets (hands, head, back) on a forged body that has none, copied from CJ's. Safe to call twice. */
	void EnsureGearSockets(USkeletalMesh* Body);

	/** A first name for a seed, with an occasional nickname. For rivals nobody wrote by hand. */
	FString NameFor(int32 Seed);

	/** A class that fits a rival's job on the rock (0 climber, 1 rope, 2 shover), varied by seed. */
	int32 ClassForRole(int32 Role, int32 Seed);
}

// Hiss's head (2026-12-06, Zoe: "less head bob, with occasional eye contact with the camera"). His talk clip nods hard and
// often. This runs after his pose is final each frame (the same hook the bench's bone nudges use): it smooths the head and
// neck so the quick nods shrink to a gentle sway, and every several seconds he turns his head to look into the camera for
// a beat. Purely local and cosmetic: every machine looks at its own camera.
#pragma once

#include "CoreMinimal.h"

class USkeletalMeshComponent;

namespace DCCHissHead
{
	/** Once per mesh; safe to call again. */
	void Attach(USkeletalMeshComponent* Mesh);
}

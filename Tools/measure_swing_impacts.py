"""When does each attack clip actually connect? (2026-12-06, Zoe: "damage appears automatically, and then my swing goes
through 1-2 seconds later".)

For every clip DCCAttackStyle plays, samples the right hand's position in component space every 1/60 s and reports:
  length      the clip's play length (s)
  peak        when the hand moves fastest (the strike), as a fraction of the clip
  wind        when the hand first starts moving with purpose (a quarter of peak speed), as a fraction
The numbers go into DCCAttackStyle::Timing(). Run with the editor CLOSED:

  "D:/UE/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "<project>.uproject" -run=pythonscript
      -script="<abs>/Tools/measure_swing_impacts.py" -unattended -nosplash -nullrhi

Writes Saved/swing_impacts.json and logs one [DCC Swing] line per clip.
"""
import json
import os

import unreal

CLIPS = {
    "Stab": "/Game/DCC/Characters/Shared/AnimsFixed/A_DCC_Stab",
    "Slash": "/Game/DCC/Characters/Shared/AnimsFixed/A_DCC_Slash",
    "Overhead": "/Game/DCC/Characters/Shared/AnimsFixed/A_DCC_Overhead",
    "Blunt": "/Game/DCC/Characters/Shared/AnimsFixed/A_DCC_Blunt",
    "Punch": "/Game/DCC/Characters/Shared/AnimsFixed/A_DCC_OA_BoxingWarmup",
    "Shoot": "/Game/DCC/Characters/Shared/AnimsFixed/A_DCC_AO_ArcheryShot",
    "Charged": "/Game/DCC/Characters/Shared/AnimsFixed/A_DCC_DW_ChargedSlash",
    "Alert": "/Game/DCC/Characters/Shared/AnimsFixed/A_DCC_OA_Alert",
    "SNSIdle": "/Game/DCC/Characters/Shared/AnimsFixed/A_DCC_SNS_Idle",
}
# The 24-bone crawler rig, root to right hand.
CHAIN = ["Hips", "Spine", "Spine01", "Spine02", "RightShoulder", "RightArm", "RightForeArm", "RightHand"]
STEP = 1.0 / 60.0


def hand_at(anim, t):
    poses = unreal.AnimationLibrary.get_bone_poses_for_time(anim, CHAIN, t, False)
    xf = unreal.Transform()
    for local in poses:
        xf = local.multiply(xf)  # child * parent = child in parent's space
    return xf.translation


def main():
    out = {}
    for name, path in CLIPS.items():
        anim = unreal.load_asset(path)
        if not anim:
            unreal.log_warning("[DCC Swing] %s: no clip at %s" % (name, path))
            continue
        length = anim.get_play_length()
        samples = []
        t = 0.0
        while t <= length + 1e-4:
            try:
                samples.append((t, hand_at(anim, t)))
            except Exception as error:  # a bone missing from this clip
                unreal.log_warning("[DCC Swing] %s: %s" % (name, error))
                break
            t += STEP
        speeds = []
        for i in range(1, len(samples)):
            (t0, p0), (t1, p1) = samples[i - 1], samples[i]
            speeds.append((t1, (p1 - p0).length() / (t1 - t0)))
        if not speeds:
            continue
        peak_t, peak_v = max(speeds, key=lambda s: s[1])
        wind_t = next((s[0] for s in speeds if s[1] >= peak_v * 0.25), 0.0)
        out[name] = {"length": round(length, 3), "peak": round(peak_t / length, 3), "wind": round(wind_t / length, 3),
                     "peak_s": round(peak_t, 3), "peak_speed": round(peak_v, 1)}
        unreal.log("[DCC Swing] %s length %.2f s  strike at %.2f s (%.0f%%)  hand starts at %.2f s" % (
            name, length, peak_t, 100.0 * peak_t / length, wind_t))
    dest = os.path.join(unreal.Paths.project_saved_dir(), "swing_impacts.json")
    with open(dest, "w") as f:
        json.dump(out, f, indent=2)
    unreal.log("[DCC Swing] wrote %s" % dest)


main()

# Checks a rig made by Tools/make_control_rig.py: rest, foot IK, a crouch, and a backwards-solve round trip.
# Run like make_control_rig.py (a commandlet, editor closed). Edit the asset path below for another body.
import unreal
W = unreal.log_warning
bp = unreal.load_asset("/Game/DCC/Characters/Hiss/Rigged/CR_HissCranson")
rig = bp.create_control_rig()
H = rig.get_hierarchy()
B = lambda n: unreal.RigElementKey(type=unreal.RigElementType.BONE, name=n)
C = lambda n: unreal.RigElementKey(type=unreal.RigElementType.CONTROL, name=n)
FWD, INV = "Forwards Solve", "Backwards Solve"
rig.request_init()
rig.execute_event(FWD)
bones = [str(k.name) for k in H.get_bones()]
rest = {n: H.get_global_transform(B(n), True).translation for n in bones}
bone = lambda n: H.get_global_transform(B(n), False).translation
drift = lambda ref: max((ref[n] - bone(n)).length() for n in bones)
W(f"[cr_test] at rest, worst bone drift {drift(rest):.3f} cm")

def setv(name, et):
    H.set_control_value(C(name), unreal.RigHierarchy.make_control_value_from_euler_transform(et), unreal.RigControlValueType.CURRENT)

def fmt(v):
    return f"({v.x:.1f}, {v.y:.1f}, {v.z:.1f})"

setv("LeftFoot_ik", unreal.EulerTransform(location=unreal.Vector(0, 0, 30)))
rig.execute_event(FWD)
W(f"[cr_test] IK: LeftFoot_ik up 30 -> foot moved {fmt(bone('LeftFoot') - rest['LeftFoot'])}, knee moved {(bone('LeftLeg') - rest['LeftLeg']).length():.1f} cm")
setv("LeftFoot_ik", unreal.EulerTransform())

setv("Hips_ctrl", unreal.EulerTransform(location=unreal.Vector(0, 0, -20)))
rig.execute_event(FWD)
W(f"[cr_test] crouch: Hips_ctrl down 20 -> hips moved {fmt(bone('Hips') - rest['Hips'])}, feet moved {(bone('LeftFoot') - rest['LeftFoot']).length():.2f} / {(bone('RightFoot') - rest['RightFoot']).length():.2f} cm, head moved {fmt(bone('Head') - rest['Head'])}")

# A pose: crouched, left arm raised, head turned, right foot stepped out. Then the backwards solve must recover it.
setv("LeftArm_ctrl", unreal.EulerTransform(rotation=unreal.Rotator(20, 10, 60)))
setv("Head_ctrl", unreal.EulerTransform(rotation=unreal.Rotator(0, 0, 25)))
setv("RightFoot_ik", unreal.EulerTransform(location=unreal.Vector(15, -10, 8), rotation=unreal.Rotator(0, 0, 20)))
rig.execute_event(FWD)
posed = {n: H.get_global_transform(B(n), False) for n in bones}
for c in [str(k.name) for k in H.get_controls()]:
    if not c.endswith("_ik") and not c.endswith("_pole") and c.endswith("_ctrl"):
        setv(c, unreal.EulerTransform())
setv("RightFoot_ik", unreal.EulerTransform())
for n in bones:
    H.set_global_transform(B(n), posed[n], False, False)
rig.execute_event(INV)
for n in bones:  # scramble the bones so only the controls carry the pose
    H.set_global_transform(B(n), H.get_global_transform(B(n), True), False, False)
rig.execute_event(FWD)
W(f"[cr_test] backwards solve round trip: worst bone drift {drift({n: posed[n].translation for n in bones}):.3f} cm")

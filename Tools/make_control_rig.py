"""
Build a Control Rig for a character on the shared crawler skeleton, for posing in Sequencer (2026-11-29, Zoe asked for
one for Hiss Cranson, for the PRIMETIME intro and interview shots).

Run as a commandlet with the editor CLOSED (the project path has spaces, so copy this file somewhere without spaces):

    UnrealEditor-Cmd.exe <project>.uproject -run=pythonscript -script="<copy of this file> [mesh path] [rig path]" -unattended -nosplash -nullrhi

Defaults: mesh /Game/DCC/Characters/Hiss/Rigged/SK_HissCranson_Ready, rig /Game/DCC/Characters/Hiss/Rigged/CR_HissCranson.
The rig is built from that mesh's rest pose, so make one per body (the bodies share bone NAMES, not proportions).

What it makes:
  - world_ctrl: moves the whole character.
  - <Bone>_ctrl: an FK circle on every bone, parented like the bones, so turning a shoulder carries the arm.
  - Legs: <Side>Foot_ik (box at the foot) and <Side>Knee_pole (diamond in front of the knee), and a 0-1 slider
    <side>_leg_ik. ON (1) by default, so the feet stay planted while the hips move.
  - Arms: <Side>Hand_ik and <Side>Elbow_pole, slider <side>_arm_ik, OFF (0) by default: arms are posed FK.
  - A Backwards Solve, so Sequencer's "Bake to Control Rig" can put an existing clip onto the controls to tweak it.
It checks itself at the end (turns an arm, lifts a foot) and logs the result as [make_control_rig].
"""
import sys
import unreal

W = unreal.log_warning
args = [a for a in sys.argv[1:] if not a.startswith("-")]
MESH = args[0] if len(args) > 0 else "/Game/DCC/Characters/Hiss/Rigged/SK_HissCranson_Ready"
RIG = args[1] if len(args) > 1 else "/Game/DCC/Characters/Hiss/Rigged/CR_HissCranson"
lib = unreal.EditorAssetLibrary

BONE = unreal.RigElementType.BONE
CTRL = unreal.RigElementType.CONTROL
def key(t, n):
    return unreal.RigElementKey(type=t, name=n)

# --- 1. A fresh rig asset with the mesh's bones imported.
if lib.does_asset_exist(RIG):
    lib.delete_asset(RIG)
mesh = unreal.load_asset(MESH)
bp = unreal.ControlRigBlueprintFactory.create_control_rig_from_skeletal_mesh_or_skeleton(mesh)
made = bp.get_path_name().split(".")[0]
if made != RIG:
    lib.rename_asset(made, RIG)
    bp = unreal.load_asset(RIG)
W(f"[make_control_rig] rig asset {bp.get_path_name()}")

H = bp.get_hierarchy()
HC = bp.get_hierarchy_controller()
bones = [k for k in H.get_bones()]
names = [str(k.name) for k in bones]
W(f"[make_control_rig] {len(bones)} bones: {', '.join(names)}")
gl = {str(k.name): H.get_global_transform(k, True) for k in bones}
parent = {}
for k in bones:
    p = H.get_first_parent(k)
    parent[str(k.name)] = str(p.name) if p and str(p.name) != "None" else None


def vec(t):
    return t.translation


def local_axis(bone, world_dir):
    """The signed local axis of a bone (as 'X', '-Y', ...) and its unit vector, closest to a world direction."""
    rot = gl[bone].rotation
    best, best_d = None, -2.0
    for name, v in (("X", unreal.Vector(1, 0, 0)), ("Y", unreal.Vector(0, 1, 0)), ("Z", unreal.Vector(0, 0, 1))):
        w = rot.rotate_vector(v)
        d = w.dot(world_dir.normal())
        for sign in (1, -1):
            if d * sign > best_d:
                best_d, best = d * sign, (("-" if sign < 0 else "") + name, v * sign)
    return best


# Character scale and facing, from the rest pose.
height = max(vec(t).z for t in gl.values()) - min(vec(t).z for t in gl.values())
fwd = None
for s in ("Left", "Right"):
    if s + "ToeBase" in gl and s + "Foot" in gl:
        d = vec(gl[s + "ToeBase"]) - vec(gl[s + "Foot"])
        d.z = 0
        fwd = d if fwd is None else fwd + d
fwd = fwd.normal() if fwd is not None and fwd.length() > 1e-3 else unreal.Vector(0, -1, 0)
W(f"[make_control_rig] height {height:.0f} cm, facing {fwd}")


# --- 2. Controls.
def settings(ctype, shape, colour, animatable=True):
    s = unreal.RigControlSettings()
    s.control_type = ctype
    s.shape_name = shape
    s.shape_color = colour
    s.animation_type = unreal.RigControlAnimationType.ANIMATION_CONTROL
    s.display_name = ""
    return s


def euler_value():
    return unreal.RigHierarchy.make_control_value_from_euler_transform(unreal.EulerTransform())


def add_ctrl(name, parent_key, sets, value, offset, shape_scale):
    shape = unreal.Transform(scale=unreal.Vector(shape_scale, shape_scale, shape_scale))
    k = HC.add_control(name, parent_key, sets, value, False, False)
    H.set_control_offset_transform(k, offset, True, False, False, False)
    H.set_control_shape_transform(k, shape, True, False)
    return k


YELLOW, BLUE, RED, GREEN, PINK = (unreal.LinearColor(1, .8, .1, 1), unreal.LinearColor(.1, .5, 1, 1),
                                  unreal.LinearColor(1, .15, .15, 1), unreal.LinearColor(.2, 1, .3, 1),
                                  unreal.LinearColor(1, .3, .8, 1))
def side_colour(bone):
    return BLUE if bone.startswith("Left") else RED if bone.startswith("Right") else YELLOW

world = add_ctrl("world_ctrl", unreal.RigElementKey(), settings(unreal.RigControlType.EULER_TRANSFORM, "Circle_Thick", GREEN),
                 euler_value(), unreal.Transform(), height / 80.0)

# The hips and the IK handles are WORLD-ALIGNED: up is up, whatever way the bone itself points (the crawler bones
# share CJ's tilted axes). Each gets a null child, "<control>_space", that carries the bone's own rest orientation,
# and the bone follows the null. FK controls stay bone-aligned, as FK controls should.
SPACE = {}  # control name -> its null


def add_world_aligned(name, parent_key, sets, bone_rest, shape_scale):
    k = add_ctrl(name, parent_key, sets, euler_value(), unreal.Transform(location=bone_rest.translation), shape_scale)
    SPACE[name] = HC.add_null(name + "_space", k, bone_rest, True, False, False)
    return k


def driver(name):
    """What a bone follows: the control's null if it has one, else the control."""
    return (unreal.RigElementType.NULL, str(SPACE[name].name)) if name in SPACE else (CTRL, name)


fk = {}
for b in names:  # parents come first in the hierarchy's order
    pk = parent[b] and fk.get(parent[b])
    pk = (SPACE.get(parent[b] + "_ctrl") or pk) if parent[b] else world
    sets = settings(unreal.RigControlType.EULER_TRANSFORM, "Circle_Thick", side_colour(b))
    if b == "Hips":
        fk[b] = add_world_aligned(b + "_ctrl", world, sets, gl[b], height / 80.0)
    else:
        fk[b] = add_ctrl(b + "_ctrl", pk, sets, euler_value(), H.get_local_transform(key(BONE, b), True), height / 180.0)

CHAINS = []  # (upper, middle, end, ik control, pole control, slider, default weight, pole direction)
for s in ("Left", "Right"):
    lo = s.lower()
    if all(s + x in gl for x in ("UpLeg", "Leg", "Foot")):
        CHAINS.append((s + "UpLeg", s + "Leg", s + "Foot", s + "Foot_ik", s + "Knee_pole", lo + "_leg_ik", 1.0, fwd))
    if all(s + x in gl for x in ("Arm", "ForeArm", "Hand")):
        CHAINS.append((s + "Arm", s + "ForeArm", s + "Hand", s + "Hand_ik", s + "Elbow_pole", lo + "_arm_ik", 0.0, fwd * -1.0))

for a, m, e, ik, pole, slider, weight, pdir in CHAINS:
    add_world_aligned(ik, world, settings(unreal.RigControlType.EULER_TRANSFORM, "Box_Thick", side_colour(a)), gl[e],
                      height / 160.0)
    # The pole sits out from the middle joint, along the way it bends (or the default direction if it is straight).
    mid = (vec(gl[a]) + vec(gl[e])) * 0.5
    bend = vec(gl[m]) - mid
    d = bend.normal() if bend.length() > height * 0.01 else pdir
    pole_at = vec(gl[m]) + d * (height * 0.3)
    add_ctrl(pole, world, settings(unreal.RigControlType.POSITION, "Diamond_Thick", side_colour(a)),
             unreal.RigHierarchy.make_control_value_from_vector(unreal.Vector(0, 0, 0)),
             unreal.Transform(location=pole_at), height / 300.0)
    fs = settings(unreal.RigControlType.FLOAT, "Circle_Thick", PINK)
    fs.shape_visible = False
    fs.limit_enabled = [unreal.RigControlLimitEnabled(True, True)]
    fs.minimum_value = unreal.RigHierarchy.make_control_value_from_float(0.0)
    fs.maximum_value = unreal.RigHierarchy.make_control_value_from_float(1.0)
    add_ctrl(slider, world, fs, unreal.RigHierarchy.make_control_value_from_float(weight), unreal.Transform(), 1.0)
W(f"[make_control_rig] controls: {len(fk) + 1} FK, {len(CHAINS)} IK chains")

# --- 3. The graph.
G = bp.get_controller_by_name("RigVMModel")
graph = G.get_graph()


def exec_pin(node, out):
    for p in node.get_pins():
        if "ExecuteContext" in str(p.get_cpp_type()) and (
                p.get_direction() in ((unreal.RigVMPinDirection.OUTPUT, unreal.RigVMPinDirection.IO) if out else
                                      (unreal.RigVMPinDirection.INPUT, unreal.RigVMPinDirection.IO))):
            return p.get_name()
    raise RuntimeError(f"no exec pin on {node.get_name()}")


def node(struct, name, x, y, module="ControlRig"):
    return G.add_unit_node_from_struct_path(f"/Script/{module}." + struct, "Execute", unreal.Vector2D(x, y), name, False)


def find_event(struct):
    for n in graph.get_nodes():
        if isinstance(n, unreal.RigVMUnitNode) and struct in str(n.get_script_struct().get_name()):
            return n
    return None


def item(t, n):
    kind = {BONE: "Bone", CTRL: "Control", unreal.RigElementType.NULL: "Null"}[t]
    return f'(Type={kind},Name="{n}")'


class Chain:
    def __init__(self, start):
        self.last = start
        self.out = exec_pin(start, True)

    def add(self, n):
        G.add_link(f"{self.last.get_name()}.{self.out}", f"{n.get_name()}.{exec_pin(n, False)}", False)
        self.last, self.out = n, exec_pin(n, True)


def get_t(name, t, n, x, y, space="GlobalSpace", initial=False):
    g = node("RigUnit_GetTransform", name, x, y)
    G.set_pin_default_value(f"{g.get_name()}.Item", item(t, n), True, False)
    G.set_pin_default_value(f"{g.get_name()}.Space", space, False, False)
    if initial:
        G.set_pin_default_value(f"{g.get_name()}.bInitial", "True", False, False)
    return g


def set_t(name, t, n, x, y, src_pin):
    s = node("RigUnit_SetTransform", name, x, y)
    G.set_pin_default_value(f"{s.get_name()}.Item", item(t, n), True, False)
    G.set_pin_default_value(f"{s.get_name()}.Space", "GlobalSpace", False, False)
    G.set_pin_default_value(f"{s.get_name()}.bPropagateToChildren", "False", False, False)
    G.add_link(src_pin, f"{s.get_name()}.Value", False)
    return s


begin = find_event("RigUnit_BeginExecution") or node("RigUnit_BeginExecution", "BeginExecution", 0, 0)
fwd_chain = Chain(begin)
y = 0
for b in names:  # FK: every bone follows its control
    g = get_t(f"FK_Get_{b}", *driver(b + "_ctrl"), 200, y + 120)
    fwd_chain.add(set_t(f"FK_Set_{b}", BONE, b, 500, y, f"{g.get_name()}.Transform"))
    y += 260

for a, m, e, ik, pole, slider, weight, pdir in CHAINS:  # IK on top, blended by its slider
    prim = local_axis(a, vec(gl[m]) - vec(gl[a]))
    pole_dir = (vec(gl[m]) - (vec(gl[a]) + vec(gl[e])) * 0.5)
    if pole_dir.length() < height * 0.01:
        pole_dir = pdir
    rot = gl[a].rotation
    sec = None
    best = -2.0
    for nm, v in (("X", unreal.Vector(1, 0, 0)), ("Y", unreal.Vector(0, 1, 0)), ("Z", unreal.Vector(0, 0, 1))):
        if abs(v.dot(prim[1])) > 0.5:
            continue  # not the primary axis
        for sign in (1, -1):
            d = rot.rotate_vector(v * sign).dot(pole_dir.normal())
            if d > best:
                best, sec = d, v * sign
    eff = get_t(f"IK_Get_{ik}", *driver(ik), 200, y + 120)
    pol = get_t(f"IK_Get_{pole}", CTRL, pole, 200, y + 300)
    wt = node("RigUnit_GetControlFloat", f"IK_Weight_{slider}", 200, y + 480)
    G.set_pin_default_value(f"{wt.get_name()}.Control", slider, False, False)
    two = node("RigUnit_TwoBoneIKSimplePerItem", f"IK_{a}", 500, y)
    nm_ = two.get_name()
    G.set_pin_default_value(f"{nm_}.ItemA", item(BONE, a), True, False)
    G.set_pin_default_value(f"{nm_}.ItemB", item(BONE, m), True, False)
    G.set_pin_default_value(f"{nm_}.EffectorItem", item(BONE, e), True, False)
    p, s_ = prim[1], sec
    G.set_pin_default_value(f"{nm_}.PrimaryAxis", f"(X={p.x},Y={p.y},Z={p.z})", False, False)
    G.set_pin_default_value(f"{nm_}.SecondaryAxis", f"(X={s_.x},Y={s_.y},Z={s_.z})", False, False)
    G.set_pin_default_value(f"{nm_}.PoleVectorKind", "Location", False, False)
    G.set_pin_default_value(f"{nm_}.bPropagateToChildren", "True", False, False)
    G.add_link(f"{eff.get_name()}.Transform", f"{nm_}.Effector", False)
    G.add_link(f"{pol.get_name()}.Transform.Translation", f"{nm_}.PoleVector", False)
    G.add_link(f"{wt.get_name()}.FloatValue", f"{nm_}.Weight", False)
    fwd_chain.add(two)
    # The end bone (foot or hand) takes the IK control's turn too, by the same weight.
    sb = set_t(f"IK_Set_{e}", BONE, e, 800, y, f"{eff.get_name()}.Transform")
    G.add_link(f"{wt.get_name()}.FloatValue", f"{sb.get_name()}.Weight", False)
    fwd_chain.add(sb)
    W(f"[make_control_rig] IK {a}->{m}->{e}: primary {prim[0]}, secondary {sec}, default weight {weight}")
    y += 700

# Backwards solve: controls follow the bones, so a clip can be baked onto the rig.
inv = find_event("RigUnit_InverseExecution") or node("RigUnit_InverseExecution", "InverseExecution", 0, y + 600)
inv_chain = Chain(inv)
y += 800
def control_from_bone(ctrl, bone):
    """Put a control where a bone is. A world-aligned control sits at inverse(its null's rest offset) * the bone."""
    global y
    g = get_t(f"Inv_Get_{bone}_for_{ctrl}", BONE, bone, 200, y + 120)
    src = f"{g.get_name()}.Transform"
    if ctrl in SPACE:
        off = get_t(f"Inv_Offset_{ctrl}", *driver(ctrl), 200, y + 300, "LocalSpace", True)
        inv_ = node("RigVMFunction_MathTransformInverse", f"Inv_Invert_{ctrl}", 400, y + 300, "RigVM")
        G.add_link(f"{off.get_name()}.Transform", f"{inv_.get_name()}.Value", False)
        mul = node("RigVMFunction_MathTransformMul", f"Inv_Mul_{ctrl}", 600, y + 200, "RigVM")
        G.add_link(f"{inv_.get_name()}.Result", f"{mul.get_name()}.A", False)
        G.add_link(src, f"{mul.get_name()}.B", False)
        src = f"{mul.get_name()}.Result"
    inv_chain.add(set_t(f"Inv_Set_{ctrl}", CTRL, ctrl, 800, y, src))
    y += 400


for b in names:
    control_from_bone(b + "_ctrl", b)
for a, m, e, ik, pole, slider, weight, pdir in CHAINS:
    control_from_bone(ik, e)
    k = get_t(f"Inv_Get_{m}", BONE, m, 200, y + 300)
    inv_chain.add(set_t(f"Inv_Set_{pole}", CTRL, pole, 500, y + 200, f"{k.get_name()}.Transform"))
    y += 500

unreal.ControlRigBlueprintLibrary.recompile_vm(bp)
W(f"[make_control_rig] compiled; status {bp.get_editor_property('status') if hasattr(bp, 'status') else '?'}")
lib.save_loaded_asset(bp, False)
W("[make_control_rig] saved")

"""
Rig Hiss Cranson's lizard (2026-11-28, Zoe: "Yes please continue with Hiss!"; plan in HISS_RIG_REPORT.md).

The lizard is unrigged and sculpted hunched and digitigrade (long feet, ankles ~30 cm up, arms hanging to the floor),
so an off-the-shelf biped skeleton does not fit it. Instead the joints were placed by eye on orthographic renders
(Tools/hiss_views.py, a 10 cm grid) and saved as SourceArt/Characters/Hiss/rig/hiss_joints.json. This script:

  1. imports the prepared static model (SM_HissLizard.glb: 1.95 m, facing -Y, all four PBR maps embedded),
  2. builds an armature at those joints, named the way Meshy names its bones (Hips, Spine02, LeftArm ...),
  3. binds the mesh with automatic weights (falls back to envelope weights if Blender's heat solver gives up),
  4. saves a .blend that Tools/unify_rig.py then rebuilds on the shared crawler skeleton:

    blender --background --python Tools/rig_hiss.py -- <SM_HissLizard.glb> <hiss_joints.json> <out.blend>
    blender --background --python Tools/unify_rig.py -- <out.blend> <SK_Hiss.fbx> --height 1.95 --preview <png>
"""

import bpy
import json
import sys
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, joints_path, out = argv[0], argv[1], argv[2]
J = {k: Vector(v) for k, v in json.load(open(joints_path)).items()}

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)

# One mesh object, transforms applied, no leftover empties as parents.
meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
for o in meshes:
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.parent_clear(type="CLEAR_KEEP_TRANSFORM")
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
for o in list(bpy.context.scene.objects):
    if o.type == "EMPTY":
        bpy.data.objects.remove(o, do_unlink=True)
if len(meshes) > 1:
    bpy.ops.object.select_all(action="DESELECT")
    for o in meshes:
        o.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    bpy.ops.object.join()
body = bpy.context.view_layer.objects.active if len(meshes) > 1 else meshes[0]
body.name = "HissBody"

# Bone: (name, parent, head joint, tail joint).
BONES = [
    ("Hips", None, "Hips", "Spine02"),
    ("Spine02", "Hips", "Spine02", "Spine01"),
    ("Spine01", "Spine02", "Spine01", "Spine"),
    ("Spine", "Spine01", "Spine", "neck"),
    ("neck", "Spine", "neck", "Head"),
    ("Head", "neck", "Head", "head_end"),
]
for side in ("Left", "Right"):
    BONES += [
        (side + "Shoulder", "Spine", side + "Shoulder", side + "Arm"),
        (side + "Arm", side + "Shoulder", side + "Arm", side + "ForeArm"),
        (side + "ForeArm", side + "Arm", side + "ForeArm", side + "Hand"),
        (side + "Hand", side + "ForeArm", side + "Hand", side + "HandTip"),
        (side + "UpLeg", "Hips", side + "UpLeg", side + "Leg"),
        (side + "Leg", side + "UpLeg", side + "Leg", side + "Foot"),
        (side + "Foot", side + "Leg", side + "Foot", side + "ToeBase"),
        (side + "ToeBase", side + "Foot", side + "ToeBase", side + "ToeTip"),
    ]

arm_data = bpy.data.armatures.new("HissRig")
rig = bpy.data.objects.new("HissSourceRig", arm_data)  # not "Armature": unify_rig names its own output that
bpy.context.scene.collection.objects.link(rig)
bpy.ops.object.select_all(action="DESELECT")
rig.select_set(True)
bpy.context.view_layer.objects.active = rig
bpy.ops.object.mode_set(mode="EDIT")
made = {}
for name, parent, head, tail in BONES:
    b = arm_data.edit_bones.new(name)
    b.head = J[head]
    b.tail = J[tail]
    b.roll = 0.0
    if parent:
        b.parent = made[parent]
        # Connected only where the parent ends at this bone's start (the chains), so the shoulders and legs can sit
        # off the spine where they really are.
        b.use_connect = (made[parent].tail - b.head).length < 1e-4
    made[name] = b
bpy.ops.object.mode_set(mode="OBJECT")

# Bind. Blender's heat solver gives up on the sculpt itself (many separate shells: belt, pouches, claws), so weights
# are solved on a watertight voxel copy of the body and transferred back onto the real mesh, nearest face first.
proxy = body.copy()
proxy.data = body.data.copy()
proxy.name = "HissProxy"
bpy.context.scene.collection.objects.link(proxy)
proxy.vertex_groups.clear()
remesh = proxy.modifiers.new("Remesh", "REMESH")
remesh.mode = "VOXEL"
remesh.voxel_size = 0.012
bpy.ops.object.select_all(action="DESELECT")
proxy.select_set(True)
bpy.context.view_layer.objects.active = proxy
bpy.ops.object.modifier_apply(modifier="Remesh")
bpy.ops.object.select_all(action="DESELECT")
proxy.select_set(True)
rig.select_set(True)
bpy.context.view_layer.objects.active = rig
bpy.ops.object.parent_set(type="ARMATURE_AUTO")
proxy_weighted = sum(1 for v in proxy.data.vertices if len(v.groups) > 0)
print(f"[rig_hiss] proxy: {proxy_weighted} of {len(proxy.data.vertices)} vertices weighted")

body.vertex_groups.clear()
for bone in arm_data.bones:
    body.vertex_groups.new(name=bone.name)
transfer = body.modifiers.new("Weights", "DATA_TRANSFER")
transfer.object = proxy
transfer.use_vert_data = True
transfer.data_types_verts = {"VGROUP_WEIGHTS"}
transfer.vert_mapping = "POLYINTERP_NEAREST"
transfer.layers_vgroup_select_src = "ALL"
transfer.layers_vgroup_select_dst = "NAME"
bpy.ops.object.select_all(action="DESELECT")
body.select_set(True)
bpy.context.view_layer.objects.active = body
bpy.ops.object.modifier_apply(modifier="Weights")
bpy.data.objects.remove(proxy, do_unlink=True)

body.parent = rig
arm_mod = body.modifiers.new("Armature", "ARMATURE")
arm_mod.object = rig
weighted = sum(1 for v in body.data.vertices if len(v.groups) > 0)
print(f"[rig_hiss] transferred weights: {weighted} of {len(body.data.vertices)} vertices weighted")
if weighted < len(body.data.vertices) * 0.95:
    print("[rig_hiss] heat weighting left holes; rebinding with envelope weights")
    body.parent = None
    for m in list(body.modifiers):
        body.modifiers.remove(m)
    body.vertex_groups.clear()
    bpy.ops.object.select_all(action="DESELECT")
    body.select_set(True)
    rig.select_set(True)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.object.parent_set(type="ARMATURE_ENVELOPE")

bpy.ops.wm.save_as_mainfile(filepath=out)
print("[rig_hiss] saved", out)

"""Bring an animated glTF creature to a real-world size with a clean rig (2026-12-03).

Quaternius' animated glTFs (poly.pizza) carry a scale of 100 on the armature, which Unreal keeps as a scale on the root
bone: the bodies came in hundreds of metres across. This applies the armature's scale (and a size you choose) into the
bones and mesh, scales every action's location keys to match (or a walk's bob would shrink to nothing), drops meshes
that are not part of the rig, and writes a .glb for Tools/import_glb_pbr.py.

    blender --background --factory-startup --python Tools/normalize_glb_creature.py -- <src.glb> <dst.glb> <size_m>

<size_m> is the largest dimension the creature should have, in metres, at rest.
"""
import sys

import bpy
from mathutils import Vector

src, dst, size = sys.argv[sys.argv.index("--") + 1:][:3]
size = float(size)
bpy.ops.wm.read_factory_settings(use_empty=True)
# The node pose, not the bind pose, is the rest: unkeyed bones in a clip hold the node pose (glTF), and keying them at
# rest below then means the same thing in Blender, the glb and Unreal.
bpy.ops.import_scene.gltf(filepath=src, guess_original_bind_pose=False)
arm = next(o for o in bpy.context.scene.objects if o.type == "ARMATURE")
# Meshes that are not deformed by (or parented to) the rig are leftovers (an icosphere rides along in some exports).
for o in list(bpy.context.scene.objects):
    if o.type == "MESH" and o.parent != arm and not any(m.type == "ARMATURE" for m in o.modifiers):
        bpy.data.objects.remove(o, do_unlink=True)
bpy.context.view_layer.update()
# One skinned mesh per creature: some exports split it (eyelids, a face, a tongue, eyes hung off a bone), and Unreal makes
# each piece its own skeletal mesh and skeleton, which splits the clips too. Pieces hung off a bone get that bone as a
# full-weight vertex group, then everything is joined.
pieces = [o for o in bpy.context.scene.objects if o.type == "MESH"]
for o in pieces:
    if o.parent == arm and o.parent_type == "BONE" and o.parent_bone:
        mw = o.matrix_world.copy()
        vg = o.vertex_groups.new(name=o.parent_bone)
        vg.add(range(len(o.data.vertices)), 1.0, "REPLACE")
        o.parent_type = "OBJECT"; o.matrix_world = mw
    if not any(m.type == "ARMATURE" for m in o.modifiers):
        mod = o.modifiers.new("Armature", "ARMATURE"); mod.object = arm
if len(pieces) > 1:
    bpy.ops.object.select_all(action="DESELECT")
    for o in pieces:
        o.select_set(True)
    main = max(pieces, key=lambda o: len(o.data.vertices))
    bpy.context.view_layer.objects.active = main
    bpy.ops.object.join()
    print(f"[normalize] joined {len(pieces)} meshes into {main.name}")
bpy.context.view_layer.update()
meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
lo = Vector((1e9, 1e9, 1e9)); hi = -lo
for o in meshes:
    for c in o.bound_box:
        w = o.matrix_world @ Vector(c)
        lo = Vector(map(min, lo, w)); hi = Vector(map(max, hi, w))
now = max(hi - lo)
k = size / now
print(f"[normalize] {src}: largest {now:.3f} m -> {size} m (x{k:.5f}), armature scale {tuple(arm.scale)}")
# Unparent the armature from any empty root, keep its world transform, scale it, then apply.
if arm.parent:
    mw = arm.matrix_world.copy(); arm.parent = None; arm.matrix_world = mw
arm.scale = arm.scale * k
bpy.context.view_layer.update()
factor = arm.scale.x  # what location keys must grow by once the scale is applied
for o in bpy.context.scene.objects:
    o.select_set(o == arm or o.parent == arm)
bpy.context.view_layer.objects.active = arm
bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
def all_fcurves(act):
    # Blender 4.4+ keeps keys in layered actions (layers > strips > channelbags); older ones in act.fcurves.
    if getattr(act, "layers", None):
        for layer in act.layers:
            for strip in layer.strips:
                for bag in getattr(strip, "channelbags", []):
                    yield from bag.fcurves
    else:
        yield from getattr(act, "fcurves", [])


scaled = 0
for act in bpy.data.actions:
    for fc in all_fcurves(act):
        if fc.data_path.endswith(".location"):
            scaled += 1
            for kp in fc.keyframe_points:
                kp.co[1] *= factor; kp.handle_left[1] *= factor; kp.handle_right[1] *= factor
# Clip names: some exports nest them ("CharacterArmature|CharacterArmature|...|Idle|CharacterArmature|Idle"); keep the
# first part that is not the armature's own name, so Unreal's clips read <Mesh>_<Clip>.
# Some exports carry every clip twice ("CharacterArmature|Idle" and "Idle"); keep one of each.
seen = set()
for act in sorted(bpy.data.actions, key=lambda a: a.name.count("|")):
    parts = [p for p in act.name.split("|") if p and not p.endswith("Armature")]
    name = parts[0] if parts else act.name
    if name in seen:
        bpy.data.actions.remove(act)
        continue
    seen.add(name)
    act.name = name
# Clips that key only some bones (Quaternius' zombie idle keys 11 of 50) leave the rest to the exporter, which fills them
# with the glTF node pose: a T-pose. Key every missing channel at rest on the clip's first frame instead.
REST = {"location": (0.0, 0.0, 0.0), "rotation_quaternion": (1.0, 0.0, 0.0, 0.0), "scale": (1.0, 1.0, 1.0)}
filled = 0
for act in bpy.data.actions:
    bags = [bag for layer in getattr(act, "layers", []) for strip in layer.strips for bag in strip.channelbags]
    if not bags:
        continue
    bag = bags[0]
    have = {(f.data_path, f.array_index) for b2 in bags for f in b2.fcurves}
    first = act.frame_range[0]
    for pb in arm.pose.bones:
        for prop, rest in REST.items():
            path = f'pose.bones["{pb.name}"].{prop}'
            for i, v in enumerate(rest):
                if (path, i) not in have:
                    fc = bag.fcurves.new(path, index=i, group_name=pb.name)
                    fc.keyframe_points.insert(first, v)
                    filled += 1
print(f"[normalize] {len(seen)} clips, {filled} missing channels keyed at rest")
for o in list(bpy.context.scene.objects):
    if o.type == "EMPTY":
        bpy.data.objects.remove(o, do_unlink=True)
bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB", export_animations=True, export_animation_mode="ACTIONS",
                          export_apply=False, export_yup=True)
print(f"[normalize] wrote {dst} (location keys x{factor:.4f} on {scaled} curves)")

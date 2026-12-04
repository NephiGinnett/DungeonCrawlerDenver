"""Give a re-posed body the skin weights of a crawler whose weights are known to work with our clips (2026-11-29).

A MakeHuman body skinned from its own rig tore and crumpled at the hips under the crawler clips (large, cartoonish hip
and spine motion). The crawler bodies do not. After Tools/repose_to_shared_rest.py the human stands in the crawler's
rest pose, so a crawler is a good donor: scale it to the human's height, line it up, and copy its weights onto the
human's body and garments by nearest surface. Hair, eyes, teeth and shoes keep their own (they follow the head and feet).

    blender --background --python Tools/weights_from_crawler.py -- <donor.fbx> <body.fbx> <out.fbx>

The donor is a crawler FBX (mesh + the 24-bone skeleton), for instance SourceArt/CJ_HockeyWings/fbx/<file>.fbx.
"""
import os
import sys

import bpy
from mathutils import Vector

donor_path, body_path, out_path = sys.argv[sys.argv.index("--") + 1:][:3]
KEEP_OWN = ("hair", "eyebrow", "eyelash", "low-poly", "teeth", "eye", "shoe", "boot", "sock", "glove")
SMOOTH_PASSES = 6

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=body_path)
body_objs = list(bpy.data.objects)
arm = next(o for o in body_objs if o.type == "ARMATURE")
meshes = [o for o in body_objs if o.type == "MESH"]

before = set(bpy.data.objects)
bpy.ops.import_scene.fbx(filepath=donor_path)
donor_objs = [o for o in bpy.data.objects if o not in before]
donor_arm = next(o for o in donor_objs if o.type == "ARMATURE")
donor_meshes = [o for o in donor_objs if o.type == "MESH"]


def extent(objs):
    pts = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
    return Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts))), Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))


# Evaluate the donor in its rest pose, apply its transform, and join it into one donor mesh.
for o in donor_meshes:
    for mod in list(o.modifiers):
        if mod.type == "ARMATURE":
            o.modifiers.remove(mod)
bpy.ops.object.select_all(action="DESELECT")
for o in donor_meshes:
    o.select_set(True)
bpy.context.view_layer.objects.active = donor_meshes[0]
bpy.ops.object.join()
donor = bpy.context.view_layer.objects.active
body_lo, body_hi = extent([m for m in meshes if not any(k in m.name.lower() for k in ("hair",))])
don_lo, don_hi = extent([donor])
k = (body_hi.z - body_lo.z) / max(1e-6, (don_hi.z - don_lo.z))
donor.scale *= k
bpy.context.view_layer.update()
don_lo, don_hi = extent([donor])
donor.location += Vector(((body_lo.x + body_hi.x) / 2 - (don_lo.x + don_hi.x) / 2, (body_lo.y + body_hi.y) / 2 - (don_lo.y + don_hi.y) / 2, body_lo.z - don_lo.z))
bpy.context.view_layer.update()
print(f"[wfc] donor scaled x{k:.3f} to the body's {body_hi.z - body_lo.z:.2f} m")
# Make sure the donor's vertex groups are the crawler bones the body's armature has.
wanted = {b.name for b in arm.data.bones}
print("[wfc] donor groups:", len(donor.vertex_groups), "of which on the body's skeleton:", sum(1 for vg in donor.vertex_groups if vg.name in wanted))

for m in meshes:
    n = m.name.lower()
    if any(key in n for key in KEEP_OWN):
        continue
    m.vertex_groups.clear()
    for vg in donor.vertex_groups:
        if vg.name in wanted:
            m.vertex_groups.new(name=vg.name)
    dt = m.modifiers.new("WeightsFromCrawler", "DATA_TRANSFER")
    dt.object = donor
    dt.use_vert_data = True
    dt.data_types_verts = {"VGROUP_WEIGHTS"}
    dt.vert_mapping = "POLYINTERP_NEAREST"
    dt.layers_vgroup_select_src = "ALL"
    dt.layers_vgroup_select_dst = "NAME"
    dt.mix_mode = "REPLACE"
    dt.mix_factor = 1.0
    with bpy.context.temp_override(object=m, active_object=m, selected_objects=[m]):
        bpy.ops.object.modifier_move_to_index(modifier=dt.name, index=0)
        bpy.ops.object.modifier_apply(modifier=dt.name)
    print(f"[wfc] {m.name}: weights from the crawler")

for o in [donor, donor_arm]:
    bpy.data.objects.remove(o, do_unlink=True)
for o in list(bpy.data.objects):
    if o.type not in ("MESH", "ARMATURE"):
        bpy.data.objects.remove(o, do_unlink=True)
arm.name = "Armature"
arm.data.name = "Armature"
bpy.ops.export_scene.fbx(
    filepath=out_path, use_selection=False, add_leaf_bones=False, bake_anim=False,
    mesh_smooth_type="FACE", path_mode="COPY", embed_textures=True,
    object_types={"ARMATURE", "MESH"}, global_scale=1.0, apply_scale_options="FBX_SCALE_NONE")
print("[wfc] wrote", out_path)

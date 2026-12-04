"""Skin a whole mesh to one bone (2026-11-30): blender --background --python Tools/rigid_skin.py -- <rigged.fbx> <out.fbx> [Bone=Hips]
For a body that has nothing like a human's joints (a chibi, a barrel, a minion) automatic and copied weights tear it
(League minions, 2026-11-30). One bone moves it as one piece: the crawler clips then bob and sway it, which reads as a waddle."""
import sys

import bpy

src, dst = sys.argv[sys.argv.index("--") + 1:][:2]
bone = sys.argv[sys.argv.index("--") + 3] if len(sys.argv) > sys.argv.index("--") + 3 else "Hips"
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
arm.name = "Armature"
arm.data.name = "Armature"
for mesh in [o for o in bpy.data.objects if o.type == "MESH"]:
    mesh.vertex_groups.clear()
    group = mesh.vertex_groups.new(name=bone)
    group.add([v.index for v in mesh.data.vertices], 1.0, "REPLACE")
    if not any(m.type == "ARMATURE" for m in mesh.modifiers):
        mod = mesh.modifiers.new("Armature", "ARMATURE")
        mod.object = arm
bpy.ops.export_scene.fbx(filepath=dst, use_selection=False, add_leaf_bones=False, bake_anim=False, mesh_smooth_type="FACE",
                         path_mode="COPY", embed_textures=True, object_types={"ARMATURE", "MESH"}, global_scale=1.0,
                         apply_scale_options="FBX_SCALE_NONE")
print("[rigid] wrote", dst)

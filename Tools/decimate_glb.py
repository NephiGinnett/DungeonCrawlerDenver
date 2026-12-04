"""Shrink a heavy glb to a game-sized mesh (2026-11-30): blender --background --python Tools/decimate_glb.py -- <in.glb> <out.glb> [target_tris]
The League minions arrive at 275k vertices each; a floor of them needs about 10 to 15 thousand triangles. Keeps UVs and the texture."""
import sys

import bpy

src, dst = sys.argv[sys.argv.index("--") + 1:][:2]
target = int(sys.argv[sys.argv.index("--") + 3]) if len(sys.argv) > sys.argv.index("--") + 3 else 14000
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
mesh = next(o for o in bpy.data.objects if o.type == "MESH")
bpy.context.view_layer.objects.active = mesh
tris = sum(len(p.vertices) - 2 for p in mesh.data.polygons)
mod = mesh.modifiers.new("Shrink", "DECIMATE")
mod.ratio = min(1.0, target / max(1, tris))
bpy.ops.object.modifier_apply(modifier=mod.name)
tris2 = sum(len(p.vertices) - 2 for p in mesh.data.polygons)
print(f"[decimate] {tris} -> {tris2} triangles")
bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB")

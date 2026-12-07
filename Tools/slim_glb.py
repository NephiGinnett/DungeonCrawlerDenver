"""Slim a Meshy .glb for the game: one mesh, fewer triangles, a chosen height, the origin under its feet (2026-12-05).

Meshy's 2026-12-05 exports are 0.8 to 3 million triangles. Textures and UVs survive the decimation.

    D:/Blender/blender.exe --background --python Tools/slim_glb.py -- <in.glb> <out.glb> <triangles> [height m] [name]
"""
import bpy, sys, os
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, dst, want = argv[0], argv[1], int(argv[2])
height = float(argv[3]) if len(argv) > 3 and float(argv[3]) > 0 else None
name = argv[4] if len(argv) > 4 else os.path.splitext(os.path.basename(dst))[0]

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
objs = [o for o in bpy.context.scene.objects if o.type == 'MESH']
bpy.ops.object.select_all(action='DESELECT')
for o in objs:
    o.select_set(True)
bpy.context.view_layer.objects.active = objs[0]
if len(objs) > 1:
    bpy.ops.object.join()
m = bpy.context.view_layer.objects.active
m.name = m.data.name = name
m.parent = None
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

vs = [v.co for v in m.data.vertices]
lo = Vector((min(v.x for v in vs), min(v.y for v in vs), min(v.z for v in vs)))
hi = Vector((max(v.x for v in vs), max(v.y for v in vs), max(v.z for v in vs)))
s = height / (hi.z - lo.z) if height else 1.0
base = Vector(((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, lo.z))
for v in m.data.vertices:
    v.co = (v.co - base) * s

have = sum(len(p.vertices) - 2 for p in m.data.polygons)
if have > want:
    d = m.modifiers.new("dec", 'DECIMATE')
    d.ratio = want / have
    bpy.ops.object.modifier_apply(modifier=d.name)
now = sum(len(p.vertices) - 2 for p in m.data.polygons)
for o in list(bpy.context.scene.objects):
    if o != m:
        bpy.data.objects.remove(o, do_unlink=True)
os.makedirs(os.path.dirname(dst), exist_ok=True)
m.select_set(True)
bpy.ops.export_scene.gltf(filepath=dst, use_selection=True, export_format='GLB', export_apply=True, export_yup=True)
print(f"SLIM {name}: {have} -> {now} triangles, height {(hi.z - lo.z) * s:.3f} m, size {(hi - lo) * s}")

"""Cut Voldemortgage's 2026-12-05 Meshy model into a body and a level paper halo, slimmed for the game (2026-12-05).

Zoe: "could we make his ring of floating papers around his head rotate slowly or work as a channel for his casting".
The halo is 62 loose paper sheets on a tilted ring above his head. This finds them (a loose part is halo when most of
its vertices lie within a few cm of the ring's plane, outside the skull), fits the ring's plane, and exports:

  <out>/Voldemortgage2026.glb   two meshes: SM body (feet at the origin) and the halo, centred on its own middle and
                                turned level, so the game can spin it about its own axis.
  <out>/halo.json               where the halo sits on the body and how it tilts, in Unreal's actor space (cm, X
                                forward, Y right, Z up) for a body facing forward. ADCCEnemyCharacter_Voldemortgage
                                copies these numbers.

    D:/Blender/blender.exe --background --python Tools/split_voldemortgage.py -- <Voldemortgage.glb> <out dir> [body tris] [halo tris]
"""
import bpy, sys, math, json, os
import mathutils
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, out = argv[0], argv[1]
body_tris = int(argv[2]) if len(argv) > 2 else 150000
halo_tris = int(argv[3]) if len(argv) > 3 else 12000

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
o = [x for x in bpy.context.scene.objects if x.type == 'MESH'][0]
bpy.context.view_layer.objects.active = o
o.select_set(True)
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.mesh.separate(type='LOOSE')
bpy.ops.object.mode_set(mode='OBJECT')
parts = [x for x in bpy.context.scene.objects if x.type == 'MESH']

# First guess at the ring, from looking at the model: centred over (0.07, -0.02), front edge higher than the back.
RC = Vector((0.07, -0.02))
def ringish(v, tol=0.08):
    r = (Vector((v.x, v.y)) - RC).length
    return 0.15 < r < 0.40 and abs(v.z - (0.81 - 0.47 * (v.y + 0.02))) < tol and v.z > 0.6

halo, body = [], []
for p in parts:
    vs = [p.matrix_world @ v.co for v in p.data.vertices]
    hits = sum(1 for v in vs if ringish(v))
    (halo if vs and hits >= 0.6 * len(vs) else body).append(p)

# Fit the ring's plane to the halo's vertices: centroid, then the normal is the smallest-variance direction.
pts = [p.matrix_world @ v.co for p in halo for v in p.data.vertices]
C = sum(pts, Vector()) / len(pts)
cov = [[0.0] * 3 for _ in range(3)]
for q in pts:
    d = q - C
    for i in range(3):
        for j in range(3):
            cov[i][j] += d[i] * d[j]
M = mathutils.Matrix(cov)
# Power iteration on (trace*I - M) gives the smallest-eigenvalue direction of M.
tr = M[0][0] + M[1][1] + M[2][2]
A = mathutils.Matrix.Identity(3) * tr - M
n = Vector((0.0, 0.0, 1.0))
for _ in range(200):
    n = (A @ n).normalized()
if n.z < 0:
    n = -n
radius = sum((q - C - n * (q - C).dot(n)).length for q in pts) / len(pts)
print(f"HALO parts {len(halo)}  verts {len(pts)}  centre {tuple(round(x, 3) for x in C)}  normal {tuple(round(x, 3) for x in n)}  radius {radius:.3f}")
print(f"BODY parts {len(body)}")

def join(objs, name):
    bpy.ops.object.select_all(action='DESELECT')
    for x in objs:
        x.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.join()
    j = bpy.context.view_layer.objects.active
    j.name = name
    j.data.name = name
    return j

Body = join(body, "SM_Voldemortgage2026")
Halo = join(halo, "SM_Voldemortgage2026_Halo")

# Feet at the origin: the middle of the lowest 5 cm (the shoes; the briefcase would pull a bounding-box centre sideways).
bv = [Body.matrix_world @ v.co for v in Body.data.vertices]
zmin = min(v.z for v in bv)
feet = [v for v in bv if v.z < zmin + 0.05]
F = Vector((sum(v.x for v in feet) / len(feet), sum(v.y for v in feet) / len(feet), zmin))
height = max(v.z for v in bv) - zmin
Body.location -= F
bpy.context.view_layer.objects.active = Body
bpy.ops.object.select_all(action='DESELECT')
Body.select_set(True)
bpy.ops.object.transform_apply(location=True, rotation=False, scale=False)

# The halo: centre on its own middle, then turn level (normal to +Z) with the smallest turn, so its front stays front.
Hc = C - F
rot = n.rotation_difference(Vector((0.0, 0.0, 1.0)))
for v in Halo.data.vertices:
    v.co = rot @ ((Halo.matrix_world @ v.co) - C)
Halo.matrix_world = mathutils.Matrix.Identity(4)

def decimate(obj, want):
    have = sum(len(p.vertices) - 2 for p in obj.data.polygons)
    if have <= want:
        return have
    m = obj.modifiers.new("dec", 'DECIMATE')
    m.ratio = max(0.001, want / have)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.ops.object.modifier_apply(modifier=m.name)
    return sum(len(p.vertices) - 2 for p in obj.data.polygons)

print("BODY tris", decimate(Body, body_tris), " HALO tris", decimate(Halo, halo_tris))

os.makedirs(out, exist_ok=True)
bpy.ops.object.select_all(action='DESELECT')
Body.select_set(True)
Halo.select_set(True)
bpy.ops.export_scene.gltf(filepath=os.path.join(out, "Voldemortgage2026.glb"), use_selection=True, export_format='GLB',
                          export_apply=True, export_yup=True)

# Blender, this model: front is -Y, his right is -X. Unreal actor space: X forward, Y right. So X = -y, Y = -x.
ue = lambda v: [round(-v.y * 100.0, 2), round(-v.x * 100.0, 2), round(v.z * 100.0, 2)]
info = {"height_cm": round(height * 100.0, 1), "halo_centre_cm": ue(Hc), "halo_normal": [round(-n.y, 4), round(-n.x, 4), round(n.z, 4)],
        "halo_radius_cm": round(radius * 100.0, 1)}
json.dump(info, open(os.path.join(out, "halo.json"), "w"), indent=1)
print("INFO", info)

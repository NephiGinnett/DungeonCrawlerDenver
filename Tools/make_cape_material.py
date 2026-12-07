"""
A cape that flaps (2026-12-07, Zoe: "If you can, please make his cape able to flap in the wind").

    UnrealEditor-Cmd.exe <project> -run=pythonscript -script="D:/Temp/newbody/make_cape_material.py" -unattended -nosplash -nullrhi

The shared crawler skeleton has no cape bones, and the Supercan's cape is rigid on Spine02 (its BOXES chain step), so the
flap is done in the material: a copy of the glTF master (M_GLTF_DCC_Cape) whose World Position Offset pushes the cape's
free hem back and ripples it. The mask is the body's own rest-pose position (PreSkinnedPosition, centimetres, the
mesh faces +Y): behind CapeBackY and below CapeTopZ, ramping in over CapeRamp, so only the cloth below the can moves.
The Supercan's material instance is then re-parented to it. Run with the editor closed; re-run after re-importing him.
"""
import unreal

MASTER = "/Game/DCC/Materials/Imported/M_GLTF_DCC"
CAPE = "/Game/DCC/Materials/Imported/M_GLTF_DCC_Cape"
MESH = "/Game/DCC/Characters/New/VaughnSupercan/SK_VaughnSupercan_New"

lib = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary

if not lib.does_asset_exist(CAPE):
    lib.duplicate_asset(MASTER, CAPE)
mat = lib.load_asset(CAPE)

# Start clean if this ran before: drop any Custom node we made (by its description).
for e in list(mel.get_material_expressions(mat) if hasattr(mel, "get_material_expressions") else []):
    if isinstance(e, unreal.MaterialExpressionCustom) and e.get_editor_property("description") == "CapeFlap":
        mel.delete_material_expression(mat, e)

# The node is "PreSkinnedPosition" (local space, rest pose).
pos = mel.create_material_expression(mat, unreal.MaterialExpressionPreSkinnedPosition, -1400, 900)
time = mel.create_material_expression(mat, unreal.MaterialExpressionTime, -1400, 1000)


def param(name, value, y):
    p = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -1400, y)
    p.set_editor_property("parameter_name", name)
    p.set_editor_property("default_value", value)
    return p


top = param("CapeTopZ", 64.0, 1100)
ramp = param("CapeRamp", 20.0, 1180)
back = param("CapeBackY", -17.0, 1260)
amp = param("CapeAmp", 9.0, 1340)
speed = param("CapeSpeed", 6.5, 1420)

custom = mel.create_material_expression(mat, unreal.MaterialExpressionCustom, -1000, 1000)
custom.set_editor_property("description", "CapeFlap")
custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
names = ["P", "T", "Top", "Ramp", "Back", "Amp", "Speed"]
inputs = []
for n in names:
    ci = unreal.CustomInput()
    ci.set_editor_property("input_name", n)
    inputs.append(ci)
custom.set_editor_property("inputs", inputs)
custom.set_editor_property("code", """
float hem = saturate((Top - P.z) / max(Ramp, 1.0));
float behind = saturate((Back - P.y) / 3.0);
float w = hem * hem * behind;
float gust = 0.65 + 0.35 * sin(T * Speed * 0.37);
float wave = sin(T * Speed + P.z * 0.09 + P.x * 0.04);
float side = sin(T * Speed * 1.31 + P.x * 0.11);
return float3(side * 0.35, -(0.55 + 0.45 * wave), 0.25 * wave) * (w * Amp * gust);
""")
for src, n in [(pos, "P"), (time, "T"), (top, "Top"), (ramp, "Ramp"), (back, "Back"), (amp, "Amp"), (speed, "Speed")]:
    mel.connect_material_expressions(src, "", custom, n)

to_world = mel.create_material_expression(mat, unreal.MaterialExpressionTransform, -700, 1000)
to_world.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
to_world.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
mel.connect_material_expressions(custom, "", to_world, "")
mel.connect_material_property(to_world, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
mat.set_editor_property("used_with_skeletal_mesh", True)
mel.recompile_material(mat)
lib.save_loaded_asset(mat, only_if_is_dirty=False)
unreal.log_warning("[cape] built " + CAPE)

mesh = lib.load_asset(MESH)
done = 0
for m in mesh.get_editor_property("materials"):
    mi = m.get_editor_property("material_interface")
    if isinstance(mi, unreal.MaterialInstanceConstant):
        mel.set_material_instance_parent(mi, mat)
        lib.save_loaded_asset(mi, only_if_is_dirty=False)
        done += 1
        unreal.log_warning("[cape] %s now uses %s" % (mi.get_path_name(), CAPE))
unreal.log_warning("[cape] %d material instance(s) re-parented" % done)

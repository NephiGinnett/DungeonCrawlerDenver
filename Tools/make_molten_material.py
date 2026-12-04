"""The Molten Resinator's flowing lava (2026-12-01, Zoe: "If there's any way you can make his lava look flowy").

Zoe's Molten Lava Colossus came from Meshy with colour, normal and roughness maps but no emissive one, so its lava was paint.
This builds M_DCC_MoltenFlow: his own colour, normal and roughness, plus an emissive that lives only in the lava (a mask made
from the colour map: SourceArt/Golems/Molten/tex/T_Molten_LavaMask.png) and churns, two layers of soft noise panning through
it at different speeds and angles. EmissiveStrength is a parameter, pulsed by the boss in code like the amethyst form's.

Run with the editor CLOSED (commandlet), staged somewhere without spaces in the path:
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="D:/Temp/x/make_molten_material.py --tex D:/Temp/x" -unattended -nosplash -nullrhi
"""
import argparse
import shlex
import sys

import unreal

DEST = "/Game/DCC/Characters/Golems/MoltenRigged"
MESH = DEST + "/SK_Molten"
MEL = unreal.MaterialEditingLibrary


def args():
    raw = sys.argv[1:]
    if len(raw) == 1 and " " in raw[0]:
        raw = shlex.split(raw[0], posix=False)
    ap = argparse.ArgumentParser()
    ap.add_argument("--tex", required=True)
    return ap.parse_args([a.strip('"') for a in raw])


def import_texture(path, name, mask):
    task = unreal.AssetImportTask()
    task.filename = path
    task.destination_path = DEST
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = unreal.load_asset(f"{DEST}/{name}")
    if tex and mask:
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_GRAYSCALE)
        unreal.EditorAssetLibrary.save_loaded_asset(tex, only_if_is_dirty=False)
    return tex


def main():
    a = args()
    mask = import_texture(a.tex + "/T_Molten_LavaMask.png", "T_Molten_LavaMask", True)
    noise = import_texture(a.tex + "/T_LavaFlowNoise.png", "T_LavaFlowNoise", True)
    mesh = unreal.load_asset(MESH)
    old = mesh.get_editor_property("materials")[0].get_editor_property("material_interface")
    def tex_of(name):
        try:
            return MEL.get_material_instance_texture_parameter_value(old, name)
        except Exception:
            return None
    base, normal, mr = tex_of("BaseColorTexture"), tex_of("NormalTexture"), tex_of("MetallicRoughnessTexture")
    # The FBX import's own material names nothing, so take the maps straight from the model (extracted to --tex).
    import os
    if not base and os.path.exists(a.tex + "/T_Molten_BaseColor.png"):
        base = import_texture(a.tex + "/T_Molten_BaseColor.png", "T_Molten_BaseColor", False)
    if not normal and os.path.exists(a.tex + "/T_Molten_Normal.png"):
        normal = import_texture(a.tex + "/T_Molten_Normal.png", "T_Molten_Normal", False)
        if normal:
            normal.set_editor_property("srgb", False)
            normal.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            unreal.EditorAssetLibrary.save_loaded_asset(normal, only_if_is_dirty=False)
    if not mr and os.path.exists(a.tex + "/T_Molten_MR.png"):
        mr = import_texture(a.tex + "/T_Molten_MR.png", "T_Molten_MR", False)
        if mr:
            mr.set_editor_property("srgb", False)
            unreal.EditorAssetLibrary.save_loaded_asset(mr, only_if_is_dirty=False)
    unreal.log_warning(f"[molten] base {base} normal {normal} mr {mr} mask {mask} noise {noise}")

    path = f"{DEST}/M_DCC_MoltenFlow"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_DCC_MoltenFlow", DEST, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("two_sided", True)
    MEL.set_material_usage(mat, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)

    def node(cls, x, y):
        return MEL.create_material_expression(mat, cls, x, y)

    def sample(tex, x, y, normal_map=False):
        s = node(unreal.MaterialExpressionTextureSample, x, y)
        s.set_editor_property("texture", tex)
        if normal_map:
            s.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        elif tex in (mask, noise):
            s.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE)
        return s

    # His own surface.
    if base:
        b = sample(base, -900, -400)
        MEL.connect_material_property(b, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    if normal:
        n = sample(normal, -900, 300, True)
        MEL.connect_material_property(n, "RGB", unreal.MaterialProperty.MP_NORMAL)
    if mr:
        r = sample(mr, -900, 0)
        MEL.connect_material_property(r, "G", unreal.MaterialProperty.MP_ROUGHNESS)
        MEL.connect_material_property(r, "B", unreal.MaterialProperty.MP_METALLIC)

    # The flow: two soft noises panning different ways, multiplied, inside the lava mask.
    def flow(tile, sx, sy, x, y):
        uv = node(unreal.MaterialExpressionTextureCoordinate, x - 400, y)
        uv.set_editor_property("u_tiling", tile)
        uv.set_editor_property("v_tiling", tile)
        pan = node(unreal.MaterialExpressionPanner, x - 200, y)
        pan.set_editor_property("speed_x", sx)
        pan.set_editor_property("speed_y", sy)
        MEL.connect_material_expressions(uv, "", pan, "Coordinate")
        s = sample(noise, x, y)
        MEL.connect_material_expressions(pan, "", s, "UVs")
        return s

    n1 = flow(6.0, 0.035, 0.06, -500, 700)
    n2 = flow(11.0, -0.05, 0.025, -500, 1000)
    both = node(unreal.MaterialExpressionMultiply, -250, 800)
    MEL.connect_material_expressions(n1, "R", both, "A")
    MEL.connect_material_expressions(n2, "R", both, "B")
    # 0.25 .. 2.5: dim crust where the noise is low, bright rivers where both are high.
    lift = node(unreal.MaterialExpressionLinearInterpolate, -100, 800)
    lo = node(unreal.MaterialExpressionConstant, -250, 900); lo.set_editor_property("r", 0.25)
    hi = node(unreal.MaterialExpressionConstant, -250, 960); hi.set_editor_property("r", 2.5)
    MEL.connect_material_expressions(lo, "", lift, "A")
    MEL.connect_material_expressions(hi, "", lift, "B")
    MEL.connect_material_expressions(both, "", lift, "Alpha")
    m = sample(mask, -500, 450)
    inside = node(unreal.MaterialExpressionMultiply, 50, 650)
    MEL.connect_material_expressions(m, "R", inside, "A")
    MEL.connect_material_expressions(lift, "", inside, "B")
    colour = node(unreal.MaterialExpressionVectorParameter, 50, 450)
    colour.set_editor_property("parameter_name", "LavaColour")
    colour.set_editor_property("default_value", unreal.LinearColor(1.0, 0.32, 0.04, 1.0))
    strength = node(unreal.MaterialExpressionScalarParameter, 50, 800)
    strength.set_editor_property("parameter_name", "EmissiveStrength")
    strength.set_editor_property("default_value", 3.0)
    c1 = node(unreal.MaterialExpressionMultiply, 250, 600)
    MEL.connect_material_expressions(colour, "", c1, "A")
    MEL.connect_material_expressions(inside, "", c1, "B")
    c2 = node(unreal.MaterialExpressionMultiply, 400, 650)
    MEL.connect_material_expressions(c1, "", c2, "A")
    MEL.connect_material_expressions(strength, "", c2, "B")
    MEL.connect_material_property(c2, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    MEL.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    unreal.log_warning(f"[molten] made {path}")


main()

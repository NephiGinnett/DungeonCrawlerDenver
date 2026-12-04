"""The Five One stage screen's backdrops (2026-12-03, Zoe sent three pink bokeh backgrounds for the screen behind the band).

Imports SourceArt/Boythrob/screen/Backdrop_1..N.jpg as /Game/DCC/Sets/Venue/Backdrops/T_Backdrop_<n> and builds M_FiveOneBackdrop:
unlit, two-sided, two textures (A, B) crossfaded by Mix, scaled about the centre by Scale (RG) and drifted by Pan (RG), times
Brightness. ADCCBoythrobShow drives every parameter from the song's clock.

Run with the editor CLOSED (commandlet), staged somewhere without spaces in the path:
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="D:/Temp/x/make_backdrop_material.py --tex D:/Temp/x" -unattended -nosplash -nullrhi
"""
import argparse
import glob
import os
import shlex
import sys

import unreal

DEST = "/Game/DCC/Sets/Venue/Backdrops"
MEL = unreal.MaterialEditingLibrary


def args():
    raw = sys.argv[1:]
    if len(raw) == 1 and " " in raw[0]:
        raw = shlex.split(raw[0], posix=False)
    ap = argparse.ArgumentParser()
    ap.add_argument("--tex", required=True)
    return ap.parse_args([a.strip('"') for a in raw])


def import_texture(path, name):
    task = unreal.AssetImportTask()
    task.filename = path
    task.destination_path = DEST
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return unreal.load_asset(f"{DEST}/{name}")


def main():
    a = args()
    files = sorted(glob.glob(os.path.join(a.tex, "Backdrop_*.jpg")) + glob.glob(os.path.join(a.tex, "Backdrop_*.png")))
    texs = [import_texture(f, "T_" + os.path.splitext(os.path.basename(f))[0]) for f in files]
    unreal.log_warning(f"[backdrop] imported {len(texs)}: {texs}")
    path = f"{DEST}/M_FiveOneBackdrop"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_FiveOneBackdrop", DEST, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)

    def node(cls, x, y):
        return MEL.create_material_expression(mat, cls, x, y)

    # UV = (TexCoord - 0.5) * Scale + 0.5 + Pan
    uv = node(unreal.MaterialExpressionTextureCoordinate, -1200, 0)
    half = node(unreal.MaterialExpressionConstant2Vector, -1200, 120)
    half.set_editor_property("r", 0.5)
    half.set_editor_property("g", 0.5)
    sub = node(unreal.MaterialExpressionSubtract, -1050, 0)
    MEL.connect_material_expressions(uv, "", sub, "A")
    MEL.connect_material_expressions(half, "", sub, "B")
    scale = node(unreal.MaterialExpressionVectorParameter, -1200, 250)
    scale.set_editor_property("parameter_name", "Scale")
    scale.set_editor_property("default_value", unreal.LinearColor(1, 1, 0, 0))
    scale2 = node(unreal.MaterialExpressionComponentMask, -1050, 250)
    scale2.set_editor_property("r", True)
    scale2.set_editor_property("g", True)
    MEL.connect_material_expressions(scale, "", scale2, "")
    mul = node(unreal.MaterialExpressionMultiply, -900, 0)
    MEL.connect_material_expressions(sub, "", mul, "A")
    MEL.connect_material_expressions(scale2, "", mul, "B")
    pan = node(unreal.MaterialExpressionVectorParameter, -1200, 450)
    pan.set_editor_property("parameter_name", "Pan")
    pan.set_editor_property("default_value", unreal.LinearColor(0, 0, 0, 0))
    pan2 = node(unreal.MaterialExpressionComponentMask, -1050, 450)
    pan2.set_editor_property("r", True)
    pan2.set_editor_property("g", True)
    MEL.connect_material_expressions(pan, "", pan2, "")
    add1 = node(unreal.MaterialExpressionAdd, -750, 0)
    MEL.connect_material_expressions(mul, "", add1, "A")
    MEL.connect_material_expressions(half, "", add1, "B")
    add2 = node(unreal.MaterialExpressionAdd, -600, 0)
    MEL.connect_material_expressions(add1, "", add2, "A")
    MEL.connect_material_expressions(pan2, "", add2, "B")

    def tex_param(name, y):
        t = node(unreal.MaterialExpressionTextureSampleParameter2D, -400, y)
        t.set_editor_property("parameter_name", name)
        if texs:
            t.set_editor_property("texture", texs[0])
        MEL.connect_material_expressions(add2, "", t, "UVs")
        return t

    ta, tb = tex_param("A", -200), tex_param("B", 150)
    mix = node(unreal.MaterialExpressionScalarParameter, -400, 450)
    mix.set_editor_property("parameter_name", "Mix")
    lerp = node(unreal.MaterialExpressionLinearInterpolate, -150, 0)
    MEL.connect_material_expressions(ta, "RGB", lerp, "A")
    MEL.connect_material_expressions(tb, "RGB", lerp, "B")
    MEL.connect_material_expressions(mix, "", lerp, "Alpha")
    bright = node(unreal.MaterialExpressionScalarParameter, -150, 250)
    bright.set_editor_property("parameter_name", "Brightness")
    bright.set_editor_property("default_value", 1.0)
    out = node(unreal.MaterialExpressionMultiply, 50, 0)
    MEL.connect_material_expressions(lerp, "", out, "A")
    MEL.connect_material_expressions(bright, "", out, "B")
    MEL.connect_material_property(out, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    unreal.log_warning(f"[backdrop] made {path}")
    make_text_material()


def make_text_material():
    """M_FiveOneText: the FIVE ONE lettering, glowing in its own vertex colour (a lit text went grey under the stage lights)."""
    path = f"{DEST}/M_FiveOneText"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_FiveOneText", DEST, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property("two_sided", True)
    font = MEL.create_material_expression(mat, unreal.MaterialExpressionFontSampleParameter, -500, 0)
    font.set_editor_property("parameter_name", "Font")
    f = unreal.load_asset("/Engine/EngineFonts/RobotoDistanceField")
    if f:
        font.set_editor_property("font", f)
    vc = MEL.create_material_expression(mat, unreal.MaterialExpressionVertexColor, -500, -200)
    glow = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -500, 200)
    glow.set_editor_property("parameter_name", "Glow")
    glow.set_editor_property("default_value", 4.0)
    mul = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -250, -100)
    MEL.connect_material_expressions(vc, "", mul, "A")
    MEL.connect_material_expressions(glow, "", mul, "B")
    MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    # The font page is a grayscale distance field: the shape is in R (its alpha is solid), the edge at 0.5.
    MEL.connect_material_property(font, "R", unreal.MaterialProperty.MP_OPACITY_MASK)
    mat.set_editor_property("opacity_mask_clip_value", 0.5)
    MEL.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    unreal.log_warning(f"[backdrop] made {path}")


main()

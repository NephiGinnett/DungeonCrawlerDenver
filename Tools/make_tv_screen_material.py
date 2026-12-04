"""M_TVScreen: what the wall TVs (Arcade/DCCWallTV) play their footage on (2026-12-03, Zoe: "I had hoped they'd show gameplay
or crawl footage but it seems it's still just text").

Unlit. Emissive = the Video texture (a UMediaTexture set at runtime) times Brightness, plus faint scanlines so it reads as a
screen. Parameters: Video (texture), Brightness (scalar, default 1.2).

    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="D:/Temp/x/make_tv_screen_material.py" -unattended -nosplash -nullrhi
"""
import unreal

DEST = "/Game/DCC/TV"
MEL = unreal.MaterialEditingLibrary


def main():
    path = f"{DEST}/M_TVScreen"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_TVScreen", DEST, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)

    def node(cls, x, y):
        return MEL.create_material_expression(mat, cls, x, y)

    def const(v, x, y):
        n = node(unreal.MaterialExpressionConstant, x, y)
        n.set_editor_property("r", v)
        return n

    def op(cls, a, b, x, y, a_out="", b_out=""):
        n = node(cls, x, y)
        MEL.connect_material_expressions(a, a_out, n, "A")
        MEL.connect_material_expressions(b, b_out, n, "B")
        return n

    tex = node(unreal.MaterialExpressionTextureSampleParameter2D, -700, 0)
    tex.set_editor_property("parameter_name", "Video")
    tex.set_editor_property("texture", unreal.load_asset("/Engine/EngineResources/Black.Black"))
    bright = node(unreal.MaterialExpressionScalarParameter, -700, 250)
    bright.set_editor_property("parameter_name", "Brightness")
    bright.set_editor_property("default_value", 1.2)

    # Scanlines: 0.9 + 0.1 * sin(V * 900).
    uv = node(unreal.MaterialExpressionTextureCoordinate, -1100, 400)
    v = node(unreal.MaterialExpressionComponentMask, -950, 400)
    for ch, on in (("r", False), ("g", True), ("b", False), ("a", False)):
        v.set_editor_property(ch, on)
    MEL.connect_material_expressions(uv, "", v, "")
    vs = op(unreal.MaterialExpressionMultiply, v, const(900.0, -950, 500), -800, 400)
    sn = node(unreal.MaterialExpressionSine, -650, 400)
    MEL.connect_material_expressions(vs, "", sn, "")
    sc = op(unreal.MaterialExpressionMultiply, sn, const(0.08, -650, 500), -500, 400)
    lines = op(unreal.MaterialExpressionAdd, sc, const(0.92, -500, 500), -350, 400)

    lit = op(unreal.MaterialExpressionMultiply, tex, bright, -400, 100, "RGB", "")
    out = op(unreal.MaterialExpressionMultiply, lit, lines, -200, 200)
    MEL.connect_material_property(out, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    unreal.log_warning(f"[tv] saved {path}")


main()

"""M_HumWall: the Resinator golems' hum, as a ripple in the air (2026-12-03, Zoe: "adding a gausian(?) blur or transparent ripple in
the air that's not visible inside it, but you can see from the outside").

Put on a one-sided cylinder round each channeling golem (ADCCArcadeClimb, Arcade/DCCMountainCenter.cpp): from outside you see its
front faces, from inside only back faces, which are not drawn. Unlit, translucent; bands of red light rise up it, brightest at the
floor and fading toward the top; it bends what is behind it a little (refraction). Parameters: Colour, Glow, Strength (0..1, the
channel's charge).

    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="D:/Temp/hum/make_hum_wall_material.py" -unattended -nosplash -nullrhi
"""
import unreal

DEST = "/Game/DCC/Characters/Golems"
MEL = unreal.MaterialEditingLibrary


def main():
    path = f"{DEST}/M_HumWall"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_HumWall", DEST, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("two_sided", False)

    def node(cls, x, y):
        return MEL.create_material_expression(mat, cls, x, y)

    def scalar(name, value, x, y):
        n = node(unreal.MaterialExpressionScalarParameter, x, y)
        n.set_editor_property("parameter_name", name)
        n.set_editor_property("default_value", value)
        return n

    def const(v, x, y):
        n = node(unreal.MaterialExpressionConstant, x, y)
        n.set_editor_property("r", v)
        return n

    def op(cls, a, b, x, y, a_out="", b_out=""):
        n = node(cls, x, y)
        MEL.connect_material_expressions(a, a_out, n, "A")
        MEL.connect_material_expressions(b, b_out, n, "B")
        return n

    # Bands rising: sin(worldZ * 0.045 - time * 4), sharpened.
    wp = node(unreal.MaterialExpressionWorldPosition, -1400, 0)
    z = node(unreal.MaterialExpressionComponentMask, -1250, 0)
    for ch, on in (("r", False), ("g", False), ("b", True), ("a", False)):  # say every channel: the defaults are not all off
        z.set_editor_property(ch, on)
    MEL.connect_material_expressions(wp, "", z, "")
    zs = op(unreal.MaterialExpressionMultiply, z, const(0.045, -1250, 100), -1100, 0)
    t = node(unreal.MaterialExpressionTime, -1250, 200)
    ts = op(unreal.MaterialExpressionMultiply, t, const(4.0, -1250, 280), -1100, 200)
    ph = op(unreal.MaterialExpressionSubtract, zs, ts, -950, 100)
    sn = node(unreal.MaterialExpressionSine, -800, 100)
    MEL.connect_material_expressions(ph, "", sn, "")
    half = op(unreal.MaterialExpressionMultiply, sn, const(0.5, -800, 200), -650, 100)
    band0 = op(unreal.MaterialExpressionAdd, half, const(0.5, -650, 200), -500, 100)
    band = node(unreal.MaterialExpressionPower, -350, 100)  # Power's inputs are Base and Exp, not A and B
    MEL.connect_material_expressions(band0, "", band, "Base")
    MEL.connect_material_expressions(const(6.0, -500, 200), "", band, "Exp")
    # Height fade: texcoord V (1 at the bottom of the side for the engine cylinder) squared.
    uv = node(unreal.MaterialExpressionTextureCoordinate, -800, 400)
    v = node(unreal.MaterialExpressionComponentMask, -650, 400)
    for ch, on in (("r", False), ("g", True), ("b", False), ("a", False)):
        v.set_editor_property(ch, on)
    MEL.connect_material_expressions(uv, "", v, "")
    fade = op(unreal.MaterialExpressionMultiply, v, v, -500, 400)
    # Opacity: Strength * fade * (0.03 + 0.22 * band): a faint shimmer with thin brighter ripples, not a sheet
    b2 = op(unreal.MaterialExpressionMultiply, band, const(0.22, -350, 250), -200, 150)
    b3 = op(unreal.MaterialExpressionAdd, b2, const(0.03, -200, 250), -50, 150)
    o1 = op(unreal.MaterialExpressionMultiply, b3, fade, 100, 200)
    strength = scalar("Strength", 1.0, 100, 350)
    o2 = op(unreal.MaterialExpressionMultiply, o1, strength, 250, 250)
    MEL.connect_material_property(o2, "", unreal.MaterialProperty.MP_OPACITY)
    # Emissive: Colour * Glow * (0.4 + band)
    colour = node(unreal.MaterialExpressionVectorParameter, 100, -200)
    colour.set_editor_property("parameter_name", "Colour")
    colour.set_editor_property("default_value", unreal.LinearColor(1.0, 0.12, 0.05, 1.0))
    glow = scalar("Glow", 2.0, 100, -50)
    e0 = op(unreal.MaterialExpressionAdd, band, const(0.4, -50, 0), 100, 50)
    e1 = op(unreal.MaterialExpressionMultiply, colour, glow, 250, -150)
    e2 = op(unreal.MaterialExpressionMultiply, e1, e0, 400, -100)
    MEL.connect_material_property(e2, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    unreal.log_warning(f"[humwall] made {path}")


main()

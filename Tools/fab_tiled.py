"""Makes a world-tiled copy of a Fab / Megascans surface material, so it repeats at its real-world size on any
surface (road, sidewalk, ground...) instead of stretching over the mesh's UVs.

Run in the editor:
    FAB_MI = "/Game/Fab/Megascans/Surfaces/.../Materials/MI_xxxx"   # the Fab material instance
    TILE_CM = 200          # real size of one texture repeat in cm (Megascans surfaces are usually 2 m)
    NAME = "MI_Road_FabAsphalt"   # optional
    exec(open(r"C:/Projects/UE/rc1/Tools/fab_tiled.py").read())
The new instance lands in /Game/Suburb/Materials; put it in the prop's Surface Material slot.
"""
import unreal

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
DIR = "/Game/Suburb/Materials"


def base_material():
    """M_WorldTiled_MS: Megascans texture layout (BaseColor, Normal, ORM = AO/Roughness/Metallic) on world-space UVs."""
    path = DIR + "/M_WorldTiled_MS"
    if eal.does_asset_exist(path):
        m = unreal.load_asset(path)
        if "Paint" in [str(n) for n in mel.get_scalar_parameter_names(m)]:
            return m
        mel.delete_all_material_expressions(m)  # older version without Paint: rebuild the graph in place
    else:
        m = at.create_asset("M_WorldTiled_MS", DIR, unreal.Material, unreal.MaterialFactoryNew())
    E = lambda cls, x, y: mel.create_material_expression(m, cls, x, y)

    def scalar(name, value, x, y):
        s = E(unreal.MaterialExpressionScalarParameter, x, y)
        s.set_editor_property("parameter_name", name)
        s.set_editor_property("default_value", value)
        return s

    wp = E(unreal.MaterialExpressionWorldPosition, -1300, 0)
    xy = E(unreal.MaterialExpressionComponentMask, -1100, 0)
    xy.set_editor_property("r", True); xy.set_editor_property("g", True)
    uv = E(unreal.MaterialExpressionDivide, -900, 0)
    mel.connect_material_expressions(wp, "", xy, "")
    mel.connect_material_expressions(xy, "", uv, "A")
    mel.connect_material_expressions(scalar("TileSize", 200.0, -1100, 150), "", uv, "B")

    def tex(name, default, sampler, x, y):
        t = E(unreal.MaterialExpressionTextureSampleParameter2D, x, y)
        t.set_editor_property("parameter_name", name)
        t.set_editor_property("texture", unreal.load_asset(default))
        t.set_editor_property("sampler_type", sampler)
        mel.connect_material_expressions(uv, "", t, "UVs")
        return t

    col = tex("BaseColorTexture", "/Fab/Textures/Standard/T_DefaultColor", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, -600, -300)
    nrm = tex("NormalTexture", "/Fab/Textures/Standard/T_DefaultNormal", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, -600, 0)
    orm = tex("MetallicRoughnessTexture", "/Fab/Textures/Standard/T_DefaultMasks", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, -600, 300)

    tint = E(unreal.MaterialExpressionVectorParameter, -600, -500)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    mul = E(unreal.MaterialExpressionMultiply, -300, -350)
    mel.connect_material_expressions(col, "RGB", mul, "A")
    mel.connect_material_expressions(tint, "", mul, "B")
    rmul = E(unreal.MaterialExpressionMultiply, -300, 300)
    mel.connect_material_expressions(orm, "G", rmul, "A")
    mel.connect_material_expressions(scalar("RoughnessScale", 1.0, -600, 550), "", rmul, "B")

    # Paint (0..1): road markings. Same texture, recoloured to PaintColor but keeping the grain of the surface.
    luma = E(unreal.MaterialExpressionDotProduct, -300, -600)
    lw = E(unreal.MaterialExpressionConstant3Vector, -450, -700)
    lw.set_editor_property("constant", unreal.LinearColor(0.3, 0.59, 0.11, 1))
    mel.connect_material_expressions(col, "RGB", luma, "A")
    mel.connect_material_expressions(lw, "", luma, "B")
    grain = E(unreal.MaterialExpressionMultiply, -150, -650)
    grain.set_editor_property("const_b", 1.2)
    mel.connect_material_expressions(luma, "", grain, "A")
    grain_add = E(unreal.MaterialExpressionAdd, 0, -650)
    grain_add.set_editor_property("const_b", 0.55)
    mel.connect_material_expressions(grain, "", grain_add, "A")
    pcol = E(unreal.MaterialExpressionVectorParameter, 0, -800)
    pcol.set_editor_property("parameter_name", "PaintColor")
    pcol.set_editor_property("default_value", unreal.LinearColor(0.9, 0.75, 0.1, 1))
    painted = E(unreal.MaterialExpressionMultiply, 150, -700)
    mel.connect_material_expressions(pcol, "", painted, "A")
    mel.connect_material_expressions(grain_add, "", painted, "B")
    paint = scalar("Paint", 0.0, 0, -450)
    final = E(unreal.MaterialExpressionLinearInterpolate, 300, -400)
    mel.connect_material_expressions(mul, "", final, "A")
    mel.connect_material_expressions(painted, "", final, "B")
    mel.connect_material_expressions(paint, "", final, "Alpha")
    rfinal = E(unreal.MaterialExpressionLinearInterpolate, 0, 350)
    rfinal.set_editor_property("const_b", 0.6)
    mel.connect_material_expressions(rmul, "", rfinal, "A")
    mel.connect_material_expressions(paint, "", rfinal, "Alpha")

    mel.connect_material_property(final, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(nrm, "RGB", unreal.MaterialProperty.MP_NORMAL)
    mel.connect_material_property(orm, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    mel.connect_material_property(rfinal, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(orm, "B", unreal.MaterialProperty.MP_METALLIC)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


def make_tiled(fab_mi_path, tile_cm=200.0, name=None):
    src = unreal.load_asset(fab_mi_path)
    name = name or ("MI_Tiled_" + src.get_name().replace("MI_", ""))
    path = f"{DIR}/{name}"
    mi = unreal.load_asset(path) if eal.does_asset_exist(path) else \
        at.create_asset(name, DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", base_material())
    for p in ("BaseColorTexture", "NormalTexture", "MetallicRoughnessTexture"):
        t = mel.get_material_instance_texture_parameter_value(src, p)
        if t:
            mel.set_material_instance_texture_parameter_value(mi, p, t)
    mel.set_material_instance_scalar_parameter_value(mi, "TileSize", float(tile_cm))
    mel.update_material_instance(mi)
    eal.save_loaded_asset(mi)
    print("made", mi.get_path_name())
    return mi


if "FAB_MI" in globals():
    make_tiled(FAB_MI, globals().get("TILE_CM", 200.0), globals().get("NAME"))

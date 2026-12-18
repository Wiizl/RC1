"""Makes M_WorldTiled (a texture that repeats every TileSize cm in world space, so it doesn't stretch on long
road/sidewalk boxes) and a few instances of it, then gives the street the asphalt one.

Run in the editor: exec(open(r"C:/Projects/UE/rc1/Tools/surface_materials.py").read())
To change a surface: select the Road/Sidewalk/Driveway prop, Details > Prop > Surface Material.
"""
import unreal

eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
DIR = "/Game/Suburb/Materials"
TEX = "/Game/StarterContent/Textures/"


def base_material():
    path = DIR + "/M_WorldTiled"
    if eal.does_asset_exist(path):
        return unreal.load_asset(path)
    m = at.create_asset("M_WorldTiled", DIR, unreal.Material, unreal.MaterialFactoryNew())
    E = lambda cls, x, y: mel.create_material_expression(m, cls, x, y)
    wp = E(unreal.MaterialExpressionWorldPosition, -1100, 0)
    mask = E(unreal.MaterialExpressionComponentMask, -900, 0)
    mask.set_editor_property("r", True); mask.set_editor_property("g", True)
    size = E(unreal.MaterialExpressionScalarParameter, -900, 150)
    size.set_editor_property("parameter_name", "TileSize"); size.set_editor_property("default_value", 400.0)
    div = E(unreal.MaterialExpressionDivide, -700, 50)
    mel.connect_material_expressions(wp, "", mask, "")
    mel.connect_material_expressions(mask, "", div, "A")
    mel.connect_material_expressions(size, "", div, "B")
    col = E(unreal.MaterialExpressionTextureSampleParameter2D, -450, -100)
    col.set_editor_property("parameter_name", "Texture")
    col.set_editor_property("texture", unreal.load_asset(TEX + "T_Concrete_Poured_D"))
    mel.connect_material_expressions(div, "", col, "UVs")
    nrm = E(unreal.MaterialExpressionTextureSampleParameter2D, -450, 250)
    nrm.set_editor_property("parameter_name", "Normal")
    nrm.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    nrm.set_editor_property("texture", unreal.load_asset(TEX + "T_Concrete_Poured_N"))
    mel.connect_material_expressions(div, "", nrm, "UVs")
    tint = E(unreal.MaterialExpressionVectorParameter, -450, -300)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    mul = E(unreal.MaterialExpressionMultiply, -150, -150)
    mel.connect_material_expressions(col, "RGB", mul, "A")
    mel.connect_material_expressions(tint, "", mul, "B")
    rough = E(unreal.MaterialExpressionScalarParameter, -150, 100)
    rough.set_editor_property("parameter_name", "Roughness"); rough.set_editor_property("default_value", 0.85)
    mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(nrm, "RGB", unreal.MaterialProperty.MP_NORMAL)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


def instance(name, tex, nrm, tile, tint, rough=0.85):
    path = f"{DIR}/{name}"
    mi = unreal.load_asset(path) if eal.does_asset_exist(path) else \
        at.create_asset(name, DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", base_material())
    mel.set_material_instance_texture_parameter_value(mi, "Texture", unreal.load_asset(TEX + tex))
    mel.set_material_instance_texture_parameter_value(mi, "Normal", unreal.load_asset(TEX + nrm))
    mel.set_material_instance_scalar_parameter_value(mi, "TileSize", tile)
    mel.set_material_instance_scalar_parameter_value(mi, "Roughness", rough)
    mel.set_material_instance_vector_parameter_value(mi, "Tint", tint)
    mel.update_material_instance(mi)
    eal.save_loaded_asset(mi)
    return mi


road = instance("MI_Road_Asphalt", "T_Rock_Basalt_D", "T_Rock_Basalt_N", 300.0, unreal.LinearColor(0.32, 0.32, 0.34, 1))
instance("MI_Sidewalk_Concrete", "T_Concrete_Tiles_D", "T_Concrete_Tiles_N", 150.0, unreal.LinearColor(1, 1, 1, 1))
instance("MI_Driveway_Concrete", "T_Concrete_Poured_D", "T_Concrete_Poured_N", 300.0, unreal.LinearColor(0.9, 0.9, 0.9, 1))
instance("MI_Path_Cobble", "T_CobbleStone_Smooth_D", "T_CobbleStone_Smooth_N", 120.0, unreal.LinearColor(1, 1, 1, 1))
instance("MI_Ground_Grass", "T_Ground_Grass_D", "T_Ground_Grass_N", 400.0, unreal.LinearColor(1, 1, 1, 1), 0.95)

n = 0
for a in eas.get_all_level_actors():
    if a.get_class().get_name() == "SuburbProp" and a.get_editor_property("type") == unreal.SuburbPropType.ROAD:
        a.set_editor_property("surface_material", road); n += 1
print("roads textured:", n, "saved:", unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())

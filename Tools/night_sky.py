"""Stars and a textured moon for the night sky. Nothing here lights the level (all unlit, translucent).

- StarDome: huge sphere around the level with M_Stars (Tools/SkyTextures/T_Stars.png, made by make_sky_textures.js)
- MoonDisc: plane 4.9 km out along the Moon light, with the cratered T_Moon texture; sized from the Moon's Source Angle
- The Moon light's own flat disc is hidden (Atmosphere Sun Disk Color Scale = 0); MoonHalo glow stays behind it.
Re-run after rotating the Moon or changing its Source Angle:
    exec(open(r"C:/Projects/UE/rc1/Tools/night_sky.py").read())
Tweak: M_Stars (Brightness, Tiling), M_Moon (Brightness, Tint).
"""
import math
import unreal

eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
SKY = "/Game/Suburb/Sky"
TEXDIR = r"C:/Projects/UE/rc1/Tools/SkyTextures"
DOME_RADIUS = 800000.0
MOON_DISTANCE = 490000.0


def import_tex(name):
    path = f"{SKY}/{name}"
    if not eal.does_asset_exist(path):
        t = unreal.AssetImportTask()
        t.filename = f"{TEXDIR}/{name}.png"
        t.destination_path = SKY
        t.automated = True
        t.replace_existing = True
        t.save = True
        at.import_asset_tasks([t])
    tex = unreal.load_asset(path)
    tex.set_editor_property("srgb", True)
    tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
    eal.save_loaded_asset(tex)
    return tex


def scalar(m, name, value, x, y):
    s = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, x, y)
    s.set_editor_property("parameter_name", name)
    s.set_editor_property("default_value", value)
    return s


def new_material(name, blend):
    path = f"{SKY}/{name}"
    if eal.does_asset_exist(path):
        return unreal.load_asset(path), False
    m = at.create_asset(name, SKY, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", blend)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    return m, True


def stars_material(tex):
    m, fresh = new_material("M_Stars", unreal.BlendMode.BLEND_ADDITIVE)
    if fresh:
        uv = mel.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, 0)
        tiling = scalar(m, "Tiling", 2.0, -900, 150)
        uvm = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -700, 50)
        mel.connect_material_expressions(uv, "", uvm, "A")
        mel.connect_material_expressions(tiling, "", uvm, "B")
        ts = mel.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -500, 0)
        ts.set_editor_property("parameter_name", "Stars")
        ts.set_editor_property("texture", tex)
        mel.connect_material_expressions(uvm, "", ts, "UVs")
        mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -250, 50)
        mel.connect_material_expressions(ts, "RGB", mul, "A")
        mel.connect_material_expressions(scalar(m, "Brightness", 3.0, -500, 250), "", mul, "B")
        mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.recompile_material(m)
        eal.save_loaded_asset(m)
    return m


def moon_material(tex):
    m, fresh = new_material("M_Moon", unreal.BlendMode.BLEND_TRANSLUCENT)
    if fresh:
        ts = mel.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -600, 0)
        ts.set_editor_property("parameter_name", "Moon")
        ts.set_editor_property("texture", tex)
        tint = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -600, -200)
        tint.set_editor_property("parameter_name", "Tint")
        tint.set_editor_property("default_value", unreal.LinearColor(0.85, 0.9, 1.0, 1))
        m1 = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -350, -50)
        mel.connect_material_expressions(ts, "RGB", m1, "A")
        mel.connect_material_expressions(tint, "", m1, "B")
        m2 = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -200, 0)
        mel.connect_material_expressions(m1, "", m2, "A")
        mel.connect_material_expressions(scalar(m, "Brightness", 1.6, -350, 150), "", m2, "B")
        mel.connect_material_property(m2, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.connect_material_property(ts, "A", unreal.MaterialProperty.MP_OPACITY)
        mel.recompile_material(m)
        eal.save_loaded_asset(m)
    return m


def replace(label, mesh, loc, rot, scale, mat, priority):
    for a in eas.get_all_level_actors():
        if a.get_actor_label() == label:
            eas.destroy_actor(a)
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, loc, rot)
    a.set_actor_label(label)
    a.set_folder_path("Lighting")
    c = a.static_mesh_component
    c.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    c.set_static_mesh(unreal.load_asset(mesh))
    c.set_material(0, mat)
    c.set_cast_shadow(False)
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    c.set_editor_property("translucency_sort_priority", priority)
    a.set_actor_scale3d(scale)
    return a


def build():
    stars = stars_material(import_tex("T_Stars"))
    moon_mat = moon_material(import_tex("T_Moon"))
    s = DOME_RADIUS / 50.0                     # engine sphere is 100 cm across
    replace("StarDome", "/Engine/BasicShapes/Sphere", unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0),
            unreal.Vector(s, s, s), stars, -10)

    moon = [a for a in eas.get_all_level_actors() if a.get_actor_label() == "Moon"][0]
    lc = moon.get_component_by_class(unreal.DirectionalLightComponent)
    lc.set_editor_property("atmosphere_sun_disk_color_scale", unreal.LinearColor(0, 0, 0, 1))   # hide flat disc
    fwd = moon.get_actor_forward_vector()
    angle = max(0.5, lc.get_editor_property("light_source_angle"))
    size = 2.0 * MOON_DISTANCE * math.tan(math.radians(angle * 0.5)) / 100.0
    replace("MoonDisc", "/Engine/BasicShapes/Plane", fwd * -MOON_DISTANCE, unreal.MathLibrary.make_rot_from_z(fwd),
            unreal.Vector(size, size, 1), moon_mat, 10)


build()
print("night sky saved:", unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())

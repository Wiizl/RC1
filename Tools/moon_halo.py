"""Soft glow around the moon that doesn't light anything: a far-away, camera-sized plane with an unlit additive
radial-gradient material, placed in the Moon light's direction. Re-run after rotating the Moon to move the halo.

exec(open(r"C:/Projects/UE/rc1/Tools/moon_halo.py").read())
Tweak HALO_* below, or edit MI parameters on /Game/Suburb/Materials/M_MoonHalo (Color, Intensity, Falloff).
"""
import math
import unreal

eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()

HALO_DISTANCE = 500000.0   # 5 km away, so it barely shifts as the player walks around
HALO_ANGLE = 24.0          # degrees across the whole glow
DISK_SCALE = 0.18          # moon disc brightness (lower = dimmer)


def halo_material():
    path = "/Game/Suburb/Materials/M_MoonHalo"
    if eal.does_asset_exist(path):
        return unreal.load_asset(path)
    m = at.create_asset("M_MoonHalo", "/Game/Suburb/Materials", unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    for prop in ("use_translucency_vertex_fog",):
        try:
            m.set_editor_property(prop, False)
        except Exception:
            pass
    E = lambda cls, x, y: mel.create_material_expression(m, cls, x, y)
    uv = E(unreal.MaterialExpressionTextureCoordinate, -1200, 0)
    c = E(unreal.MaterialExpressionConstant2Vector, -1200, 150)
    c.set_editor_property("r", 0.5); c.set_editor_property("g", 0.5)
    dist = E(unreal.MaterialExpressionDistance, -1000, 50)
    mel.connect_material_expressions(uv, "", dist, "A")
    mel.connect_material_expressions(c, "", dist, "B")
    two = E(unreal.MaterialExpressionMultiply, -850, 50)
    two.set_editor_property("const_b", 2.0)
    mel.connect_material_expressions(dist, "", two, "A")
    inv = E(unreal.MaterialExpressionOneMinus, -700, 50)
    mel.connect_material_expressions(two, "", inv, "")
    sat = E(unreal.MaterialExpressionSaturate, -550, 50)
    mel.connect_material_expressions(inv, "", sat, "")
    fall = E(unreal.MaterialExpressionScalarParameter, -550, 200)
    fall.set_editor_property("parameter_name", "Falloff"); fall.set_editor_property("default_value", 3.0)
    pw = E(unreal.MaterialExpressionPower, -400, 50)
    mel.connect_material_expressions(sat, "", pw, "Base")
    mel.connect_material_expressions(fall, "", pw, "Exp")
    col = E(unreal.MaterialExpressionVectorParameter, -400, -150)
    col.set_editor_property("parameter_name", "Color")
    col.set_editor_property("default_value", unreal.LinearColor(0.55, 0.65, 0.9, 1))
    inten = E(unreal.MaterialExpressionScalarParameter, -400, 250)
    inten.set_editor_property("parameter_name", "Intensity"); inten.set_editor_property("default_value", 0.35)
    m1 = E(unreal.MaterialExpressionMultiply, -200, 0)
    mel.connect_material_expressions(col, "", m1, "A")
    mel.connect_material_expressions(pw, "", m1, "B")
    m2 = E(unreal.MaterialExpressionMultiply, -50, 50)
    mel.connect_material_expressions(m1, "", m2, "A")
    mel.connect_material_expressions(inten, "", m2, "B")
    mel.connect_material_property(m2, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


def place():
    moon = [a for a in eas.get_all_level_actors() if a.get_actor_label() == "Moon"][0]
    lc = moon.get_component_by_class(unreal.DirectionalLightComponent)
    lc.set_editor_property("atmosphere_sun_disk_color_scale", unreal.LinearColor(DISK_SCALE, DISK_SCALE, DISK_SCALE * 1.1, 1))
    fwd = moon.get_actor_forward_vector()          # direction the moonlight travels
    loc = fwd * -HALO_DISTANCE                     # the moon sits opposite to that
    for a in eas.get_all_level_actors():
        if a.get_actor_label() == "MoonHalo":
            eas.destroy_actor(a)
    halo = eas.spawn_actor_from_class(unreal.StaticMeshActor, loc, unreal.MathLibrary.make_rot_from_z(fwd))
    halo.set_actor_label("MoonHalo")
    halo.set_folder_path("Lighting")
    smc = halo.static_mesh_component
    smc.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    smc.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Plane"))
    smc.set_material(0, halo_material())
    smc.set_cast_shadow(False)
    smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    smc.set_editor_property("bounds_scale", 1.0)
    size = 2.0 * HALO_DISTANCE * math.tan(math.radians(HALO_ANGLE * 0.5)) / 100.0
    halo.set_actor_scale3d(unreal.Vector(size, size, 1))


place()
print("halo placed; saved:", unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())

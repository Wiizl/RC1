"""Night lighting for Lvl_Suburb: the sun becomes a low, cool moon, the sky and fog go dark, exposure is fixed so
the eye adaptation doesn't turn night into day, and street lamps get a glowing head (M_LampGlow).

Run in the editor: exec(open(r"C:/Projects/UE/rc1/Tools/night_lighting.py").read())
"""
import unreal

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
MAT_DIR = "/Game/Suburb/Materials"

MOON_PITCH = -12.0     # degrees above the horizon (negative = light points down)
MOON_YAW = 0.0        # compass direction the moonlight travels toward
MOON_LUX = 0.35
EXPOSURE_EV = 0.0      # fixed EV100; lower = brighter
SKY_INTENSITY = 0.45   # ambient fill from the night sky; main knob for overall darkness


def actor(label):
    for a in eas.get_all_level_actors():
        if a.get_actor_label() == label:
            return a
    return None


def glow_material():
    path = MAT_DIR + "/M_LampGlow"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    at = unreal.AssetToolsHelpers.get_asset_tools()
    m = at.create_asset("M_LampGlow", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mel = unreal.MaterialEditingLibrary
    c = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -300, 0)
    c.set_editor_property("constant", unreal.LinearColor(1.0, 0.8, 0.5, 1.0))
    k = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -100, 100)
    k.set_editor_property("const_b", 30.0)
    mel.connect_material_expressions(c, "", k, "A")
    mel.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(k, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    unreal.EditorAssetLibrary.save_loaded_asset(m)
    return m


def night():
    moon = actor("Sun") or actor("Moon")
    moon.set_actor_label("Moon")
    moon.set_actor_rotation(unreal.Rotator(0.0, MOON_PITCH, MOON_YAW), False)
    lc = moon.get_component_by_class(unreal.DirectionalLightComponent)
    lc.set_editor_property("intensity", MOON_LUX)
    lc.set_editor_property("light_color", unreal.Color(r=158, g=184, b=255, a=255))
    lc.set_editor_property("light_source_angle", 6.0)            # big disc so the moon reads in the sky
    lc.set_editor_property("atmosphere_sun_disk_color_scale", unreal.LinearColor(0.7, 0.72, 0.8, 1.0))  # soft, no glare
    lc.set_editor_property("atmosphere_sun_light", True)

    sky = actor("SkyLight").get_component_by_class(unreal.SkyLightComponent)
    sky.set_editor_property("intensity", SKY_INTENSITY)
    sky.set_editor_property("lower_hemisphere_color", unreal.LinearColor(0.01, 0.012, 0.02, 1.0))

    fog = actor("HeightFog").get_component_by_class(unreal.ExponentialHeightFogComponent)
    fog.set_editor_property("fog_density", 0.004)
    fog.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.004, 0.006, 0.012, 1.0))

    ppv = actor("PostProcess")
    s = ppv.get_editor_property("settings")
    s.set_editor_property("override_auto_exposure_method", True)
    s.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
    s.set_editor_property("override_auto_exposure_apply_physical_camera_exposure", True)
    s.set_editor_property("auto_exposure_apply_physical_camera_exposure", False)
    s.set_editor_property("override_auto_exposure_bias", True)
    s.set_editor_property("auto_exposure_bias", -EXPOSURE_EV)
    ppv.set_editor_property("settings", s)

    glow_material()
    # Rebuild street props so lamp posts pick up their light and glow.
    for a in eas.get_all_level_actors():
        if a.get_class().get_name() == "SuburbProp":
            a.set_editor_property("type", a.get_editor_property("type"))


night()
print("night saved:", les.save_current_level())

"""Distant scenery: mountain ridges toward the moon (west, -X) and a city skyline with light pollution (east, +X).
Both are ABackdrop actors (unlit silhouettes, no fog, no shadows). Safe to re-run.

exec(open(r"C:/Projects/UE/rc1/Tools/backdrop.py").read())
"""
import unreal

eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
SKY = "/Game/Suburb/Sky"
BACKDROP = unreal.load_class(None, "/Script/RC1.Backdrop")


def material(name, blend, vertex_alpha=False):
    path = f"{SKY}/{name}"
    if eal.does_asset_exist(path):
        return unreal.load_asset(path)
    m = at.create_asset(name, SKY, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", blend)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    for prop in ("apply_fogging", "apply_cloud_fogging", "use_translucency_vertex_fog"):
        try:
            m.set_editor_property(prop, False)  # far away: the height fog would swallow it completely
        except Exception:
            pass
    vc = mel.create_material_expression(m, unreal.MaterialExpressionVertexColor, -400, 0)
    mel.connect_material_property(vc, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    if blend == unreal.BlendMode.BLEND_TRANSLUCENT:
        if vertex_alpha:
            mel.connect_material_property(vc, "A", unreal.MaterialProperty.MP_OPACITY)
        else:
            one = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -400, 200)
            one.set_editor_property("r", 1.0)
            mel.connect_material_property(one, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


def place(label, kind, yaw, arc, radius, height, seed, **props):
    for a in eas.get_all_level_actors():
        if a.get_actor_label() == label:
            eas.destroy_actor(a)
    a = eas.spawn_actor_from_class(BACKDROP, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    a.set_actor_label(label)
    a.set_folder_path("Backdrop")
    a.set_editor_property("radius", radius)
    a.set_editor_property("arc_degrees", arc)
    a.set_editor_property("max_height", height)
    a.set_editor_property("seed", seed)
    a.set_editor_property("center_yaw", yaw)
    for k, v in props.items():
        a.set_editor_property(k, v)
    a.set_editor_property("kind", kind)
    return a


material("M_Backdrop", unreal.BlendMode.BLEND_TRANSLUCENT)
material("M_BackdropGlow", unreal.BlendMode.BLEND_ADDITIVE)
place("Mountains", unreal.BackdropKind.MOUNTAINS, 180.0, 150.0, 600000.0, 70000.0, 7)
material("M_BackdropHaze", unreal.BlendMode.BLEND_TRANSLUCENT, vertex_alpha=True)
# Night mist where the skyline ends and the mountains begin (city spans -55..55, mountains 105..255).
HAZE = dict(far_color=unreal.LinearColor(0.05, 0.06, 0.095, 1), near_color=unreal.LinearColor(0.035, 0.042, 0.065, 1), haze_opacity=1.0)
place("Haze_North", unreal.BackdropKind.HAZE, 80.0, 115.0, 300000.0, 24000.0, 1, **HAZE)
place("Haze_South", unreal.BackdropKind.HAZE, 280.0, 115.0, 300000.0, 24000.0, 2, **HAZE)
place("DistantCity", unreal.BackdropKind.CITY, 0.0, 110.0, 350000.0, 16000.0, 11)
print("backdrop saved:", unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())

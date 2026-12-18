"""Road wear in the cul-de-sac: big asphalt patches, two manholes (one steaming) and donut tire marks.
Decals use M_RoadDecal from street_ends.py; tire marks texture from make_skid.js. Safe to re-run.
exec(open(r"C:/Projects/UE/rc1/Tools/culdesac_wear.py").read())
"""
import math
import random
import unreal

eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
MATS = "/Game/Suburb/Materials"
TEXDIR = r"C:/Projects/UE/rc1/Tools/SkyTextures"
TAG = "RC_CulDeSacWear"
FOLDER = "Street/RoadWear/CulDeSac"
street = [a for a in eas.get_all_level_actors() if a.get_class().get_name() == "SuburbStreet"][0]

for a in eas.get_all_level_actors():
    if TAG in [str(t) for t in a.tags]:
        eas.destroy_actor(a)


def import_tex(name, normal):
    t = unreal.AssetImportTask()
    t.filename = f"{TEXDIR}/{name}.png"
    t.destination_path = "/Game/Suburb/Textures"
    t.automated = True
    t.replace_existing = True
    t.save = True
    at.import_asset_tasks([t])
    tex = unreal.load_asset(f"/Game/Suburb/Textures/{name}")
    if normal:
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property("srgb", False)
    eal.save_loaded_asset(tex)
    return tex


path = f"{MATS}/MI_Skid"
mi_skid = unreal.load_asset(path) if eal.does_asset_exist(path) else at.create_asset(
    "MI_Skid", MATS, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
mi_skid.set_editor_property("parent", unreal.load_asset(f"{MATS}/M_RoadDecal"))
mel.set_material_instance_texture_parameter_value(mi_skid, "ColorTex", import_tex("T_Skid", False))
mel.set_material_instance_texture_parameter_value(mi_skid, "NormalTex", import_tex("T_Skid_N", True))
mel.set_material_instance_scalar_parameter_value(mi_skid, "Rough", 0.92)
eal.save_loaded_asset(mi_skid)
mi_patch = unreal.load_asset(f"{MATS}/MI_Patch")
mi_manhole = unreal.load_asset(f"{MATS}/MI_Manhole")

xf = street.get_cul_de_sac_transform()
C = xf.translation
base_yaw = xf.rotation.rotator().yaw
R = street.get_editor_property("cul_de_sac_radius")


def at_polar(ang, r):
    a = math.radians(base_yaw + ang)
    p = C + unreal.Vector(math.cos(a) * r, math.sin(a) * r, 0)
    p.z = street.get_ground_z(p) + 15
    return p


def decal(label, mi, p, size, yaw, sort=0):
    a = eas.spawn_actor_from_class(unreal.DecalActor, p, unreal.Rotator(roll=0, pitch=-90, yaw=yaw))
    dc = a.decal
    dc.set_decal_material(mi)
    dc.set_editor_property("decal_size", unreal.Vector(60, size[0] * 0.5, size[1] * 0.5))
    dc.set_editor_property("fade_screen_size", 0.002)
    dc.set_editor_property("sort_order", sort)
    a.set_actor_label(label)
    a.tags = [TAG]
    a.set_folder_path(FOLDER)
    return a


rnd = random.Random(99)
# Big patches of newer asphalt (utility trench repairs), under everything else.
for i, (ang, r, w, h, rot) in enumerate(((35, 650, 520, 300, 12), (200, 520, 640, 260, 75), (300, 820, 380, 340, -20))):
    decal(f"CulDeSac_Patch_{i + 1}", mi_patch, at_polar(ang, r), (w, h), base_yaw + ang + rot, 0)
# Donut marks over the middle.
decal("CulDeSac_TireMarks", mi_skid, at_polar(0, 80), (1900, 1900), base_yaw + 20, 2)
# Two manholes; the second one breathes a little steam.
mh = [at_polar(120, 430), at_polar(250, 700)]
for i, p in enumerate(mh):
    decal(f"CulDeSac_Manhole_{i + 1}", mi_manhole, p, (80, 80), rnd.uniform(0, 360), 3)

steam_sys = unreal.load_asset("/Game/StarterContent/Particles/P_Steam_Lit")
p = mh[1] - unreal.Vector(0, 0, 14)
e = eas.spawn_actor_from_class(unreal.Emitter, p, unreal.Rotator(roll=0, pitch=90, yaw=0))   # the starter steam jets along +X
e.set_actor_label("CulDeSac_ManholeSteam")
e.tags = [TAG]
e.set_folder_path(FOLDER)
pc = e.get_component_by_class(unreal.ParticleSystemComponent)
pc.set_template(steam_sys)
e.set_actor_scale3d(unreal.Vector(0.9, 0.7, 0.7))      # x = up (emitter pitched), y/z = spread
# A second, slower wisp offset a little so the plume reads as one billowing column.
e2 = eas.spawn_actor_from_class(unreal.Emitter, p + unreal.Vector(12, -8, 0), unreal.Rotator(roll=0, pitch=88, yaw=30))
e2.set_actor_label("CulDeSac_ManholeSteam_2")
e2.tags = [TAG]
e2.set_folder_path(FOLDER)
e2.get_component_by_class(unreal.ParticleSystemComponent).set_template(steam_sys)
e2.set_actor_scale3d(unreal.Vector(1.3, 0.9, 0.9))

# Helpers (materials, BoxKit Site) shared with park_church.py; its own TAG/folder are overridden in spawn below.
_src = open(r"C:/Projects/UE/rc1/Tools/park_church.py").read()
exec(_src[:_src.index("def frame(s, d):")])
TAG = "RC_CulDeSacWear"
mat("cone_orange", color_mi("MI_Cone_Orange", (0.9, 0.22, 0.02)))
mat("cone_white", glow_mi("MI_Cone_Reflective", (0.85, 0.85, 0.85), 0.15))
mat("lantern", glow_mi("MI_Glow_PorchLantern", (1.0, 0.78, 0.45), 6.0), collide=False, shadow=False)


def kit(label, site, loc, yaw, folder):
    a = site.spawn(label, loc, yaw)
    a.tags = [TAG]
    a.set_folder_path(folder)
    return a


# Traffic cones around the steaming manhole: each a separate small actor.
for i in range(4):
    cs = Site()
    cs.box("rubber", -19, 19, -19, 19, 0, 4)
    cs.cbox("cone_orange", (0, 0, 39), (30, 30, 70), shape=2)
    for z, r in ((28, 9.6), (46, 7.4)):
        cs.cbox("cone_white", (0, 0, z), (r * 2, r * 2, 8), shape=1)
    ang = 45 + i * 90 + rnd.uniform(-12, 12)
    q = mh[1] + unreal.Vector(math.cos(math.radians(ang)) * 110, math.sin(math.radians(ang)) * 110, 0)
    q.z = street.get_ground_z(q)
    kit(f"TrafficCone_{i + 1}", cs, q, rnd.uniform(0, 360), FOLDER + "/Props")

# House_10 (end of the cul-de-sac): a floodlight under the eave aimed at the road, the kind that stays on all night.
house = [a for a in eas.get_all_level_actors() if a.get_actor_label() == "House_10"][0]
hl, hyaw = house.get_actor_location(), house.get_actor_rotation().yaw
HD, DOOR_X = 450.0, -200.0


def hw(x, y, z):
    r = math.radians(hyaw)
    return hl + unreal.Vector(x * math.cos(r) - y * math.sin(r), x * math.sin(r) + y * math.cos(r), z)


ls = Site()
ls.box("iron", 150, 190, -HD - 12, -HD, 470, 490)                        # floodlight housing under the eave
ls.cbox("lantern", (170, -HD - 14, 478), (30, 4, 14))
kit("House_10_PorchLights", ls, hl, hyaw, "Lot_10")
fl = eas.spawn_actor_from_class(unreal.SpotLight, hw(170, -HD - 25, 470), unreal.Rotator(roll=0, pitch=-17, yaw=hyaw - 90))
fl.set_actor_label("House_10_Floodlight")
fl.tags = [TAG]
fl.set_folder_path("Lot_10")
sc = fl.get_component_by_class(unreal.SpotLightComponent)
sc.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
sc.set_editor_property("intensity", 1800.0)
sc.set_editor_property("attenuation_radius", 4200.0)
sc.set_editor_property("outer_cone_angle", 58.0)
sc.set_editor_property("inner_cone_angle", 25.0)
sc.set_editor_property("light_color", unreal.Color(r=255, g=228, b=190, a=255))
sc.set_editor_property("cast_shadows", True)
print("cul-de-sac wear placed; saved:", unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())

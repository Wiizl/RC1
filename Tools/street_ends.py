"""Street ends and road wear. Run after the Street actor exists (its cul-de-sac and crossing are built by the
Street itself, see ASuburbStreet bCulDeSac / bIntersection). This script:
- makes M_SignalLens and places four blinking-yellow traffic lights at the crossing,
- makes the road decal material (M_RoadDecal + MI_Pothole/MI_Manhole/MI_Patch, textures from make_road_decals.js),
- scatters potholes, asphalt patches and manhole covers on the road as decals (no geometry, very cheap).
Safe to re-run. exec(open(r"C:/Projects/UE/rc1/Tools/street_ends.py").read())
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
TAG = "RC_StreetEnds"
street = [a for a in eas.get_all_level_actors() if a.get_class().get_name() == "SuburbStreet"][0]


def clear():
    for a in eas.get_all_level_actors():
        if TAG in [str(t) for t in a.tags]:
            eas.destroy_actor(a)


def tagged(a, folder):
    a.tags = list(a.tags) + [TAG]
    a.set_folder_path(folder)
    return a


def fresh_material(name):
    path = f"{MATS}/{name}"
    if eal.does_asset_exist(path):
        m = unreal.load_asset(path)
        mel.delete_all_material_expressions(m)
        return m
    return at.create_asset(name, MATS, unreal.Material, unreal.MaterialFactoryNew())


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
        tex.set_editor_property("flip_green_channel", True)
    eal.save_loaded_asset(tex)
    return tex


def scalar(m, name, value, x, y):
    p = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, x, y)
    p.set_editor_property("parameter_name", name)
    p.set_editor_property("default_value", value)
    return p


# --- Signal lens ----------------------------------------------------------------------------------------------
lens = fresh_material("M_SignalLens")
col = mel.create_material_expression(lens, unreal.MaterialExpressionVectorParameter, -600, 0)
col.set_editor_property("parameter_name", "Color")
col.set_editor_property("default_value", unreal.LinearColor(1, 0.6, 0.05, 1))
glow = scalar(lens, "Glow", 20.0, -600, 200)
em = mel.create_material_expression(lens, unreal.MaterialExpressionMultiply, -300, 100)
mel.connect_material_expressions(col, "", em, "A")
mel.connect_material_expressions(glow, "", em, "B")
mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
dim = mel.create_material_expression(lens, unreal.MaterialExpressionMultiply, -300, -100)
mel.connect_material_expressions(col, "", dim, "A")
dim.set_editor_property("const_b", 0.03)
mel.connect_material_property(dim, "", unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(scalar(lens, "Rough", 0.15, -300, 300), "", unreal.MaterialProperty.MP_ROUGHNESS)
mel.recompile_material(lens)
eal.save_loaded_asset(lens)

# --- Road decal material ----------------------------------------------------------------------------------------
dm = fresh_material("M_RoadDecal")
dm.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
dm.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
tex_c = import_tex("T_Pothole", False)
tex_n = import_tex("T_Pothole_N", True)
cs = mel.create_material_expression(dm, unreal.MaterialExpressionTextureSampleParameter2D, -700, 0)
cs.set_editor_property("parameter_name", "ColorTex")
cs.set_editor_property("texture", tex_c)
ns = mel.create_material_expression(dm, unreal.MaterialExpressionTextureSampleParameter2D, -700, 300)
ns.set_editor_property("parameter_name", "NormalTex")
ns.set_editor_property("texture", tex_n)
ns.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
mel.connect_material_property(cs, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
op = mel.create_material_expression(dm, unreal.MaterialExpressionMultiply, -300, 150)
mel.connect_material_expressions(cs, "A", op, "A")
mel.connect_material_expressions(scalar(dm, "Opacity", 1.0, -500, 200), "", op, "B")
mel.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
mel.connect_material_property(ns, "RGB", unreal.MaterialProperty.MP_NORMAL)
mel.connect_material_property(scalar(dm, "Rough", 0.85, -300, 450), "", unreal.MaterialProperty.MP_ROUGHNESS)
mel.recompile_material(dm)
eal.save_loaded_asset(dm)


def decal_instance(name, tex, rough, metal=False):
    path = f"{MATS}/{name}"
    mi = unreal.load_asset(path) if eal.does_asset_exist(path) else at.create_asset(
        name, MATS, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", dm)
    mel.set_material_instance_texture_parameter_value(mi, "ColorTex", import_tex(tex, False))
    mel.set_material_instance_texture_parameter_value(mi, "NormalTex", import_tex(tex + "_N", True))
    mel.set_material_instance_scalar_parameter_value(mi, "Rough", rough)
    eal.save_loaded_asset(mi)
    return mi


mi_pothole = decal_instance("MI_Pothole", "T_Pothole", 0.45)   # a little wet at the bottom
mi_manhole = decal_instance("MI_Manhole", "T_Manhole", 0.55)
mi_patch = decal_instance("MI_Patch", "T_Patch", 0.8)
mi_drain = decal_instance("MI_Drain", "T_Drain", 0.6)

clear()

# --- Traffic lights -------------------------------------------------------------------------------------------
TL = unreal.load_class(None, "/Script/RC1.TrafficLight")
xf = street.get_intersection_transform()
O = xf.translation
_yaw = math.radians(xf.rotation.rotator().yaw)   # (Rotator.get_forward_vector() came back flipped here)
X = unreal.Vector(math.cos(_yaw), math.sin(_yaw), 0)
Y = unreal.Vector(-math.sin(_yaw), math.cos(_yaw), 0)
curb = street.get_editor_property("curb_height")
# NB: unary minus on unreal.Vector negates in place, so build the four directions explicitly.
dirs = [unreal.Vector(X.x, X.y, 0), unreal.Vector(Y.x, Y.y, 0), unreal.Vector(-X.x, -X.y, 0), unreal.Vector(-Y.x, -Y.y, 0)]
for k, v in enumerate(dirs):          # direction the cars travel
    right = unreal.Vector(-v.y, v.x, 0)
    pos = O + v * 620.0 + right * 620.0 + unreal.Vector(0, 0, curb)
    face = -v
    yaw = math.degrees(math.atan2(face.y, face.x))
    a = eas.spawn_actor_from_class(TL, pos, unreal.Rotator(0, 0, yaw))
    a.set_actor_label(f"TrafficLight_{k + 1}")
    tagged(a, "Street/Crossing")

# --- Decals -----------------------------------------------------------------------------------------------------
L = street.street_length()
S0 = street.get_road_start_s()   # paved road range (the street can end before the spline does)
S1 = street.get_road_end_s()
half = street.get_editor_property("road_half_width")
rnd = random.Random(2024)


def decal(label, mi, s, d, size, yaw_extra=0.0):
    p = street.street_point(s, d)
    yaw = street.street_rotation(s).yaw + yaw_extra
    a = eas.spawn_actor_from_class(unreal.DecalActor, p, unreal.Rotator(roll=0, pitch=-90, yaw=yaw))
    dc = a.decal
    dc.set_decal_material(mi)
    dc.set_editor_property("decal_size", unreal.Vector(40, size[0] * 0.5, size[1] * 0.5))
    dc.set_editor_property("fade_screen_size", 0.002)
    a.set_actor_label(label)
    tagged(a, "Street/RoadWear")


n = 0
for i in range(14):                      # potholes, mostly near the edges where they'd form
    s = rnd.uniform(S0 + 300, S1 - 300)
    d = rnd.choice([-1, 1]) * rnd.uniform(half * 0.35, half - 50)
    sz = rnd.uniform(90, 170)
    decal(f"Pothole_{i + 1}", mi_pothole, s, d, (sz, sz * rnd.uniform(0.7, 1.1)), rnd.uniform(0, 360))
for i in range(7):                       # patches of newer asphalt
    s = rnd.uniform(S0 + 300, S1 - 300)
    d = rnd.choice([-1, 1]) * rnd.uniform(60, half - 130)
    decal(f"Patch_{i + 1}", mi_patch, s, d, (rnd.uniform(150, 320), rnd.uniform(90, 180)), rnd.choice([0, 90]) + rnd.uniform(-4, 4))
for i, s in enumerate([S0 + 900 + k * 4300 for k in range(7)]):   # manholes in the lanes
    if s < S1 - 400:
        decal(f"Manhole_{i + 1}", mi_manhole, s + rnd.uniform(-300, 300), rnd.choice([-1, 1]) * rnd.uniform(140, 200), (80, 80), rnd.uniform(0, 360))
# Storm drains (clear of driveways) and two with puddles: grates in the gutter against the curb, alternating sides.
exec(open(r"C:/Projects/UE/rc1/Tools/storm_drains.py", encoding="utf-8").read())

# --- Railway past the crossing --------------------------------------------------------------------------------
# Straight ahead from the crossing: a level crossing with closed barriers, the line running off to the horizon
# both ways. The track carries an invisible wall along its whole length, so the player can't get past it.
RAIL_AHEAD = 5500.0      # from the crossing center along the through road, out where the ground is flat
yaw_x = math.degrees(math.atan2(X.y, X.x))
E = half + street.get_editor_property("corner_radius")
rc = O + X * RAIL_AHEAD
rc.z = street.get_ground_z(rc) if hasattr(street, "get_ground_z") else rc.z
track = eas.spawn_actor_from_class(unreal.load_class(None, "/Script/RC1.RailTrack"), rc, unreal.Rotator(roll=0, pitch=0, yaw=yaw_x + 90))
track.set_editor_property("half_length", 300000.0)
track.set_actor_label("RailTrack")
tagged(track, "Street/Railway")
GATE = unreal.load_class(None, "/Script/RC1.RailCrossingGate")
arm = half + 40
for side, ahead, face in ((1, -800.0, 180.0), (-1, 800.0, 0.0)):   # near side right lane, far side its right lane
    p = rc + X * ahead + Y * (side * (half + 70))
    p.z = street.get_ground_z(p) if hasattr(street, "get_ground_z") else p.z
    g = eas.spawn_actor_from_class(GATE, p, unreal.Rotator(roll=0, pitch=0, yaw=yaw_x + face))
    g.set_editor_property("arm_length", arm)
    g.set_editor_property("glow", 12.0)
    g.set_editor_property("light_intensity", 0.8)
    g.set_actor_label("CrossingGate_" + ("Near" if ahead < 0 else "Far"))
    tagged(g, "Street/Railway")
houses = [a for a in eas.get_all_level_actors() if a.get_class().get_name() == "SuburbHouse"]
print("closest house to the track:", round(min(abs((h.get_actor_location() - rc).dot(X)) for h in houses)))

print("street ends saved:", unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())

"""Builds /Game/Suburb/Lvl_Suburb: a street with 10 walk-in houses, yards and props.

Run inside the Unreal editor (Python):  exec(open(r"C:/Projects/UE/rc1/Tools/build_suburb.py").read())
Safe to re-run: it rebuilds the level from scratch.
"""
import random
import unreal

LEVEL = "/Game/Suburb/Lvl_Suburb"
MAT_DIR = "/Game/Suburb/Materials"

# Must match the presets in SuburbHouse.cpp: W, D, garage side, garage width, front door x, porch.
PRESETS = {
    0: (1400, 1000, 1, 650, -300, False),
    1: (1200, 1000, 0, 0, 400, True),
    2: (1000, 900, 0, 0, -200, True),
    3: (1300, 1000, -1, 650, -450, False),
    4: (900, 800, 0, 0, -150, False),
    5: (1400, 1100, 1, 700, 500, False),
    6: (1300, 900, -1, 600, 150, False),
    7: (900, 1100, 0, 0, 250, True),
    8: (1600, 900, 1, 650, 0, False),
    9: (1200, 1000, -1, 650, -400, False),
}
LOT_X = [-5200, -2600, 0, 2600, 5200]
FRONT_LINE = 1150  # distance from the road center to each house's front wall
BACK_FENCE = 3500
CURVED_STREET = True  # False = the original straight street with flat lots

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assets = unreal.AssetToolsHelpers.get_asset_tools()
MEL = unreal.MaterialEditingLibrary

HOUSE = unreal.load_class(None, "/Script/RC1.SuburbHouse")
PROP = unreal.load_class(None, "/Script/RC1.SuburbProp")
GAMEMODE = unreal.load_class(None, "/Script/RC1.SuburbGameMode")
P = unreal.SuburbPropType


def ensure_glass():
    path = MAT_DIR + "/M_Glass"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return
    mat = assets.create_asset("M_Glass", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("two_sided", True)
    col = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -400, -100)
    col.set_editor_property("constant", unreal.LinearColor(0.55, 0.7, 0.8, 1.0))
    MEL.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    op = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, 100)
    op.set_editor_property("r", 0.22)
    MEL.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
    rough = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, 200)
    rough.set_editor_property("r", 0.05)
    MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(path)


def rerun(a):
    if hasattr(a, "rerun_construction_scripts"):
        a.rerun_construction_scripts()


def spawn(cls, loc, yaw=0.0, label=None, folder=None):
    a = eas.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(0.0, 0.0, yaw))
    if label:
        a.set_actor_label(label)
    if folder:
        a.set_folder_path(folder)
    return a


def prop(kind, loc, yaw=0.0, size=None, color=None, seed=None, folder="Props", label=None):
    a = spawn(PROP, loc, yaw, label, folder)
    a.set_editor_property("type", kind)
    if size is not None:
        a.set_editor_property("size", unreal.Vector(*size))
    if color is not None:
        a.set_editor_property("color", unreal.LinearColor(*color, 1.0))
    a.set_editor_property("seed", seed if seed is not None else random.randint(1, 99999))
    rerun(a)
    return a


def open_level():
    if unreal.EditorAssetLibrary.does_asset_exist(LEVEL):
        les.load_level(LEVEL)
        for a in eas.get_all_level_actors():
            eas.destroy_actor(a)
    else:
        les.new_level(LEVEL, False)


def lighting():
    sun = spawn(unreal.DirectionalLight, (0, 0, 2000), 0, "Sun", "Lighting")
    sun.set_actor_rotation(unreal.Rotator(0.0, -42.0, 35.0), False)
    lc = sun.get_component_by_class(unreal.DirectionalLightComponent)
    lc.set_editor_property("intensity", 9.0)
    lc.set_editor_property("atmosphere_sun_light", True)
    lc.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    spawn(unreal.SkyAtmosphere, (0, 0, 0), 0, "SkyAtmosphere", "Lighting")
    sky = spawn(unreal.SkyLight, (0, 0, 500), 0, "SkyLight", "Lighting")
    sc = sky.get_component_by_class(unreal.SkyLightComponent)
    sc.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    sc.set_editor_property("real_time_capture", True)
    fog = spawn(unreal.ExponentialHeightFog, (0, 0, 0), 0, "HeightFog", "Lighting")
    fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fc.set_editor_property("fog_density", 0.008)
    ppv = spawn(unreal.PostProcessVolume, (0, 0, 0), 0, "PostProcess", "Lighting")
    ppv.set_editor_property("unbound", True)
    s = ppv.get_editor_property("settings")
    s.set_editor_property("override_auto_exposure_min_brightness", True)
    s.set_editor_property("auto_exposure_min_brightness", -1.5)
    s.set_editor_property("override_auto_exposure_max_brightness", True)
    s.set_editor_property("auto_exposure_max_brightness", 12.0)
    ppv.set_editor_property("settings", s)


def street():
    prop(P.GROUND, (0, 0, 0), size=(60000, 60000, 0), color=(0.2, 0.36, 0.12), folder="Street", label="Grass")
    if CURVED_STREET:
        return  # road, sidewalks, lamps etc. come from street_layout.py
    prop(P.ROAD, (0, 0, 0), size=(15000, 800, 0), folder="Street", label="Road")
    for s in (-1, 1):
        prop(P.SIDEWALK, (0, s * 500, 0), size=(15000, 200, 0), folder="Street", label="Sidewalk_%s" % ("N" if s > 0 else "S"))
        for x in range(-6500, 6600, 1300):
            prop(P.LAMP_POST, (x, s * 580, 15), yaw=-90 if s > 0 else 90, folder="Street")
    prop(P.HYDRANT, (-3900, 640, 0), folder="Street")
    prop(P.HYDRANT, (3900, -640, 0), folder="Street")
    # Parked cars along the curb.
    for (x, s, c) in [(-3900, 1, (0.8, 0.75, 0.6)), (1300, 1, (0.15, 0.45, 0.3)), (-1300, -1, (0.85, 0.85, 0.88)), (6500, -1, (0.5, 0.1, 0.1))]:
        prop(P.CAR, (x, s * 270, 0), yaw=0 if s > 0 else 180, color=c, folder="Street")


def lot(index, preset, cx, side):
    """side = +1 north of the road (front faces -Y), -1 south (front faces +Y)."""
    W, D, gs, gw, door_x, porch = PRESETS[preset]
    yaw = 0.0 if side > 0 else 180.0
    flip = 1 if side > 0 else -1  # local x -> world x
    # Center main block + garage on the lot.
    offset_local = -gs * gw * 0.5
    hx = cx + flip * offset_local
    hy = side * (FRONT_LINE + D * 0.5)
    folder = "Lot_%d" % index
    house = spawn(HOUSE, (hx, hy, 0), yaw, "House_%d" % index, folder)
    house.set_editor_property("preset", preset)
    rerun(house)
    if CURVED_STREET:
        return house  # street_layout.py places the house and its yard on the curved street

    def world_x(local_x):
        return hx + flip * local_x

    front = side * FRONT_LINE
    walk_start = side * (FRONT_LINE + (270 if porch else 70))
    # Front walk from the door to the sidewalk.
    dx = world_x(door_x)
    y0, y1 = side * 600, walk_start
    prop(P.PATH, (dx, (y0 + y1) * 0.5, 0), size=(120, abs(y1 - y0), 0), color=(0.62, 0.58, 0.52), folder=folder)
    prop(P.MAILBOX, (dx + 120, side * 660, 0), yaw=90 if side < 0 else -90, color=(0.2, 0.2, 0.22), folder=folder)
    # Driveway to the garage (or a short parking pad for houses without one).
    if gs != 0:
        gx = world_x(gs * (W * 0.5 + gw * 0.5))
        prop(P.DRIVEWAY, (gx, side * (600 + FRONT_LINE) * 0.5, 0), size=(340, FRONT_LINE - 600, 0), folder=folder)
        prop(P.TRASH_CAN, (gx + flip * gs * 210, front + side * -30, 0), color=(0.12, 0.3, 0.16), folder=folder)
        prop(P.TRASH_CAN, (gx + flip * gs * 210, front + side * -110, 0), color=(0.15, 0.2, 0.45), folder=folder)
    # Front yard planting.
    rnd = random.Random(index * 31 + 7)
    for k in range(2):
        tx = cx + rnd.choice([-1, 1]) * rnd.uniform(800, 1100)
        if gs != 0 and abs(tx - world_x(gs * (W * 0.5 + gw * 0.5))) < 400:
            tx = cx - (tx - cx)
        prop(P.TREE if rnd.random() < 0.7 else P.PINE_TREE, (tx, side * rnd.uniform(800, 950), 0), folder=folder)
    for bx in (-W * 0.5 + 120, W * 0.5 - 120):
        if abs(bx - door_x) > 250:
            prop(P.BUSH, (world_x(bx), front - side * 70, 0), folder=folder)
    prop(P.FLOWERS, (world_x(door_x + (180 if door_x < 0 else -180)), front - side * 60, 0), size=(160, 60, 0), folder=folder)

    # Backyard: fences with an open gap by the house, a picnic table and a tree.
    lx0, lx1 = cx - 1290, cx + 1290
    yb = side * BACK_FENCE
    prop(P.FENCE, (cx, yb, 0), size=(2580, 0, 0), color=(0.92, 0.92, 0.9), folder=folder)
    for fx in (lx0, lx1):
        ys = side * (FRONT_LINE + D + 300)
        prop(P.FENCE, (fx, (ys + yb) * 0.5, 0), yaw=90, size=(abs(yb - ys), 0, 0), color=(0.92, 0.92, 0.9), folder=folder)
    back = side * (FRONT_LINE + D)
    prop(P.PICNIC_TABLE, (cx + rnd.uniform(-500, 500), back + side * 700, 0), yaw=rnd.uniform(-20, 20), folder=folder)
    prop(P.TREE, (cx + rnd.choice([-1, 1]) * 900, back + side * 1300, 0), folder=folder)
    prop(P.FLOWERS, (cx + rnd.uniform(-700, 700), yb - side * 120, 0), size=(400, 100, 0), folder=folder)
    return house


def build():
    random.seed(4242)
    ensure_glass()
    open_level()
    lighting()
    street()
    houses = []
    for i, cx in enumerate(LOT_X):
        houses.append(lot(i, i, cx, 1))
    for i, cx in enumerate(LOT_X):
        houses.append(lot(5 + i, 5 + i, cx, -1))
    ps = spawn(unreal.PlayerStart, (-1300, -480, 80), 90, "PlayerStart")
    ws = unreal.EditorLevelLibrary.get_editor_world().get_world_settings()
    ws.set_editor_property("default_game_mode", GAMEMODE)
    les.save_current_level()
    return len(houses)


print("houses built:", build())

# Starter Content foliage + wardrobe Blueprint (also refreshes houses and saves).
exec(open(r"C:/Projects/UE/rc1/Tools/add_followups.py").read())
exec(open(r"C:/Projects/UE/rc1/Tools/night_lighting.py").read())
exec(open(r"C:/Projects/UE/rc1/Tools/moon_halo.py").read())
exec(open(r"C:/Projects/UE/rc1/Tools/night_sky.py").read())
if CURVED_STREET:
    # Curved road, hillside lots with stone walls/stairs, Street_Light_A_05 lamps (moves houses, re-places yards).
    exec(open(r"C:/Projects/UE/rc1/Tools/street_layout.py").read())

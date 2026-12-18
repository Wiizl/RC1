"""Cul-de-sac end of the street: a playground at the PlayerStart corner (+ side), a church on a raised lot with stone
stairs and a schedule board (- side), and one more house at the end of the cul-de-sac.
Playground and church are BoxKit actors (C++), the church hill is a street lot, the house is a SuburbHouse.
Safe to re-run. exec(open(r"C:/Projects/UE/rc1/Tools/park_church.py").read())
"""
import math
import unreal

eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
MATS = "/Game/Suburb/Materials"
TAG = "RC_ParkChurch"
KIT = unreal.load_class(None, "/Script/RC1.BoxKit")
HOUSE = unreal.load_class(None, "/Script/RC1.SuburbHouse")
street = [a for a in eas.get_all_level_actors() if a.get_class().get_name() == "SuburbStreet"][0]

# Layout (street coords: S along the road, D across it; + side is the PlayerStart side).
PLAY_S, PLAY_D = 7125.0, 1550.0            # playground center
CH_S0, CH_S1, CH_WALK = 6700.0, 9800.0, 8250.0
CH_HEIGHT = 380.0                          # church yard above the street
CH_D = -2450.0                             # church center (- side)
NEW_HOUSE_PRESET = 2


def color_mi(name, color):
    path = f"{MATS}/{name}"
    mi = unreal.load_asset(path) if eal.does_asset_exist(path) else at.create_asset(
        name, MATS, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", unreal.load_asset("/Engine/BasicShapes/BasicShapeMaterial"))
    mel.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(*color, 1))
    eal.save_loaded_asset(mi)
    return mi


def glow_mi(name, color, glow):
    path = f"{MATS}/{name}"
    mi = unreal.load_asset(path) if eal.does_asset_exist(path) else at.create_asset(
        name, MATS, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", unreal.load_asset(f"{MATS}/M_SignalLens"))
    mel.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(*color, 1))
    mel.set_material_instance_scalar_parameter_value(mi, "Glow", glow)
    eal.save_loaded_asset(mi)
    return mi


M, MAT_LIST, COLLIDE, SHADOW = {}, [], [], []


def mat(key, asset, collide=True, shadow=True):
    M[key] = len(MAT_LIST)
    MAT_LIST.append(asset)
    COLLIDE.append(collide)
    SHADOW.append(shadow)


mat("mulch", color_mi("MI_Park_Mulch", (0.2, 0.12, 0.07)))
mat("timber", color_mi("MI_Park_Timber", (0.38, 0.24, 0.13)))
mat("sand", color_mi("MI_Park_Sand", (0.62, 0.52, 0.34)))
mat("red", color_mi("MI_Park_Red", (0.6, 0.06, 0.04)))
mat("blue", color_mi("MI_Park_Blue", (0.05, 0.18, 0.55)))
mat("yellow", color_mi("MI_Park_Yellow", (0.75, 0.55, 0.05)))
mat("green", color_mi("MI_Park_Green", (0.08, 0.4, 0.15)))
mat("steel", color_mi("MI_Park_Steel", (0.45, 0.47, 0.5)))
mat("iron", color_mi("MI_Park_Iron", (0.05, 0.05, 0.055)))
mat("rubber", color_mi("MI_Park_Rubber", (0.04, 0.04, 0.04)))
mat("chain", color_mi("MI_Park_Chain", (0.5, 0.5, 0.52)), collide=False)
mat("stone", color_mi("MI_Church_Stone", (0.5, 0.48, 0.44)))
mat("stone_dark", color_mi("MI_Church_StoneDark", (0.32, 0.3, 0.28)))
mat("slate", color_mi("MI_Church_Slate", (0.1, 0.1, 0.12)))
mat("door", color_mi("MI_Church_Door", (0.2, 0.1, 0.05)))
mat("gold", color_mi("MI_Church_Gold", (0.7, 0.55, 0.2)))
mat("board", color_mi("MI_Church_Board", (0.05, 0.08, 0.15)))
mat("glass_amber", glow_mi("MI_Glow_Stained_Amber", (1.0, 0.6, 0.2), 1.2), shadow=False)
mat("glass_blue", glow_mi("MI_Glow_Stained_Blue", (0.25, 0.4, 1.0), 1.2), shadow=False)
mat("glass_red", glow_mi("MI_Glow_Stained_Red", (1.0, 0.15, 0.12), 1.2), shadow=False)
mat("lamp", glow_mi("MI_Glow_ParkLamp", (1.0, 0.9, 0.7), 4.0), collide=False, shadow=False)
text_mat = unreal.load_asset(f"{MATS}/M_SignText")


class Site:
    """Boxes, lights and texts in the kit's local frame (x along the street, y away from it, z up)."""

    def __init__(self):
        self.boxes, self.lights, self.texts = [], [], []

    def box(self, key, x0, x1, y0, y1, z0, z1, shape=0, rot=None):
        b = unreal.KitBox()
        b.center = unreal.Vector((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2)
        b.size = unreal.Vector(abs(x1 - x0), abs(y1 - y0), abs(z1 - z0))
        if rot:
            b.rotation = rot
        b.material = M[key]
        b.shape = shape
        self.boxes.append(b)
        return b

    def cbox(self, key, c, size, rot=None, shape=0):
        b = unreal.KitBox()
        b.center = unreal.Vector(*c)
        b.size = unreal.Vector(*size)
        if rot:
            b.rotation = rot
        b.material = M[key]
        b.shape = shape
        self.boxes.append(b)
        return b

    def pipe(self, key, p0, p1, d):
        """Cylinder from p0 to p1 (3-tuples), diameter d."""
        dx, dy, dz = p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]
        ln = math.sqrt(dx * dx + dy * dy + dz * dz)
        pitch = -math.degrees(math.acos(max(-1.0, min(1.0, dz / ln))))
        yaw = math.degrees(math.atan2(dy, dx)) if abs(dx) + abs(dy) > 1e-3 else 0.0
        return self.cbox(key, ((p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2, (p0[2] + p1[2]) / 2), (d, d, ln),
                         unreal.Rotator(roll=0, pitch=pitch, yaw=yaw), shape=1)

    def light(self, x, y, z, cd, radius, color=(1, 0.92, 0.8), spot=0.0, shadows=False):
        l = unreal.KitLight()
        l.location = unreal.Vector(x, y, z)
        l.intensity = cd
        l.radius = radius
        l.color = unreal.LinearColor(*color, 1)
        l.spot_angle = spot
        l.shadows = shadows
        self.lights.append(l)

    def text(self, s, x, y, z, face_yaw, height, color):
        t = unreal.KitText()
        t.text = s
        t.location = unreal.Vector(x, y, z)
        t.rotation = unreal.Rotator(roll=0, pitch=0, yaw=face_yaw)
        t.height = height
        t.color = unreal.Color(*color)
        self.texts.append(t)

    def spawn(self, label, loc, yaw):
        a = eas.spawn_actor_from_class(KIT, loc, unreal.Rotator(roll=0, pitch=0, yaw=yaw))
        a.set_actor_label(label)
        a.set_editor_property("materials", MAT_LIST)
        a.set_editor_property("material_collides", COLLIDE)
        a.set_editor_property("material_shadows", SHADOW)
        a.set_editor_property("text_material", text_mat)
        a.set_contents(self.boxes, self.lights, self.texts)
        a.tags = [TAG]
        a.set_folder_path("Street/ParkChurch")
        return a


def frame(s, d):
    """World location and yaw of a kit whose local x runs along +S and local y points away from the road."""
    p = street.street_point(s, d)
    a = street.street_rotation(s).yaw
    yaw = a if d > 0 else a + 180.0          # on the - side, turn round so +y still points away from the road
    return p, yaw


for a in eas.get_all_level_actors():
    if TAG in [str(t) for t in a.tags]:
        eas.destroy_actor(a)

# =================================================================================================================
# Playground (+ side, around PlayerStart)
# =================================================================================================================
pg = Site()
HX, HY = 600.0, 750.0                       # half extents: x along the street, y away from it (y = -HY is street side)
pg.box("mulch", -HX, HX, -HY, HY, -5, 4)
for x0, x1, y0, y1 in ((-HX, HX, -HY, -HY + 15), (-HX, HX, HY - 15, HY), (-HX, -HX + 15, -HY, HY), (HX - 15, HX, -HY, HY)):
    pg.box("timber", x0, x1, y0, y1, 0, 14)                                         # timber edging
# Low iron fence with a gate gap on the street side (by the PlayerStart).
GATE_X0, GATE_X1 = -420.0, -150.0
def fence_run(p0, p1):
    n = max(1, int(math.hypot(p1[0] - p0[0], p1[1] - p0[1]) / 200))
    for k in range(n + 1):
        t = k / n
        x, y = p0[0] + (p1[0] - p0[0]) * t, p0[1] + (p1[1] - p0[1]) * t
        pg.pipe("iron", (x, y, 0), (x, y, 100), 7)
    pg.pipe("iron", (p0[0], p0[1], 95), (p1[0], p1[1], 95), 5)
    pg.pipe("iron", (p0[0], p0[1], 40), (p1[0], p1[1], 40), 4)
fence_run((-HX + 8, -HY + 8), (GATE_X0, -HY + 8))
fence_run((GATE_X1, -HY + 8), (HX - 8, -HY + 8))
fence_run((HX - 8, -HY + 8), (HX - 8, HY - 8))
fence_run((HX - 8, HY - 8), (-HX + 8, HY - 8))
fence_run((-HX + 8, HY - 8), (-HX + 8, -HY + 8))

# Swing set: two A-frames and a top beam, three swings.
SX0, SX1, SY, ST = 100.0, 540.0, -330.0, 250.0
for x in (SX0, SX1):
    pg.pipe("blue", (x, SY - 110, 0), (x, SY, ST), 9)
    pg.pipe("blue", (x, SY + 110, 0), (x, SY, ST), 9)
    pg.pipe("blue", (x, SY - 55, ST / 2), (x, SY + 55, ST / 2), 5)
pg.pipe("blue", (SX0 - 15, SY, ST), (SX1 + 15, SY, ST), 11)
for k, seat in enumerate(("rubber", "red", "rubber")):
    x = SX0 + 90 + k * 130
    for dx in (-24, 24):
        pg.pipe("chain", (x + dx, SY, ST - 4), (x + dx, SY, 52), 2)
    pg.box(seat, x - 28, x + 28, SY - 11, SY + 11, 46, 52)

# Sandbox with a few toys.
BX0, BX1, BY0, BY1 = -560.0, -180.0, -120.0, 240.0
for x0, x1, y0, y1 in ((BX0, BX1, BY0, BY0 + 15), (BX0, BX1, BY1 - 15, BY1), (BX0, BX0 + 15, BY0, BY1), (BX1 - 15, BX1, BY0, BY1)):
    pg.box("timber", x0, x1, y0, y1, 0, 32)
for x, y in ((BX0, BY0), (BX1, BY0), (BX0, BY1), (BX1, BY1)):
    pg.box("timber", x - 2, x + 2, y - 2, y + 2, 0, 34)
pg.box("timber", BX0, BX1, BY0, BY0 + 30, 30, 34)                                 # seat board along the front edge
pg.box("sand", BX0 + 15, BX1 - 15, BY0 + 15, BY1 - 15, 0, 22)
pg.cbox("sand", (-300, 120, 22), (110, 90, 26), shape=3)                            # sand heap
pg.cbox("red", (-470, 40, 30), (16, 16, 16), shape=1)                               # bucket
pg.cbox("yellow", (-430, 160, 23), (30, 8, 2), rot=unreal.Rotator(roll=0, pitch=0, yaw=35))   # spade
pg.cbox("blue", (-260, -20, 27), (20, 20, 10), shape=1)                             # sand mould

# Climbing pipes: a cube frame (3 x 2 bays) and an arch ladder next to it.
JX0, JY0, B, H = -560.0, 360.0, 110.0, 200.0
xs = [JX0 + k * B for k in range(4)]
ys = [JY0 + k * B for k in range(3)]
for x in xs:
    for y in ys:
        pg.pipe("red", (x, y, 0), (x, y, H), 6)
for z in (70, 140, H):
    for y in ys:
        pg.pipe("yellow" if z < H else "red", (xs[0], y, z), (xs[-1], y, z), 4.5)
    for x in xs:
        pg.pipe("yellow" if z < H else "red", (x, ys[0], z), (x, ys[-1], z), 4.5)
for k in range(1, 6):                                                               # monkey-bar rungs on top
    x = xs[0] + k * (xs[-1] - xs[0]) / 6
    pg.pipe("steel", (x, ys[0], H), (x, ys[-1], H), 3.5)
# Arch ladder (half-ring of pipe) along x.
AX, AY0, AY1, AR = 230.0, 300.0, 400.0, 150.0
prev = None
for k in range(13):
    a = math.pi * k / 12
    p = (AX - AR * math.cos(a), 0, AR * math.sin(a))
    if prev:
        for y in (AY0, AY1):
            pg.pipe("green", (prev[0], y, prev[2]), (p[0], y, p[2]), 6)
    if 0 < k < 12:
        pg.pipe("yellow", (p[0], AY0, p[2]), (p[0], AY1, p[2]), 3.5)
    prev = p

p_loc, p_yaw = frame(PLAY_S, PLAY_D)
p_loc.z = street.get_ground_z(p_loc)
for lx, ly in ((-HX + 40, HY - 40), (HX - 40, -HY + 40)):
    pg.pipe("iron", (lx, ly, 0), (lx, ly, 380), 12)
    pg.cbox("lamp", (lx, ly, 395), (40, 40, 40), shape=3)
    pg.light(lx, ly, 360, 14, 1100)
playground = pg.spawn("Playground", p_loc, p_yaw)


def kit_world(loc, yaw, lx, ly):
    """World point of a kit-local (lx, ly), on the ground."""
    r = math.radians(yaw)
    p = loc + unreal.Vector(lx * math.cos(r) - ly * math.sin(r), lx * math.sin(r) + ly * math.cos(r), 0)
    p.z = street.get_ground_z(p)
    return p


# Park benches and a bin: each its own actor, so they can be moved around like the cars.
def bench_kit(label, lx, ly, face_yaw):
    b = Site()
    for k in range(3):                                   # seat slats (bench faces local +x)
        b.box("timber", -25 + k * 18, -11 + k * 18, -85, 85, 43, 47)
    for k in range(2):                                   # back slats, leaning back
        b.cbox("timber", (-32 - k * 3, 0, 62 + k * 18), (3, 170, 12), unreal.Rotator(roll=0, pitch=12, yaw=0))
    for e in (-70, 70):                                  # cast iron ends
        b.box("iron", -25, 25, e - 3, e + 3, 0, 44)
        b.cbox("iron", (-32, e, 55), (5, 6, 60), unreal.Rotator(roll=0, pitch=12, yaw=0))
    b.spawn(label, kit_world(p_loc, p_yaw, lx, ly), p_yaw + face_yaw).set_folder_path("Street/ParkChurch/Props")


bench_kit("Playground_Bench_1", 250, HY - 90, -90)
bench_kit("Playground_Bench_2", -120, HY - 90, -90)
bench_kit("Playground_Bench_3", HX - 90, 170, 180)
bench_kit("Playground_Bench_4", HX - 90, 470, 180)
PROP = unreal.load_class(None, "/Script/RC1.SuburbProp")
for i, (lx, ly) in enumerate(((-HX + 90, -HY + 150), (HX - 110, -HY + 230))):
    t = eas.spawn_actor_from_class(PROP, kit_world(p_loc, p_yaw, lx, ly), unreal.Rotator(roll=0, pitch=0, yaw=p_yaw))
    t.set_actor_label("Playground_Bin_%d" % (i + 1))
    t.set_folder_path("Street/ParkChurch/Props")
    t.tags = [TAG]
    t.set_editor_property("type", unreal.SuburbPropType.TRASH_CAN)
    t.set_editor_property("color", unreal.LinearColor(0.08, 0.3, 0.12, 1))

# =================================================================================================================
# Church on a hill toward the end of the map (- side, past the cul-de-sac): a smooth terrain hill, a path of
# steps up the slope, the church with a nave you can walk into and a bell tower with stairs to the belfry.
# =================================================================================================================
mat("tile", color_mi("MI_Church_Tile", (0.36, 0.33, 0.29)))
mat("carpet", color_mi("MI_Church_Carpet", (0.35, 0.03, 0.04)))
mat("pew", color_mi("MI_Church_Pew", (0.16, 0.08, 0.04)))
mat("cloth", color_mi("MI_Church_Cloth", (0.85, 0.84, 0.8)))
mat("flame", glow_mi("MI_Glow_Candle", (1.0, 0.7, 0.3), 6.0), collide=False, shadow=False)

# Old version: raised lot with a retaining wall.
street.set_editor_property("lots", [l for l in street.get_editor_property("lots")
                                    if not (l.side == -1 and abs(l.s_start - 6700.0) < 1 and abs(l.s_end - 9800.0) < 1)])
HILL_S, HILL_D, HILL_H = 5000.0, -5000.0, 320.0
hill = unreal.StreetHill()
hill.s, hill.d, hill.top_radius, hill.falloff, hill.height = HILL_S, HILL_D, 1700.0, 2100.0, HILL_H
street.set_editor_property("hills", [hill])

ch = Site()
c_loc, c_yaw = frame(HILL_S, HILL_D)
c_loc.z = street.get_ground_z(c_loc)
print("church ground z", c_loc.z)
# Local frame: x across, y away from the road; facade at Y0 faces -y (toward the cul-de-sac).
NW, NL, WH, WT = 820.0, 1800.0, 720.0, 40.0
Y0, Y1 = -NL / 2, NL / 2
TOP = 30 + WH
ch.box("stone_dark", -NW / 2 - 560, NW / 2 + 40, Y0 - 40, Y1 + 40, -150, 30)       # plinth (nave + tower)
ch.box("tile", -NW / 2 + WT, NW / 2 - WT, Y0 + WT, Y1 - WT, 30, 31)               # floor
ch.box("carpet", -80, 80, Y0 + WT, Y1 - WT - 350, 31, 32)                           # aisle runner
# Facade with an open doorway (doors swung inward) and a rose window.
ch.box("stone", -NW / 2, -100, Y0, Y0 + WT, 30, TOP)
ch.box("stone", 100, NW / 2, Y0, Y0 + WT, 30, TOP)
ch.box("stone", -100, 100, Y0, Y0 + WT, 340, TOP)
ch.box("stone_dark", -125, -100, Y0 - 20, Y0, 30, 360)                              # door surround
ch.box("stone_dark", 100, 125, Y0 - 20, Y0, 30, 360)
ch.box("stone_dark", -125, 125, Y0 - 20, Y0, 352, 372)
ch.box("door", -100, 100, Y0 - 20, Y0 + WT, 340, 352)
for sx in (-1, 1):
    ch.box("door", sx * 100 - (8 if sx > 0 else 0), sx * 100 + (0 if sx > 0 else 8), Y0 + WT, Y0 + WT + 95, 30, 330)
for y, face in ((Y0 - 4, 0), (Y0 + WT + 4, 1)):
    ch.cbox("glass_blue", (0, y, 560), (180, 180, 8), unreal.Rotator(roll=90, pitch=0, yaw=0), shape=1)
ch.cbox("stone_dark", (0, Y0 - 2, 560), (210, 210, 6), unreal.Rotator(roll=90, pitch=0, yaw=0), shape=1)
ch.box("stone", -NW / 2, NW / 2, Y1 - WT, Y1, 30, TOP)                             # back wall
# Side walls with tall stained windows; the tower stands against the front of the left wall.
TW_OUT = 460.0
TOWER_Y1 = Y0 + TW_OUT
WIN_Y = [Y0 + 300 + k * 300 for k in range(5)]
COLORS = ("glass_amber", "glass_blue", "glass_red", "glass_amber", "glass_blue")
for sgn in (-1, 1):
    x0, x1 = (-NW / 2, -NW / 2 + WT) if sgn < 0 else (NW / 2 - WT, NW / 2)
    wins = [y for y in WIN_Y if not (sgn < 0 and y < TOWER_Y1 + 60)]
    if sgn < 0:                                          # door into the tower at the front end (z 30..220)
        ch.box("stone", x0, x1, Y0 + WT, Y0 + WT + 5, 30, 220)
        ch.box("stone", x0, x1, Y0 + WT + 95, Y1 - WT, 30, 220)
    else:
        ch.box("stone", x0, x1, Y0 + WT, Y1 - WT, 30, 220)
    ch.box("stone", x0, x1, Y0 + WT, Y1 - WT, 560, TOP)
    edges = [Y0 + WT] + [v for y in wins for v in (y - 45, y + 45)] + [Y1 - WT]
    for k in range(0, len(edges), 2):
        a, b = edges[k], edges[k + 1]
        ch.box("stone", x0, x1, a, b, 220, 560)
    for i, y in enumerate(wins):
        c = COLORS[WIN_Y.index(y)]
        xm = (x0 + x1) / 2
        ch.box(c, xm - 3, xm + 3, y - 45, y + 45, 220, 560)
        xo = x1 + 1 if sgn > 0 else x0 - 1
        ch.cbox(c, (xo, y, 560), (90, 90, 6), unreal.Rotator(roll=0, pitch=90, yaw=0), shape=1)
        ch.box("stone_dark", xo - 6, xo + 6, y - 55, y + 55, 210, 222)
    for y in WIN_Y[:-1]:
        if sgn < 0 and y < TOWER_Y1:
            continue
        xb = sgn * (NW / 2 + 30)
        ch.box("stone_dark", xb - 30, xb + 30, y + 150 - 30, y + 150 + 30, 30, 520)  # buttresses
# Roof: steep slabs, stone gables front and back.
PITCH = 52.0
half = NW / 2 + 50
slab_len = half / math.cos(math.radians(PITCH))
rise = half * math.tan(math.radians(PITCH))
for sgn in (-1, 1):
    ch.cbox("slate", (sgn * half / 2, 0, TOP + rise / 2), (slab_len + 20, NL + 80, 18), unreal.Rotator(roll=0, pitch=-sgn * PITCH, yaw=0))
for k in range(12):
    t0 = k / 12
    w = NW * (1 - t0)
    for y in (Y0 + WT / 2, Y1 - WT / 2):
        ch.box("stone", -w / 2, w / 2, y - WT / 2, y + WT / 2, TOP + rise * t0 - 2, TOP + rise * (t0 + 1 / 12))
ch.box("gold", -5, 5, Y1 - 5, Y1 + 5, TOP + rise, TOP + rise + 160)
ch.box("gold", -40, 40, Y1 - 5, Y1 + 5, TOP + rise + 100, TOP + rise + 114)
# Interior: pews, altar, candles, cross, chandeliers.
for row in range(7):
    y = Y0 + 330 + row * 165
    for sgn in (-1, 1):
        xa, xb = sgn * 100, sgn * 360
        lo, hi = min(xa, xb), max(xa, xb)
        ch.box("pew", lo, hi, y - 22, y + 22, 72, 78)                                 # seat
        ch.box("pew", lo, hi, y + 22, y + 28, 72, 130)                                # back
        for e in (lo, hi - 6):
            ch.box("pew", e, e + 6, y - 24, y + 28, 30, 110)                          # ends
AL0 = Y1 - WT - 360
ch.box("stone", -NW / 2 + WT, NW / 2 - WT, AL0, Y1 - WT, 30, 70)                     # chancel step
ch.box("stone", -NW / 2 + WT, NW / 2 - WT, AL0 - 40, AL0, 30, 50)
ch.box("cloth", -110, 110, AL0 + 130, AL0 + 210, 70, 170)                            # altar
for x in (-80, 80):
    ch.cbox("cloth", (x, AL0 + 170, 185), (8, 8, 30), shape=1)
    ch.cbox("flame", (x, AL0 + 170, 205), (6, 6, 10), shape=3)
ch.box("gold", -8, 8, Y1 - WT - 6, Y1 - WT, 200, 470)                               # cross on the back wall
ch.box("gold", -60, 60, Y1 - WT - 6, Y1 - WT, 390, 406)
ch.box("pew", -180, -130, AL0 - 30, AL0 + 20, 70, 190)                               # lectern
for y in (Y0 + 450, 0, Y1 - 600):
    ch.pipe("iron", (0, y, TOP + rise - 40), (0, y, 600), 3)
    ch.cbox("flame", (0, y, 590), (50, 50, 30), shape=3)
    ch.light(0, y, 560, 20, 1100, color=(1.0, 0.78, 0.5))
ch.light(0, AL0 + 170, 260, 8, 500, color=(1.0, 0.7, 0.4))

# Bell tower (front-left), hollow, with stairs winding up the inside walls to the belfry.
GAP = 70.0                                                  # tower stands clear of the nave roof eave
TX1 = -NW / 2 - GAP - 35                                    # inner x range
TX0 = TX1 - (TW_OUT - 70)
TY0, TY1 = Y0 + 35, Y0 + TW_OUT - 35                       # inner y range
TCX, TCY = (TX0 + TX1) / 2, (TY0 + TY1) / 2
I = (TX1 - TX0) / 2                                         # inner half size
SW, RISE, TREAD, NSTEP = 90.0, 20.0, 30.0, 7
BF = 30 + 8 * NSTEP * RISE                                  # belfry floor after two turns
for x0, x1, y0, y1 in ((TX0 - 35, TX0, Y0, Y0 + TW_OUT), (TX0 - 35, TX1 + 35, Y0, TY0), (TX0 - 35, TX1 + 35, TY1, Y0 + TW_OUT)):
    ch.box("stone", x0, x1, y0, y1, 30, BF)
D0, D1 = Y0 + WT + 5, Y0 + WT + 95                            # doorway from the nave, through a short passage
ch.box("stone", TX1, TX1 + 35, Y0, D0, 30, BF)
ch.box("stone", TX1, TX1 + 35, D1, Y0 + TW_OUT, 30, BF)
ch.box("stone", TX1, TX1 + 35, D0, D1, 240, BF)
ch.box("stone", TX1 + 35, -NW / 2, D0 - 25, D0, 30, 260)
ch.box("stone", TX1 + 35, -NW / 2, D1, D1 + 25, 30, 260)
ch.box("slate", TX1 + 35, -NW / 2, D0 - 35, D1 + 35, 240, 262)
for z in (420, 760, 1000):                                                          # slit windows
    ch.box("glass_amber", TX0 - 36, TX0 + 1, TCY - 20, TCY + 20, z, z + 110)
ch.light(TCX, TCY, 600, 10, 900, color=(1.0, 0.8, 0.55))
corners = [(I - SW / 2, -I + SW / 2), (I - SW / 2, I - SW / 2), (-I + SW / 2, I - SW / 2), (-I + SW / 2, -I + SW / 2)]
h = 30.0
flights = []
for f in range(8):
    c0, c1 = corners[f % 4], corners[(f + 1) % 4]
    dx, dy = (c1[0] - c0[0]), (c1[1] - c0[1])
    ln = math.hypot(dx, dy)
    ux, uy = dx / ln, dy / ln
    for k in range(NSTEP):
        h += RISE
        a = SW / 2 + k * TREAD
        px, py = c0[0] + ux * (a + TREAD / 2), c0[1] + uy * (a + TREAD / 2)
        sx, sy = (TREAD if ux else SW), (SW if ux else TREAD)
        ch.box("stone_dark", TCX + px - sx / 2, TCX + px + sx / 2, TCY + py - sy / 2, TCY + py + sy / 2, h - 30, h)
    flights.append(f % 4)
    if f < 7:                                               # landing at the next corner
        ch.box("stone_dark", TCX + c1[0] - SW / 2, TCX + c1[0] + SW / 2, TCY + c1[1] - SW / 2, TCY + c1[1] + SW / 2, h - 30, h)
# Belfry floor: the middle, the east strip and the two east corners (the last three flights rise through the rest).
ch.box("stone_dark", TCX - I + SW, TCX + I, TCY - I + SW, TCY + I - SW, BF - 30, BF)
ch.box("stone_dark", TCX + I - SW, TCX + I, TCY - I, TCY + I, BF - 30, BF)
# Railings along the edges of the floor over the stair well.
ch.pipe("iron", (TCX - I + SW, TCY - I + SW, BF + 100), (TCX - I + SW, TCY + I - SW, BF + 100), 5)
ch.pipe("iron", (TCX - I + SW, TCY + I - SW, BF + 100), (TCX + I - SW, TCY + I - SW, BF + 100), 5)
ch.pipe("iron", (TCX - I + SW, TCY - I + SW, BF + 100), (TCX + I - SW - SW, TCY - I + SW, BF + 100), 5)
for x, y in ((TCX - I + SW, TCY - I + SW), (TCX - I + SW, TCY + I - SW), (TCX + I - SW, TCY + I - SW), (TCX + I - 2 * SW, TCY - I + SW)):
    ch.pipe("iron", (x, y, BF), (x, y, BF + 100), 5)
# Open belfry: corner piers, waist-high parapets, a cap, bell and spire.
OX0, OX1, OY0, OY1 = TX0 - 35, TX1 + 35, Y0, Y0 + TW_OUT
for x in (OX0, OX1 - 70):
    for y in (OY0, OY1 - 70):
        ch.box("stone", x, x + 70, y, y + 70, BF, BF + 300)
ch.box("stone", OX0, OX1, OY0, OY0 + 35, BF, BF + 100)
ch.box("stone", OX0, OX1, OY1 - 35, OY1, BF, BF + 100)
ch.box("stone", OX0, OX0 + 35, OY0, OY1, BF, BF + 100)
ch.box("stone", OX1 - 35, OX1, OY0, OY1, BF, BF + 100)
for x0, x1, y0, y1 in ((OX0 - 15, OX1 + 15, OY0 - 15, OY0 + 35), (OX0 - 15, OX1 + 15, OY1 - 35, OY1 + 15),
                       (OX0 - 15, OX0 + 35, OY0, OY1), (OX1 - 35, OX1 + 15, OY0, OY1)):
    ch.box("stone_dark", x0, x1, y0, y1, BF - 10, BF + 10)                         # cornice ring (stair well stays open)
ch.box("stone_dark", OX0 - 15, OX1 + 15, OY0 - 15, OY1 + 15, BF + 300, BF + 335)
ch.pipe("iron", (OX0 + 35, TCY, BF + 280), (OX1 - 35, TCY, BF + 280), 12)             # bell beam
ch.cbox("gold", (TCX, TCY, BF + 205), (110, 110, 120), shape=2)                     # bell
ch.cbox("slate", (TCX, TCY, BF + 335 + 450), (TW_OUT + 20, TW_OUT + 20, 900), shape=2)  # spire
ch.box("gold", TCX - 5, TCX + 5, TCY - 5, TCY + 5, BF + 1225, BF + 1425)
ch.box("gold", TCX - 45, TCX + 45, TCY - 5, TCY + 5, BF + 1345, BF + 1359)
ch.light(TCX, TCY, BF + 250, 6, 600, color=(1.0, 0.85, 0.6))

# Porch landing, then a path of steps down the slope toward the cul-de-sac.
ch.box("stone_dark", -NW / 2 - 60, NW / 2 + 60, Y0 - 300, Y0, -150, 30)
for k in range(3):
    ch.box("stone_dark", -220, 220, Y0 - 300 - (k + 1) * 32, Y0 - 300 - k * 32, -150, 30 - (k + 1) * 8)
ch.light(-200, Y0 - 250, 950, 35, 1600, color=(1.0, 0.9, 0.75), spot=40)
ch.light(200, Y0 - 250, 950, 35, 1600, color=(1.0, 0.9, 0.75), spot=40)
ch.light(0, Y0 - 80, 360, 10, 600, color=(1.0, 0.8, 0.55))


def ground_rel(lx, ly):
    return kit_world(c_loc, c_yaw, lx, ly).z - c_loc.z


cds_c = street.get_cul_de_sac_transform().translation
bulb_edge = street.get_editor_property("cul_de_sac_radius") + 210.0
PATH_Y0 = Y0 - 300 - 3 * 32
PATH_Y1 = PATH_Y0
while (kit_world(c_loc, c_yaw, 0, PATH_Y1) - cds_c).length() > bulb_edge + 20 and PATH_Y1 > -6000:
    PATH_Y1 -= 10
QUANT = 16.0
group = None
groups = []
y = PATH_Y0
while y > PATH_Y1:
    g = ground_rel(0, y)
    top = math.ceil(g / QUANT) * QUANT
    if group and abs(group[2] - top) < 1:
        group[1] = y - 10
        group[3] = min(group[3], g)
    else:
        group = [y, y - 10, top, g]
        groups.append(group)
    y -= 10
for ya, yb, top, gmin in groups:
    ch.box("stone", -130, 130, yb, ya, gmin - 40, top + 2)
n_lamps = max(2, int((PATH_Y0 - PATH_Y1) / 600))
for k in range(n_lamps):
    ly = PATH_Y0 - (k + 0.5) * (PATH_Y0 - PATH_Y1) / n_lamps
    sx = -1 if k % 2 else 1
    gz = ground_rel(sx * 200, ly)
    ch.pipe("iron", (sx * 200, ly, gz), (sx * 200, ly, gz + 380), 12)
    ch.cbox("lamp", (sx * 200, ly, gz + 395), (40, 40, 40), shape=3)
    ch.light(sx * 200, ly, gz + 360, 14, 1100)
print("path steps", len(groups), "from", PATH_Y0, "to", PATH_Y1)
church = ch.spawn("Church", c_loc, c_yaw)

# Schedule board at the foot of the steps, facing the cul-de-sac.
sg = Site()
sg.box("iron", -75, -69, -4, 4, 0, 200)
sg.box("iron", 69, 75, -4, 4, 0, 200)
sg.box("board", -90, 90, -6, 6, 80, 200)
sg.box("door", -100, 100, -14, 14, 200, 210)
sg.box("gold", -90, 90, -8, -6, 194, 196)
for k, line in enumerate(("HILLSIDE CHURCH", "SUNDAY MASS  9:00 & 11:00", "WEDNESDAY PRAYER  19:00",
                          "CONFESSION  SAT 17:00", "ALL ARE WELCOME")):
    sg.text(line, 0, -8, 180 - k * 22 - (6 if k else 0), -90, 15 if k == 0 else 11, (255, 230, 170) if k in (0, 4) else (235, 235, 235))
sg.light(0, -60, 230, 3, 250, color=(1.0, 0.9, 0.7), spot=60)
sign = sg.spawn("ChurchScheduleSign", kit_world(c_loc, c_yaw, 260, PATH_Y1 + 120), c_yaw)


# =================================================================================================================
# One more house at the end of the cul-de-sac, facing back up the street.
# =================================================================================================================
for a in eas.get_all_level_actors():
    if a.get_actor_label() == "House_10":
        eas.destroy_actor(a)
cds = street.get_cul_de_sac_transform()
C = cds.translation
a = math.radians(street.street_rotation(street.get_road_start_s()).yaw)
dir_s = unreal.Vector(math.cos(a), math.sin(a), 0)
R = street.get_editor_property("cul_de_sac_radius")
HD = 450.0                                   # preset 2: 1000 x 900
front = R + 210 + 650                        # bulb + sidewalk + front yard
hpos = C - unreal.Vector(dir_s.x * (front + HD), dir_s.y * (front + HD), 0)
hpos.z = street.get_ground_z(hpos)
house = eas.spawn_actor_from_class(HOUSE, hpos, unreal.Rotator(roll=0, pitch=0, yaw=math.degrees(a) + 90.0))
house.set_actor_label("House_10")
house.set_folder_path("Lot_10")
house.tags = [TAG]
house.set_editor_property("preset", NEW_HOUSE_PRESET)
# Front walk from the porch to the bulb's sidewalk, and a couple of trees.
door_local_x = -200.0
lx = unreal.Vector(math.cos(math.radians(math.degrees(a) + 90.0)), math.sin(math.radians(math.degrees(a) + 90.0)), 0)
door_w = hpos + lx * door_local_x
walk_a = door_w + dir_s * (HD + 270)
walk_b = C - dir_s * (R + 200)
walk_b = walk_b + lx * door_local_x
strips = [s for s in street.get_editor_property("strips") if (s.a - walk_a).length() > 5]
st = unreal.StreetStrip()
st.a = walk_a
st.b = walk_b
st.width = 120.0
st.driveway = False
strips.append(st)
street.set_editor_property("strips", strips)
PROP = unreal.load_class(None, "/Script/RC1.SuburbProp")
for k, off in enumerate((-700.0, 650.0)):
    tp = hpos + dir_s * (HD + 350) + lx * off
    tp.z = street.get_ground_z(tp)
    t = eas.spawn_actor_from_class(PROP, tp, unreal.Rotator(roll=0, pitch=0, yaw=k * 70.0))
    t.set_actor_label("House_10_Tree%d" % k)
    t.set_folder_path("Lot_10")
    t.tags = [TAG]
    t.set_editor_property("type", unreal.SuburbPropType.TREE if k == 0 else unreal.SuburbPropType.PINE_TREE)

# Grass has to regrow around the new things.
grass = [a for a in eas.get_all_level_actors() if a.get_class().get_name() == "GrassField"]
for g in grass:
    g.set_editor_property("rebuild", True)
print("park/church/house saved:", unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())

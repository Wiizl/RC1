"""Corner shops at the crossing: a 24/7 convenience store with a parking lot (PlayerStart corner) and a gas station
on the opposite corner with driveways to both roads. Each is one BoxKit actor (C++), built from data here.
Safe to re-run. exec(open(r"C:/Projects/UE/rc1/Tools/shops.py").read())
"""
import math
import unreal

eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
MATS = "/Game/Suburb/Materials"
TAG = "RC_Shops"
street = [a for a in eas.get_all_level_actors() if a.get_class().get_name() == "SuburbStreet"][0]
KIT = unreal.load_class(None, "/Script/RC1.BoxKit")

xf = street.get_intersection_transform()
O = xf.translation
YAW = xf.rotation.rotator().yaw
_r = math.radians(YAW)
AX = unreal.Vector(math.cos(_r), math.sin(_r), 0)
AY = unreal.Vector(-math.sin(_r), math.cos(_r), 0)
W = street.get_editor_property("road_half_width")          # 390
SWO = street.get_editor_property("sidewalk_outer")         # 600
LOT_Z = 17.0                                                # lot surface: just over the sidewalk


def world(lx, ly, lz=0.0):
    return O + AX * lx + AY * ly + unreal.Vector(0, 0, lz)


def street_d(lx, ly):
    return street.to_street_coords(world(lx, ly)).y


# --- Materials -------------------------------------------------------------------------------------------------
def color_mi(name, color, rough=None):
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


def glass_material():
    path = f"{MATS}/M_ShopGlass"
    if eal.does_asset_exist(path):
        m = unreal.load_asset(path)
        mel.delete_all_material_expressions(m)
    else:
        m = at.create_asset("M_ShopGlass", MATS, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    c = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 0)
    c.set_editor_property("constant", unreal.LinearColor(0.05, 0.08, 0.09, 1))
    mel.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    o = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -400, 200)
    o.set_editor_property("r", 0.18)
    mel.connect_material_property(o, "", unreal.MaterialProperty.MP_OPACITY)
    r = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -400, 300)
    r.set_editor_property("r", 0.04)
    mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    s = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -400, 400)
    s.set_editor_property("r", 0.9)
    mel.connect_material_property(s, "", unreal.MaterialProperty.MP_SPECULAR)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


M = {}
MAT_LIST = []
COLLIDE = []
SHADOW = []


def mat(key, asset, collide=True, shadow=True):
    M[key] = len(MAT_LIST)
    MAT_LIST.append(asset)
    COLLIDE.append(collide)
    SHADOW.append(shadow)


mat("asphalt", unreal.load_asset("/Game/Suburb/Materials/MI_Road_FabAsphalt"))   # same world-tiled asphalt as the road
mat("concrete", color_mi("MI_Lot_Concrete", (0.42, 0.41, 0.39)))
mat("paint", color_mi("MI_Lot_Paint", (0.75, 0.75, 0.7)), collide=False, shadow=False)
mat("wall", color_mi("MI_Store_Wall", (0.55, 0.5, 0.42)))
mat("trim", color_mi("MI_Store_Trim", (0.12, 0.13, 0.14)))
mat("glass", glass_material(), shadow=False)
mat("floor", color_mi("MI_Store_Floor", (0.6, 0.6, 0.58)))
mat("shelf", color_mi("MI_Store_Shelf", (0.5, 0.52, 0.55)))
mat("goods_r", color_mi("MI_Goods_Red", (0.5, 0.08, 0.06)), shadow=False)
mat("goods_y", color_mi("MI_Goods_Yellow", (0.6, 0.45, 0.08)), shadow=False)
mat("goods_b", color_mi("MI_Goods_Blue", (0.08, 0.2, 0.5)), shadow=False)
mat("ceiling", glow_mi("MI_Glow_Ceiling", (1.0, 0.97, 0.9), 6.0), collide=False, shadow=False)
mat("sign_red", glow_mi("MI_Glow_SignRed", (0.9, 0.06, 0.04), 1.6), shadow=False)
mat("sign_white", glow_mi("MI_Glow_SignWhite", (1.0, 1.0, 0.95), 2.5), shadow=False)
mat("sign_green", glow_mi("MI_Glow_SignGreen", (0.05, 0.75, 0.25), 2.0), shadow=False)
mat("canopy", color_mi("MI_Gas_Canopy", (0.7, 0.7, 0.7)))
mat("gas_green", color_mi("MI_Gas_Green", (0.03, 0.3, 0.12)))
mat("pump", color_mi("MI_Gas_Pump", (0.75, 0.75, 0.72)))
mat("dark", color_mi("MI_Gas_Dark", (0.02, 0.02, 0.02)))
mat("pole", color_mi("MI_Lot_Pole", (0.25, 0.25, 0.26)))
mat("vend_red", color_mi("MI_Vend_Red", (0.55, 0.04, 0.03)))
mat("vend_blue", color_mi("MI_Vend_Blue", (0.04, 0.12, 0.45)))
mat("vend_white", color_mi("MI_Vend_White", (0.8, 0.8, 0.78)))
mat("vend_panel", glow_mi("MI_Glow_VendPanel", (0.85, 0.92, 1.0), 3.0), shadow=False)
mat("vend_panel_warm", glow_mi("MI_Glow_VendPanelWarm", (1.0, 0.85, 0.6), 3.0), shadow=False)

def sign_text_material():
    """The engine text material (distance-field font, mask from the font) made unlit and glowing: vertex color x Glow."""
    path = f"{MATS}/M_SignText"
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    m = eal.duplicate_asset("/Engine/EngineMaterials/DefaultTextMaterialOpaque", path)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    vc = unreal.find_object(None, f"{path}.M_SignText:MaterialExpressionVertexColor_0")
    glow = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -600, 300)
    glow.set_editor_property("parameter_name", "Glow")
    glow.set_editor_property("default_value", 3.0)
    mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, 300)
    mel.connect_material_expressions(vc, "", mul, "A")
    mel.connect_material_expressions(glow, "", mul, "B")
    mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


text_mat = sign_text_material()


# --- Builders (local coords of the crossing: x along the main street toward the crossing, y to its left) ---------
class Site:
    def __init__(self):
        self.boxes, self.lights, self.texts = [], [], []

    def box(self, key, x0, x1, y0, y1, z0, z1, shape=0):
        b = unreal.KitBox()
        b.center = unreal.Vector((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2)
        b.size = unreal.Vector(abs(x1 - x0), abs(y1 - y0), abs(z1 - z0))
        b.material = M[key]
        b.shape = shape
        self.boxes.append(b)
        return b

    def beam(self, key, p0, p1, width, thick):
        """Box from p0 to p1 (3-tuples), e.g. a driveway ramp."""
        dx, dy, dz = p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]
        h = math.hypot(dx, dy)
        b = unreal.KitBox()
        b.center = unreal.Vector((p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2, (p0[2] + p1[2]) / 2 - thick / 2)
        b.size = unreal.Vector(math.hypot(h, dz), width, thick)
        b.rotation = unreal.Rotator(roll=0, pitch=math.degrees(math.atan2(dz, h)), yaw=math.degrees(math.atan2(dy, dx)))
        b.material = M[key]
        self.boxes.append(b)

    def light(self, x, y, z, cd, radius, color=(1, 0.95, 0.85), spot=0.0, shadows=False):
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

    def driveway_y(self, x0, x1, y_lot, side):
        """Driveway onto the main street: from the lot edge (y_lot) out to the road, ramped over the curb."""
        xc = (x0 + x1) / 2
        # Find where this x meets the sidewalk/road (the street curves, so search along y).
        y_walk, y_road = None, None
        y = y_lot
        for _ in range(400):
            d = abs(street_d(xc, y))
            if y_walk is None and d <= SWO:
                y_walk = y
            if d <= W:
                y_road = y
                break
            y -= side * 10
        ramp_end = y_road + side * 90                 # ramp up over the gutter and curb
        self.box("concrete", x0, x1, min(y_lot, ramp_end), max(y_lot, ramp_end), -15, LOT_Z)
        for k in range(int((x1 - x0) / 100)):
            xa = x0 + 50 + k * 100
            self.beam("concrete", (xa, y_road - side * 70, 2.0), (xa, ramp_end, LOT_Z), 100.5, 20)

    def driveway_x(self, y0, y1, x_lot):
        """Driveway onto the cross street (runs along y at x = 0): from the lot (x_lot < 0) to its road edge."""
        x_road = -W
        ramp_end = x_road - 90
        self.box("concrete", x_lot, ramp_end, min(y0, y1), max(y0, y1), -15, LOT_Z)
        lo, hi = min(y0, y1), max(y0, y1)
        for k in range(int((hi - lo) / 100)):
            ya = lo + 50 + k * 100
            self.beam("concrete", (x_road + 70, ya, 2.0), (ramp_end, ya, LOT_Z), 100.5, 20)

    def spawn(self, label):
        a = eas.spawn_actor_from_class(KIT, O, unreal.Rotator(roll=0, pitch=0, yaw=YAW))
        a.set_actor_label(label)
        a.set_editor_property("materials", MAT_LIST)
        a.set_editor_property("material_collides", COLLIDE)
        a.set_editor_property("material_shadows", SHADOW)
        a.set_editor_property("text_material", text_mat)
        a.set_contents(self.boxes, self.lights, self.texts)
        a.tags = [TAG]
        a.set_folder_path("Street/Shops")
        return a


for a in eas.get_all_level_actors():
    if TAG in [str(t) for t in a.tags]:
        eas.destroy_actor(a)

# =================================================================================================================
# Convenience store, +y corner. Building at the back facing the main street, parking in front.
# =================================================================================================================
s = Site()
LX0, LX1, LY0, LY1 = -3500.0, -1000.0, 1220.0, 3700.0
s.box("asphalt", LX0, LX1, LY0, LY1, -15, LOT_Z)
BX0, BX1, BY0, BY1, BH = -3300.0, -1500.0, 2650.0, 3600.0, 430.0
Z0 = LOT_Z
# Slab / walkway in front of the store.
s.box("concrete", BX0 - 100, BX1 + 100, BY0 - 260, BY0, LOT_Z, LOT_Z + 15)
F = Z0 + 15
# Walls: back, sides; front is glass between pillars.
s.box("wall", BX0, BX1, BY1 - 30, BY1, F, F + BH)
s.box("wall", BX0, BX0 + 30, BY0, BY1, F, F + BH)
s.box("wall", BX1 - 30, BX1, BY0, BY1, F, F + BH)
s.box("trim", BX0 - 20, BX1 + 20, BY0 - 20, BY1 + 20, F + BH, F + BH + 25)          # roof edge
s.box("wall", BX0 + 30, BX1 - 30, BY0 + 30, BY1 - 30, F + BH - 10, F + BH)        # roof (ceiling)
DX = (BX0 + BX1) / 2
DOOR_HALF = 110.0
for xa, xb in ((BX0, DX - DOOR_HALF), (DX + DOOR_HALF, BX1)):
    s.box("trim", xa, xb, BY0, BY0 + 30, F, F + 40)                                # kick plate under the glass
s.box("trim", BX0, BX1, BY0, BY0 + 30, F + 300, F + 330)                           # header over the glass
s.box("glass", BX0 + 30, DX - DOOR_HALF, BY0 + 10, BY0 + 18, F + 40, F + 300)
s.box("glass", DX + DOOR_HALF, BX1 - 30, BY0 + 10, BY0 + 18, F + 40, F + 300)
for x in [BX0 + 15] + [BX0 + 30 + k * 300 for k in range(1, 6)] + [BX1 - 15]:
    if abs(x - DX) > DOOR_HALF + 10:
        s.box("trim", x - 8, x + 8, BY0, BY0 + 30, F + 40, F + 300)                  # mullions
# Door frame posts; the automatic sliding door itself is its own actor (placed at the end).
s.box("trim", DX - DOOR_HALF - 12, DX - DOOR_HALF, BY0 - 5, BY0 + 30, F, F + 300)
s.box("trim", DX + DOOR_HALF, DX + DOOR_HALF + 12, BY0 - 5, BY0 + 30, F, F + 300)
s.box("trim", DX - DOOR_HALF, DX + DOOR_HALF, BY0 - 5, BY0 + 30, F + 282, F + 300)
DOORS = [(DX, BY0 + 14, F, 2 * DOOR_HALF, 270.0)]
# Sign band over the glass: red with white letters, plus "OPEN 24/7" over the door.
s.box("sign_red", BX0 + 60, BX1 - 60, BY0 - 12, BY0, F + 335, F + BH - 10)
s.text("QUIK STOP", (BX0 + BX1) / 2 - 300, BY0 - 14, F + 382, -90, 70, (255, 255, 245))
s.box("dark", DX + 250, DX + 650, BY0 - 14, BY0 - 2, F + 345, F + 420)
s.text("OPEN 24/7", DX + 450, BY0 - 16, F + 382, -90, 40, (60, 255, 120))
# Inside: floor, shelves with goods, counter, glowing ceiling panels, fridges along the back.
s.box("floor", BX0 + 30, BX1 - 30, BY0 + 30, BY1 - 30, F, F + 2)
for k in range(4):
    x = BX0 + 380 + k * 280
    s.box("shelf", x - 40, x + 40, BY0 + 300, BY1 - 250, F, F + 160)
    for j, g in enumerate(("goods_r", "goods_y", "goods_b")):
        s.box(g, x - 44, x + 44, BY0 + 300 + j * 130, BY0 + 400 + j * 130, F + 40 + j * 40, F + 70 + j * 40)
s.box("trim", BX1 - 500, BX1 - 120, BY0 + 150, BY0 + 230, F, F + 105)              # counter
s.box("shelf", BX0 + 60, BX1 - 60, BY1 - 110, BY1 - 30, F, F + 220)                # fridges
s.box("sign_white", BX0 + 80, BX1 - 80, BY1 - 112, BY1 - 108, F + 30, F + 210)     # lit fridge doors
for k in range(4):
    for j in range(2):
        x = BX0 + 260 + k * 420
        y = BY0 + 260 + j * 420
        s.box("ceiling", x - 80, x + 80, y - 30, y + 30, F + BH - 14, F + BH - 10)
s.light((BX0 + BX1) / 2 - 450, (BY0 + BY1) / 2, F + 380, 40, 1300)
s.light((BX0 + BX1) / 2 + 450, (BY0 + BY1) / 2, F + 380, 40, 1300)
s.light((BX0 + BX1) / 2, BY0 - 150, F + 320, 25, 1400, spot=70)                      # over the door / walkway
# Parking: spaces nose-in toward the store, painted lines, wheel stops.
for k in range(7):
    x = BX0 + 60 + k * 280
    s.box("paint", x - 6, x + 6, BY0 - 760, BY0 - 280, LOT_Z, LOT_Z + 0.6)
for k in range(6):
    x = BX0 + 200 + k * 280
    s.box("concrete", x - 80, x + 80, BY0 - 360, BY0 - 330, LOT_Z, LOT_Z + 12)
# Light pole at the front corner of the lot, and a small pylon sign by the road.
s.box("pole", -1250, -1230, 1300, 1320, LOT_Z, LOT_Z + 650, shape=1)
s.box("trim", -1300, -1180, 1250, 1370, LOT_Z + 640, LOT_Z + 660)
s.light(-1240, 1450, LOT_Z + 630, 18, 1500, spot=60)
s.box("pole", -2440, -2400, 1150, 1190, LOT_Z, LOT_Z + 320, shape=1)
s.box("sign_red", -2600, -2240, 1160, 1180, LOT_Z + 320, LOT_Z + 470)
s.text("24/7", -2420, 1157, LOT_Z + 395, -90, 80, (255, 255, 245))
s.text("24/7", -2420, 1183, LOT_Z + 395, 90, 80, (255, 255, 245))
# Vending machines on the side wall facing the cross road (highway), on a small concrete pad.
s.box("concrete", BX1, BX1 + 160, 2760, 3470, LOT_Z, LOT_Z + 15)
for k, (body, panel, accent) in enumerate((("vend_red", "vend_panel", "sign_white"), ("vend_blue", "vend_panel", "sign_white"),
                                           ("vend_white", "vend_panel_warm", "sign_red"), ("vend_red", "vend_panel_warm", "sign_white"))):
    y = 2850 + k * 170
    x0, x1 = BX1 + 5, BX1 + 90
    s.box(body, x0, x1, y - 50, y + 50, F, F + 195)                                   # cabinet
    s.box(panel, x1, x1 + 2, y - 44, y + 18, F + 75, F + 185)                          # lit drinks display
    s.box(accent, x1, x1 + 2, y - 44, y + 44, F + 186, F + 193)                        # lit header strip
    s.box("dark", x1, x1 + 3, y + 24, y + 42, F + 120, F + 160)                        # coin / card slot
    s.box("dark", x1, x1 + 3, y - 40, y + 40, F + 18, F + 48)                          # can drop
    for j in range(4):                                                                 # rows of cans on the lit display
        s.box("goods_r" if (j + k) % 3 == 0 else ("goods_y" if (j + k) % 3 == 1 else "goods_b"),
              x1 + 2, x1 + 4, y - 40, y + 14, F + 85 + j * 25, F + 100 + j * 25)
s.light(BX1 + 230, 3105, F + 120, 6, 500, color=(0.85, 0.92, 1.0))                     # glow on the pad

# Driveways onto the main street.
s.driveway_y(-2150, -1450, LY0, 1)
store = s.spawn("ConvenienceStore")

# =================================================================================================================
# Gas station, -y corner: canopy with pumps, small kiosk at the back, driveways onto both roads.
# =================================================================================================================
g = Site()
GX0, GX1, GY0, GY1 = -3600.0, -1000.0, -3700.0, -1050.0
g.box("asphalt", GX0, GX1, GY0, GY1, -15, LOT_Z)
CX, CY, CW, CD, CH = -2150.0, -2250.0, 1500.0, 1000.0, 520.0
for sx in (-1, 1):
    for sy in (-1, 1):
        g.box("canopy", CX + sx * (CW / 2 - 120) - 25, CX + sx * (CW / 2 - 120) + 25, CY + sy * (CD / 2 - 180) - 25, CY + sy * (CD / 2 - 180) + 25, LOT_Z, LOT_Z + CH)
g.box("canopy", CX - CW / 2, CX + CW / 2, CY - CD / 2, CY + CD / 2, LOT_Z + CH, LOT_Z + CH + 70)
g.box("gas_green", CX - CW / 2 - 4, CX + CW / 2 + 4, CY - CD / 2 - 4, CY + CD / 2 + 4, LOT_Z + CH + 15, LOT_Z + CH + 55)
for k in range(3):
    for j in range(2):
        x = CX - CW / 2 + 250 + k * 500
        y = CY - CD / 2 + 300 + j * 400
        g.box("ceiling", x - 70, x + 70, y - 70, y + 70, LOT_Z + CH - 3, LOT_Z + CH)
g.light(CX - 400, CY, LOT_Z + CH - 10, 30, 1600, spot=75)
g.light(CX + 400, CY, LOT_Z + CH - 10, 30, 1600, spot=75)
for sy in (-1, 1):
    y = CY + sy * (CD / 2 - 180)
    g.box("concrete", CX - 450, CX + 450, y - 60, y + 60, LOT_Z, LOT_Z + 18)
    for sx in (-1, 1):
        x = CX + sx * 220
        g.box("pump", x - 40, x + 40, y - 28, y + 28, LOT_Z + 18, LOT_Z + 190)
        g.box("dark", x - 30, x + 30, y - 31, y + 31, LOT_Z + 120, LOT_Z + 170)
        g.box("gas_green", x - 42, x + 42, y - 30, y + 30, LOT_Z + 185, LOT_Z + 205)
    g.box("pole", CX - 8, CX + 8, y - 8, y + 8, LOT_Z + 18, LOT_Z + 120, shape=1)
# Kiosk at the back.
KX0, KX1, KY0, KY1, KH = -3450.0, -2550.0, -3600.0, -2950.0, 360.0
g.box("concrete", KX0 - 80, KX1 + 80, KY1, KY1 + 200, LOT_Z, LOT_Z + 15)
KF = LOT_Z + 15
g.box("wall", KX0, KX1, KY0, KY0 + 30, KF, KF + KH)
g.box("wall", KX0, KX0 + 30, KY0, KY1, KF, KF + KH)
g.box("wall", KX1 - 30, KX1, KY0, KY1, KF, KF + KH)
g.box("trim", KX0 - 15, KX1 + 15, KY0 - 15, KY1 + 15, KF + KH, KF + KH + 25)
g.box("wall", KX0 + 30, KX1 - 30, KY0 + 30, KY1 - 30, KF + KH - 10, KF + KH)
KDX, KDH = (KX0 + KX1) / 2, 95.0
for xa, xb in ((KX0, KDX - KDH), (KDX + KDH, KX1)):
    g.box("trim", xa, xb, KY1 - 30, KY1, KF, KF + 40)
    g.box("glass", max(xa, KX0 + 30), min(xb, KX1 - 30), KY1 - 18, KY1 - 10, KF + 40, KF + 260)
g.box("trim", KX0, KX1, KY1 - 30, KY1, KF + 260, KF + 290)
for x in (KX0 + 15, KX0 + 300, KX0 + 600, KX1 - 15):
    g.box("trim", x - 8, x + 8, KY1 - 30, KY1, KF + 40, KF + 260)
for x in (KDX - KDH - 6, KDX + KDH + 6):
    g.box("trim", x - 6, x + 6, KY1 - 30, KY1 + 5, KF, KF + 260)
DOORS.append((KDX, KY1 - 14, KF, 2 * KDH, 250.0))
g.box("gas_green", KX0 + 40, KX1 - 40, KY1, KY1 + 12, KF + 295, KF + KH - 10)
g.text("FUEL & SNACKS", (KX0 + KX1) / 2, KY1 + 14, KF + 327, 90, 40, (255, 255, 240))
g.box("floor", KX0 + 30, KX1 - 30, KY0 + 30, KY1 - 30, KF, KF + 2)
g.box("shelf", KX0 + 100, KX1 - 100, KY0 + 40, KY0 + 110, KF, KF + 200)
g.box("trim", KX0 + 120, KX0 + 420, KY1 - 250, KY1 - 170, KF, KF + 105)
g.box("ceiling", KX0 + 200, KX1 - 200, (KY0 + KY1) / 2 - 40, (KY0 + KY1) / 2 + 40, KF + KH - 14, KF + KH - 10)
g.light((KX0 + KX1) / 2, (KY0 + KY1) / 2, KF + 320, 30, 1000)
# Price pylon on the corner.
PX, PY = -1250.0, -1300.0
g.box("pole", PX - 15, PX + 15, PY - 15, PY + 15, LOT_Z, LOT_Z + 450)
g.box("gas_green", PX - 120, PX + 120, PY - 25, PY + 25, LOT_Z + 450, LOT_Z + 700)
g.box("sign_white", PX - 105, PX + 105, PY - 27, PY + 27, LOT_Z + 470, LOT_Z + 560)
g.text("GAS", PX, PY - 29, LOT_Z + 640, -90, 70, (255, 255, 255))
g.text("GAS", PX, PY + 29, LOT_Z + 640, 90, 70, (255, 255, 255))
for k, price in enumerate(("3.49", "3.89")):
    g.text(price, PX, PY - 29, LOT_Z + 540 - k * 45, -90, 38, (20, 20, 20))
    g.text(price, PX, PY + 29, LOT_Z + 540 - k * 45, 90, 38, (20, 20, 20))
# Driveways: two onto the main street, one onto the cross street.
g.driveway_y(-3200, -2600, GY1, -1)
g.driveway_y(-1800, -1300, GY1, -1)
g.driveway_x(-2700, -2000, GX1)
gas = g.spawn("GasStation")

# Automatic sliding doors (open for any pawn within a few metres).
DOOR_CLASS = unreal.load_class(None, "/Script/RC1.AutoSlidingDoor")
for i, (x, y, z, w, h) in enumerate(DOORS):
    d = eas.spawn_actor_from_class(DOOR_CLASS, world(x, y, z), unreal.Rotator(roll=0, pitch=0, yaw=YAW))
    d.set_editor_property("glass_material", MAT_LIST[M["glass"]])
    d.set_editor_property("frame_material", MAT_LIST[M["trim"]])
    d.set_editor_property("height", h)
    d.set_editor_property("width", w)
    d.set_actor_label("ShopDoor_" + ("Store" if i == 0 else "GasKiosk"))
    d.tags = [TAG]
    d.set_folder_path("Street/Shops")

for x, y in ((LX0, LY0), (LX1, LY0), (GX0, GY1), (GX1, GY1)):
    print("lot corner", x, y, "street d", round(street_d(x, y)))
print("shops saved:", unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())

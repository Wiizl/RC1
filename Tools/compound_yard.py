"""Fenced concrete yard beside House_10 (end of the cul-de-sac): concrete pad, chain-link fence on steel posts,
a chained gate, and a cut hole at the bottom of one panel. The panel with the hole is its own actor
(Compound_FenceHolePanel) so it can later be swapped for an intact panel that needs a tool to cut.
Safe to re-run. exec(open(r"C:/Projects/UE/rc1/Tools/compound_yard.py").read())
"""
import math
import unreal

_src = open(r"C:/Projects/UE/rc1/Tools/park_church.py").read()
exec(_src[:_src.index("def frame(s, d):")])
TAG = "RC_Compound"
FOLDER = "Lot_10/Compound"
TEXDIR = r"C:/Projects/UE/rc1/Tools/SkyTextures"

for a in eas.get_all_level_actors():
    if TAG in [str(t) for t in a.tags]:
        eas.destroy_actor(a)


def chainlink_material():
    t = unreal.AssetImportTask()
    t.filename = f"{TEXDIR}/T_ChainLink.png"
    t.destination_path = "/Game/Suburb/Textures"
    t.automated = True
    t.replace_existing = True
    t.save = True
    at.import_asset_tasks([t])
    tex = unreal.load_asset("/Game/Suburb/Textures/T_ChainLink")
    path = f"{MATS}/M_ChainLink"
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    m = at.create_asset("M_ChainLink", MATS, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("opacity_mask_clip_value", 0.4)
    wp = mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -700, 0)
    cu = mel.create_material_expression(m, unreal.MaterialExpressionCustom, -450, 0)
    cu.set_editor_property("code", "return float2((WP.x + WP.y) / 12.0, WP.z / 12.0);")
    cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    ci = unreal.CustomInput()
    ci.set_editor_property("input_name", "WP")
    cu.set_editor_property("inputs", [ci])
    mel.connect_material_expressions(wp, "", cu, "WP")
    ts = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -200, 0)
    ts.set_editor_property("texture", tex)
    mel.connect_material_expressions(cu, "", ts, "UVs")
    mel.connect_material_property(ts, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(ts, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
    met = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -200, 250)
    met.set_editor_property("r", 0.6)
    mel.connect_material_property(met, "", unreal.MaterialProperty.MP_METALLIC)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


mat("chainlink", chainlink_material())
mat("concrete", color_mi("MI_Compound_Concrete", (0.36, 0.35, 0.33)))
mat("galv", color_mi("MI_Compound_Galv", (0.42, 0.44, 0.45)))
mat("crate", color_mi("MI_Compound_Crate", (0.42, 0.3, 0.17)))
mat("drum_blue", color_mi("MI_Compound_DrumBlue", (0.05, 0.15, 0.45)))
mat("box_green", color_mi("MI_Compound_BoxGreen", (0.12, 0.22, 0.13)))

house = [a for a in eas.get_all_level_actors() if a.get_actor_label() == "House_10"][0]
hl, hyaw = house.get_actor_location(), house.get_actor_rotation().yaw
hl = unreal.Vector(hl.x, hl.y, street.get_ground_z(hl))

# Yard in the house's frame (x across the house, -y toward the cul-de-sac), right of the house.
X0, X1, Y0, Y1 = 760.0, 1760.0, -260.0, 740.0
FH = 210.0                                   # fence height
POST = 250.0
GATE = (X0 + 300, X0 + 600)                  # double gate on the street side
HOLE_SIDE_Y = (Y1 - 500, Y1 - 250)           # the cut panel: far side (x = X1), toward the back
HOLE_W, HOLE_H = 70.0, 62.0

pad = Site()
pad.box("concrete", X0 - 20, X1 + 20, Y0 - 20, Y1 + 20, -20, 6)
for x in (X0 + 333, X0 + 666):                                     # expansion joints
    pad.box("iron", x - 1, x + 1, Y0 - 20, Y1 + 20, 6, 6.3)
# A few things worth sneaking in for.
for k, (cx, cy) in enumerate(((X0 + 140, Y1 - 130), (X0 + 260, Y1 - 120))):
    pad.box("crate", cx - 55, cx + 55, cy - 50, cy + 50, 6, 18)                     # pallet
    pad.box("crate", cx - 50, cx + 50, cy - 45, cy + 45, 18, 90 if k == 0 else 70)  # crate on it
for k, (cx, cy) in enumerate(((X1 - 90, Y0 + 120), (X1 - 160, Y0 + 90), (X1 - 110, Y0 + 190))):
    pad.cbox("drum_blue", (cx, cy, 6 + 45), (58, 58, 90), shape=1)
pad.box("box_green", X1 - 140, X1 - 40, Y1 - 160, Y1 - 40, 6, 130)               # utility cabinet
pad.box("galv", X1 - 145, X1 - 35, Y1 - 165, Y1 - 35, 130, 136)


def run(site, p0, p1, skip=None):
    """Chain-link from p0 to p1 (x, y) with posts, top rail and bottom tension wire. skip=(a, b) leaves a gap
    between those distances along the run."""
    dx, dy = p1[0] - p0[0], p1[1] - p0[1]
    ln = math.hypot(dx, dy)
    ux, uy = dx / ln, dy / ln
    yaw = math.degrees(math.atan2(dy, dx))
    segs = [(0.0, ln)] if not skip else [(0.0, skip[0]), (skip[1], ln)]
    for a, b in segs:
        if b - a < 1:
            continue
        m = (a + b) / 2
        site.cbox("chainlink", (p0[0] + ux * m, p0[1] + uy * m, 6 + FH / 2), (b - a, 1.0, FH),
                  unreal.Rotator(roll=0, pitch=0, yaw=yaw))
        site.pipe("galv", (p0[0] + ux * a, p0[1] + uy * a, 6 + FH), (p0[0] + ux * b, p0[1] + uy * b, 6 + FH), 4)
        site.pipe("galv", (p0[0] + ux * a, p0[1] + uy * a, 12), (p0[0] + ux * b, p0[1] + uy * b, 12), 1.2)
    n = max(1, round(ln / POST))
    for k in range(n + 1):
        d = ln * k / n
        if skip and skip[0] + 5 < d < skip[1] - 5:
            continue
        site.pipe("galv", (p0[0] + ux * d, p0[1] + uy * d, 6), (p0[0] + ux * d, p0[1] + uy * d, 6 + FH + 8), 6)


fence = Site()
run(fence, (X0, Y0), (X1, Y0), skip=(GATE[0] - X0, GATE[1] - X0))          # street side, gap for the gate
run(fence, (X0, Y0), (X0, Y1))                                             # house side
run(fence, (X0, Y1), (X1, Y1))                                             # back
run(fence, (X1, Y0), (X1, Y1), skip=(HOLE_SIDE_Y[0] - Y0, HOLE_SIDE_Y[1] - Y0))   # far side, gap for the hole panel
for gx in GATE:                                                            # heavier gate posts
    fence.pipe("galv", (gx, Y0, 6), (gx, Y0, 6 + FH + 12), 9)
# Gate leaves, closed, held by a chain and padlock.
mid = (GATE[0] + GATE[1]) / 2
for a, b in ((GATE[0] + 6, mid - 1), (mid + 1, GATE[1] - 6)):
    fence.cbox("chainlink", ((a + b) / 2, Y0, 8 + (FH - 6) / 2), (b - a - 8, 1.0, FH - 6))
    for z in (14, 6 + FH - 4):
        fence.pipe("galv", (a, Y0, z), (b, Y0, z), 3.5)
    for x in (a, b):
        fence.pipe("galv", (x, Y0, 10), (x, Y0, 6 + FH - 2), 3.5)
fence.cbox("iron", (mid, Y0 - 3, 110), (10, 3, 40))                        # chain loop
fence.cbox("gold", (mid, Y0 - 6, 88), (7, 3, 9))                           # padlock
pad.spawn("Compound_Pad", hl, hyaw)
fence.spawn("Compound_Fence", hl, hyaw)

# The hole panel: its own actor, local frame = the panel (x along it, centered; fence plane at y=0).
PL = HOLE_SIDE_Y[1] - HOLE_SIDE_Y[0]
hp = Site()
h0, h1 = -HOLE_W / 2 + 15, HOLE_W / 2 + 15                                  # hole a little off-center
hp.box("chainlink", -PL / 2, h0, -0.5, 0.5, 6, 6 + FH)
hp.box("chainlink", h1, PL / 2, -0.5, 0.5, 6, 6 + FH)
hp.box("chainlink", h0, h1, -0.5, 0.5, 6 + HOLE_H, 6 + FH)
# Cut flaps: the mesh peeled outward on both sides of the cut.
for x, sgn in ((h0, -1), (h1, 1)):
    hp.cbox("chainlink", (x + sgn * 4, -12, 6 + HOLE_H * 0.5), (26, 1.0, HOLE_H - 4),
            unreal.Rotator(roll=0, pitch=0, yaw=-sgn * 62))
hp.pipe("galv", (-PL / 2, 0, 6 + FH), (PL / 2, 0, 6 + FH), 4)
hp.pipe("galv", (-PL / 2, 0, 12), (h0, 0, 12), 1.2)
hp.pipe("galv", (h1, 0, 12), (PL / 2, 0, 12), 1.2)
for x in (-PL / 2, PL / 2):
    hp.pipe("galv", (x, 0, 6), (x, 0, 6 + FH + 8), 6)
ym = (HOLE_SIDE_Y[0] + HOLE_SIDE_Y[1]) / 2
r = math.radians(hyaw)
hole_loc = hl + unreal.Vector(X1 * math.cos(r) - ym * math.sin(r), X1 * math.sin(r) + ym * math.cos(r), 0)
hole = hp.spawn("Compound_FenceHolePanel", hole_loc, hyaw + 90)          # panel x runs along the house's +y
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith("Compound_"):
        a.tags = [TAG]
        a.set_folder_path(FOLDER)
for g in eas.get_all_level_actors():
    if g.get_class().get_name() == "GrassField":
        g.set_editor_property("rebuild", True)
print("compound built; saved:", unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())

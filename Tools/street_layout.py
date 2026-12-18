"""Curved street with hillside lots for /Game/Suburb/Lvl_Suburb.

- One ASuburbStreet actor ("Street") generates the road along a spline with gentle S-bends, curbs, sidewalks, the dashed
  center line, and the ground. Lots sit above or below the street; high/low ones get stone retaining walls and stairs.
- Houses (with their baked furniture attached) are moved onto the new lots; yard props, fences, foliage, cars, hydrants
  and Street_Light_A_05 lamps (each with a point light) are re-placed along the new layout.
Safe to re-run: it removes what it placed last time (tag RC_Street) and the old straight-street pieces.

exec(open(r"C:/Projects/UE/rc1/Tools/street_layout.py").read())
"""
import math
import random
import unreal

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
STREET = unreal.load_class(None, "/Script/RC1.SuburbStreet")
PROP = unreal.load_class(None, "/Script/RC1.SuburbProp")
SCATTER = unreal.load_class(None, "/Script/RC1.MeshScatter")
FLICKER = unreal.load_class(None, "/Script/RC1.FlickerLight")
P = unreal.SuburbPropType
TAG = "RC_Street"

# Must match SuburbHouse.cpp: W, D, garage side, garage width, front door x, porch.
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
# Yard height relative to the street (cm). 50+ gets a stone retaining wall and stairs; garage lots stay gentle.
HEIGHTS = {0: 0, 1: 170, 2: 90, 3: 30, 4: -90, 5: -30, 6: 40, 7: 200, 8: 0, 9: -40}

# Road shape: S-bends (amplitude AMP, wavelength WAVE), straight beyond SINE_END. The road dips at both far ends.
HALF_LEN, AMP, WAVE, SINE_END = 15000.0, 650.0, 13000.0, 13000.0
LOT_SPACING = 2600.0   # between house centers, measured along the house line
HOUSE_LINE = 1800.0    # distance from the road center used for that spacing
BACK_FENCE = 3500.0
SIDEWALK = 600.0
LAMP = "/Game/Fab/Free_Street_Lights_Pack_01/Street_Light_A_05"
LAMP_SCALE = 1.5
LAMP_POLE = unreal.Vector(0.0, 366.0, 0.0)       # pole position in the mesh (the pivot is off to the side)
LAMP_BULB = unreal.Vector(70.5, 365.8, 286.0)    # just under the glass


def tagged(a):
    tags = list(a.tags)
    tags.append(TAG)
    a.tags = tags
    return a


def clear_old():
    for a in eas.get_all_level_actors():
        label = a.get_actor_label()
        folder = str(a.get_folder_path())
        cls = a.get_class().get_name()
        if TAG in [str(t) for t in a.tags]:
            eas.destroy_actor(a)
        elif cls == "SuburbProp" and (folder.startswith("Lot_") or (folder.startswith("Street") and label != "Grass")):
            eas.destroy_actor(a)
        elif cls == "MeshScatter":
            eas.destroy_actor(a)
        elif label.startswith("Street_Light_A_05"):
            eas.destroy_actor(a)


def spline_points():
    # Sine S-bends out to x = +-SINE_END (a zero crossing), then straight on along the same heading.
    pts = []
    k = 2 * math.pi / WAVE
    x = -HALF_LEN
    while x <= HALF_LEN + 1:
        if abs(x) <= SINE_END:
            y = AMP * math.sin(k * x)
        else:
            e = math.copysign(SINE_END, x)
            y = AMP * math.sin(k * e) + AMP * k * math.cos(k * e) * (x - e)
        pts.append(unreal.Vector(x, y, 0.0))
        x += 1000.0
    return pts


def make_street():
    st = tagged(eas.spawn_actor_from_class(STREET, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0)))
    st.set_actor_label("Street")
    st.set_folder_path("Street")
    sp = st.get_editor_property("spline")
    sp.set_spline_points(spline_points(), unreal.SplineCoordinateSpace.LOCAL, True)
    road = unreal.load_asset("/Game/Suburb/Materials/MI_Road_FabAsphalt")
    if road:
        st.set_editor_property("road_material", road)
    return st


class Frame:
    """Rigid frame at distance s along the road: x = along the road (house-local x for that side), y = outward."""

    def __init__(self, st, s, side):
        self.st, self.s, self.side = st, s, side
        self.o = st.street_point(s, 0.0)
        self.yaw = st.street_rotation(s).yaw
        r = math.radians(self.yaw)
        self.t = unreal.Vector(math.cos(r), math.sin(r), 0)
        self.r = unreal.Vector(-math.sin(r), math.cos(r), 0)

    def at(self, x, y, lift=0.0):
        p = self.o + self.t * (x * self.side) + self.r * (y * self.side)
        p.z = self.st.get_ground_z(p) + lift
        return p

    def house_yaw(self):
        return self.yaw if self.side > 0 else self.yaw + 180.0


def arc_table(st, side, d):
    L = st.street_length()
    table, total, prev, s = [], 0.0, None, 0.0
    while s <= L:
        p = st.street_point(s, side * d)
        if prev is not None:
            total += math.hypot(p.x - prev.x, p.y - prev.y)
        table.append((s, total))
        prev, s = p, s + 25.0
    return table


def s_at_arc(table, lam):
    for (s0, l0), (s1, l1) in zip(table, table[1:]):
        if l1 >= lam:
            return s0 + (s1 - s0) * (lam - l0) / max(1e-3, l1 - l0)
    return table[-1][0]


def arc_at_s(table, s):
    for (s0, l0), (s1, l1) in zip(table, table[1:]):
        if s1 >= s:
            return l0 + (l1 - l0) * (s - s0) / max(1e-3, s1 - s0)
    return table[-1][1]


def plan_lots(st):
    """Lot frontage along the road for both sides: houses evenly spaced along the house line, boundaries in the gaps."""
    L = st.street_length()
    plan = {}
    for side, first in ((1, 0), (-1, 5)):
        table = arc_table(st, side, HOUSE_LINE)
        mid = arc_at_s(table, L * 0.5)
        lams = [mid + k * LOT_SPACING for k in range(-2, 3)]
        half = [(PRESETS[first + k][0] + PRESETS[first + k][3]) * 0.5 for k in range(5)]
        bounds = [lams[0] - LOT_SPACING * 0.5]
        for k in range(4):
            bounds.append(((lams[k] + half[k]) + (lams[k + 1] - half[k + 1])) * 0.5)
        bounds.append(lams[4] + LOT_SPACING * 0.5)
        for k in range(5):
            plan[first + k] = dict(side=side, s=s_at_arc(table, lams[k]),
                                   s0=s_at_arc(table, bounds[k]), s1=s_at_arc(table, bounds[k + 1]))
    return plan


def set_lots(st, plan, walk):
    lots = []
    for i in range(10):
        lot = unreal.StreetLot()
        lot.side = plan[i]["side"]
        lot.s_start = plan[i]["s0"]
        lot.s_end = plan[i]["s1"]
        lot.height = float(HEIGHTS[i])
        lot.walk_s = walk.get(i, plan[i]["s"])
        lot.stair_width = 160.0
        lots.append(lot)
    st.set_editor_property("lots", lots)


def prop(kind, loc, yaw=0.0, size=None, color=None, seed=None, folder="Props", label=None):
    a = tagged(eas.spawn_actor_from_class(PROP, loc, unreal.Rotator(0.0, 0.0, yaw)))
    a.set_folder_path(folder)
    if label:
        a.set_actor_label(label)
    a.set_editor_property("type", kind)
    if size is not None:
        a.set_editor_property("size", unreal.Vector(*size))
    if color is not None:
        a.set_editor_property("color", unreal.LinearColor(*color, 1.0))
    a.set_editor_property("seed", seed if seed is not None else random.randint(1, 99999))
    return a


def scatter(mesh, loc, yaw, size, count, scale, seed, collide=False, sink=0.0):
    a = tagged(eas.spawn_actor_from_class(SCATTER, loc, unreal.Rotator(0.0, 0.0, yaw)))
    a.set_folder_path("Foliage")
    a.set_editor_property("seed", seed)
    a.set_editor_property("count", max(1, int(count)))
    a.set_editor_property("scale_range", unreal.Vector2D(*scale))
    a.set_editor_property("size", unreal.Vector(*size))
    a.set_editor_property("collide", collide)
    a.set_editor_property("sink_depth", sink)
    a.set_editor_property("mesh", mesh)
    return a


def line_between(st, a, b):
    """Center, yaw and length of the straight piece between two world points, Z on the ground."""
    c = (a + b) * 0.5
    c.z = st.get_ground_z(c)
    return c, math.degrees(math.atan2(b.y - a.y, b.x - a.x)), math.hypot(b.x - a.x, b.y - a.y)


def fence_line(st, pts, folder):
    for a, b in zip(pts, pts[1:]):
        c, yaw, length = line_between(st, a, b)
        prop(P.FENCE, c, yaw, size=(length + 4, 0, 0), color=(0.92, 0.92, 0.9), folder=folder)


def houses_by_index():
    out = {}
    for a in eas.get_all_level_actors():
        if a.get_class().get_name() == "SuburbHouse":
            out[a.get_editor_property("preset")] = a
    return out


def lamp(st, s, side, n):
    mesh = unreal.load_asset(LAMP)
    pole = st.street_point(s, side * 585.0)
    yaw = st.street_rotation(s).yaw + (-90.0 if side > 0 else 90.0)
    r = math.radians(yaw)
    off = unreal.Vector(-LAMP_POLE.y * LAMP_SCALE * math.sin(r), LAMP_POLE.y * LAMP_SCALE * math.cos(r), 0)
    loc = unreal.Vector(pole.x - off.x, pole.y - off.y, pole.z - 5.0)
    a = tagged(eas.spawn_actor_from_class(unreal.StaticMeshActor, loc, unreal.Rotator(0, 0, yaw)))
    a.set_actor_label("StreetLamp_%02d" % n)
    a.set_folder_path("Street/Lamps")
    a.set_actor_scale3d(unreal.Vector(LAMP_SCALE, LAMP_SCALE, LAMP_SCALE))
    a.static_mesh_component.set_static_mesh(mesh)
    light_loc = a.get_actor_transform().transform_location(LAMP_BULB)
    pl = tagged(eas.spawn_actor_from_class(FLICKER, light_loc, unreal.Rotator(0, 0, 0)))
    pl.set_editor_property("flicker", random.Random(n * 7 + 3).random() < 0.3)  # some lamps misbehave
    pl.set_actor_label("StreetLamp_%02d_Light" % n)
    pl.set_folder_path("Street/Lamps")
    c = pl.get_editor_property("point_light_component")
    c.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    c.set_editor_property("intensity", 54.0)
    c.set_editor_property("attenuation_radius", 1400.0)
    c.set_editor_property("light_color", unreal.Color(r=255, g=229, b=188, a=255))
    c.set_editor_property("cast_shadows", True)
    # Only lamps near the camera are drawn (and cast shadows); far ones fade out. Cheaper shadows too.
    c.set_editor_property("max_draw_distance", 6000.0)
    c.set_editor_property("max_distance_fade_range", 1500.0)
    c.set_editor_property("shadow_resolution_scale", 0.6)
    pl.attach_to_actor(a, "", unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD,
                       unreal.AttachmentRule.KEEP_WORLD, False)


def build():
    random.seed(4242)
    clear_old()
    st = make_street()
    L = st.street_length()
    plan = plan_lots(st)
    set_lots(st, plan, {})

    houses = houses_by_index()
    strips, walk_s, lots = [], {}, {}
    for i in range(10):
        W, D, gs, gw, door_x, porch = PRESETS[i]
        side, h = plan[i]["side"], HEIGHTS[i]
        f = Frame(st, plan[i]["s"], side)
        yard = st.lot_yard_d(i)
        front = max(1150.0, yard + 250.0 + (200.0 if porch else 0.0))
        off = -gs * gw * 0.5
        house = houses[i]
        hp = f.at(off, front + D * 0.5)
        house.set_actor_location_and_rotation(hp, unreal.Rotator(0, 0, f.house_yaw()), False, False)
        door = f.at(off + door_x, front)
        ws = st.to_street_coords(door).x
        walk_s[i] = ws
        lots[i] = dict(f=f, W=W, D=D, gs=gs, gw=gw, door_x=door_x, porch=porch, front=front, off=off, side=side, h=h, yard=yard)
        # Front walk: from the sidewalk (or the top/bottom of the stairs) to the door.
        start_d = yard if abs(h) >= 50 else SIDEWALK - 10.0
        a = st.street_point(ws, side * start_d)
        b = f.at(off + door_x, front + (270.0 if porch else 70.0))
        strips.append(unreal.StreetStrip(a=a, b=b, width=120.0, driveway=False))
        if gs != 0:
            gx = off + gs * (W * 0.5 + gw * 0.5)
            lots[i]["gx"] = gx
            strips.append(unreal.StreetStrip(a=f.at(gx, 392.0), b=f.at(gx, front), width=340.0, driveway=True))   # from the road edge; the street drops the curb there
            lots[i]["drive_s"] = st.to_street_coords(f.at(gx, 600.0)).x
    set_lots(st, plan, walk_s)
    st.set_editor_property("strips", strips)

    # --- Yards ---------------------------------------------------------------------------------------------------
    bush = unreal.load_asset("/Game/StarterContent/Props/SM_Bush")
    rock = unreal.load_asset("/Game/StarterContent/Props/SM_Rock")
    frnd = random.Random(77)
    for i in range(10):
        o = lots[i]
        f, side, folder = o["f"], o["side"], "Lot_%d" % i
        rnd = random.Random(i * 31 + 7)
        front, W, D, off = o["front"], o["W"], o["D"], o["off"]
        ws = walk_s[i]
        mail_d = 560.0 if o["h"] <= -50 else 660.0
        mp = st.street_point(ws + 130.0, side * mail_d)
        prop(P.MAILBOX, mp, f.yaw + (-90.0 if side > 0 else 90.0), color=(0.2, 0.2, 0.22), folder=folder)
        if o["gs"] != 0:
            gx = o["gx"]
            for dy, col in ((-30.0, (0.12, 0.3, 0.16)), (-110.0, (0.15, 0.2, 0.45))):
                prop(P.TRASH_CAN, f.at(gx + o["gs"] * 210.0, front + dy), f.house_yaw(), color=col, folder=folder)
        for k in range(2):
            tx = rnd.choice([-1, 1]) * rnd.uniform(800, 1100)
            if o["gs"] != 0 and abs(tx - o["gx"]) < 400:
                tx = -tx
            ty = o["yard"] + (front - o["yard"]) * rnd.uniform(0.35, 0.6)
            prop(P.TREE if rnd.random() < 0.7 else P.PINE_TREE, f.at(tx, ty), folder=folder)
        for bx in (-W * 0.5 + 120, W * 0.5 - 120):
            if abs(bx - o["door_x"]) > 250:
                prop(P.BUSH, f.at(off + bx, front - 70), folder=folder)
        fx = off + o["door_x"] + (180 if o["door_x"] < 0 else -180)
        prop(P.FLOWERS, f.at(fx, front - 60), f.house_yaw(), size=(160, 60, 0), folder=folder)

        # Backyard, placed in street coordinates so it stays inside the (wedge-shaped) lot.
        s0, s1, sc = plan[i]["s0"], plan[i]["s1"], plan[i]["s"]
        k = (s1 - s0) / LOT_SPACING
        back = front + D

        def yard_pt(x, y):
            return st.street_point(sc + side * x * k, side * y)

        prop(P.PICNIC_TABLE, yard_pt(rnd.uniform(-500, 500), back + 700), f.yaw + rnd.uniform(-20, 20), folder=folder)
        prop(P.TREE, yard_pt(rnd.choice([-1, 1]) * 900, min(back + 1300, BACK_FENCE - 150)), folder=folder)
        fp = yard_pt(rnd.uniform(-700, 700), BACK_FENCE - 120)
        prop(P.FLOWERS, fp, st.street_rotation(st.to_street_coords(fp).x).yaw, size=(400, 100, 0), folder=folder)
        # Back fence follows the curve in short straight pieces.
        n = max(2, int((s1 - s0) / 250.0))
        fence_line(st, [st.street_point(s0 + (s1 - s0) * j / n, side * BACK_FENCE) for j in range(n + 1)], folder)
        # Bushes along the back fence, and clumps along the side fences.
        for j in range(4):
            a = st.street_point(s0 + 100 + (s1 - s0 - 200) * j / 4.0, side * (BACK_FENCE - 90))
            b = st.street_point(s0 + 100 + (s1 - s0 - 200) * (j + 1) / 4.0, side * (BACK_FENCE - 90))
            c, yaw, length = line_between(st, a, b)
            scatter(bush, c, yaw, (length, 0, 0), 11 * length / 2300.0 + 1, (0.7, 1.1), frnd.randint(1, 9999))
        for se in (s0 + 110, s1 - 110):
            a = st.street_point(se, side * (back + 400))
            b = st.street_point(se, side * (BACK_FENCE - 100))
            c, yaw, length = line_between(st, a, b)
            if length > 300:
                scatter(bush, c, yaw, (length - 200, 0, 0), 5, (0.6, 1.0), frnd.randint(1, 9999))
        corner = yard_pt(frnd.choice([-1, 1]) * 850, BACK_FENCE - 450)
        scatter(bush, corner, f.yaw, (500, 300, 0), 6, (0.5, 0.9), frnd.randint(1, 9999))
        rp = yard_pt(0, BACK_FENCE - 670)
        rp = corner + (rp - corner) * (150.0 / max(1.0, (rp - corner).length()))
        scatter(rock, rp, f.yaw, (300, 150, 0), 3, (0.12, 0.25), frnd.randint(1, 9999), collide=True, sink=8.0)

    # Side fences: one per lot boundary, from behind the houses to the back fence, in short pieces.
    for side, first in ((1, 0), (-1, 5)):
        edges = [plan[first]["s0"]] + [plan[first + k]["s1"] for k in range(5)]
        for k, se in enumerate(edges):
            nb = [first + j for j in (k - 1, k) if 0 <= j < 5]
            d0 = max(lots[j]["front"] + lots[j]["D"] for j in nb) + 300
            n = max(1, int((BACK_FENCE - d0) / 250.0))
            fence_line(st, [st.street_point(se, side * (d0 + (BACK_FENCE - d0) * j / n)) for j in range(n + 1)], "Lot_%d" % nb[-1])
            # Street-side planting between lots where there's no wall.
            if 0 < k < 5 and all(abs(HEIGHTS[j]) < 50 for j in nb):
                scatter(bush, st.street_point(se, side * 760), st.street_rotation(se).yaw, (260, 120, 0), 3, (0.5, 0.8), frnd.randint(1, 9999))

    # --- Street furniture ---------------------------------------------------------------------------------------
    mid = L * 0.5
    avoid = {1: [], -1: []}
    for i in range(10):
        avoid[lots[i]["side"]].append(walk_s[i])
        if "drive_s" in lots[i]:
            avoid[lots[i]["side"]].append(lots[i]["drive_s"])
    n = 0
    for side in (1, -1):
        s = mid - 7800.0
        while s <= mid + 7800.0:
            for shift in (0.0, 300.0, -300.0, 500.0, -500.0):
                if all(abs(s + shift - a) > 320.0 for a in avoid[side]):
                    lamp(st, s + shift, side, n)
                    n += 1
                    break
            s += 1300.0
    for (x, side, c) in [(-3900, 1, (0.8, 0.75, 0.6)), (1300, 1, (0.15, 0.45, 0.3)), (-1300, -1, (0.85, 0.85, 0.88)), (6500, -1, (0.5, 0.1, 0.1))]:
        s = mid + x
        prop(P.CAR, st.street_point(s, side * 270), st.street_rotation(s).yaw + (0 if side > 0 else 180), color=c, folder="Street")
    prop(P.HYDRANT, st.street_point(mid - 3900, 560), folder="Street")
    prop(P.HYDRANT, st.street_point(mid + 3900, -560), folder="Street")

    for a in eas.get_all_level_actors():
        if a.get_actor_label() == "Grass":
            loc = a.get_actor_location()
            a.set_actor_location(unreal.Vector(loc.x, loc.y, st.get_editor_property("base_z") - 3.0), False, False)
        elif a.get_class().get_name() == "PlayerStart":
            p = st.street_point(mid - 1300, -480)
            a.set_actor_location_and_rotation(p + unreal.Vector(0, 0, 90), unreal.Rotator(0, 0, st.street_rotation(mid - 1300).yaw + 90), False, False)
    return n


lamps = build()
print("street rebuilt, lamps:", lamps, "saved:", les.save_current_level())

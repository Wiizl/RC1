"""Storm drains (and puddles) in the gutter along the street, as decals. Called at the end of street_ends.py's decal
section, and safe to run on its own: it replaces StormDrain_* / Puddle_* decals only.
Drains keep clear of driveways, where the curb drops and a decal would smear over the ramp.
exec(open(r"C:/Projects/UE/rc1/Tools/storm_drains.py").read())
"""
import random
import unreal

_eal = unreal.EditorAssetLibrary
_eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
_mel = unreal.MaterialEditingLibrary
_at = unreal.AssetToolsHelpers.get_asset_tools()
_MATS = "/Game/Suburb/Materials"
_TEXDIR = r"C:/Projects/UE/rc1/Tools/SkyTextures"
_TAG = "RC_StreetEnds"
_st = [a for a in _eas.get_all_level_actors() if a.get_class().get_name() == "SuburbStreet"][0]
_half = _st.get_editor_property("road_half_width")
_S0, _S1 = _st.get_road_start_s(), _st.get_road_end_s()
PUDDLE_DRAINS = 2
SKY_GLOW = 0.18   # puddle sky-reflection glow (M_PuddleDecal SkyGlow)


def _tex(name, normal):
    t = unreal.AssetImportTask()
    t.filename = f"{_TEXDIR}/{name}.png"
    t.destination_path = "/Game/Suburb/Textures"
    t.automated = True
    t.replace_existing = True
    t.save = True
    _at.import_asset_tasks([t])
    tex = unreal.load_asset(f"/Game/Suburb/Textures/{name}")
    if normal:
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("flip_green_channel", True)
    _eal.save_loaded_asset(tex)
    return tex


def _mi(name, tex, rough):
    path = f"{_MATS}/{name}"
    mi = unreal.load_asset(path) if _eal.does_asset_exist(path) else _at.create_asset(
        name, _MATS, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", unreal.load_asset(f"{_MATS}/M_RoadDecal"))
    _mel.set_material_instance_texture_parameter_value(mi, "ColorTex", _tex(tex, False))
    _mel.set_material_instance_texture_parameter_value(mi, "NormalTex", _tex(tex + "_N", True))
    _mel.set_material_instance_scalar_parameter_value(mi, "Rough", rough)
    _eal.save_loaded_asset(mi)
    return mi


def _puddle_material():
    """M_PuddleDecal: writes only roughness + normal (base color pin left empty), so the asphalt keeps its own look
    but turns mirror-smooth and picks up the lamps and moon. MI_Puddle_Wet: a weaker one for the damp area around."""
    path = f"{_MATS}/M_PuddleDecal"
    if _eal.does_asset_exist(path):
        m = unreal.load_asset(path)
        _mel.delete_all_material_expressions(m)
    else:
        m = _at.create_asset("M_PuddleDecal", _MATS, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    E = unreal.MaterialExpressionScalarParameter
    mask = _mel.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -700, 0)
    mask.set_editor_property("parameter_name", "MaskTex")
    mask.set_editor_property("texture", _tex("T_Puddle", False))
    nrm = _mel.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -700, 300)
    nrm.set_editor_property("parameter_name", "NormalTex")
    nrm.set_editor_property("texture", _tex("T_Puddle_N", True))
    nrm.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    op = _mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, 0)
    _mel.connect_material_expressions(mask, "A", op, "A")
    o = _mel.create_material_expression(m, E, -500, 150)
    o.set_editor_property("parameter_name", "Opacity")
    o.set_editor_property("default_value", 1.0)
    _mel.connect_material_expressions(o, "", op, "B")
    _mel.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
    r = _mel.create_material_expression(m, E, -300, 200)
    r.set_editor_property("parameter_name", "Rough")
    r.set_editor_property("default_value", 0.02)
    _mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    _mel.connect_material_property(nrm, "RGB", unreal.MaterialProperty.MP_NORMAL)
    # Faint glow of the night sky / city haze, stronger at grazing angles (Fresnel), so the water reads as water even
    # where no lamp is reflected in it.
    fr = _mel.create_material_expression(m, unreal.MaterialExpressionFresnel, -700, 550)
    fr.set_editor_property("exponent", 4.0)
    fr.set_editor_property("base_reflect_fraction", 0.08)
    tint = _mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -700, 700)
    tint.set_editor_property("parameter_name", "SkyTint")
    tint.set_editor_property("default_value", unreal.LinearColor(0.55, 0.42, 0.33, 1))
    k = _mel.create_material_expression(m, E, -700, 850)
    k.set_editor_property("parameter_name", "SkyGlow")
    k.set_editor_property("default_value", SKY_GLOW)
    m1 = _mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -450, 600)
    _mel.connect_material_expressions(fr, "", m1, "A")
    _mel.connect_material_expressions(tint, "", m1, "B")
    m2 = _mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -250, 650)
    _mel.connect_material_expressions(m1, "", m2, "A")
    _mel.connect_material_expressions(k, "", m2, "B")
    _mel.connect_material_property(m2, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    _mel.recompile_material(m)
    _eal.save_loaded_asset(m)
    return m


def _decal(label, mi, s, d, size, sort=0, yaw_extra=0.0):
    p = _st.street_point(s, d)
    yaw = _st.street_rotation(s).yaw + yaw_extra
    a = _eas.spawn_actor_from_class(unreal.DecalActor, p, unreal.Rotator(roll=0, pitch=-90, yaw=yaw))
    dc = a.decal
    dc.set_decal_material(mi)
    dc.set_editor_property("decal_size", unreal.Vector(40, size[0] * 0.5, size[1] * 0.5))
    dc.set_editor_property("fade_screen_size", 0.002)
    dc.set_editor_property("sort_order", sort)
    a.set_actor_label(label)
    a.tags = list(a.tags) + [_TAG]
    a.set_folder_path("Street/RoadWear")
    return a


# Driveway zones per side: (S from, S to) where the curb drops, padded so a drain decal stays on flat gutter.
_flare = _st.get_editor_property("driveway_flare")
_zones = {1: [], -1: []}
for strip in _st.get_editor_property("strips"):
    if not strip.driveway:
        continue
    a, b = _st.to_street_coords(strip.a), _st.to_street_coords(strip.b)
    near = a if abs(a.y) < abs(b.y) else b
    pad = strip.width * 0.5 + _flare + 48 + 120   # driveway half + curb ramp + half a drain + margin
    _zones[1 if near.y > 0 else -1].append((near.x - pad, near.x + pad))


_world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()


def _on_bare_gutter(s, side, reach=160.0):
    """True if the gutter around (s, side) is plain street surface: nothing else (gas station apron, props) on it."""
    for ds in (-reach, 0.0, reach):
        for dd in (-35.0, -150.0):
            p = _st.street_point(s + ds, side * (_half + dd))
            hit = unreal.SystemLibrary.line_trace_single(_world, p + unreal.Vector(0, 0, 300), p - unreal.Vector(0, 0, 50),
                                                         unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True)
            if hit is None:
                continue
            t = hit.to_tuple()
            actor = t[9] if len(t) > 9 else None
            if actor is not None and actor != _st and t[4].z > p.z + 3.0:
                return False
    return True


def _clear_of_driveways(s, side):
    """Nearest S to s outside every driveway zone on this side, on bare gutter."""
    for step in [0, 250, -250, 500, -500, 750, -750, 1000, -1000, 1500, -1500]:
        c = s + step
        for _ in range(4):
            hit = [z for z in _zones[side] if z[0] < c < z[1]]
            if not hit:
                break
            z = hit[0]
            c = z[0] if c - z[0] < z[1] - c else z[1]
        if not [z for z in _zones[side] if z[0] < c < z[1]] and _on_bare_gutter(c, side) and _S0 + 400 < c < _S1 - 400:
            return c
    return s


# Keep the dry drains where they are (if any), only nudging them off driveways; otherwise lay them out fresh.
existing = []
for a in _eas.get_all_level_actors():
    lab = a.get_actor_label()
    if lab.startswith("StormDrain_") or lab.startswith("Puddle_"):
        if lab.startswith("StormDrain_") and "RC_Wet" not in [str(t) for t in a.tags]:
            sd = _st.to_street_coords(a.get_actor_location())
            existing.append((sd.x, 1 if sd.y > 0 else -1))
        _eas.destroy_actor(a)

mi_drain = _mi("MI_Drain", "T_Drain", 0.6)
mi_puddle = _puddle_material()    # standing water: mirror-smooth
drains = []
if existing:
    drains = [(_clear_of_driveways(s, side), side, False) for s, side in existing]
else:
    rnd = random.Random(77)
    s, k = _S0 + 1200, 0
    while s < _S1 - 300:
        side = 1 if k % 2 == 0 else -1
        drains.append((_clear_of_driveways(s + rnd.uniform(-200, 200), side), side, False))
        k += 1
        s += rnd.uniform(1900, 2600)

# Puddle drains: in the middle of the widest gaps between the others, on alternating sides.
ss = sorted([_S0 + 600] + [d[0] for d in drains] + [_S1 - 600])
gaps = sorted(((ss[i + 1] - ss[i], 0.5 * (ss[i] + ss[i + 1])) for i in range(len(ss) - 1)), reverse=True)
# Keep them away from potholes/patches/manholes on that side too, so the water doesn't read as another pothole.
_wear = []
for a in _eas.get_all_level_actors():
    if a.get_actor_label().startswith(("Pothole_", "Patch_", "Manhole_")):
        sd = _st.to_street_coords(a.get_actor_location())
        _wear.append((sd.x, 1 if sd.y > 0 else -1))


def _spot(s, side):
    for step in [0, 300, -300, 600, -600, 900, -900, 1200, -1200]:
        c = _clear_of_driveways(s + step, side)
        if all(abs(c - w) > 550 for w, ws in _wear if ws == side) and _S0 + 600 < c < _S1 - 600:
            return c
    return _clear_of_driveways(s, side)


for j, (_, mid) in enumerate(gaps[:PUDDLE_DRAINS]):
    side = -1 if j % 2 == 0 else 1
    drains.append((_spot(mid, side), side, True))

n_drain = n_puddle = 0
for s, side, wet in sorted(drains):
    n_drain += 1
    g = _decal(f"StormDrain_{n_drain}", mi_drain, s, side * (_half - 32), (95, 58), sort=2)
    if wet:
        g.tags = list(g.tags) + ["RC_Wet"]
        # Water pooled against the curb just upstream of the grate, spilling a little into the lane.
        n_puddle += 1
        _decal(f"Puddle_{n_puddle}", mi_puddle, s + 150.0, side * (_half - 78), (260, 135), sort=1)
        _decal(f"Puddle_{n_puddle}b", mi_puddle, s - 95.0, side * (_half - 45), (110, 60), sort=1, yaw_extra=180.0)
print(f"storm drains: {n_drain} ({n_puddle} with puddles)")

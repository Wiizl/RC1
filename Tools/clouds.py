"""Night clouds: one big flat plane 1.5 km up with a cheap translucent material. Two layers of the same tileable
noise (SkyTextures/T_Clouds.png, from make_cloud_texture.js) drift at different speeds and directions, so the
clouds slowly change shape as they move. Thin edges catch a little moonlight, the side toward the city gets a warm
tint, and the plane fades out toward the horizon. Cost: one translucent layer, two texture reads per pixel.
Safe to re-run. exec(open(r"C:/Projects/UE/rc1/Tools/clouds.py").read())
Tweak on the material instance-free M_Clouds parameters: Cover (0 overcast .. 1 clear), Softness, Speed, Opacity.
"""
import unreal

eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
SKY = "/Game/Suburb/Sky"
ALT = 150000.0     # 1.5 km up
SIZE = 1400000.0   # 14 km across (inside the 8 km star dome)

# Texture
t = unreal.AssetImportTask()
t.filename = r"C:/Projects/UE/rc1/Tools/SkyTextures/T_Clouds.png"
t.destination_path = SKY
t.automated = True
t.replace_existing = True
t.save = True
at.import_asset_tasks([t])
tex = unreal.load_asset(f"{SKY}/T_Clouds")
tex.set_editor_property("srgb", False)
tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_GRAYSCALE)
eal.save_loaded_asset(tex)

path = f"{SKY}/M_Clouds"
if eal.does_asset_exist(path):
    m = unreal.load_asset(path)
    mel.delete_all_material_expressions(m)
else:
    m = at.create_asset("M_Clouds", SKY, unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property("two_sided", True)
for prop in ("apply_fogging", "apply_cloud_fogging"):
    try:
        m.set_editor_property(prop, False)
    except Exception:
        pass

X = [-1800]


def node(cls, x, y):
    return mel.create_material_expression(m, cls, x, y)


def param(name, value, x, y):
    p = node(unreal.MaterialExpressionScalarParameter, x, y)
    p.set_editor_property("parameter_name", name)
    p.set_editor_property("default_value", value)
    return p


def mul(a, b, x, y, const=None):
    n = node(unreal.MaterialExpressionMultiply, x, y)
    mel.connect_material_expressions(a, "", n, "A")
    if const is None:
        mel.connect_material_expressions(b, "", n, "B")
    else:
        n.set_editor_property("const_b", const)
    return n


def add(a, b, x, y):
    n = node(unreal.MaterialExpressionAdd, x, y)
    mel.connect_material_expressions(a, "", n, "A")
    mel.connect_material_expressions(b, "", n, "B")
    return n


def sample(uv, x, y):
    s = node(unreal.MaterialExpressionTextureSample, x, y)
    s.set_editor_property("texture", tex)
    s.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE)
    mel.connect_material_expressions(uv, "", s, "UVs")
    return s


def vec2(r, g, x, y):
    c = node(unreal.MaterialExpressionConstant2Vector, x, y)
    c.set_editor_property("r", r)
    c.set_editor_property("g", g)
    return c


wp = node(unreal.MaterialExpressionWorldPosition, -1800, 0)
xy = node(unreal.MaterialExpressionComponentMask, -1600, 0)
for ch, on in (("r", True), ("g", True), ("b", False), ("a", False)):
    xy.set_editor_property(ch, on)
mel.connect_material_expressions(wp, "", xy, "")
time = node(unreal.MaterialExpressionTime, -1800, 200)
speed = param("Speed", 1.0, -1800, 300)
ts = mul(time, speed, -1600, 250)
# Layer 1: big shapes, drifting ~5 m/s. Layer 2: smaller detail, a bit faster and at an angle.
uv1 = add(mul(xy, None, -1400, 0, 1.0 / 450000.0), mul(ts, vec2(0.0011, 0.0004, -1600, 400), -1400, 300), -1200, 100)
uv2 = add(mul(xy, None, -1400, 500, 1.0 / 160000.0), mul(ts, vec2(-0.0006, 0.0025, -1600, 650), -1400, 650), -1200, 550)
d1 = sample(uv1, -1000, 100)
d2 = sample(uv2, -1000, 500)
dens = add(mul(d1, None, -800, 100, 0.7), mul(d2, None, -800, 500, 0.3), -600, 300)
# Coverage: saturate((d - Cover) / Softness)
cover = param("Cover", 0.5, -600, 500)
soft = param("Softness", 0.22, -600, 600)
sub = node(unreal.MaterialExpressionSubtract, -400, 400)
mel.connect_material_expressions(dens, "", sub, "A")
mel.connect_material_expressions(cover, "", sub, "B")
div = node(unreal.MaterialExpressionDivide, -250, 450)
mel.connect_material_expressions(sub, "", div, "A")
mel.connect_material_expressions(soft, "", div, "B")
amount = node(unreal.MaterialExpressionSaturate, -100, 450)
mel.connect_material_expressions(div, "", amount, "")
# Horizon fade from the plane's own UVs (0..1): fully faded at the plane edge.
uv = node(unreal.MaterialExpressionTextureCoordinate, -800, 900)
half = vec2(0.5, 0.5, -800, 1000)
dist = node(unreal.MaterialExpressionDistance, -600, 950)
mel.connect_material_expressions(uv, "", dist, "A")
mel.connect_material_expressions(half, "", dist, "B")
edge = node(unreal.MaterialExpressionOneMinus, -450, 950)
mel.connect_material_expressions(mul(dist, None, -500, 1050, 2.0), "", edge, "")
fadeb = node(unreal.MaterialExpressionSaturate, -150, 950)
mel.connect_material_expressions(mul(edge, None, -300, 950, 2.5), "", fadeb, "")
fade = mul(fadeb, fadeb, 0, 950)
opacity = mul(mul(amount, fade, 100, 600), param("Opacity", 0.85, 0, 750), 300, 650)
mel.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)
# Colour: thin edges catch moonlight, thick cores are dark. City side (+X) gets a faint warm glow.
edgec = node(unreal.MaterialExpressionVectorParameter, -400, -300)
edgec.set_editor_property("parameter_name", "EdgeColor")
edgec.set_editor_property("default_value", unreal.LinearColor(0.05, 0.055, 0.07, 1))
corec = node(unreal.MaterialExpressionVectorParameter, -400, -150)
corec.set_editor_property("parameter_name", "CoreColor")
corec.set_editor_property("default_value", unreal.LinearColor(0.01, 0.012, 0.018, 1))
lerp = node(unreal.MaterialExpressionLinearInterpolate, -100, -200)
mel.connect_material_expressions(edgec, "", lerp, "A")
mel.connect_material_expressions(corec, "", lerp, "B")
mel.connect_material_expressions(amount, "", lerp, "Alpha")
wx = node(unreal.MaterialExpressionComponentMask, -400, -500)
for ch, on in (("r", True), ("g", False), ("b", False), ("a", False)):
    wx.set_editor_property(ch, on)
mel.connect_material_expressions(wp, "", wx, "")
cityf = node(unreal.MaterialExpressionSaturate, -100, -500)
mel.connect_material_expressions(mul(wx, None, -250, -500, 1.0 / 600000.0), "", cityf, "")
warm = node(unreal.MaterialExpressionVectorParameter, -100, -650)
warm.set_editor_property("parameter_name", "CityGlow")
warm.set_editor_property("default_value", unreal.LinearColor(0.05, 0.028, 0.012, 1))
col = add(lerp, mul(warm, cityf, 100, -550), 300, -300)
mel.connect_material_property(col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
mel.recompile_material(m)
eal.save_loaded_asset(m)

# Plane
for a in eas.get_all_level_actors():
    if a.get_actor_label() == "Clouds":
        eas.destroy_actor(a)
a = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, ALT), unreal.Rotator(roll=180, pitch=0, yaw=0))  # face down
a.set_actor_label("Clouds")
a.set_folder_path("Lighting")
cc = a.static_mesh_component
cc.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
cc.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Plane"))
cc.set_material(0, m)
cc.set_cast_shadow(False)
cc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
cc.set_editor_property("translucency_sort_priority", 20)  # over stars (-10), backdrop (-5) and moon (10)
cc.set_editor_property("affect_distance_field_lighting", False)
cc.set_editor_property("bounds_scale", 1.0)
a.set_actor_scale3d(unreal.Vector(SIZE / 100.0, SIZE / 100.0, 1))
print("clouds saved:", unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())

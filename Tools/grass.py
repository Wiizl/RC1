"""Lawn grass: imports the grass clump mesh (Tools/meshes/SM_GrassClump.obj from make_grass_mesh.js), makes its
material (green gradient root to tip, gentle wind sway), and places one GrassField over the street's lawns.
Safe to re-run. exec(open(r"C:/Projects/UE/rc1/Tools/grass.py").read())
"""
import unreal

eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
DIR = "/Game/Suburb/Foliage"
MESH = f"{DIR}/SM_GrassClump"
MAT = f"{DIR}/M_Grass"

# Mesh
if eal.does_asset_exist(MESH):
    eal.delete_asset(MESH)
task = unreal.AssetImportTask()
task.filename = r"C:/Projects/UE/rc1/Tools/meshes/SM_GrassClump.obj"
task.destination_path = DIR
task.destination_name = "SM_GrassClump"
task.automated = True
task.replace_existing = True
task.save = True
at.import_asset_tasks([task])
mesh = unreal.load_asset(MESH)

# Material
if True:
    if eal.does_asset_exist(MAT):
        m = unreal.load_asset(MAT)
        mel.delete_all_material_expressions(m)
    else:
        m = at.create_asset("M_Grass", DIR, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("two_sided", True)
    uv = mel.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -1200, 0)
    v = mel.create_material_expression(m, unreal.MaterialExpressionComponentMask, -1000, 0)
    v.set_editor_property("r", False); v.set_editor_property("g", True)
    mel.connect_material_expressions(uv, "", v, "")
    up = mel.create_material_expression(m, unreal.MaterialExpressionOneMinus, -850, 0)  # 0 root, 1 tip
    mel.connect_material_expressions(v, "", up, "")
    root = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -850, -250)
    root.set_editor_property("constant", unreal.LinearColor(0.04, 0.09, 0.02, 1))
    tip = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -850, -150)
    tip.set_editor_property("constant", unreal.LinearColor(0.17, 0.3, 0.07, 1))
    lerp = mel.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -600, -200)
    mel.connect_material_expressions(root, "", lerp, "A")
    mel.connect_material_expressions(tip, "", lerp, "B")
    mel.connect_material_expressions(up, "", lerp, "Alpha")
    # Per-instance tint so the lawn isn't uniform.
    rnd = mel.create_material_expression(m, unreal.MaterialExpressionPerInstanceRandom, -600, -350)
    tint = mel.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -400, -300)
    c1 = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -600, -500)
    c1.set_editor_property("constant", unreal.LinearColor(0.8, 0.85, 0.7, 1))
    c2 = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -600, -420)
    c2.set_editor_property("constant", unreal.LinearColor(1.15, 1.05, 0.9, 1))
    mel.connect_material_expressions(c1, "", tint, "A")
    mel.connect_material_expressions(c2, "", tint, "B")
    mel.connect_material_expressions(rnd, "", tint, "Alpha")
    mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -250, -250)
    mel.connect_material_expressions(lerp, "", mul, "A")
    mel.connect_material_expressions(tint, "", mul, "B")
    mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -250, -50)
    rough.set_editor_property("r", 0.9)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    # Wind: sideways sway, zero at the root, growing to the tip.
    t = mel.create_material_expression(m, unreal.MaterialExpressionTime, -1200, 300)
    wp = mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -1200, 400)
    wpx = mel.create_material_expression(m, unreal.MaterialExpressionComponentMask, -1000, 400)
    wpx.set_editor_property("r", True); wpx.set_editor_property("g", True)
    mel.connect_material_expressions(wp, "", wpx, "")
    dot = mel.create_material_expression(m, unreal.MaterialExpressionDotProduct, -850, 400)
    dirc = mel.create_material_expression(m, unreal.MaterialExpressionConstant2Vector, -1000, 500)
    dirc.set_editor_property("r", 0.004); dirc.set_editor_property("g", 0.0025)
    mel.connect_material_expressions(wpx, "", dot, "A")
    mel.connect_material_expressions(dirc, "", dot, "B")
    t2 = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -1000, 300)
    mel.connect_material_expressions(t, "", t2, "A")
    t2.set_editor_property("const_b", 1.0)
    add = mel.create_material_expression(m, unreal.MaterialExpressionAdd, -700, 350)
    mel.connect_material_expressions(t2, "", add, "A")
    mel.connect_material_expressions(dot, "", add, "B")
    sine = mel.create_material_expression(m, unreal.MaterialExpressionSine, -550, 350)
    mel.connect_material_expressions(add, "", sine, "")
    sq = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -550, 450)
    mel.connect_material_expressions(up, "", sq, "A")
    mel.connect_material_expressions(up, "", sq, "B")
    amp = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -400, 400)
    mel.connect_material_expressions(sine, "", amp, "A")
    mel.connect_material_expressions(sq, "", amp, "B")
    amp2 = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, 400)
    mel.connect_material_expressions(amp, "", amp2, "A")
    amp2.set_editor_property("const_b", 0.8)  # cm at the tip
    vec = mel.create_material_expression(m, unreal.MaterialExpressionAppendVector, -150, 400)
    mel.connect_material_expressions(amp2, "", vec, "A")
    mul2 = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -250, 500)
    mel.connect_material_expressions(amp2, "", mul2, "A")
    mul2.set_editor_property("const_b", 0.6)
    vec2 = mel.create_material_expression(m, unreal.MaterialExpressionAppendVector, -50, 450)
    mel.connect_material_expressions(vec, "", vec2, "A")
    zero = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -150, 550)
    mel.connect_material_expressions(mul2, "", vec, "B")
    mel.connect_material_expressions(zero, "", vec2, "B")
    mel.connect_material_property(vec2, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
mat = unreal.load_asset(MAT)
mesh.set_material(0, mat)
eal.save_loaded_asset(mesh)
b = mesh.get_bounding_box()
print("grass mesh bounds", b.min, b.max, "tris", mesh.get_num_triangles(0))

# Field
FIELD = unreal.load_class(None, "/Script/RC1.GrassField")
for a in eas.get_all_level_actors():
    if a.get_class() == FIELD:
        eas.destroy_actor(a)
g = eas.spawn_actor_from_class(FIELD, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
g.set_actor_label("LawnGrass")
g.set_folder_path("Foliage")
g.set_editor_property("mesh", mesh)
g.set_editor_property("density", 10.0)
g.set_editor_property("cull_distance", 3500.0)
g.set_editor_property("rebuild", True)
print("grass instances", g.get_editor_property("instance_count"))
print("saved", unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())

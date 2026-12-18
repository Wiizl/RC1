"""Adds Starter Content foliage and the sliding wardrobe Blueprint to the existing Lvl_Suburb,
without wiping the level. Safe to re-run (replaces its own Foliage actors).

Run inside the editor: exec(open(r"C:/Projects/UE/rc1/Tools/add_followups.py").read())
"""
import random
import unreal

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

SCATTER = unreal.load_class(None, "/Script/RC1.MeshScatter")
WARDROBE = unreal.load_class(None, "/Script/RC1.SlidingWardrobe")
BUSH = unreal.load_asset("/Game/StarterContent/Props/SM_Bush")
ROCK = unreal.load_asset("/Game/StarterContent/Props/SM_Rock")

LOT_X = [-5200, -2600, 0, 2600, 5200]
FRONT_LINE = 1150
BACK_FENCE = 3500
DEPTHS = [1000, 1000, 900, 1000, 800, 1100, 900, 1100, 900, 1000]


def ensure_wardrobe_bp():
    path = "/Game/Suburb/Blueprints/BP_SlidingWardrobe"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return
    f = unreal.BlueprintFactory()
    f.set_editor_property("parent_class", WARDROBE)
    bp = unreal.AssetToolsHelpers.get_asset_tools().create_asset("BP_SlidingWardrobe", "/Game/Suburb/Blueprints", unreal.Blueprint, f)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    unreal.EditorAssetLibrary.save_asset(path)


def scatter(mesh, loc, yaw, size, count, scale, seed, collide=False, sink=0.0, label=None):
    a = eas.spawn_actor_from_class(SCATTER, unreal.Vector(*loc), unreal.Rotator(0.0, 0.0, yaw))
    a.set_folder_path("Foliage")
    if label:
        a.set_actor_label(label)
    a.set_editor_property("seed", seed)
    a.set_editor_property("count", count)
    a.set_editor_property("scale_range", unreal.Vector2D(*scale))
    a.set_editor_property("size", unreal.Vector(*size))
    a.set_editor_property("collide", collide)
    a.set_editor_property("sink_depth", sink)
    a.set_editor_property("mesh", mesh)
    return a


def foliage():
    for a in eas.get_all_level_actors():
        if a.get_class() == SCATTER:
            eas.destroy_actor(a)
    rnd = random.Random(77)
    n = 0
    for side in (1, -1):
        for i, cx in enumerate(LOT_X):
            idx = i if side > 0 else 5 + i
            D = DEPTHS[idx]
            yb = side * BACK_FENCE
            # Bushes along the inside of the back fence.
            scatter(BUSH, (cx, yb - side * 90, 0), 0, (2300, 0, 0), 11, (0.7, 1.1), rnd.randint(1, 9999))
            # Bush clumps along the side fences, behind the house.
            for fx in (cx - 1200, cx + 1200):
                ys = side * (FRONT_LINE + D + 400)
                scatter(BUSH, (fx, (ys + yb) * 0.5, 0), 90, (abs(yb - ys) - 200, 0, 0), 5, (0.6, 1.0), rnd.randint(1, 9999))
            # A shrub bed in a back corner and a few garden rocks.
            corner = (cx + rnd.choice([-1, 1]) * 850, yb - side * 450, 0)
            scatter(BUSH, corner, 0, (500, 300, 0), 6, (0.5, 0.9), rnd.randint(1, 9999))
            scatter(ROCK, (corner[0] + 150, corner[1] - side * 220, 0), 0, (300, 150, 0), 3, (0.12, 0.25), rnd.randint(1, 9999), collide=True, sink=8.0)
            n += 5
    # Street-side planting between the lots.
    for side in (1, -1):
        for x in range(-6500, 6600, 2600):
            scatter(BUSH, (x, side * 760, 0), 0, (260, 120, 0), 3, (0.5, 0.8), rnd.randint(1, 9999))
            n += 1
    return n


def refresh_houses():
    for a in eas.get_all_level_actors():
        if a.get_class().get_name() == "SuburbHouse":
            p = a.get_editor_property("preset")
            a.set_editor_property("preset", p)


ensure_wardrobe_bp()
refresh_houses()
print("scatter actors:", foliage())
print("saved:", les.save_current_level())

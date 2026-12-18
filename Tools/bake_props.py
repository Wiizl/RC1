"""Turns each house's pre-made props (sofa, chairs, ceiling lamps, wardrobes) into separate level actors
attached to the house, so they can be selected, moved, rotated or deleted one by one.

Run in the editor: exec(open(r"C:/Projects/UE/rc1/Tools/bake_props.py").read())
Optional before exec: HOUSES = ["House_3"] to bake only some houses.
Re-running replaces the baked props of those houses (manual moves on them are lost).
"""
import unreal

BAKED_TAG = "RC_BakedProp"
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
only = globals().get("HOUSES")


def bake(house):
    label = house.get_actor_label()
    # Drop props baked earlier for this house.
    for a in eas.get_all_level_actors():
        if BAKED_TAG in [str(t) for t in a.tags] and a.get_attach_parent_actor() == house:
            eas.destroy_actor(a)
    house.set_editor_property("props_as_actors", True)  # reruns construction without the props
    spots = house.get_prop_spots()
    xf = house.get_actor_transform()
    counts = {}
    for s in spots:
        world = s.relative * xf  # relative (child) * parent
        if s.actor_class:
            a = eas.spawn_actor_from_class(s.actor_class, world.translation, world.rotation.rotator())
        else:
            a = eas.spawn_actor_from_class(unreal.StaticMeshActor, world.translation, world.rotation.rotator())
            smc = a.static_mesh_component
            smc.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
            smc.set_static_mesh(s.mesh)
            smc.set_cast_shadow(s.shadow)
            if not s.collide:
                smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        a.set_actor_scale3d(world.scale3d)
        n = counts.get(s.name, 0) + 1
        counts[s.name] = n
        a.set_actor_label(f"{label}_{s.name}{n}")
        a.tags = list(a.tags) + [BAKED_TAG]
        a.attach_to_actor(house, "", unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD,
                          unreal.AttachmentRule.KEEP_WORLD, False)
        a.set_folder_path(f"Props/{label}")
    return len(spots)


total = 0
for h in eas.get_all_level_actors():
    if h.get_class().get_name() == "SuburbHouse" and (not only or h.get_actor_label() in only):
        total += bake(h)
print("baked props:", total)
print("saved:", unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())

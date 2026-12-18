import unreal
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
ws = [a for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor) if a.get_class().get_name() == "BP_SlidingWardrobe_C"]
def dump(tag):
    for a in ws[:3]:
        for c in a.get_components_by_class(unreal.StaticMeshComponent):
            if c.get_name() in ("LeftDoor", "LeftHandle"):
                print(tag, a.get_actor_label(), c.get_name(), c.relative_location, c.relative_rotation, c.relative_scale3d, c.mobility)
if STEP == 0:
    dump("before")
    for a in ws[:3]: a.toggle_doors() if hasattr(a, "toggle_doors") else a.interact(0, None)
else:
    dump("step%d" % STEP)
    if STEP == 1:
        for a in ws[:3]: a.toggle_doors() if hasattr(a, "toggle_doors") else a.interact(0, None)

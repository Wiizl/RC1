import unreal
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
w = ues.get_game_world()
pawn = unreal.GameplayStatics.get_player_pawn(w, 0)
target = None
for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor):
    if a.get_class().get_name() == "BP_SlidingWardrobe_C" and abs(a.get_actor_location().x + 2938) < 5:
        target = a
loc = target.get_actor_location(); r = target.get_actor_right_vector()
p = loc - r * 120 + unreal.Vector(0, 0, 45)
pawn.set_actor_location(p, False, True)
yaw = unreal.MathLibrary.find_look_at_rotation(p, loc).yaw
pc = unreal.GameplayStatics.get_player_controller(w, 0)
pc.set_control_rotation(unreal.Rotator(0, -10, yaw))
print("pawn", pawn.get_actor_location(), "focus", pawn.get_focus_actor() if hasattr(pawn, "get_focus_actor") else "n/a")

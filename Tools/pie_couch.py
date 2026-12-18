import unreal
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
w = ues.get_game_world()
pawn = unreal.GameplayStatics.get_player_pawn(w, 0)
pc = unreal.GameplayStatics.get_player_controller(w, 0)
hits = []
for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor):
    if a.get_class().get_name() != "SuburbHouse": continue
    for c in a.get_components_by_class(unreal.StaticMeshComponent):
        m = c.static_mesh
        if m and m.get_name() == TARGET_MESH:
            hits.append((a.get_actor_label(), c))
lbl, c = hits[PICK]
loc = c.get_world_location(); fwd = c.get_forward_vector(); rgt = c.get_right_vector()
print(len(hits), lbl, loc, c.get_world_rotation())
# stand in front along the mesh's -Y? try a diagonal so either facing is visible
p = loc + DIR_FN(fwd, rgt) * 170 + unreal.Vector(0, 0, 45)
pawn.set_actor_location(p, False, True)
pc.set_control_rotation(unreal.Rotator(0, -15, unreal.MathLibrary.find_look_at_rotation(p, loc).yaw))

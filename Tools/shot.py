import unreal, os, glob, time
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
w = ues.get_editor_world()
def wardrobe(label):
    for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor):
        if a.get_actor_label() == label: return a
a = wardrobe(SHOT_LABEL)
print(a.get_class().get_path_name(), a.get_actor_rotation())
f = a.get_actor_forward_vector()
loc = a.get_actor_location()
cam = loc - a.get_actor_right_vector() * SHOT_DIST + unreal.Vector(0, 0, 140) + f * SHOT_SIDE
rot = unreal.MathLibrary.find_look_at_rotation(cam, loc + unreal.Vector(0, 0, 100))
ues.set_level_viewport_camera_info(cam, rot)
print("cam", cam, ues.get_level_viewport_camera_info())

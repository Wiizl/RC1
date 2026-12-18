import unreal
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
ues.set_level_viewport_camera_info(unreal.Vector(*CAM), unreal.Rotator(0, CAM_PITCH, CAM_YAW))

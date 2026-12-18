"""look(name, frm, to): SceneCapture screenshot into Saved/Screenshots/Claude. exec(open(.../look.py).read())"""
import math, unreal
OUT_DIR = "C:/Projects/UE/rc1/Saved/Screenshots/Claude"
def look(name, frm, to):
    g = globals()
    d = to - frm
    g["CAM"] = (frm.x, frm.y, frm.z)
    g["CAM_YAW"] = math.degrees(math.atan2(d.y, d.x))
    g["CAM_PITCH"] = math.degrees(math.atan2(d.z, math.hypot(d.x, d.y)))
    g["OUT_NAME"] = name
    exec(open(r"C:/Projects/UE/rc1/Tools/capture.py").read(), g)

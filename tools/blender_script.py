import bpy
import math
from mathutils import Vector

arm = bpy.context.object
scene = bpy.context.scene

OS = ["ABrasD", "AAvantBrasD"]


AXE = Vector((0, -1, 0))
X_WORLD = Vector((1, 0, 0))

def angle_world(pb):
    mw = arm.matrix_world
    v = ((mw @ pb.tail) - (mw @ pb.head)).normalized()
    return math.degrees(math.atan2(AXE.dot(X_WORLD.cross(v)), X_WORLD.dot(v)))

def get_fcurves(obj):
    ad = obj.animation_data
    if not ad or not ad.action:
        return []
    action = ad.action
    if hasattr(action, "fcurves"):
        return list(action.fcurves)
    slot = getattr(ad, "action_slot", None)
    fcs = []
    for layer in action.layers:
        for strip in layer.strips:
            for cb in strip.channelbags:
                if slot is None or cb.slot_handle == slot.handle:
                    fcs.extend(cb.fcurves)
    return fcs

def get_keyframes(obj):
    frames = set()
    for fc in get_fcurves(obj):
        if fc.data_path.startswith("pose.bones"):
            for kp in fc.keyframe_points:
                frames.add(kp.co.x)
    return sorted(frames)

bones = [arm.pose.bones.get(n) for n in OS]
if None in bones:
    print("NO BONES:", [n for n, b in zip(OS, bones) if b is None])
else:
    frame_depart = scene.frame_current
    for f in get_keyframes(arm):
        scene.frame_set(int(f), subframe=f - int(f))
        a, b = (angle_world(pb) for pb in bones)
        print(f"{{1000, {{{a:.2f},{b:.2f}}}}},")
    scene.frame_set(frame_depart)
    print(".........................")
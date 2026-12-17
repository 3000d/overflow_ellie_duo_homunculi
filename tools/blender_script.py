import bpy
import math
import re
import subprocess
import sys
import time
from mathutils import Vector


def ensure_pyserial():
    try:
        import serial
        if getattr(serial, "__version__", None):
            return
    except ImportError:
        pass
    # Blender's own install dir is often not user-writable (needs admin on
    # Windows); install into Blender's per-user scripts/modules folder instead.
    # --ignore-installed skips pip's scan of other site-packages dirs on
    # sys.path, which errors out if a previous broken/admin-owned install is
    # sitting (unreadable) in Blender's own install dir.
    target = bpy.utils.user_resource('SCRIPTS', path="modules", create=True)
    if target not in sys.path:
        sys.path.insert(0, target)
    subprocess.check_call([
        sys.executable, "-m", "pip", "install",
        "--ignore-installed", "--target", target, "pyserial",
    ])
    for name in list(sys.modules):
        if name == "serial" or name.startswith("serial."):
            del sys.modules[name]  # drop any broken import cached above
    import serial  # noqa: F401


ensure_pyserial()

# Name only -- the StructRNA for the object/bones goes stale (Blender
# invalidates it on undo/redo, scene reload, re-evaluation, ...) long before
# this script's later callbacks (button presses, the frame-change handler)
# run, so we re-look the object and its bones up by name every time instead
# of holding onto a reference.
ARM_NAME = bpy.context.object.name

# Order must match the firmware's motor order (M1..M4), and the list length
# must match the firmware's NUM_MOTORS exactly.
OS = ["ABrasD", "AAvantBrasD", "ABrasG", "AAvantBrasG"]
NUM_MOTORS = len(OS)

AXE = Vector((0, -1, 0))
X_WORLD = Vector((1, 0, 0))

# Leave as None to auto-detect the board's port; set a string (e.g. "COM3" or
# "/dev/tty.usbserial-XXXX") to override, e.g. if more than one board is plugged in.
SERIAL_PORT = None
BAUD = 115200


def get_arm():
    return bpy.data.objects[ARM_NAME]


def angle_world(arm, pb):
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


def get_bones(arm):
    return [arm.pose.bones.get(n) for n in OS]


def current_positions():
    arm = get_arm()
    bones = get_bones(arm)
    # missing bones (e.g. TODO placeholders for not-yet-rigged axes) send 0.0
    # rather than blocking the whole panel from registering
    return tuple(0.0 if pb is None else angle_world(arm, pb) for pb in bones)


# ---- serial helpers (requires pyserial installed into Blender's python) ----

def find_arduino_port():
    from serial.tools import list_ports
    ports = list(list_ports.comports())
    for p in ports:
        text = f"{p.description} {p.manufacturer or ''}".lower()
        if "arduino" in text:
            return p.device
    if len(ports) == 1:
        return ports[0].device
    raise RuntimeError(
        "Could not auto-detect the Arduino. Available ports: "
        + ", ".join(f"{p.device} ({p.description})" for p in ports)
        + ". Pick one from the Port dropdown in the panel instead."
    )


# Backs the Port dropdown in the panel -- auto-detection alone isn't reliable
# (wrong board picked when several serial devices are plugged in, or no
# recognizable "arduino" string in some drivers' descriptions).
# Blender requires the returned (identifier, name, description) tuples to
# stay alive as long as the dropdown might reference them, so we keep them in
# a module-level list rather than a fresh one per call.
_port_items_cache = [("", "(auto-detect)", "Use SERIAL_PORT override or auto-detection")]


def _port_items(self, context):
    from serial.tools import list_ports
    global _port_items_cache
    items = [("", "(auto-detect)", "Use SERIAL_PORT override or auto-detection")]
    for p in list_ports.comports():
        items.append((p.device, f"{p.device} ({p.description})", p.device))
    _port_items_cache = items
    return _port_items_cache


def selected_port():
    wm = bpy.context.window_manager
    return getattr(wm, "robot_port", "") or None


# The board prints a status line on every state change and new frame, e.g.
# (one comma-separated value per motor in target=/current=):
#   PLAYING anim=wave kf=2 duration_ms=1000 prev_actual_ms=987 target=45.00,30.00,0.00,0.00 current=12.30,8.00,0.00,0.00
# This can arrive interleaved with the OK/ERR acks we're waiting for after an
# interactive move, so every blocking read goes through read_ack(), which
# siphons status lines into _status instead of mistaking them for an ack.
_POSITIONS_RE = r"[-\d.]+(?:,[-\d.]+){%d}" % (NUM_MOTORS - 1)
STATUS_RE = re.compile(
    r"^(?P<mode>\w+)(?P<needs_homing>\s+\(needs homing\))?"
    r"(?:\s+anim=(?P<anim>\S+)\s+kf=(?P<kf>\d+))?"
    r"\s+duration_ms=(?P<duration_ms>\d+)"
    r"\s+prev_actual_ms=(?P<prev_actual_ms>\d+)"
    rf"\s+target=(?P<target>{_POSITIONS_RE})\s+current=(?P<current>{_POSITIONS_RE})$"
)

_status = {
    "mode": None,
    "current": None,
    "target": None,
    "duration_ms": None,
    "prev_actual_ms": None,
    "needs_homing": False,
}

# the one serial connection kept open for live status monitoring; other
# actions reuse it when present instead of opening a competing connection to
# the same (usually exclusive) port
_monitor = {"ser": None}


def _handle_line(line):
    m = STATUS_RE.match(line)
    if not m:
        return False
    _status["mode"] = m.group("mode")
    _status["target"] = m.group("target")
    _status["current"] = m.group("current")
    _status["duration_ms"] = m.group("duration_ms")
    _status["prev_actual_ms"] = m.group("prev_actual_ms")
    _status["needs_homing"] = m.group("needs_homing") is not None
    # the board is the source of truth for mode (the physical switch can
    # take it out of INTERACTIVE on its own) -- keep the DEV/RUN toggle in
    # the panel in sync instead of trusting our own last enter_dev/exit_dev
    _interactive["active"] = _status["mode"] == "INTERACTIVE"
    return True


def read_ack(ser, timeout=2.0):
    deadline = time.time() + timeout
    while time.time() < deadline:
        line = ser.readline().decode(errors="replace").strip()
        if not line or _handle_line(line):
            continue
        return line
    return ""


def open_serial():
    if _monitor["ser"]:
        return _monitor["ser"]
    import serial
    port = SERIAL_PORT or selected_port() or find_arduino_port()
    ser = serial.Serial(port, BAUD, timeout=2)
    # Opening the port toggles DTR, which resets most Arduino boards -- wait
    # for it to actually finish rebooting and announce itself, rather than
    # guessing a fixed delay.
    deadline = time.time() + 5
    while time.time() < deadline:
        line = ser.readline().decode(errors="replace").strip()
        if line == "READY":
            break
    else:
        ser.close()
        raise RuntimeError("Board didn't print READY after reconnecting -- check the port/power.")
    return ser


def enter_interactive(ser):
    ser.write(b"DEV\n")
    print("<-", read_ack(ser))


def exit_interactive(ser):
    ser.write(b"RUN\n")
    print("<-", read_ack(ser))


def send_frame(ser, duration_ms, *positions, wait_ok=True):
    parts = ",".join(f"{p:.2f}" for p in positions)
    ser.write(f"{duration_ms},{parts}\n".encode())
    if wait_ok:
        print("<-", read_ack(ser))


def _tag_redraw():
    for window in bpy.context.window_manager.windows:
        for area in window.screen.areas:
            if area.type == 'VIEW_3D':
                area.tag_redraw()


def _poll_monitor():
    ser = _monitor["ser"]
    if not ser:
        return None  # stop the timer
    try:
        changed = False
        while ser.in_waiting:
            line = ser.readline().decode(errors="replace").strip()
            if line:
                changed = _handle_line(line) or changed
    except Exception:
        disconnect()  # port went away (unplugged, closed elsewhere, ...) -- full cleanup, not just stopping this timer
        return None
    if changed:
        _tag_redraw()
    return 0.2


def connect():
    if not _monitor["ser"]:
        _monitor["ser"] = open_serial()
        bpy.app.timers.register(_poll_monitor)


def disconnect():
    if _stream["frames"] is not None:
        stop_streaming()  # don't leave the frame-change handler sending to a closed/None port
    ser = _monitor["ser"]
    if ser and _interactive["active"]:
        try:
            exit_interactive(ser)  # leave the board back in PLAYING rather than stranding it in INTERACTIVE with no one left to send RUN
        except Exception:
            pass  # port's probably already on its way out -- just move on to closing it
    _monitor["ser"] = None  # clear first so any in-flight callback sees "disconnected" right away
    if ser:
        try:
            ser.close()
        except Exception:
            pass  # port may already be gone (unplugged, closed elsewhere, ...)
    _interactive["active"] = False
    _status.update(
        mode=None, current=None, target=None,
        duration_ms=None, prev_actual_ms=None, needs_homing=False,
    )
    _tag_redraw()


# ---- DEV/RUN: an explicit toggle for the board's interactive mode ----

_interactive = {"active": False}


def enter_dev():
    connect()
    enter_interactive(_monitor["ser"])
    _interactive["active"] = True


def exit_dev():
    if _monitor["ser"]:
        exit_interactive(_monitor["ser"])
    _interactive["active"] = False


# ---- 1. send the current viewport pose, 1000ms target ----

def send_current_position():
    send_frame(_monitor["ser"], 3000, *current_positions())


# ---- 2. stream the timeline to the robot as playback crosses keyframes ----

_stream = {"frames": None, "last_sent": None, "saved_range": None}


def _on_frame_change(scene_, _depsgraph=None):
    f = scene_.frame_current
    frames = _stream["frames"]
    if f not in frames or f == _stream["last_sent"]:
        return
    idx = frames.index(f)
    # wrap past the last keyframe back to the first, so the duration sent
    # for the last frame is the time to loop, not a meaningless 0 -> 1000ms
    # fallback -- Blender's own playback wraps frame_current the same way
    # once it hits frame_end, which we've set to match frames[-1] below
    if idx + 1 < len(frames):
        next_f = frames[idx + 1]
    else:
        next_f = frames[0] + (scene_.frame_end - scene_.frame_start + 1)
    duration_ms = int((next_f - f) / scene_.render.fps * 1000) or 1000
    send_frame(_monitor["ser"], duration_ms, *current_positions(), wait_ok=False)
    _stream["last_sent"] = f


def run_full_animation():
    scene = bpy.context.scene
    saved_range = (scene.frame_start, scene.frame_end)
    # only the active part of the timeline (the scene's current frame
    # range), not every keyframe in the whole action. round() rather than
    # int() and dedupe via the set -- two bones keyed a fraction of a frame
    # apart (e.g. 24.0 and 24.6) would otherwise truncate to the same int
    # frame, making the gap between them 0 and tripping the "or 1000"
    # fallback below into sending a wildly wrong 1000ms instead of the real
    # ~40ms gap.
    frames = sorted({round(f) for f in get_keyframes(get_arm())})
    frames = [f for f in frames if saved_range[0] <= f <= saved_range[1]]
    _stream.update(frames=frames, last_sent=None, saved_range=saved_range)
    # match the playback range to the animation so Blender's own end-of-range
    # loop wraps exactly at the last keyframe, instead of looping early/late
    # (or not visibly looping at all) relative to a mismatched scene range
    scene.frame_start = frames[0]
    scene.frame_end = frames[-1]
    # guard against a stale handler from a run whose teardown didn't fire
    # (an exception, or the port dropping) -- a duplicate would read the
    # frames list this run just installed, firing twice per frame
    if _on_frame_change not in bpy.app.handlers.frame_change_post:
        bpy.app.handlers.frame_change_post.append(_on_frame_change)
    scene.frame_set(frames[0])
    bpy.ops.screen.animation_play()


def stop_streaming():
    if _on_frame_change in bpy.app.handlers.frame_change_post:
        bpy.app.handlers.frame_change_post.remove(_on_frame_change)
    bpy.ops.screen.animation_cancel(restore_frame=False)
    saved_range = _stream["saved_range"]
    if saved_range:
        bpy.context.scene.frame_start, bpy.context.scene.frame_end = saved_range
    _stream.update(frames=None, last_sent=None, saved_range=None)


# ---- 3. export the full timeline for animations_library.cpp ----

def export_full_timeline():
    scene = bpy.context.scene
    frame_depart = scene.frame_current
    # only the active part of the timeline (the scene's current frame
    # range), not every keyframe in the whole action
    frames = [
        f for f in get_keyframes(get_arm())
        if scene.frame_start <= f <= scene.frame_end
    ]
    fps = scene.render.fps
    prev_f = None
    for f in frames:
        scene.frame_set(int(f), subframe=f - int(f))
        positions = ",".join(f"{p:.2f}" for p in current_positions())
        duration_ms = int((f - prev_f) / fps * 1000) if prev_f is not None else 1000
        prev_f = f
        print(f"{{{duration_ms}, {{{positions}}}}},")
    scene.frame_set(frame_depart)
    print(".........................")


# ---- GUI: a small panel in the 3D viewport sidebar (N panel > Robot) ----

class ROBOT_OT_connect(bpy.types.Operator):
    bl_idname = "robot.connect"
    bl_label = "Connect"

    def execute(self, context):
        try:
            connect()
        except Exception as e:
            self.report({'ERROR'}, str(e))
            return {'CANCELLED'}
        return {'FINISHED'}


class ROBOT_OT_disconnect(bpy.types.Operator):
    bl_idname = "robot.disconnect"
    bl_label = "Disconnect"

    def execute(self, context):
        disconnect()
        return {'FINISHED'}


class ROBOT_OT_enter_dev(bpy.types.Operator):
    bl_idname = "robot.enter_dev"
    bl_label = "DEV (enter interactive)"

    @classmethod
    def poll(cls, context):
        return not _interactive["active"]

    def execute(self, context):
        try:
            enter_dev()
        except Exception as e:
            self.report({'ERROR'}, str(e))
            return {'CANCELLED'}
        return {'FINISHED'}


class ROBOT_OT_exit_dev(bpy.types.Operator):
    bl_idname = "robot.exit_dev"
    bl_label = "RUN (exit interactive)"

    @classmethod
    def poll(cls, context):
        return _interactive["active"]

    def execute(self, context):
        exit_dev()
        return {'FINISHED'}


class ROBOT_OT_send_current(bpy.types.Operator):
    bl_idname = "robot.send_current"
    bl_label = "Send Current Position"

    @classmethod
    def poll(cls, context):
        return _interactive["active"]

    def execute(self, context):
        send_current_position()
        return {'FINISHED'}


class ROBOT_OT_run_stream(bpy.types.Operator):
    bl_idname = "robot.run_stream"
    bl_label = "Run Full Animation"

    @classmethod
    def poll(cls, context):
        return _interactive["active"] and _stream["frames"] is None

    def execute(self, context):
        run_full_animation()
        return {'FINISHED'}


class ROBOT_OT_stop_stream(bpy.types.Operator):
    bl_idname = "robot.stop_stream"
    bl_label = "Stop Streaming"

    @classmethod
    def poll(cls, context):
        return _stream["frames"] is not None

    def execute(self, context):
        stop_streaming()
        return {'FINISHED'}


class ROBOT_OT_export(bpy.types.Operator):
    bl_idname = "robot.export_timeline"
    bl_label = "Export Timeline (console)"

    def execute(self, context):
        export_full_timeline()
        return {'FINISHED'}


class ROBOT_PT_panel(bpy.types.Panel):
    bl_label = "Robot"
    bl_space_type = 'VIEW_3D'
    bl_region_type = 'UI'
    bl_category = "Robot"

    def draw(self, context):
        layout = self.layout

        box = layout.box()
        box.prop(context.window_manager, "robot_port", text="Port")
        if _monitor["ser"]:
            box.label(text=f"Mode: {_status['mode'] or '?'}")
            box.label(text=f"Current: {_status['current'] or '?'}")
            box.label(text=f"Target: {_status['target'] or '?'}")
            box.label(text=f"Duration: {_status['duration_ms'] or '?'} ms")
            box.label(text=f"Prev actual: {_status['prev_actual_ms'] or '?'} ms")
            if _status["needs_homing"]:
                box.label(text="Needs homing!", icon='ERROR')
            box.operator("robot.disconnect")
        else:
            box.label(text="Not connected")
            box.operator("robot.connect")
        layout.separator()

        if _interactive["active"]:
            layout.operator("robot.exit_dev")
        else:
            layout.operator("robot.enter_dev")
        layout.separator()

        layout.operator("robot.send_current")
        layout.separator()
        if _stream["frames"] is not None:
            layout.operator("robot.stop_stream")
        else:
            layout.operator("robot.run_stream")
        layout.separator()
        layout.operator("robot.export_timeline")


classes = (
    ROBOT_OT_connect,
    ROBOT_OT_disconnect,
    ROBOT_OT_enter_dev,
    ROBOT_OT_exit_dev,
    ROBOT_OT_send_current,
    ROBOT_OT_run_stream,
    ROBOT_OT_stop_stream,
    ROBOT_OT_export,
    ROBOT_PT_panel,
)


def register():
    for cls in classes:
        bpy.utils.register_class(cls)
    bpy.types.WindowManager.robot_port = bpy.props.EnumProperty(
        items=_port_items, name="Serial Port",
        description="Pick the board's port explicitly -- auto-detect isn't always reliable",
    )


def unregister():
    del bpy.types.WindowManager.robot_port
    for cls in classes:
        bpy.utils.unregister_class(cls)


# guard so re-running the script (Run Script) doesn't error on re-registration
for cls in classes:
    if hasattr(bpy.types, cls.__name__):
        bpy.utils.unregister_class(getattr(bpy.types, cls.__name__))
if hasattr(bpy.types.WindowManager, "robot_port"):
    del bpy.types.WindowManager.robot_port

_bones_at_load = get_bones(get_arm())
if None in _bones_at_load:
    # missing bones send 0.0 (see current_positions()) rather than blocking
    # registration -- expected while M3/M4 are still TODO placeholders
    print("WARNING, missing bones (will send 0.0 for these axes):", [n for n, b in zip(OS, _bones_at_load) if b is None])
register()
print("Robot panel ready: 3D viewport > N-panel > Robot tab")

# Duo Humonculi

AccelStepper animation engine for an Arduino Mega, driving `NUM_MOTORS` motors (`include/animation_types.h`) -- currently 4 (M1-M4, degrees), though only M1/M2 are wired/calibrated so far; M3/M4 are placeholders (see `TODO`s in `src/motors.cpp`, `src/animations_library.cpp`, `tools/blender_script.py`).

## Build / upload

```
pio run -t upload   # loops animations in animations_library.cpp
pio device monitor  # 115200 baud
```

## Animations

Animations live directly in [src/animations_library.cpp](src/animations_library.cpp) as `Keyframe` arrays, grouped into the `ANIMATIONS[]` array:

```cpp
static const Keyframe KF_wave[] = {
  { 1000, { 45.0f, 30.0f } },
};

const Animation ANIMATIONS[] = {
  { "wave", KF_wave, 1 },
};
```

`positions` has one entry per motor (`NUM_MOTORS`, in `include/animation_types.h`), in each motor's own unit (degrees for M1-M4). `duration_ms` is how long it takes to get there from the previous keyframe; motors move in sync, arriving together. `ANIMATION_COUNT` is computed from the size of `ANIMATIONS[]`, so it never needs updating by hand.

## Switch

- **Reset position**: releases the motors (driver disabled) for manual homing.
- **Play position**: re-enables the motors, zeroes their position, and (re)starts the animation loop from the beginning.

## Serial

The board prints a status line on every state change and every new frame/keyframe (not at a fixed interval):

```
PLAYING anim=wave kf=2 duration_ms=1000 prev_actual_ms=987 target=45.00,30.00,0.00,0.00 current=12.30,8.00,0.00,0.00
```

(`target=`/`current=` always list `NUM_MOTORS` comma-separated values.)

`prev_actual_ms` is how long the *previous* frame actually took to finish (vs. its own `duration_ms` target) -- compare the two to see if the motors are keeping up with the requested timing.

Send `DEV` to take over into interactive mode, pausing the animation loop. While interactive, send one keyframe per line in either format:

```
1000,55,103,0,0
{1000, {-67.26,83.75,0.0,0.0}},
```

(duration_ms, then one position per motor -- the second format is just pasted straight out of `animations_library.cpp`). The board replies `OK` or `ERR:...` after each one. Send `RUN` to hand control back to the animation loop, resuming from where it left off.

## Blender tool

[tools/blender_script.py](tools/blender_script.py) reads bone rotations from a Blender armature and talks to the board over serial: send the current viewport pose, stream a full animation live as it plays in Blender, or export a timeline's keyframes to paste into `animations_library.cpp`. Run it via Blender's Text Editor ("Run Script"), which adds a **Robot** tab to the 3D viewport sidebar (N-panel).

It needs `pyserial`, which must be installed where Blender's own bundled Python can find it, not your system Python. The script tries to do this for you on first run (`ensure_pyserial()`): if `import serial` fails or looks broken, it installs the package into Blender's per-user scripts/modules folder (via `bpy.utils.user_resource`), which doesn't need admin rights and is picked up automatically.

If that fails, install it manually instead -- **never install as Administrator**, and never into Blender's own `Program Files` install dir: that folder isn't user-writable, and admin-owned files there end up unreadable by Blender's normal (non-elevated) process, which looks like a successful install that still fails to import. Target one of Blender's own per-user folders instead, e.g.:

```
# macOS / Linux
<Blender install dir>/<version>/python/bin/python3.* -m pip install pyserial

# Windows
"C:\Program Files\Blender Foundation\Blender <version>\<version>\python\bin\python.exe" -m pip install --target "%APPDATA%\Blender Foundation\Blender\<version>\extensions\.local\lib\python3.*\site-packages" pyserial
```

Get the exact path to use, for your Blender build, from Blender's own Python console:
```python
import sys
print(sys.executable)   # confirms which python.exe is actually running
print(sys.path)         # any per-user folder already listed here works as --target
```

Gotcha: `%APPDATA%` already expands to `...\AppData\Roaming`, so don't write `%APPDATA%\Roaming\...` -- that silently installs into a nonexistent doubled-up path that pip reports success on, but that Blender never looks at.

The board's serial port is auto-detected; set `SERIAL_PORT` at the top of the script only if auto-detection picks the wrong device (e.g. more than one board plugged in).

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
  { 1000, { 45.0f, 30.0f, 0.0f, 0.0f } },
};

const Animation ANIMATIONS[] = {
  { "wave", KF_wave, 1 },
};
```

`positions` has one entry per motor (`NUM_MOTORS`, in `include/animation_types.h`), in each motor's own unit (degrees for M1-M4). `duration_ms` is how long it takes to get there from the previous keyframe; motors move in sync, arriving together.

## Switch

- **Reset position**: releases the motors (driver disabled) for manual homing.
- **Play position**: re-enables the motors, zeroes their position, and (re)starts the animation loop from the beginning.

## Serial

The board prints a status line on every state change and every new frame/keyframe (not at a fixed interval):

```
PLAYING anim=wave kf=2 duration_ms=1000 prev_actual_ms=987 target=45.00,30.00,0.00,0.00 current=12.30,8.00,0.00,0.00
```

(`target=`/`current=` always list `NUM_MOTORS` comma-separated values.)

`prev_actual_ms` is how long the *previous* frame actually took to finish (vs. its own `duration_ms` target). Compare the two to see if the motors are keeping up with the requested timing.

Send `DEV` to take over into interactive mode, pausing the animation loop. While interactive, send one keyframe per line in either format:

```
1000,55,103,0,0
{1000, {-67.26,83.75,0.0,0.0}},
```

(duration_ms, then one position per motor; the second format is just pasted straight out of `animations_library.cpp`). The board replies `OK` or `ERR:...` after each one. Send `RUN` to hand control back to the animation loop, resuming from where it left off.

## Blender tool

[tools/blender_script.py](tools/blender_script.py) reads bone rotations from a Blender armature and talks to the board over serial: send the current viewport pose, stream a full animation live as it plays in Blender, or export a timeline's keyframes to paste into `animations_library.cpp`. Run it via Blender's Text Editor ("Run Script"), which adds a **Robot** tab to the 3D viewport sidebar (N-panel).

It needs `pyserial`, installed where Blender's own bundled Python can find it (not your system Python). The script installs it for you on first run (`ensure_pyserial()`), into Blender's per-user scripts/modules folder. If that fails, install it manually into one of Blender's own per-user folders (never as Administrator, never into Blender's `Program Files` install dir):

```
# macOS / Linux
<Blender install dir>/<version>/python/bin/python3.* -m pip install pyserial

# Windows
"C:\Program Files\Blender Foundation\Blender <version>\<version>\python\bin\python.exe" -m pip install --target "%APPDATA%\Blender Foundation\Blender\<version>\extensions\.local\lib\python3.*\site-packages" pyserial
```

Get your Blender build's exact Python path from its Python console: `import sys; print(sys.executable)`. (`%APPDATA%` already expands to `...\AppData\Roaming` -- don't double it up.)
# Duo Humonculi

AccelStepper animation engine for an Arduino Mega, driving 2 motors (M1/M2, degrees; M3 planned, cm).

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

`positions` are in each motor's own unit (degrees for M1/M2). `duration_ms` is how long it takes to get there from the previous keyframe; motors move in sync, arriving together. `ANIMATION_COUNT` is computed from the size of `ANIMATIONS[]`, so it never needs updating by hand.

## Switch

- **Reset position**: releases the motors (driver disabled) for manual homing.
- **Play position**: re-enables the motors, zeroes their position, and (re)starts the animation loop from the beginning.

## Serial

With the play switch engaged, the board prints a status line once a second:

```
PLAYING anim=wave kf=2 target=45.00,30.00 current=12.30,8.00
```

Send `DEV` to take over into interactive mode, pausing the animation loop. While interactive, send one keyframe per line in either format:

```
1000,55,103
{1000, {-67.26,83.75}},
```

(duration_ms, pos0, pos1 -- the second format is just pasted straight out of `animations_library.cpp`). The board replies `OK` or `ERR:...` after each one. Send `RUN` to hand control back to the animation loop, resuming from where it left off.

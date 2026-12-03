# Duo Humonculi

AccelStepper animation engine for an Arduino Mega, driving 2 motors (M1/M2, degrees; M3 planned, cm).

## Build / upload

```
pio run -t upload                        # normal mode: loops animations in animations_library.cpp
pio run -e megaatmega2560_dev -t upload   # dev mode: play keyframes from serial
pio device monitor                        # 115200 baud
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

## Dev mode

After flashing `megaatmega2560_dev`, send one keyframe per line over serial:

```
duration_ms,pos0,pos1
```

Board replies `OK` or `ERR:...` after each one.

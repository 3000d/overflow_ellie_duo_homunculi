#include "animation_types.h"
#include "animations.h"

// static const Keyframe KF_home[] = {
//   { 800, { 0.0f, 0.0f } },
// };

// static const Keyframe KF_wave[] = {
//   { 1000, { 0.0f, 0.0f } },
//   { 1200, { 45.0f, 30.0f } },
//   { 1200, { -45.0f, -30.0f } },
//   { 1000, { 0.0f, 0.0f } },
// };

// static const Keyframe KF_bastien[] = {
//   { 1000, { -3.6660212209606575f, -153.11133975617867f } },
//   { 1000, { -4.22164655480277f, -143.1478696063143f } },
//   { 1000, { -4.597169384564272f, -117.24366683936724f } },
//   { 1000, { -7.208017868517853f, -93.2076779047696f } },
//   { 1000, { -6.255037432119117f, -139.88969178729977f } },
//   { 1000, { -3.6660212209606575f, -153.11133975617867f } },
// };

// TODO: M3/M4 positions are placeholder 0.0f until those axes are rigged in
// Blender and re-exported -- see the 4-motor plan.
static const Keyframe KF_bastienSlow[] = {
  {1000, {-66.54,84.31,0.0f,0.0f}},
  {1000, {-58.66,44.90,0.0f,0.0f}},
  {1000, {3.55,3.79,0.0f,0.0f}},
  {1000, {32.13,32.36,0.0f,0.0f}},
  {1000, {-8.52,84.33,0.0f,0.0f}},
  {1000, {-23.74,98.17,0.0f,0.0f}},
  {1000, {-80.90,72.15,0.0f,0.0f}},
};

static const Keyframe KF_bastienFast[] = {
  {1000, {-64.93,85.54,0.0f,0.0f}},
  {500, {-58.81,44.77,0.0f,0.0f}},
  {500, {3.56,3.80,0.0f,0.0f}},
  {500, {32.13,32.36,0.0f,0.0f}},
  {500, {-8.52,84.33,0.0f,0.0f}},
  {500, {-23.74,98.17,0.0f,0.0f}},
  {500, {-80.90,72.15,0.0f,0.0f}},
};

const Animation ANIMATIONS[] = {  // { "home", KF_home, 1 },}},
  // { "wave", KF_wave, 4 },
  // { "bastien", KF_bastien, 6 },
  // { "bastienSlow", KF_bastienSlow, 7 },
  { "bastienFast", KF_bastienFast, 7 },
};

const uint8_t ANIMATION_COUNT = sizeof(ANIMATIONS) / sizeof(ANIMATIONS[0]);
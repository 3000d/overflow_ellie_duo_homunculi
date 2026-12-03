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

static const Keyframe KF_bastien2[] = {
  {1000, {-67.26,83.75}},
  {1000, {-71.94,48.98}},
  {1000, {-66.78,85.62}},
  {1000, {9.88,122.96}},
  {1000, {-13.96,136.49}},
  {1000, {-23.25,97.96}},
  {1000, {-81.06,72.00}},
};

const Animation ANIMATIONS[] = {  // { "home", KF_home, 1 },}},
  // { "wave", KF_wave, 4 },
  // { "bastien", KF_bastien, 6 },
  { "bastien2", KF_bastien2, 7 },
};

const uint8_t ANIMATION_COUNT = sizeof(ANIMATIONS) / sizeof(ANIMATIONS[0]);
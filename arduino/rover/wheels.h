#pragma once
#include <math.h>
// Example calibration only. Measure on the actual rover before driving.
const float TRACK_M = 0.16f;
const float STEPS_PER_M = 20000.0f;
const float MAX_HZ = 900.0f;

inline void wheelSpeeds(float x, float yaw, float &left, float &right) {
  left = right = 0;
  if (!isfinite(x) || !isfinite(yaw) || fabs(x)>0.3f || fabs(yaw)>3.0f) return;
  left = (x - yaw*TRACK_M/2) * STEPS_PER_M;
  right = (x + yaw*TRACK_M/2) * STEPS_PER_M;
  float peak = fmax(fabs(left), fabs(right));
  if (peak > MAX_HZ) {
    left *= MAX_HZ/peak;
    right *= MAX_HZ/peak;
  }
}

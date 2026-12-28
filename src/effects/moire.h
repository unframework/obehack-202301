#include <math.h>

#include "../effects.h"

const float CENTER_X = (COLS - 1) / 2.0f;
const float CENTER_Y = (ROWS - 1) / 2.0f;

struct Grating {
  float angleRad;
  float periodMinPx;
  float periodMaxPx;
  unsigned long periodCycleMs;
  float originOrbitPx;
  unsigned long originCycleMs;
  float flarePerPx;
};

const Grating GRATINGS[] = {
    {0.05f, 0.095f, 0.105f, 67000, 3.0f, 180000, 0.001f},
    {M_PI / 2 - 0.04f, 0.1f, 0.3f, 300000, 2.5f, 230000, 0.0f},
};
const int GRATING_COUNT = sizeof(GRATINGS) / sizeof(GRATINGS[0]);

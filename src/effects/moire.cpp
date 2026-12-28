#include <Arduino.h>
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
};

const Grating GRATINGS[] = {
    {0.05f, 0.09f, 0.11f, 60000, 3.0f, 180000},
    {M_PI / 2 - 0.04f, 0.095f, 0.105f, 83000, 2.5f, 230000},
};
const int GRATING_COUNT = sizeof(GRATINGS) / sizeof(GRATINGS[0]);

struct GratingFrame {
  float waveX;
  float waveY;
  float originX;
  float originY;
};

float cyclePhase(unsigned long ms, unsigned long cycleMs) {
  return (ms % cycleMs) * (2.0f * M_PI / cycleMs);
}

GratingFrame frameOf(const Grating &grating, unsigned long ms) {
  const float period =
      grating.periodMinPx +
      (grating.periodMaxPx - grating.periodMinPx) *
          (0.5f + 0.5f * sinf(cyclePhase(ms, grating.periodCycleMs)));
  const float radPerPx = 2.0f * M_PI / period;

  const float originPhase = cyclePhase(ms, grating.originCycleMs);

  return {
      cosf(grating.angleRad) * radPerPx,
      sinf(grating.angleRad) * radPerPx,
      CENTER_X + grating.originOrbitPx * cosf(originPhase),
      CENTER_Y + grating.originOrbitPx * sinf(originPhase),
  };
}

void renderMoire(unsigned char *buffer) {
  const unsigned long ms = millis();

  GratingFrame frames[GRATING_COUNT];
  for (int i = 0; i < GRATING_COUNT; i++) {
    frames[i] = frameOf(GRATINGS[i], ms);
  }

  for (int pos = 0; pos < ROWS * COLS; pos++) {
    const int col = pos & 15;
    const int row = pos >> 4;

    float transmission = 1.0f;
    for (const GratingFrame &frame : frames) {
      const float phase = (col - frame.originX) * frame.waveX +
                          (row - frame.originY) * frame.waveY;
      transmission *= 0.5f + 0.5f * sinf(phase);
    }

    buffer[pos] = 255.0f * transmission;
  }
}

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
  float flarePerPx;
};

const Grating GRATINGS[] = {
    {0.05f, 0.095f, 0.105f, 60000, 3.0f, 180000, 0.001f},
    {M_PI / 2 - 0.04f, 0.1f, 0.3f, 300000, 2.5f, 230000, 0.0f},
};
const int GRATING_COUNT = sizeof(GRATINGS) / sizeof(GRATINGS[0]);

struct GratingFrame {
  float dirX;
  float dirY;
  float radPerPx;
  float flarePerPx;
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
      cosf(grating.angleRad),
      sinf(grating.angleRad),
      radPerPx,
      grating.flarePerPx,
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
      const float dx = col - frame.originX;
      const float dy = row - frame.originY;
      const float along = dx * frame.dirX + dy * frame.dirY;
      const float across = dy * frame.dirX - dx * frame.dirY;

      const float phase =
          along * frame.radPerPx * (1.0f + across * frame.flarePerPx);
      transmission *= 0.5f + 0.5f * sinf(phase);
    }

    buffer[pos] = 255.0f * transmission;
  }
}

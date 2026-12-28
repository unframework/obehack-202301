#include <Arduino.h>

#include "effects/moire.h"

namespace {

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

} // namespace

void renderMoireReference(unsigned char *buffer) {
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

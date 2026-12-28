#include <Arduino.h>
#include <FastLED.h>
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

struct GratingFrame {
  double dirX;
  double dirY;
  double turnsPerPx;
  double flarePerPx;
  double originX;
  double originY;
};

double cyclePhase(unsigned long ms, unsigned long cycleMs) {
  return (ms % cycleMs) * (2.0 * M_PI / cycleMs);
}

GratingFrame frameOf(const Grating &grating, unsigned long ms) {
  const double period =
      grating.periodMinPx +
      (grating.periodMaxPx - grating.periodMinPx) *
          (0.5 + 0.5 * sin(cyclePhase(ms, grating.periodCycleMs)));

  const double originPhase = cyclePhase(ms, grating.originCycleMs);

  return {
      cos(grating.angleRad),
      sin(grating.angleRad),
      1.0 / period,
      grating.flarePerPx,
      CENTER_X + grating.originOrbitPx * cos(originPhase),
      CENTER_Y + grating.originOrbitPx * sin(originPhase),
  };
}

double turnsAt(const GratingFrame &frame, int col, int row) {
  const double dx = col - frame.originX;
  const double dy = row - frame.originY;
  const double along = dx * frame.dirX + dy * frame.dirY;
  const double across = dy * frame.dirX - dx * frame.dirY;

  return along * frame.turnsPerPx * (1.0 + across * frame.flarePerPx);
}

// full uint32 range is one turn, so overflow wraps the angle
uint32_t phaseOf(double turns) {
  return (uint32_t)(int64_t)llround((turns - floor(turns)) * 4294967296.0);
}

struct QuadraticWalk {
  uint32_t value;
  uint32_t step;
  uint32_t stepStep;

  uint32_t next() {
    const uint32_t current = value;
    value += step;
    step += stepStep;
    return current;
  }
};

// phase is quadratic in (col, row), so forward differences walk it exactly
struct GratingWalk {
  QuadraticWalk rowStart;
  QuadraticWalk rowSlope;
  uint32_t colCurvature;
};

GratingWalk walkOf(const GratingFrame &frame) {
  const double t00 = turnsAt(frame, 0, 0);
  const double t10 = turnsAt(frame, 1, 0);
  const double t20 = turnsAt(frame, 2, 0);
  const double t01 = turnsAt(frame, 0, 1);
  const double t11 = turnsAt(frame, 1, 1);
  const double t02 = turnsAt(frame, 0, 2);

  return {
      {phaseOf(t00), phaseOf(t01 - t00), phaseOf(t02 - 2 * t01 + t00)},
      {phaseOf(t10 - t00), phaseOf(t11 - t01 - t10 + t00), 0},
      phaseOf(t20 - 2 * t10 + t00),
  };
}

uint8_t transmissionOf(uint32_t phase) {
  return (sin16(phase >> 16) + 32768) >> 8;
}

void renderMoire(unsigned char *buffer) {
  const unsigned long ms = millis();

  GratingWalk walks[GRATING_COUNT];
  for (int i = 0; i < GRATING_COUNT; i++) {
    walks[i] = walkOf(frameOf(GRATINGS[i], ms));
  }

  for (int row = 0; row < ROWS; row++) {
    QuadraticWalk cols[GRATING_COUNT];
    for (int i = 0; i < GRATING_COUNT; i++) {
      cols[i] = {walks[i].rowStart.next(), walks[i].rowSlope.next(),
                 walks[i].colCurvature};
    }

    for (int col = 0; col < COLS; col++) {
      uint8_t transmission = 255;
      for (QuadraticWalk &walk : cols) {
        transmission = scale8(transmission, transmissionOf(walk.next()));
      }

      buffer[row * COLS + col] = transmission;
    }
  }
}

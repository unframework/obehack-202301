#include <cstdio>
#include <cstdlib>
#include <string>

#include "Arduino.h"
#include "effects.h"

void renderMoireReference(unsigned char *buffer);

const int MAX_LEVEL_DIFF = 4;
const uint32_t SAMPLE_STEP_MS = 997;
const int SAMPLE_COUNT = 200000;
const uint32_t DUMP_MS[] = {0, 20000, 45000, 90000, 150000, 240000};

uint32_t currentMs = 0;

uint32_t millis() { return currentMs; }

struct FramePair {
  unsigned char reference[ROWS * COLS];
  unsigned char integer[ROWS * COLS];
};

FramePair renderAt(uint32_t ms) {
  currentMs = ms;

  FramePair pair;
  renderMoireReference(pair.reference);
  renderMoire(pair.integer);
  return pair;
}

void writePgm(const std::string &path, const unsigned char *buffer) {
  FILE *file = fopen(path.c_str(), "wb");
  if (!file) {
    perror(path.c_str());
    exit(2);
  }

  fprintf(file, "P5\n%d %d\n255\n", COLS, ROWS);
  fwrite(buffer, 1, ROWS * COLS, file);
  fclose(file);
}

void dumpAt(const std::string &dir, uint32_t ms) {
  const FramePair pair = renderAt(ms);
  const std::string prefix = dir + "/" + std::to_string(ms);

  writePgm(prefix + "-reference.pgm", pair.reference);
  writePgm(prefix + "-integer.pgm", pair.integer);
}

int main(int argc, char **argv) {
  int maxDiff = 0;
  uint32_t maxDiffMs = 0;
  long long diffSum = 0;
  long long overOneCount = 0;

  for (int i = 0; i < SAMPLE_COUNT; i++) {
    const uint32_t ms = (i - SAMPLE_COUNT / 2) * SAMPLE_STEP_MS; // straddles rollover
    const FramePair pair = renderAt(ms);

    for (int pos = 0; pos < ROWS * COLS; pos++) {
      const int diff = abs(pair.reference[pos] - pair.integer[pos]);
      diffSum += diff;
      overOneCount += diff > 1;

      if (diff > maxDiff) {
        maxDiff = diff;
        maxDiffMs = ms;
      }
    }
  }

  const double pixelCount = (double)SAMPLE_COUNT * ROWS * COLS;
  printf("frames: %d\n", SAMPLE_COUNT);
  printf("mean level diff: %.4f\n", diffSum / pixelCount);
  printf("pixels off by >1: %.4f%%\n", 100.0 * overOneCount / pixelCount);
  printf("max level diff: %d (at %u ms)\n", maxDiff, maxDiffMs);

  if (argc > 1) {
    for (uint32_t ms : DUMP_MS) {
      dumpAt(argv[1], ms);
    }
    dumpAt(argv[1], maxDiffMs);
  }

  return maxDiff > MAX_LEVEL_DIFF;
}

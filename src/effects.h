#pragma once

#define ROWS 16
#define COLS 16

struct effect_t {
  const char *name;
  void (*render)(unsigned char *buffer);
};

extern const struct effect_t effects[];
extern const int effectCount;

void render16x16(unsigned char *buffer);

void renderSmoke(unsigned char *buffer);
void renderMoire(unsigned char *buffer);

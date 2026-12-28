#include "../effects.h"

const struct effect_t effects[] = {
    {"moire", renderMoire},
    {"smoke", renderSmoke},
};
const int effectCount = sizeof(effects) / sizeof(effects[0]);

void render16x16(unsigned char *buffer) { renderMoire(buffer); }

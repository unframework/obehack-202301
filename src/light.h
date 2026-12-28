// user-facing light state, with effect persisted in flash
struct lightState_t {
  bool on;
  unsigned char effect; // index into effects[]
};

extern struct lightState_t lightState;

void loadLightSettings();

// commits to flash only once changes settle, to limit flash wear
void persistLightSettings();

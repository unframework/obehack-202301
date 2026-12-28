#include <Arduino.h>
#include <EEPROM.h>

#include "effects.h"
#include "light.h"

#define SETTINGS_MAGIC 0x0c
#define SETTINGS_SETTLE_MS 5000

struct storedSettings_t {
  unsigned char magic;
  unsigned char effect;
};

struct lightState_t lightState = {
    true,  // on
    0,     // effect
    false, // streaming
};

struct storedSettings_t storedSettings;
bool storedSettingsPending = false;
unsigned long storedSettingsChangeTime = 0;

void loadLightSettings() {
  EEPROM.begin(sizeof(storedSettings));
  EEPROM.get(0, storedSettings);

  if (storedSettings.magic == SETTINGS_MAGIC &&
      storedSettings.effect < effectCount) {
    lightState.effect = storedSettings.effect;
  }
}

void persistLightSettings() {
  const unsigned long currentTime = millis();

  if (storedSettings.magic != SETTINGS_MAGIC ||
      storedSettings.effect != lightState.effect) {
    storedSettings = {SETTINGS_MAGIC, lightState.effect};
    storedSettingsPending = true;
    storedSettingsChangeTime = currentTime;
  }

  if (storedSettingsPending &&
      currentTime - storedSettingsChangeTime >= SETTINGS_SETTLE_MS) {
    EEPROM.put(0, storedSettings);
    EEPROM.commit();
    storedSettingsPending = false;
  }
}

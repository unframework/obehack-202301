#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <PubSubClient.h>

#include "../arduino_secrets.h"
#include "effects.h"
#include "ha.h"
#include "light.h"

#define MQTT_PORT 1883
#define MQTT_BUFFER_SIZE 1024
#define RECONNECT_WAIT_MS 30000

#define STREAM_EFFECT_NAME "stream"

// connect attempts block the main loop, so keep them short
#define CONNECT_TIMEOUT_MS 1000
#define SOCKET_TIMEOUT_S 2

WiFiClient mqttWiFiClient;
PubSubClient mqtt(mqttWiFiClient);

struct haState_t haState = {
    false, // commanded
};

String deviceId;
String baseTopic;
String discoveryTopic;
String availabilityTopic;
String commandTopic;
String effectCommandTopic;

unsigned long lastConnectAttemptTime = 0;

// keys are HA discovery abbreviations, "~" expands to baseTopic
String discoveryConfig() {
  String effectList;
  for (int i = 0; i < effectCount; i++) {
    effectList += "\"" + String(effects[i].name) + "\",";
  }
  effectList += "\"" STREAM_EFFECT_NAME "\"";

  return String("{") +
         "\"~\":\"" + baseTopic + "\"," +
         "\"name\":null," +
         "\"uniq_id\":\"" + deviceId + "\"," +
         "\"avty_t\":\"~/status\"," +
         "\"cmd_t\":\"~/set\"," +
         "\"stat_t\":\"~/state\"," +
         "\"fx_cmd_t\":\"~/effect/set\"," +
         "\"fx_stat_t\":\"~/effect\"," +
         "\"fx_list\":[" + effectList + "]," +
         "\"dev\":{\"ids\":[\"" + deviceId + "\"]," +
         "\"name\":\"ObeHack\",\"mf\":\"unframework\"," +
         "\"mdl\":\"IKEA Obegraensad\"}" +
         "}";
}

int findEffect(const char *name) {
  for (int i = 0; i < effectCount; i++) {
    if (strcmp(effects[i].name, name) == 0) {
      return i;
    }
  }

  return -1;
}

void onMessage(char *topic, byte *payload, unsigned int length) {
  char value[32];
  const unsigned int valueLength = min(length, sizeof(value) - 1);
  memcpy(value, payload, valueLength);
  value[valueLength] = 0;

  if (commandTopic == topic) {
    lightState.on = strcmp(value, "ON") == 0;
  } else if (effectCommandTopic == topic) {
    if (strcmp(value, STREAM_EFFECT_NAME) == 0) {
      lightState.streaming = true;
    } else {
      const int effect = findEffect(value);
      if (effect < 0) {
        return;
      }
      lightState.effect = effect;
      lightState.streaming = false;
    }
  } else {
    return;
  }

  haState.commanded = true;
}

void connectMQTT() {
  Serial.printf("Connecting to MQTT at %s\n", SECRET_MQTT_HOST);

  if (!mqtt.connect(deviceId.c_str(), SECRET_MQTT_USER, SECRET_MQTT_PASSWORD,
                    availabilityTopic.c_str(), 0, true, "offline")) {
    Serial.printf("MQTT connect failed, state %d\n", mqtt.state());
    return;
  }

  mqtt.publish(discoveryTopic.c_str(), discoveryConfig().c_str(), true);
  mqtt.publish(availabilityTopic.c_str(), "online", true);
  publishHALightState();

  mqtt.subscribe(commandTopic.c_str());
  mqtt.subscribe(effectCommandTopic.c_str());

  Serial.println("MQTT connected");
}

void initHA() {
  const String chipId = String(ESP.getChipId(), HEX);
  deviceId = "obehack_" + chipId;
  baseTopic = "obehack/" + chipId;
  discoveryTopic = "homeassistant/light/" + deviceId + "/config";
  availabilityTopic = baseTopic + "/status";
  commandTopic = baseTopic + "/set";
  effectCommandTopic = baseTopic + "/effect/set";

  mqttWiFiClient.setTimeout(CONNECT_TIMEOUT_MS);
  mqtt.setServer(SECRET_MQTT_HOST, MQTT_PORT);
  mqtt.setSocketTimeout(SOCKET_TIMEOUT_S);
  mqtt.setBufferSize(MQTT_BUFFER_SIZE);
  mqtt.setCallback(onMessage);

  lastConnectAttemptTime = millis() - RECONNECT_WAIT_MS;
}

void updateHA() {
  haState.commanded = false;

  if (mqtt.connected()) {
    mqtt.loop();
    return;
  }

  const unsigned long currentTime = millis();
  if (WiFi.status() == WL_CONNECTED &&
      currentTime - lastConnectAttemptTime >= RECONNECT_WAIT_MS) {
    lastConnectAttemptTime = currentTime;
    connectMQTT();
  }
}

void publishHALightState() {
  if (!mqtt.connected()) {
    return;
  }

  mqtt.publish((baseTopic + "/state").c_str(), lightState.on ? "ON" : "OFF",
               true);
  mqtt.publish((baseTopic + "/effect").c_str(),
               lightState.streaming ? STREAM_EFFECT_NAME
                                    : effects[lightState.effect].name,
               true);
}

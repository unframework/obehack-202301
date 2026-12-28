// IKEA Obegraensad sketch 2023-01

#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <WiFiUdp.h>

#include "arduino_secrets.h"
#include "src/button.h"
#include "src/effects.h"
#include "src/ha.h"
#include "src/led.h"
#include "src/light.h"

/*

Sample arduino_secrets.h:

#define SECRET_SSID "mySSID"
#define SECRET_PASSWORD "password123"
#define SECRET_MQTT_HOST "192.168.1.10"
#define SECRET_MQTT_USER "obehack"
#define SECRET_MQTT_PASSWORD "password123"

*/
const char *ssid = SECRET_SSID;
const char *password = SECRET_PASSWORD;

const char *mDNSDomain = "esp8266";

WiFiUDP UDP;
unsigned int localUDPPort = 7007; // local port to listen on

unsigned char inputBuffer[256]; // pixel buffer as received over UDP

#define STREAM_IDLE_MS (5 * 60000UL)
#define INACTIVITY_WAIT_MS (6 * 60 * 60000UL)
#define RENDER_REPORT_FRAMES 256

// simple 16x16 render buffer
unsigned char renderBuffer[256];

unsigned long streamFrameTime = 0;
unsigned long activityTime = 0;

unsigned long renderMicrosTotal = 0;
unsigned int renderFrameCount = 0;

void applyLightState() {
  if (lightState.on) {
    startLEDOutput();
  } else {
    stopLEDOutput();
  }
}

void setLightOn(bool on) {
  lightState.on = on;
  applyLightState();
  publishHALightState();
}

void setStreaming(bool streaming) {
  if (lightState.streaming != streaming) {
    lightState.streaming = streaming;
    publishHALightState();
  }
}

void ambienceYield() {
  const unsigned long currentTime = millis();

  if (lightState.streaming &&
      currentTime - streamFrameTime >= STREAM_IDLE_MS) {
    setStreaming(false);
  }

  if (lightState.on && !lightState.streaming) {
    const unsigned long renderStartMicros = micros();
    effects[lightState.effect].render(renderBuffer);
    renderMicrosTotal += micros() - renderStartMicros;

    updateRenderQueue(renderBuffer);

    renderFrameCount++;
    if (renderFrameCount == RENDER_REPORT_FRAMES) {
      Serial.printf("render: %lu us/frame\n",
                    renderMicrosTotal / RENDER_REPORT_FRAMES);
      renderMicrosTotal = 0;
      renderFrameCount = 0;
    }
  }

  if (lightState.on && currentTime - activityTime >= INACTIVITY_WAIT_MS) {
    setLightOn(false);
  }

  updateButton();

  if (buttonState.pressed || buttonState.released) {
    activityTime = currentTime;
  }

  if (buttonState.pressed && !lightState.on) {
    setLightOn(true);
  }

  // when long-press is detected, shut down display to signal power-down
  if (longPressState.pressed) {
    stopLEDOutput();
  }

  // only when long-press is *released* do the actual power-down (this helps
  // avoid reset pin jitter due to button noise)
  if (longPressState.released) {
    ESP.deepSleep(0);
  }

  persistLightSettings();
}

void setup() {
  activityTime = millis();

  // button and reference pin
  initButton();

  loadLightSettings();

  // test pattern
  effects[lightState.effect].render(renderBuffer);
  updateRenderQueue(renderBuffer);

  // start the hardware display loop
  initLEDOutput();

  // proceed with other initialization
  Serial.begin(115200);
  Serial.println();

  Serial.printf("Connecting to %s ", ssid);
  ambienceYield();

  WiFi.begin(ssid, password);
  ambienceYield();

  unsigned int idleReportCounter = 0;
  while (WiFi.status() != WL_CONNECTED) {
    ambienceYield();

    delay(1);

    idleReportCounter++;
    if ((idleReportCounter & 0x3ff) == 0) {
      idleReportCounter = 0;
      Serial.print(".");
    }
  }

  Serial.println(" connected");
  ambienceYield();

  UDP.begin(localUDPPort);
  ambienceYield();

  Serial.printf("Now listening at IP %s, UDP port %d\n",
                WiFi.localIP().toString().c_str(), localUDPPort);

  if (!MDNS.begin(mDNSDomain)) {
    ambienceYield();
    Serial.println("Error setting up MDNS responder!");
  } else {
    ambienceYield();
    Serial.println("mDNS responder started");
  }

  initHA();
}

void loop() {
  ambienceYield();

  updateHA();

  if (haState.commanded) {
    activityTime = streamFrameTime = millis();
    applyLightState();
    publishHALightState();
  }

  const int packetSize = UDP.parsePacket();

  if (packetSize == sizeof(inputBuffer) &&
      UDP.read(inputBuffer, sizeof(inputBuffer)) == packetSize) {
    activityTime = streamFrameTime = millis();
    setStreaming(true);
    updateRenderQueue(inputBuffer);
  }
}

# ObeHack

## Dev

Run services:

```
docker-compose up
```

Go to http://localhost:8080.

## Firmware build

Built with [PlatformIO](https://platformio.org/) (`pipx install platformio`). Needs `arduino_secrets.h` next to the sketch (see sample in `obehack-202301.ino`).

```
pio run
pio run -t upload
pio device monitor
```

## Home Assistant

The panel connects to an MQTT broker (eg the Mosquitto add-on) using `SECRET_MQTT_*` from `arduino_secrets.h`, and appears in Home Assistant via MQTT Discovery as a light with on/off and effect select. Use the broker IP, since `.local` hostnames don't resolve on the ESP8266.

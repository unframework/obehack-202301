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

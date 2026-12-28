# ObeHack

## Dev

Run services:

```
docker-compose up
```

Go to http://localhost:8080.

## Moire check

The moire effect renders with integer math. `vfb-wrapper/check` compares it against the original float implementation over many timestamps, and fails if any pixel is off by more than 4 levels:

```
git clone --depth 1 --branch add_host_platform https://github.com/jandelgado/FastLED.git /tmp/FastLED
make -C vfb-wrapper/check SKETCH_DIR=../../src FASTLED_DIR=/tmp/FastLED/src run
```

Add `DUMP_DIR=<dir>` to also write sample reference/integer frames as PGM files.

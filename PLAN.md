# ObeHack Plan

## Goals

- Custom-hacked IKEA Obegränsad 16x16 LED panel, used for home decor or possibly live show visuals.
- Built-in ambient effects (eg smoke, moire) or pixel frames streamed in over the network.
- Control the panel remotely: on/off, effect selection.

## Context

- Drive LED panel lights using an ESP8266 (NodeMCU 1.0).
- ESP8266 has tight RAM and CPU; the LED duty cycle is driven by a timer ISR, so network work must stay light.
- Panel LED output is via monochrome bit buffer; grayscale is implemented as per-pixel PWM, collated into frames at really fast FPS.
- Effects can be previewed in the browser via an Emscripten build (`vfb-wrapper`, `vfb-ui`).
- Remote control: most likely UDP over WiFi

## Tasks

- ✅ raw 256-byte UDP frame input on port 7007
- ✅ ambient effects: smoke, moire
- ✅ web UI for effect preview
- ✅ soft power button with long-press power-down and inactivity timeout
- ✅ PlatformIO build
- remote control via MQTT for Home Assistant integration
  - ✅ keep deep sleep only triggered via long-press, inactivity just blanks LEDs
  - ✅ MQTT with Home Assistant Discovery: `light` entity with on/off and effect select, last-will packet support
  - ✅ stream as an effect: auto-switch on 256-byte frames, back to last ambient effect after 5 min idle
  - stream mode improvements: idle anim (corner pixel blink?)
  - TBD: switch stream mode to accept DDP on port 4048 instead of raw bytes

## TBD

- TouchDesigner support: no native DDP output; consider sACN/Art-Net

---
name: Deployment and Flashing Rules
description: Reliable upload/monitor workflow for ESP32 hardware deployment
applyTo: "platformio.ini,src/**/*.cpp,docs/firmware.md"
---
# Deployment Instructions

- Keep upload/monitor commands in docs consistent with `platformio.ini` settings.
- Keep explicit COM pinning when auto-detection is unstable (`upload_port`, `monitor_port`).
- Prefer upload + monitor combined runs for behavior validation after flashing.
- Include expected boot markers in docs when deployment behavior changes.
- Do not remove safety diagnostics during deployment tasks; they are needed for field debugging.

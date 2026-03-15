# Components & Specs

## Controllers Considered

| Name | CPU | Flash / RAM | Wi-Fi | I2S | Price (AUD) | Link |
|------|-----|-------------|-------|-----|-------------|------|
| Arduino Nano 3.0 (ATmega328) | 16 MHz AVR | 32 KB / 2 KB | No | No | ~$8 | — |
| ESP32-WROOM-32D | 240 MHz Xtensa LX6 dual-core | 4 MB / 520 KB | 802.11 b/g/n | Yes | — | [Datasheet](https://documentation.espressif.com/esp32-wroom-32d_esp32-wroom-32u_datasheet_en.pdf) |
| ESP32 DevKitC (WROOM-32) | 240 MHz Xtensa LX6 dual-core | 4 MB / 520 KB | 802.11 b/g/n, 150 Mbps | Yes | $19.94 | [Maker Store](https://www.makerstore.com.au/product/esp32-development-board/) |

> **Selected: ESP32 DevKitC** — see [Design Decisions](design.md#controller-recommendation) for the full reasoning.

### ESP32 DevKitC Key Specs

> Source: [Maker Store product page](https://www.makerstore.com.au/product/esp32-development-board/)

- 38-pin full-size header; supply voltage 3.3V–5V via USB or Vin pin
- Wi-Fi: 802.11 b/g/n (2.4 GHz), WPA/WPA2/WPA2-Enterprise, SoftAP + Station mode
- Bluetooth 4.2 BR/EDR + BLE
- I/O logic: 3.3V (use 3.3–5V logic converters when interfacing with 5V peripherals)
- Programmable via PlatformIO (VS Code extension) using the Arduino framework. Board ID: `esp32dev`, platform: `espressif32`
- Pinout reference: [ESP32 DevKitC Pinout — Espressif Docs](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/hw-reference/esp32/get-started-devkitc.html)

---

## Sensors Considered

| Name | Type | Supply | Range | Output | Response | Ambient Light Immunity | Link |
|------|------|--------|-------|--------|----------|------------------------|------|
| HC-SR04 | Ultrasonic | 5V | 2–400cm | TRIG/ECHO pulse | ~20ms per reading | **Complete** — sound-based; unaffected by light | [Maker Store](https://www.makerstore.com.au/product/robo-sensor-hc-sr04/) |

### HC-SR04 — Full Specifications

> Source: [Maker Store](https://www.makerstore.com.au/product/robo-sensor-hc-sr04/) · [Datasheet — InfoDatasheet](https://infodatasheet.com/hc-sr04-datasheet.html)

| Parameter | Value |
|-----------|-------|
| Operating Voltage | 5V |
| Ultrasonic Frequency | ~40kHz |
| Measuring Range | 2cm–400cm |
| Accuracy | ±3mm |
| Operating Angle | 15° cone |
| Blind Spot | First 2cm cannot be measured |
| Temperature Sensitivity | Speed of sound varies with temperature (~0.6 m/s per °C) — measurements drift slightly in extreme temp changes |
| Soft/angled surfaces | May absorb or scatter sound pulses, reducing maximum effective range |

---

## DFPlayer Mini — Audio Module

> Source: [DFRobot Official Wiki](https://wiki.dfrobot.com/DFPlayer_Mini_SKU_DFR0299) · [ArduinoYard wiring guide](https://arduinoyard.com/dfplayer-mini-with-esp32/)

| Parameter | Value |
|-----------|-------|
| Input Voltage | 3.2–5V |
| Formats Supported | MP3, WAV |
| microSD Support | FAT16 / FAT32, up to 32GB |
| Built-in Amplifier | 3W |
| Volume Range | 0–30 (software command) |
| Serial Baud Rate | 9600 bps (UART) |
| Logic Level | 3.3V–5V (direct connection to ESP32 3.3V logic works without a resistor) |
| BUSY Pin | LOW when playing, HIGH when idle — useful to prevent overlapping tracks |
| Folder Support | Files in `/01/`, `/02/` folders addressed by `playFolder(folder, track)` |

See [Audio Setup](audio.md) for SD card preparation, file naming conventions, and volume tuning guidance.

---

## Speaker

> Source: [Amazon AU — 4Ω 3W Loudspeaker ×4 pack](https://www.amazon.com.au/dp/B0FN7G4ZMC)

| Parameter | Value |
|-----------|-------|
| Impedance | 4Ω |
| Power Rating | 3W |
| Connector | JST-PH2.0mm 2-pin |
| Dimensions | 44mm × 28mm × 15mm |
| Frequency Response | 500Hz – 20kHz |
| Quantity purchased | 4 units |

Connect directly to the DFPlayer Mini SPK_1 and SPK_2 terminals. Keep speaker wires short (30cm or under) — longer runs pick up electrical noise from the ESP32's switching regulators and degrade audio quality.

---

## Optional Display — 0.91 inch I2C OLED (Future)

> Source: [Maker Store — 0.91 Inch OLED White Display (I2C)](https://www.makerstore.com.au/product/mb-elc-disp-oled-0d91/)
>
> **Not required for core doorbell behavior.**

| Parameter | Value |
|-----------|-------|
| Display Type | OLED (white) |
| Size | 0.91 inch |
| Resolution | 128x32 |
| Interface | I2C |
| Voltage | 3.3V to 5V |

Potential use in this project:
- Show boot status without opening Serial Monitor
- Show last trigger time and track request
- Show DFPlayer error hints on-device

Recommended ESP32 pins (optional feature):
- `GPIO21` SDA
- `GPIO22` SCL

---

## Optional Power Upgrade — Solar + 18650 (Future)

> Source: [TP4056 USB/Solar charger module](https://www.makerstore.com.au/product/mb-elc-pv-tp4056/) · [5.5V 0.5W solar panel](https://www.makerstore.com.au/product/mb-elc-pv-5d5v-0d5w/) · [18650 holder with switch](https://www.makerstore.com.au/product/mb-elc-bh-18650-single-sw/)
>
> **Optional feature.** This is a power-system upgrade path, not required for current USB-powered bench validation.

### Module Specs (as listed by supplier)

| Module | Key Specs |
|--------|-----------|
| TP4056 1-cell Li-ion charger | Input: 4.5V to 5.5V, full-charge: 4.2V, max charge current: 1A, USB-C plus solder pads for solar input |
| Solar panel (MB-ELC-PV-5D5V-0D5W) | 5.5V typical, 0.5W, 90mA typical current, epoxy-coated, 70 x 55 x 3mm |
| 18650 holder with switch | Single 18650 cell, latching inline switch, output equals battery voltage (depends on state of charge) |

### What Each Part Means In Practice

- Solar panel harvests energy (source).
- TP4056 manages single-cell Li-ion charging (charger).
- 18650 cell stores energy for night/low-light use (storage).
- ESP32 + DFPlayer are the load and still need a stable rail (regulated 5V or regulated 3.3V depending wiring plan).

### Integration Notes Before Buying More Hardware

- The listed panel is ~90mA typical. Many TP4056 boards are configured near 1A default charge current, so charging can be very slow or unstable unless charge current is configured for the available panel current.
- Basic TP4056 boards are charger-first modules. For always-on loads, add a proper power-path/load-sharing stage (or use a charger designed with integrated load sharing) so the battery is not forced into constant charge/discharge cycling.
- ESP32-DevKitC power inputs are mutually exclusive per Espressif docs: use only one source path at a time (`Micro-USB`, `5V` pin, or `3V3` pin).
- Keep lithium safety controls in scope: cell polarity checks, protected cell/module preference, and thermal awareness when charging in enclosures.

---

## INMP441 — I2S MEMS Microphone (Phase 3)

> Source: [Amazon AU — INMP441 Omnidirectional Microphone Module](https://www.amazon.com.au/dp/B09K65CMHX)
>
> **Not yet wired — reserved for Phase 3 TTS implementation.**

| Parameter | Value |
|-----------|-------|
| Interface | I2S (24-bit digital output) |
| Supply Voltage | 1.8V – 3.3V |
| Type | MEMS omnidirectional, bottom port |
| SNR | High (suitable for voice capture) |
| Channel select | L/R pin: LOW = left channel output, HIGH = right channel |

### Pin Reference

| Pin | Function |
|-----|----------|
| VCC | 3.3V supply |
| GND | Ground |
| SCK | I2S serial clock |
| WS | I2S word select (left/right frame sync) |
| SD | I2S serial data output |
| L/R | Channel select — tie to GND for left channel |

This microphone is intended for the Phase 3 OpenAI Realtime API / ElatoAI voice integration. It pairs with a MAX98357A I2S amplifier to replace the DFPlayer Mini entirely, enabling cloud-generated TTS greetings instead of pre-recorded MP3 files. See [Roadmap](roadmap.md#phase-3--ai-voice-future) for implementation details.

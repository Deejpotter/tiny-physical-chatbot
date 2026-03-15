# Wiring

## Bill of Materials — Prototype v1

| Component | Purpose | Notes |
|-----------|---------|-------|
| ESP32 DevKitC | Main controller | $19.94 AUD — [Maker Store](https://www.makerstore.com.au/product/esp32-development-board/) |
| DFPlayer Mini (×5 pack) | MP3 audio player | Serial UART control from ESP32 — [Amazon AU](https://www.amazon.com.au/dp/B0FJ5SS3B4) |
| microSD card (≤32GB) | Stores audio files | Format FAT32; files named `0001.mp3`, `0002.mp3` in `/01/` and `/02/` folders |
| Speaker — 4Ω 3W (×4 pack) | Audio output | JST-PH2.0mm 2-pin, 44×28×15mm — [Amazon AU](https://www.amazon.com.au/dp/B0FN7G4ZMC) |
| 0.91 inch I2C OLED (optional) | Local status display (future) | 128x32, I2C, 3.3V to 5V — [Maker Store](https://www.makerstore.com.au/product/mb-elc-disp-oled-0d91/) |
| INMP441 I2S microphone | Phase 3 — TTS voice input (future) | 24-bit I2S, 3.3V supply — not yet wired — [Amazon AU](https://www.amazon.com.au/dp/B09K65CMHX) |
| TP4056 charger module (optional) | Future battery charging path | 1-cell 3.7V Li-ion/LiPo charger, 4.5V to 5.5V input — [Maker Store](https://www.makerstore.com.au/product/mb-elc-pv-tp4056/) |
| 5.5V 0.5W solar panel (optional) | Future off-grid charging source | 5.5V, 0.5W, ~90mA typical — [Maker Store](https://www.makerstore.com.au/product/mb-elc-pv-5d5v-0d5w/) |
| Single 18650 holder with switch (optional) | Future battery pack holder | Inline latching switch, output follows battery voltage — [Maker Store](https://www.makerstore.com.au/product/mb-elc-bh-18650-single-sw/) |
| 5V power supply | System power | USB wall adapter or 5V DC regulated supply; avoid sharing with motorised loads |
| Jumper wires / breadboard | Connections | Prototype only — swap to terminal block or PCB for installation |

---

## Wiring Connections

```
 ESP32 Pin     → Connects To
 ──────────────────────────────────────────────────────
 GPIO17 (TX2)  → DFPlayer RX   (serial commands OUT)
 GPIO16 (RX2)  → DFPlayer TX   (serial status IN)
 GPIO21        → OLED SDA      (optional future display)
 GPIO22        → OLED SCL      (optional future display)
 5V (Vin)      → DFPlayer VCC (must be 5V — not 3.3V)
 3V3           → OLED VCC      (optional future display)
 GND           → All module GNDs (common ground)
 DFPlayer SPK_1 / SPK_2 → Speaker + / −  (JST-PH2.0mm connector)
```

> **1kΩ resistor tip:** A 1kΩ resistor on the DFPlayer RX line (between ESP32 GPIO17 and the DFPlayer RX pin) is recommended to protect the DFPlayer from any logic-level differences. Omitting it usually works but is not guaranteed long-term.

---

## Optional Future Wiring — Solar + 18650 Power Path

This section is for future upgrade planning only. Current prototype validation remains USB-powered.

### Functional Chain

```
Solar panel (5.5V) -> TP4056 IN+/IN-
18650 holder leads -> TP4056 B+/B-
TP4056 OUT+/OUT- -> regulator stage -> ESP32 supply rail
```

### Why A Regulator Stage Is Still Needed

- A single 18650 is about 4.2V full and drops as it discharges.
- ESP32 DevKitC expects a stable rail at either `5V` pin or `3V3` pin.
- Use one clean supply strategy only. Espressif documents that board power inputs are mutually exclusive (do not drive USB + 5V + 3V3 at the same time).

### Important Design Notes

- The listed panel is only ~90mA typical. TP4056 modules often ship configured for much higher charge current, so tune expectations and module configuration accordingly.
- For always-on loads (ESP32 + DFPlayer), include power-path/load-sharing behavior in the design. Basic TP4056 breakout boards are commonly used as chargers, but not all variants are ideal as full UPS-style power managers.
- Put battery safety first: verify polarity every time, use known-good cells, and avoid charging in heat-trapped enclosures.

---

## UART1 Initialisation Code

The full firmware is in `src/main.cpp`. This snippet shows the core DFPlayer setup:

```cpp
#include <HardwareSerial.h>
#include <DFRobotDFPlayerMini.h>

// HardwareSerial(1) selects UART1 — the second of three built-in serial ports.
// UART0 is already used by the USB debug connection and cannot be shared.
HardwareSerial dfSerial(1);
DFRobotDFPlayerMini dfPlayer;

void setup() {
  // 9600 baud is the only speed the DFPlayer supports — it is fixed in hardware.
  // RX=16, TX=17 are the pins for UART1 on the ESP32 DevKit.
  dfSerial.begin(9600, SERIAL_8N1, 16, 17);
  dfPlayer.begin(dfSerial);
  dfPlayer.volume(20);  // 0–30
}
```

---

## Pin Reference

| GPIO | Connected to | Configured as |
|------|-------------|---------------|
| GPIO16 | DFPlayer TX pin (status replies) | UART1 RX |
| GPIO17 | DFPlayer RX pin (commands in) | UART1 TX |

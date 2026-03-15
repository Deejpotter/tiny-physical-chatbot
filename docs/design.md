# Design Decisions

## Trigger Sensor Selection

The showroom entrance door receives significant direct sunlight at certain angles during the day. For any future trigger sensor, consider:

- **Passive Infrared (PIR)** — susceptible to false triggers from shifting sunlight and heat sources. Not recommended for sunlit doorway locations.
- **Ultrasonic (HC-SR04)** — completely immune to light; uses sound pulses. Reliable in all lighting conditions. The 15° operating cone is well-suited to a doorway. A valid option for future integration.

No trigger sensor is currently wired. The firmware plays audio on demand and exercises the AI pipeline via synthetic inference until a sensor is added.

---

## Entry vs. Exit Direction Detection

No single sensor can detect direction by itself. Direction detection requires two sensors mounted at different depths in the doorframe with firmware timing logic:

- **Outer fires first** → ENTRY intent
- **Inner fires first** → EXIT intent
- If only one sensor fires within the timeout window, the event is discarded

### Option — Single Sensor, No Direction Detection

Simplest wiring, no direction logic. Plays a random greeting on any trigger. Acceptable for Phase 1 prototype while install location and mounting are decided.

---

## Volume and Audio

Audio output should be clearly audible across the showroom entry but not startle customers or become fatiguing for staff. Volume is software-adjustable via `dfPlayer.volume(N)` (0–30 scale).

**Recommended audio module: DFPlayer Mini** — stores MP3/WAV files on a microSD card, built-in 3W amplifier for direct speaker connection, serially controlled by the ESP32 at 9600 baud over UART. Full specs in [Hardware](hardware.md#dfplayer-mini--audio-module).

**Audio quality tips** (source: [ArduinoYard — DFPlayer Mini with ESP32](https://arduinoyard.com/dfplayer-mini-with-esp32/)):
- Use a clean 5V power supply — shared power rails with motors or relays introduce electrical noise into the audio
- Keep speaker wires short (under 30cm) — long runs pick up interference
- Use a 4Ω or 8Ω speaker, 0.5–3W rating
- A small plastic enclosure acting as a speaker baffle significantly improves loudness and bass projection

---

## Controller Recommendation

### Comparison

| Feature | Arduino Nano (ATmega328) | ESP32 DevKitC |
|---------|--------------------------|---------------|
| Clock speed | 16 MHz single-core | 240 MHz dual-core Xtensa LX6 |
| Flash | 32 KB | 4 MB SPI Flash |
| RAM | 2 KB SRAM | 520 KB SRAM + 448 KB ROM |
| Wi-Fi | No | 802.11 b/g/n 2.4GHz, up to 150Mbps |
| Bluetooth | No | BT 4.2 BR/EDR + BLE |
| I2S audio | No | Yes — hardware I2S peripheral |
| UART ports | 1 (shared with USB) | 3 hardware UARTs (DFPlayer on UART1, UART0 free for debug) |
| GPIO | 22 | 34 usable |
| Logic voltage | 5V | 3.3V (converters recommended for 5V peripherals) |
| Price | ~$8 | [$19.94 AUD — Maker Store](https://www.makerstore.com.au/product/esp32-development-board/) |
| Future AI voice | Not practical | Yes — cloud TTS via Wi-Fi or local inference |
| PlatformIO support | Yes (board: `uno`) | Yes (board: `esp32dev`) |

### Why ESP32 Wins for This Project

- **Three hardware UARTs** mean the DFPlayer Mini gets its own UART1 (GPIO16/17) without conflicting with USB debug logging on UART0
- **I2S support** enables a direct upgrade path to a MAX98357A I2S amplifier for better audio quality than the DFPlayer's built-in amp
- **Wi-Fi is the enabler for Phase 3 cloud TTS** — no hardware change needed when upgrading to AI-generated voice
- **520KB RAM** is sufficient to buffer audio metadata, sensor state, and Wi-Fi stack simultaneously (confirmed by [ElatoAI project](https://github.com/akdeb/ElatoAI): *"No PSRAM required"*)

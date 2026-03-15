# 🤖 Tiny Physical Chatbot — AI + ESP32

![Phase](https://img.shields.io/badge/phase-1%20foundation-blue)
![Platform](https://img.shields.io/badge/platform-ESP32-orange)
![Framework](https://img.shields.io/badge/framework-Arduino%20%28PlatformIO%29-teal)
![Build](https://img.shields.io/badge/build-passing-brightgreen)

An ESP32-based AI inference platform designed for real-time conversational AI with voice and vision. This is a **working foundation** with practical examples (doorbell logic, audio playback, sensor integration) ready to adapt for voice assistants, smart home devices, or interactive chatbots.

**Current Phase**: Full build system, UART/SD card/GPIO patterns proven. Ready for Phase 2 (microphone + I²S audio codec) and Phase 3 (camera vision + lightweight ML inference).

---

## Why This Project

- **Minimal latency**: On-device inference (~<100ms target) vs. cloud round-trip overhead
- **Modular architecture**: Pure-logic libraries (testable without hardware) + hardware interface separation
- **Constrained hardware**: Demonstrates practical ML on 4MB PSRAM + 520KB SRAM — relevant for IoT deployments
- **Beginner-friendly**: Extensive documentation, working reference code (doorbell logic), and clear architectural patterns

---

## Current Capabilities (Phase 1 Reference)

The **doorbell logic** demonstrates the core pattern: sensor input → decision logic → audio output.

- � **Audio playback** — DFPlayer Mini with software volume control (0–30 range)
- 📁 **Intent-based audio** — Random selection from intent folders (greeting/goodbye examples)
- 🛡️ **Safety guards** — Debounce (prevent repeated triggers)
- ⚡ **Persistent diagnostics** — Serial logs show trigger path and timing for real-time visibility
- 📶 **WiFi ready** — ESP32 built-in WiFi for Phase 3 cloud API integration

---

## Hardware Foundation

| Component | Current | Expandable To |
|-----------|---------|---------------|
| **Microcontroller** | ESP32 DevKitC (4MB PSRAM) | Supports lightweight LLM + speech processing |
| **Audio** | DFPlayer Mini (pre-recorded MP3) | I²S codec for streaming TTS/real-time synthesis |
| **Trigger Input** | Not yet wired (AI bootstrap runs synthetic inference) | INMP441 I²S PDM microphone or ultrasonic sensor |
| **Vision** | Not connected | OV7670 camera over I²C/SPI (pins available) |
| **Storage** | microSD ≤32GB FAT32 | Stores models, audio, cached inference output |
| **Connectivity** | WiFi (built-in) | Cloud API access, OTA model updates |

→ Full hardware specs, wiring, and design decisions in [docs/](docs/).

---

## Getting Started

### Prerequisites

- [VS Code](https://code.visualstudio.com/) with the [PlatformIO extension](https://platformio.org/platformio-ide) installed
- ESP32 DevKitC connected via USB (auto-detected on **COM5** with CP210x driver)
- Components sourced and wired per [docs/wiring.md](docs/wiring.md)
- microSD card prepared per [docs/audio.md](docs/audio.md)

### Build & Flash

```bash
# Compile only (no hardware required — good first check)
pio run

# Compile and flash to the connected ESP32
pio run --target upload

# Open serial monitor to see debug output (115200 baud)
pio device monitor
```

> First run downloads `DFRobotDFPlayerMini` library automatically. Requires internet connection.

### Expected Serial Output

After a successful upload:

```
[Doorbell] Starting up...
[Doorbell] DFPlayer ready.
[Doorbell] Ready. Waiting for sensor triggers...
```

On a detected entry:

```
[Doorbell] ENTRY detected.
[Doorbell] Playing folder 1, track 4
```

---

## Project Structure

```
/
├── readme.md
├── docs/                        ← Docsify documentation (full detail lives here)
│   ├── index.html               ← Docsify entry point
│   ├── README.md                ← Docs home page
│   ├── hardware.md              ← Component specs
│   ├── design.md                ← Why each component was chosen
│   ├── wiring.md                ← BOM, pin connections
│   ├── firmware.md              ← Pseudocode, build commands
│   ├── audio.md                 ← SD card prep, volume tuning
│   ├── roadmap.md               ← Phase checklists, AI voice research
│   └── references.md            ← External links and datasheets
├── .github/
│   ├── copilot-instructions.md
│   ├── todos.md
│   └── instructions/
│       ├── firmware.instructions.md
│       └── audio.instructions.md
└── firmware/
    └── doorbell/
        ├── platformio.ini       ← Board config, library deps
        └── src/
            └── main.cpp         ← Full firmware with explanatory comments
```

---

## Documentation

Full documentation — hardware specs, wiring, design decisions, audio setup, and roadmap — is in [`docs/`](docs/), served with [Docsify](https://docsify.js.org).

**View locally:**

```bash
yarn docs
```

Then open <http://localhost:3000>.

| Page | Contents |
|------|----------|
| [Hardware](docs/hardware.md) | Spec tables for all components considered |
| [Design Decisions](docs/design.md) | Why E18 over PIR; direction detection options |
| [Wiring](docs/wiring.md) | Bill of materials, wiring table, pin reference |
| [Firmware](docs/firmware.md) | Logic overview, build commands, Serial Monitor output |
| [Audio Setup](docs/audio.md) | SD card prep, file naming, DFPlayer commands |
| [Roadmap](docs/roadmap.md) | Phase 1/2/3 checklists, open questions |

---

## Roadmap

- **Phase 1 (now)** — Breadboard prototype: sensors, DFPlayer Mini, pre-recorded MP3 clips
- **Phase 2** — Enclosure, PCB, web interface for volume/track control over Wi-Fi
- **Phase 3** — AI-generated voice via cloud TTS (Wit.ai or OpenAI) + I2S amplifier upgrade

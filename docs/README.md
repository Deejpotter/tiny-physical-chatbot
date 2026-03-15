# Tiny Physical Chatbot - Documentation

> **Status:** Phase 1 — AI inference foundation with working ESP32 patterns
> **Date Created:** 2026-03-05
> **Hardware:** ESP32 DevKitC with 4MB PSRAM, ready for voice/vision integration

---

## What is this?

A practical ESP32 platform for building AI-enabled chatbot and voice assistant applications. The current Phase 1 includes:
- **Working build system** (PlatformIO + Arduino)
- **Audio I/O patterns** (DFPlayer playback, upgradeable to I²S streaming TTS)
- **Sensor integration** (GPIO handling, clean hardware/logic separation)
- **Reusable libraries** (pure C++ decision logic for testability)

The **doorbell example** demonstrates the core pattern: sensor trigger → decision logic → action (audio playback). This same pattern scales to AI inference: voice input → STT → LLM reasoning → TTS output.

**Design philosophy**: 
- Core inference logic lives in `lib/` with zero Arduino dependencies (fast iteration via unit tests)
- Hardware interfacing (I²S setup, GPIO polling, frame capture) stays in `src/main.cpp`
- This separation enables rapid AI model integration and testing without hardware

---

## Next Phases (Roadmap)

| Phase | Goal | Key Components |
|-------|------|-----------------|
| **Phase 1** (Current) | Foundation + doorbell reference | Build system, UART/SD/GPIO patterns, test framework |
| **Phase 2** | Voice input | I²S PDM microphone (INMP441) + audio buffering, STT inference |
| **Phase 3** | Vision context | OV7670 camera over I²C/SPI, frame buffering, vision preprocessing |
| **Phase 4** | Full AI inference | On-device TTS/STT + lightweight LLM, PSRAM model management, cloud API fallback |

---

## Viewing These Docs Locally

These docs are built with [Docsify](https://docsify.js.org) — no build step needed. Docsify reads the `.md` files in this folder and renders them live in the browser.

**You must serve this folder with a local HTTP server** — opening `index.html` directly as a `file://` URL will show a blank page because browsers block the file fetching Docsify needs.

From the repo root:

```bash
yarn docs
# then open http://localhost:3000
```

Alternatively, install the [Live Server](https://marketplace.visualstudio.com/items?itemName=ritwickdey.LiveServer) VS Code extension → right-click `docs/index.html` → **Open with Live Server**.

---

## Quick Navigation

| Page | Purpose | Read When |
|------|---------|-----------|
| [Architecture](architecture.md) | AI inference design, memory layout, component separation | Planning AI features or understanding design choices |
| [Hardware](hardware.md) | Component specs, PSRAM, pinout alternatives | Selecting components for Phase 2–3 |
| [Wiring](wiring.md) | GPIO assignments, connections, bill of materials | Building/modifying hardware setup |
| [Firmware](firmware.md) | Code flow, safety guards, constants | Working on src/main.cpp |
| [Audio](audio.md) | DFPlayer protocol, SD card layout, I²S upgrade path | Adding audio features or voice I/O |
| [Design Decisions](design.md) | Why we chose each component, sensor trade-offs | Understanding project strategy |
| [Roadmap](roadmap.md) | Sprint checklists, Phase 2–4 tasks | Planning upcoming work |
| [References](references.md) | Datasheets, links, API documentation | Looking up technical details |

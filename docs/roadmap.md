# Roadmap

## Phase 1 — Prototype (Current)

- [x] Source components (DFPlayer Mini ×5, speaker ×4, INMP441, microSD card)
- [x] Write firmware (`src/main.cpp`) via PlatformIO
- [ ] Record or source 8 entry greeting audio files and 4 exit messages (MP3, 2–5s each)
- [ ] Format SD card FAT32, copy files in order into `/01/` and `/02/` folders
- [x] Build firmware: `pio run` ✓ (zero errors, RAM 6.6%, Flash 20.6%)
- [x] Upload firmware: `pio run --target upload` ✓ (COM5, Silicon Labs CP210x)
- [ ] Wire DFPlayer Mini and speaker, verify `[Doorbell] DFPlayer ready.` in Serial Monitor
- [ ] End-to-end test: trigger event → audio plays
- [ ] Mount temporarily in showroom doorway and evaluate volume and placement

## Phase 2 — Refinement

- [ ] Design a small enclosure or PCB for clean doorframe installation
- [ ] Tune `TIMEOUT_MS` constants based on real-world results; document final values
- [ ] Expand audio library
- [ ] Add a simple web interface (via ESP32 Wi-Fi AP or local network) to adjust volume and preview tracks without re-uploading firmware
- [ ] Optional: add a 0.91 inch I2C OLED status screen for local diagnostics (boot state, last trigger, DFPlayer errors)
- [ ] Optional: evaluate portable solar + 18650 power path (TP4056 + 5.5V/0.5W panel + single-cell holder) for off-grid installs
- [ ] Monitor and evaluate false trigger rate over a 1-week deployment

### Optional Future Implementation — 0.91 inch I2C OLED Status Screen

This is an optional quality-of-life feature for local diagnostics when a laptop is not connected.

Proposed wiring on ESP32 DevKitC:

- `GPIO21` -> OLED SDA
- `GPIO22` -> OLED SCL
- `3V3` -> OLED VCC
- `GND` -> OLED GND

Notes:

- Module spec (MakerBotics): 128x32, I2C, 3.3V to 5V compatible.
- Typical I2C address is `0x3C` (sometimes `0x3D`).
- Try SSD1306-style driver first; if no output, test SH1106-compatible driver.
- Keep this feature optional so core doorbell behavior does not depend on the display.

### Optional Future Implementation — Portable Solar + 18650 Power

Candidate modules already identified:

- TP4056 USB/Solar 1-cell charger module
- 5.5V 0.5W (~90mA typical) solar panel module
- Single 18650 holder with inline switch

Validation checklist for this future stream:

- Bench-test charge behavior under direct sun and cloudy conditions.
- Confirm charge current configuration is realistic for the selected panel current.
- Decide final regulator path for ESP32 rail (`5V` pin or `3V3` pin, but never multiple board inputs at once).
- Add a power-path/load-sharing strategy so doorbell operation does not force continuous battery charge/discharge cycling.
- Add brownout and low-battery telemetry before field deployment.

## Phase 3 — AI Voice (Future)

- [ ] Evaluate internet TTS APIs (ElevenLabs, OpenAI TTS, Wit.ai) via ESP32 Wi-Fi
- [ ] Alternatively evaluate on-device voice synthesis (Piper TTS or similar lightweight model)
- [ ] Dynamic message generation — vary greeting based on time of day, day of week, or randomised templates
- [ ] Optionally add a small display for a "welcome" visual cue

---

## Phase 3 AI Voice — Research Summary

### Option A — Wit.ai Cloud TTS (simplest, free tier available)

Wit.ai (by Meta) provides a free HTTPS TTS API. The ESP32 sends a text string via HTTPS, receives an MP3 audio stream, and plays it through an I2S amplifier (e.g. MAX98357A).

**Flow:**

```
ESP32 → HTTPS POST text → Wit.ai API → MP3 audio stream → I2S MAX98357A → Speaker
```

- Arduino library: `WitAITTS` (installable via PlatformIO library manager)
- Hardware: MAX98357A I2S amplifier breakout replaces the DFPlayer Mini
- GPIO wiring: `GPIO27 → BCLK`, `GPIO26 → LRC`, `GPIO25 → DIN` (source: [Hackster.io — AI-Powered ESP32 TTS](https://www.hackster.io/ElectroScopeArchive/ai-powered-esp32-text-to-speech-for-diy-voice-devices-42bf7b))
- Latency: depends on Wi-Fi and Wit.ai server; not real-time, acceptable for a doorbell
- Cost: free tier available

### Option B — OpenAI Realtime API via ElatoAI (most capable, higher complexity)

An open-source project (ElatoAI, featured in the OpenAI Cookbook) runs real-time speech-to-speech AI on ESP32 using the OpenAI Realtime API, Deno edge functions, and a Supabase backend.

**Key specs** (source: [OpenAI Cookbook — ElatoAI](https://developers.openai.com/cookbook/examples/voice_solutions/running_realtime_api_speech_on_esp32_arduino_edge_runtime_elatoai)):

- Target hardware: **ESP32-S3** (not WROOM-32) + INMP441 I2S mic + MAX98357A I2S amp
- **INMP441 microphone is already purchased** — on hand for this implementation
- Latency: **<2s round-trip globally**
- Audio codec: Opus at 12kbps
- No PSRAM required
- Cold start: 3–4s initial connection; max session: ~10 minutes continuous
- Tech stack: Next.js (Vercel) + Supabase + Deno Edge Functions + PlatformIO
- GitHub: [akdeb/ElatoAI](https://github.com/akdeb/ElatoAI)
- OpenAI API key required (usage-based cost)

> **Note for this project:** The doorbell use-case is simpler than a voice assistant — it doesn't need a microphone or speech recognition. For Phase 3, the simplest path is Wit.ai or OpenAI TTS (non-realtime) to generate MP3 files from text templates and play them locally.

### Option C — On-Device TTS (longer-term)

Piper TTS and similar neural TTS models are designed for embedded Linux (e.g. Raspberry Pi), not microcontrollers. True on-device TTS on an ESP32 is not currently practical for natural-sounding speech. If on-device is a hard requirement, a **Raspberry Pi Zero 2W running Piper TTS** is the more viable option.

---

## Open Questions

| # | Question | Priority |
|---|----------|----------|
| 1 | Should entry and exit use distinctly different voice/tone, or just different words? | Medium |
| 2 | Is the showroom's Wi-Fi network accessible to the ESP32 for Phase 3? | Low (future) |
| 3 | What mounting constraints exist on the door frame (material, width, depth available)? | High |
| 4 | Is the 4-second debounce sufficient, or do groups of customers need a longer cooldown? | Medium |
| 5 | Who will record the initial greeting audio files? | High |
| 6 | What power source is available at the door frame location? | High |

---
name: Audio Workflow Rules
description: SD card layout and audio playback conventions (current and future)
applyTo: "src/**/*.cpp,docs/audio.md,docs/firmware.md,docs/wiring.md"
---
# Audio Instructions

## Current Phase (DFPlayer Mini)

- **Treat FAT32 formatting and copy order as critical**: Incorrect file ordering can cause "silent" failures (DFPlayer returns success but plays wrong track).
- **File naming convention**: Use zero-padded 3-digit filenames in intent folders:
  ```
  /01_GREETING/
    ├─ 001.mp3
    ├─ 002.mp3
    └─ ...
  /02_GOODBYE/
    ├─ 001.mp3
    ├─ 002.mp3
    └─ ...
  ```
- **API consistency**: Keep distinction between playback command styles clear in comments:
  - `play(fileNumber)` = indexed file order (root folder)
  - `playFolder(folder, file)` = folder addressing (preferred for intent separation)
  - `playMp3Folder(file)` = `/mp3/XXXX.mp3` style (less flexible)
- **Error reporting**: Log DFPlayer return codes and `readError()` values. Map to datasheet error types for debugging: `6 = File Mismatch`, `7 = EOF`, etc.
- **Wiring reminders**: 1kΩ resistor on DFPlayer RX line (GPIO16) protects from 5V TX pull-up. Shared GND with ESP32 is critical.

## Future Phase (I²S Audio Streaming)

- **Codec vs. streaming**: I²S replaces SD card with real-time TTS generation or streaming from WiFi.
- **Sample rate and bit depth**: Document explicitly in I²S init comments:
  ```cpp
  // I2S Config: 16kHz, 16-bit, mono
  // Critical for inference: unexpected sample rate can cause audio artifacts
  ```
- **DMA buffer management**: Pre-allocate DMA buffers (typically 1–4 KB each) before calling `i2s_start()`. No malloc() in interrupt callbacks.
- **Microphone → TTS pipeline**: Sketch expected data flow in `docs/firmware.md`:
  ```
  [I²S Microphone] → [Audio Ring Buffer in SRAM]
        ↓
  [Inference: STT on buffered samples]
        ↓
  [TTS Generation / API call]
        ↓
  [I²S DAC output] → [Speaker/Headphone]
  ```

## Documentation Updates

- **If switching from DFPlayer to I²S**: Update both code comments and `docs/audio.md` with new playback mechanism, GPIO assignments, and any sample-rate assumptions.
- **Keep troubleshooting grounded**: Use actual serial output patterns (e.g., `[DFPlayer ready]`, `[DFPlayer error code 7]`, `[I2S DMA underrun]`) as evidence in docs.
- **Preserve practical wiring notes**: Resistor values, cable lengths, power supply cleanliness — these affect audio quality and are easy to forget.

## Memory & Performance Notes

- **DFPlayer**: Minimal SRAM footprint (library handles buffering internally). SD card access is slower than inference loops — plan for latency.
- **I²S streaming**: Requires ring buffer dimensioned for inference window (e.g., 1-second sliding window at 16kHz = 16,000 samples = 32 KB for 16-bit stereo). Plan in SRAM.
- **TTS generation**: Large inference models for speech synthesis can consume 1–2 MB in PSRAM. Document memory impact in code comments if implementing.

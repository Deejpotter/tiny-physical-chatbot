---
name: Component-Level Conventions
description: Guidance for sensor/audio module integration code
applyTo: "src/**/*.cpp,src/**/*.h,docs/hardware.md,docs/wiring.md"
---
# Components Instructions

## Current Phase (Phase 1 — Doorbell Reference)

+ **Keep component boundaries explicit**: Trigger handling and DFPlayer playback should be separate functions in main.cpp.
- **DFPlayer Mini**: UART1 at 9600 baud (GPIO16 RX, GPIO17 TX). Keep init sequence and error handling in separate functions.

## Future Components (Phase 2–3)

### I²S Microphone Input
- **Hardware**: I2S PDM microphone (e.g., INMP441) or I2S-capable analog mic module.
- **GPIO setup**: Document Word Select (WS), Bit Clock (SCK), and Serial Data (SD) pins in #define comments.
- **Ring buffer design**: Allocate fixed-size circular buffer in SRAM for continuous streaming. Avoid malloc() in the I²S interrupt callback.
- **Sample rate handling**: Explicitly document expected sample rate (e.g., 16kHz). Mismatch between hardware config and inference expectation is hard to debug.
- **Code example placement**: Put I²S init logic in a dedicated `init_i2s_microphone()` function to keep main() clean.

### I²S Audio Codec (Streaming TTS)
- **Purpose**: Replace DFPlayer for real-time TTS streaming output (no SD card latency).
- **Hardware**: I²S DAC/codec (e.g., ES8388, WM8978).
- **GPIO pins**: Will conflict with potential camera I²C pins; document in wiring comment which pins are taken.
- **Buffer management**: Pre-allocate DMA buffers for uninterrupted playback. Log buffer underruns to catch timing issues.
- **Fallback**: Keep DFPlayer code as fallback for testing without codec hardware.

### OV7670 Camera (Vision Context)
- **Interface**: Parallel data bus (8-bit, GPIO4/8/34/35/36/37/38/39) + SCCB control (I²C on GPIO27/14).
- **Frame buffer**: 320×240 pixels at 16-bit color ≈ 19 KB per frame. Allocate in PSRAM to avoid SRAM starvation.
- **Timing**: Document pixel clock rate (typically 8MHz) and frame rate (30fps). Higher rates require faster processing.
- **Library choice**: `esp32-camera` handles register control; understand whether custom frame capture is needed for inference.

## Cross-Component Constraints

- **GPIO contention**: Multiple I²C devices (camera SCCB + potential I²S DAC control) on same pins. Document I²C bus design in wiring comments.
- **Power delivery**: Audio amplifiers (even small ones) draw bursts of current. Ensure separate power rails from sensor circuits if both are on same USB supply.
- **Timing interlock**: If sensors trigger audio playback (PIR → DFPlayer) AND audio codec is streaming TTS, document the priority/lockout logic.
- **Timing interlock**: If trigger logic calls DFPlayer playback AND an audio codec is streaming TTS, document the priority/lockout logic.
- **PSRAM availability**: Log PSRAM free size during setup; help future developers understand layout constraints:
  ```cpp
  ESP_LOGI("MEM", "Init: Free PSRAM=%d, Free SRAM=%d", 
           esp_psram_get_free_size(), esp_get_free_heap_size());
  ```

## Documentation Requirements

- **Physical wiring diagram**: Update `docs/wiring.md` when adding or changing components.
- **Electrical specs**: Each component's power draw, voltage rating, and GPIO pull requirements in `docs/hardware.md`.
- **Init sequence**: Document hardware power-on sequence (some ICs need reset pulse before UART/I²C communication).
- **Error handling patterns**: E.g., "if I²S init fails, fall back to GPIO ADC" should be documented in source and `docs/firmware.md`.

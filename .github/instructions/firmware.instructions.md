---
name: Firmware Guidelines
description: Rules for ESP32 firmware files in src/, with focus on AI component integration
applyTo: "src/**/*.cpp,src/**/*.h"
---
# Firmware Instructions

## AI Component Integration

- **Core inference logic in `lib/`, hardware wiring in `src/main.cpp`**: Inference functions have zero Arduino dependencies, main.cpp handles I/O setup and data passing.
- **No dynamic allocation in hot loops**: Pre-allocate all buffers (audio ring buffers, frame buffers, model weights) before loop() to prevent fragmentation.
- **Log performance metrics**: Each inference call should log execution time. Use `micros()` for latency tracking: `ESP_LOGI("AI", "Inference: %ld μs", micros() - start)`.
- **Document memory footprint**: Comment each buffer with size and intended destination (SRAM vs. PSRAM):
  ```cpp
  // 2MB model weights stored in PSRAM
  uint8_t* model = (uint8_t*) ps_malloc(2000000);
  // 50KB working buffer in faster SRAM
  uint8_t* work = (uint8_t*) malloc(50000);
  ```
- **I²S and DMA configuration**: Document bit depth, sample rate, DMA buffer count in setup comments.

## Hardware Integration (Legacy Doorbell Support)

- **Keep UART role assignments**:
  - UART0 (`Serial`) for USB logs
  - UART1 (`dfSerial`) for DFPlayer on GPIO16/17
  - Future: dedicated UART for microphone input if serial-based (e.g., UART2)
- **Sensor polarity explicit in #define**: HC-SR501 is active-HIGH on GPIO27 (if using). Comment explains polarity and reasoning.
+ **Config via #define constants**: All GPIO pins, timing parameters, and I²S config should be easy to modify.

## Safety and Reliability

- **No memory allocation in interrupt handlers**: I²S DMA callbacks and GPIO interrupts must be lock-free and use pre-allocated buffers only.
- **Guard critical sections**: If inference runs in main loop and sensor triggers in interrupt, use volatile flags or mutexes to prevent race conditions.
- **Validate buffer boundaries**: Before copying sensor data into inference buffers, check sizes. Example:
  ```cpp
  if (audio_samples_collected < EXPECTED_SAMPLE_COUNT) {
    ESP_LOGE("AI", "Incomplete audio buffer: got %d, need %d", 
             audio_samples_collected, EXPECTED_SAMPLE_COUNT);
    return;  // Skip inference on incomplete data
  }
  ```
- **Preserve diagnostics**: Serial logs are part of normal operation. Log sensor state changes, buffer fill levels, inference output, and timing — especially during development.

## Documentation Sync

- **If I²S setup changes**: Update `docs/firmware.md` with new GPIO assignments and sample rate assumptions in the same commit.
- **If a new sensor is added**: Document in `docs/hardware.md` (specs) and `docs/wiring.md` (connections).
- **If memory layout changes**: Update `docs/architecture.md` with new SRAM/PSRAM allocations so future phases understand available resources.

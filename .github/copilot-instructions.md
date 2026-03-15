# Copilot Instructions - Tiny Physical Chatbot (AI + ESP32)

## 1) Project Overview

An ESP32-based AI inference platform designed to support conversational AI with real-time audio input/output, vision, and multimodal processing. This is a **foundation for voice/vision-enabled chatbot applications**, not a single-purpose device.

**Current foundation (Phase 1)**: Working ESP32 build system, UART communication patterns, SD card and audio playback infrastructure, GPIO sensor handling, and test framework ready for adaptation.

**Immediate next steps**: 
- Phase 2: Microphone input via I²S or GPIO ADC + real-time audio buffering
- Phase 3: Camera integration (OV7670 over I²C/SPI) for vision-based context
- Phase 4: AI model inference (on-device TTS/STT, lightweight LLM) using 4MB PSRAM

**Key architectural principle**: Modular, testable components. The existing `doorbell_logic` library demonstrates pure C++ logic (no Arduino deps) enabling unit tests without hardware. Future AI components should follow this pattern: core inference logic in `lib/` and hardware interfacing in `src/main.cpp`.

## 2) Tech Stack & Hardware Capabilities

| Component | Role | Current Config | Upgrade Path |
|-----------|------|-----------------|--------------|
| **Microcontroller** | Edge AI inference | ESP32 DevKitC (WROOM-32D, 4MB PSRAM) | Supports lightweight LLM, speech processing |
| **Audio I/O** | Input/output | DFPlayer Mini (MP3 playback only) | Upgrade to I²S audio codec for real-time TTS/streaming |
| **Microphone** | Voice input | Not yet connected | GPIO ADC or I²S PDM microphone (INMP441 on hand) |
| **Camera** | Vision context | Not yet connected | OV7670 over I²C/SPI (pins available) |
| **Storage** | Models + SD files | microSD ≤32GB FAT32 | Stores quantized models, audio clips, cached embeddings |
| **Connectivity** | Cloud sync | WiFi (ESP32 built-in) | Supports streaming TTS API, model updates, telemetry |

**Build system**: PlatformIO with multiple environments:
- `esp32dev` (hardware): Arduino framework, libraries for audio/camera drivers
- `native` (tests): Pure C++ unit tests, no Arduino/hardware dependencies
- Future: `esp32-with-tinyml` (TinyML models)

**Memory layout (critical for inference)**:
- **SRAM**: ~520 KB available after OS/stack
- **PSRAM**: 4 MB external RAM (accessible but slower) — ideal for model weights
- **Flash**: 4 MB (firmware + small model weights)

## 3) Architecture & Data Flows

### Edge AI Processing Pipeline
Future multi-modal inference will follow this clean separation:

```
[Sensor Inputs] 
├─ Audio (I²S or GPIO ADC)
├─ Vision (OV7670 camera)
└─ Motion (GPIO)
        ↓
[Preprocessing (src/main.cpp)]
├─ Audio buffering + normalization
├─ Image frame capture
└─ Sensor debouncing
        ↓
[Inference (lib/ai_engine/)]
├─ Pure C++ tensors/models (no Arduino deps)
├─ TTS/STT processing
└─ Multi-modal fusion
        ↓
[Response Generation (lib/)]
├─ Action selection
└─ Audio/visual feedback
        ↓
[Output Hardware (src/main.cpp)]
├─ I²S audio streaming
├─ UART responses
└─ GPIO control
```

**Design principle**: Core inference logic lives in `lib/` (testable without hardware). Hardware interfacing (I²S setup, GPIO polling, camera frame capture) stays in `src/main.cpp`.

### Memory Management for Models
- **SRAM-resident models**: Simple trigger detection, keyword spotting (~50–100 KB)
- **PSRAM-resident models**: Quantized embeddings, small LLMs (~500 KB–2 MB)
- **SD card**: Model weights, audio samples, cached inference results (accessed dynamically)

### Phase 1 Reference: Doorbell Logic
The existing `doorbell_logic` library is a working example of pure-logic separation:
- **`doorbell_logic.cpp`**: Catalog decisions, intent mapping, guard evaluation (zero Arduino deps)
- **`test/test_doorbell_logic/`**: Unit tests run on host without hardware
- **`src/main.cpp`**: Hardware wiring, UART polling, DFPlayer commands

Future AI components should replicate this pattern: decision logic in `lib/`, hardware wiring in `src/`.

## 4) Coding Guidelines

### For AI Inference Components
- **Separate core logic from hardware**: Place inference/processing in `lib/` with pure C++, no Arduino includes. Hardware interfacing stays in `src/main.cpp`.
- **Design for SRAM/PSRAM constraints**: Document memory footprint for models and buffers. Use fixed-size arrays or pre-allocated pools, not dynamic allocation in hot loops.
- **Make tensors/models testable**: Core inference logic should run in `native` environment tests without hardware. Mock sensor inputs with predefined data.
- **Buffer audio/vision data carefully**: Real-time I²S audio and camera frames are large. Design ring buffers or split processing to avoid memory thrashing.

### For Hardware Integration (src/main.cpp)
- **Keep I/O polling simple and documented**: Comments should explain timing assumptions (e.g., "I²S DMA configured for 16-bit 48kHz stereo").
- **No memory allocation in interrupt handlers**: DMA callbacks and I²S handlers must be lock-free and use pre-allocated buffers.
- **Config via constants**: Use `#define` for GPIO pins, I²S parameters, UART baud rates — enables quick hardware swaps.
- **Preserve diagnostics**: Serial logs showing inference latency, buffer fill levels, and model output are debugging features, not noise.

### For Documentation
- **Record design decisions in `docs/architecture.md`**: Explain why components are structured as they are (e.g., "inference in lib/ enables rapid testing").
- **Update when behavior changes**: If you modify I²S setup or add a new sensor, update relevant `docs/` and `.github/instructions/` files in the same commit.
- **Document memory usage**: For any new inference model or buffer, record SRAM/PSRAM requirements so future phases know resource availability.

## 5) Critical Developer Workflows

### Build & Deploy (Fastest Path)
```bash
# 1. Compile only (no hardware — good sanity check)
pio run

# 2. Run inference logic tests locally (fast iteration)
pio test --environment native

# 3. Upload to ESP32 with streaming output
pio run --target upload --target monitor --environment esp32dev
```

### Adding a New AI Component (Pattern)
```
1. Create pure C++ logic in lib/ai_xxx/include/ and lib/ai_xxx/src/
   - Zero Arduino.h includes, use only STL and custom types
   - Document SRAM/PSRAM usage in a comment block

2. Create native unit tests in test/test_ai_xxx/test_main.cpp
   - Use predefined input data (audio samples, image frame, sensor values)
   - Verify output tensor shape and value ranges
   - Run: pio test --environment native

3. Create hardware interface in src/main.cpp
   - Allocate buffers, configure I²S/SPI/GPIO
   - Call lib functions with captured data
   - Log timing and model output

4. Update docs/architecture.md with data flow and memory layout
5. Update .github/todos.md with implementation status
```

### Debugging Hardware Integration
1. **Check I/O patterns**: `pio device monitor` while triggering sensors
   - Look for I²S buffer overruns (`[BUFFER_OVERFLOW]`)
   - Check PSRAM access latency (`[PSRAM_READ_LATENCY_MS]`)
2. **Validate model inference**: Trace inference function calls in main.cpp with markers:
   ```cpp
   ESP_LOGI("AI", "Inference start: %ld μs", micros());
   ai_engine_run(&buffer);
   ESP_LOGI("AI", "Inference done: %ld μs, output=%.3f", micros(), result);
   ```
3. **Memory profiling**: Check available SRAM/PSRAM with:
   ```cpp
   ESP_LOGI("MEM", "Free SRAM: %d, Free PSRAM: %d", 
            esp_get_free_heap_size(), 
            esp_psram_get_free_size());
   ```

## 6) Project Structure & Key Files

```
├── src/
│   └── main.cpp                        # Hardware loop, sensor polling, I/O setup
├── lib/
│   ├── doorbell_logic/                 # Phase 1 reference (decision logic pattern)
│   │   ├── include/doorbell_logic.h
│   │   └── src/doorbell_logic.cpp
│   └── ai_engine/                      # (Future) Inference logic, pure C++ no Arduino deps
│       ├── include/ai_engine.h
│       └── src/ai_engine.cpp
├── test/
│   ├── test_doorbell_logic/            # Phase 1 reference tests
│   │   └── test_main.cpp
│   └── test_ai_engine/                 # (Future) Inference unit tests
│       └── test_main.cpp
├── docs/
│   ├── README.md                       # Navigation guide
│   ├── architecture.md                 # AI inference architecture, memory layout
│   ├── firmware.md                     # Firmware flow and hardware integration
│   ├── audio.md                        # Audio I/O (current DFPlayer, future I²S codec)
│   ├── hardware.md                     # Component specs and alternatives
│   └── wiring.md                       # Pin assignments and connections
├── sounds/                             # Audio files (current: doorbell samples)
├── platformio.ini                      # Build config, environments, library deps
├── .github/
│   ├── instructions/                   # Path-specific coding rules
│   ├── todos.md                        # Sprint checklist
│   ├── copilot-instructions.md         # This file
│   └── git.instructions.md             # Git workflow
└── .git/                               # Full commit history
```

**Key files to read before editing**:
1. `readme.md` → project overview
2. `docs/architecture.md` → (create/update) AI component patterns
3. `docs/hardware.md` → component specs and memory constraints
4. `src/main.cpp` → current hardware integration (reference for I²S, GPIO setup)
5. `lib/doorbell_logic/` → pure-logic pattern for new AI components

## 7) Integration Points & Cross-Component Communication

### DFPlayer Serial Protocol (Current Phase 1)
- **Library**: `DFRobotDFPlayerMini` (auto-downloaded by PlatformIO)
- **Init call** (in `setup()`): `dfPlayer.begin(dfSerial, true, false)` on UART1 at 9600 baud
- **Common commands** (from main.cpp):
  ```cpp
  dfPlayer.playFolder(folderID, trackNum);  // Folder-based playback (preferred)
  dfPlayer.volume(N);                        // 0–30 scale
  dfPlayer.readState();                      // Returns current playback state
  ```
- **Error handling**: DFPlayer returns error codes (0–15) on serial; inspect `dfPlayer.readError()` if audio fails
- **Gotcha**: DFPlayer needs ~100–200ms after power-on before accepting commands; `setup()` includes a delay

### I²S Audio Codec (Phase 2–3: Real-Time TTS/Voice)
- **Purpose**: Replace DFPlayer for streaming audio I/O (TTS output, microphone input)
- **Interface**: I²S (Inter-IC Sound) — parallel protocol for audio data over GPIO pins
- **Typical setup**:
  ```cpp
  #define I2S_WS    GPIO_NUM_5    // Word Select (frame sync)
  #define I2S_SCK   GPIO_NUM_17   // Serial Clock (bit clock)
  #define I2S_SD    GPIO_NUM_22   // Serial Data (audio stream)
  ```
- **Libraries**: `esp_i2s.h` (built into ESP32 IDF), or `Arduino I²S` library
- **Use case**: Stream microphone input for STT, stream TTS output without SD card latency

### OV7670 Camera Integration (Phase 3: Vision Context)
- **Interface**: SCCB (I²C variant) for register control + parallel data lines for frames
- **Pin layout**:
  ```cpp
  #define CAM_PCLK   GPIO_NUM_21   // Pixel Clock
  #define CAM_HREF   GPIO_NUM_26   // Horizontal sync
  #define CAM_VSYNC  GPIO_NUM_25   // Vertical sync
  #define CAM_D0-D7  GPIO_NUM_4,8,34,35,36,37,38,39  // 8-bit data
  #define CAM_SDA    GPIO_NUM_27   // I²C data (SCCB)
  #define CAM_SCL    GPIO_NUM_14   // I²C clock (SCCB)
  ```
- **Resolution**: 320×240 @ 30fps typical, requires RAM buffer (~19KB per frame)
- **Libraries**: `esp32-camera` or custom frame capture logic
- **Design**: Capture frames in main.cpp loop, pass to inference logic in lib/

### Microphone Input (Phase 2: Voice Capture)
- **Approach 1 — GPIO ADC** (simple, slow, ~8kHz max):
  ```cpp
  adc_value = analogRead(GPIO_ADC_PIN);  // Returns 0–4095
  ```
- **Approach 2 — I²S PDM** (recommended, 16kHz+):
  - Use I²S to read from I²S-capable microphone (e.g., INMP441)
  - Receive PDM or PCM stream directly into ring buffer
  - Process in chunks for inference (STT)

### PSRAM Management for Inference
- **Available**: 4 MB external PSRAM on WROOM-32D
- **Access pattern**: Slower than SRAM (~5 cycles vs. 1 cycle), but large capacity for model weights
- **Typical allocation**:
  ```cpp
  uint8_t* model_weights = (uint8_t*) ps_malloc(2000000);  // 2MB model in PSRAM
  uint8_t* inference_buffer = (uint8_t*) malloc(50000);    // 50KB inference buf in SRAM
  ```
- **Check availability**:
  ```cpp
  uint32_t free_psram = esp_psram_get_free_size();
  uint32_t free_sram = esp_get_free_heap_size();
  ```

## 8) Resources & References

**Before making technical changes**:
1. Read `docs/design.md` if changing sensors or audio approach
2. Read `docs/architecture.md` for AI component structure and memory layout
3. Consult `docs/hardware.md` for component specs and memory constraints
4. Check `.github/instructions/*.instructions.md` for domain-specific rules (see header comments of each)

**External references**:
- **DFPlayer Mini**: [DFRobot official library](https://github.com/DFRobot/DFRobotDFPlayerMini) + datasheet
- **ESP32 I²S**: [Espressif I²S docs](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/i2s.html), [Arduino I²S](https://github.com/espressif/arduino-esp32/tree/master/libraries/WiFi)
- **OV7670 Camera**: [Camera module datasheet](https://cdn.shopify.com/s/files/1/0176/3274/files/OV7670_final_1602420189.pdf) + ESP32 camera [examples](https://github.com/espressif/esp32-camera)
- **TinyML on ESP32**: [TensorFlow Lite Micro](https://github.com/tensorflow/tflite-micro) + [Arduino examples](https://github.com/tinyMLx/arduino_tensorflow_lite_esp32)
- **ESP32 pinout**: [Espressif official docs](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/)
- **PlatformIO**: [Official docs](https://docs.platformio.org/)
- **Arduino framework on ESP32**: [Arduino-ESP32 GitHub](https://github.com/espressif/arduino-esp32)

**Search strategy for unknown behavior**:
- I²S/audio codec issues → check ESP32 IDF docs and pinout (many I²S pin options)
- Camera frame drops → likely RAM shortage or I2C clock conflicts; check memory logs
- PSRAM access failures → use `ps_malloc()` and check `esp_psram_get_free_size()`
- PlatformIO build failures → run `pio run --verbose` to see compiler output
- Hardware conflicts (GPIO, power, serial) → consult `board-config.instructions.md`

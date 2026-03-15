# AI Inference Architecture

## Overview

This project follows a **modular, testable architecture** for on-device AI inference. The core principle is clean separation:
- **`lib/` (Pure Logic)**: Inference, decision-making, tensor operations — zero Arduino dependencies, fully testable
- **`src/main.cpp` (Hardware Interface)**: GPIO, I²S, sensors, UART — handles real-time I/O and passes data to lib/

This pattern enables rapid iteration: develop and test core intelligence locally (`pio test --environment native`) without hardware, then integrate with real sensors/audio.

Current conversation input/output path (text-first foundation):

```
[Serial chat: "chat <text>"]
           ├─> [lib/chatbot_logic (pure C++)] ─> [Text response to serial/web]
[Web chat: HTTP /chat]                          └> [Optional DFPlayer speaker route for greeting/goodbye intents]

Future extension:
[Microphone + STT text] ───────────────────────^ (same chatbot pipeline)
```

---

## Phase 1 Reference: Doorbell Logic

The current **`doorbell_logic` library** (in `lib/doorbell_logic/`) exemplifies this pattern:

```
src/main.cpp                       lib/doorbell_logic/
├─ Trigger input handling             ├─ decideCatalog() — pure logic
├─ DFPlayer UART commands            ├─ nextIntentForSingleSensorMode()
└─ Serial diagnostics               └─ chooseTrackFromInclusiveRandom()
                                  
test/test_doorbell_logic/
├─ Unit tests with predefined data
├─ No hardware required
└─ Run: pio test --environment native
```

**Why this matters**:
- Logic functions have **zero Arduino.h includes** → portable, testable across platforms
- main.cpp calls logic functions and translates results to hardware commands
- Test suite validates decision correctness before uploading to ESP32

**Replicating this pattern for AI**:

```cpp
// lib/ai_engine/include/ai_engine.h
struct AudioBuffer {
  float samples[16000];  // 1 second @ 16kHz
  int sample_count;
};

int ai_stt_inference(const AudioBuffer* audio, char* output_text);
int ai_tts_generate(const char* text, struct TtsBuffer* audio_out);

// test/test_ai_engine/test_main.cpp
void test_stt_with_known_audio() {
  AudioBuffer test_audio = { /* predefined samples */ };
  char output[256];
  TEST_ASSERT_EQUAL(AI_OK, ai_stt_inference(&test_audio, output));
  TEST_ASSERT_EQUAL_STRING("hello", output);
}
```

---

## Memory Layout (Critical for Inference)

The ESP32 DevKitC has strict memory constraints. Plan carefully:

```
Total RAM:   ~520 KB SRAM + 4 MB PSRAM

SRAM (~520 KB after OS/stack):
├─ Arduino framework overhead: ~100 KB
├─ Working buffers: audio ring buffer, inference temp vars
├─ Stack: function calls, local variables
└─ Heap: malloc() allocations up to ~150 KB safe

PSRAM (4 MB, slower ~5 cycles vs SRAM ~1 cycle):
├─ Model weights: quantized LLM, embeddings
├─ Large frame buffers: camera frames
├─ Cached embeddings: k-shot examples
└─ ps_malloc() allocations only
```

### Example Allocation Strategy

```cpp
// In setup():
uint8_t* model_weights = (uint8_t*) ps_malloc(2000000);  // 2MB — model in PSRAM
uint16_t* frame_buf = (uint16_t*) ps_malloc(320*240*2);  // ~150KB camera frame

float* audio_ring = (float*) malloc(32000);              // 1s @ 16kHz in SRAM
float* inference_work = (float*) malloc(50000);          // ~50KB working buffer

// Log available space for debugging:
ESP_LOGI("MEM", "Init: SRAM=%d, PSRAM=%d", 
         esp_get_free_heap_size(), esp_psram_get_free_size());
```

**Rules**:
- **Model weights → PSRAM**: Large, accessed sequentially, latency-tolerant
- **Audio buffers → SRAM**: Real-time I²S streaming, fast access required
- **No malloc() in interrupt handlers**: Audio DMA callbacks must use pre-allocated buffers

---

## Data Flow: Multi-Modal Inference Pipeline

### Voice Input → STT → LLM → TTS Output

```
Phase 2: Voice Capture
┌──────────────────────┐
│  I²S PDM Microphone  │  (INMP441 or similar)
└──────────┬───────────┘
           │ 16kHz PCM stream
           ↓
┌──────────────────────┐
│ Audio Ring Buffer    │  (1-2 seconds in SRAM)
│ (src/main.cpp)       │  Real-time I²S DMA feed
└──────────┬───────────┘
           │ Buffered audio chunk
           ↓
Phase 4: Speech-to-Text Inference
┌──────────────────────┐
│ STT Model (lib/ai/)  │  (quantized, run on-device)
│ Pure C++, no HW      │  Inference latency logged
└──────────┬───────────┘
           │ Recognized text
           ↓
Phase 4: Language Model Reasoning
┌──────────────────────┐
│ LLM Inference        │  (tiny LSTM or transformer)
│ PSRAM-resident model │  Input embeddings from STT
└──────────┬───────────┘
           │ Response text
           ↓
Phase 4: Text-to-Speech Generation
┌──────────────────────┐
│ TTS Model / API      │  (Tacotron2 or on-device)
│ Streams to I²S DAC   │  Real-time synthesis
└──────────┬───────────┘
           │ PCM audio
           ↓
┌──────────────────────┐
│ I²S Audio Codec      │  (ES8388, WM8978, or similar)
│ (src/main.cpp)       │  Drives speaker
└──────────────────────┘
```

### Vision Input → Preprocessing → Vision Model

```
Phase 3: Camera Capture
┌──────────────────────┐
│ OV7670 Camera        │  (I²C/SPI, 320x240)
└──────────┬───────────┘
           │ Parallel data bus
           ↓
┌──────────────────────┐
│ Frame Buffer         │  (PSRAM: ~150KB per frame)
│ DMA to memory        │  src/main.cpp setup
└──────────┬───────────┘
           │ RGB565 or grayscale pixels
           ↓
Phase 3: Vision Preprocessing
┌──────────────────────┐
│ Image Resize/Norm    │  (lib/vision_preprocessing/)
│ → normalized tensor  │  Quantization if needed
└──────────┬───────────┘
           │ Model input tensor
           ↓
Phase 4: Vision Model (Object Detection, Segmentation, etc.)
┌──────────────────────┐
│ Vision Model (lib/)  │  (MobileNet, YOLO-tiny, etc.)
│ Inference on tensor  │  PSRAM-resident weights
└──────────┬───────────┘
           │ Detections/classes
           ↓
Phase 4: Multimodal Fusion
┌──────────────────────┐
│ LLM + Context        │  Combine audio intent +
│ Fused reasoning      │  vision detections →
└──────────────────────┘  more nuanced response
```

---

## Component Boundaries & Communication Patterns

### I²S Audio (Microphone Input + Speaker Output)

**Hardware Interface** (src/main.cpp):
```cpp
// Configure I²S peripheral for 16kHz PDM mic + audio codec output
void init_i2s_io() {
  // GPIO config: WS, SCK, SD
  // DMA setup: 2-4 KB buffers
  // Enable interrupt on DMA buffer completion
}

void i2s_dma_callback() {  // Interrupt handler — must be lock-free
  // Copy new audio samples into ring buffer (pre-allocated)
  // Check ring buffer fullness (log underruns)
  // Do NOT call malloc(), ESP_LOGI(), or inference here
}
```

**Inference Logic** (lib/ai_*/):
```cpp
// Pure function — no I²S, no interrupt knowledge
int stft_and_enhance(const float input_samples[],  // Ring buffer data
                     int sample_count,              // Length
                     float* fft_output);            // Pre-allocated output
```

**Main Loop** (src/main.cpp):
```cpp
void loop() {
  // 1. Check if ring buffer has >= INFERENCE_SAMPLE_WINDOW samples
  // 2. Copy contiguous window from ring buffer (handle wrap-around)
  // 3. Call ai_engine_stt(audio_window, recognized_text)
  // 4. Log latency: ESP_LOGI("AI", "STT: %ld μs", latency_us)
  // 5. Act on result (call LLM, trigger TTS, etc.)
}
```

### Camera (OV7670)

**Hardware Interface** (src/main.cpp):
```cpp
void init_camera() {
  // SCCB (I²C) register setup, resolution, frame rate
  // Parallel data pin config (8-bit bus)
  // DMA buffer allocation in PSRAM
}

void capture_frame(uint16_t* framebuffer) {
  // Wait for VSYNC rising edge
  // Capture one frame via DMA into PSRAM buffer
  // Return frame pointer
}
```

**Preprocessing** (lib/vision_preprocessing/):
```cpp
int preprocess_frame(const uint16_t* rgb565_frame,  // Raw 320x240
                     float* normalized_tensor,       // Model input
                     int target_width, int target_height);
```

**Inference** (lib/vision_model/):
```cpp
int detect_objects(const float tensor_input[],
                   struct Detection* detections,     // Output array
                   int max_detections);
```

---

## Phase 1 Doorbell → Phase 4 Full Chat Timeline

| Phase | Firmware | Libraries | Hardware | Key Metric |
|-------|----------|-----------|----------|-----------|
| 1 (Now) | DFPlayer + AI bootstrap | doorbell_logic + ai_engine | ESP32 + SD card | Playback latency: <200ms |
| 2 | +I²S mic + TTS | +audio preprocessing | +INMP441 mic | Audio buffer: <100ms latency |
| 3 | +Camera I²C/SPI | +vision preprocessing | +OV7670 | Frame rate: ≥15fps |
| 4 | +AI inference loop | +STT/LLM/TTS models | WiFi API fallback | E2E latency: <500ms per response |

---

## Development Workflow

### Testing Inference Without Hardware

```bash
# 1. Write tests using predefined audio/image samples
echo "// test/test_stft/test_main.cpp" && cat test/test_stft/test_main.cpp

# 2. Run locally (no ESP32 needed)
pio test --environment native

# 3. Iterate on algorithm until tests pass
# 4. Only then integrate with hardware (I²S wiring, GPIO setup)
```

### Integrating a New Model

```
1. Model in lib/ai_models/include/model.h (struct + inference function)
2. Model weights in progmem or PSRAM
3. Unit tests in test/test_ai_models/ with sample input/output
4. Hardware setup in src/main.cpp (buffer allocation, DMA config)
5. Main loop integration with latency logging
6. Document SRAM/PSRAM footprint in this file
```

---

## Debugging & Performance Monitoring

### Serial Diagnostics

Log these markers for visibility:

```cpp
// Initialization
ESP_LOGI("MEM", "SRAM free: %d, PSRAM free: %d", esp_get_free_heap_size(), esp_psram_get_free_size());

// Per inference cycle
ESP_LOGI("AI", "STT input: %d samples", audio_sample_count);
uint32_t start = micros();
int status = ai_stt_inference(audio_buf, output);
ESP_LOGI("AI", "STT done: %ld μs, status=%d", micros() - start, status);

// Buffer health
ESP_LOGI("AUDIO", "Ring buffer: %d/%d full, underruns=%d", current_fill, max_fill, underrun_count);
```

### PSRAM Latency Profiling

If inference is slow, confirm PSRAM access isn't the bottleneck:

```cpp
uint32_t PSRAM_TEST[1000];  // Allocate in PSRAM
for (size_t i = 0; i < 1000; i++) {
  PSRAM_TEST[i] = i;        // Measure latency of this line
}
// Expected: ~100–200 cycles per access (vs. ~15 for SRAM)
```

---

## References

- [ESP32 PSRAM Documentation](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/)
- [TensorFlow Lite Micro on ESP32](https://github.com/tensorflow/tflite-micro/tree/main/tensorflow/lite/micro)
- [ESP32-S3 Memory Layout](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-guides/memory-types.html)
- [I²S Audio Guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/i2s.html)

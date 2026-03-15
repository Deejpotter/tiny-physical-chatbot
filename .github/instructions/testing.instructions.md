---
name: Testing Workflow
description: Build and runtime verification steps for firmware and AI component changes
applyTo: "src/**/*.cpp,src/**/*.h,.github/todos.md,test/**/*.cpp"
---
# Testing Instructions

## Unit Testing (Fast Iteration on Logic)

Use native environment for quick turnaround before hardware testing:

```bash
# Run all tests locally (no ESP32 needed)
pio test --environment native

# Validates:
# - Pure C++ decision logic (doorbell_logic.cpp functions)
# - Tensor/buffer operations (no I/O or hardware calls)
# - Edge cases: boundary values, empty inputs
```

**Test scope**: Limit unit tests to pure logic with zero Arduino dependencies. Avoid testing:
- Serial I/O (UART, USB)
- GPIO pin reads/writes
- DFPlayer commands (these belong in firmware, integration-tested on hardware)

**Example test file structure**:
```cpp
// test/test_ai_inference/test_main.cpp
#include "ai_engine.h"      // Pure C++ header, no Arduino.h
#include <unity.h>

void test_inference_with_sample_data() {
  float sample_input[] = { 0.1f, 0.2f, 0.3f };
  float output[10];
  
  int status = ai_engine_run(sample_input, sizeof(sample_input)/sizeof(float), output);
  
  TEST_ASSERT_EQUAL(AI_OK, status);
  TEST_ASSERT_TRUE(output[0] > 0.0f);
}
```

## Hardware Testing (Firmware Verification)

After unit tests pass, test on ESP32:

```bash
# 1. Compile only (sanity check)
pio run

# 2. Upload and stream output (capture diagnostic logs)
pio run --target upload --target monitor --environment esp32dev

# 3. Validate startup markers:
#    [INFO] System ready
#    [MEM] Free SRAM: XXXXX, Free PSRAM: XXXXX
#    [SENSOR] State: HIGH/LOW (gpio state)
#    [AI] Inference: NNN μsec (timing marker)
```

## Verification Checklist (After Any Firmware Change)

### For Doorbell Logic (Phase 1 Reference)
- [ ] Compile: `pio run` succeeds with no warnings
- [ ] Unit tests: `pio test --environment native` all pass
- [ ] Hardware: Device uploads without COM port errors
- [ ] Serial log startup: Check for expected init sequence (DFPlayer ready, sensor calibration)
- [ ] Trigger test: Activate sensor, listen for audio playback
- [ ] Debounce: Verify repeated triggers within lockout window produce no audio
- [ ] Warm-up: If WARMUP_MS > 0, verify early triggers are ignored

### For New AI Components
- [ ] Memory footprint documented in code comments (SRAM vs. PSRAM)
- [ ] Inference latency logged (target: <100ms for real-time response)
- [ ] Sample input tested with known output (validation data in test file)
- [ ] Edge cases covered (empty buffer, invalid data range, PSRAM exhaustion)
- [ ] Timing race conditions checked (e.g., sensor interrupt vs. inference loop)
- [ ] Fallback behavior defined (what happens if inference fails or times out?)

## Test Evidence Capture

When testing hardware, capture and save:
1. **Serial log output** (first 10 lines + one full trigger cycle minimum)
2. **Inference timing** (latency measurements, no outliers >2× expected)
3. **Memory state** (free SRAM/PSRAM after init and after first inference)

Store evidence in `.github/test-logs/` if debugging regressions.

## Continuous Check Pattern

Each sprint should include:
- `pio test --environment native` before every commit
- `pio run` before every pull request
- Hardware upload/monitor test before merging to main branch

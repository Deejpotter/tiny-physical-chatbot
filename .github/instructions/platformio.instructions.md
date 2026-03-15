---
name: PlatformIO Build System & Configuration
description: >-
  Rules for configuring platformio.ini, managing library dependencies, 
  building firmware, and troubleshooting build/upload failures. USE FOR: 
  adding/removing libraries, modifying build settings, deploying to ESP32, 
  understanding compiler/framework choices, debugging build errors. 
  DO NOT USE FOR: writing application code (see firmware.instructions.md); 
  general C/C++ syntax (see firmware.instructions.md).
applyTo:
  - platformio.ini
  - src/**/*.cpp
  - src/**/*.h
  - docs/firmware.md
---

# PlatformIO Instructions — Tiny Physical Chatbot (AI + ESP32)

## 1) Configuration Fundamentals

### Board & Framework (Never Change Without Review)
- **`board = esp32dev`**: Standard ESP32 DevKit profile (WROOM-32 / WROOM-32D variants).
  - Defines compiler flags, memory layout, bootloader behavior, and GPIO defaults for the specific chip.
  - Changing this requires **board-config review** — see [board-config.instructions.md](.github/instructions/board-config.instructions.md) before switching.
- **`framework = arduino`**: Arduino-style `setup()`/`loop()` model.
  - Do **NOT** switch to `espidf` (raw Espressif framework) unless explicitly adding non-Arduino-compatible code (e.g., FreeRTOS, custom HAL).
  - Arduino framework handles startup, serial initialization, and peripheral setup automatically.
- **`platform = espressif32`**: Espressif's ESP32 toolchain (compiler, linker, libraries).
  - Version pins are rare here; PlatformIO auto-downloads the latest compatible version.

### Monitor Speed (Safety Rule)
- **`monitor_speed = 115200`**: Serial baud rate — **must exactly match `Serial.begin(115200)` in `src/main.cpp`**.
  - Mismatch → all serial output appears as garbage characters.
  - **Never** change this without updating both platformio.ini **and** the matching `Serial.begin()` call in firmware.
  - 115200 is the default for ESP32 USB debugging; do not deviate unless hardware requires it.

### Upload/Monitor Ports (Auto-Detection Preferred)
- **`upload_port = COM5`** and **`monitor_port = COM5`**: Explicit port assignment for automated CI/scripted uploads.
  - By default, PlatformIO auto-detects the ESP32's USB serial port. Leave these **commented out** unless you have multiple devices or CI constraints.
  - To find your port: Run `pio device list` in terminal.
  - On Windows: typically `COM3`–`COM10`. On macOS/Linux: `/dev/ttyUSB0`, `/dev/ttyACM0`, etc.
  - **Only uncomment if auto-detection fails** (rare; usually indicates driver issue, not config issue).

---

## 2) Library Management Strategy

### Adding Libraries (`lib_deps`)

**Pattern**: Add one library per line; prefer official builds from Espressif/DFRobot registry.

**Current library**:
```ini
lib_deps = DFRobot/DFRobotDFPlayerMini
```

**How to add a new library**:
1. Search the library on [PlatformIO Registry](https://registry.platformio.org).
2. Copy the suggested format: `Owner/LibraryName` (local folder path also works for development).
3. Append to `lib_deps` on a new line:
   ```ini
   lib_deps = 
       DFRobot/DFRobotDFPlayerMini
       Adafruit/Adafruit_SSD1306
   ```
4. Run `pio run` to verify dependency resolution (downloads library, checks for conflicts).
5. **Commit platformio.ini** — dependencies are now locked for all team members/CI.

### Version Pinning (Only When Necessary)

**By default**: No version pins = auto latest compatible version (recommended for this project).

**When to pin**:
- If a library update breaks your code (e.g., API change).
- If a specific feature only exists in a particular version.
- To prevent unexpected breakage in long-running projects.

**Syntax**:
```ini
lib_deps = DFRobot/DFRobotDFPlayerMini @ 1.3.5
```

**How to find available versions**: Run `pio pkg search --library DFRobot/DFRobotDFPlayerMini` or check the registry.

### Removing Libraries

1. Delete the line from `lib_deps`.
2. Remove any `#include <Library.h>` lines from code.
3. Run `pio run` — build will fail if you missed a reference.

### Dependency Conflicts

**Scenario**: Library A depends on Library B v1.0, but you installed Library B v2.0.

**Solution**:
1. Run `pio update` to refresh PlatformIO's index.
2. Read the error message carefully — it lists conflicting versions.
3. Either:
   - Pin conflicting library to compatible version in `lib_deps`.
   - Switch to alternative library with no conflicts.
   - Contact library maintainer (rare for Espressif/DFRobot).

---

## 3) Environment-Specific Configurations

### Currently Supported Environment
- **`[env:esp32dev]`**: Single environment for this project (ESP32 DevKit + Arduino framework).

### When to Create New Environments

Create a new `[env:NAME]` section if you have:
- Multiple board types (e.g., ESP8266 for WiFi variant, STM32 for future iteration).
- Different build settings per variant (optimization flags, feature toggles, memory layout).
- CI jobs that build for multiple targets in parallel.

**Example** (do not add unless needed):
```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
lib_deps = DFRobot/DFRobotDFPlayerMini

[env:esp32s3]  ; Hypothetical future board
platform = espressif32
board = esp32s3dev
framework = arduino
lib_deps = DFRobot/DFRobotDFPlayerMini
```

**Build-specific environment**:
```
pio run --environment esp32dev
pio run --environment esp32s3  ; (if added)
```

---

## 4) Build Command Patterns

### Standard Workflow

| Command | Purpose | Use When |
|---------|---------|----------|
| `pio run` | Compile only (no upload) | First sanity check; verify no syntax errors |
| `pio run --target upload` | Compile + flash to ESP32 | Ready to deploy firmware to board |
| `pio device monitor` | Open serial monitor | Watch debug output from running ESP32 |
| `pio run --target upload --target monitor` | Upload + auto-open monitor | Quick deploy-and-test workflow |

### Full Command Chain (All-in-One)

```bash
pio run --target upload --target monitor --environment esp32dev
```

This:
1. Compiles all source files.
2. Flashes `.bin` to ESP32 via USB.
3. Automatically opens the serial monitor at 115200 baud.
4. Displays all `Serial.print()` output from firmware in real-time.

**Exit monitor**: Press `Ctrl+C` in terminal (does **not** stop ESP32 — it keeps running).

### Monitor-Only (Already Uploaded)

```bash
pio device monitor
```

Re-opens serial monitor without re-uploading (useful if firmware already on board and you just want to see output).

### Building for Specific Environment

```bash
pio run --environment esp32dev --target upload
```

(Currently redundant; required only when multiple `[env:*]` sections exist.)

---

## 5) Troubleshooting & Common Failures

### Build Errors

#### Symptom: `Compiling ... fatal error: DFRobotDFPlayerMini.h: No such file or directory`

**Cause**: Library not downloaded or path incorrect.

**Fix**:
1. Verify library name in `platformio.ini`: should be `DFRobot/DFRobotDFPlayerMini`.
2. Delete `.pio/` folder: `rm -r .pio/` (PowerShell: `Remove-Item .pio/ -Recurse`).
3. Run `pio run` again — PlatformIO will re-download all dependencies.

---

#### Symptom: `Linking ... undefined reference to 'Serial.write()' or similar`

**Cause**: Usually a mismatch between Arduino core version or platform version.

**Fix**:
1. Run `pio pkg update` to refresh package index.
2. Run `pio run` to rebuild with latest toolchain.
3. If persists, check [firmware.instructions.md](.github/instructions/firmware.instructions.md) to ensure `#include <Arduino.h>` is present.

---

### Upload Errors

#### Symptom: `Error: Please specify upload_port or set environment variable PLATFORMIO_UPLOAD_PORT`

**Cause**: PlatformIO cannot auto-detect ESP32 serial port.

**Fix**:
1. Verify ESP32 is plugged into USB and has drivers installed (Windows: check Device Manager for `USB Serial Device (COM*)` or similar).
2. Find your port: Run `pio device list` — look for entry with "esp32" or "CP2102" (common ESP32 USB controller).
3. Uncomment and set `upload_port = COM5` (replace `COM5` with your detected port).
4. Retry: `pio run --target upload`.

---

#### Symptom: `Error: Failed opening serial port COM5` or `Connection reset by peer`

**Cause**: Port in use or incorrect permissions.

**Fix**:
1. Close any other program using the port (serial monitor, Arduino IDE, etc.).
2. Verify baud rate match (115200 in platformio.ini and Serial.begin() in code).
3. Try a different USB cable (some USB3 cables have poor/no data lines).
4. Reboot PC (helps on Windows with COM port state corruption).
5. Try another COM port if available.

---

#### Symptom: `Error: ESP32 is in download mode` or repeated resets during upload

**Cause**: Driver issue, bad USB cable, or bootloader stuck.

**Fix**:
1. Try a different USB port (USB2 preferred; some USB3 hubs have interference).
2. Hold the **BOOT** button on ESP32 while starting upload, then release after upload begins (should not be necessary; indicates hardware issue).
3. Update USB driver (Windows: download from chip vendor, usually CP210x or CH340).
4. See [board-config.instructions.md](.github/instructions/board-config.instructions.md) for bootloader reset behavior.

---

### Serial Monitor Issues

#### Symptom: Serial monitor shows garbage characters instead of readable text

**Cause**: Baud rate mismatch between `Serial.begin(X)` in code and `monitor_speed = Y` in platformio.ini.

**Fix**:
1. Confirm both are set to **115200**:
   - `platformio.ini`: `monitor_speed = 115200`
   - `src/main.cpp`: `Serial.begin(115200);` (in `setup()`)
2. If either differs, update it and restart monitor.

---

#### Symptom: Serial monitor opens but shows no output (blank screen)

**Cause**: Either code has no Serial.print() calls, or firmware never reached `setup()`.

**Fix**:
1. Check `src/main.cpp` — ensure at least one `Serial.println("Hello");` in `setup()` or early `loop()`.
2. Verify firmware uploaded successfully (watch upload output for "Verifying..." messages; should say "OK").
3. Press **RESET** button on ESP32 — should trigger `setup()` and print output.
4. If still blank, add a Serial.print() to the first line of `setup()` and re-upload.

---

## 6) Key Points for Agents

### Do's ✓
- ✓ Suggest `pio run` for compile-only checks.
- ✓ Recommend `pio run --target upload --target monitor` for quick test-and-verify.
- ✓ Suggest checking `platformio.ini` when build output mentions board/framework mismatch.
- ✓ Reference library registry (PlatformIO Registry) for version/installation guidance.
- ✓ Recommend `pio device list` when upload port is unclear.

### Don'ts ✗
- ✗ Don't suggest `npm install` or `yarn add` for PlatformIO dependencies (this is C/C++/Arduino, not JavaScript).
- ✗ Don't recommend editing the `.pio/` directory directly (let PlatformIO manage it).
- ✗ Don't hardcode COM ports in documentation (always say "run `pio device list`").
- ✗ Don't suggest changing baud rates without explicit requirement and code changes.
- ✗ Don't recommend modifying compiler flags in platformio.ini unless you understand espressif32 toolchain.

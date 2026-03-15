# Project TODOs — Custom Showroom Doorbell

Last updated: 2026-03-15

## Sprint OPI-01 — Orange Pi Zero 3 Ollama Server Setup (current sprint)

> **Objective:** Get the Orange Pi Zero 3 running Ollama with a small LLM, reachable at a static IP, so the ESP32 can relay chat messages to it and receive real AI responses.

### Step OPI-1 — Discover Pi's current IP address

**Logic:** The Pi has a static WiFi IP configured (`10.0.0.3`) but it's not currently reachable. It may still be on DHCP, or the netplan change hasn't been applied yet. We scan the network and try mDNS before attempting anything else.

Sub-steps:

- OPI-1.1: Try mDNS hostname lookup (`orangepi.local`, `orangepizero3.local`).
- OPI-1.2: Ping sweep `10.0.0.1–254` via WiFi to find any live hosts we haven't seen.
- OPI-1.3: Check ARP table for Pi MAC `02:00:06:20:ec:7e` after sweep.
- OPI-1.4: SSH into the discovered IP using `deejpotter` / `Daniel1990!`.

| Status | Task |
|--------|------|
| Not started | OPI-1.1 — mDNS hostname lookup |
| Not started | OPI-1.2 — 10.0.0.x ping sweep |
| Not started | OPI-1.3 — ARP MAC check |
| Not started | OPI-1.4 — SSH login confirmed |

### Step OPI-2 — Configure SSH client on laptop (prevent timeouts)

**Logic:** Before making any changes on the Pi, configure the SSH client on the laptop so sessions don't drop during long-running commands (e.g., `ollama pull`). Two settings needed: `IPQoS 0x00` to fix QoS issues on some networks, and `ServerAliveInterval 60` for keepalives.

Sub-steps:

- OPI-2.1: Check if `~/.ssh/config` exists at `$HOME\.ssh\config`.
- OPI-2.2: Add `Host *` block with `IPQoS 0x00` and `ServerAliveInterval 60` / `ServerAliveCountMax 3`.

| Status | Task |
|--------|------|
| Not started | OPI-2.1 — Check existing SSH config |
| Not started | OPI-2.2 — Add keepalive and QoS settings |

### Step OPI-3 — Verify Pi specs and current state

**Logic:** Confirm the board is the expected Orange Pi Zero 3 with enough RAM for the target model, check OS and disk space, and read existing netplan files before editing them.

Sub-steps:

- OPI-3.1: Run `hostname; uname -a; free -h; df -h /` to confirm hardware and resources.
- OPI-3.2: Run `ls /etc/netplan/ && cat /etc/netplan/*.yaml` to read current network config.
- OPI-3.3: Run `ip addr && ip route` to check current active network state.

| Status | Task |
|--------|------|
| Not started | OPI-3.1 — Hardware/OS check |
| Not started | OPI-3.2 — Netplan files read |
| Not started | OPI-3.3 — Active network state checked |

### Step OPI-4 — Disable sleep and suspend on Pi

**Logic:** An Ollama server that can't be interrupted by power management. Masking all sleep targets via systemd is persistent across reboots and the safest method on Armbian.

Sub-steps:

- OPI-4.1: Run `sudo systemctl mask sleep.target suspend.target hibernate.target hybrid-sleep.target`.
- OPI-4.2: Verify with `systemctl is-enabled sleep.target` (expect `masked`).

| Status | Task |
|--------|------|
| Not started | OPI-4.1 — Sleep targets masked |
| Not started | OPI-4.2 — Verified masked |

### Step OPI-5 — Configure SSH server keepalives on Pi

**Logic:** The server side must also send keepalives to detect and clean up dead connections, preventing the Pi from holding zombie sessions.

Sub-steps:

- OPI-5.1: Edit `/etc/ssh/sshd_config` — add `ClientAliveInterval 60` and `ClientAliveCountMax 3`.
- OPI-5.2: Run `sudo systemctl restart ssh` to apply.
- OPI-5.3: Verify SSH reconnects successfully after restart.

| Status | Task |
|--------|------|
| Not started | OPI-5.1 — sshd_config updated |
| Not started | OPI-5.2 — SSH service restarted |
| Not started | OPI-5.3 — Reconnect verified |

### Step OPI-6 — Apply static IP via netplan

**Logic:** A stable IP (`10.0.0.3`) is required so the ESP32 firmware can have a hardcoded `LLM_ENDPOINT_URL`. Without it, the IP may change on each DHCP lease renewal.

Sub-steps:

- OPI-6.1: Backup existing netplan files: `sudo cp /etc/netplan/armbian.yaml /etc/netplan/armbian.yaml.bak`.
- OPI-6.2: Identify the WiFi interface name from `ip addr` output (likely `wlan0`).
- OPI-6.3: Edit the WiFi section in `armbian.yaml` — set static IP `10.0.0.3/24`, gateway `10.0.0.138`, DNS `9.9.9.9`, SSID `NetComm 1228`, password `cocomelon`.
- OPI-6.4: Run `sudo netplan apply`.
- OPI-6.5: Verify with `ip addr` that the WiFi interface shows `10.0.0.3`.
- OPI-6.6: SSH reconnect via `10.0.0.3` to confirm.

| Status | Task |
|--------|------|
| Not started | OPI-6.1 — Netplan files backed up |
| Not started | OPI-6.2 — WiFi interface name identified |
| Not started | OPI-6.3 — Static IP config written |
| Not started | OPI-6.4 — netplan apply run |
| Not started | OPI-6.5 — IP verified with ip addr |
| Not started | OPI-6.6 — SSH reconnect via 10.0.0.3 confirmed |

### Step OPI-7 — Install Ollama

**Logic:** Ollama is the LLM inference runtime. It provides an OpenAI-compatible API that the ESP32 firmware's `fetchLlmResponse()` already targets. The install script handles ARM64 automatically.

Sub-steps:

- OPI-7.1: Run `curl -fsSL https://ollama.com/install.sh | sh`.
- OPI-7.2: Verify Ollama binary: `ollama --version`.
- OPI-7.3: Configure `OLLAMA_HOST=0.0.0.0` so it listens on all interfaces (not just localhost) — edit the systemd service override.
- OPI-7.4: Enable and start the service: `sudo systemctl enable ollama && sudo systemctl start ollama`.
- OPI-7.5: Verify listening with `ss -tlnp | grep 11434` (expect `0.0.0.0:11434`).

| Status | Task |
|--------|------|
| Not started | OPI-7.1 — Ollama installed |
| Not started | OPI-7.2 — Version confirmed |
| Not started | OPI-7.3 — OLLAMA_HOST=0.0.0.0 set |
| Not started | OPI-7.4 — Service enabled and started |
| Not started | OPI-7.5 — Port binding verified |

### Step OPI-8 — Pull LLM model

**Logic:** `llama3.2:1b` (q4_K_M quantized, ~600MB) gives the best chat quality achievable on a Cortex-A53 at roughly 1–2 tok/s. It fits in 1GB RAM and produces coherent, conversational replies.

Sub-steps:

- OPI-8.1: Run `ollama pull llama3.2:1b` (downloads ~600MB — may take several minutes).
- OPI-8.2: Verify with `ollama list`.
- OPI-8.3: Run a quick smoke test: `ollama run llama3.2:1b "Say hello in one sentence"` and confirm a response.

| Status | Task |
|--------|------|
| Not started | OPI-8.1 — Model pulled |
| Not started | OPI-8.2 — Listed in ollama list |
| Not started | OPI-8.3 — Smoke test response received |

### Step OPI-9 — Update ESP32 firmware to use Ollama relay

**Logic:** The firmware already has `fetchLlmResponse()` and all required LLM relay infrastructure. Only the define values in `src/main.cpp` need updating — WiFi credentials and the Ollama endpoint.

Sub-steps:

- OPI-9.1: Update `src/main.cpp` defines: `WIFI_STA_SSID`, `WIFI_STA_PASSWORD`, `LLM_RELAY_ENABLED 1`, `LLM_ENDPOINT_URL "http://10.0.0.3:11434/v1/chat/completions"`, `LLM_MODEL "llama3.2:1b"`.
- OPI-9.2: Compile: `pio run --environment esp32dev` — confirm no errors.
- OPI-9.3: Flash: `pio run --target upload --environment esp32dev`.

| Status | Task |
|--------|------|
| Not started | OPI-9.1 — Firmware defines updated |
| Not started | OPI-9.2 — Firmware compiled |
| Not started | OPI-9.3 — Firmware flashed |

### Step OPI-10 — End-to-end validation

**Logic:** Confirm the full chain: serial input → ESP32 → WiFi → Pi Ollama → LLM response → serial output. This proves the physical chatbot is working end-to-end.

Sub-steps:

- OPI-10.1: Start serial monitor.
- OPI-10.2: Send `chat hello` via serial.
- OPI-10.3: Observe `[Chatbot] Sending to LLM relay...` log line.
- OPI-10.4: Wait for response (expect 15–30 seconds for 1B model on A53).
- OPI-10.5: Confirm LLM-generated response appears (not keyword fallback).
- OPI-10.6: Record validation evidence in this file.

| Status | Task |
|--------|------|
| Not started | OPI-10.1 — Serial monitor started |
| Not started | OPI-10.2 — chat command sent |
| Not started | OPI-10.3 — LLM relay log confirmed |
| Not started | OPI-10.4 — Response received |
| Not started | OPI-10.5 — LLM response verified (not fallback) |
| Not started | OPI-10.6 — Evidence recorded |

---

## Sprint AI-04 — Multi-Interface Chatbot Foundation (COMPLETED)

> **Objective:** Enable real conversational flow through serial text and web text now, keep one shared AI response pipeline, and scaffold output routing toward speaker voice playback.

### Step AI4-1 — Define interface strategy and constraints

**Logic:** A single message pipeline avoids fragmented behavior between serial and web. We define one request/response contract first, then attach transports.

Sub-steps:

- AI4-1.1 Define initial interfaces: serial text, web text; reserve microphone STT as future input into same pipeline.
- AI4-1.2 Define response modes: text output now, intent-based speaker routing for selected responses.
- AI4-1.3 Define deterministic fallback behavior so interactions remain testable before full on-device LLM/TTS.

| Status | Task |
|--------|------|
| Completed | AI4-1.1 — Interface set defined |
| Completed | AI4-1.2 — Response routing defined |
| Completed | AI4-1.3 — Deterministic fallback policy defined |

### Step AI4-2 — Implement reusable chatbot logic in `lib/`

**Logic:** Shared chatbot behavior must be pure C++ so host-side tests can validate conversation logic without firmware/hardware dependencies.

Sub-steps:

- AI4-2.1 Create `lib/chatbot_logic/include/chatbot_logic.h` with request/intent/response structures.
- AI4-2.2 Implement `lib/chatbot_logic/src/chatbot_logic.cpp` keyword-based response generation.
- AI4-2.3 Add response intent labels for diagnostics and routing.

| Status | Task |
|--------|------|
| Completed | AI4-2.1 — Header/types created |
| Completed | AI4-2.2 — Core response generator implemented |
| Completed | AI4-2.3 — Intent labels added |

### Step AI4-3 — Add native regression tests for chatbot behavior

**Logic:** New conversation logic should have host tests for invalid input, intent mapping, and deterministic output rules.

Sub-steps:

- AI4-3.1 Add `test/test_chatbot_logic/test_main.cpp`.
- AI4-3.2 Cover greeting/goodbye/status/empty/invalid argument cases.
- AI4-3.3 Keep tests Arduino-free for `native` environment execution.

| Status | Task |
|--------|------|
| Completed | AI4-3.1 — Chatbot test suite added |
| Completed | AI4-3.2 — Core cases covered |
| Completed | AI4-3.3 — Native-compatible tests confirmed |

### Step AI4-4 — Integrate serial chat input in firmware

**Logic:** Serial should support direct conversation text while preserving existing operational commands for diagnostics and playback.

Sub-steps:

- AI4-4.1 Add unified dispatcher that accepts input text + source channel.
- AI4-4.2 Add `chat <text>` serial command path into the dispatcher.
- AI4-4.3 Route greeting/goodbye intents to speaker playback path when available.

| Status | Task |
|--------|------|
| Completed | AI4-4.1 — Unified dispatcher added |
| Completed | AI4-4.2 — `chat <text>` serial input enabled |
| Completed | AI4-4.3 — Intent-to-speaker routing connected |

### Step AI4-5 — Integrate web text interface in firmware

**Logic:** Provide a practical web text interface now using built-in ESP32 HTTP server, while leaving WebSocket streaming as a future upgrade option.

Sub-steps:

- AI4-5.1 Start ESP32 softAP and print access URL.
- AI4-5.2 Serve a minimal web UI at `/`.
- AI4-5.3 Add `/chat` endpoint that forwards text to shared dispatcher and returns response text.

| Status | Task |
|--------|------|
| Completed | AI4-5.1 — softAP startup implemented |
| Completed | AI4-5.2 — Web UI route implemented |
| Completed | AI4-5.3 — Chat endpoint integrated |

### Step AI4-6 — Update docs for new chatbot flow

**Logic:** Docs must describe how to converse via serial/web now and how this maps to future microphone/STT and TTS.

Sub-steps:

- AI4-6.1 Update `docs/firmware.md` runtime flow and serial/web markers.
- AI4-6.2 Update `docs/audio.md` with chat-to-speaker routing notes.
- AI4-6.3 Update `docs/architecture.md` with unified input pipeline diagram.

| Status | Task |
|--------|------|
| Completed | AI4-6.1 — Firmware docs updated |
| Completed | AI4-6.2 — Audio docs updated |
| Completed | AI4-6.3 — Architecture docs updated |

### Step AI4-7 — Validate build and tests

**Logic:** Close sprint only after native tests and firmware compile both pass with the new chatbot interfaces.

Sub-steps:

- AI4-7.1 Run `pio test --environment native`.
- AI4-7.2 Run `pio run --environment esp32dev`.
- AI4-7.3 Record evidence in this file.

| Status | Task |
|--------|------|
| Completed | AI4-7.1 — Native tests pass (40/40) |
| Completed | AI4-7.2 — esp32dev compile passes |
| Completed | AI4-7.3 — Evidence recorded |

Validation evidence:

- `pio test --environment native` -> 40 test cases, 40 succeeded.
- `pio run --environment esp32dev` -> `[SUCCESS]`; RAM 13.7%, Flash 59.6%.


## Sprint AI-03 — Manual Trigger Console Without IR Sensors (COMPLETED)

> **Objective:** Replace removed IR-trigger path with a deterministic serial-console trigger workflow that can drive playback and diagnostics from USB monitor only.

### Step AI3-1 — Define command contract and runtime guards

**Logic:** A stable command contract prevents ad-hoc debug strings from becoming accidental API. We define commands up front and add guardrails so playback cannot be spammed.

Sub-steps:

- AI3-1.1 Define supported commands: `help`, `status`, `play`, `greet`, `goodbye`, `refresh`.
- AI3-1.2 Define a small manual trigger cooldown constant to prevent rapid repeat playback requests.
- AI3-1.3 Define expected serial acknowledgements for accepted/ignored/unknown commands.

| Status | Task |
|--------|------|
| Completed | AI3-1.1 — Command set defined |
| Completed | AI3-1.2 — Cooldown rule defined |
| Completed | AI3-1.3 — Serial response contract defined |

### Step AI3-2 — Add testable command parsing in pure C++ logic layer

**Logic:** Parsing should live in `lib/` (not hardware loop) so behavior is unit-testable and regression-safe without ESP32 hardware.

Sub-steps:

- AI3-2.1 Add a command enum to `doorbell_logic.h`.
- AI3-2.2 Implement parser helper in `doorbell_logic.cpp` (case-insensitive, trims whitespace).
- AI3-2.3 Add native tests for valid aliases and invalid/empty input.

| Status | Task |
|--------|------|
| Completed | AI3-2.1 — Command enum added |
| Completed | AI3-2.2 — Parser implemented |
| Completed | AI3-2.3 — Parser tests added |

### Step AI3-3 — Integrate serial command handling into firmware loop

**Logic:** Keep loop non-blocking by buffering incoming serial chars and processing full lines only on newline; route to existing playback/catalog helpers.

Sub-steps:

- AI3-3.1 Add non-blocking line reader for USB serial commands.
- AI3-3.2 Implement command dispatcher (`help/status/play/greet/goodbye/refresh`).
- AI3-3.3 Reuse existing playback logic with explicit intent override for `greet`/`goodbye`.
- AI3-3.4 Apply manual cooldown guard before playback commands.

| Status | Task |
|--------|------|
| Completed | AI3-3.1 — Serial line reader added |
| Completed | AI3-3.2 — Command dispatcher added |
| Completed | AI3-3.3 — Explicit intent playback path added |
| Completed | AI3-3.4 — Cooldown guard enforced |

### Step AI3-4 — Update operational docs for manual trigger workflow

**Logic:** With IR removed, docs must point users to the serial-trigger flow for validation and demos.

Sub-steps:

- AI3-4.1 Update `docs/firmware.md` runtime flow and serial markers with command examples.
- AI3-4.2 Update `docs/audio.md` to describe serial-trigger playback checks.
- AI3-4.3 Update this todo section statuses and evidence notes.

| Status | Task |
|--------|------|
| Completed | AI3-4.1 — Firmware doc updated |
| Completed | AI3-4.2 — Audio doc updated |
| Completed | AI3-4.3 — Todo status/evidence updated |

### Step AI3-5 — Validate and close sprint

**Logic:** Close only after both host tests and firmware compile succeed with new command flow.

Sub-steps:

- AI3-5.1 Run `pio test --environment native`.
- AI3-5.2 Run `pio run --environment esp32dev`.
- AI3-5.3 Confirm no new warnings/errors related to command handling.

| Status | Task |
|--------|------|
| Completed | AI3-5.1 — Native tests pass (34/34) |
| Completed | AI3-5.2 — esp32dev compile passes |
| Completed | AI3-5.3 — Validation review complete |

Validation evidence:

- `pio test --environment native` -> 34 test cases, 34 succeeded.
- `pio run --environment esp32dev` -> `[SUCCESS]` with no compile errors.


## Sprint AI-02 — AI-First Bring-Up Without Speaker/Mic/Camera (COMPLETED)

> **Objective:** Get AI behavior running now, independent of audio/camera hardware integration, using a research-backed framework strategy and a deterministic bootstrap inference path.

### Step AI2-1 — Multi-angle framework research (official-source first)

**Logic:** Before implementing, confirm what is ESP32-native and production-appropriate. Search from framework, runtime, performance, integration, and portability angles.

Sub-steps:

- AI2-1.1 Search dedicated ESP32 speech stack docs (ESP-SR: AFE, WakeNet, VADNet, MultiNet).
- AI2-1.2 Search on-device ML runtime docs (esp-tflite-micro + TFLM upstream flow).
- AI2-1.3 Search optimized kernel layer docs (ESP-NN performance and supported chips).
- AI2-1.4 Search deployment-first alternative docs (Edge Impulse C++ export for ESP32).
- AI2-1.5 Search future camera/audio support docs to avoid near-term lock-in (esp32-camera, ESP-IDF I2S).
- AI2-1.6 Attempt Context7 documentation lookup and document limitation if non-actionable.

| Status | Task |
|--------|------|
| Completed | AI2-1.1 — ESP-SR docs reviewed (AFE/WakeNet/VADNet/MultiNet) |
| Completed | AI2-1.2 — esp-tflite-micro and usage flow reviewed |
| Completed | AI2-1.3 — ESP-NN integration/performance data reviewed |
| Completed | AI2-1.4 — Edge Impulse C++ deployment flow reviewed |
| Completed | AI2-1.5 — esp32-camera and ESP-IDF I2S constraints reviewed |
| Completed | AI2-1.6 — Context7 tool returned helper text only; official docs used as primary evidence |

### Step AI2-2 — Define AI-first implementation scope

**Logic:** Hardware I/O is intentionally deferred. We still need a runnable AI path in firmware to prove inference loop behavior and telemetry now.

Sub-steps:

- AI2-2.1 Keep existing doorbell path intact as fallback reference.
- AI2-2.2 Implement deterministic synthetic-audio generation in pure C++.
- AI2-2.3 Implement end-to-end bootstrap inference API for speech/silence checks.
- AI2-2.4 Integrate periodic bootstrap inference into firmware loop with latency logging.

| Status | Task |
|--------|------|
| Completed | AI2-2.1 — Existing firmware path preserved |
| Completed | AI2-2.2 — Synthetic PCM16 generator implemented in `lib/ai_engine` |
| Completed | AI2-2.3 — Bootstrap inference API implemented in `lib/ai_engine` |
| Completed | AI2-2.4 — Periodic AI bootstrap runner integrated in `src/main.cpp` |

### Step AI2-3 — Add verification coverage for bootstrap path

**Logic:** AI-first work must remain regression-safe in native tests even before mic/camera hardware arrives.

Sub-steps:

- AI2-3.1 Add unit test for synthetic silence generation.
- AI2-3.2 Add unit test for synthetic speech generation RMS behavior.
- AI2-3.3 Add unit test for end-to-end bootstrap inference output.

| Status | Task |
|--------|------|
| Completed | AI2-3.1 — Silence generator test added |
| Completed | AI2-3.2 — Speech generator test added |
| Completed | AI2-3.3 — Bootstrap inference e2e test added |

### Step AI2-4 — Validate and close

**Logic:** Mark complete only after test and build checks pass.

Sub-steps:

- AI2-4.1 Run native test suite (`pio test --environment native`).
- AI2-4.2 Run firmware compile check (`pio run --environment esp32dev`).
- AI2-4.3 Finalize sprint status in this file.

| Status | Task |
|--------|------|
| Completed | AI2-4.1 — Native tests passed |
| Completed | AI2-4.2 — Firmware compile check passed |
| Completed | AI2-4.3 — Sprint status finalized |


## Sprint AI-01 — Framework Research + Foundation Implementation (COMPLETED)

> **Objective:** Start implementing AI capabilities by researching viable frameworks/libraries, selecting a practical stack for this hardware, and shipping a testable AI logic foundation in this repo.

### Step AI-1 — Research candidate frameworks from official sources

**Logic:** We need trustworthy source material before coding. The search should focus on ESP32 support, memory fit (4MB PSRAM), license model, and integration difficulty with our current PlatformIO + Arduino workflow.

Sub-steps:

- AI-1.1 Collect Espressif speech stack docs (`esp-sr`, `esp-skainet`) for wake word, VAD, command recognition, and AFE capabilities.
- AI-1.2 Collect ML inference stack docs (`esp-tflite-micro`, upstream `tflite-micro`) for custom model portability.
- AI-1.3 Collect camera stack docs (`esp32-camera`) for OV7670/vision readiness and PSRAM constraints.
- AI-1.4 Collect rapid-prototype option docs (`Edge Impulse` standalone inferencing).
- AI-1.5 Collect audio pipeline helper docs (`arduino-audio-tools`) for streaming I2S handling and diagnostics.
- AI-1.6 Note tooling limits: Context7 calls returned guidance stubs (no resolvable IDs in this environment), so official docs were validated via web fetch + search.

| Status | Task |
|--------|------|
| Completed | AI-1.1 — ESP-SR and ESP-Skainet official docs reviewed |
| Completed | AI-1.2 — Espressif TFLM + upstream TFLM docs reviewed |
| Completed | AI-1.3 — esp32-camera docs reviewed (PSRAM and performance notes) |
| Completed | AI-1.4 — Edge Impulse standalone ESP32 path reviewed |
| Completed | AI-1.5 — Arduino Audio Tools capabilities and license reviewed |
| Completed | AI-1.6 — Context7 limitation documented; alternate official-source workflow used |

### Step AI-2 — Decide implementation direction for this repo

**Logic:** We need a practical path that keeps today’s firmware working while opening a migration path to full AI. A staged backend strategy avoids lock-in and lets us test pure logic now.

Sub-steps:

- AI-2.1 Define backend priority for this hardware/project:
  - Primary: ESP-SR (speech pipeline optimized for Espressif chips)
  - Secondary: TFLM (portable custom models)
  - Tertiary: Edge Impulse export (fast prototypes)
- AI-2.2 Keep DFPlayer path intact as stable Phase 1 reference.
- AI-2.3 Implement backend-selection logic based on dependency availability + PSRAM budget.
- AI-2.4 Start with lightweight speech heuristic module for bring-up until microphone/I2S integration lands.

| Status | Task |
|--------|------|
| Completed | AI-2.1 — Backend priority set (ESP-SR > TFLM > Edge Impulse) |
| Completed | AI-2.2 — Existing doorbell path preserved |
| Completed | AI-2.3 — Backend selection policy implemented in code |
| Completed | AI-2.4 — Speech heuristic foundation implemented in code |

### Step AI-3 — Implement AI foundation library in `lib/`

**Logic:** Following the repo pattern (`doorbell_logic`), AI logic must be pure C++ and testable without hardware.

Sub-steps:

- AI-3.1 Create `lib/ai_engine/include/ai_engine.h` with core types:
  - `AiBackend`, `AiStatus`, `AudioWindow`, `AiHeuristicConfig`, `AiInferenceResult`
- AI-3.2 Implement `lib/ai_engine/src/ai_engine.cpp` with:
  - backend label helpers
  - backend selection with memory thresholds
  - PCM16 RMS computation
  - speech/no-speech heuristic inference
- AI-3.3 Keep implementation Arduino-free for native tests.

| Status | Task |
|--------|------|
| Completed | AI-3.1 — Header and interfaces created |
| Completed | AI-3.2 — Core implementation added |
| Completed | AI-3.3 — Module kept pure C++ (no Arduino deps) |

### Step AI-4 — Add AI unit tests and wire test discovery

**Logic:** We need fast regression checks for AI logic before adding hardware complexity.

Sub-steps:

- AI-4.1 Create `test/test_ai_engine/test_main.cpp` with backend, RMS, and heuristic tests.
- AI-4.2 Update `platformio.ini` native `test_filter` from `test_doorbell_logic` to `test_*`.
- AI-4.3 Run `pio test --environment native` and fix failures.

| Status | Task |
|--------|------|
| Completed | AI-4.1 — AI engine test suite added |
| Completed | AI-4.2 — Native test filter broadened to include all logic tests |
| Completed | AI-4.3 — Native tests executed successfully (`pio test --environment native`) |

### Step AI-5 — Unblock native tests on this machine

**Logic:** PlatformIO native tests require a host C/C++ compiler toolchain; package install alone is not enough.

Sub-steps:

- AI-5.1 Install a Windows C/C++ toolchain (MSYS2 MinGW-w64 or Visual Studio Build Tools).
- AI-5.2 Ensure `gcc` and `g++` are available in terminal PATH.
- AI-5.3 Re-run `pio test --environment native` to validate both suites.

| Status | Task |
|--------|------|
| Completed | AI-5.1 — PlatformIO native platform package installed (`native@1.2.1`) |
| Completed | AI-5.2 — Installed MSYS2 UCRT64 GCC and added compiler path |
| Completed | AI-5.3 — Re-ran native tests; all suites passed |

---

## Documentation & Agent Quality Instructions (✅ COMPLETED)

> **Objective**: Create three instruction files to standardize agent output quality, prevent build/hardware mistakes, and maintain doc consistency.

### Step A — Create platformio.instructions.md

**Goal**: Provide clear PlatformIO configuration and build system patterns so agents don't suggest wrong build paths.

Sub-steps:

- A.1 Document PlatformIO config fundamentals (board, framework, lib_deps defaults)
- A.2 Document library management strategy (how to add/remove, when to version-pin)
- A.3 Document environment-specific configs and when to create new environments
- A.4 Document build command patterns (pio run, upload, monitor, serial reading)
- A.5 Document troubleshooting (COM port detection, dependency resolution, upload failures)
- A.6 Write complete file with YAML frontmatter and applyTo patterns
- A.7 Update copilot-instructions.md with reference to new file
- A.8 Record completion and move to Step B

| Status | Task |
|--------|------|
| Completed | A.1 — Document PlatformIO config fundamentals |
| Completed | A.2 — Document library management strategy |
| Completed | A.3 — Document environment-specific configs |
| Completed | A.4 — Document build command patterns |
| Completed | A.5 — Document troubleshooting rules |
| Completed | A.6 — Write complete platformio.instructions.md |
| Completed | A.7 — Update copilot-instructions.md reference |
| Completed | A.8 — Completion checkpoint |

### Step B — Create docs.instructions.md

**Goal**: Standardize markdown style, diagram storage, link conventions, and commit patterns so documentation stays consistent and discoverable.

Sub-steps:

- B.1 Define markdown style guide (headers, code blocks, lists, tables, inline formatting)
- B.2 Document diagram storage and naming (location, format, naming convention)
- B.3 Document link conventions (internal paths, external URLs, line number refs)
- B.4 Document file naming patterns (kebab-case, prefixes for categories)
- B.5 Document doc commit message patterns (docs:, feat:, fix: prefixes)
- B.6 Document beginner-friendly tone and explanation requirements
- B.7 Write complete file with YAML frontmatter and applyTo patterns
- B.8 Update copilot-instructions.md with reference to new file
- B.9 Record completion and move to Step C

| Status | Task |
|--------|------|
| Completed | B.1 — Define markdown style guide |
| Completed | B.2 — Document diagram storage and naming |
| Completed | B.3 — Document link conventions |
| Completed | B.4 — Document file naming patterns |
| Completed | B.5 — Document doc commit message patterns |
| Completed | B.6 — Document beginner-friendly tone rules |
| Completed | B.7 — Write complete docs.instructions.md |
| Completed | B.8 — Update copilot-instructions.md reference |
| Completed | B.9 — Completion checkpoint |

### Step C — Create board-config.instructions.md

**Goal**: Document ESP32 DevKitC hardware specifics (GPIO, power, bootloader) to prevent conflicts, power misconfigs, and voltage level errors.

Sub-steps:

- C.1 Document ESP32 DevKitC V4 pin layout and GPIO designations
- C.2 Document strapping pins and their boot-time behavior
- C.3 Document power input mutual exclusivity (USB, 5V pin, 3V3 pin rules)
- C.4 Document GPIO voltage levels (3.3V native, 5V tolerance on input)
- C.5 Document ADC-capable pins and constraints
- C.6 Document bootloader behavior, reset mechanisms, brownout detection
- C.7 Write complete file with YAML frontmatter and applyTo patterns
- C.8 Update copilot-instructions.md with reference to new file
- C.9 Record completion

| Status | Task |
|--------|------|
| Completed | C.1 — Document ESP32 DevKitC pin layout |
| Completed | C.2 — Document strapping pins and boot behavior |
| Completed | C.3 — Document power input mutual exclusivity |
| Completed | C.4 — Document GPIO voltage levels |
| Completed | C.5 — Document ADC-capable pins |
| Completed | C.6 — Document bootloader and reset behavior |
| Completed | C.7 — Write complete board-config.instructions.md |
| Completed | C.8 — Update copilot-instructions.md reference |
| Completed | C.9 — Completion checkpoint |

### Step D — Final validation and commit

Sub-steps:

- D.1 Verify all three instruction files are properly formatted and linked
- D.2 Stage all files and commit to dev with message "docs: add instruction files for agent quality"
- D.3 Push dev, merge to main, verify both branches at same commit
- D.4 Update todos.md "Last updated" date and mark entire section completed

| Status | Task |
|--------|------|
| Completed | D.1 — Verify file formatting and references |
| Completed | D.2 — Stage and commit to dev |
| Completed | D.3 — Push dev, merge to main |
| Completed | D.4 — Final todos.md update |

---

---

## Getting Started with PlatformIO (current sprint)

### Step 1 — Set up PlatformIO project structure

Sub-steps:

- 1.1 Confirm PlatformIO is installed and accessible
- 1.2 Create `firmware/doorbell/platformio.ini` — board, framework, library, monitor speed
- 1.3 Create `firmware/doorbell/src/` directory and `main.cpp`

| Status | Task |
|--------|------|
| Completed | 1.1 — Confirm PlatformIO Core is installed (found v6.1.19 via VS Code extension) |
| Completed | 1.2 — Create `firmware/doorbell/platformio.ini` |
| Completed | 1.3 — Create `firmware/doorbell/src/main.cpp` with full firmware |

### Step 2 — Write firmware (`main.cpp`)

Sub-steps:

- 2.1 Write file header comment block explaining what the file does and why
- 2.2 Write `#include` statements, pin `#define` constants, and global objects
- 2.3 Write `setup()` — UART0 debug, UART1 DFPlayer init, sensor pin modes, RNG seed
- 2.4 Write `loop()` — debounce check, outer-first entry detection, inner-first exit detection
- 2.5 Write `playRandomTrack()` helper to keep loop() readable

| Status | Task |
|--------|------|
| Completed | 2.1–2.5 — Full `main.cpp` firmware with beginner-friendly comments written |

### Step 3 — Update documentation to use PlatformIO

Sub-steps:

- 3.1 Update `copilot-instructions.md` — tech stack table, build/upload/monitor commands
- 3.2 Update `readme.md` — project structure diagram, firmware section

| Status | Task |
|--------|------|
| Completed | 3.1 — copilot-instructions.md updated |
| Completed | 3.2 — readme.md project structure updated |

### Step 4 — Build and verify firmware compiles

Sub-steps:

- 4.1 Run `pio run` from `firmware/doorbell/` — downloads library and compiles
- 4.2 Confirm zero errors. Fix any issues found.

| Status | Task |
|--------|------|
| Completed | 4.1–4.2 — Firmware builds successfully. Zero errors. RAM: 6.6%, Flash: 20.6%. ESP32 detected on COM4. |

---

## Phase 1 — Prototype (hardware steps — pending components)

> These tasks are blocked until the remaining components arrive (sensors, DFPlayer Mini, speaker, SD card). The ESP32 is already connected.

### Step 5 — Breadboard wiring

Sub-steps:

+ 5.1 Source remaining components: DFPlayer Mini, speaker (4Ω/8Ω), microSD card
- 5.2 Wire DFPlayer Mini to ESP32 (GPIO16/17, 5V, GND, speaker). See readme.md wiring table.
- 5.3 Wire E18 outer sensor to GPIO4 (VCC to 5V or 3.3V, GND, signal to GPIO4)
- 5.4 Wire E18 inner sensor to GPIO5 (same wiring pattern)
- 5.5 Verify sensor polarity with multimeter — signal wire should be ~5V clear, ~0V when hand blocks beam
- 5.6 Evaluate and document whether 3.3V or 5V VCC on E18 sensors gives reliable readings

| Status | Task |
|--------|------|
| Todo | 5.1 — Source remaining components |
| Todo | 5.2 — Wire DFPlayer Mini to ESP32 |

### Step 6 — Prepare audio files and SD card

Sub-steps:

- 6.1 Record or source 8 entry greeting audio clips (2–5s each, MP3, 128kbps)
- 6.2 Record or source 4 exit message audio clips
- 6.3 Normalise loudness across all clips (use Audacity or online tool)
- 6.4 Format microSD card as FAT32 (not exFAT)
- 6.5 Create folders `/01/` and `/02/` on the card
- 6.6 Copy entry files as `0001.mp3`–`0008.mp3` into `/01/` in order
- 6.7 Copy exit files as `0001.mp3`–`0004.mp3` into `/02/` in order

| Status | Task |
|--------|------|
| Todo | 6.1 — Source/record 8 entry audio files |
| Todo | 6.2 — Source/record 4 exit audio files |
| Todo | 6.3 — Normalise loudness of all clips |
| Todo | 6.4 — Format SD card as FAT32 |
| Todo | 6.5–6.7 — Create folders and copy files in correct order |

### Step 7 — Upload firmware and test

Sub-steps:

- 7.1 Insert prepared SD card into DFPlayer Mini
- 7.2 Connect ESP32 via USB, run `pio run --target upload` from `firmware/doorbell/`
- 7.3 Open Serial Monitor (`pio device monitor`) — confirm "DFPlayer ready." message
- 7.4 Test outer sensor trigger → confirm entry audio plays
- 7.5 Test inner sensor trigger → confirm exit audio plays
- 7.6 Test single-sensor trigger → confirm it is discarded (no audio, debug message logged)
- 7.7 Test debounce — trigger twice quickly, confirm second trigger is ignored

| Status | Task |
|--------|------|
| Todo | 7.1 — Insert SD card |
| Todo | 7.2 — Upload firmware via `pio run --target upload` |
| Todo | 7.3 — Confirm "DFPlayer ready." in Serial Monitor |
| Todo | 7.4–7.7 — Run all functional tests |

### Step 8 — Doorway installation test

Sub-steps:

- 8.1 Mount sensors in doorframe at correct depth separation (~25cm between them)
- 8.2 Wrap sensor barrels with black electrical tape (sunlight baffle)
- 8.3 Test in real doorway conditions including direct sunlight
- 8.4 Tune `DEBOUNCE_MS` and `TIMEOUT_MS` if needed, re-upload

| Status | Task |
|--------|------|
| Todo | 8.1–8.4 — Install and tune in real doorway |


## Sprint 3 — Upload, Validate, and First Audio Test

> **Goal:** Flash the current firmware, confirm DFPlayer wiring is correct, and hear audio play end-to-end for the first time.
>
> **Pre-conditions:** DFPlayer wired to GPIO16/17 + 5V + GND + speaker.

### Step 1 — Upload firmware to ESP32

Sub-steps:

- 1.1 Run `pio run --target upload --environment esp32dev`
- 1.2 Confirm esptool output ends with `Hash of data verified` and `[SUCCESS]`
- 1.3 Confirm the ESP32 resets automatically after upload

| Status | Task |
|--------|------|
| Completed | 1.1–1.3 — Firmware uploaded successfully to COM5 |

### Step 2 — Validate DFPlayer wiring

**Logic:** The firmware tries to initialise the DFPlayer in `setup()` and prints either `DFPlayer ready.` or a WARNING. This is the simplest possible wiring check — no SD card
needed, no audio required. If the DFPlayer doesn't respond, we diagnose which connection
is wrong before going any further.

Sub-steps:

- 2.1 In the Serial Monitor, check the line after `[Doorbell] Starting up...`
- 2.2 **If `[Doorbell] DFPlayer ready.`** — UART communication is working. Move to Step 3.
- 2.3 **If `[WARNING] DFPlayer not responding`** — diagnose:
  - Check 5V is on DFPlayer VCC (not 3.3V)
  - Check GPIO17 (ESP32 TX) → 1kΩ resistor → DFPlayer RX
  - Check GPIO16 (ESP32 RX) → DFPlayer TX (direct, no resistor)
  - Check GND is shared between ESP32 and DFPlayer
  - Re-upload after fixing and re-check

| Status | Task |
|--------|------|
| Todo | 2.1–2.3 — Confirm DFPlayer ready message in Serial Monitor |

### Step 5 — End-to-end audio test

**Logic:** Once the trigger fires in the Serial Monitor, we need an SD card with at least one
MP3 file to hear audio. The DFPlayer's `playFolder(1, N)` command plays file `0001.mp3` (or
whichever track N) from the `/01/` folder. This confirms the entire chain works: sensor →
firmware → DFPlayer UART → DFPlayer → speaker.

Sub-steps:

- 5.0 Find and download a short test MP3:
  - Go to <https://pixabay.com/sound-effects/search/short%20beep/> (free, no account, royalty-free)
  - Pick any 1–2 second beep/tone and download the MP3
  - Rename the file to `0001.mp3`
- 5.1 Prepare a microSD card (≤32GB):
  - Format as FAT32 (not exFAT — Windows may default to exFAT on larger cards)
  - Create folder `01` at the root
  - Copy `0001.mp3` into `01/`
- 5.2 Insert microSD card into DFPlayer Mini card slot
- 5.3 Power-cycle the ESP32 (unplug USB, replug) so DFPlayer re-reads the card directory
- 5.4 Open Serial Monitor — confirm `[Doorbell] DFPlayer ready.`
+ 5.5 Trigger a playback event to confirm audio plays
- 5.5 Trigger a playback event to confirm audio plays
- AI-2.2 Keep DFPlayer path intact as stable Phase 1 reference.
- 5.1 Source remaining components: DFPlayer Mini, speaker (4Ω/8Ω), microSD card
- 5.6 Confirm `[Doorbell] TRIGGERED — playing folder 1, track 1` in Serial Monitor
- 5.7 Confirm audio plays from speaker
- 5.8 Trigger again within 4 seconds — confirm second trigger is debounced (no second play)
- 5.9 Wait 4+ seconds, trigger again — confirm it plays a second time

| Status | Task |
|--------|------|
| Todo | 5.1 — Prepare microSD card with test MP3 |
| Todo | 5.2–5.4 — Insert card, power-cycle, confirm DFPlayer ready |
| Todo | 5.5–5.7 — Trigger motion and confirm audio plays |
| Todo | 5.8–5.9 — Verify debounce behaviour |

## Sprint 3 Hotfix — No Audio On Trigger (researched)

> **Goal:** Eliminate trigger-time silence by aligning firmware playback commands with the SD card layout the current DFPlayer module actually supports.
>
> **Research evidence summary:**
>
> - DFRobot library constants map `DFPlayerError` value `6` to `FileMismatch` (cannot find file).
> - DFRobot example docs show `playFolder(folder, file)` and `playMp3Folder(file)` use different SD paths and naming conventions.
> - Our serial logs repeatedly show `Error code: 6` on trigger commands that use folder-mode addressing.
> - The same hardware has produced startup audio using mp3-folder style commands, indicating command/path mismatch rather than total audio hardware failure.

### Step H1 — Research and confirm root cause

**Logic:** We should avoid guessing and instead map serial errors to official library constants and official command-path docs.

Sub-steps:

- H1.1 Query DFRobotDFPlayerMini header/source to verify error-code mappings and playback API signatures.
- H1.2 Query official DFRobot example docs for expected naming/path for `playFolder` vs `playMp3Folder`.
- H1.3 Compare findings to current serial logs (`Error code: 6`) and infer path mismatch root cause.

| Status | Task |
|--------|------|
| Completed | H1.1–H1.3 — Root cause confirmed: command/path mismatch triggers FileMismatch |

### Step H2 — Simplify firmware to one deterministic playback mode

**Logic:** Mixed fallback behavior can consume stale DFPlayer events and issue conflicting commands; one known-good command path is more reliable for this board/card combination.

Sub-steps:

- H2.1 Remove trigger-time dual-mode fallback attempts.
- H2.2 Use `playMp3Folder(track)` only for trigger playback.
- H2.3 Keep file-count safety so one-file cards always request track 1.
- H2.4 Keep DFPlayer error logging, and print actionable guidance when error 6 appears.

| Status | Task |
|--------|------|
| Completed | H2.1–H2.4 — Firmware now uses deterministic `mp3/0001.mp3` playback mode |

### Step H3 — Stabilize repeated flash/monitor workflow

**Logic:** Intermittent upload-port auto-detection failures interrupt testing and create false negatives.

Sub-steps:

- H3.1 Pin `upload_port` to COM5 in PlatformIO config.
- H3.2 Pin `monitor_port` to COM5 in PlatformIO config.

| Status | Task |
|--------|------|
| Completed | H3.1–H3.2 — PlatformIO is pinned to COM5 for repeatable upload/monitor runs |

### Step H4 — Build validation after hotfix

**Logic:** A clean compile is required before asking for any new hardware validation.

Sub-steps:

- H4.1 Run `pio run --environment esp32dev`.
- H4.2 Confirm successful build and no compile errors.

| Status | Task |
|--------|------|
| Completed | H4.1–H4.2 — Build succeeded after deterministic playback changes |

### Step H5 — End-to-end trigger audio verification

**Logic:** The final pass condition is audible playback during a real sensor trigger after warm-up.

Sub-steps:

- H5.1 Ensure SD card file exists at `mp3/0001.mp3` (FAT32 card).
- H5.2 Upload and monitor (`pio run --target upload --target monitor --environment esp32dev`).
- H5.3 After warm-up, trigger sensor and confirm serial line `playMp3Folder(track)` appears.
- H5.4 Confirm audible playback from speaker on trigger.
- H5.5 Trigger again after debounce interval and confirm repeated playback works.

| Status | Task |
|--------|------|
| In Progress | H5.1–H5.5 — Waiting for live hardware trigger/audio confirmation |

| Status | Task |
|--------|------|
| Todo | Design small enclosure / PCB for permanent doorframe installation |
| Todo | Add simple web interface (ESP32 Wi-Fi AP) to adjust volume and preview tracks |
| Todo | Expand audio library to 8 entry + 4 exit files |
| Todo | Evaluate false trigger rate over a 1-week live deployment |
| Todo | Document final DEBOUNCE_MS and TIMEOUT_MS tuning values in readme.md |

## Phase 3 — AI Voice (Future)

| Status | Task |
|--------|------|
| Todo | Evaluate Wit.ai HTTPS TTS API for cloud voice generation |
| Todo | Evaluate OpenAI TTS API as alternative |
| Todo | Wire and test MAX98357A I2S amplifier to replace DFPlayer Mini |
| Todo | Implement dynamic message templates (time-of-day, day-of-week variation) |
| Todo | Decide on credentials storage approach (secrets.h, NVS, or OTA config portal) |

## Infrastructure / Docs

| Status | Task |
|--------|------|
| Completed | Write readme.md with full hardware specs and pseudocode |
| Completed | Create .github/copilot-instructions.md |
| Completed | Create .github/instructions/firmware.instructions.md |
| Completed | Create .github/instructions/audio.instructions.md |
| Completed | Create firmware/doorbell/platformio.ini |
| Completed | Create firmware/doorbell/src/main.cpp |
| Completed | Update all docs to use PlatformIO (remove Arduino IDE references) |

# Firmware

## Current Runtime (Phase 1)

The current firmware is a chatbot foundation build in `src/main.cpp`.

Runtime flow:

1. Boot ESP32 and initialize serial logs on UART0 (USB monitor).
2. Initialize DFPlayer on UART1 (`GPIO16` RX, `GPIO17` TX, 9600 baud).
3. If DFPlayer responds, schedule catalog scan (no immediate SD query).
4. After a short settle window, query SD file counts and run startup self-test.
5. Start a local WiFi Access Point and host a lightweight web chat UI.
6. Accept text input from USB serial (`chat <text>`) and web (`/chat` HTTP endpoint).
7. Run both inputs through a shared chatbot logic library to generate deterministic responses.
8. On greeting/goodbye intents, optionally route speaker output through DFPlayer folder playback.
9. Support manual audio control commands from USB serial (`play`, `greet`, `goodbye`, `refresh`, `status`, `help`).
10. On `play`/`greet`/`goodbye`, resolve intent and play from the mapped folder:

- intent `greeting` -> folder `01`
- intent `goodbye` -> folder `02`
- default `play` command alternates intents on each valid trigger

If the selected intent folder is empty but indexed files exist, firmware uses indexed playback fallback for that trigger.
Playback commands are guarded by a short manual cooldown (`MANUAL_TRIGGER_COOLDOWN_MS`) to avoid rapid double-plays from repeated Enter key presses.

Folder planning for future direction-aware playback:

- folder `01` = greeting tracks (entry)
- folder `02` = goodbye tracks (exit)

Current single-sensor firmware uses intent simulation so both greeting and goodbye folders can be tested without a second sensor.

11. Set playback volume once during DFPlayer initialization (`dfPlayer.volume(VOLUME)`).
12. If DFPlayer was not ready at boot, retry DFPlayer init every `DFPLAYER_RETRY_MS` until it responds.

The loop is intentionally verbose so beginners can see exactly what state the sensor and audio module are in.

## Build, Upload, Monitor

Run these from repo root:

```bash
pio test -e native
pio run
pio run --target upload
pio run --target upload --target monitor
```

`pio test -e native` runs fast host-side Unity regression tests for shared
firmware decision logic (playback mode selection, timing guards, startup scan scheduling).

Upload/monitor ports are currently auto-detected by PlatformIO.

## Key Constants (src/main.cpp)

- `DFPLAYER_RETRY_MS = 5000`
- `VOLUME = 5`
- `MANUAL_TRIGGER_COOLDOWN_MS = 1500`

## Why Trigger Audio Might Fail Even When DFPlayer Is Ready

DFPlayer clones often disagree on file addressing modes (`playFolder`, `playMp3Folder`, `play`).
The current firmware routes triggers by simulated intent and prefers folder playback:

- greeting intent -> `playFolder(1, track)`
- goodbye intent -> `playFolder(2, track)`
- indexed `play(track)` is used only as fallback when selected folder has no files but indexed files are available

If serial logs show `DFPlayer ready` and `TRIGGERED` but you still hear no audio:

1. Reformat card FAT32.
2. Copy at least one supported MP3 file in a clean copy batch (multiple files are fine).
3. Reinsert card, power-cycle ESP32, and retest.

## Expected Serial Markers

Healthy boot:

```text
[Doorbell] Starting up...
[Doorbell] DFPlayer ready.
[Doorbell] SD indexed file count detected: 3
[Doorbell] SD greeting folder file count detected: 2
[Doorbell] SD goodbye folder file count detected: 2
[Doorbell] Audio mode selected: play(track) with folder-based intent testing
[Doorbell] Ready.
```

Healthy boot on modules that cannot report indexed total count:

```text
[Doorbell] Starting up...
[Doorbell] DFPlayer ready.
[Doorbell] SD greeting folder file count detected: 2
[Doorbell] SD goodbye folder file count detected: 2
[Doorbell] Audio mode selected: playFolder(intent, track)
[Doorbell] Ready.
```

If DFPlayer is late during cold power-up, the firmware now recovers automatically:

```text
[WARNING] DFPlayer not responding — audio disabled.
[Doorbell] Will keep retrying DFPlayer init every 5 seconds while running.
[Doorbell] Attempting DFPlayer runtime re-init...
[Doorbell] DFPlayer ready after runtime retry.
```

Valid manual trigger:

```text
[Doorbell] Manual command accepted: play
[Doorbell] TRIGGERED — requesting random track 2 of 3 | intent=greeting | folder=1 via playFolder(intent, track)
[Doorbell] playFolder(1, track)
```

Manual command help line at boot:

```text
[Doorbell] Commands: help | status | play | greet | goodbye | refresh | chat <text>
[Doorbell] Enter a command in Serial Monitor and press Enter.
```

Web chat startup markers:

```text
[Web] AP ready: ssid=TinyChatbot-ESP32
[Web] Open http://192.168.4.1
```

DFPlayer errors are printed with numeric and plain-language hints. Error `6` means file mismatch / cannot find file for the requested path or index.

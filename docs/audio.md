# Audio Setup

## Current Test Mode (important)

The current firmware uses intent-based folder routing for single-sensor testing:

- greeting intent -> `playFolder(1, fileNumber)`
- goodbye intent -> `playFolder(2, fileNumber)`
- indexed playback (`play(fileNumber)`) is used only as fallback if the selected intent folder is empty but indexed files are available

At startup (and when card events are reported), the firmware checks indexed count plus folder `01` and `02` counts.
If DFPlayer misses cold-boot startup timing, firmware now retries init in the background every 5 seconds until audio is online.

Folder layout used for current and future direction-based playback:

- `01/` = greeting tracks (entry)
- `02/` = goodbye tracks (exit)

For beginners, the safest setup is:

1. FAT32 format the card.
2. Copy 2-5 short MP3 files first (for example `0001.mp3`, `0002.mp3`, `0003.mp3`).
3. Reinsert the card and power-cycle so DFPlayer rebuilds its index cleanly.

Manual trigger workflow (no IR sensor required):

1. Open serial monitor at 115200 baud.
2. Type `help` and confirm command list prints.
3. Type `status` to inspect DFPlayer state and detected file counts.
4. Type `play` for alternating intent playback, or `greet` / `goodbye` to force folder intent.
5. Type `refresh` after card changes to force on-demand catalog scan.

Chatbot voice-routing behavior:

- Serial `chat <text>` and web chat messages share one response pipeline.
- Greeting and goodbye chatbot intents can trigger speaker playback via DFPlayer.
- General and status responses remain text-first until full TTS is integrated.

## Recommended Card Prep (Phase 1)

1. Format microSD as **FAT32**.
2. Use short files (`1-3s`) and name them clearly (`0001.mp3`, `0002.mp3`, ...).
3. Copy all files to the card in the order you want DFPlayer to index them (fresh format avoids indexing surprises).
4. Insert card into DFPlayer and power-cycle the ESP32.

## Why Copy Order Matters

DFPlayer indexes by FAT write order, not just filename text.
If files are copied in random order or changed incrementally, `play(1)` may target an unexpected file.

If behavior is inconsistent:

- reformat FAT32
- copy files in intended order from scratch
- if testing one sensor with two folders, keep both `01/` and `02/` populated with valid files

## Current Runtime Audio Diagnostics

The firmware prints:

- DFPlayer startup state
- SD indexed file count detection
- selected playback mode
- trigger playback request (track `X` of `N`)
- DFPlayer feedback/error events

Common error:

- `Error code: 6` (`FileMismatch`): requested file/path not found under the command mode being used.

If it keeps playing only the first sound:

- check serial logs for detected file counts and selected mode
- confirm count is greater than 1 in the selected mode
- if intent routing is active, verify files exist in both `01/` and `02/`

If you see `SD indexed file count detected: 0`, DFPlayer currently cannot see playable files on the card.
Reformat FAT32, copy files again, then reinsert card and power-cycle.

## Speaker + Wiring Notes

- Use DFPlayer speaker outputs (`SPK_1`, `SPK_2`) to the 4 ohm speaker.
- Keep speaker wire short during bench testing.
- Keep common ground between ESP32 and DFPlayer.
- Keep 1k resistor on `ESP32 TX -> DFPlayer RX`.

## Volume

`dfPlayer.volume(5)` is currently set for bench validation.
Range is `0..30`.
The firmware applies this volume once when DFPlayer initializes.

If audio is too quiet:

- verify speaker is on `SPK_1/SPK_2` (not line-level DAC pins)
- verify speaker impedance is 4 or 8 ohms
- verify file itself has audible level (some downloaded beeps are near-silent)

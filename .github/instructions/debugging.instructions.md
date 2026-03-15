---
name: Debugging Patterns
description: Runtime debugging approach for PIR + DFPlayer issues
applyTo: "src/**/*.cpp,docs/firmware.md,docs/audio.md,.github/todos.md"
---
# Debugging Instructions

- Diagnose from serial evidence first, then change code.
- Separate failures by stage:
  1) boot/init (`DFPlayer ready`)
  2) trigger detection (`GPIO4` changes + trigger log)
  3) playback command accepted (`Finished track` / error code)
  4) audible output path (speaker wiring, file loudness)
- Treat `DFPlayerError` codes as primary signals; do not guess without logs.
- Keep temporary diagnostics only if they provide recurring value; remove noise-only probes after root cause is confirmed.
- Record debugging outcomes in `.github/todos.md` to preserve context for later sessions.

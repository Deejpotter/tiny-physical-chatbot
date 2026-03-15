---
name: Documentation Style & Conventions
description: >-
  Rules for markdown formatting, diagram storage and naming, link conventions, 
  file organization, commit message patterns, and beginner-friendly writing style. 
  USE FOR: Adding new documentation pages, updating existing docs, creating/placing 
  diagrams, establishing consistent tone and formatting. DO NOT USE FOR: code 
  reviews (see firmware.instructions.md); architectural decisions (see design.md).
applyTo:
  - docs/**/*.md
  - docs/diagrams/**/*
  - .github/todos.md
---

# Documentation Instructions — Tiny Physical Chatbot (AI + ESP32)

## 1) Markdown Style Guide

### Headers & Hierarchy
- **Use `#` for page title** (always exactly one `#` per file — the page topic).
- **Use `##` for major sections**, `###` for subsections.
- **Never skip header levels** (e.g., don't jump from `##` to `####`).
- **Keep header text concise** — 3–7 words preferred.

**Example**:
```markdown
# Custom Doorbell Hardware

## Power Supply

### USB Input (Phase 1)
```

### Inline Code & Code Blocks

- **Inline code**: Use backticks for variable names, filenames, GPIO pins, settings values:
  - ✓ `main.cpp`, `GPIO4`, `Serial.begin(115200)`, `WARMUP_MS`
  - ✗ "the file main.cpp", "pin 4", "setup() function" (no code formatting)

- **Code blocks**: Use triple-backtick fences with language specified:
  ```cpp
  // Code block example with language tag
  void setup() {
    Serial.begin(115200);
  }
  ```
  - **Always specify language tag** (cpp, ini, bash, python, json, etc.).
  - **For terminal commands**: Use `bash`, `powershell`, or plain backticks ` ``` ` if mixed.

- **Configuration examples**: Show real values, not placeholders:
  - ✓ `upload_port = COM5`
  - ✗ `upload_port = <PORT>` or `upload_port = COM*`

### Lists & Numbering

- **Unordered lists**: Use `-` (not `*` or `+`).
- **Ordered lists**: Use `1. 2. 3.` — numbering auto-corrects in Markdown.
- **Nested lists**: Indent 2 spaces per level.

**Example**:
```markdown
- Item A
  - Sub-item A1
  - Sub-item A2
- Item B
```

### Tables

- **Use pipe-delimited tables** for multi-column data (commands, pin mappings, status tracking).
- **Always include separator row** (align colons left/center/right as needed).
- Table headers **must be concise** (1–3 words).

**Example**:
```markdown
| GPIO | Signal | Purpose |
|------|--------|---------|
| 16 | UART_RX | DFPlayer communication |
```

### Bold & Emphasis

- **Bold (`**text**`)**: For emphasis on key terms, configuration names, warnings.
  - ✓ "The **warm-up guard** prevents false triggers."
  - ✓ "Navigate to **Getting Started**."
- **Italics (`*text*`)**: Minimal use; only for proper nouns or file format names.
  - ✓ "See the *Arduino Reference* for details."
  - ✗ "The *important* configuration" (use bold instead).

### Block Quotes & Warnings

Use block quotes (>``) for side notes, status updates, or future-work callouts:

```markdown
> **Status:** Phase 1 complete; Phase 2 (solar power) pending components.

> **Note:** This requires PlatformIO v6+; upgrade if you have an older version.

> **Warning:** Do not exceed 1A on 3.3V rail — will cause brownout reset.
```

---

## 2) Diagram Storage & Naming

### Location & Organization

- **Diagrams live in**: `docs/diagrams/`
- **Naming convention**: `{circuit-or-flowchart-name}-{variant-or-phase}.{format}`
  - Example: `wiring-phase1.mmd`, `wiring-phase1-required.mmd`, `wiring-phase1-followable.mmd`
  - Variants: `-required`, `-optional`, `-followable`, `-advanced` (add as needed per use case)

### File Format Preferences

| Format | Use Case | Maintenance |
|--------|----------|-------------|
| `.mmd` (Mermaid source) | Wiring diagrams, flowcharts, state machines | Version-controlled; human-readable |
| `.png` | Final rendered diagrams for docs | Generated from .mmd; not manually edited |
| `.svg` | Scalable vector diagrams | Generated from .mmd; use when size matters |
| `.jpg` | Photos of physical breadboard/prototype | Use sparingly; high file size |

### Generator Tool Rules

- **For Mermaid diagrams**: Use the [Kroki.io](https://kroki.io) web renderer (no local dependencies).
  - Render to PNG for web docs, SVG for printing or large presentations.
- **Store both `.mmd` source AND rendered `.png`/`.svg`** in git.
  - `.mmd` allows future edits; rendered versions are for immediate viewing.

### Naming & Versioning Diagrams

- **Phase-based naming**: `wiring-phase1.mmd`, `wiring-phase2.mmd` (future work)
- **Variant suffixes**: `wiring-phase1-required.mmd` (core), `-optional.mmd` (future features), `-followable.mmd` (step-by-step)
- **Do NOT use dates** (e.g., `wiring-2026-03-14.mmd`) — use phases instead.

### Diagram Commit Rules

When committing diagrams:
1. Always include the `.mmd` source file.
2. Include rendered `.png` and `.svg` for the current version.
3. Commit message: `docs: add/update {diagram-name}` (e.g., `docs: add wiring-phase1-followable diagrams`).
4. If removing old diagrams, explicitly delete them: `git rm docs/diagrams/old-name.*`.

---

## 3) Link Conventions

### Internal Links (Within Docs)

Use **relative paths** (no leading slash; relative to current file):

```markdown
- [Wiring Guide](wiring.md)
- [Phase 2 Roadmap](roadmap.md#phase-2---direction-detection)
- [Checklist](diagrams/wiring-accuracy-checklist.md)
```

**Rules**:
- Link text **describes the destination** (not "click here" or "see link").
- Use `.md` extension in links (Docsify auto-converts to pretty URLs).
- **Anchor links** (line refs): Use heading text in lowercase + hyphens.
  - Example: Heading `## Power Supply Design` → anchor `#power-supply-design`

### External Links

Use **full URLs** with clear link text:

```markdown
[DFRobot DFPlayer Docs](https://wiki.dfrobot.com/DFPlayer_Mini_SKU_DFR0357)
[Espressif ESP32 Datasheet](https://www.espressif.com/en/products/socs/esp32/resources)
```

**Rules**:
- Always **include protocol** (`https://`, not `www`).
- Link text should describe the resource (not "click here" or the full URL).
- For datasheets/PDFs: include file type in link text:
  - ✓ "[DFPlayer Schematic (PDF)](https://...)"
  - ✗ "[https://example.com/pdf](...)"

### Code References in Links

When linking to code files, include line ranges if helpful:

```markdown
[Pull-up configuration](../src/main.cpp#L24-L30) in firmware
[Library setup](../platformio.ini#L45-L50) in config
```

**Rules**:
- Use relative paths from doc location to `src/`/`platformio.ini`.
- Line numbers must be accurate at time of commit (they will drift if code changes).
- Only use line refs when pointing to a **specific implementation**, not for general file refs.

### Link Text Best Practices

| Example | Good? | Why |
|---------|-------|-----|
| [wiring.md](wiring.md) | ❌ | Filename isn't descriptive |
| [Wiring Guide](wiring.md) | ✅ | Clear destination |
| [See this](wiring.md) | ❌ | Low information |
| [click here](wiring.md) | ❌ | Inaccessible; not descriptive |
| [Wiring Guide - Phase 1 Breadboard](wiring.md) | ✅ | Specific and helpful |

---

## 4) File Organization

### Directory Structure

```
docs/
├── README.md               (landing page; links to all other docs)
├── firmware.md             (build, upload, run)
├── hardware.md             (components, sources, specs)
├── wiring.md               (physical connections, pin mapping, diagram links)
├── audio.md                (SD card format, file layout, playback paths)
├── design.md               (architecture decisions, why certain choices)
├── roadmap.md              (future phases, timeline, pending tasks)
├── references.md           (curated external links and datasheets)
├── diagrams/
│   ├── wiring-phase1.mmd
│   ├── wiring-phase1.png
│   ├── wiring-phase1.svg
│   ├── wiring-phase1-followable.mmd
│   ├── wiring-phase1-followable.png
│   └── wiring-accuracy-checklist.md
└── _sidebar.md             (Docsify nav menu — DO NOT edit manually; auto-generated)
```

### File Naming Rules

- **Use kebab-case** (lowercase, hyphens): `phase-1.md`, not `Phase1.md` or `phase_1.md`.
- **Descriptive names**: `hardware.md` ✓ (not `parts.md`, `components.md`, or `hw.md`).
- **No version numbers in filenames** (e.g., no `firmware-v2.md` — use phases instead).

---

## 5) Beginner-Friendly Writing Style

### Tone & Voice

- **Write for makers without EE background** — explain the "why" alongside the "what".
  - ✗ "DFPlayer initialized with `dfSerial.begin(9600)`."
  - ✓ "The **DFPlayer Mini** communicates over UART at 9600 baud. We pass `dfSerial` here because the module uses a separate hardware serial port (UART1) from the USB debug output."

- **Use active voice** — who does what, in that order.
  - ✓ "The DFPlayer receives UART commands to play audio."
  - ✗ "Audio is played by the DFPlayer in response to UART commands."

- **Define jargon on first mention**:
  - ✗ "Enable the 3V3 regulator to avoid brownout."
  - ✓ "Enable the **3V3 regulator** (a circuit that provides stable 3.3V power) to prevent a **brownout reset** (where the ESP32 restarts if power dips below safe threshold)."

### Structure for Instructions

When explaining a task or configuration:

1. **What**: State the thing clearly and directly.
2. **Why**: Explain the benefit or consequence.
3. **How**: Provide step-by-step instructions or code example.
4. **Check**: Include a verification step if it's critical.

**Example structure**:
```markdown
## Configuring the PIR Sensor

**What**: Set GPIO4 to INPUT mode so the ESP32 can read the PIR signal.

**Why**: Without this setup, the ESP32 won't know when motion occurs.

**How**: 
In `src/main.cpp`, add this line in `setup()`:
```cpp
pinMode(4, INPUT);
```
```

**Check**: Open the Serial Monitor. When you wave your hand in front of the sensor, 
you should see the GPIO4 voltage jump from ~0V to ~5V (or read `HIGH` in code).
```

### Comments in Code vs. Docs

- **In code (`.cpp` files)**: Comments explain "why" and non-obvious decisions.
  - ✓ "// Wait 2s before checking PIR to allow sensor warm-up (avoids false positive triggers)"
  - ✗ "// Read PIR sensor on GPIO4"

- **In docs**: Provide context, prerequisites, and expected outcomes.
  - ✓ "Before uploading firmware, ensure your SD card is formatted FAT32 (not exFAT, which DFPlayer doesn't support)."
  - ✗ "Format the SD card."

---

## 6) Commit Message Patterns

### Format & Scope

Use this pattern for documentation commits:

```
docs: {action} {artifact}

{optional: brief detail or issue reference}
```

**Action verbs**: `add`, `update`, `fix`, `remove`, `clarify`, `refactor`, `reorganize`

**Artifact**: The thing being changed (page name, diagram, section, etc.)

### Examples

- ✓ `docs: add platformio configuration guide`
- ✓ `docs: update wiring diagram with phase-2 optional components`
- ✓ `docs: clarify SD card folder structure requirements`
- ✓ `docs: remove outdated hardware notes from firmware.md`
- ✓ `docs: add wiring-phase1-followable diagrams for step-by-step build`

### Multi-Artifact Commits

If one doc change affects multiple files, name the largest change:

```
docs: update hardware guide and reorganize reference links

- Clarify TP4056 charger specs and power path design
- Move external datasheets to references.md
- Add solar panel integration notes
```

---

## 7) Key Points for Agents

### Do's ✓
- ✓ Use backticks for code, config, pin names, and file references.
- ✓ Write headers in lowercase unless they're proper nouns.
- ✓ Store diagrams in `docs/diagrams/` with `.mmd` source + rendered `.png`/`.svg`.
- ✓ Include link text that describes the destination.
- ✓ Explain the "why" when documenting hardware decisions or configuration steps.
- ✓ Use beginner-friendly language; define jargon on first mention.
- ✓ Use relative paths for internal doc links.

### Don'ts ✗
- ✗ Don't mix Markdown styles (e.g., `*bold*` and `**italic**` instead of `**bold**` and `*italic*`).
- ✗ Don't hardcode absolute file paths (use relative paths; they're more portable).
- ✗ Don't store diagrams in random folders — always use `docs/diagrams/`.
- ✗ Don't use version numbers or dates in file/diagram names (use phases instead).
- ✗ Don't create new doc pages without adding an entry to `docs/README.md`.
- ✗ Don't use "please" or apologetic tone (professional, direct voice only).
- ✗ Don't assume readers know EE terminology — always explain or link to external reference.

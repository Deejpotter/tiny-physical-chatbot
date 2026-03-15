---
name: ESP32 Board Configuration & Hardware Rules
description: >-
  Hardware-specific rules for ESP32 DevKitC V4: GPIO layout, strapping pins, 
  power input requirements, voltage levels, bootloader behavior, and common 
  pitfalls that cause crashes or failed uploads. Covers current Phase 1 setup 
  (DFPlayer UART) and future Phase 2–3 additions (I²S audio/mic, 
  OV7670 camera). USE FOR: Configuring GPIO pins, understanding power delivery, 
  debugging reset/initialization issues, preventing hardware conflicts. 
  DO NOT USE FOR: General C/C++ syntax; firmware logic (see firmware.instructions.md); 
  electrical circuit design (see hardware.md).
applyTo:
  - src/**/*.cpp
  - src/**/*.h
  - platformio.ini
  - docs/hardware.md
  - docs/wiring.md
---

# Board Configuration Instructions — Tiny Physical Chatbot (AI + ESP32)

## 1) ESP32 DevKitC V4 Pin Layout & Designations

### Overview

The **ESP32-DevKitC-32** (aka ESP32 DevKit v4) features a **38-pin dual-row header** with GPIO pins, power rails, and analog inputs. This document covers the board we're using; always verify your board revision (often silkscreened on the PCB).

### Complete Pin Map

```
SIDE 1 (GND pin on LEFT when USB faces down)
GND 
IO23
IO22
TXD (UART0 TX — reserved for USB debug serial)
RXD (UART0 RX — reserved for USB debug serial)
IO21
IO19
IO18
IO5
IO17 ← DFPlayer UART1 RX (GPIO17 = UART TX2, sends data to DFPlayer)
IO16 ← DFPlayer UART1 RX (GPIO16 = UART RX2, receives data from DFPlayer)
IO4
IO0  ⚠ STRAPPING PIN (see Section 3)
IO2  ⚠ STRAPPING PIN (see Section 3)
IO15 ⚠ STRAPPING PIN (see Section 3)
IO8
IO7
IO6
VBUS (5V input from USB)

SIDE 2 (GND pin on RIGHT when USB faces down)
3V3 ← 3.3V regulated output (can source ~500mA max from internal regulator)
GND ← Common ground (connect to all GND pins on Side 1)
VSS ← Ground (same as GND; multiple GND pins for current distribution)
IO35 ← ADC-capable
IO34 ← ADC-capable
IO39 ← ADC-capable
IO36 ← ADC-capable
EN  ← Enable pin (active-HIGH when pulled to 3.3V; pulling LOW resets ESP32)
SENSOR_VP ← Analog input (rarely used)
SENSOR_VN ← Analog input (rarely used)
IO32
IO33
IO25
IO26
IO27
IO14 ⚠ STRAPPING PIN (see Section 3)
IO12 ⚠ STRAPPING PIN (see Section 3)
IO13
IO9
IO11
5V ← 5V power input (from USB or external 5V power supply)
GND ← Ground
```

### GPIO Grouping by Function

| Group | Pins | Notes |
|-------|------|-------|
| **UART0 (USB Debug Serial)** | TXD, RXD | **Reserved** for Serial Monitor; do NOT use for DFPlayer |
| **UART1 (Data Comm)** | GPIO17, GPIO16 | UART2 on ESP32; used for DFPlayer communication at 9600 baud |
| **UART2 (Available)** | GPIO2, GPIO4 | Can be used for additional serial devices (not used in Phase 1) |
| **ADC1** | GPIO35, GPIO34, GPIO39, GPIO36 | Analog inputs; 12-bit ADC, 0–4095 range mapped to 0–1.1V; **not suitable for 5V sensors** without voltage divider |
| **ADC2** | GPIO4 (conflicts w/ UART2 TX), GPIO12, GPIO13, GPIO14, GPIO27, GPIO25, GPIO26, GPIO32, GPIO33 | ADC2 disabled when WiFi active; **avoid if future WiFi planned** |
| **Strapping Pins** | GPIO0, GPIO2, GPIO4, GPIO5, GPIO12, GPIO13, GPIO14, GPIO15 | **Critical**: Read at boot; see Section 3 |
| **SPI (Not Used Phase 1)** | GPIO5 (CLK), GPIO18 (CLK), GPIO19 (MISO), GPIO23 (MOSI), GPIO14 (CS) | Reserved for future SD card or other SPI peripherals |
| **I²C (Not Used Phase 1)** | GPIO21 (SDA), GPIO22 (SCL) | Available for future OLED, sensors, etc. |

### Pin Selection Rules for New Peripherals

When adding a new GPIO-based sensor or device:

1. **Avoid strapping pins** (GPIO0, GPIO2, GPIO4, GPIO5, GPIO12, GPIO13, GPIO14, GPIO15) unless you verify boot behavior (see Section 3).
2. **Prefer "safe" pins**: GPIO19, GPIO21, GPIO22, GPIO23, GPIO25, GPIO26, GPIO27, GPIO32, GPIO33.
3. **Do NOT use UART0 pins** (TXD, RXD) — they're dedicated to USB serial output.
4. **If using ADC**, prefer GPIO35, GPIO34, GPIO39, GPIO36 (ADC1) over GPIO4, GPIO12–14 (ADC2, conflicts with WiFi).
5. **Document your choice** in inline code comments explaining why that pin was selected.

### Future Peripheral Pin Assignments (Phase 2–3)

**I²S Audio Codec (TTS/Streaming)**:
- WS (Word Select): GPIO5
- SCK (Bit Clock): GPIO17
- SD (Serial Data): GPIO22
- *Note*: GPIO17 currently used for DFPlayer UART; will need reassignment when codec replaces DFPlayer.

**I²S PDM Microphone (Voice Input)**:
- CLK (Clock): GPIO19
- DATA: GPIO13
- *Note*: Uses I²S interface; separate from audio codec pins to allow simultaneous mic input + speaker output.

**OV7670 Camera (Vision)**:
- Parallel data: GPIO4, GPIO8, GPIO34, GPIO35, GPIO36, GPIO37, GPIO38, GPIO39 (8-bit bus)
- VSYNC: GPIO25
- HREF: GPIO26
- PCLK: GPIO21
- SCCB SDA (I²C): GPIO27
- SCCB SCL (I²C): GPIO14
- *Note*: Many strapping pins reused; requires careful SPI/I²C bus design and boot validation.

When implementing these, reserve the pins in `#define` blocks at the top of `src/main.cpp` and document the configuration in `docs/wiring.md`.

---

## 2) Power Input: Mutual Exclusivity & Voltage Rails

### Critical Rule: Only ONE Power Input at a Time

The **ESP32-DevKitC has mutually exclusive power inputs**:

| Input | Voltage | Protection | Use Case | Notes |
|-------|---------|-----------|----------|-------|
| **USB (VBUS)** | 5V (from USB port) | Poly fuse | Primary development; unlimited power draw | Default power source when plugged into computer |
| **5V pin** | 5V (external) | None | Battery or bench supply | **Do NOT connect both USB and 5V pin simultaneously** |
| **3V3 pin** | 3.3V (regulated output) | Internal linear reg | Not a power input; outputs ~500mA max | Do NOT try to power ESP32 from 3V3; it's for powering sensors/modules |

### Why Mutual Exclusivity?

The ESP32-DevKitC uses a **schottky diode OR-ing circuit** on the 5V rail:
- Diode 1 (VBUS from USB) to 5V rail
- Diode 2 (external 5V pin) to 5V rail
- When both are connected, the one with **higher voltage wins** → causes reverse-current backfeed → damages lower-voltage source or USB hub.

### Power Budget & Current Capacity

| Rail | Max Current | Notes |
|------|-----------|-------|
| **3.3V rail** | ~500 mA | Internal linear regulator; shared between ESP32 core and all 3.3V sensors/modules |
| **5V rail** | ~2 A (USB) or unlimited (5V pin, depends on external supply) | Used to power DFPlayer module and future peripherals |
| **USB draw** | Limited by USB port (~500 mA) | Adequate for ESP32 + DFPlayer |

### Recommended Power Wiring (Phase 1)

```
USB (5V) ──┬─→ 5V rail (DFPlayer VCC)
           └─→ ESP32 internal regulator ──→ 3.3V rail (ESP32 core + internal circuits)

Common GND: Connect all GND pins (multiple pins reduce noise)
```

**Critical**: All three GND pins on the DevKitC must be tied to the same ground.

### Future Power Upgrade (Phase 2 — Battery Path)

When adding solar charge + 18650 battery, use an external 5V regulator:

```
18650 battery (nom. 3.7V, max 4.2V fully charged)
   │
   └─→ [5V Linear Regulator or Buck Converter] ──→ 5V pin (leave USB disconnected)
                                                   [DFPlayer VCC]
```

**Do NOT connect high-voltage sources to 3V3 pin** — the internal regulator cannot sink current.

---

## 3) Strapping Pins & Boot Behavior

### What Are Strapping Pins?

**Strapping pins** are GPIO pins that the ESP32 reads during **power-on or manual reset** to determine boot mode, flash pins, and chip mode. The logic levels on these pins (after a short delay) determine **initial configuration**:

| Pin | Boot Mode Setting | Safe Values | Avoid @ Boot |
|-----|-------------------|-------------|-------------|
| **GPIO0** | Normal boot (HIGH) vs. Download mode (LOW) | Keep floating or pull HIGH | Do NOT force LOW during power-on |
| **GPIO2** | Strapping (usually floating is OK) | Floating or HIGH | Pull LOW if it causes boot loops |
| **GPIO4** | Strapping (SPI0 pin config) | Floating or HIGH | Some versions sensitive; test after adding pull-ups |
| **GPIO5** | SDIO slave mode (usually floating) | Floating or HIGH | Rare conflict; usually safe |
| **GPIO12** | Flash voltage selection | Only relevant for < 1.8V; usually floating | Do NOT ground to 0V |
| **GPIO13** | JTAG mode selection | Floating is safe | Leave unconnected unless using JTAG programmer |
| **GPIO14** | SPI mode selection | Floating or HIGH | Usually safe |
| **GPIO15** | Debug output during boot | Pull-down preferred (some boards do this) | Some boards have pull-down; add external pull-down if causing issues |

### Risk Scenarios in This Project

**Current Phase 1 wiring**:
- **GPIO16/GPIO17** are used for DFPlayer UART (not strapping pins; no boot conflict).
- **GPIO0, GPIO2, GPIO12, GPIO13, GPIO14, GPIO15** are **not used** (safe; leave floating or connect high-impedance devices).

**If you add new sensors to strapping pins**, verify they don't force the pin LOW during power-on:
- ✓ Safe: Pull-down resistor to GND (sink current from floating signal).
- ✗ Risky: Pull-up resistor to 5V or forced logic-LOW during boot.

### Testing Strapping Pin Safety

If you connect a sensor to a strapping pin and see **intermittent boot failures or unexpected chip modes**:

1. **Watch the serial output** — if `Download mode detected` appears, you've likely forced GPIO0 LOW at boot.
2. **Check pull-up/pull-down**: Strapping pins should be floating or gently pulled HIGH during boot (ideally no pull-up stronger than 10kΩ).
3. **Experiment**: Temporarily disconnect the sensor from that pin and see if boot becomes reliable.

---

## 4) GPIO Voltage Levels & Input Tolerance

### GPIO Output Voltage (Sourced by ESP32)

- **Logic HIGH**: ~3.3V (native for internal logic levels).
- **Logic LOW**: ~0V (GND).
- **Max source current per pin**: ~12 mA.
- **Driving 5V loads directly**: **Do NOT do this** — it will damage the output driver.

### GPIO Input Voltage (Read by ESP32)

- **Safe input range**: 0V to 3.3V.
- **5V tolerance**: ESP32 GPIO inputs are **5V-tolerant** with a caveat:
  - Digital logic threshold is ~1.47V (anything > 1.47V reads as HIGH).
  - So 5V signals **will be correctly read as HIGH**, but the input pin is technically over-stressed.
  - Use a **1kΩ series resistor** or **voltage divider** to be safe.

### Common Voltage Scenarios in This Project

| Device | Output Voltage | ESP32 Pin | Safe? | Notes |
|--------|-----------------|-----------|-------|-------|
| **DFPlayer RX** | 3.3V (TX from ESP32) | DFPlayer RX input | ✓ Yes | ESP32's 3.3V output is adequate; DFPlayer tolerates 3.3V logic |
| **DFPlayer TX** | 3.3V (to ESP32 RX) | GPIO16 (ESP32 RX) | ✓ Yes | DFPlayer outputs 3.3V; safely read by ESP32 |
| **5V sensor** | 5V (future) | GPIO pin | ⚠ Marginal | 5V is technically out of spec; use voltage divider: 10kΩ to signal, 10kΩ to GND, read at midpoint (2.5V) |

### Wiring Best Practices to Prevent Input Damage

1. **Add 1kΩ series resistor for 5V logic inputs** (like PIR sensor):
   ```
   PIR output (5V) ──[1kΩ resistor]──→ GPIO4
   ```
   This limits input current even if voltage spikes above 3.3V.

2. **For analog inputs (ADC)**: Never expose to > 1.1V without external voltage divider.

3. **For digital inputs from 5V devices**: 1kΩ series + pull-down (if needed for boot safety).

---

## 5) ADC (Analog-to-Digital) Pins & Constraints

### ADC1 (Preferred for Analog Inputs)

**Pins**: GPIO35, GPIO34, GPIO39, GPIO36

- **Resolution**: 12-bit (0–4095 range)
- **Voltage range**: 0–1.1V (max safe input; higher voltages damage the ADC).
- **Typical use**: Measuring battery voltage, temperature sensors, light sensors.
- **Availability**: Always available; not disabled by WiFi or BLE.

**Voltage divider example** (if measuring 5V battery):

```
Battery (5V) ──[10kΩ]──┬──→ to ADC pin
                       └──[10kΩ]──→ GND

Result: ADC reads ~2.5V, which is out of range for ADC1.
Use higher-impedance resistors: [20kΩ] and [30kΩ] to get 1V at full 5V input.
```

### ADC2 (Conflicts with WiFi)

**Pins**: GPIO4 (conflicts), GPIO12, GPIO13, GPIO14, GPIO27, GPIO25, GPIO26, GPIO32, GPIO33

- **Resolution**: 12-bit (same as ADC1).
- **Availability**: **Disabled when WiFi is active** (blocks ADC2 reads to avoid interference).
- **Recommendation**: **Avoid ADC2 in future WiFi versions** (Phase 3+). Prefer ADC1.

### Phase 1 ADC Status

Current firmware does **not use ADC inputs**. PIR sensor is read as digital (HIGH/LOW), not analog. If you add a battery voltage monitor in Phase 2, use ADC1 pins (GPIO35, GPIO34, GPIO39, GPIO36).
Current firmware does **not use ADC inputs**. If you add a battery voltage monitor in Phase 2, use ADC1 pins (GPIO35, GPIO34, GPIO39, GPIO36).

---

## 6) Bootloader, Reset Behavior, & Brownout Detection

### Boot Sequence (Simplified)

1. **Power applied** → ESP32 internal POR (Power-On Reset) triggers.
2. **ROM bootloader reads strapping pins** (GPIO0, GPIO2, GPIO4, etc.) to determine mode.
   - If GPIO0 is HIGH: Normal boot (load firmware from flash).
   - If GPIO0 is LOW: Download mode (wait for firmware over UART0; often seen as USB errors).
3. **Load firmware** from flash into RAM.
4. **Execute `setup()`** (Arduino framework).
5. **Call `loop()`** repeatedly.

### Manual Reset (EN Pin)

| Action | Effect |
|--------|--------|
| Press **RESET button** (or pull EN pin LOW) | Immediately resets ESP32; runs boot sequence again |
| Release | Boots normally if GPIO0 is HIGH |

**Note**: The onboard RESET button is spring-loaded; briefly pressing it performs a full reset without entering download mode.

### Brownout Detection & Automatic Reset

The ESP32 includes a **brownout detector** that monitors the 3.3V power rail:

- **Threshold**: 2.8V (default; can be configured in firmware or bootloader).
- **If voltage drops below threshold**: Microcontroller automatically resets.
- **Why it matters**: Protects against data corruption if power briefly dips during operation.

### Brownout Scenarios (Phase 1)

**Risk**: If USB power is marginal or a high-current spike occurs:
1. DFPlayer draws ~100mA during audio playback.
2. 3.3V rail briefly dips below 2.8V.
3. ESP32 performs involuntary reset.
4. Firmware restarts; may appear as a "random crash."

**Mitigation**:
- Use a **USB power supply with adequate capacity** (~1A recommended for development; 500mA minimum).
- Add a **bulk capacitor** on 3.3V rail if you're using a weak USB hub (rarely necessary with standard boards).
- Avoid long USB cables (> 10 feet) that have voltage drop.

### Download Mode (Unintended)

**Scenario**: You press the USB upload button, but serial monitor shows:

```
ets Jun  8 2016 00:22:57 rst:0x10 (RTCWDT_SYS_RESET),boot mode:(0,0)

Waiting for download...
```

This means the bootloader is waiting for new firmware because GPIO0 was LOW during the reset.

**Cause**: Usually a hardware issue (USB adapter problem, weak pull-up on GPIO0) or the ROM bootloader circuit isn't working.

**Fix**:
1. Ensure USB cable is properly seated.
2. Try a different USB port.
3. Manually hold BOOT button while pressing RESET (not usually needed on DevKitC; indicates USB driver or hardware issue).
4. Update bootloader (rarely necessary).

---

## 7) Key Points for Agents

### Do's ✓
- ✓ Verify GPIO usage against the pin map before assigning new pins.
- ✓ Add 1kΩ series resistors on 5V logic inputs (like PIR sensors).
- ✓ Use ADC1 (GPIO35, GPIO34, GPIO39, GPIO36) for analog inputs; avoid ADC2 if WiFi is planned.
- ✓ Keep multiple GND pins connected to reduce noise and improve current distribution.
- ✓ Suggest voltage dividers for 5V analog sensors.
- ✓ Recommend the 3.3V rail is not used as a power source for high-current devices (>100mA).

### Don'ts ✗
- ✗ Don't assign new GPIO to strapping pins (GPIO0, GPIO2, GPIO4, GPIO5, GPIO12, GPIO13, GPIO14, GPIO15) without verifying boot behavior.
- ✗ Don't use UART0 pins (TXD, RXD) for custom serial devices (they're reserved for USB debug).
- ✗ Don't connect 5V logic directly to GPIO without a current-limiting resistor (risks damage to pin).
- ✗ Don't assume the 3V3 pin can source unlimited current (max ~500mA; shared with ESP32 core).
- ✗ Don't ignore brownout resets as random; they indicate power supply issues that need investigation.
- ✗ Don't hard-code GPIO numbers without comments explaining why that pin was chosen.

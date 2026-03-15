# Wiring Accuracy Checklist

Use this checklist while wiring from the generated diagram images.

## Pin Mapping Validation

- ESP32 GPIO17 (TX2) -> 1k resistor -> DFPlayer RX
- ESP32 GPIO16 (RX2) <- DFPlayer TX
- ESP32 5V (Vin) -> DFPlayer VCC
- ESP32 GND -> DFPlayer GND
- DFPlayer SPK_1 -> Speaker +
- DFPlayer SPK_2 -> Speaker -

## Safety and Sanity Checks

- Common ground is shared across ESP32 and DFPlayer.
- 1k resistor exists on TX2 to DFPlayer RX line.
- No 3V3 wire goes to DFPlayer VCC in this Phase 1 design.
- Do not power ESP32 from multiple input paths at once.
- Speaker is connected only to DFPlayer SPK_1 and SPK_2.

## Recommended Wiring Order

1. Wire all grounds first.
2. Wire 5V rail to DFPlayer.
3. Wire UART pair (GPIO17 -> R1 -> DF RX, DF TX -> GPIO16).
4. Wire speaker to SPK_1/SPK_2.

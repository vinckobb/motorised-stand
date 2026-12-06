# Hardware (KiCad)

Schematic of the Z-axis controller. Created for KiCad 7; KiCad 8 and 9 open it
and convert it on save.

| File | Content |
|------|---------|
| `motorised-stand.kicad_pro` | KiCad project, open this one |
| `motorised-stand.kicad_sch` | schematic (A3, one sheet) |
| `motorised_stand.kicad_sym` | project symbol library (modules: ESP32 DevKitC, BTT TMC2209, joystick, OLED, XL6009, LM1117, TCST sensors) |
| `sym-lib-table` | registers the project symbol library |
| `motorised-stand.pdf` | PDF export of the schematic |

The wiring matches [docs/wiring.md](../docs/wiring.md), plus the optional
TMC2209 UART (GPIO16 direct, GPIO17 through 1 kΩ to PDN_UART). With the UART
wired, set `DRIVER_UART_ENABLED` to `true` in `include/defaults.h`.

## Check before building a PCB

- ESP32 DevKitC 38-pin header order (symbol pins 1-19 = left header, 20-38 =
  right header, antenna up). Clone boards sometimes differ, and the row
  spacing differs between boards (22.86 / 24.13 / 25.4 mm).
- BTT TMC2209 V1.3: PDN_UART is assumed on signal header pin 4 (factory
  default), pin 5 not connected, pin 6 CLK. Compare with the silkscreen.
- TCST2103 / TCST2106 pin numbers (1 = A, 2 = K, 3 = C, 4 = E) are
  placeholders; the sensors are off-board and will connect through
  connectors on the PCB.
- Footprints are not assigned yet; this is done in the PCB stage.

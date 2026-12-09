# Touch display specification (DWIN CXSW043_02, T5L DGUS II)

Interface between the ESP32 firmware and the DGUS project of the touch
display. The screens themselves are designed in the "Obrazovky dotykového
displeja" canvas; this document fixes the page numbers, the VP (variable
pointer) addresses, the key codes and the settings stored in NVS.

Related: `docs/firmware-requirements.md` (behaviour), `docs/wiring.md`.

## 1. Hardware

| Display | ESP32 | Note |
|---|---|---|
| +5 V | +5 V | a few hundred mA with backlight |
| GND | GND | |
| RX | GPIO 21 (UART1 TX) | |
| TX | GPIO 22 (UART1 RX) | 3.3 V TTL |

- UART1, 115200 8N1. GPIO 16/17 (UART2) stay reserved for the optional
  TMC2209 UART. GPIO 21/22 are free because the OLED (I2C) is dropped.
- The display beeps itself on a touch if key sound is on (DGUS touch
  config); the firmware beeps through VP 0x00A0 for limits and errors.

## 2. Protocol rules

- Write: `5A A5 len 82 VP data…`, read: `5A A5 len 83 VP n`. The display
  answers a write with `5A A5 03 82 4F 4B` (ignored, no wait for it).
- All user VPs are 16-bit words, big-endian. 32-bit values take two words,
  high word first.
- **Touches**: every button is a DGUS *Return key code* control that writes
  its key code to the event VP **0x5000** with automatic upload. The display
  sends `5A A5 06 83 50 00 01 KK KK`. The firmware dispatches on the key code
  (section 5). The only other auto-uploaded VP is the travel speed slider.
- **Numbers are entered on the firmware keypad**, not with the DGUS built-in
  keyboard: the keypad keys send key codes and the firmware writes the edited
  string back. This keeps the keypad identical in both languages and lets the
  firmware check ranges.
- **Position values** are int32 in µm and shown by *Data variable* controls
  with 3 decimals (12345 → `12.345`).
- **Show/hide and selected states** use *Variable icon* controls (the VP value
  selects the icon). Nothing is hidden by moving controls.
- **Dynamic texts** (slot values, ranges, fault text) are *Text* controls with
  UTF-16BE encoding and a font that covers Latin Extended-A (Slovak
  diacritics). Static texts are part of the background images.
- **Refresh**: the status block (section 4.1) is written every 100 ms while
  the axis moves and every 500 ms otherwise, only the words that changed.
- **Dimming** is done by the firmware: after "dim after" seconds without a
  touch or joystick motion it writes the dimmed brightness to VP 0x0082. The
  first key code received while dimmed only restores the brightness and is
  otherwise ignored.

## 3. Pages

Language is a page offset: **SK = page number, EN = page number + 50**. The
selected language is stored in NVS; all page switches add the offset.

| Page | Screen | Canvas artboard |
|---|---|---|
| 0 | Start-up (logo, firmware version, "homing…" if enabled) | Start |
| 1 | Home | Main |
| 2 | Move | Pohyb |
| 3 | Positions | Pozicie |
| 4 | Settings | Nastavenia |
| 5 | Settings › Move | SetPohyb |
| 6 | Settings › Mechanics | SetMechanika |
| 7 | Settings › Homing | SetHoming |
| 8 | Settings › Driver | SetOvladac |
| 9 | Settings › Display | SetDisplej |
| 10 | Settings › Diagnostics | Diagnostika |
| 11 | Diagnostics › Backlash | Vola |
| 12 | Settings › System | System |
| 13 | Keypad – GO TO | Klavesnica |
| 14 | Move – while moving (STOP instead of GO TO) | PohybStop |
| 15 | Positions – while moving (STOP over the top row) | PozicieStop |
| 16 | Keypad – save to slot | KlavesnicaUloz |
| 17 | Keypad – setting value (name, unit, range, default) | KlavesnicaNast |
| 20 | Pop-up: homing in progress | PopHoming |
| 21 | Pop-up: limit switch | PopLimit |
| 22 | Pop-up: driver fault | PopChyba |
| 23 | Pop-up: not homed | PopBezNuly |
| 24 | Pop-up: save changes? | PopUlozit |
| 25 | Pop-up: factory reset? | PopReset |

Page rules:

- A move started from the Move page (step or GO TO) switches to page 14; a
  move started from the Positions page switches to page 15. When the move
  ends (target reached, STOP, limit) the firmware returns to page 2 / 3.
  Pages 2 and 14 (3 and 15) share the same background except for the STOP
  area, so the switch is not visible.
- Moves started from Home stay on Home (STOP is always there).
- Pop-ups are full pages with the previous screen dimmed in the background
  image. The firmware remembers the page underneath and returns to it.
- Leaving pages 5–12 towards a main tab with unsaved changes shows page 24.

## 4. VP map

### 4.1 Status block (firmware → display)

| VP | Type | Content |
|---|---|---|
| 0x1000 | int32 | Z absolute, µm |
| 0x1002 | int32 | Z relative (to REL = 0), µm |
| 0x1004 | int16 | speed, 0.01 mm/s, signed (+ = down) |
| 0x1005 | uint16 | speed bar icon 0..20 (10 = stopped, 0 = full up, 20 = full down) |
| 0x1006 | uint16 | travel gauge icon 0..40 (position within the travel) |
| 0x1007 | uint16 | flags: bit0 homed, bit1 UART ok, bit2 moving, bit3 top switch, bit4 bottom switch, bit5 driver fault, bit6 unsaved settings |
| 0x1008 | uint16 | motion mode 0 COARSE, 1 FINE, 2 MICRO (status bar chip, Home segments) |
| 0x1009 | uint16 | travel speed slider 0..100 % (written by the slider, auto upload; stored in NVS) |
| 0x100A | int32 | move target, µm (pages 14 / 15) |
| 0x100C | uint16 | move progress icon 0..20 |

Status bar per page: heading is in the background; `Z` value = 0x1000,
homed icon = bit0 of 0x1007, mode chip = 0x1008, UART chip = bit1.

### 4.2 Move page (2 / 14)

| VP | Type | Content |
|---|---|---|
| 0x1010 | uint16 | selected step 0..7 (0.005, 0.01, 0.05, 0.1, 0.5, 1, 5, 10 mm) |
| 0x1011 | uint16 | selected step in µm (label under the arrows) |
| 0x1012 | int32 | last GO TO target, µm |
| 0x1014 | uint16 | last GO TO type 0 ABS, 1 REL |

### 4.3 Keypad pages (13 / 16 / 17)

| VP | Type | Content |
|---|---|---|
| 0x1200 | text 12 B | edited value as typed (`-12.345`) |
| 0x1206 | uint16 | target type 0 ABS, 1 REL (pages 13, 16) |
| 0x1207 | uint16 | slot number 1..6 (page 16 title "save to P…") |
| 0x1208 | text 32 B | allowed range, e.g. `1.000 – 39.000` |
| 0x1218 | text 32 B | setting name (page 17) |
| 0x1228 | text 8 B | unit (page 17) |
| 0x122C | text 32 B | settings path, e.g. `Nastavenia › Pohyb` (page 17) |
| 0x123C | text 8 B | default value, e.g. `5.00` (page 17, "default" button) |

The keypad entry is limited to 9 characters and to the decimals of the
target (3 for positions). OK with a value outside the range beeps and keeps
the keypad open.

### 4.4 Positions page (3 / 15)

| VP | Type | Content |
|---|---|---|
| 0x1300 + 8·i | text 16 B | slot P(i+1), i = 0..5: `12.350 mm` or `prázdna` / `empty` |
| 0x1330 | uint16 | bit i = slot i is set (GO button active / grey) |
| 0x1340 | text 32 B | attachment change subtitle: `park hore · 1.000 mm` |
| 0x1350 | text 32 B | last position subtitle: `pred vypnutím · 14.820 mm` |

### 4.5 Settings pages (5–9)

Every setting has one VP at **0x2000 + index** (table in section 6). Numbers
are *Data variable* controls with the decimals from the table; options are
*Variable icon* controls showing the selected segment. A setting row that
does not apply (driver rows without UART) is greyed by a variable icon at
**0x2100 + index** (0 = normal, 1 = disabled).

### 4.6 Diagnostics (10), backlash (11), system (12)

| VP | Type | Content |
|---|---|---|
| 0x1400 | uint16 | input states: bit0 top switch, bit1 bottom switch, bit2 joystick button |
| 0x1401 | uint16 | driver state icon 0 OK, 1 fault, 2 not responding, 3 UART off |
| 0x1402 | uint16 | UART address |
| 0x1403 | uint16 | joystick raw X |
| 0x1404 | uint16 | joystick raw Y |
| 0x1405 | uint16 | joystick dot icon (position in the 118 px box, 0..15 × 0..15 → x + 16·y) |
| 0x1406 | uint16 | joystick centre X |
| 0x1407 | uint16 | joystick centre Y |
| 0x1408 | int32 | microsteps from zero |
| 0x140A | uint16 | main loop time, µs |
| 0x1410 | uint16 | backlash wizard step 0 prepare, 1 measure, 2 result |
| 0x1411 | uint16 | backlash measured so far, µm |
| 0x1420 | text 16 B | firmware version |
| 0x1428 | text 16 B | display firmware (from VP 0x000F) |
| 0x1430 | text 24 B | driver (`TMC2209 · UART`) |
| 0x143C | text 24 B | uptime (`3 h 12 min`) |
| 0x1448 | text 32 B | last homing (`OK pred 41 min`) |

### 4.7 Pop-ups (20–25)

| VP | Type | Content |
|---|---|---|
| 0x1500 | uint16 | homing step 1..3 and progress icon |
| 0x1501 | uint16 | limit switch 0 top, 1 bottom (heading icon) |
| 0x1508 | text 64 B | fault text (pop-up 22) |
| 0x1528 | uint16 | number of unsaved changes (pop-up 24) |
| 0x1529 | uint16 | slot number in the not-homed message (pop-up 23) |

## 5. Key codes (VP 0x5000)

| Code | Key |
|---|---|
| 0x0101–0x0104 | bottom tabs: Home, Move, Positions, Settings |
| 0x0105 | back arrow in the status bar |
| 0x0110 | STOP (Home, pages 14, 15) |
| 0x0111 | HOMING |
| 0x0112 | REL = 0 |
| 0x0113–0x0115 | mode COARSE / FINE / MICRO |
| 0x0120–0x0127 | step size 0..7 |
| 0x0128 / 0x0129 | step up / step down |
| 0x012A | open GO TO keypad |
| 0x0130 | attachment change |
| 0x0131 | last position |
| 0x0140–0x0145 | SAVE slot P1..P6 (opens page 16) |
| 0x0148–0x014D | GO slot P1..P6 |
| 0x0150–0x0159 | keypad 0..9 |
| 0x015A / 0x015B | keypad `.` / `±` |
| 0x015C / 0x015D | keypad backspace / C |
| 0x015E / 0x015F | keypad OK (GO TO: start the move; slot: save; setting: apply) / CANCEL |
| 0x0160 / 0x0161 | keypad ABS / REL |
| 0x0162 | keypad "current position" (page 16) / "default" (page 17) |
| 0x0170–0x0176 | settings tiles: Move, Mechanics, Homing, Driver, Display, Diagnostics, System |
| 0x0177 | settings tile Save |
| 0x0180 | calibrate joystick centre |
| 0x0181 / 0x0182 | test move ▲ 1 mm / ▼ 1 mm |
| 0x0183 | open backlash wizard |
| 0x0190–0x0194 | backlash: START, ▲ 0.005, IMAGE MOVED, REPEAT, SAVE |
| 0x01A0–0x01A3 | system: export, discard changes, restart, factory reset |
| 0x01B0 | pop-up OK / BACK |
| 0x01B1 | pop-up START HOMING |
| 0x01B2 | pop-up CANCEL |
| 0x01B3 | pop-up CONFIRM (driver fault) |
| 0x01B4 / 0x01B5 | pop-up SAVE / DISCARD (unsaved changes) |
| 0x01B6 | pop-up ERASE (factory reset) |
| 0x0200 + index | tap on a numeric setting → keypad page 17 |
| 0x0300 + 4·index + j | tap on segment j of an option setting |

## 6. Settings

Changed values apply at once; they are written to NVS only by Save (tile or
pop-up 24). NVS namespace `stand`. Scaled values are stored as shown in the
VP (integers).

| Idx | Page | Setting | Default | Range | VP unit / decimals | NVS key |
|---|---|---|---|---|---|---|
| 0 | Move | speed coarse | 5.00 mm/s | 0.10–10.00 | 0.01 mm/s, 2 | `v_coarse` |
| 1 | Move | accel. coarse | 10.0 mm/s² | 1.0–50.0 | 0.1, 1 | `a_coarse` |
| 2 | Move | speed fine | 0.80 mm/s | 0.05–5.00 | 0.01, 2 | `v_fine` |
| 3 | Move | accel. fine | 4.0 mm/s² | 0.5–50.0 | 0.1, 1 | `a_fine` |
| 4 | Move | speed micro | 0.10 mm/s | 0.01–1.00 | 0.01, 2 | `v_micro` |
| 5 | Move | accel. micro | 2.0 mm/s² | 0.5–50.0 | 0.1, 1 | `a_micro` |
| 6 | Move | deceleration | 20.0 mm/s² | 1.0–100.0 | 0.1, 1 | `decel` |
| 7 | Move | travel speed | 3.00 mm/s | 0.10–10.00 | 0.01, 2 | `v_travel` |
| 8 | Move | joystick dead zone (current firmware: 200 ADC counts ≈ 10 %) | 10 % | 0–30 | 1 % | `joy_dz` |
| 9 | Move | joystick curve | EXPO | LIN / EXPO | option | `joy_curve` |
| 10 | Move | motor direction | NORMAL | NORMAL / INVERT | option | `mot_inv` |
| 11 | Move | joystick direction | NORMAL | NORMAL / INVERT | option | `joy_inv` |
| 16 | Mechanics | steps per revolution | 200 | 200 / 400 | 1 | `steps_rev` |
| 17 | Mechanics | microsteps | 16 | 1, 2, 4 … 256 | 1 | `usteps` |
| 18 | Mechanics | leadscrew lead | 8.00 mm | 0.50–40.00 | 0.01 mm, 2 | `lead` |
| 19 | Mechanics | travel length | 40.0 mm | 5.0–500.0 | 0.1 mm, 1 | `travel` |
| 20 | Mechanics | switch margin | 1.00 mm | 0.00–10.00 | 0.01 mm, 2 | `margin` |
| 21 | Mechanics | positive Z | DOWN | DOWN / UP | option | `z_down` |
| 22 | Mechanics | leadscrew backlash | 0.080 mm | 0.000–1.000 | µm, 3 | `backlash` |
| 23 | Mechanics | backlash compensation | ON | OFF / ON | option | `bl_comp` |
| 24 | Mechanics | approach target | TOP | TOP / BOTTOM | option | `approach` |
| 32 | Homing | home at start-up | OFF | OFF / ON | option | `home_boot` |
| 33 | Homing | homing direction | UP | UP / DOWN | option | `home_dir` |
| 34 | Homing | fast speed | 4.00 mm/s | 0.50–10.00 | 0.01, 2 | `h_fast` |
| 35 | Homing | slow speed | 0.40 mm/s | 0.05–2.00 | 0.01, 2 | `h_slow` |
| 36 | Homing | acceleration | 10.0 mm/s² | 1.0–50.0 | 0.1, 1 | `h_acc` |
| 37 | Homing | back-off distance | 4.00 mm | margin + 0.5 – 20.00 | 0.01 mm, 2 | `h_backoff` |
| 38 | Homing | max. search travel | 60 mm | 10–1000 | 1 mm | `h_max` |
| 39 | Homing | after homing | STAY | STAY / LAST | option | `h_after` |
| 40 | Homing | attachment change position | 1.000 mm | 0 – travel | µm, 3 (int32 at 0x2040) | `park` |
| 48 | Driver | UART link | OFF | OFF / ON | option | `uart` |
| 49 | Driver | motor current | 800 mA | 100–1500 | 1 mA | `i_run` |
| 50 | Driver | hold current | 50 % | 0–100 | 1 % | `i_hold` |
| 51 | Driver | mode | STEALTH | STEALTH / SPREAD | option | `stealth` |
| 56 | Display | language | SK | SK / EN | option | `lang` |
| 57 | Display | brightness | 80 % | 10–100 | 1 % | `bright` |
| 58 | Display | key sound | ON | OFF / ON | option | `key_snd` |
| 59 | Display | dim after | 60 s | 0–3600 (0 = never) | 1 s | `dim_s` |
| 60 | Display | beep at limit | ON | OFF / ON | option | `lim_snd` |
| 61 | Display | dimmed brightness | 10 % | 0–100 | 1 % | `bright_dim` |

Index 40 is the only 32-bit setting; its VP is 0x2040–0x2041 (indexes 40 and
41 are used by it). Driver rows 49–51 are disabled (VP 0x2100 + index = 1)
while the UART link is off.

State stored outside the Settings save (written when it changes, at most once
per 2 s):

| Data | NVS key |
|---|---|
| slots P1–P6 (int32 µm, `INT32_MIN` = empty) | `slot0` … `slot5` |
| last position (when the axis stops after a move) | `last_pos` |
| travel speed slider % | `v_slider` |
| motion mode | `mode` |
| joystick centre X / Y | `joy_cx`, `joy_cy` |
| settings layout version (for migration) | `ver` |

The relative zero is not stored. Factory reset erases the whole namespace and
restarts.

## 7. Open items

- Confirm the connector pin order of the CXSW043_02 and that its TX idles at
  3.3 V.

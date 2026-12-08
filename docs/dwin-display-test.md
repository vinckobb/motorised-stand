# CR-6 SE touch display test (DWIN CXSW043_002)

Test of the Creality CR-6 SE display connected directly to the ESP32, to
decide between this display and the Ender 3 display (see branch
`claude/ender3-lcd-test`).

The display: DWIN CXSW043_002, 4.3", 480×272, T5L chip with DGUS II, touch.
It keeps its own user interface (the CR-6 `DWIN_SET` in its flash); the ESP32
only switches pages, sets variables and receives touches over UART.

## Wiring

| Display | ESP32 | Note |
|---------|-------|------|
| +5 V    | +5 V  | the screen with backlight draws a few hundred mA |
| GND     | GND   | |
| TX      | GPIO 16 (RX2) | |
| RX      | GPIO 17 (TX2) | |

The pin order on the display connector is not documented here yet: find +5 V
and GND first (multimeter, display unpowered). The UART of the T5L is 3.3 V
TTL; check that the display TX idles at about 3.3 V (not 5 V) before
connecting it to GPIO 16. If nothing answers, swap TX and RX.

## Flashing

```bash
pio run -e dwin_test -t upload
```

or `firmware/dwin_test.factory.bin` at offset 0x0. Open the serial monitor at
115200 baud.

## What to expect

- A beep at start, then `Display answers: UART works.`, the DGUS version and
  the current page.
- Every 3 s the next page of the CR-6 interface is shown (`a` stops it, `n` /
  `b` / `p <n>` switch by hand, the BOOT button = next page).
- Touching the screen prints `touch press x=… y=…`; buttons of the CR-6
  interface also print the VP address and value they send.
- `l <0..100>` sets the backlight, `z` beeps, `r` / `w` read and write any VP
  (hex), `x` dumps all received bytes.

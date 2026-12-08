# Wiring

Target board: ESP32 DevKit (ESP32-WROOM-32). Pin numbers are GPIO numbers and
match `include/board.h`. This document describes the current wiring, which the
default settings in `include/defaults.h` are made for.

Strapping pins (0, 2, 5, 12, 15) and flash pins (6–11) are left free on
purpose.

## Power

```
230 V AC --[12 V adapter]--+--------------------------- TMC2209 VM (100 µF at VM/GND)
                           |
                           +--[XL6009 module]-- +5 V --[LM1117 3.3 V]-- +3.3 V
                                                         10 µF in / 10 µF out
```

The +3.3 V rail supplies the ESP32 (3V3 pin), TMC2209 VIO, the joystick and the
optical endstops. The display runs from +5 V. All grounds are common.

- Check the XL6009 output with a multimeter before connecting the LM1117. The
  common XL6009 modules are boost-only (output ≥ input); a 5 V output from
  12 V needs a buck or buck-boost (SEPIC) version.
- When the ESP32 is also connected over USB, its own regulator drives the same
  3.3 V rail. This is fine for flashing and debugging.

## Stepper driver (TMC2209, standalone)

| TMC2209 pin     | Connect to       | Note |
|-----------------|------------------|------|
| VM              | 12 V             | 100 µF electrolytic directly at VM/GND |
| GND (power)     | 12 V GND         | |
| VIO             | +3.3 V           | logic supply |
| GND (logic)     | GND              | |
| EN              | GPIO 27          | active low, driven by firmware |
| STEP            | GPIO 26          | |
| DIR             | GPIO 25          | |
| MS1             | +3.3 V           | MS1 = MS2 = high → 16 microsteps |
| MS2             | +3.3 V           | |
| PDN_UART        | not connected    | standalone mode (`DRIVER_UART_ENABLED false`) |
| 1A/1B, 2A/2B    | motor coils      | |

In standalone mode:

- **Motor current is set with the VREF potentiometer** on the module. For
  modules with a 0.11 Ω sense resistor: I<sub>RMS</sub> ≈ 0.71 × V<sub>REF</sub>
  (e.g. 1.1 V ≈ 0.8 A). Measure V<sub>REF</sub> between the potentiometer and
  GND with VIO powered.
- Microstepping comes from MS1/MS2 and must match `STEPPER_MICROSTEPS` (16).
- StealthChop is active when SPREAD is open or at GND (module default).
- Driver faults (overheating, short circuit) are not detected by the firmware;
  the driver still protects itself and disables the outputs.

Never connect or disconnect the motor while VM is powered: this destroys the
driver.

### Optional: UART (current, fault monitoring)

Two wires enable control over UART; MS1/MS2 stay at +3.3 V (UART address 3,
`DRIVER_ADDRESS 3`):

| TMC2209 pin | Connect to                 |
|-------------|----------------------------|
| PDN_UART    | GPIO 16 directly (RX)      |
| PDN_UART    | GPIO 17 through **1 kΩ** (TX) |

Then set `DRIVER_UART_ENABLED` to `true`. The firmware sets the current
(`DRIVER_RUN_CURRENT_MA`, the potentiometer no longer has an effect),
microstepping and chopper mode, and shows driver faults on the display. On some
modules PDN_UART is not on the header by default (separate pin or solder
jumper).

## Joystick

| Joystick pin | Connect to | Note |
|--------------|------------|------|
| +3.3 V       | +3.3 V     | not 5 V: ADC inputs must stay below 3.3 V |
| GND          | GND        | |
| VRx          | GPIO 34    | motion axis (up/down) |
| VRy          | GPIO 35    | screen switching / relative zero (flick left/right) |
| SW           | GPIO 18    | internal pull-up, pressed = LOW |

The firmware assigns functions by GPIO, not by the joystick label: GPIO 34 is
the motion axis. Mount the joystick so that this axis points up/down. Do not
touch the joystick while powering on: its centre is measured at boot.

## Endstops (slotted optical sensors)

| Sensor             | Position | Pin           | Connect to |
|--------------------|----------|---------------|------------|
| TCST2106           | upper    | LED anode     | +3.3 V through 100 Ω |
|                    |          | LED cathode   | GND |
|                    |          | emitter       | GND |
|                    |          | collector     | GPIO 32 |
| TCST2103           | lower    | LED anode     | +3.3 V through 100 Ω |
|                    |          | LED cathode   | GND |
|                    |          | emitter       | GND |
|                    |          | collector     | GPIO 33 |

The internal pull-ups are used. A free slot reads LOW; a blocked slot reads
HIGH (triggered). This is fail-safe: a dead LED or a broken wire also reads
as triggered and blocks motion in that direction.

Normally-closed micro switches (COM to GND, NC to the GPIO) work without any
firmware change.

## Display (Ender 3 / 3 Pro display, EXP3)

The stock Ender 3 / 3 Pro display (board ENH12864Z-1: ST7920 128×64 LCD,
rotary encoder with push button, buzzer) is connected with the printer's
10-wire cable to the **EXP3** connector. EXP1 and EXP2 are not used.

| EXP3 pin | Signal          | Connect to | Note |
|----------|-----------------|------------|------|
| 1        | GND             | GND        | |
| 2        | +5 V            | +5 V (XL6009 output) | the ST7920 needs 5 V, not 3.3 V |
| 3        | LCD MOSI (expected) | GPIO 21 | order of pins 3/4/5 not verified yet: run the `lcd_test` firmware |
| 4        | LCD CS (expected)   | GPIO 22 | active high |
| 5        | LCD SCK (expected)  | GPIO 23 | |
| 6        | encoder A       | GPIO 16    | internal pull-up |
| 7        | –               | –          | not connected |
| 8        | encoder B       | GPIO 17    | internal pull-up |
| 9        | encoder button  | GPIO 5     | internal pull-up, pressed = LOW |
| 10       | buzzer          | GPIO 19    | drives transistor Q1 on the display board |

- Before connecting, check with a multimeter (display unpowered) that EXP3
  pins 6, 8 and 9 have no pull-up to +5 V (no ~10 kΩ to pin 2). A pull-up to
  5 V would put 5 V on the ESP32 inputs.
- The ST7920 runs at 5 V and the ESP32 drives it with 3.3 V. This usually
  works (the board has 330 Ω series resistors on the lines), but is below the
  ST7920's input-high level. If the picture is unreliable, put a 74AHCT125
  (3.3 V in, 5 V out) in the SCK, MOSI and CS lines.
- GPIO 16/17 are taken by the encoder, so the optional TMC2209 UART needs
  other pins while this display is connected.

### Display test firmware

```bash
pio run -e lcd_test -t upload
```

The test tries the six possible orders of SCK / MOSI / CS on EXP3 pins 3–5,
3 s each. When the display shows a picture, press the encoder button: the
order is stored and shown (`EXP3 3:… 4:… 5:…`, also on the serial monitor).
If it differs from the table above, swap the wires so the main firmware
works. The function test then shows the encoder (count and dial), the encoder
button (beeps), the joystick, the joystick button (switches test patterns) and
the endstops. Hold the encoder button for 2 s to search again. The motor
driver stays disabled during the test.

The last page of the joystick-button cycle is **SPI TAKT**: the encoder
changes the ST7920 clock at run time (stored in NVS). A scattered or shifting
picture means bytes are lost: lower the clock until the fine pattern at the
edges is clean, then put the value into `DISPLAY_SPI_CLOCK` in
`include/defaults.h` (default 200 kHz). If even low clocks are not clean, the
problem is the signal: shorter cable, a good GND, or a 74AHCT125 level
shifter.

## First power-up checklist

1. Set V<sub>REF</sub> on the driver to a safe value for your motor (start
   around 0.7 V ≈ 0.5 A) and set `DEBUG` to `true` in `include/defaults.h`.
2. Flash and open the serial monitor. Expected:
   `Driver: TMC2209 standalone (UART disabled, 16 microsteps from MS1/MS2, current from VREF)`.
3. Block each endstop slot by hand and check `top=` / `bottom=` in the status
   line. Both must read `0` when the slot is free.
4. Move the joystick slightly up. The axis must move up. If it moves down,
   set `STEPPER_INVERT_DIRECTION` to `true`.
5. Long-press the joystick button to home. Any press cancels homing.
6. Increase V<sub>REF</sub> only as much as needed to move the load reliably.

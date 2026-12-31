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

The +3.3 V rail supplies the ESP32 (3V3 pin), TMC2209 VIO, the joystick and
the optical endstops. The touch display needs its own 5 V supply (see below).
All grounds are common.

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

Then set Settings › Driver › UART link to ON. The firmware sets the current
(setting "motor current", the potentiometer no longer has an effect),
microstepping and chopper mode, and shows driver faults on the display. On some
modules PDN_UART is not on the header by default (separate pin or solder
jumper).

## Joystick

| Joystick pin | Connect to | Note |
|--------------|------------|------|
| +3.3 V       | +3.3 V     | not 5 V: ADC inputs must stay below 3.3 V |
| GND          | GND        | |
| VRx          | GPIO 34    | motion axis (up/down) |
| VRy          | GPIO 35    | shown in Diagnostics only |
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

## Touch display (DWIN T5L, CR-6 SE)

| Display pin | Connect to | Note |
|-------------|------------|------|
| +5 V        | separate 5 V supply, ≥ 1 A | the ESP32 5 V pin is not enough: the display restarts while it is flashed |
| GND         | GND        | common with the ESP32 |
| RX          | GPIO 21 (UART1 TX) | |
| TX          | GPIO 22 (UART1 RX) | 3.3 V TTL |

115200 8N1. The screens are flashed from an SD card (`display/README.md`);
the interface is described in `docs/display-spec.md`.

## First power-up checklist

1. Set V<sub>REF</sub> on the driver to a safe value for your motor (start
   around 0.7 V ≈ 0.5 A) and set `DEBUG` to `true` in `include/defaults.h`.
2. Flash and open the serial monitor. Expected:
   `Driver: TMC2209 standalone (UART link off, ...)` and `Display: online`.
3. Block each endstop slot by hand and check Settings › Diagnostics (or
   `top=` / `bottom=` in the status line). Both must read free when the slot
   is free.
4. Move the joystick slightly up. The axis must move up. If it moves down,
   set Settings › Move › Motor direction to INVERT.
5. Long-press the joystick button to home. Any press cancels homing.
6. Increase V<sub>REF</sub> only as much as needed to move the load reliably.

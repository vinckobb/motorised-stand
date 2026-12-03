# Wiring

Target board: ESP32 DevKit (ESP32-WROOM-32). Pin numbers are GPIO numbers and
match `include/board.h`.

Strapping pins (0, 2, 5, 12, 15) and flash pins (6–11) are left free on
purpose. GPIO 16/17 do not exist on WROVER modules (they are used by PSRAM);
use a WROOM-based board.

## Overview

```
                      +------------------+
   12-24 V PSU  ------| VM          A1/A2|---- motor coil A
   PSU GND      ------| GND         B1/B2|---- motor coil B
                      |                  |
   ESP32 3V3    ------| VIO   TMC2209    |
   ESP32 GND    ------| GND              |
   GPIO 27      ------| EN               |
   GPIO 26      ------| STEP             |
   GPIO 25      ------| DIR              |
   GND          ------| MS1              |
   GND          ------| MS2              |
                      |                  |
   GPIO 16 -----------+-----------------| PDN_UART
   GPIO 17 ---[1k]----+                  |
                      +------------------+
```

## Stepper driver (TMC2209)

| TMC2209 pin    | Connect to                      | Note |
|----------------|---------------------------------|------|
| VM             | 12–24 V supply +                | 100 µF (≥ 35 V) electrolytic directly at VM/GND |
| GND (power)    | supply GND                      | |
| VIO / VDD      | ESP32 3V3                       | logic supply |
| GND (logic)    | ESP32 GND                       | **all grounds must be common** |
| EN             | GPIO 27                         | active low, driven by firmware |
| STEP           | GPIO 26                         | |
| DIR            | GPIO 25                         | |
| MS1            | GND                             | UART address bit 0 → address 0 |
| MS2            | GND                             | UART address bit 1 → address 0 |
| PDN_UART       | GPIO 16 directly                | UART RX |
| PDN_UART       | GPIO 17 through **1 kΩ**        | UART TX, the resistor is required |
| SPREAD / CLK / DIAG / INDEX | not connected      | chopper mode is set over UART |
| A1, A2 / B1, B2 | motor coils                    | find coil pairs with a multimeter (a pair has a few Ω) |

Notes:

- On some modules the PDN_UART signal is not on the header by default. It is
  either on a separate pin on top of the module or needs a solder jumper.
  Check the module documentation (e.g. BigTreeTech TMC2209 V1.2/V1.3, FYSETC).
- The current potentiometer (VREF) has no effect: the firmware sets the
  current over UART (`DRIVER_RUN_CURRENT_MA`).
- The driver only answers on UART when VM is powered. The firmware keeps
  retrying, so the order in which ESP32 and motor power are switched on does
  not matter.
- Never connect or disconnect the motor while VM is powered: this destroys the
  driver.
- Breadboard contacts are not meant for motor current. Wire VM, GND and the
  motor directly to the driver module (screw terminal or soldered wires) and
  only use the breadboard for logic signals.

## Joystick (analog, with push button)

| Joystick pin | Connect to   | Note |
|--------------|--------------|------|
| +5V / VCC    | ESP32 **3V3** | not 5 V: the ESP32 ADC input must stay below 3.3 V |
| GND          | ESP32 GND    | |
| VRx          | GPIO 35      | ADC1, input only |
| VRy          | GPIO 34      | ADC1, input only |
| SW           | GPIO 18      | internal pull-up, pressed = LOW |

Do not touch the joystick while powering on: its centre is measured at boot.

## Endstops (normally closed)

Use the **NC** contact of the micro switches:

| Switch | Contact | Connect to |
|--------|---------|------------|
| upper  | COM     | GND        |
| upper  | NC      | GPIO 32    |
| lower  | COM     | GND        |
| lower  | NC      | GPIO 33    |

With NC wiring a pressed switch **or a broken wire** reads as triggered and
blocks motion in that direction. The internal pull-ups are used. For longer
cables, add a 100 nF capacitor from each input to GND close to the ESP32.

## Display (128×64 I²C OLED)

| OLED pin | Connect to | Note |
|----------|------------|------|
| VCC      | ESP32 3V3  | |
| GND      | ESP32 GND  | |
| SDA      | GPIO 21    | |
| SCL      | GPIO 22    | |

- SSD1306 (typical 0.96") is the default. For an SH1106 module (typical 1.3"),
  set `DISPLAY_CONTROLLER_SH1106` to `true` in `include/defaults.h`.
- The module must use I²C address 0x3C (the default on almost all modules).
- The pull-up resistors on the module are sufficient; no extra parts needed.

## First power-up checklist

1. Set the current in `include/defaults.h` (`DRIVER_RUN_CURRENT_MA`) to a
   safe value for your motor, and set `DEBUG` to `true`.
2. Flash with motor power **off** and open the serial monitor. Expected:
   `Driver: TMC2209 not responding ..., retrying`.
3. Switch motor power on. Expected:
   `Driver: TMC2209 configured (800 mA, 16 microsteps, StealthChop)`.
   If it does not appear, check the PDN_UART wiring, the 1 kΩ resistor, and
   MS1/MS2 to GND.
4. Press each endstop by hand and check `top=` / `bottom=` in the status line.
   Both must read `0` when released.
5. Move the joystick slightly up. The axis must move up. If it moves down,
   set `STEPPER_INVERT_DIRECTION` to `true`.
6. Long-press the joystick button to home. Any press cancels homing.
7. Increase the current only as much as needed to move the load reliably.

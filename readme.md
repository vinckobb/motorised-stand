# Motorised Microscope Z-Axis Controller

## ESP32 Firmware (PlatformIO / Arduino)

Firmware for an ESP32-based motorised Z-axis controller using a NEMA17 stepper motor driven by a TMC2209 driver.

The system provides precise manual control of a single Z-axis using a joystick, limit switches, and a 4.3" DWIN T5L touch display (from a Creality CR-6 SE).

Built with PlatformIO (pioarduino platform, Arduino framework). Step pulses are generated in hardware by [FastAccelStepper](https://github.com/gin66/FastAccelStepper), so motion stays smooth regardless of what the main loop is doing.

The microscope camera (MaAnt XJ-03) and the 7" HDMI touch display only carry the video image; they cannot drive the motor, so the ESP32 remains the motion controller.

## Overview

This firmware controls a single stepper-driven Z-axis with:

- Smooth manual motion control
- Speed proportional to joystick deflection
- Acceleration and deceleration ramping (in steps/s², hardware step generation)
- Three motion modes COARSE / FINE / MICRO (touch display or short press of the joystick button)
- Steps, GO TO a typed position, six stored positions, attachment change and last position, with backlash compensation
- End stop protection
- Two-pass homing to an end stop, soft limits after homing
- TMC2209 in standalone mode (current from VREF pot, 16 microsteps from MS1/MS2); optional UART mode with current control and fault monitoring (setting Driver › UART link)
- Real-time position tracking (in steps, 0 = homing switch)
- Touch display: home, move, positions, settings, diagnostics, backlash wizard, pop-ups; all settings stored in NVS

## Hardware Configuration

### Microcontroller

- ESP32

### Motor System

- Stepper motor: NEMA17
- Driver: TMC2209, standalone (optionally configured over single-wire UART)
- Single axis (Z-axis only)

See [docs/wiring.md](docs/wiring.md) for the complete wiring and a first power-up checklist.

### Inputs

- Analog joystick (Y-axis for motion, X and Y axes for menu navigation)
- Top end stop
- Bottom end stop

End stops are slotted optical sensors (TCST2103/TCST2106, phototransistor to GND) or normally-closed switches to GND. A blocked slot, an open switch or a broken wire reads as "triggered" and blocks motion.

### Display

- DWIN T5L touch display, 480×272, UART (TX GPIO 16, RX GPIO 17), own 5 V supply
- Screens and the VP / key code interface: [docs/display-spec.md](docs/display-spec.md); the DWIN_SET to flash: [display/README.md](display/README.md)

## Features

- Manual Z-axis movement via joystick
- Adjustable speed based on joystick position
- Speeds, accelerations, mechanics, homing, driver and display options are settings on the touch display
- Homing routine using end stop (long press of the joystick button)
- Soft limits after homing (decelerates before reaching the switch)
- With UART enabled: motor current, microstepping and chopper mode set by firmware, driver over-temperature / short-circuit detection, automatic re-configuration after a driver reset
- Hard stop on limit trigger
- Position tracking in steps
- Touch display with the position in mm (absolute and relative), speed, mode, homing, limits and faults
- Settings stored in ESP32 NVS (Save tile in Settings); stored positions, last position, slider, mode and joystick centre are kept automatically

## System Behavior

### Manual Control

- Joystick up → move axis up
- Joystick down → move axis down
- Speed proportional to joystick deflection
- Movement stops when joystick returns to neutral
- Short press of the joystick button switches the mode COARSE → FINE → MICRO
- Long press starts homing
- Moving the joystick stops a running positioning move and takes over
- After power-on the joystick works only once it has rested in the centre, so a held or faulty joystick cannot start the axis
- Joystick centre is measured at boot (do not touch the joystick while powering on); "calibrate centre" in Diagnostics stores it

### Limit Handling

- Motion blocked when end stop is active in corresponding direction
- Immediate stop if limit is triggered during motion (checked on every loop iteration)
- Release of an end stop is debounced before motion is allowed again
- An end stop hit outside homing clears the zero (steps may have been lost) and shows the limit pop-up

### Homing

- HOMING on the Home page or a long press of the joystick button; CANCEL or any button press cancels it
- Direction, speeds, back-off and maximum search travel are settings (default: upper end stop, away from the sample); optional homing at start-up
- Fast approach → back off → slow approach → position 0 → back off to the park point
- Fails safely if the switch is not reached within the maximum search travel, if the opposite end stop triggers, or if the switch does not release
- After homing, soft limits keep the axis between "switch margin" and "travel length" from the switch

### Driver Faults

- Driver status is read every `DRIVER_CHECK_INTERVAL_MS`
- Over-temperature shutdown or a short circuit disables the motor and enters the fault state (pop-up)
- CONFIRM on the pop-up (or a long press) clears the fault
- If the driver loses its configuration (motor power interrupted) it is configured again automatically

## Software Architecture

The firmware is structured into modular components:

### Motion Controller (`lib/motion`)

- Hardware step generation (FastAccelStepper)
- Acceleration profile
- Position tracking
- End stop hard stop and soft limits

### Stepper Driver (`lib/driver`)

- TMC2209 UART configuration (TMCStepper)
- Status monitoring and fault detection

### Homing (`lib/homing`)

- Homing sequence

### Input Manager

- ADC sampling
- Joystick filtering
- Deadzone handling
- Speed calculation

### End Stop Manager

- State monitoring
- Debouncing
- Safety enforcement

### Settings (`lib/settings`)

- Setting table (defaults, ranges, NVS keys), save / discard / export / factory reset
- Stored positions and other state, written at most every 2 s

### Touch display (`lib/dwin`, `lib/system/TouchUi`)

- `DwinLink`: DGUS II frames over UART, a shadow copy of the VPs so only changed words are sent, keep-alive and resend after a display restart; never blocks the loop
- `TouchUi`: pages, key codes, firmware keypad, pop-ups, settings pages, diagnostics, backlash wizard, dimming

### System State (`lib/system`)

- Manual (idle / moving)
- Homing
- Fault

## Development Environment

- [PlatformIO](https://platformio.org/) (VS Code extension or CLI)
- Platform: pioarduino `55.03.x` (Arduino core 3.3 / ESP-IDF 5.5). It is pinned on purpose: FastAccelStepper does not build with Arduino core 4.x yet.

## Build & Flash

```bash
pio run
```

```bash
pio run -t upload
```

```bash
pio device monitor
```

## Project Configuration

- Pin assignment: `include/board.h` (wiring: [docs/wiring.md](docs/wiring.md))
- Everything the user may change (speeds, mechanics, homing, driver, display) is a setting on the touch display, stored in NVS; the table with defaults and ranges is in [docs/display-spec.md](docs/display-spec.md), section 6
- Fixed hardware parameters (driver address and sense resistor, joystick ADC range, end stop level, timing): `include/defaults.h`
- Set `DEBUG` to `true` in `include/defaults.h` to print position, speed and end stop state over serial.

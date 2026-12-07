# Motorised Microscope Z-Axis Controller

## ESP32 Firmware (PlatformIO / Arduino)

Firmware for an ESP32-based motorised Z-axis controller using a NEMA17 stepper motor driven by a TMC2209 driver.

The system provides precise manual control of a single Z-axis using a joystick, limit switches, and the 128×64 ST7920 LCD of an Ender 3 printer display (EXP3).

Built with PlatformIO (pioarduino platform, Arduino framework). Step pulses are generated in hardware by [FastAccelStepper](https://github.com/gin66/FastAccelStepper), so motion stays smooth regardless of what the main loop is doing.

The microscope camera (MaAnt XJ-03) and the 7" HDMI touch display only carry the video image; they cannot drive the motor, so the ESP32 remains the motion controller.

## Overview

This firmware controls a single stepper-driven Z-axis with:

- Smooth manual motion control
- Speed proportional to joystick deflection
- Acceleration and deceleration ramping (in steps/s², hardware step generation)
- Coarse / precise speed mode (short press of the joystick button)
- End stop protection
- Two-pass homing to an end stop, soft limits after homing
- TMC2209 in standalone mode (current from VREF pot, 16 microsteps from MS1/MS2); optional UART mode with current control and fault monitoring (`DRIVER_UART_ENABLED`)
- Real-time position tracking (in steps, 0 = homing switch)
- 128×64 LCD status display (Ender 3 display) with three main screens and status screens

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

- Ender 3 / 3 Pro display (ST7920 128×64 LCD, encoder, buzzer) on EXP3
- SPI (hardware SPI on GPIO 21/22/23), test firmware: `pio run -e lcd_test -t upload`

## Features

- Manual Z-axis movement via joystick
- Adjustable speed based on joystick position
- Configurable acceleration and deceleration (`include/defaults.h`)
- Homing routine using end stop (long press of the joystick button)
- Soft limits after homing (decelerates before reaching the switch)
- With UART enabled: motor current, microstepping and chopper mode set by firmware, driver over-temperature / short-circuit detection, automatic re-configuration after a driver reset
- Hard stop on limit trigger
- Position tracking in steps
- LCD status display (position in mm, speed, mode, homing, limits, faults)
- Configuration stored in ESP32 NVS **[Not implemented yet!]**

## System Behavior

### Manual Control

- Joystick up → move axis up
- Joystick down → move axis down
- Speed proportional to joystick deflection
- Movement stops when joystick returns to neutral
- Short press of the joystick button toggles coarse / precise mode
- Long press starts homing
- Flick the joystick right to switch the main screen (number → travel gauge → relative)
- On the relative screen, flick the joystick left to set the relative zero
- Joystick centre is measured at boot (do not touch the joystick while powering on)

### Limit Handling

- Motion blocked when end stop is active in corresponding direction
- Immediate stop if limit is triggered during motion (checked on every loop iteration)
- Release of an end stop is debounced before motion is allowed again

### Homing

- Long press of the joystick button starts homing, any press cancels it
- Direction set by `HOMING_TOWARDS_TOP` (default: upper end stop, away from the sample)
- Fast approach → back off → slow approach → position 0 → park `HOMING_BACKOFF_STEPS` away from the switch
- Fails safely if the switch is not reached within `HOMING_MAX_TRAVEL_STEPS`, if the opposite end stop triggers, or if the switch does not release
- After homing, soft limits stop the axis `SOFT_LIMIT_HOME_MARGIN_STEPS` before the switch; `SOFT_LIMIT_TRAVEL_STEPS` optionally limits the other end

### Driver Faults

- Driver status is read every `DRIVER_CHECK_INTERVAL_MS`
- Over-temperature shutdown or a short circuit disables the motor and enters the fault state
- Long press clears the fault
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

### Display (`lib/display`)

- U8g2 rendering in its own FreeRTOS task on core 0, so SPI transfers never delay the motion loop
- Redraws only when the shown values change (max. 10 frames/s)
- Screens: number, travel gauge, relative (main); boot, driver offline, homing, limit, fault, homing failed (status)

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
- Driver current, microstepping, speeds, homing, soft limits, joystick and end stop settings: `include/defaults.h`
- Speeds and distances are in microsteps; `FULL_STEPS(x)` converts from full steps
- Millimetre display: set `MOTOR_FULL_STEPS_PER_REV` and `LEADSCREW_LEAD_MM` (default: 200 steps, T8 leadscrew with 8 mm lead) and `DISPLAY_TRAVEL_MM` for the travel gauge
- Set `DEBUG` to `true` in `include/defaults.h` to print position, speed and end stop state over serial.

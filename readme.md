# Motorised Microscope Z-Axis Controller

## ESP32 Firmware (PlatformIO / Arduino)

Firmware for an ESP32-based motorised Z-axis controller using a NEMA17 stepper motor driven by a TMC2209 driver.

The system provides precise manual control of a single Z-axis using a joystick, limit switches, and a 128×64 I2C OLED display.

Built with PlatformIO (pioarduino platform, Arduino framework). Step pulses are generated in hardware by [FastAccelStepper](https://github.com/gin66/FastAccelStepper), so motion stays smooth regardless of what the main loop is doing.

The microscope camera (MaAnt XJ-03) and the 7" HDMI touch display only carry the video image; they cannot drive the motor, so the ESP32 remains the motion controller.

## Overview

This firmware controls a single stepper-driven Z-axis with:

- Smooth manual motion control
- Speed proportional to joystick deflection
- Acceleration and deceleration ramping (in steps/s², hardware step generation)
- Coarse / precise speed mode (short press of the joystick button)
- End stop protection
- Homing routine **[Not implemented yet!]**
- Real-time position tracking (in steps, relative to power-on until homing exists)
- On-device configuration via OLED interface **[Not implemented yet!]**

## Hardware Configuration

### Microcontroller

- ESP32

### Motor System

- Stepper motor: NEMA17
- Driver: TMC2209 (UART controlled)
- Single axis (Z-axis only)

### Inputs

- Analog joystick (Y-axis for motion, X and Y axes for menu navigation)
- Top end stop
- Bottom end stop

End stops are expected to be normally-closed switches to GND. An open switch or a broken wire reads as "triggered" and blocks motion.

### Display

- 128×64 OLED
- I2C interface

## Features

- Manual Z-axis movement via joystick
- Adjustable speed based on joystick position
- Configurable acceleration and deceleration (`include/defaults.h`)
- Homing routine using end stop **[Not implemented yet!]**
- Hard stop on limit trigger
- Position tracking in steps
- OLED status display **[Not implemented yet!]**
- Configuration stored in ESP32 NVS **[Not implemented yet!]**

## System Behavior

### Manual Control

- Joystick up → move axis up
- Joystick down → move axis down
- Speed proportional to joystick deflection
- Movement stops when joystick returns to neutral
- Short press of the joystick button toggles coarse / precise mode
- Long press is reserved for homing
- Joystick centre is measured at boot (do not touch the joystick while powering on)

### Limit Handling

- Motion blocked when end stop is active in corresponding direction
- Immediate stop if limit is triggered during motion (checked on every loop iteration)
- Release of an end stop is debounced before motion is allowed again

### Homing

- Controlled movement toward configured end stop
- Position counter reset after homing
- Optional soft limits enforced after homing

## Software Architecture

The firmware is structured into modular components:

### Motor Controller

- Step generation
- Acceleration profile
- Position tracking
- TMC2209 configuration

### Input Manager

- ADC sampling
- Joystick filtering
- Deadzone handling
- Speed calculation

### End Stop Manager

- State monitoring
- Debouncing
- Safety enforcement

### Display Manager

- OLED rendering
- Status display
- Configuration menu

### System State

- Boot
- Idle
- Manual move
- Homing
- Menu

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

- Pin assignment: `include/board.h`
- Speeds, accelerations, joystick and end stop settings: `include/defaults.h`
- Set `DEBUG` to `true` in `include/defaults.h` to print position, speed and end stop state over serial.

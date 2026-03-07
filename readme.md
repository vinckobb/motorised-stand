# Motorised Microscope Z-Axis Controller

## ESP32 Firmware (ESP-IDF)

Firmware for an ESP32-based motorised Z-axis controller using a NEMA17 stepper motor driven by a TMC2209 driver.

The system provides precise manual control of a single Z-axis using a joystick, limit switches, and a 128×64 I2C OLED display.

Built with ESP-IDF.

## Overview

This firmware controls a single stepper-driven Z-axis with:

- Smooth manual motion control **[Not implemented yet!]**
- Speed proportional to joystick deflection **[Not implemented yet!]**
- Acceleration and deceleration ramping **[Not implemented yet!]**
- End stop protection **[Not implemented yet!]**
- Homing routine **[Not implemented yet!]**
- Real-time position tracking **[Not implemented yet!]**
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

### Display

- 128×64 OLED
- I2C interface

## Features

- Manual Z-axis movement via joystick **[Not implemented yet!]**
- Adjustable speed based on joystick position **[Not implemented yet!]**
- Configurable acceleration **[Not implemented yet!]**
- Homing routine using end stop **[Not implemented yet!]**
- Hard stop on limit trigger **[Not implemented yet!]**
- Position tracking in steps **[Not implemented yet!]**
- OLED status display **[Not implemented yet!]**
- Configuration stored in ESP32 NVS **[Not implemented yet!]**

## System Behavior

### Manual Control

- Joystick up → move axis up
- Joystick down → move axis down
- Speed proportional to joystick deflection
- Movement stops when joystick returns to neutral

### Limit Handling

- Motion blocked when end stop is active in corresponding direction
- Immediate stop if limit is triggered during motion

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

- ESP-IDF (v5.x recommended)
- Visual Studio Code
- ESP-IDF VS Code Extension
- Compatible ESP32 development board

## Build & Flash (VS Code)

This project is intended to be built using the ESP-IDF extension for VS Code.

### 1) Open Project

- Open the project folder in VS Code
- Ensure ESP-IDF extension is installed
- Select the correct ESP-IDF version (if prompted)

### 2) Select Target

Use Command Palette:

`ESP-IDF: Set Espressif Device Target`

Select:

`esp32`

### 3) Configure Project (Optional)

Use:

`ESP-IDF: SDK Configuration Editor`

This opens `menuconfig` in GUI form.

### 4) Build

Use one of:

- Status bar → Build
- Command Palette → `ESP-IDF: Build your project`

### 5) Flash

- Connect ESP32 via USB
- Select correct serial port
- Click Flash in status bar

Or use:

`ESP-IDF: Flash your project`

### 6) Monitor

- Click Monitor in status bar

Or use:

`ESP-IDF: Monitor your device`

## Project Configuration

Runtime configuration parameters are stored in ESP32 NVS.

SDK configuration options are available via:

- `menuconfig` (through VS Code SDK Configuration Editor)
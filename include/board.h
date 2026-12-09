#pragma once

/* Pin assignment for an ESP32 DevKit (ESP32-WROOM-32). See docs/wiring.md.
 *
 * Strapping pins (0, 2, 5, 12, 15) and flash pins (6-11) are intentionally
 * left unused. GPIO 16/17 are not available on WROVER modules (PSRAM). */

/* Joystick (ADC1 only - ADC2 cannot be used together with WiFi) */
#define PIN_JOYSTICK_X          35
#define PIN_JOYSTICK_Y          34
#define PIN_JOYSTICK_BUTTON     18

/* Stepper Driver (TMC2209) */
#define PIN_STEPPER_STEP        26
#define PIN_STEPPER_DIR         25
#define PIN_STEPPER_ENABLE      27

/* TMC2209 single-wire UART (UART2), only used with DRIVER_UART_ENABLED.
 * RX connects directly to PDN_UART, TX connects to PDN_UART through 1 kOhm */
#define PIN_DRIVER_UART_RX      16
#define PIN_DRIVER_UART_TX      17

/* Endstops (fail-safe: HIGH = triggered). Slotted optical sensors with the
 * phototransistor collector on the pin and the emitter on GND, or NC switches
 * to GND. */
#define ENDSTOP_UPPER_PIN       32
#define ENDSTOP_LOWER_PIN       33

/* DWIN touch display (UART1): ESP32 TX -> display RX, display TX -> ESP32 RX */
#define PIN_DISPLAY_TX          21
#define PIN_DISPLAY_RX          22

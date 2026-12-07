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
 * RX connects directly to PDN_UART, TX connects to PDN_UART through 1 kOhm.
 * GPIO 16/17 are used by the rotary encoder of the Ender 3 display, so the
 * UART option needs other pins while that display is connected. */
#define PIN_DRIVER_UART_RX      16
#define PIN_DRIVER_UART_TX      17

/* Endstops (fail-safe: HIGH = triggered). Slotted optical sensors with the
 * phototransistor collector on the pin and the emitter on GND, or NC switches
 * to GND. */
#define ENDSTOP_UPPER_PIN       32
#define ENDSTOP_LOWER_PIN       33

/* Ender 3 / 3 Pro display (ENH12864Z-1: ST7920 128x64 LCD, rotary encoder,
 * buzzer), EXP3 connector. EXP3 pin numbers as measured on the display board:
 * 1 = GND, 2 = +5 V, 7 = not connected. The order of the three LCD lines on
 * EXP3 pins 3/4/5 is not verified yet: the lcd_test firmware finds it. */
#define PIN_LCD_MOSI            21  /* EXP3 pin 3 (expected) */
#define PIN_LCD_CS              22  /* EXP3 pin 4 (expected), active high */
#define PIN_LCD_SCK             23  /* EXP3 pin 5 (expected) */
#define PIN_ENCODER_A           16  /* EXP3 pin 6 */
#define PIN_ENCODER_B           17  /* EXP3 pin 8 */
#define PIN_ENCODER_BUTTON      5   /* EXP3 pin 9, pressed = LOW */
#define PIN_BUZZER              19  /* EXP3 pin 10, transistor Q1 on the display board */

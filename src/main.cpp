/* Built as the normal firmware unless LCD_TEST is set (env:lcd_test builds
 * src/lcd_test.cpp instead). */
#ifndef LCD_TEST

#include <Arduino.h>

#include "board.h"
#include "defaults.h"
#include "SystemController.h"

#if DRIVER_UART_ENABLED && (PIN_DRIVER_UART_RX == PIN_ENCODER_A || PIN_DRIVER_UART_TX == PIN_ENCODER_B)
#error "TMC2209 UART pins collide with the encoder of the Ender 3 display: move PIN_DRIVER_UART_RX/TX in board.h"
#endif

/* Global Variables */

SystemController controller;

/* Setup Function */
void setup()
{
  Serial.begin(115200);

  controller.begin();
}

/* Loop Function */
void loop() 
{
  controller.update();
}

#endif /* LCD_TEST */

#include <Arduino.h>

#include "SystemController.h"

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

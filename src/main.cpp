/* Built as the normal firmware unless DWIN_TEST is set (env:dwin_test builds
 * src/dwin_test.cpp instead). */
#ifndef DWIN_TEST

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

#endif /* DWIN_TEST */

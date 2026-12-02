#pragma once

#include <Arduino.h>

#include "Joystick.h"
#include "MotionController.h"
#include "Endstops.h"

class SystemController
{
public:
    void begin();
    void update();

private:
    void handleButton();
    void printStatus();

    Joystick joystick;
    MotionController motionController;
    Endstops endstops;

    unsigned long lastJoystickUpdate = 0;
    unsigned long lastMotionUpdate = 0;
    unsigned long lastStatusPrint = 0;
};

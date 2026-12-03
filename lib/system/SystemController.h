#pragma once

#include <Arduino.h>

#include "Joystick.h"
#include "MotionController.h"
#include "Endstops.h"
#include "StepperDriver.h"
#include "Homing.h"

class SystemController
{
public:
    SystemController();

    void begin();
    void update();

private:
    enum class State
    {
        Manual,
        Homing,
        Fault
    };

    void handleButton(ButtonEvent event);
    void updateHoming();
    void enterFault(const char *reason);
    void printStatus();
    static const char *stateName(State state);

    Joystick joystick;
    MotionController motionController;
    Endstops endstops;
    StepperDriver driver;
    Homing homing;

    State state = State::Manual;
    bool homed = false;

    unsigned long lastJoystickUpdate = 0;
    unsigned long lastMotionUpdate = 0;
    unsigned long lastStatusPrint = 0;
};

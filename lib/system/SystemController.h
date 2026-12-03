#pragma once

#include <Arduino.h>

#include "Joystick.h"
#include "MotionController.h"
#include "Endstops.h"
#include "StepperDriver.h"
#include "Homing.h"
#include "Display.h"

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
    void handleFlick(int8_t flick);
    void updateHoming();
    void enterFault(const char *reason, const char *line1, const char *line2);
    void publishDisplay(unsigned long now);
    void printStatus();
    static const char *stateName(State state);

    Joystick joystick;
    MotionController motionController;
    Endstops endstops;
    StepperDriver driver;
    Homing homing;
    Display display;

    State state = State::Manual;
    bool homed = false;

    /* Display state */
    MainView view = static_cast<MainView>(DISPLAY_DEFAULT_VIEW);
    long relativeZero = 0;
    bool homingFailed = false;
    const char *faultLine1 = "";
    const char *faultLine2 = "";
    bool limitMessageTop = false;
    unsigned long limitMessageUntil = 0;
    unsigned long splashUntil = 0;

    unsigned long lastJoystickUpdate = 0;
    unsigned long lastMotionUpdate = 0;
    unsigned long lastStatusPrint = 0;
};

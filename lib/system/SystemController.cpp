#include "SystemController.h"
#include "defaults.h"

void SystemController::begin()
{
    endstops.begin();
    joystick.begin();

    if (!motionController.begin())
    {
        Serial.println("SystemController: motion controller init failed, motion disabled");
    }
}

void SystemController::update()
{
    const unsigned long now = millis();

    /* Safety first: endstops are checked on every iteration */
    endstops.update();
    motionController.setLimits(endstops.topTriggered(), endstops.bottomTriggered());
    motionController.enforceLimits();

    if (now - lastJoystickUpdate >= JOYSTICK_UPDATE_INTERVAL_MS)
    {
        lastJoystickUpdate = now;
        joystick.update();
        handleButton();
    }

    if (now - lastMotionUpdate >= MOTION_CONTROLLER_UPDATE_INTERVAL_MS)
    {
        lastMotionUpdate = now;
        motionController.setVelocity(joystick.getY());
        motionController.update();
    }

#if DEBUG
    if (now - lastStatusPrint >= DEBUG_STATUS_INTERVAL_MS)
    {
        lastStatusPrint = now;
        printStatus();
    }
#endif
}

void SystemController::handleButton()
{
    switch (joystick.takeButtonEvent())
    {
    case ButtonEvent::ShortPress:
        motionController.setPreciseMode(!motionController.isPreciseMode());
        Serial.printf("Mode: %s\n", motionController.isPreciseMode() ? "precise" : "standard");
        break;

    case ButtonEvent::LongPress:
        /* Reserved for homing */
        break;

    case ButtonEvent::None:
        break;
    }
}

void SystemController::printStatus()
{
    Serial.printf("pos=%ld speed=%.1f mode=%s top=%d bottom=%d joyY=%.2f\n",
                  motionController.getPosition(),
                  motionController.getVelocity(),
                  motionController.isPreciseMode() ? "precise" : "standard",
                  endstops.topTriggered(),
                  endstops.bottomTriggered(),
                  joystick.getY());
}

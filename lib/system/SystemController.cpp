#include "SystemController.h"
#include "defaults.h"

void SystemController::begin()
{
    joystick.begin();
    motionController.begin();
    endstops.begin();
}

void SystemController::update()
{
    unsigned long now = millis();

    if (now - lastJoystickUpdate >= JOYSTICK_UPDATE_INTERVAL_MS)
    {
        lastJoystickUpdate = now;
        updateJoystick();
    }

    updateMotionController();
}

void SystemController::updateJoystick()
{
    joystick.update();
}

void SystemController::updateMotionController()
{
    endstops.update();
    float joystickY = joystick.getY();
    bool topLimit = endstops.topTriggered();
    bool bottomLimit = endstops.bottomTriggered();

    motionController.limitTop(topLimit);
    motionController.limitBottom(bottomLimit);
    motionController.setVelocity(joystickY);
    motionController.update();
}

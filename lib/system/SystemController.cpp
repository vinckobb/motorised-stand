#include "SystemController.h"
#include "defaults.h"

#include <climits>

SystemController::SystemController()
    : homing(motionController)
{
}

void SystemController::begin()
{
    endstops.begin();
    joystick.begin();
    driver.begin();

    if (!motionController.begin())
    {
        enterFault("stepper init failed");
    }
}

void SystemController::update()
{
    const unsigned long now = millis();

    /* Safety first: endstops are checked on every iteration in every state */
    endstops.update();
    motionController.setLimits(endstops.topTriggered(), endstops.bottomTriggered());
    motionController.enforceLimits();

    driver.update();
    if (driver.hasFault() && state != State::Fault)
    {
        enterFault(driver.faultText());
    }

    if (now - lastJoystickUpdate >= JOYSTICK_UPDATE_INTERVAL_MS)
    {
        lastJoystickUpdate = now;
        joystick.update();
        handleButton(joystick.takeButtonEvent());
    }

    switch (state)
    {
    case State::Manual:
        if (now - lastMotionUpdate >= MOTION_CONTROLLER_UPDATE_INTERVAL_MS)
        {
            lastMotionUpdate = now;
            motionController.setVelocity(joystick.getY());
            motionController.update();
        }
        break;

    case State::Homing:
        updateHoming();
        break;

    case State::Fault:
        break;
    }

#if DEBUG
    if (now - lastStatusPrint >= DEBUG_STATUS_INTERVAL_MS)
    {
        lastStatusPrint = now;
        printStatus();
    }
#endif
}

void SystemController::handleButton(ButtonEvent event)
{
    if (event == ButtonEvent::None)
    {
        return;
    }

    switch (state)
    {
    case State::Manual:
        if (event == ButtonEvent::ShortPress)
        {
            motionController.setPreciseMode(!motionController.isPreciseMode());
            Serial.printf("Mode: %s\n", motionController.isPreciseMode() ? "precise" : "standard");
        }
        else
        {
            homed = false;
            homing.start();
            state = State::Homing;
        }
        break;

    case State::Homing:
        /* Any press cancels homing */
        homing.cancel();
        state = State::Manual;
        break;

    case State::Fault:
        if (event == ButtonEvent::LongPress)
        {
            Serial.println("Fault: clearing");
            driver.clearFault();
            /* Toggling EN also re-arms the TMC2209 after a protective shutdown */
            motionController.enableOutputs(false);
            delay(5);
            motionController.enableOutputs(true);
            if (!driver.hasFault())
            {
                state = State::Manual;
            }
        }
        break;
    }
}

void SystemController::updateHoming()
{
    const bool top = endstops.topTriggered();
    const bool bottom = endstops.bottomTriggered();
    const bool homeSwitch = HOMING_TOWARDS_TOP ? top : bottom;
    const bool otherSwitch = HOMING_TOWARDS_TOP ? bottom : top;

    switch (homing.update(homeSwitch, otherSwitch))
    {
    case Homing::Result::Running:
        return;

    case Homing::Result::Done:
    {
        homed = true;
        long travel = SOFT_LIMIT_TRAVEL_STEPS;
#if HOMING_TOWARDS_TOP
        motionController.setSoftLimits(travel > 0 ? -travel : LONG_MIN, -(long)SOFT_LIMIT_HOME_MARGIN_STEPS);
#else
        motionController.setSoftLimits((long)SOFT_LIMIT_HOME_MARGIN_STEPS, travel > 0 ? travel : LONG_MAX);
#endif
        state = State::Manual;
        return;
    }

    case Homing::Result::Failed:
        homed = false;
        state = State::Manual;
        return;
    }
}

void SystemController::enterFault(const char *reason)
{
    homing.cancel();
    motionController.abort();
    motionController.enableOutputs(false);
    motionController.clearSoftLimits();
    homed = false;
    state = State::Fault;
    Serial.printf("FAULT: %s - motor disabled, long press to clear\n", reason);
}

const char *SystemController::stateName(State state)
{
    switch (state)
    {
    case State::Manual:
        return "manual";
    case State::Homing:
        return "homing";
    case State::Fault:
        return "fault";
    }
    return "?";
}

void SystemController::printStatus()
{
    Serial.printf("state=%s homed=%d driver=%s pos=%ld speed=%.1f mode=%s top=%d bottom=%d joyY=%.2f\n",
                  stateName(state),
                  homed,
                  driver.hasFault() ? "fault" : (driver.isReady() ? "ok" : "offline"),
                  motionController.getPosition(),
                  motionController.getVelocity(),
                  motionController.isPreciseMode() ? "precise" : "standard",
                  endstops.topTriggered(),
                  endstops.bottomTriggered(),
                  joystick.getY());
}

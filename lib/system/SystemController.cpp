#include "SystemController.h"
#include "defaults.h"

#include <climits>
#include <string.h>

SystemController::SystemController()
    : homing(motionController)
{
}

void SystemController::begin()
{
#if DISPLAY_ENABLED
    /* Start the display first so the splash screen is visible during the
     * joystick calibration */
    splashUntil = millis() + DISPLAY_SPLASH_MS;
    publishDisplay(millis());
    display.begin();
#endif

    endstops.begin();
    joystick.begin();
    driver.begin();

    if (!motionController.begin())
    {
        enterFault("stepper init failed", "STEPPER", "INIT FAILED");
    }
}

void SystemController::update()
{
    const unsigned long now = millis();

    /* Safety first: endstops are checked on every iteration in every state */
    endstops.update();
    motionController.setLimits(endstops.topTriggered(), endstops.bottomTriggered());
    const int8_t limitHit = motionController.enforceLimits();
    if (limitHit != 0 && state == State::Manual)
    {
        limitMessageTop = limitHit > 0;
        limitMessageUntil = now + DISPLAY_LIMIT_MESSAGE_MS;
    }

    driver.update();
    if (driver.hasFault() && state != State::Fault)
    {
        enterFault(driver.faultText(), driver.faultLine1(), driver.faultLine2());
    }

    if (now - lastJoystickUpdate >= JOYSTICK_UPDATE_INTERVAL_MS)
    {
        lastJoystickUpdate = now;
        joystick.update();
        handleButton(joystick.takeButtonEvent());
        handleFlick(joystick.takeFlick());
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

#if DISPLAY_ENABLED
    publishDisplay(now);
#endif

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
            if (homingFailed)
            {
                /* Acknowledge the homing error message */
                homingFailed = false;
                break;
            }
            motionController.setPreciseMode(!motionController.isPreciseMode());
            Serial.printf("Mode: %s\n", motionController.isPreciseMode() ? "fine" : "coarse");
        }
        else
        {
            homed = false;
            homingFailed = false;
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

void SystemController::handleFlick(int8_t flick)
{
    if (flick == 0 || state != State::Manual)
    {
        return;
    }

    if (flick > 0)
    {
        /* Next main screen */
        const uint8_t next = (static_cast<uint8_t>(view) + 1) % static_cast<uint8_t>(MainView::Count);
        view = static_cast<MainView>(next);
    }
    else if (view == MainView::Relative)
    {
        relativeZero = motionController.getPosition();
        Serial.println("Relative zero set");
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
        relativeZero = motionController.getPosition();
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
        homingFailed = true;
        state = State::Manual;
        return;
    }
}

void SystemController::enterFault(const char *reason, const char *line1, const char *line2)
{
    homing.cancel();
    motionController.abort();
    motionController.enableOutputs(false);
    motionController.clearSoftLimits();
    homed = false;
    faultLine1 = line1;
    faultLine2 = line2;
    state = State::Fault;
    Serial.printf("FAULT: %s - motor disabled, long press to clear\n", reason);
}

void SystemController::publishDisplay(unsigned long now)
{
    DisplayModel m;
    /* Zero padding bytes too: the display task compares models with memcmp */
    memset(&m, 0, sizeof(m));

    m.view = view;
    m.fine = motionController.isPreciseMode();
    m.homed = homed;
    m.blockedUp = !motionController.canMove(1);
    m.blockedDown = !motionController.canMove(-1);
    m.limitTop = limitMessageTop;
    m.homingStep = homing.step();
    m.position = motionController.getPosition();
    m.relativeZero = relativeZero;
    m.velocity = motionController.getVelocity();
    m.line1 = "";
    m.line2 = "";

    /* Highest priority first */
    if (state == State::Fault)
    {
        m.screen = Screen::Fault;
        m.line1 = faultLine1;
        m.line2 = faultLine2;
    }
    else if (state == State::Homing)
    {
        m.screen = Screen::Homing;
    }
    else if (homingFailed)
    {
        m.screen = Screen::HomingFailed;
        m.line1 = homing.errorLine1();
        m.line2 = homing.errorLine2();
    }
    else if ((long)(splashUntil - now) > 0)
    {
        m.screen = Screen::Boot;
    }
    else if (!driver.isReady())
    {
        m.screen = Screen::DriverOffline;
    }
    else if ((long)(limitMessageUntil - now) > 0)
    {
        m.screen = Screen::Limit;
    }
    else
    {
        m.screen = Screen::Main;
    }

    display.publish(m);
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
    Serial.printf("state=%s homed=%d driver=%s pos=%ld speed=%.1f mode=%s top=%d bottom=%d joyX=%.2f joyY=%.2f\n",
                  stateName(state),
                  homed,
                  driver.hasFault() ? "fault" : (driver.isReady() ? "ok" : "offline"),
                  motionController.getPosition(),
                  motionController.getVelocity(),
                  motionController.isPreciseMode() ? "fine" : "coarse",
                  endstops.topTriggered(),
                  endstops.bottomTriggered(),
                  joystick.getX(),
                  joystick.getY());
}

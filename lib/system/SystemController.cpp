#include "SystemController.h"
#include "board.h"
#include "defaults.h"

#include <climits>

SystemController::SystemController()
    : homing(motionController), ui(*this, settings, link)
{
}

void SystemController::begin()
{
    settings.begin();
    applySettings();
    motionController.setMode(settings.mode());

    /* Display first, so the start-up page is up during the joystick
     * calibration */
    link.begin(Serial1, PIN_DISPLAY_RX, PIN_DISPLAY_TX, DISPLAY_UART_BAUD);
    ui.begin();

    endstops.begin();
    joystick.begin(settings.hasJoystickCenter() ? settings.joystickCenterX() : JOYSTICK_CENTER_X,
                   settings.hasJoystickCenter() ? settings.joystickCenterY() : JOYSTICK_CENTER_Y);
    driver.begin();

    if (!motionController.begin())
    {
        enterFault("stepper init failed");
        return;
    }

    if (settings.get(Setting::HomeAtBoot))
    {
        startHoming();
    }
}

void SystemController::update()
{
    const uint32_t loopStart = micros();
    const unsigned long now = millis();

    /* Safety first: endstops are checked on every iteration in every state */
    endstops.update();
    motionController.setLimits(endstops.topTriggered(), endstops.bottomTriggered());
    const int8_t limitHit = motionController.enforceLimits();
    if (limitHit != 0 && currentState == State::Manual)
    {
        if (move.active)
        {
            Serial.println("Move: stopped by an endstop");
        }
        move.active = false;
        limitEvent = limitHit;
        invalidateZero(limitHit > 0 ? "upper endstop hit" : "lower endstop hit");
    }

    driver.update();
    if (driver.hasFault() && currentState != State::Fault)
    {
        enterFault(driver.faultText());
    }
    if (driver.takeNoReplyEvent())
    {
        /* Not latched: the driver may just have lost motor power */
        cancelHoming();
        move.active = false;
        motionController.stop();
        noReplyEvent = true;
    }

    if (now - lastJoystickUpdate >= JOYSTICK_UPDATE_INTERVAL_MS)
    {
        lastJoystickUpdate = now;
        joystick.update();
        handleButton(joystick.takeButtonEvent());
        if (fabsf(joystick.getY()) >= JOYSTICK_TAKEOVER_DEFLECTION || joystick.isButtonPressed())
        {
            activity = true;
        }
    }

    switch (currentState)
    {
    case State::Manual:
        if (move.active)
        {
            /* The joystick takes over from a positioning move, but only on a
             * clear, deliberate deflection: single noisy ADC readings
             * (stepper noise) must not stop the move */
            if (fabsf(joystick.getY()) >= JOYSTICK_TAKEOVER_DEFLECTION)
            {
                if (takeoverSince == 0)
                {
                    takeoverSince = now | 1;
                }
                else if (now - takeoverSince >= JOYSTICK_TAKEOVER_MS)
                {
                    Serial.println("Move: stopped, joystick took over");
                    takeoverSince = 0;
                    move.active = false;
                    motionController.stop();
                }
            }
            else
            {
                takeoverSince = 0;
            }
            if (move.active)
            {
                updatePositioning();
            }
        }
        else if (now - lastMotionUpdate >= MOTION_CONTROLLER_UPDATE_INTERVAL_MS)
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

    /* Remember where the axis came to rest */
    const bool moving = motionController.isMoving();
    if (wasMoving && !moving && homed && currentState == State::Manual)
    {
        settings.setLastPosition(zUm());
    }
    wasMoving = moving;

    settings.service(now);
    ui.update(now);

#if DEBUG
    if (now - lastStatusPrint >= DEBUG_STATUS_INTERVAL_MS)
    {
        lastStatusPrint = now;
        printStatus();
    }
#endif

    const uint32_t duration = micros() - loopStart;
    if (duration > loopMaxUs)
    {
        loopMaxUs = duration;
    }
}

/* --- Units ---------------------------------------------------------------- */

float SystemController::stepsPerMm() const
{
    const float lead = settings.get(Setting::Lead) / 100.0f;
    return settings.get(Setting::StepsPerRev) * settings.get(Setting::Microsteps) / lead;
}

int32_t SystemController::zFromSteps(long steps) const
{
    const float um = steps * 1000.0f / stepsPerMm();
    return (int32_t)lroundf(settings.get(Setting::ZUp) ? um : -um);
}

long SystemController::stepsFromZ(int32_t z) const
{
    const float um = settings.get(Setting::ZUp) ? z : -z;
    return lroundf(um * stepsPerMm() / 1000.0f);
}

int32_t SystemController::zUm() const
{
    return zFromSteps(motionController.getPosition());
}

int32_t SystemController::relativeZeroUm() const
{
    return zFromSteps(relativeZero);
}

int32_t SystemController::relativeZUm() const
{
    return zFromSteps(motionController.getPosition() - relativeZero);
}

void SystemController::softRange(long &lo, long &hi) const
{
    const float spmm = stepsPerMm();
    const long margin = lroundf(settings.get(Setting::Margin) / 100.0f * spmm);
    long travel = lroundf(settings.get(Setting::Travel) / 10.0f * spmm);
    if (travel <= margin)
    {
        travel = margin + 1;
    }

    /* Position 0 is where the homing switch triggers */
    if (homing.direction() > 0)
    {
        lo = -travel;
        hi = -margin;
    }
    else
    {
        lo = margin;
        hi = travel;
    }
}

void SystemController::zRange(int32_t &lo, int32_t &hi) const
{
    long a, b;
    softRange(a, b);
    const int32_t za = zFromSteps(a);
    const int32_t zb = zFromSteps(b);
    lo = min(za, zb);
    hi = max(za, zb);
}

float SystemController::travelFraction() const
{
    const float travel = settings.get(Setting::Travel) / 10.0f * stepsPerMm();
    const long pos = motionController.getPosition();
    /* Distance below the top switch */
    float fromTop = homing.direction() > 0 ? -pos : travel - pos;
    return constrain(fromTop / travel, 0.0f, 1.0f);
}

float SystemController::speedUmS() const
{
    return motionController.getVelocity() * 1000.0f / stepsPerMm();
}

float SystemController::fullScaleUmS() const
{
    const float steps = move.active ? (float)travelSpeed() : motionController.modeSpeed();
    return steps * 1000.0f / stepsPerMm();
}

uint32_t SystemController::travelSpeed() const
{
    const float mmS = settings.get(Setting::TravelSpeed) / 100.0f;
    const uint8_t pct = max<uint8_t>(settings.slider(), 1);
    return max<uint32_t>(1, (uint32_t)(mmS * stepsPerMm() * pct / 100.0f));
}

uint32_t SystemController::travelAcceleration() const
{
    return max<uint32_t>(1, (uint32_t)(settings.get(Setting::AccelCoarse) / 10.0f * stepsPerMm()));
}

/* --- Settings --------------------------------------------------------------- */

void SystemController::applySettings()
{
    const float spmm = stepsPerMm();
    auto speed = [&](uint8_t idx) { return settings.get(idx) / 100.0f * spmm; };
    auto accel = [&](uint8_t idx) { return (uint32_t)(settings.get(idx) / 10.0f * spmm); };

    motionController.setModeProfile(0, speed(Setting::SpeedCoarse), accel(Setting::AccelCoarse));
    motionController.setModeProfile(1, speed(Setting::SpeedFine), accel(Setting::AccelFine));
    motionController.setModeProfile(2, speed(Setting::SpeedMicro), accel(Setting::AccelMicro));
    motionController.setDeceleration(accel(Setting::Deceleration));
    motionController.setExpoCurve(settings.get(Setting::JoyCurve) == 1);
    motionController.setDirectionInverted(settings.get(Setting::MotorInvert) == 1);

    joystick.setDeadzone(settings.get(Setting::JoyDeadzone) / 100.0f);
    joystick.setInvertY(settings.get(Setting::JoyInvert) == 1);

    Homing::Params p;
    p.direction = settings.get(Setting::HomeDown) ? -1 : 1;
    p.fastSpeed = max<uint32_t>(1, (uint32_t)speed(Setting::HomeFast));
    p.slowSpeed = max<uint32_t>(1, (uint32_t)speed(Setting::HomeSlow));
    p.acceleration = max<uint32_t>(1, accel(Setting::HomeAccel));
    p.backoff = lroundf(settings.get(Setting::HomeBackoff) / 100.0f * spmm);
    p.maxTravel = lroundf(settings.get(Setting::HomeMaxTravel) * spmm);
    homing.configure(p);

    driver.setUartEnabled(settings.get(Setting::Uart) == 1);
    driver.setCurrent(settings.get(Setting::RunCurrent), settings.get(Setting::HoldCurrent));
    driver.setSpreadCycle(settings.get(Setting::SpreadCycle) == 1);
    driver.setMicrosteps(settings.get(Setting::Microsteps));

    if (homed)
    {
        applySoftLimits();
    }
}

void SystemController::settingChanged(uint8_t index)
{
    switch (index)
    {
    case Setting::StepsPerRev:
    case Setting::Microsteps:
    case Setting::Lead:
    case Setting::MotorInvert:
    case Setting::HomeDown:
        /* The step position no longer matches the zero */
        invalidateZero("mechanics changed");
        break;
    default:
        break;
    }
    applySettings();
}

void SystemController::applySoftLimits()
{
    long lo, hi;
    softRange(lo, hi);
    motionController.setSoftLimits(lo, hi);
}

void SystemController::invalidateZero(const char *reason)
{
    if (homed)
    {
        Serial.printf("Zero cleared: %s\n", reason);
    }
    homed = false;
    motionController.clearSoftLimits();
}

/* --- Commands ------------------------------------------------------------ */

void SystemController::setMode(uint8_t m)
{
    motionController.setMode(m);
    settings.setMode(m);
}

void SystemController::nextMode()
{
    setMode((mode() + 1) % 3);
}

bool SystemController::startHoming()
{
    if (currentState == State::Fault)
    {
        return false;
    }
    move.active = false;
    invalidateZero("homing started");
    homing.start();
    currentState = State::Homing;
    return true;
}

void SystemController::cancelHoming()
{
    if (currentState == State::Homing)
    {
        homing.cancel();
        currentState = State::Manual;
        homingEvent = -2;
    }
}

void SystemController::stopMotion()
{
    if (move.active)
    {
        Serial.println("Move: stopped (STOP)");
    }
    move.active = false;
    if (currentState == State::Manual)
    {
        motionController.stop();
    }
}

void SystemController::setRelativeZero()
{
    relativeZero = motionController.getPosition();
    Serial.println("Relative zero set");
}

bool SystemController::moveToZ(int32_t z)
{
    if (homed)
    {
        int32_t lo, hi;
        zRange(lo, hi);
        if (z < lo || z > hi)
        {
            return false;
        }
    }
    move.targetUm = z;
    return startPositioning(stepsFromZ(z), true);
}

bool SystemController::stepBy(int32_t um, bool compensate)
{
    /* Positive um = physically up = positive steps */
    const long delta = lroundf(um * stepsPerMm() / 1000.0f);
    if (delta == 0)
    {
        return false;
    }
    /* Steps add to the running target, so repeated taps accumulate */
    const long base = move.active ? move.finalTarget : motionController.getPosition();
    long target = base + delta;
    if (homed)
    {
        long lo, hi;
        softRange(lo, hi);
        target = constrain(target, lo, hi);
    }
    move.targetUm = zFromSteps(target);
    return startPositioning(target, compensate);
}

bool SystemController::startPositioning(long target, bool compensate)
{
    if (currentState != State::Manual)
    {
        return false;
    }

    const long position = motionController.getPosition();
    if (target == position)
    {
        return false;
    }
    const int8_t direction = target > position ? 1 : -1;
    if (!motionController.canMove(direction))
    {
        return false;
    }

    /* Backlash: the last part of the move always goes in the approach
     * direction. TOP = approach from above = final motion down. */
    long first = target;
    const long backlash = lroundf(settings.get(Setting::Backlash) * stepsPerMm() / 1000.0f);
    const int8_t finalDirection = settings.get(Setting::Approach) == 0 ? -1 : 1;
    const bool overshoot = compensate && settings.get(Setting::BacklashComp) && backlash > 0 &&
                           direction != finalDirection;
    if (overshoot)
    {
        first = target - finalDirection * backlash;
        if (homed)
        {
            long lo, hi;
            softRange(lo, hi);
            first = constrain(first, lo, hi);
        }
    }

    if (!move.active)
    {
        move.start = position;
    }
    move.active = true;
    move.overshoot = overshoot && first != target;
    move.finalTarget = target;
    motionController.moveTo(move.overshoot ? first : target, travelSpeed(), travelAcceleration());
    return true;
}

void SystemController::updatePositioning()
{
    if (motionController.isMoving())
    {
        return;
    }
    if (move.overshoot)
    {
        move.overshoot = false;
        if (motionController.getPosition() != move.finalTarget)
        {
            motionController.moveTo(move.finalTarget, travelSpeed(), travelAcceleration());
            return;
        }
    }
    move.active = false;
    Serial.printf("Move: ended at Z %ld um (target %ld um)\n", (long)zUm(), (long)move.targetUm);
}

uint8_t SystemController::moveProgress() const
{
    const long total = labs(move.finalTarget - move.start);
    if (!move.active || total == 0)
    {
        return move.active ? 0 : 20;
    }
    const long left = labs(move.finalTarget - motionController.getPosition());
    const long done = constrain(total - left, 0L, total);
    return (uint8_t)(done * 20 / total);
}

bool SystemController::clearFault()
{
    if (currentState != State::Fault)
    {
        return true;
    }
    Serial.println("Fault: clearing");
    driver.clearFault();
    /* Toggling EN also re-arms the TMC2209 after a protective shutdown */
    motionController.enableOutputs(false);
    delay(5);
    motionController.enableOutputs(true);
    if (driver.hasFault())
    {
        return false;
    }
    currentState = State::Manual;
    return true;
}

void SystemController::calibrateJoystick()
{
    joystick.calibrate();
    settings.setJoystickCenter(joystick.centerXValue(), joystick.centerYValue());
}

uint32_t SystemController::takeLoopMaxUs()
{
    const uint32_t m = loopMaxUs;
    loopMaxUs = 0;
    return m;
}

int8_t SystemController::takeLimitEvent()
{
    const int8_t e = limitEvent;
    limitEvent = 0;
    return e;
}

int8_t SystemController::takeHomingEvent()
{
    const int8_t e = homingEvent;
    homingEvent = 0;
    return e;
}

bool SystemController::takeDriverNoReplyEvent()
{
    const bool e = noReplyEvent;
    noReplyEvent = false;
    return e;
}

bool SystemController::takeActivity()
{
    const bool a = activity;
    activity = false;
    return a;
}

/* --- Internals ------------------------------------------------------------ */

void SystemController::handleButton(ButtonEvent event)
{
    if (event == ButtonEvent::None)
    {
        return;
    }

    switch (currentState)
    {
    case State::Manual:
        if (event == ButtonEvent::ShortPress)
        {
            nextMode();
            Serial.printf("Mode: %u\n", mode());
        }
        else
        {
            startHoming();
        }
        break;

    case State::Homing:
        /* Any press cancels homing */
        cancelHoming();
        break;

    case State::Fault:
        if (event == ButtonEvent::LongPress)
        {
            clearFault();
        }
        break;
    }
}

void SystemController::updateHoming()
{
    const bool top = endstops.topTriggered();
    const bool bottom = endstops.bottomTriggered();
    const bool homeSwitch = homing.direction() > 0 ? top : bottom;
    const bool otherSwitch = homing.direction() > 0 ? bottom : top;

    switch (homing.update(homeSwitch, otherSwitch))
    {
    case Homing::Result::Running:
        return;

    case Homing::Result::Done:
        homed = true;
        relativeZero = motionController.getPosition();
        applySoftLimits();
        currentState = State::Manual;
        lastHoming = 1;
        homingEvent = 1;
        return;

    case Homing::Result::Failed:
        homed = false;
        currentState = State::Manual;
        lastHoming = 2;
        homingEvent = -1;
        return;
    }
}

void SystemController::enterFault(const char *reason)
{
    homing.cancel();
    move.active = false;
    motionController.abort();
    motionController.enableOutputs(false);
    invalidateZero("fault");
    currentState = State::Fault;
    Serial.printf("FAULT: %s - motor disabled, confirm on the display or long press to clear\n", reason);
}

void SystemController::printStatus()
{
    Serial.printf("state=%d homed=%d driver=%u z=%ld um speed=%.0f um/s mode=%u top=%d bottom=%d joyY=%.2f\n",
                  (int)currentState, homed, (unsigned)driver.state(), (long)zUm(), speedUmS(), mode(),
                  endstops.topTriggered(), endstops.bottomTriggered(), joystick.getY());
}

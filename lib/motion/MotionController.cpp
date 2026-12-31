#include "MotionController.h"
#include "board.h"
#include "defaults.h"

bool MotionController::begin()
{
    engine.init();

    stepper = engine.stepperConnectToPin(PIN_STEPPER_STEP);
    if (stepper == nullptr)
    {
        Serial.println("MotionController: failed to attach stepper to STEP pin");
        return false;
    }

    stepper->setDirectionPin(PIN_STEPPER_DIR, !directionInverted);
    stepper->setEnablePin(PIN_STEPPER_ENABLE, true); /* TMC2209 EN is active low */

#if STEPPER_AUTO_DISABLE
    stepper->setDelayToDisable(STEPPER_DISABLE_DELAY_MS);
    stepper->setAutoEnable(true);
#else
    stepper->setAutoEnable(false);
    stepper->enableOutputs();
#endif

    stepper->setSpeedInHz((uint32_t)speeds[0]);
    stepper->setAcceleration(accelerations[0]);
    stepper->setCurrentPosition(0);

    return true;
}

/* --- Safety ------------------------------------------------------------- */

void MotionController::setLimits(bool top, bool bottom)
{
    topLimit = top;
    bottomLimit = bottom;
}

int8_t MotionController::enforceLimits()
{
    if (stepper == nullptr || !stepper->isRunning())
    {
        return 0;
    }

    const int32_t speed = stepper->getCurrentSpeedInMilliHz();
    const bool movingUp = speed > 0 || (speed == 0 && commandedDirection > 0);
    const bool movingDown = speed < 0 || (speed == 0 && commandedDirection < 0);

    if ((topLimit && movingUp) || (bottomLimit && movingDown))
    {
        /* forceStop() would still drain the command queue (~20 ms), so abort
         * immediately. The few steps still in flight are not counted; homing
         * re-establishes the position. */
        stepper->forceStopAndNewPosition(stepper->getCurrentPosition());
        commandedDirection = 0;
#if DEBUG
        Serial.println("MotionController: endstop hit, forced stop");
#endif
        return (topLimit && movingUp) ? 1 : -1;
    }

    /* A move to a position inside the soft limits stops there by itself */
    if (positionMode && softLimitsEnabled)
    {
        const long target = stepper->targetPos();
        if (target >= softLimitMin && target <= softLimitMax)
        {
            return 0;
        }
    }

    if (!stepper->isStopping() &&
        ((movingUp && blockedBySoftLimit(1.0f)) || (movingDown && blockedBySoftLimit(-1.0f))))
    {
        stop();
    }
    return 0;
}

bool MotionController::canMove(int8_t direction) const
{
    if (direction > 0)
    {
        return !topLimit && !blockedBySoftLimit(1.0f);
    }
    return !bottomLimit && !blockedBySoftLimit(-1.0f);
}

void MotionController::setSoftLimits(long min, long max)
{
    softLimitsEnabled = true;
    softLimitMin = min;
    softLimitMax = max;
}

void MotionController::clearSoftLimits()
{
    softLimitsEnabled = false;
}

bool MotionController::blockedBySoftLimit(float direction) const
{
    if (!softLimitsEnabled || stepper == nullptr)
    {
        return false;
    }

    /* Position where the axis would come to rest if stopped now */
    const long position = stepper->getCurrentPosition();
    const long toStop = stepper->isRunning() ? (long)stepper->stepsToStop() : 0;

    if (direction > 0.0f)
    {
        return position + toStop >= softLimitMax;
    }
    return position - toStop <= softLimitMin;
}

/* --- Manual control ----------------------------------------------------- */

void MotionController::setVelocity(float v)
{
    targetVelocity = constrain(v, -1.0f, 1.0f);
}

void MotionController::setModeProfile(uint8_t m, float speed, uint32_t acceleration)
{
    if (m < 3)
    {
        speeds[m] = speed;
        accelerations[m] = max<uint32_t>(acceleration, 1);
    }
}

void MotionController::setDeceleration(uint32_t d)
{
    deceleration = max<uint32_t>(d, 1);
}

void MotionController::setMode(uint8_t m)
{
    if (m < 3)
    {
        mode = m;
    }
}

uint8_t MotionController::getMode() const
{
    return mode;
}

float MotionController::modeSpeed() const
{
    return speeds[mode];
}

void MotionController::setExpoCurve(bool e)
{
    expo = e;
}

void MotionController::setDirectionInverted(bool inverted)
{
    if (inverted == directionInverted)
    {
        return;
    }
    directionInverted = inverted;
    directionPending = true;
    applyDirection();
}

void MotionController::applyDirection()
{
    if (directionPending && stepper != nullptr && !stepper->isRunning())
    {
        stepper->setDirectionPin(PIN_STEPPER_DIR, !directionInverted);
        directionPending = false;
    }
}

void MotionController::update()
{
    if (stepper == nullptr)
    {
        return;
    }

    const float maxSpeed = speeds[mode];
    const uint32_t acceleration = accelerations[mode];

    float targetSpeed = applySpeedCurve(targetVelocity) * maxSpeed;

    if ((topLimit && targetSpeed > 0.0f) || (bottomLimit && targetSpeed < 0.0f))
    {
        targetSpeed = 0.0f;
    }

    if (targetSpeed != 0.0f && blockedBySoftLimit(targetSpeed))
    {
        targetSpeed = 0.0f;
    }

    if (fabsf(targetSpeed) < STEPPER_MIN_SPEED)
    {
        stop();
        return;
    }

    runAt(targetSpeed, acceleration);
}

/* --- Direct commands ---------------------------------------------------- */

void MotionController::runAt(float speed, uint32_t acceleration)
{
    if (stepper == nullptr)
    {
        return;
    }
    applyDirection();

    if (fabsf(speed) < STEPPER_MIN_SPEED)
    {
        stop();
        return;
    }

    const float currentSpeed = getVelocity();

    /* Slowing down or reversing uses the (higher) deceleration */
    const bool reversing = currentSpeed != 0.0f && (speed > 0.0f) != (currentSpeed > 0.0f);
    const bool slowingDown = fabsf(speed) < fabsf(currentSpeed);

    stepper->setSpeedInHz((uint32_t)fabsf(speed));
    stepper->setAcceleration((reversing || slowingDown) ? deceleration : acceleration);

    positionMode = false;
    if (speed > 0.0f)
    {
        commandedDirection = 1;
        stepper->runForward();
    }
    else
    {
        commandedDirection = -1;
        stepper->runBackward();
    }
}

void MotionController::moveBy(long steps, uint32_t speed, uint32_t acceleration)
{
    if (stepper == nullptr || steps == 0)
    {
        return;
    }
    applyDirection();

    commandedDirection = steps > 0 ? 1 : -1;
    positionMode = true;
    stepper->setSpeedInHz(max<uint32_t>(speed, 1));
    stepper->setAcceleration(max<uint32_t>(acceleration, 1));
    stepper->move(steps);
}

void MotionController::moveTo(long position, uint32_t speed, uint32_t acceleration)
{
    if (stepper == nullptr || position == stepper->getCurrentPosition())
    {
        return;
    }
    applyDirection();

    commandedDirection = position > stepper->getCurrentPosition() ? 1 : -1;
    positionMode = true;
    stepper->setSpeedInHz(max<uint32_t>(speed, 1));
    stepper->setAcceleration(max<uint32_t>(acceleration, 1));
    stepper->moveTo(position);
}

void MotionController::stop()
{
    commandedDirection = 0;

    if (stepper == nullptr || !stepper->isRunning() || stepper->isStopping())
    {
        return;
    }

    stepper->setAcceleration(deceleration);
    stepper->applySpeedAcceleration();
    stepper->stopMove();
}

void MotionController::abort()
{
    commandedDirection = 0;

    if (stepper != nullptr && stepper->isRunning())
    {
        stepper->forceStopAndNewPosition(stepper->getCurrentPosition());
    }
}

void MotionController::setPosition(long position)
{
    if (stepper != nullptr)
    {
        stepper->setCurrentPosition(position);
    }
}

void MotionController::enableOutputs(bool enable)
{
    if (stepper == nullptr)
    {
        return;
    }

    if (enable)
    {
        stepper->enableOutputs();
    }
    else
    {
        stepper->disableOutputs();
    }
}

/* --- State -------------------------------------------------------------- */

long MotionController::getPosition() const
{
    return stepper ? stepper->getCurrentPosition() : 0;
}

float MotionController::getVelocity() const
{
    return stepper ? stepper->getCurrentSpeedInMilliHz() / 1000.0f : 0.0f;
}

bool MotionController::isMoving() const
{
    return stepper && stepper->isRunning();
}

float MotionController::applySpeedCurve(float v) const
{
    return expo ? v * v * v : v;
}

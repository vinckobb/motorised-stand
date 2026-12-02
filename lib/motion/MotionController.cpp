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

    stepper->setDirectionPin(PIN_STEPPER_DIR, !STEPPER_INVERT_DIRECTION);
    stepper->setEnablePin(PIN_STEPPER_ENABLE, true); /* TMC2209 EN is active low */

#if STEPPER_AUTO_DISABLE
    stepper->setDelayToDisable(STEPPER_DISABLE_DELAY_MS);
    stepper->setAutoEnable(true);
#else
    stepper->setAutoEnable(false);
    stepper->enableOutputs();
#endif

    stepper->setSpeedInHz(STEPPER_SPEED_STANDARD);
    stepper->setAcceleration(STEPPER_ACCELERATION_STANDARD);
    stepper->setCurrentPosition(0);

    return true;
}

void MotionController::setVelocity(float v)
{
    targetVelocity = constrain(v, -1.0f, 1.0f);
}

void MotionController::setLimits(bool top, bool bottom)
{
    topLimit = top;
    bottomLimit = bottom;
}

void MotionController::setPreciseMode(bool precise)
{
    preciseMode = precise;
}

bool MotionController::isPreciseMode() const
{
    return preciseMode;
}

void MotionController::update()
{
    if (stepper == nullptr)
    {
        return;
    }

    const float maxSpeed = preciseMode ? STEPPER_SPEED_PRECISE : STEPPER_SPEED_STANDARD;
    const int32_t acceleration = preciseMode ? STEPPER_ACCELERATION_PRECISE : STEPPER_ACCELERATION_STANDARD;

    float targetSpeed = applySpeedCurve(targetVelocity) * maxSpeed;

    if ((topLimit && targetSpeed > 0.0f) || (bottomLimit && targetSpeed < 0.0f))
    {
        targetSpeed = 0.0f;
    }

    const float currentSpeed = getVelocity();

    if (fabsf(targetSpeed) < STEPPER_MIN_SPEED)
    {
        commandedDirection = 0;
        if (stepper->isRunning() && !stepper->isStopping())
        {
            stepper->setAcceleration(STEPPER_DECELERATION);
            stepper->applySpeedAcceleration();
            stepper->stopMove();
        }
        return;
    }

    /* Slowing down or reversing uses the (higher) deceleration */
    const bool reversing = (targetSpeed > 0.0f) != (currentSpeed > 0.0f) && currentSpeed != 0.0f;
    const bool slowingDown = fabsf(targetSpeed) < fabsf(currentSpeed);

    stepper->setSpeedInHz((uint32_t)fabsf(targetSpeed));
    stepper->setAcceleration((reversing || slowingDown) ? STEPPER_DECELERATION : acceleration);

    if (targetSpeed > 0.0f)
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

void MotionController::enforceLimits()
{
    if (stepper == nullptr || !stepper->isRunning())
    {
        return;
    }

    const int32_t speed = stepper->getCurrentSpeedInMilliHz();
    const bool movingUp = speed > 0 || (speed == 0 && commandedDirection > 0);
    const bool movingDown = speed < 0 || (speed == 0 && commandedDirection < 0);

    if ((topLimit && movingUp) || (bottomLimit && movingDown))
    {
        /* forceStop() would still drain the command queue (~20 ms), so abort
         * immediately. The few steps still in flight are not counted; the
         * position will be re-established by homing anyway. */
        stepper->forceStopAndNewPosition(stepper->getCurrentPosition());
        commandedDirection = 0;
#if DEBUG
        Serial.println("MotionController: endstop hit, forced stop");
#endif
    }
}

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

float MotionController::applySpeedCurve(float v)
{
    return v * v * v;
}

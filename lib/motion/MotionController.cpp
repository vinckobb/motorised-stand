#include "MotionController.h"
#include "board.h"
#include "defaults.h"

MotionController::MotionController()
    : stepper(AccelStepper::DRIVER, PIN_STEPPER_STEP, PIN_STEPPER_DIR)
{
}

void MotionController::begin()
{
    pinMode(PIN_STEPPER_ENABLE, OUTPUT);
    digitalWrite(PIN_STEPPER_ENABLE, LOW);

    stepper.setMaxSpeed(STEPPER_SPEED_STANDARD);
    stepper.setAcceleration(STEPPER_ACCELERATION_STANDARD);
    stepper.setCurrentPosition(0);
}

void MotionController::update()
{
    float targetSpeed = applySpeedCurve(targetVelocity) * STEPPER_SPEED_STANDARD;

    if (topLimit && targetSpeed > 0)
    {
        targetSpeed = 0;
    }

    if (bottomLimit && targetSpeed < 0)
    {
        targetSpeed = 0;
    }

    float ramp = VELOCITY_RAMP;

    if (fabs(targetSpeed) < fabs(currentVelocity))
    {
        ramp = STOP_RAMP;
    }

    currentVelocity += (targetSpeed - currentVelocity) * ramp;

    stepper.setSpeed(currentVelocity);
    stepper.runSpeed();
}

void MotionController::limitTop(bool state)
{
    topLimit = state;
}

void MotionController::limitBottom(bool state)
{
    bottomLimit = state;
}

void MotionController::setVelocity(float v)
{
    targetVelocity = v;
}

float MotionController::applySpeedCurve(float v)
{
    return v * v * v;
}

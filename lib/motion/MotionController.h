#pragma once

#include <Arduino.h>
#include <FastAccelStepper.h>

/* Motion control for the Z axis.
 *
 * Steps are generated in hardware by FastAccelStepper, so step timing does not
 * depend on how busy loop() is. Acceleration/deceleration ramps are handled by
 * the library in steps/s^2.
 *
 * Manual mode: call setVelocity() + update() every
 * MOTION_CONTROLLER_UPDATE_INTERVAL_MS.
 * Direct commands (runAt, moveBy, stop, abort) are used by homing.
 * enforceLimits() must be called on every loop iteration in all modes. */
class MotionController
{
public:
    bool begin();

    /* --- Safety --------------------------------------------------------- */

    void setLimits(bool top, bool bottom);

    /* Hard stop if moving into an active endstop, decelerate before soft
     * limits. Call as often as possible.
     * Returns +1 / -1 when the axis was stopped by the upper / lower endstop
     * in this call, 0 otherwise. */
    int8_t enforceLimits();

    /* false if motion in this direction (+1 up, -1 down) is blocked by an
     * endstop or soft limit */
    bool canMove(int8_t direction) const;

    /* Soft limits in steps (active after homing) */
    void setSoftLimits(long min, long max);
    void clearSoftLimits();

    /* --- Manual control ------------------------------------------------- */

    /* Normalised velocity request in -1..1, positive = up */
    void setVelocity(float v);

    /* Recomputes the speed request from setVelocity(); call at a fixed
     * interval */
    void update();

    void setPreciseMode(bool precise);
    bool isPreciseMode() const;

    /* --- Direct commands ------------------------------------------------ */

    /* Run continuously at a signed speed in steps/s */
    void runAt(float speed, uint32_t acceleration);
    /* Relative move by a signed number of steps */
    void moveBy(long steps, uint32_t speed, uint32_t acceleration);
    /* Decelerated stop */
    void stop();
    /* Immediate stop */
    void abort();

    void setPosition(long position);
    void enableOutputs(bool enable);

    /* --- State ---------------------------------------------------------- */

    long getPosition() const;
    /* Current speed in steps/s, positive = up */
    float getVelocity() const;
    bool isMoving() const;

private:
    static float applySpeedCurve(float v);
    bool blockedBySoftLimit(float direction) const;

    FastAccelStepperEngine engine;
    FastAccelStepper *stepper = nullptr;

    float targetVelocity = 0.0f;
    int8_t commandedDirection = 0;

    bool topLimit = true;
    bool bottomLimit = true;
    bool preciseMode = false;

    bool softLimitsEnabled = false;
    long softLimitMin = 0;
    long softLimitMax = 0;
};

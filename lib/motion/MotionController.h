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

    /* Joystick speed and acceleration per motion mode (0 COARSE, 1 FINE,
     * 2 MICRO) in steps/s and steps/s^2, and the common deceleration */
    void setModeProfile(uint8_t mode, float speed, uint32_t acceleration);
    void setDeceleration(uint32_t deceleration);
    void setMode(uint8_t mode);
    uint8_t getMode() const;
    float modeSpeed() const;

    /* true = cubic joystick curve (EXPO), false = linear */
    void setExpoCurve(bool expo);
    /* Applied only while the axis is at rest */
    void setDirectionInverted(bool inverted);

    /* --- Direct commands ------------------------------------------------ */

    /* Run continuously at a signed speed in steps/s */
    void runAt(float speed, uint32_t acceleration);
    /* Relative move by a signed number of steps */
    void moveBy(long steps, uint32_t speed, uint32_t acceleration);
    /* Absolute move */
    void moveTo(long position, uint32_t speed, uint32_t acceleration);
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
    float applySpeedCurve(float v) const;
    bool blockedBySoftLimit(float direction) const;
    void applyDirection();

    FastAccelStepperEngine engine;
    FastAccelStepper *stepper = nullptr;

    float targetVelocity = 0.0f;
    int8_t commandedDirection = 0;

    bool topLimit = true;
    bool bottomLimit = true;
    uint8_t mode = 0;
    float speeds[3] = {1000.0f, 200.0f, 50.0f};
    uint32_t accelerations[3] = {2000, 800, 400};
    uint32_t deceleration = 4000;
    bool expo = true;
    bool directionInverted = false;
    bool directionPending = false;
    /* Running a move to a position (moveTo / moveBy), not continuously */
    bool positionMode = false;

    bool softLimitsEnabled = false;
    long softLimitMin = 0;
    long softLimitMax = 0;
};

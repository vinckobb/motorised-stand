#pragma once

#include <Arduino.h>
#include <FastAccelStepper.h>

/* Velocity-mode controller for the Z axis.
 *
 * Steps are generated in hardware by FastAccelStepper, so step timing does not
 * depend on how busy loop() is. Acceleration/deceleration ramps are handled by
 * the library in steps/s^2.
 *
 * Call update() every MOTION_CONTROLLER_UPDATE_INTERVAL_MS with the latest
 * joystick value and enforceLimits() on every loop iteration. */
class MotionController
{
public:
    bool begin();

    /* Normalised velocity request in -1..1, positive = up */
    void setVelocity(float v);

    void setLimits(bool top, bool bottom);

    /* Recomputes the speed request; call at a fixed interval */
    void update();

    /* Hard stop if moving into an active endstop; call as often as possible */
    void enforceLimits();

    void setPreciseMode(bool precise);
    bool isPreciseMode() const;

    long getPosition() const;
    /* Current speed in steps/s, positive = up */
    float getVelocity() const;
    bool isMoving() const;

private:
    static float applySpeedCurve(float v);

    FastAccelStepperEngine engine;
    FastAccelStepper *stepper = nullptr;

    float targetVelocity = 0.0f;
    int8_t commandedDirection = 0;

    bool topLimit = true;
    bool bottomLimit = true;
    bool preciseMode = false;
};

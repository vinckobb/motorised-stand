#pragma once

#include <Arduino.h>

#include "Joystick.h"
#include "MotionController.h"
#include "Endstops.h"
#include "StepperDriver.h"
#include "Homing.h"
#include "Settings.h"
#include "DwinLink.h"
#include "TouchUi.h"

/* Owns the hardware modules and runs the main loop: endstops, joystick,
 * homing, positioning moves and the driver. The touch display (TouchUi)
 * calls the public commands below; everything in physical units uses
 * micrometres of Z (docs/display-spec.md). */
class SystemController
{
public:
    enum class State
    {
        Manual,
        Homing,
        Fault
    };

    SystemController();

    void begin();
    void update();

    /* --- Commands ------------------------------------------------------- */

    void setMode(uint8_t mode);
    void nextMode();

    bool startHoming();
    void cancelHoming();

    /* Decelerated stop of any motion (positioning move or homing is not
     * affected by the latter) */
    void stopMotion();

    void setRelativeZero();

    /* Positioning move to an absolute Z (um). false if not possible (fault,
     * homing, blocked by an endstop, out of the travel range when homed). */
    bool moveToZ(int32_t zUm);
    /* Relative move by um, positive = physically up. Clamped to the soft
     * limits. compensate = apply backlash compensation. */
    bool stepBy(int32_t um, bool compensate = true);

    /* Applies all settings to the modules (after a change, discard, boot) */
    void applySettings();
    /* Call after a setting changed (applies it, clears the zero if the
     * mechanics changed) */
    void settingChanged(uint8_t index);

    bool clearFault();
    void calibrateJoystick();

    /* --- State ----------------------------------------------------------- */

    State state() const { return currentState; }
    bool isHomed() const { return homed; }
    uint8_t mode() const { return motionController.getMode(); }
    bool isMoving() const { return motionController.isMoving(); }
    bool isPositioning() const { return move.active; }

    int32_t zUm() const;
    int32_t relativeZUm() const;
    int32_t relativeZeroUm() const;
    /* Target and progress (0..20) of the running positioning move */
    int32_t moveTargetUm() const { return move.targetUm; }
    uint8_t moveProgress() const;

    /* Allowed Z range from the settings (margin .. travel), um, lo <= hi */
    void zRange(int32_t &lo, int32_t &hi) const;
    /* 0..1 from the top switch to the end of the travel */
    float travelFraction() const;

    /* Signed speed in um/s, positive = physically up */
    float speedUmS() const;
    /* Speed used for 100 % of the speed bar */
    float fullScaleUmS() const;

    uint8_t homingStep() const { return homing.step(); }
    /* 0 up, 1 down */
    uint8_t homingDirection() const { return homing.direction() > 0 ? 0 : 1; }
    /* 0 never, 1 OK, 2 failed */
    uint8_t lastHomingResult() const { return lastHoming; }

    bool topSwitch() const { return endstops.topTriggered(); }
    bool bottomSwitch() const { return endstops.bottomTriggered(); }

    const Joystick &joy() const { return joystick; }
    const StepperDriver &stepperDriver() const { return driver; }
    long microstepsFromZero() const { return motionController.getPosition(); }

    /* Longest loop iteration since the last call, us */
    uint32_t takeLoopMaxUs();

    /* --- Events for the UI (each returned once) ------------------------- */

    /* +1 / -1: the axis hit the upper / lower endstop outside homing */
    int8_t takeLimitEvent();
    /* +1 homing done, -1 homing failed, -2 homing cancelled */
    int8_t takeHomingEvent();
    /* The driver stopped answering over UART */
    bool takeDriverNoReplyEvent();
    /* A joystick deflection or button press (wakes the display) */
    bool takeActivity();

    Settings settings;

private:
    struct Move
    {
        bool active = false;
        bool overshoot = false;
        long finalTarget = 0;
        long start = 0;
        int32_t targetUm = 0;
    };

    float stepsPerMm() const;
    long stepsFromZ(int32_t zUm) const;
    int32_t zFromSteps(long steps) const;
    void softRange(long &lo, long &hi) const;
    void applySoftLimits();
    void invalidateZero(const char *reason);
    bool startPositioning(long target, bool compensate);
    void updatePositioning();
    uint32_t travelSpeed() const;
    uint32_t travelAcceleration() const;

    void handleButton(ButtonEvent event);
    void updateHoming();
    void enterFault(const char *reason);
    void printStatus();

    Joystick joystick;
    MotionController motionController;
    Endstops endstops;
    StepperDriver driver;
    Homing homing;
    DwinLink link;
    TouchUi ui;

    State currentState = State::Manual;
    bool homed = false;
    uint8_t lastHoming = 0;
    long relativeZero = 0;
    Move move;
    bool wasMoving = false;

    int8_t limitEvent = 0;
    int8_t homingEvent = 0;
    bool noReplyEvent = false;
    bool activity = false;

    unsigned long takeoverSince = 0;
    uint32_t loopMaxUs = 0;
    uint32_t lastLoopStart = 0;
    unsigned long lastJoystickUpdate = 0;
    unsigned long lastMotionUpdate = 0;
    unsigned long lastStatusPrint = 0;
};

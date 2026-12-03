#pragma once

#include <Arduino.h>

#include "MotionController.h"

/* Two-pass homing against one endstop:
 *
 *  1. if the switch is already pressed, back off first
 *  2. fast approach until the switch triggers
 *  3. back off
 *  4. slow approach until the switch triggers -> position 0
 *  5. back off to the parking position
 *
 * The endstop hard stop in MotionController::enforceLimits() stops the axis
 * when the switch triggers; this class only sequences the moves. */
class Homing
{
public:
    enum class Result
    {
        Running,
        Done,
        Failed
    };

    explicit Homing(MotionController &motion);

    void start();
    void cancel();
    bool isActive() const;

    /* homeSwitch: the endstop used for homing, otherSwitch: the opposite one */
    Result update(bool homeSwitch, bool otherSwitch);

    /* Display text for the last failure (two short lines) */
    const char *errorLine1() const;
    const char *errorLine2() const;

    /* 1 = fast approach, 2 = back-off, 3 = slow approach / park */
    uint8_t step() const;

private:
    enum class State
    {
        Idle,
        InitialBackoff,
        FastApproach,
        Backoff,
        SlowApproach,
        Park,
        WaitRelease
    };

    void enter(State next);
    Result fail(const char *line1, const char *line2);
    void startBackoff();

    MotionController &motion;

    State state = State::Idle;
    State afterRelease = State::Idle;
    const char *error1 = "";
    const char *error2 = "";

    long approachStart = 0;
    bool waitingForRelease = false;
    unsigned long releaseWaitStart = 0;
};

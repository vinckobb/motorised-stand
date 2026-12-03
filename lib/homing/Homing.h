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

    const char *errorText() const;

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
    Result fail(const char *text);
    void startBackoff();

    MotionController &motion;

    State state = State::Idle;
    State afterRelease = State::Idle;
    const char *error = "";

    long approachStart = 0;
    bool waitingForRelease = false;
    unsigned long releaseWaitStart = 0;
};

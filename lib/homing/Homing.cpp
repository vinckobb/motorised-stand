#include "Homing.h"
#include "defaults.h"

namespace
{
constexpr int HOME_DIRECTION = HOMING_TOWARDS_TOP ? 1 : -1;

/* How long the switch may take to release after a back-off move finished */
constexpr unsigned long RELEASE_TIMEOUT_MS = 500;

static_assert(HOMING_BACKOFF_STEPS > SOFT_LIMIT_HOME_MARGIN_STEPS,
              "HOMING_BACKOFF_STEPS must be larger than SOFT_LIMIT_HOME_MARGIN_STEPS");
} // namespace

Homing::Homing(MotionController &motion)
    : motion(motion)
{
}

void Homing::start()
{
    error = "";
    motion.clearSoftLimits();
    motion.abort();
    enter(State::InitialBackoff);
    Serial.println("Homing: started");
}

void Homing::cancel()
{
    if (state != State::Idle)
    {
        motion.stop();
        state = State::Idle;
        Serial.println("Homing: cancelled");
    }
}

bool Homing::isActive() const
{
    return state != State::Idle;
}

const char *Homing::errorText() const
{
    return error;
}

void Homing::enter(State next)
{
    state = next;
    waitingForRelease = false;
}

Homing::Result Homing::fail(const char *text)
{
    motion.abort();
    error = text;
    state = State::Idle;
    Serial.printf("Homing: FAILED - %s\n", text);
    return Result::Failed;
}

void Homing::startBackoff()
{
    motion.moveBy(-HOME_DIRECTION * (long)HOMING_BACKOFF_STEPS, HOMING_SPEED_SLOW * 4, HOMING_ACCELERATION);
}

Homing::Result Homing::update(bool homeSwitch, bool otherSwitch)
{
    switch (state)
    {
    case State::Idle:
        return Result::Done;

    case State::InitialBackoff:
        if (homeSwitch && otherSwitch)
        {
            return fail("both endstops triggered (wiring?)");
        }
        if (homeSwitch)
        {
            /* Already on the switch: move away first */
            startBackoff();
            afterRelease = State::FastApproach;
            enter(State::WaitRelease);
            return Result::Running;
        }
        approachStart = motion.getPosition();
        motion.runAt(HOME_DIRECTION * (float)HOMING_SPEED_FAST, HOMING_ACCELERATION);
        enter(State::FastApproach);
        return Result::Running;

    case State::FastApproach:
    case State::SlowApproach:
        if (otherSwitch)
        {
            return fail("opposite endstop hit (direction inverted?)");
        }
        if (homeSwitch)
        {
            /* enforceLimits() has already stopped the axis */
            if (motion.isMoving())
            {
                return Result::Running;
            }
            if (state == State::FastApproach)
            {
                startBackoff();
                afterRelease = State::SlowApproach;
                enter(State::WaitRelease);
            }
            else
            {
                motion.setPosition(0);
                startBackoff();
                enter(State::Park);
            }
            return Result::Running;
        }
        if (labs(motion.getPosition() - approachStart) > HOMING_MAX_TRAVEL_STEPS)
        {
            return fail("endstop not reached within max travel");
        }
        if (!motion.isMoving())
        {
            /* Stopped without reaching the switch (e.g. soft limit) - resume */
            motion.runAt(HOME_DIRECTION * (float)(state == State::FastApproach ? HOMING_SPEED_FAST : HOMING_SPEED_SLOW),
                         HOMING_ACCELERATION);
        }
        return Result::Running;

    case State::WaitRelease:
        if (otherSwitch)
        {
            return fail("opposite endstop hit during back-off");
        }
        if (motion.isMoving())
        {
            waitingForRelease = false;
            return Result::Running;
        }
        if (homeSwitch)
        {
            /* Back-off finished; give the switch debounce time to release */
            if (!waitingForRelease)
            {
                waitingForRelease = true;
                releaseWaitStart = millis();
            }
            else if (millis() - releaseWaitStart > RELEASE_TIMEOUT_MS)
            {
                return fail("endstop did not release after back-off");
            }
            return Result::Running;
        }
        approachStart = motion.getPosition();
        motion.runAt(HOME_DIRECTION * (float)(afterRelease == State::FastApproach ? HOMING_SPEED_FAST : HOMING_SPEED_SLOW),
                     HOMING_ACCELERATION);
        enter(afterRelease);
        return Result::Running;

    case State::Park:
        if (otherSwitch)
        {
            return fail("opposite endstop hit while parking");
        }
        if (motion.isMoving())
        {
            return Result::Running;
        }
        state = State::Idle;
        Serial.printf("Homing: done, position %ld\n", motion.getPosition());
        return Result::Done;
    }

    return Result::Running;
}

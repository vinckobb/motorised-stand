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
    error1 = "";
    error2 = "";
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

const char *Homing::errorLine1() const
{
    return error1;
}

const char *Homing::errorLine2() const
{
    return error2;
}

uint8_t Homing::step() const
{
    switch (state)
    {
    case State::SlowApproach:
    case State::Park:
        return 3;
    case State::WaitRelease:
        return afterRelease == State::SlowApproach ? 2 : 1;
    default:
        return 1;
    }
}

void Homing::enter(State next)
{
    state = next;
    waitingForRelease = false;
}

Homing::Result Homing::fail(const char *line1, const char *line2)
{
    motion.abort();
    error1 = line1;
    error2 = line2;
    state = State::Idle;
    Serial.printf("Homing: FAILED - %s %s\n", line1, line2);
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
            return fail("BOTH ENDSTOPS", "TRIGGERED");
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
            return fail("WRONG ENDSTOP HIT", "CHECK DIRECTION");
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
            return fail("ENDSTOP NOT FOUND", "WITHIN MAX TRAVEL");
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
            return fail("WRONG ENDSTOP HIT", "DURING BACK-OFF");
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
                return fail("ENDSTOP STUCK", "AFTER BACK-OFF");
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
            return fail("WRONG ENDSTOP HIT", "WHILE PARKING");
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

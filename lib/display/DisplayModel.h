#pragma once

#include <stdint.h>

/* Everything the display shows. SystemController fills it, the display task
 * renders it. Strings must point to static (constant) text. */

enum class Screen : uint8_t
{
    Boot,
    DriverOffline,
    Main,
    Homing,
    Limit,
    Fault,
    HomingFailed
};

enum class MainView : uint8_t
{
    Number,   /* A: large position + speed bar */
    Travel,   /* B: travel gauge */
    Relative, /* C: distance from a user zero */
    Count
};

struct DisplayModel
{
    Screen screen;
    MainView view;

    bool fine;
    bool homed;
    bool blockedUp;
    bool blockedDown;

    /* Limit screen: true = upper endstop, false = lower */
    bool limitTop;

    /* Homing screen: 1 = fast approach, 2 = back-off, 3 = slow approach */
    uint8_t homingStep;

    /* Steps, positive = up */
    int32_t position;
    int32_t relativeZero;
    /* Steps/s, positive = up */
    float velocity;

    /* Fault / homing failure text (two short lines) */
    const char *line1;
    const char *line2;
};

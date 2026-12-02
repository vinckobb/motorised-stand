#pragma once

#include <Arduino.h>

/* Reads both endstops with asymmetric debouncing: a trigger is reported on the
 * first sample, a release only after the input has been stable for
 * ENDSTOP_RELEASE_DEBOUNCE_MS. Call update() as often as possible. */
class Endstops
{
public:
    void begin();
    void update();

    bool topTriggered() const;
    bool bottomTriggered() const;

private:
    struct Input
    {
        uint8_t pin;
        bool triggered;
        unsigned long releasedSince;
    };

    static void updateInput(Input &input, unsigned long now);

    Input top{0, true, 0};
    Input bottom{0, true, 0};
};

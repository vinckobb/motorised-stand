#include "Endstops.h"
#include "board.h"
#include "defaults.h"

void Endstops::begin()
{
    top.pin = ENDSTOP_UPPER_PIN;
    bottom.pin = ENDSTOP_LOWER_PIN;

    pinMode(top.pin, INPUT_PULLUP);
    pinMode(bottom.pin, INPUT_PULLUP);

    /* Start in the safe state and let the release debounce clear it */
    unsigned long now = millis();
    top.triggered = true;
    top.releasedSince = now;
    bottom.triggered = true;
    bottom.releasedSince = now;

    update();
}

void Endstops::update()
{
    unsigned long now = millis();
    updateInput(top, now);
    updateInput(bottom, now);
}

void Endstops::updateInput(Input &input, unsigned long now)
{
    bool raw = digitalRead(input.pin) == ENDSTOP_TRIGGERED_LEVEL;

    if (raw)
    {
        /* Report a trigger immediately */
        input.triggered = true;
        input.releasedSince = now;
        return;
    }

    if (input.triggered && now - input.releasedSince >= ENDSTOP_RELEASE_DEBOUNCE_MS)
    {
        input.triggered = false;
    }
}

bool Endstops::topTriggered() const
{
    return top.triggered;
}

bool Endstops::bottomTriggered() const
{
    return bottom.triggered;
}

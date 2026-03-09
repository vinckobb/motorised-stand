#include "Endstops.h"
#include "board.h"
#include "defaults.h"

void Endstops::begin()
{
    pinMode(ENDSTOP_UPPER_PIN, INPUT_PULLUP);
    pinMode(ENDSTOP_LOWER_PIN, INPUT_PULLUP);
}

void Endstops::update()
{
    topLimit = digitalRead(ENDSTOP_UPPER_PIN) == HIGH;
    bottomLimit = digitalRead(ENDSTOP_LOWER_PIN) == HIGH;
}

bool Endstops::topTriggered()
{
    return topLimit;
}

bool Endstops::bottomTriggered()
{
    return bottomLimit;
}

#include "Joystick.h"
#include "board.h"
#include "defaults.h"

void Joystick::begin()
{
    pinMode(PIN_JOYSTICK_X, INPUT);
    pinMode(PIN_JOYSTICK_Y, INPUT);
    pinMode(PIN_JOYSTICK_BUTTON, INPUT_PULLUP);

    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);
}

void Joystick::update()
{
    x = getAxisValue(analogRead(PIN_JOYSTICK_X), JOYSTICK_CENTER_X, JOYSTICK_XMIN_VALUE, JOYSTICK_XMAX_VALUE);
    y = getAxisValue(analogRead(PIN_JOYSTICK_Y), JOYSTICK_CENTER_Y, JOYSTICK_YMIN_VALUE, JOYSTICK_YMAX_VALUE);
    button = digitalRead(PIN_JOYSTICK_BUTTON) == LOW;

#if DEBUG
    Serial.println("Joystick Updated: X=" + String(x) + " Y=" + String(y) + " Button=" + (button ? "Pressed" : "Released"));
#endif
}

float Joystick::getX()
{
    return x;
}

float Joystick::getY()
{
    return y;
}

bool Joystick::isButtonPressed()
{
    return button;
}

float Joystick::getAxisValue(int rawValue, int center, int minValue, int maxValue)
{
    int delta = rawValue - center;
    int absDelta = abs(delta);

    if (absDelta <= JOYSTICK_DEADZONE)
    {
        return 0.0f;
    }

    int maxDelta = delta >= 0 ? (maxValue - center) : (center - minValue);
    if (maxDelta <= JOYSTICK_DEADZONE)
    {
        return 0.0f;
    }

    int adjusted = absDelta - JOYSTICK_DEADZONE;
    float value = (float)adjusted / (float)(maxDelta - JOYSTICK_DEADZONE);
    value = delta >= 0 ? value : -value;

    if (value > 1.0f)
    {
        return 1.0f;
    }
    if (value < -1.0f)
    {
        return -1.0f;
    }

    return value;
}

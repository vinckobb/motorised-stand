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

    centerX = calibrateAxis(PIN_JOYSTICK_X, JOYSTICK_CENTER_X);
    centerY = calibrateAxis(PIN_JOYSTICK_Y, JOYSTICK_CENTER_Y);

    filteredX = centerX;
    filteredY = centerY;

    rawButton = digitalRead(PIN_JOYSTICK_BUTTON) == LOW;
    button = rawButton;
    /* A button held during boot must not produce an event on release */
    longPressReported = button;
    rawButtonChangedAt = millis();
    buttonPressedAt = rawButtonChangedAt;

    Serial.printf("Joystick centre: X=%d Y=%d\n", centerX, centerY);
}

void Joystick::update()
{
    filteredX += (readAxis(PIN_JOYSTICK_X) - filteredX) * JOYSTICK_FILTER_ALPHA;
    filteredY += (readAxis(PIN_JOYSTICK_Y) - filteredY) * JOYSTICK_FILTER_ALPHA;

    x = getAxisValue(filteredX, centerX, JOYSTICK_XMIN_VALUE, JOYSTICK_XMAX_VALUE);
    y = getAxisValue(filteredY, centerY, JOYSTICK_YMIN_VALUE, JOYSTICK_YMAX_VALUE);

    updateButton(millis());
    updateFlick();

#if DEBUG
    Serial.printf("Joystick: X=%.2f Y=%.2f Button=%d\n", x, y, button);
#endif
}

float Joystick::getX() const
{
    return x;
}

float Joystick::getY() const
{
    return y;
}

bool Joystick::isButtonPressed() const
{
    return button;
}

ButtonEvent Joystick::takeButtonEvent()
{
    ButtonEvent event = pendingEvent;
    pendingEvent = ButtonEvent::None;
    return event;
}

int8_t Joystick::takeFlick()
{
    int8_t flick = pendingFlick;
    pendingFlick = 0;
    return flick;
}

void Joystick::updateFlick()
{
    const float fx = JOYSTICK_INVERT_X ? -x : x;

    if (fabsf(fx) < JOYSTICK_FLICK_RELEASE)
    {
        flickArmed = true;
        return;
    }

    if (flickArmed && fabsf(fx) > JOYSTICK_FLICK_THRESHOLD && fabsf(y) < JOYSTICK_FLICK_MAX_Y)
    {
        flickArmed = false;
        pendingFlick = fx > 0.0f ? 1 : -1;
    }
}

int Joystick::readAxis(uint8_t pin) const
{
    int sum = 0;
    for (int i = 0; i < JOYSTICK_OVERSAMPLING; i++)
    {
        sum += analogRead(pin);
    }
    return sum / JOYSTICK_OVERSAMPLING;
}

int Joystick::calibrateAxis(uint8_t pin, int fallback) const
{
    long sum = 0;
    for (int i = 0; i < JOYSTICK_CALIBRATION_SAMPLES; i++)
    {
        sum += analogRead(pin);
        delay(1);
    }
    int measured = sum / JOYSTICK_CALIBRATION_SAMPLES;

    if (abs(measured - fallback) > JOYSTICK_CALIBRATION_TOLERANCE)
    {
        Serial.printf("Joystick calibration on pin %d out of range (%d), using default %d\n",
                      pin, measured, fallback);
        return fallback;
    }

    return measured;
}

void Joystick::updateButton(unsigned long now)
{
    bool raw = digitalRead(PIN_JOYSTICK_BUTTON) == LOW;
    if (raw != rawButton)
    {
        rawButton = raw;
        rawButtonChangedAt = now;
    }

    if (rawButton != button && now - rawButtonChangedAt >= BUTTON_DEBOUNCE_MS)
    {
        button = rawButton;

        if (button)
        {
            buttonPressedAt = now;
            longPressReported = false;
        }
        else if (!longPressReported)
        {
            pendingEvent = ButtonEvent::ShortPress;
        }
    }

    if (button && !longPressReported && now - buttonPressedAt >= BUTTON_LONG_PRESS_MS)
    {
        longPressReported = true;
        pendingEvent = ButtonEvent::LongPress;
    }
}

float Joystick::getAxisValue(float rawValue, int center, int minValue, int maxValue)
{
    float delta = rawValue - center;
    float absDelta = fabsf(delta);

    if (absDelta <= JOYSTICK_DEADZONE)
    {
        return 0.0f;
    }

    int maxDelta = delta >= 0 ? (maxValue - center) : (center - minValue);
    if (maxDelta <= JOYSTICK_DEADZONE)
    {
        return 0.0f;
    }

    float value = (absDelta - JOYSTICK_DEADZONE) / (float)(maxDelta - JOYSTICK_DEADZONE);
    value = constrain(value, 0.0f, 1.0f);

    return delta >= 0 ? value : -value;
}

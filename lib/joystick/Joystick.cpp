#include "Joystick.h"
#include "board.h"
#include "defaults.h"

void Joystick::begin(int fallbackX, int fallbackY)
{
    pinMode(PIN_JOYSTICK_X, INPUT);
    pinMode(PIN_JOYSTICK_Y, INPUT);
    pinMode(PIN_JOYSTICK_BUTTON, INPUT_PULLUP);

    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);

    centerX = calibrateAxis(PIN_JOYSTICK_X, fallbackX);
    centerY = calibrateAxis(PIN_JOYSTICK_Y, fallbackY);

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
    if (invertY)
    {
        y = -y;
    }

    updateArming(millis());
    updateButton(millis());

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

int Joystick::readAxis(uint8_t pin) const
{
    int sum = 0;
    for (int i = 0; i < JOYSTICK_OVERSAMPLING; i++)
    {
        sum += analogRead(pin);
    }
    return sum / JOYSTICK_OVERSAMPLING;
}

void Joystick::calibrate()
{
    centerX = measureAxis(PIN_JOYSTICK_X);
    centerY = measureAxis(PIN_JOYSTICK_Y);
    filteredX = centerX;
    filteredY = centerY;
    Serial.printf("Joystick centre calibrated: X=%d Y=%d\n", centerX, centerY);
}

void Joystick::setDeadzone(float fraction)
{
    deadzone = constrain(fraction, 0.0f, 0.5f);
}

void Joystick::setInvertY(bool invert)
{
    invertY = invert;
}

int Joystick::measureAxis(uint8_t pin) const
{
    long sum = 0;
    for (int i = 0; i < JOYSTICK_CALIBRATION_SAMPLES; i++)
    {
        sum += analogRead(pin);
        delay(1);
    }
    return sum / JOYSTICK_CALIBRATION_SAMPLES;
}

int Joystick::calibrateAxis(uint8_t pin, int fallback) const
{
    int measured = measureAxis(pin);

    if (abs(measured - fallback) > JOYSTICK_CALIBRATION_TOLERANCE)
    {
        Serial.printf("Joystick calibration on pin %d out of range (%d), using default %d\n",
                      pin, measured, fallback);
        return fallback;
    }

    return measured;
}

/* After a start the stick must first rest in the centre. Otherwise a stick that
 * is held, unplugged or badly supplied would move the axis on its own. */
void Joystick::updateArming(unsigned long now)
{
    if (armed)
    {
        return;
    }
    if (y != 0.0f)
    {
        neutralSince = 0;
        if (!notNeutralReported)
        {
            notNeutralReported = true;
            Serial.printf("Joystick: not in the centre (Y=%d, centre %d), motion blocked\n", (int)filteredY, centerY);
        }
    }
    else if (neutralSince == 0)
    {
        neutralSince = now | 1;
    }
    else if (now - neutralSince >= JOYSTICK_ARM_MS)
    {
        armed = true;
        Serial.println("Joystick: ready");
    }
    y = 0.0f;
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

float Joystick::getAxisValue(float rawValue, int center, int minValue, int maxValue) const
{
    const float delta = rawValue - center;
    const int maxDelta = delta >= 0 ? (maxValue - center) : (center - minValue);
    if (maxDelta <= 0)
    {
        return 0.0f;
    }

    /* Deflection 0..1, dead zone removed */
    const float n = fabsf(delta) / (float)maxDelta;
    if (n <= deadzone || deadzone >= 1.0f)
    {
        return 0.0f;
    }

    float value = (n - deadzone) / (1.0f - deadzone);
    value = constrain(value, 0.0f, 1.0f);

    return delta >= 0 ? value : -value;
}

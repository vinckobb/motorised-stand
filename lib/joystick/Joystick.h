#pragma once

#include <Arduino.h>

enum class ButtonEvent
{
    None,
    ShortPress,
    LongPress
};

class Joystick
{
public:
    /* Measures the axis centres; the joystick must not be touched */
    void begin();
    void update();

    /* Normalised axis values in -1..1 with deadzone applied */
    float getX() const;
    float getY() const;

    bool isButtonPressed() const;

    /* Returns the next button event (once) */
    ButtonEvent takeButtonEvent();

    /* Returns the next sideways flick (once): +1 = right, -1 = left, 0 = none */
    int8_t takeFlick();

private:
    int readAxis(uint8_t pin) const;
    int calibrateAxis(uint8_t pin, int fallback) const;
    void updateButton(unsigned long now);
    void updateFlick();

    static float getAxisValue(float rawValue, int center, int minValue, int maxValue);

    int centerX = 0;
    int centerY = 0;

    float filteredX = 0.0f;
    float filteredY = 0.0f;

    float x = 0.0f;
    float y = 0.0f;

    /* Button state */
    bool rawButton = false;
    bool button = false;
    bool longPressReported = false;
    unsigned long rawButtonChangedAt = 0;
    unsigned long buttonPressedAt = 0;
    ButtonEvent pendingEvent = ButtonEvent::None;

    /* Flick state: armed once X has returned to centre */
    bool flickArmed = false;
    int8_t pendingFlick = 0;
};

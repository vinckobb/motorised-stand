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
    /* Measures the axis centres; the joystick must not be touched. The
     * fallback centres are used if the measurement is far off (joystick held
     * during boot). */
    void begin(int fallbackX, int fallbackY);
    void update();

    /* Measures the centres again (diagnostics, the joystick must not be
     * touched). Blocks for about 2 x JOYSTICK_CALIBRATION_SAMPLES ms. */
    void calibrate();

    /* Dead zone as a fraction of the deflection (0..0.5) */
    void setDeadzone(float fraction);
    void setInvertY(bool invert);

    int rawX() const { return (int)filteredX; }
    int rawY() const { return (int)filteredY; }
    int centerXValue() const { return centerX; }
    int centerYValue() const { return centerY; }

    /* Normalised axis values in -1..1 with deadzone applied */
    float getX() const;
    float getY() const;

    bool isButtonPressed() const;

    /* Returns the next button event (once) */
    ButtonEvent takeButtonEvent();

private:
    int readAxis(uint8_t pin) const;
    int calibrateAxis(uint8_t pin, int fallback) const;
    int measureAxis(uint8_t pin) const;
    void updateButton(unsigned long now);
    void updateArming(unsigned long now);

    bool armed = false;
    bool notNeutralReported = false;
    unsigned long neutralSince = 0;

    float getAxisValue(float rawValue, int center, int minValue, int maxValue) const;

    float deadzone = 0.1f;
    bool invertY = false;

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
};

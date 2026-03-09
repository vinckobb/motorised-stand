#pragma once

#include <Arduino.h>

class Joystick
{
public:
    void begin();
    void update();
    
    float getX();
    float getY();
    bool isButtonPressed();

private:
    float x;
    float y;
    bool button;

    float getAxisValue(int rawValue, int center, int minValue, int maxValue);
};

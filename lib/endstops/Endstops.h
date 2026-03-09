#pragma once

#include <Arduino.h>

class Endstops
{
public:
    void begin();
    void update();
    
    bool topTriggered();
    bool bottomTriggered();

private:
    bool topLimit;
    bool bottomLimit;
};

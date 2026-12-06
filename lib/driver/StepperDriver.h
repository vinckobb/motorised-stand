#pragma once

#include <Arduino.h>
#include <TMCStepper.h>

/* TMC2209 configuration and monitoring over single-wire UART.
 *
 * The driver only answers when motor power (VM) is present, so the
 * configuration is retried until it responds. If the driver resets (e.g. motor
 * power was interrupted) the configuration is applied again automatically.
 * Over-temperature and short-circuit flags are reported as a fault.
 *
 * With DRIVER_UART_ENABLED false the driver runs standalone: it is always
 * reported as ready and no faults are detected. */
class StepperDriver
{
public:
    StepperDriver();

    void begin();
    void update();

    /* Driver responded and was configured */
    bool isReady() const;

    bool hasFault() const;
    const char *faultText() const;
    /* Short display text (two lines, max. 16 characters each) */
    const char *faultLine1() const;
    const char *faultLine2() const;

    /* Clears the latched fault and configures the driver again */
    void clearFault();

private:
    bool configure();
    void checkStatus();
    void setFault(const char *text, const char *line1, const char *line2);

    TMC2209Stepper driver;

    bool ready = false;
    bool overTempWarning = false;
    const char *fault = nullptr;
    const char *line1 = "";
    const char *line2 = "";
    unsigned long lastCheck = 0;
};

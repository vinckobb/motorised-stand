#pragma once

#include <Arduino.h>
#include <TMCStepper.h>

/* TMC2209 configuration and monitoring over single-wire UART.
 *
 * The UART link is a setting (Settings > Driver > UART link). With it off
 * the driver runs standalone (current from VREF, microsteps from MS1/MS2):
 * it is always ready and no faults are detected.
 *
 * With it on, the driver only answers when motor power (VM) is present, so
 * the configuration is retried until it responds. If the driver resets
 * (e.g. motor power was interrupted) the configuration is applied again.
 * Over-temperature and short circuits are latched as a fault; a lost link
 * after the driver had answered is reported once (noReplyEvent()). */
class StepperDriver
{
public:
    enum class State : uint8_t
    {
        Ok = 0,
        Fault = 1,
        NoReply = 2,
        UartOff = 3
    };

    enum class FaultCode : uint8_t
    {
        OverTemperature = 0,
        Short = 1,
        NoReply = 2,
        Other = 3
    };

    StepperDriver();

    void begin();
    void update();

    /* Runtime configuration (applied at once when the link is up) */
    void setUartEnabled(bool enabled);
    void setCurrent(uint16_t runMilliAmps, uint8_t holdPercent);
    void setSpreadCycle(bool spread);
    void setMicrosteps(uint16_t microsteps);

    bool uartEnabled() const { return uart; }

    /* Driver can run the motor (standalone, or configured over UART) */
    bool isReady() const;
    State state() const;
    /* 0 < 120 C, 1 > 120 C, 2 > 143 C (always 0 without UART) */
    uint8_t temperature() const { return temp; }

    bool hasFault() const;
    FaultCode faultCode() const { return code; }
    const char *faultText() const;

    /* true once when the driver stopped answering after it had answered */
    bool takeNoReplyEvent();

    /* Clears the latched fault and configures the driver again */
    void clearFault();

private:
    bool configure();
    void checkStatus();
    void setFault(const char *text, FaultCode c);

    TMC2209Stepper driver;

    bool uart = false;
    bool serialStarted = false;
    uint16_t runCurrent = 800;
    uint8_t holdPercent = 50;
    bool spreadCycle = false;
    uint16_t microsteps = 16;

    bool ready = false;
    bool noReplyEvent = false;
    uint8_t temp = 0;
    const char *fault = nullptr;
    FaultCode code = FaultCode::Other;
    unsigned long lastCheck = 0;
};

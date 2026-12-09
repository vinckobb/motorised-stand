#include "StepperDriver.h"
#include "board.h"
#include "defaults.h"

namespace
{
constexpr uint8_t TMC2209_VERSION = 0x21;

/* GSTAT bits */
constexpr uint8_t GSTAT_RESET = 1 << 0;
constexpr uint8_t GSTAT_DRV_ERR = 1 << 1;
constexpr uint8_t GSTAT_UV_CP = 1 << 2;

/* DRV_STATUS bits */
constexpr uint32_t DRV_OT = 1UL << 1;
constexpr uint32_t DRV_S2GA = 1UL << 2;
constexpr uint32_t DRV_S2GB = 1UL << 3;
constexpr uint32_t DRV_S2VSA = 1UL << 4;
constexpr uint32_t DRV_S2VSB = 1UL << 5;
constexpr uint32_t DRV_T120 = 1UL << 8;
constexpr uint32_t DRV_T143 = 1UL << 9;
} // namespace

StepperDriver::StepperDriver()
    : driver(&Serial2, DRIVER_R_SENSE, DRIVER_ADDRESS)
{
}

void StepperDriver::begin()
{
    lastCheck = millis();
    if (!uart)
    {
        Serial.println("Driver: TMC2209 standalone (UART link off, current from VREF, microsteps from MS1/MS2)");
        return;
    }
    if (!configure())
    {
        Serial.println("Driver: TMC2209 not responding (motor power off or UART not connected), retrying");
    }
}

void StepperDriver::setUartEnabled(bool enabled)
{
    if (enabled == uart)
    {
        return;
    }
    uart = enabled;
    ready = false;
    temp = 0;
    lastCheck = 0;
    if (!uart && fault != nullptr && code == FaultCode::NoReply)
    {
        fault = nullptr;
    }
    Serial.printf("Driver: UART link %s\n", uart ? "on" : "off");
}

void StepperDriver::setCurrent(uint16_t runMilliAmps, uint8_t hold)
{
    if (runMilliAmps == runCurrent && hold == holdPercent)
    {
        return;
    }
    runCurrent = runMilliAmps;
    holdPercent = hold;
    if (uart && ready)
    {
        driver.rms_current(runCurrent, holdPercent / 100.0f);
    }
}

void StepperDriver::setSpreadCycle(bool spread)
{
    if (spread == spreadCycle)
    {
        return;
    }
    spreadCycle = spread;
    if (uart && ready)
    {
        driver.en_spreadCycle(spreadCycle);
    }
}

void StepperDriver::setMicrosteps(uint16_t m)
{
    if (m == microsteps)
    {
        return;
    }
    microsteps = m;
    if (uart && ready)
    {
        driver.microsteps(microsteps);
    }
}

void StepperDriver::update()
{
    if (!uart)
    {
        return;
    }

    const unsigned long now = millis();
    const unsigned long interval = ready ? DRIVER_CHECK_INTERVAL_MS : DRIVER_RETRY_INTERVAL_MS;
    if (lastCheck != 0 && now - lastCheck < interval)
    {
        return;
    }
    lastCheck = now;

    if (!ready)
    {
        configure();
        return;
    }

    checkStatus();
}

bool StepperDriver::configure()
{
    if (!serialStarted)
    {
        Serial2.begin(DRIVER_UART_BAUD, SERIAL_8N1, PIN_DRIVER_UART_RX, PIN_DRIVER_UART_TX);
        serialStarted = true;
    }

    driver.begin();

    const uint8_t version = driver.version();
    if (driver.CRCerror || version != TMC2209_VERSION)
    {
        ready = false;
        return false;
    }

    driver.pdn_disable(true);       /* PDN_UART pin is used for UART */
    driver.mstep_reg_select(true);  /* microsteps from register, not MS pins */
    driver.I_scale_analog(false);   /* current from register, not VREF pot */
    driver.toff(4);
    driver.blank_time(24);
    driver.rms_current(runCurrent, holdPercent / 100.0f);
    driver.iholddelay(8);
    driver.TPOWERDOWN(20);          /* ~0.4 s at standstill before hold current */
    driver.microsteps(microsteps);
    driver.intpol(true);            /* interpolate to 256 microsteps */

    driver.en_spreadCycle(spreadCycle);
    driver.pwm_autoscale(true);
    driver.pwm_autograd(true);
    driver.TPWMTHRS(0);             /* StealthChop at all speeds when enabled */

    /* Clear reset / error flags (write 1 to clear) */
    driver.GSTAT(GSTAT_RESET | GSTAT_DRV_ERR | GSTAT_UV_CP);

    ready = true;
    Serial.printf("Driver: TMC2209 configured (%u mA, hold %u %%, %u microsteps, %s)\n",
                  runCurrent, holdPercent, microsteps, spreadCycle ? "SpreadCycle" : "StealthChop");
    return true;
}

void StepperDriver::checkStatus()
{
    const uint8_t gstat = driver.GSTAT();
    if (driver.CRCerror)
    {
        /* No answer: motor power lost or wiring problem */
        Serial.println("Driver: communication lost, retrying");
        ready = false;
        temp = 0;
        noReplyEvent = true;
        return;
    }

    if (gstat & GSTAT_RESET)
    {
        /* Driver was reset (e.g. VM brown-out) and lost its configuration */
        Serial.println("Driver: reset detected, reconfiguring");
        configure();
        return;
    }

    const uint32_t status = driver.DRV_STATUS();
    if (driver.CRCerror)
    {
        return;
    }

    temp = (status & DRV_T143) ? 2 : ((status & DRV_T120) ? 1 : 0);

    if (status & DRV_OT)
    {
        setFault("over-temperature shutdown", FaultCode::OverTemperature);
    }
    else if (status & (DRV_S2GA | DRV_S2GB | DRV_S2VSA | DRV_S2VSB))
    {
        setFault("short circuit", FaultCode::Short);
    }
    else if (gstat & GSTAT_DRV_ERR)
    {
        setFault("driver error", FaultCode::Other);
    }
}

void StepperDriver::setFault(const char *text, FaultCode c)
{
    if (fault == nullptr)
    {
        fault = text;
        code = c;
        Serial.printf("Driver: FAULT - %s\n", text);
    }
}

bool StepperDriver::isReady() const
{
    return !uart || ready;
}

StepperDriver::State StepperDriver::state() const
{
    if (fault != nullptr)
    {
        return State::Fault;
    }
    if (!uart)
    {
        return State::UartOff;
    }
    return ready ? State::Ok : State::NoReply;
}

bool StepperDriver::hasFault() const
{
    return fault != nullptr;
}

const char *StepperDriver::faultText() const
{
    return fault ? fault : "";
}

bool StepperDriver::takeNoReplyEvent()
{
    const bool e = noReplyEvent;
    noReplyEvent = false;
    return e;
}

void StepperDriver::clearFault()
{
    fault = nullptr;
    if (uart)
    {
        configure();
    }
}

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
constexpr uint32_t DRV_OTPW = 1UL << 0;
constexpr uint32_t DRV_OT = 1UL << 1;
constexpr uint32_t DRV_S2GA = 1UL << 2;
constexpr uint32_t DRV_S2GB = 1UL << 3;
constexpr uint32_t DRV_S2VSA = 1UL << 4;
constexpr uint32_t DRV_S2VSB = 1UL << 5;
} // namespace

StepperDriver::StepperDriver()
    : driver(&Serial2, DRIVER_R_SENSE, DRIVER_ADDRESS)
{
}

void StepperDriver::begin()
{
#if !DRIVER_UART_ENABLED
    /* Standalone mode: nothing to configure or monitor */
    ready = true;
    Serial.printf("Driver: TMC2209 standalone (UART disabled, %d microsteps from MS1/MS2, current from VREF)\n",
                  STEPPER_MICROSTEPS);
    return;
#endif

    Serial2.begin(DRIVER_UART_BAUD, SERIAL_8N1, PIN_DRIVER_UART_RX, PIN_DRIVER_UART_TX);

    if (!configure())
    {
        Serial.println("Driver: TMC2209 not responding (motor power off or UART not connected), retrying");
    }
    lastCheck = millis();
}

void StepperDriver::update()
{
#if !DRIVER_UART_ENABLED
    return;
#endif

    const unsigned long now = millis();
    const unsigned long interval = ready ? DRIVER_CHECK_INTERVAL_MS : DRIVER_RETRY_INTERVAL_MS;

    if (now - lastCheck < interval)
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
    driver.rms_current(DRIVER_RUN_CURRENT_MA, DRIVER_HOLD_MULTIPLIER);
    driver.iholddelay(8);
    driver.TPOWERDOWN(20);          /* ~0.4 s at standstill before hold current */
    driver.microsteps(STEPPER_MICROSTEPS);
    driver.intpol(true);            /* interpolate to 256 microsteps */

    driver.en_spreadCycle(!DRIVER_STEALTHCHOP);
    driver.pwm_autoscale(true);
    driver.pwm_autograd(true);
    driver.TPWMTHRS(0);             /* StealthChop at all speeds when enabled */

    /* Clear reset / error flags (write 1 to clear) */
    driver.GSTAT(GSTAT_RESET | GSTAT_DRV_ERR | GSTAT_UV_CP);

    ready = true;
    Serial.printf("Driver: TMC2209 configured (%d mA, %d microsteps, %s)\n",
                  DRIVER_RUN_CURRENT_MA, STEPPER_MICROSTEPS,
                  DRIVER_STEALTHCHOP ? "StealthChop" : "SpreadCycle");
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

    if (status & DRV_OT)
    {
        setFault("over-temperature shutdown", "DRIVER", "OVERHEAT");
    }
    else if (status & (DRV_S2GA | DRV_S2GB))
    {
        setFault("short to GND", "SHORT TO", "GROUND");
    }
    else if (status & (DRV_S2VSA | DRV_S2VSB))
    {
        setFault("short to supply", "SHORT TO", "SUPPLY");
    }
    else if (gstat & GSTAT_DRV_ERR)
    {
        setFault("driver error", "DRIVER", "ERROR");
    }

    const bool warning = status & DRV_OTPW;
    if (warning && !overTempWarning)
    {
        Serial.println("Driver: over-temperature warning");
    }
    overTempWarning = warning;
}

void StepperDriver::setFault(const char *text, const char *l1, const char *l2)
{
    if (fault == nullptr)
    {
        fault = text;
        line1 = l1;
        line2 = l2;
        Serial.printf("Driver: FAULT - %s\n", text);
    }
}

bool StepperDriver::isReady() const
{
    return ready;
}

bool StepperDriver::hasFault() const
{
    return fault != nullptr;
}

const char *StepperDriver::faultText() const
{
    return fault ? fault : "";
}

const char *StepperDriver::faultLine1() const
{
    return line1;
}

const char *StepperDriver::faultLine2() const
{
    return line2;
}

void StepperDriver::clearFault()
{
    fault = nullptr;
#if DRIVER_UART_ENABLED
    configure();
#endif
}

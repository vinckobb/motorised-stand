#pragma once

#include <Arduino.h>
#include <Preferences.h>

/* User settings (docs/display-spec.md, section 6) and the small state that
 * survives a restart (stored positions, last position, slider, mode,
 * joystick centre).
 *
 * Settings are integers scaled as shown on the display (e.g. 0.01 mm/s).
 * A changed setting applies at once; it is written to NVS only by save().
 * The other state is written by service() when it changes, at most once per
 * PERSIST_INTERVAL_MS. */

namespace Setting
{
enum : uint8_t
{
    SpeedCoarse = 0,
    AccelCoarse = 1,
    SpeedFine = 2,
    AccelFine = 3,
    SpeedMicro = 4,
    AccelMicro = 5,
    Deceleration = 6,
    TravelSpeed = 7,
    JoyDeadzone = 8,
    JoyCurve = 9,      /* 0 LIN, 1 EXPO */
    MotorInvert = 10,  /* 0 NORMAL, 1 INVERT */
    JoyInvert = 11,    /* 0 NORMAL, 1 INVERT */
    StepsPerRev = 16,
    Microsteps = 17,
    Lead = 18,         /* 0.01 mm */
    Travel = 19,       /* 0.1 mm */
    Margin = 20,       /* 0.01 mm */
    ZUp = 21,          /* positive Z: 0 DOWN, 1 UP */
    Backlash = 22,     /* um */
    BacklashComp = 23, /* 0 OFF, 1 ON */
    Approach = 24,     /* approach target from: 0 TOP, 1 BOTTOM */
    HomeAtBoot = 32,
    HomeDown = 33,     /* 0 UP, 1 DOWN */
    HomeFast = 34,     /* 0.01 mm/s */
    HomeSlow = 35,
    HomeAccel = 36,    /* 0.1 mm/s^2 */
    HomeBackoff = 37,  /* 0.01 mm */
    HomeMaxTravel = 38, /* mm */
    HomeAfter = 39,    /* 0 STAY, 1 LAST */
    Park = 40,         /* um, int32 */
    Uart = 48,
    RunCurrent = 49,   /* mA */
    HoldCurrent = 50,  /* % */
    SpreadCycle = 51,  /* 0 STEALTH, 1 SPREAD */
    Language = 56,     /* 0 SK, 1 EN */
    Brightness = 57,
    KeySound = 58,
    DimAfter = 59,     /* s, 0 = never */
    LimitSound = 60,
    DimBrightness = 61,
    Count = 64
};
}

struct SettingDef
{
    uint8_t index;
    const char *key;
    int32_t def;
    int32_t min;
    int32_t max;
    uint8_t decimals;
    uint8_t options; /* 0 = number, else number of option segments */
};

class Settings
{
public:
    static constexpr uint8_t SLOTS = 6;
    static constexpr int32_t EMPTY = INT32_MIN;

    void begin();

    /* --- Settings --------------------------------------------------- */

    /* nullptr for an unused index */
    static const SettingDef *def(uint8_t index);
    /* Numeric settings in the order of keypad page 17 (VP 0x1218) */
    static uint8_t keypadCount();
    static uint8_t keypadIndex(uint8_t k);
    static int keypadPosition(uint8_t index);

    int32_t get(uint8_t index) const;
    /* Checks the range (including the rules between settings) */
    bool valid(uint8_t index, int32_t value) const;
    /* Sets the value if valid; returns false otherwise */
    bool set(uint8_t index, int32_t value);

    uint8_t unsavedCount() const;
    void save();
    /* Back to the last saved values */
    void discard();
    /* Dumps all values to the serial port */
    void exportTo(Print &out) const;
    /* Erases the whole namespace (the caller restarts) */
    void factoryReset();

    /* --- State outside the settings save ------------------------------ */

    int32_t slot(uint8_t i) const { return slots[i]; }
    void setSlot(uint8_t i, int32_t um);

    int32_t lastPosition() const { return lastPos; }
    void setLastPosition(int32_t um);

    uint8_t slider() const { return sliderPct; }
    void setSlider(uint8_t pct);

    uint8_t mode() const { return motionMode; }
    void setMode(uint8_t m);

    bool hasJoystickCenter() const { return joyCx > 0 && joyCy > 0; }
    int joystickCenterX() const { return joyCx; }
    int joystickCenterY() const { return joyCy; }
    void setJoystickCenter(int x, int y);

    /* Writes changed state to NVS (rate limited unless force) */
    void service(unsigned long now, bool force = false);

private:
    void loadSettings();
    void markState();

    Preferences prefs;
    int32_t values[Setting::Count] = {};
    int32_t saved[Setting::Count] = {};

    int32_t slots[SLOTS] = {EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY};
    int32_t lastPos = EMPTY;
    uint8_t sliderPct = 100;
    uint8_t motionMode = 0;
    int joyCx = 0;
    int joyCy = 0;

    bool stateDirty = false;
    unsigned long lastPersist = 0;
};

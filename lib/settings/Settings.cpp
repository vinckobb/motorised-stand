#include "Settings.h"
#include "defaults.h"

namespace
{
constexpr const char *NAMESPACE = "stand";
constexpr int32_t LAYOUT_VERSION = 1;
constexpr unsigned long PERSIST_INTERVAL_MS = 2000;

/* docs/display-spec.md, section 6. Values are scaled as shown on the display. */
const SettingDef DEFS[] = {
    {0, "v_coarse", 500, 10, 1000, 2, 0},
    {1, "a_coarse", 100, 10, 500, 1, 0},
    {2, "v_fine", 80, 5, 500, 2, 0},
    {3, "a_fine", 40, 5, 500, 1, 0},
    {4, "v_micro", 10, 1, 100, 2, 0},
    {5, "a_micro", 20, 5, 500, 1, 0},
    {6, "decel", 200, 10, 1000, 1, 0},
    {7, "v_travel", 300, 10, 1000, 2, 0},
    {8, "joy_dz", 10, 0, 30, 0, 0},
    {9, "joy_curve", 1, 0, 1, 0, 2},
    {10, "mot_inv", 0, 0, 1, 0, 2},
    {11, "joy_inv", 0, 0, 1, 0, 2},
    {16, "steps_rev", 200, 200, 400, 0, 0},
    {17, "usteps", 16, 1, 256, 0, 0},
    {18, "lead", 800, 50, 4000, 2, 0},
    {19, "travel", 400, 50, 5000, 1, 0},
    {20, "margin", 100, 0, 1000, 2, 0},
    {21, "z_down", 0, 0, 1, 0, 2},
    {22, "backlash", 80, 0, 1000, 3, 0},
    {23, "bl_comp", 1, 0, 1, 0, 2},
    {24, "approach", 0, 0, 1, 0, 2},
    {32, "home_boot", 0, 0, 1, 0, 2},
    {33, "home_dir", 0, 0, 1, 0, 2},
    {34, "h_fast", 400, 50, 1000, 2, 0},
    {35, "h_slow", 40, 5, 200, 2, 0},
    {36, "h_acc", 100, 10, 500, 1, 0},
    {37, "h_backoff", 400, 150, 2000, 2, 0},
    {38, "h_max", 60, 10, 1000, 0, 0},
    {39, "h_after", 0, 0, 1, 0, 2},
    {40, "park", 1000, 0, 500000, 3, 0}, /* also <= travel */
    {48, "uart", 0, 0, 1, 0, 2},
    {49, "i_run", 800, 100, 1500, 0, 0},
    {50, "i_hold", 50, 0, 100, 0, 0},
    {51, "stealth", 0, 0, 1, 0, 2},
    {56, "lang", 0, 0, 1, 0, 2},
    {57, "bright", 80, 10, 100, 0, 0},
    {58, "key_snd", 1, 0, 1, 0, 2},
    {59, "dim_s", 60, 0, 3600, 0, 0},
    {60, "lim_snd", 1, 0, 1, 0, 2},
    {61, "bright_dim", 10, 0, 100, 0, 0},
};

/* Keypad page 17 order (tools/dwin/pages.py KEYPAD_SETTINGS) */
const uint8_t KEYPAD[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 16, 17, 18, 19, 20, 22,
                          34, 35, 36, 37, 38, 40, 49, 50, 57, 59, 61};

const char *slotKey(uint8_t i)
{
    static const char *const KEYS[] = {"slot0", "slot1", "slot2", "slot3", "slot4", "slot5"};
    return KEYS[i];
}
} // namespace

const SettingDef *Settings::def(uint8_t index)
{
    for (const SettingDef &d : DEFS)
    {
        if (d.index == index)
        {
            return &d;
        }
    }
    return nullptr;
}

uint8_t Settings::keypadCount()
{
    return sizeof(KEYPAD);
}

uint8_t Settings::keypadIndex(uint8_t k)
{
    return KEYPAD[k];
}

int Settings::keypadPosition(uint8_t index)
{
    for (uint8_t k = 0; k < sizeof(KEYPAD); k++)
    {
        if (KEYPAD[k] == index)
        {
            return k;
        }
    }
    return -1;
}

void Settings::begin()
{
    prefs.begin(NAMESPACE, false);

    if (prefs.getInt("ver", 0) != LAYOUT_VERSION)
    {
        /* New or incompatible layout: start from the defaults */
        prefs.clear();
        prefs.putInt("ver", LAYOUT_VERSION);
    }

    loadSettings();

    for (uint8_t i = 0; i < SLOTS; i++)
    {
        slots[i] = prefs.getInt(slotKey(i), EMPTY);
    }
    lastPos = prefs.getInt("last_pos", EMPTY);
    sliderPct = constrain(prefs.getInt("v_slider", 100), 0, 100);
    motionMode = constrain(prefs.getInt("mode", 0), 0, 2);
    joyCx = prefs.getInt("joy_cx", 0);
    joyCy = prefs.getInt("joy_cy", 0);
}

void Settings::loadSettings()
{
    for (const SettingDef &d : DEFS)
    {
        int32_t v = prefs.getInt(d.key, d.def);
        if (v < d.min || v > d.max)
        {
            v = d.def;
        }
        values[d.index] = v;
    }
    /* Rules between settings (e.g. a park position beyond a shorter travel) */
    for (const SettingDef &d : DEFS)
    {
        if (!valid(d.index, values[d.index]))
        {
            values[d.index] = d.def;
        }
    }
    memcpy(saved, values, sizeof(values));
}

int32_t Settings::get(uint8_t index) const
{
    return index < Setting::Count ? values[index] : 0;
}

bool Settings::valid(uint8_t index, int32_t v) const
{
    const SettingDef *d = def(index);
    if (d == nullptr || v < d->min || v > d->max)
    {
        return false;
    }

    switch (index)
    {
    case Setting::StepsPerRev:
        return v == 200 || v == 400;
    case Setting::Microsteps:
        return (v & (v - 1)) == 0;
    case Setting::HomeBackoff:
        /* back-off >= switch margin + 0.5 mm */
        return v >= values[Setting::Margin] + 50;
    case Setting::Margin:
        return values[Setting::HomeBackoff] >= v + 50;
    case Setting::Park:
        /* 0 .. travel (travel in 0.1 mm, park in um) */
        return v <= values[Setting::Travel] * 100;
    case Setting::Travel:
        return values[Setting::Park] <= v * 100;
    default:
        return true;
    }
}

bool Settings::set(uint8_t index, int32_t value)
{
    if (!valid(index, value))
    {
        return false;
    }
    values[index] = value;
    return true;
}

uint8_t Settings::unsavedCount() const
{
    uint8_t n = 0;
    for (const SettingDef &d : DEFS)
    {
        if (values[d.index] != saved[d.index])
        {
            n++;
        }
    }
    return n;
}

void Settings::save()
{
    for (const SettingDef &d : DEFS)
    {
        if (values[d.index] != saved[d.index])
        {
            prefs.putInt(d.key, values[d.index]);
        }
    }
    memcpy(saved, values, sizeof(values));
    Serial.println("Settings: saved");
}

void Settings::discard()
{
    memcpy(values, saved, sizeof(values));
    Serial.println("Settings: changes discarded");
}

void Settings::exportTo(Print &out) const
{
    out.printf("# motorised stand settings, firmware %s\n", FIRMWARE_VERSION);
    for (const SettingDef &d : DEFS)
    {
        int32_t v = values[d.index];
        if (d.decimals == 0)
        {
            out.printf("%-10s = %ld", d.key, (long)v);
        }
        else
        {
            int32_t scale = 1;
            for (uint8_t i = 0; i < d.decimals; i++)
            {
                scale *= 10;
            }
            out.printf("%-10s = %s%ld.%0*ld", d.key, v < 0 ? "-" : "", (long)(labs(v) / scale),
                       d.decimals, (long)(labs(v) % scale));
        }
        out.println(values[d.index] != saved[d.index] ? "   (unsaved)" : "");
    }
    for (uint8_t i = 0; i < SLOTS; i++)
    {
        if (slots[i] == EMPTY)
        {
            out.printf("slot%u      = empty\n", i);
        }
        else
        {
            out.printf("slot%u      = %ld um\n", i, (long)slots[i]);
        }
    }
    out.printf("v_slider   = %u %%\n", sliderPct);
}

void Settings::factoryReset()
{
    prefs.clear();
    Serial.println("Settings: factory reset, NVS erased");
}

void Settings::markState()
{
    stateDirty = true;
}

void Settings::setSlot(uint8_t i, int32_t um)
{
    if (i < SLOTS && slots[i] != um)
    {
        slots[i] = um;
        markState();
    }
}

void Settings::setLastPosition(int32_t um)
{
    if (lastPos != um)
    {
        lastPos = um;
        markState();
    }
}

void Settings::setSlider(uint8_t pct)
{
    pct = min<uint8_t>(pct, 100);
    if (sliderPct != pct)
    {
        sliderPct = pct;
        markState();
    }
}

void Settings::setMode(uint8_t m)
{
    if (m <= 2 && motionMode != m)
    {
        motionMode = m;
        markState();
    }
}

void Settings::setJoystickCenter(int x, int y)
{
    joyCx = x;
    joyCy = y;
    markState();
}

void Settings::service(unsigned long now, bool force)
{
    if (!stateDirty || (!force && now - lastPersist < PERSIST_INTERVAL_MS))
    {
        return;
    }
    lastPersist = now;
    stateDirty = false;

    /* Preferences skips nothing by itself; compare to avoid flash wear */
    for (uint8_t i = 0; i < SLOTS; i++)
    {
        if (prefs.getInt(slotKey(i), EMPTY) != slots[i])
        {
            prefs.putInt(slotKey(i), slots[i]);
        }
    }
    if (prefs.getInt("last_pos", EMPTY) != lastPos)
    {
        prefs.putInt("last_pos", lastPos);
    }
    if (prefs.getInt("v_slider", 100) != sliderPct)
    {
        prefs.putInt("v_slider", sliderPct);
    }
    if (prefs.getInt("mode", 0) != motionMode)
    {
        prefs.putInt("mode", motionMode);
    }
    if (prefs.getInt("joy_cx", 0) != joyCx || prefs.getInt("joy_cy", 0) != joyCy)
    {
        prefs.putInt("joy_cx", joyCx);
        prefs.putInt("joy_cy", joyCy);
    }
}

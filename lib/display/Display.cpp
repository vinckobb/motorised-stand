#include "Display.h"
#include "BigDigits.h"
#include "board.h"

#include <SPI.h>
#include <string.h>

namespace
{
/* 5 px caps, close to the mock-up's small font */
const uint8_t *const SMALL = u8g2_font_04b_03_tr;
/* 7 px caps */
const uint8_t *const MEDIUM = u8g2_font_pressstart2p_8r;

constexpr int W = 128;
constexpr int H = 64;

const char *const HOUSE_FILLED[] = {
    "....#....",
    "...###...",
    "..#####..",
    ".#######.",
    "#########",
    ".###.###.",
    ".###.###.",
    ".#######.",
};
const char *const HOUSE_EMPTY[] = {
    "....#....",
    "...#.#...",
    "..#...#..",
    ".#.....#.",
    "#.......#",
    ".#.....#.",
    ".#..#..#.",
    ".#######.",
};
const char *const WARN[] = {
    ".....#.....",
    "....###....",
    "....#.#....",
    "...##.##...",
    "...##.##...",
    "..###.###..",
    "..#######..",
    ".####.####.",
    "###########",
};
const char *const PLUG[] = {
    "..#...#..",
    "..#...#..",
    "#########",
    "#########",
    ".#######.",
    "..#####..",
    "...###...",
    "....#....",
    "....#....",
    "....#....",
};

template <size_t N>
constexpr int rowsOf(const char *const (&)[N])
{
    return N;
}
} // namespace

Display::Display()
    : u8g2(U8G2_R0, PIN_LCD_CS, U8X8_PIN_NONE)
{
}

void Display::begin()
{
    startedAt = millis();

    /* The buzzer on the display board is not used yet: keep it silent */
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);

    /* Display init (SPI) also happens in the task so a missing display can
     * never delay startup */
    xTaskCreatePinnedToCore(taskEntry, "display", 4096, this, 1, nullptr, 0);
}

void Display::publish(const DisplayModel &model)
{
    portENTER_CRITICAL(&lock);
    memcpy(&shared, &model, sizeof(DisplayModel));
    hasModel = true;
    portEXIT_CRITICAL(&lock);
}

void Display::taskEntry(void *arg)
{
    static_cast<Display *>(arg)->task();
}

void Display::task()
{
    /* Start the SPI bus on our pins before U8g2 does: its own SPI.begin()
     * would claim the default MISO pin (GPIO 19, the buzzer). The ST7920 has
     * no data output, so no MISO is needed. */
    SPI.begin(PIN_LCD_SCK, -1, PIN_LCD_MOSI, -1);
    u8g2.setBusClock(DISPLAY_SPI_CLOCK);
    u8g2.begin();
    u8g2.setFontMode(1); /* transparent text, needed for inverted text */
    u8g2.setFontPosBaseline();

    DisplayModel current;
    DisplayModel last;
    memset(&last, 0, sizeof(last));
    bool rendered = false;

    for (;;)
    {
        bool have;
        portENTER_CRITICAL(&lock);
        memcpy(&current, &shared, sizeof(DisplayModel));
        have = hasModel;
        portEXIT_CRITICAL(&lock);

        const bool animated = current.screen == Screen::Boot || current.screen == Screen::DriverOffline;

        if (have && (!rendered || animated || memcmp(&current, &last, sizeof(DisplayModel)) != 0))
        {
            render(current, millis());
            memcpy(&last, &current, sizeof(DisplayModel));
            rendered = true;
        }

        vTaskDelay(pdMS_TO_TICKS(DISPLAY_REFRESH_MS));
    }
}

void Display::render(const DisplayModel &m, unsigned long now)
{
    u8g2.clearBuffer();
    u8g2.setDrawColor(1);

    switch (m.screen)
    {
    case Screen::Boot:
        drawBoot(now);
        break;
    case Screen::DriverOffline:
        drawDriverOffline(now);
        break;
    case Screen::Homing:
        drawHoming(m);
        break;
    case Screen::Limit:
        drawLimit(m);
        break;
    case Screen::Fault:
        drawFault(m);
        break;
    case Screen::HomingFailed:
        drawHomingFailed(m);
        break;
    case Screen::Main:
        switch (m.view)
        {
        case MainView::Travel:
            drawTravel(m);
            break;
        case MainView::Relative:
            drawRelative(m);
            break;
        default:
            drawNumber(m);
            break;
        }
        break;
    }

    u8g2.sendBuffer();
}

/* --- Main screens ------------------------------------------------------- */

void Display::drawNumber(const DisplayModel &m)
{
    drawModeChip(m, 0, 1);
    if (!m.homed)
    {
        textRight("NO REF", 114, 8, SMALL);
    }
    drawHomeIcon(m.homed, 118, 1);

    char value[16];
    formatMm(value, sizeof(value), zMm(m.position), false);
    const int width = bigTextWidth(value);
    if (width <= 96)
    {
        text("Z", 0, 38, MEDIUM);
    }
    bigText(value, 108 - width, 42);
    text("MM", 111, 42, SMALL);

    drawSpeedBar(m, 53);
}

void Display::drawTravel(const DisplayModel &m)
{
    /* Travel gauge, full height on the left */
    const int gx = 0, top = 2, bottom = 61;
    const int span = bottom - top - 4;

    if (m.blockedUp)
        u8g2.drawBox(gx, 0, 11, 3);
    else
        u8g2.drawHLine(gx, 0, 11);
    if (m.blockedDown)
        u8g2.drawBox(gx, 61, 11, 3);
    else
        u8g2.drawHLine(gx, 63, 11);

    u8g2.drawVLine(gx + 5, top + 2, bottom - top - 3);
    for (int i = 0; i <= 10; i++)
    {
        const int y = top + 2 + (span * i + 5) / 10;
        const bool major = i % 5 == 0;
        u8g2.drawHLine(gx + (major ? 2 : 4), y, major ? 7 : 3);
    }

    if (m.homed)
    {
        const float mm = m.position / STEPS_PER_MM;
        float depth = HOMING_TOWARDS_TOP ? -mm : DISPLAY_TRAVEL_MM - mm;
        float f = depth / DISPLAY_TRAVEL_MM;
        f = constrain(f, 0.0f, 1.0f);
        const int y = top + 2 + (int)(span * f + 0.5f);
        triangleRight(gx + 7, y, 5);
        u8g2.drawBox(gx + 1, y - 1, 9, 3);
        u8g2.setDrawColor(0);
        u8g2.drawPixel(gx + 5, y);
        u8g2.setDrawColor(1);
    }
    else
    {
        u8g2.setDrawColor(0);
        u8g2.drawBox(gx + 2, 26, 7, 11);
        u8g2.setDrawColor(1);
        text("?", gx + 3, 35, SMALL);
    }

    u8g2.drawVLine(15, 0, H);
    u8g2.drawHLine(16, 15, W - 16);

    /* Right column */
    text(m.fine ? "FINE" : "COARSE", 20, 11, MEDIUM);
    drawHomeIcon(m.homed, 118, 3);

    char value[16];
    formatMm(value, sizeof(value), zMm(m.position), false);
    bigText(value, W - bigTextWidth(value), 38);
    text("Z", 20, 46, SMALL);
    textRight("MM", 127, 46, SMALL);
    u8g2.drawHLine(16, 50, W - 16);

    char speed[24];
    float v = m.velocity / STEPS_PER_MM;
    if (Z_POSITIVE_DOWN)
    {
        v = -v;
    }
    if (fabsf(v) < 0.0005f)
    {
        snprintf(speed, sizeof(speed), "0.000 MM/S");
    }
    else
    {
        snprintf(speed, sizeof(speed), "%+.3f MM/S", v);
    }
    text("V", 20, 61, SMALL);
    textRight(speed, 127, 61, SMALL);
}

void Display::drawRelative(const DisplayModel &m)
{
    chip("REL", 0, 1);

    char abs[24], value[16];
    formatMm(value, sizeof(value), zMm(m.position), false);
    snprintf(abs, sizeof(abs), "ABS %s", value);
    textRight(abs, 127, 8, SMALL);

    /* Delta symbol */
    const int dx = 0, dy = 26;
    for (int j = 0; j < 12; j++)
    {
        u8g2.drawPixel(dx + 6 - j / 2, dy + j);
        u8g2.drawPixel(dx + 6 + j / 2, dy + j);
    }
    u8g2.drawHLine(dx, dy + 12, 13);
    u8g2.drawHLine(dx + 1, dy + 11, 11);

    const float d = zMm(m.position) - zMm(m.relativeZero);
    formatMm(value, sizeof(value), d, true);
    bigText(value, W - bigTextWidth(value), 40);
    textRight("MM", 127, 50, SMALL);

    u8g2.drawHLine(0, 53, W);
    text("JOY < ZERO", 0, 62, SMALL);

    char um[16];
    snprintf(um, sizeof(um), "%+ld UM", lroundf(d * 1000.0f));
    textRight(um, 127, 62, SMALL);
}

/* --- Status screens ----------------------------------------------------- */

void Display::drawBoot(unsigned long now)
{
    text("Z-STAGE", 0, 10, MEDIUM);
    textRight("V" FIRMWARE_VERSION, 127, 10, SMALL);
    textCenter("CALIBRATING", 64, 31, SMALL);
    textCenter("JOYSTICK", 64, 40, SMALL);

    u8g2.drawFrame(14, 48, 100, 7);
    float p = (float)(now - startedAt) / DISPLAY_SPLASH_MS;
    p = constrain(p, 0.0f, 1.0f);
    const int len = (int)(96 * p);
    if (len > 0)
    {
        u8g2.drawBox(16, 50, len, 3);
    }
    textCenter("HANDS OFF", 64, 63, SMALL);
}

void Display::drawDriverOffline(unsigned long now)
{
    text("DRIVER", 0, 10, MEDIUM);
    const int dots = 1 + (now / 600) % 3;
    static const char *const DOTS[] = {".", "..", "..."};
    text(DOTS[dots - 1], 50, 10, MEDIUM);

    bitmap(PLUG, rowsOf(PLUG), 2, 24);
    text("TMC2209", 18, 28, SMALL);
    text("NOT RESPONDING", 18, 37, SMALL);
    u8g2.drawHLine(0, 44, W);
    text("SWITCH ON MOTOR", 0, 54, SMALL);
    text("POWER 12-24V", 0, 63, SMALL);
}

void Display::drawHoming(const DisplayModel &m)
{
    text("HOMING", 0, 10, MEDIUM);
    char step[8];
    snprintf(step, sizeof(step), "%u/3", m.homingStep);
    textRight(step, 127, 10, MEDIUM);

    static const char *const LABELS[] = {"FAST", "BACK", "SLOW"};
    for (int i = 0; i < 3; i++)
    {
        const int x = i * 43, w = 41;
        const int current = m.homingStep - 1;
        if (i < current)
        {
            u8g2.drawRBox(x, 19, w, 11, 1);
            textCenter(LABELS[i], x + w / 2, 27, SMALL, 0);
        }
        else if (i == current)
        {
            u8g2.drawRFrame(x, 19, w, 11, 1);
            u8g2.drawBox(x + 2, 21, w - 4, 7);
            textCenter(LABELS[i], x + w / 2, 27, SMALL, 0);
        }
        else
        {
            u8g2.drawRFrame(x, 19, w, 11, 1);
            textCenter(LABELS[i], x + w / 2, 27, SMALL);
        }
    }

    char value[16], line[24];
    formatMm(value, sizeof(value), zMm(m.position), false);
    snprintf(line, sizeof(line), "%s MM", value);
    text("Z", 0, 45, SMALL);
    textRight(line, 127, 45, SMALL);

    u8g2.drawHLine(0, 52, W);
    textCenter("PRESS = CANCEL", 64, 62, SMALL);
}

void Display::drawLimit(const DisplayModel &m)
{
    u8g2.drawBox(0, 0, W, 13);
    textCenter(m.limitTop ? "TOP LIMIT" : "BOTTOM LIMIT", 64, 10, MEDIUM, 0);

    if (m.limitTop)
    {
        u8g2.drawHLine(8, 18, 25);
        triangleUp(20, 21, 9);
        u8g2.drawBox(17, 30, 7, 8);
    }
    else
    {
        u8g2.drawBox(17, 20, 7, 8);
        triangleDown(20, 28, 9);
        u8g2.drawHLine(8, 39, 25);
    }
    text(m.limitTop ? "MOVE UP" : "MOVE DOWN", 42, 30, SMALL);
    text("BLOCKED", 42, 39, SMALL);

    u8g2.drawHLine(0, 48, W);
    char value[16], line[24];
    formatMm(value, sizeof(value), zMm(m.position), false);
    snprintf(line, sizeof(line), "%s MM", value);
    text("Z", 0, 60, SMALL);
    textRight(line, 127, 60, MEDIUM);
}

void Display::drawFault(const DisplayModel &m)
{
    bitmap(WARN, rowsOf(WARN), 0, 2);
    text("FAULT", 15, 11, MEDIUM);
    u8g2.drawHLine(0, 16, W);
    text(m.line1 ? m.line1 : "", 0, 31, MEDIUM);
    text(m.line2 ? m.line2 : "", 0, 41, MEDIUM);
    text("MOTOR DISABLED", 0, 51, SMALL);
    u8g2.drawRBox(0, 54, W, 10, 1);
    textCenter("HOLD = RESET", 64, 62, SMALL, 0);
}

void Display::drawHomingFailed(const DisplayModel &m)
{
    bitmap(WARN, rowsOf(WARN), 0, 2);
    text("HOMING", 15, 11, MEDIUM);
    textRight("ERROR", 127, 11, SMALL);
    u8g2.drawHLine(0, 16, W);
    text(m.line1 ? m.line1 : "", 0, 30, SMALL);
    text(m.line2 ? m.line2 : "", 0, 39, SMALL);
    text("POSITION UNKNOWN", 0, 51, SMALL);
    textCenter("PRESS = OK", 64, 62, SMALL);
}

/* --- Parts -------------------------------------------------------------- */

void Display::drawModeChip(const DisplayModel &m, int x, int y)
{
    chip(m.fine ? "FINE" : "COARSE", x, y);
}

void Display::drawHomeIcon(bool homed, int x, int y)
{
    if (homed)
    {
        bitmap(HOUSE_FILLED, rowsOf(HOUSE_FILLED), x, y);
    }
    else
    {
        bitmap(HOUSE_EMPTY, rowsOf(HOUSE_EMPTY), x, y);
    }
}

void Display::drawSpeedBar(const DisplayModel &m, int y)
{
    const int x0 = 12, x1 = 115, cx = 64, h = 9;
    const float maxSpeed = m.fine ? STEPPER_SPEED_PRECISE : STEPPER_SPEED_STANDARD;

    u8g2.drawFrame(x0, y, x1 - x0 + 1, h);
    u8g2.drawVLine(cx, y - 1, h + 2);

    float frac = m.velocity / maxSpeed;
    frac = constrain(frac, -1.0f, 1.0f);
    const int len = (int)(fabsf(frac) * (cx - x0 - 2) + 0.5f);
    /* Up = right, down = left */
    if (len > 0 && frac > 0.0f)
    {
        u8g2.drawBox(cx + 1, y + 2, len, h - 4);
    }
    else if (len > 0)
    {
        u8g2.drawBox(cx - len, y + 2, len, h - 4);
    }

    if (m.blockedDown)
    {
        u8g2.drawBox(0, y, 9, 9);
        cross(2, y + 2, 5, 0);
    }
    else
    {
        triangleDown(4, y + 2, 5);
    }

    if (m.blockedUp)
    {
        u8g2.drawBox(119, y, 9, 9);
        cross(121, y + 2, 5, 0);
    }
    else
    {
        triangleUp(123, y + 2, 5);
    }
}

/* --- Primitives --------------------------------------------------------- */

int Display::text(const char *s, int x, int y, const uint8_t *font, uint8_t color)
{
    u8g2.setFont(font);
    u8g2.setDrawColor(color);
    const int w = u8g2.drawStr(x, y, s);
    u8g2.setDrawColor(1);
    return w;
}

int Display::textWidth(const char *s, const uint8_t *font)
{
    u8g2.setFont(font);
    return u8g2.getStrWidth(s);
}

int Display::textRight(const char *s, int xr, int y, const uint8_t *font, uint8_t color)
{
    return text(s, xr + 1 - textWidth(s, font), y, font, color);
}

int Display::textCenter(const char *s, int cx, int y, const uint8_t *font, uint8_t color)
{
    return text(s, cx - textWidth(s, font) / 2, y, font, color);
}

int Display::chip(const char *s, int x, int y)
{
    const int w = textWidth(s, SMALL) + 5;
    u8g2.drawRBox(x, y, w, 9, 1);
    text(s, x + 3, y + 7, SMALL, 0);
    return w;
}

int Display::bigTextWidth(const char *s)
{
    return (int)strlen(s) * BigDigits::GLYPH_SIZE * 2;
}

void Display::bigText(const char *s, int x, int baseline)
{
    /* Glyph rows 0..6 sit directly above the baseline (14 px at 2x) */
    const int top = baseline - 14;
    for (; *s; s++, x += BigDigits::GLYPH_SIZE * 2)
    {
        const uint8_t *g = BigDigits::glyph(*s);
        for (int row = 0; row < 7; row++)
        {
            for (int col = 0; col < 8; col++)
            {
                if (g[row] & (0x80 >> col))
                {
                    u8g2.drawBox(x + col * 2, top + row * 2, 2, 2);
                }
            }
        }
    }
}

void Display::bitmap(const char *const *rows, int count, int x, int y)
{
    for (int j = 0; j < count; j++)
    {
        for (int i = 0; rows[j][i]; i++)
        {
            if (rows[j][i] == '#')
            {
                u8g2.drawPixel(x + i, y + j);
            }
        }
    }
}

void Display::triangleUp(int cx, int y, int h)
{
    for (int j = 0; j < h; j++)
    {
        u8g2.drawHLine(cx - j, y + j, 2 * j + 1);
    }
}

void Display::triangleDown(int cx, int y, int h)
{
    for (int j = 0; j < h; j++)
    {
        const int r = h - 1 - j;
        u8g2.drawHLine(cx - r, y + j, 2 * r + 1);
    }
}

void Display::triangleRight(int x, int cy, int w)
{
    for (int i = 0; i < w; i++)
    {
        const int r = w - 1 - i;
        u8g2.drawVLine(x + i, cy - r, 2 * r + 1);
    }
}

void Display::cross(int x, int y, int n, uint8_t color)
{
    u8g2.setDrawColor(color);
    for (int i = 0; i < n; i++)
    {
        u8g2.drawPixel(x + i, y + i);
        u8g2.drawPixel(x + n - 1 - i, y + i);
    }
    u8g2.setDrawColor(1);
}

/* --- Units -------------------------------------------------------------- */

float Display::zMm(int32_t steps)
{
    const float mm = steps / STEPS_PER_MM;
    return Z_POSITIVE_DOWN ? -mm : mm;
}

void Display::formatMm(char *buf, size_t len, float mm, bool withSign)
{
    /* Avoid "-0.000" for values that round to zero */
    if (fabsf(mm) < 0.0005f)
    {
        mm = 0.0f;
    }
    /* Keep the large read-out at 6 characters (96 px) */
    for (int decimals = 3; decimals >= 0; decimals--)
    {
        snprintf(buf, len, withSign ? "%+.*f" : "%.*f", decimals, mm);
        if (strlen(buf) <= 6)
        {
            return;
        }
    }
}

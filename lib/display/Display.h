#pragma once

#include <Arduino.h>
#include <U8g2lib.h>

#include "defaults.h"

#include "DisplayModel.h"

/* 128x64 I2C OLED status display.
 *
 * Rendering and the I2C transfer run in a separate FreeRTOS task on core 0,
 * so the main loop (endstops, motion) is never blocked by the display.
 * The main loop only copies a DisplayModel with publish(). */
class Display
{
public:
    Display();

    void begin();
    void publish(const DisplayModel &model);

private:
    static void taskEntry(void *arg);
    void task();
    void render(const DisplayModel &m, unsigned long now);

    /* Screens */
    void drawNumber(const DisplayModel &m);
    void drawTravel(const DisplayModel &m);
    void drawRelative(const DisplayModel &m);
    void drawBoot(unsigned long now);
    void drawDriverOffline(unsigned long now);
    void drawHoming(const DisplayModel &m);
    void drawLimit(const DisplayModel &m);
    void drawFault(const DisplayModel &m);
    void drawHomingFailed(const DisplayModel &m);

    /* Parts */
    void drawModeChip(const DisplayModel &m, int x, int y);
    void drawHomeIcon(bool homed, int x, int y);
    void drawSpeedBar(const DisplayModel &m, int y);

    /* Primitives */
    int text(const char *s, int x, int y, const uint8_t *font, uint8_t color = 1);
    int textRight(const char *s, int xr, int y, const uint8_t *font, uint8_t color = 1);
    int textCenter(const char *s, int cx, int y, const uint8_t *font, uint8_t color = 1);
    int textWidth(const char *s, const uint8_t *font);
    int chip(const char *s, int x, int y);
    void bigText(const char *s, int x, int baseline);
    int bigTextWidth(const char *s);
    void bitmap(const char *const *rows, int count, int x, int y);
    void triangleUp(int cx, int y, int h);
    void triangleDown(int cx, int y, int h);
    void triangleRight(int x, int cy, int w);
    void cross(int x, int y, int n, uint8_t color);

    /* Units */
    static float zMm(int32_t steps);
    static void formatMm(char *buf, size_t len, float mm, bool withSign);

#if DISPLAY_CONTROLLER_SH1106
    U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2;
#else
    U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;
#endif

    portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
    DisplayModel shared{};
    bool hasModel = false;
    unsigned long startedAt = 0;
};

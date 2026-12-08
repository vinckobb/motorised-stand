/* Hardware test for the Ender 3 display (ENH12864Z-1) on the EXP3 connector.
 *
 * Build and flash:  pio run -e lcd_test -t upload
 *
 * 1. Pin search: the order of the three LCD lines on EXP3 pins 3/4/5 is not
 *    known. The test tries all six assignments of SCK / MOSI / CS to the three
 *    GPIOs, 3 s each, and draws a screen that names the current assignment.
 *    When a picture appears, press the encoder button (or the joystick
 *    button): the assignment is stored in NVS and the function test starts.
 * 2. Function test: encoder count and dial, encoder button (beeps), joystick,
 *    joystick button (switches through test patterns), endstops.
 * 3. SPI clock page (last page of the joystick button cycle): the encoder
 *    changes the ST7920 clock at run time. Too fast a clock shows up as
 *    scattered or shifted pixels. The chosen clock is stored in NVS.
 *    Hold the encoder button for 2 s (or send 'r' over serial) to forget the
 *    stored assignment and start the pin search again.
 *
 * The stepper driver is kept disabled for the whole test. */
#ifdef LCD_TEST

#include <Arduino.h>
#include <Preferences.h>
#include <SPI.h>
#include <U8g2lib.h>
#include <math.h>
#include <soc/gpio_reg.h>

#include "board.h"
#include "defaults.h"

namespace
{
/* GPIOs wired to EXP3 pins 3, 4 and 5 (the expected roles from board.h) */
const uint8_t LINE_GPIO[3] = {PIN_LCD_MOSI, PIN_LCD_CS, PIN_LCD_SCK};
const uint8_t LINE_EXP3[3] = {3, 4, 5};

/* Index into LINE_GPIO for each role. The first one matches board.h. */
struct Mapping
{
    uint8_t sck, mosi, cs;
};
const Mapping MAPPINGS[6] = {{2, 0, 1}, {0, 2, 1}, {2, 1, 0}, {1, 2, 0}, {0, 1, 2}, {1, 0, 2}};
constexpr int MAPPING_COUNT = 6;

constexpr unsigned long SEARCH_STEP_MS = 3000;
constexpr unsigned long RESET_HOLD_MS = 2000;
constexpr unsigned long DEBOUNCE_MS = 20;
constexpr unsigned long FRAME_MS = 100;
constexpr int ENCODER_COUNTS_PER_DETENT = 4;
constexpr unsigned int BEEP_HZ = 2700;

const uint8_t *const FONT_SMALL = u8g2_font_5x8_tr;
const uint8_t *const FONT_TEXT = u8g2_font_6x10_tr;
const uint8_t *const FONT_BIG = u8g2_font_logisoso18_tn;

U8G2_ST7920_128X64_F_HW_SPI *lcd = nullptr;
Preferences prefs;

enum class Phase
{
    Search,
    Test
};
Phase phase = Phase::Search;
int mapping = 0;
unsigned long phaseSince = 0;
int pattern = 0; /* 0 = function screen, 1..3 = test patterns, 4 = SPI clock */
constexpr int PATTERN_COUNT = 5;
constexpr int PATTERN_CLOCK = 4;

const uint32_t CLOCKS[] = {50000, 100000, 150000, 200000, 300000, 400000, 600000, 800000, 1000000, 1500000};
constexpr int CLOCK_COUNT = sizeof(CLOCKS) / sizeof(CLOCKS[0]);
uint32_t spiClock = DISPLAY_SPI_CLOCK;
unsigned long lastSendUs = 0;

/* --- Encoder (quadrature, decoded in an interrupt) ---------------------- */

volatile int32_t encoderCount = 0;
volatile uint8_t encoderState = 0;

inline uint8_t readEncoderPins()
{
    const uint32_t in = REG_READ(GPIO_IN_REG);
    return (((in >> PIN_ENCODER_A) & 1) << 1) | ((in >> PIN_ENCODER_B) & 1);
}

void IRAM_ATTR onEncoder()
{
    static const int8_t STEP[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
    const uint8_t s = readEncoderPins();
    encoderCount += STEP[(encoderState << 2) | s];
    encoderState = s;
}

/* --- Buttons ------------------------------------------------------------- */

struct Button
{
    uint8_t pin;
    bool pressed = false;
    bool raw = false;
    unsigned long changedAt = 0;
    unsigned long pressedAt = 0;
    bool fell = false; /* became pressed in this loop iteration */
    bool longFired = false;
    uint32_t presses = 0;

    explicit Button(uint8_t p) : pin(p) {}

    void update(unsigned long now)
    {
        fell = false;
        const bool r = digitalRead(pin) == LOW;
        if (r != raw)
        {
            raw = r;
            changedAt = now;
        }
        if (raw != pressed && now - changedAt >= DEBOUNCE_MS)
        {
            pressed = raw;
            if (pressed)
            {
                fell = true;
                pressedAt = now;
                longFired = false;
                presses++;
            }
        }
    }

    bool heldFor(unsigned long ms, unsigned long now) const { return pressed && now - pressedAt >= ms; }
};

Button encoderButton(PIN_ENCODER_BUTTON);
Button joystickButton(PIN_JOYSTICK_BUTTON);

void beep(unsigned long ms)
{
    tone(PIN_BUZZER, BEEP_HZ, ms);
}

/* --- Display ------------------------------------------------------------- */

const char *roleOf(const Mapping &m, int line)
{
    if (m.sck == line)
        return "SCK";
    if (m.mosi == line)
        return "MOSI";
    return "CS";
}

void attachLcd(int index)
{
    const Mapping &m = MAPPINGS[index];

    delete lcd;
    lcd = nullptr;
    SPI.end();
    for (uint8_t gpio : LINE_GPIO)
    {
        pinMode(gpio, OUTPUT);
        digitalWrite(gpio, LOW);
    }

    /* Start SPI on our pins first: U8g2's own SPI.begin() would take the
     * default MISO pin (GPIO 19, the buzzer). */
    SPI.begin(LINE_GPIO[m.sck], -1, LINE_GPIO[m.mosi], -1);
    lcd = new U8G2_ST7920_128X64_F_HW_SPI(U8G2_R0, LINE_GPIO[m.cs], U8X8_PIN_NONE);
    lcd->setBusClock(spiClock);
    lcd->begin();
    lcd->setFontMode(1);
    lcd->setFontPosBaseline();

    Serial.printf("[%d/%d] EXP3 pin3=%s pin4=%s pin5=%s | SCK=GPIO%u MOSI=GPIO%u CS=GPIO%u\n",
                  index + 1, MAPPING_COUNT, roleOf(m, 0), roleOf(m, 1), roleOf(m, 2),
                  LINE_GPIO[m.sck], LINE_GPIO[m.mosi], LINE_GPIO[m.cs]);
}

void send()
{
    const unsigned long t = micros();
    lcd->sendBuffer();
    lastSendUs = micros() - t;
}

int clockIndex()
{
    for (int i = 0; i < CLOCK_COUNT; i++)
        if (CLOCKS[i] >= spiClock)
            return i;
    return CLOCK_COUNT - 1;
}

void setClock(uint32_t hz)
{
    spiClock = hz;
    lcd->setBusClock(hz);
    prefs.putUInt("clk", hz);
    Serial.printf("SPI clock %lu Hz\n", (unsigned long)hz);
}

void drawMappingLine(int y)
{
    const Mapping &m = MAPPINGS[mapping];
    char buf[40];
    snprintf(buf, sizeof(buf), "EXP3 3:%s 4:%s 5:%s", roleOf(m, 0), roleOf(m, 1), roleOf(m, 2));
    lcd->setFont(FONT_SMALL);
    lcd->drawStr(3, y, buf);
}

void drawSearch(unsigned long now)
{
    char buf[40];
    lcd->clearBuffer();
    lcd->drawFrame(0, 0, 128, 64);

    /* Header */
    lcd->drawBox(0, 0, 128, 12);
    lcd->setDrawColor(0);
    lcd->setFont(FONT_TEXT);
    snprintf(buf, sizeof(buf), "TEST PINOV %d/%d", mapping + 1, MAPPING_COUNT);
    lcd->drawStr(3, 10, buf);
    lcd->setDrawColor(1);

    drawMappingLine(22);

    const Mapping &m = MAPPINGS[mapping];
    snprintf(buf, sizeof(buf), "SCK%u MOSI%u CS%u", LINE_GPIO[m.sck], LINE_GPIO[m.mosi], LINE_GPIO[m.cs]);
    lcd->drawStr(3, 31, buf);

    lcd->setFont(FONT_TEXT);
    lcd->drawStr(3, 46, "Vidis obraz?");
    lcd->drawStr(3, 57, "Stlac enkoder.");

    /* Countdown bar on the right */
    const unsigned long left = SEARCH_STEP_MS - min(SEARCH_STEP_MS, now - phaseSince);
    const int h = (int)(left * 46 / SEARCH_STEP_MS);
    lcd->drawFrame(117, 14, 8, 48);
    lcd->drawBox(118, 15 + 46 - h, 6, h);

    send();
}

void drawCheckbox(int x, int y, bool on)
{
    lcd->drawFrame(x, y - 7, 7, 7);
    if (on)
        lcd->drawBox(x + 2, y - 5, 3, 3);
}

void drawFunction(unsigned long now)
{
    char buf[40];
    noInterrupts();
    const int32_t raw = encoderCount;
    interrupts();
    const int32_t detents = raw >= 0 ? raw / ENCODER_COUNTS_PER_DETENT : -((-raw) / ENCODER_COUNTS_PER_DETENT);

    lcd->clearBuffer();

    /* Header with a spinner that shows the display keeps refreshing */
    lcd->drawBox(0, 0, 128, 11);
    lcd->setDrawColor(0);
    lcd->setFont(FONT_TEXT);
    lcd->drawStr(2, 9, "ENDER 3 LCD TEST");
    const int spin = (now / 150) % 4;
    const int cx = 121, cy = 5;
    const int dx[4] = {0, 3, 0, -3}, dy[4] = {-3, 0, 3, 0};
    lcd->drawLine(cx - dx[spin], cy - dy[spin], cx + dx[spin], cy + dy[spin]);
    lcd->setDrawColor(1);

    /* Encoder value */
    lcd->setFont(FONT_SMALL);
    lcd->drawStr(1, 19, "ENKODER");
    snprintf(buf, sizeof(buf), "%ld", (long)detents);
    lcd->setFont(FONT_BIG);
    lcd->drawStr(1, 39, buf);
    lcd->setFont(FONT_SMALL);
    snprintf(buf, sizeof(buf), "raw %ld", (long)raw);
    lcd->drawStr(56, 19, buf);

    /* Dial: one detent = 18 degrees (20 detents per turn) */
    const int dcx = 109, dcy = 29, r = 11;
    lcd->drawCircle(dcx, dcy, r);
    const float a = detents * (float)M_PI / 10.0f - (float)M_PI / 2.0f;
    lcd->drawLine(dcx, dcy, dcx + (int)lroundf(cosf(a) * (r - 2)), dcy + (int)lroundf(sinf(a) * (r - 2)));
    lcd->drawDisc(dcx, dcy, 1);

    /* Buttons */
    drawCheckbox(1, 49, encoderButton.pressed);
    snprintf(buf, sizeof(buf), "TLAC %lu", (unsigned long)encoderButton.presses);
    lcd->drawStr(10, 49, buf);
    drawCheckbox(58, 49, joystickButton.pressed);
    lcd->drawStr(67, 49, "JOY");
    drawCheckbox(88, 49, digitalRead(ENDSTOP_UPPER_PIN) == HIGH);
    lcd->drawStr(97, 49, "H");
    drawCheckbox(106, 49, digitalRead(ENDSTOP_LOWER_PIN) == HIGH);
    lcd->drawStr(115, 49, "D");

    /* Joystick */
    snprintf(buf, sizeof(buf), "JOY X%4d Y%4d", analogRead(PIN_JOYSTICK_X), analogRead(PIN_JOYSTICK_Y));
    lcd->drawStr(1, 57, buf);

    drawMappingLine(63);
    send();
}

void drawPattern(int p)
{
    lcd->clearBuffer();
    switch (p)
    {
    case 1: /* all pixels on */
        lcd->drawBox(0, 0, 128, 64);
        break;
    case 2: /* checkerboard */
        for (int y = 0; y < 64; y++)
            for (int x = (y & 1); x < 128; x += 2)
                lcd->drawPixel(x, y);
        break;
    default: /* frame, diagonals and a centred label */
        lcd->drawFrame(0, 0, 128, 64);
        lcd->drawLine(0, 0, 127, 63);
        lcd->drawLine(0, 63, 127, 0);
        lcd->setFont(FONT_TEXT);
        lcd->setDrawColor(0);
        lcd->drawBox(34, 26, 60, 13);
        lcd->setDrawColor(1);
        lcd->drawStr(37, 36, "128 x 64");
        break;
    }
    send();
}

/* SPI clock page: fine detail everywhere, so lost or shifted bytes show */
void drawClockPage()
{
    char buf[32];
    lcd->clearBuffer();
    for (int y = 0; y < 64; y++)
        for (int x = (y & 1); x < 128; x += 2)
            if (x < 20 || x > 107)
                lcd->drawPixel(x, y);
    for (int x = 20; x < 108; x += 4)
        lcd->drawVLine(x, 0, 8);
    for (int x = 20; x < 108; x += 4)
        lcd->drawVLine(x, 56, 8);

    lcd->setFont(FONT_TEXT);
    lcd->drawStr(26, 19, "SPI TAKT");
    lcd->setFont(FONT_BIG);
    if (spiClock >= 1000000)
        snprintf(buf, sizeof(buf), "%lu.%lu", (unsigned long)(spiClock / 1000000), (unsigned long)(spiClock % 1000000 / 100000));
    else
        snprintf(buf, sizeof(buf), "%lu", (unsigned long)(spiClock / 1000));
    const int w = lcd->drawStr(26, 41, buf);
    lcd->setFont(FONT_SMALL);
    lcd->drawStr(26 + w + 3, 41, spiClock >= 1000000 ? "MHz" : "kHz");
    snprintf(buf, sizeof(buf), "snimok %lu ms", lastSendUs / 1000);
    lcd->drawStr(26, 52, buf);
    send();
}

/* --- Phases -------------------------------------------------------------- */

void startSearch(unsigned long now)
{
    phase = Phase::Search;
    mapping = 0;
    phaseSince = now;
    Serial.println("Pin search: press the encoder button when the display shows a picture.");
    attachLcd(mapping);
}

void startTest(unsigned long now, bool store)
{
    phase = Phase::Test;
    phaseSince = now;
    pattern = 0;
    if (store)
    {
        prefs.putInt("map", mapping);
        Serial.printf("Stored assignment %d.\n", mapping + 1);
    }
    const Mapping &m = MAPPINGS[mapping];
    const Mapping &expected = MAPPINGS[0];
    if (m.sck == expected.sck && m.mosi == expected.mosi && m.cs == expected.cs)
    {
        Serial.println("Matches board.h: the main firmware works with this wiring.");
    }
    else
    {
        Serial.printf("Differs from board.h. For the main firmware connect: SCK->GPIO%u, MOSI->GPIO%u, CS->GPIO%u\n",
                      PIN_LCD_SCK, PIN_LCD_MOSI, PIN_LCD_CS);
    }
}
} // namespace

void setup()
{
    Serial.begin(115200);

    /* Keep the motor driver disabled (EN is active low) */
    pinMode(PIN_STEPPER_ENABLE, OUTPUT);
    digitalWrite(PIN_STEPPER_ENABLE, HIGH);

    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);

    pinMode(PIN_ENCODER_A, INPUT_PULLUP);
    pinMode(PIN_ENCODER_B, INPUT_PULLUP);
    pinMode(PIN_ENCODER_BUTTON, INPUT_PULLUP);
    pinMode(PIN_JOYSTICK_BUTTON, INPUT_PULLUP);
    pinMode(ENDSTOP_UPPER_PIN, INPUT_PULLUP);
    pinMode(ENDSTOP_LOWER_PIN, INPUT_PULLUP);
    encoderState = readEncoderPins();
    attachInterrupt(digitalPinToInterrupt(PIN_ENCODER_A), onEncoder, CHANGE);
    attachInterrupt(digitalPinToInterrupt(PIN_ENCODER_B), onEncoder, CHANGE);

    delay(300);
    Serial.println();
    Serial.println("Ender 3 display test");
    beep(80);

    prefs.begin("lcdtest", false);
    spiClock = prefs.getUInt("clk", DISPLAY_SPI_CLOCK);
    Serial.printf("SPI clock %lu Hz (change it on the last test page)\n", (unsigned long)spiClock);
    const int stored = prefs.getInt("map", -1);
    const unsigned long now = millis();
    if (stored >= 0 && stored < MAPPING_COUNT)
    {
        mapping = stored;
        attachLcd(mapping);
        Serial.println("Using the stored assignment. Hold the encoder button 2 s or send 'r' to search again.");
        startTest(now, false);
    }
    else
    {
        startSearch(now);
    }
}

void loop()
{
    static unsigned long lastFrame = 0;
    static int32_t lastDetent = 0;
    const unsigned long now = millis();

    encoderButton.update(now);
    joystickButton.update(now);

    if (Serial.available())
    {
        const int c = Serial.read();
        if (c == 'r' || c == 'R')
        {
            prefs.remove("map");
            startSearch(now);
        }
    }

    if (phase == Phase::Search)
    {
        if (encoderButton.fell || joystickButton.fell)
        {
            beep(150);
            startTest(now, true);
            encoderButton.longFired = true; /* this press does not count as a reset */
        }
        else if (now - phaseSince >= SEARCH_STEP_MS)
        {
            mapping = (mapping + 1) % MAPPING_COUNT;
            phaseSince = now;
            attachLcd(mapping);
        }
    }
    else
    {
        if (encoderButton.fell)
        {
            beep(60);
            Serial.printf("Encoder button (%lu)\n", (unsigned long)encoderButton.presses);
        }
        if (encoderButton.heldFor(RESET_HOLD_MS, now) && !encoderButton.longFired)
        {
            encoderButton.longFired = true;
            beep(300);
            prefs.remove("map");
            startSearch(now);
        }
        if (joystickButton.fell)
        {
            pattern = (pattern + 1) % PATTERN_COUNT;
            Serial.printf("Pattern %d\n", pattern);
        }

        noInterrupts();
        const int32_t raw = encoderCount;
        interrupts();
        const int32_t detent = raw / ENCODER_COUNTS_PER_DETENT;
        if (detent != lastDetent)
        {
            if (pattern == PATTERN_CLOCK)
            {
                const int i = constrain(clockIndex() + (detent > lastDetent ? 1 : -1), 0, CLOCK_COUNT - 1);
                setClock(CLOCKS[i]);
            }
            Serial.printf("Encoder raw=%ld detent=%ld\n", (long)raw, (long)detent);
            lastDetent = detent;
        }
    }

    if (now - lastFrame >= FRAME_MS)
    {
        lastFrame = now;
        if (phase == Phase::Search)
            drawSearch(now);
        else if (pattern == 0)
            drawFunction(now);
        else if (pattern == PATTERN_CLOCK)
            drawClockPage();
        else
            drawPattern(pattern);
    }
}

#endif /* LCD_TEST */

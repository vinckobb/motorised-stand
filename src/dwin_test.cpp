/* Hardware test for the Creality CR-6 SE touch display (DWIN CXSW043_002,
 * 4.3", 480x272, T5L with DGUS II) connected directly to the ESP32.
 *
 * Build and flash:  pio run -e dwin_test -t upload
 * Serial monitor:   pio device monitor   (115200 baud, send lines with Enter)
 *
 * The screen keeps its own user interface (the CR-6 DWIN_SET on its flash).
 * The ESP32 talks to it over UART with DGUS II frames:
 *   5A A5 <len> 82 <addr> <data...>   write VP (the screen answers 5A A5 03 82 4F 4B)
 *   5A A5 <len> 83 <addr> <words>     read VP  (the screen answers with the data)
 * Touch keys of the loaded UI send 83 frames by themselves; every frame from
 * the screen is printed, so touching the screen shows up on the monitor.
 *
 * What the test does:
 *   - at start: beep, read the DGUS version and the current page
 *   - auto mode (default): shows the next page every 3 s
 *   - polls the touch status every 100 ms and prints presses with X/Y
 *   - the BOOT button of the DevKit (GPIO 0) switches to the next page
 *
 * Serial commands:
 *   n / b        next / previous page          p <n>    show page n
 *   a            auto page cycling on/off       z        beep
 *   l <0..100>   backlight in %                 v        version and page
 *   r <addr> <n> read n words from VP addr (hex)
 *   w <addr> <w1> [w2 ...]   write words (hex) to VP addr (hex)
 *   x            toggle hex dump of every received byte
 *
 * The stepper driver is kept disabled for the whole test. */
#ifdef DWIN_TEST

#include <Arduino.h>

#include "board.h"

namespace
{
/* UART to the display. TX of the ESP32 goes to RX of the display and the
 * other way round. */
constexpr int PIN_DWIN_RX = 16; /* <- TX of the display */
constexpr int PIN_DWIN_TX = 17; /* -> RX of the display */
constexpr uint32_t DWIN_BAUD = 115200;
constexpr int PIN_BOOT_BUTTON = 0;

/* T5L system variables (DGUS II) */
constexpr uint16_t VP_VERSION = 0x000F;
constexpr uint16_t VP_PAGE_NOW = 0x0014;
constexpr uint16_t VP_TOUCH = 0x0016;
constexpr uint16_t VP_BACKLIGHT = 0x0082;
constexpr uint16_t VP_PAGE_SET = 0x0084;
constexpr uint16_t VP_BUZZER = 0x00A0;

constexpr unsigned long AUTO_PAGE_MS = 3000;
constexpr unsigned long TOUCH_POLL_MS = 100;
constexpr int MAX_PAGE = 60; /* auto mode wraps after this page */

HardwareSerial &dwin = Serial2;

bool autoCycle = true;
bool hexDump = false;
int page = 0;
unsigned long lastPageAt = 0;
unsigned long lastTouchPoll = 0;
unsigned long framesReceived = 0;
unsigned long lastFrameAt = 0;
bool everAnswered = false;

/* --- Sending ------------------------------------------------------------- */

void sendFrame(uint8_t cmd, uint16_t addr, const uint8_t *data, uint8_t len)
{
    uint8_t buf[64];
    if (len > sizeof(buf) - 6)
        return;
    buf[0] = 0x5A;
    buf[1] = 0xA5;
    buf[2] = 3 + len; /* cmd + address + data */
    buf[3] = cmd;
    buf[4] = addr >> 8;
    buf[5] = addr & 0xFF;
    memcpy(buf + 6, data, len);
    dwin.write(buf, 6 + len);
}

void writeWords(uint16_t addr, const uint16_t *words, uint8_t count)
{
    uint8_t data[56];
    if (count > sizeof(data) / 2)
        count = sizeof(data) / 2;
    for (uint8_t i = 0; i < count; i++)
    {
        data[2 * i] = words[i] >> 8;
        data[2 * i + 1] = words[i] & 0xFF;
    }
    sendFrame(0x82, addr, data, 2 * count);
}

void readWords(uint16_t addr, uint8_t count)
{
    sendFrame(0x83, addr, &count, 1);
}

void showPage(int p)
{
    page = constrain(p, 0, 0xFFFF);
    const uint16_t words[2] = {0x5A01, (uint16_t)page};
    writeWords(VP_PAGE_SET, words, 2);
    Serial.printf("-> page %d\n", page);
}

void beep(uint16_t ms)
{
    const uint16_t units = max<uint16_t>(1, ms / 8); /* 8 ms per unit */
    writeWords(VP_BUZZER, &units, 1);
}

void setBacklight(int percent)
{
    percent = constrain(percent, 0, 100);
    /* on level, standby level, standby time (0 = never) */
    const uint16_t words[2] = {(uint16_t)((percent << 8) | percent), 0x0000};
    writeWords(VP_BACKLIGHT, words, 2);
    Serial.printf("-> backlight %d %%\n", percent);
}

/* --- Receiving ----------------------------------------------------------- */

uint8_t rx[260];
int rxLen = 0;
int rxNeed = -1;

void printFrame(const uint8_t *f, int len)
{
    /* f = cmd, addrH, addrL, ... (without header and length) */
    const uint8_t cmd = f[0];
    if (cmd == 0x82 && len == 3 && f[1] == 'O' && f[2] == 'K')
        return; /* write acknowledged, not interesting */

    if (cmd == 0x83 && len >= 4)
    {
        const uint16_t addr = (f[1] << 8) | f[2];
        const uint8_t words = f[3];
        auto wordAt = [&](int i) -> uint16_t
        { return 4 + 2 * i + 1 < len ? (f[4 + 2 * i] << 8) | f[4 + 2 * i + 1] : 0; };

        if (addr == VP_VERSION)
        {
            Serial.printf("<- version word 0x%04X (DGUS/OS version 0x%02X)\n", wordAt(0), wordAt(0) >> 8);
            return;
        }
        if (addr == VP_PAGE_NOW)
        {
            Serial.printf("<- current page %u\n", wordAt(0));
            return;
        }
        if (addr == VP_TOUCH && words >= 3)
        {
            /* 0x0016: 5A <status>, 0x0017: X, 0x0018: Y */
            const uint16_t status = wordAt(0);
            if ((status >> 8) == 0x5A) /* 0x5A = new touch data */
            {
                const uint8_t st = status & 0xFF;
                const char *what = st == 1 ? "press" : st == 2 ? "release" : st == 3 ? "hold" : "?";
                Serial.printf("<- touch %-7s x=%u y=%u\n", what, wordAt(1), wordAt(2));
                /* mark the data as read so the next touch shows as new */
                const uint16_t clear = 0;
                writeWords(VP_TOUCH, &clear, 1);
            }
            return;
        }

        Serial.printf("<- VP 0x%04X (%u words):", addr, words);
        for (int i = 0; i < words; i++)
            Serial.printf(" %04X", wordAt(i));
        Serial.println("   <- key / variable sent by the screen");
        return;
    }

    Serial.printf("<- frame cmd 0x%02X:", cmd);
    for (int i = 1; i < len; i++)
        Serial.printf(" %02X", f[i]);
    Serial.println();
}

void receive()
{
    while (dwin.available())
    {
        const uint8_t b = dwin.read();
        if (hexDump)
            Serial.printf("%02X ", b);

        if (rxLen == 0 && b != 0x5A)
            continue;
        if (rxLen == 1 && b != 0xA5)
        {
            rxLen = (b == 0x5A) ? 1 : 0;
            continue;
        }
        rx[rxLen++] = b;
        if (rxLen == 3)
            rxNeed = 3 + b;
        if (rxNeed > 0 && rxLen >= rxNeed)
        {
            if (hexDump)
                Serial.println();
            framesReceived++;
            lastFrameAt = millis();
            if (!everAnswered)
            {
                everAnswered = true;
                Serial.println("Display answers: UART works.");
            }
            printFrame(rx + 3, rxNeed - 3);
            rxLen = 0;
            rxNeed = -1;
        }
        else if (rxLen >= (int)sizeof(rx))
        {
            rxLen = 0;
            rxNeed = -1;
        }
    }
}

/* --- Serial commands ----------------------------------------------------- */

void printHelp()
{
    Serial.println("Commands: n b | p <n> | a | z | l <0..100> | v | r <addr> <n> | w <addr> <w..> | x");
}

void command(char *line)
{
    char *cmd = strtok(line, " \t");
    if (!cmd)
        return;
    switch (cmd[0])
    {
    case 'n':
        showPage(page + 1);
        break;
    case 'b':
        showPage(page > 0 ? page - 1 : 0);
        break;
    case 'p':
    {
        const char *arg = strtok(nullptr, " \t");
        if (arg)
            showPage(atoi(arg));
        break;
    }
    case 'a':
        autoCycle = !autoCycle;
        lastPageAt = millis();
        Serial.printf("Auto page cycling %s\n", autoCycle ? "on" : "off");
        break;
    case 'z':
        beep(200);
        break;
    case 'l':
    {
        const char *arg = strtok(nullptr, " \t");
        if (arg)
            setBacklight(atoi(arg));
        break;
    }
    case 'v':
        readWords(VP_VERSION, 1);
        readWords(VP_PAGE_NOW, 1);
        break;
    case 'r':
    {
        const char *a = strtok(nullptr, " \t");
        const char *n = strtok(nullptr, " \t");
        if (a)
            readWords(strtoul(a, nullptr, 16), n ? constrain(atoi(n), 1, 120) : 1);
        break;
    }
    case 'w':
    {
        const char *a = strtok(nullptr, " \t");
        uint16_t words[28];
        uint8_t count = 0;
        for (char *t = strtok(nullptr, " \t"); t && count < 28; t = strtok(nullptr, " \t"))
            words[count++] = strtoul(t, nullptr, 16);
        if (a && count)
            writeWords(strtoul(a, nullptr, 16), words, count);
        break;
    }
    case 'x':
        hexDump = !hexDump;
        Serial.printf("Hex dump %s\n", hexDump ? "on" : "off");
        break;
    default:
        printHelp();
        break;
    }
}

void readSerialCommands()
{
    static char line[96];
    static int len = 0;
    while (Serial.available())
    {
        const char c = Serial.read();
        if (c == '\r' || c == '\n')
        {
            if (len > 0)
            {
                line[len] = 0;
                command(line);
                len = 0;
            }
        }
        else if (len < (int)sizeof(line) - 1)
        {
            line[len++] = c;
        }
    }
}
} // namespace

void setup()
{
    Serial.begin(115200);

    /* Keep the motor driver disabled (EN is active low) */
    pinMode(PIN_STEPPER_ENABLE, OUTPUT);
    digitalWrite(PIN_STEPPER_ENABLE, HIGH);

    pinMode(PIN_BOOT_BUTTON, INPUT_PULLUP);
    dwin.begin(DWIN_BAUD, SERIAL_8N1, PIN_DWIN_RX, PIN_DWIN_TX);

    delay(1500); /* the screen needs a moment to boot */
    Serial.println();
    Serial.println("CR-6 SE display (DWIN T5L) test");
    Serial.printf("UART2 %lu baud, ESP32 RX=GPIO%d (from display TX), TX=GPIO%d (to display RX)\n",
                  (unsigned long)DWIN_BAUD, PIN_DWIN_RX, PIN_DWIN_TX);
    printHelp();

    beep(120);
    readWords(VP_VERSION, 1);
    readWords(VP_PAGE_NOW, 1);
    lastPageAt = millis();
}

void loop()
{
    const unsigned long now = millis();

    receive();
    readSerialCommands();

    /* BOOT button: next page */
    static bool bootWas = false;
    const bool boot = digitalRead(PIN_BOOT_BUTTON) == LOW;
    if (boot && !bootWas)
    {
        showPage(page + 1);
        lastPageAt = now;
    }
    bootWas = boot;

    if (autoCycle && now - lastPageAt >= AUTO_PAGE_MS)
    {
        lastPageAt = now;
        showPage(page >= MAX_PAGE ? 0 : page + 1);
        readWords(VP_PAGE_NOW, 1);
    }

    if (now - lastTouchPoll >= TOUCH_POLL_MS)
    {
        lastTouchPoll = now;
        readWords(VP_TOUCH, 3);
    }

    static unsigned long lastWarn = 0;
    if (!everAnswered && now > 5000 && now - lastWarn > 5000)
    {
        lastWarn = now;
        Serial.println("No answer from the display yet: check 5 V, GND, and swap TX/RX.");
    }
}

#endif /* DWIN_TEST */

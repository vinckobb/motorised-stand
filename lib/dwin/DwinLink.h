#pragma once

#include <Arduino.h>

/* Serial link to the DWIN T5L touch display (DGUS II protocol).
 *
 *   write: 5A A5 len 82 VPh VPl data...
 *   read:  5A A5 04 83 VPh VPl n      answer: 5A A5 len 83 VPh VPl n data...
 *
 * Values written with set() / set32() go to a shadow copy first; flush()
 * sends only the words that changed, consecutive words in one frame. When
 * the display (re)appears (it answers the keep-alive read again) every
 * known value is sent again, so a display that restarts or is plugged in
 * later shows the right values.
 *
 * Nothing here blocks: a frame that does not fit into the UART transmit
 * buffer waits for the next flush(). */
class DwinLink
{
public:
    void begin(HardwareSerial &port, int rxPin, int txPin, uint32_t baud);

    /* Reads incoming frames and sends the keep-alive. Call every loop. */
    void poll(unsigned long now);
    /* Sends changed values. Call every loop after the values were set. */
    void flush();

    void set(uint16_t vp, uint16_t value);
    void set32(uint16_t vp, int32_t value);

    /* Immediate, uncached writes */
    void showPage(uint8_t page);
    void setBrightness(uint8_t percent);
    /* Duration in ms (8 ms resolution) */
    void beep(uint16_t ms);
    /* VP 0x0080 low byte: bit4 auto upload, bit3 touch sound, bits1-0 rotation */
    void setSystemConfig(uint8_t bits);

    bool online() const { return isOnline; }

    /* This VP is read back after the display appears, and written again until
     * the display really holds the value */
    void verify(uint16_t vp) { verifyVp = vp; }
    bool verified() const { return isVerified; }
    /* true once after the display (re)appeared: re-show the page, brightness
     * and configuration */
    bool takeResync();
    /* Display page reported by the keep-alive, -1 if unknown */
    int reportedPage() const { return lastReportedPage; }

    /* Key code written to VP 0x1F00 by a touch, 0 if none */
    uint16_t takeKey();
    /* Value written by the travel speed slider (VP 0x1009), -1 if none */
    int takeSlider();

private:
    struct Region
    {
        uint16_t base;
        uint16_t count;
        uint16_t offset;
    };

    int slotOf(uint16_t vp) const;
    void markAllDirty();
    void checkVerified(uint16_t value);
    void writeFrame(uint16_t vp, const uint16_t *words, uint8_t count);
    void sendRead(uint16_t vp, uint8_t words);
    void handleByte(uint8_t b);
    void handleFrame();

    static const Region REGIONS[];
    static constexpr uint16_t SHADOW_WORDS = 512;
    static constexpr uint8_t KEY_QUEUE = 8;

    HardwareSerial *serial = nullptr;

    uint16_t shadow[SHADOW_WORDS] = {};
    uint8_t dirty[SHADOW_WORDS / 8] = {};
    uint8_t known[SHADOW_WORDS / 8] = {};
    bool anyDirty = false;

    /* Receive state */
    uint8_t rxState = 0;
    uint8_t rxLen = 0;
    uint8_t rxPos = 0;
    uint8_t rxBuf[256];

    uint16_t keys[KEY_QUEUE];
    uint8_t keyHead = 0;
    uint8_t keyTail = 0;
    int slider = -1;

    bool isOnline = false;
    bool resync = false;
    unsigned long lastRx = 0;
    /* Time of the current poll(): frames are stamped with it, so lastRx is
     * never ahead of the time the offline check uses */
    unsigned long pollTime = 0;
    unsigned long lastKeepAlive = 0;
    unsigned long onlineSince = 0;
    uint8_t resends = 0;
    uint16_t verifyVp = 0;
    bool isVerified = false;
    unsigned long lastVerify = 0;
    int lastReportedPage = -1;
};

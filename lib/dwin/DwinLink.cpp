#include "DwinLink.h"

namespace
{
constexpr uint8_t HEADER1 = 0x5A;
constexpr uint8_t HEADER2 = 0xA5;
constexpr uint8_t CMD_WRITE = 0x82;
constexpr uint8_t CMD_READ = 0x83;

constexpr uint16_t VP_LED = 0x0082;
constexpr uint16_t VP_PAGE = 0x0084;
constexpr uint16_t VP_BUZZER = 0x00A0;
constexpr uint16_t VP_SYSTEM = 0x0080;
constexpr uint16_t VP_CURRENT_PAGE = 0x0014;
constexpr uint16_t VP_KEY = 0x1F00;
constexpr uint16_t VP_SLIDER = 0x1009;

constexpr unsigned long KEEP_ALIVE_MS = 1000;
/* While the display does not answer (it is still starting) */
constexpr unsigned long PROBE_MS = 200;
constexpr unsigned long VERIFY_MS = 200;
constexpr unsigned long OFFLINE_AFTER_MS = 3500;
/* A starting display may answer and still lose writes or clear its memory
 * afterwards: all values are sent again this long after it appeared */
constexpr unsigned long RESEND_MS[] = {400, 1200};
constexpr uint8_t RESENDS = sizeof(RESEND_MS) / sizeof(RESEND_MS[0]);

/* At most this many words per write frame */
constexpr uint8_t MAX_RUN = 48;
} // namespace

/* Cached VP ranges (docs/display-spec.md, section 4) */
const DwinLink::Region DwinLink::REGIONS[] = {
    {0x1000, 0x20, 0},
    {0x1200, 0x50, 0x20},
    {0x1300, 0x30, 0x70},
    {0x1400, 0x50, 0xA0},
    {0x1500, 0x30, 0xF0},
    {0x2000, 0x40, 0x120},
    {0x2100, 0x40, 0x160},
};

void DwinLink::begin(HardwareSerial &port, int rxPin, int txPin, uint32_t baud)
{
    serial = &port;
    /* Large enough for a full resync, so writes never block the loop */
    serial->setTxBufferSize(1024);
    serial->setRxBufferSize(512);
    serial->begin(baud, SERIAL_8N1, rxPin, txPin);
}

int DwinLink::slotOf(uint16_t vp) const
{
    for (const Region &r : REGIONS)
    {
        if (vp >= r.base && vp < r.base + r.count)
        {
            return r.offset + (vp - r.base);
        }
    }
    return -1;
}

void DwinLink::set(uint16_t vp, uint16_t value)
{
    const int s = slotOf(vp);
    if (s < 0)
    {
        /* Not cached: write at once */
        writeFrame(vp, &value, 1);
        return;
    }

    const uint8_t bit = 1 << (s & 7);
    if ((known[s >> 3] & bit) && shadow[s] == value)
    {
        return;
    }
    shadow[s] = value;
    known[s >> 3] |= bit;
    dirty[s >> 3] |= bit;
    anyDirty = true;
}

void DwinLink::set32(uint16_t vp, int32_t value)
{
    set(vp, (uint16_t)((uint32_t)value >> 16));
    set(vp + 1, (uint16_t)((uint32_t)value & 0xFFFF));
}

void DwinLink::markAllDirty()
{
    for (uint16_t i = 0; i < sizeof(dirty); i++)
    {
        dirty[i] = known[i];
    }
    anyDirty = true;
}

void DwinLink::flush()
{
    if (!anyDirty || serial == nullptr || !isOnline)
    {
        return;
    }

    bool remaining = false;
    for (const Region &r : REGIONS)
    {
        uint16_t i = 0;
        while (i < r.count)
        {
            const int s = r.offset + i;
            if (!(dirty[s >> 3] & (1 << (s & 7))))
            {
                i++;
                continue;
            }

            uint8_t n = 0;
            while (i + n < r.count && n < MAX_RUN)
            {
                const int t = s + n;
                if (!(dirty[t >> 3] & (1 << (t & 7))))
                {
                    break;
                }
                n++;
            }

            /* 3 header bytes + len + cmd + VP + data */
            if (serial->availableForWrite() < 6 + 2 * n)
            {
                remaining = true;
                break;
            }

            writeFrame(r.base + i, &shadow[s], n);
            for (uint8_t k = 0; k < n; k++)
            {
                const int t = s + k;
                dirty[t >> 3] &= ~(1 << (t & 7));
            }
            i += n;
        }
        if (remaining)
        {
            break;
        }
    }
    anyDirty = remaining;
}

void DwinLink::writeFrame(uint16_t vp, const uint16_t *words, uint8_t count)
{
    if (serial == nullptr)
    {
        return;
    }
    uint8_t frame[6 + 2 * MAX_RUN];
    count = min<uint8_t>(count, MAX_RUN);
    frame[0] = HEADER1;
    frame[1] = HEADER2;
    frame[2] = 3 + 2 * count;
    frame[3] = CMD_WRITE;
    frame[4] = vp >> 8;
    frame[5] = vp & 0xFF;
    for (uint8_t i = 0; i < count; i++)
    {
        frame[6 + 2 * i] = words[i] >> 8;
        frame[7 + 2 * i] = words[i] & 0xFF;
    }
    serial->write(frame, 6 + 2 * count);
}

void DwinLink::sendRead(uint16_t vp, uint8_t words)
{
    if (serial == nullptr)
    {
        return;
    }
    const uint8_t frame[] = {HEADER1, HEADER2, 0x04, CMD_READ, (uint8_t)(vp >> 8), (uint8_t)(vp & 0xFF), words};
    serial->write(frame, sizeof(frame));
}

void DwinLink::showPage(uint8_t page)
{
    const uint16_t words[] = {0x5A01, page};
    writeFrame(VP_PAGE, words, 2);
}

void DwinLink::setBrightness(uint8_t percent)
{
    percent = min<uint8_t>(percent, 100);
    /* High byte: brightness, low byte: brightness in the (unused) standby */
    const uint16_t word = (uint16_t)percent << 8 | percent;
    writeFrame(VP_LED, &word, 1);
}

void DwinLink::beep(uint16_t ms)
{
    const uint16_t word = max<uint16_t>(1, ms / 8);
    writeFrame(VP_BUZZER, &word, 1);
}

void DwinLink::setSystemConfig(uint8_t bits)
{
    const uint16_t words[] = {0x5A00, bits};
    writeFrame(VP_SYSTEM, words, 2);
}

bool DwinLink::takeResync()
{
    const bool r = resync;
    resync = false;
    return r;
}

uint16_t DwinLink::takeKey()
{
    if (keyHead == keyTail)
    {
        return 0;
    }
    const uint16_t k = keys[keyTail];
    keyTail = (keyTail + 1) % KEY_QUEUE;
    return k;
}

int DwinLink::takeSlider()
{
    const int s = slider;
    slider = -1;
    return s;
}

void DwinLink::poll(unsigned long now)
{
    if (serial == nullptr)
    {
        return;
    }

    pollTime = now;
    /* Bounded, so a flood of bytes cannot stall the loop */
    for (int n = 0; n < 128 && serial->available() > 0; n++)
    {
        handleByte(serial->read());
    }

    /* lastRx is set from pollTime, never later than now */
    if (isOnline && now - lastRx > OFFLINE_AFTER_MS)
    {
        isOnline = false;
        lastReportedPage = -1;
        Serial.println("Display: no answer, offline");
    }

    if (now - lastKeepAlive >= (isOnline ? KEEP_ALIVE_MS : PROBE_MS))
    {
        lastKeepAlive = now;
        sendRead(VP_CURRENT_PAGE, 1);
    }

    if (isOnline && resends < RESENDS && now - onlineSince >= RESEND_MS[resends])
    {
        resends++;
        markAllDirty();
    }

    if (isOnline && verifyVp != 0 && !isVerified && now - lastVerify >= VERIFY_MS)
    {
        lastVerify = now;
        sendRead(verifyVp, 1);
    }
}

void DwinLink::checkVerified(uint16_t value)
{
    const int s = slotOf(verifyVp);
    if (s < 0 || !(known[s >> 3] & (1 << (s & 7))))
    {
        return;
    }
    if (shadow[s] == value)
    {
        isVerified = true;
        Serial.printf("Display: values confirmed after %lu ms\n", pollTime - onlineSince);
        return;
    }
    Serial.printf("Display: VP 0x%04X reads %u instead of %u, sending again\n", verifyVp, value, shadow[s]);
    dirty[s >> 3] |= 1 << (s & 7);
    anyDirty = true;
}

void DwinLink::handleByte(uint8_t b)
{
    switch (rxState)
    {
    case 0:
        if (b == HEADER1)
        {
            rxState = 1;
        }
        break;
    case 1:
        rxState = b == HEADER2 ? 2 : (b == HEADER1 ? 1 : 0);
        break;
    case 2:
        if (b < 1)
        {
            rxState = 0;
            break;
        }
        rxLen = b;
        rxPos = 0;
        rxState = 3;
        break;
    default:
        rxBuf[rxPos++] = b;
        if (rxPos >= rxLen)
        {
            rxState = 0;
            handleFrame();
        }
        break;
    }
}

void DwinLink::handleFrame()
{
    lastRx = pollTime;
    if (!isOnline)
    {
        isOnline = true;
        resync = true;
        onlineSince = pollTime;
        resends = 0;
        isVerified = false;
        lastVerify = pollTime;
        markAllDirty();
        Serial.println("Display: online");
    }

    /* Write acknowledgement "OK" */
    if (rxBuf[0] != CMD_READ || rxLen < 6)
    {
        return;
    }

    const uint16_t vp = (uint16_t)rxBuf[1] << 8 | rxBuf[2];
    const uint8_t words = rxBuf[3];
    if (rxLen < 4 + 2 * words || words == 0)
    {
        return;
    }
    const uint16_t value = (uint16_t)rxBuf[4] << 8 | rxBuf[5];

    switch (vp)
    {
    case VP_KEY:
    {
        const uint8_t next = (keyHead + 1) % KEY_QUEUE;
        if (value != 0 && next != keyTail)
        {
            keys[keyHead] = value;
            keyHead = next;
        }
        break;
    }
    case VP_SLIDER:
        slider = value;
        /* The display already shows it */
        {
            const int s = slotOf(VP_SLIDER);
            shadow[s] = value;
            known[s >> 3] |= 1 << (s & 7);
        }
        break;
    case VP_CURRENT_PAGE:
        lastReportedPage = value;
        break;
    default:
        if (vp == verifyVp && !isVerified)
        {
            checkVerified(value);
        }
        break;
    }
}

#pragma once

#include <Arduino.h>

class SystemController;
class Settings;
class DwinLink;

/* Screen logic of the DWIN touch display (docs/display-spec.md): page
 * changes, key codes, the firmware keypad, pop-ups, settings pages,
 * diagnostics, the backlash wizard, dimming and the status refresh.
 *
 * The display only shows pre-rendered pages and icons; this class writes
 * numbers and state indexes to its VPs through DwinLink. */
class TouchUi
{
public:
    TouchUi(SystemController &system, Settings &settings, DwinLink &link);

    void begin();
    void update(unsigned long now);

private:
    enum Page : uint8_t
    {
        PageStart = 0,
        PageHome = 1,
        PageMove = 2,
        PagePositions = 3,
        PageSettings = 4,
        PageSetMove = 5,
        PageSetMechanics = 6,
        PageSetHoming = 7,
        PageSetDriver = 8,
        PageSetDisplay = 9,
        PageDiagnostics = 10,
        PageBacklashPrepare = 11,
        PageSystem = 12,
        PageKeypadGoto = 13,
        PageMoveStop = 14,
        PagePositionsStop = 15,
        PageKeypadSlot = 16,
        PageKeypadSetting = 17,
        PageBacklashMeasure = 18,
        PageBacklashResult = 19,
        PopHoming = 20,
        PopLimit = 21,
        PopFault = 22,
        PopNotHomed = 23,
        PopSave = 24,
        PopReset = 25
    };

    enum class Keypad : uint8_t
    {
        Goto,
        Slot,
        Setting
    };

    static bool isPopup(uint8_t page) { return page >= PopHoming; }
    static bool inSettingsArea(uint8_t page);
    static uint8_t settingsPageOf(uint8_t index);

    /* Pages */
    void showPage(uint8_t page);
    void openPopup(uint8_t page);
    void closePopup();
    void goTab(uint8_t page);
    void goBack();
    uint8_t movePage() const;
    uint8_t positionsPage() const;

    /* Input */
    bool wake(unsigned long now);
    void handleKey(uint16_t code);
    void handlePopupKey(uint16_t code);
    void handleKeypadKey(uint16_t code);
    void handleEvents(unsigned long now);

    /* Actions */
    void goToTarget(uint8_t targetIndex, int32_t zUm);
    /* Page with STOP for a move started from the Move / Positions page */
    void showStopPage();
    void afterHoming(bool ok);
    void openGotoKeypad();
    void openSlotKeypad(uint8_t slot);
    void openSettingKeypad(uint8_t index);
    void keypadOk();
    void changeSetting(uint8_t index, int32_t value);
    void applyDisplayConfig();
    void beepError();
    void beepOk();

    /* Keypad entry */
    uint8_t keypadDecimals() const;
    void keypadType(char c);
    void setEntry(int32_t value, uint8_t decimals);
    bool parseEntry(uint8_t decimals, int32_t &value) const;
    void writeKeypadRange();

    /* Display values */
    void refresh(unsigned long now);
    void writeSettings();

    SystemController &sys;
    Settings &settings;
    DwinLink &link;

    uint8_t page = PageStart;
    uint8_t underPopup = PageHome;
    uint8_t pendingTab = PageHome;
    unsigned long startedAt = 0;
    /* The display has answered since the start */
    bool displaySeen = false;
    /* It holds the values of the start-up page (or the wait timed out) */
    bool startConfirmed = false;

    /* Move page */
    uint8_t stepIndex = 3;
    int32_t lastGoto = 0;
    bool lastGotoRel = false;

    /* Keypad */
    Keypad keypad = Keypad::Goto;
    bool keypadRel = false;
    uint8_t keypadSlot = 0;
    uint8_t keypadSetting = 0;
    char entry[9] = "";

    /* Move waiting for homing (pop-up 23) */
    bool pendingMove = false;
    int32_t pendingZ = 0;

    /* Backlash wizard, um */
    int32_t backlashTravel = 0;

    /* Dimming */
    bool dimmed = false;
    unsigned long lastActivity = 0;

    bool refreshNow = true;
    unsigned long lastRefresh = 0;
    unsigned long lastSlowRefresh = 0;
    uint16_t loopTenthsMs = 0;
};

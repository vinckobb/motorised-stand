#include "TouchUi.h"
#include "SystemController.h"
#include "defaults.h"

namespace
{
/* Pages: SK = page, EN = page + 50 */
constexpr uint8_t LANGUAGE_OFFSET = 50;

constexpr unsigned long START_PAGE_MS = 1500;
/* Longest wait for the display to confirm the values of the start-up page */
constexpr unsigned long START_CONFIRM_MS = 3000;
constexpr unsigned long REFRESH_MOVING_MS = 100;
constexpr unsigned long REFRESH_IDLE_MS = 500;
/* Diagnostics shows live inputs */
constexpr unsigned long REFRESH_DIAGNOSTICS_MS = 150;

/* VPs (docs/display-spec.md, section 4) */
constexpr uint16_t VP_Z = 0x1000;
constexpr uint16_t VP_Z_REL = 0x1002;
constexpr uint16_t VP_SPEED = 0x1004;
constexpr uint16_t VP_SPEED_BAR = 0x1005;
constexpr uint16_t VP_GAUGE = 0x1006;
constexpr uint16_t VP_FLAGS = 0x1007;
constexpr uint16_t VP_MODE = 0x1008;
constexpr uint16_t VP_SLIDER = 0x1009;
constexpr uint16_t VP_MOVE_TARGET = 0x100A;
constexpr uint16_t VP_MOVE_PROGRESS = 0x100C;
constexpr uint16_t VP_SPEED_ARROW = 0x100D;
constexpr uint16_t VP_STATUS_BAR = 0x100E;

constexpr uint16_t VP_STEP = 0x1010;
constexpr uint16_t VP_STEP_UM = 0x1011;
constexpr uint16_t VP_GOTO = 0x1012;
constexpr uint16_t VP_GOTO_REL = 0x1014;

constexpr uint16_t VP_KP_REL = 0x1206;
constexpr uint16_t VP_KP_SLOT = 0x1207;
constexpr uint16_t VP_KP_FROM = 0x1208;
constexpr uint16_t VP_KP_TO = 0x120A;
constexpr uint16_t VP_KP_SETTING = 0x1218;
constexpr uint16_t VP_KP_ENTRY = 0x1240;
constexpr uint8_t ENTRY_CELLS = 8;

constexpr uint16_t VP_SLOT = 0x1300;
constexpr uint16_t VP_SLOT_STATE = 0x1310;
constexpr uint16_t VP_LAST_POSITION = 0x1322;

constexpr uint16_t VP_TOP_SWITCH = 0x1400;
constexpr uint16_t VP_BOTTOM_SWITCH = 0x1401;
constexpr uint16_t VP_JOY_BUTTON = 0x1402;
constexpr uint16_t VP_DRIVER_STATE = 0x1403;
constexpr uint16_t VP_DRIVER_ROW = 0x1405;
constexpr uint16_t VP_JOY_X = 0x1406;
constexpr uint16_t VP_JOY_Y = 0x1407;
constexpr uint16_t VP_JOY_DOT = 0x1408;
constexpr uint16_t VP_JOY_CX = 0x1409;
constexpr uint16_t VP_JOY_CY = 0x140A;
constexpr uint16_t VP_MICROSTEPS = 0x140C;
constexpr uint16_t VP_LOOP_TIME = 0x140E;
constexpr uint16_t VP_TEMPERATURE = 0x140F;
constexpr uint16_t VP_BACKLASH = 0x1411;
constexpr uint16_t VP_VERSION = 0x1420;
constexpr uint16_t VP_UPTIME_H = 0x143C;
constexpr uint16_t VP_UPTIME_M = 0x143D;
constexpr uint16_t VP_LAST_HOMING = 0x1448;

constexpr uint16_t VP_HOMING = 0x1500;
constexpr uint16_t VP_LIMIT = 0x1501;
constexpr uint16_t VP_START_HOMING = 0x1502;
constexpr uint16_t VP_FAULT = 0x1508;
constexpr uint16_t VP_UNSAVED = 0x1528;
constexpr uint16_t VP_NOT_HOMED = 0x1529;

constexpr uint16_t VP_SETTING = 0x2000;
constexpr uint16_t VP_SETTING_OFF = 0x2100;

/* Key codes (section 5) */
constexpr uint16_t KEY_TAB_HOME = 0x0101;
constexpr uint16_t KEY_TAB_SETTINGS = 0x0104;
constexpr uint16_t KEY_BACK = 0x0105;
constexpr uint16_t KEY_STOP = 0x0110;
constexpr uint16_t KEY_HOMING = 0x0111;
constexpr uint16_t KEY_REL_ZERO = 0x0112;
constexpr uint16_t KEY_MODE = 0x0113;
constexpr uint16_t KEY_STEP_SIZE = 0x0120;
constexpr uint16_t KEY_STEP_UP = 0x0128;
constexpr uint16_t KEY_STEP_DOWN = 0x0129;
constexpr uint16_t KEY_GOTO = 0x012A;
constexpr uint16_t KEY_PARK = 0x0130;
constexpr uint16_t KEY_LAST_POSITION = 0x0131;
constexpr uint16_t KEY_SLOT_SAVE = 0x0140;
constexpr uint16_t KEY_SLOT_GO = 0x0148;
constexpr uint16_t KEY_DIGIT = 0x0150;
constexpr uint16_t KEY_DOT = 0x015A;
constexpr uint16_t KEY_SIGN = 0x015B;
constexpr uint16_t KEY_BACKSPACE = 0x015C;
constexpr uint16_t KEY_CLEAR = 0x015D;
constexpr uint16_t KEY_OK = 0x015E;
constexpr uint16_t KEY_CANCEL = 0x015F;
constexpr uint16_t KEY_ABS = 0x0160;
constexpr uint16_t KEY_REL = 0x0161;
constexpr uint16_t KEY_CURRENT = 0x0162;
constexpr uint16_t KEY_TILE = 0x0170;
constexpr uint16_t KEY_SAVE = 0x0177;
constexpr uint16_t KEY_CALIBRATE = 0x0180;
constexpr uint16_t KEY_TEST_UP = 0x0181;
constexpr uint16_t KEY_TEST_DOWN = 0x0182;
constexpr uint16_t KEY_BACKLASH = 0x0183;
constexpr uint16_t KEY_BL_START = 0x0190;
constexpr uint16_t KEY_BL_STEP = 0x0191;
constexpr uint16_t KEY_BL_MOVED = 0x0192;
constexpr uint16_t KEY_BL_REPEAT = 0x0193;
constexpr uint16_t KEY_BL_SAVE = 0x0194;
constexpr uint16_t KEY_EXPORT = 0x01A0;
constexpr uint16_t KEY_DISCARD = 0x01A1;
constexpr uint16_t KEY_RESTART = 0x01A2;
constexpr uint16_t KEY_FACTORY_RESET = 0x01A3;
constexpr uint16_t KEY_POP_OK = 0x01B0;
constexpr uint16_t KEY_POP_HOMING = 0x01B1;
constexpr uint16_t KEY_POP_CANCEL = 0x01B2;
constexpr uint16_t KEY_POP_CONFIRM = 0x01B3;
constexpr uint16_t KEY_POP_SAVE = 0x01B4;
constexpr uint16_t KEY_POP_DISCARD = 0x01B5;
constexpr uint16_t KEY_POP_ERASE = 0x01B6;
constexpr uint16_t KEY_NUMERIC_SETTING = 0x0200;
constexpr uint16_t KEY_OPTION_SETTING = 0x0300;

/* Move page step sizes, um */
constexpr int32_t STEPS_UM[] = {5, 10, 50, 100, 500, 1000, 5000, 10000};

/* Settings tiles 0x0170..0x0176 */
constexpr uint8_t TILE_PAGES[] = {5, 6, 7, 8, 9, 10, 12};

/* Not-homed pop-up targets */
constexpr uint8_t TARGET_PARK = 6;
constexpr uint8_t TARGET_LAST = 7;
constexpr uint8_t TARGET_GOTO = 8;

constexpr uint8_t MAX_UNSAVED_SHOWN = 20;

/* Backlash wizard */
constexpr int32_t BACKLASH_PRELOAD_UM = 500;
constexpr int32_t BACKLASH_STEP_UM = 5;

int32_t pow10i(uint8_t n)
{
    int32_t p = 1;
    while (n--)
    {
        p *= 10;
    }
    return p;
}
} // namespace

TouchUi::TouchUi(SystemController &system, Settings &s, DwinLink &l)
    : sys(system), settings(s), link(l)
{
}

void TouchUi::begin()
{
    startedAt = millis();
    lastActivity = startedAt;
    page = PageStart;
    link.verify(VP_VERSION);
    showPage(PageStart);
    applyDisplayConfig();
    refreshNow = true;
}

/* --- Main update ------------------------------------------------------------ */

void TouchUi::update(unsigned long now)
{
    link.poll(now);

    if (link.takeResync())
    {
        /* The display (re)started: it shows its start page and defaults */
        if (!displaySeen)
        {
            displaySeen = true;
            startedAt = now;
        }
        applyDisplayConfig();
        showPage(page);
        refreshNow = true;
    }

    const int slider = link.takeSlider();
    if (slider >= 0)
    {
        settings.setSlider(slider);
        wake(now);
    }

    for (uint16_t key = link.takeKey(); key != 0; key = link.takeKey())
    {
        /* The first touch on a dimmed display only wakes it */
        if (wake(now))
        {
            continue;
        }
        handleKey(key);
        refreshNow = true;
    }

    if (sys.takeActivity() || sys.isMoving())
    {
        wake(now);
    }

    handleEvents(now);

    /* Dimming */
    const uint32_t dimAfter = settings.get(Setting::DimAfter);
    if (!dimmed && dimAfter > 0 && now - lastActivity >= dimAfter * 1000UL)
    {
        dimmed = true;
        link.setBrightness(settings.get(Setting::DimBrightness));
    }

    refresh(now);
    link.flush();
}

bool TouchUi::wake(unsigned long now)
{
    lastActivity = now;
    if (!dimmed)
    {
        return false;
    }
    dimmed = false;
    link.setBrightness(settings.get(Setting::Brightness));
    return true;
}

void TouchUi::handleEvents(unsigned long now)
{
    /* Start-up page: START_PAGE_MS counts from the moment the display holds
     * the right values */
    if (displaySeen && !startConfirmed && (link.verified() || now - startedAt >= START_CONFIRM_MS))
    {
        startConfirmed = true;
        startedAt = now;
    }

    /* Until the start-up homing ends or for a moment */
    if (page == PageStart && startConfirmed && sys.state() != SystemController::State::Homing &&
        now - startedAt >= START_PAGE_MS)
    {
        showPage(PageHome);
    }

    const int8_t homingEvent = sys.takeHomingEvent();
    if (homingEvent != 0)
    {
        if (page == PopHoming)
        {
            closePopup();
        }
        afterHoming(homingEvent > 0);
        if (homingEvent == -1)
        {
            beepError();
        }
    }

    const int8_t limit = sys.takeLimitEvent();
    if (limit != 0)
    {
        link.set(VP_LIMIT, limit > 0 ? 0 : 1);
        if (settings.get(Setting::LimitSound))
        {
            link.beep(300);
        }
        if (page != PopFault)
        {
            openPopup(PopLimit);
        }
    }

    if (sys.takeDriverNoReplyEvent() && page != PopFault)
    {
        link.set(VP_FAULT, (uint8_t)StepperDriver::FaultCode::NoReply);
        beepError();
        openPopup(PopFault);
    }

    if (sys.state() == SystemController::State::Fault && page != PopFault)
    {
        link.set(VP_FAULT, (uint8_t)sys.stepperDriver().faultCode());
        beepError();
        openPopup(PopFault);
    }

    if (sys.state() == SystemController::State::Homing && page != PopHoming && page != PageStart &&
        page != PopFault)
    {
        openPopup(PopHoming);
    }

    /* A move from the Move / Positions page ended: back to the page without
     * STOP */
    if (!sys.isPositioning())
    {
        if (page == PageMoveStop || page == PagePositionsStop)
        {
            showPage(page == PageMoveStop ? PageMove : PagePositions);
        }
        if (underPopup == PageMoveStop || underPopup == PagePositionsStop)
        {
            underPopup = underPopup == PageMoveStop ? PageMove : PagePositions;
        }
    }
}

/* --- Pages ------------------------------------------------------------------ */

bool TouchUi::inSettingsArea(uint8_t p)
{
    return (p >= PageSetMove && p <= PageSystem) || p == PageKeypadSetting || p == PageBacklashMeasure ||
           p == PageBacklashResult;
}

uint8_t TouchUi::settingsPageOf(uint8_t index)
{
    if (index < 16)
    {
        return PageSetMove;
    }
    if (index < 32)
    {
        return PageSetMechanics;
    }
    if (index < 48)
    {
        return PageSetHoming;
    }
    if (index < 56)
    {
        return PageSetDriver;
    }
    return PageSetDisplay;
}

void TouchUi::showPage(uint8_t p)
{
    page = p;
    const uint8_t offset = settings.get(Setting::Language) ? LANGUAGE_OFFSET : 0;
    link.showPage(p + offset);
    refreshNow = true;
}

void TouchUi::openPopup(uint8_t p)
{
    if (!isPopup(page))
    {
        underPopup = page == PageStart ? PageHome : page;
    }
    showPage(p);
}

void TouchUi::closePopup()
{
    showPage(underPopup);
}

uint8_t TouchUi::movePage() const
{
    return sys.isPositioning() ? PageMoveStop : PageMove;
}

uint8_t TouchUi::positionsPage() const
{
    return sys.isPositioning() ? PagePositionsStop : PagePositions;
}

void TouchUi::goTab(uint8_t target)
{
    if (inSettingsArea(page) && target != PageSettings && settings.unsavedCount() > 0)
    {
        pendingTab = target;
        openPopup(PopSave);
        return;
    }
    switch (target)
    {
    case PageMove:
        showPage(movePage());
        break;
    case PagePositions:
        showPage(positionsPage());
        break;
    default:
        showPage(target);
        break;
    }
}

void TouchUi::goBack()
{
    switch (page)
    {
    case PageSetMove:
    case PageSetMechanics:
    case PageSetHoming:
    case PageSetDriver:
    case PageSetDisplay:
    case PageDiagnostics:
    case PageSystem:
        showPage(PageSettings);
        break;
    case PageBacklashPrepare:
    case PageBacklashMeasure:
    case PageBacklashResult:
        sys.stopMotion();
        showPage(PageDiagnostics);
        break;
    case PageKeypadGoto:
        showPage(movePage());
        break;
    case PageKeypadSlot:
        showPage(positionsPage());
        break;
    case PageKeypadSetting:
        showPage(settingsPageOf(keypadSetting));
        break;
    default:
        showPage(PageHome);
        break;
    }
}

/* --- Keys --------------------------------------------------------------------- */

void TouchUi::handleKey(uint16_t code)
{
    if (isPopup(page))
    {
        handlePopupKey(code);
        return;
    }

    if (code >= KEY_OPTION_SETTING && code < KEY_OPTION_SETTING + 4 * Setting::Count)
    {
        const uint8_t index = (code - KEY_OPTION_SETTING) / 4;
        const SettingDef *d = Settings::def(index);
        const uint8_t option = (code - KEY_OPTION_SETTING) % 4;
        if (d != nullptr && d->options > option)
        {
            changeSetting(index, option);
        }
        return;
    }
    if (code >= KEY_NUMERIC_SETTING && code < KEY_NUMERIC_SETTING + Setting::Count)
    {
        openSettingKeypad(code - KEY_NUMERIC_SETTING);
        return;
    }
    if (code >= KEY_DIGIT && code <= KEY_CURRENT)
    {
        handleKeypadKey(code);
        return;
    }
    if (code >= KEY_TAB_HOME && code <= KEY_TAB_SETTINGS)
    {
        goTab(PageHome + (code - KEY_TAB_HOME));
        return;
    }
    if (code >= KEY_MODE && code < KEY_MODE + 3)
    {
        sys.setMode(code - KEY_MODE);
        return;
    }
    if (code >= KEY_STEP_SIZE && code < KEY_STEP_SIZE + 8)
    {
        stepIndex = code - KEY_STEP_SIZE;
        return;
    }
    if (code >= KEY_SLOT_SAVE && code < KEY_SLOT_SAVE + Settings::SLOTS)
    {
        openSlotKeypad(code - KEY_SLOT_SAVE);
        return;
    }
    if (code >= KEY_SLOT_GO && code < KEY_SLOT_GO + Settings::SLOTS)
    {
        const uint8_t slot = code - KEY_SLOT_GO;
        if (settings.slot(slot) == Settings::EMPTY)
        {
            beepError();
            return;
        }
        goToTarget(slot, settings.slot(slot));
        return;
    }
    if (code >= KEY_TILE && code < KEY_TILE + sizeof(TILE_PAGES))
    {
        showPage(TILE_PAGES[code - KEY_TILE]);
        return;
    }

    switch (code)
    {
    case KEY_BACK:
        goBack();
        break;

    case KEY_STOP:
        sys.stopMotion();
        break;

    case KEY_HOMING:
        if (!sys.startHoming())
        {
            beepError();
        }
        break;

    case KEY_REL_ZERO:
        sys.setRelativeZero();
        break;

    case KEY_STEP_UP:
    case KEY_STEP_DOWN:
    {
        const int32_t um = STEPS_UM[stepIndex] * (code == KEY_STEP_UP ? 1 : -1);
        if (sys.stepBy(um))
        {
            if (page == PageMove)
            {
                showPage(PageMoveStop);
            }
        }
        else
        {
            beepError();
        }
        break;
    }

    case KEY_GOTO:
        openGotoKeypad();
        break;

    case KEY_PARK:
        goToTarget(TARGET_PARK, settings.get(Setting::Park));
        break;

    case KEY_LAST_POSITION:
        if (settings.lastPosition() == Settings::EMPTY)
        {
            beepError();
            break;
        }
        goToTarget(TARGET_LAST, settings.lastPosition());
        break;

    case KEY_SAVE:
        settings.save();
        beepOk();
        break;

    case KEY_CALIBRATE:
        sys.calibrateJoystick();
        beepOk();
        break;

    case KEY_TEST_UP:
    case KEY_TEST_DOWN:
        if (!sys.stepBy(code == KEY_TEST_UP ? 1000 : -1000, false))
        {
            beepError();
        }
        break;

    case KEY_BACKLASH:
        showPage(PageBacklashPrepare);
        break;

    case KEY_BL_START:
        /* Take up the backlash on one side: move down, then measure up.
         * Compensation is off for all wizard moves. */
        if (!sys.stepBy(-BACKLASH_PRELOAD_UM, false))
        {
            beepError();
            break;
        }
        backlashTravel = 0;
        showPage(PageBacklashMeasure);
        break;

    case KEY_BL_STEP:
        if (sys.stepBy(BACKLASH_STEP_UM, false))
        {
            backlashTravel += BACKLASH_STEP_UM;
        }
        else
        {
            beepError();
        }
        break;

    case KEY_BL_MOVED:
        showPage(PageBacklashResult);
        break;

    case KEY_BL_REPEAT:
        showPage(PageBacklashPrepare);
        break;

    case KEY_BL_SAVE:
        if (settings.valid(Setting::Backlash, backlashTravel))
        {
            changeSetting(Setting::Backlash, backlashTravel);
            showPage(PageDiagnostics);
        }
        else
        {
            beepError();
        }
        break;

    case KEY_EXPORT:
        settings.exportTo(Serial);
        beepOk();
        break;

    case KEY_DISCARD:
        settings.discard();
        sys.applySettings();
        applyDisplayConfig();
        showPage(page);
        break;

    case KEY_RESTART:
        settings.service(millis(), true);
        delay(50);
        ESP.restart();
        break;

    case KEY_FACTORY_RESET:
        openPopup(PopReset);
        break;

    default:
        break;
    }
}

void TouchUi::handlePopupKey(uint16_t code)
{
    switch (page)
    {
    case PopHoming:
        if (code == KEY_POP_CANCEL)
        {
            sys.cancelHoming();
        }
        break;

    case PopLimit:
        if (code == KEY_POP_OK)
        {
            closePopup();
        }
        else if (code == KEY_POP_HOMING)
        {
            closePopup();
            sys.startHoming();
        }
        break;

    case PopFault:
        if (code == KEY_POP_CONFIRM)
        {
            if (sys.clearFault())
            {
                closePopup();
            }
            else
            {
                beepError();
            }
        }
        break;

    case PopNotHomed:
        if (code == KEY_POP_HOMING)
        {
            closePopup();
            if (!sys.startHoming())
            {
                pendingMove = false;
                beepError();
            }
        }
        else if (code == KEY_POP_CANCEL)
        {
            pendingMove = false;
            closePopup();
        }
        break;

    case PopSave:
        if (code == KEY_POP_SAVE || code == KEY_POP_DISCARD)
        {
            if (code == KEY_POP_SAVE)
            {
                settings.save();
            }
            else
            {
                settings.discard();
                sys.applySettings();
                applyDisplayConfig();
            }
            /* No unsaved changes left, so this goes straight to the tab */
            goTab(pendingTab);
        }
        else if (code == KEY_POP_OK || code == KEY_POP_CANCEL)
        {
            closePopup();
        }
        break;

    case PopReset:
        if (code == KEY_POP_ERASE)
        {
            settings.factoryReset();
            delay(50);
            ESP.restart();
        }
        else if (code == KEY_POP_CANCEL)
        {
            closePopup();
        }
        break;

    default:
        break;
    }
}

/* --- Actions ------------------------------------------------------------------ */

void TouchUi::goToTarget(uint8_t targetIndex, int32_t zUm)
{
    if (!sys.isHomed())
    {
        pendingMove = true;
        pendingZ = zUm;
        link.set(VP_NOT_HOMED, targetIndex);
        openPopup(PopNotHomed);
        return;
    }

    if (!sys.moveToZ(zUm))
    {
        beepError();
        return;
    }
    showStopPage();
}

void TouchUi::showStopPage()
{
    if (page == PagePositions)
    {
        showPage(PagePositionsStop);
    }
    else if (page == PageMove || page == PageKeypadGoto)
    {
        showPage(PageMoveStop);
    }
}

void TouchUi::afterHoming(bool ok)
{
    const bool pending = pendingMove;
    pendingMove = false;
    if (!ok)
    {
        return;
    }

    bool started = false;
    if (pending)
    {
        started = sys.moveToZ(pendingZ);
        if (!started)
        {
            beepError();
        }
    }
    else if (settings.get(Setting::HomeAfter) == 1 && settings.lastPosition() != Settings::EMPTY)
    {
        started = sys.moveToZ(settings.lastPosition());
    }
    if (started)
    {
        showStopPage();
    }
}

void TouchUi::changeSetting(uint8_t index, int32_t value)
{
    if (!settings.set(index, value))
    {
        beepError();
        return;
    }
    sys.settingChanged(index);

    switch (index)
    {
    case Setting::Language:
        showPage(page);
        break;
    case Setting::Brightness:
    case Setting::KeySound:
        applyDisplayConfig();
        break;
    default:
        break;
    }
}

void TouchUi::applyDisplayConfig()
{
    dimmed = false;
    link.setBrightness(settings.get(Setting::Brightness));
    link.setSystemConfig(DISPLAY_SYSTEM_CONFIG | (settings.get(Setting::KeySound) ? 0x08 : 0x00));
}

void TouchUi::beepError()
{
    link.beep(250);
}

void TouchUi::beepOk()
{
    link.beep(80);
}

/* --- Keypad ------------------------------------------------------------------- */

void TouchUi::openGotoKeypad()
{
    keypad = Keypad::Goto;
    keypadRel = lastGotoRel;
    entry[0] = '\0';
    writeKeypadRange();
    showPage(PageKeypadGoto);
}

void TouchUi::openSlotKeypad(uint8_t slot)
{
    keypad = Keypad::Slot;
    keypadRel = false;
    keypadSlot = slot;
    link.set(VP_KP_SLOT, slot + 1);
    if (settings.slot(slot) == Settings::EMPTY)
    {
        entry[0] = '\0';
    }
    else
    {
        setEntry(settings.slot(slot), 3);
    }
    writeKeypadRange();
    showPage(PageKeypadSlot);
}

void TouchUi::openSettingKeypad(uint8_t index)
{
    const int k = Settings::keypadPosition(index);
    const SettingDef *d = Settings::def(index);
    if (k < 0 || d == nullptr)
    {
        return;
    }
    keypad = Keypad::Setting;
    keypadSetting = index;
    link.set(VP_KP_SETTING, k);
    setEntry(settings.get(index), d->decimals);
    showPage(PageKeypadSetting);
}

void TouchUi::writeKeypadRange()
{
    int32_t lo, hi;
    sys.zRange(lo, hi);
    if (keypadRel)
    {
        lo -= sys.relativeZeroUm();
        hi -= sys.relativeZeroUm();
    }
    link.set(VP_KP_REL, keypadRel ? 1 : 0);
    link.set32(VP_KP_FROM, lo);
    link.set32(VP_KP_TO, hi);
}

uint8_t TouchUi::keypadDecimals() const
{
    if (keypad == Keypad::Setting)
    {
        const SettingDef *d = Settings::def(keypadSetting);
        return d ? d->decimals : 0;
    }
    return 3;
}

void TouchUi::handleKeypadKey(uint16_t code)
{
    if (page != PageKeypadGoto && page != PageKeypadSlot && page != PageKeypadSetting)
    {
        return;
    }

    if (code >= KEY_DIGIT && code < KEY_DIGIT + 10)
    {
        keypadType('0' + (code - KEY_DIGIT));
        return;
    }

    switch (code)
    {
    case KEY_DOT:
        keypadType('.');
        break;
    case KEY_SIGN:
        keypadType('-');
        break;
    case KEY_BACKSPACE:
    {
        const size_t n = strlen(entry);
        if (n > 0)
        {
            entry[n - 1] = '\0';
        }
        break;
    }
    case KEY_CLEAR:
        entry[0] = '\0';
        break;
    case KEY_OK:
        keypadOk();
        break;
    case KEY_CANCEL:
        goBack();
        break;
    case KEY_ABS:
    case KEY_REL:
        if (keypad != Keypad::Setting)
        {
            keypadRel = code == KEY_REL;
            writeKeypadRange();
        }
        break;
    case KEY_CURRENT:
        if (keypad == Keypad::Setting)
        {
            const SettingDef *d = Settings::def(keypadSetting);
            if (d)
            {
                setEntry(d->def, d->decimals);
            }
        }
        else
        {
            setEntry(keypadRel ? sys.relativeZUm() : sys.zUm(), 3);
        }
        break;
    default:
        break;
    }
}

void TouchUi::keypadType(char c)
{
    const size_t n = strlen(entry);
    const uint8_t decimals = keypadDecimals();
    const char *dot = strchr(entry, '.');

    if (c == '-')
    {
        if (keypad == Keypad::Setting)
        {
            return;
        }
        if (entry[0] == '-')
        {
            memmove(entry, entry + 1, n);
        }
        else if (n < ENTRY_CELLS)
        {
            memmove(entry + 1, entry, n + 1);
            entry[0] = '-';
        }
        else
        {
            beepError();
        }
        return;
    }

    if (c == '.')
    {
        if (decimals == 0 || dot != nullptr || n + 2 > ENTRY_CELLS)
        {
            beepError();
            return;
        }
        if (n == 0 || (n == 1 && entry[0] == '-'))
        {
            strcat(entry, "0");
        }
        strcat(entry, ".");
        return;
    }

    /* Digit */
    if (dot != nullptr && strlen(dot + 1) >= decimals)
    {
        beepError();
        return;
    }
    /* No leading zeros: "0" + "5" = "5" */
    if (strcmp(entry, "0") == 0 || strcmp(entry, "-0") == 0)
    {
        entry[strlen(entry) - 1] = c;
        return;
    }
    if (n >= ENTRY_CELLS)
    {
        beepError();
        return;
    }
    entry[n] = c;
    entry[n + 1] = '\0';
}

void TouchUi::setEntry(int32_t value, uint8_t decimals)
{
    const int32_t scale = pow10i(decimals);
    const uint32_t a = value < 0 ? -(int64_t)value : value;
    char buf[24];
    if (decimals == 0)
    {
        snprintf(buf, sizeof(buf), "%s%lu", value < 0 ? "-" : "", (unsigned long)a);
    }
    else
    {
        snprintf(buf, sizeof(buf), "%s%lu.%0*lu", value < 0 ? "-" : "", (unsigned long)(a / scale), decimals,
                 (unsigned long)(a % scale));
    }
    if (strlen(buf) > ENTRY_CELLS)
    {
        buf[0] = '\0';
    }
    strcpy(entry, buf);
}

bool TouchUi::parseEntry(uint8_t decimals, int32_t &value) const
{
    const char *p = entry;
    bool negative = false;
    if (*p == '-')
    {
        negative = true;
        p++;
    }
    if (*p == '\0')
    {
        return false;
    }

    int64_t v = 0;
    int fraction = -1;
    for (; *p; p++)
    {
        if (*p == '.')
        {
            fraction = 0;
            continue;
        }
        v = v * 10 + (*p - '0');
        if (fraction >= 0)
        {
            fraction++;
        }
    }
    for (int f = fraction < 0 ? 0 : fraction; f < decimals; f++)
    {
        v *= 10;
    }
    if (v > INT32_MAX)
    {
        return false;
    }
    value = negative ? -(int32_t)v : (int32_t)v;
    return true;
}

void TouchUi::keypadOk()
{
    int32_t value;
    if (!parseEntry(keypadDecimals(), value))
    {
        beepError();
        return;
    }

    switch (keypad)
    {
    case Keypad::Goto:
    {
        const int32_t z = keypadRel ? sys.relativeZeroUm() + value : value;
        if (sys.isHomed())
        {
            int32_t lo, hi;
            sys.zRange(lo, hi);
            if (z < lo || z > hi)
            {
                beepError();
                return;
            }
        }
        lastGoto = value;
        lastGotoRel = keypadRel;
        if (!keypadRel && !sys.isHomed())
        {
            /* Pop-up over the Move page, not over the keypad */
            page = PageMove;
            goToTarget(TARGET_GOTO, z);
            return;
        }
        if (!sys.moveToZ(z))
        {
            beepError();
            return;
        }
        showPage(PageMoveStop);
        break;
    }

    case Keypad::Slot:
    {
        const int32_t z = keypadRel ? sys.relativeZeroUm() + value : value;
        int32_t lo, hi;
        sys.zRange(lo, hi);
        if (z < lo || z > hi)
        {
            beepError();
            return;
        }
        settings.setSlot(keypadSlot, z);
        showPage(positionsPage());
        break;
    }

    case Keypad::Setting:
        if (!settings.valid(keypadSetting, value))
        {
            beepError();
            return;
        }
        changeSetting(keypadSetting, value);
        showPage(settingsPageOf(keypadSetting));
        break;
    }
}

/* --- Display values ------------------------------------------------------------ */

void TouchUi::writeSettings()
{
    for (uint8_t i = 0; i < Setting::Count; i++)
    {
        const SettingDef *d = Settings::def(i);
        if (d == nullptr)
        {
            continue;
        }
        if (i == Setting::Park)
        {
            link.set32(VP_SETTING + i, settings.get(i));
        }
        else
        {
            link.set(VP_SETTING + i, (uint16_t)settings.get(i));
        }
    }
    const uint16_t off = settings.get(Setting::Uart) ? 0 : 1;
    link.set(VP_SETTING_OFF + Setting::RunCurrent, off);
    link.set(VP_SETTING_OFF + Setting::HoldCurrent, off);
    link.set(VP_SETTING_OFF + Setting::SpreadCycle, off);
}

void TouchUi::refresh(unsigned long now)
{
    const bool moving = sys.isMoving();
    unsigned long interval = moving ? REFRESH_MOVING_MS : REFRESH_IDLE_MS;
    if (page == PageDiagnostics)
    {
        interval = min(interval, REFRESH_DIAGNOSTICS_MS);
    }
    if (!refreshNow && now - lastRefresh < interval)
    {
        return;
    }
    refreshNow = false;
    lastRefresh = now;

    /* --- Status block --- */
    link.set32(VP_Z, sys.zUm());
    link.set32(VP_Z_REL, sys.relativeZUm());

    const float speed = sys.speedUmS();
    const float fullScale = max(sys.fullScaleUmS(), 1.0f);
    link.set(VP_SPEED, (uint16_t)lroundf(fabsf(speed) / 10.0f));
    const int bar = 10 - (int)lroundf(constrain(speed / fullScale, -1.0f, 1.0f) * 10.0f);
    link.set(VP_SPEED_BAR, constrain(bar, 0, 20));
    link.set(VP_SPEED_ARROW, fabsf(speed) < 1.0f ? 0 : (speed > 0 ? 1 : 2));
    link.set(VP_GAUGE, (uint16_t)lroundf(sys.travelFraction() * 40.0f));

    const StepperDriver::State driverState = sys.stepperDriver().state();
    const bool uartOk = driverState == StepperDriver::State::Ok;
    const uint8_t unsaved = settings.unsavedCount();
    uint16_t flags = 0;
    flags |= sys.isHomed() ? 1 << 0 : 0;
    flags |= uartOk ? 1 << 1 : 0;
    flags |= moving ? 1 << 2 : 0;
    flags |= sys.topSwitch() ? 1 << 3 : 0;
    flags |= sys.bottomSwitch() ? 1 << 4 : 0;
    flags |= driverState == StepperDriver::State::Fault ? 1 << 5 : 0;
    flags |= unsaved > 0 ? 1 << 6 : 0;
    link.set(VP_FLAGS, flags);
    link.set(VP_MODE, sys.mode());
    link.set(VP_STATUS_BAR, sys.mode() * 4 + (sys.isHomed() ? 2 : 0) + (uartOk ? 1 : 0));
    link.set(VP_SLIDER, settings.slider());
    link.set32(VP_MOVE_TARGET, sys.moveTargetUm());
    link.set(VP_MOVE_PROGRESS, sys.moveProgress());

    /* --- Move page --- */
    link.set(VP_STEP, stepIndex);
    link.set(VP_STEP_UM, STEPS_UM[stepIndex]);
    link.set32(VP_GOTO, lastGoto);
    link.set(VP_GOTO_REL, lastGotoRel ? 1 : 0);

    /* --- Keypad entry, right-aligned --- */
    const int n = strlen(entry);
    for (int i = 0; i < ENTRY_CELLS; i++)
    {
        const int c = n - ENTRY_CELLS + i;
        uint16_t cell = 0;
        if (c >= 0)
        {
            const char ch = entry[c];
            cell = ch == '.' ? 11 : (ch == '-' ? 12 : (uint16_t)(ch - '0' + 1));
        }
        link.set(VP_KP_ENTRY + i, cell);
    }

    /* --- Positions --- */
    for (uint8_t i = 0; i < Settings::SLOTS; i++)
    {
        const int32_t v = settings.slot(i);
        link.set32(VP_SLOT + 2 * i, v == Settings::EMPTY ? 0 : v);
        link.set(VP_SLOT_STATE + i, v == Settings::EMPTY ? 0 : 1);
    }
    const int32_t last = settings.lastPosition();
    link.set32(VP_LAST_POSITION, last == Settings::EMPTY ? 0 : last);

    /* --- Pop-ups and start-up --- */
    const bool homing = sys.state() == SystemController::State::Homing;
    const uint8_t step = sys.homingStep();
    link.set(VP_HOMING, (step - 1) + 3 * sys.homingDirection());
    link.set(VP_START_HOMING, homing ? step : 0);
    link.set(VP_UNSAVED, min(unsaved, MAX_UNSAVED_SHOWN));

    /* --- Settings --- */
    writeSettings();

    /* --- Driver, system, diagnostics --- */
    link.set(VP_DRIVER_STATE, (uint16_t)driverState);
    link.set(VP_TEMPERATURE, sys.stepperDriver().temperature());
    link.set(VP_VERSION, FIRMWARE_VERSION_X10);
    link.set(VP_LAST_HOMING, sys.lastHomingResult());
    const uint32_t minutes = (uint32_t)(esp_timer_get_time() / 60000000LL);
    link.set(VP_UPTIME_H, (uint16_t)min<uint32_t>(minutes / 60, 65535));
    link.set(VP_UPTIME_M, minutes % 60);
    link.set(VP_BACKLASH, backlashTravel);

    if (page == PageDiagnostics)
    {
        const Joystick &joy = sys.joy();
        link.set(VP_TOP_SWITCH, sys.topSwitch());
        link.set(VP_BOTTOM_SWITCH, sys.bottomSwitch());
        link.set(VP_JOY_BUTTON, joy.isButtonPressed());

        uint16_t row = 6;
        switch (driverState)
        {
        case StepperDriver::State::Ok:
            row = DRIVER_ADDRESS;
            break;
        case StepperDriver::State::Fault:
            row = 4;
            break;
        case StepperDriver::State::NoReply:
            row = 5;
            break;
        case StepperDriver::State::UartOff:
            row = 6;
            break;
        }
        link.set(VP_DRIVER_ROW, row);

        const int x = constrain(joy.rawX(), 0, 4095);
        const int y = constrain(joy.rawY(), 0, 4095);
        link.set(VP_JOY_X, x);
        link.set(VP_JOY_Y, y);
        /* Up (higher Y reading) is at the top of the box */
        const int gx = (x * 11 + 2047) / 4095;
        const int gy = ((4095 - y) * 11 + 2047) / 4095;
        link.set(VP_JOY_DOT, gx + 12 * gy);
        link.set(VP_JOY_CX, joy.centerXValue());
        link.set(VP_JOY_CY, joy.centerYValue());
        link.set32(VP_MICROSTEPS, sys.microstepsFromZero());

        /* Longest loop over about a second, 0.1 ms */
        const uint32_t loopUs = sys.takeLoopMaxUs();
        const uint16_t tenths = (uint16_t)min<uint32_t>((loopUs + 50) / 100, 9999);
        if (tenths > loopTenthsMs || now - lastSlowRefresh >= 1000)
        {
            loopTenthsMs = tenths;
            lastSlowRefresh = now;
        }
        link.set(VP_LOOP_TIME, loopTenthsMs);
    }
}

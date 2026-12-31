#pragma once

#define FIRMWARE_VERSION                            "0.8"
/* Shown on the display (start-up and system page): version x 10 */
#define FIRMWARE_VERSION_X10                        8

#define DEBUG                                       false
#define DEBUG_STATUS_INTERVAL_MS                    250

/* ---------------------------------------------------------------------------
 * Settings
 *
 * Speeds, accelerations, mechanics, homing, the driver current and the
 * display options are user settings, edited on the touch display and stored
 * in NVS (lib/settings/Settings.cpp, docs/display-spec.md section 6). The
 * values below are only the fixed hardware parameters.
 * ------------------------------------------------------------------------- */

/* ---------------------------------------------------------------------------
 * TMC2209 driver
 *
 * Settings > Driver > UART link OFF (current wiring, PDN_UART not
 * connected): standalone mode. Motor current is set with the VREF
 * potentiometer on the module, microstepping by the MS1/MS2 pins and the
 * chopper mode by the SPREAD pin (open/GND = StealthChop). The setting
 * Mechanics > Microsteps must match the MS1/MS2 wiring:
 *   GND/GND = 8, 3.3V/GND = 32, GND/3.3V = 64, 3.3V/3.3V = 16 (MS1/MS2).
 *
 * UART link ON: connect PDN_UART to GPIO 21 directly and to GPIO 22 through
 * 1 kOhm (see docs/wiring.md). The firmware then sets the current,
 * microstepping and chopper mode and monitors driver faults.
 * ------------------------------------------------------------------------- */

#define DRIVER_UART_BAUD                            115200
/* UART address = MS1 + 2 * MS2. Both MS pins to 3.3 V = address 3 */
#define DRIVER_ADDRESS                              3
/* Sense resistor on the driver module (most TMC2209 modules: 0.11 Ohm) */
#define DRIVER_R_SENSE                              0.11f

/* How often the driver status is checked for faults / reset */
#define DRIVER_CHECK_INTERVAL_MS                    500
/* How often the driver is probed while it does not respond (e.g. no motor
 * power yet) */
#define DRIVER_RETRY_INTERVAL_MS                    1000

/* ---------------------------------------------------------------------------
 * Motion
 *
 * Positive velocity / position means "up" (towards the upper endstop).
 * Position 0 is the point where the homing switch triggers; the soft limits
 * after homing are "switch margin" and "travel length" from it (settings).
 * ------------------------------------------------------------------------- */

/* Requests below this speed (steps/s) are treated as "stop" */
#define STEPPER_MIN_SPEED                           2

/* How often the joystick command is turned into a new speed request */
#define MOTION_CONTROLLER_UPDATE_INTERVAL_MS        20

/* ---------------------------------------------------------------------------
 * Touch display (DWIN T5L, docs/display-spec.md)
 * ------------------------------------------------------------------------- */

#define DISPLAY_UART_BAUD                           115200
/* VP 0x0080 configuration written at start-up: bit4 automatic upload,
 * bits1-0 rotation (2 = 180 degrees, as in the CFG of display/DWIN_SET).
 * The touch sound bit (bit3) comes from the "key sound" setting. */
#define DISPLAY_SYSTEM_CONFIG                       0x12

/* ---------------------------------------------------------------------------
 * Joystick
 * ------------------------------------------------------------------------- */

/* Fallback centre values (until "calibrate centre" in Diagnostics stores
 * measured ones). At boot the centre is measured automatically; if the
 * measurement is further than JOYSTICK_CALIBRATION_TOLERANCE from the
 * fallback (joystick held during boot), the fallback is used instead.
 * The dead zone, curve and direction are settings. */
#define JOYSTICK_CENTER_X                           1800
#define JOYSTICK_CENTER_Y                           1800
#define JOYSTICK_CALIBRATION_SAMPLES                64
#define JOYSTICK_CALIBRATION_TOLERANCE              400

#define JOYSTICK_XMIN_VALUE                         0
#define JOYSTICK_XMAX_VALUE                         3800
#define JOYSTICK_YMIN_VALUE                         250
#define JOYSTICK_YMAX_VALUE                         3200

/* ADC oversampling per update and exponential filter (0..1, higher = faster) */
#define JOYSTICK_OVERSAMPLING                       4
#define JOYSTICK_FILTER_ALPHA                       0.35f

#define JOYSTICK_UPDATE_INTERVAL_MS                 10
/* After a start the joystick works only after resting in the centre this long */
#define JOYSTICK_ARM_MS                             300

/* A positioning move (GO TO, steps, stored positions) is stopped by the
 * joystick only after a deflection of at least this much (0..1) lasting
 * JOYSTICK_TAKEOVER_MS, so ADC noise from the running motor cannot stop it.
 * The same deflection wakes a dimmed display. */
#define JOYSTICK_TAKEOVER_DEFLECTION                0.25f
#define JOYSTICK_TAKEOVER_MS                        150

/* ---------------------------------------------------------------------------
 * Button
 * ------------------------------------------------------------------------- */

#define BUTTON_DEBOUNCE_MS                          30
#define BUTTON_LONG_PRESS_MS                        800

/* ---------------------------------------------------------------------------
 * Endstops
 *
 * Internal pull-ups, fail-safe wiring: HIGH = triggered.
 * - Slotted optical sensors (e.g. TCST2103/TCST2106): LED through 100 Ohm
 *   from 3.3 V, phototransistor emitter to GND, collector to the pin. A free
 *   slot reads LOW; a blocked slot, a dead LED or a broken wire reads HIGH.
 * - Normally-closed switches to GND: a closed switch reads LOW, a pressed
 *   switch or a broken wire reads HIGH.
 * A trigger is reported immediately; release must be stable for
 * ENDSTOP_RELEASE_DEBOUNCE_MS before motion is allowed again.
 * ------------------------------------------------------------------------- */

#define ENDSTOP_TRIGGERED_LEVEL                     HIGH
#define ENDSTOP_RELEASE_DEBOUNCE_MS                 20

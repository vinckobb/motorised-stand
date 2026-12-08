#pragma once

#define FIRMWARE_VERSION                            "0.3"

#define DEBUG                                       false
#define DEBUG_STATUS_INTERVAL_MS                    250

/* ---------------------------------------------------------------------------
 * TMC2209 driver
 *
 * DRIVER_UART_ENABLED false (current wiring, PDN_UART not connected):
 *   standalone mode. Motor current is set with the VREF potentiometer on the
 *   module, microstepping by the MS1/MS2 pins (both to 3.3 V = 16) and the
 *   chopper mode by the SPREAD pin (open/GND = StealthChop). The settings
 *   below marked "UART only" have no effect, and driver faults (overheat,
 *   short) are not detected.
 *   STEPPER_MICROSTEPS must match the MS1/MS2 wiring:
 *   GND/GND = 8, 3.3V/GND = 32, GND/3.3V = 64, 3.3V/3.3V = 16
 *   (MS1/MS2).
 *
 * DRIVER_UART_ENABLED true: connect PDN_UART to GPIO 16 directly and to
 *   GPIO 17 through 1 kOhm (see docs/wiring.md). The firmware then sets the
 *   current, microstepping and chopper mode and monitors driver faults.
 * ------------------------------------------------------------------------- */

#define DRIVER_UART_ENABLED                         false

#define DRIVER_UART_BAUD                            115200
/* UART address = MS1 + 2 * MS2. Both MS pins to 3.3 V = address 3 */
#define DRIVER_ADDRESS                              3
/* UART only. Sense resistor on the driver module (most TMC2209 modules: 0.11 Ohm) */
#define DRIVER_R_SENSE                              0.11f

/* UART only. Motor RMS current in mA. Start low and increase until the axis moves the
 * load reliably; check the motor rating (typically 1.0 - 1.7 A for NEMA17). */
#define DRIVER_RUN_CURRENT_MA                       800
/* UART only. Hold current as a fraction of the run current (applied after standstill) */
#define DRIVER_HOLD_MULTIPLIER                      0.5f

/* Microsteps per full step (interpolated to 256 internally) */
#define STEPPER_MICROSTEPS                          16

/* UART only. true = StealthChop (silent, low vibration), false = SpreadCycle */
#define DRIVER_STEALTHCHOP                          true

/* UART only. How often the driver status is checked for faults / reset */
#define DRIVER_CHECK_INTERVAL_MS                    500
/* How often the driver is probed while it does not respond (e.g. no motor
 * power yet) */
#define DRIVER_RETRY_INTERVAL_MS                    1000

/* ---------------------------------------------------------------------------
 * Motion
 *
 * Speeds are in microsteps/s, accelerations in microsteps/s^2. FULL_STEPS()
 * converts from full steps so values stay valid when the microstepping
 * changes. Positive velocity / position means "up" (towards the upper
 * endstop).
 * ------------------------------------------------------------------------- */

#define FULL_STEPS(x)                               ((x) * STEPPER_MICROSTEPS)

/* Coarse mode (default after boot) */
#define STEPPER_SPEED_STANDARD                      FULL_STEPS(125)
#define STEPPER_ACCELERATION_STANDARD               FULL_STEPS(250)

/* Precise mode (toggled by a short press of the joystick button) */
#define STEPPER_SPEED_PRECISE                       FULL_STEPS(20)
#define STEPPER_ACCELERATION_PRECISE                FULL_STEPS(100)

/* Deceleration used when the joystick is released or moved towards centre.
 * Higher than the acceleration so the axis stops promptly. */
#define STEPPER_DECELERATION                        FULL_STEPS(500)

/* Requests below this speed are treated as "stop" */
#define STEPPER_MIN_SPEED                           2

/* Set to true if the axis moves in the wrong direction */
#define STEPPER_INVERT_DIRECTION                    false

/* Disable the driver after the axis has been idle for a while. The TMC2209
 * already lowers the current to the hold current at standstill, so this is
 * normally not needed. Leave it off on a vertical axis unless the mechanics
 * cannot back-drive (e.g. leadscrew). */
#define STEPPER_AUTO_DISABLE                        false
#define STEPPER_DISABLE_DELAY_MS                    5000

/* How often the joystick command is turned into a new speed request */
#define MOTION_CONTROLLER_UPDATE_INTERVAL_MS        20

/* ---------------------------------------------------------------------------
 * Homing (long press of the joystick button)
 * ------------------------------------------------------------------------- */

/* true = home to the upper endstop (away from the sample - recommended) */
#define HOMING_TOWARDS_TOP                          true

#define HOMING_SPEED_FAST                           FULL_STEPS(100)
#define HOMING_SPEED_SLOW                           FULL_STEPS(10)
#define HOMING_ACCELERATION                         FULL_STEPS(250)

/* Distance to back off from the switch after it triggers. Must be large
 * enough for the switch to release reliably. */
#define HOMING_BACKOFF_STEPS                        FULL_STEPS(100)

/* Give up if the switch is not reached within this distance */
#define HOMING_MAX_TRAVEL_STEPS                     FULL_STEPS(40000)

/* ---------------------------------------------------------------------------
 * Soft limits (active only after successful homing)
 *
 * Position 0 is the point where the homing switch triggers. The axis
 * decelerates so that it stops SOFT_LIMIT_HOME_MARGIN_STEPS before that point
 * instead of hitting the switch.
 * Set SOFT_LIMIT_TRAVEL_STEPS to the usable travel to add a soft limit on the
 * opposite end as well (0 = only the physical endstop protects that end).
 * ------------------------------------------------------------------------- */

#define SOFT_LIMIT_HOME_MARGIN_STEPS                FULL_STEPS(25)
#define SOFT_LIMIT_TRAVEL_STEPS                     0

/* ---------------------------------------------------------------------------
 * Mechanics / units (used for the display)
 * ------------------------------------------------------------------------- */

#define MOTOR_FULL_STEPS_PER_REV                    200
/* Axis travel per motor revolution, e.g. T8 leadscrew = 8 mm */
#define LEADSCREW_LEAD_MM                           8.0f
#define STEPS_PER_MM                                (MOTOR_FULL_STEPS_PER_REV * STEPPER_MICROSTEPS / LEADSCREW_LEAD_MM)

/* true = Z is shown in mm growing downwards (away from the upper endstop) */
#define Z_POSITIVE_DOWN                             true

/* Usable travel between the endstops, for the travel gauge (screen B) */
#define DISPLAY_TRAVEL_MM                           40.0f

/* ---------------------------------------------------------------------------
 * Display (Ender 3 display, ST7920 128x64 LCD over SPI)
 * ------------------------------------------------------------------------- */

#define DISPLAY_ENABLED                             true
/* ST7920 serial clock. The ESP32 hardware SPI sends the bytes back to back,
 * and the ST7920 needs ~72 us to store each byte (16 clocks): above ~200 kHz
 * bytes get lost and the picture scatters or shifts. A full frame takes
 * ~90 ms at 200 kHz; the display has its own task, so motion is not slowed.
 * The lcd_test firmware can try other values at run time. */
#define DISPLAY_SPI_CLOCK                           200000

/* Maximum refresh rate. The display runs in its own task on core 0, so
 * sending a frame (~90 ms) never delays the motion / endstop loop. */
#define DISPLAY_REFRESH_MS                          100
#define DISPLAY_SPLASH_MS                           1200
#define DISPLAY_LIMIT_MESSAGE_MS                    1500

/* Main screen after boot: 0 = number, 1 = travel gauge, 2 = relative */
#define DISPLAY_DEFAULT_VIEW                        0

/* ---------------------------------------------------------------------------
 * Joystick
 * ------------------------------------------------------------------------- */

/* Fallback centre values. At boot the centre is measured automatically; if the
 * measurement is further than JOYSTICK_CALIBRATION_TOLERANCE from these
 * values (joystick held during boot), these values are used instead. */
#define JOYSTICK_CENTER_X                           1800
#define JOYSTICK_CENTER_Y                           1800
#define JOYSTICK_CALIBRATION_SAMPLES                64
#define JOYSTICK_CALIBRATION_TOLERANCE              400

#define JOYSTICK_DEADZONE                           200
#define JOYSTICK_XMIN_VALUE                         0
#define JOYSTICK_XMAX_VALUE                         3800
#define JOYSTICK_YMIN_VALUE                         250
#define JOYSTICK_YMAX_VALUE                         3200

/* ADC oversampling per update and exponential filter (0..1, higher = faster) */
#define JOYSTICK_OVERSAMPLING                       4
#define JOYSTICK_FILTER_ALPHA                       0.35f

#define JOYSTICK_UPDATE_INTERVAL_MS                 10

/* Sideways flick of the joystick (X axis): right = next main screen,
 * left = set relative zero (on the relative screen) */
#define JOYSTICK_FLICK_THRESHOLD                    0.7f
#define JOYSTICK_FLICK_RELEASE                      0.3f
/* Flicks are ignored while Y is deflected more than this (diagonal moves) */
#define JOYSTICK_FLICK_MAX_Y                        0.3f
#define JOYSTICK_INVERT_X                           false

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

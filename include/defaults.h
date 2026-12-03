#pragma once

#define DEBUG                                       false
#define DEBUG_STATUS_INTERVAL_MS                    250

/* ---------------------------------------------------------------------------
 * TMC2209 driver (configured over UART)
 * ------------------------------------------------------------------------- */

#define DRIVER_UART_BAUD                            115200
/* Set by MS1/MS2: both to GND = address 0 */
#define DRIVER_ADDRESS                              0
/* Sense resistor on the driver module (most TMC2209 modules: 0.11 Ohm) */
#define DRIVER_R_SENSE                              0.11f

/* Motor RMS current in mA. Start low and increase until the axis moves the
 * load reliably; check the motor rating (typically 1.0 - 1.7 A for NEMA17). */
#define DRIVER_RUN_CURRENT_MA                       800
/* Hold current as a fraction of the run current (applied after standstill) */
#define DRIVER_HOLD_MULTIPLIER                      0.5f

/* Microsteps per full step (interpolated to 256 internally) */
#define STEPPER_MICROSTEPS                          16

/* true = StealthChop (silent, low vibration), false = SpreadCycle */
#define DRIVER_STEALTHCHOP                          true

/* How often the driver status is checked for faults / reset */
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

/* ---------------------------------------------------------------------------
 * Button
 * ------------------------------------------------------------------------- */

#define BUTTON_DEBOUNCE_MS                          30
#define BUTTON_LONG_PRESS_MS                        800

/* ---------------------------------------------------------------------------
 * Endstops
 *
 * Normally-closed switches to GND with internal pull-ups: a closed switch
 * reads LOW, a pressed switch (or a broken wire) reads HIGH and stops motion.
 * A trigger is reported immediately; release must be stable for
 * ENDSTOP_RELEASE_DEBOUNCE_MS before motion is allowed again.
 * ------------------------------------------------------------------------- */

#define ENDSTOP_TRIGGERED_LEVEL                     HIGH
#define ENDSTOP_RELEASE_DEBOUNCE_MS                 20

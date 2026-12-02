#pragma once

#define DEBUG                                       false
#define DEBUG_STATUS_INTERVAL_MS                    250

/* ---------------------------------------------------------------------------
 * Motion
 *
 * Speeds are in steps/s, accelerations in steps/s^2. Positive velocity means
 * "up" (towards the upper endstop).
 * ------------------------------------------------------------------------- */

/* Coarse mode (default after boot) */
#define STEPPER_SPEED_STANDARD                      1000
#define STEPPER_ACCELERATION_STANDARD               2000

/* Precise mode (toggled by a short press of the joystick button) */
#define STEPPER_SPEED_PRECISE                       150
#define STEPPER_ACCELERATION_PRECISE                800

/* Deceleration used when the joystick is released or moved towards centre.
 * Higher than the acceleration so the axis stops promptly. */
#define STEPPER_DECELERATION                        4000

/* Requests below this speed are treated as "stop" */
#define STEPPER_MIN_SPEED                           2

/* Set to true if the axis moves in the wrong direction */
#define STEPPER_INVERT_DIRECTION                    false

/* Disable the driver after the axis has been idle for a while. This reduces
 * heat and noise, but the motor no longer holds the load. Leave it off on a
 * vertical axis unless the mechanics cannot back-drive (e.g. leadscrew). */
#define STEPPER_AUTO_DISABLE                        false
#define STEPPER_DISABLE_DELAY_MS                    5000

/* How often the joystick command is turned into a new speed request */
#define MOTION_CONTROLLER_UPDATE_INTERVAL_MS        20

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

# Firmware requirements (touch display version)

Requirements collected while designing the DWIN touch display screens. They
apply to the firmware that drives the CXSW043_02 display. Firmware 0.4
implements them, except the items marked **(open)**.

## Endstops

What the current firmware already does (`lib/endstops`, `lib/motion`,
`lib/system`):

- Endstops are read on every main loop iteration, in every state (manual,
  homing, fault).
- Any motion towards a triggered endstop is aborted at once
  (`forceStopAndNewPosition`, no deceleration). This covers every source of
  motion: step, joystick, GO TO, stored position, homing. The aborted move is
  discarded; it does not resume when the endstop is released.
- Motion away from the triggered endstop stays allowed. Motion towards it is
  allowed again only after the input has been released for
  `ENDSTOP_RELEASE_DEBOUNCE_MS` (20 ms).
- Fail-safe wiring: a broken wire or a dead sensor LED reads as triggered.
- During homing, reaching the home switch is the expected result; the wrong
  switch fails the homing.
- In manual mode a hit shows the limit message (display popup PopLimit).

Required changes:

1. **Invalidate the zero on an unexpected hit** (done). With a valid zero the
   soft limits stop the axis before an endstop. If an endstop is hit outside
   homing anyway, steps may have been lost: clear `homed`, show "NOT HOMED" in
   the status bar and ask for homing before GO TO or stored positions.
2. **(open) Stop from an interrupt.** Not done yet: FastAccelStepper is not
   safe to call from an ISR or a second task while the main loop also drives
   it. The main loop stays short (the display UART never blocks; Diagnostics
   shows the longest loop time), so the polled stop reacts within about a
   millisecond. Attach a pin-change interrupt to both
   endstop pins and stop the stepper from the ISR (or from a high-priority
   task), so the reaction time does not depend on the main loop and the
   display UART traffic. Keep the polled check as a second line of defence.

## Collision protection (future, not in the current scope)

Decided to postpone. Goal: stop the motor when the objective hits an object
between the endstops (the lower endstop already limits the travel, so a
user-set lower Z limit is not needed).

Preferred solution: a breakaway camera mount.

- The camera/objective holder sits on the Z carriage on a kinematic mount
  (three balls in V-grooves) and is held down by its weight plus 2-3 magnets
  (preload a few newtons above the camera weight).
- A collision lifts the holder off the mount; it needs 3-5 mm of free lift.
  The kinematic mount returns it to the same position afterwards.
- An optical slot sensor (same type as the endstops) with a flag on the holder
  detects the lift. Fail-safe wiring: seated = LOW, lifted / broken = HIGH.
  Own GPIO, not in series with the lower endstop.
- Firmware: stop at once (interrupt), cancel the move, block motion down,
  allow motion up, show a "COLLISION" popup with "move up 2 mm"; unblock when
  the holder is seated again. The zero stays valid (the motor lost no steps).
  Show the sensor state in Diagnostics.

TMC2209 StallGuard was rejected as the main protection: it detects nothing at
the fine speed (0.8 mm/s = 0.1 rev/s), is borderline at 5 mm/s, and the T8
leadscrew lets the motor push with several tens of newtons before it stalls.
It may be added later as a backup when the driver UART is enabled.

## Motion settings

- **Three motion modes**: COARSE / FINE / MICRO, selected on the home
  screen (replaces the coarse/fine toggle). Each mode has its own maximum
  joystick speed and acceleration. Defaults: 5.0 / 0.80 / 0.10 mm/s and
  10 / 4 / 2 mm/s². One deceleration (20 mm/s²) for all modes.
- One travel speed (3.0 mm/s) for GO TO, steps, stored positions and the
  attachment change. The "travel speed %" slider on the Move and keypad
  screens scales it.
- The slider value is stored in NVS and restored after power-on.

## Display settings

- Position is always shown in mm with 3 decimals; no unit or precision
  setting.
- The display always starts on the Home screen.
- Settings: language SK/EN, brightness, key sound, dim after (0 = never),
  beep at limit, dimmed brightness. A touch on a dimmed display only wakes it.

## Driver settings

- No "disable when idle" option: the T8 leadscrew is not self-locking, so the
  motor always stays energised (hold current).
- The UART address is shown in Diagnostics only.

## System and diagnostics

- System actions: export settings (dump all values to the serial port as a
  backup), discard changes, restart, factory reset. Settings are saved from
  the Save tile in Settings only.
- Factory reset erases everything in NVS after a confirmation, including the
  stored positions P1-P6, the last position and the travel speed slider.
- Backlash measurement wizard in Diagnostics: compensation off,
  move 0.5 mm down, user steps up by 5 µm until the image moves, the travelled
  distance is the backlash; "Save" writes it to Mechanics.

# Firmware requirements (touch display version)

Requirements collected while designing the DWIN touch display screens. They
apply to the firmware that drives the CXSW043_02 display. Items marked
**(new)** are not in the current firmware yet.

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

1. **(new) Invalidate the zero on an unexpected hit.** With a valid zero the
   soft limits stop the axis before an endstop. If an endstop is hit outside
   homing anyway, steps may have been lost: clear `homed`, show "NOT HOMED" in
   the status bar and ask for homing before GO TO or stored positions.
2. **(new) Stop from an interrupt.** Attach a pin-change interrupt to both
   endstop pins and stop the stepper from the ISR (or from a high-priority
   task), so the reaction time does not depend on the main loop and the
   display UART traffic. Keep the polled check as a second line of defence.

## Collision protection (objective hitting an object)

Under evaluation, see the options below. Endstops do not protect the objective
from the sample; something between the endstops does.

| Option | Protects | Cost | Notes |
|---|---|---|---|
| A. Lower Z limit set by the user | Always, if set correctly | Firmware only | Like the focus stop on a microscope: "do not go below this Z". Needs a valid zero. Does not help with an unexpected object. |
| B. Breakaway objective mount with a switch | Any speed, any cause | Small mechanical part + switch | The camera/objective sits on a spring-loaded or magnetic mount; a collision lifts it and opens a switch. Wired fail-safe like the endstops to a free input; handled exactly like the lower endstop. |
| C. TMC2209 StallGuard (sensorless) | Only at higher speeds, and only after a large force | Needs the optional driver UART + DIAG pin | See the limits below. Useful as a backup for coarse moves, not as the main protection. |

StallGuard limits on this axis:

- StallGuard needs back-EMF, so it does not work at low speeds. At the fine
  speed (0.8 mm/s = 0.1 rev/s) it detects nothing; the coarse speed (5 mm/s =
  0.6 rev/s) is borderline and needs tuning (`SGTHRS`, `TCOOLTHRS`).
- The T8 leadscrew turns the motor torque into a large axial force (several
  tens of newtons at 800 mA, i.e. several kilograms). The motor stalls only
  after that force is reached, which is far more than an objective lens or a
  sample can take.

Recommendation: A (cheap, firmware only) plus B (reliable). C only optionally,
when the driver UART is enabled.

# Before this branch is published

**All steps have to come from the hardware, in every mode and on every axis, with the old
stepping removed.** Now this branch only makes that possible: a mode uses it when it moves its
axes with `axis_motion.h`. The others still step from `loop()` or a timer.

## Modes and moves

A box is checked when nothing in it uses `stepTo()`, `stepToContinuous()`, `stepToFinal()`,
`pendingPos` or the timer any more, and it has been tried on a lathe.

- [ ] TURN, FACE and straight THREAD: built, passed on the bench boards (2026-12-29), not on a lathe yet. All are `modeTurn()`.
      The spindle moves use `stepWithSpindle()`, the others `stepToFinal()`, which the hardware makes
      when a mode calls it from `loop()`
- [ ] X in a tapered THREAD, and CONE: built, passed on the bench boards (2026-12-29). X follows the steps that
      Z made, with `axisFollowAxis()`
- [ ] CUT, SLOT, GEAR and XGEAR: built, passed on the bench boards.
- [ ] ELLIPSE: built, passed on the bench boards. Each axis follows the spindle along a straight line that
      is replaced when it is half a step off the curve, `axisFollowCurve()`
- [ ] ASYNC: built, passed on the bench boards. It has a ramp now, and ends at the manual speed
- [ ] Y mode: built, not on the bench boards yet. The same `modeAsync()` as ASYNC. Its speed goes by the motor
      steps and screw of Z, as in the original
- [ ] Joystick mode: its feed is built, passed on the bench boards with the directions from a script.
      An axis that changes direction slows down first; the original stops it dead
- [ ] G-code. All of it in the `gcode` branch, G32 too, only uses `path_motion.h` and `axis_motion.h`, so with
      both merged it runs on the hardware: built, passed on the bench boards. In this branch alone it is
      still the old G-code, which steps the old way. Merge `gcode` before the old stepping is removed
- [ ] Jogging with the arrows, handwheels, and distances typed on the keypad: built, passed on
      the bench boards for Z and X, also with GEAR on. Y not yet. They end where the original ends. When a button is released
      it slows down over what is left, so harder than the acceleration setting if that is short; the
      original stops dead there. The joystick outside of its mode uses the same code, but hasn't been run,
      and neither has jogging in CONE and ASYNC

This branch does all of it by itself, for the modes that `main` has. `threading-v2` and `diamond`
aren't part of it, and need no change: they only use `axis_motion.h`, so they step the old way
without this branch and with the hardware when both are merged. Keep it that way:

- [ ] `threading-v2` and `diamond` compile and work with this branch after the old stepping is
      removed. `thread-offset` looks at `pendingPos`, so it needs another way to see that Z rests

## What `axis_motion.h` still needs for them

`axis-motion` has these now. This branch needs its own versions, with the same names:

- [x] `axisFollow()` going back with the spindle, and a spindle turned by hand, with pauses. Each move
      still goes one way: at rest, and further along than the spindle, it ends, and the next one
      goes back. A spindle that stops or turns back during a cut isn't a fault any more. **Only run in
      a desktop model, see "Check"**
- [x] `axisMoveTo()`, which can change on the way. It can only be asked from
      `loop()`. Other tasks use `requestAxisMoveLocked()`
- [x] Changes to a move that is running, `CommandSlot::revise()`: another end, speed or pitch, for the steps
      that haven't been granted yet. The step count goes on. If it has to turn around, or can't stop in
      time, it slows down and starts another move
- [x] `axisFollowGears()`: along the spindle both ways from wherever the axis is, between two stops.
      Asked in every loop, as the original does. It isn't in `axis-motion`
- [x] `axisFollowAxis()`, `axisFollowCurve()` and `axisGuide()`, for tapers, curves and paths that the caller works
      out. Asked in every loop. `axis-motion` has the same ones for the old stepping
- [x] `path_motion.h`, for G-code. `loop()` works out where the path is, and `axisGuide()` makes Z and X go along.
      Passed on the bench boards. At a sharp corner they are up to some 0.01 mm off the path
- [x] The Y axis. Each axis needs one of the four pulse counters to count its real steps, and the spindle
      has the fourth, so all handwheels are counted in software

How the axes move is decided in `axis-motion`. This branch only makes the steps for it.

## Then remove

- [ ] `moveAxis()` and `stepTo()`. `stepToFinal()` can stay as the name for a move of a mode
- [ ] `onAsyncTimer()` and its timer
- [ ] `pendingPos` and the rest of `Axis` that only the old stepping used
- [ ] `isAxisOwned()` and the other checks that keep the two apart
- [ ] "All other modes are unchanged" in the README

## Check

- [ ] On two bench boards, before a lathe: follow a spindle that is turned by hand, stops, and turns
      back, slowly and from full speed. No faults, all steps counted, and at rest within a few
      counts of the angle. The model has perfect timing, no late wakes and a clean encoder
- [ ] A new pitch, stop or SLOT feed while the axis moves, many times and quickly. All steps counted, no stop
- [ ] After a sudden stop at speed Z needs its braking distance, and then comes back. The original stops
      dead instead, and can lose steps. Decide if that is right in a deep cut
- [ ] `Step pulses` in the Machine Config on two bench boards: 10 + 4 us at 70000 steps/s, 5 + 5 us at
      100000 and 2.5 + 2.5 us at 200000. No axis stops because a renewal couldn't be proven, and all
      steps are counted. Raise `minPulse` in `worker.h` if the shortest don't pass
- [ ] This finds nothing in `h5.ino`:
      `grep -nE 'moveAxis|stepTo(Continuous|Final)?\(|onAsyncTimer|pendingPos' h5/h5.ino`
- [ ] Stops, emergency stop, off, and zeroing in every mode, on a lathe
- [ ] It compiles alone and fits the default firmware space

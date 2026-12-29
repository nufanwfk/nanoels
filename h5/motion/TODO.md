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
- [ ] X in a tapered THREAD, and CONE: built, **only run in a desktop model**. X follows the steps that
      Z made, with `axisFollowAxis()`
- [ ] CUT, SLOT, GEAR and XGEAR: built, passed on the bench boards.
- [ ] ELLIPSE
- [ ] ASYNC: built, **only run in the model**. It has a ramp now, and ends at the manual speed
- [ ] Y mode, steps from a timer
- [ ] Joystick mode: its feed is built, **only run in the model** and with the directions from a script.
      An axis that changes direction slows down first; the original stops it dead
- [ ] G-code: G0 and G1, and G32
- [ ] Jogging with the arrows, handwheels, and distances typed on the keypad, for Z and X: built, passed on
      the bench boards, also with GEAR on. They end where the original ends. When a button is released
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
- [x] `axisFollowAxis()`, Z and X in proportion, for CONE and tapered threads. It is asked for in every
      loop here. The one in `axis-motion` is asked for once, and nothing uses it
- [ ] `path_motion.h`, for G-code and ELLIPSE. Until then its steps come from `moveAxis()`
- [ ] The Y axis. Only Z and X have an owner in `axisOwnerIndex()`. Each axis also needs one of
      the four pulse counters to count its real steps. The spindle, Z, X and the Z handwheel use
      all four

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

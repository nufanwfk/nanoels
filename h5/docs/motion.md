# How the axes move

Every move of an axis uses four values from the [settings](web-ui.md#settings-tab) of that axis: `Start speed`, `Acceleration`, `Manual speed` and `Backlash`. The right values make the lathe quick without losing steps.

![On the left the speed during one move, on the right how the screw goes through the play when the direction changes](images/motion.png)

On the left, Z moves 40 mm (1.575") with the default settings:

1. **It starts at `Start speed`** right away, 4 mm (0.157") per second.
2. **It speeds up** with `Acceleration`. After 0.28 seconds and 5 mm (0.198") it has its full speed.
3. **It moves at `Manual speed`**, 32 mm (1.260") per second.
4. **It slows down** in time, with the same `Acceleration`.
5. **It stops at once from `Start speed`**, exactly at its goal. It doesn't slow down smoothly to 0.

**The steps up at the start and down at the end are real.** Below `Start speed` there is no ramp. A motor can start and stop at a low speed without losing steps, and `Start speed` is that speed. If the axis jerks or loses steps at the start or the end of a move, lower it.

A short move never gets to the full speed. It speeds up for the first half and slows down for the second.

## Speeds and acceleration

The settings are in steps of the motor. To change them to mm, divide by the steps per mm, which is `Motor steps per rev` ÷ `Lead screw pitch`. By default that is 800 ÷ 4 = 200 steps per mm.

| Setting | Default | In mm |
|---|---|---|
| `Start speed` | 800 steps/s | 4 mm (0.157") per second |
| `Acceleration` | 20000 steps/s² | 100 mm (3.937") per second, every second |
| `Manual speed` | 6400 steps/s | 32 mm (1.260") per second |

`Manual speed` is the highest speed for moves with the controls, for the moves between cuts, for G-code and for ASYNC. A cut that follows the spindle needs its own speed, which is pitch × starts × spindle speed. For example, 2 mm (0.079") at 300 RPM is 10 mm (0.394") per second.

### Find the right values

A stepper motor that is asked for too much loses steps. It hums or stalls, and the controller doesn't notice. **Its position is then wrong**, and so is every stop and every diameter after that.

1. Set a dial indicator to 0 with the tool at some position.
2. Move the axis away and back many times at full speed, with long and with short moves.
3. Check the indicator at the same position on the screen. If it isn't at 0, first correct for [backlash](#backlash), and then lower `Acceleration` or `Manual speed`.
4. When it is always at 0, take about a third off both values. A cut needs some of the force too.

**A higher `Acceleration` helps the most in THREAD and DIAMOND.** Z then needs less room before the thread, see [Lead-in](modes/thread.md#lead-in).

**Check both again after an update from old firmware.** Older versions sped up more slowly than the setting said. Now they do what is set, so a value that worked before can be too high.

## Backlash

There is a little play between a screw and its nut. When an axis changes direction, the screw first turns through this play, and the tool stands still. The right side of the picture shows this.

The controller adds that distance by itself when the direction changes. For example, with a `Backlash` of 0.65 mm (0.026"), the first step of 0.1 mm (0.004") back turns the screw by 0.75 mm (0.030"). The tool moves 0.1 mm, and the screen shows 0.1 mm.

**Measure it** with a dial indicator on the tool:

1. Set `Backlash` to 0, save, and set the step to 0.01 mm or 0.001".
2. Move the axis in one direction until the indicator moves, and set the indicator to 0.
3. Move back step by step, and count until the indicator moves. That distance is the backlash.
4. Repeat it at a few places. A worn screw has more play in the middle, so use the smallest number.
5. Enter it as `Backlash`, save, and check that a move of 1 mm back is now 1 mm on the indicator.

**The setting can't hold the tool in place.** A cut that pulls on the tool can still move it through the play. So make the play as small as you can first, for example by adjusting the nut, and then enter what is left.

## Moves that follow the spindle

In GEAR, TURN, THREAD and the other modes with a pitch, the axis goes where the spindle angle says. If the spindle slows down in the cut, the axis slows down with it, and the pitch stays right.

- **The axis can only follow as fast as `Acceleration` allows.** If the spindle changes its speed more quickly, the axis is behind for a moment and catches up.
- **At a stop** it depends on the mode. THREAD can slow down in time, and other modes stop hard there. A hard stop from a high speed can lose steps, so use a lower spindle speed for a coarse pitch.
- **In a taper**, X follows the steps that Z really made, so the angle stays right.

## Motors at rest

- **`Needs rest`** turns the motor off between moves, which keeps it cooler. Nothing holds the axis in place then, so the tool can be pushed out of position. It is off by default. **Leave it off for X.**
- 🖥️`bX` / ⌨️`C` and 🖥️`bZ` / ⌨️`Q` turn a motor off until you press them again, for example to use the lathe's own handle. The controller doesn't see what you move then, so set 0 again afterwards.

## Step pulses

The controller sends one pulse for each step of a motor. `Step pulses` in the settings has the length of the pulse and the shortest gap after it, by default 10 µs and 4 µs. That suits most drivers, so change it only for a reason:

- **The driver misses steps at any speed:** its manual may ask for longer pulses. Enter those numbers.
- **You need more than 71428 steps per second** on Z or X. That is the limit with the default values, and a higher `Manual speed` is lowered to it. Shorter pulses raise it, for example to 100000 with 5 µs and 5 µs. Don't go below what the manuals of both drivers allow. Pulses shorter than the default, and speeds above 45000 steps per second, haven't been tested on a lathe yet.

## When the controller stops with an error

The controller checks that every step was really sent. If something is wrong, all axes stop, the mode shows `ESTOP`, and it has to be restarted:

| Message | What to do |
|---|---|
| `Lost position, restart and set zero.` and a reason | The number of steps wasn't right. Move the tool out of the work, turn the controller off and on, and set X 0 and Z 0 again. If it comes back, make the [step pulses](#step-pulses) longer again if you changed them |
| `Check speeds and acceleration` | `Start speed` or `Acceleration` can't work with the other settings. Correct them |
| `Motion hardware didn't start` | Turn the controller off and on. If it comes back, install the firmware again |

The other messages with `ESTOP` are in [Controls](controls.md#messages).

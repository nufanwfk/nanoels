# GEAR and XGEAR: electronic gearbox

Couples one axis to the spindle, like the gearbox and lead screw of a manual lathe. In GEAR, Z follows the spindle. In XGEAR, X does. You move the other axis yourself.

Use GEAR to turn with a power feed or to cut a thread by hand, and XGEAR to face or part off with a power feed. For the same work in several automatic passes, see [TURN](turn.md), [FACE](face.md), [CUT](cut.md) and [THREAD](thread.md).

![GEAR on the left: Z follows the spindle along the work. XGEAR on the right: X follows the spindle along the face](../images/gear.png)

The blue bars show the axis that follows the spindle:

- **It moves one pitch for every turn**, as long as the mode is on. If the spindle stops, the axis stops too. If the spindle turns backwards, it goes back.
- **It starts from where the tool is** when you turn the mode on.
- **It stops at a stop**, if one is set, and waits there. Without stops, it goes on until you press Stop.

## Workflow

Pictures such as <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> are touch screen buttons in the default layout. Names after ⌨️, such as ⌨️`Enter`, are the same buttons on the keyboard.

### Set up the machine

1. **Choose the mode.** Press the blue mode button <img src="../images/buttons/mode.png" alt="Mode" title="Mode" height="22" align="top">, which shows the current mode, and choose `GEAR` or `XGEAR`. On the keyboard, GEAR is ⌨️`F1`. XGEAR has no key by default. Use ⌨️`F11` to go through all modes, or assign a key to `Mode X gearbox` in the Web UI.
2. **Set the pitch**, for example `0.1mm` (0.004") to turn, or `2mm` (0.079") for a thread. The sign sets the direction:

   | | Positive pitch | Negative pitch |
   |---|---|---|
   | GEAR | From right to left | From left to right |
   | XGEAR | Towards the center | Away from the center |

3. **Set a stop where the cut should end.** It is optional. See [Stops](#stops).
4. **Move the tool to the start of the cut** with the NanoELS controls (<img src="../images/buttons/up.png" alt="Up" title="Up" height="22" align="top"> <img src="../images/buttons/down.png" alt="Down" title="Down" height="22" align="top"> / ⌨️`Up`/`Down` for X, <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` for Z, the joystick or the electronic handwheels).

There are no setup steps on the screen.

### Cut

Press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter`. **The axis starts to follow the spindle right away.**

- **To change the feed**, press <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-`. Don't do this [in a thread](#what-keeps-the-tool-in-the-thread).
- **To reverse the direction**, press the pitch on the screen / ⌨️`R`.
- **To set the depth**, move the other axis with the NanoELS controls. This works at any time.
- **To stop**, press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`. The axis stops at once, with the tool still in the work.

Stop works at any time while the axis follows the spindle. **The one exception is while you are moving an axis yourself**, for example with an arrow button held down. Let go of the control first, and then press Stop. Otherwise the controller shows `Off during manual move` and has to be restarted.

### Cut a thread by hand

[THREAD](thread.md) does this automatically. If you have a joystick, [JOY](joy.md#cut-a-thread) is easier by hand than GEAR. By hand in GEAR, you move X in and out yourself:

![Cutting a thread in several passes, with X moved in and out and Z moved back in whole turns](../images/gear-thread.png)

Set the pitch and a Z stop at the end of the thread, press Go, and leave GEAR on until the thread is finished:

1. **Cut.** Z follows the spindle up to the Z stop.
2. **Move X out** of the work with the NanoELS controls.
3. **Move Z back** with the NanoELS controls. **Hold the arrow button** until the tool is well before the start of the thread. Z moves in whole turns, so the tool stays in the thread. [Typing a distance](#typed-distances) doesn't work here.
4. **Move X in** to the next depth. **Z follows the spindle again as soon as you let go of its button**, so X has to be in before the tool reaches the work. Go back further if you need more time.
5. **Cut again.**

**At the Z stop, X doesn't back out by itself.** The tool cuts a ring there, so make a gutter first.

## Details

### What keeps the tool in the thread

The controller remembers which spindle angle belongs to which place of the axis, for as long as the mode is on.

| This keeps the thread | This loses it |
|---|---|
| Moving the axis with the NanoELS controls | Pressing Stop and Go |
| Moving the other axis | Changing the pitch or the number of starts |
| Stopping the spindle, or turning it backwards | Reversing the pitch |
| Waiting at a stop | Changing the mode |
| Removing or moving the stop where the axis waits | Moving the axis with the lathe's own handles |

**Don't reverse the pitch to go back in a thread.** With the spindle still turning forward, the tool goes back along the other hand, and usually doesn't find the groove again when you reverse a second time. Use the NanoELS controls, or run the spindle backwards.

### Moving the axis that follows the spindle

While the mode is on, the NanoELS controls move this axis in whole turns of the spindle: at least the step that is set, rounded up to a multiple of pitch × starts. For example, with a step of 1 mm (0.039") and a pitch of 0.75 mm (0.030"), each step is 1.5 mm (0.059"). With a pitch of 6 mm (0.236"), it is 6 mm. The joystick and the electronic handwheel also move it at least one whole turn at a time.

Other moves are not rounded: those of the other axis, and all moves while the mode is off.

### Typed distances

**A typed distance is ignored while the mode is on.** If you type `60000` for 60 mm and press an arrow button, that only makes one normal step, and the axis goes on following the spindle. This is the same for X and Z.

- **For a long way back**, hold the arrow button.
- **For an exact depth**, set the step first, for example to 0.1 mm (0.004"), and press the arrow button as often as you need. The step is used for both axes.

### Stops

- **The axis stops hard at a stop**, exactly there, and waits. The spindle goes on turning.
- **To go on**, reverse the pitch, move the axis away, or remove the stop. If you remove or move the stop, the axis waits for the right spindle angle first, up to one turn. The screen shows `SYN` instead of `ON` until then.
- **The controls don't move past a stop** either.

### Speed

**The controller doesn't check whether the axis can keep up.** The speed of the axis is pitch × starts × spindle speed, and it has to stay below its `Manual speed`. For a thread, leave room before the work, because the axis needs time to get up to speed. THREAD checks all this, and shows the highest spindle speed.

### Starts

The pitch is multiplied by the number of starts. The screen shows it after the pitch, such as `x2`. Leave it at 1 here: GEAR has no way to cut the other starts of a thread. Use [THREAD](thread.md) for that.

### Moving the other axis with the lathe's own handle

You can switch the motor of the other axis off and use the handle of the lathe instead: X with ⌨️`C` in GEAR, Z with ⌨️`Q` in XGEAR. The controller doesn't see those moves, so its position on the screen is wrong afterwards.

Don't switch off the axis that follows the spindle while the mode is on.

### Stopping

Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc` stops the axis at once, and the tool stays where it is. Changing the mode stops it too. Then move the tool out of the work with the NanoELS controls.

Don't rely on this in an emergency. Keep a physical switch within reach that cuts the power to the motors.

### Messages

| Message | Meaning |
|---|---|
| `ON` | The axis follows the spindle |
| `OFF` | It doesn't |
| `SYN` | The axis waits for the right spindle angle |
| `Off during manual move` | Stop was pressed while you were moving an axis with the NanoELS controls. Restart the controller |

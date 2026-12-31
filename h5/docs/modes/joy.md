# JOY: feeding with a joystick

Feeds Z and X with an optional joystick, like the feed levers of a manual lathe. While you push the joystick, the axis feeds with the spindle. When you let go, it stops.

**JOY keeps the tool in a thread between passes.** Each new cut waits for the right spindle angle, so you can cut a thread by hand without a half-nut or a thread dial.

**The joystick also works in the other modes**, where it moves the axes like the arrow buttons. Only in JOY does it feed with the spindle. See [The joystick in other modes](#the-joystick-in-other-modes).

JOY needs a [joystick](../../README.md#optional-joystick) that is wired and enabled in the [Web UI](../web-ui.md#settings-tab)'s `Settings`.

![The directions of the joystick on the left, and what the tool does on the right](../images/joy.png)

| | Push the joystick | Push it with the button held |
|---|---|---|
| JOY is on | Z or X **feeds** with the spindle, one pitch for every turn. How far you push doesn't matter | Rapid |
| JOY is off | Z or X **jogs**, faster the further you push | Rapid |

## Workflow

Pictures such as <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> are touch screen buttons in the default layout. Names after ⌨️, such as ⌨️`Enter`, are the same buttons on the keyboard.

### Set up the machine

1. **Choose the mode.** Press the blue mode button <img src="../images/buttons/mode.png" alt="Mode" title="Mode" height="22" align="top">, which shows the current mode, and choose `JOY`. On the keyboard that is ⌨️`F12`.
2. **Set the pitch**, which is the feed for each turn of the spindle, for example `0.1mm` (0.004") to turn, or `2mm` (0.079") for a thread. The sign doesn't matter, because the joystick sets the direction.
3. **Set a stop where the cut should end.** It is optional. See [Stops](#stops).
4. **Move the tool to the start of the cut** with the NanoELS controls (<img src="../images/buttons/up.png" alt="Up" title="Up" height="22" align="top"> <img src="../images/buttons/down.png" alt="Down" title="Down" height="22" align="top"> / ⌨️`Up`/`Down` for X, <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` for Z, the joystick or the electronic handwheels).

There are no setup steps on the screen.

### Cut

Press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter`. Nothing moves until you push the joystick.

- **To feed**, push the joystick and hold it. Let go to stop.
- **To end a cut in the work**, push X out as well while Z still feeds. [If you only let go](#ending-a-cut), the tool cuts a ring where it stops.
- **To feed Z and X together**, push it diagonally. Both use the same pitch, so the tool goes at 45 degrees.
- **To go back quickly**, hold the button and push.
- **To change the feed**, press <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-`, or use the Y axis of the joystick. Don't do this [in a thread](#what-keeps-the-tool-in-the-thread).
- **To turn JOY off**, let go of the joystick and press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`. The joystick then jogs.

**Let go of the joystick and the other controls before you press Stop.** If an axis is moving rapidly or by the buttons at that moment, the controller shows `Off during manual move` and has to be restarted.

### Cut a thread

![Cutting a thread in several passes with the joystick](../images/joy-thread.png)

Set the pitch and a Z stop at the end of the thread, and press Go:

1. **Push Z to cut**, and keep pushing.
2. **At the end of the thread, push X out as well**, so that the joystick is diagonal. The tool leaves the work at an angle while Z still follows the thread. Let go when it is clear.
3. **Hold the button and push Z back**, until the tool is before the start of the thread. Any distance will do.
4. **Move X in** to the next depth. There is no hurry: Z only moves when you push it.
5. **Push Z to cut again.** The screen shows `Sync` until the spindle reaches the right angle, which takes less than one turn. Then Z feeds in the same groove.

The Z stop is there in case you push too long. To cut threads automatically, see [THREAD](thread.md).

## Details

### What keeps the tool in the thread

The first feed after you choose JOY or change the pitch starts a new thread. After that, the controller remembers which spindle angle belongs to which place of Z.

| This keeps the thread | This loses it |
|---|---|
| Letting go of the joystick and pushing again | Changing the pitch, also with the Y axis of the joystick, or the number of starts |
| Rapid moves and the other NanoELS controls | Changing the mode |
| Feeding Z the other way | Pushing X first and adding Z while X feeds |
| Turning JOY off and on | Moving Z with the lathe's own handle |
| Feeding X while Z is already feeding | |

### Ending a cut

**Wherever Z stops with the tool in the work, the tool cuts a ring**, because the spindle goes on turning. That happens when you let go of the joystick, and also at a Z stop. X doesn't back out by itself.

- **Push X out while Z still feeds**, as in the diagram. X moves out by one pitch for every turn, so the tool leaves at 45 degrees. A thread that is 1.2 mm (0.047") deep with a pitch of 2 mm (0.079") needs 1.2 mm along Z, or 0.6 turns.
- **Don't use the arrow buttons or the electronic handwheel for this.** Z stops feeding while you move an axis with them.
- **Or make a gutter** where the thread ends, as deep as the thread. Then you can let go or run into the stop there.
- **If you let go in the middle of a thread**, move X out right away. The thread itself isn't lost: the next cut goes into the same groove.

### Stops

- **An axis stops hard at a stop**, exactly there, while you still push. It doesn't go on until you push the other way.
- **Rapid moves and jogs** don't go past a stop either.

### Speeds

- **Feed:** pitch × spindle speed. The controller doesn't check whether the axis can keep up. It has to stay below the `Manual speed` of the axis. For a thread, leave room before the work, because Z needs time to get up to speed.
- **Jog and rapid:** `Normal speed` and `Rapid speed` under `Joystick` in the [Web UI](../web-ui.md#settings-tab)'s `Settings`, for the joystick pushed all the way. They are turns of the lead screw per second, `1` and `8` unless changed, but never more than the `Manual speed`.

The feed is also multiplied by the number of starts, which should be 1. The screen shows more than one after the pitch, such as `x2`. To cut a thread with several starts, use [THREAD](thread.md).

### The joystick button

With `Button toggles ON/OFF` in the [Web UI](../web-ui.md#settings-tab)'s `Settings`, a short click also turns JOY on and off, if the joystick is in the middle. It is off unless changed.

### The other controls

The arrow buttons and the electronic handwheels also work while JOY is on, without the spindle. A typed distance is ignored while it is on.

### The joystick in other modes

| Mode | Z and X on the joystick | Y axis of the joystick |
|---|---|---|
| Any mode, while it is off | Jog, faster the further you push | Changes the pitch, except in GCODE |
| GEAR, on | X jogs. Z moves in whole turns of the spindle, so it stays in the thread | Changes the pitch, which loses the thread |
| XGEAR, on | Z jogs. X moves in whole turns of the spindle | Changes the pitch |
| CONE, ASYNC and Y, on | Jog | Changes the pitch |
| TURN, FACE, CUT and SLOT, on | Nothing | Changes the pitch, which is the feed |
| THREAD, DIAMOND, ELLIPSE and GCODE, on | Nothing | Nothing |

- **To change the pitch** with the Y axis is the same as with <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-`.
- **With the button held**, jogs are rapid.
- **In GEAR, even a short push moves Z by at least one whole turn**, at its `Manual speed`. With a large pitch that is a big jump. The same goes for X in XGEAR.

### If the joystick doesn't respond

The controller learns the middle position when it starts. **Leave the joystick alone while you switch the controller on.** If an axis isn't centered then, the joystick is ignored until the next restart, and the screen shows a message such as `Joy Z +120 past deadband`. If an axis creeps when you let go, raise `Deadband` in the [Web UI](../web-ui.md#settings-tab)'s `Settings`.

**Never unplug the joystick while the controller is on.** The axes can start to move.

### Stopping

Letting go of the joystick stops the axis. Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc` ends the feed as well, but if you still push the joystick, the axis then jogs. **So let go first.**

Don't rely on this in an emergency. Keep a physical switch within reach that cuts the power to the motors.

### Messages

| Message | Meaning |
|---|---|
| `Joystick disabled` | Enable it in the [Web UI](../web-ui.md#settings-tab)'s `Settings` |
| `Joystick not connected` | The controller didn't find a joystick when it started |
| `Joy Z +120 past deadband` | The joystick wasn't centered when the controller started. Restart it |
| `Set pitch` | The pitch is 0, so nothing feeds |
| `Feed off` | JOY is off. The joystick jogs |
| `Feed neutral` | JOY is on, and the joystick is in the middle |
| `Feed Carriage left` | Z feeds to the left. `Cross in` and `Cross out` are X |
| `Sync Carriage left` | Z waits for the right spindle angle |
| `Rapid Carriage left` | Rapid, with the button held |
| `Jog Carriage left` | JOY is off, and Z jogs |
| `Pitch +` or `Pitch -` | The Y axis of the joystick is changing the pitch |
| `Off during manual move` | Stop was pressed while an axis was moving by the controls. Restart the controller |

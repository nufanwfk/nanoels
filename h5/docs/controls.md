# Controls

The controller works with its touch screen, a PS/2 keyboard, or both. Moves can also be made with a [joystick](modes/joy.md) or with electronic handwheels, and from the [Web UI](web-ui.md#control-tab).

A keyboard is optional, but its keys can be felt without looking. That makes it easier to move the tool while you watch the work.

![The touch screen with numbers from 1 to 19](images/controls.png)

This is the default layout. Other [layouts for the screen](../openhasp/README.md) have the same buttons in other places. The numbers are the same as in the first column of the table:

| | Touch screen | Keyboard | What it does |
|---|---|---|---|
| 1 | 🖥️`bStatus` | | Shows `ON`, `OFF` or `SYN`, which waits for the right angle of the spindle. A press stops, the same as 16 |
| 2 | 🖥️`bMode` | ⌨️`F11` | Shows the [mode](#choose-a-mode). A press opens the menu with all modes. ⌨️`F11` goes to the next mode |
| 3 | 🖥️`mMultistart` | ⌨️`T` | [Number of starts](#starts) |
| 4 | 🖥️`tPitch` | ⌨️`R` | Shows the [pitch](#set-the-pitch). A press changes its sign |
| 5 | 🖥️`bMeasure` | ⌨️`M` | [Units](#units): `MM`, `IN` or `TPI` |
| 6 | 🖥️`mPlus` `mMinus` | ⌨️`+` `-` | Pitch, or the number of passes when the screen asks for it |
| 7 | 🖥️`tStepVal` | ⌨️`` ` `` (under ⌨️`Esc`) | [Step](#steps) of the arrow buttons |
| 8 | 🖥️`tRPMVal` | | Speed of the spindle in turns per minute |
| 9 | 🖥️`tTurnsVal` | | Turns of the spindle since the last start or stop. A press stops |
| 10 | 🖥️`tAngleVal` | | Angle of the spindle since the last start or stop. A press stops |
| 11 | 🖥️`bX` `bY` `bZ` | ⌨️`C` `Y` `Q` | Turns the motor of the axis off or on |
| 12 | 🖥️`tXUp` `tXDown` | ⌨️`W` `S` | [Stops](#stops) of X. The number is the distance from here to the stop |
| | 🖥️`tZLeft` `tZRight` | ⌨️`A` `D` | Stops of Z |
| | 🖥️`tYUp` `tYDown` | ⌨️`I` `K` | Stops of Y |
| 13 | 🖥️`tX` `tY` `tZ` | ⌨️`X` `H` `Z` | Shows the position. A press sets it [to 0](#set-x-0-and-z-0) |
| 14 | <img src="images/buttons/up.png" alt="Up" title="Up" height="22" align="top"> <img src="images/buttons/down.png" alt="Down" title="Down" height="22" align="top"> | ⌨️`Up` `Down` | [Moves](#move-an-axis) X in and out |
| | 🖥️`m2` `m5` | ⌨️`U` `J` | Moves Y |
| | <img src="images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> | ⌨️`Left` `Right` | Moves Z |
| 15 | 🖥️`t3` | | Questions and [messages](#messages), otherwise the diameter at the tool |
| 16 | <img src="images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> | ⌨️`Esc` | [Stop](#stop) |
| 17 | 🖥️`bD0` to `bD9` | ⌨️`0` to `9`, top row | [Types a number](#type-a-number) |
| 18 | 🖥️`mBack` | ⌨️`Backspace` | Removes the last digit |
| 19 | <img src="images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> | ⌨️`Enter` | Go: accepts a number, answers a question or starts |

The names after 🖥️ are the names in the screen files. The keys can be [changed](web-ui.md#keyboard-tab).

## Choose a mode

| Mode | Key | |
|---|---|---|
| [GEAR](modes/gear.md) | ⌨️`F1` | Z follows the spindle |
| [XGEAR](modes/gear.md) | none | X follows the spindle |
| [JOY](modes/joy.md) | ⌨️`F12` | Feed Z and X with a joystick |
| [TURN](modes/turn.md) | ⌨️`F2` | Turn in passes |
| [FACE](modes/face.md) | ⌨️`F3` | Face in passes |
| [CONE](modes/cone.md) | ⌨️`F4` | Turn a taper |
| [CUT](modes/cut.md) | ⌨️`F5` | Part off or cut a groove |
| [SLOT](modes/slot.md) | none | Cut a slot or keyway |
| [THREAD](modes/thread.md) | ⌨️`F6` | Cut a thread in passes |
| [DIAMOND](modes/diamond.md) | none | Two crossing threads |
| [ELLIPSE](modes/ellipse.md) | ⌨️`F8` | Spheres and rounded corners |
| [GCODE](modes/gcode.md) | ⌨️`F9` | Run a program |
| [ASYNC](modes/async.md) | ⌨️`F7` | Move Z without the spindle |
| [Y](modes/async.md#y-axis) | ⌨️`F10` | Move Y without the spindle, if there is a Y axis |

The modes without a key are in the menu on the screen, or ⌨️`F11` goes through all of them in this order. They can also be given a key.

Another mode stops the operation that is running. **The pitch and the stops stay as they are**, so check both.

## Type a number

Type the digits, and then press what the number is for. **There is no decimal point: the last three digits are thousandths.** The bottom line shows what you typed, for example `Use 1.25?`.

| Type `1250`, then press | In `MM` |
|---|---|
| Go <img src="images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` | Sets the pitch to 1.25 mm (0.049") |
| An arrow button | Moves 1.25 mm in that direction |
| A stop button | Sets that stop 1.25 mm away from here |
| The position of an axis, such as ⌨️`Z` | Sets 0 that far ahead of the tool |
| The step | Sets the step to 1.25 mm |
| 🖥️`bX` / ⌨️`O` | Sets X 0 at the center of work with a diameter of 1.25 mm |

- **In `IN`**, the digits are thousandths of an inch: `50` is 0.050".
- **In `TPI`**, the number is threads per inch, **also for distances**. `20` and an arrow button move 1/20", which is 1.27 mm (0.050"). Change to `MM` or `IN` before you type a distance.
- **When the screen asks something**, Go answers that question with the number, for example the number of passes.
- To correct a number, use Backspace. With another button, such as the units, the number is dropped.

## Set the pitch

The pitch is the distance that the tool moves for one turn of the spindle. Every mode except GCODE uses the same pitch, as the pitch of a thread or as the feed. In ASYNC it is the distance per second, and [Y](modes/async.md#y-axis) has its own rule.

- Type it and press Go, or change it with <img src="images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> by 0.01 mm or 0.001".
- **The sign is the direction.** Positive moves Z to the left, towards the spindle. Press the pitch on the screen / ⌨️`R` to change the sign.
- The largest pitch is 25.4 mm (1").

**Don't change the pitch or its sign in GEAR in the middle of a thread.** The tool then no longer meets the same groove.

### Units

⌨️`M` goes from `MM` to `IN` to `TPI` and back to `MM`. It changes how numbers are shown and typed, and sets the step to its largest value. The pitch, the stops and the positions stay the same.

### Starts

The number of starts is for threads with more than one groove, and shows as `x2` next to the pitch. Every press of 🖥️`mMultistart` / ⌨️`T` adds one. A press after a pause of more than 3 seconds sets it back to 1.

**It also multiplies the feed in most other modes**, so keep it at 1 unless you cut a thread with several starts. It goes back to 1 when you leave THREAD or DIAMOND.

## Move an axis

Three controls move an axis:

- **The arrow buttons**, by one step or by a [typed](#type-a-number) distance.
- **The joystick**, faster the further you push it. See [JOY](modes/joy.md).
- **Electronic handwheels.** One turn moves the axis as far as one turn of its screw, by default 4 mm (0.157"). The step doesn't matter.

An axis doesn't move past its [stops](#stops). A typed distance that is too long ends at the stop, with a beep. One that is longer than `Max travel` in the settings only beeps.

**Don't use the lathe's own handles or the compound while you work with positions.** The controller doesn't see those moves, and its positions are then wrong.

### Steps

🖥️`tStepVal` / ⌨️`` ` `` goes through three steps:

| | Large | Medium | Small |
|---|---|---|---|
| `MM` | 1 mm | 0.1 mm | 0.01 mm |
| `IN`, `TPI` | 0.1" | 0.01" | 0.001" |

- **With the large step**, an arrow button that is held down moves the axis at its `Manual speed`, without pauses. `Enable continuous moves` in the [settings](web-ui.md#settings-tab) turns this off.
- **With a smaller step**, it moves step by step with a short pause after each, so that you can stop at the right one.

You can also type any other step.

### While a mode is on

| Mode | What the arrow buttons do |
|---|---|
| GEAR, XGEAR | The axis that follows the spindle moves in whole turns, so it stays in the thread. The other axis moves as usual |
| CONE, ASYNC, Y, JOY | They move the axis as usual. When you let go, the mode goes on |
| GCODE | Nothing |
| All others | **They stop the operation** |

A typed distance is ignored while a mode is on. The joystick is different in some modes, see [the joystick in other modes](modes/joy.md#the-joystick-in-other-modes).

## Set X 0 and Z 0

The positions count from any place that you choose:

- **Here:** press the position of the axis / ⌨️`X` or ⌨️`Z`.
- **A distance ahead:** type the distance first. Ahead is to the left for Z, and towards the center for X.
- **X 0 at the center of the work:** make a light cut, leave X where it is and measure the diameter. Type it and press 🖥️`bX` / ⌨️`O`. The bottom line then shows the diameter at the tool.

Setting 0 doesn't move anything, and the stops stay in the same place. The controller keeps the positions, the stops and the pitch when the power is off. They are only right if nothing was moved in the meantime.

## Stops

A stop is a place that an axis doesn't move past. Most modes use the stops as the ends of the cut, and they also protect the chuck and the tailstock during manual moves.

- **Here:** move to the place and press the stop button.
- **At a distance:** type the distance from here first.
- **Remove a stop:** press its button again, wherever the tool is.

**A stop only limits moves of the controller.** It can't stop you from turning a handle of the lathe. While a G-code program runs, the stops don't act either, see [the check before the start](modes/gcode.md#check-before-the-start).

## Stop

<img src="images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc` stops the operation. In most modes the axes stop at once, with the tool still in the work. THREAD and DIAMOND move X out first.

- **Don't press Stop while you hold an arrow button.** The controller then shows `Off during manual move` and has to be restarted.
- **Don't hold Stop for more than 3 seconds.** That resets the controller when you let go: the pitch, the stops, X 0, Z 0, the starts and the `Thread offset` are gone, and the mode is GEAR.
- **Don't rely on it in an emergency.** Keep a physical switch within reach that cuts the power to the motors.

## Messages

Each mode has its own messages, which are on its page. These can come in any mode:

| Message | Meaning |
|---|---|
| `Use 1.25?` | You typed a number. Press what it is for |
| `Pitch +`, `Pitch -` | The joystick changes the pitch |
| `Diameter 19.5` | Diameter at the tool, twice the distance from X 0 |

When the mode shows `ESTOP`, the controller has stopped for good. Turn it off and on again, and check the positions before you go on:

| Message | Meaning |
|---|---|
| `Off during manual move` | Stop was pressed while an axis was being moved with the NanoELS controls |
| `Requested position outside machine` | A move was longer than `Max travel` in the settings |
| `Unable to mark origin`, `Unable to turn on/off` | The controller was too busy to start or stop safely |
| `Lost position, restart and set zero.` and others about motion | See [how the axes move](motion.md#when-the-controller-stops-with-an-error) |

# CONE: turning a taper

Feeds Z with the spindle, and moves X along with it at a fixed ratio, so that the tool cuts a cone. It works on the outside of the work or in a bore, and for either slope.

**CONE makes one cut at a time.** You move X deeper yourself between the cuts, and it doesn't stop by itself unless you set a stop.

![An external cone with its two diameters and its length, and the path of the tool below it](../images/cone.png)

The diagram shows an external cone that gets thicker towards the spindle, with a positive pitch. The bar at the top shows the behavior of Z. The line at the bottom shows the path of the tool, where up is into the work. Read it from right to left:

1. **Set off.** The cone starts where the tool is when you turn CONE on.
2. **Cut.** Z follows the spindle, one pitch for every turn. X follows Z.
3. **Stop.** Both axes stop at the first Z or X stop, or when you press Stop.

## Workflow

Pictures such as <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> are touch screen buttons in the default layout. Names after ⌨️, such as ⌨️`Enter`, are the same buttons on the keyboard.

### Set up the machine

1. **Work out the [cone ratio](#cone-ratio):** the difference of the two diameters ÷ the length.
2. **Set the pitch**, which is the feed of Z for each turn of the spindle, for example `0.1mm` (0.004"). Positive cuts from right to left. Negative cuts from left to right.
3. **Set the Z stops**, one at each end of the cut. They are optional, but without them the tool keeps going until you press Stop. See [Stops](#stops).
4. **Move the tool to the start of the first cut**, off the end of the work, with the NanoELS controls (<img src="../images/buttons/up.png" alt="Up" title="Up" height="22" align="top"> <img src="../images/buttons/down.png" alt="Down" title="Down" height="22" align="top"> / ⌨️`Up`/`Down` for X, <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` for Z, the joystick or the electronic handwheels). X should be at the right depth for that place.

Z 0 and X 0 aren't used.

### Set workflow parameters

Press the blue mode button <img src="../images/buttons/mode.png" alt="Mode" title="Mode" height="22" align="top">, which shows the current mode, and choose `CONE`. On the keyboard that is ⌨️`F4`. Then press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` to start, and again to confirm each step:

| Step | What to enter | Details |
|---|---|---|
| Cone ratio | Type it with 5 decimals: `10000` is 0.10000. For the opposite slope, press <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` after typing it, which makes it negative. To use the last ratio again, confirm without typing | [Cone ratio](#cone-ratio) |
| External or internal | <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` changes between them. **When you confirm this step, the axes start to move with the spindle.** There is no `Go?` step | [Direction of the slope](#direction-of-the-slope) |

### Cut

![Cutting a cone in several passes, with X moved with the buttons at both ends](../images/cone-passes.png)

Leave CONE on for all cuts. With both Z stops set:

1. **Cut** up to the Z stop.
2. **Move X out** of the work with the NanoELS controls. For an external cone, out is <img src="../images/buttons/down.png" alt="Down" title="Down" height="22" align="top"> / ⌨️`Down`. For an internal one, it is <img src="../images/buttons/up.png" alt="Up" title="Up" height="22" align="top"> / ⌨️`Up`.
3. **Reverse the pitch** to go back: press the pitch on the screen / ⌨️`R`. The tool goes back along the same slope.
4. **Move X in** to the next depth the same way, a little further than you moved it out.
5. **Reverse the pitch again** to cut.

Move X first, and reverse the pitch afterwards. The tool sets off as soon as the pitch is reversed.

- **To change the feed**, press <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-`. See [Changing the feed](#changing-the-feed).
- **To stop**, press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`. Both axes stop at once, with the tool still in the work.

Stop works at any time while the tool cuts. **The one exception is while you are moving an axis yourself**, for example with an arrow button held down. Let go of the control first, and then press Stop. Otherwise the controller shows `Off during manual move` and has to be restarted.

## Details

### Cone ratio

**Cone ratio = (large diameter − small diameter) ÷ length.** For example, a cone that goes from 30 mm (1.181") to 20 mm (0.787") over 100 mm (3.937") has a ratio of 0.1. Type `10000`.

If you know the angle instead, the ratio is 2 × tan(angle to the center line). For a cone with an included angle of 60 degrees, that is 2 × tan(30°) = 1.1547.

| Taper | Ratio | Type |
|---|---|---|
| Morse 0 | 0.05205 | `5205` |
| Morse 1 | 0.04988 | `4988` |
| Morse 2 | 0.04995 | `4995` |
| Morse 3 | 0.05020 | `5020` |
| Morse 4 | 0.05194 | `5194` |
| Morse 5 | 0.05263 | `5263` |
| Morse 6 | 0.05214 | `5214` |
| 7/24, such as ISO 30 or BT 30 | 0.29167 | `29167` |
| ER collet, 8 degrees per side | 0.28108 | `28108` |
| NPT pipe thread | 0.06250 | `6250` |
| Center point, 60 degrees included | 1.15470 | `115470` |
| 45 degree chamfer | 2.00000 | `200000` |

There are more values in [this spreadsheet](https://docs.google.com/spreadsheets/d/1l0FUMtlWUjPywN9j94DOL84lB8dFrvdRWZIffT2NoHA/edit?usp=sharing).

Tapered threads in [THREAD](thread.md#tapered-threads) use the same ratio.

### Direction of the slope

![The four kinds of cone: external and internal, with a positive and a negative ratio](../images/cone-signs.png)

The sign of the ratio decides which way the cone goes, and the sign of the pitch only decides which way the tool moves along it.

### Moving the axes while CONE is on

You can move X and Z with the NanoELS controls while CONE is on. The feed waits until you are done. The cone then goes on from the new position, with the same slope.

- **Moving X** changes the depth of the whole cone. This is how you set the depth of the next cut.
- **Moving Z changes the depth as well**, because X doesn't follow when you move Z this way. For example, with a ratio of 0.1, moving Z by 10 mm (0.394") changes the depth by 0.5 mm (0.020"). To go back to the start, reverse the pitch instead.

**A typed distance is ignored while CONE is on.** An arrow button then only makes one normal step. For an exact depth, set the step first, for example to 0.1 mm (0.004"), and press the arrow button as often as you need.

**Don't use the lathe's own handles.** The controller doesn't see those moves, and its position is then wrong. The same goes for the compound: it moves the tool, but the X and Z positions on the screen don't change.

To know how deep you are, use the X position on the screen. It is only comparable at the same Z, such as at the same Z stop.

### Stops

- **Z and X stop together** at the first stop that either of them reaches, so the tool stays on the cone.
- **At a stop** the axes wait. Reverse the pitch to go back.
- **If you remove or move a stop** while the tool waits there, the cone goes on from there with the same slope.
- **An X stop can mark the final depth** if the tool starts at its deepest place and moves away from the stop, as in the first diagram. If the tool gets deeper along the cut, the X stop ends the cut early.

### Changing the feed

<img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` changes the pitch in small steps. If the joystick is enabled, moving it along Y does the same. The tool stays on the same cone. A pitch of 0 pauses the feed.

**For a steep cone, use a smaller pitch.** The pitch is the feed along Z. X moves pitch × ratio ÷ 2 for every turn, so with a ratio of 2 it moves as fast as Z, and with a higher one it moves faster.

The feed is also multiplied by the number of starts, which should be 1. The number goes back to 1 when you leave THREAD or DIAMOND, but not when you set it in another mode.

### Stopping

Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc` stops both axes at once, and the tool stays where it is. Changing the mode stops it too. Move X out of the work with the NanoELS controls.

When you turn CONE on again, the new cone starts from where the tool is then. To continue the same cone, bring the tool back to a place on it first.

Don't rely on this in an emergency. Keep a physical switch within reach that cuts the power to the motors.

### Messages

| Message | Meaning |
|---|---|
| `Use ratio 0.1?` | The cone ratio that is used if you confirm |
| `External?` or `Internal?` | The side that is cut. Confirming it starts the feed |
| `Cone ratio 0.1` | CONE is on, with this ratio |
| `Off during manual move` | Stop was pressed while you were moving an axis with the NanoELS controls. Restart the controller |

# ELLIPSE: spheres, rounded corners and hollows

Cuts a quarter of a circle or an ellipse between the Z and X stops, in several passes. Turned around the center, that makes a half sphere, a rounded corner or a hollow. The screen shows the mode as `ELLIP`.

![Rounding the end of a bar in 4 passes, with the corner enlarged and the path of the tool](../images/ellipse.png)

The diagram shows a half sphere at the free end of a bar. On the right, the corner is enlarged, and up is into the work. The pitch is negative here, so the tool cuts from left to right. With a positive pitch it cuts from right to left.

**Every pass is a smaller copy of the final curve, in the same corner between the stops.** With 4 passes, the first one has 1/4 of the final size, then 1/2, 3/4 and the full size. So each pass starts further from the Z end stop and goes deeper than the one before. The black line is pass 3.

Every pass has the same four steps:

1. **Go to the start of the pass.** X is at its start stop. Z goes to where this curve begins.
2. **Cut.** Z and X follow the spindle together along the curve, up to the Z end stop.
3. **Back out.** X goes back to its start stop at its `Manual speed`. Z stays where it is.
4. **Go back.** Z goes to the start of the next pass at its `Manual speed`, further from the end stop than the last time.

## Workflow

Pictures such as <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> are touch screen buttons in the default layout. Names after ⌨️, such as ⌨️`Enter`, are the same buttons on the keyboard.

### Set up the machine

1. **Choose the [shape](#shapes):** round or hollow, and which way it faces.
2. **Set the pitch**, for example `0.05mm` (0.002"). Its size is the [feed](#feed), and its sign sets the way the shape faces. Negative faces away from the spindle, positive faces the spindle.
3. **Set the Z stops** at the two ends of the curve.
4. **Set the X stops**, one at the surface of the work and the other at the deepest point of the curve, for example at the center. See [Size](#size).

Z 0 and X 0 aren't used.

### Set workflow parameters

Press the blue mode button <img src="../images/buttons/mode.png" alt="Mode" title="Mode" height="22" align="top">, which shows the current mode, and choose `ELLIP`. On the keyboard that is ⌨️`F8`. Then press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` to start, and again to confirm each step:

| Step | What to enter | Details |
|---|---|---|
| Passes | The number of passes to reach the full size. Type a number or use <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` | [Passes](#passes) |
| External or internal | External is round, internal is hollow. **Both are cut from the outside**, not in a bore. <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` changes between them | [Shapes](#shapes) |
| `Go?` | The screen shows how far the tool is from the Z stop where the curves end and from the X start stop, such as `Go Z1.50 X2.00?`. X moves to its start stop first, and then Z to the start of the first pass. Make sure that nothing is in the way. Turn on the spindle, if it is not already running, and confirm to start the operation | |

### Cut

The spindle should already be running before you confirm `Go?`. The operation is automatic, and the screen shows the progress, such as `Pass 2 of 10`. When it is done, X is back at its start stop, and Z is at the stop where the curves end.

- **Don't change the pitch while it runs.** <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` stops the operation, with the tool still in the work.
- **To stop**, press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`. **Both axes stop at once, with the tool still in the work.** See [Stopping](#stopping).

Passes can't be skipped. The electronic handwheels and the joystick do nothing while it runs.

## Details

### Shapes

![The four shapes: external and internal, with a negative and a positive pitch](../images/ellipse-shapes.png)

| | Negative pitch: from left to right | Positive pitch: from right to left |
|---|---|---|
| External | Round, facing away from the spindle. For the free end of a bar | Round, facing the spindle |
| Internal | Hollow, deepest at the right Z stop | Hollow, deepest at the left Z stop |

- **For a whole ball**, cut the side that faces away and then the side that faces the spindle, with a set of stops for each. The second one needs a narrow tool that reaches in from the outside.
- **X only moves towards the center during a cut**, in all four shapes. So the backlash of X doesn't affect the curve.

### Size

- **For a part of a circle**, both pairs of stops have to be the same distance apart: the radius. X is measured on the radius, not on the diameter. For a sphere with a diameter of 20 mm (0.787"), that is 10 mm (0.394") for Z and for X.
- **With different distances**, you get a part of an ellipse.
- **For a half sphere**, the X stop has to be exactly at the center, and the surface of the work one radius away from it.
- **For a rounded corner**, use the same distances without going to the center. For example, 2 mm (0.079") for both makes a corner with a radius of 2 mm.

**The curve is that of a single point.** A tool with a round or flat tip cuts a slightly different shape, because another part of its tip touches the work along the way. Use a small tip, and measure the first part.

### Passes

The first pass is a small curve in the corner. Each pass grows by the same amount, up to the full size. The passes aren't the final curve moved outwards, so the depth of the cut changes along the way.

**The heaviest part of a cut depends on the shape:**

- **External:** halfway along the curve. For a part of a circle, it is about 0.41 × radius ÷ passes. With a radius of 10 mm (0.394") and 10 passes, that is 0.41 mm (0.016").
- **Internal:** at the two ends. It is the distance between the X stops ÷ passes in X, and the distance between the Z stops ÷ passes in Z. With 10 mm and 10 passes, that is 1 mm (0.039"). Use more passes than for external.

ELLIPSE has no spring passes, and doesn't use `Safe retract distance`. **Between passes the tool goes back at the X start stop.** If that stop is at the surface, the tool can rub there on the way back.

### Feed

The pitch is the average feed along Z for every turn of the spindle. The tool moves along a curve, so it goes faster than that. For a part of a circle, it is a steady 1.57 × pitch along the curve. For an ellipse, it changes along the way.

The feed is also multiplied by the number of starts, which should be 1. The number goes back to 1 when you leave THREAD or DIAMOND, but not when you set it in another mode.

Z and X only move when the spindle turns. If it stops during a cut, they wait.

### Stopping

Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc` stops both axes at once, and the tool stays where it is. The arrow buttons, changing the mode and changing the pitch stop it too. Then move X out of the work with the NanoELS controls (<img src="../images/buttons/up.png" alt="Up" title="Up" height="22" align="top"> <img src="../images/buttons/down.png" alt="Down" title="Down" height="22" align="top"> / ⌨️`Up`/`Down`, the joystick or the electronic handwheel).

Don't use the lathe's own handles or the compound for this. The controller doesn't see those moves, and its position is then wrong.

The stops are not locked while the operation runs. A change takes effect at once, even in the middle of a cut, so stop first.

If you start again, the operation begins with the first pass, and the passes that are already cut run in the air.

Don't rely on this in an emergency. Keep a physical switch within reach that cuts the power to the motors.

### Messages

| Message | Meaning |
|---|---|
| `Set all stops` | A Z or X stop is missing |
| `10 passes?` | The number of passes |
| `External?` or `Internal?` | Round or hollow |
| `Go Z1.50 X2.00?` | How far the tool is from the Z stop where the curves end, and from the X start stop |
| `Pass 2 of 10` | The current pass |

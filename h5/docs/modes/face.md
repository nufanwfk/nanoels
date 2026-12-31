# FACE: automatic facing

Takes material off the face of the work in one or more passes. X feeds along the face, and Z goes deeper with each pass.

**It works like [TURN](turn.md) with the axes swapped.** This page has the whole workflow, and links to TURN where the details are the same.

![One pass of facing, with the four passes in the work on the left and the path of the tool on the right](../images/face.png)

The diagram shows facing at the free end of the work, with a positive pitch. The bar on the right shows the behavior of X. The line next to it shows the path of the tool in one pass, where left is into the work. Read it from the bottom up. Every pass has the same four steps:

1. **Go to depth.** Z goes to the depth of this pass. X waits until the spindle reaches the starting angle, which takes less than one turn.
2. **Cut.** X follows the spindle, one pitch for every turn.
3. **Back out.** X stops at the end stop. Z backs out by the `Safe retract distance`, not all the way to the surface.
4. **Go back.** X goes back to the start at its `Manual speed`.

## Workflow

Pictures such as <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> are touch screen buttons in the default layout. Names after ⌨️, such as ⌨️`Enter`, are the same buttons on the keyboard.

### Set up the machine

1. **Set the pitch**, which is the feed for each turn of the spindle, for example `0.1mm` (0.004"). Positive cuts towards the center. [Negative](#negative-pitch) cuts away from it.
2. **Set the X stops**, one outside the work and the other where the cut ends, for example at the center. Z goes to depth at the start stop, so the tool has to be clear of the work there.
3. **Set the Z stops**, one at the surface of the face and the other at full depth. See [Stops](#stops).

Z 0 and X 0 aren't used.

### Set workflow parameters

Press the blue mode button <img src="../images/buttons/mode.png" alt="Mode" title="Mode" height="22" align="top">, which shows the current mode, and choose `FACE`. On the keyboard that is ⌨️`F3`. Then press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` to start, and again to confirm each step:

| Step | What to enter | Details |
|---|---|---|
| Passes | The number of passes to reach full depth. All of them are equally deep. Type a number or use <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` | [Passes](turn.md#passes) |
| Spring passes | Extra passes at full depth, which remove what was left when the tool and the work bent under load. Enter `0` for none. The suggested number is the default, which you can change with `Spring passes` in the Web UI's `Machine Config` | [Passes](turn.md#passes) |
| Direction | The way Z goes deeper. `Right to left` is for the face at the free end, `Left to right` for a face on the spindle side, such as the back of a flange. <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` changes between them | [Stops](#stops) |
| `Go?` | The screen shows how far the tool is from the start, such as `Go Z1.50 X2.00?`. **Z and X move there at the same time**, so make sure that nothing is in the way. Turn on the spindle, if it is not already running, and confirm to start the operation | |

### Cut

The spindle should already be running before you confirm `Go?`. The operation is automatic, and the screen shows the progress, such as `Pass 2 of 5`. Spring passes are included. When it is done, the tool moves back to the stops where it started.

- **To change the feed** during a cut, press <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-`. See [Changing the feed](turn.md#changing-the-feed).
- **To skip a pass**, press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter`, best while X is going back. See [Skipping passes](turn.md#skipping-passes).
- **To stop**, press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`. **Both axes stop at once, with the tool still in the work.** Then move Z out with the NanoELS controls (<img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right`, the joystick or the electronic handwheel). See [Stopping](turn.md#stopping).

The electronic handwheels do nothing while it runs, and neither does the joystick along X and Z.

## Details

### Stops

![Facing the free end and the back of a flange, with the Z and X stops and the place where the operation starts](../images/face-stops.png)

The two Z stops are the depth of the first and the last cut. Which one is the start depends on the direction:

| Direction | Starts at the Z stop | Goes deeper |
|---|---|---|
| `Right to left` | On the right | Towards the spindle |
| `Left to right` | On the left | Away from the spindle |

- **Outer X stop:** set it outside the work, with room for the tool.
- **Inner X stop:** set it at the center for solid work, inside the bore if there is one, or at the smaller diameter of a shoulder.

The stops are not locked while the operation runs. A change takes effect at once, even in the middle of a cut, so stop first.

### Negative pitch

With a negative pitch, the operation starts at the inner X stop and cuts outwards. **Z goes to depth there at its `Manual speed`, not at the feed.** In solid material, that pushes the tool straight into the work. Use it only if the tool is clear there, for example inside a bore.

### Safe retract distance

After each pass, Z backs out from the depth where the cut began, by `Safe retract distance` in the Web UI's `Machine Config`, 0.5 mm (0.020") unless changed.

**Check it before you use `Left to right`.** Z then backs out towards the spindle, and the tool can hit the chuck or a shoulder behind it. If the first pass is less deep than the `Safe retract distance`, Z backs out further than the Z stop where it started. The stop doesn't prevent that.

### Messages

| Message | Meaning |
|---|---|
| `Set all stops` | A Z or X stop is missing |
| `4 passes?` | The number of passes |
| `1 spring pass?` | The number of spring passes |
| `Right to left?` or `Left to right?` | The way Z goes deeper |
| `Go Z1.50 X2.00?` | How far Z and X move to the start |
| `Pass 2 of 5` | The current pass, with spring passes included |

# TURN: automatic turning

Takes material off the outside of the work, or out of a bore, in several passes. Z feeds along the work, and X goes deeper with each pass. To cut along the face instead, use [FACE](face.md).

![One pass of external turning, with the four passes in the work and the path of the tool below it](../images/turn.png)

The diagram shows external turning with a positive pitch. The bar at the top shows the behavior of Z. The line at the bottom shows the path of the tool in one pass, where up is into the work. Read it from right to left. Every pass has the same four steps:

1. **Go to depth.** X goes to the depth of this pass. Z waits until the spindle reaches the starting angle, which takes less than one turn.
2. **Cut.** Z follows the spindle, one pitch for every turn.
3. **Back out.** Z stops at the end stop. X backs out by the `Safe retract distance`, not all the way to the surface.
4. **Go back.** Z goes back to the start at its `Manual speed`.

## Workflow

Pictures such as <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> are touch screen buttons in the default layout. Names after ⌨️, such as ⌨️`Enter`, are the same buttons on the keyboard.

### Set up the machine

1. **Set the pitch**, which is the feed for each turn of the spindle, for example `0.1mm` (0.004"). Positive cuts from right to left. [Negative](#negative-pitch) cuts from left to right.
2. **Set the Z stops**, one where the cut ends and the other off the end of the work. X goes to depth at the start stop, so the tool has to be clear of the work there.
3. **Set the X stops**, one at the surface of the work and the other at full depth. See [Stops](#stops). **In a bore**, check the [`Safe retract distance`](#safe-retract-distance) as well.

Z 0 and X 0 aren't used.

### Set workflow parameters

Press the blue mode button <img src="../images/buttons/mode.png" alt="Mode" title="Mode" height="22" align="top">, which shows the current mode, and choose `TURN`. On the keyboard that is ⌨️`F2`. Then press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` to start, and again to confirm each step:

| Step | What to enter | Details |
|---|---|---|
| Passes | The number of passes to reach full depth. All of them are equally deep. Type a number or use <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` | [Passes](#passes) |
| Spring passes | Extra passes at full depth, which remove what was left when the tool and the work bent under load. Enter `0` for none. The suggested number is the default, which you can change with `Spring passes` in the Web UI's `Machine Config` | [Passes](#passes) |
| External or internal | <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` changes between them | [Stops](#stops) |
| `Go?` | The screen shows how far the tool is from the start, such as `Go Z1.50 X2.00?`. **Z and X move there at the same time**, so make sure that nothing is in the way. Turn on the spindle, if it is not already running, and confirm to start the operation | |

### Cut

The spindle should already be running before you confirm `Go?`. The operation is automatic, and the screen shows the progress, such as `Pass 2 of 5`. Spring passes are included. When it is done, the tool moves back to the stops where it started.

- **To change the feed** during a cut, press <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-`. See [Changing the feed](#changing-the-feed).
- **To skip a pass**, press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter`, best while Z is going back. See [Skipping passes](#skipping-passes).
- **To stop**, press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`. **Both axes stop at once, with the tool still in the work.** See [Stopping](#stopping).

The electronic handwheels do nothing while it runs, and neither does the joystick along X and Z.

## Details

### Stops

![External and internal turning, with the two X stops, the two Z stops and the place where the operation starts](../images/turn-stops.png)

The two X stops are the depth of the first and the last cut. Which one is the start depends on external or internal:

| | Starts at the X stop | Goes deeper |
|---|---|---|
| External | Further from the center | Towards the center |
| Internal | Closer to the center | Away from the center |

- **X is measured on the radius.** With the X stops 2 mm (0.079") apart, the diameter changes by 4 mm (0.157").
- **At a shoulder**, the tool stops at the end stop in every pass, and X backs out straight along the shoulder.

The stops are not locked while the operation runs. A change takes effect at once, even in the middle of a cut, so stop first.

### Negative pitch

With a negative pitch, the operation starts at the left Z stop and cuts to the right. **X goes to depth there at its `Manual speed`, not at the feed.** In solid material, that pushes the tool straight into the work. Cut a groove for the tool at the left stop first, at least as deep as full depth.

### Passes

Each pass is the distance between the X stops ÷ the number of passes. For example, 4 passes over 2 mm (0.079") take 0.5 mm (0.020") each, which is 1 mm (0.039") off the diameter.

Spring passes repeat the full depth at the end. The default is `Spring passes` in the Web UI's `Machine Config`, `0` unless changed. TURN, FACE, THREAD and DIAMOND all use it.

TURN also uses the number of starts, which should be 1. With 2 starts, for example, it cuts every pass twice and feeds twice as fast. The number goes back to 1 when you leave THREAD or DIAMOND, but not when you set it in another mode.

### Safe retract distance

`Safe retract distance` in the Web UI's `Machine Config` is how far X backs out after each pass, 0.5 mm (0.020") unless changed. X backs out from the depth where the cut began, so the tool stays inside the part that it has already cut. With `0`, the tool drags along the work on the way back.

**Check it before every internal operation.** In a bore, X backs out towards the center, and the back of the tool or the boring bar can hit the opposite wall.

- **The first pass needs the most room.** If it is less deep than the `Safe retract distance`, X backs out further than the X stop where it started. The stop doesn't prevent that.
- **Check it before you set the X start stop**, because the controller doesn't move past the stop. With the spindle off and the tool in the bore, touch the surface, and then use the NanoELS controls (<img src="../images/buttons/up.png" alt="Up" title="Up" height="22" align="top"> <img src="../images/buttons/down.png" alt="Down" title="Down" height="22" align="top"> / ⌨️`Up`/`Down`, the joystick or the electronic handwheel) to move X towards the center by the `Safe retract distance`. The back of the tool still has to be clear.
- **In a small bore**, use a smaller distance. Set it back afterwards, because FACE, THREAD and DIAMOND use it too.

### Changing the feed

<img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` changes the pitch in small steps, and Z follows it at once. If the joystick is enabled, moving it along Y does the same. A pitch of 0 pauses the feed, with the tool still in the work. If the pitch changes its sign, the operation stops.

Z only moves when the spindle turns. If the spindle stops during a cut, Z waits. If it turns backwards, Z goes back with it.

### Skipping passes

The first passes can be air cuts, for example when you run the operation again. Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` skips a pass, but what happens depends on when you press it:

![Pressed while Z goes back, Go skips the next pass. Pressed during the cut, it makes the rest of the cut deeper, and X backs out from where the cut began](../images/turn-skip.png)

- **While Z is going back, or X is backing out:** the next pass is left out. The pass after it then takes twice as much, unless the skipped one was an air cut.
- **During the cut:** X goes to the depth of the next pass while Z moves on, and the rest of this cut is deeper. The part before that stays higher, and the next pass takes twice as much there. X backs out from where the cut began, so the tool clears the higher part on the way back.

**During the cut, X goes deeper at its `Manual speed`, not at the feed.** If the tool is in the material, wait until Z is going back.

Each press skips one pass. The last one can't be skipped.

### Stopping

Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc` stops both axes at once, and X stays where it is. The manual move buttons and changing the mode stop it too. Then move X out of the work with the NanoELS controls.

Don't use the lathe's own handles or the compound for this. The controller doesn't see those moves, and its position is then wrong.

Switching the X or Z motor off doesn't stop the operation. The controller goes on without that motor and loses its position, so press Stop instead.

If you start again, the operation begins with the first pass. The number of passes and the stops are still set. Skip the passes that are already cut as described [above](#skipping-passes).

Don't rely on this in an emergency. Keep a physical switch within reach that cuts the power to the motors.

### Messages

| Message | Meaning |
|---|---|
| `Set all stops` | A Z or X stop is missing |
| `4 passes?` | The number of passes |
| `1 spring pass?` | The number of spring passes |
| `External?` or `Internal?` | The side that is cut |
| `Go Z1.50 X2.00?` | How far Z and X move to the start |
| `Pass 2 of 5` | The current pass, with spring passes included |

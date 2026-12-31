# CUT: parting off and grooving

Feeds X straight into the work in one or more passes, and backs X out completely after each one. Use it to part off, or to cut a groove as wide as the tool. Z doesn't move.

![Parting off in 4 passes: the work on the left, and the path of the tool over time on the right](../images/cut.png)

The diagram shows a solid bar that is parted off in 4 passes. The bar at the top shows when X feeds. The line below it shows the path of the tool over time, where up is into the work. Read it from left to right. Every pass has the same three steps:

1. **Feed.** X starts at the start stop and follows the spindle, one pitch for every turn. It also feeds through the part that is already cut.
2. **Reach the depth of this pass.** Each pass goes deeper than the one before, by the same amount.
3. **Back out.** X goes all the way back to the start stop at its `Manual speed`, which breaks and clears the chips.

## Workflow

Pictures such as <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> are touch screen buttons in the default layout. Names after ⌨️, such as ⌨️`Enter`, are the same buttons on the keyboard.

### Set up the machine

1. **Set the pitch**, which is the feed for each turn of the spindle, for example `0.05mm` (0.002"). Positive cuts from the outside towards the center. Negative cuts from the inside outwards. To change the sign, press the pitch on the screen / ⌨️`R`.
2. **Move Z to the place of the cut** with the NanoELS controls (<img src="../images/buttons/up.png" alt="Up" title="Up" height="22" align="top"> <img src="../images/buttons/down.png" alt="Down" title="Down" height="22" align="top"> / ⌨️`Up`/`Down` for X, <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` for Z, the joystick or the electronic handwheels). Remember the width of the tool.
3. **Set the X stops**, one where every pass starts, clear of the work, and the other where the cut ends. See [Stops](#stops).

The Z stops, Z 0 and X 0 aren't used.

### Set workflow parameters

Press the blue mode button <img src="../images/buttons/mode.png" alt="Mode" title="Mode" height="22" align="top">, which shows the current mode, and choose `CUT`. On the keyboard that is ⌨️`F5`. Then press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` to start, and again to confirm each step:

| Step | What to enter | Details |
|---|---|---|
| Passes | The number of times that X feeds in. More passes clear the chips more often, but take longer. Type a number or use <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` | [Passes](#passes) |
| Direction | The screen shows `Pitch > 0, external` or `Pitch < 0, internal`. If that is wrong, change the sign of the pitch as above. Then confirm | [Stops](#stops) |
| `Go?` | The screen shows how far X is from the start stop, such as `Go X2.00?`. X moves there first, so make sure that nothing is in the way. Turn on the spindle, if it is not already running, and confirm to start the operation | |

### Cut

The spindle should already be running before you confirm `Go?`. The operation is automatic, and the screen shows the progress, such as `Pass 2 of 4`. When it is done, X is back at the start stop.

- **To change the feed** during a cut, press <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-`. See [Changing the feed](#changing-the-feed).
- **To stop**, press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`. **X stops at once, with the tool still in the work.** See [Stopping](#stopping).

Passes can't be skipped. The electronic handwheels do nothing while it runs, and neither does the joystick along X and Z.

## Details

### Stops

![Parting off, a groove on the outside and a groove in a bore, with the X start stop and the X end stop for each](../images/cut-uses.png)

| Use | Pitch | Start stop | End stop |
|---|---|---|---|
| Part off a solid bar | Positive | Outside the work | At the center |
| Part off a tube | Positive | Outside the work | Inside the bore |
| Groove on the outside | Positive | Outside the work | At the bottom of the groove |
| Groove in a bore | Negative | Inside the bore, clear of the wall | At the bottom of the groove |

**Set the start stop close to the work.** X feeds from there in every pass, so a larger gap makes every pass longer.

X is measured on the radius. A groove that is 1 mm (0.039") deep makes the diameter 2 mm (0.079") smaller.

The stops are not locked while the operation runs. A change takes effect at once, even in the middle of a cut, so stop first.

### Passes

Every pass goes deeper by the same amount: the distance between the X stops ÷ the number of passes. For example, 5 passes over 10 mm (0.394") each go 2 mm (0.079") deeper. The gap between the start stop and the work counts as part of the first pass.

**Every extra pass makes the operation longer,** because X feeds from the start stop again each time. In this example, X feeds 30 mm (1.181") in total. With a pitch of 0.05 mm (0.002") at 500 RPM, that takes 72 seconds, compared with 24 seconds in a single pass. The way back adds a little more.

CUT has no spring passes, and doesn't use `Safe retract distance`.

It does use the number of starts, which should be 1. With 2 starts, for example, X feeds twice as fast. The number goes back to 1 when you leave THREAD or DIAMOND, but not when you set it in another mode.

### Changing the feed

<img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` changes the pitch in small steps, and X follows it at once. If the joystick is enabled, moving it along Y does the same. A pitch of 0 pauses the feed, with the tool still in the work. If the pitch changes its sign, the operation stops.

X only moves when the spindle turns. If the spindle stops during a cut, X waits. If it turns backwards, X goes back with it.

### Stopping

Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc` stops X at once, and the tool stays where it is. The manual move buttons and changing the mode stop it too. Then move X straight out with the NanoELS controls. **Don't move Z while the tool is in the groove.**

Don't use the lathe's own handles or the compound for this. The controller doesn't see those moves, and its position is then wrong.

Switching the X motor off doesn't stop the operation. The controller goes on without the motor and loses its position, so press Stop instead.

If you start again, the operation begins with the first pass, and X feeds through the part that is already cut. To save time, choose fewer passes.

Don't rely on this in an emergency. Keep a physical switch within reach that cuts the power to the motors.

### Messages

| Message | Meaning |
|---|---|
| `Set X stops` | An X stop is missing |
| `4 passes?` | The number of passes |
| `Pitch > 0, external` | X cuts from the outside towards the center |
| `Pitch < 0, internal` | X cuts from the inside outwards |
| `Go X2.00?` | How far X moves to the start stop |
| `Pass 2 of 4` | The current pass |

# SLOT: automatic slotting

Cuts a slot or keyway along Z with a tool that doesn't rotate, in several passes. It works on the outside of the work or in a bore.

**The spindle must be off and locked, so that the work can't turn.** The controller doesn't check this. SLOT moves Z and X even while the spindle turns.

![One pass of a slot on the outside, with the four passes in the work and the path of the tool below it](../images/slot.png)

The diagram shows a slot on the outside of the work that is open at the right end. The bar at the top shows the behavior of Z. The line at the bottom shows the path of the tool in one pass, where up is into the work. Read it from right to left. Every pass has the same four steps:

1. **Go to depth.** X goes to the depth of this pass, at the right Z stop.
2. **Cut.** Z feeds to the left at a set speed.
3. **Back out.** At the left Z stop, X goes all the way back to its start stop.
4. **Go back.** Z goes back to the right at its `Manual speed`.

## Workflow

Pictures such as <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> are touch screen buttons in the default layout. Names after ⌨️, such as ⌨️`Enter`, are the same buttons on the keyboard.

### Set up the machine

1. **Turn the spindle off and lock it** at the angle where the slot should be.
2. **Set the pitch**, which is the [feed for each second](#feed), not for each turn. For example, `2mm` (0.079") feeds 2 mm per second. The sign doesn't matter.
3. **Set the Z stops.** The right one goes off the end of the work, because X goes to depth there. The left one goes where the slot ends.
4. **Set the X stops.** The full-depth stop goes at the bottom of the slot. **The start stop has to be clear of the work**, because the tool goes back along Z there. See [Stops](#stops).

Z 0 and X 0 aren't used.

### Set workflow parameters

Press the blue mode button <img src="../images/buttons/mode.png" alt="Mode" title="Mode" height="22" align="top">, which shows the current mode, and choose `SLOT`. The keyboard has no key for it by default. Use ⌨️`F11` to go through all modes, or assign a key to `Mode slot` in the Web UI. Then press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` to start, and again to confirm each step:

| Step | What to enter | Details |
|---|---|---|
| Passes | The number of passes to reach full depth. All of them are equally deep. Type a number or use <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` | [Passes](#passes) |
| External or internal | <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` changes between them | [Stops](#stops) |
| `Go?` | The screen shows how far the tool is from the start, such as `Go Z1.50 X2.00?`. **Z and X move there at the same time**, so make sure that nothing is in the way. Then confirm to start the operation | |

### Cut

The operation is automatic, and the screen shows the progress, such as `Pass 2 of 4`. When it is done, the tool is back at the stops where it started.

- **To change the feed** during a cut, press <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-`. See [Feed](#feed).
- **To stop**, press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`. **Both axes stop at once, with the tool still in the slot.** See [Stopping](#stopping).

Passes can't be skipped. The electronic handwheels do nothing while it runs, and neither does the joystick along X and Z.

## Details

### Stops

![A keyway in a bore with its stops, and a blind slot where each pass is a little shorter than the one before](../images/slot-stops.png)

| | X start stop | X full-depth stop |
|---|---|---|
| External | Outside the work, clear of it | Closer to the center |
| Internal | In the bore, clear of the wall | Further from the center |

- **The tool backs out only as far as the X start stop.** If that stop is at the surface, the tool rubs along the work on the way back. SLOT doesn't use `Safe retract distance`.
- **In a bore**, make sure that the back of the tool has room at the X start stop.
- **The cut always goes from right to left**, also with a negative pitch.
- **For a slot that is open at the left end**, set the left Z stop past the work, with room for the tool.

The stops are not locked while the operation runs. A change takes effect at once, even in the middle of a cut, so stop first.

### Feed

The pitch is the distance that Z moves in one second while it cuts: `2mm` is 2 mm (0.079") per second, or 120 mm (4.7") per minute. Set it in mm or inches, because a value in TPI is hard to read as a speed. X, and Z on the way back, move at their `Manual speed`.

<img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` changes the pitch in small steps, and Z follows it at once. If the joystick is enabled, moving it along Y does the same.

**A pitch of 0 pauses the feed**, with the tool still in the slot. The screen shows `Set pitch`. Z goes on when you set a pitch again. If the pitch passes 0 and becomes negative, Z goes on in the same direction.

### Passes

Every pass goes deeper by the same amount: the distance between the X stops ÷ the number of passes. For example, 20 passes over 2 mm (0.079") each go 0.1 mm (0.004") deeper. The gap between the start stop and the work counts as part of the first passes.

SLOT has no spring passes.

### Blind slots

In a slot that ends inside the work, chips collect at the left end. Cut a hole or a groove there first, so that the chips can break off.

If there is no room for that, `Slot left reduction` in the Web UI's `Machine Config` makes each pass end a little before the one before it. The slot then ends in small steps. For example, with 0.05 mm (0.002") and 20 passes, the last pass ends 0.95 mm (0.037") before the left Z stop. The default is `0`, which cuts every pass to the stop.

The setting stays until you change it, so set it back to `0` for open slots.

### Stopping

Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc` stops both axes at once, and the tool stays where it is. The manual move buttons and changing the mode stop it too. Then move X out of the slot with the NanoELS controls (<img src="../images/buttons/up.png" alt="Up" title="Up" height="22" align="top"> <img src="../images/buttons/down.png" alt="Down" title="Down" height="22" align="top"> / ⌨️`Up`/`Down`, the joystick or the electronic handwheel).

Don't use the lathe's own handles or the compound for this. The controller doesn't see those moves, and its position is then wrong.

Switching the X or Z motor off doesn't stop the operation. The controller goes on without that motor and loses its position, so press Stop instead.

If you start again, the operation begins with the first pass, and the passes that are already cut run in the air.

Don't rely on this in an emergency. Keep a physical switch within reach that cuts the power to the motors.

### Messages

| Message | Meaning |
|---|---|
| `Set all stops` | A Z or X stop is missing |
| `4 passes?` | The number of passes |
| `External?` or `Internal?` | The side that is cut |
| `Go Z1.50 X2.00?` | How far Z and X move to the start |
| `Pass 2 of 4` | The current pass |
| `Set pitch` | The pitch is 0, so Z waits |

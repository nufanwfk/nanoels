# THREAD: automatic threading

Cuts a thread in several passes: external or internal, right-hand or left-hand, with one or more starts, straight or tapered. To cut both hands over each other, see [DIAMOND](diamond.md).

**It is designed never to cut a straight thread off pitch.** During the whole cut, the controller compares the position of Z with the spindle angle:

- Every pass follows the same groove, even if the spindle speed changes, or if you stop the operation and start it again.
- The tool enters the work only when Z is on the thread. Otherwise X backs out first, and the cut starts again.
- If Z loses the thread during the cut, or you press Stop, X backs out first, with Z still moving.

There are fewer checks for [tapered threads](#tapered-threads) and when [turning the spindle by hand](#turning-the-spindle-by-hand).

![One cut of a right-hand external thread, with the behavior of Z above the work and the path of the tool below it](../images/thread.png)

The diagram shows one cut of a right-hand external thread. A cut is one trip of the tool along the thread. With one start, each pass is one cut. Read the diagram from right to left. The bar at the top shows the behavior of Z. The line at the bottom shows the path of the tool, where up is into the work. At the numbered points the controller decides whether to go on:

1. **Set off.** Z waits up to 3 seconds for a steady spindle speed. It then sets off at the spindle angle that will put it on the thread.
2. **Go on or try again.** This is the last chance for X to back out before the tool reaches the work. If Z is within 0.013 mm (0.0005") of the thread, the cut goes on. If not, X backs out, Z stops, and the same cut starts again. After 5 tries, the screen [asks what to do](#on-thread-checks).
3. **Keep cutting or abort.** The controller checks this from point 2 to the end of the thread. If Z is more than 0.025 mm (0.001") off, X backs out while Z still follows the spindle. Then Z slows down and the operation ends.

## Workflow

Pictures such as <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> are touch screen buttons in the default layout. Names after ⌨️, such as ⌨️`Enter`, are the same buttons on the keyboard.

### Set up the machine

1. **Set the pitch**, for example `2mm` or `20tpi`. Positive cuts a right-hand thread from right to left. Negative cuts a left-hand thread from left to right.
2. **Set Z 0.** Move the tool to where it will start cutting the thread, with the NanoELS controls (<img src="../images/buttons/up.png" alt="Up" title="Up" height="22" align="top"> <img src="../images/buttons/down.png" alt="Down" title="Down" height="22" align="top"> / ⌨️`Up`/`Down` for X, <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` for Z, the joystick or the electronic handwheels). Press the Z position <img src="../images/buttons/z-position.png" alt="Z position" title="Z position" height="22" align="top"> / ⌨️`Z` to set Z to 0 there. (On the screen, press the number, not the blue Z, which turns the axis off.)
3. **Set the Z stops.** Put one before Z 0, with enough room for Z to get up to speed. This room is the [lead-in](#lead-in). Put the other at the end of the thread or past it. Room past the thread is the [gutter](#thread-length-and-gutter), which lets Z slow down gently. With a short gutter Z slows down harder, and without one it stops hard. Z never goes past its stops, but the tool can be at full depth at either of them, so keep both clear.
4. **Set the X stops**, one at the surface of the work and the other at full depth. Between cuts X [backs out a little further](#x-stops-and-retract) than the surface.

A [tapered thread](#tapered-threads) needs different stops.

### Set workflow parameters

Press the blue mode button <img src="../images/buttons/mode.png" alt="Mode" title="Mode" height="22" align="top">, which shows the current mode, and choose `THREAD`. On the keyboard that is ⌨️`F6`. Then press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` to start, and again to confirm each step:

| Step | What to enter | Details |
|---|---|---|
| Passes | The number of cuts to reach full depth. The first pass is the deepest, and each one after it removes less. More passes make lighter cuts. Type a number or use <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` | [Passes](#passes) |
| Spring passes | Extra passes at full depth, which remove what was left when the tool and the work bent under load. Enter `0` for none. The suggested number is the default, which you can change with `Spring passes` in the Web UI's `Machine Config` | [Passes](#passes) |
| External or internal, and starts | <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` changes between external and internal. <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` changes the number of starts | |
| Cone ratio | How much the thread tapers. For a straight thread confirm `Cone ratio 0.00000?` without typing anything | [Tapered threads](#tapered-threads) |
| Thread length | Type it (`1000` is 1.000 mm or 1.000 inch), or move the carriage to the end of the thread now. With a length, Z slows down in the gutter. If you confirm without one, the thread goes on to the end stop, and Z stops hard there. This step is left out for tapered threads | [Setting the length](#setting-the-length) |
| `Go?` | Turn on the spindle, if it is not already running. The screen shows the highest spindle speed, and a message if there is too little room at the current speed. Confirm to start the operation | [Max RPM](#max-rpm), [messages](#messages) |

### Cut

The spindle should already be running at the speed for the cut. After you confirm `Go?`, X and Z move to their starting positions right away, and the cutting is automatic. When it is done, the tool moves back to the endstops at the starting position.

**To stop**, press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`. **Z keeps moving until X is out.** See [Stopping](#stopping).

**Air cuts can't be skipped yet** when re-cutting an existing thread with one start, see [Skipping passes](#skipping-passes).

While it runs, zero, the stops, pitch and starts are locked, and so are the electronic handwheels and the joystick. Trying to change them shows `Stop the job first`.

To loosen a tight thread, or to continue one that is already there, see [Fitting a thread / spindle offset](#fitting-a-thread--spindle-offset).

## Details

### The diagram

The bar and the line show positions along Z, not time.

The proportions match the example under the diagram. They change with the spindle speed, pitch and acceleration.

A left-hand thread is the mirror image: it starts at the left and Z moves to the right. For an internal thread X moves the other way, from the bore into the wall.

### Lead-in

The lead-in is the room between the Z start stop and Z 0. Every cut starts there in the same way:

1. **Line up.** With X clear, Z goes back to its start stop and takes up its backlash. Then X goes in to the depth of this pass.
2. **Wait.** This is point 1 in the diagram. Z waits for a steady spindle speed, and then for the right spindle angle. The controller calculates that angle from the current spindle speed and the start that it is cutting.
3. **Z speeds up** (green). Z sets off slightly ahead of the thread. The thread catches up while Z speeds up, and the two meet when Z is up to speed.
4. **Z/spindle sync** (yellow). Z now has the right speed, but can still be a little ahead or behind, for example because the spindle speed changed. It moves slightly slower or faster until it is on the thread.
5. **Go on or turn back.** This is point 2. If Z isn't on the thread by then, X backs out and the cut starts again. See [On-thread checks](#on-thread-checks).

![If Z is on the thread at the last place to turn back, the cut goes on. If not, X backs out before the work and the cut starts again](../images/thread-start.png)

Point 2 isn't at a fixed place. It depends on the position and speed of Z. The controller decides at the last moment that X can still get out before the tool reaches the work.

#### How much it needs

If the lead-in is short, the last step of the setup shows two numbers, such as `Lead-in 0.71+, best 0.95`:

- **The first number is the least** that it can cut with. Z has enough room to speed up, reach the thread, and turn back if needed.
- **The second is the best.** It leaves more room for the sync, so that Z is on the thread the first time.

With a lead-in between the two, a cut can take a few tries before it reaches the cutting point in sync.

These are examples for a 2 mm (0.079") pitch, 1.2 mm (0.047") deep, with the default `Machine Config`. The first row is the diagram.

| Spindle speed | Z speeds up | Sync | Turn back | **Best** | **Least** |
|---|---|---|---|---|---|
| 300 RPM | 0.66 mm (0.026") | 1.19 mm (0.047") | 0.92 mm (0.036") | **2.77 mm (0.109")** | **1.87 mm (0.074")** |
| 150 RPM | 0.09 mm (0.004") | 0.59 mm (0.023") | 0.24 mm (0.009") | **0.92 mm (0.036")** | **0.59 mm (0.023")** |
| 600 RPM | 2.92 mm (0.115") | 2.38 mm (0.094") | 2.95 mm (0.116") | **8.25 mm (0.325")** | **5.81 mm (0.229")** |

The first three columns add up to the best lead-in. They leave a margin for a 10% faster spindle.

#### What changes it

| Change | Z speeds up | Sync | Turn back |
|---|---|---|---|
| Faster spindle, larger pitch or more starts | Much longer: twice the speed needs about 4 times the room | Longer | Longer |
| Higher `Acceleration` of Z | Shorter | | Shorter |
| Higher `Start speed` of Z | Shorter | | Shorter |
| Higher `Acceleration` of X | | | Shorter for coarse threads |
| Deeper pass, or more `Backlash` of X | | | Longer for coarse threads |

- The first row comes down to the speed of Z, which is pitch × starts × spindle speed. Two starts of 2 mm (0.079") need as much as one of 4 mm (0.157"), or as one of 2 mm at twice the spindle speed.
- To turn back, either X has to clear the work or Z has to stop before reaching it. When Z is slow, it stops so soon that X doesn't matter. When Z is fast, as for coarse threads or many starts, X needs the time. The deepest passes then need the most room.
- Z can't follow the thread faster than its `Manual speed`.
- An uneven spindle speed doesn't change these numbers, but makes extra tries more likely.

**If the lead-in is too short,** slow the spindle down first, which shortens all three parts. Otherwise move the start stop further from Z 0. Raise `Acceleration` or `Start speed` only if the motors don't lose steps.

### On-thread checks

These are the checks at the numbered points in the diagram:

- **Point 1:** the spindle speed is steady when it changes by no more than about 2.5% within a turn. Some lathes are never that steady, so Z sets off anyway after 3 seconds. Points 2 and 3 still protect the thread.
- **Point 2:** Z has to stay on the thread for at least 10 ms. Crossing it briefly doesn't count.
- **After 5 missed starts,** X backs out and Z waits at the start stop. The screen shows `Lower RPM, add lead-in, or Go to retry`, or `Missed the start 5 times. Go to retry` if the lead-in is long enough. Press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` to allow 5 more tries. You can slow the spindle down before that. To add lead-in, press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`, move the start stop, and start again.
- **Between point 2 and Z 0,** a sudden change of the spindle speed can still make Z lose the thread. X may then not be out before the tool reaches the work.
- The limits of 0.013 mm (0.0005") and 0.025 mm (0.001") are larger if the encoder or the steps of Z are too coarse for them.

### Turning the spindle by hand

You can turn the spindle by hand, with pauses, for example to [pick up an existing thread](#picking-up-a-thread). To allow this, the controller skips the checks at points 2 and 3 below 30 RPM.

- If you turn the spindle backwards during a cut, Z follows it back along the thread, but no further than where it set off.
- If the spindle goes above 30 RPM during a cut, the checks start. If the tool hasn't reached the work yet, the cut starts again.

### Max RPM

The last step of the setup shows a speed, such as `Max 2198 RPM`. **This is only what Z can do, not a speed to cut at.** It is the highest spindle speed that Z can follow with a 10% margin, and for which the lead-in is long enough to [cut at all](#how-much-it-needs). At that speed, a cut can take a few tries before it reaches the cutting point in sync. The controller doesn't know the limits of your spindle, chuck, tool and material.

For a fine thread the number can be surprisingly high, because Z moves very little per turn. With the default `Machine Config` and a lead-in of 10 mm (0.394"), 32 TPI (0.79 mm) shows about 2200 RPM. For a coarse thread or many starts, the number can be lower than the speed you want to cut at.

### Setting the length

The length is measured from Z 0. When setup asks for it, there are three ways to answer:

- **Type it.** `1000` is 1.000 mm or 1.000 inch.
- **Move the carriage to the end of the thread** with the NanoELS controls. The screen then shows the length, such as `Thread length 0.500 in? Press ON`. Back X out first if the work is in the way.
- **Confirm without a length.** The thread then goes on to the Z end stop. The screen shows `Thread from Z 0 to stop? Or type length`.

**If the carriage is already at the end of the thread when the question appears, type the length instead.** The controller only uses the position of the carriage if it moved after the question appeared. Otherwise the thread goes on to the end stop, and Z stops hard there. Check the screen before you confirm: `Thread from Z 0 to stop?` means that no length is set.

### Thread length and gutter

The thread can end in a gutter, right at the Z end stop, or anywhere in between:

![Three ways for a cut to end: enough gutter, a short gutter, and a hard stop](../images/thread-end.png)

| End of the thread | Z | X |
|---|---|---|
| Length set, enough gutter | Follows the spindle until X is clear. Then it slows down at its `Acceleration` setting and goes back to the start. In a long gutter it doesn't go on to the end stop | Backs out from the end of the thread. This is the diagram |
| Length set, short gutter | Slows down harder. The shorter the gutter, the harder | Backs out from the end of the thread. X can still be backing out when Z stops, but in the gutter the tool is already clear of the work |
| No gutter, or no length set | Follows the spindle up to the end stop and stops hard there | Backs out after Z has stopped |

**A gutter is easier on the lathe.** The motor of Z can lose steps in a hard stop from a high speed. At or below its `Start speed`, Z can always stop at once.

**If Z stops before X is out**, the thread itself is not affected, because X starts to back out at the end of the thread. In a gutter as deep as the thread, the tool touches nothing. In a shallower one, it cuts a ring where Z stops.

This can happen even without a message about the gutter, because the message is only about the room for Z to slow down. In the example of the diagram, Z needs 0.92 mm (0.036"). The tool reaches the surface of the work 1.36 mm (0.054") after the end of the thread, and is fully backed out after 2.08 mm (0.082"). The gutter in the diagram is long enough for that.

If there is too little room at either end:

| What is short | What happens |
|---|---|
| Gutter | It still cuts. Z slows down harder, or stops hard, as above |
| Lead-in, less than the best | It still cuts, but [may take a few tries](#how-much-it-needs) to get in sync |
| Lead-in, less than the least at this spindle speed | It doesn't cut. It shows `Slow the spindle down` and waits |
| Lead-in, too short at any speed | Setup refuses with `Not enough room before the thread` |

The room needed grows with the spindle speed, the pitch and the number of starts. A slower spindle always needs less.

### X stops and retract

Between cuts X backs out past the surface by `Safe retract distance` in the Web UI, 0.5 mm (0.020") unless changed. In a bore, make sure that the back of the tool doesn't touch the other side.

### Passes

The cut gets wider as the tool goes in, so each pass goes less deep than the one before. With 4 passes, the depths are about 44%, 75%, 94% and 100%. The first pass is the deepest, so choose the number of passes to suit it:

| Passes | First pass, part of the full depth | With a 1.2 mm (0.047") deep thread |
|---|---|---|
| 4 | 44% | 0.53 mm (0.021") |
| 6 | 31% | 0.37 mm (0.014") |
| 10 | 19% | 0.23 mm (0.009") |
| 15 | 13% | 0.15 mm (0.006") |
| 20 | 10% | 0.12 mm (0.005") |

These are depths of X, measured on the radius.

Spring passes repeat the full depth at the end, to remove what was left when the tool and the work bent under load. The default is `Spring passes` in the Web UI's `Machine Config`, `0` unless changed. TURN, FACE, THREAD and DIAMOND all use it.

**Several starts.** Each pass cuts every start once at the same depth. Then X goes deeper.

**Infeed angle.** Straight in, both edges of the tool cut. With an angle, the leading edge does most of the work:

![Cross-section of a groove cut in 4 passes, straight in and with an infeed angle](../images/thread-passes.png)

With `Thread infeed angle` in the Web UI's `Machine Config`, each pass also moves the tool a little further along Z. The last pass is in the same place as without the angle, so the size and position of the thread don't change. Use a little less than half the angle of the tool, such as 29 degrees for a 60 degree tool or 19 for 40 degrees. `0` feeds straight in. Don't change it in the middle of a thread.

### Skipping passes

Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` during the operation works differently from [TURN](turn.md#skipping-passes) and [FACE](face.md), where X goes to the depth of the next pass at once:

| Thread | What Go does |
|---|---|
| Straight, one start | Nothing. All passes are cut |
| Straight, several starts | Finishes the current cut and skips the remaining starts of this pass. The next pass begins with the first start |
| Tapered | X goes to the depth of the next pass at once, in the middle of the cut |
| Straight, waiting after 5 missed starts | Tries the same cut again |

**Re-cutting an existing thread with one start.** The first passes can be air cuts. Until Go can skip them, you can move the X start stop closer to full depth, which makes the first pass deeper. This has side effects:

- The depths of all passes change, because they are spread between the two X stops.
- X backs out from the new stop, not from the surface of the work. If the tool no longer clears the old thread, it hits it on the way back. Move the stop by less than `Safe retract distance`, or raise that setting as well.
- You have to restore the stop and the setting for the next thread.

### Stopping

![Stop pressed once backs X out first. Stop pressed twice stops both axes at once](../images/thread-stop.png)

**After pressing Stop, Z keeps moving until X is out.** Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc` during a cut backs X out first, with Z still on the thread. Then Z slows down, at the latest at its stop. This saves the thread and the tool.

**To stop both axes at once**, press Stop again. X stays where it is, which can be in the work. On the touch screen, wait at least a second before the second press, because a quicker one may not count. The manual move buttons, changing the mode, and switching the X or Z motor off also stop both at once.

Don't rely on these in an emergency. Keep a physical switch within reach that cuts the power to the motors.

### Tapered threads

Enter the cone ratio during setup, calculated [as for CONE](cone.md#cone-ratio). After typing it, <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` changes its sign:

- **Positive:** an external thread gets thicker towards the chuck, an internal one gets narrower.
- **Negative:** the other way around, for example for a pipe thread in the middle of a part that is cut off later.

![Path of the tool and the stops for a positive and a negative cone ratio](../images/thread-taper.png)

Setting the X stops:

- Set the full-depth stop to the depth at the deepest end of the slope.
- Set the start stop so that the tool is clear of the work at the other end.
- If the tool gets deeper along the cut, set the stops further apart than the height of the taper. Otherwise the screen shows `X stops too close`.

**With a negative ratio, make a gutter at the end of the thread**, at least as deep as full depth, and put the Z end stop in it. The tool is deepest there, and Z stops hard before X backs out. Without a gutter the tool stops in the work at full depth and cuts a ring there. For an internal thread the gutter is a groove in the bore.

**Tapered threads work differently from straight ones:**

- They run from one Z stop to the other. Z 0 and the thread length aren't used.
- X is fully in before Z sets off, and Z stops hard at the end.
- The controller doesn't check that Z is on the thread. Leave enough lead-in, and keep the spindle slow enough for Z to follow.
- Stop stops both axes at once, with X still in the work.
- Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` during a cut moves X to the depth of the next pass at once, in the middle of the cut.
- The infeed angle isn't used.
- Zero and the stops are not locked while it runs. A change takes effect at once, even in the middle of a cut, so stop first.

### Fitting a thread / spindle offset

`Thread offset` in the Web UI moves the groove along Z. It has two uses:

- **Fitting a thread** that is too tight. Cutting again with an offset removes material from one side of the groove, which makes it wider but not deeper.
- **[Picking up a thread](#picking-up-a-thread)** that is already there, for example to repair it or after the part was taken out of the chuck.

![The groove gets wider, the path of the tool stays the same, and Z sets off at another spindle angle](../images/thread-offset.png)

To fit a thread:

1. Stop the operation. In the Web UI, open `Thread offset` under `Stops and Axes`.
2. Enter a small distance, for example 0.05 mm (0.002"), and press `Set`. Positive cuts away the side towards the spindle, negative the other side.
3. Cut the same thread again, and try the fit. If it is still too tight, enter a larger offset. It counts from the original groove, not from the last offset.
4. **Set it back to 0 for the next part.** The offset is kept even when the controller is switched off.

**For a flat bottom, don't change the offset by more than the width of the tool's tip at a time.** A larger step leaves a ridge at the bottom of the groove. To widen the groove further, cut the thread again at each of several steps. For example, with a tip of 0.25 mm (0.010"), use offsets of 0.2, 0.4 and 0.6 mm (0.008", 0.016" and 0.024"). A tool with a sharp point always leaves a small ridge.

**You enter a distance along Z, but the controller changes the spindle angle at which Z sets off.** The angle is offset ÷ lead × 360°, where the lead is pitch × starts. In the diagram, 0.25 mm (0.010") with a 2 mm (0.079") pitch is 45°. Z 0, the stops, the thread length and the path of the tool stay the same, so an offset never needs more room.

The offset has to be less than the pitch, which is enough to line up with any thread.

#### Picking up a thread

The offset can also line up the tool with a thread that is already there:

1. Set the same pitch and number of starts as the thread, and Z 0 and the Z stops as usual. Set both X stops so that the tool stays clear of the work, a little above the thread.
2. Start the operation, and [turn the spindle by hand](#turning-the-spindle-by-hand) until the tool is above the thread. Z follows the spindle. Finish by turning it forward, which takes up the backlash of Z.
3. Measure how far the tool is from the middle of the groove, along Z. Then press Stop.
4. Enter that distance as the `Thread offset`: positive if the groove is closer to the spindle than the tool, negative if it is further away. If an offset was set already, add the two.
5. Start again to check it, and repeat until the tool is in the middle of the groove.
6. Set the X stops for the real depth, and cut the thread.

If your lathe has a compound, you can line up the tool with that instead of the offset.

### Messages

| Message | Meaning |
|---|---|
| `Set all stops` | A Z or X stop is missing |
| `Z left stop must be left of the right one` | The Z stops are the wrong way around |
| `X up stop must be above the down stop` | The X stops are the wrong way around |
| `Z 0 is past a Z stop` | The start of the thread has to be between the Z stops |
| `Thread end must be past Z 0` | The tool, or the length, is on the wrong side of the start |
| `Thread end is past a Z stop` | The thread is too long for the stops |
| `Pitch is too large` | Z can't follow this pitch and number of starts at any spindle speed |
| `Not enough room before the thread` | Move the start stop further from Z 0 |
| `Hard stop at end` | No length was set |
| `Gutter 0.24, needs 0.59` | Z has to slow down faster than its acceleration setting |
| `Lead-in 0.71+, best 0.95` | The least and the best lead-in. The current lead-in is less than the best, so a cut can take a few tries. `best` is left out if the line is too long |
| `Waiting for spindle` | The spindle isn't turning forward yet |
| `Waiting for a steady speed` | Point 1 in the diagram |
| `Slow the spindle down` | The spindle is too fast for the lead-in, or for Z |
| `Missed the start, trying again` | Point 2. X backed out before the work |
| `Lower RPM, add lead-in, or Go to retry` | A cut missed its start 5 times, and the lead-in is shorter than the best. The controller waits for Go or Stop |
| `Missed the start 5 times. Go to retry` | The same, but the lead-in is long enough. The spindle speed may be uneven |
| `Not on the thread in time` | Z missed the start, and X could not back out before the work. The operation has ended |
| `Lost the thread` | Point 3. The operation has ended |
| `Stop the job first` | Zero, the stops, pitch, starts, the electronic handwheels and the joystick are locked while it runs |

Distances are in mm or inches. `Gutter` and `Lead-in` are calculated for the current spindle speed. If both are short, the screen alternates between them.

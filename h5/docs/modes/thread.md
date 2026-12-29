# THREAD: automatic threading

Cuts a thread in several passes: external or internal, right-hand or left-hand, with one or more starts, straight or tapered. To cut both hands over each other, see [DIAMOND](diamond.md).

**It is made to never cut a straight thread off pitch.** The controller keeps track of where Z is on the thread, from the spindle angle, during the whole cut:

- Every pass follows the same groove, even if the spindle speed changes, or if you stop the operation and start it again.
- The tool only goes into the work if Z is on the thread. If it isn't, X backs out before the work and the cut starts again.
- If Z loses the thread during the cut, or you press Stop, X backs out first, with Z still moving.

Not everything is checked for [tapered threads](#tapered-threads) and when [turning the spindle by hand](#turning-the-spindle-by-hand).

![One cut of a right-hand external thread, with the behavior of Z above the work and the path of the tool below it](../images/thread.png)

This is one cut of a right-hand external thread: one trip of the tool along the thread. With one start, every pass is one cut. Read it from right to left. The bar at the top shows the behavior of Z. The line at the bottom is the path of the tool, where up is into the work. At the numbered points the controller decides whether to go on:

1. **Set off.** Waits up to 3 seconds for a steady spindle speed. Then Z sets off at the spindle angle that puts it on the thread once it is up to speed.
2. **Go on or try again.** This is the last place where X can still back out before the work. If Z is on the thread, within 0.013 mm (0.0005"), the cut goes on. If not, X backs out, Z stops, and the same cut starts again. After 5 tries it waits and [asks what to do](#on-thread-checks).
3. **Keep cutting or abort.** This is checked from point 2 to the end of the thread. If Z gets more than 0.025 mm (0.001") off, X backs out first, with Z still following the spindle. Then Z slows down and the operation ends.

## Workflow

Pictures such as <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> are buttons on the touch screen, as they look in the default layout. Names after ⌨️, such as ⌨️`Enter`, are the same buttons on the keyboard.

### Set up the machine

1. **Set the pitch**, for example `2mm` or `20tpi`. Positive cuts a right-hand thread from right to left. Negative cuts a left-hand thread from left to right.
2. **Set Z 0.** Move the tool to where it will start cutting the thread. Press the Z position <img src="../images/buttons/z-position.png" alt="Z position" title="Z position" height="22" align="top"> / ⌨️`Z` to set the Z value at this point to 0. (On the screen, press the number, not the blue Z, which turns the axis off.)
3. **Set the Z stops.** One goes before Z 0, with room for Z to get up to speed: the [lead-in](#lead-in). The other goes at the end of the thread or past it. Room past the thread, the [gutter](#thread-length-and-gutter), lets Z slow down gently. It can be short, and then Z slows down harder, or 0, and then Z stops hard at the stop. Z never goes past its stops. The tool can be at full depth at both of them, so nothing may be in its way there. See [Lead-in](#lead-in) and [Thread length and gutter](#thread-length-and-gutter) for how much room it needs.
4. **Set the X stops.** One goes at the surface of the work, the other at full depth. Between cuts X [backs out a little further](#x-stops-and-retract) than the surface.

A [tapered thread](#tapered-threads) needs different stops.

### Set workflow parameters

Press the blue mode button <img src="../images/buttons/mode.png" alt="Mode" title="Mode" height="22" align="top">, which shows the current mode, and choose `THREAD`. On the keyboard that is ⌨️`F6`. Then press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` to start, and again to confirm each step:

| Step | What to enter | Details |
|---|---|---|
| Passes | How many cuts it takes to reach full depth. The first one is the deepest, and each one after it takes less. More passes mean lighter cuts. Type a number or use <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` | [Passes](#passes) |
| Spring passes | Extra passes at the end that repeat the full depth without going deeper. The tool and the work bend away a little under load, and these cut what that left behind. Enter the number the same way, `0` for none. It suggests a default, which you can change with `Spring passes` in the Web UI's `Machine Config` | [Passes](#passes) |
| External or internal, and starts | <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` changes between external and internal. <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` changes the number of starts | |
| Cone ratio | How much the thread tapers. For a straight thread confirm `Cone ratio 0.00000?` without typing anything | [Tapered threads](#tapered-threads) |
| Thread length | Type it (`1000` is 1.000 mm or 1.000 inch), or move the carriage to the end of the thread now. This decides what happens at the end of the thread. With a length, Z slows down in the gutter. If you confirm without one, the thread goes on to the end stop and Z stops hard there. Not asked for tapered threads | [Setting the length](#setting-the-length) |
| `Go?` | Turn on the spindle, if it is not already running. The screen then checks the room for that speed. Look at the highest spindle speed, and whether anything is short. Then confirm, which starts the operation | [Max RPM](#max-rpm), [messages](#messages) |

### Cut

The spindle should already be running at the speed for the cut. After you confirm `Go?`, X and Z move to their starting positions right away, and the cutting is automatic. When it is done, the tool moves back to the endstops at the starting position.

**To stop**, press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`. **Z keeps moving until X is out.** See [Stopping](#stopping).

**Air cuts can't be skipped yet** when re-cutting an existing thread with one start, see [Skipping passes](#skipping-passes).

Zero, the stops, pitch and starts can't be changed while it runs, and the handwheels and the joystick do nothing. It shows `Stop the job first`.

If the thread is too tight, or to continue a thread that is already there, see [Fitting a thread / spindle offset](#fitting-a-thread--spindle-offset).

## Details

### The diagram

Both the bar and the line show where Z is, not time.

The proportions are for the example under the diagram. At another speed, pitch or acceleration they are different.

A left-hand thread is the mirror image: it starts at the left and Z moves right. For an internal thread X moves the other way, from the bore into the wall.

### Lead-in

Every cut starts the same way, in the lead-in between the Z start stop and Z 0:

1. **Line up.** With X clear, Z goes back to its start stop and takes up its backlash. X goes in to the depth of this pass.
2. **Wait.** Z waits for a steady spindle speed, and then for the right spindle angle. This is point 1 in the diagram. The controller works out the angle for this start and for the speed that the spindle has now.
3. **Z speeds up** (green). It starts moving and speeds up to the speed of the thread. It sets off a little early, because the thread catches up with it while it speeds up. The two meet when Z is up to speed.
4. **Z/spindle sync** (yellow). Z now has the right speed, and should be on the thread. It can still be a little ahead or behind, for example if the spindle speed changed on the way. It corrects that by moving slightly faster or slower than the thread.
5. **Go on or turn back**, at point 2. If Z isn't on the thread by then, X backs out and the cut starts again, see [on-thread checks](#on-thread-checks).

![If Z is on the thread at the last place to turn back, the cut goes on. If not, X backs out before the work and the cut starts again](../images/thread-start.png)

Point 2 isn't at a fixed place. The controller keeps working out, from where Z is and how fast it goes, whether X could still get out before the work. It decides at the last moment that it can.

#### How much it needs

If the lead-in is short, the last step of the setup shows two numbers, such as `Lead-in 0.71+, best 0.95`:

- **The first one is the least.** It is enough to speed up, to be on the thread for a moment, and to turn back. With less it doesn't cut.
- **Best** has more room for the sync, so that Z is on the thread the first time.

In between, it cuts, but Z may not get onto the thread every time. A cut can then take a few tries. In simulations, firmware without [hardware-timed motion](../../README.md#hardware-timed-motion) needed up to about 1.5 times the least.

These are examples for a 2 mm (0.079") pitch, 1.2 mm (0.047") deep, with the default `Machine Config`. The first row is the diagram.

| Spindle speed | Z speeds up | Sync | Turn back | **Best** | **Least** |
|---|---|---|---|---|---|
| 300 RPM | 0.66 mm (0.026") | 1.19 mm (0.047") | 0.92 mm (0.036") | **2.77 mm (0.109")** | **1.87 mm (0.074")** |
| 150 RPM | 0.09 mm (0.004") | 0.59 mm (0.023") | 0.24 mm (0.009") | **0.92 mm (0.036")** | **0.59 mm (0.023")** |
| 600 RPM | 2.92 mm (0.115") | 2.38 mm (0.094") | 2.95 mm (0.116") | **8.25 mm (0.325")** | **5.81 mm (0.229")** |

The first three add up to the best lead-in. They include 10% of extra spindle speed.

#### What changes it

| Factor | Z speeds up | Sync | Turn back |
|---|---|---|---|
| Faster spindle, larger pitch or more starts | Much longer, about with the square of the speed | Longer | Longer |
| Higher `Acceleration` of Z | Shorter | | Shorter |
| Higher `Start speed` of Z | Shorter | | Shorter |
| Higher `Acceleration` of X | | | Shorter for coarse threads |
| Deeper pass, or more `Backlash` of X | | | Longer for coarse threads |

- Only the speed of Z counts for the first row: pitch × starts × spindle speed. Two starts of 2 mm (0.079") need as much as one of 4 mm (0.157"), or as one of 2 mm at twice the spindle speed.
- To turn back, X has to be out of the work, or Z has to stop before it. At low Z speeds Z stops so soon that X doesn't matter. For coarse threads or many starts X needs longer, and then the deepest passes need the most room.
- `Manual speed` of Z is the limit for how fast it can follow at all.
- An uneven spindle speed doesn't change these numbers, but makes it more likely that Z isn't on the thread at point 2 and tries again.

**If the lead-in is too short,** slow the spindle down first. That helps every part of it. Otherwise move the start stop further from Z 0. Only raise `Acceleration` or `Start speed` if the motors don't lose steps with it.

### On-thread checks

These are points 2 and 3 in the diagram, and the steady speed of point 1.

- Steady means that the speed changes by no more than about 2.5% within a turn. Some lathes never get there, so after 3 seconds Z sets off anyway. Points 2 and 3 still protect the thread.
- At point 2, Z has to have been on the thread for a moment, 10 ms, so that crossing it doesn't count.
- After 5 missed starts Z waits at the start stop with X clear. It shows `Lower RPM, add lead-in, or Go to retry`, or `Missed the start 5 times. Go to retry` if the lead-in is long enough. Press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` to try the same cut again, 5 more times. A slower spindle is used right away. For more lead-in, press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`, move the start stop, and start again.
- If the spindle speed jumps after point 2 and Z loses the thread before Z 0, X may not be out in time.
- Both limits are wider if the encoder or the steps of Z are too coarse for them.

### Turning the spindle by hand

Below 30 RPM points 2 and 3 are not checked, so that the spindle can be turned by hand, with pauses. For example, to [pick up an existing thread](#picking-up-a-thread).

- If the spindle turns backwards during a cut, Z goes back along the thread with it, as far as where it set off, and forwards again.
- If the spindle gets faster than 30 RPM during a cut, the checks start. If the tool isn't at the thread yet, the cut starts again.

### Max RPM

The last step of the setup shows a speed, such as `Max 2198 RPM`. **This is only what Z can do, not a speed to cut at.** It is the highest spindle speed at which Z can keep up with the thread, with 10% in hand, and the lead-in is at least the [least](#how-much-it-needs). At that speed a cut can take a few tries. The controller doesn't know what your spindle, chuck, tool and material can take.

For a fine thread the number can be surprisingly high, because Z hardly moves in a turn. With the default `Machine Config` and a lead-in of 10 mm (0.394"), 32 TPI (0.79 mm) shows about 2200 RPM. For a coarse thread or many starts it can be the real limit.

### Setting the length

The length is measured from Z 0. When setup asks for it, there are three ways to answer:

- **Type it.** `1000` is 1.000 mm or 1.000 inch.
- **Move the carriage to the end of the thread.** The screen then shows the length, such as `Thread length 0.500 in? Press ON`. Back X out first if the work is in the way.
- **Confirm without a length.** The thread then goes on to the Z end stop. The screen shows `Thread from Z 0 to stop? Or type length`.

**The carriage has to be somewhere else when the question appears.** The controller compares where the carriage was then with where it is when you confirm. If it was already at the end of the thread, or comes back to exactly the same place, that counts as not moved. The thread then goes on to the end stop, and Z stops hard there. Check the screen before you confirm: if it still says `Thread from Z 0 to stop?`, type the length instead.

### Thread length and gutter

The thread can end in a gutter, right at the Z end stop, or anywhere in between:

![Three ways for a cut to end: enough gutter, a short gutter, and a hard stop](../images/thread-end.png)

| End of the thread | Z | X |
|---|---|---|
| Length set, enough gutter | Slows down at its `Acceleration` setting | Backs out from the end of the thread. This is the diagram |
| Length set, short gutter | Slows down harder, the shorter the gutter is | Backs out from the end of the thread, and can still be backing out when Z stops. In a gutter it is clear of the work by then, so this has no effect on the thread |
| No gutter, or no length set | Follows the spindle up to the end stop and stops hard there | Backs out after Z has stopped |

**A gutter is easier on the lathe.** With a hard stop at a high speed the motor of Z can lose steps. At or below its `Start speed` Z can stop at once anyway.

**If Z stops before X is out**, the thread itself is not affected: X only starts to back out after the end of the thread. In a gutter that is cut down to the depth of the thread, like the one in the diagrams, the tool touches nothing. If the gutter is shallower, the tool cuts a ring where Z stops. X usually takes longer to back out than Z takes to slow down, so this can happen even when the controller doesn't say that the gutter is short. In the example of the diagram it asks for 0.92 mm (0.036"), but the tool is only back at the surface 1.36 mm (0.054") after the end of the thread, and fully backed out after 2.08 mm (0.082"). The gutter in the diagram is long enough for X to get out first.

Z never goes past its stops. If there is too little room at either end:

| What is short | What happens |
|---|---|
| Gutter | It still cuts. Z slows down harder, or stops hard, as above |
| Lead-in, less than the best | It still cuts, but may take a few tries, see [how much it needs](#how-much-it-needs) |
| Lead-in, less than the least for this spindle speed | It doesn't cut. It shows `Slow the spindle down` and waits |
| Lead-in, for any speed | Setup refuses with `Not enough room before the thread` |

The room needed grows with the spindle speed, the pitch and the number of starts. A slower spindle always needs less.

### X stops and retract

Between cuts X backs out past the surface by `Safe retract distance` in the Web UI, 0.5 mm (0.020") unless changed. In a bore, make sure that the back of the tool doesn't touch the other side.

### Passes

The first passes are deeper than the last ones, because the cut gets wider as the tool goes in. With 4 passes, the depths are about 44%, 75%, 94% and 100%. The first pass is the heaviest cut, so choose the number of passes for that one:

| Passes | First pass, part of the full depth | With a 1.2 mm (0.047") deep thread |
|---|---|---|
| 4 | 44% | 0.53 mm (0.021") |
| 6 | 31% | 0.37 mm (0.014") |
| 10 | 19% | 0.23 mm (0.009") |
| 15 | 13% | 0.15 mm (0.006") |
| 20 | 10% | 0.12 mm (0.005") |

These are depths of X, measured on the radius.

Spring passes come after those and repeat the full depth, to cut what the tool and the work sprang away. The default is `Spring passes` in the Web UI's `Machine Config`, `0` unless changed. TURN, FACE, THREAD and DIAMOND all use it.

**Several starts.** A pass is then one cut for each start, all at the same depth, before X goes deeper.

**Infeed angle.** Straight in, both edges of the tool cut. With an angle, the leading edge does most of the work:

![Cross-section of a groove cut in 4 passes, straight in and with an infeed angle](../images/thread-passes.png)

With `Thread infeed angle` in the Web UI's `Machine Config`, each pass also moves the tool a little further along Z. The last pass is where it would be without the angle, so the size and position of the thread don't change. Use a little less than half the angle of the tool, such as 29 degrees for a 60 degree tool or 19 for 40 degrees. `0` feeds straight in. Don't change it in the middle of a thread.

### Skipping passes

Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` during the operation works differently from TURN and FACE, where X goes to the depth of the next pass at once:

| Thread | What Go does |
|---|---|
| Straight, one start | Nothing. All passes are cut |
| Straight, several starts | Finishes the current cut and leaves out the other starts at this depth. Then X goes to the depth of the next pass, beginning with the first start |
| Tapered | X goes to the depth of the next pass at once, in the middle of the cut |
| Straight, waiting after 5 missed starts | Tries the same cut again |

**Re-cutting an existing thread with one start.** The first passes can be air cuts. Until Go can skip them, the way around it is to move the X start stop closer to full depth, so that the first pass is deeper. That has side effects:

- The depths of all passes change, because they are divided between the two X stops.
- X backs out from the new stop, not from the surface of the work. If it no longer clears the old thread, the tool hits it on the way back. Move the stop in by less than `Safe retract distance`, or raise that setting as well.
- Set both back for the next thread.

### Stopping

![Stop pressed once backs X out first. Stop pressed twice stops both axes at once](../images/thread-stop.png)

**After pressing Stop, Z keeps moving until X is out.** Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc` during a cut backs X out first, with Z still on the thread. Then Z slows down, at the latest at its stop. This saves the thread and the tool.

**To stop both axes at once**, press Stop again. On the touch screen, wait at least a second before the second press: quicker presses are taken for a held button and don't count. That leaves X where it is, which can be in the work. The manual move buttons, changing the mode, and switching the X or Z motor off also stop both at once.

Don't rely on either in an emergency. Keep a physical switch within reach that cuts the power to the motors.

### Tapered threads

Enter the cone ratio during setup, calculated [as for CONE](../../README.md#cone). After typing it, <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` changes its sign:

- **Positive:** an external thread gets thicker towards the chuck, an internal one gets narrower.
- **Negative:** the other way around, for example for a pipe thread in the middle of a part that is cut off later.

![Path of the tool and the stops for a positive and a negative cone ratio](../images/thread-taper.png)

Setting the X stops:

- The one for full depth is the depth at the deepest end of the slope.
- The one where the operation starts has to be clear of the work at the other end.
- If the tool gets deeper along the cut, the two have to be further apart than the taper is high. Otherwise `X stops too close` is shown.

**With a negative ratio, make a gutter at the end of the thread**, at least as deep as full depth, and put the Z end stop in it. The tool is deepest there, and Z stops hard before X backs out. Without a gutter the tool stops in the work at full depth and cuts a ring there. For an internal thread the gutter is a groove in the bore.

**Tapered threads work differently from straight ones:**

- They go from one Z stop to the other, not from Z 0, and have no length.
- X is fully in before Z sets off, and Z stops hard at the end.
- Nothing checks that Z is on the thread. Leave enough lead-in, and keep the spindle slow enough for Z to follow.
- Stop stops both axes at once, with X still in the work.
- Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` during a cut moves X to the depth of the next pass at once, in the middle of the cut.
- The infeed angle isn't used.
- Zero and the stops are not locked while it runs. If you move a stop, it is used at once, also in the middle of a cut. Stop first instead.

### Fitting a thread / spindle offset

`Thread offset` in the Web UI cuts the next threads a little to the side. It has two uses:

- **Fitting a thread** that is too tight. The groove gets wider without cutting deeper, because one side of it is cut away.
- **[Picking up a thread](#picking-up-a-thread)** that is already there, for example to repair it or after the part was taken out of the chuck.

![The groove gets wider, the path of the tool stays the same, and Z sets off at another spindle angle](../images/thread-offset.png)

To fit a thread:

1. Stop the operation. In the Web UI, open `Thread offset` under `Stops and Axes`.
2. Enter a small distance, for example 0.05 mm (0.002"), and press `Set`. Positive cuts away the side towards the spindle, negative the other side.
3. Cut the same thread again, and try the fit. If it is still too tight, enter a larger offset. It counts from the original groove, not from the last offset.
4. **Set it back to 0 for the next part.** It is saved, also when the controller is switched off.

**For a flat bottom, don't move further than the width of the tool's tip in one step.** With a larger step, a ridge is left between the two cuts at the bottom of the groove. To widen it more, go in several steps, and cut the thread at each one. For example, with a tip of 0.25 mm (0.010"), use offsets of 0.2, 0.4 and 0.6 mm (0.008", 0.016" and 0.024"). A tool with a sharp point always leaves a small ridge.

**You enter a distance along Z, but it changes the spindle angle at which Z sets off.** The controller converts it: offset ÷ lead × 360°, where the lead is pitch × starts. In the diagram, 0.25 mm (0.010") for a 2 mm (0.079") pitch is 45°. Z 0, the stops, the thread length and the path of the tool don't change, however large the offset is. So it never needs more room, and the cut starts and ends at the same places.

The offset has to be less than the pitch. That is enough to reach every position on a thread.

#### Picking up a thread

The offset can also line up the tool with a thread that is already there:

1. Set the same pitch and number of starts as the thread, and Z 0 and the Z stops as usual. Set both X stops so that the tool stays clear of the work, a little above the thread.
2. Start the operation, and [turn the spindle by hand](#turning-the-spindle-by-hand) until the tool is above the thread. Z follows the spindle. End with a forward turn, so that the backlash of Z is taken up.
3. Measure how far the tool is from the middle of the groove, along Z. Then press Stop.
4. Enter that distance as the `Thread offset`: positive if the groove is closer to the spindle than the tool, negative if it is further away. If an offset was set already, add the two.
5. Start again to check it, and repeat until the tool is in the middle of the groove.
6. Set the X stops for the real depth, and cut the thread.

If your lathe has a compound, you can line up the tool with that instead of the offset.

### Messages

| Message | Meaning |
|---|---|
| `Set all stops` | A Z or X stop is missing |
| `Z 0 is past a Z stop` | The start of the thread has to be between the Z stops |
| `Thread end must be past Z 0` | The tool, or the length, is on the wrong side of the start |
| `Thread end is past a Z stop` | The thread is too long for the stops |
| `Pitch is too large` | Z can't follow a lead this long at any speed |
| `Not enough room before the thread` | Move the start stop further from Z 0 |
| `Hard stop at end` | No length was set |
| `Gutter 0.24, needs 0.59` | Z has to slow down faster than its acceleration setting |
| `Lead-in 0.71+, best 0.95` | The least and the best lead-in. The start stop is closer than the best, so a cut can take a few tries. `best` is left out if the line is too long |
| `Waiting for spindle` | The spindle isn't turning forward yet |
| `Waiting for a steady speed` | Point 1 in the diagram |
| `Slow the spindle down` | Too fast for the lead-in, or for Z |
| `Missed the start, trying again` | Point 2. X backed out before the work |
| `Lower RPM, add lead-in, or Go to retry` | 5 missed starts, and the lead-in is shorter than the best. It waits for Go or Stop |
| `Missed the start 5 times. Go to retry` | The same, but the lead-in is long enough. The spindle speed may be uneven |
| `Not on the thread in time` | A missed start from which X could not back out before the work. The operation has ended |
| `Lost the thread` | Point 3. The operation has ended |
| `Stop the job first` | Zero, stops, pitch and starts can't be changed while it runs, and the handwheels and the joystick do nothing |

Distances are in mm or inches. `Gutter` and `Lead-in` are for the speed the spindle turns at, and take turns if both are short.

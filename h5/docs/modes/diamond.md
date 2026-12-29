# DIAMOND: diamond threading

Cuts a right-hand and a left-hand thread over each other, which leaves diamonds. It works for any pitch and number of starts, external or internal. The spindle keeps turning one way: one hand is cut on the way there, the other on the way back.

**It uses the same cuts and checks as [THREAD](thread.md).** The tool only goes into the work if Z is on the thread, every pass follows the same grooves, and X backs out first if something goes wrong. This page explains what is different.

![Two cuts, one to the left and one to the right, with the behavior of Z and the path of the tool for each](../images/diamond.png)

These are the two cuts of one start, with a positive pitch. The first one is read from right to left, the second one from left to right. The bars show the behavior of Z. The lines below the work are the path of the tool, where up is into the work.

The numbered points are the same for both cuts, and explained [for THREAD](thread.md#on-thread-checks):

1. **Set off** at the right spindle angle.
2. **Go on or try again.** The last place where X can still back out before the work.
3. **Keep cutting or abort.**

## Workflow

Pictures such as <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> are buttons on the touch screen, as they look in the default layout. Names after ⌨️, such as ⌨️`Enter`, are the same buttons on the keyboard.

**Use a tool that can cut both ways,** with clearance on both sides.

### Set up the machine

1. **Set the pitch** of one start. Positive cuts the right-hand thread first, from right to left. Negative cuts the left-hand thread first, from left to right.
2. **Set Z 0.** Move the tool to where the first thread will start. Press the Z position <img src="../images/buttons/z-position.png" alt="Z position" title="Z position" height="22" align="top"> / ⌨️`Z` to set the Z value at this point to 0. (On the screen, press the number, not the blue Z, which turns the axis off.)
3. **Set the Z stops**, one before Z 0 and one past the other end of the thread. **Both ends need room**, because Z has to speed up and slow down at each of them. The tool is at full depth at both stops, so make a gutter where there is material, and keep it clear of a tailstock or center. See [Room at both ends](#room-at-both-ends).
4. **Set the X stops.** One goes at the surface of the work, the other at full depth. Between cuts X [backs out a little further](thread.md#x-stops-and-retract) than the surface.

### Set workflow parameters

Press the blue mode button <img src="../images/buttons/mode.png" alt="Mode" title="Mode" height="22" align="top">, which shows the current mode, and choose `DIAMOND`. No key on the keyboard is assigned to it at first. ⌨️`F11` goes through all modes, or assign a key to `Mode diamond` in the Web UI. Then press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` to start, and again to confirm each step:

| Step | What to enter | Details |
|---|---|---|
| Passes | How many depths it takes to reach full depth. The first one is the deepest. Both hands are cut at every depth. Type a number or use <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` | [Order of the cuts](#order-of-the-cuts), [passes](thread.md#passes) |
| Spring passes | Extra passes at the end that repeat the full depth without going deeper, to cut what the tool and the work left when they bent away. Enter the number the same way, `0` for none. It suggests a default, which you can change with `Spring passes` in the Web UI's `Machine Config` | [Passes](thread.md#passes) |
| External or internal, and starts | <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` changes between external and internal. <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` changes the number of starts. Both hands get this many | [Starts and lead](#starts-and-lead) |
| Thread length | Type it (`1000` is 1.000 mm or 1.000 inch), or move the carriage to the end of the thread. It always needs one | [Setting the length](#setting-the-length) |
| `Go?` | Turn on the spindle, if it is not already running. The screen then checks the room for that speed. Look at the highest spindle speed, and whether the lead-in is short. Then confirm, which starts the operation | [Max RPM](thread.md#max-rpm), [messages](#messages) |

### Cut

The spindle should already be running at the speed for the cut. After you confirm `Go?`, X and Z move to their starting positions right away, and the cutting is automatic. When it is done, the tool moves back to the endstops at the starting position.

**To stop**, press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`. **Z keeps moving until X is out.** This works [as in THREAD](thread.md#stopping), whichever way Z moves.

Zero, the stops, pitch and starts can't be changed while it runs, and the handwheels and the joystick do nothing. It shows `Stop the job first`.

## Details

### Order of the cuts

![In every pass, each start is cut right-hand and then left-hand. When all starts are cut, X goes deeper](../images/diamond-order.png)

A cut is one trip of the tool along the thread. The number of cuts is passes × starts × 2. For example, 10 passes with 2 starts are 40 cuts.

**Skipping starts.** Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` during the operation leaves out the other starts at this depth. Both hands of the current start are finished first. With one start it does nothing, so [air cuts can't be skipped yet](thread.md#skipping-passes).

### Starts and lead

Z moves by the lead for every turn of the spindle: pitch × starts. Few starts give flat, wide diamonds. More starts make the grooves steeper, and the diamonds longer.

The lead also decides how fast Z has to go. The example in the diagram, 4 starts of 2 mm (0.079") at 75 RPM, needs as much room as one start of 2 mm at 300 RPM.

The number of starts goes back to 1 when you change to another mode.

### Room at both ends

Each cut speeds up at one end and slows down at the other, and the next one does the same the other way. So both ends need the full [lead-in](thread.md#lead-in), and the shorter one counts.

- THREAD can stop hard or slow down harder in a short gutter. **DIAMOND can't**: Z has to be able to slow down at its `Acceleration` setting at both ends.
- `Lead-in 0.71+, best 0.95` means the same [as in THREAD](thread.md#how-much-it-needs), but for both ends. It cuts with anything from the first number up. With less than the best, a cut can take a few tries.
- For the example in the diagram, the best is 2.77 mm (0.109") and the least 1.87 mm (0.074") at each end.

Once X is out after a cut, Z can leave the thread. It slows down and goes the rest of the way to the stop at its `Manual speed`, if that is faster than following the spindle there. This saves time with a lot of room and a slow spindle.

After 5 missed starts it waits with X clear, at the end where that cut starts, and [asks what to do](thread.md#on-thread-checks).

### Setting the length

The length is measured from Z 0. The screen shows it, such as `Thread length 0.500 in? Press ON`.

- **Type it.** `1000` is 1.000 mm or 1.000 inch.
- **Or move the carriage to the end of the thread**, and confirm. Unlike in THREAD, it doesn't matter if the carriage was already there when the question appeared.

`Move tool to thread end, or type length` means that the carriage is at Z 0 or on the wrong side of it.

### What is different from THREAD

- It always needs a length, and doesn't cut tapered threads.
- [Thread offset](thread.md#fitting-a-thread--spindle-offset) moves both hands the same way along Z. It can widen the grooves of both, but not move one hand against the other.
- With a [`Thread infeed angle`](thread.md#passes), the leading edge does most of the cutting for each hand. That is one side of the tool for the right-hand thread, and the other side for the left-hand thread. So it needs a tool with the same angle on both sides.

### Messages

The messages are the same [as in THREAD](thread.md#messages), except for these:

| Message | Meaning |
|---|---|
| `Not enough room past the thread` | At one of the ends there is too little room at any speed. Move the Z stops further away from the thread |
| `Slow the spindle down` | Too fast for the room at one of the ends, or for Z |
| `Move tool to thread end, or type length` | The carriage isn't past Z 0 |

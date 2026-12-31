# DIAMOND: diamond threading

Cuts a right-hand and a left-hand thread over each other, which leaves a diamond pattern. It works for any pitch and number of starts, external or internal. It can also [cut a knurl](#cutting-a-knurl).

The spindle always turns the same way. The tool cuts one hand on the way there and the other on the way back.

**It uses the same cuts and checks as [THREAD](thread.md).** The tool enters the work only when Z is on the thread, every pass follows the same grooves, and X backs out first if something goes wrong. This page explains what is different.

![Two cuts, one to the left and one to the right, with the behavior of Z and the path of the tool for each](../images/diamond.png)

The diagram shows the two cuts of one start, with a positive pitch. Read the first cut from right to left and the second from left to right. The bars show the behavior of Z. The lines below the work show the path of the tool, where up is into the work.

The numbered points are the same for both cuts, and work [as in THREAD](thread.md#on-thread-checks):

1. **Set off** at the right spindle angle.
2. **Go on or try again.** This is the last chance for X to back out before the tool reaches the work.
3. **Keep cutting or abort.**

## Workflow

Pictures such as <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> are touch screen buttons in the default layout. Names after ⌨️, such as ⌨️`Enter`, are the same buttons on the keyboard.

**Use a tool that can cut both ways,** with clearance on both sides. Steeper grooves need more clearance.

### Set up the machine

1. **Set the pitch** of one start. Positive cuts the right-hand thread first, from right to left. Negative cuts the left-hand thread first, from left to right.
2. **Set Z 0.** Move the tool to where the first thread will start, with the NanoELS controls (<img src="../images/buttons/up.png" alt="Up" title="Up" height="22" align="top"> <img src="../images/buttons/down.png" alt="Down" title="Down" height="22" align="top"> / ⌨️`Up`/`Down` for X, <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` for Z, the joystick or the electronic handwheels). Press the Z position <img src="../images/buttons/z-position.png" alt="Z position" title="Z position" height="22" align="top"> / ⌨️`Z` to set Z to 0 there. (On the screen, press the number, not the blue Z, which turns the axis off.)
3. **Set the Z stops**, one before Z 0 and one past the other end of the thread. **Leave room at both ends**, because Z speeds up and slows down at each of them. The tool is at full depth at both stops, so cut a gutter where there is material, and keep the tool clear of a tailstock or center. See [Room at both ends](#room-at-both-ends).
4. **Set the X stops**, one at the surface of the work and the other at full depth. Between cuts X [backs out a little further](thread.md#x-stops-and-retract) than the surface.

### Set workflow parameters

Press the blue mode button <img src="../images/buttons/mode.png" alt="Mode" title="Mode" height="22" align="top">, which shows the current mode, and choose `DIAMOND`. The keyboard has no key for it by default. Use ⌨️`F11` to go through all modes, or assign a key to `Mode diamond` in the Web UI. Then press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` to start, and again to confirm each step:

| Step | What to enter | Details |
|---|---|---|
| Passes | The number of passes to reach full depth. The first pass is the deepest. Each pass cuts both hands. Type a number or use <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` | [Order of the cuts](#order-of-the-cuts), [passes](thread.md#passes) |
| Spring passes | Extra passes at full depth, which remove what was left when the tool and the work bent under load. Enter `0` for none. The suggested number is the default, which you can change with `Spring passes` in the Web UI's `Machine Config` | [Passes](thread.md#passes) |
| External or internal, and starts | <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` changes between external and internal. <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-` changes the number of starts, which is the same for both hands | [Size of the diamonds](#size-of-the-diamonds) |
| Thread length | Type it (`1000` is 1.000 mm or 1.000 inch), or move the carriage to the end of the thread. A length is required | [Setting the length](#setting-the-length) |
| `Go?` | Turn on the spindle, if it is not already running. The screen shows the highest spindle speed, and a message if the lead-in is short at the current speed. Confirm to start the operation | [Max RPM](thread.md#max-rpm), [messages](#messages) |

### Cut

The spindle should already be running at the speed for the cut. After you confirm `Go?`, X and Z move to their starting positions right away, and the cutting is automatic. When it is done, the tool moves back to the endstops at the starting position.

**To stop**, press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`. **Z keeps moving until X is out**, [as in THREAD](thread.md#stopping).

While it runs, zero, the stops, pitch and starts are locked, and so are the electronic handwheels and the joystick. Trying to change them shows `Stop the job first`.

## Details

### Order of the cuts

![In every pass, each start is cut right-hand and then left-hand. When all starts are cut, X goes deeper](../images/diamond-order.png)

A cut is one trip of the tool along the thread. The number of cuts is passes × starts × 2. For example, 10 passes with 2 starts take 40 cuts.

**Skipping starts.** Press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter` during the operation to skip the remaining starts of this pass. The controller first finishes both hands of the current start. With one start Go does nothing, so [air cuts can't be skipped yet](thread.md#skipping-passes).

### Size of the diamonds

![The surface of the work unrolled, with 2, 4 and 8 starts. The diamonds have the same length along Z, but get smaller around the work](../images/diamond-shape.png)

- **Along the work**, a diamond is as long as the pitch.
- **Around the work**, it measures the circumference ÷ starts.

So with the same pitch, few starts make narrow diamonds that stretch around the work. More starts make them shorter in that direction, so they look wider along the work.

The controller only uses the pitch and the starts. The diameter doesn't change how the threads are cut, only how tall the diamonds look.

**More starts or a larger pitch also make Z move faster.** Z moves pitch × starts for every turn of the spindle. The example in the diagram at the top, 4 starts of 2 mm (0.079") at 75 RPM, needs as much room as one start of 2 mm at 300 RPM.

The number of starts goes back to 1 when you change to another mode.

### Cutting a knurl

DIAMOND can cut a diamond knurl with a threading tool. It is slower than a knurling tool, but it doesn't press on the work, and the pattern meets around the work at any diameter.

1. **Set the pitch.** This is the length of each diamond along the work.
2. **Set the number of starts.** This is the number of diamonds around the work.
3. **Use a slow spindle.** Z moves pitch × starts for every turn, and a knurl has many starts. The last step of the setup shows the highest speed.

For example, with a pitch of 1.5 mm (0.059") and 25 starts, Z moves 37.5 mm (1.476") per turn. With the default `Machine Config`, Z can follow that up to 46 RPM. At 35 RPM and 0.55 mm (0.022") deep, the best room at each end is 8.5 mm (0.34"). With 6 passes that takes 300 cuts.

**Any number of starts works.** It depends on the pattern you want:

- **Fewer starts** make taller diamonds. They also take fewer cuts, need less room, and allow a faster spindle.
- **More starts** make flatter diamonds.
- **For diamonds about as tall as they are long**, divide the circumference of the work by the pitch. A 12 mm (0.472") part measures 37.7 mm (1.484") around, so a pitch of 1.5 mm needs about 25 starts.

**The depth decides how pointed the diamonds are.** A shallow cut leaves flat tops. A deeper one makes the grooves wider, until the diamonds come to a point. A larger pitch needs more depth for that. Going deeper still makes the diamonds lower. Try it on scrap first.

**Below 30 RPM the controller doesn't check that Z is on the thread**, see [turning the spindle by hand](thread.md#turning-the-spindle-by-hand). If the highest speed is lower than that, use a smaller pitch or fewer starts.

### Room at both ends

Z speeds up at one end and slows down at the other, and then does the same in the other direction. Both ends therefore need the full [lead-in](thread.md#lead-in). The shorter one limits the entire operation.

- **DIAMOND can't use a short gutter or a hard stop**, unlike THREAD. Both ends need enough room for Z to slow down at its `Acceleration` setting.
- `Lead-in 0.71+, best 0.95` shows the least and the best room, [as in THREAD](thread.md#how-much-it-needs), but for both ends. With less than the best, a cut can take a few tries before it reaches the cutting point in sync.
- For the example in the diagram, the best is 2.77 mm (0.109") and the least 1.87 mm (0.074") at each end.

Once Z is past the thread, it moves rapidly to the next start point.

If a cut misses its start 5 times, X backs out and Z waits at that start point. The screen then [asks what to do](thread.md#on-thread-checks).

### Setting the length

The length is measured from Z 0. The screen shows it, such as `Thread length 0.500 in? Press ON`.

- **Type it.** `1000` is 1.000 mm or 1.000 inch.
- **Or move the carriage to the end of the thread** with the NanoELS controls, and confirm. If it is already there, you can confirm right away, unlike in THREAD.

`Move tool to thread end, or type length` means that the carriage is at Z 0 or on the wrong side of it.

### What is different from THREAD

- It always needs a length, and doesn't cut tapered threads.
- [Thread offset](thread.md#fitting-a-thread--spindle-offset) moves the whole diamond pattern along Z. If you cut again with an offset, the grooves of both hands get wider and the diamonds get smaller. You can't widen or move the grooves of only one hand.
- With a [`Thread infeed angle`](thread.md#passes), one side of the tool does most of the cutting for the right-hand thread, and the other side for the left-hand thread. Use a tool with the same angle on both sides.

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
| `Not enough room past the thread` | One of the ends is too short at any speed. Move that Z stop further from the thread |
| `Move tool to thread end, or type length` | The carriage isn't past Z 0 |
| `Lead-in 0.71+, best 0.95` | The least and the best room at each end. One of the ends has less than the best, so a cut can take a few tries. `best` is left out if the line is too long |
| `Waiting for spindle` | The spindle isn't turning forward yet |
| `Waiting for a steady speed` | Point 1 in the diagram |
| `Slow the spindle down` | The spindle is too fast for the room at one of the ends, or for Z |
| `Missed the start, trying again` | Point 2. X backed out before the work |
| `Lower RPM, add lead-in, or Go to retry` | A cut missed its start 5 times, and the lead-in is shorter than the best. The controller waits for Go or Stop |
| `Missed the start 5 times. Go to retry` | The same, but the lead-in is long enough. The spindle speed may be uneven |
| `Not on the thread in time` | Z missed the start, and X could not back out before the work. The operation has ended |
| `Lost the thread` | Point 3. The operation has ended |
| `Stop the job first` | Zero, the stops, pitch, starts, the electronic handwheels and the joystick are locked while it runs |

Distances are in mm or inches. `Lead-in` is calculated for the current spindle speed.

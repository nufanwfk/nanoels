# GCODE: run a program

Runs a G-code program that is saved in the controller. X and Z move along the lines and arcs of the program, and can cut threads in sync with the spindle.

![On the left the directions and the zero point on the work, on the right the path of the example program](../images/gcode.png)

> **The only coordinates that a program uses are the X and Z positions on the NanoELS screen when it starts.** `X0 Z0` in the program is the X 0 and Z 0 that you set, and nothing else. The controller doesn't know where the work, the chuck or the tip of the tool is. Check both positions before every start, and set X 0 and Z 0 again after you change the tool or the work.

The diagram shows how the program sees the work. Up is into the work.

- **Positive Z is towards the spindle.** With Z 0 at the free end, positions on the work are positive.
- **Positive X is towards the center.** With X 0 at the center, positions on the work are negative.
- **X is measured on the radius.** The surface of work with a diameter of 20 mm (0.787") is at `X-10`.

Many other CNC lathes count the other way, with positive Z away from the spindle and positive X away from the center. See [Programs for other lathes](#programs-for-other-lathes).

The example takes 1 mm (0.039") off the radius over a length of 15 mm (0.591"). The numbers are the same as in the diagram:

```gcode
G21 G90          ; mm, positions from zero
G0 X-11 Z-2 F120 ; 1 go to the start                    120 mm/min
X-9              ; 2 X goes to the depth of the cut     120 mm/min (inherited)
G1 Z15 F60       ; 3 cut towards the spindle            60 mm/min
X-11             ; 4 cut the shoulder and move out      60 mm/min (inherited)
G0 Z-2 F120      ; 5 go back                            120 mm/min
M30              ; end
```

The last column is the feed: 120 mm (4.72") or 60 mm (2.36") per minute. A line without an `F` inherits the last one.

**`G0` and `G1` do the same thing.** On many other machines `G0` moves at full speed, but here both use the last feed, `F`. Set a higher `F` for moves in the air, and set it back before the cut. See [Feed](#feed).

## Workflow

Pictures such as <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> are touch screen buttons in the default layout. Names after ⌨️, such as ⌨️`Enter`, are the same buttons on the keyboard.

### Save the program

1. **Get a program.** Write it yourself, or make it from a drawing or an STL model with [LatheCode](https://kachurovskiy.com/lathecode/).
2. **Open the Web UI** in a browser, and go to the `GCode` tab.
3. **Enter a name** with at least 2 characters, paste the program and click `Save`.

The program stays in the controller when the power is off. A program with the same name is replaced. You can also [upload a file with curl](#upload-a-file-with-curl).

### Set up the machine

1. **Set X 0 at the center of the work.** Make a light cut, leave X where it is and measure the diameter. Type it on the numpad, then press ⌨️`O` or 🖥️`bX`.
2. **Set Z 0** where the program expects it, usually at the free end. Touch the end with the tool and press <img src="../images/buttons/z-position.png" alt="Z position" title="Z position" height="22" align="top"> / ⌨️`Z`.
3. **Set the Z and X stops** at places that the tool should never pass. This is optional, but then the program is [checked against them](#check-before-the-start).
4. **Move the tool away from the work** with the NanoELS controls (<img src="../images/buttons/up.png" alt="Up" title="Up" height="22" align="top"> <img src="../images/buttons/down.png" alt="Down" title="Down" height="22" align="top"> / ⌨️`Up`/`Down` for X, <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` for Z, the joystick or the electronic handwheels). The first move is a straight line from here, so nothing can be in its way.

Don't use the lathe's own handles or the compound after this. The controller doesn't see those moves.

### Choose the program

1. **Select GCODE** with <img src="../images/buttons/mode.png" alt="Mode" title="Mode" height="22" align="top"> or ⌨️`F9`.
2. **Press Go** <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter`. The screen shows the name of a program.
3. **Choose the program** with <img src="../images/buttons/up.png" alt="Up" title="Up" height="22" align="top"> <img src="../images/buttons/down.png" alt="Down" title="Down" height="22" align="top"> / ⌨️`Up`/`Down`, and press Go. **Don't press <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> here.** It deletes the program that is shown, and doesn't ask first.

### Cut

1. **Start the spindle.** The screen changes from `Turn on the spindle!` to `Spindle on. Go?`.
2. **Check X and Z on the screen.** They have to match where the tool really is, because the program [only knows these positions](#zero-and-positions).
3. **Press Go.** Before anything moves, the controller [checks the whole program](#check-before-the-start):
   - **If it finds an error**, such as a command that it doesn't know, the program doesn't start. The screen shows the line and the reason, such as `Line 12: unsupported command G76`. Correct the program and save it again.
   - **If a move goes past a stop**, the screen asks, for example `Z 1.250 past stop, OK?`. Press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`, or press Go again to run it anyway.
   - **Otherwise** it starts right away.
4. **Wait for the end.** The screen shows the command that is running. At the end it turns off by itself, with the tool where the program left it.

**Try a new program in the air first**, with X 0 set further away from the work than it really is. The spindle has to turn for this too.

## Details

### Zero and positions

The program has no zero of its own, and nothing in it can move the zero:

- **With `G90`**, the normal way, `X-9` moves to the place where the screen shows X as -9 mm.
- **With `G91`**, distances count from where the tool is, so the program begins at its position at the start.
- **`G54` changes nothing.** There are no other work offsets, and no tool offsets: `T` is ignored.
- **The stops aren't a zero.** They are only used for the [check before the start](#check-before-the-start).

If the positions on the screen are wrong, the whole path is in the wrong place by the same distance. This happens after a move with the lathe's own handles or the compound, which the controller doesn't see.

### Check before the start

The controller reads the whole program before anything moves.

- **A command that it doesn't know**, or an arc that can't be right, gives a message such as `Line 12: unsupported command G76`. The program doesn't start. `Remove comments before saving` also removes empty lines, so count the lines in the saved program.
- **A move past a stop** gives the question `Z 1.250 past stop, OK?`, with the largest distance.

The stops only matter for this question. **While the program runs, they don't stop the axes.** The check also can't see the work, the chuck or the tailstock.

### While it runs

Only Stop works. The arrow buttons, the joystick, the electronic handwheels and the pitch do nothing, so the feed can't be changed.

**The axes wait while the spindle turns slower than 30 RPM**, and continue when it is faster again. This is also true for moves in the air. The controller doesn't start or stop the spindle.

### Feed

`F` is the feed along the path in mm per minute, or inches per minute after `G20`. It doesn't follow the spindle: if the spindle slows down, the axes keep their speed and the chip gets thicker. For a feed per turn, multiply it by the spindle speed: 0.12 mm (0.005") at 500 RPM is `F60`.

- Without an `F`, the feed is 120 mm (4.72") per minute.
- An axis never moves faster than its `Manual speed`. A higher `F` slows the whole move down to that.
- An `F` applies to all moves after it, `G0` too.

**Moves join without a stop.** At a corner the tool slows down as far as the `Start speed` and `Acceleration` of the axes need. If an axis with a `Backlash` setting turns around, both axes stop for a moment to take it up.

### Arcs

![G2 turns counterclockwise and G3 clockwise, seen from above with the spindle on the left](../images/gcode-arcs.png)

`G2` and `G3` cut a part of a circle to the X and Z of the line. Seen from above, with the spindle on the left, `G3` turns clockwise and `G2` counterclockwise. Many manuals say it the other way around, because they look from the other side.

Give the center or the radius:

- **`I` and `K`** are the distances from the start of the arc to its center, `I` along X and `K` along Z. For example, `G3 X-10 Z10 K10` from `X0 Z0` cuts a half sphere with a radius of 10 mm (0.394") at the free end. Its center is 10 mm further towards the spindle than the start.
- **`R`** is the radius, such as `G3 X-10 Z10 R10` for the same half sphere. A negative `R` takes the longer way around.

**It is always a part of a circle, also when X and Z move by different distances.** They don't set the shape, only where on the circle the arc ends. Equal distances often make a quarter of a circle, as in the half sphere above. With different distances the arc is shorter or longer than that, or its center is somewhere else. For example, `G3 X-6 Z2 K10` from `X0 Z0` follows the same circle with a radius of 10 mm, but ends earlier: 6 mm (0.236") out and 2 mm (0.079") along.

- With `I` and `K`, the end has to be on the circle around that center. If it isn't, the program doesn't start, and the message is `Arc end isn't on the arc`.
- With `R`, the controller finds the center itself, so that the circle goes through both the start and the end.

There is no command for an ellipse. Use [ELLIPSE](ellipse.md), or a program that makes the curve from many short `G1` lines.

An arc with `I` or `K` that ends where it starts is a full circle.

### Programs for other lathes

A program for a lathe with positive Z away from the spindle and positive X away from the center needs these changes:

- Change the sign of every `X`, `Z`, `I` and `K`.
- If its X is the diameter, divide every `X` by 2. `I` is usually the radius already.
- Keep `G2` and `G3` as they are. With both signs changed, arcs turn the same way.
- Replace a feed per turn (`G95` or `G99`), a constant surface speed (`G96`) and cycles such as `G71` and `G76`. The controller doesn't know them.

- Check threads with several starts. They [come out as one groove](#threads).

If the program comes from CAM software, change this in its settings instead.

### Threads

`G32` moves in sync with the spindle for one pass of a thread. Here `F` is the distance per turn of the spindle, so the pitch for a thread with one start.

```gcode
G0 X-9.5 Z-5 F120            ; the depth of this pass  120 mm/min
G32 Z20 F1.5                 ; cut to Z20              1.5 mm per turn
G32 X-11 Z21.5 F1.5 DITE=1.5 ; pull the tool out       1.5 mm per turn
G0 Z-5                       ; go back                 120 mm/min (inherited)
```

- **The start:** the pass waits for the right moment of the spindle's turn, so all passes cut the same groove. Start it at a distance from the work, because Z needs room to reach its speed. [THREAD](thread.md) explains how much.
- **The end:** `G32` stops hard at its end. With `DITE=1.5` it slows down over the last 1.5 mm (0.059") instead. The pitch isn't right there, so the tool should be out of the work by then.
- **Lines in a row** are one thread without a stop between them. `DITE` can only be in the last one.
- **The direction** comes from the move, and `F` is always positive. Every `G32` needs its own `F`. The moves after it inherit the feed from before the thread. Towards the spindle cuts a right-hand thread when the spindle turns forwards.
- **Only one start:** a program can't cut a thread with several starts. The number of starts that is set for THREAD isn't used here either. Both usual ways cut the first groove again, without a message:
  - `Q`, the start angle on many other lathes, is ignored.
  - A start point that is one pitch further along Z makes no difference, because NanoELS keeps the groove in the same place wherever a pass starts. Use [THREAD](thread.md) for several starts.
- **Running it again** cuts the same groove, also after a stop, another program or a new Z 0. The work has to stay in the chuck, and the `F` has to be the same. The groove is lost if the controller misses a movement: the spindle turned while the power was off, Z was moved with the lathe's own handle, or a motor or the encoder lost steps. Holding Stop for more than 3 seconds also resets it, together with the stops, X 0 and Z 0.
- **To move the groove a little**, for example to widen it, set a `Thread offset` in the Web UI and run the program again. The program and Z 0 stay the same. The offset has to be smaller than the pitch that is set on the screen, even though the program doesn't use that pitch. A new Z 0 moves the ends of the thread, but not the groove. See [Fitting a thread](thread.md#fitting-a-thread--spindle-offset).

For a single thread, [THREAD](thread.md) is easier: it does the passes and the pull-out for you.

### Supported commands

| Command | Meaning |
|---|---|
| `G0`, `G1` | Straight move with the feed `F`. Both do the same thing |
| `G2`, `G3` | [Arc](#arcs) |
| `G32` | One pass of a [thread](#threads) |
| `X`, `Z`, `Y` | On a line without a `G`: the same kind of move as the last one. `Y` needs the optional Y axis, and can't be in an arc |
| `F` | Feed, or the distance per turn for `G32` |
| `G20`, `G21` | Inches, mm. This changes the units on the screen too |
| `G90`, `G91` | Positions from zero, distances from the current position |
| `M0`, `M1`, `M2`, `M30` | End of the program. `M0` and `M1` don't pause it |
| `G18`, `G40`, `G49`, `G54`, `G64`, `G80`, `G94`, `G97` | Accepted, change nothing |
| `M3` to `M5`, `M7` to `M9`, `S`, `T`, `O` | Accepted, do nothing. The controller doesn't switch the spindle or the coolant |

**Every start begins with** mm, `G90`, `G1` and a feed of 120 mm (4.72") per minute.

Use capital letters and one command per line. Line numbers such as `N10`, comments in `( )` or after `;`, and `%` are fine. Anything else is an error, such as the cycles `G71` and `G76`.

### Upload a file with curl

Upload while the controller is off. Fill in the first three lines:

```sh
LATHE=<IP address of the controller, the same as for the Web UI>
NAME=<name on the NanoELS screen>
FILENAME=<path to the file on your computer>
curl "http://$LATHE/gcode/add" --data-urlencode "name=$NAME" --data-urlencode "gcode@$FILENAME"
```

For example:

```sh
LATHE=192.168.1.50
NAME="demo program"
FILENAME="demo.gcode"
curl "http://$LATHE/gcode/add" --data-urlencode "name=$NAME" --data-urlencode "gcode@$FILENAME"
```

Keep the variables on their own lines. In front of `curl` on the same line, they would be empty. Or write the values straight into the command:

```sh
curl http://192.168.1.50/gcode/add --data-urlencode "name=demo program" --data-urlencode "gcode@demo.gcode"
```

The answer is `G-code saved successfully`. The file is saved as it is, with its comments and empty lines, so the line numbers in messages match your file. A program with the same name is replaced without asking. Then start it at the lathe as [usual](#choose-the-program).

To list the saved programs, show one or delete one:

```sh
curl "http://$LATHE/gcode/list"
curl -G "http://$LATHE/gcode/get" --data-urlencode "name=$NAME"
curl "http://$LATHE/gcode/remove" --data-urlencode "name=$NAME"
```

Anyone on the same network can do this too, because there is no password.

### Send a program line by line

A program can also be sent from a computer over the WebSocket of the Web UI, without saving it. The controller has to be in GCODE and on.

| Send | Effect |
|---|---|
| A line of G-code | Runs it. The answer is `ok`, or `error:` with the reason, and then the controller turns off |
| `!` | Stops |
| `~` | Turns on |
| `?` | Status: `Run` or `Idle`, the positions, the feed and the spindle speed |
| `$C` | Turns a [dry run](#dry-run) on or off, only while the controller is off. The lines after it are checked, and nothing moves |

#### Dry run

`$C` switches between checking and running, and the answer says which one you are in now:

| Answer | Meaning |
|---|---|
| `[MSG:Dry run on]` | Lines are checked, and nothing moves |
| `[MSG:Dry run off, 0 errors]` | The check is over, with the result. If a move went past a stop, it adds for example `Z 1.250 past stop from line 7` |
| `error: stop before the dry run` | The controller is on or an axis is moving. Nothing has changed |

While it checks, a line with a mistake gets `error: line 12:` with the reason instead of its `ok`, and the check goes on with the next line. The first move past a stop also gives a message.

**The screen and the `?` status don't show the dry run.** While it is on, Go doesn't start a program and only beeps. To end it, send `$C` again. It also ends when the last computer disconnects from the Web UI.

#### What `ok` means

**`ok` means that the line is accepted, not that the move is finished.** The controller queues several moves, so that they can join without a stop. Send one line, wait for its `ok`, then send the next.

`Lines ahead` in `Machine Config` sets the length of the queue, 5 by default and 50 at most:

- **While no more than 5 moves are unfinished**, counting the one that is running, every line gets its `ok` at once.
- **When there are more**, the `ok` for the last line waits until a move is finished. This keeps the sender from getting too far ahead.
- **With 0**, the `ok` comes when the move is finished. The axes then stop after every line.
- **`G32`** gets its `ok` before it cuts, so that the next `G32` can arrive in time. `G32` lines in a row need a `Lines ahead` of at least 1.

**When a program ends**, the axes can still be moving after the last `ok`. End it with `M30`: its `ok` comes when all moves are finished, and then the controller turns off.

**After a stop or an error**, the moves in the queue don't run. Lines that arrive while the controller is off are ignored and get no `ok`, so a sender must not wait for one. The exception is a dry run, where every line that is right gets its `ok`.

The queue only matters for lines from a computer. For a saved program, the controller reads ahead by itself.

### Stopping

Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc` stops the axes at once, and the tool stays where it is, also in the middle of a thread. Then move X out of the work with the NanoELS controls.

**The program can't be continued.** The next start begins with its first line, and the first move is a straight line from where the tool is. Move the tool away from the work first.

Don't rely on this in an emergency. Keep a physical switch within reach that cuts the power to the motors.

### Messages

| Message | Meaning |
|---|---|
| `No stored programs` | Save one in the Web UI first |
| `Program deleted` | You deleted the program with <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> |
| `Turn on the spindle!` | The spindle doesn't turn |
| `Spindle on. Go?` | Ready. Press Go |
| `Z 1.250 past stop, OK?` | The program goes this far past a stop. Go runs it anyway |
| `Line 12: unsupported command …` | The controller doesn't know this command |
| `Line 12: Arc needs I, K or R: …` | An arc without a center or a radius |
| `Line 12: Arc end isn't on the arc: …` | The start and the end aren't at the same distance from the center |
| `Line 12: Arc radius too small: …` | `R` is less than half the distance between the start and the end |
| `Line 12: Arc needs another end or radius: …` | `R` is 0, or the arc ends where it starts |
| `Line 12: Arc needs another center: …` | `I` and `K` are both 0 |
| `Line 12: Arc with Y: …` | Arcs only move X and Z |
| `Line 12: G32 requires positive F pitch …` | `F` is missing, 0 or negative |
| `Line 12: G32 F pitch out of range …` | `F` is too large or too small |
| `Line 12: G32 requires an axis move …` | The line doesn't move an axis |
| `Line 12: G32 move too short for pitch …` | The move is shorter than the spindle can measure |
| `Line 12: DITE requires a distance …` | `DITE=` is 0, negative or empty |
| `Line 12: DITE is only for the last G32 …` | Another `G32` follows one with `DITE` |
| `Line 12: comment not closed` | A `(` without a `)` |

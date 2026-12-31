# ASYNC and Y: move an axis without the spindle

ASYNC moves Z at a steady speed. Y does the same with the optional Y axis, for example a rotary table. Neither of them follows the spindle.

![On the left Z moves at a steady speed between two stops, on the right a rotary table turns at a steady speed](../images/async.png)

**The pitch is the distance per second**, instead of per turn of the spindle. Use ASYNC as a power feed when the spindle stands still or its speed shouldn't matter, for example to mill or grind with a tool that has its own motor.

**Z starts as soon as you press Go, even when the spindle stands still.** There are no questions first, and a stop is the only thing that ends the move by itself.

## Workflow

Pictures such as <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> are touch screen buttons in the default layout. Names after ⌨️, such as ⌨️`Enter`, are the same buttons on the keyboard.

### Set up the machine

1. **Select ASYNC** with <img src="../images/buttons/mode.png" alt="Mode" title="Mode" height="22" align="top"> or ⌨️`F7`.
2. **Set the pitch**, the distance per second. For example, `0.5mm` (0.020") is 30 mm (1.181") per minute. See [Speed](#speed).
3. **Set the direction** with the sign of the pitch. Positive moves Z to the left, towards the spindle. Negative moves it to the right.
4. **Set a Z stop** where the move has to end. The stops are optional, but **without a stop Z doesn't end by itself**. It goes on until you stop it or it runs into something.
5. **Move the tool to the start** with the NanoELS controls (<img src="../images/buttons/up.png" alt="Up" title="Up" height="22" align="top"> <img src="../images/buttons/down.png" alt="Down" title="Down" height="22" align="top"> / ⌨️`Up`/`Down` for X, <img src="../images/buttons/left.png" alt="Left" title="Left" height="22" align="top"> <img src="../images/buttons/right.png" alt="Right" title="Right" height="22" align="top"> / ⌨️`Left`/`Right` for Z, the joystick or the electronic handwheels).

There are no setup steps on the screen.

### Move

Press Go <img src="../images/buttons/go.png" alt="Go" title="Go" height="22" align="top"> / ⌨️`Enter`. **Z moves right away.**

- **To change the speed**, press <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> / ⌨️`+`/`-`, or type a pitch and press Go. It takes effect at once.
- **To reverse the direction**, press the pitch on the screen / ⌨️`R`. Z slows down and goes back. Going through 0 with <img src="../images/buttons/minus.png" alt="Minus" title="Minus" height="22" align="top"> or <img src="../images/buttons/plus.png" alt="Plus" title="Plus" height="22" align="top"> does the same.
- **To move X**, use the NanoELS controls. This works at any time.
- **To stop**, press Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc`.

Stop works at any time while Z moves by itself. **The one exception is while you are moving an axis yourself**, for example with an arrow button held down. Let go of the control first, and then press Stop. Otherwise the controller shows `Off during manual move` and has to be restarted.

## Details

### Speed

| Pitch | Per second | Per minute |
|---|---|---|
| `0.05mm` | 0.05 mm (0.002") | 3 mm (0.118") |
| `0.5mm` | 0.5 mm (0.020") | 30 mm (1.181") |
| `2mm` | 2 mm (0.079") | 120 mm (4.724") |

To get the pitch for a speed per minute, divide it by 60. The unit doesn't matter: with inches, a pitch of 0.02" is 1.2" per minute.

- **The highest speed** is the `Manual speed` of the axis. A larger pitch doesn't make it faster. The pitch itself can't be more than 25.4 mm (1").
- **Z speeds up and slows down** with its `Start speed` and `Acceleration`, also when it gets to a stop.
- **With a pitch of 0**, nothing moves, but ASYNC can still be on. Z then starts as soon as you change the pitch.
- **The number of starts** isn't used.

The pitch is the same number in all modes. **Check it when you change the mode.** A pitch of 2 mm for a thread is a fast move here.

### At a stop

Z slows down in time and ends exactly at the stop. **ASYNC stays on.** So Z moves again if you:

- remove or move the stop: Z goes on in the same direction
- reverse the pitch: Z goes to the other stop, or on without an end if there isn't one
- move Z away with the NanoELS controls: Z goes back to the stop as soon as you let go

Press Stop first if you don't want that.

### Moving Z yourself while it is on

The arrow buttons, the joystick and the electronic handwheels work while ASYNC is on. Z then does what you tell it, and **goes on by itself as soon as you let go**. A typed distance is ignored while ASYNC is on.

Don't use the lathe's own handles or the compound. The controller doesn't see those moves, and its position is then wrong.

### Y axis

Y mode needs a Y axis that is wired and set to `Y axis connected` in the Web UI's `Machine Config`. Select it with ⌨️`F10`, or with <img src="../images/buttons/mode.png" alt="Mode" title="Mode" height="22" align="top"> after ASYNC. It works like ASYNC, but moves Y.

| Keyboard | Touch screen | Effect |
|---|---|---|
| ⌨️`U` / `J` | 🖥️`m2` / `m5` | Move Y forward / back |
| ⌨️`I` / `K` | 🖥️`mYUp` / `mYDown` | Set or remove the forward / back stop |
| ⌨️`H` | 🖥️`tY` | Set Y 0 |
| ⌨️`Y` | 🖥️`bY` | Turn the motor of Y off or on |

A positive pitch moves Y forward, a negative pitch back.

**The speed isn't the pitch per second here.** The controller works out the motor speed from the settings of Z, and uses it for Y as it is. The real speed is:

pitch × (Z `Motor steps per rev` ÷ Z `Travel per screw rev`) ÷ (Y `Motor steps per rev` ÷ Y `Travel per screw rev`)

- **With the default settings**, Z has 800 steps for 4 mm (0.157"), and Y is a rotary table with 300 steps for 2°. A pitch of 1 mm then turns Y by 1.33° per second, and 10 mm by 13.3°, as in the diagram.
- **The highest speed** is the `Manual speed` of Y, by default 21.3° per second. That is reached at a pitch of 16 mm.
- **If Y has the same screw and motor settings as Z**, the speed is the pitch per second, as in ASYNC.

**Without a stop, Y turns without an end.** Look out for cables and hoses on a rotary table.

**To turn Y by an exact angle**, use a typed distance instead. This works in every mode, but only while it is off. For a rotary Y, type thousandths of a degree: `90000` and ⌨️`U` turns it forward by 90°.

### Stopping

Stop <img src="../images/buttons/stop.png" alt="Stop" title="Stop" height="22" align="top"> / ⌨️`Esc` stops the axis at once, and the tool stays where it is. Changing the mode stops it too. Then move the tool out of the work with the NanoELS controls.

Don't rely on this in an emergency. Keep a physical switch within reach that cuts the power to the motors.

### Messages

| Message | Meaning |
|---|---|
| `ON` | The axis moves by itself, or stands at a stop |
| `OFF` | It doesn't |
| `Use 0.5mm?` | You typed a number. Go makes it the pitch |
| `Off during manual move` | Stop was pressed while you were moving an axis with the NanoELS controls. Restart the controller |

# NanoEls H5

An electronic lead screw and CNC controller for metal lathes, with a touch screen. It moves the lead screw and the cross-slide with motors in time with the spindle, so there are no gears to change. It can cut threads, turn, face and part off by itself, and run G-code programs. [Watch the video](https://www.youtube.com/watch?v=dgiMwlfZPNg).

![The controller on a lathe](docs/images/h5-photo.jpg)

## Start here

1. [Build the controller](docs/build.md): parts, PCB, assembly and wiring. You can also [choose another screen or skin](docs/screens.md).
2. [Install the firmware](docs/firmware.md) and the layout of the screen.
3. [Connect to the Web UI](docs/web-ui.md), and enter the settings of your lathe.
4. [Learn the controls](docs/controls.md): the screen, the keyboard, the pitch, the stops and how to move the axes.
5. [Check how the axes move](docs/motion.md): speeds, acceleration and backlash.

**Keep a physical switch within reach that cuts the power to the motors.** Don't rely on the controller, its screen or WiFi to stop the lathe in an emergency.

## Modes

Each mode has its own page with a diagram, the steps to use it, and the details.

| Mode | |
|---|---|
| [GEAR and XGEAR](docs/modes/gear.md) | Z or X follows the spindle, one pitch per turn |
| [JOY](docs/modes/joy.md) | Feeds Z and X with an optional joystick, and keeps the tool in a thread between passes |
| [TURN](docs/modes/turn.md) | Takes material off the outside or the inside of the work in multiple passes |
| [FACE](docs/modes/face.md) | Takes material off the face of the work in one or more passes |
| [CONE](docs/modes/cone.md) | Turns a taper: X moves along with Z at a fixed ratio |
| [CUT](docs/modes/cut.md) | Feeds X straight into the work, to part off or to cut a groove |
| [SLOT](docs/modes/slot.md) | Cuts a slot or keyway along Z with the spindle locked |
| [THREAD](docs/modes/thread.md) | Cuts straight or tapered threads in multiple passes, with one or more starts |
| [DIAMOND](docs/modes/diamond.md) | Cuts a right-hand and a left-hand thread over each other |
| [ELLIPSE](docs/modes/ellipse.md) | Cuts half spheres, rounded corners and hollows in multiple passes |
| [GCODE](docs/modes/gcode.md) | Runs programs that are saved in the controller |
| [ASYNC and Y](docs/modes/async.md) | Moves Z or the optional Y axis at a steady speed without the spindle |

# Web UI

The controller has its own web page for its settings, updates, G-code programs, and for controlling the lathe from a phone, tablet or computer.

![The Control tab of the Web UI, with the tabs at the top](images/web-ui.png)

| Tab | What it is for |
|---|---|
| [Control](#control-tab) | Buttons and status of the controller |
| [GCode](#gcode-tab) | Save and remove G-code programs |
| [Updates](#updates-tab) | New firmware, and the layout of a Nextion screen |
| [WiFi](#wifi-tab) | The network that the controller connects to |
| [UI](#ui-tab) | Voice feedback in this browser |
| [Settings](#settings-tab) | Everything about your lathe: motors, screws, encoder and modes |
| [Keyboard](#keyboard-tab) | Which key does what |
| [Logs](#logs-tab) | Messages, and commands for testing |

**Anyone on the same network can open the page and move the lathe.** There is no password, so only connect the controller to a network that you trust.

**Stop the controller before you save settings or upload anything.** It refuses while an operation runs.

## Connect

### The first time

The controller starts its own WiFi network when it doesn't know one yet:

1. Connect your computer or phone to the network `NanoEls-H5-Setup` with the password `nanoels-h5`.
2. Open `http://192.168.4.1` in a browser.
3. In the `WiFi` tab, enter the name and the password of your own network, and click `Save and restart`.
4. Connect your computer or phone to your own network again, and open the address that the screen of the controller shows.

You can also stay on the setup network. All tabs work there too.

### Find the address

The bottom line of the screen shows the address for 7 seconds after the controller has connected, such as `See 192.168.1.50`. To see it again, turn the X motor off with 🖥️`bX` / ⌨️`C`, and then on again. The address is there while the motor is off. Don't do this during a job, because nothing holds X in place then.

| Bottom line | Meaning |
|---|---|
| `Connecting` | Tries to connect, for up to 20 seconds |
| `See 192.168.1.50` | Connected. Open this address in a browser |
| `Setup 192.168.4.1` | No network. The controller has started its own, see [the first time](#the-first-time) |
| `WiFi lost` | The connection was lost |
| `WiFi AP failed` | The controller couldn't start its own network. Turn it off and on again |

If your network can't be reached when the controller starts, it starts its own network instead. It tries yours again the next time you turn it on.

## Control tab

This tab has the same buttons as the [touch screen and the keyboard](controls.md), so it can replace them, or be a second set of controls. On a phone, the groups are behind small tabs. `Full` fills the whole screen.

- **The status at the top also works as buttons**, as on the touch screen. For example, a press on `X` sets X 0, on `Pitch` changes its sign, and on `State` stops.
- **The small numbers under X and Z** are the distances to the two stops.
- **`Thread offset`** is under `Stops and Axes`. It moves the next threads a little along Z, see [Fitting a thread](modes/thread.md#fitting-a-thread--spindle-offset).
- **`Diameter`** sets X 0 at the center of the work. Type the measured diameter first.

**This tab is experimental.** Test the buttons, directions and stops with the tool well away from the work first:

- Commands take a moment over WiFi, and can be lost.
- If the connection is lost while you hold an arrow button, the axis stops after 0.75 seconds. An operation that is running goes on.
- Phones go to sleep and pages reload, so don't use it for work that you don't watch.
- Don't rely on `OFF` in an emergency. Keep a physical switch within reach that cuts the power to the motors.

## GCode tab

Save programs here and run them at the lathe. The tab lists the saved programs and shows the free space. See [GCODE](modes/gcode.md) for programs, and for uploading them [with curl](modes/gcode.md#upload-a-file-with-curl).

## Updates tab

- **`ESP32 Firmware Upload`** installs new firmware from a `.bin` file. The controller restarts when it is done. See [Install firmware](firmware.md#update-it).
- **`Nextion TFT Upload`** installs the layout of a Nextion screen from a `.tft` file. It isn't for [openHASP panels](screens.md#put-a-skin-on-the-panel). See [Upload the screen](firmware.md#upload-the-screen).

Keep the page open until an upload has finished.

## WiFi tab

`Save and restart` connects to another network. The password stays the same if you leave it empty. For a network without a password, check `Clear saved password`. `Forget network` goes back to the setup network.

**Don't turn off `WiFi enabled` unless you are sure.** The Web UI is then gone, and nothing on the controller turns it on again. The way back is to erase the controller over USB and install the firmware again, which also erases all settings.

## UI tab

The browser can read out the status, positions, warnings and button presses. Choose what it says and how fast, and try it with `Test voice`. These choices are saved in this browser only, not in the controller.

## Settings tab

The settings are in groups that open with a click. Every setting has its own explanation and limits on the page.

| Group | Settings |
|---|---|
| `Spindle encoder` | Pulses per turn of the spindle, and how many to ignore after it changes direction |
| `Z axis`, `X axis` | Screw, motor, handwheel, speeds, acceleration, `Max travel`, `Backlash` and directions |
| `Step pulses` | How long the pulses for the motor drivers are |
| `Manual movement` | Speed and pauses of [steps](controls.md#steps), and moves while a button is held |
| `Automated modes` | `Spring passes`, `Thread infeed angle`, `Safe retract distance`, and `Slot left reduction` |
| `G-code` | `Lines ahead`, how many moves from a computer can wait |
| `Y axis` | The optional Y axis, straight or rotary |
| `Joystick` | The optional joystick |

`Save and restart` saves all groups at once and restarts the controller. `Reset defaults` sets **all** settings on this tab back, after asking.

**Start with these when you set up a lathe.** With a wrong value, distances and threads are wrong:

- **`Encoder PPR`:** pulses for one turn of the spindle, from the data sheet of the encoder. If the encoder turns faster or slower than the spindle, include that ratio.
- **`Lead screw pitch`:** how far the axis moves for one turn of its screw, in mm. For an inch screw it is 25.4 ÷ TPI, for example 3.175 for 8 TPI.
- **`Motor steps per rev`:** steps for one turn of the screw, which is steps of the motor × microsteps × ratio of the gears or pulleys. For example, 200 × 4 = 800.
- **`Invert direction`**, if an axis goes the wrong way.
- **`Backlash`:** the play when the axis changes direction. See [how to measure it](motion.md#backlash).

[How the axes move](motion.md) explains the speeds and the acceleration.

Then check each axis with a dial indicator or a caliper: does a move of 10 mm (0.394") really move 10 mm?

## Keyboard tab

Give an action another key, or give a key to a mode that has none, such as XGEAR, SLOT and DIAMOND:

1. Click `Learn` next to the action.
2. Press the key on the keyboard of the controller, within 30 seconds. Its code is filled in.
3. Click `Save keyboard`. This works at once, without a restart.

`Show key presses on screen` shows the code of each key that you press, which helps with a keyboard that has unusual codes. `Reset keyboard` goes back to the default keys, after asking.

## Logs tab

Shows what the controller and the page tell each other, and sends single commands, for example `?` for the status. The list of commands is on the page. See also [sending G-code](modes/gcode.md#send-a-program-line-by-line).

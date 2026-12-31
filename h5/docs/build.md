# Build the controller

What you need, how to put it together, and how to wire it to the lathe. In short:

1. Order the [parts](#parts) and the [PCB](#order-the-pcb), and print the case.
2. [Install the firmware](firmware.md#install-it-the-first-time) on the ESP32 before you solder it.
3. [Put it together](#put-it-together).
4. [Wire](#wiring) the encoder and the motor drivers.
5. [Turn it on](#turn-it-on-for-the-first-time), and enter the settings of your lathe.

## Parts

- 67€ Nextion 5 inch display [NX8048P050 011C Y](https://www.aliexpress.com/item/1005002457232503.html)
  - Or an openHASP panel with 800 × 480 pixels instead: about 31€ for the [CrowPanel Advance 5 inch](https://www.elecrow.com/crowpanel-advance-5-0-hmi-esp32-ai-display-800x480-ips-artificial-intelligent-touch-screen.html), or about 35€ for the [7 inch](https://www.elecrow.com/crowpanel-advance-7-hmi-esp32-ai-display-800x480-ai-ips-touch-screen.html), plus shipping. [Other panels](screens.md#other-panels) should work too. It needs special firmware, another case and [two 4-pin plugs with wires](screens.md#plugs-for-the-panel). See [Choose a screen](screens.md) first
- 10€ [5V 2A non-USB power adapter](https://www.amazon.de/dp/B09KNFD38L)
- 5€ [ESP32-S3 N16R8 weld](https://www.aliexpress.com/item/1005005051294262.html)
- 2€ [SN74HCT245N](https://www.aliexpress.com/item/1005007118898020.html) - pack of 10, we only need 2
- 6€ 3 packs of [5 pairs 3.5mm terminals 4P straight](https://www.aliexpress.com/item/1005006895741900.html)
- 3€ [USB C male to female](https://www.aliexpress.com/item/1005007549815957.html)
- 5€ [custom PCB](../pcb/Gerber_PCB_NanoElsH5-20241218.zip) ordered on jlcpcb.com
- [3D-printed case](../case/h5case.step), made for the 5 inch Nextion, with [SD card handle](../case/h5sdhandle.step)
- 5x M3 bolts 5-8mm length
- Optional 19€ [PS2 mini keyboard](https://www.amazon.de/gp/product/B01MRJQVZP)
- Optional 1€ [curved 4-pin header](https://de.aliexpress.com/item/1005007569841697.html) to connect display wires to the PCB

## Order the PCB

1. Go to https://cart.jlcpcb.com/quote, click "Add gerber file"
2. Use Gerber ZIP file supplied in https://github.com/kachurovskiy/nanoels/tree/main/h5/pcb/
3. Select `LeadFree HASL` and `Global Standard Direct Line` shipping
4. Should cost 5€ and arrive within 2 weeks

## Schematics

![schematics](../pcb/schematics.png)

## Put it together

NOTE: throughout the assembly make sure to avoid static electricity accumulation on your body by wearing suitable clothes and shoes, not using chairs known to cause ESD. Touch any grounded metal device housing to check.

### Which side of the board

**Parts go on both sides.** All solder points go through the board, so everything also fits on the wrong side, but then it doesn't work. The two sides look alike, and the names of the terminals are printed on both.

**The rule: a part goes on the side where its box is printed.** Find the sides on the empty board first:

![The print on both sides of the empty board, with six places to look for](images/board-sides.jpg)

**Front:**

1. The 15 terminals each have a box.
2. The ESP32 has one large box, with `USB` and `UART` at the end where its connectors are.

**Back:**

3. The white text `THIS SIDE BACK`, where the ESP32 is on the other side. This is the quickest way to tell. If you can read it, you are looking at the back.
4. The two chips each have a box with a notch at one end.
5. The header `UART` has a small box.
6. The 15 terminals have no boxes, only holes and names.

**Don't be misled by the ESP32:** the back also has two long, narrow boxes around its two rows of pins. They only show where the pins come through. The ESP32 itself goes on the front.

With all parts, the board looks like this:

![The front of the board with the ESP32 and 15 terminals, and the back with two chips and the header for the screen](images/board.png)

| Part | Side | How to turn it |
|---|---|---|
| ESP32 | Front | Its parts face you, with the USB connectors towards the middle of the board, where `USB` and `UART` are printed |
| 15 terminals | Front | The names are printed next to them |
| 2 × SN74HCT245N | **Back** | The notch is at the same end as the notch of the printed box, towards the ESP32. Pin 1 goes into the square solder point, next to the printed dot |
| Header for the screen (`UART`) | Back | The cable goes from here to the screen |

In the case, the front of the board faces the back of the case, where the cables come in. The chips are on the side that faces the screen:

![The open case with the back of the board, the two chips and the cable to the screen. Above it is the Nextion without its cover](images/inside.jpg)

### Steps

1. Check that ESP32 board is working by uploading firmware onto it as described in [Install the firmware](firmware.md#install-it-the-first-time).
1. Solder ESP32, 2x SN74HCT245N and optional curved 4-pin header onto the PCB. **Before you solder a part, check that you see [its box](#which-side-of-the-board) on the side where you put it, and that it is turned the right way.**
1. Insert USB extension into the COM port
1. Separate all terminals into 2 pieces. Insert female terminals into the 3D-printed housing. Place the PCB on top and secure it with 4 M3 bolts. Secure the other end of the USB cable in the access hole with an M3 bolt.
1. Solder 15 terminals to the PCB while everything is positioned in the case.
1. Remove screen back cover. Attach the included 4-lead wire to the screen and to the PCB - each `RX` should be attached to `TX` on the other side. An openHASP panel is [connected differently](screens.md#connect-the-panel).
1. Move dynamic from screen back cover to the main Nextion PCB - e.g. add 3 drops of hot glue and place the dynamic on them with a hard steel side (soft side up)
1. Bolt the case and screen together using the bolts that used to hold the back cover.
1. Supply up to 2A of power to the `POWER` terminal. USB power is enough for flashing the bare ESP32, but 0.5A provided by standard USB is not enough to start the screen.
1. Upload [h5.tft](../screen/h5.tft) to the display over WiFi. See [Upload the screen](firmware.md#upload-the-screen).
1. Cut the keyboard cord to the suitable length, find which color corresponds to which line in your particular keyboard [using the port pinout](https://en.wikipedia.org/wiki/PS/2_port) and multimeter continuity tester.

## Wiring

**Turn off the power before you connect or disconnect anything.**

### Spindle encoder

| `ENCODER` terminal | Connect to |
|---|---|
| `5V` | Power of the encoder, usually red |
| `GND` | Ground of the encoder, usually black, and the shield of the cable if there is one |
| `ENCA`, `ENCB` | The two signal lines of the encoder |

If the angle on the screen counts backwards, swap the wires of `ENCA` and `ENCB`.

### Motor drivers

Z, X and the optional Y axis each have a terminal, and connect to their stepper driver in the same way:

| Terminal | Connect to |
|---|---|
| `5V` | `PUL+`, `DIR+` and `ENA+` of the driver, and the shield of the cable if there is one |
| `ENA` | `ENA-` |
| `DIR` | `DIR-` |
| `STEP` | `PUL-` |

### Electronic handwheels

`ZPULSE`, `XPULSE` and `YPULSE` are for handwheels that send pulses, for Z, X and the optional Y axis. Connect them like the spindle encoder. If a handwheel moves the wrong way, swap its two signal lines.

### Joystick

A joystick is optional. It can have one, two or three axes with potentiometers.

- 14€ [D400B-M4](https://de.aliexpress.com/item/1005003970393584.html)
- 5€ [custom PCB](https://raw.githubusercontent.com/kachurovskiy/nanoels/refs/heads/main/h5/joystick/Gerber_PCB_JoystickH5_2026-05-14.zip) ordered on jlcpcb.com
- 2€ [6-pin terminal](https://de.aliexpress.com/item/1005006895741900.html)
- 2€ [5V to 3V regulator LM1117T-3.3](https://de.aliexpress.com/item/1005005691591247.html)
- [3D printed joystick case parts](https://github.com/kachurovskiy/nanoels/tree/main/h5/joystick)
- [4xM3 10mm bolts](https://github.com/user-attachments/assets/4981138c-4b91-403d-91d5-b71684435139)

| Terminal | Connect to |
|---|---|
| `JPOWER` `5V` | The joystick, **but only through a regulator or resistor divider that lowers it to 3.3 V** |
| `JSIGNAL` `JZ`, `JX`, `JY` | The middle contact of the potentiometer of that axis. Leave the axes that you don't have empty |
| `JSIGNAL` `JBUTTON` | The button. Its other side goes to `GND` |

- **Never connect 5 V to the potentiometers.** The inputs of the ESP32 only take 3.3 V.
- **Never unplug the joystick while the controller is on.** An open input can move the lathe at random.

After wiring, turn on `Joystick enabled` in the [settings](web-ui.md#settings-tab), and turn off the inputs that aren't connected. [JOY](modes/joy.md) describes how to use it.

### Scales

The terminals for scales aren't used by the firmware yet.

## Turn it on for the first time

Do this with the tool well away from the chuck, and be ready to cut the power to the motors.

1. **Connect to the [Web UI](web-ui.md#connect)**, and enter the [settings to start with](web-ui.md#settings-tab): encoder, screws and motors.
2. **Check the spindle.** Turn the chuck forward by hand. The angle on the screen should increase. If it decreases, swap `ENCA` and `ENCB`. One full turn should show 360°.
3. **Check the motors.** Move each axis a little with the arrow buttons. If one goes the wrong way, change `Invert direction` for that axis in the settings. With an open-loop driver you can also swap the motor wires `A+` and `A-`.
4. **Check the distances** with a dial indicator, and find the right [speeds](motion.md#find-the-right-values) and the [backlash](motion.md#backlash).

## Mount it

The back of the case has two holes for M5 threaded inserts, 130 mm (5.118") apart.

For the label on the back, print [h5.pdf](../case/h5.pdf) on A4 at 19% of its size, cut it out and stick it on with double-sided tape. To change the label, edit [h5.fig](../case/h5.fig) on figma.com and export a new PDF.

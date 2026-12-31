# Choose a screen

The controller works with two kinds of touch screens. Both have the same functions, and the controller needs no setting for the one that you use.

| | Nextion | openHASP panel |
|---|---|---|
| Screen | [NX8048P050 011C Y](https://www.aliexpress.com/item/1005002457232503.html), 5 inch | 800 × 480 pixels. CrowPanel Advance, [5 inch](https://www.elecrow.com/crowpanel-advance-5-0-hmi-esp32-ai-display-800x480-ips-artificial-intelligent-touch-screen.html) or [7 inch](https://www.elecrow.com/crowpanel-advance-7-hmi-esp32-ai-display-800x480-ai-ips-touch-screen.html), or [another one](#other-panels) |
| Tested | Yes | 5 inch (model DIS02050A). The 7 inch has settings in the firmware, but **these skins haven't been tested on it yet** |
| Case | [h5case.step](../case/h5case.step) fits | Needs its own case |
| Layout | One, from [h5.tft](../screen/h5.tft) | Three [skins](#skins), and you can make your own |
| Firmware of the screen | Comes with it | [A special version of openHASP](#the-firmware-of-the-panel) that you install yourself |

**The Nextion is the easy way.** The openHASP panel is still experimental, but gives you a choice of layouts.

## Skins

These are for openHASP panels. The pictures are from a real panel, with example values.

### NanoELS H5 default

![The default skin, with X, Y and Z and the row of numbers at the bottom](../openhasp/skins/nanoels-h5-default/preview.png)

The same layout as on the Nextion, with all buttons. The [Controls](controls.md) page describes it.

### Classic large readout

![The classic skin, with large numbers for X, Z and the spindle speed](../openhasp/skins/classic-large-readout/preview.png)

Large numbers that you can read from a distance, and large buttons.

- `run` is Go, and `incr` is the [step](controls.md#steps).
- The gray `X / dia` button, `X axis` in the picture, turns the motor of X off and on. With a typed diameter, it sets X 0 at the center.
- **It has no Y axis**, no button for the number of starts, and no backspace. It also doesn't show the turns and the angle of the spindle.

### Modern teal

![The modern skin, with X and Z on the left, arrows in the middle and a number pad on the right](../openhasp/skins/modern-teal/preview.png)

X in teal and Z in orange, with the numbers on the right as on a phone.

- `incr` is the [step](controls.md#steps), and the button with two arrows changes the sign of the pitch.
- **`dia`, `rad`, `abs`, `inc`, `misc` and `reset` do nothing yet.** They are there for later versions of the firmware.
- **It has no Y axis** and no button for the number of starts. It also doesn't show the turns and the angle of the spindle.

Inspired by the screens of GeckoSub. All skins have the same menu with all modes. A missing button can still be on the keyboard, or in the [Web UI](web-ui.md#control-tab). THREAD and DIAMOND ask for the number of starts by themselves.

## The firmware of the panel

The panel has to behave like a Nextion. **No official release of openHASP can do that.** It takes the branch [`nextion-emulation-with-uart`](https://github.com/nufanwfk/openHASP/tree/nextion-emulation-with-uart) from nufanwfk's fork of openHASP, by the author of these skins.

**Check the version that is printed on the board of your CrowPanel Advance.** The branch has settings for version 1.3 and newer. Older versions are wired differently.

1. Install [PlatformIO](https://platformio.org), and get the branch:

   ```sh
   git clone --recurse-submodules -b nextion-emulation-with-uart https://github.com/nufanwfk/openHASP.git
   ```

2. Create the file `platformio_override.ini` in its main folder:

   ```ini
   [platformio]
   extra_configs =
       user_setups/esp32s3/crowpanel-hmi.ini

   [override]
   build_flags =
       -D HASP_USE_UART_TRANSPORT=1
       -D HASP_LOG_LEVEL=LOG_LEVEL_INFO
   extra_default_envs =
       elecrow-s3-8048c050-advance-v13_16MB
   ```

   For the 7 inch panel, use `elecrow-s3-8048c070-advance-v13_16MB`.
3. Build it, and install it on the panel as described for openHASP:

   ```sh
   pio run -e elecrow-s3-8048c050-advance-v13_16MB
   ```

The first flag turns the Nextion part on, see [its notes](https://github.com/nufanwfk/openHASP/blob/nextion-emulation-with-uart/docs/serial-transport.md). Without the second one, the panel writes so many log messages that it misses updates from the controller. See [the measurements](../DISPLAY_ADAPTER.md#panel-logging-and-performance).

### Other panels

Other panels should work too, but haven't been tested. Look for one in the [list of hardware for openHASP](https://openhasp.haswitchplate.com/0.7.0/hardware/) that has all of these:

- **A screen with exactly 800 × 480 pixels.** The skins are made for this size and don't adapt to another. The size in inches doesn't matter. The list only has names, so look on the page of each panel. The Sunton ESP32-8048S043, S050 and S070 are examples with the right size.
- **An ESP32 with PSRAM**, for the fonts and pictures of the skins. An ESP32-S3 with 8 MB is what the CrowPanel has.
- **A touch layer**, or you can only control the lathe with the keyboard and the Web UI.
- **Two free pins** on a connector, for `rx` and `tx`.

Use the settings of that panel in the build steps above, and its own pins in `serial.json`.

Elecrow also sells a 7 inch panel with an ESP32-P4 and 1024 × 600 pixels. The skins don't fit that one.

## Put a skin on the panel

1. Choose a folder in [openhasp/skins](../openhasp/skins).
2. Open the web page of the panel, and upload **all files from that folder**, except `preview.png` and the texts, to the top folder of the panel. Use the files of one skin only.
3. Select `/pages.jsonl` as the layout to start with.
4. Upload one more file, `serial.json`, which turns on the connection to the controller:

   ```json
   {"enabled":true,"uart":1,"rx":19,"tx":20,"baud":115200}
   ```

   These pins are for a CrowPanel Advance. For [another panel](#other-panels), use two free pins of that panel.
5. Turn off the power, and [connect the panel](#connect-the-panel).
6. Turn it on again.

The bottom line shows `Waiting for NanoELS` until the controller answers. **Don't upload the `.tft` file to a panel.** It is only for a Nextion.

A panel doesn't beep, unlike a Nextion. To change to another skin, delete the files of the old one except `serial.json`, upload the new ones and restart the panel.

## Connect the panel

A Nextion takes its power and its signals from one plug. **A CrowPanel Advance needs two connectors:** the signals go to `UART1-OUT`, but the 5 V go to `UART0-IN`.

![Four wires from the header UART of the controller. TX, RX and GND go to UART1-OUT, and 5V goes to UART0-IN](images/panel.png)

| Controller, header `UART` | Panel |
|---|---|
| `TX` | `UART1-OUT`, RX (IO19) |
| `RX` | `UART1-OUT`, TX (IO20) |
| `GND` | `UART1-OUT`, GND |
| `5V` | `UART0-IN`, 5 V |

- **Never connect 5 V to `UART1-OUT`.** Its power pin gives out 3.3 V for other devices. 5 V there can destroy the panel, so leave this pin empty.
- **Use `UART0-IN` only for the 5 V.** Its RX and TX belong to the USB connection and the log of the panel.
- **Measure before you plug it in.** The order of the pins isn't the same on all connectors, and a ready-made cable can have the 5 V in the wrong place.

### Plugs for the panel

The connectors of the panel have two different sizes, so you need two 4-pin plugs with wires:

| Connector | Plug, 5 inch | Plug, 7 inch |
|---|---|---|
| `UART1-OUT` | HY2.0, 4 pins | PH2.0, 4 pins |
| `UART0-IN` | XH2.54, 4 pins | XH2.54, 4 pins |

- **Look in the box first.** The panel comes with a 4-pin cable, which may be the one for `UART1-OUT`. HY2.0 is also the size of Grove and Crowtail cables.
- **HY2.0 and PH2.0 both have 2 mm between the pins, but their housings are different.** Elecrow only names the types for version 1.0 of the boards, so compare them with your panel before you order.
- For the other end, use single-pin Dupont sockets (2.54 mm) if you soldered pins to the header `UART` of the controller. The four wires then go to two different plugs.
- Buy plugs with the wires already attached if you don't have a crimping tool.

### Sources

This is how the 5 inch panel of the author is connected. Elecrow gives the same pins and voltages for the 7 inch. See its pages for the [5 inch](https://www.elecrow.com/wiki/CrowPanel_Advance_5.0-HMI_ESP32_AI_Display.html) and the [7 inch](https://www.elecrow.com/wiki/ESP32_Display-7.0_inch(Advance_Series)wiki.html) panel.

## Other Nextion screens

Other sizes and models work as well, also cheaper ones without touch. You need the Nextion Editor to make a new `h5.tft` for that model from [h5.HMI](../screen/h5.HMI), and your own case.

## Make your own

Start from one of the skins. The fields and buttons can be anywhere, as long as they keep their names and numbers. Stop is the only one that has to be there. See the [skin collection](../openhasp/skins/README.md), the [list of fields and buttons](../openhasp/field-map.md), and [how the screen talks to the controller](../DISPLAY_ADAPTER.md).

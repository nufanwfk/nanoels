# Choose a screen

The controller works with two kinds of touch screens. Both have the same functions, and the controller needs no setting for the one that you use.

| | Nextion | openHASP panel |
|---|---|---|
| Screen | [NX8048P050 011C Y](https://www.aliexpress.com/item/1005002457232503.html), 5 inch | CrowPanel Advance, [5 inch](https://www.elecrow.com/crowpanel-advance-5-0-hmi-esp32-ai-display-800x480-ips-artificial-intelligent-touch-screen.html) or [7 inch](https://www.elecrow.com/crowpanel-advance-7-hmi-esp32-ai-display-800x480-ai-ips-touch-screen.html) |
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

Other openHASP panels should work too, if they have an ESP32, 800 × 480 pixels and enough memory for the fonts and pictures. Elecrow also sells a 7 inch panel with an ESP32-P4 and 1024 × 600 pixels. The skins don't fit that one.

## Put a skin on the panel

1. Choose a folder in [openhasp/skins](../openhasp/skins).
2. Open the web page of the panel, and upload **all files from that folder**, except `preview.png` and the texts, to the top folder of the panel. Use the files of one skin only.
3. Select `/pages.jsonl` as the layout to start with.
4. Upload one more file, `serial.json`, which turns on the connection to the controller:

   ```json
   {"enabled":true,"uart":1,"rx":<pin>,"tx":<pin>,"baud":115200}
   ```

   Replace both `<pin>` with the numbers of two free pins on a connector of your panel. The pages of Elecrow for the [5 inch](https://www.elecrow.com/wiki/CrowPanel_Advance_5.0-HMI_ESP32_AI_Display.html) and the [7 inch](https://www.elecrow.com/wiki/ESP32_Display-7.0_inch(Advance_Series)wiki.html) panel list them for each version of the board.
5. Connect these pins to the header `UART` of the controller: `rx` of the panel to `TX`, `tx` to `RX`, and `GND` to `GND`. Both use 3.3 V signals.
6. Restart the panel.

The bottom line shows `Waiting for NanoELS` until the controller answers. **Don't upload the `.tft` file to a panel.** It is only for a Nextion.

A panel doesn't beep, unlike a Nextion. To change to another skin, delete the files of the old one except `serial.json`, upload the new ones and restart the panel.

## Other Nextion screens

Other sizes and models work as well, also cheaper ones without touch. You need the Nextion Editor to make a new `h5.tft` for that model from [h5.HMI](../screen/h5.HMI), and your own case.

## Make your own

Start from one of the skins. The fields and buttons can be anywhere, as long as they keep their names and numbers. Stop is the only one that has to be there. See the [skin collection](../openhasp/skins/README.md), the [list of fields and buttons](../openhasp/field-map.md), and [how the screen talks to the controller](../DISPLAY_ADAPTER.md).

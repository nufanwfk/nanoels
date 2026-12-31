# Choose a screen

The controller works with two kinds of touch screens. Both have the same functions, and the controller needs no setting for the one that you use.

| | Nextion | openHASP panel |
|---|---|---|
| Screen | [NX8048P050 011C Y](https://www.aliexpress.com/item/1005002457232503.html), 5 inch | CrowPanel Advance, [5 inch](https://www.elecrow.com/crowpanel-advance-5-0-hmi-esp32-ai-display-800x480-ips-artificial-intelligent-touch-screen.html) or [7 inch](https://www.elecrow.com/crowpanel-advance-7-hmi-esp32-ai-display-800x480-ai-ips-touch-screen.html) |
| Tested | Yes | 5 inch (model DIS02050A). **Not the 7 inch yet** |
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

The panel has to behave like a Nextion. **No official release of openHASP can do that.** It takes the branch `nextion-emulation-with-uart` from a fork of openHASP by nufanwfk, who also made these skins. Build the firmware for your panel from there, with this line added to its `build_flags`:

```ini
    -D HASP_LOG_LEVEL=LOG_LEVEL_INFO
```

Without it, the panel writes so many log messages that it misses updates from the controller. See [the measurements](../DISPLAY_ADAPTER.md#panel-logging-and-performance).

Other openHASP panels should work too, if they have 800 × 480 pixels and enough memory for the fonts and pictures. Elecrow also sells a 7 inch panel with an ESP32-P4 and 1024 × 600 pixels. The skins don't fit that one.

## Put a skin on the panel

1. Choose a folder in [openhasp/skins](../openhasp/skins).
2. Open the web page of the panel, and upload **all files from that folder**, except `preview.png` and the texts, to the top folder of the panel. Use the files of one skin only.
3. Select `/pages.jsonl` as the layout to start with, and restart the panel.
4. Connect the panel to the header `UART` of the controller: `TX` to `RX`, `RX` to `TX`, and `GND` to `GND`. The controller uses 115200 baud and 3.3 V signals.

The bottom line shows `Waiting for NanoELS` until the controller answers. **Don't upload the `.tft` file to a panel.** It is only for a Nextion.

To change to another skin, delete the files of the old one, upload the new ones and restart the panel.

## Other Nextion screens

Other sizes and models work as well, also cheaper ones without touch. You need the Nextion Editor to make a new `h5.tft` for that model from [h5.HMI](../screen/h5.HMI), and your own case.

## Make your own

Start from one of the skins. The fields and buttons can be anywhere, as long as they keep their names and numbers. Stop is the only one that has to be there. See the [skin collection](../openhasp/skins/README.md), the [list of fields and buttons](../openhasp/field-map.md), and [how the screen talks to the controller](../DISPLAY_ADAPTER.md).

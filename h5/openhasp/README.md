# NanoELS H5 skins for openHASP

800 × 480 landscape layouts tested on the
[Elecrow CrowPanel Advance 5.0-HMI ESP32 AI Display](https://www.elecrow.com/wiki/CrowPanel_Advance_5.0-HMI_ESP32_AI_Display.html)
(model DIS02050A). These are the screen definitions and the list of fields and
buttons. The panel's firmware has to emulate a Nextion: openHASP's
`nextion-emulation-with-uart` branch, which isn't included here.

Any suitable openHASP panel with an 800 × 480 display is expected to work if it
has enough memory for the bundled TrueType font and PNG atlas and runs that
firmware. The Elecrow CrowPanel Advance 5.0-HMI ESP32
AI Display (model DIS02050A) is the tested target; compatibility with other
panels has not yet been verified on hardware.

Each bundle includes fonts, images, `pages.jsonl`, and an actual panel capture
named `preview.png`. See the [skin collection](skins/README.md) for the UART
conventions and the modern skin's reserved future controls. These assets use
the controller's existing Nextion protocol; this branch changes no NanoELS
firmware.

1. Start with a working openHASP installation for the Elecrow CrowPanel Advance
   5.0-HMI ESP32 AI Display (model DIS02050A), or another suitable panel,
   configured for 800 × 480 landscape with enough memory and TrueType font
   support. This layout targets the documented openHASP 0.7.0 interface; board
   firmware is not included. Build the panel firmware with
   `HASP_LOG_LEVEL=LOG_LEVEL_INFO` to avoid command trace logging blocking
   display updates; see [panel logging and performance](../DISPLAY_ADAPTER.md#panel-logging-and-performance).
2. Upload all three files from [`panel-files/`](panel-files/) to the root of the
   display filesystem through openHASP's file editor. The image path is
   intentionally flat because the panel does not need a folder.
3. Select `/pages.jsonl` as the startup layout if necessary and reboot/reload it.
4. Send `page 1` to show the main screen; send `page 2` to inspect the mode menu.
   The display's startup page should be 1.
5. Connect it to H5's display connector. The machine buttons then work like those
   of a Nextion. The added BACK
   button on page 2 already returns locally to page 1.

Upload the layout files individually; the ZIP itself is a distribution bundle.
The mode selector and main controls use monochrome NanoELS pictograms derived
from the original interface. They are packed into one texture atlas so page
changes do not repeatedly decode many separate PNG files. The bundled DejaVu
Sans Mono font supplies text and numeric values.

## What was recreated

| Nextion screen | openHASP screen | Contents |
| --- | --- | --- |
| page 0 | page 1 | Status, mode, pitch, units, multistart, pitch adjustment, step size, spindle data, X/Y/Z positions and limits, six jog buttons, prompt line, numeric keypad, stop, backspace, start/confirm |
| page 1 | page 2 | GEAR, TURN, FACE, CONE, CUT, THREAD, ELLIPSE, GCODE, ASYNC, Y, XGEAR, JOY, SLOT |

Page 0 is deliberately unused: openHASP reserves it for objects shared by all
pages. Component IDs on the main screen are retained. Mode touch IDs are also
retained. The main layout includes Y even for a two-axis lathe, matching the
original; H5 sends blank Y values when that axis is inactive.

H5 uses the same main screen for all machining modes. It changes `bMode` and
the `t3` prompt rather than loading separate threading/turning setup pages.
Examples include `Set all stops`, `5 passes?`, `External?`, `Go?`, and
`Pass 2 of 5`. These strings remain controller-owned. Machine configuration
belongs to H5's Web UI, so no invented machine-settings screens are included.

The layout follows the Nextion component geometry and the documented screen
image. Intentional adaptations:

- Native widgets replace bitmap backgrounds and transparent touch overlays.
- DejaVu Sans Mono replaces Nextion `.zi` fonts. Sizes are adjusted for fit.
- Main-screen and mode symbols use monochrome pictograms packed into one image
  atlas. The mode selector preserves its three-column order and white/blue coding.
- The keypad uses the newer project order 1–9, then 0. The older annotated
  README screenshot shows 0 first.
- Limit glyphs and their numeric values both emit the corresponding limit
  action, without overlapping invisible widgets.
- Live values start blank or `--`, with `Waiting for NanoELS`, instead of
  showing plausible but stale example machine values.
- BACK is a local addition on the mode page. Other page changes remain
  controller-driven, preserving H5's stop-before-mode-selection behavior.

## Updating values

`mapping.json` maps every live Nextion name to an openHASP object. For example,
Nextion `tZ.txt="0.125"` corresponds to this openHASP command:

```text
p1b21.text=0.125
```

Other examples:

```text
p1b3.text=ON
p1b4.text=THREAD
p1b5.text=11
p1b6.text=TPI
p1b2.text=5 passes?
page 2
```

These are openHASP's own commands, for trying a layout. H5 sends the Nextion ones. The supplied
`demo.cmd` only sets illustrative display values; it does not send machine
commands. Restore live values before using a connected controller.

## Skin contract

A skin is a local panel asset bundle: its `pages.jsonl`, fonts, and any images
it uses travel together. Selecting another skin is a layout reload or panel
restart operation; live switching is not part of this contract. The emulator tells H5
when the new layout is loaded, so H5 refreshes its live values.

[`mapping.json`](mapping.json) is the authoritative NanoELS contract. Its
canonical component names, page/object IDs, and meanings are permanent once
published. Skin authors may rearrange appearance and may add new IDs, but must
not repurpose a canonical ID.

Contract version 1 requires no output field. Its only required control is the
visible, enabled, clickable, momentary `mStop` at `p1b23`; it must not have a
local `action`. Every other mapped field or control is optional. A skin may,
for example, omit Y-axis values and controls on a two-axis machine. H5 may send
an update for an omitted field; the panel ignores it because no such object is
loaded. An omitted control cannot send an event.

H5 ignores controls that it doesn't know, so a skin can have more of them than an older H5.

Validate a skin before loading it:

```sh
python3 h5/openhasp/tools/validate_skin.py --pages /path/to/pages.jsonl
```

The validator is deliberately offline and uses only Python's standard library.
It enforces the current required baseline and duplicate page/object IDs, while
allowing optional and future IDs. Runtime skin identity and contract-version
negotiation are outside contract version 1.

## The link to H5

H5 talks to the panel as to a Nextion, so the panel needs openHASP's `nextion-emulation-with-uart` branch. It finds a widget by
its Nextion name or component. All buttons are momentary (`toggle:false`), and
H5 owns ON/OFF, modes, units and numbers. Releases matter for jogs and STOP, so the panel has to send them.
See [`../DISPLAY_ADAPTER.md`](../DISPLAY_ADAPTER.md).

Don't upload a Nextion TFT file to openHASP. Layouts and fonts are uploaded through the panel's web page.

## Provenance

The layout was derived from `kachurovskiy/nanoels` commit
`8aa938936bc8e0051c7eb3cf14a173e1f1bc649a`.

- [H5 source](https://github.com/kachurovskiy/nanoels/blob/8aa938936bc8e0051c7eb3cf14a173e1f1bc649a/h5/h5.ino):
  `updateDisplay`, `buildDisplayMessage`, `HEX_TO_KEYCODE`,
  `processNextionMessage`, `setModeFromUi`, and display startup/error handling.
- [H5 manual](https://github.com/kachurovskiy/nanoels/blob/8aa938936bc8e0051c7eb3cf14a173e1f1bc649a/h5/README.md):
  Touchscreen and usage sections, including annotated main-screen image.
- [Nextion project](https://github.com/kachurovskiy/nanoels/blob/8aa938936bc8e0051c7eb3cf14a173e1f1bc649a/h5/screen/h5.HMI):
  readable attribute records provided names, IDs and geometry. The binary also
  contains older duplicate editor records. The complete main component run
  labelled `NanoEls TFT20260511` and the mode run containing SLOT were selected,
  then cross-checked against the current firmware's field names and event IDs.
  This is targeted attribute extraction, not a full Nextion file-format decoder.
- `h5/screen/h5.fig` thumbnail: visual reference for current mode order/colors.
- [openHASP pages](https://www.openhasp.com/0.7.0/design/pages/),
  [objects/events](https://www.openhasp.com/0.7.0/design/objects/),
  [fonts](https://www.openhasp.com/0.7.0/design/fonts/),
  [styling](https://www.openhasp.com/0.7.0/design/styling/).

## Validation and limits

Checked JSONL parsing, unique IDs, bundled atlas configuration, all 18 live text
fields, all 41 main action IDs, and all 13 mode action IDs against H5 source.
The bundled layout has been loaded on the target panel and basic UART operation
and visual rendering have been confirmed; `mono.ttf` is required for the
intended sizing and alignment. The complete control matrix, held-touch recovery,
link interruption, and machine operation have not yet been exhaustively tested.
Long or unusually large numeric strings can exceed the original field widths;
the supplied fields use crop mode. Verify your expected ranges on hardware
before relying on the readouts.

`source-components.json` preserves the extracted source geometry for future
refinement.
Upstream NanoELS and bundled-font notices are included in the license files.

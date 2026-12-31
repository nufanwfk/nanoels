# NanoELS openHASP skins

This directory contains complete 800 × 480 panel bundles for the
`nextion-emulation-with-uart` openHASP branch. Each skin keeps NanoELS's
controller-facing names in `comment` and its Nextion touch identities in
`tag.nextion_page` / `tag.nextion_id`. Live fields and actions use NanoELS's
Nextion-compatible interface.

| Skin | Inspiration | Notes |
| --- | --- | --- |
| `nanoels-h5-default` | Current NanoELS H5 reference layout | Exact current panel layout with full X/Y/Z controls. |
| `classic-large-readout` | Collection #1, GeckoSub classic Nextion screenset | DSEG readouts, Lexend labels, bottom number row and right-hand arrow/limit controls. |
| `modern-teal` | Collection #3, GeckoSub teal LVGL redesign | Rajdhani typography, teal/amber X/Z controls, right keypad and named future-feature controls. |

The classic and modern skins omit the optional Y axis to match their two-axis reference layouts.
They retain the required visible, momentary Stop control tagged as Nextion page
0, component 23. Optional controls vary by reference layout. Their mode menu remains
available on page 2 (Nextion page 1).

Every skin bundle includes `preview.png` for identification; it is not uploaded
to the panel. All three previews are actual panel captures, preserved
during regeneration.

The skins also have fields and controls for functions that the NanoELS firmware
doesn't have yet: choosing and entering the spindle speed (`tSpeedPreview`,
`tSpeedNormal`), and in the modern skin X as a diameter or radius (touch IDs
200/201) and the unit of the step (`tStepUnit`). They have no effect until then.

The modern skin reserves touch IDs 202–205 for future abs/inc, misc and reset
support. Names and event meanings are listed in its bundle README.

Run `python3 tools/generate_skins.py` from the `openhasp` directory after
changing the source layouts. Then upload all files from exactly one skin folder
to the panel filesystem root, select `/pages.jsonl` as the startup layout, and
restart the panel. The emulator sends NanoELS its startup notification after
the layout loads.

All skins include DIAMOND on the mode menu, using Nextion page 1 / component 28.
Its additional setup steps use the existing keypad and status field.

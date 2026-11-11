# NanoELS openHASP skins

This directory contains complete 800 × 480 panel bundles for the
`nextion-emulation-with-uart` openHASP branch. Each skin keeps NanoELS's
controller-facing names in `comment` and its Nextion touch identities in
`tag.nextion_page` / `tag.nextion_id`. It needs no NanoELS mapping file,
adapter table, or firmware change.

| Skin | Inspiration | Notes |
| --- | --- | --- |
| `nanoels-h5-default` | Current NanoELS H5 reference layout | Original full X/Y/Z layout and controls. |
| `classic-large-readout` | Collection #1, GeckoSub classic Nextion screenset | DSEG readouts, Lexend labels, bottom number row and right-hand arrow/limit controls. |
| `modern-teal` | Collection #3, GeckoSub teal LVGL redesign | Rajdhani typography, teal/amber X/Z controls, right keypad and named future-feature controls. |

The classic and modern skins omit the optional Y axis to match their two-axis reference layouts.
They retain the required visible, momentary Stop control tagged as Nextion page
0, component 23. Optional controls vary by reference layout. Their mode menu remains
available on page 2 (Nextion page 1).

Every skin bundle includes `preview.png` for identification; it is not uploaded
to the panel. All three skins use actual panel captures, preserved
during regeneration. The preview renderer has been left alone.

With the spindle UI firmware from `local/ui`, tap speed to cycle RPM, surface
readout, CSS and PWM. Enter a number first to apply a speed request. Suffixes M/F
mean m/min or SFM, C indicates CSS, % indicates PWM, and > marks a requested value.
For known diameter entry, type `25000` for 25.000 mm (or `1000` for 1.000 inch),
then tap X, X / dia, or the modern dia button. The idle status shows diameter.

The modern skin reserves touch IDs 201–205 for future radius, abs/inc, misc and
reset support. Names and event meanings are listed in its bundle README.
The screenshot previews predate these controller compatibility updates.

Run `python3 tools/generate_skins.py` from the `openhasp` directory after
changing the source layouts. Then upload all files from exactly one skin folder
to the panel filesystem root, select `/pages.jsonl` as the startup layout, and
restart the panel. The emulator sends NanoELS its startup notification after
the layout loads.

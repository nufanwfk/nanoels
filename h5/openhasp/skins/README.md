# NanoELS openHASP skins

This directory contains complete 800 × 480 panel bundles for the
`nextion-emulation-with-uart` openHASP branch. Each skin keeps NanoELS's
controller-facing names in `comment` and its Nextion touch identities in
`tag.nextion_page` / `tag.nextion_id`. Live fields and actions use NanoELS's
Nextion-compatible interface. The modern skin's diameter/radius views and live
increment-unit label require the corresponding `local/ui` firmware update.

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
to the panel. All three skins use actual panel captures, preserved
during regeneration. The preview renderer has been left alone.

With the spindle UI firmware from `local/ui`, tap speed to cycle RPM, surface
readout, CSS and PWM. Enter a number first to apply a speed request. Suffixes M/F
mean m/min or SFM, C indicates CSS, and % indicates PWM. Surface speeds use
whole numbers. Requested values appear in the skin's preview colour for 1.5
seconds using standard Nextion `.pco` assignments. Hidden `tSpeedPreview` and
`tSpeedNormal` labels define each skin's speed colours.
For known diameter entry, type `25000` for 25.000 mm (or `1000` for 1.000 inch),
then tap X, X / dia, or the modern dia button. The idle status shows diameter.

The modern skin's dia/rad controls use IDs 200/201 to select workpiece diameter
or radius on X, using the retained diameter reference. A pending known-diameter
entry can be applied through dia. The extra `tStepUnit` field receives live
mm/in units, including inches while TPI is selected. Coordinate zeroing or
coordinate entry returns to the ordinary X coordinate view, which is also the
startup view. Axis movement and limit distances use radial coordinates.

The modern skin reserves touch IDs 202–205 for future abs/inc, misc and reset
support. Names and event meanings are listed in its bundle README.
The screenshot previews predate these controller compatibility updates.

Run `python3 tools/generate_skins.py` from the `openhasp` directory after
changing the source layouts. Then upload all files from exactly one skin folder
to the panel filesystem root, select `/pages.jsonl` as the startup layout, and
restart the panel. The emulator sends NanoELS its startup notification after
the layout loads.

All skins include DIAMOND on the mode menu, using Nextion page 1 / component 28.
Its additional setup steps use the existing keypad and status field.

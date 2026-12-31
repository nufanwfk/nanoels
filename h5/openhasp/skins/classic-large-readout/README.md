# Classic large-readout

800 × 480 openHASP skin inspired by collection #1, GeckoSub’s classic Nextion screenset. It uses the Nextion-emulation UART contract. It omits optional Y-axis controls.

Upload every file in this directory to the panel filesystem root, select `/pages.jsonl` as the startup layout, and restart the panel.

The hidden `tSpeedPreview` and `tSpeedNormal` labels are for a later version of the firmware. They define the colours for a requested speed and the normal speed, through standard Nextion `.pco` references.

DSEG7 Classic Bold is used at 72 px for X/Z, 28 px for speed (including mode suffixes), and 16 px for limits. Lexend Regular uses separate sizes for labels, status, units, run/stop and the 70 px number keys. The pitch uses 16 px monospace text in a widened field for aligned thread names and one-digit starts. The bitmap fonts have 8-bit antialiased coverage.

The bottom number row, four-way X/Z jog cluster, amber pitch controls and vertical stop/run buttons follow collection #1. The gray X / dia button applies a pending keypad diameter or enables/disables X when no number is entered. Y, spindle turns/angle and the original firmware-only long-press functions are omitted. The existing mode page remains available.

The preview.png is a capture from the panel and is preserved during regeneration.

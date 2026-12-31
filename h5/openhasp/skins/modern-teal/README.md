# Modern teal

800 × 480 openHASP skin inspired by collection #3, GeckoSub’s teal LVGL redesign preview. It uses the Nextion-emulation UART contract. It omits optional Y-axis controls.

Upload every file in this directory to the panel filesystem root, select `/pages.jsonl` as the startup layout, and restart the panel.

The hidden `tSpeedPreview` and `tSpeedNormal` labels are for a later version of the firmware. They define the colours for a requested speed and the normal speed, through standard Nextion `.pco` references.

This rebuild follows collection #3's header groups, X/Z limit controls, middle jog column, right-hand keypad and bottom start/stop strip. Rajdhani Bold/Medium provide separate sizes for coordinates, keycaps, limits and labels, with Lexend for the small footer. Font identification is a visual match to the preview; all generated fonts use 8-bit antialiased coverage.

The widened pitch readout uses 16 px monospace text for aligned thread names and one-digit starts.

### Future NanoELS controls

The following momentary controls transmit Nextion page 0 press/release events. Their IDs are reserved by this skin and unused in the current H5 key table. They do not perform local machining logic or change controller state.

| Name | Nextion component ID | Intended future action |
| --- | --- | --- |
| `bAbsolute` | 202 | Request absolute coordinates |
| `bIncremental` | 203 | Request incremental coordinates |
| `bMisc` | 204 | Request the future miscellaneous workflow |
| `bReset` | 205 | Request the future reset workflow; semantics remain to be defined |

`bDiameter` (component 200) and `bRadius` (201) are for showing X as a diameter or radius, and `tStepUnit` is for the unit of the step. The firmware doesn't have these functions yet.

The abs highlight reproduces the reference's default appearance and awaits controller state handling. Existing axis, limit, jog, pitch, keypad and start/stop touch identities remain intact.

The preview.png is a capture from the panel and is preserved during regeneration.

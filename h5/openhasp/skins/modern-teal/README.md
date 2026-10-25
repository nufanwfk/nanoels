# Modern teal

800 × 480 openHASP skin inspired by collection #3, GeckoSub’s teal LVGL redesign preview. It uses the Nextion-emulation UART contract. It omits optional Y-axis controls.

Upload every file in this directory to the panel filesystem root, select `/pages.jsonl` as the startup layout, and restart the panel.

This rebuild follows collection #3's header groups, X/Z limit controls, middle jog column, right-hand keypad and bottom start/stop strip. Rajdhani Bold/Medium provide separate sizes for coordinates, keycaps, limits and labels, with Lexend for the small footer. Font identification is a visual match to the preview; all generated fonts use 8-bit antialiased coverage.

### Future NanoELS controls

The following momentary controls transmit Nextion page 0 press/release events. Their IDs are reserved by this skin and unused in the current H5 key table. They do not perform local machining logic or change controller state.

| Name | Nextion component ID | Intended future action |
| --- | --- | --- |
| `bDiameter` | 200 | Request diameter X readout |
| `bRadius` | 201 | Request radius X readout |
| `bAbsolute` | 202 | Request absolute coordinates |
| `bIncremental` | 203 | Request incremental coordinates |
| `bMisc` | 204 | Request the future miscellaneous workflow |
| `bReset` | 205 | Request the future reset workflow; semantics remain to be defined |

`tSurfaceSpeed` is a text-only surface-speed field; its physical units and calculation belong to future controller support. `tStepUnit` is the increment-unit label. Both accept the existing `name.txt="text"` UART instruction without emulator changes. The demo supplies `134` and `mm` respectively.

The dia/abs highlights reproduce the reference's default appearance. They are not acknowledgements of a live controller mode, and remain unchanged on a press until future state handling is implemented. Existing axis, limit, jog, pitch, keypad and start/stop touch identities remain intact.

The preview.png is a capture from the panel and is preserved during regeneration.

# Modern teal

800 × 480 openHASP skin inspired by collection #3, GeckoSub’s teal LVGL redesign preview. It uses the Nextion-emulation UART contract. It omits optional Y-axis controls.

Upload every file in this directory to the panel filesystem root, select `/pages.jsonl` as the startup layout, and restart the panel.

Requested speeds use light purple for 1.5 seconds. The hidden `tSpeedPreview` and `tSpeedNormal` labels define this skin's preview and normal speed colours through standard Nextion `.pco` references.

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

`bDiameter` sends Nextion page 0 / component 200 to select the retained-diameter X readout. Type the known diameter first, then tap dia to apply it and select that view. `bRadius` sends component 201 and shows half the retained diameter on X. The speed field uses live `tRPMVal` updates and page 0 / component 8 to cycle modes or apply keypad speed entry. `tStepUnit` receives the current increment units from NanoELS. These fields require the matching `local/ui` firmware update. X zeroing or coordinate entry returns to the coordinate view, which is also the controller's startup view.

The abs highlight reproduces the reference's default appearance and awaits controller state handling. Existing axis, limit, jog, pitch, keypad and start/stop touch identities remain intact.

The preview.png is a capture from the panel and is preserved during regeneration.

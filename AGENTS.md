# Instructions for coding agents

This is firmware for real lathes. A mistake can break a tool or hurt someone. These rules are for the H5 controller in `h5/`.

## Safety

- Don't upload firmware or move a machine without a clear yes from the user, each time.
- Compiling, desktop tests and simulations don't show that something works on a lathe. Say what was tested and how, and what wasn't.
- Keep existing behavior, including G-code programs that already work, unless the user asks for a change.

## Motion

- The spindle can slow down, stop or turn back at any time, also during a cut. Feeds per turn follow its measured angle, never an assumed speed.
- Modes ask for moves through `axis_motion.h`, and G-code through `path_motion.h`. They don't make steps themselves.
- `threading.h` has straight threads and DIAMOND. Tapered threads are in `modeTurn()` in `h5.ino`.
- A request has to end within the stops, which is up to the mode. In GCODE the stops are only checked before the program starts.
- Z, X and Y use the same code. Put differences between them in settings, not in special cases for one axis.
- Count the steps that were really made, not the planned ones.
- WiFi, the screen and saving must never hold up the motion.

## Screen

- Everything has to work on a real Nextion. openHASP panels emulate one, so don't send commands that only openHASP knows.
- Names and numbers of fields and buttons are fixed. See [the screen's protocol](h5/DISPLAY_ADAPTER.md) and [the list](h5/openhasp/field-map.md).

## Settings and saving

- The defaults in `h5.ino` are for everyone. Values for one lathe belong in the `Settings` of the Web UI.
- Save values that belong together with `saved_changes.h`, so that a power cut can't leave only some of them.

## Building

- See [how to compile](h5/docs/firmware.md#compile-the-firmware). The firmware has to fit the default partition scheme.
- After a change to the web page in `h5.ino` or to the version number, run `python3 compress_web_page.py` in `h5/`. Otherwise compiling stops with an error. Do this after merging branches too.
- Leave PSRAM off. Its pins are used for the steps of Z and the keyboard.
- After a change to the screen or its protocol, run `python3 h5/tests/run_display_tests.py`. After a change to a skin, run `python3 -B h5/openhasp/tools/validate_skin.py --pages <its pages.jsonl>`.

## Documentation

- Each mode has a page in `h5/docs/modes/`. If its steps, messages or limits change, update the page and its diagram.
- Write short, clear sentences for people who use a lathe. Give measurements in mm and inches.

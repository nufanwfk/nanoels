# H5 display

H5 speaks the Nextion protocol, on **Serial1, 115200 baud, 8N1, RX GPIO44 / TX GPIO43**. The screen can be a Nextion, or an
openHASP panel whose firmware emulates one. H5 doesn't know the difference, and there is nothing to select. These are H5
pins, not those of a panel.

`openhasp/` has an 800 × 480 layout for openHASP, tested on the Elecrow CrowPanel Advance 5.0-HMI ESP32 AI Display
(model DIS02050A). The panel needs the `nextion-emulation-with-uart` branch from [nufanwfk's fork of openHASP](https://github.com/nufanwfk/openHASP/tree/nextion-emulation-with-uart). It isn't part of an
official openHASP release, nor of this repository. Other panels from the
[openHASP hardware list](https://openhasp.haswitchplate.com/0.7.0/hardware/) should work if they
have 800 × 480 pixels and enough memory for the fonts and images.

H5 once had a second protocol for openHASP, with its own panel extension. It was removed on 2026-12-29. A
`displayType` that is still saved is ignored.

## H5 to panel

Every command ends in three `FF` bytes: `<name>.txt="<value>"`, `page 0` or `page 1`, and `play 0,0,0` for a beep. A command that
doesn't fit the 1024-byte buffer isn't sent at all. The keypad and display tasks take turns with a mutex, also for TFT uploads.

## Panel to H5

| Frame, each with `FF FF FF` after it | Meaning |
| --- | --- |
| `65 <page> <component> <1 or 0>` | Pressed or released |
| `88` | The panel has started. Noise before it doesn't matter |
| `66 <page>` | Its page. Not used |

Anything else is ignored. Pages are 0 and 1. `openhasp/mapping.json` lists the names, components and actions.

After `88`, H5 shows the page it remembers and sends every value again. It doesn't change the mode, positions, spindle
or ON/OFF. A release that gets lost while a button is held can't be made up for.

## Panel logging and performance

Build the openHASP panel firmware with `HASP_LOG_LEVEL=LOG_LEVEL_INFO`.
openHASP defaults to `LOG_LEVEL_TRACE`, which logs each incoming command.
Synchronous diagnostic output can block command processing and display refreshes,
even when the diagnostic console uses a separate UART from the H5 link.
In testing, this caused receive-buffer overflows, lost commands and corrupted
widget text when command fragments were joined after bytes were dropped.

Append this flag to the panel's existing PlatformIO `build_flags` (for a local
override, use `[override]` in `platformio_override.ini`), preserving its other
flags:

```ini
    -D HASP_LOG_LEVEL=LOG_LEVEL_INFO
```

Rebuild and reflash the panel. This is an existing openHASP compile-time setting;
no logging code patch is required. INFO retains informational messages, warnings
and errors while excluding TRACE, VERBOSE and DEBUG output. This setting belongs
to the panel build, not the NanoELS controller build.

An instrumented CrowPanel test sent all 18 text fields 10 times per second for
30 seconds: 5,400 commands, 88,800 bytes, at 115200 baud. The same workload
produced:

| Measurement | Default TRACE | INFO |
| --- | --- | --- |
| Commands dispatched | 2,552 / 5,400 | 5,400 / 5,400 |
| Ordered command checksum | Mismatch | Match |
| Buffer-full / FIFO-overflow events | 33 / 362 | 0 / 0 |
| Mean command processing time | 10.46 ms | 1.06 ms |
| Longest interval between LVGL handler starts | 802 ms | 157 ms |

All 18 final widget values matched with INFO. These are measurements of this
workload on the tested panel, not a maximum throughput rating or a measurement
of physical display latency.

## Skin contract validation

`openhasp/mapping.json` defines the versioned baseline for local panel skins.
Version 1 has no required output fields and requires only the `mStop` control
at `p1b23`. It must be visible, enabled, clickable, momentary, and have no
local `action`; all other output fields and controls are optional. Canonical
component IDs and meanings are permanent, while skins may add unknown IDs.
Panel assets are skin-local and a skin change occurs through a reload/restart,
not live switching. Run the standard-library validator before loading a skin:

```sh
python3 h5/openhasp/tools/validate_skin.py --pages /path/to/pages.jsonl
```

Runtime skin identity and contract-version negotiation are outside version 1.

## Tests

```sh
python3 -B h5/openhasp/tools/validate_skin.py
python3 -B h5/openhasp/tests/test_validate_skin.py
python3 h5/tests/run_display_tests.py
```

The last one needs a C++11 compiler (`CXX` and `CXXFLAGS` can change it). It runs H5's own display functions with a fake serial port: every
text field and button of `openhasp/mapping.json`, damaged frames, the refresh after a restart, and silence during a TFT upload. Tests on
a computer say nothing about timing or a real panel.

Do not enable OPI PSRAM on H5. Although the ESP32-S3R8 contains 8 MB of Octal
PSRAM, its GPIO35–37 bus pins are already used by H5 for `Z_STEP`, keyboard
clock and keyboard data. Enabling PSRAM caused a watchdog reset loop. A Web UI
application upload does not replace the partition table, so its build must also
retain the partition scheme already installed on the controller.

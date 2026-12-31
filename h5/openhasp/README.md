# NanoELS H5 skins for openHASP

Three 800 × 480 panel bundles for the [`nextion-emulation-with-uart` branch](https://github.com/nufanwfk/openHASP/tree/nextion-emulation-with-uart) of
[nufanwfk's openHASP fork](https://github.com/nufanwfk/openHASP). It isn't part of an official openHASP release. See
[Choose a screen](../docs/screens.md) for pictures, how to install them, and [other panels](../docs/screens.md#other-panels) with 800 × 480
pixels that should work:

- [NanoELS H5 default](skins/nanoels-h5-default/)
- [Classic large-readout — collection #1](skins/classic-large-readout/)
- [Modern teal — collection #3](skins/modern-teal/)

Each bundle includes fonts, images, `pages.jsonl`, and an actual panel capture
named `preview.png`. See the [skin collection](skins/README.md) for the UART
conventions and the modern skin's reserved future controls. These assets use
the controller's existing Nextion protocol, so the NanoELS firmware needs no
change.

The source layouts and static UART demo are in `tools/`. Regeneration reads
the reference layout in `panel-files/` and the licensed fonts in
`font-sources/`. It requires Pillow and a sibling `openHASP` checkout containing
`tools/prepare_skin.py` from `nextion-emulation-with-uart`, including that tool's
font-converter dependencies. Existing panel captures are preserved. The demo
requires pyserial.

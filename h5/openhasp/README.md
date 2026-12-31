# NanoELS H5 skins for openHASP

Three 800 × 480 panel bundles for openHASP's
`nextion-emulation-with-uart` branch:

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

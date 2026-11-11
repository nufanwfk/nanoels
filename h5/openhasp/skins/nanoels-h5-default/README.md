# NanoELS H5 default

800 × 480 openHASP skin inspired by the current NanoELS H5 reference layout. It uses the Nextion-emulation UART contract.

Upload every file in this directory to the panel filesystem root, select `/pages.jsonl` as the startup layout, and restart the panel.

Requested speeds use light purple for 1.5 seconds. The hidden `tSpeedPreview` and `tSpeedNormal` labels define this skin's preview and normal speed colours through standard Nextion `.pco` references.

The pages.jsonl is an exact copy of the current panel-files/pages.jsonl reference layout. Pitch, speed and status use 32 px text, and units use 40 px text.

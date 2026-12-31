# Firmware

How to install and update the firmware of the controller and the layout of its screen.

**There is no ready-made firmware file for these pages yet.** They describe all new functions together, but in the source code these are still in separate branches. The [original firmware](https://github.com/kachurovskiy/nanoels/tree/main/h5) doesn't have all of them.

So for now you compile the firmware yourself:

1. [Compile the firmware](#compile-the-firmware).
2. [Install it the first time](#install-it-the-first-time) over USB, or [update it](#update-it) over WiFi.
3. For a Nextion screen, [upload the layout](#upload-the-screen), [h5.tft](../screen/h5.tft).

## Compile the firmware

- Install the [Arduino IDE](https://docs.arduino.cc/software/ide-v2)
- Add `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json` in [Preferences as "Additional board manager URLs"](https://github.com/kachurovskiy/nanoels/assets/517919/dcc023e6-20fc-4284-ba56-d466dbe4ce53)
- Install `esp32` [via Board Manager](https://github.com/kachurovskiy/nanoels/assets/517919/094d00ff-1e51-4f26-bb81-aa4ad42bde2a)
  - If you get a `DEADLINE_EXCEEDED` error while installing `esp32`, [see this post for a workaround](https://forum.arduino.cc/t/ide-2-3-7-now-gives-error-4-deadline-exceeded/1422321/2)
- Install `PS2KeyAdvanced` and `WebSockets` via Arduino IDE Library Manager
- Download the source code of the version that you want: open its branch on GitHub, and choose `Code > Download ZIP`. Unzip it, go to the `h5` directory and open the `h5.ino` file in the Arduino IDE
- Check the top constants only if you need to change firmware defaults. Encoder, Z/X/Y axis, handwheel, manual stepping, and joystick parameters can usually be changed later in the Web UI `Settings`; PS/2 keyboard mapping can be changed in the Web UI `Keyboard` section.
- Only if you change the web page in `h5.ino` or the version number: run `python3 compress_web_page.py` in the `h5` directory before compiling. It makes `web_page.h`, the compressed page that the firmware contains. Otherwise compiling stops with `Web UI data has changed`. Without Python, set `WEB_PAGE_COMPRESSED` to `false` in `h5.ino`, which makes the firmware about 109 KB larger
- Select `ESP32S3 Dev Module` as the device at the top
- Leave PSRAM disabled. H5 uses GPIO35 for `Z_STEP` and GPIO36/37 for the PS/2 keyboard; those pins are also the ESP32-S3R8 Octal-PSRAM bus, so enabling OPI PSRAM prevents reliable boot.
- For updates through the Web UI, keep the partition scheme that is already on the controller. To change it, install the firmware over USB
- Press `Verify` to check that it compiles

## Install it the first time

Do this before you solder the ESP32 onto the PCB:

1. Connect a USB cable to the `COM` port of the ESP32, not to its `USB` port.
2. In the Arduino IDE, choose `ESP32S3 Dev Module` as the device at the top, and the COM port that appeared when you connected the cable.
3. Press `Upload`. This installs everything that a new ESP32 needs.

## Update it

1. In the Arduino IDE, use `Sketch > Export Compiled Binary`. The files are then in the folder `build/esp32.esp32.esp32s3`.
2. Stop the controller. Open the `Updates` tab of the [Web UI](web-ui.md).
3. Under `ESP32 Firmware Upload`, choose `h5.ino.bin`, **not** `h5.ino.merged.bin` or one of the other files.
4. Keep the page open until the upload is done. The controller then restarts by itself.

You can also update over USB, as for the first time. Your settings stay. After an update from an old version, check the [speeds and the acceleration](motion.md#speeds-and-acceleration) of the axes.

## Upload the screen

This is only for Nextion screens. For a panel with openHASP, see [Choose a screen](screens.md#put-a-skin-on-the-panel).

1. Stop the controller, and power it from the `POWER` terminal. USB isn't enough for the screen.
2. Open the `Updates` tab of the [Web UI](web-ui.md). For a new controller, see [the first time](web-ui.md#the-first-time).
3. Leave `First upload / factory display` checked for a new Nextion. Uncheck it if the screen already shows the H5 layout.
4. Under `Nextion TFT Upload`, choose [h5.tft](../screen/h5.tft).
5. Keep the page open until the upload is done and the screen restarts.

### With a MicroSD card

Use this only if the upload over WiFi doesn't work.

1. Format an empty MicroSD card 32 GB or smaller as FAT32.
2. Copy [h5.tft](../screen/h5.tft) to the card.
3. Insert the card into the Nextion display.
4. Connect 5V power supply to the `POWER` terminal and wait for the screen to report that flashing has finished.
5. Disconnect the power and remove the card.

## Troubleshooting

- Arduino IDE doesn't detect NanoEls H5: try a different USB cable
- Arduino IDE fails to upload the sketch: make sure you plugged the extension into the `COM` port, **not** the `USB` port on the ESP32
- WiFi firmware upload fails with an OTA partition or space error: upload over USB after selecting an OTA-capable partition scheme. USB is also required when changing the partition scheme.
- Not sure which COM port is NanoEls H5: unplug it, check the list of available ports in Arduino IDE, plug H5 in, see new port that appeared is H5
- `ImportError: No module named serial` error on Linux: try `sudo apt install python3-serial`

The compiled firmware contains Arduino and ESP32 components of others. See [the notices](../THIRD_PARTY_NOTICES.md) for their licenses.

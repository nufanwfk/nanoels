# Firmware

How to install and update the firmware of the controller and the layout of its screen.

| File | For |
|---|---|
| `h5.ino.YYYYMMDD.merged.bin` | A new ESP32, over USB. It has everything in it, and replaces everything |
| `h5.ino.YYYYMMDD.bin` | Updates over WiFi |
| [h5.tft](../screen/h5.tft) | The layout of a Nextion screen |

The `.bin` files are in the [h5 folder](..). `YYYYMMDD` is the date. **They can be older than the source code and these pages.** If something that is described here is missing, [compile the firmware](#compile-it-yourself) yourself.

## Install it the first time

Do this before you solder the ESP32 onto the PCB:

1. Connect a USB cable to the `COM` port of the ESP32, not to its `USB` port.
2. Open [Espressif esptool-js](https://espressif.github.io/esptool-js/) in Chrome, and connect.
3. Upload `h5.ino.YYYYMMDD.merged.bin` at address `0x0`.

<img width="576" height="342" alt="flash-bin" src="https://github.com/user-attachments/assets/a00a95b2-daf2-4631-ba0e-231ae8a523f7" />

## Update it

1. Stop the controller. Open the `Updates` tab of the [Web UI](web-ui.md).
2. Under `ESP32 Firmware Upload`, choose `h5.ino.YYYYMMDD.bin`, **not** the file with `merged`.
3. Keep the page open until the upload is done. The controller then restarts by itself.

Your settings stay. After an update from an old version, check the [speeds and the acceleration](motion.md#speeds-and-acceleration) of the axes.

## Upload the screen

This is only for Nextion screens. For a panel with openHASP, see [its own page](../openhasp/README.md).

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

## Compile it yourself

You only need this to change the source code, or to get something that isn't in the `.bin` files yet.

- Install the [Arduino IDE](https://docs.arduino.cc/software/ide-v2)
- Add `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json` in [Preferences as "Additional board manager URLs"](https://github.com/kachurovskiy/nanoels/assets/517919/dcc023e6-20fc-4284-ba56-d466dbe4ce53)
- Install `esp32` [via Board Manager](https://github.com/kachurovskiy/nanoels/assets/517919/094d00ff-1e51-4f26-bb81-aa4ad42bde2a)
  - If you get a `DEADLINE_EXCEEDED` error while installing `esp32`, [see this post for a workaround](https://forum.arduino.cc/t/ide-2-3-7-now-gives-error-4-deadline-exceeded/1422321/2)
- Install `PS2KeyAdvanced` and `WebSockets` via Arduino IDE Library Manager
- Download [this repository](https://github.com/kachurovskiy/nanoels/archive/refs/heads/main.zip), unzip, go to `h5` directory and open `h5.ino` file in the Arduino IDE
- Check the top constants only if you need to change firmware defaults. Encoder, Z/X/Y axis, handwheel, manual stepping, and joystick parameters can usually be changed later in the Web UI `Settings`; PS/2 keyboard mapping can be changed in the Web UI `Keyboard` section.
- Only if you change the web page in `h5.ino` or the version number: run `python3 compress_web_page.py` in the `h5` directory before compiling. It makes `web_page.h`, the compressed page that the firmware contains. Otherwise compiling stops with `Web UI data has changed`. Without Python, set `WEB_PAGE_COMPRESSED` to `false` in `h5.ino`, which makes the firmware about 109 KB larger
- Select "ESP32S3 Dev Module" as device at the top, pick the COM port that appears when you connect the device with a USB cable
- Leave PSRAM disabled. H5 uses GPIO35 for `Z_STEP` and GPIO36/37 for the PS/2 keyboard; those pins are also the ESP32-S3R8 Octal-PSRAM bus, so enabling OPI PSRAM prevents reliable boot.
- For application-only uploads through the H5 Web UI, keep the partition scheme already installed on the controller. Changing the partition scheme requires a full merged-image USB flash; uploading only `h5.ino.bin` does not replace the partition table.
- Upload the sketch to your H5 controller, or use `Sketch > Export Compiled Binary` to create `.bin` files

The files are then in the folder `build\esp32.esp32.esp32s3`. Use `h5.ino.bin` to [update](#update-it), and `h5.ino.merged.bin` for a [new ESP32](#install-it-the-first-time).

### Troubleshooting

- Arduino IDE doesn't detect NanoEls H5: try a different USB cable
- Arduino IDE fails to upload the sketch: make sure you plugged the extension into the `COM` port, **not** the `USB` port on the ESP32
- WiFi firmware upload fails with an OTA partition or space error: upload over USB after selecting an OTA-capable partition scheme. USB is also required when changing the partition scheme.
- Not sure which COM port is NanoEls H5: unplug it, check the list of available ports in Arduino IDE, plug H5 in, see new port that appeared is H5
- `ImportError: No module named serial` error on Linux: try `sudo apt install python3-serial`

The `.bin` files contain Arduino and ESP32 components of others. See [the notices](../THIRD_PARTY_NOTICES.md) for their licenses.

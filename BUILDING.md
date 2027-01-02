# Building StickDesk

For changing, building and publishing the firmware. To only install it, use the [install page](https://ptyskju.github.io/StickDesk/).

## Build it yourself

Arduino IDE, board **ESP32S3 Dev Module** with esp32 core 3.3.13:

- USB CDC On Boot: Enabled, USB Mode: Hardware CDC and JTAG
- Flash Size: 8MB, Partition Scheme: 8M with spiffs, PSRAM: OPI PSRAM
- Libraries: M5Unified 0.3.3, M5GFX 0.3.3, NimBLE-Arduino 2.6.1

`python3 tools/deps.py` shows which of these have a newer version. The [Dependencies workflow](https://github.com/ptyskju/StickDesk/actions/workflows/deps.yml) runs it every Monday and opens an issue when something newer comes out. Close the issue to ignore those versions. If a version can't be looked up, the run fails. GitHub switches weekly runs off after 60 days without activity in the repository, and mails you about it.

Or with arduino-cli:

```
arduino-cli compile -b esp32:esp32:esp32s3:CDCOnBoot=cdc,USBMode=hwcdc,FlashSize=8M,PartitionScheme=default_8MB,PSRAM=opi StickDesk
```

This gives you both TV remotes in one firmware. To leave one out, add `--build-property "compiler.cpp.extra_flags=-DDESK_CAST=0"` (only Google TV) or the same with `-DDESK_GTV=0` (only Chromecast).

The web pages are in `web/`. After changing one, run `python3 tools/pack.py`, which compresses them into `StickDesk/pages.h`. Fonts and Nixie digits are stored compressed too, and unpacked into PSRAM when first drawn. The workflow also leaves out the Bluetooth role StickDesk doesn't use, see [firmware.yml](.github/workflows/firmware.yml).

To see what that costs, open a serial monitor and send `k`: `wek` is how long the last wake took, `letters` the part of it spent unpacking.

Two files keep the firmware small, also when you build it in the Arduino IDE:

- `StickDesk/build_opt.h` holds compiler options for StickDesk, the core and the libraries. It leaves out C++ exceptions, which nothing here uses. It may only contain options, no comments. After changing it, build in an empty folder: the Arduino tools don't see that older parts are out of date.
- `StickDesk/lean.cpp` keeps out parts of Espressif's libraries that StickDesk never reaches, such as dial-up networking and error texts nobody gets to see. If the linker reports `multiple definition` after an update of the core, delete the functions it names from that file; the real ones come back by themselves. Should Wi-Fi, the screen or infrared act up after such an update, try a build without this file.

The comments in the source are in Dutch. Texts on screen look like `TR("Nederlands","English","Polski")` and live mostly in `ui.cpp`; those of the web pages are in `web/`. Letters a language needs that the fonts lack are added with `python3 tools/glyphs.py`. The pixel letters of the theme Oldschool are drawn in `tools/pixfont.py` and its icons in `tools/pixicons.txt`; after changing one, run `python3 tools/pixfont.py`.

The previews on the settings page are in `docs/previews/`, drawn by StickDesk's own code. After changing how a face or app looks, run `python3 tools/preview.py`. It needs g++, zlib, Pillow and the M5GFX library. They are only online after a push to `main`.

## Test it without a StickDesk

`tests/run.py` compiles StickDesk's own code for a PC and runs it on an emulated StickS3: the power chip, motion sensor, buttons, display chip, flash, Wi-Fi, Bluetooth, infrared and deep sleep. Time is virtual, so a whole night takes a fraction of a second. It needs Linux, g++ 13 or later, zlib, libcjson (`sudo apt install libcjson-dev`) and the M5GFX and M5Unified libraries.

```
python3 tests/run.py                        # everything
python3 tests/run.py timer -t "after sleep" # one file, and only tests with this in their name
python3 tests/run.py --san                  # also look for memory errors
python3 tests/gif.py --bg all --turn 90 0   # a GIF of the moving backgrounds while StickDesk is turned
```

`--libs` points to the folder with the libraries if they aren't in `~/Arduino/libraries`. Each `tests/test_*.cpp` covers one app or subject; [tests/emu/emu.h](tests/emu/emu.h) shows what a test can do, and `tests/test_battery.cpp` prints what a day costs. The currents in there are estimates: good for comparing two versions, not for predicting battery life. What only a real StickDesk can show still has to be tried on one.

## Builds and releases

The [Firmware workflow](https://github.com/ptyskju/StickDesk/actions/workflows/firmware.yml) compiles the sketch and publishes the [install page](https://ptyskju.github.io/StickDesk/). It runs on every push to `main`, which includes merged pull requests. To run it by hand, open the workflow and press **Run workflow**. A run from another branch only builds; it doesn't publish.

One-time setup:

1. **Actions** tab: enable workflows. GitHub turns them off on forks.
2. **Settings, Pages, Build and deployment, Source**: choose **GitHub Actions**.

### The offline copy
`tools/site.py` runs when the site is published. It writes `version.json` (version, and name, size and SHA-256 of every firmware file) and gives `docs/sw.js`, the service worker, its list of files. The test page is never saved.

**If a release breaks the page:**

- **For yourself:** open https://ptyskju.github.io/StickDesk/?nosw. If that doesn't help, clear the data of `ptyskju.github.io` in your browser's site settings.
- **For everyone:** copy `tools/sw-off.js` over `docs/sw.js` and merge that into `main`. Browsers pick it up the next time the page is opened, within about 10 minutes, and remove the worker and its copy of the page. The saved firmware stays. To switch it on again, restore `docs/sw.js`.

To test: `node --test tests/pwa.test.js` (needs Playwright and Chromium). `tests/restart.test.js` installs from the test page onto a pretend StickS3 and checks that it starts afterwards.

### Test a branch on your StickDesk
The [test page](https://ptyskju.github.io/StickDesk/test/) installs unfinished firmware from Chrome or Edge, without touching `main` or the normal install page:

- **A branch:** open the workflow, press **Run workflow**, leave **Use workflow from** on `main` and type the branch name. When the run is done, reload the test page and press **Install this build**. It is built with the ESP32 core and libraries that branch pins. There is one test build at a time. It stays until the next one, for as long as GitHub keeps the download (90 days by default).
- **A file:** choose a `stickdesk.bin` or a full image from your computer. It goes to StickDesk over USB and isn't uploaded.

### Flash by hand
Each run also has a `stickdesk-firmware` download with the .bin files: `stickdesk.bin` and the three files a stick with other firmware also needs. To flash them yourself (`pip install esptool`), with the stick already running StickDesk and keeping its settings:

```
esptool.py --chip esp32s3 write_flash 0x10000 stickdesk.bin
```

On a stick with other firmware:

```
esptool.py --chip esp32s3 write_flash 0x0 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 stickdesk.bin
```

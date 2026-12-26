![StickWatch Ptyskju version: smartwatch firmware for the M5Stack StickS3](docs/img/banner.jpg)

# StickWatch Ptyskju version

A smartwatch for the **M5Stack StickS3**, worn sideways on your wrist. Eleven watch faces, nine colour themes, moving backgrounds, defensive Wi-Fi and Bluetooth tools, a TV remote and more, in English, Dutch and Polish.

[Nederlandse uitleg](README.nl.md) · [Instrukcja po polsku](README.pl.md)

This is a fork of [StickWatch by Badwordz](https://github.com/Badwordz/StickWatch).

![The eleven watch faces](docs/img/faces.gif)

## Changes from main project

Compared with [StickWatch by Badwordz](https://github.com/Badwordz/StickWatch) 1.1.0:

| | Main project | This version |
|---|---|---|
| **Settings** | On the watch, plus a few on the Wi-Fi pairing page | Also in your browser, over the watch's own Wi-Fi or your home Wi-Fi |
| **Menu and watch faces** | All functions and faces always shown | Turn off the functions and faces you don't use |
| **Chromecast** | Not available | Play, pause, skip and stop over Wi-Fi |
| **Pomodoro** | Not available | Work and break timer with three presets you can change in the browser |
| **Dice** | Not available | One die, two dice, a coin or a number from 1 to 100 |
| **Buttons** | One fixed layout | Two [button sets](#buttons): `default`, the same as the main project, and `ptyskju-variation` |
| **Wi-Fi pairing page** | Also asks for alarm, step goal, language, clock and location | Only asks for the network, the rest is on the settings page |
| **Watch faces and themes** | Nine faces, eight themes | Two more faces, Twin console and Systems, and an LCARS theme for all faces that follow the theme |
| **Firmware builds** | Built by hand | Built by GitHub Actions, which also publishes the install page |

## Install

Open **https://ptyskju.github.io/StickWatch-Ptyskju-version/** in Chrome or Edge on a computer, choose a build and press Install. Updating this way keeps your settings if you leave "erase device" unticked.

| Build | TV remote in the menu |
|---|---|
| **Google TV** | Full remote over Bluetooth, for Google TV and Android TV |
| **Chromecast** | [Play, pause, skip and stop](#chromecast) over Wi-Fi, for any Chromecast |

Everything else is the same, including Infrared. To switch, install the other build with "erase device" unticked: your settings stay.

This replaces the firmware on your StickS3. You can always put the factory firmware back from M5Stack's website, [burner.m5stack.com](https://burner.m5stack.com/).

If the StickS3 isn't found:

- **With the button set `ptyskju-variation`:** wake the watch with KEY1, or turn it on with the power button, while it is on the USB cable. It stays awake on USB. Try again.
- **With the button set `default`, or other firmware:** hold the power button on the side for about 2 seconds until the green LED blinks. That works while the watch is off or asleep. It is then in download mode.

`ptyskju-variation` locks download mode on the power button. According to M5Stack, the power chip keeps that lock until it has no power at all, so also after you switch to `default` or install other firmware. If the firmware ever fails to start and USB doesn't find the watch, unplug it, let the battery run completely empty, and then hold the power button as above.

If the screen stays black after installing, press the power button once. What the power button does while the watch is awake depends on the button set, see [Power button](#power-button).

## Builds and releases

The [Firmware workflow](https://github.com/ptyskju/StickWatch-Ptyskju-version/actions/workflows/firmware.yml) compiles the sketch and publishes the install page above. It runs on every push to `main`, which includes merged pull requests. To run it by hand, open the workflow and press **Run workflow**. A run from another branch only builds; it doesn't publish.

One-time setup:

1. **Actions** tab: enable workflows. GitHub turns them off on forks.
2. **Settings, Pages, Build and deployment, Source**: choose **GitHub Actions**.

Each run also has a `stickwatch-firmware` download with the .bin files: `stickwatch-googletv.bin`, `stickwatch-chromecast.bin` and three that both builds share. To flash them yourself (`pip install esptool`), with the stick already running StickWatch Ptyskju version and keeping its settings:

```
esptool.py --chip esp32s3 write_flash 0x10000 stickwatch-googletv.bin
```

On a stick with other firmware:

```
esptool.py --chip esp32s3 write_flash 0x0 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 stickwatch-googletv.bin
```

## First start

1. The watch shows a QR code. Scan it with your phone to join the watch's own Wi-Fi.
2. Pick your network on the page that opens and enter the password.
3. The watch sets the time. It takes the time zone, 12 or 24 hour clock, language and a rough location from your phone.

## Settings in your browser

![The settings page: colour themes, watch faces and apps, each with a preview](docs/img/settings-page.webp)

On the watch, open **Settings, Pair Wi-Fi** and scan the QR code. In the page that opens, tap **Settings** at the top (or go to `http://192.168.4.1/settings`).

- Everything from the Settings menu is there, plus the watch face, alarm time and days, step goal and your location for sunrise and sunset and the three Pomodoro presets. Changes are saved and applied right away.
- **Look:** the page and all previews take the colours of the theme you choose.
- **Watch faces:** tap a picture to show that face now. Switch a face off and the watch skips it when you go to the next one. At least one stays on.
- **Apps:** turn off functions you don't use. They disappear from the menu on the watch. Settings itself always stays. Settings that belong to an app are right below it: the TV brand, step goal, Pomodoro presets and the background check for trackers, which keeps running when you turn off the Trackers app.
- **Previews** are loaded from this project's GitHub Pages by your phone or computer, not by the watch. Without internet, as is common on the watch's own Wi-Fi, you see simple placeholders in the theme's colours and everything else works the same.
- The page works while the watch shows the pairing screen. It closes 5 minutes after your last change.

**Over your own Wi-Fi:** once the watch is paired, open **Settings, Web** and press KEY1. The row shows the watch's IP address; type it into the browser of any device on the same network. You can go back to the clock and watch changes appear live. Press KEY1 on the row again to turn it off.

- It turns itself off 5 minutes after you last opened the page or changed something, and when you open a function that needs the radio, such as Wi-Fi scan. The watch stays awake while it is on, which costs battery.
- There is no password: while it is on, anyone on your Wi-Fi can change the watch's settings. Your Wi-Fi networks and passwords can't be seen or changed there.

## What it does

| | |
|---|---|
| **Watch faces** | Rev counter, Block, Analog, Nixie, Horizon (follows the real sunrise and sunset), Digital, Rings, Sunset, Words, and two in the style of the LCARS panels from Star Trek: Twin console and Systems |
| **Themes and digits** | Nine colour themes, LCARS among them, and eight digit styles. Red at night switches to a dim red theme from 11 pm to 7 am |
| **Moving backgrounds** | Stars, Waves, Snow, Code rain and Aurora on four of the faces. Sunset and Horizon move by themselves |
| **Wi-Fi scan** | Nearby networks and how well each is secured, including protection against fake deauth frames (PMF) |
| **Wi-Fi guard** | Listens for deauth floods and warns you |
| **Channels** | Live airtime per 2.4 GHz channel and the quietest choice |
| **BT scan** | Nearby Bluetooth LE devices |
| **Trackers** | Warns when the same Find My, SmartTag, Tile or Google tag keeps moving with you, and helps you find it |
| **Google TV** | Bluetooth remote, in the Google TV build |
| **Chromecast** | Play, pause, skip and stop whatever is being cast, over Wi-Fi, in the Chromecast build. See [Chromecast](#chromecast) |
| **Infrared** | TV remote for Samsung, LG, Sony, Philips, Panasonic, Toshiba and Hisense, and it learns other codes |
| **Sound, Memo** | Sound level meter (an estimate) and voice memos up to 5 minutes |
| **Pomodoro** | Work and break timer with three presets of your own |
| **Dice** | One die, two dice, a coin flip or a random number from 1 to 100 |
| **Steps, Stopwatch, Timer, Alarm, Battery** | The everyday things |

![Moving backgrounds](docs/img/motion.gif)

![Nine colour themes](docs/img/themes.png)

![Eight digit styles](docs/img/digits.png)

The Wi-Fi and Bluetooth tools only listen and scan. They don't attack, jam or disconnect anything.

## Buttons

KEY1 is the big front button. With the StickS3 held upright, KEY2 is on the right side and the power button on the left.

There are two button sets. Choose one on the watch under **Settings, Buttons**, or on the [settings page](#settings-in-your-browser) under **Buttons**, where a picture shows what each button does. In both sets, **hold KEY2** goes back to the clock from any other screen, unless you choose a shortcut.

**Shortcut:** **hold KEY2** can open an app of your choice from any screen, in both sets. Hold it again inside that app to go back to the clock. Or choose **Clock**: then it always goes straight to the clock. Choose it on the [settings page](#settings-in-your-browser), under **Buttons**; the watch itself only shows the current choice, under **Settings, Shortcut**. An app you turned off in the menu can still be the shortcut.

### ptyskju-variation

- **KEY1** selects, switches, starts and stops. On the clock it opens the menu. Holding it does nothing.
- **KEY2** goes to the next watch face you haven't turned off, menu item, setting or option.
- **Power button** goes back one screen. Hold it to turn the watch off.

| Where | KEY1 | KEY2 |
|---|---|---|
| Clock | menu | next watch face |
| Menu | open | next |
| Settings | change | next |
| Wi-Fi scan | details | next network, also in the details |
| BT scan | scan again | next device |
| Infrared, Google TV | send | next button (Google TV not connecting for 8 seconds: pair again) |
| Chromecast | send, choose device | next button, next device |
| Learn | | next button |
| Memo | record / stop | play |
| Stopwatch | start / stop | lap / reset |
| Timer | start / pause | other time, while it is not running |
| Pomodoro | start / stop | next preset, while it is not running |
| Dice | roll | one die, two dice, coin, 1 to 100 |
| Trackers | scan | ignore this tag |
| Wi-Fi guard, Channels | start again | |

The colour theme and digit style are in Settings.

### default

The same as the main project, including the power button.

| Where | KEY1 | Hold KEY1 | KEY2 |
|---|---|---|---|
| Clock | menu | next colour theme | next watch face (hold: shortcut, or next digit style without one) |
| Menu | open | open | next |
| Lists | next row | details (Wi-Fi) | back |
| Infrared | send | back | next button |
| Google TV | send | back (not connected: pair again) | next button |
| Chromecast | send, choose device | back | next button, next device |
| Learn | next button | next button | back |
| Memo | record / stop | play | back |
| Stopwatch | start / stop | lap / reset | back |
| Timer | start / pause | other time | back |
| Pomodoro | start / stop | next preset | back |
| Dice | roll | one die, two dice, coin, 1 to 100 | back |
| Trackers | scan | ignore this tag | back |
| Settings | change | back | next |

### Power button

While the watch is awake:

| Button set | Press | Double press | Hold |
|---|---|---|---|
| `default` | restarts the watch | off | 2 seconds: download mode |
| `ptyskju-variation` | back one screen | | 3 seconds, then release: off |

In `ptyskju-variation`, what it can do depends on the firmware of the StickS3's own power chip. The bottom line of the [settings page](#settings-in-your-browser) shows it as `PM1 hardware.firmware`. The table above is for firmware 6 and newer (December 2025). Older chips can't report a held button: there, press is back too, a **double press** turns the watch off, and holding does nothing.

While the watch is asleep or off, both sets are the same, except for holding:

| Watch is | Press | Hold, `default` | Hold, `ptyskju-variation` |
|---|---|---|---|
| Asleep (screen off) | restarts the watch, a running Pomodoro continues | 2 seconds: download mode | nothing |
| Off | on | 2 seconds: download mode | nothing |

In `ptyskju-variation`, holding never starts download mode; the web flasher does that over USB by itself, see [Install](#install). To wake a sleeping watch, use KEY1 or KEY2: that is faster than a restart.

## Chromecast

![The Chromecast screen](docs/img/chromecast.png)

Only in the Chromecast build. Controls whatever is being cast, whichever phone or app started it: play/pause, back 10 seconds, forward 30 seconds and stop casting. The last button chooses another device.

- The watch must be [paired with the same Wi-Fi network](#first-start) as the Chromecast.
- With one device it connects by itself. With more, you choose one and the watch goes straight to it next time.
- A grey button can't be used now: nothing is playing, or the app doesn't allow it. Skipping doesn't work on most live streams.
- **Stop casting** closes the app on the Chromecast.
- The first connection takes a few seconds. After that the watch remembers your router and the Chromecast, and skips searching for them.
- After 45 seconds without a button press the screen turns off, but the connection stays for 10 minutes after your last press, also when you go back to the clock. Press a button or raise your wrist to continue. This costs extra battery. Screens that need the radio, such as Wi-Fi scan, end the connection.
- For an hour after you last used a connected Chromecast, the watch already connects when you wake it. An attempt that didn't connect doesn't start that hour, and if connecting in advance fails, it stops trying until you use Chromecast again.
- While the watch is connected, the menu shows a small Chromecast icon at the top left.
- Below 15% battery the watch neither stays connected nor connects in advance.
- Tested on a real Chromecast.
- For the home button, arrows and volume on a Google TV, install the Google TV build, which works over Bluetooth.

## Pomodoro

![The Pomodoro timer](docs/img/pomodoro-timeline.png)

- **KEY1** starts and stops. After a stop it continues where it was.
- **Hold KEY1** (`ptyskju-variation`: press **KEY2** while it is stopped) for the next preset: 25/5, 50/10 or 90/15 minutes of work and break. This also resets the timer.
- **KEY2** (`ptyskju-variation`: the power button) goes back to the menu.
- The break starts by itself when the work time is up. After the break the watch waits until you press KEY1. The bar shows work on the left and the break on the right.
- Change the three presets on the [settings page](#settings-in-your-browser), under **Apps**, Pomodoro: 1 to 99 minutes each.
- The watch sleeps in between to save battery, wakes up to warn you, and shows the Pomodoro again when you wake it. On the charger the screen stays on.

## Dice

![Dice, with two dice rolled](docs/img/dice.png)

- **KEY1** rolls. A result is bright; while it rolls, and before your first roll, it is dimmed.
- **Hold KEY1** (`ptyskju-variation`: press **KEY2**) for the next option: one die, two dice, a coin (H for heads, T for tails) or a number from 1 to 100.
- The watch remembers the option and the last result until it restarts or turns off.

## Good to know

- **Tested on** one StickS3, with a Samsung UE47ES7200 (infrared, up to about 3 m), an LG TV (infrared), a Google TV and a Chromecast. The other TV brands use known codes but have not been tried.
- **Wearing it:** if the infrared LED points at your arm, turn the StickS3 around in its holder and set **Rotate screen** to the other value. This also turns raise to wake, which only works when the screen is the right way up.
- **Raise to wake** has three levels: normal, sensitive and extra (the default). It is off at night while Night mode is on. Choose a lower level if it wakes too often.
- **Steps** are counted from about 8 steps in a row, also while the watch sleeps.
- **Infrared:** point the side with the IR LED at the TV. Changing the TV brand in Settings sends that brand's power code right away, so you can see whether it matches.
- **Tracker warnings** can miss a tag or be wrong. Don't rely on them alone for your safety.
- **Themes** colour nine of the eleven faces, the menu and all apps. Nixie and Horizon keep their own colours. The digit style applies to Rev counter, Block, Horizon, Digital, Rings, Sunset, Twin console and Systems.
- **Red at night** can be turned off in Settings. Pick another theme during the night and it stays off until the next night.
- **Motion** only runs while the screen is on and costs some extra battery. In Settings you can turn it off or limit it to the charger. It stops by itself below 20%.
- **Battery life** is still being measured. The number on the Battery screen is an estimate.
- The watch only sees **2.4 GHz** Wi-Fi.
- Your Wi-Fi password is stored on the watch, unencrypted. Use Erase in the web flasher before you give the watch away.

## Build it yourself

Arduino IDE, board **ESP32S3 Dev Module** with esp32 core 3.0.2:

- USB CDC On Boot: Enabled, USB Mode: Hardware CDC and JTAG
- Flash Size: 8MB, Partition Scheme: 8M with spiffs, PSRAM: OPI PSRAM
- Libraries: M5Unified 0.3.1, M5GFX 0.3.1, NimBLE-Arduino 2.6.0

Or with arduino-cli:

```
arduino-cli compile -b esp32:esp32:esp32s3:CDCOnBoot=cdc,USBMode=hwcdc,FlashSize=8M,PartitionScheme=default_8MB,PSRAM=opi StickWatch
```

This gives you both TV remotes in one firmware. For one of the two, add `--build-property "compiler.cpp.extra_flags=-MMD -c -DSW_CAST=0"` (Google TV) or the same with `-DSW_GTV=0` (Chromecast).

The web pages are in `web/`. After changing one, run `python3 tools/pack.py`, which compresses them into `StickWatch/pages.h`. Fonts and Nixie digits are stored compressed too, and unpacked into PSRAM when first drawn. The workflow also leaves out Bluetooth roles a build doesn't use, see [firmware.yml](.github/workflows/firmware.yml).

To see what that costs, open a serial monitor and send `k`: `wek` is how long the last wake took, `letters` the part of it spent unpacking.

The comments in the source are in Dutch. Texts on screen look like `TR("Nederlands","English","Polski")` and live mostly in `ui.cpp`; those of the web pages are in `web/`. Letters a language needs that the fonts lack are added with `python3 tools/glyphs.py`.

The previews on the settings page are in `docs/previews/`, drawn by the watch's own code. After changing how a face or app looks, run `python3 tools/preview.py`. It needs g++, zlib, Pillow and the M5GFX library. They are only online after a push to `main`.

## License

MIT, see [LICENSE](LICENSE). Fonts and libraries have their own licenses, see [THIRD_PARTY.md](THIRD_PARTY.md).

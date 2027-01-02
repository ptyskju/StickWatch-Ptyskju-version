<picture>
  <source media="(max-width: 600px)" srcset="docs/img/banner-phone.png">
  <img src="docs/img/banner.png" alt="StickDesk: a desk gadget for the M5Stack StickS3">
</picture>

# StickDesk

Open-source firmware that turns the **M5Stack StickS3** into a small desk gadget: a clock, a weather station, a Pomodoro timer and a TV remote on one 1.14 inch screen. It works upright or on its side, and its magnetic back sticks to anything steel.

**[Install it from your browser](https://ptyskju.github.io/StickDesk/)** · [Changelog](CHANGELOG.md) · [Nederlandse uitleg](README.nl.md) · [Instrukcja po polsku](README.pl.md)

![The twelve clock faces, upright](docs/img/faces-upright.png)

- **Twelve clock faces** in ten colour themes. [You choose what each one shows](#settings-in-your-browser).
- **Eighteen apps:** weather with a dog that dresses for it, Pomodoro, timers, voice memos, steps and more.
- **Three TV remotes:** Google TV over Bluetooth, Chromecast over Wi-Fi, and infrared.
- **Defensive Wi-Fi and Bluetooth tools:** they warn about deauth floods and about trackers that travel with you. They only listen and scan.
- **Settings in your browser,** with previews. No account and no phone app needed.
- **In English, Dutch and Polish.**

**Where it comes from:** StickDesk started as a fork of [StickWatch by Badwordz](https://github.com/Badwordz/StickWatch), which came first and is where much of this code comes from. StickWatch turns the same StickS3 into a smartwatch. If you want to wear it, go there.

## What's in it

| | |
|---|---|
| **Clock faces** | Rev counter, Block, Analog, Nixie, Horizon, Digital, Rings, Sunset, Words, Twin console, Systems and Standby, with moving backgrounds and eight digit styles |
| **Time** | Pomodoro, stopwatch, timer, and an alarm for the days you choose |
| **Weather** | Now and the next hours, high and low, feels-like, wind and rain |
| **Remotes** | Google TV and Android TV, Chromecast, and infrared for seven TV brands. It learns other codes |
| **Counter, Dice** | Count anything, or reps in sets. Roll dice, flip a coin or draw a number |
| **Wi-Fi and Bluetooth** | Wi-Fi scan, Wi-Fi guard (deauth floods), channels, BT scan, and Trackers (Find My, SmartTag, Tile and Google tags) |
| **And** | Voice memos up to 5 minutes, sound level, steps, battery |

![Moving backgrounds, sideways](docs/img/motion.gif)

![Ten colour themes](docs/img/themes.png)

**Oldschool** is black pixels on a green screen, like a phone of around 2000, down to the icons, the letters and the button labels. The key tone and the beeps of back then are under **Settings, Sound style**, and work with every theme.

## Install

Open **https://ptyskju.github.io/StickDesk/** in Chrome on Android, or in Chrome or Edge on a computer, and press Install. To update, do the same and leave "erase device" unticked: your settings stay.

This replaces the firmware on your StickS3. You can always put the factory firmware back from M5Stack's website, [burner.m5stack.com](https://burner.m5stack.com/).

**StickS3 not found?** If it runs StickDesk, wake it with KEY1 while it is on the USB cable and try again. With other firmware, or the button set `classic`, hold the power button for about 2 seconds until the green LED blinks.

**Screen black after installing?** Press the power button once. That is normal if you held the power button to install: the chip then stays in download mode until a real restart, and the installer's restart over USB isn't one.

<details>
<summary><b>If it no longer starts and USB doesn't find it</b></summary>

The button sets `default` and `launcher` lock download mode on the power button. According to M5Stack, the power chip keeps that lock until it has no power at all, also after you switch to `classic` or install other firmware. Unplug StickDesk, let the battery run completely empty, and then hold the power button until the green LED blinks.
</details>

### Install with Launcher

[Launcher](https://github.com/bmorcelli/Launcher) by bmorcelli keeps several firmwares on one StickS3. Installing and updating StickDesk this way works on a real StickS3; voice memos have not been tried with it yet.

1. Put Launcher on the StickS3 with its [flasher page](https://bmorcelli.github.io/Launcher/). This erases StickDesk and its settings.
2. In Launcher, open **CFG** and untick **DeepSleep starts Launcher**. Otherwise it appears every time StickDesk wakes up, and running timers are lost.
3. Open **WUI** and log in at the address on the screen (`admin`, password `launcher`, unless you changed it). Under **Partitions**, press **+ SPIFFS**, enter the label `spiffs` and the size `1536`, and press **Apply Changes**. Voice memos are saved there.
4. After the restart, open the WebUI again and choose **OTA**. Pick the file from **Download .bin** on the [install page](https://ptyskju.github.io/StickDesk/), press **Start Update** once and wait.

**To update,** first delete the old StickDesk under **Partitions**, keep `spiffs` and press **Apply Changes**. Then do step 4 with the new file. There is no room for two copies, and Launcher can freeze if you skip this.

**To open Launcher,** hold KEY1 in the first 5 seconds after turning on. The normal install page overwrites Launcher.

## First start

1. Scan the QR code with your phone to join StickDesk's own Wi-Fi.
2. Pick your network on the page that opens and enter the password.
3. StickDesk sets the time and shows its address, with a QR code for the settings page.

**Only a phone?** Its hotspot works too. Leave it off, enter its name and password on that page, tick **This is a phone's hotspot**, and turn it on when StickDesk asks. It has to use 2.4 GHz: on iPhone 12 and newer, turn on **Maximize Compatibility**.

## Buttons

KEY1 is the big front button. With KEY1 below the screen, KEY2 is on the right and the power button on the left.

| | Press | Hold |
|---|---|---|
| **KEY1** | open, change, send, start or stop | back |
| **KEY2** | next | back to zero; on the clock: your shortcut |
| **Power** | screen off and on | 3 seconds: off |

You don't have to learn this. Labels show what each button does until you know them, and a ring fills up while you hold one. **Press KEY1 and KEY2 together** for a picture of everything the buttons do on that screen.

This is the set `default`. There are two more under **Settings, Buttons**:

- **`launcher`**, as in [Launcher](https://github.com/bmorcelli/Launcher): KEY1 next, KEY2 previous, hold KEY1 to select, hold KEY2 to go back.
- **`classic`**, as in StickWatch: KEY1 selects, KEY2 goes back or to the next one, hold KEY2 for the clock.

On StickS3s with older power chip firmware (before version 6), press the power button twice to turn StickDesk off in `default` and `launcher`.

## Upright or sideways

![Six apps, upright](docs/img/upright.png)

Every clock face and app has its own layout for both. With **Auto rotate** the picture turns along with StickDesk; a new install has it on. On USB power the clock stays on and dims after a minute.

## Settings in your browser

![The settings page: colour themes, clock faces and apps, each with a preview](docs/img/settings-page.webp)

On StickDesk, open **Settings, Web** and scan the QR code with a phone on the same Wi-Fi. **Location**, **Shortcut** and **Alarm time** have a code of their own that opens the page at that setting.

- **Clock faces:** tap a face to use it, or the pen next to it to choose what it shows: steps, temperature, wind, week number and more.
- **Apps:** turn off what you don't use, and set your own Pomodoro and Counter presets.
- **Wi-Fi:** StickDesk remembers up to 5 networks. Add or forget them here.

There is no password: while the page is on, anyone on your Wi-Fi can change the settings. It turns itself off 5 minutes after your last change.

## Good to know

- **Tested on** one StickS3, with a Samsung and an LG TV (infrared), a Google TV and a Chromecast. The other TV brands use known codes but have not been tried.
- **Weather** needs your location: press KEY1 in Weather and scan the code. The forecast comes from [Open-Meteo](https://open-meteo.com/) (CC BY 4.0). StickDesk sends it your location, rounded to about 1 km, and nothing else about you. Like any website, it also sees your IP address.
- **Chromecast** has to be on one of your saved Wi-Fi networks. For the arrows, home button and volume, use **Google TV**.
- **Tracker warnings** can miss a tag or be wrong. Don't rely on them alone for your safety.
- **Wi-Fi** is 2.4 GHz only, and login pages, as in a hotel, don't work.
- **Your Wi-Fi password** is stored on StickDesk, unencrypted. Use Erase in the web flasher before you give StickDesk away.
- **Your phone** is only needed for the setup. StickDesk doesn't show notifications.
- **The green LED** is on while the battery charges, and off when it is full or unplugged. Plug in a sleeping StickDesk and only the LED comes on; the screen stays off.

## Build it yourself

See [BUILDING.md](BUILDING.md) for building with Arduino, flashing by hand, testing a branch and publishing the install page. Ideas for later are in the [to-do list](TODO.md).

## License

MIT, see [LICENSE](LICENSE). The original StickWatch is by Badwordz. Fonts and libraries have their own licenses, see [THIRD_PARTY.md](THIRD_PARTY.md).

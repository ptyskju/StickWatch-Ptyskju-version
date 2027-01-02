# To do

In no particular order. *Notes say what the code already has.*

- [ ] **Try ESP32 core 3.3.13 on a real StickS3.** *StickDesk moved to it from 3.0.2, with M5Unified and M5GFX 0.3.3 and NimBLE-Arduino 2.6.1. The emulator does not contain the core, so check: sleep and its current, waking by button and wrist, Wi-Fi, pairing, the settings page, both TV remotes, trackers, Wi-Fi guard, infrared (sending and learning), sound, memos. The same goes for the 7% that `lean.cpp` and `build_opt.h` leave out. If something acts up, build without those two files first.*
- [ ] **Check the certificate of the weather service.** *`setInsecure()` in `weather.cpp`: someone on the same network could send made-up weather. The core has a certificate bundle.*
- [ ] **OTA updates** over Wi-Fi. *The `default_8MB` partition scheme already has two app slots.*
- [ ] **Choose sounds** for alarm, timer and Pomodoro. *The alarm beep is hard-coded in `desk.cpp`. The setting Sound style (`SET_STYLE`) only changes the buttons, and the owner didn't want the four beeps that were tried there.*
- [ ] **Listen to the sound style Oldschool on a real StickS3.** *The tones come from a recording, but the small speaker will make them thinner. Are 900 Hz and 1750 Hz about as loud as the click of Original (`S` in `tock()`), and does a fast press cut the tone before it without a crackle?*
- [ ] **Look at the greys of Oldschool on a real StickS3.** *Dice blinked a little: a grey was made of single points in turn, and now of blocks of 2 by 2. Are the dots of the dice, the bars in Channels and the ring in Pomodoro steady now?*
- [ ] **Snooze** for the alarm.
- [ ] **Torch**, with an SOS mode (screen at full brightness).
- [ ] **Level and inclinometer**, using the built-in BMI270.
- [ ] **More languages.** *Now EN, NL, PL through `TR(nl,en,pl)`: every new language means editing every call. Move the strings to one table per language first. The web settings page (`TX`) and `tools/preview.py` (`LANGS`) need it too.*
- [ ] **Metronome and tuner.** *Speaker and microphone are already in use.*
- [ ] **Organise the main menu**, for example into groups. *19 entries in one flat list today.*
- [ ] **Planes overhead** from [adsb.lol](https://api.adsb.lol/docs), around the saved location, over Wi-Fi.
- [ ] **Option to remove steps.** *The Steps app can already be hidden. Full removal also touches watch face pieces and tracker detection, which counts steps to tell if a tag follows you.*
- [ ] **Projector remote.** *IR sending and learning already exist.*
- [ ] **First-use wizard on the stick:** guided steps (language, button set, rotation, then Wi-Fi) and a short button tutorial. *Today first start only shows the QR code for Wi-Fi.*
- [ ] **"Use my location" button** next to the location fields on the web settings page, filled from the phone's GPS. *Browsers only share location with HTTPS pages, and the stick serves plain HTTP. Likely way round: a small HTTPS page on GitHub Pages reads the location and sends it back to the stick's page. Needs internet.*
- [ ] **Instructions for agents on adding watch faces and apps** (for example `AGENTS.md`). *Cover: where to register them (`ui.h` counts and enums, `APPS[]` in `desk.cpp`), upright and sideways layouts, all languages, the web settings page, previews (`tools/preview.py`), and migrating saved settings: `cfg.hide` is one bit per menu position, so inserting an app shifts them.*

## Launcher
From installing StickDesk with [Launcher](README.md#install-with-launcher).

**Test before release**
- [ ] **Voice memos with Launcher:** record one, play it back, and check that it survives an update. *Needs the `spiffs` partition from the README.*
- [ ] **Google TV pairing after an update through Launcher.** *Launcher manages Bluetooth pairings per app, so the pairing could get lost.*

**Fix**
- [ ] **Power button can stay locked after a crash or USB reset** with the button set `launcher`. *`pwrAwake()` in `hw.cpp` turns off the restart press in the power chip (register 0x49), and the chip remembers that. Only sleeping or turning off normally restores it.*
- [ ] **Button tips: on and off** instead of reset. *Reset is for testing. `TIPS_ALWAYS` and `TIPS_OFF` still work in `guide.h`; the setting no longer offers them.*
- [ ] **Check on the StickS3: does a press of Power wake it from sleep in `default`?** *`pwrWakes()` in `hw.cpp` lets the power chip signal a click instead of restarting. Check chip firmware 6 and older, that the press that turns the screen off doesn't wake it again, and what it draws while asleep: `g` over USB shows the battery voltage before each sleep. The chip wants to blink its LED in this state; `chargeLed()` keeps it dark, but does the chip itself rest?*
- [ ] **Check the agenda on the StickS3.** *`agenda.h` and `background()` in `desk.cpp`, tested only on the emulator. Put a book on KEY1 for an evening: does StickDesk sleep, and does the button work again within 10 minutes of lifting it? Do a press, Power, a turn of the wrist and the charger turn the screen on during a background check (`listen()` changes the interrupt mask of the power chip)? Is the amplifier off in the dark, and does the first tick still sound?*
- [ ] **Check the charging LED on the StickS3.** *`chargeLed()` in `hw.cpp`. Is it on while charging, and only then? Does it go out when full? Does plugging in wake a sleeping StickDesk with the screen off, in every button set? Does it still blink in download mode?*
- [ ] **Check the battery percentage on the StickS3.** *`batRead()` in `desk.cpp` leaves out what charging adds to the voltage. Note the percentage before plugging in, after 1 and 10 minutes, and just after unplugging: it should climb by about 1% a minute without jumps. Wi-Fi pulls the voltage down, so during Chromecast it may read a few percent too low; that isn't corrected yet. `i` over USB shows the voltage.*
- [ ] **Try `default` with people who don't know StickDesk.** *Do they get out of an app within 10 seconds without help? Do they hold KEY1 on a remote to repeat Volume and leave by accident? Does the thumb cover "Hold: Back"? Do labels come back at the right moment (`G_AGAIN`, `G_LEN` and `G_DONE` in `guide.h`)? And what does the speaker cost on battery?*
- [ ] **Say "No storage" in Memo** when the `spiffs` partition is missing. *`memoRec()` in `desk.cpp` only beeps now. Needs all three languages.*
- [ ] **Link the install page to the Launcher steps in the README.** *The answer about the .bin file in `docs/index.html` only mentions an SD card, which the StickS3 doesn't have built in.*

**Nice to have**
- [ ] **Full .bin with the memo partition included**, so nobody has to create it by hand in Launcher. *Launcher's WebUI skips a data partition that lies beyond the end of the file, so the file must reach into it.*
- [ ] **GitHub Releases** with the .bin files, so older versions stay available.
- [ ] **List StickDesk in Launcher's online catalogue or M5Burner**, to install it without a computer. *Check first whether it is already listed.*

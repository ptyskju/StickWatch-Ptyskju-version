# Changelog

Up to 1.4.0 this project was called StickWatch Ptyskju version.

## Not released yet
Longer on a battery, and every app tested on an emulated StickDesk. *Parts of it are tested on a real StickS3: turning on and off, Chromecast and infrared. The rest not yet.*
- **New theme: Oldschool.** Black pixels on a green screen, like a phone of around 2000. It has its own letters and 19 new icons, the button labels are tabs at the edge of the screen, and the help screen is a drawing of StickDesk. The menu and the apps have the same status bar as in the other themes: the app's icon (in the menu the battery), the time, and dots where there is something to go through. Dice that haven't been rolled yet are an outline with grey dots. The other themes look exactly as before.
- **New clock face: Standby**, the idle screen of such a phone: big digits, the date, your steps on the left and the battery on the right. It works with every theme.
- **Sound style**, a new setting after Sound: what the buttons sound like, Original or Oldschool, with any theme. Oldschool is one tone of 900 Hz for every button, the same one again when a hold has worked, and a high one of 1750 Hz when a button can't do anything right now. They were measured on a recording of a real phone. The timer, the alarm and Pomodoro sound as before.
- **Something lying on a button no longer empties the battery.** In a bag or under a book, a button that stayed down kept the screen on, or woke StickDesk again and again until it was empty. Now it goes to sleep, ignores that button, and checks every 10 minutes whether it is free again.
- **One agenda for everything that is due.** Timer, Pomodoro, alarm, weather, clock, trackers and the hourly step count each worked out their own moment to wake up. Now one list does, so they share a wake and can't get in each other's way.
- **Weather rests when nobody looks.** After each update that nobody saw, StickDesk waits twice as long for the next one, up to 3 hours. The forecast on the screen keeps following the clock. Look at the weather, and the time you chose applies again. Left alone, StickDesk now connects about 6 times a day instead of 33.
- **The clock is set together with the weather**, once a day, instead of connecting separately at 4 am. Without automatic weather updates it still does that at 4 am. Left on the charger it now does so too; before, the clock was never set there.
- **Searching for Wi-Fi costs less.** Away from your networks, StickDesk listens once and stops: about 2 seconds instead of 7. With a hidden network nearby it tries one of your networks each time, in turn, instead of all of them.
- **The background check for trackers follows your steps:** every 15 minutes while you walk or while a tag is new, otherwise once an hour. A tag that lies next to you on a desk isn't following you. This halves what the check costs on a day at home.
- **Chromecast stays connected for 1 minute after your last press, instead of 10.** StickDesk can't sleep while it is connected, so ten uses of two minutes cost as much as two hours of Wi-Fi. For an hour after that, a press connects it again in about 2 seconds. Want it longer? Choose 3 or 10 minutes under Chromecast on the settings page.
- **Wi-Fi guard can stop by itself on battery:** after 30 minutes, 1 hour or 2 hours without a press or an alert. You choose, on the settings page; it is off unless you turn it on, and then a full battery lasts about 2.5 hours. The next time you press a button it tells you that it stopped. On the charger it always goes on.
- **The green LED now means charging, and nothing else.** It is on while the battery charges and goes out when the charger says it is full, or when you unplug. Before, it could stay on or blink on battery, also while StickDesk slept. *Not tested on a device yet.*
- **The screen no longer stays black after turning StickDesk off and on.** The backlight came on, but without a picture, until StickDesk had slept once. Now it empties the display's supply and sleeps for 2 seconds when it starts. If you hold the button while turning it on, the LED and the backlight come on when you can let go, and then it starts. *Tested on a real StickS3.*
- **A full battery shows 100%.** Once StickDesk has seen the charger fill the battery, it shows 100% until you unplug, instead of 91 or 95%. It also learns how high your battery's voltage gets, because that differs between batteries.
- **See the real voltage.** Press KEY2 in Battery (KEY1 in `classic`) for a second page. It shows what the battery measures, every second, the voltage on the cable, at how many volts StickDesk calls your battery full, and from which voltage the percentage is worked out.
- **The LED also comes on when you turn StickDesk off and on while it charges.** It stayed dark until you plugged it in again.
- **The battery no longer jumps from 91% to 100% when you unplug.** While charging it got stuck near the end, and just after unplugging the voltage is still too high to go by. Now it keeps counting up, and for the first 10 minutes on battery it shows no more than it did on the charger.
- **Plug in a sleeping StickDesk** and the LED comes on, while the screen stays off. Any button turns the screen on.
- **Buttons work while StickDesk is busy in the background.** A press while it fetched the weather, set the clock or looked for trackers was lost. So were a turn of the wrist, the power button and the charger.
- **The alarm no longer skips a day.** It could stay silent when it fell during a voice memo, in the same second as the end of a timer, or just when the clock was set. Now it rings as soon as it can, up to 10 minutes late. An alarm set to a time that has just passed waits for the next day.
- **Setting the clock no longer changes what is running.** Timer, Pomodoro and Stopwatch go on counting correctly when the time on the network turns out to be different.
- An alarm during pairing or while the Wi-Fi guard is on takes you back there afterwards.
- **In `classic` and `launcher`, one press no longer counts as several** when the button bounces. `default` already had this.
- **Trackers:** in a crowd, the tag in your bag is found even with more than 24 devices around. A second tag that follows you is announced too, and one you ignored stays ignored for a week.
- **Learning a remote** works for RC5 and RC6 remotes, which change their code with every press. Long codes are kept whole or refused, no longer cut in half.
- **Voice memos** use the full length, and a recording is kept when the battery runs out.
- **Smaller fixes:** week 53 in January 2027; the seconds on the clock are on time; no "Next" where there is only one; an app you hide on the settings page no longer opens from the menu; a long network name, 1000 minutes on the stopwatch and "100%" next to "79 dagen" fit on the screen; the days change at midnight in time zones with half hours; **Again** in Chromecast works after losing the connection; a timer that has rung doesn't ring again after a restart.
- **Built with maintained parts again:** ESP32 core 3.3.13 instead of 3.0.2, whose ESP-IDF 5.1 stopped getting security fixes in December 2025. Also M5Unified and M5GFX 0.3.3, and NimBLE-Arduino 2.6.1.
- **The battery percentage no longer jumps when you plug in.** Charging lifts the voltage at once, and StickDesk took that for charge: 7% became 15% in a minute, while only about 1% had gone in. Now it measures that lift and leaves it out. It shows at most 98% until the charger is done.
- **The firmware is 7% smaller, and nothing is gone.** Parts of Espressif's libraries that StickDesk never reaches are left out. That leaves more room for new features; you won't notice it in speed or battery life.
- For research over USB: `g` now also shows the battery voltage before each sleep, so one night shows what each hour costs.
- **The next clock face appears from the side of KEY2 in every position.** At 180° and 270° it came from the opposite side.
- **Stars fall when StickDesk is upright.** They drifted sideways in every position, which looked as if they hadn't turned along. Sideways nothing changes.

## 1.6.0 (31 December 2026)
Settings without pages.
- **Settings shows one setting at a time, with all its options.** Each option keeps its place and the coloured button moves to your choice. With more than four, the options roll along. The name of the next setting is always at the bottom, the list rolls on smoothly, and after the last setting the first one comes back.
- **A QR code for what needs a keyboard.** Location, Shortcut and the new **Alarm time** open a code on StickDesk. Scan it with a phone on the same Wi-Fi, and the settings page opens at exactly that setting. StickDesk shows the new value as soon as it is saved. **Web** does the same for the whole page.
- **Add Wi-Fi** is now the first line of Saved Wi-Fi, and works the same way.
- **Changed your mind? KEY2 stops**, at every step, also while StickDesk is still connecting to Wi-Fi or looking for networks to pair with. You go back to the same setting, nothing changes, and Wi-Fi turns off. Connecting used to block the buttons.
- No saved network yet, or a phone on another one? StickDesk offers pairing, and then goes on with the setting you came from.
- Weather asks for your location with the same QR code, instead of sending you to Settings.
- An alarm in the middle of this does no harm: afterwards StickDesk goes on where you were.
- Fixed: a short press could fail to stop the alarm while it was sounding.
- All sounds now go through one place, which waits for the speaker.

## 1.5.4 (31 December 2026)
Buttons that explain themselves.
- **New button set: `default`.** A new StickDesk starts with it; after updating you keep the set you have. KEY1 goes in, KEY2 goes to the next one, on every screen. Hold KEY1 to go back, hold KEY2 to reset. The power button turns the screen off and on, or StickDesk itself if you hold it for 3 seconds.
- **Labels, in every button set.** They sit next to the buttons, in the colours of your theme, and show what each one does. They stay for 12 seconds and come back once when you pause, until you know them. Each button set remembers that, also after an update; the menu repeats them until you have gone back twice. Holding has its own sign: a dot in a ring that closes while you hold. What isn't possible is grey and says why.
- **Press KEY1 and KEY2 together** for a picture of StickDesk with everything the buttons do right there, each next to its button. It turns the way you hold it. You can try them without changing anything.
- **Key sounds:** a short tick for a press. Turn it off with **Key sounds**. **Button tips** turns the labels off; turn it on again to see each one from the start. Both are in Settings and on the settings page.
- **The shortcut is now on the clock, in every button set:** hold KEY2 there to open your app. In `classic`, hold KEY2 on any other screen always goes to the clock again, as in StickWatch, so the menu has its way out back. The choice **Clock** is gone, because it is no longer needed.
- **Otherwise `classic` and `launcher` keep their buttons.** New there: the labels, the picture and the key sounds. The ring replaces the thin line at the bottom.
- In `default`, a press of the power button wakes StickDesk from sleep instead of restarting it.
- Fixed in `default`: one press could count as two when the button bounced, for example after holding it.
- Fixed: the buttons could stop working for up to ten seconds when leaving or opening Chromecast while it was still connecting, or while the weather was being fetched. Chromecast now goes on connecting in the background for up to a minute, so it is ready when you come back.
- Fixed in `default`: a press soon after holding a button could be lost, and the ones after it too.
- Fixed: the settings page showed the hint for Counter when the connection had closed, instead of how to turn the page on again.

## 1.5.3 (released as part of 1.5.4)
Something to count on.
- **New app: Counter**, after Pomodoro in the menu. KEY1 adds one. Or count reps in sets, such as 10 reps in 3 sets: StickDesk beeps once when a set is full and shows which set is next, and beeps three times at the end. The ring has a part for every set. The plain counter fills ten parts, and every next ten goes over them in another of three shades.
- **Hold KEY1** for a second to go back to zero. At zero, hold KEY1 to choose the plain counter or one of three presets. In `launcher`, **KEY2** takes back a press, also after going back to zero.
- Change the presets on the settings page, under **Apps**, Counter: 1 to 99 reps and 1 to 10 sets.
- Counter stays on the screen for 2 minutes after a press. When StickDesk wakes up it shows Counter again with the same count, also after an alarm or a restart with the power button. Only a button takes you out of it. The press of KEY1 that wakes StickDesk counts too.
- **Colours:** an app now always has the colour of its tile in the menu, and that colour comes from the theme. Pomodoro was the exception: its tile had a different colour, and its bar changed colour in the break. It now has the first accent colour of the theme everywhere, and so does Counter. The break keeps its own colour in the ring and the text.
- Fixed: a short beep was lost if the speaker had just been switched on.
- The alarm screen of Pomodoro now has the tomato and the colour of Pomodoro, instead of those of Timer.

## 1.5.2 (29 December 2026)
Wi-Fi you can follow: what is saved, what is happening and where to go next.
- **Saved networks** are visible: on StickDesk in Settings, Saved Wi-Fi, on the Wi-Fi tab in your browser, and marked in Wi-Fi scan. You can forget a network on StickDesk and in your browser.
- **Connected:** after pairing, StickDesk shows the network, its IP address and a QR code for the settings page for 30 seconds. The page in your browser says it worked and moves to the new address by itself once your phone is on that network. Before, StickDesk closed its own Wi-Fi in the same instant it connected, so the page never heard about it.
- **Phone hotspot:** one phone is enough. Enter the name and password first; StickDesk then waits up to 3 minutes for you to turn the hotspot on.
- **Switching:** if a saved network doesn't work, StickDesk tries the next one instead of giving up. Hotspots come last. If Wi-Fi drops while the settings page is on, it looks for another saved network.
- **Chromecast on another network:** StickDesk remembers which Wi-Fi the Chromecast is on and goes there first, even if another network or your hotspot is stronger. If it isn't there, StickDesk searches the other saved networks, and **Other Wi-Fi** in the device list goes to the next one. The screen says where it is searching.
- **Wi-Fi without internet:** for time and weather, StickDesk tries the next saved network, and leaves the dead one until last for a day. Right after pairing, the screen says so if there is no internet.
- The Wi-Fi tab is now always there, also over your own Wi-Fi, so you can add a network without pairing again. Anyone on your Wi-Fi can use it while the page is on.
- The page closes its fields when StickDesk no longer listens, and tells you to look at StickDesk.
- **Android:** the setup page opens by itself again on newer Android versions. They ignore a sign-in page on a private address, so StickDesk's own Wi-Fi now uses 192.0.2.1 instead of 192.168.4.1.
- A wrong password and a network that isn't there now give different messages.
- A sixth network no longer silently replaces the oldest: the page asks which one to replace.

Buttons and install page:
- **New button set `launcher`**, with the same buttons as [Launcher](https://github.com/bmorcelli/Launcher): press KEY1 for next and KEY2 for previous, hold KEY1 to select and KEY2 to go back one screen. It replaces `desk`; if you used that, you have `launcher` after updating. `classic` stays the default and works as before.
- The power button no longer goes back. In `launcher` a press does nothing, except stopping the alarm; holding it still turns StickDesk off.
- The shortcut works only in `classic`. In `launcher` it is greyed out, on StickDesk and on the settings page; your choice is kept.
- Going to the previous item plays the animations in reverse.
- Install page and test page: **Download .bin** saves the firmware as a file.

## 1.5.1 (28 December 2026)
StickDesk now turns its picture by itself.
- **Auto rotate:** the picture turns along when you turn StickDesk. A new install has it on, after an update it stays off; change it in Settings, on StickDesk or in your browser. While it is on, **Rotate screen** can't be changed and shows the current position. The settings page follows along.
- **Turning is animated:** the picture swings to its new position and changes into the other layout on the way, with Auto rotate and with Rotate screen. With Motion off it changes at once.
- Settings on StickDesk: some tiles moved to make room for Auto rotate, right before Rotate screen.
- Trackers: changing the screen position or Raise to wake could lead to a false alert, because the step counter starts again. Fixed.

## 1.5.0 (27 December 2026)
A new name: **StickDesk**. It is now a desk gadget first, no longer a watch.
- The new name is on the start screen, the settings page and the install page, and in the name of its own Wi-Fi and in Bluetooth. Updating from the install page keeps your settings. Your TV may keep showing the old name for a remote you paired earlier.
- New addresses: the install page is https://ptyskju.github.io/StickDesk/ and the code is at https://github.com/ptyskju/StickDesk. The old install page no longer works. Until you update, the settings page shows simple placeholders instead of previews.
- "Watch faces" are now called clock faces.
- The code moved from the folder `StickWatch` to `StickDesk`, and the download is now called `stickdesk.bin`.
- A new install now starts upright, with **Rotate screen** at 90°. An update keeps the position you had.
- A new install now starts with the **Neon** theme, which is now first in the list. An update keeps the theme you had. The start screen has the same colours.
- The Wi-Fi pairing page now takes the colours of the theme you chose, like the settings page.
- The button sets have new names: `default` is now `classic`, and `ptyskju-variation` is now `desk`. They work the same, and an update keeps your choice.
- StickDesk started as a fork of [StickWatch by Badwordz](https://github.com/Badwordz/StickWatch). That project came first, and the manuals and the install page say so.

## 1.4.0 (27 December 2026)
Put your own pieces on the watch faces.
- Every watch face except Nixie now has 2 to 5 slots, and on the settings page you choose what goes in each: tap the pen next to a face and pick a piece for every numbered spot. You can also edit a face that isn't on the watch right now.
- Seventeen pieces, grouped by where they come from. **Time and date:** day, seconds, date, weekday, day and month, month, week number. **Weather and sun:** sun, temperature, high and low, feels like, wind, chance of rain or snow. **Apps:** steps, alarm. **Battery:** battery, battery days. Many slots can also stay empty.
- Dials, rings and bars take only pieces with a scale. A piece that is too wide for its slot leaves out its name, its icon or the month.
- The watch draws the preview itself, so it shows your own theme, digits and values, also without internet.
- Settings page: the watch faces are smaller, so you see them all at once. You turn a face on or off in its edit screen, or several at once under **Turn faces on or off**.
- Settings page: saving is faster and more reliable when you change several things quickly. The page now sends one request at a time, and tries again if one gets lost. If it still fails, the message says whether the watch didn't answer or refused the change, with a **Try again** button.
- Until you change something, every face looks exactly as before.
- With a weather piece on the current face, the watch keeps updating the weather, even if the Weather app is hidden.

## 1.3.6 (27 December 2026)
Screens now move into each other instead of jumping. Once they stand still, everything looks the same as before.
- **Apps unfold from the menu:** the colour folds into the app's bar, the icon shrinks into place and the app appears behind it. Going back plays the same in reverse, a little faster. The time in the bar stays put.
- **The menu scrolls:** the next name grows into place while the icon rolls and the colour blends. Press a few times quickly and it flows on in one movement. The Wi-Fi and Bluetooth lists scroll the same way.
- **The highlight glides** to the next tile in Settings and the next button in Infrared, Google TV and Chromecast. A new value rolls in, and a new page slides in.
- **Holding a button** fills a thin line at the bottom of the screen, so you can see that holding does something there and when it is long enough.
- **The clock stays underneath:** the menu rises over it and drops away again when you go back. Watch faces slide sideways.
- **The light fades** in when the watch wakes up. Before it goes to sleep, the screen dims for a second and a half and then fades out. A button press while it is dimmed only keeps the watch awake.
- A new screen appears right away. Slow work, such as switching on the radio or saving a setting, now waits until the screen stands still.
- The movements also run on battery. With **Motion** off, everything switches at once, including the light, and there is no line.

## 1.3.5 (27 December 2026)
- The menu has the same bar as the apps, with the battery, dots and time. It replaces the arrows.
- Every press now moves the dots: per menu item, setting, network or device, no longer per page. The active dot glides to the next one, also on battery. With **Motion** off it jumps.
- Weather: every screen now says what the number is, such as “Chance of rain” or “Wind speed”, upright too.

## 1.3.4 (27 December 2026)
- Weather: four more screens, for today's **high and low**, what it **feels like**, the **wind** and the chance of **rain** or snow. Each has big numbers, a short piece of advice and one more fact, such as gusts or when it gets dry again. The colour tells you how bad it is.
- The high and low are no longer in the bar of the main weather screen. That now shows the dots, like the other screens.
- Go through them with KEY2 in `ptyskju-variation`, or by holding KEY1 in `default`. Holding KEY1 there used to update the weather, like a short press; the short press still does.
- New setting **Wind speed**: km/h, m/s or mph, on the watch and on the settings page.
- Settings on the watch are now tiles, four per page and sorted by subject: look, screen, night and sound, apps, time and place, buttons and connections. In `ptyskju-variation`, hold KEY1 to jump to the next page.
- Timer now shows a Start/Stop button, like Stopwatch.
- Dots in the bar show that there are more pages, the same way everywhere: Settings, Weather, Learn, and the Wi-Fi, Bluetooth and Chromecast lists. In `ptyskju-variation` also in the Wi-Fi details. Up to five pages have a dot each; with more, the dots move along.
- Long lists now turn a whole page at a time instead of moving up one row.

## 1.3.3 (26 December 2026)
- Twin console: while the timer is running, the alarm field counts it down instead. A running Pomodoro shows “work” or “break” there. The timer comes first, then Pomodoro, then the alarm. When the timer or Pomodoro stops, is paused or finishes, the next one in line comes back.

## 1.3.2 (26 December 2026)
- Timer: more times to choose from: 1, 2, 3, 4, 5, 10, 15, 30, 45, 60 and 90 minutes.
- The menu now opens at the app you used last, also after the watch has slept or been turned off. Before, it always started at the first one.

## 1.3.1 (26 December 2026)
A thinking dog, an alarm fix, and spelling and wording fixes.
- Weather: hold KEY1 to update now, also with `ptyskju-variation` (a short press still works). The weather stays on screen while the dog thinks: dots while busy, then a tick or a cross.
- Weather also moves on battery with Motion set to "on charger". Below 20% it stops, like the watch faces, unless the watch is charging.
- Fixed: below 2% battery, the alarm, timer and Pomodoro were cut off almost at once. They now ring as usual before the watch goes back to sleep.
- A short animation of the Weather app in the manuals and on the install page.
- Dutch: "Tijd sync" is now "Tijdsync", and the Infrared screen writes "Tv:" with a colon, like the other languages.
- Dutch settings page and manual: "één" has its accents where it means the number.
- Dutch manual: corrected when raise to wake works, and what holding KEY2 does on the clock without a shortcut.
- Dutch and Polish manuals: added the missing Chromecast row to the comparison with the main project.
- New screens in the pictures: Systems, Pomodoro and the weather dog on the banner, and Systems on the install page and the link preview.
- English manual and install page: small grammar fixes.
- Polish: the Chromecast stop button says "Zakończ przesył" instead of "Zakończ casting".
- Manuals and install page: removed the Wi-Fi pairing page from the comparison with the main project.

## 1.3.0 (26 December 2026)
- New app: **Weather**, the first one that uses the internet. The colour of the screen follows the temperature, in every theme except Mono. A small labrador walks through it: with a grey sweater at 5 °C and below, and a red jacket below 0 °C.
- It shows the temperature and conditions now, today's highest and lowest temperature, and the next hours: six sideways, four upright.
- It updates over Wi-Fi every 30 minutes, and not from 11 pm to 7 am while Night mode is on. Change how often on the settings page: when opened, every 15 or 30 minutes, every hour or every 3 hours. This costs extra battery.
- The weather only uses a location you entered yourself on the settings page. The guess from your time zone, made when you pair the watch, is still used for sunrise and sunset, but not for the weather. If an earlier version saved only that guess, the watch asks for your location.
- **Location** on the settings page now also takes a town: type its name, press Search and pick it from the list. Coordinates still work. The watch shows the town or the coordinates under Settings, Location.
- For the weather, the watch sends that location, rounded to about 1 km, to [Open-Meteo](https://open-meteo.com/). Before this version it never left the watch.
- Temperature in °C or °F: under Settings on the watch, or on the settings page.
- Motion also applies to the weather: when it is off, the dog and the rain or snow stand still.

## 1.2.9 (26 December 2026)
Bug fixes.
- Rotate screen: 90° and 270° have swapped names. Your screen stays the way it is after the update; if it was set to 90°, the setting now says 270°, and the other way round.
- Twin console with the screen upright: the seconds are now at the bottom of the bar next to the time, and larger. The battery is in the block at the top left, and the date is at the bottom, next to steps, sun and alarm.
- The rounded corner of the lower panel is no longer cut off, and the bars for steps, sun and alarm are the same height.
- Six of the eight digit styles are now much larger on this face, and all are evenly spaced.
- Twin console: from 10,000 steps, this face shows the whole number instead of cutting it off.
- Systems, sideways and upright: the time now fills its space in every digit style, and is centred. Pixel no longer sits against the edge. Upright, sunrise and sunset times such as 16:32 no longer touch the sun icon.

## 1.2.8 (26 December 2026)
- Google TV and Chromecast are now in one firmware, so there is nothing to choose on the install page. After an update both are in the menu; turn off the one you don't use on the settings page.
- The two take turns: opening Google TV ends the Chromecast connection.
- The download is now one file, `stickwatch.bin`, instead of `stickwatch-googletv.bin` and `stickwatch-chromecast.bin`.

## 1.2.7 (26 December 2026)
- Upright screen, for example on your desk: **Rotate screen** now has 0°, 90°, 180° and 270°. At 90° and 270° all eleven watch faces, the menu, every app and all messages have their own upright layout, in all themes, digit styles and languages. The buttons keep their functions.
- An update keeps your current position. Apart from Pomodoro, the sideways screens have not changed.
- Pomodoro: progress is now a large ring around the time instead of a thin bar, sideways and upright. It fills clockwise from the top, first the work and then the break. The presets and buttons stay where they were.
- Raise to wake turns along with the screen. It has not been tried upright on a watch yet.
- Settings page: with the screen upright, the previews and the picture of the buttons are upright too.

## 1.2.6 (26 December 2026)
- Polish: the watch, the settings page, the pairing page and the previews. Choose it under Settings, Language, or on the settings page. When you first pair the watch, a phone set to Polish selects it by itself.
- The Words face tells the time the way people say it: "za pięć wpół do piątej".
- Polish letters also show correctly in network names, Bluetooth names and Chromecast titles, in every language.
- Pairing with a phone in the Warsaw time zone sets a location in Poland for sunrise and sunset. You can still change it on the settings page.
- New manual in Polish: [README.pl.md](README.pl.md).

## 1.2.5 (26 December 2026)
- All apps, messages and alerts now follow the colour theme completely: background, text, lines, buttons and charts. Before, only Dice and Pomodoro did; the others stayed black with white text and only took the colour of the bar on the left.
- Text and icons in the menu, on the side bar and on buttons use the theme's own colours, light or dark depending on what is readable there.
- Night red is now red everywhere in the menu and apps, also for "good" and "warning". Only the QR code for pairing stays white, so phones can scan it.
- Paper is now light in the apps too, with darker accent colours so text stays readable.
- In Night red and Mono, "good" is the lightest shade and "warning" the darkest.
- In Night red and Mono, charts use different brightness, so you can tell the parts apart.
- Channels: the other channels are dimmed, so yours and the quietest stand out.
- The watch faces have not changed.

## 1.2.4 (26 December 2026)
- Chromecast connects faster: the watch remembers the router and the Chromecast instead of searching for them each time, and runs at full speed while connecting. If something changed, it searches as before.
- Chromecast stays connected for 10 minutes after your last button press, with the screen off or on the clock. Raising your wrist or pressing a button brings the screen back.
- For an hour after you used a connected Chromecast, the watch already connects when you wake it. A failed attempt doesn't start that hour.
- The menu shows a small Chromecast icon at the top left while the watch is connected.
- Setting the time and the settings page over your own Wi-Fi also connect faster.

## 1.2.3 (26 December 2026)
- Turn off watch faces you don't use: the watch skips them when you go to the next face. At least one stays on.
- Settings page: a preview of every watch face and app, and a short description of every app. The previews come from GitHub Pages, so they take no space on the watch; without internet you see simple placeholders.
- Settings page: the page, the previews and the placeholders take the colours of the theme you choose.
- Settings page: new order. Look and watch faces come first, then the apps with their own settings right below them, then alarm and sound, buttons, screen and wrist, and system.

## 1.2.2 (25 December 2026)
- Start screen with a progress bar when the watch turns on or restarts, instead of a black screen. Waking from sleep is as fast as before.
- On the first start, the message that the watch is looking for networks is now visible. It was drawn with the backlight off.

## 1.2.1 (25 December 2026)
- Shortcut: hold KEY2 on any screen to open an app of your choice, and hold it again to go back to the clock. Or choose Clock to always go straight to the clock. Works in both button sets; choose it on the settings page, under Buttons. Without a shortcut nothing changes.

## 1.2.0 (25 December 2026)
- Dice: one die, two dice, a coin flip or a random number from 1 to 100. After Pomodoro in the menu.
- With `ptyskju-variation`, holding the power button no longer starts download mode, also when the watch is asleep or off. To update, connect it over USB while it is awake. `default` is unchanged.
- Tested on a real Chromecast, and the infrared remote on an LG TV.
- Two new watch faces in the style of the LCARS panels from Star Trek: Twin console and Systems. They follow the colour theme and digit style.
- New colour theme: LCARS. It works on every face that follows the theme, and in the menu.
- The project is now called StickWatch Ptyskju version. A paired Google TV may keep showing the old name.
- Chromecast: play, pause, skip back 10 or forward 30 seconds and stop casting over Wi-Fi, on any Chromecast or Cast speaker.
- Two builds to choose from on the install page: one with the Google TV remote, one with Chromecast.
- The firmware is about a third smaller: fonts, Nixie digits and web pages are stored compressed.
- Pomodoro: work and break timer with three presets you can change on the settings page.
- Two button sets, under Settings, Buttons and on the settings page with a picture: `default` works like the main project, `ptyskju-variation` uses KEY1 to select, KEY2 for the next option and the power button for back.
- With `ptyskju-variation` the power button goes back one screen. Hold it for 3 seconds and release to turn the watch off. With `default`, the set you start with, it does what it does in the main project: press restarts, double press turns off.
- New settings page in the browser, next to the Wi-Fi page: all settings, watch face, alarm days and step goal.
- Settings, Web: turn the settings page on over your own Wi-Fi. The watch shows its IP address.
- The Wi-Fi page only asks for the network. Alarm, step goal, language, clock and location are on the settings page.
- A GitHub Action builds the firmware and publishes the install page.
- Turn off functions you don't use, so they disappear from the menu.

## 1.1.0 (25 December 2026)
- Four new watch faces: Digital, Rings, Sunset and Words.
- Eight colour themes and eight digit styles. On the clock, hold KEY1 for the next theme and KEY2 for the next digit style.
- Five moving backgrounds: Stars, Waves, Snow, Code rain and Aurora. The windmill and clouds on Horizon now move too.
- Red at night: a dim red theme from 11 pm to 7 am. Can be turned off in Settings.
- Wide times such as 23:54 no longer touch the dial on the Rev counter.
- Steps are saved more often while on USB, so an update loses fewer of them.
- Your settings are kept when you update.

## 1.0.1 (22 December 2026)
- Raise to wake: new, more sensitive level "extra", now the default.
- "Worn on" is now called "Rotate screen", with 0° and 180°. It turns the screen and raise to wake together.
- Steps are saved more often, so a restart or update no longer wipes up to an hour of steps.
- A wrist movement just before the screen turns off no longer blocks the next wake-up.

## 1.0.0 (22 December 2026)
- First release.

# Changelog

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

# Working on StickDesk

Building, testing and releasing: [BUILDING.md](BUILDING.md). Comments in the firmware are in Dutch, texts on the screen are `TR(nl,en,pl)`, the rest is in English.

## Before touching code: check the dependencies

StickDesk sits on people's home Wi-Fi, so what it is built with has to be maintained. Before the first change of a session, run:

```
python3 tools/deps.py
```

- **Something is behind:** tell the owner first: what, how far, and whether the version in use still gets security fixes. Then do the task that was asked.
- **New major** (for example core 4.0.0 next to 3.3.13) is worth mentioning once, not an update to propose each time.
- **Exit code 2:** a version couldn't be looked up. Say so; don't report that everything is current.
- **Don't update along with something else.** An update is its own commit, after the owner agreed, and it has to be tried on a real StickS3: the emulator in `tests/` doesn't contain the ESP32 core, so Wi-Fi, Bluetooth and deep sleep prove nothing there.
- **Newer is not always safer.** Read the [ESP-IDF advisories](https://github.com/espressif/esp-idf/security/advisories) for the version you go to, not only for the one you leave. Example: ESP-IDF 5.1 doesn't have CVE-2026-113783 (DNS, High), 5.5 has it up to 5.5.5.
- **Versions are pinned in** `.github/workflows/firmware.yml`, and mentioned in `BUILDING.md`. ESP Web Tools is a copy in `docs/esp-web-tools`, with its version in `THIRD_PARTY.md`. The BMI270 driver in `StickDesk/src/bmi270` is a copy too; `deps.py` doesn't check that one. A test build uses the versions its own branch pins.

## What StickDesk may do on a network

Keep it this way, and tell the owner if a change needs more:

- Nothing listens while StickDesk sleeps or shows an ordinary screen. The settings page (port 80) exists only while it is open on the screen, for 5 minutes at most without use. mDNS only runs while Chromecast is in use.
- The settings page only answers its own page (`allowed()` in `radio.cpp` checks `Host` and `Origin`), and passwords go in but never out.
- Pairing uses its own Wi-Fi network with a new random password each time.

## Before committing

- `python3 tests/run.py` passes. A bug that isn't fixed yet is a `KNOWN` test, not a deleted one.
- `python3 tools/pack.py --check` passes, and the real firmware builds.
- `tools/preview.py` compiles `ui.cpp` without Arduino, so the files it includes can't use Arduino functions such as `millis()`.

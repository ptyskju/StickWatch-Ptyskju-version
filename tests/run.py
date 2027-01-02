#!/usr/bin/env python3
"""Runs StickDesk's own code on a computer, on an emulated StickS3, and tests it. See tests/emu/emu.h.

  python3 tests/run.py                         all tests/test_*.cpp
  python3 tests/run.py timer alarm             only tests/test_timer.cpp and tests/test_alarm.cpp
  python3 tests/run.py timer -t "after sleep"  only the tests with this in their name; EMU_LOG=1 also prints what happened in a failed test
  python3 tests/run.py --san                   also looks for memory errors and undefined behaviour; slower

Needs Linux, g++ 13 or later, zlib, libcjson (sudo apt install libcjson-dev) and the libraries M5GFX and M5Unified, by default the ones the Arduino IDE installed;
--libs or STICKDESK_LIBS points somewhere else. What is compiled stays in --build, so the next run only compiles what changed.
"""
import argparse, concurrent.futures, fcntl, os, pathlib, re, subprocess, sys, tempfile, threading

ROOT = pathlib.Path(__file__).resolve().parent.parent
FAKE = """Arduino WiFi esp_wifi esp_sntp esp_random esp_mac WebServer AsyncUDP Preferences NimBLEDevice NimBLEHIDDevice LittleFS esp_sleep esp_cpu esp_heap_caps
NetworkClientSecure mdns driver/gpio driver/rtc_io hal/gpio_ll miniz mbedtls/pkcs5""".split()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("name", nargs="*")
    ap.add_argument("-t", action="append", default=[], metavar="TEXT")
    ap.add_argument("--san", action="store_true")
    ap.add_argument("--libs", default=os.environ.get("STICKDESK_LIBS", "~/Arduino/libraries"))
    ap.add_argument("--build", default=os.environ.get("STICKDESK_BUILD", str(pathlib.Path(tempfile.gettempdir()) / f"stickdesk-tests-{os.getuid()}")))
    opt = ap.parse_args()
    libs = pathlib.Path(opt.libs).expanduser()
    gfx, uni = libs / "M5GFX/src", libs / "M5Unified/src"
    for f in gfx / "M5GFX.h", uni / "utility/Button_Class.hpp":
        if not f.exists():
            sys.exit(f"{f} not found; point --libs to the folder with M5GFX and M5Unified")
    tests = [ROOT / f"tests/{n}.cpp" if n == "gif" else ROOT / f"tests/test_{n}.cpp" for n in opt.name] or sorted((ROOT / "tests").glob("test_*.cpp"))
    for t in tests:
        if not t.exists():
            sys.exit(f"{t} not found")
    out = pathlib.Path(opt.build) / ("san" if opt.san else "plain")
    inc = out / "include"
    for name in FAKE:
        h = inc / f"{name}.h"
        if not h.exists():
            h.parent.mkdir(parents=True, exist_ok=True)
            h.write_text('#pragma once\n#include "fake.h"\n')

    san = ["-fsanitize=address,undefined", "-fno-sanitize=alignment", "-fno-omit-frame-pointer"] if opt.san else []
    flags = ["-O1", "-g1", "-w", "-MMD", "-fno-pie", "-DLGFX_LINUX_FB", '-D__DATE__="Jan  1 2026"', '-D__TIME__="00:00:00"', *san, f"-I{ROOT / 'tests/emu/include'}", f"-I{inc}", f"-I{ROOT / 'StickDesk'}", f"-I{ROOT / 'tests'}", f"-I{gfx}", f"-I{uni}", "-I/usr/include/cjson"]
    app = [ROOT / "StickDesk" / f"{n}.cpp" for n in "agenda ui hw radio cast castproto weather sound unpack".split()] + sorted((ROOT / "StickDesk/src").glob("**/*.c"))
    lib = [*sorted((gfx / "lgfx/v1").glob("*.cpp")), *sorted((gfx / "lgfx").glob("[Fui]*/**/*.c*"))]
    print_lock = threading.Lock()

    def obj(src):
        return out / (str(src.relative_to(src.anchor)).replace("/", "_") + ".o")

    def stale(o, src):
        d = o.with_suffix(".d")
        if not o.exists() or not d.exists():
            return True
        deps = d.read_text().replace("\\\n", " ").split(":", 1)[1].split()
        return any(not os.path.exists(p) or os.path.getmtime(p) > o.stat().st_mtime for p in [*deps, __file__])

    def compile_(src):
        o = obj(src)
        if stale(o, src):
            cxx = src.suffix == ".cpp"
            r = subprocess.run(["g++" if cxx else "gcc", *(["-std=gnu++20"] if cxx else []), *flags, "-c", str(src), "-o", str(o)], capture_output=True, text=True)
            if r.returncode:
                o.unlink(missing_ok=True)
                with print_lock:
                    print(f"{src}:\n{r.stderr[:6000]}", file=sys.stderr)
                return None
        return str(o)

    def run(t):
        exe = out / t.stem
        r = subprocess.run(["g++", "-no-pie", *san, str(obj(t)), *shared, "-o", str(exe), "-lz", "-lcjson", "-lpthread"], capture_output=True, text=True)
        if r.returncode:
            return t, r.stderr[:4000], 1
        env = dict(os.environ, ASAN_OPTIONS="detect_leaks=0:detect_stack_use_after_return=0", UBSAN_OPTIONS="print_stacktrace=1")
        r = subprocess.run([str(exe), *opt.t], capture_output=True, text=True, errors="replace", env=env)
        noise = re.sub(r"==\d+==WARNING: ASan (doesn't fully support makecontext|is ignoring requested __asan_handle_no_return).*\n|False positive error reports may follow\n|For details see https://github.com/google/sanitizers/issues/189\n", "", r.stderr)   # the emulated tasks switch stacks
        return t, r.stdout + noise, r.returncode

    bad = 0
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        with open(out / "lock", "w") as lock:   # two runs at once share what is compiled
            fcntl.flock(lock, fcntl.LOCK_EX)
            shared = list(pool.map(compile_, [ROOT / "tests/emu/emu.cpp", *app, *lib]))
            if None in shared:
                sys.exit(1)
        good = [t for t, o in zip(tests, pool.map(compile_, tests)) if o]
        bad += len(tests) - len(good)
        for f in concurrent.futures.as_completed([pool.submit(run, t) for t in good]):
            t, text, code = f.result()
            print(f"== {t.stem}\n{text}", end="", flush=True)
            bad += code != 0
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()

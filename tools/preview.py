#!/usr/bin/env python3
"""Draws the previews for the settings page with the watch's own drawing code.

  python3 tools/preview.py [M5GFX folder]    -> docs/previews/VERSION/LANGUAGE-THEME.webp

The settings page loads these from GitHub Pages. Each file is one column of 240 x 135 pictures: all watch faces, then all apps in
the order of the menu. After changing the look of a face or app, run this again. After adding, removing or moving a face, app or
theme, first raise PREV in web/settings.html, so watches with older firmware keep the pictures that fit them.

Needs g++, zlib, Pillow (pip install pillow) and the M5GFX library, by default the one the Arduino IDE installed.
"""
import concurrent.futures, os, pathlib, re, subprocess, sys, tempfile
from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parent.parent
W, H = 240, 135
LANGS = "en", "nl", "pl"   # the order of the LANG_ list in ui.h


def main():
    gfx = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "~/Arduino/libraries/M5GFX").expanduser() / "src"
    if not (gfx / "M5GFX.h").exists():
        sys.exit(f"M5GFX not found in {gfx}")
    version = re.search(r"PREV=(\d+)", (ROOT / "web/settings.html").read_text())[1]
    themes = int(re.search(r"THEME_COUNT = (\d+)", (ROOT / "StickWatch/ui.h").read_text())[1])
    out = ROOT / "docs/previews" / version
    out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp, concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        flags = ["-O1", "-w", "-DHOST_TEST", "-DLGFX_LINUX_FB", f"-I{gfx}", f"-I{ROOT / 'tools/preview'}", f"-I{ROOT / 'StickWatch'}"]
        sources = [ROOT / "tools/preview/main.cpp", ROOT / "StickWatch/ui.cpp", *(gfx / "lgfx/v1").glob("*.cpp"), *(gfx / "lgfx").glob("[Fui]*/**/*.c*")]

        def compile_(job):
            i, src = job
            obj = f"{tmp}/{i}.o"
            cxx = src.suffix == ".cpp"
            subprocess.run(["g++" if cxx else "gcc", *(["-std=c++17"] if cxx else []), *flags, "-c", src, "-o", obj], check=True)
            return obj

        objs = list(pool.map(compile_, enumerate(sources)))
        subprocess.run(["g++", *objs, "-o", f"{tmp}/render", "-lz", "-lpthread"], check=True)
        for li, lang in enumerate(LANGS):
            for t in range(themes):
                raw = subprocess.run([f"{tmp}/render", str(li), str(t)], check=True, capture_output=True).stdout
                img = Image.frombytes("RGB", (W, len(raw) // (W * 3)), raw)
                img.save(out / f"{lang}-{t}.webp", lossless=True, quality=100, method=6)
    print(f"{len(list(out.glob('*.webp')))} files, {sum(f.stat().st_size for f in out.glob('*.webp')) // 1024} kB in {out}")


if __name__ == "__main__":
    main()

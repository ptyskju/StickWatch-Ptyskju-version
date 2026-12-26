#!/usr/bin/env python3
"""Compresses what the firmware stores, so it takes less flash.

  python3 tools/pack.py           web/ -> StickWatch/pages.h, and any uncompressed font in fonts.h, fonts2.h or nixie.h
  python3 tools/pack.py --check   fails if pages.h is not what is in web/, or docs/previews/ does not have a picture for every face and app

Edit the pages in web/, never pages.h. Needs only Python 3.
"""
import gzip, pathlib, re, sys, zlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
SKETCH = ROOT / "StickWatch"
PAGES = {"CSS_GZ": "style.css", "PAIR_GZ": "pair.html", "SETTINGS_GZ": "settings.html"}


def array(name, data):
    rows = (",".join(map(str, data[i:i + 32])) for i in range(0, len(data), 32))
    return f"static const uint8_t {name}[] PROGMEM = {{\n" + ",\n".join(rows) + "};"


def deflate(data):   # raw deflate: the decompressor in the ESP32-S3's ROM reads this
    c = zlib.compressobj(9, zlib.DEFLATED, -15)
    out = c.compress(data) + c.flush()
    assert zlib.decompress(out, -15) == data
    return out


def packed(name, data):
    return array(name + "_z", deflate(data)) + f"\nenum {{ {name}_n = {len(data)} }};   // size once unpacked"


def fonts():
    for file in ("fonts.h", "fonts2.h"):
        text = (SKETCH / file).read_text()
        new = re.sub(r"static const uint8_t (\w+)_data\[\] PROGMEM = \{(.*?)\};",
                     lambda m: packed(m[1], bytes(map(int, re.findall(r"\d+", m[2])))), text, flags=re.S)
        if new != text:
            (SKETCH / file).write_text(new)
    text = (SKETCH / "nixie.h").read_text()   # RGB565 pictures, little endian
    new = re.sub(r"static const uint16_t nixie_data\[10\]\[5253\] PROGMEM = \{(.*)\};",
                 lambda m: packed("nixie", b"".join(int(v).to_bytes(2, "little") for v in re.findall(r"\d+", m[1]))), text, flags=re.S)
    if new != text:
        (SKETCH / "nixie.h").write_text(new)


def pages():
    out = ["// Automatisch gemaakt door tools/pack.py uit de map web. Wijzig de bestanden daar, niet hier.", "#pragma once", "#include <Arduino.h>"]
    out += [array(name, gzip.compress((ROOT / "web" / f).read_bytes(), 9, mtime=0)) for name, f in PAGES.items()]
    (SKETCH / "pages.h").write_text("\n".join(out) + "\n")


def check():   # compares the contents: the compressed bytes can differ between zlib versions
    text = (SKETCH / "pages.h").read_text()
    for name, f in PAGES.items():
        m = re.search(name + r"\[\] PROGMEM = \{(.*?)\}", text, re.S)
        if not m or gzip.decompress(bytes(map(int, re.findall(r"\d+", m[1])))) != (ROOT / "web" / f).read_bytes():
            sys.exit(f"StickWatch/pages.h is out of date with web/{f}: run python3 tools/pack.py")
    print("pages.h is up to date")


def previews():   # the height of each file shows how many pictures it holds, see tools/preview.py
    ui = (SKETCH / "ui.h").read_text()
    faces = re.search(r"enum \{ (FACE_\w+, .*?)FACE_COUNT", ui)[1].count(",")
    apps = int(re.search(r"MENU_COUNT = (\d+)", ui)[1]) - 1
    folder = ROOT / "docs/previews" / re.search(r"PREV=(\d+)", (ROOT / "web/settings.html").read_text())[1]
    for lang in ("en", "nl", "pl"):
        for theme in range(int(re.search(r"THEME_COUNT = (\d+)", ui)[1])):
            file = folder / f"{lang}-{theme}.webp"
            head = file.read_bytes()[:25] if file.exists() else b""
            if head[12:16] != b"VP8L" or (int.from_bytes(head[21:25], "little") >> 14 & 0x3FFF) + 1 != (faces + apps) * 135:
                sys.exit(f"{file.relative_to(ROOT)} does not fit the watch faces and apps: raise PREV in web/settings.html and run python3 tools/preview.py")
    print("the previews are complete")


if __name__ == "__main__":
    if "--check" in sys.argv:
        check()
        previews()
    else:
        fonts()
        pages()

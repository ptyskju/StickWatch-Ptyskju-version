#!/usr/bin/env python3
"""Adds letters to the text fonts in StickWatch/fonts.h, for a language that needs more than they have.

  python3 tools/glyphs.py FOLDER [LETTERS]    LETTERS is by default everything Polish needs

FOLDER holds BarlowCondensed-SemiBold.ttf, -Bold.ttf and -ExtraBold.ttf from https://github.com/google/fonts/tree/main/ofl/barlowcondensed.
Letters a font already has are left alone, so running it twice changes nothing. Needs freetype-py (pip install freetype-py).
"""
import pathlib, re, struct, sys, zlib
import freetype
from pack import SKETCH, packed

FONTS = {"F16": ("SemiBold", 16), "F18": ("SemiBold", 18), "F20": ("Bold", 20), "F25": ("ExtraBold", 25), "M36": ("ExtraBold", 36)}   # how the fonts in fonts.h were made
POLISH = "ĄĆĘŁŃÓŚŹŻąćęłńóśźż"


def add(data, face, letters):   # VLW: a header of 6 numbers, 7 numbers per letter in the order of their code, then all pictures
    head = list(struct.unpack(">6I", data[:24]))
    glyphs, pos = {}, 24 + 28 * head[0]
    for i in range(head[0]):
        g = struct.unpack(">I6i", data[24 + 28 * i:52 + 28 * i])
        glyphs[g[0]] = g, data[pos:pos + g[1] * g[2]]
        pos += g[1] * g[2]
    assert pos == len(data)
    for ch in letters:
        if ord(ch) in glyphs:
            continue
        assert face.get_char_index(ch), f"{ch} is not in the font"
        face.load_char(ch, freetype.FT_LOAD_RENDER)
        s, b = face.glyph, face.glyph.bitmap
        rows = b"".join(bytes(b.buffer[y * b.pitch:y * b.pitch + b.width]) for y in range(b.rows))
        glyphs[ord(ch)] = (ord(ch), b.rows, b.width, round(s.advance.x / 64), s.bitmap_top, s.bitmap_left, 0), rows
    head[0] = len(glyphs)
    order = [glyphs[c] for c in sorted(glyphs)]
    return struct.pack(">6I", *head) + b"".join(struct.pack(">I6i", *g) for g, _ in order) + b"".join(p for _, p in order)


def main():
    folder, letters = pathlib.Path(sys.argv[1]), sys.argv[2] if len(sys.argv) > 2 else POLISH
    file = SKETCH / "fonts.h"
    text = file.read_text()
    for name, (weight, size) in FONTS.items():
        face = freetype.Face(str(folder / f"BarlowCondensed-{weight}.ttf"))
        face.set_pixel_sizes(0, size)
        m = re.search(rf"static const uint8_t {name}_z\[\] PROGMEM = \{{(.*?)\}};\nenum \{{ {name}_n = \d+ \}};[^\n]*", text, re.S)
        old = zlib.decompress(bytes(map(int, re.findall(r"\d+", m[1]))), -15)
        new = add(old, face, letters)
        if new != old:
            text = text[:m.start()] + packed(name, new) + text[m.end():]
        print(f"{name}: {len(old)} -> {len(new)} bytes unpacked")
    file.write_text(text)


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Packs the pixel letters and icons of the theme Oldschool into StickDesk/pixfont.h.

  python3 tools/pixfont.py           write StickDesk/pixfont.h
  python3 tools/pixfont.py --show    print what the letters look like, accents included

The letters are drawn below, one block per row of letters: 7 dots high, with 2 rows under the line for the tails. Accents are put on top here, so a letter with an accent needs no drawing of its own.
StickDesk makes every size out of these, see pixel.h. The icons are in tools/pixicons.txt, in the order of the menu.
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
LETTERS = [
    ("ABCDEFGHIJKLM", """
.###. ####. .###. ####. ##### ##### .#### #...# ### ..### #...# #.... #.....#
#...# #...# #...# #...# #.... #.... #.... #...# .#. ...#. #..#. #.... ##...##
#...# #...# #.... #...# #.... #.... #.... #...# .#. ...#. #.#.. #.... #.#.#.#
##### ####. #.... #...# ####. ####. #.... ##### .#. ...#. ##... #.... #..#..#
#...# #...# #.... #...# #.... #.... #..## #...# .#. ...#. #.#.. #.... #.....#
#...# #...# #...# #...# #.... #.... #...# #...# .#. #..#. #..#. #.... #.....#
#...# ####. .###. ####. ##### #.... .#### #...# ### .##.. #...# ##### #.....#
..... ..... ..... ..... ..... ..... ..... ..... ... ..... ..... ..... .......
..... ..... ..... ..... ..... ..... ..... ..... ... ..... ..... ..... ......."""),
    ("NOPQRSTUVWXYZ", """
#...# .###. ####. .###. ####. .#### ##### #...# #...# #.....# #...# #...# #####
##..# #...# #...# #...# #...# #.... ..#.. #...# #...# #.....# #...# #...# ....#
#.#.# #...# #...# #...# #...# #.... ..#.. #...# #...# #.....# .#.#. #...# ...#.
#..## #...# ####. #...# ####. .###. ..#.. #...# #...# #..#..# ..#.. .#.#. ..#..
#...# #...# #.... #.#.# #.#.. ....# ..#.. #...# #...# #.#.#.# .#.#. ..#.. .#...
#...# #...# #.... #..#. #..#. ....# ..#.. #...# .#.#. ##...## #...# ..#.. #....
#...# .###. #.... .##.# #...# ####. ..#.. .###. ..#.. #.....# #...# ..#.. #####
..... ..... ..... ..... ..... ..... ..... ..... ..... ....... ..... ..... .....
..... ..... ..... ..... ..... ..... ..... ..... ..... ....... ..... ..... ....."""),
    ("abcdefghijklm", """
..... #.... ..... ....# ..... ..## ..... #.... # ..# #... ## .......
..... #.... ..... ....# ..... .#.. ..... #.... . ... #... .# .......
.###. ####. .###. .#### .###. #### .#### ####. # .## #..# .# ######.
....# #...# #...# #...# #...# .#.. #...# #...# # ..# #.#. .# #..#..#
.#### #...# #.... #...# ##### .#.. #...# #...# # ..# ##.. .# #..#..#
#...# #...# #...# #...# #.... .#.. #...# #...# # ..# #.#. .# #..#..#
.#### ####. .###. .#### .###. .#.. .#### #...# # ..# #..# .# #..#..#
..... ..... ..... ..... ..... .... ....# ..... . #.# .... .. .......
..... ..... ..... ..... ..... .... .###. ..... . .#. .... .. ......."""),
    ("nopqrstuvwxyz", """
..... ..... ..... ..... .... ..... .#.. ..... ..... ....... ..... ..... .....
..... ..... ..... ..... .... ..... .#.. ..... ..... ....... ..... ..... .....
####. .###. ####. .#### #.## .#### #### #...# #...# #..#..# #...# #...# #####
#...# #...# #...# #...# ##.. #.... .#.. #...# #...# #..#..# .#.#. #...# ...#.
#...# #...# #...# #...# #... .###. .#.. #...# #...# #..#..# ..#.. #...# ..#..
#...# #...# #...# #...# #... ....# .#.. #...# .#.#. #..#..# .#.#. #...# .#...
#...# .###. ####. .#### #... ####. ..## .#### ..#.. .##.##. #...# .#### #####
..... ..... #.... ....# .... ..... .... ..... ..... ....... ..... ....# .....
..... ..... #.... ....# .... ..... .... ..... ..... ....... ..... .###. ....."""),
    ("0123456789", """
.###. ..#.. .###. .###. ...#. ##### .###. ##### .###. .###.
#...# .##.. #...# #...# ..##. #.... #.... ....# #...# #...#
#...# ..#.. ....# ....# .#.#. #.... #.... ....# #...# #...#
#...# ..#.. ...#. ..##. #..#. ####. ####. ...#. .###. .####
#...# ..#.. ..#.. ....# ##### ....# #...# ..#.. #...# ....#
#...# ..#.. .#... #...# ...#. ....# #...# ..#.. #...# ....#
.###. .###. ##### .###. ...#. ####. .###. ..#.. .###. .###.
..... ..... ..... ..... ..... ..... ..... ..... ..... .....
..... ..... ..... ..... ..... ..... ..... ..... ..... ....."""),
    ("!\"#$%&'()*+,-./", """
# #.# .#.#. ..#.. ##..# .##.. # ..# #.. ..... ..... .. .... . ....#
# #.# .#.#. .#### ##..# #..#. # .#. .#. #.#.# ..#.. .. .... . ....#
# ... ##### #.#.. ...#. #.#.. . #.. ..# .###. ..#.. .. .... . ...#.
# ... .#.#. .###. ..#.. .#... . #.. ..# ##### ##### .. #### . ..#..
# ... ##### ..#.# .#... #.#.# . #.. ..# .###. ..#.. .. .... . .#...
. ... .#.#. ####. #..## #..#. . .#. .#. #.#.# ..#.. .# .... . #....
# ... .#.#. ..#.. #..## .##.# . ..# #.. ..... ..... .# .... # #....
. ... ..... ..... ..... ..... . ... ... ..... ..... #. .... . .....
. ... ..... ..... ..... ..... . ... ... ..... ..... .. .... . ....."""),
    (":;<=>?@[\\]^_`{|}~", """
. .. ...# .... #... .###. .###. ### #.... ### .#. ..... #. ..# # #.. .....
. .. ..#. .... .#.. #...# #...# #.. #.... ..# #.# ..... .# .#. # .#. .....
# .# .#.. #### ..#. ....# #.### #.. .#... ..# ... ..... .. .#. # .#. .....
. .. #... .... ...# ...#. #.#.# #.. ..#.. ..# ... ..... .. #.. # ..# .#..#
. .. .#.. #### ..#. ..#.. #.### #.. ...#. ..# ... ..... .. .#. # .#. #.##.
# .# ..#. .... .#.. ..... #.... #.. ....# ..# ... ..... .. .#. # .#. .....
. .# ...# .... #... ..#.. .###. ### ....# ### ... ##### .. ..# # #.. .....
. #. .... .... .... ..... ..... ... ..... ... ... ..... .. ... . ... .....
. .. .... .... .... ..... ..... ... ..... ... ... ..... .. ... . ... ....."""),
    ("·…−–—°×łŁßøØæ€", """
. ..... .... .... ##### .##. ..... ##. .#... .##.. ..... .#### ....... ..###
. ..... .... .... ..... #..# ..... .#. .#... #..#. ..... #..## ....... .#...
. ..... .... .... ..... #..# #...# .#. .#... #..#. .#### #.#.# ######. ####.
# ..... #### #### ##### .##. .#.#. .## .##.. #.##. #..## #.#.# ...#..# .#...
. ..... .... .... ..... .... ..#.. ##. ##... #...# #.#.# #.#.# .###### ####.
. ..... .... .... ..... .... .#.#. .#. .#... #...# ##..# ##..# #..#... .#...
. #.#.# .... .... ..... .... #...# .## .#### #.##. ####. ####. .###### ..###
. ..... .... .... ..... .... ..... ... ..... ..... ..... ..... ....... .....
. ..... .... .... ..... .... ..... ... ..... ..... ..... ..... ....... ....."""),
]
ACUTE, GRAVE, DOTS, RING, HAT, TILDE, DOT, CARON = ("...#.", "..#.."), (".#...", "..#.."), (".#.#.", ""), ("..##.", "..##."), ("..#..", ".#.#."), (".#.#.", "#.#.."), ("..#..", ""), (".#.#.", "..#..")
ACCENTS = {"á": "a", "é": "e", "í": "i", "ó": "o", "ú": "u", "ý": "y", "ć": "c", "ń": "n", "ś": "s", "ź": "z", "Á": "A", "É": "E", "Ó": "O", "Ú": "U", "Ć": "C", "Ń": "N", "Ś": "S", "Ź": "Z"}
OTHER = {GRAVE: "àaèeìiòoùuÀAÈE", DOTS: "äaëeïiöoüuÄAËEÏIÖOÜU", RING: "åaÅA", HAT: "âaêeîiôoûuÂAÊE", TILDE: "ãañnõoÑN", DOT: "żzŻZ", CARON: "čcěeřršsžzČCŠSŽZ"}
HIGH = 2   # rows above the capitals, for their accents


def letters():
    """{letter: columns}, a column is a number with bit 0 for the row at the top, two rows above the capitals"""
    out = {}
    for names, art in LETTERS:
        rows = [r.split() for r in art.strip("\n").split("\n")]
        assert len(rows) == 9 and all(len(r) == len(names) for r in rows), names
        for i, ch in enumerate(names):
            g = [r[i] for r in rows]
            assert len({len(r) for r in g}) == 1, ch
            out[ch] = [sum((g[y][x] == "#") << y + HIGH for y in range(9)) for x in range(len(g[0]))]
    marks = {ch: (base, ACUTE) for ch, base in ACCENTS.items()}
    for mark, pairs in OTHER.items():
        marks.update({pairs[i]: (pairs[i + 1], mark) for i in range(0, len(pairs), 2)})
    for ch, (base, mark) in marks.items():
        g = list(out["ı"] if base == "i" and "ı" in out else out[base])
        if base == "i":
            g = [0, *[c & ~(1 << HIGH) for c in g], 0]   # the dot makes room for the accent
        while len(g) < 3:
            g.append(0)
        n = len(g)
        for y, row in enumerate(mark):
            for x, v in enumerate(row):
                k = x - 2 + n // 2
                if v == "#" and 0 <= k < n:
                    g[k] |= 1 << y + (0 if base.isupper() else 2)
        out[ch] = g
    for ch in "ąĄęĘ":
        g = list(out[{"ą": "a", "Ą": "A", "ę": "e", "Ę": "E"}[ch]])
        x = len(g) - (1 if ch in "ąĄĘ" else 2)
        g[x - 1] |= 1 << 7 + HIGH
        g[x] |= 1 << 8 + HIGH
        out[ch] = g
    out["ç"] = [c | (1 << 8 + HIGH if x == 1 else 3 << 7 + HIGH if x == 2 else 0) for x, c in enumerate(out["c"])]
    return dict(sorted(out.items()))


def narrow(ch, g):
    """One column less for a letter of five, so that a long word still fits with big dots."""
    if len(g) != 5 or ch in "MWTYVvxXkK%&#*+×1mw…@$€4QNy":
        return g
    return [g[0], g[1], g[2], g[4]] if ch in "2zZżŻ?" else [g[0], g[2], g[3], g[4]] if ch == "7" else [g[0], g[1], g[3], g[4]]


def icons():
    blocks = (ROOT / "tools/pixicons.txt").read_text().split("\n\n")
    out = []
    for b in blocks:
        rows = [r for r in b.strip("\n").split("\n") if r and not r.startswith("//")]
        if rows:
            out.append(rows)
    return out


def main():
    font = letters()
    if "--show" in sys.argv:
        for ch, g in font.items():
            n = narrow(ch, g)
            print(ch)
            for y in range(11):
                print("  " + "".join(".#"[c >> y & 1] for c in g).ljust(10) + "".join(".#"[c >> y & 1] for c in n).replace(".", "·"))
        return
    codes, at, cols = [], [0], []
    for ch, g in font.items():
        codes.append(ord(ch))
        cols += g
        at.append(len(cols))
    drop = [next((i for i in range(5) if narrow(ch, g) != g and [*g[:i], *g[i + 1:]] == narrow(ch, g)), 15) for ch, g in font.items()]
    pics = icons()
    lines = ["// Letters and icons of the theme Oldschool, made by tools/pixfont.py. Don't change this file, change that one.", "#pragma once", "#include <stdint.h>",
             f"enum {{ PXN = {len(codes)}, PXHIGH = {HIGH}, PXROWS = 11 }};",
             "static const uint16_t PXCODE[PXN]={" + ",".join(map(str, codes)) + "};",
             "static const uint16_t PXAT[PXN+1]={" + ",".join(map(str, at)) + "};",
             "static const uint8_t PXDROP[PXN]={" + ",".join(map(str, drop)) + "};   // the column a narrow letter does without, 15: none",
             f"static const uint16_t PXCOL[{len(cols)}]={{" + ",".join(map(str, cols)) + "};"]
    rows = []
    where = []
    for p in pics:
        w = max(map(len, p))
        where.append((len(rows), w, len(p)))
        rows += [sum((c == "#") << i for i, c in enumerate(r)) for r in p]
    lines += [f"enum {{ PXICONS = {len(pics)} }};", "static const struct { uint16_t at; uint8_t w,h; } PXICON[PXICONS]={" + ",".join("{%d,%d,%d}" % w for w in where) + "};",
              f"static const uint32_t PXROW[{len(rows)}]={{" + ",".join(f"{r:#x}" for r in rows) + "};"]
    (ROOT / "StickDesk/pixfont.h").write_text("\n".join(lines) + "\n")
    print(f"{len(codes)} letters, {len(pics)} icons, {len(codes) * 5 + 2 + 2 * len(cols) + 4 * len(rows) + 4 * len(pics)} bytes")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Packs the pixel letters and icons of the theme Oldschool into StickDesk/pixfont.h.

  python3 tools/pixfont.py           write StickDesk/pixfont.h
  python3 tools/pixfont.py --show    print what the letters look like, accents included, plain, narrow, bold, and bold and narrow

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
####. .###. ####. .#### #.## .#### #### #...# #...# #.....# #...# #...# #####
#...# #...# #...# #...# ##.. #.... .#.. #...# #...# #..#..# .#.#. #...# ...#.
#...# #...# #...# #...# #... .###. .#.. #...# #...# #..#..# ..#.. #...# ..#..
#...# #...# #...# #...# #... ....# .#.. #...# .#.#. #.#.#.# .#.#. #...# .#...
#...# .###. ####. .#### #... ####. ..## .#### ..#.. .#...#. #...# .#### #####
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
# Accents, two rows each, for letters that are 3, 4, 5 and 6 columns wide. Under it stays an empty row, or it grows onto the letter. Bold letters are at least 5 wide and have bold accents.
MARKS = {
    "acute": ({3: "..# .#.", 4: "..#. .#..", 5: "...#. ..#..", 7: "....#.. ...#..."}, {4: "..## .##.", 5: "..##. .##..", 6: "...##. ..##.."}),
    "grave": ({3: "#.. .#.", 4: ".#.. ..#.", 5: ".#... ..#.."}, {4: "##.. .##.", 5: ".##.. ..##.", 6: ".##... ..##.."}),
    "dots": ({3: "... #.#", 4: ".... #..#", 5: "..... .#.#."}, {4: ".... #..#", 5: "..... ##.##", 6: "...... ##..##"}),
    "ring": ({4: ".##. .##.", 5: "..#.. .#.#."}, {5: ".###. .#.#.", 6: "..##.. .#..#."}),
    "hat": ({3: ".#. #.#", 4: ".##. #..#", 5: "..#.. .#.#."}, {4: ".##. #..#", 5: ".###. ##.##", 6: "..##.. ##..##"}),
    "tilde": ({4: ".#.# #.#.", 5: ".##.# #.##."}, {5: ".##.# #.##.", 6: ".###.# #.###."}),
    "dot": ({4: ".... .#..", 5: "..... ..#.."}, {5: "..... .##..", 6: "...... ..##.."}),
    "caron": ({4: "#..# .##.", 5: ".#.#. ..#.."}, {5: "##.## .###.", 6: "##..## ..##.."}),
}
OTHER = {"acute": "áaéeíióoúuýyćcńnśsźzÁAÉEÓOÚUĆCŃNŚSŹZ", "grave": "àaèeìiòoùuÀAÈE", "dots": "äaëeïiöoüuÄAËEÏIÖOÜU", "ring": "åaÅA", "hat": "âaêeîiôoûuÂAÊE", "tilde": "ãañnõoÑN", "dot": "żzŻZ", "caron": "čcěeřršsžzČCŠSŽZ"}
HIGH = 3   # rows above the capitals, for their accents
ROWS = HIGH + 9
# Bold letters that are too wide to just make every stem a dot thicker.
BOLD = {"M": "##....## ###..### ######## ##.##.## ##....## ##....## ##....##", "W": "##....## ##....## ##....## ##.##.## ######## ###..### ##....##",
        "m": "######## ##.##.## ##.##.## ##.##.## ##.##.##", "w": "##....## ##.##.## ##.##.## ######## .##..##."}


def columns(rows, top):
    return [sum((r[x] == "#") << y + top for y, r in enumerate(rows)) for x in range(len(rows[0]))]


def drawn():
    """{letter: columns} without accents, a column is a number with bit 0 for the row at the top, HIGH rows above the capitals"""
    out = {}
    for names, art in LETTERS:
        rows = [r.split() for r in art.strip("\n").split("\n")]
        assert len(rows) == 9 and all(len(r) == len(names) for r in rows), names
        for i, ch in enumerate(names):
            g = [r[i] for r in rows]
            assert len({len(r) for r in g}) == 1, ch
            out[ch] = columns(g, HIGH)
    return out


def narrow(ch, g):
    """One column less for a letter of five, so that a long word still fits with big dots. Never an accented letter: its accent would lose a column too."""
    if len(g) != 5 or ch in "MWTYVvxXkK%&#*+×1mw…@$€4QNy/\\±":
        return g
    if ch in "2zZ?":
        return [g[0], g[1], g[2], g[3] | g[4]]   # a slanted line has a dot in every column
    return [g[0], g[2], g[3], g[4]] if ch in "7R" else [g[0], g[1], g[3], g[4]]


def bold(ch, g):
    if ch in BOLD:
        rows = BOLD[ch].split()
        return columns(rows, HIGH + 7 - len(rows))
    return [a | b for a, b in zip([*g, 0], [0, *g])]


def letters(slim=False, fat=False):
    """{letter: columns}, accents included"""
    base = drawn()
    if slim:
        base = {ch: narrow(ch, g) for ch, g in base.items()}
    if fat:
        base = {ch: bold(ch, g) for ch, g in base.items()}
    out = dict(base)
    for mark, pairs in OTHER.items():
        for ch, b in zip(pairs[::2], pairs[1::2]):
            g = list(base[b])
            if b == "i":   # its dot makes room for the accent
                side = [0, 0] if fat and mark == "dots" else [0]
                g = [*side, *[c & ~(1 << HIGH) for c in g], *side]
            m = columns(MARKS[mark][fat][len(g)].split(), 0 if b.isupper() else 2)
            out[ch] = [c | k for c, k in zip(g, m)]
    for ch, b in zip("ąĄęĘ", "aAeE"):
        g = list(base[b])
        x = len(g) - (1 if ch in "ąĄĘ" else 2)
        for i in range(x - 1 - fat, x + 1):
            g[i] |= (i < x) << 7 + HIGH | (i >= x - fat) << 8 + HIGH
        out[ch] = g
    g = list(base["c"])
    x = (len(g) - 1) // 2
    g[x] |= 3 << 7 + HIGH
    g[x - 1] |= 1 << 8 + HIGH
    if fat:
        g[x + 1] |= 1 << 7 + HIGH
    out["ç"] = g
    return dict(sorted(out.items()))


def icons():
    blocks = (ROOT / "tools/pixicons.txt").read_text().split("\n\n")
    out = []
    for b in blocks:
        rows = [r for r in b.strip("\n").split("\n") if r and not r.startswith("//")]
        if rows:
            out.append(rows)
    return out


def main():
    fonts = [letters(slim, fat) for fat in (False, True) for slim in (False, True)]
    if "--show" in sys.argv:
        for ch in fonts[0]:
            print(ch)
            for y in range(ROWS):
                print("  " + "  ".join("".join(".#"[c >> y & 1] for c in f[ch]).ljust(8) for f in fonts))
        return
    codes, at, cols = [ord(ch) for ch in fonts[0]], [], []
    for f in fonts:
        at.append([])
        for g in f.values():
            at[-1].append(len(cols))
            cols += g
        at[-1].append(len(cols))
    pics = icons()
    lines = ["// Letters and icons of the theme Oldschool, made by tools/pixfont.py. Don't change this file, change that one.", "#pragma once", "#include <stdint.h>",
             f"enum {{ PXN = {len(codes)}, PXHIGH = {HIGH}, PXROWS = {ROWS} }};",
             "static const uint16_t PXCODE[PXN]={" + ",".join(map(str, codes)) + "};",
             "static const uint16_t PXAT[4][PXN+1]={" + ",".join("{" + ",".join(map(str, a)) + "}" for a in at) + "};   // plain, narrow, bold, bold and narrow",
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
    print(f"{len(codes)} letters, {len(pics)} icons, {len(codes) * 10 + 8 + 2 * len(cols) + 4 * len(rows) + 4 * len(pics)} bytes")


if __name__ == "__main__":
    main()

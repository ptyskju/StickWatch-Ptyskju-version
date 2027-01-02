#!/usr/bin/env python3
"""Makes a GIF of a clock face on the emulated StickDesk, while it is turned in your hand.

  python3 tests/gif.py                                   Digital with Stars, from 90 to 0 degrees -> stickdesk.gif
  python3 tests/gif.py --face rings --bg snow --turn 90 270 -o snow.gif
  python3 tests/gif.py --bg all                          all backgrounds next to each other

The degrees are those of Rotate screen in Settings. The grey bar is KEY1, the bump on the side KEY2.
What you see went through StickDesk's own code, M5GFX's display driver and an emulated display chip. Needs Pillow (pip install pillow) and what run.py needs.
"""
import argparse, os, pathlib, struct, subprocess, sys, tempfile
from PIL import Image, ImageDraw

HERE = pathlib.Path(__file__).resolve().parent
FACES = dict(rev=0, digital=5, rings=6, words=8)            # those with a moving background, as in the FACE_ list in ui.h
BGS = ["off", "stars", "waves", "snow", "code", "aurora"]   # the order of the BG_ list
SIZE, GLASS = 316, (135, 240)


def film(face, bg, theme, turn, libs, build):
    rot = [(4 - d // 90) % 4 for d in turn]
    with tempfile.TemporaryDirectory() as tmp:
        out = pathlib.Path(tmp) / "film"
        env = dict(os.environ, GIF_OUT=str(out), GIF_SET=f"{face},{bg},{theme},{rot[0]},{rot[1]}")
        cmd = [sys.executable, str(HERE / "run.py"), "gif"] + (["--libs", libs] if libs else []) + (["--build", build] if build else [])
        r = subprocess.run(cmd, env=env, capture_output=True, text=True)
        if r.returncode:
            sys.exit(r.stdout + r.stderr)
        raw = out.read_bytes()
    n = 4 + GLASS[0] * GLASS[1] * 2
    return [(struct.unpack_from("<f", raw, i)[0], raw[i + 4:i + n]) for i in range(0, len(raw), n)]


def draw(angle, px):
    """The stick at this angle: case, glass and keys, seen by someone who stays where they are."""
    im = Image.new("RGB", (SIZE, SIZE), (236, 236, 240))
    d = ImageDraw.Draw(im)
    x, y = (SIZE - GLASS[0]) // 2, (SIZE - GLASS[1]) // 2 - 12
    d.rounded_rectangle((x - 9, y - 9, x + GLASS[0] + 8, y + GLASS[1] + 32), 14, (70, 70, 78))
    d.rounded_rectangle((x + 35, y + GLASS[1] + 9, x + 99, y + GLASS[1] + 23), 7, (190, 190, 200))
    d.rounded_rectangle((x + GLASS[0] + 8, y + 149, x + GLASS[0] + 13, y + 217), 2, (190, 190, 200))
    im.paste(Image.frombytes("RGB", GLASS, px, "raw", "BGR;16"), (x, y))
    return im.rotate(-angle, Image.BICUBIC, fillcolor=(236, 236, 240))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--face", choices=FACES, default="digital")
    ap.add_argument("--bg", choices=BGS + ["all"], default="stars")
    ap.add_argument("--theme", type=int, default=1, help="number in the THEMES list in ui.cpp, 1 is Neon")
    ap.add_argument("--turn", type=int, nargs=2, default=[90, 0], choices=[0, 90, 180, 270], metavar=("FROM", "TO"))
    ap.add_argument("-o", default="stickdesk.gif")
    ap.add_argument("--libs")
    ap.add_argument("--build")
    opt = ap.parse_args()
    which = BGS[1:] if opt.bg == "all" else [opt.bg]
    films = [film(FACES[opt.face], BGS.index(b), opt.theme, opt.turn, opt.libs, opt.build) for b in which]
    frames = []
    for shot in zip(*films):
        im = Image.new("RGB", (SIZE * len(shot), SIZE + 18), (236, 236, 240))
        for i, (angle, px) in enumerate(shot):
            im.paste(draw(angle, px), (i * SIZE, 18))
            ImageDraw.Draw(im).text((i * SIZE + 10, 5), which[i], fill=(40, 40, 48))
        frames.append(im)
    pal = Image.new("RGB", (frames[0].width, frames[0].height * 3))   # one palette for the whole film, or the colours flicker
    for i, k in enumerate((0, len(frames) // 2, -1)):
        pal.paste(frames[k], (0, i * frames[0].height))
    pal = pal.quantize(255)
    frames = [f.quantize(palette=pal, dither=Image.Dither.NONE) for f in frames]
    frames[0].save(opt.o, save_all=True, append_images=frames[1:], duration=40, loop=0, optimize=False)
    print(f"{opt.o}: {len(frames)} pictures, {os.path.getsize(opt.o) // 1024} kB")


if __name__ == "__main__":
    main()

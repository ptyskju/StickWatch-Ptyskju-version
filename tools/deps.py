#!/usr/bin/env python3
"""Are the parts StickDesk is built with up to date? Compares the versions in firmware.yml and THIRD_PARTY.md with the official indexes.

  python3 tools/deps.py

Changes nothing. Exit code 0: all current, 1: something newer exists, 2: a version couldn't be looked up, so the answer is not complete.
.github/workflows/deps.yml runs this every week and puts the table in an issue.
"""
import gzip, json, pathlib, re, sys, time, urllib.request

ROOT = pathlib.Path(__file__).resolve().parent.parent
CORE = "https://espressif.github.io/arduino-esp32/package_esp32_index.json"
LIBS = "https://downloads.arduino.cc/libraries/library_index.json.gz"
NPM = "https://registry.npmjs.org/esp-web-tools"


def get(url):
    for wait in (5, 20, None):
        try:
            with urllib.request.urlopen(url, timeout=60) as r:
                data = r.read()
            break
        except OSError:
            if wait is None:
                raise
            time.sleep(wait)
    return json.loads(gzip.decompress(data) if url.endswith(".gz") else data)


def key(v):
    return [int(n) for n in v.split(".")]


def releases(versions):   # without alphas and release candidates
    return sorted({v for v in versions if re.fullmatch(r"\d+\.\d+\.\d+", v)}, key=key)


def find(pattern, text, what):
    m = re.search(pattern, text, re.M)
    if not m:
        sys.exit(f"{what}: version not found, has the file changed?")
    return m[1]


def main():
    yml = (ROOT / ".github/workflows/firmware.yml").read_text()
    third = (ROOT / "THIRD_PARTY.md").read_text()
    libs = ("M5Unified", "M5GFX", "NimBLE-Arduino")
    ours = {"esp32 core": find(r"^  CORE: (\S+)", yml, "esp32 core")}
    ours |= {n: find(rf"{n}@([\d.]+)", yml, n) for n in libs}
    ours["esp-web-tools"] = find(r"ESP Web Tools ([\d.]+)", third, "ESP Web Tools")
    sources = (
        (CORE, lambda d: {"esp32 core": [p["version"] for p in d["packages"][0]["platforms"]]}),
        (LIBS, lambda d: {n: [x["version"] for x in d["libraries"] if x["name"] == n] for n in libs}),
        (NPM, lambda d: {"esp-web-tools": list(d["versions"])}),
    )
    known = {}
    for url, read in sources:
        try:
            known |= read(get(url))
        except (OSError, ValueError, KeyError) as e:
            print(f"could not read {url}: {e}", file=sys.stderr)
    behind = unknown = False
    print(f"{'':16}{'ours':>9}{'same major':>12}{'newest':>9}")
    for name, v in ours.items():
        r = releases(known.get(name, []))
        if not r:
            unknown = True
            print(f"{name:16}{v:>9}{'?':>12}{'?':>9}")
            continue
        same = [x for x in r if key(x)[0] == key(v)[0]]
        note = "   behind" if same and key(same[-1]) > key(v) else "   new major" if key(r[-1]) > key(v) else ""
        behind |= bool(note)
        print(f"{name:16}{v:>9}{same[-1] if same else '-':>12}{r[-1]:>9}{note}")
    print("\nNewer is not always safer: read the advisories before updating, see CLAUDE.md.")
    return 2 if unknown else int(behind)


if __name__ == "__main__":
    sys.exit(main())

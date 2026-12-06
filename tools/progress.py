#!/usr/bin/env python3
"""Report how much of each module's game code matches.

  python tools/progress.py            # print the table
  python tools/progress.py --write    # also replace the table in README.md

Run `ninja` first: it compares build/<module>/target/*.obj with
build/<module>/base/*.obj the same way tools/fncmp.py does.

A function counts as matched when every instruction matches (fncmp 100%).
Totals are the functions in config/<module>/symbols.txt (kind=func or
kind=leaf) inside the module's game-code range below; middleware and CRT
are out of scope (see AGENTS.md) and are not counted.
"""
import argparse, contextlib, io, os, sys, tomllib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import fncmp  # noqa: E402

# Game-code VA ranges [start, end).
RANGES = {
    # AGENTS.md: game code is roughly RVA 0x01E460-0x992870; CRI, Crypto++,
    # CRT and Havok follow.
    "DBXV2": (0x14001E460, 0x140992870),
    # YEBIS starts at about 0x18007e000.
    "render_pass_x64": (0x180000000, 0x18007E000),
    # The statically linked CRT starts at 0x180104a70.
    "xgcore": (0x180000000, 0x180104A70),
}
BEGIN, END = "<!-- progress:begin -->", "<!-- progress:end -->"


def load_symbols(mod):
    syms = {}
    for line in open(os.path.join(ROOT, f"config/{mod}/symbols.txt"), encoding="utf-8"):
        f = line.split()
        if len(f) < 4 or not f[0].startswith("0x"):
            continue
        kind = next((x[5:] for x in f if x.startswith("kind=")), "")
        syms[int(f[0], 16)] = (int(f[1], 16), f[2], kind)
    return syms


def module_progress(mod):
    lo, hi = RANGES[mod]
    syms = load_symbols(mod)
    game = {va: s for va, s in syms.items() if lo <= va < hi and s[2] in ("func", "leaf")}
    total_n, total_b = len(game), sum(s[0] for s in game.values())
    done_n = done_b = 0
    upath = os.path.join(ROOT, f"config/{mod}/units.toml")
    units = tomllib.load(open(upath, "rb")).get("unit", []) if os.path.exists(upath) else []
    for u in units:
        t = os.path.join(ROOT, f"build/{mod}/target/{u['name']}.obj")
        b = os.path.join(ROOT, f"build/{mod}/base/{u['name']}.obj")
        if not (os.path.exists(t) and os.path.exists(b)):
            continue
        T, B = fncmp.read_coff(t), fncmp.read_coff(b)
        for v in u["functions"]:
            va = int(v, 16)
            if va not in game:
                continue
            size, name, _ = game[va]
            if name in T and name in B:
                with contextlib.redirect_stdout(io.StringIO()):
                    ok = fncmp.compare(name, T[name], B[name], False)
                if ok:
                    done_n += 1
                    done_b += size
    return done_n, total_n, done_b, total_b


def table():
    rows = ["| Module | Functions matched | % functions | % code bytes |", "|---|---:|---:|---:|"]
    for mod in RANGES:
        n, tn, b, tb = module_progress(mod)
        rows.append(f"| `{mod}` | {n} / {tn} | {100.0 * n / tn:.2f}% | {100.0 * b / tb:.2f}% |")
    return "\n".join(rows)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--write", action="store_true", help="update the table in README.md")
    a = ap.parse_args()
    t = table()
    print(t)
    if a.write:
        p = os.path.join(ROOT, "README.md")
        s = open(p, encoding="utf-8").read()
        i, j = s.index(BEGIN) + len(BEGIN), s.index(END)
        open(p, "w", encoding="utf-8", newline="").write(s[:i] + "\n" + t + "\n" + s[j:])


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Report how much of each module's game code matches.

  python tools/progress.py            # print the table
  python tools/progress.py --write    # also replace the table in README.md

Run `ninja` first: it compares build/<module>/target/*.obj with
build/<module>/base/*.obj the same way tools/fncmp.py does.

A function counts as matched when every instruction matches (fncmp 100%).
Relocation targets are not part of that score; tools/reloc_targets.py reports
matched functions whose relocations refer to a different retail address.
Totals are the functions in config/<module>/symbols.txt (kind=func or
kind=leaf) inside the module's game-code range below; middleware and CRT
are out of scope (see AGENTS.md) and are not counted. Byte totals include
chained fragments of those functions, as in the target objects. Matched
functions must belong to a unit with source in the checkout. A base object
older than its source or quoted local headers is skipped until rebuilt. Target
receipts validate per-unit membership, symbol maps, extraction tools and the
available image; old targets without receipts use conservative timestamps.
"""
import argparse, os, sys, tomllib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import fncmp  # noqa: E402
from xv2split import full_size, load_symbols  # noqa: E402
from unit_inputs import target_issues, base_issues  # noqa: E402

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


def game_functions(mod, syms):
    """Map each in-scope function VA to its size including chained fragments."""
    lo, hi = RANGES[mod]
    return {
        va: full_size(syms, va)
        for va, (_, _, kind) in syms.items()
        if lo <= va < hi and kind in ("func", "leaf")
    }


def matched_functions(mod, syms, game_sizes):
    """Yield (va, unit name, target path, base path) once per matched function."""
    symbols_path = os.path.join(ROOT, f"config/{mod}/symbols.txt")
    by_name = {symbol[1]: va for va, symbol in syms.items()}
    upath = os.path.join(ROOT, f"config/{mod}/units.toml")
    if not os.path.exists(upath):
        return
    with open(upath, "rb") as manifest:
        units = tomllib.load(manifest).get("unit", [])
    fingerprint_cache = {}

    matched = set()
    for u in units:
        unit = u["name"]
        source = os.path.join(ROOT, f"src/{mod}/{unit}.cpp")
        t = os.path.join(ROOT, f"build/{mod}/target/{unit}.obj")
        b = os.path.join(ROOT, f"build/{mod}/base/{unit}.obj")
        if not all(os.path.isfile(path) for path in (source, t, b)):
            continue
        if base_issues(ROOT, mod, source, b) or target_issues(
                ROOT, mod, u, t, symbols_path, upath, fingerprint_cache):
            continue
        T, B = fncmp.read_coff(t), fncmp.read_coff(b)
        for v in u["functions"]:
            va = int(v, 16) if v.startswith("0x") else by_name[v]
            if va not in game_sizes or va in matched:
                continue
            _, name, _ = syms[va]
            if name in T and name in B and fncmp.matches(T[name], B[name]):
                matched.add(va)
                yield va, unit, t, b


def module_progress(mod):
    syms = load_symbols(os.path.join(ROOT, f"config/{mod}/symbols.txt"))
    game_sizes = game_functions(mod, syms)
    matched = [va for va, *_ in matched_functions(mod, syms, game_sizes)]
    return (len(matched), len(game_sizes),
            sum(game_sizes[va] for va in matched), sum(game_sizes.values()))


def table():
    rows = ["| Module | Functions matched | % functions | % code bytes |", "|---|---:|---:|---:|"]
    for mod in RANGES:
        n, tn, b, tb = module_progress(mod)
        rows.append(f"| `{mod}` | {n} / {tn} | {fncmp.format_percentage(n, tn)} | "
                    f"{fncmp.format_percentage(b, tb)} |")
    return "\n".join(rows)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--write", action="store_true", help="update the table in README.md")
    a = ap.parse_args()
    t = table()
    print(t)
    if a.write:
        p = os.path.join(ROOT, "README.md")
        with open(p, encoding="utf-8", newline="") as readme:
            contents = readme.read()
        start = contents.index(BEGIN) + len(BEGIN)
        end = contents.index(END, start)
        newline = "\r\n" if contents.startswith("\r\n", start) else "\n"
        updated = contents[:start] + newline + t.replace("\n", newline) + newline + contents[end:]
        if updated != contents:
            with open(p, "w", encoding="utf-8", newline="") as readme:
                readme.write(updated)


if __name__ == "__main__":
    main()

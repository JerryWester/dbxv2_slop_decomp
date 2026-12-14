#!/usr/bin/env python3
"""Report how much of each module's game code matches.

  python tools/progress.py            # print the table
  python tools/progress.py --write    # also replace the tables in README.md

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

For the modules in SIZE_TABLE_MODULES (DBXV2) a second table splits the
functions left by size, using the same sizes as the byte totals. A function
left is a "parked draft" when a unit in units.toml lists it and that unit has
source in src/<module>/, and "never drafted" otherwise.
"""
import argparse, bisect, os, sys, tomllib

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
SIZE_BEGIN, SIZE_END = "<!-- size-progress:begin -->", "<!-- size-progress:end -->"
# Modules that also get the "functions left, by size" table.
SIZE_TABLE_MODULES = ("DBXV2",)
# Lower bounds of the size buckets in bytes; the last bucket is open-ended.
SIZE_BUCKETS = (0, 32, 64, 128, 256, 512, 1024, 2048, 4096)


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


def drafted_functions(mod, syms):
    """Return the VAs listed by units whose source exists in the checkout."""
    upath = os.path.join(ROOT, f"config/{mod}/units.toml")
    if not os.path.exists(upath):
        return set()
    with open(upath, "rb") as manifest:
        units = tomllib.load(manifest).get("unit", [])
    by_name = {symbol[1]: va for va, symbol in syms.items()}
    drafted = set()
    for u in units:
        if not os.path.isfile(os.path.join(ROOT, f"src/{mod}/{u['name']}.cpp")):
            continue
        for v in u["functions"]:
            va = int(v, 16) if v.startswith("0x") else by_name.get(v)
            if va is not None:
                drafted.add(va)
    return drafted


def module_state(mod):
    """Return (symbols, in-scope sizes, matched VAs) for a module."""
    syms = load_symbols(os.path.join(ROOT, f"config/{mod}/symbols.txt"))
    game_sizes = game_functions(mod, syms)
    matched = {va for va, *_ in matched_functions(mod, syms, game_sizes)}
    return syms, game_sizes, matched


def module_progress(mod, state=None):
    _, game_sizes, matched = state or module_state(mod)
    return (len(matched), len(game_sizes),
            sum(game_sizes[va] for va in matched), sum(game_sizes.values()))


def bucket_label(i):
    lo = SIZE_BUCKETS[i]
    if i + 1 == len(SIZE_BUCKETS):
        return f"{lo}+"
    return f"{lo}-{SIZE_BUCKETS[i + 1] - 1}"


def size_buckets(mod, state=None):
    """Per size bucket: (label, left, never drafted, parked draft, bytes left, matched, total)."""
    syms, game_sizes, matched = state or module_state(mod)
    drafted = drafted_functions(mod, syms)
    rows = [[bucket_label(i), 0, 0, 0, 0, 0, 0] for i in range(len(SIZE_BUCKETS))]
    for va, size in game_sizes.items():
        i = bisect.bisect_right(SIZE_BUCKETS, size) - 1
        row = rows[max(i, 0)]
        row[6] += 1
        if va in matched:
            row[5] += 1
            continue
        row[1] += 1
        row[2 if va not in drafted else 3] += 1
        row[4] += size
    return [tuple(row) for row in rows]


def size_table(mod, state=None):
    rows = [f"`{mod}` functions left, by size:", "",
            "| Size (bytes) | Left | Never drafted / parked draft | Bytes left | Matched |",
            "|---|---:|---:|---:|---:|"]
    buckets = size_buckets(mod, state)
    for label, left, never, parked, nbytes, n, total in buckets:
        rows.append(f"| {label} | {left} | {never} / {parked} | {nbytes:,} | {n} / {total} |")
    rows.append(f"| **Total** | **{sum(r[1] for r in buckets)}** | | "
                f"**{sum(r[4] for r in buckets):,}** | |")
    return "\n".join(rows)


def table(states=None):
    states = states if states is not None else {}
    rows = ["| Module | Functions matched | % functions | % code bytes |", "|---|---:|---:|---:|"]
    for mod in RANGES:
        n, tn, b, tb = module_progress(mod, states.get(mod))
        rows.append(f"| `{mod}` | {n} / {tn} | {fncmp.format_percentage(n, tn)} | "
                    f"{fncmp.format_percentage(b, tb)} |")
    return "\n".join(rows)


def size_tables(states=None):
    states = states if states is not None else {}
    return "\n\n".join(size_table(mod, states.get(mod))
                       for mod in SIZE_TABLE_MODULES if mod in RANGES)


def replace_block(contents, begin, end_marker, text):
    """Replace the text between two markers; leave contents alone without them."""
    if begin not in contents:
        return contents
    start = contents.index(begin) + len(begin)
    end = contents.index(end_marker, start)
    newline = "\r\n" if contents.startswith("\r\n", start) else "\n"
    return contents[:start] + newline + text.replace("\n", newline) + newline + contents[end:]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--write", action="store_true", help="update the tables in README.md")
    a = ap.parse_args()
    states = {mod: module_state(mod) for mod in RANGES}
    t = table(states)
    print(t)
    sizes = size_tables(states)
    if sizes:
        print()
        print(sizes)
    if a.write:
        p = os.path.join(ROOT, "README.md")
        with open(p, encoding="utf-8", newline="") as readme:
            contents = readme.read()
        if BEGIN not in contents:
            raise SystemExit(f"README.md has no {BEGIN} marker")
        updated = replace_block(contents, BEGIN, END, t)
        if sizes:
            updated = replace_block(updated, SIZE_BEGIN, SIZE_END, sizes)
        if updated != contents:
            with open(p, "w", encoding="utf-8", newline="") as readme:
                readme.write(updated)


if __name__ == "__main__":
    main()

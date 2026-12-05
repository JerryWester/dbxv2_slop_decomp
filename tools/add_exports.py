#!/usr/bin/env python3
"""Add exported symbols that are missing from a symbols.txt.

  add_exports.py IMAGE config/<mod>/symbols.txt

`xv2split.py symbols` only finds functions with .pdata or a direct call, so
small exported leaf functions (getters, inline-able methods) and exported
data were missing. This adds them in place, keeping every existing line:
functions as kind=leaf (size up to the next symbol, int3 padding trimmed),
data as kind=data.
"""
import bisect, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from xv2split import Image, load_symbols


def main():
    image, path = sys.argv[1:3]
    img = Image(image)
    B = img.base
    syms = load_symbols(path)
    new = {}
    for s in img.pe.DIRECTORY_ENTRY_EXPORT.symbols:
        if not s.name or not s.address:
            continue
        va = B + s.address
        if va in syms:
            continue
        new[va] = (0, s.name.decode(), "leaf" if img.in_text(s.address) else "data")
    starts = sorted(set(syms) | set(new))

    def leaf_size(va):
        i = bisect.bisect_right(starts, va)
        nxt = starts[i] if i < len(starts) else B + img.text[1]
        return len(img.mem[va - B: nxt - B].rstrip(b"\xcc"))

    for va, (_, name, kind) in list(new.items()):
        if kind == "leaf":
            new[va] = (leaf_size(va), name, kind)
    # Leaf sizes from xv2split ran to the next .pdata function; clip them to
    # the next symbol now that more starts are known.
    clip = {va: leaf_size(va) for va, v in syms.items() if v[2] == "leaf" and leaf_size(va) < v[0]}
    lines = open(path).read().splitlines()
    out, keys = [], sorted(new)
    k = 0
    for line in lines:
        head = line.split()
        if head and head[0].startswith("0x"):
            va = int(head[0], 16)
            while k < len(keys) and keys[k] < va:
                size, name, kind = new[keys[k]]
                out.append(f"{keys[k]:#x} {size:#x} {name} kind={kind}  # exact (export)")
                k += 1
        if head and head[0].startswith("0x") and int(head[0], 16) in clip:
            va = int(head[0], 16)
            line = f"{head[0]} {clip[va]:#x} " + line.split(None, 2)[2]
        out.append(line)
    for key in keys[k:]:
        size, name, kind = new[key]
        out.append(f"{key:#x} {size:#x} {name} kind={kind}  # exact (export)")
    open(path, "w", newline="\n").write("\n".join(out) + "\n")
    funcs = sum(1 for v in new.values() if v[2] == "leaf")
    print(f"{path}: added {funcs} functions, {len(new) - funcs} data, clipped {len(clip)} leaf sizes")


if __name__ == "__main__":
    main()

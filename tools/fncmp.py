#!/usr/bin/env python3
"""Compare functions in two AMD64 COFF objects, without objdiff.

  fncmp.py TARGET.obj BASE.obj [SYMBOL ...] [-v]

For each function symbol in TARGET (or the ones named), finds the symbol of
the same name in BASE and compares instructions and undecodable bytes.
Relocations are compared by offset and type. Symbol names appear in verbose
output and may differ between objects; tools/reloc_targets.py checks whether
they name the same retail address. Exit status 0 only when every function
matches. Truncated COFF sections and tables are rejected before comparison.
Use it for CI and quick checks; objdiff remains the main matching UI.
"""
import argparse, struct, sys
from bisect import bisect_right
import capstone

from coff import IMAGE_FILE_MACHINE_AMD64, IMAGE_REL_AMD64_ADDR64

TEXT = 0x20
IMAGE_SYM_CLASS_STATIC = 3
IMAGE_REL_AMD64_SECTION = 0xA
IMAGE_REL_AMD64_SECREL7 = 0xC
RELOCATION_WIDTHS = {
    IMAGE_REL_AMD64_ADDR64: 8,
    **dict.fromkeys(range(0x2, 0xA), 4),  # ADDR32, ADDR32NB and REL32 through REL32_5.
    IMAGE_REL_AMD64_SECTION: 2,
    0xB: 4,   # SECREL
    0xE: 4,   # SREL32
    0x10: 4,  # SSPAN32
}


def read_coff(path):
    """Map each external code symbol to (bytes, {offset: (symbol, relocation type)})."""
    return read_object(path)[0]


def read_object(path):
    """Return (functions as in read_coff, names of file-local symbols)."""
    with open(path, "rb") as obj:
        d = obj.read()
    header_format = "<HHIIIHH"
    if len(d) < struct.calcsize(header_format):
        raise ValueError(f"{path}: truncated COFF file header")
    machine, nsec, _, symoff, nsym, opt, _ = struct.unpack_from(header_format, d)
    if machine != IMAGE_FILE_MACHINE_AMD64:
        raise ValueError(f"{path}: expected an AMD64 COFF object, found machine {machine:#06x}")

    def require_range(offset, size, description):
        if offset + size > len(d):
            raise ValueError(f"{path}: truncated COFF {description}")

    require_range(20, opt + 40 * nsec, "section table")

    def sname(raw):
        if raw[:4] == b"\0\0\0\0":
            off = struct.unpack_from("<I", raw, 4)[0]
            return strtab[off:strtab.index(b"\0", off)].decode()
        return raw.rstrip(b"\0").decode()

    secs = []
    for i in range(nsec):
        h = d[20 + opt + 40 * i: 60 + opt + 40 * i]
        size, raw, rel, _, nrel, _, ch = struct.unpack_from("<IIIIHHI", h, 16)
        if raw:
            require_range(raw, size, f"section {i + 1} data")
        require_range(rel, 10 * nrel, f"section {i + 1} relocations")
        secs.append(dict(data=d[raw:raw + size] if raw else b"", relocs=[struct.unpack_from("<IIH", d, rel + 10 * j) for j in range(nrel)], ch=ch))
    require_range(symoff, 18 * nsym, "symbol table")
    strtab = b""
    if symoff:
        string_offset = symoff + 18 * nsym
        require_range(string_offset, 4, "string table header")
        string_size = struct.unpack_from("<I", d, string_offset)[0]
        if string_size < 4:
            raise ValueError(f"{path}: invalid COFF string table size {string_size}")
        require_range(string_offset, string_size, "string table")
        strtab = d[string_offset:string_offset + string_size]
    syms, i = [], 0
    while i < nsym:
        r = d[symoff + 18 * i: symoff + 18 * i + 18]
        val, sec, typ, cls, naux = struct.unpack_from("<IhHBB", r, 8)
        if i + 1 + naux > nsym:
            raise ValueError(f"{path}: truncated COFF auxiliary symbols")
        syms.append(dict(name=sname(r[:8]), value=val, sec=sec, typ=typ, cls=cls))
        syms.extend([None] * naux)
        i += 1 + naux
    code_symbols = [
        s for s in syms
        if s and s["sec"] > 0
        and (s["cls"] == 2 or (s["cls"] == 3 and (s["typ"] & 0x30) == 0x20))
        and secs[s["sec"] - 1]["ch"] & TEXT
    ]
    offsets_by_section = {}
    for symbol in code_symbols:
        offsets_by_section.setdefault(symbol["sec"], []).append(symbol["value"])
    for offsets in offsets_by_section.values():
        offsets.sort()

    funcs = {}
    for symbol in code_symbols:
        section_number = symbol["sec"]
        section = secs[section_number - 1]
        start = symbol["value"]
        offsets = offsets_by_section[section_number]
        next_index = bisect_right(offsets, start)
        end = offsets[next_index] if next_index < len(offsets) else len(section["data"])
        relocs = {
            offset - start: (syms[index]["name"], kind)
            for offset, index, kind in section["relocs"] if start <= offset < end
        }
        funcs[symbol["name"]] = (section["data"][start:end], relocs)
    local_names = {s["name"] for s in syms if s and s["cls"] == IMAGE_SYM_CLASS_STATIC}
    return funcs, local_names


def norm(code, relocs):
    b = bytearray(code)
    for offset, (_, kind) in relocs.items():
        if kind == IMAGE_REL_AMD64_SECREL7:
            b[offset] &= 0x80
        elif kind in RELOCATION_WIDTHS:
            end = min(offset + RELOCATION_WIDTHS[kind], len(b))
            b[offset:end] = bytes(end - offset)
    return bytes(b)


def relocation_types(relocs):
    return {offset: kind for offset, (_, kind) in relocs.items()}


def matches(target, base):
    target_code, target_relocs = target
    base_code, base_relocs = base
    return (
        bool(target_code)
        and len(target_code) == len(base_code)
        and relocation_types(target_relocs) == relocation_types(base_relocs)
        and norm(target_code, target_relocs) == norm(base_code, base_relocs)
    )


def format_percentage(matched, total):
    if not total:
        return "0.00%"
    if matched == total:
        return "100.00%"
    return f"{min(100.0 * matched / total, 99.99):.2f}%"


def instruction_relocations(instruction, relocs):
    if instruction is None:
        return {}
    start = instruction.address
    end = start + instruction.size
    return {offset - start: item for offset, item in relocs.items() if start <= offset < end}


def compare(name, t, b, verbose):
    (tc, tr), (bc, br) = t, b
    if matches(t, b):
        print(f"100.00%  {name}  ({len(tc):#x} vs {len(bc):#x} bytes)")
        return True

    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    cs.skipdata = True  # Compare undecodable bytes instead of stopping at them.
    ti = list(cs.disasm(norm(tc, tr), 0)); bi = list(cs.disasm(norm(bc, br), 0))
    same = 0
    lines = []
    for k in range(max(len(ti), len(bi))):
        a = ti[k] if k < len(ti) else None
        c = bi[k] if k < len(bi) else None
        ok = a is not None and c is not None and a.bytes == c.bytes
        a_relocs = instruction_relocations(a, tr)
        c_relocs = instruction_relocations(c, br)
        ok = ok and relocation_types(a_relocs) == relocation_types(c_relocs)
        same += ok
        if verbose:
            mark = (" " if a_relocs == c_relocs else "~") if ok else "!"
            a_labels = " ".join(f"+{offset:#x}:{symbol}" for offset, (symbol, _) in sorted(a_relocs.items()))
            c_labels = " ".join(f"+{offset:#x}:{symbol}" for offset, (symbol, _) in sorted(c_relocs.items()))
            lines.append(f"{mark} {a.mnemonic + ' ' + a.op_str if a else '':44s} {a_labels:30.30s} | "
                         f"{c.mnemonic + ' ' + c.op_str if c else '':44s} {c_labels}")
    total = max(len(ti), len(bi)) or 1
    pct = format_percentage(same, total)
    print(f"{pct:>7}  {name}  ({len(tc):#x} vs {len(bc):#x} bytes)")
    if verbose:
        print("\n".join(lines))
    return False


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("target"); ap.add_argument("base"); ap.add_argument("symbols", nargs="*")
    ap.add_argument("-v", "--verbose", action="store_true")
    a = ap.parse_args()
    try:
        T, Bf = read_coff(a.target), read_coff(a.base)
    except (OSError, ValueError) as error:
        ap.error(str(error))
    symbols = a.symbols or [name for name in T if not name.startswith("$")]
    if not symbols:
        ap.error(f"{a.target}: no function symbols to compare")

    ok = True
    for name in symbols:
        missing = [side for side, functions in (("target", T), ("base", Bf)) if name not in functions]
        if missing:
            print(f"  ----   {name}  (missing from {' and '.join(missing)})")
            ok = False
            continue
        ok &= compare(name, T[name], Bf[name], a.verbose)
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()

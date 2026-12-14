#!/usr/bin/env python3
"""Report matched functions whose relocations refer to another retail address.

  reloc_targets.py                         # every module, all matched functions
  reloc_targets.py --module DBXV2 --unit Game/Menu/TtlMenuPopup
  reloc_targets.py --calls --limit 0       # calls and jumps only, every finding
  reloc_targets.py --json

Run `ninja` first. fncmp.py and progress.py compare relocation offsets and
types but not targets, so a 100% function can still call the wrong callee.
This report covers the functions progress.py counts as matched and does not
change their score. The retail address of a relocation is the target object's
symbol plus the addend in its field. Each base relocation is classified as:

  verified    the base symbol resolves to that address
  mismatch    the base symbol resolves to a different address
  conflict    the base symbol is unknown, and matched functions in the module
              place it at more than one retail address
  unresolved  the base symbol is unknown and nothing contradicts it
  local       a reference inside the function, such as a jump table

A base symbol resolves through config/<module>/symbols.txt, or through the
address in a placeholder identifier (sub_140049330, ?dat_14158d110@...).
One symbol has one address in the image, so a conflict proves that some use is
wrong or that two things share a name, but not which. Conflict findings list
the uses per address and the other base symbols found at each address. Uses
away from the single most common address are counted as suspect; start there.
`unresolved` is missing evidence, not a verified target. File-local symbols
are compared only within their own object.

Exit status: 0 without findings, 1 with findings, 2 when nothing was compared.
"""
import argparse, json, os, re, sys
from collections import Counter, defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fncmp  # noqa: E402
import progress  # noqa: E402
from xv2split import load_symbols  # noqa: E402

# The symbol's own identifier: a C name, or the first name of a mangled one.
IDENTIFIER = re.compile(r"\??([A-Za-z_]\w*)(?=@|$)")
PLACEHOLDER = re.compile(r"(?:sub|dat|loc|frag)_([0-9a-f]{9,16})")
STATUSES = ("verified", "mismatch", "conflict", "unresolved", "local")


def resolve(name, by_name):
    """Return the address a symbol name stands for, or None."""
    if name in by_name:
        return by_name[name]
    identifier = IDENTIFIER.match(name)
    placeholder = identifier and PLACEHOLDER.fullmatch(identifier.group(1))
    return int(placeholder.group(1), 16) if placeholder else None


def addend(code, offset, kind):
    width = fncmp.RELOCATION_WIDTHS.get(kind, 0)
    if width < 4:  # SECTION and SECREL7 do not hold an address.
        return 0
    return int.from_bytes(code[offset:offset + width], "little", signed=True)


def is_call(code, offset):
    """True when the relocated field is the operand of a call or jump."""
    before = code[max(offset - 2, 0):offset]
    return (before[-1:] in (b"\xe8", b"\xe9")                                  # call/jmp rel32
            or before in (b"\xff\x15", b"\xff\x25")                            # call/jmp [rip+x]
            or len(before) == 2 and before[0] == 0x0F and before[1] & 0xF0 == 0x80)  # jcc rel32


def function_relocations(target, base):
    """Yield (offset, is call, target symbol, addend, base symbol, addend)."""
    (target_code, target_relocs), (base_code, base_relocs) = target, base
    for offset, (target_name, kind) in sorted(target_relocs.items()):
        yield (offset, is_call(target_code, offset),
               target_name, addend(target_code, offset, kind),
               base_relocs[offset][0], addend(base_code, offset, kind))


def check_module(mod):
    """Return one record per relocation of every matched function in MOD."""
    syms = load_symbols(os.path.join(progress.ROOT, f"config/{mod}/symbols.txt"))
    by_name = {name: va for va, (_, name, _) in syms.items()}
    objects = {}
    records = []
    matched = progress.matched_functions(mod, syms, progress.game_functions(mod, syms))
    for va, unit, target_path, base_path in matched:
        if unit not in objects:
            objects[unit] = (fncmp.read_coff(target_path), *fncmp.read_object(base_path))
        targets, bases, local_names = objects[unit]
        name = syms[va][1]
        records.append(dict(module=mod, unit=unit, va=va, function=name, offset=None))
        for offset, call, target, target_add, base, base_add in function_relocations(
                targets[name], bases[name]):
            record = dict(module=mod, unit=unit, va=va, function=name, offset=offset, call=call,
                          target=target, target_addend=target_add, base=base, base_addend=base_add)
            records.append(record)
            if target.startswith("$L"):
                record["status"] = "local"
                continue
            retail = resolve(target, by_name)
            expected = resolve(base, by_name)
            if retail is not None:
                record["retail"] = retail + target_add
            if base == target:
                record["status"] = "verified" if base_add == target_add else "mismatch"
            elif retail is None:
                record["status"] = "unresolved"
            elif expected is not None:
                record["expected"] = expected + base_add
                record["status"] = "verified" if record["expected"] == record["retail"] else "mismatch"
            else:
                record["status"] = "unresolved"
                # Where retail puts the base symbol itself, if this use is right.
                record["implied"] = record["retail"] - base_add
                record["scope"] = unit if base in local_names else None
    flag_conflicts(records)
    return records


def flag_conflicts(records):
    """Turn unresolved uses of a symbol with several implied addresses into conflicts."""
    uses = defaultdict(Counter)
    names_at = defaultdict(set)
    for record in records:
        if "implied" in record:
            uses[record["base"], record["scope"]][record["implied"]] += 1
            names_at[record["implied"]].add(record["base"])
        elif record.get("status") == "verified" and not record["base_addend"] and "retail" in record:
            names_at[record["retail"]].add(record["base"])
    for record in records:
        if "implied" not in record:
            continue
        addresses = uses[record["base"], record["scope"]]
        if len(addresses) > 1:
            record["status"] = "conflict"
            record["addresses"] = [
                dict(va=va, uses=count, other_symbols=sorted(names_at[va] - {record["base"]}))
                for va, count in sorted(addresses.items(), key=lambda item: (-item[1], item[0]))]
            # Uses at the single most common address are less likely to be the
            # wrong ones. When addresses tie for most uses, every use is suspect.
            top = max(addresses.values())
            leaders = [va for va, count in addresses.items() if count == top]
            record["suspect"] = leaders != [record["implied"]]


def summarize(records):
    """Count relocations by status and distinct functions per finding type."""
    relocations = Counter(record["status"] for record in records if "status" in record)

    def functions(*statuses, calls=False):
        return len({record["va"] for record in records
                    if record.get("status") in statuses and (record["call"] or not calls)})

    def suspects(calls=False):
        return len({record["va"] for record in records
                    if record.get("suspect") and (record["call"] or not calls)})

    return dict(
        matched=len({record["va"] for record in records}),
        relocations={status: relocations[status] for status in STATUSES},
        functions=dict(
            mismatch=functions("mismatch"), mismatch_calls=functions("mismatch", calls=True),
            conflict=functions("conflict"), conflict_calls=functions("conflict", calls=True),
            suspect=suspects(), suspect_calls=suspects(calls=True),
            flagged=functions("mismatch", "conflict"),
            flagged_calls=functions("mismatch", "conflict", calls=True)))


def describe(record):
    kind = "call" if record["call"] else "data"
    line = (f"{record['status']:8} {kind} {record['va']:#x}+{record['offset']:#x}  "
            f"{record['unit']}  {record['function']}\n"
            f"    retail {record['target']}{record['target_addend']:+#x}\n"
            f"    ours   {record['base']}{record['base_addend']:+#x}")
    if "expected" in record:
        line += f"  = {record['expected']:#x}"
    for address in record.get("addresses", ()):
        mark = "*" if address["va"] == record["implied"] else " "
        others = ", ".join(address["other_symbols"])
        line += f"\n    {mark} {address['va']:#x}: {address['uses']} uses" + (f"; also {others}" if others else "")
    return line


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    ap.add_argument("--module", action="append", choices=list(progress.RANGES), help="repeatable; default: all")
    ap.add_argument("--unit", action="append", help="show only this unit; conflicts still use the whole module")
    ap.add_argument("--calls", action="store_true", help="show only calls and jumps")
    ap.add_argument("--limit", type=int, default=20, help="findings to print per module; 0 for all")
    ap.add_argument("--json", action="store_true", help="print summaries and all findings as JSON")
    a = ap.parse_args()

    report = {}
    for mod in a.module or progress.RANGES:
        records = [r for r in check_module(mod) if not a.unit or r["unit"] in a.unit]
        findings = [r for r in records if r.get("status") in ("mismatch", "conflict")
                    and (r["call"] or not a.calls)]
        # Definite mismatches first, then the conflict uses most likely wrong.
        findings.sort(key=lambda r: (r["status"] != "mismatch", not r["call"],
                                     not r.get("suspect", False), r["va"], r["offset"]))
        report[mod] = dict(summary=summarize(records), findings=findings)

    if a.json:
        print(json.dumps(report, indent=2))
    else:
        for mod, result in report.items():
            s, f = result["summary"], result["summary"]["functions"]
            print(f"{mod}: {s['matched']} matched functions, {f['flagged']} flagged "
                  f"({f['flagged_calls']} by a call)")
            print(f"  functions: {f['mismatch']} mismatch ({f['mismatch_calls']} call), "
                  f"{f['conflict']} conflict ({f['conflict_calls']} call), "
                  f"{f['suspect']} of them suspect ({f['suspect_calls']} call)")
            print("  relocations: " + ", ".join(f"{n} {status}" for status, n in s["relocations"].items()))
            shown = result["findings"][:a.limit or None]
            for record in shown:
                print(describe(record))
            if len(shown) < len(result["findings"]):
                print(f"  ... {len(result['findings']) - len(shown)} more (--limit 0)")
    if not any(result["summary"]["matched"] for result in report.values()):
        print("no matched functions with fresh build evidence; run ninja", file=sys.stderr)
        sys.exit(2)
    sys.exit(1 if any(result["findings"] for result in report.values()) else 0)


if __name__ == "__main__":
    main()

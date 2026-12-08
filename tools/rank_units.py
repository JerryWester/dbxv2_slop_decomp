#!/usr/bin/env python3
"""Rank unfinished units and inferred, unassigned game classes by difficulty.

Run after ninja, using the required compilers. Live claims are read by default;
--offline makes availability explicitly unknown. JSON contains symbols and
metrics only, never object bytes or disassembly. Scores are heuristics, not hours.
"""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import struct
import subprocess
import sys
import tomllib

import capstone
from capstone import x86_const as X

import fncmp
from progress import RANGES
from xv2split import full_size, load_symbols

ROOT = Path(__file__).resolve().parents[1]
REPO = "JerryWester/dbxv2_slop_decomp"
BANDS = {1: "simple", 2: "small algorithms", 3: "ownership/containers",
         4: "complex logic", 5: "compiler barriers/large functions"}
CONTAINERS = re.compile(r"std::(?:vector|list|map|unordered_map|set|shared_ptr|unique_ptr)\b")
INCLUDES = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.MULTILINE)


def class_scope(name):
    """Conservative MSVC class grouping; skip templates and free functions."""
    if not name.startswith("?") or "@@" not in name:
        return None
    head, signature = name.split("@@", 1)
    if "?$" in head or not signature or not ("A" <= signature[0] <= "X"):
        return None
    parts = head.split("@")
    member, scopes = parts[0], parts[1:]
    for prefix in ("??_G", "??_E", "??0", "??1", "??4"):
        if member.startswith(prefix):
            scopes.insert(0, member[len(prefix):])
            break
    else:
        if member.startswith("??"):
            return None
    if not scopes or any(not re.fullmatch(r"[A-Za-z_]\w*", p) for p in scopes):
        return None
    # Named game classes in these DLLs live under XG. Do not group other SDKs.
    if scopes[-1] != "XG" or len(scopes) < 2:
        return None
    return "XG/" + scopes[0] if len(scopes) == 2 else "/".join(reversed(scopes[:-1]))


def read_claims(filename=None, offline=False):
    if offline:
        return None, "unchecked (--offline)"
    if filename:
        issues = json.loads(Path(filename).read_text(encoding="utf-8"))
        origin = f"snapshot: {filename} (refresh before claiming)"
    else:
        result = subprocess.run(
            ["gh", "api", "--paginate", "--jq", ".[] | @json",
             f"repos/{REPO}/issues?labels=claim&state=open&per_page=100"],
            capture_output=True, text=True, check=True, timeout=60,
        )
        issues = [json.loads(line) for line in result.stdout.splitlines() if line.strip()]
        origin = "GitHub: " + datetime.now(timezone.utc).isoformat(timespec="seconds")
    if not isinstance(issues, list):
        raise ValueError("claims snapshot must be a JSON array of issues")
    claims = []
    for issue in issues:
        if issue.get("state", "open").lower() != "open" or "pull_request" in issue:
            continue
        title = re.fullmatch(r"\[claim\]\s+([^:]+):\s*(.+)", issue.get("title", ""))
        if title:
            claims.append({"number": issue["number"], "module": title[1].strip(),
                           "unit": title[2].strip(),
                           "functions": set(re.findall(r"0x[0-9a-f]+", issue.get("body") or ""))})
    return claims, origin


def local_inputs(path, module, seen=None):
    """Follow quoted local includes; system headers are outside this estimate."""
    seen = set() if seen is None else seen
    path = path.resolve()
    if path in seen or not path.is_file():
        return seen
    seen.add(path)
    roots = (path.parent, ROOT / "include" / module, ROOT / "include/xgcore", ROOT / "include")
    for include in INCLUDES.findall(path.read_text(encoding="utf-8", errors="replace")):
        dependency = next((root / include for root in roots if (root / include).is_file()), None)
        if dependency:
            local_inputs(dependency, module, seen)
    return seen


def build_evidence(module, unit, symbols_path, manifest_path):
    source = ROOT / "src" / module / (unit + ".cpp")
    target = ROOT / "build" / module / "target" / (unit + ".obj")
    base = ROOT / "build" / module / "base" / (unit + ".obj")
    issues = [f"missing {label}" for label, path in
              (("source", source), ("target", target), ("base", base)) if not path.is_file()]
    target_inputs = [manifest_path, symbols_path, ROOT / "tools/xv2split.py", ROOT / "tools/coff.py"]
    image = ROOT / ({"DBXV2": "build/DBXV2/DBXV2.exe", "xgcore": "orig/xgcore.dll",
                     "render_pass_x64": "orig/render_pass_x64.dll"}.get(module, "orig/missing"))
    target_inputs.append(image)
    base_inputs = local_inputs(source, module)
    for label, obj, inputs in (("target", target, target_inputs), ("base", base, base_inputs)):
        if obj.is_file() and any(p.is_file() and p.stat().st_mtime_ns > obj.stat().st_mtime_ns for p in inputs):
            issues.append(f"stale {label}")
    objects = {}
    for label, path in (("target", target), ("base", base)):
        if not path.is_file() or f"stale {label}" in issues:
            continue
        try:
            objects[label] = fncmp.read_coff(path)
        except (OSError, ValueError, struct.error, IndexError) as error:
            issues.append(f"invalid {label}: {error}")
    verified = not issues
    return source, objects.get("target", {}), objects.get("base", {}), verified, issues


def instruction_metrics(functions):
    metrics = dict(conditional_branches=0, backward_branches=0, indirect_calls=0,
                   indirect_jumps=0, unknown_callees=0, max_conditional_branches=0)
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    cs.detail = True
    cs.skipdata = True
    for code, relocs in functions:
        conditional_branches = 0
        for ins in cs.disasm(code, 0):
            if ins.id == 0:
                continue
            is_jump = ins.group(X.X86_GRP_JUMP)
            is_call = ins.group(X.X86_GRP_CALL)
            if not (is_jump or is_call) or not ins.operands:
                continue
            direct = ins.operands[0].type == X.X86_OP_IMM
            references = fncmp.instruction_relocations(ins, relocs)
            if is_jump:
                conditional_branches += ins.mnemonic not in ("jmp", "ljmp")
                if direct and not references and 0 <= ins.operands[0].imm <= ins.address:
                    metrics["backward_branches"] += 1
                if not direct:
                    metrics["indirect_jumps"] += 1
            if is_call:
                if not direct and not references:
                    metrics["indirect_calls"] += 1
                if any(symbol.startswith(("sub_", "dat_")) for symbol, _ in references.values()):
                    metrics["unknown_callees"] += 1
        metrics["conditional_branches"] += conditional_branches
        metrics["max_conditional_branches"] = max(metrics["max_conditional_branches"], conditional_branches)
    return metrics


def score(sizes, names, source_text, metrics, fragments, prospective):
    largest, total = max(sizes), sum(sizes)
    band = next((i for i, limit in enumerate((64, 256, 1024, 4096), 1) if largest <= limit), 5)
    reasons = [f"largest pending function {largest} bytes", f"{len(sizes)} pending functions / {total} bytes"]
    signals = [
        (prospective, 2, "inferred class; layout and TU boundary need review"),
        (any("?$" in n for n in names) or bool(CONTAINERS.search(source_text)), 3, "templates or containers"),
        (bool(re.search(r"\btry\s*\{|\bcatch\s*\(", source_text)), 3, "source exception handling"),
        (fragments, 3, "chained unwind fragments"),
        (metrics["backward_branches"] > 0, 2, "backward branches (possible loops)"),
        (metrics["indirect_calls"] > 0, 3, "indirect calls (possible virtual dispatch)"),
        (metrics["indirect_jumps"] > 0, 3, "indirect jumps (possible switch tables)"),
        (metrics["max_conditional_branches"] >= 20, 4, "many conditional branches in one function"),
        (metrics["unknown_callees"] > 0, 3, "unidentified callees"),
        (bool(re.search(r"\bLTCG\b|NON_MATCHING", source_text)), 4, "source documents matching limitations"),
    ]
    for active, floor, reason in signals:
        if active:
            band = max(band, floor)
            reasons.append(reason)
    # Work estimate, deliberately separate from the highest difficulty band.
    # The largest function gets two additional weights; counts add setup work.
    effort = round((total + 2 * largest + 32 * len(sizes)) / 256, 2)
    return band, effort, reasons


def read_overrides(path):
    if not path.is_file():
        return {}
    result = {}
    for entry in tomllib.loads(path.read_text(encoding="utf-8")).get("unit", []):
        key = (entry["module"], entry["name"])
        if key in result:
            raise ValueError(f"duplicate difficulty override: {key}")
        if type(entry.get("band")) is not int or entry["band"] not in BANDS or not entry.get("reason", "").strip():
            raise ValueError(f"override {key} requires band 1..5 and a nonempty reason")
        if "actual_hours" in entry and (not isinstance(entry["actual_hours"], (float, int)) or entry["actual_hours"] < 0):
            raise ValueError(f"override {key}: actual_hours must be nonnegative")
        result[key] = entry
    return result


def rank_units(modules, claims, overrides=None, kind="all", include_claimed=False):
    overrides = {} if overrides is None else overrides
    rows = []
    for module in sorted(set(modules)):
        lo, hi = RANGES[module]
        symbols_path = ROOT / "config" / module / "symbols.txt"
        manifest_path = ROOT / "config" / module / "units.toml"
        syms = load_symbols(symbols_path)
        by_name = {s[1]: va for va, s in syms.items()}
        units = tomllib.loads(manifest_path.read_text(encoding="utf-8")).get("unit", []) if manifest_path.is_file() else []
        owned, existing_classes = set(), set()
        existing = []
        for unit in units:
            addresses = set(int(f, 16) if f.startswith("0x") else by_name[f] for f in unit["functions"])
            owned.update(addresses)
            existing_classes.update(class_scope(syms[va][1]) for va in addresses)
            game = sorted(va for va in addresses if lo <= va < hi and syms[va][2] in ("func", "leaf"))
            if game:
                existing.append((unit["name"], game, "existing", unit.get("complete", False), addresses))
        inferred = {}
        for va, (_, name, symbol_kind) in syms.items():
            if va in owned or not lo <= va < hi or symbol_kind not in ("func", "leaf"):
                continue
            scope = class_scope(name)
            if scope and scope not in existing_classes:
                inferred.setdefault(scope, []).append(va)
        candidates = existing + [(name, sorted(vas), "prospective", False, set(vas)) for name, vas in inferred.items()]
        for name, vas, category, complete, lock_addresses in candidates:
            if kind != "all" and category != kind:
                continue
            source, T, B, verified, evidence = build_evidence(module, name, symbols_path, manifest_path)
            if category == "prospective":
                verified, evidence = False, ["inferred from unassigned named class members; no TU boundary verified"]
            matched = [va for va in vas if verified and syms[va][1] in T and syms[va][1] in B
                       and fncmp.matches(T[syms[va][1]], B[syms[va][1]])]
            pending = [va for va in vas if va not in matched]
            if not pending:
                continue
            if complete:
                # Accepted documented differences can be complete without byte equality.
                # A manifest completion flag must not turn stale evidence into new work.
                continue
            locks = sorted(c["number"] for c in (claims or []) if c["module"] == module and
                           (c["unit"] == name or c["functions"].intersection(hex(va) for va in lock_addresses)))
            if locks and not include_claimed:
                continue
            sizes = [full_size(syms, va) for va in pending]
            text = source.read_text(encoding="utf-8", errors="replace") if source.is_file() else ""
            code = [T[syms[va][1]] for va in pending if syms[va][1] in T]
            metrics = instruction_metrics(code)
            band, effort, reasons = score(sizes, [syms[va][1] for va in pending], text, metrics,
                                          any(syms[va][0] != size for va, size in zip(pending, sizes)), category == "prospective")
            if len(code) < len(pending):
                reasons.append("control flow unavailable for some functions; size-based estimate")
            confidence = "medium" if verified and len(code) == len(pending) else "low"
            override = overrides.get((module, name))
            if override:
                band = override["band"]
                reasons.append("manual override: " + override["reason"])
            rows.append(dict(module=module, name=name, kind=category, band=band, difficulty=BANDS[band],
                             effort=effort, confidence=confidence, matched=len(matched) if verified else None,
                             total_functions=len(vas), pending_functions=len(pending), pending_bytes=sum(sizes),
                             largest_function=max(sizes), availability="claimed" if locks else "unverified" if claims is None else "available",
                             claims=locks, evidence=evidence, reasons=reasons, metrics=metrics,
                             functions=[hex(va) for va in vas], pending=[hex(va) for va in pending],
                             actual_hours=override.get("actual_hours") if override else None))
    # Existing units with uncertain build evidence must be rebuilt before selection.
    rows.sort(key=lambda r: (r["kind"] == "existing" and bool(r["evidence"]),
                             r["band"], r["effort"], r["module"], r["name"], r["kind"]))
    for index, row in enumerate(rows, 1):
        row["rank"] = index
    return rows


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--module", action="append", choices=sorted(RANGES), help="repeat to select modules")
    ap.add_argument("--kind", choices=("all", "existing", "prospective"), default="all")
    group = ap.add_mutually_exclusive_group()
    group.add_argument("--offline", action="store_true", help="do not check claims; availability is unverified")
    group.add_argument("--claims-file", help="saved JSON array from gh issue list --json number,title,body,state")
    ap.add_argument("--include-claimed", action="store_true")
    ap.add_argument("--overrides", type=Path, default=ROOT / "config/unit_difficulty.toml")
    ap.add_argument("--limit", type=int, default=25, help="0 lists all results")
    ap.add_argument("--json", action="store_true", help="machine-readable metrics, reasons and function addresses")
    args = ap.parse_args()
    if args.limit < 0:
        ap.error("--limit must be nonnegative")
    try:
        claims, origin = read_claims(args.claims_file, args.offline)
        rows = rank_units(args.module or sorted(RANGES), claims, read_overrides(args.overrides), args.kind, args.include_claimed)
    except subprocess.SubprocessError as error:
        details = getattr(error, "stderr", None) or str(error)
        ap.error(f"GitHub claim lookup failed: {details.strip()}; use --offline explicitly to skip it")
    except (OSError, ValueError, KeyError) as error:
        ap.error(str(error))
    visible = rows[:args.limit] if args.limit else rows
    if args.json:
        print(json.dumps({"claims_source": origin, "total_candidates": len(rows), "units": visible}, indent=2))
    else:
        print(f"Claims: {origin}")
        print("Heuristic order: difficulty band, then effort points (not hours); units needing rebuild come last.")
        print("Prospective classes require TU/scope review; missing/stale evidence lowers confidence.")
        for row in visible:
            print(f"{row['rank']:3}. [{row['band']}] {row['module']}/{row['name']} ({row['kind']})")
            print(f"     effort={row['effort']:.2f}, confidence={row['confidence']}, {row['availability']}"
                  f"{(' #' + ',#'.join(map(str, row['claims']))) if row['claims'] else ''}; "
                  f"pending estimate={row['pending_functions']}/{row['total_functions']}, {row['pending_bytes']} bytes")
            print("     " + "; ".join(row["reasons"] + row["evidence"]))
        print(f"Showing {len(visible)} of {len(rows)} candidates. Live claim search and race check are still required.")


if __name__ == "__main__":
    main()

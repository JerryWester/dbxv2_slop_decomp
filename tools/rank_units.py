#!/usr/bin/env python3
"""Rank unfinished units and inferred, unassigned game classes by difficulty.

Run after ninja, using the required compilers. Live claims are read by default;
--offline makes availability explicitly unknown. JSON contains symbols and
metrics only, never object bytes or disassembly. Scores are heuristics, not hours.
The default ready queue favors scoped work; --queue exploration exposes new
class groups and extensions. --report separates matching from class recovery.
Ready units with a deferred_reason but no blockers are flagged: their notes may
already say they need missing evidence (record blockers) or a new hypothesis.
"""
import argparse
from datetime import datetime, timezone
import json
import math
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
import unit_inputs

ROOT = Path(__file__).resolve().parents[1]
REPO = "JerryWester/dbxv2_slop_decomp"
BANDS = {1: "simple", 2: "small algorithms", 3: "ownership/containers",
         4: "complex logic", 5: "compiler barriers/large functions"}
CONTAINERS = re.compile(r"std::(?:vector|list|map|unordered_map|set|shared_ptr|unique_ptr)\b")
INCLUDES = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.MULTILINE)


def class_scope(name):
    """Conservative MSVC class grouping; skip templates and free functions."""
    if not name.startswith("?"):
        return None
    identifiers = []
    position = 1

    def component():
        nonlocal position
        if position >= len(name):
            return None
        if name[position].isdigit():
            index = ord(name[position]) - ord("0")
            position += 1
            return identifiers[index] if 0 <= index < len(identifiers) else None
        end = name.find("@", position)
        if end == -1:
            return None
        part = name[position:end]
        if not re.fullmatch(r"[A-Za-z_]\w*", part):
            return None
        position = end + 1
        # Name back-references share the first ten distinct identifiers,
        # including an ordinary member name, but not operator encodings.
        if part not in identifiers and len(identifiers) < 10:
            identifiers.append(part)
        return part

    scopes = []
    for prefix in ("??_G", "??_E", "??0", "??1", "??4"):
        if name.startswith(prefix):
            position = len(prefix)
            first = component()
            if first is None:
                return None
            scopes.append(first)
            break
    else:
        if name.startswith("??") or component() is None:
            return None
    while position < len(name) and name[position] != "@":
        part = component()
        if part is None:
            return None
        scopes.append(part)
    # A final back-reference ends with one @, unlike a literal's @@.
    if position >= len(name):
        return None
    signature = name[position + 1:]
    if not signature or not ("A" <= signature[0] <= "X"):
        return None
    # Named game classes in these DLLs live under XG. Do not group other SDKs.
    if not scopes or scopes[-1] != "XG" or len(scopes) < 2:
        return None
    return "XG/" + scopes[0] if len(scopes) == 2 else "/".join(reversed(scopes[:-1]))


def read_claims(filename=None, offline=False, *, include_closed=False):
    if offline:
        return None, "unchecked (--offline)"
    if filename:
        issues = json.loads(Path(filename).read_text(encoding="utf-8"))
        origin = f"snapshot: {filename} (refresh before claiming)"
    else:
        state = "all" if include_closed else "open"
        result = subprocess.run(
            ["gh", "api", "--paginate", "--jq", ".[] | @json",
             f"repos/{REPO}/issues?labels=claim&state={state}&per_page=100"],
            capture_output=True, text=True, check=True, timeout=60,
        )
        issues = [json.loads(line) for line in result.stdout.splitlines() if line.strip()]
        origin = "GitHub: " + datetime.now(timezone.utc).isoformat(timespec="seconds")
    if not isinstance(issues, list):
        raise ValueError("claims snapshot must be a JSON array of issues")
    claims = []
    for issue in issues:
        state = issue.get("state", "open").lower()
        if (state != "open" and not include_closed) or "pull_request" in issue:
            continue
        title = re.fullmatch(r"\[claim\]\s+([^:]+):\s*(.+)", issue.get("title", ""))
        if title:
            claims.append({"number": issue["number"], "module": title[1].strip(), "state": state,
                           "unit": title[2].strip(),
                           "functions": set(re.findall(r"0x[0-9a-f]+", issue.get("body") or ""))})
    return claims, origin


def local_inputs(path, module, seen=None):
    return unit_inputs.local_inputs(path, module, ROOT, seen)


def build_evidence(module, unit, symbols_path, manifest_path, spec=None, cache=None):
    source = ROOT / "src" / module / (unit + ".cpp")
    target = ROOT / "build" / module / "target" / (unit + ".obj")
    base = ROOT / "build" / module / "base" / (unit + ".obj")
    if spec is None:
        specs = tomllib.loads(Path(manifest_path).read_text()).get("unit", []) if Path(manifest_path).exists() else []
        spec = next((u for u in specs if u["name"] == unit), {"name": unit, "functions": []})
    issues = unit_inputs.base_issues(ROOT, module, source, base)
    target_errors = unit_inputs.target_issues(ROOT, module, spec, target, symbols_path, manifest_path, cache)
    issues += target_errors
    objects = {}
    for label, path in (("target", target), ("base", base)):
        if not path.is_file() or (label == "target" and target_errors) or (label == "base" and "stale base" in issues):
            continue
        try:
            objects[label] = fncmp.read_coff(path)
        except (OSError, ValueError, struct.error, IndexError) as error:
            issues.append(f"invalid {label}: {error}")
    return source, objects.get("target", {}), objects.get("base", {}), not issues, issues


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
        if any(not isinstance(entry.get(f), str) or not entry[f].strip() for f in ("module", "name", "reason")):
            raise ValueError("unit annotations require nonempty module, name and reason strings")
        key = (entry["module"], entry["name"])
        for field in ("scope_notes", "recovery_notes", "behavior", "deferred_reason"):
            if field in entry and (not isinstance(entry[field], str) or not entry[field].strip()):
                raise ValueError(f"override {key}: {field} must be a nonempty string")
        if key in result:
            raise ValueError(f"duplicate difficulty override: {key}")
        if type(entry.get("band")) is not int or entry["band"] not in BANDS or not entry.get("reason", "").strip():
            raise ValueError(f"override {key} requires band 1..5 and a nonempty reason")
        for field in ("actual_hours", "elapsed_hours"):
            value = entry.get(field)
            if value is not None and (type(value) not in (float, int) or not math.isfinite(value) or value < 0):
                raise ValueError(f"override {key}: {field} must be finite and nonnegative")
        for field in ("scope_reviewed", "layout_known"):
            if field in entry and type(entry[field]) is not bool:
                raise ValueError(f"override {key}: {field} must be a boolean")
        for field in ("blockers", "discoveries"):
            value = entry.get(field, [])
            if not isinstance(value, list) or any(not isinstance(v, str) or not v.strip() for v in value):
                raise ValueError(f"override {key}: {field} must be a list of nonempty notes")
        if entry.get("scope_reviewed") and (not entry.get("layout_known") or not entry.get("scope_notes", "").strip()):
            raise ValueError(f"override {key}: reviewed scope needs layout_known=true and scope_notes")
        if entry.get("scope_reviewed") and (not entry.get("scope_functions") or
                not isinstance(entry["scope_functions"], list) or
                any(not isinstance(v, str) or not re.fullmatch(r"0x[0-9a-f]+", v) for v in entry["scope_functions"])):
            raise ValueError(f"override {key}: reviewed scope needs a lowercase scope_functions VA list")
        if entry.get("class_recovery", "unknown") not in ("unknown", "partial", "reviewed"):
            raise ValueError(f"override {key}: class_recovery must be unknown, partial or reviewed")
        if entry.get("class_recovery", "unknown") != "unknown" and not entry.get("recovery_notes", "").strip():
            raise ValueError(f"override {key}: class recovery requires recovery_notes")
        if "iterations" in entry and (type(entry["iterations"]) is not int or entry["iterations"] < 0):
            raise ValueError(f"override {key}: iterations must be a nonnegative integer")
        if "deferred_reason" in entry and not entry["deferred_reason"].strip():
            raise ValueError(f"override {key}: deferred_reason must be nonempty")
        result[key] = entry
    return result


QUEUES = ("ready", "exploration", "blocked", "rebuild")
KINDS = ("all", "existing", "prospective", "extension")


def analyze_modules(modules, claims, overrides=None, kind="all", include_claimed=False, *, untouched=False):
    overrides = {} if overrides is None else overrides
    rows, reports = [], []
    unique_matches = {}
    cache = {}
    for module in sorted(set(modules)):
        lo, hi = RANGES[module]
        symbols_path = ROOT / "config" / module / "symbols.txt"
        manifest_path = ROOT / "config" / module / "units.toml"
        syms = load_symbols(symbols_path)
        by_name = {s[1]: va for va, s in syms.items()}
        units = tomllib.loads(manifest_path.read_text(encoding="utf-8")).get("unit", []) if manifest_path.is_file() else []
        specs = {u["name"]: u for u in units}
        addresses, owners, owned = {}, {}, set()
        for u in units:
            vas = set(int(f, 16) if f.startswith("0x") else by_name[f] for f in u["functions"])
            addresses[u["name"]] = vas
            owned.update(vas)
            for va in vas:
                scope = class_scope(syms[va][1])
                if scope:
                    owners.setdefault(scope, set()).add(u["name"])
        unassigned = {}
        for va, (_, name, symbol_kind) in syms.items():
            if va not in owned and lo <= va < hi and symbol_kind in ("func", "leaf"):
                scope = class_scope(name)
                if scope:
                    unassigned.setdefault(scope, set()).add(va)
        extensions, ambiguous, prospective = {}, [], []
        owner_missing = {name: set() for name in specs}
        for scope, vas in sorted(unassigned.items()):
            possible = sorted(owners.get(scope, set()))
            for owner in possible:
                owner_missing[owner].update(vas)
            if len(possible) == 1:
                extensions.setdefault(possible[0], set()).update(vas)
            elif possible:
                ambiguous.append((scope, vas, possible))
            else:
                prospective.append((scope, vas))
        evidence_by_unit = {}
        candidates = []
        for name, u in specs.items():
            vas = sorted(v for v in addresses[name] if lo <= v < hi and syms[v][2] in ("func", "leaf"))
            if not vas:
                continue
            evidence = build_evidence(module, name, symbols_path, manifest_path, u, cache)
            evidence_by_unit[name] = evidence
            source, T, B, verified, issues = evidence
            matched = [v for v in vas if verified and syms[v][1] in T and syms[v][1] in B
                       and fncmp.matches(T[syms[v][1]], B[syms[v][1]])]
            for v in matched:
                unique_matches[(module, v)] = full_size(syms, v)
            pending = [v for v in vas if v not in matched]
            annotation = overrides.get((module, name), {})
            recovery = annotation.get("class_recovery", "unknown")
            if owner_missing[name] and recovery == "reviewed":
                recovery = "needs-review"
            status = "unverified" if not verified else "verified" if not pending else "partial"
            reports.append(dict(module=module, name=name, matching=status,
                                manifest_complete=bool(u.get("complete")), matched=len(matched) if verified else None,
                                total_functions=len(vas), matched_bytes=sum(full_size(syms, v) for v in matched),
                                listed_bytes=sum(full_size(syms, v) for v in vas),
                                class_recovery=recovery, recovery_notes=annotation.get("recovery_notes", "Not reviewed"),
                                behavior=annotation.get("behavior", "Not documented"), evidence=issues,
                                unassigned_members=[hex(v) for v in sorted(owner_missing[name])],
                                elapsed_hours=annotation.get("elapsed_hours", annotation.get("actual_hours")),
                                iterations=annotation.get("iterations"), discoveries=annotation.get("discoveries", []),
                                deferred_reason=annotation.get("deferred_reason")))
            if pending and not u.get("complete"):
                candidates.append((name, vas, "existing", [name], addresses[name], evidence))
        for owner, vas in extensions.items():
            evidence = evidence_by_unit.get(owner) or build_evidence(module, owner, symbols_path, manifest_path, specs[owner], cache)
            candidates.append((owner, sorted(vas), "extension", [owner], addresses[owner] | vas, evidence))
        for scope, vas, possible in ambiguous:
            lock_vas = set(vas).union(*(addresses[n] for n in possible))
            candidates.append((scope, sorted(vas), "extension", possible, lock_vas, None))
        for scope, vas in prospective:
            candidates.append((scope, sorted(vas), "prospective", [], set(vas), None))
        for name, vas, category, possible, lock_addresses, evidence in candidates:
            if kind != "all" and category != kind:
                continue
            if evidence:
                source, T, B, verified, issues = evidence
            else:
                source, T, B, verified, issues = ROOT / "src" / module / (name + ".cpp"), {}, {}, False, []
            claim_units = set(possible) | {name}
            claim_addresses = {hex(v) for v in lock_addresses}
            overlapping = [c for c in (claims or []) if c["module"] == module and
                           (c["unit"] in claim_units or c["functions"] & claim_addresses)]
            if untouched and overlapping:
                continue
            locks = sorted(c["number"] for c in overlapping if c.get("state", "open") == "open")
            if locks and not include_claimed:
                continue
            matched = [v for v in vas if category == "existing" and verified and syms[v][1] in T and syms[v][1] in B
                       and fncmp.matches(T[syms[v][1]], B[syms[v][1]])]
            pending = [v for v in vas if v not in matched]
            sizes = [full_size(syms, v) for v in pending]
            names = [syms[v][1] for v in pending]
            text = source.read_text(encoding="utf-8", errors="replace") if source.is_file() else ""
            code = [T[n] for n in names if n in T]
            metrics = instruction_metrics(code)
            band, implementation, reasons = score(sizes, names, text, metrics,
                                                  any(syms[v][0] != size for v, size in zip(pending, sizes)), category != "existing")
            annotation = overrides.get((module, name), {})
            reviewed = bool(annotation.get("scope_reviewed") and
                            set(hex(v) for v in pending).issubset(annotation.get("scope_functions", [])))
            if annotation.get("scope_reviewed") and not reviewed:
                reasons.append("scope review does not cover the pending functions")
            known_layout = annotation.get("layout_known", False)
            generated_only = all(n.startswith(("??_G", "??_E")) for n in names)
            blockers = annotation.get("blockers", [])
            if blockers:
                queue = "blocked"
                reasons.extend("dependency: " + b for b in blockers)
            elif evidence and issues:
                queue = "rebuild"
            elif category == "existing" or (reviewed and known_layout and len(possible) <= 1):
                queue = "ready"
            else:
                queue = "exploration"
            if category == "extension":
                reasons.append("extend existing TU: " + ", ".join(possible))
                if len(possible) > 1:
                    reasons.append("ambiguous class ownership; resolve the target TU before claiming")
            if generated_only and category != "existing":
                reasons.append("generated deleting-destructor-only group; scope review required")
            if not known_layout:
                reasons.append("required type layout not explicitly reviewed")
            if len(code) < len(pending):
                reasons.append("control flow unavailable for some functions; size-based estimate")
            deferred_without_blockers = queue == "ready" and bool(annotation.get("deferred_reason"))
            if deferred_without_blockers:
                reasons.insert(0, "deferred without blockers: read deferred_reason; record blockers if it needs "
                                  "missing evidence, or claim only with a new hypothesis")
            if annotation:
                band = annotation["band"]
                reasons.append("manual override: " + annotation["reason"])
            setup = (1 if category == "existing" else 3) + (0 if known_layout else 2) + (0 if category == "existing" or reviewed else 3)
            dependency = 3 * len(blockers) + min(metrics["unknown_callees"], 5)
            confidence = "high" if verified and reviewed and known_layout else "medium" if verified or reviewed else "low"
            rows.append(dict(module=module, name=name, kind=category, queue=queue,
                             target_unit=possible[0] if len(possible) == 1 else None, possible_owners=possible,
                             band=band, difficulty=BANDS[band], implementation_effort=implementation,
                             setup_effort=setup, dependency_effort=dependency, effort=round(implementation + setup + dependency, 2),
                             confidence=confidence, scope_reviewed=reviewed, layout_known=known_layout,
                             deferred_without_blockers=deferred_without_blockers,
                             generated_only=generated_only, matched=len(matched) if category == "existing" and verified else None,
                             total_functions=len(vas), pending_functions=len(pending), pending_bytes=sum(sizes),
                             largest_function=max(sizes), availability="claimed" if locks else "unverified" if claims is None else "available",
                             claims=locks, evidence=issues, reasons=reasons, metrics=metrics,
                             functions=[hex(v) for v in vas], pending=[hex(v) for v in pending],
                             claim_functions=[hex(v) for v in sorted(lock_addresses)] if len(possible) <= 1 else None,
                             actual_hours=annotation.get("actual_hours"),
                             elapsed_hours=annotation.get("elapsed_hours", annotation.get("actual_hours")),
                             iterations=annotation.get("iterations"), discoveries=annotation.get("discoveries", []),
                             deferred_reason=annotation.get("deferred_reason")))
    rows.sort(key=lambda r: (QUEUES.index(r["queue"]), r["band"],
                             ("high", "medium", "low").index(r["confidence"]), r["effort"], r["module"], r["name"], r["kind"]))
    counts = dict.fromkeys(QUEUES, 0)
    for index, row in enumerate(rows, 1):
        counts[row["queue"]] += 1
        row.update(rank=index, queue_rank=counts[row["queue"]])
    summary = dict(queues=counts, ready_deferred_without_blockers=sum(r["deferred_without_blockers"] for r in rows),
                   units_fully_matching=sum(r["matching"] == "verified" for r in reports),
                   units_declared_complete=sum(r["manifest_complete"] for r in reports),
                   units_with_reviewed_class_api=sum(r["class_recovery"] == "reviewed" for r in reports),
                   listed_functions_matched=len(unique_matches), matched_bytes=sum(unique_matches.values()))
    return dict(candidates=rows, units=reports, summary=summary)


def rank_units(modules, claims, overrides=None, kind="all", include_claimed=False):
    return analyze_modules(modules, claims, overrides, kind, include_claimed)["candidates"]


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--module", action="append", choices=sorted(RANGES), help="repeat to select modules")
    ap.add_argument("--kind", choices=KINDS, default="all")
    ap.add_argument("--queue", choices=QUEUES + ("all",), default="ready")
    ap.add_argument("--report", action="store_true", help="report listed-function matching and class/API recovery separately")
    group = ap.add_mutually_exclusive_group()
    group.add_argument("--offline", action="store_true", help="do not check claims; availability is unverified")
    group.add_argument("--claims-file", help="saved JSON array from gh issue list --json number,title,body,state")
    ap.add_argument("--include-claimed", action="store_true")
    ap.add_argument("--untouched", action="store_true",
                    help="exclude TUs overlapping any open or closed GitHub claim")
    ap.add_argument("--overrides", type=Path, default=ROOT / "config/unit_difficulty.toml")
    ap.add_argument("--limit", type=int, default=25, help="0 lists all results")
    ap.add_argument("--json", action="store_true", help="machine-readable metrics, reasons and function addresses")
    args = ap.parse_args()
    if args.limit < 0:
        ap.error("--limit must be nonnegative")
    if args.untouched and (args.offline or args.claims_file or args.include_claimed or args.report):
        ap.error("--untouched requires live claim history and cannot be combined with --include-claimed or --report")
    try:
        claims, origin = (None, "not consulted (completion report)") if args.report else read_claims(args.claims_file, args.offline, include_closed=args.untouched)
        analysis = analyze_modules(args.module or sorted(RANGES), claims, read_overrides(args.overrides), args.kind, args.include_claimed, untouched=args.untouched)
    except subprocess.SubprocessError as error:
        details = getattr(error, "stderr", None) or str(error)
        ap.error(f"GitHub claim lookup failed: {details.strip()}; use --offline explicitly to skip it")
    except (OSError, ValueError, KeyError) as error:
        ap.error(str(error))
    rows = analysis["units"] if args.report else [r for r in analysis["candidates"] if args.queue == "all" or r["queue"] == args.queue]
    visible = rows[:args.limit] if args.limit else rows
    if args.json:
        print(json.dumps(dict(claims_source=origin, total_candidates=len(rows), summary=analysis["summary"], units=visible), indent=2))
    elif args.report:
        print("Listed-function matching and class/API recovery are independent assessments.")
        for row in visible:
            matched = "?" if row["matched"] is None else str(row["matched"])
            print(f"{row['module']}/{row['name']}: {matched}/{row['total_functions']} matching ({row['matching']}), "
                  f"{row['matched_bytes']} bytes; declared complete={row['manifest_complete']}; "
                  f"class/API={row['class_recovery']}; unassigned members={len(row['unassigned_members'])}")
            print("    " + row["behavior"] + "; " + row["recovery_notes"])
        print(json.dumps(analysis["summary"], sort_keys=True))
    else:
        print(f"Claims: {origin}")
        print("Queues: " + ", ".join(f"{q}={n}" for q, n in analysis["summary"]["queues"].items()))
        if analysis["summary"]["ready_deferred_without_blockers"]:
            print(f"Flagged: {analysis['summary']['ready_deferred_without_blockers']} ready units have a deferred_reason "
                  "but no blockers; see 'deferred without blockers' below.")
        print("Order within each queue: difficulty, confidence, total effort (implementation + setup + dependencies; not hours).")
        for row in visible:
            print(f"{row['queue_rank']:3}. [{row['band']}] {row['module']}/{row['name']} ({row['kind']}; {row['queue']})")
            print(f"     effort={row['effort']:.2f} ({row['implementation_effort']:.2f}+{row['setup_effort']}+{row['dependency_effort']}), "
                  f"confidence={row['confidence']}, {row['availability']}; pending={row['pending_functions']}/{row['total_functions']}, {row['pending_bytes']} bytes"
                  f"{(' claims=' + ','.join(map(str, row['claims']))) if row['claims'] else ''}")
            print("     " + "; ".join(row["reasons"] + row["evidence"]))
        print(f"Showing {len(visible)} of {len(rows)} candidates in queue {args.queue}. Live search and race checks remain required.")


if __name__ == "__main__":
    main()

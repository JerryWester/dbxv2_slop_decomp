"""Per-unit extraction receipts and shared build-freshness checks.

Receipts live beside ignored target objects. Function-list keys are embedded in
Ninja commands so an unrelated manifest edit does not invalidate every target.
Symbol-map changes remain module-wide: relocation naming uses the whole map.
"""
import hashlib
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
IMAGES = {"DBXV2": "build/DBXV2/DBXV2.exe", "xgcore": "orig/xgcore.dll",
          "render_pass_x64": "orig/render_pass_x64.dll"}
INCLUDES = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.MULTILINE)
TOOLS = ("tools/xv2split.py", "tools/coff.py", "tools/unit_inputs.py")


def unit_key(unit):
    payload = {"name": unit["name"], "functions": unit["functions"]}
    return hashlib.sha256(json.dumps(payload, sort_keys=True).encode()).hexdigest()


def digest(path, cache=None):
    path = Path(path)
    stat = path.stat()
    key = (str(path.resolve()), stat.st_mtime_ns, stat.st_size)
    if cache is not None and key in cache:
        return cache[key]
    value = hashlib.sha256(path.read_bytes()).hexdigest()
    if cache is not None:
        cache[key] = value
    return value


def metadata_key(root, unit, symbols_path, cache=None):
    root = Path(root)
    payload = {"schema": 1, "unit": unit_key(unit), "symbols": digest(symbols_path, cache),
               "tools": {p: digest(root / p, cache) if (root / p).is_file() else None for p in TOOLS}}
    return hashlib.sha256(json.dumps(payload, sort_keys=True).encode()).hexdigest()


def receipt_path(target):
    return Path(str(target) + ".inputs.json")


def write_receipt(target, unit, symbols_path, image_path, root=ROOT, cache=None):
    receipt = {"metadata": metadata_key(root, unit, symbols_path, cache),
               "image": digest(image_path, cache), "target": digest(target)}
    receipt_path(target).write_text(json.dumps(receipt, sort_keys=True) + "\n", encoding="utf-8")


def target_issues(root, module, unit, target, symbols_path, manifest_path, cache=None):
    root, target = Path(root), Path(target)
    if not target.is_file():
        return ["missing target"]
    image = root / IMAGES.get(module, "orig/missing")
    receipt = receipt_path(target)
    if receipt.is_file():
        try:
            saved = json.loads(receipt.read_text(encoding="utf-8"))
            image_key = saved["image"]
            if not isinstance(image_key, str) or len(image_key) != 64:
                raise ValueError("invalid image fingerprint")
            if saved["metadata"] != metadata_key(root, unit, symbols_path, cache):
                return ["stale target inputs"]
            if saved["target"] != digest(target):
                return ["target receipt does not match object"]
            if image.is_file() and image_key != digest(image, cache):
                return ["stale target image"]
        except (OSError, ValueError, KeyError, TypeError) as error:
            return [f"invalid target receipt: {error}"]
        return []
    # Old hand-extracted targets remain usable, conservatively, until Ninja
    # rebuilds them once to produce receipts. No receipt is guessed from mtime.
    inputs = [Path(manifest_path), Path(symbols_path), image] + [root / p for p in TOOLS]
    if any(p.is_file() and p.stat().st_mtime_ns > target.stat().st_mtime_ns for p in inputs):
        return ["stale target (legacy timestamps)"]
    return []


def local_inputs(path, module, root=ROOT, seen=None):
    root = Path(root)
    seen = set() if seen is None else seen
    path = Path(path).resolve()
    if path in seen or not path.is_file():
        return seen
    seen.add(path)
    roots = (path.parent, root / "include" / module, root / "include/xgcore", root / "include")
    for include in INCLUDES.findall(path.read_text(encoding="utf-8", errors="replace")):
        dependency = next((p / include for p in roots if (p / include).is_file()), None)
        if dependency:
            local_inputs(dependency, module, root, seen)
    return seen


def base_issues(root, module, source, base):
    source, base = Path(source), Path(base)
    issues = [f"missing {name}" for name, path in (("source", source), ("base", base)) if not path.is_file()]
    if base.is_file() and any(p.stat().st_mtime_ns > base.stat().st_mtime_ns
                              for p in local_inputs(source, module, root)):
        issues.append("stale base")
    return issues

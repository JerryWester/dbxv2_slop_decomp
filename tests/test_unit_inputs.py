"""Extraction freshness and Ninja invalidation using synthetic objects/images."""
from argparse import Namespace
from contextlib import redirect_stdout
from io import StringIO
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from coff import ObjectFile, Section
import fncmp
import unit_inputs as inputs
import xv2split


class ReceiptTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(TemporaryDirectory()))
        self.unit = dict(name="primary", functions=["0x1000"])
        self.symbols = self.write("config/fixture/symbols.txt", "0x1000 0x1 first kind=leaf\n")
        self.manifest = self.write("config/fixture/units.toml", '[[unit]]\nname="primary"\nfunctions=["0x1000"]\n')
        self.image = self.write("orig/missing", "synthetic image")
        for tool in inputs.TOOLS:
            self.write(tool, "# synthetic tool\n")
        self.target = self.root / "build/fixture/target/primary.obj"
        self.target.parent.mkdir(parents=True)
        obj = ObjectFile()
        obj.add_section(Section(".text", b"\xc3", "first"))
        obj.write(self.target)
        self.seal()

    def write(self, relative, text):
        path = self.root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
        return path

    def seal(self):
        inputs.write_receipt(self.target, self.unit, self.symbols, self.image, self.root)

    def issues(self):
        return inputs.target_issues(self.root, "fixture", self.unit, self.target, self.symbols, self.manifest)

    def test_unrelated_manifest_and_completion_edits_preserve_receipt(self):
        self.manifest.write_text(self.manifest.read_text() + '\n[[unit]]\nname="other"\nfunctions=[]\n')
        self.unit["complete"] = True
        self.assertEqual(self.issues(), [])
        self.unit["functions"].append("0x1010")
        self.assertIn("stale target inputs", self.issues())
        self.seal()
        self.assertEqual(self.issues(), [])

    def test_symbols_tools_and_image_changes_invalidate_receipt(self):
        for path in [self.symbols] + [self.root / p for p in inputs.TOOLS] + [self.image]:
            with self.subTest(path=path):
                original = path.read_bytes()
                path.write_bytes(original + b" changed")
                self.assertTrue(self.issues())
                path.write_bytes(original)
                self.assertEqual(self.issues(), [])

    def test_tampered_object_or_invalid_receipt_is_not_fresh(self):
        original = self.target.read_bytes()
        self.target.write_bytes(original + b"changed")
        self.assertIn("target receipt does not match object", self.issues())
        self.target.write_bytes(original)
        inputs.receipt_path(self.target).write_text("invalid")
        self.assertTrue(self.issues()[0].startswith("invalid target receipt:"))

    def test_receipt_requires_image_provenance_even_without_the_image(self):
        receipt = inputs.receipt_path(self.target)
        saved = json.loads(receipt.read_text())
        del saved["image"]
        receipt.write_text(json.dumps(saved))
        self.image.unlink()
        self.assertTrue(self.issues()[0].startswith("invalid target receipt:"))

    def test_legacy_targets_use_conservative_timestamps(self):
        inputs.receipt_path(self.target).unlink()
        newer = self.target.stat().st_mtime_ns + 2_000_000_000
        os.utime(self.manifest, ns=(newer, newer))
        self.assertTrue(self.issues()[0].startswith("stale target"))

    def test_nested_local_headers_and_cycles_invalidate_base(self):
        source = self.write("src/fixture/primary.cpp", '#include "One.h"\n')
        self.write("src/fixture/One.h", '#include "Two.h"\n')
        header = self.write("src/fixture/Two.h", '#include "One.h"\n')
        base = self.write("build/fixture/base/primary.obj", "synthetic base")
        self.assertEqual(inputs.base_issues(self.root, "fixture", source, base), [])
        newer = base.stat().st_mtime_ns + 2_000_000_000
        os.utime(header, ns=(newer, newer))
        self.assertEqual(inputs.base_issues(self.root, "fixture", source, base), ["stale base"])

    def test_real_extractor_writes_receipt_and_rejects_stale_unit_key(self):
        args = Namespace(image=str(self.image), symbols=str(self.symbols), units=str(self.manifest),
                         out=str(self.root / "extracted"), unit=["primary"], unit_key=inputs.unit_key(self.unit))
        image = Namespace(base=0x1000, mem=b"\xc3", text=(0, 1), size=1)
        with patch.object(xv2split, "Image", return_value=image), redirect_stdout(StringIO()):
            xv2split.cmd_extract(args)
        target = self.root / "extracted/primary.obj"
        self.assertTrue(inputs.receipt_path(target).is_file())
        self.assertEqual(fncmp.read_coff(target)["first"][0], b"\xc3")
        args.unit_key = "stale"
        with patch.object(xv2split, "Image", return_value=image):
            with self.assertRaisesRegex(ValueError, "rerun configure"):
                xv2split.cmd_extract(args)


@unittest.skipUnless(shutil.which("ninja"), "Ninja is required for build graph regression tests")
class NinjaGraphTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(TemporaryDirectory()))
        for relative in ("configure.py", "tools/unit_inputs.py", "tools/coff.py"):
            destination = self.root / relative
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(ROOT / relative, destination)
        self.write("orig/xgcore.dll", "synthetic image")
        self.write("config/xgcore/symbols.txt", "0x1000 0x1 first\n0x1010 0x1 second\n0x1020 0x1 third\n")
        self.manifest = self.write("config/xgcore/units.toml", '')
        self.specs = [dict(name="first", functions=["0x1000"]), dict(name="second", functions=["0x1010"])]
        self.save_manifest()
        self.write("tools/xv2split.py", '''import argparse,json,tomllib
from pathlib import Path
from coff import ObjectFile,Section
from unit_inputs import unit_key,write_receipt
p=argparse.ArgumentParser();p.add_argument('command');p.add_argument('image')
for flag in ['symbols','units','out','unit','unit-key']:p.add_argument('--'+flag,required=True)
a=p.parse_args();u=next(u for u in tomllib.load(open(a.units,'rb'))['unit'] if u['name']==a.unit)
assert unit_key(u)==a.unit_key
names={line.split()[0]:line.split()[2] for line in Path(a.symbols).read_text().splitlines()}
obj=ObjectFile()
for f in u['functions']:obj.add_section(Section('.text',b'\\xc3',names[f]))
target=Path(a.out)/(u['name']+'.obj');target.parent.mkdir(parents=True,exist_ok=True);obj.write(target)
write_receipt(target,u,a.symbols,a.image)
with Path('extractions.log').open('a') as log:log.write(u['name']+'\\n')
''')
        self.write("compiler.py", '''import re,sys
from pathlib import Path
sys.path.insert(0,'tools')
from coff import ObjectFile,Section
out=next(a[3:] for a in sys.argv if a.startswith('/Fo'));source=Path(sys.argv[-1])
obj=ObjectFile();obj.add_section(Section('.text',b'\\xc3',source.stem));Path(out).parent.mkdir(parents=True,exist_ok=True);obj.write(out)
for name in re.findall(r'#include "([^"]+)"',source.read_text()):print('Note: including file: '+str((Path('include')/name).resolve()))
with Path('compiles.log').open('a') as log:log.write(source.stem+'\\n')
''')

    def write(self, relative, text):
        path = self.root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
        return path

    def save_manifest(self):
        self.manifest.write_text(''.join('[[unit]]\nname='+json.dumps(u['name'])+'\nfunctions='+json.dumps(u['functions'])+'\ncomplete='+str(u.get('complete', False)).lower()+('\ninline_level='+json.dumps(u['inline_level']) if 'inline_level' in u else '')+'\n' for u in self.specs))

    def run_command(self, *command):
        result = subprocess.run(command, cwd=self.root, text=True, capture_output=True)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        return result.stdout

    def configure(self, compiler=False):
        args = [sys.executable, "configure.py", "--python", sys.executable]
        if compiler:
            # Ninja uses CreateProcess on Windows (double quotes) and /bin/sh on POSIX.
            if os.name == "nt":
                cl = subprocess.list2cmdline([sys.executable, "compiler.py"])
            else:
                import shlex
                cl = shlex.quote(sys.executable) + " compiler.py"
            args += ["--cl", cl]
        self.run_command(*args)

    def log(self, filename):
        return (self.root / filename).read_text().splitlines()

    def test_appending_or_completing_a_unit_does_not_reextract_old_units(self):
        self.configure()
        self.run_command("ninja", "-j1")
        self.assertEqual(self.log("extractions.log"), ["first", "second"])
        first = self.root / "build/xgcore/target/first.obj"
        timestamp = first.stat().st_mtime_ns
        self.specs.append(dict(name="third", functions=["0x1020"]))
        self.save_manifest()
        self.run_command("ninja", "-j1")
        self.assertEqual(self.log("extractions.log"), ["first", "second", "third"])
        self.assertEqual(first.stat().st_mtime_ns, timestamp)
        self.specs[0]["complete"] = True
        self.save_manifest()
        self.run_command("ninja", "-j1")
        self.assertEqual(len(self.log("extractions.log")), 3)
        self.specs[0]["functions"].append("0x1010")
        self.save_manifest()
        self.run_command("ninja", "-j1")
        self.assertEqual(self.log("extractions.log"), ["first", "second", "third", "first"])
        self.assertIn("no work to do", self.run_command("ninja", "-n"))
        self.write("config/xgcore/symbols.txt", "0x1000 0x1 renamed\n0x1010 0x1 second\n0x1020 0x1 third\n")
        self.run_command("ninja", "-j1")
        self.assertEqual(len(self.log("extractions.log")), 7)

    def test_inline_override_rebuilds_only_selected_source_without_reextraction(self):
        self.write("src/xgcore/first.cpp", "// first source\n")
        self.write("src/xgcore/second.cpp", "// second source\n")
        self.configure(compiler=True)
        self.run_command("ninja", "-j1")
        first = "build/xgcore/base/first.obj"
        second = "build/xgcore/base/second.obj"
        target = "build/xgcore/target/first.obj"
        default = self.run_command("ninja", "-t", "commands", first)
        other = self.run_command("ninja", "-t", "commands", second)
        extraction = self.run_command("ninja", "-t", "commands", target)
        original_key = inputs.unit_key(self.specs[0])
        for level in (0, 1, 2):
            with self.subTest(level=level):
                self.specs[0]["inline_level"] = level
                self.save_manifest()
                self.run_command("ninja", "-j1")
                command = self.run_command("ninja", "-t", "commands", first)
                self.assertEqual([x for x in command.split() if x.startswith("/Ob")], [f"/Ob{level}"])
                self.assertEqual(self.run_command("ninja", "-t", "commands", second), other)
                self.assertEqual(self.run_command("ninja", "-t", "commands", target), extraction)
                self.assertEqual(inputs.unit_key(self.specs[0]), original_key)
                self.assertEqual(self.log("extractions.log"), ["first", "second"])
        self.assertEqual(self.log("compiles.log"), ["first", "second", "first", "first", "first"])
        del self.specs[0]["inline_level"]
        self.save_manifest()
        self.run_command("ninja", "-j1")
        self.assertEqual(self.run_command("ninja", "-t", "commands", first), default)
        self.assertEqual(self.log("extractions.log"), ["first", "second"])

    def test_invalid_inline_level_is_rejected_without_a_compiler(self):
        for value in (-1, 3, True, "2", 1.0):
            with self.subTest(value=value):
                self.specs[0]["inline_level"] = value
                self.save_manifest()
                result = subprocess.run([sys.executable, "configure.py"], cwd=self.root,
                                        text=True, capture_output=True)
                self.assertNotEqual(result.returncode, 0)
                self.assertIn("unit first: inline_level must be an integer 0, 1 or 2", result.stderr)

    def test_shared_header_rebuilds_only_its_consumers(self):
        self.write("src/xgcore/first.cpp", '#include "Shared.h"\n')
        self.write("src/xgcore/second.cpp", "// no shared header\n")
        header = self.write("include/Shared.h", "// original\n")
        self.configure(compiler=True)
        self.run_command("ninja", "-j1")
        self.assertEqual(self.log("compiles.log"), ["first", "second"])
        header.write_text("// changed layout\n")
        self.run_command("ninja", "-j1")
        self.assertEqual(self.log("compiles.log"), ["first", "second", "first"])
        self.assertEqual(self.log("extractions.log"), ["first", "second"])


if __name__ == "__main__":
    unittest.main()

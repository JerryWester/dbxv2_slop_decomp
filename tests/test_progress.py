"""Progress regression tests using synthetic object files."""

from contextlib import redirect_stdout
from io import StringIO
import os
from pathlib import Path
import sys
import tomllib
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parents[1] / "tools"
sys.path.insert(0, str(TOOLS))

from coff import ObjectFile, Section
import progress
import unit_inputs


class ProgressTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(TemporaryDirectory()))
        self.enterContext(patch.object(progress, "ROOT", self.root))
        self.enterContext(patch.object(progress, "RANGES", {"fixture": (0x1000, 0x2000)}))
        self.write("config/fixture/symbols.txt", """0x1000 0x2 first kind=func
0x1002 0x1 first_fragment kind=frag
0x1003 0x3 first_other_fragment kind=frag
0x1010 0x1 unmatched kind=leaf
0x1020 0x1 orphan kind=leaf
0x2000 0x1 outside_range kind=leaf
""")
        self.write("config/fixture/units.toml", """[[unit]]
name = "primary"
functions = ["first", "0x1010", "outside_range"]
[[unit]]
name = "duplicate"
functions = ["0x1000"]
[[unit]]
name = "removed"
functions = ["orphan"]
""")
        for unit in ("primary", "duplicate"):
            self.write(f"src/fixture/{unit}.cpp", "")
        for side in ("target", "base"):
            self.write_object(side, "primary", {
                "first": "90 90 90 90 90 c3",
                "unmatched": "c3" if side == "target" else "cc",
                "outside_range": "c3",
            })
            self.write_object(side, "duplicate", {"first": "90 90 90 90 90 c3"})
            self.write_object(side, "removed", {"orphan": "c3"})

    def write(self, relative_path, text):
        path = self.root / relative_path
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
        return path

    def write_object(self, side, unit, functions):
        path = self.root / "build" / "fixture" / side / f"{unit}.obj"
        path.parent.mkdir(parents=True, exist_ok=True)
        obj = ObjectFile()
        for name, code in functions.items():
            obj.add_section(Section(".text", bytes.fromhex(code), name))
        obj.write(path)

    def test_counts_complete_spans_once_and_excludes_orphaned_objects(self):
        self.assertEqual(progress.module_progress("fixture"), (1, 3, 6, 8))
        self.assertIn("| `fixture` | 1 / 3 | 33.33% | 75.00% |", progress.table())

        source = self.write("src/fixture/removed.cpp", "")
        self.write_object("base", "removed", {"orphan": "c3"})
        self.assertEqual(progress.module_progress("fixture"), (2, 3, 7, 8))
        source.unlink()
        self.assertEqual(progress.module_progress("fixture"), (1, 3, 6, 8))

    def test_source_newer_than_base_object_is_excluded_until_rebuilt(self):
        (self.root / "src/fixture/duplicate.cpp").unlink()
        source = self.root / "src/fixture/primary.cpp"
        base = self.root / "build/fixture/base/primary.obj"
        timestamp = base.stat().st_mtime_ns

        self.assertEqual(progress.module_progress("fixture"), (1, 3, 6, 8))
        newer = timestamp + 2_000_000_000
        os.utime(source, ns=(newer, newer))
        self.assertEqual(progress.module_progress("fixture"), (0, 3, 0, 8))

        os.utime(base, ns=(newer, newer))
        self.assertEqual(progress.module_progress("fixture"), (1, 3, 6, 8))

    def test_metadata_newer_than_target_is_excluded_until_reextracted(self):
        (self.root / "src/fixture/duplicate.cpp").unlink()
        target = self.root / "build/fixture/target/primary.obj"

        for filename in ("units.toml", "symbols.txt"):
            with self.subTest(filename=filename):
                metadata = self.root / "config" / "fixture" / filename
                self.assertEqual(progress.module_progress("fixture"), (1, 3, 6, 8))

                newer = target.stat().st_mtime_ns + 2_000_000_000
                os.utime(metadata, ns=(newer, newer))
                self.assertEqual(progress.module_progress("fixture"), (0, 3, 0, 8))

                os.utime(target, ns=(newer, newer))
                self.assertEqual(progress.module_progress("fixture"), (1, 3, 6, 8))

    def test_receipts_preserve_matches_after_unrelated_manifest_edits(self):
        (self.root / "src/fixture/duplicate.cpp").unlink()
        image = self.write("orig/missing", "synthetic image")
        manifest = self.root / "config/fixture/units.toml"
        units = tomllib.loads(manifest.read_text())["unit"]
        for unit in units:
            target = self.root / "build/fixture/target" / (unit["name"] + ".obj")
            unit_inputs.write_receipt(target, unit, self.root / "config/fixture/symbols.txt", image, self.root)
        self.assertEqual(progress.module_progress("fixture"), (1, 3, 6, 8))
        manifest.write_text(manifest.read_text() + '\n[[unit]]\nname="unrelated"\nfunctions=["0x1010"]\n')
        self.assertEqual(progress.module_progress("fixture"), (1, 3, 6, 8))
        manifest.write_text(manifest.read_text().replace('["first", "0x1010", "outside_range"]',
                                                        '["first", "0x1010", "outside_range", "orphan"]'))
        self.assertEqual(progress.module_progress("fixture"), (0, 3, 0, 8))

    def test_changed_local_header_excludes_base_until_rebuilt(self):
        (self.root / "src/fixture/duplicate.cpp").unlink()
        self.write("src/fixture/primary.cpp", '#include "Layout.h"\n')
        header = self.write("src/fixture/Layout.h", "// known layout\n")
        self.write_object("base", "primary", {"first": "90 90 90 90 90 c3"})
        self.assertEqual(progress.module_progress("fixture"), (1, 3, 6, 8))
        base = self.root / "build/fixture/base/primary.obj"
        newer = base.stat().st_mtime_ns + 2_000_000_000
        os.utime(header, ns=(newer, newer))
        self.assertEqual(progress.module_progress("fixture"), (0, 3, 0, 8))
        os.utime(base, ns=(newer, newer))
        self.assertEqual(progress.module_progress("fixture"), (1, 3, 6, 8))

    def test_size_buckets_split_never_drafted_and_parked_drafts(self):
        # first (6 bytes) matches; unmatched (1 byte) is drafted in "primary";
        # orphan (1 byte) is listed only by "removed", which has no source.
        self.assertEqual(progress.size_buckets("fixture")[0], ("0-31", 2, 1, 1, 2, 1, 3))
        self.assertTrue(all(row[1:] == (0,) * 6 for row in progress.size_buckets("fixture")[1:]))
        self.assertEqual(progress.bucket_label(len(progress.SIZE_BUCKETS) - 1), "4096+")
        self.write("src/fixture/removed.cpp", "")
        self.write_object("base", "removed", {"orphan": "cc"})
        self.assertEqual(progress.size_buckets("fixture")[0], ("0-31", 2, 0, 2, 2, 1, 3))

        with patch.object(progress, "SIZE_TABLE_MODULES", ("fixture",)):
            text = progress.size_tables()
        self.assertIn("| 0-31 | 2 | 0 / 2 | 2 | 1 / 3 |", text)
        self.assertIn("| 4096+ | 0 | 0 / 0 | 0 | 0 / 0 |", text)
        self.assertIn("| **Total** | **2** | | **2** | |", text)

    def test_write_fills_size_table_markers(self):
        readme = self.root / "README.md"
        readme.write_text("<!-- progress:begin -->\nold\n<!-- progress:end -->\n\n"
                          "<!-- size-progress:begin -->\nold\n<!-- size-progress:end -->\n")
        with patch.object(progress, "SIZE_TABLE_MODULES", ("fixture",)), \
                patch.object(sys, "argv", ["progress.py", "--write"]), redirect_stdout(StringIO()):
            progress.main()
        text = readme.read_text()
        self.assertNotIn("old", text)
        self.assertIn("| `fixture` | 1 / 3 | 33.33% | 75.00% |\n<!-- progress:end -->", text)
        self.assertIn("<!-- size-progress:begin -->\n`fixture` functions left, by size:", text)
        self.assertIn("| **Total** | **2** | | **2** | |\n<!-- size-progress:end -->", text)

    def test_preserves_crlf_and_skips_an_identical_readme_write(self):
        readme = self.root / "README.md"
        prefix = b"# Fixture\r\n\r\n<!-- progress:begin -->\r\n"
        suffix = b"\r\n<!-- progress:end -->\r\n\r\nFooter\r\n"
        readme.write_bytes(prefix + b"old" + suffix)
        table = (
            b"| Module | Functions matched | % functions | % code bytes |\r\n"
            b"|---|---:|---:|---:|\r\n"
            b"| `fixture` | 1 / 3 | 33.33% | 75.00% |"
        )
        expected = prefix + table + suffix
        with patch.object(sys, "argv", ["progress.py", "--write"]), redirect_stdout(StringIO()):
            progress.main()
            self.assertEqual(readme.read_bytes(), expected)

            os.utime(readme, (1_700_000_000, 1_700_000_000))
            mtime = readme.stat().st_mtime_ns
            progress.main()
            self.assertEqual(readme.read_bytes(), expected)
            self.assertEqual(readme.stat().st_mtime_ns, mtime)


if __name__ == "__main__":
    unittest.main()

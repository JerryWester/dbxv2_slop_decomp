"""Comparator regression tests. Run with python -m unittest discover -s tests."""

from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest

TOOLS = Path(__file__).resolve().parents[1] / "tools"
sys.path.insert(0, str(TOOLS))

from coff import IMAGE_REL_AMD64_ADDR64, IMAGE_REL_AMD64_REL32, ObjectFile, Section
from fncmp import IMAGE_REL_AMD64_SECTION, IMAGE_REL_AMD64_SECREL7, compare, format_percentage, matches, read_coff


class FunctionComparisonTests(unittest.TestCase):
    @staticmethod
    def patch_symbols(path, changes):
        data = bytearray(path.read_bytes())
        symbol_offset, count = struct.unpack_from("<II", data, 8)
        strings = symbol_offset + count * 18
        index = 0
        while index < count:
            offset = symbol_offset + index * 18
            raw = data[offset:offset + 8]
            if raw[:4] == bytes(4):
                start = strings + struct.unpack_from("<I", raw, 4)[0]
                name = data[start:data.index(0, start)].decode()
            else:
                name = raw.rstrip(b"\0").decode()
            auxiliary = data[offset + 17]
            if name in changes:
                kind, storage, section = changes[name]
                struct.pack_into("<HB", data, offset + 14, kind, storage)
                if section is not None:
                    struct.pack_into("<h", data, offset + 12, section)
            index += 1 + auxiliary
        path.write_bytes(data)

    def test_local_functions_bound_shared_section_and_exclude_local_data(self):
        code = bytes.fromhex("e8 00 00 00 00 c3 e8 00 00 00 00 c3")
        with TemporaryDirectory() as directory:
            path = Path(directory) / "locals.obj"
            obj = ObjectFile()
            section = obj.add_section(Section(".text", code, "external"))
            section.labels = [(3, "branch_label"), (6, "local_function"),
                              (6, "local_alias"), (8, "function_pointer"),
                              (9, "array_record"), (10, "undefined_function")]
            section.relocs = [(1, "first_callee", IMAGE_REL_AMD64_REL32),
                              (7, "second_callee", IMAGE_REL_AMD64_REL32)]
            obj.add_section(Section(".data", b"\0" * 8, "data_record", 0xc0300040))
            obj.write(path)
            self.patch_symbols(path, {
                "local_function": (0x24, 3, None),  # function returning int
                "local_alias": (0x20, 3, None),
                "function_pointer": (0x10, 3, None),
                "array_record": (0x30, 3, None),
                "undefined_function": (0x20, 3, 0),
                "data_record": (0x20, 3, None),
            })
            functions = read_coff(path)
        self.assertEqual(set(functions), {"external", "local_function", "local_alias"})
        self.assertEqual(functions["external"],
                         (code[:6], {1: ("first_callee", IMAGE_REL_AMD64_REL32)}))
        self.assertEqual(functions["local_function"],
                         (code[6:], {1: ("second_callee", IMAGE_REL_AMD64_REL32)}))
        self.assertEqual(functions["local_alias"], functions["local_function"])

    def test_cli_compares_file_local_definition_against_extracted_external(self):
        with TemporaryDirectory() as directory:
            target = Path(directory) / "target.obj"
            base = Path(directory) / "base.obj"
            obj = ObjectFile()
            obj.add_section(Section(".text", b"\xc3", "private_function"))
            obj.write(target)
            obj.write(base)
            self.patch_symbols(base, {"private_function": (0x20, 3, None)})
            result = subprocess.run(
                [sys.executable, str(TOOLS / "fncmp.py"), str(target), str(base)],
                capture_output=True, text=True, check=False,
            )
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("100.00%", result.stdout)
        self.assertIn("private_function", result.stdout)

    def test_undecodable_trailing_bytes_are_compared(self):
        target = (bytes.fromhex("c3 0f"), {})
        self.assertTrue(matches(target, target))
        self.assertFalse(matches(target, (bytes.fromhex("c3 62"), {})))
        self.assertFalse(matches(target, (bytes.fromhex("c3"), {})))

    def test_relocation_kind_matters_and_symbol_name_may_differ(self):
        code = bytes.fromhex("e8 00 00 00 00 c3")
        target = (code, {1: ("original_callee", IMAGE_REL_AMD64_REL32)})
        equivalent = (code, {1: ("rebuilt_callee", IMAGE_REL_AMD64_REL32)})
        different_kind = (code, {1: ("rebuilt_callee", IMAGE_REL_AMD64_REL32 + 1)})
        self.assertTrue(matches(target, equivalent))
        self.assertFalse(matches(target, different_kind))

    def test_addr64_masks_the_full_operand(self):
        relocation = {2: ("symbol", IMAGE_REL_AMD64_ADDR64)}
        target = (bytes.fromhex("48 b8 00 00 00 00 00 00 00 00 c3"), relocation)
        base = (bytes.fromhex("48 b8 00 00 00 00 12 34 56 78 c3"), relocation)
        self.assertTrue(matches(target, base))

    def test_section_relocation_preserves_adjacent_instruction(self):
        relocation = {2: ("symbol", IMAGE_REL_AMD64_SECTION)}
        target = (bytes.fromhex("66 b8 01 00 90 c3"), relocation)
        equivalent = (bytes.fromhex("66 b8 02 00 90 c3"), relocation)
        different_instruction = (bytes.fromhex("66 b8 02 00 cc c3"), relocation)
        self.assertTrue(matches(target, equivalent))
        self.assertFalse(matches(target, different_instruction))

    def test_secrel7_preserves_high_bit(self):
        relocation = {1: ("symbol", IMAGE_REL_AMD64_SECREL7)}
        target = (bytes.fromhex("b0 ac c3"), relocation)
        equivalent = (bytes.fromhex("b0 d9 c3"), relocation)
        different_high_bit = (bytes.fromhex("b0 59 c3"), relocation)
        self.assertTrue(matches(target, equivalent))
        self.assertFalse(matches(target, different_high_bit))

    def test_cli_reports_different_relocation_offsets_in_one_instruction(self):
        code = bytes.fromhex("c7 05 00 00 00 00 00 00 00 00 c3")
        with TemporaryDirectory() as directory:
            target = Path(directory) / "target.obj"
            base = Path(directory) / "base.obj"
            for path, offset in ((target, 2), (base, 6)):
                obj = ObjectFile()
                section = obj.add_section(Section(".text", code, "fixture"))
                section.relocs.append((offset, "symbol", IMAGE_REL_AMD64_REL32))
                obj.write(path)

            result = subprocess.run(
                [sys.executable, str(TOOLS / "fncmp.py"), str(target), str(base), "-v"],
                capture_output=True,
                text=True,
                check=False,
            )
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertIn("+0x2:symbol", result.stdout)
        self.assertIn("+0x6:symbol", result.stdout)

    def test_incomplete_percentage_cannot_round_to_full_completion(self):
        self.assertEqual(format_percentage(32726, 32727), "99.99%")
        self.assertEqual(format_percentage(32727, 32727), "100.00%")
        self.assertEqual(format_percentage(0, 0), "0.00%")

        prefix = b"\x90" * 20000
        with redirect_stdout(StringIO()) as output:
            result = compare("one_difference", (prefix + b"\xc3", {}), (prefix + b"\xcc", {}), False)
        self.assertFalse(result)
        self.assertIn("99.99%  one_difference", output.getvalue())

    def test_cli_rejects_target_without_functions(self):
        with TemporaryDirectory() as directory:
            target = Path(directory) / "target.obj"
            base = Path(directory) / "base.obj"
            obj = ObjectFile()
            obj.write(target)
            obj.add_section(Section(".text", b"\xc3", "fixture"))
            obj.write(base)

            result = subprocess.run(
                [sys.executable, str(TOOLS / "fncmp.py"), str(target), str(base)],
                capture_output=True,
                text=True,
                check=False,
            )
        self.assertEqual(result.returncode, 2)
        self.assertIn(f"{target}: no function symbols to compare", result.stderr)

    def test_cli_rejects_invalid_object_headers(self):
        with TemporaryDirectory() as directory:
            target = Path(directory) / "target.obj"
            base = Path(directory) / "base.obj"
            obj = ObjectFile()
            obj.add_section(Section(".text", b"\xc3", "fixture"))
            obj.write(base)
            fixtures = (
                (b"\x4c\x01" + base.read_bytes()[2:], "expected an AMD64 COFF object"),
                (b"\x64\x86", "truncated COFF file header"),
            )
            for data, message in fixtures:
                with self.subTest(message=message):
                    target.write_bytes(data)
                    result = subprocess.run(
                        [sys.executable, str(TOOLS / "fncmp.py"), str(target), str(base)],
                        capture_output=True,
                        text=True,
                        check=False,
                    )
                    self.assertEqual(result.returncode, 2)
                    self.assertIn(f"{target}: {message}", result.stderr)
                    self.assertNotIn("Traceback", result.stderr)

    def test_cli_rejects_truncated_object_contents(self):
        with TemporaryDirectory() as directory:
            path = Path(directory) / "truncated.obj"
            obj = ObjectFile()
            section = obj.add_section(Section(".text", bytes.fromhex("e8 00 00 00 00 c3"), "long_fixture_name"))
            section.relocs.append((1, "callee", IMAGE_REL_AMD64_REL32))
            obj.write(path)
            valid = path.read_bytes()
            symoff, nsym = struct.unpack_from("<II", valid, 8)
            strtab = symoff + 18 * nsym

            def changed(offset, fmt, *values):
                data = bytearray(valid)
                struct.pack_into(fmt, data, offset, *values)
                return bytes(data)

            fixtures = (
                (valid[:30], "truncated COFF section table"),
                (changed(40, "<I", len(valid) - 1), "truncated COFF section 1 data"),
                (changed(44, "<I", len(valid) - 1), "truncated COFF section 1 relocations"),
                (valid[:symoff + 18 * nsym - 1], "truncated COFF symbol table"),
                (valid[:strtab + 2], "truncated COFF string table header"),
                (valid[:-1], "truncated COFF string table"),
                (changed(strtab, "<I", 3), "invalid COFF string table size 3"),
                (changed(symoff + 17, "<B", nsym), "truncated COFF auxiliary symbols"),
            )
            for data, message in fixtures:
                with self.subTest(message=message):
                    path.write_bytes(data)
                    result = subprocess.run(
                        [sys.executable, str(TOOLS / "fncmp.py"), str(path), str(path)],
                        capture_output=True,
                        text=True,
                        check=False,
                    )
                    self.assertEqual(result.returncode, 2, result.stdout + result.stderr)
                    self.assertIn(f"{path}: {message}", result.stderr)
                    self.assertNotIn("Traceback", result.stderr)

    def test_cli_reports_missing_symbols_and_continues(self):
        with TemporaryDirectory() as directory:
            target = Path(directory) / "target.obj"
            base = Path(directory) / "base.obj"
            for path, exclusive in ((target, "target_only"), (base, "base_only")):
                obj = ObjectFile()
                for name in ("shared", exclusive):
                    obj.add_section(Section(".text", b"\xc3", name))
                obj.write(path)

            result = subprocess.run(
                [sys.executable, str(TOOLS / "fncmp.py"), str(target), str(base),
                 "base_only", "target_only", "absent", "shared"],
                capture_output=True,
                text=True,
                check=False,
            )
        self.assertEqual(result.returncode, 1)
        self.assertEqual(result.stderr, "")
        self.assertIn("base_only  (missing from target)", result.stdout)
        self.assertIn("target_only  (missing from base)", result.stdout)
        self.assertIn("absent  (missing from target and base)", result.stdout)
        self.assertIn("100.00%  shared", result.stdout)


if __name__ == "__main__":
    unittest.main()

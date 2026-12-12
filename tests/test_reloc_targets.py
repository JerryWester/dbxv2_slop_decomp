"""Relocation-target report tests using synthetic object files."""

from contextlib import redirect_stderr, redirect_stdout
from io import StringIO
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parents[1] / "tools"
sys.path.insert(0, str(TOOLS))

from coff import IMAGE_REL_AMD64_ADDR32NB, IMAGE_REL_AMD64_ADDR64, IMAGE_REL_AMD64_REL32, ObjectFile, Section
import fncmp
import progress
import reloc_targets

A, B, C = 0x140001000, 0x140001010, 0x140001020
CALLEE, OTHER = 0x140049330, 0x1401B9FE0
CALL = "e8 {} c3"
LOAD = "48 8b 05 {} c3"


def field(value):
    return value.to_bytes(4, "little", signed=True).hex()


class ResolveTests(unittest.TestCase):
    def test_symbol_map_takes_precedence_over_placeholder(self):
        self.assertEqual(reloc_targets.resolve("sub_140049330", {"sub_140049330": OTHER}), OTHER)
        self.assertEqual(reloc_targets.resolve("sub_140049330", {}), CALLEE)

    def test_placeholder_must_be_the_symbols_own_identifier(self):
        resolve = reloc_targets.resolve
        self.assertEqual(resolve("?sub_140049330@Menu@Game@XG@@YAXPEAX@Z", {}), CALLEE)
        self.assertEqual(resolve("?dat_140049330@@3HA", {}), CALLEE)
        self.assertIsNone(resolve("?Run@@YAXPEAUsub_140049330@@@Z", {}))
        self.assertIsNone(resolve("?Run@sub_140049330@@QEAAXXZ", {}))
        self.assertIsNone(resolve("??1sub_140049330@@QEAA@XZ", {}))
        self.assertIsNone(resolve("?Destroy@@YAXXZ", {}))


class FieldTests(unittest.TestCase):
    def test_addends_are_signed_and_sized_by_relocation_kind(self):
        code = bytes.fromhex("f8ffffff ffffffff")
        self.assertEqual(reloc_targets.addend(code, 0, IMAGE_REL_AMD64_REL32), -8)
        self.assertEqual(reloc_targets.addend(code, 0, IMAGE_REL_AMD64_ADDR64), -8)
        self.assertEqual(reloc_targets.addend(code, 0, fncmp.IMAGE_REL_AMD64_SECTION), 0)
        self.assertEqual(reloc_targets.addend(code, 0, fncmp.IMAGE_REL_AMD64_SECREL7), 0)

    def test_calls_are_told_apart_from_data_operands(self):
        for prefix, expected in (("e8", True), ("e9", True), ("ff15", True), ("ff25", True),
                                 ("0f84", True), ("488b05", False), ("488d0d", False), ("c705", False)):
            with self.subTest(prefix=prefix):
                code = bytes.fromhex(prefix)
                self.assertEqual(reloc_targets.is_call(code, len(code)), expected)


class ModuleTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(TemporaryDirectory()))
        self.enterContext(patch.object(progress, "ROOT", str(self.root)))
        self.enterContext(patch.object(progress, "RANGES", {"fixture": (0x140000000, 0x140040000)}))
        self.symbols = {A: "a", B: "b", C: "c", CALLEE: "sub_140049330", OTHER: "sub_1401b9fe0"}
        self.units = {}

    def add(self, unit, va, target, base, code=CALL, addends=(0, 0),
            kind=IMAGE_REL_AMD64_REL32, static=False):
        """Add a one-relocation function; TARGET and BASE are the symbols it refers to."""
        self.units.setdefault(unit, []).append((va, code, kind, (target, base), addends, static))

    def check(self, *arguments):
        def write(path, text):
            path = self.root / path
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, encoding="utf-8")

        write("config/fixture/symbols.txt", "".join(
            f"{va:#x} 0x8 {name} kind=func\n" for va, name in sorted(self.symbols.items())))
        write("config/fixture/units.toml", "".join(
            f'[[unit]]\nname = "{unit}"\nfunctions = {json.dumps([hex(f[0]) for f in functions])}\n'
            for unit, functions in self.units.items()))
        for unit, functions in self.units.items():
            write(f"src/fixture/{unit}.cpp", "")
            for side, directory in enumerate(("target", "base")):
                obj = ObjectFile()
                for va, code, kind, names, addends, static in functions:
                    data = bytes.fromhex(code.format(field(addends[side])))
                    section = obj.add_section(Section(".text", data, self.symbols[va]))
                    section.relocs.append((code.index("{") // 3, names[side], kind))
                    if static and side:
                        section.labels.append((0, names[side]))
                path = self.root / f"build/fixture/{directory}/{unit}.obj"
                path.parent.mkdir(parents=True, exist_ok=True)
                obj.write(path)

        output = StringIO()
        with patch.object(sys, "argv", ["reloc_targets.py", "--json", *arguments]), \
                redirect_stdout(output), redirect_stderr(StringIO()), \
                self.assertRaises(SystemExit) as exit_status:
            reloc_targets.main()
        result = json.loads(output.getvalue())["fixture"]
        return exit_status.exception.code, result["summary"], result["findings"]

    def statuses(self, *arguments):
        _, summary, _ = self.check(*arguments)
        return {status: count for status, count in summary["relocations"].items() if count}

    def test_same_name_and_resolved_names_are_verified(self):
        self.symbols[OTHER] = "?Open@@YAXXZ"
        self.add("one", A, "?Open@@YAXXZ", "?Open@@YAXXZ")
        self.add("one", B, "?Open@@YAXXZ", "?sub_1401b9fe0@Game@@YAXXZ")
        status, summary, findings = self.check()
        self.assertEqual((status, findings), (0, []))
        self.assertEqual(summary["relocations"]["verified"], 2)

    def test_wrong_resolved_callee_is_a_mismatch_but_still_scores_as_matched(self):
        self.symbols[OTHER] = "?Open@@YAXXZ"
        self.add("one", A, "sub_140049330", "?Open@@YAXXZ")
        status, summary, findings = self.check()
        self.assertEqual(status, 1)
        self.assertEqual(summary["functions"]["flagged_calls"], 1)
        self.assertEqual((findings[0]["status"], findings[0]["retail"], findings[0]["expected"]),
                         ("mismatch", CALLEE, OTHER))
        self.assertEqual(progress.module_progress("fixture")[0], 1)

    def test_different_addend_on_the_same_symbol_is_a_mismatch(self):
        self.add("one", A, "__ImageBase", "__ImageBase", LOAD, (8, 0))
        self.assertEqual(self.statuses(), {"mismatch": 1})

    def test_addends_are_applied_to_both_sides(self):
        self.add("one", A, "dat_140200018", "?dat_140200010@@3PAHA", LOAD, (0, 8))
        self.add("one", B, "dat_140200018", "?g_table@@3PAHA", LOAD, (0, 8))
        self.add("one", C, "dat_140200010", "?g_table@@3PAHA", LOAD)
        self.assertEqual(self.statuses(), {"verified": 1, "unresolved": 2})

    def test_unknown_symbol_at_two_addresses_is_a_conflict_across_units(self):
        tidy, destructor = "?_Tidy@string@@QEAAXXZ", "??1string@@QEAA@XZ"
        for index in range(3):
            va = 0x140002000 + 0x10 * index
            self.symbols[va] = f"user{index}"
            self.add("many", va, "sub_1401b9fe0", tidy)
        self.add("popup", A, "sub_140049330", tidy)
        self.add("other", B, "sub_140049330", destructor)
        status, summary, findings = self.check()
        self.assertEqual(status, 1)
        self.assertEqual(summary["functions"]["conflict_calls"], 4)
        self.assertEqual(summary["functions"]["suspect_calls"], 1)
        self.assertEqual(summary["relocations"]["unresolved"], 1)
        # The least supported use comes first and names what else sits there.
        self.assertEqual((findings[0]["function"], findings[0]["suspect"]), ("a", True))
        self.assertEqual([(entry["va"], entry["uses"], entry["other_symbols"])
                          for entry in findings[0]["addresses"]],
                         [(OTHER, 3, []), (CALLEE, 1, [destructor])])
        self.assertTrue(all(not finding["suspect"] for finding in findings[1:]))

        _, summary, findings = self.check("--unit", "popup")
        self.assertEqual((summary["matched"], len(findings)), (1, 1))

    def test_every_use_is_suspect_without_a_most_common_address(self):
        self.add("one", A, "sub_140049330", "?Assign@@YAXXZ")
        self.add("one", B, "sub_1401b9fe0", "?Assign@@YAXXZ")
        self.assertEqual(self.check()[1]["functions"]["suspect"], 2)

    def test_folded_functions_may_share_one_address(self):
        self.add("one", A, "sub_140049330", "?First@@YAXXZ")
        self.add("one", B, "sub_140049330", "?Second@@YAXXZ")
        self.assertEqual(self.statuses(), {"unresolved": 2})

    def test_file_local_names_are_compared_only_within_their_object(self):
        self.add("one", A, "dat_140200010", "s_table", LOAD, static=True)
        self.add("two", B, "dat_140200020", "s_table", LOAD, static=True)
        self.assertEqual(self.statuses(), {"unresolved": 2})
        self.units["one"].append((C, LOAD, IMAGE_REL_AMD64_REL32,
                                  ("dat_140200030", "s_table"), (0, 0), False))
        self.assertEqual(self.statuses(), {"conflict": 2, "unresolved": 1})

    def test_local_labels_are_not_findings(self):
        self.add("one", A, "$L4@a", "$LN3", LOAD, kind=IMAGE_REL_AMD64_ADDR32NB)
        self.assertEqual(self.statuses(), {"local": 1})

    def test_calls_option_hides_data_findings(self):
        self.add("one", A, "dat_140200010", "?dat_140200020@@3HA", LOAD)
        self.assertEqual(self.check()[0], 1)
        status, summary, findings = self.check("--calls")
        self.assertEqual((status, findings), (0, []))
        self.assertEqual(summary["functions"]["flagged"], 1)

    def test_missing_build_evidence_is_not_a_clean_result(self):
        self.assertEqual(self.check()[0], 2)


if __name__ == "__main__":
    unittest.main()

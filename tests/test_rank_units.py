"""Ranking tests use synthetic symbols, objects and claim responses only."""
from contextlib import redirect_stdout
from io import StringIO
import json
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parents[1] / "tools"
sys.path.insert(0, str(TOOLS))
from coff import ObjectFile, Section, IMAGE_REL_AMD64_REL32
import rank_units as ranking


class RankingTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(TemporaryDirectory()))
        self.enterContext(patch.object(ranking, "ROOT", self.root))
        self.enterContext(patch.object(ranking, "RANGES", {"fixture": (0x1000, 0x2000)}))
        self.write("config/fixture/symbols.txt", """0x1000 0x1 ?Get@Simple@XG@@QEBAHXZ kind=leaf
0x1010 0x1 ?Set@Simple@XG@@QEAAXH@Z kind=leaf
0x1020 0x1 ?Get@Done@XG@@QEBAHXZ kind=leaf
0x1030 0x1 ?Get@Accepted@XG@@QEBAHXZ kind=leaf
0x1040 0x1 ?Get@Other@XG@@QEBAHXZ kind=leaf
0x1100 0x20 ??0NewClass@Eva@XG@@QEAA@XZ kind=func
0x1120 0x4 ?Collect@NewClass@Eva@XG@@QEAAXAEAV?$vector@H@std@@@Z kind=leaf
0x1130 0x1 ?Unassigned@Simple@XG@@QEAAXXZ kind=leaf
0x1140 0x1 ?FreeFunction@Eva@XG@@YAXXZ kind=leaf
0x1150 0x1 ?Get@Sdk@ThirdParty@@QEBAHXZ kind=leaf
0x1160 0x1 ?Get@?$Generic@H@XG@@QEBAHXZ kind=leaf
0x2100 0x1 ?Get@Outside@XG@@QEBAHXZ kind=leaf
""")
        self.write("config/fixture/units.toml", """[[unit]]
name = "Simple"
functions = ["0x1000", "?Set@Simple@XG@@QEAAXH@Z"]
[[unit]]
name = "Done"
functions = ["0x1020"]
[[unit]]
name = "Accepted"
complete = true
functions = ["0x1030"]
[[unit]]
name = "Other"
functions = ["0x1040"]
[[unit]]
name = "crt/outside"
functions = ["0x2100"]
""")
        for unit, functions in {
            "Simple": {"?Get@Simple@XG@@QEBAHXZ": True, "?Set@Simple@XG@@QEAAXH@Z": False},
            "Done": {"?Get@Done@XG@@QEBAHXZ": True},
            "Accepted": {"?Get@Accepted@XG@@QEBAHXZ": False},
            "Other": {"?Get@Other@XG@@QEBAHXZ": False},
        }.items():
            self.write(f"src/fixture/{unit}.cpp", "")
            for side in ("target", "base"):
                obj = ObjectFile()
                for name, matches in functions.items():
                    obj.add_section(Section(".text", b"\xc3" if matches or side == "target" else b"\xcc", name))
                path = self.root / f"build/fixture/{side}/{unit}.obj"
                path.parent.mkdir(parents=True, exist_ok=True)
                obj.write(path)
        # Deterministic freshness, independent of filesystem clock resolution.
        for path in self.root.rglob("*"):
            if path.is_file():
                timestamp = 2_000_000_000 if path.suffix == ".obj" else 1_000_000_000
                os.utime(path, ns=(timestamp, timestamp))

    def write(self, name, text):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
        return path

    def rows(self, **kwargs):
        return ranking.rank_units(["fixture"], [], **kwargs)

    def test_remaining_work_and_completed_units(self):
        rows = {(r["kind"], r["name"]): r for r in self.rows()}
        self.assertEqual(set(rows), {("existing", "Simple"), ("existing", "Other"),
                                     ("prospective", "Eva/NewClass"), ("extension", "Simple")})
        simple = rows[("existing", "Simple")]
        self.assertEqual((simple["matched"], simple["pending_functions"], simple["pending_bytes"]), (1, 1, 1))
        self.assertEqual(simple["pending"], ["0x1010"])
        self.assertEqual(simple["confidence"], "medium")
        self.assertEqual(simple["availability"], "available")

    def test_class_grouping_includes_constructors_and_templated_parameters(self):
        row = next(r for r in self.rows(kind="prospective") if r["name"] == "Eva/NewClass")
        self.assertEqual(row["functions"], ["0x1100", "0x1120"])
        self.assertEqual(row["confidence"], "low")
        self.assertIsNone(row["matched"])
        self.assertIsNone(ranking.class_scope("?FreeFunction@Eva@XG@@YAXXZ"))
        self.assertEqual(ranking.class_scope("??0ManualEvent@XG@@QEAA@XZ"), "XG/ManualEvent")
        self.assertEqual(ranking.class_scope("??_GAction@Drv@XG@@UEAAPEAXI@Z"), "Drv/Action")
        self.assertIsNone(ranking.class_scope("?Get@?$Generic@H@XG@@QEBAHXZ"))

    def test_name_back_references_and_qualified_name_boundary(self):
        cases = {
            "??_GSprite@0Game@XG@@UEAAPEAXI@Z": "Game/Sprite/Sprite",
            "?GetFrameFloat@Sprite@1Game@XG@@QEBAMXZ": "Game/Sprite/Sprite",
            "??0Panel@0XG@@QEAA@XZ": "Panel/Panel",
            "??1Panel@0XG@@UEAA@XZ": "Panel/Panel",
            "??4Panel@0XG@@QEAAAEAV01@AEBV01@@Z": "Panel/Panel",
            "?Get@A@B@2XG@@QEAAXXZ": "B/B/A",
            "?Foo@Foo@0XG@@QEAAXXZ": "Foo/Foo",
            "?XG@Class@0@QEAAXXZ": "XG/Class",
            "?Get@A@1XG@@QEAAXAEAV?$vector@H@std@@@Z": "A/A",
        }
        for name, expected in cases.items():
            with self.subTest(name=name):
                self.assertEqual(ranking.class_scope(name), expected)
        for name in [
            "?Foo@Foo@1XG@@QEAAXXZ",  # repeated literal does not consume a slot
            "?Get@A@9XG@@QEAAXXZ", "??0A@1XG@@QEAA@XZ",
            "?Get@A@1XG@", "?Get@A@1XG@@", "?Get@A@1XG@@YAXXZ",
            "?Get@?$A@H@1XG@@QEAAXXZ", "??$Get@H@A@1XG@@QEAAXXZ",
            "?Get@A@?A0local@XG@@QEAAXXZ", "?Get@A@1Sdk@@QEAAXXZ",
        ]:
            with self.subTest(rejected=name):
                self.assertIsNone(ranking.class_scope(name))

    def test_name_back_reference_table_keeps_first_ten_distinct_names(self):
        scopes = ["C" + str(i) for i in range(10)]
        name = "?Get@" + "@".join(scopes) + "@9XG@@QEAAXXZ"
        # Get occupies slot0; C0..C8 fill slots1..9. C9 is not registered.
        self.assertEqual(ranking.class_scope(name), "/".join(reversed(scopes + ["C8"])))
        self.assertIsNone(ranking.class_scope("?Get@A@9XG@@QEAAXXZ"))

    def test_back_reference_groups_keep_ownership_and_claim_locks(self):
        symbols = self.root / "config/fixture/symbols.txt"
        symbols.write_text(symbols.read_text() +
                          "0x1170 0x1 ??0Panel@0XG@@QEAA@XZ kind=leaf\n"
                          "0x1180 0x1 ?Get@Panel@1XG@@QEBAHXZ kind=leaf\n")
        row = next(r for r in self.rows() if r["name"] == "Panel/Panel")
        self.assertEqual(row["functions"], ["0x1170", "0x1180"])
        self.assertEqual(row["queue"], "exploration")
        manifest = self.root / "config/fixture/units.toml"
        manifest.write_text(manifest.read_text() +
                            '[[unit]]\nname = "PanelOwner"\nfunctions = ["0x1170"]\n')
        extension = next(r for r in self.rows() if r["kind"] == "extension"
                         and r["name"] == "PanelOwner")
        self.assertEqual(extension["claim_functions"], ["0x1170", "0x1180"])
        claim = dict(number=9, module="fixture", unit="different name",
                     functions={"0x1170"}, state="open")
        self.assertFalse(any(r["name"] == "PanelOwner"
                             for r in ranking.rank_units(["fixture"], [claim])))
        claim["state"] = "closed"
        rows = ranking.analyze_modules(["fixture"], [claim], untouched=True)["candidates"]
        self.assertFalse(any(r["name"] == "PanelOwner" for r in rows))

    def test_private_and_protected_static_helpers_are_grouped(self):
        self.assertEqual(ranking.class_scope("?build@ResourceDataFormat@GE@XG@@CAHXZ"),
                         "GE/ResourceDataFormat")
        self.assertEqual(ranking.class_scope("?build@Helper@Eva@XG@@KAHXZ"), "Eva/Helper")
        path = self.root / "config/fixture/symbols.txt"
        path.write_text(path.read_text() + "0x1170 0x300 ?Build@NewClass@Eva@XG@@CAHXZ kind=func\n")
        row = self.rows(kind="prospective")[0]
        self.assertEqual(row["functions"], ["0x1100", "0x1120", "0x1170"])
        self.assertEqual(row["largest_function"], 0x300)
        self.assertEqual(row["band"], 3)

    def test_claims_lock_whole_unit_and_are_module_scoped(self):
        claims = [dict(number=1, module="other", unit="Simple", functions={"0x1010"}),
                  dict(number=2, module="fixture", unit="different name", functions={"0x1000"}),
                  dict(number=3, module="fixture", unit="Other", functions=set()),
                  dict(number=4, module="fixture", unit="Eva/NewClass", functions=set())]
        self.assertEqual(ranking.rank_units(["fixture"], claims), [])
        rows = ranking.rank_units(["fixture"], claims, include_claimed=True)
        self.assertEqual({r["name"]: r["claims"] for r in rows},
                         {"Simple": [2], "Other": [3], "Eva/NewClass": [4]})

    def test_untouched_excludes_closed_claims_by_tu_or_address(self):
        claims = [
            dict(number=1, module="fixture", unit="old name", functions={"0x1000"}, state="closed"),
            dict(number=2, module="fixture", unit="Eva/NewClass", functions=set(), state="closed"),
            dict(number=3, module="other", unit="Other", functions=set(), state="closed"),
        ]
        self.assertEqual(len(ranking.rank_units(["fixture"], claims)), 4)
        rows = ranking.analyze_modules(["fixture"], claims, untouched=True)["candidates"]
        self.assertEqual([row["name"] for row in rows], ["Other"])

    def test_missing_and_stale_builds_are_unverified_and_sorted_last(self):
        self.write("src/fixture/Simple.cpp", '#include "Local.h"\n')
        self.write("src/fixture/Local.h", '#include "Nested.h"\n')
        self.write("src/fixture/Nested.h", "// changed layout\n")
        (self.root / "build/fixture/base/Other.obj").unlink()
        rows = self.rows()
        self.assertEqual(rows[0]["name"], "Eva/NewClass")
        simple = next(r for r in rows if r["name"] == "Simple")
        self.assertIsNone(simple["matched"])
        self.assertIn("stale base", simple["evidence"])
        self.assertEqual(simple["pending_functions"], 2)
        other = next(r for r in rows if r["name"] == "Other")
        self.assertIn("missing base", other["evidence"])
        self.assertEqual(other["confidence"], "low")

    def test_metadata_freshness_and_invalid_objects(self):
        for filename in ("units.toml", "symbols.txt"):
            path = self.root / "config/fixture" / filename
            os.utime(path, ns=(3_000_000_000, 3_000_000_000))
            row = next(r for r in self.rows() if r["name"] == "Simple")
            self.assertTrue(any(e.startswith("stale target") for e in row["evidence"]))
            self.assertIsNone(row["matched"])
            os.utime(path, ns=(1_000_000_000, 1_000_000_000))
        target = self.root / "build/fixture/target/Simple.obj"
        target.write_bytes(b"invalid")
        row = next(r for r in self.rows() if r["name"] == "Simple")
        self.assertTrue(any(e.startswith("invalid target:") for e in row["evidence"]))

    def test_difficulty_uses_hardest_function_and_manual_barriers(self):
        metrics = ranking.instruction_metrics([])
        band, _, reasons = ranking.score([1] * 50 + [5000], ["named"] * 51, "", metrics, False, False)
        self.assertEqual(band, 5)
        self.assertIn("largest pending function 5000 bytes", reasons)
        rows = self.rows(overrides={("fixture", "Simple"): {"band": 5, "reason": "confirmed LTCG receiver", "actual_hours": 2.5}})
        self.assertEqual(rows[-1]["name"], "Simple")
        self.assertIn("manual override: confirmed LTCG receiver", rows[-1]["reasons"])
        self.assertEqual(rows[-1]["actual_hours"], 2.5)
        self.assertEqual(rows, self.rows(overrides={("fixture", "Simple"): {"band": 5, "reason": "confirmed LTCG receiver", "actual_hours": 2.5}}))

    def test_metrics_distinguish_indirect_imports_and_unknown_calls(self):
        # Backward conditional loop, virtual call, imported call, unknown direct call, indirect jump.
        code = bytes.fromhex("90 75 fd ff d0 ff 15 00 00 00 00 e8 00 00 00 00 ff e0")
        metrics = ranking.instruction_metrics([(code, {7: ("__imp_known", IMAGE_REL_AMD64_REL32),
                                                       12: ("sub_1234", IMAGE_REL_AMD64_REL32)})])
        self.assertEqual(metrics, dict(conditional_branches=1, backward_branches=1,
                                      indirect_calls=1, indirect_jumps=1, unknown_callees=1, max_conditional_branches=1))
        band, _, _ = ranking.score([len(code)], ["named"], "", metrics, False, False)
        self.assertEqual(band, 3)

    def test_source_exception_handling_and_fragments_raise_the_band(self):
        metrics = ranking.instruction_metrics([])
        for text, fragments in (("try { work(); } catch (...) {}", False), ("", True)):
            band, _, _ = ranking.score([8], ["named"], text, metrics, fragments, False)
            self.assertEqual(band, 3)

    def test_many_simple_functions_do_not_become_one_complex_function(self):
        metrics = ranking.instruction_metrics([(bytes.fromhex("75 00 c3"), {})] * 25)
        self.assertEqual(metrics["conditional_branches"], 25)
        self.assertEqual(metrics["max_conditional_branches"], 1)
        band, _, _ = ranking.score([3] * 25, ["named"] * 25, "", metrics, False, False)
        self.assertEqual(band, 1)

    def test_claim_fetch_pagination_offline_and_errors(self):
        issue = dict(number=7, title="[claim] fixture: Simple", body="0x1000", state="open")
        result = subprocess.CompletedProcess([], 0, json.dumps(issue) + "\n", "")
        with patch.object(ranking.subprocess, "run", return_value=result) as run:
            claims, origin = ranking.read_claims()
            self.assertEqual(claims[0]["functions"], {"0x1000"})
            self.assertIn("GitHub:", origin)
            self.assertIn("--paginate", run.call_args.args[0])
        with patch.object(ranking.subprocess, "run", side_effect=AssertionError("network")):
            self.assertEqual(ranking.read_claims(offline=True)[0], None)
        with patch.object(ranking.subprocess, "run", side_effect=subprocess.CalledProcessError(1, "gh")):
            with self.assertRaises(subprocess.CalledProcessError):
                ranking.read_claims()
        self.write("claims.json", json.dumps([issue, dict(issue, state="closed"), dict(issue, pull_request={})]))
        claims, _ = ranking.read_claims(self.root / "claims.json")
        self.assertEqual(len(claims), 1)

    def test_untouched_fetches_open_and_closed_issues(self):
        issue = dict(number=7, title="[claim] fixture: Simple", body="0x1000", state="closed")
        result = subprocess.CompletedProcess([], 0, json.dumps(issue) + "\n", "")
        with patch.object(ranking.subprocess, "run", return_value=result) as run:
            claims, _ = ranking.read_claims(include_closed=True)
        self.assertEqual(claims[0]["state"], "closed")
        self.assertIn("state=all", run.call_args.args[0][-1])

    def test_overrides_need_reason_and_valid_band(self):
        for body in ('band = 0\nreason = "why"', 'band = 2\nreason = ""', 'band = 2\nreason = "why"\nactual_hours = -1'):
            path = self.write("override.toml", '[[unit]]\nmodule = "fixture"\nname = "Simple"\n' + body)
            with self.assertRaises(ValueError):
                ranking.read_overrides(path)

    def append_symbol(self, line):
        path = self.root / "config/fixture/symbols.txt"
        timestamp = path.stat().st_mtime_ns
        path.write_text(path.read_text() + line + "\n")
        # This fixture's selected leaf bodies have no relocations and are unchanged.
        os.utime(path, ns=(timestamp, timestamp))

    def test_ready_work_precedes_smaller_unscoped_and_generated_candidates(self):
        self.append_symbol("0x1180 0x1 ??_GOnlyDtor@Eva@XG@@UEAAPEAXI@Z kind=leaf")
        rows = self.rows()
        self.assertEqual([r["queue"] for r in rows[:2]], ["ready", "ready"])
        generated = next(r for r in rows if r["name"] == "Eva/OnlyDtor")
        self.assertTrue(generated["generated_only"])
        self.assertEqual(generated["queue"], "exploration")
        self.assertGreater(generated["setup_effort"], rows[0]["setup_effort"])
        self.assertGreater(generated["rank"], rows[0]["rank"])
        overrides = {("fixture", "Eva/OnlyDtor"): dict(band=2, reason="inspected header", scope_reviewed=True,
                                                      layout_known=True, scope_notes="known lifetime ABI", scope_functions=["0x1180"])}
        reviewed = next(r for r in self.rows(overrides=overrides) if r["name"] == "Eva/OnlyDtor")
        self.assertEqual(reviewed["queue"], "ready")

    def test_new_members_invalidate_an_old_function_scope_review(self):
        overrides = {("fixture", "Eva/NewClass"): dict(band=2, reason="old review", scope_reviewed=True,
                                                      layout_known=True, scope_notes="old member layout",
                                                      scope_functions=["0x1100"])}
        row = next(r for r in self.rows(overrides=overrides) if r["name"] == "Eva/NewClass")
        self.assertFalse(row["scope_reviewed"])
        self.assertEqual(row["queue"], "exploration")
        self.assertIn("scope review does not cover the pending functions", row["reasons"])

    def test_completed_unit_still_gets_an_extension_for_unassigned_members(self):
        self.append_symbol("0x1180 0x2 ?More@Done@XG@@QEAAHXZ kind=leaf")
        manifest = self.root / "config/fixture/units.toml"
        old = manifest.stat().st_mtime_ns
        manifest.write_text(manifest.read_text().replace('name = "Done"', 'name = "Done"\ncomplete = true'))
        os.utime(manifest, ns=(old, old))
        extension = next(r for r in self.rows(kind="extension") if r["name"] == "Done")
        self.assertEqual(extension["target_unit"], "Done")
        self.assertEqual(extension["functions"], ["0x1180"])
        self.assertEqual(extension["claim_functions"], ["0x1020", "0x1180"])
        self.assertEqual(extension["queue"], "exploration")
        claims = [dict(number=9, module="fixture", unit="alias", functions={"0x1020"})]
        rows = ranking.rank_units(["fixture"], claims, include_claimed=True)
        self.assertEqual(next(r for r in rows if r["name"] == "Done")["claims"], [9])

    def test_ambiguous_extension_never_invents_a_target_unit(self):
        manifest = self.root / "config/fixture/units.toml"
        manifest.write_text(manifest.read_text() + '\n[[unit]]\nname="alias"\nfunctions=["0x1010"]\n')
        rows = self.rows(kind="extension")
        extension = next(r for r in rows if "alias" in r["possible_owners"])
        self.assertIsNone(extension["target_unit"])
        self.assertIsNone(extension["claim_functions"])
        self.assertEqual(extension["possible_owners"], ["Simple", "alias"])
        self.assertEqual(extension["queue"], "exploration")
        claims = [dict(number=10, module="fixture", unit="alias", functions=set())]
        self.assertFalse(ranking.rank_units(["fixture"], claims, kind="extension"))

    def test_completion_and_class_recovery_are_independent(self):
        overrides = {("fixture", "Simple"): dict(band=2, reason="reviewed old scope", class_recovery="reviewed",
                                                  recovery_notes="old review"),
                     ("fixture", "Done"): dict(band=1, reason="known partial header", class_recovery="partial",
                                                recovery_notes="lifetime not recovered", behavior="read state")}
        analysis = ranking.analyze_modules(["fixture"], [], overrides)
        reports = {r["name"]: r for r in analysis["units"]}
        self.assertEqual(reports["Done"]["matching"], "verified")
        self.assertEqual(reports["Done"]["class_recovery"], "partial")
        self.assertEqual(reports["Accepted"]["matching"], "partial")
        self.assertTrue(reports["Accepted"]["manifest_complete"])
        self.assertEqual(reports["Accepted"]["class_recovery"], "unknown")
        self.assertEqual(reports["Simple"]["class_recovery"], "needs-review")
        self.assertEqual(analysis["summary"]["listed_functions_matched"], 2)
        self.assertEqual(analysis["summary"]["matched_bytes"], 2)

    def test_blockers_cost_effort_and_require_an_explicit_review(self):
        overrides = {("fixture", "Simple"): dict(band=5, reason="known dependency", blockers=["LTCG"],
                                                  iterations=2, elapsed_hours=0.25,
                                                  discoveries=["receiver remains live"], deferred_reason="needs toolchain work")}
        row = next(r for r in self.rows(overrides=overrides) if r["kind"] == "existing" and r["name"] == "Simple")
        self.assertEqual(row["queue"], "blocked")
        self.assertEqual(row["dependency_effort"], 3)
        self.assertEqual(row["elapsed_hours"], 0.25)
        self.assertEqual(row["iterations"], 2)
        for extra in ('scope_reviewed=true', 'iterations=-1', 'discoveries=[1]', 'elapsed_hours=inf',
                      'class_recovery="reviewed"', 'deferred_reason=""', 'behavior=1', 'recovery_notes=1', 'scope_notes=[]'):
            path = self.write("review.toml", '[[unit]]\nmodule="fixture"\nname="Simple"\nband=2\nreason="evidence"\n'+extra)
            with self.assertRaises(ValueError):
                ranking.read_overrides(path)

    def test_ready_units_with_deferred_reason_but_no_blockers_are_flagged(self):
        overrides = {("fixture", "Simple"): dict(band=2, reason="partial", deferred_reason="needs evidence")}
        analysis = ranking.analyze_modules(["fixture"], [], overrides)
        row = next(r for r in analysis["candidates"] if r["kind"] == "existing" and r["name"] == "Simple")
        self.assertEqual(row["queue"], "ready")
        self.assertTrue(row["deferred_without_blockers"])
        self.assertTrue(row["reasons"][0].startswith("deferred without blockers"))
        self.assertEqual(analysis["summary"]["ready_deferred_without_blockers"], 1)
        overrides[("fixture", "Simple")]["blockers"] = ["evidence"]
        analysis = ranking.analyze_modules(["fixture"], [], overrides)
        row = next(r for r in analysis["candidates"] if r["kind"] == "existing" and r["name"] == "Simple")
        self.assertEqual(row["queue"], "blocked")
        self.assertFalse(row["deferred_without_blockers"])
        self.assertEqual(analysis["summary"]["ready_deferred_without_blockers"], 0)

    def test_report_is_local_and_never_uses_claim_availability_as_completion(self):
        argv = ["rank_units.py", "--report", "--json", "--limit", "0", "--overrides", str(self.root / "none.toml")]
        with patch.object(sys, "argv", argv), patch.object(ranking, "read_claims", side_effect=AssertionError("network")), redirect_stdout(StringIO()) as out:
            ranking.main()
        result = json.loads(out.getvalue())
        done = next(r for r in result["units"] if r["name"] == "Done")
        self.assertEqual(done["matching"], "verified")
        self.assertEqual(done["class_recovery"], "unknown")

    def test_cli_json_offline_is_explicit_and_contains_no_bytes(self):
        argv = ["rank_units.py", "--offline", "--json", "--limit", "0", "--overrides", str(self.root / "none.toml")]
        with patch.object(sys, "argv", argv), redirect_stdout(StringIO()) as out:
            ranking.main()
        result = json.loads(out.getvalue())
        self.assertEqual(result["total_candidates"], 2)
        self.assertEqual(result["summary"]["queues"]["exploration"], 2)
        self.assertIn("unchecked", result["claims_source"])
        self.assertTrue(all(r["availability"] == "unverified" for r in result["units"]))
        self.assertNotIn("disassembly", result)


if __name__ == "__main__":
    unittest.main()

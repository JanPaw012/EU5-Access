"""Focused tests for inventory classification and fail-closed update comparison."""
import unittest

from eu5_gui_catalog import Declarations, apply_evidence, fingerprint, surfaces
from eu5_gui_contracts import Refusal, checked_parse, reference_functions
from eu5_gui_update import compare_gui, compare_rtti, recheck_queue


OLD = "a" * 64
NEW = "b" * 64
CORE = "c" * 64
WINDOW = "game/main_menu/gui/window.gui"
TYPES = "jomini/main_menu/gui/shared/types.gui"


def report(rows, sha=OLD, refused=()):
    return {"kind": "EU5GuiCatalog", "schema": 1, "exe_sha256": sha,
            "files": {WINDOW: {"status": "parsed", "sha256": OLD},
                      **{file: {"status": "refused"} for file in refused}},
            "rows": rows, "unlinked_evidence": []}


def item(number=1, dependency=None):
    return {"id": f"window#{number}", "identity": "window", "source": WINDOW,
            "name": "front", "declared_type": "window", "phase": "main_menu", "group": "window_candidate",
            "dependency_gaps": [], "declaration_sha256": OLD,
            "dependencies_sha256": fingerprint(dependency)}


def rtti(address, base_names=None):
    return {"kind": "EU5GuiTypeCandidates", "schema": 1, "status": "candidate_only", "snapshot_stable": True,
            "sha256_before": OLD, "sha256_after": OLD, "required_role_count": 1,
            "types": [{"role": "window", "exact_type_name": "Window",
                       "base_names": base_names or ["Window"], "primary_vtable_rva": address}]}


class GuiCatalogTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.ck = reference_functions()

    def parse(self, text):
        return checked_parse(self.ck, text)

    def test_only_use_of_type_is_window_and_named_child_is_embedded(self):
        entries = self.parse('types w { type reusable = window { name = default } } '
                             'reusable = { name = top window = { name = modal } window = {} }')
        declarations = Declarations({WINDOW: entries}, self.ck["walk"])
        rows = surfaces(WINDOW, entries, declarations)
        self.assertEqual([(row[3], row[5]) for row in rows],
                         [("top", "window_candidate"), ("modal", "embedded_panel")])
        self.assertEqual(rows[1][1], ("top",))

    def test_local_type_and_transitive_using_have_separate_dependencies(self):
        source = self.parse('types t { local_type view = window {} } view = { using = layout }')
        shared = 'template layout { using = inner } template inner { size = { 1 2 } }'
        one = Declarations({WINDOW: source, TYPES: self.parse(shared)}, self.ck["walk"])
        same = Declarations({WINDOW: source, TYPES: self.parse("# line\n" + shared)}, self.ck["walk"])
        two = Declarations({WINDOW: source, TYPES: self.parse(shared.replace("1 2", "1 3"))}, self.ck["walk"])
        deps = one.dependencies(WINDOW, source[-1])
        self.assertEqual(len(deps[0]), 3)
        self.assertEqual(deps, same.dependencies(WINDOW, source[-1]))
        self.assertNotEqual(deps, two.dependencies(WINDOW, source[-1]))
        diff = compare_gui(report([item(dependency=deps)]),
                           report([item(dependency=two.dependencies(WINDOW, source[-1]))], NEW))
        self.assertEqual(diff["changes"][0]["details"], ["type_or_template_dependency_changed"])

    def test_ambiguous_template_and_missing_using_are_reported(self):
        source = self.parse('window = { using = shared using = missing }')
        provider = self.parse('template shared {}')
        decl = Declarations({WINDOW: source, TYPES: provider, "other.gui": provider}, self.ck["walk"])
        _, gaps = decl.dependencies(WINDOW, source[0])
        self.assertEqual({gap[0] for gap in gaps}, {"ambiguous_definition", "unresolved_using"})

    def test_bad_file_and_duplicate_anchor_cannot_masquerade_as_removal_or_match(self):
        with self.assertRaises(Refusal):
            self.parse("window = {")
        before = report([item()])
        diff = compare_gui(before, report([], NEW, [WINDOW]))
        self.assertEqual((diff["status"], diff["changes"][0]["status"]), ("partial", "unobservable"))
        diff = compare_gui(before, report([item(), item(2)], NEW))
        self.assertEqual(diff["changes"][0]["status"], "ambiguous")

    def test_changes_report_added_and_removed_independently(self):
        new = {**item(), "identity": "new", "id": "new#1"}
        diff = compare_gui(report([item()]), report([new], NEW))
        self.assertEqual(diff["counts"], {"added": 1, "removed": 1})
        self.assertEqual(compare_gui(report([item()]), report([item()]))["unchanged_rows"], 1)

    def test_historical_coverage_requires_exact_exe_and_core_and_unique_anchor(self):
        manifest = [{"id": "front", "title": "Front", "anchor": {"source": WINDOW, "name": "front"},
                     "evidence": [{"exe_sha256": OLD, "core_sha256": CORE,
                                   "operations": {"open": "confirmed", "read": "confirmed",
                                                  "navigate": "confirmed", "actions": "missing", "return": "confirmed"}}]}]
        row = item()
        for exe, core, status in [(OLD, CORE, "partial"), (NEW, CORE, "requires_recheck"),
                                  (OLD, None, "requires_recheck"), (OLD, NEW, "requires_recheck")]:
            self.assertFalse(apply_evidence([row], manifest, exe, core))
            self.assertEqual(row["coverage"]["status"], status)
        self.assertEqual(apply_evidence([row, item(2)], manifest, OLD, CORE)[0]["reason"], "anchor_ambiguous")
        self.assertEqual(row["coverage"]["status"], "undocumented")
        conflicting = apply_evidence([row], [manifest[0], {**manifest[0], "id": "second"}], OLD, CORE)
        self.assertEqual([entry["reason"] for entry in conflicting], ["conflicting_evidence_anchor"] * 2)
        self.assertEqual(row["coverage"]["status"], "undocumented")

    def test_rtti_movement_hierarchy_and_refusal_are_distinct(self):
        self.assertEqual(compare_rtti(rtti(1), rtti(2))["changes"][0]["status"], "primary_vtable_moved")
        self.assertEqual(compare_rtti(rtti(1), rtti(1, ["Window", "Base"]))["changes"][0]["status"],
                         "type_or_hierarchy_changed")
        failed = compare_rtti(rtti(1), {"status": "refused", "refusals": [{"reason": "missing_type"}]})
        self.assertEqual((failed["status"], failed["changes"]), ("refused", []))

    def test_exe_change_queues_runtime_even_with_equal_static_declarations(self):
        row = {**item(), "coverage": {"id": "front", "title": "Front", "status": "confirmed"}}
        before, after = report([row]), report([row], NEW)
        gui = compare_gui(before, after)
        queue = recheck_queue(after, gui, compare_rtti(rtti(1), rtti(1)), before)
        self.assertEqual(queue[0]["reasons"], ["runtime_contract_needs_recheck"])


if __name__ == "__main__":
    unittest.main()

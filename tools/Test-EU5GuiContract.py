"""Focused offline reader/expansion/pairing regression tests; no game required."""
import argparse
import json
import pathlib
import tempfile
import unittest

from eu5_gui_contracts import (BUTTON, TEXTBOX, PROPERTY_GROUPS, Expansion, Refusal,
    Scene, align, alignment_report, checked_parse, compare_subtree, literal,
    reference_functions, sha)


class Contracts(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.ck = reference_functions()

    def expansion(self, source):
        # Only own fixture declarations are written, never game data.
        folder = tempfile.TemporaryDirectory(prefix='eu5-gui-contract-fixture-')
        self.addCleanup(folder.cleanup)
        path = pathlib.Path(folder.name)
        (path / 'fixture.gui').write_text(source, encoding='utf-8')
        return Expansion(path, ['fixture.gui'])

    def test_parse_balanced_quotes_and_reject_unfinished(self):
        self.assertTrue(checked_parse(self.ck, 'widget = { text = "#{}" } # comment'))
        for text in ['widget = { text = "unfinished"', 'widget = {} }',
                     'widget = { text = "unfinished }', 'widget =']:
            with self.subTest(text=text), self.assertRaises(Refusal):
                checked_parse(self.ck, text)

    def test_inheritance_using_override_and_empty_override(self):
        ex = self.expansion('template mix { block "slot" { textbox = { text = "default" } } } '
            'type textbox = ubertextbox {} type base = uberbutton { using = mix } '
            'type derived = base { name = "base" }')
        body = checked_parse(ex.ck, 'instance = { name = "instance" '
            'blockoverride "slot" { textbox = { text = "replacement" } } }')[0]['body']
        built = ex.build('derived', body, 'fixture.gui')
        self.assertEqual(ex.ck['attribute'](built, 'name'), 'instance')
        self.assertEqual(ex.ck['attribute'](built['children'][0], 'text'), 'replacement')
        empty = checked_parse(ex.ck, 'instance = { blockoverride "slot" {} }')[0]['body']
        self.assertEqual(ex.build('derived', empty, 'fixture.gui')['children'], [])

    def test_missing_template_and_unknown_child_refuse(self):
        for source in ['type derived = uberbutton { using = absent }',
                       'type derived = uberbutton { mystery_widget = {} }']:
            with self.subTest(source=source):
                ex = self.expansion(source)
                with self.assertRaises(Refusal):
                    ex.build('derived', [], 'fixture.gui')

    def test_duplicate_used_definition_refuses(self):
        ex = self.expansion('template repeated {} template repeated {} '
                            'type derived = uberbutton { using = repeated }')
        with self.assertRaisesRegex(Refusal, 'ambiguous_definition'):
            ex.build('derived', [], 'fixture.gui')

    def test_missing_repeat_wrong_class_are_not_exact(self):
        for actual in [[], [TEXTBOX, TEXTBOX], ['CPdxGuiIcon']]:
            with self.subTest(actual=actual):
                result = alignment_report([TEXTBOX], actual)
                self.assertFalse(result['exact'])
                self.assertGreater(result['cost_tenths'], 0)

    def test_all_optimal_assignments_retained(self):
        for count, expected_cost in [(5, 10), (7, 3)]:
            cost, paths = align([BUTTON] * 6, [BUTTON] * count)
            self.assertEqual(cost, expected_cost)
            self.assertEqual(len(paths), 6)
        self.assertEqual(align([TEXTBOX] * 2, [TEXTBOX] * 2), (0, (((0, 0), (1, 1)),)))

    def test_credits_raw_order_is_not_exact(self):
        result = alignment_report([TEXTBOX, BUTTON], [BUTTON, TEXTBOX])
        self.assertEqual(result['cost_tenths'], 30)
        self.assertEqual(result['optimal_assignments'], 2)
        self.assertFalse(result['exact'])

    def test_alignment_limits_refuse(self):
        with self.assertRaisesRegex(Refusal, 'size_limit'):
            align([BUTTON] * 65, [])
        with self.assertRaisesRegex(Refusal, 'variant_limit'):
            align([BUTTON] * 18, [BUTTON] * 9)

    def test_literal_public_localization(self):
        self.assertEqual(literal('l_polish:\n LABEL:0 "Public label"', 'LABEL'), 'Public label')
        for source in ['l_polish:\n OTHER: "x"', 'l_polish:\n LABEL: "a"\n LABEL: "b"',
                       'l_english:\n LABEL: "x"', 'l_polish:\n LABEL: "[Model.GetValue]"']:
            with self.subTest(source=source), self.assertRaises(Refusal):
                literal(source, 'LABEL')

    def scene(self, nodes):
        folder = tempfile.TemporaryDirectory(prefix='eu5-gui-scene-fixture-')
        self.addCleanup(folder.cleanup)
        sample = pathlib.Path(folder.name) / 'scene.json'
        sample.write_text(json.dumps(dict(Complete=True, SceneTree=dict(
            Complete=True, Rejected=0, Nodes=nodes))), encoding='utf-8')
        return Scene(sample)

    def test_archive_uniqueness_parent_and_counts(self):
        node = dict(Address=1, Parent=0, Name='root', Type=BUTTON, Text=None,
                    ChildCount=0, ChildrenVerified=True)
        with self.assertRaisesRegex(Refusal, 'duplicate_archive_address'):
            self.scene([node, node])
        scene = self.scene([node, dict(node, Address=2)])
        with self.assertRaisesRegex(Refusal, 'duplicate_anchor'):
            scene.anchor('root')
        scene = self.scene([dict(node, Parent=99)])
        with self.assertRaisesRegex(Refusal, 'missing_parent'):
            scene.ancestors(scene.nodes[1])
        scene = self.scene([dict(node, ChildCount=1)])
        with self.assertRaisesRegex(Refusal, 'unverified_children'):
            scene.verified(scene.nodes[1])

    def test_structure_comparison_does_not_read_text(self):
        class NoPayload(dict):
            def __getitem__(self, key):
                if key in ('Text', 'Name'):
                    raise AssertionError('payload read while matching structure')
                return super().__getitem__(key)
        ex = self.expansion('type button = uberbutton {} type textbox = ubertextbox {}')
        source = dict(type='button', attrs=[], children=[dict(type='textbox', attrs=[], children=[])])
        outer = NoPayload(Address=1, Type=BUTTON)
        child = NoPayload(Address=2, Type=TEXTBOX)
        scene = object.__new__(Scene)
        scene.children = {1: [child]}
        self.assertTrue(compare_subtree(ex, source, scene, outer)['exact'])
        scene.children[1].append(NoPayload(Address=3, Type=TEXTBOX))
        self.assertFalse(compare_subtree(ex, source, scene, outer)['exact'])

    def test_profile_classes_do_not_widen_default(self):
        ex = self.expansion('type box = ubervbox {}')
        from eu5_gui_contracts import CLASSES
        extended = Expansion(ex.game_root, ['fixture.gui'], classes=dict(CLASSES, ubervbox='CPdxGuiUberVBoxLayout'))
        node = dict(type='box', attrs=[], children=[])
        self.assertEqual(extended.class_name(node), 'CPdxGuiUberVBoxLayout')
        with self.assertRaisesRegex(Refusal, 'unclassified_root'):
            ex.class_name(node)

    def test_mods_profile_preserves_ambiguity_without_text(self):
        from eu5_gui_mods_profile import inspect_mods
        class NoText(dict):
            def __getitem__(self, key):
                if key == 'Text':
                    raise AssertionError('archived payload read')
                return super().__getitem__(key)
        def node(address, parent, name, kind, count):
            return NoText(Address=address, Parent=parent, Name=name, Type=kind,
                          ChildCount=count, ChildrenVerified=True)
        root = node(1, 0, '_root_', 'CPdxGuiWidget', 2)
        panel = node(2, 1, 'mainmenu_panel', 'widget', 1)
        button = node(3, 2, 'mods_gui_button', BUTTON, 0)
        window = node(4, 1, 'mods_gui', 'CPdxGuiWindow', 0)
        scene = object.__new__(Scene)
        scene.nodes = {n['Address']:n for n in [root,panel,button,window]}
        scene.children = {0:[root], 1:[panel,window], 2:[button]}
        class Unexpanded:
            ck = {'walk': lambda rows: rows}
            def entries(self, scope):
                return [dict(key='window', value=None, body=[dict(key='name',value='mods_gui')])]
            def build(self, *args):
                raise Refusal('missing_fixture_template')
        report = inspect_mods(Unexpanded(), scene)
        self.assertTrue(report['button_variants']['structural_comparison']['ambiguous'])
        self.assertFalse(report['controls'][0]['subtree_exact'])
        self.assertEqual(report['archived_text_reads'], 0)
        self.assertEqual(report['controls'][0]['expansion_refusal'], 'missing_fixture_template')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', required=True, type=pathlib.Path)
    args = parser.parse_args()
    result = unittest.TextTestRunner(verbosity=2).run(unittest.defaultTestLoader.loadTestsFromTestCase(Contracts))
    files = [pathlib.Path(__file__), pathlib.Path(__file__).with_name('eu5_gui_contracts.py'),
             pathlib.Path(__file__).with_name('Inspect-EU5GuiContract.py'),
             pathlib.Path(__file__).with_name('eu5_gui_mods_profile.py')]
    report = dict(kind='EU5GuiContractOfflineTests', tests=result.testsRun,
                  failures=len(result.failures), errors=len(result.errors), success=result.wasSuccessful(),
                  tool_sha256={p.name: sha(p) for p in files}, process_reads=0, game_start=0)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    return 0 if result.wasSuccessful() else 1


if __name__ == '__main__':
    raise SystemExit(main())

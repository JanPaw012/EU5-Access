"""Offline CK3 guimap experiment on four public EU5 menu buttons.

Executes only reviewed, hash-pinned definitions from the saved guimap source.
CK3 Access: copyright (c) 2026 aradix85, MIT; the full notice is retained in
build/reports/ck3-access-review-20261024/LICENSE.txt beside the source.
No reference imports, process access, input, game calls, or game-file writes.
"""
from __future__ import annotations

import ast
import hashlib
import importlib.util
import json
import pathlib
import re
import time

ROOT = pathlib.Path(__file__).resolve().parents[1]
GAME = pathlib.Path('C:/Program Files (x86)/Steam/steamapps/common/Europa Universalis V')
REVIEW = ROOT/'build/reports/ck3-access-review-20261024'
EXPECTED_EXE = 'c0db888da5e132cd6ab50c2c531c7cae419488bea0054cf8ac348616332683ef'
FILES = [
    'game/loading_screen/gui/shared/defaults.gui',
    'game/loading_screen/gui/tooltip.gui',
    'game/loading_screen/gui/shared/sounds.gui',
    'game/loading_screen/gui/textformatting.gui',
    'game/loading_screen/gui/preload/fonts.gui',
    'game/main_menu/gui/shared/main_menu_buttons.gui',
    'game/main_menu/gui/shared/frontend_templates.gui',
    'game/main_menu/gui/frontend_mainview.gui',
]
CLASSES = {'uberbutton': 'CPdxGuiUberButton', 'ubertextbox': 'CPdxGuiUberTextbox'}
PROPERTY_GROUPS = {'action_tooltip', 'buttonText', 'frame_grid', 'modify_texture',
                   'size', 'spriteborder', 'state'}
LABELS = ['Osi\u0105gni\u0119cia', 'Ustawienia', 'Tw\u00f3rcy', 'Wyjd\u017a']
KEYS = ['ACHIEVEMENTS_LABEL', 'SETTINGS', 'CREDITS', 'QUIT']
NAMES = [None, 'settings_button', 'credits_button', 'exit_button']


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def reference_functions():
    manifest = json.loads((REVIEW/'sources.json').read_text(encoding='utf-8-sig'))
    assert manifest['commit'] == 'ceb082e5b4913d263ad33cfb089235533375b71e'
    wanted = {'tools/ck3/guimap.py', 'LICENSE'}
    hashes = {}
    for entry in manifest['files']:
        if entry['path'] in wanted:
            path = REVIEW/entry['local']
            assert sha(path).upper() == entry['sha256'].upper()
            hashes[entry['path']] = sha(path)
    assert hashes.keys() == wanted
    # No module-level imports, discovery, main, or path configuration is run.
    source = REVIEW/'tools__ck3__guimap.py.txt'
    allowed = {'GuiError', 'Templates', 'tokens', '_entry', 'parse', '_block',
               '_want', '_skip_equals', '_body', '_one', 'read', 'walk',
               'type_table', '_inline_using', '_fill_blocks', '_flattened',
               'root_finder', 'attribute'}
    selected = []
    found = set()
    for node in ast.parse(source.read_text(encoding='utf-8-sig')).body:
        if isinstance(node, (ast.FunctionDef, ast.ClassDef)) and node.name in allowed:
            selected.append(node)
            found.add(node.name)
        elif isinstance(node, ast.Assign) and len(node.targets) == 1 and isinstance(node.targets[0], ast.Name):
            if node.targets[0].id in ('TOKEN', 'MAX_DEPTH'):
                selected.append(node)
    assert found == allowed
    module = ast.Module(body=[ast.ImportFrom(module='__future__', names=[ast.alias(name='annotations')], level=0)]
                       + selected, type_ignores=[])
    ast.fix_missing_locations(module)
    namespace = {'re': re, 'pathlib': pathlib, '__name__': 'reviewed_ck3_guimap_subset'}
    exec(compile(module, str(source), 'exec'), namespace)
    return namespace, hashes


def checked_parse(ck, text):
    # The reference recursive parser accepts EOF inside a block. Add a guard
    # around it; quoted braces are tokens of kind string, not punctuation.
    balance = 0
    for kind, token, _ in ck['tokens'](text):
        if kind == 'punct' and token in ('{', '}'):
            balance += 1 if token == '{' else -1
            if balance < 0:
                raise ValueError('unbalanced close')
    if balance:
        raise ValueError('unbalanced open')
    return ck['parse'](text)


def checked_read(ck, path):
    return checked_parse(ck, pathlib.Path(path).read_text(encoding='utf-8-sig'))


def direct(entry, key):
    return next((e['value'] for e in reversed(entry.get('body') or []) if e['key'] == key), None)


def live_fragment():
    source = ROOT/'build/reports/20260927-142039-520-scene-tree.json'
    report = json.loads(source.read_text(encoding='utf-8-sig'))
    scene = report['SceneTree']
    assert report['Complete'] and scene['Complete'] and not scene['Rejected']
    by_parent = {}
    node_map = {}
    for node in scene['Nodes']:
        by_parent.setdefault(node['Parent'], []).append(node)
        node_map[node['Address']] = node
    settings = [n for n in scene['Nodes'] if n['Name'] == 'settings_button']
    assert len(settings) == 1
    at, ancestry, seen = settings[0], [], set()
    while at['Parent']:
        assert at['Address'] not in seen
        seen.add(at['Address'])
        at = node_map[at['Parent']]
        ancestry.append(at['Name'])
    assert 'mainmenu_panel' in ancestry
    buttons = by_parent[settings[0]['Parent']]
    assert len(buttons) == 4
    def check(node):
        children = by_parent.get(node['Address'], [])
        assert node['ChildrenVerified'] and len(children) == node['ChildCount']
        for child in children:
            check(child)
    for node in buttons:
        check(node)
    return source, buttons, by_parent


def main():
    start = time.perf_counter()
    assert sha(GAME/'binaries/eu5.exe') == EXPECTED_EXE
    ck, reference_hashes = reference_functions()
    input_hashes = {p: sha(GAME/p) for p in FILES}
    ck['read'] = lambda path: checked_read(ck, path)
    # Import only our previous reviewed offline aligner. Its main guard prevents
    # the preceding experiment from running or replacing its receipt.
    previous = ROOT/'tools/Study-EU5MenuPairing-20261024.py'
    spec = importlib.util.spec_from_file_location('own_offline_alignment', previous)
    own = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(own)
    align = own.align
    rows = [('explicit', path, str(GAME/path)) for path in FILES]
    table, local = ck['type_table'](rows)
    # Refuse duplicated definitions used by this closure: do not assume EU5
    # load order from CK3's directory traversal or silently choose a winner.
    definitions = {}
    for _, scope, path in rows:
        for e in ck['walk'](ck['read'](path)):
            if e['key'] in ('type', 'template'):
                definitions.setdefault(e['arg'], []).append(scope)
    used = set()
    class TraceTemplates(ck['Templates']):
        def look_up(self, name, scope):
            result = super().look_up(name, scope)
            if result:
                assert len(definitions.get(name, [])) <= 1 or (scope, name) in local
                used.add((name, result['file']))
            return result
    templates = TraceTemplates(table, local)
    root = ck['root_finder'](table)
    entries = ck['read'](str(GAME/FILES[-1]))
    holders = [[e for e in p['body'] or [] if e['key'] == 'button_wax']
               for p in ck['walk'](entries) if p['body'] is not None]
    holders = [h for h in holders if len(h) == 4 and any(direct(e, 'name') == 'settings_button' for e in h)]
    assert len(holders) == 1
    skipped = set()
    visited_properties = set()
    block_names = set()
    override_names = set()
    def build(key, body, scope, overrides=None, depth=0):
        if depth > 35:
            raise ValueError('expansion depth limit')
        flat, effective = ck['_flattened'](key, body, scope, templates, overrides)
        override_names.update(effective)
        for entry, _ in ck['_inline_using'](templates.inherited(key, scope) + [(e, scope) for e in body], templates):
            if entry['key'] == 'block':
                block_names.add(entry['arg'])
        attrs = [(e['key'], e['value']) for e, _ in flat if e['body'] is None]
        out = dict(type=key, attrs=attrs, children=[])
        for entry, where in flat:
            if entry['body'] is None:
                continue
            if entry['key'] == 'tooltipwidget':
                skipped.add('tooltipwidget')
                continue
            child = build(entry['key'], entry['body'], where, effective, depth+1)
            if root(entry['key']) in CLASSES:
                out['children'].append(child)
            else:
                if entry['key'] not in PROPERTY_GROUPS:
                    raise ValueError('unclassified property/widget: '+str(entry['key']))
                visited_properties.add(entry['key'])
                out['children'].extend(child['children'])
        return out
    disk = [build(e['key'], e['body'], FILES[-1]) for e in holders[0]]
    sample, live, by_parent = live_fragment()
    cost, variants = align([CLASSES[root(n['type'])] for n in disk], [n['Type'] for n in live])
    assert cost == 0 and len(variants) == 1
    result = []
    for i, j in variants[0]:
        source, built = disk[i], live[j]
        children = by_parent.get(built['Address'], [])
        c, paths = align([CLASSES[root(n['type'])] for n in source['children']], [n['Type'] for n in children])
        result.append(dict(position=j, menu_id=6+j, declaration_name=ck['attribute'](source, 'name'),
                           runtime_name=built['Name'], declaration_text_key=ck['attribute'](source, 'text'),
                           expected_public_text=LABELS[j], runtime_text=[n['Text'] for n in children],
                           disk_child_classes=[CLASSES[root(n['type'])] for n in source['children']],
                           runtime_child_classes=[n['Type'] for n in children], child_cost_tenths=c,
                           optimal_child_assignments=len(paths),
                           child_declaration_text=[ck['attribute'](n, 'text') for n in source['children']]))
        assert c == 0 and len(paths) == 1 and len(children) == 1
        assert not source['children'][0]['children'] and not by_parent.get(children[0]['Address'])
        assert result[-1]['declaration_name'] == built['Name'] == NAMES[j]
        assert result[-1]['declaration_text_key'] == KEYS[j]
        assert result[-1]['runtime_text'] == [LABELS[j]]
    # Inherited textbox has no own text key: leave that gap visible rather
    # than pretending guimap evaluated the engine's buttonText propagation.
    assert all(r['child_declaration_text'] == [None] for r in result)
    checks = []
    def fixture(text):
        parsed = ck['parse'](text)
        fixture_table = {e['arg']: dict(parent=e['value'], body=e['body'] or [], file='fixture', layer='fixture')
                         for e in parsed if e['key'] in ('type', 'template')}
        fixture_templates = ck['Templates'](fixture_table, {})
        body = next(e['body'] for e in parsed if e['key'] == 'sample')
        return ck['_flattened']('derived', body, 'fixture', fixture_templates, None)[0]
    flat = fixture('template mix { block "slot" { text = "default" } } '
                   'type base = uberbutton { using = mix } '
                   'type derived = base { name = "base" } '
                   'sample = { name = "instance" blockoverride "slot" { text = "replacement" } }')
    assert [(e['key'], e['value']) for e, _ in flat] == [('text', 'replacement'), ('name', 'base'), ('name', 'instance')]
    checks.append('inheritance + using + override at slot + scalar order')
    flat = fixture('type derived = uberbutton { block "slot" { text = "default" } } '
                   'sample = { blockoverride "slot" {} }')
    assert not flat
    checks.append('empty override removes default content')
    assert ck['parse']('widget = { text = "unfinished"')[0]['body']
    for bad in ['widget = { text = "unfinished"', 'widget = {} }']:
        try:
            checked_parse(ck, bad)
        except ValueError:
            pass
        else:
            raise AssertionError('unbalanced input accepted by wrapper')
    assert checked_parse(ck, 'widget = { text = "#{}" }')
    checks.append('reference EOF accepts incomplete block; guarded for game inputs')
    assert ck['tokens']('text = "#{}"')[2][0] == 'string'
    # Structural losses or additions must remain visible, even when the
    # alignment has one empty mapping or a cheap REPEAT.
    negative = {}
    for name, altered in [('missing_child', []), ('repeated_child', ['CPdxGuiUberTextbox']*2),
                          ('wrong_class', ['CPdxGuiIcon'])]:
        c, paths = align(['CPdxGuiUberTextbox'], altered)
        assert c > 0
        negative[name] = dict(cost_tenths=c, optimal_assignments=len(paths), exact=False)
    # Names/order cannot detect a swap of same-class, same-shape children.
    c, paths = align(['CPdxGuiUberTextbox']*2, ['CPdxGuiUberTextbox']*2)
    assert c == 0 and len(paths) == 1
    checks.append('same-shape swap remains structurally indistinguishable')
    unknown = ck['parse']('type derived = uberbutton { using = absent } sample = {}')
    tiny = {'derived': dict(parent='uberbutton', body=unknown[0]['body'], file='fixture', layer='fixture')}
    try:
        ck['_flattened']('derived', [], 'fixture', ck['Templates'](tiny, {}), None)
    except ck['GuiError']:
        checks.append('missing template refuses expansion')
    else:
        raise AssertionError('missing template accepted')
    # Recheck all used on-disk inputs before publication.
    assert input_hashes == {p: sha(GAME/p) for p in FILES}
    receipt = dict(kind='EU5MenuExpansionOffline20261024', reference_commit='ceb082e5b4913d263ad33cfb089235533375b71e',
                   reference_sha256=reference_hashes, exe_sha256=EXPECTED_EXE, sample_sha256=sha(sample),
                   tool_sha256=sha(pathlib.Path(__file__)), aligner_sha256=sha(previous),
                   gui_sha256=input_hashes, templates_used=[dict(name=n, file=p) for n, p in sorted(used)],
                   skipped=sorted(skipped), property_groups=sorted(visited_properties),
                   blocks=sorted(block_names), overrides=sorted(override_names),
                   anchor_uses_name=True, alignment_uses_names=False, result=result,
                   checks=checks, negative=negative, exact_widgets=8, expected_widgets=8,
                   offline_total_seconds=round(time.perf_counter()-start, 6),
                   limits=['explicit vanilla file set; engine load order not inferred',
                           'deferred tooltipwidget excluded', 'no buttonText text propagation evaluation',
                           'archive state is not current visibility or activation proof'])
    dest = ROOT/'build/reports/ck3-menu-expansion-offline-20261024.json'
    dest.write_text(json.dumps(receipt, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
    print(json.dumps(receipt, ensure_ascii=True, indent=2))


if __name__ == '__main__':
    main()

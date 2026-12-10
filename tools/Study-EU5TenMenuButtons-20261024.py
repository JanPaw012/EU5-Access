"""Bounded offline extension: ten menu shells, nine plain captions, Continue refusal.

Uses the reviewed CK3 subset through our earlier wrapper (MIT notice and source
hashes checked there). Never reads a process or logs save/account/editor values.
"""
import ast
import importlib.util
import json
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parents[1]


def load(name, file):
    spec = importlib.util.spec_from_file_location(name, ROOT/'tools'/file)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main():
    ex = load('expansion', 'Study-EU5MenuExpansion-20261024.py')
    align = load('pairing', 'Study-EU5MenuPairing-20261024.py').align
    # Load only the previously reviewed literal reader, without its old run.
    reader = ROOT/'tools/Study-EU5MenuLocalizedKeys-20261024.py'
    fn = next(n for n in ast.parse(reader.read_text()).body
              if isinstance(n, ast.FunctionDef) and n.name == 'one')
    ns = {'re': re}
    exec(compile(ast.Module(body=[fn], type_ignores=[]), str(reader), 'exec'), ns)
    one = ns['one']
    assert ex.sha(ex.GAME/'binaries/eu5.exe') == ex.EXPECTED_EXE
    ck, reference = ex.reference_functions()
    ck['read'] = lambda p: ex.checked_read(ck, p)
    hashes = {p: ex.sha(ex.GAME/p) for p in ex.FILES}
    rows = [('explicit', p, str(ex.GAME/p)) for p in ex.FILES]
    table, local = ck['type_table'](rows)
    definitions = {}
    for _, scope, path in rows:
        for e in ck['walk'](ck['read'](path)):
            if e['key'] in ('type', 'template'):
                definitions.setdefault(e['arg'], []).append(scope)
    used = set()
    class Traced(ck['Templates']):
        def look_up(self, name, scope):
            found = super().look_up(name, scope)
            if found:
                assert len(definitions.get(name, [])) <= 1 or (scope, name) in local
                used.add((name, found['file']))
            return found
    templates = Traced(table, local)
    root = ck['root_finder'](table)
    entries = ck['read'](str(ex.GAME/ex.FILES[-1]))
    groups = [[e for e in p['body'] or [] if e['key'] == 'button_wax']
              for p in ck['walk'](entries) if p['body'] is not None]
    upper = [g for g in groups if len(g) == 6 and any(ex.direct(e, 'name') == 'single_player_button' for e in g)]
    lower = [g for g in groups if len(g) == 4 and any(ex.direct(e, 'name') == 'settings_button' for e in g)]
    assert len(upper) == len(lower) == 1
    disk_groups = [upper[0], lower[0]]
    sample = ROOT/'build/reports/20260927-142039-520-scene-tree.json'
    assert ex.sha(sample) == '42b04c7e1a7cb00abaa16a6ca914c25554d88cb059548e3702a183cc7e671ab4'
    archive = json.loads(sample.read_text(encoding='utf-8-sig'))
    scene = archive['SceneTree']
    assert archive['Complete'] and scene['Complete'] and not scene['Rejected']
    nodes = {n['Address']: n for n in scene['Nodes']}
    children = {}
    for n in scene['Nodes']:
        children.setdefault(n['Parent'], []).append(n)
    def anchored(name, count):
        matches = []
        for candidate in nodes.values():
            if candidate['Name'] != name:
                continue
            at, ancestors, seen = candidate, [], set()
            while at['Parent']:
                assert at['Address'] not in seen
                seen.add(at['Address'])
                at = nodes[at['Parent']]
                ancestors.append(at)
            if sum(n['Name'] == 'mainmenu_panel' for n in ancestors) == 1:
                matches.append((candidate, ancestors))
        assert len(matches) == 1
        candidate, ancestors = matches[0]
        all_siblings = children[candidate['Parent']]
        siblings = [n for n in all_siblings if n['Type'] == 'CPdxGuiUberButton']
        excluded = [n['Type'] for n in all_siblings if n['Type'] != 'CPdxGuiUberButton']
        assert len(siblings) == count
        return siblings, next(n['Address'] for n in ancestors if n['Name'] == 'mainmenu_panel'), excluded
    top, panel1, top_excluded = anchored('single_player_button', 6)
    bottom, panel2, bottom_excluded = anchored('settings_button', 4)
    assert panel1 == panel2
    assert top_excluded == ['?$CPdxGuiUberWidget@VCPdxGuiWidget'] and not bottom_excluded
    upper_holders = [p for p in ck['walk'](entries)
                     if p['body'] is not None and upper[0][0] in p['body']]
    assert len(upper_holders) == 1
    assert sum(e['key'] == 'expand' for e in upper_holders[0]['body']) == 1
    def verified(n):
        sub = children.get(n['Address'], [])
        assert n['ChildrenVerified'] and len(sub) == n['ChildCount']
        for c in sub:
            verified(c)
    for n in top+bottom:
        verified(n)
    for n in [nodes[top[0]['Parent']], nodes[bottom[0]['Parent']]]:
        assert n['ChildrenVerified'] and len(children[n['Address']]) == n['ChildCount']
    def build(key, body, scope, overrides=None, depth=0):
        if depth > 35:
            raise ValueError('expansion depth')
        flat, effective = ck['_flattened'](key, body, scope, templates, overrides)
        out = dict(type=key, attrs=[(e['key'], e['value']) for e, _ in flat if e['body'] is None], children=[])
        for e, where in flat:
            if e['body'] is None or e['key'] == 'tooltipwidget':
                continue
            if root(e['key']) not in ex.CLASSES and e['key'] not in ex.PROPERTY_GROUPS:
                raise ValueError('unclassified widget/property: '+e['key'])
            child = build(e['key'], e['body'], where, effective, depth+1)
            out['children'].extend([child] if root(e['key']) in ex.CLASSES else child['children'])
        return out
    interface = 'game/main_menu/localization/polish/interfaces_l_polish.yml'
    sources = dict.fromkeys(['NG_BTN', 'LG_BTN', 'HG_BTN', 'LHG_BTN', 'JOIN_GAME_BTN',
                             'CONT_BTN', 'CONT_AS_BTN', 'CREDITS', 'QUIT'], interface)
    sources.update(ACHIEVEMENTS_LABEL='game/main_menu/localization/polish/_achievements_l_polish.yml',
                   SETTINGS='jomini/main_menu/localization/settings/settings_l_polish.yml')
    resources = {p: ex.sha(ex.GAME/p) for p in set(sources.values())}
    literal = {k: one((ex.GAME/p).read_text(encoding='utf-8-sig'), k) for k, p in sources.items()}
    result, group_results = [], []
    for gi, (decls, observed) in enumerate(zip(disk_groups, [top, bottom])):
        cost, paths = align([ex.CLASSES[root(e['key'])] for e in decls], [n['Type'] for n in observed])
        assert cost == 0 and len(paths) == 1
        group_results.append(dict(buttons=len(decls), cost_tenths=cost, variants=len(paths)))
        for i, j in paths[0]:
            e, n = decls[i], observed[j]
            assert ex.direct(e, 'name') == n['Name']
            menu_id = j if gi == 0 else 6+j
            if menu_id == 0:
                try:
                    build(e['key'], e['body'], ex.FILES[-1])
                except ValueError as error:
                    refusal = str(error)
                else:
                    raise AssertionError('Continue unexpectedly plain')
                # Do not inspect arbitrary nested Text values (save labels/date).
                subtree = []
                def classes(at):
                    subtree.append(at['Type'])
                    for child in children.get(at['Address'], []):
                        classes(child)
                classes(n)
                declared = list(ck['walk'](e['body']))
                text_values = [x['value'] for x in declared if x['key'] == 'text' and x['body'] is None]
                assert 'CONT_BTN' in text_values
                assert any(v and 'SelectLocalization' in v and 'CONT_AS_BTN' in v for v in text_values)
                result.append(dict(menu_id=0, name=n['Name'], shell_exact=True,
                                   subtree_exact=False, refusal=refusal,
                                   archive_subtree_classes=subtree,
                                   direct_button_text_key=ex.direct(e, 'text'),
                                   caption_candidates=[dict(key=k, value=literal[k], source=sources[k]) for k in ['CONT_BTN', 'CONT_AS_BTN']],
                                   conditional_caption=True, selected_variant='unresolved offline',
                                   dynamic_values_read=False))
                continue
            expanded = build(e['key'], e['body'], ex.FILES[-1])
            sub = children.get(n['Address'], [])
            c, variants = align([ex.CLASSES[root(x['type'])] for x in expanded['children']], [x['Type'] for x in sub])
            assert c == 0 and len(variants) == 1 and len(sub) == 1
            assert not expanded['children'][0]['children'] and not children.get(sub[0]['Address'])
            key = ck['attribute'](expanded, 'text')
            assert sub[0]['Text'] == literal[key]
            assert ck['attribute'](expanded['children'][0], 'text') is None
            result.append(dict(menu_id=menu_id, name=n['Name'], shell_exact=True,
                               subtree_exact=True, child_cost_tenths=c, child_variants=len(variants),
                               key=key, source=sources[key], public_caption=literal[key],
                               matches_archive=True, child_own_key=None,
                               provenance='button text key -> dedicated caption child -> archived applied text'))
    assert len(result) == 10 and sum(r['subtree_exact'] for r in result) == 9
    # New six-shell ambiguity cases; never equate unique minimum with exactness.
    negative = {}
    for name, observed in [('missing', ['CPdxGuiUberButton']*5), ('repeated', ['CPdxGuiUberButton']*7)]:
        c, variants = align(['CPdxGuiUberButton']*6, observed)
        assert c > 0 and len(variants) > 1
        negative[name] = dict(cost_tenths=c, variants=len(variants), exact=False)
    assert hashes == {p: ex.sha(ex.GAME/p) for p in ex.FILES}
    assert resources == {p: ex.sha(ex.GAME/p) for p in resources}
    assert ex.sha(ex.GAME/'binaries/eu5.exe') == ex.EXPECTED_EXE
    receipt = dict(kind='EU5TenMenuButtonsOffline20261024', exe_sha256=ex.EXPECTED_EXE,
                   sample_sha256=ex.sha(sample), reference_sha256=reference,
                   gui_sha256=hashes, resource_sha256=resources,
                   tools_sha256={p.name: ex.sha(p) for p in [pathlib.Path(__file__), reader,
                       ROOT/'tools/Study-EU5MenuExpansion-20261024.py', ROOT/'tools/Study-EU5MenuPairing-20261024.py']},
                   groups=group_results, excluded_nonbutton_siblings=[top_excluded, bottom_excluded],
                   result=result, negative=negative,
                   templates_used=[dict(name=n, file=p) for n, p in sorted(used)],
                   shells_exact=10, plain_subtrees_exact=9, plain_widgets_exact=18,
                   caption_matches=9, conditional_caption_refused=1,
                   anchor_uses_names=True, alignment_uses_names=False,
                   game_start=0, process_reads=0, dll_changes=0,
                   limits=['archive, not fresh visibility/activity', 'explicit vanilla inputs, no mod precedence',
                           'Continue custom subtree refused, no model expression evaluation',
                           'shape-only matching cannot detect equal-shape reorder',
                           'nine captions compared only after alignment; not independent alignment evidence'])
    dest = ROOT/'build/reports/ck3-ten-menu-buttons-offline-20261024.json'
    dest.write_text(json.dumps(receipt, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
    print('TEN_MENU_OK shells10/10; plain_subtrees9/9; captions9/9; Continue refused1; '+json.dumps(negative))


if __name__ == '__main__':
    main()

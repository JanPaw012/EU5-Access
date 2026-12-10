"""Narrow offline experiment; no game process, imports from CK3, or game calls.

Independent implementation of the class/order experiment described in CK3
Access pairing.py, ceb082e (MIT, copyright 2026 aradix85). No source copied.
Only direct bottom-menu button shells are parsed, not inherited children.
"""
import hashlib
import json
import pathlib
import re
from functools import lru_cache

ROOT = pathlib.Path(__file__).resolve().parents[1]
GAME = pathlib.Path('C:/Program Files (x86)/Steam/steamapps/common/Europa Universalis V')
TOKEN = re.compile(r'\s+|\#[^\n]*|"(?:[^"\\]|\\.)*"|[{}=]|[^\s{}=\"#]+')


def parse(text):
    tokens = [m.group() for m in TOKEN.finditer(text)
              if not m.group().isspace() and not m.group().startswith('#')]
    stack, nodes = [], []
    for i, tok in enumerate(tokens):
        if tok == '{':
            header = tokens[i-3:i]
            node = dict(header=header, start=i, end=None, children=[])
            if stack:
                stack[-1]['children'].append(node)
            nodes.append(node)
            stack.append(node)
        elif tok == '}':
            if not stack:
                raise ValueError('unbalanced close')
            stack.pop()['end'] = i
    if stack:
        raise ValueError('unbalanced open')
    return tokens, nodes


def attribute(tokens, node, key):
    # Only direct scalar attributes; nested properties cannot shadow the shell.
    hidden = set()
    for child in node['children']:
        hidden.update(range(child['start']-2, child['end']+1))
    values = [tokens[i+2].strip('"') for i in range(node['start']+1, node['end']-2)
              if i not in hidden and tokens[i] == key and tokens[i+1] == '=']
    return values[-1] if values else None


def align(disk, live):
    # Integer costs equivalent to CK3's 0/3/.3/2/1. Keep ALL optimal
    # assignments instead of hiding ties behind a deterministic preference.
    @lru_cache(None)
    def visit(i, j):
        if i == len(disk) and j == len(live):
            return 0, ((),)
        options = []
        def add(di, dj, cost, pair=None):
            rest, paths = visit(di, dj)
            options.append((cost+rest, tuple(((pair,) if pair else ()) + p for p in paths)))
        if i < len(disk):
            add(i+1, j, 10)
        if j < len(live):
            add(i, j+1, 20, (-1, j))
        if i < len(disk) and j < len(live):
            add(i+1, j+1, 0 if disk[i] == live[j] else 30, (i, j))
        if i and j < len(live) and disk[i-1] == live[j]:
            add(i, j+1, 3, (i-1, j))
        best = min(x[0] for x in options)
        return best, tuple(sorted(set(p for cost, paths in options if cost == best for p in paths)))
    return visit(0, 0)


def main():
    sample = ROOT/'build/reports/20260927-142039-520-scene-tree.json'
    raw = json.loads(sample.read_text(encoding='utf-8-sig'))
    scene = raw['SceneTree']
    assert raw['Complete'] and scene['Complete'] and scene['Rejected'] == 0
    nodes = scene['Nodes']
    by_parent = {}
    for n in nodes:
        by_parent.setdefault(n['Parent'], []).append(n)
    settings = [n for n in nodes if n['Name'] == 'settings_button']
    assert len(settings) == 1
    node_map = {n['Address']: n for n in nodes}
    ancestor = settings[0]
    ancestors = []
    while ancestor['Parent']:
        ancestor = node_map[ancestor['Parent']]
        ancestors.append(ancestor['Name'])
    assert 'mainmenu_panel' in ancestors
    live = by_parent[settings[0]['Parent']]
    assert len(live) == 4 and all(n['Type'] == 'CPdxGuiUberButton' and n['ChildrenVerified'] for n in live)
    assert all(len(by_parent.get(n['Address'], [])) == n['ChildCount'] for n in nodes)
    source = GAME/'game/main_menu/gui/frontend_mainview.gui'
    tokens, parsed = parse(source.read_text(encoding='utf-8-sig'))
    candidates = [[c for c in p['children'] if c['header'][-2:] == ['button_wax', '=']]
                  for p in parsed]
    candidates = [cs for cs in candidates if len(cs) == 4
                  and any(attribute(tokens, c, 'name') == 'settings_button' for c in cs)]
    assert len(candidates) == 1
    disk = candidates[0]
    type_file = GAME/'game/main_menu/gui/shared/main_menu_buttons.gui'
    tt, definitions = parse(type_file.read_text(encoding='utf-8-sig'))
    assert len([p for p in definitions if p['header'] == ['button_wax', '=', 'button']]) == 1
    classes = ['button']*4
    cost, paths = align(classes, classes)
    assert cost == 0 and len(paths) == 1
    rows = []
    for i, j in paths[0]:
        children = by_parent.get(live[j]['Address'], [])
        rows.append(dict(position=j, declaration_name=attribute(tokens, disk[i], 'name'),
                         runtime_name=live[j]['Name'], public_text=[n['Text'] for n in children if n['Text']],
                         name_agrees=attribute(tokens, disk[i], 'name') == live[j]['Name'],
                         text_has_replacement_character=any('\ufffd' in (n['Text'] or '') for n in children)))
    expected = ['Osi\u0105gni\u0119cia', 'Ustawienia', 'Tw\u00f3rcy', 'Wyjd\u017a']
    assert all(row['public_text'] == [text] for row, text in zip(rows, expected))
    negative = {}
    for label, altered in [('missing', classes[:-1]), ('repeated', classes+['button'])]:
        c, variants = align(classes, altered)
        assert len(variants) > 1
        negative[label] = dict(cost_tenths=c, optimal_assignments=len(variants), ambiguous=True)
    # Parser guard: quoted braces/comments and direct-vs-nested attribute.
    ts, ps = parse('button = { name = "a#{}" child = { name = "b" } } # end')
    assert attribute(ts, ps[0], 'name') == 'a#{}'
    out = dict(kind='EU5MenuPairingOffline20261024', sample_sha256=hashlib.sha256(sample.read_bytes()).hexdigest(),
               gui_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
               type_gui_sha256=hashlib.sha256(type_file.read_bytes()).hexdigest(),
               tool_sha256=hashlib.sha256(pathlib.Path(__file__).read_bytes()).hexdigest(),
               runtime_origin='archive 2026-09-27; no current memory read',
               scope='four direct bottom-menu button shells; no template expansion',
               pairing_uses_names=False, rows=rows, cost_tenths=cost, optimal_assignments=len(paths),
               negative=negative, checks='parser guard, full archive counts, baseline, missing, repeated PASS')
    dest = ROOT/'build/reports/ck3-menu-pairing-offline-20261024.json'
    dest.write_text(json.dumps(out, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
    print(json.dumps(out, ensure_ascii=False, indent=2))


if __name__ == '__main__':
    main()

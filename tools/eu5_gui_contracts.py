"""Bounded, read-only GUI structure inspection shared by explicit EU5 profiles.

CK3 Access guimap: copyright (c) 2026 aradix85, MIT. Only the reviewed,
hash-pinned definitions are executed; full notice stays beside that source in
build/reports/ck3-access-review-20261024/LICENSE.txt. Our alignment implements
the documented class/order costs independently. No reference discovery/imports,
process access, game calls, or runtime data values are published by this module.
"""
from __future__ import annotations

import ast
import hashlib
import json
import pathlib
import re
from functools import lru_cache

ROOT = pathlib.Path(__file__).resolve().parents[1]
REVIEW = ROOT / 'build/reports/ck3-access-review-20261024'
COMMIT = 'ceb082e5b4913d263ad33cfb089235533375b71e'
# Historical alias retained for dated analyses. New admission uses only the
# explicit offline installation profiles below; none admits a DLL or process.
EXE_SHA256 = 'c0db888da5e132cd6ab50c2c531c7cae419488bea0054cf8ac348616332683ef'
INSTALLATION_PROFILES = {
    EXE_SHA256: {
        'id': 'c0db-24187685', 'expected_steam_build_id': '24187685',
        'scope': 'offline_gui_files_only',
    },
    'db67accac67ad607add20861e416c174f07192645831182f6dd96b2f46fbcb33': {
        'id': 'db67-26377361', 'expected_steam_build_id': '26377361',
        'scope': 'offline_gui_files_only',
    },
}
REFERENCE_HASHES = {
    'tools/ck3/guimap.py': '1e9bb14c49a24c791340f2ca399813a4749cf6ce832e46d1f4f6a3d3c25e681e',
    'LICENSE': '4ee6b5496043f42311c43074974faa3d841697f7291166bf0175822f17d46e44',
}
BUTTON = 'CPdxGuiUberButton'
TEXTBOX = 'CPdxGuiUberTextbox'
CLASSES = {'uberbutton': BUTTON, 'ubertextbox': TEXTBOX}
WIDGET = '?$CPdxGuiUberWidget@VCPdxGuiWidget'
PROPERTY_GROUPS = frozenset({'action_tooltip', 'buttonText', 'frame_grid',
    'modify_texture', 'size', 'spriteborder', 'state'})
CREDITS_PROPERTIES = PROPERTY_GROUPS | {'background', 'margin', 'minimumsize',
    'position', 'color', 'glow'}
COMMON_FILES = (
    'game/loading_screen/gui/shared/defaults.gui',
    'game/loading_screen/gui/tooltip.gui',
    'game/loading_screen/gui/shared/sounds.gui',
    'game/loading_screen/gui/textformatting.gui',
    'game/loading_screen/gui/preload/fonts.gui',
    'game/main_menu/gui/shared/main_menu_buttons.gui',
    'game/main_menu/gui/shared/frontend_templates.gui',
)


class Refusal(ValueError):
    """A classified inspection gap, never permission to choose an arbitrary pair."""


def require(condition, reason):
    if not condition:
        raise Refusal(reason)


def sha(path):
    with pathlib.Path(path).open('rb') as source:
        return hashlib.file_digest(source, 'sha256').hexdigest()


def installation_profile(exe_sha256, expected_exe_sha256=None):
    """Select known file inputs or an explicitly pinned offline comparison."""
    digest = exe_sha256.lower()
    if expected_exe_sha256 is not None:
        require(re.fullmatch(r'[0-9a-fA-F]{64}', expected_exe_sha256) is not None,
                'invalid_expected_executable_hash')
        require(digest == expected_exe_sha256.lower(), 'expected_executable_hash_mismatch')
    profile = INSTALLATION_PROFILES.get(digest)
    if profile is None and expected_exe_sha256:
        return {'id': 'explicit-exe-' + digest[:12], 'expected_steam_build_id': None,
                'scope': 'offline_gui_files_only', 'pin': 'caller_supplied_sha256'}
    require(profile is not None, 'unsupported_executable')
    return dict(profile)


def reference_functions():
    manifest = json.loads((REVIEW / 'sources.json').read_text(encoding='utf-8-sig'))
    require(manifest['commit'] == COMMIT, 'reference_commit')
    selected_paths = {}
    for name, expected in REFERENCE_HASHES.items():
        matches = [e for e in manifest['files'] if e['path'] == name]
        require(len(matches) == 1, 'reference_manifest_entry')
        path = (REVIEW / matches[0]['local']).resolve()
        require(path.is_relative_to(REVIEW.resolve()), 'reference_manifest_path')
        require(sha(path) == expected == matches[0]['sha256'].lower(), 'reference_hash')
        selected_paths[name] = path
    allowed = {'GuiError', 'Templates', 'tokens', '_entry', 'parse', '_block',
               '_want', '_skip_equals', '_body', '_one', 'read', 'walk',
               'type_table', '_inline_using', '_fill_blocks', '_flattened',
               'root_finder', 'attribute'}
    source = selected_paths['tools/ck3/guimap.py']
    selected, found = [], set()
    for node in ast.parse(source.read_text(encoding='utf-8-sig')).body:
        if isinstance(node, (ast.FunctionDef, ast.ClassDef)) and node.name in allowed:
            selected.append(node)
            found.add(node.name)
        elif isinstance(node, ast.Assign) and len(node.targets) == 1:
            if isinstance(node.targets[0], ast.Name) and node.targets[0].id in ('TOKEN', 'MAX_DEPTH'):
                selected.append(node)
    require(found == allowed, 'reference_definition_set')
    module = ast.Module(body=[ast.ImportFrom(module='__future__',
        names=[ast.alias(name='annotations')], level=0)] + selected, type_ignores=[])
    ast.fix_missing_locations(module)
    namespace = {'re': re, 'pathlib': pathlib, '__name__': 'reviewed_ck3_guimap_subset'}
    exec(compile(module, str(source), 'exec'), namespace)
    return namespace


def checked_parse(ck, text):
    balance = 0
    try:
        for kind, token, _ in ck['tokens'](text):
            if kind == 'punct' and token in ('{', '}'):
                balance += 1 if token == '{' else -1
                require(balance >= 0, 'unbalanced_close')
        require(balance == 0, 'unbalanced_open')
        return ck['parse'](text)
    except (ck['GuiError'], IndexError) as error:
        raise Refusal('invalid_gui_grammar') from error


def direct(entry, key):
    return next((e['value'] for e in reversed(entry.get('body') or []) if e['key'] == key), None)


def align(disk, observed):
    """Cost and all optimal mappings. Small profile sequences only, with hard caps."""
    require(len(disk) <= 64 and len(observed) <= 64, 'alignment_size_limit')
    @lru_cache(None)
    def visit(i, j):
        if i == len(disk) and j == len(observed):
            return 0, ((),)
        options = []
        def add(di, dj, cost, pair=None):
            rest, paths = visit(di, dj)
            options.append((cost + rest, tuple(((pair,) if pair else ()) + p for p in paths)))
        if i < len(disk):
            add(i + 1, j, 10)
        if j < len(observed):
            add(i, j + 1, 20, (-1, j))
        if i < len(disk) and j < len(observed):
            add(i + 1, j + 1, 0 if disk[i] == observed[j] else 30, (i, j))
        if i and j < len(observed) and disk[i - 1] == observed[j]:
            add(i, j + 1, 3, (i - 1, j))
        best = min(cost for cost, _ in options)
        result = set()
        for cost, paths in options:
            if cost == best:
                result.update(paths)
                require(len(result) <= 4096, 'alignment_variant_limit')
        return best, tuple(sorted(result))
    return visit(0, 0)


def alignment_report(disk, observed):
    cost, paths = align(disk, observed)
    return dict(cost_tenths=cost, optimal_assignments=len(paths),
                exact=cost == 0 and len(paths) == 1,
                ambiguous=len(paths) > 1, expected=len(disk), observed=len(observed))


class Expansion:
    def __init__(self, game_root, files, properties=PROPERTY_GROUPS, classes=None):
        self.game_root, self.properties = pathlib.Path(game_root), properties
        self.classes = dict(CLASSES if classes is None else classes)
        self.ck = reference_functions()
        self.hashes = {p: sha(self.game_root / p) for p in files}
        self.parsed = {str(self.game_root / p): checked_parse(self.ck,
            (self.game_root / p).read_text(encoding='utf-8-sig')) for p in files}
        self.ck['read'] = lambda path: self.parsed[str(path)]
        rows = [('explicit', p, str(self.game_root / p)) for p in files]
        table, local = self.ck['type_table'](rows)
        definitions = {}
        for _, scope, path in rows:
            for entry in self.ck['walk'](self.parsed[path]):
                if entry['key'] in ('type', 'template'):
                    definitions.setdefault(entry['arg'], []).append(scope)
        self.used, self.property_groups, self.excluded = set(), set(), set()
        used = self.used
        class Traced(self.ck['Templates']):
            def look_up(self, name, scope):
                found = super().look_up(name, scope)
                if found:
                    require(len(definitions.get(name, [])) <= 1 or (scope, name) in local,
                            'ambiguous_definition:' + str(name))
                    used.add((name, found['file']))
                return found
        self.templates = Traced(table, local)
        self.root = self.ck['root_finder'](table)

    def entries(self, scope):
        return self.parsed[str(self.game_root / scope)]

    def build(self, key, body, scope, overrides=None, depth=0):
        require(depth <= 35, 'expansion_depth_limit')
        try:
            flat, effective = self.ck['_flattened'](key, body, scope, self.templates, overrides)
        except self.ck['GuiError'] as error:
            raise Refusal('template_expansion_failed:' + str(error)) from error
        out = dict(type=key, attrs=[(e['key'], e['value']) for e, _ in flat if e['body'] is None], children=[])
        for entry, where in flat:
            if entry['body'] is None:
                continue
            if entry['key'] == 'tooltipwidget':
                self.excluded.add('deferred_tooltipwidget')
                continue
            is_widget = self.root(entry['key']) in self.classes
            require(is_widget or entry['key'] in self.properties,
                    'unclassified_widget_or_property:' + str(entry['key']))
            child = self.build(entry['key'], entry['body'], where, effective, depth + 1)
            if is_widget:
                out['children'].append(child)
            else:
                self.property_groups.add(entry['key'])
                out['children'].extend(child['children'])
        return out

    def class_name(self, expanded):
        root = self.root(expanded['type'])
        require(root in self.classes, 'unclassified_root')
        return self.classes[root]

    def verify_files(self):
        require(self.hashes == {p: sha(self.game_root / p) for p in self.hashes}, 'gui_changed_during_read')


class Scene:
    def __init__(self, sample):
        self.path = pathlib.Path(sample)
        self.sha256 = sha(self.path)
        archive = json.loads(self.path.read_text(encoding='utf-8-sig'))
        scene = archive['SceneTree']
        require(archive['Complete'] and scene['Complete'] and scene['Rejected'] == 0, 'incomplete_archive')
        self.created = archive.get('CreatedUtc')
        self.probe_version = archive.get('ProbeVersion')
        self.nodes, self.children = {}, {}
        for node in scene['Nodes']:
            require(node['Address'] not in self.nodes, 'duplicate_archive_address')
            self.nodes[node['Address']] = node
            self.children.setdefault(node['Parent'], []).append(node)

    def ancestors(self, node):
        seen, result = set(), []
        while node['Parent']:
            require(node['Address'] not in seen, 'ancestor_cycle')
            seen.add(node['Address'])
            require(node['Parent'] in self.nodes, 'missing_parent')
            node = self.nodes[node['Parent']]
            result.append(node)
        return result

    def anchor(self, name, ancestor=None):
        matches = [n for n in self.nodes.values() if n['Name'] == name
                   and (ancestor is None or sum(a['Name'] == ancestor for a in self.ancestors(n)) == 1)]
        require(len(matches) == 1, 'missing_or_duplicate_anchor:' + name)
        return matches[0]

    def verified(self, node, recursive=True, seen=None):
        seen = set() if seen is None else seen
        require(node['Address'] not in seen, 'child_cycle')
        seen.add(node['Address'])
        children = self.children.get(node['Address'], [])
        require(node['ChildrenVerified'] and len(children) == node['ChildCount'], 'unverified_children')
        if recursive:
            for child in children:
                self.verified(child, True, seen)


def compare_subtree(expansion, disk, scene, observed):
    """Exactness excludes names/text. Diagnostics contain classes/counts only."""
    expected = [expansion.class_name(n) for n in disk['children']]
    actual = scene.children.get(observed['Address'], [])
    match = alignment_report(expected, [n['Type'] for n in actual])
    out = dict(root_class_exact=expansion.class_name(disk) == observed['Type'], children=match, descendants=[])
    if match['exact']:
        out['descendants'] = [compare_subtree(expansion, d, scene, n) for d, n in zip(disk['children'], actual)]
    out['exact'] = out['root_class_exact'] and match['exact'] and all(d['exact'] for d in out['descendants'])
    return out


def literal(text, key):
    require(bool(re.search(r'^\ufeff?l_polish:\s*$', text, re.MULTILINE)), 'localization_language')
    matches = [line for line in text.splitlines() if re.match(r'\s*' + re.escape(key) + r'\s*:', line)]
    require(len(matches) == 1, 'missing_or_duplicate_localization_key')
    found = re.fullmatch(r'\s*' + re.escape(key) + r':\s*(?:\d+\s*)?"([^"\\]*)"\s*', matches[0])
    require(found is not None and not any(c in found[1] for c in '$[]@#'), 'dynamic_or_unsupported_localization')
    return found[1]


def caption_evidence(path, expected):
    """Read only public Back from the existing targeted credits-state format.

    The old session is separately attributed. It never fills missing data in
    the chosen scene, and does not assert the +0x908 field that was not sampled.
    """
    content = pathlib.Path(path).read_text(encoding='utf-8-sig')
    require(content.startswith('MENU_READ_ONLY '), 'caption_evidence_format')
    nodes, texts = {}, []
    last = None
    for line in content.splitlines():
        if line.startswith(' NODE '):
            fields = dict(re.findall(r'(\w+)=([^ ]+)', line))
            nodes[fields['address']] = fields
            last = fields
        elif line.startswith(' TEXT '):
            found = re.fullmatch(r' TEXT (.*?) owner=([0-9a-f]+)', line)
            if found and last and last.get('vt_rva') == '630bc60':
                texts.append((last, found[1], found[2]))
    matches = []
    for node, value, owner in texts:
        outer = nodes.get(owner)
        inner = [n for n in nodes.values() if n.get('parent') == owner and n.get('back') == '1']
        if (outer and outer.get('vt_rva') == '631bf20' and node.get('parent') == owner
                and len(inner) == 1 and inner[0].get('vt_rva') == '631bf20'
                and outer.get('context') == node.get('context') == inner[0].get('context')):
            matches.append(value == expected)
    require(len(matches) == 1, 'caption_evidence_binding')
    return dict(path=str(pathlib.Path(path).resolve()), sha256=sha(path),
                caption_matches=matches[0], separate_archival_session=True,
                button_908_measured=False, current_state_proven=False)

"""Explicit offline profiles for menu, credits Back and Mods; no live dependency.

Usage: python tools/Inspect-EU5GuiContract.py --game-root PATH --sample FILE
       --profile menu|credits|mods --output FILE [--caption-evidence FILE]
       [--expect-exe-sha256 HASH]
Exit 0 means the inspection completed, possibly with explicitly unresolved
coverage; exit 2 means incompatible inputs, structural differences, or refusal.
"""
from __future__ import annotations

import argparse
import json
import pathlib
import time

from eu5_gui_contracts import (BUTTON, TEXTBOX, WIDGET, CLASSES, COMMON_FILES,
    CREDITS_PROPERTIES, REFERENCE_HASHES, COMMIT, Expansion, Scene,
    Refusal, alignment_report, caption_evidence, compare_subtree, direct, literal,
    installation_profile, require, sha)

INTERFACES = 'game/main_menu/localization/polish/interfaces_l_polish.yml'
MENU_SOURCE = 'game/main_menu/gui/frontend_mainview.gui'
CREDITS_SOURCE = 'game/main_menu/gui/frontend_credits.gui'
MENU_KEYS = ['CONT_BTN', 'NG_BTN', 'LG_BTN', 'HG_BTN', 'LHG_BTN', 'JOIN_GAME_BTN',
             'ACHIEVEMENTS_LABEL', 'SETTINGS', 'CREDITS', 'QUIT']
SOURCES = dict.fromkeys(MENU_KEYS, INTERFACES)
SOURCES.update(ACHIEVEMENTS_LABEL='game/main_menu/localization/polish/_achievements_l_polish.yml',
               SETTINGS='jomini/main_menu/localization/settings/settings_l_polish.yml',
               CREDITS_BACK='jomini/main_menu/localization/credits/credits_l_polish.yml')


def resource(game_root, key, hashes):
    path = SOURCES[key]
    hashes.setdefault(path, sha(game_root / path))
    return literal((game_root / path).read_text(encoding='utf-8-sig'), key)


def menu_profile(ex, scene, game_root, resources):
    groups = [[e for e in p['body'] or [] if e['key'] == 'button_wax']
              for p in ex.ck['walk'](ex.entries(MENU_SOURCE)) if p['body'] is not None]
    rows, groups_out, panel_addresses = [], [], set()
    for base_id, name, expected in [(0, 'single_player_button', 6), (6, 'settings_button', 4)]:
        matching = [g for g in groups if len(g) == expected and any(direct(e, 'name') == name for e in g)]
        require(len(matching) == 1, 'declaration_group_anchor:' + name)
        declared = matching[0]
        anchor = scene.anchor(name, 'mainmenu_panel')
        panel_addresses.update(a['Address'] for a in scene.ancestors(anchor) if a['Name'] == 'mainmenu_panel')
        holder = scene.nodes[anchor['Parent']]
        scene.verified(holder)
        all_children = scene.children[holder['Address']]
        observed = [n for n in all_children if n['Type'] == BUTTON]
        excluded = [n['Type'] for n in all_children if n['Type'] != BUTTON]
        require(excluded == ([WIDGET] if base_id == 0 else []), 'unexpected_nonbutton_siblings')
        if base_id == 0:
            holders = [p for p in ex.ck['walk'](ex.entries(MENU_SOURCE))
                       if p['body'] is not None and declared[0] in p['body']]
            require(len(holders) == 1 and sum(e['key'] == 'expand' for e in holders[0]['body']) == 1,
                    'excluded_expand_declaration')
        comparison = alignment_report([CLASSES[ex.root(e['key'])] for e in declared],
                                      [n['Type'] for n in observed])
        groups_out.append(dict(anchor=name, structural_comparison=comparison,
                               excluded_nonbutton_classes=excluded))
        if not comparison['exact']:
            continue  # A nonzero or ambiguous alignment is never an arbitrary assignment.
        for offset, (entry, node) in enumerate(zip(declared, observed)):
            menu_id = base_id + offset
            row = dict(menu_id=menu_id, shell_exact=True,
                       name_agrees=direct(entry, 'name') == node['Name'],
                       current_state_proven=False, action_proven=False)
            rows.append(row)
            if menu_id == 0:
                try:
                    ex.build(entry['key'], entry['body'], MENU_SOURCE)
                except Refusal as error:
                    row.update(subtree_exact=False, expansion_refusal=str(error),
                               caption_status='conditional_model_expression_unresolved',
                               dynamic_values_read=False)
                else:
                    raise Refusal('continue_profile_needs_review')
                continue
            expanded = ex.build(entry['key'], entry['body'], MENU_SOURCE)
            comparison = compare_subtree(ex, expanded, scene, node)
            row.update(subtree_exact=comparison['exact'], structure=comparison)
            row['key'] = ex.ck['attribute'](expanded, 'text')
            require(row['key'] == MENU_KEYS[menu_id], 'unexpected_public_caption_key')
            row['resource'] = SOURCES[row['key']]
            # Read Text only after the exact public two-node subtree was proved.
            captions = scene.children.get(node['Address'], [])
            eligible = comparison['exact'] and len(captions) == 1 and captions[0]['Type'] == TEXTBOX
            row['caption_status'] = 'structure_refused'
            if eligible:
                row['child_own_key'] = ex.ck['attribute'](expanded['children'][0], 'text')
                value = resource(game_root, row['key'], resources)
                actual = captions[0]['Text']
                row['caption_status'] = ('missing_archive_text' if actual is None else
                    'match' if actual == value else 'different')
    require(len(panel_addresses) == 1, 'menu_panel_disagreement')
    return dict(groups=groups_out, controls=rows,
                coverage=dict(expected_shells=10, exact_shells=sum(r['shell_exact'] for r in rows),
                              expected_plain_subtrees=9,
                              exact_plain_subtrees=sum(r.get('subtree_exact', False) for r in rows),
                              caption_matches=sum(r.get('caption_status') == 'match' for r in rows),
                              model_caption_unresolved=1),
                differences=any(not g['structural_comparison']['exact'] for g in groups_out)
                    or any(not r['name_agrees'] or (r['menu_id'] != 0 and
                           (not r['subtree_exact'] or r['caption_status'] != 'match')) for r in rows))


def credits_profile(ex, scene, game_root, resources, evidence):
    entries = ex.entries(CREDITS_SOURCE)
    roots = [e for e in entries if direct(e, 'name') == 'JominiFrontEndCreditsView']
    require(len(roots) == 1, 'credits_declaration_root')
    declarations = [e for e in ex.ck['walk'](roots[0]['body'])
                    if e['key'] == 'button_regular' and direct(e, 'text') == 'CREDITS_BACK']
    require(len(declarations) == 1, 'credits_declaration_button')
    inner = scene.anchor('back_button', 'JominiFrontEndCreditsView')
    require(inner['Type'] == BUTTON, 'credits_inner_class')
    outer = scene.nodes[inner['Parent']]
    require(outer['Type'] == BUTTON, 'credits_outer_class')
    ancestors = scene.ancestors(outer)
    # Anchors only locate the bounded fragment; they do not supply state.
    require([n['Type'] for n in ancestors[:5]] == ['CPdxGuiUberHBoxLayout',
        'CPdxGuiUberVBoxLayout', WIDGET, WIDGET, WIDGET], 'credits_ancestry')
    require(ancestors[4]['Name'] == 'JominiFrontEndCreditsView', 'credits_ancestry_root')
    for node in ancestors[:5]:
        scene.verified(node, recursive=False)
    scene.verified(outer)
    entry = declarations[0]
    expanded = ex.build(entry['key'], entry['body'], CREDITS_SOURCE)
    raw_comparison = compare_subtree(ex, expanded, scene, outer)
    disk_children = expanded['children']
    children = scene.children.get(outer['Address'], [])
    # The archive places the dedicated caption after the explicit child;
    # guimap emits its template declaration first. The separate +0x908 factory
    # is a plausible explanation, not a measured creation chronology. Preserve
    # the raw mismatch before applying this one explicit three-widget variant.
    declaration_roles_exact = (len(disk_children) == 2
        and [ex.class_name(n) for n in disk_children] == [TEXTBOX, BUTTON]
        and ex.ck['attribute'](disk_children[0], 'text') is None
        and ex.ck['attribute'](disk_children[1], 'name') == 'back_button'
        and all(not n['children'] for n in disk_children))
    adapted = dict(expanded, children=list(reversed(disk_children))) if declaration_roles_exact else expanded
    comparison = compare_subtree(ex, adapted, scene, outer)
    # Only this explicit variant is eligible for reading a public caption.
    roles_exact = (len(disk_children) == 2 and len(children) == 2
        and declaration_roles_exact
        and children[0]['Address'] == inner['Address']
        and children[1]['Type'] == TEXTBOX)
    eligible = comparison['exact'] and roles_exact
    value = resource(game_root, 'CREDITS_BACK', resources)
    caption_status = 'structure_refused'
    if eligible:
        actual = children[1]['Text']
        caption_status = 'missing_archive_text' if actual is None else 'match' if actual == value else 'different'
    row = dict(role='credits_back_outer', shell_exact=outer['Type'] == BUTTON,
               subtree_exact=comparison['exact'], roles_exact=roles_exact, structure=comparison,
               raw_declaration_order_structure=raw_comparison,
               variant='dedicated_caption_appended_after_explicit_back_button',
               declared_child_order=[TEXTBOX, BUTTON], archival_child_order=[n['Type'] for n in children],
               key='CREDITS_BACK', resource=SOURCES['CREDITS_BACK'], caption_status=caption_status,
               child_roles=['inner_back_button', 'public_caption'],
               button_908_measured=False, current_state_proven=False, action_proven=False,
               credits_document_included=False)
    result = dict(controls=[row], coverage=dict(expected_shells=1, exact_shells=int(row['shell_exact']),
        expected_plain_subtrees=1, exact_plain_subtrees=int(comparison['exact'] and roles_exact),
        exact_widgets=3 if eligible else 0, caption_matches=int(caption_status == 'match'),
        missing_archive_captions=int(caption_status == 'missing_archive_text')),
        differences=not eligible or caption_status == 'different')
    if evidence:
        require(eligible, 'caption_evidence_requires_structure')
        result['separate_caption_evidence'] = caption_evidence(evidence, value)
        result['differences'] |= not result['separate_caption_evidence']['caption_matches']
    return result


def inspect(game_root, sample, profile, evidence=None, expected_exe_sha256=None):
    started = time.perf_counter()
    game_root = pathlib.Path(game_root).resolve()
    exe_sha256 = sha(game_root / 'binaries/eu5.exe')
    installation = installation_profile(exe_sha256, expected_exe_sha256)
    scene = Scene(sample)
    if profile == 'mods':
        from eu5_gui_mods_profile import expansion, inspect_mods
        ex = expansion(game_root)
        resources = {}
        result = inspect_mods(ex, scene)
    else:
        ex = None
    files = COMMON_FILES + ((MENU_SOURCE,) if profile == 'menu' else (
        'game/loading_screen/gui/custom_loading_screen.gui',
        'game/main_menu/gui/shared/textures.gui', 'game/main_menu/gui/shared/colors.gui', CREDITS_SOURCE))
    if ex is None:
        ex = (Expansion(game_root, files, properties=CREDITS_PROPERTIES) if profile == 'credits'
              else Expansion(game_root, files))
        resources = {}
        result = (menu_profile(ex, scene, game_root, resources) if profile == 'menu' else
                  credits_profile(ex, scene, game_root, resources, evidence))
    ex.verify_files()
    require(resources == {p: sha(game_root / p) for p in resources}, 'localization_changed_during_read')
    require(scene.sha256 == sha(sample), 'sample_changed_during_read')
    require(sha(game_root / 'binaries/eu5.exe') == exe_sha256, 'executable_changed_during_read')
    tool_paths = [pathlib.Path(__file__), pathlib.Path(__file__).with_name('eu5_gui_contracts.py')]
    if profile == 'mods':
        tool_paths.append(pathlib.Path(__file__).with_name('eu5_gui_mods_profile.py'))
    result.update(kind='EU5GuiContractOffline', schema_version=1, profile=profile,
        status='differences' if result['differences'] else 'inspected_with_explicit_limits',
        origin=dict(game_root=str(game_root), exe_sha256=exe_sha256, installation_profile=installation,
                    sample=str(pathlib.Path(sample).resolve()), sample_sha256=scene.sha256,
                    sample_created_utc=scene.created, probe_version=scene.probe_version,
                    sample_role='historical_structural_comparison', sample_is_current_runtime=False,
                    reference_commit=COMMIT, reference_sha256=REFERENCE_HASHES,
                    gui_sha256=ex.hashes, localization_sha256=resources),
        tool_sha256={p.name: sha(p) for p in tool_paths},
        templates_used=[dict(name=n, file=p) for n, p in sorted(ex.used)],
        recognized_property_groups=sorted(ex.property_groups), excluded=sorted(ex.excluded),
        offline_elapsed_seconds=round(time.perf_counter() - started, 6),
        process_reads=0, game_start=0, dll_changes=0, runtime_admission=False,
        limits=['explicit vanilla inputs; no mod precedence or active locale measurement',
                'archive order comes from the original FIFO scene producer; no fresh observation',
                'class/order cannot detect equal-shape reordering; names checked separately',
                'caption comparison follows alignment and is not independent alignment evidence',
                'no current visibility, activity, modal, focus, caption-pointer, or action evidence'])
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--game-root', required=True, type=pathlib.Path)
    parser.add_argument('--sample', required=True, type=pathlib.Path)
    parser.add_argument('--profile', required=True, choices=['menu', 'credits', 'mods'])
    parser.add_argument('--output', required=True, type=pathlib.Path)
    parser.add_argument('--expect-exe-sha256',
                        help='Explicitly pin an unlisted EXE for historical offline comparison')
    parser.add_argument('--caption-evidence', type=pathlib.Path,
                        help='credits only: separately attributed targeted historical text report')
    args = parser.parse_args()
    if args.caption_evidence and args.profile != 'credits':
        parser.error('--caption-evidence is only supported by credits')
    output = args.output.resolve()
    inputs = {args.sample.resolve(), pathlib.Path(__file__).resolve(),
              pathlib.Path(__file__).with_name('eu5_gui_contracts.py').resolve()}
    if args.profile == 'mods':
        inputs.add(pathlib.Path(__file__).with_name('eu5_gui_mods_profile.py').resolve())
    if args.caption_evidence:
        inputs.add(args.caption_evidence.resolve())
    if output in inputs or output.is_relative_to(args.game_root.resolve()):
        parser.error('--output must not overwrite an input or any game file')
    try:
        result = inspect(args.game_root, args.sample, args.profile, args.caption_evidence,
                         expected_exe_sha256=args.expect_exe_sha256)
    except (Refusal, KeyError, OSError, UnicodeError, json.JSONDecodeError) as error:
        result = dict(kind='EU5GuiContractOffline', schema_version=1, profile=args.profile,
                      status='refused', reason=str(error), process_reads=0, game_start=0, dll_changes=0)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(dict(profile=args.profile, status=result['status'],
                         coverage=result.get('coverage'), output=str(output)), ensure_ascii=True))
    return 2 if result['status'] in ('refused', 'differences') else 0


if __name__ == '__main__':
    raise SystemExit(main())

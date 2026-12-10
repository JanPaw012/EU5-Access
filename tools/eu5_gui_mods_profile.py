"""Mods/DLC declaration profile. Explicit gaps stay gaps, no GUI value guessing.

Only class/name metadata from the archive is inspected, never archived Text.
The default menu/credits class allowlist is not widened by this profile.
"""
from eu5_gui_contracts import (BUTTON, TEXTBOX, WIDGET, CLASSES, COMMON_FILES,
    CREDITS_PROPERTIES, Expansion, Refusal, alignment_report, compare_subtree,
    direct, require)

MENU = 'game/main_menu/gui/frontend_mainview.gui'
MODS = 'game/main_menu/gui/mods_gui/mods_gui.gui'
FILES = COMMON_FILES + ('game/loading_screen/gui/custom_loading_screen.gui',
    'game/main_menu/gui/shared/textures.gui', 'game/main_menu/gui/shared/colors.gui',
    'game/main_menu/gui/shared/labels.gui', 'game/main_menu/gui/shared/main_menu_windows.gui',
    'game/main_menu/gui/shared/backgrounds.gui', 'game/main_menu/gui/shared/main_menu_lists.gui',
    'game/main_menu/gui/editbox.gui', 'jomini/main_menu/gui/pdx_account/base_types.gui', MENU, MODS)
PROFILE_CLASSES = dict(CLASSES, window='CPdxGuiWindow', uberwidget=WIDGET,
    uberhbox='CPdxGuiUberHBoxLayout', ubervbox='CPdxGuiUberVBoxLayout',
    ubericon='CPdxGuiUberIcon', uberscrollarea='CPdxGuiUberScrollArea',
    dropdown='CPdxGuiDropdown', editbox='CPdxGuiEditbox', progressbar='CPdxGuiProgressBar')


def expansion(game_root):
    return Expansion(game_root, FILES, properties=CREDITS_PROPERTIES | {'spriteBorder', 'framesize'},
                     classes=PROFILE_CLASSES)


def inspect_mods(ex, scene):
    declarations = [e for e in ex.entries(MODS) if direct(e, 'name') == 'mods_gui']
    require(len(declarations) == 1, 'missing_or_duplicate_mods_window_declaration')
    node = scene.anchor('mods_gui')
    scene.verified(node)
    anchors = [n for n in scene.nodes.values() if n['Name'] == 'mods_gui_button'
               and any(a['Name'] == 'mainmenu_panel' for a in scene.ancestors(n))]
    # Two declared action variants share the same technical name. Class/order
    # cannot choose an action or infer identity from the old one-button sample.
    buttons = alignment_report([BUTTON, BUTTON], [n['Type'] for n in anchors])
    row = dict(role='mods_window', shell_exact=node['Type'] == 'CPdxGuiWindow',
        subtree_exact=False, text_proven=False, current_state_proven=False,
        action_proven=False, observed_children=len(scene.children.get(node['Address'], [])))
    try:
        e = declarations[0]
        built = ex.build(e['key'], e['body'], MODS)
        row['structure'] = compare_subtree(ex, built, scene, node)
        row['subtree_exact'] = row['structure']['exact']
    except Refusal as error:
        row['expansion_refusal'] = str(error)
    public_names = ['playset_dropdown', 'mods_search_editbox', 'playset_is_automatically_sorted']
    counts = {name: sum(n['Name'] == name and any(a['Address'] == node['Address']
        for a in scene.ancestors(n)) for n in scene.nodes.values()) for name in public_names}
    expressions = [e['value'] for e in ex.ck['walk'](ex.entries(MODS))
                   if isinstance(e.get('value'), str) and '[' in e['value']]
    return dict(controls=[row], button_variants=dict(expected=2, observed=len(anchors),
        technical_name='mods_gui_button', structural_comparison=buttons,
        assignment_proven=False, action_callback_measurement_required=True),
        named_anchor_counts=counts, unresolved_model_expressions=len(expressions),
        coverage=dict(expected_shells=1, exact_shells=int(row['shell_exact']),
            expected_plain_subtrees=1, exact_plain_subtrees=int(row['subtree_exact']),
            caption_matches=0, current_states=0, actions=0),
        differences=not row['subtree_exact'] or not buttons['exact'],
        runtime_gaps=['unique callback/model for Mods versus DLC entry',
            'shown/hidden identity, active tab, focus/modal/picker and return ACK',
            'current playset/catalog membership, rendered names and states',
            'read-only tab navigation and virtualized list completeness'],
        archived_text_reads=0)

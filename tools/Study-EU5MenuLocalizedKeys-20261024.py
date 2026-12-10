"""Verify four public menu localization keys against archive, offline only.
Narrow YAML-line reader: no general localization or expression evaluator.
"""
import hashlib
import json
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parents[1]
GAME = pathlib.Path('C:/Program Files (x86)/Steam/steamapps/common/Europa Universalis V')
SOURCES = {
    'ACHIEVEMENTS_LABEL': 'game/main_menu/localization/polish/_achievements_l_polish.yml',
    'SETTINGS': 'jomini/main_menu/localization/settings/settings_l_polish.yml',
    'CREDITS': 'game/main_menu/localization/polish/interfaces_l_polish.yml',
    'QUIT': 'game/main_menu/localization/polish/interfaces_l_polish.yml',
}


def one(text, key):
    if not re.search(r'^\ufeff?l_polish:\s*$', text, re.MULTILINE):
        raise ValueError('language header')
    matches = [line for line in text.splitlines() if re.match(r'\s*'+re.escape(key)+r'\s*:', line)]
    if len(matches) != 1:
        raise ValueError('missing/duplicate key')
    found = re.fullmatch(r'\s*'+re.escape(key)+r':\s*(?:\d+\s*)?"([^"\\]*)"\s*', matches[0])
    if not found or any(c in found[1] for c in '$[]@#'):
        raise ValueError('unsupported localization syntax')
    return found[1]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


assert one('l_polish:\n TEST:0 "public caption"', 'TEST') == 'public caption'
for text in ['l_polish:\n OTHER: "x"', 'l_polish:\n TEST: "a"\n TEST: "b"',
             'l_english:\n TEST: "x"', 'l_polish:\n TEST: "[Dynamic]"']:
    try:
        one(text, 'TEST')
    except ValueError:
        pass
    else:
        raise AssertionError('unsupported fixture accepted')

archive_path = ROOT/'build/reports/ck3-menu-expansion-offline-20261024.json'
archive = json.loads(archive_path.read_text(encoding='utf-8-sig'))
resource_hashes = {p: sha(GAME/p) for p in SOURCES.values()}
rows = []
for row in archive['result']:
    key = row['declaration_text_key']
    source = SOURCES[key]
    value = one((GAME/source).read_text(encoding='utf-8-sig'), key)
    assert row['runtime_text'] == [value]
    rows.append(dict(menu_id=row['menu_id'], key=key, source=source, matches_archive=True))
assert len(rows) == 4
assert resource_hashes == {p: sha(GAME/p) for p in SOURCES.values()}
result = dict(kind='EU5MenuLocalizedKeysOffline20261024', archive_sha256=sha(archive_path),
              tool_sha256=sha(pathlib.Path(__file__)), resource_sha256=resource_hashes,
              rows=rows, matched=4, expected=4, fixtures=dict(accepted=1, refused=4),
              locale='explicit Polish resources, not a fresh active-language measurement',
              process_reads=0, game_calls=0, game_start=0)
dest = ROOT/'build/reports/menu-localized-keys-offline-20261024.json'
dest.write_text(json.dumps(result, indent=2)+'\n', encoding='utf-8')
print('LOCALIZED_KEYS_OK 4/4; fixtures accepted1/refused4; game_start=0')

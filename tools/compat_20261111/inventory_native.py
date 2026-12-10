"""Inventory of own source contracts. No game/process reads, compilation or native edits.
Local includes are traversed conservatively, without evaluating preprocessor
conditions. Numeric leads are lexical candidates, NOT confirmed RVAs or layouts.
"""
from __future__ import annotations
import hashlib
import json
import re
from collections import Counter
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
NATIVE = ROOT / 'native'
OUTPUT = ROOT / 'build/reports/compat-inventory-20261111.json'
OLD_EXE = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
NEW_EXE = 'DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33'
TOKEN = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.S)
HEX = re.compile(r'\b0[xX][0-9a-fA-F]+(?:[uUlL]*)\b')
NUMBER = re.compile(r'\b(?:0[xX][0-9a-fA-F]+|[0-9]+)(?:[uUlL]*)\b')
INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)
TYPE_WORD = re.compile(r'registered|registration|descriptor|(?:\btype\b)|(?:\bkey\b)', re.I)

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()

def rel(path):
    return path.relative_to(ROOT).as_posix()

def clean(text, strings=True):
    def replace(m):
        if not strings and not m.group().startswith('/'):
            return m.group()
        return ''.join('\n' if c == '\n' else ' ' for c in m.group())
    return TOKEN.sub(replace, text)

def native_hashes():
    return {rel(p): sha(p) for p in sorted(NATIVE.rglob('*')) if p.is_file() and p.suffix in ('.c', '.inc', '.h')}

BEFORE = native_hashes()
texts, closure, edges, missing = {}, set(), [], []

def walk(path):
    path = path.resolve()
    if path in closure:
        return
    if not path.is_relative_to(NATIVE):
        raise RuntimeError('Local include escapes native source scope')
    closure.add(path)
    text = path.read_text(encoding='utf-8-sig')
    texts[path] = text
    comment_free = clean(text, False)
    for match in INCLUDE.finditer(comment_free):
        target = (path.parent / match.group(1)).resolve()
        edge = {'from': rel(path), 'line': comment_free.count('\n', 0, match.start())+1,
                'to': rel(target), 'conditional_paths_not_evaluated': True}
        edges.append(edge)
        if target.is_file():
            walk(target)
        else:
            missing.append(edge)

walk(NATIVE / 'eu5access_inprocess.c')
core_closure = set(closure)
walk(NATIVE / 'version_proxy_passive.c')

def refs(file, needles):
    lines = (ROOT / file).read_text(encoding='utf-8-sig').splitlines()
    return {'file': file, 'evidence': [{'needle': needle, 'lines': [i+1 for i,line in enumerate(lines) if needle in line]} for needle in needles]}

def contract(name, sources, details, consumers, required):
    return {'name': name, 'references': [refs(f,n) for f,n in sources], 'old_contract': details,
            'consumers': consumers, 'new_exe_requirement': required, 'new_exe_validated': False}

contracts = [
 contract('K-EXE: initialization and provenance', [
  ('native/eu5access_inprocess.c', ['expected_sha256', 'static BOOL exact_game_hash(', 'if (!self || !exact_game_hash())', '(void)db_start()']),
  ('native/version_proxy_passive.c', ['Sleep(EU5_CORE_DELAY_MS)', 'EU5AccessAutoRun']),
  ('tools/mcp_eu5/winpipe.py', ['EXPECTED_EXE_SHA256', 'def install(', 'exe_hash_mismatch', 'def verified_process(']),
  ('Update-InProcessCore.ps1', [OLD_EXE]), ('Install-InProcess.ps1', [OLD_EXE])],
  {'exe_sha256': OLD_EXE, 'proxy': 'EU5_ACTIVE version_proxy_passive.c; no EXE hash gate in proxy',
   'core_order': 'exact hash before speech, keyboard hook, IPC and GUI reads',
   'mcp': 'install provenance before process/pipe; no PID returns game_not_running first'},
  ['all game-dependent reads/calls', 'installer', 'MCP'], 'Preserve refusal until the complete admitted capability contract is established.'),
 contract('K-GUI: global roots and primitive widgets', [
  ('native/eu5access_inprocess.c', ['#define BUTTON_VTABLE_RVA', '#define TEXT_VTABLE_RVA', '#define WINDOW_VTABLE_RVA', '#define WIDGET_VTABLE_RVA', '#define UBER_WIDGET_VTABLE_RVA', '#define TESTER_ROW_VTABLE_RVA', 'static BOOL child_list(', 'static BOOL linked_child(', 'static BOOL object_name_is(']),
  ('native/gui_root_discovery.inc', ['GUI_ROOT_TABLE_RVA', 'GUI_ROOT_SLOTS', 'ng_frontend_identity()'])],
  {'root_table_rva': '0x75DE0A8', 'slots': 16, 'record_bytes': 16,
   'vtable_rvas': {'button':'0x631BF20','textbox':'0x630BC60','window':'0x6565C10','widget':'0x6566B50','uberwidget':'0x6315CE8','hbox':'0x630F7E0'},
   'offsets': {'state':'0xD8','context':'0xE0','parent':'0xF0','children':'0xF8','count':'0x104','alpha':'0x110','size':'0x130','name':'0x198'},
   'contexts': 'normally two; one requires repeated ng_frontend_identity proof',
   'root_slot': 'pointer0, occupied byte8, padding zero, repeated table'},
  ['all GUI readers/actors', 'MCP both-surface ACK'], 'Confirm root storage, classes, bounded reciprocal links and current state with inverse samples.'),
 contract('Frontend identity required by root discovery', [
  ('native/new_game_transition.inc', ['static BOOL ng_frontend_identity(', '0x8382498', '0x83823E0']),
  ('native/gui_root_discovery.inc', ['BOOL single=ng_frontend_identity()']),
  ('native/eu5access_inprocess.c', ['f->tool_dialog_count==1u && !ng_frontend_identity()'])],
  {'global_rvas':['0x8382498','0x83823E0'],'vtable_rvas':['0x62914B0','0x62BD958','0x62BD220'],'nested_offset':8,'snapshots':2},
  ['bounded discovery', 'single-context menu', 'frontend/map return'], 'Re-establish public phase identity even for minimal menu; do not expand to account fields.'),
 contract('Menu reader542F and sibling families', [
  ('native/eu5access_inprocess.c', ['static Context read_menu(', 'static BOOL build_menu_from_found(', 'static Discovery discover_context(', 'resolve_achievements_window', 'achievements_family_state', '0x24018', '0x4018'])],
  {'reader':'542F with Polish applied-caption identity; reverted +0x908 experiment is NOT active',
   'textbox_field':'0x3C8','required_ids':[1,7,9],'optional_ids':[0,2,3,4,5,6,8],
   'anonymous_id6':'same lower group immediately before Settings',
   'hidden_low20':{'settings':'0x4018','achievements':'0x24018'},
   'startup':'tool-dialog/tester checks, achievements resolver and loading-state dependency'},
  ['physical menu', 'menu account entries', 'tooltip source', 'return confirmation', 'MCP open/back'],
  'Confirm required/optional bindings, hidden sibling families and blocked inverse states; legacy ID0 remains separate.'),
 contract('PdxString and stable bounded text', [
  ('native/pdx_string.inc', ['static BOOL pdx_read_utf8(', 'header[15]', 'capacity&=']),
  ('native/eu5access_inprocess.c', ['static BOOL read_text_field(', '0x3C8'])],
  {'bytes':16,'inline_length_byte':15,'heap_flag':'0x80 in byte15','heap_offsets':{'pointer':0,'length':8,'capacity':12},'inline_max':14,
   'repeat':'heap payload twice plus unchanged header; caller UTF decoding/limit separate'},
  ['menu','Credits','all string consumers'], 'Confirm representation/ownership and zero-publication refusal; fixtures alone do not prove the new game layout.'),
 contract('Tester startup model/action', [
  ('native/tester_activation.inc', ['static BOOL tester_model_binding(', '0x75ED470', '0x844E208', '1558', '0x6563800', '0x311AB70'])],
  {'key_rva':'0x75ED470','registration_rva':'0x844E208','registered_type':1558,'callback_vtable':'0x6563800','callback_function':'0x311AB70',
   'table':'row+1B0 pointer,+1BC mask,+1C0 overflow;48-byte buckets;64-byte binding records'},
  ['startup tester and OK','initial menu reachability'], 'Re-establish registration ordinal, table format, callback ABI and HWND ownership.'),
 contract('Credits Back/document and independent MCP ACK', [
  ('native/credits_back.inc', ['vtables[9]', 'Wstecz', 'static BOOL credits_snapshot(']),
  ('native/credits_content.inc', ['JominiCreditsWindow', '0x6319C88', '0x657D1B0', '0x329F550']),
  ('native/diagnostic_bridge_worker.inc', ['static BOOL db_surface_once(', 'JominiFrontEndCreditsView', 'static BOOL db_credits_current(', 'static BOOL db_ack_current('])],
  {'extra_vtables':{'vbox':'0x630FE00','scroll':'0x6319C88','callback':'0x657D1B0'},'callback_slot10_function':'0x329F550',
   'back':'outer button + separate inner back_button + fixed reciprocal chain + applied Wstecz text',
   'surfaces':['JominiFrontEndCreditsView','JominiCreditsWindow'],
   'ack':'both state snapshots independent of document loading; lazy absent document before open handled explicitly',
   'document':'separate full text; scroll controls retained as layout evidence only, not navigation'},
  ['Credits physical reader/back','MCP open/back'], 'Confirm outer/inner identity, both visible/closed surfaces and inverse state; retained text is not visibility proof.'),
 contract('Full native primary event and surface/picker guards', [
  ('native/menu_activation.inc', ['MenuPrimaryEvent', '0xCE0110', '0x32921B0', '0x3291E20', '0xBA4760', '0x328F3F0', '0x30DC670', '0x30DC420', '0x30DE7A0', '0x631D9B8', 'const unsigned groups[6]', 'const unsigned slots[6]', 'db_public_scope'])],
  {'functions':{'mode':'0xCE0110','block':'0x32921B0','event':'0x3291E20','tick':'0xBA4760','lists':'0x328F3F0','to_screen':'0x30DC670','to_local':'0x30DC420','pick':'0x30DE7A0'},
   'action_model_vtable':'0x631D9B8','button_offsets':['0x8F0','0x8F8','0xA00'],
   'action_group_offsets':['0x470','0x2D0','0x510','0x2F0','0x3D0','0x310'],
   'model_vslots':['0x80','0x90','0x98','0xD8','0xE0','0xE8'],
   'modal_counts':['0x2CC','0x2FC','0x314','0x2E4','0x1CC'],'focus':['0x118','0x120'],'capture':['0x130','0x148','0x150'],
   'event':'types12 then13,flags1,button2; exact point/device/modifier ABI; postcall identity and GUI result'},
  ['menu','Credits Back','other native button actions'], 'Confirm each called function ABI/instructions, callbacks and picker semantics before any event; preserve privacy guards.'),
 contract('MCP transport versus game-facing contract', [
  ('native/diagnostic_bridge_transport.inc', ['DB_CORE_BUILD', 'db_start', 'db_trace_foreground']),
  ('native/diagnostic_bridge_authorization.inc', ['db_actor_authorized', 'db_diagnostic_request']),
  ('native/diagnostic_bridge_window.inc', ['db_prepare_window', 'db_window_current']),
  ('native/diagnostic_bridge_worker.inc', ['static BOOL db_worker_tick(', 'db_prepare_window', 'db_window_current'])],
  {'wire':'EUD1 17 fields, operation allowlist,128 non-evicted receipts,same-user local pipe,exact session/request',
   'background':'unique own primary HWND/thread and native guards; no diagnostic OS foreground requirement',
   'physical':'real-key freshness and foreground unchanged',
   'scope':['status','metadata','open_credits','back_from_credits','focus_game','request status']},
  ['temporary MCP diagnostics'], 'Retain protocol only with provenance review; GUI/actor contracts still need porting; background runtime not yet confirmed.'),
]

routes = [
 ('native/eu5access_inprocess.c', ['tta_step(', 'mp_step(', 'dw_step(', 'am_step(', 'legal_step(', 'sp_step(', 'lg_step(', 'ca_step(', 'ld_step(', 'si_step(', 'st_step(', 'ng_step(', 'nr_step(', 'dm_step(', 'menu_account_discover(', 'credits_document_load(']),
 ('native/menu_activation.inc', ['menu_focus_known', 'st_owned_tooltip', 'am_modal_window', 'si_modal_window', 'dw_modal_window', 'db_public_scope']),
 ('native/gui_root_discovery.inc', ['ng_frontend_identity'])]

def family(name):
    groups=[(('diagnostic_',),'diagnostic_transport_worker'),(('map_',),'map_lobby_countries_rules'),(('tooltip_',),'tooltip'),(('settings_',),'settings'),(('new_game_',),'frontend_new_game'),(('load_game_',),'load_game'),(('dlc_',),'dlc_mods'),(('create_account_','login_','legal_','social_','account_','menu_account'),'account_documents'),(('credits_','achievements_'),'credits_achievements')]
    return next((group for prefixes,group in groups if name.startswith(prefixes)), 'core_menu_shared')

files, large, small, type_lines, casts = [], [], [], [], []
family_counts = Counter()
for path in sorted(closure):
    source=texts[path]; stripped=clean(source)
    lines=stripped.splitlines(); own=source.splitlines(); group=family(path.name)
    family_counts[group]+=1; candidates=0
    for lineno,line in enumerate(lines,1):
        for match in HEX.finditer(line):
            value=int(re.sub('[uUlL]+$','',match.group()),16)
            item={'file':rel(path),'line':lineno,'value':hex(value),'source':own[lineno-1].strip()[:260]}
            if 0x100000<=value<0x10000000:
                large.append(item);candidates+=1
            elif 0<value<0x10000:
                small.append(item)
        if TYPE_WORD.search(line) and NUMBER.search(line):
            type_lines.append({'file':rel(path),'line':lineno,'source':own[lineno-1].strip()[:300]})
        # Explicit function-pointer construction is a stronger lead than a generic hex.
        if re.search(r'\(\s*(?:Native\w*|[A-Z]\w*Fn|[A-Z]\w*Call|[A-Z]\w*Function|[A-Z]\w*Getter|[A-Z]\w*Setter)\s*\)',line) and (HEX.search(line) or re.search(r'\b(?:base|module)\s*\+',line)):
            casts.append({'file':rel(path),'line':lineno,'source':own[lineno-1].strip()[:350]})
    files.append({'file':rel(path),'sha256':BEFORE[rel(path)],'lines':len(own),'family':group,'rva_sized_occurrences':candidates,'in_core_conservative_closure':path in core_closure})

# Enumerate local function-pointer typedefs and every cast to them. This counts
# construction sites, not executions; indirect checked callbacks remain separate.
typedef_re = re.compile(r'\btypedef\b[^;{}]*?\(\s*(?:[A-Za-z_]\w*\s+)*\*\s*([A-Za-z_]\w*)\s*\)\s*\(', re.S)
function_types = set()
macro_values = {}
for source in texts.values():
    code = clean(source)
    function_types.update(typedef_re.findall(code))
    for m in re.finditer(r'^\s*#\s*define\s+(\w+)\s+(0x[0-9A-Fa-f]+)[uUlL]*\b', code, re.M):
        macro_values.setdefault(m.group(1), set()).add(int(m.group(2), 16))
    for m in re.finditer(r'\b([A-Z][A-Z_0-9]*RVA[A-Z_0-9]*)\s*=\s*(0x[0-9A-Fa-f]+)[uUlL]*\b', code):
        macro_values.setdefault(m.group(1), set()).add(int(m.group(2), 16))
cast_re = re.compile(r'\(\s*(' + '|'.join(sorted(function_types, key=len, reverse=True)) + r')\s*\)\s*')
function_casts = []
for path in sorted(closure):
    code = clean(texts[path])
    for match in cast_re.finditer(code):
        start = match.end()
        if start >= len(code):
            continue
        end = start
        if code[start] == '(':
            depth = 1; end += 1
            while end < len(code) and depth:
                depth += (code[end] == '(') - (code[end] == ')')
                end += 1
            expression = code[start:end]
        else:
            m = re.match(r'[A-Za-z_]\w*(?:(?:->|\.)\w+)*', code[start:])
            expression = m.group() if m else code[start:start+40].split(';')[0]
        direct = bool(re.search(r'\b(?:base|module)\s*\+|GetModuleHandleW\s*\(\s*NULL\s*\)\s*\+', expression))
        values = {int(re.sub('[uUlL]+$', '', m.group()), 16) for m in HEX.finditer(expression)}
        symbols = []
        for symbol in re.findall(r'\b[A-Z][A-Z_0-9]+\b', expression):
            if symbol in macro_values:
                symbols.append(symbol); values.update(macro_values[symbol])
        array_evidence = []
        if direct and re.search(r'\brva\s*\[', expression):
            prefix = code[:match.start()]
            arrays = list(re.finditer(r'\b(?:const\s+)?unsigned\s+rva\[\d+\]\s*=\s*\{([^}]+)\}', prefix))
            if arrays:
                nearest = arrays[-1]
                array_evidence = [hex(int(re.sub('[uUlL]+$', '', m.group()),16)) for m in HEX.finditer(nearest.group(1))]
                values.update(int(v,16) for v in array_evidence)
        function_casts.append({'file': rel(path), 'line': code.count('\n',0,match.start())+1,
            'typedef': match.group(1), 'address_expression': ' '.join(expression.split()),
            'kind': 'module_relative' if direct else 'indirect_or_other',
            'rva_candidates': [hex(v) for v in sorted(values) if 0x100000 <= v < 0x10000000],
            'symbols_resolved': sorted(set(symbols)), 'nearest_same_file_rva_array_candidates': array_evidence})
module_casts = [c for c in function_casts if c['kind'] == 'module_relative']
module_rvas = {v for c in module_casts for v in c['rva_candidates']}

receipt_path=ROOT/'build/reports/diagnostic-bridge-artifact-0217A895BEA7-20261028.json'
receipt=json.loads(receipt_path.read_text(encoding='utf-8-sig'))
baseline={v['File'].replace('\\','/'):v['Hash'].upper() for v in receipt['SourcesAfter']}
changes=[{'file':p,'receipt':baseline.get(p),'current':h} for p,h in BEFORE.items() if baseline.get(p)!=h]
if BEFORE!=native_hashes():
    raise RuntimeError('Native sources changed during inventory; report not published')
report={
 'schema':'eu5-own-source-compat-inventory-v1','created_utc':datetime.now(timezone.utc).isoformat(),
 'method':{'scope':'own source text only; no game/process reads, compilation or native edits',
  'includes':'conservative local closure; conditional branches not evaluated; NOT a call graph/runtime reachable set',
  'numbers':'comment/string-stripped hex. [0x100000,0x10000000) are RVA-sized leads; small values are possible offsets/masks/limits. Neither category is semantic proof.',
  'type_lines':'lexical type/registered/descriptor/key lines containing numbers, not a complete registration table',
  'cast_lines':'Local typedef-derived casts count construction sites, not executions. Literal/macro/enum RVAs and three manually reviewed nearest local arrays are resolved; indirect callbacks remain separate. Not exhaustive semantic call graph.',
  'curated_contracts':'source-reviewed OLD contracts with line references; no new EXE compatibility conclusion',
  'limits':['No game static analysis here','No new runtime/NVDA','Win32 constants can appear among lexical candidates']},
 'versions':{'old_exe_sha256':OLD_EXE,'old_steam_build':24187685,'target_exe_sha256':NEW_EXE,'target_steam_build':26377361,
  'target_origin':'parent fresh installation measurement2026-11-11, not reread by this inventory','installed_core_reported_sha256':receipt['CoreHash']},
 'source_provenance':{'script':rel(Path(__file__).resolve()),'script_sha256':sha(Path(__file__)),
  'baseline_receipt':rel(receipt_path),'baseline_receipt_sha256':sha(receipt_path),'native_hashes_before_equal_after':True,
  'native_file_count':len(BEFORE),'differences_from_0217_receipt':changes},
 'summary':{'core_conservative_include_files':len(core_closure),'core_plus_active_proxy_files':len(closure),'include_edges':len(edges),'unresolved_includes':len(missing),
  'rva_sized_occurrences':len(large),'distinct_rva_sized_values':len({e['value'] for e in large}),'small_hex_occurrences':len(small),
  'registration_type_evidence_lines':len(type_lines),'named_function_pointer_cast_candidates':len(casts),'function_pointer_typedefs':len(function_types),'function_pointer_cast_sites':len(function_casts),'module_relative_function_pointer_sites':len(module_casts),'distinct_module_function_rva_candidates':len(module_rvas),'files_by_family':dict(sorted(family_counts.items()))},
 'curated_minimal_contracts':contracts,'early_and_other_consumers':[refs(f,n) for f,n in routes],
 'full_core_warning':'Worker polls tooltip/map before menu and later many other controllers. Porting menu plus changing global hash DOES NOT isolate other old addresses. Diagnostic public scope protects only diagnostic work, not ordinary worker.',
 'safe_order':[
  'Preserve fail-closed hashes. Establish target PE/build and active-proxy import/export compatibility.',
  'Recover typed root table/widget/string layout and public frontend identity; bounded read-only source proof.',
  'Confirm tester/loading/menu required+optional bindings and Settings/Achievements hidden-state families.',
  'Confirm Credits both surfaces and Back outer/inner; document text separately.',
  'Confirm full native event ABI/action model/modal+focus+capture/picker/HWND; explicit open/back ACK.',
  'Before new EXE admission, port all automatically reached consumers OR explicitly isolate unsupported routes before every read/call via a capability-limited candidate. Inventory does not implement/authorize removing user features.',
  'After required contracts and fixtures: Werror build, coordinated provenance/install gates; bounded read-only runtime, then explicit open/back inverse ACK and separate NVDA.'
 ],
 'not_approved_by_hash_alone':['globals','vtable identities/slots','member/vector/hash layouts','registration ordinals/dependency counts','state/modal/focus/capture semantics','callback/native event ABI','string ownership','automatic worker consumers','fresh outcome/ACK'],
 'files':files,'include_edges':edges,'unresolved_local_includes':missing,
 'rva_sized_candidates':large,'small_hex_candidates':small,'registration_type_evidence':type_lines,'named_function_pointer_cast_candidates':casts,'function_pointer_constructions':function_casts,'function_pointer_types':sorted(function_types),
}
report['version_profile_proposal'] = {
 'status': 'proposal only; no native changes',
 'selection': 'One immutable compiled profile selected by exact EXE SHA256 before any game-dependent read. PE machine/image size/layout revision supplement hash, never substitute for it. No fallback from missing target fields to the old profile.',
 'structure': ['profile_id + SHA256 + architecture + contract revisions', 'GUI root/widget/string layouts', 'frontend identity and registration/type schemas', 'menu and Credits typed shapes/state rules', 'native event function RVAs + exact typed ABI + vslots', 'explicit capability mask and dependency closure'],
 'single_source': 'A reviewable version manifest generates/defines native constants and MCP/install expected version from the same ID. Production uses compiled small typed descriptors, not runtime Python or GUI parsing.',
 'fields': 'Named roles rather than search-and-replace numeric literals; keep RVA, object offset, registration ordinal, ABI revision and state mask as distinct types/groups. Unverified group absent/NULL and its capability disabled; zero must never become base+0.',
 'gating': 'Gate at every worker/controller entry, discovery subpath and actor before the first read/call. Gate initialization/idle/result/recovery paths too. Existing ng_frontend_identity and tooltip/map routing mean a menu-only request does not isolate the full worker.',
 'admission': 'For the new profile first admit only an independently tested read-only probe. Later a small explicitly scoped diagnostic worker may admit menu/Credits; the full ordinary worker remains refused until its automatic dependency closure is ported or deliberately isolated. This is not a proposal to silently remove current user features.',
 'abi_rule': 'An unchanged ABI/layout revision may be shared only after semantic comparison and evidence; an RVA relocation alone cannot confirm member formats or function behavior.',
 'anti_regression': 'Missing capability tests assert zero game reads/calls; target profile has no old-profile fallback; old profile retains old fixtures; deny unmatched hash before hooks/speech/pipe as today.',
 'scope_estimate': '99 explicit module-relative function-pointer construction sites resolve to70 distinct function-RVA candidates;13 other casts are indirect/checked callbacks. This is a conservative source count, not runtime reachability. Additional function identities are validated without direct calls, and globals/vtables/descriptors/layouts make the total wider.'
}
report['independent_readonly_probe_proposal'] = {
 'status': 'proposal only; not written/compiled/run',
 'process': 'One bounded external diagnostic executable, independent of EU5AccessCore, no injection or DLL loading; open only PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ, close after two snapshots or timeout.',
 'identity': 'Exact target EXE hash + canonical path + PID/creation time + module/image identity; require the selected immutable target profile. Never accept arbitrary addresses/RVAs from a command line.',
 'static_prerequisites': 'New root global/storage semantics, base widget classes and name/string formats established by targeted static analysis first. Do not reuse old RVAs as a runtime search fallback.',
 'first_snapshot': ['bounded root-table records and repeated identity', 'root/context ownership and bounded child lists', 'named layers/mainmenu panel, required public menu entries and Settings/Achievements family', 'metadata-only Credits surfaces if present; report absent/unknown separately'],
 'output': 'Only own version/process provenance, named public roles, class/parent/link checks, bounded counts/state flags/refusal category and read count/bytes/duration. No account/editor/save contents, arbitrary text dump, broad heap scan or raw memory archive.',
 'stability': 'Two complete bounded snapshots with unchanged identities/header/list owners; on invalid/ambiguous state refuse, clear result buffers and do not reuse earlier values.',
 'scope': 'No engine calls, hooks, keyboard events, SetForegroundWindow, remote threads, campaign, account operation or automatic retries. Old Core may remain fail-closed; probe does not depend on its initialization.',
 'next': 'Initially menu only. Open/closed Credits inverse samples need a separately authorized existing/manual route or the later validated new actor; read-only probe itself does not open or close anything. GUI ACK can later reuse the confirmed surface contract, separately from full Credits text.'
}
OUTPUT.parent.mkdir(parents=True,exist_ok=True)
OUTPUT.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
print(json.dumps({'report':rel(OUTPUT),'sha256':sha(OUTPUT),'summary':report['summary'],'native_sources_unchanged':True,'differences_from_0217_receipt':len(changes)},ensure_ascii=False))
"""Static configuration check, not execution of EU5/Core or a runtime fixture.
Checks research metadata against independent PE evidence and proves that the
production admission implementation equals receipt0217 after only the pinned
compile-time profile substitutions are reversed.
"""
import hashlib
import json
import re
from datetime import datetime, timezone
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
header_path=ROOT/'native/compat_db67_profile.h'
core_path=ROOT/'native/eu5access_inprocess.c'
pe_path=ROOT/'build/reports/compat-pe-20261111.json'
layout_path=ROOT/'build/reports/compat-layout-20261111.json'
receipt_path=ROOT/'build/reports/diagnostic-bridge-artifact-0217A895BEA7-20261028.json'
header=header_path.read_text(encoding='utf-8-sig')
core=core_path.read_text(encoding='utf-8-sig')
pe=json.loads(pe_path.read_text(encoding='utf-8-sig'))
layout=json.loads(layout_path.read_text(encoding='utf-8-sig'))
receipt=json.loads(receipt_path.read_text(encoding='utf-8-sig'))
normalization_path=ROOT/'tools/compat_20261111/c0db_profile_substitutions.json'
c0db_header_path=ROOT/'native/compat_c0db_profile.h'
normalization=json.loads(normalization_path.read_text(encoding='utf-8-sig'))
c0db_header=c0db_header_path.read_text(encoding='utf-8-sig')
checks=[]
def check(name,value):
    checks.append({'name':name,'pass':bool(value)})
    if not value: raise AssertionError(name)
def number(name):
    m=re.search(r'^#define\s+'+re.escape(name)+r'\s+(0x[0-9A-Fa-f]+|[0-9]+)[uUlL]*\s*(?:/\*.*)?$',header,re.M)
    if not m: raise AssertionError('numeric_macro:'+name)
    return int(m.group(1),0)
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest().upper()
inputs={p.relative_to(ROOT).as_posix():digest(p) for p in (header_path,core_path,pe_path,receipt_path,layout_path,normalization_path,c0db_header_path)}
check('C0DB_substitution_manifest_pinned',digest(normalization_path)=='CE8782CD533C42773DFBB21238E044917D8BD6F236CC51F475F18F462A37F63B')
check('C0DB_header_pinned',digest(c0db_header_path)==normalization['HeaderHash'])
check('C0DB_no_runtime_selector_or_DB67_admission',normalization['RuntimeSelector'] is False and normalization['AdmitsDB67'] is False)
check('C0DB_exact_scope',len(normalization['Sources'])==3 and len(normalization['Edits'])==17 and len(normalization['Symbols'])==9)
for symbol in normalization['Symbols']:
    if symbol['Kind']=='sha256_byte_initializer':continue
    check('C0DB_literal:'+symbol['Name'],len(re.findall(r'^#define\s+'+re.escape(symbol['Name'])+r'\s+'+re.escape(symbol['OldLiteral'])+r'$',c0db_header,re.M))==1)
c0db_initializer=re.search(r'#define C0DB_EXE_SHA256_BYTES\s*\{([^}]+)\}',c0db_header,re.S).group(1)
c0db_bytes=bytes(int(v,16) for v in re.findall(r'0x([0-9A-Fa-f]{2})\b',c0db_initializer))
check('C0DB_macro_digest_unchanged',c0db_bytes.hex().upper()==normalization['ExpectedExeHash'])
normalized_core=None
for source in normalization['Sources']:
    source_path=ROOT/source['File'].replace('\\','/')
    before_path=Path(source['BeforePath'])
    value=source_path.read_text(encoding='utf-8-sig')
    # Read text without newline translation: manifest captures original CR/LF.
    value=source_path.read_bytes().decode('utf-8')
    check('C0DB_source_pin:'+source['File'],digest(source_path)==source['AfterHash'] and digest(before_path)==source['BeforeHash'])
    edits=[e for e in normalization['Edits'] if e['File']==source['File']]
    check('C0DB_edit_count:'+source['File'],len(edits)==source['EditCount'])
    for edit in reversed(edits):
        check('C0DB_unique_edit:'+source['File']+':'+edit['Symbol'],edit['Count']==1 and value.count(edit['After'])==1)
        value=value.replace(edit['After'],edit['Before'])
    check('C0DB_exact_reverse:'+source['File'],value==before_path.read_bytes().decode('utf-8') and hashlib.sha256(value.encode('utf-8')).hexdigest().upper()==source['BeforeHash'])
    inputs[source['File'].replace('\\','/')]=digest(source_path)
    if source_path==core_path:normalized_core=value
check('C0DB_core_reverse_present',normalized_core is not None)
core=normalized_core
check('production_admission_zero',number('DB67_PRODUCTION_ADMISSION')==0)
check('runtime_not_claimed',number('DB67_RUNTIME_CONFIRMED')==0 and number('DB67_ROOT_REGISTRY_RUNTIME_CONFIRMED')==0 and number('DB67_STRING_LAYOUT_RUNTIME_CONFIRMED')==0)
hex_hash=re.search(r'^#define DB67_EXE_SHA256_HEX "([0-9A-F]{64})"$',header,re.M).group(1)
initializer=re.search(r'#define DB67_EXE_SHA256_BYTES\s*\{([^}]+)\}',header,re.S).group(1)
raw_hash=bytes(int(v,16) for v in re.findall(r'0x([0-9A-Fa-f]{2})\b',initializer))
check('hash_bytes_match_pinned_PE',raw_hash.hex().upper()==hex_hash==pe['exe_sha256'])
check('image_size_matches_PE',number('DB67_SIZE_OF_IMAGE')==pe['pe']['image_size'])
check('file_size_matches_PE',number('DB67_FILE_SIZE')==pe['pe']['file_size'])
check('machine_matches_PE',number('DB67_PE_MACHINE')==int(pe['pe']['machine'],16))
check('optional_magic_matches_PE',number('DB67_PE_OPTIONAL_MAGIC')==int(pe['pe']['optional_magic'],16))
check('steam_build_matches_receipt',number('DB67_STEAM_BUILD_ID')==int(pe['steam_build_id']))
classes={
 'DB67_VT_WIDGET_RVA':'.?AVCPdxGuiWidget@@','DB67_VT_WINDOW_RVA':'.?AVCPdxGuiWindow@@',
 'DB67_VT_BUTTON_RVA':'.?AVCPdxGuiUberButton@@','DB67_VT_TEXT_RVA':'.?AVCPdxGuiUberTextbox@@',
 'DB67_VT_UBER_WIDGET_RVA':'.?AV?$CPdxGuiUberWidget@VCPdxGuiWidget@@@@',
 'DB67_VT_HBOX_RVA':'.?AVCPdxGuiUberHBoxLayout@@','DB67_VT_VBOX_RVA':'.?AVCPdxGuiUberVBoxLayout@@',
 'DB67_VT_BUTTON_BASE_RVA':'.?AVCPdxGuiButtonBase@@','DB67_VT_TEXT_BASE_RVA':'.?AVCPdxGuiTextbox@@',
 'DB67_VT_SCROLL_RVA':'.?AVCPdxGuiUberScrollArea@@','DB67_VT_SCROLL_BASE_RVA':'.?AVCPdxGuiScrollArea@@',
 'DB67_VT_UBER_SCROLL_WIDGET_RVA':'.?AV?$CPdxGuiUberWidget@VCPdxGuiScrollArea@@@@',
 'DB67_VT_UBER_TEXT_WIDGET_RVA':'.?AV?$CPdxGuiUberWidget@VCPdxGuiTextbox@@@@',
}
for macro,name in classes.items():
    matches=[t for t in pe['types'] if t['name']==name]
    tables=[table for t in matches for d in t['descriptors'] for table in d['tables'] if table['object_offset']==0]
    check('exact_primary_RTTI:'+macro,len(matches)==1 and matches[0]['descriptor_count']==1 and len(tables)==1 and number(macro)==int(tables[0]['vtable_rva'],16))
fields={
 'DB67_ROOT_TABLE_RVA':'gui_context_registry','DB67_CONTEXT_ROOT_OFFSET':'context_root',
 'DB67_CONTEXT_TOOLTIP_ROOT_OFFSET':'context_tooltip_root','DB67_WIDGET_CONTEXT_OFFSET':'widget_context',
 'DB67_WIDGET_NAME_OFFSET':'widget_name','DB67_WIDGET_PARENT_OFFSET':'widget_parent',
 'DB67_WIDGET_CHILDREN_OFFSET':'children_pointer','DB67_WIDGET_CHILD_CAPACITY_OFFSET':'children_capacity',
 'DB67_WIDGET_CHILD_COUNT_OFFSET':'children_count','DB67_WIDGET_FLAGS_OFFSET':'widget_flags',
 'DB67_TEXT_STRING_HEADER_OFFSET':'textbox_text','DB67_BUTTON_CAPTION_OFFSET':'button_child_caption_candidate',
}
check('layout_receipt_targets_exact_DB67',layout['exe_sha256']==hex_hash and layout['exe_hash_confirmed_before_after'])
for macro,name in fields.items():
    matches=[fact for fact in layout['facts'] if fact['name']==name]
    check('static_layout_receipt:'+macro,len(matches)==1 and number(macro)==int(matches[0]['offset_hex'],16) and all(e['instruction_validated'] for e in matches[0]['evidence']))
check('registry_address_consistent',number('DB67_ROOT_REGISTRY_MANAGER_RVA')+number('DB67_ROOT_TABLE_OFFSET')==number('DB67_ROOT_TABLE_RVA'))
check('registry_in_image_bounds',number('DB67_ROOT_TABLE_RVA')+number('DB67_ROOT_SLOTS')*number('DB67_ROOT_RECORD_BYTES')<=number('DB67_SIZE_OF_IMAGE'))
old_hash=re.search(r'expected_sha256\[32\]\s*=\s*\{([^}]+)\}',core,re.S).group(1)
old_digest=bytes(int(v,16) for v in re.findall(r'0x([0-9A-Fa-f]{2})\b',old_hash)).hex().upper()
check('production_expected_digest_remains_C0DB',old_digest=='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF')
check('DB67_is_not_production_expected_digest',old_digest!=hex_hash)
source_hash=next(r['Hash'] for r in receipt['SourcesAfter'] if r['File'].replace('\\','/')=='native/eu5access_inprocess.c')
check('production_gate_unchanged_after_exact_profile_reverse',hashlib.sha256(core.encode('utf-8')).hexdigest().upper()==source_hash)
visited=set()
def include_closure(path):
    path=path.resolve()
    if path in visited:return
    visited.add(path)
    text=path.read_text(encoding='utf-8-sig')
    for name in re.findall(r'^\s*#include\s+"([^"]+)"',text,re.M):
        include_closure(path.parent/name)
include_closure(core_path)
check('research_header_not_in_production_closure',header_path.resolve() not in visited)
check('research_profile_not_referenced_in_production_closure',all('DB67_' not in p.read_text(encoding='utf-8-sig') for p in visited))
check('inputs_unchanged_during_check',all(digest(ROOT/p)==h for p,h in inputs.items()))
report={'kind':'StaticResearchProfileGuardCheck','created_utc':datetime.now(timezone.utc).isoformat(),
 'checks':checks,'passed':len(checks),'inputs':inputs,'script_sha256':digest(Path(__file__)),
 'unknown_default_admission':'The production exact-digest gate equals0217 after the pinned17 substitutions are reversed and the profile literals/digest are checked; it still expectsC0DB; this research header is absent from its include closure. DB67 production_admission and runtime flags are zero.',
 'limits':['No Core execution','No new game runtime','Static configuration/receipt assertions, not C behavior fixtures','Layout/registry instruction evidence is not re-derived by this check'],
 'game_started':False,'game_memory_read':False,'production_modified':'compile-time C0DB profile extraction only; exact reverse proof in checks','installed_files_modified':False}
output=ROOT/'build/reports/compat-profile-guard-20261111.json'
output.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
print(json.dumps({'passed':len(checks),'report':output.relative_to(ROOT).as_posix(),'sha256':digest(output)}))
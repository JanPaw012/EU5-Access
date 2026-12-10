"""Derive candidate GUI type addresses from an explicitly selected EU5 EXE.

Static PE/RTTI only. No game execution, process reads, code-body exports,
field-offset inference, native-ABI inference or automatic DLL admission.
The dated PE parser remains a shared implementation and historical evidence;
this entry point has no build hash, fixed RVA or installation-path assumption.
"""
from __future__ import annotations
import argparse
from dataclasses import dataclass
import datetime
import hashlib
import json
import os
from pathlib import Path
import struct
import sys
import tempfile

from compat_pe_20261111 import PE

ROLES = {
    'widget_root_layer': '.?AVCPdxGuiWidget@@',
    'window': '.?AVCPdxGuiWindow@@',
    'container': '.?AVCPdxGuiContainer@@',
    'button': '.?AVCPdxGuiUberButton@@',
    'button_base': '.?AVCPdxGuiButtonBase@@',
    'textbox': '.?AVCPdxGuiUberTextbox@@',
    'textbox_base': '.?AVCPdxGuiTextbox@@',
    'uber_widget': '.?AV?$CPdxGuiUberWidget@VCPdxGuiWidget@@@@',
    'hbox': '.?AVCPdxGuiUberHBoxLayout@@',
    'vbox': '.?AVCPdxGuiUberVBoxLayout@@',
    'scroll': '.?AVCPdxGuiUberScrollArea@@',
    'scroll_base': '.?AVCPdxGuiScrollArea@@',
    'frontend_main_view_model': '.?AVCFrontEndMainView@@',
    'credits_view_model': '.?AVCJominiFrontEndCreditsView@@',
    'credits_window_model': '.?AVCJominiCreditsWindow@@',
    'button_click_model': '.?AVCPdxGuiUberButtonClickAction@@',
}


class Refusal(ValueError):
    pass


@dataclass(frozen=True)
class Snapshot:
    data: bytes
    sha256: str
    identity: tuple[int, ...]


def _identity(stat):
    # Windows path stat and descriptor fstat may expose different ctime semantics.
    # File identity, exact size/mtime and the full before/after hash are compared.
    return (stat.st_dev, stat.st_ino, stat.st_size, stat.st_mtime_ns)


def read_snapshot(path: Path) -> Snapshot:
    before = _identity(path.stat())
    if before[2] <= 0 or before[2] > 2 * 1024**3:
        raise Refusal('image_file_size_out_of_bounds')
    with path.open('rb') as stream:
        if _identity(os.fstat(stream.fileno())) != before:
            raise Refusal('image_changed_while_opening')
        data = stream.read(before[2] + 1)
        after_handle = _identity(os.fstat(stream.fileno()))
    if len(data) != before[2] or before != after_handle or before != _identity(path.stat()):
        raise Refusal('image_changed_during_read')
    return Snapshot(data, hashlib.sha256(data).hexdigest().upper(), before)


def _type_candidate(role, name, located):
    descriptors = located['descriptors']
    if not descriptors:
        return None, {'role': role, 'reason': 'missing_type', 'descriptor_count': 0}
    primary = [(d, t) for d in descriptors for t in d['tables']
               if t['object_offset'] == 0 and t['constructor_displacement_offset'] == 0]
    if len(descriptors) != 1 or len(primary) != 1:
        return None, {'role': role, 'reason': 'ambiguous_type' if len(descriptors) > 1 or len(primary) > 1
                      else 'missing_primary_vtable', 'descriptor_count': len(descriptors),
                      'primary_vtable_count': len(primary)}
    descriptor, table = primary[0]
    bases = table['hierarchy']['bases']
    if not bases or bases[0]['name'] != name:
        return None, {'role': role, 'reason': 'type_hierarchy_mismatch'}
    return {
        'role': role, 'exact_type_name': name,
        'type_descriptor_rva': descriptor['type_descriptor_rva'],
        'primary_vtable_rva': table['vtable_rva'], 'col_rva': table['col_rva'],
        'hierarchy_rva': table['hierarchy_rva'], 'object_offset': 0,
        'constructor_displacement_offset': 0,
        'base_names': [b['name'] for b in bases],
        'basis': 'one_exact_descriptor_and_one_primary_table',
    }, None


def derive(exe: Path, *, roles=None, snapshot_reader=read_snapshot, pe_factory=PE):
    """All-or-nothing candidate publication; dependency arguments support local fixtures."""
    selected = ROLES if roles is None else roles
    report = {
        'kind': 'EU5GuiTypeCandidates', 'schema': 1,
        'created_utc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'exe_path': str(exe), 'status': 'refused', 'type_addresses_derived': False,
        'sha256_before': None, 'sha256_after': None, 'snapshot_stable': False,
        'image_size': None, 'required_role_count': len(selected), 'types': [], 'refusals': [],
        'field_offsets': {'status': 'unresolved', 'values': {}},
        'native_abi': {'status': 'unresolved', 'values': {}},
        'runtime_compatibility': 'not_measured', 'dll_admission': False,
        'process_reads': 0, 'native_calls': 0, 'game_started': False,
        'game_copy_bytes': 0, 'code_body_export_bytes': 0,
        'limitations': [
            'Type addresses identify static candidates only; they do not prove layout, visibility, ownership or actions.',
            'Exact class names and the shared AMD64 MSVC RTTI parser are explicit assumptions.',
            'Missing or ambiguous required roles refuse the whole candidate set; no old-address fallback.',
        ],
    }
    try:
        first = snapshot_reader(exe)
        report['sha256_before'] = first.sha256
    except (OSError, Refusal) as error:
        report['refusals'].append({'reason': str(error) if isinstance(error, Refusal) else 'image_read_failed'})
        return report
    candidates = []
    try:
        pe = pe_factory(first.data)
        report['image_size'] = pe.image_size
        for role, name in selected.items():
            candidate, refusal = _type_candidate(role, name, pe.locate_type(name))
            if refusal:
                report['refusals'].append(refusal)
            else:
                candidates.append(candidate)
    except (ValueError, struct.error, UnicodeError, IndexError, KeyError):
        report['refusals'].append({'reason': 'invalid_or_unsupported_pe_rtti'})
    try:
        last = snapshot_reader(exe)
        report['sha256_after'] = last.sha256
        report['snapshot_stable'] = first.sha256 == last.sha256 and first.identity == last.identity
        if not report['snapshot_stable']:
            report['refusals'].append({'reason': 'image_changed_during_derivation'})
    except (OSError, Refusal) as error:
        report['refusals'].append({'reason': str(error) if isinstance(error, Refusal) else 'final_image_read_failed'})
    if not report['refusals'] and len(candidates) == len(selected) and selected:
        report['types'] = candidates
        report['status'] = 'candidate_only'
        report['type_addresses_derived'] = True
    elif not selected:
        report['refusals'].append({'reason': 'no_required_roles'})
    return report


def write_report(path: Path, report):
    path.parent.mkdir(parents=True, exist_ok=True)
    name = None
    try:
        with tempfile.NamedTemporaryFile('w', encoding='utf-8', newline='\n',
                                         dir=path.parent, prefix=path.name + '.', suffix='.tmp', delete=False) as stream:
            name = Path(stream.name)
            json.dump(report, stream, ensure_ascii=False, indent=2)
            stream.write('\n')
        os.replace(name, path)
    finally:
        if name is not None and name.exists():
            name.unlink()


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', required=True, type=Path, help='EXE read in place; never copied or executed')
    parser.add_argument('--report', required=True, type=Path, help='Own metadata JSON output')
    args = parser.parse_args(argv)
    exe, destination = args.exe.resolve(), args.report.resolve()
    if exe == destination or (exe.exists() and destination.exists() and os.path.samefile(exe, destination)):
        parser.error('--report must not overwrite the input image')
    report = derive(exe)
    report['tool_sha256'] = hashlib.sha256(Path(__file__).read_bytes()).hexdigest().upper()
    parser_path = Path(__file__).with_name('compat_pe_20261111.py')
    report['shared_parser'] = {'file': parser_path.name,
                               'sha256': hashlib.sha256(parser_path.read_bytes()).hexdigest().upper()}
    write_report(destination, report)
    print(json.dumps({'status': report['status'], 'roles': len(report['types']),
                      'refusals': report['refusals'], 'sha256': report['sha256_before'],
                      'report': str(destination)}, ensure_ascii=False))
    return 0 if report['status'] == 'candidate_only' else 2


if __name__ == '__main__':
    sys.exit(main())
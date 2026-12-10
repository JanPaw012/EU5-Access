"""Read only the tester outcome counters of the exact A142 Core."""
import ctypes
from ctypes import wintypes as w
from datetime import datetime, timezone
import json
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools/mcp_eu5'))
from winpipe import Identity, MODULEENTRY32W, Provenance, WindowsAPI, normalized_path

EXE = Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
EXE_HASH = '5D52D6329A34D3978533BE7492882A807A92AA964E25D94E991B3233865C4BDE'
CORE_HASH = 'A142AC6E074A3A5212287395AD201395CD6BCFD575A695FCDF0ADF965BD9E0C0'
OWN_FILES = {'Core': 'EU5AccessCore.dll', 'Proxy': 'VERSION.dll',
             'Controller': 'nvdaControllerClient.dll', 'License': 'EU5Access-NVDA-license.txt'}
# CodeView S_LDATA32 records from the PDB linked with A142.
RANGES = {'serial': (0x4BCCC, 4), 'hook_installed': (0x4BCD0, 8),
          'post_reason': (0x4BCEC, 4), 'post_error': (0x4BCE8, 4),
          'failed_latch': (0x4417C, 4), 'fault_latch': (0x44180, 4),
          'outcome': (0x4BCAC, 32)}
RESULT_FIELDS = ('serial', 'phase', 'called', 'returned', 'fault',
                 'rds_reason', 'rds_ranges', 'terminal')


class TesterProvenance(Provenance):
    def install_identity(self):
        manifest = json.loads(self.manifest.read_text(encoding='utf-8-sig'))
        if (manifest['Mode'] != 'Active' or manifest['ExeHash'] != EXE_HASH or
                manifest['Files']['Core'] != CORE_HASH or
                set(manifest['Files']) != set(OWN_FILES) or self._hash(EXE) != EXE_HASH):
            raise RuntimeError('WRONG_INSTALLATION')
        for key, name in OWN_FILES.items():
            if self._hash(EXE.parent / name) != manifest['Files'][key]:
                raise RuntimeError('OWN_FILE_CHANGED')
        return EXE_HASH, CORE_HASH


def main():
    api = WindowsAPI()
    provenance = TesterProvenance(ROOT / 'build/inprocess-install.json', EXE, api)
    trial = json.loads((ROOT / 'build/reports/core-5d52-tester-start-20261202-03.json')
                       .read_text(encoding='utf-8-sig'))
    pid = provenance.discover_pid()
    expected = Identity(trial['ProcessId'], f'{trial["Creation"]:016X}', EXE_HASH, CORE_HASH)
    handle, _ = provenance.verified_process(pid, expected)
    api.close(handle)
    snapshot = api.k.CreateToolhelp32Snapshot(8 | 16, pid)
    if snapshot == api.INVALID_HANDLE:
        raise RuntimeError('MODULE_SNAPSHOT')
    matches = []
    try:
        entry = MODULEENTRY32W()
        entry.dwSize = ctypes.sizeof(entry)
        okay = api.k.Module32FirstW(snapshot, ctypes.byref(entry))
        while okay:
            if normalized_path(entry.szExePath) == normalized_path(EXE.parent / OWN_FILES['Core']):
                matches.append((int(entry.modBaseAddr), int(entry.modBaseSize)))
            okay = api.k.Module32NextW(snapshot, ctypes.byref(entry))
    finally:
        api.close(snapshot)
    if len(matches) != 1:
        raise RuntimeError('CORE_MODULE_AMBIGUOUS')
    base, size = matches[0]
    handle = api.k.OpenProcess(0x1000 | 0x100000 | 0x10, False, pid)
    if not handle:
        raise RuntimeError('READ_ONLY_HANDLE')
    rpm = api.k.ReadProcessMemory
    rpm.argtypes = [w.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t,
                    ctypes.POINTER(ctypes.c_size_t)]
    rpm.restype = w.BOOL
    def collect():
        result = {}
        for name, (rva, length) in RANGES.items():
            if rva + length > size:
                raise RuntimeError('CORE_RVA_OUTSIDE_IMAGE')
            value = ctypes.create_string_buffer(length)
            received = ctypes.c_size_t()
            if not rpm(handle, base + rva, value, length, ctypes.byref(received)) or received.value != length:
                raise RuntimeError('INCOMPLETE_METADATA')
            if name == 'outcome':
                result[name] = dict(zip(RESULT_FIELDS, struct.unpack('<8I', value.raw)))
            else:
                number = int.from_bytes(value.raw, 'little')
                result[name] = bool(number) if name == 'hook_installed' else number
        return result
    try:
        result = collect()
        if result != collect() or api.k.WaitForSingleObject(handle, 0) != 258:
            raise RuntimeError('OUTCOME_CHANGED')
        check, _ = provenance.verified_process(pid, expected)
        api.close(check)
    finally:
        api.close(handle)
    report = dict(kind='EU55D52TesterOutcome', pid=pid, creation=expected.creation,
                  core_sha256=CORE_HASH, metadata=result, reads=2 * len(RANGES),
                  private_payload_reads=0, game_calls=0)
    path = ROOT / ('build/reports/tester-5d52-outcome-'
                   + datetime.now(timezone.utc).strftime('%Y%m%d-%H%M%S-%f') + '.json')
    path.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(report))
    print('REPORT=' + str(path))


if __name__ == '__main__':
    main()

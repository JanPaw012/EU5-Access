"""Bounded read of own DLL job metadata only; no action or game GUI payload."""
import ctypes
from ctypes import wintypes as w
import datetime
import hashlib
import json
from pathlib import Path
import struct
import sys

root = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(root / 'tools/mcp_eu5'))
from winpipe import Identity, MODULEENTRY32W, Provenance, WindowsAPI

pid = 16216
expected = Identity(pid, '01DD72AFC49AB72A',
    'DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33',
    'D72F19392A8EBBF0991D41341766212E94244D1BA41637E12F59C2CF9238E111')
exe = Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
symbols_path = root / 'build/reports/tester-core-symbols-d72f-20261112.json'
symbol_bytes = symbols_path.read_bytes()
symbols = json.loads(symbol_bytes)
assert symbols['core_sha256'] == expected.core_sha256 and symbols['code_non_relocation_bytes_identical']
layout_bytes = (root / 'build/reports/tester-job-layout-20261112.json').read_bytes()
layout = json.loads(layout_bytes.decode('utf-8-sig'))
assert layout['size'] == 31512 and layout['state'] == 31492
api = WindowsAPI()
provenance = Provenance(root / 'build/inprocess-install.json', exe, api)
pin, identity = provenance.verified_process(pid, expected)
api.close(pin)
snapshot = api.k.CreateToolhelp32Snapshot(8 | 16, pid)
assert snapshot != api.INVALID_HANDLE
entry = MODULEENTRY32W()
entry.dwSize = ctypes.sizeof(entry)
matches = []
try:
    ok = api.k.Module32FirstW(snapshot, ctypes.byref(entry))
    while ok:
        if entry.szModule.casefold() == 'eu5accesscore.dll':
            matches.append((int(entry.modBaseAddr), int(entry.modBaseSize)))
        ok = api.k.Module32NextW(snapshot, ctypes.byref(entry))
finally:
    api.close(snapshot)
assert len(matches) == 1
base, size = matches[0]
handle = api.k.OpenProcess(0x1000 | 0x100000 | 0x10, False, pid)
assert handle
api.k.ReadProcessMemory.argtypes = [w.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
api.k.ReadProcessMemory.restype = w.BOOL
reads = 0
def read(rva, n):
    global reads
    assert 0 <= rva < size and rva+n <= size and n in (4, 8)
    reads += 1
    assert reads <= 100
    out = ctypes.create_string_buffer(n)
    got = ctypes.c_size_t()
    assert api.k.ReadProcessMemory(handle, base+rva, out, n, ctypes.byref(got)) and got.value == n
    return int.from_bytes(out.raw, 'little')
def collect():
    result = {}
    pointer_names = {'s67t_hook', 's67t_hwnd'}
    for name, value in symbols['symbols'].items():
        v = read(int(value, 16), 8 if name in pointer_names else 4)
        result[name] = bool(v) if name in pointer_names else v
    job = int(symbols['symbols']['s67t_job'], 16)
    result['job'] = {name:read(job+layout[name], 4) for name in
        ('thread','accepted','finished','generation','serial','state','cancelled','called','returned')}
    return result
try:
    first, second = collect(), collect()
    assert first == second, 'OWN_JOB_METADATA_CHANGED'
    pin, final = provenance.verified_process(pid, expected)
    api.close(pin)
finally:
    api.close(handle)
report = dict(kind='EU5OwnCoreTesterJobRead', pid=pid, creation=expected.creation, core_sha256=expected.core_sha256,
              symbols_sha256=hashlib.sha256(symbol_bytes).hexdigest().upper(),
              layout_sha256=hashlib.sha256(layout_bytes).hexdigest().upper(),
              metadata=first, reads=reads, private_payload_reads=0, game_calls=0, actions=0)
destination = root / ('build/reports/tester-own-job-'+datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%d-%H%M%S-%f')+'.json')
destination.write_text(json.dumps(report, indent=2)+'\n', encoding='utf-8')
print(json.dumps(report))
print('REPORT='+str(destination))

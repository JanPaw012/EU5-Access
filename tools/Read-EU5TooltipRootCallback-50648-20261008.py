"""One-session, metadata-only root property callback scope probe.

Independent derivative of the reviewed RootAst probe. It preserves that tool
and its report. No game writes/calls/input, tree scan, AST or text payload reads.
Parent reviews this file and obtains terminal approval before execution.
"""
import ctypes as c
from ctypes import wintypes as w
import hashlib
import pathlib
import struct
import time

PID, CREATION = 50648, 134358954128366567
EXE = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
CORE = EXE.parent / 'EU5AccessCore.dll'
GAME_HASH = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
CORE_HASH = '3B87092C4E777B06A538939DC4BA38C63142151DC50167AD1F7DC18D2E80FDFB'
SOURCE, CONTEXT, TEXT_VT = 0x38D86CA2400, 0x38D8C231C00, 0x630BC60
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-root-callback-50648-20261008.txt'


class ProbeRefused(Exception):
    pass


def require(condition, reason):
    if not condition:
        raise ProbeRefused(reason)


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest().upper()


def same_path(a, b):
    return str(pathlib.Path(a).resolve()).casefold() == str(pathlib.Path(b).resolve()).casefold()


def image_size(path):
    # File header metadata only, after the exact disk hash has passed.
    with path.open('rb') as stream:
        require(stream.read(2) == b'MZ', 'disk_pe_dos')
        stream.seek(0x3C)
        pe = struct.unpack('<I', stream.read(4))[0]
        require(0x40 <= pe <= 0x100000, 'disk_pe_offset')
        stream.seek(pe)
        require(stream.read(4) == b'PE\0\0', 'disk_pe_signature')
        stream.seek(pe + 24)
        require(stream.read(2) == b'\x0b\x02', 'disk_pe_not_x64')
        stream.seek(pe + 24 + 56)
        size = struct.unpack('<I', stream.read(4))[0]
        require(0x100000 <= size < 0x40000000, 'disk_pe_image_size')
        return size


def main():
    require(c.sizeof(c.c_void_p) == 8, 'python_not_x64')
    require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_hash')
    game_size = image_size(EXE)
    k = c.WinDLL('kernel32', use_last_error=True)
    k.OpenProcess.argtypes, k.OpenProcess.restype = [w.DWORD, w.BOOL, w.DWORD], w.HANDLE
    k.ReadProcessMemory.argtypes = [w.HANDLE, c.c_void_p, c.c_void_p, c.c_size_t, c.POINTER(c.c_size_t)]
    k.ReadProcessMemory.restype = w.BOOL
    k.GetProcessTimes.argtypes = [w.HANDLE, c.POINTER(w.FILETIME), c.POINTER(w.FILETIME), c.POINTER(w.FILETIME), c.POINTER(w.FILETIME)]
    k.GetProcessTimes.restype = w.BOOL
    k.QueryFullProcessImageNameW.argtypes = [w.HANDLE, w.DWORD, w.LPWSTR, c.POINTER(w.DWORD)]
    k.QueryFullProcessImageNameW.restype = w.BOOL
    k.GetExitCodeProcess.argtypes, k.GetExitCodeProcess.restype = [w.HANDLE, c.POINTER(w.DWORD)], w.BOOL
    k.CloseHandle.argtypes, k.CloseHandle.restype = [w.HANDLE], w.BOOL
    ps = c.WinDLL('psapi', use_last_error=True)
    ps.EnumProcessModulesEx.argtypes = [w.HANDLE, c.POINTER(c.c_void_p), w.DWORD, c.POINTER(w.DWORD), w.DWORD]
    ps.EnumProcessModulesEx.restype = w.BOOL
    ps.GetModuleFileNameExW.argtypes, ps.GetModuleFileNameExW.restype = [w.HANDLE, c.c_void_p, w.LPWSTR, w.DWORD], w.DWORD
    process = k.OpenProcess(0x410, False, PID)  # QUERY_INFORMATION | VM_READ only
    require(bool(process), 'open_process')
    started, reads, bytes_read = time.monotonic(), 0, 0
    lines = [f'TT_ROOT_CALLBACK pid={PID} creation={CREATION} game_sha256={GAME_HASH} core_disk_sha256={CORE_HASH} text_reads=0 payload_reads=0 writes=0 game_calls=0']

    def read(at, size):
        nonlocal reads, bytes_read
        require(0 < size <= 16 and 0x10000 <= at <= 0x7FFFFFFFFFFF - size, 'read_range')
        require(reads < 1024 and bytes_read + size <= 16384 and time.monotonic() - started < 10,
                'probe_budget')
        reads += 1
        bytes_read += size
        buffer, count = c.create_string_buffer(size), c.c_size_t()
        require(bool(k.ReadProcessMemory(process, at, buffer, size, c.byref(count))) and count.value == size,
                'read_failed')
        return buffer.raw

    def u64(at):
        return struct.unpack('<Q', read(at, 8))[0]

    def u32(at):
        return struct.unpack('<I', read(at, 4))[0]

    def session_current():
        times = [w.FILETIME() for _ in range(4)]
        require(bool(k.GetProcessTimes(process, *[c.byref(t) for t in times])), 'process_times')
        require(times[0].dwLowDateTime + (times[0].dwHighDateTime << 32) == CREATION, 'creation_changed')
        image, length = c.create_unicode_buffer(32768), w.DWORD(32768)
        require(bool(k.QueryFullProcessImageNameW(process, 0, image, c.byref(length))) and same_path(image.value, EXE),
                'process_image')
        exit_code = w.DWORD()
        require(bool(k.GetExitCodeProcess(process, c.byref(exit_code))) and exit_code.value == 259, 'process_exited')

    try:
        session_current()
        modules, needed = (c.c_void_p * 512)(), w.DWORD()
        require(bool(ps.EnumProcessModulesEx(process, modules, c.sizeof(modules), c.byref(needed), 3)), 'module_enum')
        require(0 < needed.value <= c.sizeof(modules) and needed.value % 8 == 0, 'module_limit')
        game_base = core_base = 0
        for i in range(needed.value // 8):
            name = c.create_unicode_buffer(32768)
            require(0 < ps.GetModuleFileNameExW(process, modules[i], name, len(name)) < len(name), 'module_path')
            if same_path(name.value, EXE):
                require(not game_base, 'duplicate_game_module')
                game_base = modules[i]
            if same_path(name.value, CORE):
                require(not core_base, 'duplicate_core_module')
                core_base = modules[i]
        require(bool(game_base and core_base), 'exact_modules_missing')

        def identity():
            require(u64(SOURCE) == game_base + TEXT_VT and u64(SOURCE + 0xE0) == CONTEXT, 'source_identity')
            definition = u64(SOURCE + 0x1D8)
            require(bool(definition), 'source_definition_missing')
            cached = u64(definition + 0x58)
            require(bool(cached), 'cached_prefab_missing')
            supply = u64(cached + 0xE8)
            require(u64(cached + 0xE0) == CONTEXT and supply and u64(supply + 0xF8) == SOURCE,
                    'cached_source_binding')
            return definition, cached, supply, u64(cached), u32(cached + 0xD8)

        def callback_metadata(entry):
            callback, context_id = u64(entry + 0x1C8), u32(entry + 0x1D0)
            vt = function = 0
            if callback:
                vt = u64(callback)
                require(game_base <= vt < game_base + game_size - 24, 'callback_vt_outside_game')
                function = u64(vt + 0x10)
                require(game_base <= function < game_base + game_size, 'callback_function_outside_game')
                require(vt == u64(callback), 'callback_vt_changed')
            return callback, context_id, vt, function

        def sample():
            origin = identity()
            supply = origin[2]
            header = read(supply + 0x18, 16)
            array, capacity, count = struct.unpack('<Qii', header)
            require(0 <= count <= 128 and count <= capacity <= 1024 and
                    (not count or 0x10000 <= array <= 0x7FFFFFFFFFFF - count * 0x1D8), 'property_header')
            matches = []
            for slot in range(count):
                entry = array + slot * 0x1D8
                if u32(entry + 0x20) == 0x306:
                    matches.append((slot, entry))
            require(len(matches) == 1, 'root306_not_unique')
            slot, entry = matches[0]
            metadata = callback_metadata(entry)
            require(header == read(supply + 0x18, 16) and u32(entry + 0x20) == 0x306 and
                    metadata == callback_metadata(entry) and origin == identity(), 'sample_changed')
            return origin, array, capacity, count, slot, entry, metadata

        first, second = sample(), sample()
        session_current()
        require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_changed')
        require(first == second, 'metadata_unstable')
        origin, array, capacity, count, slot, entry, metadata = second
        callback, context_id, vt, function = metadata
        lines.append(f'SOURCE widget={SOURCE:x} context={CONTEXT:x} definition={origin[0]:x} cache={origin[1]:x} supply={origin[2]:x} cache_vt_rva={origin[3]-game_base:x} cache_flags={origin[4]:x} game_base={game_base:x} core_base={core_base:x} exact_paths=1')
        lines.append(f'PROPERTY_HEADER offset=18 array={array:x} capacity={capacity} count={count}')
        lines.append(f'ROOT306 slot={slot} entry={entry:x} callback1C8={callback:x} callback_vt_rva={vt-game_base if vt else 0:x} callback_vt10_function_rva={function-game_base if function else 0:x} contextID1D0={context_id:x} callback_present={int(bool(callback))}')
        lines.append(f'END complete=1 stable_samples=2 reads={reads} bytes={bytes_read} retained_cache_after_actor=1 callback_semantics_proven=0')
    except ProbeRefused as error:
        lines = lines[:1] + [f'END complete=0 reason={error} reads={reads} bytes={bytes_read}']
    finally:
        k.CloseHandle(process)
    REPORT.write_text('\n'.join(lines) + '\n', encoding='utf-8')
    print('\n'.join(lines))
    return 0 if lines[-1].startswith('END complete=1') else 2


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (ProbeRefused, OSError, struct.error):
        print('TT_ROOT_CALLBACK END complete=0 reason=preflight_or_os_failure text_reads=0 payload_reads=0 writes=0 game_calls=0')
        raise SystemExit(2)

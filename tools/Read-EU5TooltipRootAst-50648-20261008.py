"""One-session, metadata-only witness for the cached root's visible literal.

No writes to EU5, native calls, input, tree scan or textual payload reads.
Guarded for PID50648/creation and exact game/Core disk hashes. Parent reviews
and obtains terminal approval before execution. Post-actor metadata only.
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
SOURCE, CONTEXT, TEXT_VT, BOOL_VT = 0x38D86CA2400, 0x38D8C231C00, 0x630BC60, 0x6292C58
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-root-ast-50648-20261008.txt'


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


def main():
    require(c.sizeof(c.c_void_p) == 8, 'python_not_x64')
    require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_hash')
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
    lines = [f'TT_ROOT_AST pid={PID} creation={CREATION} game_sha256={GAME_HASH} core_disk_sha256={CORE_HASH} text_reads=0 payload_output=BOOL_only writes=0 game_calls=0']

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

        def sample():
            origin = identity()
            supply = origin[2]
            header = read(supply + 0x18, 16)
            array, capacity, count = struct.unpack('<Qii', header)
            require(0 <= count <= 128 and count <= capacity <= 1024 and
                    (not count or 0x10000 <= array <= 0x7FFFFFFFFFFF - count * 0x1D8), 'property_header')
            matches, ids = [], []
            for slot in range(count):
                entry = array + slot * 0x1D8
                prop = u32(entry + 0x20)
                ids.append(prop)
                if prop == 0x306:
                    matches.append((slot, entry))
            require(len(matches) == 1, 'root306_not_unique')
            slot, entry = matches[0]
            dependencies = (u32(entry + 0xC), u32(entry + 0x64), u32(entry + 0x104))
            expression = u64(entry + 0x188)
            tag = u64(entry + 0xD0)  # inline AST+58 literal Any+78
            type_pointer, type_vt, payload = tag & ~1, 0, entry + 0xD8
            valid, value = False, None
            if type_pointer >= 0x10000:
                type_vt = u64(type_pointer)
                # No payload is read for any other type, including native void.
                if type_vt == game_base + BOOL_VT:
                    if tag & 1:
                        payload = u64(payload)
                    if 0x10000 <= payload <= 0x7FFFFFFFFFFF - 1:
                        raw_bool = read(payload, 1)[0]
                        if raw_bool <= 1:
                            valid, value = True, bool(raw_bool)
            require(header == read(supply + 0x18, 16) and u32(entry + 0x20) == 0x306 and
                    tag == u64(entry + 0xD0) and expression == u64(entry + 0x188) and
                    dependencies == (u32(entry + 0xC), u32(entry + 0x64), u32(entry + 0x104)) and
                    origin == identity(), 'sample_changed')
            return origin, array, capacity, count, tuple(ids), slot, entry, dependencies, expression, tag, type_pointer, type_vt, valid, value

        first, second = sample(), sample()
        session_current()
        require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_changed')
        require(first == second, 'metadata_unstable')
        origin, array, capacity, count, ids, slot, entry, dependencies, expression, tag, type_pointer, type_vt, valid, value = second
        witness = valid and value is False and expression == 0 and dependencies == (0, 0, 0)
        lines.append(f'SOURCE widget={SOURCE:x} context={CONTEXT:x} definition={origin[0]:x} cache={origin[1]:x} supply={origin[2]:x} cache_vt_rva={origin[3]-game_base:x} cache_flags={origin[4]:x} game_base={game_base:x} core_base={core_base:x} exact_paths=1')
        lines.append(f'PROPERTY_HEADER offset=18 array={array:x} capacity={capacity} count={count} ids=' + ','.join(f'{prop:x}' for prop in ids))
        lines.append(f'ROOT306 slot={slot} entry={entry:x} literal_tag={tag:x} literal_type={type_pointer:x} literal_type_vt_rva={type_vt-game_base if type_vt else 0:x} indirect={int(bool(tag&1))} literal_exact_BOOL={int(valid)} literal_BOOL_value={int(value) if valid else "unknown"} dependencies_C={dependencies[0]} dependencies_64={dependencies[1]} dependencies_104={dependencies[2]} expression188={expression:x} literal_false_no_dependencies_witness={int(witness)}')
        lines.append(f'END complete=1 stable_samples=2 reads={reads} bytes={bytes_read} retained_cache_after_actor=1 actor_semantics_proven=0')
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
    except (ProbeRefused, OSError):
        print('TT_ROOT_AST END complete=0 reason=preflight_or_os_failure text_reads=0 writes=0 game_calls=0')
        raise SystemExit(2)

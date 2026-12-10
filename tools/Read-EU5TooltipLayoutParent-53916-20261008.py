"""Two metadata-only snapshots of one exact retained tooltip Layout parent.

Exact session/Core/EXE pins; QUERY_INFORMATION|VM_READ only. Read only the
source/cache identity and reciprocal root->holder->Layout edges, plus identity
and event-gate bytes of two fixed known TEXT. Geometry is reported as raw
IEEE754 DWORD bits. No DFS, text payload, names, listeners, model
payloads, getters, native calls, input or process writes.
"""
import ctypes as c
from ctypes import wintypes as w
import hashlib
import pathlib
import struct
import time

PID, CREATION = 53916, 134359532571822597
SOURCE, CONTEXT = 0x5486DAF3600, 0x548D4510000
ROOT, HOLDER, LAYOUT = 0x548662F0800, 0x548662F1400, 0x54866E1B900
TEXTS = (0x5486BBA0000, 0x5486BBA0C00)
EXE = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
CORE = EXE.parent / 'EU5AccessCore.dll'
GAME_HASH = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
CORE_HASH = '3C1AB936625EF8D7F735B9ED49A98A2F207D8E360673C985151F5457FA72C197'
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-layout-parent-53916-20261008.txt'
READ_LIMIT, BYTE_LIMIT, SECONDS_LIMIT = 256, 8 * 1024, 10
GEOMETRY_OFFSETS = (0x130, 0x134, 0x170, 0x174, 0x178, 0x17C, 0x180, 0x184)


class Refused(Exception):
    pass


def require(ok, reason):
    if not ok:
        raise Refused(reason)


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest().upper()


def same_path(a, b):
    return str(pathlib.Path(a).resolve()).casefold() == str(pathlib.Path(b).resolve()).casefold()


def main():
    require(c.sizeof(c.c_void_p) == 8, 'python_not_x64')
    require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_hash')
    k, ps = c.WinDLL('kernel32', use_last_error=True), c.WinDLL('psapi', use_last_error=True)
    k.OpenProcess.argtypes, k.OpenProcess.restype = [w.DWORD, w.BOOL, w.DWORD], w.HANDLE
    k.ReadProcessMemory.argtypes = [w.HANDLE, c.c_void_p, c.c_void_p, c.c_size_t, c.POINTER(c.c_size_t)]
    k.ReadProcessMemory.restype = w.BOOL
    k.GetProcessTimes.argtypes = [w.HANDLE] + [c.POINTER(w.FILETIME)] * 4
    k.GetProcessTimes.restype = w.BOOL
    k.QueryFullProcessImageNameW.argtypes = [w.HANDLE, w.DWORD, w.LPWSTR, c.POINTER(w.DWORD)]
    k.QueryFullProcessImageNameW.restype = w.BOOL
    k.GetExitCodeProcess.argtypes, k.GetExitCodeProcess.restype = [w.HANDLE, c.POINTER(w.DWORD)], w.BOOL
    k.CloseHandle.argtypes, k.CloseHandle.restype = [w.HANDLE], w.BOOL
    ps.EnumProcessModulesEx.argtypes = [w.HANDLE, c.POINTER(c.c_void_p), w.DWORD, c.POINTER(w.DWORD), w.DWORD]
    ps.EnumProcessModulesEx.restype = w.BOOL
    ps.GetModuleFileNameExW.argtypes = [w.HANDLE, c.c_void_p, w.LPWSTR, w.DWORD]
    ps.GetModuleFileNameExW.restype = w.DWORD
    process = k.OpenProcess(0x410, False, PID)
    require(bool(process), 'open_process')
    started, reads, bytes_read = time.monotonic(), 0, 0
    lines = [f'TT_LAYOUT_PARENT pid={PID} creation={CREATION} core_sha256={CORE_HASH} text_reads=0 native_calls=0 writes=0',
             f'SCOPE exact_edges=2 fixed_texts=2 dfs=0 listeners=0 model_payloads=0 read_limit={READ_LIMIT} byte_limit={BYTE_LIMIT} seconds_limit={SECONDS_LIMIT} after_actor=1 actor_snapshot=0']

    def budget():
        require(reads <= READ_LIMIT and bytes_read <= BYTE_LIMIT and
                time.monotonic() - started < SECONDS_LIMIT, 'budget')

    def read(at, size):
        nonlocal reads, bytes_read
        require(0 < size <= 4096 and 0x10000 <= at <= 0x7FFFFFFFFFFF - size, 'read_range')
        require(reads < READ_LIMIT and bytes_read + size <= BYTE_LIMIT, 'budget')
        budget()
        reads += 1
        bytes_read += size
        data, got = c.create_string_buffer(size), c.c_size_t()
        require(k.ReadProcessMemory(process, at, data, size, c.byref(got)) and got.value == size, 'read_failed')
        return data.raw

    def q(at):
        return struct.unpack('<Q', read(at, 8))[0]

    def u(at):
        return struct.unpack('<I', read(at, 4))[0]

    def byte(at):
        return read(at, 1)[0]

    def session():
        times = [w.FILETIME() for _ in range(4)]
        require(k.GetProcessTimes(process, *[c.byref(t) for t in times]), 'process_times')
        require(times[0].dwLowDateTime + (times[0].dwHighDateTime << 32) == CREATION, 'creation')
        path, length, status = c.create_unicode_buffer(32768), w.DWORD(32768), w.DWORD()
        require(k.QueryFullProcessImageNameW(process, 0, path, c.byref(length)) and same_path(path.value, EXE), 'image')
        require(k.GetExitCodeProcess(process, c.byref(status)) and status.value == 259, 'exited')

    def module_bases():
        modules, needed = (c.c_void_p * 512)(), w.DWORD()
        require(ps.EnumProcessModulesEx(process, modules, c.sizeof(modules), c.byref(needed), 3), 'modules')
        require(0 < needed.value <= c.sizeof(modules) and needed.value % 8 == 0, 'module_limit')
        game = core = 0
        for i in range(needed.value // 8):
            budget()
            path = c.create_unicode_buffer(32768)
            require(0 < ps.GetModuleFileNameExW(process, modules[i], path, len(path)) < len(path), 'module_path')
            if same_path(path.value, EXE):
                require(not game, 'duplicate_game')
                game = modules[i]
            if same_path(path.value, CORE):
                require(not core, 'duplicate_core')
                core = modules[i]
        require(bool(game and core), 'missing_modules')
        return game, core

    def edge(parent, child):
        # Read only bounded direct-child addresses for these two edges.
        # No other child is dereferenced or traversed.
        header = read(parent + 0xF8, 16)
        array, capacity, count = struct.unpack('<QII', header)
        require(0 < count <= 8 and count <= capacity <= 256 and
                0x10000 <= array <= 0x7FFFFFFFFFFF - count * 8, 'edge_header')
        members_raw = read(array, count * 8)
        members = struct.unpack('<' + 'Q' * count, members_raw)
        require(sum(member == child for member in members) == 1 and q(child + 0xF0) == parent, 'edge_reciprocal')
        require(header == read(parent + 0xF8, 16) and members_raw == read(array, count * 8), 'edge_changed')
        return array, capacity, count, members

    try:
        session()
        modules_before = module_bases()
        base, core_base = modules_before

        def rva(at):
            return at - base if base <= at < base + 0x9000000 else 0

        def identity():
            require(q(SOURCE) == base + 0x630BC60 and q(SOURCE + 0xE0) == CONTEXT, 'source_identity')
            definition = q(SOURCE + 0x1D8)
            require(bool(definition) and q(definition + 0x58) == ROOT, 'cache_identity')
            require(q(ROOT) == base + 0x6315CE8 and q(ROOT + 0xE0) == CONTEXT, 'root_identity')
            supply = q(ROOT + 0xE8)
            require(supply and q(supply + 0xF8) == SOURCE, 'root_binding')
            holder_vt, layout_vt = q(HOLDER), q(LAYOUT)
            require(holder_vt == base + 0x6315CE8 and q(HOLDER + 0xE0) == CONTEXT and
                    q(HOLDER + 0xF0) == ROOT, 'holder_identity')
            require(layout_vt == base + 0x630F7E0 and q(LAYOUT + 0xE0) == CONTEXT and
                    q(LAYOUT + 0xF0) == HOLDER, 'layout_identity')
            return definition, supply, holder_vt, layout_vt

        def text_gates():
            result = []
            for at in TEXTS:
                vt, context, parent = q(at), q(at + 0xE0), q(at + 0xF0)
                require(vt == base + 0x630BC60 and context == CONTEXT and parent == LAYOUT, 'fixed_text_identity')
                result.append((at, vt, parent, byte(at + 0x156), byte(at + 0x157), byte(at + 0xD9)))
            return tuple(result)

        def sample():
            origin = identity()
            first_edge, second_edge = edge(ROOT, HOLDER), edge(HOLDER, LAYOUT)
            geometry = tuple(u(HOLDER + offset) for offset in GEOMETRY_OFFSETS)
            holder_d9, layout_d9, mode = byte(HOLDER + 0xD9), byte(LAYOUT + 0xD9), byte(LAYOUT + 0x2F8)
            require(mode == 3, 'layout_mode_changed')
            query = q(origin[2] + 0x40)
            texts = text_gates()
            out = [f'IDENTITY source={SOURCE:x} context={CONTEXT:x} definition={origin[0]:x} root={ROOT:x} supply={origin[1]:x}',
                   f'EDGE root={ROOT:x} holder={HOLDER:x} reciprocal=1 array={first_edge[0]:x} capacity={first_edge[1]} count={first_edge[2]}',
                   f'EDGE holder={HOLDER:x} layout={LAYOUT:x} reciprocal=1 array={second_edge[0]:x} capacity={second_edge[1]} count={second_edge[2]}',
                   f'HOLDER at={HOLDER:x} vt_rva={rva(origin[2]):x} context={CONTEXT:x} parent={ROOT:x} byteD9={holder_d9:x} virtual40={query:x} virtual40_rva={rva(query):x}',
                   f'LAYOUT at={LAYOUT:x} vt_rva={rva(origin[3]):x} context={CONTEXT:x} parent={HOLDER:x} mode2F8={mode} byteD9={layout_d9:x}']
            fields = ' '.join(f'float{offset:X}_bits={bits:08x}' for offset, bits in zip(GEOMETRY_OFFSETS, geometry))
            out.append(f'HOLDER_GEOMETRY {fields}')
            for at, vt, parent, flag156, flag157, flagd9 in texts:
                out.append(f'FIXED_TEXT at={at:x} vt_rva={rva(vt):x} parent={parent:x} parent_is_layout=1 byte156={flag156:x} byte157={flag157:x} byteD9={flagd9:x}')
            require(geometry == tuple(u(HOLDER + offset) for offset in GEOMETRY_OFFSETS) and
                    (holder_d9, layout_d9, mode, query) ==
                    (byte(HOLDER + 0xD9), byte(LAYOUT + 0xD9), byte(LAYOUT + 0x2F8), q(origin[2] + 0x40)),
                    'geometry_changed')
            require(texts == text_gates(), 'fixed_text_changed')
            require(first_edge == edge(ROOT, HOLDER) and second_edge == edge(HOLDER, LAYOUT) and
                    origin == identity(), 'identity_changed')
            return origin, first_edge, second_edge, geometry, texts, tuple(out)

        first, second = sample(), sample()
        require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_changed')
        session()
        require(modules_before == module_bases(), 'modules_changed')
        budget()
        require(first == second, 'metadata_changed')
        lines += list(second[-1]) + [f'END complete=1 stable_samples=2 reads={reads} bytes={bytes_read} actor_semantics_proven=0']
    except Refused as error:
        lines += [f'END complete=0 reason={error} reads={reads} bytes={bytes_read}']
    finally:
        k.CloseHandle(process)
    REPORT.write_text('\n'.join(lines) + '\n', encoding='utf-8')
    print('\n'.join(lines))
    return 0 if lines[-1].startswith('END complete=1') else 2


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (Refused, OSError):
        print('TT_LAYOUT_PARENT END complete=0 reason=preflight_or_os_failure text_reads=0 native_calls=0 writes=0')
        raise SystemExit(2)

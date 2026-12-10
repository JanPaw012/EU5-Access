"""Two bounded metadata snapshots of root and known container filter ancestry.

Exact session/Core/EXE guards. QUERY_INFORMATION|VM_READ only; no text,
opaque payload dereference, native calls, input, writes or whole-tree scan.
"""
import ctypes as c
from ctypes import wintypes as w
import hashlib
import pathlib
import struct
import time

PID, CREATION = 47220, 134359501189167161
SOURCE, CONTEXT = 0x34411D3F600, 0x34362131500
EXE = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
CORE = EXE.parent / 'EU5AccessCore.dll'
GAME_HASH = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
CORE_HASH = '82C8F0433FE1B8D50159EF1489982B6C9F43916EBA54B0BE9E6E80D9E865034F'
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-root-filter-member-47220-20261008.txt'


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
    lines = [f'TT_ROOT_FILTER_MEMBER pid={PID} creation={CREATION} core_sha256={CORE_HASH} text_reads=0 native_calls=0 writes=0',
             'SCOPE root_and_known_filter_chain=1 opaque_payload_dereference=0 after_actor=1 actor_snapshot=0']

    def read(at, size):
        nonlocal reads, bytes_read
        require(0 < size <= 4096 and 0x10000 <= at <= 0x7FFFFFFFFFFF - size, 'read_range')
        require(reads < 8000 and bytes_read + size <= 128 * 1024 and time.monotonic() - started < 10, 'budget')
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

    def vector(at, limit, stride, maximum=4096):
        header = read(at, 16)
        array, capacity, count = struct.unpack('<QII', header)
        require(count <= limit and count <= capacity <= maximum and
                (not count or 0x10000 <= array <= 0x7FFFFFFFFFFF - count * stride), 'vector')
        require(header == read(at, 16), 'header_changed')
        return array, capacity, count

    try:
        session()
        modules, needed = (c.c_void_p * 512)(), w.DWORD()
        require(ps.EnumProcessModulesEx(process, modules, c.sizeof(modules), c.byref(needed), 3), 'modules')
        require(0 < needed.value <= c.sizeof(modules) and needed.value % 8 == 0, 'module_limit')
        base = core_base = 0
        for i in range(needed.value // 8):
            path = c.create_unicode_buffer(32768)
            require(0 < ps.GetModuleFileNameExW(process, modules[i], path, len(path)) < len(path), 'module_path')
            if same_path(path.value, EXE):
                require(not base, 'duplicate_game')
                base = modules[i]
            if same_path(path.value, CORE):
                require(not core_base, 'duplicate_core')
                core_base = modules[i]
        require(bool(base and core_base), 'missing_modules')

        def rva(at):
            return at - base if base <= at < base + 0x9000000 else 0

        def identity():
            require(q(SOURCE) == base + 0x630BC60 and q(SOURCE + 0xE0) == CONTEXT, 'source_identity')
            definition = q(SOURCE + 0x1D8)
            require(bool(definition), 'definition_missing')
            root = q(definition + 0x58)
            require(bool(root), 'cache_missing')
            supply = q(root + 0xE8)
            require(q(root + 0xE0) == CONTEXT and supply and q(supply + 0xF8) == SOURCE, 'root_binding')
            return definition, root, supply

        def sample():
            out = []
            origin = identity()
            definition, root, supply = origin
            parent = q(root + 0xF0)
            require(parent and q(parent + 0xE0) == CONTEXT, 'root_parent')
            children = vector(parent + 0xF8, 256, 8)
            reciprocal = sum(q(children[0] + i * 8) == root for i in range(children[2]))
            require(reciprocal == 1, 'root_reciprocal')
            extra, menu = u(base + 0x8415C18), u(base + 0x8415A24)
            out.append(f'ROOT source={SOURCE:x} context={CONTEXT:x} definition={definition:x} prefab={root:x} vt_rva={rva(q(root)):x} parent={parent:x} supply={supply:x} flags={u(root + 0xD8):x} reciprocal={reciprocal}')
            out.append(f'IDLE candidates={u(CONTEXT + 0x1CC)} processing100={byte(supply + 0x100)} enabled101={byte(supply + 0x101)} added6C={u(supply + 0x6C)} removed84={u(supply + 0x84)} pending274={u(root + 0x274)}')
            out.append(f'MODEL_IDS extra={extra} menu={menu}')
            models = vector(supply + 0x90, 128, 64, 1024)
            out.append(f'MODEL_HEADER array={models[0]:x} capacity={models[1]} count={models[2]}')
            for i in range(models[2]):
                at = models[0] + i * 64
                type_id = u(at + 0x38)
                if type_id in (extra, menu):
                    out.append(f'MODEL index={i} type={type_id} tag={byte(at + 0x30)} final={byte(at + 0x3C)} pointer_zero={int(q(at) == 0)}')
            require(models == vector(supply + 0x90, 128, 64, 1024), 'models_changed')
            table, used, mask, probe = q(root + 0x1B0), u(root + 0x1B8), u(root + 0x1BC), byte(root + 0x1C0)
            out.append(f'ANY_HEADER table={table:x} used={used} mask={mask} probe={probe}')
            if table:
                require(mask < 1024 and not ((mask + 1) & mask) and used <= mask + 1 and probe <= 128 and mask + 1 + probe <= 1024, 'any_header')
                actions = 0
                for i in range(mask + 1 + probe):
                    at = table + i * 0x30
                    occupied = byte(at + 4)
                    if occupied and occupied != 255:
                        tag = q(at + 8)
                        if tag & ~1 == base + 0x75ED660:
                            actions += 1
                            out.append(f'ACTION index={i} indirect={tag & 1}')
                out.append(f'ACTION_COUNT count={actions}')
            else:
                require(not (used or mask or probe), 'empty_any_header')
                out.append('ACTION_COUNT count=0')
            require((table, used, mask, probe) == (q(root + 0x1B0), u(root + 0x1B8), u(root + 0x1BC), byte(root + 0x1C0)), 'any_changed')
            for scope, header in (('context', CONTEXT + 0x290), ('widget', root + 0x138)):
                events = vector(header, 64, 0x18)
                out.append(f'EVENT_HEADER scope={scope} array={events[0]:x} capacity={events[1]} count={events[2]}')
                for i in range(events[2]):
                    at = events[0] + i * 0x18
                    muted = byte(at + 0x10)
                    callback = vt = function = 0
                    if not muted:
                        callback = q(at)
                        vt = q(callback)
                        function = q(vt + 8)
                    out.append(f'EVENT scope={scope} index={i} muted={muted} callback={callback:x} vt_rva={rva(vt):x} function_rva={rva(function):x} self={int(callback == root)}')
                    if scope == 'widget' and not muted and function == base + 0x3286BF0:
                        seen, current = set(), callback
                        for depth in range(32):
                            require(current not in seen, 'filter_parent_cycle')
                            seen.add(current)
                            own_context, own_supply, own_parent = q(current + 0xE0), q(current + 0xE8), q(current + 0xF0)
                            out.append(f'FILTER_MEMBER index={i} depth={depth} at={current:x} vt_rva={rva(q(current)):x} context_match={int(own_context == CONTEXT)} supply={own_supply:x} parent={own_parent:x} is_root={int(current == root)}')
                            if current == root:
                                out.append(f'FILTER_MEMBER_END index={i} reaches_root=1 depth={depth}')
                                break
                            if not own_parent or own_context != CONTEXT:
                                out.append(f'FILTER_MEMBER_END index={i} reaches_root=0 depth={depth}')
                                break
                            members = vector(own_parent + 0xF8, 256, 8)
                            matches = sum(q(members[0] + n * 8) == current for n in range(members[2]))
                            out.append(f'FILTER_PARENT index={i} depth={depth} parent_context_match={int(q(own_parent + 0xE0) == CONTEXT)} reciprocal={matches}')
                            require(matches == 1, 'filter_parent_not_reciprocal')
                            current = own_parent
                        else:
                            raise Refused('filter_parent_limit')
                require(events == vector(header, 64, 0x18), 'events_changed')
            functions = vector(root + 0x10, 64, 0x48)
            out.append(f'ROOT_EVENT virtual68_rva={rva(q(q(root) + 0x68)):x} function_array={functions[0]:x} function_capacity={functions[1]} function_count={functions[2]}')
            require(origin == identity() and (extra, menu) == (u(base + 0x8415C18), u(base + 0x8415A24)), 'binding_changed')
            return out

        first, second = sample(), sample()
        session()
        require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_changed')
        require(first == second, 'metadata_changed')
        lines += second + [f'END complete=1 stable_samples=2 reads={reads} bytes={bytes_read} actor_semantics_proven=0']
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
        print('TT_ROOT_FILTER_MEMBER END complete=0 reason=preflight_or_os_failure text_reads=0 native_calls=0 writes=0')
        raise SystemExit(2)

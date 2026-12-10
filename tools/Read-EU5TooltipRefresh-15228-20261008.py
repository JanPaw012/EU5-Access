"""Two bounded metadata samples of root and its first child after an actor.

Exact one-session guard. No input, writes, game calls, full tree/heap scan,
TEXT/body/name reads, opaque callbacks or model payloads. Only exact BOOL
cached306 values are read. Parent reviews and executes this file separately.
"""
import ctypes as c
from ctypes import wintypes as w
import hashlib
import pathlib
import struct
import time

PID, CREATION = 15228, 134359006515963239
EXE = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
CORE = EXE.parent / 'EU5AccessCore.dll'
GAME_HASH = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
CORE_HASH = '4913C5EEFB2588939A5571914847101092D470D2148EE538D67448D8FA107D98'
SOURCE, CONTEXT = 0x5A990AF2400, 0x5A9FC330000
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-refresh-15228-20261008.txt'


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
    process = k.OpenProcess(0x410, False, PID)  # QUERY_INFORMATION | VM_READ
    require(bool(process), 'open_process')
    started, reads, bytes_read = time.monotonic(), 0, 0
    lines = [f'TT_REFRESH pid={PID} creation={CREATION} game_sha256={GAME_HASH} core_sha256={CORE_HASH} text_reads=0 model_payloads=0 game_calls=0 writes=0',
             'SCOPE retained_cache_after_actor=1 actor_snapshot=0 root_and_first_child_only=1 BOOL306_only=1']

    def read(at, size):
        nonlocal reads, bytes_read
        require(0 < size <= 4096 and 0x10000 <= at <= 0x7FFFFFFFFFFF - size, 'read_range')
        require(reads < 12000 and bytes_read + size <= 512 * 1024 and time.monotonic() - started < 10, 'budget')
        reads += 1
        bytes_read += size
        data, got = c.create_string_buffer(size), c.c_size_t()
        require(k.ReadProcessMemory(process, at, data, size, c.byref(got)) and got.value == size, 'read_failed')
        return data.raw

    def q(at):
        return struct.unpack('<Q', read(at, 8))[0]

    def u(at):
        return struct.unpack('<I', read(at, 4))[0]

    def session():
        times = [w.FILETIME() for _ in range(4)]
        require(k.GetProcessTimes(process, *[c.byref(t) for t in times]), 'process_times')
        require(times[0].dwLowDateTime + (times[0].dwHighDateTime << 32) == CREATION, 'creation')
        path, length, status = c.create_unicode_buffer(32768), w.DWORD(32768), w.DWORD()
        require(k.QueryFullProcessImageNameW(process, 0, path, c.byref(length)) and same_path(path.value, EXE), 'image')
        require(k.GetExitCodeProcess(process, c.byref(status)) and status.value == 259, 'exited')

    def vector(at, limit, stride, maximum=1024):
        header = read(at, 16)
        array, capacity, count = struct.unpack('<Qii', header)
        require(0 <= count <= limit and count <= capacity <= maximum and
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
            definition, root, _ = origin
            types = tuple(u(base + off) for off in (0x8427410, 0x8415C18, 0x8415A24))
            out.append(f'SOURCE source={SOURCE:x} context={CONTEXT:x} definition={definition:x} cache={root:x} game_base={base:x} core_base={core_base:x}')
            out.append('MODEL_IDS TooltipInfo=%u ExtraTooltipInfo=%u ContextMenu=%u' % types)
            root_children = vector(root + 0xF8, 256, 8, 4096)
            children = tuple(q(root_children[0] + i * 8) for i in range(root_children[2]))
            require(len(set(children)) == len(children), 'duplicate_root_child')
            targets = (root,) + children[:1]
            parent = q(root + 0xF0)
            require(parent and q(parent + 0xE0) == CONTEXT, 'cache_parent')
            parent_children = vector(parent + 0xF8, 256, 8, 4096)
            reciprocal = sum(q(parent_children[0] + i * 8) == root for i in range(parent_children[2]))
            require(reciprocal == 1, 'root_reciprocal')
            out.append(f'CACHE_PARENT at={parent:x} vt_rva={rva(q(parent)):x} flags={u(parent + 0xD8):x} reciprocal={reciprocal}')
            candidates = vector(CONTEXT + 0x1C0, 16, 32)
            listed = sum(q(candidates[0] + i * 32) == root for i in range(candidates[2]))
            out.append(f'NATIVE_CANDIDATES count={candidates[2]} contains_cache={listed}')
            for node_index, at in enumerate(targets):
                actual_parent, context, supply = q(at + 0xF0), q(at + 0xE0), q(at + 0xE8)
                require(context == CONTEXT and (not node_index or actual_parent == root), 'node_identity')
                child_header = vector(at + 0xF8, 256, 8, 4096)
                out.append(f'NODE index={node_index} at={at:x} vt_rva={rva(q(at)):x} parent={actual_parent:x} context={context:x} flags={u(at + 0xD8):x} child_array={child_header[0]:x} child_capacity={child_header[1]} child_count={child_header[2]} supply={supply:x} pending274={u(at + 0x274)}')
                if not supply:
                    continue
                out.append(f'IDLE node={node_index} processing100={read(supply + 0x100, 1)[0]} reentrant101={read(supply + 0x101, 1)[0]} added6C={u(supply + 0x6C)} removed84={u(supply + 0x84)}')
                records = vector(supply + 0x90, 128, 64)
                metadata = tuple((u(records[0] + i * 64 + 0x38), read(records[0] + i * 64 + 0x30, 1)[0], read(records[0] + i * 64 + 0x3C, 1)[0]) for i in range(records[2]))
                out.append(f'MODEL_HEADER node={node_index} array={records[0]:x} capacity={records[1]} count={records[2]}')
                for i, (type_id, tag, final) in enumerate(metadata):
                    out.append(f'MODEL node={node_index} index={i} type={type_id} tag={tag} final={final} TooltipInfo={int(type_id == types[0])} ExtraTooltipInfo={int(type_id == types[1])} ContextMenu={int(type_id == types[2])}')
                for offset in (0, 0x18, 0x30, 0x48):
                    array, capacity, count = vector(supply + offset, 128, 0x1D8)
                    out.append(f'LIST node={node_index} offset={offset:x} array={array:x} capacity={capacity} count={count}')
                    for i in range(count):
                        entry = array + i * 0x1D8
                        prop, expression, callback = u(entry + 0x20), q(entry + 0x188), q(entry + 0x1C8)
                        scope, callback_vt, owner, index, target_valid = 'widget', 0, 0, 0, True
                        if callback:
                            callback_vt, scope = q(callback), 'unknown'
                            target_valid = False
                            if callback_vt in (base + 0x657DF50, base + 0x6565690):
                                texture = callback_vt == base + 0x657DF50
                                scope = 'texture' if texture else 'modifier'
                                owner, index = q(callback + (0x10 if texture else 8)), u(callback + (0x18 if texture else 0x10))
                                vec = vector(q(callback + 8) if texture else at + 0x1F8, 256, 0xB8 if texture else 8, 4096)
                                target_valid = owner == at and index < vec[2]
                                if target_valid and not texture:
                                    inner = q(vec[0] + index * 8)
                                    target_valid = bool(inner) and q(inner) == base + 0x65831C0 and q(inner + 0x18) == at
                        out.append(f'PROPERTY node={node_index} list={offset:x} index={i} entry={entry:x} id={prop:x} expression188={expression:x} callback={callback:x} callback_vt_rva={rva(callback_vt):x} scope={scope} owner={owner:x} target_index={index} target_valid={int(target_valid)} contextID={u(entry + 0x1D0)}')
                        if prop == 0x306:
                            tag, bool_valid, value = q(entry + 0x30), False, 'unknown'
                            type_ptr = tag & ~1
                            type_vt = q(type_ptr) if type_ptr >= 0x10000 else 0
                            if type_vt == base + 0x6292C58:
                                payload = q(entry + 0x38) if tag & 1 else entry + 0x38
                                raw = read(payload, 1)[0]
                                bool_valid, value = raw <= 1, str(raw) if raw <= 1 else 'invalid_BOOL'
                            out.append(f'CACHED306 node={node_index} entry={entry:x} tag={tag:x} type_rva={rva(type_ptr):x} type_vt_rva={rva(type_vt):x} indirect={tag & 1} BOOL_valid={int(bool_valid)} BOOL_value={value}')
                        dep_array, dep_capacity, dep_count = vector(entry, 128, 4)
                        out.append(f'DEPENDENCIES node={node_index} entry={entry:x} array={dep_array:x} capacity={dep_capacity} count={dep_count}')
                        for dep in range(dep_count):
                            record_index = u(dep_array + dep * 4)
                            valid = record_index < len(metadata)
                            dep_type, dep_tag, dep_final = metadata[record_index] if valid else (0, 0, 0)
                            out.append(f'DEPENDENCY node={node_index} entry={entry:x} index={dep} record_index={record_index} valid={int(valid)} type={dep_type} tag={dep_tag} final={dep_final} ExtraTooltipInfo={int(valid and dep_type == types[1])}')
                    require((array, capacity, count) == vector(supply + offset, 128, 0x1D8), 'property_header_changed')
                require(records == vector(supply + 0x90, 128, 64), 'model_header_changed')
            require(origin == identity() and root_children == vector(root + 0xF8, 256, 8, 4096), 'cache_changed')
            require(children == tuple(q(root_children[0] + i * 8) for i in range(root_children[2])), 'root_children_changed')
            require(types == tuple(u(base + off) for off in (0x8427410, 0x8415C18, 0x8415A24)), 'model_ids_changed')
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
        print('TT_REFRESH END complete=0 reason=preflight_or_os_failure text_reads=0 model_payloads=0 writes=0 game_calls=0')
        raise SystemExit(2)

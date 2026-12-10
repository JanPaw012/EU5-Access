"""Bounded metadata-only query of two known virtual TEXT captured requests.

Uses the same reviewed exact-session guards as the earlier own diagnostic;
it does not import or execute the older probe.
Reads only confirmed request/vector/descriptor metadata and function pointers.
No TEXT, model values, literals, debug strings, input, native calls or game writes.
Two complete structure/listener/request samples must agree.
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
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-captured-15228-20261008.txt'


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
    lines = [f'TT_CAPTURED pid={PID} creation={CREATION} game_sha256={GAME_HASH} core_sha256={CORE_HASH} text_reads=0 model_payloads=0 literal_reads=0 debug_string_reads=0 captured_metadata_only=1 game_calls=0 writes=0',
             'SCOPE retained_cache_after_actor=1 actor_snapshot=0 bounded_root_tree=1 exact_virtual_TEXT_limit=2 request_vector_limit=128 primary_chain_limit=32']

    def read(at, size):
        nonlocal reads, bytes_read
        require(0 < size <= 4096 and 0x10000 <= at <= 0x7FFFFFFFFFFF - size, 'read_range')
        require(reads < 24000 and bytes_read + size <= 512 * 1024 and time.monotonic() - started < 10, 'budget')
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

        def identity():
            require(q(SOURCE) == base + 0x630BC60 and q(SOURCE + 0xE0) == CONTEXT, 'source_identity')
            definition = q(SOURCE + 0x1D8)
            require(bool(definition), 'definition_missing')
            root = q(definition + 0x58)
            require(bool(root), 'cache_missing')
            supply = q(root + 0xE8)
            require(q(root + 0xE0) == CONTEXT and supply and q(supply + 0xF8) == SOURCE, 'root_binding')
            require((u(root + 0xD8) & 0x18) == 0x18, 'cache_not_hidden')
            require(vector(CONTEXT + 0x1C0, 16, 32)[2] == 0, 'native_candidates')
            return definition, root, supply

        def captured_sample(callback):
            captured = q(callback + 0x10)
            require(0x10000 <= captured <= 0x7FFFFFFFFFFF - 0xC8, 'captured_range')

            def metadata():
                # 351D7B0: the main and auxiliary nodes populate owned scratch;
                # only their control indices are sampled, never their contents.
                main_head = vector(captured, 128, 0x60, 1024)
                auxiliary_head = vector(captured + 0xA0, 128, 0x30, 1024)
                models_head = vector(captured + 0xB8, 128, 8, 1024)
                require(main_head[2] + auxiliary_head[2] <= 256, 'request_node_limit')
                main_indices = tuple(u(main_head[0] + i * 0x60 + 0x48) for i in range(main_head[2]))
                auxiliary_indices = tuple(u(auxiliary_head[0] + i * 0x30 + 0x28) for i in range(auxiliary_head[2]))
                model_ids = tuple(u(models_head[0] + i * 8) for i in range(models_head[2]))
                # 351BDF0 receives captured+18. This is the primary chain only;
                # its entry+10 debug string and all other payload are untouched.
                chain_head = vector(captured + 0x18, 32, 0x20, 256)
                chain = tuple((u(chain_head[0] + i * 0x20),
                               u(chain_head[0] + i * 0x20 + 4),
                               q(chain_head[0] + i * 0x20 + 8)) for i in range(chain_head[2]))
                kind, converter = u(captured + 0x38), q(captured + 0x40)
                expected_type, optional_input = u(captured + 0x58), read(captured + 0x5C, 1)[0]
                model_index = struct.unpack('<i', read(captured + 0x64, 4))[0]
                require(main_head == vector(captured, 128, 0x60, 1024) and
                        auxiliary_head == vector(captured + 0xA0, 128, 0x30, 1024) and
                        models_head == vector(captured + 0xB8, 128, 8, 1024) and
                        chain_head == vector(captured + 0x18, 32, 0x20, 256), 'request_header_changed')
                return (main_head, auxiliary_head, models_head, main_indices, auxiliary_indices,
                        model_ids, chain_head, chain, kind, converter, expected_type,
                        optional_input, model_index)

            first = metadata()
            require(first == metadata() and q(callback + 0x10) == captured, 'captured_changed')
            return captured, first

        def function_metadata(pointer):
            # This is an address observation, not proof of executable/passive code.
            in_span = base <= pointer < base + 0x9000000
            return f'fn={pointer:x} game_span={int(in_span)} rva={pointer - base:x}' if in_span else f'fn={pointer:x} game_span=0 rva=none'

        def sample():
            origin = identity()
            definition, root, _ = origin
            parent = q(root + 0xF0)
            require(parent and q(parent + 0xE0) == CONTEXT, 'cache_parent')
            parent_header = vector(parent + 0xF8, 256, 8, 4096)
            parent_children = tuple(q(parent_header[0] + i * 8) for i in range(parent_header[2]))
            require(parent_children.count(root) == 1, 'cache_reciprocal')
            nodes, listeners, selected, seen = [], [], [], set()

            def walk(at, expected_parent, depth):
                require(depth <= 32 and len(nodes) < 512 and at not in seen, 'tree_limit_or_cycle')
                seen.add(at)
                vt, actual_parent, context, supply = q(at), q(at + 0xF0), q(at + 0xE0), q(at + 0xE8)
                require(base <= vt < base + 0x9000000 and actual_parent == expected_parent and context == CONTEXT, 'node_identity')
                head = vector(at + 0xF8, 256, 8, 4096)
                children = tuple(q(head[0] + i * 8) for i in range(head[2]))
                require(len(set(children)) == len(children), 'duplicate_child')
                node_index = len(nodes)
                nodes.append((at, vt, actual_parent, context, supply, u(at + 0xD8), head, children, depth))
                if vt == base + 0x630BC60:
                    listener_head = vector(at + 0x2D0, 32, 0x48, 256)
                    current = []
                    for slot in range(listener_head[2]):
                        record = listener_head[0] + slot * 0x48
                        callback = q(record + 0x40)
                        callback_vt = q(callback) if callback else 0
                        current.append((callback, callback_vt))
                        if callback_vt != base + 0x6578178:
                            continue
                        if len(selected) == 2:
                            continue
                        require(q(callback + 8) == at and supply, 'virtual_listener_identity')
                        require(q(vt + 0x278) == base + 0x3163520, 'virtual_member_target')
                        idle = (read(supply + 0x100, 1)[0], read(supply + 0x101, 1)[0],
                                u(supply + 0x6C), u(supply + 0x84), u(at + 0x274))
                        captured = captured_sample(callback)
                        require(q(record + 0x40) == callback and q(callback) == callback_vt and q(callback + 8) == at, 'listener_changed')
                        selected.append((node_index, at, supply, slot, callback, idle, captured))
                    require(listener_head == vector(at + 0x2D0, 32, 0x48, 256), 'listener_header_changed')
                    listeners.append((at, listener_head, tuple(current)))
                for child in children:
                    walk(child, at, depth + 1)
                require(head == vector(at + 0xF8, 256, 8, 4096) and
                        children == tuple(q(head[0] + i * 8) for i in range(head[2])) and
                        q(at) == vt and q(at + 0xF0) == actual_parent and q(at + 0xE0) == context and
                        q(at + 0xE8) == supply, 'node_changed')

            walk(root, parent, 0)
            require(origin == identity() and parent_header == vector(parent + 0xF8, 256, 8, 4096) and
                    parent_children == tuple(q(parent_header[0] + i * 8) for i in range(parent_header[2])), 'cache_changed')
            require(len(selected) == 2, 'representative_virtual_listener_count')
            output = [f'SOURCE source={SOURCE:x} context={CONTEXT:x} definition={definition:x} cache={root:x}',
                      f'TREE nodes={len(nodes)} exact_TEXT={len(listeners)} selected_virtual_TEXT={len(selected)}']
            for index, at, supply, slot, callback, idle, captured in selected:
                output.append(f'TEXT101 node={index} widget={at:x} supply={supply:x} slot={slot} callback={callback:x} wrapper_vt_rva=6578178 virtual_target_rva=3163520 processing100={idle[0]} enabled101={idle[1]} added6C={idle[2]} removed84={idle[3]} pending274={idle[4]}')
                request, metadata = captured
                (main_head, auxiliary_head, models_head, main_indices, auxiliary_indices,
                 model_ids, chain_head, chain, kind, converter, expected_type,
                 optional_input, model_index) = metadata
                output.append(f'CAPTURED node={index} request={request:x} kind38={kind} converter_{function_metadata(converter)} expected_type58={expected_type} optional_input5C={optional_input} model_index64={model_index}')
                for name, header in (('main0', main_head), ('auxA0', auxiliary_head),
                                     ('modelB8', models_head), ('primary_chain18', chain_head)):
                    output.append(f'HEADER node={index} name={name} array={header[0]:x} capacity={header[1]} count={header[2]}')
                output.append(f'CONTROL node={index} main_slot_indices={",".join(map(str, main_indices)) or "none"} aux_slot_indices={",".join(map(str, auxiliary_indices)) or "none"} requested_model_ids={",".join(map(str, model_ids)) or "none"}')
                for chain_index, (type_id, chain_kind, function) in enumerate(chain):
                    output.append(f'PRIMARY_CHAIN node={index} index={chain_index} type_id={type_id} kind={chain_kind} {function_metadata(function)}')
            return origin, tuple(nodes), tuple(listeners), tuple(selected), tuple(output)

        first, second = sample(), sample()
        session()
        require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_changed')
        require(first == second, 'metadata_changed')
        lines += list(second[-1]) + [f'END complete=1 stable_samples=2 reads={reads} bytes={bytes_read} actor_semantics_proven=0 dependency_AST_leaves_proven=0']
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
        print('TT_CAPTURED END complete=0 reason=preflight_or_os_failure text_reads=0 model_payloads=0 literal_reads=0 debug_string_reads=0 writes=0 game_calls=0')
        raise SystemExit(2)

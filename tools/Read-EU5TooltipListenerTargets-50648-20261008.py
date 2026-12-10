"""Bounded listener target metadata for one exact retained EU5 tooltip cache.

No game writes/calls/input or text/AST/Any/value/opaque-argument reads. Receiver
objects are not dereferenced; membership uses the already sampled own subtree.
Only the owner VT needed by exact3265290 is read for its actualVT278 dispatch.
Parent reviews and obtains terminal approval. Older tools/reports are preserved.
"""
import ctypes as c
from ctypes import wintypes as w
import collections
import hashlib
import pathlib
import struct
import time

PID, CREATION = 50648, 134358954128366567
EXE = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
CORE = EXE.parent / 'EU5AccessCore.dll'
GAME_HASH = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
CORE_HASH = '3B87092C4E777B06A538939DC4BA38C63142151DC50167AD1F7DC18D2E80FDFB'
SOURCE, CONTEXT, TEXT_VT, PROGRESS_VT = 0x38D86CA2400, 0x38D8C231C00, 0x630BC60, 0x657A430
WRAPPERS = {0x65830C0: (0xC54440, 'text_member'), 0x65793B0: (0xE75D30, 'progress_member'),
            0x6578178: (0x3265290, 'text_virtual')}
NODE_LIMIT, DEPTH_LIMIT, CHILD_LIMIT, ENTRY_LIMIT = 1024, 32, 256, 128
BYTE_LIMIT, READ_LIMIT, SECONDS_LIMIT = 4 * 1024 * 1024, 60000, 15
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-listener-targets-50648-20261008.txt'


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
    lines = [f'TT_LISTENER_TARGETS pid={PID} creation={CREATION} game_sha256={GAME_HASH} core_disk_sha256={CORE_HASH} text_reads=0 payload_reads=0 writes=0 game_calls=0',
             'SCOPE retained_cache_after_actor=1 member_receiver_dereferences=0 text_virtual_owner_VT_only=1 text_virtual_param10_reads=0 callback_execution_proven=0']

    def read(at, size):
        nonlocal reads, bytes_read
        require(0 < size <= CHILD_LIMIT * 8 and 0x10000 <= at <= 0x7FFFFFFFFFFF - size, 'read_range')
        require(reads < READ_LIMIT and bytes_read + size <= BYTE_LIMIT and
                time.monotonic() - started < SECONDS_LIMIT, 'probe_budget')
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

    def i32(at):
        return struct.unpack('<i', read(at, 4))[0]

    def vector(field, limit, stride, capacity_limit):
        header = read(field, 16)
        array, capacity, count = struct.unpack('<Qii', header)
        require(0 <= count <= limit and count <= capacity <= capacity_limit and
                (not count or 0x10000 <= array <= 0x7FFFFFFFFFFF - count * stride), 'vector_bounds')
        return array, capacity, count, header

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

        def game_pointer(at, size, reason):
            require(game_base <= at <= game_base + game_size - size, reason)

        def method(vt, offset):
            game_pointer(vt + offset, 8, 'vtable_outside_game')
            function = u64(vt + offset)
            game_pointer(function, 1, 'method_outside_game')
            return function

        def source_sample():
            require(u64(SOURCE) == game_base + TEXT_VT and u64(SOURCE + 0xE0) == CONTEXT, 'source_identity')
            definition = u64(SOURCE + 0x1D8)
            require(bool(definition), 'source_definition_missing')
            cached = u64(definition + 0x58)
            require(bool(cached), 'cached_prefab_missing')
            supply = u64(cached + 0xE8)
            require(u64(cached + 0xE0) == CONTEXT and supply and u64(supply + 0xF8) == SOURCE,
                    'cached_source_binding')
            parent = u64(cached + 0xF0)
            array, _, count, header = vector(parent + 0xF8, CHILD_LIMIT, 8, 4096)
            siblings = struct.unpack('<' + 'Q' * count, read(array, count * 8)) if count else ()
            require(siblings.count(cached) == 1 and header == read(parent + 0xF8, 16), 'cached_parent_not_reciprocal')
            return definition, cached, supply, parent

        def callable_metadata(callback, require_known):
            if not callback:
                return 0, 0, 'null', ()
            vt = u64(callback)
            function = method(vt, 0x10)
            wrapper = WRAPPERS.get(vt - game_base)
            require(not require_known or wrapper is not None, 'listener_wrapper_changed')
            kind, target = 'unknown', ()
            if wrapper:
                expected, kind = wrapper
                require(function == game_base + expected, 'listener_wrapper_method_changed')
                if kind == 'text_member':
                    stored_function, receiver = u64(callback + 8), u64(callback + 0x18)
                    game_pointer(stored_function, 1, 'stored_function_outside_game')
                    target = (stored_function, receiver, 0, receiver, 0)
                elif kind == 'progress_member':
                    stored_function, adjustment, receiver = u64(callback + 8), i32(callback + 0x10), u64(callback + 0x20)
                    game_pointer(stored_function, 1, 'stored_function_outside_game')
                    target = (stored_function, receiver, adjustment, receiver + adjustment, 0)
                else:
                    owner = u64(callback + 8)
                    owner_vt = u64(owner)  # Required for the wrapper's exact virtual call.
                    function278 = method(owner_vt, 0x278)
                    require(owner_vt == u64(owner), 'listener_owner_vt_changed')
                    target = (function278, owner, 0, owner, owner_vt)
            require(vt == u64(callback), 'listener_vt_changed')
            return vt, function, kind, target

        def listener_metadata(field, require_known):
            array, capacity, count, header = vector(field, CHILD_LIMIT, 0x48, 4096)
            records = []
            for slot in range(count):
                callback = u64(array + slot * 0x48 + 0x40)
                metadata = callable_metadata(callback, require_known)
                require(callback == u64(array + slot * 0x48 + 0x40) and
                        metadata == callable_metadata(callback, require_known), 'listener_target_changed')
                records.append((slot, callback, metadata))
            require(header == read(field, 16), 'listener_header_changed')
            return array, capacity, count, tuple(records)

        def snapshot():
            identity = source_sample()
            nodes, visited, listener_count = [], set(), 0
            pending = [(identity[1], identity[3], 0)]
            while pending:
                widget, parent, depth = pending.pop()
                require(len(nodes) < NODE_LIMIT and depth <= DEPTH_LIMIT and widget not in visited,
                        'tree_limit_or_duplicate')
                visited.add(widget)
                vt, actual_parent, context = u64(widget), u64(widget + 0xF0), u64(widget + 0xE0)
                game_pointer(vt, 8, 'widget_vt_outside_game')
                require(actual_parent == parent and context == CONTEXT, 'tree_identity')
                flags, supply = u32(widget + 0xD8), u64(widget + 0xE8)
                array, capacity, count, child_header = vector(widget + 0xF8, CHILD_LIMIT, 8, 4096)
                children = struct.unpack('<' + 'Q' * count, read(array, count * 8)) if count else ()
                require(len(set(children)) == count, 'duplicate_child')
                property_lists, model_entries = [], 0
                if supply:
                    for offset in (0, 0x18, 0x30, 0x48):
                        entries, list_capacity, list_count, list_header = vector(supply + offset, ENTRY_LIMIT, 0x1D8, 1024)
                        props = []
                        for slot in range(list_count):
                            entry = entries + slot * 0x1D8
                            prop = u32(entry + 0x20)
                            props.append(prop)
                            if prop == 0x381:
                                require(u64(entry + 0x1C8) == 0, 'model_callback_not_default')
                                model_entries += 1
                        require(list_header == read(supply + offset, 16), 'property_header_changed')
                        property_lists.append((offset, entries, list_capacity, list_count, tuple(props)))
                changed = listener_metadata(widget + 0x2D0, True) if vt in (game_base + TEXT_VT, game_base + PROGRESS_VT) else ()
                if changed:
                    listener_count += changed[2]
                event4 = listener_metadata(widget + 0x10, False) if model_entries else ()
                event_target = method(vt, 0xE0) if model_entries else 0
                require(child_header == read(widget + 0xF8, 16) and
                        (not count or children == struct.unpack('<' + 'Q' * count, read(array, count * 8))), 'children_changed')
                require((vt, actual_parent, context, supply, flags) ==
                        (u64(widget), u64(widget + 0xF0), u64(widget + 0xE0), u64(widget + 0xE8), u32(widget + 0xD8)),
                        'node_changed')
                nodes.append((widget, parent, depth, vt, flags, array, capacity, count, children, supply,
                              tuple(property_lists), model_entries, changed, event4, event_target))
                for child in reversed(children):
                    pending.append((child, widget, depth + 1))
            require(listener_count == 39, 'listener_shape_changed')
            require(identity == source_sample(), 'cached_identity_changed')
            return identity, tuple(nodes)

        first, second = snapshot(), snapshot()
        session_current()
        require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_changed')
        require(first == second, 'tree_metadata_unstable')
        identity, nodes = second
        members = {node[0]: (index, node[3], node[1]) for index, node in enumerate(nodes)}
        lines.append(f'SOURCE widget={SOURCE:x} context={CONTEXT:x} definition={identity[0]:x} cache={identity[1]:x} supply={identity[2]:x} parent={identity[3]:x} game_base={game_base:x} core_base={core_base:x} exact_paths=1')
        summaries = collections.Counter()
        model_nodes = event4_nonempty = event4_records = 0
        for node_index, node in enumerate(nodes):
            widget, parent, depth, vt, flags, array, capacity, count, children, supply, props, model_entries, changed, event4, event_target = node
            if event4:
                model_nodes += 1
                event4_nonempty += int(bool(event4[2]))
                event4_records += event4[2]
                lines.append(f'EVENT4_HEADER node={node_index} widget={widget:x} vt_rva={vt-game_base:x} flags={flags:x} property381_count={model_entries} vtE0_rva={event_target-game_base:x} array10={event4[0]:x} capacity18={event4[1]} count1C={event4[2]}')
            for scope, metadata in (('changed', changed), ('event4', event4)):
                if not metadata:
                    continue
                for slot, callback, data in metadata[3]:
                    callback_vt, wrapper_function, kind, target = data
                    target_metadata = ''
                    target_function, receiver_index, effective_index = 0, -1, -1
                    if target:
                        target_function, receiver, adjustment, effective, owner_vt = target
                        receiver_member, effective_member = members.get(receiver), members.get(effective)
                        receiver_index = receiver_member[0] if receiver_member else -1
                        effective_index = effective_member[0] if effective_member else -1
                        target_metadata = f' target_rva={target_function-game_base:x} receiver={receiver:x} adjustment={adjustment} effective_receiver={effective:x} receiver_node={receiver_index} effective_node={effective_index} owner_vt_rva={owner_vt-game_base if owner_vt else 0:x}'
                        if effective_member:
                            target_metadata += f' effective_vt_rva={effective_member[1]-game_base:x} effective_parent={effective_member[2]:x} effective_context={CONTEXT:x}'
                    summaries[(scope, kind, callback_vt, wrapper_function, target_function,
                               receiver_index >= 0, effective_index >= 0)] += 1
                    lines.append(f'LISTENER_TARGET node={node_index} widget={widget:x} scope={scope} slot={slot} callback40={callback:x} wrapper_vt_rva={callback_vt-game_base if callback_vt else 0:x} wrapper_vt10_rva={wrapper_function-game_base if wrapper_function else 0:x} kind={kind}{target_metadata}')
        for key, count in sorted(summaries.items()):
            scope, kind, vt, wrapper, target, receiver_member, effective_member = key
            lines.append(f'TARGET_SUMMARY scope={scope} kind={kind} wrapper_vt_rva={vt-game_base if vt else 0:x} wrapper_vt10_rva={wrapper-game_base if wrapper else 0:x} target_rva={target-game_base if target else 0:x} receiver_in_subtree={int(receiver_member)} effective_in_subtree={int(effective_member)} records={count}')
        lines.append(f'SUMMARY nodes={len(nodes)} changed_listener_records=39 model381_nodes={model_nodes} nonempty_event4_headers={event4_nonempty} event4_listener_records={event4_records} unique_targets={len(summaries)} reads={reads} bytes={bytes_read}')
        lines.append('END complete=1 stable_samples=2 metadata_stable=1 callback_execution_proven=0')
    except ProbeRefused as error:
        lines = lines[:2] + [f'END complete=0 reason={error} reads={reads} bytes={bytes_read}']
    finally:
        k.CloseHandle(process)
    REPORT.write_text('\n'.join(lines) + '\n', encoding='utf-8')
    print('\n'.join(line for line in lines if not line.startswith('LISTENER_TARGET ')))
    return 0 if lines[-1].startswith('END complete=1') else 2


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (ProbeRefused, OSError, struct.error):
        print('TT_LISTENER_TARGETS END complete=0 reason=preflight_or_os_failure text_reads=0 payload_reads=0 writes=0 game_calls=0')
        raise SystemExit(2)

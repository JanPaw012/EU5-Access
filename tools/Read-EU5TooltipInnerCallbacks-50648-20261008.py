"""Bounded inner-callback inventory for one exact EU5 tooltip cache.

Metadata only: no game writes/calls/input, text/name/AST/value/texture payload
reads, broad scan or pending-operation dereference. Parent reviews and obtains
terminal approval before execution. Original probes and reports are untouched.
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
SOURCE, CONTEXT, TEXT_VT = 0x38D86CA2400, 0x38D8C231C00, 0x630BC60
TEXTURE_CALLBACK_VT, INDIRECT_CALLBACK_VT = 0x657DF50, 0x6565690
NODE_LIMIT, DEPTH_LIMIT, CHILD_LIMIT, ENTRY_LIMIT = 1024, 32, 256, 128
BYTE_LIMIT, READ_LIMIT, SECONDS_LIMIT = 4 * 1024 * 1024, 60000, 15
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-inner-callbacks-50648-20261008.txt'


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
    lines = [f'TT_INNER_CALLBACKS pid={PID} creation={CREATION} game_sha256={GAME_HASH} core_disk_sha256={CORE_HASH} text_reads=0 payload_reads=0 writes=0 game_calls=0',
             'SCOPE retained_cache_after_actor=1 current_actor_snapshot=0 pending_payload_reads=0 callback_execution_proven=0']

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

    def session_current():
        times = [w.FILETIME() for _ in range(4)]
        require(bool(k.GetProcessTimes(process, *[c.byref(t) for t in times])), 'process_times')
        require(times[0].dwLowDateTime + (times[0].dwHighDateTime << 32) == CREATION, 'creation_changed')
        image, length = c.create_unicode_buffer(32768), w.DWORD(32768)
        require(bool(k.QueryFullProcessImageNameW(process, 0, image, c.byref(length))) and same_path(image.value, EXE),
                'process_image')
        exit_code = w.DWORD()
        require(bool(k.GetExitCodeProcess(process, c.byref(exit_code))) and exit_code.value == 259, 'process_exited')

    def vector(field, limit, stride, capacity_limit):
        header = read(field, 16)
        array, capacity, count = struct.unpack('<Qii', header)
        require(0 <= count <= limit and count <= capacity <= capacity_limit and
                (not count or 0x10000 <= array <= 0x7FFFFFFFFFFF - count * stride), 'vector_bounds')
        return array, capacity, count, header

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

        def node_methods(vt):
            game_pointer(vt, 0xD0, 'widget_vt_outside_game')
            methods = tuple(u64(vt + offset) for offset in (0x70, 0x78, 0xC8))
            for method in methods:
                game_pointer(method, 1, 'widget_method_outside_game')
            return methods

        def owner_identity(owner):
            owner_vt, owner_context = u64(owner), u64(owner + 0xE0)
            game_pointer(owner_vt, 8, 'callback_owner_vt_outside_game')
            return owner_vt, owner_context

        def callback_metadata(entry, widget):
            callback, context_id = u64(entry + 0x1C8), u32(entry + 0x1D0)
            vt = function = 0
            kind, detail = 'other', ()
            if callback:
                vt = u64(callback)
                game_pointer(vt, 24, 'callback_vt_outside_game')
                function = u64(vt + 0x10)
                game_pointer(function, 1, 'callback_function_outside_game')
                if vt == game_base + TEXTURE_CALLBACK_VT:
                    require(function == game_base + 0x329CFF0, 'texture_callback_method_changed')
                    kind = 'texture'
                    texture_vector, owner, index = u64(callback + 8), u64(callback + 0x10), i32(callback + 0x18)
                    owner_vt, owner_context = owner_identity(owner)
                    array, capacity, count, header = vector(texture_vector, CHILD_LIMIT, 0xB8, 4096)
                    detail = (owner, owner_vt, owner_context, index, texture_vector, array, capacity, count,
                              owner == widget, owner_context == CONTEXT, 0 <= index < count)
                    require(header == read(texture_vector, 16) and
                            (texture_vector, owner, index) ==
                            (u64(callback + 8), u64(callback + 0x10), i32(callback + 0x18)) and
                            (owner_vt, owner_context) == owner_identity(owner), 'texture_callback_changed')
                elif vt == game_base + INDIRECT_CALLBACK_VT:
                    require(function == game_base + 0x311AE50, 'indirect_callback_method_changed')
                    kind = 'indirect'
                    owner, index = u64(callback + 8), i32(callback + 0x10)
                    owner_vt, owner_context = owner_identity(owner)
                    array, capacity, count, header = vector(owner + 0x1F8, CHILD_LIMIT, 8, 4096)
                    valid_index, inner, inner_vt, inner_function = 0 <= index < count, 0, 0, 0
                    if valid_index:
                        inner = u64(array + index * 8)
                        if inner:
                            inner_vt = u64(inner)
                            game_pointer(inner_vt, 24, 'inner_callback_vt_outside_game')
                            inner_function = u64(inner_vt + 0x10)
                            game_pointer(inner_function, 1, 'inner_callback_function_outside_game')
                            require(inner_vt == u64(inner), 'inner_callback_vt_changed')
                        require(inner == u64(array + index * 8), 'inner_callback_slot_changed')
                    detail = (owner, owner_vt, owner_context, index, array, capacity, count,
                              inner, inner_vt, inner_function, owner == widget,
                              owner_context == CONTEXT, valid_index)
                    require(header == read(owner + 0x1F8, 16) and (owner, index) ==
                            (u64(callback + 8), i32(callback + 0x10)) and
                            (owner_vt, owner_context) == owner_identity(owner), 'indirect_callback_changed')
                require(vt == u64(callback), 'callback_vt_changed')
            else:
                kind = 'null'
            return callback, context_id, vt, function, kind, detail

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
            require(bool(parent), 'cached_parent_missing')
            array, _, count, header = vector(parent + 0xF8, CHILD_LIMIT, 8, 4096)
            siblings = struct.unpack('<' + 'Q' * count, read(array, count * 8)) if count else ()
            require(siblings.count(cached) == 1 and header == read(parent + 0xF8, 16), 'cached_parent_not_reciprocal')
            return definition, cached, supply, parent

        def snapshot():
            identity = source_sample()
            nodes, visited = [], set()
            pending = [(identity[1], identity[3], 0)]
            while pending:
                widget, parent, depth = pending.pop()
                require(len(nodes) < NODE_LIMIT and depth <= DEPTH_LIMIT and widget not in visited,
                        'tree_limit_or_duplicate')
                visited.add(widget)
                vt, actual_parent, context = u64(widget), u64(widget + 0xF0), u64(widget + 0xE0)
                require(actual_parent == parent and context == CONTEXT, 'tree_identity')
                methods = node_methods(vt)
                flags, state274, supply = u32(widget + 0xD8), u32(widget + 0x274), u64(widget + 0xE8)
                array, capacity, count, child_header = vector(widget + 0xF8, CHILD_LIMIT, 8, 4096)
                children = struct.unpack('<' + 'Q' * count, read(array, count * 8)) if count else ()
                require(len(set(children)) == count, 'duplicate_child')
                property_lists, processing = [], ()
                if supply:
                    processing = (i32(supply + 0x6C), i32(supply + 0x84), read(supply + 0x100, 1)[0])
                    for offset in (0, 0x18, 0x30, 0x48):
                        entries, list_capacity, list_count, list_header = vector(supply + offset, ENTRY_LIMIT, 0x1D8, 1024)
                        records = []
                        for slot in range(list_count):
                            entry = entries + slot * 0x1D8
                            prop = u32(entry + 0x20)
                            metadata = callback_metadata(entry, widget)
                            require(prop == u32(entry + 0x20) and metadata == callback_metadata(entry, widget),
                                    'entry_changed')
                            records.append((slot, entry, prop, metadata))
                        require(list_header == read(supply + offset, 16), 'property_header_changed')
                        property_lists.append((offset, entries, list_capacity, list_count, tuple(records)))
                    require(processing == (i32(supply + 0x6C), i32(supply + 0x84), read(supply + 0x100, 1)[0]),
                            'processing_metadata_changed')
                require(child_header == read(widget + 0xF8, 16) and
                        (not count or children == struct.unpack('<' + 'Q' * count, read(array, count * 8))), 'children_changed')
                require((vt, actual_parent, context, supply, flags, state274) ==
                        (u64(widget), u64(widget + 0xF0), u64(widget + 0xE0), u64(widget + 0xE8),
                         u32(widget + 0xD8), u32(widget + 0x274)) and methods == node_methods(vt), 'node_changed')
                nodes.append((widget, parent, depth, vt, methods, flags, state274, supply, processing,
                              array, capacity, count, children, tuple(property_lists)))
                for child in reversed(children):
                    pending.append((child, widget, depth + 1))
            require(identity == source_sample(), 'cached_identity_changed')
            return identity, tuple(nodes)

        first, second = snapshot(), snapshot()
        session_current()
        require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_changed')
        require(first == second, 'tree_metadata_unstable')
        identity, nodes = second
        lines.append(f'SOURCE widget={SOURCE:x} context={CONTEXT:x} definition={identity[0]:x} cache={identity[1]:x} supply={identity[2]:x} cache_parent={identity[3]:x} game_base={game_base:x} core_base={core_base:x} exact_paths=1')
        callbacks, routes, lists, inners = {}, {}, {}, {}
        total_entries = null_entries = texture_entries = texture_valid = texture_same_owner = 0
        indirect_entries = indirect_valid = indirect_present = indirect_same_owner = 0
        for node_index, node in enumerate(nodes):
            widget, parent, depth, vt, methods, flags, state274, supply, processing, array, capacity, count, children, property_lists = node
            route_key = (vt, *methods)
            routes[route_key] = routes.get(route_key, 0) + 1
            process_meta = 'none' if not processing else f'{processing[0]},{processing[1]},{processing[2]}'
            lines.append(f'NODE index={node_index} widget={widget:x} parent={parent:x} depth={depth} vt_rva={vt-game_base:x} vt70_rva={methods[0]-game_base:x} vt78_rva={methods[1]-game_base:x} vtC8_rva={methods[2]-game_base:x} flags={flags:x} state274={state274:x} supply={supply:x} pending6C_84_flag100={process_meta} children={array:x} capacity={capacity} count={count}')
            for offset, entries, list_capacity, list_count, records in property_lists:
                if offset not in lists:
                    lists[offset] = [0, 0, 0, collections.Counter()]
                data = lists[offset]
                data[0] += 1
                data[1] += int(bool(list_count))
                data[2] += list_count
                lines.append(f'PROPERTY_HEADER node={node_index} offset={offset:x} array={entries:x} capacity={list_capacity} count={list_count}')
                for slot, entry, prop, metadata in records:
                    callback, context_id, callback_vt, function, kind, detail = metadata
                    key = (callback_vt, function, context_id)
                    if key not in callbacks:
                        callbacks[key] = [0, set(), collections.Counter(), collections.Counter()]
                    summary = callbacks[key]
                    summary[0] += 1
                    summary[1].add(node_index)
                    summary[2][prop] += 1
                    summary[3][offset] += 1
                    data[3][prop] += 1
                    total_entries += 1
                    null_entries += int(not callback)
                    extra_meta = ''
                    if kind == 'texture':
                        owner, owner_vt, owner_context, index, vector_ptr, texture_array, texture_capacity, texture_count, same_owner, same_context, valid_index = detail
                        texture_entries += 1
                        texture_valid += int(valid_index)
                        texture_same_owner += int(same_owner)
                        extra_meta = f' owner={owner:x} owner_vt_rva={owner_vt-game_base:x} owner_context={owner_context:x} owner_is_node={int(same_owner)} owner_context_matches={int(same_context)} texture_vector={vector_ptr:x} texture_index={index} texture_array={texture_array:x} texture_capacity={texture_capacity} texture_count={texture_count} texture_index_valid={int(valid_index)}'
                    elif kind == 'indirect':
                        owner, owner_vt, owner_context, index, inner_array, inner_capacity, inner_count, inner, inner_vt, inner_function, same_owner, same_context, valid_index = detail
                        indirect_entries += 1
                        indirect_valid += int(valid_index)
                        indirect_present += int(bool(inner))
                        indirect_same_owner += int(same_owner)
                        extra_meta = f' owner={owner:x} owner_vt_rva={owner_vt-game_base:x} owner_context={owner_context:x} owner_is_node={int(same_owner)} owner_context_matches={int(same_context)} inner_index={index} inner_array={inner_array:x} inner_capacity={inner_capacity} inner_count={inner_count} inner_index_valid={int(valid_index)} inner={inner:x} inner_vt_rva={inner_vt-game_base if inner_vt else 0:x} inner_vt10_rva={inner_function-game_base if inner_function else 0:x}'
                        inner_key = (inner_vt, inner_function, owner_vt, same_owner, same_context, valid_index, bool(inner))
                        if inner_key not in inners:
                            inners[inner_key] = [0, set(), collections.Counter(), collections.Counter()]
                        inner_summary = inners[inner_key]
                        inner_summary[0] += 1
                        inner_summary[1].add(node_index)
                        inner_summary[2][prop] += 1
                        inner_summary[3][context_id] += 1
                    # Original all-callback inventory is preserved separately.
                    # Retain detailed entries only for the two requested types.
                    if detail:
                        lines.append(f'PROPERTY node={node_index} list={offset:x} slot={slot} entry={entry:x} id={prop:x} callback1C8={callback:x} callback_vt_rva={callback_vt-game_base:x} callback_vt10_rva={function-game_base:x} contextID1D0={context_id:x} kind={kind}{extra_meta}')
        for key, summary in sorted(callbacks.items()):
            vt, function, context_id = key
            properties = ','.join(f'{prop:x}:{count}' for prop, count in sorted(summary[2].items()))
            offsets = ','.join(f'{offset:x}:{count}' for offset, count in sorted(summary[3].items()))
            lines.append(f'CALLBACK_SUMMARY vt_rva={vt-game_base if vt else 0:x} vt10_rva={function-game_base if function else 0:x} contextID={context_id:x} null={int(not vt)} entries={summary[0]} nodes={len(summary[1])} properties={properties} lists={offsets}')
        for key, count in sorted(routes.items()):
            vt, method70, method78, methodC8 = key
            lines.append(f'WIDGET_SUMMARY vt_rva={vt-game_base:x} vt70_rva={method70-game_base:x} vt78_rva={method78-game_base:x} vtC8_rva={methodC8-game_base:x} nodes={count}')
        for key, summary in sorted(inners.items()):
            vt, function, owner_vt, same_owner, same_context, valid_index, present = key
            properties = ','.join(f'{prop:x}:{count}' for prop, count in sorted(summary[2].items()))
            contexts = ','.join(f'{context_id:x}:{count}' for context_id, count in sorted(summary[3].items()))
            lines.append(f'INNER_SUMMARY vt_rva={vt-game_base if vt else 0:x} vt10_rva={function-game_base if function else 0:x} owner_vt_rva={owner_vt-game_base:x} owner_is_node={int(same_owner)} owner_context_matches={int(same_context)} valid_index={int(valid_index)} present={int(present)} entries={summary[0]} nodes={len(summary[1])} properties={properties} contexts={contexts}')
        for offset, data in sorted(lists.items()):
            properties = ','.join(f'{prop:x}:{count}' for prop, count in sorted(data[3].items()))
            lines.append(f'LIST_SUMMARY offset={offset:x} headers={data[0]} nonempty={data[1]} entries={data[2]} properties={properties}')
        lines.append(f'SUMMARY nodes={len(nodes)} supply_nodes={sum(bool(node[7]) for node in nodes)} entries={total_entries} null_callbacks={null_entries} unique_callbacks={len(callbacks)} unique_widgets={len(routes)} texture_callbacks={texture_entries} texture_valid_index={texture_valid} texture_owner_is_node={texture_same_owner} indirect_callbacks={indirect_entries} indirect_valid_index={indirect_valid} indirect_inner_present={indirect_present} indirect_owner_is_node={indirect_same_owner} unique_inner_routes={len(inners)} reads={reads} bytes={bytes_read}')
        lines.append('END complete=1 metadata_stable=1 stable_samples=2 native_refresh_executed=0')
    except ProbeRefused as error:
        lines = lines[:2] + [f'END complete=0 reason={error} reads={reads} bytes={bytes_read}']
    finally:
        k.CloseHandle(process)
    REPORT.write_text('\n'.join(lines) + '\n', encoding='utf-8')
    # The file retains the bounded inventory; stdout is the aggregate only.
    print('\n'.join(line for line in lines if not line.startswith(('NODE ', 'PROPERTY_HEADER ', 'PROPERTY '))))
    return 0 if lines[-1].startswith('END complete=1') else 2


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (ProbeRefused, OSError, struct.error):
        print('TT_INNER_CALLBACKS END complete=0 reason=preflight_or_os_failure text_reads=0 payload_reads=0 writes=0 game_calls=0')
        raise SystemExit(2)

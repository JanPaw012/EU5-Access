"""One-session metadata witnesses for cached-tooltip event side-effect gates.

No game writes/calls/input, text/AST/Any/value/listener payload reads or broad
scan. Parent reviews and obtains terminal approval before execution. All older
tools and reports are preserved. This does not execute or prove safe callbacks.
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
NODE_LIMIT, DEPTH_LIMIT, CHILD_LIMIT, ENTRY_LIMIT = 1024, 32, 256, 128
BYTE_LIMIT, READ_LIMIT, SECONDS_LIMIT = 4 * 1024 * 1024, 60000, 15
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-side-effects-50648-20261008.txt'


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
    lines = [f'TT_SIDE_EFFECTS pid={PID} creation={CREATION} game_sha256={GAME_HASH} core_disk_sha256={CORE_HASH} text_reads=0 payload_reads=0 writes=0 game_calls=0',
             'SCOPE retained_cache_after_actor=1 listener_payload_reads=0 filter_opaque_arg_reads=0 callback_execution_proven=0']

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

    def byte(at):
        return read(at, 1)[0]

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

        def validator_metadata(widget):
            validator, vt, test_function, transform_function = u64(widget + 0x408), 0, 0, 0
            if validator:
                vt = u64(validator)
                test_function, transform_function = method(vt, 8), method(vt, 0x10)
                require(vt == u64(validator), 'validator_vt_changed')
            return validator, vt, test_function, transform_function

        def filter_metadata(field):
            array, capacity, count, header = vector(field, CHILD_LIMIT, 0x18, 4096)
            records = []
            for slot in range(count):
                record = array + slot * 0x18
                muted = byte(record + 0x10)
                callback = vt = function = 0
                if muted == 0:
                    callback = u64(record)
                    require(bool(callback), 'active_filter_callback_missing')
                    vt = u64(callback)
                    function = method(vt, 8)
                    require(callback == u64(record) and vt == u64(callback), 'filter_callback_changed')
                require(muted == byte(record + 0x10), 'filter_muted_changed')
                records.append((slot, callback, vt, function, muted))
            require(header == read(field, 16), 'filter_header_changed')
            return array, capacity, count, tuple(records)

        def snapshot():
            identity = source_sample()
            nodes, visited, context_filters = [], set(), ()
            pending = [(identity[1], identity[3], 0)]
            while pending:
                widget, parent, depth = pending.pop()
                require(len(nodes) < NODE_LIMIT and depth <= DEPTH_LIMIT and widget not in visited,
                        'tree_limit_or_duplicate')
                visited.add(widget)
                vt, actual_parent, context = u64(widget), u64(widget + 0xF0), u64(widget + 0xE0)
                game_pointer(vt, 8, 'widget_vt_outside_game')
                require(actual_parent == parent and context == CONTEXT, 'tree_identity')
                event_function = method(vt, 0x68)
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
                listeners = validator = text_gates = progress_gate = ()
                if vt in (game_base + TEXT_VT, game_base + PROGRESS_VT):
                    listener_array, listener_capacity, listener_count, listener_header = vector(widget + 0x2D0, CHILD_LIMIT, 0x48, 4096)
                    listener_records = []
                    for slot in range(listener_count):
                        callable_field = listener_array + slot * 0x48 + 0x40
                        callback, callback_vt, function = u64(callable_field), 0, 0
                        if callback:
                            callback_vt = u64(callback)
                            function = method(callback_vt, 0x10)
                            require(callback_vt == u64(callback), 'listener_vt_changed')
                        require(callback == u64(callable_field), 'listener_callable_changed')
                        listener_records.append((slot, callback, callback_vt, function))
                    listeners = (listener_array, listener_capacity, listener_count, tuple(listener_records))
                    require(listener_header == read(widget + 0x2D0, 16), 'listener_header_changed')
                if vt == game_base + TEXT_VT:
                    validator = validator_metadata(widget)
                    text_gates = (byte(widget + 0x410), method(vt, 0x250), method(vt, 0x268), method(vt, 0x280))
                    require(validator == validator_metadata(widget) and text_gates[0] == byte(widget + 0x410),
                            'text_gate_changed')
                elif vt == game_base + PROGRESS_VT:
                    progress_gate = (u32(widget + 0x274), method(vt, 0xC8))
                dispatch = ()
                if model_entries:
                    suppressed = bool(flags & 1)
                    widget_filters = ()
                    if not suppressed:
                        fresh_context_filters = filter_metadata(CONTEXT + 0x290)
                        if context_filters:
                            require(context_filters == fresh_context_filters, 'context_filters_changed')
                        context_filters = fresh_context_filters
                        widget_filters = filter_metadata(widget + 0x138)
                    dispatch = (suppressed, event_function, widget_filters)
                require(child_header == read(widget + 0xF8, 16) and
                        (not count or children == struct.unpack('<' + 'Q' * count, read(array, count * 8))), 'children_changed')
                require((vt, actual_parent, context, supply, flags) ==
                        (u64(widget), u64(widget + 0xF0), u64(widget + 0xE0), u64(widget + 0xE8), u32(widget + 0xD8)),
                        'node_changed')
                nodes.append((widget, parent, depth, vt, flags, array, capacity, count, children, supply,
                              tuple(property_lists), model_entries, listeners, validator, text_gates, progress_gate,
                              dispatch, event_function))
                for child in reversed(children):
                    pending.append((child, widget, depth + 1))
            require(identity == source_sample(), 'cached_identity_changed')
            if context_filters:
                require(context_filters == filter_metadata(CONTEXT + 0x290), 'context_filters_changed')
            return identity, tuple(nodes), context_filters

        first, second = snapshot(), snapshot()
        session_current()
        require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_changed')
        require(first == second, 'tree_metadata_unstable')
        identity, nodes, context_filters = second
        lines.append(f'SOURCE widget={SOURCE:x} context={CONTEXT:x} definition={identity[0]:x} cache={identity[1]:x} supply={identity[2]:x} parent={identity[3]:x} game_base={game_base:x} core_base={core_base:x} exact_paths=1')
        filter_routes = collections.Counter()

        def output_filters(scope, node_index, metadata):
            if not metadata:
                return
            array, capacity, count, records = metadata
            active = sum(record[4] == 0 for record in records)
            lines.append(f'FILTER_HEADER scope={scope} node={node_index} array={array:x} capacity={capacity} count={count} active={active}')
            for slot, callback, vt, function, muted in records:
                if not muted:
                    filter_routes[(scope, vt, function)] += 1
                    lines.append(f'FILTER scope={scope} node={node_index} slot={slot} callback={callback:x} vt_rva={vt-game_base:x} vt8_rva={function-game_base:x}')

        output_filters('context', -1, context_filters)
        text_count = progress_count = nonempty_listeners = validators = model_nodes = 0
        text_flag_masks = collections.Counter()
        event_methods = collections.Counter()
        listener_routes = collections.Counter()
        for index, node in enumerate(nodes):
            widget, parent, depth, vt, flags, array, capacity, count, children, supply, props, model_entries, listeners, validator, text_gates, progress_gate, dispatch, event_function = node
            event_methods[(vt, event_function)] += 1
            lines.append(f'NODE_EVENT node={index} widget={widget:x} parent={parent:x} depth={depth} vt_rva={vt-game_base:x} vt68_rva={event_function-game_base:x} flags={flags:x}')
            if listeners:
                listener_array, listener_capacity, listener_count, listener_records = listeners
                kind = 'TEXT' if vt == game_base + TEXT_VT else 'PROGRESS'
                text_count += int(kind == 'TEXT')
                progress_count += int(kind == 'PROGRESS')
                nonempty_listeners += int(listener_count != 0)
                lines.append(f'LISTENERS node={index} widget={widget:x} vt_rva={vt-game_base:x} kind={kind} array2D0={listener_array:x} capacity2D8={listener_capacity} count2DC={listener_count}')
                for slot, callback, callback_vt, function in listener_records:
                    listener_routes[(kind, callback_vt, function)] += 1
                    lines.append(f'LISTENER_CALLABLE node={index} kind={kind} slot={slot} callback40={callback:x} vt_rva={callback_vt-game_base if callback_vt else 0:x} vt10_rva={function-game_base if function else 0:x} null={int(not callback)}')
            if validator:
                pointer, validator_vt, test_function, transform_function = validator
                validators += int(bool(pointer))
                text_flag_masks[text_gates[0]] += 1
                lines.append(f'TEXT_GATES node={index} validator408={pointer:x} validator_vt_rva={validator_vt-game_base if validator_vt else 0:x} validator_vt8_rva={test_function-game_base if test_function else 0:x} validator_vt10_rva={transform_function-game_base if transform_function else 0:x} flags410={text_gates[0]:x} vt250_rva={text_gates[1]-game_base:x} vt268_rva={text_gates[2]-game_base:x} vt280_rva={text_gates[3]-game_base:x}')
            if progress_gate:
                lines.append(f'PROGRESS_GATES node={index} pending274={progress_gate[0]} vtC8_rva={progress_gate[1]-game_base:x} value_payload_reads=0')
            if dispatch:
                model_nodes += 1
                suppressed, function, widget_filters = dispatch
                lines.append(f'MODEL_EVENT node={index} widget={widget:x} vt_rva={vt-game_base:x} property381_count={model_entries} suppressed_D8bit1={int(suppressed)} vt68_rva={function-game_base:x}')
                output_filters('widget', index, widget_filters)
        for (scope, vt, function), count in sorted(filter_routes.items()):
            lines.append(f'FILTER_SUMMARY scope={scope} vt_rva={vt-game_base:x} vt8_rva={function-game_base:x} active_records={count}')
        for flag, count in sorted(text_flag_masks.items()):
            lines.append(f'TEXT_FLAGS_SUMMARY flags410={flag:x} bit10={int(bool(flag&0x10))} bit20={int(bool(flag&0x20))} nodes={count}')
        for (vt, function), count in sorted(event_methods.items()):
            lines.append(f'EVENT_METHOD_SUMMARY vt_rva={vt-game_base:x} vt68_rva={function-game_base:x} nodes={count}')
        for (kind, vt, function), count in sorted(listener_routes.items()):
            lines.append(f'LISTENER_SUMMARY kind={kind} vt_rva={vt-game_base if vt else 0:x} vt10_rva={function-game_base if function else 0:x} null={int(not vt)} records={count}')
        lines.append(f'SUMMARY nodes={len(nodes)} TEXT_nodes={text_count} PROGRESS_nodes={progress_count} nonempty_listener_headers={nonempty_listeners} listener_callable_records={sum(listener_routes.values())} unique_listener_routes={len(listener_routes)} nonnull_text_validators={validators} model381_nodes={model_nodes} unique_filter_routes={len(filter_routes)} reads={reads} bytes={bytes_read}')
        lines.append('END complete=1 stable_samples=2 metadata_stable=1 side_effect_safety_proven=0')
    except ProbeRefused as error:
        lines = lines[:2] + [f'END complete=0 reason={error} reads={reads} bytes={bytes_read}']
    finally:
        k.CloseHandle(process)
    REPORT.write_text('\n'.join(lines) + '\n', encoding='utf-8')
    print('\n'.join(line for line in lines if not line.startswith(('LISTENERS ', 'LISTENER_CALLABLE ', 'TEXT_GATES ', 'PROGRESS_GATES ', 'FILTER ', 'NODE_EVENT '))))
    return 0 if lines[-1].startswith('END complete=1') else 2


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (ProbeRefused, OSError, struct.error):
        print('TT_SIDE_EFFECTS END complete=0 reason=preflight_or_os_failure text_reads=0 payload_reads=0 writes=0 game_calls=0')
        raise SystemExit(2)

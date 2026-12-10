"""Bounded metadata-only cached-tooltip tree probe for one exact EU5 session.

No input, native calls, writes to EU5, broad memory scan or text payload output.
Run only after the parent obtains terminal approval. This samples the retained
cache after an actor completed; it cannot reconstruct values during that actor.
"""
import ctypes as c
from ctypes import wintypes as w
import hashlib
import pathlib
import struct
import time

PID = 50648
CREATION = 134358954128366567
EXE = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
CORE = EXE.parent / 'EU5AccessCore.dll'
GAME_HASH = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
CORE_HASH = '3B87092C4E777B06A538939DC4BA38C63142151DC50167AD1F7DC18D2E80FDFB'
SOURCE = 0x38D86CA2400
CONTEXT = 0x38D8C231C00
TEXT_VT = 0x630BC60
BOOL_VT = 0x6292C58
VISIBLE_PROPERTY = 0x307
NODE_LIMIT, DEPTH_LIMIT, CHILD_LIMIT, EXPR_LIMIT = 1024, 32, 256, 128
BYTE_LIMIT, READ_LIMIT, SECONDS_LIMIT = 4 * 1024 * 1024, 60000, 15
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-tree-50648-20261008.txt'


class ProbeRefused(Exception):
    """Only a fixed metadata reason is published; never include memory bytes."""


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
    require(digest(EXE) == GAME_HASH, 'game_disk_hash')
    require(digest(CORE) == CORE_HASH, 'core_disk_hash')
    k = c.WinDLL('kernel32', use_last_error=True)
    k.OpenProcess.argtypes = [w.DWORD, w.BOOL, w.DWORD]
    k.OpenProcess.restype = w.HANDLE
    k.ReadProcessMemory.argtypes = [w.HANDLE, c.c_void_p, c.c_void_p, c.c_size_t, c.POINTER(c.c_size_t)]
    k.ReadProcessMemory.restype = w.BOOL
    k.GetProcessTimes.argtypes = [w.HANDLE, c.POINTER(w.FILETIME), c.POINTER(w.FILETIME), c.POINTER(w.FILETIME), c.POINTER(w.FILETIME)]
    k.GetProcessTimes.restype = w.BOOL
    k.QueryFullProcessImageNameW.argtypes = [w.HANDLE, w.DWORD, w.LPWSTR, c.POINTER(w.DWORD)]
    k.QueryFullProcessImageNameW.restype = w.BOOL
    k.GetExitCodeProcess.argtypes = [w.HANDLE, c.POINTER(w.DWORD)]
    k.GetExitCodeProcess.restype = w.BOOL
    k.CloseHandle.argtypes = [w.HANDLE]
    k.CloseHandle.restype = w.BOOL
    ps = c.WinDLL('psapi', use_last_error=True)
    ps.EnumProcessModulesEx.argtypes = [w.HANDLE, c.POINTER(c.c_void_p), w.DWORD, c.POINTER(w.DWORD), w.DWORD]
    ps.EnumProcessModulesEx.restype = w.BOOL
    ps.GetModuleFileNameExW.argtypes = [w.HANDLE, c.c_void_p, w.LPWSTR, w.DWORD]
    ps.GetModuleFileNameExW.restype = w.DWORD
    process = k.OpenProcess(0x410, False, PID)  # QUERY_INFORMATION | VM_READ; no write rights
    require(bool(process), 'open_process')
    started, bytes_read, reads = time.monotonic(), 0, 0
    lines = [f'TT_TREE pid={PID} creation={CREATION} game_sha256={GAME_HASH} core_disk_sha256={CORE_HASH} payloads=0 writes=0 game_calls=0',
             'SCOPE retained_cache_after_actor=1 current_actor_snapshot=0 heap_text_body_read=0 text_payload_output=0 text_content_stability_proven=0']

    def read(at, size):
        nonlocal bytes_read, reads
        require(0 < size <= 8193 and 0x10000 <= at <= 0x7FFFFFFFFFFF - size, 'read_range')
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

    def session_current():
        times = [w.FILETIME() for _ in range(4)]
        require(bool(k.GetProcessTimes(process, *[c.byref(t) for t in times])), 'process_times')
        require(times[0].dwLowDateTime + (times[0].dwHighDateTime << 32) == CREATION, 'creation_changed')
        image, length = c.create_unicode_buffer(32768), w.DWORD(32768)
        require(bool(k.QueryFullProcessImageNameW(process, 0, image, c.byref(length))) and
                same_path(image.value, EXE), 'process_image')
        exit_code = w.DWORD()
        require(bool(k.GetExitCodeProcess(process, c.byref(exit_code))) and exit_code.value == 259,
                'process_exited')

    def vector(field, limit, stride, max_capacity):
        header = read(field, 16)
        array, capacity, count = struct.unpack('<Qii', header)
        require(0 <= count <= limit and count <= capacity <= max_capacity and
                (not count or 0x10000 <= array <= 0x7FFFFFFFFFFF - count * stride), 'vector_bounds')
        return array, capacity, count, header

    def string_header(field, limit):
        header = read(field, 16)
        if not header[15] & 0x80:
            length = header[15]
            valid = length <= 14 and header[length] == 0 and 0 not in header[:length]
            return length, valid, False, field, header
        pointer, length, capacity = struct.unpack('<QII', header)
        valid = length <= limit and (capacity & 0x7FFFFFFF) > length and \
            0x10000 <= pointer <= 0x7FFFFFFFFFFF - length - 1
        return length, valid, True, pointer, header

    def known_name(widget, literal):
        # Read only enough to compare one fixed public identifier. No name is output.
        length, valid, heap, pointer, header = string_header(widget + 0x198, 255)
        if not valid or length != len(literal):
            return False
        value = read(pointer, length + 1) if heap else header[:length + 1]
        return value == literal + b'\0' and header == read(widget + 0x198, 16)

    try:
        session_current()
        modules, needed = (c.c_void_p * 512)(), w.DWORD()
        require(bool(ps.EnumProcessModulesEx(process, modules, c.sizeof(modules), c.byref(needed), 3)),
                'module_enum')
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
        lines.append(f'MODULES game_base={game_base:x} core_base={core_base:x} exact_paths=1')

        def source_sample():
            vt, context = u64(SOURCE), u64(SOURCE + 0xE0)
            require(vt == game_base + TEXT_VT and context == CONTEXT, 'source_identity')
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
            require(siblings.count(cached) == 1 and header == read(parent + 0xF8, 16),
                    'cached_parent_not_reciprocal')
            return definition, cached, supply, parent

        def snapshot():
            identity = source_sample()
            _, cached, _, root_parent = identity
            nodes, visited = [], set()
            pending = [(cached, root_parent, 0, False)]
            while pending:
                widget, parent, depth, blocked = pending.pop()
                require(len(nodes) < NODE_LIMIT and depth <= DEPTH_LIMIT and widget not in visited,
                        'tree_limit_or_duplicate')
                visited.add(widget)
                vt, actual_parent, context = u64(widget), u64(widget + 0xF0), u64(widget + 0xE0)
                require(vt and actual_parent == parent and context == CONTEXT, 'tree_identity')
                flags = u32(widget + 0xD8)
                alpha = read(widget + 0x110, 8)
                array, capacity, count, child_header = vector(widget + 0xF8, CHILD_LIMIT, 8, 4096)
                children = struct.unpack('<' + 'Q' * count, read(array, count * 8)) if count else ()
                require(len(set(children)) == count, 'duplicate_child')
                # This traversal intentionally includes hidden branches for diagnosis.
                supply = u64(widget + 0xE8)
                expressions = expr_capacity = expr_count = visible_count = 0
                expr_header, property_ids, visible = b'', [], []
                if supply:
                    expressions, expr_capacity, expr_count, expr_header = vector(supply + 0x48, EXPR_LIMIT, 0x1D8, 1024)
                    for i in range(expr_count):
                        entry = expressions + i * 0x1D8
                        prop = u32(entry + 0x20)
                        property_ids.append(prop)
                        if prop != VISIBLE_PROPERTY:
                            continue
                        visible_count += 1
                        tag = u64(entry + 0x30)
                        type_pointer, type_vt, payload, value, valid = tag & ~1, 0, entry + 0x38, None, False
                        if type_pointer >= 0x10000:
                            type_vt = u64(type_pointer)
                            if type_vt == game_base + BOOL_VT:
                                if tag & 1:
                                    payload = u64(payload)
                                if 0x10000 <= payload <= 0x7FFFFFFFFFFF - 1:
                                    raw_bool = read(payload, 1)[0]
                                    if raw_bool <= 1:
                                        value, valid = bool(raw_bool), True
                        visible.append((i, entry, bool(tag), type_pointer, type_vt, bool(tag & 1), valid, value))
                    require(expr_header == read(supply + 0x48, 16), 'expression_header_changed')
                property_lists = []
                if supply:
                    for offset in (0, 0x18, 0x30, 0x48):
                        entries, list_capacity, list_count, list_header = vector(supply + offset, EXPR_LIMIT, 0x1D8, 1024)
                        records = []
                        for slot in range(list_count):
                            entry = entries + slot * 0x1D8
                            prop, expression, tag = u32(entry + 0x20), u64(entry + 0x188), u64(entry + 0x30)
                            type_pointer, type_vt, bool_valid, bool_value = tag & ~1, 0, False, None
                            if type_pointer >= 0x10000:
                                type_vt = u64(type_pointer)
                                if type_vt == game_base + BOOL_VT:
                                    payload = u64(entry + 0x38) if tag & 1 else entry + 0x38
                                    if 0x10000 <= payload <= 0x7FFFFFFFFFFF - 1:
                                        raw_bool = read(payload, 1)[0]
                                        if raw_bool <= 1:
                                            bool_valid, bool_value = True, bool(raw_bool)
                            records.append((slot, entry, prop, expression, type_pointer,
                                            type_vt, bool(tag & 1), bool_valid, bool_value))
                        require(list_header == read(supply + offset, 16), 'property_header_changed')
                        property_lists.append((offset, entries, list_capacity, list_count, tuple(records)))
                require(visible_count <= 1, 'duplicate_visibility_property')
                condition = visible[0][-1] if visible else (True if not depth else not bool(flags & 0x10))
                public = 'UNCONFIRMED' if visible and not visible[0][-2] else \
                    'HIDDEN' if condition is False else 'TEXT' if vt == game_base + TEXT_VT else 'CONTAINER'
                private_control = known_name(widget, b'sdk_editbox')
                if private_control:
                    public = 'UNCONFIRMED'
                text_length, text_valid, text_heap = 0, False, False
                if vt == game_base + TEXT_VT and not private_control:
                    text_length, text_valid, text_heap, _, text_header = string_header(widget + 0x3C8, 8192)
                    require(text_header == read(widget + 0x3C8, 16), 'text_header_changed')
                tooltip_text = known_name(widget, b'TooltipText')
                require(child_header == read(widget + 0xF8, 16) and
                        (not count or children == struct.unpack('<' + 'Q' * count, read(array, count * 8))),
                        'children_changed')
                require(vt == u64(widget) and actual_parent == u64(widget + 0xF0) and
                        context == u64(widget + 0xE0) and supply == u64(widget + 0xE8) and
                        flags == u32(widget + 0xD8) and alpha == read(widget + 0x110, 8), 'node_changed')
                eligible = public == 'TEXT' and not blocked and text_valid and text_length > 0
                nodes.append((widget, parent, depth, vt, flags, array, capacity, count, supply,
                              expressions, expr_capacity, expr_count, tuple(property_ids), tuple(visible),
                              public, blocked, text_length, text_valid, text_heap, tooltip_text,
                              private_control, eligible, children, alpha, tuple(property_lists)))
                for child in reversed(children):
                    pending.append((child, widget, depth + 1, blocked or public in ('HIDDEN', 'UNCONFIRMED')))
            require(identity == source_sample(), 'cached_identity_changed')
            return identity, tuple(nodes)

        first, second = snapshot(), snapshot()
        session_current()
        require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_changed')
        require(first == second, 'tree_metadata_unstable')
        identity, nodes = second
        lines.append(f'SOURCE widget={SOURCE:x} context={CONTEXT:x} definition={identity[0]:x} cache={identity[1]:x} cache_supply={identity[2]:x} cache_parent={identity[3]:x} stable_metadata_samples=2')
        for i, node in enumerate(nodes):
            (widget, parent, depth, vt, flags, array, capacity, count, supply, expressions,
             expr_capacity, expr_count, props, visible, public, blocked, length, text_valid,
             text_heap, tooltip_text, private_control, eligible, _, alpha, property_lists) = node
            alpha_one = tuple(alpha[at:at+4] == b'\x00\x00\x80\x3f' for at in (0, 4))
            lines.append(f'NODE index={i} widget={widget:x} parent={parent:x} depth={depth} vt_rva={vt-game_base:x} flags={flags:x} alpha_one={int(alpha_one[0])},{int(alpha_one[1])} children={array:x} capacity={capacity} count={count} supply={supply:x} expressions={expressions:x} expr_capacity={expr_capacity} expr_count={expr_count} visibility_count={len(visible)} public={public} ancestor_blocked={int(blocked)} text_length={length} text_header_valid={int(text_valid)} text_heap={int(text_heap)} TooltipText={int(tooltip_text)} private_control={int(private_control)} segment_eligible={int(eligible)} properties=' + ','.join(f'{p:x}' for p in props))
            for slot, entry, initialized, type_pointer, type_vt, indirect, valid, value in visible:
                lines.append(f'VISIBLE node={i} slot={slot} entry={entry:x} initialized={int(initialized)} type={type_pointer:x} type_vt_rva={type_vt-game_base if type_vt else 0:x} indirect={int(indirect)} bool_valid={int(valid)} bool_value={int(value) if valid else "unknown"}')
            for offset, array, capacity, count, records in property_lists:
                lines.append(f'PROPERTY_HEADER node={i} supply_offset={offset:x} array={array:x} capacity={capacity} count={count}')
                for slot, entry, prop, expression, type_pointer, type_vt, indirect, valid, value in records:
                    lines.append(f'PROPERTY node={i} list={offset:x} slot={slot} entry={entry:x} id={prop:x} is917={int(prop==0x917)} expression={expression:x} has_expression={int(bool(expression))} cached_initialized={int(bool(type_pointer))} cached_type_rva={type_pointer-game_base if type_pointer else 0:x} cached_type_vt_rva={type_vt-game_base if type_vt else 0:x} indirect={int(indirect)} bool_valid={int(valid)} bool_value={int(value) if valid else "unknown"}')
        actual_texts = [n for n in nodes if n[3] == game_base + TEXT_VT]
        lines.append(f'SUMMARY nodes={len(nodes)} root_public={nodes[0][14]} TEXT_nodes={len(actual_texts)} TEXT_nonempty={sum(n[16]>0 for n in actual_texts)} TEXT_own_hidden={sum(n[14]=="HIDDEN" for n in actual_texts)} TEXT_ancestor_blocked={sum(n[15] for n in actual_texts)} TEXT_unconfirmed={sum(n[14]=="UNCONFIRMED" for n in actual_texts)} TEXT_segment_eligible={sum(n[21] for n in actual_texts)} TooltipText_nodes={sum(n[19] for n in nodes)} reads={reads} bytes={bytes_read}')
        lines.append('END complete=1 metadata_stable=1 native_visibility_reconstructed=0')
    except ProbeRefused as error:
        # A failed or changing snapshot never publishes partially collected nodes.
        lines = lines[:2] + [f'END complete=0 reason={error} reads={reads} bytes={bytes_read}']
    finally:
        k.CloseHandle(process)
    REPORT.write_text('\n'.join(lines) + '\n', encoding='utf-8')
    print('\n'.join(lines))
    return 0 if lines[-1].startswith('END complete=1') else 2


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (ProbeRefused, OSError):
        # OS errors may include paths; keep this stdout metadata-only and bounded.
        print('TT_TREE END complete=0 reason=preflight_or_os_failure payloads=0 writes=0 game_calls=0')
        raise SystemExit(2)

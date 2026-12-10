"""Two bounded metadata snapshots of one exact retained tooltip subtree.

Exact session/Core/EXE pins; QUERY_INFORMATION|VM_READ only. First collect
only the owned tree. Then sample TEXT gates, event-filter identities and
exact Box layout fields, including its already collected own parent. No
text/name/model/private payload, getters, native calls, input or process writes.
Ancestors are resolved only through the collected tree, stopping at its root.
Common visibility metadata covers listener callable identities, optional
renderer VT/VT50 identities, signed canvas indices and the context canvas pointer.
"""
import ctypes as c
from ctypes import wintypes as w
import hashlib
import pathlib
import struct
import time

PID, CREATION = 53916, 134359532571822597
SOURCE, CONTEXT, ROOT = 0x5486DAF3600, 0x548D4510000, 0x548662F0800
EXE = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
CORE = EXE.parent / 'EU5AccessCore.dll'
GAME_HASH = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
CORE_HASH = '3C1AB936625EF8D7F735B9ED49A98A2F207D8E360673C985151F5457FA72C197'
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-layout-tree-53916-20261008.txt'
NODE_LIMIT, DEPTH_LIMIT, CHILD_LIMIT, EVENT_LIMIT = 256, 32, 256, 64
READ_LIMIT, BYTE_LIMIT, SECONDS_LIMIT = 15000, 256 * 1024, 10
TEXT_VT, LAYOUT_VTS = 0x630BC60, (0x630F7E0, 0x630FE00)
PAIR_OFFSETS = (0x130, 0x170, 0x178, 0x180)
# Diagnostic field IDs, never opaque values:
# node 1/2/3/4 = VT/context/parent/flags; edge 5/6/7 = array/capacity/count.
# layout 1..5 = skip/counter/mode/flags/direction, 6..8 = listener header,
# 9 = raw header; 100..111 = layout geometry DWORDs in pair order,
# 200..207 = parent geometry DWORDs; 300..302 = VT30/40/248; 303 = parentVT40.
# visibility 40/41/42/43 = listener array/capacity/count/raw header,
# 44 = callable list; 45/46/47 = renderer/VT/VT50; 48 = signed canvas index.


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
    lines = [f'TT_LAYOUT_TREE pid={PID} creation={CREATION} core_sha256={CORE_HASH} text_reads=0 native_calls=0 writes=0',
             f'SCOPE node_limit={NODE_LIMIT} depth_limit={DEPTH_LIMIT} read_limit={READ_LIMIT} byte_limit={BYTE_LIMIT} seconds_limit={SECONDS_LIMIT} owned_tree_only=1 model_payloads=0 event_payloads=0 visibility_listener_identities=1 renderer_identities=1 canvas_indices=1 canvas_table_reads=0 after_actor=1 actor_snapshot=0']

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

    def pair(at):
        return struct.unpack('<II', read(at, 8))

    def header(at, limit, stride):
        raw = read(at, 16)
        array, capacity, count = struct.unpack('<QII', raw)
        require(count <= limit and count <= capacity <= 4096 and
                (not count or 0x10000 <= array <= 0x7FFFFFFFFFFF - count * stride), 'vector')
        return array, capacity, count, raw

    def children(widget):
        head = header(widget + 0xF8, CHILD_LIMIT, 8)
        members_raw = read(head[0], head[2] * 8) if head[2] else b''
        members = struct.unpack('<' + 'Q' * head[2], members_raw) if head[2] else ()
        repeat = read(widget + 0xF8, 16)
        changed = [str(5 + i) for i, (a, b) in enumerate(zip(head[:3], struct.unpack('<QII', repeat))) if a != b]
        require(head[3] == repeat, f'children_header_changed_at_{widget:x}_ids_{",".join(changed)}')
        return head, members, members_raw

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

    try:
        session()
        modules_before = module_bases()
        base, core_base = modules_before

        def rva(at):
            return at - base if base <= at < base + 0x9000000 else 0

        def origin():
            require(q(SOURCE) == base + TEXT_VT and q(SOURCE + 0xE0) == CONTEXT, 'source_identity')
            definition = q(SOURCE + 0x1D8)
            require(definition and q(definition + 0x58) == ROOT, 'cache_identity')
            require(q(ROOT) == base + 0x6315CE8 and q(ROOT + 0xE0) == CONTEXT, 'root_identity')
            supply, parent = q(ROOT + 0xE8), q(ROOT + 0xF0)
            require(supply and q(supply + 0xF8) == SOURCE, 'root_binding')
            require(parent and q(parent + 0xE0) == CONTEXT, 'root_parent')
            head, members, members_raw = children(parent)
            require(sum(child == ROOT for child in members) == 1, 'root_reciprocal')
            # This existing root attachment check is the only external parent
            # sample. Layout ancestors/geometry never cross the owned root.
            return definition, supply, parent, head, members_raw

        def node_identity(widget):
            return q(widget), q(widget + 0xE0), q(widget + 0xF0), u(widget + 0xD8)

        def same_node(expected, actual, label, index, widget):
            changed = [str(i + 1) for i, (a, b) in enumerate(zip(expected, actual)) if a != b]
            require(expected == actual, f'{label}_node_{index}_at_{widget:x}_ids_{",".join(changed)}')

        def same_layout(expected, actual, index, widget):
            changed, geometry = [], []
            for i in range(5):
                if expected[i] != actual[i]:
                    changed.append(i + 1)
            for i in range(3):
                if expected[5][i] != actual[5][i]:
                    changed.append(6 + i)
            if expected[5][3] != actual[5][3] and not any(i in changed for i in (6, 7, 8)):
                changed.append(9)
            for member, first_id in ((6, 100), (7, 200)):
                for i, (before_pair, after_pair) in enumerate(zip(expected[member], actual[member])):
                    for axis, (before, after) in enumerate(zip(before_pair, after_pair)):
                        if before != after:
                            field = first_id + i * 2 + axis
                            changed.append(field)
                            geometry.append(f'{field}:{before:08x}>{after:08x}')
            for i, (before, after) in enumerate(zip(expected[8], actual[8])):
                if before != after:
                    changed.append(300 + i)
            if expected[9] != actual[9]:
                changed.append(303)
            reason = f'layout_fields_changed_node_{index}_at_{widget:x}_ids_{",".join(map(str, changed))}'
            if geometry:
                reason += '_geometry_' + ','.join(geometry)
            require(expected == actual, reason)

        def visibility_fields(widget):
            listeners = header(widget + 0x30, 128, 0x48)
            callables = []
            for i in range(listeners[2]):
                callback = q(listeners[0] + i * 0x48 + 0x40)
                vt = q(callback) if callback else 0
                function = q(vt + 0x10) if callback else 0
                callables.append((callback, vt, function))
            renderer = q(widget + 0xD0)
            renderer_vt = q(renderer) if renderer else 0
            renderer_function = q(renderer_vt + 0x50) if renderer else 0
            canvas_index = struct.unpack('<i', read(widget + 0x244, 4))[0]
            return listeners, tuple(callables), renderer, renderer_vt, renderer_function, canvas_index

        def same_visibility(expected, actual, index, widget):
            changed = [40 + i for i in range(4) if expected[0][i] != actual[0][i]]
            changed += [43 + i for i in range(1, 6) if expected[i] != actual[i]]
            records = [str(i) for i, (a, b) in enumerate(zip(expected[1], actual[1])) if a != b]
            if len(expected[1]) != len(actual[1]):
                records.append(str(min(len(expected[1]), len(actual[1]))))
            reason = f'visibility_metadata_changed_node_{index}_at_{widget:x}_ids_{",".join(map(str, changed))}'
            if records:
                reason += '_records_' + ','.join(records)
            require(expected == actual, reason)

        def event_metadata(out, label, field, own):
            events = header(field, EVENT_LIMIT, 0x18)
            out.append(f'EVENT_HEADER node={label} array={events[0]:x} capacity={events[1]} count={events[2]}')
            active = 0
            for i in range(events[2]):
                at = events[0] + i * 0x18
                muted = byte(at + 0x10)
                if muted:
                    out.append(f'EVENT node={label} index={i} muted={muted}')
                    require(muted == byte(at + 0x10), 'event_muted_changed')
                    continue
                callback = q(at)
                require(bool(callback), 'event_callback_null')
                vt = q(callback)
                function = q(vt + 8)
                out.append(f'EVENT node={label} index={i} muted=0 callback={callback:x} callback_is_own_node={int(callback in own)} vt={vt:x} vt_rva={rva(vt):x} function={function:x} function_rva={rva(function):x}')
                require(not byte(at + 0x10) and callback == q(at) and vt == q(callback) and
                        function == q(vt + 8), 'event_identity_changed')
                active += 1
            require(events[3] == read(field, 16), 'event_header_changed')
            return active

        def layout_fields(widget, vt, parent_vt, parent):
            skip, counter = byte(widget + 0x2F0), struct.unpack('<i', read(widget + 0x2F4, 4))[0]
            mode, flags, direction = byte(widget + 0x2F8), byte(widget + 0x2F9), u(widget + 0x314)
            listeners = header(widget + 0x2D0, 128, 0x48)
            values = tuple(pair(widget + offset) for offset in PAIR_OFFSETS + (0x300, 0x308))
            parent_values = tuple(pair(parent + offset) for offset in PAIR_OFFSETS)
            queries = tuple(q(vt + offset) for offset in (0x30, 0x40, 0x248))
            parent_query = q(parent_vt + 0x40)
            return skip, counter, mode, flags, direction, listeners, values, parent_values, queries, parent_query

        def sample():
            pinned = origin()
            out = [f'ROOT source={SOURCE:x} context={CONTEXT:x} definition={pinned[0]:x} prefab={ROOT:x} supply={pinned[1]:x} parent={pinned[2]:x} reciprocal=1']
            context_canvas = q(CONTEXT + 0xC8)
            out.append(f'CANVAS_CONTEXT context={CONTEXT:x} canvas_pointer={context_canvas:x} table_reads=0')
            own, ordered, pending = {}, [], [(ROOT, pinned[2], 0)]
            while pending:
                require(len(own) < NODE_LIMIT, 'node_limit')
                widget, parent, depth = pending.pop()
                require(depth <= DEPTH_LIMIT and widget not in own,
                        f'tree_depth_or_duplicate_node_{len(ordered)}_at_{widget:x}_depth_{depth}')
                identity = node_identity(widget)
                changed = [field for field, valid in ((1, bool(identity[0])), (2, identity[1] == CONTEXT), (3, identity[2] == parent)) if not valid]
                require(identity[0] and identity[1] == CONTEXT and identity[2] == parent,
                        f'node_identity_node_{len(ordered)}_at_{widget:x}_ids_{",".join(map(str, changed))}')
                require(widget == ROOT or parent in own,
                        f'parent_outside_owned_tree_node_{len(ordered)}_at_{widget:x}')
                head, members, members_raw = children(widget)
                index = len(ordered)
                own[widget] = index
                ordered.append((widget, depth, identity, head, members, members_raw))
                out.append(f'NODE index={index} depth={depth} at={widget:x} vt={identity[0]:x} vt_rva={rva(identity[0]):x} context={identity[1]:x} parent={parent:x} flagsD8={identity[3]:x} children_array={head[0]:x} capacity={head[1]} count={head[2]}')
                pending.extend((child, widget, depth + 1) for child in reversed(members))
            out.append(f'TREE_END nodes={len(ordered)} complete_owned_tree=1')
            active = event_metadata(out, 'context', CONTEXT + 0x290, own)
            text_count = layouts = non_uber_parents = nonempty_listeners = visible_children = 0
            for index, (widget, depth, identity, head, members, members_raw) in enumerate(ordered):
                same_node(identity, node_identity(widget), 'selected_node_changed', index, widget)
                active += event_metadata(out, str(index), widget + 0x138, own)
                vt, _, parent, node_flags = identity
                visibility = visibility_fields(widget)
                listener_head, callables, renderer, renderer_vt, renderer_function, canvas_index = visibility
                out.append(f'VISIBILITY node={index} listener_array={listener_head[0]:x} listener_capacity={listener_head[1]} listener_count={listener_head[2]} renderer={renderer:x} renderer_vt={renderer_vt:x} renderer_vt_rva={rva(renderer_vt):x} renderer_virtual50={renderer_function:x} renderer_virtual50_rva={rva(renderer_function):x} canvas_index244_signed={canvas_index} flagD9bit2={int(bool(node_flags & 0x200))}')
                for record, (callback, callback_vt, function) in enumerate(callables):
                    out.append(f'VISIBILITY_LISTENER node={index} index={record} callback={callback:x} vt={callback_vt:x} vt_rva={rva(callback_vt):x} virtual10={function:x} virtual10_rva={rva(function):x}')
                same_visibility(visibility, visibility_fields(widget), index, widget)
                if vt == base + TEXT_VT:
                    text_count += 1
                    axes = read(widget + 0x156, 2)
                    text_fields = byte(widget + 0x410), byte(widget + 0x152), axes, q(vt + 0xE8)
                    out.append(f'TEXT node={index} flags410={text_fields[0]:x} mode152={text_fields[1]:x} byte156={axes[0]:x} byte157={axes[1]:x} byteD9={(node_flags >> 8) & 255:x} virtualE8={text_fields[3]:x} virtualE8_rva={rva(text_fields[3]):x} leaf={int(not head[2])}')
                    require(text_fields == (byte(widget + 0x410), byte(widget + 0x152), read(widget + 0x156, 2), q(vt + 0xE8)), 'text_gate_changed')
                if vt - base in LAYOUT_VTS:
                    layouts += 1
                    require(parent in own, f'layout_parent_outside_root_node_{index}_at_{widget:x}')
                    parent_node = ordered[own[parent]]
                    parent_identity = parent_node[2]
                    same_node(parent_identity, node_identity(parent), f'layout_parent_changed_for_{index}', own[parent], parent)
                    fields = layout_fields(widget, vt, parent_identity[0], parent)
                    skip, counter, mode, flags, direction, listeners, values, parent_values, queries, parent_query = fields
                    direct_visible = sum(not (ordered[own[child]][2][3] & 8) for child in members)
                    visible_children += int(bool(direct_visible))
                    non_uber_parents += int(parent_identity[0] != base + 0x6315CE8)
                    nonempty_listeners += int(bool(listeners[2]))
                    out.append(f'LAYOUT node={index} skip2F0={skip:x} counter2F4_signed={counter} mode2F8={mode} flags2F9={flags:x} direction314={direction} byteD9={(node_flags >> 8) & 255:x} child_count={head[2]} children_without_hidden8={direct_visible} listener_array={listeners[0]:x} listener_capacity={listeners[1]} listener_count={listeners[2]}')
                    for offset, bits in zip(PAIR_OFFSETS + (0x300, 0x308), values):
                        out.append(f'LAYOUT_GEOMETRY node={index} offset={offset:x} first_bits={bits[0]:08x} second_bits={bits[1]:08x}')
                    for slot, function in zip((0x30, 0x40, 0x248), queries):
                        out.append(f'LAYOUT_VIRTUAL node={index} slot={slot:x} function={function:x} function_rva={rva(function):x}')
                    out.append(f'LAYOUT_PARENT node={index} parent_node={own[parent]} at={parent:x} vt_rva={rva(parent_identity[0]):x} byteD9={(parent_identity[3] >> 8) & 255:x} virtual40={parent_query:x} virtual40_rva={rva(parent_query):x}')
                    for offset, bits in zip(PAIR_OFFSETS, parent_values):
                        out.append(f'LAYOUT_PARENT_GEOMETRY node={index} offset={offset:x} first_bits={bits[0]:08x} second_bits={bits[1]:08x}')
                    current, visited = widget, set()
                    for distance in range(DEPTH_LIMIT + 1):
                        require(current in own and current not in visited,
                                f'layout_ancestor_outside_or_cycle_node_{index}_at_{current:x}')
                        visited.add(current)
                        entry = ordered[own[current]]
                        ancestor = entry[2]
                        out.append(f'LAYOUT_ANCESTOR node={index} distance={distance} ancestor_node={own[current]} at={current:x} vt_rva={rva(ancestor[0]):x} context={ancestor[1]:x} parent={ancestor[2]:x} flagsD8={ancestor[3]:x} is_root={int(current == ROOT)}')
                        if current == ROOT:
                            break
                        current = ancestor[2]
                    else:
                        raise Refused(f'layout_ancestor_limit_node_{index}_at_{widget:x}')
                    same_layout(fields, layout_fields(widget, vt, parent_identity[0], parent), index, widget)
                    same_node(parent_identity, node_identity(parent), f'layout_parent_after_changed_for_{index}', own[parent], parent)
            # Recheck the same captured nodes and complete edge arrays without
            # traversing a newly changed graph or reading any unowned parent.
            for widget, depth, identity, head, members, members_raw in ordered:
                index = own[widget]
                same_node(identity, node_identity(widget), 'tree_after_identity_changed', index, widget)
                repeat_head = read(widget + 0xF8, 16)
                changed = [str(5 + i) for i, (a, b) in enumerate(zip(head[:3], struct.unpack('<QII', repeat_head))) if a != b]
                require(head[3] == repeat_head, f'tree_after_edge_header_changed_node_{index}_at_{widget:x}_ids_{",".join(changed)}')
                require(not head[2] or members_raw == read(head[0], head[2] * 8),
                        f'tree_after_edge_members_changed_node_{index}_at_{widget:x}')
            repeat_pin = origin()
            pin_changed = [str(i) for i, (a, b) in enumerate(zip(pinned, repeat_pin)) if a != b]
            require(pinned == repeat_pin, f'root_after_changed_ids_{",".join(pin_changed)}')
            require(context_canvas == q(CONTEXT + 0xC8), 'context_canvas_changed')
            out.append(f'SUMMARY nodes={len(ordered)} text={text_count} layouts={layouts} active_filters={active} non_uber_layout_parents={non_uber_parents} layouts_with_nonempty_listeners={nonempty_listeners} layouts_with_children_without_hidden8={visible_children} native_semantics_proven=0')
            return pinned, tuple(out)

        first, second = sample(), sample()
        require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_changed')
        session()
        require(modules_before == module_bases(), 'modules_changed')
        budget()
        if first != second:
            if first[0] != second[0]:
                changed = [str(i) for i, (a, b) in enumerate(zip(first[0], second[0])) if a != b]
                raise Refused(f'metadata_root_pin_changed_ids_{",".join(changed)}')
            row = next((i for i, (a, b) in enumerate(zip(first[1], second[1])) if a != b),
                       min(len(first[1]), len(second[1])))
            reason = f'metadata_changed_row_{row}'
            if row < len(first[1]) and row < len(second[1]):
                before_line, after_line = first[1][row], second[1][row]
                kind = before_line.split()[0]
                before = dict(part.split('=', 1) for part in before_line.split()[1:] if '=' in part)
                after = dict(part.split('=', 1) for part in after_line.split()[1:] if '=' in part)
                reason += f'_kind_{kind}'
                node = before.get('index') if kind == 'NODE' else before.get('node')
                if node is not None:
                    reason += f'_node_{node}'
                if kind == 'NODE':
                    keys = ('vt', 'context', 'parent', 'flagsD8', 'children_array', 'capacity', 'count')
                    changed = [str(i + 1) for i, key in enumerate(keys) if before.get(key) != after.get(key)]
                    reason += '_ids_' + ','.join(changed)
                if kind in ('LAYOUT_GEOMETRY', 'LAYOUT_PARENT_GEOMETRY') and kind == after_line.split()[0]:
                    offsets = PAIR_OFFSETS + ((0x300, 0x308) if kind == 'LAYOUT_GEOMETRY' else ())
                    offset = int(before['offset'], 16)
                    if before['offset'] == after.get('offset') and offset in offsets:
                        first_id = (100 if kind == 'LAYOUT_GEOMETRY' else 200) + offsets.index(offset) * 2
                        changed = [f'{first_id + axis}:{before[key]}>{after[key]}'
                                   for axis, key in enumerate(('first_bits', 'second_bits')) if before[key] != after[key]]
                        reason += '_geometry_' + ','.join(changed)
            raise Refused(reason)
        lines += list(second[1]) + [f'END complete=1 stable_samples=2 reads={reads} bytes={bytes_read} actor_semantics_proven=0']
    except Refused as error:
        lines += [f'END complete=0 reason={error} reads={reads} bytes={bytes_read}']
    finally:
        k.CloseHandle(process)
    REPORT.write_text('\n'.join(lines) + '\n', encoding='utf-8')
    # Keep approval-run stdout compact; the full metadata stays in the new report.
    print('\n'.join(line for line in lines if line.startswith(('TT_', 'SCOPE ', 'SUMMARY ', 'END '))))
    return 0 if lines[-1].startswith('END complete=1') else 2


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (Refused, OSError):
        print('TT_LAYOUT_TREE END complete=0 reason=preflight_or_os_failure text_reads=0 native_calls=0 writes=0')
        raise SystemExit(2)

"""Two bounded visibility-identity snapshots of one exact retained tooltip tree.

Exact session/Core/EXE pins; QUERY_INFORMATION|VM_READ only. Collect only
the owned tree, its flags/edges and event-filter identities. Common visibility
metadata covers listener callable identities, optional renderer VT/VT50,
signed canvas indices and the context canvas pointer, without its table.
No layout floats/counters/modes/query slots, TEXT/name/model/private payload,
getters, native calls, input or process writes. This is an identity inventory,
not a no-change geometry proof or proof of native visibility-call effects.
Only the existing root attachment check reads an external parent's metadata.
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
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-visibility-53916-20261008.txt'
NODE_LIMIT, DEPTH_LIMIT, CHILD_LIMIT, EVENT_LIMIT = 256, 32, 256, 64
READ_LIMIT, BYTE_LIMIT, SECONDS_LIMIT = 15000, 256 * 1024, 10
TEXT_VT, LAYOUT_VTS = 0x630BC60, (0x630F7E0, 0x630FE00)
# Diagnostic field IDs, never opaque values:
# node 1/2/3/4 = VT/context/parent/flags; edge 5/6/7 = array/capacity/count.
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
    lines = [f'TT_VISIBILITY pid={PID} creation={CREATION} core_sha256={CORE_HASH} text_reads=0 native_calls=0 writes=0',
             f'SCOPE purpose=visibility_identity node_limit={NODE_LIMIT} depth_limit={DEPTH_LIMIT} read_limit={READ_LIMIT} byte_limit={BYTE_LIMIT} seconds_limit={SECONDS_LIMIT} owned_tree_only=1 model_payloads=0 event_payloads=0 visibility_listener_identities=1 renderer_identities=1 canvas_indices=1 canvas_table_reads=0 layout_payload_reads=0 geometry_proof=0 after_actor=1 actor_snapshot=0']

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
            # sample. No external parent payload or canvas table is read.
            return definition, supply, parent, head, members_raw

        def node_identity(widget):
            return q(widget), q(widget + 0xE0), q(widget + 0xF0), u(widget + 0xD8)

        def same_node(expected, actual, label, index, widget):
            changed = [str(i + 1) for i, (a, b) in enumerate(zip(expected, actual)) if a != b]
            require(expected == actual, f'{label}_node_{index}_at_{widget:x}_ids_{",".join(changed)}')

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
            text_count = layouts = nested_layout_parents = non_uber_layout_parents = d9bit2_nodes = 0
            renderer_types, renderer_routes, callback_types, callback_routes = set(), set(), set(), set()
            null_renderers = visibility_listeners = null_visibility_callbacks = 0
            for index, (widget, depth, identity, head, members, members_raw) in enumerate(ordered):
                same_node(identity, node_identity(widget), 'selected_node_changed', index, widget)
                active += event_metadata(out, str(index), widget + 0x138, own)
                vt, _, parent, node_flags = identity
                visibility = visibility_fields(widget)
                listener_head, callables, renderer, renderer_vt, renderer_function, canvas_index = visibility
                out.append(f'VISIBILITY node={index} listener_array={listener_head[0]:x} listener_capacity={listener_head[1]} listener_count={listener_head[2]} renderer={renderer:x} renderer_vt={renderer_vt:x} renderer_vt_rva={rva(renderer_vt):x} renderer_virtual50={renderer_function:x} renderer_virtual50_rva={rva(renderer_function):x} canvas_index244_signed={canvas_index} flagD9bit2={int(bool(node_flags & 0x200))}')
                d9bit2_nodes += int(bool(node_flags & 0x200))
                null_renderers += int(not renderer)
                if renderer:
                    renderer_types.add(renderer_vt)
                    renderer_routes.add((renderer_vt, renderer_function))
                visibility_listeners += len(callables)
                for record, (callback, callback_vt, function) in enumerate(callables):
                    out.append(f'VISIBILITY_LISTENER node={index} index={record} callback={callback:x} vt={callback_vt:x} vt_rva={rva(callback_vt):x} virtual10={function:x} virtual10_rva={rva(function):x}')
                    null_visibility_callbacks += int(not callback)
                    if callback:
                        callback_types.add(callback_vt)
                        callback_routes.add((callback_vt, function))
                same_visibility(visibility, visibility_fields(widget), index, widget)
                if vt == base + TEXT_VT:
                    text_count += 1
                if vt - base in LAYOUT_VTS:
                    layouts += 1
                    require(parent in own, f'layout_parent_outside_root_node_{index}_at_{widget:x}')
                    parent_node = ordered[own[parent]]
                    parent_identity = parent_node[2]
                    nested = parent_identity[0] - base in LAYOUT_VTS
                    nested_layout_parents += int(nested)
                    non_uber_layout_parents += int(parent_identity[0] != base + 0x6315CE8)
                    out.append(f'LAYOUT_CLASS node={index} parent_node={own[parent]} parent_vt_rva={rva(parent_identity[0]):x} parent_is_layout={int(nested)} layout_payload_reads=0')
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
            for renderer_vt, function in sorted(renderer_routes):
                out.append(f'RENDERER_ROUTE vt={renderer_vt:x} vt_rva={rva(renderer_vt):x} virtual50={function:x} virtual50_rva={rva(function):x}')
            for callback_vt, function in sorted(callback_routes):
                out.append(f'VISIBILITY_ROUTE vt={callback_vt:x} vt_rva={rva(callback_vt):x} virtual10={function:x} virtual10_rva={rva(function):x}')
            out.append(f'SUMMARY nodes={len(ordered)} text_classes={text_count} layouts={layouts} active_filters={active} nested_layout_parents={nested_layout_parents} non_uber_layout_parents={non_uber_layout_parents} unique_renderer_vt={len(renderer_types)} unique_renderer_vt50={len(renderer_routes)} null_renderers={null_renderers} visibility_listeners={visibility_listeners} null_visibility_callbacks={null_visibility_callbacks} unique_callback_vt={len(callback_types)} unique_callback_vt10={len(callback_routes)} anyD9bit2={int(bool(d9bit2_nodes))} D9bit2_nodes={d9bit2_nodes} native_semantics_proven=0 geometry_proof=0')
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
        print('TT_VISIBILITY END complete=0 reason=preflight_or_os_failure text_reads=0 native_calls=0 writes=0')
        raise SystemExit(2)

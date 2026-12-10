"""Two bounded target-metadata snapshots of one exact retained tooltip tree.

Exact session/Core/EXE pins; QUERY_INFORMATION|VM_READ only. Read detailed
targets for just two proved visibility-listener wrappers. A member receiver
is never dereferenced; membership is tested in the already collected own map.
For 6318670/E75C60, owner+A00 is read only for an owner in that own map; an
optional object contributes only VT and signed guard A0, never field200.
Context C8 and signed widget244 are metadata only. Canvas records are omitted:
array88/stride70 is proved, capacity90/count94 header remains unconfirmed.
No layout, renderer, event arguments, TEXT/name/model/private payload, getters,
native calls, input or process writes. This is an after-actor identity inventory.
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
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-visibility-targets-53916-20261008.txt'
NODE_LIMIT, DEPTH_LIMIT, CHILD_LIMIT, EXPECTED_NODES = 256, 32, 256, 191
READ_LIMIT, BYTE_LIMIT, SECONDS_LIMIT = 15000, 256 * 1024, 10
TEXT_VT = 0x630BC60
MEMBER_VT, MEMBER_INVOKE = 0x657E2B0, 0x963160
NOTIFY_VT, NOTIFY_INVOKE = 0x6318670, 0xE75C60
# Diagnostic field IDs, never opaque values:
# node 1/2/3/4 = VT/context/parent/flags; edge 5/6/7 = array/capacity/count.
# listener 40/41/42/43 = array/capacity/count/raw header; 44 = target list.
# canvas 48 = signed widget index. No canvas table or record reads.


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
    lines = [f'TT_VISIBILITY_TARGETS pid={PID} creation={CREATION} core_sha256={CORE_HASH} text_reads=0 native_calls=0 writes=0',
             f'SCOPE purpose=visibility_target_metadata node_limit={NODE_LIMIT} expected_nodes={EXPECTED_NODES} depth_limit={DEPTH_LIMIT} read_limit={READ_LIMIT} byte_limit={BYTE_LIMIT} seconds_limit={SECONDS_LIMIT} owned_tree_only=1 model_payloads=0 event_payloads=0 known_target_wrappers=2 receiver_dereferences=0 object_reads=VT_and_guardA0_only object200_reads=0 renderer_reads=0 canvas_indices=1 canvas_table_reads=0 canvas_skip_reason=header_contract_unconfirmed layout_payload_reads=0 geometry_proof=0 after_actor=1 actor_snapshot=0']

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

    def integer(at):
        return struct.unpack('<i', read(at, 4))[0]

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

        def listener_fields(widget, own, ordered):
            listeners = header(widget + 0x30, 128, 0x48)
            callables = []
            for i in range(listeners[2]):
                callback = q(listeners[0] + i * 0x48 + 0x40)
                vt = q(callback) if callback else 0
                function = q(vt + 0x10) if callback else 0
                detail = ()
                if vt == base + MEMBER_VT and function == base + MEMBER_INVOKE:
                    target_function, adjustment, receiver = q(callback + 8), integer(callback + 0x10), q(callback + 0x18)
                    target = receiver + adjustment
                    target_in_range = 0x10000 <= target <= 0x7FFFFFFFFFFF
                    # No receiver/target dereference, even if its address is readable.
                    detail = ('member', target_function, adjustment, receiver, target,
                              int(target_in_range), int(receiver in own), int(target in own),
                              own.get(receiver, -1), own.get(target, -1))
                elif vt == base + NOTIFY_VT and function == base + NOTIFY_INVOKE:
                    owner = q(callback + 8)
                    owner_own = owner in own
                    obj = obj_vt = guard = 0
                    if owner_own:
                        owner_index = own[owner]
                        same_node(ordered[owner_index][2], node_identity(owner), 'listener_owner_before', owner_index, owner)
                        obj = q(owner + 0xA00)
                        if obj:
                            obj_vt, guard = q(obj), integer(obj + 0xA0)
                        require(obj == q(owner + 0xA00), 'listener_object_pointer_changed')
                        if obj:
                            require(obj_vt == q(obj) and guard == integer(obj + 0xA0), 'listener_object_metadata_changed')
                        same_node(ordered[owner_index][2], node_identity(owner), 'listener_owner_after', owner_index, owner)
                    detail = ('notify', owner, int(owner_own), own.get(owner, -1), obj, obj_vt,
                              guard, int(owner_own), int(owner_own and (not obj or guard == 2)))
                callables.append((callback, vt, function, detail))
            require(listeners[3] == read(widget + 0x30, 16), 'listener_header_changed')
            canvas_index = integer(widget + 0x244)
            return listeners, tuple(callables), canvas_index

        def same_listeners(expected, actual, index, widget):
            changed = [40 + i for i in range(4) if expected[0][i] != actual[0][i]]
            changed += [44] if expected[1] != actual[1] else []
            changed += [48] if expected[2] != actual[2] else []
            records = [str(i) for i, (a, b) in enumerate(zip(expected[1], actual[1])) if a != b]
            if len(expected[1]) != len(actual[1]):
                records.append(str(min(len(expected[1]), len(actual[1]))))
            reason = f'listener_target_metadata_changed_node_{index}_at_{widget:x}_ids_{",".join(map(str, changed))}'
            if records:
                reason += '_records_' + ','.join(records)
            require(expected == actual, reason)

        def sample():
            pinned = origin()
            out = [f'ROOT source={SOURCE:x} context={CONTEXT:x} definition={pinned[0]:x} prefab={ROOT:x} supply={pinned[1]:x} parent={pinned[2]:x} reciprocal=1']
            context_canvas = q(CONTEXT + 0xC8)
            out.append(f'CANVAS_CONTEXT context={CONTEXT:x} canvas_pointer={context_canvas:x} table_reads=0 record_reads=0 skip_reason=header_contract_unconfirmed')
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
            require(len(ordered) == EXPECTED_NODES, 'owned_node_count_changed')
            out.append(f'TREE_END nodes={len(ordered)} complete_owned_tree=1')
            callback_routes, canvas_indices = set(), set()
            visibility_listeners = null_callbacks = member_wrappers = notify_wrappers = unknown_wrappers = 0
            member_target_own = notify_owner_own = notify_no_op = 0
            for index, (widget, depth, identity, head, members, members_raw) in enumerate(ordered):
                same_node(identity, node_identity(widget), 'selected_node_changed', index, widget)
                visibility = listener_fields(widget, own, ordered)
                listener_head, callables, canvas_index = visibility
                out.append(f'LISTENER_HEADER node={index} array={listener_head[0]:x} capacity={listener_head[1]} count={listener_head[2]} canvas_index244_signed={canvas_index}')
                canvas_indices.add(canvas_index)
                visibility_listeners += len(callables)
                for record, (callback, callback_vt, function, detail) in enumerate(callables):
                    out.append(f'VISIBILITY_LISTENER node={index} index={record} callback={callback:x} vt={callback_vt:x} vt_rva={rva(callback_vt):x} virtual10={function:x} virtual10_rva={rva(function):x}')
                    null_callbacks += int(not callback)
                    if callback:
                        callback_routes.add((callback_vt, function))
                    if detail and detail[0] == 'member':
                        _, target_fn, adjustment, receiver, target, in_range, receiver_own, target_own, receiver_node, target_node = detail
                        member_wrappers += 1
                        member_target_own += target_own
                        out.append(f'MEMBER_TARGET node={index} index={record} stored_function={target_fn:x} stored_function_rva={rva(target_fn):x} adjustment_signed={adjustment} receiver={receiver:x} receiver_is_own={receiver_own} receiver_node={receiver_node} target={target:x} target_in_range={in_range} target_is_own={target_own} target_node={target_node} receiver_dereferences=0')
                    elif detail and detail[0] == 'notify':
                        _, owner, owner_own, owner_node, obj, obj_vt, guard, checked, no_op = detail
                        notify_wrappers += 1
                        notify_owner_own += owner_own
                        notify_no_op += no_op
                        out.append(f'NOTIFY_TARGET node={index} index={record} owner={owner:x} owner_is_own={owner_own} owner_node={owner_node} ownerA00_read={checked} object_pointer={obj:x} object_vt={obj_vt:x} object_vt_rva={rva(obj_vt):x} guardA0_signed={guard} guard_checked={int(bool(checked and obj))} no_op_known={checked} no_op={no_op} object200_reads=0')
                    elif callback:
                        unknown_wrappers += 1
                        out.append(f'UNKNOWN_TARGET node={index} index={record} detail_reads=0')
                same_listeners(visibility, listener_fields(widget, own, ordered), index, widget)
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
            for callback_vt, function in sorted(callback_routes):
                out.append(f'VISIBILITY_ROUTE vt={callback_vt:x} vt_rva={rva(callback_vt):x} virtual10={function:x} virtual10_rva={rva(function):x}')
            out.append(f'SUMMARY nodes={len(ordered)} visibility_listeners={visibility_listeners} null_callbacks={null_callbacks} unique_callback_routes={len(callback_routes)} member_wrappers={member_wrappers} member_target_own={member_target_own} notify_wrappers={notify_wrappers} notify_owner_own={notify_owner_own} notify_no_op={notify_no_op} unknown_wrappers={unknown_wrappers} unique_signed_canvas_indices={len(canvas_indices)} canvas_table_reads=0 native_semantics_proven=0 geometry_proof=0')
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
        print('TT_VISIBILITY_TARGETS END complete=0 reason=preflight_or_os_failure text_reads=0 native_calls=0 writes=0')
        raise SystemExit(2)

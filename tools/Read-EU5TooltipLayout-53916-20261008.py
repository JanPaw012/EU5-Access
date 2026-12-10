"""Two bounded layout-metadata snapshots of one owned root and its DFS prefix.

Exact session/Core/EXE pins; QUERY_INFORMATION|VM_READ only. At most 8 DFS
nodes and 2 TEXT. No text/name/model payload, getters, native calls, input,
process writes or complete tooltip-tree walk. All sampled nodes include event
filter and virtual-slot metadata. Only two exact Layout VTs expose their
layout flags/counter, raw geometry float bits (including parent size), and
listener header/callable identities. Stored function
is read only for the two previously reviewed member-wrapper ABIs; no receiver
or opaque arguments are read. Reports contain metadata only.
"""
import ctypes as c
from ctypes import wintypes as w
import hashlib
import pathlib
import struct
import time

PID, CREATION = 53916, 134359532571822597
SOURCE, CONTEXT = 0x5486DAF3600, 0x548D4510000
EXE = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
CORE = EXE.parent / 'EU5AccessCore.dll'
GAME_HASH = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
CORE_HASH = '3C1AB936625EF8D7F735B9ED49A98A2F207D8E360673C985151F5457FA72C197'
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-layout-53916-20261008.txt'
NODE_LIMIT, TEXT_LIMIT, DEPTH_LIMIT = 8, 2, 32
LAYOUT_VTABLES = (0x630F7E0, 0x630FE00)
MEMBER_WRAPPERS = {0x65830C0: 0xC54440, 0x65793B0: 0xE75D30}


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
    lines = [f'TT_LAYOUT pid={PID} creation={CREATION} core_sha256={CORE_HASH} text_reads=0 native_calls=0 writes=0',
             f'SCOPE root_and_dfs_prefix=1 node_limit={NODE_LIMIT} text_limit={TEXT_LIMIT} filter_depth_limit={DEPTH_LIMIT} full_tree=0 opaque_payload_dereference=0 after_actor=1 actor_snapshot=0']

    def budget():
        require(reads <= 8000 and bytes_read <= 128 * 1024 and time.monotonic() - started < 10, 'budget')

    def read(at, size):
        nonlocal reads, bytes_read
        require(0 < size <= 4096 and 0x10000 <= at <= 0x7FFFFFFFFFFF - size, 'read_range')
        require(reads < 8000 and bytes_read + size <= 128 * 1024, 'budget')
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

    def signed(at):
        return struct.unpack('<i', read(at, 4))[0]

    def byte(at):
        return read(at, 1)[0]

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

    def vector(at, limit, stride, maximum=4096):
        header = read(at, 16)
        array, capacity, count = struct.unpack('<QII', header)
        require(count <= limit and count <= capacity <= maximum and
                (not count or 0x10000 <= array <= 0x7FFFFFFFFFFF - count * stride), 'vector')
        require(header == read(at, 16), 'header_changed')
        return array, capacity, count

    def child_vector(widget):
        head = vector(widget + 0xF8, 256, 8)
        entries = struct.unpack('<' + 'Q' * head[2], read(head[0], head[2] * 8)) if head[2] else ()
        require(head == vector(widget + 0xF8, 256, 8), 'children_changed')
        return head, entries

    try:
        session()
        modules_before = module_bases()
        base, core_base = modules_before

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

        def idle(out, label, widget, supply):
            out.append(f'IDLE scope={label} processing100={byte(supply + 0x100)} enabled101={byte(supply + 0x101)} added6C={u(supply + 0x6C)} removed84={u(supply + 0x84)} pending274={u(widget + 0x274)}')

        def model_action_metadata(out, root, supply):
            extra, menu = u(base + 0x8415C18), u(base + 0x8415A24)
            out.append(f'MODEL_IDS extra={extra} menu={menu}')
            models = vector(supply + 0x90, 128, 64, 1024)
            out.append(f'MODEL_HEADER array={models[0]:x} capacity={models[1]} count={models[2]}')
            for i in range(models[2]):
                at = models[0] + i * 64
                type_id = u(at + 0x38)
                if type_id in (extra, menu):
                    pointer = q(at)
                    out.append(f'MODEL index={i} type={type_id} tag={byte(at + 0x30)} final={byte(at + 0x3C)} pointer_identity={pointer:x} pointer_zero={int(pointer == 0)}')
            require(models == vector(supply + 0x90, 128, 64, 1024), 'models_changed')
            table, used, mask, probe = q(root + 0x1B0), u(root + 0x1B8), u(root + 0x1BC), byte(root + 0x1C0)
            out.append(f'ANY_HEADER table={table:x} used={used} mask={mask} probe={probe}')
            actions = 0
            if table:
                require(mask < 1024 and not ((mask + 1) & mask) and used <= mask + 1 and probe <= 128 and mask + 1 + probe <= 1024, 'any_header')
                for i in range(mask + 1 + probe):
                    at = table + i * 0x30
                    occupied = byte(at + 4)
                    if occupied and occupied != 255 and q(at + 8) & ~1 == base + 0x75ED660:
                        actions += 1
            else:
                require(not (used or mask or probe), 'empty_any_header')
            out.append(f'ACTION_COUNT count={actions}')
            require((table, used, mask, probe) == (q(root + 0x1B0), u(root + 0x1B8), u(root + 0x1BC), byte(root + 0x1C0)), 'any_changed')
            require((extra, menu) == (u(base + 0x8415C18), u(base + 0x8415A24)), 'model_ids_changed')

        def filter_members(out, label, index, callback, emitting_widget, root):
            flags, parent, context = byte(callback + 0x2F9), q(callback + 0xF0), q(callback + 0xE0)
            out.append(f'FILTER_GEOMETRY scope={label} index={index} flags2F9={flags:x} flags2F9_mask1={int(bool(flags & 1))} parent={parent:x} context_identity={context:x} context_match={int(context == CONTEXT)} parent_is_emitter={int(parent == emitting_widget)} event5_noop_metadata={int(bool(flags & 1) or parent == emitting_widget)} event8_noop_flag_metadata={int(bool(flags & 1))}')
            seen, current = set(), callback
            for depth in range(DEPTH_LIMIT):
                require(current not in seen, 'filter_parent_cycle')
                seen.add(current)
                own_context, own_parent = q(current + 0xE0), q(current + 0xF0)
                out.append(f'FILTER_MEMBER scope={label} index={index} depth={depth} at={current:x} vt={q(current):x} context_identity={own_context:x} context_match={int(own_context == CONTEXT)} parent={own_parent:x} is_root={int(current == root)}')
                if own_context != CONTEXT or (not own_parent and current != root):
                    out.append(f'FILTER_MEMBER_END scope={label} index={index} reaches_root=0 depth={depth}')
                    return
                if current == root:
                    out.append(f'FILTER_MEMBER_END scope={label} index={index} reaches_root=1 depth={depth}')
                    return
                require(q(own_parent + 0xE0) == CONTEXT, 'filter_parent_context')
                _, members = child_vector(own_parent)
                matches = sum(child == current for child in members)
                out.append(f'FILTER_PARENT scope={label} index={index} depth={depth} reciprocal={matches}')
                if matches != 1:
                    out.append(f'FILTER_MEMBER_END scope={label} index={index} reaches_root=0 depth={depth}')
                    return
                current = own_parent
            raise Refused('filter_parent_limit')

        def event_metadata(out, label, widget, root, text_nodes):
            for scope, header in (('context', CONTEXT + 0x290), ('widget', widget + 0x138)):
                events = vector(header, 64, 0x18)
                out.append(f'EVENT_HEADER node={label} scope={scope} array={events[0]:x} capacity={events[1]} count={events[2]}')
                for i in range(events[2]):
                    at = events[0] + i * 0x18
                    muted = byte(at + 0x10)
                    if muted:
                        out.append(f'EVENT node={label} scope={scope} index={i} muted={muted}')
                        continue
                    callback = q(at)
                    vt = q(callback)
                    function = q(vt + 8)
                    out.append(f'EVENT node={label} scope={scope} index={i} muted=0 callback={callback:x} vt={vt:x} vt_rva={rva(vt):x} function={function:x} function_rva={rva(function):x} helper_no_widget_fields={int(vt == base + 0x6563ED0)}')
                    if vt == base + 0x6563ED0:
                        # These are named helper slots, not Widget fields.
                        # Inspect only each pointer and its first VT QWORD.
                        for offset in (0x18, 0x20):
                            virtual_function = q(vt + offset)
                            target = q(callback + offset)
                            target_vt = q(target) if target else 0
                            out.append(f'HELPER_SLOT node={label} scope={scope} index={i} offset={offset:x} virtual_function={virtual_function:x} virtual_function_rva={rva(virtual_function):x} pointer_identity={target:x} pointer_zero={int(not target)} vt_identity={target_vt:x} vt_rva={rva(target_vt):x} equals_emitting_widget={int(target == widget)} matches_sampled_text={int(target in text_nodes)}')
                    if scope == 'widget' and function == base + 0x3286BF0:
                        filter_members(out, label, i, callback, widget, root)
                require(events == vector(header, 64, 0x18), 'events_changed')
            vt = q(widget)
            for offset in (0x28, 0x30, 0x40, 0x68, 0xE8, 0x248):
                function = q(vt + offset)
                out.append(f'VIRTUAL node={label} slot={offset:x} function={function:x} function_rva={rva(function):x}')
            require(vt == q(widget), 'virtual_owner_changed')

        def layout_metadata(out, label, widget, vt, expected_parent):
            if vt - base not in LAYOUT_VTABLES:
                return
            flags2f0, counter2f4, flags2f8, flags2f9 = byte(widget + 0x2F0), signed(widget + 0x2F4), byte(widget + 0x2F8), byte(widget + 0x2F9)
            out.append(f'LAYOUT node={label} vt_rva={rva(vt):x} byte2F0={flags2f0:x} counter2F4_signed={counter2f4} byte2F8={flags2f8:x} byte2F9={flags2f9:x}')
            # Geometry only: report IEEE754 storage bits without interpreting
            # values or calling clamp/layout getters. Each pair is two DWORDs.
            geometry_offsets = (0x130, 0x134, 0x170, 0x174, 0x178, 0x17C,
                                0x180, 0x184, 0x300, 0x304, 0x308, 0x30C)
            geometry = tuple(u(widget + offset) for offset in geometry_offsets)
            direction = u(widget + 0x314)
            out.append(f'LAYOUT_DIRECTION node={label} direction314={direction:x}')
            require(expected_parent and q(widget + 0xF0) == expected_parent and
                    q(expected_parent + 0xE0) == CONTEXT, 'layout_parent_identity')
            parent_geometry = (u(expected_parent + 0x130), u(expected_parent + 0x134))
            fields = ' '.join(f'float{offset:X}_bits={bits:08x}' for offset, bits in zip(geometry_offsets, geometry))
            out.append(f'LAYOUT_GEOMETRY node={label} {fields}')
            out.append(f'LAYOUT_PARENT_GEOMETRY node={label} parent={expected_parent:x} float130_bits={parent_geometry[0]:08x} float134_bits={parent_geometry[1]:08x}')
            listeners = vector(widget + 0x2D0, 128, 0x48)
            out.append(f'LAYOUT_LISTENER_HEADER node={label} array={listeners[0]:x} capacity={listeners[1]} count={listeners[2]} stride=48')
            for i in range(listeners[2]):
                field = listeners[0] + i * 0x48 + 0x40
                callback = q(field)
                callback_vt = q(callback) if callback else 0
                invoke = q(callback_vt + 0x10) if callback_vt else 0
                expected = MEMBER_WRAPPERS.get(callback_vt - base)
                stored_function = 0
                if expected is not None:
                    require(invoke == base + expected, 'layout_member_wrapper_changed')
                    stored_function = q(callback + 8)
                out.append(f'LAYOUT_LISTENER node={label} index={i} callback={callback:x} callback_zero={int(not callback)} vt={callback_vt:x} vt_rva={rva(callback_vt):x} invoke={invoke:x} invoke_rva={rva(invoke):x} stored_function_sampled={int(expected is not None)} stored_function={stored_function:x} stored_function_rva={rva(stored_function):x}')
                require(callback == q(field), 'layout_listener_changed')
                if callback:
                    require(callback_vt == q(callback) and invoke == q(callback_vt + 0x10), 'layout_callable_changed')
                if expected is not None:
                    require(stored_function == q(callback + 8), 'layout_stored_function_changed')
            require(listeners == vector(widget + 0x2D0, 128, 0x48), 'layout_listeners_changed')
            require((flags2f0, counter2f4, flags2f8, flags2f9) ==
                    (byte(widget + 0x2F0), signed(widget + 0x2F4), byte(widget + 0x2F8), byte(widget + 0x2F9)) and
                    vt == q(widget), 'layout_state_changed')
            require(geometry == tuple(u(widget + offset) for offset in geometry_offsets) and
                    direction == u(widget + 0x314) and
                    q(widget + 0xF0) == expected_parent and q(expected_parent + 0xE0) == CONTEXT and
                    parent_geometry == (u(expected_parent + 0x130), u(expected_parent + 0x134)),
                    'layout_geometry_changed')

        def sample():
            out = []
            origin = identity()
            definition, root, supply = origin
            parent = q(root + 0xF0)
            require(parent and q(parent + 0xE0) == CONTEXT, 'root_parent')
            _, parent_children = child_vector(parent)
            require(sum(child == root for child in parent_children) == 1, 'root_reciprocal')
            out.append(f'ROOT source={SOURCE:x} context={CONTEXT:x} definition={definition:x} prefab={root:x} parent={parent:x} parent_flagsD8={u(parent + 0xD8):x} supply={supply:x} flagsD8={u(root + 0xD8):x} index244_signed={signed(root + 0x244)} contextC8_identity={q(CONTEXT + 0xC8):x} reciprocal=1 candidates={u(CONTEXT + 0x1CC)}')
            idle(out, 'root', root, supply)
            model_action_metadata(out, root, supply)
            pending, seen, text_count, selected_texts, selected_nodes = [(root, parent, 0)], set(), 0, [], []
            while pending and len(seen) < NODE_LIMIT and text_count < TEXT_LIMIT:
                at, expected_parent, depth = pending.pop()
                require(depth <= DEPTH_LIMIT and at not in seen, 'dfs_depth_or_cycle')
                seen.add(at)
                vt, context, actual_parent = q(at), q(at + 0xE0), q(at + 0xF0)
                require(context == CONTEXT and actual_parent == expected_parent, 'node_identity')
                head, children = child_vector(at)
                label = str(len(seen) - 1)
                out.append(f'NODE index={label} depth={depth} at={at:x} vt={vt:x} vt_rva={rva(vt):x} flagsD8={u(at + 0xD8):x} parent={actual_parent:x} children_array={head[0]:x} capacity={head[1]} count={head[2]}')
                selected_nodes.append((label, at, vt, expected_parent, head))
                if at != root:
                    _, siblings = child_vector(expected_parent)
                    require(sum(child == at for child in siblings) == 1, 'node_reciprocal')
                if vt == base + 0x630BC60:
                    text_count += 1
                    own_supply = q(at + 0xE8)
                    require(bool(own_supply), 'text_supply')
                    virtual_e8 = q(vt + 0xE8)
                    out.append(f'TEXT index={label} flags410={byte(at + 0x410):x} flagsD9={byte(at + 0xD9):x} size_mode152={byte(at + 0x152)} validator408_identity={q(at + 0x408):x} leaf={int(not head[2])} supply={own_supply:x} virtualE8={virtual_e8:x} virtualE8_rva={rva(virtual_e8):x}')
                    renderer = q(at + 0xD0)
                    renderer_vt = q(renderer) if renderer else 0
                    renderer_owner, renderer_3a0 = 0, -1
                    if renderer:
                        require(renderer_vt in (base + 0x65818B0, base + 0x6582F60), 'renderer_identity')
                        renderer_owner = q(renderer + 0x18)
                        renderer_3a0 = byte(renderer + 0x3A0)
                    out.append(f'TEXT_RENDERER index={label} pointer_identity={renderer:x} vt_identity={renderer_vt:x} vt_rva={rva(renderer_vt):x} backref18_identity={renderer_owner:x} backref_matches_text={int(renderer_owner == at)} byte3A0={renderer_3a0}')
                    idle(out, label, at, own_supply)
                    selected_texts.append((label, at))
                require(head == vector(at + 0xF8, 256, 8) and q(at + 0xE0) == CONTEXT and q(at + 0xF0) == expected_parent and q(at) == vt, 'node_changed')
                pending.extend((child, at, depth + 1) for child in reversed(children))
            out.append(f'DFS_END nodes={len(seen)} text={text_count} remaining={int(bool(pending))} full_tree_claim=0')
            text_nodes = {at for _, at in selected_texts}
            for label, widget, vt, expected_parent, head in selected_nodes:
                event_metadata(out, label, widget, root, text_nodes)
                layout_metadata(out, label, widget, vt, expected_parent)
                require(q(widget) == vt and q(widget + 0xE0) == CONTEXT and
                        q(widget + 0xF0) == expected_parent and
                        head == vector(widget + 0xF8, 256, 8), 'metadata_node_changed')
            require(origin == identity(), 'binding_changed')
            return out

        first, second = sample(), sample()
        require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_changed')
        session()
        require(modules_before == module_bases(), 'modules_changed')
        budget()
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
        print('TT_LAYOUT END complete=0 reason=preflight_or_os_failure text_reads=0 native_calls=0 writes=0')
        raise SystemExit(2)

"""Read only the known two TEXT ancestry and native model38 resolve metadata.

No whole-tree walk, TEXT, literal, debug string or model value reads. The only
variant payload read is a tag1 borrowed widget pointer, compared with the target
TEXT and never logged. No native calls, input or writes to the game.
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
TARGETS = ((0x5A98A3BAE00, 0x5A98AE78C00), (0x5A98A3BBA00, 0x5A98AE78D40))
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-resolve-15228-20261008.txt'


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
    lines = [f'TT_RESOLVE pid={PID} creation={CREATION} game_sha256={GAME_HASH} core_sha256={CORE_HASH} text_reads=0 model_values=0 borrowed_pointer_identity_only=1 game_calls=0 writes=0',
             'SCOPE exact_TEXT=2 whole_tree_walk=0 ancestry_limit=64 resolve_limit=64 model_limit=128']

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

        def shape(at):
            def once():
                vt, context, supply, parent = q(at), q(at + 0xE0), q(at + 0xE8), q(at + 0xF0)
                require(base <= vt < base + 0x9000000 and context == CONTEXT, 'widget_identity')
                redirect = q(supply + 0xF8) if supply else 0
                return at, vt, context, supply, parent, redirect, u(at + 0xD8)
            first = once()
            require(first == once(), 'widget_changed')
            return first

        def reciprocal(child, parent):
            require(parent and q(parent + 0xE0) == CONTEXT, 'parent_identity')
            head = vector(parent + 0xF8, 256, 8, 4096)
            children = tuple(q(head[0] + i * 8) for i in range(head[2]))
            require(children.count(child) == 1 and len(set(children)) == len(children), 'reciprocal')
            require(head == vector(parent + 0xF8, 256, 8, 4096) and
                    children == tuple(q(head[0] + i * 8) for i in range(head[2])), 'children_changed')
            return head, children

        def identity():
            require(q(SOURCE) == base + 0x630BC60 and q(SOURCE + 0xE0) == CONTEXT, 'source_identity')
            definition = q(SOURCE + 0x1D8)
            require(bool(definition), 'definition_missing')
            root = q(definition + 0x58)
            require(bool(root), 'cache_missing')
            root_shape = shape(root)
            require(root_shape[3] and root_shape[5] == SOURCE and (root_shape[6] & 0x18) == 0x18, 'root_binding')
            require(vector(CONTEXT + 0x1C0, 16, 32)[2] == 0, 'native_candidates')
            return definition, root, root_shape, reciprocal(root, root_shape[4])

        def models(widget, supply, target):
            if not supply:
                return None, (), ()
            def once():
                head = vector(supply + 0x90, 128, 0x40, 1024)
                ids = tuple(u(head[0] + i * 0x40 + 0x38) for i in range(head[2]))
                matches = []
                for i, type_id in enumerate(ids):
                    if type_id != 38:
                        continue
                    record = head[0] + i * 0x40
                    tag, final = read(record + 0x30, 1)[0], read(record + 0x3C, 1)[0]
                    pointer = q(record) if tag == 1 else None
                    matches.append((i, record, tag, final, pointer, pointer == target))
                require(head == vector(supply + 0x90, 128, 0x40, 1024) and
                        ids == tuple(u(head[0] + i * 0x40 + 0x38) for i in range(head[2])), 'model_header_changed')
                return head, ids, tuple(matches)
            first = once()
            require(first == once() and q(widget + 0xE8) == supply, 'model_changed')
            return first

        def sample():
            origin, result, output = identity(), [], []
            root = origin[1]
            for target_index, (target, supply) in enumerate(TARGETS):
                initial = shape(target)
                require(initial[1] == base + 0x630BC60 and initial[3] == supply, 'target_identity')
                def leaf_metadata():
                    head = vector(target + 0xF8, 256, 8, 4096)
                    children = tuple(q(head[0] + i * 8) for i in range(head[2]))
                    require(head == vector(target + 0xF8, 256, 8, 4096), 'leaf_header_changed')
                    return (struct.unpack('<i', read(target + 0x244, 4))[0],
                            q(CONTEXT + 0xC8), head, children, u(initial[4] + 0xD8))
                leaf = leaf_metadata()
                require(leaf == leaf_metadata(), 'leaf_changed')
                ancestry, seen, at = [], set(), target
                while True:
                    require(len(ancestry) < 64 and at not in seen, 'ancestry_limit_or_cycle')
                    seen.add(at)
                    item = shape(at)
                    link = reciprocal(at, item[4])
                    ancestry.append((item, link))
                    if at == root:
                        break
                    at = item[4]
                local = models(target, supply, target)
                require(len(local[2]) == 1, 'local_model38_not_unique')
                chain, seen = [], {target}
                resolution = 'local_final' if local[2][0][3] else 'local_retained'
                at = 0 if resolution == 'local_final' else (initial[5] or initial[4])
                edge = 'sourceF8' if initial[5] else 'parent'
                while at:
                    require(len(chain) < 64 and at not in seen, 'resolve_limit_or_cycle')
                    seen.add(at)
                    item = shape(at)
                    selected = models(at, item[3], target)
                    link = reciprocal(chain[-1][0][0] if chain else target, at) if edge == 'parent' else None
                    chain.append((item, selected, edge, link))
                    # The native resolver considers the first matching ID. We
                    # record all matches so duplicates remain visible/refusable.
                    if selected[2] and selected[2][0][3]:
                        resolution = 'ancestor_final'
                        break
                    at, edge = (item[5], 'sourceF8') if item[5] else (item[4], 'parent')
                require(initial == shape(target) and leaf == leaf_metadata(), 'target_changed')
                result.append((target, initial, leaf, tuple(ancestry), local, tuple(chain), resolution))
                output.append(f'TARGET index={target_index} widget={target:x} ancestry_nodes={len(ancestry)} resolve_nodes={len(chain)} resolution={resolution}')
                output.append(f'LEAF target={target_index} canvas_index244={leaf[0]} contextC8={leaf[1]:x} context_canvas_empty={int(not leaf[1])} children={leaf[2][2]} parent_hidden8={int(bool(leaf[4] & 8))}')
                rows = [(initial, local, 'initial')] + [(item, selected, edge) for item, selected, edge, _ in chain]
                for index, (item, selected, edge) in enumerate(rows):
                    _, vt, _, node_supply, parent, redirect, flags = item
                    head, _, matches = selected
                    output.append(f'RESOLVE target={target_index} index={index} widget={item[0]:x} vt_rva={vt-base:x} supply={node_supply:x} parent={parent:x} sourceF8={redirect:x} flags={flags:x} via={edge} model38_matches={len(matches)} model_count={head[2] if head else 0}')
                    for slot, record, tag, final, pointer, self_match in matches:
                        output.append(f'MODEL38 target={target_index} resolve_index={index} slot={slot} record={record:x} tag={tag} final={final} borrowed_pointer_read={int(pointer is not None)} target_self_match={int(self_match)}')
            require(origin == identity(), 'cache_changed')
            return origin, tuple(result), tuple(output)

        first, second = sample(), sample()
        session()
        require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_changed')
        require(first == second, 'metadata_changed')
        lines += list(second[-1]) + [f'END complete=1 stable_samples=2 reads={reads} bytes={bytes_read} native_resolution_executed=0']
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
        print('TT_RESOLVE END complete=0 reason=preflight_or_os_failure text_reads=0 model_values=0 writes=0 game_calls=0')
        raise SystemExit(2)

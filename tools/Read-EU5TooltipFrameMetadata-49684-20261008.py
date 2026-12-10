"""One exact-session, bounded, read-only inventory of native frame lists.

QUERY_INFORMATION|VM_READ only. No invocation, registration, text/model payload,
input, target write or process suspension. This is not a completion witness.
"""
import ctypes as c
from ctypes import wintypes as w
import hashlib
import pathlib
import struct
import time

PID, CREATION = 49684, 134359596515819373
SOURCE, CONTEXT = 0x57E2C1F3600, 0x57D7A9CBD00
EXE = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
CORE = EXE.parent / 'EU5AccessCore.dll'
GAME_HASH = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
CORE_HASH = '27DF068D286F0599DBC69F23152105621811B70B688BE41F0C7FED843D47E8C2'
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-frame-metadata-49684-20261008.txt'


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
    require(c.sizeof(c.c_void_p) == 8, 'not_x64')
    require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_hash')
    k, ps = c.WinDLL('kernel32', use_last_error=True), c.WinDLL('psapi', use_last_error=True)
    k.OpenProcess.argtypes, k.OpenProcess.restype = [w.DWORD, w.BOOL, w.DWORD], w.HANDLE
    k.CloseHandle.argtypes, k.CloseHandle.restype = [w.HANDLE], w.BOOL
    k.ReadProcessMemory.argtypes = [w.HANDLE, c.c_void_p, c.c_void_p, c.c_size_t, c.POINTER(c.c_size_t)]
    k.ReadProcessMemory.restype = w.BOOL
    k.GetProcessTimes.argtypes = [w.HANDLE] + [c.POINTER(w.FILETIME)] * 4
    k.GetProcessTimes.restype = w.BOOL
    k.QueryFullProcessImageNameW.argtypes = [w.HANDLE, w.DWORD, w.LPWSTR, c.POINTER(w.DWORD)]
    k.QueryFullProcessImageNameW.restype = w.BOOL
    k.GetExitCodeProcess.argtypes, k.GetExitCodeProcess.restype = [w.HANDLE, c.POINTER(w.DWORD)], w.BOOL
    ps.EnumProcessModulesEx.argtypes = [w.HANDLE, c.POINTER(c.c_void_p), w.DWORD, c.POINTER(w.DWORD), w.DWORD]
    ps.EnumProcessModulesEx.restype = w.BOOL
    ps.GetModuleFileNameExW.argtypes = [w.HANDLE, c.c_void_p, w.LPWSTR, w.DWORD]
    ps.GetModuleFileNameExW.restype = w.DWORD
    process = k.OpenProcess(0x410, False, PID)
    require(bool(process), 'open_process')
    started, reads, byte_count = time.monotonic(), 0, 0
    lines = [f'TT_FRAME_METADATA pid={PID} creation={CREATION} core_sha256={CORE_HASH}',
             'SCOPE reads_max=600 bytes_max=32768 seconds_max=10 list_count_max=65536 list_entries_sample_max=8 '
             'text_reads=0 model_payloads=0 native_calls=0 writes=0 suspension=0 completion_proof=0']

    def read(at, size):
        nonlocal reads, byte_count
        require(0 < size <= 4096 and 0x10000 <= at <= 0x7FFFFFFFFFFF - size, 'range')
        require(reads < 600 and byte_count + size <= 32768 and time.monotonic() - started < 10, 'budget')
        reads += 1
        byte_count += size
        data, got = c.create_string_buffer(size), c.c_size_t()
        require(k.ReadProcessMemory(process, at, data, size, c.byref(got)) and got.value == size, 'read')
        return data.raw

    def q(at):
        return struct.unpack('<Q', read(at, 8))[0]

    def header(at, limit, stride):
        value = read(at, 16)
        array, capacity, count = struct.unpack('<QII', value)
        require(count <= limit and count <= capacity <= 65536 and
                (not count or 0x10000 <= array <= 0x7FFFFFFFFFFF - count * stride),
                f'header_capacity_{capacity}_count_{count}')
        return array, capacity, count, value

    def session():
        times = [w.FILETIME() for _ in range(4)]
        require(k.GetProcessTimes(process, *[c.byref(t) for t in times]), 'times')
        require(times[0].dwLowDateTime + (times[0].dwHighDateTime << 32) == CREATION, 'creation')
        path, size, status = c.create_unicode_buffer(32768), w.DWORD(32768), w.DWORD()
        require(k.QueryFullProcessImageNameW(process, 0, path, c.byref(size)) and same_path(path.value, EXE), 'image')
        require(k.GetExitCodeProcess(process, c.byref(status)) and status.value == 259, 'exited')
        modules, needed = (c.c_void_p * 512)(), w.DWORD()
        require(ps.EnumProcessModulesEx(process, modules, c.sizeof(modules), c.byref(needed), 3), 'modules')
        require(0 < needed.value <= c.sizeof(modules) and needed.value % 8 == 0, 'module_count')
        game = core = 0
        for i in range(needed.value // 8):
            path = c.create_unicode_buffer(32768)
            require(0 < ps.GetModuleFileNameExW(process, modules[i], path, len(path)) < len(path), 'module_path')
            if same_path(path.value, EXE):
                require(not game, 'duplicate_game')
                game = modules[i]
            if same_path(path.value, CORE):
                require(not core, 'duplicate_core')
                core = modules[i]
        require(bool(game and core), 'module_missing')
        return game, core

    try:
        modules = session()
        base, _ = modules

        def rva(at):
            return at - base if base <= at < base + 0x9000000 else 0

        def sample():
            require(q(SOURCE) == base + 0x630BC60 and q(SOURCE + 0xE0) == CONTEXT, 'source')
            definition = q(SOURCE + 0x1D8)
            root = q(definition + 0x58)
            require(q(root) == base + 0x6315CE8 and q(root + 0xE0) == CONTEXT, 'root')
            supply = q(root + 0xE8)
            require(q(supply + 0xF8) == SOURCE, 'source_binding')
            lists, canvas = q(CONTEXT + 0x430), q(CONTEXT + 0xC8)
            stable = [definition, root, supply, lists, canvas]
            out = [f'ROOT source={SOURCE:x} context={CONTEXT:x} prefab={root:x} lists={lists:x} canvas={canvas:x}']
            for kind, offset in (('pre', 0), ('post', 0x48)):
                at = lists + offset
                head = header(at, 65536, 0x48)
                iteration = read(at + 0x18, 8)
                require(iteration == bytes(8), 'list_iterating')
                entries = []
                selected = sorted(set(range(min(4, head[2]))) | set(range(max(0, head[2] - 4), head[2])))
                for i in selected:
                    entry = head[0] + i * 0x48
                    ident, callback = q(entry), q(entry + 0x40)
                    require(bool(callback), 'null_callback')
                    vt = q(callback)
                    invoke = q(vt + 0x10)
                    capture = (q(callback + 8), q(callback + 0x10)) if vt == base + 0x657DF18 else ()
                    entries.append((ident, callback, vt, invoke, capture))
                    out.append(f'CALLBACK list={kind} index={i} id={ident:x} vt_rva={rva(vt):x} invoke_rva={rva(invoke):x}' +
                               (f' function_rva={rva(capture[0]):x} opaque={capture[1]:x}' if capture else ' capture_reads=0'))
                require(head[3] == read(at, 16) and iteration == read(at + 0x18, 8), 'list_changed')
                stable.append((head, tuple(entries)))
                out.append(f'LIST kind={kind} count={head[2]} capacity={head[1]} sampled={len(selected)} iteration_idle=1')
            index = struct.unpack('<i', read(root + 0x244, 4))[0]
            table = header(canvas + 0x88, 65536, 0x70)
            require(0 <= index < table[2], 'root_canvas_index')
            record = table[0] + index * 0x70
            indices = read(record + 0x28, 8)
            require(table[3] == read(canvas + 0x88, 16), 'canvas_header_changed')
            stable.append((index, table, indices))
            hide, show = struct.unpack('<ii', indices)
            out.append(f'CANVAS_ROOT index={index} capacity={table[1]} count={table[2]} hide_index={hide} show_index={show} transition_payload_reads=0')
            require(q(CONTEXT + 0x430) == lists and q(CONTEXT + 0xC8) == canvas and
                    q(definition + 0x58) == root and q(supply + 0xF8) == SOURCE, 'origin_changed')
            return tuple(stable), tuple(out)

        first, second = sample(), sample()
        require(first == second, 'two_samples_changed')
        require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_changed')
        require(session() == modules, 'session_changed')
        lines += list(second[1]) + [f'END complete=1 stable_samples=2 reads={reads} bytes={byte_count} completion_proof=0']
    except Refused as error:
        lines += [f'END complete=0 reason={error} reads={reads} bytes={byte_count}']
    finally:
        k.CloseHandle(process)
    REPORT.write_text('\n'.join(lines) + '\n', encoding='utf-8')
    print('\n'.join(lines))
    return 0 if lines[-1].startswith('END complete=1') else 2


if __name__ == '__main__':
    raise SystemExit(main())

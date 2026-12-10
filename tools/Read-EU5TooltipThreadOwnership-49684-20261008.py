"""Exact-session metadata only: HWND thread TLS and current frontend route.

No invocation, registration, target write, suspension, text or model payload.
This confirms a current route, not completion of a tooltip update.
"""
import ctypes as c
from ctypes import wintypes as w
import hashlib
import pathlib
import struct
import time

PID, TID, CREATION = 49684, 35452, 134359596515819373
EXE = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
CORE = EXE.parent / 'EU5AccessCore.dll'
GAME_HASH = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
CORE_HASH = '27DF068D286F0599DBC69F23152105621811B70B688BE41F0C7FED843D47E8C2'
REPORT = pathlib.Path(__file__).resolve().parents[1] / 'build/reports/tooltip-thread-ownership-49684-20261008.txt'


class Refused(Exception):
    pass


def require(ok, reason):
    if not ok:
        raise Refused(reason)


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest().upper()


class ThreadBasic(c.Structure):
    _fields_ = [('status', w.LONG), ('teb', c.c_void_p), ('pid', c.c_void_p),
                ('tid', c.c_void_p), ('affinity', c.c_size_t),
                ('priority', w.LONG), ('base_priority', w.LONG)]


def main():
    require(c.sizeof(c.c_void_p) == 8 and c.sizeof(ThreadBasic) == 48, 'abi')
    require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH, 'disk_hash')
    k, ps = c.WinDLL('kernel32', use_last_error=True), c.WinDLL('psapi', use_last_error=True)
    n, u = c.WinDLL('ntdll'), c.WinDLL('user32', use_last_error=True)
    k.OpenProcess.argtypes, k.OpenProcess.restype = [w.DWORD, w.BOOL, w.DWORD], w.HANDLE
    k.OpenThread.argtypes, k.OpenThread.restype = [w.DWORD, w.BOOL, w.DWORD], w.HANDLE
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
    n.NtQueryInformationThread.argtypes = [w.HANDLE, w.ULONG, c.c_void_p, w.ULONG, c.POINTER(w.ULONG)]
    n.NtQueryInformationThread.restype = w.LONG
    u.EnumWindows.argtypes = [c.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM), w.LPARAM]
    u.EnumWindows.restype = w.BOOL
    u.GetWindowThreadProcessId.argtypes = [w.HWND, c.POINTER(w.DWORD)]
    u.GetWindowThreadProcessId.restype = w.DWORD
    u.IsWindowVisible.argtypes, u.IsWindowVisible.restype = [w.HWND], w.BOOL
    u.GetWindow.argtypes, u.GetWindow.restype = [w.HWND, w.UINT], w.HWND
    process, thread = k.OpenProcess(0x410, False, PID), k.OpenThread(0x40, False, TID)
    require(bool(process and thread), 'open')
    started, reads, total = time.monotonic(), 0, 0
    lines = [f'TT_THREAD_OWNERSHIP pid={PID} tid={TID} creation={CREATION} core_sha256={CORE_HASH}',
             'SCOPE reads_max=100 bytes_max=2048 seconds_max=10 text_reads=0 model_payloads=0 native_calls=0 writes=0 suspension=0']

    def read(at, size):
        nonlocal reads, total
        require(0 < size <= 48 and 0x10000 <= at <= 0x7FFFFFFFFFFF - size, 'range')
        require(reads < 100 and total + size <= 2048 and time.monotonic() - started < 10, 'budget')
        reads += 1
        total += size
        data, got = c.create_string_buffer(size), c.c_size_t()
        require(k.ReadProcessMemory(process, at, data, size, c.byref(got)) and got.value == size, 'read')
        return data.raw

    def q(at):
        return struct.unpack('<Q', read(at, 8))[0]

    def session():
        times = [w.FILETIME() for _ in range(4)]
        require(k.GetProcessTimes(process, *[c.byref(t) for t in times]), 'times')
        require(times[0].dwLowDateTime + (times[0].dwHighDateTime << 32) == CREATION, 'creation')
        path, size, status = c.create_unicode_buffer(32768), w.DWORD(32768), w.DWORD()
        require(k.QueryFullProcessImageNameW(process, 0, path, c.byref(size)) and
                pathlib.Path(path.value).resolve() == EXE.resolve(), 'image')
        require(k.GetExitCodeProcess(process, c.byref(status)) and status.value == 259, 'exited')
        modules, needed = (c.c_void_p * 512)(), w.DWORD()
        require(ps.EnumProcessModulesEx(process, modules, c.sizeof(modules), c.byref(needed), 3), 'modules')
        require(0 < needed.value <= c.sizeof(modules) and needed.value % 8 == 0, 'module_count')
        found = {}
        for i in range(needed.value // 8):
            path = c.create_unicode_buffer(32768)
            require(0 < ps.GetModuleFileNameExW(process, modules[i], path, len(path)) < len(path), 'module_path')
            resolved = pathlib.Path(path.value).resolve()
            for key, wanted in (('game', EXE), ('core', CORE)):
                if resolved == wanted.resolve():
                    require(key not in found, 'duplicate_module')
                    found[key] = modules[i]
        require(len(found) == 2, 'module_missing')
        return found['game'], found['core']

    try:
        modules = session()
        base, _ = modules
        windows = []

        @c.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
        def each_window(hwnd, unused):
            owner_pid = w.DWORD()
            owner_tid = u.GetWindowThreadProcessId(hwnd, c.byref(owner_pid))
            if owner_pid.value == PID and owner_tid == TID and u.IsWindowVisible(hwnd) and not u.GetWindow(hwnd, 4):
                windows.append(int(hwnd))
            return True

        require(u.EnumWindows(each_window, 0) and len(windows) == 1, 'hwnd')

        def sample():
            info, returned = ThreadBasic(), w.ULONG()
            require(n.NtQueryInformationThread(thread, 0, c.byref(info), c.sizeof(info), c.byref(returned)) == 0 and
                    returned.value == c.sizeof(info) and info.status == 259 and info.pid == PID and info.tid == TID,
                    'thread_identity')
            tls = q(info.teb + 0x58)
            block = q(tls)
            init = read(block + 0x49E0, 1)[0]
            primary, secondary = read(block + 0x49AC, 2)
            require(init & 1 and primary == 1 and secondary == 0, 'thread_flags')
            gui_init = struct.unpack('<I', read(block + 0x4A28, 4))[0]
            gui_index = struct.unpack('<I', read(block + 0x47A8, 4))[0]
            require(gui_init & 1 and gui_index <= 15, 'gui_tls')
            gui_record = base + 0x75DE0A8 + 16 * gui_index
            context = q(gui_record)
            require(context == 0x57D7A9CBD00 and read(gui_record + 8, 1) == b'\x01', 'gui_context')
            app = q(base + 0x8382498)
            app_vt = q(app)
            require(app_vt in (base + 0x666C910, base + 0x62914B0), 'application')
            app_update = q(app_vt + 0x48)
            idler = q(app + 0x1A0)
            require(idler == q(base + 0x83823E0) and q(idler) == base + 0x62BD958, 'idler')
            presentation = q(idler + 0x10)
            presentation_vt = q(presentation)
            presentation_update = q(presentation_vt + 0x20)
            lines.append(f'OBSERVED application_vtable_rva={app_vt - base:x} application_update_rva={app_update - base:x} '
                         f'idler={idler:x} presentation={presentation:x} presentation_vtable_rva={presentation_vt - base:x} '
                         f'presentation_update_rva={presentation_update - base:x} gui_index={gui_index} gui_context={context:x} '
                         f'primary={primary} secondary={secondary}')
            require(presentation_vt == base + 0x6329780 and presentation_update == base + 0xEF92F0, 'presentation')
            frontend = q(presentation + 0x10)
            require(q(frontend) == base + 0x63289E8 and q(frontend + 0x60) == base + 0x6328858 and
                    q(base + 0x6328858 + 0x38) == base + 0xEF9050, 'frontend')
            return info.teb, tls, block, init, primary, secondary, app, idler, presentation, frontend, gui_index, context, app_vt, app_update

        first, second = sample(), sample()
        require(first == second, 'two_samples_changed')
        require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH and session() == modules, 'session_changed')
        _, _, _, init, primary, secondary, app, idler, presentation, frontend, gui_index, context, app_vt, app_update = second
        lines += [f'THREAD hwnd={windows[0]:x} tls_initialized={init & 1} primary={primary} secondary={secondary}',
                  f'ROUTE app={app:x} idler={idler:x} presentation={presentation:x} frontend={frontend:x}',
                  f'APPLICATION vtable_rva={app_vt - base:x} update_rva={app_update - base:x}',
                  f'GUI index={gui_index} context={context:x} tls_initialized=1 record_initialized=1',
                  f'END complete=1 stable_samples=2 reads={reads} bytes={total} completion_proof=0']
    except Refused as error:
        lines += [f'END complete=0 reason={error} reads={reads} bytes={total}']
    finally:
        k.CloseHandle(thread)
        k.CloseHandle(process)
    REPORT.write_text('\n'.join(lines) + '\n', encoding='utf-8')
    print('\n'.join(lines))
    return 0 if lines[-1].startswith('END complete=1') else 2


if __name__ == '__main__':
    raise SystemExit(main())

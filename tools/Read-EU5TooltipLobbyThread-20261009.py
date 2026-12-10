"""Exact-session, read-only metadata for the HWND/TLS/current lobby route.

Two complete snapshots must agree. This is subsystem identity, not proof that
the lobby updater executes on this thread, an active surface or a finished GUI
update. No text, model payload, getter, input, hook or target write is used.
"""
import argparse
import ctypes as c
from ctypes import wintypes as w
import hashlib
import pathlib
import struct
import time

EXE = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
CORE = EXE.parent / 'EU5AccessCore.dll'
GAME_HASH = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
CORE_HASH = 'FEC54F7C49BC852E0F35C33B681BA55BA4522E0B2ECBA5C06F45D15950942866'
READ_LIMIT, BYTE_LIMIT, SECONDS_LIMIT = 160, 4096, 10


class Refused(Exception):
    pass


def require(ok, reason):
    if not ok:
        raise Refused(reason)


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest().upper()


def same_path(actual, expected):
    return str(pathlib.Path(actual).resolve()).casefold() == str(expected.resolve()).casefold()


class ThreadBasic(c.Structure):
    _fields_ = [('status', w.LONG), ('teb', c.c_void_p), ('pid', c.c_void_p),
                ('tid', c.c_void_p), ('affinity', c.c_size_t),
                ('priority', w.LONG), ('base_priority', w.LONG)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('pid', type=lambda value: int(value, 0))
    parser.add_argument('creation', type=lambda value: int(value, 0))
    args = parser.parse_args()
    pid, creation = args.pid, args.creation
    report = pathlib.Path(__file__).resolve().parents[1] / 'build/reports' / (
        f'tooltip-lobby-thread-{pid}-{creation}-20261009.txt')
    lines = [f'TT_LOBBY_THREAD pid={pid} creation={creation} game_sha256={GAME_HASH} core_sha256={CORE_HASH}',
             f'SCOPE reads_max={READ_LIMIT} bytes_max={BYTE_LIMIT} seconds_max={SECONDS_LIMIT} '
             'text_reads=0 model_payloads=0 native_calls=0 input=0 hooks=0 target_writes=0 suspension=0',
             'LIMITATION updater_thread_proof=0 active_surface_proof=0 completion_proof=0']
    process = thread = None
    k = None
    reads = total = 0
    started = time.monotonic()
    complete = False
    try:
        require(0 < pid <= 0xFFFFFFFF and 0 < creation <= 0xFFFFFFFFFFFFFFFF, 'arguments')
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
        enum_type = c.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
        u.EnumWindows.argtypes, u.EnumWindows.restype = [enum_type, w.LPARAM], w.BOOL
        u.GetWindowThreadProcessId.argtypes = [w.HWND, c.POINTER(w.DWORD)]
        u.GetWindowThreadProcessId.restype = w.DWORD
        u.IsWindowVisible.argtypes, u.IsWindowVisible.restype = [w.HWND], w.BOOL
        u.GetWindow.argtypes, u.GetWindow.restype = [w.HWND, w.UINT], w.HWND
        process = k.OpenProcess(0x410, False, pid)  # QUERY_INFORMATION | VM_READ
        require(bool(process), 'open_process')

        def session():
            times = [w.FILETIME() for _ in range(4)]
            require(k.GetProcessTimes(process, *[c.byref(value) for value in times]), 'process_times')
            require(times[0].dwLowDateTime + (times[0].dwHighDateTime << 32) == creation, 'creation')
            path, size, status = c.create_unicode_buffer(32768), w.DWORD(32768), w.DWORD()
            require(k.QueryFullProcessImageNameW(process, 0, path, c.byref(size)) and same_path(path.value, EXE), 'image')
            require(k.GetExitCodeProcess(process, c.byref(status)) and status.value == 259, 'process_exited')
            modules, needed = (c.c_void_p * 512)(), w.DWORD()
            require(ps.EnumProcessModulesEx(process, modules, c.sizeof(modules), c.byref(needed), 3), 'modules')
            require(0 < needed.value <= c.sizeof(modules) and needed.value % 8 == 0, 'module_count')
            found = {}
            for index in range(needed.value // 8):
                path = c.create_unicode_buffer(32768)
                require(0 < ps.GetModuleFileNameExW(process, modules[index], path, len(path)) < len(path), 'module_path')
                for key, wanted in (('game', EXE), ('core', CORE)):
                    if same_path(path.value, wanted):
                        require(key not in found, 'duplicate_module')
                        found[key] = modules[index]
            require(len(found) == 2, 'module_missing')
            return found['game'], found['core']

        def window():
            found = []

            @enum_type
            def visit(hwnd, unused):
                owner_pid = w.DWORD()
                owner_tid = u.GetWindowThreadProcessId(hwnd, c.byref(owner_pid))
                if owner_pid.value == pid and u.IsWindowVisible(hwnd) and not u.GetWindow(hwnd, 4):
                    found.append((int(hwnd), int(owner_tid)))
                return True

            require(u.EnumWindows(visit, 0) and len(found) == 1 and found[0][1] != 0, 'unique_hwnd')
            return found[0]

        def read(at, size):
            nonlocal reads, total
            require(isinstance(at, int) and 0 < size <= 48 and 0x10000 <= at <= 0x7FFFFFFFFFFF - size, 'read_range')
            require(reads < READ_LIMIT and total + size <= BYTE_LIMIT and
                    time.monotonic() - started < SECONDS_LIMIT, 'read_budget')
            reads += 1
            total += size
            data, got = c.create_string_buffer(size), c.c_size_t()
            require(k.ReadProcessMemory(process, at, data, size, c.byref(got)) and got.value == size, 'read')
            return data.raw

        def q(at):
            return struct.unpack('<Q', read(at, 8))[0]

        def d(at):
            return struct.unpack('<I', read(at, 4))[0]

        modules = session()
        base, core = modules
        hwnd, tid = window()
        thread = k.OpenThread(0x40, False, tid)  # THREAD_QUERY_INFORMATION
        require(bool(thread), 'open_thread')

        def sample():
            info, returned = ThreadBasic(), w.ULONG()
            require(n.NtQueryInformationThread(thread, 0, c.byref(info), c.sizeof(info), c.byref(returned)) == 0 and
                    returned.value == c.sizeof(info) and info.status == 259 and info.pid == pid and info.tid == tid,
                    'thread_identity')
            teb = int(info.teb or 0)
            tls, block = q(teb + 0x58), 0
            block = q(tls)
            init = d(block + 0x49E0)
            primary, secondary = read(block + 0x49AC, 2)
            require(init & 1 and primary == 1 and secondary == 0, 'primary_tls')
            gui_init, gui_index = d(block + 0x4A28), d(block + 0x47A8)
            require(gui_init & 1 and gui_index < 16, 'gui_tls')
            gui_record = base + 0x75DE0A8 + 16 * gui_index
            context, record_init = q(gui_record), read(gui_record + 8, 1)[0]
            require(0x10000 <= context <= 0x7FFFFFFFFFFF - 1 and record_init == 1, 'gui_context')
            app = q(base + 0x8382498)
            app_vt = q(app)
            require(app_vt == base + 0x62914B0, 'application_vtable')
            app_update, app_frame = q(app_vt + 0x48), q(app_vt + 0x78)
            require(app_update == base + 0x4072D60 and app_frame == base + 0x2C41AD0, 'application_methods')
            app_phase = d(app + 0x4B8)  # EC3780 instructions: cmp DWORD [app+4B8],4.
            require(app_phase == 4, 'application_lobby_task_gate')
            idler, global_idler = q(app + 0x1A0), q(base + 0x83823E0)
            require(idler == global_idler and q(idler) == base + 0x62DBCF0, 'idler')
            logic, gfx = q(idler + 8), q(idler + 0x10)
            require(q(logic) == base + 0x669D440 and q(gfx) == base + 0x62DEFB8, 'logic_gfx')
            raw = q(gfx + 0x70)
            raw_vt = q(raw)
            if raw_vt == base + 0x62D21D8:
                handler = raw
            else:
                require(raw_vt == base + 0x62EB0D0 and raw >= 0x10040, 'handler_raw')
                handler = raw - 0x40
            require(q(handler) == base + 0x62D21D8 and q(handler + 0x40) == base + 0x62EB0D0, 'handler_vtables')
            phase = d(handler + 8)
            require(phase == 1, 'lobby_phase')
            view = q(handler + 0x10)
            require(q(view) == base + 0x647BAA0 and q(view + 0x10) == base + 0x647C570, 'lobby_view')
            backlink, owner = q(view + 0x60), q(view + 0x28)
            require(backlink == handler, 'view_handler_backlink')
            owner_context = q(owner + 0xE0)
            require(owner_context == context, 'owner_gui_context')
            require(window() == (hwnd, tid), 'window_changed')
            return (teb, tls, block, init, primary, secondary, gui_init, gui_index, gui_record,
                    context, record_init, app, app_vt, app_update, app_frame, app_phase, idler, global_idler,
                    logic, gfx, raw, raw_vt, handler, phase, view, backlink, owner, owner_context)

        first, second = sample(), sample()
        require(first == second, 'two_samples_changed')
        require(digest(EXE) == GAME_HASH and digest(CORE) == CORE_HASH and session() == modules, 'session_changed')
        require(window() == (hwnd, tid), 'window_changed')
        require(time.monotonic() - started < SECONDS_LIMIT, 'final_budget')
        (teb, tls, block, init, primary, secondary, gui_init, gui_index, gui_record,
         context, record_init, app, app_vt, app_update, app_frame, app_phase, idler, global_idler,
         logic, gfx, raw, raw_vt, handler, phase, view, backlink, owner, owner_context) = second
        lines += [f'SESSION image_base={base:x} core_base={core:x} hwnd={hwnd:x} tid={tid}',
                  f'THREAD teb={teb:x} tls={tls:x} block={block:x} initialized={init & 1} primary={primary} secondary={secondary}',
                  f'GUI index={gui_index} record={gui_record:x} context={context:x} tls_initialized={gui_init & 1} record_initialized={record_init}',
                  f'APPLICATION pointer={app:x} vtable_rva={app_vt-base:x} update_rva={app_update-base:x} frame_rva={app_frame-base:x} lobby_task_gate={app_phase}',
                  f'LOBBY idler={idler:x} idler_vtable_rva=62dbcf0 global_same={int(global_idler == idler)} '
                  f'logic={logic:x} logic_vtable_rva=669d440 gfx={gfx:x} gfx_vtable_rva=62defb8',
                  f'HANDLER raw={raw:x} raw_vtable_rva={raw_vt-base:x} canonical={handler:x} '
                  f'primary_vtable_rva=62d21d8 secondary_vtable_rva=62eb0d0 phase={phase}',
                  f'VIEW pointer={view:x} primary_vtable_rva=647baa0 secondary_vtable_rva=647c570 '
                  f'handler_backlink_same={int(backlink == handler)} owner={owner:x} owner_context_same={int(owner_context == context)}']
        complete = True
    except Refused as error:
        lines.append(f'REFUSED reason={error}')
    except OSError as error:
        lines.append(f'OS_FAILURE winerror={getattr(error, "winerror", 0) or 0} errno={error.errno or 0}')
    finally:
        if k is not None:
            if thread:
                k.CloseHandle(thread)
            if process:
                k.CloseHandle(process)
    lines.append(f'END complete={int(complete)} stable_samples={2 if complete else 0} reads={reads} bytes={total} '
                 f'elapsed_ms={int((time.monotonic()-started)*1000)} updater_thread_proof=0 active_surface_proof=0 completion_proof=0')
    report.write_text('\n'.join(lines) + '\n', encoding='utf-8')
    print('\n'.join(lines))
    return 0 if complete else 2


if __name__ == '__main__':
    raise SystemExit(main())

"""Read-only WinAPI evidence for the single verified EU5 process.

No pipe command, input, focus change, title, text, screenshot or memory read.
Handle relations: -1 = unavailable, 0 = NULL, 1 = this exact HWND, 2 = other.
The JSON values are numbers/bools (and their containing arrays/objects).
"""
from __future__ import annotations

import argparse
import ctypes
from ctypes import wintypes as w
import json
from pathlib import Path
import time

from winpipe import BridgeError, Provenance

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_EXE = Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
MAX_WINDOWS = 128


class GUITHREADINFO(ctypes.Structure):
    _fields_ = [("cbSize", w.DWORD), ("flags", w.DWORD),
                ("hwndActive", w.HWND), ("hwndFocus", w.HWND),
                ("hwndCapture", w.HWND), ("hwndMenuOwner", w.HWND),
                ("hwndMoveSize", w.HWND), ("hwndCaret", w.HWND), ("rcCaret", w.RECT)]


class EvidenceError(Exception):
    def __init__(self, code):
        self.code = code


class WindowReader:
    def __init__(self):
        self.u = ctypes.WinDLL("user32", use_last_error=True)
        self.callback_type = ctypes.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
        definitions = {
            "EnumWindows": ([self.callback_type, w.LPARAM], w.BOOL),
            "GetWindowThreadProcessId": ([w.HWND, ctypes.POINTER(w.DWORD)], w.DWORD),
            "IsWindow": ([w.HWND], w.BOOL),
            "IsWindowVisible": ([w.HWND], w.BOOL),
            "IsWindowEnabled": ([w.HWND], w.BOOL),
            "IsIconic": ([w.HWND], w.BOOL),
            "GetWindow": ([w.HWND, w.UINT], w.HWND),
            "GetWindowLongPtrW": ([w.HWND, ctypes.c_int], ctypes.c_ssize_t),
            "GetClassNameW": ([w.HWND, w.LPWSTR, ctypes.c_int], ctypes.c_int),
            "GetGUIThreadInfo": ([w.DWORD, ctypes.POINTER(GUITHREADINFO)], w.BOOL),
            "GetForegroundWindow": ([], w.HWND),
        }
        for name, (args, result) in definitions.items():
            fn = getattr(self.u, name)
            fn.argtypes, fn.restype = args, result

    @staticmethod
    def relation(value, hwnd, valid):
        return -1 if not valid else 0 if not value else 1 if value == hwnd else 2

    def snapshot(self, pid):
        windows = []
        overflow = False

        def enumerate_window(hwnd, unused):
            nonlocal overflow
            found_pid = w.DWORD()
            thread = int(self.u.GetWindowThreadProcessId(hwnd, ctypes.byref(found_pid)))
            if found_pid.value == pid:
                if len(windows) == MAX_WINDOWS:
                    overflow = True
                    return False
                windows.append((int(hwnd), thread))
            return True

        callback = self.callback_type(enumerate_window)
        if not self.u.EnumWindows(callback, 0) or overflow:
            raise EvidenceError(10)
        rows, signature, thread_info = [], [], {}
        foreground = self.u.GetForegroundWindow()
        for hwnd, thread in sorted(windows):
            own_pid = w.DWORD()
            current_thread = int(self.u.GetWindowThreadProcessId(hwnd, ctypes.byref(own_pid)))
            identity_ok = bool(thread and current_thread == thread and own_pid.value == pid and self.u.IsWindow(hwnd))
            if not identity_ok:
                raise EvidenceError(11)
            # Only this process's already identified threads are queried.
            if thread not in thread_info:
                gui = GUITHREADINFO()
                gui.cbSize = ctypes.sizeof(gui)
                gui_ok = bool(self.u.GetGUIThreadInfo(thread, ctypes.byref(gui)))
                thread_info[thread] = (gui_ok, gui)
            gui_ok, gui = thread_info[thread]
            class_name = ctypes.create_unicode_buffer(64)
            class_ok = self.u.GetClassNameW(hwnd, class_name, len(class_name)) > 0
            visible = bool(self.u.IsWindowVisible(hwnd))
            enabled = bool(self.u.IsWindowEnabled(hwnd))
            iconic = bool(self.u.IsIconic(hwnd))
            owned = bool(self.u.GetWindow(hwnd, 4))  # GW_OWNER, identity not published
            ctypes.set_last_error(0)
            extended_style = int(self.u.GetWindowLongPtrW(hwnd, -20))
            style_ok = bool(extended_style or ctypes.get_last_error() == 0)
            tool = bool(extended_style & 0x80)
            dialog = bool(class_ok and class_name.value == "#32770")
            main = bool(visible and not owned and not tool and not dialog and class_ok and style_ok)
            handles = (gui.hwndActive, gui.hwndFocus, gui.hwndCapture, gui.hwndMenuOwner, gui.hwndMoveSize, gui.hwndCaret)
            relations = [self.relation(value, hwnd, gui_ok) for value in handles]
            final_pid = w.DWORD()
            final_thread = int(self.u.GetWindowThreadProcessId(hwnd, ctypes.byref(final_pid)))
            pid_thread_match = bool(final_pid.value == pid and final_thread == thread and self.u.IsWindow(hwnd))
            row = {"visible": visible, "enabled": enabled, "iconic": iconic, "owned": owned,
                   "tool": tool, "dialog": dialog, "class_read_ok": class_ok, "style_read_ok": style_ok,
                   "main_visible": main, "pid_thread_match": pid_thread_match,
                   "gui_thread_info_ok": gui_ok, "gui_flags": int(gui.flags) if gui_ok else 0,
                   "active": relations[0], "focus": relations[1], "capture": relations[2],
                   "menu_owner": relations[3], "move_size": relations[4], "caret": relations[5],
                   "capture_present": bool(gui_ok and gui.hwndCapture),
                   "menu_present": bool(gui_ok and (gui.hwndMenuOwner or gui.flags & (4 | 8 | 16))),
                   "move_size_present": bool(gui_ok and (gui.hwndMoveSize or gui.flags & 2)),
                   "caret_present": bool(gui_ok and gui.hwndCaret),
                   "os_foreground_exact": bool(foreground == hwnd)}
            rows.append(row)
            # Opaque handles remain inside the process and serve only final identity comparison.
            signature.append((hwnd, thread, tuple(int(value or 0) for value in handles), tuple(row.values())))
        complete = all(row["pid_thread_match"] and row["gui_thread_info_ok"] and row["class_read_ok"] and row["style_read_ok"] for row in rows)
        data = {"own_window_count": len(rows), "main_visible_count": sum(row["main_visible"] for row in rows),
                "main_visible_enabled_count": sum(row["main_visible"] and row["enabled"] for row in rows),
                "own_thread_count": len(thread_info), "os_foreground_is_game": any(row["os_foreground_exact"] for row in rows),
                "complete": bool(complete), "windows": rows}
        # Do not preserve/report the foreground handle of any other process.
        return data, tuple(signature)


def collect(manifest, game_exe):
    provenance = Provenance(manifest, game_exe)
    pid = provenance.discover_pid()
    process, identity = provenance.verified_process(pid)
    final_process = None
    started = time.perf_counter_ns()
    try:
        reader = WindowReader()
        first, first_identity = reader.snapshot(pid)
        second, second_identity = reader.snapshot(pid)
        if provenance.discover_pid() != pid:
            raise EvidenceError(12)
        final_process, final_identity = provenance.verified_process(pid, identity)
        process_alive = provenance.api.k.WaitForSingleObject(process, 0) == 258
        final_alive = provenance.api.k.WaitForSingleObject(final_process, 0) == 258
        identity_stable = bool(identity == final_identity and process_alive and final_alive)
        metadata_stable = first == second and first_identity == second_identity
        stable = bool(identity_stable and metadata_stable and first["complete"] and second["complete"])
        return {"ok": True, "read_only": True, "pid": pid,
                "process_creation_filetime": int(identity.creation, 16),
                "provenance_verified_before": True, "provenance_verified_after": True,
                "process_identity_stable": identity_stable, "metadata_stable": bool(metadata_stable),
                "stable": stable, "sample_count": 2,
                "elapsed_ms": (time.perf_counter_ns() - started) // 1_000_000,
                "first": first, "final": second}
    finally:
        provenance.api.close(final_process)
        provenance.api.close(process)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", type=Path, default=ROOT / "build" / "inprocess-install.json")
    parser.add_argument("--game-exe", type=Path, default=DEFAULT_EXE)
    args = parser.parse_args()
    try:
        result = collect(args.manifest.resolve(), args.game_exe.resolve())
    except EvidenceError as exc:
        result = {"ok": False, "read_only": True, "stable": False, "error_code": exc.code}
    except BridgeError:
        result = {"ok": False, "read_only": True, "stable": False, "error_code": 1}
    except (OSError, ValueError, TypeError, AttributeError):
        result = {"ok": False, "read_only": True, "stable": False, "error_code": 2}
    print(json.dumps(result, ensure_ascii=True, indent=2))
    return 0 if result["ok"] and result["stable"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
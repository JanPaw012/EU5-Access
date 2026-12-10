"""Bounded local Windows pipe transport. No process-memory reads or input injection."""
from __future__ import annotations

import ctypes
from ctypes import wintypes as w
from dataclasses import dataclass
import hashlib
import json
import os
from pathlib import Path
import time

PIPE_PREFIX = "\\\\.\\pipe\\EU5Access.Diagnostic.v1."
EXPECTED_EXE_SHA256 = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
CORE_BUILD = "542F-diagnostic-v1-20261028"
DB67_EXE_SHA256 = "DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33"
DB67_CORE_BUILD = "DB67-stage-tester-v2-20261112"
SUPPORTED_BUILDS = {EXPECTED_EXE_SHA256: CORE_BUILD, DB67_EXE_SHA256: DB67_CORE_BUILD}
MAX_REQUEST = 512
MAX_RESPONSE = 1024
IO_TIMEOUT_MS = 1800


class BridgeError(Exception):
    """A fixed error code. Never include pipe payloads, paths or OS message text."""

    def __init__(self, code: str, *, may_have_sent: bool = False):
        super().__init__(code)
        self.code = code
        self.may_have_sent = may_have_sent


@dataclass(frozen=True)
class Identity:
    pid: int
    creation: str
    exe_sha256: str
    core_sha256: str


class FILETIME(ctypes.Structure):
    _fields_ = [("low", w.DWORD), ("high", w.DWORD)]


class PROCESSENTRY32W(ctypes.Structure):
    _fields_ = [("dwSize", w.DWORD), ("cntUsage", w.DWORD), ("th32ProcessID", w.DWORD),
                ("th32DefaultHeapID", ctypes.c_size_t), ("th32ModuleID", w.DWORD),
                ("cntThreads", w.DWORD), ("th32ParentProcessID", w.DWORD),
                ("pcPriClassBase", w.LONG), ("dwFlags", w.DWORD), ("szExeFile", w.WCHAR * 260)]


class MODULEENTRY32W(ctypes.Structure):
    _fields_ = [("dwSize", w.DWORD), ("th32ModuleID", w.DWORD), ("th32ProcessID", w.DWORD),
                ("GlblcntUsage", w.DWORD), ("ProccntUsage", w.DWORD),
                ("modBaseAddr", ctypes.c_void_p), ("modBaseSize", w.DWORD),
                ("hModule", w.HMODULE), ("szModule", w.WCHAR * 256), ("szExePath", w.WCHAR * 260)]


class OVERLAPPED(ctypes.Structure):
    _fields_ = [("Internal", ctypes.c_size_t), ("InternalHigh", ctypes.c_size_t),
                ("Offset", w.DWORD), ("OffsetHigh", w.DWORD), ("hEvent", w.HANDLE)]


def normalized_path(path: str | Path) -> str:
    return os.path.normcase(os.path.abspath(str(path)))


class WindowsAPI:
    INVALID_HANDLE = ctypes.c_void_p(-1).value

    def __init__(self):
        if os.name != "nt":
            raise BridgeError("windows_required")
        self.k = ctypes.WinDLL("kernel32", use_last_error=True)
        defs = {
            "CloseHandle": ([w.HANDLE], w.BOOL),
            "CreateToolhelp32Snapshot": ([w.DWORD, w.DWORD], w.HANDLE),
            "Process32FirstW": ([w.HANDLE, ctypes.POINTER(PROCESSENTRY32W)], w.BOOL),
            "Process32NextW": ([w.HANDLE, ctypes.POINTER(PROCESSENTRY32W)], w.BOOL),
            "Module32FirstW": ([w.HANDLE, ctypes.POINTER(MODULEENTRY32W)], w.BOOL),
            "Module32NextW": ([w.HANDLE, ctypes.POINTER(MODULEENTRY32W)], w.BOOL),
            "OpenProcess": ([w.DWORD, w.BOOL, w.DWORD], w.HANDLE),
            "QueryFullProcessImageNameW": ([w.HANDLE, w.DWORD, w.LPWSTR, ctypes.POINTER(w.DWORD)], w.BOOL),
            "GetProcessTimes": ([w.HANDLE, ctypes.POINTER(FILETIME), ctypes.POINTER(FILETIME),
                                 ctypes.POINTER(FILETIME), ctypes.POINTER(FILETIME)], w.BOOL),
            "WaitForSingleObject": ([w.HANDLE, w.DWORD], w.DWORD),
            "WaitNamedPipeW": ([w.LPCWSTR, w.DWORD], w.BOOL),
            "CreateFileW": ([w.LPCWSTR, w.DWORD, w.DWORD, ctypes.c_void_p, w.DWORD, w.DWORD, w.HANDLE], w.HANDLE),
            "GetNamedPipeServerProcessId": ([w.HANDLE, ctypes.POINTER(w.ULONG)], w.BOOL),
            "GetNamedPipeInfo": ([w.HANDLE, ctypes.POINTER(w.DWORD), ctypes.POINTER(w.DWORD),
                                  ctypes.POINTER(w.DWORD), ctypes.POINTER(w.DWORD)], w.BOOL),
            "CreateEventW": ([ctypes.c_void_p, w.BOOL, w.BOOL, w.LPCWSTR], w.HANDLE),
            "ReadFile": ([w.HANDLE, ctypes.c_void_p, w.DWORD, ctypes.POINTER(w.DWORD), ctypes.POINTER(OVERLAPPED)], w.BOOL),
            "WriteFile": ([w.HANDLE, ctypes.c_void_p, w.DWORD, ctypes.POINTER(w.DWORD), ctypes.POINTER(OVERLAPPED)], w.BOOL),
            "CancelIoEx": ([w.HANDLE, ctypes.POINTER(OVERLAPPED)], w.BOOL),
            "GetOverlappedResult": ([w.HANDLE, ctypes.POINTER(OVERLAPPED), ctypes.POINTER(w.DWORD), w.BOOL], w.BOOL),
        }
        for name, (args, result) in defs.items():
            fn = getattr(self.k, name)
            fn.argtypes, fn.restype = args, result

    def close(self, handle):
        if handle and handle != self.INVALID_HANDLE:
            self.k.CloseHandle(handle)

    def allow_foreground(self, pid: int) -> bool:
        user32 = ctypes.WinDLL("user32", use_last_error=True)
        user32.AllowSetForegroundWindow.argtypes = [w.DWORD]
        user32.AllowSetForegroundWindow.restype = w.BOOL
        return bool(user32.AllowSetForegroundWindow(pid))

    def processes_named(self, name: str) -> list[int]:
        snap = self.k.CreateToolhelp32Snapshot(2, 0)
        if snap == self.INVALID_HANDLE:
            raise BridgeError("process_inventory_failed")
        found = []
        try:
            entry = PROCESSENTRY32W()
            entry.dwSize = ctypes.sizeof(entry)
            ok = self.k.Process32FirstW(snap, ctypes.byref(entry))
            while ok:
                if entry.szExeFile.casefold() == name.casefold():
                    found.append(int(entry.th32ProcessID))
                ok = self.k.Process32NextW(snap, ctypes.byref(entry))
            if ctypes.get_last_error() != 18:  # ERROR_NO_MORE_FILES
                raise BridgeError("process_inventory_failed")
        finally:
            self.close(snap)
        return found

    def process(self, pid: int):
        # PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE; never PROCESS_VM_READ.
        handle = self.k.OpenProcess(0x1000 | 0x100000, False, pid)
        if not handle:
            raise BridgeError("process_unavailable")
        try:
            size = w.DWORD(32768)
            buf = ctypes.create_unicode_buffer(size.value)
            if not self.k.QueryFullProcessImageNameW(handle, 0, buf, ctypes.byref(size)):
                raise BridgeError("process_identity_failed")
            created, exited, kernel, user = FILETIME(), FILETIME(), FILETIME(), FILETIME()
            if not self.k.GetProcessTimes(handle, ctypes.byref(created), ctypes.byref(exited),
                                         ctypes.byref(kernel), ctypes.byref(user)):
                raise BridgeError("process_identity_failed")
            if self.k.WaitForSingleObject(handle, 0) != 258:
                raise BridgeError("process_exited")
            creation = f"{(created.high << 32) | created.low:016X}"
            return handle, str(buf.value), creation
        except Exception:
            self.close(handle)
            raise

    def core_module_paths(self, pid: int) -> list[str]:
        # Toolhelp module metadata only; no reading GUI or other process-memory fields.
        snap = self.k.CreateToolhelp32Snapshot(8 | 16, pid)
        if snap == self.INVALID_HANDLE:
            raise BridgeError("module_inventory_failed")
        found = []
        try:
            entry = MODULEENTRY32W()
            entry.dwSize = ctypes.sizeof(entry)
            ok = self.k.Module32FirstW(snap, ctypes.byref(entry))
            while ok:
                if entry.szModule.casefold() == "eu5accesscore.dll":
                    found.append(str(entry.szExePath))
                ok = self.k.Module32NextW(snap, ctypes.byref(entry))
            if ctypes.get_last_error() != 18:
                raise BridgeError("module_inventory_failed")
        finally:
            self.close(snap)
        return found

    def _io(self, handle, buffer, length, *, write: bool, deadline: float):
        event = self.k.CreateEventW(None, True, False, None)
        if not event:
            raise BridgeError("pipe_event_failed", may_have_sent=write)
        ov = OVERLAPPED()
        ov.hEvent = event
        count = w.DWORD()
        try:
            fn = self.k.WriteFile if write else self.k.ReadFile
            ok = fn(handle, buffer, length, ctypes.byref(count), ctypes.byref(ov))
            if not ok:
                error = ctypes.get_last_error()
                if error == 234 and not write:  # ERROR_MORE_DATA
                    raise BridgeError("pipe_oversized_response", may_have_sent=True)
                if error != 997:  # ERROR_IO_PENDING
                    raise BridgeError("pipe_write_failed" if write else "pipe_read_failed", may_have_sent=True)
                remaining = max(0, int((deadline - time.monotonic()) * 1000))
                if self.k.WaitForSingleObject(event, remaining) != 0:
                    self.k.CancelIoEx(handle, ctypes.byref(ov))
                    # Kernel completion must retire the OVERLAPPED before stack/buffer release.
                    self.k.GetOverlappedResult(handle, ctypes.byref(ov), ctypes.byref(count), True)
                    raise BridgeError("pipe_timeout", may_have_sent=True)
                if not self.k.GetOverlappedResult(handle, ctypes.byref(ov), ctypes.byref(count), False):
                    code = "pipe_oversized_response" if ctypes.get_last_error() == 234 else "pipe_io_failed"
                    raise BridgeError(code, may_have_sent=True)
            return int(count.value)
        finally:
            self.close(event)

    def exchange(self, pid: int, request: bytes, *, validate_peer, pipe_name: str | None = None,
                 timeout_ms: int = IO_TIMEOUT_MS) -> bytes:
        if not request.endswith(b"\n") or len(request) > MAX_REQUEST:
            raise BridgeError("invalid_wire_request")
        name = pipe_name or f"{PIPE_PREFIX}{pid}"
        deadline = time.monotonic() + timeout_ms / 1000
        # Waiting for an unoccupied pipe is connection setup, never a mutation retry.
        if not self.k.WaitNamedPipeW(name, min(timeout_ms, 250)):
            raise BridgeError("bridge_unavailable")
        # Identification QoS lets DLL inspect this user's SID without impersonating execution.
        pipe = self.k.CreateFileW(name, 0x80000000 | 0x40000000, 0, None, 3,
                                 0x40000000 | 0x00100000 | 0x00010000, None)
        if pipe == self.INVALID_HANDLE:
            raise BridgeError("bridge_unavailable")
        sent = False
        try:
            actual_pid = w.ULONG()
            if not self.k.GetNamedPipeServerProcessId(pipe, ctypes.byref(actual_pid)) or actual_pid.value != pid:
                raise BridgeError("pipe_peer_mismatch")
            validate_peer()
            data = ctypes.create_string_buffer(request)
            sent = True  # A failed/partial write is not proof the request was never delivered.
            count = self._io(pipe, data, len(request), write=True, deadline=deadline)
            if count != len(request):
                raise BridgeError("pipe_partial_write", may_have_sent=True)
            response = bytearray()
            while True:
                remaining = MAX_RESPONSE + 1 - len(response)
                if remaining <= 0:
                    raise BridgeError("pipe_oversized_response", may_have_sent=True)
                buffer = ctypes.create_string_buffer(remaining)
                count = self._io(pipe, buffer, remaining, write=False, deadline=deadline)
                if count == 0:
                    raise BridgeError("pipe_truncated_response", may_have_sent=True)
                response.extend(buffer.raw[:count])
                if b"\n" in response:
                    if response.count(b"\n") != 1 or not response.endswith(b"\n") or len(response) > MAX_RESPONSE:
                        raise BridgeError("invalid_wire_response", may_have_sent=True)
                    return bytes(response)
                if len(response) >= MAX_RESPONSE:
                    raise BridgeError("pipe_oversized_response", may_have_sent=True)
        except BridgeError as exc:
            if sent:
                exc.may_have_sent = True
            raise
        finally:
            self.close(pipe)


class Provenance:
    """Check trusted install manifest and process/module paths; do not claim mapped-code hashing."""

    def __init__(self, manifest: Path, game_exe: Path, api=None):
        self.manifest = manifest
        self.game_exe = game_exe
        self.api = api or WindowsAPI()
        self._hashes = {}

    def _hash(self, path: Path) -> str:
        stat = path.stat()
        identity = (normalized_path(path), stat.st_size, stat.st_mtime_ns, stat.st_ctime_ns)
        cached = self._hashes.get(identity)
        if cached:
            return cached
        digest = hashlib.sha256()
        with path.open("rb") as stream:
            for block in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(block)
        after = path.stat()
        if (stat.st_size, stat.st_mtime_ns, stat.st_ctime_ns) != (after.st_size, after.st_mtime_ns, after.st_ctime_ns):
            raise BridgeError("installation_changed")
        result = digest.hexdigest().upper()
        self._hashes = {k: v for k, v in self._hashes.items() if k[0] != identity[0]}
        self._hashes[identity] = result
        return result

    def install_identity(self) -> tuple[str, str]:
        try:
            if self.manifest.stat().st_size > 65536:
                raise BridgeError("invalid_install_manifest")
            data = json.loads(self.manifest.read_text(encoding="utf-8-sig"))
            names = {"Core": "EU5AccessCore.dll", "Proxy": "VERSION.dll",
                     "Controller": "nvdaControllerClient.dll", "License": "EU5Access-NVDA-license.txt"}
            files = data.get("Files", {})
            exe_hash = data.get("ExeHash")
            if data.get("Mode") != "Active" or exe_hash not in SUPPORTED_BUILDS or set(files) != set(names):
                raise BridgeError("invalid_install_manifest")
            if self._hash(self.game_exe) != exe_hash:
                raise BridgeError("exe_hash_mismatch")
            for key, filename in names.items():
                value = files[key]
                if not isinstance(value, str) or len(value) != 64 or any(c not in "0123456789ABCDEF" for c in value):
                    raise BridgeError("invalid_install_manifest")
                if self._hash(self.game_exe.parent / filename) != value:
                    raise BridgeError("installation_hash_mismatch")
            return exe_hash, files["Core"]
        except (OSError, ValueError, TypeError, AttributeError):
            raise BridgeError("installation_unavailable") from None

    def install(self) -> str:
        return self.install_identity()[1]

    def discover_pid(self) -> int:
        candidates = self.api.processes_named(self.game_exe.name)
        if not candidates:
            raise BridgeError("game_not_running")
        if len(candidates) != 1:
            raise BridgeError("ambiguous_game_process")
        return candidates[0]

    def verified_process(self, pid: int, expected: Identity | None = None):
        exe_hash, core_hash = self.install_identity()
        handle, path, creation = self.api.process(pid)
        try:
            if normalized_path(path) != normalized_path(self.game_exe):
                raise BridgeError("process_path_mismatch")
            modules = self.api.core_module_paths(pid)
            if len(modules) != 1 or normalized_path(modules[0]) != normalized_path(self.game_exe.parent / "EU5AccessCore.dll"):
                raise BridgeError("core_module_mismatch")
            result = Identity(pid, creation, exe_hash, core_hash)
            if expected is not None and result != expected:
                raise BridgeError("session_identity_changed")
            return handle, result
        except Exception:
            self.api.close(handle)
            raise

    def exchange(self, pid: int, request: bytes, expected: Identity | None = None):
        handle, identity = self.verified_process(pid, expected)
        try:
            def peer():
                if self.api.k.WaitForSingleObject(handle, 0) != 258:
                    raise BridgeError("process_exited")
                if request.split(b"\t")[3] == b"focus_game":
                    # One best-effort grant to this verified PID only. A refusal grants nothing;
                    # DLL still attempts once and reports its real fresh foreground result.
                    self.api.allow_foreground(pid)
            response = self.api.exchange(pid, request, validate_peer=peer)
            if self.api.k.WaitForSingleObject(handle, 0) != 258:
                raise BridgeError("process_exited", may_have_sent=True)
            return response, identity
        finally:
            self.api.close(handle)

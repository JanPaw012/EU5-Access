#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <wchar.h>

typedef DWORD (WINAPI *VersionSizeW)(LPCWSTR, LPDWORD);
typedef DWORD (WINAPI *VersionSizeA)(LPCSTR, LPDWORD);

int wmain(int argc, wchar_t **argv) {
    HMODULE proxy;
    WCHAR loaded[MAX_PATH], system[MAX_PATH];
    DWORD ignored = 0, size_w, size_a;
    VersionSizeW version_size_w;
    VersionSizeA version_size_a;
    union { FARPROC raw; VersionSizeW typed; } resolve_w;
    union { FARPROC raw; VersionSizeA typed; } resolve_a;
    int i;
    if (argc != 3) return 1;
    if (!SetEnvironmentVariableW(L"EU5ACCESS_TEST_MARKER", argv[2])) return 2;
    proxy = LoadLibraryW(argv[1]);
    if (!proxy) { printf("proxy load failed: %lu\n", GetLastError()); return 3; }
    if (GetModuleFileNameW(proxy, loaded, MAX_PATH) == 0 || _wcsicmp(loaded, argv[1]) != 0) return 4;
    resolve_w.raw = GetProcAddress(proxy, "GetFileVersionInfoSizeW");
    resolve_a.raw = GetProcAddress(proxy, "GetFileVersionInfoSizeA");
    version_size_w = resolve_w.typed;
    version_size_a = resolve_a.typed;
    if (!version_size_w || !version_size_a ||
        !GetProcAddress(proxy, "GetFileVersionInfoW") ||
        !GetProcAddress(proxy, "GetFileVersionInfoA") ||
        !GetProcAddress(proxy, "GetFileVersionInfoExW") ||
        !GetProcAddress(proxy, "VerQueryValueA") ||
        !GetProcAddress(proxy, "VerQueryValueW")) return 5;
    if (GetSystemDirectoryW(system, MAX_PATH) == 0) return 6;
    wcscat(system, L"\\kernel32.dll");
    size_w = version_size_w(system, &ignored);
    size_a = version_size_a("C:\\Windows\\System32\\kernel32.dll", &ignored);
    if (size_w == 0 || size_a == 0) return 7;
    for (i = 0; i < 30 && GetFileAttributesW(argv[2]) == INVALID_FILE_ATTRIBUTES; i++) Sleep(100);
    if (GetFileAttributesW(argv[2]) == INVALID_FILE_ATTRIBUTES) return 8;
    printf("Proxy VERSION.dll: original API and hidden host startup OK.\n");
    return 0;
}

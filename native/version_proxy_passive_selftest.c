#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <wchar.h>

typedef DWORD (WINAPI *VersionSizeW)(LPCWSTR, LPDWORD);
typedef DWORD (WINAPI *VersionSizeA)(LPCSTR, LPDWORD);

int wmain(int argc, wchar_t **argv) {
    HMODULE proxy;
    WCHAR loaded[MAX_PATH], system[MAX_PATH];
    DWORD ignored = 0;
    union { FARPROC raw; VersionSizeW typed; } resolve_w;
    union { FARPROC raw; VersionSizeA typed; } resolve_a;
    if (argc != 2) return 1;
    proxy = LoadLibraryW(argv[1]);
    if (!proxy) return 2;
    if (!GetModuleFileNameW(proxy, loaded, MAX_PATH) || _wcsicmp(loaded, argv[1]) != 0) return 3;
    resolve_w.raw = GetProcAddress(proxy, "GetFileVersionInfoSizeW");
    resolve_a.raw = GetProcAddress(proxy, "GetFileVersionInfoSizeA");
    if (!resolve_w.typed || !resolve_a.typed ||
        !GetProcAddress(proxy, "GetFileVersionInfoW") ||
        !GetProcAddress(proxy, "GetFileVersionInfoA") ||
        !GetProcAddress(proxy, "GetFileVersionInfoExW") ||
        !GetProcAddress(proxy, "VerQueryValueA") ||
        !GetProcAddress(proxy, "VerQueryValueW")) return 4;
    if (!GetSystemDirectoryW(system, MAX_PATH)) return 5;
    wcscat(system, L"\\kernel32.dll");
    if (!resolve_w.typed(system, &ignored) ||
        !resolve_a.typed("C:\\Windows\\System32\\kernel32.dll", &ignored)) return 6;
    FreeLibrary(proxy);
    puts("PASS: seven exports and genuine version API results");
    return 0;
}

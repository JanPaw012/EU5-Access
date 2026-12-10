/* Loads the real active proxy next to a harmless fake core. No EU5/NVDA. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <wchar.h>

typedef DWORD (WINAPI *VersionSizeW)(LPCWSTR, LPDWORD);

static DWORD marker_size(const WCHAR *path) {
    WIN32_FILE_ATTRIBUTE_DATA info;
    if (!GetFileAttributesExW(path, GetFileExInfoStandard, &info)) return 0;
    if (info.nFileSizeHigh) return MAXDWORD;
    return info.nFileSizeLow;
}

int wmain(int argc, wchar_t **argv) {
    WCHAR system_path[MAX_PATH];
    HMODULE proxy;
    DWORD ignored = 0;
    ULONGLONG started, elapsed;
    union { FARPROC raw; VersionSizeW typed; } version;
    unsigned i;
    if (argc != 4 || !SetEnvironmentVariableW(L"EU5ACCESS_TEST_MARKER", argv[2]) ||
        !SetEnvironmentVariableW(L"LOCALAPPDATA", argv[3])) return 1;
    if (GetFileAttributesW(argv[2]) != INVALID_FILE_ATTRIBUTES) return 2;
    proxy = LoadLibraryW(argv[1]);
    if (!proxy) return 3;
    /* Longer than the new delay: loading the proxy alone must not run core. */
    Sleep(2500);
    if (GetFileAttributesW(argv[2]) != INVALID_FILE_ATTRIBUTES) return 4;
    version.raw = GetProcAddress(proxy, "GetFileVersionInfoSizeW");
    if (!version.typed || !GetSystemDirectoryW(system_path, MAX_PATH)) return 5;
    wcscat(system_path, L"\\kernel32.dll");
    started = GetTickCount64();
    for (i = 0; i < 100; ++i)
        if (!version.typed(system_path, &ignored)) return 6;
    while (!marker_size(argv[2]) && GetTickCount64() - started < 6000)
        Sleep(20);
    elapsed = GetTickCount64() - started;
    if (marker_size(argv[2]) != 1 || elapsed < 1500 || elapsed >= 6000) return 7;
    /* Calls after completion must not start another core instance. */
    for (i = 0; i < 100; ++i)
        if (!version.typed(system_path, &ignored)) return 8;
    Sleep(2300);
    if (marker_size(argv[2]) != 1) return 9;
    /* Keep proxy loaded until process exit, as in EU5. */
    printf("PASS: active proxy starts one fake core only after API call, in %llu ms; forwarding retained\n",
           (unsigned long long)elapsed);
    return 0;
}

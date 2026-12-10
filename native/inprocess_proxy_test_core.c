/* Test-only replacement in an isolated build directory. No game/NVDA API. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

__declspec(dllexport) DWORD WINAPI EU5AccessAutoRun(void *unused) {
    WCHAR path[MAX_PATH];
    DWORD size, written;
    HANDLE file;
    const unsigned char marker = 1;
    (void)unused;
    size = GetEnvironmentVariableW(L"EU5ACCESS_TEST_MARKER", path, MAX_PATH);
    if (!size || size >= MAX_PATH) return 1;
    file = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ, NULL,
                       OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return 2;
    if (!WriteFile(file, &marker, sizeof(marker), &written, NULL) ||
        written != sizeof(marker)) {
        CloseHandle(file);
        return 3;
    }
    CloseHandle(file);
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved) {
    (void)module; (void)reason; (void)reserved;
    return TRUE;
}

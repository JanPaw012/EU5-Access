#define WIN32_LEAN_AND_MEAN
#include <windows.h>

int wmain(void) {
    WCHAR marker[MAX_PATH];
    DWORD length = GetEnvironmentVariableW(L"EU5ACCESS_TEST_MARKER", marker, MAX_PATH);
    HANDLE file;
    DWORD written;
    if (length == 0 || length >= MAX_PATH) return 1;
    file = CreateFileW(marker, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return 2;
    if (!WriteFile(file, "started", 7, &written, NULL) || written != 7) { CloseHandle(file); return 3; }
    CloseHandle(file);
    return 0;
}

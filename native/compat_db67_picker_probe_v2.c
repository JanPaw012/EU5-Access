/* Preserve v1 evidence; add the access right needed by identity_current. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static HANDLE pp_open_process(DWORD access,BOOL inherit,DWORD pid) {
    return OpenProcess(access|SYNCHRONIZE,inherit,pid);
}
#define OpenProcess pp_open_process
#include "compat_db67_picker_probe.c"

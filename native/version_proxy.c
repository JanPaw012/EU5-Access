/* EU5 Access startup proxy for the version.dll imported by the verified EU5 build.
 * Each export calls the genuine System32 version.dll. The accessibility host is
 * started on a separate thread, without waiting or loading another DLL in DllMain.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>

static HMODULE self_module;
static HMODULE system_version;
static INIT_ONCE real_once = INIT_ONCE_STATIC_INIT;

static BOOL CALLBACK load_system_version(PINIT_ONCE once, PVOID argument, PVOID *context) {
    WCHAR path[MAX_PATH];
    UINT length;
    (void)once; (void)argument; (void)context;
    length = GetSystemDirectoryW(path, MAX_PATH);
    if (length == 0 || length > MAX_PATH - 13) return TRUE;
    wcscpy(path + length, L"\\version.dll");
    system_version = LoadLibraryW(path);
    return TRUE;
}

static FARPROC original(const char *name) {
    if (!InitOnceExecuteOnce(&real_once, load_system_version, NULL, NULL) || !system_version) {
        SetLastError(ERROR_MOD_NOT_FOUND);
        return NULL;
    }
    FARPROC proc = GetProcAddress(system_version, name);
    if (!proc) SetLastError(ERROR_PROC_NOT_FOUND);
    return proc;
}

#define RESOLVE(FunctionType, export_name) \
    union { FARPROC raw; FunctionType typed; } resolved; \
    resolved.raw = original(export_name); \
    FunctionType function = resolved.typed

static DWORD WINAPI start_host(LPVOID unused) {
    WCHAR module[MAX_PATH], ini[MAX_PATH], host[MAX_PATH], command[MAX_PATH + 32];
    WCHAR *last_slash;
    STARTUPINFOW startup;
    PROCESS_INFORMATION process;
    DWORD length;
    (void)unused;
    Sleep(300);
    length = GetModuleFileNameW(self_module, module, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return 1;
    last_slash = wcsrchr(module, L'\\');
    if (!last_slash || last_slash - module > MAX_PATH - 27) return 2;
    wcscpy(last_slash + 1, L"EU5AccessAutostart.ini");
    wcscpy(ini, module);
    length = GetPrivateProfileStringW(L"EU5Access", L"Host", L"", host, MAX_PATH, ini);
    if (length == 0 || length >= MAX_PATH - 1 || GetFileAttributesW(host) == INVALID_FILE_ATTRIBUTES) return 3;
    if (swprintf(command, MAX_PATH + 32, L"\"%ls\" --startup", host) < 0) return 4;
    ZeroMemory(&startup, sizeof(startup));
    ZeroMemory(&process, sizeof(process));
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    if (!CreateProcessW(host, command, NULL, NULL, FALSE, CREATE_NO_WINDOW,
                        NULL, NULL, &startup, &process)) return 5;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        HANDLE worker;
        self_module = module;
        DisableThreadLibraryCalls(module);
        worker = CreateThread(NULL, 0, start_host, NULL, 0, NULL);
        if (worker) CloseHandle(worker);
    }
    return TRUE;
}

__declspec(dllexport) DWORD WINAPI GetFileVersionInfoSizeA(LPCSTR file, LPDWORD handle) {
    typedef DWORD (WINAPI *Function)(LPCSTR, LPDWORD);
    RESOLVE(Function, "GetFileVersionInfoSizeA");
    return function ? function(file, handle) : 0;
}

__declspec(dllexport) DWORD WINAPI GetFileVersionInfoSizeW(LPCWSTR file, LPDWORD handle) {
    typedef DWORD (WINAPI *Function)(LPCWSTR, LPDWORD);
    RESOLVE(Function, "GetFileVersionInfoSizeW");
    return function ? function(file, handle) : 0;
}

__declspec(dllexport) BOOL WINAPI GetFileVersionInfoA(LPCSTR file, DWORD handle, DWORD length, LPVOID data) {
    typedef BOOL (WINAPI *Function)(LPCSTR, DWORD, DWORD, LPVOID);
    RESOLVE(Function, "GetFileVersionInfoA");
    return function ? function(file, handle, length, data) : FALSE;
}

__declspec(dllexport) BOOL WINAPI GetFileVersionInfoW(LPCWSTR file, DWORD handle, DWORD length, LPVOID data) {
    typedef BOOL (WINAPI *Function)(LPCWSTR, DWORD, DWORD, LPVOID);
    RESOLVE(Function, "GetFileVersionInfoW");
    return function ? function(file, handle, length, data) : FALSE;
}

__declspec(dllexport) BOOL WINAPI GetFileVersionInfoExW(DWORD flags, LPCWSTR file, DWORD handle, DWORD length, LPVOID data) {
    typedef BOOL (WINAPI *Function)(DWORD, LPCWSTR, DWORD, DWORD, LPVOID);
    RESOLVE(Function, "GetFileVersionInfoExW");
    return function ? function(flags, file, handle, length, data) : FALSE;
}

__declspec(dllexport) BOOL WINAPI VerQueryValueA(LPCVOID block, LPCSTR subblock, LPVOID *buffer, PUINT length) {
    typedef BOOL (WINAPI *Function)(LPCVOID, LPCSTR, LPVOID *, PUINT);
    RESOLVE(Function, "VerQueryValueA");
    return function ? function(block, subblock, buffer, length) : FALSE;
}

__declspec(dllexport) BOOL WINAPI VerQueryValueW(LPCVOID block, LPCWSTR subblock, LPVOID *buffer, PUINT length) {
    typedef BOOL (WINAPI *Function)(LPCVOID, LPCWSTR, LPVOID *, PUINT);
    RESOLVE(Function, "VerQueryValueW");
    return function ? function(block, subblock, buffer, length) : FALSE;
}

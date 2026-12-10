/* VERSION.dll forwarding for the verified EU5 build. Passive mode only
 * forwards; active mode starts an in-process worker after a normal API call.
 * Neither mode starts a helper process or performs work in DllMain.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>

static INIT_ONCE real_once = INIT_ONCE_STATIC_INIT;
static HMODULE system_version;

#ifdef EU5_ACTIVE
static INIT_ONCE worker_once = INIT_ONCE_STATIC_INIT;
static HMODULE self_module;
static ULONGLONG worker_requested_tick;
#define EU5_CORE_DELAY_MS 2000u

/* A short per-process trace, written only from the worker. No I/O is added
 * to the forwarding API call or DllMain. Failure never gates startup. */
static void proxy_trace(const WCHAR *stage) {
    WCHAR directory[MAX_PATH], path[MAX_PATH], line[256];
    SYSTEMTIME utc;
    HANDLE file;
    DWORD size, written;
    BOOL created;
    int used;
    size = GetEnvironmentVariableW(L"LOCALAPPDATA", directory, MAX_PATH);
    if (!size || size >= MAX_PATH - 64u) return;
    wcscat(directory, L"\\EU5Access");
    if (!CreateDirectoryW(directory, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return;
    used = swprintf(path, MAX_PATH, L"%ls\\startup-%lu.txt", directory,
                    (unsigned long)GetCurrentProcessId());
    if (used <= 0 || used >= MAX_PATH) return;
    GetSystemTime(&utc);
    used = swprintf(line, sizeof(line) / sizeof(line[0]),
        L"%04u-%02u-%02uT%02u:%02u:%02u.%03uZ %ls elapsed_ms=%llu delay_ms=%u\r\n",
        (unsigned)utc.wYear, (unsigned)utc.wMonth, (unsigned)utc.wDay,
        (unsigned)utc.wHour, (unsigned)utc.wMinute, (unsigned)utc.wSecond,
        (unsigned)utc.wMilliseconds, stage,
        (unsigned long long)(GetTickCount64() - worker_requested_tick),
        EU5_CORE_DELAY_MS);
    if (used <= 0 || used >= (int)(sizeof(line) / sizeof(line[0]))) return;
    file = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ, NULL,
                       OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return;
    created = GetLastError() != ERROR_ALREADY_EXISTS;
    if (created) {
        const WCHAR bom = 0xFEFF;
        WriteFile(file, &bom, sizeof(bom), &written, NULL);
    }
    WriteFile(file, line, (DWORD)(used * sizeof(WCHAR)), &written, NULL);
    CloseHandle(file);
}

static void proxy_status(const WCHAR *message) {
    WCHAR directory[MAX_PATH], path[MAX_PATH];
    DWORD size, written;
    HANDLE file;
    const WCHAR bom = 0xFEFF;
    size = GetEnvironmentVariableW(L"LOCALAPPDATA", directory, MAX_PATH);
    if (!size || size > MAX_PATH - 48) return;
    wcscat(directory, L"\\EU5Access");
    CreateDirectoryW(directory, NULL);
    wcscpy(path, directory);
    wcscat(path, L"\\inprocess-proxy.txt");
    file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return;
    WriteFile(file, &bom, sizeof(bom), &written, NULL);
    WriteFile(file, message, (DWORD)(wcslen(message) * sizeof(WCHAR)), &written, NULL);
    CloseHandle(file);
}

static DWORD WINAPI run_core(LPVOID unused) {
    WCHAR path[MAX_PATH], *last_slash;
    HMODULE core;
    FARPROC export_address;
    union { FARPROC raw; DWORD (WINAPI *typed)(void *); } run;
    (void)unused;
    /* Never do scanning or LoadLibrary in DllMain or in a version API call. */
    proxy_trace(L"worker_started");
    proxy_status(L"Wątek uruchomiony w procesie gry. Krótkie oczekiwanie przed odczytem korzeni.");
    Sleep(EU5_CORE_DELAY_MS);
    if (!GetModuleFileNameW(self_module, path, MAX_PATH)) {
        proxy_status(L"Nie odczytano ścieżki proxy.");
        return 1;
    }
    last_slash = wcsrchr(path, L'\\');
    if (!last_slash || last_slash - path > MAX_PATH - 22) {
        proxy_status(L"Nie ustalono katalogu proxy.");
        return 2;
    }
    wcscpy(last_slash + 1, L"EU5AccessCore.dll");
    proxy_trace(L"core_load_begin");
    core = LoadLibraryW(path);
    if (!core) {
        proxy_status(L"Nie załadowano EU5AccessCore.dll.");
        return 3;
    }
    proxy_trace(L"core_loaded");
    proxy_status(L"EU5AccessCore.dll załadowana w procesie gry.");
    export_address = GetProcAddress(core, "EU5AccessAutoRun");
    run.raw = export_address;
    if (run.typed) {
        proxy_trace(L"core_run_begin");
        run.typed(NULL);
        proxy_trace(L"core_run_end");
    }
    FreeLibrary(core);
    return export_address ? 0 : 4;
}

static BOOL CALLBACK start_worker(PINIT_ONCE once, PVOID argument, PVOID *context) {
    HANDLE thread;
    (void)once; (void)argument; (void)context;
    worker_requested_tick = GetTickCount64();
    thread = CreateThread(NULL, 0, run_core, NULL, 0, NULL);
    if (thread) CloseHandle(thread);
    return thread != NULL;
}

static void maybe_start(void) {
    InitOnceExecuteOnce(&worker_once, start_worker, NULL, NULL);
}
#define FINISH(type, expression) do { type answer = (expression); maybe_start(); return answer; } while (0)
#else
#define FINISH(type, expression) do { type answer = (expression); return answer; } while (0)
#endif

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
    FARPROC proc;
    if (!InitOnceExecuteOnce(&real_once, load_system_version, NULL, NULL) || !system_version) {
        SetLastError(ERROR_MOD_NOT_FOUND);
        return NULL;
    }
    proc = GetProcAddress(system_version, name);
    if (!proc) SetLastError(ERROR_PROC_NOT_FOUND);
    return proc;
}

#define RESOLVE(FunctionType, export_name) \
    union { FARPROC raw; FunctionType typed; } resolved; \
    resolved.raw = original(export_name); \
    FunctionType function = resolved.typed

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
#ifdef EU5_ACTIVE
        self_module = module;
#endif
        DisableThreadLibraryCalls(module);
    }
    return TRUE;
}

__declspec(dllexport) DWORD WINAPI GetFileVersionInfoSizeA(LPCSTR file, LPDWORD handle) {
    typedef DWORD (WINAPI *Function)(LPCSTR, LPDWORD);
    RESOLVE(Function, "GetFileVersionInfoSizeA");
    FINISH(DWORD, function ? function(file, handle) : 0);
}

__declspec(dllexport) DWORD WINAPI GetFileVersionInfoSizeW(LPCWSTR file, LPDWORD handle) {
    typedef DWORD (WINAPI *Function)(LPCWSTR, LPDWORD);
    RESOLVE(Function, "GetFileVersionInfoSizeW");
    FINISH(DWORD, function ? function(file, handle) : 0);
}

__declspec(dllexport) BOOL WINAPI GetFileVersionInfoA(LPCSTR file, DWORD handle, DWORD length, LPVOID data) {
    typedef BOOL (WINAPI *Function)(LPCSTR, DWORD, DWORD, LPVOID);
    RESOLVE(Function, "GetFileVersionInfoA");
    FINISH(BOOL, function ? function(file, handle, length, data) : FALSE);
}

__declspec(dllexport) BOOL WINAPI GetFileVersionInfoW(LPCWSTR file, DWORD handle, DWORD length, LPVOID data) {
    typedef BOOL (WINAPI *Function)(LPCWSTR, DWORD, DWORD, LPVOID);
    RESOLVE(Function, "GetFileVersionInfoW");
    FINISH(BOOL, function ? function(file, handle, length, data) : FALSE);
}

__declspec(dllexport) BOOL WINAPI GetFileVersionInfoExW(DWORD flags, LPCWSTR file, DWORD handle, DWORD length, LPVOID data) {
    typedef BOOL (WINAPI *Function)(DWORD, LPCWSTR, DWORD, DWORD, LPVOID);
    RESOLVE(Function, "GetFileVersionInfoExW");
    FINISH(BOOL, function ? function(flags, file, handle, length, data) : FALSE);
}

__declspec(dllexport) BOOL WINAPI VerQueryValueA(LPCVOID block, LPCSTR subblock, LPVOID *buffer, PUINT length) {
    typedef BOOL (WINAPI *Function)(LPCVOID, LPCSTR, LPVOID *, PUINT);
    RESOLVE(Function, "VerQueryValueA");
    FINISH(BOOL, function ? function(block, subblock, buffer, length) : FALSE);
}

__declspec(dllexport) BOOL WINAPI VerQueryValueW(LPCVOID block, LPCWSTR subblock, LPVOID *buffer, PUINT length) {
    typedef BOOL (WINAPI *Function)(LPCVOID, LPCWSTR, LPVOID *, PUINT);
    RESOLVE(Function, "VerQueryValueW");
    FINISH(BOOL, function ? function(block, subblock, buffer, length) : FALSE);
}

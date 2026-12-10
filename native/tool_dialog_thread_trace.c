/* Temporary debugger observation of native Cancel/OnClick/OK/Close routes. No game code writes,
 * function calls or synthetic input. Hardware breakpoint registers are restored.
 */
#define main read_probe_main
#include "tool_dialog_probe.c"
#undef main
typedef struct TraceThread { HANDLE handle; DWORD id; CONTEXT original; } TraceThread;
static TraceThread trace_threads[256];
static unsigned trace_count;
static DWORD window_thread;
static HWND game_window;
static HANDLE fixture_trigger;
static uintptr_t trace_functions[4];
static unsigned route_hits[4];
static DWORD route_threads[4];
static int32_t traced_cancel_index = INT32_MIN;
static BOOL close_observed;

static BOOL CALLBACK find_window(HWND window, LPARAM param) {
    DWORD pid = 0;
    DWORD tid = GetWindowThreadProcessId(window, &pid);
    if (pid == (DWORD)param && IsWindowVisible(window) && !GetWindow(window, GW_OWNER)) {
        if (game_window) { window_thread = 0; return FALSE; }
        game_window = window;
        window_thread = tid;
    }
    return TRUE;
}

static BOOL arm_thread(HANDLE handle, DWORD id) {
    CONTEXT context;
    HANDLE owned = NULL;
    for (unsigned i = 0; i < trace_count; ++i) if (trace_threads[i].id == id) return TRUE;
    if (trace_count == 256u) return FALSE;
    ZeroMemory(&context, sizeof(context));
    context.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    if (!GetThreadContext(handle, &context) || (context.Dr7 & 0xFFu)) return FALSE;
    /* Debug-event process/thread handles belong to Windows. Keep our own copy. */
    if (!DuplicateHandle((HANDLE)(LONG_PTR)-1, handle, (HANDLE)(LONG_PTR)-1, &owned,
                         0, FALSE, DUPLICATE_SAME_ACCESS)) return FALSE;
    trace_threads[trace_count].handle = owned;
    trace_threads[trace_count].id = id;
    trace_threads[trace_count].original = context;
    context.Dr0 = trace_functions[0];
    context.Dr1 = trace_functions[1];
    context.Dr2 = trace_functions[2];
    context.Dr3 = trace_functions[3];
    context.Dr6 = 0;
    context.Dr7 = (context.Dr7 & ~0xFFFF00FFULL) | 0x55u;
    if (!SetThreadContext(handle, &context)) { CloseHandle(owned); return FALSE; }
    ++trace_count;
    return TRUE;
}

static BOOL restore_threads(BOOL debugger_stopped) {
    BOOL okay = TRUE;
    for (unsigned i = 0; i < trace_count; ++i) {
        TraceThread *thread = &trace_threads[i];
        DWORD status = 0;
        BOOL suspended = FALSE;
        CONTEXT context = thread->original;
        if (!GetExitCodeThread(thread->handle, &status) || status != STILL_ACTIVE) continue;
        if (!debugger_stopped) {
            if (SuspendThread(thread->handle) == (DWORD)-1) { okay = FALSE; continue; }
            suspended = TRUE;
        }
        context.ContextFlags = CONTEXT_DEBUG_REGISTERS;
        if (!SetThreadContext(thread->handle, &context)) okay = FALSE;
        if (suspended && ResumeThread(thread->handle) == (DWORD)-1) okay = FALSE;
    }
    return okay;
}

static int trace_callback(DWORD pid) {
    DEBUG_EVENT event;
    ULONGLONG started;
    BOOL finished = FALSE, armed = FALSE, observed = FALSE, restored = FALSE;
    DWORD actual_thread = 0;
    uintptr_t actual_this = 0, caller = 0;
    if (!DebugActiveProcess(pid)) { printf("DEBUG_ATTACH_FAILED error=%lu\n", (unsigned long)GetLastError()); return 6; }
    if (!DebugSetProcessKillOnExit(FALSE)) {
        DebugActiveProcessStop(pid);
        printf("DEBUG_NONKILL_POLICY_FAILED\n");
        return 7;
    }
    started = GetTickCount64();
    while (!finished && GetTickCount64()-started < 120000u) {
        DWORD continuation = DBG_CONTINUE;
        if (!WaitForDebugEvent(&event, 100u)) continue;
        switch (event.dwDebugEventCode) {
        case CREATE_PROCESS_DEBUG_EVENT:
            if (event.u.CreateProcessInfo.hFile) CloseHandle(event.u.CreateProcessInfo.hFile);
            if (!arm_thread(event.u.CreateProcessInfo.hThread, event.dwThreadId)) {
                finished = TRUE;
            }
            break;
        case CREATE_THREAD_DEBUG_EVENT:
            if (!arm_thread(event.u.CreateThread.hThread, event.dwThreadId)) {
                finished = TRUE;
            }
            break;
        case LOAD_DLL_DEBUG_EVENT:
            if (event.u.LoadDll.hFile) CloseHandle(event.u.LoadDll.hFile);
            break;
        case EXIT_THREAD_DEBUG_EVENT:
            for (unsigned i = 0; i < trace_count; ++i) if (trace_threads[i].id == event.dwThreadId) {
                CloseHandle(trace_threads[i].handle);
                trace_threads[i] = trace_threads[--trace_count];
                break;
            }
            break;
        case EXCEPTION_DEBUG_EVENT:
            if (event.u.Exception.ExceptionRecord.ExceptionCode == EXCEPTION_BREAKPOINT && !armed) {
                armed = TRUE;
                printf("TRACE_READY routes=OK,Cancel,CloseWindow,OnClick threads=%u window_thread=%lu callback=%llx timeout_seconds=120; press Escape normally\n",
                       trace_count, (unsigned long)window_thread, (unsigned long long)observed_callback);
                fflush(stdout);
                if (fixture_trigger) SetEvent(fixture_trigger);
            } else if (event.u.Exception.ExceptionRecord.ExceptionCode == EXCEPTION_SINGLE_STEP) {
                TraceThread *thread = NULL;
                CONTEXT context;
                for (unsigned i = 0; i < trace_count; ++i)
                    if (trace_threads[i].id == event.dwThreadId) thread = &trace_threads[i];
                ZeroMemory(&context, sizeof(context));
                context.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER | CONTEXT_DEBUG_REGISTERS;
                int slot = -1;
                if (thread && GetThreadContext(thread->handle, &context)) {
                    for (unsigned k=0; k<4; ++k)
                        if ((context.Dr6 & (1u << k)) && context.Rip == trace_functions[k]) slot = (int)k;
                }
                if (slot >= 0) {
                    uintptr_t object = (uintptr_t)context.Rcx, return_address = 0;
                    BOOL match = FALSE;
                    read_exact((uintptr_t)context.Rsp, &return_address, 8);
                    if (slot == 0) match = object == observed_callback;
                    if (slot == 2) match = object == observed_window;
                    if (slot == 3) match = object == observed_model;
                    if (slot == 1) {
                        uintptr_t vector = 0, window = 0;
                        int32_t count = 0, cancel_index = 0;
                        if (read_exact(object+0x10u, &vector, 8) &&
                            read_exact(object+0x1Cu, &count, 4) &&
                            read_exact(object+0x2Cu, &cancel_index, 4) &&
                            read_exact(object+0x30u, &window, 8) &&
                            vector == observed_model && count == 1 && window == observed_window) {
                            match = TRUE;
                            traced_cancel_index = cancel_index;
                        }
                    }
                    printf("ROUTE_HIT slot=%d object=%llx matches=%d thread=%lu window_thread=%lu caller_rva=%llx cancel_index=%ld\n",
                           slot, (unsigned long long)object, match, (unsigned long)event.dwThreadId,
                           (unsigned long)window_thread, (unsigned long long)(return_address-target_base),
                           (long)traced_cancel_index);
                    if (match) {
                        ++route_hits[slot];
                        route_threads[slot] = event.dwThreadId;
                        if (slot == 0) observed = TRUE;
                        if (slot == 2) {
                            close_observed = TRUE;
                            actual_this = object;
                            actual_thread = event.dwThreadId;
                            caller = return_address;
                            finished = TRUE;
                        }
                    }
                    /* Resume past the current execution breakpoint once. */
                    context.EFlags |= 0x10000u;
                    context.Dr6 = 0;
                    if (!SetThreadContext(thread->handle, &context)) finished = TRUE;
                    fflush(stdout);
                } else continuation = DBG_EXCEPTION_NOT_HANDLED;
            } else continuation = DBG_EXCEPTION_NOT_HANDLED;
            break;
        case EXIT_PROCESS_DEBUG_EVENT:
            finished = TRUE;
            break;
        default: break;
        }
        if (finished) restored = restore_threads(TRUE);
        if (!ContinueDebugEvent(event.dwProcessId, event.dwThreadId, continuation)) {
            finished = TRUE;
            if (!restored) restored = restore_threads(FALSE);
        }
    }
    if (!restored) restored = restore_threads(FALSE);
    BOOL detached = DebugActiveProcessStop(pid);
    DWORD detach_error = detached ? 0 : GetLastError();
    for (unsigned i = 0; i < trace_count; ++i) CloseHandle(trace_threads[i].handle);
    printf("TRACE_DONE elapsed_ms=%llu ok_seen=%d close_this=%llx actual_thread=%lu window_thread=%lu same_thread=%d caller_rva=%llx restored=%d detached=%d detach_error=%lu\n",
           (unsigned long long)(GetTickCount64()-started),
           observed, (unsigned long long)actual_this, (unsigned long)actual_thread,
           (unsigned long)window_thread, close_observed && actual_thread == window_thread,
           caller ? (unsigned long long)(caller-target_base) : 0ULL, restored, detached, (unsigned long)detach_error);
    fflush(stdout);
    printf("ROUTE_SUMMARY ok=%u cancel=%u close=%u onclick=%u cancel_index=%ld close_thread=%lu\n",
           route_hits[0], route_hits[1], route_hits[2], route_hits[3], (long)traced_cancel_index,
           (unsigned long)actual_thread);
    return close_observed && restored && detached ? 0 : 8;
}

static volatile LONG fixture_called;
static unsigned char fixture_model[0x50], fixture_object[0x50], fixture_window[8], fixture_dialog[0x38];
__attribute__((noinline)) static void WINAPI fixture_close(void *object) {
    if (object == fixture_window) InterlockedExchange(&fixture_called, 1);
}
__attribute__((noinline)) static void WINAPI fixture_callback(void *object) {
    if (object == fixture_object) fixture_close(fixture_window);
}
__attribute__((noinline)) static void WINAPI fixture_onclick(void *model) {
    if (model == fixture_model) fixture_callback(fixture_object);
}
__attribute__((noinline)) static void WINAPI fixture_cancel(void *dialog) {
    /* Exercise a non-final route event before the OnClick/callback/Close chain. */
    if (dialog == fixture_dialog) InterlockedExchange(&fixture_called, 0);
}

static int fixture_target(const char *name) {
    HANDLE trigger = OpenEventA(SYNCHRONIZE, FALSE, name);
    if (!trigger) return 10;
    uintptr_t fixture_vector = (uintptr_t)fixture_model, fixture_owner = (uintptr_t)fixture_window;
    int32_t fixture_count = 1;
    memcpy(fixture_dialog+0x10, &fixture_vector, 8);
    memcpy(fixture_dialog+0x1C, &fixture_count, 4);
    memcpy(fixture_dialog+0x30, &fixture_owner, 8);
    printf("FIXTURE_READY %lu %llx %llx %llx %llx %llx %llx %llx\n", (unsigned long)GetCurrentThreadId(),
           (unsigned long long)(uintptr_t)fixture_callback,
           (unsigned long long)(uintptr_t)fixture_cancel,
           (unsigned long long)(uintptr_t)fixture_close,
           (unsigned long long)(uintptr_t)fixture_onclick,
           (unsigned long long)(uintptr_t)fixture_object,
           (unsigned long long)(uintptr_t)fixture_model,
           (unsigned long long)(uintptr_t)fixture_window);
    fflush(stdout);
    if (WaitForSingleObject(trigger, 15000u) != WAIT_OBJECT_0) { CloseHandle(trigger); return 11; }
    fixture_cancel(fixture_dialog);
    fixture_onclick(fixture_model);
    Sleep(100u);
    CloseHandle(trigger);
    return fixture_called ? 0 : 12;
}

static int self_test(void) {
    WCHAR path[MAX_PATH], command[MAX_PATH+128];
    char event_name[80], line[240] = {0};
    STARTUPINFOW startup;
    PROCESS_INFORMATION child;
    SECURITY_ATTRIBUTES security = {sizeof(security), NULL, TRUE};
    HANDLE output_read = NULL, output_write = NULL;
    DWORD got, index = 0, tid = 0, child_exit = 99;
    unsigned long long function[4] = {0}, object = 0, model = 0, window = 0;
    /* This fixture intentionally uses the real host API, not target_path. */
    typedef DWORD (WINAPI *ModulePath)(HMODULE, LPWSTR, DWORD);
    ModulePath module_path = (ModulePath)(uintptr_t)GetProcAddress(GetModuleHandleA("kernel32.dll"), "GetModuleFileNameW");
    if (!module_path || !module_path(NULL, path, MAX_PATH)) return 20;
    snprintf(event_name, sizeof(event_name), "Local\\EU5AccessTraceSelfTest_%lu", (unsigned long)GetCurrentProcessId());
    fixture_trigger = CreateEventA(NULL, TRUE, FALSE, event_name);
    if (!fixture_trigger || !CreatePipe(&output_read, &output_write, &security, 0) ||
        !SetHandleInformation(output_read, HANDLE_FLAG_INHERIT, 0)) return 21;
    ZeroMemory(&startup, sizeof(startup));
    ZeroMemory(&child, sizeof(child));
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    startup.hStdOutput = output_write;
    startup.hStdError = output_write;
    startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    swprintf(command, sizeof(command)/sizeof(command[0]), L"\"%ls\" --fixture-target %hs", path, event_name);
    if (!CreateProcessW(path, command, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &startup, &child)) return 22;
    CloseHandle(output_write);
    while (index < sizeof(line)-1u && ReadFile(output_read, line+index, 1, &got, NULL) && got == 1u) {
        if (line[index++] == '\n') break;
    }
    line[index] = 0;
    if (sscanf(line, "FIXTURE_READY %lu %llx %llx %llx %llx %llx %llx %llx", &tid,
               &function[0], &function[1], &function[2], &function[3], &object, &model, &window) != 8) return 23;
    window_thread = tid;
    for (unsigned k=0; k<4; ++k) trace_functions[k] = (uintptr_t)function[k];
    observed_callback = (uintptr_t)object;
    observed_model = (uintptr_t)model;
    observed_window = (uintptr_t)window;
    target_handle = child.hProcess;
    int result = trace_callback(child.dwProcessId);
    SetEvent(fixture_trigger);
    if (WaitForSingleObject(child.hProcess, 16000u) != WAIT_OBJECT_0 ||
        !GetExitCodeProcess(child.hProcess, &child_exit)) result = 24;
    CloseHandle(output_read);
    CloseHandle(child.hThread);
    CloseHandle(child.hProcess);
    CloseHandle(fixture_trigger);
    fixture_trigger = NULL;
    BOOL all_routes = route_hits[0] == 1 && route_hits[1] == 1 && route_hits[2] == 1 && route_hits[3] == 1;
    for (unsigned k=0; k<4; ++k) all_routes = all_routes && route_threads[k] == window_thread;
    printf("SELFTEST all_four_routes_and_restore=%d fixture_exit=%lu\n", result == 0 && all_routes, (unsigned long)child_exit);
    return result == 0 && child_exit == 0 && all_routes ? 0 : 25;
}

int main(int argc, char **argv) {
    DWORD pid;
    MODULEENTRY32W module;
    HANDLE snapshot;
    Found found;
    Tester tester, current;
    if (argc == 3 && strcmp(argv[1], "--fixture-target") == 0) return fixture_target(argv[2]);
    if (argc == 2 && strcmp(argv[1], "--self-test") == 0) return self_test();
    if (argc != 2 || !(pid = (DWORD)strtoul(argv[1], NULL, 10))) return 1;
    target_handle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ | SYNCHRONIZE, FALSE, pid);
    if (!target_handle) return 2;
    snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    ZeroMemory(&module, sizeof(module));
    module.dwSize = sizeof(module);
    if (snapshot == INVALID_HANDLE_VALUE || !Module32FirstW(snapshot, &module) ||
        _wcsicmp(module.szModule, L"eu5.exe")) return 3;
    target_base = (uintptr_t)module.modBaseAddr;
    trace_functions[0] = target_base+0x311AB70u;
    trace_functions[1] = target_base+0x30FF9E0u;
    trace_functions[2] = target_base+0x30DAF70u;
    trace_functions[3] = target_base+0x3106740u;
    CloseHandle(snapshot);
    if (!exact_game_hash()) return 4;
    ULONGLONG discovery_started = GetTickCount64();
    BOOL tester_found = FALSE;
    while (GetTickCount64()-discovery_started < 90000u &&
           WaitForSingleObject(target_handle, 0) == WAIT_TIMEOUT) {
        ZeroMemory(&found, sizeof(found));
        if (discover_gui_dialogs_from_roots(&found) && find_tester(&found, &tester) &&
            gui_roots_match_found(&found) && tester_context(&found, &tester, &current)) {
            tester_found = TRUE;
            break;
        }
        Sleep(100u);
    }
    if (!tester_found || !report_tester(&found, &tester) || !observed_model ||
        !observed_callback || !tester_context(&found, &tester, &current)) {
        printf("TRACE_REFUSED_NO_VERIFIED_MODEL\n");
        CloseHandle(target_handle);
        return 5;
    }
    EnumWindows(find_window, (LPARAM)pid);
    if (!game_window || !window_thread) return 5;
    int result = trace_callback(pid);
    if (result == 0) {
        ULONGLONG started = GetTickCount64();
        BOOL menu_seen = FALSE;
        while (GetTickCount64()-started < 5000u) {
            Menu menu = {0};
            if (discover_gui_from_roots(&menu.found, NULL) && tool_dialogs_empty(&menu.found) &&
                build_menu_from_found(&menu)) { menu_seen = TRUE; break; }
            Sleep(100u);
        }
        printf("AFTER_NATIVE_WINDOW_CLOSE menu_recognized=%d\n", menu_seen);
    }
    CloseHandle(target_handle);
    return result;
}

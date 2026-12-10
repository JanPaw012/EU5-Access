/* EU5 Access: minimal, read-only in-process window-state probe.
 * No game hooks, input, arbitrary memory-read command, or screen-reader code.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CONFIG_MAGIC 0x45553541u
#define CONFIG_VERSION 1u

typedef struct Eu5AccessConfig {
    uint32_t magic;
    uint32_t version;
    uint32_t pid;
    uint32_t reserved;
    uint64_t settings_address;
    uint64_t settings_vtable;
    uint64_t settings_parent;
    uint64_t achievements_address;
    uint64_t achievements_vtable;
    uint64_t achievements_parent;
} Eu5AccessConfig;

static HMODULE self_module;

static int valid_address(uint64_t address) {
    return address >= 0x10000u && address <= 0x00007FFFFFFFFFFFULL && (address & 7u) == 0;
}

static int read_window(uint64_t address, uint64_t vtable, uint64_t parent, uint32_t *state) {
    unsigned char bytes[0xF8];
    SIZE_T count = 0;
    uint64_t actual_vtable = 0, actual_parent = 0;
    if (!valid_address(address) || !valid_address(vtable) || !valid_address(parent)) return 0;
    if (!ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(uintptr_t)address,
                           bytes, sizeof(bytes), &count) || count != sizeof(bytes)) return 0;
    memcpy(&actual_vtable, bytes, sizeof(actual_vtable));
    memcpy(&actual_parent, bytes + 0xF0, sizeof(actual_parent));
    if (actual_vtable != vtable || actual_parent != parent) return 0;
    memcpy(state, bytes + 0xD8, sizeof(*state));
    return 1;
}

static int stable_states(const Eu5AccessConfig *config, uint32_t *settings, uint32_t *achievements) {
    uint32_t s1 = 0, a1 = 0, s2 = 0, a2 = 0;
    if (!read_window(config->settings_address, config->settings_vtable,
                     config->settings_parent, &s1) ||
        !read_window(config->achievements_address, config->achievements_vtable,
                     config->achievements_parent, &a1)) return 0;
    Sleep(20);
    if (!read_window(config->settings_address, config->settings_vtable,
                     config->settings_parent, &s2) ||
        !read_window(config->achievements_address, config->achievements_vtable,
                     config->achievements_parent, &a2) || s1 != s2 || a1 != a2) return 0;
    *settings = s2;
    *achievements = a2;
    return 1;
}

/* The loader invokes this export in a new thread after LoadLibraryW completes. */
__declspec(dllexport) DWORD WINAPI EU5AccessStart(void *parameter) {
    Eu5AccessConfig config;
    SIZE_T copied = 0;
    WCHAR pipe_name[100];
    HANDLE pipe;
    int stop = 0;
    if (!parameter || !ReadProcessMemory(GetCurrentProcess(), parameter,
                                         &config, sizeof(config), &copied) || copied != sizeof(config)) return 1;
    if (config.magic != CONFIG_MAGIC || config.version != CONFIG_VERSION ||
        config.pid != GetCurrentProcessId() || config.reserved != 0 ||
        !valid_address(config.settings_address) || !valid_address(config.achievements_address) ||
        config.settings_address == config.achievements_address ||
        config.settings_parent != config.achievements_parent ||
        !valid_address(config.settings_parent)) return 2;
    swprintf(pipe_name, sizeof(pipe_name) / sizeof(pipe_name[0]),
             L"\\\\.\\pipe\\EU5Access-%lu", (unsigned long)config.pid);
    pipe = CreateNamedPipeW(pipe_name, PIPE_ACCESS_DUPLEX | FILE_FLAG_FIRST_PIPE_INSTANCE,
                            PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
                            1, 128, 128, 0, NULL);
    if (pipe == INVALID_HANDLE_VALUE) return 3;
    while (!stop) {
        char request[32] = {0};
        char response[128] = {0};
        DWORD received = 0, sent = 0;
        BOOL connected = ConnectNamedPipe(pipe, NULL) ? TRUE : GetLastError() == ERROR_PIPE_CONNECTED;
        if (!connected) continue;
        if (ReadFile(pipe, request, sizeof(request) - 1, &received, NULL)) {
            request[received] = '\0';
            if (strcmp(request, "PING") == 0) {
                snprintf(response, sizeof(response), "OK version=1 pid=%lu", (unsigned long)config.pid);
            } else if (strcmp(request, "READ") == 0) {
                uint32_t settings = 0, achievements = 0;
                if (stable_states(&config, &settings, &achievements))
                    snprintf(response, sizeof(response), "OK settings=%08X achievements=%08X",
                             settings, achievements);
                else snprintf(response, sizeof(response), "ERROR window_identity_or_unstable_state");
            } else if (strcmp(request, "STOP") == 0) {
                snprintf(response, sizeof(response), "OK stopped");
                stop = 1;
            } else {
                snprintf(response, sizeof(response), "ERROR unknown_command");
            }
            WriteFile(pipe, response, (DWORD)strlen(response), &sent, NULL);
            FlushFileBuffers(pipe);
        }
        DisconnectNamedPipe(pipe);
    }
    CloseHandle(pipe);
    FreeLibraryAndExitThread(self_module, 0);
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID unused) {
    (void)unused;
    if (reason == DLL_PROCESS_ATTACH) {
        self_module = module;
    }
    return TRUE;
}

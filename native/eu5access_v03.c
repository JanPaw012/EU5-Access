/* EU5 Access: bounded in-process read of two window states and one menu label.
 * No game hooks, input, arbitrary memory-read command, or screen-reader code.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CONFIG_MAGIC 0x45553541u
#define CONFIG_VERSION 3u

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
    uint64_t button_address;
    uint64_t button_vtable;
    uint64_t button_parent;
    uint64_t text_address;
    uint64_t text_vtable;
    uint64_t text_parent;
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

/* At +0x198 EU5 uses either a short inline name or a pointer to a name.
 * Read exactly the expected bytes and keep the object/vtable/parent checks.
 */
static int known_button_name(const unsigned char *field) {
    static const char expected[] = "settings_button";
    uint64_t pointer = 0;
    unsigned char indirect[sizeof(expected)];
    SIZE_T count = 0;
    if (memcmp(field, expected, sizeof(expected)) == 0) return 1;
    memcpy(&pointer, field, sizeof(pointer));
    if (pointer < 0x10000u || pointer > 0x00007FFFFFFFFFFFULL) return 0;
    if (!ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(uintptr_t)pointer,
                           indirect, sizeof(indirect), &count) || count != sizeof(indirect)) return 0;
    return memcmp(indirect, expected, sizeof(expected)) == 0;
}

static int read_label_once(const Eu5AccessConfig *config, char *label, size_t capacity) {
    unsigned char button[0x1A8], textbox[0x3D8], field[16];
    SIZE_T count = 0;
    uint64_t actual = 0, pointer = 0;
    size_t i;
    if (!valid_address(config->button_address) || !valid_address(config->button_vtable) ||
        !valid_address(config->button_parent) || !valid_address(config->text_address) ||
        !valid_address(config->text_vtable) || !valid_address(config->text_parent) ||
        capacity < 16 || capacity > 96) return 0;
    if (!ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(uintptr_t)config->button_address,
                           button, sizeof(button), &count) || count != sizeof(button)) return 0;
    memcpy(&actual, button, 8);
    if (actual != config->button_vtable) return 0;
    memcpy(&actual, button + 0xF0, 8);
    if (actual != config->button_parent) return 0;
    if (!known_button_name(button + 0x198)) return 0;
    if (!ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(uintptr_t)config->text_address,
                           textbox, sizeof(textbox), &count) || count != sizeof(textbox)) return 0;
    memcpy(&actual, textbox, 8);
    if (actual != config->text_vtable) return 0;
    memcpy(&actual, textbox + 0xF0, 8);
    if (actual != config->text_parent) return 0;
    memcpy(field, textbox + 0x3C8, sizeof(field));
    for (i = 0; i < sizeof(field); i++) {
        if (field[i] == 0) {
            if (i == 0 || i >= capacity) return 0;
            memcpy(label, field, i + 1);
            return 1;
        }
    }
    memcpy(&pointer, field, 8);
    if (!valid_address(pointer)) return 0;
    if (!ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(uintptr_t)pointer,
                           label, capacity - 1, &count) || count != capacity - 1) return 0;
    label[capacity - 1] = 0;
    for (i = 0; i < capacity - 1; i++) if (label[i] == 0) return i > 0;
    return 0;
}

static int stable_menu_label(const Eu5AccessConfig *config, char *label, size_t capacity) {
    uint32_t settings = 0, achievements = 0;
    char first[96] = {0}, second[96] = {0};
    if (!stable_states(config, &settings, &achievements) ||
        achievements != 0x00024018u ||
        (settings != 0x00004018u && settings != 0xFF304018u)) return 0;
    if (!read_label_once(config, first, sizeof(first))) return 0;
    Sleep(20);
    if (!read_label_once(config, second, sizeof(second)) || strcmp(first, second) != 0) return 0;
    if (strlen(second) >= capacity) return 0;
    memcpy(label, second, strlen(second) + 1);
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
        !valid_address(config.settings_parent) ||
        !valid_address(config.button_address) || !valid_address(config.text_address) ||
        config.button_address == config.text_address) return 2;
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
                snprintf(response, sizeof(response), "OK version=3 pid=%lu", (unsigned long)config.pid);
            } else if (strcmp(request, "READ") == 0) {
                uint32_t settings = 0, achievements = 0;
                if (stable_states(&config, &settings, &achievements))
                    snprintf(response, sizeof(response), "OK settings=%08X achievements=%08X",
                             settings, achievements);
                else snprintf(response, sizeof(response), "ERROR window_identity_or_unstable_state");
            } else if (strcmp(request, "READ_LABEL") == 0) {
                char label[96] = {0};
                if (stable_menu_label(&config, label, sizeof(label)))
                    snprintf(response, sizeof(response), "OK label=%s", label);
                else snprintf(response, sizeof(response), "ERROR menu_context_or_label_unstable");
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

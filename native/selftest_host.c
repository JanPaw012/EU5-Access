/* One synthetic-process check for the DLL's bounded in-process reads. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct Eu5AccessConfig {
    uint32_t magic, version, pid, reserved;
    uint64_t settings_address, settings_vtable, settings_parent;
    uint64_t achievements_address, achievements_vtable, achievements_parent;
} Eu5AccessConfig;

static _Alignas(16) unsigned char settings[0xF8];
static _Alignas(16) unsigned char achievements[0xF8];

static int request(const wchar_t *pipe, const char *command, char *answer, DWORD capacity) {
    DWORD count = 0;
    for (int attempt = 0; attempt < 50; ++attempt) {
        if (CallNamedPipeW(pipe, (void *)command, (DWORD)strlen(command), answer, capacity - 1, &count, 200)) {
            answer[count] = 0;
            return 1;
        }
        Sleep(20);
    }
    return 0;
}

int main(int argc, char **argv) {
    HMODULE module;
    HANDLE thread;
    LPTHREAD_START_ROUTINE start;
    FARPROC symbol;
    Eu5AccessConfig config = {0};
    wchar_t pipe[100];
    char answer[128];
    uint64_t vtable = 0x12345000, parent = 0x12346000;
    uint32_t menu_settings = 0x00004018, open_settings = 0x00004000, menu_achievements = 0x00024018;
    if (argc != 2) { fprintf(stderr, "Expected DLL path\n"); return 2; }
    memcpy(settings, &vtable, 8); memcpy(settings + 0xF0, &parent, 8);
    memcpy(settings + 0xD8, &menu_settings, 4);
    memcpy(achievements, &vtable, 8); memcpy(achievements + 0xF0, &parent, 8);
    memcpy(achievements + 0xD8, &menu_achievements, 4);
    config.magic = 0x45553541u;
    config.version = 1;
    config.pid = GetCurrentProcessId();
    config.settings_address = (uint64_t)(uintptr_t)settings;
    config.settings_vtable = vtable;
    config.settings_parent = parent;
    config.achievements_address = (uint64_t)(uintptr_t)achievements;
    config.achievements_vtable = vtable;
    config.achievements_parent = parent;
    module = LoadLibraryA(argv[1]);
    if (!module) { fprintf(stderr, "LoadLibrary failed: %lu\n", GetLastError()); return 3; }
    symbol = GetProcAddress(module, "EU5AccessStart");
    if (!symbol) { fprintf(stderr, "Missing EU5AccessStart\n"); return 4; }
    memcpy(&start, &symbol, sizeof(start));
    thread = CreateThread(NULL, 0, start, &config, 0, NULL);
    if (!thread) { fprintf(stderr, "CreateThread failed: %lu\n", GetLastError()); return 5; }
    swprintf(pipe, sizeof(pipe) / sizeof(pipe[0]), L"\\\\.\\pipe\\EU5Access-%lu", GetCurrentProcessId());
    if (!request(pipe, "READ", answer, sizeof(answer)) ||
        strcmp(answer, "OK settings=00004018 achievements=00024018") != 0) {
        fprintf(stderr, "First read failed: %s\n", answer); return 6;
    }
    memcpy(settings + 0xD8, &open_settings, 4);
    if (!request(pipe, "READ", answer, sizeof(answer)) ||
        strcmp(answer, "OK settings=00004000 achievements=00024018") != 0) {
        fprintf(stderr, "Second read failed: %s\n", answer); return 7;
    }
    if (!request(pipe, "STOP", answer, sizeof(answer)) || strcmp(answer, "OK stopped") != 0) {
        fprintf(stderr, "Stop failed: %s\n", answer); return 8;
    }
    if (WaitForSingleObject(thread, 2000) != WAIT_OBJECT_0) {
        fprintf(stderr, "DLL thread did not exit\n"); return 9;
    }
    CloseHandle(thread);
    puts("DLL self-test: two stable states and clean stop OK.");
    return 0;
}

/* Separate process for checking remote DLL loading without starting EU5. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static _Alignas(16) unsigned char settings[0xF8];
static _Alignas(16) unsigned char achievements[0xF8];

int main(void) {
    uint64_t vtable = 0x12345000, parent = 0x12346000;
    uint32_t menu_settings = 0x00004018, menu_achievements = 0x00024018;
    memcpy(settings, &vtable, 8); memcpy(settings + 0xF0, &parent, 8);
    memcpy(settings + 0xD8, &menu_settings, 4);
    memcpy(achievements, &vtable, 8); memcpy(achievements + 0xF0, &parent, 8);
    memcpy(achievements + 0xD8, &menu_achievements, 4);
    printf("%llu %llu\n", (unsigned long long)(uintptr_t)settings,
           (unsigned long long)(uintptr_t)achievements);
    fflush(stdout);
    for (;;) Sleep(1000);
}

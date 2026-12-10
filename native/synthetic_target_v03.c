/* Synthetic x64 target for the bounded menu-label command; does not run EU5. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static _Alignas(16) unsigned char settings[0xF8];
static _Alignas(16) unsigned char achievements[0xF8];
static _Alignas(16) unsigned char button[0x1A8];
static _Alignas(16) unsigned char text_object[0x3D8];
static _Alignas(16) const char button_name[] = "settings_button";

int main(void) {
    uint64_t window_vtable = 0x12345000, layer = 0x12346000;
    uint64_t button_vtable = 0x12347000, menu = 0x12348000;
    uint64_t text_vtable = 0x12349000, button_address = (uint64_t)(uintptr_t)button;
    uint64_t name_address = (uint64_t)(uintptr_t)button_name;
    uint32_t menu_settings = 0x00004018, menu_achievements = 0x00024018;
    memcpy(settings, &window_vtable, 8); memcpy(settings + 0xF0, &layer, 8);
    memcpy(settings + 0xD8, &menu_settings, 4);
    memcpy(achievements, &window_vtable, 8); memcpy(achievements + 0xF0, &layer, 8);
    memcpy(achievements + 0xD8, &menu_achievements, 4);
    memcpy(button, &button_vtable, 8); memcpy(button + 0xF0, &menu, 8);
    /* The real EU5 report uses an indirect name at +0x198. */
    memcpy(button + 0x198, &name_address, 8);
    memcpy(text_object, &text_vtable, 8); memcpy(text_object + 0xF0, &button_address, 8);
    memcpy(text_object + 0x3C8, "Ustawienia", 11);
    printf("%llu %llu %llu %llu\n",
           (unsigned long long)(uintptr_t)settings,
           (unsigned long long)(uintptr_t)achievements,
           (unsigned long long)(uintptr_t)button,
           (unsigned long long)(uintptr_t)text_object);
    fflush(stdout);
    for (;;) Sleep(1000);
}

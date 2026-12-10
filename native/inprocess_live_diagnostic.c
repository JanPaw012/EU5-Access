/* One-shot diagnostic; reads target memory only. Not part of the installed DLL. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static HANDLE target_handle;
static uintptr_t target_base;
#define GetCurrentProcess() target_handle
#define GetModuleHandleW(x) ((HMODULE)target_base)
#define VirtualQuery(a,b,c) VirtualQueryEx(target_handle,a,b,c)
#include "eu5access_inprocess.c"
int main(int argc, char **argv) {
    Menu menu;
    Tester tester;
    WCHAR labels[MENU_COUNT][64] = {{0}};
    unsigned i;
    if (argc != 3 && argc != 4 && argc != 5) { fprintf(stderr, "Usage: diagnostic PID MODULE_BASE_DECIMAL [quick|quick-debug [PANEL_HEX]]\n"); return 1; }
    target_handle = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, (DWORD)strtoul(argv[1], NULL, 10));
    target_base = (uintptr_t)_strtoui64(argv[2], NULL, 10);
    if (!target_handle || !target_base) { fprintf(stderr, "Cannot open process or module\n"); return 2; }
    if (argc == 5 && strcmp(argv[3], "state-dump") == 0) {
        uintptr_t panel = (uintptr_t)_strtoui64(argv[4], NULL, 16);
        LoadingProbe probe = {0};
        uintptr_t nodes[5];
        const char *names[5] = {"preloading", "loading_row", "loading_text", "ready_row", "ready_text"};
        SYSTEMTIME time;
        unsigned node, offset;
        if (!loading_probe_discover(panel, &probe)) { fprintf(stderr, "STATE_DUMP_DISCOVER_FAILED\n"); CloseHandle(target_handle); return 4; }
        nodes[0] = probe.preloading; nodes[1] = probe.loading_row;
        nodes[2] = probe.loading_text; nodes[3] = probe.ready_row; nodes[4] = probe.ready_text;
        GetLocalTime(&time);
        fprintf(stdout, "STATE_DUMP pid=%lu time=%02u:%02u:%02u.%03u panel=%llx\n",
                (unsigned long)GetProcessId(target_handle), (unsigned)time.wHour,
                (unsigned)time.wMinute, (unsigned)time.wSecond, (unsigned)time.wMilliseconds,
                (unsigned long long)panel);
        for (node = 0; node < 5; ++node) {
            fprintf(stdout, "%s@%llx", names[node], (unsigned long long)nodes[node]);
            for (offset = 0; offset <= 0x500; offset += 4) {
                uint32_t value = 0;
                if (read_exact(nodes[node] + offset, &value, sizeof(value)))
                    fprintf(stdout, " %03X=%08X", offset, value);
            }
            fputc('\n', stdout);
        }
        CloseHandle(target_handle);
        return 0;
    }
    if (argc >= 4 && strcmp(argv[3], "quick-debug") == 0) {
        MEMORY_BASIC_INFORMATION region;
        uintptr_t panel, position, expected = target_base + UBER_WIDGET_VTABLE_RVA;
        uintptr_t actual = 0;
        SIZE_T got = 0, offset, count;
        unsigned char *buffer;
        Candidate candidate;
        LoadingProbe probe = {0};
        BOOL scanned, built, queried, whole_read, name, candidate_ok, parent_name, link, discovered;
        uintptr_t cursor = 0x10000u, stop_at = 0;
        unsigned eligible = 0, panel_enumerated = 0, vtable_hits = 0, named_hits = 0;
        unsigned matching_panel_hits = 0;
        if (argc == 5) {
            scanned = FALSE;
            built = FALSE;
            panel = (uintptr_t)_strtoui64(argv[4], NULL, 16);
        } else {
            ZeroMemory(&menu, sizeof(menu));
            scanned = scan_objects(&menu.found, NULL);
            resolve_achievements_window(&menu.found);
            built = build_menu_from_found(&menu);
            panel = built ? menu.panel : 0;
        }
        queried = panel && VirtualQueryEx(target_handle, (LPCVOID)panel, &region, sizeof(region)) == sizeof(region);
        if (!queried) {
            fprintf(stdout, "QUICK_DEBUG scanned=%d built=%d panel=%llx queried=%d\n",
                    scanned, built, (unsigned long long)panel, queried);
            CloseHandle(target_handle);
            return 4;
        }
        while (cursor < 0x00007FFFFFFFFFFFULL) {
            MEMORY_BASIC_INFORMATION mbi;
            uintptr_t end;
            if (!VirtualQuery((LPCVOID)cursor, &mbi, sizeof(mbi))) { stop_at = cursor; break; }
            end = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
            if (end <= cursor) { stop_at = cursor; break; }
            if (cursor <= panel && end > panel)
                fprintf(stdout, "COVER cursor=%llx base=%llx end=%llx size=%llu state=%lx type=%lx protect=%lx\n",
                        (unsigned long long)cursor,
                        (unsigned long long)(uintptr_t)mbi.BaseAddress,
                        (unsigned long long)end, (unsigned long long)mbi.RegionSize,
                        (unsigned long)mbi.State, (unsigned long)mbi.Type,
                        (unsigned long)mbi.Protect);
            if (mbi.State == MEM_COMMIT && mbi.Type == MEM_PRIVATE &&
                readable_protection(mbi.Protect) &&
                mbi.RegionSize >= 16u * 1024u * 1024u &&
                mbi.RegionSize < 24u * 1024u * 1024u) {
                ++eligible;
                fprintf(stdout, "ELIGIBLE index=%u base=%llx end=%llx size=%llu panel=%llx\n",
                        eligible, (unsigned long long)(uintptr_t)mbi.BaseAddress,
                        (unsigned long long)end, (unsigned long long)mbi.RegionSize,
                        (unsigned long long)panel);
                if (panel >= (uintptr_t)mbi.BaseAddress && panel < end)
                    panel_enumerated = eligible;
            }
            cursor = end;
        }
        position = (uintptr_t)region.BaseAddress +
                   ((panel - (uintptr_t)region.BaseAddress) / SCAN_CHUNK) * SCAN_CHUNK;
        offset = (SIZE_T)(panel - position);
        count = region.RegionSize - (SIZE_T)(position - (uintptr_t)region.BaseAddress);
        if (count > SCAN_CHUNK) count = SCAN_CHUNK;
        buffer = (unsigned char *)HeapAlloc(GetProcessHeap(), 0, SCAN_CHUNK);
        whole_read = buffer && ReadProcessMemory(target_handle, (LPCVOID)position, buffer, count, &got) && got == count;
        if (whole_read) {
            SIZE_T at;
            for (at = 0; at + sizeof(uintptr_t) <= count; at += sizeof(uintptr_t)) {
                uintptr_t value;
                memcpy(&value, buffer + at, sizeof(value));
                if (value != expected) continue;
                ++vtable_hits;
                if (object_name_is(position + at, "mainmenu_panel")) {
                    ++named_hits;
                    if (position + at == panel) ++matching_panel_hits;
                }
            }
        }
        read_exact(panel, &actual, sizeof(actual));
        name = object_name_is(panel, "mainmenu_panel");
        candidate_ok = read_candidate(panel, expected, &candidate);
        parent_name = candidate_ok && object_name_is(candidate.parent, "_layer_");
        link = parent_name && linked_child(candidate.parent, panel);
        discovered = loading_probe_discover(panel, &probe);
        fprintf(stdout,
                "QUICK_DEBUG scanned=%d built=%d panel=%llx base=%llx size=%llu state=%lx type=%lx protect=%lx\n"
                "chunk=%llx count=%llu offset=%llu got=%llu whole_read=%d expected=%llx actual=%llx buffer_value=%llx aligned=%d\n"
                "name=%d candidate=%d parent_name=%d link=%d discovered=%d\n"
                "eligible_regions=%u panel_region_index=%u enumeration_stop=%llx vtable_hits_in_chunk=%u named_hits=%u target_hits=%u\n",
                scanned, built, (unsigned long long)panel,
                (unsigned long long)(uintptr_t)region.BaseAddress,
                (unsigned long long)region.RegionSize,
                (unsigned long)region.State, (unsigned long)region.Type,
                (unsigned long)region.Protect,
                (unsigned long long)position, (unsigned long long)count,
                (unsigned long long)offset, (unsigned long long)got, whole_read,
                (unsigned long long)expected, (unsigned long long)actual,
                (unsigned long long)(whole_read && offset + sizeof(actual) <= count ?
                    *(uintptr_t *)(void *)(buffer + offset) : 0),
                (int)(offset % sizeof(uintptr_t) == 0),
                name, candidate_ok, parent_name, link, discovered,
                eligible, panel_enumerated, (unsigned long long)stop_at,
                vtable_hits, named_hits, matching_panel_hits);
        if (buffer) HeapFree(GetProcessHeap(), 0, buffer);
        CloseHandle(target_handle);
        return 0;
    }
    if (argc == 4) {
        LoadingProbe probe = {0};
        ULONGLONG started = GetTickCount64();
        BOOL found = strcmp(argv[3], "quick") == 0 &&
                     quick_find_loading_probe(&probe, NULL);
        fprintf(stdout, "QUICK_PROBE found=%d panel=%llx elapsed_ms=%llu\n",
            found, (unsigned long long)probe.panel,
            (unsigned long long)(GetTickCount64() - started));
        CloseHandle(target_handle);
        return found ? 0 : 4;
    }
    ZeroMemory(&menu, sizeof(menu));
    if (!scan_objects(&menu.found, NULL)) { fprintf(stderr, "SCAN_INCOMPLETE\n"); CloseHandle(target_handle); return 3; }
    if (find_tester(&menu.found, &tester)) {
        char title[256], message[4096];
        if (!WideCharToMultiByte(CP_UTF8, 0, tester.title_text, -1, title, sizeof(title), NULL, NULL) ||
            !WideCharToMultiByte(CP_UTF8, 0, tester.message_text, -1, message, sizeof(message), NULL, NULL)) {
            fprintf(stderr, "TESTER_TEXT_DECODE_FAILED\n"); CloseHandle(target_handle); return 4;
        }
        fprintf(stdout, "TESTER_OK root=%llx window=%llx ok_button=%llx title=%s\nmessage=%s\n",
            (unsigned long long)tester.root, (unsigned long long)tester.window,
            (unsigned long long)tester.ok_button, title, message);
        CloseHandle(target_handle); return 0;
    }
    fprintf(stdout, "tester_not_confirmed tools=%u empty=%d\n",
        menu.found.tool_dialog_count, tool_dialogs_empty(&menu.found));
    if (menu.found.tool_dialog_count) {
        uintptr_t root = menu.found.tool_dialogs[0].parent, siblings[256];
        uint32_t count = 0;
        fprintf(stdout, "root=%llx named_root=%d child_list=%d\n",
            (unsigned long long)root, object_name_is(root, "_root_"),
            child_list(root, siblings, &count));
        fprintf(stdout, "root_child_count=%u\n", count);
        for (i = 0; i < menu.found.tool_dialog_count; ++i) {
            uint32_t children = 0;
            uintptr_t list[256];
            fprintf(stdout, "tool=%u addr=%llx parent=%llx named=%d child_list=%d children=%u\n",
                i, (unsigned long long)menu.found.tool_dialogs[i].address,
                (unsigned long long)menu.found.tool_dialogs[i].parent,
                object_name_is(menu.found.tool_dialogs[i].address, "_tools_dialog_"),
                child_list(menu.found.tool_dialogs[i].address, list, &children), children);
        }
        for (i = 0; i < count; ++i) {
            unsigned char name[64];
            int readable = read_exact(siblings[i] + 0x198u, name, sizeof(name));
            fprintf(stdout, "root_child=%u addr=%llx readable=%d named_tool=%d\n",
                i, (unsigned long long)siblings[i], readable,
                readable && field_equals(name, "_tools_dialog_"));
        }
    }
    if (!tool_dialogs_empty(&menu.found)) { CloseHandle(target_handle); return 0; }
    resolve_achievements_window(&menu.found);
    fprintf(stdout, "text_candidates=%u settings_windows=%u achievements_named=%u achievements_in_same_layer=%u\n",
        menu.found.textbox_candidate_count, menu.found.settings_windows,
        menu.found.achievements_candidate_count, menu.found.achievements_windows);
    for (i = 0; i < MENU_COUNT; ++i)
        fprintf(stdout, "before item=%u name=%s buttons=%u button=%llx\n", i,
            button_names[i] ? button_names[i] : "(unnamed)", menu.found.buttons[i],
            (unsigned long long)menu.found.button[i].address);
    if (!build_menu_from_found(&menu)) {
        fprintf(stdout, "BUILD_REJECTED count=%u\n", menu.count);
    } else {
        Context context = read_menu(&menu, labels);
        Candidate settings, achievements;
        MEMORY_BASIC_INFORMATION region;
        LoadingProbe probe = {0};
        SIZE_T region_result = VirtualQueryEx(target_handle, (LPCVOID)menu.panel,
                                               &region, sizeof(region));
        fprintf(stdout, "BUILD_OK count=%u context=%d panel=%llx panel_region_size=%llu loading_probe=%d\n",
            menu.count, context, (unsigned long long)menu.panel,
            region_result == sizeof(region) ? (unsigned long long)region.RegionSize : 0ULL,
            loading_probe_discover(menu.panel, &probe));
        Sleep(100);
        if (read_candidate(menu.found.settings.address, target_base + WINDOW_VTABLE_RVA, &settings) &&
            read_candidate(menu.found.achievements.address, target_base + WINDOW_VTABLE_RVA, &achievements))
            fprintf(stdout, "window_state settings=%08x achievements=%08x reread_context=%d\n",
                settings.state, achievements.state, read_menu(&menu, labels));
        for (i = 0; i < menu.count; ++i) {
            unsigned item = menu.order[i];
            fprintf(stdout, "active item=%u button=%llx text=%llx buttons=%u texts=%u depth=%u\n",
                item, (unsigned long long)menu.found.button[item].address,
                (unsigned long long)menu.found.textbox[item].address,
                menu.found.buttons[item], menu.found.textboxes[item], menu.depths[item]);
        }
    }
    for (i = 0; i < MENU_COUNT; ++i)
        fprintf(stdout, "after item=%u buttons=%u texts=%u\n", i, menu.found.buttons[i], menu.found.textboxes[i]);
    CloseHandle(target_handle);
    return 0;
}

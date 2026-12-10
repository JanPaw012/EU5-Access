/* Bounded, read-only trial. No writes, hooks, game calls or full memory scan.
 * Uses the production tester identity checks without running its worker.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static HANDLE target_handle;
static uintptr_t target_base;
static DWORD target_path(HMODULE module, WCHAR *path, DWORD capacity) {
    DWORD size = capacity;
    (void)module;
    return QueryFullProcessImageNameW(target_handle, 0, path, &size) ? size : 0;
}
#define GetCurrentProcess() target_handle
#define GetModuleHandleW(x) ((HMODULE)target_base)
#define GetModuleFileNameW(m,p,c) target_path(m,p,c)
#define VirtualQuery(a,b,c) VirtualQueryEx(target_handle,a,b,c)
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"

static uintptr_t reported_blocks[32];
static unsigned reported_block_count;
static uintptr_t observed_model, observed_callback, observed_window, observed_button;
static void metadata_block(const char *kind, uintptr_t address, unsigned size) {
    unsigned char block[512], repeat[512];
    unsigned i;
    if (!address || size > sizeof(block) || size % 8u) return;
    for (i = 0; i < reported_block_count; ++i) if (reported_blocks[i] == address) return;
    if (reported_block_count == 32u || !read_exact(address, block, size) ||
        !read_exact(address, repeat, size) || memcmp(block, repeat, size)) return;
    reported_blocks[reported_block_count++] = address;
    printf("BLOCK kind=%s addr=%llx", kind, (unsigned long long)address);
    for (i = 0; i < size; i += 8u) {
        uintptr_t q;
        memcpy(&q, block+i, 8);
        printf(" q%03X=%llx", i, (unsigned long long)q);
    }
    printf("\n");
}

static void list_metadata(uintptr_t property) {
    uintptr_t list, records;
    uint32_t count;
    if (!read_exact(property, &list, 8)) return;
    metadata_block("list", list, 0xC0u);
    if (!read_exact(list+0x90u, &records, 8) ||
        !read_exact(list+0x9Cu, &count, 4) || count > 8u) return;
    printf("LIST_RECORDS list=%llx records=%llx count=%u\n",
           (unsigned long long)list, (unsigned long long)records, count);
    for (unsigned i = 0; i < count; ++i) {
        uintptr_t model = 0, callback = 0, vtable = 0, function = 0;
        uintptr_t widget = 0, owner = 0, nested = 0;
        uint32_t model_type = 0, expected_type = 0;
        unsigned char tag = 0, model_bytes[0x50], repeat[0x50];
        uintptr_t record = records + i*0x50u;
        metadata_block("list-record", record, 0x50u);
        /* Live records have a native-pointer variant (tag 1), unlike the
         * vector adapter hypothesis. Preserve its independently read type ID. */
        if (count != 1 || !read_exact(record, &widget, 8) || widget != observed_button ||
            !read_exact(record+8u, &model, 8) ||
            !read_exact(record+0x38u, &tag, 1) || tag != 1u ||
            !read_exact(record+0x40u, &model_type, 4) ||
            !read_exact(target_base+0x844E208u, &expected_type, 4)) continue;
        printf("MODEL_TYPE actual=%u registered=%u match=%d\n", model_type, expected_type, model_type == expected_type);
        if (model_type != expected_type || !read_exact(model, model_bytes, sizeof(model_bytes)) ||
            !read_exact(model, repeat, sizeof(repeat)) || memcmp(model_bytes, repeat, sizeof(repeat))) continue;
        metadata_block("tool-dialog-button-model", model, 0x50u);
        /* The prototype deliberately accepts only this measured Polish OK. */
        if (model_bytes[0] != 'O' || model_bytes[1] != 'K' || model_bytes[2] ||
            model_bytes[15] != 2u) continue;
        if (read_exact(model+0x48u, &callback, 8) &&
            read_exact(callback, &vtable, 8) &&
            read_exact(vtable+0x10u, &function, 8)) {
            printf("CALLBACK_CANDIDATE model=%llx callback=%llx vtable_rva=%llx function_rva=%llx\n",
                   (unsigned long long)model, (unsigned long long)callback,
                   (unsigned long long)(vtable-target_base),
                   (unsigned long long)(function-target_base));
            metadata_block("callback-candidate", callback, 0x50u);
            if (vtable == target_base+0x6563800u && function == target_base+0x311AB70u &&
                read_exact(callback+8u, &owner, 8) && owner == observed_window &&
                read_exact(callback+0x48u, &nested, 8) && !nested) {
                observed_model = model;
                observed_callback = callback;
                printf("MODEL_OK_CALLBACK_SAME_WINDOW model=%llx callback=%llx window=%llx nested=none\n",
                       (unsigned long long)model, (unsigned long long)callback, (unsigned long long)owner);
            }
        }
    }
}

static void map_fields(uintptr_t node) {
    unsigned char header[24], repeat[24];
    uintptr_t table;
    uint32_t mask;
    unsigned overflow, i;
    if (!read_exact(node + 0x1B0u, header, sizeof(header))) return;
    memcpy(&table, header, 8);
    memcpy(&mask, header + 12, 4);
    overflow = header[16];
    printf("MAP node=%llx table=%llx mask=%u overflow=%u\n",
           (unsigned long long)node, (unsigned long long)table, mask, overflow);
    if (!table || mask > 63u || overflow > 16u ||
        ((mask + 1u) & mask)) return;
    for (i = 0; i < mask + 1u + overflow; ++i) {
        unsigned char entry[48], again[48];
        uintptr_t key, value, type;
        uint32_t id;
        if (!read_exact(table + 48u*i, entry, sizeof(entry)) ||
            !read_exact(table + 48u*i, again, sizeof(again)) ||
            memcmp(entry, again, sizeof(entry)) || !entry[4]) continue;
        memcpy(&key, entry+8, 8);
        value = table + 48u*i + 16u;
        if (key & 1u) memcpy(&value, entry+16, 8);
        if (!read_exact(value, &id, 4) || !read_exact(value+8, &type, 8)) continue;
        printf("VALUE node=%llx slot=%u key=%llx value=%llx id=%u q8=%llx",
               (unsigned long long)node, i, (unsigned long long)key,
               (unsigned long long)value, id, (unsigned long long)type);
        for (unsigned j = 0; j < 32; j += 8) {
            uintptr_t q = 0;
            if (read_exact(value+j, &q, 8))
                printf(" q%u=%llx", j, (unsigned long long)q);
        }
        printf("\n");
        if ((key & ~(uintptr_t)1u) == target_base + 0x75ED6E8u) {
            uintptr_t owner = 0;
            if (read_exact(value+0x10u, &owner, 8)) metadata_block("context-owner", owner, 0xB8u);
        }
        if ((key & ~(uintptr_t)1u) == target_base + 0x75ED470u) list_metadata(value);
    }
    if (!read_exact(node + 0x1B0u, repeat, sizeof(repeat)) ||
        memcmp(header, repeat, sizeof(header))) printf("MAP_UNSTABLE node=%llx\n", (unsigned long long)node);
}

static BOOL report_tester(const Found *found, const Tester *saved) {
    Tester current;
    uintptr_t node = saved->ok_button;
    unsigned depth;
    if (!gui_roots_match_found(found) || !tester_context(found, saved, &current)) return FALSE;
    observed_window = current.window;
    observed_button = current.ok_button;
    printf("TESTER root=%llx window=%llx button=%llx label=%llx\n",
           (unsigned long long)current.root, (unsigned long long)current.window,
           (unsigned long long)current.ok_button, (unsigned long long)current.ok_text);
    for (depth = 0; depth < 32u; ++depth) {
        uintptr_t vt = 0, parent = 0;
        uint32_t flags = 0;
        uint32_t raw_e8 = 0;
        if (!read_exact(node, &vt, 8) || !read_exact(node+0xF0u, &parent, 8) ||
            !read_exact(node+0xD8u, &flags, 4)) return FALSE;
        read_exact(node+0xE8u, &raw_e8, 4);
        printf("NODE depth=%u addr=%llx vtable_rva=%llx parent=%llx flags=%05X hidden_bit3=%u disabled_bit1=%u raw_E8=%08X\n",
               depth, (unsigned long long)node, (unsigned long long)(vt-target_base),
               (unsigned long long)parent, flags & 0xFFFFFu,
               (flags >> 3) & 1u, (flags >> 1) & 1u, raw_e8);
        map_fields(node);
        if (node == current.root) break;
        if (!parent || !linked_child(parent, node)) return FALSE;
        node = parent;
    }
    if (depth == 32u || !gui_roots_match_found(found) ||
        !tester_context(found, saved, &current)) return FALSE;
    printf("TESTER_IDENTITY_STABLE\n");
    return TRUE;
}

int main(int argc, char **argv) {
    DWORD pid;
    HANDLE snapshot;
    MODULEENTRY32W module;
    FILETIME created, ended, kernel, user;
    ULONGLONG started;
    BOOL reported = FALSE;
    Found found;
    Tester tester;
    if (argc != 2) { fprintf(stderr, "Usage: ToolDialogProbe PID\n"); return 1; }
    pid = (DWORD)strtoul(argv[1], NULL, 10);
    if (!pid) return 1;
    target_handle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ | SYNCHRONIZE, FALSE, pid);
    if (!target_handle || !GetProcessTimes(target_handle, &created, &ended, &kernel, &user)) return 2;
    snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    ZeroMemory(&module, sizeof(module));
    module.dwSize = sizeof(module);
    if (snapshot == INVALID_HANDLE_VALUE || !Module32FirstW(snapshot, &module) ||
        _wcsicmp(module.szModule, L"eu5.exe")) return 3;
    target_base = (uintptr_t)module.modBaseAddr;
    CloseHandle(snapshot);
    if (!exact_game_hash()) return 4;
    printf("READ_ONLY pid=%lu creation=%llu base=%llx duration_ms=90000\n", (unsigned long)pid,
           ((unsigned long long)created.dwHighDateTime << 32) | created.dwLowDateTime,
           (unsigned long long)target_base);
    fflush(stdout);
    started = GetTickCount64();
    while (GetTickCount64()-started < 90000u && WaitForSingleObject(target_handle, 0) == WAIT_TIMEOUT) {
        ZeroMemory(&found, sizeof(found));
        if (discover_gui_dialogs_from_roots(&found) && find_tester(&found, &tester) &&
            tool_dialogs_state(&found, tester.root)) {
            if (!reported) {
                reported = report_tester(&found, &tester);
                fflush(stdout);
            }
        } else if (reported && discover_gui_from_roots(&found, NULL) && tool_dialogs_empty(&found)) {
            Menu menu = {0};
            menu.found = found;
            if (build_menu_from_found(&menu)) {
                printf("TESTER_GONE_MENU_RECOGNIZED elapsed_ms=%llu\n", GetTickCount64()-started);
                fflush(stdout);
                CloseHandle(target_handle);
                return 0;
            }
        }
        Sleep(100);
    }
    printf("PROBE_ENDED tester_reported=%d\n", reported);
    CloseHandle(target_handle);
    return reported ? 0 : 5;
}

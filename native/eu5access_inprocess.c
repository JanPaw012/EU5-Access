/* Narrow EU5 menu reader and guarded hardware tester OK activation.
 * The proxy loads this DLL inside eu5.exe; it never starts a helper process.
 * Addresses are accepted only for the exact verified executable hash.
 */
#define WIN32_LEAN_AND_MEAN
#define EU5ACCESS_LOBBY_DIAGNOSTICS 1
#include <windows.h>
#include <wincrypt.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "compat_c0db_profile.h"
#ifndef EU5ACCESS_RULES_CONTENT_DISABLED
#define EU5ACCESS_RULES_FULL_UI 1
#endif

#define BUTTON_VTABLE_RVA C0DB_BUTTON_VTABLE_RVA
#define TEXT_VTABLE_RVA   C0DB_TEXT_VTABLE_RVA
#define WINDOW_VTABLE_RVA C0DB_WINDOW_VTABLE_RVA
#define WIDGET_VTABLE_RVA C0DB_WIDGET_VTABLE_RVA
#define UBER_WIDGET_VTABLE_RVA C0DB_UBER_WIDGET_VTABLE_RVA
#define TESTER_ROW_VTABLE_RVA C0DB_TESTER_ROW_VTABLE_RVA
#define SCAN_CHUNK (1024u * 1024u)
#define MAX_SCAN_BYTES (16ULL * 1024ULL * 1024ULL * 1024ULL)
#define MENU_COUNT 10u
#define MAX_TEXT_CANDIDATES 512u
#define MAX_TOOL_DIALOGS 16u
#define MAX_TESTER_TEXT 4096u
#define MAX_TESTER_SPEECH (MAX_TESTER_TEXT + 384u)

static const unsigned char expected_sha256[32] = C0DB_EXE_SHA256_BYTES;
static volatile LONG stop_requested;

static void core_status(const WCHAR *message) {
    WCHAR directory[MAX_PATH], path[MAX_PATH];
    DWORD size, written;
    HANDLE file;
    const WCHAR bom = 0xFEFF;
    size = GetEnvironmentVariableW(L"LOCALAPPDATA", directory, MAX_PATH);
    if (!size || size > MAX_PATH - 48) return;
    wcscat(directory, L"\\EU5Access");
    CreateDirectoryW(directory, NULL);
    wcscpy(path, directory);
    wcscat(path, L"\\inprocess-core.txt");
    file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return;
    WriteFile(file, &bom, sizeof(bom), &written, NULL);
    WriteFile(file, message, (DWORD)(wcslen(message) * sizeof(WCHAR)), &written, NULL);
    CloseHandle(file);
}

typedef struct Candidate {
    uintptr_t address;
    uintptr_t parent;
    uint32_t state;
} Candidate;

typedef struct Found {
    Candidate button[MENU_COUNT], textbox[MENU_COUNT], settings, achievements, panel;
    Candidate mods_button;
    unsigned mods_buttons;
    unsigned buttons[MENU_COUNT], textboxes[MENU_COUNT], settings_windows, achievements_windows, panels;
    Candidate textbox_candidates[MAX_TEXT_CANDIDATES];
    unsigned textbox_candidate_count;
    Candidate achievements_candidates[32];
    unsigned achievements_candidate_count;
    Candidate tool_dialogs[MAX_TOOL_DIALOGS];
    unsigned tool_dialog_count;
} Found;

static BOOL read_exact(uintptr_t address, void *out, SIZE_T size);
static uint64_t scan_last_bytes;
static unsigned scan_last_failed_blocks;

/* Bounded, diagnostic-only record of menu discovery decisions. The usual
 * status file is replaced on each message, so a failed post-tester scan needs
 * its own short history. Neither logging failure nor its contents gate input. */
static unsigned menu_discovery_log_lines;
static void menu_discovery_log(const WCHAR *reason, const Found *found,
                               ULONGLONG elapsed_ms) {
    WCHAR directory[MAX_PATH], path[MAX_PATH], line[1024];
    SYSTEMTIME utc;
    HANDLE file;
    DWORD size, written;
    BOOL created;
    uint32_t settings = 0, achievements = 0;
    unsigned buttons[MENU_COUNT] = {0}, textboxes[MENU_COUNT] = {0};
    unsigned candidates = 0, tools = 0, i;
    unsigned settings_count = 0, achievements_count = 0, resolved = 0;
    int used;
    if (!reason || menu_discovery_log_lines >= 48u) return;
    ++menu_discovery_log_lines;
    if (found) {
        for (i = 0; i < MENU_COUNT; ++i) {
            buttons[i] = found->buttons[i];
            textboxes[i] = found->textboxes[i];
        }
        candidates = found->textbox_candidate_count;
        tools = found->tool_dialog_count;
        settings_count = found->settings_windows;
        achievements_count = found->achievements_candidate_count;
        resolved = found->achievements_windows;
        if (found->settings.address)
            read_exact(found->settings.address + 0xD8u, &settings, sizeof(settings));
        if (found->achievements.address)
            read_exact(found->achievements.address + 0xD8u,
                       &achievements, sizeof(achievements));
    }
    size = GetEnvironmentVariableW(L"LOCALAPPDATA", directory, MAX_PATH);
    if (!size || size >= MAX_PATH - 64u) return;
    wcscat(directory, L"\\EU5Access");
    if (!CreateDirectoryW(directory, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return;
    used = swprintf(path, MAX_PATH, L"%ls\\menu-discovery-%lu.txt", directory,
                    (unsigned long)GetCurrentProcessId());
    if (used <= 0 || used >= MAX_PATH) return;
    GetSystemTime(&utc);
    used = swprintf(line, sizeof(line) / sizeof(line[0]),
        L"%04u-%02u-%02uT%02u:%02u:%02u.%03uZ %ls elapsed_ms=%llu scanned_bytes=%llu failed_blocks=%u buttons=%u,%u,%u,%u,%u,%u,%u,%u,%u,%u textboxes=%u,%u,%u,%u,%u,%u,%u,%u,%u,%u texts=%u tools=%u settings_windows=%u achievements_candidates=%u achievements_resolved=%u settings_D8=%08X achievements_D8=%08X\r\n",
        (unsigned)utc.wYear, (unsigned)utc.wMonth, (unsigned)utc.wDay,
        (unsigned)utc.wHour, (unsigned)utc.wMinute, (unsigned)utc.wSecond,
        (unsigned)utc.wMilliseconds, reason, (unsigned long long)elapsed_ms,
        (unsigned long long)scan_last_bytes, scan_last_failed_blocks,
        buttons[0], buttons[1], buttons[2], buttons[3], buttons[4],
        buttons[5], buttons[6], buttons[7], buttons[8], buttons[9],
        textboxes[0], textboxes[1], textboxes[2], textboxes[3], textboxes[4],
        textboxes[5], textboxes[6], textboxes[7], textboxes[8], textboxes[9],
        candidates, tools,
        settings_count, achievements_count, resolved, settings, achievements);
    if (used <= 0 || used >= (int)(sizeof(line) / sizeof(line[0]))) return;
    file = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return;
    created = GetLastError() != ERROR_ALREADY_EXISTS;
    if (created) {
        const WCHAR bom = 0xFEFF;
        WriteFile(file, &bom, sizeof(bom), &written, NULL);
    }
    WriteFile(file, line, (DWORD)(used * sizeof(WCHAR)), &written, NULL);
    CloseHandle(file);
}

/* Structural order in the confirmed 2026-09-27 main-menu report: #8..#22.
 * Achievements has no object name; its exact sibling position is checked separately.
 */
static const char *button_names[MENU_COUNT] = {
    "continue_button", "single_player_button", "load_button", "host_button",
    "load_host_button", "join_game_button", NULL, "settings_button",
    "credits_button", "exit_button"
};
static const char *label_texts[MENU_COUNT] = {
    "Kontynuuj", "Nowa gra", "Wczytaj gr\xC4\x99", "Hostuj now\xC4\x85 gr\xC4\x99",
    "Wczytaj i hostuj gr\xC4\x99", "Do\xC5\x82\xC4\x85\x63z do gry", "Osi\xC4\x85gni\xC4\x99\x63ia",
    "Ustawienia", "Tw\xC3\xB3r\x63y", "Wyjd\xC5\xBA"
};
enum { MENU_LOCALE_POLISH=1u,MENU_LOCALE_ENGLISH=2u };
static const char *const menu_labels_english[MENU_COUNT]={
    "Continue","New Game","Load Game","Host New Game","Load Host Game","Join Game",
    "Achievements","Settings","Credits","Quit"
};
static const char *const *menu_public_labels(unsigned locale) {
    return locale==MENU_LOCALE_ENGLISH?menu_labels_english:label_texts;
}

static BOOL optional_item(unsigned index) {
    return index != 1 && index != 7 && index != 9;
}

#include "read_dependency_scope.inc"
static BOOL read_exact(uintptr_t address, void *out, SIZE_T size) {
    return rds_read(address,out,size);
}

static BOOL field_equals(const unsigned char *field, const char *expected) {
    uintptr_t pointer = 0;
    size_t length = strlen(expected) + 1;
    char indirect[64];
    if (length > sizeof(indirect)) return FALSE;
    if (memcmp(field, expected, length) == 0) return TRUE;
    memcpy(&pointer, field, sizeof(pointer));
    if (pointer < 0x10000u || pointer > 0x00007FFFFFFFFFFFULL) return FALSE;
    return read_exact(pointer, indirect, length) && memcmp(indirect, expected, length) == 0;
}

#include "pdx_string.inc"
/* Stable, tagged PdxString; UTF-8 is decoded only after bounded validation. */
static BOOL read_text_field(uintptr_t address,WCHAR out[MAX_TESTER_TEXT]) {
    char bytes[MAX_TESTER_TEXT],repeat[MAX_TESTER_TEXT]; unsigned length;
    if(!pdx_read_utf8(address+C0DB_TEXTBOX_APPLIED_TEXT_OFFSET,bytes,repeat,MAX_TESTER_TEXT-1,&length) || !length) return FALSE;
    return MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,-1,out,MAX_TESTER_TEXT)>0;
}

static BOOL object_name_is(uintptr_t address, const char *expected) {
    unsigned char field[64];
    if (!read_exact(address + 0x198u, field, sizeof(field))) return FALSE;
    return field_equals(field, expected);
}

static BOOL parent_chain_contains(uintptr_t start, const char *name) {
    uintptr_t current = start;
    unsigned depth;
    for (depth = 0; depth < 32 && current >= 0x10000u; depth++) {
        uintptr_t next = 0;
        if (object_name_is(current, name)) return TRUE;
        if (!read_exact(current + 0xF0u, &next, sizeof(next)) || next == current) break;
        current = next;
    }
    return FALSE;
}

/* Reciprocal links, not just a plausible parent pointer. */
static BOOL linked_child(uintptr_t parent, uintptr_t child) {
    uintptr_t array, again, children[256];
    uint32_t count, repeat;
    unsigned i, matches = 0;
    if (!read_exact(parent + 0xF8, &array, 8) ||
        !read_exact(parent + 0x104, &count, 4) || !count || count > 256 ||
        !read_exact(array, children, count * 8) ||
        !read_exact(parent + 0xF8, &again, 8) || again != array ||
        !read_exact(parent + 0x104, &repeat, 4) || repeat != count) return FALSE;
    for (i = 0; i < count; ++i) if (children[i] == child) ++matches;
    return matches == 1;
}

static BOOL directly_before(uintptr_t parent, uintptr_t first, uintptr_t second) {
    uintptr_t array, children[256];
    uint32_t count;
    unsigned i;
    if (!read_exact(parent + 0xF8, &array, 8) ||
        !read_exact(parent + 0x104, &count, 4) || count < 2 || count > 256 ||
        !read_exact(array, children, count * 8)) return FALSE;
    for (i = 0; i + 1 < count; ++i)
        if (children[i] == first && children[i + 1] == second) return TRUE;
    return FALSE;
}

/* The first button ancestor owns the label. Nested buttons cannot lend it to a parent. */
static uintptr_t owning_button(uintptr_t start, uintptr_t button_vtable) {
    uintptr_t at = start;
    unsigned depth;
    for (depth = 0; depth < 32 && at >= 0x10000u; ++depth) {
        uintptr_t vt = 0, parent = 0;
        if (!read_exact(at, &vt, 8)) return 0;
        if (vt == button_vtable) return at;
        if (!read_exact(at + 0xF0, &parent, 8) || parent == at ||
            !linked_child(parent, at)) return 0;
        at = parent;
    }
    return 0;
}

static BOOL read_candidate(uintptr_t address, uintptr_t vtable, Candidate *item) {
    uintptr_t actual = 0, parent = 0;
    uint32_t state = 0;
    if (!read_exact(address, &actual, sizeof(actual)) || actual != vtable ||
        !read_exact(address + 0xF0u, &parent, sizeof(parent)) ||
        parent < 0x10000u || parent > 0x00007FFFFFFFFFFFULL ||
        !read_exact(address + 0xD8u, &state, sizeof(state))) return FALSE;
    item->address = address;
    item->parent = parent;
    item->state = state;
    return TRUE;
}

static void inspect_object(uintptr_t address, uintptr_t vtable, Found *found,
                           uintptr_t button_vtable, uintptr_t text_vtable,
                           uintptr_t window_vtable, uintptr_t widget_vtable) {
    Candidate candidate;
    if (!read_candidate(address, vtable, &candidate)) return;
    if (vtable == button_vtable) {
        if (object_name_is(address, "mods_gui_button") &&
            parent_chain_contains(candidate.parent, "mainmenu_panel")) {
            ++found->mods_buttons;
            found->mods_button = candidate;
        }
        unsigned i;
        for (i = 0; i < MENU_COUNT; ++i) if (button_names[i] &&
            object_name_is(address, button_names[i]) &&
            parent_chain_contains(candidate.parent, "mainmenu_panel")) {
            found->buttons[i]++;
            found->button[i] = candidate;
        }
    } else if (vtable == text_vtable) {
        /* Keep only boxes containing the expected, independently read UI text. */
        unsigned char field[64];
        if (read_exact(address + C0DB_TEXTBOX_APPLIED_TEXT_OFFSET, field, sizeof(field))) {
            unsigned i;
            for (i = 0; i < MENU_COUNT; ++i) if (field_equals(field, label_texts[i])) {
                if (found->textbox_candidate_count < MAX_TEXT_CANDIDATES)
                    found->textbox_candidates[found->textbox_candidate_count] = candidate;
                found->textbox_candidate_count++;
                break;
            }
        }
    } else if (vtable == window_vtable) {
        if (object_name_is(address, "jomini_settings_window")) {
            found->settings_windows++;
            found->settings = candidate;
        } else if (object_name_is(address, "achievements_window")) {
            if (found->achievements_candidate_count < 32)
                found->achievements_candidates[found->achievements_candidate_count] = candidate;
            found->achievements_candidate_count++;
        }
    } else if (vtable == widget_vtable) {
        if (object_name_is(address, "_tools_dialog_")) {
            if (found->tool_dialog_count < MAX_TOOL_DIALOGS)
                found->tool_dialogs[found->tool_dialog_count] = candidate;
            found->tool_dialog_count++;
        }
    }
}

static BOOL readable_protection(DWORD protect) {
    DWORD basic = protect & 0xffu;
    if (protect & (PAGE_GUARD | PAGE_NOACCESS)) return FALSE;
    return basic == PAGE_READONLY || basic == PAGE_READWRITE || basic == PAGE_WRITECOPY ||
           basic == PAGE_EXECUTE_READ || basic == PAGE_EXECUTE_READWRITE || basic == PAGE_EXECUTE_WRITECOPY;
}

static BOOL child_list(uintptr_t parent, uintptr_t out[256], uint32_t *count);
#include "loading_probe.inc"

static uintptr_t panel_from_settings_button(const Candidate *button) {
    uintptr_t current = button->parent;
    uintptr_t module = (uintptr_t)GetModuleHandleW(NULL);
    unsigned depth;
    for (depth = 0; depth < 32 && current >= 0x10000u; ++depth) {
        uintptr_t parent = 0;
        if (object_name_is(current, "mainmenu_panel")) {
            Candidate panel;
            if (read_candidate(current, module + UBER_WIDGET_VTABLE_RVA, &panel) &&
                object_name_is(panel.parent, "_layer_") &&
                linked_child(panel.parent, current)) return current;
            return 0;
        }
        if (!read_exact(current + 0xF0u, &parent, sizeof(parent)) ||
            parent == current || !linked_child(parent, current)) return 0;
        current = parent;
    }
    return 0;
}

/* Optional early diagnostic only. VirtualQuery from an allocation base can
 * report the full 32 MiB region even though querying the panel address
 * reports only the shorter remainder. Include that full region so this pass
 * can sample a short loading phase. No menu decision uses this pass. */
static BOOL quick_find_loading_probe(LoadingProbe *probe, uintptr_t *panel_seen) {
    typedef struct QuickRegion { uintptr_t base; SIZE_T size; } QuickRegion;
    QuickRegion regions[256];
    unsigned region_count = 0;
    uintptr_t module = (uintptr_t)GetModuleHandleW(NULL);
    uintptr_t cursor = 0x10000u;
    unsigned char *buffer;
    unsigned region_index;
    unsigned named_panels = 0, attached_panels = 0;
    unsigned rejected_branches = 0, rejected_records = 0;
    if (panel_seen) *panel_seen = 0;
    if (!probe || probe->panel || !module) return FALSE;
    while (cursor < 0x00007FFFFFFFFFFFULL) {
        MEMORY_BASIC_INFORMATION mbi;
        uintptr_t end;
        if (!VirtualQuery((LPCVOID)cursor, &mbi, sizeof(mbi))) break;
        end = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
        if (end <= cursor) break;
        if (mbi.State == MEM_COMMIT && mbi.Type == MEM_PRIVATE &&
            readable_protection(mbi.Protect) &&
            mbi.RegionSize >= 16u * 1024u * 1024u &&
            mbi.RegionSize <= 32u * 1024u * 1024u) {
            if (region_count == 256) return FALSE;
            regions[region_count++] = (QuickRegion){(uintptr_t)mbi.BaseAddress, mbi.RegionSize};
        }
        cursor = end;
    }
    buffer = (unsigned char *)HeapAlloc(GetProcessHeap(), 0, SCAN_CHUNK);
    if (!buffer) return FALSE;
    for (region_index = 0; region_index < region_count; ++region_index) {
        QuickRegion region = regions[region_index];
        uintptr_t position, end = region.base + region.size;
        for (position = region.base; position < end;) {
            SIZE_T count = (SIZE_T)((end - position) < SCAN_CHUNK ?
                                    (end - position) : SCAN_CHUNK);
            SIZE_T got = 0, at;
            if (InterlockedCompareExchange(&stop_requested, 0, 0)) {
                HeapFree(GetProcessHeap(), 0, buffer);
                return FALSE;
            }
            if (ReadProcessMemory(GetCurrentProcess(), (LPCVOID)position,
                                  buffer, count, &got) && got == count) {
                for (at = 0; at + sizeof(uintptr_t) <= count; at += sizeof(uintptr_t)) {
                    uintptr_t vtable = 0, address = position + at;
                    Candidate panel;
                    LoadingProbe candidate;
                    memcpy(&vtable, buffer + at, sizeof(vtable));
                    if (vtable != module + UBER_WIDGET_VTABLE_RVA ||
                        !object_name_is(address, "mainmenu_panel")) continue;
                    ++named_panels;
                    if (!read_candidate(address, module + UBER_WIDGET_VTABLE_RVA, &panel) ||
                        !object_name_is(panel.parent, "_layer_") ||
                        !linked_child(panel.parent, address)) continue;
                    ++attached_panels;
                    if (panel_seen && !*panel_seen) *panel_seen = address;
                    if (!loading_probe_discover(address, &candidate)) {
                        ++rejected_branches;
                        continue;
                    }
                    *probe = candidate;
                    if (!loading_probe_record(probe))
                        ++rejected_records;
                    /* A transient failure of the optional trace does not
                     * invalidate a structurally verified loading branch. */
                    loading_probe_quick_summary(named_panels, attached_panels,
                                                rejected_branches, rejected_records, probe);
                    HeapFree(GetProcessHeap(), 0, buffer);
                    return TRUE;
                }
            }
            position += count;
        }
    }
    loading_probe_quick_summary(named_panels, attached_panels,
                                rejected_branches, rejected_records, NULL);
    HeapFree(GetProcessHeap(), 0, buffer);
    return FALSE;
}

/* Other game contexts may retain a same-named achievements window. */
static BOOL resolve_achievements_window(Found *found) {
    unsigned i;
    found->achievements_windows=0;ZeroMemory(&found->achievements,sizeof(found->achievements));
    if (found->settings_windows != 1 || found->achievements_candidate_count > 32 ||
        !object_name_is(found->settings.parent, "windows_layer") ||
        !linked_child(found->settings.parent, found->settings.address)) return FALSE;
    for (i = 0; i < found->achievements_candidate_count; ++i) {
        Candidate candidate = found->achievements_candidates[i];
        for(unsigned j=0;j<i;++j) if(found->achievements_candidates[j].address==candidate.address) return FALSE;
        if (candidate.parent == found->settings.parent &&
            linked_child(candidate.parent, candidate.address)) {
            Candidate current;
            if(!read_candidate(candidate.address,(uintptr_t)GetModuleHandleW(NULL)+WINDOW_VTABLE_RVA,&current) ||
               current.parent!=candidate.parent || !object_name_is(current.address,"achievements_window")) return FALSE;
            found->achievements_windows++;
            /* Representative of the blocking family only. An action target
             * is later chosen by its unique current visible state + model. */
            if(found->achievements_windows==1u) found->achievements = current;
        }
    }
    return found->achievements_windows>0 && found->achievements_windows<=32u;
}

/* All same-named siblings must be accounted for, including retained hidden
 * windows after map exit. Returns LOST for identity/set changes, BLOCKED
 * for any unconfirmed state; a visible target is never chosen by address order. */
static int achievements_family_state(const Found *found,uintptr_t *visible) {
    uintptr_t children[256],again[256];uint32_t count=0,repeat=0;unsigned matched=0,shown=0;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);BOOL blocked=FALSE,unknown=FALSE;
    if(visible)*visible=0;
    if(!found || !found->achievements_windows || found->achievements_windows>32u ||
       found->achievements_candidate_count>32u || !object_name_is(found->settings.parent,"windows_layer") ||
       !child_list(found->settings.parent,children,&count)) return 0;
    for(unsigned i=0;i<count;++i) {
        for(unsigned j=0;j<i;++j)if(children[j]==children[i])return 0;
        uintptr_t vt=0;if(!read_exact(children[i],&vt,8))return 0;
        if(vt!=base+WINDOW_VTABLE_RVA || !object_name_is(children[i],"achievements_window"))continue;
        unsigned identities=0;
        for(unsigned j=0;j<found->achievements_candidate_count;++j)
            if(found->achievements_candidates[j].address==children[i] &&
               found->achievements_candidates[j].parent==found->settings.parent)++identities;
        Candidate first,second;
        if(identities!=1u || !read_candidate(children[i],base+WINDOW_VTABLE_RVA,&first) ||
           first.parent!=found->settings.parent || !linked_child(first.parent,first.address) ||
           !read_candidate(children[i],base+WINDOW_VTABLE_RVA,&second) ||
           first.parent!=second.parent || !object_name_is(children[i],"achievements_window") ||
           ((first.state^second.state)&0xFFFFFu))return 0;
        ++matched;uint32_t flags=first.state&0xFFFFFu;
        if(flags!=0x24018u)blocked=TRUE;
        if(flags==0x24000u){++shown;if(visible)*visible=first.address;}
        else if(flags!=0x24018u)unknown=TRUE;
    }
    if(matched!=found->achievements_windows || !child_list(found->settings.parent,again,&repeat) ||
       count!=repeat || memcmp(children,again,(SIZE_T)count*8u))return 0;
    if(visible && (shown!=1u || unknown))*visible=0;
    return blocked?1:2;
}

/* Closing ACK follows the requested object, not the family's representative. */
static BOOL achievements_closed_member(const Found *found,uintptr_t window) {
    if(!window || achievements_family_state(found,NULL)!=2)return FALSE;
    unsigned matches=0;
    for(unsigned i=0;i<found->achievements_candidate_count;++i)
        if(found->achievements_candidates[i].address==window &&
           found->achievements_candidates[i].parent==found->settings.parent)++matches;
    Candidate first,second;uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    return matches==1u && read_candidate(window,base+WINDOW_VTABLE_RVA,&first) &&
        first.parent==found->settings.parent && object_name_is(window,"achievements_window") &&
        linked_child(first.parent,window) && (first.state&0xFFFFFu)==0x24018u &&
        read_candidate(window,base+WINDOW_VTABLE_RVA,&second) && first.parent==second.parent &&
        (second.state&0xFFFFFu)==0x24018u;
}

static BOOL scan_objects(Found *found, LoadingProbe *probe) {
    uintptr_t module = (uintptr_t)GetModuleHandleW(NULL);
    uintptr_t button_vtable = module + BUTTON_VTABLE_RVA;
    uintptr_t text_vtable = module + TEXT_VTABLE_RVA;
    uintptr_t window_vtable = module + WINDOW_VTABLE_RVA;
    uintptr_t widget_vtable = module + WIDGET_VTABLE_RVA;
    uintptr_t cursor = 0x10000u;
    uint64_t copied = 0;
    BOOL complete = TRUE;
    ULONGLONG last_probe_tick = 0, next_probe_attempt = 0;
    unsigned char *buffer = (unsigned char *)HeapAlloc(GetProcessHeap(), 0, SCAN_CHUNK);
    scan_last_bytes = 0;
    scan_last_failed_blocks = 0;
    if (!buffer || !module) { if (buffer) HeapFree(GetProcessHeap(), 0, buffer); return FALSE; }
    ZeroMemory(found, sizeof(*found));
    /* A temporary read failure must not force another global scan. A stale
     * cached branch is harmless: its phase check rejects it as UNKNOWN. */
    if (probe && !probe->panel) quick_find_loading_probe(probe, NULL);
    while (cursor < 0x00007FFFFFFFFFFFULL && copied < MAX_SCAN_BYTES) {
        MEMORY_BASIC_INFORMATION mbi;
        uintptr_t end, position;
        if (InterlockedCompareExchange(&stop_requested, 0, 0)) { complete = FALSE; break; }
        if (!VirtualQuery((LPCVOID)cursor, &mbi, sizeof(mbi))) break;
        end = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
        if (end <= cursor) break;
        if (mbi.State != MEM_COMMIT || mbi.Type != MEM_PRIVATE || !readable_protection(mbi.Protect)) {
            cursor = end;
            continue;
        }
        for (position = (uintptr_t)mbi.BaseAddress; position < end && copied < MAX_SCAN_BYTES;) {
            SIZE_T count = (SIZE_T)((end - position) < SCAN_CHUNK ? (end - position) : SCAN_CHUNK);
            SIZE_T got = 0, at;
            if (InterlockedCompareExchange(&stop_requested, 0, 0)) { complete = FALSE; break; }
            copied += count;
            if (ReadProcessMemory(GetCurrentProcess(), (LPCVOID)position, buffer, count, &got) && got == count) {
                for (at = 0; at + sizeof(uintptr_t) <= count; at += sizeof(uintptr_t)) {
                    uintptr_t value = 0;
                    memcpy(&value, buffer + at, sizeof(value));
                    if (value == button_vtable || value == text_vtable ||
                        value == window_vtable || value == widget_vtable)
                        inspect_object(position + at, value, found, button_vtable,
                                       text_vtable, window_vtable, widget_vtable);
                }
            } else {
                complete = FALSE;
                ++scan_last_failed_blocks;
            }
            if (probe) {
                ULONGLONG tick = GetTickCount64();
                if (tick - last_probe_tick >= (probe->panel ? 1000u : 250u)) {
                    last_probe_tick = tick;
                    if (!probe->panel && found->buttons[7] == 1 &&
                        tick >= next_probe_attempt) {
                        uintptr_t panel = panel_from_settings_button(&found->button[7]);
                        if (!panel || !loading_probe_discover(panel, probe))
                            next_probe_attempt = tick + 500;
                    }
                    if (probe->panel) loading_probe_record(probe);
                }
            }
            position += count;
        }
        cursor = end;
    }
    HeapFree(GetProcessHeap(), 0, buffer);
    scan_last_bytes = copied;
    if (found->textbox_candidate_count > MAX_TEXT_CANDIDATES ||
        found->tool_dialog_count > MAX_TOOL_DIALOGS) complete = FALSE;
    return complete && copied > 0 && copied < MAX_SCAN_BYTES;
}

static BOOL ng_frontend_identity(void);
#include "gui_root_discovery.inc"

typedef struct Tester {
    uintptr_t root, window, title, message, ok_text, ok_button;
    WCHAR title_text[64], message_text[MAX_TESTER_TEXT], button_text[64];
} Tester;

/* Exact pairs from this EXE's loading_screen localization. The warning body is
 * always read from the live GUI, never assembled from these static strings. */
typedef struct TesterLocale {
    const WCHAR *title, *intro, *button;
} TesterLocale;
static const TesterLocale tester_locales[] = {
    {L"Verificador de hardware", L"Os seguintes erros foram encontrados:", L"Ok"},
    {L"Hardware checker", L"The following errors have been found:", L"Ok"},
    {L"Vérificateur matériel", L"Les erreurs suivantes ont été trouvées\u00a0:", L"OK"},
    {L"Hardware überprüfen", L"Die folgenden Fehler wurden gefunden:", L"Ok"},
    {L"ハードウェアチェッカー", L"以下のエラーが見つかりました：", L"OK"},
    {L"하드웨어 검사", L"다음과 같은 오류가 발견되었습니다:", L"확인"},
    {L"Tester sprzętu", L"Znaleziono następujące błędy:", L"OK"},
    {L"Проверка аппаратного обеспечения", L"Найдены следующие ошибки:", L"OK"},
    {L"硬件检查器", L"发现以下错误：", L"好的"},
    {L"Comprobador de hardware", L"Se han encontrado los siguientes errores:", L"Aceptar"},
    {L"Donanım Kontrolcüsü", L"Şu hatalar bulundu:", L"Tamam"}
};
#define TESTER_LOCALE_COUNT (sizeof(tester_locales) / sizeof(tester_locales[0]))
enum { TESTER_LOCALE_ENGLISH=1,TESTER_LOCALE_POLISH=6 };

static BOOL child_list(uintptr_t parent, uintptr_t out[256], uint32_t *count) {
    uintptr_t array, again;
    uint32_t repeat;
    if (!read_exact(parent + 0xF8u, &array, 8) ||
        !read_exact(parent + 0x104u, count, 4) || *count > 256 ||
        (*count && !read_exact(array, out, *count * 8)) ||
        !read_exact(parent + 0xF8u, &again, 8) || again != array ||
        !read_exact(parent + 0x104u, &repeat, 4) || repeat != *count) return FALSE;
    return TRUE;
}


/* An attached tester is a single window below one _tools_dialog_ container. */
static BOOL build_tester_at_root(uintptr_t address, Tester *tester) {
    uintptr_t module = (uintptr_t)GetModuleHandleW(NULL);
    uintptr_t children[256], nodes[128], parents[128], buttons[TESTER_LOCALE_COUNT] = {0};
    uintptr_t button_texts[TESTER_LOCALE_COUNT] = {0};
    unsigned button_counts[TESTER_LOCALE_COUNT] = {0};
    Candidate root, window, button, row;
    uint32_t count;
    unsigned head = 0, tail = 0, title_count = 0, message_count = 0;
    int title_language = -1, message_language = -1;
    ZeroMemory(tester, sizeof(*tester));
    if (!read_candidate(address, module + WIDGET_VTABLE_RVA, &root) ||
        !object_name_is(address, "_tools_dialog_") ||
        !object_name_is(root.parent, "_root_") ||
        !linked_child(root.parent, address) ||
        !child_list(address, children, &count) || count != 1 ||
        !read_candidate(children[0], module + WINDOW_VTABLE_RVA, &window) ||
        window.parent != address) return FALSE;
    tester->root = address;
    tester->window = window.address;
    nodes[tail] = window.address;
    parents[tail++] = address;
    while (head < tail) {
        uintptr_t node = nodes[head], parent = 0, vtable = 0;
        unsigned i;
        for (i = 0; i < head; ++i) if (nodes[i] == node) return FALSE;
        if (!read_exact(node, &vtable, 8) ||
            !read_exact(node + 0xF0u, &parent, 8) || parent != parents[head]) return FALSE;
        if (vtable == module + TEXT_VTABLE_RVA) {
            WCHAR value[MAX_TESTER_TEXT];
            unsigned locale;
            if (!read_text_field(node, value)) return FALSE;
            for (locale = 0; locale < TESTER_LOCALE_COUNT; ++locale) {
                const TesterLocale *known = &tester_locales[locale];
                size_t prefix = wcslen(known->intro);
                if (wcscmp(value, known->title) == 0) {
                    if (++title_count != 1 || wcslen(value) >= 64) return FALSE;
                    title_language = (int)locale;
                    tester->title = node;
                    wcscpy(tester->title_text, value);
                }
                if (wcsncmp(value, known->intro, prefix) == 0 && value[prefix]) {
                    if (++message_count != 1) return FALSE;
                    message_language = (int)locale;
                    tester->message = node;
                    wcscpy(tester->message_text, value);
                }
                if (wcscmp(value, known->button) == 0 &&
                    read_candidate(parent, module + BUTTON_VTABLE_RVA, &button)) {
                    if (++button_counts[locale] != 1) return FALSE;
                    button_texts[locale] = node;
                    buttons[locale] = button.address;
                }
            }
        }
        if (!child_list(node, children, &count) || tail + count > 128) return FALSE;
        for (i = 0; i < count; ++i) {
            nodes[tail] = children[i];
            parents[tail++] = node;
        }
        ++head;
    }
    if (title_count != 1 || message_count != 1 || title_language < 0 ||
        title_language != message_language || button_counts[title_language] != 1) return FALSE;
    tester->ok_text = button_texts[title_language];
    tester->ok_button = buttons[title_language];
    wcscpy(tester->button_text, tester_locales[title_language].button);
    if (!read_candidate(tester->ok_button, module + BUTTON_VTABLE_RVA, &button) ||
        !read_candidate(button.parent, module + TESTER_ROW_VTABLE_RVA, &row) ||
        !linked_child(row.address, button.address) ||
        !child_list(row.address, children, &count) || count != 1 ||
        children[0] != button.address) return FALSE;
    return TRUE;
}

/* Every cached root and sibling must be known. Exactly expected_active is open;
 * zero means all tool dialogs are closed. This is not a general visibility flag. */
static BOOL tool_dialogs_state_with_type(const Found *found,uintptr_t expected_active,uintptr_t widget_type) {
    unsigned i, matches = 0, active = 0;
    if (!found->tool_dialog_count || found->tool_dialog_count > MAX_TOOL_DIALOGS) return FALSE;
    for (i = 0; i < found->tool_dialog_count; ++i) {
        Candidate root;
        uintptr_t children[256], siblings[256], root_address = found->tool_dialogs[i].parent;
        uint32_t count, sibling_count;
        unsigned j;
        if (!read_candidate(found->tool_dialogs[i].address,
                            widget_type, &root) ||
            root.parent != root_address ||
            !object_name_is(root.address, "_tools_dialog_") ||
            !object_name_is(root.parent, "_root_") ||
            !linked_child(root.parent, root.address) ||
            !child_list(root.address, children, &count)) return FALSE;
        if (root.address == expected_active) {
            if (count != 1) return FALSE;
            ++active;
        } else if (count) return FALSE;
        for (j = 0; j < i; ++j)
            if (found->tool_dialogs[j].parent == root_address) break;
        if (j < i) continue; /* This root's siblings were checked already. */
        if (!child_list(root_address, siblings, &sibling_count)) return FALSE;
        for (j = 0; j < sibling_count; ++j) {
            unsigned k, known = 0;
            unsigned char name[64];
            if (!read_exact(siblings[j] + 0x198u, name, sizeof(name))) return FALSE;
            if (!field_equals(name, "_tools_dialog_")) continue;
            for (k = 0; k < found->tool_dialog_count; ++k)
                if (found->tool_dialogs[k].address == siblings[j] &&
                    found->tool_dialogs[k].parent == root_address) ++known;
            if (known != 1) return FALSE;
            ++matches;
        }
    }
    return matches == found->tool_dialog_count &&
           active == (expected_active ? 1u : 0u);
}

static BOOL tool_dialogs_state(const Found *found,uintptr_t expected_active) {
    uintptr_t module=(uintptr_t)GetModuleHandleW(NULL);
    return tool_dialogs_state_with_type(found,expected_active,module+WIDGET_VTABLE_RVA);
}

/* Unknown or unstable tool dialogs block the menu; absence allows normal startup. */
static BOOL tool_dialogs_empty(const Found *found) {
    return tool_dialogs_state(found, 0);
}

static BOOL find_tester(const Found *found, Tester *tester) {
    unsigned i, active = 0, valid = 0;
    Tester candidate;
    for (i = 0; i < found->tool_dialog_count; ++i) {
        uintptr_t children[256];
        uint32_t count;
        if (!child_list(found->tool_dialogs[i].address, children, &count)) return FALSE;
        if (count) {
            ++active;
            if (build_tester_at_root(found->tool_dialogs[i].address, &candidate)) {
                ++valid;
                *tester = candidate;
            }
        }
    }
    return active == 1 && valid == 1;
}

static BOOL read_tester(const Tester *saved, Tester *current) {
    return build_tester_at_root(saved->root, current) &&
           current->window == saved->window && current->title == saved->title &&
           current->message == saved->message && current->ok_text == saved->ok_text &&
           current->ok_button == saved->ok_button &&
           wcscmp(current->title_text, saved->title_text) == 0 &&
           wcscmp(current->message_text, saved->message_text) == 0 &&
           wcscmp(current->button_text, saved->button_text) == 0;
}

static BOOL tester_context(const Found *found, const Tester *saved, Tester *current) {
    return tool_dialogs_state(found, saved->root) && read_tester(saved, current);
}

static BOOL exact_game_hash(void) {
    WCHAR path[MAX_PATH];
    unsigned char buffer[65536], digest[32];
    DWORD read_count = 0, digest_length = sizeof(digest);
    HCRYPTPROV provider = 0;
    HCRYPTHASH hash = 0;
    HANDLE file = INVALID_HANDLE_VALUE;
    BOOL okay = FALSE;
    if (!GetModuleFileNameW(NULL, path, MAX_PATH)) return FALSE;
    file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                       NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return FALSE;
    if (!CryptAcquireContextW(&provider, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT) ||
        !CryptCreateHash(provider, CALG_SHA_256, 0, 0, &hash)) goto finish;
    for (;;) {
        if (!ReadFile(file, buffer, sizeof(buffer), &read_count, NULL)) goto finish;
        if (read_count == 0) break;
        if (!CryptHashData(hash, buffer, read_count, 0)) goto finish;
    }
    if (!CryptGetHashParam(hash, HP_HASHVAL, digest, &digest_length, 0) || digest_length != sizeof(digest)) goto finish;
    okay = memcmp(digest, expected_sha256, sizeof(digest)) == 0;
finish:
    if (hash) CryptDestroyHash(hash);
    if (provider) CryptReleaseContext(provider, 0);
    CloseHandle(file);
    return okay;
}

/* Cached identity includes every link up to the menu, independently re-read. */
typedef struct Link { uintptr_t address, vtable, parent; } Link;
typedef struct Menu {
    Found found;
    Link chain[MENU_COUNT][32];
    unsigned depths[MENU_COUNT], order[MENU_COUNT], count,public_locale;
    uintptr_t panel;
    BOOL root_snapshot;
} Menu;

static BOOL menu_tester_context(const Menu *menu, const Tester *saved,
                                Tester *current) {
    return (!menu->root_snapshot || gui_roots_match_found(&menu->found)) &&
           tester_context(&menu->found, saved, current);
}

typedef enum Context { CONTEXT_LOST, CONTEXT_BLOCKED, CONTEXT_MENU } Context;

static BOOL menu_panel_attached_to_root(const Menu *menu,uintptr_t panel_type,uintptr_t root_type) {
    uintptr_t layer = 0, root = 0, root_vtable = 0, root_parent = 0;
    Candidate panel;
    unsigned i, matches = 0;
    if (!menu->panel ||
        !read_candidate(menu->panel, panel_type, &panel) ||
        !object_name_is(menu->panel, "mainmenu_panel") ||
        !object_name_is(panel.parent, "_layer_") ||
        !linked_child(panel.parent, menu->panel)) return FALSE;
    layer = panel.parent;
    if (!read_exact(layer + 0xF0u, &root, sizeof(root)) ||
        !read_exact(root, &root_vtable, sizeof(root_vtable)) ||
        root_vtable != root_type ||
        !read_exact(root + 0xF0u, &root_parent, sizeof(root_parent)) ||
        root_parent || !object_name_is(root, "_root_") ||
        !linked_child(root, layer)) return FALSE;
    for (i = 0; i < menu->found.tool_dialog_count; ++i)
        if (menu->found.tool_dialogs[i].parent == root) ++matches;
    return matches == 1;
}

static BOOL menu_panel_attached_to_known_root(const Menu *menu) {
    uintptr_t module=(uintptr_t)GetModuleHandleW(NULL);
    return menu_panel_attached_to_root(menu,module+UBER_WIDGET_VTABLE_RVA,module+WIDGET_VTABLE_RVA);
}

static BOOL read_chain(uintptr_t start, Link links[32], unsigned *depth) {
    uintptr_t at = start;
    unsigned i, j;
    *depth = 0;
    for (i = 0; i < 32; ++i) {
        Link *link = &links[i];
        for (j = 0; j < i; ++j) if (links[j].address == at) return FALSE;
        link->address = at;
        if (!read_exact(at, &link->vtable, 8) || !read_exact(at + 0xF0, &link->parent, 8)) return FALSE;
        if (object_name_is(at, "mainmenu_panel")) { *depth = i + 1; return TRUE; }
        if (!linked_child(link->parent, at)) return FALSE;
        at = link->parent;
    }
    return FALSE;
}

#include "menu_info.inc"
#include "menu_account.inc"
#include "menu_entries.inc"

static BOOL read_label(uintptr_t address, unsigned index, WCHAR out[64]) {
    unsigned char field[64];
    char bytes[64];
    uintptr_t pointer;
    size_t length = strlen(label_texts[index]) + 1;
    if (!read_exact(address + C0DB_TEXTBOX_APPLIED_TEXT_OFFSET, field, sizeof(field))) return FALSE;
    if (memcmp(field, label_texts[index], length) == 0) memcpy(bytes, field, length);
    else {
        memcpy(&pointer, field, 8);
        if (!read_exact(pointer, bytes, length) || memcmp(bytes, label_texts[index], length)) return FALSE;
    }
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes, -1, out, 64) > 0;
}

static Context read_menu(const Menu *menu, WCHAR labels[MENU_COUNT][64]) {
    const Found *f = &menu->found;
    uintptr_t module = (uintptr_t)GetModuleHandleW(NULL);
    Candidate settings, achievements, after_s, after_a;
    BOOL known_windows;
    unsigned i;
    if ((menu->root_snapshot && (!gui_roots_match_found(f) ||
            (f->tool_dialog_count==1u && !ng_frontend_identity()))) ||
        !menu_panel_attached_to_known_root(menu) ||
        f->settings_windows != 1 || !f->achievements_windows || f->achievements_windows>32u ||
        !read_candidate(f->settings.address, module + WINDOW_VTABLE_RVA, &settings) ||
        !read_candidate(f->achievements.address, module + WINDOW_VTABLE_RVA, &achievements) ||
        settings.parent != f->settings.parent || achievements.parent != settings.parent ||
        !object_name_is(settings.address, "jomini_settings_window") ||
        !object_name_is(achievements.address, "achievements_window") ||
        !object_name_is(settings.parent, "windows_layer") ||
        !linked_child(settings.parent, settings.address) ||
        !linked_child(settings.parent, achievements.address)) return CONTEXT_LOST;
    for (i = 0; i < menu->count; ++i) {
        unsigned item = menu->order[i];
        Candidate button, textbox;
        Link chain[32];
        unsigned depth;
        WCHAR repeat[64];
        if (f->buttons[item] != 1 || f->textboxes[item] != 1 ||
            !read_candidate(f->button[item].address, module + BUTTON_VTABLE_RVA, &button) ||
            !read_candidate(f->textbox[item].address, module + TEXT_VTABLE_RVA, &textbox) ||
            button.parent != f->button[item].parent ||
            owning_button(textbox.parent, module + BUTTON_VTABLE_RVA) != button.address ||
            (button_names[item] ? !object_name_is(button.address, button_names[item]) :
                (button.parent != f->button[7].parent ||
                 !directly_before(button.parent, button.address, f->button[7].address))) ||
            !read_chain(textbox.address, chain, &depth) || depth != menu->depths[item] ||
            memcmp(chain, menu->chain[item], depth * sizeof(Link)) ||
            !read_label(textbox.address, item, labels[item]) ||
            !read_label(textbox.address, item, repeat) || wcscmp(labels[item], repeat)) return CONTEXT_LOST;
    }
    if (!read_candidate(settings.address, module + WINDOW_VTABLE_RVA, &after_s) ||
        !read_candidate(achievements.address, module + WINDOW_VTABLE_RVA, &after_a) ||
        after_s.parent != settings.parent || after_a.parent != achievements.parent) return CONTEXT_LOST;
    /* CPdxGuiWidget constructor RVA 30DB3C0 writes a 16-bit flag field at
     * D8 and clears only the low nibble at DA. DB and DA's high nibble are
     * outside the 20-bit flags, not additional visibility states. All seven
     * independently observed bare-menu pairs normalize to this same pair.
     * Preserve every initialized flag, ancestry, dialog and label check;
     * this does not establish per-control visibility or enable activation.
     */
    known_windows = (settings.state & 0x000fffffu) == 0x4018u &&
                    (achievements.state & 0x000fffffu) == 0x24018u;
    int family=achievements_family_state(f,NULL);
    if(!family)return CONTEXT_LOST;
    if (!known_windows || family!=2 ||
        ((after_s.state ^ settings.state) & 0x000fffffu) ||
        ((after_a.state ^ achievements.state) & 0x000fffffu)) return CONTEXT_BLOCKED;
    if (!menu_panel_attached_to_known_root(menu)) return CONTEXT_LOST;
    if (!tool_dialogs_empty(f)) return CONTEXT_BLOCKED;
    if(menu->root_snapshot && f->tool_dialog_count==1u && !ng_frontend_identity())return CONTEXT_LOST;
    return CONTEXT_MENU;
}

static BOOL build_menu_from_found_with_type(Menu *menu,uintptr_t button_vtable,unsigned locale) {
    Found *found = &menu->found;
    const char *const *captions=menu_public_labels(locale);
    unsigned i, index;
    uintptr_t panel = 0;
    if (found->textbox_candidate_count > MAX_TEXT_CANDIDATES ||
        found->buttons[7] != 1) return FALSE;
    for (index = 0; index < found->textbox_candidate_count; ++index) {
        Candidate text = found->textbox_candidates[index];
        uintptr_t owner = owning_button(text.parent, button_vtable);
        unsigned char field[64];
        if (!owner || !read_exact(text.address + C0DB_TEXTBOX_APPLIED_TEXT_OFFSET, field, sizeof(field))) continue;
        for (i = 0; i < MENU_COUNT; ++i) {
            if (!field_equals(field, captions[i])) continue;
            if (i == 6) {
                Candidate button;
                if (read_candidate(owner, button_vtable, &button) &&
                    button.parent == found->button[7].parent &&
                    directly_before(button.parent, owner, found->button[7].address)) {
                    found->buttons[i]++;
                    found->button[i] = button;
                    found->textboxes[i]++;
                    found->textbox[i] = text;
                }
            } else if (found->buttons[i] == 1 && owner == found->button[i].address) {
                found->textboxes[i]++;
                found->textbox[i] = text;
            }
            break;
        }
    }
    for (i = 0; i < MENU_COUNT; ++i) {
        unsigned depth;
        if (found->buttons[i] != 1 || found->textboxes[i] != 1) {
            if (optional_item(i)) continue;
            return FALSE;
        }
        if (!read_chain(found->textbox[i].address, menu->chain[i], &depth)) {
            if (optional_item(i)) continue;
            return FALSE;
        }
        menu->depths[i] = depth;
        if (panel && panel != menu->chain[i][depth - 1].address) return FALSE;
        panel = menu->chain[i][depth - 1].address;
        menu->order[menu->count++] = i;
    }
    menu->panel = panel;
    return menu->count >= 3 && panel != 0;
}

static BOOL build_menu_from_found(Menu *menu) {
    return build_menu_from_found_with_type(menu,(uintptr_t)GetModuleHandleW(NULL)+BUTTON_VTABLE_RVA,MENU_LOCALE_POLISH);
}

typedef enum Discovery { DISCOVERY_NONE, DISCOVERY_TESTER, DISCOVERY_MENU } Discovery;

static BOOL empty_pre_menu_snapshot(const Found *found) {
    unsigned i;
    if (!found->tool_dialog_count || found->settings_windows ||
        found->textbox_candidate_count) return FALSE;
    for (i = 0; i < MENU_COUNT; ++i)
        if (found->buttons[i]) return FALSE;
    return TRUE;
}

static Discovery discover_context(Menu *menu, Tester *tester,
                                  LoadingProbe *probe, BOOL *early_empty,
                                  BOOL allow_full_scan) {
    BOOL scan_complete;
    Context narrow_context = CONTEXT_LOST;
    ULONGLONG started = GetTickCount64();
    WCHAR narrow_labels[MENU_COUNT][64] = {{0}};
    *early_empty = FALSE;
    ZeroMemory(menu, sizeof(*menu));
    scan_last_bytes = 0;
    scan_last_failed_blocks = 0;
    if (discover_gui_dialogs_from_roots(&menu->found) &&
        gui_roots_match_found(&menu->found) &&
        find_tester(&menu->found, tester) &&
        tool_dialogs_state(&menu->found, tester->root) &&
        gui_roots_match_found(&menu->found)) {
        menu->root_snapshot = TRUE;
        menu_discovery_log(L"root_tester_confirmed", &menu->found,
                           GetTickCount64() - started);
        return DISCOVERY_TESTER;
    }
    ZeroMemory(menu, sizeof(*menu));
    if (discover_gui_from_roots(&menu->found, probe) &&
        gui_roots_match_found(&menu->found)) {
        menu->root_snapshot = TRUE;
        if (find_tester(&menu->found, tester) &&
            tool_dialogs_state(&menu->found, tester->root) &&
            gui_roots_match_found(&menu->found)) {
            menu_discovery_log(L"root_tester_confirmed", &menu->found,
                               GetTickCount64() - started);
            return DISCOVERY_TESTER;
        }
        if (tool_dialogs_empty(&menu->found) &&
            resolve_achievements_window(&menu->found) &&
            build_menu_from_found(menu) &&
            ((narrow_context=read_menu(menu,narrow_labels))==CONTEXT_MENU ||
             narrow_context==CONTEXT_BLOCKED) &&
            tool_dialogs_empty(&menu->found) &&
            gui_roots_match_found(&menu->found)) {
            /* Discovery retains the attached frontend, including an open
             * supported window. Each controller still proves its own current
             * surface; CONTEXT_BLOCKED never opens ordinary menu input. */
            menu_discovery_log(narrow_context==CONTEXT_MENU?L"root_menu_confirmed":
                               L"root_frontend_blocked", &menu->found,
                               GetTickCount64() - started);
            return DISCOVERY_MENU;
        }
    }
    ZeroMemory(menu, sizeof(*menu));
    /* A changing root during startup should not trap this worker in a wide
     * scan while the GUI finishes attaching. Retry only the bounded tree;
     * the caller retains a finite deadline for the original fallback. */
    if (!allow_full_scan) return DISCOVERY_NONE;
    menu_discovery_log(L"scan_begin", NULL, 0);
    scan_complete = scan_objects(&menu->found, probe);
    /* The named settings button can identify the attached panel even when
     * an unrelated memory block made the global scan incomplete. This is
     * diagnostic only; the menu still requires a complete scan below. */
    if (menu->found.buttons[7] == 1) {
        Link chain[32];
        unsigned depth;
        Candidate panel;
        if (read_chain(menu->found.button[7].address, chain, &depth) &&
            read_candidate(chain[depth - 1].address,
                           (uintptr_t)GetModuleHandleW(NULL) + UBER_WIDGET_VTABLE_RVA,
                           &panel) &&
            object_name_is(panel.parent, "_layer_") &&
            linked_child(panel.parent, panel.address)) {
            menu->found.panel = panel;
            menu->found.panels = 1;
        }
    }
    if (!scan_complete) {
        menu_discovery_log(L"scan_incomplete", &menu->found,
                           GetTickCount64() - started);
        return DISCOVERY_NONE;
    }
    if (find_tester(&menu->found, tester) &&
        tool_dialogs_state(&menu->found, tester->root)) {
        menu_discovery_log(L"tester_confirmed", &menu->found,
                           GetTickCount64() - started);
        return DISCOVERY_TESTER;
    }
    if (!tool_dialogs_empty(&menu->found)) {
        menu_discovery_log(L"dialogs_not_empty", &menu->found,
                           GetTickCount64() - started);
        return DISCOVERY_NONE;
    }
    *early_empty = empty_pre_menu_snapshot(&menu->found);
    if (!resolve_achievements_window(&menu->found)) {
        menu_discovery_log(L"achievements_unresolved", &menu->found,
                           GetTickCount64() - started);
        return DISCOVERY_NONE;
    }
    if (!build_menu_from_found(menu)) {
        menu_discovery_log(L"menu_structure_rejected", &menu->found,
                           GetTickCount64() - started);
        return DISCOVERY_NONE;
    }
    menu_discovery_log(L"menu_discovered", &menu->found,
                       GetTickCount64() - started);
    return DISCOVERY_MENU;
}

/* A complete menu may already have been found by the tester's full scan.
 * Rebuild only from that same-session snapshot after the tester closes. Any
 * missing item, changed link, unknown window state or dialog falls back to
 * the existing global scan; no saved address is trusted across game starts. */
static BOOL restore_menu_after_tester(Menu *menu) {
    Menu candidate;
    WCHAR labels[MENU_COUNT][64] = {{0}};
    if ((menu->root_snapshot && !gui_roots_match_found(&menu->found)) ||
        menu->count || menu->found.panels != 1 ||
        menu->found.buttons[7] != 1 || !menu->found.panel.address ||
        menu->found.achievements_windows ||
        !tool_dialogs_empty(&menu->found) ||
        panel_from_settings_button(&menu->found.button[7]) !=
            menu->found.panel.address) return FALSE;
    candidate = *menu;
    if (!resolve_achievements_window(&candidate.found) ||
        !build_menu_from_found(&candidate) ||
        candidate.count != MENU_COUNT ||
        candidate.panel != candidate.found.panel.address ||
        read_menu(&candidate, labels) != CONTEXT_MENU ||
        !tool_dialogs_empty(&candidate.found)) return FALSE;
    *menu = candidate;
    return TRUE;
}

static BOOL own_window_foreground(void) {
    DWORD pid = 0;
    HWND window = GetForegroundWindow();
    WCHAR klass[64];
    if (!window || !IsWindowEnabled(window) || !IsWindowVisible(window)) return FALSE;
    GetWindowThreadProcessId(window, &pid);
    if (pid != GetCurrentProcessId()) return FALSE;
    /* Native dialogs, including the early tester, are not the game menu. */
    if (!GetClassNameW(window, klass, 64) || wcscmp(klass, L"#32770") == 0) return FALSE;
    return TRUE;
}

typedef unsigned long (__stdcall *NvdaFunction)(void);
typedef unsigned long (__stdcall *SpeakFunction)(const wchar_t *);
typedef struct Speech { HMODULE dll; NvdaFunction test, cancel; SpeakFunction speak; } Speech;
static BOOL load_speech(HMODULE self, Speech *speech) {
    WCHAR path[MAX_PATH], *slash;
    union { FARPROC raw; NvdaFunction typed; } f;
    union { FARPROC raw; SpeakFunction typed; } s;
    if (!GetModuleFileNameW(self, path, MAX_PATH)) return FALSE;
    slash = wcsrchr(path, L'\\');
    if (!slash || slash - path > MAX_PATH - 26) return FALSE;
    wcscpy(slash + 1, L"nvdaControllerClient.dll");
    speech->dll = LoadLibraryW(path);
    if (!speech->dll) return FALSE;
    f.raw = GetProcAddress(speech->dll, "nvdaController_testIfRunning"); speech->test = f.typed;
    f.raw = GetProcAddress(speech->dll, "nvdaController_cancelSpeech"); speech->cancel = f.typed;
    s.raw = GetProcAddress(speech->dll, "nvdaController_speakText"); speech->speak = s.typed;
    return speech->test && speech->cancel && speech->speak;
}
static BOOL say(Speech *speech, const WCHAR *text) {
    if (!own_window_foreground() || speech->test() != 0) return FALSE;
    if (speech->cancel() != 0 || !own_window_foreground()) return FALSE;
    BOOL okay = speech->speak(text) == 0;
    core_status(okay ? text : L"NVDA nie przyjęła mowy; nawigacja wstrzymana.");
    return okay;
}

/* Hook callback never scans memory, logs, or calls the NVDA RPC API. */
static SRWLOCK input_lock = SRWLOCK_INIT;
static LONG input_ready;
static DWORD input_tick;
static HWND input_window;
static int queue[16], queue_count;
static DWORD queue_ticks[16], last_input_tick;
static BOOL held[10], swallowed[10];
static unsigned input_credits_mode;
static volatile LONG enter_unavailable_notice;
enum {INPUT_UNAVAILABLE_NOT_READY=1u,INPUT_UNAVAILABLE_AGE=2u,
      INPUT_UNAVAILABLE_WINDOW=4u,INPUT_UNAVAILABLE_CONTEXT=8u};
typedef struct InputUnavailableSnapshot {
    unsigned reason_bits,mode;
    DWORD age_ms;
    BOOL injected;
} InputUnavailableSnapshot;
static InputUnavailableSnapshot enter_unavailable_snapshot;
static BOOL toggle_held, toggle_swallowed;
static volatile LONG navigation_paused, pause_generation;
static HANDLE hook_started;
static HHOOK keyboard_hook;

static BOOL input_allowed(BOOL ready, BOOL foreground, BOOL modifiers, DWORD age) {
    return ready && foreground && !modifiers && age < 300;
}
static InputUnavailableSnapshot input_unavailable_sample(BOOL ready,BOOL foreground,
    BOOL context,unsigned mode,DWORD age,BOOL injected) {
    InputUnavailableSnapshot sample={0};
    sample.reason_bits=(!ready?INPUT_UNAVAILABLE_NOT_READY:0u) |
        (age>=300u?INPUT_UNAVAILABLE_AGE:0u) |
        (!foreground?INPUT_UNAVAILABLE_WINDOW:0u) |
        (!context?INPUT_UNAVAILABLE_CONTEXT:0u);
    sample.mode=mode;sample.age_ms=age;sample.injected=injected;return sample;
}
/* Called under input_lock, after the ordinary down/up ownership decoder.
 * Record only the first unavailable down, including its synthetic marker.
 * No memory discovery, I/O, speech or additional native calls in the hook. */
static BOOL input_unavailable_event_locked(DWORD key,BOOL down,BOOL foreground,
    BOOL paused,BOOL modifiers,BOOL allowed,BOOL was_held,const InputUnavailableSnapshot *sample) {
    if(key!=VK_RETURN || !down || !foreground || paused || modifiers || allowed)return FALSE;
    swallowed[4]=TRUE;
    if(!was_held && !enter_unavailable_notice) {
        enter_unavailable_snapshot=*sample;enter_unavailable_notice=1;
    }
    return TRUE;
}
static BOOL input_unavailable_take(InputUnavailableSnapshot *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    AcquireSRWLockExclusive(&input_lock);
    BOOL present=enter_unavailable_notice!=0;
    if(present)*out=enter_unavailable_snapshot;
    enter_unavailable_notice=0;ZeroMemory(&enter_unavailable_snapshot,sizeof(enter_unavailable_snapshot));
    ReleaseSRWLockExclusive(&input_lock);return present;
}
enum { NAV_PREVIOUS = -1, NAV_NEXT = 1, NAV_FIRST = -2, NAV_LAST = 2, NAV_ACTIVATE = 3, NAV_BACK = 4,
       NAV_RIGHT = 5, NAV_LEFT = 6, NAV_TOGGLE=7, NAV_AREA_NEXT=8, NAV_AREA_PREV=9 };
enum { INPUT_MODE_SETTINGS=5,INPUT_MODE_DLC_MODS=10,INPUT_MODE_TOOLTIP=11,INPUT_MODE_RULES=12 };
#include "new_game_input.inc"
#include "settings_input_capture.inc"
#include "tooltip_input.inc"
static int move_selection(int current, int action, unsigned count) {
    int next;
    if (!count) return -1;
    if (action == NAV_FIRST) return 0;
    if (action == NAV_LAST) return (int)count - 1;
    next = current + action;
    return next < 0 ? 0 : (next >= (int)count ? (int)count - 1 : next);
}
static BOOL format_tester_item(const Tester *tester, int selection, BOOL opening,
                               BOOL resumed, int edge_direction,
                               WCHAR out[MAX_TESTER_SPEECH]) {
    const WCHAR *resume = resumed ? L"Nawigacja EU5 wznowiona. " : L"";
    const WCHAR *list = opening ? L"Lista 2 elementów testera sprzętu z pamięci EU5. " : L"";
    const WCHAR *edge = edge_direction < 0 ? L"Początek listy. " :
                         edge_direction > 0 ? L"Koniec listy. " : L"";
    BOOL supported=!wcscmp(tester->title_text,L"Tester sprzętu") && !wcscmp(tester->button_text,L"OK");
    const WCHAR *button_action=supported ? L"Enter sprawdza stan i zamyka tester jego przyciskiem OK." :
        L"Aktywacja tego wariantu testera nie jest jeszcze obsługiwana.";
    int written;
    if (selection == 0)
        written = swprintf(out, MAX_TESTER_SPEECH,
            L"%ls%ls%ls%ls. Komunikat, 1 z 2. %ls%ls",
            resume, list, edge, tester->title_text, tester->message_text,
            opening ? L" Strzałki góra i dół zmieniają wybór. Home: komunikat, End: przycisk." : L"");
    else if (selection == 1)
        written = swprintf(out, MAX_TESTER_SPEECH,
            L"%ls%ls%ls%ls. Przycisk, 2 z 2. %ls",
            resume, list, edge, tester->button_text,button_action);
    else return FALSE;
    return written > 0 && written < (int)MAX_TESTER_SPEECH;
}
/* Called under input_lock in production; also exercised without a real hook. */
static BOOL navigation_event_with_shift(DWORD key, BOOL down, BOOL up, BOOL allowed, BOOL shift) {
    unsigned i;
    int action;
    BOOL consume;
    switch (key) {
        case VK_UP: i = 0; action = NAV_PREVIOUS; break;
        case VK_DOWN: i = 1; action = NAV_NEXT; break;
        case VK_HOME: i = 2; action = NAV_FIRST; break;
        case VK_END: i = 3; action = NAV_LAST; break;
        case VK_RETURN: i = 4; action = NAV_ACTIVATE; break;
        case VK_ESCAPE: i = 5; action = NAV_BACK; break;
        case VK_RIGHT: i = 6; action = NAV_RIGHT; break;
        case VK_LEFT: i = 7; action = NAV_LEFT; break;
        case VK_SPACE: i=8; action=NAV_TOGGLE; break;
        /* One physical Tab slot owns down/up, regardless of a later Shift
         * release or context change. Direction belongs to the queued down. */
        case VK_TAB: i=9; action=shift?NAV_AREA_PREV:NAV_AREA_NEXT; break;
        default: return FALSE;
    }
    if (up) {
        consume = swallowed[i];
        held[i] = swallowed[i] = FALSE;
        return consume;
    }
    if (!down) return FALSE;
    if (!held[i] && allowed) {
        if (queue_count < 16) { queue_ticks[queue_count]=GetTickCount(); queue[queue_count++] = action; }
        else { input_ready = FALSE; queue_count = 0; }
        swallowed[i] = TRUE;
    }
    held[i] = TRUE;
    return swallowed[i];
}
static BOOL navigation_event(DWORD key, BOOL down, BOOL up, BOOL allowed) {
    return navigation_event_with_shift(key,down,up,allowed,FALSE);
}
/* Ctrl+Shift+F12 yields navigation keys to NVDA until pressed again. Call under input_lock. */
static BOOL pause_event(BOOL down, BOOL up, BOOL chord, BOOL foreground) {
    BOOL consume;
    if (up) {
        consume = toggle_swallowed;
        toggle_held = toggle_swallowed = FALSE;
        return consume;
    }
    if (!down) return FALSE;
    if (!toggle_held && chord && foreground) {
        InterlockedExchange(&navigation_paused,
            !InterlockedCompareExchange(&navigation_paused, 0, 0));
        InterlockedIncrement(&pause_generation);
        input_ready = FALSE;
        queue_count = 0;
        input_window = NULL;
        tt_input_invalidate_locked();
        toggle_swallowed = TRUE;
    }
    toggle_held = TRUE;
    return toggle_swallowed;
}
static void gate_input_mode(BOOL ready,unsigned credits_mode) {
    AcquireSRWLockExclusive(&input_lock);
    ready = ready && !InterlockedCompareExchange(&navigation_paused, 0, 0);
    if (!ready) {queue_count = 0;tt_input_invalidate_locked();}
    input_ready = ready;
    input_credits_mode=ready ? credits_mode : 0;
    input_tick = GetTickCount();
    input_window = ready ? GetForegroundWindow() : NULL;
    ReleaseSRWLockExclusive(&input_lock);
}
static void gate_input(BOOL ready) { gate_input_mode(ready,FALSE); }
static BOOL input_context_key(DWORD key,unsigned credits_mode) {
    if(credits_mode==2) return key==VK_ESCAPE;
    if(key==VK_TAB) return credits_mode==INPUT_MODE_SETTINGS || credits_mode==INPUT_MODE_DLC_MODS || credits_mode==INPUT_MODE_TOOLTIP ||
        credits_mode==INPUT_MODE_MAP || credits_mode==INPUT_MODE_MAP_TREE || credits_mode==INPUT_MODE_MAP_CONTENT || credits_mode==INPUT_MODE_RULES || credits_mode==INPUT_MODE_MAP_LIST_BUTTON;
    if(key==VK_SPACE) return credits_mode==4 || credits_mode==INPUT_MODE_SETTINGS || credits_mode==INPUT_MODE_NEW_GAME || credits_mode==INPUT_MODE_DLC_MODS || credits_mode==INPUT_MODE_RULES || credits_mode==INPUT_MODE_MAP_LIST_BUTTON;
    if(key==VK_LEFT || key==VK_RIGHT) return credits_mode==3 || credits_mode==INPUT_MODE_SETTINGS || credits_mode==INPUT_MODE_MAP_TREE || credits_mode==INPUT_MODE_MAP_CONTENT || credits_mode==INPUT_MODE_DLC_MODS || credits_mode==INPUT_MODE_RULES;
    return (credits_mode && key==VK_ESCAPE) || key==VK_UP || key==VK_DOWN || key==VK_HOME || key==VK_END || key==VK_RETURN;
}
/* A refused Enter was never queued. Let the existing full Rules controller
 * perform its pure current-state check this tick instead of starving it with
 * another100ms skip. Serial ownership is only routing, never a fresh proof;
 * mode0 also covers a revoked gate after genuine Rules source loss. */
static BOOL input_unavailable_rules_poll(const InputUnavailableSnapshot *sample,BOOL rules_owned) {
    return sample && rules_owned && (sample->mode==0u || sample->mode==INPUT_MODE_RULES);
}
/* Shift is navigation syntax only for Tab in the settings/map areas. This
 * does not relax modifiers accepted by actions or any other existing view. */
static BOOL input_key_modifiers(DWORD key,unsigned mode,BOOL control,BOOL shift,BOOL other) {
    return control || other || (shift && !(key==VK_TAB &&
        (mode==INPUT_MODE_SETTINGS || mode==INPUT_MODE_MAP || mode==INPUT_MODE_MAP_TREE || mode==INPUT_MODE_MAP_CONTENT || mode==INPUT_MODE_DLC_MODS || mode==INPUT_MODE_TOOLTIP || mode==INPUT_MODE_RULES || mode==INPUT_MODE_MAP_LIST_BUTTON)));
}
static LRESULT CALLBACK keyboard_proc(int code, WPARAM message, LPARAM data) {
    KBDLLHOOKSTRUCT *key = (KBDLLHOOKSTRUCT *)data;
    BOOL consume = FALSE;
    if (code == HC_ACTION) {
        BOOL down = message == WM_KEYDOWN || message == WM_SYSKEYDOWN;
        BOOL up = message == WM_KEYUP || message == WM_SYSKEYUP;
        BOOL control = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
        BOOL shift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
        BOOL other = ((GetAsyncKeyState(VK_MENU) | GetAsyncKeyState(VK_LWIN) |
            GetAsyncKeyState(VK_RWIN) | GetAsyncKeyState(VK_INSERT) |
            GetAsyncKeyState(VK_CAPITAL)) & 0x8000) != 0;
        AcquireSRWLockExclusive(&input_lock);
        BOOL game_foreground = own_window_foreground();
        BOOL injected=(key->flags&LLKHF_INJECTED)!=0;
        tt_input_observe_alt(key,down,up,injected);
        BOOL release_owned=up && !injected && navigation_event(key->vkCode,FALSE,TRUE,FALSE);
        int capture_event=0;
        if(key->vkCode==TT_KEY_VK_T &&
           ((!injected && up && tt_input_key.owned) ||
            (!si_capture.shield && !si_capture.forward_up && si_capture.phase==SI_CAPTURE_IDLE))) {
            consume=tt_input_event(key,down,up,game_foreground,injected);
        } else if(injected && (si_capture.shield || si_capture.forward_up || si_capture.phase!=SI_CAPTURE_IDLE)) {
            /* A synthetic release must not clear ownership of a real held
             * navigation key or a forwarded capture key. */
            capture_event=si_capture_event(key->vkCode,down,up,game_foreground,TRUE,GetTickCount());
            consume=capture_event>0;
        } else if(release_owned) {
            consume=TRUE;if(key->vkCode<256) {si_capture.held[key->vkCode]=FALSE;si_capture.owned[key->vkCode]=FALSE;}
        } else if(key->vkCode==VK_F12 && up && !injected && toggle_swallowed) {
            /* Pause owns its matching key-up even if Ctrl/Shift have already
             * been released while the input popup shields other keys. */
            consume=pause_event(FALSE,TRUE,FALSE,game_foreground);
            si_capture.held[VK_F12]=FALSE;si_capture.owned[VK_F12]=FALSE;
        } else if(key->vkCode==VK_F12 && down && !injected && control && shift && !other && game_foreground &&
                  !(si_capture.forward_up && si_capture.key==VK_F12)) {
            consume=pause_event(down,up,TRUE,TRUE);
            if(consume && si_capture.shield && si_capture.phase!=SI_CAPTURE_IDLE) si_capture.phase=SI_CAPTURE_STOP;
        } else if((capture_event=si_capture_event(key->vkCode,down,up,game_foreground,
                  injected,GetTickCount()))!=0) {
            consume=capture_event>0;
        } else if (key->vkCode == VK_F12)
            consume = pause_event(down, up, control && shift && !other, game_foreground);
        else {
            BOOL foreground = game_foreground && GetForegroundWindow() == input_window;
            if (!foreground) { input_ready = FALSE; queue_count = 0;tt_input_invalidate_locked(); }
            BOOL paused=InterlockedCompareExchange(&navigation_paused,0,0)!=0;
            BOOL modifiers=input_key_modifiers(key->vkCode,input_credits_mode,control,shift,other);
            if(ng_input_synthetic_block(key->vkCode,injected,input_credits_mode,input_ready && !modifiers,foreground,paused)) {
                /* Preserve ownership of real held keys and their releases. */
                consume=TRUE;
            } else if(injected && (input_credits_mode==INPUT_MODE_NEW_GAME || input_credits_mode==INPUT_MODE_MAP || input_credits_mode==INPUT_MODE_MAP_TREE || input_credits_mode==INPUT_MODE_MAP_CONTENT || input_credits_mode==INPUT_MODE_RULES || input_credits_mode==INPUT_MODE_MAP_LIST_BUTTON) && modifiers) {
                /* NVDA/system chords pass through without touching a real
                 * navigation key's ownership or the accessibility queue. */
                consume=FALSE;
            } else {
            DWORD input_age=GetTickCount()-input_tick;
            BOOL context_key=input_context_key(key->vkCode,input_credits_mode);
            BOOL allowed=input_allowed(input_ready && !paused,foreground,modifiers,input_age);
            allowed=allowed && context_key;
            InputUnavailableSnapshot unavailable=input_unavailable_sample(input_ready,foreground,
                context_key,input_credits_mode,input_age,injected);
            BOOL enter_was_held=held[4];
            consume = key->vkCode==VK_TAB ? navigation_event_with_shift(key->vkCode,down,up,allowed,shift) :
                navigation_event(key->vkCode,down,up,allowed);
            /* An unready accessibility context must not fall back to the
             * game's native Enter. Pause and modified keys remain separate. */
            if(input_unavailable_event_locked(key->vkCode,down,game_foreground,paused,
               control || shift || other,allowed,enter_was_held,&unavailable))consume=TRUE;
            }
        }
        ReleaseSRWLockExclusive(&input_lock);
    }
    return consume ? 1 : CallNextHookEx(NULL, code, message, data);
}
static DWORD WINAPI input_thread(void *module) {
    MSG message;
    PeekMessageW(&message, NULL, 0, 0, PM_NOREMOVE);
    held[0] = (GetAsyncKeyState(VK_UP) & 0x8000) != 0;
    held[1] = (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0;
    held[2] = (GetAsyncKeyState(VK_HOME) & 0x8000) != 0;
    held[3] = (GetAsyncKeyState(VK_END) & 0x8000) != 0;
    held[4] = (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0;
    held[5] = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
    held[6] = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
    held[7] = (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
    held[8] = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
    held[9] = (GetAsyncKeyState(VK_TAB) & 0x8000) != 0;
    toggle_held = (GetAsyncKeyState(VK_F12) & 0x8000) != 0;
    tt_key_seed(&tt_input_key,(GetAsyncKeyState(TT_KEY_VK_T)&0x8000)!=0);
    keyboard_hook = SetWindowsHookExW(WH_KEYBOARD_LL, keyboard_proc, (HMODULE)module, 0);
    SetEvent(hook_started);
    if (!keyboard_hook) return 1;
    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    UnhookWindowsHookEx(keyboard_hook);
    return 0;
}
static BOOL input_pending(void) {
    BOOL pending;AcquireSRWLockShared(&input_lock);
    pending=queue_count!=0;ReleaseSRWLockShared(&input_lock);return pending;
}
static int take_input(void) {
    int direction = 0;
    AcquireSRWLockExclusive(&input_lock);
    if (queue_count) {
        direction = queue[0];
        last_input_tick=queue_ticks[0];
        --queue_count;
        memmove(queue, queue + 1, queue_count * sizeof(int));
        memmove(queue_ticks, queue_ticks + 1, queue_count * sizeof(DWORD));
    }
    ReleaseSRWLockExclusive(&input_lock);
    return direction;
}

#include "diagnostic_bridge_transport.inc"
#include "tester_activation.inc"
#include "menu_entry_route.inc"
#include "menu_clipboard.inc"
#include "create_account_controller.inc"
#include "login_controller.inc"
#include "social_profile_controller.inc"
#include "account_message_controller.inc"
#include "legal_document_controller.inc"
#include "settings_controller.inc"
#include "load_game_controller.inc"
#include "dlc_mods_controller.inc"
#include "dlc_warning_controller.inc"
#ifndef EU5ACCESS_READONLY_RESEARCH
#include "new_game_controller.inc"
#include "new_game_recommended_controller.inc"
#include "map_controller.inc"
#include "tooltip_access.inc"
#include "tooltip_select_clear_guard.inc"
#else
/* Research binaries never gain a native Clear preparation route. */
static BOOL tta_select_clear_worker_ready(uintptr_t context,LONG generation) {
    (void)context;(void)generation;return FALSE;
}
static BOOL tta_select_clear_hwnd_ready(const ActivationRequest *request) {
    (void)request;return FALSE;
}
static void tta_select_clear_faulted(void) {InterlockedExchange(&activation_disabled,1);}
#endif

#ifndef EU5ACCESS_READONLY_RESEARCH
#include "diagnostic_bridge_worker.inc"
#else
static BOOL diagnostic_surface_current(const ActivationRequest *request) {(void)request;return FALSE;}
#endif
__declspec(dllexport) void WINAPI EU5AccessRequestStop(void) {
    InterlockedExchange(&stop_requested, 1);
}


/* The proxy's worker remains here for the entire game session. */
/* Read-only probes compile readers and binding checks, but have no callable
 * navigation worker. This does not alter the installed production build. */
#ifndef EU5ACCESS_READONLY_RESEARCH
/* ld_step also reserves an unconfirmed graph/model. Only its successful
 * current presentation may acknowledge our actual Load menu request. */
static BOOL menu_load_game_ack(unsigned request_id,const LoadGameUi *ui) {
    return request_id==2u && ui && ui->announced && !ui->notice &&
        !ui->pending && !ui->awaiting && ui->view && ui->model && ui->list &&
        ui->document && ui->document->loaded &&
        ui->document->layout.view==ui->view &&
        ui->document->model.address==ui->model &&
        ui->document->model.list==ui->list;
}

__declspec(dllexport) DWORD WINAPI EU5AccessAutoRun(void *unused) {
    HMODULE self = NULL;
    Speech speech = {0};
    Menu menu = {0};
    MenuInfo menu_info = {0};
    MenuAccount menu_account = {0};
    LoadingProbe loading_probe = {0};
    MenuEntries announced_entries = {0};
    Tester tester;
    Discovery mode = DISCOVERY_NONE;
    BOOL announced = FALSE, blocked_notice = FALSE;
    BOOL resume_notice = FALSE;
    BOOL awaiting_activation_menu=FALSE, activation_menu_notice=FALSE;
    DWORD activation_deadline=0;
    const WCHAR *activation_notice=NULL;
    WCHAR menu_action_label[64]={0},menu_notice[256]={0};
    MenuConfirmation menu_confirmation={0};
    CreateUi create_ui={0};
    LoginUi login_ui={0};
    LoadGameUi load_game_ui={0};
    DlcModsUi dlc_mods_ui={0};
    DlcWarningUi dlc_warning_ui={0};
    NewGameUi new_game_ui={0};
    NewGameRecommendedUi recommended_ui={0};
    MapUi map_ui={0};
    BOOL new_game_destination=FALSE,new_game_preparation_announced=FALSE;
    SpUi profile_ui={0};
    AccountMessageUi account_message_ui={0};
    LegalUi legal_ui={0};
    SettingsUi settings_ui={0};
    BOOL menu_request_pending=FALSE,awaiting_menu_change=FALSE;
    DWORD menu_change_deadline=0;
    unsigned menu_action_id=0;
    BOOL credits_notice_shown=FALSE,credits_state_notice=FALSE,credits_request_pending=FALSE,awaiting_credits_return=FALSE,credits_menu_notice=FALSE;
    DWORD credits_return_deadline=0;
    CreditsDocument credits_document={0};
    uintptr_t credits_return_window=0;
    AchDocument ach_document={0};
    BOOL ach_notice_shown=FALSE,ach_state_notice=FALSE,ach_request_pending=FALSE,awaiting_ach_result=FALSE,ach_menu_notice=FALSE;
    unsigned ach_pending_kind=ACH_CLOSE; DWORD ach_result_deadline=0;
    DWORD ach_open_tick=0;
    uintptr_t ach_return_window=0;
    BOOL info_ready = FALSE, account_ready = FALSE;
    BOOL loading_probe_ready = FALSE;
    unsigned loading_record_failures = 0;
    LONG seen_pause_generation = 0;
    ULONGLONG next_scan = 0, next_speech = 0, next_info_probe = 0;
    ULONGLONG next_account_probe = 0;
    ULONGLONG next_loading_probe = 0, next_loading_record = 0;
    ULONGLONG next_context_diagnostic = 0;
    unsigned empty_scans = 0;
    BOOL try_tester_cache = FALSE;
    BOOL wait_gui = FALSE;
    uintptr_t last_probe_panel = 0;
    ULONGLONG next_dialog_probe = 0;
    ULONGLONG root_retry_deadline = 0;
    BOOL frontend_root_recovery=FALSE,frontend_root_notice=FALSE;
    const ULONGLONG core_entry_tick = GetTickCount64();
    /* Early loading prepares speech and permits narrow root reads. Keep
     * both wide discovery paths out of the first minute of core life.
     * A 15-second grace expired on the loading screen in PID 44492 and the
     * resulting global scan blocked root polling when the tester appeared. */
    const ULONGLONG startup_scan_not_before = core_entry_tick + 60000;
    DWORD thread_id;
    HANDLE thread;
    int selection = 0, selected_id = -1, tester_selection = 0;
    (void)unused;
    menu_discovery_log(L"core_entry", NULL, 0);
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                      (LPCWSTR)(uintptr_t)&EU5AccessAutoRun, &self);
    core_status(L"Rdzeń nawigacji: sprawdzam EXE.");
    if (!self || !exact_game_hash()) { core_status(L"Nieznany EXE; odczyt wyłączony."); return 1; }
    if (!load_speech(self, &speech)) {
        if (speech.dll) FreeLibrary(speech.dll);
        core_status(L"Nie załadowano klienta NVDA; nawigacja wyłączona."); return 2;
    }
    hook_started = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!hook_started) { FreeLibrary(speech.dll); return 3; }
    thread = CreateThread(NULL, 0, input_thread, self, 0, &thread_id);
    if (!thread) { CloseHandle(hook_started); FreeLibrary(speech.dll); return 3; }
    WaitForSingleObject(hook_started, INFINITE);
    CloseHandle(hook_started);
    if (!keyboard_hook) {
        WaitForSingleObject(thread, INFINITE); CloseHandle(thread); FreeLibrary(speech.dll);
        core_status(L"Nie zainstalowano obsługi strzałek."); return 4;
    }
    (void)db_start(); /* Optional workshop listener; ordinary accessibility is independent. */
    core_status(L"Rdzeń nawigacji działa; oczekiwanie na menu.");
    menu_discovery_log(L"core_initialized", NULL,
                       GetTickCount64() - core_entry_tick);
    while (!InterlockedCompareExchange(&stop_requested, 0, 0) && WaitForSingleObject(thread, 0) == WAIT_TIMEOUT) {
        WCHAR labels[MENU_COUNT][64] = {{0}}, repeat[MENU_COUNT][64] = {{0}};
        WCHAR version[64] = {0}, checksum[64] = {0};
        WCHAR repeated_version[64] = {0}, repeated_checksum[64] = {0};
        WCHAR account_labels[MENU_ACCOUNT_LABEL_COUNT][64] = {{0}};
        WCHAR repeated_account[MENU_ACCOUNT_LABEL_COUNT][64] = {{0}};
        WCHAR text[MAX_TESTER_SPEECH];
        MenuEntries entries, repeated_entries;
        Context context;
        BOOL loading_present, repeated_loading_present;
        ULONGLONG now = GetTickCount64();
        LONG generation = InterlockedCompareExchange(&pause_generation, 0, 0);
        /* A bounded capture can stop while navigation is paused or unfocused.
         * Wake only our existing HWND hook; never synthesize a game key. */
        si_capture_wake();
        (void)tt_transport_wake(); /* Optional phased cleanup also survives focus/pause. */
        int activation_result=poll_ok_activation();
        /* Diagnostic intents use only the already discovered menu, never a new
         * heap/tree discovery. This is the sole result consumer before UI routing. */
        BOOL diagnostic_other_busy=menu_request_pending || awaiting_menu_change || awaiting_activation_menu ||
            credits_request_pending || awaiting_credits_return || ach_request_pending || awaiting_ach_result ||
            menu_confirmation.valid || legal_ui.pending || create_ui.pending || create_ui.armed ||
            login_ui.pending || login_ui.requested || login_ui.busy ||
            profile_ui.pending || profile_ui.requested || profile_ui.busy || profile_ui.armed ||
            account_message_ui.pending || account_message_ui.awaiting ||
            settings_ui.pending || settings_ui.awaiting || si_ui.pending || si_ui.awaiting ||
            load_game_ui.pending || load_game_ui.awaiting ||
            dlc_mods_ui.pending || dlc_mods_ui.awaiting || dlc_mods_ui.apply_wait || dlc_mods_ui.apply_armed ||
            dlc_warning_ui.pending || dlc_warning_ui.awaiting || dlc_warning_ui.armed ||
            new_game_ui.pending || new_game_ui.awaiting || new_game_ui.confirmation ||
            recommended_ui.pending || recommended_ui.awaiting || recommended_ui.confirmation ||
            new_game_destination || map_ui.pending || map_ui.awaiting || map_ui.awaiting_menu || map_ui.awaiting_modal ||
            tt_access.issued_active || tt_access.ui_job_owned || tt_access.publication_ready ||
            tt_ui_active(&tt_access.ui) || tt_ui_pending(&tt_access.ui);
        if(db_worker_tick(self,mode==DISCOVERY_MENU?&menu:NULL,diagnostic_other_busy,&activation_result)) {
            gate_input(FALSE);
            Sleep(20);
            continue;
        }
        legal_result(&legal_ui,&activation_result,&speech);
        am_result(&account_message_ui,&activation_result,&speech);
        sp_result(&profile_ui,&activation_result,&speech);
        lg_result(&login_ui,&activation_result,&speech);
        ca_result(&create_ui,&activation_result,&speech);
        si_result(&settings_ui,&activation_result,&speech);
        st_result(&settings_ui,&activation_result,&speech);
        ld_result(&load_game_ui,&activation_result,&speech);
        dw_result(&dlc_warning_ui,&dlc_mods_ui,&activation_result,&speech);
        dm_result(&dlc_mods_ui,&activation_result,&speech);
        ng_result(&new_game_ui,&activation_result,&speech);
        nr_result(&recommended_ui,&activation_result,&speech);
        mp_result(&map_ui,&activation_result,&speech);
        if(activation_result && menu_request_pending) {
            menu_notice[0]=0;
            menu_request_pending=FALSE;
            if(activation_result==ACT_CONFIRM_REQUIRED) {
                menu_confirmation_arm(&menu_confirmation,&menu,menu_action_id,menu_action_label,generation,GetTickCount());
                swprintf(menu_notice,256,L"%ls. Potwierdź drugim Enterem w ciągu 5 sekund. Zmiana pozycji anuluje potwierdzenie.",menu_action_label);
            } else if(activation_result==ACT_MENU_DISPATCHED) {
                if(credits_request_pending) {
                    awaiting_credits_return=TRUE; credits_return_deadline=GetTickCount()+3000;
                } else if(ach_request_pending) {
                    awaiting_ach_result=TRUE; ach_result_deadline=GetTickCount()+3000;
                } else { awaiting_menu_change=TRUE; menu_change_deadline=GetTickCount()+3000; }
                menu_discovery_log(L"menu_action_dispatched",&menu.found,menu_action_id);
            } else {
                const WCHAR *reason=activation_result==ACT_DISABLED ? L"Przycisk jest nieaktywny." :
                    activation_result==ACT_OCCLUDED ? L"Przycisk jest zasłonięty." :
                    activation_result==ACT_FAULT ? L"Błąd wywołania. Aktywacja wyłączona do następnego startu gry." :
                    activation_result==ACT_EXPIRED ? L"Żądanie wygasło lub zmienił się fokus." :
                    L"Nie potwierdzono tożsamości i stanu przycisku.";
                swprintf(menu_notice,256,L"%ls. %ls",menu_action_label,reason);
            }
            if(*menu_notice) activation_notice=menu_notice;
            credits_request_pending=FALSE;
            ach_request_pending=FALSE;
            gate_input(FALSE);
        } else if(activation_result==ACT_OK) {
            awaiting_activation_menu=TRUE; activation_deadline=GetTickCount()+3000;
            gate_input(FALSE);
        } else if(activation_result) {
            activation_notice=activation_result==ACT_OCCLUDED ?
                L"Nie aktywowano OK. Przycisk jest zasłonięty lub silnik wskazuje inny element." :
                activation_result==ACT_FAULT ?
                L"Błąd wywołania OK. Aktywacja wyłączona do następnego startu gry." :
                activation_result==ACT_EXPIRED ?
                L"Żądanie OK wygasło lub zmienił się fokus. Nie wykonano aktywacji." :
                activation_result==ACT_CALL_FAILED ?
                L"Callback OK nie potwierdził wykonania. Sprawdź, czy tester nadal jest otwarty." :
                L"Nie aktywowano OK. Nie potwierdzono tożsamości i stanu przycisku.";
        }
        if(awaiting_activation_menu && (LONG)(GetTickCount()-activation_deadline)>=0) {
            awaiting_activation_menu=FALSE;
            InterlockedExchange(&activation_disabled,1);
            activation_notice=L"Wywołano OK, lecz nie potwierdzono powrotu menu. Aktywacja wstrzymana.";
            activation_log(L"menu_confirmation_timeout",NULL,NULL,0);
        }
        if(awaiting_credits_return && (LONG)(GetTickCount()-credits_return_deadline)>=0) {
            awaiting_credits_return=FALSE; InterlockedExchange(&activation_disabled,1);
            activation_notice=L"Wywołano Wstecz, lecz nie potwierdzono powrotu menu. Aktywacja wstrzymana.";
            activation_log(L"credits_return_timeout",NULL,NULL,0);
        }
        if(awaiting_ach_result && (LONG)(GetTickCount()-ach_result_deadline)>=0) {
            awaiting_ach_result=FALSE; InterlockedExchange(&activation_disabled,1);
            activation_notice=L"Wywołano przycisk Osiągnięć, lecz nie potwierdzono wyniku. Aktywacja wstrzymana.";
            activation_log(L"achievements_result_timeout",NULL,NULL,0);
        }
        BOOL new_game_forward_wait=((new_game_ui.pending || new_game_ui.awaiting) && new_game_ui.pending_kind==NG_ANY) ||
            ((recommended_ui.pending || recommended_ui.awaiting) &&
             (recommended_ui.pending_kind==NR_ANY || recommended_ui.pending_kind==NR_PLAY));
        /* Forward loading removes the menu. Do not rediscover its stale graph
         * or run a wide loading scan while our own request changes the stage. */
        if (!dlc_mods_ui.apply_wait && !new_game_forward_wait && !new_game_destination && !mp_session_present() && !map_ui.awaiting_menu) {
        if (loading_probe_ready) {
            /* The trace is sampled at most once per second. Fresh phase
             * checks before speaking and moving remain independent. */
            if (now >= next_loading_record) {
                next_loading_record = now + 1000;
                if (loading_probe_record(&loading_probe)) {
                    loading_record_failures = 0;
                } else if (++loading_record_failures >= 3) {
                    /* Retry a narrow discovery after repeated failures;
                     * one transition must not evict the menu's probe. */
                    loading_probe_ready = FALSE;
                    loading_record_failures = 0;
                    next_loading_probe = now + 1000;
                }
            }
        } else if (now >= next_loading_probe &&
                   !(mode == DISCOVERY_NONE && now >= next_scan)) {
            /* The branch may attach after the first context scan, including
             * after tester dismissal. A due context scan already performs
             * this search, so do not launch two wide scans back to back. */
            next_loading_probe = now + 5000;
            if (loading_probe.panel && loading_probe_validate(&loading_probe)) {
                loading_probe_ready = TRUE;
                (void)loading_probe_record(&loading_probe);
            } else {
                LoadingProbe candidate;
                uintptr_t panel = mode == DISCOVERY_MENU ? menu.panel :
                    (menu.found.panels == 1 ? menu.found.panel.address :
                     loading_probe.panel);
                if (panel && loading_probe_discover(panel, &candidate)) {
                    loading_probe = candidate;
                    loading_probe_ready = TRUE;
                    (void)loading_probe_record(&loading_probe);
                } else if (mode == DISCOVERY_NONE && !frontend_root_recovery &&
                           now >= startup_scan_not_before &&
                           (!root_retry_deadline || now >= root_retry_deadline)) {
                    uintptr_t panel_seen = 0;
                    ULONGLONG probe_started = GetTickCount64();
                    ZeroMemory(&loading_probe, sizeof(loading_probe));
                    loading_probe_ready = quick_find_loading_probe(&loading_probe,
                                                                  &panel_seen);
                    if (wait_gui) {
                        scan_last_bytes = 0;
                        scan_last_failed_blocks = 0;
                        menu_discovery_log(panel_seen ? L"panel_probe_found" :
                                           L"panel_probe_absent", &menu.found,
                                           GetTickCount64() - probe_started);
                    }
                    if (wait_gui && panel_seen && panel_seen != last_probe_panel) {
                        last_probe_panel = panel_seen;
                        wait_gui = FALSE;
                        next_scan = GetTickCount64();
                        scan_last_bytes = 0;
                        scan_last_failed_blocks = 0;
                        menu_discovery_log(L"panel_probe_trigger", &menu.found, 0);
                    }
                }
            }
        }
        }
        if (generation != seen_pause_generation) {
            frontend_root_notice=FALSE;
            tta_invalidate();
            dw_disarm(&dlc_warning_ui);dlc_warning_ui.announced=FALSE;
            dap_disarm(&dlc_mods_ui);
            sp_disarm(&profile_ui); profile_ui.announced=FALSE;
            menu_confirmation.valid=FALSE;
            ca_disarm(&create_ui); create_ui.announced=FALSE;
            legal_ui.announced=FALSE;
            login_ui.announced=FALSE;
            account_message_ui.announced=FALSE;
            st_invalidate(&settings_ui);
            ld_invalidate(&load_game_ui);
            dlc_mods_ui.announced=FALSE;dlc_mods_ui.notice=FALSE;
            ng_invalidate(&new_game_ui);
            nr_invalidate(&recommended_ui);
            mp_invalidate(&map_ui);
            BOOL paused = InterlockedCompareExchange(&navigation_paused, 0, 0) != 0;
            seen_pause_generation = generation;
            gate_input(FALSE);
            announced = FALSE;
            credits_notice_shown=FALSE;
            ach_notice_shown=FALSE;
            blocked_notice = FALSE;
            resume_notice = !paused;
            next_speech = 0;
            if (paused && own_window_foreground())
                say(&speech, L"Nawigacja EU5 wstrzymana. Strzałki są dostępne dla NVDA.");
        }
        if (InterlockedCompareExchange(&navigation_paused, 0, 0)) {
            gate_input(FALSE);
            Sleep(100);
            continue;
        }
        if (!own_window_foreground()) {
            frontend_root_notice=FALSE;
            tta_invalidate();
            dw_disarm(&dlc_warning_ui);dlc_warning_ui.announced=FALSE;
            if(dlc_mods_ui.apply_wait && !dlc_mods_ui.apply_focus_lost) {
                dlc_mods_ui.apply_focus_lost=TRUE;
                activation_log(L"dlc_mods_apply_focus_left",NULL,NULL,0);
            }
            dap_disarm(&dlc_mods_ui);
            sp_disarm(&profile_ui); profile_ui.announced=FALSE;
            menu_confirmation.valid=FALSE;
            ca_disarm(&create_ui); create_ui.announced=FALSE;
            legal_ui.announced=FALSE;
            login_ui.announced=FALSE;
            account_message_ui.announced=FALSE;
            st_invalidate(&settings_ui);
            ld_invalidate(&load_game_ui);
            dlc_mods_ui.announced=FALSE;dlc_mods_ui.notice=FALSE;
            ng_invalidate(&new_game_ui);
            nr_invalidate(&recommended_ui);
            mp_invalidate(&map_ui);
            gate_input(FALSE); announced = FALSE; credits_notice_shown=FALSE; ach_notice_shown=FALSE; Sleep(100); continue;
        }
        if(dlc_mods_ui.apply_wait && dlc_mods_ui.apply_focus_lost) {
            dlc_mods_ui.apply_focus_lost=FALSE;
            activation_log(L"dlc_mods_apply_focus_returned",NULL,NULL,1);
        }
        if(activation_notice) {
            gate_input(FALSE);
            if(say(&speech,activation_notice)) activation_notice=NULL;
            if(!announced) next_speech=GetTickCount64()+3000;
            Sleep(100); continue;
        }
        InputUnavailableSnapshot unavailable={0};
        if(input_unavailable_take(&unavailable)) {
            WCHAR reason[192]={0};
            int length=swprintf(reason,192,L"input_enter_unavailable reason_bits=%u mode=%u gate_age_ms=%lu injected=%u",
                unavailable.reason_bits,unavailable.mode,(unsigned long)unavailable.age_ms,(unsigned)unavailable.injected);
            if(length>0 && length<192)activation_log(reason,NULL,NULL,0);
            if(!ok_activation_pending() && !awaiting_activation_menu) {
                say(&speech,L"Enter wstrzymany. Nie potwierdzono bieżącej listy dostępności.");
                if(!announced) next_speech=GetTickCount64()+3000;
                if(!input_unavailable_rules_poll(&unavailable,mgr_ui_owned(&map_ui.rules))) {Sleep(100);continue;}
            }
        }
        if(dlc_mods_ui.apply_wait && !dw_find(&menu) &&
           (LONG)(GetTickCount()-dlc_mods_ui.apply_deadline)>=0) {
            BOOL returned=FALSE;
            (void)dap_wait(&dlc_mods_ui,&menu,&speech,&returned,NULL);
            announced=FALSE;next_speech=GetTickCount64()+3000;
            Sleep(100);continue;
        }
        if(new_game_forward_wait) {
            gate_input(FALSE);
            if(!new_game_preparation_announced)
                new_game_preparation_announced=ca_say(&speech,L"Trwa przygotowywanie nowej gry. Wczytywanie może potrwać. Nie ponawiaj akcji.");
            BOOL ignored_menu=FALSE;
            if((new_game_ui.pending || new_game_ui.awaiting) && new_game_ui.pending_kind==NG_ANY)
                (void)ng_step(&new_game_ui,self,&menu,&speech,&ignored_menu);
            else (void)nr_step(&recommended_ui,self,&menu,&speech,&ignored_menu);
            if(new_game_ui.pending || new_game_ui.awaiting || recommended_ui.pending || recommended_ui.awaiting) {
                Sleep(250);continue;
            }
            /* A timeout is not success. Either way, the former frontend must
             * not be reused until the exact frontend identity returns. */
            new_game_destination=TRUE;new_game_preparation_announced=FALSE;
            mode=DISCOVERY_NONE;announced=FALSE;info_ready=FALSE;account_ready=FALSE;
            ZeroMemory(&menu,sizeof(menu));ZeroMemory(&loading_probe,sizeof(loading_probe));
            loading_probe_ready=FALSE;ZeroMemory(&announced_entries,sizeof(announced_entries));
        }
        if(tta_step(self,&menu,&settings_ui,&map_ui,selected_id,announced,&speech,generation)) {Sleep(100);continue;}
        BOOL map_returned_frontend=FALSE;
        if(mp_step(&map_ui,self,&speech,&map_returned_frontend)) {
            if(!new_game_destination) {
                mode=DISCOVERY_NONE;announced=FALSE;info_ready=FALSE;account_ready=FALSE;
                ZeroMemory(&menu,sizeof(menu));ZeroMemory(&loading_probe,sizeof(loading_probe));
                loading_probe_ready=FALSE;ZeroMemory(&announced_entries,sizeof(announced_entries));
            }
            new_game_destination=TRUE;
            /* A bounded HWND name batch yields after25ms; do not add100ms
             * between every batch. Ordinary ready navigation keeps its pace. */
            BOOL filter_preparing=mpfilter_preparing(map_ui.countries.filter);
            if((filter_preparing && map_ui.countries.filter && map_ui.countries.filter->pending) ||
               ((map_ui.countries.building || map_ui.countries.naming) && map_ui.countries.pending) ||
               (map_ui.workspace.overview_preparing && map_ui.workspace.pending)) wait_map_read_activation(10u);
            else Sleep(filter_preparing || mls_ui_read_waiting(&map_ui.sort) || map_ui.countries.building || map_ui.countries.naming || map_ui.workspace.overview_preparing || mre_ui.read_action || mrw_ui_read_waiting() || mgr_ui_read_polling(&map_ui.rules)?10u:100u);
            continue;
        }
        if(map_returned_frontend) new_game_destination=TRUE;
        if(new_game_destination) {
            gate_input(FALSE);
            if(!ng_frontend_identity()) {Sleep(250);continue;}
            new_game_destination=FALSE;next_scan=0;next_speech=0;next_loading_probe=0;
            next_info_probe=0;next_account_probe=0;root_retry_deadline=0;
            wait_gui=FALSE;try_tester_cache=FALSE;selected_id=-1;
            menu_discovery_log(L"new_game_frontend_returned",NULL,0);
        }
        if (mode == DISCOVERY_NONE) {
            sp_disarm(&profile_ui); profile_ui.announced=FALSE;
            ca_disarm(&create_ui); create_ui.announced=FALSE;
            login_ui.announced=FALSE;
            st_invalidate(&settings_ui);
            ld_invalidate(&load_game_ui);
            dlc_mods_ui.announced=FALSE;dlc_mods_ui.notice=FALSE;
            ng_invalidate(&new_game_ui);
            nr_invalidate(&recommended_ui);
            gate_input(FALSE);
            if(frontend_root_recovery && !frontend_root_notice)
                frontend_root_notice=ca_say(&speech,
                    L"Nie potwierdzono bieżącego okna. Nawigacja wstrzymana do świeżego odczytu.");
            if (wait_gui && now >= next_dialog_probe) {
                next_dialog_probe = now + 500;
                if (!tool_dialogs_empty(&menu.found)) {
                    wait_gui = FALSE;
                    next_scan = now;
                }
            }
            if (now < next_scan) { Sleep(100); continue; }
            wait_gui = FALSE;
            if (!root_retry_deadline) {
                root_retry_deadline = GetTickCount64() + 10000;
                if (root_retry_deadline < startup_scan_not_before)
                    root_retry_deadline = startup_scan_not_before;
                core_status(L"Oczekuję na stabilne korzenie GUI; strzałki wstrzymane.");
                menu_discovery_log(L"root_retry_begin", NULL, 0);
            }
            if (try_tester_cache) {
                ULONGLONG started = GetTickCount64();
                try_tester_cache = FALSE;
                scan_last_bytes = 0;
                scan_last_failed_blocks = 0;
                if (restore_menu_after_tester(&menu)) {
                    mode = DISCOVERY_MENU;
                    menu_discovery_log(L"tester_cache_menu_confirmed", &menu.found,
                                       GetTickCount64() - started);
                } else {
                    menu_discovery_log(L"tester_cache_rejected", &menu.found,
                                       GetTickCount64() - started);
                }
            }
            if (mode == DISCOVERY_NONE) {
                BOOL early_empty = FALSE;
                mode = discover_context(&menu, &tester, &loading_probe,
                                        &early_empty,
                                        !frontend_root_recovery && !dlc_mods_ui.apply_wait &&
                                        GetTickCount64() >= root_retry_deadline);
                if (mode == DISCOVERY_NONE && early_empty &&
                    !loading_probe.panel) {
                    wait_gui = TRUE;
                    next_dialog_probe = GetTickCount64();
                }
            }
            loading_probe_ready = loading_probe.panel &&
                                  loading_probe_validate(&loading_probe);
            if (menu.found.panels == 1) {
                LoadingProbe candidate;
                if (loading_probe_discover(menu.found.panel.address, &candidate)) {
                    loading_probe = candidate;
                    loading_probe_ready = TRUE;
                    (void)loading_probe_record(&loading_probe);
                }
            }
            if (mode == DISCOVERY_NONE) {
                if (frontend_root_recovery || GetTickCount64() < root_retry_deadline) {
                    next_scan = GetTickCount64() + 250;
                    Sleep(100);
                    continue;
                }
                next_scan = GetTickCount64() +
                    (wait_gui ? 20000 : (empty_scans++ < 6 ? 5000 : 30000));
                if (wait_gui) {
                    scan_last_bytes = 0;
                    scan_last_failed_blocks = 0;
                    menu_discovery_log(L"wait_gui_begin", &menu.found, 0);
                }
                Sleep(100);
                continue;
            }
            BOOL preserve_menu_selection=FALSE;
            if(frontend_root_recovery && menu.root_snapshot)
                for(unsigned i=0;i<menu.count;++i)
                    if((int)menu.order[i]==selected_id) preserve_menu_selection=TRUE;
            root_retry_deadline = 0;
            if(menu.root_snapshot) {frontend_root_recovery=FALSE;frontend_root_notice=FALSE;}
            empty_scans = 0;
            next_scan = 0;
            announced = FALSE;
            next_speech = 0;
            st_invalidate(&settings_ui);
            ld_invalidate(&load_game_ui);
            dlc_mods_ui.announced=FALSE;dlc_mods_ui.notice=FALSE;
            ng_invalidate(&new_game_ui);
            nr_invalidate(&recommended_ui);
            if (mode == DISCOVERY_MENU) {
                selection = 0;
                if(!preserve_menu_selection) selected_id = menu.order[0];
                ZeroMemory(&announced_entries, sizeof(announced_entries));
                info_ready = FALSE;
                next_info_probe = 0;
                account_ready = FALSE;
                next_account_probe = 0;
            }
            if (mode == DISCOVERY_TESTER) tester_selection = 0;
        }
        if (mode == DISCOVERY_TESTER) {
            sp_disarm(&profile_ui); profile_ui.announced=FALSE;
            st_invalidate(&settings_ui);
            ld_invalidate(&load_game_ui);
            dlc_mods_ui.announced=FALSE;dlc_mods_ui.notice=FALSE;
            ng_invalidate(&new_game_ui);
            nr_invalidate(&recommended_ui);
            Tester current;
            if (!menu_tester_context(&menu, &tester, &current)) {
                gate_input(FALSE);
                menu_discovery_log(L"tester_context_lost", &menu.found, 0);
                loading_probe_restart_window();
                mode = DISCOVERY_NONE;
                try_tester_cache = TRUE;
                announced = FALSE;
                next_scan = GetTickCount64();
                Sleep(100);
                continue;
            }
            if(ok_activation_pending() || awaiting_activation_menu) {
                gate_input(FALSE); Sleep(100); continue;
            }
            if (!announced && now >= next_speech) {
                gate_input(FALSE);
                Sleep(100);
                if (InterlockedCompareExchange(&navigation_paused, 0, 0) ||
                    !menu_tester_context(&menu, &tester, &current)) continue;
                if (!format_tester_item(&current, tester_selection, TRUE, resume_notice, 0, text)) {
                    say(&speech, L"Komunikat testera jest zbyt długi. Nawigacja wstrzymana.");
                    next_speech = GetTickCount64() + 5000;
                    continue;
                }
                announced = say(&speech, text);
                next_speech = GetTickCount64() + 5000;
                if (announced) resume_notice = FALSE;
            } else if (announced) {
                int action = take_input();
                if(action==NAV_ACTIVATE) {
                    if(tester_selection!=1) {
                        say(&speech,L"To komunikat. Wybierz OK klawiszem End lub strzałką w dół, a potem Enter.");
                    } else if(wcscmp(current.title_text,L"Tester sprzętu") || wcscmp(current.button_text,L"OK")) {
                        say(&speech,L"Aktywacja tego wariantu testera nie jest jeszcze obsługiwana.");
                    } else if(!menu_tester_context(&menu,&tester,&current) ||
                              !request_ok_activation(self,&menu.found,&current,last_input_tick)) {
                        say(&speech,L"Nie wysłano aktywacji OK. Sprawdź fokus gry i stan nawigacji.");
                    } else {
                        gate_input(FALSE);
                    }
                    Sleep(100); continue;
                }
                if (action) {
                    int next = move_selection(tester_selection, action, 2);
                    if (InterlockedCompareExchange(&navigation_paused, 0, 0) ||
                        !own_window_foreground() ||
                        !menu_tester_context(&menu, &tester, &current)) {
                        gate_input(FALSE);
                        mode = DISCOVERY_NONE;
                        announced = FALSE;
                        next_scan = GetTickCount64();
                        continue;
                    }
                    if (!format_tester_item(&current, next, FALSE, FALSE,
                            next == tester_selection ? action : 0, text)) {
                        gate_input(FALSE);
                        announced = FALSE;
                        next_speech = GetTickCount64() + 5000;
                        continue;
                    }
                    if (say(&speech, text)) tester_selection = next;
                    else { announced = FALSE; gate_input(FALSE); next_speech = GetTickCount64() + 5000; }
                }
            }
            gate_input(announced && own_window_foreground() &&
                       menu_tester_context(&menu, &tester, &current));
            Sleep(100);
            continue;
        }
        if (InterlockedCompareExchange(&navigation_paused, 0, 0)) continue;
        if(ok_activation_pending()) { gate_input(FALSE); Sleep(100); continue; }
        /* A present or recovered frontend needs a fresh root snapshot before
         * any window reader may reserve it. A broad fallback has no such
         * proof: retain the generic refusal and recover through bounded roots,
         * rather than letting ld_step label its missing proof as Load. */
        if(!menu.root_snapshot || !gui_roots_match_found(&menu.found)) {
            dw_disarm(&dlc_warning_ui);
            dap_disarm(&dlc_mods_ui);
            gate_input(FALSE);mode=DISCOVERY_NONE;announced=FALSE;
            frontend_root_recovery=TRUE;
            if(!frontend_root_notice)frontend_root_notice=ca_say(&speech,
                L"Nie potwierdzono bieżącego okna. Nawigacja wstrzymana do świeżego odczytu.");
            next_scan=GetTickCount64();root_retry_deadline=0;try_tester_cache=FALSE;
            menu_discovery_log(menu.root_snapshot?L"frontend_roots_changed":
                               L"frontend_roots_unconfirmed",&menu.found,0);
            Sleep(100);continue;
        }
        if(dw_step(&dlc_warning_ui,&dlc_mods_ui,self,&menu,&speech,generation)) {
            announced=FALSE;menu_confirmation.valid=FALSE;
            Sleep(100);continue;
        }
        BOOL dlc_apply_returned=FALSE;
        LoadingProbe dlc_apply_transition={0};
        if(dap_wait(&dlc_mods_ui,&menu,&speech,&dlc_apply_returned,&dlc_apply_transition)) {
            announced=FALSE;menu_confirmation.valid=FALSE;
            /* Refresh only narrow GUI roots while the engine rebuilds its
             * frontend. A pending download never licenses a wide scan. */
            if(dlc_mods_ui.apply_wait && !dlc_mods_ui.apply_warning &&
               (LONG)(GetTickCount()-dlc_mods_ui.apply_refresh)>=0) {
                dlc_mods_ui.apply_refresh=GetTickCount()+1000;
                mode=DISCOVERY_NONE;next_scan=0;try_tester_cache=FALSE;root_retry_deadline=0;
            }
            Sleep(100);continue;
        }
        BOOL dlc_apply_readonly=dlc_mods_ui.apply_wait && dlc_apply_transition.panel==menu.panel;
        if(dlc_apply_readonly) {
            /* The fresh loading branch belongs to this rebuilt menu. Its
             * ACTIVE phase alone supplies the normal loading message row. */
            loading_probe=dlc_apply_transition;loading_probe_ready=TRUE;
        }
        if(dlc_apply_returned) {
            announced=FALSE;info_ready=FALSE;account_ready=FALSE;next_info_probe=0;next_account_probe=0;
            next_speech=GetTickCount64()+3000;selected_id=MENU_ENTRY_MODS_ID;
            st_invalidate(&settings_ui);ld_invalidate(&load_game_ui);
            ng_invalidate(&new_game_ui);nr_invalidate(&recommended_ui);
        }
        BOOL account_message_returned_menu=FALSE;
        if(am_step(&account_message_ui,&login_ui,self,&menu,&speech,&account_message_returned_menu)) {
            sp_disarm(&profile_ui); profile_ui.announced=FALSE;
            st_invalidate(&settings_ui);
            ld_invalidate(&load_game_ui);
            dlc_mods_ui.announced=FALSE;dlc_mods_ui.notice=FALSE;
            ng_invalidate(&new_game_ui);
            nr_invalidate(&recommended_ui);
            announced=FALSE; menu_confirmation.valid=FALSE;
            if(awaiting_menu_change) {
                awaiting_menu_change=FALSE;
                menu_discovery_log(L"menu_action_account_message_recognized",&menu.found,menu_action_id);
            }
            Sleep(100); continue;
        }
        if(account_message_returned_menu) {
            next_speech=0; account_ready=FALSE; next_account_probe=0;
            selected_id=MENU_ENTRY_ACCOUNT_STATUS_ID;
        }
        if(legal_step(&legal_ui,self,&menu,&speech)) {
            sp_disarm(&profile_ui); profile_ui.announced=FALSE;
            st_invalidate(&settings_ui);
            ld_invalidate(&load_game_ui);
            dlc_mods_ui.announced=FALSE;dlc_mods_ui.notice=FALSE;
            ng_invalidate(&new_game_ui);
            nr_invalidate(&recommended_ui);
            if(create_ui.awaiting==4 && (create_ui.pending_kind==CA_AGREEMENT || create_ui.pending_kind==CA_PRIVACY)) create_ui.awaiting=0;
            ca_disarm(&create_ui); create_ui.announced=FALSE; announced=FALSE; menu_confirmation.valid=FALSE;
            login_ui.announced=FALSE;
            Sleep(100); continue;
        }
        BOOL profile_returned_menu=FALSE;
        BOOL had_profile_window=profile_ui.window!=0;
        if(sp_step(&profile_ui,self,&menu,&speech,generation,&profile_returned_menu)) {
            st_invalidate(&settings_ui);
            ld_invalidate(&load_game_ui);
            dlc_mods_ui.announced=FALSE;dlc_mods_ui.notice=FALSE;
            ng_invalidate(&new_game_ui);
            nr_invalidate(&recommended_ui);
            announced=FALSE; menu_confirmation.valid=FALSE;
            if(awaiting_menu_change) {
                awaiting_menu_change=FALSE;
                menu_discovery_log(L"menu_action_profile_recognized",&menu.found,menu_action_id);
            }
            Sleep(100); continue;
        }
        if(had_profile_window && !profile_ui.window) {
            next_speech=0; account_ready=FALSE; next_account_probe=0;
            selected_id=MENU_ENTRY_ACCOUNT_STATUS_ID;
        }
        BOOL had_login_window=login_ui.window!=0;
        BOOL had_requested_login=login_ui.requested;
        BOOL login_returned_menu=FALSE;
        if(lg_step(&login_ui,&create_ui,self,&menu,&speech,&login_returned_menu)) {
            st_invalidate(&settings_ui);
            ld_invalidate(&load_game_ui);
            dlc_mods_ui.announced=FALSE;dlc_mods_ui.notice=FALSE;
            ng_invalidate(&new_game_ui);
            nr_invalidate(&recommended_ui);
            announced=FALSE; menu_confirmation.valid=FALSE;
            if(awaiting_menu_change) {
                awaiting_menu_change=FALSE;
                menu_discovery_log(L"menu_action_login_recognized",&menu.found,menu_action_id);
            }
            Sleep(100); continue;
        }
        if(had_login_window && !login_ui.window) {
            next_speech=0; account_ready=FALSE; next_account_probe=0;
            if(had_requested_login) selected_id=MENU_ENTRY_ACCOUNT_STATUS_ID;
        }
        BOOL had_create_window=create_ui.window!=0;
        if(ca_step(&create_ui,self,&menu,&speech,generation)) {
            st_invalidate(&settings_ui);
            ld_invalidate(&load_game_ui);
            dlc_mods_ui.announced=FALSE;dlc_mods_ui.notice=FALSE;
            ng_invalidate(&new_game_ui);
            nr_invalidate(&recommended_ui);
            announced=FALSE; menu_confirmation.valid=FALSE;
            if(awaiting_menu_change) {
                awaiting_menu_change=FALSE;
                menu_discovery_log(L"menu_action_create_account_recognized",&menu.found,menu_action_id);
            }
            Sleep(100); continue;
        }
        if(had_create_window && !create_ui.window) next_speech=GetTickCount64()+2500;
        BOOL load_game_returned_menu=FALSE;
        if(ld_step(&load_game_ui,self,&menu,&speech,&load_game_returned_menu)) {
            st_invalidate(&settings_ui);
            announced=FALSE;menu_confirmation.valid=FALSE;
            if(awaiting_menu_change && menu_load_game_ack(menu_action_id,&load_game_ui)) {
                awaiting_menu_change=FALSE;
                menu_discovery_log(L"menu_action_load_game_recognized",&menu.found,menu_action_id);
            }
            Sleep(100);continue;
        }
        if(load_game_returned_menu) {next_speech=0;selected_id=2;}
        BOOL had_settings_window=settings_ui.window!=0;
        BOOL settings_returned_menu=FALSE;
        if(si_step(&settings_ui,self,&menu,&speech,generation,&settings_returned_menu) ||
           st_step(&settings_ui,self,&menu,&speech,generation,&settings_returned_menu)) {
            announced=FALSE; menu_confirmation.valid=FALSE;
            if(awaiting_menu_change) {
                awaiting_menu_change=FALSE;
                menu_discovery_log(L"menu_action_settings_recognized",&menu.found,menu_action_id);
            }
            Sleep(100); continue;
        }
        if(had_settings_window && !settings_ui.window) next_speech=0;
        {
            uintptr_t visible_window=0;
            BOOL visible=achievements_family_state(&menu.found,&visible_window)==1 && visible_window!=0;
            if(visible) {
                AchLayout layout; AchModel model; ActivationRequest request={0}; MenuActionBinding binding;
                if(!ach_open_tick) ach_open_tick=GetTickCount();
                announced=FALSE; menu_confirmation.valid=FALSE;
                if(awaiting_menu_change) {
                    awaiting_menu_change=FALSE;
                    menu_discovery_log(L"menu_action_ui_changed",&menu.found,menu_action_id);
                }
                if(!ach_layout(&menu,&layout) || !ach_model_read(&layout,&model)) {
                    gate_input(FALSE); ach_notice_shown=FALSE;
                    if(!ach_state_notice && GetTickCount()-ach_open_tick>=1000) ach_state_notice=say(&speech,L"Osiągnięcia. Nie potwierdzono modelu i stanu okna; nawigacja wstrzymana.");
                    Sleep(100); continue;
                }
                request.menu=menu; request.achievements_action=TRUE; request.achievements_window=layout.window;
                request.achievements_model=model.address; request.achievements_kind=ACH_CLOSE;
                request.tester.ok_button=layout.close; wcscpy(request.label,L"Zamknij");
                if(!menu_action_state(&request,&binding)) {
                    gate_input(FALSE); ach_notice_shown=FALSE;
                    if(!ach_state_notice && GetTickCount()-ach_open_tick>=1000) {
                        activation_log(L"achievements_preflight_rejected",&request,NULL,ACT_STATE_REJECTED);
                        ach_state_notice=say(&speech,L"Osiągnięcia. Nie potwierdzono aktywności i warstw okna; nawigacja wstrzymana.");
                    }
                    Sleep(100); continue;
                }
                if(awaiting_ach_result && ach_pending_kind==ACH_CLOSE) { gate_input(FALSE); Sleep(100); continue; }
                if(awaiting_ach_result && model.filter!=(ach_pending_kind==ACH_FILTER_ALL?0:2)) {
                    gate_input(FALSE); Sleep(100); continue;
                }
                if(!ach_document_current(&ach_document,&menu)) {
                    AchTreeState previous; ach_tree_save(&ach_document,&previous);
                    int fallback_action=take_input();
                    gate_input(FALSE); ach_notice_shown=FALSE;
                    if(!ach_document_load(&ach_document,&layout)) {
                        ach_document.layout=layout; ach_document.model=model;
                        if(!ach_state_notice && GetTickCount()-ach_open_tick>=1000) ach_state_notice=say(&speech,L"Osiągnięcia. Nie udało się wiarygodnie odczytać listy. Escape aktywuje Zamknij.");
                        if(fallback_action==NAV_BACK && request_ach_action(self,&menu,&ach_document,ACH_CLOSE,last_input_tick)) {
                            wcscpy(menu_action_label,L"Zamknij"); menu_action_id=17+ACH_CLOSE;
                            menu_request_pending=TRUE; ach_request_pending=TRUE; ach_pending_kind=ACH_CLOSE; ach_return_window=layout.window;
                        } else gate_input_mode(own_window_foreground(),2);
                        Sleep(100); continue;
                    }
                    if(!ach_tree_restore(&ach_document,&previous)) { ach_document.loaded=FALSE; Sleep(100); continue; }
                    if(awaiting_ach_result) ach_document.selection=(int)ach_pending_kind;
                    menu_discovery_log(L"achievements_rows_loaded",&menu.found,ach_document.rows);
                }
                if(awaiting_ach_result) {
                    awaiting_ach_result=FALSE;
                    swprintf(menu_notice,256,L"%ls. Filtr wybrany. Pasujących osiągnięć: %u.",ach_filter_labels[ach_pending_kind],ach_document.rows);
                    activation_notice=menu_notice;
                    ach_notice_shown=TRUE; /* Do not interrupt the confirmation with a second introduction. */
                    activation_log(L"achievements_filter_confirmed",NULL,NULL,ach_document.model.filter);
                    gate_input(FALSE); Sleep(100); continue;
                }
                ach_state_notice=FALSE;
                if(!ach_notice_shown) {
                    gate_input(FALSE);
                    if(ach_format_item(&ach_document,TRUE,text) && ach_document_current(&ach_document,&menu)) ach_notice_shown=say(&speech,text);
                    blocked_notice=TRUE; resume_notice=FALSE;
                } else {
                    int action=take_input();
                    if(action==NAV_BACK || action==NAV_ACTIVATE) {
                        const AchItem *selected=ach_selected_item(&ach_document);
                        if(!selected) { gate_input(FALSE); ach_notice_shown=FALSE; Sleep(100); continue; }
                        unsigned kind=action==NAV_BACK?ACH_CLOSE:selected->kind;
                        if(kind!=ACH_FILTER_ALL && kind!=ACH_FILTER_UNLOCKED && kind!=ACH_CLOSE) {
                            say(&speech,kind==ACH_GROUP?L"Prawa strzałka rozwija grupę lub przechodzi do jej osiągnięć. Lewa zwija grupę.":L"To jest informacja. Góra i Dół czytają wpisy; Lewa wraca do grupy, End wybiera Zamknij.");
                        } else if(kind!=ACH_CLOSE && model.filter==(kind==ACH_FILTER_ALL?0:2)) {
                            say(&speech,L"Ten filtr jest już wybrany.");
                        } else if(request_ach_action(self,&menu,&ach_document,kind,last_input_tick)) {
                            wcscpy(menu_action_label,kind==ACH_CLOSE?L"Zamknij":ach_filter_labels[kind]); menu_action_id=17+kind;
                            menu_request_pending=TRUE; ach_request_pending=TRUE; ach_pending_kind=kind; ach_return_window=layout.window;
                            gate_input(FALSE); Sleep(100); continue;
                        } else say(&speech,L"Nie wysłano aktywacji. Sprawdź fokus gry i aktywność przycisku.");
                    } else if(action) {
                        AchTreeState previous; ach_tree_save(&ach_document,&previous);
                        if(!ach_document_current(&ach_document,&menu) || !ach_tree_move(&ach_document,action) ||
                           !ach_format_item(&ach_document,FALSE,text) || !ach_document_current(&ach_document,&menu) || !say(&speech,text)) {
                            if(!ach_tree_restore(&ach_document,&previous)) ach_document.loaded=FALSE;
                            ach_notice_shown=FALSE;
                        }
                    }
                }
                gate_input_mode(ach_notice_shown && own_window_foreground(),3);
                Sleep(100); continue;
            }
            ach_notice_shown=FALSE; ach_state_notice=FALSE; ach_open_tick=0; ZeroMemory(&ach_document,sizeof(ach_document));
        }
        {
            CreditsTarget credits;
            if(credits_snapshot(&menu,&credits,TRUE)) {
                announced=FALSE; menu_confirmation.valid=FALSE;
                if(awaiting_menu_change) {
                    awaiting_menu_change=FALSE;
                    menu_discovery_log(L"menu_action_ui_changed",&menu.found,menu_action_id);
                }
                if(awaiting_credits_return) { gate_input(FALSE); Sleep(100); continue; }
                ActivationRequest request={0}; MenuActionBinding binding;
                request.menu=menu; request.credits_back=TRUE; request.credits_view=credits.view;
                request.tester.ok_button=credits.button; wcscpy(request.label,L"Wstecz");
                CreditsState state;
                if(!menu_action_state(&request,&binding)) {
                    gate_input(FALSE);
                    if(!credits_state_notice) {
                        activation_log(L"credits_preflight_rejected",&request,NULL,ACT_STATE_REJECTED);
                        credits_state_notice=say(&speech,L"Panel Twórcy otwarty. Nie potwierdzono aktywności okna; nawigacja wstrzymana.");
                    }
                    Sleep(100); continue;
                }
                if(!credits_document_current(&credits_document,&credits,&state)) {
                    CreditsLayout layout;
                    int fallback_action=take_input();
                    gate_input(FALSE); credits_notice_shown=FALSE;
                    if(!credits_layout_discover(&menu,&credits,&layout) || !credits_layout_read(&layout,&state) ||
                       !credits_document_load(&credits_document,&layout)) {
                        if(!credits_state_notice) credits_state_notice=say(&speech,L"Twórcy. Nie udało się wiarygodnie odczytać tekstu lub kontrolek. Escape aktywuje Wstecz.");
                        if(fallback_action==NAV_BACK && request_credits_back(self,&menu,&credits,last_input_tick)) {
                            wcscpy(menu_action_label,L"Wstecz"); menu_action_id=16;
                            menu_request_pending=TRUE; credits_request_pending=TRUE;
                        } else gate_input_mode(own_window_foreground(),2);
                        Sleep(100); continue;
                    }
                    menu_discovery_log(L"credits_lines_loaded",&menu.found,credits_document.count);
                }
                credits_return_window=credits_document.layout.window;
                credits_state_notice=FALSE;
                unsigned total=credits_total(&credits_document);
                if(!credits_notice_shown) {
                    gate_input(FALSE);
                    if(credits_format_item(&credits_document,TRUE,text)) credits_notice_shown=say(&speech,text);
                    blocked_notice=TRUE; resume_notice=FALSE;
                } else {
                    int action=take_input();
                    if(action==NAV_BACK || action==NAV_ACTIVATE) {
                        if(action==NAV_ACTIVATE && credits_document.selection<(int)credits_document.count) {
                            say(&speech,L"To jest tekst. Strzałki czytają kolejne wiersze; End wybiera Wstecz.");
                        } else {
                            BOOL sent=request_credits_back(self,&menu,&credits,last_input_tick);
                            if(sent) {
                                wcscpy(menu_action_label,L"Wstecz"); menu_action_id=16;
                                menu_request_pending=TRUE; credits_request_pending=TRUE;
                                gate_input(FALSE); Sleep(100); continue;
                            }
                            say(&speech,L"Nie wysłano aktywacji. Sprawdź fokus gry i aktywność przycisku.");
                        }
                    } else if(action) {
                        int previous=credits_document.selection;
                        credits_document.selection=move_selection(previous,action,total);
                        if(!credits_format_item(&credits_document,FALSE,text) || !say(&speech,text)) {
                            credits_document.selection=previous; credits_notice_shown=FALSE;
                        }
                    }
                }
                gate_input_mode(credits_notice_shown && own_window_foreground(),TRUE);
                Sleep(100); continue;
            }
            credits_notice_shown=FALSE;
            credits_state_notice=FALSE;
            credits_document_clear(&credits_document);
        }
        BOOL new_game_returned_menu=FALSE;
        if(ng_step(&new_game_ui,self,&menu,&speech,&new_game_returned_menu)) {
            announced=FALSE;menu_confirmation.valid=FALSE;
            if(awaiting_menu_change) {
                awaiting_menu_change=FALSE;
                menu_discovery_log(L"menu_action_new_game_recognized",&menu.found,menu_action_id);
            }
            Sleep(100);continue;
        }
        if(new_game_returned_menu) {next_speech=0;selected_id=1;}
        BOOL recommended_returned_menu=FALSE;
        if(nr_step(&recommended_ui,self,&menu,&speech,&recommended_returned_menu)) {
            ng_invalidate(&new_game_ui);
            announced=FALSE;menu_confirmation.valid=FALSE;
            if(awaiting_menu_change) {
                awaiting_menu_change=FALSE;
                menu_discovery_log(L"menu_action_recommended_recognized",&menu.found,menu_action_id);
            }
            Sleep(100);continue;
        }
        if(recommended_returned_menu) {next_speech=0;selected_id=1;}
        BOOL dlc_mods_returned_menu=FALSE;
        if(!dlc_mods_ui.apply_wait && dm_step(&dlc_mods_ui,self,&menu,&speech,generation,&dlc_mods_returned_menu)) {
            announced=FALSE;menu_confirmation.valid=FALSE;
            Sleep(100);continue;
        }
        if(dlc_mods_returned_menu) {next_speech=0;selected_id=MENU_ENTRY_MODS_ID;}
        {
            uintptr_t surface_context,surface_root,surface_special;
            MenuEntryRoute route=menu_entry_route(&menu,&surface_context,&surface_root,&surface_special);
            if(route==MENU_ENTRY_REDISCOVER) {
                gate_input(FALSE);
                menu_confirmation.valid=FALSE;
                menu_discovery_log(L"dialogs_reopened_or_unknown", &menu.found, 0);
                mode = DISCOVERY_NONE;
                announced = FALSE;
                next_scan = GetTickCount64();
                Sleep(100);
                continue;
            }
            BOOL surface=route==MENU_ENTRY_READY;
            if(awaiting_menu_change) {
                if(menu_action_id==MENU_ENTRY_LOGOUT_ID && surface && read_menu(&menu,repeat)==CONTEXT_MENU) {
                    MenuAccount signed_out; WCHAR public_labels[MENU_ACCOUNT_LABEL_COUNT][64];
                    int phase;
                    if(menu_account_discover(menu.panel,&signed_out) && signed_out.state==1 &&
                       menu_account_read(&signed_out,public_labels) && menu_account.backend &&
                       menu_account_backend_phase(menu_account.backend,&phase) && phase==0) {
                        awaiting_menu_change=FALSE; announced=FALSE; next_speech=0;
                        account_ready=FALSE; next_account_probe=0;
                        activation_notice=L"Wylogowano z konta Paradox. Powrót do menu.";
                        menu_discovery_log(L"menu_logout_signed_out_recognized",&menu.found,1);
                        gate_input(FALSE); Sleep(100); continue;
                    }
                }
                if(!surface || read_menu(&menu,repeat)!=CONTEXT_MENU) {
                    awaiting_menu_change=FALSE; announced=FALSE; blocked_notice=TRUE; next_speech=0;
                    swprintf(menu_notice,256,L"%ls. Interfejs się zmienił. Odczyt otwartego okna nie jest jeszcze obsługiwany.",menu_action_label);
                    activation_notice=menu_notice;
                    menu_discovery_log(L"menu_action_ui_changed",&menu.found,menu_action_id);
                    gate_input(FALSE); Sleep(100); continue;
                }
                if((LONG)(GetTickCount()-menu_change_deadline)<0) { gate_input(FALSE); Sleep(100); continue; }
                awaiting_menu_change=FALSE;
                swprintf(menu_notice,256,L"%ls. Akcja została wywołana, lecz nie potwierdzono zmiany interfejsu.",menu_action_label);
                activation_notice=menu_notice;
                gate_input(FALSE); Sleep(100); continue;
            }
            if(!surface) {
                menu_confirmation.valid=FALSE; gate_input(FALSE);
                if(announced && !blocked_notice) blocked_notice=say(&speech,L"Nawigacja menu wstrzymana. Bieżące okno nie jest jeszcze obsługiwane.");
                announced=FALSE; Sleep(100); continue;
            }
        }
        context = read_menu(&menu, labels);
        if (context == CONTEXT_MENU && !info_ready && now >= next_info_probe) {
            info_ready = menu_info_discover(menu.panel, &menu_info);
            next_info_probe = GetTickCount64() + 5000;
        }
        if (context == CONTEXT_MENU && info_ready &&
            !menu_info_read(&menu_info, version, checksum)) {
            info_ready = FALSE;
            next_info_probe = GetTickCount64() + 5000;
        }
        if (context == CONTEXT_MENU && !account_ready && now >= next_account_probe) {
            account_ready = menu_account_discover(menu.panel, &menu_account);
            next_account_probe = GetTickCount64() + 5000;
        }
        if (context == CONTEXT_MENU && account_ready &&
            !menu_account_read(&menu_account, account_labels)) {
            /* A login/logout changes the account branch while the ordinary
             * menu stays attached. Re-resolve that narrow widget once now. */
            account_ready = menu_account_discover(menu.panel,&menu_account) &&
                            menu_account_read(&menu_account,account_labels);
            next_account_probe = GetTickCount64() + 5000;
        }
        if (context != CONTEXT_MENU) {
            gate_input(FALSE);
            if (now >= next_context_diagnostic) {
                menu_discovery_log(context == CONTEXT_BLOCKED ?
                                   L"menu_context_blocked" : L"menu_context_lost",
                                   &menu.found, 0);
                next_context_diagnostic = now + 5000;
            }
            if (announced && !blocked_notice) {
                blocked_notice = say(&speech, L"Nawigacja wstrzymana. Nie potwierdzono kontekstu menu.");
            }
            announced = FALSE;
            if (context == CONTEXT_LOST) {
                mode = DISCOVERY_NONE;
                next_scan = GetTickCount64() +
                    (menu.root_snapshot ? 1000u : 30000u);
            }
            Sleep(100); continue;
        }
        if(map_ui.awaiting_menu && mp_menu_return(&map_ui,&menu,&speech)) {
            announced=FALSE;next_speech=0;gate_input(FALSE);Sleep(100);continue;
        }
        /* The probe can retain both labels after the banner disappears. Only
         * its independently verified active phase may add the transient row,
         * and the tester or an unconfirmed menu context always takes priority. */
        loading_present = loading_probe_ready && loading_probe.panel == menu.panel &&
                          loading_probe_phase(&loading_probe) == LOADING_PHASE_ACTIVE;
        if (!dm_menu_entries(&menu, info_ready, info_ready, loading_present,
                                account_ready ? menu_account.state : 0, &entries)) {
            gate_input(FALSE);
            announced = FALSE;
            Sleep(100);
            continue;
        }
        if (!announced_entries.count && loading_present) {
            /* The initial entry is the visible loading notice when it exists.
             * A later disappearance is reconciled to the first menu button. */
            selection = 0;
            selected_id = MENU_ENTRY_LOADING_ID;
        }
        if (announced && !menu_entries_same(&entries, &announced_entries)) {
            gate_input(FALSE);
            selection = menu_entries_reconcile(&entries, selected_id, selection);
            selected_id = (int)entries.ids[selection];
            announced = FALSE;
            next_speech = 0;
        }
        if (!announced) {
            gate_input(FALSE);
            if (now < next_speech) { Sleep(100); continue; }
            Sleep(100);
            if (InterlockedCompareExchange(&navigation_paused, 0, 0)) continue;
            if (read_menu(&menu, repeat) != CONTEXT_MENU) continue;
            {
                uintptr_t context_now,root_now,special_now;
                if(!menu_native_surface(&menu,&context_now,&root_now,&special_now)) continue;
            }
            if (info_ready && !menu_info_read(&menu_info, repeated_version, repeated_checksum)) {
                info_ready = FALSE;
                next_info_probe = GetTickCount64() + 5000;
                continue;
            }
            if (info_ready && (wcscmp(version, repeated_version) ||
                               wcscmp(checksum, repeated_checksum))) continue;
            if (account_ready &&
                (!menu_account_read(&menu_account, repeated_account) ||
                 memcmp(account_labels, repeated_account,
                        sizeof(account_labels)) != 0)) {
                account_ready = FALSE;
                next_account_probe = GetTickCount64() + 5000;
                continue;
            }
            repeated_loading_present = loading_probe_ready &&
                                       loading_probe.panel == menu.panel &&
                                       loading_probe_phase(&loading_probe) == LOADING_PHASE_ACTIVE;
            if (!dm_menu_entries(&menu, info_ready, info_ready,
                                    repeated_loading_present, account_ready ? menu_account.state : 0,
                                    &repeated_entries) ||
                !menu_entries_same(&entries, &repeated_entries)) continue;
            {
                unsigned i;
                BOOL changed = FALSE;
                for (i = 0; i < menu.count; ++i)
                    if (wcscmp(labels[menu.order[i]], repeat[menu.order[i]])) changed = TRUE;
                if (changed) continue;
            }
            if(awaiting_activation_menu) {
                if(!tool_dialogs_empty(&menu.found) || !own_window_foreground()) continue;
                awaiting_activation_menu=FALSE; activation_menu_notice=TRUE;
                activation_log(L"tester_gone_menu_recognized",NULL,NULL,1);
            }
            if(awaiting_credits_return) {
                CreditsTarget closed; uint32_t flags;
                if(!credits_snapshot(&menu,&closed,FALSE) || !read_exact(closed.view+0xD8,&flags,4) || !(flags&8)) continue;
                if(credits_return_window && (!object_name_is(credits_return_window,"JominiCreditsWindow") ||
                   !read_exact(credits_return_window+0xD8,&flags,4) || !(flags&8))) continue;
                awaiting_credits_return=FALSE; credits_menu_notice=TRUE;
                credits_return_window=0;
                activation_log(L"credits_gone_menu_recognized",NULL,NULL,1);
            }
            if(awaiting_ach_result && ach_pending_kind==ACH_CLOSE) {
                if(!achievements_closed_member(&menu.found,ach_return_window))continue;
                awaiting_ach_result=FALSE; ach_menu_notice=TRUE; ach_return_window=0;
                activation_log(L"achievements_gone_menu_recognized",NULL,NULL,1);
            }
            selection = menu_entries_reconcile(&entries, selected_id, selection);
            if (selection < 0 || !menu_entries_format_mode(&entries, (unsigned)selection, labels,
                    account_ready ? account_labels : NULL,
                    version, checksum, loading_present ? loading_probe.loading_label : NULL,
                    TRUE, resume_notice, 0,
                    text, sizeof(text) / sizeof(text[0]),dlc_apply_readonly)) continue;
            if(activation_menu_notice || credits_menu_notice || ach_menu_notice) {
                const WCHAR *prefix=ach_menu_notice ? L"Osiągnięcia zamknięte przyciskiem Zamknij. " :
                    credits_menu_notice ? L"Panel Twórcy zamknięty przyciskiem Wstecz. " : L"Tester sprzętu zamknięty przyciskiem OK. ";
                size_t prefix_length=wcslen(prefix),length=wcslen(text);
                if(prefix_length+length<MAX_TESTER_SPEECH) {
                    memmove(text+prefix_length,text,(length+1)*sizeof(WCHAR));
                    memcpy(text,prefix,prefix_length*sizeof(WCHAR));
                }
            }
            /* The verified login acknowledgement already announced the
             * return. Revalidate the entire menu, then arm navigation
             * without cancelling that speech or adding a cooldown. */
            /* This acknowledgement belongs only to this iteration. A
             * continue, pause or focus change must not silence a later view. */
            announced = ((login_returned_menu || account_message_returned_menu || profile_returned_menu || settings_returned_menu || load_game_returned_menu || new_game_returned_menu || recommended_returned_menu || dlc_mods_returned_menu || dlc_apply_returned) && own_window_foreground() &&
                         generation==InterlockedCompareExchange(&pause_generation,0,0) &&
                         !InterlockedCompareExchange(&navigation_paused,0,0)) || (entries.ids[selection]==MENU_ENTRY_ACCOUNT_STATUS_ID ? ca_say(&speech,text) : say(&speech,text));
            next_speech = GetTickCount64() + 5000;
            if (announced) {
                activation_menu_notice=FALSE;
                credits_menu_notice=FALSE;
                ach_menu_notice=FALSE;
                blocked_notice = FALSE;
                resume_notice = FALSE;
                selected_id = (int)entries.ids[selection];
                announced_entries = entries;
            }
        } else {
            int action = take_input();
            if(action==NAV_ACTIVATE) {
                if(dlc_apply_readonly) {
                    menu_confirmation.valid=FALSE;
                    say(&speech,L"Zastosuj jest nadal w toku. Menu można czytać strzałkami; aktywacja czeka na potwierdzenie zakończenia. Nie ponawiaj Zastosuj.");
                    Sleep(100);continue;
                }
                unsigned id=entries.ids[selection]; uintptr_t button;
                const WCHAR *label=id<MENU_COUNT?labels[id]:
                    (id==MENU_ENTRY_CREATE_ACCOUNT_ID || id==MENU_ENTRY_SOCIAL_PROFILE_ID)?account_labels[1]:
                    (id==MENU_ENTRY_LOGIN_ID || id==MENU_ENTRY_LOGOUT_ID)?account_labels[2]:NULL;
                if(id==MENU_ENTRY_VERSION_ID || id==MENU_ENTRY_CHECKSUM_ID) {
                    menu_confirmation.valid=FALSE; gate_input(FALSE);
                    const WCHAR *value=id==MENU_ENTRY_VERSION_ID?version:checksum;
                    int copied=info_ready?menu_copy_info(&menu,&menu_info,id,value,last_input_tick):CLIP_STALE;
                    if(copied==CLIP_COPIED) {
                        swprintf(text,MAX_TESTER_SPEECH,L"%ls skopiowana do schowka. %ls.",
                            id==MENU_ENTRY_VERSION_ID?L"Wersja gry":L"Suma kontrolna",value);
                        say(&speech,text);
                        menu_discovery_log(id==MENU_ENTRY_VERSION_ID?L"menu_version_copied":L"menu_checksum_copied",&menu.found,1);
                    } else if(copied==CLIP_BUSY) say(&speech,L"Nie skopiowano. Schowek jest zajęty. Naciśnij Enter ponownie.");
                    else if(copied==CLIP_STALE) say(&speech,L"Nie skopiowano. Zmienił się fokus lub odczyt informacji menu.");
                    else say(&speech,L"Nie udało się potwierdzić skopiowania do schowka.");
                } else if(id==MENU_ENTRY_MODS_ID) {
                    menu_confirmation.valid=FALSE;gate_input(FALSE);
                    if(!dm_request(&dlc_mods_ui,self,&menu,last_input_tick))
                        say(&speech,L"Nie potwierdzono żądania otwarcia panelu Mody i DLC.");
                } else if(!label) {
                    menu_confirmation.valid=FALSE;
                    say(&speech,L"To informacja, bez akcji do wykonania.");
                } else if(!menu_entry_button(&menu,account_ready?&menu_account:NULL,id,&button)) {
                    menu_confirmation.valid=FALSE;
                    say(&speech,L"Nie potwierdzono bieżącego przycisku. Aktywacja wstrzymana.");
                } else {
                    BOOL confirmed=menu_confirmation_matches(&menu_confirmation,&menu,id,label,generation,GetTickCount());
                    menu_confirmation.valid=FALSE;
                    if(request_menu_activation(self,&menu,account_ready?&menu_account:NULL,id,label,confirmed,last_input_tick)) {
                        wcscpy(menu_action_label,label); menu_action_id=id;
                        menu_request_pending=TRUE; gate_input(FALSE);
                    } else say(&speech,L"Nie wysłano aktywacji. Sprawdź fokus gry i stan nawigacji.");
                }
                Sleep(100); continue;
            }
            if (action) {
                menu_confirmation.valid=FALSE;
                int next = move_selection(selection, action, entries.count);
                if (InterlockedCompareExchange(&navigation_paused, 0, 0) ||
                    read_menu(&menu, repeat) != CONTEXT_MENU || !own_window_foreground()) {
                    gate_input(FALSE); continue;
                }
                if (info_ready && !menu_info_read(&menu_info,
                        repeated_version, repeated_checksum)) {
                    info_ready = FALSE;
                    next_info_probe = GetTickCount64() + 5000;
                    gate_input(FALSE);
                    announced = FALSE;
                    next_speech = 0;
                    continue;
                }
                if (account_ready &&
                    !menu_account_read(&menu_account, repeated_account)) {
                    account_ready = FALSE;
                    next_account_probe = GetTickCount64() + 5000;
                    gate_input(FALSE);
                    announced = FALSE;
                    next_speech = 0;
                    continue;
                }
                repeated_loading_present = loading_probe_ready &&
                                           loading_probe.panel == menu.panel &&
                                           loading_probe_phase(&loading_probe) == LOADING_PHASE_ACTIVE;
                if (!dm_menu_entries(&menu, info_ready, info_ready,
                                        repeated_loading_present, account_ready ? menu_account.state : 0,
                                        &repeated_entries) ||
                    !menu_entries_same(&entries, &repeated_entries) ||
                    !menu_entries_format_mode(&repeated_entries, (unsigned)next, repeat,
                        account_ready ? repeated_account : NULL,
                        repeated_version, repeated_checksum,
                        repeated_loading_present ? loading_probe.loading_label : NULL,
                        FALSE, FALSE,
                        next == selection ? action : 0,
                        text, sizeof(text) / sizeof(text[0]),dlc_apply_readonly)) {
                    gate_input(FALSE); announced = FALSE; continue;
                }
                if (repeated_entries.ids[next]==MENU_ENTRY_ACCOUNT_STATUS_ID ? ca_say(&speech,text) : say(&speech,text)) {
                    selection = next;
                    selected_id = (int)entries.ids[selection];
                }
                else { announced = FALSE; gate_input(FALSE); next_speech = GetTickCount64() + 5000; }
            }
        }
        /* A fresh context check precedes re-arming, including after synchronous RPC. */
        {
            uintptr_t context_now,root_now,special_now;
            BOOL ready = announced && own_window_foreground() &&
                         read_menu(&menu, repeat) == CONTEXT_MENU &&
                         menu_native_surface(&menu,&context_now,&root_now,&special_now);
            MenuEntries armed_entries;
            if (ready && info_ready &&
                !menu_info_read(&menu_info, repeated_version, repeated_checksum)) {
                info_ready = FALSE;
                next_info_probe = GetTickCount64() + 5000;
                ready = FALSE;
            }
            if (ready && account_ready &&
                !menu_account_read(&menu_account, repeated_account)) {
                account_ready = FALSE;
                next_account_probe = GetTickCount64() + 5000;
                ready = FALSE;
            }
            if (ready) {
                repeated_loading_present = loading_probe_ready &&
                                           loading_probe.panel == menu.panel &&
                                           loading_probe_phase(&loading_probe) == LOADING_PHASE_ACTIVE;
                ready = dm_menu_entries(&menu, info_ready, info_ready,
                                           repeated_loading_present, account_ready ? menu_account.state : 0,
                                           &armed_entries) &&
                        menu_entries_same(&armed_entries, &announced_entries);
            }
            gate_input(ready);
        }
        Sleep(100);
    }
    gate_input(FALSE);
    db_stop();
    tta_stop();
    st_clear(&settings_ui);
    ld_clear(&load_game_ui);
    ng_clear(&new_game_ui);
    nr_clear(&recommended_ui);
    mp_clear(&map_ui);
    legal_clear(&legal_ui);
    SecureZeroMemory(&login_ui,sizeof(login_ui));
    SecureZeroMemory(&profile_ui,sizeof(profile_ui));
    SecureZeroMemory(&account_message_ui,sizeof(account_message_ui));
    SecureZeroMemory(&create_ui,sizeof(create_ui));
    stop_ok_activation();
    credits_document_clear(&credits_document);
    PostThreadMessageW(thread_id, WM_QUIT, 0, 0);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    FreeLibrary(speech.dll);
    core_status(L"Rdzeń nawigacji zatrzymany; obsługa strzałek odłączona.");
    return 0;
}

#endif
BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(module);
    return TRUE;
}

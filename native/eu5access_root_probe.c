/*
 * Bounded, read-only observation of a statically identified EU5 global.
 * This is a standalone diagnostic, never loaded into the game.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <bcrypt.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define EXPECTED_SHA256 "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
#define EXPECTED_EXE_LENGTH 142660216LL
#define ROOT_SLOT_RVA 0x8382498u
#define GUI_CONTEXT_TABLE_RVA 0x75DE0A8u
#define GUI_CONTEXT_COUNT 16u
#define WIDGET_VTABLE_RVA 0x6566B50u
#define WINDOW_VTABLE_RVA 0x6565C10u
#define MAX_DIALOG_CHILDREN 16u
#define UBER_WIDGET_VTABLE_RVA 0x6315CE8u
#define LOADING_HBOX_VTABLE_RVA 0x630F7E0u
#define LOADING_VBOX_VTABLE_RVA 0x630FE00u
#define TEXT_VTABLE_RVA 0x630BC60u
#define LOADING_OBJECT_COUNT 5u
#define LOADING_FIELD_COUNT 7u
#define LOADING_TEXT_BYTES 512u
#define MAINMENU_LITERAL_RVA 0x62A0250u
#define FALLBACK_RVA 0x65E0E00u
#define STATE_COMPLETE_RVA 0xEFFC10u
#define STATE_PRELOADING_RVA 0xEFFCA0u
#define MAX_DURATION_MS 180000u

typedef enum NameResult { NAME_UNKNOWN, NAME_MAIN_MENU, NAME_OTHER } NameResult;
typedef struct ProbeSample {
    uint64_t root;
    uint64_t root_again;
    uint64_t q;
    uint64_t state;
    uint64_t text_pointer;
    unsigned char descriptor[16];
    unsigned char text[8];
    unsigned char state_byte;
    DWORD root_error;
    DWORD q_error;
    DWORD descriptor_error;
    DWORD state_error;
    DWORD state_byte_error;
    DWORD text_error;
    DWORD root_again_error;
    int descriptor_ok;
    int state_byte_ok;
    int text_ok;
    int root_stable;
    int used_fallback;
    NameResult name;
    const char *branch;
    const char *reason;
} ProbeSample;

typedef struct GuiRow {
    unsigned char entry[16];
    unsigned char name_field[64];
    uint64_t context;
    uint64_t root;
    uint64_t vtable;
    uint64_t parent;
    uint64_t children;
    uint32_t child_count;
    unsigned char flag;
    int entry_ok;
    int name_ok;
    int root_name_known;
    int vtable_known;
    int stable;
    int duplicate;
    const char *reason;
} GuiRow;

typedef struct GuiRootCandidate {
    unsigned slot;
    uint64_t context;
    uint64_t root;
} GuiRootCandidate;

typedef struct GuiPanelCandidate {
    uint64_t root;
    uint64_t layer;
    uint64_t panel;
    unsigned slot;
} GuiPanelCandidate;

typedef enum LoadingPhase {
    LOADING_UNKNOWN, LOADING_ACTIVE, LOADING_READY, LOADING_ABSENT
} LoadingPhase;

typedef struct LoadingBranch {
    GuiPanelCandidate panel;
    uint64_t objects[LOADING_OBJECT_COUNT];
    uint32_t high_state[LOADING_OBJECT_COUNT];
    wchar_t loading_label[128];
} LoadingBranch;

typedef struct LoadingFields {
    uint32_t raw[LOADING_OBJECT_COUNT][LOADING_FIELD_COUNT];
    uint32_t alpha[LOADING_OBJECT_COUNT];
} LoadingFields;

static uint64_t filetime_number(FILETIME ft) {
    return ((uint64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
}

static int sha256_file(const wchar_t *path, char result[65]) {
    BCRYPT_ALG_HANDLE algorithm = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    FILE *file = NULL;
    unsigned char digest[32];
    unsigned char buffer[65536];
    size_t count;
    int okay = 0;
    static const char hex[] = "0123456789ABCDEF";
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, NULL, 0) < 0 ||
        BCryptCreateHash(algorithm, &hash, NULL, 0, NULL, 0, 0) < 0 ||
        !(file = _wfopen(path, L"rb"))) goto done;
    while ((count = fread(buffer, 1, sizeof(buffer), file)) != 0) {
        if (BCryptHashData(hash, buffer, (ULONG)count, 0) < 0) goto done;
    }
    if (ferror(file) || BCryptFinishHash(hash, digest, sizeof(digest), 0) < 0) goto done;
    for (unsigned i = 0; i < sizeof(digest); ++i) {
        result[i * 2] = hex[digest[i] >> 4];
        result[i * 2 + 1] = hex[digest[i] & 15u];
    }
    result[64] = '\0';
    okay = 1;
done:
    if (file) fclose(file);
    if (hash) BCryptDestroyHash(hash);
    if (algorithm) BCryptCloseAlgorithmProvider(algorithm, 0);
    return okay;
}

static int parse_u64(const wchar_t *arg, uint64_t *value) {
    wchar_t *end = NULL;
    unsigned __int64 parsed;
    if (!arg || !*arg || *arg == L'-') return 0;
    parsed = _wcstoui64(arg, &end, 10);
    if (end == arg || *end) return 0;
    *value = (uint64_t)parsed;
    return 1;
}

static int safe_address(uint64_t address, size_t size) {
    return address >= 0x10000u && address <= 0x00007FFFFFFFFFFFULL &&
           size <= 0x00007FFFFFFFFFFFULL - address + 1u;
}

static int read_at(HANDLE process, uint64_t address, void *out, SIZE_T size, DWORD *error) {
    SIZE_T got = 0;
    if (!safe_address(address, size)) {
        *error = ERROR_INVALID_ADDRESS;
        return 0;
    }
    if (!ReadProcessMemory(process, (LPCVOID)(uintptr_t)address, out, size, &got) || got != size) {
        *error = got && got != size ? ERROR_PARTIAL_COPY : GetLastError();
        return 0;
    }
    *error = ERROR_SUCCESS;
    return 1;
}

static uint64_t load_u64(const unsigned char *bytes) {
    uint64_t value;
    memcpy(&value, bytes, sizeof(value));
    return value;
}

static int sample_still_stable(HANDLE process, uint64_t root_slot,
                               uint64_t descriptor_location, ProbeSample *sample) {
    uint64_t root_again = 0, q_again = 0, state_again = 0;
    unsigned char descriptor_again[16], text_again[8], byte_again = 0;
    DWORD error = 0;
    if (!read_at(process, root_slot, &root_again, 8, &error) ||
        root_again != sample->root ||
        !read_at(process, sample->root + 0xA8u, &q_again, 8, &error) ||
        q_again != sample->q ||
        !read_at(process, sample->root + 0xB0u, &state_again, 8, &error) ||
        state_again != sample->state ||
        !read_at(process, descriptor_location, descriptor_again, 16, &error) ||
        memcmp(descriptor_again, sample->descriptor, 16) != 0)
        return 0;
    if (sample->state_byte_ok &&
        (!read_at(process, sample->state + 0x161u, &byte_again, 1, &error) ||
         byte_again != sample->state_byte)) return 0;
    if (sample->text_ok &&
        (!read_at(process, sample->text_pointer, text_again, 8, &error) ||
         memcmp(text_again, sample->text, 8) != 0)) return 0;
    return 1;
}

static void sample_once(HANDLE process, uint64_t root_slot, uint64_t fallback,
                        uint64_t mainmenu_literal,
                        ProbeSample *sample) {
    uint64_t descriptor_high;
    uint64_t descriptor_location;
    memset(sample, 0, sizeof(*sample));
    sample->name = NAME_UNKNOWN;
    sample->branch = "none";
    sample->reason = "unknown";
    if (!read_at(process, root_slot, &sample->root, sizeof(sample->root), &sample->root_error)) {
        sample->reason = "root_read_failed";
        return;
    }
    if (!sample->root) {
        sample->reason = "root_null";
        return;
    }
    if (!safe_address(sample->root, 0x162u)) {
        sample->reason = "root_invalid";
        return;
    }
    if (!read_at(process, sample->root + 0xA8u, &sample->q, sizeof(sample->q), &sample->q_error)) {
        sample->reason = "q_read_failed";
    } else {
        uint64_t location = sample->q && safe_address(sample->q, 0x118u) ?
                            sample->q + 0x108u : fallback;
        sample->used_fallback = sample->q == 0;
        if (sample->q && !safe_address(sample->q, 0x118u)) {
            sample->descriptor_error = ERROR_INVALID_ADDRESS;
            sample->reason = "q_invalid";
        } else {
            sample->descriptor_ok = read_at(process, location, sample->descriptor,
                                            sizeof(sample->descriptor), &sample->descriptor_error);
            if (!sample->descriptor_ok) sample->reason = "descriptor_read_failed";
        }
    }
    if (!read_at(process, sample->root + 0xB0u, &sample->state,
                 sizeof(sample->state), &sample->state_error)) {
        if (sample->reason == NULL || strcmp(sample->reason, "unknown") == 0)
            sample->reason = "state_pointer_read_failed";
    } else if (!sample->state) {
        if (strcmp(sample->reason, "unknown") == 0) sample->reason = "state_null";
    } else if (!safe_address(sample->state, 0x162u)) {
        sample->state_byte_error = ERROR_INVALID_ADDRESS;
        if (strcmp(sample->reason, "unknown") == 0) sample->reason = "state_pointer_invalid";
    } else {
        sample->state_byte_ok = read_at(process, sample->state + 0x161u,
                                        &sample->state_byte, 1, &sample->state_byte_error);
        if (!sample->state_byte_ok && strcmp(sample->reason, "unknown") == 0)
            sample->reason = "state_byte_read_failed";
    }
    sample->root_stable = read_at(process, root_slot, &sample->root_again,
                                  sizeof(sample->root_again), &sample->root_again_error) &&
                          sample->root_again == sample->root;
    if (!sample->root_stable) {
        sample->reason = "root_changed_or_unreadable";
        return;
    }
    if (!sample->descriptor_ok) return;
    descriptor_location = sample->q ? sample->q + 0x108u : fallback;
    descriptor_high = load_u64(sample->descriptor + 8);
    if (((descriptor_high >> 32) & 0xFFu) != 0) {
        sample->branch = "long";
        if ((uint32_t)descriptor_high != 8u) {
            if (!sample_still_stable(process, root_slot, descriptor_location, sample)) {
                sample->reason = "changed_during_sample";
                return;
            }
            sample->name = NAME_OTHER;
            sample->reason = "long_length_not_eight";
            return;
        }
        sample->text_pointer = load_u64(sample->descriptor);
        sample->text_ok = read_at(process, sample->text_pointer, sample->text,
                                  sizeof(sample->text), &sample->text_error);
        if (!sample->text_ok) {
            sample->reason = "long_text_unreadable";
            return;
        }
        if (!sample_still_stable(process, root_slot, descriptor_location, sample)) {
            sample->reason = "changed_during_sample";
            return;
        }
        sample->name = memcmp(sample->text, "MainMenu", 8) == 0 ? NAME_MAIN_MENU : NAME_OTHER;
        sample->reason = sample->name == NAME_MAIN_MENU ? "mainmenu_long" : "other_long_text";
        return;
    }
    sample->branch = sample->used_fallback ? "fallback" : "short_helper";
    if (!sample->used_fallback && descriptor_high == 8u &&
        load_u64(sample->descriptor) == mainmenu_literal) {
        sample->text_pointer = mainmenu_literal;
        sample->text_ok = read_at(process, sample->text_pointer, sample->text,
                                  sizeof(sample->text), &sample->text_error);
        if (!sample->text_ok) {
            sample->reason = "short_literal_unreadable";
            return;
        }
        if (!sample_still_stable(process, root_slot, descriptor_location, sample)) {
            sample->reason = "changed_during_sample";
            return;
        }
        sample->name = memcmp(sample->text, "MainMenu", 8) == 0 ? NAME_MAIN_MENU : NAME_UNKNOWN;
        sample->reason = sample->name == NAME_MAIN_MENU ?
                         "mainmenu_exact_literal_stable" : "literal_bytes_mismatch";
        return;
    }
    sample->reason = "short_helper_not_decoded";
}

static const char *name_text(NameResult name) {
    return name == NAME_MAIN_MENU ? "MainMenu" : name == NAME_OTHER ? "Other" : "UNKNOWN";
}

static const char *predicate_text(const ProbeSample *sample, unsigned expected) {
    if (!sample->root_stable) return "UNKNOWN";
    if (sample->name == NAME_OTHER) return "FALSE";
    if (sample->name != NAME_MAIN_MENU || !sample->state_byte_ok) return "UNKNOWN";
    return sample->state_byte == expected ? "TRUE" : "FALSE";
}

static void bytes_hex(const unsigned char *bytes, size_t count, char *out) {
    static const char digits[] = "0123456789ABCDEF";
    for (size_t i = 0; i < count; ++i) {
        out[i * 2] = digits[bytes[i] >> 4];
        out[i * 2 + 1] = digits[bytes[i] & 15u];
    }
    out[count * 2] = '\0';
}

static int root_name_is_known(HANDLE process, const unsigned char field[64]) {
    DWORD error = 0;
    char indirect[7];
    uint64_t pointer;
    if (memcmp(field, "_root_", sizeof(indirect)) == 0) return 1;
    pointer = load_u64(field);
    return read_at(process, pointer, indirect, sizeof(indirect), &error) &&
           memcmp(indirect, "_root_", sizeof(indirect)) == 0;
}

static unsigned sample_gui_table(HANDLE process, uint64_t base, FILE *report,
                                 const SYSTEMTIME *utc, uint64_t elapsed,
                                 GuiRootCandidate candidates[GUI_CONTEXT_COUNT]) {
    GuiRow rows[GUI_CONTEXT_COUNT];
    DWORD error = 0;
    unsigned consistent = 0;
    for (unsigned i = 0; i < GUI_CONTEXT_COUNT; ++i) {
        GuiRow *row = &rows[i];
        uint64_t table_entry = base + GUI_CONTEXT_TABLE_RVA + (uint64_t)i * 16u;
        unsigned char again[16];
        uint64_t root_again = 0;
        memset(row, 0, sizeof(*row));
        row->reason = "UNKNOWN";
        row->entry_ok = read_at(process, table_entry, row->entry,
                                sizeof(row->entry), &error);
        if (!row->entry_ok) {
            row->reason = "entry_unreadable";
            continue;
        }
        row->context = load_u64(row->entry);
        row->flag = row->entry[8];
        if (!row->context) {
            row->reason = "context_null";
            continue;
        }
        if (!safe_address(row->context, 0xE0u) ||
            !read_at(process, row->context + 0xD8u, &row->root, 8, &error)) {
            row->reason = "context_root_unreadable";
            continue;
        }
        if (!row->root) {
            row->reason = "root_null";
            continue;
        }
        if (!safe_address(row->root, 0x1D8u) ||
            !read_at(process, row->root, &row->vtable, 8, &error) ||
            !read_at(process, row->root + 0xF0u, &row->parent, 8, &error) ||
            !read_at(process, row->root + 0xF8u, &row->children, 8, &error) ||
            !read_at(process, row->root + 0x104u, &row->child_count, 4, &error) ||
            !read_at(process, row->root + 0x198u, row->name_field,
                     sizeof(row->name_field), &error)) {
            row->reason = "root_header_unreadable";
            continue;
        }
        row->name_ok = 1;
        row->root_name_known = root_name_is_known(process, row->name_field);
        row->vtable_known = row->vtable == base + WIDGET_VTABLE_RVA;
        row->stable = read_at(process, table_entry, again, sizeof(again), &error) &&
                      memcmp(again, row->entry, sizeof(again)) == 0 &&
                      read_at(process, row->context + 0xD8u, &root_again, 8, &error) &&
                      root_again == row->root;
        if (!row->stable) row->reason = "changed_during_read";
        else if (!row->root_name_known) row->reason = "unknown_root_name";
        else if (!row->vtable_known) row->reason = "unknown_root_vtable";
        else if (row->parent != 0) row->reason = "root_parent_nonzero";
        else if (row->child_count > 256u ||
                 (row->child_count && !safe_address(row->children,
                                                    (size_t)row->child_count * 8u)))
            row->reason = "invalid_child_header";
        else row->reason = "known_root_header_only";
    }
    for (unsigned i = 0; i < GUI_CONTEXT_COUNT; ++i) {
        if (!rows[i].context && !rows[i].root) continue;
        for (unsigned j = i + 1; j < GUI_CONTEXT_COUNT; ++j) {
            if ((rows[i].context && rows[i].context == rows[j].context) ||
                (rows[i].root && rows[i].root == rows[j].root)) {
                rows[i].duplicate = 1;
                rows[j].duplicate = 1;
                rows[i].reason = "duplicate_context_or_root";
                rows[j].reason = "duplicate_context_or_root";
            }
        }
    }
    for (unsigned i = 0; i < GUI_CONTEXT_COUNT; ++i) {
        GuiRow *row = &rows[i];
        char entry_hex[33], name_hex[129];
        if (strcmp(row->reason, "known_root_header_only") == 0) {
            if (candidates) {
                candidates[consistent].slot = i;
                candidates[consistent].context = row->context;
                candidates[consistent].root = row->root;
            }
            ++consistent;
        }
        if (!report || !utc) continue;
        bytes_hex(row->entry, sizeof(row->entry), entry_hex);
        bytes_hex(row->name_field, sizeof(row->name_field), name_hex);
        fprintf(report,
                "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ\t%llu\t%u\t%s\t0x%llX\t%02X\t0x%llX\t0x%llX\t0x%llX\t0x%llX\t%u\t%s\t%s\t%s\t%d\t%d\t%s\n",
                utc->wYear, utc->wMonth, utc->wDay, utc->wHour, utc->wMinute,
                utc->wSecond, utc->wMilliseconds, (unsigned long long)elapsed, i,
                entry_hex, (unsigned long long)row->context, row->flag,
                (unsigned long long)row->root, (unsigned long long)row->vtable,
                (unsigned long long)row->parent, (unsigned long long)row->children,
                row->child_count, name_hex,
                row->root_name_known ? "_root_" : "UNKNOWN",
                row->vtable_known ? "MATCH" : "UNKNOWN",
                row->stable, row->duplicate, row->reason);
    }
    return consistent;
}

static int read_ascii_name(HANDLE process, uint64_t object, char name[64]) {
    unsigned char field[64], indirect[64];
    const unsigned char *bytes = field;
    uint64_t pointer;
    DWORD error = 0;
    int valid = 0;
    if (!safe_address(object, 0x1D8u) ||
        !read_at(process, object + 0x198u, field, sizeof(field), &error)) return 0;
    for (unsigned i = 0; i < 63; ++i) {
        if (field[i] == 0) { valid = i > 0; break; }
        if (field[i] < 0x20u || field[i] > 0x7Eu) break;
    }
    if (!valid) {
        pointer = load_u64(field);
        if (!read_at(process, pointer, indirect, sizeof(indirect), &error)) return 0;
        bytes = indirect;
    }
    for (unsigned i = 0; i < 63; ++i) {
        if (bytes[i] == 0) {
            if (!i) return 0;
            memcpy(name, bytes, i);
            name[i] = '\0';
            return 1;
        }
        if (bytes[i] < 0x20u || bytes[i] > 0x7Eu) return 0;
    }
    return 0;
}

/* A pointer whose low bytes are printable ASCII followed by zero is not an
 * inline one-character name. Compare expected names before trying the pointer,
 * just as the in-process reader does. */
static int expected_object_name(HANDLE process, uint64_t object,
                                const char *expected) {
    unsigned char field[64];
    char indirect[64];
    uint64_t pointer;
    size_t length = strlen(expected) + 1u;
    DWORD error = 0;
    if (length > sizeof(indirect) || !safe_address(object, 0x1D8u) ||
        !read_at(process, object + 0x198u, field, sizeof(field), &error)) return 0;
    if (memcmp(field, expected, length) == 0) return 1;
    pointer = load_u64(field);
    return safe_address(pointer, length) &&
           read_at(process, pointer, indirect, length, &error) &&
           memcmp(indirect, expected, length) == 0;
}

static int read_child_list(HANDLE process, uint64_t parent,
                           uint64_t children[256], uint32_t *count) {
    uint64_t pointer = 0, pointer_again = 0;
    uint32_t count_again = 0;
    DWORD error = 0;
    if (!safe_address(parent, 0x108u) ||
        !read_at(process, parent + 0xF8u, &pointer, 8, &error) ||
        !read_at(process, parent + 0x104u, count, 4, &error) ||
        *count > 256u ||
        (*count && !read_at(process, pointer, children, (SIZE_T)*count * 8u, &error)) ||
        !read_at(process, parent + 0xF8u, &pointer_again, 8, &error) ||
        !read_at(process, parent + 0x104u, &count_again, 4, &error) ||
        pointer_again != pointer || count_again != *count) return 0;
    return 1;
}

/* The diagnostic only needs the direct children of a tool-dialog container.
 * Read its small array twice, so an Escape during sampling is UNKNOWN. */
static int read_dialog_children(HANDLE process, uint64_t dialog,
                                uint64_t children[MAX_DIALOG_CHILDREN],
                                uint32_t *count) {
    uint64_t pointer = 0, pointer_again = 0;
    uint64_t again[MAX_DIALOG_CHILDREN];
    uint32_t count_again = 0;
    DWORD error = 0;
    if (!safe_address(dialog, 0x108u) ||
        !read_at(process, dialog + 0xF8u, &pointer, 8, &error) ||
        !read_at(process, dialog + 0x104u, count, 4, &error) ||
        *count > MAX_DIALOG_CHILDREN ||
        (*count && !read_at(process, pointer, children, (SIZE_T)*count * 8u, &error)) ||
        !read_at(process, dialog + 0xF8u, &pointer_again, 8, &error) ||
        !read_at(process, dialog + 0x104u, &count_again, 4, &error) ||
        pointer_again != pointer || count_again != *count ||
        (*count && !read_at(process, pointer_again, again,
                            (SIZE_T)*count * 8u, &error)) ||
        (*count && memcmp(children, again, (size_t)*count * 8u) != 0)) return 0;
    return 1;
}

static void log_dialog_row(FILE *report, const SYSTEMTIME *utc, uint64_t elapsed,
                           unsigned slot, const char *record, uint64_t root,
                           unsigned root_children, unsigned tools_count,
                           uint64_t dialog, unsigned dialog_children,
                           unsigned child_index, uint64_t child,
                           uint64_t parent, uint64_t vtable,
                           const char *name, const char *status) {
    if (!report || !utc) return;
    fprintf(report,
            "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ\t%llu\t%u\t%s\t0x%llX\t%u\t%u\t0x%llX\t%u\t%u\t0x%llX\t0x%llX\t0x%llX\t%s\t%s\n",
            utc->wYear, utc->wMonth, utc->wDay, utc->wHour, utc->wMinute,
            utc->wSecond, utc->wMilliseconds, (unsigned long long)elapsed,
            slot, record, (unsigned long long)root, root_children, tools_count,
            (unsigned long long)dialog, dialog_children, child_index,
            (unsigned long long)child, (unsigned long long)parent,
            (unsigned long long)vtable, name, status);
}

/* Structural evidence only. A child window is not proof that it is visible. */
static unsigned sample_gui_dialogs(HANDLE process, uint64_t base, FILE *report,
                                   const SYSTEMTIME *utc, uint64_t elapsed,
                                   const GuiRootCandidate *roots, unsigned root_count) {
    DWORD error = 0;
    unsigned verified_windows = 0;
    if (!root_count) {
        log_dialog_row(report, utc, elapsed, 0, "SUMMARY", 0, 0, 0,
                       0, 0, 0, 0, 0, 0, "UNKNOWN", "no_confirmed_roots");
        return 0;
    }
    for (unsigned r = 0; r < root_count && r < GUI_CONTEXT_COUNT; ++r) {
        const GuiRootCandidate *candidate = &roots[r];
        uint64_t root_children[256], root_children_again[256];
        uint64_t entry_address = base + GUI_CONTEXT_TABLE_RVA +
                                 (uint64_t)candidate->slot * 16u;
        uint64_t context_again = 0, root_again = 0, root_vtable = 0;
        uint64_t root_parent = 0;
        uint32_t count = 0, count_again = 0;
        unsigned tools_count = 0, root_windows = 0;
        int root_child_unknown = 0;
        char root_name[64] = "UNKNOWN";
        if (!read_at(process, entry_address, &context_again, 8, &error) ||
            context_again != candidate->context ||
            !read_at(process, candidate->context + 0xD8u, &root_again, 8, &error) ||
            root_again != candidate->root ||
            !read_at(process, candidate->root, &root_vtable, 8, &error) ||
            root_vtable != base + WIDGET_VTABLE_RVA ||
            !read_at(process, candidate->root + 0xF0u, &root_parent, 8, &error) ||
            root_parent != 0 ||
            !read_ascii_name(process, candidate->root, root_name) ||
            strcmp(root_name, "_root_") != 0 ||
            !read_child_list(process, candidate->root, root_children, &count)) {
            log_dialog_row(report, utc, elapsed, candidate->slot, "ROOT", candidate->root,
                           0, 0, 0, 0, 0, 0, 0, 0, "UNKNOWN", "root_or_children_unknown");
            continue;
        }
        for (unsigned i = 0; i < count; ++i) {
            uint64_t dialog = root_children[i], dialog_parent = 0, dialog_vtable = 0;
            uint64_t children[MAX_DIALOG_CHILDREN], children_again[MAX_DIALOG_CHILDREN];
            uint32_t child_count = 0, child_count_again = 0;
            char name[64] = "UNKNOWN";
            unsigned occurrences = 0;
            int linked, one_window = 0;
            if (!safe_address(dialog, 0x1D8u) ||
                !read_ascii_name(process, dialog, name)) {
                root_child_unknown = 1;
                log_dialog_row(report, utc, elapsed, candidate->slot, "ROOT_CHILD",
                               candidate->root, count, tools_count, 0, 0,
                               i, dialog, 0, 0, "UNKNOWN", "root_child_name_unknown");
                continue;
            }
            for (unsigned j = 0; j < count; ++j)
                if (root_children[j] == dialog) ++occurrences;
            linked = occurrences == 1 &&
                     read_at(process, dialog, &dialog_vtable, 8, &error) &&
                     read_at(process, dialog + 0xF0u, &dialog_parent, 8, &error) &&
                     dialog_parent == candidate->root;
            if (!linked) root_child_unknown = 1;
            if (strcmp(name, "_tools_dialog_") != 0) continue;
            ++tools_count;
            if (!linked || dialog_vtable != base + WIDGET_VTABLE_RVA) {
                root_child_unknown = 1;
                log_dialog_row(report, utc, elapsed, candidate->slot, "CONTAINER",
                               candidate->root, count, tools_count, dialog, 0,
                               i, 0, dialog_parent, dialog_vtable, name,
                               "nonreciprocal_or_unknown_vtable");
                continue;
            }
            if (!read_dialog_children(process, dialog, children, &child_count)) {
                root_child_unknown = 1;
                log_dialog_row(report, utc, elapsed, candidate->slot, "CONTAINER",
                               candidate->root, count, tools_count, dialog, 0,
                               i, 0, dialog_parent, dialog_vtable, name,
                               "dialog_children_unknown_or_over_limit");
                continue;
            }
            log_dialog_row(report, utc, elapsed, candidate->slot, "CONTAINER",
                           candidate->root, count, tools_count, dialog, child_count,
                           i, 0, dialog_parent, dialog_vtable, name,
                           child_count ? "attached_children_structure_only" : "empty_structure_only");
            for (unsigned k = 0; k < child_count; ++k) {
                uint64_t child = children[k], child_parent = 0, child_vtable = 0;
                uint64_t child_parent_again = 0, child_vtable_again = 0;
                char child_name[64] = "UNNAMED_OR_UNKNOWN";
                unsigned matches = 0;
                int child_linked;
                for (unsigned j = 0; j < child_count; ++j)
                    if (children[j] == child) ++matches;
                child_linked = matches == 1 && safe_address(child, 0x1D8u) &&
                               read_at(process, child, &child_vtable, 8, &error) &&
                               read_at(process, child + 0xF0u, &child_parent, 8, &error) &&
                               child_parent == dialog &&
                               read_at(process, child, &child_vtable_again, 8, &error) &&
                               read_at(process, child + 0xF0u, &child_parent_again, 8, &error) &&
                               child_vtable_again == child_vtable &&
                               child_parent_again == child_parent;
                if (child_linked) read_ascii_name(process, child, child_name);
                else root_child_unknown = 1;
                log_dialog_row(report, utc, elapsed, candidate->slot, "CHILD",
                               candidate->root, count, tools_count, dialog, child_count,
                               k, child, child_parent, child_vtable, child_name,
                               !child_linked ? "nonreciprocal_or_changed" :
                               child_vtable == base + WINDOW_VTABLE_RVA ?
                               "direct_window_structure_only" : "other_child_structure_only");
                if (child_count == 1 && child_linked &&
                    child_vtable == base + WINDOW_VTABLE_RVA) one_window = 1;
            }
            if (!read_dialog_children(process, dialog, children_again,
                                      &child_count_again) ||
                child_count_again != child_count ||
                memcmp(children, children_again, (size_t)child_count * 8u) != 0) {
                root_child_unknown = 1;
                log_dialog_row(report, utc, elapsed, candidate->slot, "CONTAINER_RECHECK",
                               candidate->root, count, tools_count, dialog, child_count,
                               i, 0, dialog_parent, dialog_vtable, name,
                               "dialog_children_changed_during_sample");
            } else {
                if (one_window) ++root_windows;
                log_dialog_row(report, utc, elapsed, candidate->slot, "CONTAINER_RECHECK",
                               candidate->root, count, tools_count, dialog, child_count,
                               i, 0, dialog_parent, dialog_vtable, name,
                               "dialog_children_stable_structure_only");
            }
        }
        if (!read_at(process, entry_address, &context_again, 8, &error) ||
            context_again != candidate->context ||
            !read_at(process, candidate->context + 0xD8u, &root_again, 8, &error) ||
            root_again != candidate->root ||
            !read_child_list(process, candidate->root, root_children_again, &count_again) ||
            count_again != count ||
            memcmp(root_children, root_children_again, (size_t)count * 8u) != 0) {
            log_dialog_row(report, utc, elapsed, candidate->slot, "SUMMARY",
                           candidate->root, count, tools_count, 0, root_windows,
                           0, 0, 0, 0, "UNKNOWN", "root_changed_during_sample");
        } else if (root_child_unknown) {
            log_dialog_row(report, utc, elapsed, candidate->slot, "SUMMARY",
                           candidate->root, count, tools_count, 0, root_windows,
                           0, 0, 0, 0, "UNKNOWN", "root_child_or_dialog_unknown");
        } else {
            verified_windows += root_windows;
            log_dialog_row(report, utc, elapsed, candidate->slot, "SUMMARY",
                           candidate->root, count, tools_count, 0, root_windows,
                           0, 0, 0, 0, "UNKNOWN", "structure_only_visibility_unknown");
        }
    }
    return verified_windows;
}

static void log_path_node(FILE *report, const SYSTEMTIME *utc, uint64_t elapsed,
                          unsigned slot, unsigned depth, unsigned index,
                          uint64_t address, uint64_t parent, uint64_t expected,
                          uint64_t vtable, const char *name, const char *relation) {
    if (!report || !utc) return;
    fprintf(report,
            "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ\t%llu\t%u\t%u\t%u\t0x%llX\t0x%llX\t0x%llX\t0x%llX\t%s\t%s\n",
            utc->wYear, utc->wMonth, utc->wDay, utc->wHour, utc->wMinute,
            utc->wSecond, utc->wMilliseconds, (unsigned long long)elapsed,
            slot, depth, index, (unsigned long long)address,
            (unsigned long long)parent, (unsigned long long)expected,
            (unsigned long long)vtable, name, relation);
}

static int sample_gui_paths(HANDLE process, uint64_t base, FILE *report,
                            const SYSTEMTIME *utc, uint64_t elapsed,
                            const GuiRootCandidate *roots, unsigned root_count,
                            GuiPanelCandidate *panel_out) {
    DWORD error = 0;
    unsigned observed_panels = 0, observed_dialogs = 0, visited = 0;
    unsigned verified_roots = 0;
    GuiPanelCandidate selected_panel = {0};
    if (panel_out) memset(panel_out, 0, sizeof(*panel_out));
    if (!root_count) {
        log_path_node(report, utc, elapsed, 0, 0, 0, 0, 0, 0, 0,
                      "UNKNOWN", "no_confirmed_roots");
        return 0;
    }
    for (unsigned r = 0; r < root_count && r < GUI_CONTEXT_COUNT; ++r) {
        uint64_t children[256], children_again[256], root_again = 0, context_again = 0;
        uint64_t root_vtable = 0, root_parent = 0;
        uint32_t count = 0, count_again = 0;
        char root_name[64] = "UNKNOWN";
        unsigned root_panels = 0, root_dialogs = 0, root_layers = 0;
        uint64_t root_panel_address = 0, root_panel_layer = 0;
        int root_unknown = 0;
        const GuiRootCandidate *candidate = &roots[r];
        uint64_t entry_address = base + GUI_CONTEXT_TABLE_RVA +
                                 (uint64_t)candidate->slot * 16u;
        if (!read_at(process, entry_address, &context_again, 8, &error) ||
            context_again != candidate->context ||
            !read_at(process, candidate->context + 0xD8u, &root_again, 8, &error) ||
            root_again != candidate->root ||
            !read_at(process, candidate->root, &root_vtable, 8, &error) ||
            root_vtable != base + WIDGET_VTABLE_RVA ||
            !read_at(process, candidate->root + 0xF0u, &root_parent, 8, &error) ||
            root_parent != 0 ||
            !read_ascii_name(process, candidate->root, root_name) ||
            strcmp(root_name, "_root_") != 0 ||
            !read_child_list(process, candidate->root, children, &count)) {
            log_path_node(report, utc, elapsed, candidate->slot, 0, 0,
                          candidate->root, 0, 0, 0, "_root_", "root_changed_or_children_unknown");
            continue;
        }
        log_path_node(report, utc, elapsed, candidate->slot, 0, 0,
                      candidate->root, 0, 0, base + WIDGET_VTABLE_RVA,
                      "_root_", "structural_root_only");
        for (unsigned i = 0; i < count && visited < 512u; ++i) {
            uint64_t node = children[i], parent = 0, vtable = 0;
            char name[64] = "UNKNOWN";
            int repeated = 0, linked, named;
            for (unsigned j = 0; j < count; ++j)
                if (children[j] == node) ++repeated;
            ++visited;
            linked = repeated == 1 && safe_address(node, 0x1D8u) &&
                     read_at(process, node, &vtable, 8, &error) &&
                     read_at(process, node + 0xF0u, &parent, 8, &error) &&
                     parent == candidate->root;
            named = linked && read_ascii_name(process, node, name);
            log_path_node(report, utc, elapsed, candidate->slot, 1, i,
                          node, parent, candidate->root, vtable, name,
                          !linked ? "parent_or_duplicate_unknown" :
                          !named ? "name_unknown" : "reciprocal_parent");
            if (!linked || !named) { root_unknown = 1; continue; }
            if (strcmp(name, "_tools_dialog_") == 0 &&
                vtable == base + WIDGET_VTABLE_RVA) {
                ++root_dialogs;
            }
            if (strcmp(name, "_layer_") != 0) continue;
            ++root_layers;
            {
                uint64_t layer_children[256], layer_children_again[256];
                uint32_t layer_count = 0, layer_count_again = 0;
                if (!read_child_list(process, node, layer_children, &layer_count)) {
                    root_unknown = 1;
                    log_path_node(report, utc, elapsed, candidate->slot, 2, 0,
                                  node, 0, node, 0, "UNKNOWN", "layer_children_unknown");
                    continue;
                }
                for (unsigned k = 0; k < layer_count && visited < 512u; ++k) {
                    uint64_t child = layer_children[k], child_parent = 0, child_vtable = 0;
                    char child_name[64] = "UNKNOWN";
                    int occurrences = 0, child_linked, child_named;
                    for (unsigned j = 0; j < layer_count; ++j)
                        if (layer_children[j] == child) ++occurrences;
                    ++visited;
                    child_linked = occurrences == 1 && safe_address(child, 0x1D8u) &&
                                   read_at(process, child, &child_vtable, 8, &error) &&
                                   read_at(process, child + 0xF0u, &child_parent, 8, &error) &&
                                   child_parent == node;
                    child_named = child_linked && read_ascii_name(process, child, child_name);
                    log_path_node(report, utc, elapsed, candidate->slot, 2, k,
                                  child, child_parent, node, child_vtable, child_name,
                                  !child_linked ? "parent_or_duplicate_unknown" :
                                  !child_named ? "name_unknown" : "reciprocal_parent");
                    if (child_linked && child_named &&
                        strcmp(child_name, "mainmenu_panel") == 0 &&
                        child_vtable == base + UBER_WIDGET_VTABLE_RVA) {
                        ++root_panels;
                        root_panel_address = child;
                        root_panel_layer = node;
                    }
                    if (!child_linked || !child_named) root_unknown = 1;
                }
                if (!read_child_list(process, node, layer_children_again, &layer_count_again) ||
                    layer_count_again != layer_count ||
                    memcmp(layer_children, layer_children_again,
                           (size_t)layer_count * 8u) != 0) root_unknown = 1;
            }
        }
        if (!read_at(process, entry_address, &context_again, 8, &error) ||
            context_again != candidate->context ||
            !read_at(process, candidate->context + 0xD8u, &root_again, 8, &error) ||
            root_again != candidate->root ||
            !read_at(process, candidate->root, &root_vtable, 8, &error) ||
            root_vtable != base + WIDGET_VTABLE_RVA ||
            !read_at(process, candidate->root + 0xF0u, &root_parent, 8, &error) ||
            root_parent != 0 ||
            !read_ascii_name(process, candidate->root, root_name) ||
            strcmp(root_name, "_root_") != 0 ||
            !read_child_list(process, candidate->root, children_again, &count_again) ||
            count_again != count ||
            memcmp(children_again, children, (size_t)count * 8u) != 0 ||
            root_unknown) {
            log_path_node(report, utc, elapsed, candidate->slot, 9, 0,
                          candidate->root, 0, 0, 0, "SUMMARY", "root_or_children_changed_after_walk");
        } else {
            char summary[64];
            ++verified_roots;
            observed_panels += root_panels;
            observed_dialogs += root_dialogs;
            if (root_panels == 1u) {
                selected_panel.root = candidate->root;
                selected_panel.layer = root_panel_layer;
                selected_panel.panel = root_panel_address;
                selected_panel.slot = candidate->slot;
            }
            snprintf(summary, sizeof(summary), "layers=%u;panels=%u;tools=%u",
                     root_layers, root_panels, root_dialogs);
            log_path_node(report, utc, elapsed, candidate->slot, 9, 0,
                          candidate->root, 0, 0, 0, summary,
                          visited >= 512u ? "node_limit_unknown" : "observed_structure_only");
        }
    }
    {
        char summary[64];
        snprintf(summary, sizeof(summary), "roots=%u;panels=%u;tools=%u;nodes=%u",
                 root_count, observed_panels, observed_dialogs, visited);
        log_path_node(report, utc, elapsed, 999u, 9, 0, 0, 0, 0, 0,
                      summary, verified_roots == root_count &&
                      observed_panels == 1 && visited < 512u ?
                      "one_observed_structural_panel" : "ambiguous_or_absent_panel");
    }
    if (verified_roots == root_count && observed_panels == 1 && visited < 512u &&
        selected_panel.panel) {
        if (panel_out) *panel_out = selected_panel;
        return 1;
    }
    return 0;
}

static int loading_object(HANDLE process, uint64_t object, uint64_t parent,
                          uint64_t vtable_expected, const char *name_expected) {
    uint64_t vtable = 0, actual_parent = 0;
    DWORD error = 0;
    return safe_address(object, 0x1D8u) &&
           read_at(process, object, &vtable, 8, &error) &&
           vtable == vtable_expected &&
           read_at(process, object + 0xF0u, &actual_parent, 8, &error) &&
           actual_parent == parent &&
           (!name_expected || expected_object_name(process, object, name_expected));
}

/* A text field uses inline UTF-8 below 16 bytes, otherwise a remote pointer.
 * Loading labels are short; longer or unstable text is deliberately UNKNOWN. */
static int read_loading_text(HANDLE process, uint64_t object, wchar_t out[128]) {
    unsigned char field[64], field_again[64];
    char bytes[LOADING_TEXT_BYTES];
    uint64_t pointer;
    unsigned length = 0;
    int converted = 0, direct = 0;
    DWORD error = 0;
    if (!safe_address(object, 0x408u) ||
        !read_at(process, object + 0x3C8u, field, sizeof(field), &error)) return 0;
    while (length < 16u && field[length]) ++length;
    if (length > 0 && length < 16u) {
        memcpy(bytes, field, length + 1u);
        converted = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                        bytes, -1, out, 128);
        direct = converted > 1;
        for (int i = 0; direct && i + 1 < converted; ++i)
            if (out[i] < L' ' || out[i] == 0x7f) direct = 0;
    }
    if (!direct) {
        pointer = load_u64(field);
        if (!safe_address(pointer, LOADING_TEXT_BYTES)) return 0;
        for (length = 0; length + 1u < LOADING_TEXT_BYTES; ++length) {
            if (!read_at(process, pointer + length, &bytes[length], 1, &error)) return 0;
            if (!bytes[length]) break;
        }
        if (length + 1u >= LOADING_TEXT_BYTES) return 0;
        converted = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                        bytes, -1, out, 128);
    }
    if (converted <= 1 ||
        !read_at(process, object + 0x3C8u, field_again,
                 sizeof(field_again), &error) ||
        memcmp(field, field_again, sizeof(field)) != 0) return 0;
    for (int i = 0; i + 1 < converted; ++i)
        if (out[i] < L' ' || out[i] == 0x7f) return 0;
    return 1;
}

static int loading_branch_discover(HANDLE process, uint64_t base,
                                   const GuiPanelCandidate *panel,
                                   LoadingBranch *branch) {
    uint64_t panel_children[256], panel_again[256], rows[256], rows_again[256];
    uint64_t children[256], children_again[256], preloading = 0;
    uint32_t panel_count = 0, panel_count_again = 0;
    uint32_t row_count = 0, row_count_again = 0;
    uint32_t child_count = 0, child_count_again = 0;
    unsigned found = 0, loading_found = 0, ready_found = 0;
    wchar_t loading_again[128];
    DWORD error = 0;
    if (!panel || !panel->panel || !branch ||
        !loading_object(process, panel->panel, panel->layer,
                        base + UBER_WIDGET_VTABLE_RVA, "mainmenu_panel") ||
        !read_child_list(process, panel->panel, panel_children, &panel_count)) return 0;
    memset(branch, 0, sizeof(*branch));
    branch->panel = *panel;
    for (unsigned i = 0; i < panel_count; ++i) {
        uint64_t node = panel_children[i], parent = 0;
        unsigned duplicates = 0;
        for (unsigned j = 0; j < panel_count; ++j)
            if (panel_children[j] == node) ++duplicates;
        if (duplicates != 1u || !safe_address(node, 0x1D8u) ||
            !read_at(process, node + 0xF0u, &parent, 8, &error) ||
            parent != panel->panel) return 0;
        if (expected_object_name(process, node, "preloading_widget")) {
            if (++found != 1u ||
                !loading_object(process, node, panel->panel,
                                base + UBER_WIDGET_VTABLE_RVA, "preloading_widget")) return 0;
            preloading = node;
        }
    }
    if (found != 1u || !read_child_list(process, preloading, rows, &row_count) ||
        row_count != 2u ||
        !loading_object(process, rows[0], preloading,
                        base + LOADING_HBOX_VTABLE_RVA, NULL) ||
        !loading_object(process, rows[1], preloading,
                        base + LOADING_VBOX_VTABLE_RVA, NULL)) return 0;
    branch->objects[0] = preloading;
    branch->objects[1] = rows[0];
    branch->objects[3] = rows[1];
    for (unsigned r = 0; r < 2u; ++r) {
        uint64_t row = rows[r];
        const char *expected = r == 0 ? "loading_ingame_resources" :
                                        "transition_ready_to_commit";
        unsigned *matches = r == 0 ? &loading_found : &ready_found;
        if (!read_child_list(process, row, children, &child_count) ||
            child_count != (r == 0 ? 2u : 1u)) return 0;
        for (unsigned i = 0; i < child_count; ++i) {
            uint64_t child = children[i], parent = 0;
            unsigned duplicates = 0;
            for (unsigned j = 0; j < child_count; ++j)
                if (children[j] == child) ++duplicates;
            if (duplicates != 1u || !safe_address(child, 0x1D8u) ||
                !read_at(process, child + 0xF0u, &parent, 8, &error) ||
                parent != row) return 0;
            if (expected_object_name(process, child, expected)) {
                if (++*matches != 1u ||
                    !loading_object(process, child, row,
                                    base + TEXT_VTABLE_RVA, expected)) return 0;
                branch->objects[r == 0 ? 2u : 4u] = child;
            }
        }
        if (!read_child_list(process, row, children_again, &child_count_again) ||
            child_count_again != child_count ||
            memcmp(children, children_again, (size_t)child_count * 8u) != 0) return 0;
    }
    if (loading_found != 1u || ready_found != 1u ||
        !read_child_list(process, preloading, rows_again, &row_count_again) ||
        row_count_again != row_count ||
        memcmp(rows, rows_again, (size_t)row_count * 8u) != 0 ||
        !read_child_list(process, panel->panel, panel_again, &panel_count_again) ||
        panel_count_again != panel_count ||
        memcmp(panel_children, panel_again, (size_t)panel_count * 8u) != 0 ||
        !read_loading_text(process, branch->objects[2], branch->loading_label) ||
        !read_loading_text(process, branch->objects[2], loading_again) ||
        wcscmp(branch->loading_label, loading_again) != 0) return 0;
    for (unsigned i = 0; i < LOADING_OBJECT_COUNT; ++i) {
        uint32_t state = 0, state_again = 0;
        if (!read_at(process, branch->objects[i] + 0xD8u, &state, 4, &error) ||
            !read_at(process, branch->objects[i] + 0xD8u, &state_again, 4, &error) ||
            (state & 0xFFFF0000u) != (state_again & 0xFFFF0000u)) return 0;
        branch->high_state[i] = state & 0xFFFF0000u;
    }
    return 1;
}

static int read_loading_fields(HANDLE process, const LoadingBranch *branch,
                               LoadingFields *fields) {
    LoadingFields again;
    DWORD error = 0;
    memset(fields, 0, sizeof(*fields));
    memset(&again, 0, sizeof(again));
    for (unsigned pass = 0; pass < 2u; ++pass) {
        LoadingFields *target = pass ? &again : fields;
        for (unsigned i = 0; i < LOADING_OBJECT_COUNT; ++i) {
            uint64_t node = branch->objects[i];
            if (!read_at(process, node + 0xCCu, target->raw[i],
                         sizeof(target->raw[i]), &error) ||
                !read_at(process, node + (i == 0 ? 0x110u : 0x114u),
                         &target->alpha[i], 4, &error)) return 0;
        }
    }
    return memcmp(fields, &again, sizeof(*fields)) == 0;
}

static LoadingPhase classify_loading(const LoadingBranch *branch,
                                     const LoadingFields *fields,
                                     int ready_text_present) {
    static const uint16_t active[LOADING_OBJECT_COUNT] =
        {0x4020u, 0x4020u, 0x4020u, 0x4038u, 0x4028u};
    static const uint16_t ready[LOADING_OBJECT_COUNT] =
        {0x4020u, 0x4038u, 0x4028u, 0x4020u, 0x4020u};
    static const uint16_t absent[LOADING_OBJECT_COUNT] =
        {0x4038u, 0x4038u, 0x4028u, 0x4028u, 0x4028u};
    int is_active = 1, is_ready = 1, is_absent = 1;
    for (unsigned i = 0; i < LOADING_OBJECT_COUNT; ++i) {
        uint32_t state = fields->raw[i][3];
        uint16_t low = (uint16_t)state;
        if ((state & 0xFFFF0000u) != branch->high_state[i]) return LOADING_UNKNOWN;
        if (low != active[i] || fields->alpha[i] != 0x3F800000u) is_active = 0;
        if (low != ready[i] || fields->alpha[i] != 0x3F800000u) is_ready = 0;
        if (low != absent[i] || fields->alpha[i] != 0u) is_absent = 0;
    }
    if (is_active) return LOADING_ACTIVE;
    if (is_ready && ready_text_present) return LOADING_READY;
    return is_absent ? LOADING_ABSENT : LOADING_UNKNOWN;
}

static const char *loading_phase_name(LoadingPhase phase) {
    switch (phase) {
        case LOADING_ACTIVE: return "ACTIVE";
        case LOADING_READY: return "READY";
        case LOADING_ABSENT: return "ABSENT";
        default: return "UNKNOWN";
    }
}

static void log_loading(FILE *report, const SYSTEMTIME *utc, uint64_t elapsed,
                        const LoadingBranch *branch, const LoadingFields *fields,
                        int fields_valid, LoadingPhase phase, const char *reason) {
    if (!report || !utc) return;
    fprintf(report, "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ\t%llu\t%u\t0x%llX\t%s\t%s\t%d",
            utc->wYear, utc->wMonth, utc->wDay, utc->wHour, utc->wMinute,
            utc->wSecond, utc->wMilliseconds, (unsigned long long)elapsed,
            branch ? branch->panel.slot : 999u,
            (unsigned long long)(branch ? branch->panel.panel : 0),
            loading_phase_name(phase), reason, fields_valid);
    for (unsigned i = 0; i < LOADING_OBJECT_COUNT; ++i) {
        fprintf(report, "\t0x%llX", (unsigned long long)(branch ? branch->objects[i] : 0));
        for (unsigned j = 0; j < LOADING_FIELD_COUNT; ++j)
            fprintf(report, "\t%08X", fields ? fields->raw[i][j] : 0u);
        fprintf(report, "\t%08X", fields ? fields->alpha[i] : 0u);
    }
    fputc('\n', report);
}

static int loading_same_identity(const LoadingBranch *left,
                                 const LoadingBranch *right) {
    if (left->panel.root != right->panel.root ||
        left->panel.layer != right->panel.layer ||
        left->panel.panel != right->panel.panel ||
        left->panel.slot != right->panel.slot ||
        wcscmp(left->loading_label, right->loading_label) != 0) return 0;
    for (unsigned i = 0; i < LOADING_OBJECT_COUNT; ++i)
        if (left->objects[i] != right->objects[i] ||
            left->high_state[i] != right->high_state[i]) return 0;
    return 1;
}

static LoadingPhase sample_loading_phase(HANDLE process, uint64_t base,
                                         const GuiRootCandidate *roots,
                                         unsigned root_count,
                                         const GuiPanelCandidate *panel,
                                         LoadingBranch *saved,
                                         LoadingFields *fields,
                                         int *fields_valid,
                                         const char **reason) {
    LoadingBranch current, after;
    GuiPanelCandidate panel_after;
    wchar_t ready_first[128], ready_second[128];
    int ready_text_present = 0;
    LoadingPhase phase;
    memset(fields, 0, sizeof(*fields));
    *fields_valid = 0;
    *reason = "panel_unknown";
    if (!panel || !panel->panel) return LOADING_UNKNOWN;
    if (!loading_branch_discover(process, base, panel, &current)) {
        *reason = "five_object_branch_unknown";
        return LOADING_UNKNOWN;
    }
    if (!saved->panel.panel) *saved = current;
    else if (!loading_same_identity(saved, &current)) {
        *reason = "branch_identity_changed";
        return LOADING_UNKNOWN;
    }
    if (!read_loading_fields(process, saved, fields)) {
        *reason = "raw_fields_unstable_or_unreadable";
        return LOADING_UNKNOWN;
    }
    *fields_valid = 1;
    if (classify_loading(saved, fields, 0) == LOADING_UNKNOWN &&
        read_loading_text(process, saved->objects[4], ready_first) &&
        read_loading_text(process, saved->objects[4], ready_second) &&
        wcscmp(ready_first, ready_second) == 0) ready_text_present = 1;
    if (!loading_branch_discover(process, base, panel, &after) ||
        !loading_same_identity(saved, &after) ||
        !sample_gui_paths(process, base, NULL, NULL, 0,
                          roots, root_count, &panel_after) ||
        panel_after.panel != panel->panel || panel_after.layer != panel->layer ||
        panel_after.root != panel->root || panel_after.slot != panel->slot) {
        *reason = "branch_or_panel_changed_after_fields";
        return LOADING_UNKNOWN;
    }
    phase = classify_loading(saved, fields, ready_text_present);
    *reason = phase == LOADING_UNKNOWN ? "exact_pattern_or_ready_text_unknown" :
              "exact_structural_pattern_only";
    return phase;
}

static int verify_process_identity(HANDLE process, uint64_t expected_creation) {
    FILETIME created, exited, kernel_time, user_time;
    /* GetProcessTimes keeps reporting creation time after process exit. */
    return WaitForSingleObject(process, 0) == WAIT_TIMEOUT &&
           GetProcessTimes(process, &created, &exited, &kernel_time, &user_time) &&
           filetime_number(created) == expected_creation;
}

static int get_main_module(DWORD pid, const wchar_t *image_path,
                           uint64_t *base, DWORD *size) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    MODULEENTRY32W entry;
    int found = 0;
    if (snapshot == INVALID_HANDLE_VALUE) {
        fprintf(stderr, "MODULE_SNAPSHOT_FAILED error=%lu\n", GetLastError());
        return 0;
    }
    memset(&entry, 0, sizeof(entry));
    entry.dwSize = sizeof(entry);
    if (Module32FirstW(snapshot, &entry)) {
        do {
            /* Toolhelp's first module is the main executable. A separately
             * queried process image path was already hash-checked above. */
            if (_wcsicmp(entry.szModule, L"eu5.exe") == 0) {
                *base = (uint64_t)(uintptr_t)entry.modBaseAddr;
                *size = entry.modBaseSize;
                found = 1;
                if (_wcsicmp(entry.szExePath, image_path) != 0)
                    fprintf(stderr, "MODULE_PATH_VARIANT\n");
                break;
            }
        } while (Module32NextW(snapshot, &entry));
    } else fprintf(stderr, "MODULE_FIRST_FAILED error=%lu\n", GetLastError());
    if (!found) fprintf(stderr, "MODULE_EU5_NOT_FOUND last_error=%lu\n", GetLastError());
    CloseHandle(snapshot);
    return found;
}

static int selftest_rejects_exited_process(void) {
    wchar_t executable[MAX_PATH], command[MAX_PATH + 32u];
    STARTUPINFOW startup;
    PROCESS_INFORMATION child;
    FILETIME created, exited, kernel_time, user_time;
    DWORD length = GetModuleFileNameW(NULL, executable, MAX_PATH);
    int okay = 0;
    if (!length || length >= MAX_PATH ||
        swprintf(command, MAX_PATH + 32u, L"\"%ls\" --self-test-exit", executable) < 0)
        return 0;
    memset(&startup, 0, sizeof(startup));
    memset(&child, 0, sizeof(child));
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    if (!CreateProcessW(executable, command, NULL, NULL, FALSE,
                        CREATE_NO_WINDOW, NULL, NULL, &startup, &child)) return 0;
    if (WaitForSingleObject(child.hProcess, 5000u) == WAIT_OBJECT_0 &&
        GetProcessTimes(child.hProcess, &created, &exited, &kernel_time, &user_time))
        okay = !verify_process_identity(child.hProcess, filetime_number(created));
    CloseHandle(child.hThread);
    CloseHandle(child.hProcess);
    return okay;
}

static void selftest_set_loading_state(unsigned char *objects[LOADING_OBJECT_COUNT],
                                       const uint16_t lows[LOADING_OBJECT_COUNT],
                                       uint32_t alpha) {
    for (unsigned i = 0; i < LOADING_OBJECT_COUNT; ++i) {
        uint32_t state = 0xA5000000u | lows[i];
        memcpy(objects[i] + 0xD8u, &state, 4);
        memcpy(objects[i] + (i == 0 ? 0x110u : 0x114u), &alpha, 4);
    }
}

static int selftest_loading_branch(HANDLE process, uint64_t base,
                                   const GuiRootCandidate *root,
                                   unsigned char *gui_panel) {
    static const char long_loading_label[] = "Loading resources";
    static const uint16_t active[LOADING_OBJECT_COUNT] =
        {0x4020u, 0x4020u, 0x4020u, 0x4038u, 0x4028u};
    static const uint16_t ready[LOADING_OBJECT_COUNT] =
        {0x4020u, 0x4038u, 0x4028u, 0x4020u, 0x4020u};
    static const uint16_t absent[LOADING_OBJECT_COUNT] =
        {0x4038u, 0x4038u, 0x4028u, 0x4028u, 0x4028u};
    unsigned char *objects[LOADING_OBJECT_COUNT] = {0};
    unsigned char *progress = NULL;
    unsigned char *indirect_ready_name = NULL;
    uint64_t *arrays[4] = {0};
    GuiPanelCandidate panel;
    LoadingBranch saved = {0};
    LoadingFields fields;
    LoadingPhase phase;
    const char *reason;
    uint64_t pointer;
    int valid, okay = 0;
    for (unsigned i = 0; i < LOADING_OBJECT_COUNT; ++i)
        objects[i] = (unsigned char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY,
                                                i == 2u || i == 4u ? 0x500u : 0x200u);
    progress = (unsigned char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 0x200u);
    arrays[0] = (uint64_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 8u);
    arrays[1] = (uint64_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 16u);
    arrays[2] = (uint64_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 16u);
    arrays[3] = (uint64_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 8u);
    for (unsigned i = 0; i < LOADING_OBJECT_COUNT; ++i)
        if (!objects[i]) goto done;
    if (!progress || !arrays[0] || !arrays[1] || !arrays[2] || !arrays[3]) goto done;
    pointer = (uint64_t)(uintptr_t)arrays[0];
    memcpy(gui_panel + 0xF8u, &pointer, 8);
    *(uint32_t *)(void *)(gui_panel + 0x104u) = 1;
    arrays[0][0] = (uint64_t)(uintptr_t)objects[0];
    pointer = (uint64_t)(uintptr_t)gui_panel;
    memcpy(objects[0] + 0xF0u, &pointer, 8);
    memcpy(objects[0] + 0x198u, "preloading_widget", 18);
    pointer = base + UBER_WIDGET_VTABLE_RVA;
    memcpy(objects[0], &pointer, 8);
    pointer = (uint64_t)(uintptr_t)arrays[1];
    memcpy(objects[0] + 0xF8u, &pointer, 8);
    *(uint32_t *)(void *)(objects[0] + 0x104u) = 2;
    arrays[1][0] = (uint64_t)(uintptr_t)objects[1];
    arrays[1][1] = (uint64_t)(uintptr_t)objects[3];
    for (unsigned i = 1; i < LOADING_OBJECT_COUNT; i += 2u) {
        pointer = (uint64_t)(uintptr_t)objects[0];
        memcpy(objects[i] + 0xF0u, &pointer, 8);
        pointer = base + (i == 1u ? LOADING_HBOX_VTABLE_RVA : LOADING_VBOX_VTABLE_RVA);
        memcpy(objects[i], &pointer, 8);
    }
    pointer = (uint64_t)(uintptr_t)arrays[2];
    memcpy(objects[1] + 0xF8u, &pointer, 8);
    *(uint32_t *)(void *)(objects[1] + 0x104u) = 2;
    arrays[2][0] = (uint64_t)(uintptr_t)objects[2];
    arrays[2][1] = (uint64_t)(uintptr_t)progress;
    pointer = (uint64_t)(uintptr_t)arrays[3];
    memcpy(objects[3] + 0xF8u, &pointer, 8);
    *(uint32_t *)(void *)(objects[3] + 0x104u) = 1;
    arrays[3][0] = (uint64_t)(uintptr_t)objects[4];
    for (unsigned i = 2; i < LOADING_OBJECT_COUNT; i += 2u) {
        pointer = (uint64_t)(uintptr_t)objects[i == 2u ? 1u : 3u];
        memcpy(objects[i] + 0xF0u, &pointer, 8);
        pointer = base + TEXT_VTABLE_RVA;
        memcpy(objects[i], &pointer, 8);
    }
    pointer = (uint64_t)(uintptr_t)objects[1];
    memcpy(progress + 0xF0u, &pointer, 8);
    memcpy(objects[2] + 0x198u, "loading_ingame_resources", 25);
    memcpy(objects[4] + 0x198u, "transition_ready_to_commit", 27);
    pointer = (uint64_t)(uintptr_t)long_loading_label;
    memcpy(objects[2] + 0x3C8u, &pointer, 8);
    memcpy(objects[4] + 0x3C8u, "Ready", 6);
    selftest_set_loading_state(objects, active, 0x3F800000u);
    if (!sample_gui_paths(process, base, NULL, NULL, 0, root, 1, &panel) ||
        panel.panel != (uint64_t)(uintptr_t)gui_panel) goto done;
    phase = sample_loading_phase(process, base, root, 1, &panel,
                                 &saved, &fields, &valid, &reason);
    if (phase != LOADING_ACTIVE || !valid) goto done;
    selftest_set_loading_state(objects, ready, 0x3F800000u);
    phase = sample_loading_phase(process, base, root, 1, &panel,
                                 &saved, &fields, &valid, &reason);
    if (phase != LOADING_READY || !valid) goto done;
    memset(objects[4] + 0x3C8u, 0, 64u);
    phase = sample_loading_phase(process, base, root, 1, &panel,
                                 &saved, &fields, &valid, &reason);
    if (phase != LOADING_UNKNOWN) goto done;
    memcpy(objects[4] + 0x3C8u, "Ready", 6);
    selftest_set_loading_state(objects, absent, 0u);
    phase = sample_loading_phase(process, base, root, 1, &panel,
                                 &saved, &fields, &valid, &reason);
    if (phase != LOADING_ABSENT || !valid) goto done;
    pointer = 0xA5014038u;
    memcpy(objects[0] + 0xD8u, &pointer, 4);
    phase = sample_loading_phase(process, base, root, 1, &panel,
                                 &saved, &fields, &valid, &reason);
    if (phase != LOADING_UNKNOWN) goto done;
    /* Reproduce the real PID 45848 pointer 0x...0060: its first two bytes
     * resemble the inline name "`" followed by NUL. */
    indirect_ready_name = (unsigned char *)VirtualAlloc(NULL, 0x1000u,
                                                        MEM_COMMIT | MEM_RESERVE,
                                                        PAGE_READWRITE);
    if (!indirect_ready_name) goto done;
    memcpy(indirect_ready_name + 0x60u, "transition_ready_to_commit",
           sizeof("transition_ready_to_commit"));
    pointer = (uint64_t)(uintptr_t)(indirect_ready_name + 0x60u);
    if ((pointer & 0xFFFFu) != 0x60u) goto done;
    memset(objects[4] + 0x198u, 0, 64u);
    memcpy(objects[4] + 0x198u, &pointer, 8u);
    if (!expected_object_name(process, (uint64_t)(uintptr_t)objects[4],
                              "transition_ready_to_commit")) goto done;
    selftest_set_loading_state(objects, absent, 0u);
    phase = sample_loading_phase(process, base, root, 1, &panel,
                                 &saved, &fields, &valid, &reason);
    if (phase != LOADING_ABSENT || !valid) goto done;
    okay = 1;
done:
    /* The caller owns gui_panel; leave it detached before releasing children. */
    pointer = 0;
    memcpy(gui_panel + 0xF8u, &pointer, 8);
    *(uint32_t *)(void *)(gui_panel + 0x104u) = 0;
    for (unsigned i = 0; i < 4u; ++i)
        if (arrays[i]) HeapFree(GetProcessHeap(), 0, arrays[i]);
    if (indirect_ready_name) VirtualFree(indirect_ready_name, 0, MEM_RELEASE);
    if (progress) HeapFree(GetProcessHeap(), 0, progress);
    for (unsigned i = 0; i < LOADING_OBJECT_COUNT; ++i)
        if (objects[i]) HeapFree(GetProcessHeap(), 0, objects[i]);
    return okay;
}

static int run_selftest(const wchar_t *exe_path) {
    unsigned char *root = NULL, *q = NULL, *state = NULL;
    unsigned char *gui_table = NULL, *gui_context = NULL, *gui_root = NULL;
    unsigned char *gui_layer = NULL, *gui_panel = NULL;
    unsigned char *gui_tools = NULL, *gui_window = NULL;
    uint64_t *root_children = NULL, *layer_children = NULL;
    uint64_t *dialog_children = NULL;
    GuiRootCandidate root_candidate;
    uint64_t *slot = NULL;
    unsigned char fallback[16] = {0};
    char hash[65];
    ProbeSample sample;
    uint64_t pointer;
    HANDLE process = GetCurrentProcess();
    int okay = 0;
    if (!sha256_file(exe_path, hash) || strcmp(hash, EXPECTED_SHA256) != 0) {
        fprintf(stderr, "SELFTEST_HASH_FAILED\n");
        return 2;
    }
    root = (unsigned char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 0x200);
    q = (unsigned char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 0x200);
    state = (unsigned char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 0x200);
    slot = (uint64_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 8);
    if (!root || !q || !state || !slot) goto done;
    *slot = (uint64_t)(uintptr_t)root;
    pointer = (uint64_t)(uintptr_t)q;
    memcpy(root + 0xA8, &pointer, 8);
    pointer = (uint64_t)(uintptr_t)state;
    memcpy(root + 0xB0, &pointer, 8);
    pointer = (uint64_t)(uintptr_t)"MainMenu";
    memcpy(q + 0x108, &pointer, 8);
    pointer = 0x100000008ULL;
    memcpy(q + 0x110, &pointer, 8);
    state[0x161] = 1;
    sample_once(process, (uint64_t)(uintptr_t)slot,
                (uint64_t)(uintptr_t)fallback, 0, &sample);
    if (strcmp(predicate_text(&sample, 1), "TRUE") ||
        strcmp(predicate_text(&sample, 2), "FALSE")) goto done;
    state[0x161] = 2;
    sample_once(process, (uint64_t)(uintptr_t)slot,
                (uint64_t)(uintptr_t)fallback, 0, &sample);
    if (strcmp(predicate_text(&sample, 1), "FALSE") ||
        strcmp(predicate_text(&sample, 2), "TRUE")) goto done;
    pointer = 8;
    memcpy(q + 0x110u, &pointer, 8);
    sample_once(process, (uint64_t)(uintptr_t)slot,
                (uint64_t)(uintptr_t)fallback,
                (uint64_t)(uintptr_t)"MainMenu", &sample);
    if (strcmp(sample.reason, "mainmenu_exact_literal_stable") != 0 ||
        strcmp(predicate_text(&sample, 2), "TRUE")) goto done;
    pointer = 0x1000;
    memcpy(q + 0x108, &pointer, 8);
    sample_once(process, (uint64_t)(uintptr_t)slot,
                (uint64_t)(uintptr_t)fallback, 0, &sample);
    if (strcmp(predicate_text(&sample, 1), "UNKNOWN") ||
        strcmp(predicate_text(&sample, 2), "UNKNOWN")) goto done;
    *slot = 0;
    sample_once(process, (uint64_t)(uintptr_t)slot,
                (uint64_t)(uintptr_t)fallback, 0, &sample);
    if (strcmp(sample.reason, "root_null") != 0) goto done;
    gui_table = (unsigned char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY,
                                            GUI_CONTEXT_COUNT * 16u);
    gui_context = (unsigned char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 0xE0u);
    gui_root = (unsigned char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 0x200u);
    if (!gui_table || !gui_context || !gui_root ||
        (uint64_t)(uintptr_t)gui_table < GUI_CONTEXT_TABLE_RVA) goto done;
    pointer = (uint64_t)(uintptr_t)gui_context;
    memcpy(gui_table, &pointer, 8);
    pointer = (uint64_t)(uintptr_t)gui_root;
    memcpy(gui_context + 0xD8u, &pointer, 8);
    pointer = (uint64_t)(uintptr_t)gui_table - GUI_CONTEXT_TABLE_RVA + WIDGET_VTABLE_RVA;
    memcpy(gui_root, &pointer, 8);
    memcpy(gui_root + 0x198u, "_root_", 7);
    if (sample_gui_table(process,
                         (uint64_t)(uintptr_t)gui_table - GUI_CONTEXT_TABLE_RVA,
                         NULL, NULL, 0, NULL) != 1) goto done;
    gui_layer = (unsigned char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 0x200u);
    gui_panel = (unsigned char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 0x200u);
    gui_tools = (unsigned char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 0x200u);
    gui_window = (unsigned char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 0x200u);
    root_children = (uint64_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 16);
    layer_children = (uint64_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 8);
    dialog_children = (uint64_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 8);
    if (!gui_layer || !gui_panel || !gui_tools || !gui_window ||
        !root_children || !layer_children || !dialog_children) goto done;
    pointer = (uint64_t)(uintptr_t)root_children;
    memcpy(gui_root + 0xF8u, &pointer, 8);
    *(uint32_t *)(void *)(gui_root + 0x104u) = 1;
    *root_children = (uint64_t)(uintptr_t)gui_layer;
    pointer = (uint64_t)(uintptr_t)gui_root;
    memcpy(gui_layer + 0xF0u, &pointer, 8);
    memcpy(gui_layer + 0x198u, "_layer_", 8);
    pointer = (uint64_t)(uintptr_t)layer_children;
    memcpy(gui_layer + 0xF8u, &pointer, 8);
    *(uint32_t *)(void *)(gui_layer + 0x104u) = 1;
    *layer_children = (uint64_t)(uintptr_t)gui_panel;
    pointer = (uint64_t)(uintptr_t)gui_layer;
    memcpy(gui_panel + 0xF0u, &pointer, 8);
    memcpy(gui_panel + 0x198u, "mainmenu_panel", 15);
    pointer = (uint64_t)(uintptr_t)gui_table - GUI_CONTEXT_TABLE_RVA + 0x6315CE8u;
    memcpy(gui_panel, &pointer, 8);
    root_children[1] = (uint64_t)(uintptr_t)gui_tools;
    *(uint32_t *)(void *)(gui_root + 0x104u) = 2;
    pointer = (uint64_t)(uintptr_t)gui_root;
    memcpy(gui_tools + 0xF0u, &pointer, 8);
    memcpy(gui_tools + 0x198u, "_tools_dialog_", 15);
    pointer = (uint64_t)(uintptr_t)gui_table - GUI_CONTEXT_TABLE_RVA + WIDGET_VTABLE_RVA;
    memcpy(gui_tools, &pointer, 8);
    pointer = (uint64_t)(uintptr_t)dialog_children;
    memcpy(gui_tools + 0xF8u, &pointer, 8);
    *(uint32_t *)(void *)(gui_tools + 0x104u) = 1;
    *dialog_children = (uint64_t)(uintptr_t)gui_window;
    pointer = (uint64_t)(uintptr_t)gui_tools;
    memcpy(gui_window + 0xF0u, &pointer, 8);
    pointer = (uint64_t)(uintptr_t)gui_table - GUI_CONTEXT_TABLE_RVA + WINDOW_VTABLE_RVA;
    memcpy(gui_window, &pointer, 8);
    root_candidate.slot = 0;
    root_candidate.context = (uint64_t)(uintptr_t)gui_context;
    root_candidate.root = (uint64_t)(uintptr_t)gui_root;
    if (!sample_gui_paths(process,
                          (uint64_t)(uintptr_t)gui_table - GUI_CONTEXT_TABLE_RVA,
                          NULL, NULL, 0, &root_candidate, 1, NULL)) goto done;
    if (sample_gui_dialogs(process,
                           (uint64_t)(uintptr_t)gui_table - GUI_CONTEXT_TABLE_RVA,
                           NULL, NULL, 0, &root_candidate, 1) != 1) goto done;
    *(uint32_t *)(void *)(gui_tools + 0x104u) = 0;
    if (sample_gui_dialogs(process,
                           (uint64_t)(uintptr_t)gui_table - GUI_CONTEXT_TABLE_RVA,
                           NULL, NULL, 0, &root_candidate, 1) != 0) goto done;
    if (!selftest_loading_branch(process,
                                 (uint64_t)(uintptr_t)gui_table - GUI_CONTEXT_TABLE_RVA,
                                 &root_candidate, gui_panel)) goto done;
    *(uint32_t *)(void *)(gui_tools + 0x104u) = 1;
    pointer = 0;
    memcpy(gui_window + 0xF0u, &pointer, 8);
    if (sample_gui_dialogs(process,
                           (uint64_t)(uintptr_t)gui_table - GUI_CONTEXT_TABLE_RVA,
                           NULL, NULL, 0, &root_candidate, 1) != 0) goto done;
    memcpy(gui_root + 0x198u, "other_", 7);
    if (sample_gui_paths(process,
                         (uint64_t)(uintptr_t)gui_table - GUI_CONTEXT_TABLE_RVA,
                         NULL, NULL, 0, &root_candidate, 1, NULL)) goto done;
    memcpy(gui_root + 0x198u, "_root_", 7);
    pointer = (uint64_t)(uintptr_t)gui_context;
    memcpy(gui_table + 16u, &pointer, 8);
    if (sample_gui_table(process,
                         (uint64_t)(uintptr_t)gui_table - GUI_CONTEXT_TABLE_RVA,
                         NULL, NULL, 0, NULL) != 0) goto done;
    if (!selftest_rejects_exited_process()) goto done;
    okay = 1;
done:
    if (dialog_children) HeapFree(GetProcessHeap(), 0, dialog_children);
    if (layer_children) HeapFree(GetProcessHeap(), 0, layer_children);
    if (root_children) HeapFree(GetProcessHeap(), 0, root_children);
    if (gui_panel) HeapFree(GetProcessHeap(), 0, gui_panel);
    if (gui_window) HeapFree(GetProcessHeap(), 0, gui_window);
    if (gui_tools) HeapFree(GetProcessHeap(), 0, gui_tools);
    if (gui_layer) HeapFree(GetProcessHeap(), 0, gui_layer);
    if (gui_root) HeapFree(GetProcessHeap(), 0, gui_root);
    if (gui_context) HeapFree(GetProcessHeap(), 0, gui_context);
    if (gui_table) HeapFree(GetProcessHeap(), 0, gui_table);
    if (slot) HeapFree(GetProcessHeap(), 0, slot);
    if (state) HeapFree(GetProcessHeap(), 0, state);
    if (q) HeapFree(GetProcessHeap(), 0, q);
    if (root) HeapFree(GetProcessHeap(), 0, root);
    puts(okay ? "SELFTEST_OK hash, predicates, GUI roots/dialogs/loading/reversal, exited process" : "SELFTEST_FAILED");
    return okay ? 0 : 3;
}

int wmain(int argc, wchar_t **argv) {
    uint64_t pid_number, expected_creation, duration_number = MAX_DURATION_MS;
    uint64_t interval_number = 500u;
    DWORD pid, image_chars, module_size = 0;
    HANDLE process;
    wchar_t image_path[32768];
    const wchar_t *base_name;
    WIN32_FILE_ATTRIBUTE_DATA file_data;
    LARGE_INTEGER file_size;
    char hash[65];
    uint64_t base = 0, started;
    char report_path[256], gui_report_path[256], paths_report_path[256];
    char dialogs_report_path[256], loading_report_path[256];
    FILE *report, *gui_report, *paths_report, *dialogs_report, *loading_report;
    unsigned samples = 0;
    uint64_t last_paths_elapsed = UINT64_MAX;
    LoadingBranch saved_loading;
    if (argc == 2 && wcscmp(argv[1], L"--self-test-exit") == 0) return 0;
    if (argc == 3 && wcscmp(argv[1], L"--self-test") == 0)
        return run_selftest(argv[2]);
    if (argc < 3 || argc > 5 ||
        !parse_u64(argv[1], &pid_number) || pid_number == 0 || pid_number > 0xFFFFFFFFu ||
        !parse_u64(argv[2], &expected_creation) || expected_creation == 0 ||
        (argc >= 4 && !parse_u64(argv[3], &duration_number)) ||
        (argc >= 5 && !parse_u64(argv[4], &interval_number)) ||
        duration_number < 1000 || duration_number > MAX_DURATION_MS ||
        interval_number < 100 || interval_number > 1000) {
        fprintf(stderr, "Usage: EU5AccessRootProbe.exe PID CREATION_FILETIME_UTC [DURATION_MS<=180000] [INTERVAL_MS=100..1000]\n");
        return 1;
    }
    pid = (DWORD)pid_number;
    process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ | SYNCHRONIZE,
                          FALSE, pid);
    if (!process) {
        fprintf(stderr, "OPEN_PROCESS_FAILED error=%lu\n", GetLastError());
        return 2;
    }
    if (!verify_process_identity(process, expected_creation)) {
        fprintf(stderr, "PROCESS_CREATION_MISMATCH_OR_EXITED\n");
        CloseHandle(process);
        return 3;
    }
    image_chars = (DWORD)(sizeof(image_path) / sizeof(image_path[0]));
    if (!QueryFullProcessImageNameW(process, 0, image_path, &image_chars)) {
        fprintf(stderr, "PROCESS_PATH_FAILED error=%lu\n", GetLastError());
        CloseHandle(process);
        return 4;
    }
    base_name = wcsrchr(image_path, L'\\');
    base_name = base_name ? base_name + 1 : image_path;
    if (_wcsicmp(base_name, L"eu5.exe") != 0 ||
        !GetFileAttributesExW(image_path, GetFileExInfoStandard, &file_data)) {
        fprintf(stderr, "EXE_IDENTITY_FAILED\n");
        CloseHandle(process);
        return 5;
    }
    file_size.HighPart = (LONG)file_data.nFileSizeHigh;
    file_size.LowPart = file_data.nFileSizeLow;
    if (file_size.QuadPart != EXPECTED_EXE_LENGTH ||
        !sha256_file(image_path, hash) || strcmp(hash, EXPECTED_SHA256) != 0) {
        fprintf(stderr, "EXE_HASH_OR_LENGTH_MISMATCH\n");
        CloseHandle(process);
        return 6;
    }
    if (!verify_process_identity(process, expected_creation)) {
        fprintf(stderr, "PROCESS_EXITED_AFTER_HASH\n");
        CloseHandle(process);
        return 7;
    }
    if (!get_main_module(pid, image_path, &base, &module_size) ||
        module_size < ROOT_SLOT_RVA + 8u || module_size < FALLBACK_RVA + 16u ||
        module_size < GUI_CONTEXT_TABLE_RVA + GUI_CONTEXT_COUNT * 16u) {
        fprintf(stderr, "MODULE_IDENTITY_OR_SIZE_FAILED base=0x%llX size=%lu required=%u\n",
                (unsigned long long)base, (unsigned long)module_size,
                ROOT_SLOT_RVA + 8u);
        CloseHandle(process);
        return 7;
    }
    snprintf(report_path, sizeof(report_path),
             "build/reports/eu5-static-root-%lu-%llu-%llu.tsv",
             (unsigned long)pid, (unsigned long long)expected_creation,
             (unsigned long long)GetTickCount64());
    snprintf(gui_report_path, sizeof(gui_report_path),
             "build/reports/eu5-gui-contexts-%lu-%llu-%llu.tsv",
             (unsigned long)pid, (unsigned long long)expected_creation,
             (unsigned long long)GetTickCount64());
    snprintf(paths_report_path, sizeof(paths_report_path),
             "build/reports/eu5-gui-paths-%lu-%llu-%llu.tsv",
             (unsigned long)pid, (unsigned long long)expected_creation,
             (unsigned long long)GetTickCount64());
    snprintf(dialogs_report_path, sizeof(dialogs_report_path),
             "build/reports/eu5-gui-dialogs-%lu-%llu-%llu.tsv",
             (unsigned long)pid, (unsigned long long)expected_creation,
             (unsigned long long)GetTickCount64());
    snprintf(loading_report_path, sizeof(loading_report_path),
             "build/reports/eu5-gui-loading-%lu-%llu-%llu.tsv",
             (unsigned long)pid, (unsigned long long)expected_creation,
             (unsigned long long)GetTickCount64());
    report = fopen(report_path, "wb");
    gui_report = fopen(gui_report_path, "wb");
    paths_report = fopen(paths_report_path, "wb");
    dialogs_report = fopen(dialogs_report_path, "wb");
    loading_report = fopen(loading_report_path, "wb");
    if (!report || !gui_report || !paths_report || !dialogs_report || !loading_report) {
        fprintf(stderr, "REPORT_OPEN_FAILED\n");
        if (report) fclose(report);
        if (gui_report) fclose(gui_report);
        if (paths_report) fclose(paths_report);
        if (dialogs_report) fclose(dialogs_report);
        if (loading_report) fclose(loading_report);
        CloseHandle(process);
        return 8;
    }
    fprintf(report, "# sha256=%s pid=%lu creation_filetime_utc=%llu module_base=0x%llX module_size=%lu root_slot_rva=0x%X complete_predicate_rva=0x%X preloading_predicate_rva=0x%X duration_ms=%llu interval_ms=%llu\n",
            hash, (unsigned long)pid, (unsigned long long)expected_creation,
            (unsigned long long)base, (unsigned long)module_size, ROOT_SLOT_RVA,
            STATE_COMPLETE_RVA, STATE_PRELOADING_RVA,
            (unsigned long long)duration_number, (unsigned long long)interval_number);
    fputs("utc\telapsed_ms\troot\troot_again\tq\tstate_ptr\tstate_byte\tdescriptor_hex\ttext_ptr\ttext_hex\tbranch\tname\tIsGamePreloading\tIsGamePreloadingComplete\treason\troot_error\tq_error\tdescriptor_error\tstate_error\tstate_byte_error\ttext_error\troot_again_error\n", report);
    fprintf(gui_report, "# sha256=%s pid=%lu creation_filetime_utc=%llu module_base=0x%llX table_rva=0x%X entries=%u\n",
            hash, (unsigned long)pid, (unsigned long long)expected_creation,
            (unsigned long long)base, GUI_CONTEXT_TABLE_RVA, GUI_CONTEXT_COUNT);
    fputs("utc\telapsed_ms\tindex\tentry_hex\tcontext\tflag\troot\tvtable\tparent\tchildren\tchild_count\tname_field_hex\tname\tvtable_match\tstable\tduplicate\treason\n", gui_report);
    fprintf(paths_report, "# sha256=%s pid=%lu creation_filetime_utc=%llu module_base=0x%llX max_depth=2 max_nodes=512 max_children=256\n",
            hash, (unsigned long)pid, (unsigned long long)expected_creation,
            (unsigned long long)base);
    fputs("utc\telapsed_ms\tcontext_slot\tdepth\tchild_index\taddress\tparent\texpected_parent\tvtable\tname_or_summary\trelation\n", paths_report);
    fprintf(dialogs_report,
            "# sha256=%s pid=%lu creation_filetime_utc=%llu module_base=0x%llX table_rva=0x%X max_direct_children=%u structural_only_visibility_unknown\n",
            hash, (unsigned long)pid, (unsigned long long)expected_creation,
            (unsigned long long)base, GUI_CONTEXT_TABLE_RVA, MAX_DIALOG_CHILDREN);
    fputs("utc\telapsed_ms\tcontext_slot\trecord\troot\troot_children\ttools_count_so_far\tdialog\tdialog_children_or_verified_windows\tchild_index\tchild\tparent\tvtable\tname\tstatus\n", dialogs_report);
    fprintf(loading_report,
            "# sha256=%s pid=%lu creation_filetime_utc=%llu module_base=0x%llX objects=preloading,loading_row,loading_text,ready_row,ready_text structural_patterns_only_visibility_unknown\n",
            hash, (unsigned long)pid, (unsigned long long)expected_creation,
            (unsigned long long)base);
    fputs("utc\telapsed_ms\tcontext_slot\tpanel\tphase\treason\traw_valid", loading_report);
    {
        static const char *names[LOADING_OBJECT_COUNT] = {
            "preloading", "loading_row", "loading_text", "ready_row", "ready_text"
        };
        static const char *fields[LOADING_FIELD_COUNT] =
            {"cc", "d0", "d4", "d8", "dc", "e0", "e4"};
        for (unsigned i = 0; i < LOADING_OBJECT_COUNT; ++i) {
            fprintf(loading_report, "\t%s_address", names[i]);
            for (unsigned j = 0; j < LOADING_FIELD_COUNT; ++j)
                fprintf(loading_report, "\t%s_%s", names[i], fields[j]);
            fprintf(loading_report, "\t%s_alpha", names[i]);
        }
        fputc('\n', loading_report);
    }
    memset(&saved_loading, 0, sizeof(saved_loading));
    started = GetTickCount64();
    do {
        SYSTEMTIME utc;
        ProbeSample sample;
        GuiRootCandidate roots[GUI_CONTEXT_COUNT];
        GuiPanelCandidate panel;
        LoadingFields loading_fields;
        LoadingPhase loading_phase;
        const char *loading_reason;
        int panel_valid, fields_valid;
        unsigned root_count;
        char descriptor_hex[33], text_hex[17], state_hex[8];
        uint64_t elapsed = GetTickCount64() - started;
        if (!verify_process_identity(process, expected_creation)) {
            fprintf(report, "# target_exited_or_creation_changed elapsed_ms=%llu\n",
                    (unsigned long long)elapsed);
            break;
        }
        sample_once(process, base + ROOT_SLOT_RVA, base + FALLBACK_RVA,
                    base + MAINMENU_LITERAL_RVA, &sample);
        bytes_hex(sample.descriptor, sizeof(sample.descriptor), descriptor_hex);
        bytes_hex(sample.text, sizeof(sample.text), text_hex);
        if (sample.state_byte_ok) snprintf(state_hex, sizeof(state_hex), "%02X", sample.state_byte);
        else strcpy(state_hex, "UNKNOWN");
        GetSystemTime(&utc);
        fprintf(report,
                "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ\t%llu\t0x%llX\t0x%llX\t0x%llX\t0x%llX\t%s\t%s\t0x%llX\t%s\t%s\t%s\t%s\t%s\t%s\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\n",
                utc.wYear, utc.wMonth, utc.wDay, utc.wHour, utc.wMinute, utc.wSecond,
                utc.wMilliseconds, (unsigned long long)elapsed,
                (unsigned long long)sample.root, (unsigned long long)sample.root_again,
                (unsigned long long)sample.q, (unsigned long long)sample.state,
                state_hex, descriptor_hex, (unsigned long long)sample.text_pointer,
                text_hex, sample.branch, name_text(sample.name),
                predicate_text(&sample, 1), predicate_text(&sample, 2), sample.reason,
                (unsigned long)sample.root_error, (unsigned long)sample.q_error,
                (unsigned long)sample.descriptor_error, (unsigned long)sample.state_error,
                (unsigned long)sample.state_byte_error, (unsigned long)sample.text_error,
                (unsigned long)sample.root_again_error);
        root_count = sample_gui_table(process, base, gui_report, &utc, elapsed, roots);
        sample_gui_dialogs(process, base, dialogs_report, &utc, elapsed, roots, root_count);
        panel_valid = sample_gui_paths(process, base,
                                       last_paths_elapsed == UINT64_MAX ||
                                       elapsed - last_paths_elapsed >= 2000u ?
                                       paths_report : NULL,
                                       &utc, elapsed, roots, root_count, &panel);
        if (last_paths_elapsed == UINT64_MAX || elapsed - last_paths_elapsed >= 2000u) {
            last_paths_elapsed = elapsed;
            fflush(paths_report);
        }
        loading_phase = sample_loading_phase(process, base, roots, root_count,
                                             panel_valid ? &panel : NULL,
                                             &saved_loading, &loading_fields,
                                             &fields_valid, &loading_reason);
        log_loading(loading_report, &utc, elapsed,
                    saved_loading.panel.panel ? &saved_loading : NULL,
                    &loading_fields, fields_valid, loading_phase, loading_reason);
        ++samples;
        fflush(report);
        fflush(gui_report);
        fflush(dialogs_report);
        fflush(loading_report);
        if (elapsed >= duration_number) break;
        Sleep((DWORD)interval_number);
    } while (GetTickCount64() - started < duration_number);
    fclose(report);
    fclose(gui_report);
    fclose(paths_report);
    fclose(dialogs_report);
    fclose(loading_report);
    CloseHandle(process);
    printf("READ_ONLY_PROBE_DONE samples=%u phase_report=%s gui_report=%s paths_report=%s dialogs_report=%s loading_report=%s\n",
           samples, report_path, gui_report_path, paths_report_path,
           dialogs_report_path, loading_report_path);
    return 0;
}

/* Temporary, read-only probe for the main menu's preloading widget.
 * Include after read_exact(), object_name_is(), linked_child(),
 * child_list() and read_text_field(). The caller supplies the panel found
 * by the normal scan; no additional address-space scan is performed here.
 * A separate narrow phase check recognizes only the observed loading banner
 * states. It does not establish general visibility, focus or button state.
 */
#define LOADING_PROBE_UBER_WIDGET_RVA 0x6315CE8u
#define LOADING_PROBE_HBOX_RVA        0x630F7E0u
#define LOADING_PROBE_VBOX_RVA        0x630FE00u
#define LOADING_PROBE_OBJECTS         5u
#define LOADING_PROBE_FIELDS          7u
#define LOADING_PROBE_MAX_LINES       60u
#define LOADING_PROBE_WINDOW_MS       120000ULL
#define LOADING_PROBE_MIN_LOG_MS       500ULL
#define LOADING_STATE_OBJECT_BYTES    0x500u
#define LOADING_STATE_MAX_RECORDS     120u
#define LOADING_STATE_INTERVAL_MS     1000ULL

typedef struct LoadingProbe {
    uintptr_t panel;
    uintptr_t preloading;
    uintptr_t loading_row;
    uintptr_t loading_text;
    uintptr_t ready_row;
    uintptr_t ready_text;
    WCHAR loading_label[128];
    /* The high state bits differed between runs but stayed fixed for each
     * object within a run. Bind them when this exact branch is discovered. */
    uint32_t state_high[LOADING_PROBE_OBJECTS];
} LoadingProbe;

typedef enum LoadingPhase {
    LOADING_PHASE_UNKNOWN,
    LOADING_PHASE_ACTIVE,
    LOADING_PHASE_READY,
    LOADING_PHASE_ABSENT
} LoadingPhase;

typedef struct LoadingPhaseFields {
    uint32_t state[LOADING_PROBE_OBJECTS];
    uint32_t alpha[LOADING_PROBE_OBJECTS];
} LoadingPhaseFields;

typedef struct LoadingProbeLog {
    uintptr_t panel;
    uintptr_t addresses[LOADING_PROBE_OBJECTS];
    uint32_t values[LOADING_PROBE_OBJECTS][LOADING_PROBE_FIELDS];
    ULONGLONG started_at;
    ULONGLONG last_written;
    unsigned lines;
    BOOL have_sample;
    BOOL created_file;
} LoadingProbeLog;

static LoadingProbeLog loading_probe_log;

/* Little-endian, fixed-size diagnostic file. The five snapshots start at the
 * validated GUI object addresses named in LoadingProbe, in that exact order. */
typedef struct LoadingStateHeader {
    char magic[8];                 /* "EU5LDS1\0" */
    uint32_t version;
    uint32_t header_bytes;
    uint32_t record_bytes;
    uint32_t object_count;
    uint32_t object_bytes;
    uint32_t max_records;
    uint32_t pid;
    uint32_t reserved;
} LoadingStateHeader;

typedef struct LoadingStateRecord {
    uint64_t utc_filetime;        /* UTC, 100 ns since 1601-01-01 */
    uint64_t tick_ms;
    uint64_t panel;
    uint64_t addresses[LOADING_PROBE_OBJECTS];
    uint32_t sequence;            /* zero-based within this PID's file */
    uint32_t reserved;
    uint8_t objects[LOADING_PROBE_OBJECTS][LOADING_STATE_OBJECT_BYTES];
} LoadingStateRecord;

_Static_assert(sizeof(LoadingStateHeader) == 40u, "loading state header layout");
_Static_assert(sizeof(LoadingStateRecord) == 6472u, "loading state record layout");

typedef struct LoadingStateLog {
    ULONGLONG started_at;
    ULONGLONG last_attempt;
    unsigned records;
    BOOL created_file;
    BOOL failed;
} LoadingStateLog;

static LoadingStateLog loading_state_log;
static BOOL loading_probe_quick_summary_written;

/* One bounded diagnostic for the first quick pass. A missing panel and a
 * rejected loading branch are different hypotheses; the optional ready text
 * observation is never used to accept or reject the probe. */
static void loading_probe_quick_summary(unsigned named_panels, unsigned attached_panels,
                                        unsigned rejected_branches, unsigned rejected_records,
                                        const LoadingProbe *probe) {
    WCHAR directory[MAX_PATH], path[MAX_PATH], line[384], ready[MAX_TESTER_TEXT];
    const WCHAR *ready_state = L"not_reached";
    const WCHAR bom = 0xFEFF;
    SYSTEMTIME utc;
    DWORD size, written;
    HANDLE file;
    int used;
    if (loading_probe_quick_summary_written) return;
    loading_probe_quick_summary_written = TRUE;
    if (probe && probe->panel) {
        unsigned char field[64] = {0}, empty[64] = {0};
        if (read_exact(probe->ready_text + 0x3C8u, field, sizeof(field)) &&
            memcmp(field, empty, sizeof(field)) == 0) ready_state = L"empty";
        else if (read_text_field(probe->ready_text, ready))
            ready_state = ready[0] ? L"nonempty" : L"empty";
        else ready_state = L"unreadable";
    }
    size = GetEnvironmentVariableW(L"LOCALAPPDATA", directory, MAX_PATH);
    if (!size || size >= MAX_PATH - 64u) return;
    wcscat(directory, L"\\EU5Access");
    if (!CreateDirectoryW(directory, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return;
    used = swprintf(path, MAX_PATH, L"%ls\\loading-discovery-%lu.txt", directory,
                    (unsigned long)GetCurrentProcessId());
    if (used <= 0 || used >= MAX_PATH) return;
    GetSystemTime(&utc);
    used = swprintf(line, sizeof(line) / sizeof(line[0]),
                    L"%04u-%02u-%02uT%02u:%02u:%02u.%03uZ named_panels=%u attached_panels=%u rejected_branches=%u rejected_records=%u probe=%u ready_text=%ls\r\n",
                    (unsigned)utc.wYear, (unsigned)utc.wMonth, (unsigned)utc.wDay,
                    (unsigned)utc.wHour, (unsigned)utc.wMinute, (unsigned)utc.wSecond,
                    (unsigned)utc.wMilliseconds, named_panels, attached_panels,
                    rejected_branches, rejected_records, probe && probe->panel ? 1u : 0u,
                    ready_state);
    if (used <= 0 || used >= (int)(sizeof(line) / sizeof(line[0]))) return;
    file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return;
    if (!WriteFile(file, &bom, sizeof(bom), &written, NULL) || written != sizeof(bom) ||
        !WriteFile(file, line, (DWORD)(used * sizeof(WCHAR)), &written, NULL) ||
        written != (DWORD)(used * sizeof(WCHAR))) {
        CloseHandle(file);
        return;
    }
    CloseHandle(file);
}

static void loading_probe_restart_window(void) {
    loading_probe_log.started_at = 0;
    loading_probe_log.lines = 0;
    loading_probe_log.have_sample = FALSE;
    /* Keep the bounded full trace across tester dismissal: loading may be
     * visible while that dialog is open and disappear before it is spoken. */
}

static BOOL loading_probe_type(uintptr_t address, uintptr_t expected) {
    uintptr_t actual = 0;
    return read_exact(address, &actual, sizeof(actual)) && actual == expected;
}

static BOOL loading_probe_attached(uintptr_t panel) {
    uintptr_t layer = 0, root = 0;
    if (!object_name_is(panel, "mainmenu_panel") ||
        !read_exact(panel + 0xF0u, &layer, sizeof(layer)) ||
        !object_name_is(layer, "_layer_") || !linked_child(layer, panel) ||
        !read_exact(layer + 0xF0u, &root, sizeof(root)) ||
        !object_name_is(root, "_root_") || !linked_child(root, layer)) return FALSE;
    return TRUE;
}

/* The GUI template gives mainmenu_panel one direct preloading_widget child. */
static BOOL loading_probe_discover(uintptr_t panel, LoadingProbe *out) {
    uintptr_t module = (uintptr_t)GetModuleHandleW(NULL);
    uintptr_t children[256], rows[256], row_children[256];
    uintptr_t preloading = 0, loading_text = 0, ready_text = 0;
    uint32_t count = 0, row_count = 0, child_count = 0;
    unsigned i, j, matches = 0, loading_count = 0, ready_count = 0;
    WCHAR first[MAX_TESTER_TEXT], second[MAX_TESTER_TEXT];
    LoadingProbe found;
    if (!out || !module) return FALSE;
    ZeroMemory(out, sizeof(*out));
    ZeroMemory(&found, sizeof(found));
    if (!loading_probe_attached(panel) ||
        !loading_probe_type(panel, module + LOADING_PROBE_UBER_WIDGET_RVA) ||
        !child_list(panel, children, &count)) return FALSE;
    for (i = 0; i < count; ++i) {
        if (!linked_child(panel, children[i])) return FALSE;
        if (object_name_is(children[i], "preloading_widget")) {
            ++matches;
            preloading = children[i];
        }
    }
    if (matches != 1 ||
        !loading_probe_type(preloading, module + LOADING_PROBE_UBER_WIDGET_RVA) ||
        !child_list(preloading, rows, &row_count) || row_count != 2 ||
        !linked_child(preloading, rows[0]) || !linked_child(preloading, rows[1]) ||
        !loading_probe_type(rows[0], module + LOADING_PROBE_HBOX_RVA) ||
        !loading_probe_type(rows[1], module + LOADING_PROBE_VBOX_RVA)) return FALSE;
    found.panel = panel;
    found.preloading = preloading;
    found.loading_row = rows[0];
    found.ready_row = rows[1];
    for (i = 0; i < row_count; ++i) {
        if (!child_list(rows[i], row_children, &child_count) ||
            child_count != (i == 0 ? 2u : 1u)) return FALSE;
        for (j = 0; j < child_count; ++j) {
            uintptr_t child = row_children[j];
            if (!linked_child(rows[i], child)) return FALSE;
            if (object_name_is(child, "loading_ingame_resources")) {
                if (i != 0 || ++loading_count != 1 ||
                    !loading_probe_type(child, module + TEXT_VTABLE_RVA)) return FALSE;
                loading_text = child;
            } else if (object_name_is(child, "transition_ready_to_commit")) {
                if (i != 1 || ++ready_count != 1 ||
                    !loading_probe_type(child, module + TEXT_VTABLE_RVA)) return FALSE;
                ready_text = child;
            }
        }
    }
    /* The ready label can be populated after the loading branch is attached.
     * Its object identity and parent link are mandatory, but its text is not
     * part of this read-only probe's identity. */
    if (loading_count != 1 || ready_count != 1 ||
        !read_text_field(loading_text, first) || !read_text_field(loading_text, second) ||
        wcscmp(first, second) || !first[0] || wcslen(first) >= 128) return FALSE;
    wcscpy(found.loading_label, first);
    found.loading_text = loading_text;
    found.ready_text = ready_text;
    {
        uintptr_t nodes[LOADING_PROBE_OBJECTS] = {
            found.preloading, found.loading_row, found.loading_text,
            found.ready_row, found.ready_text
        };
        uint32_t first_state[LOADING_PROBE_OBJECTS];
        uint32_t second_state[LOADING_PROBE_OBJECTS];
        for (i = 0; i < LOADING_PROBE_OBJECTS; ++i)
            if (!read_exact(nodes[i] + 0xD8u, &first_state[i], sizeof(first_state[i])))
                return FALSE;
        for (i = 0; i < LOADING_PROBE_OBJECTS; ++i)
            if (!read_exact(nodes[i] + 0xD8u, &second_state[i], sizeof(second_state[i])) ||
                (first_state[i] & 0xFFFF0000u) != (second_state[i] & 0xFFFF0000u))
                return FALSE;
        for (i = 0; i < LOADING_PROBE_OBJECTS; ++i)
            found.state_high[i] = first_state[i] & 0xFFFF0000u;
    }
    *out = found;
    return TRUE;
}

/* Rediscovery is narrow: it walks only the cached panel's immediate rows. */
static BOOL loading_probe_validate(const LoadingProbe *saved) {
    LoadingProbe current;
    return saved && saved->panel &&
        loading_probe_discover(saved->panel, &current) &&
        saved->preloading == current.preloading &&
        saved->loading_row == current.loading_row &&
        saved->loading_text == current.loading_text &&
        saved->ready_row == current.ready_row &&
        saved->ready_text == current.ready_text &&
        wcscmp(saved->loading_label, current.loading_label) == 0;
}

static BOOL loading_probe_phase_fields(const LoadingProbe *probe, LoadingPhaseFields *fields) {
    uintptr_t nodes[LOADING_PROBE_OBJECTS] = {
        probe->preloading, probe->loading_row, probe->loading_text,
        probe->ready_row, probe->ready_text
    };
    unsigned i;
    for (i = 0; i < LOADING_PROBE_OBJECTS; ++i) {
        if (!read_exact(nodes[i] + 0xD8u, &fields->state[i], sizeof(fields->state[i])) ||
            !read_exact(nodes[i] + (i == 0 ? 0x110u : 0x114u),
                        &fields->alpha[i], sizeof(fields->alpha[i]))) return FALSE;
    }
    return TRUE;
}

/* Exact low-state tuples and alpha patterns repeated in the two visually
 * paired runs of this EXE. Any transition, unreadable field, changed high
 * bits, or unrecognized tuple yields UNKNOWN; only ACTIVE may be presented. */
static LoadingPhase loading_probe_phase(const LoadingProbe *probe) {
    static const uint16_t active[LOADING_PROBE_OBJECTS] = {
        0x4020u, 0x4020u, 0x4020u, 0x4038u, 0x4028u
    };
    static const uint16_t ready[LOADING_PROBE_OBJECTS] = {
        0x4020u, 0x4038u, 0x4028u, 0x4020u, 0x4020u
    };
    static const uint16_t absent[LOADING_PROBE_OBJECTS] = {
        0x4038u, 0x4038u, 0x4028u, 0x4028u, 0x4028u
    };
    LoadingPhaseFields first, second;
    BOOL is_active = TRUE, is_ready = TRUE, is_absent = TRUE;
    unsigned i;
    WCHAR ready_first[MAX_TESTER_TEXT], ready_second[MAX_TESTER_TEXT];
    if (!loading_probe_validate(probe) ||
        !loading_probe_phase_fields(probe, &first) ||
        !loading_probe_phase_fields(probe, &second) ||
        memcmp(&first, &second, sizeof(first)) != 0 ||
        !loading_probe_validate(probe)) return LOADING_PHASE_UNKNOWN;
    for (i = 0; i < LOADING_PROBE_OBJECTS; ++i) {
        uint16_t low = (uint16_t)(first.state[i] & 0xFFFFu);
        if ((first.state[i] & 0xFFFF0000u) != probe->state_high[i])
            return LOADING_PHASE_UNKNOWN;
        if (low != active[i] || first.alpha[i] != 0x3F800000u) is_active = FALSE;
        if (low != ready[i] || first.alpha[i] != 0x3F800000u) is_ready = FALSE;
        if (low != absent[i] || first.alpha[i] != 0u) is_absent = FALSE;
    }
    if (is_active) return LOADING_PHASE_ACTIVE;
    if (is_ready) {
        if (!read_text_field(probe->ready_text, ready_first) || !ready_first[0] ||
            !read_text_field(probe->ready_text, ready_second) ||
            wcscmp(ready_first, ready_second) != 0 ||
            !loading_probe_validate(probe)) return LOADING_PHASE_UNKNOWN;
        return LOADING_PHASE_READY;
    }
    return is_absent ? LOADING_PHASE_ABSENT : LOADING_PHASE_UNKNOWN;
}

static BOOL loading_probe_read_fields(const LoadingProbe *probe,
                                      uint32_t values[LOADING_PROBE_OBJECTS][LOADING_PROBE_FIELDS]) {
    uintptr_t nodes[LOADING_PROBE_OBJECTS] = {
        probe->preloading, probe->loading_row, probe->loading_text,
        probe->ready_row, probe->ready_text
    };
    uint32_t repeat[LOADING_PROBE_OBJECTS][LOADING_PROBE_FIELDS];
    unsigned i;
    for (i = 0; i < LOADING_PROBE_OBJECTS; ++i)
        if (!read_exact(nodes[i] + 0xCCu, values[i], sizeof(values[i]))) return FALSE;
    for (i = 0; i < LOADING_PROBE_OBJECTS; ++i)
        if (!read_exact(nodes[i] + 0xCCu, repeat[i], sizeof(repeat[i]))) return FALSE;
    return memcmp(values, repeat, sizeof(repeat)) == 0;
}

static BOOL loading_probe_append(const LoadingProbe *probe,
                                 const uint32_t values[LOADING_PROBE_OBJECTS][LOADING_PROBE_FIELDS],
                                 ULONGLONG tick) {
    static const WCHAR *names[LOADING_PROBE_OBJECTS] = {
        L"preloading", L"loading_row", L"loading_text", L"ready_row", L"ready_text"
    };
    uintptr_t addresses[LOADING_PROBE_OBJECTS] = {
        probe->preloading, probe->loading_row, probe->loading_text,
        probe->ready_row, probe->ready_text
    };
    WCHAR directory[MAX_PATH], path[MAX_PATH], line[1600];
    SYSTEMTIME utc;
    DWORD written = 0, size = GetEnvironmentVariableW(L"LOCALAPPDATA", directory, MAX_PATH);
    HANDLE file;
    unsigned i;
    int used;
    if (!size || size >= MAX_PATH - 64) return FALSE;
    wcscat(directory, L"\\EU5Access");
    if (!CreateDirectoryW(directory, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return FALSE;
    used = swprintf(path, MAX_PATH, L"%ls\\loading-probe-%lu.txt",
                    directory, (unsigned long)GetCurrentProcessId());
    if (used <= 0 || used >= MAX_PATH) return FALSE;
    GetSystemTime(&utc);
    used = swprintf(line, sizeof(line) / sizeof(line[0]),
                    L"%04u-%02u-%02uT%02u:%02u:%02u.%03uZ pid=%lu tick=%llu panel=0x%llX",
                    (unsigned)utc.wYear, (unsigned)utc.wMonth, (unsigned)utc.wDay,
                    (unsigned)utc.wHour, (unsigned)utc.wMinute, (unsigned)utc.wSecond,
                    (unsigned)utc.wMilliseconds, (unsigned long)GetCurrentProcessId(),
                    (unsigned long long)tick, (unsigned long long)probe->panel);
    if (used <= 0 || used >= (int)(sizeof(line) / sizeof(line[0]))) return FALSE;
    for (i = 0; i < LOADING_PROBE_OBJECTS; ++i) {
        int added = swprintf(line + used, sizeof(line) / sizeof(line[0]) - (size_t)used,
            L" %ls@0x%llX CC=%08X D0=%08X D4=%08X D8=%08X DC=%08X E0=%08X E4=%08X",
            names[i], (unsigned long long)addresses[i],
            values[i][0], values[i][1], values[i][2], values[i][3],
            values[i][4], values[i][5], values[i][6]);
        if (added <= 0 || added >= (int)(sizeof(line) / sizeof(line[0]) - (size_t)used)) return FALSE;
        used += added;
    }
    if ((size_t)used + 3 >= sizeof(line) / sizeof(line[0])) return FALSE;
    line[used++] = L'\r';
    line[used++] = L'\n';
    line[used] = 0;
    file = CreateFileW(path, loading_probe_log.created_file ? FILE_APPEND_DATA : GENERIC_WRITE,
                       FILE_SHARE_READ, NULL,
                       loading_probe_log.created_file ? OPEN_EXISTING : CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return FALSE;
    if (!loading_probe_log.created_file) {
        const WCHAR bom = 0xFEFF;
        if (!WriteFile(file, &bom, sizeof(bom), &written, NULL) || written != sizeof(bom)) {
            CloseHandle(file);
            return FALSE;
        }
    }
    if (!WriteFile(file, line, (DWORD)(used * sizeof(WCHAR)), &written, NULL) ||
        written != (DWORD)(used * sizeof(WCHAR))) {
        CloseHandle(file);
        return FALSE;
    }
    CloseHandle(file);
    loading_probe_log.created_file = TRUE;
    return TRUE;
}

/* Best-effort full-state trace for investigating the loading transition.
 * File errors and unreadable snapshots never change probe/navigation state. */
static void loading_state_trace(const LoadingProbe *probe, ULONGLONG now) {
    LoadingStateHeader header;
    LoadingStateRecord record;
    FILETIME utc;
    WCHAR directory[MAX_PATH], path[MAX_PATH];
    DWORD written = 0, length;
    HANDLE file;
    unsigned i;
    if (loading_state_log.failed ||
        loading_state_log.records >= LOADING_STATE_MAX_RECORDS) return;
    if (!loading_state_log.started_at) loading_state_log.started_at = now;
    if (now - loading_state_log.started_at > LOADING_PROBE_WINDOW_MS ||
        (loading_state_log.last_attempt &&
         now - loading_state_log.last_attempt < LOADING_STATE_INTERVAL_MS)) return;
    /* Limit even failed 0x500-byte reads to one attempt per second. */
    loading_state_log.last_attempt = now;

    ZeroMemory(&record, sizeof(record));
    record.panel = (uint64_t)probe->panel;
    record.addresses[0] = (uint64_t)probe->preloading;
    record.addresses[1] = (uint64_t)probe->loading_row;
    record.addresses[2] = (uint64_t)probe->loading_text;
    record.addresses[3] = (uint64_t)probe->ready_row;
    record.addresses[4] = (uint64_t)probe->ready_text;
    for (i = 0; i < LOADING_PROBE_OBJECTS; ++i)
        if (!read_exact((uintptr_t)record.addresses[i], record.objects[i],
                        LOADING_STATE_OBJECT_BYTES)) return;
    if (!loading_probe_validate(probe)) return;

    GetSystemTimeAsFileTime(&utc);
    record.utc_filetime = ((uint64_t)utc.dwHighDateTime << 32) |
                          (uint64_t)utc.dwLowDateTime;
    record.tick_ms = (uint64_t)now;
    record.sequence = loading_state_log.records;

    length = GetEnvironmentVariableW(L"LOCALAPPDATA", directory, MAX_PATH);
    if (!length || length >= MAX_PATH - 64u) { loading_state_log.failed = TRUE; return; }
    wcscat(directory, L"\\EU5Access");
    if (!CreateDirectoryW(directory, NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS) {
        loading_state_log.failed = TRUE;
        return;
    }
    {
        int used = swprintf(path, MAX_PATH, L"%ls\\loading-state-%lu.bin", directory,
                            (unsigned long)GetCurrentProcessId());
        if (used <= 0 || used >= MAX_PATH) {
            loading_state_log.failed = TRUE;
            return;
        }
    }
    file = CreateFileW(path,
                       loading_state_log.created_file ? FILE_APPEND_DATA : GENERIC_WRITE,
                       FILE_SHARE_READ, NULL,
                       loading_state_log.created_file ? OPEN_EXISTING : CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) { loading_state_log.failed = TRUE; return; }
    if (!loading_state_log.created_file) {
        ZeroMemory(&header, sizeof(header));
        memcpy(header.magic, "EU5LDS1", 7);
        header.version = 1;
        header.header_bytes = (uint32_t)sizeof(header);
        header.record_bytes = (uint32_t)sizeof(record);
        header.object_count = LOADING_PROBE_OBJECTS;
        header.object_bytes = LOADING_STATE_OBJECT_BYTES;
        header.max_records = LOADING_STATE_MAX_RECORDS;
        header.pid = (uint32_t)GetCurrentProcessId();
        if (!WriteFile(file, &header, sizeof(header), &written, NULL) ||
            written != sizeof(header)) {
            CloseHandle(file);
            loading_state_log.failed = TRUE;
            return;
        }
    }
    if (!WriteFile(file, &record, sizeof(record), &written, NULL) ||
        written != sizeof(record)) {
        CloseHandle(file);
        loading_state_log.failed = TRUE;
        return;
    }
    CloseHandle(file);
    loading_state_log.created_file = TRUE;
    ++loading_state_log.records;
}

/* Call on the worker thread while a cached panel is available. The first
 * stable sample and then only changed fields are written. At most 60 lines
 * are produced during the first two minutes; no status log is touched. */
static BOOL loading_probe_record(const LoadingProbe *probe) {
    uint32_t values[LOADING_PROBE_OBJECTS][LOADING_PROBE_FIELDS];
    uintptr_t addresses[LOADING_PROBE_OBJECTS];
    ULONGLONG now = GetTickCount64();
    BOOL changed;
    if (!loading_probe_validate(probe) ||
        !loading_probe_read_fields(probe, values) ||
        !loading_probe_validate(probe)) return FALSE;
    loading_state_trace(probe, now);
    addresses[0] = probe->preloading;
    addresses[1] = probe->loading_row;
    addresses[2] = probe->loading_text;
    addresses[3] = probe->ready_row;
    addresses[4] = probe->ready_text;
    if (!loading_probe_log.started_at) loading_probe_log.started_at = now;
    if (now - loading_probe_log.started_at > LOADING_PROBE_WINDOW_MS ||
        loading_probe_log.lines >= LOADING_PROBE_MAX_LINES) return TRUE;
    changed = !loading_probe_log.have_sample || loading_probe_log.panel != probe->panel ||
        memcmp(loading_probe_log.addresses, addresses, sizeof(addresses)) != 0 ||
        memcmp(loading_probe_log.values, values, sizeof(values)) != 0;
    if (!changed) return TRUE;
    if (loading_probe_log.have_sample &&
        now - loading_probe_log.last_written < LOADING_PROBE_MIN_LOG_MS) return TRUE;
    if (!loading_probe_append(probe, values, now)) {
        /* An optional log failure must not discard a validated panel or
         * interrupt the menu list. Retry only after a window restart. */
        loading_probe_log.lines = LOADING_PROBE_MAX_LINES;
        return TRUE;
    }
    loading_probe_log.panel = probe->panel;
    memcpy(loading_probe_log.addresses, addresses, sizeof(addresses));
    memcpy(loading_probe_log.values, values, sizeof(values));
    loading_probe_log.have_sample = TRUE;
    loading_probe_log.last_written = now;
    ++loading_probe_log.lines;
    return TRUE;
}

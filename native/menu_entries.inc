/* Presentation of already validated main-menu values.
 * Include after Menu and MENU_COUNT. No GUI reads or keyboard activation here.
 */
#if MENU_COUNT != 10u
#error Menu entry IDs require the ten-button menu layout.
#endif

enum {
    MENU_ENTRY_VERSION_ID = 10,
    MENU_ENTRY_CHECKSUM_ID = 11,
    MENU_ENTRY_LOADING_ID = 12,
    MENU_ENTRY_ACCOUNT_STATUS_ID = 13,
    MENU_ENTRY_CREATE_ACCOUNT_ID = 14,
    MENU_ENTRY_LOGIN_ID = 15,
    MENU_ENTRY_SOCIAL_PROFILE_ID = 16,
    MENU_ENTRY_LOGOUT_ID = 17,
    MENU_ENTRY_MODS_ID = 18,
    MENU_ENTRY_CAPACITY = 19,
    MENU_ENTRY_MISSING_VERSION = 1,
    MENU_ENTRY_MISSING_CHECKSUM = 2
};

typedef struct MenuEntries {
    unsigned ids[MENU_ENTRY_CAPACITY];
    unsigned count;
    unsigned missing_info;
} MenuEntries;

/* Unverified information is omitted, while confirmed buttons remain usable.
 * loading_present must come from a separate, current state check: the GUI text
 * can remain attached and nonempty after the loading indicator disappears.
 */
static BOOL menu_entries_build(const Menu *menu, BOOL version_valid,
                               BOOL checksum_valid, BOOL loading_present,
                               unsigned account_state,
                               MenuEntries *out) {
    unsigned seen = 0, i;
    if (!out) return FALSE;
    ZeroMemory(out, sizeof(*out));
    if (!menu || !menu->count || menu->count > MENU_COUNT || account_state > 2) return FALSE;
    if (loading_present) out->ids[out->count++] = MENU_ENTRY_LOADING_ID;
    for (i = 0; i < menu->count; ++i) {
        unsigned id = menu->order[i];
        if (id >= MENU_COUNT || (seen & (1u << id))) {
            ZeroMemory(out, sizeof(*out));
            return FALSE;
        }
        seen |= 1u << id;
        out->ids[out->count++] = id;
    }
    if (account_state) {
        out->ids[out->count++] = MENU_ENTRY_ACCOUNT_STATUS_ID;
        out->ids[out->count++] = account_state == 1 ? MENU_ENTRY_CREATE_ACCOUNT_ID : MENU_ENTRY_SOCIAL_PROFILE_ID;
        out->ids[out->count++] = account_state == 1 ? MENU_ENTRY_LOGIN_ID : MENU_ENTRY_LOGOUT_ID;
    }
    if (version_valid) out->ids[out->count++] = MENU_ENTRY_VERSION_ID;
    else out->missing_info |= MENU_ENTRY_MISSING_VERSION;
    if (checksum_valid) out->ids[out->count++] = MENU_ENTRY_CHECKSUM_ID;
    else out->missing_info |= MENU_ENTRY_MISSING_CHECKSUM;
    return TRUE;
}

static int menu_entries_index_of(const MenuEntries *entries, int stable_id) {
    unsigned i;
    if (!entries || stable_id < 0 || entries->count > MENU_ENTRY_CAPACITY) return -1;
    for (i = 0; i < entries->count; ++i)
        if (entries->ids[i] == (unsigned)stable_id) return (int)i;
    return -1;
}

/* Optional icon button is inserted after the ordinary ten buttons. Existing
 * stable IDs and the final version/checksum positions are preserved. */
static BOOL menu_entries_add_mods(MenuEntries *entries) {
    unsigned index=0;
    if(!entries || !entries->count || entries->count>=MENU_ENTRY_CAPACITY ||
       menu_entries_index_of(entries,MENU_ENTRY_MODS_ID)>=0) return FALSE;
    while(index<entries->count && (entries->ids[index]<MENU_COUNT ||
          entries->ids[index]==MENU_ENTRY_LOADING_ID)) ++index;
    memmove(entries->ids+index+1,entries->ids+index,(entries->count-index)*sizeof(entries->ids[0]));
    entries->ids[index]=MENU_ENTRY_MODS_ID;++entries->count;return TRUE;
}

/* Preserve the selected object when loading enters or leaves the list.
 * If that object vanished, keep the nearest position; a vanished loading item
 * at index zero therefore moves to the first confirmed button.
 */
static int menu_entries_reconcile(const MenuEntries *entries, int previous_id,
                                  int previous_index) {
    int found;
    if (!entries || !entries->count || entries->count > MENU_ENTRY_CAPACITY) return -1;
    found = menu_entries_index_of(entries, previous_id);
    if (found >= 0) return found;
    if (previous_index < 0) return 0;
    if (previous_index >= (int)entries->count) return (int)entries->count - 1;
    return previous_index;
}

static BOOL menu_entries_same(const MenuEntries *first, const MenuEntries *second) {
    if (!first || !second || first->count != second->count ||
        first->missing_info != second->missing_info ||
        first->count > MENU_ENTRY_CAPACITY) return FALSE;
    return memcmp(first->ids, second->ids, first->count * sizeof(first->ids[0])) == 0;
}

/* The type belongs to the entry, not to the whole list. In particular,
 * version/checksum are own copy buttons; loading remains informational.
 */
static BOOL menu_entries_format_mode(const MenuEntries *entries, unsigned index,
                                WCHAR labels[MENU_COUNT][64],
                                const WCHAR account[MENU_ACCOUNT_LABEL_COUNT][64],
                                const WCHAR *version, const WCHAR *checksum,
                                const WCHAR *loading, BOOL opening,
                                BOOL resumed, int edge_direction,
                                WCHAR *out, size_t out_count, BOOL readonly) {
    const WCHAR *value, *prefix, *kind, *detail, *edge;
    const WCHAR *resume = resumed ? L"Nawigacja EU5 wznowiona. " : L"";
    const WCHAR *hint = !opening ? L"" : readonly ?
        L" Strzałki góra i dół czytają menu. Home: początek, End: koniec. Aktywacja czeka na zakończenie Zastosuj." :
        L" Strzałki góra i dół zmieniają wybór. Home: początek, End: koniec. Enter aktywuje przycisk po sprawdzeniu stanu.";
    const WCHAR *missing = L"";
    const WCHAR *punctuation;
    WCHAR intro[256] = L"";
    size_t length;
    unsigned id;
    int written;
    if (!entries || !labels || !out || !out_count ||
        !entries->count || entries->count > MENU_ENTRY_CAPACITY ||
        index >= entries->count) return FALSE;
    out[0] = L'\0';
    id = entries->ids[index];
    if (id < MENU_COUNT) {
        value = labels[id]; prefix = L""; kind = L"Przycisk";
        detail = L" Widoczność i aktywność nieustalone.";
    } else if (id == MENU_ENTRY_VERSION_ID) {
        value = version; prefix = L"Wersja gry: "; kind = L"Przycisk"; detail = L" Enter kopiuje wersję do schowka.";
    } else if (id == MENU_ENTRY_CHECKSUM_ID) {
        value = checksum; prefix = L"Suma kontrolna: "; kind = L"Przycisk"; detail = L" Enter kopiuje sumę kontrolną do schowka.";
    } else if (id == MENU_ENTRY_LOADING_ID) {
        value = loading; prefix = L""; kind = L"Komunikat"; detail = L"";
    } else if (id == MENU_ENTRY_MODS_ID) {
        value = L"Mody i DLC"; prefix = L""; kind = L"Przycisk";
        detail = L" Enter otwiera panel.";
    } else if (id == MENU_ENTRY_ACCOUNT_STATUS_ID) {
        if (!account) return FALSE;
        value = account[0]; prefix = L"Konto: "; kind = L"Informacja";
        detail = L" Widoczność nieustalona.";
    } else if (id == MENU_ENTRY_CREATE_ACCOUNT_ID || id == MENU_ENTRY_LOGIN_ID ||
               id == MENU_ENTRY_SOCIAL_PROFILE_ID || id == MENU_ENTRY_LOGOUT_ID) {
        if (!account) return FALSE;
        value = account[id == MENU_ENTRY_CREATE_ACCOUNT_ID || id == MENU_ENTRY_SOCIAL_PROFILE_ID ? 1 : 2];
        prefix = L""; kind = L"Przycisk";
        detail = L" Widoczność i aktywność nieustalone.";
    } else return FALSE;
    if (readonly && !wcscmp(kind,L"Przycisk"))
        detail=L" Aktywacja chwilowo niedostępna podczas Zastosuj.";
    if (!value || !value[0]) return FALSE;
    length = wcslen(value);
    punctuation = value[length - 1] == L'.' || value[length - 1] == L'!' ||
                  value[length - 1] == L'?' ? L"" : L".";
    edge = edge_direction < 0 ? L"Początek listy. " :
           edge_direction > 0 ? L"Koniec listy. " : L"";
    if (opening) {
        if (entries->missing_info == (MENU_ENTRY_MISSING_VERSION | MENU_ENTRY_MISSING_CHECKSUM))
            missing = L" Nie potwierdzono wersji gry ani sumy kontrolnej.";
        else if (entries->missing_info & MENU_ENTRY_MISSING_VERSION)
            missing = L" Nie potwierdzono wersji gry.";
        else if (entries->missing_info & MENU_ENTRY_MISSING_CHECKSUM)
            missing = L" Nie potwierdzono sumy kontrolnej.";
        written = swprintf(intro, sizeof(intro) / sizeof(intro[0]),
                           readonly ? L"Menu przejściowe. Oczekuję na zakończenie Zastosuj. Lista %u elementów.%ls " :
                                      L"Lista %u elementów menu z pamięci EU5.%ls ",
                           entries->count, missing);
        if (written < 0 || (size_t)written >= sizeof(intro) / sizeof(intro[0])) return FALSE;
    }
    written = swprintf(out, out_count, L"%ls%ls%ls%ls%ls%ls %ls, %u z %u.%ls%ls",
                       resume, intro, edge, prefix, value, punctuation, kind,
                       index + 1, entries->count, detail, hint);
    if (written < 0 || (size_t)written >= out_count) {
        out[0] = L'\0';
        return FALSE;
    }
    return TRUE;
}
/* Ordinary menus retain their existing activation/copy instructions. */
static inline BOOL menu_entries_format(const MenuEntries *entries, unsigned index,
                                WCHAR labels[MENU_COUNT][64],
                                const WCHAR account[MENU_ACCOUNT_LABEL_COUNT][64],
                                const WCHAR *version, const WCHAR *checksum,
                                const WCHAR *loading, BOOL opening,
                                BOOL resumed, int edge_direction,
                                WCHAR *out, size_t out_count) {
    return menu_entries_format_mode(entries,index,labels,account,version,checksum,
        loading,opening,resumed,edge_direction,out,out_count,FALSE);
}

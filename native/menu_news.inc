/* Read-only, structural identification of the three marketing/news slots.
 * Both recorded 2026-09-27 menu trees contain this path. The game binds
 * each slot's visibility to MarketingSlot.HasContent and draws its text into
 * a changing image. Neither the path nor the image-button object proves a
 * slot is currently visible, populated, enabled, or safe to activate.
 */
#define MENU_NEWS_COUNT 3u
#define MENU_NEWS_FLOW_VTABLE_RVA 0x6582930u

typedef struct MenuNews {
    uintptr_t panel, wrapper, flow;
    uintptr_t slot[MENU_NEWS_COUNT];
    uintptr_t image_text[MENU_NEWS_COUNT];
    uintptr_t carousel[MENU_NEWS_COUNT];
    uintptr_t current_button[MENU_NEWS_COUNT];
    uintptr_t next_button[MENU_NEWS_COUNT];
} MenuNews;

static BOOL menu_news_child(uintptr_t parent, unsigned one_based,
                            unsigned exact_count, uintptr_t *out) {
    uintptr_t children[256], actual_parent = 0;
    uint32_t count = 0;
    if (!out || !one_based || !child_list(parent, children, &count) ||
        count != exact_count || count < one_based ||
        children[one_based - 1] < 0x10000u ||
        !read_exact(children[one_based - 1] + 0xF0u,
                    &actual_parent, sizeof(actual_parent)) ||
        actual_parent != parent ||
        !linked_child(parent, children[one_based - 1])) return FALSE;
    *out = children[one_based - 1];
    return TRUE;
}

/* A successful result certifies identity and intact ancestry only.
 * Callers must not convert it into a current-visibility or content claim. */
static BOOL menu_news_resolve(uintptr_t panel, MenuNews *out) {
    static const char *const slot_names[MENU_NEWS_COUNT] = {
        "newsfeed_slot_main", "newsfeed_slot_secondary_1",
        "newsfeed_slot_secondary_2"
    };
    uintptr_t module = (uintptr_t)GetModuleHandleW(NULL);
    Candidate record;
    MenuNews current;
    unsigned i;
    if (!out || !module ||
        !read_candidate(panel, module + UBER_WIDGET_VTABLE_RVA, &record) ||
        !object_name_is(panel, "mainmenu_panel") ||
        !object_name_is(record.parent, "_layer_") ||
        !linked_child(record.parent, panel)) return FALSE;
    ZeroMemory(&current, sizeof(current));
    current.panel = panel;
    if (!menu_news_child(panel, 5, 6, &current.wrapper) ||
        !read_candidate(current.wrapper, module + UBER_WIDGET_VTABLE_RVA,
                        &record) ||
        !menu_news_child(current.wrapper, 1, 1, &current.flow) ||
        !read_candidate(current.flow,
                        module + MENU_NEWS_FLOW_VTABLE_RVA, &record)) return FALSE;
    for (i = 0; i < MENU_NEWS_COUNT; ++i) {
        if (!menu_news_child(current.flow, i + 1u, MENU_NEWS_COUNT,
                             &current.slot[i]) ||
            !read_candidate(current.slot[i], module + BUTTON_VTABLE_RVA,
                            &record) ||
            !object_name_is(current.slot[i], slot_names[i]) ||
            !menu_news_child(current.slot[i], 1, 2,
                             &current.image_text[i]) ||
            !read_candidate(current.image_text[i],
                            module + TEXT_VTABLE_RVA, &record) ||
            !menu_news_child(current.slot[i], 2, 2,
                             &current.carousel[i]) ||
            !read_candidate(current.carousel[i],
                            module + UBER_WIDGET_VTABLE_RVA, &record) ||
            !menu_news_child(current.carousel[i], 1, 2,
                             &current.current_button[i]) ||
            !read_candidate(current.current_button[i],
                            module + BUTTON_VTABLE_RVA, &record) ||
            !object_name_is(current.current_button[i],
                            "newsfeed_slot_main_button") ||
            !menu_news_child(current.carousel[i], 2, 2,
                             &current.next_button[i]) ||
            !read_candidate(current.next_button[i],
                            module + BUTTON_VTABLE_RVA, &record) ||
            !object_name_is(current.next_button[i],
                            "newsfeed_slot_main_button_next") ||
            current.slot[i] == current.carousel[i] ||
            current.current_button[i] == current.next_button[i]) return FALSE;
    }
    if (current.slot[0] == current.slot[1] ||
        current.slot[0] == current.slot[2] ||
        current.slot[1] == current.slot[2]) return FALSE;
    *out = current;
    return TRUE;
}

static BOOL menu_news_discover(uintptr_t panel, MenuNews *out) {
    return menu_news_resolve(panel, out);
}

/* Re-resolve before use; addresses from a previous menu must never be trusted.
 * This remains a structural check, not a visibility or texture read. */
static BOOL menu_news_read(const MenuNews *saved) {
    MenuNews current;
    return saved && saved->panel &&
           menu_news_resolve(saved->panel, &current) &&
           memcmp(&current, saved, sizeof(current)) == 0;
}

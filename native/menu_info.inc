/* Read-only version/checksum pair shown by the main-menu version_label.
 * Include after Link and read_chain in eu5access_inprocess.c.
 *
 * MenuInfo info;
 * if (menu_info_discover(verified_mainmenu_panel, &info) &&
 *     menu_info_read(&info, version, checksum)) { ... }
 *
 * The panel is obtained from the existing menu identity, never from a text
 * search alone. Discovery walks only its attached subtree once. Subsequent
 * reads touch the cached, reciprocal links and four textboxes. The output
 * strings have capacity 64 WCHAR each. Values come from live GUI text, not
 * from the EXE version resource or a hardcoded checksum.
 */

#define MENU_INFO_MAX_NODES 512u
#define MENU_INFO_LAYOUT_LINKS 11u

typedef struct MenuInfo {
    uintptr_t panel;
    Link chain[32];
    unsigned depth;
    Link layout[MENU_INFO_LAYOUT_LINKS];
} MenuInfo;

/* The layout is defined by loading_screen.gui's StringPairList.GetRows:
 * one HBox, left/right VBox columns, two HBox rows in each, one textbox per
 * row. Two independent 2026-09-27 main-menu snapshots show this exact shape.
 */
enum {
    MI_GRID,
    MI_LEFT_COLUMN, MI_RIGHT_COLUMN,
    MI_LEFT_ROW_0, MI_LEFT_ROW_1,
    MI_RIGHT_ROW_0, MI_RIGHT_ROW_1,
    MI_LEFT_TEXT_0, MI_LEFT_TEXT_1,
    MI_RIGHT_TEXT_0, MI_RIGHT_TEXT_1
};

static BOOL menu_info_link(uintptr_t address, uintptr_t parent, Link *link) {
    if (address < 0x10000u || parent < 0x10000u ||
        !read_exact(address, &link->vtable, 8) ||
        !read_exact(address + 0xF0u, &link->parent, 8) ||
        !link->vtable || link->parent != parent ||
        !linked_child(parent, address)) return FALSE;
    link->address = address;
    return TRUE;
}

static BOOL menu_info_layout(uintptr_t version_label,
                             Link links[MENU_INFO_LAYOUT_LINKS]) {
    uintptr_t children[256], node[MENU_INFO_LAYOUT_LINKS];
    uintptr_t version_children[256];
    uint32_t count;
    unsigned side, row, i;
    uintptr_t module = (uintptr_t)GetModuleHandleW(NULL);
    if (!child_list(version_label, version_children, &count) || count != 1)
        return FALSE;
    node[MI_GRID] = version_children[0];
    if (!child_list(node[MI_GRID], children, &count) || count != 2)
        return FALSE;
    node[MI_LEFT_COLUMN] = children[0];
    node[MI_RIGHT_COLUMN] = children[1];
    for (side = 0; side < 2; ++side) {
        uintptr_t column = node[side ? MI_RIGHT_COLUMN : MI_LEFT_COLUMN];
        if (!child_list(column, children, &count) || count != 2)
            return FALSE;
        node[(side ? MI_RIGHT_ROW_0 : MI_LEFT_ROW_0)] = children[0];
        node[(side ? MI_RIGHT_ROW_1 : MI_LEFT_ROW_1)] = children[1];
        for (row = 0; row < 2; ++row) {
            uintptr_t row_address = node[(side ? MI_RIGHT_ROW_0 : MI_LEFT_ROW_0) + row];
            uintptr_t text_vtable;
            if (!child_list(row_address, children, &count) || count != 3)
                return FALSE;
            for (i = 0; i < 3; ++i) {
                if (!read_exact(children[i], &text_vtable, 8) ||
                    (text_vtable == module + TEXT_VTABLE_RVA) !=
                        (i == (side ? 2u : 1u))) return FALSE;
            }
            node[(side ? MI_RIGHT_TEXT_0 : MI_LEFT_TEXT_0) + row] =
                children[side ? 2 : 1];
        }
    }
    if (!menu_info_link(node[MI_GRID], version_label, &links[MI_GRID]) ||
        !menu_info_link(node[MI_LEFT_COLUMN], node[MI_GRID], &links[MI_LEFT_COLUMN]) ||
        !menu_info_link(node[MI_RIGHT_COLUMN], node[MI_GRID], &links[MI_RIGHT_COLUMN]))
        return FALSE;
    for (side = 0; side < 2; ++side) {
        unsigned column_index = side ? MI_RIGHT_COLUMN : MI_LEFT_COLUMN;
        unsigned row_index = side ? MI_RIGHT_ROW_0 : MI_LEFT_ROW_0;
        unsigned text_index = side ? MI_RIGHT_TEXT_0 : MI_LEFT_TEXT_0;
        for (row = 0; row < 2; ++row) {
            if (!menu_info_link(node[row_index + row], node[column_index],
                                &links[row_index + row]) ||
                !menu_info_link(node[text_index + row], node[row_index + row],
                                &links[text_index + row]) ||
                links[text_index + row].vtable != module + TEXT_VTABLE_RVA)
                return FALSE;
        }
    }
    return TRUE;
}

static BOOL menu_info_stable_text(uintptr_t address, WCHAR out[64]) {
    WCHAR first[MAX_TESTER_TEXT], second[MAX_TESTER_TEXT];
    size_t length, i;
    BOOL content = FALSE;
    if (!read_text_field(address, first) || !read_text_field(address, second) ||
        wcscmp(first, second)) return FALSE;
    length = wcslen(first);
    if (!length || length >= 64) return FALSE;
    for (i = 0; i < length; ++i) {
        if (first[i] < L' ' || first[i] == 0x7f) return FALSE;
        if (first[i] != L' ') content = TRUE;
    }
    if (!content) return FALSE;
    wcscpy(out, first);
    return TRUE;
}

static BOOL menu_info_read(const MenuInfo *info,
                           WCHAR version[64], WCHAR checksum[64]) {
    Link chain[32], layout[MENU_INFO_LAYOUT_LINKS];
    unsigned depth;
    WCHAR labels[2][64], values[2][64];
    if (!info || !info->panel || !info->depth || info->depth > 32 ||
        !read_chain(info->chain[0].address, chain, &depth) ||
        depth != info->depth ||
        memcmp(chain, info->chain, depth * sizeof(Link)) ||
        chain[depth - 1].address != info->panel ||
        !menu_info_layout(info->chain[0].address, layout) ||
        memcmp(layout, info->layout, sizeof(layout)) ||
        !menu_info_stable_text(layout[MI_LEFT_TEXT_0].address, labels[0]) ||
        !menu_info_stable_text(layout[MI_LEFT_TEXT_1].address, labels[1]) ||
        wcscmp(labels[0], L"Europa Universalis V") ||
        wcscmp(labels[1], L"Suma kontrolna") ||
        !menu_info_stable_text(layout[MI_RIGHT_TEXT_0].address, values[0]) ||
        !menu_info_stable_text(layout[MI_RIGHT_TEXT_1].address, values[1]) ||
        !menu_info_layout(info->chain[0].address, layout) ||
        memcmp(layout, info->layout, sizeof(layout)) ||
        !read_chain(info->chain[0].address, chain, &depth) ||
        depth != info->depth ||
        memcmp(chain, info->chain, depth * sizeof(Link))) return FALSE;
    wcscpy(version, values[0]);
    wcscpy(checksum, values[1]);
    return TRUE;
}

static BOOL menu_info_discover(uintptr_t panel, MenuInfo *out) {
    typedef struct QueueItem { uintptr_t address, parent; } QueueItem;
    QueueItem queue[MENU_INFO_MAX_NODES];
    uintptr_t children[256], found = 0, layer = 0, root = 0;
    uintptr_t version;
    uint32_t count;
    unsigned head = 0, tail = 0, i, depth;
    MenuInfo candidate;
    WCHAR ignored_version[64], ignored_checksum[64];
    if (!out || !object_name_is(panel, "mainmenu_panel") ||
        !read_exact(panel + 0xF0u, &layer, 8) ||
        !object_name_is(layer, "_layer_") ||
        !linked_child(layer, panel) ||
        !read_exact(layer + 0xF0u, &root, 8) ||
        !object_name_is(root, "_root_") ||
        !linked_child(root, layer)) return FALSE;
    ZeroMemory(&candidate, sizeof(candidate));
    queue[tail++] = (QueueItem){panel, layer};
    while (head < tail) {
        uintptr_t address = queue[head].address, parent = queue[head].parent;
        uintptr_t actual_parent = 0, vtable = 0;
        for (i = 0; i < head; ++i)
            if (queue[i].address == address) return FALSE;
        if (!read_exact(address, &vtable, 8) || !vtable ||
            !read_exact(address + 0xF0u, &actual_parent, 8) ||
            actual_parent != parent || !linked_child(parent, address))
            return FALSE;
        if (object_name_is(address, "version_label")) {
            if (found) return FALSE;
            found = address;
        }
        if (!child_list(address, children, &count) ||
            tail + count > MENU_INFO_MAX_NODES) return FALSE;
        for (i = 0; i < count; ++i)
            queue[tail++] = (QueueItem){children[i], address};
        ++head;
    }
    if (!found || !read_chain(found, candidate.chain, &depth) ||
        candidate.chain[depth - 1].address != panel ||
        !menu_info_layout(found, candidate.layout)) return FALSE;
    candidate.panel = panel;
    candidate.depth = depth;
    version = found;
    if (!object_name_is(version, "version_label") ||
        !menu_info_read(&candidate, ignored_version, ignored_checksum))
        return FALSE;
    *out = candidate;
    return TRUE;
}

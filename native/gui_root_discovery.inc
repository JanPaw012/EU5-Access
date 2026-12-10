/* Bounded alternative to scanning private memory for GUI objects.
 * Include after scan_objects(), where Candidate, Found, LoadingProbe,
 * inspect_object(), child_list() and the vtable RVAs are available.
 *
 * The context table and [context+0xD8] were established from code of the
 * exact hash-pinned EXE. This finds attached objects, not visible controls:
 * callers must still run find_tester()/tool_dialogs_state() or
 * build_menu_from_found()/read_menu() before announcing anything.
 */
#define GUI_ROOT_TABLE_RVA C0DB_GUI_ROOT_TABLE_RVA
#define GUI_ROOT_SLOTS 16u
/* The correlated tester probe initially had one context, then two. A stable
 * one-context startup table can identify the tester. A completed map return
 * may also leave one context, allowed only with fresh typed frontend identity.
 * Enumerate every occupied slot and invalidate that snapshot if a new context
 * appears. Menu labels, window family and dialog state still require proof. */
#define GUI_ROOT_EXPECTED_CONTEXTS 2u
#define GUI_PANEL_NODE_LIMIT 1024u
#define GUI_PANEL_DEPTH_LIMIT 32u

typedef struct GuiTreeNode {
    uintptr_t address, parent;
    unsigned depth;
} GuiTreeNode;

/* Read a stable child list and validate each reciprocal link. A transient
 * mutation, duplicate or oversized list fails the complete narrow snapshot. */
static BOOL gui_tree_children(uintptr_t parent, uintptr_t children[256],
                              uint32_t *count) {
    uintptr_t repeat[256];
    uint32_t again;
    unsigned i, j;
    if (!child_list(parent, children, count)) return FALSE;
    for (i = 0; i < *count; ++i) {
        uintptr_t recorded_parent = 0, vtable = 0;
        if (children[i] < 0x10000u || children[i] > 0x00007FFFFFFFFFFFULL ||
            !read_exact(children[i], &vtable, sizeof(vtable)) || !vtable ||
            !read_exact(children[i] + 0xF0u, &recorded_parent,
                        sizeof(recorded_parent)) || recorded_parent != parent)
            return FALSE;
        for (j = 0; j < i; ++j) if (children[j] == children[i]) return FALSE;
    }
    return child_list(parent, repeat, &again) && again == *count &&
           memcmp(repeat, children, *count * sizeof(uintptr_t)) == 0;
}

/* Only the one confirmed menu panel is walked. Its historical tree has 180
 * nodes; a generous but finite cap rejects unexpected GUI expansion. */
static BOOL gui_panel_snapshot(uintptr_t panel, Found *found) {
    uintptr_t module = (uintptr_t)GetModuleHandleW(NULL);
    GuiTreeNode queue[GUI_PANEL_NODE_LIMIT];
    unsigned head = 0, tail = 1;
    queue[0] = (GuiTreeNode){panel, 0, 0};
    while (head < tail) {
        GuiTreeNode node = queue[head];
        uintptr_t vtable = 0, actual_parent = 0, children[256];
        uint32_t count;
        unsigned i, j;
        if (!read_exact(node.address, &vtable, sizeof(vtable)) ||
            !read_exact(node.address + 0xF0u, &actual_parent,
                        sizeof(actual_parent)) ||
            (node.parent && actual_parent != node.parent) ||
            !gui_tree_children(node.address, children, &count) ||
            tail + count > GUI_PANEL_NODE_LIMIT ||
            (count && node.depth >= GUI_PANEL_DEPTH_LIMIT)) return FALSE;
        if (vtable == module + BUTTON_VTABLE_RVA ||
            vtable == module + TEXT_VTABLE_RVA ||
            vtable == module + WINDOW_VTABLE_RVA ||
            vtable == module + WIDGET_VTABLE_RVA)
            inspect_object(node.address, vtable, found,
                           module + BUTTON_VTABLE_RVA,
                           module + TEXT_VTABLE_RVA,
                           module + WINDOW_VTABLE_RVA,
                           module + WIDGET_VTABLE_RVA);
        for (i = 0; i < count; ++i) {
            for (j = 0; j < tail; ++j)
                if (queue[j].address == children[i]) return FALSE;
            queue[tail++] = (GuiTreeNode){children[i], node.address,
                                          node.depth + 1};
        }
        ++head;
    }
    return TRUE;
}

/* A root's direct windows_layer contains the exact settings and achievements
 * windows used by read_menu. Other window descendants are intentionally not
 * inferred to be visible. */
static BOOL gui_windows_snapshot(uintptr_t layer, Found *found) {
    uintptr_t module = (uintptr_t)GetModuleHandleW(NULL);
    uintptr_t children[256];
    uint32_t count;
    unsigned i;
    if (!gui_tree_children(layer, children, &count)) return FALSE;
    for (i = 0; i < count; ++i) {
        uintptr_t vtable = 0;
        if (!read_exact(children[i], &vtable, sizeof(vtable))) return FALSE;
        if (vtable == module + WINDOW_VTABLE_RVA)
            inspect_object(children[i], vtable, found,
                           module + BUTTON_VTABLE_RVA,
                           module + TEXT_VTABLE_RVA,
                           module + WINDOW_VTABLE_RVA,
                           module + WIDGET_VTABLE_RVA);
    }
    return TRUE;
}

/* Slot byte+8 is occupancy, not visibility. Ghidra/instructions31D0CD0,
 *31A09C0 and85CC40: an unoccupied slot may retain its old pointer. Never
 * dereference it. Keep strict flags/padding and compare the complete table. */
static BOOL gui_root_slot_context(const unsigned char entry[16],uintptr_t *context) {
    *context=0;
    if(entry[8]>1u)return FALSE;
    for(unsigned i=9;i<16u;++i)if(entry[i])return FALSE;
    if(!entry[8])return TRUE;
    memcpy(context,entry,sizeof(*context));
    return *context>=0x10000u && *context<=0x00007FFFFFFFFFFFULL;
}

/* All occupied slots must be stable, unique, exact _root_ widgets, with one
 * known tool-dialog sibling each. Unoccupied pointers are ignored. This avoids
 * treating a partial root enumeration as proof that other dialogs are closed.
 * If the table is not ready or anything changes, the caller falls back to the
 * existing global scan. No heap address survives a process restart. */
static BOOL discover_gui_from_roots_at_policy(uintptr_t table_address,
                                            uintptr_t module, Found *out,
                                            LoadingProbe *probe,
                                            BOOL dialogs_only,BOOL single_frontend) {
    unsigned char table[GUI_ROOT_SLOTS * 16u], again[sizeof(table)];
    uintptr_t seen_contexts[GUI_ROOT_SLOTS], seen_roots[GUI_ROOT_SLOTS];
    Found found;
    unsigned roots = 0, index;
    if (!out || !module || !table_address ||
        !read_exact(table_address, table, sizeof(table))) return FALSE;
    ZeroMemory(&found, sizeof(found));
    for (index = 0; index < GUI_ROOT_SLOTS; ++index) {
        const unsigned char *entry = table + index * 16u;
        uintptr_t context = 0, root = 0, vtable = 0, parent = 0;
        uintptr_t root_children[256], root_children_again[256];
        uint32_t count, count_again;
        unsigned i, j, tools = 0;
        if(!gui_root_slot_context(entry,&context))return FALSE;
        if(!context)continue;
        if (context < 0x10000u || context > 0x00007FFFFFFFFFFFULL ||
            !read_exact(context + 0xD8u, &root, sizeof(root)) ||
            root < 0x10000u || root > 0x00007FFFFFFFFFFFULL ||
            !read_exact(root, &vtable, sizeof(vtable)) ||
            vtable != module + WIDGET_VTABLE_RVA ||
            !read_exact(root + 0xF0u, &parent, sizeof(parent)) || parent ||
            !object_name_is(root, "_root_") ||
            !gui_tree_children(root, root_children, &count)) return FALSE;
        for (i = 0; i < roots; ++i)
            if (seen_contexts[i] == context || seen_roots[i] == root)
                return FALSE;
        seen_contexts[roots] = context;
        seen_roots[roots++] = root;
        for (i = 0; i < count; ++i) {
            uintptr_t child = root_children[i], child_vtable = 0;
            if (!read_exact(child, &child_vtable, sizeof(child_vtable))) return FALSE;
            if (object_name_is(child, "_tools_dialog_")) {
                if (child_vtable != module + WIDGET_VTABLE_RVA ||
                    found.tool_dialog_count >= MAX_TOOL_DIALOGS) return FALSE;
                inspect_object(child, child_vtable, &found,
                               module + BUTTON_VTABLE_RVA,
                               module + TEXT_VTABLE_RVA,
                               module + WINDOW_VTABLE_RVA,
                               module + WIDGET_VTABLE_RVA);
                ++tools;
            } else if (!dialogs_only && object_name_is(child, "_layer_")) {
                uintptr_t layer_children[256];
                uint32_t layer_count;
                if (!gui_tree_children(child, layer_children, &layer_count))
                    return FALSE;
                for (j = 0; j < layer_count; ++j) {
                    uintptr_t panel = layer_children[j], panel_vtable = 0;
                    Candidate candidate;
                    if (!object_name_is(panel, "mainmenu_panel")) continue;
                    if (found.panels ||
                        !read_exact(panel, &panel_vtable, sizeof(panel_vtable)) ||
                        panel_vtable != module + UBER_WIDGET_VTABLE_RVA ||
                        !read_candidate(panel, panel_vtable, &candidate) ||
                        candidate.parent != child ||
                        !gui_panel_snapshot(panel, &found)) return FALSE;
                    found.panel = candidate;
                    found.panels = 1;
                }
            } else if (!dialogs_only && object_name_is(child, "windows_layer")) {
                if (!gui_windows_snapshot(child, &found)) return FALSE;
            }
        }
        if (tools != 1u) return FALSE;
        if (!read_exact(context + 0xD8u, &parent, sizeof(parent)) ||
            parent != root ||
            !gui_tree_children(root, root_children_again, &count_again) ||
            count_again != count ||
            memcmp(root_children, root_children_again,
                   count * sizeof(uintptr_t))) return FALSE;
    }
    if ((!dialogs_only && roots != GUI_ROOT_EXPECTED_CONTEXTS && !(single_frontend && roots==1u)) ||
        (dialogs_only && (!roots || roots > GUI_ROOT_EXPECTED_CONTEXTS)) ||
        found.tool_dialog_count != roots || found.panels > 1u ||
        found.textbox_candidate_count > MAX_TEXT_CANDIDATES ||
        !read_exact(table_address, again, sizeof(again)) ||
        memcmp(table, again, sizeof(table))) return FALSE;
    *out = found;
    if (probe && !probe->panel && found.panels == 1u) {
        LoadingProbe candidate;
        if (loading_probe_discover(found.panel.address, &candidate))
            *probe = candidate;
    }
    return TRUE;
}

static BOOL discover_gui_from_roots_at_mode(uintptr_t table_address,uintptr_t module,Found *out,
                                            LoadingProbe *probe,BOOL dialogs_only) {
    return discover_gui_from_roots_at_policy(table_address,module,out,probe,dialogs_only,FALSE);
}

static BOOL discover_gui_from_roots_at(uintptr_t table_address,
                                       uintptr_t module, Found *out,
                                       LoadingProbe *probe) {
    return discover_gui_from_roots_at_mode(table_address, module, out,
                                            probe, FALSE);
}

/* Tester detection must not wait for a changing menu/news subtree. The exact
 * tester body is still verified by find_tester() after this root snapshot. */
static BOOL discover_gui_dialogs_from_roots(Found *out) {
    uintptr_t module = (uintptr_t)GetModuleHandleW(NULL);
    return module && discover_gui_from_roots_at_mode(module + GUI_ROOT_TABLE_RVA,
                                                     module, out, NULL, TRUE);
}

static BOOL discover_gui_from_roots(Found *out, LoadingProbe *probe) {
    uintptr_t module = (uintptr_t)GetModuleHandleW(NULL);
    /* A completed map return can leave only one context. The full typed
     * frontend identity is independent of root count, not a relaxed startup
     * heuristic. All slots, attachment/dialog/label/window guards remain. */
    BOOL single=ng_frontend_identity();
    return module && (single ? discover_gui_from_roots_at_policy(module+GUI_ROOT_TABLE_RVA,module,out,probe,FALSE,TRUE) :
        discover_gui_from_roots_at(module+GUI_ROOT_TABLE_RVA,module,out,probe)) &&
        (out->tool_dialog_count!=1u || (single && ng_frontend_identity()));
}

/* Cheap identity guard for a snapshot obtained by discover_gui_from_roots().
 * The table may gain/replace a context after discovery. Call this before
 * announcing tester/menu and when the dialog or menu context changes; the
 * existing state/label checks remain necessary. */
static BOOL gui_roots_match_found_at(uintptr_t table_address,
                                     const Found *found) {
    unsigned char table[GUI_ROOT_SLOTS * 16u], repeat[sizeof(table)];
    uintptr_t seen_contexts[GUI_ROOT_EXPECTED_CONTEXTS],seen_roots[GUI_ROOT_EXPECTED_CONTEXTS];
    unsigned seen = 0, index;
    if (!found || !found->tool_dialog_count ||
        found->tool_dialog_count > GUI_ROOT_EXPECTED_CONTEXTS ||
        !read_exact(table_address, table, sizeof(table))) return FALSE;
    for (index = 0; index < GUI_ROOT_SLOTS; ++index) {
        const unsigned char *entry = table + index * 16u;
        uintptr_t context = 0, root = 0;
        unsigned i, matches = 0;
        if(!gui_root_slot_context(entry,&context))return FALSE;
        if(!context)continue;
        if(seen>=GUI_ROOT_EXPECTED_CONTEXTS)return FALSE;
        if (!read_exact(context + 0xD8u, &root, sizeof(root))) return FALSE;
        for(i=0;i<seen;++i)if(seen_contexts[i]==context || seen_roots[i]==root)return FALSE;
        for (i = 0; i < found->tool_dialog_count; ++i)
            if (found->tool_dialogs[i].parent == root) ++matches;
        if (matches != 1u) return FALSE;
        seen_contexts[seen]=context;seen_roots[seen]=root;
        ++seen;
    }
    return seen == found->tool_dialog_count &&
           read_exact(table_address, repeat, sizeof(repeat)) &&
           memcmp(table, repeat, sizeof(table)) == 0;
}

static BOOL gui_roots_match_found(const Found *found) {
    uintptr_t module = (uintptr_t)GetModuleHandleW(NULL);
    return module && gui_roots_match_found_at(module + GUI_ROOT_TABLE_RVA,
                                              found);
}

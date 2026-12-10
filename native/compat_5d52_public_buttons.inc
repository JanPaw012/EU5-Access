/* Bounded metadata adapter for the public button family. Scope admission and
 * comparison belong to the caller. It never reads caption payloads itself. */
#include "public_button_scan.h"

typedef struct R52PublicScope {
    uintptr_t base, context;
} R52PublicScope;

static bool r52_public_node(void *opaque, uintptr_t address, PublicButtonNode *out) {
    const R52PublicScope *scope = opaque;
    uintptr_t vt = 0, owner = 0;
    if (!read_exact(address, &vt, sizeof(vt)) ||
        !read_exact(address + DB67_WIDGET_CONTEXT_OFFSET, &owner, sizeof(owner)) || owner != scope->context ||
        !read_exact(address + DB67_WIDGET_PARENT_OFFSET, &out->parent, sizeof(out->parent))) return false;
    if (vt == scope->base + DB67_VT_BUTTON_RVA) out->kind = PUBLIC_BUTTON_CONTROL;
    else if (vt == scope->base + DB67_VT_TEXT_RVA) out->kind = PUBLIC_BUTTON_TEXT;
    else if (vt == scope->base + DB67_VT_WINDOW_RVA || vt == scope->base + DB67_VT_UBER_WIDGET_RVA ||
             vt == scope->base + DB67_VT_VBOX_RVA || vt == scope->base + DB67_VT_HBOX_RVA)
        out->kind = PUBLIC_BUTTON_CONTAINER;
    else return true;

    uintptr_t children[256];
    uint32_t count = 0;
    if (!gui_tree_children(address, children, &count) || count > PUBLIC_BUTTON_CHILDREN) return false;
    out->count = count;
    memcpy(out->children, children, count * sizeof(*children));
    return out->kind != PUBLIC_BUTTON_CONTROL || count > 2 ||
           read_exact(address + DB67_BUTTON_CAPTION_OFFSET, &out->caption, sizeof(out->caption));
}

static BOOL r52_public_tester(const Menu *menu, const S67Tester *tester, PublicButtonList *out) {
    ZeroMemory(out, sizeof(*out));
    RdsScope *proof = rds_begin();
    if (!proof) return FALSE;
    R52PublicScope scope = {(uintptr_t)GetModuleHandleW(NULL), tester->context};
    BOOL okay = s67t_context(menu, tester, TRUE) &&
        public_button_collect(r52_public_node, &scope, tester->text.window, tester->text.root, out);
    if (!rds_finish(proof, okay)) ZeroMemory(out, sizeof(*out));
    return out->count != 0;
}

/* Each anchor supplies only its containing public group. Candidates and
 * their order come from traversing those groups. The separate comparison
 * acts as the pilot's guard before any new caption payload is read. */
static BOOL r52_public_menu(const Menu *menu, PublicButtonList *out) {
    ZeroMemory(out, sizeof(*out));
    RdsScope *proof = rds_begin();
    if (!proof) return FALSE;
    R52PublicScope scope = {.base = (uintptr_t)GetModuleHandleW(NULL)};
    const uintptr_t groups[] = {menu->found.button[1].parent, menu->found.button[7].parent};
    uintptr_t root = 0;
    BOOL okay = groups[0] && groups[1] && groups[0] != groups[1] &&
        read_exact(menu->panel + DB67_WIDGET_CONTEXT_OFFSET, &scope.context, sizeof(scope.context)) &&
        s67r_pointer(scope.context) && read_exact(scope.context + DB67_CONTEXT_ROOT_OFFSET, &root, sizeof(root)) &&
        s67r_roots(menu) && tool_dialogs_empty(&menu->found);
    for (unsigned group = 0; okay && group < sizeof(groups) / sizeof(*groups); ++group) {
        Link chain[32];
        unsigned depth = 0;
        PublicButtonList found;
        BOOL contains_panel = FALSE;
        okay = s67r_chain(groups[group], scope.context, root, FALSE, chain, &depth) && depth > 1 &&
               chain[0].vtable == scope.base + DB67_VT_VBOX_RVA;
        for (unsigned i = 1; okay && i < depth; ++i)
            if (chain[i].address == menu->panel) contains_panel = TRUE;
        okay = okay && contains_panel &&
               public_button_collect(r52_public_node, &scope, groups[group], chain[0].parent, &found) &&
               out->count + found.count <= PUBLIC_BUTTON_POSITIONS;
        if (okay) {
            memcpy(out->items + out->count, found.items, found.count * sizeof(found.items[0]));
            out->count += found.count;
        }
    }
    if (!rds_finish(proof, okay)) ZeroMemory(out, sizeof(*out));
    return out->count != 0;
}

static BOOL r52_public_menu_matches(const Menu *menu, const PublicButtonList *list) {
    if (!list->count || list->count != menu->count || menu->count > 9) return FALSE;
    for (unsigned i = 0; i < list->count; ++i) {
        unsigned id = menu->order[i];
        if (!id || id > 9 || list->items[i].control != menu->found.button[id].address ||
            list->items[i].group != menu->found.button[id].parent ||
            list->items[i].caption != menu->found.textbox[id].address) return FALSE;
    }
    return TRUE;
}

static BOOL r52_public_tester_matches(const S67Tester *tester, const PublicButtonList *list) {
    return list->count == 1 && list->items[0].control == tester->text.ok_button &&
           list->items[0].caption == tester->text.ok_text;
}

static BOOL r52_public_caption(const PublicButtonPosition *position, uintptr_t context,
                               const char *expected, WCHAR out[64]) {
    ZeroMemory(out, 64 * sizeof(*out));
    RdsScope *proof = rds_begin();
    if (!proof) return FALSE;
    R52PublicScope scope = {(uintptr_t)GetModuleHandleW(NULL), context};
    PublicButtonList current;
    BOOL okay = public_button_collect(r52_public_node, &scope, position->control, position->group, &current) &&
        current.count == 1 && current.items[0].caption == position->caption &&
        s67r_label(current.items[0].caption, expected, out);
    if (!rds_finish(proof, okay)) ZeroMemory(out, 64 * sizeof(*out));
    return out[0] != 0;
}

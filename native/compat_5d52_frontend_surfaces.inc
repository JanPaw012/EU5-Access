/* Structural survey of the attached frontend. A candidate is evidence for
 * a later read contract, regardless of its position in a layer. */
#include <math.h>

enum R52SurfaceLayer {
    R52_LAYER_VIEW, R52_LAYER_WINDOWS, R52_LAYER_TOOLS,
    R52_LAYER_FRONTEND, R52_LAYER_LOADSAVE, R52_LAYER_CONFIRMATION, R52_LAYER_COUNT
};

typedef enum R52Presentation {
    R52_PRESENTATION_UNKNOWN, R52_PRESENTATION_HIDDEN, R52_PRESENTATION_CANDIDATE
} R52Presentation;

static const char *const r52_surface_layers[R52_LAYER_COUNT] = {
    "_layer_", "windows_layer", "_tools_dialog_", "frontend", "loadsave", "confirmation"
};

typedef struct R52ObservedSurface {
    uintptr_t address, parent, owner;
    uint64_t name_id;
    uint32_t type, flags;
    unsigned slot, layer, ordinal;
    R52Presentation state;
    unsigned buttons, composite_buttons;
    BOOL matches_priority, collected, has_bounds;
} R52ObservedSurface;

typedef struct R52SurfaceSurvey {
    R52ObservedSurface items[192];
    unsigned count, roots, menu_anchors, button_attempts, lone_priority;
    BOOL selection_complete, competing_input;
} R52SurfaceSurvey;

static uint64_t r52_surface_name_id(const char *name) {
    uint64_t hash = UINT64_C(14695981039346656037);
    if (!name[0]) return 0;
    for (const unsigned char *p = (const unsigned char *)name; *p; ++p) {
        hash ^= *p;
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

static R52Presentation r52_observed_presentation(uint32_t flags, const float alpha[2]) {
    if (flags & 8u) return R52_PRESENTATION_HIDDEN;
    if (!(flags & 16u) && alpha[0] == 1.0f && alpha[1] == 1.0f) return R52_PRESENTATION_CANDIDATE;
    return R52_PRESENTATION_UNKNOWN;
}

static R52Presentation r52_presentation_with_parent(R52Presentation own, R52Presentation parent) {
    if (own == R52_PRESENTATION_HIDDEN || parent == R52_PRESENTATION_HIDDEN) return R52_PRESENTATION_HIDDEN;
    if (own == R52_PRESENTATION_CANDIDATE && parent == R52_PRESENTATION_CANDIDATE)
        return R52_PRESENTATION_CANDIDATE;
    return R52_PRESENTATION_UNKNOWN;
}

static BOOL r52_observe_window(uintptr_t base, uintptr_t address, uintptr_t parent, uintptr_t owner,
                               R52ObservedSurface *out, char name[64]) {
    uintptr_t vt = 0, actual_parent = 0, actual_owner = 0;
    float alpha[2], size[2];
    if (!read_exact(address, &vt, sizeof(vt)) || vt < base || vt - base >= S67_READ_IMAGE_SIZE ||
        !read_exact(address + DB67_WIDGET_PARENT_OFFSET, &actual_parent, sizeof(actual_parent)) || actual_parent != parent ||
        !read_exact(address + DB67_WIDGET_CONTEXT_OFFSET, &actual_owner, sizeof(actual_owner)) || actual_owner != owner ||
        !read_exact(address + DB67_WIDGET_FLAGS_OFFSET, &out->flags, sizeof(out->flags)) ||
        !read_exact(address + 0x110, alpha, sizeof(alpha)) || !read_exact(address + 0x130, size, sizeof(size)) ||
        !s67r_string(address + DB67_WIDGET_NAME_OFFSET, 1, name)) return FALSE;
    out->address = address;
    out->parent = parent;
    out->owner = owner;
    out->type = S67_READ_TYPE((uint32_t)(vt - base));
    out->flags &= 0xfffffu;
    out->state = r52_observed_presentation(out->flags, alpha);
    out->has_bounds = isfinite(size[0]) && isfinite(size[1]) && size[0] > 0 && size[1] > 0;
    out->name_id = r52_surface_name_id(name);
    return TRUE;
}

static BOOL r52_priority_witness(uintptr_t owner, uintptr_t priority[32], unsigned *count) {
    uintptr_t array = 0;
    uint32_t capacity = 0, size = 0;
    *count = 0;
    if (!read_exact(owner + 0x2FC, &size, sizeof(size)) || size > 32) return FALSE;
    if (!size) return TRUE;
    if (!read_exact(owner + 0x2F8, &capacity, sizeof(capacity)) || capacity < size || capacity > 65536 ||
        !read_exact(owner + 0x2F0, &array, sizeof(array)) || !s67r_pointer(array) ||
        !read_exact(array, priority, size * sizeof(*priority))) return FALSE;
    for (unsigned i = 0; i < size; ++i) {
        if (!s67r_pointer(priority[i])) return FALSE;
        for (unsigned j = 0; j < i; ++j) if (priority[j] == priority[i]) return FALSE;
    }
    *count = size;
    return TRUE;
}

static BOOL r52_observe_layers(uintptr_t base, uintptr_t owner, uintptr_t root, unsigned slot,
                               R52SurfaceSurvey *out) {
    R52ObservedSurface root_node = {0};
    char name[64];
    uintptr_t layers[256], priority[32];
    uint32_t count = 0;
    unsigned priority_count = 0, matched_priority = 0, used_layers = 0;
    if (!r52_observe_window(base, root, 0, owner, &root_node, name) || root_node.type != DB67_VT_WIDGET_RVA ||
        strcmp(name, "_root_") || !gui_tree_children(root, layers, &count) ||
        !r52_priority_witness(owner, priority, &priority_count)) return FALSE;
    const unsigned competing_offsets[] = {0x2CCu, 0x314u, 0x2E4u, 0x1CCu};
    for (unsigned i = 0; i < sizeof(competing_offsets) / sizeof(*competing_offsets); ++i) {
        uint32_t occupied = 0;
        if (!read_exact(owner + competing_offsets[i], &occupied, sizeof(occupied))) return FALSE;
        if (occupied) out->competing_input = TRUE;
    }
    for (unsigned i = 0; i < count; ++i) {
        if (!s67r_string(layers[i] + DB67_WIDGET_NAME_OFFSET, 1, name)) return FALSE;
        unsigned kind = 0;
        for (; kind < R52_LAYER_COUNT; ++kind) if (!strcmp(name, r52_surface_layers[kind])) break;
        if (kind == R52_LAYER_COUNT) continue;
        if (used_layers & (1u << kind)) return FALSE;
        used_layers |= 1u << kind;
        R52ObservedSurface layer = {0};
        uintptr_t children[256];
        uint32_t child_count = 0;
        if (!r52_observe_window(base, layers[i], root, owner, &layer, name) ||
            strcmp(name, r52_surface_layers[kind]) || !gui_tree_children(layers[i], children, &child_count) ||
            child_count > sizeof(out->items) / sizeof(*out->items) - out->count) return FALSE;
        const R52Presentation parent = r52_presentation_with_parent(layer.state, root_node.state);
        for (unsigned j = 0; j < child_count; ++j) {
            R52ObservedSurface *candidate = &out->items[out->count++];
            if (!r52_observe_window(base, children[j], layers[i], owner, candidate, name)) return FALSE;
            candidate->slot = slot;
            candidate->layer = kind;
            candidate->ordinal = j;
            candidate->state = r52_presentation_with_parent(candidate->state, parent);
            if (kind == R52_LAYER_VIEW && candidate->type == DB67_VT_UBER_WIDGET_RVA &&
                !strcmp(name, "mainmenu_panel")) ++out->menu_anchors;
            for (unsigned p = 0; p < priority_count; ++p) if (priority[p] == candidate->address) {
                candidate->matches_priority = TRUE;
                ++matched_priority;
            }
        }
    }
    if (matched_priority != priority_count) out->selection_complete = FALSE;
    return TRUE;
}

static BOOL r52_surface_survey(R52SurfaceSurvey *out) {
    ZeroMemory(out, sizeof(*out));
    RdsScope *proof = rds_begin();
    if (!proof) return FALSE;
    uintptr_t base = (uintptr_t)GetModuleHandleW(NULL);
    uintptr_t roots[DB67_ROOT_SLOTS] = {0}, owners[DB67_ROOT_SLOTS] = {0};
    unsigned char table[DB67_ROOT_SLOTS * DB67_ROOT_RECORD_BYTES];
    BOOL okay = read_exact(base + S67_READ_ROOT_RVA, table, sizeof(table));
    out->selection_complete = TRUE;
    for (unsigned slot = 0; okay && slot < DB67_ROOT_SLOTS; ++slot) {
        okay = gui_root_slot_context(table + slot * DB67_ROOT_RECORD_BYTES, &owners[slot]);
        if (!okay || !owners[slot]) continue;
        okay = read_exact(owners[slot] + DB67_CONTEXT_ROOT_OFFSET, &roots[slot], sizeof(roots[slot])) &&
               s67r_pointer(roots[slot]);
        for (unsigned j = 0; okay && j < slot; ++j)
            if (owners[j] == owners[slot] || roots[j] == roots[slot]) okay = FALSE;
        if (okay) okay = r52_observe_layers(base, owners[slot], roots[slot], slot, out);
        ++out->roots;
    }
    if (!rds_finish(proof, okay && out->roots && out->menu_anchors <= 1)) {
        ZeroMemory(out, sizeof(*out));
        return FALSE;
    }
    if (!out->selection_complete || out->competing_input || out->menu_anchors != 1) return TRUE;
    for (unsigned i = 0; i < out->count; ++i) {
        const R52ObservedSurface *entry = &out->items[i];
        if (!entry->matches_priority) continue;
        if (out->lone_priority || entry->state != R52_PRESENTATION_CANDIDATE || !entry->has_bounds) {
            out->lone_priority = 0;
            break;
        }
        out->lone_priority = i + 1;
    }
    return TRUE;
}

/* Measure composition on structurally shown candidates. This does not read
 * any text payload, interpret the vectors as an action contract or grant focus. */
static void r52_survey_buttons(R52SurfaceSurvey *survey) {
    if (survey->menu_anchors != 1) return;
    for (unsigned i = 0; i < survey->count && survey->button_attempts < 16; ++i) {
        R52ObservedSurface *item = &survey->items[i];
        if (item->state != R52_PRESENTATION_CANDIDATE ||
            (item->type != DB67_VT_WINDOW_RVA && item->type != DB67_VT_UBER_WIDGET_RVA &&
             item->type != DB67_VT_VBOX_RVA && item->type != DB67_VT_HBOX_RVA)) continue;
        ++survey->button_attempts;
        RdsScope *proof = rds_begin();
        if (!proof) return;
        R52PublicScope scope = {(uintptr_t)GetModuleHandleW(NULL), item->owner};
        PublicButtonList buttons;
        R52ObservedSurface current = {0};
        char name[64];
        BOOL okay = r52_observe_window(scope.base, item->address, item->parent, item->owner, &current, name) &&
            current.state == R52_PRESENTATION_CANDIDATE && current.name_id == item->name_id && current.type == item->type &&
            linked_child(item->parent, item->address) &&
            public_button_collect(r52_public_node, &scope, item->address, item->parent, &buttons);
        if (rds_finish(proof, okay)) {
            item->collected = TRUE;
            item->buttons = buttons.count;
            item->composite_buttons = buttons.composite_count;
        }
    }
}

/* Positive presentation in the measured layers is exclusive, apart from
 * the main menu underneath an overlay. A priority entry takes precedence. */
static const R52ObservedSurface *r52_frontend_candidate(const R52SurfaceSurvey *survey,BOOL replacement) {
    if(survey->menu_anchors!=1 || !survey->selection_complete || (replacement && survey->competing_input))return NULL;
    const uint64_t menu_name=r52_surface_name_id("mainmenu_panel");
    const R52ObservedSurface *menu=NULL,*foreground=NULL;
    unsigned layer=replacement?R52_LAYER_VIEW:R52_LAYER_WINDOWS;
    uint32_t type=replacement?DB67_VT_UBER_WIDGET_RVA:DB67_VT_WINDOW_RVA;
    for(unsigned i=0;i<survey->count;++i){
        const R52ObservedSurface *item=&survey->items[i];
        if(item->matches_priority)return NULL;
        if(item->layer==R52_LAYER_VIEW && item->type==DB67_VT_UBER_WIDGET_RVA && item->name_id==menu_name){
            menu=item;
            continue;
        }
        if(item->state==R52_PRESENTATION_HIDDEN || !item->has_bounds)continue;
        if(foreground || item->layer!=layer || item->type!=type ||
           item->state!=R52_PRESENTATION_CANDIDATE)return NULL;
        foreground=item;
    }
    if(!foreground || !menu || foreground->owner!=menu->owner || foreground->slot!=menu->slot)return NULL;
    if(replacement)return menu->state==R52_PRESENTATION_HIDDEN?foreground:NULL;
    return menu->state==R52_PRESENTATION_CANDIDATE && menu->has_bounds?foreground:NULL;
}

static const R52ObservedSurface *r52_overlay_candidate(const R52SurfaceSurvey *survey) {
    return r52_frontend_candidate(survey,FALSE);
}

/* Portable structural-only regression for menu_news.inc. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef int BOOL;
#define TRUE 1
#define FALSE 0
#define ZeroMemory(p, n) memset((p), 0, (n))
#define BUTTON_VTABLE_RVA 0x631BF20u
#define TEXT_VTABLE_RVA 0x630BC60u
#define UBER_WIDGET_VTABLE_RVA 0x6315CE8u

typedef struct Candidate {
    uintptr_t address, parent;
    uint32_t state;
} Candidate;

typedef struct FakeObject {
    unsigned char bytes[0x200];
    uintptr_t children[6];
} FakeObject;

static FakeObject objects[32];
static const uintptr_t module_base = 0x10000000u;
static unsigned checks;

static void *GetModuleHandleW(const void *ignored) {
    (void)ignored;
    return (void *)module_base;
}

static BOOL read_exact(uintptr_t address, void *out, size_t size) {
    if (!address || !out) return FALSE;
    memcpy(out, (const void *)address, size);
    return TRUE;
}

static BOOL object_name_is(uintptr_t address, const char *expected) {
    return address && strcmp((const char *)(address + 0x198u), expected) == 0;
}

static BOOL child_list(uintptr_t parent, uintptr_t out[256], uint32_t *count) {
    uintptr_t pointer = 0;
    if (!parent || !out || !count) return FALSE;
    memcpy(&pointer, (const void *)(parent + 0xF8u), sizeof(pointer));
    memcpy(count, (const void *)(parent + 0x104u), sizeof(*count));
    if (*count > 256 || (*count && !pointer)) return FALSE;
    if (*count) memcpy(out, (const void *)pointer, *count * sizeof(uintptr_t));
    return TRUE;
}

static BOOL linked_child(uintptr_t parent, uintptr_t child) {
    uintptr_t children[256];
    uint32_t count = 0;
    unsigned i, matches = 0;
    if (!child_list(parent, children, &count)) return FALSE;
    for (i = 0; i < count; ++i) if (children[i] == child) ++matches;
    return matches == 1;
}

static BOOL read_candidate(uintptr_t address, uintptr_t vtable, Candidate *out) {
    uintptr_t actual = 0, parent = 0;
    uint32_t state = 0;
    if (!address || !out) return FALSE;
    memcpy(&actual, (const void *)address, sizeof(actual));
    memcpy(&parent, (const void *)(address + 0xF0u), sizeof(parent));
    memcpy(&state, (const void *)(address + 0xD8u), sizeof(state));
    if (actual != vtable || !parent) return FALSE;
    *out = (Candidate){address, parent, state};
    return TRUE;
}

#include "menu_news.inc"

static uintptr_t addr(unsigned i) { return (uintptr_t)&objects[i].bytes[0]; }

static void node(unsigned i, uintptr_t vt, const char *name,
                 unsigned parent, unsigned count) {
    uintptr_t parent_addr = parent ? addr(parent) : 0;
    uintptr_t children = (uintptr_t)objects[i].children;
    memset(&objects[i], 0, sizeof(objects[i]));
    memcpy(objects[i].bytes, &vt, sizeof(vt));
    memcpy(objects[i].bytes + 0xF0u, &parent_addr, sizeof(parent_addr));
    memcpy(objects[i].bytes + 0xF8u, &children, sizeof(children));
    memcpy(objects[i].bytes + 0x104u, &count, sizeof(count));
    strcpy((char *)objects[i].bytes + 0x198u, name);
}

static void edge(unsigned parent, unsigned one_based, unsigned child) {
    objects[parent].children[one_based - 1] = addr(child);
}

static void fixture(void) {
    const char *names[3] = {
        "newsfeed_slot_main", "newsfeed_slot_secondary_1",
        "newsfeed_slot_secondary_2"
    };
    unsigned i;
    node(1, module_base + UBER_WIDGET_VTABLE_RVA, "_layer_", 0, 1);
    node(2, module_base + UBER_WIDGET_VTABLE_RVA, "mainmenu_panel", 1, 6);
    node(3, module_base + UBER_WIDGET_VTABLE_RVA, "", 2, 1);
    node(4, module_base + MENU_NEWS_FLOW_VTABLE_RVA, "", 3, 3);
    edge(1, 1, 2); edge(2, 5, 3); edge(3, 1, 4);
    for (i = 0; i < 3; ++i) {
        unsigned slot = 5 + i * 5;
        node(slot, module_base + BUTTON_VTABLE_RVA, names[i], 4, 2);
        node(slot + 1, module_base + TEXT_VTABLE_RVA, "", slot, 0);
        node(slot + 2, module_base + UBER_WIDGET_VTABLE_RVA, "", slot, 2);
        node(slot + 3, module_base + BUTTON_VTABLE_RVA,
             "newsfeed_slot_main_button", slot + 2, 0);
        node(slot + 4, module_base + BUTTON_VTABLE_RVA,
             "newsfeed_slot_main_button_next", slot + 2, 0);
        edge(4, i + 1, slot);
        edge(slot, 1, slot + 1); edge(slot, 2, slot + 2);
        edge(slot + 2, 1, slot + 3); edge(slot + 2, 2, slot + 4);
    }
}

static BOOL check(BOOL condition, const char *name) {
    ++checks;
    if (!condition) fprintf(stderr, "FAIL %s\n", name);
    return condition;
}

int main(void) {
    MenuNews found;
    fixture();
    if (!check(menu_news_discover(addr(2), &found), "stable slots") ||
        !check(menu_news_read(&found), "reread stable slots")) return 1;
    strcpy((char *)objects[10].bytes + 0x198u, "different_slot");
    if (!check(!menu_news_read(&found), "changed slot name rejected")) return 1;
    fixture();
    objects[4].children[1] = objects[4].children[0];
    if (!check(!menu_news_discover(addr(2), &found), "duplicate slot rejected")) return 1;
    fixture();
    objects[3].bytes[0] ^= 1;
    if (!check(!menu_news_discover(addr(2), &found), "changed vtable rejected")) return 1;
    fixture();
    memcpy(objects[10].bytes + 0xF0u, &objects[2].children[4], sizeof(uintptr_t));
    if (!check(!menu_news_discover(addr(2), &found), "detached slot rejected")) return 1;
    fixture();
    puts("menu news structural selftest passed");
    printf("%u checks\n", checks);
    return 0;
}

#ifndef EU5ACCESS_PUBLIC_BUTTON_SCAN_H
#define EU5ACCESS_PUBLIC_BUTTON_SCAN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { PUBLIC_BUTTON_NODES = 128, PUBLIC_BUTTON_CHILDREN = 32, PUBLIC_BUTTON_POSITIONS = 24 };

typedef enum PublicButtonNodeKind {
    PUBLIC_BUTTON_OPAQUE, PUBLIC_BUTTON_CONTAINER, PUBLIC_BUTTON_CONTROL, PUBLIC_BUTTON_TEXT
} PublicButtonNodeKind;

typedef struct PublicButtonNode {
    PublicButtonNodeKind kind;
    uintptr_t parent;
    uintptr_t caption;
    unsigned count;
    uintptr_t children[PUBLIC_BUTTON_CHILDREN];
} PublicButtonNode;

typedef struct PublicButtonPosition {
    uintptr_t control;
    uintptr_t caption;
    uintptr_t group;
} PublicButtonPosition;

typedef struct PublicButtonList {
    unsigned count;
    unsigned composite_count;
    PublicButtonPosition items[PUBLIC_BUTTON_POSITIONS];
} PublicButtonList;

typedef bool (*PublicButtonReadNode)(void *context, uintptr_t address, PublicButtonNode *out);

typedef struct PublicButtonWalk {
    PublicButtonReadNode read;
    void *context;
    uintptr_t seen[PUBLIC_BUTTON_NODES];
    unsigned visited;
    PublicButtonList list;
} PublicButtonWalk;

static bool public_button_read(PublicButtonWalk *walk, uintptr_t address, uintptr_t parent,
                               PublicButtonNode *node) {
    if (!address || walk->visited == PUBLIC_BUTTON_NODES) return false;
    for (unsigned i = 0; i < walk->visited; ++i)
        if (walk->seen[i] == address) return false;
    walk->seen[walk->visited++] = address;
    return walk->read(walk->context, address, node) && node->parent == parent &&
           node->count <= PUBLIC_BUTTON_CHILDREN;
}

static bool public_button_add(PublicButtonWalk *walk, uintptr_t address, const PublicButtonNode *button) {
    if (!button->count || button->count > 2) return true;
    uintptr_t caption = 0;
    unsigned nested = 0;
    for (unsigned i = 0; i < button->count; ++i) {
        PublicButtonNode child = {0};
        if (!public_button_read(walk, button->children[i], address, &child)) return false;
        if (button->count == 1 && child.kind == PUBLIC_BUTTON_TEXT && child.count) return false;
        if (child.kind == PUBLIC_BUTTON_TEXT && !child.count && !caption) caption = button->children[i];
        else if (child.kind == PUBLIC_BUTTON_CONTROL && !child.count && !child.caption) ++nested;
        else return true;
    }
    if (!caption || nested + 1 != button->count) return true;
    if (button->count == 2 && !button->caption) return true;
    if (button->caption != caption || walk->list.count == PUBLIC_BUTTON_POSITIONS) return false;
    walk->list.items[walk->list.count++] = (PublicButtonPosition){address, caption, button->parent};
    walk->list.composite_count += nested;
    return true;
}

/* The caller admits the public root. This walk handles metadata only and
 * never follows a caption pointer outside a button's own direct children. */
static bool public_button_walk(PublicButtonWalk *walk, uintptr_t address, uintptr_t parent,
                               unsigned depth) {
    PublicButtonNode node = {0};
    if (depth > 24 || !public_button_read(walk, address, parent, &node)) return false;
    switch (node.kind) {
    case PUBLIC_BUTTON_CONTAINER:
        for (unsigned i = 0; i < node.count; ++i)
            if (!public_button_walk(walk, node.children[i], address, depth + 1)) return false;
        return true;
    case PUBLIC_BUTTON_CONTROL:
        return public_button_add(walk, address, &node);
    case PUBLIC_BUTTON_OPAQUE:
    case PUBLIC_BUTTON_TEXT:
        return depth != 0;
    }
    return false;
}

static bool public_button_collect(PublicButtonReadNode read, void *context, uintptr_t root,
                                  uintptr_t parent, PublicButtonList *out) {
    PublicButtonWalk walk = {.read = read, .context = context};
    memset(out, 0, sizeof(*out));
    if (!public_button_walk(&walk, root, parent, 0) || !walk.list.count) return false;
    *out = walk.list;
    return true;
}

#endif

#include "public_button_scan.h"
#include <stdio.h>

typedef struct Fixture {
    PublicButtonNode nodes[PUBLIC_BUTTON_NODES + 1];
    unsigned size;
} Fixture;

static bool read_fixture(void *context, uintptr_t address, PublicButtonNode *out) {
    const Fixture *fixture = context;
    if (!address || address > fixture->size) return false;
    *out = fixture->nodes[address];
    return true;
}

#define CHECK(expr) do { \
    ++checks; \
    if (!(expr)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); return 1; } \
} while (0)

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    FILE *input = fopen(argv[1], "r");
    if (!input) return 2;
    unsigned checks = 0;
    unsigned count = 0, root = 0, expected_count = 0;
    while (fscanf(input, "%u %u %u", &count, &root, &expected_count) == 3) {
        Fixture fixture = {0};
        PublicButtonPosition expected[PUBLIC_BUTTON_POSITIONS] = {0};
        CHECK(count && count <= PUBLIC_BUTTON_NODES && root && root <= count);
        CHECK(expected_count && expected_count <= PUBLIC_BUTTON_POSITIONS);
        fixture.size = count;
        for (unsigned i = 1; i <= count; ++i) {
            unsigned kind, parent, caption, children;
            CHECK(fscanf(input, "%u %u %u %u", &kind, &parent, &caption, &children) == 4);
            CHECK(kind <= PUBLIC_BUTTON_TEXT && children <= PUBLIC_BUTTON_CHILDREN);
            PublicButtonNode *node = &fixture.nodes[i];
            *node = (PublicButtonNode){.kind = kind, .parent = parent, .caption = caption, .count = children};
            unsigned links = kind == PUBLIC_BUTTON_CONTAINER || (kind == PUBLIC_BUTTON_CONTROL && children <= 2) ?
                             children : 0;
            for (unsigned j = 0; j < links; ++j) {
                unsigned child;
                CHECK(fscanf(input, "%u", &child) == 1);
                node->children[j] = child;
            }
        }
        for (unsigned i = 0; i < expected_count; ++i) {
            unsigned control, caption, group;
            CHECK(fscanf(input, "%u %u %u", &control, &caption, &group) == 3);
            CHECK(control && control <= count && caption && caption <= count);
            expected[i] = (PublicButtonPosition){control, caption, group};
        }
        PublicButtonList list;
        CHECK(public_button_collect(read_fixture, &fixture, root, fixture.nodes[root].parent, &list));
        CHECK(list.count == expected_count);
        unsigned composites = list.composite_count;
        for (unsigned i = 0; i < list.count; ++i) {
            CHECK(list.items[i].control == expected[i].control);
            CHECK(list.items[i].caption == expected[i].caption);
            CHECK(list.items[i].group == expected[i].group);
        }
        PublicButtonNode *button = &fixture.nodes[expected[0].control];
        uintptr_t caption = button->caption;
        button->caption = root;
        CHECK(!public_button_collect(read_fixture, &fixture, root, fixture.nodes[root].parent, &list) && !list.count);
        button->caption = caption;
        fixture.nodes[caption].parent = root;
        CHECK(!public_button_collect(read_fixture, &fixture, root, fixture.nodes[root].parent, &list) && !list.count);
        printf("PASS positions=%u composite=%u\n", expected_count, composites);
    }
    CHECK(feof(input));
    fclose(input);
    printf("PASS public_button_scan checks=%u game_calls=0\n", checks);
    return 0;
}

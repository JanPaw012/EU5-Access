/* Include after menu_info.inc and the self-test CHECK macro; call
 * test_menu_info() once from main. Synthetic graph only, no EU5 process.
 */

#define MI_TEST_OBJECTS 27u
static unsigned char mi_test_objects[MI_TEST_OBJECTS][0x500];
static uintptr_t mi_test_children[MI_TEST_OBJECTS][8];
static char mi_test_text_storage[4][128];

static uintptr_t mi_test_address(unsigned index) {
    return (uintptr_t)mi_test_objects[index];
}

static void mi_test_ptr(unsigned index, unsigned offset, uintptr_t value) {
    memcpy(mi_test_objects[index] + offset, &value, sizeof(value));
}

static void mi_test_word(unsigned index, unsigned offset, uint32_t value) {
    memcpy(mi_test_objects[index] + offset, &value, sizeof(value));
}

static void mi_test_object(unsigned index, uintptr_t vtable, const char *name) {
    mi_test_ptr(index, 0, vtable);
    mi_test_ptr(index, 0xF8, (uintptr_t)mi_test_children[index]);
    if (name) strcpy((char *)mi_test_objects[index] + 0x198, name);
}

static void mi_test_add(unsigned parent, unsigned child) {
    uint32_t count = 0;
    memcpy(&count, mi_test_objects[parent] + 0x104, sizeof(count));
    CHECK(count < 8);
    mi_test_children[parent][count] = mi_test_address(child);
    mi_test_word(parent, 0x104, count + 1);
    mi_test_ptr(child, 0xF0, mi_test_address(parent));
}

static void mi_test_text(unsigned index, unsigned storage, const char *value) {
    unsigned char *field = mi_test_objects[index] + 0x3C8;
    size_t bytes = strlen(value) + 1;
    CHECK(storage < 4 && bytes <= sizeof(mi_test_text_storage[0]));
    memcpy(mi_test_text_storage[storage],value,bytes);
    fixture_pdx(field,mi_test_text_storage[storage]);
}

static void test_menu_info(void) {
    uintptr_t base = (uintptr_t)GetModuleHandleW(NULL);
    MenuInfo info;
    WCHAR version[64], checksum[64];
    unsigned i;
    memset(mi_test_objects, 0, sizeof(mi_test_objects));
    memset(mi_test_children, 0, sizeof(mi_test_children));
    memset(mi_test_text_storage, 0, sizeof(mi_test_text_storage));
    for (i = 0; i < MI_TEST_OBJECTS; ++i)
        mi_test_object(i, base + 0x1234u, NULL);
    mi_test_object(0, base + WIDGET_VTABLE_RVA, "_root_");
    mi_test_object(1, base + WIDGET_VTABLE_RVA, "_layer_");
    mi_test_object(2, base + 0x1234u, "mainmenu_panel");
    mi_test_object(6, base + 0x1234u, "version_label");
    mi_test_object(15, base + TEXT_VTABLE_RVA, NULL);
    mi_test_object(18, base + TEXT_VTABLE_RVA, NULL);
    mi_test_object(22, base + TEXT_VTABLE_RVA, NULL);
    mi_test_object(25, base + TEXT_VTABLE_RVA, NULL);
    mi_test_add(0, 1); mi_test_add(1, 2);
    mi_test_add(2, 3); mi_test_add(3, 4);
    mi_test_add(4, 5); mi_test_add(5, 6);
    mi_test_add(6, 7);
    mi_test_add(7, 8); mi_test_add(7, 9);
    mi_test_add(8, 10); mi_test_add(8, 11);
    mi_test_add(9, 12); mi_test_add(9, 13);
    mi_test_add(10, 14); mi_test_add(10, 15); mi_test_add(10, 16);
    mi_test_add(11, 17); mi_test_add(11, 18); mi_test_add(11, 19);
    mi_test_add(12, 20); mi_test_add(12, 21); mi_test_add(12, 22);
    mi_test_add(13, 23); mi_test_add(13, 24); mi_test_add(13, 25);
    mi_test_text(15, 0, "Europa Universalis V");
    mi_test_text(18, 1, "Suma kontrolna");
    mi_test_text(22, 2, "1.3.11(Pavia)");
    mi_test_text(25, 3, "b08d");

    CHECK(menu_info_discover(mi_test_address(2), &info));
    CHECK(menu_info_read(&info, version, checksum));
    CHECK(wcscmp(version, L"1.3.11(Pavia)") == 0);
    CHECK(wcscmp(checksum, L"b08d") == 0);

    mi_test_text(22, 2, "1.3.12(Milan)");
    mi_test_text(25, 3, "a1c3");
    CHECK(menu_info_read(&info, version, checksum));
    CHECK(wcscmp(version, L"1.3.12(Milan)") == 0);
    CHECK(wcscmp(checksum, L"a1c3") == 0);

    mi_test_text(18, 1, "Inna etykieta");
    CHECK(!menu_info_read(&info, version, checksum));
    mi_test_text(18, 1, "Suma kontrolna");
    CHECK(menu_info_read(&info, version, checksum));

    mi_test_ptr(25, 0xF0, mi_test_address(12));
    CHECK(!menu_info_read(&info, version, checksum));
    mi_test_ptr(25, 0xF0, mi_test_address(13));
    CHECK(menu_info_read(&info, version, checksum));

    mi_test_object(26, base + 0x1234u, "version_label");
    mi_test_add(2, 26);
    CHECK(!menu_info_discover(mi_test_address(2), &info));
    mi_test_word(2, 0x104, 1);
    CHECK(menu_info_read(&info, version, checksum));
}

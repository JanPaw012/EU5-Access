/* Include from inprocess_navigation_selftest.c after CHECK is defined. */
static unsigned char gui_test_objects[11][0x500];
static uintptr_t gui_test_children[11][4];
static unsigned char gui_test_context[2][0xE0];
static unsigned char gui_test_table[GUI_ROOT_SLOTS * 16u];

static uintptr_t gui_test_address(unsigned index) {
    return (uintptr_t)gui_test_objects[index];
}

static void gui_test_object(unsigned index, uintptr_t vtable,
                            uintptr_t parent, const char *name,
                            uint32_t count) {
    uintptr_t list = (uintptr_t)gui_test_children[index];
    memcpy(gui_test_objects[index], &vtable, sizeof(vtable));
    memcpy(gui_test_objects[index] + 0xF0u, &parent, sizeof(parent));
    memcpy(gui_test_objects[index] + 0xF8u, &list, sizeof(list));
    memcpy(gui_test_objects[index] + 0x104u, &count, sizeof(count));
    if (name) strcpy((char *)gui_test_objects[index] + 0x198u, name);
}

static void test_gui_root_discovery(void) {
    uintptr_t base = (uintptr_t)GetModuleHandleW(NULL);
    uintptr_t root = gui_test_address(0), tools = gui_test_address(1);
    uintptr_t layer = gui_test_address(2), panel = gui_test_address(3);
    uintptr_t button = gui_test_address(4), label = gui_test_address(5);
    uintptr_t windows = gui_test_address(6);
    uintptr_t context = (uintptr_t)gui_test_context[0];
    uintptr_t other_context = (uintptr_t)gui_test_context[1], bad = 0;
    Found found, early_dialogs;
    memset(gui_test_objects, 0, sizeof(gui_test_objects));
    memset(gui_test_children, 0, sizeof(gui_test_children));
    memset(gui_test_context, 0, sizeof(gui_test_context));
    memset(gui_test_table, 0, sizeof(gui_test_table));
    memcpy(gui_test_table, &context, sizeof(context));
    gui_test_table[8] = 1;
    memcpy(gui_test_table + 16u, &other_context, sizeof(other_context));
    gui_test_table[24] = 1;
    memcpy(gui_test_context[0] + 0xD8u, &root, sizeof(root));
    bad = gui_test_address(9);
    memcpy(gui_test_context[1] + 0xD8u, &bad, sizeof(bad));
    bad = 0;
    gui_test_object(0, base + WIDGET_VTABLE_RVA, 0, "_root_", 3);
    gui_test_object(1, base + WIDGET_VTABLE_RVA, root, "_tools_dialog_", 0);
    gui_test_object(2, base + WIDGET_VTABLE_RVA, root, "_layer_", 1);
    gui_test_object(3, base + UBER_WIDGET_VTABLE_RVA, layer, "mainmenu_panel", 1);
    gui_test_object(4, base + BUTTON_VTABLE_RVA, panel, "settings_button", 1);
    gui_test_object(5, base + TEXT_VTABLE_RVA, button, NULL, 0);
    gui_test_object(6, base + WIDGET_VTABLE_RVA, root, "windows_layer", 2);
    gui_test_object(7, base + WINDOW_VTABLE_RVA, windows,
                    "jomini_settings_window", 0);
    gui_test_object(8, base + WINDOW_VTABLE_RVA, windows,
                    "achievements_window", 0);
    gui_test_object(9, base + WIDGET_VTABLE_RVA, 0, "_root_", 1);
    gui_test_object(10, base + WIDGET_VTABLE_RVA,
                    gui_test_address(9), "_tools_dialog_", 0);
    fixture_pdx(gui_test_objects[5]+0x3C8,"Ustawienia");
    gui_test_children[0][0] = tools;
    gui_test_children[0][1] = layer;
    gui_test_children[0][2] = windows;
    gui_test_children[2][0] = panel;
    gui_test_children[3][0] = button;
    gui_test_children[4][0] = label;
    gui_test_children[6][0] = gui_test_address(7);
    gui_test_children[6][1] = gui_test_address(8);
    gui_test_children[9][0] = gui_test_address(10);

    CHECK(discover_gui_from_roots_at_mode((uintptr_t)gui_test_table, base,
                                           &found, NULL, TRUE));
    CHECK(found.tool_dialog_count == 2 && found.panels == 0 &&
          found.settings_windows == 0 && found.buttons[7] == 0);
    memset(gui_test_objects[3] + 0xF0u, 0, sizeof(uintptr_t));
    CHECK(discover_gui_from_roots_at_mode((uintptr_t)gui_test_table, base,
                                           &found, NULL, TRUE));
    CHECK(!discover_gui_from_roots_at((uintptr_t)gui_test_table, base,
                                       &found, NULL));
    memcpy(gui_test_objects[3] + 0xF0u, &layer, sizeof(layer));
    CHECK(discover_gui_from_roots_at((uintptr_t)gui_test_table, base,
                                      &found, NULL));
    CHECK(found.tool_dialog_count == 2 &&
          found.tool_dialogs[0].address == tools && tool_dialogs_empty(&found));
    CHECK(found.panels == 1 && found.panel.address == panel &&
          found.buttons[7] == 1 && found.button[7].address == button &&
          found.textbox_candidate_count == 1 &&
          found.textbox_candidates[0].address == label &&
          found.settings_windows == 1 &&
          found.achievements_candidate_count == 1);
    CHECK(gui_roots_match_found_at((uintptr_t)gui_test_table, &found));
    /* Reload leaves a released slot between live ones. Its former address
     * can point to freed memory; no read through it is permitted. */
    memcpy(gui_test_table+32u,gui_test_table+16u,16u);
    uintptr_t released=0x696C617574697269ULL;
    memcpy(gui_test_table+16u,&released,sizeof(released));gui_test_table[24]=0;
    CHECK(discover_gui_from_roots_at((uintptr_t)gui_test_table,base,&found,NULL));
    CHECK(found.tool_dialog_count==2 && found.panels==1);
    CHECK(gui_roots_match_found_at((uintptr_t)gui_test_table,&found));
    CHECK(discover_gui_from_roots_at_mode((uintptr_t)gui_test_table,base,&early_dialogs,NULL,TRUE));
    CHECK(early_dialogs.tool_dialog_count==2 && gui_roots_match_found_at((uintptr_t)gui_test_table,&early_dialogs));
    gui_test_table[25]=1;
    CHECK(!discover_gui_from_roots_at((uintptr_t)gui_test_table,base,&found,NULL));
    CHECK(!gui_roots_match_found_at((uintptr_t)gui_test_table,&early_dialogs));
    gui_test_table[25]=0;
    gui_test_table[24]=2;
    CHECK(!discover_gui_from_roots_at((uintptr_t)gui_test_table,base,&found,NULL));
    CHECK(!gui_roots_match_found_at((uintptr_t)gui_test_table,&early_dialogs));
    gui_test_table[24]=0;
    memcpy(gui_test_table+16u,gui_test_table+32u,16u);memset(gui_test_table+32u,0,16u);
    memcpy(gui_test_table+16u,&context,sizeof(context));
    CHECK(!gui_roots_match_found_at((uintptr_t)gui_test_table,&early_dialogs));
    memcpy(gui_test_table+16u,&other_context,sizeof(other_context));
    gui_test_table[8] = 2; /* Occupied is not a visibility flag. */
    CHECK(!gui_roots_match_found_at((uintptr_t)gui_test_table, &found));
    CHECK(!discover_gui_from_roots_at((uintptr_t)gui_test_table, base,
                                       &found, NULL));
    gui_test_table[8] = 1;
    memset(gui_test_table + 16u, 0, 16);
    CHECK(!discover_gui_from_roots_at((uintptr_t)gui_test_table, base,
                                       &found, NULL)); /* Partial startup. */
    CHECK(discover_gui_from_roots_at_policy((uintptr_t)gui_test_table,base,&found,NULL,FALSE,TRUE));
    CHECK(found.tool_dialog_count==1 && found.panels==1 && gui_roots_match_found_at((uintptr_t)gui_test_table,&found));
    gui_test_table[24]=1;
    CHECK(!discover_gui_from_roots_at_policy((uintptr_t)gui_test_table,base,&found,NULL,FALSE,TRUE));
    gui_test_table[24]=0;
    CHECK(discover_gui_from_roots_at_mode((uintptr_t)gui_test_table, base,
                                           &early_dialogs, NULL, TRUE));
    CHECK(early_dialogs.tool_dialog_count == 1 && early_dialogs.panels == 0);
    CHECK(gui_roots_match_found_at((uintptr_t)gui_test_table, &early_dialogs));
    memcpy(gui_test_table + 16u, &other_context, sizeof(other_context));
    gui_test_table[24] = 1;
    CHECK(!gui_roots_match_found_at((uintptr_t)gui_test_table, &early_dialogs));
    memset(gui_test_table + 16u, 0, 16);
    gui_test_table[24] = 1; /* A nonempty null slot is not a known context. */
    CHECK(!discover_gui_from_roots_at_mode((uintptr_t)gui_test_table, base,
                                           &early_dialogs, NULL, TRUE));
    memset(gui_test_table + 16u, 0, 16);
    memcpy(gui_test_table + 16u, &context, sizeof(context));
    gui_test_table[24] = 1;
    CHECK(!discover_gui_from_roots_at((uintptr_t)gui_test_table, base,
                                       &found, NULL)); /* Duplicate root. */
    memcpy(gui_test_table + 16u, &other_context, sizeof(other_context));
    memcpy(gui_test_objects[5] + 0xF0u, &bad, sizeof(bad));
    CHECK(!discover_gui_from_roots_at((uintptr_t)gui_test_table, base,
                                       &found, NULL)); /* Broken reciprocal link. */
    memcpy(gui_test_objects[5] + 0xF0u, &button, sizeof(button));
    strcpy((char *)gui_test_objects[0] + 0x198u, "other_");
    CHECK(!discover_gui_from_roots_at((uintptr_t)gui_test_table, base,
                                       &found, NULL)); /* Unknown root. */
}

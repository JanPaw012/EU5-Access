#ifndef EU5ACCESS_MENU_ENTRY_ROUTE
#define EU5ACCESS_MENU_ENTRY_ROUTE

typedef enum MenuEntryRoute {
    MENU_ENTRY_REDISCOVER,
    MENU_ENTRY_BLOCKED,
    MENU_ENTRY_READY
} MenuEntryRoute;

/* A late tool dialog makes native_surface() fail as well. Test the complete
 * dialog snapshot first, so that failure schedules fresh narrow discovery
 * rather than trapping an already cached menu in its blocked-surface branch.
 * REDISCOVER does not establish a tester identity or acknowledge any action.
 * native_surface keeps its independent, fresh tool-dialog check afterwards. */
#ifndef EU5ACCESS_MENU_ENTRY_SURFACE
#define EU5ACCESS_MENU_ENTRY_SURFACE menu_native_surface
#define EU5ACCESS_MENU_ENTRY_SURFACE_LOCAL
#endif
static MenuEntryRoute menu_entry_route(const Menu *menu,uintptr_t *context,
                                      uintptr_t *root,uintptr_t *special) {
    *context=*root=*special=0;
    if(!menu || !tool_dialogs_empty(&menu->found)) return MENU_ENTRY_REDISCOVER;
    return EU5ACCESS_MENU_ENTRY_SURFACE(menu,context,root,special)?
        MENU_ENTRY_READY:MENU_ENTRY_BLOCKED;
}
#ifdef EU5ACCESS_MENU_ENTRY_SURFACE_LOCAL
#undef EU5ACCESS_MENU_ENTRY_SURFACE_LOCAL
#undef EU5ACCESS_MENU_ENTRY_SURFACE
#endif

#endif

/* Virtual buttons use current version_label values, not game callbacks. */
#include "clipboard_text.inc"
typedef struct MenuCopyContext {
    const Menu *menu; const MenuInfo *info;
    const WCHAR *expected; unsigned id;
    HWND window; DWORD thread,key_tick; LONG generation;
} MenuCopyContext;
static BOOL menu_copy_guard(void *context) {
    const MenuCopyContext *copy=context;
    WCHAR labels[MENU_COUNT][64],version[64],checksum[64];
    return copy && (copy->id==MENU_ENTRY_VERSION_ID || copy->id==MENU_ENTRY_CHECKSUM_ID) &&
        !InterlockedCompareExchange(&navigation_paused,0,0) &&
        InterlockedCompareExchange(&pause_generation,0,0)==copy->generation &&
        GetTickCount()-copy->key_tick<300 && !activation_modifiers() &&
        activation_window_ready(copy->window,copy->thread) &&
        read_menu(copy->menu,labels)==CONTEXT_MENU &&
        menu_info_read(copy->info,version,checksum) &&
        !wcscmp(copy->expected,copy->id==MENU_ENTRY_VERSION_ID?version:checksum) &&
        read_menu(copy->menu,labels)==CONTEXT_MENU &&
        GetTickCount()-copy->key_tick<300 &&
        !InterlockedCompareExchange(&navigation_paused,0,0) &&
        InterlockedCompareExchange(&pause_generation,0,0)==copy->generation &&
        !activation_modifiers() && activation_window_ready(copy->window,copy->thread);
}
static int menu_copy_info(const Menu *menu,const MenuInfo *info,unsigned id,const WCHAR *expected,DWORD key_tick) {
    MenuCopyContext copy={menu,info,expected,id,GetForegroundWindow(),0,key_tick,
                         InterlockedCompareExchange(&pause_generation,0,0)};
    DWORD pid=0; copy.thread=GetWindowThreadProcessId(copy.window,&pid);
    if(pid!=GetCurrentProcessId()) return CLIP_STALE;
    return copy_unicode_text(copy.window,expected,menu_copy_guard,&copy);
}

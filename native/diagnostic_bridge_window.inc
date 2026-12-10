/* Explicit diagnostic HWND policy. Never activates an OS window or synthesizes
 * input. Physical requests retain activation_window_ready unchanged. */
typedef struct DbWindowPin { HWND window;DWORD thread; } DbWindowPin;
typedef struct DbWindowApi {
    BOOL (WINAPI *enumerate)(WNDENUMPROC,LPARAM);
    BOOL (WINAPI *exists)(HWND);
    BOOL (WINAPI *visible)(HWND);
    BOOL (WINAPI *enabled)(HWND);
    BOOL (WINAPI *iconic)(HWND);
    DWORD (WINAPI *thread_process)(HWND,LPDWORD);
    HWND (WINAPI *get_window)(HWND,UINT);
    HWND (WINAPI *ancestor)(HWND,UINT);
    LONG_PTR (WINAPI *window_long)(HWND,int);
    int (WINAPI *class_name)(HWND,LPWSTR,int);
    BOOL (WINAPI *thread_info)(DWORD,PGUITHREADINFO);
    DWORD (WINAPI *process_id)(void);
} DbWindowApi;
#ifdef EU5ACCESS_DIAGNOSTIC_WINDOW_SELFTEST
static const DbWindowApi *db_window_test_api;
static const DbWindowApi *db_window_api(void) {return db_window_test_api;}
#else
static const DbWindowApi db_window_winapi={EnumWindows,IsWindow,IsWindowVisible,IsWindowEnabled,IsIconic,
    GetWindowThreadProcessId,GetWindow,GetAncestor,GetWindowLongPtrW,GetClassNameW,GetGUIThreadInfo,GetCurrentProcessId};
static const DbWindowApi *db_window_api(void) {return &db_window_winapi;}
#endif
static BOOL db_window_primary(const DbWindowApi *api,HWND window,DWORD *thread) {
    DWORD pid=0;WCHAR name[64];*thread=0;
    if(!window || !api->exists(window))return FALSE;
    DWORD found=api->thread_process(window,&pid);
    if(!found || pid!=api->process_id())return FALSE;
    if(!api->visible(window) || !api->enabled(window) || api->iconic(window) ||
       api->get_window(window,GW_OWNER) || api->ancestor(window,GA_ROOT)!=window ||
       (api->window_long(window,GWL_STYLE)&WS_CHILD) || (api->window_long(window,GWL_EXSTYLE)&WS_EX_TOOLWINDOW) ||
       api->class_name(window,name,64)<=0 || !wcscmp(name,L"#32770"))return FALSE;
    *thread=found;return TRUE;
}
static BOOL db_window_ready_with(const DbWindowApi *api,const DbWindowPin *pin) {
    if(!api || !pin || !pin->window || !pin->thread)return FALSE;
    for(unsigned pass=0;pass<2u;++pass) {
        DWORD thread=0;GUITHREADINFO info={0};info.cbSize=sizeof(info);
        if(!db_window_primary(api,pin->window,&thread) || thread!=pin->thread ||
           !api->thread_info(thread,&info) || (info.hwndActive && info.hwndActive!=pin->window) ||
           (info.hwndFocus && info.hwndFocus!=pin->window) || info.hwndCapture || info.hwndMenuOwner ||
           info.hwndMoveSize || (info.hwndCaret && info.hwndCaret!=pin->window) ||
           (info.flags&~(DWORD)GUI_CARETBLINKING))return FALSE;
    }
    return TRUE;
}
typedef struct DbWindowSearch {const DbWindowApi *api;DbWindowPin pin;unsigned count,visited;} DbWindowSearch;
static BOOL CALLBACK db_window_enumerate(HWND window,LPARAM opaque) {
    DbWindowSearch *search=(DbWindowSearch *)opaque;DWORD thread=0;
    if(++search->visited>1024u)return FALSE;
    if(db_window_primary(search->api,window,&thread)) {
        search->pin.window=window;search->pin.thread=thread;++search->count;
    }
    return TRUE;
}
static BOOL db_window_pick_with(const DbWindowApi *api,DbWindowPin *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!api)return FALSE;
    DbWindowSearch search={0};search.api=api;
    if(!api->enumerate(db_window_enumerate,(LPARAM)&search) || search.count!=1u ||
       !db_window_ready_with(api,&search.pin))return FALSE;
    *out=search.pin;return TRUE;
}
static BOOL db_window_pin_current_with(const DbWindowApi *api,const DbWindowPin *pin) {
    DbWindowPin current={0};
    return pin && pin->window && pin->thread && db_window_pick_with(api,&current) &&
        current.window==pin->window && current.thread==pin->thread;
}
static BOOL db_prepare_window(ActivationRequest *request) {
    DbWindowPin pin={0};if(!request)return FALSE;
    request->diagnostic_window=NULL;request->diagnostic_thread=0;
    if(!db_window_pick_with(db_window_api(),&pin))return FALSE;
    request->diagnostic_window=pin.window;request->diagnostic_thread=pin.thread;return TRUE;
}
static BOOL db_window_current(const ActivationRequest *request) {
    if(!request || (request->window && request->window!=request->diagnostic_window) ||
       (request->thread && request->thread!=request->diagnostic_thread))return FALSE;
    DbWindowPin pin={request->diagnostic_window,request->diagnostic_thread};
    return db_window_pin_current_with(db_window_api(),&pin);
}

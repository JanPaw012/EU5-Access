/* Dedicated physical-input path. It owns only six navigation keys and the
 * pause chord; no tooltip, profile/capture or controller receiver is called. */
static HHOOK s67_keyboard_hook;
static HANDLE s67_hook_started;
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
enum { S67_FRONTEND_AREAS_CONTEXT=6 };
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
enum { S67_SETTINGS_CLOSE_CONTEXT=7 };
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
enum { S67_SETTINGS_CHECKBOX_CONTEXT=8 };
enum { S67_FRONTEND_BUTTON_CONTEXT=9 };
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
enum { S67_FRONTEND_VALUE_CONTEXT=10 };
#endif
#endif
#endif
#endif
static BOOL s67_pause_key(BOOL down,BOOL up,BOOL chord,BOOL foreground) {
    if(up){BOOL owned=toggle_swallowed;toggle_swallowed=toggle_held=FALSE;return owned;}
    if(!down)return FALSE;
    if(!toggle_held && chord && foreground) {
        InterlockedExchange(&navigation_paused,!InterlockedCompareExchange(&navigation_paused,0,0));
        InterlockedIncrement(&pause_generation);input_ready=FALSE;queue_count=0;input_window=NULL;toggle_swallowed=TRUE;
    }
    toggle_held=TRUE;return toggle_swallowed;
}
static void s67_gate(BOOL ready,unsigned context,HWND window) {
    AcquireSRWLockExclusive(&input_lock);
    ready=ready && window && !InterlockedCompareExchange(&navigation_paused,0,0);
    if(!ready)queue_count=0;
    input_ready=ready;input_credits_mode=ready?context:0u;
    input_tick=GetTickCount();input_window=ready?window:NULL;
    ReleaseSRWLockExclusive(&input_lock);
}
static BOOL s67_navigation_key(DWORD key,unsigned context) {
#ifdef S67_TESTER_ACTION_KEYS
    return key==VK_UP || key==VK_DOWN || key==VK_HOME || key==VK_END ||
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
        (context==S67_FRONTEND_AREAS_CONTEXT && key==VK_TAB) ||
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
        (context==S67_SETTINGS_CLOSE_CONTEXT && (key==VK_TAB || key==VK_RETURN)) ||
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        (context==S67_SETTINGS_CHECKBOX_CONTEXT && (key==VK_TAB || key==VK_SPACE)) ||
        (context==S67_FRONTEND_BUTTON_CONTEXT && key==VK_RETURN) ||
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
        (context==S67_FRONTEND_VALUE_CONTEXT && (key==VK_TAB || key==VK_LEFT || key==VK_RIGHT)) ||
#endif
#endif
#endif
#endif
#ifdef EU5ACCESS_5D52_CREDITS_ACTIONS
        ((context==1u || context==2u || context==4u || context==5u) && key==VK_ESCAPE) ||
        ((context==2u || context==3u || context==5u) && key==VK_RETURN);
#else
        (context && key==VK_ESCAPE) || (context==2u && key==VK_RETURN);
#endif
#elif defined(S67_READ_ONLY_KEYS)
    (void)context;
    return key==VK_UP || key==VK_DOWN || key==VK_HOME || key==VK_END;
#else
    return key==VK_UP || key==VK_DOWN || key==VK_HOME || key==VK_END || key==VK_RETURN || (context && key==VK_ESCAPE);
#endif
}
static LRESULT CALLBACK s67_keyboard_proc(int code,WPARAM message,LPARAM data) {
    BOOL consume=FALSE;
    if(code==HC_ACTION) {
        KBDLLHOOKSTRUCT *key=(KBDLLHOOKSTRUCT *)data;
        BOOL down=message==WM_KEYDOWN || message==WM_SYSKEYDOWN,up=message==WM_KEYUP || message==WM_SYSKEYUP;
        BOOL control=(GetAsyncKeyState(VK_CONTROL)&0x8000)!=0,shift=(GetAsyncKeyState(VK_SHIFT)&0x8000)!=0;
        BOOL other=((GetAsyncKeyState(VK_MENU)|GetAsyncKeyState(VK_LWIN)|GetAsyncKeyState(VK_RWIN)|
                     GetAsyncKeyState(VK_INSERT)|GetAsyncKeyState(VK_CAPITAL))&0x8000)!=0;
        BOOL injected=(key->flags&LLKHF_INJECTED)!=0;
        AcquireSRWLockExclusive(&input_lock);
        BOOL foreground=own_window_foreground();
        if(!injected && up && navigation_event(key->vkCode,FALSE,TRUE,FALSE))consume=TRUE;
        else if(!injected && key->vkCode==VK_F12)consume=s67_pause_key(down,up,control && shift && !other,foreground);
        else {
            BOOL same=foreground && GetForegroundWindow()==input_window;
            if(!same){input_ready=FALSE;queue_count=0;}
            BOOL paused=InterlockedCompareExchange(&navigation_paused,0,0)!=0;
            BOOL modifiers=control || shift || other;
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
            if(key->vkCode==VK_TAB && s67_navigation_key(VK_TAB,input_credits_mode))modifiers=control || other;
#endif
            DWORD age=GetTickCount()-input_tick;
            BOOL context_key=s67_navigation_key(key->vkCode,input_credits_mode);
            BOOL allowed=!injected && context_key && input_allowed(input_ready && !paused,same,modifiers,age);
#if defined(S67_READ_ONLY_KEYS) || defined(S67_TESTER_ACTION_KEYS)
            if(!injected && context_key)consume=navigation_event_with_shift(key->vkCode,down,up,allowed,shift);
#else
            BOOL was_held=held[4];
            if(!injected)consume=navigation_event(key->vkCode,down,up,allowed);
            InputUnavailableSnapshot unavailable=input_unavailable_sample(input_ready,same,context_key,input_credits_mode,age,injected);
            if(input_unavailable_event_locked(key->vkCode,down,foreground,paused,modifiers,allowed,was_held,&unavailable))consume=TRUE;
#endif
        }
        ReleaseSRWLockExclusive(&input_lock);
    }
    return consume?1:CallNextHookEx(NULL,code,message,data);
}
static DWORD WINAPI s67_input_thread(void *module) {
    MSG message;PeekMessageW(&message,NULL,0,0,PM_NOREMOVE);
    if(InterlockedCompareExchange(&stop_requested,0,0)){SetEvent(s67_hook_started);return 1;}
    const unsigned keys[6]={VK_UP,VK_DOWN,VK_HOME,VK_END,VK_RETURN,VK_ESCAPE};
    for(unsigned i=0;i<6;++i)held[i]=(GetAsyncKeyState(keys[i])&0x8000)!=0;
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
    held[9]=(GetAsyncKeyState(VK_TAB)&0x8000)!=0;
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    held[8]=(GetAsyncKeyState(VK_SPACE)&0x8000)!=0;
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    held[6]=(GetAsyncKeyState(VK_RIGHT)&0x8000)!=0;
    held[7]=(GetAsyncKeyState(VK_LEFT)&0x8000)!=0;
#endif
#endif
#endif
    toggle_held=(GetAsyncKeyState(VK_F12)&0x8000)!=0;
    s67_keyboard_hook=SetWindowsHookExW(WH_KEYBOARD_LL,s67_keyboard_proc,(HMODULE)module,0);
    SetEvent(s67_hook_started);if(!s67_keyboard_hook)return 1;
    while(GetMessageW(&message,NULL,0,0)>0){TranslateMessage(&message);DispatchMessageW(&message);}
    UnhookWindowsHookEx(s67_keyboard_hook);s67_keyboard_hook=NULL;return 0;
}

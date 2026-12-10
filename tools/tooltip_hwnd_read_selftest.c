/* Synthetic Win32 routing/lifecycle only. No visible window, real focus,
 * game process, native game method or GUI completion proof is involved.
 * Own events and one blocked own test thread exercise an executing timeout. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef enum TtValidation {TT_VALIDATION_CURRENT,TT_VALIDATION_BUSY,TT_VALIDATION_CHANGED} TtValidation;
enum {F_NORMAL,F_TIMEOUT,F_WRONG_TOKEN,F_WRONG_SERIAL,F_WRONG_THREAD,F_BLOCK,
      F_PAUSE_AFTER,F_GENERATION_AFTER,F_OLD_AFTER,F_ACK_TOKEN,F_ACK_SERIAL};
typedef struct Fixture {
    HWND window,foreground,focus,capture,owner;HMODULE module;HOOKPROC hook;
    MSG message;volatile LONG clock,paused,generation;DWORD gui_flags,pid;
    DWORD target;BOOL visible,enabled,valid,has_message,post_ok,module_ok;
    unsigned mode,reads,posts,signals,tail_depth,tail_checks,unhooks;
    unsigned tail_nested,tail_ms,read_ms;
    BOOL cancel_in_read,cancel_in_tail,busy_in_read,raise_in_read;
    BOOL context_zero;
    int read_result;
    HANDLE entered,release,thread_handle;
} Fixture;
static Fixture f;
static _Thread_local DWORD fixture_thread;
static volatile LONG checks,failures;
#define CHECK(x) do {LONG check=InterlockedIncrement(&checks);if(!(x)){InterlockedIncrement(&failures);printf("FAIL %lu line %u\n",(unsigned long)check,(unsigned)__LINE__);}} while(0)
static DWORD WINAPI fixture_tick(void) {return (DWORD)InterlockedCompareExchange(&f.clock,0,0);}
static DWORD WINAPI fixture_thread_id(void) {return fixture_thread;}
static BOOL WINAPI fixture_is_window(HWND w) {return f.valid && w==f.window;}
static BOOL WINAPI fixture_visible(HWND w) {return f.visible && w==f.window;}
static BOOL WINAPI fixture_enabled(HWND w) {return f.enabled && w==f.window;}
static HWND WINAPI fixture_foreground(void) {return f.foreground;}
static HWND WINAPI fixture_get_window(HWND w,UINT kind) {(void)w;(void)kind;return f.owner;}
static DWORD WINAPI fixture_window_thread(HWND w,LPDWORD pid) {
    if(pid)*pid=f.pid;return w==f.window?f.target:0;
}
static BOOL WINAPI fixture_gui(DWORD thread,PGUITHREADINFO info) {
    if(thread!=f.target)return FALSE;
    info->hwndActive=f.window;info->hwndFocus=f.focus;info->hwndCapture=f.capture;
    info->flags=f.gui_flags;return TRUE;
}
static BOOL WINAPI fixture_module(DWORD flags,LPCWSTR address,HMODULE *module) {
    (void)flags;(void)address;*module=f.module_ok?f.module:NULL;return f.module_ok;
}
static UINT WINAPI fixture_register(LPCWSTR name) {(void)name;return 0xC177u;}
static HHOOK WINAPI fixture_hook(int kind,HOOKPROC hook,HINSTANCE module,DWORD thread) {
    if(kind!=WH_GETMESSAGE || module!=f.module || thread!=f.target)return NULL;
    f.hook=hook;return (HHOOK)(uintptr_t)0x4444u;
}
static BOOL WINAPI fixture_unhook(HHOOK hook) {(void)hook;++f.unhooks;return TRUE;}
static BOOL WINAPI fixture_post(HWND window,UINT message,WPARAM token,LPARAM serial) {
    ++f.posts;if(!f.post_ok)return FALSE;
    ZeroMemory(&f.message,sizeof(f.message));f.message.hwnd=window;f.message.message=message;
    f.message.wParam=token;f.message.lParam=serial;f.has_message=TRUE;return TRUE;
}
static LRESULT WINAPI fixture_next(HHOOK hook,int code,WPARAM removed,LPARAM data);
static DWORD WINAPI fixture_wait(HANDLE event,DWORD timeout);
static BOOL WINAPI fixture_signal(HANDLE event);

#define GetTickCount fixture_tick
#define GetCurrentThreadId fixture_thread_id
#define IsWindow fixture_is_window
#define IsWindowVisible fixture_visible
#define IsWindowEnabled fixture_enabled
#define GetForegroundWindow fixture_foreground
#define GetWindow fixture_get_window
#define GetWindowThreadProcessId fixture_window_thread
#define GetGUIThreadInfo fixture_gui
#define GetModuleHandleExW fixture_module
#define RegisterWindowMessageW fixture_register
#define SetWindowsHookExW fixture_hook
#define UnhookWindowsHookEx fixture_unhook
#define PostMessageW fixture_post
#define CallNextHookEx fixture_next
#define WaitForSingleObject fixture_wait
#define SetEvent fixture_signal
#include "../native/tooltip_hwnd_read.inc"
#undef GetTickCount
#undef GetCurrentThreadId
#undef IsWindow
#undef IsWindowVisible
#undef IsWindowEnabled
#undef GetForegroundWindow
#undef GetWindow
#undef GetWindowThreadProcessId
#undef GetGUIThreadInfo
#undef GetModuleHandleExW
#undef RegisterWindowMessageW
#undef SetWindowsHookExW
#undef UnhookWindowsHookEx
#undef PostMessageW
#undef CallNextHookEx
#undef WaitForSingleObject
#undef SetEvent

static BOOL WINAPI fixture_signal(HANDLE event) {
    if(event==tth_event) {++f.signals;CHECK(tth_atomic(&tth_callbacks)==0 && f.tail_depth==0 && tth_state.phase==TTH_DONE);}
    return SetEvent(event);
}
static LRESULT WINAPI fixture_next(HHOOK hook,int code,WPARAM removed,LPARAM data) {
    (void)hook;(void)code;(void)removed;(void)data;++f.tail_depth;
    if(tth_atomic(&tth_callbacks)) {
        ++f.tail_checks;CHECK(WaitForSingleObject(tth_event,0)==WAIT_TIMEOUT);
        if(f.tail_nested) {
            f.tail_nested=0;MSG stale={0};stale.hwnd=f.window;stale.message=tth_message;
            stale.wParam=tth_state.token;stale.lParam=(LPARAM)tth_state.serial;
            (void)tth_message_proc(HC_ACTION,PM_REMOVE,(LPARAM)&stale);CHECK(stale.message==WM_NULL);
        }
        if(f.cancel_in_tail)tth_cancel();
        if(f.tail_ms) {InterlockedExchangeAdd(&f.clock,(LONG)f.tail_ms);f.tail_ms=0;}
    }
    --f.tail_depth;return 123;
}
static void fixture_deliver(unsigned mode) {
    MSG message=f.message;DWORD previous=fixture_thread;f.has_message=FALSE;
    fixture_thread=mode==F_WRONG_THREAD?f.target+1u:f.target;
    if(mode==F_WRONG_TOKEN)++message.wParam;
    if(mode==F_WRONG_SERIAL)++message.lParam;
    LRESULT result=tth_message_proc(HC_ACTION,PM_REMOVE,(LPARAM)&message);
    CHECK(result==123 && message.message==WM_NULL);fixture_thread=previous;
}
static DWORD WINAPI fixture_deliver_thread(void *opaque) {(void)opaque;fixture_deliver(F_NORMAL);return 0;}
static DWORD WINAPI fixture_wait(HANDLE event,DWORD timeout) {
    CHECK(timeout>0u && timeout<=TTH_WAIT_MS && event==tth_event);
    if(f.mode==F_TIMEOUT) {InterlockedExchangeAdd(&f.clock,(LONG)timeout);return WAIT_TIMEOUT;}
    if(f.mode==F_BLOCK) {
        f.thread_handle=CreateThread(NULL,0,fixture_deliver_thread,NULL,0,NULL);
        CHECK(f.thread_handle!=NULL && WaitForSingleObject(f.entered,1000)==WAIT_OBJECT_0);
        CHECK(tth_state.phase==TTH_EXECUTING && tth_busy());
        InterlockedExchangeAdd(&f.clock,(LONG)timeout);return WAIT_TIMEOUT;
    }
    fixture_deliver(f.mode);
    if(f.mode==F_PAUSE_AFTER)InterlockedExchange(&f.paused,1);
    if(f.mode==F_GENERATION_AFTER)InterlockedIncrement(&f.generation);
    if(f.mode==F_OLD_AFTER)InterlockedExchangeAdd(&f.clock,51);
    if(f.mode==F_ACK_TOKEN)++tth_state.token;
    if(f.mode==F_ACK_SERIAL)++tth_state.serial;
    DWORD result=WaitForSingleObject(event,0);
    if(result==WAIT_TIMEOUT)InterlockedExchangeAdd(&f.clock,(LONG)timeout);
    return result;
}
static TtValidation fixture_read(void *opaque,TthStamp *stamp) {
    CHECK(opaque==&f && fixture_thread==f.target && tth_state.phase==TTH_EXECUTING);
    CHECK(WaitForSingleObject(tth_event,0)==WAIT_TIMEOUT);++f.reads;
    f.busy_in_read=tth_busy();if(f.cancel_in_read)tth_cancel();
    if(f.mode==F_BLOCK) {SetEvent(f.entered);CHECK(WaitForSingleObject(f.release,2000)==WAIT_OBJECT_0);}
    if(f.raise_in_read)RaiseException(0xE0123456u,0,0,NULL);
    InterlockedExchangeAdd(&f.clock,(LONG)f.read_ms);
    stamp->context=f.context_zero?0:0x12340000u;stamp->frame=7;stamp->tick=fixture_tick();
    return (TtValidation)f.read_result;
}
/* Test process resets its own synthetic resident state between independent
 * scenarios. Production has no reset/un-disable API. */
static void fixture_reset(void) {
    CHECK(!tth_busy());
    ZeroMemory(&tth_state,sizeof(tth_state));tth_hook=NULL;tth_window=NULL;tth_thread=0;
    InterlockedExchange(&tth_stopping,0);InterlockedExchange(&tth_disabled,0);
    ZeroMemory(&f,sizeof(f));fixture_thread=200;
    f.window=(HWND)(uintptr_t)0x2211u;f.foreground=f.focus=f.window;
    f.module=GetModuleHandleW(NULL);f.target=100;f.pid=GetCurrentProcessId();
    f.valid=f.visible=f.enabled=f.post_ok=f.module_ok=TRUE;f.generation=3;f.clock=1000;
    f.read_result=TT_VALIDATION_CURRENT;
}
static TthReadRequest fixture_request(void) {
    TthReadRequest r={0};r.module=f.module;r.window=f.window;r.thread=f.target;
    r.deadline_tick=fixture_tick()+500u;r.generation=3;r.paused=&f.paused;
    r.generation_state=&f.generation;r.read=fixture_read;r.opaque=&f;r.resident=TRUE;return r;
}
static void fixture_drain(void) {
    fixture_deliver(F_NORMAL);CHECK(!tth_busy() && tth_state.phase==TTH_IDLE);
}
int main(void) {
    TthReadRequest r;TthStamp stamp;
    fixture_reset();r=fixture_request();
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CURRENT && stamp.context==0x12340000u && stamp.frame==7);
    CHECK(f.reads==1 && f.posts==1 && f.signals==1 && f.busy_in_read && !tth_busy());
    CHECK(f.tail_checks==1 && !tth_atomic(&tth_callbacks));
    r=fixture_request();CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CURRENT && f.reads==2);

    fixture_reset();r=fixture_request();f.mode=F_TIMEOUT;
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_BUSY && !stamp.context && tth_busy());
    CHECK(tth_state.phase==TTH_QUEUED && !tth_state.waiter && tth_state.cancelled && !f.reads);
    r=fixture_request();CHECK(tth_read(&r,&stamp)==TT_VALIDATION_BUSY && f.posts==1);
    fixture_drain();CHECK(!f.reads);
    f.mode=F_NORMAL;r=fixture_request();CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CURRENT && f.reads==1);

    fixture_reset();r=fixture_request();f.mode=F_BLOCK;
    f.entered=CreateEventW(NULL,TRUE,FALSE,NULL);f.release=CreateEventW(NULL,TRUE,FALSE,NULL);
    CHECK(f.entered && f.release);
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_BUSY && tth_busy() && !stamp.context);
    CHECK(tth_state.phase==TTH_EXECUTING && tth_state.cancelled && !tth_state.waiter && f.signals==0);
    r=fixture_request();CHECK(tth_read(&r,&stamp)==TT_VALIDATION_BUSY && f.posts==1);
    SetEvent(f.release);CHECK(WaitForSingleObject(f.thread_handle,2000)==WAIT_OBJECT_0);
    CHECK(!tth_busy() && f.reads==1 && f.signals==1);
    CloseHandle(f.thread_handle);CloseHandle(f.entered);CloseHandle(f.release);
    f.mode=F_NORMAL;r=fixture_request();CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CURRENT);

    unsigned bad_routes[]={F_WRONG_TOKEN,F_WRONG_SERIAL,F_WRONG_THREAD};
    for(unsigned i=0;i<sizeof(bad_routes)/sizeof(bad_routes[0]);++i) {
        fixture_reset();r=fixture_request();f.mode=bad_routes[i];
        CHECK(tth_read(&r,&stamp)==TT_VALIDATION_BUSY && !f.reads && tth_busy());fixture_drain();
    }
    fixture_reset();r=fixture_request();f.tail_nested=1;
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CURRENT && f.reads==1 && f.signals==1 && f.tail_checks==2);
    MSG unrelated={0};unrelated.hwnd=(HWND)(uintptr_t)0x3300u;unrelated.message=tth_message;
    CHECK(tth_message_proc(HC_ACTION,PM_REMOVE,(LPARAM)&unrelated)==123 && unrelated.message==tth_message);
    unrelated.hwnd=f.window;unrelated.message=WM_KEYDOWN;
    CHECK(tth_message_proc(HC_ACTION,PM_REMOVE,(LPARAM)&unrelated)==123 && unrelated.message==WM_KEYDOWN);

    fixture_reset();r=fixture_request();f.cancel_in_read=TRUE;
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CHANGED && f.reads==1 && !stamp.context && !tth_busy());
    fixture_reset();r=fixture_request();f.cancel_in_tail=TRUE;
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CHANGED && f.reads==1 && !stamp.context && !tth_busy());
    fixture_reset();r=fixture_request();f.tail_ms=51;
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_BUSY && !stamp.context && !tth_busy());
    fixture_reset();r=fixture_request();f.read_ms=500;
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_BUSY && f.reads==1 && !stamp.context && !tth_busy());
    fixture_reset();r=fixture_request();f.read_result=TT_VALIDATION_BUSY;
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_BUSY && !stamp.context && !tth_busy());
    fixture_reset();r=fixture_request();f.read_result=TT_VALIDATION_CHANGED;
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CHANGED && !stamp.context && !tth_busy());
    fixture_reset();r=fixture_request();f.context_zero=TRUE;
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_BUSY && !stamp.context && !tth_busy());

    unsigned after_modes[]={F_PAUSE_AFTER,F_GENERATION_AFTER,F_OLD_AFTER};
    for(unsigned i=0;i<sizeof(after_modes)/sizeof(after_modes[0]);++i) {
        fixture_reset();r=fixture_request();f.mode=after_modes[i];
        CHECK(tth_read(&r,&stamp)==(after_modes[i]==F_OLD_AFTER?TT_VALIDATION_BUSY:TT_VALIDATION_CHANGED) &&
              !stamp.context && !tth_busy());
    }
    unsigned ack_modes[]={F_ACK_TOKEN,F_ACK_SERIAL};
    for(unsigned i=0;i<sizeof(ack_modes)/sizeof(ack_modes[0]);++i) {
        fixture_reset();r=fixture_request();f.mode=ack_modes[i];
        CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CHANGED && !stamp.context && tth_busy());
        /* Repair only the synthetic corruption, then discard the retained
         * old waiter. The API intentionally did not acknowledge another ID. */
        AcquireSRWLockExclusive(&tth_lock);
        tth_state.token=tth_token;tth_state.serial=tth_serial;tth_state.waiter=FALSE;tth_state.cancelled=TRUE;
        ReleaseSRWLockExclusive(&tth_lock);CHECK(!tth_busy());
    }

    fixture_reset();r=fixture_request();r.deadline_tick=fixture_tick();
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_BUSY && !f.posts);
    r=fixture_request();++r.deadline_tick;
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CHANGED && !f.posts);
    fixture_thread=f.target;r=fixture_request();
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CHANGED && !f.posts);fixture_thread=200;
    r=fixture_request();r.resident=FALSE;
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CHANGED && !f.posts);
    fixture_reset();InterlockedExchange(&f.clock,(LONG)0xFFFFFF00u);r=fixture_request();
    CHECK(tth_remaining(r.deadline_tick,fixture_tick())==500u && tth_read(&r,&stamp)==TT_VALIDATION_CURRENT);
    TthStamp wrapped={0x10000u,1,0xFFFFFFF0u};CHECK(tth_stamp_fresh(&wrapped,0x10u) && !tth_stamp_fresh(&wrapped,0x30u));

    for(unsigned i=0;i<10u;++i) {
        fixture_reset();r=fixture_request();
        switch(i) {
        case 0:f.foreground=NULL;break;case 1:f.focus=NULL;break;
        case 2:f.capture=f.window;break;case 3:f.owner=f.window;break;
        case 4:f.gui_flags=GUI_SYSTEMMENUMODE;break;case 5:f.enabled=FALSE;break;
        case 6:f.visible=FALSE;break;case 7:++f.pid;break;
        case 8:f.paused=1;break;default:++f.generation;break;
        }
        CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CHANGED && !f.posts && !f.reads && !tth_busy());
    }
    fixture_reset();r=fixture_request();f.module_ok=FALSE;
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CHANGED && !f.posts && !tth_busy());
    fixture_reset();r=fixture_request();f.post_ok=FALSE;
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CHANGED && f.posts==1 && !f.reads && !tth_busy());

    fixture_reset();r=fixture_request();f.raise_in_read=TRUE;
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CHANGED && tth_atomic(&tth_disabled) && !tth_busy());
    f.raise_in_read=FALSE;r=fixture_request();
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CHANGED && f.reads==1 && f.posts==1);
    tth_stop();CHECK(f.unhooks==1 && !tth_busy());

    fixture_reset();r=fixture_request();f.mode=F_TIMEOUT;
    CHECK(tth_read(&r,&stamp)==TT_VALIDATION_BUSY && tth_busy());tth_cancel();tth_stop();
    CHECK(tth_busy() && !f.unhooks);fixture_drain();CHECK(f.unhooks==1 && !f.reads);
    r=fixture_request();CHECK(tth_read(&r,&stamp)==TT_VALIDATION_CHANGED && f.posts==1);
    if(tth_event)CloseHandle(tth_event);
    printf("tooltip_hwnd_read: %lu checks, %lu failures (synthetic routing only)\n",
           (unsigned long)tth_atomic(&checks),(unsigned long)tth_atomic(&failures));
    return failures?1:0;
}

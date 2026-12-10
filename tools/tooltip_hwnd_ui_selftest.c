/* Synthetic Win32 routing/lifecycle only. No visible HWND, real focus,
 * game process, speech or native game method. Own events and one blocked
 * own test thread exercise timeout while an own operation is executing. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../native/tooltip_document.h"
enum {F_NORMAL,F_TIMEOUT,F_WRONG_TOKEN,F_WRONG_SERIAL,F_WRONG_THREAD,F_BLOCK,
      F_PAUSE_AFTER,F_GENERATION_AFTER,F_EXPIRE_AFTER,F_ACK_TOKEN,F_ACK_SERIAL,
      F_WAIT_FAILED,F_REQUEST_COPY};
typedef struct Fixture {
    HWND window,foreground,focus,capture,owner,menu,move,active;HMODULE module;HOOKPROC hook;
    MSG message;volatile LONG clock,paused,generation;DWORD gui_flags,pid;
    DWORD target;BOOL visible,enabled,valid,has_message,post_ok,module_ok,hook_ok,gui_ok;
    unsigned mode,runs,posts,signals,tail_depth,tail_checks,unhooks,mutations;
    unsigned tail_nested,tail_ms,run_ms;
    BOOL cancel_in_run,cancel_in_tail,busy_in_run,raise_in_run,raise_in_tail;
    BOOL stop_in_run,pause_in_run,generation_in_run,reenter_in_run;
    BOOL focus_in_tail,guard_wrong_thread;
    TtResult run_result;TtValidation closing_guard;
    void *worker_request;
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
    if(thread!=f.target || !f.gui_ok)return FALSE;
    info->hwndActive=f.active;info->hwndFocus=f.focus;info->hwndCapture=f.capture;
    info->hwndMenuOwner=f.menu;info->hwndMoveSize=f.move;info->flags=f.gui_flags;return TRUE;
}
static BOOL WINAPI fixture_module(DWORD flags,LPCWSTR address,HMODULE *module) {
    (void)flags;(void)address;*module=f.module_ok?f.module:NULL;return f.module_ok;
}
static UINT WINAPI fixture_register(LPCWSTR name) {(void)name;return 0xC178u;}
static HHOOK WINAPI fixture_hook(int kind,HOOKPROC hook,HINSTANCE module,DWORD thread) {
    if(kind!=WH_GETMESSAGE || module!=f.module || thread!=f.target || !f.hook_ok)return NULL;
    f.hook=hook;return (HHOOK)(uintptr_t)0x4445u;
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
#include "../native/tooltip_hwnd_ui.inc"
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
    if(event==thu_event) {++f.signals;CHECK(thu_atomic(&thu_callbacks)==0 && f.tail_depth==0 && thu_state.phase==THU_DONE);}
    return SetEvent(event);
}
static LRESULT WINAPI fixture_next(HHOOK hook,int code,WPARAM removed,LPARAM data) {
    (void)hook;(void)code;(void)removed;(void)data;++f.tail_depth;
    if(thu_atomic(&thu_callbacks)) {
        ++f.tail_checks;CHECK(WaitForSingleObject(thu_event,0)==WAIT_TIMEOUT);
        if(thu_state.phase==THU_DONE)CHECK(thu_guard()==TT_VALIDATION_CHANGED);
        if(f.tail_nested) {
            f.tail_nested=0;MSG stale={0};stale.hwnd=f.window;stale.message=thu_message;
            stale.wParam=thu_state.token;stale.lParam=(LPARAM)thu_state.serial;
            (void)thu_message_proc(HC_ACTION,PM_REMOVE,(LPARAM)&stale);CHECK(stale.message==WM_NULL);
        }
        if(f.cancel_in_tail)thu_cancel();
        if(f.focus_in_tail)f.focus=NULL;
        if(f.tail_ms) {InterlockedExchangeAdd(&f.clock,(LONG)f.tail_ms);f.tail_ms=0;}
    }
    --f.tail_depth;
    if(f.raise_in_tail)RaiseException(0xE0123457u,0,0,NULL);
    return 123;
}
static void fixture_deliver(unsigned mode) {
    MSG message=f.message;DWORD previous=fixture_thread;f.has_message=FALSE;
    fixture_thread=mode==F_WRONG_THREAD?f.target+1u:f.target;
    if(mode==F_WRONG_TOKEN)++message.wParam;
    if(mode==F_WRONG_SERIAL)++message.lParam;
    LRESULT result=thu_message_proc(HC_ACTION,PM_REMOVE,(LPARAM)&message);
    CHECK(result==123 && message.message==WM_NULL);fixture_thread=previous;
}
static DWORD WINAPI fixture_deliver_thread(void *opaque) {(void)opaque;fixture_deliver(F_NORMAL);return 0;}
static DWORD WINAPI fixture_wait(HANDLE event,DWORD timeout) {
    CHECK(timeout>0u && timeout<=THU_WAIT_MS && event==thu_event);
    if(f.mode==F_TIMEOUT || f.mode==F_WAIT_FAILED) {
        InterlockedExchangeAdd(&f.clock,(LONG)timeout);return f.mode==F_TIMEOUT?WAIT_TIMEOUT:WAIT_FAILED;
    }
    if(f.mode==F_BLOCK) {
        f.thread_handle=CreateThread(NULL,0,fixture_deliver_thread,NULL,0,NULL);
        CHECK(f.thread_handle!=NULL && WaitForSingleObject(f.entered,1000)==WAIT_OBJECT_0);
        CHECK(thu_state.phase==THU_EXECUTING && thu_busy() && f.mutations==1u);
        InterlockedExchangeAdd(&f.clock,(LONG)timeout);return WAIT_TIMEOUT;
    }
    if(f.mode==F_REQUEST_COPY)ZeroMemory(f.worker_request,sizeof(ThuRequest));
    fixture_deliver(f.mode);
    if(f.mode==F_PAUSE_AFTER)InterlockedExchange(&f.paused,1);
    if(f.mode==F_GENERATION_AFTER)InterlockedIncrement(&f.generation);
    if(f.mode==F_EXPIRE_AFTER)InterlockedExchangeAdd(&f.clock,500);
    if(f.mode==F_ACK_TOKEN)++thu_state.token;
    if(f.mode==F_ACK_SERIAL)++thu_state.serial;
    DWORD result=WaitForSingleObject(event,0);
    if(result==WAIT_TIMEOUT)InterlockedExchangeAdd(&f.clock,(LONG)timeout);
    return result;
}
static TtResult fixture_run(void *opaque) {
    CHECK(opaque==&f && fixture_thread==f.target && thu_state.phase==THU_EXECUTING);
    CHECK(WaitForSingleObject(thu_event,0)==WAIT_TIMEOUT && thu_guard()==TT_VALIDATION_CURRENT);++f.runs;
    f.busy_in_run=thu_busy();++f.mutations;
    if(f.guard_wrong_thread) {
        DWORD previous=fixture_thread;fixture_thread=f.target+1u;
        CHECK(thu_guard()==TT_VALIDATION_CHANGED);fixture_thread=previous;
    }
    if(f.reenter_in_run) {
        MSG nested=f.message;(void)thu_message_proc(HC_ACTION,PM_REMOVE,(LPARAM)&nested);
        CHECK(nested.message==WM_NULL && f.runs==1u && thu_guard()==TT_VALIDATION_CURRENT);
    }
    if(f.cancel_in_run)thu_cancel();
    if(f.stop_in_run)thu_stop();
    if(f.pause_in_run)InterlockedExchange(&f.paused,1);
    if(f.generation_in_run)InterlockedIncrement(&f.generation);
    if(f.mode==F_BLOCK) {SetEvent(f.entered);CHECK(WaitForSingleObject(f.release,2000)==WAIT_OBJECT_0);}
    if(f.raise_in_run)RaiseException(0xE0123456u,0,0,NULL);
    InterlockedExchangeAdd(&f.clock,(LONG)f.run_ms);
    f.closing_guard=thu_guard();
    if(f.closing_guard==TT_VALIDATION_CURRENT)++f.mutations;
    return f.run_result;
}
/* Test-only reset of synthetic state between independent scenarios.
 * Production exposes no restart, un-disable or reset-while-busy API. */
static void fixture_reset(void) {
    CHECK(!thu_busy());
    ZeroMemory(&thu_state,sizeof(thu_state));thu_hook=NULL;thu_window=NULL;thu_thread=0;
    InterlockedExchange(&thu_stopping,0);InterlockedExchange(&thu_disabled,0);
    ZeroMemory(&f,sizeof(f));fixture_thread=200;
    f.window=(HWND)(uintptr_t)0x2211u;f.foreground=f.focus=f.active=f.window;
    f.module=GetModuleHandleW(NULL);f.target=100;f.pid=GetCurrentProcessId();
    f.valid=f.visible=f.enabled=f.post_ok=f.module_ok=f.hook_ok=f.gui_ok=TRUE;
    f.generation=3;f.clock=1000;f.run_result=TT_OK;
    CHECK(thu_guard()==TT_VALIDATION_CHANGED);
}
static ThuRequest fixture_request(void) {
    ThuRequest r={0};r.module=f.module;r.window=f.window;r.thread=f.target;
    r.deadline_tick=fixture_tick()+500u;r.generation=3;r.paused=&f.paused;
    r.generation_state=&f.generation;r.run=fixture_run;r.opaque=&f;r.resident=TRUE;return r;
}
static void fixture_drain(void) {
    fixture_deliver(F_NORMAL);CHECK(!thu_busy() && thu_state.phase==THU_IDLE);
}
int main(void) {
    ThuRequest r;TtResult out;
    fixture_reset();r=fixture_request();
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CURRENT && out==TT_OK);
    CHECK(f.runs==1 && f.posts==1 && f.signals==1 && f.busy_in_run && f.mutations==2 && !thu_busy());
    CHECK(f.tail_checks==1 && !thu_atomic(&thu_callbacks) && thu_guard()==TT_VALIDATION_CHANGED);
    r=fixture_request();f.run_result=TT_PENDING;CHECK(thu_run(&r,&out)==TT_VALIDATION_CURRENT && out==TT_PENDING && f.runs==2);
    r=fixture_request();f.run_result=TT_SPEECH_FAILED;CHECK(thu_run(&r,&out)==TT_VALIDATION_CURRENT && out==TT_SPEECH_FAILED);

    fixture_reset();r=fixture_request();f.mode=F_TIMEOUT;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_BUSY && out==TT_INVALID && thu_busy());
    CHECK(thu_state.phase==THU_QUEUED && !thu_state.waiter && thu_state.cancelled && !f.runs);
    r=fixture_request();CHECK(thu_run(&r,&out)==TT_VALIDATION_BUSY && f.posts==1);
    out=TT_CLOSED;fixture_drain();CHECK(!f.runs && out==TT_CLOSED);
    f.mode=F_NORMAL;r=fixture_request();CHECK(thu_run(&r,&out)==TT_VALIDATION_CURRENT && f.runs==1);

    fixture_reset();r=fixture_request();f.mode=F_BLOCK;
    f.entered=CreateEventW(NULL,TRUE,FALSE,NULL);f.release=CreateEventW(NULL,TRUE,FALSE,NULL);
    CHECK(f.entered && f.release);
    CHECK(thu_run(&r,&out)==TT_VALIDATION_BUSY && thu_busy() && out==TT_INVALID);
    CHECK(thu_state.phase==THU_EXECUTING && thu_state.cancelled && !thu_state.waiter && f.signals==0);
    r=fixture_request();CHECK(thu_run(&r,&out)==TT_VALIDATION_BUSY && f.posts==1);
    out=TT_CLOSED;SetEvent(f.release);CHECK(WaitForSingleObject(f.thread_handle,2000)==WAIT_OBJECT_0);
    CHECK(!thu_busy() && f.runs==1 && f.signals==1 && f.mutations==1 && out==TT_CLOSED &&
          f.closing_guard==TT_VALIDATION_CHANGED);
    CloseHandle(f.thread_handle);CloseHandle(f.entered);CloseHandle(f.release);
    f.mode=F_NORMAL;r=fixture_request();CHECK(thu_run(&r,&out)==TT_VALIDATION_CURRENT && f.runs==2);

    unsigned bad_routes[]={F_WRONG_TOKEN,F_WRONG_SERIAL,F_WRONG_THREAD};
    for(unsigned i=0;i<sizeof(bad_routes)/sizeof(bad_routes[0]);++i) {
        fixture_reset();r=fixture_request();f.mode=bad_routes[i];
        CHECK(thu_run(&r,&out)==TT_VALIDATION_BUSY && out==TT_INVALID && !f.runs && thu_busy());fixture_drain();
    }
    fixture_reset();r=fixture_request();f.tail_nested=1;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CURRENT && f.runs==1 && f.signals==1 && f.tail_checks==2);
    fixture_reset();r=fixture_request();f.reenter_in_run=TRUE;f.guard_wrong_thread=TRUE;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CURRENT && f.runs==1 && f.signals==1 && f.tail_checks==2);
    MSG unrelated={0};unrelated.hwnd=(HWND)(uintptr_t)0x3300u;unrelated.message=thu_message;
    CHECK(thu_message_proc(HC_ACTION,PM_REMOVE,(LPARAM)&unrelated)==123 && unrelated.message==thu_message);
    unrelated.hwnd=f.window;unrelated.message=WM_KEYDOWN;
    CHECK(thu_message_proc(HC_ACTION,PM_REMOVE,(LPARAM)&unrelated)==123 && unrelated.message==WM_KEYDOWN);
    unrelated.message=thu_message;
    CHECK(thu_message_proc(HC_ACTION,PM_NOREMOVE,(LPARAM)&unrelated)==123 && unrelated.message==thu_message);
    CHECK(thu_message_proc(-1,PM_REMOVE,(LPARAM)&unrelated)==123 && unrelated.message==thu_message);

    fixture_reset();r=fixture_request();f.cancel_in_run=TRUE;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && f.runs==1 && out==TT_INVALID && !thu_busy() &&
          f.closing_guard==TT_VALIDATION_CHANGED && f.mutations==1);
    fixture_reset();r=fixture_request();f.cancel_in_tail=TRUE;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && f.runs==1 && out==TT_INVALID && !thu_busy());
    fixture_reset();r=fixture_request();f.focus_in_tail=TRUE;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && out==TT_INVALID && f.mutations==2 && !thu_busy());
    fixture_reset();r=fixture_request();f.tail_ms=500;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_BUSY && out==TT_INVALID && !thu_busy());
    fixture_reset();r=fixture_request();f.run_ms=500;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_BUSY && f.runs==1 && out==TT_INVALID && !thu_busy() &&
          f.closing_guard==TT_VALIDATION_BUSY && f.mutations==1);
    fixture_reset();r=fixture_request();f.pause_in_run=TRUE;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && out==TT_INVALID && f.closing_guard==TT_VALIDATION_CHANGED);
    fixture_reset();r=fixture_request();f.generation_in_run=TRUE;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && out==TT_INVALID && f.closing_guard==TT_VALIDATION_CHANGED);

    unsigned after_modes[]={F_PAUSE_AFTER,F_GENERATION_AFTER,F_EXPIRE_AFTER};
    for(unsigned i=0;i<sizeof(after_modes)/sizeof(after_modes[0]);++i) {
        fixture_reset();r=fixture_request();f.mode=after_modes[i];
        CHECK(thu_run(&r,&out)==(after_modes[i]==F_EXPIRE_AFTER?TT_VALIDATION_BUSY:TT_VALIDATION_CHANGED) &&
              out==TT_INVALID && !thu_busy());
    }
    unsigned ack_modes[]={F_ACK_TOKEN,F_ACK_SERIAL};
    for(unsigned i=0;i<sizeof(ack_modes)/sizeof(ack_modes[0]);++i) {
        fixture_reset();r=fixture_request();f.mode=ack_modes[i];
        CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && out==TT_INVALID && thu_busy());
        /* Repair only synthetic corruption. The API did not ACK another ID. */
        AcquireSRWLockExclusive(&thu_lock);
        thu_state.token=thu_token;thu_state.serial=thu_serial;thu_state.waiter=FALSE;thu_state.cancelled=TRUE;
        ReleaseSRWLockExclusive(&thu_lock);CHECK(!thu_busy());
    }
    fixture_reset();r=fixture_request();f.mode=F_REQUEST_COPY;f.worker_request=&r;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CURRENT && out==TT_OK && !r.opaque && f.runs==1);
    fixture_reset();r=fixture_request();f.mode=F_WAIT_FAILED;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && out==TT_INVALID && thu_busy());fixture_drain();CHECK(!f.runs);

    fixture_reset();r=fixture_request();r.deadline_tick=fixture_tick();
    CHECK(thu_run(&r,&out)==TT_VALIDATION_BUSY && !f.posts);
    r=fixture_request();++r.deadline_tick;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && !f.posts);
    fixture_thread=f.target;r=fixture_request();
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && !f.posts);fixture_thread=200;
    r=fixture_request();r.resident=FALSE;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && !f.posts);
    r=fixture_request();CHECK(thu_run(NULL,&out)==TT_VALIDATION_CHANGED && out==TT_INVALID);
    CHECK(thu_run(&r,NULL)==TT_VALIDATION_CHANGED && !f.posts);
    fixture_reset();InterlockedExchange(&f.clock,(LONG)0xFFFFFF00u);r=fixture_request();
    CHECK(thu_remaining(r.deadline_tick,fixture_tick())==500u && thu_run(&r,&out)==TT_VALIDATION_CURRENT);
    fixture_reset();r=fixture_request();r.deadline_tick=fixture_tick()+1u;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CURRENT && out==TT_OK);

    for(unsigned i=0;i<16u;++i) {
        fixture_reset();r=fixture_request();
        switch(i) {
        case 0:f.foreground=NULL;break;case 1:f.focus=NULL;break;
        case 2:f.capture=f.window;break;case 3:f.owner=f.window;break;
        case 4:f.gui_flags=GUI_SYSTEMMENUMODE;break;case 5:f.enabled=FALSE;break;
        case 6:f.visible=FALSE;break;case 7:++f.pid;break;
        case 8:f.paused=1;break;case 9:++f.generation;break;
        case 10:f.menu=f.window;break;case 11:f.move=f.window;break;
        case 12:f.active=NULL;break;case 13:f.gui_ok=FALSE;break;
        case 14:r.paused=NULL;break;default:r.generation_state=NULL;break;
        }
        CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && out==TT_INVALID && !f.posts && !f.runs && !thu_busy());
    }
    fixture_reset();r=fixture_request();f.module_ok=FALSE;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && !f.posts && !thu_busy());
    fixture_reset();r=fixture_request();f.hook_ok=FALSE;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && !f.posts && !thu_busy());
    fixture_reset();r=fixture_request();f.post_ok=FALSE;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && f.posts==1 && !f.runs && !thu_busy());

    fixture_reset();r=fixture_request();f.raise_in_run=TRUE;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && out==TT_INVALID && thu_atomic(&thu_disabled) && !thu_busy());
    f.raise_in_run=FALSE;r=fixture_request();
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && f.runs==1 && f.posts==1);
    thu_stop();CHECK(f.unhooks==1 && !thu_busy());

    fixture_reset();r=fixture_request();f.mode=F_TIMEOUT;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_BUSY && thu_busy());thu_cancel();thu_stop();
    CHECK(thu_busy() && !f.unhooks);fixture_drain();CHECK(f.unhooks==1 && !f.runs);
    r=fixture_request();CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && f.posts==1);
    fixture_reset();r=fixture_request();f.stop_in_run=TRUE;
    CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && f.runs==1 && f.mutations==1 && !thu_busy() && f.unhooks==1);
    r=fixture_request();CHECK(thu_run(&r,&out)==TT_VALIDATION_CHANGED && f.posts==1);

    /* A foreign hook-chain SEH cannot publish ACK or release borrowed state
     * before its __finally. The outer fixture catches only that injected SEH. */
    fixture_reset();r=fixture_request();f.raise_in_tail=TRUE;
    __try {(void)thu_run(&r,&out);CHECK(FALSE);}
    __except(EXCEPTION_EXECUTE_HANDLER) {CHECK(thu_atomic(&thu_disabled) && !thu_atomic(&thu_callbacks) &&
        thu_state.phase==THU_DONE && thu_state.waiter && out==TT_INVALID);}
    CHECK(thu_busy());
    AcquireSRWLockExclusive(&thu_lock);thu_state.waiter=FALSE;ReleaseSRWLockExclusive(&thu_lock);
    CHECK(!thu_busy());thu_stop();
    if(thu_event)CloseHandle(thu_event);
    printf("tooltip_hwnd_ui: %lu checks, %lu failures (synthetic routing only)\n",
           (unsigned long)thu_atomic(&checks),(unsigned long)thu_atomic(&failures));
    return failures?1:0;
}

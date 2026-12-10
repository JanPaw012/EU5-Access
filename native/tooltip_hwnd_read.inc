#ifndef EU5ACCESS_TOOLTIP_HWND_READ
#define EU5ACCESS_TOOLTIP_HWND_READ
/* One synchronous, read-only saved-frame validation on the actual HWND
 * thread. Include after TtValidation. No tooltip actor, native game method,
 * modifier policy, helper thread or new time budget is used here.
 *
 * One worker owns tth_read. read/opaque and every referenced document,
 * reader and adapter remain resident and immutable until !tth_busy(), also
 * after timeout/cancel/stop. Only our resident mailbox reaches the callback;
 * neither the request nor the worker's output buffer is retained.
 * read must itself prove Tto/source/cache/frontier and fill a closing stamp.
 * After CURRENT the caller immediately checks live ctx168 OFF/frame equal
 * and stamp age <=50 ms before using content. This bridge is not that proof.
 */
#include <windows.h>
#include <stdint.h>
#include <string.h>

#define TTH_WAIT_MS 500u
#define TTH_STAMP_MS 50u
typedef struct TthStamp {uintptr_t context;uint16_t frame;DWORD tick;} TthStamp;
typedef struct TthReadRequest {
    HMODULE module;HWND window;DWORD thread,deadline_tick;LONG generation;
    volatile LONG *paused,*generation_state;
    TtValidation (*read)(void *,TthStamp *);
    void *opaque;BOOL resident;
} TthReadRequest;
enum {TTH_IDLE,TTH_QUEUED,TTH_EXECUTING,TTH_DONE};
typedef struct TthReadState {
    TthReadRequest request;TthStamp stamp;TtValidation result;
    ULONG_PTR token,serial;unsigned phase;
    BOOL cancelled,waiter;
} TthReadState;
static SRWLOCK tth_lock=SRWLOCK_INIT;
static TthReadState tth_state;
static HHOOK tth_hook;
static HANDLE tth_event;
static HWND tth_window;
static DWORD tth_thread;
static UINT tth_message;
static ULONG_PTR tth_token,tth_serial;
static volatile LONG tth_callbacks,tth_stopping,tth_disabled;

static LONG tth_atomic(volatile LONG *p) {return p?InterlockedCompareExchange(p,0,0):0;}
static DWORD tth_remaining(DWORD deadline,DWORD now) {
    LONG remaining=(LONG)(deadline-now);return remaining>0?(DWORD)remaining:0u;
}
static BOOL tth_stamp_fresh(const TthStamp *stamp,DWORD now) {
    return stamp && stamp->context && (DWORD)(now-stamp->tick)<=TTH_STAMP_MS;
}
static BOOL tth_window_current(const TthReadRequest *r) {
    DWORD pid=0;GUITHREADINFO info={0};info.cbSize=sizeof(info);
    return r->window && r->thread && IsWindow(r->window) && IsWindowVisible(r->window) &&
        IsWindowEnabled(r->window) && GetForegroundWindow()==r->window &&
        !GetWindow(r->window,GW_OWNER) &&
        GetWindowThreadProcessId(r->window,&pid)==r->thread && pid==GetCurrentProcessId() &&
        GetGUIThreadInfo(r->thread,&info) && info.hwndActive==r->window &&
        info.hwndFocus==r->window && !info.hwndCapture && !info.hwndMenuOwner &&
        !info.hwndMoveSize && !(info.flags&(GUI_INMENUMODE|GUI_INMOVESIZE|
                                           GUI_POPUPMENUMODE|GUI_SYSTEMMENUMODE));
}
static TtValidation tth_environment(const TthReadRequest *r,BOOL actor) {
    if(tth_atomic(&tth_stopping) || tth_atomic(&tth_disabled) || !r->paused ||
       tth_atomic(r->paused) || !r->generation_state ||
       tth_atomic(r->generation_state)!=r->generation ||
       (actor && GetCurrentThreadId()!=r->thread) || !tth_window_current(r))return TT_VALIDATION_CHANGED;
    return tth_remaining(r->deadline_tick,GetTickCount())?TT_VALIDATION_CURRENT:TT_VALIDATION_BUSY;
}
/* Exclusive lock held. An abandoned completion can be discarded only after
 * the complete hook chain has released the borrowed request. */
static void tth_reap_locked(void) {
    if(tth_state.phase==TTH_DONE && !tth_state.waiter && !tth_atomic(&tth_callbacks))
        SecureZeroMemory(&tth_state,sizeof(tth_state));
}
static void tth_detach_stopped(void) {
    HHOOK hook=NULL;if(!tth_atomic(&tth_stopping))return;
    AcquireSRWLockExclusive(&tth_lock);tth_reap_locked();
    if(tth_state.phase==TTH_IDLE && !tth_atomic(&tth_callbacks)) {hook=tth_hook;tth_hook=NULL;}
    ReleaseSRWLockExclusive(&tth_lock);if(hook)UnhookWindowsHookEx(hook);
}
static LRESULT CALLBACK tth_message_proc(int code,WPARAM removed,LPARAM data) {
    MSG *message=(MSG *)data;BOOL owned=FALSE,execute=FALSE;
    if(code==HC_ACTION && removed==PM_REMOVE && message &&
       message->message==tth_message && message->hwnd==tth_window) {
        ULONG_PTR token=message->wParam,serial=(ULONG_PTR)message->lParam;
        message->message=WM_NULL;message->wParam=0;message->lParam=0;
        InterlockedIncrement(&tth_callbacks);owned=TRUE;
        AcquireSRWLockExclusive(&tth_lock);
        if(tth_state.phase==TTH_QUEUED && token==tth_state.token && serial==tth_state.serial &&
           GetCurrentThreadId()==tth_thread) {
            TtValidation environment=tth_environment(&tth_state.request,TRUE);
            if(!tth_state.cancelled && environment==TT_VALIDATION_CURRENT) {
                tth_state.phase=TTH_EXECUTING;execute=TRUE;
            } else {
                tth_state.result=tth_state.cancelled?TT_VALIDATION_CHANGED:environment;
                tth_state.phase=TTH_DONE;
            }
        }
        ReleaseSRWLockExclusive(&tth_lock);
        if(execute) {
            TthStamp stamp={0};TtValidation result=TT_VALIDATION_CHANGED;
            __try {result=tth_state.request.read(tth_state.request.opaque,&stamp);}
            __except(EXCEPTION_EXECUTE_HANDLER) {InterlockedExchange(&tth_disabled,1);}
            AcquireSRWLockExclusive(&tth_lock);
            TtValidation environment=tth_environment(&tth_state.request,TRUE);
            if(tth_state.cancelled)result=TT_VALIDATION_CHANGED;
            else if(environment!=TT_VALIDATION_CURRENT)result=environment;
            else if(result!=TT_VALIDATION_CURRENT && result!=TT_VALIDATION_BUSY)
                result=TT_VALIDATION_CHANGED;
            else if(result==TT_VALIDATION_CURRENT && !tth_stamp_fresh(&stamp,GetTickCount()))
                result=TT_VALIDATION_BUSY;
            tth_state.result=result;
            if(result==TT_VALIDATION_CURRENT)tth_state.stamp=stamp;
            tth_state.phase=TTH_DONE;
            ReleaseSRWLockExclusive(&tth_lock);
        }
    }
    LRESULT next=0;BOOL returned=FALSE;
    __try {next=CallNextHookEx(NULL,code,removed,data);returned=TRUE;}
    __finally {
        if(owned) {
            AcquireSRWLockExclusive(&tth_lock);
            if(!returned) {InterlockedExchange(&tth_disabled,1);tth_state.cancelled=TRUE;
                if(tth_state.phase!=TTH_IDLE) {tth_state.result=TT_VALIDATION_CHANGED;tth_state.phase=TTH_DONE;}}
            InterlockedDecrement(&tth_callbacks);
            if(tth_state.phase==TTH_DONE && !tth_atomic(&tth_callbacks)) {
                TtValidation environment=tth_environment(&tth_state.request,TRUE);
                if(tth_state.cancelled)tth_state.result=TT_VALIDATION_CHANGED;
                else if(environment!=TT_VALIDATION_CURRENT)tth_state.result=environment;
                else if(tth_state.result==TT_VALIDATION_CURRENT &&
                        !tth_stamp_fresh(&tth_state.stamp,GetTickCount()))tth_state.result=TT_VALIDATION_BUSY;
                if(tth_state.result!=TT_VALIDATION_CURRENT)SecureZeroMemory(&tth_state.stamp,sizeof(tth_state.stamp));
                /* No result is observable before the full chain and count0. */
                SetEvent(tth_event);
                tth_reap_locked();
            }
            ReleaseSRWLockExclusive(&tth_lock);tth_detach_stopped();
        }
    }
    return next;
}
static BOOL tth_busy(void) {
    BOOL busy;AcquireSRWLockExclusive(&tth_lock);tth_reap_locked();
    busy=tth_state.phase!=TTH_IDLE || tth_atomic(&tth_callbacks)!=0;
    ReleaseSRWLockExclusive(&tth_lock);tth_detach_stopped();return busy;
}
static void tth_cancel(void) {
    AcquireSRWLockExclusive(&tth_lock);
    if(tth_state.phase!=TTH_IDLE)tth_state.cancelled=TRUE;
    ReleaseSRWLockExclusive(&tth_lock);
}
static void tth_stop(void) {
    InterlockedExchange(&tth_stopping,1);tth_cancel();tth_detach_stopped();
}
static TtValidation tth_read(const TthReadRequest *request,TthStamp *out) {
    if(out)SecureZeroMemory(out,sizeof(*out));
    if(!request || !out || !request->module || !request->window || !request->thread ||
       !request->read || !request->resident || !request->opaque ||
       GetCurrentThreadId()==request->thread)return TT_VALIDATION_CHANGED;
    TthReadRequest r=*request;DWORD remaining=tth_remaining(r.deadline_tick,GetTickCount());
    if(!remaining)return TT_VALIDATION_BUSY;
    if(remaining>TTH_WAIT_MS)return TT_VALIDATION_CHANGED;
    TtValidation result=tth_environment(&r,FALSE);
    if(result!=TT_VALIDATION_CURRENT)return result;
    AcquireSRWLockExclusive(&tth_lock);tth_reap_locked();
    if(tth_state.phase!=TTH_IDLE || tth_atomic(&tth_callbacks)) {
        ReleaseSRWLockExclusive(&tth_lock);return TT_VALIDATION_BUSY;
    }
    if(tth_hook && (tth_window!=r.window || tth_thread!=r.thread)) {
        ReleaseSRWLockExclusive(&tth_lock);return TT_VALIDATION_CHANGED;
    }
    if(!tth_event)tth_event=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!tth_event) {ReleaseSRWLockExclusive(&tth_lock);return TT_VALIDATION_CHANGED;}
    if(!tth_hook) {
        HMODULE actual=NULL,pinned=NULL;
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                              (LPCWSTR)(uintptr_t)&tth_message_proc,&actual) || actual!=r.module ||
           !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
                              (LPCWSTR)(uintptr_t)&tth_message_proc,&pinned) || pinned!=r.module) {
            ReleaseSRWLockExclusive(&tth_lock);return TT_VALIDATION_CHANGED;
        }
        tth_message=RegisterWindowMessageW(L"EU5Access.Tooltip.Validate.20261008.v1");
        if(!tth_message) {ReleaseSRWLockExclusive(&tth_lock);return TT_VALIDATION_CHANGED;}
        tth_window=r.window;tth_thread=r.thread;
        tth_hook=SetWindowsHookExW(WH_GETMESSAGE,tth_message_proc,r.module,r.thread);
        if(!tth_hook) {ReleaseSRWLockExclusive(&tth_lock);return TT_VALIDATION_CHANGED;}
    }
    result=tth_environment(&r,FALSE);
    if(result!=TT_VALIDATION_CURRENT || !ResetEvent(tth_event)) {
        ReleaseSRWLockExclusive(&tth_lock);return result==TT_VALIDATION_CURRENT?TT_VALIDATION_CHANGED:result;
    }
    SecureZeroMemory(&tth_state,sizeof(tth_state));tth_state.request=r;tth_state.waiter=TRUE;
    tth_state.result=TT_VALIDATION_BUSY;tth_state.phase=TTH_QUEUED;
    if(!++tth_token)++tth_token;if(!++tth_serial)++tth_serial;
    tth_state.token=tth_token;tth_state.serial=tth_serial;
    ULONG_PTR token=tth_state.token,serial=tth_state.serial;
    BOOL sent=PostMessageW(r.window,tth_message,tth_state.token,(LPARAM)tth_state.serial);
    if(!sent) {SecureZeroMemory(&tth_state,sizeof(tth_state));
        ReleaseSRWLockExclusive(&tth_lock);return TT_VALIDATION_CHANGED;}
    ReleaseSRWLockExclusive(&tth_lock);
    remaining=tth_remaining(r.deadline_tick,GetTickCount());
    DWORD waited=remaining?WaitForSingleObject(tth_event,remaining):WAIT_TIMEOUT;
    AcquireSRWLockExclusive(&tth_lock);
    /* Never acknowledge, cancel or reset a different resident request. */
    if(tth_state.token!=token || tth_state.serial!=serial) {
        ReleaseSRWLockExclusive(&tth_lock);return TT_VALIDATION_CHANGED;
    }
    result=TT_VALIDATION_BUSY;
    if(waited==WAIT_OBJECT_0 && tth_state.phase==TTH_DONE && !tth_atomic(&tth_callbacks)) {
        result=tth_state.cancelled?TT_VALIDATION_CHANGED:tth_state.result;
        TtValidation environment=tth_environment(&r,FALSE);
        if(!tth_state.cancelled && environment!=TT_VALIDATION_CURRENT)result=environment;
        else if(result==TT_VALIDATION_CURRENT && !tth_stamp_fresh(&tth_state.stamp,GetTickCount()))
            result=TT_VALIDATION_BUSY;
        if(result==TT_VALIDATION_CURRENT)*out=tth_state.stamp;
    } else {
        if(waited==WAIT_FAILED || tth_state.cancelled || tth_atomic(&tth_stopping) ||
           tth_atomic(&tth_disabled))result=TT_VALIDATION_CHANGED;
        tth_state.cancelled=TRUE;
    }
    tth_state.waiter=FALSE;tth_reap_locked();
    ReleaseSRWLockExclusive(&tth_lock);tth_detach_stopped();return result;
}
#endif

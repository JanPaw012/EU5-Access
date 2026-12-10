#ifndef EU5ACCESS_TOOLTIP_HWND_UI
#define EU5ACCESS_TOOLTIP_HWND_UI
/* One whole own-panel operation on the actual HWND thread. Include after
 * TtResult/TtValidation. This module never calls a game method or speech API.
 * run owns fresh source/document validation, own UI changes and private speech
 * within that callback; it must use thu_guard before each consequential use.
 * A successful transport ACK is not a document certificate for later use.
 *
 * One worker owns thu_run and must release every lock needed by run before
 * waiting. run must never wait for that worker. The request is copied, but
 * opaque and all referenced UI/source/document/module storage remain resident
 * and exclusively leased to run until !thu_busy(), including after timeout,
 * cancel, stop or SEH. A timeout cannot preempt run/RPC. No automatic replay or
 * rollback is performed here; the owner reconciles partial own UI after drain.
 * Neither a worker output buffer nor callback-local pointers are retained.
 */
#include <windows.h>
#include <stdint.h>
#include <string.h>

#define THU_WAIT_MS 500u
typedef struct ThuRequest {
    HMODULE module;HWND window;DWORD thread,deadline_tick;LONG generation;
    volatile LONG *paused,*generation_state;
    TtResult (*run)(void *);
    void *opaque;BOOL resident;
} ThuRequest;
enum {THU_IDLE,THU_QUEUED,THU_EXECUTING,THU_DONE};
typedef struct ThuState {
    ThuRequest request;TtResult operation;TtValidation result;
    ULONG_PTR token,serial;unsigned phase;
    BOOL cancelled,waiter;
} ThuState;
static SRWLOCK thu_lock=SRWLOCK_INIT;
static ThuState thu_state;
static HHOOK thu_hook;
static HANDLE thu_event;
static HWND thu_window;
static DWORD thu_thread;
static UINT thu_message;
static ULONG_PTR thu_token,thu_serial;
static volatile LONG thu_callbacks,thu_stopping,thu_disabled;

static LONG thu_atomic(volatile LONG *p) {return p?InterlockedCompareExchange(p,0,0):0;}
static DWORD thu_remaining(DWORD deadline,DWORD now) {
    LONG remaining=(LONG)(deadline-now);return remaining>0?(DWORD)remaining:0u;
}
static BOOL thu_window_current(const ThuRequest *r) {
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
static TtValidation thu_environment(const ThuRequest *r,BOOL actor) {
    if(thu_atomic(&thu_stopping) || thu_atomic(&thu_disabled) || !r->paused ||
       thu_atomic(r->paused) || !r->generation_state ||
       thu_atomic(r->generation_state)!=r->generation ||
       (actor && GetCurrentThreadId()!=r->thread) || !thu_window_current(r))return TT_VALIDATION_CHANGED;
    return thu_remaining(r->deadline_tick,GetTickCount())?TT_VALIDATION_CURRENT:TT_VALIDATION_BUSY;
}
/* Only the executing own operation on the actual HWND thread has a guard.
 * Reentrant messages do not grant a second operation or a durable lease. */
static TtValidation thu_guard(void) {
    TtValidation result=TT_VALIDATION_CHANGED;
    AcquireSRWLockExclusive(&thu_lock);
    if(thu_state.phase==THU_EXECUTING && thu_atomic(&thu_callbacks)>0 && !thu_state.cancelled)
        result=thu_environment(&thu_state.request,TRUE);
    ReleaseSRWLockExclusive(&thu_lock);return result;
}
/* Exclusive lock held. Discard a late result only after the complete hook
 * chain has released every callback borrowing this resident request. */
static void thu_reap_locked(void) {
    if(thu_state.phase==THU_DONE && !thu_state.waiter && !thu_atomic(&thu_callbacks))
        SecureZeroMemory(&thu_state,sizeof(thu_state));
}
static void thu_detach_stopped(void) {
    HHOOK hook=NULL;if(!thu_atomic(&thu_stopping))return;
    AcquireSRWLockExclusive(&thu_lock);thu_reap_locked();
    if(thu_state.phase==THU_IDLE && !thu_atomic(&thu_callbacks)) {hook=thu_hook;thu_hook=NULL;}
    ReleaseSRWLockExclusive(&thu_lock);if(hook)UnhookWindowsHookEx(hook);
}
static LRESULT CALLBACK thu_message_proc(int code,WPARAM removed,LPARAM data) {
    MSG *message=(MSG *)data;BOOL owned=FALSE,execute=FALSE;
    if(code==HC_ACTION && removed==PM_REMOVE && message &&
       message->message==thu_message && message->hwnd==thu_window) {
        ULONG_PTR token=message->wParam,serial=(ULONG_PTR)message->lParam;
        message->message=WM_NULL;message->wParam=0;message->lParam=0;
        InterlockedIncrement(&thu_callbacks);owned=TRUE;
        AcquireSRWLockExclusive(&thu_lock);
        if(thu_state.phase==THU_QUEUED && token==thu_state.token && serial==thu_state.serial &&
           GetCurrentThreadId()==thu_thread) {
            TtValidation environment=thu_environment(&thu_state.request,TRUE);
            if(!thu_state.cancelled && environment==TT_VALIDATION_CURRENT) {
                thu_state.phase=THU_EXECUTING;execute=TRUE;
            } else {
                thu_state.result=thu_state.cancelled?TT_VALIDATION_CHANGED:environment;
                thu_state.phase=THU_DONE;
            }
        }
        ReleaseSRWLockExclusive(&thu_lock);
        if(execute) {
            TtResult operation=TT_INVALID;TtValidation result=TT_VALIDATION_CHANGED;
            __try {
                result=thu_guard();
                if(result==TT_VALIDATION_CURRENT)operation=thu_state.request.run(thu_state.request.opaque);
            }
            __except(EXCEPTION_EXECUTE_HANDLER) {InterlockedExchange(&thu_disabled,1);}
            AcquireSRWLockExclusive(&thu_lock);
            TtValidation environment=thu_environment(&thu_state.request,TRUE);
            if(thu_state.cancelled)result=TT_VALIDATION_CHANGED;
            else if(environment!=TT_VALIDATION_CURRENT)result=environment;
            thu_state.result=result;
            if(result==TT_VALIDATION_CURRENT)thu_state.operation=operation;
            thu_state.phase=THU_DONE;
            ReleaseSRWLockExclusive(&thu_lock);
        }
    }
    LRESULT next=0;BOOL returned=FALSE;
    __try {next=CallNextHookEx(NULL,code,removed,data);returned=TRUE;}
    __finally {
        if(owned) {
            AcquireSRWLockExclusive(&thu_lock);
            if(!returned) {InterlockedExchange(&thu_disabled,1);thu_state.cancelled=TRUE;
                if(thu_state.phase!=THU_IDLE) {thu_state.result=TT_VALIDATION_CHANGED;thu_state.phase=THU_DONE;}}
            InterlockedDecrement(&thu_callbacks);
            if(thu_state.phase==THU_DONE && !thu_atomic(&thu_callbacks)) {
                TtValidation environment=thu_environment(&thu_state.request,TRUE);
                if(thu_state.cancelled)thu_state.result=TT_VALIDATION_CHANGED;
                else if(environment!=TT_VALIDATION_CURRENT)thu_state.result=environment;
                if(thu_state.result!=TT_VALIDATION_CURRENT)thu_state.operation=TT_INVALID;
                /* No ACK/event before CallNext has returned and count is 0. */
                SetEvent(thu_event);thu_reap_locked();
            }
            ReleaseSRWLockExclusive(&thu_lock);thu_detach_stopped();
        }
    }
    return next;
}
static BOOL thu_busy(void) {
    BOOL busy;AcquireSRWLockExclusive(&thu_lock);thu_reap_locked();
    busy=thu_state.phase!=THU_IDLE || thu_atomic(&thu_callbacks)!=0;
    ReleaseSRWLockExclusive(&thu_lock);thu_detach_stopped();return busy;
}
static void thu_cancel(void) {
    AcquireSRWLockExclusive(&thu_lock);
    if(thu_state.phase!=THU_IDLE)thu_state.cancelled=TRUE;
    ReleaseSRWLockExclusive(&thu_lock);
}
static void thu_stop(void) {
    InterlockedExchange(&thu_stopping,1);thu_cancel();thu_detach_stopped();
}
/* CURRENT means run completed within its lease; out carries its own TtResult,
 * including refusal/PENDING. BUSY/CHANGED never publish that operation result.
 * Original publication TTL must be applied by the caller before this call. */
static TtValidation thu_run(const ThuRequest *request,TtResult *out) {
    if(out)*out=TT_INVALID;
    if(!request || !out || !request->module || !request->window || !request->thread ||
       !request->run || !request->resident || !request->opaque ||
       GetCurrentThreadId()==request->thread)return TT_VALIDATION_CHANGED;
    ThuRequest r=*request;DWORD remaining=thu_remaining(r.deadline_tick,GetTickCount());
    if(!remaining)return TT_VALIDATION_BUSY;
    if(remaining>THU_WAIT_MS)return TT_VALIDATION_CHANGED;
    TtValidation result=thu_environment(&r,FALSE);
    if(result!=TT_VALIDATION_CURRENT)return result;
    AcquireSRWLockExclusive(&thu_lock);thu_reap_locked();
    if(thu_state.phase!=THU_IDLE || thu_atomic(&thu_callbacks)) {
        ReleaseSRWLockExclusive(&thu_lock);return TT_VALIDATION_BUSY;
    }
    if(thu_hook && (thu_window!=r.window || thu_thread!=r.thread)) {
        ReleaseSRWLockExclusive(&thu_lock);return TT_VALIDATION_CHANGED;
    }
    if(!thu_event)thu_event=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!thu_event) {ReleaseSRWLockExclusive(&thu_lock);return TT_VALIDATION_CHANGED;}
    if(!thu_hook) {
        HMODULE actual=NULL,pinned=NULL;
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                              (LPCWSTR)(uintptr_t)&thu_message_proc,&actual) || actual!=r.module ||
           !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
                              (LPCWSTR)(uintptr_t)&thu_message_proc,&pinned) || pinned!=r.module) {
            ReleaseSRWLockExclusive(&thu_lock);return TT_VALIDATION_CHANGED;
        }
        thu_message=RegisterWindowMessageW(L"EU5Access.Tooltip.OwnUi.20261009.v1");
        if(!thu_message) {ReleaseSRWLockExclusive(&thu_lock);return TT_VALIDATION_CHANGED;}
        thu_window=r.window;thu_thread=r.thread;
        thu_hook=SetWindowsHookExW(WH_GETMESSAGE,thu_message_proc,r.module,r.thread);
        if(!thu_hook) {ReleaseSRWLockExclusive(&thu_lock);return TT_VALIDATION_CHANGED;}
    }
    result=thu_environment(&r,FALSE);
    if(result!=TT_VALIDATION_CURRENT || !ResetEvent(thu_event)) {
        ReleaseSRWLockExclusive(&thu_lock);return result==TT_VALIDATION_CURRENT?TT_VALIDATION_CHANGED:result;
    }
    SecureZeroMemory(&thu_state,sizeof(thu_state));thu_state.request=r;thu_state.waiter=TRUE;
    thu_state.result=TT_VALIDATION_BUSY;thu_state.operation=TT_INVALID;thu_state.phase=THU_QUEUED;
    if(!++thu_token)++thu_token;if(!++thu_serial)++thu_serial;
    thu_state.token=thu_token;thu_state.serial=thu_serial;
    ULONG_PTR token=thu_state.token,serial=thu_state.serial;
    BOOL sent=PostMessageW(r.window,thu_message,thu_state.token,(LPARAM)thu_state.serial);
    if(!sent) {SecureZeroMemory(&thu_state,sizeof(thu_state));
        ReleaseSRWLockExclusive(&thu_lock);return TT_VALIDATION_CHANGED;}
    ReleaseSRWLockExclusive(&thu_lock);
    remaining=thu_remaining(r.deadline_tick,GetTickCount());
    DWORD waited=remaining?WaitForSingleObject(thu_event,remaining):WAIT_TIMEOUT;
    AcquireSRWLockExclusive(&thu_lock);
    /* Never acknowledge or cancel a different resident request. */
    if(thu_state.token!=token || thu_state.serial!=serial) {
        ReleaseSRWLockExclusive(&thu_lock);return TT_VALIDATION_CHANGED;
    }
    result=TT_VALIDATION_BUSY;
    if(waited==WAIT_OBJECT_0 && thu_state.phase==THU_DONE && !thu_atomic(&thu_callbacks)) {
        result=thu_state.cancelled?TT_VALIDATION_CHANGED:thu_state.result;
        TtValidation environment=thu_environment(&r,FALSE);
        if(!thu_state.cancelled && environment!=TT_VALIDATION_CURRENT)result=environment;
        if(result==TT_VALIDATION_CURRENT)*out=thu_state.operation;
    } else {
        if(waited==WAIT_FAILED || thu_state.cancelled || thu_atomic(&thu_stopping) ||
           thu_atomic(&thu_disabled))result=TT_VALIDATION_CHANGED;
        thu_state.cancelled=TRUE;
    }
    thu_state.waiter=FALSE;thu_reap_locked();
    ReleaseSRWLockExclusive(&thu_lock);thu_detach_stopped();return result;
}
#endif

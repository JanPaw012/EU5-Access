#ifndef EU5ACCESS_TOOLTIP_TRANSPORT
#define EU5ACCESS_TOOLTIP_TRANSPORT
/* One resident HWND actor, independent of ordinary activation transport.
 * Include after tooltip_engine.inc. No helper thread, speech, normal action,
 * target-memory write, retry or payload logging. Request/output storage and
 * this DLL remain resident after cancellation or UnhookWindowsHookEx.
 * The single worker owns start/poll/cancel/stop. TteOps.opaque and every
 * referenced adapter allocation must remain immutable while busy() is TRUE.
 * In particular TIMEOUT during EXECUTING/WAITING does not release ownership.
 * An optional step opaque is resident and is mutated only by its HWND step.
 * This seam does not enable a native phased engine or prove a GUI frame. */
#include <windows.h>
#include <stdint.h>
#include <string.h>

#define TT_TRANSPORT_DEADLINE_MS 500u
/* Input/queued requests still expire after 500 ms. A read that has actually
 * begun on HWND gets one bounded budget, never renewed by a guard or poll. */
#define TT_TRANSPORT_READ_MS 2000u
#define TT_TRANSPORT_PUBLICATION_MS (TT_TRANSPORT_DEADLINE_MS+TT_TRANSPORT_READ_MS)
#define TT_TRANSPORT_HEADER_LIMIT 16384u
typedef enum TtTransportKind { TT_TRANSPORT_ROOT,TT_TRANSPORT_NESTED } TtTransportKind;
typedef enum TtTransportResult {
    TT_TRANSPORT_PENDING,TT_TRANSPORT_COMPLETE,TT_TRANSPORT_REFUSED,
    TT_TRANSPORT_TIMEOUT,TT_TRANSPORT_CANCELLED,TT_TRANSPORT_FAULT,
    TT_TRANSPORT_STALE,TT_TRANSPORT_BUSY
} TtTransportResult;

typedef enum TtTransportStepResult {
    TT_STEP_YIELD,TT_STEP_FINISHED,TT_STEP_QUARANTINED
} TtTransportStepResult;
struct TtTransportRequest;
typedef struct TtTransportStepCall {
    /* No pointer in this call may escape the step. Native post-update
     * registrations/frontiers must use separately resident provider storage. */
    const struct TtTransportRequest *request;
    const TteOps *ops; /* Guarded, callback-local; never retain this pointer. */
    TteDocument *document;
    TteResult *engine_result; /* Terminal result, meaningful only on FINISHED. */
    /* PENDING means advance. Any other value is a latched abort; cleanup
     * must use its own ownership-only proof, never bypass these normal ops. */
    TtTransportResult abort_reason;
} TtTransportStepCall;
typedef TtTransportStepResult (*TtTransportStep)(void *,const TtTransportStepCall *);
typedef struct TtTransportRequest {
    HMODULE module;
    HWND window;
    DWORD thread,key_tick;
    LONG generation;
    uint64_t serial;
    TtTransportKind kind;
    TteSource source;
    uintptr_t actual_text;
    const char *raw_header;
    TteOps ops;
    /* Optional full source proof at actor entry and after native cleanup.
     * Internal boundaries still require fresh, narrow source_current reads. */
    BOOL (*source_proof)(void *,const TteSource *);
    BOOL opaque_resident;
    /* These point only to this DLL's resident state, never game memory. */
    volatile LONG *paused,*generation_state,*left_alt_physical;
    /* NULL preserves the synchronous path. On QUARANTINED the provider owns
     * permanent resident quarantine; no future cleanup may reference this
     * transport state. No worker dereferences or frees step_opaque. */
    TtTransportStep step;
    void *step_opaque;
    BOOL step_resident;
    /* Opt-in resident provider validates source before each operation/read.
     * Timer-only waiting must not perform another full source proof. */
    BOOL step_owns_source_validation;
} TtTransportRequest;

enum {TT_TRANSPORT_IDLE,TT_TRANSPORT_QUEUED,TT_TRANSPORT_EXECUTING,TT_TRANSPORT_DONE,
      TT_TRANSPORT_WAITING};
typedef struct TtTransportProfile {
    uint64_t source_calls,source_ticks,source_max_ticks,actor_ticks,chain_ticks,frequency;
    unsigned environment_reason,source_failure;
    uint64_t serial;
    unsigned engine_stage;
    BOOL valid,engine_stage_valid,expression_valid,boundary_valid;
    TteExpressionProfile expression;
    TteBoundaryProfile boundary;
} TtTransportProfile;
typedef struct TtTransportState {
    TtTransportRequest request;
    char header[TT_TRANSPORT_HEADER_LIMIT+1u];
    TteDocument document;
    TteResult engine_result;
    TtTransportResult result;
    ULONG_PTR token;
    unsigned phase;
    DWORD actor_tick;
    BOOL actor_started;
    BOOL wake_queued,abort_delivered,profile_started,profile_engine_entered,source_admitted;
    TtTransportResult abort_reason;
    TtTransportProfile profile;
} TtTransportState;
static SRWLOCK tt_transport_lock=SRWLOCK_INIT;
static TtTransportState tt_transport_state;
static HHOOK tt_transport_hook;
static HWND tt_transport_window;
static DWORD tt_transport_thread;
static UINT tt_transport_message;
static ULONG_PTR tt_transport_token;
static volatile LONG tt_transport_disabled,tt_transport_stopping;
static volatile LONG tt_transport_cancelled,tt_transport_callbacks;
/* First failed environment gate of the current resident request. Numeric
 * diagnostic only; it never changes acceptance or retries an operation. */
enum {TT_ENV_NONE,TT_ENV_FAULT,TT_ENV_STOP,TT_ENV_CANCEL,TT_ENV_INPUT_TIME,
      TT_ENV_READ_TIME,TT_ENV_PAUSE,TT_ENV_GENERATION,TT_ENV_THREAD,
      TT_ENV_WINDOW,TT_ENV_MODIFIERS};
static volatile LONG tt_transport_environment_reason;
static TtTransportProfile tt_transport_last_profile;
typedef struct TtTransportProgress {
    uint64_t serial;
    unsigned phase;
    LONG callbacks;
    BOOL actor_started,valid;
} TtTransportProgress;
/* Numeric observation only. Never wait behind the actor, read a provider,
 * validate a source or renew a clock. The callback count is the resident
 * transport hook count, including its tail; it is not an engine-call count. */
static BOOL tt_transport_progress_snapshot(uint64_t serial,TtTransportProgress *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!serial || !TryAcquireSRWLockShared(&tt_transport_lock))return FALSE;
    BOOL valid=FALSE;LONG callbacks=InterlockedCompareExchange(&tt_transport_callbacks,0,0);
    unsigned phase=tt_transport_state.phase;
    if(tt_transport_state.request.serial==serial && phase>TT_TRANSPORT_IDLE &&
       phase<=TT_TRANSPORT_WAITING && callbacks>=0) {
        out->serial=serial;out->phase=phase;out->callbacks=callbacks;
        out->actor_started=tt_transport_state.actor_started!=FALSE;out->valid=TRUE;valid=TRUE;
    }
    ReleaseSRWLockShared(&tt_transport_lock);return valid;
}
/* Numeric telemetry only. A snapshot is never read permission or ownership.
 * The callback captures its globals before CallNextHookEx; the worker only
 * publishes that resident copy after DONE/callback0. No busy/draining actor
 * may expose an earlier request's completed profile. */
static BOOL tt_transport_profile_snapshot(uint64_t serial,TtTransportProfile *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    BOOL valid=FALSE;AcquireSRWLockShared(&tt_transport_lock);
    if(serial && tt_transport_state.phase==TT_TRANSPORT_IDLE &&
       !InterlockedCompareExchange(&tt_transport_callbacks,0,0) &&
       tt_transport_last_profile.valid && tt_transport_last_profile.serial==serial) {
        *out=tt_transport_last_profile;valid=TRUE;
    }
    ReleaseSRWLockShared(&tt_transport_lock);return valid;
}
/* A pre-engine refusal must not inherit the old native stage. This reset
 * precedes only the first actual engine/provider advance of this request,
 * never an abort-only step, and does not affect a guard or its clocks. */
static void tt_transport_profile_enter(TtTransportState *state) {
    if(!state->profile_engine_entered) {
        InterlockedExchange(&tte_native_stage,0);state->profile_engine_entered=TRUE;
    }
}
static void tt_transport_profile_capture(TtTransportState *state) {
    TtTransportProfile *profile=&state->profile;
    profile->valid=state->profile_started && profile->frequency!=0;
    profile->serial=profile->valid?state->request.serial:0;
    profile->engine_stage=0;profile->engine_stage_valid=FALSE;
    profile->expression_valid=profile->boundary_valid=FALSE;
    ZeroMemory(&profile->expression,sizeof(profile->expression));
    ZeroMemory(&profile->boundary,sizeof(profile->boundary));
    if(profile->valid && state->profile_engine_entered) {
        LONG stage=InterlockedCompareExchange(&tte_native_stage,0,0);
        if(stage>0){profile->engine_stage=(unsigned)stage;profile->engine_stage_valid=TRUE;}
        profile->expression_valid=tte_expression_profile_snapshot(&profile->expression);
        profile->boundary_valid=tte_boundary_profile_snapshot(&profile->boundary);
    }
}
static TtTransportResult tt_transport_fail(TtTransportResult result,LONG reason) {
    InterlockedCompareExchange(&tt_transport_environment_reason,reason,0);return result;
}
/* Caller holds the exclusive lock. Aborts never renew time or end a live
 * stepped transaction. A hardware fault outranks a previously latched abort. */
static void tt_transport_step_abort_locked(TtTransportResult reason) {
    if(reason==TT_TRANSPORT_PENDING || reason==TT_TRANSPORT_COMPLETE || reason==TT_TRANSPORT_BUSY)return;
    if(tt_transport_state.abort_reason==TT_TRANSPORT_PENDING || reason==TT_TRANSPORT_FAULT)
        tt_transport_state.abort_reason=reason;
    tt_transport_state.result=tt_transport_state.abort_reason;
    InterlockedExchange(&tt_transport_cancelled,1);
}
static void tt_transport_step_abort(TtTransportResult reason) {
    AcquireSRWLockExclusive(&tt_transport_lock);tt_transport_step_abort_locked(reason);
    ReleaseSRWLockExclusive(&tt_transport_lock);
}
static TtTransportResult tt_transport_step_abort_reason(void) {
    TtTransportResult reason;AcquireSRWLockShared(&tt_transport_lock);
    reason=tt_transport_state.abort_reason;ReleaseSRWLockShared(&tt_transport_lock);return reason;
}

static uint64_t tt_transport_clock(void) {
    LARGE_INTEGER now;return QueryPerformanceCounter(&now)?(uint64_t)now.QuadPart:0;
}
static uint64_t tt_transport_microseconds(uint64_t ticks,uint64_t frequency) {
    return frequency?ticks*1000000u/frequency:0;
}

static LONG tt_transport_atomic(const volatile LONG *value) {
    return value?InterlockedCompareExchange((volatile LONG *)value,0,0):0;
}
static BOOL tt_transport_window_current(const TtTransportRequest *request) {
    DWORD pid=0;GUITHREADINFO info={0};info.cbSize=sizeof(info);
    return request->window && request->thread && IsWindow(request->window) &&
        GetForegroundWindow()==request->window && !GetWindow(request->window,GW_OWNER) &&
        GetWindowThreadProcessId(request->window,&pid)==request->thread && pid==GetCurrentProcessId() &&
        GetGUIThreadInfo(request->thread,&info) && info.hwndActive==request->window &&
        info.hwndFocus==request->window && !info.hwndCapture && !info.hwndMenuOwner &&
        !info.hwndMoveSize && !(info.flags&(GUI_INMENUMODE|GUI_INMOVESIZE|
                                            GUI_POPUPMENUMODE|GUI_SYSTEMMENUMODE));
}
static BOOL tt_transport_modifiers_current(const TtTransportRequest *request) {
    if((GetAsyncKeyState(VK_RMENU)|GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_SHIFT)|
        GetAsyncKeyState(VK_LWIN)|GetAsyncKeyState(VK_RWIN)|GetAsyncKeyState(VK_INSERT)|
        GetAsyncKeyState(VK_CAPITAL))&0x8000)return FALSE;
    /* A physical key-up may arrive before GetAsyncKeyState catches up.
     * DOWN and RELEASED both prove that lingering LAlt state; a new Alt+T
     * still requires DOWN in the input policy. Unknown/injected Alt fails. */
    LONG state=tt_transport_atomic(request->left_alt_physical);
    return !(GetAsyncKeyState(VK_LMENU)&0x8000) ||
        state==TT_ALT_DOWN || state==TT_ALT_RELEASED;
}
static BOOL tt_transport_expired(const TtTransportRequest *request,BOOL started,DWORD actor_tick,DWORD now) {
    return (!started && now-request->key_tick>=TT_TRANSPORT_DEADLINE_MS) ||
        (started && (now-actor_tick>=TT_TRANSPORT_READ_MS ||
                     now-request->key_tick>=TT_TRANSPORT_PUBLICATION_MS));
}
static TtTransportResult tt_transport_environment_at(const TtTransportRequest *request,BOOL actor,
                                                     BOOL started,DWORD actor_tick) {
    if(tt_transport_atomic(&tt_transport_disabled))return tt_transport_fail(TT_TRANSPORT_FAULT,TT_ENV_FAULT);
    if(tt_transport_atomic(&tt_transport_stopping))return tt_transport_fail(TT_TRANSPORT_CANCELLED,TT_ENV_STOP);
    if(tt_transport_atomic(&tt_transport_cancelled))return tt_transport_fail(TT_TRANSPORT_CANCELLED,TT_ENV_CANCEL);
    if(tt_transport_expired(request,started,actor_tick,GetTickCount()))
        return tt_transport_fail(TT_TRANSPORT_TIMEOUT,started?TT_ENV_READ_TIME:TT_ENV_INPUT_TIME);
    if(!request->paused || tt_transport_atomic(request->paused))return tt_transport_fail(TT_TRANSPORT_STALE,TT_ENV_PAUSE);
    if(!request->generation_state || tt_transport_atomic(request->generation_state)!=request->generation)
        return tt_transport_fail(TT_TRANSPORT_STALE,TT_ENV_GENERATION);
    if(actor && GetCurrentThreadId()!=request->thread)return tt_transport_fail(TT_TRANSPORT_STALE,TT_ENV_THREAD);
    if(!tt_transport_window_current(request))return tt_transport_fail(TT_TRANSPORT_STALE,TT_ENV_WINDOW);
    if(!tt_transport_modifiers_current(request))return tt_transport_fail(TT_TRANSPORT_STALE,TT_ENV_MODIFIERS);
    return tt_transport_expired(request,started,actor_tick,GetTickCount())?
        tt_transport_fail(TT_TRANSPORT_TIMEOUT,started?TT_ENV_READ_TIME:TT_ENV_INPUT_TIME):TT_TRANSPORT_PENDING;
}
static TtTransportResult tt_transport_environment(const TtTransportRequest *request,BOOL actor) {
    return tt_transport_environment_at(request,actor,FALSE,0);
}
static TtTransportResult tt_transport_state_environment(const TtTransportState *state,BOOL actor) {
    return tt_transport_environment_at(&state->request,actor,state->actor_started,state->actor_tick);
}
static BOOL tt_transport_guard(const TtTransportState *state) {
    return tt_transport_state_environment(state,TRUE)==TT_TRANSPORT_PENDING;
}
/* Guard every engine validation/read boundary without renewing either
 * the physical input deadline or the bounded actor budget. All wrappers run in
 * the matching HWND callback under its outer SEH boundary. */
static BOOL tt_transport_op_hwnd(void *opaque) {
    TtTransportState *state=opaque;TteOps *ops=&state->request.ops;
    return tt_transport_guard(state) && ops->hwnd_thread && ops->hwnd_thread(ops->opaque) &&
        tt_transport_guard(state);
}
static BOOL tt_transport_check_source(void *opaque,const TteSource *source,BOOL full) {
    TtTransportState *state=opaque;TteOps *ops=&state->request.ops;
    if(!tt_transport_guard(state))return FALSE;
    BOOL (*current)(void *,const TteSource *)=full && state->request.source_proof?
        state->request.source_proof:ops->source_current;
    if(!current)return FALSE;
    uint64_t before=tt_transport_clock();BOOL result=current(ops->opaque,source);
    if(!result && !state->profile.source_failure)state->profile.source_failure=full?2u:1u;
    uint64_t elapsed=tt_transport_clock()-before;
    ++state->profile.source_calls;state->profile.source_ticks+=elapsed;
    if(elapsed>state->profile.source_max_ticks)state->profile.source_max_ticks=elapsed;
    return result && tt_transport_guard(state);
}
static BOOL tt_transport_op_source(void *opaque,const TteSource *source) {
    return tt_transport_check_source(opaque,source,FALSE);
}
static BOOL tt_transport_op_prefab(void *opaque,const TteSource *source,uintptr_t prefab) {
    TtTransportState *state=opaque;TteOps *ops=&state->request.ops;
    return tt_transport_guard(state) && ops->prefab_bound && ops->prefab_bound(ops->opaque,source,prefab) &&
        tt_transport_guard(state);
}
static TtePublicState tt_transport_op_node(void *opaque,const TteSource *source,
                                         uintptr_t prefab,const TteNode *node) {
    TtTransportState *state=opaque;TteOps *ops=&state->request.ops;
    if(!tt_transport_guard(state) || !ops->node_public)return TTE_PUBLIC_UNCONFIRMED;
    TtePublicState result=ops->node_public(ops->opaque,source,prefab,node);
    return tt_transport_guard(state)?result:TTE_PUBLIC_UNCONFIRMED;
}
static BOOL tt_transport_op_text(void *opaque,uintptr_t actual_text,WCHAR *out,unsigned capacity) {
    TtTransportState *state=opaque;TteOps *ops=&state->request.ops;
    return tt_transport_guard(state) && ops->text_read && ops->text_read(ops->opaque,actual_text,out,capacity) &&
        tt_transport_guard(state);
}
static BOOL tt_transport_op_native(void *opaque) {
    TtTransportState *state=opaque;TteOps *ops=&state->request.ops;
    return tt_transport_guard(state) && ops->native_verified && ops->native_verified(ops->opaque) &&
        tt_transport_guard(state);
}
static BOOL tt_transport_op_ref(void *opaque,uintptr_t text_ref,WCHAR *out,unsigned capacity) {
    TtTransportState *state=opaque;TteOps *ops=&state->request.ops;
    return tt_transport_guard(state) && ops->text_ref_read && ops->text_ref_read(ops->opaque,text_ref,out,capacity) &&
        tt_transport_guard(state);
}
static BOOL tt_transport_op_link(void *opaque,const TteSource *source,uintptr_t actual_text,const char *header) {
    TtTransportState *state=opaque;TteOps *ops=&state->request.ops;
    return tt_transport_guard(state) && ops->link_current && ops->link_current(ops->opaque,source,actual_text,header) &&
        tt_transport_guard(state);
}
static BOOL tt_transport_op_read_boundary(void *opaque,TteReadBoundarySample sample,void *sample_opaque) {
    TtTransportState *state=opaque;TteOps *ops=&state->request.ops;
    /* Finalization can consume time or observe focus/pause/generation loss.
     * The callback's TRUE never renews the original actor/input budget. */
    return sample && ops->read_boundary && tt_transport_guard(state) &&
        ops->read_boundary(ops->opaque,sample,sample_opaque) && tt_transport_guard(state);
}
static BOOL tt_transport_op_read_once_boundary(void *opaque,unsigned phase,TteReadBoundarySample sample,void *sample_opaque) {
    TtTransportState *state=opaque;TteOps *ops=&state->request.ops;
    return sample && ops->read_once_boundary && tt_transport_guard(state) &&
        ops->read_once_boundary(ops->opaque,phase,sample,sample_opaque) && tt_transport_guard(state);
}
static TtTransportResult tt_transport_execute(TtTransportState *state) {
    TtTransportResult result=TT_TRANSPORT_STALE;TteOps guarded=state->request.ops;
    guarded.opaque=state;guarded.hwnd_thread=tt_transport_op_hwnd;
    guarded.source_current=tt_transport_op_source;guarded.prefab_bound=tt_transport_op_prefab;
    guarded.node_public=tt_transport_op_node;guarded.text_read=tt_transport_op_text;
    guarded.native_verified=tt_transport_op_native;guarded.text_ref_read=tt_transport_op_ref;
    guarded.link_current=tt_transport_op_link;
    guarded.read_boundary=state->request.ops.read_boundary?tt_transport_op_read_boundary:NULL;
    guarded.read_once_boundary=state->request.ops.read_once_boundary?tt_transport_op_read_once_boundary:NULL;
    __try {
        result=tt_transport_state_environment(state,TRUE);
        if(result!=TT_TRANSPORT_PENDING)return result;
        if(!tt_transport_check_source(state,&state->request.source,TRUE)) {
            result=tt_transport_state_environment(state,TRUE);
            return result==TT_TRANSPORT_PENDING?TT_TRANSPORT_STALE:result;
        }
        tt_transport_profile_enter(state);
        state->engine_result=state->request.kind==TT_TRANSPORT_ROOT?
            tte_root_hwnd(&guarded,&state->request.source,&state->document):
            tte_nested_hwnd(&guarded,&state->request.source,state->request.actual_text,state->header,&state->document);
        result=tt_transport_state_environment(state,TRUE);
        if(result!=TT_TRANSPORT_PENDING)return result;
        if(!tt_transport_check_source(state,&state->request.source,TRUE)) {
            result=tt_transport_state_environment(state,TRUE);
            return result==TT_TRANSPORT_PENDING?TT_TRANSPORT_STALE:result;
        }
        return TT_TRANSPORT_COMPLETE;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&tt_transport_disabled,1);return TT_TRANSPORT_FAULT;
    }
}
typedef struct TtTransportStepAdvance {
    TtTransportStepResult outcome;
    TtTransportResult result;
} TtTransportStepAdvance;
static TtTransportStepAdvance tt_transport_execute_step(TtTransportState *state) {
    TteOps guarded=state->request.ops;
    guarded.opaque=state;guarded.hwnd_thread=tt_transport_op_hwnd;
    guarded.source_current=tt_transport_op_source;guarded.prefab_bound=tt_transport_op_prefab;
    guarded.node_public=tt_transport_op_node;guarded.text_read=tt_transport_op_text;
    guarded.native_verified=tt_transport_op_native;guarded.text_ref_read=tt_transport_op_ref;
    guarded.link_current=tt_transport_op_link;
    guarded.read_boundary=state->request.ops.read_boundary?tt_transport_op_read_boundary:NULL;
    guarded.read_once_boundary=state->request.ops.read_once_boundary?tt_transport_op_read_once_boundary:NULL;
    __try {
        TtTransportResult reason=tt_transport_step_abort_reason();
        if(reason==TT_TRANSPORT_PENDING) {
            TtTransportResult environment=tt_transport_state_environment(state,TRUE);
            if(environment!=TT_TRANSPORT_PENDING)tt_transport_step_abort(environment);
            else if((!state->request.step_owns_source_validation || !state->source_admitted) &&
                    !tt_transport_check_source(state,&state->request.source,TRUE)) {
                environment=tt_transport_state_environment(state,TRUE);
                tt_transport_step_abort(environment==TT_TRANSPORT_PENDING?TT_TRANSPORT_STALE:environment);
            }
            else state->source_admitted=TRUE;
        }
        /* At most one normal step followed by one abort notification. A
         * yielded abort is resumed only by a new, explicitly queued wake. */
        for(unsigned pass=0;pass<2u;++pass) {
            reason=tt_transport_step_abort_reason();
            if(reason!=TT_TRANSPORT_PENDING) {
                AcquireSRWLockExclusive(&tt_transport_lock);state->abort_delivered=TRUE;
                ReleaseSRWLockExclusive(&tt_transport_lock);
            }
            TtTransportStepCall call={&state->request,&guarded,&state->document,&state->engine_result,reason};
            if(reason==TT_TRANSPORT_PENDING)tt_transport_profile_enter(state);
            TtTransportStepResult outcome=state->request.step(state->request.step_opaque,&call);
            if(outcome!=TT_STEP_YIELD && outcome!=TT_STEP_FINISHED && outcome!=TT_STEP_QUARANTINED) {
                tt_transport_step_abort(TT_TRANSPORT_REFUSED);
                return (TtTransportStepAdvance){TT_STEP_QUARANTINED,tt_transport_step_abort_reason()};
            }
            if(outcome==TT_STEP_QUARANTINED) {
                TtTransportResult terminal=tt_transport_step_abort_reason();
                return (TtTransportStepAdvance){outcome,terminal==TT_TRANSPORT_PENDING?TT_TRANSPORT_REFUSED:terminal};
            }
            if(reason!=TT_TRANSPORT_PENDING)
                return (TtTransportStepAdvance){outcome,reason};
            TtTransportResult environment=tt_transport_state_environment(state,TRUE);
            if(environment!=TT_TRANSPORT_PENDING)tt_transport_step_abort(environment);
            else if(outcome==TT_STEP_FINISHED &&
                    !tt_transport_check_source(state,&state->request.source,TRUE)) {
                environment=tt_transport_state_environment(state,TRUE);
                tt_transport_step_abort(environment==TT_TRANSPORT_PENDING?TT_TRANSPORT_STALE:environment);
            }
            if(tt_transport_step_abort_reason()==TT_TRANSPORT_PENDING)
                return (TtTransportStepAdvance){outcome,outcome==TT_STEP_FINISHED?TT_TRANSPORT_COMPLETE:TT_TRANSPORT_PENDING};
        }
        return (TtTransportStepAdvance){TT_STEP_YIELD,tt_transport_step_abort_reason()};
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&tt_transport_disabled,1);tt_transport_step_abort(TT_TRANSPORT_FAULT);
        return (TtTransportStepAdvance){TT_STEP_QUARANTINED,TT_TRANSPORT_FAULT};
    }
}
static void tt_transport_detach_finished(void);
static BOOL tt_transport_wake(void);
static LRESULT CALLBACK tt_transport_message_proc(int code,WPARAM removed,LPARAM data) {
    MSG *message=(MSG *)data;BOOL owned=FALSE,execute=FALSE;
    if(code==HC_ACTION && removed==PM_REMOVE && message &&
       message->message==tt_transport_message && message->hwnd==tt_transport_window) {
        ULONG_PTR token=message->wParam;uint64_t serial=(uint64_t)(ULONG_PTR)message->lParam;
        /* Consume only this private message, including a late cancelled
         * token. Never turn another queued message into WM_NULL. */
        message->message=WM_NULL;message->wParam=0;message->lParam=0;
        InterlockedIncrement(&tt_transport_callbacks);owned=TRUE;
        AcquireSRWLockExclusive(&tt_transport_lock);
        if((tt_transport_state.phase==TT_TRANSPORT_QUEUED ||
            (tt_transport_state.request.step && tt_transport_state.phase==TT_TRANSPORT_WAITING &&
             tt_transport_state.wake_queued)) && token==tt_transport_state.token &&
           serial==tt_transport_state.request.serial && GetCurrentThreadId()==tt_transport_thread) {
            /* Validate queue age before assigning the read budget. A stale
             * queued key must never gain a new deadline by being delivered. */
            BOOL initial=tt_transport_state.phase==TT_TRANSPORT_QUEUED;
            tt_transport_state.wake_queued=FALSE;
            if(initial) {
                TtTransportResult environment=tt_transport_environment(&tt_transport_state.request,TRUE);
                DWORD accepted_tick=GetTickCount();
                if(environment==TT_TRANSPORT_PENDING &&
                   accepted_tick-tt_transport_state.request.key_tick>=TT_TRANSPORT_DEADLINE_MS)
                    environment=tt_transport_fail(TT_TRANSPORT_TIMEOUT,TT_ENV_INPUT_TIME);
                if(environment==TT_TRANSPORT_PENDING) {
                    tt_transport_state.actor_tick=accepted_tick;tt_transport_state.actor_started=TRUE;
                    tt_transport_state.phase=TT_TRANSPORT_EXECUTING;execute=TRUE;
                } else if(tt_transport_state.request.step) {
                    tt_transport_step_abort_locked(environment);
                    tt_transport_state.phase=TT_TRANSPORT_EXECUTING;execute=TRUE;
                } else {tt_transport_state.result=environment;tt_transport_state.phase=TT_TRANSPORT_DONE;}
            } else {tt_transport_state.phase=TT_TRANSPORT_EXECUTING;execute=TRUE;}
        }
        ReleaseSRWLockExclusive(&tt_transport_lock);
        if(execute) {
            if(!tt_transport_state.request.step || !tt_transport_state.profile_started) {
                LARGE_INTEGER frequency={0};QueryPerformanceFrequency(&frequency);
                tt_transport_state.profile.frequency=(uint64_t)frequency.QuadPart;
                tte_expression_profile_reset();tte_boundary_profile_reset();tt_transport_state.profile_started=TRUE;
            }
            uint64_t before=tt_transport_clock();
            TtTransportStepAdvance advance={TT_STEP_FINISHED,TT_TRANSPORT_PENDING};
            TtTransportResult result;
            if(tt_transport_state.request.step) {
                advance=tt_transport_execute_step(&tt_transport_state);result=advance.result;
                tt_transport_state.profile.actor_ticks+=tt_transport_clock()-before;
            } else {
                result=tt_transport_execute(&tt_transport_state);
                tt_transport_state.profile.actor_ticks=tt_transport_clock()-before;
            }
            AcquireSRWLockExclusive(&tt_transport_lock);
            tt_transport_profile_capture(&tt_transport_state);
            if(tt_transport_state.request.step && tt_transport_state.abort_reason!=TT_TRANSPORT_PENDING &&
               !tt_transport_state.abort_delivered && advance.outcome!=TT_STEP_QUARANTINED)
                advance.outcome=TT_STEP_YIELD; /* A cancel raced the final check; notify abort on the next wake. */
            if(tt_transport_atomic(&tt_transport_cancelled) && result!=TT_TRANSPORT_FAULT)
                result=tt_transport_state.result;
            if(advance.outcome==TT_STEP_YIELD || result!=TT_TRANSPORT_COMPLETE || tt_transport_state.engine_result!=TTE_OK)
                SecureZeroMemory(&tt_transport_state.document,sizeof(tt_transport_state.document));
            tt_transport_state.result=result;
            tt_transport_state.phase=advance.outcome==TT_STEP_YIELD?TT_TRANSPORT_WAITING:TT_TRANSPORT_DONE;
            ReleaseSRWLockExclusive(&tt_transport_lock);
        }
    }
    uint64_t chain_begin=owned?tt_transport_clock():0;
    LRESULT next=CallNextHookEx(NULL,code,removed,data);
    if(owned) {
        if(tt_transport_state.request.step)tt_transport_state.profile.chain_ticks+=tt_transport_clock()-chain_begin;
        else tt_transport_state.profile.chain_ticks=tt_transport_clock()-chain_begin;
        InterlockedDecrement(&tt_transport_callbacks);
        /* Stop can race CallNextHookEx after the step already yielded. Its
         * earlier wake could not post while callbacks owned this storage.
         * Queue the first abort now; an already-delivered cleanup YIELD must
         * wait for the provider/worker's next wake, never spin this hook. */
        BOOL wake_abort=FALSE;AcquireSRWLockShared(&tt_transport_lock);
        wake_abort=tt_transport_atomic(&tt_transport_stopping) &&
            tt_transport_state.request.step && tt_transport_state.phase==TT_TRANSPORT_WAITING &&
            !tt_transport_state.abort_delivered;
        ReleaseSRWLockShared(&tt_transport_lock);
        if(wake_abort)(void)tt_transport_wake();
        tt_transport_detach_finished();
    }
    return next;
}
static BOOL tt_transport_busy(void) {
    BOOL busy;AcquireSRWLockShared(&tt_transport_lock);
    busy=tt_transport_state.phase!=TT_TRANSPORT_IDLE || tt_transport_atomic(&tt_transport_callbacks)!=0;
    ReleaseSRWLockShared(&tt_transport_lock);return busy;
}
/* Memory/graph ownership only: this does not prove a current source, focus,
 * frame or permission to act/publish. The worker's expected request and its
 * separate header copy are immutable until transport ownership drains.
 * Compare pointers only; never inspect mutable provider/observer storage.
 * Aborts/timeouts retain ownership and neither clock is read or renewed here. */
static BOOL tt_transport_request_owned(const TtTransportRequest *expected) {
    BOOL owned=FALSE;AcquireSRWLockShared(&tt_transport_lock);
    const TtTransportRequest *actual=&tt_transport_state.request;
    unsigned phase=tt_transport_state.phase;
    if(!expected || expected->kind!=TT_TRANSPORT_NESTED || !expected->serial ||
       !expected->actual_text || !expected->raw_header ||
       expected->raw_header==tt_transport_state.header || !expected->opaque_resident ||
       !expected->step || !expected->step_opaque || !expected->step_resident ||
       (phase!=TT_TRANSPORT_QUEUED && phase!=TT_TRANSPORT_EXECUTING &&
        phase!=TT_TRANSPORT_WAITING &&
        (phase!=TT_TRANSPORT_DONE || tt_transport_atomic(&tt_transport_callbacks)<=0)))goto done;
    if(actual->kind!=TT_TRANSPORT_NESTED || actual->raw_header!=tt_transport_state.header ||
       actual->module!=expected->module || actual->window!=expected->window ||
       actual->thread!=expected->thread || actual->key_tick!=expected->key_tick ||
       actual->generation!=expected->generation || actual->serial!=expected->serial ||
       memcmp(&actual->source,&expected->source,sizeof(actual->source)) ||
       actual->actual_text!=expected->actual_text ||
       memcmp(&actual->ops,&expected->ops,sizeof(actual->ops)) ||
       actual->source_proof!=expected->source_proof ||
       actual->opaque_resident!=expected->opaque_resident ||
       actual->paused!=expected->paused || actual->generation_state!=expected->generation_state ||
       actual->left_alt_physical!=expected->left_alt_physical ||
       actual->step!=expected->step || actual->step_opaque!=expected->step_opaque ||
       actual->step_resident!=expected->step_resident ||
       actual->step_owns_source_validation!=expected->step_owns_source_validation)goto done;
    unsigned length=0;
    while(length<=TT_TRANSPORT_HEADER_LIMIT && tt_transport_state.header[length]) {
        if(expected->raw_header[length]!=tt_transport_state.header[length])goto done;
        ++length;
    }
    owned=length && length<=TT_TRANSPORT_HEADER_LIMIT && !expected->raw_header[length];
done:ReleaseSRWLockShared(&tt_transport_lock);return owned;
}
static void tt_transport_detach_finished(void) {
    HHOOK hook=NULL;
    if(!tt_transport_atomic(&tt_transport_stopping))return;
    AcquireSRWLockExclusive(&tt_transport_lock);
    if((tt_transport_state.phase==TT_TRANSPORT_IDLE || tt_transport_state.phase==TT_TRANSPORT_DONE) &&
       !tt_transport_atomic(&tt_transport_callbacks)) {hook=tt_transport_hook;tt_transport_hook=NULL;}
    ReleaseSRWLockExclusive(&tt_transport_lock);
    if(hook)UnhookWindowsHookEx(hook);
}
/* Existing worker/post-update observer may wake a WAITING transaction. This
 * only queues one private message; it is not evidence of a completed frame.
 * Failed delivery retains ownership and latches an abort. A later wake can
 * deliver that cleanup signal, never retry the normal engine operation. */
static BOOL tt_transport_wake(void) {
    BOOL sent=FALSE;AcquireSRWLockExclusive(&tt_transport_lock);
    if(tt_transport_state.request.step && tt_transport_state.phase==TT_TRANSPORT_WAITING &&
       !tt_transport_state.wake_queued && !tt_transport_atomic(&tt_transport_callbacks)) {
        if(tt_transport_state.abort_reason==TT_TRANSPORT_PENDING) {
            TtTransportResult environment=tt_transport_state_environment(&tt_transport_state,FALSE);
            if(environment!=TT_TRANSPORT_PENDING)tt_transport_step_abort_locked(environment);
        }
        if(!++tt_transport_token)++tt_transport_token;
        tt_transport_state.token=tt_transport_token;tt_transport_state.wake_queued=TRUE;
        sent=PostMessageW(tt_transport_state.request.window,tt_transport_message,tt_transport_state.token,
                          (LPARAM)(ULONG_PTR)tt_transport_state.request.serial);
        if(!sent) {tt_transport_state.wake_queued=FALSE;tt_transport_step_abort_locked(TT_TRANSPORT_REFUSED);}
    }
    ReleaseSRWLockExclusive(&tt_transport_lock);tt_transport_detach_finished();return sent;
}
static TtTransportResult tt_transport_start(const TtTransportRequest *request) {
    unsigned header_length=0;HMODULE actual=NULL,pinned=NULL;
    if(!request || !request->module || !request->serial ||
       (request->kind!=TT_TRANSPORT_ROOT && request->kind!=TT_TRANSPORT_NESTED) ||
       !request->opaque_resident || !request->ops.hwnd_thread || !request->ops.source_current ||
       !request->ops.prefab_bound || !request->ops.node_public || !request->ops.text_read ||
       (request->step && (!request->step_resident || !request->step_opaque)) ||
       tt_transport_atomic(&tt_transport_stopping))return TT_TRANSPORT_REFUSED;
    if(tt_transport_atomic(&tt_transport_disabled))return TT_TRANSPORT_FAULT;
    if(tt_transport_busy())return TT_TRANSPORT_BUSY;
    /* No source adapter call on the worker: it is validated before and
     * after the engine operation by the exact HWND callback. */
    TtTransportResult environment=tt_transport_environment(request,FALSE);
    if(environment!=TT_TRANSPORT_PENDING)return environment;
    if(request->kind==TT_TRANSPORT_NESTED) {
        if(!request->actual_text || !request->raw_header)return TT_TRANSPORT_REFUSED;
        while(header_length<=TT_TRANSPORT_HEADER_LIMIT && request->raw_header[header_length])++header_length;
        if(!header_length || header_length>TT_TRANSPORT_HEADER_LIMIT)return TT_TRANSPORT_REFUSED;
    }
    if(tt_transport_hook && (tt_transport_window!=request->window || tt_transport_thread!=request->thread))
        return TT_TRANSPORT_REFUSED;
    if(!tt_transport_hook) {
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                              (LPCWSTR)(uintptr_t)&tt_transport_message_proc,&actual) || actual!=request->module ||
           !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
                              (LPCWSTR)(uintptr_t)&tt_transport_message_proc,&pinned) || pinned!=request->module)
            return TT_TRANSPORT_REFUSED;
        tt_transport_message=RegisterWindowMessageW(L"EU5Access.Tooltip.Read.20261008.v1");
        if(!tt_transport_message)return TT_TRANSPORT_REFUSED;
        tt_transport_window=request->window;tt_transport_thread=request->thread;
        tt_transport_hook=SetWindowsHookExW(WH_GETMESSAGE,tt_transport_message_proc,request->module,request->thread);
        if(!tt_transport_hook)return TT_TRANSPORT_REFUSED;
    }
    AcquireSRWLockExclusive(&tt_transport_lock);
    if(tt_transport_state.phase!=TT_TRANSPORT_IDLE || tt_transport_atomic(&tt_transport_callbacks)) {
        ReleaseSRWLockExclusive(&tt_transport_lock);return TT_TRANSPORT_BUSY;
    }
    SecureZeroMemory(&tt_transport_state,sizeof(tt_transport_state));
    ZeroMemory(&tt_transport_last_profile,sizeof(tt_transport_last_profile));
    InterlockedExchange(&tt_transport_cancelled,0);
    InterlockedExchange(&tt_transport_environment_reason,0);
    tt_transport_state.request=*request;
    if(header_length)memcpy(tt_transport_state.header,request->raw_header,header_length+1u);
    tt_transport_state.request.raw_header=tt_transport_state.header;
    tt_transport_state.engine_result=TTE_UNCONFIRMED;
    tt_transport_state.result=TT_TRANSPORT_PENDING;
    if(!++tt_transport_token)++tt_transport_token;
    tt_transport_state.token=tt_transport_token;tt_transport_state.phase=TT_TRANSPORT_QUEUED;
    BOOL sent=PostMessageW(request->window,tt_transport_message,tt_transport_state.token,(LPARAM)(ULONG_PTR)request->serial);
    if(!sent) {SecureZeroMemory(&tt_transport_state,sizeof(tt_transport_state));tt_transport_state.phase=TT_TRANSPORT_IDLE;}
    ReleaseSRWLockExclusive(&tt_transport_lock);
    return sent?TT_TRANSPORT_PENDING:TT_TRANSPORT_REFUSED;
}
static void tt_transport_cancel(uint64_t serial) {
    AcquireSRWLockExclusive(&tt_transport_lock);
    if(tt_transport_state.phase!=TT_TRANSPORT_IDLE && tt_transport_state.request.serial==serial) {
        if(tt_transport_state.request.step && tt_transport_state.phase!=TT_TRANSPORT_DONE)
            tt_transport_step_abort_locked(TT_TRANSPORT_CANCELLED);
        else {
            InterlockedExchange(&tt_transport_cancelled,1);
            if(tt_transport_state.result==TT_TRANSPORT_PENDING || tt_transport_state.result==TT_TRANSPORT_COMPLETE)
                tt_transport_state.result=TT_TRANSPORT_CANCELLED;
            if(tt_transport_state.phase==TT_TRANSPORT_QUEUED)tt_transport_state.phase=TT_TRANSPORT_DONE;
        }
    }
    ReleaseSRWLockExclusive(&tt_transport_lock);
}
static TtTransportResult tt_transport_poll(uint64_t serial,TteDocument *out,TteResult *engine_result) {
    TtTransportResult result=TT_TRANSPORT_REFUSED;
    if(out)SecureZeroMemory(out,sizeof(*out));if(engine_result)*engine_result=TTE_UNCONFIRMED;
    AcquireSRWLockExclusive(&tt_transport_lock);
    if(tt_transport_state.phase==TT_TRANSPORT_IDLE || tt_transport_state.request.serial!=serial)goto done;
    result=tt_transport_state.result;
    if(tt_transport_state.phase==TT_TRANSPORT_QUEUED || tt_transport_state.phase==TT_TRANSPORT_EXECUTING ||
       tt_transport_state.phase==TT_TRANSPORT_WAITING) {
        if(!tt_transport_atomic(&tt_transport_cancelled)) {
            TtTransportResult environment=tt_transport_state_environment(&tt_transport_state,FALSE);
            if(environment!=TT_TRANSPORT_PENDING) {
                if(tt_transport_state.request.step)tt_transport_step_abort_locked(environment);
                else {
                    tt_transport_state.result=environment;InterlockedExchange(&tt_transport_cancelled,1);
                    if(tt_transport_state.phase==TT_TRANSPORT_QUEUED)tt_transport_state.phase=TT_TRANSPORT_DONE;
                }
                result=tt_transport_state.result;
            } else result=TT_TRANSPORT_PENDING;
        }
    }
    if(tt_transport_state.phase==TT_TRANSPORT_DONE && !tt_transport_atomic(&tt_transport_callbacks)) {
        result=tt_transport_state.result;
        if(result==TT_TRANSPORT_COMPLETE) {
            TtTransportResult environment=tt_transport_state_environment(&tt_transport_state,FALSE);
            if(environment!=TT_TRANSPORT_PENDING)result=environment;
        }
        if(engine_result)*engine_result=tt_transport_state.engine_result;
        if(result==TT_TRANSPORT_COMPLETE && tt_transport_state.engine_result==TTE_OK && out)
            memcpy(out,&tt_transport_state.document,sizeof(*out));
        tt_transport_state.profile.environment_reason=(unsigned)tt_transport_atomic(&tt_transport_environment_reason);
        tt_transport_last_profile=tt_transport_state.profile;
        SecureZeroMemory(&tt_transport_state,sizeof(tt_transport_state));tt_transport_state.phase=TT_TRANSPORT_IDLE;
        InterlockedExchange(&tt_transport_cancelled,0);
    } else if(tt_transport_state.phase==TT_TRANSPORT_DONE && result==TT_TRANSPORT_COMPLETE)
        result=TT_TRANSPORT_PENDING; /* Output is still owned by the callback. */
done:ReleaseSRWLockExclusive(&tt_transport_lock);tt_transport_detach_finished();return result;
}
static void tt_transport_stop(void) {
    HHOOK hook=NULL;BOOL stepped=FALSE;InterlockedExchange(&tt_transport_stopping,1);
    AcquireSRWLockExclusive(&tt_transport_lock);
    if(tt_transport_state.phase!=TT_TRANSPORT_IDLE) {
        stepped=tt_transport_state.request.step && tt_transport_state.phase!=TT_TRANSPORT_DONE;
        if(stepped)tt_transport_step_abort_locked(TT_TRANSPORT_CANCELLED);
        else {
            InterlockedExchange(&tt_transport_cancelled,1);
            if(tt_transport_state.result==TT_TRANSPORT_PENDING || tt_transport_state.result==TT_TRANSPORT_COMPLETE)
                tt_transport_state.result=TT_TRANSPORT_CANCELLED;
            if(tt_transport_state.phase==TT_TRANSPORT_QUEUED)tt_transport_state.phase=TT_TRANSPORT_DONE;
        }
    }
    if(!stepped) {hook=tt_transport_hook;tt_transport_hook=NULL;}
    ReleaseSRWLockExclusive(&tt_transport_lock);
    if(hook)UnhookWindowsHookEx(hook);
    if(stepped)(void)tt_transport_wake();
    /* No zero/free here: a removed callback may still be finishing. */
}
#endif

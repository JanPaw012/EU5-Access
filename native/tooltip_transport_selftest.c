/* Deterministic own transport fixtures: no EU5, installed hook or native
 * tooltip call. Raised exceptions are caught by transport's SEH. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <string.h>
#include "tooltip_key_policy.h"
static BOOL read_exact(uintptr_t at,void *out,SIZE_T size) {(void)at;(void)out;(void)size;return FALSE;}
#define TEXT_VTABLE_RVA 1u
#define tte_root_hwnd tt_fixture_unused_root
#define tte_nested_hwnd tt_fixture_unused_nested
#include "tooltip_engine.inc"
#undef tte_root_hwnd
#undef tte_nested_hwnd

static unsigned checks,engine_calls,nested_calls,hook_calls,post_calls,unhook_calls;
static DWORD fixture_tick=1000,fixture_thread=7,fixture_gui_advance;
static HWND fixture_window=(HWND)(uintptr_t)0x12340;
static HMODULE fixture_module=(HMODULE)(uintptr_t)0x45670;
static BOOL fixture_focus=TRUE,fixture_capture,fixture_post=TRUE,fixture_hook=TRUE,fixture_source=TRUE;
static BOOL fixture_full_source=TRUE;static unsigned fixture_full_calls;
static int fixture_key,fixture_body;static BOOL fixture_tail_poll,fixture_step_tail_wake,fixture_tail_stop;
static MSG fixture_message;
static volatile LONG fixture_pause,fixture_generation,fixture_alt;
static BOOL fixture_boundary_exercise,fixture_boundary_adapter_ok,fixture_boundary_sample_ok,fixture_boundary_result;
static BOOL fixture_profile_tail,fixture_profile_unstable;
static BOOL fixture_progress_engine,fixture_progress_tail;
static unsigned fixture_boundary_adapter_calls,fixture_boundary_sample_calls,fixture_boundary_before,fixture_boundary_after;
static unsigned fixture_boundary_owner_cookie,fixture_boundary_sample_cookie;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}} while(0)

static DWORD mock_tick(void) {return fixture_tick;}
static DWORD mock_thread(void) {return fixture_thread;}
static DWORD mock_pid(void) {return 42;}
static HWND mock_foreground(void) {return fixture_focus?fixture_window:NULL;}
static BOOL mock_iswindow(HWND window) {return window==fixture_window;}
static HWND mock_owner(HWND window,UINT command) {(void)window;(void)command;return NULL;}
static DWORD mock_window_thread(HWND window,LPDWORD pid) {(void)window;*pid=42;return 7;}
static BOOL mock_gui(DWORD thread,PGUITHREADINFO out) {
    (void)thread;out->hwndActive=fixture_window;out->hwndFocus=fixture_focus?fixture_window:NULL;
    out->hwndCapture=fixture_capture?fixture_window:NULL;
    fixture_tick+=fixture_gui_advance;fixture_gui_advance=0;return TRUE;
}
static SHORT mock_async(int key) {return key==fixture_key?(SHORT)0x8000:0;}
static BOOL mock_module(DWORD flags,LPCWSTR address,HMODULE *out) {(void)flags;(void)address;*out=fixture_module;return TRUE;}
static UINT mock_register(LPCWSTR name) {(void)name;return 0xC111;}
static HHOOK mock_hook(int kind,HOOKPROC proc,HINSTANCE module,DWORD thread) {
    (void)proc;CHECK(kind==WH_GETMESSAGE && module==fixture_module && thread==7);++hook_calls;
    return fixture_hook?(HHOOK)(uintptr_t)0x99990:NULL;
}
static BOOL mock_unhook(HHOOK hook) {(void)hook;++unhook_calls;return TRUE;}
static BOOL mock_post(HWND window,UINT message,WPARAM token,LPARAM serial) {
    ++post_calls;ZeroMemory(&fixture_message,sizeof(fixture_message));
    fixture_message.hwnd=window;fixture_message.message=message;fixture_message.wParam=token;fixture_message.lParam=serial;
    return fixture_post;
}
static LRESULT mock_next(HHOOK hook,int code,WPARAM removed,LPARAM data);
static TteResult tte_root_hwnd(const TteOps *ops,const TteSource *source,TteDocument *out);
static TteResult tte_nested_hwnd(const TteOps *ops,const TteSource *source,uintptr_t text,const char *header,TteDocument *out);
#define GetTickCount mock_tick
#define GetCurrentThreadId mock_thread
#define GetCurrentProcessId mock_pid
#define GetForegroundWindow mock_foreground
#define IsWindow mock_iswindow
#define GetWindow mock_owner
#define GetWindowThreadProcessId mock_window_thread
#define GetGUIThreadInfo mock_gui
#define GetAsyncKeyState mock_async
#define GetModuleHandleExW mock_module
#define RegisterWindowMessageW mock_register
#define SetWindowsHookExW mock_hook
#define UnhookWindowsHookEx mock_unhook
#define PostMessageW mock_post
#define CallNextHookEx mock_next
#include "tooltip_transport.inc"

static BOOL op_hwnd(void *opaque) {(void)opaque;return TRUE;}
static BOOL op_source(void *opaque,const TteSource *source) {(void)opaque;(void)source;return fixture_source;}
static BOOL op_full_source(void *opaque,const TteSource *source) {
    (void)opaque;(void)source;++fixture_full_calls;return fixture_full_source;
}
static BOOL op_prefab(void *opaque,const TteSource *source,uintptr_t prefab) {(void)opaque;(void)source;(void)prefab;return TRUE;}
static TtePublicState op_node(void *opaque,const TteSource *source,uintptr_t prefab,const TteNode *node) {
    (void)opaque;(void)source;(void)prefab;(void)node;return TTE_PUBLIC_TEXT;
}
static BOOL op_text(void *opaque,uintptr_t text,WCHAR *out,unsigned capacity) {
    (void)opaque;(void)text;if(capacity>1){out[0]=L'x';out[1]=0;}return TRUE;
}
static BOOL op_native(void *opaque) {(void)opaque;return TRUE;}
static BOOL op_link(void *opaque,const TteSource *source,uintptr_t text,const char *header) {
    (void)opaque;(void)source;(void)text;(void)header;return TRUE;
}
static void boundary_effect(unsigned effect) {
    if(effect==1u)fixture_tick=tt_transport_state.actor_tick+TT_TRANSPORT_READ_MS;
    else if(effect==2u)++fixture_generation;
    else if(effect==3u)fixture_pause=1;
    else if(effect==4u)fixture_focus=FALSE;
    else if(effect==5u)tt_transport_cancel(tt_transport_state.request.serial);
    else if(effect==6u)fixture_capture=TRUE;
    else if(effect==7u)fixture_key=VK_CONTROL;
    else if(effect==8u)RaiseException(EXCEPTION_ACCESS_VIOLATION,0,0,NULL);
}
static BOOL boundary_sample(void *opaque) {
    CHECK(opaque==&fixture_boundary_sample_cookie);++fixture_boundary_sample_calls;
    return fixture_boundary_sample_ok;
}
static BOOL op_read_boundary(void *opaque,TteReadBoundarySample sample,void *sample_opaque) {
    CHECK(opaque==&fixture_boundary_owner_cookie && sample==boundary_sample &&
        sample_opaque==&fixture_boundary_sample_cookie);
    ++fixture_boundary_adapter_calls;
    BOOL valid=sample(sample_opaque) && sample(sample_opaque);
    /* Models work performed by the pure adapter's final validation. No
     * native method/action or automatic request is part of this fixture. */
    boundary_effect(fixture_boundary_after);
    return valid && fixture_boundary_adapter_ok;
}
static BOOL exercise_boundary(const TteOps *ops) {
    boundary_effect(fixture_boundary_before);
    fixture_boundary_result=ops->read_boundary?
        ops->read_boundary(ops->opaque,boundary_sample,&fixture_boundary_sample_cookie):
        boundary_sample(&fixture_boundary_sample_cookie);
    return fixture_boundary_result;
}
static TtTransportRequest request;
static TteDocument output;
static LRESULT mock_next(HHOOK hook,int code,WPARAM removed,LPARAM data) {
    (void)hook;(void)code;(void)removed;(void)data;
    if(fixture_progress_tail) {
        TtTransportProgress p={0};fixture_progress_tail=FALSE;
        CHECK(tt_transport_progress_snapshot(request.serial,&p) && p.valid &&
            p.phase==TT_TRANSPORT_DONE && p.actor_started && p.callbacks==1);
    }
    if(fixture_profile_tail) {
        TtTransportProfile observed={0},zero={0};fixture_profile_tail=FALSE;
        CHECK(tt_transport_callbacks && !tt_transport_profile_snapshot(request.serial,&observed) &&
            !memcmp(&observed,&zero,sizeof(zero)));
        /* Later globals are not the actor's captured terminal observation. */
        tte_stage(999);tte_expression_profile_record(900);tte_boundary_profile_record(FALSE,900);
    }
    if(fixture_step_tail_wake) {
        fixture_step_tail_wake=FALSE;CHECK(tt_transport_callbacks!=0);
        CHECK(!tt_transport_wake()); /* Never queue a reentrant continuation from callback tail. */
    }
    if(fixture_tail_stop) {
        fixture_tail_stop=FALSE;CHECK(tt_transport_callbacks!=0);tt_transport_stop();
    }
    if(fixture_tail_poll) {
        fixture_tail_poll=FALSE;
        CHECK(tt_transport_busy());
        CHECK(tt_transport_poll(request.serial,&output,NULL)==TT_TRANSPORT_PENDING);
        CHECK(!output.loaded);
        CHECK(tt_transport_start(&request)==TT_TRANSPORT_BUSY);
    }
    return 123;
}
static TteResult fixture_engine(const TteOps *ops,const TteSource *source,TteDocument *out) {
    ++engine_calls;CHECK(ops->hwnd_thread(ops->opaque) && ops->source_current(ops->opaque,source));
    if(fixture_progress_engine) {
        TtTransportProgress p={0};fixture_progress_engine=FALSE;
        CHECK(tt_transport_progress_snapshot(request.serial,&p) && p.valid &&
            p.phase==TT_TRANSPORT_EXECUTING && p.actor_started && p.callbacks==1);
    }
    if(fixture_boundary_exercise && !exercise_boundary(ops))return TTE_STALE;
    if(fixture_body==1)fixture_tick+=TT_TRANSPORT_READ_MS;
    if(fixture_body==2) {
        fixture_tick+=TT_TRANSPORT_READ_MS;
        CHECK(tt_transport_poll(request.serial,&output,NULL)==TT_TRANSPORT_TIMEOUT);
        CHECK(tt_transport_busy());
        CHECK(tt_transport_poll(request.serial,&output,NULL)==TT_TRANSPORT_TIMEOUT);
        CHECK(tt_transport_start(&request)==TT_TRANSPORT_BUSY);
    }
    if(fixture_body==3)fixture_key=VK_CONTROL;
    if(fixture_body==4)RaiseException(EXCEPTION_ACCESS_VIOLATION,0,0,NULL);
    if(fixture_body==5)tt_transport_stop();
    if(fixture_body==6)return TTE_NO_TOOLTIP;
    if(fixture_body==7) {
        fixture_tick+=TT_TRANSPORT_DEADLINE_MS;
        CHECK(ops->source_current(ops->opaque,source)); /* Read remains valid after key age 500. */
    }
    if(fixture_body==8)fixture_full_source=FALSE; /* Narrow proof deliberately stays valid. */
    if(fixture_body==9) {
        DWORD began=tt_transport_state.actor_tick;
        fixture_tick=began+TT_TRANSPORT_READ_MS-1u;
        CHECK(ops->source_current(ops->opaque,source));
        CHECK(tt_transport_state.actor_tick==began);
        ++fixture_tick;
        CHECK(!ops->source_current(ops->opaque,source));
        CHECK(tt_transport_state.actor_tick==began); /* Guards never renew the read budget. */
    }
    if(fixture_body==10) {
        fixture_alt=TT_ALT_RELEASED; /* Physical up is ahead of async LAlt. */
        CHECK(fixture_key==VK_LMENU && ops->source_current(ops->opaque,source));
    }
    if(fixture_body==11)fixture_alt=TT_ALT_UNKNOWN; /* Injected Alt invalidates provenance. */
    out->source=*source;out->raw[0]=L'x';out->raw[1]=0;out->length=1;out->loaded=TRUE;
    return TTE_OK;
}
static TteResult tte_root_hwnd(const TteOps *ops,const TteSource *source,TteDocument *out) {
    return fixture_engine(ops,source,out);
}
static TteResult tte_nested_hwnd(const TteOps *ops,const TteSource *source,uintptr_t text,const char *header,TteDocument *out) {
    ++nested_calls;CHECK(text==0x98760 && !strcmp(header,"TYPE,target"));
    return fixture_engine(ops,source,out);
}
/* A resident synthetic phase machine. Counters represent one-shot native
 * boundaries; this fixture never executes a GUI/native action or frame. */
typedef struct StepFixture {
    unsigned phase,advances,aborts,binds,shows,hides,body;
    BOOL frame_complete,hidden,abort_yields,quarantine;
    TtTransportResult last_abort;
} StepFixture;
static StepFixture fixture_step;
static TtTransportStepResult boundary_step(void *opaque,const TtTransportStepCall *call) {
    StepFixture *step=opaque;CHECK(step==&fixture_step);
    if(call->abort_reason!=TT_TRANSPORT_PENDING) {
        ++step->aborts;step->last_abort=call->abort_reason;*call->engine_result=TTE_STALE;
        return TT_STEP_FINISHED;
    }
    ++step->advances;
    if(!exercise_boundary(call->ops)) {*call->engine_result=TTE_STALE;return TT_STEP_FINISHED;}
    call->document->source=call->request->source;call->document->raw[0]=L'x';
    call->document->raw[1]=0;call->document->length=1;call->document->loaded=TRUE;
    *call->engine_result=TTE_OK;return TT_STEP_FINISHED;
}
static TtTransportStepResult step_callback(void *opaque,const TtTransportStepCall *call) {
    StepFixture *step=opaque;CHECK(step==&fixture_step && call->request->serial==request.serial);
    CHECK(GetCurrentThreadId()==call->request->thread && call->document && call->engine_result);
    if(call->abort_reason!=TT_TRANSPORT_PENDING) {
        ++step->aborts;step->last_abort=call->abort_reason;
        CHECK(!call->ops->source_current(call->ops->opaque,&call->request->source));
        if(step->quarantine)return TT_STEP_QUARANTINED;
        if(step->shows && !step->hides){++step->hides;step->phase=2;}
        *call->engine_result=TTE_UNCONFIRMED;
        return step->abort_yields && step->shows && !step->hidden?TT_STEP_YIELD:TT_STEP_FINISHED;
    }
    ++step->advances;
    CHECK(call->ops->hwnd_thread(call->ops->opaque) &&
          call->ops->source_current(call->ops->opaque,&call->request->source));
    call->document->source=call->request->source;call->document->raw[0]=L'x';
    call->document->raw[1]=0;call->document->length=1;call->document->loaded=TRUE;
    *call->engine_result=TTE_OK; /* YIELD must still suppress this partial output. */
    if(!step->phase) {
        ++step->binds;++step->shows;step->phase=1;
        if(step->body==1u)fixture_tick+=TT_TRANSPORT_READ_MS;
        if(step->body==2u)tt_transport_cancel(call->request->serial);
        if(step->body==3u)tt_transport_stop();
        if(step->body==4u)fixture_full_source=FALSE;
        if(step->body==5u)RaiseException(EXCEPTION_ACCESS_VIOLATION,0,0,NULL);
        return TT_STEP_YIELD;
    }
    if(step->phase==1u) {
        if(step->frame_complete){++step->hides;step->phase=2;}
        return TT_STEP_YIELD;
    }
    return step->hidden?TT_STEP_FINISHED:TT_STEP_YIELD;
}
static void init(void) {
    CHECK(!tt_transport_callbacks);
    ZeroMemory(&tt_transport_state,sizeof(tt_transport_state));
    tt_transport_hook=NULL;tt_transport_window=NULL;tt_transport_thread=tt_transport_message=0;
    tt_transport_disabled=tt_transport_stopping=tt_transport_cancelled=0;
    tt_transport_environment_reason=TT_ENV_NONE;
    ZeroMemory(&tt_transport_last_profile,sizeof(tt_transport_last_profile));
    fixture_tick=1000;fixture_thread=7;fixture_gui_advance=0;fixture_focus=fixture_post=fixture_hook=fixture_source=TRUE;
    fixture_full_source=TRUE;fixture_full_calls=0;
    fixture_capture=FALSE;fixture_key=fixture_body=0;
    fixture_tail_poll=fixture_step_tail_wake=fixture_tail_stop=FALSE;
    fixture_pause=fixture_generation=fixture_alt=0;
    fixture_boundary_exercise=fixture_boundary_result=FALSE;
    fixture_profile_tail=fixture_profile_unstable=FALSE;
    fixture_progress_engine=fixture_progress_tail=FALSE;
    fixture_boundary_adapter_ok=fixture_boundary_sample_ok=TRUE;
    fixture_boundary_adapter_calls=fixture_boundary_sample_calls=fixture_boundary_before=fixture_boundary_after=0;
    engine_calls=nested_calls=hook_calls=post_calls=unhook_calls=0;
    ZeroMemory(&request,sizeof(request));request.module=fixture_module;request.window=fixture_window;
    request.thread=7;request.key_tick=1000;request.serial=10;request.kind=TT_TRANSPORT_ROOT;
    request.source.source=0x87650;request.opaque_resident=TRUE;
    request.paused=&fixture_pause;request.generation_state=&fixture_generation;request.left_alt_physical=&fixture_alt;
    request.ops.hwnd_thread=op_hwnd;request.ops.source_current=op_source;request.ops.prefab_bound=op_prefab;
    request.ops.node_public=op_node;request.ops.text_read=op_text;request.ops.native_verified=op_native;
    request.ops.text_ref_read=op_text;request.ops.link_current=op_link;
    ZeroMemory(&fixture_step,sizeof(fixture_step));
    SecureZeroMemory(&output,sizeof(output));
}
static void phased(void) {
    init();request.step=step_callback;request.step_opaque=&fixture_step;request.step_resident=TRUE;
}
static void deliver(MSG *message,WPARAM removed) {
    CHECK(tt_transport_message_proc(HC_ACTION,removed,(LPARAM)message)==123);
}
static void scoped_step_wait_cost(void) {
    TteResult engine=TTE_UNCONFIRMED;
    phased();request.source_proof=op_full_source;request.step_owns_source_validation=TRUE;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(fixture_full_calls==1u && tt_transport_state.source_admitted);
    for(unsigned i=0;i<100u;++i) {CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);}
    CHECK(fixture_full_calls==1u && fixture_step.shows==1u && !fixture_step.hides);
    tt_transport_cancel(request.serial);CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED && !output.loaded);
    phased();request.source_proof=op_full_source;request.step_owns_source_validation=TRUE;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    fixture_step.frame_complete=TRUE;CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    fixture_full_source=FALSE;fixture_step.hidden=TRUE;
    CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_STALE && fixture_full_calls==2u && !output.loaded);
}
static void ownership_fixture(void) {
    char header[]="TYPE,target",same_header[]="TYPE,target",other_header[]="TYPE,other";
    TtTransportRequest expected,changed;
    phased();request.kind=TT_TRANSPORT_NESTED;request.actual_text=0x98760;
    request.raw_header=header;request.source_proof=op_full_source;
    expected=request;
    CHECK(!tt_transport_request_owned(NULL) && !tt_transport_request_owned(&expected));
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);
    CHECK(tt_transport_state.request.raw_header==tt_transport_state.header &&
          expected.raw_header!=tt_transport_state.header && tt_transport_request_owned(&expected));
    changed=expected;changed.raw_header=same_header;CHECK(tt_transport_request_owned(&changed));
    /* Every expectation is worker-owned. A different immutable operation
     * must not inherit this transport's provider graph or resident storage. */
#define OWN_MISMATCH(field,value) do {changed=expected;changed.field=(value);CHECK(!tt_transport_request_owned(&changed));} while(0)
    OWN_MISMATCH(module,NULL);OWN_MISMATCH(window,NULL);OWN_MISMATCH(thread,8u);
    OWN_MISMATCH(key_tick,1001u);OWN_MISMATCH(generation,1);OWN_MISMATCH(serial,11u);OWN_MISMATCH(serial,0u);
    OWN_MISMATCH(kind,TT_TRANSPORT_ROOT);OWN_MISMATCH(source.source,0x87651u);
    OWN_MISMATCH(source.pin[7],1u);OWN_MISMATCH(source.cache_serial,1u);
    OWN_MISMATCH(actual_text,0x98761u);OWN_MISMATCH(actual_text,0u);OWN_MISMATCH(raw_header,other_header);
    OWN_MISMATCH(raw_header,NULL);OWN_MISMATCH(raw_header,tt_transport_state.header);
    OWN_MISMATCH(ops.opaque,&expected);OWN_MISMATCH(ops.source_current,op_full_source);
    OWN_MISMATCH(ops.read_boundary,op_read_boundary);
    OWN_MISMATCH(source_proof,NULL);OWN_MISMATCH(opaque_resident,FALSE);
    OWN_MISMATCH(paused,NULL);OWN_MISMATCH(generation_state,NULL);OWN_MISMATCH(left_alt_physical,NULL);
    OWN_MISMATCH(step,NULL);OWN_MISMATCH(step_opaque,&expected);OWN_MISMATCH(step_resident,FALSE);
#undef OWN_MISMATCH
    const char *resident_header=tt_transport_state.request.raw_header;
    tt_transport_state.request.raw_header=header;CHECK(!tt_transport_request_owned(&expected));
    tt_transport_state.request.raw_header=resident_header;
    header[0]='X';CHECK(!tt_transport_request_owned(&expected));header[0]='T';
    CHECK(tt_transport_request_owned(&expected));
    unsigned phases[]={TT_TRANSPORT_QUEUED,TT_TRANSPORT_EXECUTING,TT_TRANSPORT_WAITING};
    for(unsigned i=0;i<sizeof(phases)/sizeof(phases[0]);++i) {
        tt_transport_state.phase=phases[i];CHECK(tt_transport_request_owned(&expected));
    }
    tt_transport_state.phase=TT_TRANSPORT_DONE;CHECK(!tt_transport_request_owned(&expected));
    tt_transport_callbacks=1;CHECK(tt_transport_request_owned(&expected));
    tt_transport_state.phase=TT_TRANSPORT_IDLE;CHECK(!tt_transport_request_owned(&expected));
    tt_transport_callbacks=0;
    /* The predicate does not turn elapsed time/paused input into fresh proof,
     * and does not consume cancellation, finish the actor or renew deadlines. */
    tt_transport_state.phase=TT_TRANSPORT_QUEUED;
    deliver(&fixture_message,PM_REMOVE);CHECK(tt_transport_state.phase==TT_TRANSPORT_WAITING);
    fixture_tick=3000;
    CHECK(tt_transport_poll(request.serial,&output,NULL)==TT_TRANSPORT_TIMEOUT);
    fixture_focus=FALSE;fixture_pause=fixture_generation=1;
    TtTransportState before=tt_transport_state;
    LONG cancelled=tt_transport_cancelled;DWORD tick=fixture_tick;
    CHECK(tt_transport_request_owned(&expected));
    CHECK(!memcmp(&before,&tt_transport_state,sizeof(before)) && fixture_tick==tick &&
          tt_transport_cancelled==cancelled && before.actor_tick==1000u &&
          tt_transport_state.request.key_tick==1000u);
    fixture_step.abort_yields=TRUE;CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_state.phase==TT_TRANSPORT_WAITING && tt_transport_request_owned(&expected) &&
          fixture_step.last_abort==TT_TRANSPORT_TIMEOUT && fixture_step.hides==1u);
    fixture_step.hidden=TRUE;CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(!tt_transport_request_owned(&expected)); /* DONE and no callback is no longer owned. */
    CHECK(tt_transport_poll(request.serial,&output,NULL)==TT_TRANSPORT_TIMEOUT &&
          !tt_transport_request_owned(&expected) && !tt_transport_busy());

    phased();request.kind=TT_TRANSPORT_NESTED;request.actual_text=0x98760;request.raw_header=header;
    expected=request;CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);
    tt_transport_cancel(request.serial);before=tt_transport_state;cancelled=tt_transport_cancelled;
    CHECK(tt_transport_request_owned(&expected));
    CHECK(!memcmp(&before,&tt_transport_state,sizeof(before)) && tt_transport_cancelled==cancelled &&
          tt_transport_state.abort_reason==TT_TRANSPORT_CANCELLED);
    deliver(&fixture_message,PM_REMOVE);CHECK(!tt_transport_request_owned(&expected));
    CHECK(tt_transport_poll(request.serial,&output,NULL)==TT_TRANSPORT_CANCELLED && !tt_transport_busy());
}
static void boundary_profile_fixture(void) {
    TteBoundaryProfile profile={0};
    CHECK(!tte_boundary_profile_snapshot(NULL));tte_boundary_profile_reset();
    CHECK(tte_boundary_profile_snapshot(&profile) && profile.frequency && !profile.boundary_calls && !profile.factory_calls);
    tte_boundary_profile_record(FALSE,10);tte_boundary_profile_record(FALSE,30);tte_boundary_profile_record(FALSE,-1);
    tte_boundary_profile_record(TRUE,9);tte_boundary_profile_record(TRUE,3);tte_boundary_profile_record(TRUE,-1);
    CHECK(tte_boundary_profile_snapshot(&profile) && profile.boundary_calls==3u && profile.boundary_ticks==40u &&
        profile.boundary_max_ticks==30u && profile.factory_calls==3u && profile.factory_ticks==12u && profile.factory_max_ticks==9u);
    /* A snapshot never returns partial scalar updates from an active writer. */
    InterlockedIncrement(&tte_boundary_profile_sequence);memset(&profile,0xFF,sizeof(profile));
    CHECK(!tte_boundary_profile_snapshot(&profile) && !profile.frequency && !profile.boundary_calls && !profile.factory_calls);
    InterlockedIncrement(&tte_boundary_profile_sequence);
    CHECK(tte_boundary_profile_snapshot(&profile) && profile.boundary_ticks==40u && profile.factory_ticks==12u);
    tte_boundary_profile_reset();CHECK(tte_boundary_profile_snapshot(&profile) && !profile.boundary_ticks &&
        !profile.boundary_max_ticks && !profile.factory_ticks && !profile.factory_max_ticks);
}
static void boundary_request_init(BOOL stepped,BOOL opt_in) {
    init();fixture_boundary_exercise=TRUE;
    request.ops.opaque=&fixture_boundary_owner_cookie;
    if(opt_in)request.ops.read_boundary=op_read_boundary;
    if(stepped) {request.step=boundary_step;request.step_opaque=&fixture_step;request.step_resident=TRUE;}
}
static void read_boundary_fixture(void) {
    TteResult engine=TTE_UNCONFIRMED;
    for(unsigned stepped=0;stepped<2u;++stepped)for(unsigned opt_in=0;opt_in<2u;++opt_in) {
        boundary_request_init(stepped!=0u,opt_in!=0u);
        /* The first actual callback resets diagnostic timing for either
         * transport path, including a request that uses no scoped adapter. */
        tte_boundary_profile_record(FALSE,55);tte_boundary_profile_record(TRUE,66);
        CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
        CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE && engine==TTE_OK && output.loaded);
        CHECK(fixture_boundary_result && fixture_boundary_adapter_calls==opt_in &&
            fixture_boundary_sample_calls==(opt_in?2u:1u) && engine_calls==(stepped?0u:1u));
        CHECK(!fixture_step.binds && !fixture_step.shows && !fixture_step.hides && !fixture_step.aborts);
        TteBoundaryProfile profile={0};CHECK(tte_boundary_profile_snapshot(&profile) && profile.frequency &&
            !profile.boundary_calls && !profile.factory_calls && !profile.boundary_ticks && !profile.factory_ticks);
    }
    for(unsigned stepped=0;stepped<2u;++stepped)for(unsigned rejected=0;rejected<2u;++rejected) {
        boundary_request_init(stepped!=0u,TRUE);
        if(rejected)fixture_boundary_adapter_ok=FALSE;else fixture_boundary_sample_ok=FALSE;
        CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
        CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE && engine==TTE_STALE && !output.loaded);
        CHECK(!fixture_boundary_result && fixture_boundary_adapter_calls==1u &&
            fixture_boundary_sample_calls==(rejected?2u:1u) && !fixture_step.aborts && !tt_transport_busy());
    }
    /* Every invalid environment is checked both before invoking the adapter
     * and after its finalization. A TRUE pure sample cannot grant freshness,
     * restart the budget, publish output, or repeat the request. */
    for(unsigned stepped=0;stepped<2u;++stepped)for(unsigned after=0;after<2u;++after)
        for(unsigned effect=1u;effect<=7u;++effect) {
            boundary_request_init(stepped!=0u,TRUE);
            if(after)fixture_boundary_after=effect;else fixture_boundary_before=effect;
            CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
            CHECK(!fixture_boundary_result && fixture_boundary_adapter_calls==after &&
                fixture_boundary_sample_calls==(after?2u:0u) && tt_transport_state.actor_tick==1000u &&
                tt_transport_state.request.key_tick==1000u);
            TtTransportResult expected=effect==1u?TT_TRANSPORT_TIMEOUT:effect==5u?TT_TRANSPORT_CANCELLED:TT_TRANSPORT_STALE;
            CHECK(tt_transport_poll(request.serial,&output,&engine)==expected && !output.loaded && !tt_transport_busy());
            CHECK(post_calls==1u && engine_calls==(stepped?0u:1u) && fixture_step.advances==(stepped?1u:0u) &&
                fixture_step.aborts==(stepped?1u:0u) && !fixture_step.binds && !fixture_step.shows && !fixture_step.hides);
            if(effect==1u)CHECK(tt_transport_last_profile.environment_reason==TT_ENV_READ_TIME);
        }
    for(unsigned stepped=0;stepped<2u;++stepped) {
        boundary_request_init(stepped!=0u,TRUE);fixture_boundary_after=8u;
        CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
        CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_FAULT && !output.loaded && tt_transport_disabled &&
            fixture_boundary_adapter_calls==1u && fixture_boundary_sample_calls==2u && !tt_transport_busy());
        CHECK(tt_transport_start(&request)==TT_TRANSPORT_FAULT && post_calls==1u);
    }
}
static void profile_unavailable(uint64_t serial) {
    TtTransportProfile observed,zero={0};memset(&observed,0xFF,sizeof(observed));
    CHECK(!tt_transport_profile_snapshot(serial,&observed) && !memcmp(&observed,&zero,sizeof(zero)));
}
static TtTransportStepResult profile_step(void *opaque,const TtTransportStepCall *call) {
    (void)opaque;CHECK(call && call->abort_reason==TT_TRANSPORT_PENDING);
    tte_stage(141);tte_expression_profile_record(18);
    tte_boundary_profile_record(FALSE,23);tte_boundary_profile_record(TRUE,7);
    if(fixture_profile_unstable) {
        InterlockedIncrement(&tte_expression_profile_sequence);
        InterlockedIncrement(&tte_boundary_profile_sequence);
    }
    *call->engine_result=TTE_OK;return TT_STEP_FINISHED;
}
static void progress_unavailable(uint64_t serial) {
    TtTransportProgress p,zero={0};memset(&p,0xA5,sizeof(p));
    CHECK(!tt_transport_progress_snapshot(serial,&p) && !memcmp(&p,&zero,sizeof(p)));
}
static void progress_fixture(void) {
    TtTransportProgress p={0};TteResult engine=TTE_UNCONFIRMED;
    init();CHECK(!tt_transport_progress_snapshot(request.serial,NULL));
    progress_unavailable(0);progress_unavailable(request.serial);
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);
    DWORD tick=tt_transport_state.request.key_tick,actor=tt_transport_state.actor_tick;
    CHECK(tt_transport_progress_snapshot(request.serial,&p) && p.valid &&
        p.serial==request.serial && p.phase==TT_TRANSPORT_QUEUED && !p.actor_started && !p.callbacks);
    progress_unavailable(request.serial+1u);
    AcquireSRWLockExclusive(&tt_transport_lock);
    progress_unavailable(request.serial); /* TryShared never waits behind actor ownership. */
    ReleaseSRWLockExclusive(&tt_transport_lock);
    CHECK(tt_transport_state.request.key_tick==tick && tt_transport_state.actor_tick==actor &&
        !engine_calls && post_calls==1u);
    fixture_progress_engine=fixture_progress_tail=TRUE;deliver(&fixture_message,PM_REMOVE);
    CHECK(!fixture_progress_engine && !fixture_progress_tail);
    CHECK(tt_transport_progress_snapshot(request.serial,&p) && p.phase==TT_TRANSPORT_DONE &&
        p.actor_started && !p.callbacks);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE);
    progress_unavailable(request.serial);

    phased();fixture_step.abort_yields=TRUE;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_progress_snapshot(request.serial,&p) && p.phase==TT_TRANSPORT_WAITING &&
        p.actor_started && !p.callbacks);
    tick=tt_transport_state.request.key_tick;actor=tt_transport_state.actor_tick;
    fixture_tick=actor+TT_TRANSPORT_READ_MS;
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && tt_transport_busy());
    CHECK(tt_transport_progress_snapshot(request.serial,&p) && p.phase==TT_TRANSPORT_WAITING && p.actor_started);
    CHECK(tt_transport_state.request.key_tick==tick && tt_transport_state.actor_tick==actor &&
        !fixture_step.aborts && fixture_step.shows==1u);
    CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_progress_snapshot(request.serial,&p) && p.phase==TT_TRANSPORT_WAITING &&
        p.actor_started && fixture_step.aborts==1u && fixture_step.hides==1u);
    fixture_step.hidden=TRUE;CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_progress_snapshot(request.serial,&p) && p.phase==TT_TRANSPORT_DONE && p.actor_started);
    CHECK(tt_transport_state.request.key_tick==tick && tt_transport_state.actor_tick==actor);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT);
    progress_unavailable(request.serial);

    phased();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);
    tt_transport_cancel(request.serial);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_progress_snapshot(request.serial,&p) && p.phase==TT_TRANSPORT_DONE &&
        !p.actor_started && fixture_step.aborts==1u && !fixture_step.advances);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED);
    progress_unavailable(request.serial);
}
static void profile_fixture(void) {
    TteResult engine=TTE_UNCONFIRMED;TtTransportProfile observed={0};
    init();CHECK(!tt_transport_profile_snapshot(request.serial,NULL));profile_unavailable(request.serial);
    request.step=profile_step;request.step_opaque=&fixture_step;request.step_resident=TRUE;
    tte_stage(888);tte_expression_profile_reset();tte_expression_profile_record(800);
    tte_boundary_profile_reset();tte_boundary_profile_record(TRUE,800);
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);profile_unavailable(request.serial);
    fixture_profile_tail=TRUE;deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_state.phase==TT_TRANSPORT_DONE);profile_unavailable(request.serial);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE);
    CHECK(tt_transport_profile_snapshot(request.serial,&observed) && observed.valid &&
        observed.serial==request.serial && observed.engine_stage_valid && observed.engine_stage==141u &&
        observed.expression_valid && observed.expression.call_count==1u && observed.expression.total_ticks==18u &&
        observed.boundary_valid && observed.boundary.boundary_calls==1u && observed.boundary.boundary_ticks==23u &&
        observed.boundary.factory_calls==1u && observed.boundary.factory_ticks==7u);
    profile_unavailable(0);profile_unavailable(request.serial+1u);
    /* New request queued/cancelled before its first callback cannot inherit
     * any stage or counters, even after a previously successful serial. */
    uint64_t previous=request.serial;++request.serial;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);
    profile_unavailable(previous);profile_unavailable(request.serial);
    tt_transport_cancel(request.serial);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED);
    profile_unavailable(request.serial);profile_unavailable(previous);

    /* A stepped queued abort executes cleanup but never the first normal
     * engine advance. Its old global stage is therefore not attributable. */
    phased();tte_stage(888);
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);tt_transport_cancel(request.serial);
    deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED &&
        fixture_step.aborts==1u && !fixture_step.advances);
    CHECK(tt_transport_profile_snapshot(request.serial,&observed) && observed.valid &&
        !observed.engine_stage_valid && !observed.engine_stage && !observed.expression_valid &&
        !observed.expression.call_count && !observed.boundary_valid && !observed.boundary.boundary_calls);

    init();request.source_proof=op_full_source;fixture_full_source=FALSE;tte_stage(888);
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_STALE);
    CHECK(tt_transport_profile_snapshot(request.serial,&observed) && observed.valid &&
        observed.source_calls==1u && observed.source_failure==2u && !observed.engine_stage_valid &&
        !observed.engine_stage && !observed.expression_valid && !observed.expression.call_count &&
        !observed.boundary_valid && !observed.boundary.boundary_calls);

    init();request.step=profile_step;request.step_opaque=&fixture_step;request.step_resident=TRUE;
    fixture_profile_unstable=TRUE;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    InterlockedIncrement(&tte_expression_profile_sequence);InterlockedIncrement(&tte_boundary_profile_sequence);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE);
    CHECK(tt_transport_profile_snapshot(request.serial,&observed) && observed.engine_stage_valid &&
        !observed.expression_valid && !observed.expression.frequency && !observed.expression.call_count &&
        !observed.boundary_valid && !observed.boundary.frequency && !observed.boundary.boundary_calls);

    phased();
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    DWORD began=tt_transport_state.actor_tick;
    CHECK(tt_transport_state.phase==TT_TRANSPORT_WAITING && began==1000u);
    fixture_tick=began+TT_TRANSPORT_READ_MS;
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && tt_transport_busy());
    profile_unavailable(request.serial);
    CHECK(tt_transport_state.actor_tick==began && request.key_tick==1000u);
    CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && !tt_transport_busy());
    CHECK(tt_transport_profile_snapshot(request.serial,&observed) && observed.serial==request.serial &&
        observed.environment_reason==TT_ENV_READ_TIME && fixture_step.aborts==1u);

    init();tte_stage(888);
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE);
    CHECK(tt_transport_profile_snapshot(request.serial,&observed) && !observed.engine_stage_valid &&
        !observed.engine_stage && observed.expression_valid && !observed.expression.call_count &&
        observed.boundary_valid && !observed.boundary.boundary_calls);
}
int main(void) {
    scoped_step_wait_cost();
    progress_fixture();profile_fixture();
    TteResult engine=TTE_UNCONFIRMED;MSG saved;
    boundary_profile_fixture();read_boundary_fixture();ownership_fixture();
    init();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);CHECK(post_calls==1 && hook_calls==1);
    CHECK(tt_transport_busy());fixture_tail_poll=TRUE;deliver(&fixture_message,PM_REMOVE);
    CHECK(fixture_message.message==WM_NULL && engine_calls==1 && tt_transport_busy());
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE && engine==TTE_OK && output.loaded);
    CHECK(!tt_transport_busy());

    init();request.opaque_resident=FALSE;CHECK(tt_transport_start(&request)==TT_TRANSPORT_REFUSED);
    CHECK(!post_calls && !engine_calls);
    init();fixture_tick=1500;CHECK(tt_transport_start(&request)==TT_TRANSPORT_TIMEOUT && !post_calls);
    init();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);fixture_tick=1500;
    deliver(&fixture_message,PM_REMOVE);
    CHECK(!engine_calls && !tt_transport_state.actor_started && fixture_message.message==WM_NULL);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && !output.loaded);
    init();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);fixture_tick=1499;fixture_gui_advance=1;
    deliver(&fixture_message,PM_REMOVE);
    CHECK(!engine_calls && !tt_transport_state.actor_started && fixture_tick==1500);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && !output.loaded);
    init();fixture_body=7;CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);fixture_tick=1499;
    deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_state.actor_tick==1499 && fixture_tick==1999 && engine_calls==1);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE && output.loaded);
    init();fixture_key=VK_RMENU;CHECK(tt_transport_start(&request)==TT_TRANSPORT_STALE && !post_calls);
    init();fixture_key=VK_LMENU;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_STALE && tt_transport_environment_reason==TT_ENV_MODIFIERS);
    fixture_alt=TT_ALT_DOWN;CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE && output.loaded);
    init();fixture_key=VK_LMENU;fixture_alt=TT_ALT_DOWN;fixture_body=10;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE && output.loaded &&
          fixture_alt==TT_ALT_RELEASED && tt_transport_last_profile.environment_reason==TT_ENV_NONE);
    init();fixture_key=VK_LMENU;fixture_alt=TT_ALT_DOWN;fixture_body=11;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_STALE && !output.loaded &&
          tt_transport_last_profile.environment_reason==TT_ENV_MODIFIERS);
    init();fixture_key=VK_INSERT;CHECK(tt_transport_start(&request)==TT_TRANSPORT_STALE);
    init();fixture_pause=1;CHECK(tt_transport_start(&request)==TT_TRANSPORT_STALE);
    init();fixture_generation=1;CHECK(tt_transport_start(&request)==TT_TRANSPORT_STALE);
    init();fixture_capture=TRUE;CHECK(tt_transport_start(&request)==TT_TRANSPORT_STALE);
    init();fixture_focus=FALSE;CHECK(tt_transport_start(&request)==TT_TRANSPORT_STALE);
    init();fixture_post=FALSE;CHECK(tt_transport_start(&request)==TT_TRANSPORT_REFUSED && !tt_transport_busy());
    init();fixture_hook=FALSE;CHECK(tt_transport_start(&request)==TT_TRANSPORT_REFUSED && !post_calls);

    init();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);saved=fixture_message;
    fixture_tick=1500;CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && !tt_transport_busy());
    request.serial=11;request.key_tick=fixture_tick;CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);
    deliver(&saved,PM_REMOVE);CHECK(!engine_calls && saved.message==WM_NULL);
    deliver(&fixture_message,PM_REMOVE);CHECK(engine_calls==1);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE && output.loaded);

    init();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);saved=fixture_message;
    deliver(&fixture_message,PM_NOREMOVE);CHECK(!engine_calls && fixture_message.message==0xC111);
    fixture_message.hwnd=(HWND)(uintptr_t)0x11110;deliver(&fixture_message,PM_REMOVE);
    CHECK(!engine_calls && fixture_message.message==0xC111);deliver(&saved,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE);

    init();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);saved=fixture_message;
    tt_transport_cancel(request.serial);CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED);
    deliver(&saved,PM_REMOVE);CHECK(!engine_calls && !tt_transport_busy());
    init();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);fixture_source=FALSE;deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_STALE && !output.loaded && !engine_calls);
    init();fixture_body=1;CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && !output.loaded);
    init();fixture_body=2;CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && !output.loaded && !tt_transport_busy());
    init();fixture_body=9;CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && !output.loaded);
    init();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    fixture_tick=3000;
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && !output.loaded && !tt_transport_busy());
    init();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    fixture_tick=2999;fixture_gui_advance=1;
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT &&
          fixture_tick==3000 && !output.loaded && !tt_transport_busy());
    init();fixture_tick=3500;
    CHECK(tt_transport_environment_at(&request,FALSE,TRUE,2500)==TT_TRANSPORT_TIMEOUT); /* Key cap wins independently. */
    init();request.source_proof=op_full_source;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE && output.loaded && fixture_full_calls==2u);
    init();request.source_proof=op_full_source;fixture_full_source=FALSE;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_STALE && !output.loaded &&
          !engine_calls && fixture_full_calls==1u);
    init();request.source_proof=op_full_source;fixture_body=8;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_STALE && !output.loaded &&
          engine_calls==1u && fixture_source && fixture_full_calls==2u && tt_transport_last_profile.source_failure==2u);
    init();fixture_body=3;CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_STALE && !output.loaded);
    init();fixture_body=4;CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_FAULT && !output.loaded);
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_FAULT);
    init();fixture_body=5;CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED && !output.loaded && unhook_calls==1);
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_REFUSED);
    init();fixture_body=6;CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE && engine==TTE_NO_TOOLTIP && !output.loaded);

    init();char header[]="TYPE,target";request.kind=TT_TRANSPORT_NESTED;request.actual_text=0x98760;request.raw_header=header;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);header[0]='X';deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE && nested_calls==1);
    init();fixture_tick=20;request.key_tick=UINT32_MAX-200u;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE);
    init();fixture_tick=UINT32_MAX-100u;request.key_tick=UINT32_MAX-200u;fixture_body=7;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE && output.loaded);
    init();fixture_tick=UINT32_MAX-100u;request.key_tick=UINT32_MAX-200u;fixture_body=1;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && !output.loaded);
    init();fixture_tick=UINT32_MAX-100u;request.key_tick=UINT32_MAX-200u;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);fixture_tick=299;
    deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && !output.loaded && !engine_calls);

    phased();request.step_resident=FALSE;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_REFUSED && !post_calls);
    phased();request.step_opaque=NULL;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_REFUSED && !post_calls);

    /* Multiple messages belong to one request and one actor budget. Neither
     * a duplicate token nor a wake without a completed frame repeats Show. */
    phased();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);saved=fixture_message;
    fixture_step_tail_wake=fixture_tail_poll=TRUE;deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_state.phase==TT_TRANSPORT_WAITING && tt_transport_busy() &&
          fixture_step.binds==1u && fixture_step.shows==1u && !fixture_step.hides && !engine_calls);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_PENDING && !output.loaded);
    ULONG_PTR first_token=saved.wParam;
    CHECK(tt_transport_wake() && !tt_transport_wake() && post_calls==2u &&
          fixture_message.wParam!=first_token);
    deliver(&saved,PM_REMOVE);
    CHECK(fixture_step.advances==1u && tt_transport_state.wake_queued);
    saved=fixture_message;deliver(&fixture_message,PM_REMOVE);
    CHECK(fixture_step.advances==2u && fixture_step.shows==1u && !fixture_step.hides);
    deliver(&saved,PM_REMOVE);CHECK(fixture_step.advances==2u && !tt_transport_state.wake_queued);
    fixture_tick=1600;CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(fixture_step.advances==3u && tt_transport_state.actor_tick==1000u &&
          tt_transport_state.request.key_tick==1000u && tt_transport_state.request.serial==10u);
    fixture_tick=1700;fixture_step.frame_complete=TRUE;
    CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(fixture_step.shows==1u && fixture_step.hides==1u && tt_transport_busy());
    fixture_tick=1800;CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(fixture_step.hides==1u && tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_PENDING);
    fixture_tick=1900;fixture_step.hidden=TRUE;CHECK(tt_transport_wake());
    fixture_tail_poll=TRUE;deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_COMPLETE && engine==TTE_OK &&
          output.loaded && !tt_transport_busy() && !engine_calls && !fixture_step.aborts &&
          fixture_step.binds==1u && fixture_step.shows==1u && fixture_step.hides==1u);

    /* Timeout publishes refusal while keeping resident cleanup busy. Focus,
     * pause and generation guards stay closed during the abort callback. */
    phased();fixture_step.abort_yields=TRUE;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    fixture_tick=3000;
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && !output.loaded && tt_transport_busy());
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && !fixture_step.hides);
    request.key_tick=fixture_tick;CHECK(tt_transport_start(&request)==TT_TRANSPORT_BUSY);
    fixture_focus=FALSE;fixture_pause=fixture_generation=1;
    CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(fixture_step.aborts==1u && fixture_step.last_abort==TT_TRANSPORT_TIMEOUT &&
          fixture_step.hides==1u && fixture_step.advances==1u && tt_transport_busy() &&
          tt_transport_state.actor_tick==1000u && tt_transport_state.request.key_tick==1000u);
    fixture_step.hidden=TRUE;CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && !output.loaded &&
          !tt_transport_busy() && fixture_step.aborts==2u && fixture_step.hides==1u);

    phased();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);fixture_tick=1500;
    deliver(&fixture_message,PM_REMOVE);
    CHECK(!tt_transport_state.actor_started && !fixture_step.advances && !fixture_step.shows &&
          fixture_step.aborts==1u && fixture_step.last_abort==TT_TRANSPORT_TIMEOUT);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_TIMEOUT && !output.loaded);
    phased();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);tt_transport_cancel(request.serial);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED && tt_transport_busy());
    deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED && !output.loaded &&
          fixture_step.aborts==1u && !fixture_step.shows && !fixture_step.advances);
    phased();fixture_step.body=2u;CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);
    deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED && !output.loaded &&
          fixture_step.advances==1u && fixture_step.aborts==1u && fixture_step.hides==1u);

    /* Stop retains the hook until ownership-only cleanup finishes; yielded
     * cleanup is resumed by an explicit provider wake, not an automatic loop. */
    phased();fixture_step.abort_yields=TRUE;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    tt_transport_stop();tt_transport_stop();
    CHECK(post_calls==2u && !unhook_calls && tt_transport_hook && tt_transport_busy());
    fixture_focus=FALSE;fixture_pause=1;deliver(&fixture_message,PM_REMOVE);
    CHECK(fixture_step.aborts==1u && fixture_step.hides==1u && !unhook_calls && post_calls==2u &&
          tt_transport_state.phase==TT_TRANSPORT_WAITING);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED && tt_transport_busy());
    fixture_step.hidden=TRUE;CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(unhook_calls==1u && !tt_transport_hook && fixture_step.hides==1u);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED && !tt_transport_busy());
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_REFUSED);
    phased();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);tt_transport_stop();
    CHECK(!unhook_calls);deliver(&fixture_message,PM_REMOVE);
    CHECK(unhook_calls==1u && fixture_step.aborts==1u && !fixture_step.shows && !fixture_step.advances);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED);
    phased();fixture_step.body=3u;CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);
    deliver(&fixture_message,PM_REMOVE);
    CHECK(unhook_calls==1u && fixture_step.aborts==1u && fixture_step.hides==1u);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED && !output.loaded);
    phased();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);fixture_tail_stop=TRUE;
    deliver(&fixture_message,PM_REMOVE);
    CHECK(post_calls==2u && tt_transport_state.wake_queued && !unhook_calls && !fixture_step.aborts);
    deliver(&fixture_message,PM_REMOVE);
    CHECK(unhook_calls==1u && fixture_step.aborts==1u && fixture_step.hides==1u);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED && !output.loaded);
    phased();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    fixture_step.phase=2u;fixture_step.hidden=TRUE;CHECK(tt_transport_wake());fixture_tail_stop=TRUE;
    deliver(&fixture_message,PM_REMOVE);
    CHECK(unhook_calls==1u && post_calls==2u && !fixture_step.aborts);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED && !output.loaded);

    phased();request.source_proof=op_full_source;fixture_full_source=FALSE;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_STALE && !output.loaded &&
          fixture_step.aborts==1u && !fixture_step.advances && !fixture_step.shows && fixture_full_calls==1u);
    phased();request.source_proof=op_full_source;fixture_step.body=4u;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_STALE && !output.loaded &&
          fixture_step.advances==1u && fixture_step.aborts==1u && fixture_step.hides==1u);

    phased();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    fixture_step.quarantine=TRUE;fixture_source=FALSE;CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_STALE && !output.loaded &&
          !tt_transport_busy() && !tt_transport_disabled && fixture_step.aborts==1u && !fixture_step.hides);
    phased();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&fixture_message,PM_REMOVE);
    fixture_post=FALSE;CHECK(!tt_transport_wake());
    CHECK(tt_transport_busy() && tt_transport_state.phase==TT_TRANSPORT_WAITING && !tt_transport_state.wake_queued &&
          tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_REFUSED);
    fixture_post=TRUE;CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_REFUSED && !output.loaded &&
          fixture_step.advances==1u && fixture_step.aborts==1u && fixture_step.hides==1u);

    /* Old serial/token must not advance a new resident request. */
    phased();CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);saved=fixture_message;
    tt_transport_cancel(request.serial);deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED);
    ZeroMemory(&fixture_step,sizeof(fixture_step));++request.serial;
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);deliver(&saved,PM_REMOVE);
    CHECK(!fixture_step.advances && tt_transport_state.phase==TT_TRANSPORT_QUEUED);
    deliver(&fixture_message,PM_REMOVE);CHECK(fixture_step.advances==1u && fixture_step.shows==1u);
    tt_transport_cancel(request.serial);CHECK(tt_transport_wake());deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_CANCELLED && !output.loaded);
    phased();fixture_step.body=5u;CHECK(tt_transport_start(&request)==TT_TRANSPORT_PENDING);
    deliver(&fixture_message,PM_REMOVE);
    CHECK(tt_transport_poll(request.serial,&output,&engine)==TT_TRANSPORT_FAULT && !output.loaded &&
          tt_transport_disabled && !tt_transport_busy());
    CHECK(tt_transport_start(&request)==TT_TRANSPORT_FAULT);
    printf("Tooltip HWND transport: %u PASS (own synthetic queue, no EU5/hook/native call).\n",checks);return 0;
}

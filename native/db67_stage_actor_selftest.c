/* Real stage actor and dispatcher with a deterministic message queue. Native
 * helper callbacks are controlled boundaries, not copies of their algorithms.
 * No actual HWND/hooks/input/pipe/process read or game function is used. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static DWORD f_tick=1000,f_thread=11;static uintptr_t f_base=UINT64_C(0x140000000);
static HWND f_window=(HWND)(uintptr_t)0x1234;
static BOOL f_post_ok=TRUE,f_hook_ok=TRUE,f_pin_ok=TRUE;
static unsigned f_posts,f_hooks,f_unhooks,f_next,f_rpm,f_register,f_pin;
static DWORD f_hook_delay;static MSG f_message;
static DWORD WINAPI f_gettick(void){return f_tick;}
static DWORD WINAPI f_getthread(void){return f_thread;}
static HWND WINAPI f_foreground(void){return NULL;}
static UINT WINAPI f_register_message(LPCWSTR name){(void)name;++f_register;return 0xC123;}
static BOOL WINAPI f_module(DWORD flags,LPCWSTR name,HMODULE *out){(void)flags;(void)name;++f_pin;*out=f_pin_ok?(HMODULE)(uintptr_t)0x50000:NULL;return f_pin_ok;}
static HHOOK WINAPI f_hook(int kind,HOOKPROC proc,HINSTANCE module,DWORD thread){(void)kind;(void)proc;(void)module;(void)thread;++f_hooks;f_tick+=f_hook_delay;return f_hook_ok?(HHOOK)(uintptr_t)0x60000:NULL;}
static BOOL WINAPI f_post(HWND window,UINT message,WPARAM w,LPARAM l){++f_posts;f_message=(MSG){.hwnd=window,.message=message,.wParam=w,.lParam=l};return f_post_ok;}
static BOOL WINAPI f_unhook(HHOOK hook){(void)hook;++f_unhooks;return TRUE;}
static LRESULT WINAPI f_callnext(HHOOK hook,int code,WPARAM w,LPARAM l){(void)hook;(void)code;(void)w;(void)l;++f_next;return 0;}
static BOOL WINAPI f_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got){(void)process;(void)address;(void)out;(void)size;if(got)*got=0;++f_rpm;return FALSE;}
#define GetTickCount f_gettick
#define GetCurrentThreadId f_getthread
#define GetForegroundWindow f_foreground
#define GetModuleHandleW(x) ((HMODULE)f_base)
#define GetModuleHandleExW f_module
#define RegisterWindowMessageW f_register_message
#define SetWindowsHookExW f_hook
#define PostMessageW f_post
#define UnhookWindowsHookEx f_unhook
#define CallNextHookEx f_callnext
#define ReadProcessMemory f_read
#define EU5ACCESS_READONLY_RESEARCH
#define EU5ACCESS_DB67_STAGE_CORE
#define EU5ACCESS_DB67_STAGE_SELFTEST
#define EU5ACCESS_DB67_ACTOR_SELFTEST
#include "db67_stage_profile.h"
#include "eu5access_inprocess.c"
#include "db67_stage.h"
static BOOL f_fresh_ok;static DWORD f_fresh_delay;
static unsigned f_validations,f_picks,f_modes,f_identities,f_events,f_reenter;
static unsigned f_fail_validate,f_fail_pick,f_fail_modes,f_fail_identity,f_fault_event,f_unconsumed;
static unsigned f_cancel_event,f_cancel_validate,f_cancel_pick,f_cancel_mode,f_stop_event,f_fault_mode;
static BOOL f_running_preserved,f_running_poll;
static unsigned f_order[64],f_order_count,f_event_types[4];
static float f_event_points[4][2];static unsigned char f_before_consumed[4];
static BOOL s67_request_fresh(const S67Request *r,BOOL after){(void)after;f_tick+=f_fresh_delay;f_fresh_delay=0;return r && f_fresh_ok && !InterlockedCompareExchange(&stop_requested,0,0) && !InterlockedCompareExchange(&navigation_paused,0,0) && r->generation==InterlockedCompareExchange(&pause_generation,0,0);}
static BOOL s67d_validate(const S67Request *r,S67Target *target,const Db67AnimationSource *expected,Db67AnimationSource *source){if(expected && (expected->tag!=DB67_ANIMATION_SOURCE_TAG || expected->target.button!=r->target.button))return FALSE;ZeroMemory(source,sizeof(*source));source->tag=DB67_ANIMATION_SOURCE_TAG;source->target.button=r->target.button;++f_validations;f_order[f_order_count++]=1;*target=r->target;if(f_cancel_validate==f_validations)f_fresh_ok=FALSE;return f_fail_validate!=f_validations;}
static BOOL s67d_pick(const S67Request *r,float point[2]){(void)r;++f_picks;f_order[f_order_count++]=2;point[0]=100.0f;point[1]=50.0f;if(f_cancel_pick)f_fresh_ok=FALSE;return !f_fail_pick;}
static void f_mode_fault(void);
static BOOL s67d_modes(const S67Request *r){(void)r;++f_modes;f_order[f_order_count++]=3;if(f_cancel_mode)f_fresh_ok=FALSE;if(f_fault_mode){f_mode_fault();return FALSE;}return !f_fail_modes;}
static BOOL s67d_identity(const S67Request *r,const Db67AnimationSource *source){if(!source || source->tag!=DB67_ANIMATION_SOURCE_TAG || source->target.button!=r->target.button)return FALSE;++f_identities;f_order[f_order_count++]=4;return !f_fail_identity;}
static BOOL s67d_event(const S67Request *r,MenuPrimaryEvent *event);
#include "db67_stage_actor.inc"
static void f_mode_fault(void){InterlockedExchange(&s67_actor_disabled,1);}
static BOOL s67d_event(const S67Request *r,MenuPrimaryEvent *event){
    (void)r;unsigned index=f_events++;if(index>=4)return FALSE;f_order[f_order_count++]=event->type;
    f_event_types[index]=event->type;memcpy(f_event_points[index],event->point,sizeof(event->point));
    f_before_consumed[index]=((unsigned char *)event)[6];
    if(f_reenter && index==0){MSG again=f_message;s67_actor_message_proc(HC_ACTION,PM_REMOVE,(LPARAM)&again);}
    if(f_stop_event==index+1){
        S67ActorResult pending;s67_actor_stop();
        f_running_preserved=s67_actor_pending() && s67_actor_request_identity(r,&s67_actor_request);
        f_running_poll=s67_actor_poll(&pending);
    }
    if(f_cancel_event==index+1)f_fresh_ok=FALSE;
    if(f_fault_event==index+1)return FALSE;
    if(f_unconsumed!=index+1)((unsigned char *)event)[6]=1;
    return TRUE;
}
/* Reader implementation has its own graph fixture. None is reachable here. */
static BOOL s67_discover(S67Snapshot *out){ZeroMemory(out,sizeof(*out));return FALSE;}
static Context s67_read_menu(const Menu *m,WCHAR labels[MENU_COUNT][64]){(void)m;ZeroMemory(labels,MENU_COUNT*64*sizeof(WCHAR));return CONTEXT_LOST;}
static BOOL s67_surface_read(const Menu *m,S67Surface *out){(void)m;ZeroMemory(out,sizeof(*out));return FALSE;}
static BOOL s67_surface_same_identity(const S67Surface *a,const S67Surface *b){(void)a;(void)b;return FALSE;}
static BOOL s67_prepare_target(const S67Snapshot *s,unsigned op,S67Target *out){(void)s;(void)op;ZeroMemory(out,sizeof(*out));return FALSE;}
static BOOL s67_target_current(const S67Request *r,S67Target *out){(void)r;ZeroMemory(out,sizeof(*out));return FALSE;}
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL line=%u condition=%s\n",(unsigned)__LINE__,#x);return 1;}}while(0)
static void reset(void){
    f_tick=1000;f_thread=11;f_post_ok=f_hook_ok=f_pin_ok=f_fresh_ok=TRUE;
    f_posts=f_hooks=f_unhooks=f_next=f_rpm=f_register=f_pin=f_hook_delay=f_fresh_delay=0;
    f_validations=f_picks=f_modes=f_identities=f_events=f_reenter=0;
    f_fail_validate=f_fail_pick=f_fail_modes=f_fail_identity=f_fault_event=f_unconsumed=0;
    f_cancel_event=f_cancel_validate=f_cancel_pick=f_cancel_mode=f_order_count=f_stop_event=f_fault_mode=0;f_running_preserved=f_running_poll=FALSE;
    ZeroMemory(f_order,sizeof(f_order));ZeroMemory(f_event_types,sizeof(f_event_types));ZeroMemory(f_before_consumed,sizeof(f_before_consumed));
    ZeroMemory(&f_message,sizeof(f_message));ZeroMemory(&s67_actor_request,sizeof(s67_actor_request));ZeroMemory(&s67_actor_result,sizeof(s67_actor_result));
    s67_actor_phase=S67_JOB_IDLE;s67_actor_sent=s67_actor_thread=0;s67_actor_window=NULL;s67_actor_hook=NULL;s67_actor_message=0;
    s67_actor_token=s67_actor_message_token=0;InterlockedExchange(&s67_actor_disabled,0);InterlockedExchange(&s67_actor_stopping,0);
    InterlockedExchange(&stop_requested,0);InterlockedExchange(&navigation_paused,0);InterlockedExchange(&pause_generation,0);
    ZeroMemory(db_records,sizeof(db_records));db_active=db_count=1;db_records[0].state=DB_VALIDATING;db_nonce=9;
}
static S67Request request(unsigned operation){
    S67Request r={.origin=S67_ORIGIN_DIAGNOSTIC,.operation=operation,.serial=1,.ticket=2,.diagnostic_serial=1,.diagnostic_session=9,
        .accepted=1000,.window=f_window,.thread=19};
    r.menu.root_snapshot=TRUE;r.menu.panel=0x22000;r.menu.count=9;r.menu.found.tool_dialog_count=2;
    r.menu.found.settings_windows=r.menu.found.achievements_windows=1;
    for(unsigned id=1;id<10;++id){r.menu.order[id-1]=id;r.menu.found.buttons[id]=r.menu.found.textboxes[id]=1;
        r.menu.found.button[id]=(Candidate){0x30000+id*0x100,0x22000,0x204000};
        r.menu.found.textbox[id]=(Candidate){0x40000+id*0x100,r.menu.found.button[id].address,0x204020};}
    r.before.view=(S67SurfaceNode){.address=0x51000,.parent=0x52000,.context=0x53000,.root=0x54000,.state=operation==16?S67_SHOWN:S67_HIDDEN};
    r.before.document=r.before.view;r.before.document.address=0x55000;
    r.target=(S67Target){.entry_id=operation,.button=0x60000,.textbox=0x61000,.inner=operation==16?0x62000:0,
        .context=0x53000,.root=0x54000,.special=0x56000,.manager=0x70000,.single=0x71000,.depth=2};
    r.target.chain[0]=(Link){r.target.textbox,f_base+TEXT_VTABLE_RVA,r.target.button};
    r.target.chain[1]=(Link){r.target.button,f_base+BUTTON_VTABLE_RVA,0x22000};wcscpy(r.target.label,operation==16?L"Wstecz":L"Twórcy");return r;
}
static void deliver(MSG message,int code,WPARAM removed,DWORD thread){f_thread=thread;s67_actor_message_proc(code,removed,(LPARAM)&message);f_thread=11;}
static void complete(void){deliver(f_message,HC_ACTION,PM_REMOVE,19);}
static BOOL no_native(void){return !f_events && !f_rpm;}
int main(void){
    S67Request r,copy;S67ActorResult result;MSG old;
    reset();r=request(8);CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));CHECK(f_posts==1 && f_hooks==1 && f_pin==1 && s67_actor_pending());
    complete();CHECK(s67_actor_poll(&result));CHECK(result.serial==r.serial && result.ticket==r.ticket && result.state==S67_ACTOR_COMPLETED);
    CHECK(result.dispatched && result.native_phase==2 && f_events==2 && f_event_types[0]==12 && f_event_types[1]==13);
    CHECK(f_event_points[0][0]==100.0f && f_event_points[1][1]==50.0f && !f_before_consumed[0] && !f_before_consumed[1]);
    CHECK(f_validations==2 && f_picks==1 && f_modes==1 && f_identities==1);
    const unsigned expected_order[7]={1,2,3,1,12,4,13};CHECK(f_order_count==7 && !memcmp(f_order,expected_order,sizeof(expected_order)));
    CHECK(!s67_actor_poll(&result) && !s67_actor_pending());
    CHECK(db_records[0].state==DB_VALIDATING && (db_records[0].observed_phases&2u) && !db_records[0].foreground_phases && !f_rpm);
    reset();r=request(16);CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));complete();CHECK(s67_actor_poll(&result) && result.state==S67_ACTOR_COMPLETED && f_events==2);
    reset();r=request(8);CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));old=f_message;
    deliver(old,HC_ACTION,PM_NOREMOVE,19);CHECK(no_native() && s67_actor_pending());
    MSG changed=old;changed.hwnd=(HWND)(uintptr_t)0x5678;deliver(changed,HC_ACTION,PM_REMOVE,19);CHECK(no_native() && s67_actor_phase==S67_JOB_QUEUED);
    changed=old;++changed.wParam;deliver(changed,HC_ACTION,PM_REMOVE,19);CHECK(no_native() && s67_actor_phase==S67_JOB_QUEUED);
    changed=old;changed.lParam=1;deliver(changed,HC_ACTION,PM_REMOVE,19);CHECK(no_native() && s67_actor_phase==S67_JOB_QUEUED);
    deliver(old,-1,PM_REMOVE,19);CHECK(no_native() && s67_actor_phase==S67_JOB_QUEUED);
    f_tick=1500;CHECK(s67_actor_poll(&result) && result.state==S67_ACTOR_TIMEOUT && !result.dispatched);
    deliver(old,HC_ACTION,PM_REMOVE,19);CHECK(no_native() && !s67_actor_pending());
    r.serial=2;r.ticket=3;r.accepted=f_tick;CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));MSG newer=f_message;
    deliver(old,HC_ACTION,PM_REMOVE,19);CHECK(no_native() && s67_actor_phase==S67_JOB_QUEUED);deliver(newer,HC_ACTION,PM_REMOVE,19);
    CHECK(s67_actor_poll(&result) && result.serial==2 && result.state==S67_ACTOR_COMPLETED && f_events==2);
    reset();r=request(8);CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));deliver(f_message,HC_ACTION,PM_REMOVE,20);
    CHECK(s67_actor_poll(&result) && result.state==S67_ACTOR_REFUSED && no_native());
    reset();r=request(8);CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));f_tick=1499;f_fresh_delay=2;complete();
    CHECK(s67_actor_poll(&result) && result.state==S67_ACTOR_REFUSED && no_native());
    reset();r=request(8);CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));InterlockedExchange(&navigation_paused,1);complete();
    CHECK(s67_actor_poll(&result) && result.state==S67_ACTOR_REFUSED && no_native());
    reset();r=request(8);CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));InterlockedIncrement(&pause_generation);complete();
    CHECK(s67_actor_poll(&result) && result.state==S67_ACTOR_REFUSED && no_native());
    reset();r=request(8);CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));InterlockedExchange(&stop_requested,1);complete();
    CHECK(s67_actor_poll(&result) && result.state==S67_ACTOR_REFUSED && no_native());
    reset();r=request(8);f_post_ok=FALSE;CHECK(!s67_actor_post((HMODULE)(uintptr_t)1,&r));CHECK(!s67_actor_pending() && no_native() && !s67_actor_poll(&result));
    f_post_ok=TRUE;r.serial=2;r.ticket=3;CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));complete();CHECK(s67_actor_poll(&result) && f_events==2);
    reset();r=request(8);f_hook_ok=FALSE;CHECK(!s67_actor_post((HMODULE)(uintptr_t)1,&r));CHECK(f_posts==0 && f_pin==1 && !s67_actor_pending());
    reset();r=request(8);f_pin_ok=FALSE;CHECK(!s67_actor_post((HMODULE)(uintptr_t)1,&r));CHECK(f_hooks==0 && f_posts==0 && !s67_actor_pending());
    reset();r=request(8);r.key_tick=1000;CHECK(!s67_actor_post((HMODULE)(uintptr_t)1,&r));CHECK(f_hooks==0 && f_posts==0);
    reset();r=request(8);r.operation=1;r.target.entry_id=1;CHECK(!s67_actor_post((HMODULE)(uintptr_t)1,&r));CHECK(!f_hooks && !f_posts);
    reset();r=request(8);r.origin=S67_ORIGIN_PHYSICAL;r.diagnostic_serial=0;r.diagnostic_session=0;r.key_tick=1000;f_hook_delay=301;
    CHECK(!s67_actor_post((HMODULE)(uintptr_t)1,&r));CHECK(f_hooks==1 && f_posts==0 && no_native());
    reset();r=request(8);CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));old=f_message;s67_actor_stop();
    CHECK(s67_actor_poll(&result) && result.state==S67_ACTOR_CANCELLED && !result.dispatched);deliver(old,HC_ACTION,PM_REMOVE,19);CHECK(no_native() && f_unhooks==1);
    reset();r=request(8);CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));f_reenter=1;complete();CHECK(s67_actor_poll(&result) && result.state==S67_ACTOR_COMPLETED && f_events==2);
    /* Request object padding has no identity semantics. */
    reset();r=request(8);copy=r;unsigned padding=offsetof(S67Request,ticket)-(offsetof(S67Request,diagnostic_serial)+sizeof(r.diagnostic_serial));
    if(padding)memset((unsigned char *)&copy+offsetof(S67Request,diagnostic_serial)+sizeof(copy.diagnostic_serial),0xA5,padding);
    unsigned candidate_padding=sizeof(Candidate)-(offsetof(Candidate,state)+sizeof(copy.menu.found.settings.state));
    if(candidate_padding)memset((unsigned char *)&copy.menu.found.settings+offsetof(Candidate,state)+sizeof(copy.menu.found.settings.state),0xA5,candidate_padding);
    CHECK(s67_actor_request_identity(&r,&copy));copy.menu.found.settings.state++;CHECK(!s67_actor_request_identity(&r,&copy));
    copy=r;copy.menu.found.textbox_candidates[511].parent++;CHECK(!s67_actor_request_identity(&r,&copy));
    copy=r;copy.target.label[0]=L'X';CHECK(!s67_actor_request_identity(&r,&copy));
    copy=r;copy.before.document.context++;CHECK(!s67_actor_request_identity(&r,&copy));
    /* Real dispatcher sequencing; failure at each boundary blocks all later native events. */
    for(unsigned stage=1;stage<=2;++stage){reset();r=request(8);f_fail_validate=stage;CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));complete();CHECK(s67_actor_poll(&result) && result.state!=S67_ACTOR_COMPLETED && no_native());}
    reset();r=request(8);f_fail_pick=1;CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));complete();CHECK(s67_actor_poll(&result) && no_native() && !f_modes);
    reset();r=request(8);f_fail_modes=1;CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));complete();CHECK(s67_actor_poll(&result) && no_native());
    reset();r=request(8);f_cancel_mode=1;CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));complete();CHECK(s67_actor_poll(&result) && no_native());
    reset();r=request(8);f_fault_mode=1;CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));complete();
    CHECK(s67_actor_poll(&result) && result.state==S67_ACTOR_FAULT && !result.dispatched && !result.native_phase && no_native());
    CHECK(!strcmp(result.reason,"native_preflight_fault") && InterlockedCompareExchange(&s67_actor_disabled,0,0));
    ++r.serial;++r.ticket;CHECK(!s67_actor_post((HMODULE)(uintptr_t)1,&r));CHECK(f_posts==1 && f_modes==1 && !s67_actor_pending() && no_native());
    reset();r=request(8);f_fault_event=1;CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));complete();CHECK(s67_actor_poll(&result) && result.state!=S67_ACTOR_COMPLETED && result.dispatched && result.native_phase==1 && f_events==1 && InterlockedCompareExchange(&s67_actor_disabled,0,0));
    reset();r=request(8);f_unconsumed=1;CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));complete();CHECK(s67_actor_poll(&result) && result.state!=S67_ACTOR_COMPLETED && result.dispatched && result.native_phase==1 && f_events==1 && InterlockedCompareExchange(&s67_actor_disabled,0,0));
    reset();r=request(8);f_cancel_event=1;CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));complete();CHECK(s67_actor_poll(&result) && result.state!=S67_ACTOR_COMPLETED && result.native_phase==1 && f_events==1 && InterlockedCompareExchange(&s67_actor_disabled,0,0));
    reset();r=request(8);f_stop_event=1;CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));complete();
    CHECK(f_running_preserved && !f_running_poll && f_unhooks==1);
    CHECK(s67_actor_poll(&result) && result.state==S67_ACTOR_FAULT && result.dispatched && result.native_phase==1 && f_events==1);
    CHECK(InterlockedCompareExchange(&s67_actor_disabled,0,0) && !s67_actor_pending());
    reset();r=request(8);f_fail_identity=1;CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));complete();CHECK(s67_actor_poll(&result) && result.state!=S67_ACTOR_COMPLETED && result.native_phase==1 && f_events==1 && InterlockedCompareExchange(&s67_actor_disabled,0,0));
    reset();r=request(8);f_fault_event=2;CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));complete();CHECK(s67_actor_poll(&result) && result.state!=S67_ACTOR_COMPLETED && result.dispatched && result.native_phase==2 && f_events==2 && InterlockedCompareExchange(&s67_actor_disabled,0,0));
    reset();r=request(8);f_unconsumed=2;CHECK(s67_actor_post((HMODULE)(uintptr_t)1,&r));complete();CHECK(s67_actor_poll(&result) && result.state!=S67_ACTOR_COMPLETED && result.dispatched && result.native_phase==2 && f_events==2 && InterlockedCompareExchange(&s67_actor_disabled,0,0));
    CHECK(!f_rpm);printf("PASS db67_stage_actor checks=%u game_calls=0 real_hooks=0 input=0 process_reads=0\n",checks);return 0;
}

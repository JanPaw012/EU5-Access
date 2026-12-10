/* Broker/input fixture: synthetic public identities, fake clock/window and
 * reader/actor. No real HWND, hooks, pipe, process read, speech or game call. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <wchar.h>
static DWORD f_now=5000,f_thread=7;
static HWND f_window=(HWND)(uintptr_t)0x1234,f_foreground;
static unsigned f_rpm,f_focus_calls,f_next_calls,f_enumerate_advance;
static BOOL f_focus_success;
static SHORT f_keys[256];
static DWORD WINAPI fake_tick(void){return f_now;}
static DWORD WINAPI fake_pid(void){return 42;}
static DWORD WINAPI fake_thread(void){return f_thread;}
static HWND WINAPI fake_foreground(void){return f_foreground;}
static BOOL WINAPI fake_focus(HWND window){++f_focus_calls;if(f_focus_success)f_foreground=window;return f_focus_success;}
static BOOL WINAPI fake_window(HWND window){return window==f_window;}
static BOOL WINAPI fake_iconic(HWND window){(void)window;return FALSE;}
static DWORD WINAPI fake_window_thread(HWND window,LPDWORD pid){if(pid)*pid=window==f_window?42:43;return window==f_window?19:20;}
static int WINAPI fake_class(HWND window,LPWSTR out,int count){if(window!=f_window || count<4)return 0;wcscpy(out,L"EU5");return 3;}
static SHORT WINAPI fake_key(int key){return key>=0 && key<256?f_keys[key]:0;}
static LRESULT WINAPI fake_next(HHOOK hook,int code,WPARAM w,LPARAM l){(void)hook;(void)code;(void)w;(void)l;++f_next_calls;return 0;}
static BOOL WINAPI fake_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T count,SIZE_T *done){(void)process;(void)address;(void)out;(void)count;if(done)*done=0;++f_rpm;return FALSE;}
#define GetTickCount fake_tick
#define GetCurrentProcessId fake_pid
#define GetCurrentThreadId fake_thread
#define GetForegroundWindow fake_foreground
#define SetForegroundWindow fake_focus
#define IsWindowVisible fake_window
#define IsWindowEnabled fake_window
#define GetWindowThreadProcessId fake_window_thread
#define GetClassNameW fake_class
#define GetAsyncKeyState fake_key
#define CallNextHookEx fake_next
#define ReadProcessMemory fake_rpm
#define EU5ACCESS_READONLY_RESEARCH
#define EU5ACCESS_DB67_STAGE_CORE
#define EU5ACCESS_DB67_STAGE_SELFTEST
#define EU5ACCESS_DIAGNOSTIC_WINDOW_SELFTEST
#include "db67_stage_profile.h"
#include "eu5access_inprocess.c"
#include "db67_stage.h"
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;printf("FAIL line=%u condition=%s\n",(unsigned)__LINE__,#x);}}while(0)
static BOOL WINAPI fake_enumerate(WNDENUMPROC proc,LPARAM value){f_now+=f_enumerate_advance;f_enumerate_advance=0;return proc(f_window,value);}
static HWND WINAPI fake_getwindow(HWND window,UINT cmd){(void)window;(void)cmd;return NULL;}
static HWND WINAPI fake_ancestor(HWND window,UINT cmd){(void)cmd;return window;}
static LONG_PTR WINAPI fake_long(HWND window,int field){(void)window;(void)field;return 0;}
static BOOL WINAPI fake_threadinfo(DWORD thread,PGUITHREADINFO info){if(thread!=19)return FALSE;DWORD size=info->cbSize;ZeroMemory(info,sizeof(*info));info->cbSize=size;return TRUE;}
static const DbWindowApi fake_api={fake_enumerate,fake_window,fake_window,fake_window,fake_iconic,fake_window_thread,
    fake_getwindow,fake_ancestor,fake_long,fake_class,fake_threadinfo,fake_pid};
static S67Snapshot f_snapshot;
static S67Surface f_surface;
static Context f_context;
static BOOL f_discover_ok,f_surface_ok,f_target_ok,f_actor_accept;
static unsigned f_discover_calls,f_read_calls,f_surface_calls,f_target_calls,f_post_calls,f_poll_calls,f_surface_mutate;
static BOOL f_pending,f_result_ready;
static S67Request f_posted;
static S67ActorResult f_result;
static BOOL s67_discover(S67Snapshot *out){++f_discover_calls;ZeroMemory(out,sizeof(*out));if(!f_discover_ok)return FALSE;*out=f_snapshot;out->surface=f_surface;out->menu_context=f_context;if(f_context!=CONTEXT_MENU)ZeroMemory(out->labels,sizeof(out->labels));return TRUE;}
static Context s67_read_menu(const Menu *menu,WCHAR labels[MENU_COUNT][64]){(void)menu;++f_read_calls;ZeroMemory(labels,sizeof(f_snapshot.labels));if(f_context==CONTEXT_MENU)memcpy(labels,f_snapshot.labels,sizeof(f_snapshot.labels));return f_context;}
static BOOL s67_surface_read(const Menu *menu,S67Surface *out){(void)menu;++f_surface_calls;ZeroMemory(out,sizeof(*out));if(!f_surface_ok)return FALSE;*out=f_surface;if(f_surface_mutate && f_surface_calls==f_surface_mutate)++out->document.context;return TRUE;}
static BOOL node_equal(const S67SurfaceNode *a,const S67SurfaceNode *b){return a->address==b->address && a->parent==b->parent && a->context==b->context && a->root==b->root;}
static BOOL s67_surface_same_identity(const S67Surface *a,const S67Surface *b){return node_equal(&a->view,&b->view) && node_equal(&a->document,&b->document);}
static BOOL s67_prepare_target(const S67Snapshot *snapshot,unsigned op,S67Target *out){(void)snapshot;++f_target_calls;ZeroMemory(out,sizeof(*out));if(!f_target_ok || (op!=8 && op!=16))return FALSE;
    out->entry_id=op;out->button=0x20000+op*0x100;out->textbox=out->button+0x20;out->inner=op==16?out->button+0x40:0;
    out->context=0x10000;out->root=0x10100;out->special=0x11000;out->manager=0x12000;out->single=0x13000;
    out->depth=1;out->chain[0]=(Link){out->button,0x140000000ull+DB67_VT_BUTTON_RVA,0x15000};wcscpy(out->label,op==8?L"Twórcy":L"Wstecz");return TRUE;}
static BOOL s67_target_current(const S67Request *request,S67Target *out){if(!request || !f_target_ok)return FALSE;*out=request->target;return TRUE;}
static BOOL s67_actor_post(HMODULE self,const S67Request *request){(void)self;++f_post_calls;if(!f_actor_accept || f_pending || !s67_request_fresh(request,FALSE))return FALSE;f_posted=*request;f_pending=TRUE;return TRUE;}
static BOOL s67_actor_poll(S67ActorResult *out){++f_poll_calls;if(!f_result_ready)return FALSE;*out=f_result;f_result_ready=f_pending=FALSE;return TRUE;}
static BOOL s67_actor_pending(void){return f_pending;}
static void s67_actor_stop(void){f_pending=FALSE;}
#include "db67_stage_keyhook.inc"
#include "db67_stage_worker.inc"
static void reset(void){
    f_now=5000;f_thread=7;f_foreground=f_window;f_focus_success=FALSE;f_focus_calls=f_next_calls=f_enumerate_advance=0;ZeroMemory(f_keys,sizeof(f_keys));
    f_discover_calls=f_read_calls=f_surface_calls=f_target_calls=f_post_calls=f_poll_calls=f_surface_mutate=0;
    f_context=CONTEXT_MENU;f_discover_ok=f_surface_ok=f_target_ok=f_actor_accept=TRUE;f_pending=f_result_ready=FALSE;
    ZeroMemory(&f_posted,sizeof(f_posted));ZeroMemory(&f_result,sizeof(f_result));ZeroMemory(&f_snapshot,sizeof(f_snapshot));
    f_snapshot.menu.root_snapshot=TRUE;f_snapshot.menu.panel=0x14000;f_snapshot.menu.count=9;f_snapshot.menu.found.tool_dialog_count=2;
    for(unsigned i=0;i<2;++i){f_snapshot.menu.found.tool_dialogs[i].address=0x16000+i*0x100;f_snapshot.menu.found.tool_dialogs[i].parent=0x10100+i*0x100;}
    f_snapshot.menu.found.settings_windows=f_snapshot.menu.found.achievements_windows=f_snapshot.menu.found.achievements_candidate_count=1;
    f_snapshot.menu.found.settings=(Candidate){0x17000,0x10100,0};f_snapshot.menu.found.achievements=(Candidate){0x18000,0x10100,0};
    f_snapshot.menu.found.achievements_candidates[0]=f_snapshot.menu.found.achievements;
    for(unsigned id=1;id<MENU_COUNT;++id){f_snapshot.menu.order[id-1]=id;f_snapshot.menu.found.buttons[id]=f_snapshot.menu.found.textboxes[id]=1;
        f_snapshot.menu.found.button[id]=(Candidate){0x20000+id*0x100,0x14000,0};f_snapshot.menu.found.textbox[id]=(Candidate){0x20020+id*0x100,0x20000+id*0x100,0};
        f_snapshot.menu.depths[id]=1;f_snapshot.menu.chain[id][0]=(Link){0x20000+id*0x100,0x140000000ull+DB67_VT_BUTTON_RVA,0x14000};wcscpy(f_snapshot.labels[id],L"Publiczny przycisk");}
    f_surface.view=(S67SurfaceNode){0x30000,0x10100,0x10000,0x10100,0x6038,{1,1},S67_HIDDEN};
    f_surface.document=(S67SurfaceNode){0x31000,0x10200,0x10000,0x10200,0x6038,{1,1},S67_HIDDEN};f_snapshot.surface=f_surface;
    stop_requested=navigation_paused=pause_generation=db_stopping=s67_actions_disabled=0;db_started=1;db_nonce=0xABC;db_worker_thread=7;
    db_count=db_active=0;ZeroMemory(db_records,sizeof(db_records));ZeroMemory(&db_metadata,sizeof(db_metadata));db_refresh_requested=0;db_refresh_event=NULL;db_window_test_api=&fake_api;
    ZeroMemory(&s67_job_request,sizeof(s67_job_request));s67_job_live=s67_job_ack=s67_job_cancelled=FALSE;s67_job_finished=0;s67_next_serial=s67_notice=0;s67_next_ticket=0;
    ZeroMemory(&s67_cached,sizeof(s67_cached));s67_cached_valid=s67_announced=s67_announced_credits=FALSE;s67_selection=0;s67_last_refresh=0;s67_seen_generation=0;
    input_ready=FALSE;input_window=NULL;input_tick=0;queue_count=0;last_input_tick=0;input_credits_mode=0;ZeroMemory(held,sizeof(held));ZeroMemory(swallowed,sizeof(swallowed));toggle_held=toggle_swallowed=FALSE;
    enter_unavailable_notice=FALSE;ZeroMemory(&enter_unavailable_snapshot,sizeof(enter_unavailable_snapshot));
}
static void diagnostic(unsigned op,unsigned state){db_count=db_active=1;DbRecord *record=&db_records[0];ZeroMemory(record,sizeof(*record));strcpy(record->id,"00000000000000000000000000000001");record->op=op;record->state=state;record->reason="fixture";record->accepted=record->changed=f_now;record->generation=pause_generation;}
static void complete(void){f_result=(S67ActorResult){f_posted.serial,S67_ACTOR_COMPLETED,2,f_posted.ticket,TRUE,f_now,"native_completed"};f_result_ready=TRUE;s67_receive_actor();}
static BOOL postdiag(unsigned op){diagnostic(op==8?DB_OPEN:DB_BACK,DB_VALIDATING);f_foreground=(HWND)(uintptr_t)0x9999;return s67_post(NULL,S67_ORIGIN_DIAGNOSTIC,op,1,0);}
static LRESULT key(DWORD vk,BOOL down,BOOL injected){KBDLLHOOKSTRUCT value={0};value.vkCode=vk;value.flags=injected?LLKHF_INJECTED:0;return s67_keyboard_proc(HC_ACTION,down?WM_KEYDOWN:WM_KEYUP,(LPARAM)&value);}
static void freshness_tests(void){
    reset();CHECK(s67_post(NULL,S67_ORIGIN_PHYSICAL,8,0,f_now-20));CHECK(f_posted.key_tick==4980 && !f_posted.diagnostic_serial && !f_posted.diagnostic_session);CHECK(s67_request_fresh(&f_posted,FALSE));
    f_now=5779;CHECK(s67_request_fresh(&f_posted,FALSE));f_now=5780;CHECK(!s67_request_fresh(&f_posted,FALSE));
    reset();CHECK(!s67_post(NULL,S67_ORIGIN_PHYSICAL,8,0,f_now-300));CHECK(!f_post_calls);
    reset();f_foreground=(HWND)(uintptr_t)0x9999;CHECK(!s67_post(NULL,S67_ORIGIN_PHYSICAL,8,0,f_now));CHECK(!f_post_calls);
    reset();CHECK(postdiag(8));CHECK(f_posted.key_tick==0 && f_posted.diagnostic_session==db_nonce);CHECK(s67_request_fresh(&f_posted,FALSE));CHECK(f_focus_calls==0);
    S67Request changed=f_posted;changed.diagnostic_session++;CHECK(!s67_request_fresh(&changed,FALSE));changed=f_posted;changed.key_tick=1;CHECK(!s67_request_fresh(&changed,FALSE));
    changed=f_posted;changed.target.button++;CHECK(!s67_request_fresh(&changed,FALSE));changed=f_posted;changed.target.chain[0].parent++;CHECK(!s67_request_fresh(&changed,FALSE));
    changed=f_posted;changed.target.depth=33;CHECK(!s67_request_fresh(&changed,FALSE));changed=f_posted;wmemset(changed.target.label,L'X',64);CHECK(!s67_request_fresh(&changed,FALSE));
    changed=f_posted;changed.menu.order[0]=0;CHECK(!s67_request_fresh(&changed,FALSE));changed=f_posted;changed.menu.found.tool_dialog_count=1;CHECK(!s67_request_fresh(&changed,FALSE));
    changed=f_posted;changed.before.document.alpha[0]=0.5f;CHECK(!s67_request_fresh(&changed,FALSE));changed=f_posted;changed.origin=S67_ORIGIN_NONE;CHECK(!s67_request_fresh(&changed,FALSE));
    navigation_paused=1;CHECK(!s67_request_fresh(&f_posted,FALSE));navigation_paused=0;pause_generation=1;CHECK(!s67_request_fresh(&f_posted,FALSE));pause_generation=0;
    stop_requested=1;CHECK(!s67_request_fresh(&f_posted,FALSE));stop_requested=0;db_stopping=1;CHECK(!s67_request_fresh(&f_posted,FALSE));db_stopping=0;
    s67_actions_disabled=1;CHECK(!s67_request_fresh(&f_posted,FALSE));s67_actions_disabled=0;f_now=6999;CHECK(s67_request_fresh(&f_posted,FALSE));f_now=7000;CHECK(!s67_request_fresh(&f_posted,FALSE));
    reset();f_thread=8;CHECK(!s67_post(NULL,S67_ORIGIN_PHYSICAL,8,0,f_now));CHECK(!f_post_calls);
    reset();CHECK(postdiag(8));f_enumerate_advance=2000;CHECK(!s67_request_fresh(&f_posted,FALSE));
    reset();CHECK(postdiag(8));complete();f_enumerate_advance=2500;CHECK(!s67_request_fresh(&f_posted,TRUE));
    reset();CHECK(s67_post(NULL,S67_ORIGIN_PHYSICAL,8,0,f_now));f_enumerate_advance=800;CHECK(!s67_request_fresh(&f_posted,FALSE));
    reset();diagnostic(DB_FOCUS,DB_VALIDATING);DbWindowPin pin={f_window,19};DbRecord expected=db_records[0];f_enumerate_advance=2000;
    CHECK(!s67_focus_fresh(1,&expected,&pin));CHECK(!f_focus_calls);
}
static void result_ack_tests(void){
    reset();CHECK(postdiag(8));f_result=(S67ActorResult){f_posted.serial,S67_ACTOR_COMPLETED,2,f_posted.ticket,TRUE,f_now,"fixture"};f_result_ready=TRUE;
    f_thread=8;s67_receive_actor();CHECK(f_result_ready && f_poll_calls==0);f_thread=7;s67_receive_actor();CHECK(!f_result_ready && f_poll_calls==1);CHECK(s67_job_ack && db_records[0].state==DB_DISPATCHED);
    s67_ack_tick();CHECK(s67_job_live);f_surface.view.state=S67_SHOWN;s67_ack_tick();CHECK(s67_job_live);f_surface.document.state=S67_SHOWN;s67_ack_tick();CHECK(!s67_job_live && db_records[0].state==DB_ACKED);CHECK(db_records[0].observed_phases==5 && !db_records[0].foreground_phases);CHECK(f_post_calls==1);
    reset();CHECK(postdiag(8));complete();f_surface.view.state=f_surface.document.state=S67_SHOWN;f_surface.document.context++;s67_ack_tick();CHECK(s67_job_live && db_records[0].state==DB_DISPATCHED);f_now+=2500;s67_ack_tick();CHECK(!s67_job_live && db_records[0].state==DB_TIMEOUT);CHECK(f_post_calls==1);
    reset();CHECK(postdiag(8));complete();f_surface.view.state=f_surface.document.state=S67_SHOWN;f_surface_mutate=f_surface_calls+2;s67_ack_tick();CHECK(s67_job_live && db_records[0].state==DB_DISPATCHED);
    reset();CHECK(postdiag(8));complete();f_surface.view.state=f_surface.document.state=S67_SHOWN;f_context=CONTEXT_BLOCKED;s67_ack_tick();CHECK(s67_job_live);
    reset();CHECK(postdiag(8));complete();navigation_paused=1;s67_ack_tick();CHECK(!s67_job_live && db_records[0].state==DB_CANCELLED);CHECK(f_post_calls==1);
    reset();CHECK(postdiag(8));complete();f_now+=2499;CHECK(s67_request_fresh(&f_posted,TRUE));++f_now;CHECK(!s67_request_fresh(&f_posted,TRUE));s67_ack_tick();CHECK(db_records[0].state==DB_TIMEOUT);
    reset();f_surface.view.state=f_surface.document.state=S67_SHOWN;CHECK(postdiag(16));complete();f_surface.view.state=S67_HIDDEN;s67_ack_tick();CHECK(s67_job_live);f_surface.document.state=S67_HIDDEN;s67_ack_tick();CHECK(!s67_job_live && db_records[0].state==DB_ACKED);
    reset();f_surface.view.state=S67_SHOWN;CHECK(!postdiag(16));CHECK(!f_post_calls);
    reset();CHECK(postdiag(8));f_result=(S67ActorResult){f_posted.serial+1,S67_ACTOR_COMPLETED,2,f_posted.ticket,TRUE,f_now,"fixture"};f_result_ready=TRUE;s67_receive_actor();CHECK(s67_actions_disabled && !s67_job_live && db_records[0].state==DB_REJECTED);
    reset();CHECK(postdiag(8));f_result=(S67ActorResult){f_posted.serial,S67_ACTOR_COMPLETED,1,f_posted.ticket,TRUE,f_now,"partial"};f_result_ready=TRUE;s67_receive_actor();CHECK(!s67_job_live && db_records[0].state==DB_REJECTED);
    reset();CHECK(s67_post(NULL,S67_ORIGIN_PHYSICAL,8,0,f_now));complete();diagnostic(DB_OPEN,DB_QUEUED);s67_diagnostic_tick(NULL);CHECK(db_records[0].state==DB_REJECTED && !strcmp(db_records[0].reason,"busy"));CHECK(s67_job_live && s67_job_ack && f_post_calls==1);f_surface.view.state=f_surface.document.state=S67_SHOWN;s67_ack_tick();CHECK(!s67_job_live && s67_notice==1);
    reset();ZeroMemory(&f_surface.document,sizeof(f_surface.document));f_surface.document.state=S67_ABSENT;CHECK(postdiag(8));complete();f_surface.view.state=S67_SHOWN;f_surface.document=(S67SurfaceNode){0x31000,0x10200,0x10000,0x10200,0x6020,{1,1},S67_SHOWN};s67_ack_tick();CHECK(db_records[0].state==DB_ACKED);
}
static void fault_readiness_tests(void){
    reset();s67_publish_metadata();CHECK(db_metadata.ready && db_metadata.menu==2);
    CHECK(postdiag(8));f_result=(S67ActorResult){f_posted.serial,S67_ACTOR_FAULT,1,f_posted.ticket,TRUE,f_now,"press_fault"};
    f_result_ready=TRUE;s67_receive_actor();CHECK(s67_actions_disabled && !s67_job_live && db_records[0].state==DB_REJECTED);
    unsigned reads_before=f_read_calls;s67_publish_metadata();CHECK(!db_metadata.ready && !db_metadata.busy && db_metadata.menu==2);
    CHECK(f_read_calls>reads_before && s67_cached_valid && s67_cached.labels[1][0]);
    WCHAR labels[MENU_COUNT][64];CHECK(s67_read_menu(&s67_cached.menu,labels)==CONTEXT_MENU && labels[8][0]);
    f_foreground=f_window;s67_gate(TRUE,FALSE,f_window);CHECK(key(VK_DOWN,TRUE,FALSE)==1);CHECK(key(VK_DOWN,FALSE,FALSE)==1);
    CHECK(take_input()==NAV_NEXT);CHECK(!s67_post(NULL,S67_ORIGIN_PHYSICAL,8,0,f_now) && f_post_calls==1);
    diagnostic(DB_OPEN,DB_QUEUED);s67_diagnostic_tick(NULL);CHECK(db_records[0].state==DB_REJECTED && f_post_calls==1);
    reset();CHECK(postdiag(8));f_result=(S67ActorResult){f_posted.serial,S67_ACTOR_FAULT,0,f_posted.ticket,FALSE,f_now,"native_fault"};
    f_result_ready=TRUE;s67_receive_actor();s67_publish_metadata();CHECK(s67_actions_disabled && !db_metadata.ready && db_metadata.menu==2);
    reset();CHECK(postdiag(8));f_result=(S67ActorResult){f_posted.serial,S67_ACTOR_REFUSED,1,f_posted.ticket,TRUE,f_now,"partial_pair"};
    f_result_ready=TRUE;s67_receive_actor();s67_publish_metadata();CHECK(s67_actions_disabled && !db_metadata.ready && db_metadata.menu==2);
    reset();CHECK(postdiag(8));f_result=(S67ActorResult){f_posted.serial,S67_ACTOR_REFUSED,0,f_posted.ticket,FALSE,f_now,"target_changed"};
    f_result_ready=TRUE;s67_receive_actor();s67_publish_metadata();CHECK(!s67_actions_disabled && db_metadata.ready && db_metadata.menu==2);
}static void loop_focus_tests(void){
    reset();f_foreground=(HWND)(uintptr_t)0x9999;Speech speech={0};s67_step(NULL,&speech);CHECK(f_poll_calls==1 && !f_discover_calls && !f_read_calls && !f_surface_calls && !f_target_calls && !f_post_calls);
    db_refresh_requested=1;s67_step(NULL,&speech);CHECK(f_discover_calls==1 && db_metadata.menu==2 && !db_metadata.focused && !db_refresh_requested);CHECK(!f_post_calls);
    reset();f_foreground=(HWND)(uintptr_t)0x9999;diagnostic(DB_FOCUS,DB_QUEUED);s67_diagnostic_tick(NULL);CHECK(f_focus_calls==1 && !f_post_calls && !f_discover_calls);CHECK(db_records[0].state==DB_REJECTED && !strcmp(db_records[0].reason,"needs_user_focus"));s67_diagnostic_tick(NULL);CHECK(f_focus_calls==1);
    reset();f_foreground=(HWND)(uintptr_t)0x9999;f_focus_success=TRUE;diagnostic(DB_FOCUS,DB_QUEUED);s67_diagnostic_tick(NULL);CHECK(f_focus_calls==1 && db_records[0].state==DB_ACKED && !f_post_calls);
    reset();diagnostic(DB_FOCUS,DB_QUEUED);navigation_paused=1;s67_diagnostic_tick(NULL);CHECK(!f_focus_calls && db_records[0].state==DB_CANCELLED);
    reset();diagnostic(DB_OPEN,DB_QUEUED);db_records[0].accepted-=2000;s67_diagnostic_tick(NULL);CHECK(db_records[0].state==DB_TIMEOUT && !f_post_calls && !f_discover_calls);
    reset();diagnostic(DB_OPEN,DB_QUEUED);f_context=CONTEXT_BLOCKED;s67_diagnostic_tick(NULL);CHECK(db_records[0].state==DB_REJECTED && !f_post_calls);for(unsigned i=0;i<MENU_COUNT;++i)CHECK(!s67_cached.labels[i][0]);
}
static void key_tests(void){
    reset();s67_gate(TRUE,FALSE,f_window);CHECK(key(VK_DOWN,TRUE,FALSE)==1);CHECK(queue_count==1);CHECK(key(VK_DOWN,TRUE,FALSE)==1 && queue_count==1);CHECK(key(VK_DOWN,FALSE,FALSE)==1);CHECK(take_input()==NAV_NEXT && last_input_tick==f_now);
    CHECK(key(VK_TAB,TRUE,FALSE)==0);CHECK(key(VK_SPACE,TRUE,FALSE)==0);CHECK(key(VK_LEFT,TRUE,FALSE)==0);CHECK(!queue_count);
    f_keys[VK_INSERT]=(SHORT)0x8000;CHECK(key(VK_UP,TRUE,FALSE)==0);CHECK(!queue_count);CHECK(key(VK_UP,FALSE,FALSE)==0);f_keys[VK_INSERT]=0;
    f_keys[VK_CONTROL]=(SHORT)0x8000;CHECK(key(VK_RETURN,TRUE,FALSE)==0);CHECK(!queue_count);CHECK(key(VK_RETURN,FALSE,FALSE)==0);f_keys[VK_CONTROL]=0;
    CHECK(key(VK_UP,TRUE,TRUE)==0 && !queue_count);CHECK(key(VK_UP,FALSE,TRUE)==0);
    CHECK(key(VK_UP,TRUE,FALSE)==1);f_foreground=(HWND)(uintptr_t)0x9999;CHECK(key(VK_UP,FALSE,FALSE)==1);CHECK(key(VK_UP,FALSE,FALSE)==0);
    reset();s67_gate(TRUE,FALSE,f_window);CHECK(key(VK_ESCAPE,TRUE,FALSE)==0);CHECK(!queue_count);CHECK(key(VK_ESCAPE,FALSE,FALSE)==0);
    s67_gate(TRUE,TRUE,f_window);CHECK(key(VK_ESCAPE,TRUE,FALSE)==1);CHECK(key(VK_ESCAPE,FALSE,FALSE)==1);CHECK(take_input()==NAV_BACK);
    f_keys[VK_CONTROL]=f_keys[VK_SHIFT]=(SHORT)0x8000;CHECK(key(VK_F12,TRUE,FALSE)==1);CHECK(navigation_paused && pause_generation==1 && !input_ready && !queue_count);CHECK(key(VK_F12,TRUE,FALSE)==1 && pause_generation==1);CHECK(key(VK_F12,FALSE,FALSE)==1);CHECK(key(VK_F12,TRUE,FALSE)==1);CHECK(!navigation_paused && pause_generation==2);CHECK(key(VK_F12,FALSE,FALSE)==1);
    reset();CHECK(key(VK_RETURN,TRUE,FALSE)==1);CHECK(!queue_count && enter_unavailable_notice);CHECK(key(VK_RETURN,FALSE,FALSE)==1);CHECK(!f_post_calls);
}
int main(void){freshness_tests();result_ack_tests();fault_readiness_tests();loop_focus_tests();key_tests();CHECK(f_rpm==0);if(failures){printf("FAIL db67_stage_worker checks=%u failures=%u game_calls=0 rpm=%u\n",checks,failures,f_rpm);return 1;}printf("PASS db67_stage_worker checks=%u game_calls=0 rpm=%u hooks=0 window_calls=mocked\n",checks,f_rpm);return 0;}

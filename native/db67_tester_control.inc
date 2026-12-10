/* Exact hardware warning only. A separate HWND job invokes its real measured
 * ToolDialogButton callback, never Hide/CloseGuiWindow directly. No manager,
 * script execution, animation dispatch or menu adapter is fabricated. */
#ifndef S67_TESTER_RECT_TO_SCREEN_RVA
#define S67_TESTER_RECT_TO_SCREEN_RVA 0x90C5500u
#define S67_TESTER_SCREEN_TO_LOCAL_RVA 0x90C5340u
#define S67_TESTER_POINT_RVA 0x90C5200u
#define S67_TESTER_PICK_RVA 0x90C9400u
#define S67_TESTER_BLOCK_RVA 0xFBA39D0u
#endif
#ifndef S67_TESTER_MESSAGE_NAME
#define S67_TESTER_MESSAGE_NAME L"EU5Access.DB67.HardwareTester.20261112.v1"
#endif
typedef struct S67TesterJob {
    Menu menu;S67Tester tester;S67TesterBinding binding;
    HWND window;DWORD thread,accepted,finished;LONG generation;
    unsigned serial,state;BOOL cancelled,called,returned;
} S67TesterJob;
static SRWLOCK s67t_lock=SRWLOCK_INIT;
static S67TesterJob s67t_job;
static HHOOK s67t_hook;static HWND s67t_hwnd;static DWORD s67t_thread;
static UINT s67t_message;static unsigned s67t_serial;
#ifndef S67_PICK_TESTER_5D52
static BOOL s67t_announced,s67t_selected;
#endif
static BOOL s67t_failed;static unsigned s67t_ack_seen;
/* Retain the first native/ACK outcome after job cleanup. A later latch refusal
 * must not erase the evidence. Contains metadata only, never GUI text. */
typedef struct S67TesterOutcome {unsigned serial,phase,called,returned,fault,rds_reason,rds_ranges,terminal;} S67TesterOutcome;
/* These fields are inspected read-only by diagnostics outside this process.
 * Volatile keeps their stores observable in the optimized Core too. */
static volatile S67TesterOutcome s67t_last_result;
static volatile unsigned s67t_last_post_reason,s67t_last_post_error;
static _Thread_local unsigned s67t_native_phase;
static BOOL s67t_post_refused(unsigned reason,DWORD error){s67t_last_post_reason=reason;s67t_last_post_error=error;return FALSE;}
static BOOL s67t_busy(void){AcquireSRWLockShared(&s67t_lock);BOOL busy=s67t_job.state!=0;ReleaseSRWLockShared(&s67t_lock);return busy;}
static BOOL s67t_speak(Speech *speech,const WCHAR *text) {
    if(!speech || !speech->dll || !speech->test || !speech->cancel || !speech->speak ||
       !own_window_foreground() || speech->test()!=0 || speech->cancel()!=0 || !own_window_foreground())return FALSE;
    BOOL okay=speech->speak(text)==0;
    core_status(okay?L"db67_tester_speech_accepted":L"db67_tester_speech_refused");return okay;
}
static BOOL s67t_fresh(const S67TesterJob *j,BOOL actor) {
    if(!j || !j->serial || !j->window || !j->thread || !j->accepted ||
       GetTickCount()-j->accepted>=S67_PHYSICAL_TOTAL_MS ||
       InterlockedCompareExchange(&stop_requested,0,0) ||
#ifndef S67_PICK_TESTER_5D52
       InterlockedCompareExchange(&db_stopping,0,0) ||
#endif
       InterlockedCompareExchange(&navigation_paused,0,0) || InterlockedCompareExchange(&s67_actions_disabled,0,0) ||
       j->generation!=InterlockedCompareExchange(&pause_generation,0,0) ||
       GetForegroundWindow()!=j->window || (actor && GetCurrentThreadId()!=j->thread))return FALSE;
    if((GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_SHIFT)|GetAsyncKeyState(VK_MENU)|GetAsyncKeyState(VK_LWIN)|
        GetAsyncKeyState(VK_RWIN)|GetAsyncKeyState(VK_INSERT)|GetAsyncKeyState(VK_CAPITAL))&0x8000)return FALSE;
    DbWindowPin pin={j->window,j->thread};
    if(!db_window_pin_current_with(db_window_api(),&pin))return FALSE;
    AcquireSRWLockShared(&s67t_lock);
    BOOL okay=s67t_job.serial==j->serial && s67t_job.window==j->window && s67t_job.thread==j->thread &&
        s67t_job.accepted==j->accepted && !s67t_job.cancelled && s67t_job.state==2;
    ReleaseSRWLockShared(&s67t_lock);return okay;
}
#include "db67_tester_readiness.inc"
static BOOL s67t_state(const S67TesterJob *j) {
    S67Tester current;S67TesterBinding binding;
    if(!s67t_fresh(j,TRUE) || !s67t_read(&j->menu,&current) || !s67t_same(&current,&j->tester) ||
       !s67t_binding(&current,&binding) || !s67t_binding_same(&binding,&j->binding))return FALSE;
    SecureZeroMemory(&current,sizeof(current));
    /* The fresh reader binds both tooltip roots. Their child count is not an
     * occlusion test; pick checks both complete native paths at this point. */
    return s67t_button_ready(&j->menu,&j->tester) && s67t_input_ready() && s67t_fresh(j,TRUE);
}
static BOOL s67t_geom(const S67TesterJob *j,uintptr_t widget,const float *in,float *out,BOOL rectangle) {
    Link chain[32];unsigned depth=0;RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL okay=s67r_geometry_chain(&j->menu,widget,chain,&depth);
    for(unsigned i=0;okay && i<depth;++i){float scale[2];
        okay=s67p_geometry(chain[i].address) && read_exact(chain[i].address+0x118,scale,8);
        if(okay && chain[i].parent)okay=isfinite(scale[0]*scale[1]) && scale[0]*scale[1]>0;
    }
    if(!rds_finish(scope,okay) || !s67t_fresh(j,TRUE))return FALSE;
    typedef float *(*Geometry)(uintptr_t,float *,const float *);
    Geometry f=(Geometry)((uintptr_t)GetModuleHandleW(NULL)+
        (rectangle?S67_TESTER_RECT_TO_SCREEN_RVA:S67_TESTER_SCREEN_TO_LOCAL_RVA));
    if(f(widget,out,in)!=out)return FALSE;
    for(unsigned i=0;i<(rectangle?4u:2u);++i)if(!isfinite(out[i]))return FALSE;
    return s67t_fresh(j,TRUE);
}
static BOOL s67t_point_current(void *opaque){return s67t_fresh(opaque,TRUE);}
static BOOL s67t_point_transform(void *opaque,uintptr_t widget,const float in[2],float out[2]) {
    if(rds_current || !s67t_fresh(opaque,TRUE))return FALSE;
    typedef float *(*Transform)(uintptr_t,float *,const float *);
    if(((Transform)((uintptr_t)GetModuleHandleW(NULL)+S67_TESTER_POINT_RVA))(widget,out,in)!=out)return FALSE;
    return isfinite(out[0]) && isfinite(out[1]) && s67t_fresh(opaque,TRUE);
}
#include "db67_tester_dispatch.inc"
typedef struct S67TesterPick {const S67TesterJob *job;float centre[2];} S67TesterPick;
static int s67t_surface_current(void *p){return s67t_fresh(((S67TesterPick *)p)->job,TRUE);}
static int s67t_surface_pick(void *p,unsigned id,uintptr_t *hit) {
    const S67TesterPick *request=p;const S67TesterJob *j=request->job;float local[2];*hit=0;
    if(id>2 || !s67t_fresh(j,TRUE))return FALSE;
    uintptr_t root=id==2?j->tester.text.window:j->tester.special[id],context=0,expected=0;
    s67t_native_phase=10+id*4;if(!s67t_geom(j,root,request->centre,local,FALSE))return FALSE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL okay=read_exact(root+0xE0,&context,8);
    if(id==2)expected=j->tester.context;
    else okay=okay && read_exact(j->menu.found.tool_dialogs[id].parent+0xE0,&expected,8);
    okay=okay && context==expected;
    if(!rds_finish(scope,okay))return FALSE;
    S67PointOps path={(void *)j,s67t_point_current,s67t_point_transform};
    s67t_native_phase=11+id*4;if(!s67_pick_point_tree(root,context,local,&path) || !s67t_fresh(j,TRUE))return FALSE;
    typedef uintptr_t (*Pick)(uintptr_t,const float *,uint64_t,unsigned char,unsigned char);
    s67t_native_phase=12+id*4;*hit=((Pick)((uintptr_t)GetModuleHandleW(NULL)+S67_TESTER_PICK_RVA))(root,local,UINT64_MAX,0,0);
    return s67t_fresh(j,TRUE);
}
static BOOL s67t_rect_centre(const float screen[4],float centre[2]) {
    for(unsigned i=0;i<2;++i){
        if(!isfinite(screen[i]) || screen[i]<0 || screen[i]>=16384 ||
           !isfinite(screen[i+2]) || screen[i+2]<=0 || screen[i+2]>=16384)return FALSE;
    }
    centre[0]=screen[0]+screen[2]*0.5f;
    centre[1]=screen[1]+screen[3]*0.5f;
    return TRUE;
}
static BOOL s67t_pick(const S67TesterJob *j) {
    float size[2],rect[4]={0},screen[4],centre[2];
    s67t_native_phase=30;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL okay=read_exact(j->tester.text.ok_button+0x130,size,8) && size[0]>0 && size[0]<8192 && size[1]>0 && size[1]<8192;
    if(!rds_finish(scope,okay))return FALSE;rect[2]=size[0];rect[3]=size[1];
    s67t_native_phase=31;
    if(!s67t_geom(j,j->tester.text.ok_button,rect,screen,TRUE))return FALSE;
    s67t_native_phase=32;
    if(!s67t_rect_centre(screen,centre))return FALSE;
    S67TesterPick request={j,{centre[0],centre[1]}};
    S67TesterSurfaceOps ops={&request,j->tester.text.ok_button,s67t_surface_current,s67t_surface_pick};
    return s67t_surfaces_check(&ops) && s67t_state(j);
}
static int s67t_dispatch_current(void *p){BOOL okay=s67t_fresh(p,TRUE);if(!okay)s67t_native_phase=1;return okay;}
static int s67t_dispatch_state(void *p){s67t_native_phase=2;return s67t_state(p);}
static int s67t_dispatch_pick(void *p){s67t_native_phase=3;return s67t_pick(p);}
static int s67t_dispatch_call(void *p){
    const S67TesterJob *j=p;typedef unsigned char (*Callback)(uintptr_t);
    s67t_native_phase=4;return ((Callback)((uintptr_t)GetModuleHandleW(NULL)+S67_TESTER_CALLBACK_INVOKE_RVA))(j->binding.callback)!=0;
}
static LRESULT CALLBACK s67t_message_proc(int code,WPARAM removed,LPARAM data) {
    MSG *m=(MSG *)data;
    if(code==HC_ACTION && removed==PM_REMOVE && m && m->message==s67t_message && m->hwnd==s67t_hwnd && !m->lParam){
        S67TesterJob job;BOOL execute=FALSE;
        AcquireSRWLockExclusive(&s67t_lock);
        if(s67t_job.state==1 && m->wParam==s67t_job.serial){s67t_job.state=2;job=s67t_job;execute=TRUE;}
        ReleaseSRWLockExclusive(&s67t_lock);
        m->message=WM_NULL;m->wParam=m->lParam=0;
        if(execute){BOOL called=FALSE,returned=FALSE,fault=FALSE;
            __try {
                S67TesterDispatchOps ops={&job,s67t_dispatch_current,s67t_dispatch_state,s67t_dispatch_pick,s67t_dispatch_call};
                S67TesterDispatchResult result=s67t_dispatch(&ops);called=result.called;returned=result.returned;
            } __except(EXCEPTION_EXECUTE_HANDLER){fault=TRUE;}
            AcquireSRWLockExclusive(&s67t_lock);
            s67t_job.called=called;s67t_job.returned=returned;s67t_job.finished=GetTickCount();s67t_job.state=3;
            s67t_last_result=(S67TesterOutcome){job.serial,s67t_native_phase,(unsigned)called,(unsigned)returned,(unsigned)fault,rds_last.reason,rds_last.ranges,0};
            ReleaseSRWLockExclusive(&s67t_lock);
            if(fault)InterlockedExchange(&s67_actions_disabled,1);
            WCHAR line[192];
            if(swprintf(line,192,L"db67_tester_result serial=%u called=%u returned=%u fault=%u rds_reason=%u",
                job.serial,(unsigned)called,(unsigned)returned,(unsigned)fault,rds_last.reason)>0)core_status(line);
            SecureZeroMemory(&job,sizeof(job));
        }
    }
    return CallNextHookEx(NULL,code,removed,data);
}
static BOOL s67t_post(HMODULE self,const Menu *menu,const S67Tester *tester) {
    if(s67t_failed)return s67t_post_refused(1,0);
#ifndef S67_PICK_TESTER_5D52
    if(s67_busy())return s67t_post_refused(2,0);
#endif
    if(s67t_serial==UINT_MAX)return s67t_post_refused(3,0);
    if(GetTickCount()-last_input_tick>=S67_PHYSICAL_TTL_MS)return s67t_post_refused(4,0);
    DbWindowPin pin={0};if(!db_window_pick_with(db_window_api(),&pin))return s67t_post_refused(5,0);
    if(GetForegroundWindow()!=pin.window)return s67t_post_refused(6,0);
    S67TesterJob job={0};job.menu=*menu;job.tester=*tester;
    if(!s67t_binding(tester,&job.binding))return s67t_post_refused(7,0);
    job.window=pin.window;job.thread=pin.thread;job.generation=InterlockedCompareExchange(&pause_generation,0,0);
    job.accepted=last_input_tick;job.serial=++s67t_serial;job.state=1;
    if(s67t_hook && (s67t_hwnd!=pin.window || s67t_thread!=pin.thread))return s67t_post_refused(8,0);
    if(!s67t_hook){HMODULE pinned=NULL;
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCWSTR)(uintptr_t)&s67t_message_proc,&pinned))return s67t_post_refused(9,GetLastError());
        s67t_message=RegisterWindowMessageW(S67_TESTER_MESSAGE_NAME);if(!s67t_message)return s67t_post_refused(10,GetLastError());
        s67t_hwnd=pin.window;s67t_thread=pin.thread;s67t_hook=SetWindowsHookExW(WH_GETMESSAGE,s67t_message_proc,self,pin.thread);
        if(!s67t_hook)return s67t_post_refused(11,GetLastError());
    }
    if(GetTickCount()-job.accepted>=S67_PHYSICAL_TTL_MS || GetForegroundWindow()!=pin.window)return s67t_post_refused(12,0);
    AcquireSRWLockExclusive(&s67t_lock);
    if(s67t_job.state){ReleaseSRWLockExclusive(&s67t_lock);return s67t_post_refused(13,0);}
    s67t_job=job;s67t_ack_seen=0;ReleaseSRWLockExclusive(&s67t_lock);
    if(!PostMessageW(pin.window,s67t_message,job.serial,0)){
        DWORD error=GetLastError();AcquireSRWLockExclusive(&s67t_lock);SecureZeroMemory(&s67t_job,sizeof(s67t_job));ReleaseSRWLockExclusive(&s67t_lock);return s67t_post_refused(14,error);
    }
    s67t_last_post_reason=s67t_last_post_error=0;
    return TRUE;
}
static BOOL s67t_ack(const S67TesterJob *j) {
    WCHAR labels[MENU_COUNT][64];S67Surface surface;RdsScope *scope=rds_begin();if(!scope)return FALSE;
    if(!rds_finish(scope,s67t_context(&j->menu,&j->tester,FALSE)))return FALSE;
    BOOL okay=s67_read_menu(&j->menu,labels)==CONTEXT_MENU && s67_surface_read(&j->menu,&surface) &&
        s67_closed(&surface.view) && s67_closed(&surface.document);
    SecureZeroMemory(labels,sizeof(labels));return okay;
}
static BOOL s67t_poll(BOOL *success,BOOL *finished) {
    *success=*finished=FALSE;
    AcquireSRWLockShared(&s67t_lock);S67TesterJob job=s67t_job;ReleaseSRWLockShared(&s67t_lock);
    if(job.state){s67_gate(FALSE,FALSE,NULL);
        if(job.state==2)return TRUE;
        BOOL expired=GetTickCount()-(job.state==3?job.finished:job.accepted)>=(job.state==3?S67_ACK_TTL_MS:S67_PHYSICAL_TOTAL_MS);
        BOOL cancelled=job.generation!=InterlockedCompareExchange(&pause_generation,0,0) ||
            InterlockedCompareExchange(&navigation_paused,0,0) || GetForegroundWindow()!=job.window;
        BOOL ack=job.state==3 && job.called && job.returned && !cancelled && !expired && s67t_ack(&job);
        s67t_ack_seen=ack?s67t_ack_seen+1u:0u;
        if(s67t_ack_seen>=2u || expired || cancelled || (job.state==3 && (!job.called || !job.returned))){
            AcquireSRWLockExclusive(&s67t_lock);
            if(s67t_job.serial!=job.serial || s67t_job.state!=job.state){
                if(s67t_job.serial==job.serial && (expired || cancelled))s67t_job.cancelled=TRUE;
                ReleaseSRWLockExclusive(&s67t_lock);return TRUE;
            }
            *success=s67t_ack_seen>=2u;
            *finished=TRUE;
            s67t_job.cancelled=TRUE;
            if(s67t_last_result.serial!=job.serial)s67t_last_result=(S67TesterOutcome){.serial=job.serial};
            s67t_last_result.terminal=*success?1u:cancelled?2u:expired?3u:4u;
            SecureZeroMemory(&s67t_job,sizeof(s67t_job));ReleaseSRWLockExclusive(&s67t_lock);
            s67t_failed=!*success;
        }
        return TRUE;
    }
    return FALSE;
}
#ifndef S67_PICK_TESTER_5D52
static BOOL s67t_tick(HMODULE self,Speech *speech) {
    BOOL success=FALSE,finished=FALSE;
    if(s67t_poll(&success,&finished)){
        if(finished){
            s67t_announced=FALSE;s67_announced=FALSE;
            if(success){
                s67_cached_valid=FALSE;s67_selection=0;
                if(s67_refresh(TRUE) && s67_cached.menu_context==CONTEXT_MENU && s67_cached.menu.count){
                    s67_menu_extras_attempted=s67_menu_extras_valid=FALSE;s67_menu_read_values();
                    WCHAR item[MAX_TESTER_SPEECH]={0},text[MAX_TESTER_SPEECH+128]={0};
                    if(s67_selection>=0 && s67m_format(&s67_menu_values,s67_cached.labels,(unsigned)s67_selection,TRUE,item)){
                        swprintf(text,MAX_TESTER_SPEECH+128,L"Tester zamknięty. Powrót do menu potwierdzony. %ls",item);
                        s67_announced=s67_private_speak(speech,text);s67_announced_credits=FALSE;
                    }
                    SecureZeroMemory(text,sizeof(text));SecureZeroMemory(item,sizeof(item));
                }
                if(!s67_announced)s67t_speak(speech,L"Tester zamknięty. Powrót do menu potwierdzony.");
            } else s67t_speak(speech,L"Nie można potwierdzić zamknięcia testera. Nie ponawiam automatycznie.");
        }
        return TRUE;
    }
    if(!s67_cached_valid || s67_cached.menu_context!=CONTEXT_BLOCKED)return FALSE;
    S67Tester tester;
    if(!s67t_read(&s67_cached.menu,&tester)){s67t_announced=FALSE;return FALSE;}
    LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    if(generation!=s67_seen_generation){
        s67_seen_generation=generation;s67t_announced=s67_announced=FALSE;s67_gate(FALSE,FALSE,NULL);
        if(own_window_foreground())s67t_speak(speech,InterlockedCompareExchange(&navigation_paused,0,0)?L"Nawigacja EU5 wstrzymana.":L"Nawigacja EU5 wznowiona.");
    }
    if(!own_window_foreground() || InterlockedCompareExchange(&navigation_paused,0,0) || !speech || !speech->test || speech->test()!=0){
        s67t_announced=FALSE;s67_gate(FALSE,FALSE,NULL);return TRUE;
    }
    DbWindowPin pin={0};if(!db_window_pick_with(db_window_api(),&pin) || GetForegroundWindow()!=pin.window)return TRUE;
    s67_gate(TRUE,TRUE,pin.window);
    BOOL read=!s67t_announced;int action=read?0:take_input();
    if(action && GetTickCount()-last_input_tick>=S67_PHYSICAL_TTL_MS)return TRUE;
    if(action==NAV_BACK || (action==NAV_ACTIVATE && s67t_selected)){
        if(!s67t_post(self,&s67_cached.menu,&tester))s67t_speak(speech,L"Nie można teraz potwierdzić działania OK testera.");
    } else {
        if(action==NAV_NEXT || action==NAV_LAST)s67t_selected=TRUE;
        if(action==NAV_PREVIOUS || action==NAV_FIRST)s67t_selected=FALSE;
        if(read || action){WCHAR text[MAX_TESTER_SPEECH];
            if(s67t_selected)swprintf(text,MAX_TESTER_SPEECH,L"%ls. Przycisk. Enter zamyka tester.",tester.text.button_text);
            else swprintf(text,MAX_TESTER_SPEECH,L"%ls. %ls. Dół lub End wybiera OK. Enter na OK lub Escape zamyka tester.",tester.text.title_text,tester.text.message_text);
            s67t_announced=s67t_speak(speech,text);SecureZeroMemory(text,sizeof(text));
        }
    }
    SecureZeroMemory(&tester,sizeof(tester));return TRUE;
}
#endif
static void s67t_stop(void) {
    AcquireSRWLockExclusive(&s67t_lock);s67t_job.cancelled=TRUE;ReleaseSRWLockExclusive(&s67t_lock);
    if(s67t_hook){UnhookWindowsHookEx(s67t_hook);s67t_hook=NULL;}
}

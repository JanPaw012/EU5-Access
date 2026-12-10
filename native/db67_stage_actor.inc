/* DB67 pilot actor: separate resident WH_GETMESSAGE job, never the C0DB
 * action dispatcher. Only worker-prepared public IDs8/16 are accepted.
 * Native dispatch and GUI acknowledgement remain separate outcomes. */
#include "db67_mode.inc"
#include "db67_input_readiness.inc"
#define S67_ACTOR_TTL_MS 500u
#ifndef S67_CREDITS_MESSAGE_NAME
#define S67_CREDITS_MESSAGE_NAME L"EU5Access.DB67.PublicCredits.20261111.v1"
#endif
enum {S67_JOB_IDLE,S67_JOB_QUEUED,S67_JOB_RUNNING,S67_JOB_DONE};
static SRWLOCK s67_actor_lock=SRWLOCK_INIT;
static S67Request s67_actor_request;
static S67ActorResult s67_actor_result;
static unsigned s67_actor_phase;
static DWORD s67_actor_sent,s67_actor_thread;
static HWND s67_actor_window;
static HHOOK s67_actor_hook;
static UINT s67_actor_message;
static ULONG_PTR s67_actor_token,s67_actor_message_token;
static volatile LONG s67_actor_disabled,s67_actor_stopping;

/* Compare declared values, never padding bytes from structure assignments. */
static BOOL s67_actor_candidate_equal(const Candidate *a,const Candidate *b) {
    return a->address==b->address && a->parent==b->parent && a->state==b->state;
}
static BOOL s67_actor_menu_equal(const Menu *a,const Menu *b) {
    const Found *x=&a->found,*y=&b->found;
    if(a->panel!=b->panel || a->root_snapshot!=b->root_snapshot || a->count!=b->count || a->count>MENU_COUNT ||
       x->mods_buttons!=y->mods_buttons || x->settings_windows!=y->settings_windows || x->achievements_windows!=y->achievements_windows ||
       x->panels!=y->panels || x->textbox_candidate_count!=y->textbox_candidate_count || x->textbox_candidate_count>MAX_TEXT_CANDIDATES ||
       x->achievements_candidate_count!=y->achievements_candidate_count || x->achievements_candidate_count>32 ||
       x->tool_dialog_count!=y->tool_dialog_count || x->tool_dialog_count!=2 ||
       !s67_actor_candidate_equal(&x->settings,&y->settings) || !s67_actor_candidate_equal(&x->achievements,&y->achievements) ||
       !s67_actor_candidate_equal(&x->panel,&y->panel) || !s67_actor_candidate_equal(&x->mods_button,&y->mods_button))return FALSE;
    for(unsigned i=0;i<MENU_COUNT;++i){
        if(x->buttons[i]!=y->buttons[i] || x->textboxes[i]!=y->textboxes[i] || a->depths[i]!=b->depths[i] || a->depths[i]>32 ||
           a->order[i]!=b->order[i] || !s67_actor_candidate_equal(&x->button[i],&y->button[i]) ||
           !s67_actor_candidate_equal(&x->textbox[i],&y->textbox[i]))return FALSE;
        for(unsigned j=0;j<32;++j)if(a->chain[i][j].address!=b->chain[i][j].address || a->chain[i][j].parent!=b->chain[i][j].parent ||
            a->chain[i][j].vtable!=b->chain[i][j].vtable)return FALSE;
    }
    for(unsigned i=0;i<MAX_TEXT_CANDIDATES;++i)if(!s67_actor_candidate_equal(&x->textbox_candidates[i],&y->textbox_candidates[i]))return FALSE;
    for(unsigned i=0;i<32;++i)if(!s67_actor_candidate_equal(&x->achievements_candidates[i],&y->achievements_candidates[i]))return FALSE;
    for(unsigned i=0;i<MAX_TOOL_DIALOGS;++i)if(!s67_actor_candidate_equal(&x->tool_dialogs[i],&y->tool_dialogs[i]))return FALSE;
    return TRUE;
}
static BOOL s67_actor_surface_equal(const S67SurfaceNode *a,const S67SurfaceNode *b) {
    return a->address==b->address && a->parent==b->parent && a->context==b->context && a->root==b->root &&
        a->flags==b->flags && a->state==b->state && !memcmp(a->alpha,b->alpha,sizeof(a->alpha));
}
static BOOL s67_actor_target_equal(const S67Target *a,const S67Target *b) {
    if(a->entry_id!=b->entry_id || a->button!=b->button || a->textbox!=b->textbox || a->inner!=b->inner ||
       a->context!=b->context || a->root!=b->root || a->special!=b->special || a->manager!=b->manager ||
       a->single!=b->single || a->confirm!=b->confirm || a->depth!=b->depth || !a->depth || a->depth>32 ||
       !wmemchr(a->label,0,64) || !wmemchr(b->label,0,64) || wcscmp(a->label,b->label))return FALSE;
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    if(a->callback!=b->callback || a->expression!=b->expression || a->page!=b->page ||
       a->previous_page!=b->previous_page || a->page_index!=b->page_index)return FALSE;
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    if(a->setting!=b->setting || a->value_before!=b->value_before || a->context_type!=b->context_type)return FALSE;
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    if(a->previous_value!=b->previous_value || a->argument_type!=b->argument_type ||
       a->expected_value!=b->expected_value)return FALSE;
#endif
#endif
#endif
    for(unsigned i=0;i<32;++i)if(a->chain[i].address!=b->chain[i].address || a->chain[i].parent!=b->chain[i].parent ||
        a->chain[i].vtable!=b->chain[i].vtable)return FALSE;
    return TRUE;
}
static BOOL s67_actor_request_identity(const S67Request *a,const S67Request *b) {
    return a->origin==b->origin && a->operation==b->operation && a->serial==b->serial && a->diagnostic_serial==b->diagnostic_serial &&
        a->ticket==b->ticket && a->diagnostic_session==b->diagnostic_session && a->generation==b->generation &&
        a->accepted==b->accepted && a->key_tick==b->key_tick && a->window==b->window && a->thread==b->thread &&
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        !CompareFileTime(&a->settings_write_before,&b->settings_write_before) &&
#endif
        s67_actor_menu_equal(&a->menu,&b->menu) && s67_actor_surface_equal(&a->before.view,&b->before.view) &&
        s67_actor_surface_equal(&a->before.document,&b->before.document) && s67_actor_target_equal(&a->target,&b->target);
}
static BOOL s67_actor_family(const S67Request *r) {
    return r && r->serial && r->ticket && r->window && r->thread &&
#ifdef S67_PHYSICAL_ACTOR_ONLY
        r->origin==S67_ORIGIN_PHYSICAL &&
#else
        (r->origin==S67_ORIGIN_PHYSICAL || r->origin==S67_ORIGIN_DIAGNOSTIC) &&
#endif
        (r->operation==S67_OPEN_CREDITS || r->operation==S67_BACK_CREDITS
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
         || (s67_settings_action(r->operation) && r->target.callback && (r->target.expression
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
             || (r->operation==S67_SETTINGS_CHECKBOX && r->target.setting && r->target.value_before<=1u)
#endif
         ))
#endif
        ) &&
        r->target.entry_id==r->operation && r->target.button && r->target.textbox &&
        !r->target.confirm &&
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        (s67_settings_unmanaged(r->operation)?
            !r->target.manager && !r->target.single && r->origin==S67_ORIGIN_PHYSICAL:
            r->target.manager && r->target.single) &&
#else
        r->target.manager && r->target.single &&
#endif
        r->target.depth && r->target.depth<=S67_CHAIN_LIMIT &&
        r->target.label[0] && wmemchr(r->target.label,0,64) &&
        ((r->origin==S67_ORIGIN_DIAGNOSTIC && !r->key_tick &&
          r->diagnostic_serial && r->diagnostic_session) ||
         (r->origin==S67_ORIGIN_PHYSICAL && r->key_tick &&
          !r->diagnostic_serial && !r->diagnostic_session));
}
static BOOL s67_actor_current(const S67Request *r) {
    BOOL owned;
    if(!s67_actor_family(r) || InterlockedCompareExchange(&s67_actor_stopping,0,0) ||
       InterlockedCompareExchange(&s67_actor_disabled,0,0) ||
       GetCurrentThreadId()!=r->thread || GetTickCount()-s67_actor_sent>=S67_ACTOR_TTL_MS ||
       !s67_request_fresh(r,FALSE))return FALSE;
    AcquireSRWLockShared(&s67_actor_lock);
    owned=s67_actor_phase==S67_JOB_RUNNING && s67_actor_request_identity(r,&s67_actor_request);
    ReleaseSRWLockShared(&s67_actor_lock);
    return owned && !InterlockedCompareExchange(&s67_actor_stopping,0,0) &&
        !InterlockedCompareExchange(&s67_actor_disabled,0,0) && GetCurrentThreadId()==r->thread &&
        GetTickCount()-s67_actor_sent<S67_ACTOR_TTL_MS;
}
static int s67_mode_read(void *opaque,uintptr_t address,void *out,size_t size) {
    SIZE_T got=0;(void)opaque;ZeroMemory(out,size);
    if(!ReadProcessMemory(GetCurrentProcess(),(LPCVOID)address,out,size,&got) || got!=size) {
        SecureZeroMemory(out,size);return 0;
    }
    return 1;
}
static int s67_mode_actor(void *opaque,const Db67ModeTarget *target,uint32_t *thread,uintptr_t *teb) {
    const S67Request *r=(const S67Request *)opaque;*thread=0;*teb=0;
    if(!s67_actor_current(r) || target->actor_window!=(uintptr_t)r->window ||
       target->actor_thread!=r->thread || target->button!=r->target.button ||
       target->manager!=r->target.manager || target->entry_id!=r->operation)return 0;
    *thread=GetCurrentThreadId();*teb=(uintptr_t)__readgsqword(FIELD_OFFSET(NT_TIB,Self));return *teb!=0;
}
static int s67_mode_input_approved(void *opaque,const Db67ModeTarget *target,const Db67ModeInput *input) {
    const S67Request *r=(const S67Request *)opaque;Db67InputReadiness result;
    Db67InputReadOps ops={opaque,s67_mode_read};
    return s67_actor_current(r) && db67_input_readiness_check(&ops,target,input,&result)==DB67_INPUT_READY;
}
static int s67_mode_current_gui(void *opaque,uintptr_t function,uintptr_t *out) {
    *out=0;
    if(!s67_actor_current((const S67Request *)opaque) ||
       function!=(uintptr_t)GetModuleHandleW(NULL)+DB67_MODE_CURRENT_GUI_RVA)return 0;
    __try {*out=((uintptr_t (*)(void))function)();return 1;}
    __except(EXCEPTION_EXECUTE_HANDLER) {InterlockedExchange(&s67_actor_disabled,1);return 0;}
}
static int s67_mode_input_mask(void *opaque,uintptr_t function,uint32_t *out) {
    *out=0;
    if(!s67_actor_current((const S67Request *)opaque) ||
       function!=(uintptr_t)GetModuleHandleW(NULL)+DB67_MODE_INPUT_MASK_RVA)return 0;
    __try {*out=((uint32_t (*)(void))function)();return 1;}
    __except(EXCEPTION_EXECUTE_HANDLER) {InterlockedExchange(&s67_actor_disabled,1);return 0;}
}
static int s67_mode_predicate(void *opaque,uintptr_t function,uintptr_t model,uint32_t context[4],unsigned char *out) {
    const S67Request *r=(const S67Request *)opaque;uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);*out=0;
    if(!s67_actor_current(r) || model!=r->target.single ||
       (function!=base+DB67_MODE_POSSIBLE_RVA && function!=base+DB67_MODE_VALID_RVA))return 0;
    __try {*out=((unsigned char (*)(uintptr_t,const uint32_t *))function)(model,context);return 1;}
    __except(EXCEPTION_EXECUTE_HANDLER) {InterlockedExchange(&s67_actor_disabled,1);return 0;}
}
static Db67ModeTarget s67_mode_target(const S67Request *r) {
    return (Db67ModeTarget){(uintptr_t)GetModuleHandleW(NULL),r->target.button,r->target.manager,
        r->target.single,r->target.confirm,(uintptr_t)r->window,r->thread,r->operation,
        r->operation==S67_BACK_CREDITS,DB67_MODE_STATIC_TAG0};
}
static Db67ModeOps s67_mode_ops(const S67Request *r) {
    return (Db67ModeOps){(void *)r,s67_mode_read,s67_mode_actor,s67_mode_input_approved,
        s67_mode_current_gui,s67_mode_input_mask,s67_mode_predicate};
}
/* Separate implementation owns all DB67 native preflight and exact call RVAs.
 * It must return dispatch evidence, never an ACK. No old actor is called. */
#ifndef EU5ACCESS_DB67_ACTOR_SELFTEST
#include "db67_stage_native.inc"
#endif
#include "db67_stage_dispatch.inc"

static LRESULT CALLBACK s67_actor_message_proc(int code,WPARAM removed,LPARAM data) {
    MSG *message=(MSG *)data;
    if(code==HC_ACTION && removed==PM_REMOVE && message && message->message==s67_actor_message &&
       message->hwnd==s67_actor_window) {
        S67Request request;BOOL execute=FALSE;
        AcquireSRWLockExclusive(&s67_actor_lock);
        if(s67_actor_phase==S67_JOB_QUEUED && message->wParam==s67_actor_message_token && !message->lParam) {
            request=s67_actor_request;s67_actor_phase=S67_JOB_RUNNING;execute=TRUE;
        }
        ReleaseSRWLockExclusive(&s67_actor_lock);
        message->message=WM_NULL;message->wParam=message->lParam=0;
        if(execute) {
            S67ActorResult result={.serial=request.serial,.ticket=request.ticket,.state=S67_ACTOR_REFUSED,.reason="actor_expired"};
            __try {
                if(s67_actor_current(&request)) {
                    s67_dispatch(&request,&result);
                }
            } __except(EXCEPTION_EXECUTE_HANDLER) {
                result.state=S67_ACTOR_FAULT;result.reason="native_fault";InterlockedExchange(&s67_actor_disabled,1);
            }
            if(InterlockedCompareExchange(&s67_actor_disabled,0,0) && result.state!=S67_ACTOR_FAULT) {
                result.state=S67_ACTOR_FAULT;result.reason="native_preflight_fault";
            }
            result.finished=GetTickCount();
            AcquireSRWLockExclusive(&s67_actor_lock);
            s67_actor_result=result;s67_actor_phase=S67_JOB_DONE;
            ReleaseSRWLockExclusive(&s67_actor_lock);
            SecureZeroMemory(&request,sizeof(request));
        }
    }
    return CallNextHookEx(NULL,code,removed,data);
}
static BOOL s67_actor_post(HMODULE self,const S67Request *request) {
    if(!s67_actor_family(request) || !self || !s67_request_fresh(request,FALSE) ||
       InterlockedCompareExchange(&s67_actor_disabled,0,0) || InterlockedCompareExchange(&s67_actor_stopping,0,0) ||
       (request->origin==S67_ORIGIN_PHYSICAL && GetTickCount()-request->key_tick>=S67_PHYSICAL_TTL_MS))return FALSE;
    if(s67_actor_hook && (s67_actor_window!=request->window || s67_actor_thread!=request->thread))return FALSE;
    if(!s67_actor_hook) {
        s67_actor_message=RegisterWindowMessageW(S67_CREDITS_MESSAGE_NAME);
        if(!s67_actor_message)return FALSE;
        /* Pin before publishing a callback address, including failed setup. */
        HMODULE pinned=NULL;
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
            (LPCWSTR)(uintptr_t)&s67_actor_message_proc,&pinned))return FALSE;
        s67_actor_window=request->window;s67_actor_thread=request->thread;
        s67_actor_hook=SetWindowsHookExW(WH_GETMESSAGE,s67_actor_message_proc,self,request->thread);
        if(!s67_actor_hook)return FALSE;
    }
    /* Hook setup can consume the admission interval; never renew key time. */
    if(!s67_request_fresh(request,FALSE) || InterlockedCompareExchange(&s67_actor_disabled,0,0) ||
       InterlockedCompareExchange(&s67_actor_stopping,0,0) ||
       (request->origin==S67_ORIGIN_PHYSICAL && GetTickCount()-request->key_tick>=S67_PHYSICAL_TTL_MS))return FALSE;
    AcquireSRWLockExclusive(&s67_actor_lock);
    if(s67_actor_phase!=S67_JOB_IDLE) {ReleaseSRWLockExclusive(&s67_actor_lock);return FALSE;}
    s67_actor_request=*request;ZeroMemory(&s67_actor_result,sizeof(s67_actor_result));
    s67_actor_sent=GetTickCount();s67_actor_message_token=++s67_actor_token;
    if(!s67_actor_message_token)s67_actor_message_token=++s67_actor_token;
    s67_actor_phase=S67_JOB_QUEUED;
    BOOL sent=PostMessageW(request->window,s67_actor_message,s67_actor_message_token,0);
    if(!sent){s67_actor_phase=S67_JOB_IDLE;SecureZeroMemory(&s67_actor_request,sizeof(s67_actor_request));}
    ReleaseSRWLockExclusive(&s67_actor_lock);return sent;
}
static BOOL s67_actor_poll(S67ActorResult *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));BOOL available=FALSE;
    AcquireSRWLockExclusive(&s67_actor_lock);
    if(s67_actor_phase==S67_JOB_QUEUED && GetTickCount()-s67_actor_sent>=S67_ACTOR_TTL_MS) {
        s67_actor_result=(S67ActorResult){.serial=s67_actor_request.serial,.ticket=s67_actor_request.ticket,
            .state=S67_ACTOR_TIMEOUT,.finished=GetTickCount(),.reason="actor_queue_timeout"};s67_actor_phase=S67_JOB_DONE;
    }
    if(s67_actor_phase==S67_JOB_DONE) {
        *out=s67_actor_result;ZeroMemory(&s67_actor_result,sizeof(s67_actor_result));
        SecureZeroMemory(&s67_actor_request,sizeof(s67_actor_request));s67_actor_phase=S67_JOB_IDLE;available=TRUE;
    }
    ReleaseSRWLockExclusive(&s67_actor_lock);return available;
}
static BOOL s67_actor_pending(void) {
    BOOL pending;AcquireSRWLockShared(&s67_actor_lock);pending=s67_actor_phase!=S67_JOB_IDLE;
    ReleaseSRWLockShared(&s67_actor_lock);return pending;
}
static void s67_actor_stop(void) {
    InterlockedExchange(&s67_actor_stopping,1);
    if(s67_actor_hook){UnhookWindowsHookEx(s67_actor_hook);s67_actor_hook=NULL;}
    AcquireSRWLockExclusive(&s67_actor_lock);
    if(s67_actor_phase==S67_JOB_QUEUED) {
        s67_actor_result=(S67ActorResult){.serial=s67_actor_request.serial,.ticket=s67_actor_request.ticket,
            .state=S67_ACTOR_CANCELLED,.finished=GetTickCount(),.reason="actor_stopped"};s67_actor_phase=S67_JOB_DONE;
    }
    ReleaseSRWLockExclusive(&s67_actor_lock);
    /* RUNNING request/storage stay resident. Stop prevents all later gates. */
}

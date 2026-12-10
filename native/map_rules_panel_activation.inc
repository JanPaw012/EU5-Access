#ifndef EU5ACCESS_MAP_RULES_PANEL_ACTIVATION
#define EU5ACCESS_MAP_RULES_PANEL_ACTIVATION
/* Included after the rule actor. Full native button events use its transport;
 * this job adds an immutable whole-model result and exact panel binding.
 * The sole extra native method is the ABI-verified borrowed default getter,
 * on HWND, between separate completed source proofs, never inside RDS. */
#define MRE_PANEL_BASE 100u
typedef struct MrpSample {
    MapDocument map;MrcRoot root;MrcPanel panel;MrpModelState model;
} MrpSample;
typedef struct MrpJob {
    MrpSample before;
    MrpBinding binding;
    MrcPanel ack_panel;
    uintptr_t defaults[MRC_RULE_LIMIT];
    ULONG_PTR serial,owner;
    unsigned kind;
    BOOL defaults_ready,unchanged,native_fault,ack_panel_ready;
} MrpJob;
static MrpJob *mrp_job;
static BOOL mrp_kind(unsigned kind) {return kind>MRE_PANEL_BASE && kind<=MRE_PANEL_BASE+MRP_DELETE_PRESET;}
static BOOL mrp_sample_same(const MrpSample *a,const MrpSample *b) {
    return a && b && !memcmp(&a->map,&b->map,sizeof(a->map)) &&
        mre_root_current(&a->root,&b->root) && !memcmp(&a->panel,&b->panel,sizeof(a->panel)) &&
        !memcmp(&a->model,&b->model,sizeof(a->model));
}
static void mrp_free(MrpJob *job) {
    if(job){SecureZeroMemory(job,sizeof(*job));HeapFree(GetProcessHeap(),0,job);}
}
static BOOL mrp_focus_current(const MrcRoot *root,uintptr_t *button) {
    MrpBinding b={0};
    if(!root || !button || !mrp_job || !mrp_kind(mre_job.kind) ||
       mre_job.serial!=mrp_job->serial || mre_job.owner!=mrp_job->owner ||
       !mrc_root_identity(root,&mrp_job->before.root) ||
       !mrp_binding(root,mrp_job->kind,&b) || b.button!=mrp_job->binding.button ||
       b.controller!=mrp_job->binding.controller)return FALSE;
    *button=b.button;return TRUE;
}
static BOOL mrp_read_pair(ULONG_PTR owner,const MrcRoot *expected,BOOL exact,MrpSample *out) {
    MapDocument after_map={0};MrcRoot after_root={0};
    return out && expected && mre_live(owner,&out->map,&out->root) &&
        (exact?mre_root_current(expected,&out->root):mrc_root_identity(expected,&out->root)) &&
        mrc_panel_snapshot(&out->root,&out->panel) && mrp_model_sample(&out->root,&out->model) &&
        mre_live(owner,&after_map,&after_root) && !memcmp(&out->map,&after_map,sizeof(after_map)) &&
        mre_root_current(&out->root,&after_root) && own_window_foreground() &&
        !InterlockedCompareExchange(&navigation_paused,0,0);
}
static BOOL mrp_read(ULONG_PTR owner,const MrcRoot *expected,BOOL exact,MrpSample *out) {
    if(!out)return FALSE;SecureZeroMemory(out,sizeof(*out));
    mgr_view_busy=FALSE;mre_read_failure=MRE_READ_UNCONFIRMED;
    BOOL checked=FALSE;
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
    BOOL valid=FALSE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    __try {valid=mrp_read_pair(owner,expected,exact,out);}
    __finally {checked=mrr_finish(scope,valid,expected?expected->view.context:0u);}
    if(!checked && rds_last.reason==2u)checked=mrp_read_pair(owner,expected,exact,out);
#else
    checked=mrp_read_pair(owner,expected,exact,out);
#endif
    if(!checked)SecureZeroMemory(out,sizeof(*out));
    mre_read_failure=checked?0u:mgr_view_busy?MRE_READ_BUSY:MRE_READ_UNCONFIRMED;return checked;
}
static BOOL mrp_current_request(const ActivationRequest *r) {
    return r && mrp_job && mrp_kind(mre_job.kind) && r->map_read_serial==mrp_job->serial &&
        mre_job.serial==mrp_job->serial && mre_job.owner==mrp_job->owner &&
        mre_job.kind==MRE_PANEL_BASE+mrp_job->kind && r->entry_id==118u && r->map_rules_control &&
        r->map_action && r->menu_action && r->map_kind==MP_LIST && !r->map_rules_action &&
        !r->map_start_action && !r->map_panel_action && !r->map_select_action && !r->map_read_action &&
        !r->map_overview_read && !r->map_content_category_action && r->confirmed &&
        !wcscmp(r->label,L"Kontrolka Zasad gry") &&
        mp_country_name_thread_ready(r->generation) && !activation_modifiers() &&
        activation_window_ready(r->window,r->thread) && !activation_freshness_reason(r);
}
static _Thread_local const ActivationRequest *mrp_default_request;
static _Thread_local const MrpModelState *mrp_default_model;
static uintptr_t mrp_default_one(uintptr_t rule) {
    const ActivationRequest *r=mrp_default_request;const MrpModelState *model=mrp_default_model;
    if(!model || !mrp_current_request(r) || !ok_game_code((uintptr_t)GetModuleHandleW(NULL)+0x1E425C0u) || GetCurrentThreadId()!=r->thread)return 0;
    unsigned found=0,index=0;LoadGameVector current={0};uintptr_t pair[2]={0};
    for(unsigned i=0;i<(unsigned)model->model.count;++i)if(model->rule[i].rule==rule){++found;index=i;}
    if(found!=1u || !ld_vector(mrp_job->before.root.view.controller+0x58u,MRC_RULE_LIMIT,16u,&current) ||
       memcmp(&current,&model->model,sizeof(current)) ||
       !read_exact(current.array+(uintptr_t)index*16u,pair,sizeof(pair)) || pair[0]!=rule ||
       pair[1]!=model->rule[index].setting || !mrp_current_request(r))return 0;
#ifndef EU5ACCESS_READONLY_RESEARCH
    uintptr_t value=((MrpDefaultGetter)((uintptr_t)GetModuleHandleW(NULL)+0x1E425C0u))(rule);
    return mrp_current_request(r)?value:0;
#else
    return 0;
#endif
}
static BOOL mrp_defaults_native(const ActivationRequest *r,const MrpModelState *model,uintptr_t target[MRC_RULE_LIMIT]) {
    SecureZeroMemory(target,sizeof(uintptr_t)*MRC_RULE_LIMIT);
    if(mrp_default_request || !mrp_current_request(r) || !ok_game_code((uintptr_t)GetModuleHandleW(NULL)+0x1E425C0u) || GetCurrentThreadId()!=r->thread)return FALSE;
#ifndef EU5ACCESS_READONLY_RESEARCH
    BOOL valid=FALSE;mrp_default_request=r;mrp_default_model=model;
    __try {
        __try {valid=mrp_default_targets(model,target,mrp_default_one) && mrp_current_request(r);}
        __except(EXCEPTION_EXECUTE_HANDLER) {
            SecureZeroMemory(target,sizeof(uintptr_t)*MRC_RULE_LIMIT);
            if(mrp_job)mrp_job->native_fault=TRUE;
            InterlockedExchange(&activation_disabled,1);valid=FALSE;
        }
    } __finally {mrp_default_request=NULL;mrp_default_model=NULL;}
    return valid;
#else
    (void)model;return FALSE;
#endif
}
static BOOL mrp_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    if(!mrp_current_request(r) || (mrp_job->kind!=MRP_IRONMAN && mrp_job->kind!=MRP_RESET))return FALSE;
    MrpSample *now=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*now));if(!now)return FALSE;
    MrpBinding binding={0};BOOL valid=FALSE;
    __try {
        valid=mrp_read(mrp_job->owner,&mrp_job->before.root,TRUE,now) &&
            mrp_sample_same(now,&mrp_job->before) && mp_request_matches(r,&now->map) &&
            mrp_binding(&now->root,mrp_job->kind,&binding) && binding.enabled &&
            !memcmp(&binding,&mrp_job->binding,sizeof(binding)) &&
            mre_surface(&now->map,&now->root.view,binding.button) &&
            gui_roots_match_found(&r->found) && tool_dialogs_empty(&r->found);
        if(valid && mrp_job->kind==MRP_RESET) {
            /* Ghidra1E425C0:27E, exact x64 ABI: setting*(rule*), borrowed.
             * No worker/research call; the local native boundary owns faults.
             * Repeat every final actor proof: conditional defaults may change. */
            valid=ok_game_code((uintptr_t)GetModuleHandleW(NULL)+0x1E425C0u) && GetCurrentThreadId()==r->thread;
#ifndef EU5ACCESS_READONLY_RESEARCH
            uintptr_t target[MRC_RULE_LIMIT]={0};
            if(valid)valid=mrp_defaults_native(r,&now->model,target);
            if(valid && mrp_job->defaults_ready)valid=!memcmp(target,mrp_job->defaults,sizeof(target));
            /* A new completed proof follows all getter calls. No RDS crosses
             * a native method, and no changed model reaches the event. */
            if(valid)valid=mrp_read(mrp_job->owner,&mrp_job->before.root,TRUE,now) &&
                mrp_sample_same(now,&mrp_job->before) && mrp_current_request(r);
            if(valid){memcpy(mrp_job->defaults,target,sizeof(target));mrp_job->defaults_ready=TRUE;}
            SecureZeroMemory(target,sizeof(target));
#else
            valid=FALSE;
#endif
        }
        if(valid) {
            *button=binding.button;*context=now->root.view.context;*root=now->root.view.root;
            valid=*button==r->tester.ok_button && mrp_current_request(r) &&
                read_exact(*context+0xE0u,special,8) && object_name_is(*special,"_tooltip_root_");
        }
    } __finally {SecureZeroMemory(now,sizeof(*now));HeapFree(GetProcessHeap(),0,now);}
    return valid;
}
static BOOL request_mrp_action(HMODULE self,ULONG_PTR owner,const MrcRoot *expected,
                               unsigned kind,ULONG_PTR *serial) {
    if(!serial || !expected || ok_activation_pending() || activation_modifiers() ||
       (kind!=MRP_IRONMAN && kind!=MRP_RESET))return FALSE;
    MrpJob *next=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*next));if(!next)return FALSE;
    BOOL valid=mrp_read(owner,expected,TRUE,&next->before) && !next->before.model.preset_window &&
        mrp_binding(&next->before.root,kind,&next->binding) && next->binding.enabled &&
        mre_surface(&next->before.map,&next->before.root.view,next->binding.button);
    if(!valid){mrp_free(next);return FALSE;}
    next->owner=owner;next->kind=kind;next->serial=++mre_serial;if(!next->serial)next->serial=++mre_serial;
    ActivationRequest r={0};MreJob descriptor={0};
    const MapLayout *l=&next->before.map.layout;const NgLobbyProof *p=&l->proof;
    descriptor.map=next->before.map;descriptor.root=next->before.root;
    descriptor.serial=next->serial;descriptor.owner=owner;descriptor.kind=MRE_PANEL_BASE+kind;
    r.menu_action=TRUE;r.map_action=TRUE;r.map_rules_control=TRUE;r.map_kind=MP_LIST;
    r.confirmed=TRUE;r.map_read_serial=next->serial;r.entry_id=118u;
    r.map_owner=p->owner;r.map_model=p->model;r.map_handler=p->session.handler;
    r.map_layer=p->layer;r.map_root=p->root;r.map_context=p->context;
    r.map_back=l->back;r.map_tab=l->tab;r.map_list=l->list;r.map_game_lobby=next->before.map.vars.model;
    r.tester.ok_button=next->binding.button;wcscpy(r.label,L"Kontrolka Zasad gry");
    if(!discover_gui_dialogs_from_roots(&r.found) || !gui_roots_match_found(&r.found) ||
       !tool_dialogs_empty(&r.found)){mrp_free(next);return FALSE;}
    MrpJob *previous=mrp_job;MreJob old=mre_job;mrp_job=next;mre_job=descriptor;
    if(!post_activation(self,&r,last_input_tick)){mrp_job=previous;mre_job=old;mrp_free(next);return FALSE;}
    mrp_free(previous);*serial=next->serial;return TRUE;
}
static BOOL mrp_ack(ULONG_PTR serial,MrcDocument *out) {
    if(!mrp_job || serial!=mrp_job->serial || !out || ok_activation_pending() ||
       mre_job.serial!=serial || mre_job.owner!=mrp_job->owner || mre_job.kind!=MRE_PANEL_BASE+mrp_job->kind ||
       !mre_document(mrp_job->owner,out) || !mrc_root_identity(&out->root,&mrp_job->before.root))return FALSE;
    mrp_job->ack_panel_ready=FALSE;SecureZeroMemory(&mrp_job->ack_panel,sizeof(mrp_job->ack_panel));
    MrpSample *now=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*now));if(!now)return FALSE;
    BOOL valid=mrp_read(mrp_job->owner,&out->root,TRUE,now) && !now->model.preset_window;
    if(valid && mrp_job->kind==MRP_IRONMAN) {
        const MrcPanelItem *before=NULL,*after=NULL;
        for(unsigned i=0;i<mrp_job->before.panel.count;++i)if(mrp_job->before.panel.item[i].kind==MRC_IRONMAN)before=&mrp_job->before.panel.item[i];
        for(unsigned i=0;i<now->panel.count;++i)if(now->panel.item[i].kind==MRC_IRONMAN)after=&now->panel.item[i];
        valid=mrp_model_settings_same(&mrp_job->before.model,&now->model) &&
            now->model.ironman==(mrp_job->before.model.ironman?0u:1u) &&
            now->model.selected==mrp_job->before.model.selected && before && after &&
            !wcscmp(before->name,after->name) && wcscmp(before->value,after->value)!=0;
    } else if(valid && mrp_job->kind==MRP_RESET) {
        valid=mrp_job->defaults_ready && now->model.selected==-1 &&
            mrp_model_targets(&mrp_job->before.model,&now->model,mrp_job->defaults);
        if(valid)mrp_job->unchanged=mrp_model_settings_same(&mrp_job->before.model,&now->model) &&
            mrp_job->before.model.selected==-1 && now->model.ironman==mrp_job->before.model.ironman;
    } else valid=FALSE;
    if(valid) {
        for(unsigned i=0;i<out->count;++i) {
            const MrcItem *item=&out->item[i];
            if(item->index>=(unsigned)now->model.model.count ||
               item->rule!=now->model.rule[item->index].rule ||
               item->setting!=now->model.rule[item->index].setting){valid=FALSE;break;}
        }
    }
    if(valid){mrp_job->ack_panel=now->panel;mrp_job->ack_panel_ready=TRUE;}
    SecureZeroMemory(now,sizeof(*now));HeapFree(GetProcessHeap(),0,now);return valid;
}
#endif

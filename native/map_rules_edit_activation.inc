#ifndef EU5ACCESS_MAP_RULES_EDIT_ACTIVATION
#define EU5ACCESS_MAP_RULES_EDIT_ACTIVATION
/* Only full native button events. Never call GuiGameRule Prev/Next, Apply,
 * or the UI-variable setter directly. Resident copies live until drain. */
typedef struct MreJob {
    MapDocument map;
    MrcRoot root;
    MrcItem item;
    MrbBinding binding;
    ULONG_PTR serial,owner;
    unsigned kind,target;
} MreJob;
static MreJob mre_job;
static ULONG_PTR mre_serial;
#ifdef EU5ACCESS_MAP_RULES_PRESET_BINDING
static BOOL mrw_kind(unsigned kind);
static BOOL mrw_focus_current(const MrcRoot *root,uintptr_t *button);
static BOOL mrw_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,uintptr_t *root,uintptr_t *special);
#endif
#ifdef EU5ACCESS_MAP_RULES_PANEL_BINDING
static BOOL mrp_kind(unsigned kind);
static BOOL mrp_focus_current(const MrcRoot *root,uintptr_t *button);
static BOOL mrp_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,uintptr_t *root,uintptr_t *special);
static BOOL request_mrp_action(HMODULE self,ULONG_PTR owner,const MrcRoot *expected,unsigned kind,ULONG_PTR *serial);
static BOOL mrp_ack(ULONG_PTR serial,MrcDocument *out);
#endif
enum {MRE_READ_UNCONFIRMED=1,MRE_READ_BUSY};
static unsigned mre_read_failure;
static BOOL mre_surface(const MapDocument *map,const MgrView *view,uintptr_t button) {
    if(mgr_surface(map,view,button))return TRUE;
    uintptr_t focus[2]={button,button};
    /* Native button input may focus the last control. Admit only that same
     * still-bound control, re-proved through the actual current page/member.
     * No blanket allowance for other widgets in the Rules window. */
    if(mre_job.serial && mre_job.owner==mgr_job.family && view && view->state==MGR_OPEN) {
        MrcRoot root={0};MrcItem item={0};MrbBinding binding={0};
#ifdef EU5ACCESS_MAP_RULES_PRESET_BINDING
        if(mrw_kind(mre_job.kind)) {
            if(mrc_root_sample(map,&root) && mgr_view_same_identity(&root.view,view))
                (void)mrw_focus_current(&root,&focus[1]);
        } else
#endif
#ifdef EU5ACCESS_MAP_RULES_PANEL_BINDING
        if(mrp_kind(mre_job.kind)) {
            if(mrc_root_sample(map,&root) && mgr_view_same_identity(&root.view,view))
                (void)mrp_focus_current(&root,&focus[1]);
        } else
#endif
        if(mrc_root_sample(map,&root) && mgr_view_same_identity(&root.view,view) &&
           (mre_job.kind==MRE_TAB || mrc_item_current(&root,&mre_job.item,&item)) &&
           mrb_binding(&root,mre_job.kind==MRE_TAB?NULL:&item,mre_job.kind,mre_job.target,&binding) &&
           binding.button==mre_job.binding.button)focus[1]=binding.button;
    }
    return view && view->context==map->layout.proof.context && mp_surface_ready_extra(map,MP_BACK,focus);
}
static BOOL mre_live(ULONG_PTR owner,MapDocument *map,MrcRoot *root) {
    MpButtonBinding back={0};
    return owner && owner==mgr_job.serial && own_window_foreground() &&
        !InterlockedCompareExchange(&navigation_paused,0,0) && mp_snapshot(map) &&
        mrc_root_sample(map,root) && mgr_job_identity(map,&root->view) &&
        mgr_button_binding_sample(map,TRUE,&back) && mre_surface(map,&root->view,back.button);
}
static BOOL mre_root_current(const MrcRoot *a,const MrcRoot *b) {
    MrcRoot x=*a,y=*b;x.view.frame=y.view.frame;
    return !memcmp(&x,&y,sizeof(x));
}
static BOOL mre_item_equal(const MrcItem *a,const MrcItem *b) {
    MrcItem x=*a,y=*b;x.position=y.position;return !memcmp(&x,&y,sizeof(x));
}
static BOOL mre_item_read_pair(ULONG_PTR owner,const MrcRoot *expected,const MrcItem *item,MrcItem *out) {
    MapDocument map={0},after_map={0};MrcRoot root={0},after_root={0};
    mre_read_failure=MRE_READ_UNCONFIRMED;mgr_view_busy=FALSE;
    BOOL okay=expected && item && out && mre_live(owner,&map,&root) && mre_root_current(expected,&root) &&
        mrc_item_current(&root,item,out) && mre_live(owner,&after_map,&after_root) &&
        !memcmp(&map,&after_map,sizeof(map)) && mre_root_current(&root,&after_root) && own_window_foreground() &&
        !InterlockedCompareExchange(&navigation_paused,0,0);
    mre_read_failure=okay?0u:mgr_view_busy?MRE_READ_BUSY:MRE_READ_UNCONFIRMED;
    return okay;
}
static BOOL mre_document_read_pair(ULONG_PTR owner,MrcDocument *out) {
    MapDocument map={0};MrcRoot root={0};
    return out && mre_live(owner,&map,&root) && mrc_snapshot(&map,out) &&
        mgr_job_identity(&map,&out->root.view) && own_window_foreground() &&
        !InterlockedCompareExchange(&navigation_paused,0,0);
}
#include "map_rules_edit_read_scope.inc"
#ifdef EU5ACCESS_MAP_RULES_PANEL
static BOOL mre_panel_read_pair(ULONG_PTR owner,const MrcRoot *expected,const MrcPanel *previous,MrcPanel *out) {
    MapDocument map={0},after_map={0};MrcRoot root={0},after_root={0};
    mgr_view_busy=FALSE;mre_read_failure=MRE_READ_UNCONFIRMED;
    BOOL okay=out && mre_live(owner,&map,&root) && (!expected || mre_root_current(expected,&root)) &&
        mrc_panel_snapshot(&root,out) && (!previous || !previous->loaded || mrc_panel_identity(previous,out)) &&
        mre_live(owner,&after_map,&after_root) && !memcmp(&map,&after_map,sizeof(map)) &&
        mre_root_current(&root,&after_root) && own_window_foreground() &&
        !InterlockedCompareExchange(&navigation_paused,0,0);
    mre_read_failure=okay?0u:mgr_view_busy?MRE_READ_BUSY:MRE_READ_UNCONFIRMED;return okay;
}
static BOOL mre_panel_read(ULONG_PTR owner,const MrcRoot *expected,const MrcPanel *previous,MrcPanel *out) {
    if(!out)return FALSE;SecureZeroMemory(out,sizeof(*out));
    mre_read_failure=MRE_READ_UNCONFIRMED;mgr_view_busy=FALSE;
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
    RdsScope *scope=rds_begin();if(!scope)return FALSE;BOOL valid=FALSE,checked=FALSE;
    __try {valid=mre_panel_read_pair(owner,expected,previous,out);}
    __finally {checked=mrr_finish(scope,valid,expected?expected->view.context:valid?out->context:0u);if(!checked)SecureZeroMemory(out,sizeof(*out));}
    if(!checked && rds_last.reason==2u) {
        valid=FALSE;
        __try {valid=mre_panel_read_pair(owner,expected,previous,out);}
        __finally {if(!valid)SecureZeroMemory(out,sizeof(*out));}
        return valid;
    }
    mre_read_failure=checked?0u:mgr_view_busy?MRE_READ_BUSY:MRE_READ_UNCONFIRMED;return checked;
#else
    BOOL okay=mre_panel_read_pair(owner,expected,previous,out);if(!okay)SecureZeroMemory(out,sizeof(*out));return okay;
#endif
}
#endif
static BOOL mre_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
#ifdef EU5ACCESS_MAP_RULES_PRESET_BINDING
    if(mrw_kind(mre_job.kind))return mrw_menu_state(r,button,context,root,special);
#endif
#ifdef EU5ACCESS_MAP_RULES_PANEL_BINDING
    if(mrp_kind(mre_job.kind))return mrp_menu_state(r,button,context,root,special);
#endif
    MapDocument map={0};MrcRoot fresh={0};MrcItem item={0};MrbBinding binding={0};
    if(!r || !r->map_rules_control || !r->map_action || !r->menu_action || r->map_rules_action ||
       r->map_start_action || r->map_panel_action || r->map_select_action || r->map_read_action ||
       r->map_overview_read || r->map_content_category_action || r->map_kind!=MP_LIST ||
       r->entry_id!=118u || !r->map_read_serial || r->map_read_serial!=mre_job.serial ||
       wcscmp(r->label,L"Kontrolka Zasad gry") || r->confirmed!=(mre_job.kind!=MRE_TAB) ||
       !mp_country_name_thread_ready(r->generation) || activation_modifiers() ||
       !activation_window_ready(r->window,r->thread) || !mre_live(mre_job.owner,&map,&fresh) ||
       !mp_request_matches(r,&map) || memcmp(&map,&mre_job.map,sizeof(map)) ||
       !mre_root_current(&fresh,&mre_job.root))return FALSE;
    if(mre_job.kind!=MRE_TAB && (!mrc_item_current(&fresh,&mre_job.item,&item) ||
       !mre_item_equal(&item,&mre_job.item)))return FALSE;
    if(!mrb_binding(&fresh,mre_job.kind==MRE_TAB?NULL:&item,mre_job.kind,mre_job.target,&binding) ||
       memcmp(&binding,&mre_job.binding,sizeof(binding)) || !mre_surface(&map,&fresh.view,binding.button) ||
       !gui_roots_match_found(&r->found) || !tool_dialogs_empty(&r->found) ||
       !mp_country_name_thread_ready(r->generation) || activation_modifiers())return FALSE;
    *button=binding.button;*context=fresh.view.context;*root=fresh.view.root;
    return *button==r->tester.ok_button && read_exact(*context+0xE0u,special,8) &&
        object_name_is(*special,"_tooltip_root_");
}
static BOOL request_mre_action(HMODULE self,ULONG_PTR owner,const MrcRoot *expected,
                               const MrcItem *expected_item,unsigned kind,unsigned target,ULONG_PTR *serial) {
#ifdef EU5ACCESS_MAP_RULES_PANEL_BINDING
    if(mrp_kind(kind))return request_mrp_action(self,owner,expected,kind-100u,serial);
#endif
    MreJob next={0};ActivationRequest r={0};
    if(!serial || !expected || ok_activation_pending() || activation_modifiers() ||
       (kind!=MRE_TAB && kind!=MRE_PREVIOUS && kind!=MRE_NEXT) ||
       !mre_live(owner,&next.map,&next.root) || !mre_root_current(expected,&next.root))return FALSE;
    if(kind!=MRE_TAB && (!expected_item || !mrc_item_current(&next.root,expected_item,&next.item) ||
       !mre_item_equal(expected_item,&next.item)))return FALSE;
    if(!mrb_binding(&next.root,kind==MRE_TAB?NULL:&next.item,kind,target,&next.binding) ||
       !mre_surface(&next.map,&next.root.view,next.binding.button))return FALSE;
    next.owner=owner;next.kind=kind;next.target=target;next.serial=++mre_serial;
    if(!next.serial)next.serial=++mre_serial;
    const MapLayout *l=&next.map.layout;const NgLobbyProof *p=&l->proof;
    r.menu_action=TRUE;r.map_action=TRUE;r.map_rules_control=TRUE;r.map_kind=MP_LIST;
    r.confirmed=kind!=MRE_TAB;r.map_read_serial=next.serial;r.entry_id=118u;
    r.map_owner=p->owner;r.map_model=p->model;r.map_handler=p->session.handler;
    r.map_layer=p->layer;r.map_root=p->root;r.map_context=p->context;
    r.map_back=l->back;r.map_tab=l->tab;r.map_list=l->list;r.map_game_lobby=next.map.vars.model;
    r.tester.ok_button=next.binding.button;wcscpy(r.label,L"Kontrolka Zasad gry");
    if(!discover_gui_dialogs_from_roots(&r.found) || !gui_roots_match_found(&r.found) ||
       !tool_dialogs_empty(&r.found))return FALSE;
    MreJob previous=mre_job;mre_job=next;
    if(!post_activation(self,&r,last_input_tick)) {mre_job=previous;return FALSE;}
    *serial=next.serial;return TRUE;
}
/* ACK: a new completed sample, exact destination pointer/index and changed
 * public value. A dispatched/void result never constitutes success. */
static BOOL mre_ack(ULONG_PTR serial,MrcDocument *out) {
#ifdef EU5ACCESS_MAP_RULES_PANEL_BINDING
    if(mrp_kind(mre_job.kind))return mrp_ack(serial,out);
#endif
    if(!serial || serial!=mre_job.serial || !mre_document(mre_job.owner,out) ||
       !mrc_root_identity(&out->root,&mre_job.root))return FALSE;
    if(mre_job.kind==MRE_TAB)return out->root.page_index==mre_job.target;
    if(out->root.page_index!=mre_job.root.page_index)return FALSE;
    const MrcItem *before=&mre_job.item;
    unsigned count=(unsigned)before->choices.count;
    if(count<2u)return FALSE;
    unsigned expected=(before->choice_index+(mre_job.kind==MRE_NEXT?1u:count-1u))%count;
    for(unsigned i=0;i<out->count;++i) {
        const MrcItem *after=&out->item[i];
        if(after->index!=before->index)continue;
        return after->model==before->model && after->rule==before->rule &&
            after->setting==before->choice[expected] && after->choice_index==expected &&
            !memcmp(&after->choices,&before->choices,sizeof(after->choices)) &&
            !memcmp(after->choice,before->choice,sizeof(after->choice)) && wcscmp(after->value,before->value)!=0;
    }
    return FALSE;
}
#ifdef EU5ACCESS_MAP_RULES_PANEL_BINDING
#include "map_rules_panel_activation.inc"
#endif
#ifdef EU5ACCESS_MAP_RULES_PRESET_BINDING
#include "map_rules_preset_source.inc"
#include "map_rules_preset_activation.inc"
#endif
#endif

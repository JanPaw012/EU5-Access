#ifndef EU5ACCESS_MAP_RULES_ACTIVATION
#define EU5ACCESS_MAP_RULES_ACTIVATION
#include "lobby_read_diagnostic.h"
#include "map_rules_return_admission.h"
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
static BOOL mrr_finish(RdsScope *,BOOL,uintptr_t);
#endif
/* Open/close only: the complete measured lobby button events run through
 * menu_checked_call on HWND. No Ready, rule setter or direct Show/Hide call.
 * A resident job owns its values through transport drain. Visibility and
 * unchanged selection (including the exact empty tuple) are proved again
 * independently of the dispatch result. */
typedef struct MgrJob {
    MapDocument document;
    MgrView view;
    MpButtonBinding binding;
    MpCountrySelection selection;
    uintptr_t country;
    ULONG_PTR serial,family;
    BOOL closing;
} MgrJob;
static MgrJob mgr_job;
static ULONG_PTR mgr_serial;
static unsigned mgr_failure_stage;
static BOOL mgr_selection(const MapDocument *doc,MpCountrySelection *out,uintptr_t *country) {
    uintptr_t database=0,provider_vtable=0,resolve=0,base=(uintptr_t)GetModuleHandleW(NULL);
    if(!out || !country)return FALSE;
    *country=0;
    if(!doc || !mps_single_player(doc) || !mpcs_selection_read(doc->layout.proof.model,out))return FALSE;
    /* Native ClearPreselection DCABD0:10 and the measured closed Rules
     * entrance use precisely this pair. Partial/mixed tuples still refuse. */
    if(!out->provider && out->fullref==UINT32_MAX)return TRUE;
    return ld_pointer(out->provider) && out->fullref!=UINT32_MAX &&
        read_exact(out->provider,&provider_vtable,8) && provider_vtable==base+0x65FBB28u &&
        read_exact(provider_vtable+8u,&resolve,8) && resolve==base+0x38AA340u &&
        read_exact(base+0x83B3E58u,&database,8) && mpcs_resolve(database,out->fullref,country);
}
static BOOL mgr_owner_matches(const MapDocument *a,const MapDocument *b) {
    const NgLobbyProof *x=&a->layout.proof,*y=&b->layout.proof;
    return a->loaded && b->loaded && !memcmp(&x->session,&y->session,sizeof(x->session)) &&
        x->model==y->model && x->owner==y->owner && x->layer==y->layer &&
        x->root==y->root && x->context==y->context && x->record==y->record &&
        x->type==y->type && a->vars.model==b->vars.model && a->vars.type==b->vars.type &&
        a->vars.record==b->vars.record;
}
static BOOL mgr_surface(const MapDocument *doc,const MgrView *view,uintptr_t button) {
    uintptr_t focus[2]={button,button};
    /* Rules is a non-modal sibling panel. Unknown active modal/capture or
     * another focused widget still refuses; this adds no modal exception. */
    return view && view->context==doc->layout.proof.context &&
        mp_surface_ready_extra(doc,MP_BACK,focus);
}
static BOOL mgr_action_surface(const MapDocument *doc,const MgrView *view,uintptr_t button,BOOL opening) {
    if(mgr_surface(doc,view,button))return TRUE;
    /* Only the full entrance event may proceed to NativePick with the
     * exactly proved List-row popup. An OPEN-state ACK, general reads,
     * edit and close do not inherit it; native special/root picks still run. */
    if(opening && view && view->state==1u && view->context==doc->layout.proof.context) {
        uintptr_t focus[2]={button,button};
        if(mp_rules_open_pick_surface_ready_extra(doc,focus))return TRUE;
    }
#ifdef EU5ACCESS_RULES_FULL_UI
    return view && view->state==2u && mre_surface(doc,view,button);
#else
    return FALSE;
#endif
}
static BOOL mgr_job_identity(const MapDocument *doc,const MgrView *view) {
    MpCountrySelection selection={0};uintptr_t country=0;
    return mgr_job.serial && mgr_owner_matches(doc,&mgr_job.document) &&
        mgr_view_same_identity(view,&mgr_job.view) && mgr_selection(doc,&selection,&country) &&
        !memcmp(&selection,&mgr_job.selection,sizeof(selection)) && country==mgr_job.country;
}
static BOOL mgr_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    MapDocument doc={0};MgrView view={0};MpButtonBinding binding={0};
    if(!r || !r->menu_action || !r->map_action || !r->map_rules_action || r->map_rules_control ||
       r->map_start_action || r->map_panel_action || r->map_select_action ||
       r->map_read_action || r->map_overview_read || r->map_content_category_action ||
       r->confirmed || r->map_kind!=MP_LIST || r->entry_id!=(mgr_job.closing?117u:116u) ||
       !r->map_read_serial || r->map_read_serial!=mgr_job.serial ||
       wcscmp(r->label,mgr_job.closing?L"Powrót z zasad gry":L"Zasady gry") ||
       !mp_country_name_thread_ready(r->generation) || !activation_window_ready(r->window,r->thread) ||
       activation_modifiers() || !mp_snapshot(&doc) || !mp_request_matches(r,&doc) ||
       memcmp(&doc,&mgr_job.document,sizeof(doc)) || !mgr_view_snapshot(&doc,&view) ||
       view.state!=(mgr_job.closing?2u:1u) || !mgr_job_identity(&doc,&view) ||
       !mgr_button_binding_sample(&doc,mgr_job.closing,&binding) ||
       !mp_binding_matches(&binding,&mgr_job.binding) || !mgr_action_surface(&doc,&view,binding.button,!mgr_job.closing) ||
       !gui_roots_match_found(&r->found) || !tool_dialogs_empty(&r->found) ||
       !mp_country_name_thread_ready(r->generation) || activation_modifiers()) return FALSE;
    *button=binding.button;*context=doc.layout.proof.context;*root=doc.layout.proof.root;
    return *button==r->tester.ok_button && read_exact(*context+0xE0u,special,8) &&
        object_name_is(*special,"_tooltip_root_");
}
static BOOL mgr_prepare_inner(const MapDocument *expected,BOOL closing,ActivationRequest *request,MgrJob *job) {
    ActivationRequest r={0};MgrJob next={0};
    mgr_failure_stage=ldy_read.stage=1u;
    if(ok_activation_pending())return FALSE;
    ldy_read.focus_known=1u;ldy_read.focus=!!own_window_foreground();
    if(!ldy_read.focus ||
       !mp_snapshot(&next.document) || (expected && memcmp(expected,&next.document,sizeof(*expected))) ||
       (!closing && !expected)) return FALSE;
    mgr_failure_stage=ldy_read.stage=2u;
    if(!mgr_view_snapshot(&next.document,&next.view) ||
       next.view.state!=(closing?2u:1u) || (closing && !mgr_job_identity(&next.document,&next.view)) ||
       !mgr_selection(&next.document,&next.selection,&next.country)) return FALSE;
    ldy_read.state=next.view.state;
    mgr_failure_stage=ldy_read.stage=3u;
    if(
       !mgr_button_binding_sample(&next.document,closing,&next.binding) ||
       !mgr_button_binding(&next.document,closing)) return FALSE;
    mgr_failure_stage=ldy_read.stage=4u;
    if(!mgr_action_surface(&next.document,&next.view,next.binding.button,!closing)) return FALSE;
    next.closing=closing;
    const MapLayout *l=&next.document.layout;const NgLobbyProof *p=&l->proof;
    r.menu_action=TRUE;r.map_action=TRUE;r.map_rules_action=TRUE;r.map_kind=MP_LIST;
    r.entry_id=closing?117u:116u;
    r.map_owner=p->owner;r.map_model=p->model;r.map_handler=p->session.handler;
    r.map_layer=p->layer;r.map_root=p->root;r.map_context=p->context;
    r.map_back=l->back;r.map_tab=l->tab;r.map_list=l->list;r.map_game_lobby=next.document.vars.model;
    r.tester.ok_button=next.binding.button;wcscpy(r.label,closing?L"Powrót z zasad gry":L"Zasady gry");
    mgr_failure_stage=ldy_read.stage=5u;
    if(!discover_gui_dialogs_from_roots(&r.found) || !gui_roots_match_found(&r.found) ||
       !tool_dialogs_empty(&r.found)) return FALSE;
    *request=r;*job=next;return TRUE;
}
static unsigned mgr_request_admit(HMODULE self,const MapDocument *expected,BOOL closing,
        ULONG_PTR owner,DWORD tick,ULONG_PTR *serial,BOOL (*current)(void *),void *opaque) {
    ActivationRequest r={0};MgrJob next={0};BOOL valid=FALSE;
    mgr_failure_stage=1u;
    ldy_read=(LdyRead){.stage=1u,.requested=owner,.job=mgr_job.serial};
    if(!serial || (closing && (!owner || owner!=mgr_job.serial)) ||
       (current && !current(opaque)))return MGR_ADMIT_REFUSED;
    *serial=0;
#ifdef EU5ACCESS_RULES_FULL_UI
    mgr_view_busy=FALSE;
#endif
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
    if(closing) {
        RdsScope *scope=rds_begin();if(!scope)return MGR_ADMIT_REFUSED;
        BOOL sampled=FALSE;
        __try {sampled=mgr_prepare_inner(expected,closing,&r,&next);}
        __finally {valid=mrr_finish(scope,sampled,mgr_job.document.layout.proof.context);}
        if(sampled && !valid)mgr_failure_stage=ldy_read.stage=7u;
    } else
#endif
    valid=mgr_prepare_inner(expected,closing,&r,&next);
    if(!valid) {
#ifdef EU5ACCESS_RULES_FULL_UI
        if(closing && mgr_view_busy)return MGR_ADMIT_BUSY;
#endif
        return MGR_ADMIT_REFUSED;
    }
    mgr_failure_stage=ldy_read.stage=8u;
    if((closing && owner!=mgr_job.serial) || (current && !current(opaque)))return MGR_ADMIT_REFUSED;
    next.serial=++mgr_serial;if(!next.serial)next.serial=++mgr_serial;
    next.family=closing?mgr_job.family:next.serial;r.map_read_serial=next.serial;
    MgrJob previous=mgr_job;mgr_job=next;
    mgr_failure_stage=ldy_read.stage=6u;
    if(!post_activation(self,&r,tick)) {mgr_job=previous;return MGR_ADMIT_REFUSED;}
    *serial=next.serial;mgr_failure_stage=ldy_read.stage=0u;return MGR_ADMIT_POSTED;
}
static unsigned request_mgr_close_admission(HMODULE self,ULONG_PTR owner,DWORD tick,
        ULONG_PTR *serial,BOOL (*current)(void *),void *opaque) {
    unsigned result=mgr_request_admit(self,NULL,TRUE,owner,tick,serial,current,opaque);
    if(result!=MGR_ADMIT_BUSY)
        activation_log(result==MGR_ADMIT_POSTED?L"rules_request_posted":L"rules_request_rejected",
            NULL,NULL,(int)mgr_failure_stage);
    return result;
}
static BOOL request_mgr_action(HMODULE self,const MapDocument *expected,BOOL closing,ULONG_PTR *serial) {
    BOOL ok=mgr_request_admit(self,expected,closing,mgr_job.serial,last_input_tick,serial,NULL,NULL)==MGR_ADMIT_POSTED;
    activation_log(ok?L"rules_request_posted":L"rules_request_rejected",NULL,NULL,(int)mgr_failure_stage);
    if(!ok && mgr_failure_stage==2u)
        activation_log(L"rules_request_view_stage",NULL,NULL,(int)InterlockedCompareExchange(&mgr_view_failure_stage,0,0));
    return ok;
}
static unsigned mgr_state_read_sample(ULONG_PTR serial) {
#ifdef EU5ACCESS_RULES_FULL_UI
    mgr_view_busy=FALSE;
#endif
    MapDocument doc={0};MgrView view={0};MpButtonBinding binding={0};
    ldy_read=(LdyRead){.requested=serial,.job=mgr_job.serial};
#define MGR_READ_DIAG(expr,stage_id) do {ldy_read.stage=stage_id;if(!(expr))return 0u;}while(0)
    MGR_READ_DIAG(serial,1u);
    MGR_READ_DIAG(serial==mgr_job.serial,2u);
    ldy_read.focus_known=1;ldy_read.focus=!!own_window_foreground();
    MGR_READ_DIAG(ldy_read.focus,3u);
    MGR_READ_DIAG(mp_snapshot(&doc),4u);
    MGR_READ_DIAG(mgr_view_snapshot(&doc,&view),5u);
    MGR_READ_DIAG(mgr_job_identity(&doc,&view),6u);
    MGR_READ_DIAG(mgr_button_binding_sample(&doc,view.state==2u,&binding),7u);
    MGR_READ_DIAG(mgr_action_surface(&doc,&view,binding.button,!mgr_job.closing),8u);
#undef MGR_READ_DIAG
    ldy_read.stage=0;ldy_read.state=view.state;
    return view.state;
}
#include "map_rules_state_read_scope.inc"
static unsigned mgr_result_state(ULONG_PTR serial) {return mgr_current_state(serial);}
#endif

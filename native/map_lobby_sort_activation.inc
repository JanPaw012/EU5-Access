#ifndef EU5ACCESS_MAP_LOBBY_SORT_ACTIVATION
#define EU5ACCESS_MAP_LOBBY_SORT_ACTIVATION
/* Ordinary full left-button event only, on the existing HWND transport.
 * SortApply148B2B0/A640D0 sorts the native +200 vector synchronously;
 * only after TRUE does A19800 publish active key/direction and dirty|2.
 * Never call a sorter/comparator/model directly, and never dispatch right.
 * A proved row tooltip may pass the MLS-specific surface precondition.
 * This does not prove an executable event: the common HWND actor still
 * performs special/root NativePick, blocked/mode, freshness and repeat
 * checks before the complete primary12/13 event. No popup is dismissed.
 * Completed event + expected key/direction + settled GUI + full fresh
 * source membership is the ACK. No order-change guess for tied lists. */
typedef struct MlsSnapshot {
    MapDocument document;
    MpCountrySourceHeader source;
    MlsBinding binding;
    MlsState state;
    MleSelected selected;
    unsigned index,expected_direction;
    LONG generation;
} MlsSnapshot;
typedef struct MlsJob {
    MlsSnapshot before;
    MpCountrySource source;
    ULONG_PTR serial;
    LONG generation;
} MlsJob;
static MlsJob mls_job;
static ULONG_PTR mls_serial;
#include "map_lobby_sort_read_scope.inc"
static BOOL mls_key_member(const MlsState *state,const MlsBinding *binding) {
    return state && binding && state->key_array && state->key_count>0 && state->key_count<=32 &&
        binding->model>=state->key_array && (binding->model-state->key_array)%0x40u==0 &&
        (binding->model-state->key_array)/0x40u<(unsigned)state->key_count;
}
static BOOL mls_surface(const MapDocument *doc,uintptr_t button) {
    uintptr_t focus[2]={button,button};return mp_sort_pick_surface_ready_extra(doc,focus);
}
static BOOL mls_snapshot_sample(const MapDocument *expected,const MpCountrySource *source,
                                unsigned index,MlsSnapshot *out,BOOL read_surface) {
    MlsSnapshot s={0};MgrView view={0};
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!expected || !source || !source->loaded || index>=MLS_KEY_COUNT ||
       !mp_snapshot(&s.document) || memcmp(expected,&s.document,sizeof(*expected)) ||
       !s.document.list_known || !s.document.list_visible || !s.document.vars.known || !s.document.vars.selected ||
       !mps_single_player(&s.document) || !mgr_view_snapshot(&s.document,&view) || view.state!=1u ||
       !mp_country_source_header_current(&s.document,source) ||
       !mle_selected(&s.document,source,&s.selected))return FALSE;
    memcpy(&s.source,source,sizeof(s.source));
    if(!mls_state(&s.source,&s.state) || s.state.dirty ||
       !mls_binding_sample(&s.document,&s.source,index,&s.binding) ||
       !mls_key_member(&s.state,&s.binding))return FALSE;
    uintptr_t focus[2]={s.binding.button,s.binding.button};
    if(read_surface?!mp_read_surface_ready_extra(&s.document,MP_LIST,focus):
                    !mls_surface(&s.document,s.binding.button))return FALSE;
    s.index=index;s.expected_direction=s.state.active.key==index?(s.state.direction^1u):s.binding.default_direction;
    *out=s;return TRUE;
}
static BOOL mls_snapshot_for(const MapDocument *doc,const MpCountrySource *source,unsigned index,MlsSnapshot *out,BOOL read_surface) {
    if(read_surface){mls_read_failure=MLS_READ_UNCONFIRMED;mgr_view_busy=FALSE;}
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    if(!own_window_foreground() || InterlockedCompareExchange(&navigation_paused,0,0))return FALSE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;MlsSnapshot s={0};BOOL provisional=FALSE,valid=FALSE;
    __try {provisional=mls_snapshot_sample(doc,source,index,&s,read_surface);} __finally {
        if(read_surface) {
            mls_read_failure=mls_read_scope_finish(scope,provisional,doc?doc->layout.proof.context:0u,mgr_view_busy);
            valid=mls_read_failure==MLS_READ_READY;
        } else valid=rds_finish(scope,provisional);
    }
    BOOL environment=own_window_foreground() && !InterlockedCompareExchange(&navigation_paused,0,0) &&
        generation==InterlockedCompareExchange(&pause_generation,0,0);
    if(read_surface && !environment)mls_read_failure=MLS_READ_UNCONFIRMED;
    valid=valid && environment;
    if(valid){s.generation=generation;*out=s;}SecureZeroMemory(&s,sizeof(s));return valid;
}
static BOOL mls_snapshot(const MapDocument *doc,const MpCountrySource *source,unsigned index,MlsSnapshot *out) {
    return mls_snapshot_for(doc,source,index,out,FALSE); /* MLS native-event precondition, not READ admission. */
}
static BOOL mls_read_snapshot(const MapDocument *doc,const MpCountrySource *source,unsigned index,MlsSnapshot *out) {
    return mls_snapshot_for(doc,source,index,out,TRUE); /* Local labels/filter UI only. */
}
static BOOL mls_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,uintptr_t *root,uintptr_t *special) {
    MlsSnapshot fresh={0};MapDocument doc={0};BOOL valid=FALSE;
    if(!r || !r->menu_action || !r->map_action || !r->confirmed || !mls_kind(r->map_kind) ||
       r->map_rules_action || r->map_rules_control || r->map_start_action || r->map_panel_action ||
       r->map_select_action || r->map_read_action || r->map_overview_read || r->map_content_category_action ||
       !r->map_read_serial || r->map_read_serial!=mls_job.serial ||
       r->map_kind!=MLS_KIND_FIRST+mls_job.before.index ||
       r->entry_id!=122u+mls_job.before.index || wcscmp(r->label,mls_labels[mls_job.before.index]) ||
       !mp_country_name_thread_ready(r->generation) || r->generation!=mls_job.generation ||
       !activation_window_ready(r->window,r->thread) || activation_modifiers())return FALSE;
    if(mp_snapshot(&doc) && mle_request_identity(r,&doc) &&
       mls_snapshot(&doc,&mls_job.source,mls_job.before.index,&fresh) &&
       mls_binding_matches(&fresh.binding,&mls_job.before.binding) &&
       !memcmp(&fresh,&mls_job.before,sizeof(fresh)) &&
       gui_roots_match_found(&r->found) && tool_dialogs_empty(&r->found) &&
       mp_country_name_thread_ready(r->generation) && activation_window_ready(r->window,r->thread) && !activation_modifiers()) {
        *button=fresh.binding.button;*context=doc.layout.proof.context;*root=doc.layout.proof.root;
        valid=*button==r->tester.ok_button && read_exact(*context+0xE0u,special,8) && object_name_is(*special,"_tooltip_root_");
    }
    SecureZeroMemory(&fresh,sizeof(fresh));return valid;
}
static BOOL request_mls_action(HMODULE self,const MpCountrySource *source,const MlsSnapshot *expected,ULONG_PTR *serial) {
    ActivationRequest r={0};MlsSnapshot fresh={0};BOOL ok=FALSE;if(serial)*serial=0;
    if(!serial || !expected || !source || expected->index>=MLS_KEY_COUNT || ok_activation_pending() ||
       !mls_snapshot(&expected->document,source,expected->index,&fresh) || memcmp(expected,&fresh,sizeof(fresh)))goto done;
    MlsJob *previous=HeapAlloc(GetProcessHeap(),0,sizeof(*previous));if(!previous)goto done;
    *previous=mls_job;SecureZeroMemory(&mls_job,sizeof(mls_job));
    mls_job.before=fresh;mls_job.source=*source;mls_job.generation=expected->generation;
    mls_job.serial=++mls_serial;if(!mls_job.serial)mls_job.serial=++mls_serial;
    const MapLayout *l=&fresh.document.layout;const NgLobbyProof *p=&l->proof;
    r.menu_action=TRUE;r.map_action=TRUE;r.confirmed=TRUE;r.map_kind=MLS_KIND_FIRST+fresh.index;
    r.map_read_serial=mls_job.serial;r.entry_id=122u+fresh.index;
    r.map_owner=p->owner;r.map_model=p->model;r.map_handler=p->session.handler;
    r.map_layer=p->layer;r.map_root=p->root;r.map_context=p->context;
    r.map_back=l->back;r.map_tab=l->tab;r.map_list=l->list;r.map_game_lobby=fresh.document.vars.model;
    r.tester.ok_button=fresh.binding.button;wcscpy(r.label,mls_labels[fresh.index]);
    if(mls_job.generation==InterlockedCompareExchange(&pause_generation,0,0) &&
       own_window_foreground() && !InterlockedCompareExchange(&navigation_paused,0,0) &&
       discover_gui_dialogs_from_roots(&r.found) && gui_roots_match_found(&r.found) && tool_dialogs_empty(&r.found) &&
       post_activation(self,&r,last_input_tick)) {*serial=mls_job.serial;ok=TRUE;}
    else mls_job=*previous;
    SecureZeroMemory(previous,sizeof(*previous));HeapFree(GetProcessHeap(),0,previous);
done:SecureZeroMemory(&fresh,sizeof(fresh));return ok;
}
static BOOL mls_source_same_set(const MpCountrySource *before,const MpCountrySource *after) {
    if(!before || !after || !before->loaded || !after->loaded || before->count!=after->count ||
       before->count<0 || (unsigned)before->count>MP_COUNTRY_LIMIT)return FALSE;
    MpCountrySourceHeader a={0},b={0};memcpy(&a,before,sizeof(a));memcpy(&b,after,sizeof(b));
    /* A native sort may move/reallocate its vector; its source, typed GUI
     * owner and registry identities must stay exactly the same. */
    a.array=b.array=0;a.allocator=b.allocator=0;a.capacity_metadata=b.capacity_metadata=0;
    if(memcmp(&a,&b,sizeof(a)))return FALSE;
    for(unsigned i=0;i<(unsigned)before->count;++i) {
        unsigned matches=0;
        for(unsigned j=0;j<(unsigned)after->count;++j)
            if(!memcmp(&before->country[i],&after->country[j],sizeof(MpCountryMember)))++matches;
        if(matches!=1u)return FALSE;
    }
    return TRUE;
}
static BOOL mls_selected_same(const MleSelected *before,const MleSelected *after) {
    MleSelected a=*before,b=*after;a.index=b.index=0;return !memcmp(&a,&b,sizeof(a));
}
static BOOL mls_result_sample(ULONG_PTR serial,MpCountrySource *out,MlsState *state,MapDocument *after_document) {
    MapDocument doc={0};MpCountrySourceHeader header={0};MgrView view={0};
    MlsBinding binding={0};MleSelected selected={0};MlsState fresh={0};
    if(!serial || serial!=mls_job.serial || !mp_country_name_thread_ready(mls_job.generation) ||
       !mp_snapshot(&doc) || !mgr_owner_matches(&mls_job.before.document,&doc) ||
       !doc.list_known || !doc.list_visible || !mps_single_player(&doc) ||
       !mgr_view_snapshot(&doc,&view) || view.state!=1u ||
       !mp_country_source_header_read(&doc,&header) || !mls_state(&header,&fresh) || fresh.dirty ||
       fresh.active.key!=mls_job.before.index || fresh.direction!=mls_job.before.expected_direction ||
       !mls_binding_sample(&doc,&header,mls_job.before.index,&binding) ||
       !mls_key_member(&fresh,&binding) ||
       !mls_binding_matches(&binding,&mls_job.before.binding) || !mls_surface(&doc,binding.button) ||
       !mp_country_source_load(&doc,out) || !mls_source_same_set(&mls_job.source,out) ||
       !mle_selected(&doc,out,&selected) || !mls_selected_same(&mls_job.before.selected,&selected))return FALSE;
    *state=fresh;*after_document=doc;return TRUE;
}
static BOOL mls_result_current(ULONG_PTR serial,MpCountrySource *out,MlsState *state,MapDocument *after_document) {
    if(!out || !state || !after_document)return FALSE;
    ZeroMemory(out,sizeof(*out));ZeroMemory(state,sizeof(*state));ZeroMemory(after_document,sizeof(*after_document));
    RdsScope *scope=rds_begin();if(!scope)return FALSE;BOOL provisional=FALSE,valid=FALSE;
    __try {provisional=mls_result_sample(serial,out,state,after_document);} __finally {valid=rds_finish(scope,provisional);}
    valid=valid && mp_country_name_thread_ready(mls_job.generation);
    if(!valid){SecureZeroMemory(out,sizeof(*out));SecureZeroMemory(state,sizeof(*state));SecureZeroMemory(after_document,sizeof(*after_document));}return valid;
}
#endif

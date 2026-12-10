#ifndef EU5ACCESS_MAP_LOBBY_EXTRA_ACTIVATION
#define EU5ACCESS_MAP_LOBBY_EXTRA_ACTIVATION
/* SP only, actual outer button event on the existing HWND transport.
 * Local-player lookup mirrors2C44D70:88; it never calls/locks the model.
 * Runtime20261018 confirms exact typed service/player/content VTs.
 * Scope is pure RPM and ends before dispatch. Extra confirmation branch
 * in DD1CA0 is explicitly refused; no direct Toggle/Ready substitute. */
#define MLE_CONTENT_LIMIT 512u
typedef struct MleMode {
    uintptr_t service,service_vtable,array,player,player_vtable;
    uintptr_t content,content_vtable,content_array;
    int32_t count,local_id;
    uint32_t content_count,content_id[MLE_CONTENT_LIMIT];
    unsigned char flags,game_guard,preparation;
    BOOL observer,expansion;
} MleMode;
typedef struct MleSelected {
    MpCountrySelection tuple;
    MpCountryMember member;
    uintptr_t database,country;
    unsigned index;
    BOOL empty;
} MleSelected;
typedef struct MleSnapshot {
    MapDocument document;
    MpCountrySourceHeader source;
    MleBinding binding;
    MleMode mode;
    MleSelected selected;
    unsigned kind;
    LONG generation;
} MleSnapshot;
typedef struct MleJob {
    MleSnapshot before;
    MpCountrySource source;
    ULONG_PTR serial;
    LONG generation;
} MleJob;
static MleJob mle_job;
static ULONG_PTR mle_serial;
static BOOL mle_mode_sample(const MapDocument *doc,MleMode *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),view=0;MleMode m={0};uint32_t multiplayer=1u;
    unsigned char wait=255;
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!doc || !doc->loaded || doc->vars.type!=375u || !doc->vars.known ||
       !read_exact(base+0x8393A80u,&multiplayer,4) || multiplayer ||
       !read_exact(doc->vars.model+0x9AAu,&wait,1) || wait ||
       !read_exact(doc->vars.model+0x18u,&view,8) || view!=doc->layout.proof.model ||
       !read_exact(base+0x8393A8Cu,&m.preparation,1) || m.preparation ||
       !read_exact(doc->layout.proof.session.idler+0x18u,&m.service,8) || !ld_pointer(m.service) ||
       m.service>UINTPTR_MAX-0x4B4u || !ng_session_typed(m.service,0x62914B0u,&m.service_vtable) ||
       !read_exact(m.service+0x498u,&m.array,8) || !ld_pointer(m.array) ||
       !read_exact(m.service+0x4A4u,&m.count,4) || m.count!=1 ||
       !read_exact(m.service+0x4B0u,&m.local_id,4) || !read_exact(m.array,&m.player,8) ||
       !ld_pointer(m.player) || m.player>UINTPTR_MAX-0x54u ||
       !ng_session_typed(m.player,0x647D790u,&m.player_vtable))return FALSE;
    int32_t id=0;
    if(!read_exact(m.player+0x50u,&id,4) || id!=m.local_id ||
       !read_exact(m.player+0x28u,&m.flags,1) || !read_exact(doc->vars.model+0x9A8u,&m.game_guard,1) ||
       !read_exact(base+0x7601780u,&m.content,8) || !ld_pointer(m.content) || m.content>UINTPTR_MAX-0x98u ||
       !ng_session_typed(m.content,0x6646738u,&m.content_vtable) ||
       !read_exact(m.content+0x88u,&m.content_array,8) ||
       !read_exact(m.content+0x94u,&m.content_count,4) || m.content_count>MLE_CONTENT_LIMIT ||
       (m.content_count && (!ld_pointer(m.content_array) ||
        m.content_array>UINTPTR_MAX-(uintptr_t)m.content_count*4u ||
        !read_exact(m.content_array,m.content_id,(SIZE_T)m.content_count*4u))))return FALSE;
    for(uint32_t i=0;i<m.content_count;++i)if(m.content_id[i]==0x3484u)m.expansion=TRUE;
    m.observer=!!(m.flags&0x20u);*out=m;return TRUE;
}
static BOOL mle_mode_identity(const MleMode *before,const MleMode *after,BOOL allow_observer_change) {
    if(!before || !after)return FALSE;MleMode a=*before,b=*after;
    if(allow_observer_change) {a.flags&=(unsigned char)~0x20u;b.flags&=(unsigned char)~0x20u;a.observer=b.observer=FALSE;}
    return !memcmp(&a,&b,sizeof(a));
}
static BOOL mle_selected(const MapDocument *doc,const MpCountrySource *source,MleSelected *out) {
    MleSelected s={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt=0,resolve=0;
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));s.index=UINT32_MAX;
    if(!doc || !source || !mp_country_source_header_current(doc,source) ||
       !mpcs_selection_read(doc->layout.proof.model,&s.tuple))return FALSE;
    if(!s.tuple.provider && s.tuple.fullref==UINT32_MAX) {s.empty=TRUE;*out=s;return TRUE;}
    if(!ld_pointer(s.tuple.provider) || s.tuple.fullref==UINT32_MAX ||
       !read_exact(s.tuple.provider,&vt,8) || vt!=base+0x65FBB28u ||
       !read_exact(vt+8u,&resolve,8) || resolve!=base+0x38AA340u ||
       !read_exact(base+0x83B3E58u,&s.database,8) || !mpcs_resolve(s.database,s.tuple.fullref,&s.country))return FALSE;
    for(unsigned i=0;i<(unsigned)source->count;++i) {
        if(source->country[i].pointer!=s.country || source->country[i].fullref!=s.tuple.fullref)continue;
        if(s.index!=UINT32_MAX || !mp_country_member_current(doc,source,i))return FALSE;
        s.index=i;s.member=source->country[i];
    }
    if(s.index==UINT32_MAX)return FALSE;
    MpCountrySelectIdentity identity={0};
    if(!mpcs_identity(&s.member,&identity) || identity.provider!=s.tuple.provider ||
       identity.database!=s.database)return FALSE;
    *out=s;return TRUE;
}
static BOOL mle_mode_permits(unsigned kind,const MleMode *mode,const MleSelected *selected) {
    if(!mle_kind(kind) || !mode || !selected || mode->preparation)return FALSE;
    if(kind==MLE_CLEAR)return mode->observer && !selected->empty;
    if(kind==MLE_OBSERVER) {
        /* DD1CA0 has a separate native confirmation when3484 is installed
         * and the current player is not yet observer. No automatic modal. */
        return !mode->game_guard && !(mode->expansion && !mode->observer);
    }
    return TRUE;
}
static BOOL mle_surface(const MapDocument *doc,uintptr_t button) {
    uintptr_t focus[2]={button,button};return mp_surface_ready_extra(doc,MP_BACK,focus);
}
static BOOL mle_snapshot_sample(const MapDocument *expected,const MpCountrySource *source,unsigned kind,MleSnapshot *out) {
    MleSnapshot s={0};MgrView view={0};
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!expected || !mle_kind(kind) || !source || !source->loaded ||
       !mp_snapshot(&s.document) || memcmp(expected,&s.document,sizeof(*expected)) ||
       !mgr_view_snapshot(&s.document,&view) || view.state!=1u ||
       !mle_mode_sample(&s.document,&s.mode) || !mle_selected(&s.document,source,&s.selected) ||
       !mle_mode_permits(kind,&s.mode,&s.selected) ||
       !mle_binding_sample(&s.document,kind,TRUE,&s.binding) ||
       !mle_surface(&s.document,s.binding.event.button))return FALSE;
    memcpy(&s.source,source,sizeof(s.source));s.kind=kind;*out=s;return TRUE;
}
static BOOL mle_snapshot(const MapDocument *doc,const MpCountrySource *source,unsigned kind,MleSnapshot *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    if(InterlockedCompareExchange(&navigation_paused,0,0) || !own_window_foreground())return FALSE;
    RdsScope *scope=rds_begin();
    if(!scope)return FALSE;MleSnapshot sample={0};BOOL provisional=FALSE,valid=FALSE;
    __try {provisional=mle_snapshot_sample(doc,source,kind,&sample);} __finally {valid=rds_finish(scope,provisional);}
    valid=valid && generation==InterlockedCompareExchange(&pause_generation,0,0) &&
        !InterlockedCompareExchange(&navigation_paused,0,0) && own_window_foreground();
    if(valid) {sample.generation=generation;*out=sample;}
    SecureZeroMemory(&sample,sizeof(sample));return valid;
}
static BOOL mle_button_format(const MapDocument *doc,unsigned kind,WCHAR *out,unsigned capacity,BOOL *ready) {
    if(!out || capacity<2u || !ready)return FALSE;out[0]=0;*ready=FALSE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;MleMode mode={0};MleBinding binding={0};
    BOOL provisional=FALSE,valid=FALSE;
    __try {provisional=mle_kind(kind) && mp_document_current(doc) && mle_mode_sample(doc,&mode) &&
        mle_binding_sample(doc,kind,FALSE,&binding);} __finally {valid=rds_finish(scope,provisional);}
    if(!valid) {SecureZeroMemory(&mode,sizeof(mode));return FALSE;}
    const WCHAR *detail=L"Enter dwa razy w ciągu 15 sekund potwierdza zmianę. Nie rozpoczyna kampanii.";
    if(!binding.visible)detail=L"Niedostępny w bieżącym stanie gry.";
    else if(kind==MLE_OBSERVER && (mode.game_guard || (mode.expansion && !mode.observer)))
        detail=L"Zmiana wymaga osobnego potwierdzenia gry. Obsługa tego okna nie jest jeszcze przygotowana; aktywacja wstrzymana.";
    else *ready=TRUE;
    int length=kind==MLE_OBSERVER?swprintf(out,capacity,L"%ls. %ls. %ls",mle_label(kind),mode.observer?L"Włączony":L"Wyłączony",detail):
        swprintf(out,capacity,L"%ls. Przycisk. %ls",mle_label(kind),detail);
    SecureZeroMemory(&mode,sizeof(mode));SecureZeroMemory(&binding,sizeof(binding));
    return length>0 && length<(int)capacity;
}
static BOOL mle_request_identity(const ActivationRequest *r,const MapDocument *doc) {
    const MapLayout *l=&doc->layout;const NgLobbyProof *p=&l->proof;
    return r->map_owner==p->owner && r->map_model==p->model && r->map_handler==p->session.handler &&
        r->map_layer==p->layer && r->map_root==p->root && r->map_context==p->context &&
        r->map_back==l->back && r->map_tab==l->tab && r->map_list==l->list && r->map_game_lobby==doc->vars.model;
}
static BOOL mle_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,uintptr_t *root,uintptr_t *special) {
    MleSnapshot fresh={0};MapDocument current={0};BOOL valid=FALSE;
    if(!r || !r->menu_action || !r->map_action || !r->confirmed || !mle_kind(r->map_kind) ||
       r->map_rules_action || r->map_rules_control || r->map_start_action || r->map_panel_action ||
       r->map_select_action || r->map_read_action || r->map_overview_read || r->map_content_category_action ||
       !r->map_read_serial || r->map_read_serial!=mle_job.serial || r->map_kind!=mle_job.before.kind ||
       r->entry_id!=119u+r->map_kind-MLE_RANDOM || wcscmp(r->label,mle_label(r->map_kind)) ||
       !mp_country_name_thread_ready(r->generation) || r->generation!=mle_job.generation ||
       !activation_window_ready(r->window,r->thread) || activation_modifiers())return FALSE;
    if(mp_snapshot(&current) && mle_request_identity(r,&current) &&
       mle_snapshot(&current,&mle_job.source,r->map_kind,&fresh) &&
       mle_binding_matches(&fresh.binding,&mle_job.before.binding) &&
       !memcmp(&fresh,&mle_job.before,sizeof(fresh)) && gui_roots_match_found(&r->found) && tool_dialogs_empty(&r->found) &&
       mp_country_name_thread_ready(r->generation) && activation_window_ready(r->window,r->thread) && !activation_modifiers()) {
        *button=fresh.binding.event.button;*context=fresh.document.layout.proof.context;*root=fresh.document.layout.proof.root;
        valid=*button==r->tester.ok_button && read_exact(*context+0xE0u,special,8) && object_name_is(*special,"_tooltip_root_");
    }
    SecureZeroMemory(&fresh,sizeof(fresh));return valid;
}
static BOOL request_mle_action(HMODULE self,const MpCountrySource *source,const MleSnapshot *expected,ULONG_PTR *serial) {
    ActivationRequest r={0};MleSnapshot fresh={0};BOOL ok=FALSE;
    if(!serial || !expected || !source || ok_activation_pending() || !own_window_foreground() ||
       !mle_snapshot(&expected->document,source,expected->kind,&fresh) || memcmp(expected,&fresh,sizeof(fresh)))goto done;
    MleJob *previous=HeapAlloc(GetProcessHeap(),0,sizeof(*previous));if(!previous)goto done;
    *previous=mle_job;SecureZeroMemory(&mle_job,sizeof(mle_job));mle_job.before=fresh;mle_job.source=*source;
    mle_job.serial=++mle_serial;if(!mle_job.serial)mle_job.serial=++mle_serial;
    mle_job.generation=expected->generation;
    const MapLayout *l=&fresh.document.layout;const NgLobbyProof *p=&l->proof;
    r.menu_action=TRUE;r.map_action=TRUE;r.confirmed=TRUE;r.map_kind=fresh.kind;
    r.map_read_serial=mle_job.serial;r.entry_id=119u+fresh.kind-MLE_RANDOM;
    r.map_owner=p->owner;r.map_model=p->model;r.map_handler=p->session.handler;
    r.map_layer=p->layer;r.map_root=p->root;r.map_context=p->context;
    r.map_back=l->back;r.map_tab=l->tab;r.map_list=l->list;r.map_game_lobby=fresh.document.vars.model;
    r.tester.ok_button=fresh.binding.event.button;wcscpy(r.label,mle_label(fresh.kind));
    if(mle_job.generation==InterlockedCompareExchange(&pause_generation,0,0) &&
       !InterlockedCompareExchange(&navigation_paused,0,0) && own_window_foreground() &&
       discover_gui_dialogs_from_roots(&r.found) && gui_roots_match_found(&r.found) && tool_dialogs_empty(&r.found) &&
       post_activation(self,&r,last_input_tick)) {*serial=mle_job.serial;ok=TRUE;}
    else mle_job=*previous;
    SecureZeroMemory(previous,sizeof(*previous));HeapFree(GetProcessHeap(),0,previous);
done:SecureZeroMemory(&fresh,sizeof(fresh));return ok;
}
static unsigned mle_result_sample(ULONG_PTR serial) {
    MapDocument doc={0};MleMode mode={0};MleSelected selected={0};MleBinding binding={0};MgrView view={0};
    if(!serial || serial!=mle_job.serial || !own_window_foreground() ||
       mle_job.generation!=InterlockedCompareExchange(&pause_generation,0,0) ||
       !mp_snapshot(&doc) || !mgr_owner_matches(&mle_job.before.document,&doc) ||
       !mgr_view_snapshot(&doc,&view) || view.state!=1u ||
       !mle_mode_sample(&doc,&mode) || !mle_selected(&doc,&mle_job.source,&selected) ||
       !mle_binding_sample(&doc,mle_job.before.kind,FALSE,&binding) ||
       binding.event.button!=mle_job.before.binding.event.button || !mle_surface(&doc,binding.event.button))return 0u;
    unsigned kind=mle_job.before.kind;BOOL changed=FALSE;
    if(kind==MLE_RANDOM)changed=mle_mode_identity(&mle_job.before.mode,&mode,FALSE) && !selected.empty &&
        (selected.tuple.provider!=mle_job.before.selected.tuple.provider || selected.tuple.fullref!=mle_job.before.selected.tuple.fullref);
    else if(kind==MLE_OBSERVER)changed=mle_mode_identity(&mle_job.before.mode,&mode,TRUE) &&
        mode.observer!=mle_job.before.mode.observer && selected.empty;
    else if(kind==MLE_CLEAR)changed=mle_mode_identity(&mle_job.before.mode,&mode,FALSE) && mode.observer && selected.empty &&
        !mle_job.before.selected.empty;
    SecureZeroMemory(&mode,sizeof(mode));SecureZeroMemory(&selected,sizeof(selected));
    return changed?1u:0u;
}
static unsigned mle_result_current(ULONG_PTR serial) {
    RdsScope *scope=rds_begin();if(!scope)return 0u;unsigned state=0u;BOOL valid=FALSE;
    __try {state=mle_result_sample(serial);} __finally {valid=rds_finish(scope,state==1u);}
    return valid?state:0u;
}
#endif

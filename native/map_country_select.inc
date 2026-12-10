#ifndef EU5ACCESS_MAP_COUNTRY_SELECT
#define EU5ACCESS_MAP_COUNTRY_SELECT
/* The registered Country.SetLobbyCountry API, not a fabricated row event.
 * Exact EXE: selection/provider Ghidra20261003 and independent instructions.
 * Country+10 is the complete reference; membership is not playability.
 * The engine's predicate and selection run only on the guarded HWND thread.
 * A sole, logically bound natural row tooltip may be cleared once on HWND.
 * It never authorizes selection: all strict target checks run again after
 * Clear, without retaining/dereferencing its former widget or renewing time.
 * No native keys, cursor warp, Ready or campaign-start method is called.
 */
typedef struct MpCountrySelectIdentity {
    MpCountryMember member;
    uintptr_t locations,storage,provider,provider_vtable,resolve,database,database_vtable,array,fallback;
    uintptr_t world,world_vtable,world_child,validity,provider_function,predicate,select;
    uint32_t database_count;
    int32_t country_kind,country_state;
} MpCountrySelectIdentity;
typedef struct MpCountrySelection {
    uintptr_t provider;
    uint32_t fullref;
} MpCountrySelection;
typedef struct MpCountrySelectJob {
    MapDocument document;
    MpCountrySourceHeader header;
    MpCountryMember member;
    MpCountrySelectIdentity identity;
    MpCountrySelection before;
    MpListPopupPin popup;
    ULONG_PTR serial;
    unsigned index,popup_index;
    LONG generation;
    BOOL clear_prepared,clear_worker_ready,execution_started,clear_attempted;
    BOOL dispatched,confirmed;
} MpCountrySelectJob;
static MpCountrySelectJob mpc_select_job;
static ULONG_PTR mpc_select_serial;

static BOOL mpcs_resolve(uintptr_t database,uint32_t fullref,uintptr_t *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt=0,array=0,country=0,fallback=0;
    uint32_t count=0,reference=UINT32_MAX;uintptr_t primary=0,secondary=0;
    if(!out) return FALSE;
    *out=0;
    if(fullref==UINT32_MAX || !ld_pointer(database) || database>UINTPTR_MAX-0x40u ||
       !read_exact(database,&vt,8) || vt!=base+0x65E5DF8u ||
       !read_exact(database+0x30u,&array,8) || !ld_pointer(array) ||
       !read_exact(database+0x3Cu,&count,4) || !count || count>65536u ||
       (fullref&0xFFFFFFu)>=count || array>UINTPTR_MAX-(uintptr_t)count*16u ||
       !read_exact(array+(uintptr_t)(fullref&0xFFFFFFu)*16u+8u,&country,8) ||
       !ld_pointer(country) || country>UINTPTR_MAX-0x14u || country==base+0x8354508u ||
       !read_exact(base+0x8354508u,&fallback,8) || country==fallback ||
       !read_exact(country,&primary,8) || primary!=base+0x65E5DD0u ||
       !read_exact(country+8u,&secondary,8) || secondary!=base+0x65E7AA8u ||
       !read_exact(country+0x10u,&reference,4) || reference!=fullref) return FALSE;
    *out=country;return TRUE;
}
static BOOL mpcs_identity_sample(const MpCountryMember *member,MpCountrySelectIdentity *out) {
    MpCountrySelectIdentity s={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),resolved=0;
    unsigned char world_flags=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!member || !ld_pointer(member->pointer) || member->pointer>UINTPTR_MAX-0x3230u ||
       member->fullref==UINT32_MAX || member->vtable!=base+0x65E5DD0u ||
       member->secondary!=base+0x65E7AA8u ||
       !read_exact(member->pointer,&s.member.vtable,8) || s.member.vtable!=member->vtable ||
       !read_exact(member->pointer+8u,&s.member.secondary,8) || s.member.secondary!=member->secondary ||
       !read_exact(member->pointer+0x10u,&s.member.fullref,4) || s.member.fullref!=member->fullref ||
       !read_exact(member->vtable+0x10u,&s.provider_function,8) || s.provider_function!=base+0x3828EC0u ||
       !read_exact(member->secondary+8u,&s.validity,8) || s.validity!=base+0x6B3090u ||
       !read_exact(member->pointer+0x3228u,&s.country_kind,4) ||
       !read_exact(member->pointer+0x3220u,&s.country_state,4) ||
       !read_exact(base+0x7601780u,&s.locations,8) || !ld_pointer(s.locations) ||
       s.locations>UINTPTR_MAX-0x110u || !read_exact(s.locations+0x108u,&s.storage,8) ||
       !ld_pointer(s.storage) || s.storage>UINTPTR_MAX-0x21E08u) return FALSE;
    s.member.pointer=member->pointer;
    /* 3828EC0 includes ADD21DF8 after its two MOVs: inline wrapper. */
    s.provider=s.storage+0x21DF8u;
    /* Actual measured inline provider is VT65FBB28. Its virtual8 ignores
     * this and calls7453B0(fullref) using global CountryDB. Do not interpret
     * provider+8 as a wrapper backing pointer: that is a different class. */
    if(!read_exact(s.provider,&s.provider_vtable,8) || s.provider_vtable!=base+0x65FBB28u ||
       !read_exact(s.provider_vtable+8u,&s.resolve,8) || s.resolve!=base+0x38AA340u ||
       !read_exact(base+0x83B3E58u,&s.database,8) ||
       !mpcs_resolve(s.database,member->fullref,&resolved) || resolved!=member->pointer ||
       !read_exact(s.database,&s.database_vtable,8) ||
       !read_exact(s.database+0x30u,&s.array,8) || !read_exact(s.database+0x3Cu,&s.database_count,4) ||
       !read_exact(base+0x8354508u,&s.fallback,8) ||
       !read_exact(base+0x83572E0u,&s.world,8) || !ld_pointer(s.world) || s.world>UINTPTR_MAX-0x20C0u ||
       !read_exact(s.world,&s.world_vtable,8) || s.world_vtable!=base+0x640ED08u ||
       !read_exact(s.world+0x20B8u,&s.world_child,8) || !ld_pointer(s.world_child) ||
       s.world_child>UINTPTR_MAX-0x46u || !read_exact(s.world_child+0x45u,&world_flags,1)) return FALSE;
    /* CMapGraphics and CJominiMapGraphics have PMD{0,-1,0}. The exact
     * primary VT proves that native cast has no pointer adjustment. */
    s.predicate=base+0x3855430u;s.select=base+0x724AF0u;
    if(!ok_game_code(s.validity) || !ok_game_code(s.provider_function) || !ok_game_code(s.resolve) ||
       !ok_game_code(s.predicate) || !ok_game_code(s.select)) return FALSE;
    *out=s;return TRUE;
}
static BOOL mpcs_identity(const MpCountryMember *member,MpCountrySelectIdentity *out) {
    MpCountrySelectIdentity a={0},b={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!mpcs_identity_sample(member,&a) || !mpcs_identity_sample(member,&b) || memcmp(&a,&b,sizeof(a))) return FALSE;
    *out=a;return TRUE;
}
static BOOL mpcs_selection_read(uintptr_t model,MpCountrySelection *out) {
    MpCountrySelection a={0},b={0};
    if(!out || !ld_pointer(model) || model>UINTPTR_MAX-0x74u) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!read_exact(model+0x68u,&a.provider,8) || !read_exact(model+0x70u,&a.fullref,4) ||
       !read_exact(model+0x68u,&b.provider,8) || !read_exact(model+0x70u,&b.fullref,4) ||
       memcmp(&a,&b,sizeof(a))) return FALSE;
    *out=a;return TRUE;
}
static BOOL mpcs_selection_matches(uintptr_t model,const MpCountrySelectIdentity *identity) {
    MpCountrySelection s={0};uintptr_t resolved=0;
    return identity && mpcs_selection_read(model,&s) && s.provider==identity->provider &&
        s.fullref==identity->member.fullref && mpcs_resolve(identity->database,s.fullref,&resolved) &&
        resolved==identity->member.pointer;
}
static BOOL mpcs_before_valid(const MpCountrySelection *before,const MpCountrySelectIdentity *identity) {
    uintptr_t resolved=0;
    return before && identity && ((!before->provider && before->fullref==UINT32_MAX) ||
        (before->provider==identity->provider && mpcs_resolve(identity->database,before->fullref,&resolved)));
}
static unsigned char mpcs_predicate(uintptr_t fn,uintptr_t country) {
#ifdef EU5ACCESS_MAP_COUNTRY_SELECT_SELFTEST
    return mpcs_fixture_predicate(fn,country);
#else
    typedef unsigned char (__fastcall *Predicate)(void *);
    return ((Predicate)fn)((void *)country);
#endif
}
static void mpcs_select(uintptr_t fn,uintptr_t country) {
#ifdef EU5ACCESS_MAP_COUNTRY_SELECT_SELFTEST
    mpcs_fixture_select(fn,country);
#else
    typedef void (__fastcall *Select)(void *);
    ((Select)fn)((void *)country);
#endif
}
static void mpcs_clear_candidates(uintptr_t context) {
#ifdef EU5ACCESS_MAP_COUNTRY_SELECT_SELFTEST
    mpcs_fixture_clear(context);
#else
    typedef void (__fastcall *Clear)(uintptr_t);
    ((Clear)((uintptr_t)GetModuleHandleW(NULL)+0x3136970u))(context);
#endif
}
static BOOL mpcs_request_fresh(const ActivationRequest *r) {
    return r && r->map_action && r->map_select_action && !r->menu_action && !r->map_read_action &&
        !r->map_overview_read && !r->map_content_category_action && !r->map_panel_action &&
        !r->map_start_action && !r->map_rules_action && !r->map_rules_control &&
        r->map_kind==MP_LIST && r->entry_id==108u && r->token && !wcscmp(r->label,L"Wybór kraju") && r->map_read_serial &&
        r->map_read_serial==mpc_select_job.serial && r->generation==mpc_select_job.generation &&
        mp_request_matches(r,&mpc_select_job.document) &&
        GetCurrentThreadId()==r->thread && activation_freshness_reason(r)==0u &&
        mp_country_name_thread_ready(r->generation);
}
static BOOL mpcs_request_source_current(const ActivationRequest *r) {
    return mpcs_request_fresh(r) &&
        mpc_select_job.document.list_known && mpc_select_job.document.list_visible &&
        mpc_header_matches(&mpc_select_job.document,&mpc_select_job.header) &&
        mpc_member_matches(&mpc_select_job.header,mpc_select_job.index,&mpc_select_job.member) &&
        mpcs_request_fresh(r);
}
static BOOL mpcs_request_current(const ActivationRequest *r) {
    return mpcs_request_source_current(r) && mp_surface_ready(&mpc_select_job.document,MP_LIST) &&
        mpcs_request_fresh(r);
}
static BOOL mpcs_target_current(const ActivationRequest *r,MpCountrySelectIdentity *identity,MpCountrySelection *before) {
    return mpcs_request_source_current(r) && mpcs_identity(&mpc_select_job.member,identity) &&
        !memcmp(identity,&mpc_select_job.identity,sizeof(*identity)) &&
        mpcs_selection_read(r->map_model,before) && mpcs_before_valid(before,identity) &&
        !memcmp(before,&mpc_select_job.before,sizeof(*before)) && mpcs_request_fresh(r);
}
static BOOL mpcs_popup_prepare(MpCountrySelectJob *job,const MpCountrySource *source) {
    MpListPopupPin pin={0};unsigned matches=0,index=UINT32_MAX;
    if(!mp_select_prepare_surface_ready(&job->document) || !mp_list_popup_pin(&job->document,&pin) ||
       pin.context!=job->document.layout.proof.context || memcmp(&pin.header,&job->header,sizeof(pin.header)) ||
       !tta_select_clear_worker_ready(pin.context,job->generation))return FALSE;
    /* Physical row identity alone is not logical source membership. */
    for(unsigned i=0;i<(unsigned)source->count;++i)
        if(!memcmp(&source->country[i],&pin.member,sizeof(pin.member))){++matches;index=i;}
    if(matches!=1u || !mpc_member_matches(&pin.header,index,&pin.member) ||
       !mpc_header_matches(&job->document,&pin.header))return FALSE;
    job->popup=pin;job->popup_index=index;job->clear_prepared=job->clear_worker_ready=TRUE;return TRUE;
}
static BOOL mpcs_popup_current(const ActivationRequest *r) {
    MpListPopupPin pin={0};
    return mpc_select_job.clear_prepared && mpc_select_job.clear_worker_ready && !mpc_select_job.clear_attempted &&
        mpcs_request_source_current(r) && mp_select_prepare_surface_ready(&mpc_select_job.document) &&
        mp_list_popup_pin(&mpc_select_job.document,&pin) && !memcmp(&pin,&mpc_select_job.popup,sizeof(pin)) &&
        !memcmp(&pin.header,&mpc_select_job.header,sizeof(pin.header)) &&
        mpc_member_matches(&pin.header,mpc_select_job.popup_index,&pin.member) && mpcs_request_fresh(r);
}
static int mpc_checked_select(const ActivationRequest *r) {
    MpCountrySelectIdentity current={0};MpCountrySelection before={0};
    if(!mpcs_request_fresh(r) || mpc_select_job.execution_started)return ACT_STATE_REJECTED;
    mpc_select_job.execution_started=TRUE; /* One callback attempt, including refusal after Clear. */
    int result=ACT_STATE_REJECTED;
    __try {
        if(!mpcs_target_current(r,&current,&before))return ACT_STATE_REJECTED;
        if(!mp_surface_ready(&mpc_select_job.document,MP_LIST)) {
            if(!tta_select_clear_hwnd_ready(r) || !mpcs_popup_current(r) || !mpcs_target_current(r,&current,&before) ||
               !tta_select_clear_hwnd_ready(r) || !mpcs_request_fresh(r))return ACT_STATE_REJECTED;
            mpc_select_job.clear_attempted=TRUE;
            __try {mpcs_clear_candidates(r->map_context);}
            __except(EXCEPTION_EXECUTE_HANDLER) {
                /* A partially completed whole-stack Clear poisons tooltip
                 * native work as well as ordinary activation. Other target
                 * predicate/selection faults retain their existing policy. */
                tta_select_clear_faulted();InterlockedExchange(&activation_disabled,1);return ACT_FAULT;
            }
            /* The old popup may have been destroyed. Only fresh strict state
             * and the target model are used from here; never retry Clear. */
        }
        if(!mpcs_request_current(r) || !mpcs_target_current(r,&current,&before))return ACT_STATE_REJECTED;
        /* Membership does not replace the engine's native playability test. */
        if((current.country_kind!=2 && current.country_kind!=3) || current.country_state==1)return ACT_DISABLED;
        if(!mpcs_predicate(current.validity,current.member.pointer+8u) ||
           !mpcs_predicate(current.predicate,current.member.pointer)) return ACT_DISABLED;
        MpCountrySelectIdentity repeat={0};
        if(!mpcs_request_current(r) || !mpcs_target_current(r,&repeat,&before) ||
           memcmp(&current,&repeat,sizeof(current)) || !mpcs_request_fresh(r))return ACT_STATE_REJECTED;
        /* Set before calling: any exception or missing ACK is a dispatched
         * attempt, never grounds for an automatic retry. */
        mpc_select_job.dispatched=TRUE;
        mpcs_select(current.select,current.member.pointer);
        result=ACT_MAP_SELECTION_UNCONFIRMED;
        NgSessionIdentity session={0};
        if(mpcs_request_fresh(r) &&
           ng_session_identity(&session) && !memcmp(&session,&mpc_select_job.document.layout.proof.session,sizeof(session)) &&
           mpcs_identity(&mpc_select_job.member,&repeat) && !memcmp(&current,&repeat,sizeof(current)) &&
           mpcs_selection_matches(r->map_model,&current) && mpcs_request_fresh(r)) {
            mpc_select_job.confirmed=TRUE;result=ACT_MAP_SELECTED;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {InterlockedExchange(&activation_disabled,1);result=ACT_FAULT;}
    return result;
}
static BOOL request_mpc_select(HMODULE self,const MapDocument *doc,const MpCountrySource *source,
                               unsigned index,ULONG_PTR *serial) {
    MpCountrySelectJob job={0};ActivationRequest r={0};DWORD key_tick=last_input_tick;
    if(!serial || !doc || !doc->loaded || !doc->list_known || !doc->list_visible ||
       !source || !source->loaded || source->count<0 || (unsigned)source->count>MP_COUNTRY_LIMIT ||
       index>=(unsigned)source->count || ok_activation_pending() || GetTickCount()-key_tick>=300u)return FALSE;
    job.document=*doc;memcpy(&job.header,source,sizeof(job.header));job.member=source->country[index];job.index=index;
    job.generation=InterlockedCompareExchange(&pause_generation,0,0);
    if((!mp_surface_ready(doc,MP_LIST) && !mpcs_popup_prepare(&job,source)) ||
       !mp_country_member_current(doc,source,index) ||
       !mpcs_identity(&source->country[index],&job.identity) ||
       !mpcs_selection_read(doc->layout.proof.model,&job.before) || !mpcs_before_valid(&job.before,&job.identity)) return FALSE;
    if(job.generation!=InterlockedCompareExchange(&pause_generation,0,0) ||
       InterlockedCompareExchange(&navigation_paused,0,0) || GetTickCount()-key_tick>=300u)return FALSE;
    job.serial=++mpc_select_serial;if(!job.serial) job.serial=++mpc_select_serial;
    const NgLobbyProof *p=&doc->layout.proof;
    r.map_action=TRUE;r.map_select_action=TRUE;r.map_kind=MP_LIST;r.map_read_serial=job.serial;r.entry_id=108u;
    r.map_owner=p->owner;r.map_model=p->model;r.map_handler=p->session.handler;
    r.map_layer=p->layer;r.map_root=p->root;r.map_context=p->context;
    r.map_back=doc->layout.back;r.map_tab=doc->layout.tab;r.map_list=doc->layout.list;r.map_game_lobby=doc->vars.model;
    wcscpy(r.label,L"Wybór kraju");
    MpCountrySelectJob previous=mpc_select_job;mpc_select_job=job;
    if(!post_activation(self,&r,key_tick)) {mpc_select_job=previous;return FALSE;}
    *serial=job.serial;return TRUE;
}
static BOOL mpc_select_result_current(const MapDocument *doc,ULONG_PTR serial) {
    MpCountrySelectIdentity current={0};
    return doc && doc->loaded && serial==mpc_select_job.serial && mpc_select_job.dispatched &&
        mpc_select_job.confirmed && doc->layout.proof.model==mpc_select_job.document.layout.proof.model &&
        doc->vars.model==mpc_select_job.document.vars.model &&
        !memcmp(&doc->layout.proof.session,&mpc_select_job.document.layout.proof.session,sizeof(NgSessionIdentity)) &&
        mpcs_identity(&mpc_select_job.member,&current) && !memcmp(&current,&mpc_select_job.identity,sizeof(current)) &&
        mpcs_selection_matches(doc->layout.proof.model,&current);
}
#endif

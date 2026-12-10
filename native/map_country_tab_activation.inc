#ifndef EU5ACCESS_MAP_COUNTRY_TAB_ACTIVATION
#define EU5ACCESS_MAP_COUNTRY_TAB_ACTIVATION
/* Resident value mailbox; never holds a worker heap pointer. Full native
 * button event is dispatched by menu_checked_call on the guarded HWND.
 * Getters are the exact boolAL methods proved in Ghidra20261004. */
typedef struct MpCountryTabJob {
    MapDocument document;
    MpCountrySource source;
    MpCountryPanelLayout layout;
    MpCountryTabBinding binding;
    ULONG_PTR serial;
    unsigned tab;
} MpCountryTabJob;
static MpCountryTabJob mpt_job;
static ULONG_PTR mpt_serial;
static unsigned mpt_native_value(unsigned tab) {
    static const unsigned value[5]={0u,3u,4u,1u,2u};
    return tab<5u?value[tab]:UINT32_MAX;
}
static BOOL mpt_native_current(const ActivationRequest *r,const MpCountryPanelLayout *layout) {
    static const unsigned getter[5]={0x6B06C0u,0xDD09A0u,0xDD09C0u,0xDD0980u,0xDD0990u};
    if(!r || !layout || !layout->loaded || layout->selected_tab>=5u ||
       !mp_country_name_thread_ready(r->generation) || activation_modifiers() ||
       !activation_window_ready(r->window,r->thread)) return FALSE;
#ifndef EU5ACCESS_READONLY_RESEARCH
#ifndef EU5ACCESS_MAP_COUNTRY_TAB_ACTIVATION_SELFTEST
    typedef unsigned char (__fastcall *Predicate)(void *);
#endif
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);unsigned selected=0u;
    __try {
        for(unsigned i=0;i<5u;++i) {
            uintptr_t fn=base+getter[i];
            if(!ok_game_code(fn)) return FALSE;
#ifdef EU5ACCESS_MAP_COUNTRY_TAB_ACTIVATION_SELFTEST
            unsigned char value=mpt_fixture_predicate(fn,r->map_game_lobby);
#else
            unsigned char value=((Predicate)fn)((void *)r->map_game_lobby);
#endif
            if(value>1u || (value!=0)!=(i==layout->selected_tab)) return FALSE;
            selected+=value!=0;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {InterlockedExchange(&activation_disabled,1);return FALSE;}
    return selected==1u && mp_country_name_thread_ready(r->generation) &&
        activation_window_ready(r->window,r->thread) && !activation_modifiers();
#else
    (void)getter;return FALSE;
#endif
}
static BOOL mpt_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    MapDocument doc={0};MpCountryPanelLayout current={0};MpCountryTabBinding binding={0};
    if(!r || !r->map_action || !r->map_panel_action || !r->menu_action ||
       r->map_select_action || r->map_read_action || r->map_read_serial!=mpt_job.serial ||
       mpt_job.tab>=5u || wcscmp(r->label,L"Zakładka informacji kraju") ||
       !mp_snapshot(&doc) || !mp_request_matches(r,&doc) ||
       memcmp(&doc,&mpt_job.document,sizeof(doc)) || !mp_surface_ready(&doc,MP_BACK) ||
       !mpp_panel_layout(&doc,&mpt_job.source,&current) ||
       memcmp(&current,&mpt_job.layout,sizeof(current)) ||
       !mpt_button_binding_sample(&doc,current.tab[mpt_job.tab].widget,mpt_job.tab,&binding) ||
       !mpt_binding_matches(&binding,&mpt_job.binding) || !mpt_native_current(r,&current) ||
       !gui_roots_match_found(&r->found) || !tool_dialogs_empty(&r->found)) return FALSE;
    *button=current.tab[mpt_job.tab].widget;*context=doc.layout.proof.context;*root=doc.layout.proof.root;
    return *button==r->tester.ok_button && read_exact(*context+0xE0u,special,8) &&
        object_name_is(*special,"_tooltip_root_");
}
static BOOL request_mpt_action(HMODULE self,const MapDocument *doc,const MpCountrySource *source,
                               const MpCountryPanelLayout *layout,unsigned tab,ULONG_PTR *serial) {
    ActivationRequest r={0};MpCountryPanelLayout current={0};MpCountryTabBinding binding={0};
    if(!serial || tab>=5u || !source || !layout || ok_activation_pending() ||
       !mp_surface_ready(doc,MP_BACK) || !mpp_panel_layout(doc,source,&current) ||
       memcmp(layout,&current,sizeof(current)) ||
       !mpt_button_binding_sample(doc,current.tab[tab].widget,tab,&binding) ||
       !mpt_button_binding(doc,current.tab[tab].widget,tab)) return FALSE;
    SecureZeroMemory(&mpt_job,sizeof(mpt_job));mpt_job.document=*doc;mpt_job.source=*source;
    mpt_job.layout=current;mpt_job.binding=binding;mpt_job.tab=tab;
    mpt_job.serial=++mpt_serial;if(!mpt_job.serial)mpt_job.serial=++mpt_serial;
    const NgLobbyProof *p=&doc->layout.proof;
    r.menu_action=TRUE;r.map_action=TRUE;r.map_panel_action=TRUE;r.map_kind=MP_LIST;
    r.map_read_serial=mpt_job.serial;r.entry_id=109u+tab;
    r.map_owner=p->owner;r.map_model=p->model;r.map_handler=p->session.handler;
    r.map_layer=p->layer;r.map_root=p->root;r.map_context=p->context;
    r.map_back=doc->layout.back;r.map_tab=doc->layout.tab;r.map_list=doc->layout.list;r.map_game_lobby=doc->vars.model;
    r.tester.ok_button=current.tab[tab].widget;wcscpy(r.label,L"Zakładka informacji kraju");
    if(!discover_gui_dialogs_from_roots(&r.found) || !gui_roots_match_found(&r.found) ||
       !tool_dialogs_empty(&r.found) || !post_activation(self,&r,last_input_tick)) return FALSE;
    *serial=mpt_job.serial;return TRUE;
}
static BOOL mpt_result_current(const MapDocument *doc,const MpCountrySource *source,ULONG_PTR serial) {
    MpCountryPanelLayout current={0};
    return doc && serial==mpt_job.serial && mp_country_source_header_current(doc,source) &&
        mp_country_source_header_current(doc,&mpt_job.source) &&
        !memcmp(&doc->layout.proof.session,&mpt_job.document.layout.proof.session,sizeof(NgSessionIdentity)) &&
        doc->layout.proof.owner==mpt_job.document.layout.proof.owner && doc->vars.model==mpt_job.document.vars.model &&
        mpp_panel_layout(doc,source,&current) && current.country==mpt_job.layout.country &&
        current.provider==mpt_job.layout.provider && current.fullref==mpt_job.layout.fullref &&
        current.native_page==mpt_native_value(mpt_job.tab) && current.selected_tab==mpt_job.tab;
}
#endif

#ifndef EU5ACCESS_MAP_OVERVIEW_ACTIVATION
#define EU5ACCESS_MAP_OVERVIEW_ACTIVATION
/* One resident, read-only mailbox. The worker never invokes a formatter and
 * the HWND hook never holds a pointer to a worker-owned panel or catalogue.
 * A failed name remains an unreadable entry; identity/locale failures reject
 * the batch. Only the completed transport publishes its output. */
#define MCO_READ_LIMIT 4u
typedef struct McoReadJob {
    MapDocument document;
    MpCountrySource source;
    MpCountryPanelDocument panel;
    McoCatalogue catalogue;
    MpCountryLocaleIdentity locale;
    WCHAR name[MCO_CATEGORY_LIMIT][256];
    ULONG_PTR serial;
    unsigned first,count,completed;
    BOOL ready;
} McoReadJob;
static McoReadJob mco_job;
static ULONG_PTR mco_serial;
/* Wyjątek modyfikatorów dotyczy tylko własnego, rezydentnego odczytu nazw.
 * Ten predykat sprawdza wyłącznie kopie i metadane mailboxu. Nie odczytuje
 * gry ani nie zastępuje świeżych bramek HWND/source/model/locale aktora. */
static BOOL mco_read_only_request(const ActivationRequest *r) {
    return r && r->map_action && r->map_overview_read && r->entry_id==114u && r->map_kind==MP_LIST &&
        !r->menu_action && !r->credits_back && !r->achievements_action && !r->create_action &&
        !r->login_action && !r->profile_action && !r->settings_action && !r->load_game_action &&
        !r->new_game_action && !r->recommended_action && !r->map_read_action &&
        !r->map_content_category_action && !r->map_select_action && !r->map_panel_action &&
        !r->map_start_action && !r->map_rules_action && !r->map_rules_control && !r->settings_input_action && !r->legal_action && !r->am_action &&
        r->map_read_serial && r->map_read_serial==mco_job.serial &&
        mco_job.document.loaded && mco_job.document.count==MP_ITEM_COUNT &&
        mco_job.panel.loaded && mco_job.source.loaded && mco_job.source.count>0 &&
        (unsigned)mco_job.source.count<=MP_COUNTRY_LIMIT && mco_job.catalogue.loaded &&
        mco_job.catalogue.count && mco_job.catalogue.count<=MCO_CATEGORY_LIMIT &&
        mco_job.count && mco_job.count<=MCO_READ_LIMIT && mco_job.first<mco_job.catalogue.count &&
        mco_job.count<=mco_job.catalogue.count-mco_job.first && mp_request_matches(r,&mco_job.document);
}
/* Pierwsza odmowa admission, bez tekstów kategorii i bez ponowienia. */
enum {MCO_ADMIT_ARGUMENT=1,MCO_ADMIT_INDEX,MCO_ADMIT_PENDING,MCO_ADMIT_LOCALE,
      MCO_ADMIT_SURFACE,MCO_ADMIT_ENTRY,MCO_ADMIT_POST};
static BOOL mco_admission_failed(unsigned stage,unsigned first,unsigned count,ULONG_PTR serial,DWORD begin) {
    WCHAR event[192]={0};
    int n=swprintf(event,192u,L"map_overview_admission stage=%u first=%u count=%u serial=%llu elapsed_ms=%lu",
        stage,first,count,(unsigned long long)serial,(unsigned long)(GetTickCount()-begin));
    if(n>0 && n<192) activation_log(event,NULL,NULL,(int)stage);
    return FALSE;
}
enum {MCO_READ_HEADER=1,MCO_READ_REQUEST,MCO_READ_SURFACE,MCO_READ_LOCALE_START,
      MCO_READ_THREAD_BEFORE,MCO_READ_MODIFIERS_BEFORE,MCO_READ_WINDOW_BEFORE,MCO_READ_LOCALE_BEFORE,
      MCO_READ_ENTRY_BEFORE,MCO_READ_NAME_FAULT,MCO_READ_ENTRY_AFTER,MCO_READ_LOCALE_AFTER,
      MCO_READ_THREAD_AFTER,MCO_READ_MODIFIERS_AFTER,MCO_READ_WINDOW_AFTER,
      MCO_READ_COMPLETED,MCO_READ_LOCALE_FINISH,MCO_READ_SOURCE_FINISH,MCO_READ_LOCALE_FINAL,
      MCO_READ_SURFACE_FINAL,MCO_READ_THREAD_FINAL,MCO_READ_WINDOW_FINAL};
/* Etapy6/14 zachowują historyczne numery diagnostyczne. Modyfikatory nie
 * zatrzymują powyższego odczytu; nadal zatrzymują pozostałe akcje. */
static int mco_read_failed(unsigned stage,unsigned index,DWORD begin,int result) {
    WCHAR event[224]={0};
    int n=swprintf(event,224u,L"map_overview_read_rejected stage=%u index=%u serial=%llu first=%u count=%u completed=%u elapsed_ms=%lu",
        stage,index,(unsigned long long)mco_job.serial,mco_job.first,mco_job.count,mco_job.completed,
        (unsigned long)(GetTickCount()-begin));
    if(n>0 && n<224) activation_log(event,NULL,NULL,result);
    return result;
}
static int mco_checked_read(const ActivationRequest *r) {
    mco_job.ready=FALSE; /* Includes request/identity refusals before any getter. */
    DWORD admitted=GetTickCount();
    if(!mco_read_only_request(r))
        return mco_read_failed(MCO_READ_HEADER,mco_job.first,admitted,ACT_STATE_REJECTED);
    if(!mp_request_matches(r,&mco_job.document)) return mco_read_failed(MCO_READ_REQUEST,mco_job.first,admitted,ACT_STATE_REJECTED);
    if(!mp_read_surface_ready(&mco_job.document,MP_BACK)) return mco_read_failed(MCO_READ_SURFACE,mco_job.first,admitted,ACT_STATE_REJECTED);
    if(!mpc_locale_hwnd_current(&mco_job.locale)) return mco_read_failed(MCO_READ_LOCALE_START,mco_job.first,admitted,ACT_STATE_REJECTED);
    mco_job.ready=FALSE;mco_job.completed=0;
    DWORD begin=GetTickCount();
    for(unsigned i=0;i<mco_job.count;++i) {
        unsigned index=mco_job.first+i;
        if(!mp_country_name_thread_ready(r->generation)) return mco_read_failed(MCO_READ_THREAD_BEFORE,index,begin,ACT_STATE_REJECTED);
        if(!activation_window_ready(r->window,r->thread)) return mco_read_failed(MCO_READ_WINDOW_BEFORE,index,begin,ACT_STATE_REJECTED);
        if(!mpc_locale_hwnd_current(&mco_job.locale)) return mco_read_failed(MCO_READ_LOCALE_BEFORE,index,begin,ACT_STATE_REJECTED);
        if(!mco_entry_current(&mco_job.document,&mco_job.source,&mco_job.panel,&mco_job.catalogue,index))
            return mco_read_failed(MCO_READ_ENTRY_BEFORE,index,begin,ACT_STATE_REJECTED);
        if(!mco_name_hwnd(&mco_job.document,&mco_job.source,&mco_job.panel,
                          &mco_job.catalogue,index,r->generation,mco_job.name[index])) {
            mco_job.name[index][0]=0;
            if(InterlockedCompareExchange(&activation_disabled,0,0)) return mco_read_failed(MCO_READ_NAME_FAULT,index,begin,ACT_FAULT);
        }
        if(!mco_entry_current(&mco_job.document,&mco_job.source,&mco_job.panel,&mco_job.catalogue,index))
            return mco_read_failed(MCO_READ_ENTRY_AFTER,index,begin,ACT_STATE_REJECTED);
        if(!mpc_locale_hwnd_current(&mco_job.locale)) return mco_read_failed(MCO_READ_LOCALE_AFTER,index,begin,ACT_STATE_REJECTED);
        if(!mp_country_name_thread_ready(r->generation)) return mco_read_failed(MCO_READ_THREAD_AFTER,index,begin,ACT_STATE_REJECTED);
        if(!activation_window_ready(r->window,r->thread)) return mco_read_failed(MCO_READ_WINDOW_AFTER,index,begin,ACT_STATE_REJECTED);
        ++mco_job.completed;
        if(GetTickCount()-begin>=25u) break;
    }
    if(!mco_job.completed) return mco_read_failed(MCO_READ_COMPLETED,mco_job.first,begin,ACT_STATE_REJECTED);
    if(!mpc_locale_hwnd_current(&mco_job.locale)) return mco_read_failed(MCO_READ_LOCALE_FINISH,mco_job.first,begin,ACT_STATE_REJECTED);
    if(!mp_read_surface_ready(&mco_job.document,MP_BACK)) return mco_read_failed(MCO_READ_SURFACE_FINAL,mco_job.first,begin,ACT_STATE_REJECTED);
    if(!mp_country_source_header_current(&mco_job.document,&mco_job.source)) return mco_read_failed(MCO_READ_SOURCE_FINISH,mco_job.first,begin,ACT_STATE_REJECTED);
    if(!mpc_locale_hwnd_current(&mco_job.locale)) return mco_read_failed(MCO_READ_LOCALE_FINAL,mco_job.first,begin,ACT_STATE_REJECTED);
    if(!mp_country_name_thread_ready(r->generation)) return mco_read_failed(MCO_READ_THREAD_FINAL,mco_job.first,begin,ACT_STATE_REJECTED);
    if(!activation_window_ready(r->window,r->thread)) return mco_read_failed(MCO_READ_WINDOW_FINAL,mco_job.first,begin,ACT_STATE_REJECTED);
    mco_job.ready=TRUE;return ACT_MAP_OVERVIEW_READ;
}
static BOOL request_mco_read(HMODULE self,const MapDocument *doc,const MpCountrySource *source,
                             const MpCountryPanelDocument *panel,const McoCatalogue *catalogue,
                             const MpCountryLocaleIdentity *locale,unsigned first,ULONG_PTR *serial) {
    DWORD begin=GetTickCount();
    if(!doc || !source || !panel || !catalogue || !catalogue->loaded || !locale || !serial)
        return mco_admission_failed(MCO_ADMIT_ARGUMENT,first,0u,0,begin);
    unsigned total=catalogue->count;
    if(first>=catalogue->count) return mco_admission_failed(MCO_ADMIT_INDEX,first,total,0,begin);
    if(ok_activation_pending()) return mco_admission_failed(MCO_ADMIT_PENDING,first,total,0,begin);
    if(!mpc_locale_current(locale)) return mco_admission_failed(MCO_ADMIT_LOCALE,first,total,0,begin);
    if(!mp_read_surface_ready(doc,MP_BACK)) return mco_admission_failed(MCO_ADMIT_SURFACE,first,total,0,begin);
    if(!mco_entry_current(doc,source,panel,catalogue,first)) return mco_admission_failed(MCO_ADMIT_ENTRY,first,total,0,begin);
    SecureZeroMemory(&mco_job,sizeof(mco_job));mco_job.document=*doc;mco_job.source=*source;
    mco_job.panel=*panel;mco_job.catalogue=*catalogue;mco_job.locale=*locale;mco_job.first=first;
    mco_job.count=catalogue->count-first;if(mco_job.count>MCO_READ_LIMIT) mco_job.count=MCO_READ_LIMIT;
    mco_job.serial=++mco_serial;if(!mco_job.serial)mco_job.serial=++mco_serial;
    ActivationRequest r={0};const NgLobbyProof *p=&doc->layout.proof;
    r.map_action=TRUE;r.map_overview_read=TRUE;r.map_kind=MP_LIST;r.map_read_serial=mco_job.serial;r.entry_id=114u;
    r.map_owner=p->owner;r.map_model=p->model;r.map_handler=p->session.handler;
    r.map_layer=p->layer;r.map_root=p->root;r.map_context=p->context;
    r.map_back=doc->layout.back;r.map_tab=doc->layout.tab;r.map_list=doc->layout.list;r.map_game_lobby=doc->vars.model;
    wcscpy(r.label,L"Podpisy liczników Podsumowania");
    if(!post_activation(self,&r,GetTickCount())) return mco_admission_failed(MCO_ADMIT_POST,first,total,mco_job.serial,begin);
    *serial=mco_job.serial;return TRUE;
}
#endif

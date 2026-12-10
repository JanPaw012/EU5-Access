#ifndef EU5ACCESS_MAP_LOBBY_SORT_REFRESH
#define EU5ACCESS_MAP_LOBBY_SORT_REFRESH
/* Adopt only the fully checked native order. No local comparator or name
 * permutation: every caption is invalidated, then names remain lazy. */
static BOOL mls_refresh_sample(MlsUi *sort,MpCountryUi *countries,MpCountryLocaleIdentity *locale) {
    MapDocument doc={0};MlsState state={0};MlsBinding binding={0};MleSelected selected={0};
    const MpCountrySource *source=sort->result_source;
    if(!countries->flat || countries->tree_mode || mpc_ui_owned(countries) || countries->naming ||
       countries->selecting || !countries->flat->source || !countries->flat->name || !source || !source->loaded ||
       source->count<0 || (unsigned)source->count>MP_COUNTRY_LIMIT ||
       !mp_snapshot(&doc) || !mgr_owner_matches(&sort->view->document,&doc) ||
       !mp_country_source_header_current(&doc,source) || !mls_state((const MpCountrySourceHeader *)source,&state) ||
       memcmp(&sort->view->state,&state,sizeof(state)) || state.dirty ||
       !mls_binding_sample(&doc,(const MpCountrySourceHeader *)source,sort->index,&binding) ||
       !mls_key_member(&state,&binding) ||
       !mls_binding_matches(&binding,&sort->view->binding) || !mls_surface(&doc,binding.button) ||
       !mle_selected(&doc,source,&selected) || !mls_selected_same(&sort->view->selected,&selected) ||
       !mpc_locale_read(locale))return FALSE;
    for(unsigned i=0;i<(unsigned)source->count;++i)
        if(!mp_country_member_current(&doc,source,i))return FALSE;
    return mp_country_source_header_current(&doc,source) && mpc_locale_current(locale);
}
static BOOL mls_refresh_deadline(const MlsUi *sort) {
    return sort && (LONG)(GetTickCount()-sort->deadline)<0 && mls_ui_environment() &&
        sort->generation==InterlockedCompareExchange(&pause_generation,0,0);
}
static BOOL mls_refresh_prove(MlsUi *sort,MpCountryUi *countries,MpCountryLocaleIdentity *locale) {
    if(!mls_refresh_deadline(sort))return FALSE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;BOOL provisional=FALSE,valid=FALSE;
    __try {provisional=mls_refresh_sample(sort,countries,locale);} __finally {valid=rds_finish(scope,provisional);}
    return valid && mls_refresh_deadline(sort);
}
static BOOL mls_ui_refresh(MlsUi *sort,MpCountryUi *countries,Speech *speech) {
    if(!sort || !countries || !sort->view || !sort->result_source || !sort->changed ||
       (LONG)(GetTickCount()-sort->deadline)>=0 || !mls_ui_environment() ||
       sort->generation!=InterlockedCompareExchange(&pause_generation,0,0))return FALSE;
    MpCountryLocaleIdentity locale={0};
    if(!mls_refresh_prove(sort,countries,&locale))return FALSE;
    MpCountryFilter *filter=countries->filter;
    if(filter && filter->selected) {
        MapDocument doc={0};
        /* Rebase owns bounded independent scopes, never nested in our reader.
         * It keeps the exact criterion and native order, or refuses the whole
         * adoption. Its wall limit is the original sort ACK deadline. */
        if(!mp_snapshot(&doc) || !mgr_owner_matches(&sort->view->document,&doc) ||
           !mpfilter_rebase(filter,&doc,sort->result_source,sort->deadline) ||
           !mls_refresh_deadline(sort) || !mls_refresh_prove(sort,countries,&locale))return FALSE;
    } else if(filter && !mpfilter_clear(filter))return FALSE; /* ALL never reads geography. */
    unsigned position=UINT32_MAX,visible=mpfilter_view_count(filter,sort->result_source);
    if(visible && !mpfilter_source_index(filter,sort->result_source,0u,&position))return FALSE;
    for(unsigned i=0;i<(unsigned)sort->result_source->count;++i) {
        unsigned ordinal=0;
        if(sort->result_source->country[i].fullref==sort->return_reference &&
           mpfilter_ordinal(filter,sort->result_source,i,&ordinal)){position=i;break;}
    }
    if(!mls_refresh_deadline(sort))return FALSE;
    MpCountryFlat *flat=countries->flat;*flat->source=*sort->result_source;
    SecureZeroMemory(flat->name,sizeof(*flat->name)*MP_COUNTRY_LIMIT);
    flat->locale=locale;flat->count=(unsigned)flat->source->count;flat->serial=0;
    flat->request_first=flat->request_count=0;flat->loaded=TRUE;flat->pending=FALSE;
    countries->source=flat->source;countries->loaded=flat->count;
    countries->flat_position=position;countries->flat_target=position;
    countries->flat_intent=countries->flat_initial=FALSE;
    countries->name_error=countries->failed=countries->announced=FALSE;
    countries->validating=countries->validation_finish=FALSE;countries->validation_passes=0;
    countries->selection_result=0;countries->open=TRUE;
    sort->return_position=position;
    /* The final scope proved state, binding, selected tuple,
     * every indexed member and locale. No fallible late read after commit. */
    sort->readable=TRUE;
    WCHAR text[MAX_TESTER_SPEECH]={0};int length=swprintf(text,MAX_TESTER_SPEECH,
        L"Potwierdzono sortowanie. %ls, %ls. Escape wraca do zachowanej pozycji listy krajów.",
        mls_labels[sort->index],sort->view->state.direction?L"malejąco":L"rosnąco");
    sort->announced=length>0 && length<(int)MAX_TESTER_SPEECH && ca_say(speech,text);
    SecureZeroMemory(text,sizeof(text));return TRUE;
}
#endif

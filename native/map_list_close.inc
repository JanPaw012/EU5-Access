#ifndef EU5ACCESS_MAP_LIST_CLOSE
#define EU5ACCESS_MAP_LIST_CLOSE
/* A conscious exit from the accessibility List may request this separately
 * pinned CLOSE of the already visible native List. It uses the exact full
 * HideGameRules/HideModsView/Vars.SetOrToggle button event, never a model
 * setter, tooltip Clear, synthetic input or a second country selection.
 * A known row tooltip is only a preparation precondition for NativePick.
 * The controller owns ACT_MENU_DISPATCHED and the bounded ACK wait; this
 * module proves fresh closed state, never success from dispatch alone. */
typedef struct MpListCloseJob {
    MapDocument document;
    MpButtonBinding binding;
    MpCountrySourceHeader header;
    MpCountrySelection selection;
    uintptr_t country;
    ULONG_PTR serial;
    LONG generation;
} MpListCloseJob;
static MpListCloseJob mpl_close_job;
static ULONG_PTR mpl_close_serial;
static unsigned mpl_close_failure_stage;

static BOOL mpl_close_identity_same(const MapDocument *before,const MapDocument *after) {
    return before && after && before->loaded && after->loaded &&
        before->count==MP_ITEM_COUNT && after->count==MP_ITEM_COUNT &&
        !memcmp(&before->layout.proof,&after->layout.proof,sizeof(before->layout.proof)) &&
        before->vars.model==after->vars.model && before->vars.type==after->vars.type &&
        before->vars.record==after->vars.record &&
        before->layout.list && before->layout.list==after->layout.list &&
        before->layout.list_container && before->layout.list_container==after->layout.list_container &&
        before->layout.back==after->layout.back && before->layout.back_outer==after->layout.back_outer &&
        before->layout.tab==after->layout.tab && before->layout.tab_outer==after->layout.tab_outer &&
        before->layout.tab_caption==after->layout.tab_caption;
}
static BOOL mpl_close_open_state(const MapDocument *doc) {
    return doc && doc->loaded && doc->count==MP_ITEM_COUNT && doc->list_known && doc->list_visible &&
        doc->vars.known && doc->vars.selected && doc->vars.model &&
        doc->layout.list && doc->layout.list_container;
}
static BOOL mpl_close_closed_state(const MapDocument *doc) {
    return doc && doc->loaded && doc->count==MP_ITEM_COUNT && doc->list_known && !doc->list_visible &&
        doc->vars.known && !doc->vars.selected && doc->vars.model &&
        doc->layout.list && doc->layout.list_container;
}
static BOOL mpl_close_environment(LONG generation) {
    return own_window_foreground() && !InterlockedCompareExchange(&activation_disabled,0,0) &&
        !InterlockedCompareExchange(&navigation_paused,0,0) &&
        InterlockedCompareExchange(&pause_generation,0,0)==generation;
}
static BOOL mpl_close_header_current(const MapDocument *doc) {
    MpCountrySourceHeader header={0};
    return mp_country_source_header_read(doc,&header) &&
        !memcmp(&header,&mpl_close_job.header,sizeof(header));
}
static BOOL mpl_close_selection_current(const MapDocument *doc) {
    MpCountrySelection selection={0};uintptr_t country=0;
    return mgr_selection(doc,&selection,&country) &&
        !memcmp(&selection,&mpl_close_job.selection,sizeof(selection)) && country==mpl_close_job.country;
}
static BOOL mpl_close_request_family(const ActivationRequest *r) {
    return r && r->menu_action && r->map_action && r->map_list_close_action &&
        !r->confirmed && !r->map_read_action && !r->map_overview_read &&
        !r->map_content_category_action && !r->map_select_action && !r->map_panel_action &&
        !r->map_start_action && !r->map_rules_action && !r->map_rules_control &&
        !r->dlc_mods_action && !r->dlc_warning_action && !r->create_action &&
        !r->login_action && !r->profile_action && !r->settings_action && !r->load_game_action &&
        !r->new_game_action && !r->recommended_action && !r->legal_action && !r->am_action &&
        !r->credits_back && !r->achievements_action &&
        r->map_kind==MP_LIST && r->entry_id==105u && r->map_list_visible &&
        r->token && r->map_read_serial && r->map_read_serial==mpl_close_job.serial &&
        !wcscmp(r->label,L"Zamknięcie listy krajów");
}
static BOOL mlc_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    MapDocument doc={0};MpButtonBinding binding={0};
    if(!button || !context || !root || !special || !mpl_close_request_family(r) ||
       r->generation!=mpl_close_job.generation || GetCurrentThreadId()!=r->thread ||
       activation_freshness_reason(r) || !mp_country_name_thread_ready(r->generation) ||
       !mp_snapshot(&doc) || !mpl_close_open_state(&doc) ||
       memcmp(&doc,&mpl_close_job.document,sizeof(doc)) || !mp_request_matches(r,&doc) ||
       !mpl_close_identity_same(&mpl_close_job.document,&doc) ||
       !mpl_close_selection_current(&doc) || !mpl_close_header_current(&doc) ||
       !mp_button_binding_sample(&doc.layout,MP_LIST,&binding) ||
       !mp_binding_matches(&mpl_close_job.binding,&binding) ||
       !mp_list_close_pick_surface_ready(&doc) || !gui_roots_match_found(&r->found) ||
       !tool_dialogs_empty(&r->found) || !mpl_close_selection_current(&doc) ||
       !mpl_close_header_current(&doc) || activation_freshness_reason(r) ||
       !mp_country_name_thread_ready(r->generation))return FALSE;
    *button=binding.button;*context=doc.layout.proof.context;*root=doc.layout.proof.root;
    return *button==r->tester.ok_button && read_exact(*context+0xE0u,special,8) &&
        object_name_is(*special,"_tooltip_root_") && !activation_freshness_reason(r);
}
static BOOL request_mpl_close(HMODULE self,const MapDocument *expected,DWORD tick,LONG expected_generation,ULONG_PTR *serial) {
    MpListCloseJob next={0};ActivationRequest r={0};MpButtonBinding repeat={0};
    MpCountrySourceHeader header={0};MpCountrySelection selection={0};uintptr_t country=0;
    MapDocument closing={0};BOOL ok=FALSE;
    mpl_close_failure_stage=1u;next.generation=expected_generation;
    if(!serial || !expected || !mpl_close_open_state(expected) || ok_activation_pending() ||
       !mpl_close_environment(next.generation) || GetTickCount()-tick>=300u)goto done;
    mpl_close_failure_stage=2u;
    if(!mp_snapshot(&next.document) || memcmp(expected,&next.document,sizeof(*expected)) ||
       !mpl_close_open_state(&next.document) ||
       !mgr_selection(&next.document,&next.selection,&next.country) ||
       !mp_country_source_header_read(&next.document,&next.header))goto done;
    mpl_close_failure_stage=3u;
    if(!mp_button_binding_sample(&next.document.layout,MP_LIST,&next.binding) ||
       !mp_button_binding_sample(&next.document.layout,MP_LIST,&repeat) ||
       !mp_binding_matches(&next.binding,&repeat) ||
       !mp_list_close_pick_surface_ready(&next.document))goto done;
    mpl_close_failure_stage=4u;
    if(!mgr_selection(&next.document,&selection,&country) ||
       memcmp(&selection,&next.selection,sizeof(selection)) || country!=next.country ||
       !mp_country_source_header_read(&next.document,&header) || memcmp(&header,&next.header,sizeof(header)) ||
       !mp_snapshot(&closing) || memcmp(&closing,&next.document,sizeof(closing)) ||
       !mpl_close_environment(next.generation) || GetTickCount()-tick>=300u)goto done;
    next.serial=++mpl_close_serial;if(!next.serial)next.serial=++mpl_close_serial;
    const MapLayout *layout=&next.document.layout;const NgLobbyProof *proof=&layout->proof;
    r.menu_action=TRUE;r.map_action=TRUE;r.map_list_close_action=TRUE;r.map_kind=MP_LIST;
    r.map_list_visible=TRUE;r.map_read_serial=next.serial;r.entry_id=105u;
    r.map_owner=proof->owner;r.map_model=proof->model;r.map_handler=proof->session.handler;
    r.map_layer=proof->layer;r.map_root=proof->root;r.map_context=proof->context;
    r.map_back=layout->back;r.map_tab=layout->tab;r.map_list=layout->list;r.map_game_lobby=next.document.vars.model;
    r.tester.ok_button=next.binding.button;wcscpy(r.label,L"Zamknięcie listy krajów");
    mpl_close_failure_stage=5u;
    if(!discover_gui_dialogs_from_roots(&r.found) || r.found.tool_dialog_count!=1u ||
       r.found.tool_dialogs[0].parent!=proof->root || !gui_roots_match_found(&r.found) ||
       !tool_dialogs_empty(&r.found) || !mpl_close_environment(next.generation) ||
       GetTickCount()-tick>=300u)goto done;
    MpListCloseJob previous=mpl_close_job;mpl_close_job=next;
    mpl_close_failure_stage=6u;
    if(!post_activation(self,&r,tick)) {mpl_close_job=previous;goto done;}
    *serial=next.serial;mpl_close_failure_stage=0u;ok=TRUE;
done:
    activation_log(ok?L"map_list_close_request_posted":L"map_list_close_request_rejected",NULL,NULL,
        (int)mpl_close_failure_stage);
    return ok;
}
/* Physical CLOSED is independent of the former list/name cache. Hiding the
 * native panel may invalidate its old source header. Fresh source loading
 * is a separate read contract after handoff; neither this proof nor its
 * caller may patch the former header or publish former cached names.
 * A posted Close additionally pins both selection samples to its job. An
 * already-closed local handoff has no old job and only proves the current
 * selected tuple twice. Neither path posts or replays an event. */
static BOOL mpl_closed_proof(const MapDocument *expected,LONG generation,
                             const MpCountrySelection *pinned,uintptr_t pinned_country) {
    MapDocument first={0},second={0};MpCountrySelection selection={0},repeat={0};
    uintptr_t country=0,repeat_country=0;
    return mpl_close_closed_state(expected) && mpl_close_environment(generation) &&
        mp_snapshot(&first) && !memcmp(expected,&first,sizeof(first)) &&
        mpl_close_closed_state(&first) && mgr_selection(&first,&selection,&country) &&
        (!pinned || (!memcmp(&selection,pinned,sizeof(selection)) && country==pinned_country)) &&
        mp_surface_ready(&first,MP_BACK) && mp_surface_ready(&first,MP_LIST) &&
        mp_snapshot(&second) && !memcmp(&first,&second,sizeof(second)) &&
        mpl_close_closed_state(&second) && mgr_selection(&second,&repeat,&repeat_country) &&
        !memcmp(&selection,&repeat,sizeof(selection)) && country==repeat_country &&
        (!pinned || (!memcmp(&repeat,pinned,sizeof(repeat)) && repeat_country==pinned_country)) &&
        mpl_close_environment(generation);
}
static BOOL mpl_closed_ready(const MapDocument *expected) {
    LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    return mpl_closed_proof(expected,generation,NULL,0);
}
static BOOL mpl_close_confirmed(const MapDocument *expected,ULONG_PTR serial) {
    return expected && serial && serial==mpl_close_job.serial &&
        mpl_close_identity_same(&mpl_close_job.document,expected) &&
        mpl_closed_proof(expected,mpl_close_job.generation,&mpl_close_job.selection,mpl_close_job.country);
}
#endif

#ifndef EU5ACCESS_TOOLTIP_SELECT_CLEAR_GUARD
#define EU5ACCESS_TOOLTIP_SELECT_CLEAR_GUARD
/* Include after tooltip_access.inc in the normal Core only. These predicates
 * authorize no action on their own. Select pins worker readiness, then its
 * exact executing HWND request independently checks all native ownership.
 * No cleanup, flag reset, hook removal, game read or native call occurs here. */
static BOOL tta_select_clear_enabled(LONG generation) {
    return !InterlockedCompareExchange(&navigation_paused,0,0) &&
        InterlockedCompareExchange(&pause_generation,0,0)==generation &&
        !InterlockedCompareExchange(&stop_requested,0,0) &&
        !InterlockedCompareExchange(&activation_disabled,0,0) &&
        !InterlockedCompareExchange(&tt_transport_disabled,0,0) &&
        !InterlockedCompareExchange(&tt_transport_stopping,0,0) &&
        !InterlockedCompareExchange(&tth_disabled,0,0) &&
        !InterlockedCompareExchange(&tth_stopping,0,0) &&
        !InterlockedCompareExchange(&thu_disabled,0,0) &&
        !InterlockedCompareExchange(&thu_stopping,0,0) &&
        !InterlockedCompareExchange(&ttn_native_disabled,0,0) &&
        !InterlockedCompareExchange(&tte_refresh_poisoned,0,0);
}
/* Read the transports without tth_busy/thu_busy's reap/detach side effects.
 * Locks are independent and released before any ownership/native boundary. */
static BOOL tta_select_clear_transports_idle(void) {
    BOOL idle;
    AcquireSRWLockShared(&tt_transport_lock);
    idle=tt_transport_state.phase==TT_TRANSPORT_IDLE &&
        !InterlockedCompareExchange(&tt_transport_callbacks,0,0);
    ReleaseSRWLockShared(&tt_transport_lock);if(!idle)return FALSE;
    AcquireSRWLockShared(&tth_lock);
    idle=tth_state.phase==TTH_IDLE && !InterlockedCompareExchange(&tth_callbacks,0,0);
    ReleaseSRWLockShared(&tth_lock);if(!idle)return FALSE;
    AcquireSRWLockShared(&thu_lock);
    idle=thu_state.phase==THU_IDLE && !InterlockedCompareExchange(&thu_callbacks,0,0);
    ReleaseSRWLockShared(&thu_lock);return idle;
}
static BOOL tta_select_clear_worker_ready(uintptr_t context,LONG generation) {
    TtAccess *access=&tt_access;
    if(!ld_pointer(context) || !tta_select_clear_enabled(generation) ||
       access->ui_job_owned || access->ui_hwnd_running ||
       access->issued_active || access->issued_request_pinned || access->issued_provider ||
       access->publication_ready || access->publication_prepared || access->publishing ||
       tt_ui_active(&access->ui) || tt_ui_pending(&access->ui))return FALSE;
    /* Pools, nested ledgers, retained scratch and runtime transactions belong
     * to HWND. The worker must not inspect them, even after transport drain. */
    return tta_select_clear_transports_idle() && tta_select_clear_enabled(generation);
}
/* HWND-owned pure state only; separate so actual Core fixtures can exercise
 * partial cleanup after drain without a live window, hook or game callback.
 * An inactive resident registered pair is healthy, not a reason to remove it. */
static BOOL tta_select_clear_hwnd_ownership_ready(LONG generation) {
    if(!tta_select_clear_enabled(generation) || !tta_select_clear_transports_idle() ||
       tte_refresh_retained || ttn_actor_runtime)return FALSE;
    for(unsigned i=0;i<TTE_LAYER_LIMIT;++i)
        if(!tta_select_clear_enabled(generation) || tte_cache_pool[i].quarantined ||
           (tnp_nested_ledger[i].build_attempted && !tnp_nested_ledger[i].settled))return FALSE;
    for(unsigned i=0;i<TTE_ROOT_OWNER_LIMIT;++i)
        if(!tta_select_clear_enabled(generation) || tte_root_owner[i].state.quarantined)return FALSE;
    for(unsigned i=0;i<TTN_CONTEXT_LIMIT;++i) {
        TtnRuntime *runtime=&ttn_runtime[i];TnpTxn *transaction=runtime->transaction;
        if(!tta_select_clear_enabled(generation) || runtime->quarantined || runtime->timer ||
           (runtime->maintenance&1u) ||
           (runtime->maintenance && !runtime->maintenance_add_confirmed))return FALSE;
        if(!transaction)continue;
        if(InterlockedCompareExchange(&transaction->observer.active,0,0) ||
           InterlockedCompareExchange(&transaction->observer.lock,0,0) ||
           InterlockedCompareExchange(&transaction->reader.lock,0,0) ||
           InterlockedCompareExchange(&transaction->wake_enabled,0,0) ||
           transaction->faulted || transaction->armed || !transaction->pair_safe ||
           !((transaction->phase==TNP_START && !transaction->started) ||
             transaction->phase==TNP_DONE) ||
           (transaction->phase==TNP_DONE && transaction->prepared.custom && !transaction->settled))return FALSE;
    }
    return tta_select_clear_transports_idle() && tta_select_clear_enabled(generation);
}
static BOOL tta_select_clear_family(const ActivationRequest *r) {
    return r && r->map_action && r->map_select_action && r->map_kind==MP_LIST &&
        r->entry_id==108u && !wcscmp(r->label,L"Wybór kraju") &&
        r->token && r->map_read_serial && ld_pointer(r->map_context) && r->window && r->thread &&
        !r->menu_action && !r->confirmed && !r->dlc_mods_action && !r->dlc_mods_open &&
        !r->dlc_warning_action && !r->credits_back && !r->achievements_action &&
        !r->create_action && !r->login_action && !r->profile_action && !r->settings_action &&
        !r->settings_input_action && !r->load_game_action && !r->new_game_action &&
        !r->recommended_action && !r->legal_action && !r->am_action &&
        !r->map_read_action && !r->map_overview_read && !r->map_content_category_action &&
        !r->map_panel_action && !r->map_start_action && !r->map_rules_action && !r->map_rules_control &&
        !r->map_list_close_action;
}
/* A local copy is authorized only while that identical resident Select owns
 * ACT_EXECUTING. Compare the complete copy, including token, source and time;
 * release activation_lock before inspecting other transports or native state. */
static BOOL tta_select_clear_request_owned(const ActivationRequest *r) {
    if(!tta_select_clear_family(r))return FALSE;
    AcquireSRWLockShared(&activation_lock);
    BOOL owned=activation_phase==ACT_EXECUTING && !memcmp(r,&activation_request,sizeof(*r));
    ReleaseSRWLockShared(&activation_lock);return owned;
}
static BOOL tta_select_clear_hwnd_ready(const ActivationRequest *r) {
    if(!tta_select_clear_family(r) || GetCurrentThreadId()!=r->thread ||
       activation_freshness_reason(r) || !tta_select_clear_request_owned(r) ||
       !tta_select_clear_hwnd_ownership_ready(r->generation))return FALSE;
    return tta_select_clear_request_owned(r) && tta_select_clear_enabled(r->generation) &&
        GetCurrentThreadId()==r->thread && activation_freshness_reason(r)==0u;
}
/* Only the catch immediately surrounding an attempted canonical Clear calls
 * this. A fault may have interrupted callback removal: neither the normal
 * actor nor independent Alt+T can safely resume this session. Keep all owner
 * ledgers and transport storage intact; this is not a cleanup operation. */
static void tta_select_clear_faulted(void) {
    InterlockedExchange(&activation_disabled,1);
    InterlockedExchange(&ttn_native_disabled,1);
    InterlockedExchange(&tt_transport_disabled,1);
}
#endif

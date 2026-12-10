/* Resident diagnostic authorization. This is a distinct request origin,
 * never an invented physical key tick. Worker owns the expected request;
 * IPC can only enqueue a named intent, not populate ActivationRequest. */
#include "diagnostic_bridge_window.inc"
static ActivationRequest db_expected_request;
static BOOL diagnostic_surface_current(const ActivationRequest *request);
static BOOL db_diagnostic_request(const ActivationRequest *request) {
    return request->diagnostic_serial || request->diagnostic_session;
}
static BOOL db_ticket_authorized(const ActivationRequest *request) {
    BOOL okay=FALSE;DWORD now=GetTickCount();
    if(!request || !InterlockedCompareExchange(&db_started,0,0) ||
       InterlockedCompareExchange(&db_stopping,0,0) || InterlockedCompareExchange(&stop_requested,0,0) ||
       InterlockedCompareExchange(&navigation_paused,0,0))return FALSE;
    AcquireSRWLockShared(&db_lock);
    unsigned serial=request->diagnostic_serial;
    if(serial && serial==db_active && serial<=db_count && request->diagnostic_session==db_nonce &&
       request->diagnostic_window && request->diagnostic_thread &&
       (!request->window || request->window==request->diagnostic_window) &&
       (!request->thread || request->thread==request->diagnostic_thread)) {
        const DbRecord *record=&db_records[serial-1u];
        BOOL operation=(record->op==DB_OPEN && request->entry_id==8u && !request->credits_back) ||
            (record->op==DB_BACK && request->entry_id==16u && request->credits_back);
        okay=operation && record->state==DB_VALIDATING && now-record->accepted<2000u &&
            record->generation==InterlockedCompareExchange(&pause_generation,0,0) &&
            request->menu_action && !request->confirmed && !request->dlc_mods_action && !request->dlc_warning_action &&
            !request->achievements_action && !request->create_action && !request->login_action && !request->profile_action &&
            !request->settings_action && !request->load_game_action && !request->new_game_action && !request->recommended_action &&
            !request->map_action && !request->map_read_action && !request->map_overview_read && !request->map_content_category_action &&
            !request->map_select_action && !request->map_list_close_action && !request->map_panel_action && !request->map_start_action &&
            !request->map_rules_action && !request->map_rules_control && !request->settings_input_action && !request->legal_action &&
            !request->am_action &&
            !memcmp(request,&db_expected_request,offsetof(ActivationRequest,window));
    }
    ReleaseSRWLockShared(&db_lock);return okay;
}
static BOOL db_actor_authorized(const ActivationRequest *request) {
    return db_ticket_authorized(request) && db_window_current(request) &&
        diagnostic_surface_current(request) && db_window_current(request) && db_ticket_authorized(request);
}
static BOOL db_post_authorized(const ActivationRequest *request) {
    return GetCurrentThreadId()==db_worker_thread && db_actor_authorized(request);
}

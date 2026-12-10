#include "db67_credits_ack.inc"

enum R52CreditsJobPhase { R52_CREDITS_IDLE, R52_CREDITS_POSTED, R52_CREDITS_ACK };
typedef struct R52CreditsJob {
    S67Request request;
    S67Surface first;
    DWORD finished;
    unsigned phase, observations, native_phase;
} R52CreditsJob;

static SRWLOCK r52_credits_lock=SRWLOCK_INIT;
static R52CreditsJob r52_credits_job;
static unsigned r52_credits_serial;
static volatile LONG r52_credits_disabled;

static BOOL r52_credits_available(void) {
#ifdef EU5ACCESS_5D52_ADAPTIVE_READ
    if(r52_adaptive.type_count)return FALSE;
#endif
    return !InterlockedCompareExchange(&r52_credits_disabled,0,0) &&
           !InterlockedCompareExchange(&s67_actor_disabled,0,0) &&
           !InterlockedCompareExchange(&s67_actor_stopping,0,0);
}

static BOOL s67_request_fresh(const S67Request *request,BOOL after_dispatch) {
    if(!request || !request->serial || request->origin!=S67_ORIGIN_PHYSICAL ||
       request->target.entry_id!=request->operation || !request->key_tick || request->accepted!=request->key_tick ||
       request->diagnostic_serial || request->diagnostic_session ||
       InterlockedCompareExchange(&stop_requested,0,0) || !r52_credits_available() ||
       request->generation!=InterlockedCompareExchange(&pause_generation,0,0) || !r52_focus(request->window))return FALSE;
    if((GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_SHIFT)|GetAsyncKeyState(VK_MENU)|GetAsyncKeyState(VK_LWIN)|
        GetAsyncKeyState(VK_RWIN)|GetAsyncKeyState(VK_INSERT)|GetAsyncKeyState(VK_CAPITAL))&0x8000)return FALSE;
    DbWindowPin pin={request->window,request->thread};
    if(!db_window_pin_current_with(db_window_api(),&pin))return FALSE;
    AcquireSRWLockShared(&r52_credits_lock);
    BOOL okay=r52_credits_job.phase==(after_dispatch?R52_CREDITS_ACK:R52_CREDITS_POSTED) &&
        s67_actor_request_identity(request,&r52_credits_job.request);
    const DWORD since=after_dispatch?r52_credits_job.finished:request->key_tick;
    ReleaseSRWLockShared(&r52_credits_lock);
    return okay && GetTickCount()-since<(after_dispatch?S67_ACK_TTL_MS:S67_PHYSICAL_TOTAL_MS) &&
           request->generation==InterlockedCompareExchange(&pause_generation,0,0) && r52_focus(request->window);
}

static BOOL r52_credits_pair_matches(const S67Request *request,const S67Surface *surface,BOOL menu_read) {
    BOOL opening=request->operation==S67_OPEN_CREDITS;
    return menu_read && (opening || request->operation==S67_BACK_CREDITS) &&
        s67_ack_node(&request->before.view,&surface->view,opening) &&
        s67_ack_node(&request->before.document,&surface->document,opening);
}

static BOOL r52_credits_scope(Read52State *state) {
    const S67CreditsLayout *layout=&state->credits.layout;
    const S67SurfaceNode *view=&state->snapshot.surface.view;
    if(!state->credits.lines.loaded || !s67_surface_same_identity(&layout->surface,&state->snapshot.surface))return FALSE;
    if(state->public_surface!=READ52_CREDITS || state->public_root!=view->address){
        r52_public_clear(state);
        RdsScope *proof=rds_begin();if(!proof)return FALSE;
        R52PublicScope scope={(uintptr_t)GetModuleHandleW(NULL),view->context};
        BOOL okay=s67c_surfaces(layout) &&
            public_button_collect(r52_public_node,&scope,view->address,view->parent,&state->public_buttons);
        if(!rds_finish(proof,okay)){r52_public_clear(state);return FALSE;}
        state->public_surface=READ52_CREDITS;
        state->public_root=view->address;
    }
    const PublicButtonList *list=&state->public_buttons;
    BOOL matches=list->count==1 && list->composite_count==1 && list->items[0].control==layout->back.button &&
        list->items[0].caption==layout->back.textbox;
    if(!matches)r52_public_clear(state);
    return matches;
}

static BOOL r52_credits_selected(const Read52State *state) {
    return state->mode==READ52_CREDITS && state->public_surface==READ52_CREDITS && state->public_buttons.count==1 &&
        state->credits.lines.loaded && (unsigned)state->credits.lines.selection==state->credits.lines.count;
}

static BOOL r52_credits_menu_selected(const Read52State *state) {
    return state->mode==READ52_MENU && state->public_surface==READ52_MENU &&
        state->menu_entry_known && state->menu_entry_id==S67_OPEN_CREDITS;
}

static BOOL r52_submit_action(Read52State *state,S67Request *request) {
    if(r52_credits_serial==UINT32_MAX)return FALSE;
    request->serial=++r52_credits_serial;
    request->ticket=request->serial;
    AcquireSRWLockExclusive(&r52_credits_lock);
    if(r52_credits_job.phase!=R52_CREDITS_IDLE){ReleaseSRWLockExclusive(&r52_credits_lock);return FALSE;}
    r52_credits_job=(R52CreditsJob){.request=*request,.phase=R52_CREDITS_POSTED};
    ReleaseSRWLockExclusive(&r52_credits_lock);
    if(s67_actor_post(state->self,request))return TRUE;
    AcquireSRWLockExclusive(&r52_credits_lock);
    SecureZeroMemory(&r52_credits_job,sizeof(r52_credits_job));
    ReleaseSRWLockExclusive(&r52_credits_lock);
    return FALSE;
}

#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
#define R52_SETTINGS_CONFIRM_MS 15000u
static void r52_settings_disarm(Read52State *state) {
    state->settings_confirmation_tick=0;
    ZeroMemory(&state->settings_confirmation,sizeof(state->settings_confirmation));
}

static BOOL r52_settings_confirmation(Read52State *state,const S67Target *target,DWORD tick) {
    const DWORD elapsed=tick-state->settings_confirmation_tick;
    if(state->settings_confirmation_tick && elapsed && elapsed<R52_SETTINGS_CONFIRM_MS &&
       s67_actor_target_equal(&state->settings_confirmation,target)){
        r52_settings_disarm(state);
        return TRUE;
    }
    state->settings_confirmation=*target;
    state->settings_confirmation_tick=tick;
    return FALSE;
}
#endif

static BOOL r52_settings_post(Read52State *state,Speech *speech,DWORD key_tick,int direction) {
    (void)speech;
    (void)direction;
    unsigned operation=
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        state->spoken_settings_operation?state->spoken_settings_operation:S67_SETTINGS_TAB;
#else
        state->frontend_area==R52_BODY_FOOTER?S67_CLOSE_CLEAN_SETTINGS:S67_SETTINGS_TAB;
#endif
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    if(s67_widget_value_action(operation)){
        if(direction!=NAV_LEFT && direction!=NAV_RIGHT)return FALSE;
        operation=direction==NAV_LEFT?S67_WIDGET_VALUE_PREV:S67_WIDGET_VALUE_NEXT;
    }
#endif
    if(!r52_credits_available() || s67_actor_pending() || s67t_busy() || !key_tick ||
       GetTickCount()-key_tick>=S67_PHYSICAL_TTL_MS ||
       (operation!=S67_FRONTEND_BACK && state->snapshot.menu_context!=CONTEXT_BLOCKED
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
        && !r52_widget_view_action(operation)
#endif
       ))return FALSE;
    DbWindowPin pin={0};
    if(!r52_focus(state->window) || !db_window_pick_with(db_window_api(),&pin) || pin.window!=state->window)return FALSE;
    const R52ObservedSurface *scope=&state->frontend;
    unsigned index=state->overlay_selection>0?(unsigned)state->overlay_selection-1u:0;
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    if(operation==S67_SETTINGS_CHECKBOX)index=(unsigned)state->frontend_selection[R52_BODY_OPTIONS-1];
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    if(r52_widget_action_for(operation) || s67_widget_value_action(operation))
        index=(unsigned)state->frontend_selection[R52_BODY_OPTIONS-1];
#endif
#endif
    S67Request request={.origin=S67_ORIGIN_PHYSICAL,.operation=operation,
        .accepted=key_tick,.key_tick=key_tick,.generation=state->generation,.window=pin.window,.thread=pin.thread,
        .menu=state->snapshot.menu,.before.view={.address=scope->address,.parent=scope->parent,.context=scope->owner}};
    if(!r52_settings_capture(&request.menu,scope,operation,index,&request.target) ||
       (
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
        s67_widget_value_action(operation)?request.target.page:
#endif
        request.target.button)!=state->spoken_settings_control){
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        r52_settings_disarm(state);
#endif
        return FALSE;
    }
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    if(operation==S67_SETTINGS_SAVE || operation==S67_SETTINGS_RESTORE){
        if(!r52_settings_confirmation(state,&request.target,key_tick)){
            s67t_speak(speech,operation==S67_SETTINGS_SAVE?
                L"Zapisz zmiany i zamknij Ustawienia. Naciśnij ponownie Enter, aby potwierdzić.":
                L"Odrzuć zmiany we wszystkich zakładkach. Naciśnij ponownie Enter, aby potwierdzić.");
            return TRUE;
        }
        if(operation==S67_SETTINGS_SAVE && !r52_settings_write_time(&request.settings_write_before)){
            s67t_speak(speech,L"Nie można sprawdzić pliku ustawień.");
            return TRUE;
        }
    }else r52_settings_disarm(state);
#endif
    return r52_submit_action(state,&request);
}
#endif

static BOOL r52_credits_post(Read52State *state,unsigned operation,DWORD key_tick) {
    if(!r52_credits_available() || s67_actor_pending() || s67t_busy() || !key_tick ||
       r52_credits_serial==UINT32_MAX || GetTickCount()-key_tick>=S67_PHYSICAL_TTL_MS ||
       state->snapshot.menu_context!=CONTEXT_MENU)return FALSE;
    DbWindowPin pin={0};
    if(!r52_focus(state->window) || !db_window_pick_with(db_window_api(),&pin) || pin.window!=state->window)return FALSE;
    S67Request request={.origin=S67_ORIGIN_PHYSICAL,.operation=operation,.accepted=key_tick,.key_tick=key_tick,
        .generation=state->generation,.window=pin.window,.thread=pin.thread,.menu=state->snapshot.menu,
        .before=state->snapshot.surface};
#ifdef EU5ACCESS_5D52_MENU_REPAIR
    if(s67_menu_open_action(operation)){
        if(!r52_menu_open_capture(&request.menu,operation,&request.target))return FALSE;
    }else
#endif
    if(!s67_prepare_target(&state->snapshot,operation,&request.target))return FALSE;
    const PublicButtonList *list=&state->public_buttons;
    BOOL matched=FALSE;
    for(unsigned i=0;i<list->count;++i)
        if(list->items[i].control==request.target.button && list->items[i].caption==request.target.textbox)matched=TRUE;
    if(!matched)return FALSE;
    return r52_submit_action(state,&request);
}

static void r52_credits_finish(Read52State *state,Speech *speech,const S67Request *request,
                               const char *reason,BOOL confirmed,unsigned native_phase) {
    AcquireSRWLockExclusive(&r52_credits_lock);
    SecureZeroMemory(&r52_credits_job,sizeof(r52_credits_job));
    ReleaseSRWLockExclusive(&r52_credits_lock);
    state->ready=FALSE;
    state->updated=0;
    if(confirmed){
        if(request->operation!=S67_SETTINGS_CHECKBOX && request->operation!=S67_SETTINGS_RESTORE
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
           && !r52_widget_action_for(request->operation) && !s67_widget_value_action(request->operation)
#endif
        )
            state->discovered=FALSE;
        state->credits_notice=request->operation;
    }else if(r52_focus(state->window)){
        s67t_speak(speech,
#ifdef EU5ACCESS_5D52_MENU_REPAIR
            s67_menu_open_action(request->operation)?L"Nie można potwierdzić otwarcia wybranego okna.":
#endif
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
            (r52_widget_action_for(request->operation) || s67_widget_value_action(request->operation))?
            L"Nie można potwierdzić wyniku kontrolki.":
#endif
            request->operation==S67_CLOSE_CLEAN_SETTINGS?
            L"Nie można potwierdzić zamknięcia Ustawień.":request->operation==S67_SETTINGS_TAB?
            L"Nie można potwierdzić przełączenia zakładki.":request->operation==S67_SETTINGS_SAVE?
            L"Nie można potwierdzić wyniku zapisu.":request->operation==S67_SETTINGS_RESTORE?
            L"Nie można potwierdzić odrzucenia zmian.":request->operation==S67_SETTINGS_CHECKBOX?
            L"Nie można potwierdzić zmiany pola wyboru.":request->operation==S67_ACHIEVEMENT_FILTER?
            L"Nie można potwierdzić zmiany filtra osiągnięć.":request->operation==S67_ACHIEVEMENT_CLOSE?
            L"Nie można potwierdzić zamknięcia Osiągnięć.":request->operation==S67_FRONTEND_BACK?
            L"Nie można potwierdzić powrotu do menu.":
            L"Nie można potwierdzić przejścia między menu a Twórcami.");
    }
    WCHAR status[192];
    if(swprintf(status,192,L"5d52_%ls_%ls op=%u native_phase=%u reason=%hs",
#ifdef EU5ACCESS_5D52_MENU_REPAIR
        s67_menu_open_action(request->operation)?L"menu_open":
#endif
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
        (r52_widget_action_for(request->operation) || s67_widget_value_action(request->operation))?L"widget":
#endif
        request->operation==S67_CLOSE_CLEAN_SETTINGS?L"settings_close":request->operation==S67_SETTINGS_TAB?
            L"settings_tab":request->operation==S67_SETTINGS_SAVE?L"settings_save":request->operation==S67_SETTINGS_RESTORE?
            L"settings_restore":request->operation==S67_SETTINGS_CHECKBOX?L"settings_checkbox":
            request->operation==S67_ACHIEVEMENT_FILTER?L"achievement_filter":request->operation==S67_ACHIEVEMENT_CLOSE?
            L"achievement_close":request->operation==S67_FRONTEND_BACK?L"frontend_back":L"credits",confirmed?L"ack":L"refused",
        request->operation,native_phase,reason)>0)core_status(status);
}

static BOOL r52_credits_poll(Read52State *state,Speech *speech) {
    AcquireSRWLockShared(&r52_credits_lock);
    R52CreditsJob job=r52_credits_job;
    ReleaseSRWLockShared(&r52_credits_lock);
    if(job.phase==R52_CREDITS_IDLE)return FALSE;
    S67Request *request=&job.request;
    if(job.phase==R52_CREDITS_POSTED){
        S67ActorResult result;
        if(!s67_actor_poll(&result))return TRUE;
        BOOL owns=result.serial==request->serial && result.ticket==request->ticket;
        const unsigned expected_phase=
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
            s67_widget_value_action(request->operation)?3u:
#endif
            2u;
        BOOL pair_completed=owns && result.state==S67_ACTOR_COMPLETED && result.dispatched && result.native_phase==expected_phase;
        if(!pair_completed){
            if(!owns || result.state==S67_ACTOR_FAULT || result.dispatched || result.native_phase)
                InterlockedExchange(&r52_credits_disabled,1);
            r52_credits_finish(state,speech,request,owns && result.reason?result.reason:"actor_result_mismatch",FALSE,result.native_phase);
            return TRUE;
        }
        AcquireSRWLockExclusive(&r52_credits_lock);
        r52_credits_job.phase=R52_CREDITS_ACK;
        r52_credits_job.finished=result.finished;
        r52_credits_job.native_phase=expected_phase;
        ReleaseSRWLockExclusive(&r52_credits_lock);
        return TRUE;
    }
    if(!s67_request_fresh(request,TRUE)){
        r52_credits_finish(state,speech,request,"gui_ack_cancelled_or_expired",FALSE,job.native_phase);
        return TRUE;
    }
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    if(s67_settings_action(request->operation)){
        BOOL seen=request->operation==S67_CLOSE_CLEAN_SETTINGS?
            r52_settings_close_seen(request):r52_settings_tab_seen(request);
#ifdef EU5ACCESS_5D52_MENU_REPAIR
        if(s67_menu_open_action(request->operation))seen=r52_menu_open_seen(request);
#endif
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        if(request->operation==S67_SETTINGS_RESTORE)seen=r52_settings_restored(request);
        if(request->operation==S67_SETTINGS_CHECKBOX)seen=r52_settings_checkbox_changed(request);
        if(request->operation==S67_ACHIEVEMENT_FILTER)seen=r52_achievement_filter_seen(request);
        if(request->operation==S67_FRONTEND_BACK)
            seen=r52_frontend_menu_seen(request,(R52ContentKind)request->target.page_index,TRUE);
        if(request->operation==S67_ACHIEVEMENT_CLOSE)
            seen=r52_frontend_menu_seen(request,R52_CONTENT_ACHIEVEMENTS,FALSE);
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
        if(r52_widget_action_for(request->operation))seen=r52_widget_action_seen(request);
        if(s67_widget_value_action(request->operation))seen=r52_adjust_seen(request);
#endif
        if(request->operation==S67_SETTINGS_SAVE){
            FILETIME written;
            seen=r52_settings_close_seen(request) && r52_settings_write_time(&written) &&
                CompareFileTime(&written,&request->settings_write_before)>0;
        }
#endif
        if(seen && job.observations && s67_request_fresh(request,TRUE))
            r52_credits_finish(state,speech,request,"gui_confirmed",TRUE,job.native_phase);
        else{
            AcquireSRWLockExclusive(&r52_credits_lock);
            r52_credits_job.observations=seen?1u:0u;
            ReleaseSRWLockExclusive(&r52_credits_lock);
        }
        return TRUE;
    }
#endif
    S67Surface current={0};
    WCHAR labels[MENU_COUNT][64];
    BOOL menu=s67_surface_read(&request->menu,&current) && s67_read_menu(&request->menu,labels)==CONTEXT_MENU;
    SecureZeroMemory(labels,sizeof(labels));
    BOOL seen=r52_credits_pair_matches(request,&current,menu);
    if(seen && job.observations && s67_surface_same_identity(&job.first,&current) && s67_request_fresh(request,TRUE)){
        r52_credits_finish(state,speech,request,"gui_confirmed",TRUE,2u);
    }else{
        AcquireSRWLockExclusive(&r52_credits_lock);
        r52_credits_job.observations=seen?1u:0u;
        if(seen)r52_credits_job.first=current;
        ReleaseSRWLockExclusive(&r52_credits_lock);
    }
    return TRUE;
}

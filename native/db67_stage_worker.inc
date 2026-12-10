/* Single-consumer stage broker. No historical window/controller receiver runs.
 * Menu rendering uses fresh542F output; native execution belongs to the HWND
 * actor. Worker ACK observes both Credits surfaces independently of text. */
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
static BOOL s67t_tick(HMODULE,Speech *);
static void s67t_stop(void);
static BOOL s67t_busy(void);
#endif
static SRWLOCK s67_job_lock=SRWLOCK_INIT;
static S67Request s67_job_request;
static BOOL s67_job_live,s67_job_ack,s67_job_cancelled;
static DWORD s67_job_finished;
static unsigned s67_next_serial,s67_notice;
static uint64_t s67_next_ticket;
static volatile LONG s67_actions_disabled;
static S67Snapshot s67_cached;
static BOOL s67_cached_valid;
static int s67_selection;
static BOOL s67_announced,s67_announced_credits;
static DWORD s67_last_refresh;
static LONG s67_seen_generation;
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
static S67CreditsDocument s67_credits_document;
static BOOL s67_credits_document_failed;
static S67MenuExtras s67_menu_extras;
static S67MenuValues s67_menu_values;
static BOOL s67_menu_extras_attempted,s67_menu_extras_valid;
#endif
static BOOL s67_worker_target_equal(const S67Target *a,const S67Target *b) {
    if(!wmemchr(a->label,0,64) || !wmemchr(b->label,0,64) || a->entry_id!=b->entry_id || a->button!=b->button || a->textbox!=b->textbox || a->inner!=b->inner ||
       a->context!=b->context || a->root!=b->root || a->special!=b->special || a->manager!=b->manager ||
       a->single!=b->single || a->confirm!=b->confirm || a->depth!=b->depth || a->depth>S67_CHAIN_LIMIT ||
       wcscmp(a->label,b->label))return FALSE;
    for(unsigned i=0;i<a->depth;++i)if(a->chain[i].address!=b->chain[i].address ||
        a->chain[i].vtable!=b->chain[i].vtable || a->chain[i].parent!=b->chain[i].parent)return FALSE;
    return TRUE;
}
static BOOL s67_worker_request_identity(const S67Request *a,const S67Request *b) {
    if(a->origin!=b->origin || a->operation!=b->operation || a->serial!=b->serial || a->ticket!=b->ticket ||
       a->diagnostic_serial!=b->diagnostic_serial || a->diagnostic_session!=b->diagnostic_session ||
       a->generation!=b->generation || a->accepted!=b->accepted || a->key_tick!=b->key_tick ||
       a->window!=b->window || a->thread!=b->thread || a->menu.panel!=b->menu.panel ||
       a->menu.root_snapshot!=b->menu.root_snapshot || a->menu.count!=b->menu.count ||
       a->menu.found.tool_dialog_count!=b->menu.found.tool_dialog_count ||
       a->menu.found.tool_dialog_count!=2 || !s67_surface_same_identity(&a->before,&b->before) ||
       !s67_worker_target_equal(&a->target,&b->target))return FALSE;
    if(a->before.view.state!=b->before.view.state || a->before.document.state!=b->before.document.state ||
       a->before.view.flags!=b->before.view.flags || a->before.document.flags!=b->before.document.flags ||
       memcmp(a->before.view.alpha,b->before.view.alpha,sizeof(a->before.view.alpha)) ||
       memcmp(a->before.document.alpha,b->before.document.alpha,sizeof(a->before.document.alpha)) ||
       a->menu.count>MENU_COUNT || a->menu.found.settings_windows!=b->menu.found.settings_windows ||
       a->menu.found.achievements_windows!=b->menu.found.achievements_windows ||
       a->menu.found.achievements_candidate_count!=b->menu.found.achievements_candidate_count ||
       a->menu.found.achievements_candidate_count>32u ||
       a->menu.found.settings.address!=b->menu.found.settings.address ||
       a->menu.found.settings.parent!=b->menu.found.settings.parent ||
       a->menu.found.achievements.address!=b->menu.found.achievements.address ||
       a->menu.found.achievements.parent!=b->menu.found.achievements.parent)return FALSE;
    for(unsigned i=0;i<a->menu.found.achievements_candidate_count;++i)
        if(a->menu.found.achievements_candidates[i].address!=b->menu.found.achievements_candidates[i].address ||
           a->menu.found.achievements_candidates[i].parent!=b->menu.found.achievements_candidates[i].parent)return FALSE;
    for(unsigned i=0;i<a->menu.count;++i) {
        unsigned id=a->menu.order[i];if(!id || id>=MENU_COUNT || id!=b->menu.order[i] ||
          a->menu.found.button[id].address!=b->menu.found.button[id].address ||
          a->menu.found.textbox[id].address!=b->menu.found.textbox[id].address ||
          a->menu.found.buttons[id]!=b->menu.found.buttons[id] || a->menu.found.textboxes[id]!=b->menu.found.textboxes[id] ||
          a->menu.found.button[id].parent!=b->menu.found.button[id].parent ||
          a->menu.found.textbox[id].parent!=b->menu.found.textbox[id].parent ||
          a->menu.depths[id]!=b->menu.depths[id] || a->menu.depths[id]>32u)return FALSE;
        for(unsigned j=0;j<a->menu.depths[id];++j)if(a->menu.chain[id][j].address!=b->menu.chain[id][j].address ||
          a->menu.chain[id][j].parent!=b->menu.chain[id][j].parent || a->menu.chain[id][j].vtable!=b->menu.chain[id][j].vtable)return FALSE;
    }
    for(unsigned i=0;i<2;++i)if(a->menu.found.tool_dialogs[i].address!=b->menu.found.tool_dialogs[i].address ||
       a->menu.found.tool_dialogs[i].parent!=b->menu.found.tool_dialogs[i].parent)return FALSE;
    return TRUE;
}
static BOOL s67_request_fresh(const S67Request *request,BOOL after_dispatch) {
    if(!request || !request->serial || !request->ticket || !request->window || !request->thread ||
       (request->operation!=S67_OPEN_CREDITS && request->operation!=S67_BACK_CREDITS) ||
       request->target.entry_id!=request->operation || InterlockedCompareExchange(&stop_requested,0,0) ||
       InterlockedCompareExchange(&db_stopping,0,0) || InterlockedCompareExchange(&navigation_paused,0,0) ||
       InterlockedCompareExchange(&s67_actions_disabled,0,0) ||
       request->generation!=InterlockedCompareExchange(&pause_generation,0,0))return FALSE;
    DWORD now=GetTickCount(),finished=0;
    AcquireSRWLockShared(&s67_job_lock);
    BOOL okay=s67_job_live && !s67_job_cancelled && s67_job_ack==after_dispatch &&
        s67_worker_request_identity(request,&s67_job_request);finished=s67_job_finished;
    ReleaseSRWLockShared(&s67_job_lock);if(!okay)return FALSE;
    if(after_dispatch){if(!finished || now-finished>=S67_ACK_TTL_MS)return FALSE;}
    else if(now-request->accepted>=(request->origin==S67_ORIGIN_PHYSICAL?S67_PHYSICAL_TOTAL_MS:S67_REQUEST_TTL_MS))return FALSE;
    if(request->origin==S67_ORIGIN_PHYSICAL) {
        if(!request->key_tick || request->accepted!=request->key_tick || request->diagnostic_serial ||
           request->diagnostic_session || GetForegroundWindow()!=request->window)return FALSE;
    } else if(request->origin==S67_ORIGIN_DIAGNOSTIC) {
        if(request->key_tick || request->diagnostic_session!=db_nonce || !InterlockedCompareExchange(&db_started,0,0))return FALSE;
        AcquireSRWLockShared(&db_lock);
        unsigned serial=request->diagnostic_serial;
        okay=serial && serial==db_active && serial<=db_count;
        if(okay){const DbRecord *r=&db_records[serial-1u];okay=r->accepted==request->accepted && r->generation==request->generation &&
            r->state==(after_dispatch?DB_DISPATCHED:DB_VALIDATING) &&
            r->op==(request->operation==S67_OPEN_CREDITS?DB_OPEN:DB_BACK);}
        ReleaseSRWLockShared(&db_lock);if(!okay)return FALSE;
    } else return FALSE;
    DbWindowPin pin={request->window,request->thread};
    return db_window_pin_current_with(db_window_api(),&pin) &&
        !InterlockedCompareExchange(&navigation_paused,0,0) && !InterlockedCompareExchange(&stop_requested,0,0) && !InterlockedCompareExchange(&db_stopping,0,0) &&
        request->generation==InterlockedCompareExchange(&pause_generation,0,0) &&
        (after_dispatch ? GetTickCount()-finished<S67_ACK_TTL_MS :
         GetTickCount()-request->accepted<(request->origin==S67_ORIGIN_PHYSICAL?S67_PHYSICAL_TOTAL_MS:S67_REQUEST_TTL_MS));
}
static BOOL s67_busy(void) {
    AcquireSRWLockShared(&s67_job_lock);BOOL busy=s67_job_live;ReleaseSRWLockShared(&s67_job_lock);
    return busy || s67_actor_pending()
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
        || s67t_busy()
#endif
        ;
}
static void s67_record_finish(unsigned serial,unsigned state,const char *reason) {
    unsigned observed=0,foreground=0;
    AcquireSRWLockExclusive(&db_lock);
    if(serial && serial==db_active && serial<=db_count){DbRecord *r=&db_records[serial-1u];r->state=state;r->reason=reason;r->changed=GetTickCount();
        observed=r->observed_phases;foreground=r->foreground_phases;db_active=0;}
    ReleaseSRWLockExclusive(&db_lock);
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
    /* Numeric evidence after the terminal result, never before native event. */
    if(observed){WCHAR line[128];if(swprintf(line,128,L"db67_diagnostic_result serial=%u state=%u observed=%u foreground=%u",
        serial,state,observed,foreground)>0)core_status(line);}
#else
    (void)observed;(void)foreground;
#endif
}
static void s67_finish(unsigned state,const char *reason,BOOL acknowledged) {
    S67Request request;AcquireSRWLockExclusive(&s67_job_lock);
    if(!s67_job_live){ReleaseSRWLockExclusive(&s67_job_lock);return;}
    request=s67_job_request;s67_job_live=s67_job_ack=FALSE;s67_job_finished=0;
    SecureZeroMemory(&s67_job_request,sizeof(s67_job_request));ReleaseSRWLockExclusive(&s67_job_lock);
    if(request.origin==S67_ORIGIN_DIAGNOSTIC)s67_record_finish(request.diagnostic_serial,state,reason);
    if(request.origin==S67_ORIGIN_PHYSICAL)s67_notice=acknowledged?(request.operation==S67_OPEN_CREDITS?1u:2u):3u;
    if(acknowledged){s67_announced=FALSE;s67_cached_valid=FALSE;}
    SecureZeroMemory(&request,sizeof(request));
}
static BOOL s67_refresh(BOOL allow_discovery) {
    if(s67_cached_valid) {
        s67_cached.menu_context=(unsigned)s67_read_menu(&s67_cached.menu,s67_cached.labels);
        if(s67_cached.menu_context!=CONTEXT_LOST) {
            if(!s67_surface_read(&s67_cached.menu,&s67_cached.surface)) {
                ZeroMemory(&s67_cached.surface,sizeof(s67_cached.surface));
                s67_cached.surface.view.state=s67_cached.surface.document.state=S67_UNRESOLVED;
            }
            s67_last_refresh=GetTickCount();return TRUE;
        }
        SecureZeroMemory(&s67_cached,sizeof(s67_cached));s67_cached_valid=FALSE;
    }
    if(!allow_discovery)return FALSE;
    s67_cached_valid=s67_discover(&s67_cached);s67_last_refresh=GetTickCount();return s67_cached_valid;
}
static BOOL s67_closed(const S67SurfaceNode *node){return node->state==S67_HIDDEN || node->state==S67_ABSENT;}
#include "db67_credits_ack.inc"
static void s67_receive_actor(void) {
    if(GetCurrentThreadId()!=db_worker_thread)return;
    S67ActorResult result={0};if(!s67_actor_poll(&result))return;
    AcquireSRWLockShared(&s67_job_lock);
    BOOL owned=s67_job_live && !s67_job_ack && result.serial==s67_job_request.serial && result.ticket==s67_job_request.ticket;
    S67Request request=s67_job_request;ReleaseSRWLockShared(&s67_job_lock);
    if(!owned){InterlockedExchange(&s67_actions_disabled,1);s67_finish(DB_REJECTED,"unexpected_actor_result",FALSE);return;}
    if(result.state!=S67_ACTOR_COMPLETED || !result.dispatched || result.native_phase!=2u) {
        /* A native fault or incomplete event pair permanently disables action
         * admission in both actor and broker. Public reading/navigation remain. */
        if(result.state==S67_ACTOR_FAULT || result.dispatched || result.native_phase)
            InterlockedExchange(&s67_actions_disabled,1);
        s67_finish(result.state==S67_ACTOR_TIMEOUT?DB_TIMEOUT:result.state==S67_ACTOR_CANCELLED?DB_CANCELLED:DB_REJECTED,
            result.reason?result.reason:(result.dispatched?"action_unconfirmed":"action_refused"),FALSE);return;
    }
    AcquireSRWLockExclusive(&s67_job_lock);s67_job_ack=TRUE;s67_job_finished=result.finished;ReleaseSRWLockExclusive(&s67_job_lock);
    if(request.origin==S67_ORIGIN_DIAGNOSTIC) {
        AcquireSRWLockExclusive(&db_lock);
        if(request.diagnostic_serial==db_active && db_active<=db_count){DbRecord *r=&db_records[db_active-1u];r->state=DB_DISPATCHED;r->reason="awaiting_gui";r->changed=GetTickCount();}
        ReleaseSRWLockExclusive(&db_lock);
    }
}
static void s67_ack_tick(void) {
    AcquireSRWLockShared(&s67_job_lock);BOOL waiting=s67_job_live && s67_job_ack;S67Request request=s67_job_request;DWORD finished=s67_job_finished;ReleaseSRWLockShared(&s67_job_lock);
    if(!waiting)return;
    if(GetTickCount()-finished>=S67_ACK_TTL_MS){s67_finish(DB_TIMEOUT,"gui_ack_timeout",FALSE);return;}
    if(!s67_request_fresh(&request,TRUE)){s67_finish(DB_CANCELLED,"cancelled_after_dispatch",FALSE);return;}
    S67Surface current={0};WCHAR labels[MENU_COUNT][64]={{0}};
    if(!s67_surface_read(&request.menu,&current))return;
    BOOL opening=request.operation==S67_OPEN_CREDITS;
    if(!s67_ack_node(&request.before.view,&current.view,opening) || !s67_ack_node(&request.before.document,&current.document,opening))return;
    if(s67_read_menu(&request.menu,labels)!=CONTEXT_MENU)return;
    SecureZeroMemory(labels,sizeof(labels));
    S67Surface final_surface={0};
    if(!s67_surface_read(&request.menu,&final_surface) || !s67_surface_same_identity(&current,&final_surface) ||
       !s67_ack_node(&request.before.view,&final_surface.view,opening) || !s67_ack_node(&request.before.document,&final_surface.document,opening) ||
       !s67_request_fresh(&request,TRUE))return;
    if(request.origin==S67_ORIGIN_DIAGNOSTIC)db_trace_foreground(request.diagnostic_serial,4u,request.window);
    s67_finish(DB_ACKED,"gui_confirmed",TRUE);
}
static BOOL s67_post(HMODULE self,unsigned origin,unsigned operation,unsigned diagnostic_serial,DWORD key_tick) {
    if(GetCurrentThreadId()!=db_worker_thread || s67_busy() || InterlockedCompareExchange(&s67_actions_disabled,0,0) || !s67_refresh(TRUE) ||
       s67_cached.menu_context!=CONTEXT_MENU || s67_next_serial==UINT32_MAX || s67_next_ticket==UINT64_MAX)return FALSE;
    S67Request request={0};request.origin=origin;request.operation=operation;request.diagnostic_serial=diagnostic_serial;
    request.generation=InterlockedCompareExchange(&pause_generation,0,0);
    if(origin==S67_ORIGIN_PHYSICAL){request.accepted=request.key_tick=key_tick;if(!key_tick || GetTickCount()-key_tick>=S67_PHYSICAL_TTL_MS)return FALSE;}
    else if(origin==S67_ORIGIN_DIAGNOSTIC) {
        AcquireSRWLockShared(&db_lock);
        BOOL known=diagnostic_serial && diagnostic_serial==db_active && diagnostic_serial<=db_count;
        if(known){const DbRecord *record=&db_records[diagnostic_serial-1u];request.accepted=record->accepted;request.generation=record->generation;known=record->state==DB_VALIDATING;}
        ReleaseSRWLockShared(&db_lock);if(!known)return FALSE;request.diagnostic_session=db_nonce;
    } else return FALSE;
    DbWindowPin pin={0};if(!db_window_pick_with(db_window_api(),&pin))return FALSE;
    request.window=pin.window;request.thread=pin.thread;request.menu=s67_cached.menu;request.before=s67_cached.surface;
    if(origin==S67_ORIGIN_PHYSICAL && GetForegroundWindow()!=pin.window)return FALSE;
    if(!s67_prepare_target(&s67_cached,operation,&request.target))return FALSE;
    if(operation==S67_OPEN_CREDITS && (!s67_closed(&request.before.view) || !s67_closed(&request.before.document)))return FALSE;
    if(operation==S67_BACK_CREDITS && (request.before.view.state!=S67_SHOWN || request.before.document.state!=S67_SHOWN))return FALSE;
    request.serial=++s67_next_serial;request.ticket=++s67_next_ticket;
    AcquireSRWLockExclusive(&s67_job_lock);s67_job_request=request;s67_job_live=TRUE;s67_job_ack=s67_job_cancelled=FALSE;s67_job_finished=0;ReleaseSRWLockExclusive(&s67_job_lock);
    s67_gate(FALSE,FALSE,NULL);
    if(origin==S67_ORIGIN_DIAGNOSTIC)db_trace_foreground(diagnostic_serial,1u,request.window);
    if(!s67_actor_post(self,&request)){s67_finish(DB_REJECTED,"actor_post_refused",FALSE);return FALSE;}
    return TRUE;
}
static BOOL s67_focus_fresh(unsigned serial,const DbRecord *expected,const DbWindowPin *pin) {
    if(InterlockedCompareExchange(&stop_requested,0,0) || InterlockedCompareExchange(&db_stopping,0,0) ||
       InterlockedCompareExchange(&navigation_paused,0,0) || expected->generation!=InterlockedCompareExchange(&pause_generation,0,0) ||
       GetTickCount()-expected->accepted>=S67_REQUEST_TTL_MS || s67_busy())return FALSE;
    AcquireSRWLockShared(&db_lock);
    BOOL okay=serial && serial==db_active && serial<=db_count && db_records[serial-1u].state==DB_VALIDATING &&
        db_records[serial-1u].op==DB_FOCUS && db_records[serial-1u].accepted==expected->accepted &&
        db_records[serial-1u].generation==expected->generation;
    ReleaseSRWLockShared(&db_lock);
    return okay && db_window_pin_current_with(db_window_api(),pin) &&
        !InterlockedCompareExchange(&stop_requested,0,0) && !InterlockedCompareExchange(&navigation_paused,0,0) && !InterlockedCompareExchange(&db_stopping,0,0) &&
        expected->generation==InterlockedCompareExchange(&pause_generation,0,0) && GetTickCount()-expected->accepted<S67_REQUEST_TTL_MS;
}
static void s67_diagnostic_tick(HMODULE self) {
    DbRecord record={0};unsigned serial=0;
    AcquireSRWLockExclusive(&db_lock);
    if(db_active && db_active<=db_count && db_records[db_active-1u].state==DB_QUEUED) {
        serial=db_active;db_records[serial-1u].state=DB_VALIDATING;db_records[serial-1u].reason="validating";
        db_records[serial-1u].changed=GetTickCount();record=db_records[serial-1u];
    }
    ReleaseSRWLockExclusive(&db_lock);if(!serial)return;
    if(InterlockedCompareExchange(&stop_requested,0,0) || InterlockedCompareExchange(&db_stopping,0,0)) {
        s67_record_finish(serial,DB_CANCELLED,"stopping");return;
    }
    if(InterlockedCompareExchange(&navigation_paused,0,0) || record.generation!=InterlockedCompareExchange(&pause_generation,0,0)) {
        s67_record_finish(serial,DB_CANCELLED,"paused");return;
    }
    if(GetTickCount()-record.accepted>=S67_REQUEST_TTL_MS){s67_record_finish(serial,DB_TIMEOUT,"request_expired");return;}
    if(s67_busy()){s67_record_finish(serial,DB_REJECTED,"busy");return;}
    if(record.op==DB_FOCUS) {
        DbWindowPin pin={0};
        if(!db_window_pick_with(db_window_api(),&pin) || !s67_focus_fresh(serial,&record,&pin)) {
            s67_record_finish(serial,DB_REJECTED,"game_window_unavailable");return;
        }
        /* One explicit OS foreground request; no input or automatic retry. */
        SetForegroundWindow(pin.window);
        BOOL okay=s67_focus_fresh(serial,&record,&pin) && GetForegroundWindow()==pin.window;
        s67_record_finish(serial,okay?DB_ACKED:DB_REJECTED,okay?"foreground_confirmed":"needs_user_focus");return;
    }
    unsigned operation=record.op==DB_OPEN?S67_OPEN_CREDITS:record.op==DB_BACK?S67_BACK_CREDITS:S67_OPERATION_NONE;
    if(!operation || !s67_post(self,S67_ORIGIN_DIAGNOSTIC,operation,serial,0))
        s67_record_finish(serial,DB_REJECTED,"public_surface_unavailable");
}
static unsigned s67_wire_state(unsigned state){return state==S67_HIDDEN?1u:state==S67_SHOWN?2u:0u;}
static void s67_publish_metadata(void) {
    DbMetadata value={0};S67Target target={0};DbWindowPin pin={0};
    value.paused=InterlockedCompareExchange(&navigation_paused,0,0)!=0;value.busy=s67_busy();
    if(db_window_pick_with(db_window_api(),&pin))value.focused=GetForegroundWindow()==pin.window;
    if(s67_refresh(TRUE)) {
        value.menu=s67_cached.menu_context==CONTEXT_MENU?2u:0u;
        value.view=s67_wire_state(s67_cached.surface.view.state);value.document=s67_wire_state(s67_cached.surface.document.state);
        unsigned operation=s67_cached.surface.view.state==S67_SHOWN && s67_cached.surface.document.state==S67_SHOWN?S67_BACK_CREDITS:S67_OPEN_CREDITS;
        value.ready=!value.paused && !value.busy && !InterlockedCompareExchange(&s67_actions_disabled,0,0) &&
            s67_cached.menu_context==CONTEXT_MENU && s67_prepare_target(&s67_cached,operation,&target);
    }
    SecureZeroMemory(&target,sizeof(target));value.sampled=GetTickCount();
    AcquireSRWLockExclusive(&db_lock);value.busy=value.busy || db_active!=0;db_metadata=value;ReleaseSRWLockExclusive(&db_lock);
    if(db_refresh_event)SetEvent(db_refresh_event);
}
static BOOL s67_speak(Speech *speech,const WCHAR *text) {
    return speech && speech->dll && speech->test && speech->speak && speech->cancel && say(speech,text);
}
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
static BOOL s67_private_speak(Speech *speech,const WCHAR *text){
    if(!speech || !speech->dll || !speech->test || !speech->cancel || !speech->speak || !own_window_foreground() ||
       speech->test()!=0 || speech->cancel()!=0 || !own_window_foreground())return FALSE;
    BOOL okay=speech->speak(text)==0;
    core_status(okay?L"db67_private_speech_accepted":L"db67_private_speech_refused");return okay;
}
static BOOL s67_private_present(Speech *speech,const WCHAR *text,unsigned notice){
    if(notice!=1 && notice!=2)return s67_private_speak(speech,text);
    WCHAR combined[MAX_TESTER_SPEECH+128];
    int n=swprintf(combined,MAX_TESTER_SPEECH+128,L"%ls %ls",notice==1?L"Twórcy otwarci.":L"Powrót do menu potwierdzony.",text);
    BOOL okay=n>0 && n<(int)(MAX_TESTER_SPEECH+128) && s67_private_speak(speech,combined);
    SecureZeroMemory(combined,sizeof(combined));return okay;
}
static void s67_menu_read_values(void){
    int previous=-1;if(s67_selection>=0 && (unsigned)s67_selection<s67_menu_values.entries.count)previous=(int)s67_menu_values.entries.ids[s67_selection];
    if(s67_menu_extras.panel && s67_menu_extras.panel!=s67_cached.menu.panel){
        ZeroMemory(&s67_menu_extras,sizeof(s67_menu_extras));s67_menu_extras_attempted=s67_menu_extras_valid=FALSE;}
    if(!s67_menu_extras_attempted){s67_menu_extras_attempted=TRUE;s67_menu_extras_valid=s67m_discover(&s67_cached,&s67_menu_extras);}
    S67MenuValues fresh={0};
    if(!s67_menu_extras_valid || !s67m_read(&s67_cached,&s67_menu_extras,&fresh)){
        s67_menu_extras_valid=FALSE;SecureZeroMemory(&fresh,sizeof(fresh));
        (void)menu_entries_build(&s67_cached.menu,FALSE,FALSE,FALSE,0,&fresh.entries);
    }
    SecureZeroMemory(&s67_menu_values,sizeof(s67_menu_values));s67_menu_values=fresh;SecureZeroMemory(&fresh,sizeof(fresh));
    s67_selection=menu_entries_reconcile(&s67_menu_values.entries,previous,s67_selection);
}
#endif
static void s67_present(Speech *speech,BOOL opening) {
    if(!s67_cached_valid || s67_cached.menu_context!=CONTEXT_MENU)return;
    BOOL credits=s67_cached.surface.view.state==S67_SHOWN && s67_cached.surface.document.state==S67_SHOWN;
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
    unsigned notice=s67_notice;s67_notice=0;
    if((notice==1 && !credits) || (notice==2 && credits))notice=0;
#endif
    WCHAR text[MAX_TESTER_SPEECH]={0};
    if(credits) {
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
        s67_menu_extras_attempted=s67_menu_extras_valid=FALSE;SecureZeroMemory(&s67_menu_values,sizeof(s67_menu_values));
        if(s67_credits_document_failed)return;
        if((s67_credits_document.lines.loaded && !s67c_current(&s67_cached.menu,&s67_credits_document)) ||
           (!s67_credits_document.lines.loaded && !s67c_load(&s67_cached,&s67_credits_document))){
            s67c_clear(&s67_credits_document);s67_credits_document_failed=TRUE;
            s67_private_present(speech,L"Nie można teraz odczytać dokumentu Twórców. Escape próbuje wrócić przez Wstecz.",notice);return;}
        if(!s67c_format(&s67_credits_document,opening,text))return;
#else
        S67Target back={0};
        if(!s67_prepare_target(&s67_cached,S67_BACK_CREDITS,&back))return;
        swprintf(text,512,L"%ls%ls. Przycisk. Enter lub Escape wraca do menu.",
            opening?L"Twórcy. W tym etapie dostępny jest Wstecz. ":L"",back.label);
        SecureZeroMemory(&back,sizeof(back));
#endif
    } else {
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
        s67c_clear(&s67_credits_document);s67_credits_document_failed=FALSE;
        s67_menu_read_values();
        if(s67_selection<0 || !s67m_format(&s67_menu_values,s67_cached.labels,(unsigned)s67_selection,opening,text))return;
#else
        if(!s67_cached.menu.count)return;
        if(s67_selection<0 || (unsigned)s67_selection>=s67_cached.menu.count)s67_selection=0;
        unsigned id=s67_cached.menu.order[s67_selection];if(!id || id>=MENU_COUNT || !s67_cached.labels[id][0])return;
        swprintf(text,512,L"%ls%ls. Przycisk, %u z %u.%ls",opening?L"Menu główne. ":L"",s67_cached.labels[id],
            (unsigned)s67_selection+1,s67_cached.menu.count,opening?L" Strzałki góra i dół zmieniają wybór. Home i End wybierają początek i koniec listy.":L"");
#endif
    }
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
    if(s67_private_present(speech,text,notice)){s67_announced=TRUE;s67_announced_credits=credits;}
#else
    if(s67_speak(speech,text)){s67_announced=TRUE;s67_announced_credits=credits;}
#endif
    SecureZeroMemory(text,sizeof(text));
}
static void s67_physical_tick(HMODULE self,Speech *speech) {
    BOOL foreground=own_window_foreground(),paused=InterlockedCompareExchange(&navigation_paused,0,0)!=0;
    LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    if(generation!=s67_seen_generation) {
        s67_seen_generation=generation;s67_announced=FALSE;s67_gate(FALSE,FALSE,NULL);
        if(foreground)s67_speak(speech,paused?L"Nawigacja EU5 wstrzymana.":L"Nawigacja EU5 wznowiona.");
    }
    if(!foreground || paused || s67_busy()){s67_gate(FALSE,FALSE,NULL);return;}
    if(!s67_cached_valid || GetTickCount()-s67_last_refresh>=100u || input_pending()) {
        if(!s67_refresh(TRUE)){s67_gate(FALSE,FALSE,NULL);return;}
    }
    if(s67_cached.menu_context!=CONTEXT_MENU){s67_gate(FALSE,FALSE,NULL);return;}
    DbWindowPin pin={0};
    if(!db_window_pick_with(db_window_api(),&pin) || GetForegroundWindow()!=pin.window ||
       !speech || !speech->test || speech->test()!=0){s67_gate(FALSE,FALSE,NULL);return;}
    BOOL credits=s67_cached.surface.view.state==S67_SHOWN && s67_cached.surface.document.state==S67_SHOWN;
    BOOL closed=s67_closed(&s67_cached.surface.view) && s67_closed(&s67_cached.surface.document);
    if(!credits && !closed){s67_gate(FALSE,FALSE,NULL);return;}
    s67_gate(TRUE,credits,pin.window);
    InputUnavailableSnapshot unavailable;
    if(input_unavailable_take(&unavailable)){s67_speak(speech,L"Nie można teraz potwierdzić działania przycisku.");return;}
    if(s67_notice){
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
        if(s67_notice==1 || s67_notice==2){s67_present(speech,TRUE);return;}
#endif
        unsigned notice=s67_notice;s67_notice=0;
        s67_speak(speech,notice==1?L"Twórcy otwarci.":notice==2?L"Powrót do menu potwierdzony.":L"Nie można potwierdzić działania. Nie ponawiam automatycznie.");}
    if(!s67_announced || credits!=s67_announced_credits){s67_present(speech,TRUE);return;}
    int action=take_input();if(!action)return;
    if(GetTickCount()-last_input_tick>=S67_PHYSICAL_TTL_MS)return;
    if(action==NAV_ACTIVATE || action==NAV_BACK) {
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
        if(credits && action==NAV_ACTIVATE && (!s67_credits_document.lines.loaded ||
           s67_credits_document.lines.selection<(int)s67_credits_document.lines.count)){
            s67_speak(speech,L"Ten wiersz nie wykonuje działania. End wybiera Wstecz.");return;}
#endif
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
        unsigned selected=s67_selection>=0 && (unsigned)s67_selection<s67_menu_values.entries.count?s67_menu_values.entries.ids[s67_selection]:UINT_MAX;
        if(!credits && action==NAV_ACTIVATE && (selected==MENU_ENTRY_VERSION_ID || selected==MENU_ENTRY_CHECKSUM_ID)){
            if(!s67_menu_extras_valid){s67_speak(speech,L"Nie można potwierdzić bieżącej wartości.");return;}
            const WCHAR *expected=selected==MENU_ENTRY_VERSION_ID?s67_menu_values.version:s67_menu_values.checksum;
            int copied=menu_copy_info(&s67_cached.menu,&s67_menu_extras.info,selected,expected,last_input_tick);
            s67_speak(speech,copied==CLIP_COPIED?L"Skopiowano do schowka.":L"Nie można teraz skopiować tej wartości.");return;
        }
        unsigned operation=credits?S67_BACK_CREDITS:action==NAV_ACTIVATE && selected==8?S67_OPEN_CREDITS:S67_OPERATION_NONE;
#else
        unsigned operation=credits?S67_BACK_CREDITS:
            action==NAV_ACTIVATE && s67_selection>=0 && (unsigned)s67_selection<s67_cached.menu.count &&
            s67_cached.menu.order[s67_selection]==8?S67_OPEN_CREDITS:S67_OPERATION_NONE;
#endif
        if(!operation){s67_speak(speech,L"W tym etapie dostępna jest tylko aktywacja Twórców i Wstecz.");return;}
        if(!s67_post(self,S67_ORIGIN_PHYSICAL,operation,0,last_input_tick))s67_speak(speech,L"Nie można teraz potwierdzić działania przycisku.");
        return;
    }
    if(!credits)s67_selection=move_selection(s67_selection,action,
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
        s67_menu_values.entries.count
#else
        s67_cached.menu.count
#endif
    );
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
    else if(s67_credits_document.lines.loaded)s67_credits_document.lines.selection=move_selection(
        s67_credits_document.lines.selection,action,credits_total(&s67_credits_document.lines));
#endif
    s67_present(speech,FALSE);
}
/* One iteration is also exercised by the isolated broker fixture. */
static void s67_step(HMODULE self,Speech *speech) {
    /* Exactly one result consumer; route completion before admitting work. */
    s67_receive_actor();s67_ack_tick();s67_diagnostic_tick(self);
    if(InterlockedExchange(&db_refresh_requested,0))s67_publish_metadata();
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
    if(s67t_tick(self,speech))return;
#endif
    s67_physical_tick(self,speech);
}
static BOOL s67_image_identity(void) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);IMAGE_DOS_HEADER dos;IMAGE_NT_HEADERS64 nt;
    return base && exact_game_hash() && read_exact(base,&dos,sizeof(dos)) && dos.e_magic==IMAGE_DOS_SIGNATURE &&
        dos.e_lfanew>0 && dos.e_lfanew<=0x10000 && read_exact(base+(unsigned)dos.e_lfanew,&nt,sizeof(nt)) &&
        nt.Signature==IMAGE_NT_SIGNATURE && nt.FileHeader.Machine==DB67_PE_MACHINE &&
        nt.FileHeader.TimeDateStamp==DB67_COFF_TIMESTAMP && nt.OptionalHeader.Magic==DB67_PE_OPTIONAL_MAGIC &&
        nt.OptionalHeader.SizeOfImage==DB67_SIZE_OF_IMAGE;
}
#ifndef EU5ACCESS_DB67_STAGE_SELFTEST
__declspec(dllexport) DWORD WINAPI EU5AccessAutoRun(void *unused) {
    HMODULE self=NULL;Speech speech={0};HANDLE key_thread=NULL;DWORD key_thread_id=0;DWORD result=0;(void)unused;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        (LPCWSTR)(uintptr_t)&EU5AccessAutoRun,&self) || !s67_image_identity())return 1;
    /* db_start pins the module before any IPC or stage hook can outlive us. */
    if(!db_start())return 2;
    (void)load_speech(self,&speech);
    s67_hook_started=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!s67_hook_started){result=3;goto cleanup;}
    key_thread=CreateThread(NULL,0,s67_input_thread,self,0,&key_thread_id);
    if(!key_thread || WaitForSingleObject(s67_hook_started,2000u)!=WAIT_OBJECT_0 || !s67_keyboard_hook){result=3;goto cleanup;}
    CloseHandle(s67_hook_started);s67_hook_started=NULL;
    core_status(L"Etap zgodności DB67: menu oraz Twórcy i Wstecz. Pozostałe akcje wyłączone.");
    while(!InterlockedCompareExchange(&stop_requested,0,0)) {
        s67_step(self,&speech);
        Sleep(25u);
    }
cleanup:
    InterlockedExchange(&stop_requested,1);s67_gate(FALSE,FALSE,NULL);
    s67t_stop();
    AcquireSRWLockExclusive(&s67_job_lock);s67_job_cancelled=TRUE;ReleaseSRWLockExclusive(&s67_job_lock);
    s67_actor_stop();s67_receive_actor();s67_finish(DB_CANCELLED,"stopping",FALSE);db_stop();
    BOOL key_stopped=!key_thread;
    if(key_thread){PostThreadMessageW(key_thread_id,WM_QUIT,0,0);key_stopped=WaitForSingleObject(key_thread,2000u)==WAIT_OBJECT_0;
        if(key_stopped)CloseHandle(key_thread);}
    if(key_stopped && s67_hook_started){CloseHandle(s67_hook_started);s67_hook_started=NULL;}
    if(speech.dll)FreeLibrary(speech.dll);
    s67c_clear(&s67_credits_document);
    SecureZeroMemory(&s67_menu_values,sizeof(s67_menu_values));
    SecureZeroMemory(&s67_cached,sizeof(s67_cached));return result;
}
#endif

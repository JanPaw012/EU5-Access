#ifndef EU5ACCESS_MAP_CONTROLLER
#define EU5ACCESS_MAP_CONTROLLER
#include "map_popup_diagnostic.inc"
#ifndef MAP_COUNTRY_UI_TEST_STUB
#include "map_country_ui.inc"
#endif
#ifndef MAP_WORKSPACE_TEST_STUB
#include "map_workspace.inc"
#endif
#include "map_rules_controller.inc"
#ifndef MAP_LOBBY_EXTRA_CONTROLLER_TEST_STUB
#include "map_lobby_extra_controller.inc"
#endif
#ifndef MAP_LOBBY_SORT_CONTROLLER_TEST_STUB
#include "map_lobby_sort_controller.inc"
#include "map_lobby_sort_refresh.inc"
#endif
/* Trzy pozycje własnej prezentacji lobby. Strzałki nie zmieniają gry.
 * Dokumenty są na heap: pełny NgLobbyProof zawiera duże, ograniczone listy.
 * Menu występuje wyłącznie przy końcowym ACK świeżego powrotu do frontendu.
 */
#define MP_READ_NOTICE_MS 500u
#define MP_READ_RECOVERY_MS 1500u
/* Speech scheduling only. Failed proofs still disable input immediately;
 * a successful proof is never inferred from the notice state. */
typedef struct MpReadNotice {
    DWORD failed_tick,recovery_tick;
    BOOL failed,recovering,said;
    unsigned step,ready_step;
} MpReadNotice;
typedef struct MapUi {
    MapDocument *document,*scratch,*confirm_document;
    int selection;
    BOOL announced,unreadable,confirmation,pending,awaiting,awaiting_menu,awaiting_modal,modal_notice;
    MpReadNotice read_notice;
    BOOL list_open_intent;
    BOOL list_close_action,list_exit_intent;
    int list_exit_action;
    LONG list_exit_generation;
    ULONG_PTR list_close_serial;
    unsigned pending_kind;
    DWORD deadline,confirm_deadline;
    MpCountryUi countries;
    MpWorkspace workspace;
    MgrUi rules;
    MleUi extra;
    MlsUi sort;
} MapUi;
static BOOL mp_same_owner(const MapDocument *,const MapDocument *);
/* Worker-only, bounded numeric evidence from the existing read result.
 * No additional GUI/source proof is performed and no input is retained. */
#define MP_READ_DIAGNOSTIC_LIMIT 24u
enum {MP_READ_DIAG_FAILURE=1,MP_READ_DIAG_WARNING,MP_READ_DIAG_RECOVERED};
static unsigned mp_read_diagnostic_lines;
static int mp_diag_raw_read(void *opaque,uintptr_t at,void *out,size_t size) {
    SIZE_T got=0;(void)opaque;
    return ReadProcessMemory(GetCurrentProcess(),(LPCVOID)at,out,size,&got) && got==size;
}
static void mp_read_popup_diagnostic(unsigned event,const MpPopupDiagnostic *d) {
    if(!d || !d->clause)return;
    WCHAR reason[384]={0};
    int length=swprintf(reason,384,L"map_popup_diagnostic event=%u sample=%u clause=%u node=%u child=%u known=%u root_flags=%x special_flags=%x window_flags=%x modal_count=%u popup_count=%u popup_capacity=%u other_index=%u other_count=%u candidate=%u",
        event,d->sample,d->clause,d->node,d->child,d->known,d->root_flags,d->special_flags,
        d->window_flags,d->modal_count,d->popup_count,d->popup_capacity,d->other_index,d->other_count,d->candidate);
    if(length>0 && length<384)activation_log(reason,NULL,NULL,(int)event);
    if(d->clause==MP_POPUP_DIAG_NODE_NAME && d->window) {
        LwdSample widget={0};lwd_sample(mp_diag_raw_read,NULL,d->window,0,&widget);
        int n=swprintf(reason,384,
            L"map_popup_identity v=2 event=%u state=%u window=%llx origin=%llx name_known=%u name_length=%u name_id=%llx count=%u vt=%llx parent=%llx context=%llx",
            event,widget.state,(unsigned long long)d->window,(unsigned long long)d->origin,
            widget.name_known,widget.name_length,(unsigned long long)widget.name_id,widget.count,
            (unsigned long long)widget.node[0].vt,(unsigned long long)widget.node[0].parent,
            (unsigned long long)widget.node[0].context);
        if(n>0 && n<384)activation_log(reason,NULL,NULL,(int)event);
        for(unsigned i=0;i<widget.count;++i) {
            const LwdNode *node=&widget.node[i];
            n=swprintf(reason,384,L"map_popup_node v=2 event=%u window=%llx index=%u at=%llx vt=%llx context=%llx parent=%llx flags=%x",
                event,(unsigned long long)d->window,i,(unsigned long long)node->at,(unsigned long long)node->vt,
                (unsigned long long)node->context,(unsigned long long)node->parent,node->flags);
            if(n>0 && n<384)activation_log(reason,NULL,NULL,(int)event);
        }
    }
}
static void mp_read_diagnostic(unsigned event,const MapDocument *fresh,BOOL committed_loaded,
                               BOOL same_owner,BOOL snapshot_ok,unsigned surface_stage,
                               DWORD failed_age,BOOL notice_said,const MpPopupDiagnostic *popup) {
    if(mp_read_diagnostic_lines>=MP_READ_DIAGNOSTIC_LIMIT)return;
    WCHAR reason[384]={0};
    int length=swprintf(reason,384,L"map_read_diagnostic event=%u committed_document_loaded=%u snapshot_ok=%u surface_failure_stage=%u vars_known=%u vars_selected=%u list_known=%u list_visible=%u same_owner=%u failed_age_ms=%lu notice_said=%u",
        event,(unsigned)!!committed_loaded,(unsigned)!!snapshot_ok,surface_stage,
        (unsigned)!!(fresh && fresh->vars.known),(unsigned)!!(fresh && fresh->vars.selected),
        (unsigned)!!(fresh && fresh->list_known),(unsigned)!!(fresh && fresh->list_visible),
        (unsigned)!!same_owner,(unsigned long)failed_age,(unsigned)!!notice_said);
    if(length>0 && length<384){
        ++mp_read_diagnostic_lines;activation_log(reason,NULL,NULL,(int)event);
        if(snapshot_ok && surface_stage==MP_SURFACE_POPUP)mp_read_popup_diagnostic(event,popup);
    }
}
static void mp_read_notice_unready(MapUi *ui,Speech *speech,const WCHAR *text,
                                   const MapDocument *fresh,BOOL snapshot_ok,unsigned surface_stage) {
    MpReadNotice *n=&ui->read_notice;
    MpPopupDiagnostic popup={0};
    if(snapshot_ok && surface_stage==MP_SURFACE_POPUP)popup=mp_surface_popup_failure;
    if(!own_window_foreground() || InterlockedCompareExchange(&navigation_paused,0,0)) {
        ZeroMemory(n,sizeof(*n));return;
    }
    DWORD now=GetTickCount();BOOL first=!n->failed,said_before=n->said;n->recovering=FALSE;
    BOOL committed=ui->document && ui->document->loaded;
    BOOL same=committed && snapshot_ok && fresh && mp_same_owner(ui->document,fresh);
    BOOL initially_unready=!committed || (snapshot_ok && fresh && !same);
    if(!n->failed){n->failed=TRUE;n->failed_tick=now;}
    if(!n->said && now-n->failed_tick>=MP_READ_NOTICE_MS && own_window_foreground() &&
       !InterlockedCompareExchange(&navigation_paused,0,0))
        n->said=ca_say(speech,initially_unready?
            L"Oczekuję na potwierdzenie kontrolek wyboru państwa. Nawigacja jeszcze niedostępna.":text);
    if(first || (!said_before && n->said)) {
        if(first)mp_read_diagnostic(MP_READ_DIAG_FAILURE,fresh,committed,same,snapshot_ok,
            surface_stage,now-n->failed_tick,n->said,&popup);
        if(!said_before && n->said)mp_read_diagnostic(MP_READ_DIAG_WARNING,fresh,committed,same,snapshot_ok,
            surface_stage,now-n->failed_tick,n->said,&popup);
    }
}
static void mp_read_notice_ready(MapUi *ui,const MapDocument *fresh,BOOL committed_loaded,BOOL same_owner) {
    MpReadNotice *n=&ui->read_notice;BOOL recovered=n->failed,said_before=n->said;DWORD failed_tick=n->failed_tick;
    n->failed=FALSE;n->failed_tick=0;
    if(!n->said) {
        if(recovered)mp_read_diagnostic(MP_READ_DIAG_RECOVERED,fresh,committed_loaded,same_owner,TRUE,
            MP_SURFACE_OK,GetTickCount()-failed_tick,said_before,NULL);
        return;
    }
    DWORD now=GetTickCount();
    /* An intervening step owned by another panel/action supplies no map
     * proof and cannot count towards a continuous speech-recovery episode. */
    if(!n->recovering || n->ready_step+1u!=n->step) {
        n->recovering=TRUE;n->recovery_tick=now;
    } else if(now-n->recovery_tick>=MP_READ_RECOVERY_MS)ZeroMemory(n,sizeof(*n));
    n->ready_step=n->step;
    if(recovered)mp_read_diagnostic(MP_READ_DIAG_RECOVERED,fresh,committed_loaded,same_owner,TRUE,
        MP_SURFACE_OK,now-failed_tick,said_before,NULL);
}
static void mp_disarm(MapUi *ui) {
    if(!ui) return;
    ui->confirmation=FALSE;ui->confirm_deadline=0;
    if(ui->confirm_document) SecureZeroMemory(ui->confirm_document,sizeof(*ui->confirm_document));
}
static void mp_invalidate(MapUi *ui) {
    if(!ui) return;
    ui->announced=FALSE;ui->unreadable=FALSE;ui->modal_notice=FALSE;
    ZeroMemory(&ui->read_notice,sizeof(ui->read_notice));
    /* Pauza/fokus unieważnia tylko zamiar otwarcia drzewa, nie własność
     * wysłanego żądania ani odbiór jego wyniku. */
    ui->list_open_intent=FALSE;ui->list_exit_intent=FALSE;
    mpc_ui_exit_clear(&ui->countries);mp_disarm(ui);
    mgr_ui_invalidate(&ui->rules);
    mle_ui_invalidate(&ui->extra);
    mls_ui_invalidate(&ui->sort,&ui->countries);
    mpc_ui_suspend(&ui->countries);
    mpw_invalidate(&ui->workspace);
}
static void mp_clear(MapUi *ui) {
    if(!ui) return;
    mls_ui_clear(&ui->sort,&ui->countries);
    if(ui->sort.pending)return;
    mle_ui_clear(&ui->extra);
    if(ui->extra.pending)return;
    mgr_ui_clear(&ui->rules);
    if(mgr_ui_owned(&ui->rules)) return;
    mpc_ui_clear(&ui->countries);
    if(mpc_ui_owned(&ui->countries))return; /* Cancelled filter labels still own their source. */
    mpw_clear(&ui->workspace);
    MapDocument *owned[3]={ui->document,ui->scratch,ui->confirm_document};
    for(unsigned i=0;i<3;++i) if(owned[i]) {
        SecureZeroMemory(owned[i],sizeof(*owned[i]));HeapFree(GetProcessHeap(),0,owned[i]);
    }
    SecureZeroMemory(ui,sizeof(*ui));
}
static BOOL mp_storage(MapUi *ui) {
    if(!ui->document) ui->document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->document));
    if(!ui->scratch) ui->scratch=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->scratch));
    return ui->document && ui->scratch;
}
static BOOL mp_same_owner(const MapDocument *a,const MapDocument *b) {
    if(!a || !b || !a->loaded || !b->loaded || a->count!=MP_ITEM_COUNT || b->count!=MP_ITEM_COUNT) return FALSE;
    const NgLobbyProof *x=&a->layout.proof,*y=&b->layout.proof;
    return !memcmp(&x->session,&y->session,sizeof(x->session)) &&
        x->model==y->model && x->model_vtable==y->model_vtable && x->model_secondary==y->model_secondary &&
        x->handler_backlink==y->handler_backlink && x->owner==y->owner && x->layer==y->layer &&
        x->root==y->root && x->context==y->context && x->type==y->type && x->data==y->data &&
        x->record==y->record && x->records.array==y->records.array && x->records.count==y->records.count &&
        x->records.capacity==y->records.capacity && x->tag==y->tag && x->supplied==y->supplied &&
        !memcmp(x->record_type,y->record_type,sizeof(x->record_type)) &&
        a->layout.back==b->layout.back && a->layout.back_outer==b->layout.back_outer &&
        a->layout.tab==b->layout.tab && a->layout.tab_outer==b->layout.tab_outer &&
        a->vars.model==b->vars.model && a->vars.record==b->vars.record &&
        a->vars.vtable==b->vars.vtable && a->vars.type==b->vars.type;
}
static void mp_result(MapUi *ui,int *result,Speech *speech) {
    if(ui && result && mls_ui_result(&ui->sort,&ui->countries,result,speech))return;
#ifdef EU5ACCESS_MAP_RULES_PRESET_CONTROLLER
    if(ui && result && mrw_ui_result(result,speech))return;
#endif
    if(ui && result && mle_ui_result(&ui->extra,result,speech))return;
#ifdef EU5ACCESS_RULES_FULL_UI
    if(ui && result && mre_ui_result(result,speech))return;
#endif
    if(ui && result && ui->rules.pending) {mgr_ui_result(&ui->rules,result,speech);return;}
    if(ui && result && ui->workspace.pending) {mpw_result(&ui->workspace,result,speech);return;}
    if(ui && result && ui->countries.pending) {mpc_ui_result(&ui->countries,ui->document,result);return;}
    if(!ui || !result || !ui->pending || !*result) return;
    int code=*result;*result=0;ui->pending=FALSE;mp_disarm(ui);
    if(ui->list_close_action) {
        /* The key owns the original ACK deadline, including transport time.
         * A cancelled handoff still drains its native result exactly once. */
        if(code==ACT_MENU_DISPATCHED) {ui->awaiting=TRUE;return;}
        ui->list_close_action=FALSE;ui->list_exit_intent=FALSE;
        BOOL said=ca_say(speech,code==ACT_OCCLUDED?L"Nie opuszczono listy krajów: jej przełącznik jest zasłonięty.":
            code==ACT_DISABLED?L"Nie opuszczono listy krajów: jej przełącznik jest nieaktywny.":
            L"Nie potwierdzono zamknięcia listy krajów. Pozostajesz na liście; akcji nie ponawiam automatycznie.");
        ui->countries.announced=said;ui->workspace.announced=said;
        return;
    }
    if(code==ACT_MENU_DISPATCHED) {ui->awaiting=TRUE;ui->deadline=GetTickCount()+8000u;}
    else {
        ui->announced=FALSE;ui->list_open_intent=FALSE;
        ca_say(speech,code==ACT_EXPIRED?L"Nie wykonano akcji mapy. Zmienił się fokus lub stan lobby.":
            code==ACT_OCCLUDED?L"Kontrolka mapy jest zasłonięta.":
            code==ACT_DISABLED?L"Kontrolka mapy jest nieaktywna.":
            code==ACT_FAULT?L"Błąd wywołania. Aktywacja wyłączona do następnego startu gry.":
            L"Nie potwierdzono tożsamości i aktywności kontrolki mapy.");
    }
}
/* Called only after the physical panel is freshly known closed. Cached OPEN
 * members/captions cannot authorize a CLOSED panel. Commit only the complete
 * provisional source, or an empty view when that pure read was unavailable. */
static void mp_list_exit_handoff(MapUi *ui,int action,MpCountryUi *next) {
    mpc_ui_exit_source_commit(&ui->countries,next);
    mpw_invalidate(&ui->workspace);
    mpwo_forget_cache(&ui->workspace);
    if(ui->workspace.document)SecureZeroMemory(ui->workspace.document,sizeof(*ui->workspace.document));
    ui->workspace.area=MPW_TREE;
    if(action==NAV_BACK) {
        ui->workspace.area=MPW_BUTTONS;ui->workspace.button_position=MPW_BUTTON_LIST;
        ui->workspace.announced=FALSE;ui->workspace.changed=TRUE;
    } else mpw_area(&ui->workspace,action);
    ui->announced=FALSE;mp_disarm(ui);mle_ui_disarm(&ui->extra);
}
static BOOL mp_list_exit_finish(MapUi *ui,const MapDocument *closed,int action,
                                ULONG_PTR serial,LONG generation,DWORD deadline) {
    MpCountryUi *next=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*next));
    BOOL source_ready=next && mpc_ui_exit_source_prepare(next,closed);
    BOOL valid=(serial?mpl_close_confirmed(closed,serial):mpl_closed_ready(closed)) &&
        own_window_foreground() && !InterlockedCompareExchange(&navigation_paused,0,0) &&
        generation==InterlockedCompareExchange(&pause_generation,0,0) &&
        (LONG)(GetTickCount()-deadline)<0;
    if(valid) {
        *ui->document=*closed;mp_list_exit_handoff(ui,action,next);
        activation_log(L"map_list_closed_source",NULL,NULL,source_ready?1:0);
    }
    if(next) {mpc_ui_clear(next);HeapFree(GetProcessHeap(),0,next);}
    return valid;
}
static void mp_list_exit_refuse(MapUi *ui,Speech *speech,const WCHAR *message) {
    /* The stable failed List must not interrupt this concrete refusal on the
     * next tick with its generic source warning. No action is retained. */
    BOOL said=ca_say(speech,message);
    ui->countries.announced=said;ui->workspace.announced=said;
}
static void mp_list_exit_request(MapUi *ui,HMODULE self,Speech *speech) {
    int action=ui->countries.exit_action;DWORD tick=ui->countries.exit_tick;
    LONG generation=ui->countries.exit_generation;
    mpc_ui_exit_clear(&ui->countries);gate_input(FALSE);
    if((action!=NAV_AREA_NEXT && action!=NAV_AREA_PREV && action!=NAV_BACK) ||
       !own_window_foreground() || InterlockedCompareExchange(&navigation_paused,0,0) ||
       generation!=InterlockedCompareExchange(&pause_generation,0,0) || GetTickCount()-tick>=300u ||
       ui->pending || mpc_ui_owned(&ui->countries) || ui->workspace.pending ||
       !ui->document || !mp_document_current(ui->document)) {
        ca_say(speech,L"Nie opuszczono listy krajów: żądanie wygasło lub trwa inna operacja. Akcji nie ponawiam automatycznie.");return;
    }
    /* An earlier/native close may already have happened. Leaving that panel
     * is a local read-only handoff, independent of stale OPEN source data.
     * A new complete source still owes its own read and final CLOSED proof. */
    if(ui->document->list_known && !ui->document->list_visible) {
        if(mpl_closed_ready(ui->document) &&
           mp_list_exit_finish(ui,ui->document,action,0,generation,tick+8000u))return;
        mp_list_exit_refuse(ui,speech,L"Nie potwierdzono zamkniętej listy i powrotu do lobby. Akcji nie ponawiam automatycznie.");return;
    }
    ULONG_PTR serial=0;
    if(!request_mpl_close(self,ui->document,tick,generation,&serial)) {
        mp_list_exit_refuse(ui,speech,L"Nie potwierdzono żądania zamknięcia rzeczywistej listy krajów. Pozostajesz na liście; akcji nie ponawiam automatycznie.");return;
    }
    mp_disarm(ui);mle_ui_disarm(&ui->extra);mpw_start_disarm(&ui->workspace);
    ui->pending=TRUE;ui->pending_kind=MP_LIST;ui->list_close_action=TRUE;
    ui->list_exit_intent=TRUE;ui->list_exit_action=action;ui->list_exit_generation=generation;
    ui->list_close_serial=serial;ui->deadline=tick+8000u;
}
static BOOL mp_confirm_back(MapUi *ui,const MapDocument *doc,Speech *speech) {
    DWORD now=GetTickCount();
    if(ui->confirmation && ui->confirm_document && (LONG)(now-ui->confirm_deadline)<0 &&
       !memcmp(ui->confirm_document,doc,sizeof(*doc))) {mp_disarm(ui);return TRUE;}
    mp_disarm(ui);
    if(!ui->confirm_document) ui->confirm_document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));
    if(!ui->confirm_document) {
        ca_say(speech,L"Nie udało się przygotować potwierdzenia powrotu. Akcja nie została wykonana.");return FALSE;
    }
    *ui->confirm_document=*doc;ui->confirm_deadline=now+15000u;
    ui->confirmation=ca_say(speech,L"Powrót do menu głównego. Naciśnij drugi Enter w ciągu 15 sekund. Gra może wyświetlić osobne potwierdzenie; nie zaakceptuję go automatycznie.");
    return FALSE;
}
static BOOL mp_speak_position(MapUi *ui,Speech *speech,BOOL opening) {
    WCHAR text[MAX_TESTER_SPEECH]={0},message[MAX_TESTER_SPEECH]={0};BOOL spoken=FALSE;
    ui->unreadable=!mp_format(ui->document,(unsigned)ui->selection,text);
    if(!ui->unreadable) {
        if(opening) {
            int n=swprintf(message,MAX_TESTER_SPEECH,L"Wybór kraju na mapie. Góra i Dół zmieniają pozycję, Home początek, End Wstecz. Enter aktywuje wybraną kontrolkę. %ls",text);
            if(n>0 && n<(int)MAX_TESTER_SPEECH) spoken=ca_say(speech,message);else ui->unreadable=TRUE;
        } else spoken=ca_say(speech,text);
    }
    if(ui->unreadable) {
        mp_disarm(ui);
        spoken=ca_say(speech,L"Nie udało się odczytać tej pozycji mapy. Strzałki wybierają inne pozycje; Enter na nieodczytanej pozycji jest wstrzymany. Escape objaśnia przycisk Wstecz.");
    }
    SecureZeroMemory(text,sizeof(text));SecureZeroMemory(message,sizeof(message));return spoken;
}
static BOOL mp_frontend_observed(MapUi *ui,BOOL *returned_frontend) {
    ui->awaiting=FALSE;ui->awaiting_modal=FALSE;ui->awaiting_menu=TRUE;mp_invalidate(ui);
    *returned_frontend=TRUE;return FALSE;
}
static BOOL mp_menu_return(MapUi *ui,const Menu *menu,Speech *speech) {
    if(!ui || !ui->awaiting_menu || !ng_frontend_identity() || !lg_menu_return(menu)) return FALSE;
    BOOL spoken=ca_say(speech,L"Wrócono z mapy wyboru kraju do menu głównego. Menu ponownie dostępne.");
    activation_log(L"map_back_menu_recognized",NULL,NULL,1);mp_clear(ui);return spoken;
}
static BOOL mp_step(MapUi *ui,HMODULE self,Speech *speech,BOOL *returned_frontend) {
    ++ui->read_notice.step;
    *returned_frontend=FALSE;
    BOOL sort_owned=mls_ui_step(&ui->sort,self,&ui->countries,speech);
    if(ui->sort.invalidate_cache) {
        ui->sort.invalidate_cache=FALSE;mpc_ui_sort_invalidate(&ui->countries);
        mpw_invalidate(&ui->workspace);mpwo_forget_cache(&ui->workspace);
        if(ui->workspace.document)SecureZeroMemory(ui->workspace.document,sizeof(*ui->workspace.document));
    }
    if(ui->sort.changed) {
        if(!mls_ui_refresh(&ui->sort,&ui->countries,speech)) {
            ui->sort.open=FALSE;ui->sort.closed=TRUE;mpc_ui_sort_invalidate(&ui->countries);
            ca_say(speech,L"Nie potwierdzono nowej listy po sortowaniu. Zamknij i otwórz Listę krajów, aby odczytać ją ponownie. Akcji nie ponawiam automatycznie.");
        }
    }
    if(ui->sort.closed) {
        ui->sort.closed=FALSE;ui->workspace.area=MPW_TREE;
        ui->workspace.announced=FALSE;ui->countries.announced=FALSE;
    }
    if(sort_owned)return TRUE;
    if(mle_ui_step(&ui->extra,speech)) {
        if(ui->extra.changed) {
            mpw_invalidate(&ui->workspace);mpwo_forget_cache(&ui->workspace);
            if(ui->workspace.document)SecureZeroMemory(ui->workspace.document,sizeof(*ui->workspace.document));
        }
        return TRUE;
    }
    if(mgr_ui_step(&ui->rules,self,speech)) return TRUE;
    if(ui->rules.returned) {
        ui->rules.returned=FALSE;mp_invalidate(ui);
        /* The real close event clears tab; do not leave the old virtual tree
         * marked open, and do not silently toggle the native list again. */
        ui->countries.open=FALSE;ui->workspace.area=MPW_BUTTONS;
        ui->workspace.button_position=MPW_BUTTON_RULES;ui->workspace.announced=FALSE;
    }
    if(ui->pending || ui->countries.pending || ui->workspace.pending) {
        if(!own_window_foreground()) mp_invalidate(ui);
        /* Read-only overview may change its local area while pending.
         * List naming must refuse an exit until drain: leaving now would
         * need another native action, not a delayed replay of the key. */
        if(!ui->pending && !ui->countries.pending && ui->workspace.pending &&
           ui->workspace.pending_overview && own_window_foreground()) {
            (void)mpw_overview_input(&ui->workspace,speech);
            if(ui->workspace.changed) mp_disarm(ui);
        } else if(!ui->pending && !ui->workspace.pending && ui->countries.pending &&
           ui->countries.naming && own_window_foreground() && ui->document) {
            (void)mpc_ui_step(&ui->countries,self,ui->document,speech);
            /* No stored handoff may survive a resident naming owner. */
            mpc_ui_exit_clear(&ui->countries);
        } else gate_input(FALSE);
        return TRUE;
    }
    /* Nie zagarniać rediscovery nowego menu ani ponownie resetować terminów
     * workera. Sygnał powrotu jest jednorazowy w mp_frontend_observed;
     * końcowy ACK nadal czeka na świeże menu, bez odczytu starego lobby. */
    if(ui->awaiting_menu) {gate_input(FALSE);return FALSE;}
    if(!own_window_foreground()) {gate_input(FALSE);mp_invalidate(ui);return TRUE;}
    if(mpw_start_step(&ui->workspace,speech)) return TRUE;
    if(ui->awaiting_modal) {
        gate_input(FALSE);unsigned state=mp_return_state(ui->document);
        if(state==1u) return mp_frontend_observed(ui,returned_frontend);
        if(state==2u) {
            if(!ui->modal_notice) ui->modal_notice=ca_say(speech,L"Gra otworzyła osobne potwierdzenie powrotu do menu. Obsługa tego okna jest jeszcze przygotowywana. Niczego nie zaakceptowano automatycznie.");
            return TRUE;
        }
        if(!mp_storage(ui) || !mp_snapshot(ui->scratch) || !mp_same_owner(ui->document,ui->scratch) ||
           !mp_surface_ready(ui->scratch,MP_BACK)) return TRUE;
        ui->awaiting_modal=FALSE;ui->modal_notice=FALSE;mp_invalidate(ui);
        ca_say(speech,L"Potwierdzenie powrotu zamknięte. Lobby wyboru kraju nadal jest otwarte.");
    }
    if(ui->awaiting) {
        gate_input(FALSE);
        if(ui->list_close_action) {
            if(!ui->list_exit_intent || ui->list_exit_generation!=InterlockedCompareExchange(&pause_generation,0,0) ||
               (LONG)(GetTickCount()-ui->deadline)>=0) {
                ui->awaiting=FALSE;ui->list_close_action=FALSE;ui->list_exit_intent=FALSE;
                mp_list_exit_refuse(ui,speech,L"Nie potwierdzono zamknięcia listy krajów i przejścia do wybranego obszaru. Akcji nie ponawiam automatycznie.");return TRUE;
            }
            if(mp_storage(ui) && mp_snapshot(ui->scratch) &&
               mpl_close_identity_same(ui->document,ui->scratch) &&
               mpl_close_confirmed(ui->scratch,ui->list_close_serial) &&
               ui->list_exit_intent && own_window_foreground() &&
               !InterlockedCompareExchange(&navigation_paused,0,0) &&
               ui->list_exit_generation==InterlockedCompareExchange(&pause_generation,0,0) &&
               (LONG)(GetTickCount()-ui->deadline)<0 &&
               mp_list_exit_finish(ui,ui->scratch,ui->list_exit_action,ui->list_close_serial,
                   ui->list_exit_generation,ui->deadline)) {
                int action=ui->list_exit_action;
                ui->awaiting=FALSE;ui->list_close_action=FALSE;ui->list_exit_intent=FALSE;
                activation_log(L"map_list_close_confirmed",NULL,NULL,action);
            }
            return TRUE;
        }
        if(ui->pending_kind==MP_BACK) {
            unsigned state=mp_return_state(ui->document);
            if(state==1u) return mp_frontend_observed(ui,returned_frontend);
            if(state==2u) {
                ui->awaiting=FALSE;ui->awaiting_modal=TRUE;mp_invalidate(ui);
                ui->modal_notice=ca_say(speech,L"Gra otworzyła osobne potwierdzenie powrotu do menu. Obsługa tego okna jest jeszcze przygotowywana. Niczego nie zaakceptowano automatycznie.");
                return TRUE;
            }
        } else if(ui->pending_kind==MP_LIST) {
            if(!ui->list_open_intent) {
                ui->awaiting=FALSE;mp_invalidate(ui);
                ca_say(speech,L"Przerwano otwarcie listy krajów. Wybierz Listę krajów i naciśnij Enter ponownie; nie ponawiam przełączenia panelu automatycznie.");
                return TRUE;
            }
            /* Termin poprzedza nawet poprawny późny stan. Powrót fokusu
             * nie może uruchomić drzewa po zakończeniu własnej próby. */
            if((LONG)(GetTickCount()-ui->deadline)>=0) {
                ui->awaiting=FALSE;mp_invalidate(ui);
                ca_say(speech,L"Nie potwierdzono otwarcia listy i gotowości źródła krajów. Nie ponawiam akcji automatycznie.");
                activation_log(L"map_confirmation_timeout",NULL,NULL,0);return TRUE;
            }
            if(ui->document && ui->document->list_known && !ui->document->list_visible && mp_storage(ui) &&
               mp_snapshot(ui->scratch) && ui->scratch->list_known && ui->scratch->list_visible &&
               mp_same_owner(ui->document,ui->scratch) &&
               ui->scratch->layout.list==ui->document->layout.list &&
               ui->scratch->layout.list_container==ui->document->layout.list_container &&
               mp_read_surface_ready(ui->scratch,MP_BACK) && mp_country_source_ready(ui->scratch)) {
                ui->awaiting=FALSE;*ui->document=*ui->scratch;mp_invalidate(ui);
                activation_log(L"map_list_visibility_confirmed",NULL,NULL,1);
                /* Invalidate musi poprzedzać budowanie. Loader ponownie
                 * sprawdza pełne źródło; odmowa pozostawia kontrolki mapy. */
                (void)mpc_ui_open(&ui->countries,ui->document,speech);
                return TRUE;
            }
            return TRUE;
        }
        if((LONG)(GetTickCount()-ui->deadline)<0) return TRUE;
        ui->awaiting=FALSE;mp_invalidate(ui);
        ca_say(speech,L"Nie potwierdzono wyniku akcji mapy. Nie ponawiam jej automatycznie.");
        activation_log(L"map_confirmation_timeout",NULL,NULL,0);return TRUE;
    }
    if(!mp_storage(ui) || !mp_snapshot(ui->scratch)) {
        if(!ui->document || !ui->document->loaded) {mp_clear(ui);return FALSE;}
        gate_input(FALSE);mp_disarm(ui);ui->announced=FALSE;
        if(mp_return_state(ui->document)==1u) return mp_frontend_observed(ui,returned_frontend);
        mp_read_notice_unready(ui,speech,L"Nie potwierdzono bieżącego grafu mapy; nawigacja wstrzymana. Pauza i skróty systemowe pozostają dostępne.",
            NULL,FALSE,MP_SURFACE_OK);
        return TRUE;
    }
    MapDocument *fresh=ui->scratch;
    if(!fresh->loaded || fresh->count!=MP_ITEM_COUNT || !mp_read_surface_ready(fresh,MP_BACK)) {
        gate_input(FALSE);mp_disarm(ui);ui->announced=FALSE;
        mp_read_notice_unready(ui,speech,L"Nie potwierdzono bieżących kontrolek mapy; nawigacja wstrzymana.",
            fresh,TRUE,(!fresh->loaded || fresh->count!=MP_ITEM_COUNT)?MP_SURFACE_ARGUMENT:mp_surface_failure_stage);
        return TRUE;
    }
    if(ui->document->loaded && !mp_same_owner(ui->document,fresh)) {
        ui->selection=0;mpc_ui_clear(&ui->countries);mpwo_forget_cache(&ui->workspace);mp_invalidate(ui);
    }
    else if(ui->document->loaded && (ui->document->list_known!=fresh->list_known ||
            (fresh->list_known && ui->document->list_visible!=fresh->list_visible))) {
        /* Visibility updates of the same owner do not create a new speech
         * episode. Invalidate navigation exactly as before. */
        MpReadNotice notice=ui->read_notice;mp_invalidate(ui);ui->read_notice=notice;
    }
    if(ui->confirmation && ((LONG)(GetTickCount()-ui->confirm_deadline)>=0 || !ui->confirm_document ||
       memcmp(ui->confirm_document,fresh,sizeof(*fresh)))) mp_disarm(ui);
    BOOL committed_loaded=ui->document->loaded;
    BOOL same_owner=committed_loaded && mp_same_owner(ui->document,fresh);
    *ui->document=*fresh;mp_read_notice_ready(ui,fresh,committed_loaded,same_owner);ui->selection=move_selection(ui->selection,0,MP_ITEM_COUNT);
    ui->workspace.extra_armed=ui->extra.armed;
    int workspace_action=mpw_step(&ui->workspace,&ui->countries,self,ui->document,speech);
    if(workspace_action==MPW_LEAVE_LIST) {mp_list_exit_request(ui,self,speech);return TRUE;}
    if(ui->countries.sort_requested) {
        ui->countries.sort_requested=FALSE;mp_disarm(ui);mle_ui_disarm(&ui->extra);mpw_start_disarm(&ui->workspace);
        unsigned position=0;uint32_t reference=UINT32_MAX;gate_input(FALSE);
        if(mpc_ui_sort_origin(&ui->countries,ui->document,&position,&reference))
            (void)mls_ui_open(&ui->sort,&ui->countries,ui->document,position,reference,speech);
        else ca_say(speech,L"Nie potwierdzono bieżącej pozycji listy dla sortowania. Pozycja pozostaje zachowana.");
        return TRUE;
    }
    if(ui->workspace.changed) {mp_disarm(ui);mle_ui_disarm(&ui->extra);}
    if(ui->workspace.extra_cancel) {
        mle_ui_disarm(&ui->extra);ca_say(speech,L"Anulowano potwierdzenie akcji lobby.");return TRUE;
    }
    int action=0;
    if(workspace_action==MPW_HANDLED) {ui->announced=FALSE;return TRUE;}
    if(workspace_action>=MPW_RANDOM && workspace_action<=MPW_CLEAR) {
        mp_disarm(ui);(void)mle_ui_activate(&ui->extra,self,ui->document,ui->countries.source,
            MLE_RANDOM+(unsigned)(workspace_action-MPW_RANDOM),speech);return TRUE;
    }
    mle_ui_disarm(&ui->extra);
    if(workspace_action==MPW_OPEN_RULES) {
        mp_disarm(ui);(void)mgr_ui_open(&ui->rules,self,ui->document,speech);return TRUE;
    }
    if(workspace_action==MPW_OPEN_LIST || workspace_action==MPW_BACK) {
        ui->selection=workspace_action==MPW_BACK?MP_BACK:MP_LIST;ui->unreadable=FALSE;action=NAV_ACTIVATE;
    } else {
        if(mpc_ui_step(&ui->countries,self,ui->document,speech)) {ui->announced=FALSE;return TRUE;}
        if(!ui->announced) {gate_input(FALSE);ui->announced=mp_speak_position(ui,speech,TRUE);return TRUE;}
        gate_input_mode(own_window_foreground(),INPUT_MODE_MAP);action=take_input();if(!action) return TRUE;
    }
    if(!mp_document_current(ui->document)) {
        gate_input(FALSE);mp_invalidate(ui);ca_say(speech,L"Zmienił się model mapy. Oczekiwanie na świeży odczyt.");return TRUE;
    }
    if(action==NAV_BACK) {
        mp_disarm(ui);ca_say(speech,L"Escape nie uruchamia powrotu. End wybiera Wstecz; naciśnij Enter dwa razy w ciągu 15 sekund.");return TRUE;
    }
    if(action==NAV_ACTIVATE) {
        WCHAR text[MAX_TESTER_SPEECH]={0};BOOL readable=!ui->unreadable && mp_format(ui->document,(unsigned)ui->selection,text);
        SecureZeroMemory(text,sizeof(text));
        if(!readable) {
            ui->unreadable=TRUE;mp_disarm(ui);ca_say(speech,L"Nie aktywowano nieodczytanej pozycji mapy. Wybierz inną pozycję strzałkami.");return TRUE;
        }
        unsigned kind=(unsigned)ui->selection;
        if(kind==MP_INFO) {mp_disarm(ui);ca_say(speech,L"Pozycja odczytowa. Strzałki wybierają kontrolki.");return TRUE;}
        if(kind!=MP_LIST && kind!=MP_BACK) return TRUE;
        if(kind==MP_LIST && ui->document->list_known && ui->document->list_visible) {
            /* The native list is already open: only its local presentation
             * is opened. This cannot authorize a toggle or any other action. */
            mp_disarm(ui);gate_input(FALSE);
            if(!mp_read_surface_ready(ui->document,MP_LIST)) {
                ca_say(speech,L"Nie potwierdzono bieżącej powierzchni odczytu listy krajów.");return TRUE;
            }
            if(mpc_ui_open(&ui->countries,ui->document,speech))ui->announced=FALSE;
            return TRUE;
        }
        if(!mp_surface_ready(ui->document,kind)) {gate_input(FALSE);mp_invalidate(ui);ca_say(speech,L"Nie potwierdzono aktywnej kontrolki mapy.");return TRUE;}
        if(kind==MP_LIST) {
            mp_disarm(ui);gate_input(FALSE);
            if(!ui->document->list_known) {
                ca_say(speech,L"Nie potwierdzono stanu rzeczywistej listy krajów. Lista dostępności nie została otwarta; przełącznik nie został uruchomiony.");
                return TRUE;
            }
            if(request_mp_action(self,ui->document,MP_LIST,FALSE,last_input_tick)) {
                ui->pending=TRUE;ui->pending_kind=MP_LIST;ui->list_open_intent=TRUE;
            } else ca_say(speech,L"Nie potwierdzono żądania otwarcia rzeczywistej listy krajów.");
            return TRUE;
        }
        BOOL confirmed=FALSE;
        if(kind==MP_BACK) {if(!mp_confirm_back(ui,ui->document,speech)) return TRUE;confirmed=TRUE;}
        else mp_disarm(ui);
        gate_input(FALSE);
        if(request_mp_action(self,ui->document,kind,confirmed,last_input_tick)) {ui->pending=TRUE;ui->pending_kind=kind;}
        else ca_say(speech,L"Nie potwierdzono żądania aktywacji kontrolki mapy.");
    } else if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
        mp_disarm(ui);ui->selection=move_selection(ui->selection,action,MP_ITEM_COUNT);
        if(!mp_speak_position(ui,speech,FALSE)) {ui->announced=FALSE;gate_input(FALSE);}
    }
    return TRUE;
}
#endif

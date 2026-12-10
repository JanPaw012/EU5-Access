#ifndef EU5ACCESS_MAP_LOBBY_EXTRA_CONTROLLER
#define EU5ACCESS_MAP_LOBBY_EXTRA_CONTROLLER
/* Explicit two-Enter mutations only. Pending owns the original transport;
 * neither a lost focus nor a timeout queues/replays another native action.
 * Backend snapshot is immutable and proves mode, selected tuple and source. */
#define MLE_CONFIRM_MS 15000u
#define MLE_ACK_MS 8000u
typedef struct MleUi {
    MleSnapshot *confirmation;
    MpCountrySource *owned_source; /* Lazy pure source; never owns CountryUi's alias. */
    unsigned kind;
    ULONG_PTR serial;
    DWORD confirm_deadline,deadline;
    LONG generation;
    BOOL armed,pending,awaiting,cancelled,changed;
} MleUi;
static BOOL mle_ui_environment(void) {
    return own_window_foreground() && !InterlockedCompareExchange(&navigation_paused,0,0);
}
static void mle_ui_disarm(MleUi *ui) {
    if(!ui)return;
    ui->armed=FALSE;ui->confirm_deadline=0;
    if(ui->confirmation)SecureZeroMemory(ui->confirmation,sizeof(*ui->confirmation));
}
static void mle_ui_invalidate(MleUi *ui) {
    if(!ui)return;mle_ui_disarm(ui);
    if(ui->pending || ui->awaiting)ui->cancelled=TRUE;
    ui->awaiting=FALSE;
}
static void mle_ui_clear(MleUi *ui) {
    if(!ui)return;mle_ui_invalidate(ui);
    if(ui->pending)return; /* The resident backend/result is still owned. */
    if(ui->confirmation) {
        SecureZeroMemory(ui->confirmation,sizeof(*ui->confirmation));
        HeapFree(GetProcessHeap(),0,ui->confirmation);
    }
    if(ui->owned_source) {
        SecureZeroMemory(ui->owned_source,sizeof(*ui->owned_source));
        HeapFree(GetProcessHeap(),0,ui->owned_source);
    }
    SecureZeroMemory(ui,sizeof(*ui));
}
/* Only an explicit Enter may prepare missing source data. This neither
 * opens the list nor evaluates country captions/geography. Unknown or
 * unsupplied native sort records still refuse the load. */
static BOOL mle_ui_source(MleUi *ui,const MapDocument *doc,LONG generation) {
    if(!ui || !doc || !mle_ui_environment() ||
       generation!=InterlockedCompareExchange(&pause_generation,0,0))return FALSE;
    if(!ui->owned_source)ui->owned_source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->owned_source));
    if(!ui->owned_source)return FALSE;
    SecureZeroMemory(ui->owned_source,sizeof(*ui->owned_source));
    RdsScope *scope=rds_begin();BOOL valid=FALSE,provisional=FALSE;
    if(!scope)return FALSE;
    __try {provisional=mp_country_source_load(doc,ui->owned_source);}
    __finally {valid=rds_finish(scope,provisional);}
    valid=valid && mle_ui_environment() && generation==InterlockedCompareExchange(&pause_generation,0,0);
    if(!valid)SecureZeroMemory(ui->owned_source,sizeof(*ui->owned_source));
    return valid;
}
static const WCHAR *mle_ui_failure(int code) {
    return code==ACT_EXPIRED?L"Nie wykonano akcji lobby. Żądanie wygasło lub zmienił się fokus.":
        code==ACT_OCCLUDED?L"Przycisk lobby jest zasłonięty.":
        code==ACT_DISABLED?L"Przycisk lobby jest nieaktywny.":
        code==ACT_FAULT?L"Błąd wywołania. Aktywacja wyłączona do następnego uruchomienia gry.":
        L"Nie potwierdzono bieżącego przycisku, trybu lub źródła państw. Akcji nie ponawiam automatycznie.";
}
static BOOL mle_ui_activate(MleUi *ui,HMODULE self,const MapDocument *doc,
                            const MpCountrySource *source,unsigned kind,Speech *speech) {
    MleSnapshot fresh={0};LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    if(!ui || !mle_kind(kind) || ui->pending || ui->awaiting || !mle_ui_environment())return FALSE;
    if(!source) {
        if((!ui->armed || !ui->owned_source) && !mle_ui_source(ui,doc,generation)) {
            mle_ui_disarm(ui);ca_say(speech,mle_ui_failure(0));return TRUE;
        }
        source=ui->owned_source;
    }
    if(!mle_snapshot(doc,source,kind,&fresh) || !mle_ui_environment() ||
       generation!=InterlockedCompareExchange(&pause_generation,0,0)) {
        mle_ui_disarm(ui);ca_say(speech,mle_ui_failure(0));return TRUE;
    }
    DWORD now=GetTickCount();
    if(ui->armed && ui->confirmation && ui->kind==kind && ui->generation==generation &&
       (LONG)(now-ui->confirm_deadline)<0 && !memcmp(ui->confirmation,&fresh,sizeof(fresh))) {
        mle_ui_disarm(ui);gate_input(FALSE);ULONG_PTR serial=0;
        if(request_mle_action(self,source,&fresh,&serial)) {
            ui->serial=serial;ui->pending=TRUE;ui->cancelled=!serial;ui->generation=generation;
        } else ca_say(speech,mle_ui_failure(0));
        SecureZeroMemory(&fresh,sizeof(fresh));return TRUE;
    }
    mle_ui_disarm(ui);
    if(!ui->confirmation)ui->confirmation=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->confirmation));
    if(!ui->confirmation) {SecureZeroMemory(&fresh,sizeof(fresh));ca_say(speech,L"Nie udało się przygotować potwierdzenia. Akcji nie wykonano.");return TRUE;}
    *ui->confirmation=fresh;ui->kind=kind;ui->generation=generation;ui->cancelled=FALSE;
    ui->confirm_deadline=now+MLE_CONFIRM_MS;
    const WCHAR *message=kind==MLE_RANDOM?
        L"Losowanie kraju zmieni bieżący wybór i może przesunąć widok mapy. Drugi Enter w ciągu 15 sekund potwierdza. Nie rozpoczyna kampanii.":
        kind==MLE_OBSERVER?(fresh.mode.observer?
            L"Wyłączenie trybu obserwatora wyczyści bieżący wybór kraju. Drugi Enter w ciągu 15 sekund potwierdza. Nie rozpoczyna kampanii.":
            L"Włączenie trybu obserwatora wyczyści bieżący wybór kraju. Drugi Enter w ciągu 15 sekund potwierdza. Nie rozpoczyna kampanii."):
        L"Wyczyszczenie obserwowanego kraju. Drugi Enter w ciągu 15 sekund potwierdza. Tryb obserwatora pozostanie włączony.";
    ui->armed=ca_say(speech,message);
    if(!ui->armed || !mle_ui_environment() || generation!=InterlockedCompareExchange(&pause_generation,0,0))mle_ui_disarm(ui);
    SecureZeroMemory(&fresh,sizeof(fresh));return TRUE;
}
static BOOL mle_ui_result(MleUi *ui,int *result,Speech *speech) {
    if(!ui || !result || !ui->pending || !*result)return FALSE;
    int code=*result;*result=0;ui->pending=FALSE;mle_ui_disarm(ui);
    BOOL current=mle_ui_environment() && !ui->cancelled && ui->serial &&
        ui->generation==InterlockedCompareExchange(&pause_generation,0,0);
    if(code==ACT_MENU_DISPATCHED && current) {
        ui->awaiting=TRUE;ui->deadline=GetTickCount()+MLE_ACK_MS;
    } else {
        ui->awaiting=FALSE;
        if(mle_ui_environment())ca_say(speech,code==ACT_MENU_DISPATCHED?
            L"Akcja została przekazana grze, lecz nie potwierdzono jej wyniku po zmianie kontekstu. Nie ponawiam jej automatycznie.":mle_ui_failure(code));
    }
    return TRUE;
}
static BOOL mle_ui_step(MleUi *ui,Speech *speech) {
    if(!ui)return FALSE;ui->changed=FALSE;
    LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    if(ui->armed && (!mle_ui_environment() || generation!=ui->generation ||
       (LONG)(GetTickCount()-ui->confirm_deadline)>=0))mle_ui_disarm(ui);
    if(!ui->pending && !ui->awaiting)return FALSE;
    gate_input(FALSE);
    if(!mle_ui_environment() || generation!=ui->generation) {
        mle_ui_invalidate(ui);return ui->pending;
    }
    if(ui->pending)return TRUE;
    /* Check the original deadline before reading or accepting a late ACK. */
    if((LONG)(GetTickCount()-ui->deadline)>=0) {
        ui->awaiting=FALSE;ca_say(speech,L"Nie potwierdzono wyniku akcji lobby w wymaganym czasie. Akcji nie ponawiam automatycznie.");return TRUE;
    }
    unsigned state=mle_result_current(ui->serial);
    if(!mle_ui_environment() || generation!=InterlockedCompareExchange(&pause_generation,0,0)) {
        mle_ui_invalidate(ui);return TRUE;
    }
    if((LONG)(GetTickCount()-ui->deadline)>=0) {
        ui->awaiting=FALSE;ca_say(speech,L"Nie potwierdzono wyniku akcji lobby w wymaganym czasie. Akcji nie ponawiam automatycznie.");return TRUE;
    }
    if(state==1u) {
        ui->awaiting=FALSE;ui->changed=TRUE;
        ca_say(speech,ui->kind==MLE_RANDOM?L"Potwierdzono nowy wybór kraju.":ui->kind==MLE_OBSERVER?
            L"Potwierdzono zmianę trybu obserwatora i wyczyszczenie wyboru kraju.":L"Potwierdzono wyczyszczenie obserwowanego kraju.");
    } else if(state==2u) {
        ui->awaiting=FALSE;ca_say(speech,L"Zmieniło się źródło lub okno lobby. Wynik niepotwierdzony; akcji nie ponawiam automatycznie.");
    }
    return TRUE;
}
#endif

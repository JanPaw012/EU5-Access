#ifndef EU5ACCESS_MAP_LOBBY_SORT_CONTROLLER
#define EU5ACCESS_MAP_LOBBY_SORT_CONTROLLER
/* Local panel changes no country. One explicit Enter requests one native
 * left event; no deferred Enter or automatic native retry. */
#define MLS_ACK_MS 8000u
#define MLS_READ_WAIT_MS 300u
enum {MLS_LOCAL_SORT_READ=1,MLS_LOCAL_FILTER_BEGIN,MLS_LOCAL_FILTER_READ,MLS_LOCAL_OPEN};
typedef struct MlsUi {
    MlsSnapshot *view,*read_pin;
    MpCountrySource *result_source;
    unsigned index,filter_index,area,return_position;
    uint32_t return_reference;
    ULONG_PTR serial;
    DWORD deadline;
    LONG generation;
    unsigned read_action,read_target,read_area,read_index,read_filter_index,read_position;
    uint32_t read_reference;
    DWORD read_tick;
    LONG read_generation;
    const MpCountrySource *read_source;
    int label_result;
    ULONG_PTR label_serial;
    BOOL read_checkpoint,read_opening,filter_preparing_announced;
    BOOL open,readable,announced,pending,awaiting,cancelled,changed,closed,invalidate_cache;
} MlsUi;
static BOOL mls_ui_environment(void) {
    return own_window_foreground() && !InterlockedCompareExchange(&navigation_paused,0,0);
}
static void mls_ui_read_clear(MlsUi *ui) {
    if(!ui)return;ui->read_action=0;ui->read_source=NULL;ui->read_tick=0;ui->read_opening=FALSE;
    if(ui->read_pin)SecureZeroMemory(ui->read_pin,sizeof(*ui->read_pin));
}
static void mls_ui_labels_cancel(MlsUi *ui,MpCountryUi *countries) {
    if(!ui)return;
    MpCountryFilter *f=countries?countries->filter:NULL;
    /* DONE has already left the shared transport. Its consumed code lives
     * here until exactly one validation/drain; never zero it before drain. */
    if(ui->label_result && f && f->pending && f->serial==ui->label_serial) {
        mpfilter_suspend(f);
        (void)mpfilter_labels_result(f,NULL,ui->label_serial,ui->label_result);
    }
    ui->label_result=0;ui->label_serial=0;ui->read_checkpoint=FALSE;
}
static BOOL mls_ui_read_waiting(const MlsUi *ui) {
    return ui && (ui->read_action || ui->label_result || ui->read_checkpoint);
}
static void mls_ui_invalidate(MlsUi *ui,MpCountryUi *countries) {
    if(!ui)return;ui->closed=ui->open;ui->open=FALSE;ui->announced=ui->readable=FALSE;
    if(ui->pending || ui->awaiting)ui->cancelled=TRUE;ui->awaiting=FALSE;
    mls_ui_read_clear(ui);mls_ui_labels_cancel(ui,countries);
    if(countries)mpfilter_suspend(countries->filter);
}
static void mls_ui_clear(MlsUi *ui,MpCountryUi *countries) {
    if(!ui)return;mls_ui_invalidate(ui,countries);if(ui->pending)return;
    if(ui->view){SecureZeroMemory(ui->view,sizeof(*ui->view));HeapFree(GetProcessHeap(),0,ui->view);}
    if(ui->read_pin){SecureZeroMemory(ui->read_pin,sizeof(*ui->read_pin));HeapFree(GetProcessHeap(),0,ui->read_pin);}
    if(ui->result_source){SecureZeroMemory(ui->result_source,sizeof(*ui->result_source));HeapFree(GetProcessHeap(),0,ui->result_source);}
    SecureZeroMemory(ui,sizeof(*ui));
}
static BOOL mls_ui_read(MlsUi *ui,const MpCountrySource *source,unsigned index) {
    mls_read_failure=MLS_READ_UNCONFIRMED;
    MapDocument doc={0};MlsSnapshot fresh={0};
    BOOL valid=ui && ui->view && index<MLS_KEY_COUNT && mls_ui_environment() &&
        ui->generation==InterlockedCompareExchange(&pause_generation,0,0) &&
        mp_snapshot(&doc) && mgr_owner_matches(&ui->view->document,&doc) &&
        mls_read_snapshot(&doc,source,index,&fresh) && fresh.generation==ui->generation;
    if(valid){*ui->view=fresh;ui->index=index;}SecureZeroMemory(&fresh,sizeof(fresh));return valid;
}
static BOOL mls_ui_speak(MlsUi *ui,Speech *speech,BOOL opening) {
    WCHAR text[MAX_TESTER_SPEECH]={0};
    if(!ui || !ui->view || ui->index>=MLS_KEY_COUNT || !ui->readable)return FALSE;
    BOOL active=ui->view->state.active.key==ui->index;
    const WCHAR *state=active?(ui->view->state.direction?L"Bieżący klucz, malejąco.":L"Bieżący klucz, rosnąco."):L"Nie jest bieżącym kluczem.";
    int length=opening?swprintf(text,MAX_TESTER_SPEECH,
        L"Sortowanie listy krajów. Tab przechodzi do filtra geograficznego. Góra i Dół wybierają klucz, Home i End krańce. Enter zmienia kolejność gry; na bieżącym kluczu przełącza kierunek. Escape wraca do listy. %ls. %ls %u z %u.",
        mls_labels[ui->index],state,ui->index+1u,MLS_KEY_COUNT):
        swprintf(text,MAX_TESTER_SPEECH,L"%ls. %ls %u z %u.",mls_labels[ui->index],state,ui->index+1u,MLS_KEY_COUNT);
    BOOL said=length>0 && length<(int)MAX_TESTER_SPEECH && ca_say(speech,text);
    SecureZeroMemory(text,sizeof(text));return said;
}
static BOOL mls_ui_open(MlsUi *,MpCountryUi *,const MapDocument *,unsigned,uint32_t,Speech *);
/* Label reads own their immutable mailbox independently of native sort. The
 * matching result drains even after Escape/clear/focus loss; no sort ACK is
 * inferred from ACT_MAP_READ or from the filter's serial. */
static BOOL mls_ui_filter_doc(const MlsUi *ui,const MpCountryUi *countries,MapDocument *doc) {
    mls_read_failure=MLS_READ_UNCONFIRMED;
    MlsSnapshot proof={0};
    BOOL valid=ui && ui->view && countries && countries->source && mls_ui_environment() &&
        ui->generation==InterlockedCompareExchange(&pause_generation,0,0) &&
        mp_snapshot(doc) && mgr_owner_matches(&ui->view->document,doc) &&
        mls_read_snapshot(doc,countries->source,ui->index,&proof) && proof.generation==ui->generation;
    SecureZeroMemory(&proof,sizeof(proof));return valid;
}
static BOOL mls_ui_intent_current(const MlsUi *ui,const MpCountryUi *countries,BOOL before_read) {
    if(!ui || !ui->read_action || !ui->read_pin || !ui->view || !countries ||
       !ui->open || ui->pending || ui->awaiting || mpc_ui_owned(countries) ||
       !mls_ui_environment() || GetTickCount()-ui->read_tick>=MLS_READ_WAIT_MS ||
       ui->read_generation!=ui->generation || ui->generation!=InterlockedCompareExchange(&pause_generation,0,0) ||
       ui->area!=ui->read_area || countries->source!=ui->read_source ||
       countries->flat_position!=ui->read_position || !countries->source || !countries->source->loaded ||
       memcmp(countries->source,&ui->read_pin->source,sizeof(MpCountrySourceHeader)))return FALSE;
    if(before_read && (ui->index!=ui->read_index || ui->filter_index!=ui->read_filter_index ||
       memcmp(ui->view,ui->read_pin,sizeof(*ui->view))))return FALSE;
    return mgr_owner_matches(&ui->read_pin->document,&ui->view->document);
}
static BOOL mls_ui_read_origin(const MlsUi *ui,const MpCountryUi *countries,
                               unsigned *position,uint32_t *reference) {
    if(!ui || !ui->view || !countries || !countries->source || !position || !reference ||
       !mp_country_source_header_current(&ui->view->document,countries->source))return FALSE;
    const MpCountrySource *source=countries->source;*position=countries->flat_position;*reference=UINT32_MAX;
    if(*position==UINT32_MAX)return mpfilter_view_count(countries->filter,source)==0u;
    if(source->count<0 || *position>=(unsigned)source->count ||
       !mp_country_member_current(&ui->view->document,source,*position))return FALSE;
    *reference=source->country[*position].fullref;return *reference!=UINT32_MAX;
}
static BOOL mls_ui_intent_proved(const MlsUi *ui,const MpCountryUi *countries) {
    unsigned position=0;uint32_t reference=UINT32_MAX;
    return mls_ui_intent_current(ui,countries,FALSE) &&
        mls_ui_read_origin(ui,countries,&position,&reference) &&
        position==ui->read_position && reference==ui->read_reference &&
        mls_ui_intent_current(ui,countries,FALSE);
}
static BOOL mls_ui_read_begin(MlsUi *ui,MpCountryUi *countries,unsigned kind,unsigned target,DWORD tick) {
    mls_ui_read_clear(ui);
    if(!ui || !ui->view || !countries || ui->pending || ui->awaiting || mpc_ui_owned(countries) ||
       !mls_ui_environment() || GetTickCount()-tick>=MLS_READ_WAIT_MS)return FALSE;
    unsigned position=0;uint32_t reference=UINT32_MAX;
    if(!mls_ui_read_origin(ui,countries,&position,&reference))return FALSE;
    if(!ui->read_pin)ui->read_pin=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->read_pin));
    if(!ui->read_pin)return FALSE;
    *ui->read_pin=*ui->view;ui->read_action=kind;ui->read_target=target;
    ui->read_tick=tick;ui->read_generation=ui->generation;ui->read_source=countries->source;
    ui->read_area=ui->area;ui->read_index=ui->index;ui->read_filter_index=ui->filter_index;
    ui->read_position=position;ui->read_reference=reference;
    if(mls_ui_intent_current(ui,countries,TRUE))return TRUE;
    mls_ui_read_clear(ui);return FALSE;
}
static BOOL mls_ui_labels_finish(MlsUi *ui,MpCountryUi *countries,Speech *speech) {
    if(!ui || !ui->label_result)return FALSE;
    MpCountryFilter *f=countries?countries->filter:NULL;
    if(!f || !f->pending || f->serial!=ui->label_serial) {
        ui->label_result=0;ui->label_serial=0;ui->read_checkpoint=FALSE;return FALSE;
    }
    MapDocument doc={0};
    BOOL audible=ui->open && !ui->cancelled && mls_ui_environment() &&
        ui->generation==InterlockedCompareExchange(&pause_generation,0,0);
    BOOL current=audible &&
        ui->generation==InterlockedCompareExchange(&pause_generation,0,0) &&
        f->generation==ui->generation && (LONG)(GetTickCount()-f->deadline)<0;
    mls_read_failure=MLS_READ_UNCONFIRMED;
    BOOL proved=current && ui->label_result==ACT_MAP_READ && mls_ui_filter_doc(ui,countries,&doc);
    current=current && mls_ui_environment() && ui->generation==InterlockedCompareExchange(&pause_generation,0,0) &&
        (LONG)(GetTickCount()-f->deadline)<0;
    if(!proved && current && mls_read_failure==MLS_READ_BUSY) {
        ui->read_checkpoint=TRUE;return TRUE;
    }
    BOOL accepted=mpfilter_labels_result(f,proved && current?&doc:NULL,ui->label_serial,ui->label_result);
    ui->label_result=0;ui->label_serial=0;ui->read_checkpoint=FALSE;
    if(audible && ui->area==1u && mls_ui_environment() &&
       ui->generation==InterlockedCompareExchange(&pause_generation,0,0)) {
        ui->announced=FALSE;
        if(!accepted)ui->announced=ca_say(speech,L"Nie potwierdzono nazw filtra geograficznego. Filtr nie został zmieniony. Tab wraca do sortowania; ponowne wejście przygotuje katalog.");
    }
    return TRUE;
}
static BOOL mls_ui_result(MlsUi *ui,MpCountryUi *countries,int *result,Speech *speech) {
    if(ui && !ui->label_result && countries && countries->filter && countries->filter->pending && result && *result) {
        ui->label_result=*result;ui->label_serial=countries->filter->serial;*result=0;
        mls_ui_read_clear(ui);(void)mls_ui_labels_finish(ui,countries,speech);
        return TRUE;
    }
    if(!ui || !result || !ui->pending || !*result)return FALSE;
    int code=*result;*result=0;ui->pending=FALSE;
    BOOL current=mls_ui_environment() && !ui->cancelled && ui->open && ui->view && ui->serial &&
        ui->generation==InterlockedCompareExchange(&pause_generation,0,0);
    if(code==ACT_MENU_DISPATCHED && current){ui->awaiting=TRUE;ui->deadline=GetTickCount()+MLS_ACK_MS;}
    else if(mls_ui_environment()) {
        ui->readable=FALSE;ui->announced=TRUE;
        ca_say(speech,code==ACT_MENU_DISPATCHED?
            L"Sortowanie przekazano grze, lecz wynik pozostaje niepotwierdzony po zmianie kontekstu. Nie ponawiam akcji automatycznie.":
            L"Nie wykonano sortowania. Nie potwierdzono bieżącego przycisku, jego aktywności lub ważności żądania. Strzałki ponawiają odczyt; Escape wraca.");
    }
    return TRUE;
}
static BOOL mls_ui_filter_speak_at(MlsUi *ui,MpCountryUi *countries,Speech *speech,BOOL opening,unsigned index) {
    MapDocument doc={0};WCHAR caption[MAX_TESTER_SPEECH]={0},text[MAX_TESTER_SPEECH]={0};
    MpCountryFilter *f=countries?countries->filter:NULL;
    if(!mls_ui_filter_doc(ui,countries,&doc))return FALSE;
    BOOL ready=mpfilter_ready(f);unsigned count=ready?f->group_count:1u;
    if(index>=count)index=0;
    BOOL valid=ready?mpfilter_group_format(f,&doc,index,caption,MAX_TESTER_SPEECH):
        swprintf(caption,MAX_TESTER_SPEECH,L"Wszystkie kraje. Enter jawnie wyłącza filtr geograficzny.")>0;
    int n=valid?swprintf(text,MAX_TESTER_SPEECH,opening?
        L"Filtr geograficzny. Góra i Dół wybierają zakres, Home i End krańce. Enter zmienia wyłącznie widok listy; kraj pozostaje wybrany. Tab wraca do sortowania, Escape do listy. %ls %u z %u.":
        L"%ls %u z %u.",caption,index+1u,count):0;
    if((ui->read_action && !mls_ui_intent_proved(ui,countries)) ||
       (ui->read_checkpoint && f && (LONG)(GetTickCount()-f->deadline)>=0)) {
        SecureZeroMemory(caption,sizeof(caption));SecureZeroMemory(text,sizeof(text));
        mls_read_failure=MLS_READ_UNCONFIRMED;return FALSE;
    }
    if(n>0 && n<(int)MAX_TESTER_SPEECH)ui->filter_index=index;
    BOOL said=n>0 && n<(int)MAX_TESTER_SPEECH && ca_say(speech,text);
    SecureZeroMemory(caption,sizeof(caption));SecureZeroMemory(text,sizeof(text));return said;
}
static BOOL mls_ui_filter_speak(MlsUi *ui,MpCountryUi *countries,Speech *speech,BOOL opening) {
    return mls_ui_filter_speak_at(ui,countries,speech,opening,ui->filter_index);
}
static void mls_ui_filter_announce(MlsUi *ui,MpCountryUi *countries,Speech *speech,BOOL bounded) {
    MpCountryFilter *f=countries?countries->filter:NULL;
    ui->read_checkpoint=bounded;
    BOOL expired=bounded && f && (LONG)(GetTickCount()-f->deadline)>=0;
    BOOL said=!expired && mls_ui_filter_speak(ui,countries,speech,TRUE);
    expired=bounded && f && (LONG)(GetTickCount()-f->deadline)>=0;
    ui->announced=said;ui->read_checkpoint=!said && !expired && mls_read_failure==MLS_READ_BUSY;
    if(!said && !ui->read_checkpoint) {
        ui->announced=TRUE;
        ca_say(speech,expired?
            L"Nie potwierdzono końcowego odczytu katalogu filtra w wymaganym czasie. Escape wraca do listy.":
            L"Nie potwierdzono katalogu filtra geograficznego. Filtr nie został zmieniony; Escape wraca do listy.");
    }
}
static void mls_ui_filter_preparing(MlsUi *ui,Speech *speech) {
    /* Label batches may clear the current element announcement. They do not
     * start another catalogue, so this notice has its own operation state. */
    if(!ui->filter_preparing_announced) {
        ui->filter_preparing_announced=TRUE;
        ca_say(speech,L"Przygotowywanie filtra geograficznego. Enter nie jest odkładany. Tab wraca do sortowania, Escape do listy.");
    }
    ui->announced=TRUE;
}
static BOOL mls_ui_filter_begin(MlsUi *ui,MpCountryUi *countries,Speech *speech) {
    MapDocument doc={0};if(!mls_ui_filter_doc(ui,countries,&doc))return FALSE;
    MpCountryFilter *f=countries->filter;
    if(!f) {f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));if(!f)return FALSE;countries->filter=f;}
    if(mpfilter_ready(f))return mls_ui_filter_speak_at(ui,countries,speech,TRUE,f->selected);
    if(f->pending)return FALSE;
    if(f->selected)return mls_ui_filter_speak_at(ui,countries,speech,TRUE,0u); /* No implicit ALL. */
    if(!mpfilter_begin(f,&doc,countries->source))return FALSE;
    /* Waiting before this first checkpoint belongs to the same operation,
     * not an extra fifteen seconds after a late successful frame. */
    f->deadline=ui->read_tick+MPFILTER_PREPARE_MS;
    if(!mls_ui_intent_proved(ui,countries) || (LONG)(GetTickCount()-f->deadline)>=0) {
        mpfilter_suspend(f);mls_read_failure=MLS_READ_UNCONFIRMED;return FALSE;
    }
    ui->filter_index=0;
    ui->filter_preparing_announced=FALSE;
    mls_ui_filter_preparing(ui,speech);
    return TRUE;
}
static void mls_ui_filter_prepare(MlsUi *ui,MpCountryUi *countries,HMODULE self,Speech *speech) {
    MpCountryFilter *f=countries?countries->filter:NULL;
    BOOL checkpoint=ui->read_checkpoint;
    ui->read_checkpoint=FALSE;
    if(!f || f->pending || f->phase==MPFILTER_PHASE_FAILED)return;
    if(mpfilter_ready(f)) {
        if(ui->area==1u && !ui->announced) {
            mls_ui_filter_announce(ui,countries,speech,checkpoint);
        }
        return;
    }
    if((LONG)(GetTickCount()-f->deadline)>=0) {
        mpfilter_suspend(f);
        if(ui->area==1u)ui->announced=ca_say(speech,L"Nie potwierdzono filtra geograficznego w wymaganym czasie. Filtr nie został zmieniony; Escape wraca do listy.");return;
    }
    MapDocument doc={0};unsigned state=MPFILTER_FAILED;
    if(mls_ui_filter_doc(ui,countries,&doc))state=mpfilter_prepare_step(f,&doc);
    else if(mls_read_failure==MLS_READ_BUSY && mls_ui_environment() &&
            ui->generation==InterlockedCompareExchange(&pause_generation,0,0) &&
            (LONG)(GetTickCount()-f->deadline)<0) {ui->read_checkpoint=TRUE;return;}
    else mpfilter_suspend(f);
    if(state!=MPFILTER_FAILED && mpfilter_needs_labels(f)) {
        ULONG_PTR serial=0;
        if(!mpfilter_request_labels(f,self,&doc,&serial)) {mpfilter_suspend(f);state=MPFILTER_FAILED;}
    }
    if(state==MPFILTER_FAILED) {
        if(ui->area==1u)ui->announced=ca_say(speech,L"Nie potwierdzono filtra geograficznego w wymaganym czasie lub zmieniło się źródło. Filtr nie został zmieniony. Tab wraca do sortowania.");
    } else if(state==MPFILTER_READY && ui->area==1u) {
        mls_ui_filter_announce(ui,countries,speech,TRUE);
    }
}
static BOOL mls_ui_read_step(MlsUi *ui,MpCountryUi *countries,Speech *speech) {
    if(!ui->read_action)return FALSE;
    if(!mls_ui_intent_current(ui,countries,TRUE)) {
        BOOL opening=ui->read_action==MLS_LOCAL_OPEN;
        mls_ui_read_clear(ui);
        if(opening){ui->open=FALSE;ui->closed=TRUE;ui->readable=FALSE;}
        if(mls_ui_environment() && ui->generation==InterlockedCompareExchange(&pause_generation,0,0))
            ui->announced=ca_say(speech,L"Nie potwierdzono bieżącego odczytu w wymaganym czasie lub zmieniło się źródło. Escape wraca do listy.");
        return TRUE;
    }
    unsigned kind=ui->read_action,target=ui->read_target;BOOL valid=FALSE;
    if(kind==MLS_LOCAL_SORT_READ || kind==MLS_LOCAL_OPEN) {
        valid=mls_ui_read(ui,countries->source,target);
        if(valid && !mls_ui_intent_proved(ui,countries)) {
            *ui->view=*ui->read_pin;ui->index=ui->read_index;
            mls_read_failure=MLS_READ_UNCONFIRMED;valid=FALSE;
        }
        if(valid && kind==MLS_LOCAL_OPEN) {
            unsigned active=ui->view->state.active.key<MLS_KEY_COUNT?ui->view->state.active.key:0u;
            if(active!=ui->index) {
                /* Enrich the entry pins with a real snapshot. The original
                 * tick/header/owner/focus remain unchanged; no binding is
                 * advertised until the active key's own read succeeds. */
                *ui->read_pin=*ui->view;ui->read_index=ui->index;ui->read_target=active;
                return TRUE;
            }
        }
        if(valid){ui->readable=TRUE;ui->announced=mls_ui_speak(ui,speech,kind==MLS_LOCAL_OPEN || ui->read_opening);}
    } else if(kind==MLS_LOCAL_FILTER_BEGIN)valid=mls_ui_filter_begin(ui,countries,speech);
    else if(kind==MLS_LOCAL_FILTER_READ)valid=mls_ui_filter_speak_at(ui,countries,speech,FALSE,target);
    if(valid){if(kind==MLS_LOCAL_FILTER_BEGIN || kind==MLS_LOCAL_FILTER_READ)ui->announced=TRUE;mls_ui_read_clear(ui);return TRUE;}
    if(mls_read_failure==MLS_READ_BUSY && mls_ui_intent_current(ui,countries,TRUE))return TRUE;
    mls_ui_read_clear(ui);
    if(kind==MLS_LOCAL_OPEN){ui->open=FALSE;ui->closed=TRUE;ui->readable=FALSE;}
    if(kind==MLS_LOCAL_SORT_READ)ui->readable=FALSE;
    if(mls_ui_environment() && ui->generation==InterlockedCompareExchange(&pause_generation,0,0)) {
        ui->announced=ca_say(speech,kind==MLS_LOCAL_SORT_READ || kind==MLS_LOCAL_OPEN?
            L"Nie potwierdzono bieżącego przycisku lub źródła sortowania. Akcji nie wykonano; Escape wraca.":
            L"Nie potwierdzono źródła lub katalogu filtra geograficznego. Filtr nie został zmieniony; Escape wraca do listy.");
    }
    return TRUE;
}
static BOOL mls_ui_open(MlsUi *ui,MpCountryUi *countries,const MapDocument *doc,
                        unsigned position,uint32_t reference,Speech *speech) {
    if(!ui || !countries || !doc || !countries->source || ui->pending || ui->awaiting ||
       mpc_ui_owned(countries) || !mls_ui_environment())return FALSE;
    DWORD tick=last_input_tick;LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    mls_ui_clear(ui,countries);
    ui->view=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->view));
    ui->result_source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->result_source));
    if(!ui->view || !ui->result_source) {
        mls_ui_clear(ui,countries);ca_say(speech,L"Nie udało się przygotować odczytu sortowania. Pozycja listy pozostaje zachowana.");return FALSE;
    }
    /* These are entry pins only, not a proved Sort binding. */
    ui->view->document=*doc;memcpy(&ui->view->source,countries->source,sizeof(MpCountrySourceHeader));
    ui->view->generation=ui->generation=generation;ui->return_position=position;ui->return_reference=reference;
    ui->open=TRUE;
    if(!mls_ui_read_begin(ui,countries,MLS_LOCAL_OPEN,0u,tick) ||
       ui->read_position!=position || ui->read_reference!=reference) {
        mls_ui_clear(ui,countries);ca_say(speech,L"Nie potwierdzono bieżącego źródła sortowania. Pozycja listy pozostaje zachowana.");return FALSE;
    }
    (void)mls_ui_read_step(ui,countries,speech);
    /* A ready first key may require one more pure active-key sample. */
    if(ui->read_action==MLS_LOCAL_OPEN && mls_read_failure==MLS_READ_READY)
        (void)mls_ui_read_step(ui,countries,speech);
    return ui->open;
}
static BOOL mls_ui_step(MlsUi *ui,HMODULE self,MpCountryUi *countries,Speech *speech) {
    if(!ui)return FALSE;ui->changed=FALSE;
    BOOL labels_owned=countries && countries->filter && countries->filter->pending;
    if(!ui->open && !ui->pending && !ui->awaiting)return labels_owned;
    const MpCountrySource *source=countries?countries->source:NULL;
    if(!mls_ui_environment() || ui->generation!=InterlockedCompareExchange(&pause_generation,0,0)) {
        gate_input(FALSE);mls_ui_invalidate(ui,countries);return ui->pending || labels_owned;
    }
    if(ui->pending){mls_ui_read_clear(ui);gate_input(FALSE);return TRUE;}
    if(ui->awaiting) {
        mls_ui_read_clear(ui);
        gate_input(FALSE);
        if((LONG)(GetTickCount()-ui->deadline)>=0) {
            ui->awaiting=FALSE;ui->announced=TRUE;ui->readable=FALSE;
            ca_say(speech,L"Nie potwierdzono wyniku sortowania w wymaganym czasie. Nie ponawiam akcji automatycznie. Escape wraca do listy.");return TRUE;
        }
        MlsState state={0};MapDocument doc={0};
        BOOL ready=mls_result_current(ui->serial,ui->result_source,&state,&doc);
        if(!mls_ui_environment() || ui->generation!=InterlockedCompareExchange(&pause_generation,0,0)) {
            mls_ui_invalidate(ui,countries);return TRUE;
        }
        if((LONG)(GetTickCount()-ui->deadline)>=0)return TRUE; /* Next step reports the original timeout. */
        if(ready) {
            ui->awaiting=FALSE;ui->changed=TRUE;ui->readable=FALSE;ui->announced=TRUE;
            ui->view->document=doc;ui->view->state=state;
        }
        return TRUE;
    }
    if(!ui->open)return FALSE;
    if(!ui->announced && !mls_ui_read_waiting(ui)) {
        mls_ui_filter_prepare(ui,countries,self,speech);
        if(ui->announced)return TRUE;
        if(ui->read_checkpoint)return TRUE;
        gate_input(FALSE);
        if(ui->area==1u) {
            MpCountryFilter *f=countries?countries->filter:NULL;
            if(f && f->phase!=MPFILTER_PHASE_FAILED && !mpfilter_ready(f)) {
                mls_ui_filter_preparing(ui,speech);return TRUE;
            }
            ui->announced=mls_ui_filter_speak(ui,countries,speech,TRUE);
            if(!ui->announced && mls_read_failure!=MLS_READ_BUSY)ui->announced=ca_say(speech,L"Nie potwierdzono katalogu filtra. Tab wraca do sortowania, Escape do listy.");return TRUE;
        }
        ui->readable=mls_ui_read(ui,source,ui->index);
        ui->announced=ui->readable?mls_ui_speak(ui,speech,TRUE):
            ca_say(speech,L"Nie potwierdzono bieżącego sortowania. Strzałki ponawiają odczyt, Escape wraca do listy.");return TRUE;
    }
    gate_input_mode(TRUE,INPUT_MODE_MAP_TREE);int action=take_input();
    if(action==NAV_BACK) {
        mls_ui_read_clear(ui);mls_ui_labels_cancel(ui,countries);
        ui->open=FALSE;ui->closed=TRUE;ui->announced=FALSE;gate_input(FALSE);
        if(countries)mpfilter_suspend(countries->filter);
        ca_say(speech,L"Powrót z sortowania do listy krajów. Pozycja pozostaje zachowana.");return TRUE;
    }
    if(action==NAV_AREA_NEXT || action==NAV_AREA_PREV) {
        mls_ui_read_clear(ui);
        ui->area^=1u;ui->announced=FALSE;
        if(!ui->area && countries){mpfilter_suspend(countries->filter);mls_ui_labels_cancel(ui,countries);}
        if(mpc_ui_owned(countries)) {
            ui->announced=ca_say(speech,L"Trwa kończenie poprzedniego odczytu. Klawisz nie został odłożony; Tab zmienia obszar, Escape wraca do listy.");return TRUE;
        }
        unsigned kind=ui->area==1u?MLS_LOCAL_FILTER_BEGIN:MLS_LOCAL_SORT_READ;
        if(mls_ui_read_begin(ui,countries,kind,ui->index,last_input_tick)) {
            ui->read_opening=TRUE;(void)mls_ui_read_step(ui,countries,speech);
        } else ui->announced=ca_say(speech,L"Nie potwierdzono bieżącego źródła odczytu. Filtr nie został zmieniony; Escape wraca do listy.");
        return TRUE;
    }
    BOOL interrupted_read=ui->read_action!=0u;
    if(action)mls_ui_read_clear(ui); /* A new key replaces a pure read, never an Enter. */
    if(action==NAV_ACTIVATE && interrupted_read) {
        ca_say(speech,L"Odczyt jeszcze trwał. Enter nie został odłożony i nie wykonano akcji. Użyj go ponownie po świeżym odczycie.");return TRUE;
    }
    if(ui->label_result) {
        (void)mls_ui_labels_finish(ui,countries,speech);
        if(action)ca_say(speech,L"Trwa potwierdzanie zakończonego odczytu filtra. Klawisz nie został odłożony; Escape wraca do listy.");
        return TRUE;
    }
    if(ui->read_action)return mls_ui_read_step(ui,countries,speech);
    MpCountryFilter *preparing=countries?countries->filter:NULL;
    BOOL was_preparing=preparing && (preparing->pending ||
        (preparing->phase!=MPFILTER_PHASE_FAILED && !mpfilter_ready(preparing)));
    mls_ui_filter_prepare(ui,countries,self,speech);
    if(!action)return TRUE;
    if(was_preparing) {
        ca_say(speech,L"Klawisz podczas przygotowywania filtra nie został odłożony. Użyj go ponownie po zakończeniu odczytu; Tab zmienia obszar, Escape wraca do listy.");return TRUE;
    }
    if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST || action==NAV_ACTIVATE) {
        MpCountryFilter *f=countries?countries->filter:NULL;
        if(ui->area==1u) {
            if(f && (f->pending || (f->phase!=MPFILTER_PHASE_FAILED && !mpfilter_ready(f)))) {
                ca_say(speech,L"Filtr geograficzny jest przygotowywany. Klawisz nie został odłożony; Tab wraca do sortowania, Escape do listy.");return TRUE;
            }
            unsigned count=mpfilter_ready(f)?f->group_count:1u;
            unsigned target=action==NAV_ACTIVATE?ui->filter_index:(unsigned)move_selection((int)ui->filter_index,action,count);
            if(action!=NAV_ACTIVATE) {
                if(mls_ui_read_begin(ui,countries,MLS_LOCAL_FILTER_READ,target,last_input_tick))
                    (void)mls_ui_read_step(ui,countries,speech);
                return TRUE;
            }
            MapDocument doc={0};unsigned focus=countries?countries->flat_position:UINT32_MAX;
            if(!f || !mls_ui_filter_doc(ui,countries,&doc) ||
               !mpfilter_apply(f,&doc,source,target,&focus) || !mpc_ui_filter_apply_focus(countries,&doc,focus)) {
                ca_say(speech,L"Nie potwierdzono zastosowania filtra. Nie zmieniono wybranego kraju; Escape wraca do listy.");return TRUE;
            }
            ui->filter_index=target;ui->return_position=focus;
            ui->return_reference=focus<(unsigned)source->count?source->country[focus].fullref:UINT32_MAX;
            WCHAR label[MAX_TESTER_SPEECH]={0},text[MAX_TESTER_SPEECH]={0};
            BOOL valid=mpfilter_selected_label(f,&doc,label,MAX_TESTER_SPEECH);
            int n=valid?swprintf(text,MAX_TESTER_SPEECH,L"Zastosowano filtr: %ls. Liczba krajów: %u. Kolejność gry i wybrany kraj pozostają zachowane. Escape wraca do listy.",label,mpfilter_view_count(f,source)):0;
            ui->announced=n>0 && n<(int)MAX_TESTER_SPEECH && ca_say(speech,text);
            SecureZeroMemory(label,sizeof(label));SecureZeroMemory(text,sizeof(text));return TRUE;
        }
        if(action==NAV_ACTIVATE && f && (f->pending || (f->phase!=MPFILTER_PHASE_FAILED && !mpfilter_ready(f)))) {
            ca_say(speech,L"Przygotowywanie filtra jeszcze trwa. Sortowania nie wykonano ani nie odłożono. Escape wraca do listy.");return TRUE;
        }
        unsigned target=action==NAV_ACTIVATE?ui->index:(unsigned)move_selection((int)ui->index,action,MLS_KEY_COUNT);
        if(action!=NAV_ACTIVATE) {
            if(mls_ui_read_begin(ui,countries,MLS_LOCAL_SORT_READ,target,last_input_tick))
                (void)mls_ui_read_step(ui,countries,speech);
            else {
                ui->readable=FALSE;ui->announced=TRUE;
                ca_say(speech,L"Nie potwierdzono bieżącego przycisku lub źródła sortowania. Akcji nie wykonano; Escape wraca.");
            }
            return TRUE;
        }
        ui->readable=mls_ui_read(ui,source,target);
        if(!ui->readable) {
            ca_say(speech,L"Nie potwierdzono bieżącego przycisku lub źródła sortowania. Akcji nie wykonano; Escape wraca.");return TRUE;
        }
        if(action==NAV_ACTIVATE) {
            gate_input(FALSE);ULONG_PTR serial=0;
            if(request_mls_action(self,source,ui->view,&serial)) {
                ui->serial=serial;ui->pending=TRUE;ui->cancelled=!serial;
                ui->invalidate_cache=TRUE;
            } else ca_say(speech,L"Nie potwierdzono żądania sortowania. Akcji nie wykonano; nie ponawiam jej automatycznie.");
        } else ui->announced=mls_ui_speak(ui,speech,FALSE);
    }
    return TRUE;
}
#endif

/* Private presentation and explicit account-profile actions. A dispatched
 * Create may create or rename a server profile; authentication is not its
 * result. No name, error payload or digest is written to diagnostic logs. */
typedef struct SpUi {
    uintptr_t window,model,backend,api;
    SocialProfileLayout layout,armed_layout,issued_layout;
    SocialProfileModel identity,armed_model,issued_model;
    int selection;
    BOOL announced,notice,pending,armed,requested,busy,saw_inflight;
    unsigned pending_kind,awaiting;
    DWORD deadline,armed_tick;
    LONG generation;
    uint32_t initial_profile_phase;
    unsigned char digest[32];
    WCHAR error[4096];
} SpUi;

static void sp_disarm(SpUi *ui) {
    ui->armed=FALSE; SecureZeroMemory(ui->digest,sizeof(ui->digest));
    SecureZeroMemory(&ui->armed_layout,sizeof(ui->armed_layout));
    SecureZeroMemory(&ui->armed_model,sizeof(ui->armed_model));
}
static BOOL sp_same_identity(const SocialProfileModel *a,const SocialProfileModel *b) {
    return a->address==b->address && a->window==b->window && a->backend==b->backend && a->api==b->api &&
        a->records==b->records && a->record==b->record && a->type==b->type;
}
static BOOL sp_confirmation_matches(const SpUi *ui,const SocialProfileLayout *layout,
                                    const SocialProfileModel *model,LONG generation,DWORD now,
                                    const unsigned char digest[32]) {
    return ui->armed && ui->selection==SP_CREATE && now-ui->armed_tick<15000 && generation==ui->generation &&
        !memcmp(&ui->armed_layout,layout,sizeof(*layout)) && !memcmp(&ui->armed_model,model,sizeof(*model)) &&
        !memcmp(ui->digest,digest,32);
}
/* Expiry is independent of the active GUI snapshot, including an overlay
 * or a changed/deleted model. It never dispatches another server request. */
static BOOL sp_expire_wait(SpUi *ui,DWORD now) {
    if(!ui->awaiting && !ui->requested) return FALSE;
    if((LONG)(now-ui->deadline)<0) return FALSE;
    ui->awaiting=0; ui->requested=FALSE; ui->busy=FALSE; ui->saw_inflight=FALSE;
    sp_disarm(ui); return TRUE;
}
static void sp_result(SpUi *ui,int *result,Speech *speech) {
    if(!ui->pending || !*result) return;
    int code=*result; *result=0; ui->pending=FALSE; sp_disarm(ui);
    if(code==ACT_CA_EDITED) { ui->awaiting=1; ui->deadline=GetTickCount()+2000; }
    else if(code==ACT_MENU_DISPATCHED) {
        ui->awaiting=ui->pending_kind==SP_CANCEL?2:3;
        ui->requested=ui->pending_kind==SP_CREATE;
        ui->deadline=GetTickCount()+(ui->requested?60000:3000);
        if(ui->requested) ca_say(speech,L"Wywołano zapis profilu społecznościowego. Oczekiwanie na wynik serwera; nie ponawiam zapisu automatycznie.");
    } else {
        ui->announced=ca_say(speech,code==ACT_CA_CANCELLED?L"Edycja anulowana. Nazwa w formularzu nie została zmieniona.":
            code==ACT_EXPIRED?L"Nie wykonano akcji profilu. Zmienił się fokus lub stan formularza.":
            code==ACT_OCCLUDED?L"Kontrolka profilu jest zasłonięta.":code==ACT_DISABLED?L"Kontrolka profilu jest nieaktywna.":
            code==ACT_FAULT?L"Błąd wywołania. Aktywacja wyłączona do następnego startu gry.":L"Nie potwierdzono wykonania akcji profilu.");
    }
}
static BOOL sp_hidden_identity(const Menu *menu,const SpUi *ui,SocialProfileModel *out) {
    uintptr_t ctx,root,inner;
    if(!ui->window || !ui->identity.address || !sp_active_window(menu,ui->window,FALSE) ||
       !read_exact(ui->window+0xE0,&ctx,8) || ctx!=ui->layout.context ||
       !read_exact(ctx+0xD8,&root,8) || root!=ui->layout.root) return FALSE;
    inner=ach_child(ui->window,0,1,WINDOW_VTABLE_RVA);
    return inner==ui->layout.inner && sp_current(&ui->identity,out) && sp_same_identity(&ui->identity,out);
}
static BOOL sp_say_item(Speech *speech,const SocialProfileLayout *layout,const SocialProfileModel *model,
                        unsigned kind,const WCHAR *prefix) {
    WCHAR item[MAX_TESTER_SPEECH]={0},text[MAX_TESTER_SPEECH]={0}; BOOL sent=FALSE;
    if(sp_format(layout,model,kind,item)) {
        int written=swprintf(text,MAX_TESTER_SPEECH,L"%ls%ls",prefix?prefix:L"",item);
        if(written>0 && (unsigned)written<MAX_TESTER_SPEECH) sent=ca_say(speech,text);
    }
    SecureZeroMemory(item,sizeof(item)); SecureZeroMemory(text,sizeof(text)); return sent;
}
static BOOL sp_confirmation_say(Speech *speech,const SocialProfileModel *model) {
    WCHAR name[256]={0},text[MAX_TESTER_SPEECH]={0}; BOOL sent=FALSE;
    if(sp_name(model,name,256)) {
        int written=swprintf(text,MAX_TESTER_SPEECH,
            L"Nazwa profilu: %ls. Zapis na serwerze może utworzyć profil lub zmienić nazwę istniejącego profilu. Potwierdź drugim Enterem w ciągu 15 sekund. Zmiana pozycji, danych lub fokusu anuluje potwierdzenie.",name);
        if(written>0 && (unsigned)written<MAX_TESTER_SPEECH) sent=ca_say(speech,text);
    }
    SecureZeroMemory(name,sizeof(name)); SecureZeroMemory(text,sizeof(text)); return sent;
}

/* TRUE claims a recognized form even when its state cannot be validated.
 * A successful return announcement is local to the caller's iteration. */
static BOOL sp_step(SpUi *ui,HMODULE self,const Menu *menu,Speech *speech,LONG generation,BOOL *returned_menu) {
    uintptr_t active=sp_find_window(menu),context,root,special;
    SocialProfileLayout layout={0},again; SocialProfileModel model={0},repeat;
    WCHAR error[4096]={0}; unsigned char digest[32]={0}; BOOL handled=TRUE,visible=FALSE;
    DWORD now=GetTickCount(); uint32_t phase=0; int32_t error_code=0;
    *returned_menu=FALSE;
    if(!active) {
        if(ui->window && sp_hidden_identity(menu,ui,&model) && lg_menu_return(menu)) {
            if(ui->requested && sp_same_identity(&ui->issued_model,&model) &&
               (model.requested || model.creating==1 || model.creating==2 || model.creating==3)) ui->saw_inflight=TRUE;
            /* Unexpected hiding is not completion of an in-flight server
             * operation. Keep this own wait bounded instead of losing its
             * result. Explicit Anuluj below ends our local tracking. */
            BOOL waiting=ui->requested && sp_same_identity(&ui->issued_model,&model) &&
                (model.requested || model.creating==1 || model.creating==2 || model.creating==3);
            if(waiting && !sp_expire_wait(ui,now)) { gate_input(FALSE); goto done; }
            if(waiting) {
                *returned_menu=lg_return_say(speech,menu,L"Formularz profilu jest zamknięty. Upłynął czas oczekiwania; nie potwierdzono wyniku zapisu na serwerze i nie ponawiam go automatycznie. Powrót do menu.");
                SecureZeroMemory(ui,sizeof(*ui)); handled=FALSE; goto done;
            }
            if(ui->awaiting==2) {
                *returned_menu=lg_return_say(speech,menu,L"Formularz profilu zamknięty przyciskiem Anuluj. Powrót do menu.");
                activation_log(L"social_profile_cancel_menu_recognized",NULL,NULL,1);
            } else if(ui->requested && sp_same_identity(&ui->issued_model,&model) &&
                      sp_profile_state(&ui->issued_model,&phase,&error_code) && phase==7 &&
                      (ui->initial_profile_phase!=7 || ui->saw_inflight)) {
                *returned_menu=lg_return_say(speech,menu,L"Zapis profilu społecznościowego potwierdzony przez serwer. Powrót do menu.");
                activation_log(L"social_profile_server_success_menu_recognized",NULL,NULL,1);
            } else if(ui->requested) {
                *returned_menu=lg_return_say(speech,menu,L"Formularz profilu jest zamknięty i menu wróciło. Nie potwierdzono wyniku tego zapisu na serwerze; nie ponawiam go automatycznie.");
            }
            SecureZeroMemory(ui,sizeof(*ui)); handled=FALSE; goto done;
        }
        sp_disarm(ui);
        BOOL was_waiting=ui->awaiting || ui->requested;
        if(was_waiting && !sp_expire_wait(ui,now)) { gate_input(FALSE); goto done; }
        if(ui->window) {
            if(was_waiting) ca_say(speech,L"Nie potwierdzono bieżącego okna ani wyniku profilu. Nie ponawiam akcji automatycznie.");
            SecureZeroMemory(ui,sizeof(*ui));
        }
        handled=FALSE; goto done;
    }
    if(ui->window!=active) {
        gate_input(FALSE);
        if(ui->requested) ca_say(speech,L"Zmienił się formularz profilu. Nie potwierdzono wyniku wcześniejszego zapisu; nie ponawiam go automatycznie.");
        SecureZeroMemory(ui,sizeof(*ui)); ui->window=active;
    }
    if(!sp_snapshot(menu,active,&layout,&model) ||
       !native_surface(menu,layout.window,layout.button[1],layout.inner,&context,&root,&special) ||
       !credits_other_contexts(menu,context)) {
        gate_input(FALSE); ui->announced=FALSE; sp_disarm(ui);
        if(sp_expire_wait(ui,now)) {
            ui->notice=ca_say(speech,L"Upłynął czas oczekiwania na profil. Nie potwierdzono wyniku ani bieżących kontrolek. Nie ponawiam akcji automatycznie.");
        } else if(!ui->notice) ui->notice=ca_say(speech,L"Profil społecznościowy. Nie potwierdzono bieżącego modelu i kontrolek; nawigacja wstrzymana.");
        goto done;
    }
    ui->notice=FALSE;
    if(ui->identity.address && !sp_same_identity(&ui->identity,&model)) {
        if(ui->requested) ca_say(speech,L"Zmienił się model profilu. Nie potwierdzono wyniku wcześniejszego zapisu; nie ponawiam go automatycznie.");
        SecureZeroMemory(ui,sizeof(*ui)); ui->window=active;
    }
    ui->layout=layout; ui->identity=model; ui->model=model.address; ui->backend=model.backend; ui->api=model.api;
    if(ui->armed && (!sp_digest(&model,digest) || !sp_confirmation_matches(ui,&layout,&model,generation,now,digest))) sp_disarm(ui);
    SecureZeroMemory(digest,sizeof(digest));
    if(ui->awaiting==1) {
        gate_input(FALSE); ui->awaiting=0; ui->selection=SP_NAME;
        ui->announced=sp_say_item(speech,&layout,&model,SP_NAME,L"Zapis nazwy potwierdzony w formularzu; nie wysłano jej na serwer. ");
        activation_log(L"social_profile_draft_confirmed",NULL,NULL,1); goto done;
    }
    if(ui->awaiting==2) {
        gate_input(FALSE);
        if(sp_expire_wait(ui,now)) ca_say(speech,L"Wywołano Anuluj, lecz nie potwierdzono zamknięcia formularza profilu.");
        goto done;
    }
    if(ui->requested && sp_same_identity(&ui->issued_model,&model)) {
        if(model.requested || model.creating==1 || model.creating==2 || model.creating==3) {
            ui->saw_inflight=TRUE;
            if(!ui->busy) { ui->busy=TRUE; activation_log(L"social_profile_api_busy",NULL,NULL,1); }
        }
        if(sp_profile_state(&ui->issued_model,&phase,&error_code) && (phase==4 || phase==5 || phase==6) &&
           sp_error_visible(&layout,&visible) && visible && ca_widget_text(layout.error,error,4096,FALSE) && *error) {
            ui->awaiting=0; ui->requested=FALSE; ui->busy=FALSE; sp_disarm(ui);
            wcscpy(ui->error,error); ca_say(speech,error); goto done;
        }
        if(sp_expire_wait(ui,now)) {
            ca_say(speech,L"Nie potwierdzono zakończenia zapisu profilu w ciągu minuty. Nie ponawiam zapisu automatycznie."); goto done;
        }
    }
    if(sp_error_visible(&layout,&visible) && visible && ca_widget_text(layout.error,error,4096,FALSE) && wcscmp(error,ui->error)) {
        wcscpy(ui->error,error); sp_disarm(ui); ca_say(speech,error); goto done;
    }
    if(!visible) SecureZeroMemory(ui->error,sizeof(ui->error));
    if(!ui->announced) {
        gate_input(FALSE);
        ui->announced=sp_say_item(speech,&layout,&model,(unsigned)ui->selection,
            L"Formularz profilu społecznościowego. Góra i Dół wybierają pozycję; Enter edytuje lub aktywuje. End i Enter, albo Escape: Anuluj. ");
    } else {
        int action=take_input();
        if(action==NAV_ACTIVATE || action==NAV_BACK) {
            unsigned kind=action==NAV_BACK?SP_CANCEL:(unsigned)ui->selection;
            if(kind==SP_INFO || kind==SP_ERROR) { sp_disarm(ui); sp_say_item(speech,&layout,&model,kind,NULL); }
            else if(kind==SP_CREATE) {
                uint32_t flags;
                if(ui->requested || sp_busy(&model)) { sp_disarm(ui); ca_say(speech,L"Profil już oczekuje na wynik. Nie wysłano ponownie."); }
                else if(!read_exact(layout.button[0]+0xD8,&flags,4) || (flags&2u) || !sp_submit_ready(&model) || !sp_digest(&model,digest)) {
                    sp_disarm(ui); ca_say(speech,L"Nie potwierdzono aktywnego zapisu i poprawnej nazwy profilu. Zapis wstrzymany.");
                } else if(sp_confirmation_matches(ui,&layout,&model,generation,now,digest)) {
                    sp_disarm(ui);
                    if(request_sp_action(self,menu,&layout,&model,kind,TRUE,digest,last_input_tick)) {
                        ui->pending=TRUE; ui->pending_kind=kind; ui->issued_model=model; ui->issued_layout=layout;
                        ui->initial_profile_phase=model.creating; ui->saw_inflight=FALSE; ui->busy=FALSE; gate_input(FALSE);
                    } else ca_say(speech,L"Nie wysłano zapisu profilu. Zmienił się fokus lub stan nawigacji.");
                } else {
                    sp_disarm(ui);
                    if(sp_confirmation_say(speech,&model)) {
                        ui->armed=TRUE; ui->armed_tick=GetTickCount(); ui->generation=generation;
                        ui->armed_layout=layout; ui->armed_model=model; memcpy(ui->digest,digest,32);
                    } else ui->announced=FALSE;
                }
            } else {
                sp_disarm(ui);
                if(kind==SP_NAME && (ui->requested || sp_busy(&model))) ca_say(speech,L"Zapis profilu trwa. Edycja nazwy jest wstrzymana.");
                else if(request_sp_action(self,menu,&layout,&model,kind,FALSE,NULL,last_input_tick)) {
                    ui->pending=TRUE; ui->pending_kind=kind; gate_input(FALSE);
                } else ca_say(speech,L"Nie wysłano akcji profilu. Sprawdź fokus gry.");
            }
        } else if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
            sp_disarm(ui); int next=move_selection(ui->selection,action,SP_COUNT);
            if(sp_snapshot(menu,active,&again,&repeat) && !memcmp(&layout,&again,sizeof(layout)) &&
               !memcmp(&model,&repeat,sizeof(model)) && sp_say_item(speech,&again,&repeat,(unsigned)next,NULL)) ui->selection=next;
            else ui->announced=FALSE;
        }
    }
    {
        BOOL ready=ui->announced && !ui->pending && own_window_foreground() &&
            generation==InterlockedCompareExchange(&pause_generation,0,0) && !InterlockedCompareExchange(&navigation_paused,0,0) &&
            sp_snapshot(menu,active,&again,&repeat) && !memcmp(&layout,&again,sizeof(layout)) && sp_same_identity(&model,&repeat) &&
            native_surface(menu,again.window,again.button[1],again.inner,&context,&root,&special) && credits_other_contexts(menu,context);
        gate_input_mode(ready,1);
    }
done:
    SecureZeroMemory(error,sizeof(error)); SecureZeroMemory(digest,sizeof(digest));
    SecureZeroMemory(&model,sizeof(model)); SecureZeroMemory(&repeat,sizeof(repeat)); return handled;
}

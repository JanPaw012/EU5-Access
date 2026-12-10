/* Private account speech and independently verified network outcome.
 * A dispatched button or a hidden window is not authentication proof. */
typedef struct LoginUi {
    uintptr_t window,model,backend; int selection; BOOL announced,notice,pending,requested,busy,from_create;
    unsigned pending_kind,awaiting; DWORD deadline; WCHAR error[4096];
} LoginUi;
/* Expiry must also work when an overlay or a changed view prevents a full
 * snapshot. It releases the waiting state without retrying any operation. */
static BOOL lg_expire_wait(LoginUi *ui,DWORD now) {
    if((!ui->awaiting && !ui->requested) || ui->awaiting==5 || (LONG)(now-ui->deadline)<0) return FALSE;
    ui->awaiting=0; ui->requested=FALSE; ui->busy=FALSE; return TRUE;
}
static void lg_result(LoginUi *ui,int *result,Speech *speech) {
    if(!ui->pending || !*result) return;
    int code=*result; *result=0; ui->pending=FALSE; ui->announced=TRUE;
    if(code==ACT_CA_EDITED) { ui->awaiting=1; ui->deadline=GetTickCount()+2000; }
    else if(code==ACT_MENU_DISPATCHED) {
        ui->awaiting=ui->pending_kind==LG_CANCEL?2:ui->pending_kind==LG_SUBMIT?3:4;
        ui->requested=ui->pending_kind==LG_SUBMIT;
        ui->deadline=GetTickCount()+(ui->requested?60000:3000);
        if(ui->requested) ca_say(speech,L"Wywołano logowanie. Oczekiwanie na wynik konta.");
    } else ca_say(speech,code==ACT_CA_CANCELLED?L"Edycja anulowana. Dane w grze nie zostały zmienione.":
        code==ACT_EXPIRED?L"Nie wykonano akcji. Zmienił się fokus lub stan logowania.":
        code==ACT_DISABLED?L"Kontrolka jest nieaktywna.":code==ACT_OCCLUDED?L"Kontrolka jest zasłonięta.":
        code==ACT_FAULT?L"Błąd wywołania. Aktywacja wyłączona do następnego startu gry.":L"Nie potwierdzono wykonania akcji logowania.");
}
static BOOL lg_menu_return(const Menu *menu) {
    WCHAR labels[MENU_COUNT][64]; uintptr_t context,root,special;
    return read_menu(menu,labels)==CONTEXT_MENU && menu_native_surface(menu,&context,&root,&special);
}
static BOOL lg_return_say(Speech *speech,const Menu *menu,const WCHAR *message) {
    MenuAccount account; WCHAR labels[MENU_ACCOUNT_LABEL_COUNT][64]={{0}},text[MAX_TESTER_SPEECH]; BOOL sent;
    if(menu_account_discover(menu->panel,&account) && menu_account_read(&account,labels) && account.state==MENU_ACCOUNT_SIGNED_IN) {
        swprintf(text,MAX_TESTER_SPEECH,L"%ls Konto: %ls.",message,labels[0]);
        sent=ca_say(speech,text);
    } else sent=ca_say(speech,message);
    SecureZeroMemory(labels,sizeof(labels)); SecureZeroMemory(text,sizeof(text)); return sent;
}
static BOOL lg_identity_hidden(const Menu *menu,const LoginUi *ui,LoginModel *model) {
    LoginLayout layout={0}; layout.window=ui->window;
    return ui->window && lg_active_window(menu,ui->window,FALSE) && lg_model(&layout,model) &&
        model->address==ui->model && model->backend==ui->backend;
}
static BOOL lg_step(LoginUi *ui,CreateUi *create,HMODULE self,const Menu *menu,Speech *speech,BOOL *returned_menu) {
    uintptr_t active=lg_find_window(menu),context,root,special; LoginLayout layout; LoginModel model; WCHAR text[MAX_TESTER_SPEECH];
    *returned_menu=FALSE;
    if(!active) {
        int phase=-1;
        if(ui->window && lg_identity_hidden(menu,ui,&model)) {
            if(ui->awaiting==2 && lg_menu_return(menu)) {
                *returned_menu=ca_say(speech,L"Logowanie zamknięte przyciskiem Anuluj. Powrót do menu.");
                activation_log(L"login_cancel_menu_recognized",NULL,NULL,1);
                SecureZeroMemory(ui,sizeof(*ui)); return FALSE;
            }
            if(ui->requested && lg_backend_phase(&model,&phase) && phase==4 && lg_menu_return(menu)) {
                *returned_menu=lg_return_say(speech,menu,L"Zalogowano do konta Paradox. Powrót do menu.");
                activation_log(L"login_authenticated_menu_recognized",NULL,NULL,1);
                SecureZeroMemory(ui,sizeof(*ui)); return FALSE;
            }
            if(ui->awaiting==4 && ui->pending_kind==LG_CREATE) {
                CreateLayout ca; CreateModel cm; uintptr_t next=ca_find_window(menu);
                if(next && ca_snapshot(menu,next,&ca,&cm) &&
                   native_surface(menu,ca.window,ca.button[4],ca.inner,&context,&root,&special) && credits_other_contexts(menu,context)) {
                    ca_say(speech,L"Przejście z logowania do tworzenia konta potwierdzone.");
                    activation_log(L"login_create_account_recognized",NULL,NULL,1);
                    SecureZeroMemory(ui,sizeof(*ui)); return FALSE;
                }
            }
        }
        if(ui->awaiting || ui->requested) {
            gate_input(FALSE);
            if((LONG)(GetTickCount()-ui->deadline)<0) return TRUE;
            ca_say(speech,L"Nie potwierdzono wyniku logowania ani bieżącego okna. Nie ponawiam logowania automatycznie.");
        }
        if(ui->window) SecureZeroMemory(ui,sizeof(*ui)); return FALSE;
    }
    if(ui->window!=active) { gate_input(FALSE); SecureZeroMemory(ui,sizeof(*ui)); ui->window=active; }
    if(!lg_snapshot(menu,active,&layout,&model) ||
       !native_surface(menu,layout.window,layout.button[3],layout.inner,&context,&root,&special) || !credits_other_contexts(menu,context)) {
        gate_input(FALSE); ui->announced=FALSE;
        if(lg_expire_wait(ui,GetTickCount())) {
            ca_say(speech,L"Upłynął czas oczekiwania. Nie potwierdzono wyniku ani bieżącego okna logowania. Nie ponawiam akcji automatycznie.");
            ui->notice=TRUE;
        } else if(!ui->notice) ui->notice=ca_say(speech,L"Logowanie. Nie potwierdzono bieżącego formularza i kontrolek; nawigacja wstrzymana.");
        return TRUE;
    }
    ui->notice=FALSE;
    if(ui->model && ui->model!=model.address) { gate_input(FALSE); SecureZeroMemory(ui,sizeof(*ui)); ui->window=active; }
    ui->model=model.address; ui->backend=model.backend;
    if(create->awaiting==4 && create->pending_kind==CA_LOGIN && create->window) {
        CreateLayout prior={0}; CreateModel prior_model; prior.window=create->window;
        if(ca_active_window(menu,create->window,FALSE) && ca_model(&prior,&prior_model) && prior_model.address==create->model) {
            ui->from_create=TRUE; SecureZeroMemory(create,sizeof(*create));
            activation_log(L"create_account_login_recognized",NULL,NULL,1);
        }
    }
    if(ui->awaiting==1) {
        gate_input(FALSE); ui->awaiting=0; ui->selection=(int)ui->pending_kind;
        if(lg_format(&layout,&model,ui->pending_kind,text)) {
            WCHAR combined[MAX_TESTER_SPEECH]; swprintf(combined,MAX_TESTER_SPEECH,L"Zapis potwierdzony w formularzu. %ls",text);
            ca_say(speech,combined); ui->announced=TRUE;
            activation_log(L"login_field_confirmed",NULL,NULL,(int)ui->pending_kind);
        }
        return TRUE;
    }
    if(ui->awaiting==2 || ui->awaiting==4) {
        gate_input(FALSE);
        if((LONG)(GetTickCount()-ui->deadline)>=0) {
            ui->awaiting=0; ca_say(speech,L"Nie potwierdzono zamknięcia ani przejścia z logowania.");
        }
        return TRUE;
    }
    WCHAR error[4096];
    if(ca_text(model.address+0x58,error,4096,TRUE) && wcscmp(error,ui->error)) {
        wcscpy(ui->error,error);
        if(*error) {
            ui->awaiting=0; ui->requested=FALSE; ui->busy=FALSE;
            ca_say(speech,error); return TRUE;
        }
    }
    if(ui->requested) {
        if(lg_busy(&model)) {
            if(!ui->busy) { ui->busy=TRUE; activation_log(L"login_backend_busy",NULL,NULL,1); }
        } else if(ui->busy) {
            int phase=-1;
            if(lg_backend_phase(&model,&phase) && phase==4) {
                ca_say(speech,L"Konto zostało uwierzytelnione. Oczekiwanie na zakończenie okna logowania.");
                ui->busy=FALSE; ui->awaiting=3;
            } else {
                ui->requested=FALSE; ui->awaiting=0; ui->busy=FALSE;
                ca_say(speech,*ui->error?ui->error:L"Logowanie zakończyło oczekiwanie. Nie potwierdzono zalogowania.");
            }
        }
        if(ui->requested && (LONG)(GetTickCount()-ui->deadline)>=0) {
            ui->requested=FALSE; ui->awaiting=0;
            ca_say(speech,L"Nie potwierdzono zakończenia logowania w ciągu minuty. Nie ponawiam go automatycznie.");
        }
    }
    if(!ui->announced) {
        gate_input(FALSE);
        if(lg_format(&layout,&model,(unsigned)ui->selection,text)) {
            WCHAR intro[MAX_TESTER_SPEECH]; swprintf(intro,MAX_TESTER_SPEECH,
                L"%lsLogowanie do konta Paradox. Góra i Dół wybierają pola; Enter edytuje lub aktywuje. End i Enter, albo Escape: Anuluj. %ls",
                ui->from_create?L"Przejście z tworzenia konta do logowania potwierdzone. ":L"",text);
            ui->announced=ca_say(speech,intro);
        }
    } else {
        int action=take_input();
        if(action==NAV_ACTIVATE || action==NAV_BACK) {
            unsigned kind=action==NAV_BACK?LG_CANCEL:(unsigned)ui->selection;
            if(kind==LG_ERROR) { if(lg_format(&layout,&model,kind,text)) ca_say(speech,text); }
            else if(kind==LG_RESET) ca_say(speech,L"Resetowanie hasła nie ma jeszcze obsługi dostępności.");
            else if(kind==LG_SUBMIT && (ui->requested || lg_busy(&model))) ca_say(speech,L"Logowanie już oczekuje na wynik. Nie wysłano ponownie.");
            else {
                uint32_t flags=0; BOOL disabled=kind==LG_SUBMIT &&
                    (!read_exact(layout.button[2]+0xD8,&flags,4) || (flags&2u) || !lg_submit_ready(&model));
                if(disabled) ca_say(speech,L"Zaloguj się jest nieaktywne. Uzupełnij adres e-mail i hasło.");
                else if(request_login_action(self,menu,&layout,&model,kind,last_input_tick)) {
                    ui->pending=TRUE; ui->pending_kind=kind; gate_input(FALSE);
                } else ca_say(speech,L"Nie wysłano akcji logowania. Sprawdź fokus gry.");
            }
        } else if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
            int next=move_selection(ui->selection,action,LG_COUNT); LoginLayout again; LoginModel repeated;
            if(lg_snapshot(menu,active,&again,&repeated) && !memcmp(&layout,&again,sizeof(layout)) &&
               !memcmp(&model,&repeated,sizeof(model)) && lg_format(&again,&repeated,(unsigned)next,text) && ca_say(speech,text)) ui->selection=next;
            else ui->announced=FALSE;
        }
    }
    gate_input_mode(ui->announced && !ui->pending && own_window_foreground(),1); return TRUE;
}

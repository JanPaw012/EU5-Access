typedef struct CreateUi {
    uintptr_t window,model; int selection; BOOL announced,state_notice,pending,armed;
    unsigned pending_kind,awaiting; DWORD deadline,armed_tick; LONG generation; BOOL submitted,creating;
    unsigned char digest[32]; WCHAR error[4096];
} CreateUi;
/* Account speech may contain an e-mail address or a server message. The
 * ordinary say() also logs its argument; this path logs only a fixed status. */
static BOOL ca_say(Speech *speech,const WCHAR *text) {
    if(!own_window_foreground() || speech->test()!=0) return FALSE;
    if(speech->cancel()!=0 || !own_window_foreground()) return FALSE;
    BOOL ok=speech->speak(text)==0;
    core_status(ok?L"Formularz konta: komunikat przekazany do NVDA.":L"NVDA nie przyjęła mowy formularza.");
    return ok;
}
static void ca_disarm(CreateUi *ui) { ui->armed=FALSE; SecureZeroMemory(ui->digest,sizeof(ui->digest)); }
static BOOL ca_confirmation_matches(const CreateUi *ui,const CreateModel *model,LONG generation,DWORD now,const unsigned char digest[32]) {
    return ui->armed && ui->selection==CA_SUBMIT && ui->model==model->address &&
        ui->generation==generation && now-ui->armed_tick<15000 && !memcmp(ui->digest,digest,32);
}
static void ca_result(CreateUi *ui,int *result,Speech *speech) {
    if(!ui->pending || !*result) return;
    int code=*result; *result=0; ui->pending=FALSE; ui->announced=TRUE;
    if(code==ACT_CA_EDITED) { ui->awaiting=1; ui->deadline=GetTickCount()+2000; }
    else if(code==ACT_MENU_DISPATCHED) {
        ui->awaiting=ui->pending_kind==CA_CANCEL?2:ui->pending_kind==CA_SUBMIT?3:4;
        if(ui->pending_kind==CA_SUBMIT) ui->submitted=TRUE;
        ui->deadline=GetTickCount()+3000;
    } else {
        const WCHAR *notice=code==ACT_CA_CANCELLED?L"Edycja anulowana. Dane w grze nie zostały zmienione.":
          code==ACT_EXPIRED?L"Nie zapisano. Zmienił się fokus lub stan formularza.":code==ACT_DISABLED?L"Kontrolka jest nieaktywna.":
          code==ACT_FAULT?L"Błąd wywołania. Aktywacja wyłączona do kolejnego startu gry.":
          code==ACT_OCCLUDED?L"Kontrolka jest zasłonięta.":L"Nie potwierdzono wykonania ani stanu kontrolki.";
        ca_say(speech,notice);
    }
}
/* TRUE claims this context, including a malformed active form. FALSE allows
 * the previously supported views/menu after a verified disappearance. */
static BOOL ca_step(CreateUi *ui,HMODULE self,const Menu *menu,Speech *speech,LONG generation) {
    uintptr_t active=ca_find_window(menu); CreateLayout layout; CreateModel model; WCHAR text[MAX_TESTER_SPEECH];
    if(!active) {
        if(ui->awaiting==2 || ui->awaiting==3 || ui->submitted) {
            WCHAR labels[MENU_COUNT][64]; uintptr_t ctx,root,special;
            if(ui->window && ca_active_window(menu,ui->window,FALSE) && read_menu(menu,labels)==CONTEXT_MENU &&
               menu_native_surface(menu,&ctx,&root,&special)) {
                ca_say(speech,ui->awaiting==2?L"Tworzenie konta zamknięte przyciskiem Anuluj. Powrót do menu.":
                    L"Formularz tworzenia konta zamknięty. Menu wróciło. Samo zamknięcie nie potwierdza utworzenia konta.");
                activation_log(L"create_account_hidden_menu_recognized",NULL,NULL,(int)ui->awaiting);
                SecureZeroMemory(ui,sizeof(*ui)); return FALSE;
            }
            if((LONG)(GetTickCount()-ui->deadline)<0) { gate_input(FALSE); return TRUE; }
            ui->awaiting=0; ca_say(speech,L"Nie potwierdzono wyniku działania formularza. Bieżące okno wymaga ponownego rozpoznania.");
        }
        if(ui->awaiting==4 && ui->pending_kind==CA_LOGIN)
            ca_say(speech,L"Formularz tworzenia konta zamknięty. Oczekiwanie na rozpoznanie okna logowania.");
        if(ui->window) SecureZeroMemory(ui,sizeof(*ui)); return FALSE;
    }
    if(ui->window!=active) { gate_input(FALSE); SecureZeroMemory(ui,sizeof(*ui)); ui->window=active; }
    uintptr_t context,root,special;
    if(!ca_snapshot(menu,active,&layout,&model) ||
       !native_surface(menu,layout.window,layout.button[4],layout.inner,&context,&root,&special) ||
       !credits_other_contexts(menu,context)) {
        ui->announced=FALSE; ca_disarm(ui);
        gate_input(FALSE);
        if(ui->awaiting && (LONG)(GetTickCount()-ui->deadline)>=0) ui->awaiting=0;
        if(!ui->state_notice) ui->state_notice=ca_say(speech,L"Tworzenie konta. Nie potwierdzono bieżącego okna i kontrolek; nawigacja wstrzymana.");
        return TRUE;
    }
    ui->state_notice=FALSE;
    if(ui->model && ui->model!=model.address) { ca_disarm(ui); ui->announced=FALSE; }
    ui->model=model.address;
    if(ui->awaiting==1) {
        gate_input(FALSE);
        ui->awaiting=0; ui->selection=(int)ui->pending_kind;
        if(ca_format(&layout,&model,ui->pending_kind,text)) {
            WCHAR combined[MAX_TESTER_SPEECH]; swprintf(combined,MAX_TESTER_SPEECH,L"Zapis potwierdzony w formularzu. %ls",text);
            ca_say(speech,combined); ui->announced=TRUE;
            activation_log(L"create_account_field_confirmed",NULL,NULL,(int)ui->pending_kind);
        }
        return TRUE;
    }
    if(ui->awaiting==2) {
        gate_input(FALSE);
        if((LONG)(GetTickCount()-ui->deadline)>=0) { ui->awaiting=0; ca_say(speech,L"Wywołano Anuluj, lecz formularz nadal jest otwarty."); }
        return TRUE;
    }
    if(ui->awaiting==3) {
        gate_input(FALSE);
        if(model.creating) {
            ui->awaiting=0; ui->creating=TRUE; ca_say(speech,L"Tworzenie konta w toku. Wynik zostanie odczytany z formularza.");
            activation_log(L"create_account_request_pending",NULL,NULL,1);
        } else {
            WCHAR error[4096];
            if(ca_widget_text(layout.error,error,4096,TRUE) && *error) { ui->awaiting=0; ui->submitted=FALSE; ca_say(speech,error); wcscpy(ui->error,error); }
            else if((LONG)(GetTickCount()-ui->deadline)>=0) { ui->awaiting=0; ui->submitted=FALSE; ca_say(speech,L"Nie potwierdzono wysłania formularza. Nie ponawiam rejestracji automatycznie."); }
        }
        return TRUE;
    }
    if(ui->awaiting==4) {
        gate_input(FALSE);
        if(ui->pending_kind==CA_LOGIN) {
            if((LONG)(GetTickCount()-ui->deadline)>=0) {
                ui->awaiting=0; ca_say(speech,L"Nie potwierdzono przejścia do logowania.");
            }
        } else {
            ui->awaiting=0; ca_say(speech,L"Wywołano odsyłacz. Oczekiwanie na rozpoznanie wewnętrznego okna dokumentu.");
        }
        return TRUE;
    }
    WCHAR error[4096];
    if(ui->creating && !model.creating) {
        ui->creating=FALSE; ui->submitted=FALSE; ca_disarm(ui); gate_input(FALSE);
        if(ca_widget_text(layout.error,error,4096,TRUE) && *error) { wcscpy(ui->error,error); ca_say(speech,error); }
        else ca_say(speech,L"Operacja tworzenia konta zakończyła oczekiwanie. Formularz nadal jest otwarty; nie potwierdzono utworzenia konta.");
        return TRUE;
    }
    if(ca_widget_text(layout.error,error,4096,TRUE) && wcscmp(error,ui->error)) {
        wcscpy(ui->error,error); if(*error) { ca_disarm(ui); ca_say(speech,error); return TRUE; }
    }
    if(!ui->announced) {
        gate_input(FALSE);
        if(ca_format(&layout,&model,(unsigned)ui->selection,text)) {
            WCHAR combined[MAX_TESTER_SPEECH];
            swprintf(combined,MAX_TESTER_SPEECH,L"Tworzenie konta. Góra i Dół wybierają pola; Enter edytuje lub aktywuje. End i Enter, albo Escape: Anuluj. %ls",text);
            ui->announced=ca_say(speech,combined);
        }
    } else {
        int action=take_input();
        if(action==NAV_ACTIVATE || action==NAV_BACK || action==NAV_TOGGLE) {
            unsigned kind=action==NAV_BACK?CA_CANCEL:(unsigned)ui->selection;
            unsigned char digest[32]={0};
            if(action==NAV_TOGGLE && kind!=CA_MARKETING) { ca_disarm(ui); ca_say(speech,L"Spacja przełącza tylko zgodę marketingową."); }
            else if(kind==CA_LEGAL || kind==CA_ERROR) { ca_disarm(ui); if(ca_format(&layout,&model,kind,text)) ca_say(speech,text); }
            else if(kind==CA_SUBMIT) {
                uint32_t flags;
                if(!read_exact(layout.button[2]+0xD8,&flags,4) || (flags&2u) || model.creating) {
                    ca_disarm(ui); ca_say(speech,L"Utwórz konto jest nieaktywne. Uzupełnij wymagane pola.");
                } else if(!ca_digest(&model,digest)) { ca_disarm(ui); ca_say(speech,L"Nie potwierdzono danych formularza. Rejestracja wstrzymana."); }
                else if(ca_confirmation_matches(ui,&model,generation,GetTickCount(),digest)) {
                    ca_disarm(ui);
                    if(request_ca_action(self,menu,&layout,&model,kind,TRUE,digest,last_input_tick)) { ui->pending=TRUE; ui->pending_kind=kind; }
                    else ca_say(speech,L"Nie wysłano rejestracji. Zmienił się fokus lub stan nawigacji.");
                } else {
                    ca_disarm(ui); ui->armed=TRUE; ui->armed_tick=GetTickCount(); ui->generation=generation; memcpy(ui->digest,digest,32);
                    ca_say(speech,L"Wysłanie formularza oznacza akceptację umowy użytkownika i polityki prywatności. Potwierdź drugim Enterem w ciągu 15 sekund. Zmiana pola lub danych anuluje potwierdzenie.");
                }
            } else {
                ca_disarm(ui);
                if(request_ca_action(self,menu,&layout,&model,kind,FALSE,NULL,last_input_tick)) { ui->pending=TRUE; ui->pending_kind=kind; }
                else ca_say(speech,L"Nie wysłano akcji formularza. Sprawdź fokus gry.");
            }
            SecureZeroMemory(digest,sizeof(digest));
        } else if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
            ca_disarm(ui); int next=move_selection(ui->selection,action,CA_COUNT);
            CreateLayout repeated; CreateModel rm;
            if(ca_snapshot(menu,active,&repeated,&rm) && !memcmp(&layout,&repeated,sizeof(layout)) && !memcmp(&model,&rm,sizeof(model)) &&
               ca_format(&repeated,&rm,(unsigned)next,text) && ca_say(speech,text)) ui->selection=next;
            else ui->announced=FALSE;
        }
    }
    gate_input_mode(!ui->pending && ui->announced && own_window_foreground(),4);
    return TRUE;
}

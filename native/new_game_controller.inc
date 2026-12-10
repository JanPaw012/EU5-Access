/* Welcome navigation never changes a preference or starts a game. Only a
 * fresh explicit activation reaches the existing HWND button transport. */
typedef struct NewGameUi {
    NewGameDocument *document;
    uintptr_t window,model;
    int selection;
    BOOL announced,notice,pending,awaiting,confirmation,unreadable;
    unsigned pending_kind,confirm_kind;
    DWORD deadline,confirm_deadline;
    NewGameLayout confirm_layout;
    NewGameModel confirm_model;
} NewGameUi;
static BOOL ng_same_owner(const NewGameModel *a,const NewGameModel *b) {
    return a->address==b->address && a->panel==b->panel && a->manager==b->manager && a->data==b->data &&
        a->records==b->records && a->record==b->record && a->type==b->type && a->record_count==b->record_count &&
        a->showing==1 && b->showing==1 && a->skip_setting==b->skip_setting;
}
static void ng_disarm(NewGameUi *ui) {
    if(!ui) return;
    ui->confirmation=FALSE;ui->confirm_deadline=0;
    SecureZeroMemory(&ui->confirm_layout,sizeof(ui->confirm_layout));
    SecureZeroMemory(&ui->confirm_model,sizeof(ui->confirm_model));
}
static void ng_clear(NewGameUi *ui) {
    if(!ui) return;
    if(ui->document) {SecureZeroMemory(ui->document,sizeof(*ui->document));HeapFree(GetProcessHeap(),0,ui->document);}
    SecureZeroMemory(ui,sizeof(*ui));
}
static void ng_invalidate(NewGameUi *ui) {
    if(ui) {ui->announced=FALSE;ui->notice=FALSE;ui->unreadable=FALSE;ng_disarm(ui);}
}
static void ng_result(NewGameUi *ui,int *result,Speech *speech) {
    if(!ui->pending || !*result) return;
    int code=*result;*result=0;ui->pending=FALSE;ng_disarm(ui);
    if(code==ACT_MENU_DISPATCHED) {ui->awaiting=TRUE;ui->deadline=GetTickCount()+(ui->pending_kind==NG_ANY?180000u:5000u);}
    else {ui->announced=FALSE;ca_say(speech,
        code==ACT_EXPIRED?L"Nie wykonano akcji. Zmienił się fokus lub stan okna nowej gry.":
        code==ACT_OCCLUDED?L"Kontrolka nowej gry jest zasłonięta.":
        code==ACT_DISABLED?L"Kontrolka nowej gry jest nieaktywna.":
        code==ACT_FAULT?L"Błąd wywołania. Aktywacja wyłączona do następnego startu gry.":
        L"Nie potwierdzono tożsamości i aktywności kontrolki nowej gry.");}
}
static BOOL ng_confirm(NewGameUi *ui,const NewGameDocument *doc,unsigned kind,Speech *speech) {
    DWORD now=GetTickCount();
    if(ui->confirmation && ui->confirm_kind==kind && (LONG)(now-ui->confirm_deadline)<0 &&
       !memcmp(&ui->confirm_layout,&doc->layout,sizeof(doc->layout)) &&
       !memcmp(&ui->confirm_model,&doc->model,sizeof(doc->model))) {ng_disarm(ui);return TRUE;}
    ng_disarm(ui);ui->confirm_kind=kind;ui->confirm_layout=doc->layout;ui->confirm_model=doc->model;
    ui->confirm_deadline=now+15000;
    ui->confirmation=ca_say(speech,kind==NG_RECOMMENDED?
        L"Przejście do rekomendowanych krajów. Naciśnij drugi Enter w ciągu 15 sekund, aby potwierdzić.":
        L"Przejście do wyboru dowolnego kraju. Naciśnij drugi Enter w ciągu 15 sekund, aby potwierdzić.");
    return FALSE;
}
/* Odmowa formatu jednej pozycji nie unieważnia już sprawdzonego dokumentu.
 * Komunikat umożliwia nawigację, ale nie zastępuje podpisu do aktywacji. */
static BOOL ng_speak_position(NewGameUi *ui,Speech *speech,BOOL opening) {
    WCHAR text[MAX_TESTER_SPEECH]={0},combined[MAX_TESTER_SPEECH]={0};BOOL spoken=FALSE;
    ui->unreadable=!ng_format(ui->document,(unsigned)ui->selection,text);
    if(!ui->unreadable) {
        if(opening) {
            int n=swprintf(combined,MAX_TESTER_SPEECH,L"Nowa gra. Góra i Dół zmieniają wybór; Home początek, End Zamknij. Enter aktywuje wybraną kontrolkę. %ls",text);
            if(n>0 && n<(int)MAX_TESTER_SPEECH) spoken=ca_say(speech,combined);
            else ui->unreadable=TRUE;
        } else spoken=ca_say(speech,text);
    }
    if(ui->unreadable) {
        ng_disarm(ui);
        spoken=ca_say(speech,L"Nie udało się odczytać tej pozycji nowej gry. Góra i Dół wybierają inne pozycje; Escape używa sprawdzonego przycisku Zamknij. Enter i Spacja na nieodczytanej pozycji są wstrzymane.");
    }
    SecureZeroMemory(text,sizeof(text));SecureZeroMemory(combined,sizeof(combined));return spoken;
}
static BOOL ng_step(NewGameUi *ui,HMODULE self,const Menu *menu,Speech *speech,BOOL *returned_menu) {
    *returned_menu=FALSE;
    if(ui->pending) {gate_input(FALSE);return TRUE;}
    if(ui->awaiting) {
        gate_input(FALSE);
        if(ui->pending_kind==NG_CLOSE && ng_hidden(menu,ui->window,ui->model) && lg_menu_return(menu)) {
            *returned_menu=ca_say(speech,L"Powitanie nowej gry zamknięte przyciskiem Zamknij. Powrót do menu.");
            activation_log(L"new_game_close_menu_recognized",NULL,NULL,1);ng_clear(ui);return FALSE;
        }
        if(ui->pending_kind==NG_SKIP && ui->document) {
            NewGameLayout layout={0};NewGameModel model={0};
            if(ng_snapshot(menu,ui->window,&layout,&model) && model.address==ui->model &&
               ng_same_owner(&model,&ui->document->model) &&
               !memcmp(&layout,&ui->document->layout,sizeof(layout)) &&
               model.skip_setting==ui->document->model.skip_setting && model.skip!=ui->document->model.skip) {
                ui->awaiting=FALSE;ui->announced=TRUE;
                ca_say(speech,model.skip?L"Pomijanie powitania zaznaczone. Gra wywołała zapis tej preferencji.":
                    L"Pomijanie powitania niezaznaczone. Gra wywołała zapis tej preferencji.");
                activation_log(L"new_game_skip_value_confirmed",NULL,NULL,1);
            }
        } else if(ui->pending_kind==NG_RECOMMENDED && nr_recognized(menu)) {
            ca_say(speech,L"Otwarty panel rekomendowanych krajów.");
            activation_log(L"new_game_recommended_recognized",NULL,NULL,1);ng_clear(ui);return FALSE;
        } else if(ui->pending_kind==NG_ANY && ng_any_recognized(menu)) {
            ca_say(speech,L"Otwarty ekran wyboru dowolnego kraju. Odczyt tego ekranu wymaga dalszej obsługi.");
            activation_log(L"new_game_country_select_recognized",NULL,NULL,1);ng_clear(ui);return FALSE;
        }
        if(ui->awaiting && (LONG)(GetTickCount()-ui->deadline)<0) return TRUE;
        if(ui->awaiting) {
            BOOL forward=ui->pending_kind==NG_ANY;
            ui->awaiting=FALSE;ui->announced=FALSE;
            ca_say(speech,L"Nie potwierdzono wyniku akcji nowej gry. Nie ponawiam jej automatycznie.");
            if(forward) {ng_clear(ui);return FALSE;}
        }
    }
    /* Main.showing can survive OnSinglePlayer. The independently recognized
     * active SinglePlayer view takes precedence over its former welcome. */
    if(nr_recognized(menu)) {ng_clear(ui);return FALSE;}
    uintptr_t window=0;NewGameModel main={0};
    if(!ng_find_checked(menu,&window,&main)) {
        if(nr_recognized(menu)) {ng_clear(ui);return FALSE;}
        /* A later frontend owns its context; a damaged active main panel
         * cannot make the underlying menu available. */
        if(!ui->window && !ld_flags(menu->panel,0x6020u)) return FALSE;
        gate_input(FALSE);ng_disarm(ui);ui->announced=FALSE;
        if(!ui->notice) ui->notice=ca_say(speech,L"Nie potwierdzono grafu okna nowej gry; nawigacja wstrzymana.");
        return TRUE;
    }
    if(!main.showing) {if(ui->window) ng_clear(ui);return FALSE;}
    if(ui->window && ui->window!=window) {gate_input(FALSE);ng_clear(ui);}
    ui->window=window;
    if(!ui->document) ui->document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->document));
    uintptr_t context=0,root=0,special=0;BOOL bindings=TRUE;
    if(ui->document && ng_document_load(menu,window,ui->document)) {
        for(unsigned i=0;i<4;++i) if(!ng_button_binding(&ui->document->layout,&ui->document->model,i)) bindings=FALSE;
    } else bindings=FALSE;
    if(!bindings || !native_surface(menu,window,ui->document->layout.button[NG_CLOSE],window,&context,&root,&special) ||
       !credits_other_contexts(menu,context)) {
        gate_input(FALSE);ng_disarm(ui);ui->announced=FALSE;
        if(!ui->notice) ui->notice=ca_say(speech,L"Nowa gra. Nie potwierdzono bieżącego modelu i kontrolek; nawigacja wstrzymana.");
        return TRUE;
    }
    NewGameDocument *doc=ui->document;
    if(ui->model && ui->model!=doc->model.address) {ui->selection=0;ng_invalidate(ui);}
    ui->model=doc->model.address;ui->notice=FALSE;ui->selection=move_selection(ui->selection,0,doc->count);
    if(ui->confirmation && ((LONG)(GetTickCount()-ui->confirm_deadline)>=0 ||
       memcmp(&ui->confirm_layout,&doc->layout,sizeof(doc->layout)) ||
       memcmp(&ui->confirm_model,&doc->model,sizeof(doc->model)))) ng_disarm(ui);
    WCHAR text[MAX_TESTER_SPEECH];
    if(!ui->announced) {
        gate_input(FALSE);
        ui->announced=ng_speak_position(ui,speech,TRUE);return TRUE;
    }
    gate_input_mode(own_window_foreground(),INPUT_MODE_NEW_GAME);
    int action=take_input();if(!action) return TRUE;
    if(!ng_document_current(menu,doc)) {gate_input(FALSE);ng_invalidate(ui);ca_say(speech,L"Zmienił się model nowej gry. Oczekiwanie na świeży odczyt.");return TRUE;}
    unsigned kind=action==NAV_BACK?NG_CLOSE:doc->item[ui->selection].kind;
    if(action==NAV_BACK || action==NAV_ACTIVATE || action==NAV_TOGGLE) {
        if(action!=NAV_BACK) {
            BOOL readable=!ui->unreadable && ng_format(doc,(unsigned)ui->selection,text);
            SecureZeroMemory(text,sizeof(text));
            if(!readable) {
                ui->unreadable=TRUE;ng_disarm(ui);
                ca_say(speech,L"Nie aktywowano nieodczytanej pozycji. Wybierz inną pozycję strzałkami; Escape używa sprawdzonego przycisku Zamknij.");return TRUE;
            }
        }
        if(kind>NG_CLOSE || (action==NAV_TOGGLE && kind!=NG_SKIP)) {ng_disarm(ui);ca_say(speech,L"Pozycja odczytowa. Góra i Dół wybierają kolejną pozycję.");return TRUE;}
        BOOL confirmed=FALSE;
        if(kind==NG_ANY || kind==NG_RECOMMENDED) {if(!ng_confirm(ui,doc,kind,speech)) return TRUE;confirmed=TRUE;}
        else ng_disarm(ui);
        gate_input(FALSE);
        if(request_ng_action(self,menu,doc,kind,confirmed,last_input_tick)) {ui->pending=TRUE;ui->pending_kind=kind;}
        else ca_say(speech,L"Nie potwierdzono żądania aktywacji kontrolki nowej gry.");
    } else if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
        ng_disarm(ui);ui->selection=move_selection(ui->selection,action,doc->count);
        if(!ng_speak_position(ui,speech,FALSE)) {ui->announced=FALSE;gate_input(FALSE);}
    }
    return TRUE;
}

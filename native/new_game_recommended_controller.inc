/* All movement is presentation-only. Enter may select a measured Scenario;
 * Graj is a different native operation with a separate confirmation. */
typedef struct NewGameRecommendedUi {
    NewGameRecommendedDocument *document;
    uintptr_t view,model;
    int selection;
    BOOL announced,notice,pending,awaiting,confirmation,unreadable;
    unsigned pending_kind,pending_index,confirm_kind,confirm_index;
    DWORD deadline,confirm_deadline;
    NewGameRecommendedLayout confirm_layout;
    NewGameRecommendedModel confirm_model;
} NewGameRecommendedUi;
static void nr_disarm(NewGameRecommendedUi *ui) {
    if(!ui) return;
    ui->confirmation=FALSE;ui->confirm_deadline=0;
    SecureZeroMemory(&ui->confirm_layout,sizeof(ui->confirm_layout));SecureZeroMemory(&ui->confirm_model,sizeof(ui->confirm_model));
}
static void nr_invalidate(NewGameRecommendedUi *ui) {
    if(ui) {ui->announced=FALSE;ui->notice=FALSE;ui->unreadable=FALSE;nr_disarm(ui);}
}
static void nr_clear(NewGameRecommendedUi *ui) {
    if(!ui) return;
    if(ui->document) {SecureZeroMemory(ui->document,sizeof(*ui->document));HeapFree(GetProcessHeap(),0,ui->document);}
    SecureZeroMemory(ui,sizeof(*ui));
}
static BOOL nr_expected_change(const NewGameRecommendedModel *fresh,const NewGameRecommendedModel *before,unsigned kind) {
    NewGameRecommendedModel expected=*before;
    if(kind==NR_SELECT) {
        expected.selected=fresh->selected;expected.selected_id=fresh->selected_id;expected.selected_index=fresh->selected_index;
        expected.null_scenario=fresh->null_scenario;
    }
    else if(kind==NR_SKIP) {
        expected.skip=fresh->skip;expected.skip_descriptor=fresh->skip_descriptor;
        expected.skip_representation=fresh->skip_representation;expected.skip_pointer=fresh->skip_pointer;
        expected.skip_field=fresh->skip_field;expected.skip_requirement=fresh->skip_requirement;
    } else return FALSE;
    return !memcmp(fresh,&expected,sizeof(expected));
}
static void nr_result(NewGameRecommendedUi *ui,int *result,Speech *speech) {
    if(!ui->pending || !*result) return;
    int code=*result;*result=0;ui->pending=FALSE;nr_disarm(ui);
    if(code==ACT_MENU_DISPATCHED) {ui->awaiting=TRUE;ui->deadline=GetTickCount()+
        ((ui->pending_kind==NR_ANY || ui->pending_kind==NR_PLAY)?180000u:8000u);}
    else {ui->announced=FALSE;ca_say(speech,
        code==ACT_EXPIRED?L"Nie wykonano akcji. Zmienił się fokus lub stan rekomendowanych krajów.":
        code==ACT_OCCLUDED?L"Kontrolka rekomendowanych krajów jest zasłonięta.":
        code==ACT_DISABLED?L"Kontrolka rekomendowanych krajów jest nieaktywna.":
        code==ACT_FAULT?L"Błąd wywołania. Aktywacja wyłączona do następnego startu gry.":
        L"Nie potwierdzono tożsamości i aktywności kontrolki rekomendowanych krajów.");}
}
static BOOL nr_confirm(NewGameRecommendedUi *ui,const NewGameRecommendedDocument *doc,unsigned kind,unsigned index,Speech *speech) {
    DWORD tick=GetTickCount();
    if(ui->confirmation && ui->confirm_kind==kind && ui->confirm_index==index && (LONG)(tick-ui->confirm_deadline)<0 &&
       !memcmp(&ui->confirm_layout,&doc->layout,sizeof(doc->layout)) &&
       !memcmp(&ui->confirm_model,&doc->model,sizeof(doc->model))) {nr_disarm(ui);return TRUE;}
    nr_disarm(ui);ui->confirm_kind=kind;ui->confirm_index=index;
    ui->confirm_layout=doc->layout;ui->confirm_model=doc->model;ui->confirm_deadline=tick+15000;
    if(kind==NR_ANY) ui->confirmation=ca_say(speech,L"Przejście do wyboru dowolnego kraju. Naciśnij drugi Enter w ciągu 15 sekund, aby potwierdzić.");
    else {
        WCHAR country[512]={0},message[768]={0};
        if(doc->model.selected && ca_widget_text(doc->layout.selected_name,country,512,FALSE) && ng_plain_rich_text(country,512)) {
            int n=swprintf(message,768,L"Rozpoczęcie nowej gry. Wybrany kraj: %ls. Naciśnij drugi Enter w ciągu 15 sekund, aby potwierdzić rozpoczęcie.",country);
            if(n>0 && n<768) ui->confirmation=ca_say(speech,message);
        } else ca_say(speech,L"Nie odczytano nazwy wybranego kraju. Potwierdzenie rozpoczęcia nie zostało uzbrojone; wybierz inną pozycję lub Wstecz.");
        SecureZeroMemory(country,sizeof(country));SecureZeroMemory(message,sizeof(message));
    }
    return FALSE;
}
/* Błąd formatu nie blokuje sprawdzonej listy ani niezależnego Wstecz.
 * Nieodczytany podpis nigdy nie staje się zgodą na Enter lub Spację. */
static BOOL nr_speak_position(NewGameRecommendedUi *ui,Speech *speech,BOOL opening) {
    WCHAR text[MAX_TESTER_SPEECH]={0},message[MAX_TESTER_SPEECH]={0};BOOL spoken=FALSE;
    ui->unreadable=!nr_format(ui->document,(unsigned)ui->selection,text);
    if(!ui->unreadable) {
        if(opening) {
            int n=swprintf(message,MAX_TESTER_SPEECH,L"Rekomendowane kraje. Góra i Dół czytają listę. Enter wybiera kraj; End wybiera Wstecz. %ls",text);
            if(n>0 && n<(int)MAX_TESTER_SPEECH) spoken=ca_say(speech,message);
            else ui->unreadable=TRUE;
        } else spoken=ca_say(speech,text);
    }
    if(ui->unreadable) {
        nr_disarm(ui);
        spoken=ca_say(speech,L"Nie udało się odczytać tej pozycji rekomendowanych krajów. Góra i Dół wybierają inne pozycje; Escape używa sprawdzonego przycisku Wstecz. Enter i Spacja na nieodczytanej pozycji są wstrzymane.");
    }
    SecureZeroMemory(text,sizeof(text));SecureZeroMemory(message,sizeof(message));return spoken;
}
static BOOL nr_step(NewGameRecommendedUi *ui,HMODULE self,const Menu *menu,Speech *speech,BOOL *returned_menu) {
    BOOL selection_ack=FALSE;
    *returned_menu=FALSE;
    if(ui->pending) {gate_input(FALSE);return TRUE;}
    if(ui->awaiting) {
        gate_input(FALSE);
        if(ui->pending_kind==NR_BACK && nr_hidden(menu,ui->view,ui->model) && lg_menu_return(menu)) {
            *returned_menu=ca_say(speech,L"Rekomendowane kraje zamknięte przyciskiem Wstecz. Powrót do menu.");
            activation_log(L"new_game_recommended_back_menu_recognized",NULL,NULL,1);nr_clear(ui);return FALSE;
        }
        if((ui->pending_kind==NR_SELECT || ui->pending_kind==NR_SKIP) && ui->document) {
            NewGameRecommendedLayout layout={0};NewGameRecommendedModel model={0};
            if(nr_snapshot(menu,ui->view,&layout,&model) && nr_expected_change(&model,&ui->document->model,ui->pending_kind) &&
               (ui->pending_kind==NR_SELECT?(ui->pending_index<NR_SCENARIO_COUNT &&
                  model.selected==ui->document->model.scenario[ui->pending_index].address &&
                  model.selected_id==ui->document->model.scenario[ui->pending_index].id):
                  (!memcmp(&layout,&ui->document->layout,sizeof(layout)) && model.skip!=ui->document->model.skip))) {
                ui->awaiting=FALSE;nr_disarm(ui);
                if(ui->pending_kind==NR_SELECT) {
                    ui->selection=7;ui->announced=FALSE;selection_ack=TRUE;
                    ca_say(speech,L"Wybór kraju potwierdzony. Kampania nie została rozpoczęta.");
                    activation_log(L"new_game_scenario_selected",NULL,NULL,1);
                } else {
                    ca_say(speech,model.skip?L"Pomijanie samouczka zaznaczone. Gra wywołała zapis tej preferencji.":
                        L"Pomijanie samouczka niezaznaczone. Gra wywołała zapis tej preferencji.");
                    activation_log(L"new_game_playthrough_skip_confirmed",NULL,NULL,1);
                }
            }
        } else if((ui->pending_kind==NR_ANY && ng_any_recognized(menu)) ||
                  (ui->pending_kind==NR_PLAY && ng_session_prepared(menu))) {
            ca_say(speech,ui->pending_kind==NR_ANY?L"Otwarty ekran wyboru dowolnego kraju. Odczyt tego ekranu wymaga dalszej obsługi.":
                L"Gra przygotowała nową sesję. Rozpoczęcie kampanii nie zostało jeszcze potwierdzone. Odczyt kolejnego ekranu wymaga dalszej obsługi.");
            activation_log(ui->pending_kind==NR_ANY?L"new_game_country_select_recognized":L"new_game_session_prepared",NULL,NULL,1);
            nr_clear(ui);return FALSE;
        }
        if(ui->awaiting && (LONG)(GetTickCount()-ui->deadline)<0) return TRUE;
        if(ui->awaiting) {
            BOOL forward=ui->pending_kind==NR_ANY || ui->pending_kind==NR_PLAY;
            ui->awaiting=FALSE;ui->announced=FALSE;
            ca_say(speech,L"Nie potwierdzono wyniku akcji rekomendowanych krajów. Nie ponawiam jej automatycznie.");
            if(forward) {nr_clear(ui);return FALSE;}
        }
    }
    uintptr_t view=0;
    if(!nr_find_checked(menu,&view)) {
        gate_input(FALSE);nr_disarm(ui);ui->announced=FALSE;
        if(!ui->notice) ui->notice=ca_say(speech,L"Nie potwierdzono grafu rekomendowanych krajów; nawigacja wstrzymana.");
        return TRUE;
    }
    if(!view || ld_flags(view,0x6038u)) {if(ui->view) nr_clear(ui);return FALSE;}
    if(ui->view && ui->view!=view) {gate_input(FALSE);nr_clear(ui);}
    ui->view=view;
    BOOL prior_loaded=ui->document && ui->document->loaded;
    unsigned prior_count=prior_loaded?ui->document->count:0;
    uintptr_t prior_selected=prior_loaded?ui->document->model.selected:0;
    NewGameRecommendedItem prior_item={NR_TITLE,0};
    if(prior_loaded && ui->selection>=0 && (unsigned)ui->selection<prior_count)
        prior_item=ui->document->item[ui->selection];
    if(!ui->document) ui->document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->document));
    uintptr_t context=0,root=0,special=0;
    if(!ui->document || !nr_document_load(menu,view,ui->document) ||
       !nr_button_binding(&ui->document->layout,&ui->document->model,NR_BACK,0) ||
       !native_surface(menu,view,ui->document->layout.back,view,&context,&root,&special) ||
       !credits_other_contexts(menu,context)) {
        gate_input(FALSE);nr_disarm(ui);ui->announced=FALSE;
        if(!ui->notice) ui->notice=ca_say(speech,L"Rekomendowane kraje. Nie potwierdzono bieżącego modelu i kontrolek; nawigacja wstrzymana.");
        return TRUE;
    }
    NewGameRecommendedDocument *doc=ui->document;
    if(ui->model && ui->model!=doc->model.address) {ui->selection=0;nr_invalidate(ui);}
    else if(prior_loaded && (prior_count!=doc->count || prior_selected!=doc->model.selected)) {
        /* Keep the logical role after an external choice; never allow a
         * remembered numeric position to activate a different button. */
        if(!selection_ack) {
            ui->selection=0;
            for(unsigned i=0;i<doc->count;++i)
                if(doc->item[i].kind==prior_item.kind && doc->item[i].index==prior_item.index) {ui->selection=(int)i;break;}
        }
        gate_input(FALSE);nr_invalidate(ui);
    }
    ui->model=doc->model.address;ui->notice=FALSE;ui->selection=move_selection(ui->selection,0,doc->count);
    if(ui->confirmation && ((LONG)(GetTickCount()-ui->confirm_deadline)>=0 ||
       memcmp(&ui->confirm_layout,&doc->layout,sizeof(doc->layout)) ||
       memcmp(&ui->confirm_model,&doc->model,sizeof(doc->model)))) nr_disarm(ui);
    WCHAR text[MAX_TESTER_SPEECH];
    if(!ui->announced) {
        gate_input(FALSE);
        ui->announced=nr_speak_position(ui,speech,TRUE);return TRUE;
    }
    gate_input_mode(own_window_foreground(),INPUT_MODE_NEW_GAME);int action=take_input();if(!action) return TRUE;
    if(!nr_document_current(menu,doc)) {gate_input(FALSE);nr_invalidate(ui);ca_say(speech,L"Zmienił się model rekomendowanych krajów. Oczekiwanie na świeży odczyt.");return TRUE;}
    unsigned kind=action==NAV_BACK?NR_BACK:doc->item[ui->selection].kind,index=action==NAV_BACK?0:doc->item[ui->selection].index;
    if(action==NAV_BACK || action==NAV_ACTIVATE || action==NAV_TOGGLE) {
        if(action!=NAV_BACK) {
            BOOL readable=!ui->unreadable && nr_format(doc,(unsigned)ui->selection,text);
            SecureZeroMemory(text,sizeof(text));
            if(!readable) {
                ui->unreadable=TRUE;nr_disarm(ui);
                ca_say(speech,L"Nie aktywowano nieodczytanej pozycji. Wybierz inną pozycję strzałkami; Escape używa sprawdzonego przycisku Wstecz.");return TRUE;
            }
        }
        if(kind>NR_BACK || (action==NAV_TOGGLE && kind!=NR_SKIP)) {nr_disarm(ui);ca_say(speech,L"Pozycja odczytowa. Góra i Dół wybierają kolejną pozycję.");return TRUE;}
        BOOL confirmed=FALSE;
        if(kind==NR_ANY || kind==NR_PLAY) {if(!nr_confirm(ui,doc,kind,index,speech)) return TRUE;confirmed=TRUE;}
        else nr_disarm(ui);
        gate_input(FALSE);
        if(request_nr_action(self,menu,doc,kind,index,confirmed,last_input_tick)) {ui->pending=TRUE;ui->pending_kind=kind;ui->pending_index=index;}
        else ca_say(speech,L"Nie potwierdzono żądania aktywacji kontrolki rekomendowanych krajów.");
    } else if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
        nr_disarm(ui);ui->selection=move_selection(ui->selection,action,doc->count);
        if(!nr_speak_position(ui,speech,FALSE)) {ui->announced=FALSE;gate_input(FALSE);}
    }
    return TRUE;
}

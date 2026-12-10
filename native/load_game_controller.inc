/* Read-only presentation and one measured native Back action. Navigation
 * never selects/loads/deletes a save and never starts input capture. */
typedef struct LoadGameUi {
    LoadGameDocument *document;
    uintptr_t view,model,list;
    int selection;
    BOOL announced,notice,pending,awaiting;
    DWORD deadline;
} LoadGameUi;
static void ld_clear(LoadGameUi *ui) {
    if(!ui) return;
    if(ui->document) {SecureZeroMemory(ui->document,sizeof(*ui->document));HeapFree(GetProcessHeap(),0,ui->document);}
    SecureZeroMemory(ui,sizeof(*ui));
}
static void ld_invalidate(LoadGameUi *ui) {
    if(ui) {ui->announced=FALSE;ui->notice=FALSE;}
}
static void ld_result(LoadGameUi *ui,int *result,Speech *speech) {
    if(!ui->pending || !*result) return;
    int code=*result;*result=0;ui->pending=FALSE;
    if(code==ACT_MENU_DISPATCHED) {ui->awaiting=TRUE;ui->deadline=GetTickCount()+3000;}
    else {ui->announced=FALSE;ca_say(speech,
        code==ACT_EXPIRED?L"Nie wykonano akcji. Zmienił się fokus lub stan okna wczytywania.":
        code==ACT_OCCLUDED?L"Przycisk Wstecz jest zasłonięty.":
        code==ACT_DISABLED?L"Przycisk Wstecz jest nieaktywny.":
        code==ACT_FAULT?L"Błąd wywołania. Aktywacja wyłączona do następnego startu gry.":
        L"Nie potwierdzono tożsamości i aktywności przycisku Wstecz.");}
}
static BOOL ld_step(LoadGameUi *ui,HMODULE self,const Menu *menu,Speech *speech,BOOL *returned_menu) {
    *returned_menu=FALSE;
    /* A HWND result may become ready between the worker's poll and this
     * step. Keep its owner until ld_result consumes it; never reopen input. */
    if(ui->pending) {gate_input(FALSE);return TRUE;}
    if(ui->awaiting) {
        gate_input(FALSE);
        if(ld_hidden(menu,ui->view,ui->model,ui->list) && lg_menu_return(menu)) {
            *returned_menu=ca_say(speech,L"Okno wczytywania zamknięte przyciskiem Wstecz. Powrót do menu.");
            activation_log(L"load_game_back_menu_recognized",NULL,NULL,1);ld_clear(ui);return FALSE;
        }
        if((LONG)(GetTickCount()-ui->deadline)<0) return TRUE;
        ui->awaiting=FALSE;ui->announced=FALSE;
        ca_say(speech,L"Nie potwierdzono powrotu z okna wczytywania. Nie ponawiam akcji automatycznie.");
    }
    uintptr_t view=0;
    if(!ld_find_view_checked(menu,&view)) {
        gate_input(FALSE);ui->announced=FALSE;
        if(!ui->notice) ui->notice=ca_say(speech,L"Nie potwierdzono grafu okna wczytywania; nawigacja wstrzymana.");
        return TRUE;
    }
    /* A failed full model is not a hidden window. Reserve the context for
     * every present view except the independently measured hidden flags. */
    if(!view || ld_flags(view,0x6038u)) {
        if(ui->view) {gate_input(FALSE);ld_clear(ui);}
        return FALSE;
    }
    if(ui->view && ui->view!=view) {gate_input(FALSE);ld_clear(ui);}
    ui->view=view;
    if(!ui->document) ui->document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->document));
    uintptr_t context,root,special;
    if(!ui->document || !ld_document_load(menu,view,ui->document) || !ui->document->loaded ||
       !ld_back_binding(&ui->document->layout,&ui->document->model) ||
       !native_surface(menu,view,ui->document->layout.back,ui->document->layout.inner,&context,&root,&special) ||
       !credits_other_contexts(menu,context)) {
        gate_input(FALSE);ui->announced=FALSE;
        if(!ui->notice) ui->notice=ca_say(speech,L"Wczytaj grę. Nie potwierdzono bieżącego modelu i przycisku Wstecz; nawigacja wstrzymana.");
        return TRUE;
    }
    LoadGameDocument *doc=ui->document;
    if(ui->model && (ui->model!=doc->model.address || ui->list!=doc->model.list)) {
        ui->selection=0;ui->announced=FALSE;
    }
    ui->model=doc->model.address;ui->list=doc->model.list;ui->notice=FALSE;
    ui->selection=move_selection(ui->selection,0,doc->count);
    WCHAR text[MAX_TESTER_SPEECH];
    if(!ui->announced) {
        gate_input(FALSE);
        if(ld_format(doc,(unsigned)ui->selection,text)) {
            WCHAR combined[MAX_TESTER_SPEECH];
            int n=swprintf(combined,MAX_TESTER_SPEECH,L"Wczytaj grę. Góra i Dół zmieniają wybór. Home wybiera początek, End przycisk Wstecz. Enter na Wstecz lub Escape wraca do menu. %ls",text);
            if(n>0 && n<(int)MAX_TESTER_SPEECH) ui->announced=ca_say(speech,combined);
            SecureZeroMemory(combined,sizeof(combined));
        }
        SecureZeroMemory(text,sizeof(text));return TRUE;
    }
    gate_input_mode(own_window_foreground(),1);
    int action=take_input();
    if(!action) return TRUE;
    if(!ld_document_current(menu,doc)) {
        gate_input(FALSE);ui->announced=FALSE;
        ca_say(speech,L"Zmienił się model okna wczytywania. Oczekiwanie na świeży odczyt.");
        return TRUE;
    }
    if(action==NAV_BACK || (action==NAV_ACTIVATE && ui->selection==(int)doc->count-1)) {
        gate_input(FALSE);
        if(request_ld_back(self,menu,&doc->layout,&doc->model,last_input_tick)) ui->pending=TRUE;
        else ca_say(speech,L"Nie potwierdzono żądania aktywacji przycisku Wstecz.");
    } else if(action==NAV_ACTIVATE) {
        ca_say(speech,L"Pozycja odczytowa. Wczytywanie zapisów wymaga potwierdzenia ich rzeczywistych przycisków.");
    } else if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
        ui->selection=move_selection(ui->selection,action,doc->count);
        if(ld_format(doc,(unsigned)ui->selection,text)) ca_say(speech,text);
        SecureZeroMemory(text,sizeof(text));
    }
    return TRUE;
}

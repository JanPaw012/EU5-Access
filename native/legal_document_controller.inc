typedef struct LegalUi {
    LegalLayout layout; CreditsDocument doc; BOOL announced,notice,pending;
    unsigned awaiting; DWORD deadline;
} LegalUi;
static void legal_clear(LegalUi *ui) { credits_document_clear(&ui->doc); ZeroMemory(ui,sizeof(*ui)); }
static void legal_result(LegalUi *ui,int *result,Speech *speech) {
    if(!ui->pending || !*result) return;
    int code=*result; *result=0; ui->pending=FALSE;
    if(code==ACT_MENU_DISPATCHED) { ui->awaiting=1; ui->deadline=GetTickCount()+3000; }
    else ca_say(speech,code==ACT_OCCLUDED?L"Dokument jest zasłonięty. Nie wykonano zamknięcia.":
         code==ACT_EXPIRED?L"Zmienił się fokus lub stan dokumentu. Nie wykonano akcji.":L"Nie potwierdzono akcji dokumentu.");
}
static unsigned legal_body_count(const LegalUi *ui) { return ui->doc.count?ui->doc.count:1; }
static BOOL legal_format(const LegalUi *ui,int selection,WCHAR out[MAX_TESTER_SPEECH]) {
    unsigned body=legal_body_count(ui);
    if(selection<0 || (unsigned)selection>=body+2) return FALSE;
    if(!selection) return ca_widget_text(ui->layout.title,out,MAX_TESTER_SPEECH,FALSE);
    if((unsigned)selection<=body) {
        if(!ui->doc.count) { wcscpy(out,L"Tekst dokumentu nie jest obecnie dostępny."); return TRUE; }
        swprintf(out,MAX_TESTER_SPEECH,L"%ls%ls",ui->doc.lines[selection-1].heading?L"Nagłówek. ":L"",
                 ui->doc.text+ui->doc.lines[selection-1].offset); return TRUE;
    }
    wcscpy(out,L"OK. Przycisk: oznacza dokument jako przeczytany i zamyka okno. Nie akceptuje umowy ani nie tworzy konta.");
    return TRUE;
}
static BOOL legal_hidden(const Menu *menu,const LegalLayout *l) {
    uint32_t flags,type; uintptr_t model;
    return gui_roots_match_found(&menu->found) && ach_vt(l->window,WINDOW_VTABLE_RVA) && object_name_is(l->window,"legal_docs_viewer") &&
        read_exact(l->window+0xD8,&flags,4) && (flags&8u) && (flags&0xFFFE7u)==0x24000u &&
        read_exact((uintptr_t)GetModuleHandleW(NULL)+0x8443EBCu,&type,4) && legal_model_at(l->window,type,&model) && model==l->model;
}
static BOOL legal_step(LegalUi *ui,HMODULE self,const Menu *menu,Speech *speech) {
    uintptr_t active=legal_find(menu),ctx,root,special; LegalLayout l; WCHAR text[MAX_TESTER_SPEECH];
    if(ui->awaiting==2) {
        if((LONG)(GetTickCount()-ui->deadline)<0) { gate_input(FALSE); return TRUE; }
        legal_clear(ui); return FALSE;
    }
    if(ui->awaiting==1) {
        gate_input(FALSE);
        CreateLayout ca; CreateModel model; uintptr_t account=ca_find_window(menu); WCHAR labels[MENU_COUNT][64];
        LoginLayout login; LoginModel login_model; uintptr_t login_window=lg_find_window(menu);
        BOOL returned=login_window ? lg_snapshot(menu,login_window,&login,&login_model) &&
            native_surface(menu,login.window,login.button[3],login.inner,&ctx,&root,&special) && credits_other_contexts(menu,ctx) :
            account ? ca_snapshot(menu,account,&ca,&model) &&
            native_surface(menu,ca.window,ca.button[4],ca.inner,&ctx,&root,&special) && credits_other_contexts(menu,ctx) :
            read_menu(menu,labels)==CONTEXT_MENU && menu_native_surface(menu,&ctx,&root,&special);
        if(!active && legal_hidden(menu,&ui->layout) && returned) {
            ca_say(speech,L"Dokument zamknięty przyciskiem OK.");
            activation_log(L"legal_hidden_return_recognized",NULL,NULL,2);
            ui->awaiting=2; ui->deadline=GetTickCount()+2000; return TRUE;
        }
        if((LONG)(GetTickCount()-ui->deadline)>=0) { ui->awaiting=0; ca_say(speech,L"Nie potwierdzono powrotu po zamknięciu dokumentu."); }
        return TRUE;
    }
    if(!active) { if(ui->layout.window) legal_clear(ui); return FALSE; }
    if(!legal_layout(menu,active,&l) || !native_surface(menu,l.window,l.ok,l.window,&ctx,&root,&special) || !credits_other_contexts(menu,ctx)) {
        gate_input(FALSE); ui->announced=FALSE;
        if(!ui->notice) ui->notice=ca_say(speech,L"Dokument prawny. Nie potwierdzono bieżącego okna; nawigacja wstrzymana.");
        return TRUE;
    }
    ui->notice=FALSE;
    unsigned char header[16]={0};
    /* Cache a failed header read as well, so unavailable text does not reset
     * the close controls on every poll. Retry when the header is readable. */
    if(!read_exact(l.text+0x3C8,header,16)) ZeroMemory(header,sizeof(header));
    if(memcmp(&l,&ui->layout,sizeof(l)) || !ui->doc.loaded || memcmp(header,ui->doc.header,16)) {
        gate_input(FALSE); legal_clear(ui); ui->layout=l;
        if(!legal_load(&l,&ui->doc)) {
            /* Do not mark an unreadable document viewed automatically. */
            ui->doc.loaded=TRUE; ca_say(speech,L"Nie udało się wiarygodnie odczytać dokumentu. Aktywacja OK wstrzymana.");
            memcpy(ui->doc.header,header,16);
        }
    }
    if(!ui->announced) {
        gate_input(FALSE);
        if(legal_format(ui,ui->doc.selection,text)) {
            WCHAR intro[MAX_TESTER_SPEECH];
            swprintf(intro,MAX_TESTER_SPEECH,L"Wewnętrzne okno dokumentu prawnego. Góra i Dół czytają tekst. End wybiera OK, które oznacza dokument jako przeczytany i zamyka okno. %ls",text);
            ui->announced=ca_say(speech,intro);
        }
    } else {
        int action=take_input(); unsigned body=legal_body_count(ui),count=body+2;
        if(action==NAV_BACK) ca_say(speech,L"Dokument zamyka rzeczywisty przycisk OK. End go wybiera, Enter oznacza dokument jako przeczytany i zamyka okno.");
        else if(action==NAV_ACTIVATE && (unsigned)ui->doc.selection==body+1) {
            if(!ui->doc.count) ca_say(speech,L"Nie oznaczono dokumentu jako przeczytanego. Brak wiarygodnie odczytanej treści.");
            else if(legal_request(self,menu,&l,last_input_tick)) { ui->pending=TRUE; gate_input(FALSE); }
            else ca_say(speech,L"Nie wysłano akcji dokumentu. Sprawdź fokus gry.");
        } else if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
            int next=move_selection(ui->doc.selection,action,count); LegalLayout again;
            if(legal_layout(menu,active,&again) && !memcmp(&l,&again,sizeof(l)) && legal_format(ui,next,text) && ca_say(speech,text)) ui->doc.selection=next;
            else ui->announced=FALSE;
        } else if(action==NAV_ACTIVATE && legal_format(ui,ui->doc.selection,text)) ca_say(speech,text);
    }
    gate_input_mode(ui->announced && !ui->pending && own_window_foreground(),1); return TRUE;
}

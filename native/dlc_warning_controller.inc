/* Modal presentation has priority over the covered Mods panel. Only an
 * explicit choice queues a native button, never a retry or automatic OK. */
typedef struct DlcWarningUi {
    DlcWarningLayout layout;
    int selection;
    BOOL announced,notice,pending,awaiting,armed;
    unsigned kind;
    DWORD deadline,armed_at;
    LONG generation;
    unsigned char guard[32],draft[32];
} DlcWarningUi;
static void dw_disarm(DlcWarningUi *ui) {
    ui->armed=FALSE;SecureZeroMemory(ui->guard,32);
}
static void dw_result(DlcWarningUi *ui,DlcModsUi *mods,int *result,Speech *speech) {
    if(!ui->pending || !*result)return;
    int code=*result;*result=0;ui->pending=FALSE;
    if(code==ACT_MENU_DISPATCHED) {
        ui->awaiting=TRUE;ui->deadline=GetTickCount()+5000;
        if(ui->kind==DW_ACCEPT && ui->layout.origin==DW_APPLY) {
            mods->apply_source=ui->layout.source;memcpy(mods->apply_draft,ui->draft,32);
            mods->apply_wait=TRUE;mods->apply_started=FALSE;mods->apply_warning=FALSE;
            mods->apply_menu_seen=FALSE;mods->apply_phase_seen=LOADING_PHASE_UNKNOWN;mods->apply_focus_lost=FALSE;
            mods->apply_deadline=GetTickCount()+180000;mods->apply_refresh=GetTickCount()+1000;
        }
        activation_log(L"dlc_warning_button_dispatched",NULL,NULL,
                       (int)(ui->layout.origin*10u+ui->kind));return;
    }
    ui->announced=TRUE;ca_say(speech,
        code==ACT_EXPIRED?L"Nie wykonano przycisku ostrzeżenia. Żądanie wygasło lub zmienił się fokus albo zestaw.":
        code==ACT_OCCLUDED?L"Przycisk ostrzeżenia jest zasłonięty. Akcji nie ponawiam.":
        code==ACT_DISABLED?L"Przycisk ostrzeżenia jest nieaktywny.":
        L"Nie potwierdzono wykonania przycisku ostrzeżenia. Akcji nie ponawiam.");
}
static BOOL dw_detached_panel(const Menu *menu,const DlcWarningLayout *saved,DlcModsSnapshot *out) {
    uintptr_t children[256],context=0,root=0,special=0;uint32_t count=0;BOOL known=FALSE;
    if(!saved->window || !gui_roots_match_found(&menu->found))return FALSE;
    for(unsigned i=0;i<menu->found.tool_dialog_count;++i)
        if(menu->found.tool_dialogs[i].parent==saved->root)known=TRUE;
    if(!known || !dw_confirmation_layer(saved->parent,saved->context,saved->root) ||
       !gui_tree_children(saved->parent,children,&count))return FALSE;
    for(unsigned i=0;i<count;++i)if(children[i]==saved->window)return FALSE;
    /* Do not read the removed window, controller or notification. */
    DlcModsSnapshot s,repeat;
    if(!dm_snapshot(menu,&s) || !s.open || s.mods!=saved->source.mods || s.window!=saved->source.window ||
       !native_surface(menu,s.window,s.button,s.window,&context,&root,&special) ||
       !credits_other_contexts(menu,context) || !dm_snapshot(menu,&repeat) || memcmp(&s,&repeat,sizeof(s)))return FALSE;
    *out=s;return TRUE;
}
static BOOL dw_speak(DlcWarningUi *ui,Speech *speech) {
    WCHAR text[MAX_TESTER_SPEECH];return dw_format(&ui->layout,(unsigned)ui->selection,text) && ca_say(speech,text);
}
static BOOL dw_step(DlcWarningUi *ui,DlcModsUi *mods,HMODULE self,const Menu *menu,Speech *speech,LONG generation) {
    uintptr_t active=dw_find(menu),context=0,root=0,special=0;
    DlcWarningLayout l,again;
    if(!active) {
        if(ui->awaiting && ui->kind==DW_ACCEPT && ui->layout.origin==DW_APPLY) {
            /* Full completion is still proved by dap_wait, including fresh
             * roots/menu/resources and active draft. Disappearance isn't it. */
            SecureZeroMemory(ui,sizeof(*ui));
            ca_say(speech,L"OK wywołane. Oczekuję na przeładowanie zasobów i świeże menu. Nie ponawiaj Zastosuj.");
            return TRUE;
        }
        DlcModsSnapshot panel;
        if(ui->layout.window && dw_detached_panel(menu,&ui->layout,&panel)) {
            unsigned kind=ui->kind,origin=ui->layout.origin;BOOL owned=ui->awaiting;
            mods->awaiting=FALSE;mods->kind=0;mods->notice=FALSE;mods->announced=TRUE;
            mods->observed=panel;mods->had_open=TRUE;dmc_forget(mods);
            if(owned && kind==DW_ACCEPT && origin==DW_SAVE) {
                unsigned char saved=0;
                if(!read_exact(panel.mods+0x14A,&saved,1) || saved!=1) {
                    if((LONG)(GetTickCount()-ui->deadline)<0){gate_input(FALSE);return TRUE;}
                    ca_say(speech,L"Ostrzeżenie zamknięte, lecz nie potwierdzono zlecenia zapisu. Akcji nie ponawiam.");
                } else ca_say(speech,L"Ostrzeżenie zamknięte przyciskiem OK. Zapis zlecony grze. Powrót do panelu Mody i DLC.");
            } else ca_say(speech,owned?L"Ostrzeżenie zamknięte przyciskiem Anuluj. Operacji nie kontynuowano. Powrót do panelu Mody i DLC.":
                                         L"Ostrzeżenie zamknięte. Powrót do panelu Mody i DLC.");
            activation_log(L"dlc_warning_gone_panel_recognized",NULL,NULL,owned?(int)(origin*10u+kind):0);
            SecureZeroMemory(ui,sizeof(*ui));return TRUE;
        }
        if(ui->layout.window && ui->awaiting && (LONG)(GetTickCount()-ui->deadline)<0) {gate_input(FALSE);return TRUE;}
        if(ui->awaiting)ca_say(speech,L"Nie potwierdzono powrotu po przycisku ostrzeżenia. Akcji nie ponawiam.");
        SecureZeroMemory(ui,sizeof(*ui));return FALSE;
    }
    if(ui->pending){gate_input(FALSE);return TRUE;}
    if(!dw_snapshot(menu,active,&l) || !native_surface(menu,l.window,l.cancel,l.window,&context,&root,&special) ||
       !credits_other_contexts(menu,context)) {
        dw_disarm(ui);gate_input(FALSE);ui->announced=FALSE;
        if(!ui->notice)ui->notice=ca_say(speech,L"Ostrzeżenie o zestawie modów. Nie potwierdzono bieżącego modelu lub przycisków. Escape pozostaje klawiszem gry.");
        if(ui->awaiting && (LONG)(GetTickCount()-ui->deadline)>=0)ui->awaiting=FALSE;
        return TRUE;
    }
    if(ui->layout.window && memcmp(&ui->layout,&l,sizeof(l))) {
        if(ui->awaiting){
            gate_input(FALSE);
            if((LONG)(GetTickCount()-ui->deadline)>=0) {
                ui->awaiting=FALSE;ui->announced=TRUE;
                ca_say(speech,L"Zmienił się model ostrzeżenia. Wyniku przycisku nie potwierdzono; akcji nie ponawiam.");
            }
            return TRUE;
        }
        dw_disarm(ui);ui->announced=FALSE;ui->selection=0;
    }
    if(!ui->layout.window) {
        /* The original Save/Apply stopped at a modal question. Its dispatch
         * is not an acknowledgement; no covered-panel timeout may interrupt. */
        mods->awaiting=FALSE;mods->kind=0;mods->notice=FALSE;mods->announced=FALSE;dap_disarm(mods);
        if(l.origin==DW_APPLY){mods->apply_wait=FALSE;mods->apply_warning=FALSE;}
        activation_log(L"dlc_warning_open_recognized",NULL,NULL,(int)l.origin);
    }
    ui->layout=l;ui->notice=FALSE;
    if(ui->awaiting) {
        gate_input(FALSE);
        if((LONG)(GetTickCount()-ui->deadline)>=0) {
            ui->awaiting=FALSE;ui->announced=TRUE;
            ca_say(speech,L"Nie potwierdzono zamknięcia ostrzeżenia. Akcji nie ponawiam.");
        }
        return TRUE;
    }
    if(!ui->announced) {
        WCHAR body[MAX_TESTER_SPEECH],intro[MAX_TESTER_SPEECH];
        if(dw_format(&l,DW_BODY,body)) {
            _snwprintf(intro,MAX_TESTER_SPEECH,L"Problemy z zestawem modów. %ls Góra i Dół czytają pozycje. End wybiera OK, Góra przed OK wybiera Anuluj. Escape anuluje. OK wymaga drugiego Entera.",body);
            intro[MAX_TESTER_SPEECH-1]=0;ui->announced=ca_say(speech,intro);
        }
        gate_input_mode(ui->announced && own_window_foreground(),1);return TRUE;
    }
    gate_input_mode(own_window_foreground(),1);int action=take_input();if(!action)return TRUE;
    if(action!=NAV_ACTIVATE)dw_disarm(ui);
    if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
        int next=move_selection(ui->selection,action,DW_COUNT);
        if(dw_snapshot(menu,active,&again) && !memcmp(&l,&again,sizeof(l))) {
            ui->selection=next;if(!dw_speak(ui,speech))ui->announced=FALSE;
        } else {dw_disarm(ui);ca_say(speech,L"Nie potwierdzono bieżącej pozycji ostrzeżenia.");}
        return TRUE;
    }
    if(action==NAV_BACK || (action==NAV_ACTIVATE && ui->selection==DW_CANCEL)) {
        dw_disarm(ui);
        if(request_dw(self,menu,&l,DW_CANCEL,NULL,0,last_input_tick)) {ui->kind=DW_CANCEL;ui->pending=TRUE;gate_input(FALSE);}
        else ca_say(speech,L"Nie potwierdzono żądania Anuluj. Akcji nie wykonano.");
        return TRUE;
    }
    if(action==NAV_ACTIVATE && ui->selection==DW_ACCEPT) {
        unsigned char digest[32]={0};
        if(!dw_guard(&l,digest)) {
            dw_disarm(ui);ca_say(speech,L"Nie potwierdzono bieżącego zestawu i stanu ostrzeżenia. OK nie zostało wykonane.");
        } else if(dap_confirm_live(ui->armed,ui->armed_at,GetTickCount(),ui->generation,generation,ui->guard,digest)) {
            BOOL draft=l.origin!=DW_APPLY || dw_draft(&l,FALSE,ui->draft);
            if(draft && request_dw(self,menu,&l,DW_ACCEPT,ui->guard,ui->armed_at,last_input_tick)) {
                ui->kind=DW_ACCEPT;ui->pending=TRUE;gate_input(FALSE);
            } else ca_say(speech,L"Nie potwierdzono żądania OK ostrzeżenia. Akcji nie wykonano.");
            dw_disarm(ui);
        } else {
            dw_disarm(ui);
            if(ca_say(speech,l.origin==DW_SAVE?
                L"OK kontynuuje zapis zestawów mimo zgłoszonych problemów. Potwierdź drugim Enterem w ciągu 15 sekund. Escape anuluje.":
                L"OK kontynuuje Zastosuj mimo zgłoszonych problemów: zapisze zestawy, może pobrać mody i przeładuje zasoby. Potwierdź drugim Enterem w ciągu 15 sekund. Escape anuluje.")) {
                ui->armed=TRUE;ui->armed_at=GetTickCount();ui->generation=generation;memcpy(ui->guard,digest,32);
            }
        }
        SecureZeroMemory(digest,32);return TRUE;
    }
    if(action==NAV_ACTIVATE || action==NAV_TOGGLE) {
        dw_disarm(ui);ca_say(speech,L"Pozycja odczytowa. Wybierz Anuluj lub OK i naciśnij Enter.");
    }
    return TRUE;
}

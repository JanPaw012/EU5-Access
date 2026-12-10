/* Four presentation areas. Folding uses the proved full native event;
 * source/name/state navigation reads cached identities narrowly. */
typedef struct DlcModsUi {
    DlcModsSnapshot requested,observed;
    BOOL pending,awaiting,announced,notice,had_open;
    DWORD deadline;
    DmcDocument *document;
    unsigned area,position[DMC_AREAS],kind;
    BOOL before_expanded;
    BOOL before_checked;
    int32_t target_id,previous_id,previous_count;
    WCHAR target_key[256],new_name[256]; /* Private names are never logged. */
    DWORD retry;
    BOOL apply_armed,apply_wait,apply_warning,apply_started,apply_focus_lost;
    BOOL apply_menu_seen;
    LoadingPhase apply_phase_seen;
    DWORD apply_at,apply_deadline,apply_refresh;
    LONG apply_generation;
    DlcModsSnapshot apply_source;
    unsigned char apply_guard[32],apply_draft[32];
} DlcModsUi;
static void dap_disarm(DlcModsUi *ui) {
    ui->apply_armed=FALSE;SecureZeroMemory(ui->apply_guard,sizeof(ui->apply_guard));
}
static void dmc_forget(DlcModsUi *ui) {
    if(ui->document)HeapFree(GetProcessHeap(),0,ui->document);
    ui->document=NULL;
}
static BOOL dmc_prepare(DlcModsUi *ui,const Menu *menu) {
    DmcDocument *next=(DmcDocument *)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(DmcDocument));
    if(!next)return FALSE;
    if(!dmc_layout(menu,next)){HeapFree(GetProcessHeap(),0,next);return FALSE;}
    dmc_forget(ui);ui->document=next;
    for(unsigned a=0;a<DMC_AREAS;++a)if(ui->position[a]>=dmc_count(next,a))ui->position[a]=0;
    return TRUE;
}
static BOOL dmc_speak(DlcModsUi *ui,Speech *speech,BOOL area) {
    WCHAR item[1024],text[1152];
    if(!ui->document || !dmc_format(ui->document,ui->area,ui->position[ui->area],item,1024))
        return ca_say(speech,L"Nie potwierdzono bieżącej pozycji panelu Mody i DLC. Escape zamyka panel.");
    _snwprintf(text,1152,area?L"%ls. %ls":L"%ls%ls",area?dmc_area_name(ui->area):L"",item);text[1151]=0;
    return ca_say(speech,text);
}
static void dm_result(DlcModsUi *ui,int *result,Speech *speech) {
    if(!ui->pending || !*result)return;
    int code=*result;*result=0;ui->pending=FALSE;
    if(code==ACT_MENU_DISPATCHED){
        if(ui->kind==DME_APPLY) {
            ui->apply_wait=TRUE;ui->apply_started=FALSE;ui->apply_warning=FALSE;
            ui->apply_menu_seen=FALSE;ui->apply_phase_seen=LOADING_PHASE_UNKNOWN;ui->apply_focus_lost=FALSE;
            ui->apply_deadline=GetTickCount()+180000;ui->apply_refresh=GetTickCount()+1000;
            ca_say(speech,L"Zastosuj wywołane. Oczekuję na przeładowanie zasobów i świeże menu. Nie ponawiaj akcji.");
            return;
        }
        ui->awaiting=TRUE;ui->deadline=GetTickCount()+5000;return;
    }
    if(code==ACT_CA_EDITED || code==ACT_CA_CANCELLED) {
        BOOL name=ui->kind==DME_NAME;ui->kind=0;ui->notice=FALSE;ui->announced=TRUE;
        dmc_forget(ui);
        ca_say(speech,code==ACT_CA_CANCELLED?L"Anulowano edytor. Zestaw bez zmian.":
            name?L"Zapis nazwy potwierdzony w polu. Wybierz Utwórz zestaw, aby go utworzyć.":
                 L"Wybór zestawu potwierdzony w panelu. Zapisz utrwala wybór; Zastosuj nie zostało uruchomione.");
        return;
    }
    ui->notice=TRUE;ca_say(speech,
        code==ACT_EXPIRED?L"Nie wykonano akcji Mody i DLC. Żądanie wygasło lub zmienił się fokus.":
        code==ACT_OCCLUDED?L"Przycisk Mody i DLC jest zasłonięty. Akcji nie ponawiam automatycznie.":
        code==ACT_DISABLED?L"Przycisk Mody i DLC jest nieaktywny.":
        code==ACT_FAULT?L"Błąd wywołania. Aktywacja wyłączona do kolejnego startu gry.":
        L"Nie potwierdzono tożsamości i aktywności przycisku Mody i DLC.");
}
/* A native issues notification is never accepted automatically. Until its
 * particular live binding is measured, release input and explain the game's
 * own Escape cancellation. This does not bypass the blocking modal. */
static BOOL dap_warning_visible(const Menu *menu) {
    if(!menu->root_snapshot || !gui_roots_match_found(&menu->found))return FALSE;
    for(unsigned i=0;i<menu->found.tool_dialog_count;++i) {
        uintptr_t context=0,window=0;uint32_t flags=0;
        if(read_exact(menu->found.tool_dialogs[i].parent+0xE0,&context,8) &&
           read_exact(context+0x110,&window,8) && ach_vt(window,WINDOW_VTABLE_RVA) &&
           object_name_is(window,"playset_warning_message") && read_exact(window+0xD8,&flags,4) &&
           !(flags&(8u|16u)) && credits_parent_chain(window,context,menu->found.tool_dialogs[i].parent,TRUE))return TRUE;
    }
    return FALSE;
}
/* Runs before other frontend readers: reloading may replace their models.
 * No old model is dereferenced unless a fresh reciprocal snapshot resolves it. */
static BOOL dap_wait(DlcModsUi *ui,const Menu *menu,Speech *speech,BOOL *returned,
                     LoadingProbe *transition) {
    *returned=FALSE;if(transition)ZeroMemory(transition,sizeof(*transition));
    if(!ui->apply_wait)return FALSE;
    DWORD now=GetTickCount();DlcModsSnapshot s;DmcDocument d={0};DapState state;
    if(dap_warning_visible(menu)) {
        gate_input(FALSE);
        if(!ui->apply_warning) {
            ui->apply_warning=TRUE;
            ca_say(speech,L"Gra otworzyła ostrzeżenie o problemach zestawu. Przeładowanie nie jest potwierdzone. Nie potwierdzono bezpiecznej obsługi tego wariantu. Escape anuluje ostrzeżenie zwykłą drogą gry.");
        }
        if((LONG)(now-ui->apply_deadline)<0)return TRUE;
    } else if(ui->apply_warning) {
        gate_input(FALSE);
        ui->apply_wait=FALSE;ui->apply_warning=FALSE;ui->kind=0;ui->notice=FALSE;ui->announced=TRUE;
        dmc_forget(ui);ca_say(speech,L"Ostrzeżenie zamknięte. Zastosowanie nie zostało potwierdzone; akcji nie ponawiam.");return TRUE;
    }
    BOOL sampled=dm_snapshot(menu,&s);
    BOOL state_confirmed=sampled && dmc_sources(&s,&d) && dap_state(&d,&state);
    if(sampled) {
        if(state_confirmed && state.busy && s.mods==ui->apply_source.mods) {
            if(!ui->apply_started) {
                ui->apply_started=TRUE;activation_log(L"dlc_mods_apply_loading_observed",NULL,NULL,1);
            }
        }
        unsigned char digest[32];LoadingProbe loading={0};
        BOOL progress=ui->apply_started || s.mods!=ui->apply_source.mods || s.front_model!=ui->apply_source.front_model;
        LoadingPhase phase=LOADING_PHASE_UNKNOWN;
        BOOL menu_ready=!s.open && progress && lg_menu_return(menu) &&
            loading_probe_discover(menu->panel,&loading) &&
            (phase=loading_probe_phase(&loading))!=LOADING_PHASE_UNKNOWN && lg_menu_return(menu);
        /* Catalog/backend readiness is required for completion, not for
         * reading an independently validated, unobstructed new menu. */
        DapMenuPhase view=dap_menu_phase(menu_ready,!s.open,progress,phase,state_confirmed,
            state_confirmed?state.busy:TRUE,state_confirmed?dap_can_apply(&d,&state):TRUE,
            state_confirmed && state.active==d.id);
        BOOL ready=view==DAP_MENU_COMPLETE;
        BOOL digest_valid=ready && dap_digest(&d,FALSE,digest);
        BOOL completed=digest_valid && !memcmp(digest,ui->apply_draft,32);
        SecureZeroMemory(digest,sizeof(digest));
        if(ready) {
            gate_input(FALSE);
            if(!completed)activation_log(digest_valid?L"dlc_mods_apply_content_pin_mismatch":
                L"dlc_mods_apply_content_pin_read_refused",NULL,NULL,digest_valid);
            ca_say(speech,completed?L"Zastosowanie zestawu potwierdzone po przeładowaniu zasobów. Powrót do menu.":
                L"Powrót do menu po przeładowaniu potwierdzony. Nie potwierdzono zgodności zastosowanego zestawu; nie ponawiam akcji.");
            activation_log(completed?L"dlc_mods_apply_fresh_menu_recognized":L"dlc_mods_apply_menu_content_unconfirmed",NULL,NULL,completed);
            dmc_forget(ui);SecureZeroMemory(ui,sizeof(*ui));*returned=TRUE;return FALSE;
        }
        if(transition && (LONG)(now-ui->apply_deadline)<0 && view==DAP_MENU_READONLY) {
            if(!ui->apply_menu_seen || ui->apply_phase_seen!=phase) {
                activation_log(L"dlc_mods_apply_transition_menu_recognized",NULL,NULL,(int)phase);
                ui->apply_menu_seen=TRUE;ui->apply_phase_seen=phase;
            }
            *transition=loading;return FALSE;
        }
    }
    if((LONG)(now-ui->apply_deadline)>=0) {
        gate_input(FALSE);
        ui->apply_wait=FALSE;ui->kind=0;ui->notice=TRUE;ui->announced=TRUE;dmc_forget(ui);
        ca_say(speech,L"Upłynął czas oczekiwania na Zastosuj. Nie potwierdzono zakończenia; nie ponawiam akcji. Pobieranie lub wczytywanie gry może nadal trwać.");
        activation_log(L"dlc_mods_apply_result_timeout",NULL,NULL,0);return TRUE;
    }
    gate_input(FALSE);return TRUE;
}
static BOOL dm_request(DlcModsUi *ui,HMODULE self,const Menu *menu,DWORD tick) {
    DlcModsSnapshot s;
    if(ui->pending || ui->awaiting || !dm_snapshot(menu,&s) || !request_dm_toggle(self,menu,&s,tick))return FALSE;
    ui->requested=s;ui->kind=0;ui->pending=TRUE;return TRUE;
}
static BOOL dme_request_ui(DlcModsUi *ui,HMODULE self,const Menu *menu,unsigned kind,unsigned index,DWORD tick) {
    DmcDocument *d=ui->document;if(!d || ui->pending || ui->awaiting)return FALSE;
    SecureZeroMemory(ui->new_name,sizeof(ui->new_name));SecureZeroMemory(ui->target_key,sizeof(ui->target_key));
    if(kind==DME_CREATE) {
        uintptr_t array=0;if(!dme_name(d,ui->new_name) || !*ui->new_name ||
           !ach_vector(d->snapshot.mods+0xC0,DMC_ROWS,0xA8,&array,&ui->previous_count))return FALSE;
        ui->previous_id=d->id;
    } else if(kind==DME_DLC || kind==DME_MOD) {
        unsigned g=kind==DME_MOD;DmcRow row={0};
        if(index>=d->rows[g] || !dmc_row_state(d,g,&d->row[g][index],&row))return FALSE;
        ui->before_checked=g?row.selected:row.checked;
        if(g){if(!dmc_mod_id(d,&row,&ui->target_id))return FALSE;}
        else if(!ach_plain_text(row.model+0x18,ui->target_key,256))return FALSE;
    }
    if(!request_dme(self,menu,d,kind,index,tick))return FALSE;
    ui->kind=kind;ui->pending=TRUE;gate_input(FALSE);return TRUE;
}
static BOOL dme_ack(DlcModsUi *ui,const Menu *menu,Speech *speech) {
    DmcDocument *next=(DmcDocument *)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*next));
    if(!next)return FALSE;
    BOOL ok=dmc_layout(menu,next) && ui->document && next->snapshot.mods==ui->document->snapshot.mods &&
        next->snapshot.window==ui->document->snapshot.window;unsigned index=0;
    if(ok && (ui->kind==DME_DLC || ui->kind==DME_MOD)) {
        unsigned g=ui->kind==DME_MOD;BOOL found=FALSE;
        if(next->id!=ui->document->id)ok=FALSE;
        for(unsigned i=0;ok && i<next->rows[g];++i) {
            DmcRow row={0};if(!dmc_row_state(next,g,&next->row[g][i],&row)){ok=FALSE;break;}
            BOOL match=FALSE;
            if(g){int32_t id=0;if(!dmc_mod_id(next,&row,&id)){ok=FALSE;break;}match=id==ui->target_id;}
            else {WCHAR key[256];if(!ach_plain_text(row.model+0x18,key,256)){ok=FALSE;break;}match=!wcscmp(key,ui->target_key);}
            if(match){if(found || (g?row.selected:row.checked)==ui->before_checked){ok=FALSE;break;}found=TRUE;index=dmc_row_position(next,g?DMC_MODS:DMC_DLC,i);}
        }
        ok=ok && found;
    } else if(ok && ui->kind==DME_CREATE) {
        uintptr_t array=0;int32_t count=0,active=0;WCHAR name[256]={0};
        ok=ach_vector(next->snapshot.mods+0xC0,DMC_ROWS,0xA8,&array,&count) && count==ui->previous_count+1 &&
            next->id!=ui->previous_id && read_exact(next->backend+0xF0,&active,4) && active==next->id &&
            ach_plain_text(next->backend_playset,name,256) && !wcscmp(name,ui->new_name);
        SecureZeroMemory(name,sizeof(name));
    } else if(ok && ui->kind==DME_SAVE) {
        unsigned char saved=0;ok=read_exact(next->snapshot.mods+0x14A,&saved,1) && saved==1;
    } else ok=FALSE;
    if(!ok){HeapFree(GetProcessHeap(),0,next);return FALSE;}
    unsigned kind=ui->kind;dmc_forget(ui);ui->document=next;ui->awaiting=FALSE;ui->kind=0;ui->notice=FALSE;ui->announced=TRUE;
    if(kind==DME_DLC || kind==DME_MOD)ui->position[ui->area]=index;
    if(kind==DME_CREATE){ui->area=DMC_SET;ui->position[ui->area]=0;}
    SecureZeroMemory(ui->new_name,sizeof(ui->new_name));SecureZeroMemory(ui->target_key,sizeof(ui->target_key));
    if(kind==DME_SAVE)ca_say(speech,L"Zapis zlecony grze. Zastosuj nie zostało uruchomione. Trwały zapis pliku nie jest jeszcze potwierdzony.");
    else if(kind==DME_CREATE)ca_say(speech,L"Nowy zestaw utworzony i wybrany w panelu. Zapisz utrwala zestaw; Zastosuj nie zostało uruchomione.");
    else {
        WCHAR item[1024],text[1152];if(dmc_format(next,ui->area,index,item,1024)) {
            _snwprintf(text,1152,L"Zmiana potwierdzona w zestawie. %ls",item);text[1151]=0;ca_say(speech,text);
        }
    }
    activation_log(L"dlc_mods_edit_result_recognized",NULL,NULL,(int)kind);return TRUE;
}
static BOOL dm_menu_return_ready(const Menu *menu,const DlcModsSnapshot *before,const DlcModsSnapshot *closed) {
    WCHAR first[MENU_COUNT][64]={{0}},second[MENU_COUNT][64]={{0}};
    uintptr_t context=0,root=0,special=0;DlcModsSnapshot again;
    return before && before->open && closed && !closed->open && dm_transition(before,closed) &&
        dm_binding(closed) && read_menu(menu,first)==CONTEXT_MENU &&
        menu_native_surface(menu,&context,&root,&special) && context==closed->context && root==closed->root &&
        credits_other_contexts(menu,context) && read_menu(menu,second)==CONTEXT_MENU &&
        !memcmp(first,second,sizeof(first)) && dm_snapshot(menu,&again) && !memcmp(closed,&again,sizeof(again));
}
static BOOL dm_return(DlcModsUi *ui,Speech *speech,BOOL *returned) {
    *returned=ca_say(speech,L"Panel Mody i DLC zamknięty. Powrót do menu.");
    activation_log(L"dlc_mods_closed_menu_recognized",NULL,NULL,1);
    dmc_forget(ui);SecureZeroMemory(ui,sizeof(*ui));return FALSE;
}
static BOOL dm_step(DlcModsUi *ui,HMODULE self,const Menu *menu,Speech *speech,LONG generation,BOOL *returned) {
    DlcModsSnapshot s;uintptr_t c=0,r=0,p=0;*returned=FALSE;
    if(ui->pending){gate_input(FALSE);return TRUE;}
    BOOL valid=dm_snapshot(menu,&s);
    if(valid && s.open){ui->observed=s;ui->had_open=TRUE;}
    if(ui->awaiting) {
        gate_input(FALSE);
        if(ui->kind>=DME_DLC) {
            if(valid && s.open && dme_ack(ui,menu,speech))return TRUE;
            if((LONG)(GetTickCount()-ui->deadline)<0)return TRUE;
            ui->awaiting=FALSE;ui->kind=0;ui->notice=TRUE;
            SecureZeroMemory(ui->new_name,sizeof(ui->new_name));
            ca_say(speech,L"Nie potwierdzono wyniku zmiany zestawu. Akcji nie ponawiam automatycznie. Jeżeli gra otworzyła osobne potwierdzenie, panel może być zasłonięty.");return TRUE;
        }
        if(ui->kind) {
            unsigned g=ui->kind-1;BOOL expanded=FALSE;
            if(valid && s.open && ui->document && dmc_current(menu,ui->document) &&
               dmc_category_state(ui->document,g,&expanded) && expanded!=ui->before_expanded &&
               dmc_prepare(ui,menu)) {
                ui->awaiting=FALSE;ui->notice=FALSE;ui->kind=0;ui->position[ui->area]=0;
                activation_log(L"dlc_mods_category_change_recognized",NULL,NULL,1);
                dmc_speak(ui,speech,TRUE);return TRUE;
            }
            if((LONG)(GetTickCount()-ui->deadline)<0)return TRUE;
            ui->awaiting=FALSE;ui->kind=0;ui->notice=TRUE;
            ca_say(speech,L"Nie potwierdzono zmiany listy Mody i DLC. Akcji nie ponawiam automatycznie.");
            return TRUE;
        }
        if(valid && !s.open && dm_menu_return_ready(menu,&ui->requested,&s))
            return dm_return(ui,speech,returned);
        if(valid && s.open && dm_transition(&ui->requested,&s) && dm_binding(&s) &&
           native_surface(menu,menu->panel,s.button,s.window,&c,&r,&p) && credits_other_contexts(menu,c)) {
            ui->awaiting=FALSE;ui->notice=FALSE;
            activation_log(L"dlc_mods_open_recognized",NULL,NULL,1);ui->announced=FALSE;
        } else if((LONG)(GetTickCount()-ui->deadline)<0)return TRUE;
        else {
            ui->awaiting=FALSE;ui->notice=TRUE;
            ca_say(speech,L"Nie potwierdzono zmiany panelu Mody i DLC. Akcji nie ponawiam automatycznie.");
            return TRUE;
        }
    }
    if(!valid || !s.open) {
        dap_disarm(ui);
        if(valid && ui->had_open && dm_menu_return_ready(menu,&ui->observed,&s))
            return dm_return(ui,speech,returned);
        ui->announced=FALSE;if(valid && !s.open)dmc_forget(ui);
        /* An action refusal was just spoken. A fresh, unchanged menu must
         * not cancel it with a new list announcement on the next tick. */
        if(valid && ui->notice && !s.open) {*returned=TRUE;ui->notice=FALSE;}
        return FALSE;
    }
    if(!dm_binding(&s) || !native_surface(menu,s.window,s.button,s.window,&c,&r,&p) || !credits_other_contexts(menu,c)) {
        dap_disarm(ui);
        gate_input(FALSE);ui->announced=FALSE;
        if(!ui->notice)ui->notice=ca_say(speech,L"Mody i DLC. Nie potwierdzono bieżącego stanu panelu; nawigacja wstrzymana.");
        return TRUE;
    }
    if(!ui->announced) {
        gate_input(FALSE);
        if(ui->notice) {ui->notice=FALSE;ui->announced=TRUE;return TRUE;}
        if(!ui->document && (LONG)(GetTickCount()-ui->retry)>=0) {
            ui->retry=GetTickCount()+1000;dmc_prepare(ui,menu);
        }
        if(ui->document) {
            ui->announced=ca_say(speech,L"Panel Mody i DLC. Cztery obszary: Zestaw, DLC, Mody i Przyciski panelu. Tab i Shift Tab zmieniają obszar. Mody zawierają dwie listy: Wybrane w kolejności wczytywania i Dostępne. Enter wybiera zestaw lub otwiera edytor nazwy. Enter lub Spacja przełącza wpis. Zapisz jest osobnym przyciskiem. Escape zamyka panel.");
        } else ui->announced=ca_say(speech,L"Mody i DLC. Nie udało się wiarygodnie wczytać zawartości. Enter ponawia odczyt; Escape zamyka panel.");
        return TRUE;
    }
    gate_input_mode(own_window_foreground(),INPUT_MODE_DLC_MODS);
    int action=take_input();if(!action)return TRUE;
    if(action!=NAV_ACTIVATE)dap_disarm(ui);
    if(action==NAV_BACK || (ui->document && ui->area==DMC_BUTTONS && ui->position[ui->area]==2 && action==NAV_ACTIVATE)) {
        gate_input(FALSE);
        if(!dm_request(ui,self,menu,last_input_tick))ca_say(speech,L"Nie potwierdzono żądania zamknięcia panelu Mody i DLC.");
        return TRUE;
    }
    if(!ui->document || !dmc_current(menu,ui->document)) {
        if(!dmc_prepare(ui,menu)) {ca_say(speech,L"Nie potwierdzono bieżącej zawartości. Enter ponawia odczyt; Escape zamyka panel.");return TRUE;}
    }
    if(action==NAV_AREA_NEXT || action==NAV_AREA_PREV) {
        ui->area=(ui->area+(action==NAV_AREA_PREV?DMC_AREAS-1:1))%DMC_AREAS;dmc_speak(ui,speech,TRUE);return TRUE;
    }
    unsigned *pos=&ui->position[ui->area],count=dmc_count(ui->document,ui->area);
    if(!count)return TRUE;
    if(action==NAV_PREVIOUS){if(*pos)--*pos;dmc_speak(ui,speech,FALSE);}
    else if(action==NAV_NEXT){if(*pos+1<count)++*pos;dmc_speak(ui,speech,FALSE);}
    else if(action==NAV_FIRST || action==NAV_LAST){*pos=action==NAV_FIRST?0:count-1;dmc_speak(ui,speech,FALSE);}
    else if(ui->area==DMC_DLC || ui->area==DMC_MODS) {
        unsigned g=ui->area==DMC_DLC?0:1;BOOL expanded=FALSE;
        unsigned selected=(unsigned)ui->document->mod_count,ri=0;
        BOOL list_header=g && (*pos==1 || *pos==selected+2);
        if(action==NAV_LEFT && *pos){*pos=g && !list_header?(*pos<selected+2?1:selected+2):0;dmc_speak(ui,speech,FALSE);return TRUE;}
        if(list_header && (action==NAV_RIGHT || action==NAV_ACTIVATE || action==NAV_TOGGLE)) {
            if(action==NAV_RIGHT && (*pos==1?selected:ui->document->rows[1]-selected))++*pos;
            dmc_speak(ui,speech,FALSE);return TRUE;
        }
        if(*pos==0 && (action==NAV_ACTIVATE || action==NAV_RIGHT || action==NAV_LEFT)) {
            if(!dmc_category_state(ui->document,g,&expanded)) {ca_say(speech,L"Nie potwierdzono stanu listy. Akcji nie wykonano.");return TRUE;}
            if((action==NAV_RIGHT && expanded) || (action==NAV_LEFT && !expanded)) {
                if(action==NAV_RIGHT && count>1)*pos=1;dmc_speak(ui,speech,FALSE);return TRUE;
            }
            if(!request_dmc_category(self,menu,ui->document,g,last_input_tick)) {
                ca_say(speech,L"Nie potwierdzono żądania rozwinięcia lub zwinięcia listy. Akcji nie wykonano.");return TRUE;
            }
            ui->before_expanded=expanded;ui->kind=g+1;ui->pending=TRUE;gate_input(FALSE);
        } else if((action==NAV_ACTIVATE || action==NAV_TOGGLE) && *pos) {
            if(!dmc_row_index(ui->document,ui->area,*pos,&ri) || !dme_request_ui(ui,self,menu,g?DME_MOD:DME_DLC,ri,last_input_tick))ca_say(speech,L"Nie potwierdzono gotowości wpisu. Zaznaczenia nie zmieniono.");
        }
    } else if(action==NAV_ACTIVATE || action==NAV_TOGGLE) {
        unsigned information=ui->document->info[1]?3:2,kind=0;
        if(ui->area==DMC_BUTTONS && *pos==0)kind=DME_SAVE;
        if(ui->area==DMC_BUTTONS && *pos==1 && action==NAV_ACTIVATE) {
            unsigned char digest[32];DapState state;uint32_t flags=0;
            if(!dap_state(ui->document,&state) || !dap_can_apply(ui->document,&state) ||
               !read_exact(ui->document->footer[1]+0xD8,&flags,4) || flags&2u ||
               !dme_binding(ui->document,DME_APPLY,NULL) || !dap_digest(ui->document,TRUE,digest)) {
                dap_disarm(ui);ca_say(speech,L"Zastosuj jest nieaktywne albo jego bieżący stan nie został potwierdzony.");
            } else if(dap_confirm_live(ui->apply_armed,ui->apply_at,GetTickCount(),ui->apply_generation,generation,ui->apply_guard,digest) &&
                      !memcmp(&ui->apply_source,&ui->document->snapshot,sizeof(ui->apply_source))) {
                if(dap_digest(ui->document,FALSE,ui->apply_draft) &&
                   request_dap(self,menu,ui->document,digest,ui->apply_at,last_input_tick)) {
                    ui->kind=DME_APPLY;ui->pending=TRUE;gate_input(FALSE);
                } else ca_say(speech,L"Nie potwierdzono żądania Zastosuj. Akcji nie wykonano.");
                dap_disarm(ui);
            } else {
                dap_disarm(ui);
                if(ca_say(speech,L"Zastosuj zapisze zestawy, może pobrać mody i przeładuje zasoby gry. Potwierdź drugim Enterem w ciągu 15 sekund. Zmiana pozycji lub zestawu anuluje potwierdzenie.")) {
                    ui->apply_armed=TRUE;ui->apply_at=GetTickCount();ui->apply_generation=generation;
                    ui->apply_source=ui->document->snapshot;memcpy(ui->apply_guard,digest,32);
                }
            }
            SecureZeroMemory(digest,sizeof(digest));return TRUE;
        }
        if(ui->area==DMC_SET && *pos==0)kind=DME_SELECT;
        if(ui->area==DMC_SET && *pos==information)kind=DME_NAME;
        if(ui->area==DMC_SET && *pos==information+1)kind=DME_CREATE;
        if(kind && action==NAV_ACTIVATE) {
            if(!dme_request_ui(ui,self,menu,kind,0,last_input_tick))ca_say(speech,L"Nie potwierdzono gotowości wybranej akcji zestawu. Akcji nie wykonano.");
        } else ca_say(speech,ui->area==DMC_BUTTONS?L"Wybierz przycisk i naciśnij Enter. Zastosuj wymaga drugiego Entera.":L"Pozycja informacyjna. Enter na nazwie zestawu otwiera listę wyboru.");
    }
    return TRUE;
}

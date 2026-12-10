/* The missing-profile notification is a separate actual modal surface.
 * Authentication and dismissing that notification are separate outcomes. */
typedef struct AccountMessageUi {
    AccountMessageLayout layout;
    int selection;
    BOOL announced,notice,pending,awaiting,authenticated;
    DWORD deadline;
} AccountMessageUi;

static void am_result(AccountMessageUi *ui,int *result,Speech *speech) {
    if(!ui->pending || !*result) return;
    int code=*result; *result=0; ui->pending=FALSE;
    if(code==ACT_MENU_DISPATCHED) { ui->awaiting=TRUE; ui->deadline=GetTickCount()+3000; }
    else ca_say(speech,code==ACT_EXPIRED?L"Nie zamknięto komunikatu. Zmienił się fokus lub stan okna.":
        code==ACT_OCCLUDED?L"Przycisk komunikatu jest zasłonięty.":
        code==ACT_DISABLED?L"Przycisk komunikatu jest nieaktywny.":
        L"Nie potwierdzono wykonania przycisku komunikatu konta.");
}

static BOOL am_detached_menu(const Menu *menu,const AccountMessageLayout *saved) {
    uintptr_t children[256],context,root; uint32_t count;
    if(!saved->window || !gui_roots_match_found(&menu->found) ||
       !object_name_is(saved->parent,"windows_layer") ||
       !read_exact(saved->parent+0xE0,&context,8) || context!=saved->context ||
       !read_exact(saved->parent+0xF0,&root,8) || root!=saved->root ||
       !linked_child(root,saved->parent) || !gui_tree_children(saved->parent,children,&count)) return FALSE;
    for(unsigned i=0;i<count;++i) if(children[i]==saved->window) return FALSE;
    /* Never dereference the removed notification: the engine may destroy it. */
    return lg_menu_return(menu) && gui_roots_match_found(&menu->found);
}

static BOOL am_step(AccountMessageUi *ui,LoginUi *login,HMODULE self,const Menu *menu,Speech *speech,BOOL *returned_menu) {
    uintptr_t active=am_find(menu),context,root,special;
    AccountMessageLayout layout,repeat; WCHAR text[MAX_TESTER_SPEECH];
    *returned_menu=FALSE;
    if(!active) {
        if(ui->layout.window && am_detached_menu(menu,&ui->layout)) {
            if(ui->awaiting) {
                *returned_menu=lg_return_say(speech,menu,L"Komunikat o braku profilu zamknięty rzeczywistym przyciskiem Ponów. Powrót do menu.");
                activation_log(L"account_message_gone_menu_recognized",NULL,NULL,1);
            }
            SecureZeroMemory(ui,sizeof(*ui)); return FALSE;
        }
        if(ui->awaiting && (LONG)(GetTickCount()-ui->deadline)<0) { gate_input(FALSE); return TRUE; }
        if(ui->awaiting) ca_say(speech,L"Wywołano przycisk komunikatu, lecz nie potwierdzono powrotu menu.");
        SecureZeroMemory(ui,sizeof(*ui)); return FALSE;
    }
    if(ui->layout.window && ui->layout.window!=active) SecureZeroMemory(ui,sizeof(*ui));
    if(!am_snapshot(menu,active,&layout) ||
       !native_surface(menu,layout.window,layout.ok,layout.window,&context,&root,&special) ||
       !credits_other_contexts(menu,context)) {
        gate_input(FALSE); ui->announced=FALSE;
        if(lg_expire_wait(login,GetTickCount()))
            ca_say(speech,L"Upłynął czas oczekiwania na logowanie. Nie ponawiam go automatycznie; bieżący komunikat pozostaje niepotwierdzony.");
        if(ui->awaiting && (LONG)(GetTickCount()-ui->deadline)<0) return TRUE;
        if(ui->awaiting && (LONG)(GetTickCount()-ui->deadline)>=0) {
            ui->awaiting=FALSE;
            ui->notice=ca_say(speech,L"Nie potwierdzono zamknięcia ani bieżącego modelu komunikatu konta. Nawigacja wstrzymana.");
        }
        if(!ui->notice) ui->notice=ca_say(speech,L"Komunikat konta. Nie potwierdzono modelu i kontrolek; nawigacja wstrzymana. Escape pozostaje klawiszem gry.");
        return TRUE;
    }
    ui->notice=FALSE; ui->layout=layout;
    if(login->requested && login->backend==layout.backend) {
        LoginModel model; int phase;
        if(lg_identity_hidden(menu,login,&model) && lg_backend_phase(&model,&phase) && phase==4) {
            ui->authenticated=TRUE;
            activation_log(L"login_authenticated_account_message_recognized",NULL,NULL,1);
            SecureZeroMemory(login,sizeof(*login));
        }
    }
    if(lg_expire_wait(login,GetTickCount()))
        ca_say(speech,L"Upłynął czas oczekiwania na logowanie. Nie potwierdzono jego wyniku i nie ponawiam akcji automatycznie.");
    if(ui->pending || ui->awaiting) {
        gate_input(FALSE);
        if(ui->awaiting && (LONG)(GetTickCount()-ui->deadline)>=0) {
            ui->awaiting=FALSE; ca_say(speech,L"Nie potwierdzono zamknięcia komunikatu. Nie ponawiam akcji.");
        }
        return TRUE;
    }
    if(!ui->announced) {
        if(am_format(&layout,(unsigned)ui->selection,text)) {
            WCHAR intro[MAX_TESTER_SPEECH];
            swprintf(intro,MAX_TESTER_SPEECH,L"%ls%ls Góra i Dół czytają komunikat; End wybiera Ponów. Enter na Ponów lub Escape zamyka ten komunikat.",
                ui->authenticated?L"Zalogowano do konta Paradox. ":L"",text);
            ui->announced=ca_say(speech,intro);
        }
    } else {
        int action=take_input();
        if(action==NAV_ACTIVATE || action==NAV_BACK) {
            if(action==NAV_ACTIVATE && ui->selection!=AM_ACCEPT)
                ca_say(speech,L"To treść komunikatu. End wybiera Ponów; Enter uruchamia ten przycisk.");
            else if(am_request(self,menu,&layout,last_input_tick)) { ui->pending=TRUE; gate_input(FALSE); }
            else ca_say(speech,L"Nie wysłano zamknięcia komunikatu. Sprawdź fokus gry.");
        } else if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
            int next=move_selection(ui->selection,action,AM_COUNT);
            if(am_snapshot(menu,active,&repeat) && !memcmp(&layout,&repeat,sizeof(layout)) &&
               am_format(&repeat,(unsigned)next,text) && ca_say(speech,text)) ui->selection=next;
            else ui->announced=FALSE;
        }
    }
    gate_input_mode(ui->announced && !ui->pending && own_window_foreground(),1);
    return TRUE;
}

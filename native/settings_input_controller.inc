#ifndef EU5ACCESS_SETTINGS_INPUT_CONTROLLER
#define EU5ACCESS_SETTINGS_INPUT_CONTROLLER
/* Presentation owns no native input conversion or profile serializer.
 * The actor proves the native target on HWND; this layer requires fresh
 * acknowledgements and preserves the three settings-area positions. */
enum { SI_VIEW_BODY,SI_VIEW_WARNING,SI_VIEW_CAPTURE,SI_VIEW_CONFIRM,SI_VIEW_CLEAR,SI_VIEW_CANCEL };
enum { SI_WAIT_NONE,SI_WAIT_SHOW,SI_WAIT_FILENAME,SI_WAIT_PROFILE,SI_WAIT_CLOSE,SI_WAIT_CAPTURE,SI_WAIT_RESTORE };
typedef struct StInputConfirmation {
    SettingsLayout layout;SettingsModel model;SettingsItem item;
    unsigned area,index,operation;LONG generation;DWORD deadline;BOOL armed;
    WCHAR filename[ST_TEXT_LIMIT];
    unsigned char digest[32];
    uintptr_t popup,confirm_button,source_action,actual_action;uint32_t id;unsigned slot;
    StInputValue desired;WCHAR warning[1024];
} StInputConfirmation;
typedef struct StInputUi {
    StInputPopup popup;SettingsLayout layout;SettingsModel model;SettingsItem item;
    StInputConfirmation confirmation;
    unsigned operation,awaiting,selection;LONG generation;DWORD deadline;
    BOOL pending,announced,notice,capture_aborted,capture_prompt;
} StInputUi;
static StInputUi si_ui;

static unsigned si_popup_count(BOOL warning) { return warning?6u:5u; }
static unsigned si_popup_kind(unsigned position,BOOL warning) {
    if(position>=si_popup_count(warning)) return SI_VIEW_BODY;
    return !position?SI_VIEW_BODY:(!warning?position+1u:position);
}
static unsigned si_popup_position(unsigned kind,BOOL warning) {
    if(kind>SI_VIEW_CANCEL) return 0;
    if(!warning && kind==SI_VIEW_WARNING) return 0;
    return kind && !warning?kind-1u:kind;
}
static void si_cancel_confirmation(void) { SecureZeroMemory(&si_ui.confirmation,sizeof(si_ui.confirmation)); }
static void si_clear(SettingsUi *ui) {
    (void)ui;
    si_capture_stop();si_capture_shield(NULL,0,FALSE);
    SecureZeroMemory(&si_ui,sizeof(si_ui));
}
static void si_invalidate(SettingsUi *ui) {
    (void)ui;
    si_cancel_confirmation();si_ui.announced=FALSE;si_ui.notice=FALSE;
    if(si_ui.awaiting==SI_WAIT_CAPTURE) si_ui.capture_aborted=TRUE;
    si_capture_stop();si_capture_shield(NULL,0,FALSE);
}
static BOOL si_confirmation_matches(const StInputConfirmation *armed,const SettingsDocument *doc,
                                     const SettingsItem *item,unsigned area,unsigned index,
                                     unsigned operation,LONG generation,DWORD now,const WCHAR *filename,const unsigned char digest[32]) {
    return armed && armed->armed && doc && doc->loaded && item && filename && digest &&
        (LONG)(now-armed->deadline)<0 && generation==armed->generation &&
        armed->area==area && armed->index==index && armed->operation==operation &&
        armed->layout.window==doc->layout.window && armed->layout.context==doc->layout.context &&
        armed->layout.root==doc->layout.root && st_same_graph(&armed->model,&doc->model) &&
        armed->model.selected==doc->model.selected && st_same_item(&armed->item,item) &&
        !wcscmp(armed->filename,filename) && !memcmp(armed->digest,digest,32);
}
static BOOL si_kind_supported(unsigned kind) {
    return kind==ST_INPUT_SLOT || kind==ST_INPUT_FILENAME || kind==ST_INPUT_SAVE ||
        kind==ST_INPUT_LOAD || kind==ST_INPUT_DEFAULT || kind==ST_INPUT_RESTORE;
}
static BOOL si_conflict_confirmation_matches(const StInputConfirmation *armed,const SettingsDocument *doc,
                                              const StInputPopup *popup,const StInputNativeStamp *native,
                                              LONG generation,DWORD now,const unsigned char digest[32]) {
    return armed && armed->armed && doc && doc->loaded && popup && popup->loaded && native && digest &&
        armed->operation==SI_OP_CONFIRM && (LONG)(now-armed->deadline)<0 && generation==armed->generation &&
        armed->layout.window==doc->layout.window && armed->layout.context==doc->layout.context &&
        armed->layout.root==doc->layout.root && st_same_graph(&armed->model,&doc->model) &&
        armed->model.selected==doc->model.selected && native->verified && native->warning_formatted &&
        !native->closed && !native->capturing && !wcscmp(native->warning,popup->text[2]) &&
        native->layout.window==doc->layout.window && native->layout.context==doc->layout.context && native->layout.root==doc->layout.root &&
        st_same_graph(&native->model,&doc->model) && native->model.selected==doc->model.selected && native->popup==popup->window &&
        armed->popup==popup->window && armed->confirm_button==popup->button[SI_CONFIRM] &&
        armed->source_action==native->source_action && armed->actual_action==native->actual_action &&
        armed->id==native->id && armed->slot==native->slot &&
        st_input_equal(&armed->desired,&native->desired) && !wcscmp(armed->warning,popup->text[2]) &&
        !memcmp(armed->digest,digest,32);
}
static BOOL si_stamp_identity(const StInputNativeStamp *stamp,const SettingsDocument *doc) {
    return stamp && stamp->verified && doc && doc->loaded &&
        stamp->layout.window==doc->layout.window && stamp->layout.context==doc->layout.context &&
        stamp->layout.root==doc->layout.root && st_same_graph(&stamp->model,&doc->model) &&
        stamp->model.selected==doc->model.selected;
}
static BOOL si_restore_stamp_ready(const StInputUi *state,const SettingsDocument *doc,const StInputNativeStamp *stamp) {
    return state && state->awaiting==SI_WAIT_RESTORE && state->operation==SI_OP_RESTORE &&
        si_stamp_identity(stamp,doc) && stamp->native_valid && !stamp->capturing && !stamp->closed && !stamp->popup &&
        stamp->operation==SI_OP_RESTORE && stamp->generation==state->generation &&
        state->layout.window==doc->layout.window && state->layout.context==doc->layout.context && state->layout.root==doc->layout.root &&
        st_same_graph(&state->model,&doc->model) && state->model.selected==doc->model.selected;
}
/* Only explicit presentation/activation reads the private actor baseline.
 * Unknown availability is announced as a refusal; no baseline is disabled. */
static BOOL si_restore_footer_format(const SettingsDocument *doc,unsigned index,WCHAR *out,unsigned cap) {
    SettingsItem fresh={0};BOOL available=FALSE,known;int written;
    if(!out || cap<2) return FALSE;
    out[0]=0;
    if((int)index!=st_footer_undo_index(doc) || !st_footer_extra_current(doc,index,&fresh) || fresh.kind!=ST_INPUT_RESTORE) return FALSE;
    if(!SI_INPUT_ACTIONS_ENABLED) return st_format(doc,ST_AREA_FOOTER,index,out,cap);
    known=si_undo_available(doc,&available);
    written=swprintf(out,cap,L"Przycisk warstwy dostępności. %ls. %ls. Cofnięcie nie zmienia wcześniej zapisanych plików.",
        fresh.label,!known?L"Nie potwierdzono zapamiętanego stanu, cofnięcie wstrzymane":
            available?L"Enter cofa do zapamiętanego stanu":L"Niedostępny, brak zmian do cofnięcia");
    SecureZeroMemory(&fresh,sizeof(fresh));
    if(written<=0 || (unsigned)written>=cap) {out[0]=0;return FALSE;}return TRUE;
}
static BOOL si_replacement_pending(const Menu *menu,const SettingsUi *ui) {
    SettingsLayout layout={0};SettingsModel model={0};
    BOOL replaced=ui->accepted_graph && st_layout(menu,&layout) && st_model(&layout,&model) &&
        st_graph_identity_replaced(ui,&layout,&model);
    SecureZeroMemory(&layout,sizeof(layout));SecureZeroMemory(&model,sizeof(model));return replaced;
}
/* ca_say interrupts its predecessor. Keep a refusal/timeout audible instead
 * of replacing it with the modal introduction in this same worker pass. */
static void si_outcome_notice(SettingsUi *ui,BOOL sent) {
    ui->announced=sent;si_ui.announced=sent;si_ui.notice=sent;
}
static void si_capture_request(SettingsUi *ui,unsigned operation,const SettingsItem *item,LONG generation) {
    si_cancel_confirmation();si_ui.operation=operation;si_ui.pending=TRUE;si_ui.awaiting=SI_WAIT_NONE;
    si_ui.model=ui->document->model;si_ui.layout=ui->document->layout;si_ui.generation=generation;
    si_ui.capture_aborted=FALSE;si_ui.capture_prompt=FALSE;if(item) si_ui.item=*item;
    ui->pending=TRUE;gate_input(FALSE);
}
/* Returns true for an input/profile item, including a controlled refusal. */
static BOOL si_settings_action(SettingsUi *ui,HMODULE self,const Menu *menu,Speech *speech,
                                unsigned area,unsigned index,int action,const SettingsItem *item,LONG generation) {
    SettingsItem fresh={0};SettingsDocument *doc=ui->document;unsigned operation;WCHAR filename[ST_TEXT_LIMIT]={0};unsigned char digest[32]={0};
    BOOL handled=FALSE;
    if(!item || !si_kind_supported(item->kind)) goto done;
    handled=TRUE;
    if(!SI_INPUT_ACTIONS_ENABLED) {
        si_cancel_confirmation();
        ca_say(speech,L"Edycja przypisań i profilu sterowania jest tymczasowo wyłączona po błędzie przechwytywania klawiatury. Lista pozostaje odczytowa.");
        goto done;
    }
    if(action!=NAV_ACTIVATE) {ca_say(speech,L"Enter otwiera zmianę przypisania lub edycję. Przyciski profilu również aktywuje Enter.");goto done;}
    if(si_ui.pending || si_ui.awaiting || !doc || !st_document_surface(menu,doc) ||
       !(item->kind==ST_INPUT_SLOT?st_input_item_current(doc,item,&fresh):st_input_toolbar_current(doc,item,&fresh))) {
        si_cancel_confirmation();ca_say(speech,L"Nie potwierdzono aktywnej kontrolki przypisań. Akcja wstrzymana.");goto done;
    }
    if(fresh.kind==ST_INPUT_RESTORE) {
        BOOL available=FALSE;
        si_cancel_confirmation();
        if(area!=ST_AREA_FOOTER || (int)index!=st_footer_undo_index(doc) || !si_undo_available(doc,&available)) {
            ca_say(speech,L"Nie potwierdzono zapamiętanego stanu przypisań i nazwy pliku. Cofnięcie wstrzymane.");goto done;
        }
        if(!available) {ca_say(speech,L"Nie ma zmian przypisań ani nazwy pliku do cofnięcia.");goto done;}
        if(request_si_restore_action(self,menu,doc,last_input_tick)) si_capture_request(ui,SI_OP_RESTORE,&fresh,generation);
        else ca_say(speech,L"Nie wysłano cofnięcia przypisań i nazwy pliku. Sprawdź fokus i bieżące ustawienia.");
        goto done;
    }
    if(!fresh.enabled) {si_cancel_confirmation();ca_say(speech,L"Kontrolka przypisań jest nieaktywna.");goto done;}
    operation=fresh.kind==ST_INPUT_SLOT?SI_OP_SHOW:fresh.kind==ST_INPUT_FILENAME?SI_OP_FILENAME:
        fresh.kind==ST_INPUT_SAVE?SI_OP_PROFILE_SAVE:fresh.kind==ST_INPUT_LOAD?SI_OP_PROFILE_LOAD:SI_OP_PROFILE_DEFAULT;
    if(operation==SI_OP_PROFILE_SAVE || operation==SI_OP_PROFILE_LOAD || operation==SI_OP_PROFILE_DEFAULT) {
        if(!st_input_filename(doc,filename,ST_TEXT_LIMIT) || !si_profile_digest(doc,digest)) {
            si_cancel_confirmation();ca_say(speech,L"Nie potwierdzono nazwy pliku profilu. Akcja wstrzymana.");goto done;
        }
        if(!si_confirmation_matches(&si_ui.confirmation,doc,&fresh,area,index,operation,generation,GetTickCount(),filename,digest)) {
            si_cancel_confirmation();si_ui.confirmation.layout=doc->layout;si_ui.confirmation.model=doc->model;
            si_ui.confirmation.item=fresh;si_ui.confirmation.area=area;si_ui.confirmation.index=index;
            si_ui.confirmation.operation=operation;si_ui.confirmation.generation=generation;
            si_ui.confirmation.deadline=GetTickCount()+15000;si_ui.confirmation.armed=TRUE;
            wcscpy(si_ui.confirmation.filename,filename);
            memcpy(si_ui.confirmation.digest,digest,32);
            ca_say(speech,operation==SI_OP_PROFILE_SAVE?
                L"Zapisz profil może zapisać lub zastąpić plik z przypisaniami. Przycisk Odrzuć nie cofa zapisu pliku. Naciśnij Enter drugi raz w ciągu 15 sekund, aby wywołać zapis.":
                operation==SI_OP_PROFILE_LOAD?L"Wczytaj profil zastąpi bieżące przypisania danymi z wybranego pliku. Naciśnij Enter drugi raz w ciągu 15 sekund, aby wczytać.":
                L"Domyślne zastąpi bieżące przypisania domyślnym profilem gry. Naciśnij Enter drugi raz w ciągu 15 sekund, aby przywrócić domyślne.");
            goto done;
        }
    }
    si_cancel_confirmation();
    BOOL accepted=(operation==SI_OP_PROFILE_SAVE || operation==SI_OP_PROFILE_LOAD || operation==SI_OP_PROFILE_DEFAULT)?
        request_si_action_approved(self,menu,doc,operation,&fresh,NULL,0,last_input_tick,digest):
        request_si_action(self,menu,doc,operation,&fresh,NULL,0,last_input_tick);
    if(accepted)
        si_capture_request(ui,operation,&fresh,generation);
    else ca_say(speech,L"Nie wysłano akcji przypisań. Sprawdź fokus i bieżącą kontrolkę.");
done:
    SecureZeroMemory(&fresh,sizeof(fresh));SecureZeroMemory(filename,sizeof(filename));SecureZeroMemory(digest,sizeof(digest));return handled;
}
static void si_result(SettingsUi *ui,int *result,Speech *speech) {
    if(!ui || !result || !si_ui.pending || !*result) return;
    int code=*result;*result=0;si_ui.pending=FALSE;ui->pending=FALSE;
    if((code==ACT_MENU_DISPATCHED && si_ui.operation!=SI_OP_FILENAME) ||
       (code==ACT_CA_EDITED && si_ui.operation==SI_OP_FILENAME)) {
        si_ui.awaiting=si_ui.operation==SI_OP_SHOW?SI_WAIT_SHOW:si_ui.operation==SI_OP_FILENAME?SI_WAIT_FILENAME:
            si_ui.operation==SI_OP_CAPTURE?SI_WAIT_CAPTURE:si_ui.operation==SI_OP_RESTORE?SI_WAIT_RESTORE:
            (si_ui.operation==SI_OP_CANCEL || si_ui.operation==SI_OP_CLEAR || si_ui.operation==SI_OP_CONFIRM)?SI_WAIT_CLOSE:SI_WAIT_PROFILE;
        si_ui.deadline=GetTickCount()+(si_ui.awaiting==SI_WAIT_CAPTURE?17000u:3000u);
    } else {
        si_ui.awaiting=SI_WAIT_NONE;si_ui.announced=FALSE;si_capture_stop();
        si_outcome_notice(ui,ca_say(speech,code==ACT_CA_CANCELLED?L"Edycja nazwy pliku anulowana. Nie zmieniono nazwy w formularzu.":
            code==ACT_EXPIRED?L"Nie wykonano akcji przypisań. Zmienił się fokus lub tożsamość kontrolki.":
            code==ACT_OCCLUDED?L"Kontrolka przypisań jest zasłonięta.":code==ACT_DISABLED?L"Kontrolka przypisań jest nieaktywna.":
            code==ACT_FAULT?L"Błąd wywołania. Aktywacja wyłączona do następnego startu gry.":L"Nie potwierdzono wykonania akcji przypisań."));
    }
}
static BOOL si_popup_say(Speech *speech,const StInputPopup *popup,unsigned position,const WCHAR *prefix) {
    WCHAR text[MAX_TESTER_SPEECH]={0};BOOL sent=FALSE;unsigned kind=si_popup_kind(position,popup->text[2][0]!=0);
    const WCHAR *line=kind==SI_VIEW_BODY?popup->text[1]:kind==SI_VIEW_WARNING?popup->text[2]:
        kind==SI_VIEW_CAPTURE?L"Przycisk. Wprowadź nowe przypisanie. Enter włącza odbiór jednego rzeczywistego klawisza. Insert, Caps Lock i klawisze Windows są zarezerwowane; przerywają odbiór i pozostawiają okno otwarte. Control, Shift i Alt mogą należeć do kombinacji.":
        kind==SI_VIEW_CONFIRM?popup->label[SI_CONFIRM]:kind==SI_VIEW_CLEAR?popup->label[SI_CLEAR]:popup->label[SI_CANCEL];
    const WCHAR *role=kind>=SI_VIEW_CONFIRM?L"Przycisk. ":L"";
    unsigned button=kind==SI_VIEW_CONFIRM?SI_CONFIRM:kind==SI_VIEW_CLEAR?SI_CLEAR:SI_CANCEL;
    const WCHAR *state=kind>=SI_VIEW_CONFIRM?(popup->enabled[button]?L". Enter aktywuje":L". Nieaktywne"):L"";
    int n=swprintf(text,MAX_TESTER_SPEECH,L"%ls%ls%ls%ls",prefix?prefix:L"",role,line,state);
    if(n>0 && (unsigned)n<MAX_TESTER_SPEECH) sent=ca_say(speech,text);
    SecureZeroMemory(text,sizeof(text));return sent;
}
static BOOL si_return_settings(SettingsUi *ui,const Menu *menu,Speech *speech,const WCHAR *message) {
    if(!ui->document || !st_update(menu,ui->document) || !st_document_surface(menu,ui->document)) return FALSE;
    st_reconcile_positions(ui);ui->last_page=ui->document->model.selected;
    si_capture_stop();si_capture_shield(NULL,0,FALSE);SecureZeroMemory(&si_ui.popup,sizeof(si_ui.popup));
    si_ui.awaiting=SI_WAIT_NONE;si_ui.announced=FALSE;si_ui.notice=FALSE;
    ui->announced=st_say_position(ui,speech,ui->area,ui->selection[ui->area],TRUE,message,0);
    return ui->announced;
}
static BOOL si_step(SettingsUi *ui,HMODULE self,const Menu *menu,Speech *speech,LONG generation,BOOL *returned_menu) {
    if(!SI_INPUT_ACTIONS_ENABLED) {if(returned_menu) *returned_menu=FALSE;return FALSE;}
    DWORD now=GetTickCount();StInputPopup popup={0};StInputNativeStamp native={0};BOOL handled=FALSE,trusted_popup=FALSE;
    si_capture_wake();
    if(returned_menu) *returned_menu=FALSE;
    if(!ui || !ui->document || !ui->document->loaded) goto done;
    SettingsDocument *doc=ui->document;
    if(si_ui.confirmation.armed && ((LONG)(now-si_ui.confirmation.deadline)>=0 ||
       si_ui.confirmation.generation!=generation || !own_window_foreground())) si_cancel_confirmation();
    if(si_ui.pending) {gate_input(FALSE);handled=TRUE;goto done;}
    if(si_ui.awaiting && si_ui.generation!=generation) {
        si_capture_stop();si_ui.capture_aborted=si_ui.awaiting==SI_WAIT_CAPTURE;
        si_ui.awaiting=SI_WAIT_NONE;si_ui.announced=FALSE;
        si_outcome_notice(ui,ca_say(speech,L"Zmienił się fokus lub stan nawigacji. Poprzednia akcja przypisań nie jest ponawiana."));
    }
    BOOL has_native=si_native_stamp(doc,&native) && si_stamp_identity(&native,doc);
    if(!has_native && si_replacement_pending(menu,ui)) {
        /* An obsolete remembered popup must not starve the main loader.
         * This probe only yields. The full fresh document and surface in
         * st_step decide whether actor/presentation baselines are cleared. */
        si_cancel_confirmation();si_capture_stop();si_capture_wake();gate_input(FALSE);goto done;
    }
    if(si_ui.awaiting) {
        handled=TRUE;gate_input(FALSE);
        BOOL same=has_native && native.operation==si_ui.operation && native.generation==si_ui.generation;
        if(si_ui.awaiting==SI_WAIT_CAPTURE && same && native.capturing && !si_ui.capture_prompt) {
            si_ui.capture_prompt=ca_say(speech,L"Wciśnij teraz nowy klawisz lub kombinację Control, Shift, Alt. Escape w tym trybie będzie przypisaniem. Insert, Caps Lock i klawisze Windows przerywają odbiór i pozostawiają okno otwarte.");
            goto done;
        }
        if(si_ui.awaiting==SI_WAIT_RESTORE && same && si_restore_stamp_ready(&si_ui,doc,&native) &&
           si_restore_bindings_confirmed(doc) && st_document_surface(menu,doc)) {
            ui->area=ST_AREA_OPTIONS;
            if(si_return_settings(ui,menu,speech,L"Przypisania i nazwa pliku cofnięte do zapamiętanego stanu. Odczyt potwierdził przywrócenie. Wcześniej zapisane pliki pozostają na dysku. ")) goto done;
        } else if(si_ui.awaiting==SI_WAIT_FILENAME && same && st_document_surface(menu,doc)) {
            if(si_return_settings(ui,menu,speech,L"Nazwa pliku zapisana w formularzu. ")) goto done;
        } else if(si_ui.awaiting==SI_WAIT_PROFILE && same && st_document_surface(menu,doc)) {
            const WCHAR *notice=si_ui.operation==SI_OP_PROFILE_SAVE?
                L"Wywołano natywne polecenie zapisu profilu. Nie potwierdzono zapisu pliku na dysku. Odrzuć nie cofa zapisu pliku. ":
                si_ui.operation==SI_OP_PROFILE_LOAD?L"Wywołano natywne polecenie wczytania profilu. Nie potwierdzono wyniku odczytu pliku. ":
                L"Wywołano natywne przywracanie domyślnego profilu. Odczytuję bieżące przypisania. ";
            if(si_return_settings(ui,menu,speech,notice)) goto done;
        } else if(si_ui.awaiting==SI_WAIT_CLOSE && same && native.closed &&
                  st_input_popup_hidden(menu,doc,si_ui.popup.window) && st_document_surface(menu,doc)) {
            if(si_return_settings(ui,menu,speech,si_ui.operation==SI_OP_CANCEL?
                L"Zmiana przypisania anulowana. Przywrócono poprzednie przypisanie. ":
                si_ui.operation==SI_OP_CLEAR?L"Przypisanie wyczyszczone. ":L"Bieżące przypisanie zatwierdzone. ")) goto done;
        } else if(si_ui.awaiting==SI_WAIT_CAPTURE && same && !native.capturing && native.formatted &&
                  si_current_popup(menu,doc,&popup) && popup.window==native.popup) {
            WCHAR text[MAX_TESTER_SPEECH]={0};
            int n=swprintf(text,MAX_TESTER_SPEECH,L"%lsBieżące przypisanie: %ls. %ls%lsWybierz Zatwierdź, Wyczyść lub Anuluj.",
                si_ui.capture_aborted?L"Odbiór klawisza przerwany. ":L"Odbiór klawisza wyłączony. ",st_input_assignment_text(native.desired.present!=0,native.display),
                *popup.text[2]?popup.text[2]:L"",*popup.text[2]?L". ":L"");
            si_capture_stop();si_ui.awaiting=SI_WAIT_NONE;si_ui.popup=popup;
            si_ui.selection=si_popup_position(SI_VIEW_CONFIRM,popup.text[2][0]!=0);
            si_ui.announced=n>0 && (unsigned)n<MAX_TESTER_SPEECH && ca_say(speech,text);
            SecureZeroMemory(text,sizeof(text));goto popup_ready;
        } else if(si_ui.awaiting==SI_WAIT_SHOW && same && !native.capturing &&
                  si_current_popup(menu,doc,&popup) && popup.window==native.popup &&
                  native.source_action==si_ui.item.input_action && native.slot==si_ui.item.input_slot) {
            si_ui.awaiting=SI_WAIT_NONE;si_ui.selection=0;si_ui.announced=FALSE;si_ui.popup=popup;
            goto popup_ready;
        }
        if((LONG)(now-si_ui.deadline)>=0) {
            si_ui.awaiting=SI_WAIT_NONE;si_ui.announced=FALSE;si_capture_stop();
            si_outcome_notice(ui,ca_say(speech,L"Wywołano akcję przypisań, lecz nie potwierdzono jej wyniku. Nie ponawiam jej automatycznie."));
        } else goto done;
    }
    trusted_popup=si_current_popup(menu,doc,&popup);
    /* A physical popup without our native stamp is only a recovery state.
     * Its GUI caption cannot authorize an action or conceal a conflict. */
    if(!trusted_popup && !st_input_popup(menu,doc,&popup)) {
        if(si_ui.popup.loaded) {
            si_capture_stop();si_capture_shield(NULL,0,FALSE);
            if(st_input_popup_hidden(menu,doc,si_ui.popup.window) && st_document_surface(menu,doc))
                si_return_settings(ui,menu,speech,L"Okno zmiany przypisania zamknięte. Odczytuję bieżące ustawienia. ");
            else {gate_input(FALSE);handled=TRUE;if(!si_ui.notice) si_ui.notice=ca_say(speech,L"Nie potwierdzono bieżącego okna przypisania. Nawigacja wstrzymana.");}
        }
        goto done;
    }
    if(!trusted_popup || !has_native || native.closed || native.capturing || popup.window!=native.popup) {
        handled=TRUE;si_capture_shield(GetForegroundWindow(),generation,TRUE);gate_input_mode(TRUE,INPUT_MODE_SETTINGS);
        int action=take_input();
        if(!si_ui.notice || action) si_ui.notice=ca_say(speech,L"Okno zmiany przypisania jest otwarte, ale nie potwierdzono jego bieżącego celu, treści i zatrzymania odbioru. Akcje wstrzymane. Zamknij je rzeczywistym Anuluj dotychczasową metodą.");
        goto done;
    }
popup_ready:
    handled=TRUE;
    if(!own_window_foreground() || generation!=InterlockedCompareExchange(&pause_generation,0,0) ||
       InterlockedCompareExchange(&navigation_paused,0,0)) {si_invalidate(ui);gate_input(FALSE);goto done;}
    si_capture_shield(GetForegroundWindow(),generation,TRUE);
    if(si_ui.popup.loaded && si_ui.popup.window!=popup.window) {si_ui.selection=0;si_ui.announced=FALSE;}
    unsigned prior_kind=si_popup_kind(si_ui.selection,si_ui.popup.text[2][0]!=0);
    si_ui.selection=si_popup_position(prior_kind,popup.text[2][0]!=0);si_ui.popup=popup;si_ui.notice=FALSE;
    if(si_ui.selection>=si_popup_count(popup.text[2][0]!=0)) si_ui.selection=0;
    if(!si_ui.announced) {
        gate_input(FALSE);si_ui.announced=si_popup_say(speech,&popup,si_ui.selection,
            L"Zmiana przypisania. Góra i Dół wybierają pozycje. End wybiera Anuluj. Escape anuluje. Nowy klawisz jest odbierany tylko po wybraniu Wprowadź nowe przypisanie. ");
    } else {
        int action=take_input();unsigned kind=si_popup_kind(si_ui.selection,popup.text[2][0]!=0);
        if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
            si_cancel_confirmation();
            int next=move_selection((int)si_ui.selection,action,si_popup_count(popup.text[2][0]!=0));
            if(si_popup_say(speech,&popup,(unsigned)next,NULL)) si_ui.selection=(unsigned)next;
            else si_ui.announced=FALSE;
        } else if(action==NAV_ACTIVATE || action==NAV_BACK) {
            if(action==NAV_BACK) kind=SI_VIEW_CANCEL;
            unsigned operation=kind==SI_VIEW_CAPTURE?SI_OP_CAPTURE:kind==SI_VIEW_CONFIRM?SI_OP_CONFIRM:
                kind==SI_VIEW_CLEAR?SI_OP_CLEAR:SI_OP_CANCEL;
            unsigned button=kind==SI_VIEW_CONFIRM?SI_CONFIRM:kind==SI_VIEW_CLEAR?SI_CLEAR:SI_CANCEL;
            unsigned char digest[32]={0};BOOL approved=FALSE,accepted=FALSE;
            if(kind==SI_VIEW_BODY || kind==SI_VIEW_WARNING) si_popup_say(speech,&popup,si_ui.selection,NULL);
            else if(kind>=SI_VIEW_CONFIRM && !popup.enabled[button]) ca_say(speech,L"Przycisk zmiany przypisania jest nieaktywny.");
            else {
                if(operation==SI_OP_CONFIRM && *popup.text[2]) {
                    if(!si_confirm_digest(doc,&popup,digest)) {
                        si_cancel_confirmation();ca_say(speech,L"Nie potwierdzono bieżącego konfliktu przypisań. Zatwierdzenie wstrzymane.");
                        goto action_done;
                    }
                    if(!si_conflict_confirmation_matches(&si_ui.confirmation,doc,&popup,&native,generation,now,digest)) {
                        WCHAR text[MAX_TESTER_SPEECH]={0};si_cancel_confirmation();
                        si_ui.confirmation.armed=TRUE;si_ui.confirmation.operation=SI_OP_CONFIRM;
                        si_ui.confirmation.layout=doc->layout;si_ui.confirmation.model=doc->model;
                        si_ui.confirmation.popup=popup.window;si_ui.confirmation.confirm_button=popup.button[SI_CONFIRM];
                        si_ui.confirmation.source_action=native.source_action;si_ui.confirmation.actual_action=native.actual_action;
                        si_ui.confirmation.id=native.id;si_ui.confirmation.slot=native.slot;
                        si_ui.confirmation.desired=native.desired;si_ui.confirmation.generation=generation;
                        si_ui.confirmation.deadline=now+15000;memcpy(si_ui.confirmation.digest,digest,32);
                        wcscpy(si_ui.confirmation.warning,popup.text[2]);
                        int n=swprintf(text,MAX_TESTER_SPEECH,L"%ls. Zatwierdzenie może usunąć inne przypisania. Naciśnij Enter drugi raz w ciągu 15 sekund, aby zatwierdzić ten wybór.",popup.text[2]);
                        if(n>0 && (unsigned)n<MAX_TESTER_SPEECH) ca_say(speech,text);
                        SecureZeroMemory(text,sizeof(text));goto action_done;
                    }
                    approved=TRUE;
                }
                si_cancel_confirmation();
                accepted=approved?request_si_action_approved(self,menu,doc,operation,&si_ui.item,&popup,button,last_input_tick,digest):
                    request_si_action(self,menu,doc,operation,&si_ui.item,&popup,button,last_input_tick);
                if(accepted) si_capture_request(ui,operation,&si_ui.item,generation);
                else ca_say(speech,L"Nie wysłano akcji. Nie potwierdzono celu lub bieżącego stanu przypisania.");
            }
action_done:
            SecureZeroMemory(digest,sizeof(digest));
        }
    }
    gate_input_mode(si_ui.announced && !si_ui.pending && !si_ui.awaiting,INPUT_MODE_SETTINGS);
done:
    SecureZeroMemory(&popup,sizeof(popup));SecureZeroMemory(&native,sizeof(native));return handled;
}
#endif

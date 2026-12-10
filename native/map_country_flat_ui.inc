#ifndef EU5ACCESS_MAP_COUNTRY_FLAT_UI
#define EU5ACCESS_MAP_COUNTRY_FLAT_UI
/* Worker-only flat presentation. A finite read intent can finish the same
 * requested sixteen-row block after the HWND actor yields; it cannot move
 * to a further block, select a country, or replay a user's Enter by itself.
 */
static BOOL mpcf_ui_open(MpCountryUi *ui,const MapDocument *doc,Speech *speech) {
    ui->flat=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->flat));
    if(!ui->flat || !mpcf_open(ui->flat,doc)) {
        if(ui->flat) {mpcf_clear(ui->flat);HeapFree(GetProcessHeap(),0,ui->flat);ui->flat=NULL;}
        ca_say(speech,L"Nie potwierdzono pełnego źródła krajów. Lista nie została otwarta.");return FALSE;
    }
    ui->source=ui->flat->source;ui->locale=ui->flat->locale;
    ui->loaded=ui->flat->count;ui->open=TRUE;ui->flat_initial=TRUE;return TRUE;
}
static BOOL mpcf_ui_speak(MpCountryUi *ui,const MapDocument *doc,Speech *speech,BOOL opening) {
    WCHAR text[MAX_TESTER_SPEECH]={0};BOOL ok=FALSE;
    if(!ui->flat || !ui->flat->loaded) return FALSE;
    unsigned total=mpc_ui_flat_count(ui),ordinal=0;
    WCHAR filter[MPCT_NAME_CAP*2u+64u]={0};
    if(!total) {
        if(!mpc_ui_flat_empty_current(ui,doc) || !mpfilter_selected_label(ui->filter,doc,filter,(unsigned)(sizeof(filter)/sizeof(*filter))))return FALSE;
        int n=swprintf(text,MAX_TESTER_SPEECH,L"Lista krajów jest pusta. %lsFiltr: %ls. Lewa lub Prawa otwiera sortowanie i filtry; Tab zmienia obszar, Escape wraca do przycisków.",ui->flat_filter_reset?L"Usunięto poprzedni filtr geograficzny. ":L"",filter);
        BOOL said=n>0 && n<(int)MAX_TESTER_SPEECH && ca_say(speech,text);
        if(said)ui->flat_filter_reset=FALSE;return said;
    }
    const WCHAR *name=mpc_ui_flat_name(ui,doc,ui->flat_position);
    if(name && mpfilter_ordinal(ui->filter,ui->source,ui->flat_position,&ordinal) &&
       (!opening || mpfilter_selected_label(ui->filter,doc,filter,(unsigned)(sizeof(filter)/sizeof(*filter))))) {
        int n=opening && ui->flat_initial?swprintf(text,MAX_TESTER_SPEECH,
            L"Lista krajów. %lsPozycji: %u. Filtr: %ls. Kolejność listy gry. Góra i Dół wybierają pozycję, Home i End krańce. Enter wybiera kraj; Lewa lub Prawa otwiera sortowanie i filtry. Tab przechodzi do zakładek informacji, Shift Tab do przycisków. %ls. %u z %u.",
            ui->flat_filter_reset?L"Usunięto poprzedni filtr geograficzny. ":L"",total,filter,name,ordinal+1u,total):opening?
            swprintf(text,MAX_TESTER_SPEECH,L"Lista krajów. Filtr: %ls. %ls. %u z %u.",filter,name,ordinal+1u,total):
            swprintf(text,MAX_TESTER_SPEECH,L"%ls. %u z %u.",name,ordinal+1u,total);
        if(n>0 && n<(int)MAX_TESTER_SPEECH) ok=ca_say(speech,text);
        if(ok)ui->flat_initial=ui->flat_filter_reset=FALSE;
    }
    SecureZeroMemory(text,sizeof(text));return ok;
}
static void mpcf_ui_result(MpCountryUi *ui,const MapDocument *doc,int *result) {
    if(!result || !ui->pending || !*result) return;
    int code=*result;*result=0;ui->pending=FALSE;
    if(ui->selecting) {ui->selecting=FALSE;ui->selection_result=code;return;}
    if(ui->cancelled_naming || !ui->naming || !ui->flat_intent) {
        ui->cancelled_naming=FALSE;ui->flat->pending=FALSE;return;
    }
    BOOL fresh=(LONG)(GetTickCount()-ui->flat_deadline)<0 && own_window_foreground() &&
        !InterlockedCompareExchange(&navigation_paused,0,0) &&
        InterlockedCompareExchange(&pause_generation,0,0)==ui->flat_generation;
    if(!fresh || !mpc_ui_flat_current(ui,doc,ui->flat_target) || !mpcf_names_result(ui->flat,doc,ui->serial,code)) {
        ui->flat->pending=FALSE;ui->naming=FALSE;ui->flat_intent=FALSE;
        ui->name_error=TRUE;ui->announced=FALSE;
    }
}
static void mpcf_ui_names_begin(MpCountryUi *ui,unsigned target) {
    ui->flat_target=target;ui->naming=TRUE;ui->flat_intent=TRUE;
    ui->flat_deadline=GetTickCount()+2000u;
    ui->flat_generation=InterlockedCompareExchange(&pause_generation,0,0);
    ui->name_error=FALSE;ui->announced=FALSE;
}
static BOOL mpcf_ui_step(MpCountryUi *ui,HMODULE self,const MapDocument *doc,Speech *speech) {
    if(!ui->open) return FALSE;
    if(ui->exit_action) {gate_input(FALSE);return TRUE;}
    if(!own_window_foreground() || InterlockedCompareExchange(&navigation_paused,0,0)) {
        mpc_ui_exit_clear(ui);
        gate_input(FALSE);ui->flat_intent=FALSE;
        if(ui->naming) {ui->naming=FALSE;ui->cancelled_naming=ui->pending;}
        ui->announced=FALSE;return TRUE;
    }
    if(ui->naming) {if(mpc_ui_naming_exit(ui,speech))return TRUE;}
    else if((mpc_ui_owned(ui) || ui->selecting || (!ui->validating &&
            (ui->selection_result || ui->name_error))) && mpc_ui_exit_input(ui,speech))return TRUE;
    if(mpc_ui_owned(ui) || ui->selecting) {
        if(ui->naming)gate_input_mode(TRUE,INPUT_MODE_MAP_TREE);else gate_input_mode(TRUE,INPUT_MODE_MAP);
        return TRUE;
    }
    if(mpc_ui_validate_step(ui,doc,speech)) return TRUE;
    if(ui->naming) {
        gate_input(FALSE);
        if(!ui->flat_intent || (LONG)(GetTickCount()-ui->flat_deadline)>=0 ||
           InterlockedCompareExchange(&pause_generation,0,0)!=ui->flat_generation ||
           !mpc_ui_flat_current(ui,doc,ui->flat_target)) {
            ui->naming=FALSE;ui->flat_intent=FALSE;ui->name_error=TRUE;ui->announced=FALSE;
        } else if(mpc_ui_flat_name(ui,doc,ui->flat_target)) {
            ui->flat_position=ui->flat_target;ui->naming=FALSE;ui->flat_intent=FALSE;
            ui->announced=mpcf_ui_speak(ui,doc,speech,ui->flat_initial);
        } else if(mpcf_request_names(ui->flat,self,doc,ui->flat_target,&ui->serial)) {
            ui->pending=TRUE;gate_input_mode(TRUE,INPUT_MODE_MAP_TREE);
        } else {ui->naming=FALSE;ui->flat_intent=FALSE;ui->name_error=TRUE;ui->announced=FALSE;}
        return TRUE;
    }
    if(ui->name_error) {
        ui->name_error=FALSE;gate_input(FALSE);
        ui->announced=ca_say(speech,L"Nie udało się odczytać nazw żądanej części listy. Pozycja pozostaje zachowana. Strzałki wybierają pozycje, Tab zmienia obszar, Escape wraca do przycisków.");return TRUE;
    }
    if(ui->selection_result) {
        int code=ui->selection_result;gate_input(FALSE);
        const WCHAR *name=mpc_ui_flat_name(ui,doc,ui->flat_position);
        if(!name) {mpc_ui_validate_begin(ui,doc,FALSE);return TRUE;}
        ui->selection_result=0;BOOL same=ui->serial==mpc_select_job.serial;
        if(code==ACT_MAP_SELECTED && same && mpc_select_job.dispatched && mpc_select_job.confirmed &&
           mpc_select_result_current(doc,ui->serial)) {
            WCHAR message[MAX_TESTER_SPEECH]={0};
            int n=swprintf(message,MAX_TESTER_SPEECH,
                L"Wybrano kraj: %ls. Kampanii nie rozpoczęto. Tab przechodzi do zakładek informacji. Pozycja listy pozostaje zachowana.",name);
            ui->announced=n>0 && n<(int)MAX_TESTER_SPEECH && ca_say(speech,message);
            SecureZeroMemory(message,sizeof(message));
        } else ui->announced=ca_say(speech,
            code==ACT_DISABLED && same?L"Kraj nie jest dostępny do wyboru w bieżącym lobby. Pozycja listy pozostaje zachowana.":
            code==ACT_MAP_SELECTION_UNCONFIRMED && same && mpc_select_job.dispatched?
                L"Wywołano wybór kraju, ale nie potwierdzono jego wyniku. Nie ponawiam akcji automatycznie.":
                L"Nie potwierdzono wyniku wyboru kraju. Nie ponawiam akcji automatycznie; pozycja listy pozostaje zachowana.");
        return TRUE;
    }
    gate_input_mode(TRUE,ui->failed?INPUT_MODE_MAP:INPUT_MODE_MAP_TREE);
    int action=take_input();
    if(mpc_ui_exit_request(ui,action,speech))return TRUE;
    if(ui->failed) {
        if(!ui->announced) ui->announced=ca_say(speech,L"Nie potwierdzono bieżącej listy krajów. Tab zmienia obszar, Escape wraca do przycisków. Nowe otwarcie Listy krajów odczytuje źródło ponownie.");
        gate_input_mode(ui->announced,INPUT_MODE_MAP);
    } else if(!ui->announced) {
        gate_input(FALSE);
        if((!mpc_ui_flat_count(ui) && mpc_ui_flat_empty_current(ui,doc)) || mpc_ui_flat_name(ui,doc,ui->flat_position)) {
            ui->announced=mpcf_ui_speak(ui,doc,speech,TRUE);
            if(!ui->announced)ui->failed=TRUE;
        }
        else if(mpc_ui_flat_current(ui,doc,ui->flat_position)) mpcf_ui_names_begin(ui,ui->flat_position);
        else {ui->failed=TRUE;ui->announced=FALSE;}
        return TRUE;
    } else gate_input_mode(TRUE,INPUT_MODE_MAP_TREE);
    if(!action)return TRUE;
    if((action==NAV_LEFT || action==NAV_RIGHT) && !ui->failed) {
        ui->sort_requested=TRUE;gate_input(FALSE);return TRUE;
    }
    if(ui->failed || !mpc_ui_flat_count(ui))return TRUE;
    if(action==NAV_ACTIVATE) {
        MpCountryMember member={0};
        if(!mpc_ui_flat_name(ui,doc,ui->flat_position) || !mpcf_member(ui->flat,doc,ui->flat_position,&member))
            {ui->failed=TRUE;ui->announced=FALSE;return TRUE;}
        gate_input(FALSE);
        if(request_mpc_select(self,doc,ui->source,ui->flat_position,&ui->serial))
            ui->pending=ui->selecting=TRUE;
        else ui->announced=ca_say(speech,L"Nie potwierdzono żądania wyboru kraju. Akcji nie wykonano.");
        return TRUE;
    }
    if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
        unsigned target=0;
        if(!mpfilter_move(ui->filter,ui->source,ui->flat_position,action,&target) ||
           !mpc_ui_flat_current(ui,doc,target)) {ui->failed=TRUE;ui->announced=FALSE;gate_input(FALSE);return TRUE;}
        if(mpc_ui_flat_name(ui,doc,target)) {
            ui->flat_position=target;ui->announced=mpcf_ui_speak(ui,doc,speech,FALSE);
        } else {gate_input(FALSE);mpcf_ui_names_begin(ui,target);}
    }
    return TRUE;
}
#endif

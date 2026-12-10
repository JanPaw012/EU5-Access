#ifndef EU5ACCESS_MAP_WORKSPACE
#define EU5ACCESS_MAP_WORKSPACE
enum {MPW_TREE,MPW_TABS,MPW_CONTENT,MPW_BUTTONS,MPW_AREA_COUNT};
enum {MPW_NONE,MPW_HANDLED,MPW_OPEN_LIST,MPW_BACK,MPW_OPEN_RULES,MPW_RANDOM,MPW_OBSERVER,MPW_CLEAR,MPW_LEAVE_LIST};
enum {MPW_BUTTON_START,MPW_BUTTON_LIST,MPW_BUTTON_RANDOM,MPW_BUTTON_OBSERVER,
      MPW_BUTTON_CLEAR,MPW_BUTTON_RULES,MPW_BUTTON_BACK,MPW_BUTTON_COUNT};
#include "map_workspace_content.inc"
typedef struct MpWorkspace {
    MpWorkspaceContent content;
    MpCountryPanelDocument *document;
    McoCatalogue *overview;
    MpCountryLocaleIdentity overview_locale;
    WCHAR overview_name[MCO_CATEGORY_LIMIT][256];
    unsigned overview_next;
    BOOL overview_ready,overview_cached,overview_preparing,pending_overview,overview_attempted,overview_cancelled;
    MapDocument *confirm_start_document;
    MpCountryPanelLayout confirm_start_layout;
    MpStartBinding confirm_start_binding;
    WCHAR confirm_start_caption[256];
    unsigned area,tab_position,content_position,button_position;
    ULONG_PTR serial;
    DWORD deadline;
    DWORD start_deadline;
    BOOL initialized,announced,readable,pending,awaiting,changed;
    BOOL start_confirmation,pending_start,start_waiting;
    BOOL extra_armed,extra_cancel;
} MpWorkspace;
#include "map_workspace_overview.inc"
static void mpw_start_disarm(MpWorkspace *w) {
    w->start_confirmation=FALSE;w->start_deadline=0;
    if(w->confirm_start_document) SecureZeroMemory(w->confirm_start_document,sizeof(*w->confirm_start_document));
    SecureZeroMemory(&w->confirm_start_layout,sizeof(w->confirm_start_layout));
    SecureZeroMemory(&w->confirm_start_binding,sizeof(w->confirm_start_binding));
    SecureZeroMemory(w->confirm_start_caption,sizeof(w->confirm_start_caption));
}
static void mpw_invalidate(MpWorkspace *w) {
    mpw_start_disarm(w);
    mpwc_invalidate(&w->content);
    w->announced=FALSE;w->readable=FALSE;
    /* A pending transport is still owned until its result is consumed. */
    w->awaiting=FALSE;
    /* Utrata fokusu/pauza odbiera gotowość dokumentu, lecz nie usuwa
     * raz opublikowanego cache. Powrót wymaga pełnego świeżego apply. */
    mpwo_suspend(w);
}
static void mpw_clear(MpWorkspace *w) {
    mpwc_clear(&w->content);
    if(w->overview) {SecureZeroMemory(w->overview,sizeof(*w->overview));HeapFree(GetProcessHeap(),0,w->overview);}
    if(w->document) {SecureZeroMemory(w->document,sizeof(*w->document));HeapFree(GetProcessHeap(),0,w->document);}
    if(w->confirm_start_document) {SecureZeroMemory(w->confirm_start_document,sizeof(*w->confirm_start_document));HeapFree(GetProcessHeap(),0,w->confirm_start_document);}
    ZeroMemory(w,sizeof(*w));
}
static BOOL mpw_refresh(MpWorkspace *w,const MapDocument *doc,const MpCountryUi *countries) {
    if(!countries->source || !countries->source->loaded) return FALSE;
    if(!w->document) w->document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*w->document));
    if(!w->document) return FALSE;
    uintptr_t country=w->document->layout.country;unsigned page=w->document->layout.selected_tab;
    if(!mpp_panel_snapshot(doc,countries->source,w->document)) return FALSE;
    if(country!=w->document->layout.country || page!=w->document->layout.selected_tab) {
        w->content_position=0;mpwo_forget_cache(w);w->overview_preparing=FALSE;w->overview_attempted=FALSE;
        w->content.bookmark=FALSE;
    }
    if(w->overview_cached && w->document->layout.selected_tab==MPP_OVERVIEW)
        (void)mpwo_apply(w,doc,countries->source);
    if(w->document->layout.selected_tab==MPP_CONTENT) {
        if(!mpwc_refresh(&w->content,doc,countries->source,w->document,&w->content_position)) return FALSE;
    } else mpwc_invalidate(&w->content);
    if(w->content_position>=w->document->count+(w->document->omitted_category_counts?1u:0u)) w->content_position=0;
    w->readable=TRUE;return TRUE;
}
static void mpw_area(MpWorkspace *w,int action) {
    mpw_start_disarm(w);
    w->area=(w->area+(action==NAV_AREA_PREV?MPW_AREA_COUNT-1u:1u))%MPW_AREA_COUNT;
    w->announced=FALSE;w->changed=TRUE;
}
/* Tylko własne przejścia i status podczas read-only mailboksa. Serial oraz
 * pending pozostają u wyniku. Nie odczytuje starego panelu ani nie wysyła akcji. */
static BOOL mpw_overview_input(MpWorkspace *w,Speech *speech) {
    if(!w || (!w->overview_preparing && !w->pending_overview)) return FALSE;
    if(!own_window_foreground()) {gate_input(FALSE);mpwo_suspend(w);return FALSE;}
    gate_input_mode(TRUE,INPUT_MODE_MAP_CONTENT);int action=take_input();if(!action)return FALSE;
    if(action==NAV_AREA_NEXT || action==NAV_AREA_PREV || action==NAV_BACK) {
        mpwo_cancel(w);
        if(action==NAV_BACK) {mpw_start_disarm(w);w->area=MPW_TREE;w->announced=FALSE;w->changed=TRUE;}
        else mpw_area(w,action);
        static const WCHAR *const area_name[4]={L"Lista krajów",L"Zakładki informacji",L"Treść zakładki",L"Przyciski"};
        WCHAR notice[384]={0};
        int n=swprintf(notice,384u,L"%ls. Przerwano przygotowywanie podpisów liczników. Po zakończeniu wysłanego odczytu nawigacja w tym obszarze będzie dostępna.",area_name[w->area]);
        w->announced=n>0 && n<384 && ca_say(speech,notice);
        SecureZeroMemory(notice,sizeof(notice));
        /* Po konsumpcji wyniku czytamy wybrany obszar, lecz nie ponawiamy read. */
        gate_input(FALSE);return TRUE;
    }
    w->announced=ca_say(speech,w->overview_cancelled?
        L"Oczekiwanie na zakończenie wysłanego odczytu. Tab zmienia obszar, Escape wraca do listy krajów; nie uruchomiono akcji gry.":
        L"Przygotowywanie podpisów liczników. Tab zmienia obszar i przerywa przygotowanie, Escape wraca do listy krajów; Enter i strzałki nie uruchamiają akcji gry.");
    return TRUE;
}
static void mpw_result(MpWorkspace *w,int *result,Speech *speech) {
    if(!w->pending || !*result) return;
    if(w->content.pending) {
        if(mpwc_result(&w->content,result,speech)) {w->pending=FALSE;w->announced=w->content.announced;}
        return;
    }
    int code=*result;*result=0;w->pending=FALSE;
    if(w->pending_overview) {mpwo_result(w,code,speech);return;}
    if(w->pending_start) {
        w->pending_start=FALSE;mpw_start_disarm(w);
        if(code==ACT_MENU_DISPATCHED) {
            w->start_waiting=TRUE;w->deadline=GetTickCount()+120000u;
            ca_say(speech,L"Wywołano rozpoczęcie gry. Oczekiwanie na zmianę stanu; samo wywołanie nie potwierdza wczytania rozgrywki.");return;
        }
        mpw_invalidate(w);ca_say(speech,L"Nie potwierdzono rozpoczęcia gry. Akcji nie ponawiam automatycznie.");return;
    }
    if(code==ACT_MENU_DISPATCHED) {w->awaiting=TRUE;w->deadline=GetTickCount()+8000u;return;}
    mpw_invalidate(w);
    ca_say(speech,code==ACT_EXPIRED?L"Nie przełączono zakładki: żądanie wygasło lub zmienił się fokus.":
        code==ACT_OCCLUDED?L"Przycisk zakładki jest zasłonięty.":
        code==ACT_DISABLED?L"Zakładka jest nieaktywna.":L"Nie potwierdzono aktywnej zakładki. Akcji nie ponawiam automatycznie.");
}
static BOOL mpw_speak(MpWorkspace *w,const MapDocument *doc,MpCountryUi *countries,Speech *speech,BOOL opening) {
    WCHAR text[MAX_TESTER_SPEECH]={0},out[MAX_TESTER_SPEECH]={0};BOOL ok=FALSE;
    static const WCHAR *const area_name[4]={L"Lista krajów",L"Zakładki informacji",L"Treść zakładki",L"Przyciski"};
    /* Readability belongs to this position. A failed public TEXT/caption
     * does not discard the separately loaded panel or mask its next entry;
     * each reader still proves its own fresh layout/path before speaking. */
    w->readable=TRUE;
    if(w->area==MPW_TREE) {
        if(mpc_ui_ready(countries)) return mpc_ui_speak(countries,doc,speech,opening);
        wcscpy(text,L"Otwórz listę krajów. Przycisk. Enter przygotowuje listę w wybranej prezentacji.");w->readable=TRUE;
    } else if(w->area==MPW_BUTTONS) {
        w->readable=TRUE;
        if(w->button_position==0u) {
            WCHAR caption[256]={0};
            if(!mps_start_caption(doc,caption,256u)) {wcscpy(text,L"Nie potwierdzono przycisku rozpoczęcia gry.");w->readable=FALSE;}
            else swprintf(text,MAX_TESTER_SPEECH,L"%ls. Przycisk. Rozpoczęcie gry wymaga drugiego Entera w ciągu 15 sekund.",caption);
            SecureZeroMemory(caption,sizeof(caption));
        }
        else if(w->button_position==1u) swprintf(text,MAX_TESTER_SPEECH,
            L"Lista krajów. Przycisk. Prezentacja: %ls. Spacja zmienia prezentację; Enter otwiera.",
            countries->tree_mode?L"drzewo według kontynentów":L"płaska lista w kolejności gry");
        else if(w->button_position>=MPW_BUTTON_RANDOM && w->button_position<=MPW_BUTTON_CLEAR) {
            if(!mle_button_format(doc,MLE_RANDOM+w->button_position-MPW_BUTTON_RANDOM,text,MAX_TESTER_SPEECH,&w->readable)) {
                wcscpy(text,L"Nie potwierdzono bieżącej kontrolki lobby i trybu gry.");w->readable=FALSE;
            }
        }
        else if(w->button_position==MPW_BUTTON_RULES) wcscpy(text,L"Zasady gry. Przycisk. Enter otwiera panel, Escape w panelu wraca do wyboru państwa.");
        else if(w->button_position==MPW_BUTTON_BACK) wcscpy(text,L"Wstecz do menu głównego. Przycisk. Wymaga drugiego Entera w ciągu 15 sekund.");
        else {wcscpy(text,L"Nie potwierdzono pozycji przycisku lobby.");w->readable=FALSE;}
    } else if(!w->document || !w->document->loaded) {
        wcscpy(text,L"Informacje wybranego kraju nie są jeszcze dostępne. Wybierz go Enterem na liście krajów; Tab przechodzi do następnego obszaru.");
        w->readable=FALSE;
    } else if(w->area==MPW_TABS) {
        WCHAR caption[256]={0};
        if(!mpp_panel_tab_current(doc,countries->source,w->document,w->tab_position,caption,256u)) goto unreadable;
        int n=swprintf(text,MAX_TESTER_SPEECH,L"%ls. Zakładka, %ls. Enter przełącza.",caption,
            w->tab_position==w->document->layout.selected_tab?L"wybrana":L"niewybrana");
        SecureZeroMemory(caption,sizeof(caption));if(n<=0 || n>=(int)MAX_TESTER_SPEECH) goto unreadable;
    } else if(w->content_position==w->document->count && w->document->omitted_category_counts) {
        if(w->document->layout.selected_tab==MPP_OVERVIEW)
            wcscpy(text,L"Ponów odczyt podpisów liczników. Przycisk warstwy dostępności. Enter rozpoczyna nowy odczyt; pozostałe pozycje pozostają dostępne.");
        else {wcscpy(text,L"Nie potwierdzono podpisów dodatkowych liczników. Pozostałe pozycje pozostają dostępne.");w->readable=FALSE;}
    }
    else if(!w->document->count) wcscpy(text,L"Brak tekstowych wpisów w tej zakładce.");
    else if(w->content_position<w->document->count && w->document->item[w->content_position].overview_category) {
        if(!mpwo_item_current(w,doc,countries->source,w->content_position,text,MAX_TESTER_SPEECH)) goto unreadable;
    }
    else if(w->document->layout.selected_tab==MPP_CONTENT) {
        if(!mpwc_speak(&w->content,doc,countries->source,w->document,w->content_position,text,MAX_TESTER_SPEECH)) goto unreadable;
    }
    else if(!mpp_panel_item_current(doc,countries->source,w->document,w->content_position,text,MAX_TESTER_SPEECH)) {
unreadable:
        wcscpy(text,L"Nie udało się odczytać tej pozycji. Strzałki wybierają kolejne, Tab zmienia obszar.");w->readable=FALSE;
    }
    int n=opening?swprintf(out,MAX_TESTER_SPEECH,L"%ls. %ls",area_name[w->area],text):swprintf(out,MAX_TESTER_SPEECH,L"%ls",text);
    if(n>0 && n<(int)MAX_TESTER_SPEECH) ok=ca_say(speech,out);
    SecureZeroMemory(text,sizeof(text));SecureZeroMemory(out,sizeof(out));return ok;
}
static void mpw_start(MpWorkspace *w,const MapDocument *doc,MpCountryUi *countries,HMODULE self,Speech *speech) {
    MpCountryPanelLayout current={0};MpStartBinding binding={0};
    WCHAR caption[256]={0};
    if(!countries->source || !mps_single_player(doc) || !mpp_panel_layout(doc,countries->source,&current) ||
       !mps_button_binding_sample(doc,&binding) || !mps_start_caption(doc,caption,256u)) {
        mpw_start_disarm(w);ca_say(speech,L"Nie potwierdzono wybranego kraju i przycisku rozpoczęcia gry.");return;
    }
    DWORD now=GetTickCount();
    if(w->start_confirmation && w->confirm_start_document && (LONG)(now-w->start_deadline)<0 &&
       !memcmp(w->confirm_start_document,doc,sizeof(*doc)) &&
       !memcmp(&w->confirm_start_layout,&current,sizeof(current)) &&
       mps_binding_matches(&w->confirm_start_binding,&binding) && !wcscmp(w->confirm_start_caption,caption)) {
        mpw_start_disarm(w);gate_input(FALSE);
        if(request_mps_action(self,doc,countries->source,&current,&binding,caption,TRUE,&w->serial)) {
            w->pending=TRUE;w->pending_start=TRUE;
        } else ca_say(speech,L"Nie potwierdzono żądania rozpoczęcia gry. Akcji nie wykonano.");
        return;
    }
    mpw_start_disarm(w);
    if(!mpw_refresh(w,doc,countries) || !w->document->count ||
       memcmp(&current,&w->document->layout,sizeof(current))) {
        ca_say(speech,L"Nie udało się odczytać wybranego kraju. Rozpoczęcie gry wstrzymane.");return;
    }
    WCHAR title[2048]={0},message[MAX_TESTER_SPEECH]={0};
    if(!mpp_panel_item_current(doc,countries->source,w->document,0u,title,2048u)) {
        ca_say(speech,L"Nie udało się odczytać nazwy wybranego kraju. Rozpoczęcie gry wstrzymane.");return;
    }
    if(!w->confirm_start_document) w->confirm_start_document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));
    if(w->confirm_start_document) {
        *w->confirm_start_document=*doc;w->confirm_start_layout=current;w->confirm_start_binding=binding;w->start_deadline=now+15000u;
        wcscpy(w->confirm_start_caption,caption);
        int n=swprintf(message,MAX_TESTER_SPEECH,L"%ls: %ls, z bieżącymi zasadami. Dalsza rozgrywka nie ma jeszcze obsługi dostępności. Naciśnij drugi Enter w ciągu 15 sekund, aby wykonać tę akcję.",caption,title);
        w->start_confirmation=n>0 && n<(int)MAX_TESTER_SPEECH && ca_say(speech,message);
    }
    SecureZeroMemory(title,sizeof(title));SecureZeroMemory(message,sizeof(message));
}
/* Called before the old lobby snapshot: Ready can close the list or change
 * the session before it has a new readable graph. Never call Ready again. */
static BOOL mpw_start_step(MpWorkspace *w,Speech *speech) {
    if(!w->start_waiting) return FALSE;
    gate_input(FALSE);
    if((LONG)(GetTickCount()-w->deadline)>=0) {
        w->start_waiting=FALSE;mpw_invalidate(w);
        ca_say(speech,L"Nie potwierdzono przejścia po rozpoczęciu gry. Akcji nie ponawiam automatycznie.");
    } else if(mps_preparation_changed(w->serial)) {
        w->start_waiting=FALSE;mpw_invalidate(w);
        ca_say(speech,L"Gra zmieniła stan przygotowania po rozpoczęciu. Odczyt rozgrywki nie jest jeszcze obsługiwany.");
        activation_log(L"map_start_preparation_changed",NULL,NULL,1);
    }
    return TRUE;
}
/* Exactly one owner consumes a queued key. A List exit is returned without
 * changing its area/open state; the outer controller owns native close ACK. */
static int mpw_step(MpWorkspace *w,MpCountryUi *countries,HMODULE self,const MapDocument *doc,Speech *speech) {
    w->changed=FALSE;w->extra_cancel=FALSE;
    if(countries->exit_action) {gate_input(FALSE);return MPW_LEAVE_LIST;}
    if(w->start_confirmation && (LONG)(GetTickCount()-w->start_deadline)>=0) mpw_start_disarm(w);
    if(!w->initialized) {w->initialized=TRUE;w->area=MPW_BUTTONS;w->button_position=1u;}
    if(w->pending) {if(w->pending_overview)(void)mpw_overview_input(w,speech);else gate_input(FALSE);return MPW_HANDLED;}
    if(w->content.awaiting) {
        unsigned state=mpwc_step(&w->content,doc,countries->source,speech);
        if(w->content.area_request) {
            int action=w->content.area_request;w->content.area_request=0;
            if(action==NAV_BACK) {w->area=MPW_TREE;w->announced=FALSE;w->changed=TRUE;}
            else mpw_area(w,action);
        } else if(state==MPWC_REFRESH) {
            w->announced=FALSE;
            if(mpw_refresh(w,doc,countries)) mpwc_notice(&w->content,speech,w->content.desired?L"Kategoria rozwinięta. Dół wybiera jej wpisy.":L"Kategoria zwinięta.");
            else {mpwc_invalidate(&w->content);mpwc_notice(&w->content,speech,L"Stan kategorii zmienił się, lecz nie potwierdzono jej bieżących wpisów. Akcji nie ponawiam automatycznie.");}
            w->announced=w->content.announced;
        } else if(state==MPWC_HANDLED && !w->content.awaiting) w->announced=w->content.announced;
        return MPW_HANDLED;
    }
    if(w->overview_preparing) {
        (void)mpw_overview_input(w,speech);
        if(w->overview_preparing) mpwo_step(w,self,doc,countries,speech);
        return MPW_HANDLED;
    }
    if(w->awaiting) {
        gate_input(FALSE);
        if((LONG)(GetTickCount()-w->deadline)>=0) {
            mpw_invalidate(w);ca_say(speech,L"Nie potwierdzono przełączenia zakładki. Akcji nie ponawiam automatycznie.");return MPW_HANDLED;
        }
        if(mpt_result_current(doc,countries->source,w->serial) && mpw_refresh(w,doc,countries)) {
            w->awaiting=FALSE;w->announced=FALSE;
            ca_say(speech,L"Przełączenie zakładki potwierdzone. Tab przechodzi do jej treści.");
            activation_log(L"map_country_tab_confirmed",NULL,NULL,(int)w->document->layout.selected_tab);
        }
        return MPW_HANDLED;
    }
    if(countries->building || countries->naming || (countries->pending && !countries->cancelled_naming) || countries->selection_result) {
        (void)mpc_ui_step(countries,self,doc,speech);
        if(countries->exit_action)return MPW_LEAVE_LIST;
        w->area=MPW_TREE;w->announced=FALSE;w->readable=FALSE;
        if(!countries->building && !countries->naming && !countries->pending) w->announced=countries->announced;
        if(!countries->open) {w->area=MPW_BUTTONS;w->button_position=1u;w->announced=FALSE;}
        return MPW_HANDLED;
    }
    if(w->area==MPW_TREE && countries->open) {
        if(!w->announced) countries->announced=FALSE;
        if(mpc_ui_step(countries,self,doc,speech)) {
            if(countries->exit_action)return MPW_LEAVE_LIST;
            w->announced=countries->announced;
            if(!countries->open) {w->area=MPW_BUTTONS;w->button_position=1u;w->announced=FALSE;}
            return MPW_HANDLED;
        }
    }
    if(!w->announced) {
        gate_input(FALSE);
        if(w->area==MPW_TABS || w->area==MPW_CONTENT) (void)mpw_refresh(w,doc,countries);
        if(w->area==MPW_CONTENT && w->document && w->document->loaded &&
           w->document->layout.selected_tab==MPP_OVERVIEW && w->document->omitted_category_counts && !w->overview_attempted &&
           mpwo_begin(w,doc,countries->source)) {
            gate_input(FALSE);mpwo_announce(w,speech);mpwo_step(w,self,doc,countries,speech);return MPW_HANDLED;
        }
        w->announced=mpw_speak(w,doc,countries,speech,TRUE);return MPW_HANDLED;
    }
    unsigned mode=w->area==MPW_BUTTONS && w->button_position==MPW_BUTTON_LIST?INPUT_MODE_MAP_LIST_BUTTON:
        w->area==MPW_CONTENT && w->document && w->document->loaded && w->document->layout.selected_tab==MPP_CONTENT?INPUT_MODE_MAP_CONTENT:INPUT_MODE_MAP;
    gate_input_mode(own_window_foreground(),mode);int action=take_input();if(!action)return MPW_HANDLED;
    if(action==NAV_AREA_NEXT || action==NAV_AREA_PREV) {mpw_area(w,action);gate_input(FALSE);return MPW_HANDLED;}
    if(action==NAV_TOGGLE && w->area==MPW_BUTTONS && w->button_position==MPW_BUTTON_LIST) {
        if(mpc_ui_toggle_presentation(countries)) {
            mpw_invalidate(w);mpwo_forget_cache(w);w->changed=TRUE;
            if(w->document)SecureZeroMemory(w->document,sizeof(*w->document));
            w->announced=ca_say(speech,countries->tree_mode?
                L"Prezentacja: drzewo według kontynentów. Zmieniono tylko sposób prezentacji. Enter otwiera.":
                L"Prezentacja: płaska lista w kolejności gry. Zmieniono tylko sposób prezentacji. Enter otwiera.");
        }
        gate_input(FALSE);return MPW_HANDLED;
    }
    if(action==NAV_BACK) {
        mpw_start_disarm(w);
        if(w->extra_armed) {w->extra_cancel=TRUE;return MPW_HANDLED;}
        w->area=MPW_TREE;w->announced=FALSE;w->changed=TRUE;gate_input(FALSE);return MPW_HANDLED;
    }
    if(w->area==MPW_CONTENT && w->document && w->document->loaded && w->document->layout.selected_tab==MPP_CONTENT) {
        unsigned handled=mpwc_key(&w->content,self,doc,countries->source,w->document,&w->content_position,action,speech);
        if(handled!=MPWC_PASS) {w->pending=w->content.pending;w->announced=w->content.announced;return MPW_HANDLED;}
    }
    if(action==NAV_ACTIVATE) {
        if(w->area==MPW_CONTENT && w->document && w->document->loaded &&
           w->content_position<w->document->count && w->document->item[w->content_position].diplomacy_owner) {
            ca_say(speech,L"Pozycja odczytowa. Alt+T odczytuje podpowiedź; Tab zmienia obszar.");return MPW_HANDLED;
        }
        if(w->area==MPW_CONTENT && w->document && w->document->loaded &&
           w->document->layout.selected_tab==MPP_OVERVIEW && w->document->omitted_category_counts &&
           w->content_position==w->document->count) {
            gate_input(FALSE);
            MpCountryPanelLayout before=w->document->layout;
            if(!w->readable || !mpw_refresh(w,doc,countries) || !w->document->loaded ||
               w->document->layout.selected_tab!=MPP_OVERVIEW || !w->document->omitted_category_counts ||
               memcmp(&before,&w->document->layout,sizeof(before)) ||
               !mpwo_begin(w,doc,countries->source)) {
                w->announced=ca_say(speech,L"Nie potwierdzono świeżych danych do odczytu podpisów liczników. Nie wysłano nowego żądania.");
                return MPW_HANDLED;
            }
            mpwo_announce(w,speech);mpwo_step(w,self,doc,countries,speech);return MPW_HANDLED;
        }
        if(w->area==MPW_TREE || (w->area==MPW_BUTTONS && w->button_position==1u)) {
            w->area=MPW_TREE;w->announced=FALSE;w->changed=TRUE;
            if(mpc_ui_ready(countries)) {countries->announced=FALSE;return MPW_HANDLED;}
            return MPW_OPEN_LIST;
        }
        if(w->area==MPW_BUTTONS && w->button_position==MPW_BUTTON_RULES) {mpw_start_disarm(w);return MPW_OPEN_RULES;}
        if(w->area==MPW_BUTTONS && w->button_position==MPW_BUTTON_BACK) {mpw_start_disarm(w);return MPW_BACK;}
        if(w->area==MPW_BUTTONS && w->button_position>=MPW_BUTTON_RANDOM && w->button_position<=MPW_BUTTON_CLEAR) {
            mpw_start_disarm(w);
            if(!w->readable) {ca_say(speech,L"Bieżący stan tej kontrolki nie dopuszcza aktywacji.");return MPW_HANDLED;}
            return MPW_RANDOM+w->button_position-MPW_BUTTON_RANDOM;
        }
        if(w->area==MPW_BUTTONS) {
            if(!w->readable) {mpw_start_disarm(w);ca_say(speech,L"Nie potwierdzono przycisku rozpoczęcia gry. Akcji nie wykonano.");}
            else if(w->button_position==MPW_BUTTON_START)mpw_start(w,doc,countries,self,speech);
            return MPW_HANDLED;
        }
        if(w->area!=MPW_TABS) {ca_say(speech,L"Pozycja odczytowa. Tab przechodzi do innego obszaru.");return MPW_HANDLED;}
        if(!w->readable || !w->document || !w->document->loaded ||
           !request_mpt_action(self,doc,countries->source,&w->document->layout,w->tab_position,&w->serial)) {
            ca_say(speech,L"Nie potwierdzono żądania przełączenia tej zakładki.");return MPW_HANDLED;
        }
        gate_input(FALSE);w->pending=TRUE;return MPW_HANDLED;
    }
    if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
        mpw_start_disarm(w);
        w->changed=TRUE;
        unsigned count=w->area==MPW_TABS?5u:w->area==MPW_BUTTONS?MPW_BUTTON_COUNT:
            w->area==MPW_CONTENT && w->document && w->document->loaded?
                w->document->count+(w->document->omitted_category_counts?1u:0u):1u;
        unsigned *position=w->area==MPW_TABS?&w->tab_position:w->area==MPW_BUTTONS?&w->button_position:&w->content_position;
        *position=(unsigned)move_selection((int)*position,action,count?count:1u);
        /* Only an absent panel needs a full snapshot. An unreadable item
         * retains the loaded document; the next item uses its narrow reader
         * instead of rebuilding/clearing the whole panel on every arrow. */
        if((w->area==MPW_TABS || w->area==MPW_CONTENT) &&
           (!w->document || !w->document->loaded)) (void)mpw_refresh(w,doc,countries);
        if(!mpw_speak(w,doc,countries,speech,FALSE)) {w->announced=FALSE;gate_input(FALSE);}
    }
    return MPW_HANDLED;
}
#endif

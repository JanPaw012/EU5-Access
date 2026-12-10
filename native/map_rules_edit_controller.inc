#ifndef EU5ACCESS_MAP_RULES_EDIT_CONTROLLER
#define EU5ACCESS_MAP_RULES_EDIT_CONTROLLER
/* Four accessibility areas. Moving/reading never mutates the game.
 * L/R select a single adjacent native step; two Enters authorize that step.
 * Resident jobs are retained through timeout, pause and transport drain. */
enum {MRU_TABS,MRU_RULES,MRU_PANEL,MRU_RETURN};
typedef struct MreUi {
    MrcDocument *document,*scratch;
    MrcPanel *panel,*panel_scratch;
    MrcItem armed_item;
    ULONG_PTR owner,serial;
    unsigned area,tab,position[3],panel_position,direction;
    DWORD deadline,confirm_deadline,poll;
    int read_action;
    DWORD read_tick;
    LONG read_generation;
    unsigned read_area,read_page,read_position,read_tab;
    BOOL pending,awaiting,cancelled,confirmation,notice,busy_notice;
} MreUi;
static MreUi mre_ui;
#ifdef EU5ACCESS_MAP_RULES_PRESET_ACTIVATION
static void mrw_ui_invalidate(void);
static void mrw_ui_clear(void);
static BOOL mrw_ui_open(HMODULE self,Speech *speech,DWORD tick,LONG generation);
#endif
#ifdef EU5ACCESS_MAP_RULES_PANEL_ACTIVATION
static void mrp_ui_disarm(void);
static void mrp_ui_clear(void);
#endif
static void mre_ui_read_clear(void) {
    mre_ui.read_action=0;mre_ui.read_tick=0;mre_ui.read_generation=0;
    mre_ui.read_area=mre_ui.read_page=mre_ui.read_position=mre_ui.read_tab=0;
}
static BOOL mre_ui_intent_current(DWORD tick,LONG generation) {
    return GetTickCount()-tick<300u && own_window_foreground() &&
        !InterlockedCompareExchange(&navigation_paused,0,0) &&
        InterlockedCompareExchange(&pause_generation,0,0)==generation;
}
static BOOL mre_ui_read_only(int action) {
    return action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST ||
        action==NAV_AREA_NEXT || action==NAV_AREA_PREV ||
        ((mre_ui.area==MRU_RULES || (mre_ui.area==MRU_PANEL &&
#ifdef EU5ACCESS_MAP_RULES_PANEL_ACTIVATION
          action==NAV_TOGGLE &&
#endif
          TRUE)) && !mre_ui.direction && !mre_ui.confirmation &&
         (action==NAV_ACTIVATE || action==NAV_TOGGLE));
}
static void mre_ui_read_wait(int action,DWORD tick,LONG generation) {
    MrcDocument *doc=mre_ui.document;
    if(!doc || !doc->loaded || doc->root.page_index>=3u || !mre_ui_intent_current(tick,generation))return;
    /* Only a pure read intent may reach here. Position is still the original
     * one; no native request, saved-value speech or deadline renewal. */
    mre_ui.read_action=action;mre_ui.read_tick=tick;mre_ui.read_generation=generation;
    mre_ui.read_area=mre_ui.area;mre_ui.read_page=doc->root.page_index;
    mre_ui.read_position=mre_ui.area==MRU_PANEL?mre_ui.panel_position:mre_ui.position[doc->root.page_index];mre_ui.read_tab=mre_ui.tab;
}
static BOOL mre_ui_read_pin_current(void) {
    MrcDocument *doc=mre_ui.document;
    return doc && doc->loaded && doc->root.page_index==mre_ui.read_page && mre_ui.read_page<3u &&
        mre_ui.area==mre_ui.read_area && mre_ui.tab==mre_ui.read_tab &&
        (mre_ui.area==MRU_PANEL?mre_ui.panel_position:mre_ui.position[mre_ui.read_page])==mre_ui.read_position &&
        mre_ui_intent_current(mre_ui.read_tick,mre_ui.read_generation);
}
static void mre_ui_disarm(void) {
#ifdef EU5ACCESS_MAP_RULES_PANEL_ACTIVATION
    mrp_ui_disarm();
#endif
    mre_ui.confirmation=FALSE;mre_ui.confirm_deadline=0;
    SecureZeroMemory(&mre_ui.armed_item,sizeof(mre_ui.armed_item));
}
static void mre_ui_panel_refused(Speech *speech,const WCHAR *message) {
    mre_ui_read_clear();mre_ui_disarm();mre_ui.direction=0;
    if(own_window_foreground() && !InterlockedCompareExchange(&navigation_paused,0,0))
        (void)ca_say(speech,message);
}
static void mre_ui_invalidate(void) {
#ifdef EU5ACCESS_MAP_RULES_PRESET_ACTIVATION
    mrw_ui_invalidate();
#endif
    mre_ui_read_clear();mre_ui_disarm();mre_ui.direction=0;
    if(mre_ui.panel)SecureZeroMemory(mre_ui.panel,sizeof(*mre_ui.panel));
    if(mre_ui.panel_scratch)SecureZeroMemory(mre_ui.panel_scratch,sizeof(*mre_ui.panel_scratch));
    if(mre_ui.pending || mre_ui.awaiting)mre_ui.cancelled=TRUE;
}
static void mre_ui_clear(void) {
    mre_ui_invalidate();if(mre_ui.pending)return;
#ifdef EU5ACCESS_MAP_RULES_PRESET_ACTIVATION
    mrw_ui_clear();
#endif
#ifdef EU5ACCESS_MAP_RULES_PANEL_ACTIVATION
    mrp_ui_clear();
#endif
    if(mre_ui.document){SecureZeroMemory(mre_ui.document,sizeof(*mre_ui.document));HeapFree(GetProcessHeap(),0,mre_ui.document);}
    if(mre_ui.scratch){SecureZeroMemory(mre_ui.scratch,sizeof(*mre_ui.scratch));HeapFree(GetProcessHeap(),0,mre_ui.scratch);}
    if(mre_ui.panel)HeapFree(GetProcessHeap(),0,mre_ui.panel);
    if(mre_ui.panel_scratch)HeapFree(GetProcessHeap(),0,mre_ui.panel_scratch);
    SecureZeroMemory(&mre_ui,sizeof(mre_ui));
}
static BOOL mre_ui_storage(void) {
    if(!mre_ui.document)mre_ui.document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*mre_ui.document));
    if(!mre_ui.scratch)mre_ui.scratch=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*mre_ui.scratch));
    return mre_ui.document && mre_ui.scratch;
}
static BOOL mre_ui_panel_storage(void) {
    if(!mre_ui.panel)mre_ui.panel=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*mre_ui.panel));
    if(!mre_ui.panel_scratch)mre_ui.panel_scratch=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*mre_ui.panel_scratch));
    return mre_ui.panel && mre_ui.panel_scratch;
}
static void mre_ui_speak_extra(Speech *speech,BOOL area,const WCHAR *prefix) {
    MrcDocument *doc=mre_ui.document;WCHAR text[1024]={0},message[2048]={0};
    if(mre_ui.area==MRU_RETURN) wcscpy(text,L"Powrót do wyboru państwa. Enter lub Escape.");
    else if(mre_ui.area==MRU_PANEL) {
        if(!mre_ui.panel || !mre_ui.panel->loaded)wcscpy(text,L"Nie udało się odczytać ustawień panelu Zasad. Tab ponawia odczyt; Escape wraca.");
        else if(!mre_ui.panel->count)wcscpy(text,L"Ustawienia panelu. Brak dostępnych pozycji.");
        else {
            if(mre_ui.panel_position>=mre_ui.panel->count)mre_ui.panel_position=mre_ui.panel->count-1u;
            const MrcPanelItem *item=&mre_ui.panel->item[mre_ui.panel_position];
            (void)swprintf(text,1024,L"%ls%ls. %ls%ls%u z %u.%ls",area?L"Ustawienia panelu. ":L"",
                item->name,item->value,item->value[0]?L". ":L"",mre_ui.panel_position+1u,mre_ui.panel->count,
#ifdef EU5ACCESS_MAP_RULES_PANEL_ACTIVATION
                L" Enter wybiera działanie."
#else
                L" Odczytowe."
#endif
                );
        }
    }
    else if(!doc || !doc->loaded) wcscpy(text,L"Nie udało się odczytać Zasad gry. Tab ponawia odczyt na żądanie; Escape wraca do wyboru państwa.");
    else if(mre_ui.area==MRU_TABS) {
        (void)swprintf(text,1024,L"%ls%ls. %u z 3. %ls",area?L"Zakładki. ":L"",doc->root.tab_caption[mre_ui.tab],mre_ui.tab+1u,
            mre_ui.tab==doc->root.page_index?L"Wybrana.":L"Enter otwiera.");
    } else {
        unsigned p=mre_ui.position[doc->root.page_index];
        if(!doc->count) wcscpy(text,L"Reguły. Brak dostępnych reguł w tej zakładce.");
        else {
        if(p>=doc->count)p=mre_ui.position[doc->root.page_index]=doc->count-1u;
        const MrcItem *item=&doc->item[p];
        (void)swprintf(text,1024,L"%ls%ls. %ls. %u z %u. Wariant %u z %u.",area?L"Reguły. ":L"",item->name,item->value,p+1u,doc->count,
            item->choice_index+1u,(unsigned)item->choices.count);
        }
    }
    int n=swprintf(message,2048,L"%ls%ls",prefix?prefix:L"",text);
    if(n>0 && n<2048)(void)ca_say(speech,message);
    SecureZeroMemory(text,sizeof(text));SecureZeroMemory(message,sizeof(message));
}
static void mre_ui_speak(Speech *speech,BOOL area) {mre_ui_speak_extra(speech,area,NULL);}
static void mre_ui_begin(ULONG_PTR owner,Speech *speech) {
    if(mre_ui.pending)return;mre_ui_clear();mre_ui.owner=owner;mre_ui.area=MRU_TABS;
    BOOL okay=mre_ui_storage() && mre_document(owner,mre_ui.document);
    if(okay)mre_ui.tab=mre_ui.document->root.page_index;
    mre_ui_speak_extra(speech,TRUE,L"Zasady gry. Otworzono panel. Tab przełącza zakładki, reguły, ustawienia panelu i powrót. Góra i Dół wybierają pozycję. Enter na regule czyta opis. Lewa lub Prawa wybiera kierunek zmiany, potem dwa Entery ją zatwierdzają. Enter w ustawieniach panelu wybiera działanie; zmiany wymagają potwierdzenia. Escape anuluje zamiar lub wraca do wyboru państwa. ");
}
static BOOL mre_ui_result(int *result,Speech *speech) {
    if(!mre_ui.pending || !result || !*result)return FALSE;
    int code=*result;*result=0;mre_ui.pending=FALSE;
#ifdef EU5ACCESS_MAP_RULES_PANEL_ACTIVATION
    if(mrp_job && mrp_job->serial==mre_ui.serial && mrp_job->native_fault)code=ACT_FAULT;
#endif
    if(code==ACT_MENU_DISPATCHED && !mre_ui.cancelled && own_window_foreground() &&
       !InterlockedCompareExchange(&navigation_paused,0,0)) {
        mre_ui.awaiting=TRUE;mre_ui.deadline=GetTickCount()+8000u;mre_ui.poll=0;
    } else {
        mre_ui.awaiting=FALSE;mre_ui.cancelled=TRUE;mre_ui_disarm();
        if(own_window_foreground() && !InterlockedCompareExchange(&navigation_paused,0,0))
            (void)ca_say(speech,code==ACT_OCCLUDED?L"Kontrolka reguły jest zasłonięta lub poza widocznym obszarem. Zmiana nie została wykonana.":
                code==ACT_DISABLED?L"Kontrolka Zasad gry jest nieaktywna.":
                code==ACT_FAULT?L"Błąd wywołania. Aktywacja wyłączona do następnego startu gry.":
                L"Nie potwierdzono możliwości wykonania akcji Zasad gry.");
    }
    return TRUE;
}
static BOOL mre_ui_fresh(Speech *speech,BOOL announce_busy,DWORD tick,LONG generation) {
    MrcDocument *doc=mre_ui.document;MrcItem item={0};
    if(mre_ui.area==MRU_PANEL) {
        if(!mre_ui_panel_storage()) {
            if(announce_busy)mre_ui_panel_refused(speech,L"Nie przygotowano potwierdzenia ustawień Zasad. Niczego nie zmieniono. Enter rozpoczyna nową próbę.");
            return FALSE;
        }
        if(!mre_panel_read(mre_ui.owner,doc && doc->loaded?&doc->root:NULL,mre_ui.panel,mre_ui.panel_scratch)) {
            mre_ui_disarm();mre_ui.direction=0;
            if(mre_read_failure!=MRE_READ_BUSY)SecureZeroMemory(mre_ui.panel,sizeof(*mre_ui.panel));
            if(announce_busy)mre_ui_panel_refused(speech,mre_read_failure==MRE_READ_BUSY?
                L"Interfejs ustawień Zasad gry jest aktualizowany. Potwierdzenie anulowano. Niczego nie zmieniono. Enter ponownie rozpoczyna potwierdzenie.":
                L"Nie potwierdzono bieżących ustawień panelu Zasad. Potwierdzenie anulowano. Niczego nie zmieniono. Tab ponawia odczyt; Escape wraca.");
            else if(mre_read_failure!=MRE_READ_BUSY && mre_ui_intent_current(tick,generation))
                (void)ca_say(speech,L"Nie potwierdzono bieżących ustawień panelu Zasad. Tab ponawia odczyt; Escape wraca.");
            return FALSE;
        }
        if(!mre_ui_intent_current(tick,generation)) {
            mre_ui_read_clear();mre_ui_disarm();mre_ui.direction=0;
            if(announce_busy)mre_ui_panel_refused(speech,L"Nie potwierdzono ważności klawisza lub bieżącego stanu ustawień Zasad. Potwierdzenie anulowano. Niczego nie zmieniono. Enter rozpoczyna nową próbę.");
            return FALSE;
        }
        *mre_ui.panel=*mre_ui.panel_scratch;SecureZeroMemory(mre_ui.panel_scratch,sizeof(*mre_ui.panel_scratch));return TRUE;
    }
    if(!doc || !doc->loaded || mre_ui.area!=MRU_RULES || !doc->count)return FALSE;
    unsigned p=mre_ui.position[doc->root.page_index];if(p>=doc->count)return FALSE;
    if(!mre_read(mre_ui.owner,&doc->root,&doc->item[p],&item)) {
        mre_ui_disarm();mre_ui.direction=0;
        if(!mre_ui_intent_current(tick,generation)) {mre_ui_read_clear();return FALSE;}
        if(mre_read_failure==MRE_READ_BUSY) {
            /* Keep ownership, not permission to speak saved values or act.
             * A retained pure read still owes the complete live proof. */
            if(announce_busy && !mre_ui.busy_notice) {mre_ui.busy_notice=TRUE;
                (void)ca_say(speech,L"Interfejs Zasad gry jest aktualizowany. Nie odczytano pozycji ani nie wykonano akcji. Spróbuj ponownie.");}
            return FALSE;
        }
        doc->loaded=FALSE;
        (void)ca_say(speech,L"Nie potwierdzono bieżącego źródła reguły. Akcja nie została wykonana. Tab ponawia odczyt na żądanie; Escape wraca.");return FALSE;
    }
    if(!mre_ui_intent_current(tick,generation)) {mre_ui_read_clear();mre_ui_disarm();mre_ui.direction=0;return FALSE;}
    if(!mre_item_equal(&item,&doc->item[p])) {mre_ui_disarm();mre_ui.direction=0;}
    mre_ui.busy_notice=FALSE;doc->item[p]=item;return TRUE;
}
static void mre_ui_request(HMODULE self,unsigned kind,unsigned target,const MrcItem *item,Speech *speech) {
    ULONG_PTR serial=0;mre_ui_read_clear();mre_ui_disarm();
    if(!request_mre_action(self,mre_ui.owner,&mre_ui.document->root,item,kind,target,&serial)) {
        (void)ca_say(speech,L"Nie potwierdzono możliwości wykonania akcji Zasad gry. Akcja nie została wykonana.");return;
    }
    mre_ui.serial=serial;mre_ui.pending=TRUE;mre_ui.awaiting=FALSE;mre_ui.cancelled=FALSE;mre_ui.notice=FALSE;
    mre_ui.direction=0;gate_input(FALSE);
}
static void mre_ui_timeout(Speech *speech) {
    mre_ui_read_clear();mre_ui.awaiting=FALSE;mre_ui.cancelled=TRUE;mre_ui_disarm();
    if(mre_ui.document)mre_ui.document->loaded=FALSE;
    if(own_window_foreground() && !InterlockedCompareExchange(&navigation_paused,0,0))
        (void)ca_say(speech,L"Nie potwierdzono wyniku akcji Zasad gry w limicie czasu. Nie ponawiam jej automatycznie.");
}
static void mre_ui_check_timeout(Speech *speech) {
    if(mre_ui.awaiting && !mre_ui.pending && !mre_ui.cancelled &&
       (LONG)(GetTickCount()-mre_ui.deadline)>=0)mre_ui_timeout(speech);
}
#ifdef EU5ACCESS_MAP_RULES_PANEL_ACTIVATION
#include "map_rules_panel_controller.inc"
#endif
#ifdef EU5ACCESS_MAP_RULES_PRESET_ACTIVATION
#include "map_rules_preset_controller.inc"
#endif
static int mre_ui_view_busy(Speech *speech) {
    /* Capture a first pure read even when the outer window proof, rather
     * than the item read, encountered BUSY. Otherwise no read_action exists
     * to select the worker's short wait and the queued key can expire there.
     * Classify before disarming: a confirmation must never become a delayed
     * description Enter. Return is handed to its separate pure admission;
     * native changes are consumed, never saved for replay. */
    BOOL armed=mre_ui.direction || mre_ui.confirmation;
    int action=take_input();DWORD tick=last_input_tick;
    LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    BOOL pure=mre_ui_read_only(action);
    /* An in-flight native change owns a different result/ACK lifetime.
     * No read key or former waiting read may survive that operation. */
    if(mre_ui.pending || mre_ui.awaiting) {mre_ui_read_clear();mre_ui_disarm();mre_ui.direction=0;return 0;}
    /* A frame changing while the user listens is not a new key or a source
     * loss. Keep only the UI choice/pin and its ORIGINAL confirmation TTL.
     * No action runs here; every later Enter still owes a complete fresh
     * root/item proof and the normal HWND actor. A key actually received
     * during BUSY is consumed below, never stored as a native operation. */
    if(!action) {
        if(mre_ui.read_action && !mre_ui_read_pin_current())mre_ui_read_clear();
        return 0;
    }
    /* Return is a new pure admission in the outer owner. A confirmation
     * Escape remains cancellation only, never a deferred panel close. */
    if(!armed && (action==NAV_BACK || (action==NAV_ACTIVATE && mre_ui.area==MRU_RETURN)) &&
       mre_ui_intent_current(tick,generation)) {
        mre_ui_read_clear();return NAV_BACK;
    }
#ifdef EU5ACCESS_MAP_RULES_PRESET_ACTIVATION
    /* Opening the existing preset window has an explicit admission stage.
     * Retain only the original Enter/local SAVE route, without posting or
     * claiming the outer busy view is ready. Full live proof is still owed. */
    if(action==NAV_ACTIVATE && mrw_ui_open_selected()) {
        mre_ui_read_clear();(void)mrw_ui_open_prepare(speech,tick,generation);return 0;
    }
#endif
    mre_ui_disarm();mre_ui.direction=0;
#ifdef EU5ACCESS_MAP_RULES_PANEL_ACTIVATION
    if(action==NAV_ACTIVATE && mre_ui.area==MRU_PANEL)
        mre_ui_panel_refused(speech,mre_ui_intent_current(tick,generation)?
            L"Interfejs ustawień Zasad gry jest aktualizowany. Nie rozpoczęto ani nie wykonano zmiany. Enter ponownie rozpoczyna potwierdzenie.":
            L"Nie potwierdzono ważności klawisza lub bieżącego stanu ustawień Zasad. Potwierdzenie anulowano. Niczego nie zmieniono. Enter rozpoczyna nową próbę.");
    else
#endif
    if(armed && action==NAV_ACTIVATE && mre_ui_intent_current(tick,generation))
        (void)ca_say(speech,mre_ui.area==MRU_RULES?
            L"Interfejs Zasad gry jest aktualizowany. Anulowano zamiar zmiany; wybierz kierunek ponownie. Niczego nie zmieniono.":
            L"Interfejs Zasad gry jest aktualizowany. Anulowano zamiar zmiany; Enter ponownie rozpoczyna potwierdzenie. Niczego nie zmieniono.");
    if(action==NAV_BACK && mre_ui_intent_current(tick,generation))
        (void)ca_say(speech,armed?
            L"Anulowano zamiar zmiany. Nie zamknięto Zasad gry; interfejs jest aktualizowany.":
            L"Interfejs Zasad gry jest aktualizowany. Nie wykonano powrotu; naciśnij Escape ponownie.");
    if(action || armed) {
        mre_ui_read_clear();
        if(action && pure)mre_ui_read_wait(action,tick,generation);
    }
    return 0;
}
/* Returns NAV_BACK only for explicit panel return. No background actions. */
static int mre_ui_step(ULONG_PTR owner,HMODULE self,Speech *speech) {
    if(owner!=mre_ui.owner) {mre_ui_begin(owner,speech);gate_input(FALSE);return 0;}
    if(mre_ui.pending) {gate_input(FALSE);return 0;}
    if(mre_ui.awaiting) {
        gate_input(FALSE);
        if(mre_ui.cancelled) {mre_ui.awaiting=FALSE;return 0;}
        if((LONG)(GetTickCount()-mre_ui.deadline)>=0) {
            mre_ui_timeout(speech);return 0;
        }
        if((LONG)(GetTickCount()-mre_ui.poll)<0)return 0;mre_ui.poll=GetTickCount()+150u;
        if(!mre_ack(mre_ui.serial,mre_ui.scratch))return 0;
        if((LONG)(GetTickCount()-mre_ui.deadline)>=0) {mre_ui_timeout(speech);return 0;}
        if(!own_window_foreground() || InterlockedCompareExchange(&navigation_paused,0,0)) {mre_ui_invalidate();return 0;}
        *mre_ui.document=*mre_ui.scratch;mre_ui.awaiting=FALSE;mre_ui.cancelled=FALSE;
        mre_ui.tab=mre_ui.document->root.page_index;
#ifdef EU5ACCESS_MAP_RULES_PANEL_ACTIVATION
        if(mrp_ui_after_ack(speech))return 0;
#endif
        mre_ui_speak_extra(speech,TRUE,L"Potwierdzono zmianę Zasad gry. ");return 0;
    }
    gate_input_mode(TRUE,INPUT_MODE_RULES);int action=take_input();
    DWORD tick=last_input_tick;LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    if(action)mre_ui_read_clear(); /* A new physical key replaces a waiting read. */
    else if(mre_ui.read_action) {
        if(!mre_ui_read_pin_current()) {mre_ui_read_clear();return 0;}
        action=mre_ui.read_action;tick=mre_ui.read_tick;generation=mre_ui.read_generation;mre_ui_read_clear();
    } else return 0;
    BOOL panel_enter=FALSE;
#ifdef EU5ACCESS_MAP_RULES_PANEL_ACTIVATION
    panel_enter=mre_ui.area==MRU_PANEL && action==NAV_ACTIVATE;
#endif
    if(!mre_ui_intent_current(tick,generation)) {
        mre_ui_invalidate();
        if(panel_enter)mre_ui_panel_refused(speech,L"Nie potwierdzono ważności klawisza lub bieżącego stanu ustawień Zasad. Potwierdzenie anulowano. Niczego nie zmieniono. Enter rozpoczyna nową próbę.");
        return 0;
    }
    /* Classify before a fresh read can cancel direction/confirmation. Never
     * defer a mutation, tab activation, return or confirmation Enter. */
    BOOL pure=mre_ui_read_only(action);
    if(action==NAV_BACK) {
        if(mre_ui.confirmation || mre_ui.direction) {mre_ui_disarm();mre_ui.direction=0;(void)ca_say(speech,L"Anulowano zamiar zmiany ustawienia Zasad gry.");return 0;}
        return NAV_BACK;
    }
    if(mre_ui.area==MRU_RETURN && action==NAV_ACTIVATE)return NAV_BACK;
    MrcDocument *doc=mre_ui.document;
    if(action==NAV_AREA_NEXT || action==NAV_AREA_PREV) {
        mre_ui_disarm();mre_ui.direction=0;
        unsigned previous_area=mre_ui.area;
        mre_ui.area=(mre_ui.area+(action==NAV_AREA_NEXT?1u:3u))%4u;
        if((!doc || !doc->loaded) && mre_ui_storage()) (void)mre_document(owner,mre_ui.document);
        doc=mre_ui.document;
        if((mre_ui.area==MRU_PANEL || (mre_ui.area==MRU_RULES && doc && doc->loaded && doc->count)) && !mre_ui_fresh(speech,FALSE,tick,generation)) {
            /* A refused auxiliary section stays reachable as an error item;
             * the next Tab can still reach Return. BUSY alone defers entry. */
            if(mre_ui.area!=MRU_PANEL || mre_read_failure==MRE_READ_BUSY)mre_ui.area=previous_area;
            if(mre_read_failure==MRE_READ_BUSY)mre_ui_read_wait(action,tick,generation);return 0;
        }
        if(!mre_ui_intent_current(tick,generation)) {mre_ui.area=previous_area;return 0;}
        mre_ui_speak(speech,TRUE);return 0;
    }
    if(mre_ui.area==MRU_PANEL) {
#ifdef EU5ACCESS_MAP_RULES_PRESET_ACTIVATION
        /* The dedicated OPEN admission already proves the full current
         * panel source and exact enabled binding. Do not consume its first
         * key in a duplicate generic panel read before that admission. */
        if(action==NAV_ACTIVATE && mrw_ui_open_selected()) {
            (void)mrw_ui_open(self,speech,tick,generation);return 0;
        }
#endif
        if(!mre_ui_fresh(speech,panel_enter,tick,generation)) {
            if(pure && mre_read_failure==MRE_READ_BUSY)mre_ui_read_wait(action,tick,generation);return 0;
        }
        unsigned count=mre_ui.panel->count,*p=&mre_ui.panel_position;
#ifdef EU5ACCESS_MAP_RULES_PANEL_ACTIVATION
        if(action==NAV_ACTIVATE && count) { (void)mrp_ui_action(self,speech,tick,generation);return 0; }
#endif
        if(count) {
            if(*p>=count)*p=count-1u;
            if(action==NAV_FIRST)*p=0u;else if(action==NAV_LAST)*p=count-1u;
            else if(action==NAV_PREVIOUS && *p)*p-=1u;else if(action==NAV_NEXT && *p+1u<count)*p+=1u;
        }
        mre_ui_disarm();mre_ui.direction=0;mre_ui_speak(speech,FALSE);return 0;
    }
    if(!doc || !doc->loaded) {mre_ui_speak(speech,FALSE);return 0;}
    if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
        mre_ui_disarm();mre_ui.direction=0;
        unsigned *p=mre_ui.area==MRU_TABS?&mre_ui.tab:&mre_ui.position[doc->root.page_index];
        unsigned previous_position=*p;
        unsigned count=mre_ui.area==MRU_TABS?3u:mre_ui.area==MRU_RULES?doc->count:0u;
        if(count) {
            if(action==NAV_FIRST)*p=0u;else if(action==NAV_LAST)*p=count-1u;
            else if(action==NAV_PREVIOUS && *p)*p-=1u;else if(action==NAV_NEXT && *p+1u<count)*p+=1u;
        }
        if(mre_ui.area==MRU_RULES && count && !mre_ui_fresh(speech,FALSE,tick,generation)) {
            *p=previous_position;
            if(mre_read_failure==MRE_READ_BUSY)mre_ui_read_wait(action,tick,generation);return 0;
        }
        if(!mre_ui_intent_current(tick,generation)) {*p=previous_position;return 0;}
        mre_ui_speak(speech,FALSE);return 0;
    }
    if(mre_ui.area==MRU_TABS) {
        if(action==NAV_ACTIVATE && mre_ui.tab!=doc->root.page_index)mre_ui_request(self,MRE_TAB,mre_ui.tab,NULL,speech);
        else mre_ui_speak(speech,FALSE);return 0;
    }
    if(mre_ui.area!=MRU_RULES || !doc->count)return 0;
    unsigned intended_direction=mre_ui.direction;
    if(!mre_ui_fresh(speech,!pure,tick,generation)) {
        if(pure && mre_read_failure==MRE_READ_BUSY)mre_ui_read_wait(action,tick,generation);return 0;
    }
    if(action==NAV_ACTIVATE && intended_direction && !mre_ui.direction) {
        (void)ca_say(speech,L"Zmieniła się bieżąca reguła lub jej wartość. Anulowano zamiar zmiany; wybierz kierunek ponownie. Niczego nie zmieniono.");return 0;
    }
    MrcItem *item=&doc->item[mre_ui.position[doc->root.page_index]];
    if(action==NAV_LEFT || action==NAV_RIGHT) {
        mre_ui_disarm();mre_ui.direction=action==NAV_LEFT?MRE_PREVIOUS:MRE_NEXT;
        (void)ca_say(speech,action==NAV_LEFT?L"Poprzednia wartość tej reguły. Enter rozpoczyna potwierdzenie.":
            L"Następna wartość tej reguły. Enter rozpoczyna potwierdzenie.");return 0;
    }
    if(action==NAV_ACTIVATE && mre_ui.direction) {
        if(item->choices.count<2) {(void)ca_say(speech,L"Ta reguła nie ma innych dostępnych wartości.");mre_ui_disarm();mre_ui.direction=0;return 0;}
        if(mre_ui.confirmation && (LONG)(GetTickCount()-mre_ui.confirm_deadline)<0 &&
           mre_item_equal(item,&mre_ui.armed_item)) {
            unsigned kind=mre_ui.direction;mre_ui_request(self,kind,0u,item,speech);return 0;
        }
        mre_ui_disarm();WCHAR text[1024]={0};
        (void)swprintf(text,1024,L"%ls. Aktualnie: %ls. Zmienić na %ls wartość? Naciśnij drugi Enter w ciągu 15 sekund. Escape anuluje.",
            item->name,item->value,mre_ui.direction==MRE_PREVIOUS?L"poprzednią":L"następną");
        if(ca_say(speech,text)) {mre_ui.armed_item=*item;mre_ui.confirmation=TRUE;mre_ui.confirm_deadline=GetTickCount()+15000u;}
        SecureZeroMemory(text,sizeof(text));return 0;
    }
    mre_ui_disarm();mre_ui.direction=0;
    if(action==NAV_ACTIVATE || action==NAV_TOGGLE) (void)ca_say(speech,item->details[0]?item->details:L"Ta reguła nie ma opisu.");
    else mre_ui_speak(speech,FALSE);return 0;
}
#endif

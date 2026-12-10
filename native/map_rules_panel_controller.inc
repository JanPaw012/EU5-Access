#ifndef EU5ACCESS_MAP_RULES_PANEL_CONTROLLER
#define EU5ACCESS_MAP_RULES_PANEL_CONTROLLER
/* Include after the rule UI's storage/speech/read helpers. Panel mutations
 * have their own immutable confirmation; navigation never changes the game.
 * The actor job owns a separate copy until the transport drains. */
typedef struct MrpUi {
    MrcPanel *armed;
    MrpBinding binding;
    unsigned kind,position;
    DWORD deadline;
    LONG generation;
    ULONG_PTR owner;
} MrpUi;
static MrpUi mrp_ui;
static void mrp_ui_disarm(void) {
    if(mrp_ui.armed)SecureZeroMemory(mrp_ui.armed,sizeof(*mrp_ui.armed));
    SecureZeroMemory(&mrp_ui.binding,sizeof(mrp_ui.binding));
    mrp_ui.kind=mrp_ui.position=0;mrp_ui.deadline=0;mrp_ui.generation=0;mrp_ui.owner=0;
}
static void mrp_ui_clear(void) {
    mrp_ui_disarm();if(mrp_ui.armed)HeapFree(GetProcessHeap(),0,mrp_ui.armed);
    SecureZeroMemory(&mrp_ui,sizeof(mrp_ui));
}
static unsigned mrp_ui_kind(unsigned kind) {
    return kind==MRC_IRONMAN?MRP_IRONMAN:kind==MRC_RESET?MRP_RESET:
        kind==MRC_SAVE?MRP_OPEN_PRESET_MANAGER:kind==MRC_DELETE?MRP_DELETE_PRESET:0u;
}
static BOOL mrp_ui_action(HMODULE self,Speech *speech,DWORD tick,LONG generation) {
    MrcPanel *panel=mre_ui.panel;MrcDocument *document=mre_ui.document;
    if(!panel || !panel->loaded || mre_ui.panel_position>=panel->count ||
       !document || !document->loaded || !mre_ui_intent_current(tick,generation)) {
        mre_ui_panel_refused(speech,L"Nie potwierdzono bieżących ustawień lub ważności klawisza. Potwierdzenie anulowano. Niczego nie zmieniono. Enter rozpoczyna nową próbę.");return TRUE;
    }
    const MrcPanelItem *item=&panel->item[mre_ui.panel_position];unsigned kind=mrp_ui_kind(item->kind);
    BOOL was_armed=mre_ui.confirmation;
    /* A rejected SECOND Enter is not permission for a replacement prompt or
     * a renewed15s lease. Every comparison remains as strict as before. */
    if(was_armed && ((LONG)(GetTickCount()-mrp_ui.deadline)>=0 ||
       mrp_ui.owner!=mre_ui.owner || mrp_ui.kind!=kind || mrp_ui.position!=mre_ui.panel_position ||
       mrp_ui.generation!=generation || !mrp_ui.armed || memcmp(mrp_ui.armed,panel,sizeof(*panel)))) {
        mre_ui_panel_refused(speech,(LONG)(GetTickCount()-mrp_ui.deadline)>=0?
            L"Minął czas potwierdzenia ustawienia Zasad. Niczego nie zmieniono. Enter rozpoczyna nowe potwierdzenie.":
            L"Zmieniła się bieżąca kontrolka lub stan ustawień Zasad. Potwierdzenie anulowano. Niczego nie zmieniono. Enter rozpoczyna nowe potwierdzenie.");return TRUE;
    }
#ifdef EU5ACCESS_MAP_RULES_PRESET_ACTIVATION
    if(kind==MRP_OPEN_PRESET_MANAGER) {mre_ui_disarm();(void)mrw_ui_open(self,speech,tick,generation);return TRUE;}
#endif
    if(kind==MRP_DELETE_PRESET) {
        mre_ui_disarm();
        (void)ca_say(speech,L"Usuwanie zestawów zasad nie jest jeszcze przygotowane. Zestaw nie został zmieniony.");return TRUE;
    }
    if(!kind) {
        mre_ui_disarm();
        if(item->kind==MRC_ACHIEVEMENTS)
            (void)ca_say(speech,L"Osiągnięcia. Stan wynika z bieżących zasad gry; ta pozycja nie ma przełącznika.");
        else mre_ui_speak(speech,FALSE);
        return TRUE;
    }
    MrpBinding binding={0};
    if(!mrp_binding(&document->root,kind,&binding) || !mre_ui_intent_current(tick,generation)) {
        mre_ui_disarm();(void)ca_say(speech,L"Nie potwierdzono bieżącej kontrolki ustawień Zasad gry. Akcja nie została wykonana.");return TRUE;
    }
    if(!binding.enabled) {
        mre_ui_disarm();(void)ca_say(speech,L"Ta kontrolka ustawień Zasad gry jest obecnie nieaktywna.");return TRUE;
    }
    if(was_armed && ((LONG)(GetTickCount()-mrp_ui.deadline)>=0 ||
       memcmp(&mrp_ui.binding,&binding,sizeof(binding)))) {
        mre_ui_panel_refused(speech,(LONG)(GetTickCount()-mrp_ui.deadline)>=0?
            L"Minął czas potwierdzenia ustawienia Zasad. Niczego nie zmieniono. Enter rozpoczyna nowe potwierdzenie.":
            L"Zmieniła się bieżąca kontrolka ustawień Zasad. Potwierdzenie anulowano. Niczego nie zmieniono. Enter rozpoczyna nowe potwierdzenie.");return TRUE;
    }
    BOOL confirmed=was_armed;
    if(kind!=MRP_OPEN_PRESET_MANAGER && !confirmed) {
        mre_ui_disarm();
        if(!mrp_ui.armed)mrp_ui.armed=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*mrp_ui.armed));
        if(!mrp_ui.armed) {
            mre_ui_panel_refused(speech,L"Nie przygotowano potwierdzenia ustawienia Zasad. Niczego nie zmieniono. Enter rozpoczyna nową próbę.");return TRUE;
        }
        WCHAR message[1024]={0};
        if(kind==MRP_IRONMAN)(void)swprintf(message,1024,L"%ls. Aktualnie: %ls. Zmienić stan trybu Ironman? Drugi Enter w ciągu 15 sekund potwierdza. Escape anuluje.",item->name,item->value);
        else if(kind==MRP_RESET)wcscpy(message,L"Przywrócić domyślne wartości wszystkich zasad gry? Drugi Enter w ciągu 15 sekund potwierdza. Escape anuluje.");
        else wcscpy(message,L"Usunąć wybrany zestaw zasad? Drugi Enter w ciągu 15 sekund potwierdza. Escape anuluje.");
        ULONG_PTR owner=mre_ui.owner;unsigned area=mre_ui.area,position=mre_ui.panel_position;
        *mrp_ui.armed=*panel;mrp_ui.binding=binding;mrp_ui.kind=kind;mrp_ui.position=position;
        mrp_ui.owner=owner;mrp_ui.generation=generation;
        /* Fresh admission follows read/binding/allocation immediately before
         * speech. This key only chooses a pinned UI confirmation. Its15s
         * starts BEFORE the RPC; the later second key still owes its own
         * complete fresh300ms proof and all existing native actor guards. */
        if(!mre_ui_intent_current(tick,generation) || area!=MRU_PANEL || !owner) {
            SecureZeroMemory(message,sizeof(message));
            mre_ui_panel_refused(speech,L"Nie potwierdzono ważności klawisza ustawień Zasad. Potwierdzenie anulowano. Niczego nie zmieniono. Enter rozpoczyna nową próbę.");return TRUE;
        }
        mrp_ui.deadline=GetTickCount()+15000u;DWORD deadline=mrp_ui.deadline;
        BOOL accepted=ca_say(speech,message);
        BOOL current=accepted && own_window_foreground() && !InterlockedCompareExchange(&navigation_paused,0,0) &&
            generation==InterlockedCompareExchange(&pause_generation,0,0) &&
            mre_ui.owner==owner && mre_ui.area==area && mre_ui.panel_position==position &&
            mre_ui.panel==panel && mre_ui.document==document && document->loaded && panel->loaded &&
            mrp_ui.owner==owner && mrp_ui.kind==kind && mrp_ui.position==position &&
            mrp_ui.generation==generation && mrp_ui.deadline==deadline &&
            (LONG)(GetTickCount()-deadline)<0 && mrp_ui.armed &&
            !memcmp(mrp_ui.armed,panel,sizeof(*panel)) && !memcmp(&mrp_ui.binding,&binding,sizeof(binding));
        if(current) {mre_ui.confirmation=TRUE;mre_ui.confirm_deadline=deadline;}
        else mre_ui_panel_refused(speech,accepted?
            L"Nie uzbrojono potwierdzenia: zmienił się bieżący stan lub minął jego czas. Niczego nie zmieniono. Enter rozpoczyna nową próbę.":
            L"NVDA nie przyjęła komunikatu potwierdzenia. Zamiar anulowano. Niczego nie zmieniono.");
        SecureZeroMemory(message,sizeof(message));return TRUE;
    }
    mre_ui_request(self,MRE_PANEL_BASE+kind,0u,NULL,speech);return TRUE;
}
static BOOL mrp_ui_after_ack(Speech *speech) {
    if(!mrp_job || !mrp_kind(mre_job.kind) || mre_ui.serial!=mrp_job->serial)return FALSE;
    mre_ui_disarm();mre_ui.area=MRU_PANEL;
    if(!mrp_job->ack_panel_ready || !mre_ui_panel_storage()) {
        if(mre_ui.panel)SecureZeroMemory(mre_ui.panel,sizeof(*mre_ui.panel));
        (void)ca_say(speech,L"Wynik akcji został potwierdzony. Nie udało się odczytać bieżącego panelu; Tab ponawia odczyt.");return TRUE;
    }
    *mre_ui.panel=mrp_job->ack_panel;
    mre_ui_speak_extra(speech,TRUE,mrp_job->kind==MRP_RESET?
        (mrp_job->unchanged?L"Zasady mają już domyślne wartości. ":L"Potwierdzono domyślne wartości zasad gry. "):
        L"Potwierdzono zmianę ustawienia. ");return TRUE;
}
#endif

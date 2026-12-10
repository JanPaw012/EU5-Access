#ifndef EU5ACCESS_MAP_RULES_PRESET_CONTROLLER
#define EU5ACCESS_MAP_RULES_PRESET_CONTROLLER
/* Separate owned modal lifetime and read-only catalog. Ordinary Rules
 * state/surface is never accepted under this window. Only its existing
 * OPEN/CLOSE actors are executable; local navigation never selects a preset. */
#include "map_rules_preset_navigation.inc"
#include "map_rules_preset_admission.h"
#include "lobby_read_diagnostic.h"
#ifdef EU5ACCESS_MAP_RULES_PRESET_SOURCE
#include "map_rules_preset_read.inc"
#else
/* The isolated controller fixture supplies only this read boundary. The
 * separate reader fixture exercises real source/RPM/RDS and catalog bytes. */
static BOOL mrw_navigation_read(ULONG_PTR owner,const MrwSource *expected,
    const MrwNavigation *before,int action,MrwSource *out,MrwNavigation *after,MrwReadDisplay *display);
#endif
typedef struct MrwOpenRead {
    MrwSource anchor;
    MrcRoot root;
    ULONG_PTR owner;
    DWORD tick;
    LONG generation;
    unsigned position;
    BOOL waiting,source_ready;
} MrwOpenRead;
typedef struct MrwUi {
    MrwSource *current,*scratch,*read_pin;
    MrwOpenRead *opening;
    MrwNavigation navigation,read_navigation;
    MrwReadDisplay display;
    ULONG_PTR owner,serial,read_owner;
    DWORD deadline,poll,read_tick;
    LONG generation,read_generation;
    int read_action;
    unsigned kind;
    BOOL open,pending,awaiting,cancelled,notice,read_notice;
} MrwUi;
static MrwUi mrw_ui;
static BOOL mrw_ui_environment(void) {
    return own_window_foreground() && !InterlockedCompareExchange(&navigation_paused,0,0);
}
static void mrw_ui_open_read_clear(void) {
    if(mrw_ui.opening)SecureZeroMemory(mrw_ui.opening,sizeof(*mrw_ui.opening));
}
/* A saved physical key can finish ONLY its pure admission. It owns no
 * native job yet. Changes to local focus/model or any queued key cancel it;
 * the newer key stays in the ordinary Rules queue. */
static BOOL mrw_ui_open_read_current(void *opaque) {
    MrwOpenRead *o=(MrwOpenRead *)opaque;
    return o && o==mrw_ui.opening && o->waiting && !mrw_ui.pending &&
        !mrw_ui.awaiting && !mrw_ui.open && !mrw_ui.owner &&
        !mre_ui.pending && !mre_ui.awaiting && !mre_ui.confirmation && !mre_ui.direction &&
        o->owner && o->owner==mre_ui.owner && mre_ui.area==MRU_PANEL &&
        mre_ui.panel_position==o->position && mre_ui.panel && mre_ui.panel->loaded &&
        o->position<mre_ui.panel->count && mre_ui.panel->item[o->position].kind==MRC_SAVE &&
        mre_ui.document && mre_ui.document->loaded &&
        !memcmp(&mre_ui.document->root,&o->root,sizeof(o->root)) &&
        !memcmp(&mgr_job.document,&o->anchor.map,sizeof(o->anchor.map)) &&
        last_input_tick==o->tick && mre_ui_intent_current(o->tick,o->generation) && !input_pending();
}
/* This is an unfinished pure source/display proof, never a retained request.
 * The complete source is immutable until the proof finishes; a new physical
 * key replaces this intent. No deadline, input lease or native job is renewed. */
static void mrw_ui_read_clear(void) {
    mrw_ui.read_action=0;mrw_ui.read_owner=0;mrw_ui.read_tick=0;mrw_ui.read_generation=0;
    ZeroMemory(&mrw_ui.read_navigation,sizeof(mrw_ui.read_navigation));
    if(mrw_ui.read_pin)SecureZeroMemory(mrw_ui.read_pin,sizeof(*mrw_ui.read_pin));
}
static BOOL mrw_ui_read_pin_current(ULONG_PTR owner) {
    return mrw_ui.read_action && !mrw_ui.pending && !mrw_ui.awaiting &&
        owner && owner==mrw_ui.owner && owner==mrw_ui.read_owner &&
        mrw_ui.current && mrw_ui.read_pin && mrw_ui.current->loaded &&
        !memcmp(mrw_ui.current,mrw_ui.read_pin,sizeof(*mrw_ui.current)) &&
        !memcmp(&mrw_ui.navigation,&mrw_ui.read_navigation,sizeof(mrw_ui.navigation)) &&
        mre_ui_intent_current(mrw_ui.read_tick,mrw_ui.read_generation);
}
static BOOL mrw_ui_read_waiting(void) {
    return mrw_ui_open_read_current(mrw_ui.opening) || mrw_ui_read_pin_current(mrw_ui.owner);
}
static BOOL mrw_ui_read_wait(int action,DWORD tick,LONG generation) {
    if(!action || mrw_ui.pending || mrw_ui.awaiting || !mrw_ui.owner ||
       !mrw_ui.current || !mrw_ui.current->loaded || !mre_ui_intent_current(tick,generation))return FALSE;
    if(!mrw_ui.read_pin)mrw_ui.read_pin=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*mrw_ui.read_pin));
    if(!mrw_ui.read_pin)return FALSE;
    *mrw_ui.read_pin=*mrw_ui.current;mrw_ui.read_navigation=mrw_ui.navigation;
    mrw_ui.read_owner=mrw_ui.owner;mrw_ui.read_tick=tick;mrw_ui.read_generation=generation;
    mrw_ui.read_action=action;return TRUE;
}
static void mrw_ui_invalidate(void) {
    mrw_ui_open_read_clear();mrw_ui_read_clear();
    if(mrw_ui.pending || mrw_ui.awaiting)mrw_ui.cancelled=TRUE;
    SecureZeroMemory(&mrw_ui.display,sizeof(mrw_ui.display));
    mrw_ui.notice=FALSE;
}
static void mrw_ui_clear(void) {
    mrw_ui_invalidate();if(mrw_ui.pending || mrw_ui.awaiting || mrw_ui.open)return;
    if(mrw_ui.current){SecureZeroMemory(mrw_ui.current,sizeof(*mrw_ui.current));HeapFree(GetProcessHeap(),0,mrw_ui.current);}
    if(mrw_ui.scratch){SecureZeroMemory(mrw_ui.scratch,sizeof(*mrw_ui.scratch));HeapFree(GetProcessHeap(),0,mrw_ui.scratch);}
    if(mrw_ui.read_pin){SecureZeroMemory(mrw_ui.read_pin,sizeof(*mrw_ui.read_pin));HeapFree(GetProcessHeap(),0,mrw_ui.read_pin);}
    if(mrw_ui.opening){SecureZeroMemory(mrw_ui.opening,sizeof(*mrw_ui.opening));HeapFree(GetProcessHeap(),0,mrw_ui.opening);}
    ZeroMemory(&mrw_ui,sizeof(mrw_ui));
}
static BOOL mrw_ui_storage(void) {
    if(!mrw_ui.current)mrw_ui.current=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*mrw_ui.current));
    if(!mrw_ui.scratch)mrw_ui.scratch=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*mrw_ui.scratch));
    return mrw_ui.current && mrw_ui.scratch;
}
static const WCHAR *mrw_ui_failure(int code) {
    return code==ACT_DISABLED?L"Kontrolka zestawów jest nieaktywna.":
        code==ACT_OCCLUDED?L"Kontrolka zestawów jest zasłonięta.":
        code==ACT_FAULT?L"Błąd wywołania. Aktywacja wyłączona do następnego startu gry.":
        L"Nie potwierdzono możliwości wykonania akcji zestawów zasad. Akcji nie ponawiam automatycznie.";
}
static BOOL mrw_ui_request(HMODULE self,unsigned kind,Speech *speech,DWORD tick,LONG generation) {
    ldy_begin(kind==MRW_OPEN?2u:3u,tick,generation,mrw_ui.owner);
    mrw_ui_read_clear();SecureZeroMemory(&mrw_ui.display,sizeof(mrw_ui.display));
    ULONG_PTR serial=0;gate_input(FALSE);
    /* Completing the read is not a fresh physical key. In particular, do
     * not let the request's existing last_input_tick admission use another
     * key or a fresh generation after the saved proof was cancelled. */
    if(!mre_ui_intent_current(tick,generation) || last_input_tick!=tick ||
       !request_mrw_action(self,mrw_ui.owner,mrw_ui.current,kind,&serial)) {
        ldy_log(1u,serial,0u,!!mgr_view_busy,0u,0u,generation);
        (void)ca_say(speech,mrw_ui_failure(0));return FALSE;
    }
    mrw_ui.kind=kind;mrw_ui.serial=serial;mrw_ui.pending=TRUE;mrw_ui.awaiting=FALSE;
    mrw_ui.cancelled=!serial || !mrw_ui_environment() ||
        generation!=InterlockedCompareExchange(&pause_generation,0,0);
    mrw_ui.generation=generation;
    mrw_ui.notice=FALSE;return TRUE;
}
static BOOL mrw_ui_open_read_step(HMODULE self,Speech *speech) {
    MrwOpenRead *o=mrw_ui.opening;
    if(!o || !o->waiting)return FALSE;
    if(!mrw_ui_open_read_current(o)) {
        ldy_log(6u,0,0,!!mgr_view_busy,0,0,o->generation);
        BOOL newer=input_pending();LONG generation=o->generation;
        mrw_ui_open_read_clear();
        if(!newer && mrw_ui_environment() && generation==InterlockedCompareExchange(&pause_generation,0,0))
            (void)ca_say(speech,L"Nie potwierdzono gotowości otwarcia Zestawów w czasie ważności klawisza. Okna nie otwarto.");
        return FALSE; /* A newer key belongs to the parent Rules controller. */
    }
    if(!o->source_ready) {
        mgr_view_busy=FALSE;
        BOOL read=mrw_read(o->owner,&o->anchor.map,NULL,mrw_ui.current);
        BOOL busy=!read && mgr_view_busy;
        if(busy && mrw_ui_open_read_current(o))return TRUE;
        if(!read || mrw_ui.current->layout.shown ||
           !mre_root_current(&o->root,&mrw_ui.current->root) || !mrw_ui_open_read_current(o)) {
            ldy_log(7u,0,!!read,!!busy,0,0,o->generation);
            mrw_ui_open_read_clear();
            if(!input_pending() && mrw_ui_environment())(void)ca_say(speech,mrw_ui_failure(0));
            return !input_pending();
        }
        o->source_ready=TRUE;
    }
    ULONG_PTR serial=0;
    unsigned result=request_mrw_admission(self,o->owner,mrw_ui.current,MRW_OPEN,&serial,
                                          mrw_ui_open_read_current,o);
    if(result==MRW_ADMIT_BUSY && mrw_ui_open_read_current(o))return TRUE;
    ULONG_PTR owner=o->owner;LONG generation=o->generation;
    mrw_ui_open_read_clear();
    if(result!=MRW_ADMIT_POSTED) {
        if(!input_pending() && mrw_ui_environment())(void)ca_say(speech,mrw_ui_failure(0));
        return !input_pending();
    }
    mrw_ui.owner=owner;mrw_ui.kind=MRW_OPEN;mrw_ui.serial=serial;
    mrw_ui.pending=TRUE;mrw_ui.awaiting=FALSE;mrw_ui.generation=generation;
    mrw_ui.cancelled=!serial || !mrw_ui_environment() ||
        generation!=InterlockedCompareExchange(&pause_generation,0,0);
    mrw_ui.notice=mrw_ui.read_notice=FALSE;
    ZeroMemory(&mrw_ui.navigation,sizeof(mrw_ui.navigation));gate_input(FALSE);return TRUE;
}
/* This selects a LOCAL route, not a game action. A saved panel row never
 * replaces mrw_read, root identity, binding, enabled or surface checks. */
static BOOL mrw_ui_open_selected(void) {
    return mre_ui.area==MRU_PANEL && !mre_ui.confirmation && !mre_ui.direction &&
        mre_ui.document && mre_ui.document->loaded && mre_ui.panel && mre_ui.panel->loaded &&
        mre_ui.panel_position<mre_ui.panel->count &&
        mre_ui.panel->item[mre_ui.panel_position].kind==MRC_SAVE;
}
/* Used by the outer BUSY observer without self/native calls. The next
 * ordinary mrw_ui_step completes the same pure admission, within300ms. */
static BOOL mrw_ui_open_prepare(Speech *speech,DWORD tick,LONG generation) {
    ldy_begin(2u,tick,generation,mre_ui.owner);
    if(mrw_ui.pending || mrw_ui.awaiting || mrw_ui.open || mrw_ui.owner)return FALSE;
    mrw_ui_open_read_clear();
    if(!mrw_ui_storage() || !mrw_ui_open_selected() ||
       !mre_ui_intent_current(tick,generation)) {
        (void)ca_say(speech,mrw_ui_failure(0));return FALSE;
    }
    if(!mrw_ui.opening)mrw_ui.opening=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*mrw_ui.opening));
    if(!mrw_ui.opening){(void)ca_say(speech,mrw_ui_failure(0));return FALSE;}
    mre_ui_disarm();mrw_ui_read_clear();
    MrwOpenRead *o=mrw_ui.opening;o->anchor.map=mgr_job.document;o->root=mre_ui.document->root;
    o->owner=mre_ui.owner;o->tick=tick;o->generation=generation;o->position=mre_ui.panel_position;o->waiting=TRUE;
    return TRUE;
}
static BOOL mrw_ui_open(HMODULE self,Speech *speech,DWORD tick,LONG generation) {
    if(!mrw_ui_open_prepare(speech,tick,generation))return FALSE;
    return mrw_ui_open_read_step(self,speech);
}
static BOOL mrw_ui_result(int *result,Speech *speech) {
    if(!mrw_ui.pending || !result || !*result)return FALSE;
    ldy_log(4u,mrw_ui.serial,(unsigned)*result,0,0,0,InterlockedCompareExchange(&pause_generation,0,0));
    int code=*result;*result=0;mrw_ui.pending=FALSE;
    if(code==ACT_MENU_DISPATCHED && !mrw_ui.cancelled && mrw_ui_environment() &&
       mrw_ui.generation==InterlockedCompareExchange(&pause_generation,0,0)) {
        mrw_ui.awaiting=TRUE;mrw_ui.deadline=GetTickCount()+8000u;mrw_ui.poll=0;
    } else {
        mrw_ui.awaiting=FALSE;
        /* A late or cancelled dispatch can still have opened the real window.
         * Keep only ownership until a fresh source classifies it. */
        if(mrw_ui_environment())(void)ca_say(speech,mrw_ui_failure(code));
    }
    return TRUE;
}
static BOOL mrw_ui_read(int action,DWORD tick,LONG generation) {
    MrwNavigation next={0};mgr_view_busy=FALSE;
    SecureZeroMemory(&mrw_ui.display,sizeof(mrw_ui.display));
    if(!mre_ui_intent_current(tick,generation) || !mrw_ui_storage() ||
       !mrw_navigation_read(mrw_ui.owner,mrw_ui.current,&mrw_ui.navigation,action,
            mrw_ui.scratch,&next,&mrw_ui.display) || !mre_ui_intent_current(tick,generation)) {
        SecureZeroMemory(&mrw_ui.display,sizeof(mrw_ui.display));return FALSE;
    }
    *mrw_ui.current=*mrw_ui.scratch;mrw_ui.navigation=next;return TRUE;
}
static void mrw_ui_speak(Speech *speech,BOOL opened,BOOL explain,LONG generation) {
    WCHAR message[1024]={0},item[640]={0};
    BOOL first=!mrw_ui.read_notice;
    ULONG_PTR owner=mrw_ui.owner;
    __try {
        if(!mrwn_format(&mrw_ui.navigation,&mrw_ui.display,item,640u))return;
        int written=swprintf(message,1024,L"%ls%ls%ls",opened?L"Otworzono okno. ":L"",item,
            first?L" Wybór i zastosowanie zestawu, edycja, zapis oraz usuwanie nie są jeszcze dostępne. Tab i Shift Tab zmieniają obszar. Strzałki, Home i End przeglądają lokalnie. Escape wraca o jeden poziom; Enter zamyka tylko na pozycji Powrót.":
            explain?L" To pozycja tylko do odczytu. Wybór i zmiana zestawu nie są jeszcze dostępne.":L"");
        if(written>0 && written<1024 && mrw_ui_environment() && owner==mrw_ui.owner &&
           generation==InterlockedCompareExchange(&pause_generation,0,0) &&
           ca_say(speech,message) && mrw_ui_environment() && owner==mrw_ui.owner &&
           generation==InterlockedCompareExchange(&pause_generation,0,0))mrw_ui.read_notice=TRUE;
    } __finally {
        SecureZeroMemory(item,sizeof(item));SecureZeroMemory(message,sizeof(message));
        SecureZeroMemory(&mrw_ui.display,sizeof(mrw_ui.display));
    }
}
static void mrw_ui_returned(Speech *speech) {
    mrw_ui.open=mrw_ui.awaiting=FALSE;mrw_ui.owner=0;
    mre_ui_disarm();mre_ui.area=MRU_PANEL;mre_ui.direction=0;
    BOOL document=mre_ui_storage() && mre_document(mre_ui.owner,mre_ui.document);
    if(document && mre_ui_panel_storage())
        (void)mre_panel_read(mre_ui.owner,&mre_ui.document->root,NULL,mre_ui.panel);
    mrw_ui_clear();gate_input(FALSE);
    if(mrw_ui_environment())(void)ca_say(speech,L"Zestawy zasad zamknięte. Wrócono do ustawień panelu Zasad gry.");
}
static void mrw_ui_unconfirmed(Speech *speech,LONG generation) {
    if(!mrw_ui.notice && mrw_ui_environment() &&
       generation==InterlockedCompareExchange(&pause_generation,0,0)) {
        mrw_ui.notice=TRUE;(void)ca_say(speech,L"Nie potwierdzono bieżącego okna zestawów zasad. Nie wykonano akcji. W razie potrzeby wstrzymaj nawigację przez Control Shift F12 i zamknij okno klawiszem Escape gry.");
    }
}
static BOOL mrw_ui_step(ULONG_PTR owner,HMODULE self,Speech *speech) {
    if(mrw_ui.opening && mrw_ui.opening->waiting) {
        if(owner!=mrw_ui.opening->owner){mrw_ui_open_read_clear();return FALSE;}
        return mrw_ui_open_read_step(self,speech);
    }
    if(!mrw_ui.owner)return FALSE;
    if(owner!=mrw_ui.owner || !mrw_ui_environment()) {mrw_ui_invalidate();gate_input(FALSE);return TRUE;}
    if(mrw_ui.pending){mrw_ui_read_clear();gate_input(FALSE);return TRUE;}
    if(mrw_ui.awaiting)mrw_ui_read_clear();
    if(mrw_ui.awaiting && mrw_ui.cancelled) {
        /* Transport is drained, but a cancelled operation has no permission
         * for a late ACK or success speech. A new key owes a fresh read. */
        mrw_ui.awaiting=FALSE;gate_input(FALSE);return TRUE;
    }
    if(mrw_ui.awaiting) {
        gate_input(FALSE);
        if((LONG)(GetTickCount()-mrw_ui.deadline)>=0) {
            mrw_ui.awaiting=FALSE;mrw_ui.cancelled=TRUE;
            (void)ca_say(speech,L"Nie potwierdzono wyniku akcji zestawów zasad w limicie czasu. Akcji nie ponawiam automatycznie.");return TRUE;
        }
        if((LONG)(GetTickCount()-mrw_ui.poll)<0)return TRUE;mrw_ui.poll=GetTickCount()+150u;
        if(!mrw_ack(mrw_ui.serial,mrw_ui.scratch))return TRUE;
        if((LONG)(GetTickCount()-mrw_ui.deadline)>=0 || !mrw_ui_environment() ||
           mrw_ui.generation!=InterlockedCompareExchange(&pause_generation,0,0)) {
            mrw_ui.awaiting=FALSE;mrw_ui.cancelled=TRUE;
            if(mrw_ui_environment())(void)ca_say(speech,L"Nie potwierdzono wyniku akcji zestawów zasad przed upływem terminu. Akcji nie ponawiam automatycznie.");
            return TRUE;
        }
        ldy_log(5u,mrw_ui.serial,!!mrw_ui.scratch->layout.shown,0,1,1,mrw_ui.generation);
        *mrw_ui.current=*mrw_ui.scratch;mrw_ui.awaiting=FALSE;
        if(!mrw_ui.current->layout.shown){mrw_ui_returned(speech);return TRUE;}
        mrw_ui.open=TRUE;mrw_ui.notice=FALSE;
        if(!mrw_ui.cancelled) {
            if(mrw_ui_read(0,GetTickCount(),mrw_ui.generation)) {
                if(!mrw_ui.current->layout.shown){mrw_ui_returned(speech);return TRUE;}
                mrw_ui_speak(speech,TRUE,FALSE,mrw_ui.generation);
            } else if(mrw_ui_environment() &&
                      mrw_ui.generation==InterlockedCompareExchange(&pause_generation,0,0))
                (void)ca_say(speech,L"Otworzono okno Zestawów. Nie potwierdzono jego bieżącego odczytu. Escape wraca o jeden poziom; niczego nie wybrano ani nie zapisano.");
        }
        gate_input(FALSE);return TRUE;
    }
    /* Preserve the original input lease while finishing a BUSY read.
     * The waiter itself does not refresh gate_input_mode. */
    if(!mrw_ui.read_action)gate_input_mode(TRUE,INPUT_MODE_RULES);
    int action=take_input();DWORD tick=last_input_tick;
    LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    if(action)mrw_ui_read_clear();
    else if(mrw_ui.read_action) {
        if(!mrw_ui_read_pin_current(owner)) {
            LONG original_generation=mrw_ui.read_generation;
            mrw_ui_read_clear();SecureZeroMemory(&mrw_ui.display,sizeof(mrw_ui.display));
            gate_input(FALSE);mrw_ui_unconfirmed(speech,original_generation);return TRUE;
        }
        action=mrw_ui.read_action;tick=mrw_ui.read_tick;generation=mrw_ui.read_generation;
        mrw_ui_read_clear();
    } else return TRUE;
    if(!mrw_ui_read(action,tick,generation)) {
        /* Capture the exact pure-read reason BEFORE the separate parent
         * classification can reset its thread-local BUSY witness. A hard
         * source failure, an expired key or a refused request is not waitable. */
        BOOL busy=mgr_view_busy;
        if(busy && mrw_ui_read_wait(action,tick,generation))return TRUE;
        mrw_ui_read_clear();gate_input(FALSE);
        if(mre_ui_intent_current(tick,generation) && mrw_ui.current &&
           mrw_parent_closed(owner,mrw_ui.current) && mre_ui_intent_current(tick,generation)) {
            mrw_ui.open=mrw_ui.awaiting=FALSE;mrw_ui.owner=0;mrw_ui_clear();
            return 2; /* Fresh ordinary parent-closed classification, not ACK. */
        }
        mrw_ui_unconfirmed(speech,generation);return TRUE;
    }
    if(!mrw_ui.current->layout.shown){mrw_ui_returned(speech);return TRUE;}
    mrw_ui.open=TRUE;mrw_ui.notice=FALSE;
    if(action==NAV_BACK || (action==NAV_ACTIVATE && mrw_ui.navigation.area==MRWN_RETURN))
        (void)mrw_ui_request(self,MRW_CLOSE,speech,tick,generation);
    else mrw_ui_speak(speech,FALSE,action==NAV_ACTIVATE || action==NAV_TOGGLE,generation);
    return TRUE;
}
#endif

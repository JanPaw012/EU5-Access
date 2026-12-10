#ifndef EU5ACCESS_MAP_RULES_CONTROLLER
#define EU5ACCESS_MAP_RULES_CONTROLLER
#include "lobby_read_diagnostic.h"
#include "map_rules_return_admission.h"
/* Minimalny panel wejścia/powrotu. Backend zachowuje tożsamość lobby,
 * kraju i okna pod niezerowym serialem. Nie odczytujemy ani nie zmieniamy
 * zasad; tylko jawne otwarcie i świeżo potwierdzony Powrót.
 *
 * Wymagane usługi otoczenia: request_mgr_action, mgr_result_state,
 * mgr_current_state, własny input, Speech oraz navigation_paused.
 * State backendu: 0=niepotwierdzony, 1=zamknięte, 2=otwarte.
 * Backend odpowiada za pełny native event na HWND i świeży MapDocument
 * przy close(NULL). Dispatched nigdy nie jest potwierdzeniem otwarcia.
 */
#define MGR_UI_ACK_MS 8000u
#ifdef EU5ACCESS_RULES_FULL_UI
#include "map_rules_edit_controller.inc"
#endif
typedef struct MgrUi {
    ULONG_PTR serial;
    DWORD deadline;
    unsigned result_state;
    DWORD busy_poll_tick;
    LONG busy_poll_generation;
    ULONG_PTR busy_poll_serial;
    BOOL busy_poll_series;
    BOOL close_waiting;
    DWORD close_tick;
    LONG close_generation;
    ULONG_PTR close_owner;
    unsigned close_area,close_tab,close_position[3],close_panel_position;
    /* announced latches an ATTEMPT, not NVDA acceptance. Background polling
     * must never repeatedly cancel/restart speech after a delivery error. */
    BOOL pending,awaiting,open,notice,cancelled,closing,announced,dispatched,returned;
} MgrUi;
#ifdef EU5ACCESS_RULES_FULL_UI
static BOOL mgr_ui_close_current(void *);
#endif

static BOOL mgr_ui_owned(const MgrUi *ui) {
    return ui && (ui->serial || ui->pending || ui->awaiting || ui->open || ui->dispatched);
}
static BOOL mgr_ui_environment(void) {
    ldy_read.focus_known=1;ldy_read.focus=!!own_window_foreground();ldy_read.paused_known=0;ldy_read.paused=0;
    if(!ldy_read.focus)return FALSE;
    ldy_read.paused_known=1;ldy_read.paused=!!InterlockedCompareExchange(&navigation_paused,0,0);
    return !ldy_read.paused;
}
static void mgr_ui_read_poll_end(MgrUi *ui) {
    if(!ui)return;
    ui->busy_poll_series=FALSE;ui->busy_poll_tick=0;
    ui->busy_poll_generation=0;ui->busy_poll_serial=0;
}
/* Scheduling only. A continuous known frame-BUSY series gets at most its
 * original300ms of shorter sleeps. Expiry stays latched until READY/loss or
 * another owner lifetime ends the series; this never renews the input gate,
 * a queued key, a confirmation or an action deadline. */
static inline BOOL mgr_ui_read_polling(const MgrUi *ui) {
#ifdef EU5ACCESS_RULES_FULL_UI
    if(ui && ui->close_waiting)return mgr_ui_close_current((void *)ui);
    return ui && ui->busy_poll_series && ui->open && ui->announced &&
        ui->serial && ui->busy_poll_serial==ui->serial &&
        !ui->pending && !ui->awaiting && !ui->closing &&
        !mre_ui.pending && !mre_ui.awaiting && mgr_ui_environment() &&
        ui->busy_poll_generation==InterlockedCompareExchange(&pause_generation,0,0) &&
        GetTickCount()-ui->busy_poll_tick<300u;
#else
    (void)ui;return FALSE;
#endif
}
static void mgr_ui_invalidate(MgrUi *ui) {
    if(!ui)return;
    mgr_ui_read_poll_end(ui);
    ui->close_waiting=FALSE;
#ifdef EU5ACCESS_RULES_FULL_UI
    mre_ui_invalidate();
#endif
    if(mgr_ui_owned(ui))ui->cancelled=TRUE;
    ui->announced=FALSE;
    /* Nie zwalniać serialu/pending/deadline po pauzie lub utracie fokusu. */
    gate_input(FALSE);
}
static void mgr_ui_clear(MgrUi *ui) {
    if(!ui)return;
    if(mgr_ui_owned(ui)) {mgr_ui_invalidate(ui);return;}
#ifdef EU5ACCESS_RULES_FULL_UI
    mre_ui_clear();
#endif
    BOOL returned=ui->returned;SecureZeroMemory(ui,sizeof(*ui));ui->returned=returned;
}
static void mgr_ui_notice(MgrUi *ui,Speech *speech,const WCHAR *text) {
    if(!ui->notice && mgr_ui_environment()) {
        ui->notice=TRUE;(void)ca_say(speech,text);
    }
}
static const WCHAR *mgr_ui_failure(int code) {
    return code==ACT_EXPIRED?L"Nie wykonano akcji Zasad gry. Zmienił się fokus lub stan lobby.":
        code==ACT_OCCLUDED?L"Kontrolka Zasad gry jest zasłonięta.":
        code==ACT_DISABLED?L"Kontrolka Zasad gry jest nieaktywna.":
        code==ACT_FAULT?L"Błąd wywołania. Aktywacja wyłączona do następnego startu gry.":
        L"Nie potwierdzono tożsamości i aktywności kontrolki Zasad gry.";
}
#ifdef EU5ACCESS_RULES_FULL_UI
static BOOL mgr_ui_close_current(void *opaque) {
    const MgrUi *ui=opaque;
    return ui && ui->close_waiting && ui->serial && ui->serial==ui->close_owner &&
        ui->open && ui->announced && !ui->pending && !ui->awaiting && !ui->closing &&
        mre_ui.owner==ui->close_owner && !mre_ui.pending && !mre_ui.awaiting &&
        !mre_ui.confirmation && !mre_ui.direction &&
        mre_ui.area==ui->close_area && mre_ui.tab==ui->close_tab &&
        mre_ui.panel_position==ui->close_panel_position &&
        !memcmp(mre_ui.position,ui->close_position,sizeof(ui->close_position)) &&
        last_input_tick==ui->close_tick && !input_pending() &&
        GetTickCount()-ui->close_tick<MGR_RETURN_READ_MS &&
        ui->close_generation==InterlockedCompareExchange(&pause_generation,0,0) &&
        mgr_ui_environment();
}
static BOOL mgr_ui_close_begin(MgrUi *ui) {
    ui->close_tick=last_input_tick;
    ui->close_generation=InterlockedCompareExchange(&pause_generation,0,0);
    ui->close_owner=ui->serial;ui->close_area=mre_ui.area;ui->close_tab=mre_ui.tab;
    memcpy(ui->close_position,mre_ui.position,sizeof(ui->close_position));
    ui->close_panel_position=mre_ui.panel_position;ui->close_waiting=TRUE;
    ldy_begin(1u,ui->close_tick,ui->close_generation,ui->close_owner);
    if(mgr_ui_close_current(ui))return TRUE;
    ui->close_waiting=FALSE;return FALSE;
}
static BOOL mgr_ui_close_step(MgrUi *ui,HMODULE self,Speech *speech) {
    if(!ui->close_waiting)return FALSE;
    if(!mgr_ui_close_current(ui)) {
        ui->close_waiting=FALSE;
        ldy_log(6u,0,0u,!!mgr_view_busy,0u,0u,InterlockedCompareExchange(&pause_generation,0,0));
        if(last_input_tick==ui->close_tick && !input_pending() && mgr_ui_environment() &&
           ui->close_generation==InterlockedCompareExchange(&pause_generation,0,0) &&
           GetTickCount()-ui->close_tick>=MGR_RETURN_READ_MS) {
            ui->notice=FALSE;
            mgr_ui_notice(ui,speech,L"Nie potwierdzono możliwości powrotu z Zasad gry w czasie przygotowania. Akcja nie została wykonana.");
        }
        return FALSE; /* A queued new key still belongs to normal navigation. */
    }
    ULONG_PTR serial=0;
    unsigned admitted=request_mgr_close_admission(self,ui->close_owner,ui->close_tick,
        &serial,mgr_ui_close_current,ui);
    if(admitted==MGR_ADMIT_BUSY && mgr_ui_close_current(ui))return TRUE;
    ui->close_waiting=FALSE;
    ldy_log(admitted==MGR_ADMIT_POSTED?3u:2u,serial,0u,!!mgr_view_busy,0u,0u,
        InterlockedCompareExchange(&pause_generation,0,0));
    if(admitted!=MGR_ADMIT_POSTED) {
        ui->notice=FALSE;
        mgr_ui_notice(ui,speech,L"Nie potwierdzono możliwości powrotu z Zasad gry. Akcja nie została wykonana.");
        return TRUE;
    }
    ui->serial=serial;ui->pending=TRUE;ui->awaiting=FALSE;ui->open=FALSE;
    ui->closing=TRUE;ui->cancelled=!serial;ui->notice=FALSE;ui->announced=FALSE;ui->dispatched=FALSE;
    ui->deadline=0;ui->result_state=0;mgr_ui_read_poll_end(ui);gate_input(FALSE);return TRUE;
}
#endif
static BOOL mgr_ui_open(MgrUi *ui,HMODULE self,const MapDocument *doc,Speech *speech) {
    ULONG_PTR serial=0;
    if(!ui || !doc || mgr_ui_owned(ui) || !mgr_ui_environment())return FALSE;
    if(!request_mgr_action(self,doc,FALSE,&serial)) {
        ui->notice=FALSE;mgr_ui_notice(ui,speech,mgr_ui_failure(0));gate_input(FALSE);return FALSE;
    }
    SecureZeroMemory(ui,sizeof(*ui));ui->serial=serial;ui->pending=TRUE;
    /* Naruszenie kontraktu serialu nie pozwala powtórzyć zaakceptowanej akcji.
     * Nadal odbieramy jej wynik, bez potwierdzania stanu lub automatycznej akcji. */
    if(!serial)ui->cancelled=TRUE;
    gate_input(FALSE);return TRUE;
}
static void mgr_ui_result(MgrUi *ui,int *result,Speech *speech) {
    if(!ui || !result || !ui->pending || !*result)return;
    mgr_ui_read_poll_end(ui);
    int code=*result;*result=0;ui->pending=FALSE;ui->announced=FALSE;
    ui->result_state=ui->serial?mgr_result_state(ui->serial):0u;
    if(code==ACT_MENU_DISPATCHED)ui->dispatched=TRUE;
    if(!mgr_ui_environment())mgr_ui_invalidate(ui);
    if(code==ACT_MENU_DISPATCHED && !ui->cancelled && ui->serial) {
        ui->awaiting=TRUE;ui->deadline=GetTickCount()+MGR_UI_ACK_MS;return;
    }
    ui->awaiting=FALSE;ui->cancelled=TRUE;ui->open=FALSE;
    if(code!=ACT_MENU_DISPATCHED)mgr_ui_notice(ui,speech,mgr_ui_failure(code));
}
static void mgr_ui_closed(MgrUi *ui,Speech *speech) {
    /* Wywoływane tylko po świeżym state1; nie samym dispatch ani Hide. */
    BOOL returned=ui->closing || ui->dispatched || ui->open;
#ifdef EU5ACCESS_RULES_FULL_UI
    mre_ui_clear();
#endif
    SecureZeroMemory(ui,sizeof(*ui));ui->returned=returned;gate_input(FALSE);
    if(returned && mgr_ui_environment())(void)ca_say(speech,L"Zasady gry zamknięte. Wrócono do wyboru państwa.");
}
static BOOL mgr_ui_timeout(MgrUi *ui,Speech *speech) {
    if(!ui->awaiting || (LONG)(GetTickCount()-ui->deadline)<0)return FALSE;
    mgr_ui_read_poll_end(ui);
    ui->awaiting=FALSE;ui->open=FALSE;ui->cancelled=TRUE;ui->announced=FALSE;
    gate_input(FALSE);mgr_ui_notice(ui,speech,
        L"Nie potwierdzono wyniku akcji Zasad gry w limicie czasu. Nie ponawiam jej automatycznie.");
    return TRUE;
}
static BOOL mgr_ui_step(MgrUi *ui,HMODULE self,Speech *speech) {
    if(!mgr_ui_owned(ui)) {mgr_ui_read_poll_end(ui);return FALSE;}
    if(!mgr_ui_environment()) {mgr_ui_invalidate(ui);return TRUE;}
    if(ui->pending) {mgr_ui_read_poll_end(ui);gate_input(FALSE);return TRUE;}
#ifdef EU5ACCESS_RULES_FULL_UI
    mre_ui_check_timeout(speech);
    if(mgr_ui_close_step(ui,self,speech))return TRUE;
#endif
#ifdef EU5ACCESS_MAP_RULES_PRESET_CONTROLLER
    unsigned preset_state=mrw_ui_step(ui->serial,self,speech);
    if(preset_state==2u){mgr_ui_closed(ui,speech);return TRUE;}
    if(preset_state) {mgr_ui_read_poll_end(ui);return TRUE;}
#endif
    if(mgr_ui_timeout(ui,speech))return TRUE;
    unsigned state=ui->serial?mgr_current_state(ui->serial):0u;
    if(!mgr_ui_environment()) {mgr_ui_invalidate(ui);return TRUE;}
    if(mgr_ui_timeout(ui,speech))return TRUE; /* Odczyt ACK nie odnawia terminu. */
    if(ui->awaiting) {
        mgr_ui_read_poll_end(ui);
        gate_input(FALSE);
        if(ui->cancelled)ui->awaiting=FALSE;
        else if(state==(ui->closing?1u:2u)) {
#ifdef EU5ACCESS_LOBBY_DIAGNOSTICS
            if(ui->closing)ldy_log(5u,ui->serial,state,0,1u,1u,InterlockedCompareExchange(&pause_generation,0,0));
#endif
            ui->awaiting=FALSE;
            if(ui->closing) {mgr_ui_closed(ui,speech);return TRUE;}
            ui->open=TRUE;ui->notice=FALSE;
            ui->announced=TRUE;
#ifdef EU5ACCESS_RULES_FULL_UI
            mre_ui_begin(ui->serial,speech);
#else
            (void)ca_say(speech,
                L"Zasady gry. Otworzono panel. Odczyt i zmiana zasad są jeszcze przygotowywane. Escape lub Enter wraca do wyboru państwa.");
#endif
            return TRUE;
        } else return TRUE;
    }
    if(state==1u) {mgr_ui_closed(ui,speech);return TRUE;}
    if(state!=2u) {
#ifdef EU5ACCESS_RULES_FULL_UI
        if(mgr_view_busy) {
            /* Keep only the original input lease (300 ms in the hook).
             * Do not renew it, clear its queue, speak, read saved values or
             * act. Fresh state2 and per-key proof still precede consumption.
             * A real source loss below immediately revokes the lease. */
            if(ui->open && ui->announced && !ui->closing &&
               !mre_ui.pending && !mre_ui.awaiting) {
                if(!ui->busy_poll_series) {
                    ui->busy_poll_series=TRUE;ui->busy_poll_tick=GetTickCount();
                    ui->busy_poll_generation=InterlockedCompareExchange(&pause_generation,0,0);
                    ui->busy_poll_serial=ui->serial;
                }
            } else mgr_ui_read_poll_end(ui);
            if(mre_ui_view_busy(speech)==NAV_BACK) {
                if(!mgr_ui_close_begin(ui)) {
                    ui->notice=FALSE;mgr_ui_notice(ui,speech,
                        L"Nie potwierdzono możliwości powrotu z Zasad gry. Akcja nie została wykonana.");
                }
            }
            return TRUE;
        }
#endif
#ifdef EU5ACCESS_RULES_FULL_UI
        mgr_ui_read_poll_end(ui);
        mre_ui_invalidate();
#endif
        /* Keep the speech latch across a temporarily unconfirmed sample.
         * Input still requires fresh state2 on every tick and before close. */
        ui->open=FALSE;gate_input(FALSE);
        mgr_ui_notice(ui,speech,L"Nie potwierdzono bieżącego stanu Zasad gry. Nawigacja wstrzymana; pauza i skróty systemowe pozostają dostępne.");
        return TRUE;
    }
    mgr_ui_read_poll_end(ui);
    ui->open=TRUE;
    if(!ui->announced) {
        /* Po przerwaniu nigdy nie ogłaszamy późnego otwarcia jako sukcesu. */
        ui->announced=TRUE;
#ifdef EU5ACCESS_RULES_FULL_UI
        mre_ui_invalidate();
        if(mre_ui.owner!=ui->serial)mre_ui_begin(ui->serial,speech);
        else mre_ui_speak_extra(speech,TRUE,L"Zasady gry. Wznowiono nawigację; zamiar zmiany anulowany. ");
#else
        (void)ca_say(speech,
            L"Zasady gry. Powrót do wyboru państwa. Enter lub Escape zamyka panel. Odczyt i zmiana zasad są jeszcze przygotowywane.");
#endif
        gate_input(FALSE);return TRUE;
    }
#ifdef EU5ACCESS_RULES_FULL_UI
    int action=mre_ui_step(ui->serial,self,speech);if(!action)return TRUE;
#else
    gate_input_mode(TRUE,INPUT_MODE_MAP);int action=take_input();if(!action)return TRUE;
#endif
    if(action!=NAV_ACTIVATE && action!=NAV_BACK) {
        (void)ca_say(speech,L"Zasady gry. Powrót do wyboru państwa. Enter lub Escape zamyka panel.");return TRUE;
    }
#ifdef EU5ACCESS_RULES_FULL_UI
    if(mgr_ui_close_begin(ui)) {
        (void)mgr_ui_close_step(ui,self,speech);
        return TRUE; /* This key remains consumed even if admission expires. */
    }
    ui->notice=FALSE;mgr_ui_notice(ui,speech,
        L"Nie potwierdzono możliwości powrotu z Zasad gry. Akcja nie została wykonana.");
    return TRUE;
#else
    /* Świeżość dotyczy także jawnego powrotu po timeout/pauzie. Konsumujemy
     * własny Enter/Escape bez przecieku ani powtórzenia go później. */
    /* Diagnostic id exists even when no ActivationRequest is posted. */
#ifdef EU5ACCESS_LOBBY_DIAGNOSTICS
    ldy_begin(1u,last_input_tick,InterlockedCompareExchange(&pause_generation,0,0),ui->serial);
#endif
    unsigned close_state=ui->serial?mgr_current_state(ui->serial):0u;
    BOOL close_environment=close_state==2u?mgr_ui_environment():FALSE;
    if(!ui->serial || close_state!=2u || !close_environment) {
#ifdef EU5ACCESS_LOBBY_DIAGNOSTICS
        ldy_log(1u,0,close_state,!!mgr_view_busy,close_state==2u,close_environment,
            InterlockedCompareExchange(&pause_generation,0,0));
#endif
        ui->open=FALSE;gate_input(FALSE);
        mgr_ui_notice(ui,speech,L"Nie potwierdzono możliwości powrotu z Zasad gry. Akcja nie została wykonana.");return TRUE;
    }
    ULONG_PTR serial=0;
    if(!request_mgr_action(self,NULL,TRUE,&serial)) {
#ifdef EU5ACCESS_LOBBY_DIAGNOSTICS
        ldy_log(2u,0,close_state,!!mgr_view_busy,1u,close_environment,InterlockedCompareExchange(&pause_generation,0,0));
#endif
        ui->notice=FALSE;mgr_ui_notice(ui,speech,mgr_ui_failure(0));return TRUE;
    }
#ifdef EU5ACCESS_LOBBY_DIAGNOSTICS
    ldy_log(3u,serial,close_state,!!mgr_view_busy,1u,close_environment,InterlockedCompareExchange(&pause_generation,0,0));
#endif
    ui->serial=serial;ui->pending=TRUE;ui->awaiting=FALSE;ui->open=FALSE;
    ui->closing=TRUE;ui->cancelled=!serial;ui->notice=FALSE;ui->announced=FALSE;ui->dispatched=FALSE;
    ui->deadline=0;ui->result_state=0;gate_input(FALSE);return TRUE;
#endif
}
#endif

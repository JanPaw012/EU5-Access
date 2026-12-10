/* Wyłącznie własny kontroler i syntetyczny backend. Bez EU5, HWND, native
 * eventów, hooków, NVDA, odczytu kraju albo zmiany zasad. State1/2 to fixture
 * kontraktu fresh ACK; nie pomiar rzeczywistego otwarcia/powrotu. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
enum {INPUT_MODE_MAP=7};
enum {NAV_PREVIOUS=-1,NAV_NEXT=1,NAV_FIRST=-2,NAV_LAST=2,NAV_ACTIVATE=3,
      NAV_BACK=4,NAV_TOGGLE=7,NAV_AREA_NEXT=8,NAV_AREA_PREV=9};
enum {ACT_MENU_DISPATCHED=7,ACT_EXPIRED=4,ACT_OCCLUDED=3,ACT_DISABLED=9,ACT_FAULT=6};
typedef struct Speech {int unused;} Speech;
typedef struct MapDocument {unsigned identity;BOOL loaded;} MapDocument;
static volatile LONG navigation_paused;
static BOOL foreground,request_ok,speech_ok,gate,invalid_serial;
static BOOL last_closing,document_ok,drop_focus_on_read;
static unsigned messages,requests,open_requests,close_requests,state_reads,result_reads,gate_mode;
static unsigned fresh_state,recorded_state,next_state;
static DWORD fixture_tick,advance_tick_on_read;
static ULONG_PTR next_serial,last_serial;
static int event;
static WCHAR last_speech[1024];
#define GetTickCount() fixture_tick
static BOOL own_window_foreground(void) {return foreground;}
static void gate_input(BOOL ready) {
    gate=ready && foreground && !navigation_paused;if(!gate)event=0;
}
static void gate_input_mode(BOOL ready,unsigned mode) {gate_mode=mode;gate_input(ready);}
static int take_input(void) {int result=event;event=0;return result;}
static BOOL ca_say(Speech *speech,const WCHAR *text) {
    (void)speech;++messages;wcsncpy(last_speech,text,1023);last_speech[1023]=0;return speech_ok;
}
static BOOL request_mgr_action(HMODULE self,const MapDocument *doc,BOOL closing,ULONG_PTR *serial) {
    (void)self;++requests;last_closing=closing;
    if(closing) {++close_requests;document_ok=doc==NULL;}
    else {++open_requests;document_ok=doc && doc->loaded && doc->identity==17u;}
    *serial=0;
    if(!request_ok || !foreground || navigation_paused || !document_ok)return FALSE;
    *serial=invalid_serial?0:++next_serial;last_serial=*serial;return TRUE;
}
static unsigned mgr_result_state(ULONG_PTR serial) {
    ++result_reads;return serial==last_serial?recorded_state:0;
}
static unsigned mgr_current_state(ULONG_PTR serial) {
    ++state_reads;
    fixture_tick+=advance_tick_on_read;
    if(drop_focus_on_read)foreground=FALSE;
    unsigned state=serial==last_serial?fresh_state:0;
    if(next_state!=99u) {fresh_state=next_state;next_state=99u;}
    return state;
}
#include "map_rules_controller.inc"
static unsigned checks,failures;
#define CHECK(x) do {++checks;if(!(x)){++failures;printf("FAIL %u line %u: %s\n",checks,(unsigned)__LINE__,#x);}} while(0)
static void reset(MgrUi *ui) {
    ZeroMemory(ui,sizeof(*ui));foreground=request_ok=speech_ok=TRUE;
    gate=invalid_serial=last_closing=document_ok=drop_focus_on_read=FALSE;
    navigation_paused=0;messages=requests=open_requests=close_requests=state_reads=result_reads=gate_mode=0;
    fresh_state=recorded_state=0;next_state=99;fixture_tick=10000;advance_tick_on_read=0;next_serial=last_serial=0;event=0;
    last_speech[0]=0;
}
static void dispatch(MgrUi *ui,Speech *speech,unsigned state) {
    recorded_state=state;int result=ACT_MENU_DISPATCHED;mgr_ui_result(ui,&result,speech);CHECK(!result);
}
static void opened(MgrUi *ui,Speech *speech) {
    MapDocument doc={17,TRUE};
    CHECK(mgr_ui_open(ui,NULL,&doc,speech));dispatch(ui,speech,2);fresh_state=2;
    CHECK(mgr_ui_step(ui,NULL,speech));CHECK(ui->open && !ui->awaiting && ui->announced);
}
static void test_open_ack(void) {
    MgrUi ui;Speech speech={0};MapDocument doc={17,TRUE};reset(&ui);
    CHECK(!mgr_ui_step(&ui,NULL,&speech));CHECK(!mgr_ui_open(NULL,NULL,&doc,&speech));
    CHECK(!mgr_ui_open(&ui,NULL,NULL,&speech));CHECK(!requests);
    foreground=FALSE;CHECK(!mgr_ui_open(&ui,NULL,&doc,&speech));foreground=TRUE;
    navigation_paused=1;CHECK(!mgr_ui_open(&ui,NULL,&doc,&speech));navigation_paused=0;
    CHECK(mgr_ui_open(&ui,NULL,&doc,&speech));CHECK(ui.pending && ui.serial==1 && !ui.open && !ui.awaiting);
    CHECK(requests==1 && open_requests==1 && !close_requests && document_ok && !gate && !messages);
    CHECK(!mgr_ui_open(&ui,NULL,&doc,&speech));CHECK(requests==1);
    CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(ui.pending && !state_reads && !messages);
    int result=0;mgr_ui_result(&ui,&result,&speech);CHECK(ui.pending && !result_reads);
    dispatch(&ui,&speech,2);CHECK(ui.awaiting && !ui.open && ui.result_state==2 && !messages);
    DWORD deadline=ui.deadline;fresh_state=1;CHECK(mgr_ui_step(&ui,NULL,&speech));
    CHECK(ui.awaiting && ui.deadline==deadline && !ui.open && !messages);
    fresh_state=2;CHECK(mgr_ui_step(&ui,NULL,&speech));
    CHECK(ui.open && !ui.awaiting && !ui.returned && ui.announced && requests==1);
    CHECK(wcsstr(last_speech,L"Otworzono panel")!=NULL);
    CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(gate && gate_mode==INPUT_MODE_MAP);
    const int navigation[]={NAV_PREVIOUS,NAV_NEXT,NAV_FIRST,NAV_LAST,NAV_AREA_NEXT,NAV_AREA_PREV,NAV_TOGGLE};
    for(unsigned i=0;i<sizeof(navigation)/sizeof(navigation[0]);++i) {
        event=navigation[i];CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(!event && requests==1 && ui.open);
    }
}
static void test_close_ack_and_return(void) {
    MgrUi ui;Speech speech={0};reset(&ui);opened(&ui,&speech);event=NAV_BACK;
    CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(ui.pending && ui.closing && !ui.open && last_closing);
    CHECK(close_requests==1 && document_ok && ui.serial==2 && !gate && !event);
    dispatch(&ui,&speech,1);CHECK(ui.awaiting && !ui.returned);
    fresh_state=2;CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(ui.awaiting && requests==2);
    fresh_state=1;CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(ui.returned && !mgr_ui_owned(&ui) && !gate);
    CHECK(wcsstr(last_speech,L"Wrócono do wyboru państwa")!=NULL);
    CHECK(!mgr_ui_step(&ui,NULL,&speech));mgr_ui_clear(&ui);CHECK(ui.returned);
    ui.returned=FALSE;mgr_ui_clear(&ui);CHECK(!ui.serial && !ui.pending && !ui.returned);
}
static void test_failure_and_owned_clear(void) {
    MgrUi ui;Speech speech={0};MapDocument doc={17,TRUE};reset(&ui);request_ok=FALSE;
    CHECK(!mgr_ui_open(&ui,NULL,&doc,&speech));CHECK(!mgr_ui_owned(&ui) && !ui.returned && messages==1);
    int foreign=ACT_MENU_DISPATCHED;mgr_ui_result(&ui,&foreign,&speech);CHECK(foreign==ACT_MENU_DISPATCHED);
    request_ok=TRUE;CHECK(mgr_ui_open(&ui,NULL,&doc,&speech));ULONG_PTR serial=ui.serial;
    mgr_ui_clear(&ui);CHECK(ui.pending && ui.serial==serial && ui.cancelled && !gate);
    int failed=ACT_EXPIRED;mgr_ui_result(&ui,&failed,&speech);CHECK(!failed && !ui.pending && ui.cancelled);
    fresh_state=1;CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(!ui.returned && !mgr_ui_owned(&ui));
    reset(&ui);CHECK(mgr_ui_open(&ui,NULL,&doc,&speech));failed=ACT_DISABLED;
    mgr_ui_result(&ui,&failed,&speech);CHECK(ui.cancelled && !ui.awaiting && messages==1);
    unsigned before=messages;CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(!gate && messages==before);
    CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(!gate && messages==before && requests==1);
    mgr_ui_clear(&ui);CHECK(ui.serial==1 && ui.cancelled && !ui.pending);
}
static void test_timeout_and_explicit_recovery(void) {
    MgrUi ui;Speech speech={0};MapDocument doc={17,TRUE};reset(&ui);
    CHECK(mgr_ui_open(&ui,NULL,&doc,&speech));dispatch(&ui,&speech,0);
    DWORD deadline=ui.deadline;fixture_tick=deadline-1;CHECK(mgr_ui_step(&ui,NULL,&speech));
    CHECK(ui.awaiting && ui.deadline==deadline && !messages && requests==1);
    fixture_tick=deadline;fresh_state=2;CHECK(mgr_ui_step(&ui,NULL,&speech));
    CHECK(!ui.awaiting && ui.cancelled && !ui.open && !gate && requests==1);
    CHECK(wcsstr(last_speech,L"limicie czasu")!=NULL && wcsstr(last_speech,L"Otworzono")==NULL);
    CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(ui.open && ui.announced && requests==1 && !gate);
    CHECK(wcsstr(last_speech,L"Otworzono")==NULL);
    CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(gate && requests==1);
    event=NAV_ACTIVATE;CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(ui.pending && ui.closing && requests==2);
    dispatch(&ui,&speech,0);fixture_tick=ui.deadline;fresh_state=2;
    CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(ui.cancelled && !ui.awaiting && requests==2);
    CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(ui.open && requests==2);
    CHECK(mgr_ui_step(&ui,NULL,&speech));event=NAV_BACK;
    CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(requests==3 && close_requests==2 && ui.pending);
}
static void test_focus_and_pause_late_result(void) {
    MgrUi ui;Speech speech={0};MapDocument doc={17,TRUE};reset(&ui);
    CHECK(mgr_ui_open(&ui,NULL,&doc,&speech));ULONG_PTR serial=ui.serial;
    foreground=FALSE;CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(ui.pending && ui.cancelled && ui.serial==serial && !gate);
    dispatch(&ui,&speech,2);CHECK(!ui.pending && !ui.awaiting && ui.cancelled && !messages);
    foreground=TRUE;fresh_state=2;CHECK(mgr_ui_step(&ui,NULL,&speech));
    CHECK(ui.open && wcsstr(last_speech,L"Otworzono")==NULL && requests==1);
    CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(gate);
    navigation_paused=1;event=NAV_ACTIVATE;CHECK(mgr_ui_step(&ui,NULL,&speech));
    CHECK(!gate && !event && ui.serial==serial && requests==1 && ui.cancelled);
    navigation_paused=0;CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(ui.open && !gate);
    CHECK(mgr_ui_step(&ui,NULL,&speech));event=NAV_BACK;CHECK(mgr_ui_step(&ui,NULL,&speech));
    CHECK(ui.pending && ui.closing && requests==2);
    navigation_paused=1;mgr_ui_invalidate(&ui);dispatch(&ui,&speech,1);
    CHECK(ui.cancelled && !ui.awaiting && !gate);
    navigation_paused=0;fresh_state=1;CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(ui.returned && !mgr_ui_owned(&ui));
    reset(&ui);CHECK(mgr_ui_open(&ui,NULL,&doc,&speech));dispatch(&ui,&speech,0);
    mgr_ui_invalidate(&ui);fresh_state=1;CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(ui.returned && !mgr_ui_owned(&ui));
}
static void test_fresh_close_and_rejected_retry(void) {
    MgrUi ui;Speech speech={0};reset(&ui);opened(&ui,&speech);
    next_state=0;event=NAV_BACK;CHECK(mgr_ui_step(&ui,NULL,&speech));
    CHECK(!ui.open && !gate && !event && requests==1 && !ui.pending);
    fresh_state=2;CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(mgr_ui_step(&ui,NULL,&speech));
    request_ok=FALSE;event=NAV_ACTIVATE;CHECK(mgr_ui_step(&ui,NULL,&speech));
    CHECK(ui.open && !ui.pending && ui.serial==1 && requests==2);
    CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(requests==2);
    request_ok=TRUE;event=NAV_BACK;CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(requests==3 && ui.pending);
    reset(&ui);opened(&ui,&speech);drop_focus_on_read=TRUE;event=NAV_ACTIVATE;
    CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(!gate && !event && ui.cancelled && requests==1);
}
static void test_wrap_and_protocol_refusal(void) {
    MgrUi ui;Speech speech={0};MapDocument doc={17,TRUE};reset(&ui);fixture_tick=0xFFFFFFF0u;
    CHECK(mgr_ui_open(&ui,NULL,&doc,&speech));dispatch(&ui,&speech,0);DWORD deadline=ui.deadline;
    fixture_tick=deadline-1u;CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(ui.awaiting && ui.deadline==deadline);
    fixture_tick=deadline;CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(ui.cancelled && !ui.awaiting && requests==1);
    reset(&ui);CHECK(mgr_ui_open(&ui,NULL,&doc,&speech));dispatch(&ui,&speech,2);
    fixture_tick=ui.deadline-1u;advance_tick_on_read=1u;fresh_state=2;
    CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(ui.cancelled && !ui.awaiting && !ui.open);
    CHECK(wcsstr(last_speech,L"Otworzono")==NULL && requests==1);
    reset(&ui);invalid_serial=TRUE;CHECK(mgr_ui_open(&ui,NULL,&doc,&speech));
    CHECK(ui.pending && !ui.serial && ui.cancelled);mgr_ui_clear(&ui);CHECK(ui.pending);
    CHECK(!mgr_ui_open(&ui,NULL,&doc,&speech));CHECK(requests==1);
    dispatch(&ui,&speech,2);CHECK(!ui.pending && !ui.open && !ui.awaiting);
    CHECK(mgr_ui_step(&ui,NULL,&speech));CHECK(!gate && !ui.returned && requests==1);
    mgr_ui_clear(&ui);CHECK(ui.dispatched && ui.cancelled);
    CHECK(!mgr_ui_open(&ui,NULL,&doc,&speech));CHECK(requests==1);
}
static void test_no_background_speech_replay(void) {
    MgrUi ui;Speech speech={0};MapDocument doc={17,TRUE};reset(&ui);opened(&ui,&speech);
    unsigned before=messages;
    for(unsigned i=0;i<50u;++i) {
        fresh_state=0;CHECK(mgr_ui_step(&ui,NULL,&speech) && !gate && ui.announced);
        fresh_state=2;CHECK(mgr_ui_step(&ui,NULL,&speech) && gate && ui.open && ui.announced);
    }
    CHECK(messages==before+1u && requests==1 && !ui.closing); /* one unknown-state notice */
    reset(&ui);CHECK(mgr_ui_open(&ui,NULL,&doc,&speech));dispatch(&ui,&speech,2);
    fresh_state=2;speech_ok=FALSE;CHECK(mgr_ui_step(&ui,NULL,&speech) && ui.open && ui.announced);
    before=messages;
    for(unsigned i=0;i<50u;++i)CHECK(mgr_ui_step(&ui,NULL,&speech) && gate && ui.open);
    CHECK(messages==before && requests==1);
    event=NAV_BACK;CHECK(mgr_ui_step(&ui,NULL,&speech) && ui.pending && ui.closing && requests==2);
    reset(&ui);opened(&ui,&speech);mgr_ui_invalidate(&ui);speech_ok=FALSE;
    CHECK(mgr_ui_step(&ui,NULL,&speech) && ui.announced && wcsstr(last_speech,L"Otworzono")==NULL);
    before=messages;
    for(unsigned i=0;i<10u;++i)CHECK(mgr_ui_step(&ui,NULL,&speech) && gate);
    CHECK(messages==before && requests==1);
    reset(&ui);opened(&ui,&speech);next_state=0;event=NAV_BACK;
    CHECK(mgr_ui_step(&ui,NULL,&speech) && !gate && !ui.pending && ui.announced);
    before=messages;fresh_state=2;CHECK(mgr_ui_step(&ui,NULL,&speech) && gate && messages==before && requests==1);
}
int main(void) {
    test_open_ack();test_close_ack_and_return();test_failure_and_owned_clear();
    test_timeout_and_explicit_recovery();test_focus_and_pause_late_result();
    test_fresh_close_and_rejected_retry();test_wrap_and_protocol_refusal();
    test_no_background_speech_replay();
    printf("map_rules_controller: %u checks, %u failures\n",checks,failures);return failures?1:0;
}

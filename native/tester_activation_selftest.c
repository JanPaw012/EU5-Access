/* Own hidden message window. Native EU5 calls, focus and physical modifiers
 * are replaced only in this test build. Production transport and model
 * mapping run unchanged; no EU5, speech, keyboard hook or input injection. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
/* W tym TU foreground jest wyłącznie własnym oknem wiadomości. Rzeczywisty
 * HWND i jego wątek pozostają sprawdzane przez Win32; EU5 nie jest otwierane. */
static HWND fixture_foreground;
static HWND fixture_get_foreground(void) { return fixture_foreground; }
/* Advance only the fixture clock to model costly typed validation without
 * sleeping or calling EU5. Win32 HWND/thread ownership remains real. */
static volatile LONG fixture_tick_advance;
static DWORD fixture_get_tick(void) {
    return GetTickCount()+(DWORD)InterlockedCompareExchange(&fixture_tick_advance,0,0);
}
#define GetForegroundWindow fixture_get_foreground
#define GetTickCount fixture_get_tick
#define EU5ACCESS_ACTIVATION_SELFTEST
#include "eu5access_inprocess.c"
#undef GetForegroundWindow
#include <stdlib.h>
static volatile LONG checks;
static unsigned calls;
static DWORD fixture_thread;
static BOOL fixture_ready=TRUE,fixture_modified;
static BOOL fixture_transport_active;
static BOOL fixture_transport_modifier_after_post;
static int fixture_transport_result;
static ActivationRequest fixture_transport_expected;
static DWORD fixture_mcc_validation_delay;
static unsigned fixture_mcc_commits;
#define CHECK(x) do { InterlockedIncrement(&checks); if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
static BOOL activation_fixture_window_ready(HWND window,DWORD thread) {
    DWORD pid=0;
    return fixture_ready && window==activation_window && thread==fixture_thread &&
        GetWindowThreadProcessId(window,&pid)==thread && pid==GetCurrentProcessId();
}
static BOOL activation_fixture_modifiers(void) { return fixture_modified; }
static int activation_fixture_call(const ActivationRequest *request,OkBinding *binding) {
    CHECK(GetCurrentThreadId()==fixture_thread && request->thread==fixture_thread);
    ZeroMemory(binding,sizeof(*binding)); ++calls;
    if(request->dlc_mods_action) {
        CHECK(fixture_transport_active && !memcmp(request,&fixture_transport_expected,sizeof(*request)));
        CHECK(request->thread==fixture_thread && request->window==activation_window);
        return fixture_transport_result;
    }
    if(request->new_game_action || request->recommended_action || request->map_action) {
        CHECK(fixture_transport_active && (request->menu_action || request->map_read_action || request->map_select_action || request->map_overview_read));
        CHECK((request->new_game_action!=FALSE)+(request->recommended_action!=FALSE)+(request->map_action!=FALSE)==1);
        /* Pełna kopia obejmuje również nieaktywne pola drugiego trybu,
         * model, bazę scenariuszy, wybór, checkbox i potwierdzenie. CHECK nie
         * wypisuje żadnej wartości payloadu; nie wywołujemy aktora gry. */
        CHECK(!memcmp(request,&fixture_transport_expected,sizeof(*request)));
        CHECK(request->window==activation_window && request->token==activation_token &&
              request->generation==pause_generation && request->sent!=0);
        if(request->map_overview_read) CHECK(mco_read_only_request(request));
        if(request->map_content_category_action) {
            CHECK(mcc_validation_authorized(request));
            InterlockedExchangeAdd(&fixture_tick_advance,(LONG)fixture_mcc_validation_delay);
            if(activation_freshness_reason(request))return ACT_EXPIRED;
            ++fixture_mcc_commits; /* substituted native boundary, never EU5 */
        }
        return fixture_transport_result;
    }
    if(request->settings_input_action) {
        CHECK(request->settings_window==11 && request->settings_model==12 &&
              request->settings_input_action_model==13 && request->settings_input_slot==1 &&
              request->settings_input_type==0 && request->settings_input_present &&
              request->settings_input_payload[15]==0xA6 && request->settings_input_digest[31]==0xB7);
        return ACT_CA_EDITED;
    }
    if(request->profile_action) {
        CHECK(request->menu_action && request->profile_kind==SP_CREATE && request->confirmed &&
              request->profile_window==1 && request->profile_model==2 && request->profile_digest[31]==0xA5);
        return ACT_MENU_DISPATCHED;
    }
    if(request->credits_back) {
        CHECK(request->menu_action && request->entry_id==16 && !wcscmp(request->label,L"Wstecz"));
        return ACT_MENU_DISPATCHED;
    }
    if(request->menu_action) {
        CHECK(request->entry_id==7 && request->confirmed && !wcscmp(request->label,L"Ustawienia"));
        return ACT_MENU_DISPATCHED;
    }
    return ACT_OK;
}
static LRESULT CALLBACK fixture_window_proc(HWND window,UINT message,WPARAM w,LPARAM l) {
    CHECK(message!=activation_message || !activation_message);
    return DefWindowProcW(window,message,w,l);
}
static void prepare_request(DWORD age) {
    AcquireSRWLockExclusive(&activation_lock);
    ZeroMemory(&activation_request,sizeof(activation_request));
    activation_request.window=activation_window; activation_request.thread=fixture_thread;
    activation_request.sent=GetTickCount()-age;
    activation_request.generation=pause_generation;
    activation_request.token=++activation_token;
    activation_result_code=0; activation_phase=ACT_QUEUED;
    ReleaseSRWLockExclusive(&activation_lock);
}
static void direct_message(int code,WPARAM removed,ULONG_PTR token,LPARAM payload,HWND window) {
    MSG message={0}; message.hwnd=window; message.message=activation_message;
    message.wParam=token; message.lParam=payload;
    activation_message_proc(code,removed,(LPARAM)&message);
}
static DWORD WINAPI sender(void *unused) {
    (void)unused;
    CHECK(GetCurrentThreadId()!=fixture_thread);
    CHECK(PostMessageW(activation_window,activation_message,activation_request.token,0));
    CHECK(PostMessageW(activation_window,activation_message,activation_request.token,0));
    return 0;
}
typedef struct FixtureTransportJob {
    ActivationRequest request;
    BOOL posted;
    DWORD thread,before,after;
} FixtureTransportJob;
static FixtureTransportJob fixture_transport_job;
static HANDLE fixture_transport_send,fixture_transport_done,fixture_transport_stop;
static DWORD WINAPI fixture_post_sender(void *unused) {
    (void)unused;
    HANDLE waits[2]={fixture_transport_stop,fixture_transport_send};
    /* Tak jak worker rdzenia, nadawca pozostaje żywy przez cały okres
     * używania zainstalowanego przezeń haka. Koniec krótkiego wątku przed
     * odebraniem kolejki usuwa obiekt haka Win32, mimo zachowanego HHOOK:
     * https://learn.microsoft.com/en-us/windows/win32/sysinfo/object-interface */
    for(;;) {
        DWORD wait=WaitForMultipleObjects(2,waits,FALSE,INFINITE);
        CHECK(wait==WAIT_OBJECT_0 || wait==WAIT_OBJECT_0+1);
        if(wait==WAIT_OBJECT_0) break;
        fixture_transport_job.thread=GetCurrentThreadId();
        CHECK(fixture_transport_job.thread!=fixture_thread);
        fixture_transport_job.before=GetTickCount();
        DWORD physical_tick=fixture_transport_job.request.map_content_category_action?
            fixture_transport_job.request.map_content_key_tick:GetTickCount();
        fixture_transport_job.posted=post_activation(NULL,&fixture_transport_job.request,physical_tick);
        fixture_transport_job.after=GetTickCount();
        /* Kolejka musi mieć własną kopię, nawet gdy nadawca usuwa swój
         * payload przed odebraniem wiadomości przez wątek HWND. */
        SecureZeroMemory(&fixture_transport_job.request,sizeof(fixture_transport_job.request));
        CHECK(SetEvent(fixture_transport_done));
    }
    return 0;
}
static void fixture_transport_roundtrip(const ActivationRequest *source,int result) {
    ULONG_PTR previous_token=activation_token;
    unsigned previous_calls=calls;
    CHECK(activation_phase==ACT_IDLE && !ok_activation_pending());
    fixture_transport_expected=*source;
    fixture_transport_result=result;fixture_transport_active=TRUE;
    if(activation_read_completed) CHECK(SetEvent(activation_read_completed)); /* stale previous wake */
    ZeroMemory(&fixture_transport_job,sizeof(fixture_transport_job));
    fixture_transport_job.request=*source;
    CHECK(SetEvent(fixture_transport_send));
    CHECK(WaitForSingleObject(fixture_transport_done,2000)==WAIT_OBJECT_0);
    CHECK(fixture_transport_job.posted && activation_phase==ACT_QUEUED && calls==previous_calls);
    if(source->map_read_action || source->map_overview_read) {
        CHECK(activation_read_completed && WaitForSingleObject(activation_read_completed,0)==WAIT_TIMEOUT);
        wait_map_read_activation(0);
        CHECK(activation_phase==ACT_QUEUED && calls==previous_calls);
    }
    CHECK(activation_request.window==activation_window && activation_request.thread==fixture_thread &&
          activation_request.thread!=fixture_transport_job.thread &&
          activation_request.generation==pause_generation && activation_request.token==previous_token+1);
    CHECK(activation_request.sent-fixture_transport_job.before<=
          fixture_transport_job.after-fixture_transport_job.before);
    fixture_transport_expected.window=activation_window;
    fixture_transport_expected.thread=fixture_thread;
    fixture_transport_expected.generation=pause_generation;
    fixture_transport_expected.token=previous_token+1;
    fixture_transport_expected.sent=activation_request.sent;
    CHECK(!memcmp(&activation_request,&fixture_transport_expected,sizeof(activation_request)));
    CHECK(poll_ok_activation()==0 && ok_activation_pending());
    CHECK(!post_activation(NULL,source,GetTickCount())); /* Jedna aktywacja naraz. */
    CHECK(activation_request.token==previous_token+1 && calls==previous_calls);
    if(fixture_transport_modifier_after_post) fixture_modified=TRUE;
    /* Powtórzona wiadomość nie może powtórzyć callbacku tego samego tokena. */
    CHECK(PostMessageW(activation_window,activation_message,previous_token+1,0));
    MSG message;
    unsigned drained=0;
    while(PeekMessageW(&message,NULL,0,0,PM_REMOVE)) {
        TranslateMessage(&message);DispatchMessageW(&message);++drained;
    }
    CHECK(drained>=2 && calls==previous_calls+1 && activation_phase==ACT_DONE);
    if(source->map_read_action || source->map_overview_read) {
        wait_map_read_activation(0); /* does not consume DONE */
        CHECK(activation_phase==ACT_DONE && WaitForSingleObject(activation_read_completed,0)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(activation_read_completed,0)==WAIT_TIMEOUT);
    } else if(activation_read_completed) {
        /* Only the manually set stale wake remains; other actions do not signal it. */
        CHECK(WaitForSingleObject(activation_read_completed,0)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(activation_read_completed,0)==WAIT_TIMEOUT);
    }
    CHECK(poll_ok_activation()==result && poll_ok_activation()==0 && !ok_activation_pending());
    fixture_transport_active=FALSE;
    SecureZeroMemory(&fixture_transport_expected,sizeof(fixture_transport_expected));
}
static void fixture_new_game_request(ActivationRequest *request,unsigned kind,BOOL confirmed,BYTE skip) {
    ZeroMemory(request,sizeof(*request));
    request->menu_action=TRUE;request->new_game_action=TRUE;request->confirmed=confirmed;
    request->new_game_kind=kind;request->new_game_skip=skip;request->entry_id=92u+kind;
    request->new_game_window=(uintptr_t)0x1234567800000101ULL;
    request->new_game_panel=(uintptr_t)0x1234567800000202ULL;
    request->new_game_model=(uintptr_t)0x1234567800000303ULL;
    request->new_game_setting=(uintptr_t)0x1234567800000404ULL;
    request->tester.ok_button=(uintptr_t)0x1234567800000505ULL+kind;
    request->menu.panel=(uintptr_t)0x1234567800000606ULL;
    request->found.tool_dialog_count=request->menu.found.tool_dialog_count=2;
    wcscpy(request->label,ng_action_labels[kind]);
    /* Transport nadaje własny HWND/thread/generation/token, nie ufa temu
     * obcemu stanowi wejściowemu. Pozostałe pola muszą pozostać identyczne. */
    request->window=(HWND)(uintptr_t)0xBAD1;request->thread=0xBAD2;
    request->generation=-77;request->token=0xBAD3;request->sent=0xBAD4;
}
static void fixture_recommended_request(ActivationRequest *request,unsigned kind,unsigned index,
                                        BOOL confirmed,BYTE skip,BOOL selected) {
    ZeroMemory(request,sizeof(*request));
    request->menu_action=TRUE;request->recommended_action=TRUE;request->confirmed=confirmed;
    request->recommended_kind=kind;request->recommended_index=index;
    request->recommended_skip=skip;request->entry_id=96u+kind;
    request->recommended_view=(uintptr_t)0x2345678900000101ULL;
    request->recommended_model=(uintptr_t)0x2345678900000202ULL;
    request->recommended_database=(uintptr_t)0x2345678900000303ULL;
    request->recommended_setting=(uintptr_t)0x2345678900000404ULL;
    request->recommended_selected=selected?(uintptr_t)0x2345678900000505ULL:0;
    request->recommended_scenario=kind==NR_SELECT?(uintptr_t)0x2345678900000606ULL+index:
        kind==NR_PLAY?request->recommended_selected:0;
    request->tester.ok_button=(uintptr_t)0x2345678900000707ULL+index+16u*kind;
    request->menu.panel=(uintptr_t)0x2345678900000808ULL;
    request->found.tool_dialog_count=request->menu.found.tool_dialog_count=2;
    wcscpy(request->label,nr_action_labels[kind]);
    request->window=(HWND)(uintptr_t)0xBAD5;request->thread=0xBAD6;
    request->generation=-78;request->token=0xBAD7;request->sent=0xBAD8;
}
static void fixture_map_request(ActivationRequest *r,unsigned kind,BOOL confirmed,BOOL list_visible) {
    ZeroMemory(r,sizeof(*r));r->menu_action=TRUE;r->map_action=TRUE;r->map_kind=kind;
    r->confirmed=confirmed;r->map_list_visible=list_visible;r->entry_id=104u+kind;
    r->map_owner=(uintptr_t)0x3456789A00000101ULL;r->map_model=(uintptr_t)0x3456789A00000202ULL;
    r->map_handler=(uintptr_t)0x3456789A00000303ULL;r->map_layer=(uintptr_t)0x3456789A00000404ULL;
    r->map_root=(uintptr_t)0x3456789A00000505ULL;r->map_context=(uintptr_t)0x3456789A00000606ULL;
    r->map_back=(uintptr_t)0x3456789A00000707ULL;r->map_tab=(uintptr_t)0x3456789A00000808ULL;
    r->map_list=(uintptr_t)0x3456789A00000909ULL;
    r->tester.ok_button=kind==MP_BACK?r->map_back:r->map_tab;
    r->found.tool_dialog_count=1;wcscpy(r->label,mp_action_label(kind));
    r->window=(HWND)(uintptr_t)0xBAD9;r->thread=0xBADA;r->generation=-79;r->token=0xBADB;r->sent=0xBADC;
    CHECK(!r->menu.panel && !r->menu.found.tool_dialog_count);
}
/* Transport fixture seeds only the resident permit at its boundary. Actual
 * admission/typed preflight/time advancement are covered by the MCC actor
 * fixture; no EU5 model or callback is fabricated by this test. */
static unsigned char fixture_mcc_context[0x128];
static void fixture_mcc_request(ActivationRequest *r,DWORD physical_age) {
    fixture_map_request(r,MP_LIST,FALSE,FALSE);
    SecureZeroMemory(&mcc_job,sizeof(mcc_job));ZeroMemory(fixture_mcc_context,sizeof(fixture_mcc_context));
    r->map_content_category_action=TRUE;r->entry_id=115u;
    r->map_read_serial=123u;r->map_content_intent=456u;
    r->map_content_key_tick=GetTickCount()-physical_age;r->map_context=(uintptr_t)fixture_mcc_context;
    /* Scoped MCC uses the real MP_LIST envelope guard. The boundary must
     * therefore supply a nonzero, matching GameLobby identity. */
    r->map_game_lobby=(uintptr_t)0x3456789A00000A0AULL;
    wcscpy(r->label,L"Kategoria Zawartości");
    mcc_job.serial=r->map_read_serial;mcc_job.intent.serial=r->map_content_intent;
    mcc_job.intent.window=activation_window;mcc_job.intent.thread=fixture_thread;
    mcc_job.intent.generation=mcc_job.generation=pause_generation;
    mcc_job.intent.physical_tick=r->map_content_key_tick;
    mcc_job.binding.event.button=r->tester.ok_button;mcc_job.post_ready=1;
    NgLobbyProof *p=&mcc_job.document.layout.proof;
    p->owner=r->map_owner;p->model=r->map_model;p->session.handler=r->map_handler;
    p->layer=r->map_layer;p->root=r->map_root;p->context=r->map_context;
    mcc_job.document.layout.back=r->map_back;mcc_job.document.layout.tab=r->map_tab;
    mcc_job.document.layout.list=r->map_list;mcc_job.document.vars.model=r->map_game_lobby;
    mcc_job.intent.document=mcc_job.document;
}
/* Tylko resident metadata na granicy transportu. Świeże source/model/locale
 * i odmowy formattera bada osobny OverviewActor; tu żadnych wywołań EU5. */
static void fixture_mco_request(ActivationRequest *r) {
    fixture_map_request(r,MP_LIST,FALSE,FALSE);
    r->menu_action=FALSE;r->map_overview_read=TRUE;r->entry_id=114u;
    r->map_game_lobby=(uintptr_t)0x3456789A00000A0AULL;
    r->map_read_serial=(ULONG_PTR)0xBCDEFAB123456789ULL;
    wcscpy(r->label,L"Podpisy liczników Podsumowania");
    SecureZeroMemory(&mco_job,sizeof(mco_job));
    mco_job.serial=r->map_read_serial;mco_job.count=mco_job.catalogue.count=1u;
    mco_job.document.loaded=mco_job.panel.loaded=mco_job.source.loaded=mco_job.catalogue.loaded=TRUE;
    mco_job.document.count=MP_ITEM_COUNT;mco_job.source.count=1;
    NgLobbyProof *p=&mco_job.document.layout.proof;
    p->owner=r->map_owner;p->model=r->map_model;p->session.handler=r->map_handler;
    p->layer=r->map_layer;p->root=r->map_root;p->context=r->map_context;
    mco_job.document.layout.back=r->map_back;mco_job.document.layout.tab=r->map_tab;
    mco_job.document.layout.list=r->map_list;mco_job.document.vars.model=r->map_game_lobby;
    CHECK(mco_read_only_request(r));
}
static void fixture_mco_modifier_transport(void) {
    ActivationRequest r;
    fixture_mco_request(&r);fixture_modified=TRUE;
    fixture_transport_roundtrip(&r,ACT_MAP_OVERVIEW_READ);
    CHECK(fixture_modified && activation_phase==ACT_IDLE);
    /* Modyfikator może pojawić się między post i odebraniem przez HWND. */
    fixture_mco_request(&r);fixture_modified=FALSE;fixture_transport_modifier_after_post=TRUE;
    fixture_transport_roundtrip(&r,ACT_MAP_OVERVIEW_READ);
    CHECK(fixture_modified && activation_phase==ACT_IDLE);
    fixture_transport_modifier_after_post=FALSE;
    unsigned before_calls=calls;ULONG_PTR before_token=activation_token;
    const size_t mixed_flags[]={offsetof(ActivationRequest,menu_action),offsetof(ActivationRequest,credits_back),
        offsetof(ActivationRequest,achievements_action),offsetof(ActivationRequest,create_action),
        offsetof(ActivationRequest,login_action),offsetof(ActivationRequest,profile_action),
        offsetof(ActivationRequest,settings_action),offsetof(ActivationRequest,load_game_action),
        offsetof(ActivationRequest,new_game_action),offsetof(ActivationRequest,recommended_action),
        offsetof(ActivationRequest,map_read_action),offsetof(ActivationRequest,map_content_category_action),
        offsetof(ActivationRequest,map_select_action),offsetof(ActivationRequest,map_panel_action),
        offsetof(ActivationRequest,map_start_action),offsetof(ActivationRequest,map_rules_action),offsetof(ActivationRequest,map_rules_control),offsetof(ActivationRequest,settings_input_action),
        offsetof(ActivationRequest,legal_action),offsetof(ActivationRequest,am_action)};
    for(unsigned i=0;i<sizeof(mixed_flags)/sizeof(mixed_flags[0]);++i) {
        fixture_mco_request(&r);*(BOOL *)((unsigned char *)&r+mixed_flags[i])=TRUE;
        CHECK(!mco_read_only_request(&r) && !post_activation(NULL,&r,GetTickCount()));
        CHECK(activation_phase==ACT_IDLE && calls==before_calls && activation_token==before_token);
    }
    for(unsigned bad=0;bad<6u;++bad) {
        fixture_mco_request(&r);
        if(bad==0)++r.map_read_serial;
        if(bad==1)mco_job.panel.loaded=FALSE;
        if(bad==2)mco_job.source.count=0;
        if(bad==3)mco_job.catalogue.count=MCO_CATEGORY_LIMIT+1u;
        if(bad==4)++r.map_owner;
        if(bad==5)r.entry_id=107u;
        CHECK(!mco_read_only_request(&r) && !post_activation(NULL,&r,GetTickCount()));
        CHECK(activation_phase==ACT_IDLE && calls==before_calls && activation_token==before_token);
    }
    /* Menu, MCC i MPCREAD zachowują zakaz modyfikatorów bez wyjątku MCO. */
    for(unsigned route=0;route<3u;++route) {
        if(route==0) {ZeroMemory(&r,sizeof(r));r.menu_action=TRUE;}
        if(route==1)fixture_mcc_request(&r,0u);
        if(route==2) {fixture_map_request(&r,MP_LIST,FALSE,FALSE);r.menu_action=FALSE;r.map_read_action=TRUE;r.entry_id=107u;}
        CHECK(!mco_read_only_request(&r) && !post_activation(NULL,&r,GetTickCount()));
        CHECK(activation_phase==ACT_IDLE && calls==before_calls && activation_token==before_token);
    }
    /* Poprawny predykat nie omija admission fokusu/pauzy/disabled ani300ms. */
    for(unsigned bad=0;bad<5u;++bad) {
        fixture_mco_request(&r);CHECK(mco_read_only_request(&r));
        if(bad==0)fixture_foreground=NULL;
        if(bad==1)fixture_ready=FALSE;
        if(bad==2)navigation_paused=1;
        if(bad==3)activation_disabled=1;
        CHECK(!post_activation(NULL,&r,GetTickCount()-(bad==4?300u:0u)));
        CHECK(activation_phase==ACT_IDLE && calls==before_calls && activation_token==before_token);
        fixture_foreground=activation_window;fixture_ready=TRUE;navigation_paused=activation_disabled=0;
    }
    /* Ten sam wyjątek na drugim globalnym site: stale/mixed MCO odmawia
     * przed fakecallback, a serial i wynik nadal konsumowane są tylko raz. */
    for(unsigned bad=0;bad<10u;++bad) {
        fixture_mco_request(&r);
        r.window=activation_window;r.thread=fixture_thread;r.generation=pause_generation;
        r.sent=GetTickCount();r.token=++activation_token;
        if(bad==0)++r.map_read_serial;
        if(bad==1)r.map_select_action=TRUE;
        if(bad==2)++r.generation;
        if(bad==3)navigation_paused=1;
        if(bad==4)fixture_ready=FALSE;
        if(bad==5)r.thread=0;
        if(bad==6)r.window=NULL;
        if(bad==7)r.sent-=500u;
        if(bad==8)activation_disabled=1;
        if(bad==9)mco_job.document.loaded=FALSE;
        activation_request=r;activation_result_code=0;activation_phase=ACT_QUEUED;
        direct_message(HC_ACTION,PM_REMOVE,r.token,0,activation_window);
        CHECK(activation_phase==ACT_DONE && calls==before_calls);
        direct_message(HC_ACTION,PM_REMOVE,r.token,0,activation_window);
        CHECK(calls==before_calls && poll_ok_activation()==ACT_EXPIRED && poll_ok_activation()==0);
        navigation_paused=activation_disabled=0;fixture_ready=TRUE;
    }
    fixture_modified=FALSE;SecureZeroMemory(&mco_job,sizeof(mco_job));SecureZeroMemory(&r,sizeof(r));
}
static void test_new_game_transport(void) {
    ActivationRequest request;
    fixture_transport_send=CreateEventW(NULL,FALSE,FALSE,NULL);
    fixture_transport_done=CreateEventW(NULL,FALSE,FALSE,NULL);
    fixture_transport_stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    CHECK(fixture_transport_send && fixture_transport_done && fixture_transport_stop);
    HANDLE worker=CreateThread(NULL,0,fixture_post_sender,NULL,0,NULL);
    CHECK(worker!=NULL);
    fixture_foreground=activation_window;activation_disabled=0;
    for(unsigned kind=NG_ANY;kind<=NG_CLOSE;++kind) {
        for(unsigned confirmed=0;confirmed<2;++confirmed) {
            for(unsigned skip=0;skip<2;++skip) {
                fixture_new_game_request(&request,kind,(BOOL)confirmed,(BYTE)skip);
                int result=!confirmed && (kind==NG_ANY || kind==NG_RECOMMENDED)?
                    ACT_CONFIRM_REQUIRED:ACT_MENU_DISPATCHED;
                fixture_transport_roundtrip(&request,result);
            }
        }
    }
    /* Wszystkie sześć indeksów scenariusza; wybór prezentacji może istnieć
     * albo być pusty. Nie utożsamiamy index z adresem wybranego scenariusza. */
    for(unsigned index=0;index<NR_SCENARIO_COUNT;++index) {
        for(unsigned selected=0;selected<2;++selected) {
            fixture_recommended_request(&request,NR_SELECT,index,(BOOL)(index&1u),
                                         (BYTE)(index&1u),(BOOL)selected);
            fixture_transport_roundtrip(&request,ACT_MENU_DISPATCHED);
        }
    }
    for(unsigned kind=NR_SKIP;kind<=NR_BACK;++kind) {
        for(unsigned confirmed=0;confirmed<2;++confirmed) {
            for(unsigned selected=0;selected<2;++selected) {
                fixture_recommended_request(&request,kind,0,(BOOL)confirmed,
                                             (BYTE)(confirmed^selected),(BOOL)selected);
                int result=kind==NR_PLAY && !selected?ACT_STATE_REJECTED:
                    !confirmed && (kind==NR_ANY || kind==NR_PLAY)?ACT_CONFIRM_REQUIRED:ACT_MENU_DISPATCHED;
                fixture_transport_roundtrip(&request,result);
            }
        }
    }
    for(unsigned kind=MP_LIST;kind<=MP_BACK;++kind) for(unsigned confirmed=0;confirmed<2;++confirmed)
        for(unsigned visible=0;visible<2;++visible) {
            fixture_map_request(&request,kind,(BOOL)confirmed,(BOOL)visible);
            fixture_transport_roundtrip(&request,kind==MP_BACK && !confirmed?ACT_STATE_REJECTED:ACT_MENU_DISPATCHED);
        }
    /* New read-only mailbox job keeps the same token/thread/pause protocol.
     * No caller-owned heap pointer crosses the transport. */
    fixture_map_request(&request,MP_LIST,FALSE,FALSE);
    request.menu_action=FALSE;request.map_read_action=TRUE;
    request.map_read_serial=(ULONG_PTR)0xABCDEFA012345678ULL;request.entry_id=107u;
    wcscpy(request.label,L"Odczyt nazw krajów");
    fixture_transport_roundtrip(&request,ACT_MAP_READ);
    request.map_read_action=FALSE;request.map_select_action=TRUE;request.entry_id=108u;
    wcscpy(request.label,L"Wybór kraju");
    fixture_transport_roundtrip(&request,ACT_MAP_SELECTED);
    fixture_transport_roundtrip(&request,ACT_MAP_SELECTION_UNCONFIRMED);
    fixture_mco_modifier_transport();
      for(unsigned kind=DME_DLC;kind<=DME_APPLY;++kind) {
        ZeroMemory(&request,sizeof(request));request.dlc_mods_action=TRUE;request.dlc_mods_kind=kind;request.menu_action=kind<DME_NAME;
        request.entry_id=MENU_ENTRY_MODS_ID;request.dlc_mods_main=21;request.dlc_mods_model=22;request.dlc_mods_window=23;
        request.dlc_mods_playset=24;request.dlc_mods_id=12;request.dlc_mods_target=25;request.dlc_mods_anchor=26;
        request.dlc_mods_text=27;request.dlc_mods_before=TRUE;request.settings_before_text[0]=L'x';
        wcscpy(request.label,L"Zestaw: akcja testowa");
          if(kind==DME_APPLY) {
              request.menu_action=TRUE;request.confirmed=TRUE;request.dlc_mods_apply_armed=1123;
              memset(request.dlc_mods_apply_digest,0xA3,32);
          }
          fixture_transport_roundtrip(&request,(kind==DME_NAME || kind==DME_SELECT)?ACT_CA_EDITED:ACT_MENU_DISPATCHED);
    }
    fixture_new_game_request(&request,NG_ANY,TRUE,1);
    unsigned previous_calls=calls;ULONG_PTR previous_token=activation_token;
    for(unsigned failure=0;failure<5;++failure) {
        if(failure==0) fixture_foreground=NULL;
        if(failure==1) fixture_ready=FALSE;
        if(failure==2) fixture_modified=TRUE;
        if(failure==3) navigation_paused=1;
        if(failure==4) activation_disabled=1;
        CHECK(!post_activation(NULL,&request,GetTickCount()));
        CHECK(activation_phase==ACT_IDLE && calls==previous_calls && activation_token==previous_token);
        fixture_foreground=activation_window;fixture_ready=TRUE;fixture_modified=FALSE;
        navigation_paused=0;activation_disabled=0;
    }
    CHECK(!post_activation(NULL,&request,GetTickCount()-300));
    CHECK(activation_phase==ACT_IDLE && calls==previous_calls && activation_token==previous_token);
    /* Only the matching single-use MCC permit may post a >300ms key. It
     * must enter HWND within500ms; two typed proofs can then exceed500ms
     * under the unchanged physical3s deadline. Duplicate messages still
     * reach exactly one substituted callback boundary. */
    for(unsigned delay=600u;delay<=900u;delay+=300u) {
        fixture_mcc_request(&request,600u);fixture_mcc_validation_delay=delay;
        unsigned before_commits=fixture_mcc_commits;
        fixture_transport_roundtrip(&request,ACT_MAP_CONTENT_CATEGORY);
        CHECK(fixture_mcc_commits==before_commits+1u && mcc_job.entry_phase==2);
        CHECK(mcc_job.post_authorized && !mcc_job.post_ready &&
              activation_request.map_content_key_tick==request.map_content_key_tick &&
              activation_request.sent-request.map_content_key_tick>=600u &&
              GetTickCount()-activation_request.sent>=delay);
        CHECK(!mcc_validation_authorized(&activation_request) && !mcc_validation_enter(&activation_request));
        CHECK(!post_activation(NULL,&request,request.map_content_key_tick));
    }
    fixture_mcc_request(&request,600u);fixture_mcc_validation_delay=MCC_INPUT_LIFETIME;
    unsigned before_commits=fixture_mcc_commits;
    fixture_transport_roundtrip(&request,ACT_EXPIRED);
    CHECK(fixture_mcc_commits==before_commits && mcc_job.entry_phase==2 &&
          !mcc_validation_authorized(&activation_request));
    fixture_mcc_validation_delay=0;
    for(unsigned bad=0;bad<6u;++bad) {
        fixture_mcc_request(&request,600u);
        DWORD physical_tick=request.map_content_key_tick;
        if(bad==0)++request.map_content_intent;
        if(bad==1)++physical_tick;
        if(bad==2)request.settings_action=TRUE;
        if(bad==3)++mcc_job.intent.generation;
        if(bad==4)mcc_job.intent.physical_tick=GetTickCount()-MCC_INPUT_LIFETIME;
        if(bad==5)request.map_game_lobby=mcc_job.document.vars.model=0;
        CHECK(!post_activation(NULL,&request,physical_tick) && activation_phase==ACT_IDLE);
    }
    fixture_mcc_request(&request,600u);
    request.window=activation_window;request.thread=fixture_thread;request.generation=pause_generation;
    request.sent=GetTickCount();request.token=activation_token+1u;mcc_job.post_authorized=1;
    CHECK(activation_freshness_reason(&request)==7u); /* no resident dequeue evidence */
    CHECK(mcc_validation_enter(&request));
    CHECK(activation_freshness_reason(&request)==0);
    mcc_job.intent.physical_tick=request.map_content_key_tick=GetTickCount()-MCC_INPUT_LIFETIME;
    CHECK(activation_freshness_reason(&request)==7u); /* old intent, fresh HWND mailbox */
    request.map_content_category_action=FALSE;
    request.sent=GetTickCount()-500u;
    CHECK(activation_freshness_reason(&request)==5u); /* generic500ms unchanged */
    /* A category whose actual mailbox is queued for500ms never reaches
     * validation. Wrong origin/mixed action also cannot create the resident
     * entered marker. Each message is consumed once, with no game call. */
    for(unsigned bad=0;bad<6u;++bad) {
        fixture_mcc_request(&request,0u);
        request.window=activation_window;request.thread=fixture_thread;request.generation=pause_generation;
        request.sent=GetTickCount();request.token=++activation_token;mcc_job.post_authorized=1;
        if(bad==0)request.sent-=500u;
        if(bad==1)request.settings_action=TRUE;
        if(bad==2)++request.map_content_intent;
        if(bad==3)++request.map_read_serial;
        if(bad==4)++request.map_owner;
        if(bad==5)++request.generation;
        activation_request=request;activation_result_code=0;activation_phase=ACT_QUEUED;
        unsigned before_calls=calls;
        direct_message(HC_ACTION,PM_REMOVE,request.token,0,activation_window);
        CHECK(calls==before_calls && activation_phase==ACT_DONE && !mcc_job.entry_phase);
        direct_message(HC_ACTION,PM_REMOVE,request.token,0,activation_window);
        CHECK(calls==before_calls && poll_ok_activation()==ACT_EXPIRED && poll_ok_activation()==0);
    }
    SecureZeroMemory(&mcc_job,sizeof(mcc_job));
    SecureZeroMemory(&request,sizeof(request));
    /* Usuwamy hak, gdy instalujący go worker nadal istnieje. Dopiero potem
     * kończymy nadawcę; żaden uchwyt haka nie przechodzi między wątkami. */
    stop_ok_activation();CHECK(!activation_hook && !ok_activation_pending());
    CHECK(SetEvent(fixture_transport_stop));
    CHECK(WaitForSingleObject(worker,2000)==WAIT_OBJECT_0 && CloseHandle(worker));
    CHECK(CloseHandle(fixture_transport_send));
    CHECK(CloseHandle(fixture_transport_done));
    CHECK(CloseHandle(fixture_transport_stop));
    fixture_transport_send=fixture_transport_done=fixture_transport_stop=NULL;
    fixture_foreground=NULL;
}
static void ptr_at(unsigned char *object,size_t offset,uintptr_t value) { memcpy(object+offset,&value,8); }
static void word_at(unsigned char *object,size_t offset,uint32_t value) { memcpy(object+offset,&value,4); }
static void test_credits_contexts(void) {
    unsigned char roots[2][0x200]={0},contexts[2][0x320]={0};
    Menu menu={0}; menu.found.tool_dialog_count=2;
    for(unsigned i=0;i<2;++i) {
        menu.found.tool_dialogs[i].parent=(uintptr_t)roots[i];
        ptr_at(roots[i],0xE0,(uintptr_t)contexts[i]); ptr_at(contexts[i],0xD8,(uintptr_t)roots[i]);
    }
    /* Both menu and Credits can use either enumerated context. The other
     * root is still checked for modal windows, focus and capture/drag. */
    for(unsigned active=0;active<2;++active) {
        unsigned other=1-active;
        menu.panel=(uintptr_t)roots[active];
        CHECK(credits_other_contexts(&menu,(uintptr_t)contexts[active]));
        const unsigned counts[5]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};
        const unsigned pointers[5]={0x118,0x120,0x130,0x148,0x150};
        for(unsigned i=0;i<5;++i) {
            word_at(contexts[other],counts[i],1); CHECK(!credits_other_contexts(&menu,(uintptr_t)contexts[active]));
            word_at(contexts[other],counts[i],0);
            ptr_at(contexts[other],pointers[i],123); CHECK(!credits_other_contexts(&menu,(uintptr_t)contexts[active]));
            ptr_at(contexts[other],pointers[i],0);
        }
    }
    CHECK(!credits_other_contexts(&menu,123));
    ptr_at(contexts[1],0xD8,(uintptr_t)roots[0]);
    CHECK(!credits_other_contexts(&menu,(uintptr_t)contexts[0]));
}
static void test_binding(void) {
    unsigned char row[0x200]={0},button[0x200]={0},table[96]={0},list[0x100]={0};
    unsigned char record[0x50]={0},model[0x60]={0},callback[0x60]={0};
    uintptr_t child=(uintptr_t)button;
    Tester tester={0}; OkBinding binding={0};
    unsigned char *image=VirtualAlloc(NULL,0x8450000u,MEM_RESERVE,PAGE_READWRITE);
    CHECK(image!=NULL);
    CHECK(VirtualAlloc(image+0x844E000u,0x1000,MEM_COMMIT,PAGE_READWRITE)!=NULL);
    CHECK(VirtualAlloc(image+0x6563000u,0x1000,MEM_COMMIT,PAGE_READWRITE)!=NULL);
    uintptr_t base=(uintptr_t)image;
    word_at(image,0x844E208u,1558); ptr_at(image,0x6563810u,base+0x311AB70u);
    ptr_at(button,0xF0,(uintptr_t)row); ptr_at(row,0xF8,(uintptr_t)&child); word_at(row,0x104,1);
    ptr_at(row,0x1B0,(uintptr_t)table); word_at(row,0x1BC,1);
    table[4]=1; ptr_at(table,8,base+0x75ED470u); ptr_at(table,16,(uintptr_t)list);
    ptr_at(list,0x90,(uintptr_t)record); word_at(list,0x9C,1);
    ptr_at(record,0,(uintptr_t)button); ptr_at(record,8,(uintptr_t)model);
    record[0x38]=1; word_at(record,0x40,1558);
    strcpy((char *)model,"OK"); model[15]=2; ptr_at(model,0x48,(uintptr_t)callback);
    ptr_at(callback,0,base+0x6563800u); ptr_at(callback,8,(uintptr_t)row);
    tester.window=(uintptr_t)row; tester.ok_button=(uintptr_t)button;
    CHECK(tester_model_binding(base,&tester,&binding));
    CHECK(binding.model==(uintptr_t)model && binding.callback==(uintptr_t)callback);
    record[0x38]=0; CHECK(!tester_model_binding(base,&tester,&binding)); record[0x38]=1;
    word_at(record,0x40,1557); CHECK(!tester_model_binding(base,&tester,&binding)); word_at(record,0x40,1558);
    model[15]=3; CHECK(!tester_model_binding(base,&tester,&binding)); model[15]=2;
    ptr_at(callback,8,(uintptr_t)button); CHECK(!tester_model_binding(base,&tester,&binding));
    ptr_at(callback,8,(uintptr_t)row); ptr_at(callback,0x48,(uintptr_t)row);
    CHECK(!tester_model_binding(base,&tester,&binding)); ptr_at(callback,0x48,0);
    memcpy(table+48,table,48); CHECK(!tester_model_binding(base,&tester,&binding)); ZeroMemory(table+48,48);
    uintptr_t indirect=(uintptr_t)list;
    ptr_at(table,8,(base+0x75ED470u)|1u); ptr_at(table,16,(uintptr_t)&indirect);
    CHECK(tester_model_binding(base,&tester,&binding));
    child=(uintptr_t)row; CHECK(!tester_model_binding(base,&tester,&binding));
    CHECK(VirtualFree(image,0,MEM_RELEASE));
}
static void test_menu_guards(void) {
    Menu menu={0}; MenuConfirmation confirmation={0}; uintptr_t button;
    menu.count=MENU_COUNT; menu.panel=123; menu.root_snapshot=TRUE;
    CHECK(menu_focus_known(&menu,0));
    CHECK(!menu_focus_known(&menu,999)); /* Fresh identity cannot be established. */
    for(unsigned id=0;id<MENU_COUNT;++id) {
        menu.order[id]=id; menu.found.buttons[id]=1; menu.found.button[id].address=200+id;
        CHECK(menu_entry_button(&menu,NULL,id,&button) && button==200+id);
    }
    for(unsigned id=10;id<=17;++id) CHECK(!menu_entry_button(&menu,NULL,id,&button));
    menu_confirmation_arm(&confirmation,&menu,3,L"Hostuj nową grę",5,1000);
    CHECK(menu_confirmation_matches(&confirmation,&menu,3,L"Hostuj nową grę",5,1001));
    CHECK(!menu_confirmation_matches(&confirmation,&menu,0,L"Hostuj nową grę",5,1001));
    CHECK(!menu_confirmation_matches(&confirmation,&menu,3,L"Inny podpis",5,1001));
    CHECK(!menu_confirmation_matches(&confirmation,&menu,3,L"Hostuj nową grę",6,1001));
    CHECK(!menu_confirmation_matches(&confirmation,&menu,3,L"Hostuj nową grę",5,6000));
    menu.chain[3][0].address=77;
    CHECK(!menu_confirmation_matches(&confirmation,&menu,3,L"Hostuj nową grę",5,1001));
    menu.chain[3][0].address=0; menu.found.button[3].address++;
    CHECK(!menu_confirmation_matches(&confirmation,&menu,3,L"Hostuj nową grę",5,1001));
    menu.found.button[3].address--; confirmation.valid=FALSE;
    CHECK(!menu_confirmation_matches(&confirmation,&menu,3,L"Hostuj nową grę",5,1001));
    menu_confirmation_arm(&confirmation,&menu,10,L"Wersja",5,1000); CHECK(!confirmation.valid);
    unsigned char group[32]={0},record[72]={0},callback[24]={0},table[24]={0}; unsigned total=0;
    ptr_at(group,0,(uintptr_t)record); word_at(group,8,1); word_at(group,12,1);
    ptr_at(record,64,(uintptr_t)callback); ptr_at(callback,0,(uintptr_t)table);
    ptr_at(table,16,(uintptr_t)&activation_fixture_call);
    CHECK(menu_action_list((uintptr_t)group,&total) && total==1);
    word_at(group,28,1); CHECK(menu_action_list((uintptr_t)group,&total)); /* Native idle end bound. */
    word_at(group,24,1); CHECK(!menu_action_list((uintptr_t)group,&total)); word_at(group,24,0);
    ptr_at(table,16,0); CHECK(!menu_action_list((uintptr_t)group,&total));
    ActivationRequest invalid={0}; OkBinding binding={0};
    CHECK(menu_checked_call(&invalid,&binding)==ACT_STATE_REJECTED);
    invalid.credits_back=TRUE;
    CHECK(menu_checked_call(&invalid,&binding)==ACT_STATE_REJECTED);
    CHECK(input_context_key(VK_ESCAPE,TRUE));
    CHECK(!input_context_key(VK_ESCAPE,FALSE));
    CHECK(input_context_key(VK_RETURN,TRUE));
    CHECK(input_context_key(VK_DOWN,TRUE));
    CHECK(input_context_key(VK_RETURN,FALSE));
    CHECK(!navigation_event(VK_ESCAPE,TRUE,FALSE,FALSE));
    CHECK(!navigation_event(VK_ESCAPE,TRUE,FALSE,TRUE)); /* Don't capture an existing native hold. */
    CHECK(!navigation_event(VK_ESCAPE,FALSE,TRUE,FALSE));
    CHECK(navigation_event(VK_ESCAPE,TRUE,FALSE,TRUE));
    CHECK(queue_count==1 && take_input()==NAV_BACK);
    CHECK(navigation_event(VK_ESCAPE,TRUE,FALSE,TRUE) && queue_count==0);
    CHECK(navigation_event(VK_ESCAPE,FALSE,TRUE,FALSE));
}
int main(void) {
    ActivationRequest invalid={0}; OkBinding invalid_binding={0};
    CHECK(ok_checked_call(&invalid,&invalid_binding)==ACT_STATE_REJECTED);
    CHECK(ca_checked_call(&invalid,&invalid_binding)==ACT_STATE_REJECTED);
    CHECK(lg_checked_call(&invalid,&invalid_binding)==ACT_STATE_REJECTED);
    CHECK(sp_checked_call(&invalid,&invalid_binding)==ACT_STATE_REJECTED);
    MenuActionBinding invalid_legal; invalid.legal_action=TRUE;
    CHECK(!menu_action_state(&invalid,&invalid_legal));
    invalid.legal_action=FALSE; invalid.login_action=TRUE; invalid.login_kind=LG_SUBMIT;
    CHECK(!menu_action_state(&invalid,&invalid_legal));
    invalid.login_action=FALSE; invalid.am_action=TRUE; invalid.entry_id=64;
    CHECK(!menu_action_state(&invalid,&invalid_legal));
    invalid.am_action=FALSE; invalid.profile_action=TRUE; invalid.profile_kind=SP_CREATE; invalid.confirmed=TRUE;
    CHECK(!menu_action_state(&invalid,&invalid_legal));
    unsigned char state[3]={0,0,1}; int32_t counts[20]={0};
    counts[1]=1; CHECK(ok_filter_measured(0x4000,state,counts));
    CHECK(!ok_filter_measured(0x4008,state,counts));
    CHECK(!ok_filter_measured(0x4002,state,counts));
    for(unsigned i=0;i<3;++i) { state[i]^=1; CHECK(!ok_filter_measured(0x4000,state,counts)); state[i]^=1; }
    for(unsigned i=0;i<20;++i) { counts[i]++; CHECK(!ok_filter_measured(0x4000,state,counts)); counts[i]--; }
    test_binding();
    test_credits_contexts();
    test_menu_guards();
    fixture_thread=GetCurrentThreadId(); activation_thread=fixture_thread;
    WNDCLASSW wc={0}; wc.lpfnWndProc=fixture_window_proc; wc.hInstance=GetModuleHandleW(NULL);
    wc.lpszClassName=L"EU5AccessOwnActivationFixture"; CHECK(RegisterClassW(&wc));
    activation_window=CreateWindowW(wc.lpszClassName,L"",0,0,0,0,0,HWND_MESSAGE,NULL,wc.hInstance,NULL);
    CHECK(activation_window!=NULL);
    activation_message=RegisterWindowMessageW(L"EU5Access.OwnActivationSelfTest.v1"); CHECK(activation_message);
    activation_hook=SetWindowsHookExW(WH_GETMESSAGE,activation_message_proc,NULL,fixture_thread);
    CHECK(activation_hook!=NULL);
    prepare_request(0);
    CHECK(activation_freshness_reason(&activation_request)==0);
    direct_message(HC_ACTION,PM_NOREMOVE,activation_request.token,0,activation_window);
    direct_message(HC_ACTION,PM_REMOVE,activation_request.token+1,0,activation_window);
    direct_message(HC_ACTION,PM_REMOVE,activation_request.token,1,activation_window);
    direct_message(HC_ACTION,PM_REMOVE,activation_request.token,0,NULL);
    CHECK(activation_phase==ACT_QUEUED && calls==0);
    HANDLE worker=CreateThread(NULL,0,sender,NULL,0,NULL); CHECK(worker!=NULL);
    CHECK(WaitForSingleObject(worker,2000)==WAIT_OBJECT_0); CloseHandle(worker);
    MSG message; unsigned drained=0;
    while(PeekMessageW(&message,NULL,0,0,PM_REMOVE)) { TranslateMessage(&message); DispatchMessageW(&message); ++drained; }
    CHECK(drained>=2 && calls==1 && poll_ok_activation()==ACT_OK && !ok_activation_pending());
    prepare_request(0); activation_request.menu_action=TRUE; activation_request.confirmed=TRUE;
    activation_request.entry_id=7; wcscpy(activation_request.label,L"Ustawienia");
    direct_message(HC_ACTION,PM_REMOVE,activation_request.token,0,activation_window);
    direct_message(HC_ACTION,PM_REMOVE,activation_request.token,0,activation_window);
    CHECK(calls==2 && poll_ok_activation()==ACT_MENU_DISPATCHED);
    prepare_request(0); activation_request.menu_action=TRUE; activation_request.credits_back=TRUE;
    activation_request.entry_id=16; wcscpy(activation_request.label,L"Wstecz");
    direct_message(HC_ACTION,PM_REMOVE,activation_request.token,0,activation_window);
    direct_message(HC_ACTION,PM_REMOVE,activation_request.token,0,activation_window);
    CHECK(calls==3 && poll_ok_activation()==ACT_MENU_DISPATCHED);
    prepare_request(0); activation_request.menu_action=TRUE; activation_request.profile_action=TRUE;
    activation_request.profile_kind=SP_CREATE; activation_request.confirmed=TRUE;
    activation_request.profile_window=1; activation_request.profile_model=2; activation_request.profile_digest[31]=0xA5;
    direct_message(HC_ACTION,PM_REMOVE,activation_request.token,0,activation_window);
    direct_message(HC_ACTION,PM_REMOVE,activation_request.token,0,activation_window);
    CHECK(calls==4 && poll_ok_activation()==ACT_MENU_DISPATCHED);
    prepare_request(0);activation_request.settings_input_action=TRUE;
    activation_request.settings_window=11;activation_request.settings_model=12;
    activation_request.settings_input_action_model=13;activation_request.settings_input_slot=1;
    activation_request.settings_input_type=0;activation_request.settings_input_present=TRUE;
    activation_request.settings_input_payload[15]=0xA6;activation_request.settings_input_digest[31]=0xB7;
    direct_message(HC_ACTION,PM_REMOVE,0,0,activation_window); /* Our capture wake owns no request. */
    CHECK(activation_phase==ACT_QUEUED && calls==4);
    direct_message(HC_ACTION,PM_REMOVE,activation_request.token,0,activation_window);
    direct_message(HC_ACTION,PM_REMOVE,activation_request.token,0,activation_window);
    CHECK(calls==5 && poll_ok_activation()==ACT_CA_EDITED);
    for(unsigned failure=0;failure<6;++failure) {
        prepare_request(failure==0?500:0);
        if(failure==1) navigation_paused=1;
        if(failure==2) ++pause_generation;
        if(failure==3) fixture_ready=FALSE;
        if(failure==4) fixture_modified=TRUE;
        if(failure==5) activation_disabled=1;
        const unsigned reason[6]={5,3,4,1,2,0};
        CHECK(activation_freshness_reason(&activation_request)==reason[failure]);
        direct_message(HC_ACTION,PM_REMOVE,activation_request.token,0,activation_window);
        CHECK(poll_ok_activation()==ACT_EXPIRED && calls==5);
        navigation_paused=0; fixture_ready=TRUE; fixture_modified=FALSE; activation_disabled=0;
    }
    prepare_request(500); ULONG_PTR late=activation_request.token;
    CHECK(poll_ok_activation()==ACT_EXPIRED);
    prepare_request(0);
    direct_message(HC_ACTION,PM_REMOVE,late,0,activation_window);
    CHECK(activation_phase==ACT_QUEUED && calls==5);
    stop_ok_activation();
    direct_message(HC_ACTION,PM_REMOVE,activation_request.token,0,activation_window);
    CHECK(calls==5 && !ok_activation_pending() && !activation_hook);
    test_new_game_transport();
    wait_map_read_activation(0);CHECK(activation_phase==ACT_IDLE && !ok_activation_pending());
    if(activation_read_completed) {CHECK(CloseHandle(activation_read_completed));activation_read_completed=NULL;}
    wait_map_read_activation(0); /* null/failure fallback, no request */
    DestroyWindow(activation_window); UnregisterClassW(wc.lpszClassName,wc.hInstance);
    printf("PASS: %u checks; OK model, menu/action guards, NG/NR payload copy and target-thread transport, exactly once, confirmation, pause/focus/stale messages; no EU5/NVDA.\n",(unsigned)checks);
    return 0;
}

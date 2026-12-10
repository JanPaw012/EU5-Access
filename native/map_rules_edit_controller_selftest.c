/* Production presentation with synthetic services only. No EU5, input hooks,
 * native events, setting mutations, private payloads or NVDA. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
enum {NAV_PREVIOUS=-1,NAV_NEXT=1,NAV_FIRST=-2,NAV_LAST=2,NAV_ACTIVATE=3,NAV_BACK=4,
      NAV_RIGHT=5,NAV_LEFT=6,NAV_TOGGLE=7,NAV_AREA_NEXT=8,NAV_AREA_PREV=9,INPUT_MODE_RULES=12};
enum {MRE_TAB=1,MRE_PREVIOUS,MRE_NEXT,ACT_MENU_DISPATCHED=7,ACT_OCCLUDED=3,ACT_DISABLED=9,ACT_FAULT=6,ACT_EXPIRED=4,INPUT_MODE_MAP=7};
typedef struct Speech {unsigned unused;} Speech;
typedef struct MrcRoot {unsigned identity,page_index;WCHAR tab_caption[3][256];} MrcRoot;
typedef struct MrcItem {
    unsigned index,position,choice_index;struct {int count;} choices;
    WCHAR name[256],value[256],details[4096];
} MrcItem;
typedef struct MrcDocument {MrcRoot root;MrcItem item[4];unsigned count;BOOL loaded;} MrcDocument;
enum {MRC_IRONMAN,MRC_ACHIEVEMENTS,MRC_SELECTED_PRESET,MRC_RESET,MRC_SAVE,MRC_DELETE,MRC_PRESET};
typedef struct MrcPanelItem {unsigned kind,index;WCHAR name[256],value[256];} MrcPanelItem;
typedef struct MrcPanel {MrcPanelItem item[8];unsigned count;BOOL loaded;} MrcPanel;
static MrcPanel live_panel;
static volatile LONG navigation_paused,pause_generation;
static BOOL focused,speech_ok,read_ok,post_ok,ack_ok,gate;
static unsigned messages,requests,reads,acks,kind,target,mode,gate_calls;
static int input;
static DWORD ticks,read_delay;
static DWORD speech_delay;
static void (*speech_hook)(void);
static DWORD last_input_tick;
static ULONG_PTR serial;
static MrcDocument live;
static WCHAR spoken[2048];
enum {MRE_READ_UNCONFIRMED=1,MRE_READ_BUSY};
static unsigned mre_read_failure;
static BOOL read_busy;
static BOOL blur_during_read;
static LONG pause_during_read;
#define GetTickCount() ticks
static BOOL own_window_foreground(void) {return focused;}
static void gate_input(BOOL ready) {++gate_calls;gate=ready && focused && !navigation_paused;if(!gate)input=0;}
static void gate_input_mode(BOOL ready,unsigned value) {mode=value;gate_input(ready);}
static int take_input(void) {int result=input;input=0;return result;}
static BOOL input_pending(void) {return input!=0;}
static BOOL ca_say(Speech *speech,const WCHAR *text) {
    (void)speech;++messages;wcsncpy(spoken,text,2047);spoken[2047]=0;
    ticks+=speech_delay;if(speech_hook)speech_hook();return speech_ok;
}
static BOOL mre_item_equal(const MrcItem *a,const MrcItem *b) {return !memcmp(a,b,sizeof(*a));}
static BOOL mre_document(ULONG_PTR owner,MrcDocument *out) {
    ++reads;ticks+=read_delay;if(!owner || !read_ok || !focused || navigation_paused)return FALSE;
    *out=live;return TRUE;
}
static BOOL mre_read(ULONG_PTR owner,const MrcRoot *root,const MrcItem *item,MrcItem *out) {
    ticks+=read_delay;pause_generation+=pause_during_read;
    if(blur_during_read)focused=FALSE;
    mre_read_failure=read_busy?MRE_READ_BUSY:MRE_READ_UNCONFIRMED;
    if(read_busy)return FALSE;
    ++reads;if(!owner || !read_ok || !focused || navigation_paused ||
       root->identity!=live.root.identity || root->page_index!=live.root.page_index || item->position>=live.count)return FALSE;
    *out=live.item[item->position];return TRUE;
}
static BOOL mre_panel_read(ULONG_PTR owner,const MrcRoot *root,const MrcPanel *previous,MrcPanel *out) {
    (void)previous;ticks+=read_delay;pause_generation+=pause_during_read;if(blur_during_read)focused=FALSE;
    mre_read_failure=read_busy?MRE_READ_BUSY:MRE_READ_UNCONFIRMED;
    if(read_busy || !owner || !read_ok || !focused || navigation_paused ||
       (root && (root->identity!=live.root.identity || root->page_index!=live.root.page_index)))return FALSE;
    *out=live_panel;return TRUE;
}
#ifdef MRP_UI_FIXTURE
#define EU5ACCESS_MAP_RULES_PANEL_ACTIVATION 1
#define MRE_PANEL_BASE 100u
enum {MRP_IRONMAN=1,MRP_RESET,MRP_OPEN_PRESET_MANAGER,MRP_DELETE_PRESET};
typedef struct MrpBinding {unsigned identity,kind,stamp;BOOL enabled;} MrpBinding;
typedef struct MrpJob {MrcPanel ack_panel;ULONG_PTR serial;unsigned kind;BOOL ack_panel_ready,native_fault,unchanged;} MrpJob;
static MrpJob mrp_fixture_job,*mrp_job=&mrp_fixture_job;
static struct {unsigned kind;} mre_job;
static BOOL panel_binding_ok=TRUE,panel_enabled=TRUE;
static unsigned panel_binding_stamp;
static DWORD panel_binding_delay;
static BOOL mrp_kind(unsigned value){return value>100u && value<=104u;}
static BOOL mrp_binding(const MrcRoot *root,unsigned value,MrpBinding *out) {
    ticks+=panel_binding_delay;
    if(!panel_binding_ok || !root || root->identity!=live.root.identity || !mrp_kind(value+100u))return FALSE;
    *out=(MrpBinding){root->identity,value,panel_binding_stamp,panel_enabled};return TRUE;
}
#endif
static BOOL request_mre_action(HMODULE self,ULONG_PTR owner,const MrcRoot *root,
    const MrcItem *item,unsigned action,unsigned tab,ULONG_PTR *token) {
    (void)self;++requests;kind=action;target=tab;
#ifdef MRP_UI_FIXTURE
    if(mrp_kind(action)) {
        if(!owner || !post_ok || !focused || navigation_paused || root->identity!=live.root.identity)return FALSE;
        *token=++serial;ZeroMemory(mrp_job,sizeof(*mrp_job));mrp_job->serial=serial;
        mrp_job->kind=action-100u;mre_job.kind=action;return TRUE;
    }
#endif
    if(!owner || !post_ok || !focused || navigation_paused || root->identity!=live.root.identity ||
       (action!=MRE_TAB && (!item || !mre_item_equal(item,&live.item[item->position]))))return FALSE;
    *token=++serial;return TRUE;
}
static BOOL mre_ack(ULONG_PTR token,MrcDocument *out) {
    ++acks;ticks+=read_delay;if(!token || token!=serial || !ack_ok || !focused || navigation_paused)return FALSE;
    *out=live;return TRUE;
}
#ifdef MRW_UI_FIXTURE
#define EU5ACCESS_MAP_RULES_PRESET_ACTIVATION 1
#include "map_rules_preset_admission.h"
enum {MRW_OPEN=1,MRW_CLOSE};
typedef struct MrwFixtureMap {unsigned identity;} MrwFixtureMap;
typedef struct MrwLayout {unsigned identity;BOOL shown;} MrwLayout;
typedef struct MrwSource {MrwFixtureMap map;MrwLayout layout;BOOL loaded;MrcRoot root;} MrwSource;
static struct {MrwFixtureMap document;} mgr_job;
static BOOL mrw_fixture_read_ok=TRUE,mrw_fixture_post_ok=TRUE,mrw_fixture_ack_ok;
static BOOL mrw_fixture_read_busy,mrw_fixture_admission_busy,mrw_fixture_admission_input;
static DWORD mrw_fixture_admission_delay;
static BOOL mrw_fixture_shown;
static BOOL mrw_fixture_parent_closed;
static LONG mrw_fixture_post_generation;
static unsigned mrw_fixture_requests,mrw_fixture_kind;
static ULONG_PTR mrw_fixture_serial;
static BOOL mre_root_current(const MrcRoot *a,const MrcRoot *b) {return !memcmp(a,b,sizeof(*a));}
static BOOL mrw_read(ULONG_PTR owner,const MrwFixtureMap *anchor,const MrwLayout *expected,MrwSource *out) {
    ticks+=read_delay;pause_generation+=pause_during_read;if(blur_during_read)focused=FALSE;
    mgr_view_busy=mrw_fixture_read_busy;if(mrw_fixture_read_busy)return FALSE;
    if(!owner || !mrw_fixture_read_ok || !focused || navigation_paused ||
       !anchor || anchor->identity!=live.root.identity || (expected && expected->identity!=live.root.identity))return FALSE;
    *out=(MrwSource){{live.root.identity},{live.root.identity,mrw_fixture_shown},TRUE,live.root};return TRUE;
}
static BOOL request_mrw_action(HMODULE self,ULONG_PTR owner,const MrwSource *expected,unsigned action,ULONG_PTR *token) {
    (void)self;++mrw_fixture_requests;mrw_fixture_kind=action;
    if(!owner || !mrw_fixture_post_ok || !expected || !expected->loaded || !focused || navigation_paused ||
       expected->layout.shown!=(action==MRW_CLOSE))return FALSE;
    *token=++mrw_fixture_serial;pause_generation+=mrw_fixture_post_generation;return TRUE;
}
static unsigned request_mrw_admission(HMODULE self,ULONG_PTR owner,const MrwSource *expected,
    unsigned action,ULONG_PTR *token,MrwAdmissionCurrent current,void *opaque) {
    ticks+=mrw_fixture_admission_delay;
    if(mrw_fixture_admission_input)input=NAV_NEXT;
    if(mrw_fixture_admission_busy)return MRW_ADMIT_BUSY;
    if(current && !current(opaque))return MRW_ADMIT_REFUSED;
    return request_mrw_action(self,owner,expected,action,token)?MRW_ADMIT_POSTED:MRW_ADMIT_REFUSED;
}
static BOOL mrw_parent_closed(ULONG_PTR owner,const MrwSource *anchor) {
    return owner && anchor && anchor->loaded && mrw_fixture_parent_closed &&
        !mrw_fixture_shown && focused && !navigation_paused;
}
static BOOL mrw_ack(ULONG_PTR token,MrwSource *out) {
    ticks+=read_delay;
    if(!token || token!=mrw_fixture_serial || !mrw_fixture_ack_ok || !focused || navigation_paused)return FALSE;
    *out=(MrwSource){{live.root.identity},{live.root.identity,mrw_fixture_shown},TRUE,live.root};return TRUE;
}
#endif
#include "map_rules_edit_controller.inc"
static unsigned checks,failures;
#define CHECK(x) do {++checks;if(!(x)){++failures;printf("FAIL line %u: %s\n",(unsigned)__LINE__,#x);}} while(0)
static Speech speech;
static void reset(void) {
    mre_ui.pending=FALSE;mre_ui_clear();ZeroMemory(&live,sizeof(live));
    live.loaded=TRUE;live.root.identity=71;live.root.page_index=0;live.count=3;
    ZeroMemory(&live_panel,sizeof(live_panel));live_panel.loaded=TRUE;live_panel.count=6;
    for(unsigned i=0;i<6u;++i){live_panel.item[i].kind=i;wcscpy(live_panel.item[i].name,L"Pozycja panelu");}
    wcscpy(live_panel.item[0].value,L"Wyłączone");
    wcscpy(live.root.tab_caption[0],L"Ogólne");wcscpy(live.root.tab_caption[1],L"Wieloosobowe");wcscpy(live.root.tab_caption[2],L"Dodatkowe");
    for(unsigned i=0;i<live.count;++i) {
        live.item[i].index=live.item[i].position=i;live.item[i].choices.count=3;
        wcscpy(live.item[i].name,L"Reguła");wcscpy(live.item[i].value,L"Obecna");wcscpy(live.item[i].details,L"Opis reguły.");
    }
    focused=speech_ok=read_ok=post_ok=TRUE;ack_ok=gate=FALSE;navigation_paused=pause_generation=0;
    blur_during_read=FALSE;pause_during_read=0;
    read_busy=FALSE;mre_read_failure=0;
    messages=requests=reads=acks=kind=target=mode=0;input=0;ticks=10000;read_delay=speech_delay=0;speech_hook=NULL;serial=0;spoken[0]=0;
    mre_ui_begin(17,&speech);CHECK(messages==1 && mre_ui.owner==17 && mre_ui.document->loaded);
    CHECK(wcsstr(spoken,L"Otworzono panel") && wcsstr(spoken,L"Ogólne"));
}
static int step(int action) {input=action;last_input_tick=ticks;int out=mre_ui_step(17,NULL,&speech);CHECK(input==0);return out;}
static void to_rules(void) {CHECK(!step(NAV_AREA_NEXT));CHECK(mre_ui.area==MRU_RULES);}
static void arm(void) {CHECK(!step(NAV_RIGHT));CHECK(!step(NAV_ACTIVATE));CHECK(mre_ui.confirmation);}
static void dispatch(void) {int result=ACT_MENU_DISPATCHED;CHECK(mre_ui_result(&result,&speech));CHECK(!result && !mre_ui.pending);}
static void test_reading_and_positions(void) {
    reset();unsigned before=messages;for(unsigned i=0;i<50;++i)CHECK(!step(0));CHECK(messages==before && !requests);
    CHECK(!step(NAV_NEXT));CHECK(mre_ui.tab==1 && live.root.page_index==0 && !requests);
    to_rules();CHECK(!step(NAV_LAST));CHECK(mre_ui.position[0]==2);
    CHECK(!step(NAV_ACTIVATE));CHECK(!wcscmp(spoken,L"Opis reguły.") && !requests);
    CHECK(!step(NAV_TOGGLE));CHECK(!requests);
    CHECK(!step(NAV_AREA_NEXT));CHECK(mre_ui.area==MRU_PANEL && !requests);
    CHECK(!step(NAV_AREA_NEXT));CHECK(mre_ui.area==MRU_RETURN);
    CHECK(step(NAV_ACTIVATE)==NAV_BACK && !requests);
    CHECK(!step(NAV_AREA_NEXT));CHECK(mre_ui.area==MRU_TABS && mre_ui.tab==1);
    to_rules();CHECK(mre_ui.position[0]==2 && !requests);
    CHECK(step(NAV_BACK)==NAV_BACK);
    CHECK(mode==INPUT_MODE_RULES && gate);
}
static void test_confirmation_and_ack(void) {
    reset();to_rules();CHECK(!step(NAV_RIGHT));CHECK(!requests && !mre_ui.confirmation);
    CHECK(!step(NAV_ACTIVATE));CHECK(mre_ui.confirmation && !requests);
    CHECK(!step(NAV_ACTIVATE));CHECK(requests==1 && kind==MRE_NEXT && mre_ui.pending && !mre_ui.confirmation);
    CHECK(!step(NAV_ACTIVATE));CHECK(requests==1 && !gate);
    dispatch();CHECK(mre_ui.awaiting);unsigned before=messages;
    CHECK(!step(0));CHECK(mre_ui.awaiting && messages==before);
    ack_ok=TRUE;live.item[0].choice_index=1;wcscpy(live.item[0].value,L"Nowa");ticks+=151;
    CHECK(!step(0));CHECK(!mre_ui.awaiting && !mre_ui.pending && requests==1 && messages==before+1);
    CHECK(wcsstr(spoken,L"Potwierdzono zmianę") && wcsstr(spoken,L"Nowa"));
    CHECK(!step(0));CHECK(requests==1);
    CHECK(!step(NAV_LEFT));CHECK(!step(NAV_ACTIVATE));CHECK(mre_ui.confirmation);
    CHECK(!step(NAV_BACK));CHECK(!mre_ui.confirmation && !mre_ui.direction && requests==1);
    CHECK(step(NAV_BACK)==NAV_BACK);
}
static void test_cancellation(void) {
    for(unsigned cause=0;cause<8;++cause) {
        reset();to_rules();arm();
        if(cause==0)CHECK(!step(NAV_NEXT));
        if(cause==1)CHECK(!step(NAV_AREA_NEXT));
        if(cause==2){mre_ui_invalidate();CHECK(!mre_ui.confirmation);}
        if(cause==3){ticks+=15000;CHECK(!step(NAV_ACTIVATE));CHECK(mre_ui.confirmation);}
        if(cause==4){live.item[0].choice_index=2;wcscpy(live.item[0].value,L"Zewnętrzna");CHECK(!step(NAV_ACTIVATE));}
        if(cause==5){read_ok=FALSE;CHECK(!step(NAV_ACTIVATE));}
        if(cause==6){++live.root.identity;CHECK(!step(NAV_ACTIVATE));}
        if(cause==7){speech_ok=FALSE;mre_ui_disarm();CHECK(!step(NAV_ACTIVATE));CHECK(!mre_ui.confirmation);}
        CHECK(!requests);
    }
}
static void test_tabs_and_timeout(void) {
    reset();CHECK(!step(NAV_NEXT));CHECK(!requests);CHECK(!step(NAV_ACTIVATE));
    CHECK(requests==1 && kind==MRE_TAB && target==1 && mre_ui.pending);
    dispatch();DWORD deadline=mre_ui.deadline;
    ticks=deadline;CHECK(!step(0));CHECK(!mre_ui.awaiting && mre_ui.cancelled && !mre_ui.document->loaded);
    unsigned before=messages;ack_ok=TRUE;live.root.page_index=1;
    for(unsigned i=0;i<50;++i)CHECK(!step(0));CHECK(messages==before && requests==1);
    CHECK(step(NAV_BACK)==NAV_BACK);
    reset();CHECK(!step(NAV_NEXT));CHECK(!step(NAV_ACTIVATE));mre_ui_invalidate();
    CHECK(mre_ui.pending && mre_ui.cancelled);
    MrcDocument *pin=mre_ui.document;mre_ui_clear();CHECK(mre_ui.pending && mre_ui.document==pin);
    dispatch();CHECK(!mre_ui.awaiting && mre_ui.cancelled && requests==1);
    mre_ui_clear();CHECK(!mre_ui.document && !mre_ui.owner);
}
static void test_refusal_and_late_ack(void) {
    reset();to_rules();post_ok=FALSE;arm();CHECK(!step(NAV_ACTIVATE));CHECK(!mre_ui.pending && !mre_ui.confirmation);
    reset();to_rules();arm();CHECK(!step(NAV_ACTIVATE));int result=ACT_OCCLUDED;
    CHECK(mre_ui_result(&result,&speech));CHECK(!result && !mre_ui.pending && !mre_ui.awaiting && wcsstr(spoken,L"zasłonięta"));
    reset();to_rules();arm();CHECK(!step(NAV_ACTIVATE));dispatch();
    ack_ok=TRUE;read_delay=8000;unsigned before=messages;CHECK(!step(0));
    CHECK(mre_ui.cancelled && !mre_ui.awaiting && messages==before+1 && !mre_ui.document->loaded);
    CHECK(wcsstr(spoken,L"limicie czasu") && !wcsstr(spoken,L"Potwierdzono zmianę"));
    CHECK(!step(0));CHECK(!mre_ui.awaiting && messages==before+1);
    reset();to_rules();live.item[0].choices.count=1;CHECK(!step(NAV_RIGHT));CHECK(!step(NAV_ACTIVATE));CHECK(!requests && !mre_ui.confirmation);
}
static void test_busy_read_keeps_context(void) {
    reset();to_rules();arm();read_busy=TRUE;unsigned before=messages;
    CHECK(!step(NAV_ACTIVATE));CHECK(mre_ui.document->loaded && !mre_ui.confirmation && !requests && messages==before+1);
    for(unsigned i=0;i<20u;++i)CHECK(!step(NAV_NEXT));
    CHECK(messages==before+1 && mre_ui.document->loaded && !requests && mre_ui.position[0]==0u);
    read_busy=FALSE;CHECK(!step(NAV_FIRST));CHECK(mre_ui.document->loaded && !mre_ui.busy_notice && !requests);
    CHECK(!step(NAV_ACTIVATE));CHECK(!wcscmp(spoken,L"Opis reguły."));
    ++live.root.identity;CHECK(!step(NAV_NEXT));CHECK(!mre_ui.document->loaded && !requests);
    reset();to_rules();arm();CHECK(!step(NAV_ACTIVATE));dispatch();ticks=mre_ui.deadline;
    before=messages;mre_ui_check_timeout(&speech);CHECK(!mre_ui.awaiting && !mre_ui.document->loaded && messages==before+1);
    mre_ui_check_timeout(&speech);CHECK(messages==before+1 && requests==1);
    reset();to_rules();before=messages;read_busy=TRUE;
    CHECK(!step(NAV_NEXT));CHECK(mre_ui.position[0]==0u && messages==before && mre_ui.document->loaded);
    CHECK(!step(NAV_AREA_NEXT));CHECK(mre_ui.area==MRU_RULES && messages==before);
    read_busy=FALSE;CHECK(!step(NAV_AREA_NEXT));CHECK(mre_ui.area==MRU_PANEL);
    CHECK(!step(NAV_AREA_NEXT));CHECK(mre_ui.area==MRU_RETURN);before=messages;read_busy=TRUE;
    CHECK(!step(NAV_AREA_PREV));CHECK(mre_ui.area==MRU_RETURN && messages==before);
    read_busy=FALSE;CHECK(!step(NAV_AREA_PREV));CHECK(mre_ui.area==MRU_PANEL);
    CHECK(!step(NAV_AREA_PREV));CHECK(mre_ui.area==MRU_RULES);
    CHECK(!step(NAV_ACTIVATE));before=messages;read_busy=TRUE;CHECK(!step(NAV_NEXT));CHECK(messages==before);
    read_busy=FALSE;last_input_tick=ticks-300u;input=NAV_ACTIVATE;
    CHECK(!mre_ui_step(17,NULL,&speech));CHECK(input==0 && messages==before && !requests);
}
static void test_waiting_pure_reads(void) {
    reset();to_rules();unsigned before=messages;read_busy=TRUE;
    CHECK(!step(NAV_NEXT));DWORD initial=mre_ui.read_tick;
    CHECK(mre_ui.read_action==NAV_NEXT && mre_ui.position[0]==0u && messages==before && !requests);
    ticks+=90u;CHECK(!step(0));CHECK(mre_ui.read_action==NAV_NEXT && mre_ui.read_tick==initial && messages==before);
    read_busy=FALSE;wcscpy(live.item[1].value,L"Świeża");ticks+=10u;
    CHECK(!step(0));CHECK(!mre_ui.read_action && mre_ui.position[0]==1u && messages==before+1u && wcsstr(spoken,L"Świeża"));
    CHECK(!step(0));CHECK(messages==before+1u && !requests);
    before=messages;read_busy=TRUE;CHECK(!step(NAV_ACTIVATE));initial=mre_ui.read_tick;
    CHECK(mre_ui.read_action==NAV_ACTIVATE && messages==before && !requests);
    ticks+=100u;read_busy=FALSE;wcscpy(live.item[1].details,L"Świeży opis.");
    CHECK(!step(0));CHECK(!wcscmp(spoken,L"Świeży opis.") && messages==before+1u && !mre_ui.read_action && !requests);
    CHECK(ticks-initial==100u);CHECK(!step(0));CHECK(messages==before+1u);
    reset();to_rules();read_busy=TRUE;CHECK(!step(NAV_NEXT));before=messages;
    initial=mre_ui.read_tick;ticks=initial+300u;read_busy=FALSE;
    CHECK(!step(0));CHECK(!mre_ui.read_action && mre_ui.position[0]==0u && messages==before && !requests);
    reset();to_rules();read_busy=TRUE;CHECK(!step(NAV_ACTIVATE));before=messages;
    read_busy=FALSE;CHECK(!step(NAV_LAST));CHECK(mre_ui.position[0]==2u && !mre_ui.read_action && messages==before+1u);
    CHECK(!step(0));CHECK(messages==before+1u && !requests); /* latest key replaces description */
    reset();CHECK(!step(NAV_AREA_NEXT));CHECK(mre_ui.area==MRU_RULES);
    CHECK(!step(NAV_AREA_NEXT));read_busy=TRUE;before=messages;CHECK(!step(NAV_AREA_PREV));
    CHECK(mre_ui.area==MRU_PANEL && mre_ui.read_action==NAV_AREA_PREV && messages==before);
    ticks+=100u;read_busy=FALSE;CHECK(!step(0));CHECK(mre_ui.area==MRU_RULES && !mre_ui.read_action && messages==before+1u);
    for(unsigned loss=0;loss<6u;++loss) {
        reset();to_rules();read_busy=TRUE;CHECK(!step(NAV_NEXT));before=messages;read_busy=FALSE;
        if(loss==0)mre_ui_invalidate();
        if(loss==1)focused=FALSE;
        if(loss==2)pause_generation+=2; /* paused and resumed between worker ticks */
        if(loss==3)mre_ui.position[0]=1u;
        if(loss==4)live.root.page_index=1u;
        if(loss==5)++live.root.identity;
        CHECK(!step(0));CHECK(!mre_ui.read_action && !requests);
        if(loss<4u)CHECK(messages==before);
        else CHECK(!mre_ui.document->loaded && messages==before+1u);
    }
    /* Validate the original intent again AFTER the complete source read. */
    for(unsigned race=0;race<3u;++race) {
        reset();to_rules();read_busy=TRUE;CHECK(!step(NAV_NEXT));before=messages;
        ticks+=250u;read_busy=FALSE;
        if(race==0)read_delay=50u;
        if(race==1)pause_during_read=2;
        if(race==2)blur_during_read=TRUE;
        CHECK(!step(0));CHECK(!mre_ui.read_action && mre_ui.position[0]==0u && messages==before && !requests);
    }
    /* BUSY must never defer a direction or either confirmation Enter. */
    reset();to_rules();read_busy=TRUE;before=messages;CHECK(!step(NAV_RIGHT));
    CHECK(!mre_ui.read_action && !mre_ui.direction && messages==before+1u && !requests);
    read_busy=FALSE;CHECK(!step(0));CHECK(!mre_ui.direction && !requests);
    reset();to_rules();arm();read_busy=TRUE;CHECK(!step(NAV_ACTIVATE));before=messages;
    CHECK(!mre_ui.read_action && !mre_ui.direction && !mre_ui.confirmation && !requests);
    read_busy=FALSE;CHECK(!step(0));CHECK(messages==before && !requests);
    reset();to_rules();read_busy=TRUE;CHECK(!step(NAV_NEXT));CHECK(step(NAV_BACK)==NAV_BACK);
    CHECK(!mre_ui.read_action && !requests);
}
static void test_readonly_panel(void) {
    reset();to_rules();CHECK(!step(NAV_AREA_NEXT));CHECK(mre_ui.area==MRU_PANEL && mre_ui.panel->loaded);
    CHECK(wcsstr(spoken,L"Ustawienia panelu") && wcsstr(spoken,L"Wyłączone"));
    CHECK(!step(NAV_LAST));CHECK(mre_ui.panel_position==5u && mre_ui.position[0]==0u);
    for(unsigned i=0;i<4u;++i)CHECK(!step(i==0u?NAV_LEFT:i==1u?NAV_RIGHT:NAV_ACTIVATE));
    CHECK(!requests && !mre_ui.direction && !mre_ui.confirmation);
    CHECK(!step(NAV_AREA_NEXT));CHECK(mre_ui.area==MRU_RETURN);
    CHECK(!step(NAV_AREA_NEXT));CHECK(mre_ui.area==MRU_TABS);
    to_rules();CHECK(!step(NAV_AREA_NEXT));CHECK(mre_ui.panel_position==5u);
    CHECK(!step(NAV_FIRST));unsigned before=messages;read_busy=TRUE;CHECK(!step(NAV_NEXT));
    CHECK(mre_ui.read_action==NAV_NEXT && mre_ui.panel_position==0u && messages==before && !requests);
    ticks+=100u;read_busy=FALSE;CHECK(!step(0));CHECK(mre_ui.panel_position==1u && messages==before+1u && !requests);
    ++live.root.identity;CHECK(!step(NAV_NEXT));CHECK(!mre_ui.panel->loaded && mre_ui.document->loaded && !requests);
    read_ok=TRUE;mre_ui.document->root=live.root;CHECK(!step(NAV_AREA_PREV));CHECK(mre_ui.area==MRU_RULES);
    CHECK(!step(NAV_ACTIVATE));CHECK(!wcscmp(spoken,L"Opis reguły."));
    CHECK(!step(NAV_AREA_NEXT));mre_ui_invalidate();CHECK(!mre_ui.panel->loaded && !mre_ui.read_action);
    CHECK(step(NAV_BACK)==NAV_BACK && !requests);
    reset();to_rules();read_ok=FALSE;CHECK(!step(NAV_AREA_NEXT));
    CHECK(mre_ui.area==MRU_PANEL && !mre_ui.panel->loaded && mre_ui.document->loaded);
    CHECK(!step(NAV_AREA_NEXT));CHECK(mre_ui.area==MRU_RETURN && step(NAV_ACTIVATE)==NAV_BACK && !requests);
}
/* Production outer Rules owner and inner reading controller together. */
#define EU5ACCESS_RULES_FULL_UI 1
typedef struct MapDocument {BOOL loaded;} MapDocument;
static BOOL mgr_view_busy;
static unsigned outer_state,outer_reads;
static unsigned mgr_current_state(ULONG_PTR owner){++outer_reads;return owner==17u?outer_state:0u;}
static unsigned mgr_result_state(ULONG_PTR owner){return mgr_current_state(owner);}
static BOOL request_mgr_action(HMODULE self,const MapDocument *doc,BOOL closing,ULONG_PTR *out) {
    (void)self;(void)doc;(void)closing;(void)out;++requests;return FALSE;
}
#include "map_rules_return_admission.h"
static unsigned close_admit_result,close_admit_reads,close_posts;
static DWORD close_admit_delay,close_post_tick;
static BOOL close_admit_input;
static unsigned request_mgr_close_admission(HMODULE self,ULONG_PTR owner,DWORD tick,
        ULONG_PTR *out,BOOL (*current)(void *),void *opaque) {
    (void)self;++close_admit_reads;*out=0;ticks+=close_admit_delay;
    if(close_admit_input)input=NAV_NEXT;
    if(owner!=17u || !current(opaque))return MGR_ADMIT_REFUSED;
    if(close_admit_result==MGR_ADMIT_BUSY)return MGR_ADMIT_BUSY;
    if(close_admit_result!=MGR_ADMIT_POSTED)return MGR_ADMIT_REFUSED;
    ++close_posts;close_post_tick=tick;*out=18u;return MGR_ADMIT_POSTED;
}
#include "map_rules_controller.inc"
static void test_return_admission(void) {
    for(unsigned entry=0;entry<2u;++entry) {
        reset();to_rules();MgrUi owner={0};owner.serial=17u;owner.open=owner.announced=TRUE;
        close_admit_reads=close_posts=close_admit_delay=0;close_admit_input=FALSE;
        close_admit_result=MGR_ADMIT_BUSY;outer_state=entry?2u:0u;mgr_view_busy=!entry;
        last_input_tick=ticks;DWORD original=ticks;input=NAV_BACK;
        CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(owner.close_waiting && !close_posts && !input && mgr_ui_read_polling(&owner));
        ticks+=100u;CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(owner.close_tick==original && !close_posts);
        close_admit_result=MGR_ADMIT_POSTED;outer_state=2u;mgr_view_busy=FALSE;
        ticks+=100u;CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(close_posts==1u && close_post_tick==original && owner.pending && owner.closing &&
            !owner.close_waiting && owner.serial==18u && !gate);
        CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(close_posts==1u);
    }
    for(unsigned loss=0;loss<10u;++loss) {
        reset();to_rules();MgrUi owner={0};owner.serial=17u;owner.open=owner.announced=TRUE;
        close_admit_reads=close_posts=close_admit_delay=0;close_admit_input=FALSE;
        close_admit_result=MGR_ADMIT_BUSY;outer_state=0u;mgr_view_busy=TRUE;
        last_input_tick=ticks;input=NAV_BACK;CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(owner.close_waiting);
        if(loss==0u)ticks+=300u;
        if(loss==1u)focused=FALSE;
        if(loss==2u)navigation_paused=TRUE;
        if(loss==3u)++pause_generation;
        if(loss==4u){++last_input_tick;input=NAV_NEXT;}
        if(loss==5u)++owner.serial;
        if(loss==6u)++mre_ui.panel_position;
        if(loss==7u)close_admit_delay=300u;
        if(loss==8u)close_admit_input=TRUE;
        if(loss==9u)close_admit_result=MGR_ADMIT_REFUSED;
        else close_admit_result=MGR_ADMIT_POSTED;
        outer_state=2u;mgr_view_busy=FALSE;
        CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(!owner.close_waiting && !close_posts && !owner.pending);
        unsigned attempts=close_admit_reads;close_admit_delay=0;close_admit_input=FALSE;
        focused=TRUE;navigation_paused=FALSE;input=0;
        CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(close_admit_reads==attempts && !close_posts);
    }
    reset();to_rules();arm();MgrUi owner={0};owner.serial=17u;owner.open=owner.announced=TRUE;
    close_posts=close_admit_reads=0;outer_state=0u;mgr_view_busy=TRUE;input=NAV_BACK;last_input_tick=ticks;
    CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(!owner.close_waiting && !close_posts &&
        !close_admit_reads && !mre_ui.confirmation && !mre_ui.direction);
    close_admit_result=MGR_ADMIT_REFUSED;close_admit_delay=0;close_admit_input=FALSE;
}
static void test_view_busy_retains_bounded_intent(void) {
    reset();to_rules();MgrUi owner={0};owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
    outer_state=2u;mgr_view_busy=FALSE;CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(gate);
    unsigned before=messages;arm();last_input_tick=ticks;input=NAV_ACTIVATE;
    outer_state=0u;mgr_view_busy=TRUE;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(gate && !input && messages==before+3u && !mre_ui.confirmation && !mre_ui.direction && !mre_ui.read_action && !requests);
    CHECK(wcsstr(spoken,L"Anulowano zamiar zmiany") && !wcsstr(spoken,L"Opis reguły"));
    ticks+=100u;CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(!input && !requests);
    outer_state=2u;mgr_view_busy=FALSE;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(!input && messages==before+3u && !requests); /* confirmation cannot become a delayed description */
    last_input_tick=ticks;input=NAV_ACTIVATE;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(!wcscmp(spoken,L"Opis reguły.") && !requests);
    before=messages;input=NAV_ACTIVATE;last_input_tick=ticks;outer_state=0u;mgr_view_busy=TRUE;
    ticks+=300u;CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(!input && !mre_ui.read_action && messages==before);
    outer_state=2u;mgr_view_busy=FALSE;CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(!input && messages==before && !requests);
    input=NAV_NEXT;last_input_tick=ticks;outer_state=0u;mgr_view_busy=FALSE;
    CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(!gate && !input && !requests);
    outer_state=2u;CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(!input && !requests);
    input=NAV_ACTIVATE;mgr_view_busy=TRUE;outer_state=0u;focused=FALSE;
    CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(!gate && !input);
    reset();to_rules();ZeroMemory(&owner,sizeof(owner));owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
    outer_state=2u;mgr_view_busy=FALSE;read_busy=TRUE;input=NAV_NEXT;last_input_tick=ticks;
    before=messages;CHECK(mgr_ui_step(&owner,NULL,&speech));DWORD initial=mre_ui.read_tick;
    CHECK(mre_ui.read_action==NAV_NEXT && mre_ui.position[0]==0u && messages==before);
    outer_state=0u;mgr_view_busy=TRUE;ticks+=100u;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(mre_ui.read_action==NAV_NEXT && mre_ui.read_tick==initial && messages==before);
    outer_state=2u;mgr_view_busy=FALSE;read_busy=FALSE;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(!mre_ui.read_action && mre_ui.position[0]==1u && messages==before+1u && !requests);
}
/* The user listens between Prawa, first Enter and second Enter. An idle
 * render update must not silently turn that first Enter into description.
 * Received keys, genuine source changes and the original TTL still revoke
 * authorization; no operation is replayed after BUSY. */
static void test_idle_busy_does_not_erase_variant_choice(void) {
    reset();to_rules();MgrUi owner={0};owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
    CHECK(!step(NAV_RIGHT));unsigned before=messages;
    outer_state=0u;mgr_view_busy=TRUE;
    for(unsigned i=0;i<3u;++i) {ticks+=70u;CHECK(mgr_ui_step(&owner,NULL,&speech));}
    CHECK(mre_ui.direction==MRE_NEXT && !mre_ui.confirmation && !requests && messages==before);
    outer_state=2u;mgr_view_busy=FALSE;last_input_tick=ticks;input=NAV_ACTIVATE;
    CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(mre_ui.confirmation && !requests && wcsstr(spoken,L"drugi Enter"));
    DWORD original=mre_ui.confirm_deadline;before=messages;
    outer_state=0u;mgr_view_busy=TRUE;ticks+=500u;
    CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(mre_ui.confirmation && mre_ui.confirm_deadline==original && messages==before && !requests);
    outer_state=2u;mgr_view_busy=FALSE;last_input_tick=ticks;input=NAV_ACTIVATE;
    CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(mre_ui.pending && requests==1u && kind==MRE_NEXT);

    reset();to_rules();CHECK(!step(NAV_RIGHT));
    wcscpy(live.item[0].value,L"Zmieniona wartość");
    CHECK(!step(NAV_ACTIVATE));
    CHECK(!mre_ui.direction && !mre_ui.confirmation && !requests && wcsstr(spoken,L"Zmieniła się bieżąca reguła"));
    CHECK(wcscmp(spoken,L"Opis reguły."));

    reset();to_rules();arm();ZeroMemory(&owner,sizeof(owner));owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
    original=mre_ui.confirm_deadline;outer_state=0u;mgr_view_busy=TRUE;ticks=original;
    CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(mre_ui.confirm_deadline==original && !requests);
    outer_state=2u;mgr_view_busy=FALSE;last_input_tick=ticks;input=NAV_ACTIVATE;
    CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(!requests && mre_ui.confirmation && mre_ui.confirm_deadline==ticks+15000u);
}
static void test_view_busy_first_read_intent(void) {
    static const int actions[]={NAV_NEXT,NAV_AREA_NEXT,NAV_ACTIVATE};
    for(unsigned a=0;a<sizeof(actions)/sizeof(actions[0]);++a) {
        reset();if(actions[a]!=NAV_AREA_NEXT)to_rules();
        MgrUi owner={0};owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
        outer_state=2u;mgr_view_busy=FALSE;CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(gate);
        unsigned before=messages,before_reads=reads,area=mre_ui.area;
        DWORD initial=ticks;LONG generation=pause_generation;
        last_input_tick=initial;input=actions[a];outer_state=0u;mgr_view_busy=TRUE;
        CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(!input && mre_ui.read_action==actions[a] && mre_ui.read_tick==initial &&
              mre_ui.read_generation==generation && mre_ui.area==area && mre_ui.position[0]==0u &&
              messages==before && reads==before_reads && !requests);
        for(unsigned retry=0;retry<2u;++retry) {
            ticks+=80u;CHECK(mgr_ui_step(&owner,NULL,&speech));
            CHECK(mre_ui.read_action==actions[a] && mre_ui.read_tick==initial &&
                  mre_ui.read_generation==generation && mre_ui.area==area && mre_ui.position[0]==0u &&
                  messages==before && reads==before_reads && !requests);
        }
        wcscpy(live.item[actions[a]==NAV_NEXT?1u:0u].value,L"Świeża wartość");
        wcscpy(live.item[0].details,L"Świeży opis z bieżącej reguły.");
        outer_state=2u;mgr_view_busy=FALSE;
        CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(!mre_ui.read_action && !input && reads>before_reads && messages==before+1u && !requests);
        if(actions[a]==NAV_NEXT)CHECK(mre_ui.area==MRU_RULES && mre_ui.position[0]==1u && wcsstr(spoken,L"Świeża wartość"));
        else if(actions[a]==NAV_AREA_NEXT)CHECK(mre_ui.area==MRU_RULES && mre_ui.position[0]==0u && wcsstr(spoken,L"Świeża wartość"));
        else CHECK(mre_ui.area==MRU_RULES && mre_ui.position[0]==0u && !wcscmp(spoken,L"Świeży opis z bieżącej reguły."));
        unsigned finished_reads=reads;
        for(unsigned idle=0;idle<3u;++idle)CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(messages==before+1u && reads==finished_reads && !requests);
    }
    /* Losing the original permission or source cannot turn a retained read
     * into a later action. None of these cases renews the original 300 ms. */
    for(unsigned loss=0;loss<8u;++loss) {
        reset();to_rules();MgrUi owner={0};owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
        outer_state=0u;mgr_view_busy=TRUE;input=NAV_NEXT;last_input_tick=ticks;
        unsigned before=messages;CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(mre_ui.read_action==NAV_NEXT && mre_ui.position[0]==0u && !input && messages==before && !requests);
        if(loss==0)ticks+=300u;
        if(loss==1)focused=FALSE;
        if(loss==2)navigation_paused=TRUE;
        if(loss==3)pause_generation+=2; /* Pause/resume between worker samples. */
        if(loss==4)mre_ui_invalidate();
        if(loss==5){outer_state=0u;mgr_view_busy=FALSE;} /* Permanent source refusal. */
        if(loss==6)++live.root.identity;
        if(loss==7){ticks+=250u;read_delay=50u;} /* Deadline during the complete live read. */
        if(loss<6u) {
            CHECK(mgr_ui_step(&owner,NULL,&speech));
            CHECK(!mre_ui.read_action && mre_ui.position[0]==0u && !requests);
        }
        focused=TRUE;navigation_paused=FALSE;outer_state=2u;mgr_view_busy=FALSE;
        CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(!mre_ui.read_action && mre_ui.position[0]==0u && !requests);
        unsigned after=messages;
        CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(messages==after && !requests);
        if(loss==0 || loss==3 || loss==4 || loss==7)CHECK(messages==before);
        if(loss==6)CHECK(!mre_ui.document->loaded && messages==before+1u);
    }
    /* A later physical key replaces the pending read under its own tick.
     * A non-read key cancels it and must not become a deferred native action. */
    reset();to_rules();MgrUi owner={0};owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
    outer_state=0u;mgr_view_busy=TRUE;input=NAV_NEXT;last_input_tick=ticks;
    unsigned before=messages;CHECK(mgr_ui_step(&owner,NULL,&speech));DWORD first=mre_ui.read_tick;
    ticks+=50u;input=NAV_LAST;last_input_tick=ticks;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(mre_ui.read_action==NAV_LAST && mre_ui.read_tick==first+50u && messages==before && !requests);
    outer_state=2u;mgr_view_busy=FALSE;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(mre_ui.position[0]==2u && !mre_ui.read_action && messages==before+1u && !requests);
    static const int native_keys[]={NAV_RIGHT,NAV_BACK};
    for(unsigned k=0;k<sizeof(native_keys)/sizeof(native_keys[0]);++k) {
        reset();to_rules();ZeroMemory(&owner,sizeof(owner));owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
        outer_state=0u;mgr_view_busy=TRUE;input=NAV_NEXT;last_input_tick=ticks;
        before=messages;CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(mre_ui.read_action==NAV_NEXT);
        ticks+=10u;input=native_keys[k];last_input_tick=ticks;CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(!input && !mre_ui.read_action && !mre_ui.direction && !mre_ui.confirmation &&
            messages==before && owner.close_waiting==(native_keys[k]==NAV_BACK) && !requests);
        unsigned after_refusal=messages;
        outer_state=2u;mgr_view_busy=FALSE;CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(mre_ui.position[0]==0u && messages==after_refusal+(native_keys[k]==NAV_BACK?1u:0u) &&
            !owner.close_waiting && !requests);
    }
    reset();CHECK(!step(NAV_NEXT));ZeroMemory(&owner,sizeof(owner));owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
    outer_state=0u;mgr_view_busy=TRUE;input=NAV_ACTIVATE;last_input_tick=ticks;before=messages;
    CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(!input && !mre_ui.read_action && !requests);
    outer_state=2u;mgr_view_busy=FALSE;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(mre_ui.tab==1u && live.root.page_index==0u && messages==before && !requests);
    /* Outer BUSY can also coincide with an inner native request or its ACK.
     * Queued pure reads must not be retained across either lifetime. */
    for(unsigned phase=0;phase<2u;++phase) {
        reset();to_rules();arm();CHECK(!step(NAV_ACTIVATE));CHECK(mre_ui.pending && requests==1u);
        if(phase)dispatch();
        ZeroMemory(&owner,sizeof(owner));owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
        outer_state=0u;mgr_view_busy=TRUE;input=NAV_NEXT;last_input_tick=ticks;before=messages;
        CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(!input && !mre_ui.read_action && mre_ui.position[0]==0u && messages==before && requests==1u);
        if(!phase)dispatch();
        live.item[0].choice_index=1u;wcscpy(live.item[0].value,L"Potwierdzona wartość");ack_ok=TRUE;
        outer_state=2u;mgr_view_busy=FALSE;CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(!mre_ui.pending && !mre_ui.awaiting && !mre_ui.read_action &&
              mre_ui.position[0]==0u && requests==1u && messages==before+1u &&
              wcsstr(spoken,L"Potwierdzono zmianę") && wcsstr(spoken,L"Potwierdzona wartość"));
        CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(mre_ui.position[0]==0u && messages==before+1u && requests==1u);
    }
}
static void test_view_busy_poll_schedule(void) {
    reset();to_rules();MgrUi owner={0};owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
    outer_state=2u;mgr_view_busy=FALSE;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(gate && !mgr_ui_read_polling(&owner));
    CHECK(!step(NAV_RIGHT));unsigned writes=gate_calls,before=messages;
    outer_state=0u;mgr_view_busy=TRUE;
    CHECK(mgr_ui_step(&owner,NULL,&speech));DWORD original=owner.busy_poll_tick;
    CHECK(owner.busy_poll_series && mgr_ui_read_polling(&owner) && !mre_ui.read_action);
    ticks+=299u;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(mgr_ui_read_polling(&owner) && owner.busy_poll_tick==original && gate_calls==writes);
    ++ticks;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(!mgr_ui_read_polling(&owner) && owner.busy_poll_series && owner.busy_poll_tick==original);
    ticks+=500u;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(!mgr_ui_read_polling(&owner) && owner.busy_poll_tick==original &&
        gate_calls==writes && messages==before && mre_ui.direction==MRE_NEXT && !requests);
    outer_state=2u;mgr_view_busy=FALSE;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(!owner.busy_poll_series && !mgr_ui_read_polling(&owner) && gate_calls==writes+1u && !requests);
    outer_state=0u;mgr_view_busy=TRUE;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(mgr_ui_read_polling(&owner) && owner.busy_poll_tick==ticks && owner.busy_poll_tick!=original);
    /* Every separate action/ACK/environment lifetime ends short polling;
     * the helper alone cannot grant input or make a stale series current. */
    for(unsigned loss=0;loss<8u;++loss) {
        reset();to_rules();ZeroMemory(&owner,sizeof(owner));
        owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
        outer_state=0u;mgr_view_busy=TRUE;CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(mgr_ui_read_polling(&owner));
        if(loss==0u)owner.pending=TRUE;
        if(loss==1u){owner.awaiting=TRUE;owner.deadline=ticks+1000u;}
        if(loss==2u)mre_ui.pending=TRUE;
        if(loss==3u){mre_ui.awaiting=TRUE;mre_ui.deadline=ticks+1000u;}
        if(loss==4u)focused=FALSE;
        if(loss==5u)navigation_paused=1;
        if(loss==6u){outer_state=0u;mgr_view_busy=FALSE;}
        if(loss==7u){outer_state=1u;mgr_view_busy=FALSE;}
        CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(!mgr_ui_read_polling(&owner) && !owner.busy_poll_series && !requests);
    }
    reset();to_rules();ZeroMemory(&owner,sizeof(owner));
    owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
    outer_state=0u;mgr_view_busy=TRUE;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(mgr_ui_read_polling(&owner));
    LONG generation=pause_generation;pause_generation++;
    CHECK(!mgr_ui_read_polling(&owner) && owner.busy_poll_tick==ticks);
    pause_generation=generation;owner.closing=TRUE;
    CHECK(!mgr_ui_read_polling(&owner));CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(!owner.busy_poll_series && !requests);
    /* The existing pure-key waiter remains governed by its ORIGINAL key
     * tick, independently of the shorter idle-poll scheduling budget. */
    reset();to_rules();ZeroMemory(&owner,sizeof(owner));
    owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
    outer_state=0u;mgr_view_busy=TRUE;last_input_tick=ticks;input=NAV_NEXT;
    CHECK(mgr_ui_step(&owner,NULL,&speech));original=mre_ui.read_tick;
    CHECK(mgr_ui_read_polling(&owner) && mre_ui.read_action==NAV_NEXT && !input);
    ticks+=300u;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(!mgr_ui_read_polling(&owner) && !mre_ui.read_action && !requests);
    outer_state=2u;mgr_view_busy=FALSE;CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(mre_ui.position[0]==0u && !requests && ticks==original+300u);
    /* A notice routed by owned Rules with mode0 has no queued Enter. The
     * normal hard-loss proof must run and revoke navigation, not dispatch. */
    input=0;gate=FALSE;outer_state=0u;mgr_view_busy=FALSE;
    unsigned sampled=outer_reads;before=requests;
    CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(outer_reads==sampled+1u && !gate && !input && requests==before &&
        !mre_ui.direction && !mre_ui.confirmation && !mre_ui.read_action);
}
int main(void) {
    test_reading_and_positions();test_confirmation_and_ack();test_cancellation();
    test_tabs_and_timeout();test_refusal_and_late_ack();test_busy_read_keeps_context();test_waiting_pure_reads();
    test_view_busy_retains_bounded_intent();test_view_busy_first_read_intent();test_idle_busy_does_not_erase_variant_choice();test_view_busy_poll_schedule();test_readonly_panel();test_return_admission();mre_ui.pending=FALSE;mre_ui_clear();
    printf("map_rules_edit_controller: %u checks, %u failures\n",checks,failures);return failures?1:0;
}

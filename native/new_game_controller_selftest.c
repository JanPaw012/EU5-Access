/* Bounded controller fixtures. No EU5, hooks, HWND, NVDA, setting write,
 * native callback, campaign or input capture. All services are local stubs. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#include <stdlib.h>
typedef struct Menu {uintptr_t panel;} Menu;
typedef struct Speech {int unused;} Speech;
enum {NG_ANY,NG_RECOMMENDED,NG_SKIP,NG_CLOSE,NG_TITLE,NG_BODY};
typedef struct NewGameLayout {uintptr_t window,panel,root,context,button[4],caption[4],title,body;} NewGameLayout;
typedef struct NewGameModel {
 uintptr_t address,panel,manager,data,records,record,skip_setting,skip_descriptor,skip_representation,skip_pointer;
 uint32_t type;int32_t record_count;unsigned skip_field;unsigned char showing,skip,skip_requirement;
} NewGameModel;
typedef struct NewGameItem {unsigned kind;} NewGameItem;
typedef struct NewGameDocument {NewGameLayout layout;NewGameModel model;NewGameItem item[6];unsigned count;BOOL loaded;} NewGameDocument;
enum {ACT_MENU_DISPATCHED=7,ACT_EXPIRED=4,ACT_OCCLUDED=3,ACT_DISABLED=9,ACT_FAULT=6};
enum {NAV_PREVIOUS=-1,NAV_NEXT=1,NAV_FIRST=-2,NAV_LAST=2,NAV_ACTIVATE=3,NAV_BACK=4,NAV_TOGGLE=7};
#define MAX_TESTER_SPEECH 2048u
#include "new_game_input.inc"
static NewGameDocument fresh;
static BOOL graph_ok,main_active,panel_active,loadable,snapshot_ok,binding_ok,surface_ok,other_contexts_ok;
static BOOL current_ok,foreground,modal,format_ok,say_ok,request_ok,hidden_ok,menu_ready,recommended_ready,any_ready,gate_open;
static DWORD ng_fixture_tick=10000,last_input_tick=10000;
static unsigned discoveries,loads,snapshots,requests,dispatched,messages,checks,request_kind,logs,gate_mode,any_probes;
static unsigned format_failed_kind;
static BOOL request_confirmed;
static int event;
static WCHAR last_speech[MAX_TESTER_SPEECH];
#define GetTickCount() ng_fixture_tick
static void gate_input(BOOL value) {gate_open=value;if(!value) event=0;}
static void gate_input_mode(BOOL value,unsigned mode) {gate_open=value;gate_mode=mode;if(!value) event=0;}
static BOOL own_window_foreground(void) {return foreground;}
static BOOL ca_say(Speech *s,const WCHAR *text) {(void)s;++messages;wcsncpy(last_speech,text,MAX_TESTER_SPEECH-1);last_speech[MAX_TESTER_SPEECH-1]=0;return say_ok;}
static void activation_log(const WCHAR *a,const void *b,const void *c,int d) {(void)a;(void)b;(void)c;(void)d;++logs;}
static BOOL ld_flags(uintptr_t view,uint32_t flags) {(void)view;return panel_active && flags==0x6020u;}
static BOOL ng_find_checked(const Menu *menu,uintptr_t *window,NewGameModel *model) {
 (void)menu;++discoveries;*window=0;memset(model,0,sizeof(*model));if(!graph_ok) return FALSE;
 *window=fresh.layout.window;*model=fresh.model;model->showing=(unsigned char)main_active;return TRUE;
}
static BOOL ng_hidden(const Menu *m,uintptr_t window,uintptr_t model) {
 (void)m;return hidden_ok && window==fresh.layout.window && model==fresh.model.address;
}
static BOOL lg_menu_return(const Menu *menu) {(void)menu;return menu_ready && foreground && !modal;}
static BOOL ng_snapshot(const Menu *m,uintptr_t window,NewGameLayout *layout,NewGameModel *model) {
 (void)m;++snapshots;memset(layout,0,sizeof(*layout));memset(model,0,sizeof(*model));
 if(!snapshot_ok || modal || !main_active || window!=fresh.layout.window) return FALSE;
 *layout=fresh.layout;*model=fresh.model;model->showing=1;return TRUE;
}
static BOOL nr_recognized(const Menu *m) {(void)m;return recommended_ready && !modal && foreground;}
static BOOL ng_any_recognized(const Menu *m) {(void)m;++any_probes;return any_ready && !modal && foreground;}
static BOOL ng_document_load(const Menu *m,uintptr_t window,NewGameDocument *doc) {
 (void)m;++loads;memset(doc,0,sizeof(*doc));if(!loadable || !main_active || window!=fresh.layout.window) return FALSE;
 *doc=fresh;return TRUE;
}
static BOOL ng_button_binding(const NewGameLayout *layout,const NewGameModel *model,unsigned index) {
 (void)layout;(void)model;return binding_ok && index<4;
}
static BOOL native_surface(const Menu *m,uintptr_t window,uintptr_t button,uintptr_t inner,uintptr_t *context,uintptr_t *root,uintptr_t *special) {
 (void)m;(void)window;(void)button;(void)inner;*context=fresh.layout.context;*root=fresh.layout.root;*special=0;
 return surface_ok && foreground && !modal;
}
static BOOL credits_other_contexts(const Menu *m,uintptr_t context) {(void)m;(void)context;return other_contexts_ok && !modal;}
static BOOL ng_document_current(const Menu *m,const NewGameDocument *doc) {
 (void)m;return current_ok && foreground && !modal && !memcmp(doc,&fresh,sizeof(fresh));
}
static BOOL ng_format(const NewGameDocument *doc,unsigned index,WCHAR *out) {
 out[0]=0;if(!format_ok || !doc->loaded || index>=doc->count || doc->item[index].kind==format_failed_kind) return FALSE;
 wcscpy(out,L"Synthetic public item");return TRUE;
}
static int take_input(void) {int result=event;event=0;return result;}
static int move_selection(int selection,int action,unsigned count) {
 if(action==NAV_FIRST) return 0;if(action==NAV_LAST) return (int)count-1;selection+=action;
 return selection<0?0:(unsigned)selection>=count?(int)count-1:selection;
}
static BOOL request_ng_action(HMODULE self,const Menu *menu,const NewGameDocument *doc,unsigned kind,BOOL confirmed,DWORD tick) {
 (void)self;(void)menu;(void)doc;(void)tick;++requests;request_kind=kind;request_confirmed=confirmed;
 if(!request_ok || !foreground || modal || !current_ok || ((kind==NG_ANY || kind==NG_RECOMMENDED) && !confirmed)) return FALSE;
 ++dispatched;return TRUE;
}
#include "new_game_controller.inc"
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}} while(0)
static void reset(void) {
 memset(&fresh,0,sizeof(fresh));fresh.loaded=TRUE;fresh.count=6;
 fresh.layout.window=1;fresh.layout.panel=2;fresh.layout.root=3;fresh.layout.context=4;fresh.layout.title=5;fresh.layout.body=6;
 for(unsigned i=0;i<4;++i) {fresh.layout.button[i]=10+i;fresh.layout.caption[i]=20+i;fresh.item[i+2].kind=i;}
 fresh.item[0].kind=NG_TITLE;fresh.item[1].kind=NG_BODY;
 fresh.model.address=30;fresh.model.panel=2;fresh.model.manager=31;fresh.model.data=32;fresh.model.records=33;
 fresh.model.record=34;fresh.model.type=409;fresh.model.record_count=1;fresh.model.showing=1;
 fresh.model.skip_setting=35;fresh.model.skip_descriptor=36;fresh.model.skip_representation=37;fresh.model.skip_field=0xE8;
 graph_ok=main_active=panel_active=loadable=snapshot_ok=binding_ok=surface_ok=other_contexts_ok=TRUE;
 current_ok=foreground=format_ok=say_ok=request_ok=TRUE;
 modal=hidden_ok=menu_ready=recommended_ready=any_ready=FALSE;gate_open=TRUE;ng_fixture_tick=last_input_tick=10000;
 discoveries=loads=snapshots=requests=dispatched=messages=logs=any_probes=0;event=0;last_speech[0]=0;
 request_kind=gate_mode=0;request_confirmed=FALSE;
 format_failed_kind=UINT32_MAX;
}
static void prepare(NewGameUi *ui,const Menu *menu,Speech *speech) {
 BOOL returned=TRUE;CHECK(ng_step(ui,NULL,menu,speech,&returned) && ui->announced && !returned && !gate_open && !requests);
}
static void awaiting(NewGameUi *ui,unsigned kind) {
 ui->pending=TRUE;ui->pending_kind=kind;int result=ACT_MENU_DISPATCHED;ng_result(ui,&result,NULL);
 CHECK(!result && !ui->pending && ui->awaiting &&
       ui->deadline==ng_fixture_tick+(kind==NG_ANY?180000u:5000u));
}
static void test_recommended_priority(const Menu *menu,Speech *speech) {
 NewGameUi ui={0};BOOL returned=TRUE;
 reset();prepare(&ui,menu,speech);ui.selection=2;
 CHECK(!ng_confirm(&ui,&fresh,NG_ANY,speech) && ui.confirmation && ui.document);
 unsigned prior_discoveries=discoveries,prior_loads=loads,prior_snapshots=snapshots;
 unsigned prior_messages=messages,prior_logs=logs;
 /* Main.showing nadal1, a stary graf powitania jest w pełni czytelny.
  * Świeżo rozpoznany panel rekomendacji musi mieć pierwszeństwo również
  * przed drugim Enterem, który w dawnym powitaniu aktywowałby NG_ANY. */
 CHECK(graph_ok && main_active && loadable && fresh.model.showing==1);
 recommended_ready=TRUE;event=NAV_ACTIVATE;
 CHECK(!ng_step(&ui,NULL,menu,speech,&returned) && !returned);
 CHECK(!ui.document && !ui.window && !ui.model && !ui.confirmation && !ui.pending && !ui.awaiting);
 CHECK(discoveries==prior_discoveries && loads==prior_loads && snapshots==prior_snapshots &&
       messages==prior_messages && logs==prior_logs && !requests && !dispatched);
 ng_clear(&ui);
}
static void test_unreadable_position(const Menu *menu,Speech *speech) {
 NewGameUi ui={0};BOOL returned=TRUE;
 reset();format_failed_kind=NG_TITLE;
 CHECK(ng_step(&ui,NULL,menu,speech,&returned) && ui.announced && ui.unreadable && !gate_open && !requests);
 CHECK(wcsstr(last_speech,L"Nie udało się odczytać")!=NULL);
 unsigned prior_messages=messages;
 CHECK(ng_step(&ui,NULL,menu,speech,&returned) && gate_open && ui.unreadable && messages==prior_messages && !requests);
 event=NAV_ACTIVATE;CHECK(ng_step(&ui,NULL,menu,speech,&returned) && ui.unreadable && !ui.pending && !ui.confirmation && !requests);
 CHECK(wcsstr(last_speech,L"Nie aktywowano nieodczytanej pozycji")!=NULL);
 event=NAV_TOGGLE;CHECK(ng_step(&ui,NULL,menu,speech,&returned) && !ui.pending && !requests);
 event=NAV_NEXT;CHECK(ng_step(&ui,NULL,menu,speech,&returned) && ui.selection==1 && !ui.unreadable &&
  !wcscmp(last_speech,L"Synthetic public item") && !requests);
 /* Również wejście na nieczytelną pozycję przez nawigację daje komunikat,
  * bez uzbrojenia potwierdzenia czy uruchomienia jej callbacku. */
 format_failed_kind=NG_ANY;event=NAV_NEXT;
 CHECK(ng_step(&ui,NULL,menu,speech,&returned) && ui.selection==2 && ui.unreadable && ui.announced && !requests);
 CHECK(wcsstr(last_speech,L"Nie udało się odczytać")!=NULL);
 event=NAV_ACTIVATE;CHECK(ng_step(&ui,NULL,menu,speech,&returned) && !ui.confirmation && !ui.pending && !requests);
 event=NAV_LAST;CHECK(ng_step(&ui,NULL,menu,speech,&returned) && ui.selection==5 && !ui.unreadable && !requests);
 event=NAV_ACTIVATE;CHECK(ng_step(&ui,NULL,menu,speech,&returned) && ui.pending && requests==1 && dispatched==1 && request_kind==NG_CLOSE);
 ng_clear(&ui);
 /* Escape nadal używa niezależnie sprawdzonego Close, także wtedy, gdy
  * bieżący nagłówek nie ma tekstu nadającego się do bezpiecznej mowy. */
 reset();format_failed_kind=NG_TITLE;
 CHECK(ng_step(&ui,NULL,menu,speech,&returned) && ui.unreadable && ui.announced);
 event=NAV_BACK;CHECK(ng_step(&ui,NULL,menu,speech,&returned) && ui.pending && requests==1 && request_kind==NG_CLOSE);
 ng_clear(&ui);
 /* Właściwy dokument nie obchodzi utraty powierzchni lub powiązania. */
 reset();format_failed_kind=NG_TITLE;binding_ok=FALSE;
 CHECK(ng_step(&ui,NULL,menu,speech,&returned) && !ui.announced && !gate_open && !requests);
 event=NAV_BACK;CHECK(ng_step(&ui,NULL,menu,speech,&returned) && !ui.pending && !requests);ng_clear(&ui);
}
static void test_forward_transition(const Menu *menu,Speech *speech) {
 NewGameUi ui={0};BOOL returned=TRUE;int result=0;
 reset();prepare(&ui,menu,speech);
 unsigned prior_discoveries=discoveries,prior_loads=loads,prior_snapshots=snapshots;
 ui.pending=TRUE;ui.pending_kind=NG_ANY;ui.confirmation=TRUE;
 /* Dawny graf może już nie istnieć przed odebraniem odpowiedzi transportu.
  * Pending nie odczytuje go ani nie uznaje gotowego lobby za ACK własnej akcji. */
 graph_ok=loadable=snapshot_ok=current_ok=main_active=FALSE;any_ready=TRUE;event=NAV_ACTIVATE;
 CHECK(ng_step(&ui,NULL,menu,speech,&returned) && ui.pending && !ui.awaiting && !gate_open && !event && !returned);
 CHECK(discoveries==prior_discoveries && loads==prior_loads && snapshots==prior_snapshots && !any_probes && !requests);
 ng_invalidate(&ui);CHECK(ui.pending && !ui.confirmation && ui.document && ui.window==1 && ui.model==30);
 ng_result(&ui,&result,speech);CHECK(!result && ui.pending && !ui.awaiting);
 any_ready=FALSE;awaiting(&ui,NG_ANY);DWORD dispatched_at=ng_fixture_tick;
 const DWORD before_timeout[3]={8000u,60000u,179999u};
 for(unsigned i=0;i<3;++i) {
  ng_fixture_tick=dispatched_at+before_timeout[i];event=NAV_ACTIVATE;
  CHECK(ng_step(&ui,NULL,menu,speech,&returned) && ui.awaiting && !ui.pending && !gate_open && !event && !returned);
  CHECK(discoveries==prior_discoveries && loads==prior_loads && snapshots==prior_snapshots && !requests && !logs);
 }
 CHECK(any_probes==3);ng_invalidate(&ui);CHECK(ui.awaiting && !ui.confirmation);
 any_ready=TRUE;modal=TRUE;
 CHECK(ng_step(&ui,NULL,menu,speech,&returned) && ui.awaiting && !logs && !returned);
 modal=FALSE;foreground=FALSE;
 CHECK(ng_step(&ui,NULL,menu,speech,&returned) && ui.awaiting && !logs && !returned);
 /* Świeży ACK jest niezależny od zniszczonego menu i zmienionych adresów
  * starego Main. To dowód odczytu kolejnego ekranu, nie powrotu do menu. */
 foreground=TRUE;fresh.layout.window=99;fresh.model.address=100;
 CHECK(!ng_step(&ui,NULL,menu,speech,&returned) && !returned && !gate_open && !ui.pending && !ui.awaiting);
 CHECK(!ui.window && !ui.model && !ui.document && logs==1 && !requests &&
       discoveries==prior_discoveries && loads==prior_loads && snapshots==prior_snapshots);
 CHECK(wcsstr(last_speech,L"ekran wyboru dowolnego kraju")!=NULL);
 unsigned prior_messages=messages;result=ACT_MENU_DISPATCHED;ng_result(&ui,&result,speech);
 CHECK(result==ACT_MENU_DISPATCHED && messages==prior_messages && logs==1);ng_clear(&ui);
 /* Zegar przechodzi przez DWORD wrap. Bez ACK dokładnie po180s kontroler
  * oddaje sterowanie latchowi workera, zamiast odkrywać dawny frontend.
  * Sam fixture nie uruchamia workera i nie dowodzi blokady szerokich skanów. */
 reset();prepare(&ui,menu,speech);ng_fixture_tick=UINT32_MAX-90000u;awaiting(&ui,NG_ANY);
 prior_discoveries=discoveries;prior_loads=loads;prior_snapshots=snapshots;
 graph_ok=loadable=snapshot_ok=current_ok=main_active=FALSE;
 DWORD deadline=ui.deadline;ng_fixture_tick=deadline-1u;event=NAV_ACTIVATE;
 CHECK(ng_step(&ui,NULL,menu,speech,&returned) && ui.awaiting && !returned && !gate_open && !event && !logs);
 CHECK(discoveries==prior_discoveries && loads==prior_loads && snapshots==prior_snapshots && !requests);
 prior_messages=messages;ng_fixture_tick=deadline;event=NAV_ACTIVATE;
 CHECK(!ng_step(&ui,NULL,menu,speech,&returned) && !returned && !gate_open && !event && !ui.awaiting && !ui.pending);
 CHECK(!ui.document && !ui.window && !ui.model && !logs && !requests && messages==prior_messages+1);
 CHECK(discoveries==prior_discoveries && loads==prior_loads && snapshots==prior_snapshots &&
       wcsstr(last_speech,L"Nie potwierdzono wyniku")!=NULL && wcsstr(last_speech,L"Nie ponawiam")!=NULL);
 result=0;ng_result(&ui,&result,speech);CHECK(messages==prior_messages+1 && !ui.awaiting && !ui.pending);ng_clear(&ui);
}
int main(void) {
 Menu menu={2};Speech speech={0};NewGameUi ui={0};BOOL returned=TRUE;
 /* Pending belongs to the outstanding transport even if its window state
  * changes; the result must be received before discovery can clear it. */
 reset();ui.window=1;ui.model=30;ui.pending=TRUE;ui.pending_kind=NG_CLOSE;event=NAV_LAST;
 CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && !gate_open && !returned && !discoveries && !loads && !requests && !event);
 CHECK(ui.pending && ui.window==1 && ui.model==30);ng_invalidate(&ui);CHECK(ui.pending && !ui.confirmation);
 int result=0;ng_result(&ui,&result,&speech);CHECK(ui.pending && !ui.awaiting);
 awaiting(&ui,NG_CLOSE);unsigned before=discoveries;
 CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && !returned && !gate_open && discoveries==before);
 hidden_ok=TRUE;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && !returned && !logs);
 fresh.model.address=99;menu_ready=TRUE;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && !returned && !logs);fresh.model.address=30;
 CHECK(!ng_step(&ui,NULL,&menu,&speech,&returned) && returned && !ui.window && logs==1 && !requests);
 /* A skip readback needs the exact Main owner graph and the same cached
  * setting, plus a fresh changed value. Representation relocation is valid. */
 reset();prepare(&ui,&menu,&speech);awaiting(&ui,NG_SKIP);
 CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.awaiting && !returned && !logs);
 fresh.model.skip=1;fresh.model.manager=99;
 CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.awaiting && !logs);fresh.model.manager=31;
 fresh.model.record=99;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.awaiting && !logs);fresh.model.record=34;
 fresh.model.type=410;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.awaiting && !logs);fresh.model.type=409;
 fresh.model.skip_setting=99;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.awaiting && !logs);fresh.model.skip_setting=35;
 fresh.layout.root=99;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.awaiting && !logs);fresh.layout.root=3;
 modal=TRUE;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.awaiting && !logs);modal=FALSE;
 fresh.model.skip_pointer=80;fresh.model.skip_representation=80;
 CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && !ui.awaiting && logs==1 && !requests && ui.document->model.skip==1);
 CHECK(wcsstr(last_speech,L"zapis tej preferencji")!=NULL);ng_clear(&ui);
 reset();prepare(&ui,&menu,&speech);NewGameModel changed=fresh.model;
 CHECK(ng_same_owner(&fresh.model,&changed));changed.data=99;CHECK(!ng_same_owner(&fresh.model,&changed));changed=fresh.model;
 changed.records=99;CHECK(!ng_same_owner(&fresh.model,&changed));changed=fresh.model;
 changed.record_count=2;CHECK(!ng_same_owner(&fresh.model,&changed));changed=fresh.model;
 changed.showing=0;CHECK(!ng_same_owner(&fresh.model,&changed));changed=fresh.model;
 changed.skip=1;changed.skip_pointer=80;changed.skip_representation=80;CHECK(ng_same_owner(&fresh.model,&changed));ng_clear(&ui);
 /* Route selection is read-only until the second Enter within15s. */
 reset();prepare(&ui,&menu,&speech);ui.selection=2;event=NAV_ACTIVATE;
 CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.confirmation && !ui.pending && !requests && ui.confirm_deadline==ng_fixture_tick+15000);
 ng_fixture_tick+=14999;event=NAV_ACTIVATE;
 CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.pending && !ui.confirmation && requests==1 && dispatched==1 && request_confirmed && request_kind==NG_ANY);
 awaiting(&ui,NG_ANY);CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.awaiting && !returned);
 any_ready=TRUE;CHECK(!ng_step(&ui,NULL,&menu,&speech,&returned) && !ui.window && !returned && logs==1);ng_clear(&ui);
 reset();prepare(&ui,&menu,&speech);ui.selection=3;event=NAV_ACTIVATE;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.confirmation && !requests);
 event=NAV_ACTIVATE;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && requests==1 && request_kind==NG_RECOMMENDED && request_confirmed);
 awaiting(&ui,NG_RECOMMENDED);recommended_ready=TRUE;modal=TRUE;
 CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.awaiting && !logs);modal=FALSE;
 CHECK(!ng_step(&ui,NULL,&menu,&speech,&returned) && !ui.window && logs==1);ng_clear(&ui);
 /* Changed data, changed layout, expiry, pause/focus invalidation and any
  * navigation cancel the original confirmation rather than dispatching. */
 reset();CHECK(!ng_confirm(&ui,&fresh,NG_ANY,&speech) && ui.confirmation);
 ng_fixture_tick=ui.confirm_deadline;CHECK(!ng_confirm(&ui,&fresh,NG_ANY,&speech) && ui.confirmation && !requests && ui.confirm_deadline==ng_fixture_tick+15000);ng_disarm(&ui);
 ng_fixture_tick=UINT32_MAX-10000u;CHECK(!ng_confirm(&ui,&fresh,NG_ANY,&speech));ng_fixture_tick+=14999u;
 CHECK(ng_confirm(&ui,&fresh,NG_ANY,&speech) && !ui.confirmation);ng_fixture_tick=10000;
 CHECK(!ng_confirm(&ui,&fresh,NG_ANY,&speech));fresh.layout.context=99;
 CHECK(!ng_confirm(&ui,&fresh,NG_ANY,&speech) && ui.confirm_layout.context==99);ng_disarm(&ui);fresh.layout.context=4;
 CHECK(!ng_confirm(&ui,&fresh,NG_ANY,&speech));fresh.model.record=99;
 CHECK(!ng_confirm(&ui,&fresh,NG_ANY,&speech) && ui.confirm_model.record==99);ng_disarm(&ui);fresh.model.record=34;
 CHECK(!ng_confirm(&ui,&fresh,NG_ANY,&speech));fresh.model.skip=1;
 CHECK(!ng_confirm(&ui,&fresh,NG_ANY,&speech) && ui.confirm_model.skip==1);ng_disarm(&ui);fresh.model.skip=0;
 CHECK(!ng_confirm(&ui,&fresh,NG_ANY,&speech));CHECK(!ng_confirm(&ui,&fresh,NG_RECOMMENDED,&speech) && ui.confirm_kind==NG_RECOMMENDED);ng_disarm(&ui);
 say_ok=FALSE;CHECK(!ng_confirm(&ui,&fresh,NG_ANY,&speech) && !ui.confirmation);say_ok=TRUE;ng_disarm(&ui);
 prepare(&ui,&menu,&speech);ui.selection=2;event=NAV_ACTIVATE;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.confirmation);
 event=NAV_NEXT;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.selection==3 && !ui.confirmation && !requests);
 event=NAV_ACTIVATE;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.confirmation);ng_invalidate(&ui);
 CHECK(!ui.confirmation && !ui.announced && !requests);prepare(&ui,&menu,&speech);
 event=NAV_ACTIVATE;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.confirmation && !requests);
 foreground=FALSE;event=NAV_ACTIVATE;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && !ui.confirmation && !gate_open && !requests && !event);
 foreground=TRUE;prepare(&ui,&menu,&speech);event=NAV_ACTIVATE;
 CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.confirmation && !requests);ng_clear(&ui);
 /* Read-only positions, Space on a route, model drift and occlusion never
  * issue a callback. The checkbox and Close use one explicit activation. */
 reset();prepare(&ui,&menu,&speech);event=NAV_ACTIVATE;
 CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && !requests && !ui.confirmation);
 ui.selection=2;event=NAV_TOGGLE;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && !requests && !ui.confirmation);
 event=NAV_ACTIVATE;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.confirmation);current_ok=FALSE;event=NAV_ACTIVATE;
 CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && !ui.confirmation && !gate_open && !requests);ng_clear(&ui);
 reset();prepare(&ui,&menu,&speech);modal=TRUE;event=NAV_ACTIVATE;
 CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && !gate_open && !requests && !event);ng_clear(&ui);
 reset();binding_ok=FALSE;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && !gate_open && !requests);ng_clear(&ui);
 reset();other_contexts_ok=FALSE;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && !gate_open && !requests);ng_clear(&ui);
 reset();prepare(&ui,&menu,&speech);ui.selection=4;event=NAV_TOGGLE;
 CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.pending && requests==1 && request_kind==NG_SKIP && !request_confirmed && gate_mode==INPUT_MODE_NEW_GAME);ng_clear(&ui);
 reset();prepare(&ui,&menu,&speech);event=NAV_BACK;
 CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.pending && requests==1 && request_kind==NG_CLOSE && !request_confirmed);ng_clear(&ui);
 reset();prepare(&ui,&menu,&speech);event=NAV_LAST;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && ui.selection==5 && !requests);
 request_ok=FALSE;event=NAV_ACTIVATE;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && !ui.pending && requests==1 && !dispatched);ng_clear(&ui);
 /* Errors and deadlines are reported once, without automatic retry. */
 const int errors[5]={ACT_EXPIRED,ACT_OCCLUDED,ACT_DISABLED,ACT_FAULT,5};
 for(unsigned i=0;i<5;++i) {reset();ui.pending=TRUE;ui.confirmation=TRUE;result=errors[i];ng_result(&ui,&result,&speech);CHECK(!result && !ui.pending && !ui.awaiting && !ui.confirmation && messages==1);ng_clear(&ui);}
 reset();ui.window=1;ui.model=30;awaiting(&ui,NG_CLOSE);ng_fixture_tick=ui.deadline;loadable=FALSE;
 CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && !ui.awaiting && !returned && !gate_open && !requests);ng_clear(&ui);
 reset();graph_ok=FALSE;CHECK(ng_step(&ui,NULL,&menu,&speech,&returned) && !gate_open && !loads && !requests);ng_clear(&ui);
 reset();graph_ok=FALSE;panel_active=FALSE;CHECK(!ng_step(&ui,NULL,&menu,&speech,&returned) && !loads && !requests);
 reset();main_active=FALSE;CHECK(!ng_step(&ui,NULL,&menu,&speech,&returned) && !loads && !requests);
 test_recommended_priority(&menu,&speech);
 test_unreadable_position(&menu,&speech);
 test_forward_transition(&menu,&speech);
 printf("NEW_GAME_CONTROLLER_SELFTEST checks=%u PASS; no EU5/native calls/hooks/capture\n",checks);return 0;
}

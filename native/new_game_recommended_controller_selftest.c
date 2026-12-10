/* Controller state only. No EU5, keyboard hook, HWND or native calls. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <string.h>
#define MAX_TESTER_SPEECH 2048
#define NR_SCENARIO_COUNT 6u
#include "new_game_input.inc"
enum {NR_SELECT,NR_SKIP,NR_ANY,NR_PLAY,NR_BACK,NR_TITLE,NR_NAME,NR_DESCRIPTION,NR_STYLE,NR_STYLE_DESCRIPTION};
enum {ACT_MENU_DISPATCHED=7,ACT_EXPIRED=4,ACT_OCCLUDED=3,ACT_DISABLED=9,ACT_FAULT=6};
enum {NAV_PREVIOUS=-1,NAV_NEXT=1,NAV_FIRST=-2,NAV_LAST=2,NAV_ACTIVATE=3,NAV_BACK=4,NAV_TOGGLE=7};
typedef struct Menu {int unused;} Menu;
typedef struct Speech {int unused;} Speech;
typedef struct NewGameRecommendedLayout {uintptr_t view,back,selected_name,context,root,button[NR_SCENARIO_COUNT];} NewGameRecommendedLayout;
typedef struct NewGameRecommendedScenario {uintptr_t address;uint32_t id;} NewGameRecommendedScenario;
typedef struct NewGameRecommendedModel {
 uintptr_t address,manager,selected,null_scenario,skip_setting,skip_descriptor,skip_representation,skip_pointer;
 unsigned selected_id,skip_field,skip_requirement,skip;int selected_index;
 NewGameRecommendedScenario scenario[6];
} NewGameRecommendedModel;
typedef struct NewGameRecommendedItem {unsigned kind,index;} NewGameRecommendedItem;
typedef struct NewGameRecommendedDocument {
 NewGameRecommendedLayout layout;NewGameRecommendedModel model;NewGameRecommendedItem item[16];unsigned count;BOOL loaded;
} NewGameRecommendedDocument;
static NewGameRecommendedModel live;
static NewGameRecommendedLayout live_layout;
static DWORD nr_fixture_tick=10000,last_input_tick;
static BOOL graph,loadable,binding,surface,foreground,hidden,ack_hidden,menu_ready,any_ready,play_ready,gate,request_ok;
static unsigned discoveries,loads,snapshots,requests,messages,checks,logs,any_probes,play_probes;static int event;
static unsigned formatted_count,formatted_kind,formatted_index,request_kind,request_index;
static unsigned format_failed_kind,rich_calls;
static BOOL rich_ok;
static uintptr_t formatted_selected,request_button;
static WCHAR last_speech[MAX_TESTER_SPEECH];
#define GetTickCount() nr_fixture_tick
static void gate_input(BOOL value) {gate=value;if(!value)event=0;}
static void gate_input_mode(BOOL value,unsigned mode) {(void)mode;gate=value;if(!value)event=0;}
static BOOL own_window_foreground(void) {return foreground;}
static BOOL ca_say(Speech *s,const WCHAR *t) {(void)s;++messages;wcsncpy(last_speech,t,MAX_TESTER_SPEECH-1);last_speech[MAX_TESTER_SPEECH-1]=0;return TRUE;}
static BOOL ca_widget_text(uintptr_t w,WCHAR *t,unsigned n,BOOL blank) {(void)w;(void)n;(void)blank;wcscpy(t,L"Synthetic country");return TRUE;}
/* Gramatykę markup sprawdzają testy content; tutaj dowodzimy wywołania
 * wspólnego parsera i odmowy potwierdzenia po jego negatywnym wyniku. */
static BOOL ng_plain_rich_text(WCHAR *t,unsigned n) {(void)t;(void)n;++rich_calls;return rich_ok;}
static void activation_log(const WCHAR *a,const void *b,const void *c,int d) {(void)a;(void)b;(void)c;(void)d;++logs;}
static BOOL nr_find_checked(const Menu *m,uintptr_t *v) {(void)m;++discoveries;*v=1;return graph;}
static BOOL ld_flags(uintptr_t v,uint32_t f) {(void)v;return hidden && f==0x6038;}
static BOOL nr_hidden(const Menu *m,uintptr_t v,uintptr_t a) {(void)m;return ack_hidden && v==1 && a==6;}
static BOOL lg_menu_return(const Menu *m) {(void)m;return menu_ready;}
static BOOL ng_any_recognized(const Menu *m) {(void)m;++any_probes;return any_ready;}
static BOOL ng_session_prepared(const Menu *m) {(void)m;++play_probes;return play_ready;}
static BOOL nr_snapshot(const Menu *m,uintptr_t v,NewGameRecommendedLayout *l,NewGameRecommendedModel *a) {
 (void)m;(void)v;++snapshots;if(!loadable)return FALSE;*l=live_layout;*a=live;return TRUE;
}
static BOOL nr_document_load(const Menu *m,uintptr_t v,NewGameRecommendedDocument *d) {
 ++loads;memset(d,0,sizeof(*d));if(!nr_snapshot(m,v,&d->layout,&d->model))return FALSE;
 d->loaded=TRUE;d->item[d->count++]=(NewGameRecommendedItem){NR_TITLE,0};
 for(unsigned i=0;i<6;++i)d->item[d->count++]=(NewGameRecommendedItem){NR_SELECT,i};
 if(live.selected){
  d->item[d->count++]=(NewGameRecommendedItem){NR_NAME,0};d->item[d->count++]=(NewGameRecommendedItem){NR_DESCRIPTION,0};
  d->item[d->count++]=(NewGameRecommendedItem){NR_STYLE,0};d->item[d->count++]=(NewGameRecommendedItem){NR_STYLE_DESCRIPTION,0};
  d->item[d->count++]=(NewGameRecommendedItem){NR_SKIP,0};
 }
 d->item[d->count++]=(NewGameRecommendedItem){NR_ANY,0};
 if(live.selected)d->item[d->count++]=(NewGameRecommendedItem){NR_PLAY,0};
 d->item[d->count++]=(NewGameRecommendedItem){NR_BACK,0};return TRUE;
}
static BOOL nr_document_current(const Menu *m,const NewGameRecommendedDocument *d) {
 (void)m;return loadable && !memcmp(&live,&d->model,sizeof(live)) && !memcmp(&live_layout,&d->layout,sizeof(live_layout));
}
static BOOL nr_button_binding(const NewGameRecommendedLayout *l,const NewGameRecommendedModel *m,unsigned k,unsigned i) {
 return binding && !memcmp(&live_layout,l,sizeof(live_layout)) && !memcmp(&live,m,sizeof(live)) &&
  k<=NR_BACK && (k==NR_SELECT?i<NR_SCENARIO_COUNT:i==0);
}
static BOOL native_surface(const Menu *m,uintptr_t v,uintptr_t b,uintptr_t i,uintptr_t *c,uintptr_t *r,uintptr_t *s) {
 (void)m;(void)v;(void)b;(void)i;*c=4;*r=5;*s=8;return surface;
}
static BOOL credits_other_contexts(const Menu *m,uintptr_t c) {(void)m;(void)c;return surface;}
static BOOL nr_format(const NewGameRecommendedDocument *d,unsigned i,WCHAR *t) {
 if(!d->loaded || i>=d->count || !nr_document_current(NULL,d) || d->item[i].kind==format_failed_kind)return FALSE;
 formatted_count=d->count;formatted_kind=d->item[i].kind;formatted_index=i;formatted_selected=d->model.selected;
 wcscpy(t,formatted_kind==NR_NAME?L"Synthetic selected country":
  formatted_kind==NR_DESCRIPTION?L"Synthetic country description":L"Pozycja");return TRUE;
}
static int take_input(void) {int a=event;event=0;return a;}
static int move_selection(int a,int b,unsigned n) {if(b==NAV_FIRST)return 0;if(b==NAV_LAST)return(int)n-1;a+=b;return a<0?0:(unsigned)a>=n?(int)n-1:a;}
static BOOL request_nr_action(HMODULE s,const Menu *m,const NewGameRecommendedDocument *d,unsigned k,unsigned i,BOOL c,DWORD t) {
 (void)s;(void)c;(void)t;++requests;request_kind=k;request_index=i;
 request_button=k==NR_SELECT && i<NR_SCENARIO_COUNT?d->layout.button[i]:0;
 return request_ok && nr_document_current(m,d);
}
#include "new_game_recommended_controller.inc"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#x);exit(1);}}while(0)
static void reset(void) {
 graph=loadable=binding=surface=foreground=request_ok=TRUE;hidden=ack_hidden=menu_ready=any_ready=play_ready=FALSE;
 gate=TRUE;event=0;requests=discoveries=loads=snapshots=messages=logs=any_probes=play_probes=0;
 nr_fixture_tick=10000;last_speech[0]=0;memset(&live,0,sizeof(live));
 memset(&live_layout,0,sizeof(live_layout));live_layout.view=1;live_layout.back=3;live_layout.selected_name=7;
 live_layout.context=4;live_layout.root=5;
 formatted_count=formatted_kind=formatted_index=request_kind=request_index=0;formatted_selected=request_button=0;
 format_failed_kind=UINT32_MAX;rich_calls=0;rich_ok=TRUE;
 live.address=6;live.manager=8;live.skip_setting=9;live.selected_index=-1;live.null_scenario=100;
 for(unsigned i=0;i<6;++i){live.scenario[i]=(NewGameRecommendedScenario){20+i,40+i};live_layout.button[i]=100+i;}
}
static void test_selection_inner_change(const Menu *menu,Speech *speech) {
 NewGameRecommendedUi ui={0};BOOL returned=TRUE;int result;
 reset();CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.announced && ui.document->count==9);
 event=NAV_NEXT;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.selection==1 && !requests);
 event=NAV_ACTIVATE;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.pending && requests==1 &&
  request_kind==NR_SELECT && request_index==0 && request_button==100);
 result=ACT_MENU_DISPATCHED;nr_result(&ui,&result,speech);
 CHECK(!result && ui.awaiting && nr_step(&ui,NULL,menu,speech,&returned) && ui.awaiting && !gate);
 /* Po wyborze natywny inner niewybranej karty znika, a wybrany inner ma
  * inny adres. SingleView i supplied Scenario pozostają tymi samymi modelami. */
 live.selected=20;live.selected_id=40;live.selected_index=0;live.null_scenario=0;live_layout.button[0]=200;
 CHECK(nr_step(&ui,NULL,menu,speech,&returned) && !ui.awaiting && !ui.pending && ui.selection==7 && !returned);
 CHECK(ui.document->loaded && ui.document->count==15 && ui.document->layout.button[0]==200 &&
  ui.document->model.address==6 && ui.document->model.scenario[0].address==20 &&
  ui.document->model.selected==20 && nr_document_current(menu,ui.document));
 CHECK(ui.announced && formatted_count==15 && formatted_index==7 && formatted_kind==NR_NAME &&
  formatted_selected==20 && logs==1 && requests==1 && !gate);
 event=NAV_NEXT;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.selection==8 &&
  formatted_kind==NR_DESCRIPTION && formatted_selected==20 && !wcscmp(last_speech,L"Synthetic country description") && requests==1);
 /* Kolejny wybór musi użyć bieżącego niewybranego inner drugiej karty,
  * a ACK przywraca inner pierwszej i wybiera nowy inner drugiej. */
 event=NAV_FIRST;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.selection==0);
 event=NAV_NEXT;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.selection==1);
 event=NAV_NEXT;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.selection==2);
 event=NAV_ACTIVATE;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.pending && requests==2 &&
  request_kind==NR_SELECT && request_index==1 && request_button==101);
 result=ACT_MENU_DISPATCHED;nr_result(&ui,&result,speech);CHECK(!result && ui.awaiting);
 live.selected=21;live.selected_id=41;live.selected_index=1;live_layout.button[0]=100;live_layout.button[1]=201;
 CHECK(nr_step(&ui,NULL,menu,speech,&returned) && !ui.awaiting && !ui.pending && ui.selection==7 && !returned);
 CHECK(ui.document->count==15 && ui.document->layout.button[0]==100 && ui.document->layout.button[1]==201 &&
  ui.document->model.selected==21 && ui.document->model.scenario[1].address==21 && nr_document_current(menu,ui.document));
 CHECK(formatted_count==15 && formatted_index==7 && formatted_kind==NR_NAME && formatted_selected==21 && logs==2 && requests==2);
 event=NAV_NEXT;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && formatted_kind==NR_DESCRIPTION &&
  formatted_selected==21 && requests==2);nr_clear(&ui);
}
static void test_unreadable_position(const Menu *menu,Speech *speech) {
 NewGameRecommendedUi ui={0};BOOL returned=TRUE;int result;
 reset();CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.announced);
 event=NAV_NEXT;nr_step(&ui,NULL,menu,speech,&returned);event=NAV_ACTIVATE;
 CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.pending && requests==1);
 result=ACT_MENU_DISPATCHED;nr_result(&ui,&result,speech);
 live.selected=20;live.selected_id=40;live.selected_index=0;live.null_scenario=0;live_layout.button[0]=200;
 format_failed_kind=NR_NAME;
 CHECK(nr_step(&ui,NULL,menu,speech,&returned) && !ui.awaiting && ui.selection==7 &&
  ui.document->count==15 && ui.announced && ui.unreadable && !gate && requests==1);
 CHECK(wcsstr(last_speech,L"Nie udało się odczytać")!=NULL);
 unsigned prior_messages=messages;
 CHECK(nr_step(&ui,NULL,menu,speech,&returned) && gate && ui.unreadable && messages==prior_messages && requests==1);
 event=NAV_ACTIVATE;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && !ui.pending && !ui.confirmation && requests==1);
 CHECK(wcsstr(last_speech,L"Nie aktywowano nieodczytanej pozycji")!=NULL);
 event=NAV_TOGGLE;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && !ui.pending && requests==1);
 event=NAV_NEXT;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.selection==8 && !ui.unreadable &&
  formatted_kind==NR_DESCRIPTION && !wcscmp(last_speech,L"Synthetic country description") && requests==1);
 event=NAV_PREVIOUS;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.selection==7 && ui.unreadable &&
  wcsstr(last_speech,L"Nie udało się odczytać")!=NULL && requests==1);
 event=NAV_LAST;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.document->item[ui.selection].kind==NR_BACK &&
  !ui.unreadable && requests==1);
 event=NAV_ACTIVATE;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.pending && requests==2 && request_kind==NR_BACK);
 nr_clear(&ui);
 reset();format_failed_kind=NR_TITLE;
 CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.announced && ui.unreadable && !requests);
 event=NAV_BACK;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.pending && requests==1 && request_kind==NR_BACK);nr_clear(&ui);
 reset();format_failed_kind=NR_TITLE;surface=FALSE;
 CHECK(nr_step(&ui,NULL,menu,speech,&returned) && !ui.announced && !gate && !requests);
 event=NAV_BACK;CHECK(nr_step(&ui,NULL,menu,speech,&returned) && !ui.pending && !requests);nr_clear(&ui);
 /* Graj nie odczytuje surowego kraju w potwierdzeniu. Nieznany markup
  * odrzuca zapowiedź i pozostawia potwierdzenie nieuzbrojone. */
 reset();live.selected=20;live.selected_id=40;live.selected_index=0;
 CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.document);
 prior_messages=messages;rich_ok=FALSE;
 CHECK(!nr_confirm(&ui,ui.document,NR_PLAY,0,speech) && !ui.confirmation && rich_calls==1 && messages==prior_messages+1 &&
  wcsstr(last_speech,L"Potwierdzenie rozpoczęcia nie zostało uzbrojone")!=NULL && !requests);
 rich_ok=TRUE;CHECK(!nr_confirm(&ui,ui.document,NR_PLAY,0,speech) && ui.confirmation && rich_calls==2 && messages==prior_messages+2 && !requests);
 nr_clear(&ui);
}
static void test_forward_transition(const Menu *menu,Speech *speech) {
 for(unsigned kind=NR_ANY;kind<=NR_PLAY;++kind) {
  NewGameRecommendedUi ui={0};BOOL returned=TRUE;int result=0;
  reset();live.selected=20;live.selected_id=40;live.selected_index=0;
  CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.announced && ui.document && !requests);
  unsigned prior_discoveries=discoveries,prior_loads=loads,prior_snapshots=snapshots;
  ui.pending=TRUE;ui.pending_kind=kind;ui.confirmation=TRUE;
  graph=loadable=FALSE;hidden=TRUE;any_ready=play_ready=TRUE;event=NAV_ACTIVATE;
  CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.pending && !ui.awaiting && !gate && !event && !returned);
  CHECK(discoveries==prior_discoveries && loads==prior_loads && snapshots==prior_snapshots && !any_probes && !play_probes && !requests);
  nr_invalidate(&ui);CHECK(ui.pending && !ui.confirmation && ui.view==1 && ui.model==6 && ui.document);
  nr_result(&ui,&result,speech);CHECK(!result && ui.pending && !ui.awaiting);
  any_ready=play_ready=FALSE;result=ACT_MENU_DISPATCHED;nr_result(&ui,&result,speech);
  CHECK(!result && !ui.pending && ui.awaiting && ui.deadline==nr_fixture_tick+180000u);
  DWORD dispatched_at=nr_fixture_tick;const DWORD before_timeout[3]={9000u,60000u,179999u};
  for(unsigned i=0;i<3;++i) {
   nr_fixture_tick=dispatched_at+before_timeout[i];event=NAV_ACTIVATE;
   CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.awaiting && !ui.pending && !gate && !event && !returned);
   CHECK(discoveries==prior_discoveries && loads==prior_loads && snapshots==prior_snapshots && !requests && !logs);
  }
  CHECK(kind==NR_ANY?(any_probes==3 && !play_probes):(play_probes==3 && !any_probes));
  nr_invalidate(&ui);CHECK(ui.awaiting && !ui.confirmation);
  /* Gotowy subsystem nie zastępuje proof lobby dla ANY. Analogicznie route
   * PLAY jest sprawdzany własnym helperem i nie ogłasza startu kampanii. */
  if(kind==NR_ANY)play_ready=TRUE;else any_ready=TRUE;
  CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.awaiting && !returned && !logs && !requests);
  if(kind==NR_ANY)any_ready=TRUE;else play_ready=TRUE;
  live.address=99;live.manager=100;live.selected=0;
  CHECK(!nr_step(&ui,NULL,menu,speech,&returned) && !returned && !gate && !ui.pending && !ui.awaiting);
  CHECK(!ui.document && !ui.view && !ui.model && logs==1 && !requests &&
        discoveries==prior_discoveries && loads==prior_loads && snapshots==prior_snapshots);
  CHECK(kind==NR_ANY?wcsstr(last_speech,L"ekran wyboru dowolnego kraju")!=NULL:
        wcsstr(last_speech,L"Rozpoczęcie kampanii nie zostało jeszcze potwierdzone")!=NULL);
  unsigned prior_messages=messages;result=ACT_MENU_DISPATCHED;nr_result(&ui,&result,speech);
  CHECK(result==ACT_MENU_DISPATCHED && messages==prior_messages && logs==1);nr_clear(&ui);
  /* Timeout po180s, także przy wrap DWORD, musi wyczyścić stary dokument
   * bez odczytu dawnego grafu i bez ponownej aktywacji. Dalszy latch/frontend
   * identity należy do workera; ten fixture nie uruchamia jego rediscovery. */
  reset();CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.document);
  nr_fixture_tick=UINT32_MAX-90000u;ui.pending=TRUE;ui.pending_kind=kind;
  result=ACT_MENU_DISPATCHED;nr_result(&ui,&result,speech);
  CHECK(!result && ui.awaiting && ui.deadline==nr_fixture_tick+180000u);
  prior_discoveries=discoveries;prior_loads=loads;prior_snapshots=snapshots;
  graph=loadable=FALSE;hidden=TRUE;DWORD deadline=ui.deadline;
  nr_fixture_tick=deadline-1u;event=NAV_ACTIVATE;
  CHECK(nr_step(&ui,NULL,menu,speech,&returned) && ui.awaiting && !returned && !gate && !event && !logs);
  CHECK(discoveries==prior_discoveries && loads==prior_loads && snapshots==prior_snapshots && !requests);
  prior_messages=messages;nr_fixture_tick=deadline;event=NAV_ACTIVATE;
  CHECK(!nr_step(&ui,NULL,menu,speech,&returned) && !returned && !gate && !event && !ui.awaiting && !ui.pending);
  CHECK(!ui.document && !ui.view && !ui.model && !logs && !requests && messages==prior_messages+1);
  CHECK(discoveries==prior_discoveries && loads==prior_loads && snapshots==prior_snapshots &&
        wcsstr(last_speech,L"Nie potwierdzono wyniku")!=NULL && wcsstr(last_speech,L"Nie ponawiam")!=NULL);
  result=0;nr_result(&ui,&result,speech);CHECK(messages==prior_messages+1 && !ui.awaiting && !ui.pending);nr_clear(&ui);
 }
}
int main(void) {
 Menu m={0};Speech s={0};NewGameRecommendedUi ui={0};BOOL returned;int result;
 reset();ui.pending=TRUE;ui.view=1;ui.model=6;CHECK(nr_step(&ui,NULL,&m,&s,&returned));CHECK(!gate && !discoveries && !loads);
 ui.pending_kind=NR_BACK;result=ACT_MENU_DISPATCHED;nr_result(&ui,&result,&s);CHECK(ui.awaiting && !ui.pending && !result);
 ack_hidden=TRUE;CHECK(nr_step(&ui,NULL,&m,&s,&returned) && !returned);menu_ready=TRUE;
 CHECK(!nr_step(&ui,NULL,&m,&s,&returned) && returned && !ui.view);
 reset();graph=FALSE;CHECK(nr_step(&ui,NULL,&m,&s,&returned) && !gate && !loads && !requests);nr_clear(&ui);
 reset();hidden=TRUE;CHECK(!nr_step(&ui,NULL,&m,&s,&returned) && !loads && !requests);
 reset();binding=FALSE;CHECK(nr_step(&ui,NULL,&m,&s,&returned) && !gate && !requests);nr_clear(&ui);
 reset();CHECK(nr_step(&ui,NULL,&m,&s,&returned) && ui.announced && !requests);
 event=NAV_NEXT;CHECK(nr_step(&ui,NULL,&m,&s,&returned) && ui.selection==1 && !live.selected && !requests);
 event=NAV_ACTIVATE;CHECK(nr_step(&ui,NULL,&m,&s,&returned) && ui.pending && requests==1 && ui.pending_kind==NR_SELECT);
 result=ACT_MENU_DISPATCHED;nr_result(&ui,&result,&s);CHECK(nr_step(&ui,NULL,&m,&s,&returned) && ui.awaiting && !gate);
 live.selected=20;live.selected_id=40;live.selected_index=0;live.null_scenario=0;CHECK(nr_step(&ui,NULL,&m,&s,&returned) && !ui.awaiting && ui.selection==7);
 CHECK(ui.document->model.selected==20 && requests==1);nr_clear(&ui);
 reset();nr_step(&ui,NULL,&m,&s,&returned);ui.awaiting=TRUE;ui.pending_kind=NR_SELECT;ui.pending_index=0;ui.deadline=nr_fixture_tick+5000;
 live.selected=20;live.selected_id=40;live.selected_index=0;live.manager=100;
 CHECK(nr_step(&ui,NULL,&m,&s,&returned) && ui.awaiting && !gate && !requests);nr_clear(&ui);
 reset();live.selected=20;live.selected_id=40;live.selected_index=0;nr_step(&ui,NULL,&m,&s,&returned);
 event=NAV_LAST;nr_step(&ui,NULL,&m,&s,&returned);event=NAV_PREVIOUS;nr_step(&ui,NULL,&m,&s,&returned);
 CHECK(ui.document->item[ui.selection].kind==NR_PLAY);event=NAV_ACTIVATE;nr_step(&ui,NULL,&m,&s,&returned);
 CHECK(ui.confirmation && !requests);event=NAV_ACTIVATE;nr_step(&ui,NULL,&m,&s,&returned);
 CHECK(ui.pending && requests==1 && ui.pending_kind==NR_PLAY);nr_clear(&ui);
 reset();live.selected=20;nr_step(&ui,NULL,&m,&s,&returned);CHECK(!nr_confirm(&ui,ui.document,NR_PLAY,0,&s) && ui.confirmation);
 nr_fixture_tick+=15000;CHECK(!nr_confirm(&ui,ui.document,NR_PLAY,0,&s) && ui.confirmation);CHECK(!requests);
 nr_invalidate(&ui);CHECK(!ui.confirmation && !ui.announced);nr_clear(&ui);
 /* Mouse/external changes cannot turn a remembered Back/Play position into
  * another action. New topology cancels queued activation and announces. */
 reset();nr_step(&ui,NULL,&m,&s,&returned);event=NAV_LAST;nr_step(&ui,NULL,&m,&s,&returned);
 CHECK(ui.document->item[ui.selection].kind==NR_BACK);live.selected=20;live.selected_id=40;live.selected_index=0;
 event=NAV_ACTIVATE;nr_step(&ui,NULL,&m,&s,&returned);
 CHECK(ui.document->item[ui.selection].kind==NR_BACK && !requests && !ui.pending);event=0;nr_clear(&ui);
 reset();live.selected=20;live.selected_id=40;live.selected_index=0;nr_step(&ui,NULL,&m,&s,&returned);
 event=NAV_LAST;nr_step(&ui,NULL,&m,&s,&returned);event=NAV_PREVIOUS;nr_step(&ui,NULL,&m,&s,&returned);
 CHECK(ui.document->item[ui.selection].kind==NR_PLAY);live.selected=0;live.selected_id=0;live.selected_index=-1;
 event=NAV_ACTIVATE;nr_step(&ui,NULL,&m,&s,&returned);
 CHECK(ui.selection==0 && !requests && !ui.pending && !ui.confirmation);event=0;nr_clear(&ui);
 reset();nr_step(&ui,NULL,&m,&s,&returned);CHECK(!nr_confirm(&ui,ui.document,NR_ANY,0,&s));
 event=NAV_NEXT;nr_step(&ui,NULL,&m,&s,&returned);CHECK(!ui.confirmation && !requests);nr_clear(&ui);
 reset();nr_step(&ui,NULL,&m,&s,&returned);ui.awaiting=TRUE;ui.pending_kind=NR_SELECT;ui.pending_index=0;ui.deadline=nr_fixture_tick-1;
 CHECK(nr_step(&ui,NULL,&m,&s,&returned) && !ui.awaiting && !requests);nr_clear(&ui);
 test_selection_inner_change(&m,&s);
 test_unreadable_position(&m,&s);
 test_forward_transition(&m,&s);
 printf("NEW_GAME_RECOMMENDED_CONTROLLER_SELFTEST checks=%u PASS; no EU5/native calls/hooks/capture\n",checks);return 0;
}

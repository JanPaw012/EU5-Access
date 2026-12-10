/* Bounded controller-state checks. No EU5, hook, HWND, NVDA or native call. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#include <stdlib.h>
typedef struct Menu { int unused; } Menu;
typedef struct Speech { int unused; } Speech;
typedef struct LoadGameLayout {uintptr_t view,inner,back,context,root;} LoadGameLayout;
typedef struct LoadGameModel {uintptr_t address,list;} LoadGameModel;
typedef struct LoadGameDocument {LoadGameLayout layout;LoadGameModel model;unsigned count;BOOL loaded;} LoadGameDocument;
enum {ACT_MENU_DISPATCHED=7,ACT_EXPIRED=4,ACT_OCCLUDED=3,ACT_DISABLED=9,ACT_FAULT=6};
enum {NAV_PREVIOUS=-1,NAV_NEXT=1,NAV_FIRST=-2,NAV_LAST=2,NAV_ACTIVATE=3,NAV_BACK=4};
#define MAX_TESTER_SPEECH 2048
static BOOL graph_ok,hidden,loadable,binding_ok,surface_ok,gate_open,ack_hidden,menu_ready;
static uintptr_t candidate;
static DWORD now=10000,last_input_tick;
static unsigned discoveries,loads,requests,messages,checks;
static int event;
#define GetTickCount() now
static void gate_input(BOOL value) {gate_open=value;}
static void gate_input_mode(BOOL value,unsigned mode) {(void)mode;gate_open=value;}
static BOOL own_window_foreground(void) {return TRUE;}
static BOOL ca_say(Speech *s,const WCHAR *text) {(void)s;(void)text;++messages;return TRUE;}
static void activation_log(const WCHAR *a,const void *b,const void *c,int d) {(void)a;(void)b;(void)c;(void)d;}
static BOOL ld_find_view_checked(const Menu *m,uintptr_t *out) {(void)m;++discoveries;*out=graph_ok?candidate:0;return graph_ok;}
static BOOL ld_flags(uintptr_t view,uint32_t flags) {(void)view;return hidden && flags==0x6038u;}
static BOOL ld_hidden(const Menu *m,uintptr_t v,uintptr_t a,uintptr_t l) {(void)m;(void)v;(void)a;(void)l;return ack_hidden;}
static BOOL lg_menu_return(const Menu *m) {(void)m;return menu_ready;}
static BOOL ld_document_load(const Menu *m,uintptr_t v,LoadGameDocument *d) {
 (void)m;++loads;memset(d,0,sizeof(*d));if(!loadable)return FALSE;
 d->layout=(LoadGameLayout){v,2,3,4,5};d->model=(LoadGameModel){6,7};d->count=2;d->loaded=TRUE;return TRUE;
}
static BOOL ld_document_current(const Menu *m,const LoadGameDocument *d) {(void)m;(void)d;return loadable;}
static BOOL ld_back_binding(const LoadGameLayout *l,const LoadGameModel *m) {(void)l;(void)m;return binding_ok;}
static BOOL native_surface(const Menu *m,uintptr_t v,uintptr_t b,uintptr_t i,uintptr_t *c,uintptr_t *r,uintptr_t *s) {
 (void)m;(void)v;(void)b;(void)i;*c=4;*r=5;*s=8;return surface_ok;
}
static BOOL credits_other_contexts(const Menu *m,uintptr_t c) {(void)m;(void)c;return surface_ok;}
static BOOL ld_format(const LoadGameDocument *d,unsigned n,WCHAR *out) {(void)d;(void)n;wcscpy(out,L"Pozycja");return TRUE;}
static int take_input(void) {int result=event;event=0;return result;}
static int move_selection(int a,int b,unsigned count) {if(b==NAV_FIRST)return 0;if(b==NAV_LAST)return (int)count-1;a+=b;return a<0?0:(unsigned)a>=count?(int)count-1:a;}
static BOOL request_ld_back(HMODULE s,const Menu *m,const LoadGameLayout *l,const LoadGameModel *d,DWORD t) {
 (void)s;(void)m;(void)l;(void)d;(void)t;++requests;return TRUE;
}
#include "load_game_controller.inc"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);exit(1);}}while(0)
static void reset(void) {
 graph_ok=loadable=binding_ok=surface_ok=TRUE;hidden=ack_hidden=menu_ready=FALSE;
 candidate=1;gate_open=TRUE;discoveries=loads=requests=messages=0;event=0;now=10000;
}
int main(void) {
 Menu menu={0};Speech speech={0};LoadGameUi ui={0};BOOL returned;
 reset();ui.pending=TRUE;ui.view=1;ui.model=6;ui.list=7;
 CHECK(ld_step(&ui,NULL,&menu,&speech,&returned));CHECK(!gate_open && !discoveries && !loads && !requests);
 CHECK(ui.pending && ui.view==1 && ui.model==6);int result=ACT_MENU_DISPATCHED;ld_result(&ui,&result,&speech);
 CHECK(!ui.pending && ui.awaiting && !result && ui.deadline==now+3000);
 CHECK(ld_step(&ui,NULL,&menu,&speech,&returned) && !gate_open && !returned && !discoveries);
 ack_hidden=TRUE;CHECK(ld_step(&ui,NULL,&menu,&speech,&returned) && !returned);
 menu_ready=TRUE;CHECK(!ld_step(&ui,NULL,&menu,&speech,&returned) && returned && !ui.view);
 reset();graph_ok=FALSE;CHECK(ld_step(&ui,NULL,&menu,&speech,&returned) && !gate_open && !returned && !loads);
 CHECK(!requests);ld_clear(&ui);
 reset();loadable=FALSE;CHECK(ld_step(&ui,NULL,&menu,&speech,&returned) && !gate_open && !returned && loads==1);
 CHECK(ui.view==1 && !requests);ld_clear(&ui);
 reset();binding_ok=FALSE;CHECK(ld_step(&ui,NULL,&menu,&speech,&returned) && !gate_open && !requests);ld_clear(&ui);
 reset();hidden=TRUE;CHECK(!ld_step(&ui,NULL,&menu,&speech,&returned) && !loads && !requests);
 reset();candidate=0;CHECK(!ld_step(&ui,NULL,&menu,&speech,&returned) && !loads && !requests);
 reset();CHECK(ld_step(&ui,NULL,&menu,&speech,&returned) && ui.announced && !gate_open);
 event=NAV_LAST;CHECK(ld_step(&ui,NULL,&menu,&speech,&returned) && ui.selection==1 && gate_open && !requests);
 event=NAV_ACTIVATE;CHECK(ld_step(&ui,NULL,&menu,&speech,&returned) && ui.pending && requests==1 && !gate_open);
 hidden=TRUE;CHECK(ld_step(&ui,NULL,&menu,&speech,&returned) && ui.pending && ui.view==1 && requests==1);
 CHECK(!gate_open);ld_clear(&ui);
 reset();ui.awaiting=TRUE;ui.view=1;ui.deadline=now-1;loadable=FALSE;
 CHECK(ld_step(&ui,NULL,&menu,&speech,&returned) && !ui.awaiting && !gate_open && !requests);ld_clear(&ui);
 printf("LOAD_GAME_CONTROLLER_SELFTEST checks=%u PASS; no EU5/native calls/hooks\n",checks);return 0;
}

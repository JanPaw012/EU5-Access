/* Pure controller fixture. No game, HWND, NVDA or native action. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
enum {MLE_RANDOM=100u,MLE_OBSERVER,MLE_CLEAR,MLE_KIND_END};
enum {ACT_MENU_DISPATCHED=7,ACT_EXPIRED=4,ACT_OCCLUDED=3,ACT_DISABLED=9,ACT_FAULT=6};
typedef struct MapDocument {unsigned root;} MapDocument;
typedef struct MpCountrySource {unsigned source;} MpCountrySource;
typedef struct Speech {unsigned calls;WCHAR last[1024];} Speech;
typedef struct MleSnapshot {unsigned root,source,selection,kind;struct {BOOL observer;} mode;} MleSnapshot;
static volatile LONG navigation_paused,pause_generation;
static DWORD clock_tick;
static BOOL focused=TRUE,snapshot_ok=TRUE,request_ok=TRUE,speech_ok=TRUE;
static unsigned checks,posts,reads,result_reads,result_state;
static DWORD result_cost;
typedef struct RdsScope {unsigned marker;} RdsScope;
static RdsScope source_scope;
static BOOL load_ok=TRUE,load_final_ok=TRUE;
static unsigned loads,finishes,load_invalidate;
static MleSnapshot current;
static BOOL input_gate;
#define GetTickCount() clock_tick
static BOOL own_window_foreground(void) {return focused;}
static RdsScope *rds_begin(void) {return &source_scope;}
static BOOL rds_finish(RdsScope *scope,BOOL provisional) {++finishes;return scope==&source_scope && provisional && load_final_ok;}
static BOOL mp_country_source_load(const MapDocument *d,MpCountrySource *out) {
    ++loads;out->source=current.source;
    if(load_invalidate==1u)focused=FALSE;
    if(load_invalidate==2u)++pause_generation;
    if(load_invalidate==3u)navigation_paused=1;
    return load_ok && d && d->root==current.root;
}
static void gate_input(BOOL on) {input_gate=on;}
static BOOL mle_kind(unsigned kind) {return kind>=MLE_RANDOM && kind<MLE_KIND_END;}
static BOOL ca_say(Speech *s,const WCHAR *text) {
    ++s->calls;wcsncpy(s->last,text,1023u);s->last[1023]=0;return speech_ok;
}
static BOOL mle_snapshot(const MapDocument *doc,const MpCountrySource *source,unsigned kind,MleSnapshot *out) {
    ++reads;ZeroMemory(out,sizeof(*out));
    if(!snapshot_ok || !doc || !source || doc->root!=current.root || source->source!=current.source)return FALSE;
    *out=current;out->kind=kind;return TRUE;
}
static BOOL request_mle_action(HMODULE self,const MpCountrySource *source,const MleSnapshot *proof,ULONG_PTR *serial) {
    (void)self;
    if(!request_ok || !focused || navigation_paused || !source || source->source!=proof->source ||
       proof->root!=current.root || proof->source!=current.source || proof->selection!=current.selection)return FALSE;
    ++posts;*serial=posts;return TRUE;
}
static unsigned mle_result_current(ULONG_PTR serial) {
    ++result_reads;clock_tick+=result_cost;return serial?result_state:0u;
}
#include "map_lobby_extra_controller.inc"
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#x);exit(1);}} while(0)
static MapDocument doc;
static MpCountrySource source;
static Speech speech;
static void reset(MleUi *ui) {
    if(ui->pending) {int result=ACT_EXPIRED;mle_ui_result(ui,&result,&speech);}
    mle_ui_clear(ui);clock_tick=1000u;focused=snapshot_ok=request_ok=speech_ok=TRUE;
    navigation_paused=pause_generation=0;checks+=0u;posts=reads=result_reads=result_state=result_cost=0u;
    current=(MleSnapshot){.root=1u,.source=2u,.selection=3u};doc.root=1u;source.source=2u;
    loads=finishes=load_invalidate=0u;load_ok=load_final_ok=TRUE;
    ZeroMemory(&speech,sizeof(speech));input_gate=TRUE;
}
static void arm(MleUi *ui,unsigned kind) {
    CHECK(mle_ui_activate(ui,NULL,&doc,&source,kind,&speech));CHECK(ui->armed && !posts && !ui->pending);
}
static void issue(MleUi *ui,unsigned kind) {
    arm(ui,kind);CHECK(mle_ui_activate(ui,NULL,&doc,&source,kind,&speech));
    CHECK(!ui->armed && ui->pending && !ui->awaiting && posts==1u && !input_gate);
}
int main(void) {
    MleUi ui={0};reset(&ui);
    CHECK(mle_ui_activate(&ui,NULL,&doc,NULL,MLE_RANDOM,&speech));
    CHECK(ui.armed && ui.owned_source && loads==1u && finishes==1u && !posts);
    CHECK(mle_ui_activate(&ui,NULL,&doc,NULL,MLE_RANDOM,&speech));
    CHECK(ui.pending && posts==1u && loads==1u && finishes==1u);
    mle_ui_clear(&ui);CHECK(ui.pending && ui.owned_source); /* No dangling transport input. */
    reset(&ui);CHECK(!ui.owned_source);
    for(unsigned bad=0;bad<5u;++bad) {
        reset(&ui);if(bad==0u)load_ok=FALSE;if(bad==1u)load_final_ok=FALSE;
        if(bad>=2u)load_invalidate=bad-1u;
        CHECK(mle_ui_activate(&ui,NULL,&doc,NULL,MLE_RANDOM,&speech));
        CHECK(!ui.armed && !ui.pending && !posts && loads==1u && finishes==1u);
        CHECK(ui.owned_source && !ui.owned_source->source);
    }
    for(unsigned kind=MLE_RANDOM;kind<MLE_KIND_END;++kind) {
        reset(&ui);issue(&ui,kind);unsigned before=reads;
        CHECK(!loads && !finishes && !ui.owned_source);
        CHECK(mle_ui_step(&ui,&speech) && ui.pending && reads==before && posts==1u);
        CHECK(!mle_ui_activate(&ui,NULL,&doc,&source,kind,&speech) && posts==1u);
        int result=ACT_MENU_DISPATCHED;CHECK(mle_ui_result(&ui,&result,&speech) && !result && ui.awaiting && !ui.pending);
        CHECK(mle_ui_step(&ui,&speech) && ui.awaiting && !ui.changed && posts==1u);
        result_state=1u;CHECK(mle_ui_step(&ui,&speech) && !ui.awaiting && ui.changed && posts==1u);
        CHECK(!mle_ui_step(&ui,&speech) && !ui.changed && posts==1u);
    }
    reset(&ui);arm(&ui,MLE_RANDOM);clock_tick=ui.confirm_deadline;
    CHECK(!mle_ui_step(&ui,&speech) && !ui.armed && !posts);
    CHECK(mle_ui_activate(&ui,NULL,&doc,&source,MLE_RANDOM,&speech) && ui.armed && !posts);
    reset(&ui);arm(&ui,MLE_RANDOM);++current.selection;
    CHECK(mle_ui_activate(&ui,NULL,&doc,&source,MLE_RANDOM,&speech) && ui.armed && !posts);
    CHECK(mle_ui_activate(&ui,NULL,&doc,&source,MLE_RANDOM,&speech) && posts==1u);
    for(unsigned bad=0;bad<5u;++bad) {
        reset(&ui);arm(&ui,MLE_OBSERVER);
        if(bad==0u)focused=FALSE;if(bad==1u)navigation_paused=1;
        if(bad==2u)++pause_generation;if(bad==3u)snapshot_ok=FALSE;if(bad==4u)request_ok=FALSE;
        if(bad<3u) {CHECK(!mle_ui_step(&ui,&speech) && !ui.armed && !posts);continue;}
        CHECK(mle_ui_activate(&ui,NULL,&doc,&source,MLE_OBSERVER,&speech) && !ui.pending && !posts);
        CHECK(!ui.armed);
    }
    reset(&ui);issue(&ui,MLE_CLEAR);focused=FALSE;
    CHECK(mle_ui_step(&ui,&speech) && ui.pending && ui.cancelled);
    mle_ui_clear(&ui);CHECK(ui.pending && ui.confirmation);
    focused=TRUE;int result=ACT_MENU_DISPATCHED;
    CHECK(mle_ui_result(&ui,&result,&speech) && !result && !ui.pending && !ui.awaiting && posts==1u);
    reset(&ui);issue(&ui,MLE_RANDOM);result=ACT_MENU_DISPATCHED;mle_ui_result(&ui,&result,&speech);
    clock_tick=ui.deadline;result_state=1u;
    CHECK(mle_ui_step(&ui,&speech) && !ui.awaiting && !ui.changed && !result_reads && posts==1u);
    reset(&ui);issue(&ui,MLE_RANDOM);result=ACT_MENU_DISPATCHED;mle_ui_result(&ui,&result,&speech);
    clock_tick=ui.deadline-1u;result_state=1u;result_cost=1u;
    CHECK(mle_ui_step(&ui,&speech) && !ui.awaiting && !ui.changed && result_reads==1u && posts==1u);
    reset(&ui);issue(&ui,MLE_OBSERVER);result=ACT_MENU_DISPATCHED;mle_ui_result(&ui,&result,&speech);
    result_state=2u;CHECK(mle_ui_step(&ui,&speech) && !ui.awaiting && !ui.changed && posts==1u);
    reset(&ui);speech_ok=FALSE;
    CHECK(mle_ui_activate(&ui,NULL,&doc,&source,MLE_RANDOM,&speech) && !ui.armed && !posts);
    reset(&ui);arm(&ui,MLE_RANDOM);mle_ui_disarm(&ui);
    CHECK(!ui.armed && !posts && !mle_ui_step(&ui,&speech));
    mle_ui_clear(&ui);CHECK(!ui.confirmation && !ui.owned_source && !ui.pending && !ui.armed);
    printf("map_lobby_extra_controller_selftest: %u checks PASS; native_calls=0 game_start=0\n",checks);return 0;
}

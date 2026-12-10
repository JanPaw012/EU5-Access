/* Real panel and cache-adoption controller; pure dependencies, no game/NVDA. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define MLS_KEY_COUNT 5u
#define MP_COUNTRY_LIMIT 2u
#define MAX_TESTER_SPEECH 2048u
#define MPFILTER_PREPARE_MS 15000u
enum {MLS_READ_UNCONFIRMED=0,MLS_READ_BUSY,MLS_READ_READY};
static unsigned mls_read_failure;
enum {INPUT_MODE_MAP_TREE=8};
enum {NAV_PREVIOUS=-1,NAV_NEXT=1,NAV_FIRST=-2,NAV_LAST=2,NAV_ACTIVATE=3,NAV_BACK=4,NAV_AREA_NEXT=8,NAV_AREA_PREV=9};
enum {ACT_MENU_DISPATCHED=7,ACT_EXPIRED=4,ACT_MAP_READ=12};
static const WCHAR *const mls_labels[5]={L"Nazwa kraju",L"Trudność",L"Typ kraju",L"Ludność",L"Unikalna zawartość"};
typedef struct MapDocument {unsigned root;BOOL list_known,list_visible;struct {BOOL known,selected;} vars;} MapDocument;
typedef struct MpCountryMember {uint32_t fullref;} MpCountryMember;
typedef struct MpCountrySource {unsigned stamp;int32_t count;MpCountryMember country[2];BOOL loaded;} MpCountrySource;
typedef MpCountrySource MpCountrySourceHeader;
typedef struct MlsState {struct {unsigned key;}active;uint32_t direction,dirty;} MlsState;
typedef struct MlsBinding {uintptr_t button;unsigned stamp;} MlsBinding;
typedef struct MleSelected {unsigned stamp;} MleSelected;
typedef struct MlsSnapshot {MapDocument document;MpCountrySourceHeader source;MlsState state;MlsBinding binding;MleSelected selected;unsigned index;LONG generation;} MlsSnapshot;
typedef struct Speech {unsigned calls,preparing_calls,filter_catalogue_calls;WCHAR last[MAX_TESTER_SPEECH];} Speech;
static volatile LONG navigation_paused,pause_generation;
static DWORD clock_tick,result_cost;
static DWORD last_input_tick,read_cost;
static unsigned read_busy_count,read_busy_call,read_cost_call,read_invalidate;
static BOOL focused=TRUE,snapshot_ok=TRUE,request_ok=TRUE,speech_ok=TRUE,result_ok=TRUE;
static BOOL strict_surface_ok=TRUE,read_surface_ok=TRUE;
static unsigned checks,posts,reads,result_reads,member_reads;
static int event;static BOOL gate;
static MapDocument live={.root=1u,.list_known=TRUE,.list_visible=TRUE,.vars={TRUE,TRUE}};static MlsState current_state={.active={4u},.direction=1u};
static MpCountrySource current_source;
static const MlsBinding current_binding={.button=0x30000u,.stamp=7u};static const MleSelected current_selected={8u};
#define GetTickCount() clock_tick
static BOOL own_window_foreground(void){return focused;}
static void gate_input(BOOL on){gate=on;if(!on)event=0;}
static void gate_input_mode(BOOL on,unsigned mode){(void)mode;gate_input(on);}
static int take_input(void){int a=event;event=0;return a;}
static int move_selection(int i,int action,unsigned count){if(action==NAV_FIRST)return 0;if(action==NAV_LAST)return (int)count-1;i+=action;return i<0?0:(unsigned)i>=count?(int)count-1:i;}
static BOOL ca_say(Speech *s,const WCHAR *text){
    ++s->calls;if(wcsstr(text,L"Przygotowywanie filtra geograficznego.")==text)++s->preparing_calls;
    if(wcsstr(text,L"Filtr geograficzny.")==text)++s->filter_catalogue_calls;
    wcsncpy(s->last,text,MAX_TESTER_SPEECH-1u);s->last[MAX_TESTER_SPEECH-1u]=0;return speech_ok;
}
static BOOL mp_snapshot(MapDocument *out){*out=live;return snapshot_ok;}
static BOOL mgr_owner_matches(const MapDocument *a,const MapDocument *b){return a && b && a->root==b->root;}
static BOOL mls_read_snapshot(const MapDocument *doc,const MpCountrySource *source,unsigned i,MlsSnapshot *out){
    mls_read_failure=MLS_READ_UNCONFIRMED;
    ++reads;ZeroMemory(out,sizeof(*out));if(!snapshot_ok || !read_surface_ok || !doc || doc->root!=live.root || !doc->list_known || !doc->list_visible || !doc->vars.known || !doc->vars.selected || !source || source->stamp!=current_source.stamp || i>=5u || !focused || navigation_paused)return FALSE;
    if(!read_cost_call || reads==read_cost_call)clock_tick+=read_cost;
    if(read_busy_count || reads==read_busy_call){if(read_busy_count && read_busy_count!=UINT32_MAX)--read_busy_count;mls_read_failure=MLS_READ_BUSY;return FALSE;}
    out->document=*doc;out->source=*source;out->state=current_state;out->binding=current_binding;out->selected=current_selected;out->index=i;out->generation=pause_generation;
    if(read_invalidate==1u)focused=FALSE;if(read_invalidate==2u)navigation_paused=1;
    if(read_invalidate==3u)++pause_generation;if(read_invalidate==4u)++current_source.stamp;
    if(read_invalidate==5u)++current_source.country[0].fullref;
    mls_read_failure=MLS_READ_READY;return TRUE;
}
static BOOL request_mls_action(HMODULE self,const MpCountrySource *s,const MlsSnapshot *p,ULONG_PTR *serial){
    (void)self;if(!request_ok || !strict_surface_ok || !focused || navigation_paused || !s || s->stamp!=current_source.stamp || p->generation!=pause_generation || p->index>=5u)return FALSE;
    ++posts;*serial=posts;return TRUE;
}
static BOOL mls_result_current(ULONG_PTR serial,MpCountrySource *out,MlsState *s,MapDocument *doc){
    ++result_reads;clock_tick+=result_cost;if(!serial || !result_ok)return FALSE;*out=current_source;*s=current_state;*doc=live;return TRUE;
}
typedef struct MpCountryLocaleIdentity {unsigned locale;} MpCountryLocaleIdentity;
typedef struct MpCountryFlatName {WCHAR text[8];BOOL ready;} MpCountryFlatName;
typedef struct MpCountryFlat {
    MpCountrySource *source;MpCountryFlatName *name;MpCountryLocaleIdentity locale;
    unsigned count,request_first,request_count;ULONG_PTR serial;BOOL loaded,pending;
} MpCountryFlat;
enum {MPFILTER_FAILED=0,MPFILTER_BUSY,MPFILTER_READY};
enum {MPFILTER_PHASE_FAILED=0,MPFILTER_PHASE_GEOGRAPHY,MPFILTER_PHASE_LABELS,MPFILTER_PHASE_VERIFY,MPFILTER_PHASE_READY};
typedef struct MpCountryFilter {
    unsigned selected,phase,group_count,native_index,cursor;ULONG_PTR serial;DWORD deadline;
    LONG generation;BOOL pending,cancelled,loaded;
} MpCountryFilter;
typedef struct MpCountryUi {
    MpCountryFlat *flat;MpCountrySource *source;MpCountryFilter *filter;
    BOOL tree_mode,pending,naming,selecting,flat_intent,flat_initial,name_error,failed,announced,validating,validation_finish,open;
    unsigned loaded,flat_position,flat_target,validation_passes;int selection_result;
} MpCountryUi;
static MpCountryUi panel_countries;
static unsigned filter_begins,filter_steps,label_posts,label_results,filter_applies,filter_rebases;
static unsigned filter_label_batches=1u,filter_verify_waits;
static BOOL filter_prepare_ok=TRUE,filter_apply_ok=TRUE,filter_rebase_ok=TRUE,filter_focus_ok=TRUE,label_ok=TRUE;
static DWORD filter_rebase_cost;
static BOOL mp_country_source_header_current(const MapDocument *,const MpCountrySource *);
static BOOL mp_country_member_current(const MapDocument *,const MpCountrySource *,unsigned);
static BOOL mpc_ui_owned(const MpCountryUi *c){return c && (c->pending || (c->filter && c->filter->pending));}
static BOOL mpfilter_ready(const MpCountryFilter *f){return f && f->loaded && !f->pending && !f->cancelled && f->phase==MPFILTER_PHASE_READY;}
static void mpfilter_suspend(MpCountryFilter *f){if(f && !mpfilter_ready(f)){f->cancelled=TRUE;f->phase=MPFILTER_PHASE_FAILED;f->loaded=FALSE;}}
static BOOL mpfilter_clear(MpCountryFilter *f){if(!f)return TRUE;if(f->pending){mpfilter_suspend(f);return FALSE;}ZeroMemory(f,sizeof(*f));return TRUE;}
static BOOL mpfilter_begin(MpCountryFilter *f,const MapDocument *d,const MpCountrySource *s){
    ++filter_begins;if(!f || !mp_country_source_header_current(d,s) || !mpfilter_clear(f))return FALSE;
    f->phase=MPFILTER_PHASE_GEOGRAPHY;f->group_count=2u;f->deadline=clock_tick+15000u;f->generation=pause_generation;return TRUE;
}
static unsigned mpfilter_prepare_step(MpCountryFilter *f,const MapDocument *d){
    ++filter_steps;if(!filter_prepare_ok || !d || d->root!=live.root || f->cancelled || clock_tick>=f->deadline || f->generation!=pause_generation){mpfilter_suspend(f);return MPFILTER_FAILED;}
    if(f->phase==MPFILTER_PHASE_GEOGRAPHY){++f->cursor;f->phase=MPFILTER_PHASE_LABELS;return MPFILTER_BUSY;}
    if(f->phase==MPFILTER_PHASE_VERIFY){if(filter_verify_waits){--filter_verify_waits;return MPFILTER_BUSY;}f->phase=MPFILTER_PHASE_READY;f->loaded=TRUE;return MPFILTER_READY;}return MPFILTER_BUSY;
}
static BOOL mpfilter_needs_labels(const MpCountryFilter *f){return f && f->phase==MPFILTER_PHASE_LABELS && !f->pending;}
static BOOL mpfilter_request_labels(MpCountryFilter *f,HMODULE self,const MapDocument *d,ULONG_PTR *serial){
    (void)self;if(!label_ok || !mpfilter_needs_labels(f) || !d || d->root!=live.root)return FALSE;
    ++label_posts;f->serial=900u+label_posts;f->pending=TRUE;*serial=f->serial;return TRUE;
}
static BOOL mpfilter_labels_result(MpCountryFilter *f,const MapDocument *d,ULONG_PTR serial,int code){
    if(!f || !f->pending || serial!=f->serial)return FALSE;++label_results;f->pending=FALSE;
    if(!d || d->root!=live.root || code!=ACT_MAP_READ || f->cancelled || !focused || navigation_paused || f->generation!=pause_generation || clock_tick>=f->deadline){mpfilter_suspend(f);return FALSE;}
    f->phase=f->cursor<filter_label_batches?MPFILTER_PHASE_GEOGRAPHY:MPFILTER_PHASE_VERIFY;return TRUE;
}
static unsigned mpfilter_view_count(const MpCountryFilter *f,const MpCountrySource *s){return !s?0u:f && f->selected?(mpfilter_ready(f)?1u:0u):(unsigned)s->count;}
static BOOL mpfilter_source_index(const MpCountryFilter *f,const MpCountrySource *s,unsigned ordinal,unsigned *native){
    if(ordinal>=mpfilter_view_count(f,s))return FALSE;*native=f && f->selected?f->native_index:ordinal;return TRUE;
}
static BOOL mpfilter_ordinal(const MpCountryFilter *f,const MpCountrySource *s,unsigned native,unsigned *ordinal){
    if(!s || native>=(unsigned)s->count || (f && f->selected && (!mpfilter_ready(f) || native!=f->native_index)))return FALSE;*ordinal=f && f->selected?0u:native;return TRUE;
}
static BOOL mpfilter_group_format(const MpCountryFilter *f,const MapDocument *d,unsigned group,WCHAR *out,unsigned cap){
    return mpfilter_ready(f) && group<f->group_count && d && d->root==live.root && swprintf(out,cap,L"%ls.",group?L"Kontynent":L"Wszystkie kraje")>0;
}
static BOOL mpfilter_selected_label(const MpCountryFilter *f,const MapDocument *d,WCHAR *out,unsigned cap){
    if(!f || !f->selected)return swprintf(out,cap,L"Wszystkie kraje")>0;return mpfilter_group_format(f,d,f->selected,out,cap);
}
static BOOL mpfilter_apply(MpCountryFilter *f,const MapDocument *d,const MpCountrySource *s,unsigned group,unsigned *focus){
    ++filter_applies;if(!f || f->pending || !filter_apply_ok || !mp_country_source_header_current(d,s) || (group && !mpfilter_ready(f)))return FALSE;
    f->selected=group;if(!group){f->phase=MPFILTER_PHASE_FAILED;f->loaded=FALSE;}else {f->native_index=1u;*focus=1u;}return TRUE;
}
static BOOL mpc_ui_filter_apply_focus(MpCountryUi *c,const MapDocument *d,unsigned native){
    if(!c || !filter_focus_ok || mpc_ui_owned(c) || c->naming || c->selecting || !mp_country_source_header_current(d,c->source))return FALSE;
    c->flat_position=c->flat_target=native;c->announced=FALSE;return TRUE;
}
static BOOL mpfilter_rebase(MpCountryFilter *f,const MapDocument *d,const MpCountrySource *s,DWORD deadline){
    ++filter_rebases;clock_tick+=filter_rebase_cost;
    if(!mpfilter_ready(f) || !filter_rebase_ok || !mp_country_source_header_current(d,s) || clock_tick>=deadline){mpfilter_suspend(f);f->loaded=FALSE;f->phase=MPFILTER_PHASE_FAILED;return FALSE;}
    for(unsigned i=0;i<(unsigned)s->count;++i)if(s->country[i].fullref==11u)f->native_index=i;return TRUE;
}
#include "map_lobby_sort_controller.inc"
typedef struct RdsScope {unsigned marker;} RdsScope;
static RdsScope scope;
static BOOL final_ok=TRUE,member_ok=TRUE,locale_ok=TRUE;
static unsigned finish_count,finish_invalidate;
static DWORD finish_cost;
static RdsScope *rds_begin(void){return &scope;}
static BOOL rds_finish(RdsScope *s,BOOL provisional){++finish_count;clock_tick+=finish_cost;if(finish_invalidate==1u)focused=FALSE;if(finish_invalidate==2u)++pause_generation;return s==&scope && provisional && final_ok;}
static BOOL mp_country_source_header_current(const MapDocument *d,const MpCountrySource *s){return snapshot_ok && d->root==live.root && s && s->stamp==current_source.stamp && s->count==current_source.count && s->loaded;}
static BOOL mls_state(const MpCountrySourceHeader *s,MlsState *out){if(s->stamp!=current_source.stamp)return FALSE;*out=current_state;return TRUE;}
static BOOL mls_binding_sample(const MapDocument *d,const MpCountrySourceHeader *s,unsigned i,MlsBinding *out){if(!snapshot_ok || d->root!=live.root || s->stamp!=current_source.stamp || i>=5u)return FALSE;*out=current_binding;return TRUE;}
static BOOL mls_binding_matches(const MlsBinding *a,const MlsBinding *b){return !memcmp(a,b,sizeof(*a));}
static BOOL mls_key_member(const MlsState *state,const MlsBinding *binding){return state && binding && snapshot_ok;}
static BOOL mls_surface(const MapDocument *d,uintptr_t button){(void)button;return strict_surface_ok && focused && d->root==live.root;}
/* Refresh inspects this field of the binding exactly as the real actor. */
static BOOL mle_selected(const MapDocument *d,const MpCountrySource *s,MleSelected *out){if(!mp_country_source_header_current(d,s))return FALSE;*out=current_selected;return TRUE;}
static BOOL mls_selected_same(const MleSelected *a,const MleSelected *b){return a->stamp==b->stamp;}
static BOOL mpc_locale_read(MpCountryLocaleIdentity *out){out->locale=9u;return locale_ok;}
static BOOL mpc_locale_current(const MpCountryLocaleIdentity *v){return locale_ok && v->locale==9u;}
static BOOL mp_country_member_current(const MapDocument *d,const MpCountrySource *s,unsigned i){++member_reads;return member_ok && mp_country_source_header_current(d,s) && i<(unsigned)s->count && s->country[i].fullref==current_source.country[i].fullref;}
#include "map_lobby_sort_refresh.inc"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#x);exit(1);}}while(0)
static Speech speech;
static void reset(MlsUi *ui){
    if(panel_countries.filter && panel_countries.filter->pending){int code=ACT_EXPIRED;mls_ui_result(ui,&panel_countries,&code,&speech);}
    if(ui->pending){int code=ACT_EXPIRED;mls_ui_result(ui,&panel_countries,&code,&speech);}mls_ui_clear(ui,&panel_countries);
    if(panel_countries.filter){mpfilter_clear(panel_countries.filter);HeapFree(GetProcessHeap(),0,panel_countries.filter);}
    ZeroMemory(&panel_countries,sizeof(panel_countries));panel_countries.source=&current_source;
    focused=snapshot_ok=request_ok=speech_ok=result_ok=final_ok=member_ok=locale_ok=TRUE;
    strict_surface_ok=read_surface_ok=TRUE;
    navigation_paused=pause_generation=0;clock_tick=1000u;result_cost=0u;posts=reads=result_reads=member_reads=finish_count=finish_invalidate=0;
    last_input_tick=clock_tick;read_cost=0u;read_busy_count=read_busy_call=read_cost_call=read_invalidate=0u;mls_read_failure=MLS_READ_UNCONFIRMED;
    finish_cost=0u;
    filter_begins=filter_steps=label_posts=label_results=filter_applies=filter_rebases=0;
    filter_label_batches=1u;filter_verify_waits=0u;
    filter_prepare_ok=filter_apply_ok=filter_rebase_ok=filter_focus_ok=label_ok=TRUE;filter_rebase_cost=0;
    event=0;gate=FALSE;live=(MapDocument){.root=1u,.list_known=TRUE,.list_visible=TRUE,.vars={TRUE,TRUE}};current_state=(MlsState){.active={4u},.direction=1u};
    current_source=(MpCountrySource){.stamp=2u,.count=2,.country={{10u},{11u}},.loaded=TRUE};ZeroMemory(&speech,sizeof(speech));
}
static void open_panel(MlsUi *ui){last_input_tick=clock_tick;CHECK(mls_ui_open(ui,&panel_countries,&live,0u,10u,&speech));CHECK(ui->open && ui->readable && ui->index==4u && !posts);}
static void key(MlsUi *ui,int action){if(action)last_input_tick=clock_tick;event=action;CHECK(mls_ui_step(ui,NULL,&panel_countries,&speech));}
static void issue(MlsUi *ui){open_panel(ui);key(ui,NAV_ACTIVATE);CHECK(ui->pending && posts==1u && !gate);}
static void ready_filter(MlsUi *ui){
    key(ui,NAV_AREA_NEXT);CHECK(ui->area==1u && filter_begins==1u && !label_posts && !posts);
    key(ui,NAV_ACTIVATE);CHECK(panel_countries.filter->pending && label_posts==1u && !posts && !filter_applies);
    int code=ACT_MAP_READ;CHECK(mls_ui_result(ui,&panel_countries,&code,&speech) && !code && !panel_countries.filter->pending && !ui->awaiting);
    key(ui,0);CHECK(mpfilter_ready(panel_countries.filter) && !posts && !filter_applies);
}
static void test_filter_panel(MlsUi *ui){
    reset(ui);open_panel(ui);CHECK(!panel_countries.filter && !filter_begins);
    ready_filter(ui);unsigned sort_index=ui->index;
    key(ui,NAV_NEXT);CHECK(ui->filter_index==1u && ui->index==sort_index && !posts);
    key(ui,NAV_ACTIVATE);CHECK(panel_countries.filter->selected==1u && panel_countries.flat_position==1u && filter_applies==1u && !posts);
    CHECK(ui->return_position==1u && ui->return_reference==11u);
    key(ui,NAV_AREA_PREV);CHECK(ui->area==0u && mpfilter_ready(panel_countries.filter));
    key(ui,0);key(ui,NAV_FIRST);CHECK(ui->index==0u && ui->filter_index==1u && !posts);
    key(ui,NAV_AREA_NEXT);key(ui,0);CHECK(ui->filter_index==1u && filter_begins==1u);
    key(ui,NAV_FIRST);key(ui,NAV_ACTIVATE);CHECK(!panel_countries.filter->selected && filter_applies==2u && !posts);
    CHECK(!mpfilter_ready(panel_countries.filter));
    key(ui,NAV_BACK);CHECK(!ui->open && !posts);
    /* Moving out of a partial build cancels before starting any new batch. */
    reset(ui);open_panel(ui);key(ui,NAV_AREA_NEXT);key(ui,NAV_AREA_PREV);
    CHECK(!ui->area && panel_countries.filter->cancelled && !filter_steps && !label_posts && !posts);
    key(ui,0);key(ui,0);CHECK(!filter_steps && !label_posts && !posts);
    /* A queued label read retains serial/buffers, drains while in Sort, and
     * neither starts the next batch nor replays the earlier Enter. */
    reset(ui);open_panel(ui);key(ui,NAV_AREA_NEXT);key(ui,NAV_ACTIVATE);
    ULONG_PTR serial=panel_countries.filter->serial;key(ui,NAV_AREA_PREV);
    CHECK(!ui->area && panel_countries.filter->pending && panel_countries.filter->cancelled && !posts);
    key(ui,0);key(ui,NAV_ACTIVATE);CHECK(panel_countries.filter->pending && !posts && label_posts==1u);
    int code=ACT_MAP_READ;CHECK(mls_ui_result(ui,&panel_countries,&code,&speech) && !code && !panel_countries.filter->pending);
    CHECK(panel_countries.filter->serial==serial && label_results==1u && !ui->pending && !ui->awaiting);
    unsigned steps=filter_steps;key(ui,0);CHECK(filter_steps==steps && label_posts==1u && !posts);
    /* Clear may release the Sort view, but the separate owner still drains. */
    reset(ui);open_panel(ui);key(ui,NAV_AREA_NEXT);key(ui,0);CHECK(panel_countries.filter->pending);
    serial=panel_countries.filter->serial;mls_ui_clear(ui,&panel_countries);
    CHECK(!ui->view && panel_countries.filter->pending && panel_countries.filter->serial==serial);
    code=ACT_EXPIRED;CHECK(mls_ui_result(ui,&panel_countries,&code,&speech) && !code && !panel_countries.filter->pending && !ui->awaiting);
    for(unsigned loss=0;loss<3u;++loss){
        reset(ui);open_panel(ui);key(ui,NAV_AREA_NEXT);key(ui,0);CHECK(panel_countries.filter->pending);
        if(loss==0u)focused=FALSE;if(loss==1u)navigation_paused=1;if(loss==2u)++pause_generation;
        CHECK(mls_ui_step(ui,NULL,&panel_countries,&speech) && !ui->open && panel_countries.filter->pending);
        code=ACT_MAP_READ;CHECK(mls_ui_result(ui,&panel_countries,&code,&speech) && !panel_countries.filter->pending && !ui->awaiting && !posts);
    }
    /* Explicit failure preserves a selected criterion across exit/reentry;
     * only the user's Enter on ALL removes it. */
    reset(ui);open_panel(ui);ready_filter(ui);key(ui,NAV_NEXT);key(ui,NAV_ACTIVATE);
    panel_countries.filter->loaded=FALSE;panel_countries.filter->phase=MPFILTER_PHASE_FAILED;
    key(ui,NAV_AREA_NEXT);key(ui,0);key(ui,NAV_AREA_NEXT);key(ui,0);
    CHECK(ui->area==1u && ui->filter_index==0u && panel_countries.filter->selected==1u && filter_begins==1u && !posts);
    key(ui,NAV_ACTIVATE);CHECK(!panel_countries.filter->selected && filter_applies==2u && !posts);
    reset(ui);open_panel(ui);key(ui,NAV_AREA_NEXT);clock_tick=panel_countries.filter->deadline;
    key(ui,NAV_ACTIVATE);CHECK(!posts && !filter_applies && !panel_countries.filter->pending && panel_countries.filter->phase==MPFILTER_PHASE_FAILED);
    for(unsigned missing=0;missing<4u;++missing){
        reset(ui);open_panel(ui);ready_filter(ui);key(ui,NAV_NEXT);
        if(missing==0u)live.list_known=FALSE;if(missing==1u)live.list_visible=FALSE;
        if(missing==2u)live.vars.known=FALSE;if(missing==3u)live.vars.selected=FALSE;
        key(ui,NAV_ACTIVATE);CHECK(!filter_applies && !posts && !panel_countries.filter->selected);
    }
}
static void test_filter_sort_refresh(MlsUi *ui){
    for(unsigned bad=0;bad<4u;++bad){
        reset(ui);open_panel(ui);ready_filter(ui);
        if(bad!=3u){key(ui,NAV_NEXT);key(ui,NAV_ACTIVATE);CHECK(panel_countries.filter->selected==1u);}
        key(ui,NAV_AREA_NEXT);key(ui,0);key(ui,NAV_ACTIVATE);CHECK(ui->pending && posts==1u);
        MpCountrySource cached=current_source;
        MpCountryFlatName names[2]={{{L'a',0},TRUE},{{L'b',0},TRUE}};
        MpCountryFlat flat={.source=&cached,.name=names,.count=2u,.loaded=TRUE};
        panel_countries.flat=&flat;panel_countries.source=&cached;panel_countries.open=TRUE;
        current_source.country[0].fullref=11u;current_source.country[1].fullref=10u;
        int code=ACT_MENU_DISPATCHED;CHECK(mls_ui_result(ui,&panel_countries,&code,&speech));
        CHECK(mls_ui_step(ui,NULL,&panel_countries,&speech) && ui->changed);
        if(bad==1u)filter_rebase_ok=FALSE;if(bad==2u)filter_rebase_cost=MLS_ACK_MS;
        unsigned said=speech.calls;
        BOOL accepted=mls_ui_refresh(ui,&panel_countries,&speech);
        if(bad==1u || bad==2u){
            CHECK(!accepted && names[0].ready && cached.country[0].fullref==10u && speech.calls==said);
            CHECK(panel_countries.filter->selected==1u && filter_rebases==1u);
        }else {
            CHECK(accepted && !names[0].ready && cached.country[0].fullref==11u);
            CHECK(panel_countries.flat_position==(bad==3u?1u:0u) && panel_countries.flat_target==(bad==3u?1u:0u));
            CHECK(filter_rebases==(bad==3u?0u:1u));
            CHECK(panel_countries.filter->selected==(bad==3u?0u:1u));
            CHECK(finish_count==(bad==3u?1u:2u));
        }
        panel_countries.flat=NULL;panel_countries.source=&current_source;
    }
}
static void start_labels(MlsUi *ui){
    open_panel(ui);key(ui,NAV_AREA_NEXT);key(ui,0);
    CHECK(panel_countries.filter && panel_countries.filter->pending && label_posts==1u && !posts);
}
static void hold_labels(MlsUi *ui){
    start_labels(ui);read_busy_count=UINT32_MAX;int code=ACT_MAP_READ;
    unsigned said=speech.calls;
    CHECK(mls_ui_result(ui,&panel_countries,&code,&speech) && !code);
    CHECK(ui->label_result==ACT_MAP_READ && ui->label_serial==panel_countries.filter->serial &&
          panel_countries.filter->pending && !label_results && speech.calls==said && mls_ui_read_waiting(ui));
}
static void test_filter_preparing_notice(MlsUi *ui){
    reset(ui);open_panel(ui);filter_label_batches=3u;filter_verify_waits=3u;
    key(ui,NAV_AREA_NEXT);MpCountryFilter *f=panel_countries.filter;DWORD deadline=f->deadline;
    CHECK(speech.preparing_calls==1u && !speech.filter_catalogue_calls && filter_begins==1u);
    key(ui,0);
    for(unsigned batch=0;batch<3u;++batch){
        CHECK(f->pending && label_posts==batch+1u && speech.preparing_calls==1u);
        read_busy_count=1u;int code=ACT_MAP_READ;
        CHECK(mls_ui_result(ui,&panel_countries,&code,&speech) && !code && ui->label_result && f->pending);
        CHECK(speech.preparing_calls==1u && f->deadline==deadline);
        key(ui,0);CHECK(!ui->label_result && !f->pending && label_results==batch+1u && !ui->announced);
        /* Each accepted labels batch clears the current announcement. The
         * next real checkpoint must not repeat the preparation notice. */
        key(ui,0);CHECK(speech.preparing_calls==1u && !speech.filter_catalogue_calls && f->deadline==deadline);
    }
    key(ui,0);key(ui,0);CHECK(!mpfilter_ready(f) && speech.preparing_calls==1u);
    key(ui,0);CHECK(mpfilter_ready(f) && speech.preparing_calls==1u && speech.filter_catalogue_calls==1u && !posts);
    key(ui,0);key(ui,0);CHECK(speech.preparing_calls==1u && speech.filter_catalogue_calls==1u);
    key(ui,NAV_AREA_PREV);key(ui,NAV_AREA_NEXT);
    CHECK(filter_begins==1u && speech.preparing_calls==1u); /* Ready reentry is not a new build. */
    key(ui,NAV_FIRST);key(ui,NAV_ACTIVATE); /* Explicit ALL discards the catalogue. */
    key(ui,NAV_AREA_PREV);clock_tick+=20u;key(ui,NAV_AREA_NEXT);
    CHECK(filter_begins==2u && speech.preparing_calls==2u && !posts);
    unsigned said=speech.calls;filter_prepare_ok=FALSE;key(ui,0);
    CHECK(f->phase==MPFILTER_PHASE_FAILED && speech.calls==said+1u && speech.preparing_calls==2u &&
          wcsstr(speech.last,L"Nie potwierdzono filtra geograficznego"));
}
static void test_busy_reads(MlsUi *ui){
    reset(ui);open_panel(ui);unsigned said=speech.calls;read_busy_count=2u;
    key(ui,NAV_FIRST);DWORD tick=ui->read_tick;
    CHECK(ui->read_action==MLS_LOCAL_SORT_READ && ui->index==4u && speech.calls==said && !posts);
    clock_tick+=10u;key(ui,0);CHECK(ui->read_tick==tick && ui->index==4u && speech.calls==said);
    clock_tick+=10u;key(ui,0);CHECK(!ui->read_action && ui->index==0u && speech.calls==said+1u && !posts);
    reset(ui);open_panel(ui);read_busy_count=UINT32_MAX;key(ui,NAV_FIRST);tick=ui->read_tick;
    clock_tick+=10u;key(ui,NAV_PREVIOUS);CHECK(ui->read_tick!=tick && ui->read_target==3u && ui->index==4u);
    read_busy_count=0;key(ui,0);CHECK(ui->index==3u && !ui->read_action && !posts);
    reset(ui);open_panel(ui);read_busy_count=UINT32_MAX;key(ui,NAV_FIRST);
    unsigned read_before=reads;clock_tick=ui->read_tick+MLS_READ_WAIT_MS;key(ui,0);
    CHECK(!ui->read_action && ui->index==4u && reads==read_before && !posts);
    reset(ui);open_panel(ui);read_cost=MLS_READ_WAIT_MS;key(ui,NAV_FIRST);
    CHECK(!ui->read_action && ui->index==4u && !posts); /* TTL checked after a ready read. */
    for(unsigned loss=1u;loss<=5u;++loss){
        reset(ui);open_panel(ui);read_invalidate=loss;said=speech.calls;key(ui,NAV_FIRST);
        CHECK(!ui->read_action && ui->index==4u && !ui->readable && !posts);
        if(loss<=3u)CHECK(speech.calls==said); /* No content after focus/pause/generation loss. */
    }
    for(unsigned loss=0;loss<8u;++loss){
        reset(ui);open_panel(ui);read_busy_count=UINT32_MAX;key(ui,NAV_FIRST);
        MpCountrySource alternate=current_source;
        if(loss==0u)focused=FALSE;if(loss==1u)navigation_paused=1;if(loss==2u)++pause_generation;
        if(loss==3u)++current_source.stamp;if(loss==4u)panel_countries.flat_position=1u;
        if(loss==5u)++current_source.country[0].fullref;if(loss==6u)++ui->view->document.root;
        if(loss==7u)panel_countries.source=&alternate;
        (void)mls_ui_step(ui,NULL,&panel_countries,&speech);
        CHECK(!ui->read_action && ui->index==4u && !posts);
        panel_countries.source=&current_source;
    }
    reset(ui);open_panel(ui);read_busy_count=UINT32_MAX;key(ui,NAV_FIRST);
    read_busy_count=0;key(ui,NAV_ACTIVATE);CHECK(!ui->read_action && !ui->pending && !posts);
    key(ui,0);CHECK(!posts);key(ui,NAV_ACTIVATE);CHECK(posts==1u && ui->pending);
    /* A delayed Tab starts no catalogue until a fresh frame, and time spent
     * before begin is included in the catalogue's one original deadline. */
    reset(ui);open_panel(ui);read_busy_count=1u;tick=clock_tick;said=speech.calls;
    key(ui,NAV_AREA_NEXT);CHECK(ui->read_action==MLS_LOCAL_FILTER_BEGIN && !panel_countries.filter && speech.calls==said);
    clock_tick+=20u;key(ui,0);
    CHECK(!ui->read_action && panel_countries.filter && panel_countries.filter->deadline==tick+MPFILTER_PREPARE_MS);
    CHECK(!filter_steps && !label_posts && !posts);
    /* Busy catalogue checkpoint retains exact phase/cursor/deadline. */
    MpCountryFilter *f=panel_countries.filter;unsigned phase=f->phase,cursor=f->cursor;DWORD deadline=f->deadline;
    read_busy_count=2u;said=speech.calls;key(ui,0);
    CHECK(ui->read_checkpoint && f->phase==phase && f->cursor==cursor && f->deadline==deadline && speech.calls==said);
    clock_tick+=10u;key(ui,0);CHECK(f->phase==phase && f->cursor==cursor && !label_posts && f->deadline==deadline);
    clock_tick+=10u;key(ui,0);CHECK(f->pending && label_posts==1u && f->deadline==deadline && !posts);
    reset(ui);hold_labels(ui);f=panel_countries.filter;deadline=f->deadline;
    key(ui,0);CHECK(ui->label_result && f->pending && !label_results && label_posts==1u && f->deadline==deadline);
    read_busy_count=0;clock_tick+=10u;key(ui,0);
    CHECK(!ui->label_result && !f->pending && label_results==1u && label_posts==1u && !posts && f->phase==MPFILTER_PHASE_VERIFY);
    key(ui,0);CHECK(mpfilter_ready(f) && label_results==1u && label_posts==1u);
    /* A final ready catalogue still cannot publish after the original
     * deadline is crossed by its last fresh announcement proof. */
    reset(ui);start_labels(ui);int final_code=ACT_MAP_READ;
    CHECK(mls_ui_result(ui,&panel_countries,&final_code,&speech));f=panel_countries.filter;
    clock_tick=f->deadline-1u;read_cost=1u;read_cost_call=reads+2u;key(ui,0);
    CHECK(!ui->read_checkpoint && ui->announced && !posts && wcsstr(speech.last,L"wymaganym czasie"));
    said=speech.calls;read_before=reads;key(ui,0);CHECK(speech.calls==said && reads==read_before);
    /* Consumed DONE survives until exactly one cancellation drain. */
    reset(ui);hold_labels(ui);f=panel_countries.filter;key(ui,NAV_BACK);
    CHECK(!ui->open && !ui->label_result && !f->pending && label_results==1u && label_posts==1u && !posts);
    mls_ui_clear(ui,&panel_countries);CHECK(label_results==1u && !ui->read_pin);
    reset(ui);hold_labels(ui);f=panel_countries.filter;mls_ui_clear(ui,&panel_countries);
    CHECK(!ui->view && !ui->read_pin && !ui->label_result && !f->pending && label_results==1u && label_posts==1u);
    reset(ui);hold_labels(ui);f=panel_countries.filter;key(ui,NAV_AREA_PREV);
    CHECK(ui->open && ui->area==0u && !ui->label_result && !f->pending && label_results==1u &&
          label_posts==1u && !posts && !mpfilter_ready(f));
    for(unsigned loss=0;loss<4u;++loss){
        reset(ui);hold_labels(ui);f=panel_countries.filter;
        if(loss==0u)focused=FALSE;if(loss==1u)navigation_paused=1;if(loss==2u)++pause_generation;
        if(loss==3u)clock_tick=f->deadline;
        (void)mls_ui_step(ui,NULL,&panel_countries,&speech);
        CHECK(!ui->label_result && !f->pending && label_results==1u && label_posts==1u && !posts && !mpfilter_ready(f));
    }
    reset(ui);start_labels(ui);read_busy_count=UINT32_MAX;int code=ACT_EXPIRED;read_before=reads;
    CHECK(mls_ui_result(ui,&panel_countries,&code,&speech) && !code && !panel_countries.filter->pending && !ui->label_result);
    CHECK(reads==read_before && label_results==1u && !posts);
    reset(ui);hold_labels(ui);read_surface_ok=FALSE;key(ui,0);
    CHECK(!ui->label_result && !panel_countries.filter->pending && label_results==1u && !ui->read_checkpoint && !posts);
    /* Focus/pause/generation can change inside the final read. The completed
     * mailbox must still drain once, without speaking from the old lease. */
    for(unsigned loss=1u;loss<=3u;++loss){
        reset(ui);start_labels(ui);said=speech.calls;read_invalidate=loss;code=ACT_MAP_READ;
        CHECK(mls_ui_result(ui,&panel_countries,&code,&speech) && !code);
        CHECK(!ui->label_result && !panel_countries.filter->pending && label_results==1u &&
              speech.calls==said && !posts && !mpfilter_ready(panel_countries.filter));
    }
    /* Initial entry may own only document/header/native focus pins. */
    reset(ui);read_busy_count=1u;tick=clock_tick;last_input_tick=tick;said=speech.calls;
    CHECK(mls_ui_open(ui,&panel_countries,&live,0u,10u,&speech));
    CHECK(ui->open && !ui->readable && ui->read_action==MLS_LOCAL_OPEN && !ui->view->binding.button && speech.calls==said);
    clock_tick+=10u;key(ui,0);CHECK(ui->read_action==MLS_LOCAL_OPEN && !ui->readable && speech.calls==said);
    clock_tick+=10u;key(ui,0);CHECK(!ui->read_action && ui->readable && ui->index==4u && ui->read_tick==0u && !posts);
    reset(ui);read_busy_call=2u;last_input_tick=clock_tick;said=speech.calls;
    CHECK(mls_ui_open(ui,&panel_countries,&live,0u,10u,&speech));
    CHECK(ui->read_action==MLS_LOCAL_OPEN && !ui->readable && ui->view->binding.button && speech.calls==said);
    key(ui,0);CHECK(ui->readable && !ui->read_action && ui->index==4u && !posts);
    reset(ui);read_busy_count=UINT32_MAX;last_input_tick=clock_tick;
    CHECK(mls_ui_open(ui,&panel_countries,&live,0u,10u,&speech));clock_tick=ui->read_tick+MLS_READ_WAIT_MS;
    key(ui,0);CHECK(!ui->open && ui->closed && !ui->read_action && !posts);
    reset(ui);last_input_tick=clock_tick;CHECK(!mls_ui_open(ui,&panel_countries,&live,1u,11u,&speech));
    CHECK(!ui->open && !ui->read_pin && !posts && !reads);
    reset(ui);last_input_tick=clock_tick;clock_tick+=MLS_READ_WAIT_MS;
    CHECK(!mls_ui_open(ui,&panel_countries,&live,0u,10u,&speech) && !ui->open && !posts && !reads);
}
int main(void){
    MlsUi ui={0};reset(&ui);open_panel(&ui);unsigned read_before=reads;
    key(&ui,NAV_FIRST);CHECK(ui.index==0u && !posts && reads==read_before+1u);
    key(&ui,NAV_NEXT);CHECK(ui.index==1u && !posts);key(&ui,NAV_LAST);CHECK(ui.index==4u && !posts);
    key(&ui,NAV_AREA_NEXT);CHECK(ui.open && !posts && ui.index==4u && ui.area==1u && filter_begins==1u);
    key(&ui,NAV_BACK);CHECK(!ui.open && ui.closed && ui.return_position==0u && ui.return_reference==10u && !posts);
    reset(&ui);issue(&ui);unsigned calls=reads;key(&ui,NAV_ACTIVATE);CHECK(posts==1u && reads==calls && !event);
    int code=ACT_MENU_DISPATCHED;CHECK(mls_ui_result(&ui,&panel_countries,&code,&speech) && !code && ui.awaiting && !ui.pending);
    current_state.direction=0u;CHECK(mls_ui_step(&ui,NULL,&panel_countries,&speech) && ui.changed && !ui.awaiting && posts==1u);
    MpCountrySource cached=current_source;cached.country[0].fullref=11u;cached.country[1].fullref=10u;
    MpCountryFlatName names[2]={{{L'a',0},TRUE},{{L'b',0},TRUE}};
    MpCountryFlat flat={.source=&cached,.name=names,.count=2u,.loaded=TRUE};
    MpCountryUi countries={.flat=&flat,.source=&cached,.open=TRUE,.flat_position=1u};
    unsigned members_before=member_reads;
    CHECK(mls_ui_refresh(&ui,&countries,&speech) && member_reads==members_before+2u && finish_count==1u);
    CHECK(cached.country[0].fullref==10u && countries.flat_position==0u && !names[0].ready && !names[1].ready);
    CHECK(!names[0].text[0] && !names[1].text[0] && flat.locale.locale==9u && !countries.announced && ui.readable);
    for(unsigned bad=0;bad<4u;++bad){
        ui.changed=TRUE;names[0].ready=TRUE;wcscpy(names[0].text,L"old");
        final_ok=member_ok=TRUE;focused=TRUE;ui.generation=pause_generation;finish_invalidate=0u;
        if(bad==0u)final_ok=FALSE;if(bad==1u)member_ok=FALSE;if(bad>=2u)finish_invalidate=bad-1u;
        CHECK(!mls_ui_refresh(&ui,&countries,&speech));CHECK(names[0].ready && !wcscmp(names[0].text,L"old"));
    }
    focused=final_ok=member_ok=TRUE;finish_invalidate=0u;ui.generation=pause_generation;
    ui.deadline=clock_tick+1u;finish_cost=1u;unsigned messages_before=speech.calls;
    CHECK(!mls_ui_refresh(&ui,&countries,&speech) && names[0].ready && speech.calls==messages_before);
    finish_cost=0u;unsigned finishes_before=finish_count;
    CHECK(!mls_ui_refresh(&ui,&countries,&speech) && finish_count==finishes_before && names[0].ready);
    reset(&ui);issue(&ui);code=ACT_MENU_DISPATCHED;mls_ui_result(&ui,&panel_countries,&code,&speech);clock_tick=ui.deadline;
    CHECK(mls_ui_step(&ui,NULL,&panel_countries,&speech) && !ui.awaiting && !ui.changed && !result_reads && posts==1u);
    reset(&ui);issue(&ui);code=ACT_MENU_DISPATCHED;mls_ui_result(&ui,&panel_countries,&code,&speech);clock_tick=ui.deadline-1u;result_cost=1u;
    CHECK(mls_ui_step(&ui,NULL,&panel_countries,&speech) && !ui.changed && ui.awaiting && result_reads==1u);
    CHECK(mls_ui_step(&ui,NULL,&panel_countries,&speech) && !ui.awaiting && !ui.changed && result_reads==1u);
    for(unsigned bad=0;bad<3u;++bad){
        reset(&ui);issue(&ui);if(bad==0u)focused=FALSE;if(bad==1u)navigation_paused=1;if(bad==2u)++pause_generation;
        CHECK(mls_ui_step(&ui,NULL,&panel_countries,&speech) && ui.pending && ui.cancelled && !ui.open);
        mls_ui_clear(&ui,&panel_countries);CHECK(ui.pending && ui.view && ui.result_source);
        focused=TRUE;navigation_paused=0;code=ACT_MENU_DISPATCHED;
        CHECK(mls_ui_result(&ui,&panel_countries,&code,&speech) && !ui.pending && !ui.awaiting && !ui.changed && posts==1u);
    }
    reset(&ui);open_panel(&ui);snapshot_ok=FALSE;key(&ui,NAV_NEXT);CHECK(ui.index==4u && !posts && !ui.readable);
    snapshot_ok=TRUE;key(&ui,NAV_FIRST);CHECK(ui.index==0u && ui.readable && !posts);
    reset(&ui);open_panel(&ui);request_ok=FALSE;key(&ui,NAV_ACTIVATE);CHECK(!ui.pending && !posts);
    reset(&ui);strict_surface_ok=FALSE;open_panel(&ui);key(&ui,NAV_FIRST);
    CHECK(ui.readable && ui.index==0u && !posts);key(&ui,NAV_ACTIVATE);CHECK(!ui.pending && !posts);
    ready_filter(&ui);key(&ui,NAV_NEXT);key(&ui,NAV_ACTIVATE);CHECK(panel_countries.filter->selected==1u && !posts);
    mls_ui_clear(&ui,&panel_countries);CHECK(!ui.view && !ui.result_source && !ui.pending);
    test_filter_panel(&ui);test_filter_sort_refresh(&ui);test_busy_reads(&ui);test_filter_preparing_notice(&ui);reset(&ui);mls_ui_clear(&ui,&panel_countries);
    printf("map_lobby_sort_controller_selftest: %u checks PASS; native_calls=0 game_start=0\n",checks);return 0;
}

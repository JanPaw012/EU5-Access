#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define MAX_TESTER_SPEECH 2048u
#define MP_COUNTRY_LIMIT 4096u
#define MPC_BATCH_LIMIT 16u
#define MP_LIST 1u
#define INPUT_MODE_MAP 7u
#define INPUT_MODE_MAP_TREE 8u
enum {NAV_PREVIOUS=-1,NAV_NEXT=1,NAV_FIRST=-2,NAV_LAST=2,NAV_ACTIVATE=3,NAV_BACK=4,NAV_RIGHT=5,NAV_LEFT=6,NAV_AREA_NEXT=8,NAV_AREA_PREV=9};
enum {ACT_STATE_REJECTED=2,ACT_EXPIRED=4,ACT_FAULT=6,ACT_DISABLED=9,ACT_MAP_READ=12,
      ACT_MAP_SELECTED=13,ACT_MAP_SELECTION_UNCONFIRMED=14};
typedef struct Speech {unsigned unused;} Speech;
typedef struct MapDocument {struct {struct {uintptr_t model;}proof;uintptr_t back,tab;}layout;unsigned identity;
    struct {uintptr_t array;unsigned generation;BOOL selected,known;}vars;
    BOOL loaded,list_known,list_visible;} MapDocument;
typedef struct MpCountryMember {uintptr_t pointer,vtable,secondary;uint32_t fullref;}MpCountryMember;
typedef struct MpCountrySourceHeader {uintptr_t identity,array,allocator;int capacity_metadata,count;}MpCountrySourceHeader;
typedef struct MpCountrySource {uintptr_t identity,array,allocator;int capacity_metadata,count;MpCountryMember country[4096];BOOL loaded;}MpCountrySource;
typedef struct MpCountryGeography {uintptr_t continent,subcontinent,continent_vtable,subcontinent_vtable,database,array;int32_t location_count;BOOL known;}MpCountryGeography;
typedef struct MpCountryLocaleIdentity {unsigned version;uintptr_t language;}MpCountryLocaleIdentity;
enum {MPC_READ_FULL,MPC_READ_GROUPS,MPC_READ_COUNTRIES,MPC_READ_FLAT};
#include "map_country_tree.inc"
typedef struct MpCountryCaption {MpCountryGeography geography;WCHAR name[256],continent_name[256],subcontinent_name[256];}MpCountryCaption;
typedef struct MpCountryReadBatch {ULONG_PTR serial;unsigned first,count,completed;BOOL ready;MpCountryCaption caption[16];unsigned mode,index[16];MpCountryLocaleIdentity locale;MpCountrySourceHeader header;MpCountryMember member[16];}MpCountryReadBatch;
static MpCountryReadBatch mpc_batch;
typedef struct MpCountrySelectJob {ULONG_PTR serial;BOOL dispatched,confirmed;}MpCountrySelectJob;
static MpCountrySelectJob mpc_select_job;
static unsigned count=4,posted,select_requests,select_index,headers,members,geographies,gatemode,checks;
static unsigned header_false_remaining;
static unsigned locale_version=1,group_posts,country_posts,completion_limit=16;
static unsigned geography_reads;
static BOOL fixture_interleaved_geography;
static BOOL locale_ok=TRUE,fixture_prepared_names=TRUE;
static DWORD fixture_ticks,last_input_tick;
static volatile LONG pause_generation,navigation_paused;
/* Recovery/deadline fixtures control the clock explicitly, including wrap;
 * no sleep, real wall time or game/native event is involved. */
#define GetTickCount() fixture_ticks
static int input;
static BOOL source_ok=TRUE,member_ok=TRUE,geo_ok=TRUE,request_ok=TRUE,select_request_ok=TRUE,select_result_current=TRUE,focused=TRUE;
static WCHAR spoken[2048];
static void activation_log(const WCHAR *reason,const void *request,const void *binding,int result) {
    (void)reason;(void)request;(void)binding;(void)result;
}
static BOOL ca_say(Speech *s,const WCHAR *t){(void)s;wcscpy(spoken,t);return TRUE;}
static void gate_input(BOOL ready){(void)ready;gatemode=0;input=0;}
static void gate_input_mode(BOOL ready,unsigned mode){gatemode=ready?mode:0;}
static BOOL own_window_foreground(void){return focused;}
static int move_selection(int position,int action,unsigned total) {
    if(!total)return 0;
    if(action==NAV_FIRST)return 0;if(action==NAV_LAST)return (int)total-1;
    if(action==NAV_PREVIOUS && position>0)--position;
    if(action==NAV_NEXT && position<(int)total-1)++position;
    return position;
}
static int take_input(void){int value=input;input=0;return value;}
static BOOL mp_country_source_header_current(const MapDocument *d,const MpCountrySource *s){
    ++headers;if(header_false_remaining){--header_false_remaining;return FALSE;}
    return source_ok && s && s->loaded && s->identity==d->identity;
}
static BOOL mp_country_source_load(const MapDocument *d,MpCountrySource *s){if(!source_ok)return FALSE;s->identity=d->identity;s->count=(int)count;s->loaded=TRUE;for(unsigned i=0;i<count;++i){s->country[i].pointer=100u+i;s->country[i].fullref=i;}return TRUE;}
static BOOL mpc_member_matches(const MpCountrySourceHeader *s,unsigned i,const MpCountryMember *m){(void)s;(void)i;(void)m;++members;return member_ok;}
static BOOL mp_country_member_current(const MapDocument *d,const MpCountrySource *s,unsigned i){(void)d;(void)s;++members;return member_ok && i<count;}
static BOOL mp_country_geography_current(const MpCountryMember *m,const MpCountryGeography *g){(void)m;(void)g;++geographies;return geo_ok;}
static BOOL mp_country_geography_read(const MpCountryMember *m,MpCountryGeography *g){
    ++geography_reads;
    ZeroMemory(g,sizeof(*g));g->known=TRUE;g->continent=10;g->subcontinent=m->fullref<2u?11u:12u;
    if(fixture_interleaved_geography)g->subcontinent=m->fullref%2u?12u:11u;
    g->continent_vtable=200;g->subcontinent_vtable=201;g->database=300;g->array=400;g->location_count=500;
    return geo_ok;
}
static BOOL mpc_locale_read(MpCountryLocaleIdentity *s){ZeroMemory(s,sizeof(*s));s->version=locale_version;s->language=88;return locale_ok;}
static BOOL mpc_locale_current(const MpCountryLocaleIdentity *s){return locale_ok && s->version==locale_version && s->language==88;}
static BOOL request_mpc_read_indices(HMODULE self,const MapDocument *d,const MpCountrySource *s,unsigned mode,
    const unsigned *indices,const MpCountryGeography *expected,unsigned requested,const MpCountryLocaleIdentity *locale,ULONG_PTR *serial){
    (void)self;(void)d;(void)s;++posted;if(!request_ok || !mpc_locale_current(locale))return FALSE;
    if(mode==MPC_READ_GROUPS)++group_posts;else if(mode==MPC_READ_COUNTRIES)++country_posts;else return FALSE;
    ZeroMemory(&mpc_batch,sizeof(mpc_batch));mpc_batch.serial=posted;*serial=posted;mpc_batch.first=indices[0];
    mpc_batch.count=requested;mpc_batch.mode=mode;mpc_batch.locale=*locale;
    memcpy(&mpc_batch.header,s,sizeof(mpc_batch.header));
    for(unsigned i=0;i<requested;++i){
        unsigned index=indices[i];mpc_batch.index[i]=index;MpCountryCaption *c=&mpc_batch.caption[i];c->geography=expected[i];
        mpc_batch.member[i]=s->country[index];
        if(mode==MPC_READ_COUNTRIES) wcscpy(c->name,index%2u?L"Szwecja":L"Norwegia");
        else {wcscpy(c->continent_name,L"Europa");wcscpy(c->subcontinent_name,expected[i].subcontinent==11u?L"Europa Zachodnia":L"Europa Wschodnia");}
    }
    mpc_batch.completed=requested<completion_limit?requested:completion_limit;mpc_batch.ready=TRUE;return TRUE;
}
static BOOL request_mpc_read_flat(HMODULE self,const MapDocument *d,const MpCountrySource *s,
    unsigned first,unsigned requested,const MpCountryLocaleIdentity *locale,ULONG_PTR *serial) {
    (void)self;
    if(!request_ok || !mpc_locale_current(locale) || !mp_country_source_header_current(d,s) ||
       !requested || requested>16 || first>=(unsigned)s->count || requested>(unsigned)s->count-first)return FALSE;
    ++posted;++country_posts;ZeroMemory(&mpc_batch,sizeof(mpc_batch));
    mpc_batch.serial=posted;*serial=posted;mpc_batch.first=first;mpc_batch.count=requested;
    mpc_batch.mode=MPC_READ_FLAT;mpc_batch.locale=*locale;memcpy(&mpc_batch.header,s,sizeof(mpc_batch.header));
    for(unsigned i=0;i<requested;++i) {
        mpc_batch.index[i]=first+i;mpc_batch.member[i]=s->country[first+i];
        swprintf(mpc_batch.caption[i].name,256,L"Kraj %u",first+i);
    }
    mpc_batch.completed=requested<completion_limit?requested:completion_limit;mpc_batch.ready=TRUE;return TRUE;
}
static BOOL request_mpc_select(HMODULE self,const MapDocument *d,const MpCountrySource *s,unsigned index,ULONG_PTR *serial){
    (void)self;(void)d;++select_requests;select_index=index;
    if(!select_request_ok || !s || index>=(unsigned)s->count)return FALSE;
    ZeroMemory(&mpc_select_job,sizeof(mpc_select_job));
    mpc_select_job.serial=1000u+select_requests;*serial=mpc_select_job.serial;return TRUE;
}
static BOOL mpc_select_result_current(const MapDocument *d,ULONG_PTR serial){
    (void)d;return select_result_current && serial==mpc_select_job.serial;
}
#include "map_country_ui.inc"
/* Existing selection/recovery fixtures begin with a complete synthetic name
 * cache. Lazy fixtures below leave actual mpc_ui_open's empty names intact;
 * the GROUPS substitute never returns a country name. */
static BOOL fixture_open(MpCountryUi *ui,const MapDocument *doc,Speech *speech){
    BOOL result=mpc_ui_open_tree(ui,doc,speech);
    if(result && fixture_prepared_names)for(unsigned i=0;i<ui->loaded;++i)
        wcscpy(ui->caption[i].name,i%2u?L"Szwecja":L"Norwegia");
    return result;
}
#define mpc_ui_open fixture_open
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);exit(1);}}while(0)
static void complete(MpCountryUi *ui){int result=ACT_MAP_READ;mpc_ui_result(ui,NULL,&result);CHECK(!result && !ui->pending);}
static void complete_selection(MpCountryUi *ui,int code,BOOL dispatched,BOOL confirmed){
    int result=code;mpc_select_job.dispatched=dispatched;mpc_select_job.confirmed=confirmed;
    mpc_ui_result(ui,NULL,&result);CHECK(!result && !ui->pending && !ui->selecting && ui->selection_result==code);
}
static void reset(void){
    count=4;posted=select_requests=select_index=headers=members=geographies=gatemode=0;input=0;
    fixture_ticks=last_input_tick=10000u;pause_generation=navigation_paused=0;header_false_remaining=0;
    locale_version=1;locale_ok=fixture_prepared_names=TRUE;group_posts=country_posts=0;completion_limit=16;
    geography_reads=0;fixture_interleaved_geography=FALSE;
    source_ok=member_ok=geo_ok=request_ok=select_request_ok=select_result_current=focused=TRUE;spoken[0]=0;
    ZeroMemory(&mpc_select_job,sizeof(mpc_select_job));
}
static void ready_fixture(MpCountryUi *ui,MapDocument *doc,Speech *speech) {
    mpc_ui_clear(ui);reset();ZeroMemory(doc,sizeof(*doc));
    doc->identity=9;doc->layout.proof.model=77;doc->vars.generation=2;
    doc->vars.array=777;doc->vars.selected=TRUE;
    CHECK(mpc_ui_open(ui,doc,speech));CHECK(mpc_ui_step(ui,NULL,doc,speech));
    complete(ui);CHECK(mpc_ui_step(ui,NULL,doc,speech) && ui->tree && !ui->building);
}
static void recovery_fixtures(void) {
    MpCountryUi ui={0};MapDocument doc={0};Speech speech={0};
    ready_fixture(&ui,&doc,&speech);
    input=NAV_RIGHT;mpc_ui_step(&ui,NULL,&doc,&speech);
    input=NAV_NEXT;mpc_ui_step(&ui,NULL,&doc,&speech);
    MpCountryTree *tree=ui.tree;MpCountrySource *source=ui.source;
    MpCountryCaption *caption=ui.caption;MpCountryTreeRow *rows=ui.rows;
    MpCountryTree *saved=HeapAlloc(GetProcessHeap(),0,sizeof(*saved));CHECK(saved!=NULL);
    memcpy(saved,tree,sizeof(*saved));
    header_false_remaining=1;input=NAV_ACTIVATE;
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.validating && ui.failed && !gatemode);
    CHECK(!select_requests && !input && posted==1);
    doc.vars.generation=3;input=NAV_ACTIVATE;
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.validating && ui.validation_passes==1);
    CHECK(!select_requests && !input && posted==1);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.validating && !ui.failed && ui.announced && !gatemode);
    CHECK(ui.tree==tree && ui.source==source && ui.caption==caption && ui.rows==rows && !memcmp(saved,tree,sizeof(*saved)));
    CHECK(posted==1 && !select_requests);
    /* An intermittent second failure restarts the consecutive-sample proof. */
    header_false_remaining=1;mpc_ui_step(&ui,NULL,&doc,&speech);
    CHECK(ui.validating);mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(ui.validation_passes==1);
    header_false_remaining=1;mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(!ui.validation_passes && ui.validating);
    mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(ui.validation_passes==1 && ui.validating);
    mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(!ui.failed && !ui.validating && !select_requests && posted==1);
    /* Only Vars generation may refresh; changed identity/selected state blocks. */
    const unsigned changes=5;
    for(unsigned kind=0;kind<changes;++kind) {
        ready_fixture(&ui,&doc,&speech);header_false_remaining=1;mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(ui.validating);
        if(kind==0) ++doc.identity;
        if(kind==1) ++doc.layout.proof.model;
        if(kind==2) ++doc.layout.tab;
        if(kind==3) ++doc.vars.array;
        if(kind==4) doc.vars.selected=FALSE;
        CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.failed && !ui.validating && !ui.selection_result);
        CHECK(posted==1 && !select_requests);
    }
    /* Failed source/member/geography never becomes a successful read. */
    for(unsigned kind=0;kind<3;++kind) {
        ready_fixture(&ui,&doc,&speech);header_false_remaining=1;mpc_ui_step(&ui,NULL,&doc,&speech);
        if(kind==0) source_ok=FALSE;
        if(kind==1) member_ok=FALSE;
        if(kind==2) geo_ok=FALSE;
        fixture_ticks=ui.validation_deadline-1u;
        CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.validating && ui.failed && !ui.validation_passes);
        fixture_ticks=ui.validation_deadline;
        CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.validating && ui.failed && !select_requests && posted==1);
        source_ok=member_ok=geo_ok=TRUE;
        CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.failed && !ui.validating);
    }
    /* Finish retries cached complete captions only, without another READ. */
    mpc_ui_clear(&ui);reset();doc.identity=9;doc.layout.proof.model=77;doc.vars.generation=2;
    CHECK(mpc_ui_open(&ui,&doc,&speech));mpc_ui_step(&ui,NULL,&doc,&speech);complete(&ui);
    header_false_remaining=1;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.validating && ui.validation_finish && !ui.tree);
    doc.vars.generation=3;
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.tree && ui.validating && !ui.validation_finish && ui.validation_passes==1);
    tree=ui.tree;
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.failed && !ui.validating && ui.tree==tree && posted==1 && !select_requests);
    /* A moving generation cannot satisfy the two consecutive samples. */
    header_false_remaining=1;mpc_ui_step(&ui,NULL,&doc,&speech);
    for(unsigned i=0;i<3;++i) {++doc.vars.generation;mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(ui.validating && ui.validation_passes==1);}
    fixture_ticks=ui.validation_deadline;mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(ui.failed && !ui.validating);
    /* Tick wrap keeps the exact deadline, and focus/suspend abort recovery. */
    ready_fixture(&ui,&doc,&speech);fixture_ticks=UINT32_MAX-1000u;header_false_remaining=1;
    mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(ui.validating && ui.validation_deadline==999u);
    source_ok=FALSE;fixture_ticks=998u;mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(ui.validating);
    fixture_ticks=999u;mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(!ui.validating && ui.failed);
    ready_fixture(&ui,&doc,&speech);header_false_remaining=1;mpc_ui_step(&ui,NULL,&doc,&speech);focused=FALSE;
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.validating && ui.failed && !gatemode);
    focused=TRUE;mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(ui.failed && !ui.validating);
    ready_fixture(&ui,&doc,&speech);header_false_remaining=1;mpc_ui_step(&ui,NULL,&doc,&speech);mpc_ui_suspend(&ui);
    CHECK(!ui.validating && ui.failed);mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(ui.failed);
    /* A dispatched result remains owned and needs its independent fresh ACK. */
    ready_fixture(&ui,&doc,&speech);
    input=NAV_RIGHT;mpc_ui_step(&ui,NULL,&doc,&speech);input=NAV_NEXT;mpc_ui_step(&ui,NULL,&doc,&speech);
    input=NAV_RIGHT;mpc_ui_step(&ui,NULL,&doc,&speech);input=NAV_NEXT;mpc_ui_step(&ui,NULL,&doc,&speech);
    input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);complete_selection(&ui,ACT_MAP_SELECTED,TRUE,TRUE);
    header_false_remaining=1;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.validating && ui.selection_result==ACT_MAP_SELECTED);
    select_result_current=FALSE;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.validating && !ui.validation_passes && !wcsstr(spoken,L"Wybrano kraj"));
    select_result_current=TRUE;doc.vars.generation=3;mpc_ui_step(&ui,NULL,&doc,&speech);mpc_ui_step(&ui,NULL,&doc,&speech);
    CHECK(!ui.validating && !ui.failed && ui.selection_result==ACT_MAP_SELECTED && select_requests==1 && posted==1);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.selection_result && wcsstr(spoken,L"Wybrano kraj"));
    CHECK(select_requests==1 && posted==1);
    /* Explicit navigation out never validates/activates using a queued key. */
    for(unsigned kind=0;kind<3;++kind) {
        ready_fixture(&ui,&doc,&speech);header_false_remaining=1;mpc_ui_step(&ui,NULL,&doc,&speech);
        input=kind==0?NAV_AREA_NEXT:kind==1?NAV_AREA_PREV:NAV_BACK;
        CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.validating && ui.failed && !gatemode && !select_requests && posted==1);
        CHECK(ui.open && !input);
        CHECK(ui.exit_action==(kind==0?NAV_AREA_NEXT:kind==1?NAV_AREA_PREV:NAV_BACK) &&
            ui.exit_tick==last_input_tick && ui.exit_generation==pause_generation && !ui.area_request);
    }
    HeapFree(GetProcessHeap(),0,saved);mpc_ui_clear(&ui);
}
static void lazy_ready(MpCountryUi *ui,MapDocument *doc,Speech *speech){
    mpc_ui_clear(ui);reset();fixture_prepared_names=FALSE;ZeroMemory(doc,sizeof(*doc));
    doc->identity=9;doc->layout.proof.model=77;doc->vars.generation=2;
    CHECK(mpc_ui_open(ui,doc,speech) && ui->loaded==4 && ui->group_count==2 && !ui->caption[0].name[0]);
    CHECK(mpc_ui_step(ui,NULL,doc,speech) && ui->pending && group_posts==1 && !country_posts);
    complete(ui);CHECK(mpc_ui_step(ui,NULL,doc,speech) && ui->tree && !ui->building && ui->announced);
    CHECK(ui->tree->country_count==4 && !ui->caption[0].name[0] && !select_requests);
    input=NAV_RIGHT;CHECK(mpc_ui_step(ui,NULL,doc,speech) && !country_posts);
    input=NAV_NEXT;CHECK(mpc_ui_step(ui,NULL,doc,speech));
    CHECK(mp_country_tree_selected(ui->tree)->kind==MPCT_SUBCONTINENT && mp_country_tree_selected(ui->tree)->name_pending);
}
static void lazy_fixtures(void){
    MpCountryUi ui={0};MapDocument doc={0};Speech speech={0};lazy_ready(&ui,&doc,&speech);
    MpCountryTree *tree=ui.tree;MpCountrySource *source=ui.source;MpCountryCaption *caption=ui.caption;
    int position=tree->selection;unsigned visible=tree->visible_count;
    input=NAV_ACTIVATE;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !select_requests && posted==1);
    completion_limit=1;input=NAV_RIGHT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.naming && !ui.pending && ui.name_count==2);
    CHECK(tree==ui.tree && ui.source==source && ui.caption==caption && tree->selection==position && tree->visible_count==visible);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.pending && country_posts==1 && mpc_batch.mode==MPC_READ_COUNTRIES && gatemode==INPUT_MODE_MAP_TREE);
    CHECK(mpc_batch.index[0]==0 && mpc_batch.index[1]==1 && mpc_batch.count==2);
    input=NAV_ACTIVATE;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !input && !select_requests && ui.pending && gatemode==INPUT_MODE_MAP_TREE);
    complete(&ui);CHECK(ui.name_loaded==1 && mp_country_tree_selected(tree)->name_pending && !mp_country_tree_selected(tree)->expanded);
    CHECK(tree->visible_count==visible && tree->selection==position);
    input=NAV_NEXT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.pending && country_posts==2 && !input);
    CHECK(mpc_batch.index[0]==1 && mpc_batch.count==1 && tree->selection==position);
    complete(&ui);CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.naming && !ui.failed && ui.announced);
    CHECK(ui.tree==tree && ui.source==source && ui.caption==caption && tree->country_count==4 && tree->selection==position);
    CHECK(mp_country_tree_selected(tree)->expanded && !mp_country_tree_selected(tree)->name_pending && !select_requests);
    input=NAV_LEFT;mpc_ui_step(&ui,NULL,&doc,&speech);input=NAV_RIGHT;mpc_ui_step(&ui,NULL,&doc,&speech);
    CHECK(country_posts==2 && !ui.naming && mp_country_tree_selected(tree)->expanded);
    input=NAV_RIGHT;mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(mp_country_tree_selected(tree)->kind==MPCT_COUNTRY);
    CHECK(wcsstr(spoken,L"Norwegia") && !select_requests);input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);
    CHECK(ui.selecting && select_requests==1);complete_selection(&ui,ACT_DISABLED,FALSE,FALSE);mpc_ui_step(&ui,NULL,&doc,&speech);
    /* Read errors and serial/index/geography/locale mismatches expose no partial leaf. */
    for(unsigned kind=0;kind<5;++kind){
        lazy_ready(&ui,&doc,&speech);input=NAV_RIGHT;mpc_ui_step(&ui,NULL,&doc,&speech);mpc_ui_step(&ui,NULL,&doc,&speech);
        if(kind==0)++mpc_batch.serial;
        if(kind==1)++mpc_batch.index[0];
        if(kind==2)++mpc_batch.caption[0].geography.subcontinent;
        if(kind==3)++mpc_batch.locale.version;
        int result=kind==4?ACT_STATE_REJECTED:ACT_MAP_READ;mpc_ui_result(&ui,NULL,&result);
        CHECK(!result && !ui.pending && !ui.naming && ui.name_error && !ui.failed);
        CHECK(mp_country_tree_selected(ui.tree)->name_pending && !mp_country_tree_selected(ui.tree)->expanded && !select_requests);
        CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && wcsstr(spoken,L"Pozostaje zwinięta") && !ui.name_error);
    }
    /* A resident read refuses exit, rather than retaining a key for replay.
     * Focus/pause cancellation still drains without publishing its result. */
    for(unsigned kind=0;kind<5;++kind){
        lazy_ready(&ui,&doc,&speech);tree=ui.tree;position=tree->selection;
        input=NAV_RIGHT;mpc_ui_step(&ui,NULL,&doc,&speech);mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(ui.pending && ui.naming);
        if(kind<3){input=kind==0?NAV_AREA_NEXT:kind==1?NAV_AREA_PREV:NAV_BACK;mpc_ui_step(&ui,NULL,&doc,&speech);}
        else if(kind==3)mpc_ui_suspend(&ui);
        else {focused=FALSE;mpc_ui_step(&ui,NULL,&doc,&speech);}
        if(kind<3) {
            CHECK(ui.pending && ui.naming && !ui.cancelled_naming && !ui.exit_action && !ui.area_request && ui.open && !input);
            CHECK(wcsstr(spoken,L"Lista krajów jest zajęta") && ui.serial==mpc_batch.serial && country_posts==1 && !select_requests);
            complete(&ui);CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.naming && !ui.pending && !ui.exit_action);
            CHECK(mp_country_tree_selected(tree)->expanded && !mp_country_tree_selected(tree)->name_pending && country_posts==1);
            continue;
        }
        CHECK(ui.pending && !ui.naming && ui.cancelled_naming && !select_requests && !ui.exit_action);
        complete(&ui);CHECK(!ui.cancelled_naming && !ui.name_loaded && !ui.failed && ui.tree==tree && tree->selection==position);
        CHECK(mp_country_tree_selected(tree)->name_pending && !mp_country_tree_selected(tree)->expanded);
        focused=TRUE;mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(country_posts==1 && !select_requests && !ui.naming);
    }
    lazy_ready(&ui,&doc,&speech);input=NAV_RIGHT;mpc_ui_step(&ui,NULL,&doc,&speech);++locale_version;
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.naming && ui.name_error && !country_posts && !select_requests);
    mpc_ui_step(&ui,NULL,&doc,&speech);mpc_ui_step(&ui,NULL,&doc,&speech);
    CHECK(ui.validating && ui.failed && mp_country_tree_selected(ui.tree)->name_pending);
    mpc_ui_clear(&ui);
}
static void native_list_exit_fixtures(void) {
    MpCountryUi ui={0};MapDocument doc={0};Speech speech={0};
    const int exits[3]={NAV_AREA_NEXT,NAV_AREA_PREV,NAV_BACK};
    for(unsigned phase=0;phase<3u;++phase)for(unsigned key=0;key<3u;++key) {
        if(phase==0) {
            mpc_ui_clear(&ui);reset();ZeroMemory(&doc,sizeof(doc));doc.identity=9;doc.layout.proof.model=77;
            CHECK(mpc_ui_open(&ui,&doc,&speech) && ui.building && !ui.pending);
        } else if(phase==1) {
            lazy_ready(&ui,&doc,&speech);input=NAV_RIGHT;
            CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.naming && !ui.pending);
        } else {
            ready_fixture(&ui,&doc,&speech);
            input=NAV_RIGHT;mpc_ui_step(&ui,NULL,&doc,&speech);input=NAV_NEXT;mpc_ui_step(&ui,NULL,&doc,&speech);
            input=NAV_RIGHT;mpc_ui_step(&ui,NULL,&doc,&speech);input=NAV_NEXT;mpc_ui_step(&ui,NULL,&doc,&speech);
            input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);complete_selection(&ui,ACT_MAP_SELECTED,TRUE,TRUE);
        }
        MpCountrySource *source=ui.source;MpCountryTree *tree=ui.tree;BOOL announced=ui.announced;
        int selection=tree?tree->selection:0,select_result=ui.selection_result;
        unsigned original_posts=posted,original_selects=select_requests;ULONG_PTR serial=ui.serial;
        last_input_tick=9901u;pause_generation=7;input=exits[key];
        CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.exit_action==exits[key] && !input);
        CHECK(ui.exit_tick==9901u && ui.exit_generation==7 && ui.open && ui.announced==announced);
        CHECK(!ui.building && !ui.naming && !ui.validating && ui.source==source && ui.tree==tree && ui.serial==serial);
        CHECK(ui.selection_result==select_result && posted==original_posts && select_requests==original_selects);
        if(tree)CHECK(tree->selection==selection);
        fixture_ticks+=500u;last_input_tick=fixture_ticks;input=NAV_NEXT;
        CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !input && ui.exit_action==exits[key] && ui.exit_tick==9901u);
        CHECK(posted==original_posts && select_requests==original_selects && ui.open);
        mpc_ui_suspend(&ui);CHECK(!ui.exit_action && !ui.exit_tick && !ui.exit_generation && ui.source==source && ui.open);
    }
    ready_fixture(&ui,&doc,&speech);header_false_remaining=1;unsigned original_headers=headers;
    input=NAV_AREA_NEXT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.exit_action==NAV_AREA_NEXT && ui.open && !ui.validating);
    CHECK(header_false_remaining==1 && headers==original_headers); /* Intent is not native-close permission. */
    ready_fixture(&ui,&doc,&speech);input=NAV_RIGHT;mpc_ui_step(&ui,NULL,&doc,&speech);
    input=NAV_NEXT;mpc_ui_step(&ui,NULL,&doc,&speech);input=NAV_RIGHT;mpc_ui_step(&ui,NULL,&doc,&speech);
    input=NAV_NEXT;mpc_ui_step(&ui,NULL,&doc,&speech);input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);
    ULONG_PTR serial=ui.serial;unsigned original_selects=select_requests;
    for(unsigned key=0;key<3u;++key) {
        input=exits[key];CHECK(mpc_ui_step(&ui,NULL,&doc,&speech));
        CHECK(ui.pending && ui.selecting && ui.serial==serial && !ui.exit_action && ui.open && !input);
        CHECK(select_requests==original_selects && wcsstr(spoken,L"Lista krajów jest zajęta"));
    }
    complete_selection(&ui,ACT_MAP_SELECTED,TRUE,TRUE);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.exit_action && ui.open && !ui.pending && select_requests==original_selects);
    ui.filter=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui.filter));CHECK(ui.filter!=NULL);
    ui.filter->pending=TRUE;serial=ui.serial;input=NAV_BACK;
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.filter->pending && ui.serial==serial && !ui.exit_action && ui.open);
    ui.filter->pending=FALSE;mpc_ui_clear(&ui);
}
int main(void){
    Speech speech={0};MapDocument doc={0};doc.identity=9;doc.layout.proof.model=77;MpCountryUi ui={0};reset();
    CHECK(mpc_ui_open(&ui,&doc,&speech) && ui.open && ui.building && !posted);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.pending && posted==1);
    complete(&ui);CHECK(ui.loaded==4 && ui.building);CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.tree && !ui.building && ui.announced);
    CHECK(ui.tree->country_count==4 && ui.tree->continent_count==1 && ui.tree->subcontinent_count==2);
    CHECK(wcsstr(spoken,L"Enter wybiera kraj") && wcsstr(spoken,L"Tab przechodzi"));
    MpCountryTree *area_tree=ui.tree;int area_position=ui.tree->selection;
    input=NAV_AREA_NEXT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.exit_action==NAV_AREA_NEXT && !input && posted==1);
    CHECK(ui.tree==area_tree && ui.tree->selection==area_position && ui.open && !ui.building);
    mpc_ui_exit_clear(&ui);input=NAV_AREA_PREV;
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.exit_action==NAV_AREA_PREV && !input && ui.tree==area_tree);
    mpc_ui_exit_clear(&ui);
    input=NAV_ACTIVATE;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech));
    CHECK(!select_requests && !ui.pending && !ui.selecting && wcsstr(spoken,L"Grupa odczytowa"));
    members=geographies=0;input=NAV_RIGHT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech));CHECK(ui.tree->node[0].expanded && posted==1 && members==2 && geographies==2);
    input=NAV_NEXT;mpc_ui_step(&ui,NULL,&doc,&speech);input=NAV_RIGHT;mpc_ui_step(&ui,NULL,&doc,&speech);input=NAV_NEXT;mpc_ui_step(&ui,NULL,&doc,&speech);
    CHECK(mp_country_tree_selected(ui.tree)->kind==MPCT_COUNTRY && wcsstr(spoken,L"Norwegia"));
    MpCountryTree *saved=HeapAlloc(GetProcessHeap(),0,sizeof(*saved));CHECK(saved!=NULL);memcpy(saved,ui.tree,sizeof(*saved));
    MpCountryTree *tree=ui.tree;MpCountrySource *source=ui.source;MpCountryCaption *caption=ui.caption;MpCountryTreeRow *rows=ui.rows;
    input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);
    CHECK(posted==1 && select_requests==1 && select_index==0 && ui.pending && ui.selecting && !ui.selection_result && !gatemode);
    input=NAV_NEXT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.pending && select_requests==1 && gatemode==INPUT_MODE_MAP);
    CHECK(ui.tree==tree && !memcmp(saved,ui.tree,sizeof(*saved)));
    complete_selection(&ui,ACT_MAP_SELECTED,TRUE,TRUE);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.selection_result && wcsstr(spoken,L"Wybrano kraj: Norwegia") && wcsstr(spoken,L"Kampanii nie rozpoczęto"));
    CHECK(ui.open && ui.tree==tree && ui.source==source && ui.caption==caption && ui.rows==rows && !memcmp(saved,ui.tree,sizeof(*saved)));
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && select_requests==1 && posted==1);
    input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);complete_selection(&ui,ACT_MAP_SELECTION_UNCONFIRMED,TRUE,FALSE);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && select_requests==2 && wcsstr(spoken,L"Wywołano wybór") && !wcsstr(spoken,L"Wybrano kraj"));
    input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);complete_selection(&ui,ACT_DISABLED,FALSE,FALSE);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && select_requests==3 && wcsstr(spoken,L"Kraj nie jest dostępny") && !ui.failed);
    input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);complete_selection(&ui,ACT_STATE_REJECTED,FALSE,FALSE);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && select_requests==4 && wcsstr(spoken,L"Nie potwierdzono wyniku") && !ui.failed);
    input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);++mpc_select_job.serial;complete_selection(&ui,ACT_MAP_SELECTED,TRUE,TRUE);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && select_requests==5 && !wcsstr(spoken,L"Wybrano kraj"));
    input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);complete_selection(&ui,ACT_MAP_SELECTED,TRUE,FALSE);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && select_requests==6 && !wcsstr(spoken,L"Wybrano kraj"));
    input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);mpc_ui_suspend(&ui);
    CHECK(ui.pending && ui.selecting && ui.tree==tree && !memcmp(saved,ui.tree,sizeof(*saved)));
    complete_selection(&ui,ACT_EXPIRED,FALSE,FALSE);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && select_requests==7 && wcsstr(spoken,L"Żądanie wyboru wygasło") && !ui.failed);
    input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);complete_selection(&ui,ACT_MAP_SELECTED,TRUE,TRUE);mpc_ui_suspend(&ui);
    CHECK(!ui.selection_result && !ui.pending && !ui.selecting);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && select_requests==8 && !wcsstr(spoken,L"Wybrano kraj"));
    input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);complete_selection(&ui,ACT_MAP_SELECTED,TRUE,TRUE);focused=FALSE;
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.selection_result && !ui.announced && !gatemode);
    focused=TRUE;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && select_requests==9 && !wcsstr(spoken,L"Wybrano kraj"));
    select_request_ok=FALSE;input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);
    CHECK(select_requests==10 && !ui.pending && !ui.selecting && !ui.failed && wcsstr(spoken,L"Nie potwierdzono żądania"));
    CHECK(ui.open && ui.tree==tree && ui.source==source && ui.caption==caption && ui.rows==rows && posted==1 && !memcmp(saved,ui.tree,sizeof(*saved)));
    HeapFree(GetProcessHeap(),0,saved);select_request_ok=TRUE;
    input=NAV_LEFT;mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(mp_country_tree_selected(ui.tree)->kind==MPCT_SUBCONTINENT);
    input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(select_requests==10 && !ui.pending && wcsstr(spoken,L"Grupa odczytowa"));
    input=NAV_BACK;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.open && ui.exit_action==NAV_BACK && posted==1);
    mpc_ui_exit_clear(&ui);ui.open=FALSE; /* Only the outer native-close ACK closes it. */
    CHECK(!mpc_ui_step(&ui,NULL,&doc,&speech));
    CHECK(mpc_ui_open(&ui,&doc,&speech) && ui.building && !ui.tree && ui.loaded==count && !ui.group_loaded);mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(ui.pending);
    mpc_ui_suspend(&ui);CHECK(!ui.building && ui.failed && ui.pending);complete(&ui);CHECK(ui.failed && !ui.tree);
    mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(gatemode==INPUT_MODE_MAP && wcsstr(spoken,L"Escape") && wcsstr(spoken,L"Shift Tab"));
    input=NAV_AREA_NEXT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.exit_action==NAV_AREA_NEXT && !input && !gatemode);
    CHECK(ui.open && ui.failed && !ui.tree && !ui.pending && !ui.selecting && select_requests==10);
    mpc_ui_exit_clear(&ui);CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.exit_action && gatemode==INPUT_MODE_MAP);
    input=NAV_ACTIVATE;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && select_requests==10 && !ui.pending && !ui.selecting);
    input=NAV_BACK;mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(ui.open && ui.exit_action==NAV_BACK);mpc_ui_clear(&ui);
    reset();CHECK(mpc_ui_open(&ui,&doc,&speech));mpc_ui_step(&ui,NULL,&doc,&speech);++mpc_batch.serial;complete(&ui);CHECK(ui.failed && !ui.group_loaded && !ui.tree);mpc_ui_clear(&ui);
    reset();CHECK(mpc_ui_open(&ui,&doc,&speech));request_ok=FALSE;mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(ui.failed && !ui.pending);mpc_ui_clear(&ui);
    reset();CHECK(mpc_ui_open(&ui,&doc,&speech));mpc_ui_step(&ui,NULL,&doc,&speech);complete(&ui);geo_ok=FALSE;mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(ui.failed && !ui.tree);mpc_ui_clear(&ui);
    reset();count=0;CHECK(mpc_ui_open(&ui,&doc,&speech));mpc_ui_step(&ui,NULL,&doc,&speech);CHECK(ui.tree && !ui.tree->country_count && !posted && wcsstr(spoken,L"pusta"));mpc_ui_clear(&ui);
    reset();source_ok=FALSE;CHECK(!mpc_ui_open(&ui,&doc,&speech) && !ui.source && !ui.caption && !ui.rows && !ui.open);
    reset();CHECK(mpc_ui_open(&ui,&doc,&speech));mpc_ui_step(&ui,NULL,&doc,&speech);complete(&ui);mpc_ui_step(&ui,NULL,&doc,&speech);
    input=NAV_RIGHT;mpc_ui_step(&ui,NULL,&doc,&speech);input=NAV_NEXT;mpc_ui_step(&ui,NULL,&doc,&speech);
    input=NAV_RIGHT;mpc_ui_step(&ui,NULL,&doc,&speech);input=NAV_NEXT;mpc_ui_step(&ui,NULL,&doc,&speech);
    tree=ui.tree;int selection=tree->selection;
    input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);complete_selection(&ui,ACT_FAULT,FALSE,FALSE);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && wcsstr(spoken,L"Błąd podczas wyboru") && !ui.failed && select_requests==1);
    input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);complete_selection(&ui,ACT_MAP_SELECTED,FALSE,TRUE);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !wcsstr(spoken,L"Wybrano kraj") && select_requests==2);
    input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);complete_selection(&ui,ACT_MAP_SELECTED,TRUE,TRUE);select_result_current=FALSE;
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !wcsstr(spoken,L"Wybrano kraj") && wcsstr(spoken,L"Nie potwierdzono wyniku") && !ui.failed && select_requests==3);
    CHECK(ui.tree==tree && ui.tree->selection==selection);select_result_current=TRUE;
    input=NAV_ACTIVATE;mpc_ui_step(&ui,NULL,&doc,&speech);complete_selection(&ui,ACT_MAP_SELECTED,TRUE,TRUE);member_ok=FALSE;
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.failed && ui.validating && !wcsstr(spoken,L"Wybrano kraj"));
    fixture_ticks=ui.validation_deadline;
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.failed && !ui.validating && !ui.selection_result);
    CHECK(ui.tree==tree && ui.tree->selection==selection && select_requests==4 && posted==1);
    saved=HeapAlloc(GetProcessHeap(),0,sizeof(*saved));CHECK(saved!=NULL);memcpy(saved,tree,sizeof(*saved));
    source=ui.source;caption=ui.caption;rows=ui.rows;unsigned previous_loaded=ui.loaded;
    input=NAV_ACTIVATE;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && select_requests==4 && !ui.pending && !ui.selecting && !ui.area_request);
    input=NAV_RIGHT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !memcmp(saved,tree,sizeof(*saved)) && select_requests==4);
    for(unsigned direction=0;direction<2u;++direction) {
        int area=direction?NAV_AREA_PREV:NAV_AREA_NEXT;input=area;
        CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.exit_action==area && !input && !gatemode);
        CHECK(ui.open && ui.failed && !ui.pending && !ui.selecting && !ui.selection_result && ui.loaded==previous_loaded);
        CHECK(ui.tree==tree && ui.source==source && ui.caption==caption && ui.rows==rows && !memcmp(saved,tree,sizeof(*saved)));
        CHECK(select_requests==4 && posted==1);
        mpc_ui_exit_clear(&ui); /* Outer controller consumes/cancels the intent once. */
        CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.exit_action && gatemode==INPUT_MODE_MAP && select_requests==4);
    }
    HeapFree(GetProcessHeap(),0,saved);
    input=NAV_BACK;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.open && ui.exit_action==NAV_BACK && select_requests==4);mpc_ui_clear(&ui);
    recovery_fixtures();
    lazy_fixtures();
    native_list_exit_fixtures();
    printf("MAP_COUNTRY_UI checks=%u PASS; no EU5/native calls/input hooks/NVDA\n",checks);return 0;
}

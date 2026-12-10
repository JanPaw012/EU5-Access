/* Actual value-mailbox tab actor with explicit synthetic boundary stubs.
 * No EU5, input, server, campaign or NVDA. Native predicate substitutes
 * expose exact function/model/order and AL results; native button dispatch
 * itself is covered by the existing menu actor, not simulated as success. */
#define WIN32_LEAN_AND_MEAN
#define EU5ACCESS_MAP_COUNTRY_TAB_ACTIVATION_SELFTEST
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define MP_BACK 0u
#define MP_LIST 1u
typedef struct NgSessionIdentity {uintptr_t handler;uint32_t phase;} NgSessionIdentity;
typedef struct NgLobbyProof {NgSessionIdentity session;uintptr_t owner,model,layer,root,context;} NgLobbyProof;
typedef struct MapDocument {
    struct {NgLobbyProof proof;uintptr_t back,tab,list;} layout;
    struct {uintptr_t model;} vars;
    BOOL loaded,list_known,list_visible;
} MapDocument;
typedef struct MpCountrySource {
    uintptr_t source,array,owner,model;uint32_t count;
    struct {uintptr_t pointer;uint32_t fullref;} country[2];BOOL loaded;
} MpCountrySource;
typedef struct MpCountryPanelLayout {
    struct {uintptr_t widget;} tab[5];
    uintptr_t country,provider;uint32_t fullref,native_page;
    unsigned selected_tab;BOOL loaded;
} MpCountryPanelLayout;
typedef struct MpCountryTabBinding {uintptr_t widget;unsigned tab;uint64_t event_stamp,path_stamp;} MpCountryTabBinding;
typedef struct Found {uintptr_t root;unsigned count;} Found;
typedef struct ActivationRequest {
    Found found;struct {uintptr_t ok_button;} tester;
    BOOL map_action,map_select_action,map_read_action,map_panel_action,map_start_action,menu_action;
    ULONG_PTR map_read_serial;unsigned map_kind,entry_id;
    uintptr_t map_owner,map_model,map_handler,map_layer,map_root,map_context,map_back,map_tab,map_list,map_game_lobby;
    WCHAR label[64];LONG generation;HWND window;DWORD thread;
} ActivationRequest;
static const uintptr_t fixture_base=0x140000000ULL;
static MapDocument document;static MpCountrySource countries;static MpCountryPanelLayout panel;
static ActivationRequest posted;
static BOOL pending,focused,modifiers,surface_valid,source_valid,panel_valid,binding_valid;
static BOOL roots_valid,dialogs_empty,special_valid,code_valid,snapshot_valid,post_valid;
static LONG pause_generation,navigation_paused,activation_disabled;
static DWORD last_input_tick,ticks,hwnd_thread;
static unsigned checks,posts,predicate_calls,binding_reads,surface_reads,panel_reads,event_calls;
static unsigned char predicate_value[5];static unsigned predicate_order[5],mutate_after;
static BOOL getter_fault,mutate_focus,mutate_modifiers,mutate_generation;
static void check_failed(unsigned line,const char *condition) {fprintf(stderr,"FAIL line%u: %s\n",line,condition);exit(1);}
#define CHECK(x) do {++checks;if(!(x))check_failed((unsigned)__LINE__,#x);} while(0)
static HMODULE mpt_fixture_module(const WCHAR *unused) {(void)unused;return (HMODULE)fixture_base;}
#define GetModuleHandleW mpt_fixture_module
static BOOL activation_modifiers(void) {return modifiers;}
static BOOL activation_window_ready(HWND window,DWORD thread) {
    return focused && window==(HWND)1 && thread==GetCurrentThreadId() && hwnd_thread==thread;
}
static BOOL mp_country_name_thread_ready(LONG generation) {
    return !navigation_paused && !activation_disabled && generation==pause_generation &&
        hwnd_thread==GetCurrentThreadId() && focused;
}
static BOOL ok_game_code(uintptr_t address) {return code_valid && address>=fixture_base && address<fixture_base+0x1000000u;}
static BOOL ok_activation_pending(void) {return pending;}
static BOOL mp_snapshot(MapDocument *out) {if(!snapshot_valid)return FALSE;*out=document;return TRUE;}
static BOOL mp_surface_ready(const MapDocument *doc,unsigned kind) {
    ++surface_reads;return surface_valid && doc && kind==MP_BACK && !memcmp(doc,&document,sizeof(*doc));
}
static BOOL mp_request_matches(const ActivationRequest *r,const MapDocument *doc) {
    const NgLobbyProof *p=&doc->layout.proof;
    return r->map_kind==MP_LIST && r->map_owner==p->owner && r->map_model==p->model &&
        r->map_handler==p->session.handler && r->map_layer==p->layer && r->map_root==p->root &&
        r->map_context==p->context && r->map_back==doc->layout.back && r->map_tab==doc->layout.tab &&
        r->map_list==doc->layout.list && r->map_game_lobby==doc->vars.model;
}
static BOOL mp_country_source_header_current(const MapDocument *doc,const MpCountrySource *source) {
    return source_valid && doc && source && source->loaded && countries.loaded &&
        source->source==countries.source && source->array==countries.array && source->count==countries.count &&
        source->owner==doc->layout.proof.owner && source->model==doc->layout.proof.model;
}
static BOOL mpp_panel_layout(const MapDocument *doc,const MpCountrySource *source,MpCountryPanelLayout *out) {
    ++panel_reads;
    if(!panel_valid || !doc || !source || !mp_country_source_header_current(doc,source) ||
       memcmp(doc,&document,sizeof(*doc)) || memcmp(source,&countries,sizeof(*source))) return FALSE;
    *out=panel;return panel.loaded;
}
static BOOL mpt_button_binding_sample(const MapDocument *doc,uintptr_t button,unsigned tab,MpCountryTabBinding *out) {
    ++binding_reads;ZeroMemory(out,sizeof(*out));
    if(!binding_valid || !doc || memcmp(doc,&document,sizeof(*doc)) || tab>=5u || button!=panel.tab[tab].widget) return FALSE;
    out->widget=button;out->tab=tab;out->event_stamp=0x1234u;out->path_stamp=0x5678u;return TRUE;
}
static BOOL mpt_button_binding(const MapDocument *doc,uintptr_t button,unsigned tab) {
    MpCountryTabBinding value={0};return mpt_button_binding_sample(doc,button,tab,&value);
}
static BOOL mpt_binding_matches(const MpCountryTabBinding *a,const MpCountryTabBinding *b) {return !memcmp(a,b,sizeof(*a));}
static BOOL discover_gui_dialogs_from_roots(Found *out) {
    if(!roots_valid)return FALSE;out->root=document.layout.proof.root;out->count=1u;return TRUE;
}
static BOOL gui_roots_match_found(const Found *found) {return roots_valid && found->root==document.layout.proof.root && found->count==1u;}
static BOOL tool_dialogs_empty(const Found *found) {(void)found;return dialogs_empty;}
static BOOL read_exact(uintptr_t address,void *out,SIZE_T bytes) {
    if(!special_valid || address!=document.layout.proof.context+0xE0u || bytes!=8u)return FALSE;
    uintptr_t value=0x50000u;memcpy(out,&value,8u);return TRUE;
}
static BOOL object_name_is(uintptr_t address,const char *name) {return special_valid && address==0x50000u && !strcmp(name,"_tooltip_root_");}
static BOOL post_activation(HMODULE self,const ActivationRequest *r,DWORD tick) {
    (void)self;
    if(!post_valid || pending || !focused || modifiers || navigation_paused || activation_disabled ||
       hwnd_thread!=GetCurrentThreadId() || ticks-tick>=300u)return FALSE;
    posted=*r;posted.generation=pause_generation;posted.window=(HWND)1;posted.thread=hwnd_thread;
    ++posts;pending=TRUE;return TRUE;
}
static unsigned char mpt_fixture_predicate(uintptr_t fn,uintptr_t model) {
    static const unsigned getter[5]={0x6B06C0u,0xDD09A0u,0xDD09C0u,0xDD0980u,0xDD0990u};
    unsigned index=5u;
    for(unsigned i=0;i<5u;++i)if(fn==fixture_base+getter[i])index=i;
    CHECK(index<5u && model==document.vars.model && predicate_calls<5u);
    predicate_order[predicate_calls++]=index;
    if(getter_fault)RaiseException(0xE1234567u,0,0,NULL);
    if(mutate_after && predicate_calls==mutate_after) {
        if(mutate_focus)focused=FALSE;
        if(mutate_modifiers)modifiers=TRUE;
        if(mutate_generation)++pause_generation;
    }
    return predicate_value[index];
}
#include "map_country_tab_activation.inc"
/* Compile the exact readonly branch as well, with distinct resident names. */
#undef EU5ACCESS_MAP_COUNTRY_TAB_ACTIVATION
#define EU5ACCESS_READONLY_RESEARCH
#define MpCountryTabJob MptReadonlyJob
#define mpt_job mpt_readonly_job
#define mpt_serial mpt_readonly_serial
#define mpt_native_value mpt_readonly_native_value
#define mpt_native_current mpt_readonly_native_current
#define mpt_menu_state mpt_readonly_menu_state
#define request_mpt_action mpt_readonly_request
#define mpt_result_current mpt_readonly_result_current
#include "map_country_tab_activation.inc"
#undef MpCountryTabJob
#undef mpt_job
#undef mpt_serial
#undef mpt_native_value
#undef mpt_native_current
#undef mpt_menu_state
#undef request_mpt_action
#undef mpt_result_current
#undef EU5ACCESS_READONLY_RESEARCH
static void reset(void) {
    ZeroMemory(&document,sizeof(document));ZeroMemory(&countries,sizeof(countries));ZeroMemory(&panel,sizeof(panel));
    ZeroMemory(&posted,sizeof(posted));ZeroMemory(&mpt_job,sizeof(mpt_job));ZeroMemory(&mpt_readonly_job,sizeof(mpt_readonly_job));
    ZeroMemory(predicate_order,sizeof(predicate_order));ZeroMemory(predicate_value,sizeof(predicate_value));
    document.layout.proof.session.handler=0x60000u;document.layout.proof.session.phase=2u;
    document.layout.proof.owner=0x61000u;document.layout.proof.model=0x62000u;document.layout.proof.layer=0x63000u;
    document.layout.proof.root=0x64000u;document.layout.proof.context=0x65000u;
    document.layout.back=0x66000u;document.layout.tab=0x67000u;document.layout.list=0x68000u;
    document.vars.model=0x69000u;document.loaded=document.list_known=document.list_visible=TRUE;
    countries.source=0x70000u;countries.array=0x71000u;countries.owner=document.layout.proof.owner;
    countries.model=document.layout.proof.model;countries.count=2u;countries.loaded=TRUE;
    countries.country[0].pointer=0x80000u;countries.country[0].fullref=0x01000005u;
    countries.country[1].pointer=0x82000u;countries.country[1].fullref=0x03000006u;
    panel.country=countries.country[0].pointer;panel.fullref=countries.country[0].fullref;panel.provider=0x90000u;
    panel.selected_tab=0u;panel.native_page=0u;panel.loaded=TRUE;
    for(unsigned i=0;i<5u;++i)panel.tab[i].widget=0xA0000u+0x1000u*i;
    pending=modifiers=getter_fault=mutate_focus=mutate_modifiers=mutate_generation=FALSE;mutate_after=0;
    focused=surface_valid=source_valid=panel_valid=binding_valid=TRUE;
    roots_valid=dialogs_empty=special_valid=code_valid=snapshot_valid=post_valid=TRUE;
    navigation_paused=activation_disabled=0;pause_generation=7;hwnd_thread=GetCurrentThreadId();
    ticks=last_input_tick=10000u;predicate_value[0]=1u;
    posts=predicate_calls=binding_reads=surface_reads=panel_reads=event_calls=0;mpt_serial=mpt_readonly_serial=0;
}
static ULONG_PTR request(unsigned tab) {
    ULONG_PTR serial=0;CHECK(request_mpt_action(NULL,&document,&countries,&panel,tab,&serial));
    CHECK(serial && posts==1u && pending && mpt_job.serial==serial && mpt_job.tab==tab);return serial;
}
static BOOL state(const ActivationRequest *r) {
    uintptr_t button=0,context=0,root=0,special=0;
    BOOL ok=mpt_menu_state(r,&button,&context,&root,&special);
    if(ok)CHECK(button==r->tester.ok_button && context==document.layout.proof.context && root==document.layout.proof.root && special==0x50000u);
    return ok;
}
static void select_page(unsigned tab) {panel.selected_tab=tab;panel.native_page=mpt_native_value(tab);}
int main(void) {
    for(unsigned tab=0;tab<5u;++tab) {
        reset();ULONG_PTR serial=request(tab);CHECK(posted.map_action && posted.map_panel_action && posted.menu_action &&
            !posted.map_read_action && !posted.map_select_action && posted.map_read_serial==serial && posted.entry_id==109u+tab);
        CHECK(posted.map_game_lobby==document.vars.model && posted.tester.ok_button==panel.tab[tab].widget);
        CHECK(state(&posted) && predicate_calls==5u && !event_calls);
        for(unsigned i=0;i<5u;++i)CHECK(predicate_order[i]==i);
    }
    for(unsigned selected=0;selected<5u;++selected) {
        reset();select_page(selected);ZeroMemory(predicate_value,sizeof(predicate_value));predicate_value[selected]=1u;
        ULONG_PTR prepared=request((selected+1u)%5u);CHECK(prepared && state(&posted) && predicate_calls==5u);
        static const unsigned native_page[5]={0u,3u,4u,1u,2u};
        CHECK(mpt_native_value(selected)==native_page[selected]);
    }
    /* All data required later is an owned value copy, not caller heap data. */
    reset();MapDocument argument_doc=document;MpCountrySource argument_source=countries;MpCountryPanelLayout argument_panel=panel;
    ULONG_PTR serial=0;CHECK(request_mpt_action(NULL,&argument_doc,&argument_source,&argument_panel,1u,&serial));
    ZeroMemory(&argument_doc,sizeof(argument_doc));ZeroMemory(&argument_source,sizeof(argument_source));ZeroMemory(&argument_panel,sizeof(argument_panel));
    CHECK(!memcmp(&mpt_job.document,&document,sizeof(document)) && !memcmp(&mpt_job.source,&countries,sizeof(countries)) &&
        !memcmp(&mpt_job.layout,&panel,sizeof(panel)) && state(&posted));
    CHECK(!mpt_result_current(&document,&countries,serial));
    ++event_calls; /* a void full native event alone does not prove a page */
    CHECK(!mpt_result_current(&document,&countries,serial));select_page(1u);
    CHECK(mpt_result_current(&document,&countries,serial));
    for(unsigned bad=0;bad<18u;++bad) {
        reset();serial=request(1u);
        if(bad==0)posted.thread=0;
        if(bad==1)hwnd_thread=0;
        if(bad==2)focused=FALSE;
        if(bad==3)modifiers=TRUE;
        if(bad==4)++pause_generation;
        if(bad==5)navigation_paused=1;
        if(bad==6)activation_disabled=1;
        if(bad==7)posted.window=(HWND)2;
        if(bad==8)++posted.map_read_serial;
        if(bad==9)posted.map_read_action=TRUE;
        if(bad==10)posted.map_select_action=TRUE;
        if(bad==11)posted.menu_action=FALSE;
        if(bad==12)posted.map_panel_action=FALSE;
        if(bad==13)posted.map_action=FALSE;
        if(bad==14)++posted.map_game_lobby;
        if(bad==15)++posted.map_model;
        if(bad==16)posted.label[0]=L'X';
        if(bad==17)posted.map_kind=MP_BACK;
        CHECK(!state(&posted) && !predicate_calls && !event_calls);
    }
    for(unsigned bad=0;bad<8u;++bad) {
        reset();serial=request(1u);
        if(bad==0)snapshot_valid=FALSE;
        if(bad==1)source_valid=FALSE;
        if(bad==2)panel_valid=FALSE;
        if(bad==3)binding_valid=FALSE;
        if(bad==4)surface_valid=FALSE;
        if(bad==5)++panel.country;
        if(bad==6)++document.layout.proof.session.phase;
        if(bad==7)++mpt_job.binding.event_stamp;
        CHECK(!state(&posted) && !predicate_calls && !event_calls);
    }
    /* Each getter must return strict AL0/1, exactly one in native order. */
    for(unsigned bad=0;bad<7u;++bad) {
        reset();serial=request(1u);
        if(bad<5u)predicate_value[bad]=2u;
        if(bad==5)predicate_value[0]=0u;
        if(bad==6)predicate_value[1]=1u;
        CHECK(!state(&posted) && predicate_calls>0u && predicate_calls<=5u && !event_calls);
    }
    reset();serial=request(1u);code_valid=FALSE;CHECK(!state(&posted) && !predicate_calls);
    for(unsigned changed=0;changed<3u;++changed) {
        reset();serial=request(1u);mutate_after=3u;
        if(changed==0)mutate_focus=TRUE;if(changed==1)mutate_modifiers=TRUE;if(changed==2)mutate_generation=TRUE;
        CHECK(!state(&posted) && predicate_calls==5u && !event_calls);
    }
    reset();serial=request(1u);getter_fault=TRUE;CHECK(!state(&posted) && predicate_calls==1u && activation_disabled && !event_calls);
    for(unsigned bad=0;bad<14u;++bad) {
        reset();serial=request(1u);select_page(1u);CHECK(mpt_result_current(&document,&countries,serial));
        if(bad==0)++serial;
        if(bad==1)panel.native_page=0u;
        if(bad==2)panel.selected_tab=0u;
        if(bad==3)++panel.country;
        if(bad==4)++panel.provider;
        if(bad==5)++panel.fullref;
        if(bad==6)++document.layout.proof.session.phase;
        if(bad==7)++document.layout.proof.session.handler;
        if(bad==8)++document.layout.proof.owner;
        if(bad==9)++document.vars.model;
        if(bad==10)++countries.source;
        if(bad==11)++countries.array;
        if(bad==12)source_valid=FALSE;
        if(bad==13)++countries.count;
        CHECK(!mpt_result_current(&document,&countries,serial));
    }
    for(unsigned bad=0;bad<12u;++bad) {
        reset();serial=0;
        if(bad==0)pending=TRUE;
        if(bad==1)surface_valid=FALSE;
        if(bad==2)panel_valid=FALSE;
        if(bad==3)binding_valid=FALSE;
        if(bad==4)roots_valid=FALSE;
        if(bad==5)dialogs_empty=FALSE;
        if(bad==6)post_valid=FALSE;
        if(bad==7)focused=FALSE;
        if(bad==8)modifiers=TRUE;
        if(bad==9)navigation_paused=1;
        if(bad==10)hwnd_thread=0;
        if(bad==11)last_input_tick=ticks-300u;
        CHECK(!request_mpt_action(NULL,&document,&countries,&panel,1u,&serial) && !serial && !posts && !predicate_calls && !event_calls);
    }
    reset();serial=0;CHECK(!request_mpt_action(NULL,&document,&countries,&panel,5u,&serial));
    CHECK(!request_mpt_action(NULL,&document,&countries,&panel,1u,NULL));
    CHECK(!request_mpt_action(NULL,NULL,&countries,&panel,1u,&serial));
    CHECK(!request_mpt_action(NULL,&document,NULL,&panel,1u,&serial));
    CHECK(!request_mpt_action(NULL,&document,&countries,NULL,1u,&serial));
    reset();mpt_serial=(ULONG_PTR)-1;serial=request(1u);CHECK(serial==1u);
    /* Readonly branch can prepare a value request but cannot authorize its
     * native event, even with matching synthetic UI and strict page getters. */
    reset();serial=0;CHECK(mpt_readonly_request(NULL,&document,&countries,&panel,1u,&serial));
    CHECK(serial && !mpt_readonly_native_current(&posted,&panel) && !predicate_calls);
    uintptr_t button=0,context=0,root=0,special=0;
    CHECK(!mpt_readonly_menu_state(&posted,&button,&context,&root,&special) && !predicate_calls && !event_calls);
    CHECK(!mpt_readonly_result_current(&document,&countries,serial));select_page(1u);
    CHECK(mpt_readonly_result_current(&document,&countries,serial) && !predicate_calls && !event_calls);
    printf("MAP_COUNTRY_TAB_ACTIVATION checks=%u PASS; actual actor, explicit boundary/predicate substitutes only\n",checks);
    return 0;
}

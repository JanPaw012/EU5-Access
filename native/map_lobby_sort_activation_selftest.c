/* Real sort actor with pure reduced dependency services. No native calls. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define BASE ((uintptr_t)0x140000000ULL)
#define MP_COUNTRY_LIMIT 2u
#define MLS_KEY_COUNT 5u
enum {MLS_KIND_FIRST=200u,MLS_KIND_END=205u,MP_LIST=1};
static const WCHAR *const mls_labels[5]={L"Nazwa kraju",L"Trudność",L"Typ kraju",L"Ludność",L"Unikalna zawartość"};
typedef struct NgSessionIdentity {uintptr_t idler,handler;} NgSessionIdentity;
typedef struct NgLobbyProof {NgSessionIdentity session;uintptr_t model,owner,root,context,layer;} NgLobbyProof;
typedef struct MapLayout {NgLobbyProof proof;uintptr_t back,tab,list;} MapLayout;
typedef struct MapDocument {MapLayout layout;struct {uintptr_t model;BOOL known,selected;}vars;BOOL loaded,list_known,list_visible;} MapDocument;
#define FH_FIELDS uintptr_t array,allocator;int32_t capacity_metadata,count;unsigned stamp
typedef struct MpCountrySourceHeader {FH_FIELDS;} MpCountrySourceHeader;
typedef struct MpCountryMember {uintptr_t pointer;uint32_t fullref;} MpCountryMember;
typedef struct MpCountrySource {FH_FIELDS;MpCountryMember country[MP_COUNTRY_LIMIT];BOOL loaded;} MpCountrySource;
#undef FH_FIELDS
typedef struct MleSelected {struct {uintptr_t provider;uint32_t fullref;}tuple;MpCountryMember member;uintptr_t database,country;unsigned index;BOOL empty;} MleSelected;
typedef struct MlsBinding {uintptr_t button,model;uint32_t default_direction;unsigned stamp;} MlsBinding;
typedef struct MlsState {struct {unsigned key;}active;uintptr_t key_array;int32_t key_count;uint32_t direction,dirty;} MlsState;
typedef struct MgrView {unsigned state;} MgrView;
typedef struct Found {BOOL ready;} Found;
typedef struct ActivationRequest {
    Found found;struct {uintptr_t ok_button;}tester;unsigned entry_id,map_kind;ULONG_PTR map_read_serial;
    BOOL menu_action,map_action,confirmed,map_rules_action,map_rules_control,map_start_action,map_panel_action;
    BOOL map_select_action,map_read_action,map_overview_read,map_content_category_action;
    uintptr_t map_owner,map_model,map_handler,map_layer,map_root,map_context,map_back,map_tab,map_list,map_game_lobby;
    WCHAR label[64];LONG generation;HWND window;DWORD thread;
} ActivationRequest;
#ifndef EU5ACCESS_MLS_REAL_RDS_SELFTEST
typedef struct RdsScope {unsigned marker;} RdsScope;
static RdsScope scope;
#endif
static volatile LONG pause_generation,navigation_paused;
static DWORD last_input_tick=100u;
static BOOL focused=TRUE,graph=TRUE,source_ok=TRUE,bind_ok=TRUE,final_ok=TRUE,surface_ok=TRUE,post_ok=TRUE,modifiers,transport_pending,sp=TRUE;
static BOOL read_surface_ok=TRUE;
static BOOL own_row_popup,foreign_popup,row_popup_proved=TRUE;
static BOOL mgr_view_busy,view_update_busy;
static unsigned checks,posts,view_state=1u;
static uint32_t selected_ref=10u,defaults[5]={1u,1u,1u,1u,1u};
static uintptr_t key_model[5];
static MapDocument live;
static MpCountrySource native_source;
static MlsState native_state;
static ActivationRequest issued;
static _Alignas(8) unsigned char context_bytes[0x500];
static BOOL own_window_foreground(void){return focused;}
static BOOL mls_kind(unsigned k){return k>=MLS_KIND_FIRST && k<MLS_KIND_END;}
static BOOL read_exact(uintptr_t at,void *out,SIZE_T bytes){SIZE_T got=0;return ReadProcessMemory(GetCurrentProcess(),(LPCVOID)at,out,bytes,&got) && got==bytes;}
#ifndef EU5ACCESS_MLS_REAL_RDS_SELFTEST
static RdsScope *rds_begin(void){return &scope;}
static BOOL rds_finish(RdsScope *s,BOOL provisional){return s==&scope && provisional && final_ok;}
#endif
static BOOL mp_snapshot(MapDocument *out){ZeroMemory(out,sizeof(*out));if(!graph)return FALSE;*out=live;return TRUE;}
static BOOL mgr_owner_matches(const MapDocument *a,const MapDocument *b){return a && b && !memcmp(a,b,sizeof(*a));}
static BOOL mps_single_player(const MapDocument *d){return sp && graph && d && !memcmp(d,&live,sizeof(*d));}
#ifdef EU5ACCESS_MLS_REAL_RDS_SELFTEST
static BOOL mls_fixture_view_sample(const MapDocument *,MgrView *);
static BOOL mgr_view_snapshot(const MapDocument *d,MgrView *out){return mls_fixture_view_sample(d,out);}
#else
static BOOL mgr_view_snapshot(const MapDocument *d,MgrView *out){mgr_view_busy=view_update_busy;out->state=view_state;return !view_update_busy && mps_single_player(d);}
#endif
static BOOL mp_country_source_header_current(const MapDocument *d,const MpCountrySource *s){return source_ok && d && !memcmp(d,&live,sizeof(*d)) && s && s->loaded && !memcmp(s,&native_source,sizeof(MpCountrySourceHeader));}
static BOOL mp_country_source_header_read(const MapDocument *d,MpCountrySourceHeader *out){if(!source_ok || !d || memcmp(d,&live,sizeof(*d)))return FALSE;memcpy(out,&native_source,sizeof(*out));return TRUE;}
static BOOL mp_country_source_load(const MapDocument *d,MpCountrySource *out){ZeroMemory(out,sizeof(*out));if(!source_ok || !d || memcmp(d,&live,sizeof(*d)))return FALSE;*out=native_source;return TRUE;}
static BOOL mle_selected(const MapDocument *d,const MpCountrySource *s,MleSelected *out){
    ZeroMemory(out,sizeof(*out));out->index=UINT32_MAX;if(!mp_country_source_header_current(d,s))return FALSE;
    if(selected_ref==UINT32_MAX){out->empty=TRUE;out->tuple.fullref=UINT32_MAX;return TRUE;}
    for(unsigned i=0;i<(unsigned)s->count;++i)if(s->country[i].fullref==selected_ref) {
        if(memcmp(&s->country[i],&native_source.country[i],sizeof(MpCountryMember)))return FALSE;
        out->index=i;out->member=s->country[i];out->tuple.provider=0x90000u;out->tuple.fullref=selected_ref;
        out->country=s->country[i].pointer;out->database=0xA0000u;return TRUE;
    }
    return FALSE;
}
static BOOL mls_state(const MpCountrySourceHeader *s,MlsState *out){if(!source_ok || !s || memcmp(s,&native_source,sizeof(*s)))return FALSE;*out=native_state;return TRUE;}
static BOOL mls_binding_sample(const MapDocument *d,const MpCountrySourceHeader *s,unsigned i,MlsBinding *out){
    ZeroMemory(out,sizeof(*out));if(!bind_ok || i>=5u || !graph || !d || memcmp(d,&live,sizeof(*d)) || memcmp(s,&native_source,sizeof(*s)))return FALSE;
    out->button=0x30000u+i*8u;out->model=key_model[i];out->default_direction=defaults[i];out->stamp=7u;return TRUE;
}
static BOOL mls_binding_matches(const MlsBinding *a,const MlsBinding *b){return a && b && !memcmp(a,b,sizeof(*a));}
static BOOL fixture_surface_context(const MapDocument *d,const uintptr_t f[2]){return focused && d && !memcmp(d,&live,sizeof(*d)) && f && f[0] && f[0]==f[1];}
static BOOL mp_surface_ready_extra(const MapDocument *d,unsigned k,const uintptr_t f[2]){return surface_ok && !own_row_popup && !foreign_popup && k==MP_LIST && fixture_surface_context(d,f);}
static BOOL mp_read_surface_ready_extra(const MapDocument *d,unsigned k,const uintptr_t f[2]){return read_surface_ok && !foreign_popup && (!own_row_popup || row_popup_proved) && k==MP_LIST && fixture_surface_context(d,f);}
/* Reduced service for the separately tested physical row proof. This is
 * only admission to mls_menu_state; no NativePick/event result is faked. */
static BOOL mp_sort_pick_surface_ready_extra(const MapDocument *d,const uintptr_t f[2]){
    return mp_surface_ready_extra(d,MP_LIST,f) || (surface_ok && own_row_popup && row_popup_proved &&
        !foreign_popup && fixture_surface_context(d,f));
}
static BOOL mp_country_name_thread_ready(LONG gen){return focused && !navigation_paused && gen==pause_generation;}
static BOOL activation_window_ready(HWND w,DWORD t){return focused && w==(HWND)(uintptr_t)1u && t==2u;}
static BOOL activation_modifiers(void){return modifiers;}
static BOOL gui_roots_match_found(const Found *f){return graph && f->ready;}
static BOOL tool_dialogs_empty(const Found *f){return f->ready;}
static BOOL discover_gui_dialogs_from_roots(Found *f){f->ready=graph;return graph;}
static BOOL object_name_is(uintptr_t object,const char *name){(void)name;return object==0x70000u;}
static BOOL ok_activation_pending(void){return transport_pending;}
static BOOL post_activation(HMODULE self,ActivationRequest *r,DWORD tick){(void)self;if(!post_ok || transport_pending || tick!=100u)return FALSE;++posts;issued=*r;issued.generation=pause_generation;issued.window=(HWND)(uintptr_t)1u;issued.thread=2u;return TRUE;}
static BOOL mle_request_identity(const ActivationRequest *r,const MapDocument *d){return r->map_owner==d->layout.proof.owner && r->map_model==d->layout.proof.model && r->map_handler==d->layout.proof.session.handler && r->map_root==d->layout.proof.root && r->map_context==d->layout.proof.context && r->map_layer==d->layout.proof.layer && r->map_back==d->layout.back && r->map_tab==d->layout.tab && r->map_list==d->layout.list && r->map_game_lobby==d->vars.model;}
#include "map_lobby_sort_activation.inc"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#x);exit(1);}}while(0)
static void reset(void) {
    focused=graph=source_ok=bind_ok=final_ok=surface_ok=read_surface_ok=post_ok=sp=TRUE;modifiers=transport_pending=FALSE;
    own_row_popup=foreign_popup=FALSE;row_popup_proved=TRUE;
    pause_generation=navigation_paused=0;posts=0u;view_state=1u;selected_ref=10u;mgr_view_busy=view_update_busy=FALSE;
    ZeroMemory(&live,sizeof(live));live.loaded=live.list_known=live.list_visible=live.vars.known=live.vars.selected=TRUE;
    live.vars.model=0xB0000u;live.layout.proof=(NgLobbyProof){.session={.idler=1u,.handler=2u},.model=3u,.owner=4u,.root=5u,.context=(uintptr_t)context_bytes,.layer=6u};
    live.layout.back=7u;live.layout.tab=8u;live.layout.list=9u;
    uintptr_t tooltip=0x70000u;memcpy(context_bytes+0xE0u,&tooltip,8u);
    ZeroMemory(&native_source,sizeof(native_source));native_source.stamp=1u;native_source.count=2;native_source.loaded=TRUE;native_source.array=0x50000u;
    native_source.country[0]=(MpCountryMember){.pointer=0x60000u,.fullref=10u};native_source.country[1]=(MpCountryMember){.pointer=0x60100u,.fullref=11u};
    native_state=(MlsState){.active={4u},.key_array=0x80000u,.key_count=6,.direction=1u};
    const unsigned definition[5]={2u,1u,5u,4u,0u};for(unsigned i=0;i<5u;++i)key_model[i]=native_state.key_array+definition[i]*0x40u;
    SecureZeroMemory(&mls_job,sizeof(mls_job));ZeroMemory(&issued,sizeof(issued));
}
static void test_row_popup_precondition(void) {
    reset();own_row_popup=TRUE;MpCountrySource before=native_source,out={0};
    MlsSnapshot proof={0};MlsState state={0};MapDocument doc={0};ULONG_PTR serial=0;
    CHECK(mls_read_snapshot(&live,&before,3u,&proof));
    uintptr_t focus[2]={proof.binding.button,proof.binding.button};
    CHECK(!mp_surface_ready_extra(&live,MP_LIST,focus) && mp_sort_pick_surface_ready_extra(&live,focus));
    CHECK(request_mls_action(NULL,&before,&proof,&serial) && serial && posts==1u);
    CHECK(issued.menu_action && issued.map_action && issued.confirmed && issued.map_kind==203u && issued.entry_id==125u &&
          !issued.map_select_action && !issued.map_read_action && !issued.map_overview_read && !issued.map_content_category_action);
    uintptr_t button=0,context=0,root=0,special=0;
    CHECK(mls_menu_state(&issued,&button,&context,&root,&special) && button==proof.binding.button && posts==1u);
    /* A successful request/precondition is not an event or an ACK. */
    CHECK(!mls_result_current(serial,&out,&state,&doc) && !out.loaded && posts==1u);
    native_state.active.key=3u;
    CHECK(mls_result_current(serial,&out,&state,&doc) && out.loaded && posts==1u);
    foreign_popup=TRUE;
    CHECK(!mls_menu_state(&issued,&button,&context,&root,&special) &&
          !mls_result_current(serial,&out,&state,&doc) && !out.loaded && posts==1u);
    for(unsigned bad=0;bad<7u;++bad) {
        reset();own_row_popup=TRUE;before=native_source;
        CHECK(mls_read_snapshot(&live,&before,3u,&proof));
        if(bad==0u)row_popup_proved=FALSE;if(bad==1u)foreign_popup=TRUE;
        if(bad==2u)++native_source.stamp;if(bad==3u)native_source.country[0].pointer+=8u;
        if(bad==4u)key_model[3]+=0x40u;if(bad==5u)transport_pending=TRUE;if(bad==6u)final_ok=FALSE;
        CHECK(!request_mls_action(NULL,&before,&proof,&serial) && !serial && !posts && !mls_job.serial);
        CHECK(!mls_menu_state(&issued,&button,&context,&root,&special) && !posts);
        if(bad<2u) {
            memset(&proof,0xCC,sizeof(proof));MlsSnapshot zero={0};
            CHECK(!mls_read_snapshot(&live,&before,3u,&proof) && !memcmp(&proof,&zero,sizeof(zero)));
        }
    }
    reset();own_row_popup=TRUE;before=native_source;CHECK(mls_read_snapshot(&live,&before,3u,&proof));
    row_popup_proved=FALSE;CHECK(!request_mls_action(NULL,&before,&proof,&serial) && !posts);
    row_popup_proved=TRUE;CHECK(!posts && !serial && !mls_job.serial); /* No deferred post after recovery. */
    CHECK(mls_read_snapshot(&live,&before,3u,&proof) && request_mls_action(NULL,&before,&proof,&serial) && posts==1u);
    issued.map_select_action=TRUE;CHECK(!mls_menu_state(&issued,&button,&context,&root,&special) && posts==1u);
}
int main(void) {
    reset();MpCountrySource before=native_source,out={0};MlsSnapshot proof={0};MlsState state={0};MapDocument doc={0};
    CHECK(mls_snapshot(&live,&before,3u,&proof) && proof.expected_direction==1u && proof.binding.model==native_state.key_array+4u*0x40u);
    ULONG_PTR serial=0;CHECK(request_mls_action(NULL,&before,&proof,&serial) && posts==1u && serial);
    uintptr_t button=0,context=0,root=0,special=0;CHECK(mls_menu_state(&issued,&button,&context,&root,&special) && button==proof.binding.button);
    MpCountryMember swap=native_source.country[0];native_source.country[0]=native_source.country[1];native_source.country[1]=swap;
    native_state.active.key=3u;CHECK(mls_result_current(serial,&out,&state,&doc) && out.country[1].fullref==10u && posts==1u);
    CHECK(!mls_menu_state(&issued,&button,&context,&root,&special)); /* A changed order cannot re-authorize old input. */
    native_state.dirty=2u;CHECK(!mls_result_current(serial,&out,&state,&doc));native_state.dirty=0u;
    native_state.direction=0u;CHECK(!mls_result_current(serial,&out,&state,&doc));native_state.direction=1u;
    native_state.active.key=2u;CHECK(!mls_result_current(serial,&out,&state,&doc));native_state.active.key=3u;
    native_state.key_array+=0x10000u;CHECK(!mls_result_current(serial,&out,&state,&doc));native_state.key_array-=0x10000u;
    native_state.key_count=4;CHECK(!mls_result_current(serial,&out,&state,&doc));native_state.key_count=6;
    selected_ref=11u;CHECK(!mls_result_current(serial,&out,&state,&doc));selected_ref=10u;
    native_source.country[0].fullref+=0x01000000u;CHECK(!mls_result_current(serial,&out,&state,&doc));
    reset();before=native_source;CHECK(mls_snapshot(&live,&before,4u,&proof) && !proof.expected_direction);
    CHECK(request_mls_action(NULL,&before,&proof,&serial));native_state.direction=0u;
    CHECK(mls_result_current(serial,&out,&state,&doc)); /* Same order/ties do not require a digest change. */
    for(unsigned bad=0;bad<12u;++bad) {
        reset();before=native_source;
        if(bad==0u)focused=FALSE;if(bad==1u)navigation_paused=1;if(bad==2u)graph=FALSE;
        if(bad==3u)source_ok=FALSE;if(bad==4u)bind_ok=FALSE;if(bad==5u)final_ok=FALSE;
        if(bad==6u)surface_ok=FALSE;if(bad==7u)sp=FALSE;if(bad==8u)view_state=2u;
        if(bad==9u)native_state.dirty=2u;if(bad==10u)key_model[3]+=1u;if(bad==11u)key_model[3]=native_state.key_array+6u*0x40u;
        memset(&proof,0xCC,sizeof(proof));CHECK(!mls_snapshot(&live,&before,3u,&proof));
        MlsSnapshot zero={0};CHECK(!memcmp(&proof,&zero,sizeof(zero)) && !posts);
    }
    reset();before=native_source;CHECK(mls_snapshot(&live,&before,3u,&proof));post_ok=FALSE;
    CHECK(!request_mls_action(NULL,&before,&proof,&serial) && !posts && !mls_job.serial && !serial);
    reset();before=native_source;CHECK(mls_snapshot(&live,&before,3u,&proof));++pause_generation;
    CHECK(!request_mls_action(NULL,&before,&proof,&serial) && !posts);
    reset();before=native_source;CHECK(mls_snapshot(&live,&before,3u,&proof));CHECK(request_mls_action(NULL,&before,&proof,&serial));
    issued.confirmed=FALSE;CHECK(!mls_menu_state(&issued,&button,&context,&root,&special));issued.confirmed=TRUE;
    issued.map_kind=204u;CHECK(!mls_menu_state(&issued,&button,&context,&root,&special));
    final_ok=FALSE;CHECK(!mls_result_current(serial,&out,&state,&doc));
    reset();before=native_source;surface_ok=FALSE;
    CHECK(mls_read_snapshot(&live,&before,3u,&proof) && proof.binding.model==key_model[3]);
    CHECK(!request_mls_action(NULL,&before,&proof,&serial) && !posts && !serial && !mls_job.serial);
    MlsSnapshot strict={0};CHECK(!mls_snapshot(&live,&before,3u,&strict));
    read_surface_ok=FALSE;memset(&proof,0xCC,sizeof(proof));
    CHECK(!mls_read_snapshot(&live,&before,3u,&proof));MlsSnapshot zero={0};CHECK(!memcmp(&proof,&zero,sizeof(zero)) && !posts);
    reset();before=native_source;final_ok=FALSE;memset(&proof,0xCC,sizeof(proof));
    CHECK(!mls_read_snapshot(&live,&before,3u,&proof) && !memcmp(&proof,&zero,sizeof(zero)) && !posts);
    test_row_popup_precondition();
    printf("map_lobby_sort_activation_selftest: %u checks PASS; native_calls=0 game_start=0\n",checks);return 0;
}

/* Real actor over reduced pure dependency services. Mode lookup uses local
 * buffers through the real actor reader. No EU5, HWND event or native call. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define BASE ((uintptr_t)0x140000000ULL)
enum {MLE_RANDOM=100u,MLE_OBSERVER,MLE_CLEAR,MLE_KIND_END,MP_BACK=2};
typedef struct NgSessionIdentity {uintptr_t idler,handler;} NgSessionIdentity;
typedef struct NgLobbyProof {NgSessionIdentity session;uintptr_t model,owner,root,context,layer,record;uint32_t type;} NgLobbyProof;
typedef struct MapLayout {NgLobbyProof proof;uintptr_t back,tab,list;} MapLayout;
typedef struct MapDocument {MapLayout layout;struct {uintptr_t model;uint32_t type;BOOL known;}vars;BOOL loaded;} MapDocument;
#define FH_FIELDS unsigned stamp;int32_t count
typedef struct MpCountrySourceHeader {FH_FIELDS;} MpCountrySourceHeader;
typedef struct MpCountryMember {uintptr_t pointer;uint32_t fullref;} MpCountryMember;
typedef struct MpCountrySource {FH_FIELDS;MpCountryMember country[2];BOOL loaded;} MpCountrySource;
#undef FH_FIELDS
typedef struct MpCountrySelection {uintptr_t provider;uint32_t fullref;} MpCountrySelection;
typedef struct MpCountrySelectIdentity {uintptr_t provider,database;} MpCountrySelectIdentity;
typedef struct MleBinding {struct {uintptr_t button;}event;BOOL visible;} MleBinding;
typedef struct MgrView {unsigned state;} MgrView;
typedef struct Found {BOOL ready;} Found;
typedef struct ActivationRequest {
    Found found;struct {uintptr_t ok_button;} tester;
    unsigned entry_id,map_kind;ULONG_PTR map_read_serial;
    BOOL menu_action,map_action,confirmed,map_rules_action,map_rules_control,map_start_action,map_panel_action;
    BOOL map_select_action,map_read_action,map_overview_read,map_content_category_action;
    uintptr_t map_owner,map_model,map_handler,map_layer,map_root,map_context,map_back,map_tab,map_list,map_game_lobby;
    WCHAR label[64];LONG generation;HWND window;DWORD thread;
} ActivationRequest;
typedef struct RdsScope {unsigned marker;} RdsScope;
static RdsScope scope;
static volatile LONG pause_generation,navigation_paused;
static DWORD last_input_tick=100u;
static BOOL focused=TRUE,graph=TRUE,source_ok=TRUE,binding_ok=TRUE,surface_ok=TRUE,final_ok=TRUE,post_ok=TRUE,modifiers;
static BOOL transport_pending;
static unsigned checks,posts,member_checks;
static uint32_t multiplayer,prep;
static uintptr_t content_global,database_global;
static _Alignas(8) unsigned char idler[0x20],service[0x4B8],player[0x58],content[0x100],game[0xA10],view[0x80],context[0xE8],provider[8],country[2][8];
static uintptr_t players[1];static uint32_t content_ids[2];
static MapDocument live;static MpCountrySource source;static ActivationRequest issued;
static unsigned view_state=1u;
static void putp(unsigned char *at,unsigned off,uintptr_t value){memcpy(at+off,&value,8u);}
static void put32(unsigned char *at,unsigned off,uint32_t value){memcpy(at+off,&value,4u);}
static BOOL read_exact(uintptr_t at,void *out,SIZE_T bytes) {
    if(at==BASE+0x8393A80u && bytes==4u){memcpy(out,&multiplayer,4u);return TRUE;}
    if(at==BASE+0x8393A8Cu && bytes==1u){memcpy(out,&prep,1u);return TRUE;}
    if(at==BASE+0x7601780u && bytes==8u){memcpy(out,&content_global,8u);return TRUE;}
    if(at==BASE+0x83B3E58u && bytes==8u){memcpy(out,&database_global,8u);return TRUE;}
    if(at==BASE+0x65FBB28u+8u && bytes==8u){uintptr_t fn=BASE+0x38AA340u;memcpy(out,&fn,8u);return TRUE;}
    SIZE_T got=0;return ReadProcessMemory(GetCurrentProcess(),(LPCVOID)at,out,bytes,&got) && got==bytes;
}
static BOOL ld_pointer(uintptr_t p){return p>=0x10000u && p<=0x00007FFFFFFFFFFFULL;}
static BOOL ng_session_typed(uintptr_t p,unsigned rva,uintptr_t *out){return read_exact(p,out,8u) && *out==BASE+rva;}
static RdsScope *rds_begin(void){return &scope;}
static BOOL rds_finish(RdsScope *s,BOOL provisional){return s==&scope && provisional && final_ok;}
static BOOL own_window_foreground(void){return focused;}
static BOOL mle_kind(unsigned k){return k>=MLE_RANDOM && k<MLE_KIND_END;}
static const WCHAR *mle_label(unsigned k){return k==MLE_RANDOM?L"Losowy kraj":k==MLE_OBSERVER?L"Tryb obserwatora":k==MLE_CLEAR?L"Wyczyść obserwowany kraj":NULL;}
static BOOL mp_snapshot(MapDocument *out){ZeroMemory(out,sizeof(*out));if(!graph)return FALSE;*out=live;return TRUE;}
static BOOL mp_document_current(const MapDocument *doc){return graph && doc && !memcmp(doc,&live,sizeof(live));}
static BOOL mgr_owner_matches(const MapDocument *a,const MapDocument *b){return a && b && !memcmp(a,b,sizeof(*a));}
static BOOL mgr_view_snapshot(const MapDocument *d,MgrView *out){out->state=view_state;return mp_document_current(d);}
static BOOL mp_country_source_header_current(const MapDocument *doc,const MpCountrySource *s){return source_ok && mp_document_current(doc) && s && s->loaded && s->stamp==source.stamp && s->count==2;}
static BOOL mpcs_selection_read(uintptr_t model,MpCountrySelection *out){ZeroMemory(out,sizeof(*out));return read_exact(model+0x68u,&out->provider,8u) && read_exact(model+0x70u,&out->fullref,4u);}
static BOOL mpcs_resolve(uintptr_t database,uint32_t ref,uintptr_t *out){if(database!=database_global || ref<10u || ref>11u)return FALSE;*out=(uintptr_t)country[ref-10u];return TRUE;}
static BOOL mp_country_member_current(const MapDocument *doc,const MpCountrySource *s,unsigned index){++member_checks;return mp_country_source_header_current(doc,s) && index<2u && s->country[index].pointer==(uintptr_t)country[index] && s->country[index].fullref==10u+index;}
static BOOL mpcs_identity(const MpCountryMember *m,MpCountrySelectIdentity *out){if(!m || m->fullref<10u || m->fullref>11u)return FALSE;out->provider=(uintptr_t)provider;out->database=database_global;return TRUE;}
static BOOL mle_binding_sample(const MapDocument *doc,unsigned kind,BOOL active,MleBinding *out){ZeroMemory(out,sizeof(*out));if(!binding_ok || !mp_document_current(doc) || !mle_kind(kind))return FALSE;out->event.button=0x30000u+kind*8u;out->visible=kind!=MLE_CLEAR || !!(player[0x28u]&0x20u);return !active || out->visible;}
static BOOL mle_binding_matches(const MleBinding *a,const MleBinding *b){return a && b && !memcmp(a,b,sizeof(*a));}
static BOOL mp_surface_ready_extra(const MapDocument *doc,unsigned kind,const uintptr_t focus[2]){(void)kind;return surface_ok && focused && mp_document_current(doc) && focus && focus[0]==focus[1];}
static BOOL mp_country_name_thread_ready(LONG generation){return focused && !navigation_paused && generation==pause_generation;}
static BOOL activation_window_ready(HWND window,DWORD thread){return focused && window==(HWND)(uintptr_t)1u && thread==2u;}
static BOOL activation_modifiers(void){return modifiers;}
static BOOL gui_roots_match_found(const Found *f){return graph && f->ready;}
static BOOL tool_dialogs_empty(const Found *f){return f->ready;}
static BOOL object_name_is(uintptr_t object,const char *name){(void)name;return object==0x70000u;}
static BOOL discover_gui_dialogs_from_roots(Found *f){f->ready=graph;return graph;}
static BOOL ok_activation_pending(void){return transport_pending;}
static BOOL post_activation(HMODULE self,ActivationRequest *r,DWORD tick){(void)self;if(!post_ok || transport_pending || tick!=100u)return FALSE;++posts;issued=*r;issued.generation=pause_generation;issued.window=(HWND)(uintptr_t)1u;issued.thread=2u;return TRUE;}
#define GetModuleHandleW(x) ((HMODULE)BASE)
#include "map_lobby_extra_activation.inc"
#undef GetModuleHandleW
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#x);exit(1);}}while(0)
static void select_ref(uint32_t ref){putp(view,0x68u,ref==UINT32_MAX?0u:(uintptr_t)provider);put32(view,0x70u,ref);}
static void reset(void) {
    ZeroMemory(&live,sizeof(live));ZeroMemory(&source,sizeof(source));ZeroMemory(&issued,sizeof(issued));
    ZeroMemory(idler,sizeof(idler));ZeroMemory(service,sizeof(service));ZeroMemory(player,sizeof(player));ZeroMemory(content,sizeof(content));ZeroMemory(game,sizeof(game));ZeroMemory(view,sizeof(view));
    focused=graph=source_ok=binding_ok=surface_ok=final_ok=post_ok=TRUE;transport_pending=modifiers=FALSE;
    pause_generation=navigation_paused=0;multiplayer=prep=posts=member_checks=0u;view_state=1u;
    content_global=(uintptr_t)content;database_global=0x60000u;players[0]=(uintptr_t)player;content_ids[0]=1u;content_ids[1]=2u;
    putp(idler,0x18u,(uintptr_t)service);putp(service,0,BASE+0x62914B0u);putp(service,0x498u,(uintptr_t)players);
    put32(service,0x4A4u,1u);put32(service,0x4B0u,42u);putp(player,0,BASE+0x647D790u);put32(player,0x50u,42u);
    putp(content,0,BASE+0x6646738u);putp(content,0x88u,(uintptr_t)content_ids);put32(content,0x94u,2u);
    putp(game,0x18u,(uintptr_t)view);putp(provider,0,BASE+0x65FBB28u);putp(context,0xE0u,0x70000u);
    live.loaded=TRUE;live.layout.proof=(NgLobbyProof){.session={.idler=(uintptr_t)idler,.handler=0x80000u},.model=(uintptr_t)view,.owner=100u,.root=101u,.context=(uintptr_t)context,.layer=102u,.record=103u,.type=1297u};
    live.layout.back=104u;live.layout.tab=105u;live.layout.list=106u;live.vars.model=(uintptr_t)game;live.vars.type=375u;live.vars.known=TRUE;
    source.stamp=1u;source.count=2;source.loaded=TRUE;
    for(unsigned i=0;i<2u;++i)source.country[i]=(MpCountryMember){(uintptr_t)country[i],10u+i};select_ref(10u);
    SecureZeroMemory(&mle_job,sizeof(mle_job));
}
int main(void) {
    reset();MleSnapshot before={0};CHECK(mle_snapshot(&live,&source,MLE_RANDOM,&before));
    CHECK(before.selected.tuple.fullref==10u && before.selected.member.pointer==(uintptr_t)country[0]);
    ULONG_PTR serial=0;CHECK(request_mle_action(NULL,&source,&before,&serial) && serial && posts==1u);
    uintptr_t button=0,ctx=0,root=0,special=0;
    CHECK(mle_menu_state(&issued,&button,&ctx,&root,&special) && button==before.binding.event.button);
    select_ref(11u);CHECK(mle_result_current(serial)==1u && posts==1u && member_checks>0u);
    CHECK(!mle_menu_state(&issued,&button,&ctx,&root,&special)); /* Old selection cannot authorize a second dispatch. */
    source_ok=FALSE;CHECK(!mle_result_current(serial));source_ok=TRUE;
    final_ok=FALSE;CHECK(!mle_result_current(serial));final_ok=TRUE;
    CHECK(!mle_result_current(serial+1u));++pause_generation;CHECK(!mle_result_current(serial));
    reset();content_ids[0]=0x3484u;
    CHECK(!mle_snapshot(&live,&source,MLE_OBSERVER,&before) && !posts); /* Current measured extra-confirmation branch. */
    reset();player[0x28u]=0x20u;CHECK(mle_snapshot(&live,&source,MLE_CLEAR,&before));
    CHECK(request_mle_action(NULL,&source,&before,&serial) && posts==1u);select_ref(UINT32_MAX);
    CHECK(mle_result_current(serial)==1u && posts==1u);
    reset();player[0x28u]=0x20u;CHECK(mle_snapshot(&live,&source,MLE_OBSERVER,&before));
    CHECK(request_mle_action(NULL,&source,&before,&serial) && posts==1u);player[0x28u]=0u;select_ref(UINT32_MAX);
    CHECK(mle_result_current(serial)==1u);
    for(unsigned bad=0;bad<10u;++bad) {
        reset();
        if(bad==0u)put32(service,0x4A4u,2u);if(bad==1u)put32(player,0x50u,43u);
        if(bad==2u)putp(player,0,BASE+0x647D798u);if(bad==3u)prep=1u;if(bad==4u)multiplayer=1u;
        if(bad==5u)game[0x9AAu]=1u;if(bad==6u)view_state=2u;if(bad==7u)binding_ok=FALSE;
        if(bad==8u)surface_ok=FALSE;if(bad==9u)final_ok=FALSE;
        memset(&before,0xCC,sizeof(before));CHECK(!mle_snapshot(&live,&source,MLE_RANDOM,&before));
        MleSnapshot zero={0};CHECK(!memcmp(&before,&zero,sizeof(zero)) && !posts);
    }
    reset();CHECK(mle_snapshot(&live,&source,MLE_RANDOM,&before));post_ok=FALSE;
    CHECK(!request_mle_action(NULL,&source,&before,&serial) && !posts && !mle_job.serial);
    reset();CHECK(mle_snapshot(&live,&source,MLE_RANDOM,&before));++pause_generation;
    CHECK(!request_mle_action(NULL,&source,&before,&serial) && !posts);
    reset();CHECK(mle_snapshot(&live,&source,MLE_RANDOM,&before));CHECK(request_mle_action(NULL,&source,&before,&serial));
    issued.map_kind=MLE_OBSERVER;CHECK(!mle_menu_state(&issued,&button,&ctx,&root,&special));issued.map_kind=MLE_RANDOM;
    issued.confirmed=FALSE;CHECK(!mle_menu_state(&issued,&button,&ctx,&root,&special));
    printf("map_lobby_extra_activation_selftest: %u checks PASS; native_calls=0 game_start=0\n",checks);return 0;
}

/* Actual map_list_close.inc with explicit pure service substitutes.
 * Full binding/typed mgr_selection/surface have their independent fixtures.
 * This checks request identity, pinning, freshness and fresh closed ACK.
 * It never stubs NativePick/event as if an entire native action succeeded;
 * the common native actor is not executed here. No game or target writes. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <wchar.h>
enum {MP_INFO,MP_LIST,MP_BACK,MP_ITEM_COUNT=3};
typedef struct NgSessionIdentity {uintptr_t app,idler,handler;unsigned phase;} NgSessionIdentity;
typedef struct NgLobbyProof {NgSessionIdentity session;uintptr_t model,owner,layer,root,context,record,data;unsigned type;} NgLobbyProof;
typedef struct MapLayout {NgLobbyProof proof;uintptr_t list,list_container,back,back_outer,tab,tab_outer,tab_caption;} MapLayout;
typedef struct MapDocument {
    MapLayout layout;struct {uintptr_t model,record;unsigned type;BOOL known,selected;}vars;
    BOOL loaded,list_known,list_visible;unsigned count;
} MapDocument;
typedef struct MpButtonBinding {uintptr_t button,target;unsigned stamp,kind;} MpButtonBinding;
typedef struct MpCountrySourceHeader {uintptr_t source,array;int count;unsigned stamp;} MpCountrySourceHeader;
typedef struct MpCountrySelection {uintptr_t provider;uint32_t fullref;} MpCountrySelection;
typedef struct Found {unsigned tool_dialog_count;struct {uintptr_t parent,address;}tool_dialogs[1];} Found;
typedef struct ActivationRequest {
    BOOL menu_action,map_action,map_list_close_action,confirmed;
    BOOL map_read_action,map_overview_read,map_content_category_action,map_select_action,map_panel_action;
    BOOL map_start_action,map_rules_action,map_rules_control;
    BOOL dlc_mods_action,dlc_warning_action,create_action,login_action,profile_action,settings_action,load_game_action;
    BOOL new_game_action,recommended_action,legal_action,am_action,credits_back,achievements_action;
    unsigned map_kind,entry_id;BOOL map_list_visible;ULONG_PTR token,map_read_serial;
    uintptr_t map_owner,map_model,map_handler,map_layer,map_root,map_context,map_back,map_tab,map_list,map_game_lobby;
    struct {uintptr_t ok_button;}tester;Found found;WCHAR label[64];
    LONG generation;HWND window;DWORD thread,sent;
} ActivationRequest;
static MapDocument live;
static MpButtonBinding binding;
static MpCountrySourceHeader header;
static MpCountrySelection selection;
static uintptr_t selected_country,special;
static ActivationRequest posted;
static volatile LONG pause_generation,navigation_paused,activation_disabled;
static BOOL focused,pending,post_ok,snapshot_ok,header_ok,binding_ok,selection_ok,single_player;
static BOOL roots_ok,dialogs_ok,discover_ok,tooltip_ok,strict_surface,row_popup,foreign_popup,modal,capture;
static DWORD fixture_tick;
static unsigned checks,failures,posts,post_attempts,snapshots,headers,bindings,selections,logs;
static unsigned flip_generation_header,advance_header,flip_binding,flip_snapshot;
static unsigned flip_selection,flip_country,flip_generation_selection,lose_focus_selection,pause_selection;
static DWORD fixture_now(void) {return fixture_tick;}
#define GetTickCount fixture_now
static BOOL own_window_foreground(void){return focused;}
static BOOL ok_activation_pending(void){return pending;}
static BOOL mp_snapshot(MapDocument *out) {
    ++snapshots;if(!snapshot_ok || !out)return FALSE;*out=live;
    if(snapshots==flip_snapshot)out->vars.selected=!out->vars.selected;
    return TRUE;
}
static BOOL mp_country_source_header_read(const MapDocument *doc,MpCountrySourceHeader *out) {
    ++headers;if(headers==flip_generation_header)InterlockedIncrement(&pause_generation);
    if(headers==advance_header)fixture_tick+=300u;
    if(!header_ok || !doc || !out || memcmp(doc,&live,sizeof(live)))return FALSE;
    *out=header;return TRUE;
}
static BOOL mgr_selection(const MapDocument *doc,MpCountrySelection *out,uintptr_t *country) {
    ++selections;if(!selection_ok || !single_player || !doc || !out || !country || memcmp(doc,&live,sizeof(live)))return FALSE;
    *out=selection;*country=selected_country;
    if(selections==flip_selection)++out->fullref;
    if(selections==flip_country)++*country;
    if(selections==flip_generation_selection)InterlockedIncrement(&pause_generation);
    if(selections==lose_focus_selection)focused=FALSE;
    if(selections==pause_selection)InterlockedExchange(&navigation_paused,1);
    return TRUE;
}
static BOOL mp_button_binding_sample(const MapLayout *layout,unsigned kind,MpButtonBinding *out) {
    ++bindings;if(!binding_ok || !layout || !out || kind!=MP_LIST || memcmp(layout,&live.layout,sizeof(*layout)))return FALSE;
    *out=binding;if(bindings==flip_binding)++out->stamp;return TRUE;
}
static BOOL mp_binding_matches(const MpButtonBinding *a,const MpButtonBinding *b){return a && b && a->button && !memcmp(a,b,sizeof(*a));}
static BOOL mp_list_close_pick_surface_ready(const MapDocument *doc) {
    return doc && !memcmp(doc,&live,sizeof(live)) && doc->list_known && doc->list_visible &&
        doc->vars.known && doc->vars.selected && !foreign_popup && !modal && !capture && (strict_surface || row_popup);
}
static BOOL mp_surface_ready(const MapDocument *doc,unsigned kind) {
    return strict_surface && !row_popup && !foreign_popup && !modal && !capture && doc &&
        !memcmp(doc,&live,sizeof(live)) && (kind==MP_LIST || kind==MP_BACK);
}
static BOOL mp_request_matches(const ActivationRequest *r,const MapDocument *doc) {
    const NgLobbyProof *p=&doc->layout.proof;
    return r && doc && r->map_kind==MP_LIST && r->map_owner==p->owner && r->map_model==p->model &&
        r->map_handler==p->session.handler && r->map_layer==p->layer && r->map_root==p->root &&
        r->map_context==p->context && r->map_back==doc->layout.back && r->map_tab==doc->layout.tab &&
        r->map_list==doc->layout.list && r->map_game_lobby==doc->vars.model;
}
static BOOL mp_country_name_thread_ready(LONG generation) {
    return focused && !navigation_paused && !activation_disabled && generation==pause_generation;
}
static BOOL modifiers;
static unsigned activation_freshness_reason(const ActivationRequest *r) {
    if(!focused || r->window!=(HWND)1)return 1u;if(modifiers)return 2u;
    if(navigation_paused)return 3u;if(r->generation!=pause_generation)return 4u;
    return fixture_tick-r->sent>=500u?5u:0u;
}
static BOOL discover_gui_dialogs_from_roots(Found *out) {
    if(!discover_ok || !out)return FALSE;ZeroMemory(out,sizeof(*out));out->tool_dialog_count=1u;
    out->tool_dialogs[0].parent=live.layout.proof.root;out->tool_dialogs[0].address=0x5F000u;return TRUE;
}
static BOOL gui_roots_match_found(const Found *f){return roots_ok && f && f->tool_dialog_count==1u && f->tool_dialogs[0].parent==live.layout.proof.root;}
static BOOL tool_dialogs_empty(const Found *f){return dialogs_ok && f && f->tool_dialog_count==1u;}
static BOOL read_exact(uintptr_t at,void *out,SIZE_T size) {
    if(!out || at!=live.layout.proof.context+0xE0u || size!=8u)return FALSE;memcpy(out,&special,8);return TRUE;
}
static BOOL object_name_is(uintptr_t at,const char *name){return tooltip_ok && at==special && !strcmp(name,"_tooltip_root_");}
static BOOL post_activation(HMODULE self,const ActivationRequest *request,DWORD tick) {
    (void)self;++post_attempts;
    if(!post_ok || pending || !focused || navigation_paused || activation_disabled || modifiers || fixture_tick-tick>=500u)return FALSE;
    posted=*request;posted.window=(HWND)1;posted.thread=GetCurrentThreadId();posted.sent=tick;
    posted.generation=pause_generation;posted.token=++posts;pending=TRUE;return TRUE;
}
static void activation_log(const WCHAR *stage,const void *r,const void *b,int value){(void)stage;(void)r;(void)b;(void)value;++logs;}
#include "map_list_close.inc"
#define CHECK(x) do{++checks;if(!(x)){++failures;printf("FAIL line%u: %s\n",(unsigned)__LINE__,#x);}}while(0)
static void reset(void) {
    ZeroMemory(&live,sizeof(live));ZeroMemory(&binding,sizeof(binding));ZeroMemory(&header,sizeof(header));
    ZeroMemory(&selection,sizeof(selection));ZeroMemory(&posted,sizeof(posted));ZeroMemory(&mpl_close_job,sizeof(mpl_close_job));
    live.layout.proof.session=(NgSessionIdentity){0x21000u,0x22000u,0x23000u,1u};
    live.layout.proof.model=0x24000u;live.layout.proof.owner=0x25000u;live.layout.proof.layer=0x26000u;
    live.layout.proof.root=0x27000u;live.layout.proof.context=0x28000u;live.layout.proof.record=0x29000u;
    live.layout.proof.data=0x2A000u;live.layout.proof.type=17u;
    live.layout.back=0x31000u;live.layout.back_outer=0x32000u;live.layout.tab=live.layout.tab_outer=0x33000u;
    live.layout.tab_caption=0x34000u;live.layout.list=0x35000u;live.layout.list_container=0x36000u;
    live.vars.model=0x41000u;live.vars.record=0x42000u;live.vars.type=147u;
    live.loaded=live.list_known=live.list_visible=live.vars.known=live.vars.selected=TRUE;live.count=MP_ITEM_COUNT;
    binding=(MpButtonBinding){live.layout.tab,live.vars.model,1u,MP_LIST};
    header=(MpCountrySourceHeader){0x51000u,0x52000u,1714,1u};
    selection.provider=0x53000u;selection.fullref=0x05000011u;selected_country=0x54000u;special=0x55000u;
    focused=post_ok=snapshot_ok=header_ok=binding_ok=selection_ok=single_player=roots_ok=dialogs_ok=discover_ok=tooltip_ok=strict_surface=TRUE;
    pending=row_popup=foreign_popup=modal=capture=modifiers=FALSE;
    pause_generation=7;navigation_paused=activation_disabled=0;fixture_tick=1000u;
    posts=post_attempts=snapshots=headers=bindings=selections=logs=0;
    flip_generation_header=advance_header=flip_binding=flip_snapshot=0;mpl_close_failure_stage=0;
    flip_selection=flip_country=flip_generation_selection=lose_focus_selection=pause_selection=0;
}
static BOOL state(const ActivationRequest *r) {uintptr_t b=0,c=0,root=0,s=0;return mlc_menu_state(r,&b,&c,&root,&s);}
static BOOL request(ULONG_PTR *serial){return request_mpl_close(NULL,&live,fixture_tick,pause_generation,serial);}
static void closed(void){live.list_visible=live.vars.selected=FALSE;row_popup=FALSE;strict_surface=TRUE;}
static void success_and_ack(void) {
    reset();ULONG_PTR serial=123u;CHECK(request(&serial));CHECK(serial && serial==mpl_close_job.serial && posts==1u);
    CHECK(posted.map_list_close_action && posted.map_kind==MP_LIST && posted.map_list_visible && posted.sent==1000u);
    CHECK(state(&posted));CHECK(state(&posted));CHECK(posts==1u);
    CHECK(!mpl_close_confirmed(&live,serial));ULONG_PTR second=123u;CHECK(!request(&second) && second==123u && posts==1u);
    pending=FALSE;closed();CHECK(mpl_close_confirmed(&live,serial));CHECK(!mpl_close_confirmed(&live,serial+1u));
    ++selection.fullref;CHECK(!mpl_close_confirmed(&live,serial));--selection.fullref;
    ++selected_country;CHECK(!mpl_close_confirmed(&live,serial));--selected_country;
    unsigned before_headers=headers;
    ++header.stamp;CHECK(mpl_close_confirmed(&live,serial));--header.stamp;
    header_ok=FALSE;CHECK(mpl_close_confirmed(&live,serial));header_ok=TRUE;
    CHECK(headers==before_headers); /* Hidden source is not a physical ACK gate. */
    live.vars.selected=TRUE;CHECK(!mpl_close_confirmed(&live,serial));live.vars.selected=FALSE;
    live.list_known=FALSE;CHECK(!mpl_close_confirmed(&live,serial));live.list_known=TRUE;
    row_popup=TRUE;CHECK(!mpl_close_confirmed(&live,serial));row_popup=FALSE;
    strict_surface=FALSE;CHECK(!mpl_close_confirmed(&live,serial));strict_surface=TRUE;
    ++live.layout.list;CHECK(!mpl_close_confirmed(&live,serial));--live.layout.list;
    ++pause_generation;CHECK(!mpl_close_confirmed(&live,serial));--pause_generation;
    focused=FALSE;CHECK(!mpl_close_confirmed(&live,serial));focused=TRUE;
    CHECK(mpl_close_confirmed(&live,serial));
}
static void closed_identity_and_stability(void) {
    /* Physical Close keeps its selected-country and owner pins even though
     * the former GUI source cache may change or disappear after hiding. */
    const size_t owners[]={offsetof(MapDocument,layout.proof.session.app),
        offsetof(MapDocument,layout.proof.session.handler),offsetof(MapDocument,layout.proof.model),
        offsetof(MapDocument,layout.proof.owner),offsetof(MapDocument,layout.proof.root),
        offsetof(MapDocument,layout.proof.context),offsetof(MapDocument,layout.list),
        offsetof(MapDocument,layout.list_container),offsetof(MapDocument,vars.model)};
    for(unsigned i=0;i<sizeof(owners)/sizeof(owners[0]);++i) {
        reset();ULONG_PTR serial=0;CHECK(request(&serial));pending=FALSE;closed();
        ++*(uintptr_t *)((unsigned char *)&live+owners[i]);
        CHECK(!mpl_close_confirmed(&live,serial) && posts==1u);
    }
    for(unsigned fault=0;fault<10u;++fault) {
        reset();ULONG_PTR serial=0;CHECK(request(&serial));pending=FALSE;closed();
        unsigned before_headers=headers;
        if(fault==0u)flip_selection=selections+2u;
        else if(fault==1u)flip_country=selections+2u;
        else if(fault==2u)flip_generation_selection=selections+2u;
        else if(fault==3u)lose_focus_selection=selections+2u;
        else if(fault==4u)pause_selection=selections+2u;
        else if(fault==5u)flip_snapshot=snapshots+2u;
        else if(fault==6u)single_player=FALSE;
        else if(fault==7u)foreign_popup=TRUE;
        else if(fault==8u)modal=TRUE;
        else capture=TRUE;
        CHECK(!mpl_close_confirmed(&live,serial) && posts==1u && headers==before_headers);
    }
}
static void already_closed_local_proof(void) {
    reset();closed();header_ok=FALSE;
    CHECK(mpl_closed_ready(&live) && !posts && !post_attempts && !headers);
    CHECK(!mpl_close_job.serial); /* No old actor/cache is needed for a local handoff. */
    ++selection.fullref;++selected_country;
    CHECK(mpl_closed_ready(&live) && !posts && !headers);
    /* A fresh local state may differ from a completed old Close job. That
     * does not retroactively acknowledge that old action or change the game. */
    reset();ULONG_PTR serial=0;CHECK(request(&serial));pending=FALSE;closed();
    ++selection.fullref;++selected_country;header_ok=FALSE;++header.stamp;
    CHECK(mpl_closed_ready(&live) && !mpl_close_confirmed(&live,serial) && posts==1u);
    for(unsigned fault=0;fault<16u;++fault) {
        reset();closed();header_ok=FALSE;
        MapDocument expected=live;
        if(fault==0u)live.list_visible=TRUE;
        else if(fault==1u)live.list_known=FALSE;
        else if(fault==2u)live.vars.known=FALSE;
        else if(fault==3u)live.vars.selected=TRUE;
        else if(fault==4u)row_popup=TRUE;
        else if(fault==5u)foreign_popup=TRUE;
        else if(fault==6u)modal=TRUE;
        else if(fault==7u)capture=TRUE;
        else if(fault==8u)single_player=FALSE;
        else if(fault==9u)focused=FALSE;
        else if(fault==10u)navigation_paused=1;
        else if(fault==11u)flip_selection=2u;
        else if(fault==12u)flip_country=2u;
        else if(fault==13u)flip_generation_selection=2u;
        else if(fault==14u)lose_focus_selection=2u;
        else flip_snapshot=2u;
        CHECK(!mpl_closed_ready(&expected) && !posts && !post_attempts && !headers);
    }
}
static void admission_refusals(void) {
    ULONG_PTR serial=123u;
    reset();closed();CHECK(!request(&serial) && !posts && serial==123u);
    reset();live.vars.selected=FALSE;CHECK(!request(&serial) && !posts);
    reset();live.vars.known=FALSE;CHECK(!request(&serial) && !posts);
    reset();CHECK(!request_mpl_close(NULL,&live,fixture_tick,6,&serial) && !posts);
    reset();CHECK(!request_mpl_close(NULL,&live,fixture_tick-300u,pause_generation,&serial) && !posts);
    reset();flip_generation_header=2u;CHECK(!request_mpl_close(NULL,&live,fixture_tick,7,&serial) && !posts);
    reset();advance_header=2u;CHECK(!request_mpl_close(NULL,&live,fixture_tick,7,&serial) && !posts);
    reset();flip_binding=2u;CHECK(!request(&serial) && !posts);
    reset();flip_snapshot=2u;CHECK(!request(&serial) && !posts);
    reset();header_ok=FALSE;CHECK(!request(&serial) && !posts);
    reset();selection_ok=FALSE;CHECK(!request(&serial) && !posts);
    reset();strict_surface=FALSE;row_popup=TRUE;CHECK(request(&serial) && state(&posted));
    reset();strict_surface=FALSE;row_popup=foreign_popup=TRUE;CHECK(!request(&serial) && !posts);
    reset();capture=TRUE;CHECK(!request(&serial) && !posts);
    reset();modal=TRUE;CHECK(!request(&serial) && !posts);
    reset();modifiers=TRUE;CHECK(!request(&serial) && !posts);
    reset();navigation_paused=1;CHECK(!request(&serial) && !posts);
    reset();activation_disabled=1;CHECK(!request(&serial) && !posts);
    reset();post_ok=FALSE;serial=123u;CHECK(!request(&serial) && !posts && serial==123u && !mpl_close_job.serial);
    reset();CHECK(request(&serial));MpListCloseJob before=mpl_close_job;pending=FALSE;post_ok=FALSE;serial=123u;
    CHECK(!request(&serial) && serial==123u && !memcmp(&before,&mpl_close_job,sizeof(before)));
}
static void callback_refusals(void) {
    reset();ULONG_PTR serial=123u;CHECK(request(&serial));ActivationRequest r=posted;
    const size_t flags[]={offsetof(ActivationRequest,map_read_action),offsetof(ActivationRequest,map_overview_read),
        offsetof(ActivationRequest,map_content_category_action),offsetof(ActivationRequest,map_select_action),
        offsetof(ActivationRequest,map_panel_action),offsetof(ActivationRequest,map_start_action),
        offsetof(ActivationRequest,map_rules_action),offsetof(ActivationRequest,map_rules_control),
        offsetof(ActivationRequest,dlc_mods_action),offsetof(ActivationRequest,dlc_warning_action),
        offsetof(ActivationRequest,create_action),offsetof(ActivationRequest,login_action),offsetof(ActivationRequest,profile_action),
        offsetof(ActivationRequest,settings_action),offsetof(ActivationRequest,load_game_action),offsetof(ActivationRequest,new_game_action),
        offsetof(ActivationRequest,recommended_action),offsetof(ActivationRequest,legal_action),offsetof(ActivationRequest,am_action),
        offsetof(ActivationRequest,credits_back),offsetof(ActivationRequest,achievements_action)};
    for(unsigned i=0;i<sizeof(flags)/sizeof(flags[0]);++i){r=posted;*(BOOL *)((unsigned char *)&r+flags[i])=TRUE;CHECK(!state(&r));}
    r=posted;r.map_kind=MP_BACK;CHECK(!state(&r));r=posted;r.confirmed=TRUE;CHECK(!state(&r));
    r=posted;r.token=0;CHECK(!state(&r));r=posted;++r.map_read_serial;CHECK(!state(&r));
    r=posted;++r.thread;CHECK(!state(&r));r=posted;r.map_list_close_action=FALSE;CHECK(!state(&r));
    ++selection.fullref;CHECK(!state(&posted));--selection.fullref;++selected_country;CHECK(!state(&posted));--selected_country;
    ++header.stamp;CHECK(!state(&posted));--header.stamp;++binding.stamp;CHECK(!state(&posted));--binding.stamp;
    ++pause_generation;CHECK(!state(&posted));--pause_generation;
    modifiers=TRUE;CHECK(!state(&posted));modifiers=FALSE;fixture_tick=1500u;CHECK(!state(&posted));fixture_tick=1499u;
    CHECK(state(&posted));closed();CHECK(!state(&posted));CHECK(posts==1u);
}
int main(void) {
    success_and_ack();closed_identity_and_stability();already_closed_local_proof();admission_refusals();callback_refusals();
    printf("map_list_close_selftest: %u checks %s; native_calls=0 event_dispatch=0 game_start=0\n",checks,failures?"FAIL":"PASS");
    return failures?1:0;
}

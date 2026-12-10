/* Rzeczywisty map_rules_activation.inc z własnymi substytutami usług.
 * Osobne fixtures badają pełny view/binder. Tutaj: przypięcie żądania,
 * kraju/okna/controllera, flags/serial, fresh close(NULL), rollback mailboxu
 * po post failure. Bez EU5, HWND, callbacków, dispatch ani zmiany zasad.
 * RPM obejmuje wyłącznie provider/DB i końcowy context.E0 tooltip_root.
 * Row surface jest osobną granicą fixture; rzeczywisty metadata proof
 * bada map_read_surface_selftest. NativePick/event12/13 nie są udawane. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
enum {MP_LIST=1,MP_BACK=2};
enum {ACT_OK=1,ACT_STATE_REJECTED,ACT_OCCLUDED,ACT_EXPIRED,ACT_CALL_FAILED,ACT_FAULT,
      ACT_MENU_DISPATCHED,ACT_CONFIRM_REQUIRED,ACT_DISABLED};
typedef struct NgSessionIdentity {uintptr_t app,idler,handler;uint32_t phase;} NgSessionIdentity;
typedef struct NgLobbyProof {
    NgSessionIdentity session;
    uintptr_t model,owner,layer,root,context,record;uint32_t type;
} NgLobbyProof;
typedef struct MapLayout {NgLobbyProof proof;uintptr_t back,tab,list;} MapLayout;
typedef struct MapDocument {
    MapLayout layout;struct {uintptr_t model,record;uint32_t type;BOOL selected;} vars;
    BOOL loaded,list_visible;
} MapDocument;
typedef struct MgrView {
    uintptr_t controller,window,context,root,owner;unsigned state,stamp;uint16_t frame;
} MgrView;
typedef struct MpButtonBinding {uintptr_t button,target;unsigned kind,stamp;BOOL enabled;} MpButtonBinding;
typedef struct MpCountrySelection {uintptr_t provider;uint32_t fullref;} MpCountrySelection;
typedef struct Found {uintptr_t root;unsigned dialogs;} Found;
/* Production field names/types used by this backend; no transport ABI is
 * inferred from this reduced dependency substitute. */
typedef struct ActivationRequest {
    Found found;struct {uintptr_t ok_button;} tester;
    unsigned entry_id;BOOL menu_action,confirmed,map_action;
    BOOL map_read_action,map_overview_read,map_content_category_action;
    BOOL map_select_action,map_panel_action,map_start_action,map_rules_action,map_rules_control;
    ULONG_PTR map_read_serial;unsigned map_kind;
    uintptr_t map_owner,map_model,map_handler,map_layer,map_root,map_context;
    uintptr_t map_back,map_tab,map_list,map_game_lobby;
    WCHAR label[64];HWND window;DWORD thread,sent;LONG generation;
} ActivationRequest;
static const uintptr_t fixture_base=0x140000000ULL;
static MapDocument live;
static MgrView live_view;
static MpButtonBinding buttons[2];
static MpCountrySelection selection;
static ActivationRequest posted;
static uintptr_t provider_vtable,provider_resolve,database,country,special;
static BOOL snapshot_ok,view_ok,binding_ok,binding_stable,surface,selection_ok,single_player;
static BOOL pending,foreground,paused,disabled,modifiers,window_ok,roots_ok,dialogs_empty,discover_ok,post_ok,tooltip_ok;
static BOOL resolve_ok,deny_read;
static BOOL row_popup,foreign_popup,surface_modal,surface_capture;
static unsigned snapshots,view_reads,binding_reads,selection_reads,posts,post_attempts,logs,checks,failures;
static unsigned row_preconditions;
static unsigned flip_binding_call,flip_selection_call;
static DWORD last_input_tick,fixture_tick;
static LONG generation;
static volatile LONG mgr_view_failure_stage;
static HMODULE fixture_module(const WCHAR *unused) {(void)unused;return (HMODULE)fixture_base;}
#define GetModuleHandleW fixture_module
static BOOL ld_pointer(uintptr_t at) {return at>=0x10000u && at<UINTPTR_MAX-0x1000u;}
static BOOL read_exact(uintptr_t at,void *out,SIZE_T size) {
    if(!out || size!=8u || deny_read)return FALSE;
    if(at==selection.provider)memcpy(out,&provider_vtable,8);
    else if(at==fixture_base+0x65FBB28u+8u)memcpy(out,&provider_resolve,8);
    else if(at==fixture_base+0x83B3E58u)memcpy(out,&database,8);
    else if(at==live.layout.proof.context+0xE0u)memcpy(out,&special,8);
    else return FALSE;
    return TRUE;
}
static BOOL mps_single_player(const MapDocument *doc) {return single_player && doc && doc->loaded;}
static BOOL mpcs_selection_read(uintptr_t model,MpCountrySelection *out) {
    ++selection_reads;if(!selection_ok || !out || model!=live.layout.proof.model)return FALSE;
    *out=selection;if(selection_reads==flip_selection_call)++out->fullref;return TRUE;
}
static BOOL mpcs_resolve(uintptr_t db,uint32_t ref,uintptr_t *out) {
    if(!resolve_ok || !out || db!=database || !ld_pointer(db) || ref!=selection.fullref)return FALSE;
    *out=country;return ld_pointer(country);
}
static BOOL mp_snapshot(MapDocument *out) {
    ++snapshots;if(!snapshot_ok || !out)return FALSE;*out=live;return TRUE;
}
static BOOL mgr_view_snapshot(const MapDocument *doc,MgrView *out) {
    ++view_reads;if(!view_ok || !doc || !out || memcmp(doc,&live,sizeof(live)))return FALSE;
    *out=live_view;return out->state==1u || out->state==2u;
}
static BOOL mgr_view_same_identity(const MgrView *a,const MgrView *b) {
    return a && b && a->state && b->state && a->controller==b->controller && a->window==b->window &&
        a->context==b->context && a->root==b->root && a->owner==b->owner;
}
static BOOL mgr_button_binding_sample(const MapDocument *doc,BOOL closing,MpButtonBinding *out) {
    ++binding_reads;if(!binding_ok || !doc || !out || memcmp(doc,&live,sizeof(live)))return FALSE;
    *out=buttons[closing?1u:0u];if(binding_reads==flip_binding_call)++out->stamp;return TRUE;
}
static BOOL mgr_button_binding(const MapDocument *doc,BOOL closing) {
    return binding_stable && doc && !memcmp(doc,&live,sizeof(live)) && (closing==FALSE || closing==TRUE);
}
static BOOL mp_binding_matches(const MpButtonBinding *a,const MpButtonBinding *b) {
    return a && b && a->button && !memcmp(a,b,sizeof(*a));
}
static BOOL mp_surface_ready_extra(const MapDocument *doc,unsigned kind,const uintptr_t focus[2]) {
    return surface && doc && !memcmp(doc,&live,sizeof(live)) && kind==MP_BACK && focus &&
#ifdef EU5ACCESS_RULES_FULL_UI
        (!rules_fixture_focus || rules_fixture_focus==focus[0] || rules_fixture_focus==focus[1]) &&
#endif
        (focus[0]==buttons[0].button || focus[0]==buttons[1].button) &&
        (focus[1]==buttons[0].button || focus[1]==buttons[1].button);
}
static BOOL mp_rules_open_pick_surface_ready_extra(const MapDocument *doc,const uintptr_t focus[2]) {
    ++row_preconditions;
    return row_popup && !foreign_popup && !surface_modal && !surface_capture &&
        doc && !memcmp(doc,&live,sizeof(live)) && focus &&
#ifdef EU5ACCESS_RULES_FULL_UI
        (!rules_fixture_focus || rules_fixture_focus==focus[0]) &&
#endif
        focus[0]==buttons[0].button && focus[1]==focus[0];
}
static BOOL mp_request_matches(const ActivationRequest *r,const MapDocument *doc) {
    const NgLobbyProof *p=&doc->layout.proof;
    return r && doc && (r->map_kind==MP_LIST || r->map_kind==MP_BACK) &&
        r->map_owner==p->owner && r->map_model==p->model && r->map_handler==p->session.handler &&
        r->map_layer==p->layer && r->map_root==p->root && r->map_context==p->context &&
        r->map_back==doc->layout.back && r->map_tab==doc->layout.tab && r->map_list==doc->layout.list &&
        r->map_game_lobby==doc->vars.model;
}
static BOOL own_window_foreground(void) {return foreground;}
static BOOL ok_activation_pending(void) {return pending;}
static BOOL mp_country_name_thread_ready(LONG expected) {
    return foreground && !paused && !disabled && expected==generation;
}
static BOOL activation_window_ready(HWND window,DWORD thread) {
    return window_ok && foreground && window==(HWND)1 && thread==GetCurrentThreadId();
}
static BOOL activation_modifiers(void) {return modifiers;}
static BOOL discover_gui_dialogs_from_roots(Found *out) {
    if(!discover_ok || !out)return FALSE;out->root=live.layout.proof.root;out->dialogs=0;return TRUE;
}
static BOOL gui_roots_match_found(const Found *found) {
    return roots_ok && found && found->root==live.layout.proof.root;
}
static BOOL tool_dialogs_empty(const Found *found) {return dialogs_empty && found && !found->dialogs;}
static BOOL object_name_is(uintptr_t at,const char *name) {
    return tooltip_ok && at==special && !strcmp(name,"_tooltip_root_");
}
static BOOL post_activation(HMODULE self,const ActivationRequest *r,DWORD tick) {
    (void)self;++post_attempts;
    if(!post_ok || !foreground || paused || disabled || modifiers || fixture_tick-tick>=500u)return FALSE;
    posted=*r;posted.generation=generation;posted.window=(HWND)1;posted.thread=GetCurrentThreadId();posted.sent=tick;
    pending=TRUE;++posts;return TRUE;
}
static void activation_log(const WCHAR *stage,const void *a,const void *b,int value) {
    (void)stage;(void)a;(void)b;(void)value;++logs;
}
#include "map_rules_activation.inc"
#define CHECK(x) do {++checks;if(!(x)){++failures;printf("FAIL %u line %u: %s\n",checks,(unsigned)__LINE__,#x);}} while(0)
static void reset(void) {
    ZeroMemory(&live,sizeof(live));ZeroMemory(&live_view,sizeof(live_view));ZeroMemory(buttons,sizeof(buttons));
    ZeroMemory(&selection,sizeof(selection));ZeroMemory(&posted,sizeof(posted));ZeroMemory(&mgr_job,sizeof(mgr_job));
    live.layout.proof.session=(NgSessionIdentity){0x21000u,0x22000u,0x23000u,1};
    live.layout.proof.model=0x24000u;live.layout.proof.owner=0x25000u;live.layout.proof.layer=0x26000u;
    live.layout.proof.root=0x27000u;live.layout.proof.context=0x28000u;live.layout.proof.record=0x29000u;
    live.layout.proof.type=17;live.layout.back=0x2A000u;live.layout.tab=0x2B000u;live.layout.list=0x2C000u;
    live.vars.model=0x2D000u;live.vars.record=0x2E000u;live.vars.type=19;live.loaded=TRUE;
    live_view=(MgrView){0x31000u,0x32000u,live.layout.proof.context,live.layout.proof.root,live.layout.proof.owner,1,1,0};
    buttons[0]=(MpButtonBinding){0x41000u,live.vars.model,0,1,TRUE};
    buttons[1]=(MpButtonBinding){0x42000u,live.vars.model,1,1,TRUE};
    selection.provider=0x51000u;selection.fullref=0x05000011u;
    provider_vtable=fixture_base+0x65FBB28u;provider_resolve=fixture_base+0x38AA340u;
    database=0x52000u;country=0x53000u;special=0x54000u;
    snapshot_ok=view_ok=binding_ok=binding_stable=surface=selection_ok=single_player=TRUE;
    foreground=window_ok=roots_ok=dialogs_empty=discover_ok=post_ok=tooltip_ok=resolve_ok=TRUE;
    pending=paused=disabled=modifiers=deny_read=FALSE;
    row_popup=foreign_popup=surface_modal=surface_capture=FALSE;row_preconditions=0;
    snapshots=view_reads=binding_reads=selection_reads=posts=post_attempts=logs=0;
    flip_binding_call=flip_selection_call=0;fixture_tick=last_input_tick=10000;generation=7;
    mgr_serial=0;mgr_failure_stage=0;
}
static BOOL actor_ready(const ActivationRequest *r) {
    uintptr_t button=0,context=0,root=0,tip=0;
    return mgr_menu_state(r,&button,&context,&root,&tip) && button==r->tester.ok_button &&
        context==live.layout.proof.context && root==live.layout.proof.root && tip==special;
}
static ULONG_PTR open_request(void) {
    ULONG_PTR serial=0;CHECK(request_mgr_action(NULL,&live,FALSE,&serial));
    CHECK(serial && serial==mgr_job.serial && posts==1 && mgr_failure_stage==0);return serial;
}
static void test_open_and_flags(void) {
    reset();ULONG_PTR serial=open_request();CHECK(mgr_job.country==country && !mgr_job.closing);
    CHECK(posted.menu_action && posted.map_action && posted.map_rules_action && posted.map_kind==MP_LIST);
    CHECK(posted.entry_id==116u && posted.map_read_serial==serial && !posted.confirmed);
    CHECK(posted.tester.ok_button==buttons[0].button && !wcscmp(posted.label,L"Zasady gry"));
    CHECK(actor_ready(&posted));ActivationRequest bad=posted;bad.map_read_serial=0;CHECK(!actor_ready(&bad));
    bad=posted;++bad.map_read_serial;CHECK(!actor_ready(&bad));bad=posted;bad.entry_id=117;CHECK(!actor_ready(&bad));
    bad=posted;bad.map_kind=MP_BACK;CHECK(!actor_ready(&bad));bad=posted;bad.confirmed=TRUE;CHECK(!actor_ready(&bad));
    bad=posted;wcscpy(bad.label,L"Other");CHECK(!actor_ready(&bad));
    BOOL *required[]={&bad.menu_action,&bad.map_action,&bad.map_rules_action};
    for(unsigned i=0;i<3;++i) {bad=posted;*required[i]=FALSE;CHECK(!actor_ready(&bad));}
    BOOL *excluded[]={&bad.map_start_action,&bad.map_panel_action,&bad.map_select_action,
        &bad.map_read_action,&bad.map_overview_read,&bad.map_content_category_action,&bad.map_rules_control};
    for(unsigned i=0;i<7;++i) {bad=posted;*excluded[i]=TRUE;CHECK(!actor_ready(&bad));}
    bad=posted;++bad.map_owner;CHECK(!actor_ready(&bad));bad=posted;++bad.tester.ok_button;CHECK(!actor_ready(&bad));
    bad=posted;++bad.generation;CHECK(!actor_ready(&bad));bad=posted;bad.window=(HWND)2;CHECK(!actor_ready(&bad));
    bad=posted;++bad.thread;CHECK(!actor_ready(&bad));CHECK(posts==1 && actor_ready(&posted));
}
static void test_current_and_identity(void) {
    reset();ULONG_PTR serial=open_request();pending=FALSE;CHECK(mgr_result_state(serial)==1u);
    live_view.state=2;live.vars.selected=TRUE;live.list_visible=FALSE;
    CHECK(mgr_current_state(serial)==2u);CHECK(!mgr_current_state(0) && !mgr_current_state(serial+1));
    uintptr_t saved=live_view.controller;++live_view.controller;CHECK(!mgr_current_state(serial));live_view.controller=saved;
    saved=live_view.window;++live_view.window;CHECK(!mgr_current_state(serial));live_view.window=saved;
    saved=live.layout.proof.owner;++live.layout.proof.owner;CHECK(!mgr_current_state(serial));live.layout.proof.owner=saved;
    ++live.layout.proof.session.idler;CHECK(!mgr_current_state(serial));--live.layout.proof.session.idler;
    ++selection.fullref;CHECK(!mgr_current_state(serial));--selection.fullref;
    ++country;CHECK(!mgr_current_state(serial));--country;
    ++provider_vtable;CHECK(!mgr_current_state(serial));--provider_vtable;
    ++provider_resolve;CHECK(!mgr_current_state(serial));--provider_resolve;
    selection.fullref=UINT32_MAX;CHECK(!mgr_current_state(serial));selection.fullref=0x05000011u;
    binding_ok=FALSE;CHECK(!mgr_current_state(serial));binding_ok=TRUE;
    surface=FALSE;CHECK(!mgr_current_state(serial));surface=TRUE;
    foreground=FALSE;CHECK(!mgr_current_state(serial));foreground=TRUE;
    view_ok=FALSE;CHECK(!mgr_current_state(serial));view_ok=TRUE;
    CHECK(mgr_current_state(serial)==2u && posts==1);
}
static void test_actor_mutations(void) {
    reset();open_request();++live_view.controller;CHECK(!actor_ready(&posted));--live_view.controller;
    ++selection.fullref;CHECK(!actor_ready(&posted));--selection.fullref;
    ++country;CHECK(!actor_ready(&posted));--country;
    ++live.layout.proof.record;CHECK(!actor_ready(&posted));--live.layout.proof.record;
    ++live.vars.type;CHECK(!actor_ready(&posted));--live.vars.type;
    live_view.state=2;CHECK(!actor_ready(&posted));live_view.state=1;
    ++buttons[0].stamp;CHECK(!actor_ready(&posted));--buttons[0].stamp;
    modifiers=TRUE;CHECK(!actor_ready(&posted));modifiers=FALSE;
    paused=TRUE;CHECK(!actor_ready(&posted));paused=FALSE;
    disabled=TRUE;CHECK(!actor_ready(&posted));disabled=FALSE;
    window_ok=FALSE;CHECK(!actor_ready(&posted));window_ok=TRUE;
    roots_ok=FALSE;CHECK(!actor_ready(&posted));roots_ok=TRUE;
    dialogs_empty=FALSE;CHECK(!actor_ready(&posted));dialogs_empty=TRUE;
    tooltip_ok=FALSE;CHECK(!actor_ready(&posted));tooltip_ok=TRUE;
    deny_read=TRUE;CHECK(!actor_ready(&posted));deny_read=FALSE;
    flip_binding_call=binding_reads+1;CHECK(!actor_ready(&posted));flip_binding_call=0;
    flip_selection_call=selection_reads+1;CHECK(!actor_ready(&posted));flip_selection_call=0;
    CHECK(actor_ready(&posted) && posts==1);
}
static void test_close_fresh_document_and_rollback(void) {
    reset();ULONG_PTR first=open_request();pending=FALSE;live_view.state=2;live.vars.selected=TRUE;
    ULONG_PTR serial=0;CHECK(!request_mgr_action(NULL,&live,FALSE,&serial));CHECK(posts==1 && mgr_job.serial==first);
    MgrJob previous=mgr_job;post_ok=FALSE;
    CHECK(!request_mgr_action(NULL,NULL,TRUE,&serial));CHECK(mgr_failure_stage==6u && !serial);
    CHECK(!memcmp(&previous,&mgr_job,sizeof(previous)) && posts==1 && post_attempts==2);
    post_ok=TRUE;CHECK(request_mgr_action(NULL,NULL,TRUE,&serial));
    CHECK(serial && serial!=first && mgr_job.closing && mgr_job.document.vars.selected);
    CHECK(posted.entry_id==117u && posted.tester.ok_button==buttons[1].button && actor_ready(&posted));
    CHECK(!wcscmp(posted.label,L"Powrót z zasad gry") && mgr_current_state(first)==0u);
    pending=FALSE;live_view.state=1;live.vars.selected=FALSE;
    CHECK(mgr_result_state(serial)==1u && posts==2);
    CHECK(!request_mgr_action(NULL,NULL,TRUE,&first));CHECK(mgr_failure_stage==2u && posts==2);
    reset();first=open_request();pending=FALSE;live_view.state=2;MapDocument old=live;live.vars.selected=TRUE;
    CHECK(!request_mgr_action(NULL,&old,TRUE,&serial));CHECK(mgr_failure_stage==1u && mgr_job.serial==first);
    ++country;CHECK(!request_mgr_action(NULL,NULL,TRUE,&serial));CHECK(mgr_failure_stage==2u && posts==1);--country;
    ++live_view.controller;CHECK(!request_mgr_action(NULL,NULL,TRUE,&serial));CHECK(posts==1);--live_view.controller;
    CHECK(request_mgr_action(NULL,NULL,TRUE,&serial));CHECK(posts==2 && mgr_job.closing);
}
static void test_request_refusals_and_serial_wrap(void) {
    reset();ULONG_PTR serial=0;CHECK(!request_mgr_action(NULL,NULL,FALSE,&serial));CHECK(!posts);
    CHECK(!request_mgr_action(NULL,&live,FALSE,NULL));CHECK(!posts);
    pending=TRUE;CHECK(!request_mgr_action(NULL,&live,FALSE,&serial));pending=FALSE;
    foreground=FALSE;CHECK(!request_mgr_action(NULL,&live,FALSE,&serial));foreground=TRUE;
    single_player=FALSE;CHECK(!request_mgr_action(NULL,&live,FALSE,&serial));single_player=TRUE;
    snapshot_ok=FALSE;CHECK(!request_mgr_action(NULL,&live,FALSE,&serial));snapshot_ok=TRUE;
    view_ok=FALSE;CHECK(!request_mgr_action(NULL,&live,FALSE,&serial));view_ok=TRUE;
    binding_stable=FALSE;CHECK(!request_mgr_action(NULL,&live,FALSE,&serial));binding_stable=TRUE;
    surface=FALSE;CHECK(!request_mgr_action(NULL,&live,FALSE,&serial));surface=TRUE;
    discover_ok=FALSE;CHECK(!request_mgr_action(NULL,&live,FALSE,&serial));discover_ok=TRUE;
    roots_ok=FALSE;CHECK(!request_mgr_action(NULL,&live,FALSE,&serial));roots_ok=TRUE;
    dialogs_empty=FALSE;CHECK(!request_mgr_action(NULL,&live,FALSE,&serial));dialogs_empty=TRUE;
    resolve_ok=FALSE;CHECK(!request_mgr_action(NULL,&live,FALSE,&serial));resolve_ok=TRUE;
    CHECK(!posts && !mgr_job.serial);
    mgr_serial=~(ULONG_PTR)0;CHECK(request_mgr_action(NULL,&live,FALSE,&serial));CHECK(serial==1u && mgr_job.serial==1u);
    CHECK(actor_ready(&posted));
}
static void test_empty_selection_lifecycle(void) {
    reset();MpCountrySelection sampled={0};uintptr_t selected_country=0xDEADu;
    selection.provider=0;selection.fullref=UINT32_MAX;deny_read=TRUE;
    CHECK(mgr_selection(&live,&sampled,&selected_country));
    CHECK(!sampled.provider && sampled.fullref==UINT32_MAX && !selected_country);
    deny_read=FALSE;single_player=FALSE;CHECK(!mgr_selection(&live,&sampled,&selected_country));single_player=TRUE;
    selection_ok=FALSE;CHECK(!mgr_selection(&live,&sampled,&selected_country));selection_ok=TRUE;
    selection.fullref=0;CHECK(!mgr_selection(&live,&sampled,&selected_country));
    selection.provider=0x51000u;selection.fullref=UINT32_MAX;CHECK(!mgr_selection(&live,&sampled,&selected_country));
    selection.provider=0;selection.fullref=UINT32_MAX;
    ULONG_PTR first=open_request();CHECK(!mgr_job.country && !mgr_job.selection.provider &&
        mgr_job.selection.fullref==UINT32_MAX && actor_ready(&posted));
    pending=FALSE;live_view.state=2;live.vars.selected=TRUE;
    CHECK(mgr_result_state(first)==2u);
    ULONG_PTR closed=0;CHECK(request_mgr_action(NULL,NULL,TRUE,&closed));
    CHECK(closed!=first && mgr_job.closing && !mgr_job.country && actor_ready(&posted));
    pending=FALSE;live_view.state=1;live.vars.selected=FALSE;
    CHECK(mgr_result_state(closed)==1u && posts==2u);
}
static void test_selection_transition_refusals(void) {
    for(unsigned empty=0;empty<2u;++empty) {
        reset();MpCountrySelection filled=selection;
        if(empty){selection.provider=0;selection.fullref=UINT32_MAX;}
        MpCountrySelection pinned=selection;ULONG_PTR first=open_request();
        selection=empty?filled:(MpCountrySelection){0,UINT32_MAX};
        CHECK(!actor_ready(&posted));pending=FALSE;
        CHECK(mgr_result_state(first)==0u);
        live_view.state=2;live.vars.selected=TRUE;CHECK(mgr_result_state(first)==0u);
        ULONG_PTR closed=0;CHECK(!request_mgr_action(NULL,NULL,TRUE,&closed));
        CHECK(!closed && posts==1u && mgr_failure_stage==2u && mgr_job.serial==first);
        selection=pinned;CHECK(mgr_result_state(first)==2u);
        CHECK(request_mgr_action(NULL,NULL,TRUE,&closed) && posts==2u);
        selection=empty?filled:(MpCountrySelection){0,UINT32_MAX};
        CHECK(!actor_ready(&posted));pending=FALSE;live_view.state=1;live.vars.selected=FALSE;
        CHECK(mgr_result_state(closed)==0u);
        selection=pinned;CHECK(mgr_result_state(closed)==1u && posts==2u);
    }
}
static void test_row_popup_opening_precondition(void) {
    reset();surface=FALSE;row_popup=TRUE;
    selection.provider=0;selection.fullref=UINT32_MAX;
    CHECK(!mgr_surface(&live,&live_view,buttons[0].button));
    CHECK(!mgr_action_surface(&live,&live_view,buttons[0].button,FALSE) && !row_preconditions);
    CHECK(mgr_action_surface(&live,&live_view,buttons[0].button,TRUE) && row_preconditions==1u);
    MgrView open=live_view;open.state=2u;unsigned calls=row_preconditions;
    CHECK(!mgr_action_surface(&live,&open,buttons[0].button,TRUE) && row_preconditions==calls);
    /* The new request's direction, not an old resident close job, owns the
     * opening permission. No native picker, event or ACK is fabricated. */
    mgr_job.closing=TRUE;ULONG_PTR first=open_request();CHECK(!mgr_job.closing && actor_ready(&posted));
    BOOL *refusals[]={&foreign_popup,&surface_modal,&surface_capture};
    for(unsigned i=0;i<3u;++i) {*refusals[i]=TRUE;CHECK(!actor_ready(&posted));*refusals[i]=FALSE;}
    row_popup=FALSE;CHECK(!actor_ready(&posted));row_popup=TRUE;
    calls=row_preconditions;pending=FALSE;live_view.state=2u;live.vars.selected=TRUE;
    CHECK(mgr_result_state(first)==0u && row_preconditions==calls);
    ULONG_PTR closed=0;CHECK(!request_mgr_action(NULL,NULL,TRUE,&closed));
    CHECK(mgr_failure_stage==4u && posts==1u && row_preconditions==calls);
    surface=TRUE;row_popup=FALSE;CHECK(mgr_result_state(first)==2u);
    CHECK(request_mgr_action(NULL,NULL,TRUE,&closed));CHECK(actor_ready(&posted));
    surface=FALSE;row_popup=TRUE;calls=row_preconditions;
    CHECK(!actor_ready(&posted) && row_preconditions==calls);
    pending=FALSE;live_view.state=1u;live.vars.selected=FALSE;
    CHECK(mgr_result_state(closed)==0u && row_preconditions==calls);
    surface=TRUE;row_popup=FALSE;CHECK(mgr_result_state(closed)==1u && posts==2u);
    for(unsigned i=0;i<3u;++i) {
        reset();surface=FALSE;row_popup=TRUE;*refusals[i]=TRUE;ULONG_PTR serial=0;
        CHECK(!request_mgr_action(NULL,&live,FALSE,&serial));
        CHECK(!serial && mgr_failure_stage==4u && !posts && !mgr_job.serial);
    }
}
static unsigned admission_guard_calls,admission_guard_refuse;
static BOOL admission_guard(void *opaque) {
    (void)opaque;return ++admission_guard_calls!=admission_guard_refuse;
}
static void test_close_admission_guard(void) {
    for(unsigned refusal=0;refusal<3u;++refusal) {
        reset();ULONG_PTR opened=0,closed=0;
        CHECK(request_mgr_action(NULL,&live,FALSE,&opened));pending=FALSE;live_view.state=2u;
        admission_guard_calls=0;admission_guard_refuse=refusal;
        ldy_read=(LdyRead){.stage=99u,.rds_reason=99u,.focus_known=1u,.focus=0u};
        DWORD original=last_input_tick;fixture_tick+=100u;
        unsigned result=request_mgr_close_admission(NULL,opened,original,&closed,admission_guard,NULL);
        CHECK(admission_guard_calls==(refusal==1u?1u:2u));
        CHECK(result==(refusal?MGR_ADMIT_REFUSED:MGR_ADMIT_POSTED));
        CHECK(ldy_read.requested==opened && ldy_read.job==opened && !ldy_read.rds_reason &&
            ldy_read.stage==(refusal==1u?1u:refusal==2u?8u:0u));
        CHECK(refusal==1u?!ldy_read.focus_known:(ldy_read.focus_known && ldy_read.focus));
        if(refusal)CHECK(posts==1u && mgr_job.serial==opened && !closed);
        else CHECK(posts==2u && mgr_job.serial==closed && posted.sent==original && mgr_job.closing);
    }
    reset();ULONG_PTR opened=0,closed=0;CHECK(request_mgr_action(NULL,&live,FALSE,&opened));
    pending=FALSE;live_view.state=2u;admission_guard_calls=0;admission_guard_refuse=0;
    CHECK(request_mgr_close_admission(NULL,opened+1u,last_input_tick,&closed,admission_guard,NULL)==MGR_ADMIT_REFUSED);
    CHECK(!admission_guard_calls && posts==1u);
    ++live_view.controller;
    CHECK(request_mgr_close_admission(NULL,opened,last_input_tick,&closed,admission_guard,NULL)==MGR_ADMIT_REFUSED);
    CHECK(posts==1u && mgr_job.serial==opened);
    CHECK(ldy_read.stage==2u && ldy_read.focus_known && ldy_read.focus && !ldy_read.rds_reason);
}
int main(void) {
    test_open_and_flags();test_current_and_identity();test_actor_mutations();
    test_close_fresh_document_and_rollback();test_request_refusals_and_serial_wrap();
    test_empty_selection_lifecycle();test_selection_transition_refusals();test_row_popup_opening_precondition();test_close_admission_guard();
    printf("map_rules_activation: %u checks, %u failures\n",checks,failures);return failures?1:0;
}

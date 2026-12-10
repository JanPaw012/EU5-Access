/* Wyłącznie stan własnego kontrolera i stubs lokalnych usług. Bez EU5,
 * native callbacków, HWND, hooków, input capture, NVDA i odczytu kraju.
 * list_known/visible=TRUE to syntetyczny kontrakt ACK, nie pomiar otwarcia.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define MAX_TESTER_SPEECH 2048u
#define MP_ITEM_COUNT 3u
enum {MP_INFO,MP_LIST,MP_BACK};
enum {INPUT_MODE_MAP=7,INPUT_MODE_MAP_TREE=8,INPUT_MODE_MAP_CONTENT=9};
enum {NAV_PREVIOUS=-1,NAV_NEXT=1,NAV_FIRST=-2,NAV_LAST=2,NAV_ACTIVATE=3,NAV_BACK=4,NAV_TOGGLE=7,NAV_AREA_NEXT=8,NAV_AREA_PREV=9};
enum {ACT_MENU_DISPATCHED=7,ACT_EXPIRED=4,ACT_OCCLUDED=3,ACT_DISABLED=9,ACT_FAULT=6,ACT_MAP_READ=12,ACT_MAP_OVERVIEW_READ=15};
typedef struct Speech {int unused;} Speech;
typedef struct Menu {unsigned fresh_marker;} Menu;
typedef struct NgSessionIdentity {uintptr_t handler,idler;uint32_t phase;} NgSessionIdentity;
typedef struct TestVector {uintptr_t array;int32_t count,capacity;} TestVector;
typedef struct NgLobbyProof {
    NgSessionIdentity session;
    uintptr_t model,model_vtable,model_secondary,handler_backlink,owner,layer,root,context,data,record;
    TestVector records;uint32_t type,record_type[2];unsigned char tag,supplied;
} NgLobbyProof;
typedef struct MapLayout {
    NgLobbyProof proof;
    uintptr_t back,back_outer,tab,tab_outer,tab_caption,list,list_container;
    unsigned path_stamp;
} MapLayout;
typedef struct MpVarsState {
    uintptr_t model,record,vtable,array;uint32_t type,generation,mask,count;
    BYTE max_probe;BOOL known,selected;
} MpVarsState;
typedef struct MapDocument {MapLayout layout;MpVarsState vars;BOOL list_visible,list_known,loaded;unsigned count;} MapDocument;
static MapDocument live;
static BOOL graph,foreground,paused,surface_back,surface_list,current_ok,request_ok,say_ok,frontend,menu_ready,gate;
static BOOL source_ready,tree_open_ok;
static BOOL read_only_popup;
static BOOL source_prepare_ok,close_request_ok,close_ack_ready,workspace_list_keys,close_request_generation_race;
static unsigned source_prepares,source_commits,closed_ready_queries,close_requests,close_posts,close_ack_queries,close_identity_queries,close_confirmed_logs,area_handoffs;
static uintptr_t source_identity;
static unsigned source_prepare_after_read;
static DWORD source_prepare_expiry_tick;
static ULONG_PTR close_job_serial;
static DWORD close_request_tick;
static LONG close_request_generation;
static MapDocument close_request_document;
static unsigned checks,snapshots,surface_calls,current_calls,requests,posts,messages,logs,return_queries,menu_queries,gate_mode;
static unsigned visibility_logs,closed_observed_logs,map_read_notices,map_initial_notices;
typedef struct MapReadDiagnostic {
    unsigned event,committed,snapshot,stage,vars_known,vars_selected,list_known,list_visible,same_owner;
    unsigned long age;
    unsigned said;
} MapReadDiagnostic;
#include "map_popup_diagnostic.inc"
static MpPopupDiagnostic popup_diagnostic[32];
static unsigned popup_diagnostic_count;
static BOOL fixture_surface_popup_failure;
static MapReadDiagnostic read_diagnostic[32];
static unsigned read_diagnostic_count,read_diagnostic_parse_failures;
/* The surface itself is an explicit service boundary in this controller
 * fixture; actual stage/guard coverage is in map_read_surface_selftest. */
enum {MP_SURFACE_OK=0,MP_SURFACE_ARGUMENT=1,MP_SURFACE_BINDING=3,MP_SURFACE_POPUP=6};
static _Thread_local unsigned mp_surface_failure_stage;
static unsigned source_queries,tree_opens,country_reads,country_results;
static unsigned overview_inputs,overview_results;
static unsigned request_kind,format_failed_kind,return_state;
static BOOL request_confirmed;
static DWORD fixture_tick=10000u,last_input_tick=10000u;
static volatile LONG navigation_paused,pause_generation;
static int event;
static WCHAR last_speech[MAX_TESTER_SPEECH];
static WCHAR last_log[64];
#define GetTickCount() fixture_tick
static void gate_input(BOOL ready) {gate=ready && !paused;if(!gate) event=0;}
static void gate_input_mode(BOOL ready,unsigned mode) {gate_mode=mode;gate_input(ready);}
static BOOL own_window_foreground(void) {return foreground;}
static BOOL ca_say(Speech *speech,const WCHAR *text) {
    if(wcsstr(text,L"Oczekuję na potwierdzenie kontrolek wyboru państwa")) {
        ++map_read_notices;++map_initial_notices;
    }
    if(wcsstr(text,L"Nie potwierdzono bieżącego grafu mapy") ||
       wcsstr(text,L"Nie potwierdzono bieżących kontrolek mapy"))++map_read_notices;
    (void)speech;++messages;wcsncpy(last_speech,text,MAX_TESTER_SPEECH-1u);last_speech[MAX_TESTER_SPEECH-1u]=0;return say_ok;
}
static void activation_log(const WCHAR *a,const void *b,const void *c,int result) {
    (void)b;(void)c;(void)result;
    if(wcsstr(a,L"map_popup_diagnostic ")==a) {
        if(popup_diagnostic_count>=32u){++read_diagnostic_parse_failures;return;}
        MpPopupDiagnostic *d=&popup_diagnostic[popup_diagnostic_count++];unsigned which=0;
        int fields=swscanf(a,L"map_popup_diagnostic event=%u sample=%u clause=%u node=%u child=%u known=%u root_flags=%x special_flags=%x window_flags=%x modal_count=%u popup_count=%u popup_capacity=%u other_index=%u other_count=%u candidate=%u",
            &which,&d->sample,&d->clause,&d->node,&d->child,&d->known,&d->root_flags,&d->special_flags,
            &d->window_flags,&d->modal_count,&d->popup_count,&d->popup_capacity,&d->other_index,&d->other_count,&d->candidate);
        if(fields!=15 || (which!=1u && which!=2u))++read_diagnostic_parse_failures;
        return;
    }
    if(wcsstr(a,L"map_read_diagnostic ")==a) {
        if(read_diagnostic_count<32u) {
            MapReadDiagnostic *d=&read_diagnostic[read_diagnostic_count++];
            int fields=swscanf(a,L"map_read_diagnostic event=%u committed_document_loaded=%u snapshot_ok=%u surface_failure_stage=%u vars_known=%u vars_selected=%u list_known=%u list_visible=%u same_owner=%u failed_age_ms=%lu notice_said=%u",
                &d->event,&d->committed,&d->snapshot,&d->stage,&d->vars_known,&d->vars_selected,
                &d->list_known,&d->list_visible,&d->same_owner,&d->age,&d->said);
            if(fields!=11)++read_diagnostic_parse_failures;
        } else ++read_diagnostic_parse_failures;
        return;
    }
    /* Existing assertions count action/lifecycle logs separately. */
    ++logs;wcsncpy(last_log,a,63u);last_log[63]=0;
    if(!wcscmp(a,L"map_list_visibility_confirmed")) ++visibility_logs;
    if(!wcscmp(a,L"map_list_current_closed_observed")) ++closed_observed_logs;
    if(!wcscmp(a,L"map_list_close_confirmed")) ++close_confirmed_logs;
}
static BOOL mp_snapshot(MapDocument *out) {++snapshots;memset(out,0,sizeof(*out));if(!graph)return FALSE;*out=live;return TRUE;}
static BOOL mp_document_current(const MapDocument *doc) {
    ++current_calls;return current_ok && graph && doc && !memcmp(doc,&live,sizeof(live));
}
static BOOL fixture_map_surface(const MapDocument *doc,unsigned kind,BOOL reading) {
    ++surface_calls;
    BOOL ready=graph && foreground && !paused && doc && doc->loaded && doc->count==MP_ITEM_COUNT &&
        !memcmp(doc,&live,sizeof(live)) && (reading || !read_only_popup) &&
        (kind==MP_BACK?surface_back:kind==MP_LIST && surface_list);
    mp_surface_failure_stage=ready?MP_SURFACE_OK:(fixture_surface_popup_failure?MP_SURFACE_POPUP:MP_SURFACE_BINDING);
    return ready;
}
static BOOL mp_surface_ready(const MapDocument *doc,unsigned kind){return fixture_map_surface(doc,kind,FALSE);}
static BOOL mp_read_surface_ready(const MapDocument *doc,unsigned kind){return fixture_map_surface(doc,kind,TRUE);}
static unsigned mp_return_state(const MapDocument *before) {
    ++return_queries;if(!before || !before->loaded)return 0;
    return return_state==1u?(frontend?1u:0u):return_state;
}
static BOOL ng_frontend_identity(void) {return frontend;}
static BOOL lg_menu_return(const Menu *menu) {
    ++menu_queries;return menu && menu->fresh_marker==9u && menu_ready && foreground;
}
static BOOL mp_format(const MapDocument *doc,unsigned index,WCHAR *out) {
    out[0]=0;if(!doc || !doc->loaded || doc->count!=MP_ITEM_COUNT || index>=MP_ITEM_COUNT || index==format_failed_kind)return FALSE;
    wcscpy(out,index==MP_INFO?L"Synthetic map information":index==MP_BACK?L"Synthetic verified Back":
        !doc->list_known?L"Synthetic list state unknown":doc->list_visible?L"Synthetic list open":L"Synthetic list closed");return TRUE;
}
static int take_input(void) {int action=event;event=0;return action;}
static int move_selection(int selection,int action,unsigned count) {
    if(action==NAV_FIRST)return 0;if(action==NAV_LAST)return(int)count-1;selection+=action;
    return selection<0?0:(unsigned)selection>=count?(int)count-1:selection;
}
static BOOL request_mp_action(HMODULE self,const MapDocument *doc,unsigned kind,BOOL confirmed,DWORD tick) {
    (void)self;++requests;request_kind=kind;request_confirmed=confirmed;
    if(!request_ok || !current_ok || paused || !foreground || fixture_tick-tick>=300u ||
       !mp_surface_ready(doc,kind) || (kind==MP_BACK && !confirmed))return FALSE;
    ++posts;return TRUE;
}
#define MAP_COUNTRY_UI_TEST_STUB
#define MAP_WORKSPACE_TEST_STUB
#define MAP_LOBBY_EXTRA_CONTROLLER_TEST_STUB
#define MAP_LOBBY_SORT_CONTROLLER_TEST_STUB
enum {MPW_NONE,MPW_HANDLED,MPW_OPEN_LIST,MPW_BACK,MPW_OPEN_RULES,MPW_RANDOM,MPW_OBSERVER,MPW_CLEAR,MPW_LEAVE_LIST};
enum {MPW_BUTTON_START,MPW_BUTTON_LIST,MPW_BUTTON_RANDOM,MPW_BUTTON_OBSERVER,
      MPW_BUTTON_CLEAR,MPW_BUTTON_RULES,MPW_BUTTON_BACK,MPW_BUTTON_COUNT};
enum {MLE_RANDOM=100u,MLE_OBSERVER,MLE_CLEAR};
typedef struct MpCountrySource {uintptr_t identity;} MpCountrySource;
static MpCountrySource fixture_source,fresh_source;
typedef struct MpCountryPanelDocument {BOOL loaded;} MpCountryPanelDocument;
typedef struct MleUi {BOOL armed,pending,changed;} MleUi;
static void mle_ui_disarm(MleUi *ui){ui->armed=FALSE;}
static void mle_ui_invalidate(MleUi *ui){ui->armed=FALSE;}
static void mle_ui_clear(MleUi *ui){if(!ui->pending)ZeroMemory(ui,sizeof(*ui));}
static BOOL mle_ui_result(MleUi *ui,int *result,Speech *speech){(void)ui;(void)result;(void)speech;return FALSE;}
static BOOL mle_ui_step(MleUi *ui,Speech *speech){(void)speech;ui->changed=FALSE;return FALSE;}
static BOOL mle_ui_activate(MleUi *ui,HMODULE self,const MapDocument *doc,const MpCountrySource *source,unsigned kind,Speech *speech){
    (void)ui;(void)self;(void)doc;(void)source;(void)kind;(void)speech;return FALSE;
}
typedef struct MpCountryFilter {BOOL pending;} MpCountryFilter;
typedef struct MpCountryUi {BOOL open,building,pending,failed,announced,naming,cancelled_naming,sort_requested;
    int area_request,selection_result,exit_action;DWORD exit_tick;LONG exit_generation;
    MpCountrySource *source;MpCountryFilter *filter;}MpCountryUi;
typedef struct MlsUi {BOOL pending,changed,closed,open,invalidate_cache;} MlsUi;
static void mls_ui_invalidate(MlsUi *ui,MpCountryUi *c){(void)c;ui->open=FALSE;}
static void mls_ui_clear(MlsUi *ui,MpCountryUi *c){(void)c;if(!ui->pending)ZeroMemory(ui,sizeof(*ui));}
static BOOL mls_ui_result(MlsUi *ui,MpCountryUi *c,int *r,Speech *s){
    (void)ui;(void)s;if(c && c->filter && c->filter->pending && r && *r){c->filter->pending=FALSE;*r=0;return TRUE;}return FALSE;
}
static BOOL mls_ui_step(MlsUi *ui,HMODULE self,MpCountryUi *c,Speech *s){(void)self;(void)c;(void)s;ui->changed=FALSE;return FALSE;}
static BOOL mls_ui_open(MlsUi *ui,MpCountryUi *c,const MapDocument *doc,unsigned position,uint32_t reference,Speech *s){
    (void)ui;(void)doc;(void)c;(void)position;(void)reference;(void)s;return FALSE;
}
enum {MPW_TREE,MPW_TABS,MPW_CONTENT,MPW_BUTTONS,MPW_AREA_COUNT};
typedef struct MpWorkspace {
    BOOL pending,changed,announced,overview_cached,overview_ready,overview_preparing,pending_overview,overview_cancelled;
    BOOL extra_armed,extra_cancel;
    MpCountryPanelDocument *document;
    unsigned area,button_position;ULONG_PTR serial;
}MpWorkspace;
static void mpwo_forget_cache(MpWorkspace *w){w->overview_cached=FALSE;w->overview_ready=FALSE;}
static void mpw_invalidate(MpWorkspace *w){w->changed=FALSE;w->overview_ready=w->overview_preparing=FALSE;
    if(w->pending_overview)w->overview_cancelled=TRUE;}
static void mpw_clear(MpWorkspace *w){ZeroMemory(w,sizeof(*w));}
static void mpw_area(MpWorkspace *w,int action){++area_handoffs;w->area=(w->area+(action==NAV_AREA_PREV?MPW_AREA_COUNT-1u:1u))%MPW_AREA_COUNT;w->changed=TRUE;w->announced=FALSE;}
static void mpw_result(MpWorkspace *w,int *r,Speech *s){(void)s;
    if(w->pending && w->pending_overview && *r){++overview_results;w->pending=w->pending_overview=FALSE;
        w->overview_preparing=FALSE;w->overview_cancelled=FALSE;w->announced=FALSE;*r=0;}}
/* Wyłącznie granica routingu. Pełny helper i serial publication bada workspace fixture. */
static BOOL mpw_overview_input(MpWorkspace *w,Speech *s){
    ++overview_inputs;
    if(!w->pending_overview || !foreground || paused){gate_input(FALSE);return FALSE;}
    gate_input_mode(TRUE,INPUT_MODE_MAP_CONTENT);int action=take_input();if(!action)return FALSE;
    if(action==NAV_AREA_NEXT || action==NAV_AREA_PREV || action==NAV_BACK){
        w->overview_preparing=FALSE;w->overview_cancelled=TRUE;
        if(action==NAV_BACK){w->area=MPW_TREE;w->changed=TRUE;w->announced=FALSE;}
        else mpw_area(w,action);
        gate_input(FALSE);
    }
    w->announced=ca_say(s,L"Przygotowywanie podpisów liczników: własne wejście odczytowe.");return TRUE;
}
static BOOL mpw_start_step(MpWorkspace *w,Speech *s){(void)w;(void)s;return FALSE;}
static void mpw_start_disarm(MpWorkspace *w){(void)w;}
static BOOL mls_ui_refresh(MlsUi *s,MpCountryUi *c,Speech *speech){(void)s;(void)c;(void)speech;return FALSE;}
static void mpc_ui_sort_invalidate(MpCountryUi *ui){ui->failed=TRUE;ui->announced=FALSE;}
static BOOL mpc_ui_sort_origin(const MpCountryUi *ui,const MapDocument *d,unsigned *p,uint32_t *r){(void)ui;(void)d;(void)p;(void)r;return FALSE;}
static int mpw_step(MpWorkspace *w,MpCountryUi *c,HMODULE self,const MapDocument *d,Speech *s){
    (void)self;(void)d;(void)s;
    /* Substitute the workspace boundary, not the native close actor. The
     * actual workspace/country fixtures independently test this key route. */
    if(c->exit_action)return MPW_LEAVE_LIST;
    if(workspace_list_keys && c->open && w->area==MPW_TREE) {
        gate_input_mode(TRUE,INPUT_MODE_MAP_TREE);int action=take_input();
        if(action==NAV_AREA_NEXT || action==NAV_AREA_PREV || action==NAV_BACK) {
            c->exit_action=action;c->exit_tick=last_input_tick;c->exit_generation=pause_generation;
            gate_input(FALSE);return MPW_LEAVE_LIST;
        }
        return MPW_HANDLED;
    }
    return MPW_NONE;
}
static BOOL mpc_ui_owned(const MpCountryUi *ui){return ui && (ui->pending || (ui->filter && ui->filter->pending));}
static void mpc_ui_exit_clear(MpCountryUi *ui){ui->exit_action=0;ui->exit_tick=0;ui->exit_generation=0;}
static void mpc_ui_clear(MpCountryUi *ui){if(!mpc_ui_owned(ui))ZeroMemory(ui,sizeof(*ui));}
static void mpc_ui_suspend(MpCountryUi *ui){mpc_ui_exit_clear(ui);if(ui->building){ui->building=FALSE;ui->failed=TRUE;}
    if(ui->naming){ui->naming=FALSE;ui->cancelled_naming=ui->pending;}ui->announced=FALSE;}
static BOOL mp_country_source_ready(const MapDocument *doc){
    ++source_queries;
    return source_ready && graph && doc && doc->loaded && doc->list_known && doc->list_visible &&
        doc->vars.known && doc->vars.selected && !memcmp(doc,&live,sizeof(live));
}
static BOOL mpc_ui_open(MpCountryUi *ui,const MapDocument *doc,Speech *speech){
    ++tree_opens;
    if(!tree_open_ok || !source_ready || !mp_document_current(doc) ||
       !doc->list_known || !doc->list_visible || !doc->vars.known || !doc->vars.selected){
        mpc_ui_clear(ui);ca_say(speech,L"Nie potwierdzono pełnego źródła krajów. Lista nie została otwarta.");return FALSE;
    }
    ui->open=TRUE;ui->building=TRUE;return TRUE;
}
static BOOL mpc_ui_step(MpCountryUi *ui,HMODULE self,const MapDocument *doc,Speech *speech){
    (void)self;(void)doc;(void)speech;
    if(!ui->open)return FALSE;
    if(ui->naming){
        gate_input_mode(TRUE,INPUT_MODE_MAP_TREE);int action=take_input();
        if(action==NAV_AREA_NEXT || action==NAV_AREA_PREV || action==NAV_BACK){
            gate_input(FALSE);
            if(ui->pending)ca_say(speech,L"Lista krajów jest zajęta odczytem lub wyborem. Nie opuszczono listy.");
            else {ui->naming=FALSE;ui->exit_action=action;ui->exit_tick=last_input_tick;ui->exit_generation=pause_generation;}
        }
        if(!ui->naming)gate_input(FALSE);return TRUE;
    }
    if(ui->building && !ui->pending){ui->pending=TRUE;++country_reads;gate_input(FALSE);}
    else if(event==NAV_BACK){event=0;ui->open=FALSE;}
    return TRUE;
}
static void mpc_ui_result(MpCountryUi *ui,const MapDocument *doc,int *result){
    (void)doc;
    if(ui->pending && *result){++country_results;ui->pending=FALSE;
        if(ui->cancelled_naming){ui->cancelled_naming=FALSE;*result=0;return;}
        if(*result!=ACT_MAP_READ || (!ui->building && !ui->naming))ui->failed=TRUE;
        ui->building=ui->naming=FALSE;*result=0;}
}
/* Explicit service contracts at the controller boundary. These do not
 * execute native Toggle, picker, event dispatch or an actor's ABI. */
static BOOL mpc_ui_exit_source_prepare(MpCountryUi *next,const MapDocument *doc) {
    ++source_prepares;
    BOOL valid=source_prepare_ok && next && doc && doc->loaded && doc->list_known && !doc->list_visible &&
        doc->vars.known && !doc->vars.selected && mp_document_current(doc);
    if(valid)next->source=&fresh_source;
    if(valid && source_prepare_after_read) {
        if(source_prepare_after_read==1u)fixture_tick=source_prepare_expiry_tick;
        else ++pause_generation;
        source_prepare_after_read=0;
    }
    return valid;
}
static void mpc_ui_exit_source_commit(MpCountryUi *ui,MpCountryUi *next) {
    ++source_commits;mpc_ui_clear(ui);
    if(next) {*ui=*next;ZeroMemory(next,sizeof(*next));}
    ui->open=FALSE;
}
static BOOL mpl_close_identity_same(const MapDocument *before,const MapDocument *after) {
    ++close_identity_queries;
    return before && after && before->loaded && after->loaded &&
        !memcmp(&before->layout.proof,&after->layout.proof,sizeof(before->layout.proof)) &&
        before->layout.back==after->layout.back && before->layout.back_outer==after->layout.back_outer &&
        before->layout.tab==after->layout.tab && before->layout.tab_outer==after->layout.tab_outer &&
        before->layout.list==after->layout.list && before->layout.list_container==after->layout.list_container &&
        before->vars.model==after->vars.model && before->vars.record==after->vars.record &&
        before->vars.vtable==after->vars.vtable && before->vars.type==after->vars.type;
}
static BOOL request_mpl_close(HMODULE self,const MapDocument *doc,DWORD tick,LONG generation,ULONG_PTR *serial) {
    (void)self;++close_requests;close_request_tick=tick;
    close_request_generation=generation;
    if(doc)close_request_document=*doc;
    if(close_request_generation_race)++pause_generation;
    if(!close_request_ok || !serial || !doc || !mp_document_current(doc) ||
       !doc->list_known || !doc->list_visible || !doc->vars.known || !doc->vars.selected ||
       !foreground || paused || navigation_paused || generation!=pause_generation || GetTickCount()-tick>=300u)return FALSE;
    close_job_serial=0xA000u+(++close_posts);*serial=close_job_serial;return TRUE;
}
static BOOL mpl_closed_ready(const MapDocument *doc) {
    ++closed_ready_queries;
    return doc && doc->list_known && !doc->list_visible && doc->vars.known && !doc->vars.selected &&
        foreground && !paused && !navigation_paused && mp_document_current(doc) &&
        mp_surface_ready(doc,MP_BACK) && mp_surface_ready(doc,MP_LIST);
}
static BOOL mpl_close_confirmed(const MapDocument *doc,ULONG_PTR serial) {
    ++close_ack_queries;
    return close_ack_ready && serial && serial==close_job_serial && doc &&
        mpl_close_identity_same(&close_request_document,doc) && mpl_closed_ready(doc);
}
static BOOL request_mgr_action(HMODULE self,const MapDocument *doc,BOOL closing,ULONG_PTR *serial) {
    (void)self;(void)doc;(void)closing;(void)serial;return FALSE;
}
static unsigned mgr_current_state(ULONG_PTR serial) {(void)serial;return 0;}
static unsigned mgr_result_state(ULONG_PTR serial) {(void)serial;return 0;}
#include "map_controller.inc"
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#x);exit(1);}} while(0)
static void reset(void) {
    read_only_popup=FALSE;
    memset(&live,0,sizeof(live));live.loaded=TRUE;live.list_known=TRUE;live.count=MP_ITEM_COUNT;
    live.layout.proof.session.handler=10;live.layout.proof.session.idler=11;live.layout.proof.session.phase=1;
    live.layout.proof.model=12;live.layout.proof.model_vtable=13;live.layout.proof.model_secondary=14;
    live.layout.proof.handler_backlink=10;live.layout.proof.owner=15;live.layout.proof.layer=16;
    live.layout.proof.root=17;live.layout.proof.context=18;live.layout.proof.data=19;live.layout.proof.record=20;
    live.layout.proof.records=(TestVector){21,2,2};live.layout.proof.type=1297;
    live.layout.proof.record_type[0]=1297;live.layout.proof.record_type[1]=375;live.layout.proof.tag=live.layout.proof.supplied=1;
    live.layout.back=22;live.layout.back_outer=23;live.layout.tab=24;live.layout.tab_outer=24;
    live.layout.tab_caption=25;live.layout.list=26;live.layout.list_container=27;
    live.vars=(MpVarsState){.model=28,.record=29,.vtable=30,.array=31,.type=375,
        .generation=1,.mask=7,.count=1,.max_probe=1,.known=TRUE,.selected=FALSE};
    graph=foreground=surface_back=surface_list=current_ok=request_ok=say_ok=TRUE;
    source_ready=tree_open_ok=TRUE;
    source_prepare_ok=close_request_ok=TRUE;close_ack_ready=workspace_list_keys=close_request_generation_race=FALSE;
    source_identity=fixture_source.identity=700u;close_job_serial=0;close_request_tick=0;close_request_generation=0;
    fresh_source.identity=source_identity+1u;source_prepare_after_read=0;source_prepare_expiry_tick=0;
    ZeroMemory(&close_request_document,sizeof(close_request_document));
    source_prepares=source_commits=closed_ready_queries=close_requests=close_posts=close_ack_queries=close_identity_queries=close_confirmed_logs=area_handoffs=0;
    paused=frontend=menu_ready=FALSE;navigation_paused=pause_generation=0;gate=TRUE;event=0;fixture_tick=last_input_tick=10000u;
    snapshots=surface_calls=current_calls=requests=posts=messages=logs=return_queries=menu_queries=gate_mode=0;
    request_kind=return_state=visibility_logs=closed_observed_logs=map_read_notices=map_initial_notices=0;request_confirmed=FALSE;
    read_diagnostic_count=read_diagnostic_parse_failures=mp_read_diagnostic_lines=0;
    ZeroMemory(read_diagnostic,sizeof(read_diagnostic));mp_surface_failure_stage=MP_SURFACE_OK;
    ZeroMemory(&mp_surface_popup_failure,sizeof(mp_surface_popup_failure));
    ZeroMemory(popup_diagnostic,sizeof(popup_diagnostic));popup_diagnostic_count=0;fixture_surface_popup_failure=FALSE;
    source_queries=tree_opens=country_reads=country_results=0;
    overview_inputs=overview_results=0;
    format_failed_kind=UINT32_MAX;last_speech[0]=last_log[0]=0;
}
static void prepare(MapUi *ui,Speech *speech) {
    BOOL returned=TRUE;
    CHECK(mp_step(ui,NULL,speech,&returned) && ui->announced && ui->document && ui->scratch && !returned && !gate && !requests);
    CHECK(ui->document->loaded && ui->document->count==3u);
}
static void choose(MapUi *ui,Speech *speech,unsigned kind) {
    BOOL returned=TRUE;
    event=kind==MP_BACK?NAV_LAST:kind==MP_INFO?NAV_FIRST:NAV_NEXT;
    CHECK(mp_step(ui,NULL,speech,&returned) && ui->selection==(int)kind && !returned);
}
static void post(MapUi *ui,Speech *speech,unsigned kind) {
    BOOL returned=TRUE;choose(ui,speech,kind);event=NAV_ACTIVATE;
    CHECK(mp_step(ui,NULL,speech,&returned) && !returned);
    if(kind==MP_BACK) {
        CHECK(ui->confirmation && !ui->pending);event=NAV_ACTIVATE;
        CHECK(mp_step(ui,NULL,speech,&returned) && !returned);
    }
    CHECK(ui->pending && request_kind==kind && request_confirmed==(kind==MP_BACK));
}
static void dispatched(MapUi *ui,Speech *speech) {
    int result=ACT_MENU_DISPATCHED;mp_result(ui,&result,speech);
    CHECK(!result && !ui->pending && ui->awaiting && ui->deadline==fixture_tick+8000u && !ui->confirmation);
}
static void test_basic_and_return(Speech *speech) {
    MapUi ui={0};BOOL returned=TRUE;reset();prepare(&ui,speech);
    event=NAV_ACTIVATE;CHECK(mp_step(&ui,NULL,speech,&returned) && gate_mode==INPUT_MODE_MAP && gate && !requests && !ui.confirmation);
    choose(&ui,speech,MP_BACK);event=NAV_BACK;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !requests && !ui.confirmation && wcsstr(last_speech,L"Escape nie uruchamia")!=NULL);
    event=NAV_TOGGLE;CHECK(mp_step(&ui,NULL,speech,&returned) && !requests && !ui.confirmation);
    event=NAV_ACTIVATE;CHECK(mp_step(&ui,NULL,speech,&returned) && ui.confirmation && !requests);
    event=NAV_ACTIVATE;CHECK(mp_step(&ui,NULL,speech,&returned) && ui.pending && posts==1u && request_confirmed);
    unsigned prior_snapshots=snapshots,prior_queries=return_queries;
    event=NAV_ACTIVATE;CHECK(mp_step(&ui,NULL,speech,&returned) && !event && ui.pending && !gate && posts==1u);
    CHECK(snapshots==prior_snapshots && return_queries==prior_queries);
    mp_invalidate(&ui);CHECK(ui.pending && ui.document && !ui.confirmation);int zero=0;mp_result(&ui,&zero,speech);CHECK(ui.pending);
    dispatched(&ui,speech);graph=FALSE;return_state=1u;frontend=TRUE;
    CHECK(!mp_step(&ui,NULL,speech,&returned) && returned && ui.awaiting_menu && !ui.awaiting && !gate);
    CHECK(snapshots==prior_snapshots && ui.document && !logs);
    prior_queries=return_queries;
    /* Kolejne oczekiwania nie mogą ponownie resetować 10 s retry workera. */
    for(unsigned i=0;i<3u;++i) {
        fixture_tick+=5000u;returned=TRUE;
        CHECK(!mp_step(&ui,NULL,speech,&returned) && !returned && ui.awaiting_menu && !gate);
        CHECK(return_queries==prior_queries && snapshots==prior_snapshots && posts==1u && !logs);
    }
    foreground=FALSE;paused=TRUE;mp_invalidate(&ui);returned=TRUE;
    CHECK(!mp_step(&ui,NULL,speech,&returned) && !returned && ui.awaiting_menu && !gate && !ui.pending);
    foreground=TRUE;paused=FALSE;
    Menu stale={0},fresh={9};
    menu_ready=TRUE;CHECK(!mp_menu_return(&ui,&stale,speech) && ui.awaiting_menu && !logs);
    menu_ready=FALSE;CHECK(!mp_menu_return(&ui,&fresh,speech) && ui.awaiting_menu);
    menu_ready=TRUE;frontend=FALSE;CHECK(!mp_menu_return(&ui,&fresh,speech) && ui.awaiting_menu);
    frontend=TRUE;CHECK(mp_menu_return(&ui,&fresh,speech) && !ui.document && !ui.scratch && !ui.confirm_document && !ui.awaiting_menu && logs==1u);
    CHECK(wcsstr(last_speech,L"Menu ponownie dostępne")!=NULL);mp_clear(&ui);
}
static void test_confirmation_invalidation(Speech *speech) {
    MapUi ui={0};BOOL returned;
    reset();prepare(&ui,speech);choose(&ui,speech,MP_BACK);event=NAV_ACTIVATE;mp_step(&ui,NULL,speech,&returned);
    CHECK(ui.confirmation && !requests);fixture_tick=ui.confirm_deadline;last_input_tick=fixture_tick;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.confirmation && ui.confirm_deadline==fixture_tick+15000u && !requests);mp_clear(&ui);
    reset();prepare(&ui,speech);choose(&ui,speech,MP_BACK);event=NAV_ACTIVATE;mp_step(&ui,NULL,speech,&returned);
    ++live.layout.path_stamp;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.confirmation && !requests && ui.confirm_document->layout.path_stamp==1u);mp_clear(&ui);
    reset();prepare(&ui,speech);choose(&ui,speech,MP_BACK);event=NAV_ACTIVATE;mp_step(&ui,NULL,speech,&returned);
    event=NAV_FIRST;CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.confirmation && !requests);mp_clear(&ui);
    reset();prepare(&ui,speech);choose(&ui,speech,MP_BACK);event=NAV_ACTIVATE;mp_step(&ui,NULL,speech,&returned);
    unsigned prior_snapshots=snapshots;foreground=FALSE;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.confirmation && !event && !gate && !requests && snapshots==prior_snapshots);
    foreground=TRUE;CHECK(mp_step(&ui,NULL,speech,&returned) && ui.announced && !requests);
    event=NAV_ACTIVATE;CHECK(mp_step(&ui,NULL,speech,&returned) && ui.confirmation && !requests);
    paused=TRUE;mp_invalidate(&ui);gate_input(FALSE);CHECK(!ui.confirmation && !gate && !event);
    paused=FALSE;CHECK(mp_step(&ui,NULL,speech,&returned) && ui.announced && !requests);mp_clear(&ui);
}
static void test_pending_focus_lifecycle(Speech *speech) {
    MapUi ui={0};BOOL returned=TRUE;reset();prepare(&ui,speech);post(&ui,speech,MP_BACK);
    unsigned prior_snapshots=snapshots;foreground=FALSE;paused=TRUE;mp_invalidate(&ui);gate_input(FALSE);
    CHECK(ui.pending && !ui.confirmation && !gate && posts==1u);
    /* Worker odbiera wynik przed gałęzią pauzy/fokusu. Invalidate nie może
     * utracić zobowiązania ACK nawet gdy mowa i graf nie są teraz dostępne. */
    dispatched(&ui,speech);mp_invalidate(&ui);CHECK(ui.awaiting && !ui.pending && ui.document);
    paused=FALSE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !returned && ui.awaiting && !gate && snapshots==prior_snapshots);
    foreground=TRUE;graph=FALSE;frontend=TRUE;return_state=1u;
    CHECK(!mp_step(&ui,NULL,speech,&returned) && returned && ui.awaiting_menu && !ui.awaiting && !gate && posts==1u);
    returned=TRUE;CHECK(!mp_step(&ui,NULL,speech,&returned) && !returned && ui.awaiting_menu && !logs);
    mp_clear(&ui);
}
static void test_modal_and_timeout(Speech *speech) {
    MapUi ui={0};BOOL returned;reset();prepare(&ui,speech);post(&ui,speech,MP_BACK);dispatched(&ui,speech);
    return_state=2u;graph=FALSE;unsigned prior_snapshots=snapshots;
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.awaiting_modal && !ui.awaiting && !returned && !gate && posts==1u);
    CHECK(wcsstr(last_speech,L"osobne potwierdzenie")!=NULL && snapshots==prior_snapshots);
    unsigned prior_messages=messages;fixture_tick+=9000u;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.awaiting_modal && !event && messages==prior_messages && posts==1u);
    mp_invalidate(&ui);CHECK(ui.awaiting_modal && !ui.modal_notice);
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.modal_notice && messages==prior_messages+1u && posts==1u);
    return_state=0u;CHECK(mp_step(&ui,NULL,speech,&returned) && ui.awaiting_modal && requests==1u && posts==1u);
    graph=TRUE;last_input_tick=fixture_tick;CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.awaiting_modal && ui.announced && posts==1u && !returned);mp_clear(&ui);
    reset();prepare(&ui,speech);post(&ui,speech,MP_BACK);fixture_tick=UINT32_MAX-4000u;dispatched(&ui,speech);
    graph=FALSE;DWORD deadline=ui.deadline;fixture_tick=deadline-1u;
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.awaiting && !gate && posts==1u);
    fixture_tick=deadline;CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.awaiting && !returned && posts==1u && logs==1u);
    CHECK(wcsstr(last_speech,L"Nie ponawiam")!=NULL);mp_clear(&ui);
    reset();prepare(&ui,speech);post(&ui,speech,MP_BACK);dispatched(&ui,speech);return_state=2u;mp_step(&ui,NULL,speech,&returned);
    frontend=TRUE;return_state=1u;graph=FALSE;
    CHECK(!mp_step(&ui,NULL,speech,&returned) && returned && ui.awaiting_menu && !ui.awaiting_modal && posts==1u && !logs);mp_clear(&ui);
}
static void test_refusals_and_unreadable(Speech *speech) {
    MapUi ui={0};BOOL returned;reset();graph=FALSE;
    CHECK(!mp_step(&ui,NULL,speech,&returned) && !returned && !ui.document && !ui.scratch && !requests && !messages);mp_clear(&ui);
    reset();prepare(&ui,speech);MapDocument before=*ui.document;graph=FALSE;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.announced && !gate && !requests && !memcmp(ui.document,&before,sizeof(before)));mp_clear(&ui);
    reset();prepare(&ui,speech);choose(&ui,speech,MP_LIST);surface_list=FALSE;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !requests && !gate && !ui.pending);mp_clear(&ui);
    reset();prepare(&ui,speech);surface_back=FALSE;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !requests && !gate);mp_clear(&ui);
    reset();prepare(&ui,speech);choose(&ui,speech,MP_LIST);current_ok=FALSE;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !requests && !ui.announced && !gate);mp_clear(&ui);
    reset();prepare(&ui,speech);choose(&ui,speech,MP_LIST);request_ok=FALSE;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && requests==1u && !posts && !ui.pending);mp_clear(&ui);
    reset();format_failed_kind=MP_INFO;prepare(&ui,speech);CHECK(ui.unreadable);
    event=NAV_ACTIVATE;CHECK(mp_step(&ui,NULL,speech,&returned) && !requests && wcsstr(last_speech,L"nieodczytanej")!=NULL);
    choose(&ui,speech,MP_LIST);CHECK(!ui.unreadable && !requests);format_failed_kind=MP_BACK;choose(&ui,speech,MP_BACK);
    CHECK(ui.unreadable);event=NAV_ACTIVATE;CHECK(mp_step(&ui,NULL,speech,&returned) && !requests && !ui.confirmation);
    event=NAV_BACK;CHECK(mp_step(&ui,NULL,speech,&returned) && !requests && !ui.confirmation);mp_clear(&ui);
    reset();say_ok=FALSE;CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.announced && !gate && !requests);
    say_ok=TRUE;CHECK(mp_step(&ui,NULL,speech,&returned) && ui.announced);choose(&ui,speech,MP_BACK);say_ok=FALSE;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.confirmation && !requests);mp_clear(&ui);
    const int failures[4]={ACT_EXPIRED,ACT_OCCLUDED,ACT_DISABLED,ACT_FAULT};
    for(unsigned i=0;i<4;++i) {
        reset();prepare(&ui,speech);post(&ui,speech,MP_BACK);int result=failures[i];mp_result(&ui,&result,speech);
        CHECK(!result && !ui.pending && !ui.awaiting && !ui.confirmation && posts==1u && !ui.announced);
        CHECK(mp_step(&ui,NULL,speech,&returned) && ui.announced && posts==1u);mp_clear(&ui);
    }
    reset();int unrelated=ACT_MENU_DISPATCHED;mp_result(&ui,&unrelated,speech);CHECK(unrelated==ACT_MENU_DISPATCHED && !messages);mp_clear(&ui);
}
static void list_open_state(void) {
    live.list_known=live.list_visible=TRUE;live.vars.known=live.vars.selected=TRUE;
    ++live.vars.generation;++live.vars.array;++live.vars.count;++live.layout.path_stamp;
}
static void test_list_two_phases(Speech *speech) {
    MapUi ui={0};BOOL returned=TRUE;reset();prepare(&ui,speech);post(&ui,speech,MP_LIST);
    CHECK(ui.list_open_intent && !ui.countries.pending && !tree_opens && posts==1u);
    MapDocument baseline=*ui.document;unsigned old_messages=messages;
    event=NAV_ACTIVATE;CHECK(mp_step(&ui,NULL,speech,&returned) && !event && ui.pending && posts==1u && !tree_opens);
    dispatched(&ui,speech);
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.awaiting && !source_queries && !tree_opens && messages==old_messages);
    list_open_state();source_ready=FALSE;
    for(unsigned i=0;i<3u;++i) {
        fixture_tick+=500u;
        CHECK(mp_step(&ui,NULL,speech,&returned) && ui.awaiting && ui.list_open_intent && !tree_opens && posts==1u);
        CHECK(!memcmp(ui.document,&baseline,sizeof(baseline)) && messages==old_messages && !ui.countries.pending);
    }
    CHECK(source_queries==3u);source_ready=TRUE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !returned && !ui.awaiting && !ui.pending && !ui.list_open_intent);
    CHECK(tree_opens==1u && posts==1u && visibility_logs==1u && !closed_observed_logs);
    /* Źródło dostaje świeży dokument. Invalidate wykonany po otwarciu
     * zepsułby poniższy stan building/failed. */
    CHECK(!memcmp(ui.document,&live,sizeof(live)) && ui.countries.open && ui.countries.building && !ui.countries.failed);
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.countries.pending && !ui.pending && country_reads==1u && posts==1u);
    event=NAV_ACTIVATE;CHECK(mp_step(&ui,NULL,speech,&returned) && !event && ui.countries.pending && !ui.pending && posts==1u);
    int read_result=ACT_MAP_READ;mp_result(&ui,&read_result,speech);
    CHECK(!read_result && !ui.countries.pending && !ui.pending && country_results==1u && !ui.countries.failed);
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.countries.open && !ui.awaiting && tree_opens==1u && posts==1u);
    mp_clear(&ui);
    /* Otwarty panel uruchamia wyłącznie prezentację, bez kolejnego Toggle. */
    reset();list_open_state();prepare(&ui,speech);choose(&ui,speech,MP_LIST);event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && tree_opens==1u && !posts && !requests && !ui.pending && !ui.awaiting);
    CHECK(ui.countries.open && ui.countries.building && !ui.countries.failed);mp_clear(&ui);
    /* Nieznany stan jest czytelny, ale nie powoduje przełączenia ani drzewa. */
    reset();live.list_known=FALSE;live.vars.known=FALSE;prepare(&ui,speech);choose(&ui,speech,MP_LIST);event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !posts && !requests && !tree_opens && !ui.pending && !ui.awaiting);
    CHECK(wcsstr(last_speech,L"Nie potwierdzono stanu")!=NULL);post(&ui,speech,MP_BACK);
    CHECK(posts==1u && request_kind==MP_BACK && !tree_opens);mp_clear(&ui);
}
static void test_list_wait_limits(Speech *speech) {
    MapUi ui={0};BOOL returned=TRUE;reset();prepare(&ui,speech);post(&ui,speech,MP_LIST);dispatched(&ui,speech);
    MapDocument baseline=*ui.document;unsigned old_messages=messages;
    graph=FALSE;
    for(unsigned i=0;i<3u;++i) {
        fixture_tick+=250u;
        CHECK(mp_step(&ui,NULL,speech,&returned) && ui.awaiting && !tree_opens && posts==1u && messages==old_messages);
        CHECK(!memcmp(ui.document,&baseline,sizeof(baseline)));
    }
    graph=TRUE;list_open_state();fixture_tick=ui.deadline;
    /* Poprawny późny stan nie jest ACK w zakończonym własnym oknie. */
    CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.awaiting && !ui.list_open_intent && !tree_opens && posts==1u && !visibility_logs);
    CHECK(wcsstr(last_speech,L"Nie ponawiam")!=NULL && !memcmp(ui.document,&baseline,sizeof(baseline)));
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.announced && !tree_opens && posts==1u);
    last_input_tick=fixture_tick;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && tree_opens==1u && posts==1u && ui.countries.open);mp_clear(&ui);
    /* Lista nadal zamknięta albo otwarta z niegotowym źródłem: ten sam
     * deadline, bez mowy co odczyt, retry Toggle i domniemanej pustej listy. */
    for(unsigned open=0;open<2u;++open) {
        reset();prepare(&ui,speech);post(&ui,speech,MP_LIST);dispatched(&ui,speech);
        if(open)list_open_state();source_ready=FALSE;old_messages=messages;
        fixture_tick=ui.deadline-1u;
        CHECK(mp_step(&ui,NULL,speech,&returned) && ui.awaiting && !tree_opens && posts==1u && messages==old_messages);
        fixture_tick=ui.deadline;CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.awaiting && !tree_opens && posts==1u);
        CHECK(mp_step(&ui,NULL,speech,&returned) && ui.announced && !tree_opens && posts==1u);
        last_input_tick=fixture_tick;post(&ui,speech,MP_BACK);CHECK(posts==2u && request_kind==MP_BACK);mp_clear(&ui);
    }
    /* SourceReady nie zastępuje dwóch pełnych samplings loadera. Jego
     * odmowa nie blokuje świeżych kontrolek lub Wstecz i nie ponawia Toggle. */
    reset();prepare(&ui,speech);post(&ui,speech,MP_LIST);dispatched(&ui,speech);list_open_state();tree_open_ok=FALSE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.awaiting && tree_opens==1u && !ui.countries.open && posts==1u);
    CHECK(wcsstr(last_speech,L"Lista nie została otwarta")!=NULL);
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.announced && tree_opens==1u && posts==1u);
    post(&ui,speech,MP_BACK);CHECK(posts==2u && request_kind==MP_BACK && tree_opens==1u);mp_clear(&ui);
}
static void test_list_owner_and_focus(Speech *speech) {
    MapUi ui={0};BOOL returned=TRUE;
    for(unsigned field=0;field<7u;++field) {
        reset();prepare(&ui,speech);post(&ui,speech,MP_LIST);dispatched(&ui,speech);list_open_state();
        if(field==0u)++live.vars.model;else if(field==1u)++live.vars.record;
        else if(field==2u)++live.vars.vtable;else if(field==3u)++live.vars.type;
        else if(field==4u)++live.layout.proof.owner;else if(field==5u)++live.layout.list;
        else ++live.layout.list_container;
        CHECK(mp_step(&ui,NULL,speech,&returned) && ui.awaiting && !tree_opens && !source_queries && posts==1u && !visibility_logs);
        fixture_tick=ui.deadline;
        CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.awaiting && !tree_opens && posts==1u && !visibility_logs);mp_clear(&ui);
    }
    /* Pause/focus kasuje intent, lecz pending musi odbierać dokładnie swój
     * wynik. Przy późnym otwartym panelu potrzebny jest nowy świadomy Enter. */
    for(unsigned loss=0;loss<2u;++loss) {
        reset();prepare(&ui,speech);post(&ui,speech,MP_LIST);
        if(loss){paused=TRUE;mp_invalidate(&ui);gate_input(FALSE);}
        else {foreground=FALSE;CHECK(mp_step(&ui,NULL,speech,&returned) && ui.pending && !gate);}
        CHECK(ui.pending && !ui.list_open_intent && !tree_opens && posts==1u);
        dispatched(&ui,speech);CHECK(ui.awaiting && !ui.list_open_intent && !ui.countries.pending);
        foreground=TRUE;paused=FALSE;list_open_state();
        CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.awaiting && !ui.pending && !tree_opens && !visibility_logs && posts==1u);
        CHECK(wcsstr(last_speech,L"Przerwano otwarcie listy krajów")!=NULL);
        CHECK(mp_step(&ui,NULL,speech,&returned) && ui.announced && !tree_opens && posts==1u);
        event=NAV_ACTIVATE;CHECK(mp_step(&ui,NULL,speech,&returned) && tree_opens==1u && posts==1u && ui.countries.open);mp_clear(&ui);
    }
    /* Utrata fokusu po dispatched również nie może odnawiać zamiaru. */
    reset();prepare(&ui,speech);post(&ui,speech,MP_LIST);dispatched(&ui,speech);
    foreground=FALSE;CHECK(mp_step(&ui,NULL,speech,&returned) && ui.awaiting && !ui.list_open_intent && !tree_opens);
    foreground=TRUE;list_open_state();CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.awaiting && !tree_opens && posts==1u);mp_clear(&ui);
    const int failures[3]={ACT_EXPIRED,ACT_OCCLUDED,ACT_DISABLED};
    for(unsigned i=0;i<3u;++i) {
        reset();prepare(&ui,speech);post(&ui,speech,MP_LIST);int result=failures[i];mp_result(&ui,&result,speech);
        CHECK(!result && !ui.pending && !ui.awaiting && !ui.list_open_intent && !tree_opens && posts==1u);
        list_open_state();CHECK(mp_step(&ui,NULL,speech,&returned) && ui.announced && !tree_opens && !visibility_logs && posts==1u);mp_clear(&ui);
    }
}
/* Weryfikuje rozdział focus/pause od faktycznej zmiany ownera/świata.
 * Cache ani jego utrata nie uruchamiają żądania lub native callbacku. */
static void test_overview_owner_cache(Speech *speech) {
    MapUi ui={0};BOOL returned=TRUE;
    reset();prepare(&ui,speech);ui.workspace.overview_cached=ui.workspace.overview_ready=TRUE;
    unsigned before=snapshots;foreground=FALSE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !returned && snapshots==before && !requests && !posts);
    CHECK(ui.workspace.overview_cached && !ui.workspace.overview_ready);
    foreground=TRUE;CHECK(mp_step(&ui,NULL,speech,&returned) && ui.workspace.overview_cached && !requests && !posts);
    ui.workspace.overview_ready=TRUE;paused=TRUE;mp_invalidate(&ui);gate_input(FALSE);
    CHECK(ui.workspace.overview_cached && !ui.workspace.overview_ready);
    paused=FALSE;CHECK(mp_step(&ui,NULL,speech,&returned) && ui.workspace.overview_cached && !requests && !posts);
    /* Sama publiczna Vars.generation nie oznacza innego ownera. */
    ++live.vars.generation;
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.workspace.overview_cached && !requests && !posts);mp_clear(&ui);
    for(unsigned field=0;field<9u;++field) {
        reset();prepare(&ui,speech);ui.workspace.overview_cached=ui.workspace.overview_ready=TRUE;
        if(field==0u)++live.layout.proof.session.handler;
        else if(field==1u)++live.layout.proof.model;
        else if(field==2u)++live.layout.proof.model_vtable;
        else if(field==3u)++live.layout.proof.owner;
        else if(field==4u)++live.layout.proof.context;
        else if(field==5u)++live.vars.model;
        else if(field==6u)++live.vars.record;
        else if(field==7u)++live.vars.vtable;
        else ++live.vars.type;
        CHECK(!mp_same_owner(ui.document,&live));
        CHECK(mp_step(&ui,NULL,speech,&returned) && !returned && ui.document && !memcmp(ui.document,&live,sizeof(live)));
        CHECK(!ui.workspace.overview_cached && !ui.workspace.overview_ready && !requests && !posts);
        mp_clear(&ui);
    }
    reset();prepare(&ui,speech);ui.workspace.pending=TRUE;
    ui.workspace.overview_cached=ui.workspace.overview_ready=TRUE;
    mpwo_forget_cache(&ui.workspace);
    CHECK(ui.workspace.pending && !ui.workspace.overview_cached && !ui.workspace.overview_ready && !requests && !posts);
    mp_clear(&ui);
}
static void test_pending_naming_exit(Speech *speech){
    MapUi ui={0};BOOL returned=TRUE;
    for(unsigned kind=0;kind<3u;++kind){
        reset();prepare(&ui,speech);unsigned prior_snapshots=snapshots;
        ui.countries.open=ui.countries.naming=ui.countries.pending=TRUE;
        ui.workspace.area=MPW_TREE;ui.workspace.announced=TRUE;country_reads=1;
        /* Enter/arrow while waiting is consumed as read-only input. */
        event=NAV_ACTIVATE;CHECK(mp_step(&ui,NULL,speech,&returned) && !returned && !event && !requests && !posts);
        CHECK(ui.countries.naming && ui.countries.pending && gate && gate_mode==INPUT_MODE_MAP_TREE);
        event=kind==0u?NAV_AREA_NEXT:kind==1u?NAV_AREA_PREV:NAV_BACK;
        CHECK(mp_step(&ui,NULL,speech,&returned) && !returned && !event && !gate);
        CHECK(ui.countries.pending && ui.countries.naming && !ui.countries.cancelled_naming && !ui.countries.area_request && !ui.countries.exit_action);
        CHECK(ui.workspace.area==MPW_TREE && ui.workspace.announced && !requests && !posts && !country_results && !close_requests);
        CHECK(ui.countries.open && snapshots==prior_snapshots && country_reads==1u && wcsstr(last_speech,L"Lista krajów jest zajęta"));
        /* Later pending ticks retain the List. No exit is stored for replay. */
        for(unsigned wait=0;wait<2u;++wait){
            event=wait?NAV_AREA_PREV:NAV_ACTIVATE;
            CHECK(mp_step(&ui,NULL,speech,&returned) && !event && ui.countries.pending && ui.countries.naming);
            CHECK(ui.workspace.area==MPW_TREE && !ui.countries.exit_action && !requests && !posts && !close_requests && country_reads==1u && snapshots==prior_snapshots);
        }
        int result=ACT_MAP_READ;mp_result(&ui,&result,speech);
        CHECK(!result && !ui.countries.pending && !ui.countries.cancelled_naming && !ui.countries.failed && country_results==1u);
        CHECK(ui.workspace.area==MPW_TREE && ui.countries.open && !ui.countries.naming && !requests && !posts && country_reads==1u);
        CHECK(mp_step(&ui,NULL,speech,&returned) && ui.workspace.area==MPW_TREE && !requests && !posts && !close_requests && country_reads==1u);
        mp_clear(&ui);
    }
    reset();prepare(&ui,speech);ui.countries.open=ui.countries.naming=ui.countries.pending=TRUE;
    ui.workspace.area=MPW_TREE;foreground=FALSE;event=NAV_AREA_NEXT;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !event && !gate && ui.countries.pending);
    CHECK(!ui.countries.naming && ui.countries.cancelled_naming && ui.workspace.area==MPW_TREE && !requests && !posts);
    int result=ACT_MAP_READ;mp_result(&ui,&result,speech);foreground=TRUE;
    CHECK(!result && !ui.countries.pending && !ui.countries.failed && !ui.countries.naming && country_results==1u);
    CHECK(mp_step(&ui,NULL,speech,&returned) && !requests && !posts && !country_reads);mp_clear(&ui);
}
static void close_fixture_prepare(MapUi *ui,Speech *speech) {
    reset();list_open_state();prepare(ui,speech);workspace_list_keys=TRUE;
    ui->countries.open=ui->countries.announced=TRUE;ui->countries.source=&fixture_source;
    ui->countries.selection_result=13;ui->workspace.area=MPW_TREE;ui->workspace.announced=TRUE;
    ui->workspace.button_position=MPW_BUTTON_OBSERVER;
}
static void close_fixture_post(MapUi *ui,Speech *speech,int action) {
    BOOL returned=TRUE;last_input_tick=fixture_tick-123u;pause_generation=6;
    event=action;CHECK(mp_step(ui,NULL,speech,&returned) && !returned && !event);
    CHECK(ui->pending && ui->list_close_action && ui->list_exit_intent && !ui->awaiting);
    CHECK(ui->list_exit_action==action && ui->list_exit_generation==6 && !ui->countries.exit_action);
    CHECK(close_requests==1u && close_posts==1u && !requests && !posts && !area_handoffs);
    CHECK(close_request_tick==last_input_tick && close_request_generation==6 && ui->list_close_serial==close_job_serial);
    CHECK(!memcmp(&close_request_document,ui->document,sizeof(close_request_document)));
    CHECK(ui->deadline==last_input_tick+8000u && ui->countries.open && ui->workspace.area==MPW_TREE && ui->countries.selection_result==13);
}
static void close_fixture_dispatched(MapUi *ui,Speech *speech) {
    DWORD deadline=ui->deadline;BOOL intent=ui->list_exit_intent;fixture_tick+=177u;
    int result=ACT_MENU_DISPATCHED;mp_result(ui,&result,speech);
    CHECK(!result && !ui->pending && ui->awaiting && ui->list_close_action && ui->list_exit_intent==intent);
    CHECK(ui->deadline==deadline && ui->deadline!=fixture_tick+8000u && ui->countries.open && ui->workspace.area==MPW_TREE);
    CHECK(close_posts==1u && !area_handoffs && !close_confirmed_logs);
}
static void close_fixture_native_closed(void) {
    live.list_known=TRUE;live.list_visible=FALSE;live.vars.known=TRUE;live.vars.selected=FALSE;
    ++live.vars.generation;++live.vars.array;++live.vars.count;++live.layout.path_stamp;
    close_ack_ready=TRUE;
}
static void test_list_close_handoff(Speech *speech) {
    const int exits[3]={NAV_AREA_NEXT,NAV_AREA_PREV,NAV_BACK};MapUi ui={0};BOOL returned=TRUE;
    for(unsigned key=0;key<3u;++key) {
        close_fixture_prepare(&ui,speech);MpCountrySource *source=ui.countries.source;
        close_fixture_post(&ui,speech,exits[key]);DWORD deadline=ui.deadline;
        unsigned scans=snapshots;event=NAV_AREA_PREV;
        CHECK(mp_step(&ui,NULL,speech,&returned) && !event && ui.pending && !gate && snapshots==scans && close_posts==1u);
        close_fixture_dispatched(&ui,speech);fixture_tick+=250u;
        CHECK(mp_step(&ui,NULL,speech,&returned) && ui.awaiting && ui.deadline==deadline && ui.countries.open && !area_handoffs);
        close_fixture_native_closed();
        CHECK(mp_step(&ui,NULL,speech,&returned) && !returned && !ui.awaiting && !ui.pending && !ui.list_close_action && !ui.list_exit_intent);
        CHECK(!ui.countries.open && !ui.countries.exit_action && !ui.countries.selection_result &&
            ui.countries.source==&fresh_source && ui.countries.source!=source);
        CHECK(ui.workspace.area==(key==0u?MPW_TABS:MPW_BUTTONS) && !ui.workspace.announced);
        CHECK(key<2u || ui.workspace.button_position==MPW_BUTTON_LIST);
        CHECK(close_confirmed_logs==1u && area_handoffs==(key==2u?0u:1u) && close_posts==1u && close_requests==1u);
        CHECK(source_prepares==1u && source_commits==1u && close_ack_queries && close_identity_queries && !memcmp(ui.document,&live,sizeof(live)));
        unsigned handoffs=area_handoffs,confirmations=close_confirmed_logs;
        for(unsigned idle=0;idle<2u;++idle)CHECK(mp_step(&ui,NULL,speech,&returned) && !returned);
        CHECK(area_handoffs==handoffs && close_confirmed_logs==confirmations && close_posts==1u && !requests && !posts && !ui.countries.open);
        mp_clear(&ui);
    }
}
static void test_list_close_ack_refusals(Speech *speech) {
    MapUi ui={0};BOOL returned=TRUE;
    /* Each substituted service violates a different observable ACK contract.
     * No partial snapshot is published; a later good sample at expiry loses. */
    for(unsigned refusal=0;refusal<11u;++refusal) {
        close_fixture_prepare(&ui,speech);close_fixture_post(&ui,speech,NAV_AREA_NEXT);
        close_fixture_dispatched(&ui,speech);MapDocument before=*ui.document;
        close_fixture_native_closed();
        if(refusal==0u) {live.list_visible=TRUE;live.vars.selected=TRUE;}
        else if(refusal==1u)live.list_known=FALSE;
        else if(refusal==2u)live.vars.known=FALSE;
        else if(refusal==3u)read_only_popup=TRUE;
        else if(refusal==4u)++live.layout.proof.owner;
        else if(refusal==5u)++live.layout.list;
        else if(refusal==6u)++live.vars.record;
        else if(refusal==7u)++ui.list_close_serial;
        else if(refusal==8u)graph=FALSE;
        else if(refusal==9u)live.vars.selected=TRUE;
        else surface_list=FALSE;
        CHECK(mp_step(&ui,NULL,speech,&returned) && ui.awaiting && ui.list_exit_intent && ui.countries.open);
        CHECK(ui.workspace.area==MPW_TREE && !area_handoffs && !close_confirmed_logs && close_posts==1u && close_requests==1u);
        CHECK(!memcmp(ui.document,&before,sizeof(before)) && ui.countries.source==&fixture_source);
        /* Restore every service but keep the original exhausted deadline. */
        live=before;close_fixture_native_closed();graph=surface_list=source_prepare_ok=TRUE;read_only_popup=FALSE;
        fixture_source.identity=source_identity;ui.list_close_serial=close_job_serial;fixture_tick=ui.deadline;
        unsigned ack_reads=close_ack_queries;
        CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.awaiting && !ui.list_close_action && !ui.list_exit_intent);
        CHECK(close_ack_queries==ack_reads && ui.countries.open && ui.workspace.area==MPW_TREE && !area_handoffs && !close_confirmed_logs);
        CHECK(!memcmp(ui.document,&before,sizeof(before)) && wcsstr(last_speech,L"Nie potwierdzono zamknięcia listy"));
        CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.pending && !ui.awaiting && !area_handoffs && !close_confirmed_logs && close_posts==1u);
        mp_clear(&ui);
    }
}
static void test_list_close_cancellation(Speech *speech) {
    MapUi ui={0};BOOL returned=TRUE;
    for(unsigned dispatched_first=0;dispatched_first<2u;++dispatched_first)for(unsigned loss=0;loss<3u;++loss) {
        close_fixture_prepare(&ui,speech);close_fixture_post(&ui,speech,NAV_AREA_PREV);
        DWORD deadline=ui.deadline;
        if(dispatched_first)close_fixture_dispatched(&ui,speech);
        if(loss==0u) {
            foreground=FALSE;event=NAV_BACK;
            CHECK(mp_step(&ui,NULL,speech,&returned) && !event && !gate && !ui.list_exit_intent);
        } else if(loss==1u) {
            paused=TRUE;navigation_paused=1;mp_invalidate(&ui);gate_input(FALSE);
            CHECK(!ui.list_exit_intent && ui.countries.open);
        } else ++pause_generation;
        if(!dispatched_first)close_fixture_dispatched(&ui,speech);
        foreground=TRUE;paused=FALSE;navigation_paused=0;close_fixture_native_closed();
        CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.awaiting && !ui.pending && !ui.list_close_action && !ui.list_exit_intent);
        CHECK(ui.deadline==deadline && ui.countries.open && ui.workspace.area==MPW_TREE && !area_handoffs && !close_confirmed_logs && close_posts==1u);
        CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.awaiting && !ui.pending && !area_handoffs && close_posts==1u && !close_confirmed_logs);
        mp_clear(&ui);
    }
    const int failures[4]={ACT_EXPIRED,ACT_OCCLUDED,ACT_DISABLED,ACT_FAULT};
    for(unsigned failure=0;failure<4u;++failure) {
        close_fixture_prepare(&ui,speech);close_fixture_post(&ui,speech,NAV_BACK);
        int result=failures[failure];mp_result(&ui,&result,speech);
        CHECK(!result && !ui.pending && !ui.awaiting && !ui.list_close_action && !ui.list_exit_intent && ui.countries.open);
        CHECK(ui.workspace.area==MPW_TREE && !area_handoffs && !close_confirmed_logs && close_posts==1u);
        close_fixture_native_closed();CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.pending && !ui.awaiting);
        CHECK(!area_handoffs && !close_confirmed_logs && close_posts==1u && !ui.countries.exit_action);mp_clear(&ui);
    }
    /* Entry was fresh, but the staged full-source read consumed the deadline
     * or observed a new generation. Its TRUE cannot authorize late handoff;
     * the prior view remains owned and no provisional source is committed. */
    for(unsigned drift=1u;drift<=2u;++drift) {
        close_fixture_prepare(&ui,speech);close_fixture_post(&ui,speech,NAV_AREA_NEXT);
        close_fixture_dispatched(&ui,speech);close_fixture_native_closed();
        MapDocument before=*ui.document;MpCountryUi countries_before=ui.countries;
        source_prepare_after_read=drift;source_prepare_expiry_tick=ui.deadline;
        CHECK(mp_step(&ui,NULL,speech,&returned) && ui.awaiting && ui.countries.open && !area_handoffs && !close_confirmed_logs);
        CHECK(!source_prepare_after_read && source_prepares==1u && !source_commits &&
            !memcmp(ui.document,&before,sizeof(before)) && !memcmp(&ui.countries,&countries_before,sizeof(countries_before)));
        CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.awaiting && !ui.list_exit_intent && !ui.list_close_action);
        CHECK(ui.countries.open && ui.workspace.area==MPW_TREE && close_posts==1u && !area_handoffs && !close_confirmed_logs);
        mp_clear(&ui);
    }
}
static void test_list_close_request_and_already_closed(Speech *speech) {
    MapUi ui={0};BOOL returned=TRUE;
    for(unsigned refusal=0;refusal<7u;++refusal) {
        close_fixture_prepare(&ui,speech);
        ui.countries.exit_action=NAV_AREA_NEXT;ui.countries.exit_tick=fixture_tick;ui.countries.exit_generation=pause_generation;
        if(refusal==0u)fixture_tick+=300u;
        else if(refusal==1u)++pause_generation;
        else if(refusal==2u)navigation_paused=1;
        else if(refusal==3u)foreground=FALSE;
        else if(refusal==4u)current_ok=FALSE;
        else if(refusal==5u)close_request_generation_race=TRUE;
        else close_request_ok=FALSE;
        CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.pending && !ui.awaiting && !ui.list_close_action && !ui.countries.exit_action);
        CHECK(ui.countries.open && ui.workspace.area==MPW_TREE && !close_posts && !area_handoffs && !close_confirmed_logs);
        CHECK(close_requests==(refusal>=5u?1u:0u));
        foreground=current_ok=TRUE;navigation_paused=0;close_request_generation_race=FALSE;close_request_ok=TRUE;
        unsigned attempts=close_requests;
        CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.pending && !close_posts && close_requests==attempts);
        CHECK(!area_handoffs && !close_confirmed_logs && ui.workspace.area==MPW_TREE);
        mp_clear(&ui);
    }
    const int exits[3]={NAV_AREA_NEXT,NAV_AREA_PREV,NAV_BACK};
    for(unsigned key=0;key<3u;++key) {
        reset();prepare(&ui,speech);workspace_list_keys=TRUE;
        ui.countries.open=TRUE;ui.countries.source=&fixture_source;ui.countries.selection_result=13;
        ui.workspace.area=MPW_TREE;ui.workspace.announced=TRUE;event=exits[key];
        CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.pending && !ui.awaiting && !ui.countries.open && !ui.countries.selection_result);
        CHECK(!close_requests && !close_posts && !close_ack_queries && !close_confirmed_logs &&
            source_prepares==1u && source_commits==1u && closed_ready_queries>=2u && ui.countries.source==&fresh_source);
        CHECK(ui.workspace.area==(key==0u?MPW_TABS:MPW_BUTTONS) && area_handoffs==(key==2u?0u:1u));
        unsigned handoffs=area_handoffs;
        CHECK(mp_step(&ui,NULL,speech,&returned) && !close_requests && !close_posts && area_handoffs==handoffs);
        mp_clear(&ui);
    }
}
static void test_list_close_source_replacement(Speech *speech) {
    MapUi ui={0};BOOL returned=TRUE;
    /* A stale OPEN source no longer blocks departure from freshly CLOSED.
     * The source service produces a separate full value, or no value. Both
     * outcomes discard old List/filter/panel caches without another Toggle. */
    for(unsigned native=0;native<2u;++native)for(unsigned readable=0;readable<2u;++readable) {
        if(native) {
            close_fixture_prepare(&ui,speech);close_fixture_post(&ui,speech,NAV_AREA_NEXT);
            close_fixture_dispatched(&ui,speech);close_fixture_native_closed();
        } else {
            reset();prepare(&ui,speech);workspace_list_keys=TRUE;
            ui.countries.open=TRUE;ui.countries.source=&fixture_source;
            ui.workspace.area=MPW_TREE;ui.workspace.announced=TRUE;
        }
        MpCountryFilter old_filter={0};MpCountryPanelDocument old_panel={TRUE};
        fixture_source.identity=source_identity+77u;ui.countries.failed=TRUE;ui.countries.filter=&old_filter;
        ui.workspace.document=&old_panel;ui.workspace.overview_cached=ui.workspace.overview_ready=TRUE;
        source_prepare_ok=readable!=0u;
        if(!native) {last_input_tick=fixture_tick;event=NAV_AREA_NEXT;}
        CHECK(mp_step(&ui,NULL,speech,&returned) && !returned && !ui.pending && !ui.awaiting && !ui.countries.open);
        CHECK(ui.workspace.area==MPW_TABS && source_prepares==1u && source_commits==1u && area_handoffs==1u);
        CHECK(!ui.countries.filter && !ui.countries.failed && !ui.countries.selection_result &&
            !ui.workspace.overview_cached && !ui.workspace.overview_ready && !old_panel.loaded);
        CHECK(readable?ui.countries.source==&fresh_source:ui.countries.source==NULL);
        CHECK(close_posts==native && close_requests==native && !requests && !posts &&
            close_confirmed_logs==native && fixture_source.identity==source_identity+77u);
        unsigned prepared=source_prepares,committed=source_commits;
        CHECK(mp_step(&ui,NULL,speech,&returned) && source_prepares==prepared && source_commits==committed &&
            close_posts==native && area_handoffs==1u);
        mp_clear(&ui);
    }
    /* The conscious local AlreadyClosed key also retains its original lease
     * through a long full-source read; no result may commit after gen/TTL. */
    for(unsigned drift=1u;drift<=2u;++drift) {
        reset();prepare(&ui,speech);workspace_list_keys=TRUE;
        ui.countries.open=ui.countries.announced=TRUE;ui.countries.source=&fixture_source;
        ui.workspace.area=MPW_TREE;ui.workspace.announced=TRUE;
        MpCountryUi before=ui.countries;MapDocument document=*ui.document;
        source_prepare_after_read=drift;source_prepare_expiry_tick=fixture_tick+8000u;
        last_input_tick=fixture_tick;event=NAV_AREA_NEXT;
        CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.pending && !ui.awaiting && ui.countries.open &&
            ui.workspace.area==MPW_TREE && source_prepares==1u && !source_commits && !area_handoffs);
        CHECK(!source_prepare_after_read && !memcmp(&before,&ui.countries,sizeof(before)) &&
            !memcmp(&document,ui.document,sizeof(document)) && !close_posts && !close_requests);
        CHECK(mp_step(&ui,NULL,speech,&returned) && source_prepares==1u && !source_commits && !area_handoffs);
        mp_clear(&ui);
    }
}
/* Przed nowym snapshotem własny pending MCO umożliwia tylko odczytowy
 * handoff. Stary serial/result nie giną i nie uruchamiają żadnej gry. */
static void test_pending_overview_exit(Speech *speech) {
    MapUi ui={0};BOOL returned=TRUE;
    const int exits[3]={NAV_AREA_NEXT,NAV_AREA_PREV,NAV_BACK};
    for(unsigned kind=0;kind<3u;++kind) {
        reset();prepare(&ui,speech);unsigned scans=snapshots;
        ui.workspace.pending=ui.workspace.pending_overview=ui.workspace.overview_preparing=TRUE;
        ui.workspace.area=MPW_CONTENT;ui.workspace.serial=901u;ui.confirmation=TRUE;
        event=NAV_ACTIVATE;
        CHECK(mp_step(&ui,NULL,speech,&returned) && !returned && !event && gate && gate_mode==INPUT_MODE_MAP_CONTENT);
        CHECK(ui.workspace.pending && !ui.workspace.overview_cancelled && ui.workspace.overview_preparing && !requests && !posts);
        event=exits[kind];CHECK(mp_step(&ui,NULL,speech,&returned) && !returned && !event && !gate);
        unsigned expected=kind==0u?MPW_BUTTONS:kind==1u?MPW_TABS:MPW_TREE;
        CHECK(ui.workspace.area==expected && ui.workspace.pending && ui.workspace.pending_overview && ui.workspace.overview_cancelled);
        CHECK(!ui.workspace.overview_preparing && ui.workspace.serial==901u && !ui.confirmation && snapshots==scans);
        CHECK(!requests && !posts && !country_reads && !overview_results);
        event=NAV_ACTIVATE;
        CHECK(mp_step(&ui,NULL,speech,&returned) && ui.workspace.area==expected && ui.workspace.pending && ui.workspace.serial==901u);
        CHECK(!event && !requests && !posts && snapshots==scans && !tree_opens);
        int result=ACT_MAP_OVERVIEW_READ;mp_result(&ui,&result,speech);
        CHECK(!result && !ui.workspace.pending && !ui.workspace.pending_overview && !ui.workspace.overview_cancelled && overview_results==1u);
        CHECK(ui.workspace.area==expected && ui.workspace.serial==901u && !ui.workspace.overview_preparing && !ui.workspace.overview_cached);
        CHECK(mp_step(&ui,NULL,speech,&returned) && !returned && !requests && !posts && overview_results==1u);
        mp_clear(&ui);
    }
    for(unsigned loss=0;loss<2u;++loss) {
        reset();prepare(&ui,speech);unsigned scans=snapshots;
        ui.workspace.pending=ui.workspace.pending_overview=ui.workspace.overview_preparing=TRUE;
        ui.workspace.area=MPW_CONTENT;ui.workspace.serial=902u;event=NAV_AREA_NEXT;
        if(loss){paused=TRUE;mp_invalidate(&ui);gate_input(FALSE);}else foreground=FALSE;
        CHECK(mp_step(&ui,NULL,speech,&returned) && !returned && !event && !gate && snapshots==scans);
        CHECK(ui.workspace.pending && ui.workspace.pending_overview && ui.workspace.overview_cancelled && ui.workspace.serial==902u);
        CHECK(ui.workspace.area==MPW_CONTENT && !requests && !posts);
        int result=ACT_EXPIRED;mp_result(&ui,&result,speech);
        CHECK(!result && !ui.workspace.pending && !ui.workspace.pending_overview && !ui.workspace.overview_preparing && overview_results==1u);
        foreground=TRUE;paused=FALSE;
        CHECK(mp_step(&ui,NULL,speech,&returned) && !returned && !requests && !posts && !country_reads && !tree_opens);
        mp_clear(&ui);
    }
    /* Nie przekierowuje pending zwykłej akcji do własnego czytnika. */
    reset();prepare(&ui,speech);ui.workspace.pending=TRUE;event=NAV_AREA_NEXT;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !event && !gate && !overview_inputs && !overview_results && !requests && !posts);
    mp_clear(&ui);
}
static void test_filter_label_clear_ownership(Speech *speech) {
    MapUi ui={0};MpCountryFilter filter={.pending=TRUE};reset();prepare(&ui,speech);
    MapDocument *document=ui.document;ui.countries.filter=&filter;ui.countries.open=TRUE;
    mp_clear(&ui);
    CHECK(ui.document==document && ui.countries.filter==&filter && filter.pending);
    CHECK(!ui.sort.pending && !requests && !posts);
    int result=ACT_MAP_READ;mp_result(&ui,&result,speech);
    CHECK(!result && !filter.pending && ui.document==document && !ui.sort.pending);
    mp_clear(&ui);CHECK(!ui.document && !ui.countries.filter && !requests && !posts);
}
static void test_read_popup_local_list_only(Speech *speech) {
    MapUi ui={0};BOOL returned=FALSE;
    reset();live.list_visible=TRUE;live.vars.selected=TRUE;prepare(&ui,speech);choose(&ui,speech,MP_LIST);
    read_only_popup=TRUE;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !returned && ui.countries.open && tree_opens==1u);
    CHECK(!requests && !posts && !ui.pending && !ui.confirmation);mp_clear(&ui);
    reset();prepare(&ui,speech);choose(&ui,speech,MP_BACK);read_only_popup=TRUE;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !requests && !posts && !ui.pending && !ui.confirmation);
    CHECK(!gate);mp_clear(&ui);
}
static void test_read_notice_stability(Speech *speech) {
    MapUi ui={0};BOOL returned=FALSE;reset();prepare(&ui,speech);
    choose(&ui,speech,MP_BACK);event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.confirmation && !posts);
    MapDocument before=*ui.document;surface_back=FALSE;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && !event && !ui.confirmation && !ui.pending);
    CHECK(!map_read_notices && !memcmp(&before,ui.document,sizeof(before)) && !posts);
    DWORD first=ui.read_notice.failed_tick;
    fixture_tick+=MP_READ_NOTICE_MS-1u;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && !event && !map_read_notices && !posts);
    ++fixture_tick;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && map_read_notices==1u && ui.read_notice.said);
    fixture_tick+=1000u;
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.read_notice.failed_tick==first && map_read_notices==1u && !posts);
    /* One fresh proof permits only the existing navigation path; it does
     * not rearm an already spoken warning or replay the discarded Enter. */
    surface_back=TRUE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.read_notice.said && ui.read_notice.recovering && !posts);
    fixture_tick+=200u;surface_back=FALSE;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && !event && !ui.read_notice.recovering && map_read_notices==1u);
    fixture_tick+=MP_READ_NOTICE_MS;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && map_read_notices==1u && !posts);
    /* Visibility changes of this owner retain the speech episode. */
    surface_back=TRUE;live.list_known=FALSE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.read_notice.said);
    fixture_tick+=MP_READ_RECOVERY_MS-1u;
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.read_notice.said);
    ++fixture_tick;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.read_notice.said && !ui.read_notice.failed);
    surface_back=FALSE;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && !event && map_read_notices==1u);
    fixture_tick+=MP_READ_NOTICE_MS;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && map_read_notices==2u && !posts);
    /* Graph and control failures share one warning; no source is published. */
    graph=FALSE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && map_read_notices==2u && !posts);
    foreground=FALSE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.read_notice.said && !ui.read_notice.failed && !ui.read_notice.recovering);
    foreground=TRUE;graph=TRUE;surface_back=TRUE;++live.layout.proof.owner;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.read_notice.said && !posts);mp_clear(&ui);
    /* A series of short failed reads never produces the failure notice. */
    reset();prepare(&ui,speech);
    for(unsigned i=0;i<4u;++i) {
        surface_back=FALSE;
        CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && !map_read_notices);
        fixture_tick+=MP_READ_NOTICE_MS-1u;surface_back=TRUE;
        CHECK(mp_step(&ui,NULL,speech,&returned) && !map_read_notices && !ui.read_notice.failed && !posts);
    }
    surface_back=FALSE;fixture_tick=MAXDWORD-200u;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && !map_read_notices);
    fixture_tick+=MP_READ_NOTICE_MS;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && map_read_notices==1u && !posts);
    navigation_paused=1;fixture_tick+=MP_READ_NOTICE_MS;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.read_notice.said && !ui.read_notice.failed && map_read_notices==1u);
    navigation_paused=0;mp_clear(&ui);
}
static void test_read_diagnostic_episodes(Speech *speech) {
    MapUi ui={0};BOOL returned=FALSE;reset();surface_back=FALSE;event=NAV_ACTIVATE;
    /* A structural first snapshot is not committed when its surface fails. */
    CHECK(mp_step(&ui,NULL,speech,&returned) && !returned && !gate && !event &&
        ui.document && !ui.document->loaded && !requests && !posts && !messages);
    CHECK(read_diagnostic_count==1u && !read_diagnostic_parse_failures);
    MapReadDiagnostic *d=&read_diagnostic[0];
    CHECK(d->event==MP_READ_DIAG_FAILURE && !d->committed && d->snapshot &&
        d->stage==MP_SURFACE_BINDING && d->vars_known && !d->vars_selected &&
        d->list_known && !d->list_visible && !d->same_owner && !d->age && !d->said);
    fixture_tick+=430u;CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && !map_read_notices && read_diagnostic_count==1u);
    surface_back=TRUE;CHECK(mp_step(&ui,NULL,speech,&returned) && ui.document->loaded && ui.announced && !posts);
    CHECK(read_diagnostic_count==2u && read_diagnostic[1].event==MP_READ_DIAG_RECOVERED &&
        !read_diagnostic[1].committed && read_diagnostic[1].snapshot && !read_diagnostic[1].stage &&
        !read_diagnostic[1].same_owner && read_diagnostic[1].age==430u && !read_diagnostic[1].said);
    CHECK(mp_step(&ui,NULL,speech,&returned) && gate && !requests && !posts);
    unsigned scans=snapshots,proofs=surface_calls,prior_messages=messages;
    /* A later short failure still blocks input immediately, but no speech. */
    surface_back=FALSE;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !event && !gate && !requests && !posts);
    CHECK(snapshots==scans+1u && surface_calls==proofs+1u && messages==prior_messages);
    CHECK(read_diagnostic_count==3u && read_diagnostic[2].event==MP_READ_DIAG_FAILURE &&
        read_diagnostic[2].committed && read_diagnostic[2].same_owner);
    fixture_tick+=430u;surface_back=TRUE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !map_read_notices && read_diagnostic_count==4u);
    CHECK(read_diagnostic[3].event==MP_READ_DIAG_RECOVERED && read_diagnostic[3].committed &&
        read_diagnostic[3].same_owner && read_diagnostic[3].age==430u && !read_diagnostic[3].said);
    /* At the unchanged 500ms boundary the existing warning speaks once. */
    surface_back=FALSE;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !event && !gate && read_diagnostic_count==5u);
    fixture_tick+=499u;CHECK(mp_step(&ui,NULL,speech,&returned) && !map_read_notices && read_diagnostic_count==5u);
    ++fixture_tick;CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && map_read_notices==1u && read_diagnostic_count==6u);
    CHECK(read_diagnostic[5].event==MP_READ_DIAG_WARNING && read_diagnostic[5].committed &&
        read_diagnostic[5].same_owner && read_diagnostic[5].age==500u && read_diagnostic[5].said);
    surface_back=TRUE;CHECK(mp_step(&ui,NULL,speech,&returned) && read_diagnostic_count==7u);
    CHECK(read_diagnostic[6].event==MP_READ_DIAG_RECOVERED && read_diagnostic[6].committed &&
        !read_diagnostic[6].stage && read_diagnostic[6].age==500u && read_diagnostic[6].said);
    fixture_tick+=MP_READ_RECOVERY_MS;CHECK(mp_step(&ui,NULL,speech,&returned) && gate && !ui.read_notice.said &&
        read_diagnostic_count==7u && !requests && !posts && !read_diagnostic_parse_failures);
    /* Logging cannot inherit an old TLS surface stage when no surface ran. */
    graph=FALSE;mp_surface_failure_stage=MP_SURFACE_BINDING;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && !event && read_diagnostic_count==8u);
    CHECK(!read_diagnostic[7].snapshot && !read_diagnostic[7].stage && !read_diagnostic[7].same_owner &&
        !read_diagnostic[7].vars_known && !read_diagnostic[7].list_known);
    graph=TRUE;CHECK(mp_step(&ui,NULL,speech,&returned) && read_diagnostic_count==9u);
    for(unsigned i=0u;i<20u;++i) {
        surface_back=FALSE;CHECK(mp_step(&ui,NULL,speech,&returned) && !gate);
        surface_back=TRUE;CHECK(mp_step(&ui,NULL,speech,&returned));
    }
    CHECK(read_diagnostic_count==MP_READ_DIAGNOSTIC_LIMIT &&
        mp_read_diagnostic_lines==MP_READ_DIAGNOSTIC_LIMIT && !read_diagnostic_parse_failures &&
        map_read_notices==1u && !requests && !posts);
    CHECK(mp_step(&ui,NULL,speech,&returned) && gate);mp_clear(&ui);
    reset();graph=FALSE;
    CHECK(!mp_step(&ui,NULL,speech,&returned) && !ui.document && !read_diagnostic_count && !messages && !requests);
}
static void test_popup_diagnostic_provenance(Speech *speech) {
    MapUi ui={0};BOOL returned=FALSE;reset();surface_back=FALSE;fixture_surface_popup_failure=TRUE;
    mp_surface_popup_failure=(MpPopupDiagnostic){.sample=2u,.clause=MP_POPUP_DIAG_NODE_FLAGS,
        .node=MP_POPUP_NODE_SPECIAL,.known=MP_POPUP_KNOWN_SPECIAL_FLAGS,.special_flags=0x4128u};
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && !requests && !posts);
    CHECK(popup_diagnostic_count==1u && popup_diagnostic[0].sample==2u &&
        popup_diagnostic[0].clause==MP_POPUP_DIAG_NODE_FLAGS &&
        popup_diagnostic[0].node==MP_POPUP_NODE_SPECIAL && popup_diagnostic[0].special_flags==0x4128u);
    fixture_tick+=500u;CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && map_read_notices==1u);
    CHECK(popup_diagnostic_count==2u && !read_diagnostic_parse_failures && !requests && !posts);
    CHECK(mp_step(&ui,NULL,speech,&returned) && popup_diagnostic_count==2u && map_read_notices==1u);
    surface_back=TRUE;CHECK(mp_step(&ui,NULL,speech,&returned) && popup_diagnostic_count==2u);
    /* No surface ran: a retained TLS diagnostic cannot become new evidence. */
    graph=FALSE;CHECK(mp_step(&ui,NULL,speech,&returned) && popup_diagnostic_count==2u && !gate);
    mp_clear(&ui);
    reset();surface_back=FALSE;
    mp_surface_popup_failure.clause=MP_POPUP_DIAG_NODE_FLAGS;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && !popup_diagnostic_count && !requests);
    mp_clear(&ui);
}
static void test_read_notice_initial_and_recovery(Speech *speech) {
    MapUi ui={0};BOOL returned=FALSE;reset();surface_back=FALSE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && !ui.document->loaded);
    fixture_tick+=MP_READ_NOTICE_MS;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && !event && !requests && !posts &&
        map_initial_notices==1u && map_read_notices==1u);
    CHECK(wcsstr(last_speech,L"Oczekuję na potwierdzenie kontrolek wyboru państwa")!=NULL &&
        !wcsstr(last_speech,L"ładowanie") && !wcsstr(last_speech,L"wstrzymana"));
    surface_back=TRUE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.document->loaded && ui.read_notice.said);
    fixture_tick+=886u;
    CHECK(mp_step(&ui,NULL,speech,&returned) && gate && ui.read_notice.said);
    surface_back=FALSE;event=NAV_ACTIVATE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && !event);
    fixture_tick+=1860u;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && map_read_notices==1u && !posts);
    surface_back=TRUE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.read_notice.said);
    fixture_tick+=MP_READ_RECOVERY_MS-1u;
    CHECK(mp_step(&ui,NULL,speech,&returned) && ui.read_notice.said);
    ++fixture_tick;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !ui.read_notice.said && gate);
    surface_back=FALSE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate);
    fixture_tick+=MP_READ_NOTICE_MS;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && map_read_notices==2u && map_initial_notices==1u);
    CHECK(wcsstr(last_speech,L"Nie potwierdzono bieżących kontrolek mapy")!=NULL);
    /* Pending work supplies no surface proof: its wall time alone must
     * not end the spoken episode. The first fresh proof starts recovery. */
    surface_back=TRUE;CHECK(mp_step(&ui,NULL,speech,&returned) && ui.read_notice.said);
    ui.pending=TRUE;fixture_tick+=MP_READ_RECOVERY_MS;
    CHECK(mp_step(&ui,NULL,speech,&returned) && !gate && ui.read_notice.said);
    ui.pending=FALSE;
    CHECK(mp_step(&ui,NULL,speech,&returned) && gate && ui.read_notice.said);
    fixture_tick+=MP_READ_RECOVERY_MS;
    CHECK(mp_step(&ui,NULL,speech,&returned) && gate && !ui.read_notice.said && !posts);
    mp_clear(&ui);
}
int main(void) {
    Speech speech={0};
    test_read_notice_initial_and_recovery(&speech);
    test_popup_diagnostic_provenance(&speech);
    test_basic_and_return(&speech);test_confirmation_invalidation(&speech);test_pending_focus_lifecycle(&speech);
    test_modal_and_timeout(&speech);test_refusals_and_unreadable(&speech);
    test_list_two_phases(&speech);test_list_wait_limits(&speech);test_list_owner_and_focus(&speech);
    test_overview_owner_cache(&speech);test_pending_naming_exit(&speech);test_pending_overview_exit(&speech);
    test_list_close_handoff(&speech);test_list_close_ack_refusals(&speech);test_list_close_cancellation(&speech);
    test_list_close_request_and_already_closed(&speech);test_list_close_source_replacement(&speech);
    test_filter_label_clear_ownership(&speech);
    test_read_popup_local_list_only(&speech);
    test_read_notice_stability(&speech);
    test_read_diagnostic_episodes(&speech);
    printf("MAP_CONTROLLER_SELFTEST checks=%u PASS; no EU5/native calls/keyboard hooks/input capture/NVDA\n",checks);return 0;
}

/* Actual map_start_activation.inc with bounded owned-memory and readonly
 * dependency substitutes. No EU5, callback dispatch, campaign, input or NVDA.
 * The complete button binder/actor have their own fixtures: eligibility here
 * never dispatches a callback and preparation change is only an observation. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define MP_LIST 1u
#define MP_BACK 2u
#define MPP_TEXT_CAPACITY 4096u
typedef struct NgSessionIdentity {
    uintptr_t app,app_vtable,app_method80,app_method140,stage,stage_vtable;
    uintptr_t idler,idler_vtable,logic,logic_vtable,gfx,gfx_vtable;
    uintptr_t handler_raw,handler_raw_vtable,handler,handler_vtable,handler_secondary;
    uint32_t phase;
} NgSessionIdentity;
typedef struct NgLobbyProof {
    NgSessionIdentity session;
    uintptr_t model,model_vtable,model_secondary,handler_backlink;
    uintptr_t owner,layer,root,context;
} NgLobbyProof;
typedef struct MapDocument {
    struct {NgLobbyProof proof;uintptr_t back,tab,list;} layout;
    struct {uintptr_t model;uint32_t type;} vars;
    BOOL loaded;
} MapDocument;
typedef struct MpCountrySource {uintptr_t identity;uint32_t count,fullref;BOOL loaded;} MpCountrySource;
typedef struct MpCountryPanelLayout {
    uintptr_t country,provider;uint32_t fullref,native_page;
    unsigned source_index,selected_tab;BOOL visible[5],loaded;
} MpCountryPanelLayout;
typedef struct MpStartBinding {
    uintptr_t button,caption,action_record,callback[5];
    uint32_t callback_count;unsigned active_slot,generation;
} MpStartBinding;
typedef struct MpCountrySelection {uintptr_t provider;uint32_t fullref;} MpCountrySelection;
typedef struct Found {uintptr_t root;unsigned dialogs;} Found;
typedef struct ActivationRequest {
    Found found;struct {uintptr_t ok_button;} tester;
    BOOL menu_action,map_action,map_start_action,confirmed;
    BOOL map_panel_action,map_read_action,map_select_action;
    ULONG_PTR map_read_serial;unsigned map_kind,entry_id;
    uintptr_t map_owner,map_model,map_handler,map_layer,map_root,map_context;
    uintptr_t map_back,map_tab,map_list,map_game_lobby;
    WCHAR label[64];LONG generation;HWND window;DWORD thread;
} ActivationRequest;
static const uintptr_t fixture_base=0x140000000ULL;
static unsigned char game_lobby[0x9AB],lobby_view[0xD4],handler[0x18],context_memory[0xE8];
static unsigned char button_token,caption_token,tooltip_token;
static MapDocument game_document;
static MpCountrySource game_source;
static MpCountryPanelLayout game_layout;
static MpStartBinding game_binding;
static NgSessionIdentity game_session;
static ActivationRequest posted;
static WCHAR public_caption[MPP_TEXT_CAPACITY];
static uint32_t multiplayer;
static DWORD last_input_tick,ticks;
static LONG generation;
static BOOL pending,focused,paused,disabled,modifiers,surface,layout_ok,binding_ok;
static BOOL snapshot_ok,text_ok,text_empty,parser_ok,roots_ok,dialogs_empty,discover_ok,post_ok,tooltip_ok;
static unsigned checks,posts,binding_samples,binding_stable_checks,text_reads,layout_reads;
static unsigned session_reads,native_ready_checks,window_checks,callback_dispatches;
static unsigned binding_flip_call,session_fail_call,session_flip_call;
static uintptr_t denied_address,poison_address,poison_value;
static SIZE_T denied_size,poison_size;
static unsigned poison_call,poison_reads;
static void putp(void *p,uintptr_t value) {memcpy(p,&value,8);}
static void put32(void *p,uint32_t value) {memcpy(p,&value,4);}
static HMODULE fixture_module(const WCHAR *unused) {(void)unused;return(HMODULE)fixture_base;}
#define GetModuleHandleW fixture_module
static BOOL range_copy(uintptr_t at,void *out,SIZE_T size,void *buffer,SIZE_T bytes) {
    uintptr_t start=(uintptr_t)buffer;
    if(at<start || size>bytes || at-start>bytes-size)return FALSE;
    memcpy(out,(void*)at,size);return TRUE;
}
static BOOL read_exact(uintptr_t at,void *out,SIZE_T size) {
    BOOL result=FALSE;
    if(!out || (at==denied_address && (!denied_size || size==denied_size)))return FALSE;
    if(at==fixture_base+0x8393A80u && size==4u) {memcpy(out,&multiplayer,4);result=TRUE;}
    else result=range_copy(at,out,size,game_lobby,sizeof(game_lobby)) ||
        range_copy(at,out,size,lobby_view,sizeof(lobby_view)) ||
        range_copy(at,out,size,handler,sizeof(handler)) ||
        range_copy(at,out,size,context_memory,sizeof(context_memory));
    /* Mutate owned memory after the specified first read: the production
     * repeated sample must notice a different current model/owner/reference. */
    if(result && at==poison_address && size==poison_size && ++poison_reads==poison_call)
        memcpy((void*)at,&poison_value,size);
    return result;
}
static BOOL ng_session_typed(uintptr_t object,unsigned rva,uintptr_t *vt) {
    uintptr_t actual=0;
    if(!vt || !read_exact(object,&actual,8) || actual!=fixture_base+rva)return FALSE;
    *vt=actual;return TRUE;
}
static BOOL ng_session_identity(NgSessionIdentity *out) {
    ++session_reads;
    if(!out || session_reads==session_fail_call)return FALSE;
    *out=game_session;if(session_reads==session_flip_call)++out->idler;return TRUE;
}
static BOOL mpcs_selection_read(uintptr_t model,MpCountrySelection *out) {
    MpCountrySelection first={0},after={0};
    if(!out || !read_exact(model+0x68u,&first.provider,8) || !read_exact(model+0x70u,&first.fullref,4) ||
       !read_exact(model+0x68u,&after.provider,8) || !read_exact(model+0x70u,&after.fullref,4) ||
       memcmp(&first,&after,sizeof(first)))return FALSE;
    *out=first;return TRUE;
}
static BOOL mpp_panel_layout(const MapDocument *doc,const MpCountrySource *source,MpCountryPanelLayout *out) {
    ++layout_reads;
    if(!layout_ok || !doc || !source || !out || memcmp(doc,&game_document,sizeof(*doc)) ||
       memcmp(source,&game_source,sizeof(*source)))return FALSE;
    *out=game_layout;return TRUE;
}
static BOOL mps_button_binding_sample(const MapDocument *doc,MpStartBinding *out) {
    ++binding_samples;
    if(!binding_ok || !doc || !out || memcmp(doc,&game_document,sizeof(*doc)))return FALSE;
    *out=game_binding;if(binding_samples==binding_flip_call)++out->generation;return TRUE;
}
static BOOL mps_binding_matches(const MpStartBinding *first,const MpStartBinding *after) {
    return first && after && first->button && first->caption && first->callback_count==5u &&
        (first->active_slot==8u || first->active_slot==9u) && !memcmp(first,after,sizeof(*first));
}
static BOOL mps_button_binding(const MapDocument *doc) {
    MpStartBinding first={0},after={0};++binding_stable_checks;
    return mps_button_binding_sample(doc,&first) && mps_button_binding_sample(doc,&after) &&
        mps_binding_matches(&first,&after);
}
static BOOL mpp_text_read(uintptr_t text,WCHAR *out,BOOL *empty) {
    ++text_reads;
    if(!text_ok || !out || !empty || text!=(uintptr_t)&caption_token)return FALSE;
    wcscpy(out,public_caption);*empty=text_empty || !public_caption[0];return TRUE;
}
static BOOL mpp_plain_public_text(WCHAR *text,unsigned capacity) {
    return parser_ok && text && capacity && text[0];
}
static BOOL mp_snapshot(MapDocument *out) {
    if(!snapshot_ok || !out)return FALSE;*out=game_document;return TRUE;
}
static BOOL mp_surface_ready(const MapDocument *doc,unsigned kind) {
    return surface && kind==MP_BACK && doc && !memcmp(doc,&game_document,sizeof(*doc));
}
static BOOL mp_request_matches(const ActivationRequest *r,const MapDocument *doc) {
    const NgLobbyProof *p=&doc->layout.proof;
    return r->map_kind==MP_LIST && r->entry_id==114u && r->map_owner==p->owner &&
        r->map_model==p->model && r->map_handler==p->session.handler && r->map_layer==p->layer &&
        r->map_root==p->root && r->map_context==p->context && r->map_back==doc->layout.back &&
        r->map_tab==doc->layout.tab && r->map_list==doc->layout.list && r->map_game_lobby==doc->vars.model;
}
static BOOL mp_country_name_thread_ready(LONG expected) {
    ++native_ready_checks;return focused && !paused && !disabled && expected==generation;
}
static BOOL activation_window_ready(HWND window,DWORD thread) {
    ++window_checks;return focused && window==(HWND)1 && thread==GetCurrentThreadId();
}
static BOOL activation_modifiers(void) {return modifiers;}
static BOOL ok_activation_pending(void) {return pending;}
static BOOL discover_gui_dialogs_from_roots(Found *out) {
    if(!discover_ok || !out)return FALSE;out->root=game_document.layout.proof.root;out->dialogs=0u;return TRUE;
}
static BOOL gui_roots_match_found(const Found *found) {
    return roots_ok && found && found->root==game_document.layout.proof.root;
}
static BOOL tool_dialogs_empty(const Found *found) {return dialogs_empty && found && !found->dialogs;}
static BOOL object_name_is(uintptr_t object,const char *name) {
    return tooltip_ok && object==(uintptr_t)&tooltip_token && !strcmp(name,"_tooltip_root_");
}
static BOOL post_activation(HMODULE self,const ActivationRequest *request,DWORD tick) {
    (void)self;
    if(!post_ok || !focused || paused || disabled || modifiers || ticks-tick>=300u)return FALSE;
    posted=*request;posted.generation=generation;posted.window=(HWND)1;posted.thread=GetCurrentThreadId();
    pending=TRUE;++posts;return TRUE;
}
#include "map_start_activation.inc"
#define CHECK(c) do {++checks;if(!(c)){fprintf(stderr,"FAIL line=%u %s\n",__LINE__,#c);exit(1);}}while(0)
static void reset(void) {
    ZeroMemory(game_lobby,sizeof(game_lobby));ZeroMemory(lobby_view,sizeof(lobby_view));
    ZeroMemory(handler,sizeof(handler));ZeroMemory(context_memory,sizeof(context_memory));
    ZeroMemory(&game_document,sizeof(game_document));ZeroMemory(&game_source,sizeof(game_source));
    ZeroMemory(&game_layout,sizeof(game_layout));ZeroMemory(&game_binding,sizeof(game_binding));
    ZeroMemory(&game_session,sizeof(game_session));ZeroMemory(&posted,sizeof(posted));ZeroMemory(&mps_job,sizeof(mps_job));
    game_session.app=11u;game_session.stage=12u;game_session.idler=13u;
    game_session.logic=14u;game_session.gfx=15u;game_session.handler_raw=(uintptr_t)handler;
    game_session.handler=(uintptr_t)handler;game_session.phase=5u;
    game_document.layout.proof.session=game_session;
    game_document.layout.proof.model=(uintptr_t)lobby_view;
    game_document.layout.proof.model_vtable=fixture_base+0x647BAA0u;
    game_document.layout.proof.model_secondary=fixture_base+0x647C570u;
    game_document.layout.proof.handler_backlink=(uintptr_t)handler;
    game_document.layout.proof.owner=0x770u;game_document.layout.proof.layer=0x880u;
    game_document.layout.proof.root=0x990u;game_document.layout.proof.context=(uintptr_t)context_memory;
    game_document.layout.back=0x111u;game_document.layout.tab=0x222u;game_document.layout.list=0x333u;
    game_document.vars.model=(uintptr_t)game_lobby;game_document.vars.type=375u;game_document.loaded=TRUE;
    game_source.identity=0x444u;game_source.count=100u;game_source.fullref=0x050000CBu;game_source.loaded=TRUE;
    game_layout.country=0x203u;game_layout.provider=0x555u;game_layout.fullref=game_source.fullref;
    game_layout.source_index=9u;game_layout.visible[0]=TRUE;game_layout.loaded=TRUE;
    game_binding.button=(uintptr_t)&button_token;game_binding.caption=(uintptr_t)&caption_token;
    game_binding.action_record=0x666u;game_binding.callback_count=5u;game_binding.active_slot=8u;game_binding.generation=1u;
    for(unsigned i=0;i<5u;++i)game_binding.callback[i]=0x1000u+i;
    putp(game_lobby+0x18u,(uintptr_t)lobby_view);putp(handler+0x10u,(uintptr_t)lobby_view);
    putp(lobby_view,game_document.layout.proof.model_vtable);
    putp(lobby_view+0x10u,game_document.layout.proof.model_secondary);
    putp(lobby_view+0x28u,game_document.layout.proof.owner);putp(lobby_view+0x60u,(uintptr_t)handler);
    putp(lobby_view+0x78u,game_layout.provider);put32(lobby_view+0x80u,game_layout.fullref);
    putp(context_memory+0xE0u,(uintptr_t)&tooltip_token);wcscpy(public_caption,L"Graj");
    multiplayer=0u;ticks=last_input_tick=10000u;generation=7;
    pending=paused=disabled=modifiers=FALSE;
    focused=surface=layout_ok=binding_ok=snapshot_ok=text_ok=parser_ok=roots_ok=dialogs_empty=discover_ok=post_ok=tooltip_ok=TRUE;
    text_empty=FALSE;posts=binding_samples=binding_stable_checks=text_reads=layout_reads=0u;
    session_reads=native_ready_checks=window_checks=callback_dispatches=0u;
    binding_flip_call=session_fail_call=session_flip_call=0u;
    denied_address=poison_address=poison_value=0;denied_size=poison_size=0;poison_call=poison_reads=0u;
}
static ULONG_PTR request(void) {
    ULONG_PTR serial=0;
    CHECK(request_mps_action(NULL,&game_document,&game_source,&game_layout,&game_binding,L"Graj",TRUE,&serial));
    CHECK(serial && serial==mps_job.serial && posts==1u && pending && !callback_dispatches);
    return serial;
}
static BOOL state(const ActivationRequest *request) {
    uintptr_t button=0,context=0,root=0,special=0;
    BOOL result=mps_menu_state(request,&button,&context,&root,&special);
    if(result)CHECK(button==game_binding.button && context==game_document.layout.proof.context &&
                    root==game_document.layout.proof.root && special==(uintptr_t)&tooltip_token);
    CHECK(!callback_dispatches);return result;
}
static void single_player_and_caption(void) {
    reset();WCHAR caption[256]={0};CHECK(mps_single_player(&game_document));
    CHECK(mps_start_caption(&game_document,caption,256u) && !wcscmp(caption,L"Graj"));
    CHECK(binding_samples==2u && text_reads==1u && !layout_reads && !posts && !callback_dispatches);
    for(unsigned bad=0;bad<8u;++bad) {
        reset();
        if(bad==0)game_document.loaded=FALSE;if(bad==1)game_document.vars.type=1297u;
        if(bad==2)multiplayer=1u;if(bad==3)game_lobby[0x9AAu]=1u;
        if(bad==4)putp(game_lobby+0x18u,0);
        if(bad==5)denied_address=fixture_base+0x8393A80u;
        if(bad==6)denied_address=(uintptr_t)game_lobby+0x9AAu;
        if(bad==7)denied_address=(uintptr_t)game_lobby+0x18u;
        CHECK(!mps_single_player(&game_document));CHECK(!mps_start_caption(&game_document,caption,256u));
        CHECK(!caption[0] && !posts && !callback_dispatches);
    }
    reset();CHECK(!mps_single_player(NULL));CHECK(!mps_start_caption(&game_document,NULL,256u));
    CHECK(!mps_start_caption(&game_document,caption,1u));
    for(unsigned bad=0;bad<7u;++bad) {
        reset();
        if(bad==0)text_ok=FALSE;if(bad==1)text_empty=TRUE;if(bad==2)parser_ok=FALSE;
        if(bad==3)binding_ok=FALSE;if(bad==4)binding_flip_call=2u;
        if(bad==5)game_binding.caption=0;if(bad==6)public_caption[0]=0;
        wcscpy(caption,L"stale");CHECK(!mps_start_caption(&game_document,caption,256u) && !caption[0]);
        CHECK(!posts && !callback_dispatches);
    }
    reset();CHECK(!mps_start_caption(&game_document,caption,4u) && !caption[0]);
}
static void immutable_request(void) {
    reset();MapDocument caller_doc=game_document;MpCountrySource caller_source=game_source;
    MpCountryPanelLayout caller_layout=game_layout;MpStartBinding caller_binding=game_binding;
    WCHAR caller_caption[256]=L"Graj";ULONG_PTR serial=0;
    CHECK(request_mps_action(NULL,&caller_doc,&caller_source,&caller_layout,&caller_binding,caller_caption,TRUE,&serial));
    CHECK(serial && binding_stable_checks==1u && binding_samples==5u && text_reads==1u && !callback_dispatches);
    MpStartJob saved=mps_job;
    CHECK(!memcmp(&saved.document,&caller_doc,sizeof(caller_doc)) && !memcmp(&saved.source,&caller_source,sizeof(caller_source)));
    CHECK(!memcmp(&saved.layout,&caller_layout,sizeof(caller_layout)) && !memcmp(&saved.binding,&caller_binding,sizeof(caller_binding)));
    ZeroMemory(&caller_doc,sizeof(caller_doc));ZeroMemory(&caller_source,sizeof(caller_source));
    ZeroMemory(&caller_layout,sizeof(caller_layout));ZeroMemory(&caller_binding,sizeof(caller_binding));wcscpy(caller_caption,L"Obserwuj");
    CHECK(!memcmp(&mps_job,&saved,sizeof(saved)) && !wcscmp(mps_job.caption,L"Graj"));CHECK(state(&posted));
    ULONG_PTR untouched=999u;
    CHECK(!request_mps_action(NULL,&game_document,&game_source,&game_layout,&game_binding,L"Graj",TRUE,&untouched));
    CHECK(untouched==999u && posts==1u && !memcmp(&mps_job,&saved,sizeof(saved)));
    pending=FALSE;CHECK(request_mps_action(NULL,&game_document,&game_source,&game_layout,&game_binding,L"Graj",TRUE,&untouched));
    CHECK(untouched!=serial && posts==2u && !callback_dispatches);
    reset();mps_serial=UINTPTR_MAX;CHECK(request()==1u); /* zero transport serial is skipped */
}
static void request_rejections(void) {
    for(unsigned bad=0;bad<24u;++bad) {
        reset();MpCountryPanelLayout expected_layout=game_layout;MpStartBinding expected_binding=game_binding;
        const WCHAR *expected_caption=L"Graj";BOOL confirmed=TRUE;ULONG_PTR serial=123u;
        if(bad==0)confirmed=FALSE;if(bad==1)surface=FALSE;if(bad==2)layout_ok=FALSE;
        if(bad==3)++expected_layout.country;if(bad==4)++expected_layout.provider;if(bad==5)expected_layout.fullref^=0x01000000u;
        if(bad==6)++expected_binding.button;if(bad==7)++expected_binding.callback[4];
        if(bad==8)binding_ok=FALSE;if(bad==9)binding_flip_call=3u; /* request's double binder */
        if(bad==10)binding_flip_call=5u; /* caption's double binding */
        if(bad==11)wcscpy(public_caption,L"Obserwuj");if(bad==12)expected_caption=L"Obserwuj";
        if(bad==13)text_ok=FALSE;if(bad==14)parser_ok=FALSE;if(bad==15)lobby_view[0xD3u]=2u;
        if(bad==16)denied_address=(uintptr_t)lobby_view+0xD3u;
        if(bad==17)discover_ok=FALSE;if(bad==18)roots_ok=FALSE;if(bad==19)dialogs_empty=FALSE;
        if(bad==20)focused=FALSE;if(bad==21)modifiers=TRUE;if(bad==22)paused=TRUE;
        if(bad==23)last_input_tick=ticks-300u;
        CHECK(!request_mps_action(NULL,&game_document,&game_source,&expected_layout,&expected_binding,expected_caption,confirmed,&serial));
        CHECK(serial==123u && !posts && !pending && !callback_dispatches);
    }
    reset();ULONG_PTR serial=555u;
    CHECK(!request_mps_action(NULL,NULL,&game_source,&game_layout,&game_binding,L"Graj",TRUE,&serial));
    CHECK(!request_mps_action(NULL,&game_document,NULL,&game_layout,&game_binding,L"Graj",TRUE,&serial));
    CHECK(!request_mps_action(NULL,&game_document,&game_source,NULL,&game_binding,L"Graj",TRUE,&serial));
    CHECK(!request_mps_action(NULL,&game_document,&game_source,&game_layout,NULL,L"Graj",TRUE,&serial));
    CHECK(!request_mps_action(NULL,&game_document,&game_source,&game_layout,&game_binding,NULL,TRUE,&serial));
    CHECK(!request_mps_action(NULL,&game_document,&game_source,&game_layout,&game_binding,L"Graj",TRUE,NULL));
    CHECK(serial==555u && !posts && !callback_dispatches);
}
static void actor_state_guards(void) {
    reset();request();CHECK(state(&posted));CHECK(native_ready_checks==1u && window_checks==1u && posts==1u);
    for(unsigned bad=0;bad<34u;++bad) {
        reset();request();ActivationRequest r=posted;
        if(bad==0)r.menu_action=FALSE;if(bad==1)r.map_action=FALSE;if(bad==2)r.map_start_action=FALSE;
        if(bad==3)r.confirmed=FALSE;if(bad==4)r.map_panel_action=TRUE;if(bad==5)r.map_read_action=TRUE;
        if(bad==6)r.map_select_action=TRUE;if(bad==7)++r.map_read_serial;if(bad==8)wcscpy(r.label,L"Graj");
        if(bad==9)snapshot_ok=FALSE;if(bad==10)++game_document.layout.proof.owner;
        if(bad==11)++r.map_model;if(bad==12)multiplayer=1u;if(bad==13)game_lobby[0x9AAu]=1u;
        if(bad==14)putp(game_lobby+0x18u,0);if(bad==15)surface=FALSE;if(bad==16)layout_ok=FALSE;
        if(bad==17)game_layout.fullref^=0x01000000u;if(bad==18)++game_source.identity;
        if(bad==19)++game_binding.callback[0];if(bad==20)binding_flip_call=binding_samples+3u;
        if(bad==21)wcscpy(public_caption,L"Obserwuj");if(bad==22)++r.generation;
        if(bad==23)paused=TRUE;if(bad==24)disabled=TRUE;if(bad==25)r.window=(HWND)2;
        if(bad==26)r.thread=0u;if(bad==27)focused=FALSE;if(bad==28)modifiers=TRUE;
        if(bad==29)roots_ok=FALSE;if(bad==30)dialogs_empty=FALSE;if(bad==31)++r.tester.ok_button;
        if(bad==32)putp(context_memory+0xE0u,0);if(bad==33)tooltip_ok=FALSE;
        CHECK(!state(&r));CHECK(posts==1u && pending && !callback_dispatches);
    }
    reset();request();CHECK(!state(NULL));
}
static void poison(uintptr_t address,SIZE_T size,uintptr_t value) {
    poison_address=address;poison_size=size;poison_value=value;poison_call=1u;poison_reads=0u;
}
static void preparation_observations(void) {
    reset();ULONG_PTR serial=request();CHECK(!mps_preparation_changed(serial));
    lobby_view[0xD3u]=1u;CHECK(mps_preparation_changed(serial));CHECK(!callback_dispatches);
    reset();serial=request();CHECK(!mps_preparation_changed(serial+1u) && !session_reads);
    reset();lobby_view[0xD3u]=1u;serial=request();CHECK(!mps_preparation_changed(serial));
    for(unsigned bad=0;bad<16u;++bad) {
        reset();serial=request();lobby_view[0xD3u]=1u;
        if(bad==0)session_fail_call=1u;if(bad==1)session_fail_call=2u;
        if(bad==2)++game_session.handler;if(bad==3)++game_session.idler;
        if(bad==4)putp(handler+0x10u,0);if(bad==5)putp(lobby_view,fixture_base+0x647BAA8u);
        if(bad==6)putp(lobby_view+0x10u,fixture_base+0x647C578u);
        if(bad==7)putp(lobby_view+0x60u,0);if(bad==8)putp(lobby_view+0x28u,0);
        if(bad==9)putp(lobby_view+0x78u,game_layout.provider+1u);
        if(bad==10)put32(lobby_view+0x80u,game_layout.fullref^0x01000000u);
        if(bad==11)lobby_view[0xD3u]=2u;if(bad==12)denied_address=(uintptr_t)lobby_view+0xD3u;
        if(bad==13)session_flip_call=2u;
        if(bad==14)denied_address=(uintptr_t)lobby_view+0x78u;
        if(bad==15)denied_address=(uintptr_t)lobby_view+0x80u;
        CHECK(!mps_preparation_changed(serial) && !callback_dispatches);
    }
    /* Every retained session pointer participates in the full identity check. */
    for(unsigned field=0;field<17u;++field) {
        reset();serial=request();lobby_view[0xD3u]=1u;uintptr_t value=0;
        memcpy(&value,(unsigned char*)&game_session+field*sizeof(uintptr_t),sizeof(value));++value;
        memcpy((unsigned char*)&game_session+field*sizeof(uintptr_t),&value,sizeof(value));
        CHECK(!mps_preparation_changed(serial));
    }
    for(unsigned race=0;race<7u;++race) {
        reset();serial=request();lobby_view[0xD3u]=1u;
        if(race==0)poison((uintptr_t)handler+0x10u,8u,0);
        if(race==1)poison((uintptr_t)lobby_view,8u,fixture_base+0x647BAA8u);
        if(race==2)poison((uintptr_t)lobby_view+0x10u,8u,fixture_base+0x647C578u);
        if(race==3)poison((uintptr_t)lobby_view+0x60u,8u,0);
        if(race==4)poison((uintptr_t)lobby_view+0x28u,8u,0);
        if(race==5)poison((uintptr_t)lobby_view+0x78u,8u,game_layout.provider+1u);
        if(race==6)poison((uintptr_t)lobby_view+0x80u,4u,game_layout.fullref^0x01000000u);
        CHECK(!mps_preparation_changed(serial) && poison_reads>=1u && !callback_dispatches);
    }
    /* Phase change can invalidate the old view graph. Its separate branch
     * requires the same full session (except phase), stable again afterwards. */
    reset();serial=request();++game_session.phase;CHECK(mps_preparation_changed(serial));
    reset();serial=request();++game_session.phase;++game_session.idler;CHECK(!mps_preparation_changed(serial));
    reset();serial=request();++game_session.phase;session_flip_call=2u;CHECK(!mps_preparation_changed(serial));
    reset();serial=request();++game_session.phase;session_fail_call=2u;CHECK(!mps_preparation_changed(serial));
}
int main(void) {
    single_player_and_caption();immutable_request();request_rejections();actor_state_guards();preparation_observations();
    printf("MAP_START_ACTIVATION checks=%u PASS; actual eligibility/observation, readonly substitutes, callbacks=0\n",checks);
    return 0;
}

/* Własny aktor kategorii, wyłącznie substytuty granic HWND/transportu.
 * Fixture nie wykonuje zdarzenia gry i nie uznaje void callbacku za ACK. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
enum {MP_LIST=1,MP_BACK=2,ACT_STATE_REJECTED=2,ACT_OCCLUDED=3,ACT_EXPIRED=4,
      ACT_FAULT=6,ACT_MENU_DISPATCHED=7,ACT_DISABLED=9,ACT_MAP_CONTENT_CATEGORY=16};
enum {NAV_ACTIVATE=5,NAV_LEFT=6,NAV_RIGHT=7,MPP_CONTENT=3};
#define MPP_TEXT_LIMIT 512u
#define MPP_NODE_LIMIT 4096u
typedef struct NgSessionIdentity {uintptr_t handler,world;uint32_t phase;} NgSessionIdentity;
typedef struct NgLobbyProof {NgSessionIdentity session;uintptr_t owner,model,layer,root,context;} NgLobbyProof;
typedef struct MapDocument {
    struct {NgLobbyProof proof;uintptr_t back,back_outer,tab,list;}layout;
    struct {uintptr_t model,record,vtable;uint32_t type,generation;BOOL known;}vars;
    BOOL loaded,list_visible,list_known;
} MapDocument;
typedef struct MpCountrySource {uintptr_t source,array,country;uint32_t fullref,count;BOOL loaded;} MpCountrySource;
typedef struct MpCountryPanelLayout {
    uintptr_t country,provider,source;uint32_t fullref,selected_tab;BOOL visible[5],loaded;
} MpCountryPanelLayout;
typedef struct MpCountryPanelNode {uintptr_t widget;unsigned slot;} MpCountryPanelNode;
typedef struct MpCountryPanelDocument {
    MpCountryPanelLayout layout;
    struct {MpCountryPanelNode identity;unsigned parent_node;}node[3];
    struct {unsigned node,label_node_plus1,offset;BOOL readable,page_notice;WCHAR label[96],text[16];}item[1];
    unsigned count,node_count;BOOL loaded;
} MpCountryPanelDocument;
typedef struct MpContentCategoryBinding {
    MpCountryPanelLayout panel;
    struct {uintptr_t game,category,country_reference;uint32_t fullref,type;unsigned index,count;}model;
    struct {uintptr_t button,callback,owner;uint32_t enabled;}event;
    uintptr_t path;WCHAR caption[96];
    MpCountryPanelNode label,count,row;unsigned item_index,shown_count;
} MpContentCategoryBinding;
typedef struct Found {uintptr_t root;unsigned count;} Found;
typedef struct ActivationRequest {
    Found found;struct {uintptr_t ok_button;}tester;
    BOOL menu_action,map_action,map_content_category_action,map_read_action,map_overview_read;
    BOOL map_select_action,map_panel_action,map_start_action;
    BOOL credits_back,achievements_action,create_action,login_action,profile_action,settings_action;
    BOOL settings_input_action,load_game_action,new_game_action,recommended_action,legal_action,am_action;
    unsigned map_kind,entry_id;ULONG_PTR map_read_serial;
    ULONG_PTR map_content_intent;DWORD map_content_key_tick;
    uintptr_t map_owner,map_model,map_handler,map_layer,map_root,map_context,map_back,map_tab,map_list,map_game_lobby;
    WCHAR label[64];LONG generation;HWND window;DWORD thread,sent;ULONG_PTR token;
} ActivationRequest;
static MapDocument document;static MpCountrySource countries;static MpContentCategoryBinding category;
static ActivationRequest posted;static MpCountryPanelDocument panel;
static BOOL focused,modifiers,pending,surface_valid,source_valid,binding_valid,current_valid;
static BOOL snapshot_valid,roots_valid,dialogs_empty,special_valid,post_valid,state_known,expanded;
static BOOL change_focus_in_state,change_generation_in_state;
static BOOL capture_valid,focus_category_valid,focus_read_valid,change_context_focus_in_surface;
static BOOL invalidate_category_focus_in_surface,change_document_in_surface;
static uintptr_t context_focus[2];
static LONG pause_generation,navigation_paused,activation_disabled;
static DWORD ticks,last_input_tick,hwnd_thread;
static unsigned checks,posts,binding_reads,state_reads,focus_proofs,surface_proofs;
static DWORD binding_cost,surface_cost,state_cost,roots_cost;
static unsigned diagnostics;static WCHAR diagnostic[384];
#define GetTickCount() ticks
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %u: %s\n",__LINE__,#x);exit(1);}}while(0)
static BOOL activation_modifiers(void) {return modifiers;}
static BOOL activation_window_ready(HWND window,DWORD thread) {
    return focused && window==(HWND)1 && thread==hwnd_thread && thread==GetCurrentThreadId();
}
static BOOL mp_country_name_thread_ready(LONG generation) {
    return activation_window_ready((HWND)1,hwnd_thread) && generation==pause_generation &&
        !navigation_paused && !activation_disabled;
}
static BOOL ok_activation_pending(void) {return pending;}
static HWND fixture_foreground(void) {return focused?(HWND)1:NULL;}
static DWORD fixture_window_thread(HWND window,DWORD *pid) {
    *pid=window==(HWND)1?GetCurrentProcessId():0;return window==(HWND)1?hwnd_thread:0;
}
#define GetForegroundWindow fixture_foreground
#define GetWindowThreadProcessId fixture_window_thread
static BOOL mcc_count_text(const WCHAR *text,uint32_t *out) {
    WCHAR *end=NULL;unsigned long n=text?wcstoul(text,&end,10):0;
    if(!text || !*text || !end || *end || !n || n>4096u)return FALSE;*out=(uint32_t)n;return TRUE;
}
static void activation_log(const WCHAR *reason,const ActivationRequest *r,const void *binding,int result) {
    (void)r;(void)binding;(void)result;++diagnostics;wcsncpy(diagnostic,reason,383u);diagnostic[383]=0;
}
static BOOL mp_snapshot(MapDocument *out) {if(!snapshot_valid)return FALSE;*out=document;return TRUE;}
static BOOL mp_document_current(const MapDocument *doc) {
    return current_valid && doc && doc->loaded && !memcmp(doc,&document,sizeof(*doc));
}
static BOOL mp_country_source_header_current(const MapDocument *doc,const MpCountrySource *source) {
    return source_valid && mp_document_current(doc) && source && source->loaded &&
        !memcmp(source,&countries,sizeof(*source));
}
static BOOL mp_surface_ready_extra(const MapDocument *doc,unsigned kind,const uintptr_t focus[2]) {
    ++surface_proofs;
    ticks+=surface_cost;
    if(!surface_valid || !capture_valid || kind!=MP_BACK || !mp_document_current(doc) ||
       !focus || focus[0]!=context_focus[0] || focus[1]!=context_focus[1]) return FALSE;
    if(change_context_focus_in_surface)context_focus[0]=30u;
    if(invalidate_category_focus_in_surface)focus_category_valid=FALSE;
    if(change_document_in_surface)++document.vars.generation;
    return TRUE;
}
static BOOL mp_request_matches(const ActivationRequest *r,const MapDocument *doc) {
    const NgLobbyProof *p=&doc->layout.proof;
    return r->map_kind==MP_LIST && r->map_owner==p->owner && r->map_model==p->model &&
        r->map_handler==p->session.handler && r->map_layer==p->layer && r->map_root==p->root &&
        r->map_context==p->context && r->map_back==doc->layout.back && r->map_tab==doc->layout.tab &&
        r->map_list==doc->layout.list && r->map_game_lobby==doc->vars.model;
}
static BOOL mcc_binding_current(const MapDocument *doc,const MpCountrySource *source,
                               const MpContentCategoryBinding *cached,MpContentCategoryBinding *out) {
    ++binding_reads;
    ticks+=binding_cost;
    if(!binding_valid || !mp_country_source_header_current(doc,source) || !cached || !out ||
       cached->event.button!=category.event.button || cached->model.category!=category.model.category) return FALSE;
    *out=category;return TRUE;
}
static BOOL mcc_binding_matches(const MpContentCategoryBinding *before,const MpContentCategoryBinding *after) {
    return !memcmp(before,after,sizeof(*before));
}
static BOOL mcc_focus_allowed(const MapDocument *doc,const MpCountrySource *source,
                              const MpContentCategoryBinding *binding,uintptr_t focus) {
    ++focus_proofs;
    return focus_category_valid && binding_valid && mp_country_source_header_current(doc,source) &&
        binding && !memcmp(binding,&category,sizeof(category)) &&
        (focus==category.event.button || focus==30u);
}
static BOOL mcc_expansion_state(const MapDocument *doc,const MpCountrySource *source,
                                const MpContentCategoryBinding *binding,BOOL *out) {
    ++state_reads;
    ticks+=state_cost;
    if(!state_known || !binding_valid || !mp_country_source_header_current(doc,source) ||
       binding->model.category!=category.model.category || binding->event.button!=category.event.button) return FALSE;
    *out=expanded;
    if(change_focus_in_state)focused=FALSE;
    if(change_generation_in_state)++pause_generation;
    return TRUE;
}
static BOOL discover_gui_dialogs_from_roots(Found *out) {
    ticks+=roots_cost;
    if(!roots_valid)return FALSE;out->root=document.layout.proof.root;out->count=1u;return TRUE;
}
static BOOL gui_roots_match_found(const Found *found) {
    return roots_valid && found->count==1u && found->root==document.layout.proof.root;
}
static BOOL tool_dialogs_empty(const Found *found) {(void)found;return dialogs_empty;}
static BOOL read_exact(uintptr_t address,void *out,SIZE_T bytes) {
    if(bytes!=8u)return FALSE;
    for(unsigned i=0;i<2u;++i)if(address==document.layout.proof.context+(i?0x120u:0x118u)) {
        if(!focus_read_valid)return FALSE;memcpy(out,&context_focus[i],8u);return TRUE;
    }
    if(!special_valid || address!=document.layout.proof.context+0xE0u)return FALSE;
    uintptr_t value=0x50000u;memcpy(out,&value,8u);return TRUE;
}
static BOOL object_name_is(uintptr_t at,const char *name) {
    return special_valid && at==0x50000u && !strcmp(name,"_tooltip_root_");
}
static BOOL mcc_post_authorized(const ActivationRequest *,DWORD,HWND,DWORD);
static BOOL post_activation(HMODULE self,const ActivationRequest *request,DWORD key_tick) {
    (void)self;
    if(!post_valid || pending || !focused || modifiers || navigation_paused || activation_disabled ||
       hwnd_thread!=GetCurrentThreadId())return FALSE;
    if(request->map_content_category_action) {
        if(!mcc_post_authorized(request,key_tick,(HWND)1,hwnd_thread))return FALSE;
    } else if(ticks-key_tick>=300u)return FALSE;
    posted=*request;posted.generation=pause_generation;posted.window=(HWND)1;posted.thread=hwnd_thread;
    posted.sent=ticks;posted.token=(ULONG_PTR)posts+1u;
    ++posts;pending=TRUE;return TRUE;
}
#include "map_content_category_activation.inc"
static BOOL fixture_request_mcc_action(HMODULE self,const MapDocument *doc,const MpCountrySource *source,
                                      const MpContentCategoryBinding *binding,BOOL desired,ULONG_PTR *serial) {
    ULONG_PTR intent=0;
    if(!mcc_admit_input(doc,source,&panel,0u,desired?NAV_RIGHT:NAV_LEFT,last_input_tick,&intent))return FALSE;
    return request_mcc_action(self,doc,source,binding,desired,intent,serial);
}
#define request_mcc_action fixture_request_mcc_action
static void reset(void) {
    ZeroMemory(&document,sizeof(document));ZeroMemory(&countries,sizeof(countries));
    ZeroMemory(&category,sizeof(category));ZeroMemory(&posted,sizeof(posted));ZeroMemory(&mcc_job,sizeof(mcc_job));
    ZeroMemory(&panel,sizeof(panel));ZeroMemory(&mcc_input,sizeof(mcc_input));
    mcc_input_ready=0;mcc_last_physical_seen=FALSE;mcc_input_serial=0;
    document.loaded=document.list_known=document.list_visible=TRUE;
    document.layout.proof.session.handler=1u;document.layout.proof.session.world=2u;document.layout.proof.session.phase=1u;
    document.layout.proof.owner=3u;document.layout.proof.model=4u;document.layout.proof.layer=5u;
    document.layout.proof.root=6u;document.layout.proof.context=7u;
    document.layout.back=8u;document.layout.back_outer=23u;document.layout.tab=9u;document.layout.list=10u;
    document.vars.model=11u;document.vars.record=12u;document.vars.vtable=13u;document.vars.type=375u;document.vars.generation=2u;document.vars.known=TRUE;
    countries.loaded=TRUE;countries.source=14u;countries.array=15u;countries.country=16u;countries.fullref=0x123u;countries.count=1714u;
    category.panel.country=countries.country;category.panel.provider=17u;category.panel.source=countries.source;
    category.panel.fullref=countries.fullref;category.panel.selected_tab=3u;
    category.model.game=document.vars.model;category.model.category=18u;category.model.country_reference=19u;
    category.model.fullref=countries.fullref;category.model.type=827u;category.model.index=2u;category.model.count=6u;
    category.event.button=20u;category.event.callback=21u;category.event.owner=20u;category.event.enabled=3u;
    category.path=22u;wcscpy(category.caption,L"Kultura");
    category.panel.visible[MPP_CONTENT]=category.panel.loaded=TRUE;category.item_index=0u;category.shown_count=6u;
    category.count.widget=25u;category.count.slot=3u;category.label.widget=26u;category.label.slot=1u;
    category.row.widget=24u;panel.layout=category.panel;panel.loaded=TRUE;panel.count=1u;panel.node_count=3u;
    panel.node[0].identity=category.count;panel.node[0].parent_node=2u;
    panel.node[1].identity=category.label;panel.node[1].parent_node=2u;panel.node[2].identity=category.row;
    panel.item[0].node=0u;panel.item[0].label_node_plus1=2u;panel.item[0].readable=TRUE;
    wcscpy(panel.item[0].label,category.caption);wcscpy(panel.item[0].text,L"6");
    focused=surface_valid=source_valid=binding_valid=current_valid=snapshot_valid=TRUE;
    roots_valid=dialogs_empty=special_valid=post_valid=state_known=TRUE;
    modifiers=pending=expanded=change_focus_in_state=change_generation_in_state=FALSE;
    capture_valid=focus_category_valid=focus_read_valid=TRUE;
    change_context_focus_in_surface=invalidate_category_focus_in_surface=change_document_in_surface=FALSE;
    context_focus[0]=context_focus[1]=0;focus_proofs=surface_proofs=0;
    pause_generation=7;navigation_paused=activation_disabled=0;hwnd_thread=GetCurrentThreadId();
    ticks=last_input_tick=1000u;posts=binding_reads=state_reads=0;mcc_serial=0;
    binding_cost=surface_cost=state_cost=roots_cost=0u;diagnostics=0;diagnostic[0]=0;
}
static ULONG_PTR request(BOOL desired) {
    ULONG_PTR serial=0;CHECK(request_mcc_action(NULL,&document,&countries,&category,desired,&serial));
    CHECK(serial && serial==mcc_job.serial && posts==1u && pending);return serial;
}
static BOOL state(void) {
    uintptr_t button=0,context=0,root=0,special=0;
    if(!mcc_job.entry_phase && !mcc_validation_enter(&posted))return FALSE;
    BOOL result=mcc_menu_state(&posted,&button,&context,&root,&special);
    if(result)CHECK(button==category.event.button && context==document.layout.proof.context &&
        root==document.layout.proof.root && special==0x50000u);
    return result;
}
static ULONG_PTR dispatch(BOOL desired) {
    ULONG_PTR serial=request(desired);CHECK(state());
    CHECK(mcc_dispatched(&posted,ACT_MENU_DISPATCHED)==ACT_MAP_CONTENT_CATEGORY);
    CHECK(mcc_job.dispatched && mcc_job.validated);mcc_validation_finish(&posted);
    CHECK(mcc_job.entry_phase==2 && !mcc_validation_authorized(&posted));pending=FALSE;return serial;
}
int main(void) {
    BOOL actual=FALSE;ULONG_PTR serial;
    reset();serial=request(TRUE);
    CHECK(posted.map_action && posted.map_content_category_action && posted.menu_action && posted.entry_id==115u);
    CHECK(posted.map_game_lobby==document.vars.model && posted.tester.ok_button==category.event.button);
    CHECK(!mcc_result_current(&document,&countries,serial,&actual));
    CHECK(mcc_dispatched(&posted,ACT_MENU_DISPATCHED)==ACT_STATE_REJECTED && !mcc_job.dispatched);
    CHECK(state());CHECK(mcc_dispatched(&posted,ACT_MENU_DISPATCHED)==ACT_MAP_CONTENT_CATEGORY);
    CHECK(!mcc_result_current(&document,&countries,serial,&actual));
    expanded=TRUE;++document.vars.generation;
    CHECK(mcc_result_current(&document,&countries,serial,&actual) && actual);
    /* Zwinięcie jest nowym świadomym żądaniem, ze świeżym stanem początkowym. */
    reset();expanded=TRUE;serial=dispatch(FALSE);CHECK(!mcc_result_current(&document,&countries,serial,&actual));
    expanded=FALSE;++document.vars.generation;actual=TRUE;
    CHECK(mcc_result_current(&document,&countries,serial,&actual) && !actual);
    /* Kopie przeżywają zwolnienie workerowego dokumentu i wiązania. */
    reset();MapDocument *d=HeapAlloc(GetProcessHeap(),0,sizeof(*d));
    MpCountrySource *s=HeapAlloc(GetProcessHeap(),0,sizeof(*s));
    MpContentCategoryBinding *b=HeapAlloc(GetProcessHeap(),0,sizeof(*b));if(!d || !s || !b)return 2;
    *d=document;*s=countries;*b=category;serial=0;
    CHECK(request_mcc_action(NULL,d,s,b,TRUE,&serial));
    SecureZeroMemory(d,sizeof(*d));SecureZeroMemory(s,sizeof(*s));SecureZeroMemory(b,sizeof(*b));
    HeapFree(GetProcessHeap(),0,d);HeapFree(GetProcessHeap(),0,s);HeapFree(GetProcessHeap(),0,b);
    CHECK(state() && !memcmp(&mcc_job.document,&document,sizeof(document)) &&
        !memcmp(&mcc_job.source,&countries,sizeof(countries)) && !memcmp(&mcc_job.binding,&category,sizeof(category)));
    for(unsigned bad=0;bad<24u;++bad) {
        reset();serial=request(TRUE);
        switch(bad) {
            case 0:focused=FALSE;break;case 1:modifiers=TRUE;break;case 2:navigation_paused=1;break;
            case 3:++pause_generation;break;case 4:activation_disabled=1;break;case 5:posted.thread=0;break;
            case 6:posted.window=(HWND)2;break;case 7:++posted.map_read_serial;break;
            case 8:posted.map_content_category_action=FALSE;break;case 9:posted.map_action=FALSE;break;
            case 10:posted.menu_action=FALSE;break;case 11:posted.map_read_action=TRUE;break;
            case 12:posted.map_overview_read=TRUE;break;case 13:posted.map_panel_action=TRUE;break;
            case 14:posted.map_select_action=TRUE;break;case 15:posted.map_start_action=TRUE;break;
            case 16:posted.map_kind=MP_BACK;break;case 17:++posted.entry_id;break;
            case 18:++posted.tester.ok_button;break;case 19:posted.label[0]=L'X';break;
            case 20:++posted.map_game_lobby;break;case 21:++document.vars.generation;break;
            case 22:expanded=TRUE;break;default:++category.event.callback;break;
        }
        CHECK(!state() && !mcc_job.validated && !mcc_job.dispatched);
    }
    for(unsigned bad=0;bad<10u;++bad) {
        reset();serial=request(TRUE);
        switch(bad) {
            case 0:snapshot_valid=FALSE;break;case 1:surface_valid=FALSE;break;case 2:source_valid=FALSE;break;
            case 3:binding_valid=FALSE;break;case 4:state_known=FALSE;break;case 5:roots_valid=FALSE;break;
            case 6:dialogs_empty=FALSE;break;case 7:special_valid=FALSE;break;
            case 8:change_focus_in_state=TRUE;break;default:change_generation_in_state=TRUE;break;
        }
        CHECK(!state() && !mcc_job.validated && !mcc_job.dispatched);
    }
    /* Fałszywy/obcy wynik, brak occlusion/disabled lub timeout nie otwierają ACK. */
    const int failure[]={ACT_STATE_REJECTED,ACT_OCCLUDED,ACT_EXPIRED,ACT_FAULT,ACT_DISABLED};
    for(unsigned i=0;i<sizeof(failure)/sizeof(failure[0]);++i) {
        reset();serial=request(TRUE);CHECK(state());
        CHECK(mcc_dispatched(&posted,failure[i])==failure[i] && !mcc_job.dispatched);
        expanded=TRUE;CHECK(!mcc_result_current(&document,&countries,serial,&actual));
    }
    reset();serial=request(TRUE);CHECK(state());ActivationRequest wrong=posted;++wrong.map_read_serial;
    CHECK(mcc_dispatched(&wrong,ACT_MENU_DISPATCHED)==ACT_STATE_REJECTED && !mcc_job.dispatched);
    wrong=posted;++wrong.generation;CHECK(mcc_dispatched(&wrong,ACT_MENU_DISPATCHED)==ACT_STATE_REJECTED);
    wrong=posted;wrong.map_content_category_action=FALSE;
    CHECK(mcc_dispatched(&wrong,ACT_MENU_DISPATCHED)==ACT_MENU_DISPATCHED && !mcc_job.dispatched);
    for(unsigned bad=0;bad<23u;++bad) {
        reset();serial=dispatch(TRUE);expanded=TRUE;++document.vars.generation;
        switch(bad) {
            case 0:++serial;break;case 1:focused=FALSE;break;case 2:navigation_paused=1;break;
            case 3:++pause_generation;break;case 4:activation_disabled=1;break;case 5:source_valid=FALSE;break;
            case 6:current_valid=FALSE;break;case 7:state_known=FALSE;break;case 8:binding_valid=FALSE;break;
            case 9:++document.layout.proof.session.handler;break;case 10:++document.layout.proof.session.phase;break;
            case 11:++document.layout.proof.owner;break;case 12:++document.layout.proof.context;break;
            case 13:++document.vars.model;break;case 14:++document.vars.type;break;case 15:++document.vars.record;break;
            case 16:++document.vars.vtable;break;case 17:++category.panel.country;break;case 18:++category.panel.provider;break;
            case 19:++category.model.fullref;break;case 20:++category.model.index;break;
            case 21:change_focus_in_state=TRUE;break;default:change_generation_in_state=TRUE;break;
        }
        actual=TRUE;CHECK(!mcc_result_current(&document,&countries,serial,&actual) && !actual);
    }
    /* Sam zmieniony aktualny stan bez własnego dispatchu nie jest sukcesem. */
    reset();serial=request(TRUE);expanded=TRUE;CHECK(!mcc_result_current(&document,&countries,serial,&actual));
    for(unsigned bad=0;bad<13u;++bad) {
        reset();serial=999u;
        switch(bad) {
            case 0:pending=TRUE;break;case 1:surface_valid=FALSE;break;case 2:source_valid=FALSE;break;
            case 3:binding_valid=FALSE;break;case 4:state_known=FALSE;break;case 5:expanded=TRUE;break;
            case 6:roots_valid=FALSE;break;case 7:dialogs_empty=FALSE;break;case 8:post_valid=FALSE;break;
            case 9:navigation_paused=1;break;case 10:last_input_tick=ticks-300u;break;
            case 11:modifiers=TRUE;break;default:expanded=2;break;
        }
        CHECK(!request_mcc_action(NULL,&document,&countries,&category,TRUE,&serial) && !posts && serial==999u);
    }
    reset();serial=0;CHECK(!request_mcc_action(NULL,NULL,&countries,&category,TRUE,&serial));
    CHECK(!request_mcc_action(NULL,&document,NULL,&category,TRUE,&serial));
    CHECK(!request_mcc_action(NULL,&document,&countries,NULL,TRUE,&serial));
    CHECK(!request_mcc_action(NULL,&document,&countries,&category,TRUE,NULL));
    CHECK(!request_mcc_action(NULL,&document,&countries,&category,2,&serial));
    CHECK(!mcc_result_current(&document,&countries,1u,NULL));
    /* Kategorie z tego samego panelu wymagają własnego dowodu. Bazowe
     * back/back_outer/tab zachowują wcześniejszy kontrakt surface. */
    for(unsigned accepted=0;accepted<5u;++accepted) {
        reset();
        context_focus[0]=accepted==0?category.event.button:accepted==1?30u:
            accepted==2?document.layout.back:accepted==3?document.layout.back_outer:document.layout.tab;
        serial=request(TRUE);CHECK(state() && serial && surface_proofs==2u);
        CHECK(focus_proofs==(accepted<2u?4u:0u));
    }
    reset();context_focus[0]=category.event.button;context_focus[1]=30u;
    serial=request(TRUE);CHECK(state() && surface_proofs==2u && focus_proofs==8u);
    for(unsigned bad=0;bad<8u;++bad) {
        reset();serial=request(TRUE);
        switch(bad) {
            case 0:context_focus[0]=31u;break;
            case 1:context_focus[0]=30u;focus_category_valid=FALSE;break;
            case 2:capture_valid=FALSE;break;
            case 3:focus_read_valid=FALSE;break;
            case 4:context_focus[0]=category.event.button;change_context_focus_in_surface=TRUE;break;
            case 5:context_focus[0]=category.event.button;invalidate_category_focus_in_surface=TRUE;break;
            case 6:context_focus[0]=category.event.button;change_document_in_surface=TRUE;break;
            default:context_focus[1]=31u;break;
        }
        CHECK(!state() && !mcc_job.validated && !mcc_job.dispatched);
        CHECK(mcc_dispatched(&posted,ACT_MENU_DISPATCHED)==ACT_STATE_REJECTED);
    }
    for(unsigned bad=0;bad<4u;++bad) {
        reset();serial=999u;
        if(bad==0)context_focus[0]=31u;
        if(bad==1) {context_focus[0]=30u;focus_category_valid=FALSE;}
        if(bad==2)capture_valid=FALSE;
        if(bad==3) {context_focus[0]=category.event.button;change_context_focus_in_surface=TRUE;}
        CHECK(!request_mcc_action(NULL,&document,&countries,&category,TRUE,&serial) && !posts && serial==999u);
    }
    reset();mcc_serial=(ULONG_PTR)-1;serial=request(TRUE);CHECK(serial==1u);
#undef request_mcc_action
    /* Physical key admission is separate from expensive proof. Simulated
     * reads advance the clock; no helper replaces the original key tick. */
    reset();ULONG_PTR intent=0;
    CHECK(!mcc_admit_input(&document,&countries,&panel,0u,NAV_RIGHT,last_input_tick+1u,&intent));
    CHECK(!intent && !posts);
    last_input_tick=ticks-300u;
    CHECK(!mcc_admit_input(&document,&countries,&panel,0u,NAV_RIGHT,last_input_tick,&intent));
    CHECK(!intent && !posts);
    reset();CHECK(mcc_admit_input(&document,&countries,&panel,0u,NAV_RIGHT,last_input_tick,&intent));
    DWORD original=last_input_tick;ticks+=350u;binding_cost=surface_cost=state_cost=roots_cost=100u;
    serial=0;CHECK(request_mcc_action(NULL,&document,&countries,&category,TRUE,intent,&serial));
    CHECK(posts==1u && posted.map_content_key_tick==original && mcc_job.intent.physical_tick==original &&
          mcc_job.timing.post==750u && !diagnostics && !mcc_input_ready && !mcc_job.post_ready);
    CHECK(state());CHECK(mcc_dispatched(&posted,ACT_MENU_DISPATCHED)==ACT_MAP_CONTENT_CATEGORY);
    mcc_completion_log(&posted,ACT_MAP_CONTENT_CATEGORY);
    CHECK(diagnostics==1u && wcsstr(diagnostic,L"post_age_ms=750") && !wcsstr(diagnostic,L"Kultura"));
    mcc_completion_log(&posted,ACT_MAP_CONTENT_CATEGORY);CHECK(diagnostics==1u);
    pending=FALSE;CHECK(!post_activation(NULL,&posted,original) && posts==1u);
    CHECK(!request_mcc_action(NULL,&document,&countries,&category,TRUE,intent,&serial) && posts==1u);
    CHECK(!mcc_admit_input(&document,&countries,&panel,0u,NAV_RIGHT,original,&intent));
    /* Cancel, absolute deadline and wrong token cannot be replayed. */
    for(unsigned bad=0;bad<9u;++bad) {
        reset();CHECK(mcc_admit_input(&document,&countries,&panel,0u,NAV_RIGHT,last_input_tick,&intent));
        switch(bad) {
            case 0:mcc_cancel_input(intent);break;
            case 1:ticks+=MCC_INPUT_LIFETIME;break;
            case 2:++pause_generation;break;
            case 3:navigation_paused=1;break;
            case 4:focused=FALSE;break;
            case 5:++document.vars.generation;break;
            case 6:++countries.fullref;break;
            case 7:++category.label.widget;break;
            default:++intent;break;
        }
        serial=999u;CHECK(!request_mcc_action(NULL,&document,&countries,&category,TRUE,intent,&serial) &&
                          !posts && serial==999u && diagnostics==1u);
    }
    reset();CHECK(mcc_admit_input(&document,&countries,&panel,0u,NAV_RIGHT,last_input_tick,&intent));
    binding_cost=1000u;surface_cost=1000u;state_cost=1000u;
    CHECK(!request_mcc_action(NULL,&document,&countries,&category,TRUE,intent,&serial) && !posts &&
          wcsstr(diagnostic,L"stage=5") && mcc_input.physical_tick==1000u);
    /* The independent HWND proof still refuses an expired input intent
     * even when the request was posted only100ms earlier. */
    reset();CHECK(mcc_admit_input(&document,&countries,&panel,0u,NAV_RIGHT,last_input_tick,&intent));
    ticks+=2900u;CHECK(request_mcc_action(NULL,&document,&countries,&category,TRUE,intent,&serial));
    ticks+=99u;CHECK(mcc_callback_authorized(&posted));
    ++ticks;CHECK(!mcc_callback_authorized(&posted) && !state() && !mcc_job.validated);
    /* Full DWORD wrap, both admitted age and absolute lifetime. */
    reset();last_input_tick=UINT32_MAX-10u;ticks=9u;
    CHECK(mcc_admit_input(&document,&countries,&panel,0u,NAV_RIGHT,last_input_tick,&intent));
    ticks+=600u;CHECK(request_mcc_action(NULL,&document,&countries,&category,TRUE,intent,&serial));
    CHECK(posted.map_content_key_tick==UINT32_MAX-10u && mcc_job.timing.post==620u);
    ticks=last_input_tick+MCC_INPUT_LIFETIME;CHECK(!mcc_callback_authorized(&posted));
    reset();mcc_input_serial=(ULONG_PTR)-1;
    CHECK(mcc_admit_input(&document,&countries,&panel,0u,NAV_ACTIVATE,last_input_tick,&intent) && intent==1u);
    CHECK(request_mcc_action(NULL,&document,&countries,&category,TRUE,intent,&serial));
    reset();expanded=TRUE;
    CHECK(mcc_admit_input(&document,&countries,&panel,0u,NAV_ACTIVATE,last_input_tick,&intent));
    CHECK(request_mcc_action(NULL,&document,&countries,&category,FALSE,intent,&serial));
    reset();CHECK(mcc_admit_input(&document,&countries,&panel,0u,NAV_LEFT,last_input_tick,&intent));
    CHECK(!request_mcc_action(NULL,&document,&countries,&category,TRUE,intent,&serial) && !posts);
    /* A forged category marker does not gain a longer transport budget. */
    reset();ActivationRequest forged={0};forged.map_content_category_action=TRUE;
    CHECK(!post_activation(NULL,&forged,ticks-600u) && !posts);
    for(unsigned bad=0;bad<8u;++bad) {
        reset();
        switch(bad) {
            case 0:panel.item[0].readable=FALSE;break;
            case 1:panel.item[0].offset=1u;break;
            case 2:panel.item[0].label_node_plus1=0;break;
            case 3:panel.node[1].parent_node=1u;break;
            case 4:panel.node[0].identity.slot=1u;break;
            case 5:panel.layout.selected_tab=0u;break;
            case 6:panel.layout.visible[MPP_CONTENT]=FALSE;break;
            default:document.vars.known=FALSE;break;
        }
        CHECK(!mcc_admit_input(&document,&countries,&panel,0u,NAV_RIGHT,last_input_tick,&intent) && !intent);
    }
    /* Queue admission remains500ms. Once admitted on this HWND, the two
     * independent typed proofs may exceed it; the physical deadline and
     * exact resident origin remain unchanged until the final callback. */
    for(unsigned delay=600u;delay<=900u;delay+=300u) {
        reset();serial=request(TRUE);DWORD physical=posted.map_content_key_tick,sent=posted.sent;
        CHECK(!mcc_validation_authorized(&posted));
        CHECK(mcc_validation_enter(&posted) && mcc_job.entry_phase==1);
        CHECK(!mcc_validation_enter(&posted)); /* no renewal while executing */
        binding_cost=surface_cost=state_cost=delay/6u;
        CHECK(state() && state() && ticks-sent==delay && mcc_validation_authorized(&posted));
        CHECK(posted.sent==sent && posted.map_content_key_tick==physical);
        CHECK(mcc_dispatched(&posted,ACT_MENU_DISPATCHED)==ACT_MAP_CONTENT_CATEGORY);
        mcc_validation_finish(&posted);
        CHECK(mcc_job.entry_phase==2 && !mcc_validation_authorized(&posted));
        CHECK(!mcc_validation_enter(&posted));
        CHECK(mcc_dispatched(&posted,ACT_MENU_DISPATCHED)==ACT_STATE_REJECTED);
        expanded=TRUE;++document.vars.generation;
        CHECK(mcc_result_current(&document,&countries,serial,&actual) && actual);
    }
    reset();request(TRUE);ticks+=499u;
    CHECK(mcc_validation_enter(&posted));ticks+=401u;
    CHECK(ticks-posted.sent==900u && mcc_validation_authorized(&posted) && state());
    reset();request(TRUE);ticks+=500u;
    CHECK(!mcc_validation_enter(&posted) && !mcc_job.entry_phase && !state() && !mcc_job.validated);
    /* A mailbox/origin mutation cannot use another request's admitted
     * marker. Wrong finish does not invalidate the rightful operation. */
    for(unsigned bad=0;bad<12u;++bad) {
        reset();request(TRUE);CHECK(mcc_validation_enter(&posted));ActivationRequest alien=posted;
        switch(bad) {
            case 0:++alien.token;break;case 1:++alien.sent;break;
            case 2:++alien.map_content_key_tick;break;case 3:++alien.map_content_intent;break;
            case 4:++alien.map_read_serial;break;case 5:alien.window=(HWND)2;break;
            case 6:++alien.thread;break;case 7:++alien.generation;break;
            case 8:alien.settings_action=TRUE;break;case 9:++alien.map_owner;break;
            case 10:++alien.map_game_lobby;break;default:alien.token=0;break;
        }
        CHECK(!mcc_validation_authorized(&alien));mcc_validation_finish(&alien);
        CHECK(mcc_job.entry_phase==1 && mcc_validation_authorized(&posted));
        CHECK(!mcc_validation_enter(&alien));
    }
    /* Losing current focus/generation or reaching the immutable physical
     * deadline revokes final authorization, even after valid queue entry. */
    for(unsigned bad=0;bad<5u;++bad) {
        reset();request(TRUE);CHECK(mcc_validation_enter(&posted));
        if(bad==0)focused=FALSE;
        if(bad==1)++pause_generation;
        if(bad==2)navigation_paused=1;
        if(bad==3)ticks=posted.map_content_key_tick+MCC_INPUT_LIFETIME;
        if(bad==4)modifiers=TRUE;
        CHECK(!mcc_validation_authorized(&posted) && !state() && !mcc_job.validated && !mcc_job.dispatched);
        mcc_validation_finish(&posted);CHECK(mcc_job.entry_phase==2);
    }
    reset();ticks=last_input_tick=UINT32_MAX-100u;request(TRUE);ticks+=499u;
    CHECK(mcc_validation_enter(&posted));ticks+=401u;CHECK(mcc_validation_authorized(&posted));
    ticks=posted.map_content_key_tick+MCC_INPUT_LIFETIME;CHECK(!mcc_validation_authorized(&posted));
    reset();ticks=last_input_tick=UINT32_MAX-100u;request(TRUE);ticks+=500u;
    CHECK(!mcc_validation_enter(&posted));
    printf("MAP_CONTENT_CATEGORY_ACTIVATION checks=%u PASS; granice aktora, bez gry\n",checks);return 0;
}

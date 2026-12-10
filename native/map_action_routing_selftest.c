/* Actual mp_menu_state routing, with counted family actors and no game.
 * The same numeric kind belongs to different flagged request families. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
enum {MP_INFO,MP_LIST,MP_BACK,MPP_RIGHT_PANEL=12};
typedef struct MpPathNode {uintptr_t address;} MpPathNode;
typedef struct NgSessionIdentity {uintptr_t handler;unsigned phase;} NgSessionIdentity;
typedef struct NgLobbyProof {NgSessionIdentity session;uintptr_t model,owner,layer,root,context,tool;unsigned modal_count;} NgLobbyProof;
typedef struct MapLayout {NgLobbyProof proof;MpPathNode path[MPP_RIGHT_PANEL];uintptr_t back,back_outer,tab,tab_outer,tab_caption,list;} MapLayout;
typedef struct MapDocument {MapLayout layout;struct {uintptr_t model;BOOL known,selected;}vars;BOOL loaded,list_known,list_visible;} MapDocument;
typedef struct Found {unsigned tool_dialog_count;struct {uintptr_t parent,address;}tool_dialogs[1];} Found;
typedef struct ActivationRequest {
    unsigned map_kind,entry_id;BOOL map_rules_control,map_rules_action,map_start_action,map_content_category_action,map_panel_action;
    BOOL menu_action,map_action,confirmed,map_list_visible,map_list_close_action;
    uintptr_t map_owner,map_model,map_handler,map_layer,map_root,map_context,map_back,map_tab,map_list,map_game_lobby;
    struct {uintptr_t ok_button;}tester;Found found;WCHAR label[128];
} ActivationRequest;
enum {ROUTE_MRE,ROUTE_MLE,ROUTE_MLS,ROUTE_MGR,ROUTE_MPS,ROUTE_MCC,ROUTE_MPT,ROUTE_MLC,ROUTE_COUNT};
static unsigned calls[ROUTE_COUNT],checks;
static BOOL route(unsigned family,uintptr_t *button) {++calls[family];*button=100u+family;return TRUE;}
#define ROUTE_ACTOR(name,family) static BOOL name(const ActivationRequest *r,uintptr_t *b,uintptr_t *c,uintptr_t *root,uintptr_t *s) { \
    (void)r;(void)c;(void)root;(void)s;return route(family,b);}
ROUTE_ACTOR(mre_menu_state,ROUTE_MRE)
ROUTE_ACTOR(mle_menu_state,ROUTE_MLE)
ROUTE_ACTOR(mls_menu_state,ROUTE_MLS)
ROUTE_ACTOR(mgr_menu_state,ROUTE_MGR)
ROUTE_ACTOR(mps_menu_state,ROUTE_MPS)
ROUTE_ACTOR(mcc_menu_state,ROUTE_MCC)
ROUTE_ACTOR(mpt_menu_state,ROUTE_MPT)
static BOOL mlc_menu_state(const ActivationRequest *r,uintptr_t *b,uintptr_t *c,uintptr_t *root,uintptr_t *s) {
    (void)c;(void)root;(void)s;++calls[ROUTE_MLC];
    if(!r->menu_action || !r->map_action || r->map_kind!=MP_LIST || r->map_rules_control ||
       r->map_rules_action || r->map_start_action || r->map_content_category_action || r->map_panel_action)return FALSE;
    *b=100u+ROUTE_MLC;return TRUE;
}
static BOOL mp_controls_snapshot(MapLayout *out){(void)out;return FALSE;}
static BOOL mp_button_binding(const MapLayout *l,unsigned k){(void)l;(void)k;return FALSE;}
static BOOL read_exact(uintptr_t a,void *b,SIZE_T n){(void)a;(void)b;(void)n;return FALSE;}
static BOOL object_name_is(uintptr_t a,const char *n){(void)a;(void)n;return FALSE;}
static BOOL mp_popup_ready(const NgLobbyProof *p){(void)p;return FALSE;}
static BOOL mp_list_popup_ready(const MapDocument *d){(void)d;return FALSE;}
static BOOL mcc_map_focus_allowed(const MapDocument *d,uintptr_t p){(void)d;(void)p;return FALSE;}
static BOOL discover_gui_dialogs_from_roots(Found *f){(void)f;return FALSE;}
static BOOL gui_roots_match_found(const Found *f){(void)f;return FALSE;}
static BOOL tool_dialogs_empty(const Found *f){(void)f;return FALSE;}
static BOOL mp_snapshot(MapDocument *d){(void)d;return FALSE;}
static BOOL post_activation(HMODULE self,ActivationRequest *r,DWORD t){(void)self;(void)r;(void)t;return FALSE;}
static BOOL ng_frontend_identity(void){return FALSE;}
static BOOL ng_session_identity(NgSessionIdentity *s){(void)s;return FALSE;}
#include "map_activation.inc"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#x);exit(1);}}while(0)
static void expect_route(unsigned kind,BOOL rules_control,unsigned expected) {
    ActivationRequest r={0};r.map_kind=kind;r.map_rules_control=rules_control;
    uintptr_t button=0,context=0,root=0,special=0;ZeroMemory(calls,sizeof(calls));
    CHECK(mp_menu_state(&r,&button,&context,&root,&special));CHECK(button==100u+expected);
    for(unsigned i=0;i<ROUTE_COUNT;++i)CHECK(calls[i]==(i==expected?1u:0u));
}
int main(void) {
    const unsigned shared_kinds[4]={101u,102u,201u,202u};
    for(unsigned i=0;i<4u;++i) {
        expect_route(shared_kinds[i],TRUE,ROUTE_MRE);
        expect_route(shared_kinds[i],FALSE,i<2u?ROUTE_MLE:ROUTE_MLS);
    }
    expect_route(100u,FALSE,ROUTE_MLE);expect_route(200u,FALSE,ROUTE_MLS);expect_route(204u,FALSE,ROUTE_MLS);
    ActivationRequest r={.map_kind=0u,.map_rules_action=TRUE};uintptr_t b=0,c=0,root=0,s=0;
    ZeroMemory(calls,sizeof(calls));CHECK(mp_menu_state(&r,&b,&c,&root,&s) && calls[ROUTE_MGR]==1u);
    r.map_rules_action=FALSE;r.map_kind=MP_INFO;ZeroMemory(calls,sizeof(calls));CHECK(!mp_menu_state(&r,&b,&c,&root,&s));
    for(unsigned i=0;i<ROUTE_COUNT;++i)CHECK(!calls[i]);
    r=(ActivationRequest){0};r.map_list_close_action=TRUE;r.map_kind=MP_LIST;r.menu_action=r.map_action=TRUE;
    ZeroMemory(calls,sizeof(calls));CHECK(mp_menu_state(&r,&b,&c,&root,&s) && calls[ROUTE_MLC]==1u);
    for(unsigned i=0;i<ROUTE_COUNT;++i)CHECK(calls[i]==(i==ROUTE_MLC?1u:0u));
    for(unsigned i=0;i<4u;++i) {
        r.map_kind=shared_kinds[i];r.map_rules_control=TRUE;ZeroMemory(calls,sizeof(calls));
        CHECK(!mp_menu_state(&r,&b,&c,&root,&s));
        for(unsigned j=0;j<ROUTE_COUNT;++j)CHECK(calls[j]==(j==ROUTE_MLC?1u:0u));
    }
    printf("map_action_routing_selftest: %u checks PASS; native_calls=0 game_start=0\n",checks);return 0;
}

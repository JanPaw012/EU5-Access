/* Reuse the previously checked synthetic lobby services. The production
 * resident edit actor, request gates and ACK below remain unmodified.
 * No game, native button events, rule mutations or HWND hook. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#define EU5ACCESS_RULES_FULL_UI 1
struct MapDocument;struct MgrView;
static BOOL mre_surface(const struct MapDocument *,const struct MgrView *,uintptr_t);
static uintptr_t rules_fixture_focus;
static BOOL mgr_view_busy;
#define main mgr_fixture_previous_main
#include "map_rules_activation_selftest.c"
#undef main
enum {MRE_TAB=1,MRE_PREVIOUS,MRE_NEXT,MGR_OPEN=2};
typedef struct MrcRoot {
    MgrView view;struct {uintptr_t array;int count;} model;
    unsigned page_index;BOOL loaded;
} MrcRoot;
typedef struct MrcItem {
    uintptr_t model,rule,setting;struct {uintptr_t array;int count,capacity;}choices;
    uintptr_t choice[4];unsigned index,position,choice_index;WCHAR value[32];BOOL loaded;
} MrcItem;
typedef struct MrcDocument {MrcRoot root;MrcItem item[3];unsigned count;BOOL loaded;} MrcDocument;
typedef struct MrbBinding {uintptr_t button;unsigned kind,target,stamp;} MrbBinding;
static MrcDocument rules;
static BOOL catalogue_ok,control_ok;
static volatile LONG navigation_paused;
static BOOL mrc_root_sample(const MapDocument *map,MrcRoot *out) {
    if(!catalogue_ok || !map || memcmp(map,&live,sizeof(live)))return FALSE;
    *out=rules.root;out->view=live_view;return TRUE;
}
static BOOL mrc_snapshot(const MapDocument *map,MrcDocument *out) {
    if(!catalogue_ok || !map || memcmp(map,&live,sizeof(live)))return FALSE;
    *out=rules;out->root.view=live_view;return TRUE;
}
static BOOL mrc_root_identity(const MrcRoot *a,const MrcRoot *b) {
    return a->loaded && b->loaded && mgr_view_same_identity(&a->view,&b->view) && a->model.count==b->model.count;
}
static BOOL mrc_item_current(const MrcRoot *root,const MrcItem *expected,MrcItem *out) {
    if(!catalogue_ok || !root || !expected || !out || expected->index>=rules.count)return FALSE;
    *out=rules.item[expected->index];out->position=expected->position;
    return out->model==expected->model && out->rule==expected->rule;
}
static BOOL mrb_binding(const MrcRoot *root,const MrcItem *item,unsigned kind,unsigned target,MrbBinding *out) {
    if(!control_ok || !root || !root->loaded || (kind==MRE_TAB?target>=3u:!item || !item->loaded))return FALSE;
    *out=(MrbBinding){buttons[0].button,kind,target,1};return TRUE;
}
#include "map_rules_edit_activation.inc"
static void edit_reset(void) {
    reset();(void)open_request();pending=FALSE;live_view.state=2;live.vars.selected=TRUE;live.list_visible=FALSE;
    ZeroMemory(&mre_job,sizeof(mre_job));ZeroMemory(&rules,sizeof(rules));mre_serial=0;navigation_paused=0;
    rules.loaded=TRUE;rules.count=3;rules.root.loaded=TRUE;rules.root.view=live_view;rules.root.model.array=0x61000;rules.root.model.count=3;
    for(unsigned i=0;i<3u;++i) {
        MrcItem *item=&rules.item[i];item->index=item->position=i;item->loaded=TRUE;
        item->model=0x61000+i*16u;item->rule=0x62000+i*256u;
        item->choices.array=0x63000+i*128u;item->choices.count=item->choices.capacity=3;
        for(unsigned j=0;j<3u;++j)item->choice[j]=0x64000+i*256u+j*32u;
        item->choice_index=1;item->setting=item->choice[1];wcscpy(item->value,L"Obecna");
    }
    catalogue_ok=control_ok=TRUE;rules_fixture_focus=0;
}
static BOOL edit_actor(const ActivationRequest *r) {
    uintptr_t b=0,c=0,root=0,tip=0;
    return mre_menu_state(r,&b,&c,&root,&tip) && b==buttons[0].button && c==live_view.context &&
        root==live_view.root && tip==special;
}
static ULONG_PTR edit_request(unsigned kind) {
    ULONG_PTR token=0;
    CHECK(request_mre_action(NULL,mgr_job.serial,&rules.root,kind==MRE_TAB?NULL:&rules.item[0],kind,2,&token));
    CHECK(token && token==mre_job.serial && posted.map_rules_control && !posted.map_rules_action);
    return token;
}
static void test_edit_actor_gates(void) {
    edit_reset();(void)edit_request(MRE_NEXT);CHECK(edit_actor(&posted));CHECK(!mgr_menu_state(&posted,NULL,NULL,NULL,NULL));
    const BOOL *unused=NULL;(void)unused;
    for(unsigned failure=0;failure<15;++failure) {
        ActivationRequest bad=posted;
        switch(failure) {
            case 0:bad.map_rules_control=FALSE;break;case 1:bad.menu_action=FALSE;break;
            case 2:bad.map_action=FALSE;break;case 3:bad.map_rules_action=TRUE;break;
            case 4:bad.map_read_action=TRUE;break;case 5:bad.map_overview_read=TRUE;break;
            case 6:bad.map_start_action=TRUE;break;case 7:bad.map_select_action=TRUE;break;
            case 8:bad.map_panel_action=TRUE;break;case 9:bad.map_content_category_action=TRUE;break;
            case 10:++bad.map_read_serial;break;case 11:++bad.entry_id;break;
            case 12:bad.confirmed=FALSE;break;case 13:++bad.map_owner;break;default:++bad.generation;break;
        }
        CHECK(!edit_actor(&bad));
    }
    CHECK(edit_actor(&posted));++rules.item[0].setting;CHECK(!edit_actor(&posted));--rules.item[0].setting;
    ++country;CHECK(!edit_actor(&posted));--country;
    ++rules.root.page_index;CHECK(!edit_actor(&posted));--rules.root.page_index;
    ++rules.root.model.array;CHECK(!edit_actor(&posted));--rules.root.model.array;
    control_ok=FALSE;CHECK(!edit_actor(&posted));control_ok=TRUE;
    catalogue_ok=FALSE;CHECK(!edit_actor(&posted));catalogue_ok=TRUE;
    modifiers=TRUE;CHECK(!edit_actor(&posted));modifiers=FALSE;
    navigation_paused=1;CHECK(!edit_actor(&posted));navigation_paused=0;
    CHECK(edit_actor(&posted));
}
static void test_edit_ack(void) {
    for(unsigned kind=MRE_PREVIOUS;kind<=MRE_NEXT;++kind) {
        edit_reset();ULONG_PTR token=edit_request(kind);pending=FALSE;MrcDocument out={0};
        CHECK(!mre_ack(token,&out));unsigned expected=kind==MRE_PREVIOUS?0u:2u;
        rules.item[0].choice_index=expected;rules.item[0].setting=rules.item[0].choice[expected];
        CHECK(!mre_ack(token,&out));wcscpy(rules.item[0].value,L"Nowa");CHECK(mre_ack(token,&out));
        CHECK(!mre_ack(0,&out) && !mre_ack(token+1u,&out));
        ++rules.item[0].choice[1];CHECK(!mre_ack(token,&out));--rules.item[0].choice[1];
        ++rules.item[0].model;CHECK(!mre_ack(token,&out));--rules.item[0].model;
        ++rules.root.page_index;CHECK(!mre_ack(token,&out));--rules.root.page_index;
        ++selection.fullref;CHECK(!mre_ack(token,&out));--selection.fullref;CHECK(mre_ack(token,&out));
    }
    edit_reset();ULONG_PTR token=edit_request(MRE_TAB);pending=FALSE;MrcDocument out={0};
    CHECK(!mre_ack(token,&out));rules.root.page_index=2;CHECK(mre_ack(token,&out));
    ++live_view.controller;CHECK(!mre_ack(token,&out));--live_view.controller;
}
static void test_edit_cycle_edges(void) {
    /* Explicit first/last destinations from the reviewed native Prev/Next
     * contract. Do not calculate a second copy of the production modulo. */
    static const struct {unsigned kind,before,after;} edges[]={
        {MRE_PREVIOUS,0u,2u},{MRE_NEXT,2u,0u}
    };
    for(unsigned e=0;e<sizeof(edges)/sizeof(edges[0]);++e) {
        edit_reset();MrcItem *item=&rules.item[0];
        item->choice_index=edges[e].before;item->setting=item->choice[edges[e].before];
        ULONG_PTR token=edit_request(edges[e].kind);pending=FALSE;MrcDocument out={0};
        CHECK(!mre_ack(token,&out));
        wcscpy(rules.item[1].value,L"Inna reguła");CHECK(!mre_ack(token,&out));
        /* A fresh-looking caption alone is not evidence of the requested
         * model transition, nor is a changed index without its exact pointer. */
        wcscpy(item->value,L"Nowy wariant");CHECK(!mre_ack(token,&out));
        item->choice_index=edges[e].after;CHECK(!mre_ack(token,&out));
        item->setting=item->choice[edges[e].after];wcscpy(item->value,L"Obecna");
        CHECK(!mre_ack(token,&out));
        wcscpy(item->value,L"Nowy wariant");CHECK(mre_ack(token,&out));
        CHECK(out.item[0].choice_index==edges[e].after &&
              out.item[0].setting==mre_job.item.choice[edges[e].after] &&
              !wcscmp(out.item[0].value,L"Nowy wariant"));
        item->choice_index=edges[e].before;CHECK(!mre_ack(token,&out));
        item->choice_index=edges[e].after;
        item->setting=item->choice[1];CHECK(!mre_ack(token,&out));
        item->setting=item->choice[edges[e].after];
        ++item->model;CHECK(!mre_ack(token,&out));--item->model;
        ++item->rule;CHECK(!mre_ack(token,&out));--item->rule;
        ++item->choice[1];CHECK(!mre_ack(token,&out));--item->choice[1];
        --item->choices.count;CHECK(!mre_ack(token,&out));++item->choices.count;
        CHECK(mre_ack(token,&out));
    }
    /* This fixture substitutes the button binder, so a synthetic request
     * here is not proof that a single-choice native control can activate.
     * Exercise the independent production ACK refusal; the real binder and
     * presentation controller also refuse a one-choice change before post. */
    edit_reset();rules.item[0].choices.count=rules.item[0].choices.capacity=1;
    rules.item[0].choice_index=0u;rules.item[0].setting=rules.item[0].choice[0];
    ULONG_PTR token=edit_request(MRE_NEXT);pending=FALSE;MrcDocument out={0};
    CHECK(!mre_ack(token,&out));wcscpy(rules.item[0].value,L"Zmieniony podpis");
    CHECK(!mre_ack(token,&out));
}
static void test_edit_refusal_and_lifetime(void) {
    edit_reset();ULONG_PTR token=0;control_ok=FALSE;
    CHECK(!request_mre_action(NULL,mgr_job.serial,&rules.root,&rules.item[0],MRE_NEXT,0,&token));
    CHECK(!mre_job.serial);control_ok=TRUE;post_ok=FALSE;
    CHECK(!request_mre_action(NULL,mgr_job.serial,&rules.root,&rules.item[0],MRE_NEXT,0,&token));CHECK(!mre_job.serial);
    post_ok=TRUE;token=edit_request(MRE_NEXT);MreJob pin=mre_job;
    CHECK(!request_mre_action(NULL,mgr_job.serial,&rules.root,&rules.item[0],MRE_PREVIOUS,0,&token));CHECK(!memcmp(&pin,&mre_job,sizeof(pin)));
    ZeroMemory(&rules.root,sizeof(rules.root));CHECK(mre_job.root.loaded && mre_job.item.loaded);
}
static void test_bound_focus_and_return(void) {
    edit_reset();(void)edit_request(MRE_NEXT);pending=FALSE;ULONG_PTR owner=mgr_job.serial;
    rules_fixture_focus=buttons[0].button;CHECK(mgr_current_state(owner)==2u);
    control_ok=FALSE;CHECK(!mgr_current_state(owner));control_ok=TRUE;
    rules_fixture_focus=0x99000u;CHECK(!mgr_current_state(owner));rules_fixture_focus=buttons[0].button;
    ULONG_PTR close=0;CHECK(request_mgr_action(NULL,NULL,TRUE,&close));CHECK(mgr_job.family==owner && close!=owner);
    CHECK(actor_ready(&posted));CHECK(mre_job.owner==owner && mgr_job.serial==close);
    ++mgr_job.family;CHECK(!actor_ready(&posted));--mgr_job.family;CHECK(actor_ready(&posted));
}
int main(void) {
    test_edit_actor_gates();test_edit_ack();test_edit_cycle_edges();test_edit_refusal_and_lifetime();test_bound_focus_and_return();
    printf("map_rules_edit_activation: %u checks, %u failures\n",checks,failures);return failures?1:0;
}

/* Production open/close request/actor/ACK on bounded synthetic services.
 * Exact source/RDS/modal classification and binder have separate fixtures;
 * this adapter is not a live HWND/source proof. No native event is invoked. */
#define MRP_ACTOR_FIXTURE_NO_MAIN 1
#include "map_rules_panel_activation_selftest.c"
#undef MRP_ACTOR_FIXTURE_NO_MAIN
#define MRC_PRESET_LIMIT 128u
typedef struct MgrNode {uintptr_t widget;} MgrNode;
#include "map_rules_preset_types.h"
typedef struct MrwBinding {uintptr_t button;unsigned stamp;BOOL enabled;} MrwBinding;
typedef struct MrwSource {
    MapDocument map;MrcRoot root;MrwLayout layout;MrpModelState model;
    LoadGameVector presets;uintptr_t preset[MRC_PRESET_LIMIT];BOOL loaded;
} MrwSource;
static MrwSource mrw_live_fixture;
static BOOL mrw_source_ok,mrw_surface_ok,mrw_binding_ok,mrw_source_busy;
static unsigned mrw_reads,mrw_metadata,mrw_checks,mrw_failures;
static BOOL mrw_layout_identity(const MrwLayout *a,const MrwLayout *b) {
    return a && b && a->loaded && b->loaded && mgr_view_same_identity(&a->view,&b->view) &&
        !memcmp(a->node,b->node,sizeof(a->node));
}
static BOOL mrw_layout_snapshot(const MgrView *v,MrwLayout *out) {
    if(!v || !out || !mrw_source_ok || !mgr_view_same_identity(v,&live_view))return FALSE;
    *out=mrw_live_fixture.layout;return TRUE;
}
static BOOL mrw_read(ULONG_PTR owner,const MapDocument *anchor,const MrwLayout *expected,MrwSource *out) {
    ++mrw_reads;MrwSource s=mrw_live_fixture;
    if(!out)return FALSE;SecureZeroMemory(out,sizeof(*out));
    mgr_view_busy=mrw_source_busy;if(mrw_source_busy)return FALSE;
    if(!mrw_source_ok || !owner || owner!=mgr_job.serial || !foreground || navigation_paused ||
       !anchor || !mgr_owner_matches(anchor,&live) || (expected && !mrw_layout_identity(expected,&s.layout)))return FALSE;
    s.map=live;s.root=panel_root;s.root.view=live_view;
    s.layout.view=live_view;
    if(!mgr_job_identity(&s.map,&s.root.view) || !mrp_model_sample(&s.root,&s.model))return FALSE;
    s.layout.shown=s.model.preset_window;s.loaded=TRUE;*out=s;return TRUE;
}
static BOOL mrw_source_equal(const MrwSource *a,const MrwSource *b) {
    return a && b && a->loaded && b->loaded && !memcmp(a,b,sizeof(*a));
}
static BOOL mrw_surface(const MrwSource *s,uintptr_t button) {
    return mrw_surface_ok && s && s->loaded && s->layout.shown &&
        button==s->layout.node[MRW_CLOSE_BUTTON].widget;
}
static BOOL mrw_binding(const MrwLayout *l,unsigned kind,MrwBinding *out) {
    if(!mrw_binding_ok || !l || !l->loaded || !l->shown || kind!=MRW_CLOSE)return FALSE;
    *out=(MrwBinding){l->node[MRW_CLOSE_BUTTON].widget,mrw_metadata,panel_enabled};return TRUE;
}
#include "map_rules_preset_activation.inc"
#undef CHECK
#define CHECK(x) do{++mrw_checks;if(!(x)){++mrw_failures;printf("FAIL line=%u: %s\n",__LINE__,#x);}}while(0)
static void mrw_fixture_reset(void) {
    if(mrw_job){mrw_free(mrw_job);mrw_job=NULL;}pfa_reset();
    ZeroMemory(&mrw_live_fixture,sizeof(mrw_live_fixture));mrw_reads=mrw_metadata=0;
    mrw_source_ok=mrw_surface_ok=mrw_binding_ok=TRUE;
    mrw_source_busy=FALSE;
    mrw_live_fixture.map=live;mrw_live_fixture.root=panel_root;
    mrw_live_fixture.layout.view=live_view;mrw_live_fixture.layout.loaded=TRUE;
    mrw_live_fixture.layout.node[MRW_WINDOW].widget=0x15000u;
    /* Existing surface service admits exactly the two measured buttons. */
    mrw_live_fixture.layout.node[MRW_CLOSE_BUTTON].widget=buttons[1].button;
    mrw_live_fixture.loaded=TRUE;
    CHECK(mrw_read(mgr_job.serial,&live,NULL,&mrw_live_fixture));
}
static BOOL mrw_actor(void) {
    uintptr_t button=0,context=0,root=0,tip=0;
    return mrw_menu_state(&posted,&button,&context,&root,&tip) &&
        button==posted.tester.ok_button && context==live_view.context && root==live_view.root && tip==special;
}
static BOOL mrw_open_request(ULONG_PTR *serial) {
    return request_mrw_action(NULL,mgr_job.serial,&mrw_live_fixture,MRW_OPEN,serial);
}
static void mrw_set_open(BOOL value) {
    unsigned char byte=value?1u:0u;memcpy(panel_controller+0xE0u,&byte,1u);
    mrw_live_fixture.layout.shown=byte;mrw_live_fixture.model.preset_window=byte;
}
static BOOL mrw_admission_never(void *opaque) {(void)opaque;return FALSE;}
int main(void) {
    MrwSource *after=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*after));
    if(!after)return 2;ULONG_PTR serial=0;
    mrw_fixture_reset();unsigned prior=posts;
    CHECK(mrw_open_request(&serial) && posts==prior+1u && serial && mrw_actor());
    CHECK(!mrw_ack(serial,after)); /* Dispatch/unchanged shown is not ACK. */
    pending=FALSE;CHECK(!mrw_ack(serial,after));mrw_set_open(TRUE);
    CHECK(mrw_ack(serial,after) && after->layout.shown);
    mrw_live_fixture=*after;
    CHECK(!mrw_ack(serial+1u,after)); /* Refusal deliberately clears ONLY output. */
    CHECK(request_mrw_action(NULL,mgr_job.serial,&mrw_live_fixture,MRW_CLOSE,&serial) && mrw_actor());
    pending=FALSE;CHECK(!mrw_ack(serial,after));mrw_set_open(FALSE);
    CHECK(mrw_ack(serial,after) && !after->layout.shown);
    uintptr_t focus=0;CHECK(mrw_focus_current(&panel_root,&focus) && focus==buttons[1].button);
    mrw_set_open(TRUE);CHECK(!mrw_focus_current(&panel_root,&focus));
    /* Same source, wrong exact event/typed identity/freshness cannot dispatch. */
    mrw_fixture_reset();CHECK(mrw_open_request(&serial));++metadata_stamp;CHECK(!mrw_actor());
    mrw_fixture_reset();CHECK(mrw_open_request(&serial));++generation;CHECK(!mrw_actor());
    mrw_fixture_reset();CHECK(mrw_open_request(&serial));fixture_tick=posted.sent+500u;CHECK(!mrw_actor());
    mrw_fixture_reset();CHECK(mrw_open_request(&serial));foreground=FALSE;CHECK(!mrw_actor());
    mrw_fixture_reset();CHECK(mrw_open_request(&serial));navigation_paused=1;CHECK(!mrw_actor());
    mrw_fixture_reset();CHECK(mrw_open_request(&serial));++selection.fullref;CHECK(!mrw_actor());
    mrw_fixture_reset();CHECK(mrw_open_request(&serial));++country;CHECK(!mrw_actor());
    mrw_fixture_reset();CHECK(mrw_open_request(&serial));++live_view.controller;CHECK(!mrw_actor());
    mrw_fixture_reset();CHECK(mrw_open_request(&serial));surface=FALSE;CHECK(!mrw_actor());
    mrw_fixture_reset();CHECK(mrw_open_request(&serial));posted.confirmed=TRUE;CHECK(!mrw_actor());
    mrw_fixture_reset();CHECK(mrw_open_request(&serial));posted.map_start_action=TRUE;CHECK(!mrw_actor());
    mrw_fixture_reset();CHECK(mrw_open_request(&serial));panel_enabled=FALSE;CHECK(!mrw_actor());
    mrw_fixture_reset();CHECK(mrw_open_request(&serial));mrw_source_ok=FALSE;CHECK(!mrw_actor());
    /* Opening/closing preserve EVERY numeric rule, ironman, selected preset,
     * page, collection and country. Visibility alone never proves success. */
    for(unsigned mutation=0;mutation<6u;++mutation) {
        mrw_fixture_reset();CHECK(mrw_open_request(&serial));pending=FALSE;mrw_set_open(TRUE);
        if(mutation==0u)panel_pairs[1][1]=panel_choices[1][1];
        if(mutation==1u)panel_controller[0x70u]=1u;
        if(mutation==2u){int32_t selected=0;memcpy(panel_controller+0xC0u,&selected,4);}
        if(mutation==3u)++panel_root.page_index;
        if(mutation==4u)++mrw_live_fixture.presets.capacity;
        if(mutation==5u)mrw_surface_ok=FALSE;
        CHECK(!mrw_ack(serial,after));
    }
    mrw_fixture_reset();CHECK(!request_mrw_action(NULL,mgr_job.serial,&mrw_live_fixture,MRW_SAVE,&serial));
    CHECK(!request_mrw_action(NULL,mgr_job.serial,&mrw_live_fixture,MRW_OVERWRITE,&serial));
    CHECK(!request_mrw_action(NULL,mgr_job.serial,&mrw_live_fixture,MRW_DELETE_NAME,&serial));
    mrw_fixture_reset();post_ok=FALSE;MreJob old=mre_job;
    CHECK(!mrw_open_request(&serial) && !mrw_job && !memcmp(&old,&mre_job,sizeof(old)));
    /* Only a failed pure source read can report BUSY. Once a post is
     * attempted, a refusal never carries the waitable classification. */
    mrw_fixture_reset();unsigned stage=0;prior=post_attempts;mrw_source_busy=TRUE;
    CHECK(mrw_admit_action(NULL,mgr_job.serial,&mrw_live_fixture,MRW_OPEN,&serial,&stage,NULL,NULL)==MRW_ADMIT_BUSY);
    CHECK(stage==MRW_ADMIT_SOURCE && post_attempts==prior && !mrw_job);
    mrw_source_busy=FALSE;mrw_source_ok=FALSE;
    CHECK(mrw_admit_action(NULL,mgr_job.serial,&mrw_live_fixture,MRW_OPEN,&serial,&stage,NULL,NULL)==MRW_ADMIT_REFUSED);
    CHECK(stage==MRW_ADMIT_SOURCE && post_attempts==prior && !mrw_job);
    mrw_fixture_reset();prior=post_attempts;
    CHECK(mrw_admit_action(NULL,mgr_job.serial,&mrw_live_fixture,MRW_OPEN,&serial,&stage,mrw_admission_never,NULL)==MRW_ADMIT_REFUSED);
    CHECK(stage==MRW_ADMIT_INTENT && post_attempts==prior && !mrw_job);
    post_ok=FALSE;
    CHECK(mrw_admit_action(NULL,mgr_job.serial,&mrw_live_fixture,MRW_OPEN,&serial,&stage,NULL,NULL)==MRW_ADMIT_REFUSED);
    CHECK(stage==MRW_ADMIT_POST && post_attempts==prior+1u && !mrw_job);
    if(mrw_job){mrw_free(mrw_job);mrw_job=NULL;}
    SecureZeroMemory(after,sizeof(*after));HeapFree(GetProcessHeap(),0,after);
    printf("map_rules_preset_activation_selftest checks=%u failures=%u\n",mrw_checks+checks,mrw_failures+failures);
    return mrw_failures || failures?1:0;
}

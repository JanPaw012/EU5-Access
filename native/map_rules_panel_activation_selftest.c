/* Production panel actor/default helper on synthetic controller services and
 * real own-process numeric model buffers. No EU5, hook, button dispatch,
 * actual native default getter, private data or user files. */
#define main panel_fixture_old_main
#include "map_rules_activation_selftest.c"
#undef main
#define MRC_RULE_LIMIT 128u
#define MRC_CHOICE_LIMIT 128u
enum {MGR_OPEN=2,MRC_IRONMAN=0,MRP_IRONMAN=1,MRP_RESET,MRP_OPEN_PRESET_MANAGER,MRP_DELETE_PRESET};
typedef struct LoadGameVector {uintptr_t array;int32_t capacity,count;} LoadGameVector;
typedef struct MrcRoot {MgrView view;LoadGameVector model;unsigned page_index,stamp;BOOL loaded;} MrcRoot;
typedef struct MrcItem {unsigned index;uintptr_t rule,setting;} MrcItem;
typedef struct MrcDocument {MrcRoot root;MrcItem item[3];unsigned count;BOOL loaded;} MrcDocument;
typedef struct MrcPanelItem {unsigned kind;WCHAR name[32],value[32];} MrcPanelItem;
typedef struct MrcPanel {MrcPanelItem item[2];unsigned count;BOOL loaded;} MrcPanel;
typedef struct MrpBinding {uintptr_t button,controller;unsigned kind,stamp;BOOL enabled;} MrpBinding;
typedef struct MreJob {MapDocument map;MrcRoot root;ULONG_PTR serial,owner;unsigned kind;} MreJob;
static MreJob mre_job;static ULONG_PTR mre_serial;
enum {MRE_READ_UNCONFIRMED=1,MRE_READ_BUSY};
static unsigned mre_read_failure;static BOOL mgr_view_busy,exact_verified;
static volatile LONG navigation_paused,activation_disabled;
static _Alignas(8) unsigned char panel_controller[0x100],panel_rule[3][0x80],panel_setting[3][3][8];
static uintptr_t panel_pairs[3][2],panel_choices[3][3];
static MrcRoot panel_root;static MrcPanel panel_content;
static unsigned native_calls,live_calls,scope_finishes,scope_depth,getter_mode,source_mode,metadata_stamp;
static BOOL panel_source_ok,panel_enabled,panel_document_ok,panel_scope_valid;
static BOOL pfa_read(uintptr_t at,void *out,SIZE_T bytes) {
    if((at>=(uintptr_t)panel_controller && at+bytes<=(uintptr_t)panel_controller+sizeof(panel_controller)) ||
       (at>=(uintptr_t)panel_rule && at+bytes<=(uintptr_t)panel_rule+sizeof(panel_rule)) ||
       (at>=(uintptr_t)panel_pairs && at+bytes<=(uintptr_t)panel_pairs+sizeof(panel_pairs)) ||
       (at>=(uintptr_t)panel_choices && at+bytes<=(uintptr_t)panel_choices+sizeof(panel_choices))) {
        SIZE_T got=0;return ReadProcessMemory(GetCurrentProcess(),(const void *)at,out,bytes,&got) && got==bytes;
    }
    return read_exact(at,out,bytes); /* Existing fixture's numeric context.E0 only. */
}
#define read_exact pfa_read
static BOOL ld_vector(uintptr_t at,unsigned limit,unsigned stride,LoadGameVector *out) {
    LoadGameVector a={0},b={0};
    if(!read_exact(at,&a,sizeof(a)) || !read_exact(at,&b,sizeof(b)) || memcmp(&a,&b,sizeof(a)) ||
       a.count<0 || (unsigned)a.count>limit || a.capacity<a.count || a.capacity>4096 ||
       (a.count && (!ld_pointer(a.array) || a.array>UINTPTR_MAX-(uintptr_t)a.count*stride)))return FALSE;
    *out=a;return TRUE;
}
static BOOL pfa_root(const MapDocument *map,MrcRoot *out) {
    if(!panel_source_ok || !map || memcmp(map,&live,sizeof(live)))return FALSE;
    *out=panel_root;out->view=live_view;
    if(source_mode==1u && native_calls)++out->stamp;
    if(source_mode==2u && native_calls>=6u)++out->stamp;
    return TRUE;
}
static BOOL mrc_root_identity(const MrcRoot *a,const MrcRoot *b) {
    return a && b && a->loaded && b->loaded && mgr_view_same_identity(&a->view,&b->view) &&
        !memcmp(&a->model,&b->model,sizeof(a->model));
}
static BOOL mre_root_current(const MrcRoot *a,const MrcRoot *b) {
    MrcRoot first=*a,second=*b;first.view.frame=second.view.frame;return !memcmp(&first,&second,sizeof(first));
}
static BOOL mre_surface(const MapDocument *map,const MgrView *view,uintptr_t button) {
    return surface && map && view && !memcmp(map,&live,sizeof(live)) &&
        mgr_view_same_identity(view,&live_view) && (button==buttons[0].button || button==buttons[1].button);
}
static BOOL mre_live(ULONG_PTR owner,MapDocument *map,MrcRoot *out) {
    ++live_calls;
    return owner && owner==mgr_job.serial && foreground && !navigation_paused &&
        mp_snapshot(map) && pfa_root(map,out) && mgr_job_identity(map,&out->view) &&
        mre_surface(map,&out->view,buttons[1].button);
}
static BOOL mrc_panel_snapshot(const MrcRoot *r,MrcPanel *out) {
    if(!panel_source_ok || !r || !r->loaded)return FALSE;*out=panel_content;return TRUE;
}
static BOOL mre_document(ULONG_PTR owner,MrcDocument *out) {
    MapDocument map={0};MrcRoot root={0};
    if(!panel_document_ok || !out || !mre_live(owner,&map,&root))return FALSE;
    out->root=root;out->count=3u;out->loaded=TRUE;
    for(unsigned i=0;i<3u;++i)out->item[i]=(MrcItem){i,panel_pairs[i][0],panel_pairs[i][1]};
    return TRUE;
}
static BOOL mrp_binding(const MrcRoot *r,unsigned kind,MrpBinding *out) {
    if(!binding_ok || !r || !r->loaded || kind<MRP_IRONMAN || kind>MRP_DELETE_PRESET)return FALSE;
    *out=(MrpBinding){buttons[0].button,r->view.controller,kind,metadata_stamp,panel_enabled};return TRUE;
}
#include "map_rules_panel_state.inc"
/* This models only the scope owner/finalization call boundary. The actual
 * range cache/mutation algorithm has independent production RDS fixtures. */
#define EU5ACCESS_READ_DEPENDENCY_SCOPE 1
typedef struct RdsScope {unsigned cookie;} RdsScope;
static RdsScope panel_scope;static struct {unsigned reason;} rds_last;
static RdsScope *rds_begin(void){if(scope_depth)return NULL;scope_depth=1u;return &panel_scope;}
static BOOL mrr_finish(RdsScope *scope,BOOL valid,uintptr_t context) {
    CHECK(scope==&panel_scope && scope_depth==1u && context==live_view.context);
    scope_depth=0u;scope_finishes+=2u;rds_last.reason=panel_scope_valid?0u:6u;
    if(!panel_scope_valid)mgr_view_busy=TRUE;
    return valid && panel_scope_valid;
}
static unsigned activation_freshness_reason(const ActivationRequest *r) {
    if(!r || !activation_window_ready(r->window,r->thread) || modifiers || navigation_paused || activation_disabled)return 1u;
    if(r->generation!=generation)return 4u;
    return fixture_tick-r->sent>=500u?5u:0u;
}
static BOOL pfa_name_ready(LONG expected){return mp_country_name_thread_ready(expected) && !navigation_paused && !activation_disabled;}
#define mp_country_name_thread_ready pfa_name_ready
static uintptr_t pfa_default(uintptr_t rule) {
    ++native_calls;CHECK(!scope_depth);
    unsigned index=3u;for(unsigned i=0;i<3u;++i)if(rule==(uintptr_t)panel_rule[i])index=i;
    CHECK(index<3u);if(index==3u)return 0;
    if(getter_mode==1u)RaiseException(EXCEPTION_ACCESS_VIOLATION,0,0,NULL);
    if(getter_mode==2u)fixture_tick=posted.sent+500u;
    if(getter_mode==3u && native_calls==1u)panel_pairs[index][1]=panel_choices[index][1];
    if(getter_mode==4u && native_calls==6u)panel_pairs[index][1]=panel_choices[index][1];
    if(getter_mode==5u)++live_view.frame;
    if(getter_mode==6u)++generation;
    if(getter_mode==7u)foreground=FALSE;
    if(getter_mode==8u)return panel_choices[index][native_calls&1u?1u:2u];
    return panel_choices[index][2]; /* Borrowed default deliberately is not first. */
}
#undef GetModuleHandleW
#define GetModuleHandleW(x) ((HMODULE)((uintptr_t)&pfa_default-0x1E425C0u))
static BOOL ok_game_code(uintptr_t at){return exact_verified && at==(uintptr_t)&pfa_default;}
#include "map_rules_panel_activation.inc"
static void pfa_vector(void *at,uintptr_t array,unsigned count){LoadGameVector v={array,(int32_t)count,(int32_t)count};memcpy(at,&v,sizeof(v));}
static void pfa_reset(void) {
    if(mrp_job){mrp_free(mrp_job);mrp_job=NULL;}
    reset();ZeroMemory(&mre_job,sizeof(mre_job));mre_serial=0;navigation_paused=activation_disabled=0;
    ZeroMemory(panel_controller,sizeof(panel_controller));ZeroMemory(panel_rule,sizeof(panel_rule));
    ZeroMemory(panel_pairs,sizeof(panel_pairs));ZeroMemory(panel_choices,sizeof(panel_choices));ZeroMemory(&panel_root,sizeof(panel_root));
    ZeroMemory(&panel_content,sizeof(panel_content));
    for(unsigned i=0;i<3u;++i) {
        for(unsigned j=0;j<3u;++j)panel_choices[i][j]=(uintptr_t)panel_setting[i][j];
        panel_pairs[i][0]=(uintptr_t)panel_rule[i];panel_pairs[i][1]=panel_choices[i][0];
        pfa_vector(panel_rule[i]+0x30u,(uintptr_t)panel_choices[i],3u);
    }
    pfa_vector(panel_controller+0x58u,(uintptr_t)panel_pairs,3u);int32_t selected=-1;memcpy(panel_controller+0xC0u,&selected,4);
    live_view.controller=(uintptr_t)panel_controller;
    (void)open_request();pending=FALSE;live_view.state=MGR_OPEN;live.vars.selected=TRUE;
    panel_root.loaded=TRUE;panel_root.view=live_view;memcpy(&panel_root.model,panel_controller+0x58u,sizeof(panel_root.model));
    panel_content.loaded=TRUE;panel_content.count=1u;panel_content.item[0].kind=MRC_IRONMAN;
    wcscpy(panel_content.item[0].name,L"Ironman");wcscpy(panel_content.item[0].value,L"Wyłączone");
    panel_source_ok=panel_enabled=panel_document_ok=panel_scope_valid=exact_verified=TRUE;
    native_calls=live_calls=scope_finishes=scope_depth=getter_mode=source_mode=metadata_stamp=0u;
    mrp_default_request=NULL;mrp_default_model=NULL;
}
static ULONG_PTR pfa_request(unsigned kind) {
    ULONG_PTR serial=0;CHECK(request_mrp_action(NULL,mgr_job.serial,&panel_root,kind,&serial));
    CHECK(serial && mrp_job && serial==mrp_job->serial && serial==mre_job.serial && pending && !native_calls);
    return serial;
}
static BOOL pfa_actor(const ActivationRequest *r) {
    uintptr_t button=0,context=0,root=0,tip=0;
    return mrp_menu_state(r,&button,&context,&root,&tip) && button==r->tester.ok_button &&
        context==live_view.context && root==live_view.root && tip==special;
}
static void pfa_test_actor_gates(void) {
    for(unsigned kind=MRP_IRONMAN;kind<=MRP_RESET;++kind) {
        pfa_reset();pfa_request(kind);CHECK(!native_calls);ActivationRequest bad=posted;
        ++bad.map_read_serial;CHECK(!pfa_actor(&bad) && !native_calls);
        bad=posted;++bad.thread;CHECK(!pfa_actor(&bad) && !native_calls);
        bad=posted;++bad.generation;CHECK(!pfa_actor(&bad) && !native_calls);
        bad=posted;bad.confirmed=FALSE;CHECK(!pfa_actor(&bad) && !native_calls);
        fixture_tick=posted.sent+500u;CHECK(!pfa_actor(&posted) && !native_calls);fixture_tick=posted.sent;
        foreground=FALSE;CHECK(!pfa_actor(&posted) && !native_calls);foreground=TRUE;
        navigation_paused=1;CHECK(!pfa_actor(&posted) && !native_calls);navigation_paused=0;
        panel_enabled=FALSE;CHECK(!pfa_actor(&posted) && !native_calls);panel_enabled=TRUE;
        ++metadata_stamp;CHECK(!pfa_actor(&posted) && !native_calls);--metadata_stamp;
        panel_scope_valid=FALSE;CHECK(!pfa_actor(&posted) && !native_calls);panel_scope_valid=TRUE;
        if(kind==MRP_RESET){exact_verified=FALSE;CHECK(!pfa_actor(&posted) && !native_calls);exact_verified=TRUE;}
        CHECK(pfa_actor(&posted));CHECK(native_calls==(kind==MRP_RESET?6u:0u));
        CHECK(!scope_depth && scope_finishes>=4u);
    }
}
static void pfa_test_getter_lifetime(void) {
    pfa_reset();pfa_request(MRP_RESET);getter_mode=1u;
    CHECK(!pfa_actor(&posted) && native_calls==1u && activation_disabled && mrp_job->native_fault && !mrp_job->defaults_ready);
    CHECK(!mrp_default_request && !mrp_default_model && !scope_depth);
    CHECK(!pfa_actor(&posted) && native_calls==1u);
    for(unsigned mode=2u;mode<=4u;++mode) {
        pfa_reset();pfa_request(MRP_RESET);getter_mode=mode;
        CHECK(!pfa_actor(&posted) && !mrp_job->defaults_ready && !activation_disabled);
        CHECK(native_calls==(mode==4u?6u:1u));CHECK(!mrp_default_request && !mrp_default_model && !scope_depth);
    }
    pfa_reset();pfa_request(MRP_RESET);getter_mode=5u;CHECK(pfa_actor(&posted) && native_calls==6u && mrp_job->defaults_ready);
    CHECK(mrp_job->defaults[0]==panel_choices[0][2] && !scope_depth); /* Frame-only change is normalized. */
    for(unsigned mode=6u;mode<=8u;++mode) {
        pfa_reset();pfa_request(MRP_RESET);getter_mode=mode;CHECK(!pfa_actor(&posted) && !mrp_job->defaults_ready);
        CHECK(native_calls==(mode==8u?2u:1u));
    }
    pfa_reset();pfa_request(MRP_RESET);source_mode=2u;
    CHECK(!pfa_actor(&posted) && native_calls==6u && !mrp_job->defaults_ready);
    CHECK(!mrp_default_request && !mrp_default_model && !scope_depth);
}
static void pfa_test_ack_and_rollback(void) {
    MrcDocument document={0};
    pfa_reset();ULONG_PTR serial=pfa_request(MRP_IRONMAN);CHECK(!mrp_ack(serial,&document));
    CHECK(pfa_actor(&posted));pending=FALSE;CHECK(!mrp_ack(serial,&document));
    panel_controller[0x70u]=1u;CHECK(!mrp_ack(serial,&document));wcscpy(panel_content.item[0].value,L"Włączone");
    CHECK(mrp_ack(serial,&document));panel_pairs[2][1]=panel_choices[2][1];CHECK(!mrp_ack(serial,&document));
    panel_pairs[2][1]=panel_choices[2][0];++mre_job.serial;CHECK(!mrp_ack(serial,&document));--mre_job.serial;
    ++mre_job.owner;CHECK(!mrp_ack(serial,&document));--mre_job.owner;
    CHECK(mrp_ack(serial,&document));
    pfa_reset();serial=pfa_request(MRP_RESET);CHECK(pfa_actor(&posted) && mrp_job->defaults_ready);
    pending=FALSE;CHECK(!mrp_ack(serial,&document));
    for(unsigned i=0;i<3u;++i)panel_pairs[i][1]=panel_choices[i][2];
    CHECK(mrp_ack(serial,&document) && !mrp_job->unchanged);
    panel_pairs[2][1]=panel_choices[2][1];CHECK(!mrp_ack(serial,&document)); /* Every model row, not only active tab. */
    panel_pairs[2][1]=panel_choices[2][2];panel_document_ok=FALSE;CHECK(!mrp_ack(serial,&document));panel_document_ok=TRUE;
    pfa_reset();for(unsigned i=0;i<3u;++i)panel_pairs[i][1]=panel_choices[i][2];
    serial=pfa_request(MRP_RESET);CHECK(pfa_actor(&posted));pending=FALSE;
    CHECK(mrp_ack(serial,&document) && mrp_job->unchanged);
    MrpJob *old=mrp_job;MrpJob saved=*old;MreJob descriptor=mre_job;post_ok=FALSE;
    ULONG_PTR failed_serial=0;CHECK(!request_mrp_action(NULL,mgr_job.serial,&panel_root,MRP_IRONMAN,&failed_serial));
    CHECK(!failed_serial && mrp_job==old && !memcmp(old,&saved,sizeof(saved)) && !memcmp(&mre_job,&descriptor,sizeof(descriptor)));
    post_ok=TRUE;pending=TRUE;CHECK(!request_mrp_action(NULL,mgr_job.serial,&panel_root,MRP_IRONMAN,&failed_serial));
    CHECK(mrp_job==old && !memcmp(old,&saved,sizeof(saved)));
}
#ifndef MRP_ACTOR_FIXTURE_NO_MAIN
int main(void) {
    pfa_test_actor_gates();pfa_test_getter_lifetime();pfa_test_ack_and_rollback();
    if(mrp_job){mrp_free(mrp_job);mrp_job=NULL;}
    CHECK(!scope_depth && !mrp_default_request && !mrp_default_model);
    printf("map_rules_panel_activation: %u checks, %u failures; fixture services/own RPM/getter only, no EU5/native event/private payload\n",checks,failures);
    return failures?1:0;
}
#endif

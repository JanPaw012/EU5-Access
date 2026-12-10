/* Actual preset content/source and own-process RPM/RDS over the established
 * synthetic lobby + real MgrView graph. Public page/tab-label construction
 * and selected-country resolution are explicit pure fixture boundaries;
 * no private name, editor buffer, game method or foreign pointer is used.
 */
#define EU5ACCESS_MAP_LOBBY_EXTRA_BINDING
#define EU5ACCESS_MAP_LOBBY_EXTRA_ACTIVATION
/* Independent lobby actors are outside this source-reader fixture. Defer
 * them before the reused Core include, as in map_binding_selftest. */
#define EU5ACCESS_MAP_LOBBY_SORT_BINDING
#define EU5ACCESS_MAP_LOBBY_SORT_ACTIVATION
#define MAP_RULES_VIEW_SELFTEST_FIXTURE_ONLY
#include "map_rules_view_selftest.c"
#undef MAP_RULES_VIEW_SELFTEST_FIXTURE_ONLY
static BOOL mle_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    (void)r;(void)button;(void)context;(void)root;(void)special;return FALSE;
}
static BOOL mls_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    (void)r;(void)button;(void)context;(void)root;(void)special;return FALSE;
}
#include "map_rules_content.inc"
#include "map_rules_panel_state.inc"
#define MRC_PRESET_LIMIT 128u

typedef struct MrwfFixture {
    MgrFixture common;
    _Alignas(8) unsigned char node[16][0x300],spare[16][4][0x300];
    uintptr_t child[16][4],modal[3],pair[1][2],choices[3],presets[2],country;
    _Alignas(8) unsigned char rule[0x80],setting[3][8],preset[2][16],foreign[0x300];
    _Alignas(8) unsigned char rules_layer[0x300];
    uintptr_t rules_layer_children[1];
    uint32_t fullref;
} MrwfFixture;
static MrwfFixture *mrwf;
static uintptr_t mrwf_slot[2];
static BOOL mrwf_focused=TRUE;
static BOOL mrwf_pending;
static BOOL mrwf_force_capacity;
static unsigned mrwf_checks,mrwf_failures;
/* Root/public-caption reading is outside this fixture's modal contract.
 * Preserve production node/child functions; substitute only this boundary. */
static BOOL mrwf_root_sample(const MapDocument *doc,MrcRoot *out) {
    MrcRoot r={0};
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(mrwf_force_capacity && rds_current){rds_current->failed=TRUE;rds_current->failure=2u;return FALSE;}
    if(!mgr_view_snapshot(doc,&r.view) || r.view.state!=MGR_OPEN ||
       !ld_vector(r.view.controller+0x58u,MRC_RULE_LIMIT,16u,&r.model) || r.model.count!=1)return FALSE;
    r.rule_type=77;r.page_index=0;r.loaded=TRUE;*out=r;return TRUE;
}
static BOOL mrwf_root_current(const MrcRoot *a,const MrcRoot *b) {
    if(!a || !b || !a->loaded || !b->loaded)return FALSE;
    MrcRoot x=*a,y=*b;x.view.frame=y.view.frame;return !memcmp(&x,&y,sizeof(x));
}
static struct {MapDocument document;MgrView view;ULONG_PTR serial;uintptr_t country;uint32_t fullref;} mgr_job;
static BOOL mgr_job_identity(const MapDocument *map,const MgrView *view) {
    uintptr_t country=0;uint32_t fullref=0;
    return map && mgr_job.serial && map->loaded &&
        !memcmp(&map->layout.proof.session,&mgr_job.document.layout.proof.session,sizeof(NgSessionIdentity)) &&
        map->layout.proof.owner==mgr_job.document.layout.proof.owner &&
        map->layout.proof.model==mgr_job.document.layout.proof.model &&
        map->vars.model==mgr_job.document.vars.model && mgr_view_same_identity(view,&mgr_job.view) &&
        read_exact((uintptr_t)&mrwf->country,&country,8u) && country==mgr_job.country &&
        read_exact((uintptr_t)&mrwf->fullref,&fullref,4u) && fullref==mgr_job.fullref;
}
static unsigned mgr_state_read_sample(ULONG_PTR serial){(void)serial;return 0;}
#include "map_rules_state_read_scope.inc"
static BOOL mrwf_extra_read(uintptr_t at,void *out,SIZE_T bytes) {
    if(at==ngl_fixture_base+0x656DE80u+0x248u && bytes==8u)return read_exact((uintptr_t)&mrwf_slot[0],out,bytes);
    if(at==ngl_fixture_base+0x656DE80u+0x260u && bytes==8u)return read_exact((uintptr_t)&mrwf_slot[1],out,bytes);
    return read_exact(at,out,bytes);
}
#define read_exact mrwf_extra_read
#include "map_rules_preset_content.inc"
#define mrc_root_sample mrwf_root_sample
#define mre_root_current mrwf_root_current
#define own_window_foreground() mrwf_focused
#define ok_activation_pending() mrwf_pending
#include "map_rules_preset_source.inc"
#undef ok_activation_pending
#undef own_window_foreground
#undef mre_root_current
#undef mrc_root_sample
#undef read_exact
#undef CHECK
#define CHECK(x) do{++mrwf_checks;if(!(x)){++mrwf_failures;printf("FAIL line=%u: %s\n",__LINE__,#x);}}while(0)

static unsigned char *mrwf_node(unsigned i) {return i==MRW_RULE_WINDOW?mrwf->common.window:mrwf->node[i];}
static void mrwf_shown(BOOL shown) {
    mrwf->common.controller[0xE0]=shown?1u:0u;
    ngl_word(mrwf_node(MRW_WINDOW),0xD8u,shown?0x26020u:0x26038u);
    mgr_vector(mrwf->common.context,0x2C0u,(uintptr_t)mrwf->modal,shown?1u:0u);
    mrwf->modal[0]=(uintptr_t)mrwf_node(MRW_WINDOW);
    ngl_ptr(mrwf->common.context,0x110u,shown?(uintptr_t)mrwf_node(MRW_WINDOW):(uintptr_t)mrwf->common.window);
}
static void mrwf_setup(BOOL shown) {
    mgr_init(&mrwf->common);mgr_private_controller=0;
    ZeroMemory(mrwf->node,sizeof(mrwf->node));ZeroMemory(mrwf->spare,sizeof(mrwf->spare));
    ZeroMemory(mrwf->child,sizeof(mrwf->child));ZeroMemory(mrwf->modal,sizeof(mrwf->modal));
    ZeroMemory(mrwf->rule,sizeof(mrwf->rule));ZeroMemory(mrwf->setting,sizeof(mrwf->setting));
    ZeroMemory(mrwf->preset,sizeof(mrwf->preset));ZeroMemory(mrwf->foreign,sizeof(mrwf->foreign));
    ZeroMemory(mrwf->rules_layer,sizeof(mrwf->rules_layer));
    ZeroMemory(mrwf->rules_layer_children,sizeof(mrwf->rules_layer_children));
    mgr_open(&mrwf->common);
    static const unsigned parent[MRW_NODE_COUNT]={0,0,1,2,3,4,5,6,5,8,8,8,11,11,11,4};
    static const unsigned slot[MRW_NODE_COUNT]={0,0,1,1,1,0,0,0,1,0,1,2,0,1,2,1};
    static const unsigned count[MRW_NODE_COUNT]={2,2,2,3,2,2,1,0,3,1,2,3,1,1,1,0};
    static const unsigned vt[MRW_NODE_COUNT]={WINDOW_VTABLE_RVA,0x630FE00u,0x630FE00u,0x6315CE8u,
        0x6565C10u,0x630FE00u,0x630FE00u,TEXT_VTABLE_RVA,0x630FE00u,0x656DE80u,
        0x6319C88u,TESTER_ROW_VTABLE_RVA,BUTTON_VTABLE_RVA,BUTTON_VTABLE_RVA,BUTTON_VTABLE_RVA,BUTTON_VTABLE_RVA};
    for(unsigned i=0;i<MRW_NODE_COUNT;++i) {
        unsigned char *node=mrwf_node(i);
        uintptr_t p=i?(uintptr_t)mrwf_node(parent[i]):(uintptr_t)mrwf->common.layer;
        const char *name=i==MRW_RULE_WINDOW?"game_rules":i==MRW_WINDOW?"game_rules_preset":i==MRW_EDITOR?"preset_name_edit":NULL;
        ngl_node(node,vt[i],name,p,(uintptr_t)mrwf->common.context,i==0?0x26020u:0x4020u);
        ngl_word(node,0x244u,UINT32_MAX);ngl_word(node,0x100u,count[i]);ngl_word(node,0x104u,count[i]);
        ngl_ptr(node,0xF8u,(uintptr_t)mrwf->child[i]);
        for(unsigned j=0;j<count[i];++j) {
            ngl_node(mrwf->spare[i][j],UBER_WIDGET_VTABLE_RVA,NULL,(uintptr_t)node,(uintptr_t)mrwf->common.context,0x4020u);
            mrwf->child[i][j]=(uintptr_t)mrwf->spare[i][j];
        }
    }
    for(unsigned i=1;i<MRW_NODE_COUNT;++i)mrwf->child[parent[i]][slot[i]]=(uintptr_t)mrwf_node(i);
    for(unsigned i=0;i<3u;++i)mrwf->choices[i]=(uintptr_t)mrwf->setting[i];
    mrwf->pair[0][0]=(uintptr_t)mrwf->rule;mrwf->pair[0][1]=mrwf->choices[1];
    mgr_vector(mrwf->common.controller,0x58u,(uintptr_t)mrwf->pair,1u);
    mgr_vector(mrwf->rule,0x30u,(uintptr_t)mrwf->choices,3u);
    mrwf->presets[0]=(uintptr_t)mrwf->preset[0];mrwf->presets[1]=(uintptr_t)mrwf->preset[1];
    mgr_vector(mrwf->common.controller,0x80u,(uintptr_t)mrwf->presets,2u);
    ngl_word(mrwf->common.controller,0xC0u,UINT32_MAX);
    mrwf_slot[0]=ngl_fixture_base+0x323AFE0u;mrwf_slot[1]=ngl_fixture_base+0x3163500u;
    mrwf->country=(uintptr_t)mrwf->setting[0];mrwf->fullref=0x03000042u;
    mrwf_focused=TRUE;mrwf_pending=FALSE;mrwf_force_capacity=FALSE;navigation_paused=pause_generation=0;
    /* Ordinary anchor is sampled before adding this ONE active modal. */
    mrwf_shown(FALSE);CHECK(mp_snapshot(&mrwf->common.doc));
    ZeroMemory(&mgr_job,sizeof(mgr_job));mgr_job.document=mrwf->common.doc;
    CHECK(mgr_view_snapshot(&mgr_job.document,&mgr_job.view));
    mgr_job.country=mrwf->country;mgr_job.fullref=mrwf->fullref;mgr_job.serial=17u;
    mrwf_shown(shown);
}
static void mrwf_refused(MrwSource *out) {
    memset(out,0xA5,sizeof(*out));CHECK(!mrw_read(17u,&mrwf->common.doc,NULL,out));
    CHECK(ngl_zero(out,sizeof(*out)) && !rds_current);
}
static void mrwf_positive(MrwSource *out) {
    mrwf_setup(TRUE);MapDocument ordinary={0};CHECK(!mp_snapshot(&ordinary));
    CHECK(mrw_read(17u,&mrwf->common.doc,NULL,out));
    CHECK(out->loaded && out->layout.shown && out->model.loaded && out->presets.count==2 &&
        out->map.layout.proof.modal_count==1u && rds_last.reason==0u && !rds_current);
    uintptr_t close=out->layout.node[MRW_CLOSE_BUTTON].widget;
    CHECK(mrw_target_path(&out->layout,close));
    CHECK(!credits_parent_chain(close,out->layout.view.context,out->layout.view.root,TRUE)); /* Old 256 limit. */
    CHECK(mrw_surface(out,close));CHECK(!mrw_surface(out,out->map.layout.back));
    CHECK(!mrw_target_path(&out->layout,(uintptr_t)mrwf->common.window));
    ngl_ptr(mrwf->common.context,0x110u,(uintptr_t)mrwf->foreign);CHECK(mrw_surface(out,close));
    ngl_ptr(mrwf->common.context,0x110u,0u);CHECK(mrw_surface(out,close));
    mrwf_setup(TRUE);
    ngl_node(mrwf->common.base.lobby.spare[0],UBER_WIDGET_VTABLE_RVA,"JominiMultiplayerEndPreparationConfirmation",
        (uintptr_t)mrwf->common.layer,(uintptr_t)mrwf->common.context,0x40B8u);
    mrwf->modal[1]=(uintptr_t)mrwf->common.base.lobby.spare[0];
    mgr_vector(mrwf->common.context,0x2C0u,(uintptr_t)mrwf->modal,2u);
    CHECK(mrw_read(17u,&mrwf->common.doc,NULL,out) && out->map.layout.proof.modal_count==2u);
    CHECK(mrw_surface(out,out->layout.node[MRW_CLOSE_BUTTON].widget));
    mrwf_setup(FALSE);CHECK(mp_snapshot(&ordinary));CHECK(mrw_read(17u,&mrwf->common.doc,NULL,out));
    CHECK(out->loaded && !out->layout.shown && !mrw_surface(out,out->layout.node[MRW_CLOSE_BUTTON].widget));
}
static void mrwf_hidden_only_setup(unsigned capacity) {
    mrwf_setup(TRUE);
    ngl_node(mrwf->common.base.lobby.spare[0],UBER_WIDGET_VTABLE_RVA,"JominiMultiplayerEndPreparationConfirmation",
        (uintptr_t)mrwf->common.layer,(uintptr_t)mrwf->common.context,0x40B8u);
    mrwf->modal[0]=(uintptr_t)mrwf->common.base.lobby.spare[0];
    mgr_vector(mrwf->common.context,0x2C0u,(uintptr_t)mrwf->modal,1u);
    ngl_word(mrwf->common.context,0x2C8u,capacity);
}
static void mrwf_hidden_only(MrwSource *out) {
    /* Reserved capacity is not modal count. Fresh surface metadata admits
     * this exact source variant; the native HWND actor remains separate. */
    for(unsigned capacity=1u;capacity<=2u;++capacity) {
        mrwf_hidden_only_setup(capacity);
        CHECK(mrw_read(17u,&mrwf->common.doc,NULL,out));
        const NgLobbyProof *p=&out->map.layout.proof;
        CHECK(out->loaded && out->layout.shown && p->modal_count==1u &&
            p->modals.count==1 && p->modals.capacity==(int32_t)capacity &&
            p->modal==(uintptr_t)mrwf->common.base.lobby.spare[0] &&
            p->modal_flags==0x40B8u && rds_last.reason==0u && !rds_current);
        CHECK(mrw_target_path(&out->layout,out->layout.node[MRW_CLOSE_BUTTON].widget));
        CHECK(mrw_surface(out,out->layout.node[MRW_CLOSE_BUTTON].widget));
    }
    for(unsigned mode=0u;mode<16u;++mode) {
        mrwf_hidden_only_setup(1u);
        unsigned char *hidden=mrwf->common.base.lobby.spare[0];
        if(mode==0)mrwf->modal[0]=(uintptr_t)mrwf->foreign;
        if(mode==1){mrwf->modal[1]=mrwf->modal[0];mgr_vector(mrwf->common.context,0x2C0u,(uintptr_t)mrwf->modal,2u);}
        if(mode==2)ngl_ptr(hidden,0,ngl_fixture_base+WIDGET_VTABLE_RVA);
        if(mode==3)strcpy((char *)hidden+0x198u,"other_hidden");
        if(mode==4)ngl_word(hidden,0xD8u,0x40B0u);
        if(mode==5)ngl_ptr(hidden,0xE0u,(uintptr_t)mrwf->common.base.lobby.context);
        if(mode==6)ngl_ptr(hidden,0xF0u,(uintptr_t)mrwf->common.root);
        if(mode==7) {
            ngl_node(mrwf->foreign,UBER_WIDGET_VTABLE_RVA,NULL,(uintptr_t)mrwf->common.layer,
                (uintptr_t)mrwf->common.context,0x4020u);
            mrwf->common.base.lobby.layer_children[1]=(uintptr_t)mrwf->foreign;
        }
        if(mode==8)mrwf->common.base.lobby.layer_children[2]=(uintptr_t)hidden;
        if(mode==9)ngl_word(mrwf->common.context,0x2C8u,0u); /* capacity < count */
        if(mode==10)mgr_vector(mrwf->common.context,0x2C0u,(uintptr_t)mrwf->modal,0u);
        if(mode==11)mrwf->common.controller[0xE0u]=0u;
        if(mode==12)ngl_word(mrwf_node(MRW_WINDOW),0xD8u,0x26038u);
        if(mode==13)ngl_ptr(mrwf_node(MRW_WINDOW),0,ngl_fixture_base+UBER_WIDGET_VTABLE_RVA);
        if(mode==14) {
            mrwf->modal[1]=(uintptr_t)mrwf->common.base.lobby.spare[1];
            mgr_vector(mrwf->common.context,0x2C0u,(uintptr_t)mrwf->modal,2u);
        }
        if(mode==15)ngl_ptr(hidden,0xE0u,0u);
        mrwf_refused(out);
    }
    /* Each provisional source is valid. Header capacity, a modal identity,
     * or full raw flags changing during either final pass must zero it. */
    for(unsigned pass=1u;pass<=2u;++pass)for(unsigned mode=0u;mode<3u;++mode) {
        mrwf_hidden_only_setup(1u);
        uintptr_t at=0,value=(uintptr_t)mrwf_node(MRW_WINDOW);uint32_t word=0;
        const void *changed=&value;SIZE_T bytes=8u;
        if(mode==0){at=(uintptr_t)mrwf->common.context+0x2C8u;word=2u;changed=&word;bytes=4u;}
        if(mode==1)at=(uintptr_t)mrwf->modal;
        if(mode==2){at=(uintptr_t)mrwf->common.base.lobby.spare[0]+0xD8u;word=0x100040B8u;changed=&word;bytes=4u;}
        ngl_change(at,at,changed,bytes,pass);mrwf_refused(out);
        CHECK(rds_last.reason==6u && rds_last.pass==pass);ngl_stop_change();
    }
}
static void mrwf_surface_setup(unsigned variant,MrwSource *out) {
    if(variant==2u)mrwf_hidden_only_setup(2u);
    else {
        mrwf_setup(TRUE);
        if(variant==1u) {
            ngl_node(mrwf->common.base.lobby.spare[0],UBER_WIDGET_VTABLE_RVA,
                "JominiMultiplayerEndPreparationConfirmation",(uintptr_t)mrwf->common.layer,
                (uintptr_t)mrwf->common.context,0x40B8u);
            mrwf->modal[1]=(uintptr_t)mrwf->common.base.lobby.spare[0];
            mgr_vector(mrwf->common.context,0x2C0u,(uintptr_t)mrwf->modal,2u);
        }
    }
    CHECK(mrw_read(17u,&mrwf->common.doc,NULL,out));
}
static BOOL mrwf_surface_checked(const MrwSource *source,BOOL *provisional) {
    if(provisional)*provisional=FALSE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    uintptr_t close=source->layout.node[MRW_CLOSE_BUTTON].widget;
    BOOL valid=mrw_surface(source,close) && mrw_surface(source,close);
    if(provisional)*provisional=valid;
    return mrr_finish(scope,valid,source->layout.view.context);
}
static void mrwf_separate_layers_setup(MrwSource *out) {
    mrwf_hidden_only_setup(2u);
    uintptr_t root=(uintptr_t)mrwf->common.root,context=(uintptr_t)mrwf->common.context;
    uintptr_t rules_layer=(uintptr_t)mrwf->rules_layer;
    /* Build TWO real reciprocal root children. The hidden confirmation
     * stays in the lobby layer; the typed Rules window moves to its own. */
    ngl_node(mrwf->rules_layer,WIDGET_VTABLE_RVA,"windows_layer",root,context,0x4120u);
    ngl_word(mrwf->rules_layer,0x244u,UINT32_MAX);
    mrwf->rules_layer_children[0]=(uintptr_t)mrwf->common.window;
    mgr_vector(mrwf->rules_layer,0xF8u,(uintptr_t)mrwf->rules_layer_children,1u);
    ngl_ptr(mrwf->common.window,0xF0u,rules_layer);
    mrwf->common.base.lobby.layer_children[273]=(uintptr_t)mrwf->common.base.lobby.spare[272];
    mrwf->common.base.lobby.root_children[2]=rules_layer;
    ngl_word(mrwf->common.root,0x100u,3u);ngl_word(mrwf->common.root,0x104u,3u);
    /* Re-sample the actual anchor and typed path, never assign view.layer. */
    mrwf_shown(FALSE);CHECK(mp_snapshot(&mrwf->common.doc));
    mgr_job.document=mrwf->common.doc;CHECK(mgr_view_snapshot(&mgr_job.document,&mgr_job.view));
    CHECK(mgr_job.view.layer==rules_layer && mgr_job.view.layer!=mgr_job.document.layout.proof.layer);
    mrwf_shown(TRUE);mrwf->modal[0]=(uintptr_t)mrwf->common.base.lobby.spare[0];
    ngl_word(mrwf->common.context,0x2C8u,2u);
    CHECK(mrw_read(17u,&mrwf->common.doc,NULL,out));
}
static void mrwf_separate_layers(MrwSource *out) {
    mrwf_separate_layers_setup(out);BOOL provisional=FALSE;
    const NgLobbyProof *pin=&out->map.layout.proof;
    const MgrView *view=&out->layout.view;
    uintptr_t close=out->layout.node[MRW_CLOSE_BUTTON].widget;
    CHECK(pin->layer==(uintptr_t)mrwf->common.layer && view->layer==(uintptr_t)mrwf->rules_layer &&
        pin->layer!=view->layer && pin->root==view->root && pin->context==view->context);
    CHECK(mrw_modal_current(pin,&out->layout) && mrw_target_path(&out->layout,close));
    CHECK(mrw_surface(out,close));
    CHECK(mrwf_surface_checked(out,&provisional) && provisional && !rds_last.reason && !rds_current);
    /* Removing layer equality does not waive either actual path, the
     * hidden window's membership, or target enabled/alpha permission. */
    for(unsigned mode=0u;mode<9u;++mode) {
        mrwf_separate_layers_setup(out);close=out->layout.node[MRW_CLOSE_BUTTON].widget;
        ngl_node(mrwf->foreign,WIDGET_VTABLE_RVA,"_root_",0u,(uintptr_t)mrwf->common.context,0x4120u);
        if(mode==0u)ngl_ptr(mrwf->rules_layer,0xE0u,(uintptr_t)mrwf->common.base.lobby.context);
        if(mode==1u)ngl_ptr(mrwf->rules_layer,0xF0u,(uintptr_t)mrwf->foreign);
        if(mode==2u)ngl_ptr(mrwf->common.layer,0xE0u,(uintptr_t)mrwf->common.base.lobby.context);
        if(mode==3u)ngl_ptr(mrwf->common.layer,0xF0u,(uintptr_t)mrwf->foreign);
        if(mode==4u) {
            ngl_node(mrwf->foreign,UBER_WIDGET_VTABLE_RVA,NULL,(uintptr_t)mrwf->common.layer,
                (uintptr_t)mrwf->common.context,0x4020u);
            mrwf->common.base.lobby.layer_children[1]=(uintptr_t)mrwf->foreign;
        }
        if(mode==5u)mrwf->common.base.lobby.root_children[2]=(uintptr_t)mrwf->foreign;
        if(mode==6u)ngl_ptr(mrwf->common.window,0xF0u,(uintptr_t)mrwf->common.layer);
        if(mode==7u)ngl_word(mrwf->rules_layer,0xD8u,0x4122u);
        if(mode==8u)ngl_word(mrwf->rules_layer,0x110u,0x3F000000u);
        CHECK(!mrw_surface(out,close) && !rds_current);
        if(mode<7u)mrwf_refused(out); /* Disabled/alpha are surface permission. */
    }
    mrwf_separate_layers_setup(out);
    ngl_ptr(mrwf->common.context,0xD8u,(uintptr_t)mrwf->foreign);mrwf_refused(out);
}
static void mrwf_surface_current(MrwSource *out) {
    /* Real source + real surface. Hover is unrelated to keyboard focus;
     * both original preset-vector shapes and V43b's hidden-only shape work. */
    for(unsigned variant=0u;variant<3u;++variant) {
        mrwf_surface_setup(variant,out);BOOL provisional=FALSE;
        uintptr_t close=out->layout.node[MRW_CLOSE_BUTTON].widget;
        const uintptr_t hover[]={0u,(uintptr_t)mrwf->foreign,(uintptr_t)mrwf_node(MRW_RULE_WINDOW)};
        for(unsigned i=0u;i<3u;++i) {
            ngl_ptr(mrwf->common.context,0x110u,hover[i]);
            CHECK(mrw_surface(out,close));
            CHECK(mrwf_surface_checked(out,&provisional) && provisional && !rds_current && !rds_last.reason);
        }
        CHECK(mrw_read(17u,&mrwf->common.doc,NULL,out));
        CHECK(!mrw_surface(out,out->map.layout.back));
    }
    /* A successful source is no lease on its modal entries. Mutations here
     * happen AFTER the complete source/final2, with its old immutable pin. */
    for(unsigned variant=0u;variant<3u;++variant)for(unsigned mode=0u;mode<15u;++mode) {
        mrwf_surface_setup(variant,out);
        unsigned char *entry=variant?mrwf->common.base.lobby.spare[0]:mrwf_node(MRW_WINDOW);
        uintptr_t close=out->layout.node[MRW_CLOSE_BUTTON].widget;
        if(mode==0u)mrwf->modal[0]=(uintptr_t)mrwf->foreign;
        if(mode==1u) {
            memcpy(mrwf->foreign,entry,sizeof(mrwf->foreign));
            mrwf->modal[variant==1u?1u:0u]=(uintptr_t)mrwf->foreign;
        }
        if(mode==2u)ngl_ptr(entry,0u,ngl_fixture_base+WIDGET_VTABLE_RVA);
        if(mode==3u)strcpy((char *)entry+0x198u,"other_window");
        if(mode==4u)ngl_word(entry,0xD8u,variant?0x40B0u:0x26028u);
        if(mode==5u)ngl_ptr(entry,0xE0u,(uintptr_t)mrwf->common.base.lobby.context);
        if(mode==6u)ngl_ptr(entry,0xF0u,(uintptr_t)mrwf->common.root);
        if(mode==7u)ngl_word(mrwf->common.context,0x2C8u,(uint32_t)out->map.layout.proof.modals.capacity+1u);
        if(mode==8u) {
            memcpy(mrwf->child[MRW_TITLE],mrwf->modal,(size_t)out->map.layout.proof.modals.count*8u);
            ngl_ptr(mrwf->common.context,0x2C0u,(uintptr_t)mrwf->child[MRW_TITLE]);
        }
        if(mode==9u)ngl_word(mrwf->common.context,0x2CCu,0u);
        if(mode==10u) {
            mrwf->modal[1]=mrwf->modal[0];
            if(variant!=1u)mgr_vector(mrwf->common.context,0x2C0u,(uintptr_t)mrwf->modal,2u);
        }
        if(mode==11u) {
            if(variant)mrwf->common.base.lobby.layer_children[1]=(uintptr_t)mrwf->foreign;
            else mrwf->child[MRW_HOLDER][1]=(uintptr_t)mrwf->foreign;
        }
        if(mode==12u) {
            if(variant)mrwf->common.base.lobby.layer_children[2]=(uintptr_t)entry;
            else mrwf->child[MRW_HOLDER][0]=(uintptr_t)entry;
        }
        if(mode==13u)ngl_word(mrwf_node(MRW_CLOSE_BUTTON),0xD8u,0x4022u);
        /* A different allowed modal shape is still NOT this source's pin:
         * same header/count, but hidden-only cannot turn into preset-only. */
        if(mode==14u) {
            if(!variant) {
                ngl_node(mrwf->common.base.lobby.spare[0],UBER_WIDGET_VTABLE_RVA,
                    "JominiMultiplayerEndPreparationConfirmation",(uintptr_t)mrwf->common.layer,
                    (uintptr_t)mrwf->common.context,0x40B8u);
                mrwf->modal[0]=(uintptr_t)mrwf->common.base.lobby.spare[0];
            } else mrwf->modal[variant==1u?1u:0u]=(uintptr_t)mrwf_node(MRW_WINDOW);
        }
        CHECK(!mrw_surface(out,close) && !rds_current);
    }
    const unsigned counts[]={0x2FCu,0x314u,0x2E4u,0x1CCu};
    const unsigned pointers[]={0x118u,0x120u,0x130u,0x148u,0x150u};
    for(unsigned variant=0u;variant<3u;++variant) {
        for(unsigned i=0u;i<4u;++i) {
            mrwf_surface_setup(variant,out);ngl_word(mrwf->common.context,counts[i],1u);
            CHECK(!mrw_surface(out,out->layout.node[MRW_CLOSE_BUTTON].widget));
        }
        for(unsigned i=0u;i<5u;++i) {
            mrwf_surface_setup(variant,out);ngl_ptr(mrwf->common.context,pointers[i],(uintptr_t)mrwf->foreign);
            CHECK(!mrw_surface(out,out->layout.node[MRW_CLOSE_BUTTON].widget));
        }
    }
    /* Surface dependencies also require BOTH raw final checks. A flags
     * high-bit change is caught even when the known low-mask stays valid. */
    for(unsigned variant=0u;variant<=2u;variant+=2u)
        for(unsigned pass=1u;pass<=2u;++pass)for(unsigned mode=0u;mode<6u;++mode) {
            mrwf_surface_setup(variant,out);BOOL provisional=FALSE;
            unsigned char *entry=variant?mrwf->common.base.lobby.spare[0]:mrwf_node(MRW_WINDOW);
            uintptr_t at=0,value=(uintptr_t)mrwf->foreign;uint32_t word=0;
            const void *changed=&value;SIZE_T bytes=8u;
            if(mode==0u){at=(uintptr_t)mrwf->common.context+0x2C8u;word=(uint32_t)out->map.layout.proof.modals.capacity+1u;changed=&word;bytes=4u;}
            if(mode==1u)at=(uintptr_t)mrwf->modal;
            if(mode==2u){at=(uintptr_t)entry+0xD8u;memcpy(&word,entry+0xD8u,4u);word^=0x10000000u;changed=&word;bytes=4u;}
            if(mode==3u)at=(uintptr_t)entry+0xF0u;
            if(mode==4u)at=variant?(uintptr_t)&mrwf->common.base.lobby.layer_children[1]:(uintptr_t)&mrwf->child[MRW_HOLDER][1];
            if(mode==5u){at=(uintptr_t)mrwf->common.layer+0xD8u;memcpy(&word,mrwf->common.layer+0xD8u,4u);word^=0x10000000u;changed=&word;bytes=4u;}
            ngl_change(at,at,changed,bytes,pass);
            CHECK(!mrwf_surface_checked(out,&provisional) && provisional && !rds_current);
            CHECK(rds_last.reason==6u && rds_last.pass==pass);ngl_stop_change();
        }
}
static void mrwf_mutations(MrwSource *out) {
    for(unsigned mode=0;mode<17u;++mode) {
        mrwf_setup(TRUE);
        if(mode==0)mrwf->modal[0]=(uintptr_t)mrwf->common.base.lobby.spare[0];
        if(mode==1){mrwf->modal[1]=mrwf->modal[0];mgr_vector(mrwf->common.context,0x2C0u,(uintptr_t)mrwf->modal,2u);}
        if(mode==2){mrwf->modal[1]=(uintptr_t)mrwf->common.base.lobby.spare[0];mgr_vector(mrwf->common.context,0x2C0u,(uintptr_t)mrwf->modal,2u);}
        if(mode==3)ngl_ptr(mrwf_node(MRW_WINDOW),0xF0u,(uintptr_t)mrwf->common.layer);
        if(mode==4)strcpy((char *)mrwf_node(MRW_WINDOW)+0x198u,"other_preset");
        if(mode==5)ngl_ptr(mrwf_node(MRW_EDITOR),0xE0u,(uintptr_t)mrwf->common.base.lobby.context);
        if(mode==6)mrwf->common.record[0x30u]=0;
        if(mode==7)mrwf->common.record[0x3Cu]=0;
        if(mode==8)ngl_word(mrwf->common.record,0x38u,99u);
        if(mode==9)ngl_ptr(mrwf->common.record,0,(uintptr_t)mrwf->foreign);
        if(mode==10)mrwf->common.context[0x168u]=8u;
        if(mode==11)mrwf->country=(uintptr_t)mrwf->setting[2];
        if(mode==12)mrwf->fullref^=0x01000000u;
        if(mode==13)mrwf->presets[1]=mrwf->presets[0];
        if(mode==14)mrwf_slot[0]+=8u;
        if(mode==15)navigation_paused=1;
        if(mode==16)mrwf_focused=FALSE;
        mrwf_refused(out);
    }
    mrwf_setup(TRUE);MrwLayout old={0};CHECK(mrw_layout_snapshot(&mgr_job.view,&old));
    memcpy(mrwf->foreign,mrwf_node(MRW_WINDOW),0x300u);
    mrwf->child[MRW_HOLDER][1]=(uintptr_t)mrwf->foreign;mrwf->modal[0]=(uintptr_t)mrwf->foreign;
    ngl_ptr(mrwf_node(MRW_WRAP),0xF0u,(uintptr_t)mrwf->foreign);
    ngl_ptr(mrwf_node(MRW_CLOSE_BUTTON),0xF0u,(uintptr_t)mrwf->foreign);
    ngl_ptr(mrwf->common.context,0x110u,(uintptr_t)mrwf->foreign);
    MrwLayout moved={0};CHECK(mrw_layout_snapshot(&mgr_job.view,&moved));
    CHECK(!mrw_layout_identity(&old,&moved));
    memset(out,0xA5,sizeof(*out));CHECK(!mrw_read(17u,&mrwf->common.doc,&old,out) && ngl_zero(out,sizeof(*out)));
    mrwf_setup(TRUE);mrwf_force_capacity=TRUE;mrwf_refused(out);CHECK(rds_last.reason==2u);
    mrwf_setup(TRUE);RdsScope *outer=rds_begin();CHECK(outer!=NULL);
    memset(out,0xA5,sizeof(*out));CHECK(!mrw_read(17u,&mrwf->common.doc,NULL,out));
    CHECK(ngl_zero(out,sizeof(*out)) && rds_current==outer);CHECK(!rds_finish(outer,FALSE));
}
static void mrwf_final_races(MrwSource *out) {
    /* One initial cached read, then two raw finals. Changing after the
     * first final must be caught by the SECOND final before publication. */
    for(unsigned pass=1;pass<=2;++pass)for(unsigned mode=0;mode<6;++mode) {
        mrwf_setup(TRUE);uintptr_t at=0,value=0,pair[2]={0};uint32_t word=0;unsigned char byte=8u;SIZE_T bytes=8u;
        const void *changed=&value;
        if(mode==0){at=(uintptr_t)&mrwf->country;value=(uintptr_t)mrwf->setting[2];}
        if(mode==1){at=(uintptr_t)&mrwf->fullref;word=mrwf->fullref^0x01000000u;bytes=4u;changed=&word;}
        if(mode==2){at=(uintptr_t)mrwf_node(MRW_WINDOW)+0xF0u;value=(uintptr_t)mrwf->common.layer;}
        if(mode==3){at=(uintptr_t)mrwf->common.record;value=(uintptr_t)mrwf->foreign;}
        if(mode==4){at=(uintptr_t)mrwf->common.context+0x168u;bytes=1u;changed=&byte;}
        if(mode==5){at=(uintptr_t)mrwf->presets;pair[0]=pair[1]=(uintptr_t)mrwf->preset[1];bytes=sizeof(pair);changed=pair;}
        ngl_change(at,at,changed,bytes,pass);mrwf_refused(out);
        CHECK(rds_last.reason==6u && rds_last.pass==pass);
        if(mode==4)CHECK(mgr_view_busy);
        ngl_stop_change();
    }
}
static void mrwf_close_parent(void) {
    mrwf_shown(FALSE);mgr_tab(&mrwf->common,NULL);
    ngl_word(mrwf->common.window,0xD8u,0x26038u);
    ngl_ptr(mrwf->common.context,0x110u,0u);
}
static void mrwf_parent_return(MrwSource *anchor) {
    mrwf_setup(TRUE);CHECK(mrw_read(17u,&mrwf->common.doc,NULL,anchor));
    CHECK(!mrw_parent_closed(17u,anchor)); /* Active preset, no ordinary source. */
    mrwf_close_parent();CHECK(mrw_parent_closed(17u,anchor) && !rds_current);
    /* This classification cannot ACK an old country: it independently proves
     * the closed actual parent, even after the selection lease was lost. */
    mrwf->country=(uintptr_t)mrwf->setting[2];mrwf->fullref^=0x01000000u;
    CHECK(mrw_parent_closed(17u,anchor));
    mrwf_pending=TRUE;CHECK(!mrw_parent_closed(17u,anchor));mrwf_pending=FALSE;
    CHECK(!mrw_parent_closed(18u,anchor));
    mrwf_focused=FALSE;CHECK(!mrw_parent_closed(17u,anchor));mrwf_focused=TRUE;
    navigation_paused=1;CHECK(!mrw_parent_closed(17u,anchor));navigation_paused=0;
    mrwf->common.controller[0xE0u]=1u;CHECK(!mrw_parent_closed(17u,anchor));
    mrwf->common.controller[0xE0u]=0u;
    mrwf->modal[0]=(uintptr_t)mrwf->foreign;
    mgr_vector(mrwf->common.context,0x2C0u,(uintptr_t)mrwf->modal,1u);
    CHECK(!mrw_parent_closed(17u,anchor));
    mgr_vector(mrwf->common.context,0x2C0u,(uintptr_t)mrwf->modal,0u);
    memcpy(mrwf->foreign,mrwf->common.window,sizeof(mrwf->foreign));
    ngl_ptr(mrwf->common.controller,0x28u,(uintptr_t)mrwf->foreign);
    mrwf->common.base.lobby.layer_children[273]=(uintptr_t)mrwf->foreign;
    MapDocument fresh={0};MgrView moved={0};
    CHECK(mp_snapshot(&fresh) && mgr_view_snapshot(&fresh,&moved) && moved.state==MGR_CLOSED);
    CHECK(!mrw_parent_closed(17u,anchor));
    for(unsigned pass=1u;pass<=2u;++pass)for(unsigned mode=0u;mode<4u;++mode) {
        mrwf_setup(TRUE);CHECK(mrw_read(17u,&mrwf->common.doc,NULL,anchor));mrwf_close_parent();
        uintptr_t at=0,value=0;unsigned char byte=1u;const void *changed=&value;SIZE_T bytes=8u;
        if(mode==0){at=(uintptr_t)mrwf->common.controller+0xE0u;changed=&byte;bytes=1u;}
        if(mode==1){at=(uintptr_t)mrwf->common.controller+0x28u;value=(uintptr_t)mrwf->foreign;}
        if(mode==2){at=(uintptr_t)mrwf->common.record;value=(uintptr_t)mrwf->foreign;}
        if(mode==3){at=(uintptr_t)mrwf->common.context+0x168u;byte=8u;changed=&byte;bytes=1u;}
        ngl_change(at,at,changed,bytes,pass);
        CHECK(!mrw_parent_closed(17u,anchor) && !rds_current);
        CHECK(rds_last.reason==6u && rds_last.pass==pass);ngl_stop_change();
    }
    mrwf_setup(TRUE);CHECK(mrw_read(17u,&mrwf->common.doc,NULL,anchor));mrwf_close_parent();
    RdsScope *outer=rds_begin();CHECK(outer!=NULL);
    CHECK(!mrw_parent_closed(17u,anchor) && rds_current==outer);CHECK(!rds_finish(outer,FALSE));
}
static void mrwf_set_highbits(void) {
    for(unsigned i=0;i<MRW_NODE_COUNT;++i) {
        uint32_t flags=0;memcpy(&flags,mrwf_node(i)+0xD8u,4u);
        ngl_word(mrwf_node(i),0xD8u,flags|0x22600000u);
    }
    unsigned char *ancestor[2]={mrwf->common.layer,mrwf->common.root};
    for(unsigned i=0;i<2u;++i) {
        uint32_t flags=0;memcpy(&flags,ancestor[i]+0xD8u,4u);
        ngl_word(ancestor[i],0xD8u,flags|0x22600000u);
    }
}
static void mrwf_highbits(MrwSource *out) {
    /* V5: a stable raw22624028 parent became masked24028 in mrc_node,
     * then disagreed with mgr_membership's full raw reread. MRW now keeps
     * the complete MgrNode value; high bits do not alter low-bit guards. */
    for(unsigned shown=0u;shown<2u;++shown) {
        mrwf_setup(shown!=0u);mrwf_set_highbits();
        CHECK(mrw_read(17u,&mrwf->common.doc,NULL,out));
        for(unsigned i=0;i<MRW_NODE_COUNT;++i)
            CHECK((out->layout.node[i].flags&0xFFF00000u)==0x22600000u);
        if(shown)CHECK(mrw_target_path(&out->layout,out->layout.node[MRW_CLOSE_BUTTON].widget) &&
            mrw_surface(out,out->layout.node[MRW_CLOSE_BUTTON].widget));
    }
    for(unsigned pass=1u;pass<=2u;++pass) {
        mrwf_setup(TRUE);mrwf_set_highbits();
        uintptr_t at=(uintptr_t)mrwf_node(MRW_BODY0)+0xD8u;
        uint32_t flags=0;memcpy(&flags,(const void *)at,4u);flags^=0x00400000u;
        ngl_change(at,at,&flags,4u,pass);mrwf_refused(out);
        CHECK(rds_last.reason==6u && rds_last.pass==pass);ngl_stop_change();
    }
    mrwf_setup(TRUE);mrwf_set_highbits();
    uint32_t flags=0;memcpy(&flags,mrwf_node(MRW_BODY0)+0xD8u,4u);
    ngl_word(mrwf_node(MRW_BODY0),0xD8u,flags|8u);mrwf_refused(out);
    mrwf_setup(TRUE);mrwf_set_highbits();
    CHECK(mrw_read(17u,&mrwf->common.doc,NULL,out));
    uintptr_t close=out->layout.node[MRW_CLOSE_BUTTON].widget;
    memcpy(&flags,mrwf_node(MRW_CLOSE_BUTTON)+0xD8u,4u);
    ngl_word(mrwf_node(MRW_CLOSE_BUTTON),0xD8u,flags|2u);
    CHECK(!mrw_target_path(&out->layout,close) && !mrw_surface(out,close));
}
static void mrwf_closed_footer_flags(MrwSource *out) {
    /* V2 and current V41b: shown=0, preset-root mask18, all THREE footer
     * buttons raw8. A complete source is readable, never activatable. */
    for(unsigned high=0u;high<2u;++high) {
        mrwf_setup(FALSE);
        for(unsigned i=MRW_DELETE_BUTTON;i<=MRW_OVERWRITE_BUTTON;++i)
            ngl_word(mrwf_node(i),0xD8u,8u);
        if(high)mrwf_set_highbits();
        CHECK(mrw_read(17u,&mrwf->common.doc,NULL,out));
        CHECK(out->loaded && !out->layout.shown &&
            (out->layout.node[MRW_WINDOW].flags&0x18u)==0x18u &&
            rds_last.reason==0u && !rds_current);
        for(unsigned i=MRW_DELETE_BUTTON;i<=MRW_OVERWRITE_BUTTON;++i) {
            CHECK(out->layout.node[i].flags==(high?0x22600008u:8u));
            CHECK(!mrw_target_path(&out->layout,out->layout.node[i].widget) &&
                !mrw_surface(out,out->layout.node[i].widget));
        }
    }
    for(unsigned i=MRW_DELETE_BUTTON;i<=MRW_OVERWRITE_BUTTON;++i) {
        mrwf_setup(TRUE);ngl_word(mrwf_node(i),0xD8u,8u);mrwf_refused(out);
        for(unsigned shown=0u;shown<2u;++shown) {
            mrwf_setup(shown!=0u);ngl_word(mrwf_node(i),0xD8u,0x10u);mrwf_refused(out);
        }
        /* Existing fully-hidden metadata remains accepted even while
         * shown; it still cannot become a target or a surface permission. */
        mrwf_setup(TRUE);ngl_word(mrwf_node(i),0xD8u,0x18u);
        CHECK(mrw_read(17u,&mrwf->common.doc,NULL,out));
        CHECK(!mrw_target_path(&out->layout,out->layout.node[i].widget) &&
            !mrw_surface(out,out->layout.node[i].widget));
    }
    static const uint32_t inconsistent_root[]={0u,8u,0x10u};
    for(unsigned n=0u;n<sizeof(inconsistent_root)/sizeof(inconsistent_root[0]);++n) {
        mrwf_setup(FALSE);
        for(unsigned i=MRW_DELETE_BUTTON;i<=MRW_OVERWRITE_BUTTON;++i)
            ngl_word(mrwf_node(i),0xD8u,8u);
        ngl_word(mrwf_node(MRW_WINDOW),0xD8u,0x26020u|inconsistent_root[n]);
        mrwf_refused(out);
    }
    /* Both raw8 and raw18 are individually valid CLOSED metadata. A
     * transition during either final pass must nevertheless reject the
     * whole source, rather than publishing a cached accepted flag. */
    for(unsigned pass=1u;pass<=2u;++pass)
        for(unsigned i=MRW_DELETE_BUTTON;i<=MRW_OVERWRITE_BUTTON;++i) {
            mrwf_setup(FALSE);
            for(unsigned j=MRW_DELETE_BUTTON;j<=MRW_OVERWRITE_BUTTON;++j)
                ngl_word(mrwf_node(j),0xD8u,8u);
            uintptr_t at=(uintptr_t)mrwf_node(i)+0xD8u;uint32_t changed=0x18u;
            ngl_change(at,at,&changed,sizeof(changed),pass);mrwf_refused(out);
            CHECK(rds_last.reason==6u && rds_last.pass==pass);ngl_stop_change();
        }
}
#ifndef MAP_RULES_PRESET_SOURCE_SELFTEST_FIXTURE_ONLY
int main(void) {
    mrwf=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*mrwf));
    MrwSource *out=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*out));
    if(!mrwf || !out)return 2;
    mrwf_positive(out);mrwf_hidden_only(out);mrwf_separate_layers(out);mrwf_surface_current(out);mrwf_mutations(out);mrwf_final_races(out);mrwf_parent_return(out);mrwf_highbits(out);
    mrwf_closed_footer_flags(out);
    CHECK(!rds_current && !ngl_private_reads);mgr_private_controller=0;
    SecureZeroMemory(out,sizeof(*out));HeapFree(GetProcessHeap(),0,out);
    SecureZeroMemory(mrwf,sizeof(*mrwf));HeapFree(GetProcessHeap(),0,mrwf);
    printf("map_rules_preset_source_selftest checks=%u failures=%u; actual modal/layout/source/RDS; no game/native/private values\n",mrwf_checks,mrwf_failures);
    return mrwf_failures?1:0;
}
#endif

/* Synthetic owned-memory lobby + Rules view. Reuse the production session,
 * supplied model and public Vars readers. The only extra read substitution
 * is dynamic registration DWORD83529A8. No native UI, getter or game action. */
#define EU5ACCESS_MAP_RULES_VIEW
#define EU5ACCESS_RULES_CONTENT_DISABLED 1
#define EU5ACCESS_MAP_RULES_BINDING
#define EU5ACCESS_MAP_RULES_ACTIVATION
#define EU5ACCESS_MAP_LIST_CLOSE
#define MAP_CONTENT_SELFTEST_FIXTURE_ONLY
#include "map_content_selftest.c"
#undef MAP_CONTENT_SELFTEST_FIXTURE_ONLY
#undef EU5ACCESS_MAP_RULES_VIEW
#undef EU5ACCESS_MAP_LIST_CLOSE
/* This view fixture deliberately omits Rules/Close actor dependencies. */
static BOOL mlc_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,
                          uintptr_t *root,uintptr_t *special) {
    (void)r;(void)button;(void)context;(void)root;(void)special;return FALSE;
}
static BOOL mpl_close_request_family(const ActivationRequest *r) {(void)r;return FALSE;}

static uint32_t mgr_fixture_type=421u;
static uintptr_t mgr_private_controller;
static unsigned mgr_private_reads;
static BOOL mgr_fixture_read(uintptr_t at,void *out,SIZE_T size) {
    if(at==ngl_fixture_base+0x83529A8u && size==4u) {memcpy(out,&mgr_fixture_type,4);return TRUE;}
    if(mgr_private_controller && at>=mgr_private_controller+0x50u && at<mgr_private_controller+0x100u) {
        ++mgr_private_reads;return FALSE;
    }
    return read_exact(at,out,size);
}
#define read_exact mgr_fixture_read
#include "map_rules_view.inc"
#undef read_exact
static BOOL mgr_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,
                          uintptr_t *root,uintptr_t *special) {
    (void)r;(void)button;(void)context;(void)root;(void)special;return FALSE;
}

typedef struct MgrFixture {
    MpfFixture base;
    MapDocument doc;
    _Alignas(8) unsigned char app[0x560],context[0x4D0],root[0x300],layer[0x300],window[0x300];
    _Alignas(8) unsigned char controller[0x100],supply[0x110],record[128],foreign[0x100];
    _Alignas(8) unsigned char canvas[0xA0],table[0x70],animation[0x2A8],relocated[128];
} MgrFixture;
static void mgr_vector(unsigned char *object,unsigned field,uintptr_t array,unsigned count) {
    ngl_ptr(object,field,array);ngl_word(object,field+8u,count);ngl_word(object,field+12u,count);
}
static unsigned mgr_tab_slot(void) {return mp_vars_tab_hash()&7u;}
static void mgr_tab(MgrFixture *f,const char *value) {
    ZeroMemory(f->base.vars_entries,sizeof(f->base.vars_entries));
    if(value) {
        unsigned char *entry=f->base.vars_entries[mgr_tab_slot()];entry[4]=1u;
        fixture_pdx(entry+8u,"tab");fixture_pdx(entry+24u,value);
    }
    ngl_word(f->base.game_lobby,0x520u,value?1u:0u);
}
static void mgr_init(MgrFixture *f) {
    ZeroMemory(f,sizeof(*f));mpf_init(&f->base);mgr_fixture_type=421u;mgr_private_reads=0;
    memcpy(f->app,f->base.lobby.app,sizeof(f->base.lobby.app));ngl_app=(uintptr_t)f->app;
    memcpy(f->context,f->base.lobby.context,sizeof(f->base.lobby.context));
    memcpy(f->root,f->base.lobby.root,sizeof(f->base.lobby.root));
    memcpy(f->layer,f->base.lobby.layer,sizeof(f->base.lobby.layer));
    uintptr_t context=(uintptr_t)f->context,root=(uintptr_t)f->root,layer=(uintptr_t)f->layer;
    ngl_ptr(f->context,0xD8u,root);ngl_ptr(ngl_roots,0,context);
    ngl_ptr(f->root,0xE0u,context);ngl_word(f->root,0x100u,2u);ngl_word(f->root,0x244u,UINT32_MAX);
    ngl_ptr(f->layer,0xE0u,context);ngl_ptr(f->layer,0xF0u,root);
    ngl_word(f->layer,0x100u,512u);ngl_word(f->layer,0x244u,UINT32_MAX);
    f->base.lobby.root_children[0]=layer;
    ngl_ptr(f->base.lobby.owner,0xF0u,layer);ngl_ptr(f->base.lobby.owner,0xE0u,context);
    ngl_ptr(f->base.lobby.tool,0xF0u,root);ngl_ptr(f->base.lobby.tool,0xE0u,context);
    for(unsigned i=0;i<273u;++i) {
        ngl_ptr(f->base.lobby.spare[i],0xF0u,layer);ngl_ptr(f->base.lobby.spare[i],0xE0u,context);
    }
    for(unsigned i=0;i<80u;++i)ngl_ptr(f->base.widget[i],0xE0u,context);
    ngl_node(f->window,WINDOW_VTABLE_RVA,"game_rules",layer,context,0x26038u);
    ngl_word(f->window,0x244u,UINT32_MAX);f->base.lobby.layer_children[273]=(uintptr_t)f->window;
    ngl_ptr(f->app,0x558u,(uintptr_t)f->controller);
    ngl_ptr(f->controller,0,ngl_fixture_base+0x641E1F8u);
    ngl_ptr(f->controller,0x10u,ngl_fixture_base+0x641E638u);
    ngl_ptr(f->controller,0x28u,(uintptr_t)f->window);
    ngl_ptr(f->window,0xE8u,(uintptr_t)f->supply);
    mgr_vector(f->supply,0x90u,(uintptr_t)f->record,1u);
    ngl_ptr(f->record,0,(uintptr_t)f->controller);ngl_word(f->record,0x38u,mgr_fixture_type);
    f->record[0x30u]=1u;f->record[0x3Cu]=1u;
    mgr_tab(f,NULL);CHECK(mp_snapshot(&f->doc));
    CHECK(f->doc.layout.proof.session.app==(uintptr_t)f->app && f->doc.layout.proof.context==context);
    mgr_private_controller=(uintptr_t)f->controller;
}
static void mgr_open(MgrFixture *f) {
    ngl_word(f->window,0xD8u,0x26020u);mgr_tab(f,"GameRules");
    ngl_word(f->base.game_lobby,0x508u,3u);
}
static void mgr_rejected(MgrFixture *f) {
    MgrView out;memset(&out,0xCC,sizeof(out));
    CHECK(!mgr_view_snapshot(&f->doc,&out));CHECK(ngl_zero(&out,sizeof(out)));
    CHECK(!mgr_private_reads);
}
static void mgr_positive(MgrFixture *f) {
    MgrView closed,opened,again;
    CHECK(mgr_view_snapshot(&f->doc,&closed));
    CHECK(closed.state==MGR_CLOSED && closed.controller==(uintptr_t)f->controller &&
        closed.window==(uintptr_t)f->window && closed.context==(uintptr_t)f->context &&
        closed.root==(uintptr_t)f->root && closed.layer==(uintptr_t)f->layer && closed.path_count==3u);
    CHECK(closed.type==421u && closed.window_standard_family && closed.record==(uintptr_t)f->record);
    CHECK(closed.vars.known && !closed.vars.selected && mgr_view_failure_stage==MGR_VIEW_OK);
    mgr_open(f);CHECK(mgr_view_snapshot(&f->doc,&opened));
    CHECK(opened.state==MGR_OPEN && opened.vars.selected && opened.vars.generation!=closed.vars.generation);
    CHECK(mgr_view_same_identity(&closed,&opened));
    memcpy(f->relocated,f->record,64u);ngl_ptr(f->supply,0x90u,(uintptr_t)f->relocated);
    CHECK(mgr_view_snapshot(&f->doc,&again) && again.record==(uintptr_t)f->relocated);
    CHECK(mgr_view_same_identity(&opened,&again));
    ngl_ptr(f->controller,0x58u,UINTPTR_MAX);ngl_word(f->controller,0x60u,UINT32_MAX);
    CHECK(mgr_view_snapshot(&f->doc,&again) && !mgr_private_reads);
    ngl_ptr(f->window,0,ngl_fixture_base+UBER_WIDGET_VTABLE_RVA);
    CHECK(mgr_view_snapshot(&f->doc,&again) && !again.window_standard_family && again.state==MGR_OPEN);
    CHECK(!mgr_view_same_identity(&opened,&again));
    mgr_init(f);mgr_fixture_type=77u;ngl_word(f->record,0x38u,77u);
    CHECK(mgr_view_snapshot(&f->doc,&again) && again.type==77u);
    CHECK(!mgr_view_snapshot(NULL,&again) && ngl_zero(&again,sizeof(again)));
    CHECK(!mgr_view_snapshot(&f->doc,NULL));CHECK(!mgr_view_same_identity(NULL,&opened));
    again=opened;again.state=MGR_UNKNOWN;CHECK(!mgr_view_same_identity(&opened,&again));
    CHECK(!mgr_private_reads);
}
#define MGR_REJECT_MUTATION(expr) do {mgr_init(f);expr;mgr_rejected(f);} while(0)
static void mgr_mutations(MgrFixture *f) {
    MGR_REJECT_MUTATION(ngl_ptr(f->controller,0,ngl_fixture_base+0x641E200u));
    CHECK(mgr_view_failure_stage==MGR_VIEW_CONTROLLER);
    MGR_REJECT_MUTATION(ngl_ptr(f->controller,0x10u,ngl_fixture_base+0x641E640u));
    MGR_REJECT_MUTATION(ngl_ptr(f->controller,0x28u,0));CHECK(mgr_view_failure_stage==MGR_VIEW_WINDOW);
    MGR_REJECT_MUTATION(ngl_ptr(f->window,0,ngl_fixture_base+BUTTON_VTABLE_RVA));
    MGR_REJECT_MUTATION(strcpy((char *)f->window+0x198u,"foreign_window"));
    MGR_REJECT_MUTATION(ngl_ptr(f->window,0xE0u,(uintptr_t)f->base.lobby.context));
    MGR_REJECT_MUTATION(ngl_roots[8]=0);CHECK(mgr_view_failure_stage==MGR_VIEW_ROOTS);
    MGR_REJECT_MUTATION(ngl_ptr(ngl_roots,16u,(uintptr_t)f->context);ngl_roots[24]=1u);
    MGR_REJECT_MUTATION(mgr_fixture_type=UINT32_MAX);
    MGR_REJECT_MUTATION(ngl_ptr(f->record,0,(uintptr_t)f->controller+0x10u));
    CHECK(mgr_view_failure_stage==MGR_VIEW_SUPPLY);
    MGR_REJECT_MUTATION(f->record[0x30u]=0u);
    MGR_REJECT_MUTATION(f->record[0x30u]=3u);
    MGR_REJECT_MUTATION(f->record[0x3Cu]=0u);
    MGR_REJECT_MUTATION(ngl_ptr(f->record,0,0));
    MGR_REJECT_MUTATION(memcpy(f->record+64u,f->record,64u);mgr_vector(f->supply,0x90u,(uintptr_t)f->record,2u));
    MGR_REJECT_MUTATION(ngl_word(f->supply,0x98u,0u));
    MGR_REJECT_MUTATION(ngl_ptr(f->base.lobby.model,0x60u,(uintptr_t)f->foreign));
    MGR_REJECT_MUTATION(ngl_ptr(f->base.lobby.record,64u,(uintptr_t)f->foreign));
    MGR_REJECT_MUTATION(ngl_word(f->base.game_lobby,0x524u,6u));
    MGR_REJECT_MUTATION(mgr_tab(f,"GameRules"));CHECK(mgr_view_failure_stage==MGR_VIEW_VISIBILITY);
    MGR_REJECT_MUTATION(ngl_word(f->window,0xD8u,0x26020u));
    MGR_REJECT_MUTATION(ngl_word(f->window,0xD8u,0x26028u));
    MGR_REJECT_MUTATION(ngl_word(f->window,0xD8u,0x26030u));
    MGR_REJECT_MUTATION(f->context[0x168u]=8u);CHECK(mgr_view_busy);
    mgr_init(f);MgrView idle={0};CHECK(mgr_view_snapshot(&f->doc,&idle) && !mgr_view_busy);
    MGR_REJECT_MUTATION(ngl_ptr(f->window,0xE0u,(uintptr_t)f->base.lobby.context));CHECK(!mgr_view_busy);
    MGR_REJECT_MUTATION(ngl_ptr(f->window,0xF0u,(uintptr_t)f->window));
    MGR_REJECT_MUTATION(f->base.lobby.layer_children[273]=(uintptr_t)f->base.lobby.spare[272]);
    MGR_REJECT_MUTATION(f->base.lobby.layer_children[272]=(uintptr_t)f->window);
    MGR_REJECT_MUTATION(ngl_word(f->layer,0xD8u,0x4130u));
    CHECK(mgr_view_failure_stage==MGR_VIEW_PATH);
    MGR_REJECT_MUTATION(ngl_word(f->root,0xD8u,0x4130u));
    MGR_REJECT_MUTATION(ngl_word(f->layer,0x100u,273u));
    mgr_init(f);mgr_open(f);ngl_ptr(f->context,0xC8u,(uintptr_t)f->canvas);
    ngl_word(f->window,0x244u,0u);mgr_vector(f->canvas,0x88u,(uintptr_t)f->table,1u);
    ngl_word(f->table,0x28u,UINT32_MAX);ngl_word(f->table,0x2Cu,UINT32_MAX);
    MgrView live;CHECK(mgr_view_snapshot(&f->doc,&live) && live.state==MGR_OPEN);
    mgr_vector(f->canvas,8u,(uintptr_t)f->animation,1u);ngl_word(f->table,0x28u,0u);
    f->animation[0x2A0u]=1u;mgr_rejected(f);CHECK(mgr_view_failure_stage==MGR_VIEW_CANVAS);
    f->animation[0x2A0u]=0u;f->animation[0x2A1u]=1u;mgr_rejected(f);
    f->animation[0x2A1u]=0u;CHECK(mgr_view_snapshot(&f->doc,&live));
    ngl_word(f->window,0x244u,1u);mgr_rejected(f);
}
static void mgr_frame_races(MgrFixture *f) {
    MgrView out;uint16_t changed=8u;
    mgr_init(f);memcpy(f->context+0x4C4u,&changed,2u);
    changed=9u;
    ngl_change((uintptr_t)f->context+0x4C4u,(uintptr_t)f->context+0x4C4u,&changed,2u,1u);
    mgr_rejected(f);CHECK(mgr_view_failure_stage==MGR_VIEW_FINAL && mgr_view_busy);ngl_stop_change();
    mgr_init(f);ngl_change((uintptr_t)f->context+0x4C4u,(uintptr_t)f->context+0x4C4u,&changed,2u,2u);
    CHECK(mgr_view_snapshot(&f->doc,&out) && out.frame==changed && !mgr_view_busy);ngl_stop_change();
    mgr_init(f);uint32_t flags=0x26018u;
    ngl_change((uintptr_t)f->window+0xD8u,(uintptr_t)f->window+0xD8u,&flags,4u,3u);
    mgr_rejected(f);ngl_stop_change();
}
#ifndef MAP_RULES_VIEW_SELFTEST_FIXTURE_ONLY
int main(void) {
    MgrFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    mgr_init(f);mgr_positive(f);mgr_mutations(f);mgr_frame_races(f);
    mgr_private_controller=0;SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    printf("map_rules_view_selftest: %u checks PASS\n",ngl_checks);return 0;
}
#endif

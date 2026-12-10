/* Synthetic complete tab events and the measured ten-node country-panel
 * path. No EU5, native calls, input, focus changes, getters or campaign start.
 * Reuse the actual typed lobby fixture; neither owner nor fresh MapDocument
 * validation is replaced by a TRUE stub. Root runs the selected build batch.
 */
/* The reused Core sees the base binder intentionally suppressed until its
 * RPM substitute exists. Defer dependent binders too; this fixture only
 * studies a binding and must not instantiate either resident actor. */
#define EU5ACCESS_MAP_COUNTRY_TAB_BINDING
#define EU5ACCESS_MAP_START_BINDING
#define EU5ACCESS_MAP_COUNTRY_TAB_ACTIVATION
#define EU5ACCESS_MAP_START_ACTIVATION
#define MAP_BINDING_SELFTEST_FIXTURE_ONLY
#include "map_binding_selftest.c"
#undef MAP_BINDING_SELFTEST_FIXTURE_ONLY
#undef EU5ACCESS_MAP_COUNTRY_TAB_BINDING
#include "map_country_tab_binding.inc"
static BOOL mpt_menu_state(const ActivationRequest *request,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    (void)request;(void)button;(void)context;(void)root;(void)special;return FALSE;
}
static BOOL mps_menu_state(const ActivationRequest *request,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    (void)request;(void)button;(void)context;(void)root;(void)special;return FALSE;
}
typedef struct MptFixture {
    MpbFixture base;
    _Alignas(8) unsigned char button[5][0xA20],manager[5][0x180],mode[5][0x20];
    _Alignas(8) unsigned char action[5][0x270],callback[5][24],callback_record[5][72];
    _Alignas(8) unsigned char expression[5][0xD0],dependency[5][8],button_data[5][0x110],button_record[5][64];
    _Alignas(8) unsigned char node[8][0x210],node_data[8][0x110],node_record[8][64],spare[24][0x210];
    uintptr_t children[8][MP_CHILD_LIMIT],button_children[5][3];
} MptFixture;
static void mpt_init(MptFixture *f) {
    ZeroMemory(f,sizeof(*f));mpb_init(&f->base);
    uintptr_t context=f->base.doc.layout.proof.context,owner=f->base.doc.layout.proof.owner;
    const unsigned vt[8]={TESTER_ROW_VTABLE_RVA,UBER_WIDGET_VTABLE_RVA,0x630FE00u,
        0x630FE00u,UBER_WIDGET_VTABLE_RVA,0x630FE00u,0x630FE00u,UBER_WIDGET_VTABLE_RVA};
    const unsigned counts[8]={5u,1u,3u,7u,2u,1u,1u,1u};
    const unsigned flags[8]={0x4020u,0x4020u,0x4020u,0x4020u,0x4000u,0x4020u,0x4020u,0x6020u};
    const unsigned slots[8]={0u,0u,2u,0u,0u,0u,0u,0u};
    for(unsigned i=0;i<8u;++i) {
        uintptr_t parent=i==7u?owner:(uintptr_t)f->node[i+1u];
        ngl_node(f->node[i],vt[i],i==5u?"lobby_left_panel":NULL,parent,context,flags[i]);
        mpb_vector(f->node[i],0xF8u,(uintptr_t)f->children[i],counts[i]);
        ngl_ptr(f->node[i],0xE8u,(uintptr_t)f->node_data[i]);f->node_data[i][0x101u]=1u;
        /* An unresolved375 record is safe; the exact supplied value must be
         * found once at the owner, never shadowed by an ancestor or button. */
        ngl_word(f->node_record[i],0x38u,375u);
        mpb_vector(f->node_data[i],0x90u,(uintptr_t)f->node_record[i],1u);
        if(i) f->children[i][slots[i]]=(uintptr_t)f->node[i-1u];
    }
    f->base.map.child[MPP_OWNER][0]=(uintptr_t)f->node[7];
    unsigned spare=0;
    for(unsigned i=1;i<8u;++i) for(unsigned j=0;j<counts[i];++j) if(!f->children[i][j]) {
        CHECK(spare<24u);ngl_node(f->spare[spare],UBER_WIDGET_VTABLE_RVA,NULL,
            (uintptr_t)f->node[i],context,0x4028u);f->children[i][j]=(uintptr_t)f->spare[spare++];
    }
    for(unsigned tab=0;tab<MPT_TAB_COUNT;++tab) {
        uintptr_t button=(uintptr_t)f->button[tab];
        ngl_node(f->button[tab],BUTTON_VTABLE_RVA,NULL,(uintptr_t)f->node[0],context,0x4000u);
        f->children[0][tab]=button;mpb_vector(f->button[tab],0xF8u,(uintptr_t)f->button_children[tab],3u);
        for(unsigned j=0;j<3u;++j) {
            CHECK(spare<24u);ngl_node(f->spare[spare],j==2u?TEXT_VTABLE_RVA:UBER_WIDGET_VTABLE_RVA,NULL,
                button,context,0x4020u);f->button_children[tab][j]=(uintptr_t)f->spare[spare++];
        }
        ngl_ptr(f->button[tab],0xE8u,(uintptr_t)f->button_data[tab]);f->button_data[tab][0x101u]=1u;
        ngl_word(f->button_record[tab],0x38u,375u);
        mpb_vector(f->button_data[tab],0x90u,(uintptr_t)f->button_record[tab],1u);
        ngl_ptr(f->button[tab],0xA00u,(uintptr_t)f->manager[tab]);
        ngl_ptr(f->manager[tab],0,ngl_fixture_base+0x62FA988u);
        ngl_ptr(f->manager[tab],0x88u,(uintptr_t)f->mode[tab]);
        ngl_ptr(f->mode[tab],0,ngl_fixture_base+0x631D9B8u);ngl_ptr(f->mode[tab],0x10u,button);
        mpb_vector(f->button[tab],0xA08u,(uintptr_t)f->action[tab],1u);
        mpb_vector(f->action[tab],0,(uintptr_t)f->callback_record[tab],1u);f->action[tab][0xD0u]=3u;
        ngl_ptr(f->callback_record[tab],0x40u,(uintptr_t)f->callback[tab]);
        ngl_ptr(f->callback[tab],0,ngl_fixture_base+0x630B4B0u);ngl_ptr(f->callback[tab],8u,button);
        ngl_ptr(f->callback[tab],0x10u,(uintptr_t)f->expression[tab]);
        ngl_word(f->expression[tab],0x38u,3u);ngl_ptr(f->expression[tab],0x40u,ngl_fixture_base+mpt_wrapper(tab));
        ngl_word(f->expression[tab],0x58u,375u);ngl_word(f->dependency[tab],0,375u);
        mpb_vector(f->expression[tab],0xB8u,(uintptr_t)f->dependency[tab],1u);
    }
    ngl_ptr(f->base.game_lobby,0x518u,(uintptr_t)f->base.map.vars_entries);
    ngl_word(f->base.game_lobby,0x524u,7u);
    CHECK(mp_snapshot(&f->base.doc) && f->base.doc.vars.known && f->base.doc.vars.type==375u);
}
#define MPT_REJECT(f,tab) do {MpCountryTabBinding rejected;memset(&rejected,0xCC,sizeof(rejected)); \
    CHECK(!mpt_button_binding_sample(&(f)->base.doc,(uintptr_t)(f)->button[tab],tab,&rejected)); \
    CHECK(ngl_zero(&rejected,sizeof(rejected))); \
    CHECK(!mpt_button_binding(&(f)->base.doc,(uintptr_t)(f)->button[tab],tab));mpt_init(f);} while(0)
static void mpt_positive(MptFixture *f) {
    MpCountryTabBinding binding,again;
    for(unsigned tab=0;tab<MPT_TAB_COUNT;++tab) {
        CHECK(mpt_button_binding_sample(&f->base.doc,(uintptr_t)f->button[tab],tab,&binding));
        CHECK(mpt_button_binding(&f->base.doc,(uintptr_t)f->button[tab],tab));
        CHECK(binding.event.kind==tab && binding.event.callback_count==1u && binding.event.depth==10u && binding.event.resolved==10u);
        CHECK(binding.event.target==(uintptr_t)f->base.game_lobby && binding.event.type==375u);
        CHECK(binding.event.callback[0].expression.wrapper==ngl_fixture_base+mpt_wrapper(tab));
        CHECK(binding.event.callback[0].expression.kind==3 && !binding.event.callback[0].expression.flag);
        CHECK(binding.path[1].child[tab]==binding.event.button && binding.path[9].address==f->base.doc.layout.proof.owner);
        memset(f->action[tab]+0xD1u,0xAB,3u);
        CHECK(mpt_button_binding_sample(&f->base.doc,(uintptr_t)f->button[tab],tab,&again));
        CHECK(mpt_binding_matches(&binding,&again));
        /* D0 is a stamped BYTE. Binding does not pretend that native enabled
         * or the user's foreground window has been proved by this read. */
        f->action[tab][0xD0u]=0u;
        CHECK(mpt_button_binding_sample(&f->base.doc,(uintptr_t)f->button[tab],tab,&again));
        CHECK(!mpt_binding_matches(&binding,&again));f->action[tab][0xD0u]=3u;
    }
    CHECK(!mpt_button_binding_sample(NULL,(uintptr_t)f->button[0],0,&binding));
    CHECK(!mpt_button_binding_sample(&f->base.doc,0,0,&binding));
    CHECK(!mpt_button_binding_sample(&f->base.doc,(uintptr_t)f->button[0],5u,&binding));
    CHECK(!mpt_button_binding_sample(&f->base.doc,(uintptr_t)f->button[0],0,NULL));
    CHECK(!mpt_binding_matches(NULL,&binding));CHECK(!mpt_wrapper(5u));
    /* Native focus/foreground remain the actor's separate preconditions.
     * This read-only binding neither changes nor infers them. */
    ngl_ptr(f->base.map.lobby.context,0x118u,(uintptr_t)f->base.map.lobby.spare[0]);
    CHECK(mpt_button_binding(&f->base.doc,(uintptr_t)f->button[0],0));
    CHECK(!mpb_private_reads);mpt_init(f);
}
static void mpt_negative(MptFixture *f) {
    for(unsigned tab=0;tab<MPT_TAB_COUNT;++tab) {
        ngl_ptr(f->expression[tab],0x40u,ngl_fixture_base+mpt_wrapper((tab+1u)%MPT_TAB_COUNT));MPT_REJECT(f,tab);
        ngl_word(f->expression[tab],0x38u,4u);MPT_REJECT(f,tab);
        f->expression[tab][0x5Cu]=1u;MPT_REJECT(f,tab);
        ngl_word(f->expression[tab],0x58u,1297u);MPT_REJECT(f,tab);
        ngl_word(f->dependency[tab],0,1297u);MPT_REJECT(f,tab);
        ngl_word(f->expression[tab],0x64u,1u);MPT_REJECT(f,tab);
        ngl_word(f->expression[tab],0x34u,1u);MPT_REJECT(f,tab);
        mpb_vector(f->expression[tab],0x18u,(uintptr_t)f->dependency[tab],1u);MPT_REJECT(f,tab);
        mpb_vector(f->expression[tab],0xA0u,(uintptr_t)f->dependency[tab],1u);MPT_REJECT(f,tab);
        ngl_ptr(f->callback[tab],8u,(uintptr_t)f->button[(tab+1u)%MPT_TAB_COUNT]);MPT_REJECT(f,tab);
    }
    ngl_word(f->action[0],12u,2u);MPT_REJECT(f,0);
    ngl_word(f->button[0],0xA14u,2u);MPT_REJECT(f,0);
    ngl_word(f->action[0],0xB8u,1u);MPT_REJECT(f,0);
    ngl_ptr(f->action[0],0xC0u,(uintptr_t)f->base.map.lobby.spare[0]);MPT_REJECT(f,0);
    ngl_ptr(f->action[0],0xC8u,(uintptr_t)f->base.map.lobby.spare[0]);MPT_REJECT(f,0);
    f->action[0][0x268u]=1u;MPT_REJECT(f,0);
    for(unsigned i=0;i<6u;++i) {
        const unsigned groups[6]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
        mpb_vector(f->button[0],groups[i],(uintptr_t)f->callback_record[0],1u);MPT_REJECT(f,0);
    }
    ngl_ptr(f->manager[0],0x10u,(uintptr_t)f->mode[0]);MPT_REJECT(f,0);
    ngl_ptr(f->manager[0],0x130u,(uintptr_t)f->mode[0]);MPT_REJECT(f,0);
    ngl_ptr(f->manager[0],0x170u,(uintptr_t)f->mode[0]);MPT_REJECT(f,0);
    ngl_word(f->mode[0],0x18u,1u);MPT_REJECT(f,0);
    ngl_ptr(f->mode[0],0x10u,(uintptr_t)f->button[1]);MPT_REJECT(f,0);
    mpb_callback_function=ngl_fixture_base+0x329F550u;MPT_REJECT(f,0);
    f->button_record[0][0x30u]=3u;MPT_REJECT(f,0);
    f->button_record[0][0x30u]=1u;f->button_record[0][0x3Cu]=1u;
    ngl_ptr(f->button_record[0],0,(uintptr_t)f->base.game_lobby);MPT_REJECT(f,0);
    f->node_record[0][0x30u]=1u;f->node_record[0][0x3Cu]=1u;
    ngl_ptr(f->node_record[0],0,(uintptr_t)f->base.game_lobby);MPT_REJECT(f,0);
    ngl_ptr(f->base.game_lobby,0,ngl_fixture_base+0x647BAA0u);MPT_REJECT(f,0);
    f->base.map.lobby.record[64u+0x30u]=0u;MPT_REJECT(f,0);
    ngl_word(f->button[0],0xD8u,0x4008u);MPT_REJECT(f,0);
    ngl_ptr(f->button[0],0xE0u,(uintptr_t)f->base.map.lobby.spare[0]);MPT_REJECT(f,0);
    ngl_ptr(f->button[0],0xF0u,(uintptr_t)f->node[1]);MPT_REJECT(f,0);
    f->children[0][0]=(uintptr_t)f->button[1];MPT_REJECT(f,0);
    ngl_word(f->node[0],0x104u,4u);MPT_REJECT(f,0);
    ngl_word(f->node[2],0xD8u,0x4038u);MPT_REJECT(f,0);
    ngl_word(f->node[4],0x110u,0u);MPT_REJECT(f,0);
    strcpy((char *)f->node[5]+0x198u,"other_panel");MPT_REJECT(f,0);
    ngl_ptr(f->node[5],0xF0u,(uintptr_t)f->node[4]);MPT_REJECT(f,0);
    ngl_ptr((unsigned char *)f->button_children[0][0],0xF0u,(uintptr_t)f->node[0]);MPT_REJECT(f,0);
}
static void mpt_races(MptFixture *f) {
    unsigned char enabled=1u;
    ngl_change((uintptr_t)f->action[0]+0xD0u,(uintptr_t)f->action[0]+0xD0u,&enabled,1u,1u);
    CHECK(!mpt_button_binding(&f->base.doc,(uintptr_t)f->button[0],0));mpt_init(f);
    uintptr_t wrapper=ngl_fixture_base+mpt_wrapper(1u);
    ngl_change((uintptr_t)f->expression[0]+0x40u,(uintptr_t)f->expression[0]+0x40u,&wrapper,8u,1u);
    CHECK(!mpt_button_binding(&f->base.doc,(uintptr_t)f->button[0],0));mpt_init(f);
    uintptr_t other=(uintptr_t)f->button[1];
    ngl_change((uintptr_t)&f->children[0][0],(uintptr_t)&f->children[0][0],&other,8u,1u);
    CHECK(!mpt_button_binding(&f->base.doc,(uintptr_t)f->button[0],0));mpt_init(f);
    ngl_fail_address=(uintptr_t)f->callback[0]+0x10u;MpCountryTabBinding rejected;
    memset(&rejected,0xCC,sizeof(rejected));
    CHECK(!mpt_button_binding_sample(&f->base.doc,(uintptr_t)f->button[0],0,&rejected));
    CHECK(ngl_zero(&rejected,sizeof(rejected)));mpt_init(f);
}
int main(void) {
    MptFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    mpt_init(f);mpt_positive(f);mpt_negative(f);mpt_races(f);
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    printf("map_country_tab_binding_selftest: %u checks PASS\n",ngl_checks);return 0;
}

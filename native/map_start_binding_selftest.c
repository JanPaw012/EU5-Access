/* Complete start-event binding only over actual typed lobby fixtures.
 * No EU5, CanJoin/Ready call, activation, native input or campaign start. */
/* Defer the dependent binders while reused Core suppresses the base binder.
 * This complete-event fixture does not instantiate either resident actor;
 * generic Core routes explicitly refuse both kinds of activation below. */
#define EU5ACCESS_MAP_COUNTRY_TAB_BINDING
#define EU5ACCESS_MAP_START_BINDING
#define EU5ACCESS_MAP_COUNTRY_TAB_ACTIVATION
#define EU5ACCESS_MAP_START_ACTIVATION
#define MAP_BINDING_SELFTEST_FIXTURE_ONLY
#include "map_binding_selftest.c"
#undef MAP_BINDING_SELFTEST_FIXTURE_ONLY
#undef EU5ACCESS_MAP_START_BINDING
#define read_exact mpb_read
#include "map_start_binding.inc"
#undef read_exact
static BOOL mpt_menu_state(const ActivationRequest *request,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    (void)request;(void)button;(void)context;(void)root;(void)special;return FALSE;
}
static BOOL mps_menu_state(const ActivationRequest *request,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    (void)request;(void)button;(void)context;(void)root;(void)special;return FALSE;
}
typedef struct MpsFixture {
    MpbFixture base;
    _Alignas(8) unsigned char button[2][0xA20],manager[2][0x180],mode[2][0x20],action[2][0x270];
    _Alignas(8) unsigned char callback[2][5][24],callback_record[2][5][72],expression[2][5][0xD0],dependency[2][5][8];
    _Alignas(8) unsigned char argument[2][32],literal[2][48],box[2][0x210],caption[2][0x210],spare[2][4][0x210];
    _Alignas(8) unsigned char button_data[2][0x110],button_record[2][3][64],box_data[2][0x110],box_record[2][64];
    uintptr_t box_child[2][5],button_child[2][1];
} MpsFixture;
static void mps_visible_mode(MpsFixture *f,unsigned active) {
    for(unsigned mode=0;mode<2u;++mode) {
        ngl_word(f->box[mode],0xD8u,mode==active?0x24020u:0x24038u);
        ngl_word(f->button[mode],0xD8u,mode==active?0x24000u:0x24018u);
        ngl_word(f->caption[mode],0xD8u,mode==active?0x6020u:0x6028u);
    }
}
static void mps_init(MpsFixture *f) {
    ZeroMemory(f,sizeof(*f));mpb_init(&f->base);
    uintptr_t owner=f->base.doc.layout.proof.owner,context=f->base.doc.layout.proof.context;
    for(unsigned mode=0;mode<2u;++mode) {
        uintptr_t box=(uintptr_t)f->box[mode],button=(uintptr_t)f->button[mode];
        ngl_node(f->box[mode],UBER_WIDGET_VTABLE_RVA,NULL,owner,context,0x24020u);
        ngl_node(f->button[mode],BUTTON_VTABLE_RVA,NULL,box,context,0x24000u);
        ngl_node(f->caption[mode],TEXT_VTABLE_RVA,NULL,button,context,0x6020u);
        mpb_vector(f->box[mode],0xF8u,(uintptr_t)f->box_child[mode],5u);
        mpb_vector(f->button[mode],0xF8u,(uintptr_t)f->button_child[mode],1u);
        f->button_child[mode][0]=(uintptr_t)f->caption[mode];f->box_child[mode][2]=button;
        for(unsigned j=0,spare=0;j<5u;++j) if(j!=2u) {
            ngl_node(f->spare[mode][spare],UBER_WIDGET_VTABLE_RVA,NULL,box,context,0x4020u);
            f->box_child[mode][j]=(uintptr_t)f->spare[mode][spare++];
        }
        f->base.map.child[MPP_OWNER][8u+mode]=box;
        ngl_ptr(f->button[mode],0xE8u,(uintptr_t)f->button_data[mode]);f->button_data[mode][0x101u]=1u;
        ngl_word(f->button_record[mode][0],0x38u,24u);f->button_record[mode][0][0x30u]=3u;
        f->button_record[mode][0][0x3Cu]=1u;
        ngl_word(f->button_record[mode][1],0x38u,375u);ngl_word(f->button_record[mode][2],0x38u,1297u);
        mpb_vector(f->button_data[mode],0x90u,(uintptr_t)f->button_record[mode],3u);
        ngl_ptr(f->box[mode],0xE8u,(uintptr_t)f->box_data[mode]);f->box_data[mode][0x101u]=1u;
        ngl_word(f->box_record[mode],0x38u,375u);mpb_vector(f->box_data[mode],0x90u,(uintptr_t)f->box_record[mode],1u);
        ngl_ptr(f->button[mode],0xA00u,(uintptr_t)f->manager[mode]);
        ngl_ptr(f->manager[mode],0,ngl_fixture_base+0x62FA988u);ngl_ptr(f->manager[mode],0x88u,(uintptr_t)f->mode[mode]);
        ngl_ptr(f->mode[mode],0,ngl_fixture_base+0x631D9B8u);ngl_ptr(f->mode[mode],0x10u,button);
        mpb_vector(f->button[mode],0xA08u,(uintptr_t)f->action[mode],1u);
        mpb_vector(f->action[mode],0,(uintptr_t)f->callback_record[mode],5u);f->action[mode][0xD0u]=3u;
        for(unsigned i=0;i<5u;++i) {
            const unsigned wrappers[5]={0x791DD0u,0x791E50u,0x1848580u,0x2369A30u,0xE2F930u};
            uint32_t type=i==3u?1297u:i==2u || i==4u?375u:UINT32_MAX;
            ngl_ptr(f->callback_record[mode][i],0x40u,(uintptr_t)f->callback[mode][i]);
            ngl_ptr(f->callback[mode][i],0,ngl_fixture_base+0x630B4B0u);ngl_ptr(f->callback[mode][i],8u,button);
            ngl_ptr(f->callback[mode][i],0x10u,(uintptr_t)f->expression[mode][i]);
            ngl_word(f->expression[mode][i],0x38u,3u);ngl_ptr(f->expression[mode][i],0x40u,ngl_fixture_base+wrappers[i]);
            ngl_word(f->expression[mode][i],0x58u,type);ngl_word(f->expression[mode][i],0x64u,type==UINT32_MAX?UINT32_MAX:0u);
            if(type!=UINT32_MAX) {ngl_word(f->dependency[mode][i],0,type);
                mpb_vector(f->expression[mode][i],0xB8u,(uintptr_t)f->dependency[mode][i],1u);}
            if(i==2u) {
                mpb_vector(f->expression[mode][i],0x18u,(uintptr_t)f->argument[mode],1u);
                ngl_word(f->argument[mode],4u,1u);ngl_ptr(f->argument[mode],8u,ngl_fixture_base+0xE301E0u);
                mpb_vector(f->expression[mode][i],0xA0u,(uintptr_t)f->literal[mode],1u);
                ngl_ptr(f->literal[mode],0,ngl_fixture_base+0x75C46C8u);fixture_pdx(f->literal[mode]+8u,"tab");
            }
        }
    }
    mps_visible_mode(f,0u);
    ngl_ptr(f->base.game_lobby,0x518u,(uintptr_t)f->base.map.vars_entries);ngl_word(f->base.game_lobby,0x524u,7u);
    CHECK(mp_snapshot(&f->base.doc) && f->base.doc.vars.known && f->base.doc.vars.model==(uintptr_t)f->base.game_lobby);
}
#define MPS_REJECT(f) do {MpStartBinding rejected;memset(&rejected,0xCC,sizeof(rejected)); \
    CHECK(!mps_button_binding_sample(&(f)->base.doc,&rejected));CHECK(ngl_zero(&rejected,sizeof(rejected))); \
    CHECK(!mps_button_binding(&(f)->base.doc));mps_init(f);} while(0)
static void mps_positive(MpsFixture *f) {
    for(unsigned mode=0;mode<2u;++mode) {
        MpStartBinding b,again;mps_visible_mode(f,mode);
        CHECK(mps_button_binding_sample(&f->base.doc,&b));CHECK(mps_button_binding(&f->base.doc));
        CHECK(b.active_slot==8u+mode && b.button==(uintptr_t)f->button[mode] && b.caption==(uintptr_t)f->caption[mode]);
        CHECK(b.callbacks.count==5 && b.resolved[0]==3u && b.resolved[1]==3u && b.target==f->base.doc.layout.proof.model);
        CHECK(b.game_lobby==(uintptr_t)f->base.game_lobby && b.callback[2].expression.literal[0].length==3u);
        CHECK(b.callback[2].expression.args.count==1 && b.callback[2].expression.literals.count==1);
        CHECK(b.callback[3].expression.type==1297u && b.callback[4].expression.type==375u);
        memset(f->action[mode]+0xD1u,0xDB,3u);
        CHECK(mps_button_binding_sample(&f->base.doc,&again) && mps_binding_matches(&b,&again));
        f->action[mode][0xD0u]=0u;
        CHECK(mps_button_binding_sample(&f->base.doc,&again) && !mps_binding_matches(&b,&again));
        f->action[mode][0xD0u]=3u;
    }
    MpStartBinding b;CHECK(!mps_button_binding_sample(NULL,&b));CHECK(ngl_zero(&b,sizeof(b)));
    CHECK(!mps_button_binding_sample(&f->base.doc,NULL));CHECK(!mps_binding_matches(NULL,&b));
    mps_visible_mode(f,0);ngl_ptr(f->base.map.lobby.context,0x118u,(uintptr_t)f->base.map.lobby.spare[0]);
    CHECK(mps_button_binding(&f->base.doc));CHECK(!mpb_private_reads);mps_init(f);
}
static void mps_negative(MpsFixture *f) {
    /* Both candidate paths are required; neither duplicate visibility nor a
     * different mode/disabled shape may be inferred from one flag alone. */
    ngl_word(f->box[1],0xD8u,0x24020u);ngl_word(f->button[1],0xD8u,0x24000u);
    ngl_word(f->caption[1],0xD8u,0x6020u);MPS_REJECT(f);
    ngl_word(f->box[0],0xD8u,0x24038u);ngl_word(f->button[0],0xD8u,0x24018u);
    ngl_word(f->caption[0],0xD8u,0x6028u);MPS_REJECT(f);
    ngl_word(f->button[0],0xD8u,0x24006u);MPS_REJECT(f);
    ngl_word(f->box[0],0x104u,4u);MPS_REJECT(f);
    ngl_ptr(f->caption[0],0,(uintptr_t)GetModuleHandleW(NULL)+BUTTON_VTABLE_RVA);MPS_REJECT(f);
    ngl_ptr(f->caption[1],0xF0u,(uintptr_t)f->button[0]);MPS_REJECT(f);
    ngl_word(f->box[1],0x110u,0u);MPS_REJECT(f);
    f->base.map.child[MPP_OWNER][9]=f->base.map.child[MPP_OWNER][8];MPS_REJECT(f);
    ngl_ptr(f->callback_record[0][0],0x40u,(uintptr_t)f->callback[0][1]);MPS_REJECT(f);
    ngl_word(f->action[0],12u,4u);MPS_REJECT(f);
    ngl_word(f->action[0],0xB8u,1u);MPS_REJECT(f);
    f->action[0][0x268u]=1u;MPS_REJECT(f);
    ngl_ptr(f->action[0],0xC0u,(uintptr_t)f->spare[0][0]);MPS_REJECT(f);
    ngl_ptr(f->action[0],0xC8u,(uintptr_t)f->spare[0][0]);MPS_REJECT(f);
    for(unsigned i=0;i<6u;++i) {
        const unsigned groups[6]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
        mpb_vector(f->button[0],groups[i],(uintptr_t)f->callback_record[0],1u);MPS_REJECT(f);
    }
    ngl_ptr(f->manager[0],0x10u,(uintptr_t)f->mode[0]);MPS_REJECT(f);
    ngl_ptr(f->manager[0],0x130u,(uintptr_t)f->mode[0]);MPS_REJECT(f);
    ngl_ptr(f->manager[0],0x170u,(uintptr_t)f->mode[0]);MPS_REJECT(f);
    ngl_word(f->mode[0],0x18u,1u);MPS_REJECT(f);
    ngl_ptr(f->mode[0],0x10u,(uintptr_t)f->button[1]);MPS_REJECT(f);
    mpb_callback_function=ngl_fixture_base+0x329F550u;MPS_REJECT(f);
    for(unsigned i=0;i<5u;++i) {
        ngl_word(f->expression[0][i],0x38u,4u);MPS_REJECT(f);
        ngl_ptr(f->callback[0][i],8u,(uintptr_t)f->button[1]);MPS_REJECT(f);
    }
    ngl_ptr(f->expression[0][2],0x40u,ngl_fixture_base+0x1848560u);MPS_REJECT(f);
    mpb_vector(f->expression[0][2],0xA0u,(uintptr_t)f->base.literal,2u);MPS_REJECT(f);
    ngl_word(f->argument[0],4u,2u);MPS_REJECT(f);
    ngl_ptr(f->argument[0],8u,ngl_fixture_base+0xE301F0u);MPS_REJECT(f);
    f->literal[0][8]='T';MPS_REJECT(f);
    ngl_word(f->literal[0],0x28u,1u);MPS_REJECT(f);
    ngl_word(f->dependency[0][2],0,1297u);MPS_REJECT(f);
    ngl_word(f->dependency[0][3],0,375u);MPS_REJECT(f);
    ngl_word(f->dependency[0][4],0,1297u);MPS_REJECT(f);
    f->button_record[0][1][0x30u]=1u;f->button_record[0][1][0x3Cu]=1u;
    ngl_ptr(f->button_record[0][1],0,(uintptr_t)f->base.game_lobby);MPS_REJECT(f);
    f->button_record[0][2][0x30u]=1u;f->button_record[0][2][0x3Cu]=1u;
    ngl_ptr(f->button_record[0][2],0,(uintptr_t)f->base.map.lobby.model);MPS_REJECT(f);
    f->box_record[0][0x30u]=3u;MPS_REJECT(f);
    ngl_ptr(f->base.game_lobby,0,ngl_fixture_base+0x647BAA0u);MPS_REJECT(f);
}
static void mps_races(MpsFixture *f) {
    unsigned char enabled=1u;
    ngl_change((uintptr_t)f->action[0]+0xD0u,(uintptr_t)f->action[0]+0xD0u,&enabled,1u,1u);
    CHECK(!mps_button_binding(&f->base.doc));mps_init(f);
    uint32_t flags=0x24038u;
    ngl_change((uintptr_t)f->box[0]+0xD8u,(uintptr_t)f->box[0]+0xD8u,&flags,4u,1u);
    CHECK(!mps_button_binding(&f->base.doc));mps_init(f);
    uintptr_t pointer=(uintptr_t)f->callback[0][3];
    ngl_change((uintptr_t)f->callback_record[0][4]+0x40u,(uintptr_t)f->callback_record[0][4]+0x40u,&pointer,8u,1u);
    CHECK(!mps_button_binding(&f->base.doc));mps_init(f);
    ngl_fail_address=(uintptr_t)f->literal[0]+0x28u;MpStartBinding rejected;
    memset(&rejected,0xCC,sizeof(rejected));CHECK(!mps_button_binding_sample(&f->base.doc,&rejected));
    CHECK(ngl_zero(&rejected,sizeof(rejected)));mps_init(f);
}
int main(void) {
    MpsFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    mps_init(f);mps_positive(f);mps_negative(f);mps_races(f);
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    printf("map_start_binding_selftest: %u checks PASS\n",ngl_checks);return 0;
}

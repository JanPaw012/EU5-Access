/* Rules bindings over the real synthetic lobby/root/control fixture. No EU5,
 * activation, native getter, Rules Show/Hide, input, observer or campaign. */
#define EU5ACCESS_MAP_COUNTRY_TAB_BINDING
#define EU5ACCESS_MAP_START_BINDING
#define EU5ACCESS_MAP_COUNTRY_TAB_ACTIVATION
#define EU5ACCESS_MAP_START_ACTIVATION
#define EU5ACCESS_MAP_RULES_BINDING
#define EU5ACCESS_MAP_RULES_VIEW
#define EU5ACCESS_RULES_CONTENT_DISABLED 1
#define EU5ACCESS_MAP_RULES_ACTIVATION
#define MAP_BINDING_SELFTEST_FIXTURE_ONLY
#include "map_binding_selftest.c"
#undef MAP_BINDING_SELFTEST_FIXTURE_ONLY
#undef EU5ACCESS_MAP_RULES_BINDING
#define read_exact mpb_read
#include "map_rules_binding.inc"
#undef read_exact
/* This fixture instantiates bindings only, never the country-tab/Start
 * resident actors deferred while the reused Core has no MpButtonBinding. */
static BOOL mpt_menu_state(const ActivationRequest *request,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    (void)request;(void)button;(void)context;(void)root;(void)special;return FALSE;
}
static BOOL mps_menu_state(const ActivationRequest *request,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    (void)request;(void)button;(void)context;(void)root;(void)special;return FALSE;
}

typedef struct MgrFixture {
    MpbFixture base;
    _Alignas(8) unsigned char button[2][0xA20],manager[2][0x180],mode[2][0x20],action[2][0x270];
    _Alignas(8) unsigned char callback[2][3][24],callback_record[2][3][72];
    _Alignas(8) unsigned char expression[2][3][0xD0],dependency[2][3][8];
    _Alignas(8) unsigned char argument[2][32],literal[2][2][48],literal_heap[2][2][16],string_heap[2][2][16];
    _Alignas(8) unsigned char data[2][0x110],record[2][128],holder[0x210],holder_data[0x110],holder_record[64];
    _Alignas(8) unsigned char caption[0x210],icon[0x210],spare[4][0x210];
    uintptr_t button_child[2],holder_child[5];
    BOOL closing;
} MgrFixture;
static void mgrf_expression(MgrFixture *f,unsigned mode,unsigned index,unsigned wrapper) {
    unsigned char *e=f->expression[mode][index];BOOL vars=wrapper==0x1848560u;
    ngl_word(e,0x38u,3u);ngl_ptr(e,0x40u,ngl_fixture_base+wrapper);
    ngl_word(e,0x58u,vars?375u:UINT32_MAX);ngl_word(e,0x64u,vars?0u:UINT32_MAX);
    if(!vars)return;
    ngl_word(f->dependency[mode][index],0,375u);
    mpb_vector(e,0xB8u,(uintptr_t)f->dependency[mode][index],1u);
    mpb_vector(e,0x18u,(uintptr_t)f->argument[mode],1u);
    ngl_word(f->argument[mode],4u,1u);ngl_ptr(f->argument[mode],8u,ngl_fixture_base+0xE301E0u);
    mpb_vector(e,0xA0u,(uintptr_t)f->literal[mode],2u);
    for(unsigned i=0;i<2u;++i) {
        ngl_ptr(f->literal[mode][i],0,ngl_fixture_base+0x75C46C8u);
        fixture_pdx(f->literal[mode][i]+8u,i?"GameRules":"tab");ngl_word(f->literal[mode][i],0x28u,i);
    }
}
static void mgrf_init(MgrFixture *f,BOOL closing) {
    ZeroMemory(f,sizeof(*f));mpb_init(&f->base);f->closing=closing;
    uintptr_t owner=f->base.doc.layout.proof.owner,context=f->base.doc.layout.proof.context;
    uintptr_t row=(uintptr_t)mpb_node(&f->base,MPP_TAB_ROW);
    ngl_node(f->holder,UBER_WIDGET_VTABLE_RVA,NULL,owner,context,closing?0x4020u:0x4038u);
    mpb_vector(f->holder,0xF8u,(uintptr_t)f->holder_child,5u);
    ngl_ptr(f->holder,0xE8u,(uintptr_t)f->holder_data);f->holder_data[0x101u]=1u;
    ngl_word(f->holder_record,0x38u,375u);mpb_vector(f->holder_data,0x90u,(uintptr_t)f->holder_record,1u);
    f->base.map.child[MPP_OWNER][17]=(uintptr_t)f->holder;
    for(unsigned i=0,spare=0;i<5u;++i)if(i!=1u) {
        ngl_node(f->spare[spare],UBER_WIDGET_VTABLE_RVA,NULL,(uintptr_t)f->holder,context,0x4028u);
        f->holder_child[i]=(uintptr_t)f->spare[spare++];
    }
    for(unsigned mode=0;mode<2u;++mode) {
        uintptr_t button=(uintptr_t)f->button[mode];unsigned count=mode?2u:3u;
        uint32_t flags=mode?(closing?0x4000u:0x4008u):(closing?0x4018u:0x4000u);
        ngl_node(f->button[mode],BUTTON_VTABLE_RVA,NULL,mode?(uintptr_t)f->holder:row,context,flags);
        if(mode)f->holder_child[1]=button;
        else {
            f->base.map.child[MPP_TAB_ROW][1]=button;
            ngl_node(f->icon,0x657F3A8u,NULL,button,context,0x4020u);
            ngl_node(f->caption,TEXT_VTABLE_RVA,NULL,button,context,0x4020u);
            f->button_child[0]=(uintptr_t)f->icon;f->button_child[1]=(uintptr_t)f->caption;
            mpb_vector(f->button[mode],0xF8u,(uintptr_t)f->button_child,2u);
        }
        ngl_ptr(f->button[mode],0xE8u,(uintptr_t)f->data[mode]);f->data[mode][0x101u]=1u;
        ngl_word(f->record[mode],0x38u,24u);f->record[mode][0x30u]=3u;f->record[mode][0x3Cu]=1u;
        ngl_word(f->record[mode],64u+0x38u,375u);mpb_vector(f->data[mode],0x90u,(uintptr_t)f->record[mode],2u);
        ngl_ptr(f->button[mode],0xA00u,(uintptr_t)f->manager[mode]);
        ngl_ptr(f->manager[mode],0,ngl_fixture_base+0x62FA988u);
        ngl_ptr(f->manager[mode],0x88u,(uintptr_t)f->mode[mode]);
        ngl_ptr(f->mode[mode],0,ngl_fixture_base+0x631D9B8u);ngl_ptr(f->mode[mode],0x10u,button);
        mpb_vector(f->button[mode],0xA08u,(uintptr_t)f->action[mode],1u);
        mpb_vector(f->action[mode],0,(uintptr_t)f->callback_record[mode],count);f->action[mode][0xD0u]=3u;
        for(unsigned i=0;i<count;++i) {
            unsigned wrapper=mode?(i?0x1848560u:0x791DD0u):
                i==0u?0x791DB0u:i==1u?0x791E50u:0x1848560u;
            ngl_ptr(f->callback_record[mode][i],0x40u,(uintptr_t)f->callback[mode][i]);
            ngl_ptr(f->callback[mode][i],0,ngl_fixture_base+0x630B4B0u);
            ngl_ptr(f->callback[mode][i],8u,button);
            ngl_ptr(f->callback[mode][i],0x10u,(uintptr_t)f->expression[mode][i]);
            mgrf_expression(f,mode,i,wrapper);
        }
    }
    /* Populate only the existing public dictionary boundary. No window ACK
     * is synthesized by this binder fixture, including the close variant. */
    ngl_ptr(f->base.game_lobby,0x518u,(uintptr_t)f->base.map.vars_entries);
    ngl_word(f->base.game_lobby,0x524u,7u);
    CHECK(mp_snapshot(&f->base.doc) && f->base.doc.vars.known &&
        f->base.doc.vars.model==(uintptr_t)f->base.game_lobby);
}
#define MGR_REJECT(f) do {MpButtonBinding b;BOOL closing=(f)->closing;memset(&b,0xCC,sizeof(b)); \
    CHECK(!mgr_button_binding_sample(&(f)->base.doc,closing,&b));CHECK(ngl_zero(&b,sizeof(b))); \
    CHECK(!mgr_button_binding(&(f)->base.doc,closing));CHECK(!mpb_private_reads);mgrf_init(f,closing);} while(0)
static void mgrf_positive(MgrFixture *f) {
    for(unsigned mode=0;mode<2u;++mode) {
        mgrf_init(f,mode);MpButtonBinding b,again;
        CHECK(mgr_button_binding_sample(&f->base.doc,mode,&b));CHECK(mgr_button_binding(&f->base.doc,mode));
        CHECK(b.button==(uintptr_t)f->button[mode] && b.target==(uintptr_t)f->base.game_lobby &&
            b.callback_count==(mode?2u:3u) && b.depth==(mode?3u:6u) && b.resolved==b.depth);
        CHECK(b.kind==(mode?MGR_BIND_CLOSE:MGR_BIND_OPEN) && b.single && !b.confirm &&
            b.node[b.depth-1u].record==f->base.doc.vars.record);
        MpExpressionBinding *e=&b.callback[b.callback_count-1u].expression;
        CHECK(e->literal[0].length==3u && !memcmp(e->literal[0].bytes,"tab",4u) &&
            e->literal[1].length==9u && !memcmp(e->literal[1].bytes,"GameRules",10u));
        CHECK(!mpb_private_reads && f->base.doc.layout.proof.layer_children.count==274u);
        memset(f->action[mode]+0xD1u,0xED,3u);
        CHECK(mgr_button_binding_sample(&f->base.doc,mode,&again) && mp_binding_matches(&b,&again));
        f->action[mode][0xD0u]=1u;
        CHECK(mgr_button_binding_sample(&f->base.doc,mode,&again) && !mp_binding_matches(&b,&again));
    }
    MpButtonBinding b;CHECK(!mgr_button_binding_sample(NULL,FALSE,&b) && ngl_zero(&b,sizeof(b)));
    CHECK(!mgr_button_binding_sample(&f->base.doc,2,&b) && ngl_zero(&b,sizeof(b)));
    CHECK(!mgr_button_binding_sample(&f->base.doc,TRUE,NULL));
}
static void mgrf_negative(MgrFixture *f,BOOL closing) {
    unsigned m=closing?1u:0u,last=closing?1u:2u;mgrf_init(f,closing);
    ngl_ptr(f->expression[m][0],0x40u,ngl_fixture_base+0x791E50u);MGR_REJECT(f);
    ngl_ptr(f->callback_record[m][0],0x40u,(uintptr_t)f->callback[m][1]);MGR_REJECT(f);
    ngl_ptr(f->callback[m][0],8u,(uintptr_t)f->base.button[1]);MGR_REJECT(f);
    mpb_callback_function=ngl_fixture_base+0xE75C21u;MGR_REJECT(f);
    mpb_vector(f->button[m],0x310u,(uintptr_t)f->callback_record[m],1u);MGR_REJECT(f);
    ngl_ptr(f->manager[m],0x10u,(uintptr_t)f->mode[m]);MGR_REJECT(f);
    ngl_ptr(f->manager[m],0x170u,(uintptr_t)f->mode[m]);MGR_REJECT(f);
    ngl_word(f->action[m],0xB8u,1u);MGR_REJECT(f);
    f->literal[m][1][8]='g';MGR_REJECT(f);
    f->literal[m][0][8]='T';MGR_REJECT(f);
    f->literal[m][1][23]=16u;MGR_REJECT(f);
    f->literal[m][1][8u+9u]='X';MGR_REJECT(f);
    ngl_word(f->literal[m][1],0x28u,0u);MGR_REJECT(f);
    ngl_ptr(f->literal[m][0],0,ngl_fixture_base+0x75C4750u);MGR_REJECT(f);
    ngl_word(f->expression[m][last],0x58u,1297u);MGR_REJECT(f);
    ngl_word(f->button[m],0xD8u,0x4018u);MGR_REJECT(f);
    ngl_ptr(f->button[m],0xE0u,(uintptr_t)f->base.map.lobby.spare[0]);MGR_REJECT(f);
    ngl_ptr(f->button[m],0xF0u,(uintptr_t)f->base.map.lobby.owner);MGR_REJECT(f);
    f->record[m][64u+0x30u]=1;f->record[m][64u+0x3Cu]=1;
    ngl_ptr(f->record[m],64u,(uintptr_t)f->base.game_lobby);MGR_REJECT(f); /* Early final override. */
    f->base.doc.vars.model=(uintptr_t)f->base.map.game_lobby;MGR_REJECT(f);
    f->base.map.lobby.record[64u+0x30u]=0u;MGR_REJECT(f);
    if(closing) {ngl_word(f->holder,0xD8u,0x4038u);MGR_REJECT(f);}
}
static void mgrf_literals_and_races(MgrFixture *f) {
    for(unsigned m=0;m<2u;++m) {
        mgrf_init(f,m);
        for(unsigned i=0;i<2u;++i) {
            const char *value=i?"GameRules":"tab";unsigned length=i?9u:3u;
            ngl_ptr(f->literal[m][i],0,(ngl_fixture_base+0x75C46C8u)|1u);
            ngl_ptr(f->literal[m][i],8u,(uintptr_t)f->literal_heap[m][i]);
            fixture_pdx(f->literal_heap[m][i],value);CHECK(mgr_button_binding(&f->base.doc,m));
            memcpy(f->string_heap[m][i],value,length+1u);
            ngl_ptr(f->literal_heap[m][i],0,(uintptr_t)f->string_heap[m][i]);
            ngl_word(f->literal_heap[m][i],8u,length);ngl_word(f->literal_heap[m][i],12u,0x80000010u);
            CHECK(mgr_button_binding(&f->base.doc,m));
        }
        mgrf_init(f,m);unsigned char changed=1u;
        ngl_change((uintptr_t)f->action[m]+0xD0u,(uintptr_t)f->action[m]+0xD0u,&changed,1u,1u);
        CHECK(!mgr_button_binding(&f->base.doc,m));
        mgrf_init(f,m);uintptr_t wrapper=ngl_fixture_base+0x791E50u;
        ngl_change((uintptr_t)f->expression[m][0]+0x40u,(uintptr_t)f->expression[m][0]+0x40u,&wrapper,8u,1u);
        CHECK(!mgr_button_binding(&f->base.doc,m));
    }
}
int main(void) {
    MgrFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    mgrf_positive(f);mgrf_negative(f,FALSE);mgrf_negative(f,TRUE);mgrf_literals_and_races(f);
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    printf("map_rules_binding_selftest: %u checks PASS\n",ngl_checks);return 0;
}

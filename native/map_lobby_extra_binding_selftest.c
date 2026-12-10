/* Synthetic exact event/path variants. No EU5, input, callbacks or campaign. */
#define EU5ACCESS_MAP_COUNTRY_TAB_BINDING
#define EU5ACCESS_MAP_START_BINDING
#define EU5ACCESS_MAP_COUNTRY_TAB_ACTIVATION
#define EU5ACCESS_MAP_START_ACTIVATION
#define EU5ACCESS_MAP_LOBBY_EXTRA_BINDING
#define EU5ACCESS_MAP_LOBBY_EXTRA_ACTIVATION
#define EU5ACCESS_RULES_CONTENT_DISABLED 1
#define MAP_BINDING_SELFTEST_FIXTURE_ONLY
#include "map_binding_selftest.c"
#undef MAP_BINDING_SELFTEST_FIXTURE_ONLY
#undef EU5ACCESS_MAP_LOBBY_EXTRA_BINDING
static BOOL mleb_read(uintptr_t at,void *out,SIZE_T bytes) {
    if(at==ngl_fixture_base+0x657D1B0u+0x10u && bytes==8u) {
        uintptr_t fn=ngl_fixture_base+0x329F550u;memcpy(out,&fn,8u);return TRUE;
    }
    return mpb_read(at,out,bytes);
}
#define read_exact mleb_read
#include "map_lobby_extra_binding.inc"
#undef read_exact
static BOOL mpt_menu_state(const ActivationRequest *r,uintptr_t *b,uintptr_t *c,uintptr_t *root,uintptr_t *s) {
    (void)r;(void)b;(void)c;(void)root;(void)s;return FALSE;
}
static BOOL mps_menu_state(const ActivationRequest *r,uintptr_t *b,uintptr_t *c,uintptr_t *root,uintptr_t *s) {
    (void)r;(void)b;(void)c;(void)root;(void)s;return FALSE;
}
typedef struct MlebFixture {
    MpbFixture base;
    _Alignas(8) unsigned char button[3][0xA20],manager[2][0x180],mode[2][0x20],action[2][0x270];
    _Alignas(8) unsigned char data[3][0x110],record[3][64],callback[3][24],callbacks[3][72];
    _Alignas(8) unsigned char expression[3][0xD0],dependency[3][8],descendant[3][3][0x210];
    uintptr_t child[3][3];
} MlebFixture;
static void mleb_init(MlebFixture *f) {
    ZeroMemory(f,sizeof(*f));mpb_init(&f->base);
    /* The base event fixture intentionally supplies only GameLobby's type.
     * Extras also require its public Vars dictionary; retain that real
     * dictionary on the replacement model rather than bypass vars.known. */
    ngl_ptr(f->base.game_lobby,0x518u,(uintptr_t)f->base.map.vars_entries);
    ngl_word(f->base.game_lobby,0x524u,7u);
    uintptr_t row=(uintptr_t)mpb_node(&f->base,MPP_LEFT_ROW),context=f->base.doc.layout.proof.context;
    for(unsigned i=0;i<3u;++i) {
        uintptr_t button=(uintptr_t)f->button[i];unsigned count=i==1u?3u:2u,type=i==2u?1297u:375u;
        ngl_node(f->button[i],BUTTON_VTABLE_RVA,NULL,row,context,0x4000u);
        f->base.map.child[MPP_LEFT_ROW][i+1u]=button;
        for(unsigned j=0;j<count;++j) {
            ngl_node(f->descendant[i][j],i==1u && !j?BUTTON_VTABLE_RVA:TEXT_VTABLE_RVA,
                NULL,button,context,0x4020u);f->child[i][j]=(uintptr_t)f->descendant[i][j];
        }
        mpb_vector(f->button[i],0xF8u,(uintptr_t)f->child[i],count);
        ngl_ptr(f->button[i],0xE8u,(uintptr_t)f->data[i]);f->data[i][0x101u]=1u;
        mpb_vector(f->data[i],0x90u,(uintptr_t)f->record[i],1u);ngl_word(f->record[i],0x38u,type);
        ngl_ptr(f->callbacks[i],0x40u,(uintptr_t)f->callback[i]);
        ngl_ptr(f->callback[i],0,ngl_fixture_base+(i==2u?0x657D1B0u:0x630B4B0u));
        ngl_ptr(f->callback[i],8u,button);ngl_ptr(f->callback[i],0x10u,(uintptr_t)f->expression[i]);
        ngl_word(f->expression[i],0x38u,3u);ngl_word(f->expression[i],0x58u,type);
        ngl_ptr(f->expression[i],0x40u,ngl_fixture_base+(i==0u?0xE2F8D0u:i==1u?0xE2F910u:0x236A3F0u));
        mpb_vector(f->expression[i],0xB8u,(uintptr_t)f->dependency[i],1u);ngl_word(f->dependency[i],0,type);
        if(i==2u) {mpb_vector(f->button[i],0x310u,(uintptr_t)f->callbacks[i],1u);continue;}
        ngl_ptr(f->button[i],0xA00u,(uintptr_t)f->manager[i]);
        ngl_ptr(f->manager[i],0,ngl_fixture_base+0x62FA988u);ngl_ptr(f->manager[i],0x88u,(uintptr_t)f->mode[i]);
        ngl_ptr(f->mode[i],0,ngl_fixture_base+0x631D9B8u);ngl_ptr(f->mode[i],0x10u,button);
        mpb_vector(f->button[i],0xA08u,(uintptr_t)f->action[i],1u);
        mpb_vector(f->action[i],0,(uintptr_t)f->callbacks[i],1u);f->action[i][0xD0u]=99u;
    }
    CHECK(mp_snapshot(&f->base.doc) && f->base.doc.vars.known);
}
static void mleb_reject(MlebFixture *f,unsigned kind) {
    MleBinding out;memset(&out,0xCC,sizeof(out));
    CHECK(!mle_binding_sample(&f->base.doc,kind,TRUE,&out));CHECK(ngl_zero(&out,sizeof(out)));
    CHECK(!mpb_private_reads);mleb_init(f);
}
int main(void) {
    MlebFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    mleb_init(f);
    for(unsigned kind=MLE_RANDOM;kind<MLE_KIND_END;++kind) {
        unsigned index=kind-MLE_RANDOM;MleBinding a={0},b={0};
        CHECK(mle_binding_sample(&f->base.doc,kind,TRUE,&a));
        CHECK(a.event.button==(uintptr_t)f->button[index] && a.event.callback_count==1u &&
            a.event.depth==6u && a.event.resolved==a.event.depth && a.visible);
        CHECK(a.event.target==(kind==MLE_CLEAR?f->base.doc.layout.proof.model:(uintptr_t)f->base.game_lobby));
        CHECK(mle_binding_sample(&f->base.doc,kind,TRUE,&b) && mle_binding_matches(&a,&b));
        if(kind!=MLE_CLEAR) {
            CHECK(a.event.enabled==99u);memset(f->action[index]+0xD1u,0xFE,3u);
            CHECK(mle_binding_sample(&f->base.doc,kind,TRUE,&b) && mle_binding_matches(&a,&b));
            f->action[index][0xD0u]=0u;
            CHECK(mle_binding_sample(&f->base.doc,kind,TRUE,&b) && !mle_binding_matches(&a,&b));
        }
        mleb_init(f);
        ngl_ptr(f->callback[index],8u,(uintptr_t)f->button[(index+1u)%3u]);mleb_reject(f,kind);
        ngl_ptr(f->expression[index],0x40u,ngl_fixture_base+0xE2F8D0u+(index?0u:1u));mleb_reject(f,kind);
        ngl_word(f->expression[index],0x58u,UINT32_MAX);mleb_reject(f,kind);
        ngl_word(f->expression[index],0x34u,1u);mleb_reject(f,kind);
        ngl_word(f->dependency[index],0,100u);mleb_reject(f,kind);
        f->expression[index][0x5Cu]=1u;mleb_reject(f,kind);
        mpb_vector(f->expression[index],0x18u,(uintptr_t)f->expression[index],1u);mleb_reject(f,kind);
        mpb_vector(f->expression[index],0xA0u,(uintptr_t)f->expression[index],1u);mleb_reject(f,kind);
        ngl_ptr(f->button[index],0xF0u,(uintptr_t)f->base.map.lobby.owner);mleb_reject(f,kind);
        ngl_word(f->button[index],0xD8u,0x4018u);
        CHECK(!mle_binding_sample(&f->base.doc,kind,TRUE,&a));
        CHECK(mle_binding_sample(&f->base.doc,kind,FALSE,&a) && !a.visible);
        mleb_init(f);
    }
    /* The nested Observer checkbox is not the event source. A substitution
     * must invalidate the expected outer row/button proof. */
    f->base.map.child[MPP_LEFT_ROW][2]=(uintptr_t)f->descendant[1][0];mleb_reject(f,MLE_OBSERVER);
    CHECK(!mle_binding_sample(NULL,MLE_RANDOM,TRUE,&(MleBinding){0}));
    CHECK(!mle_binding_sample(&f->base.doc,99u,TRUE,&(MleBinding){0}));
    CHECK(!mle_binding_matches(NULL,&(MleBinding){0}));CHECK(!mpb_private_reads);
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    printf("map_lobby_extra_binding_selftest: %u checks PASS; native_calls=0 game_start=0\n",ngl_checks);return 0;
}

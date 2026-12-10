/* Synthetic complete lobby events over the real recorded owner/path fixture.
 * No EU5, native calls, clicks, hooks, private payload or campaign start.
 * Model and narrow >256-child-layer proof are not replaced by a TRUE stub. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
struct MapLayout;
static BOOL mp_button_binding(const struct MapLayout *,unsigned);
#ifndef MAP_BINDING_SELFTEST_FIXTURE_ONLY
/* Standalone base-binder coverage also defers dependent binders/actors.
 * Reusing Mpt/Mps/Mgr fixtures retain their own defers and actor stubs. */
#define EU5ACCESS_MAP_COUNTRY_TAB_BINDING
#define EU5ACCESS_MAP_START_BINDING
#define EU5ACCESS_MAP_COUNTRY_TAB_ACTIVATION
#define EU5ACCESS_MAP_START_ACTIVATION
#endif
#define EU5ACCESS_MAP_BINDING
#define EU5ACCESS_MAP_LOBBY_EXTRA_BINDING
#define EU5ACCESS_MAP_LOBBY_EXTRA_ACTIVATION
#define EU5ACCESS_MAP_LOBBY_SORT_BINDING
#define EU5ACCESS_MAP_LOBBY_SORT_ACTIVATION
#define EU5ACCESS_MAP_RULES_BINDING
#define EU5ACCESS_MAP_RULES_VIEW
#define EU5ACCESS_MAP_RULES_ACTIVATION
#define EU5ACCESS_MAP_LIST_CLOSE
#define MAP_CONTENT_SELFTEST_FIXTURE_ONLY
#include "map_content_selftest.c"
#undef EU5ACCESS_MAP_BINDING
#undef EU5ACCESS_MAP_RULES_BINDING
#undef EU5ACCESS_MAP_RULES_VIEW
#undef EU5ACCESS_MAP_RULES_ACTIVATION
#undef EU5ACCESS_MAP_LIST_CLOSE
/* Reused binder fixtures do not instantiate the independent Rules actor. */
static BOOL mlc_menu_state(const ActivationRequest *request,uintptr_t *button,uintptr_t *context,
                          uintptr_t *root,uintptr_t *special) {
    (void)request;(void)button;(void)context;(void)root;(void)special;return FALSE;
}
static BOOL mpl_close_request_family(const ActivationRequest *request) {(void)request;return FALSE;}
static BOOL mgr_menu_state(const ActivationRequest *request,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    (void)request;(void)button;(void)context;(void)root;(void)special;return FALSE;
}
static BOOL mle_menu_state(const ActivationRequest *request,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    (void)request;(void)button;(void)context;(void)root;(void)special;return FALSE;
}
static BOOL mls_menu_state(const ActivationRequest *request,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    (void)request;(void)button;(void)context;(void)root;(void)special;return FALSE;
}
#ifndef MAP_BINDING_SELFTEST_FIXTURE_ONLY
static BOOL mpt_menu_state(const ActivationRequest *request,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    (void)request;(void)button;(void)context;(void)root;(void)special;return FALSE;
}
static BOOL mps_menu_state(const ActivationRequest *request,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    (void)request;(void)button;(void)context;(void)root;(void)special;return FALSE;
}
#endif
static uint32_t mpb_game_type=375;
static uintptr_t mpb_callback_function;
static uintptr_t mpb_private_model;
static unsigned mpb_private_reads;
static BOOL mpb_read(uintptr_t address,void *out,SIZE_T size) {
    if(address==ngl_fixture_base+0x8416A04u && size==4) {memcpy(out,&mpb_game_type,4);return TRUE;}
    if(address==ngl_fixture_base+0x630B4B0u+0x10u && size==8) {memcpy(out,&mpb_callback_function,8);return TRUE;}
    if(mpb_private_model && address>=mpb_private_model+8u && address<mpb_private_model+0x600u) {
        ++mpb_private_reads;return FALSE;
    }
    return read_exact(address,out,size);
}
#define read_exact mpb_read
#include "map_binding.inc"
#undef read_exact
typedef struct MpbFixture {
    MpfFixture map;
    _Alignas(8) unsigned char button[2][0xA20],manager[2][0x180],mode[2][0x20];
    _Alignas(8) unsigned char action[2][0x270],callback[2][3][24],callback_record[2][3][72];
    _Alignas(8) unsigned char expression[2][3][0xD0],dependency[2][3][8],argument[32],literal[2][48];
    _Alignas(8) unsigned char data[MPP_RIGHT_PANEL][0x110],record[MPP_RIGHT_PANEL][128];
    _Alignas(8) unsigned char game_lobby[0x600],literal_heap[2][16],string_heap[2][16];
    MapDocument doc;
} MpbFixture;
static void mpb_vector(unsigned char *object,unsigned field,uintptr_t array,unsigned count) {
    ngl_ptr(object,field,array);ngl_word(object,field+8,count);ngl_word(object,field+12,count);
}
static unsigned char *mpb_node(MpbFixture *f,unsigned i) {
    return i==MPP_BACK?f->button[0]:i==MPP_TAB?f->button[1]:mpf_node(&f->map,i);
}
static void mpb_expression(MpbFixture *f,unsigned button,unsigned index,unsigned wrapper,uint32_t type) {
    unsigned char *e=f->expression[button][index];BOOL vars=wrapper==0x1848560u;
    unsigned dependent=type!=UINT32_MAX;
    ngl_word(e,0x38,wrapper==0x236A370u?4u:3u);ngl_ptr(e,0x40,ngl_fixture_base+wrapper);
    ngl_word(e,0x58,type);e[0x5C]=wrapper==0x236A370u?1u:0u;
    ngl_word(e,0x64,dependent?0u:UINT32_MAX);
    if(dependent) {ngl_word(f->dependency[button][index],0,type);
        mpb_vector(e,0xB8,(uintptr_t)f->dependency[button][index],1);}
    if(vars) {
        mpb_vector(e,0x18,(uintptr_t)f->argument,1);ngl_word(f->argument,4,1);
        ngl_ptr(f->argument,8,ngl_fixture_base+0xE301E0u);
        mpb_vector(e,0xA0,(uintptr_t)f->literal,2);
        const char *const values[2]={"tab","country_list"};
        for(unsigned i=0;i<2;++i) {
            ngl_ptr(f->literal[i],0,ngl_fixture_base+0x75C46C8u);
            fixture_pdx(f->literal[i]+8,values[i]);ngl_word(f->literal[i],0x28,i);
        }
    }
}
static void mpb_init(MpbFixture *f) {
    ZeroMemory(f,sizeof(*f));mpf_init(&f->map);mpb_game_type=375;mpb_private_reads=0;
    mpb_callback_function=ngl_fixture_base+0xE75C20u;
    mpb_private_model=(uintptr_t)f->game_lobby;
    /* The lobby proof skips this record; this binder intentionally reads only
     * its typed pointer/tag/supplied metadata and the actual model vtable. */
    ngl_private_record=0;ngl_ptr(f->game_lobby,0,ngl_fixture_base+0x6319598u);
    for(unsigned i=0;i<2;++i) {
        unsigned node=i?MPP_TAB:MPP_BACK,parent=mpf_parent[node];
        memcpy(f->button[i],mpf_node(&f->map,node),0x210u);
        f->map.child[parent][mpf_slot[node]]=(uintptr_t)f->button[i];
        /* The toolbar fixture replaces the short target with A20 storage.
         * Its ICON/TEXT children must reciprocally name that new target;
         * retaining the old short parent's address makes mp_snapshot reject
         * before any binding is inspected. Back has no children. */
        for(unsigned j=0;j<mpf_count[node];++j)
            ngl_ptr((unsigned char *)f->map.child[node][j],0xF0,(uintptr_t)f->button[i]);
    }
    for(unsigned i=0;i<MPP_RIGHT_PANEL;++i) {
        unsigned char *node=mpb_node(f,i),*record=f->record[i];
        ngl_word(node,0x100,mpf_count[i]);
        ngl_ptr(node,0xE8,(uintptr_t)f->data[i]);f->data[i][0x101]=1;
        unsigned type=i==MPP_BACK || i==MPP_BACK_OUTER || i==MPP_LEFT || i==MPP_LEFT_ROW?1297u:375u;
        if(i==MPP_OWNER) {
            record=f->map.lobby.record;ngl_ptr(record,0,(uintptr_t)f->map.lobby.model);
            record[0x30]=1;record[0x3C]=1;ngl_word(record,0x38,1297);
            ngl_ptr(record,64,(uintptr_t)f->game_lobby);record[64+0x30]=1;
            record[64+0x3C]=1;ngl_word(record,64+0x38,375);
            mpb_vector(f->data[i],0x90,(uintptr_t)record,2);
        } else {ngl_word(record,0x38,type);mpb_vector(f->data[i],0x90,(uintptr_t)record,1);}
    }
    for(unsigned i=0;i<2;++i) {
        uintptr_t button=(uintptr_t)f->button[i];unsigned count=i?3u:2u;
        ngl_ptr(f->button[i],0xA00,(uintptr_t)f->manager[i]);
        ngl_ptr(f->manager[i],0,ngl_fixture_base+0x62FA988u);
        ngl_ptr(f->manager[i],i?0x88u:0x10u,(uintptr_t)f->mode[i]);
        ngl_ptr(f->mode[i],0,ngl_fixture_base+0x631D9B8u);ngl_ptr(f->mode[i],0x10,button);
        mpb_vector(f->button[i],0xA08,(uintptr_t)f->action[i],1);
        mpb_vector(f->action[i],0,(uintptr_t)f->callback_record[i],count);
        f->action[i][0xD0]=3;ngl_word(f->action[i],0xB8,i?0u:1u);
        for(unsigned j=0;j<count;++j) {
            unsigned wrapper=i?(j==0?0x791DD0u:j==1?0x791E50u:0x1848560u):(j?0x791DD0u:0x236A370u);
            uint32_t type=wrapper==0x236A370u?1297u:wrapper==0x1848560u?375u:UINT32_MAX;
            ngl_ptr(f->callback_record[i][j],0x40,(uintptr_t)f->callback[i][j]);
            ngl_ptr(f->callback[i][j],0,ngl_fixture_base+0x630B4B0u);
            ngl_ptr(f->callback[i][j],8,button);ngl_ptr(f->callback[i][j],0x10,(uintptr_t)f->expression[i][j]);
            mpb_expression(f,i,j,wrapper,type);
        }
    }
    CHECK(mp_snapshot(&f->doc));
}
#define MPB_REJECT(f,kind) do {MpButtonBinding rejected;memset(&rejected,0xCC,sizeof(rejected)); \
    CHECK(!mp_button_binding_sample(&(f)->doc.layout,kind,&rejected));CHECK(ngl_zero(&rejected,sizeof(rejected))); \
    CHECK(!mp_button_binding(&(f)->doc.layout,kind));CHECK(!mpb_private_reads);mpb_init(f);} while(0)
static void mpb_positive(MpbFixture *f) {
    MpButtonBinding back,list,again;
    CHECK(mp_button_binding_sample(&f->doc.layout,MP_BACK,&back));
    CHECK(mp_button_binding_sample(&f->doc.layout,MP_LIST,&list));
    CHECK(mp_button_binding(&f->doc.layout,MP_BACK));CHECK(mp_button_binding(&f->doc.layout,MP_LIST));
    CHECK(back.callback_count==2 && list.callback_count==3 && back.depth==7 && list.depth==6);
    CHECK(back.target==(uintptr_t)f->map.lobby.model && list.target==(uintptr_t)f->game_lobby);
    CHECK(back.node[back.depth-1u].widget==f->doc.layout.proof.owner && list.node[list.depth-1u].widget==f->doc.layout.proof.owner);
    CHECK(back.confirm && !back.single && list.single && !list.confirm && f->doc.layout.proof.layer_children.count==274);
    CHECK(back.callback[0].expression.kind==4 && back.callback[0].expression.flag==1);
    CHECK(list.callback[2].expression.literal[0].argument_index==0 && list.callback[2].expression.literal[1].argument_index==1);
    CHECK(!mpb_private_reads);
    /* Padding bytes are deliberately ignored; BYTE D0 itself is stamped. */
    memset(f->action[0]+0xD1,0xDA,3);memset(f->action[1]+0xD1,0xBE,3);
    CHECK(mp_button_binding_sample(&f->doc.layout,MP_BACK,&again) && mp_binding_matches(&back,&again));
    CHECK(mp_button_binding_sample(&f->doc.layout,MP_LIST,&again) && mp_binding_matches(&list,&again));
    f->action[0][0xD0]=1;CHECK(mp_button_binding_sample(&f->doc.layout,MP_BACK,&again));
    CHECK(!mp_binding_matches(&back,&again));CHECK(mp_button_binding(&f->doc.layout,MP_BACK));
    CHECK(!mp_button_binding(NULL,MP_BACK));CHECK(!mp_button_binding(&f->doc.layout,MP_INFO));
    CHECK(!mp_button_binding_sample(&f->doc.layout,MP_BACK,NULL));CHECK(!mp_binding_matches(NULL,&back));
    mpb_init(f);
    /* Unknown list state cannot deny independently validated Back. */
    ngl_word(mpf_node(&f->map,MPP_LIST_CONTAINER),0xD8,0x4020u);
    CHECK(!mp_document_current(&f->doc));CHECK(mp_button_binding(&f->doc.layout,MP_BACK));mpb_init(f);
}
static void mpb_negative(MpbFixture *f) {
    /* Full ordered callback list, side factories and extra native groups. */
    ngl_ptr(f->callback_record[0][0],0x40,(uintptr_t)f->callback[0][1]);MPB_REJECT(f,MP_BACK);
    ngl_ptr(f->callback_record[1][0],0x40,(uintptr_t)f->callback[1][1]);MPB_REJECT(f,MP_LIST);
    ngl_word(f->action[0],12,1);MPB_REJECT(f,MP_BACK);
    ngl_word(f->action[1],12,2);MPB_REJECT(f,MP_LIST);
    ngl_word(f->button[0],0xA14,2);MPB_REJECT(f,MP_BACK);
    ngl_ptr(f->action[0],0xC0,(uintptr_t)f->map.lobby.spare[0]);MPB_REJECT(f,MP_BACK);
    ngl_ptr(f->action[1],0xC8,(uintptr_t)f->map.lobby.spare[0]);MPB_REJECT(f,MP_LIST);
    ngl_word(f->action[0],0xB8,0);MPB_REJECT(f,MP_BACK);
    ngl_word(f->action[1],0xB4,1);MPB_REJECT(f,MP_LIST);
    f->action[0][0x268]=1;MPB_REJECT(f,MP_BACK);
    mpb_vector(f->button[1],0x310,(uintptr_t)f->callback_record[1],1);MPB_REJECT(f,MP_LIST);
    ngl_ptr(f->manager[0],0x88,(uintptr_t)f->mode[0]);MPB_REJECT(f,MP_BACK);
    ngl_ptr(f->manager[1],0x10,(uintptr_t)f->mode[1]);MPB_REJECT(f,MP_LIST);
    ngl_ptr(f->manager[0],0x130,(uintptr_t)f->mode[0]);MPB_REJECT(f,MP_BACK);
    ngl_ptr(f->manager[1],0x170,(uintptr_t)f->mode[1]);MPB_REJECT(f,MP_LIST);
    ngl_ptr(f->mode[0],0x10,f->doc.layout.back_outer);MPB_REJECT(f,MP_BACK);
    ngl_word(f->mode[1],0x18,1);MPB_REJECT(f,MP_LIST);
    mpb_callback_function=ngl_fixture_base+0x329F550u;MPB_REJECT(f,MP_BACK);
    ngl_ptr(f->callback[1][2],8,f->doc.layout.back);MPB_REJECT(f,MP_LIST);
    ngl_ptr(f->expression[0][0],0x40,ngl_fixture_base+0x2BA0AD0u);MPB_REJECT(f,MP_BACK);
    ngl_word(f->expression[0][0],0x38,3);MPB_REJECT(f,MP_BACK);
    f->expression[0][0][0x5C]=0;MPB_REJECT(f,MP_BACK);
    ngl_word(f->expression[1][2],0x58,1297);MPB_REJECT(f,MP_LIST);
    ngl_word(f->expression[1][2],0x34,1);MPB_REJECT(f,MP_LIST);
    ngl_word(f->expression[1][2],0x64,1);MPB_REJECT(f,MP_LIST);
    ngl_word(f->dependency[1][2],0,1297);MPB_REJECT(f,MP_LIST);
    mpb_vector(f->expression[0][0],0,(uintptr_t)f->argument,1);MPB_REJECT(f,MP_BACK);
    ngl_word(f->argument,4,2);MPB_REJECT(f,MP_LIST);
    ngl_ptr(f->argument,8,ngl_fixture_base+0xE301F0u);MPB_REJECT(f,MP_LIST);
    /* Native dependencies: only an unresolved descendant or the exact
     * supplied owner context is allowed. Dynamic and shadowing refuse. */
    f->record[MPP_BACK][0x30]=3;MPB_REJECT(f,MP_BACK);
    f->record[MPP_BACK][0x3C]=1;ngl_ptr(f->record[MPP_BACK],0,(uintptr_t)f->map.lobby.model);MPB_REJECT(f,MP_BACK);
    f->record[MPP_TAB][0x30]=1;ngl_ptr(f->record[MPP_TAB],0,(uintptr_t)f->game_lobby);MPB_REJECT(f,MP_LIST);
    mpb_vector(f->data[MPP_TAB],0x90,(uintptr_t)f->record[MPP_TAB],2);
    ngl_word(f->record[MPP_TAB],64+0x38,375);MPB_REJECT(f,MP_LIST);
    f->data[MPP_OWNER][0x101]=0;MPB_REJECT(f,MP_BACK);
    ngl_ptr(f->game_lobby,0,ngl_fixture_base+0x647BAA0u);MPB_REJECT(f,MP_LIST);
    f->map.lobby.record[64+0x30]=0;MPB_REJECT(f,MP_LIST);
    mpb_game_type=0;MPB_REJECT(f,MP_LIST);
    ngl_word(f->button[0],0xD8,0x6008u);MPB_REJECT(f,MP_BACK);
    ngl_ptr(f->button[1],0xF0,(uintptr_t)f->map.lobby.owner);MPB_REJECT(f,MP_LIST);
    ngl_ptr(f->map.lobby.model,0x60,(uintptr_t)f->map.lobby.spare[0]);MPB_REJECT(f,MP_BACK);
}
static void mpb_literals(MpbFixture *f) {
    f->literal[0][8]='T';MPB_REJECT(f,MP_LIST);
    f->literal[1][8]='C';MPB_REJECT(f,MP_LIST);
    ngl_word(f->literal[1],0x28,0);MPB_REJECT(f,MP_LIST);
    ngl_ptr(f->literal[0],0,ngl_fixture_base+0x75C4750u);MPB_REJECT(f,MP_LIST);
    f->literal[1][23]=11;MPB_REJECT(f,MP_LIST);
    mpb_vector(f->expression[1][2],0xA0,(uintptr_t)f->literal,1);MPB_REJECT(f,MP_LIST);
    /* Both allowed active PdxString representations, without inactive reads. */
    for(unsigned i=0;i<2;++i) {
        const char *value=i?"country_list":"tab";unsigned length=i?12u:3u;
        ngl_ptr(f->literal[i],0,(ngl_fixture_base+0x75C46C8u)|1u);
        ngl_ptr(f->literal[i],8,(uintptr_t)f->literal_heap[i]);
        fixture_pdx(f->literal_heap[i],value);
        CHECK(mp_button_binding(&f->doc.layout,MP_LIST));
        memcpy(f->string_heap[i],value,length);
        ngl_ptr(f->literal_heap[i],0,(uintptr_t)f->string_heap[i]);
        ngl_word(f->literal_heap[i],8,length);ngl_word(f->literal_heap[i],12,0x80000010u);
        CHECK(mp_button_binding(&f->doc.layout,MP_LIST));
    }
    CHECK(!mpb_private_reads);mpb_init(f);
}
static void mpb_races(MpbFixture *f) {
    unsigned char changed=1;MpButtonBinding rejected;
    ngl_change((uintptr_t)f->action[0]+0xD0u,(uintptr_t)f->action[0]+0xD0u,&changed,1,1);
    CHECK(!mp_button_binding(&f->doc.layout,MP_BACK));mpb_init(f);
    uint32_t index=0;
    ngl_change((uintptr_t)f->literal[1]+0x28u,(uintptr_t)f->literal[1]+0x28u,&index,4,1);
    CHECK(!mp_button_binding(&f->doc.layout,MP_LIST));mpb_init(f);
    uintptr_t wrapper=ngl_fixture_base+0x791E50u;
    ngl_change((uintptr_t)f->expression[0][1]+0x40u,(uintptr_t)f->expression[0][1]+0x40u,&wrapper,8,1);
    CHECK(!mp_button_binding(&f->doc.layout,MP_BACK));mpb_init(f);
    ngl_fail_address=(uintptr_t)f->callback[1][2]+0x10u;
    memset(&rejected,0xCC,sizeof(rejected));CHECK(!mp_button_binding_sample(&f->doc.layout,MP_LIST,&rejected));
    CHECK(ngl_zero(&rejected,sizeof(rejected)));mpb_init(f);
}
#ifndef MAP_BINDING_SELFTEST_FIXTURE_ONLY
int main(void) {
    MpbFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    mpb_init(f);mpb_positive(f);mpb_negative(f);mpb_literals(f);mpb_races(f);
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    printf("map_binding_selftest: %u checks PASS\n",ngl_checks);return 0;
}
#endif

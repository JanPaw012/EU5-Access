/* Full recorded graph/source binding fixture. No EU5 or native action. */
#define EU5ACCESS_MAP_COUNTRY_TAB_BINDING
#define EU5ACCESS_MAP_START_BINDING
#define EU5ACCESS_MAP_COUNTRY_TAB_ACTIVATION
#define EU5ACCESS_MAP_START_ACTIVATION
#define EU5ACCESS_MAP_LOBBY_SORT_BINDING
#define EU5ACCESS_MAP_LOBBY_SORT_ACTIVATION
#define EU5ACCESS_RULES_CONTENT_DISABLED 1
#define MAP_BINDING_SELFTEST_FIXTURE_ONLY
#include "map_binding_selftest.c"
#undef MAP_BINDING_SELFTEST_FIXTURE_ONLY
#undef EU5ACCESS_MAP_LOBBY_SORT_BINDING
static BOOL mlsb_read(uintptr_t at,void *out,SIZE_T size) {
    if(at==ngl_fixture_base+0x6390B08u+0x18u && size==8u) {
        uintptr_t target=ngl_fixture_base+0x148B2B0u;memcpy(out,&target,8u);return TRUE;
    }
    return mpb_read(at,out,size);
}
#define read_exact mlsb_read
#include "map_lobby_sort_binding.inc"
#undef read_exact
static BOOL mpt_menu_state(const ActivationRequest *r,uintptr_t *a,uintptr_t *b,uintptr_t *c,uintptr_t *d) {
    (void)r;(void)a;(void)b;(void)c;(void)d;return FALSE;
}
static BOOL mps_menu_state(const ActivationRequest *r,uintptr_t *a,uintptr_t *b,uintptr_t *c,uintptr_t *d) {
    (void)r;(void)a;(void)b;(void)c;(void)d;return FALSE;
}
typedef struct MlsbFixture {
    MpbFixture base;
    _Alignas(8) unsigned char handler[0xF90],source[0x410],country[2][0x18];
    uintptr_t country_array[2];
    _Alignas(8) unsigned char box[0x210],holder[0x210],row[0x210],spare[3][0x210],box_data[0x110],box_record[64];
    uintptr_t box_child[3],holder_child[2],row_child[MLS_KEY_COUNT],button_child[MLS_KEY_COUNT];
    _Alignas(8) unsigned char button[MLS_KEY_COUNT][0xA20],inner[MLS_KEY_COUNT][0x210];
    _Alignas(8) unsigned char manager[MLS_KEY_COUNT][0x180],mode[MLS_KEY_COUNT][0x20];
    _Alignas(8) unsigned char data[MLS_KEY_COUNT][0x110],record[MLS_KEY_COUNT][256],key[6][0x40];
    _Alignas(8) unsigned char action[MLS_KEY_COUNT][2][0x270],callback[MLS_KEY_COUNT][2][24],callbacks[MLS_KEY_COUNT][2][72];
    _Alignas(8) unsigned char expression[MLS_KEY_COUNT][2][0xD0],dependency[MLS_KEY_COUNT][2][8];
    MapDocument doc;MpCountrySourceHeader header;
} MlsbFixture;
static unsigned char *mlsb_globals;
static const unsigned mlsb_definition[MLS_KEY_COUNT]={2u,1u,5u,4u,0u};
static void mlsb_init(MlsbFixture *f) {
    ZeroMemory(f,sizeof(*f));mpb_init(&f->base);
    ngl_ptr(f->base.game_lobby,0x518u,(uintptr_t)f->base.map.vars_entries);ngl_word(f->base.game_lobby,0x524u,7u);
    unsigned entry=mp_vars_tab_hash()&7u;f->base.map.vars_entries[entry][4]=1u;
    fixture_pdx(f->base.map.vars_entries[entry]+8u,"tab");fixture_pdx(f->base.map.vars_entries[entry]+24u,"country_list");
    ngl_word(f->base.game_lobby,0x520u,1u);
    const uint32_t open[7]={0x6020u,0x4020u,0x4020u,0x4000u,0x4020u,0x4020u,0x4020u};
    for(unsigned i=0;i<7u;++i) {
        unsigned path=MPP_RIGHT_PANEL+i;
        ngl_word(mpf_node(&f->base.map,path),0xD8u,open[i]);
        /* The old path-only fixture did not need vector capacity. The full
         * compiled dependency walk also proves each ancestor's vector. */
        ngl_word(mpf_node(&f->base.map,path),0x100u,mpf_count[path]);
    }
    memcpy(f->handler,f->base.map.lobby.handler,sizeof(f->base.map.lobby.handler));
    ngl_ptr(f->base.map.lobby.gfx,0x70u,(uintptr_t)f->handler+0x40u);
    ngl_ptr(f->base.map.lobby.model,0x60u,(uintptr_t)f->handler);ngl_ptr(f->handler,0xF88u,(uintptr_t)f->source);
    const unsigned globals[4]={0x8352BA8u,0x8354A54u,0x835206Cu,0x83B48A8u},values[4]={100u,17u,13u,147u};
    for(unsigned i=0;i<4u;++i)ngl_word(mlsb_globals,globals[i]-0x8350000u,values[i]);
    ngl_ptr(f->source,0,ngl_fixture_base+0x6390B08u);ngl_ptr(f->source,0x3F8u,(uintptr_t)f->country_array);
    ngl_ptr(f->source,0x200u,(uintptr_t)f->source+0x3F8u);
    ngl_ptr(f->source,8u,(uintptr_t)f->key);ngl_word(f->source,0x14u,6u);
    ngl_word(f->source,0x404u,2u);fixture_pdx(f->source+0x128u,"unique_content");ngl_word(f->source,0x138u,1u);
    for(unsigned i=0;i<2u;++i) {
        f->country_array[i]=(uintptr_t)f->country[i];ngl_ptr(f->country[i],0,ngl_fixture_base+0x65E5DD0u);
        ngl_ptr(f->country[i],8u,ngl_fixture_base+0x65E7AA8u);ngl_word(f->country[i],0x10u,10u+i);
    }
    uintptr_t context=(uintptr_t)f->base.map.lobby.context,list=(uintptr_t)mpf_node(&f->base.map,MPP_LIST);
    ngl_node(f->box,0x630FE00u,NULL,list,context,0x4020u);mpb_vector(f->box,0xF8u,(uintptr_t)f->box_child,3u);
    f->base.map.child[MPP_LIST][0]=(uintptr_t)f->box;
    for(unsigned i=0;i<3u;++i) {ngl_node(f->spare[i],UBER_WIDGET_VTABLE_RVA,NULL,(uintptr_t)f->box,context,0x4020u);f->box_child[i]=(uintptr_t)f->spare[i];}
    ngl_node(f->holder,UBER_WIDGET_VTABLE_RVA,NULL,(uintptr_t)f->box,context,0x4020u);f->box_child[1]=(uintptr_t)f->holder;
    mpb_vector(f->holder,0xF8u,(uintptr_t)f->holder_child,2u);f->holder_child[0]=(uintptr_t)f->spare[1];
    ngl_ptr(f->spare[1],0xF0u,(uintptr_t)f->holder);f->holder_child[1]=(uintptr_t)f->row;
    ngl_node(f->row,TESTER_ROW_VTABLE_RVA,NULL,(uintptr_t)f->holder,context,0x4020u);mpb_vector(f->row,0xF8u,(uintptr_t)f->row_child,MLS_KEY_COUNT);
    ngl_ptr(f->box,0xE8u,(uintptr_t)f->box_data);f->box_data[0x101u]=1u;
    mpb_vector(f->box_data,0x90u,(uintptr_t)f->box_record,1u);ngl_ptr(f->box_record,0,(uintptr_t)f->source);
    ngl_word(f->box_record,0x38u,147u);f->box_record[0x30u]=f->box_record[0x3Cu]=1u;
    /* The sixth definition is opaque; no public string is materialized. */
    f->key[3][0x10u]=1u;ngl_ptr(f->key[3],0x30u,(uintptr_t)f->source);ngl_word(f->key[3],0x38u,1u);
    for(unsigned i=0;i<MLS_KEY_COUNT;++i) {
        unsigned definition=mlsb_definition[i];
        uintptr_t button=(uintptr_t)f->button[i];f->row_child[i]=button;
        ngl_node(f->button[i],BUTTON_VTABLE_RVA,mls_names[i],(uintptr_t)f->row,context,0x4000u);
        ngl_node(f->inner[i],UBER_WIDGET_VTABLE_RVA,NULL,button,context,0x4020u);f->button_child[i]=(uintptr_t)f->inner[i];
        mpb_vector(f->button[i],0xF8u,(uintptr_t)&f->button_child[i],1u);
        ngl_ptr(f->button[i],0xE8u,(uintptr_t)f->data[i]);f->data[i][0x101u]=1u;
        mpb_vector(f->data[i],0x90u,(uintptr_t)f->record[i],4u);
        const unsigned types[4]={38u,155u,24u,147u};for(unsigned j=0;j<4u;++j)ngl_word(f->record[i]+j*64u,0x38u,types[j]);
        ngl_ptr(f->record[i]+64u,0,(uintptr_t)f->key[definition]);f->record[i][64u+0x30u]=f->record[i][64u+0x3Cu]=1u;
        f->record[i][128u+0x30u]=3u;f->record[i][128u+0x3Cu]=1u; /* Unrelated widget model stays unread. */
        fixture_pdx(f->key[definition],mls_names[i]);ngl_ptr(f->key[definition],0x30u,(uintptr_t)f->source);
        ngl_word(f->key[definition],0x38u,1u);
        ngl_ptr(f->button[i],0xA00u,(uintptr_t)f->manager[i]);ngl_ptr(f->manager[i],0,ngl_fixture_base+0x62FA988u);
        ngl_ptr(f->manager[i],0x88u,(uintptr_t)f->mode[i]);ngl_ptr(f->mode[i],0,ngl_fixture_base+0x631D9B8u);
        ngl_ptr(f->mode[i],0x10u,button);mpb_vector(f->button[i],0xA08u,(uintptr_t)f->action[i],2u);
        for(unsigned j=0;j<2u;++j) {
            mpb_vector(f->action[i][j],0,(uintptr_t)f->callbacks[i][j],1u);f->action[i][j][0xD0u]=3u;
            ngl_word(f->action[i][j],0xB4u,j);ngl_ptr(f->callbacks[i][j],0x40u,(uintptr_t)f->callback[i][j]);
            ngl_ptr(f->callback[i][j],0,ngl_fixture_base+0x630B4B0u);ngl_ptr(f->callback[i][j],8u,button);
            ngl_ptr(f->callback[i][j],0x10u,(uintptr_t)f->expression[i][j]);ngl_word(f->expression[i][j],0x38u,3u);
            ngl_ptr(f->expression[i][j],0x40u,ngl_fixture_base+(j?0xA2B590u:0xA2AC10u));
            ngl_word(f->expression[i][j],0x58u,j?147u:155u);ngl_word(f->dependency[i][j],0,j?147u:155u);
            mpb_vector(f->expression[i][j],0xB8u,(uintptr_t)f->dependency[i][j],1u);
        }
    }
    CHECK(mp_snapshot(&f->doc) && f->doc.list_known && f->doc.list_visible);
    CHECK(mp_country_source_header_read(&f->doc,&f->header));
}
static void mlsb_reject(MlsbFixture *f,unsigned key) {
    MlsBinding b;memset(&b,0xCC,sizeof(b));CHECK(!mls_binding_sample(&f->doc,&f->header,key,&b));
    CHECK(ngl_zero(&b,sizeof(b)) && !mpb_private_reads && !ngl_private_reads);mlsb_init(f);
}
int main(void) {
    mlsb_globals=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,0x70000u);CHECK(mlsb_globals!=NULL);
    ngl_fixture_base=(uintptr_t)mlsb_globals-0x8350000u;
    MlsbFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);mlsb_init(f);
    MlsState state={0};CHECK(mls_state(&f->header,&state) && state.active.key==4u && state.direction==1u && !state.dirty);
    for(unsigned i=0;i<MLS_KEY_COUNT;++i) {
        MlsBinding a={0},b={0};CHECK(mls_binding_sample(&f->doc,&f->header,i,&a));
        CHECK(a.button==(uintptr_t)f->button[i] && a.action[0].codes[0]==0u && a.action[1].codes[0]==1u);
        CHECK(mls_binding_sample(&f->doc,&f->header,i,&b) && mls_binding_matches(&a,&b));
        memset(f->action[i][0]+0xD1u,0xCC,3u);CHECK(mls_binding_sample(&f->doc,&f->header,i,&b) && mls_binding_matches(&a,&b));
        ngl_word(f->action[i][0],0xB4u,1u);mlsb_reject(f,i);
        ngl_ptr(f->expression[i][1],0x40u,ngl_fixture_base+0xA2AC10u);mlsb_reject(f,i);
        ngl_ptr(f->key[mlsb_definition[i]],0x30u,(uintptr_t)f->base.game_lobby);mlsb_reject(f,i);
        f->key[mlsb_definition[i]][0x10u]=1u;mlsb_reject(f,i);
        ngl_word(f->button[i],0xD8u,0x4008u);mlsb_reject(f,i);
        ngl_ptr(f->row,0xF0u,(uintptr_t)f->box);mlsb_reject(f,i);
        f->record[i][64u+0x3Cu]=0u;mlsb_reject(f,i);
        ngl_word(f->source,0x404u,1u);mlsb_reject(f,i);
    }
    CHECK(!mls_binding_sample(&f->doc,&f->header,MLS_KEY_COUNT,&(MlsBinding){0}));
    CHECK(!mls_binding_matches(NULL,&(MlsBinding){0}));CHECK(mls_kind(MLS_KIND_FIRST) && !mls_kind(MLS_KIND_END));
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    SecureZeroMemory(mlsb_globals,0x70000u);HeapFree(GetProcessHeap(),0,mlsb_globals);
    printf("map_lobby_sort_binding_selftest: %u checks PASS; native_calls=0 game_start=0\n",ngl_checks);return 0;
}

/* Actual surface, native binding, popup and list-source readers over owned
 * fixture memory. No EU5, native events/getters, input, speech or campaign. */
#define EU5ACCESS_RULES_CONTENT_DISABLED 1
#define MAP_BINDING_SELFTEST_FIXTURE_ONLY
#define EU5ACCESS_MAP_COUNTRY_TAB_BINDING
#define EU5ACCESS_MAP_START_BINDING
#define EU5ACCESS_MAP_COUNTRY_TAB_ACTIVATION
#define EU5ACCESS_MAP_START_ACTIVATION
#include "map_binding_selftest.c"
#undef MAP_BINDING_SELFTEST_FIXTURE_ONLY
static BOOL mpt_menu_state(const ActivationRequest *r,uintptr_t *b,uintptr_t *c,uintptr_t *root,uintptr_t *s) {
    (void)r;(void)b;(void)c;(void)root;(void)s;return FALSE;
}
static BOOL mps_menu_state(const ActivationRequest *r,uintptr_t *b,uintptr_t *c,uintptr_t *root,uintptr_t *s) {
    (void)r;(void)b;(void)c;(void)root;(void)s;return FALSE;
}

typedef struct MprsFixture {
    MpbFixture binding;
    _Alignas(8) unsigned char special[0x210],popup[0x210],popup_child[5][0x210];
    _Alignas(8) unsigned char node[13][0x210],spare[64][0x210];
    _Alignas(8) unsigned char data[14][0x110],record[13][128],supply[0x110],definition[0x60];
    _Alignas(8) unsigned char context[0x340],handler[0xF90],source[0x410],sort_data[0x110],sort_record[64];
    _Alignas(8) unsigned char country[2][0x18],database[0x40],slots[32],entry[32];
    uintptr_t children[13][16],popup_children[5],special_children[2],source_array[2];
    MapDocument doc;
} MprsFixture;
static unsigned char *mprs_globals;
static void mprs_global_word(unsigned rva,uint32_t value) {ngl_word(mprs_globals,rva-0x8350000u,value);}
static void mprs_global_ptr(unsigned rva,uintptr_t value) {ngl_ptr(mprs_globals,rva-0x8350000u,value);}
static void mprs_vector(unsigned char *node,unsigned offset,uintptr_t array,unsigned count) {
    ngl_ptr(node,offset,array);ngl_word(node,offset+8u,count);ngl_word(node,offset+12u,count);
}
static void mprs_init(MprsFixture *f) {
    ZeroMemory(f,sizeof(*f));mpb_init(&f->binding);
    MpbFixture *b=&f->binding;MpfFixture *map=&b->map;
    uintptr_t context=(uintptr_t)f->context,special=(uintptr_t)f->special,popup=(uintptr_t)f->popup;
    memcpy(f->context,map->lobby.context,sizeof(map->lobby.context));ngl_ptr(ngl_roots,0,context);
    ngl_ptr(map->lobby.layer,0xE0,context);ngl_ptr(map->lobby.root,0xE0,context);ngl_ptr(map->lobby.tool,0xE0,context);
    for(unsigned i=0;i<273u;++i)ngl_ptr(map->lobby.spare[i],0xE0,context);
    for(unsigned i=0;i<MP_PATH_LIMIT;++i) {
        ngl_ptr(mpb_node(b,i),0xE0,context);ngl_word(mpb_node(b,i),0x100,mpf_count[i]);
    }
    for(unsigned i=0;i<80u;++i)if(*(uintptr_t *)map->widget[i])ngl_ptr(map->widget[i],0xE0,context);
    memcpy(f->handler,map->lobby.handler,sizeof(map->lobby.handler));
    ngl_ptr(map->lobby.gfx,0x70,(uintptr_t)f->handler+0x40u);ngl_ptr(map->lobby.model,0x60,(uintptr_t)f->handler);
    ngl_ptr(f->handler,0xF88,(uintptr_t)f->source);
    ngl_ptr(b->game_lobby,0x518,(uintptr_t)map->vars_entries);ngl_word(b->game_lobby,0x520,1);ngl_word(b->game_lobby,0x524,7);
    unsigned tab=mp_vars_tab_hash()&7u;map->vars_entries[tab][4]=1;
    fixture_pdx(map->vars_entries[tab]+8u,"tab");fixture_pdx(map->vars_entries[tab]+24u,"country_list");
    for(unsigned i=MPP_RIGHT_PANEL;i<MP_PATH_LIMIT;++i) {
        static const uint32_t open[7]={0x6020u,0x4020u,0x4020u,0x4000u,0x4020u,0x4020u,0x4020u};
        ngl_word(mpf_node(map,i),0xD8,open[i-MPP_RIGHT_PANEL]);
    }
    /* V2 measured physical path, from TEXT to the exact list's listbox. */
    const unsigned vt[13]={TEXT_VTABLE_RVA,TESTER_ROW_VTABLE_RVA,UBER_WIDGET_VTABLE_RVA,
        UBER_WIDGET_VTABLE_RVA,0x630FE00u,UBER_WIDGET_VTABLE_RVA,0x630FE00u,UBER_WIDGET_VTABLE_RVA,
        0x6582C28u,UBER_WIDGET_VTABLE_RVA,0x6319C88u,0x630FE00u,0x630FE00u};
    const unsigned count[13]={0,6,1,1,2,1,1,2,2,1,4,1,3};
    unsigned spare=0;
    for(unsigned i=0;i<13u;++i) {
        uintptr_t parent=i==12u?(uintptr_t)mpf_node(map,MPP_LIST):(uintptr_t)f->node[i+1u];
        uint32_t flags=i==2u?0x6020u:i==9u?0x4060u:i==10u?0x4040u:0x4020u;
        ngl_node(f->node[i],vt[i],NULL,parent,context,flags);
        if(i)f->children[i][0]=(uintptr_t)f->node[i-1u];
        for(unsigned j=0;j<count[i];++j)if(!f->children[i][j]) {
            CHECK(spare<64u);ngl_node(f->spare[spare],UBER_WIDGET_VTABLE_RVA,NULL,(uintptr_t)f->node[i],context,0x4020u);
            f->children[i][j]=(uintptr_t)f->spare[spare++];
        }
        mprs_vector(f->node[i],0xF8,(uintptr_t)f->children[i],count[i]);
        ngl_ptr(f->node[i],0xE8,(uintptr_t)f->data[i]);f->data[i][0x101]=1;
    }
    map->child[MPP_LIST][0]=(uintptr_t)f->node[12];
    mprs_global_word(0x8352BA8u,100);mprs_global_word(0x8354A54u,17);mprs_global_word(0x835206Cu,13);mprs_global_word(0x83B48A8u,147);
    ngl_ptr(f->source,0,ngl_fixture_base+0x6390B08u);ngl_ptr(f->source,0x3F8,(uintptr_t)f->source_array);
    ngl_word(f->source,0x400,2);ngl_word(f->source,0x404,2);
    for(unsigned i=0;i<2u;++i) {
        f->source_array[i]=(uintptr_t)f->country[i];ngl_ptr(f->country[i],0,ngl_fixture_base+0x65E5DD0u);
        ngl_ptr(f->country[i],8,ngl_fixture_base+0x65E7AA8u);ngl_word(f->country[i],0x10,i);
        ngl_ptr(f->slots,i*16u+8u,(uintptr_t)f->country[i]);
    }
    mprs_global_ptr(0x83B3E58u,(uintptr_t)f->database);mprs_global_ptr(0x8354508u,0);
    ngl_ptr(f->database,0,ngl_fixture_base+0x65E5DF8u);ngl_ptr(f->database,0x30,(uintptr_t)f->slots);ngl_word(f->database,0x3C,2);
    ngl_ptr(f->node[12],0xE8,(uintptr_t)f->sort_data);f->sort_data[0x101]=1;
    mprs_vector(f->sort_data,0x90,(uintptr_t)f->sort_record,1);
    ngl_ptr(f->sort_record,0,(uintptr_t)f->source);ngl_word(f->sort_record,0x38,147);f->sort_record[0x30]=f->sort_record[0x3C]=1;
    for(unsigned slot=0;slot<3u;++slot) {
        const unsigned records[3]={0u,5u,7u};unsigned i=records[slot];
        mprs_vector(f->data[i],0x90,(uintptr_t)f->record[i],1);ngl_word(f->record[i],0x38,13);
        if(i==7u) {
            f->record[i][0x30]=2;f->record[i][0x3C]=1;ngl_ptr(f->record[i],0,ngl_fixture_base+0x75C47E8u);
            ngl_ptr(f->record[i],0x28,ngl_fixture_base+0x393BB60u);
        }
    }
    ngl_ptr(mpf_node(map,MPP_LIST),0xE8,(uintptr_t)f->data[13]);f->data[13][0x101]=1;
    ngl_node(f->special,WIDGET_VTABLE_RVA,"_tooltip_root_",0,context,0x4120u);
    ngl_node(f->popup,UBER_WIDGET_VTABLE_RVA,NULL,special,context,0x4000u);
    f->special_children[0]=popup;mprs_vector(f->special,0xF8,(uintptr_t)f->special_children,1);
    for(unsigned i=0;i<5u;++i) {
        ngl_node(f->popup_child[i],UBER_WIDGET_VTABLE_RVA,NULL,popup,context,0x4020u);f->popup_children[i]=(uintptr_t)f->popup_child[i];
    }
    mprs_vector(f->popup,0xF8,(uintptr_t)f->popup_children,5);ngl_ptr(f->context,0xE0,special);
    ngl_ptr(f->entry,0,popup);ngl_ptr(f->entry,8,(uintptr_t)f->node[0]);f->entry[0x10]=1;
    mprs_vector(f->context,0x1C0,(uintptr_t)f->entry,1);
    ngl_ptr(f->node[0],0x1D8,(uintptr_t)f->definition);ngl_ptr(f->definition,0x58,popup);
    ngl_ptr(f->popup,0xE8,(uintptr_t)f->supply);f->supply[0x101]=1;ngl_ptr(f->supply,0xF8,(uintptr_t)f->node[0]);
    mpb_private_model=0;CHECK(mp_snapshot(&f->doc));CHECK(f->doc.list_known && f->doc.list_visible);
}
static void mprs_positive(MprsFixture *f) {
    uintptr_t sort_focus[2]={f->doc.layout.tab,f->doc.layout.tab};
    MpListPopupPin pin={0},repeat={0};
    CHECK(mp_list_popup_pin(&f->doc,&pin) && mp_list_popup_pin(&f->doc,&repeat));
    CHECK(!memcmp(&pin,&repeat,sizeof(pin)));
    CHECK(pin.context==(uintptr_t)f->context && pin.special==(uintptr_t)f->special &&
          pin.window==(uintptr_t)f->popup && pin.origin==(uintptr_t)f->node[0] &&
          pin.definition==(uintptr_t)f->definition && pin.window_data==(uintptr_t)f->supply &&
          pin.candidate_array==(uintptr_t)f->entry);
    CHECK(pin.member.pointer==(uintptr_t)f->country[0] && pin.member.fullref==0u &&
          pin.member.vtable==ngl_fixture_base+0x65E5DD0u && pin.member.secondary==ngl_fixture_base+0x65E7AA8u);
    CHECK(mp_list_popup_ready(&f->doc));CHECK(!mp_surface_ready(&f->doc,MP_BACK));CHECK(!mp_surface_ready(&f->doc,MP_LIST));
    CHECK(mp_read_surface_ready(&f->doc,MP_BACK));CHECK(mp_read_surface_ready(&f->doc,MP_LIST));
    CHECK(mp_select_prepare_surface_ready(&f->doc));
    CHECK(mp_list_close_pick_surface_ready(&f->doc));
    MapDocument close_wrong=f->doc;close_wrong.list_visible=FALSE;CHECK(!mp_list_close_pick_surface_ready(&close_wrong));
    close_wrong=f->doc;close_wrong.vars.selected=FALSE;CHECK(!mp_list_close_pick_surface_ready(&close_wrong));
    close_wrong=f->doc;close_wrong.vars.known=FALSE;CHECK(!mp_list_close_pick_surface_ready(&close_wrong));
    CHECK(mp_sort_pick_surface_ready_extra(&f->doc,sort_focus));
    CHECK(mp_rules_open_pick_surface_ready_extra(&f->doc,sort_focus));
    CHECK(!mp_sort_pick_surface_ready_extra(&f->doc,NULL));
    CHECK(!mp_rules_open_pick_surface_ready_extra(&f->doc,NULL));
    uintptr_t missing_focus[2]={0,0};CHECK(!mp_sort_pick_surface_ready_extra(&f->doc,missing_focus));
    CHECK(!request_mp_action(NULL,&f->doc,MP_BACK,TRUE,GetTickCount()));
    MpCountrySource *source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*source));CHECK(source!=NULL);
    CHECK(mp_country_source_load(&f->doc,source));ULONG_PTR serial=123u,previous=mpc_select_serial;
    CHECK(!request_mpc_select(NULL,&f->doc,source,0,&serial));
    CHECK(serial==123u && mpc_select_serial==previous && !ok_activation_pending());
    SecureZeroMemory(source,sizeof(*source));HeapFree(GetProcessHeap(),0,source);
    ngl_node(f->spare[63],UBER_WIDGET_VTABLE_RVA,NULL,(uintptr_t)f->special,(uintptr_t)f->context,0x4008u);
    f->special_children[1]=(uintptr_t)f->spare[63];mprs_vector(f->special,0xF8,(uintptr_t)f->special_children,2);
    CHECK(mp_list_popup_ready(&f->doc) && mp_read_surface_ready(&f->doc,MP_BACK));
    ngl_word(f->spare[63],0xD8,0x4000u);CHECK(!mp_list_popup_ready(&f->doc));
    ngl_word(f->spare[63],0xD8,0x4008u);uint32_t visible=0x4000u;
    ngl_change((uintptr_t)f->spare[63]+0xD8u,(uintptr_t)f->spare[63]+0xD8u,&visible,4,1);
    CHECK(!mp_list_popup_ready(&f->doc));mprs_init(f);
    /* The exact same control graph with no popup retains the old contract. */
    ngl_word(f->context,0x1CC,0);CHECK(mp_surface_ready(&f->doc,MP_BACK));CHECK(mp_read_surface_ready(&f->doc,MP_BACK));mprs_init(f);
}
#define MPRS_REJECT(f) do {uintptr_t sort_focus[2]={(f)->doc.layout.tab,(f)->doc.layout.tab};MpListPopupPin rejected_pin;memset(&rejected_pin,0xFF,sizeof(rejected_pin));CHECK(!mp_list_popup_pin(&(f)->doc,&rejected_pin));MpListPopupPin empty_pin={0};CHECK(!memcmp(&rejected_pin,&empty_pin,sizeof(rejected_pin)));CHECK(!mp_list_popup_ready(&(f)->doc));CHECK(!mp_read_surface_ready(&(f)->doc,MP_BACK));CHECK(!mp_select_prepare_surface_ready(&(f)->doc));CHECK(!mp_list_close_pick_surface_ready(&(f)->doc));CHECK(!mp_sort_pick_surface_ready_extra(&(f)->doc,sort_focus));CHECK(!mp_rules_open_pick_surface_ready_extra(&(f)->doc,sort_focus));mprs_init(f);} while(0)
static void mprs_refusals(MprsFixture *f) {
    ngl_ptr(f->entry,8,(uintptr_t)f->binding.map.lobby.spare[0]);MPRS_REJECT(f);
    ngl_ptr(f->definition,0x58,(uintptr_t)f->popup_child[0]);MPRS_REJECT(f);
    ngl_ptr(f->supply,0xF8,(uintptr_t)f->binding.map.lobby.owner);MPRS_REJECT(f);
    ngl_word(f->context,0x1CC,2);MPRS_REJECT(f);ngl_word(f->context,0x1C8,2);MPRS_REJECT(f);
    f->entry[0x10]=0;MPRS_REJECT(f);ngl_word(f->popup,0xD8,0x4008u);MPRS_REJECT(f);
    ngl_ptr(f->node[0],0,ngl_fixture_base+UBER_WIDGET_VTABLE_RVA);MPRS_REJECT(f);
    ngl_ptr(f->node[0],0xF0,(uintptr_t)f->node[2]);MPRS_REJECT(f);
    ngl_ptr(f->node[3],0xE0,(uintptr_t)f->binding.map.lobby.context);MPRS_REJECT(f);
    ngl_word(f->node[5],0xD8,0x4028u);MPRS_REJECT(f);ngl_word(f->node[0],0x110,0);MPRS_REJECT(f);
    f->record[7][0x30]=3;MPRS_REJECT(f);f->record[7][0x3C]=0;MPRS_REJECT(f);
    ngl_ptr(f->record[7],0,ngl_fixture_base+0x75C47E9u);MPRS_REJECT(f);
    ngl_word(f->record[7],8,UINT32_MAX);MPRS_REJECT(f);
    ngl_word(f->country[0],0x10,0x1000000u);MPRS_REJECT(f);
    ngl_ptr(f->node[8],0,ngl_fixture_base+UBER_WIDGET_VTABLE_RVA);MPRS_REJECT(f);
    f->children[8][1]=f->children[8][0];MPRS_REJECT(f);
    MapDocument stale=f->doc;stale.list_visible=FALSE;CHECK(!mp_list_popup_ready(&stale));
    /* Read permission never consumes focus/capture/modal/tool failures. */
    const unsigned blocks[]={0x118u,0x120u,0x130u,0x148u,0x150u};
    for(unsigned i=0;i<5u;++i) {
        ngl_ptr(f->context,blocks[i],(uintptr_t)f->popup);CHECK(!mp_read_surface_ready(&f->doc,MP_BACK));
        CHECK(!mp_select_prepare_surface_ready(&f->doc));mprs_init(f);
        ngl_ptr(f->context,blocks[i],(uintptr_t)f->popup);CHECK(!mp_list_close_pick_surface_ready(&f->doc));mprs_init(f);
    }
    for(unsigned i=0;i<5u;++i) {
        uintptr_t focus[2]={f->doc.layout.tab,f->doc.layout.tab};
        ngl_ptr(f->context,blocks[i],(uintptr_t)f->popup);
        CHECK(!mp_sort_pick_surface_ready_extra(&f->doc,focus));
        CHECK(!mp_rules_open_pick_surface_ready_extra(&f->doc,focus));mprs_init(f);
    }
    ngl_word(f->context,0x2FC,1);CHECK(!mp_read_surface_ready(&f->doc,MP_BACK));mprs_init(f);
    uint32_t hidden=0x4008u;ngl_change((uintptr_t)f->popup+0xD8u,(uintptr_t)f->popup+0xD8u,&hidden,4,1);
    CHECK(!mp_list_popup_ready(&f->doc));mprs_init(f);
}
static void mprs_diagnostic_stages(MprsFixture *f) {
    mprs_init(f);mp_surface_failure_stage=999u;
    CHECK(!mp_read_surface_ready(NULL,MP_BACK) && mp_surface_failure_stage==MP_SURFACE_ARGUMENT);
    CHECK(mp_read_surface_ready(&f->doc,MP_BACK) && mp_surface_failure_stage==MP_SURFACE_OK);
    MapDocument stale=f->doc;stale.layout.back^=8u;
    CHECK(!mp_read_surface_ready(&stale,MP_BACK) && mp_surface_failure_stage==MP_SURFACE_CONTROLS);
    uintptr_t callback=mpb_callback_function;mpb_callback_function=0;
    CHECK(!mp_read_surface_ready(&f->doc,MP_BACK) && mp_surface_failure_stage==MP_SURFACE_BINDING);
    mpb_callback_function=callback;
    ngl_ptr(f->context,0xE0u,(uintptr_t)f->popup);
    CHECK(!mp_read_surface_ready(&f->doc,MP_BACK) && mp_surface_failure_stage==MP_SURFACE_CONTEXT);
    mprs_init(f);ngl_word(f->context,0x2FCu,1u);
    CHECK(!mp_read_surface_ready(&f->doc,MP_BACK) && mp_surface_failure_stage==MP_SURFACE_LISTS);
    mprs_init(f);
    CHECK(!mp_surface_ready(&f->doc,MP_BACK) && mp_surface_failure_stage==MP_SURFACE_POPUP);
    CHECK(mp_surface_popup_failure.clause==MP_POPUP_DIAG_ORIGIN && mp_surface_popup_failure.sample==1u);
    CHECK(mp_read_surface_ready(&f->doc,MP_BACK) && mp_surface_failure_stage==MP_SURFACE_OK);
    CHECK(!mp_surface_popup_failure.clause && !mp_surface_popup_failure.known);
    ngl_ptr(f->entry,8u,(uintptr_t)f->binding.map.lobby.spare[0]);
    CHECK(!mp_read_surface_ready(&f->doc,MP_BACK) && mp_surface_failure_stage==MP_SURFACE_POPUP);
    CHECK(mp_surface_popup_failure.clause==MP_POPUP_DIAG_ORIGIN);
    mprs_init(f);ngl_ptr(f->context,0x118u,(uintptr_t)f->popup);
    CHECK(!mp_read_surface_ready(&f->doc,MP_BACK) && mp_surface_failure_stage==MP_SURFACE_FOCUS);
    CHECK(!mp_surface_popup_failure.clause && !mp_surface_popup_failure.known);
    mprs_init(f);ngl_ptr(f->context,0x130u,(uintptr_t)f->popup);
    CHECK(!mp_read_surface_ready(&f->doc,MP_BACK) && mp_surface_failure_stage==MP_SURFACE_CAPTURE);
    CHECK(!mp_sort_pick_surface_ready_extra(&f->doc,NULL) &&
        mp_surface_failure_stage==MP_SURFACE_PRECONDITION);
    CHECK(!mp_rules_open_pick_surface_ready_extra(&f->doc,NULL) &&
        mp_surface_failure_stage==MP_SURFACE_PRECONDITION);
    MapDocument closed=f->doc;closed.list_visible=FALSE;
    CHECK(!mp_list_close_pick_surface_ready(&closed) && mp_surface_failure_stage==MP_SURFACE_PRECONDITION);
    mprs_init(f);
    CHECK(mp_select_prepare_surface_ready(&f->doc) && mp_surface_failure_stage==MP_SURFACE_OK);
    CHECK(mp_list_close_pick_surface_ready(&f->doc) && mp_surface_failure_stage==MP_SURFACE_OK);
    uintptr_t focus[2]={f->doc.layout.tab,f->doc.layout.tab};
    CHECK(mp_sort_pick_surface_ready_extra(&f->doc,focus) && mp_surface_failure_stage==MP_SURFACE_OK);
    CHECK(mp_rules_open_pick_surface_ready_extra(&f->doc,focus) && mp_surface_failure_stage==MP_SURFACE_OK);
}
int main(void) {
    mprs_globals=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,0x70000u);CHECK(mprs_globals!=NULL);
    ngl_fixture_base=(uintptr_t)mprs_globals-0x8350000u;
    MprsFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    mprs_init(f);mprs_positive(f);mprs_refusals(f);mprs_diagnostic_stages(f);
    CHECK(!ngl_private_reads && !mpb_private_reads);
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    SecureZeroMemory(mprs_globals,0x70000u);HeapFree(GetProcessHeap(),0,mprs_globals);
    printf("map_read_surface_selftest: %u checks PASS\n",ngl_checks);return 0;
}

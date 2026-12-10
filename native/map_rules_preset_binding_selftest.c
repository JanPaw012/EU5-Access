/* Reuse only the established own-buffer binding services/metadata fixture.
 * No previous test main is run, no game/native event or private name exists.
 * Production preset binder chooses event shape, sequence and supplier. */
#define main mrw_old_panel_binding_main
#include "map_rules_panel_binding_selftest.c"
#undef main
#include "map_rules_preset_binding.inc"
static uint64_t mrw_records[4][3][9],mrw_objects[4][3][3],mrw_deps[4][3][2];
static Buffer mrw_expressions[4][3],mrw_nested;
static MrwLayout mrw_layout;
static MrwBinding mrw_output,mrw_zero;
static void mrw_expr(unsigned k,unsigned i,unsigned wrapper,uint32_t type) {
    uintptr_t e=(uintptr_t)&mrw_expressions[k][i];
    mrw_records[k][i][8]=(uintptr_t)mrw_objects[k][i];
    mrw_objects[k][i][0]=BASE+(k?0x657D1B0u:0x630B4B0u);
    mrw_objects[k][i][1]=mrw_layout.node[k==0u?MRW_CLOSE_BUTTON:k==1u?MRW_DELETE_BUTTON:k==2u?MRW_SAVE_BUTTON:MRW_OVERWRITE_BUTTON].widget;
    mrw_objects[k][i][2]=e;u32(e+0x38u,3u);ptr(e+0x40u,BASE+wrapper);u32(e+0x58u,type);
    u32(e+0x64u,type==UINT32_MAX?UINT32_MAX:0u);mrw_deps[k][i][0]=type;
    vector(e+0xB8u,(uintptr_t)mrw_deps[k][i],type==UINT32_MAX?0u:1u);
}
static void mrw_setup(void) {
    setup();checks=failures=0;
    ZeroMemory(mrw_records,sizeof(mrw_records));ZeroMemory(mrw_objects,sizeof(mrw_objects));
    ZeroMemory(mrw_deps,sizeof(mrw_deps));ZeroMemory(mrw_expressions,sizeof(mrw_expressions));
    ZeroMemory(&mrw_nested,sizeof(mrw_nested));ZeroMemory(&mrw_layout,sizeof(mrw_layout));
    mrw_layout.view=root.view;mrw_layout.loaded=TRUE;mrw_layout.shown=1u;
    mrw_layout.node[MRW_CLOSE_BUTTON]=nodes[7];mrw_layout.node[MRW_DELETE_BUTTON]=nodes[10];
    mrw_layout.node[MRW_SAVE_BUTTON]=nodes[13];mrw_layout.node[MRW_OVERWRITE_BUTTON]=nodes[14];
    static const unsigned positions[]={MRW_CLOSE_BUTTON,MRW_DELETE_BUTTON,MRW_SAVE_BUTTON,MRW_OVERWRITE_BUTTON};
    static const unsigned offsets[]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    for(unsigned k=0;k<4u;++k) {
        uintptr_t button=mrw_layout.node[positions[k]].widget;
        for(unsigned i=0;i<6u;++i)vector(button+offsets[i],0u,0u);
        ptr(button+0xA00u,0u);vector(button+0xA08u,0u,0u);
        if(!k) {
            uintptr_t manager=(uintptr_t)&managers[0],single=(uintptr_t)&singles[0],a=(uintptr_t)&actions[0];
            ptr(button+0xA00u,manager);ptr(manager,BASE+0x62FA988u);ptr(manager+0x88u,single);
            ptr(single,BASE+0x631D9B8u);ptr(single+0x10u,button);
            vector(button+0xA08u,a,1u);vector(a,(uintptr_t)mrw_records[0],1u);u8(a+0xD0u,99u);
        } else vector(button+0x310u,(uintptr_t)mrw_records[k],k==1u?1u:3u);
    }
    mrw_expr(0u,0u,0x1E356E0u,44u);mrw_expr(1u,0u,0x1E34E00u,44u);
    uintptr_t e=(uintptr_t)&mrw_expressions[1][0],n=(uintptr_t)&mrw_nested;
    vector(e,n,1u);vector(e+0xB8u,(uintptr_t)mrw_deps[1][0],2u);mrw_deps[1][0][1]=44u;u32(e+0x64u,1u);
    u32(n+0x20u,2u);ptr(n+0x28u,BASE+0x1E34F60u);u32(n+0x40u,44u);u8(n+0x44u,1u);
    for(unsigned k=2u;k<4u;++k) {
        mrw_expr(k,0u,0x1E34D80u,44u);mrw_expr(k,1u,0x787610u,UINT32_MAX);mrw_expr(k,2u,0x1E356E0u,44u);
    }
}
static unsigned mrw_checks,mrw_failures;
/* setup() belongs to the old fixture; preserve this suite's totals explicitly. */
#undef CHECK
#define CHECK(x) do{++mrw_checks;if(!(x)){++mrw_failures;printf("FAIL line=%u: %s\n",__LINE__,#x);}}while(0)
static void mrw_refused(unsigned kind) {
    memset(&mrw_output,0xA5,sizeof(mrw_output));CHECK(!mrw_binding(&mrw_layout,kind,&mrw_output));
    CHECK(!memcmp(&mrw_output,&mrw_zero,sizeof(mrw_output)));
}
int main(void) {
    for(unsigned kind=MRW_CLOSE;kind<=MRW_OVERWRITE;++kind) {
        mrw_setup();CHECK(mrw_binding(&mrw_layout,kind,&mrw_output));
        CHECK(mrw_output.enabled && mrw_output.resolved==mrw_output.depth &&
              mrw_output.callback_count==(kind==MRW_CLOSE || kind==MRW_DELETE_NAME?1u:3u));
    }
    mrw_setup();mrw_refused(MRW_OPEN);mrw_refused(0u);mrw_refused(99u);
    mrw_setup();mrw_layout.shown=0u;mrw_refused(MRW_CLOSE);
    mrw_setup();mrw_layout.loaded=FALSE;mrw_refused(MRW_SAVE);
    mrw_setup();mrw_layout.node[MRW_SAVE_BUTTON].flags|=0x18u;mrw_refused(MRW_SAVE);
    CHECK(mrw_binding(&mrw_layout,MRW_OVERWRITE,&mrw_output)); /* Hidden alternative grants nothing to Save. */
    mrw_setup();binding_nodes[7].flags|=2u;CHECK(mrw_binding(&mrw_layout,MRW_CLOSE,&mrw_output) && !mrw_output.enabled);
    mrw_setup();binding_nodes[0].flags|=2u;CHECK(mrw_binding(&mrw_layout,MRW_SAVE,&mrw_output) && !mrw_output.enabled);
    mrw_setup();binding_nodes[6].redirect=0xDEAD0u;mrw_refused(MRW_CLOSE);
    mrw_setup();binding_nodes[0].value++;mrw_refused(MRW_CLOSE);
    mrw_setup();binding_nodes[0].record++;mrw_refused(MRW_CLOSE);
    mrw_setup();binding_nodes[0].data++;mrw_refused(MRW_CLOSE);
    mrw_setup();binding_nodes[11].supplied=1u;binding_nodes[11].value=root.view.controller;mrw_refused(MRW_SAVE);
    mrw_setup();mrw_objects[0][0][1]=nodes[13].widget;mrw_refused(MRW_CLOSE);
    mrw_setup();ptr((uintptr_t)&mrw_expressions[0][0]+0x40u,BASE+0x1E356A0u);mrw_refused(MRW_CLOSE);
    mrw_setup();vector((uintptr_t)&actions[0],(uintptr_t)mrw_records[0],2u);mrw_refused(MRW_CLOSE);
    mrw_setup();ptr((uintptr_t)&managers[0]+0x10u,0x11000u);mrw_refused(MRW_CLOSE);
    mrw_setup();ptr((uintptr_t)&singles[0]+0x10u,nodes[14].widget);mrw_refused(MRW_CLOSE);
    mrw_setup();vector(nodes[7].widget+0x310u,(uintptr_t)mrw_records[0],1u);mrw_refused(MRW_CLOSE);
    mrw_setup();vector(nodes[13].widget+0x310u,(uintptr_t)mrw_records[2],2u);mrw_refused(MRW_SAVE);
    /* Three callbacks are one event: swapped Apply/Hide, extra manager or an
     * independently callable Save wrapper do not represent that event. */
    mrw_setup();ptr((uintptr_t)&mrw_expressions[2][1]+0x40u,BASE+0x1E356E0u);mrw_refused(MRW_SAVE);
    mrw_setup();u32((uintptr_t)&mrw_expressions[2][1]+0x58u,44u);mrw_refused(MRW_SAVE);
    mrw_setup();ptr(nodes[14].widget+0xA00u,(uintptr_t)&managers[0]);mrw_refused(MRW_OVERWRITE);
    mrw_setup();mrw_objects[3][2][1]=nodes[13].widget;mrw_refused(MRW_OVERWRITE);
    mrw_setup();ptr((uintptr_t)&mrw_nested+0x28u,BASE+0x1E35580u);mrw_refused(MRW_DELETE_NAME);
    mrw_setup();u32((uintptr_t)&mrw_nested+0x48u,1u);mrw_refused(MRW_DELETE_NAME);
    mrw_setup();mrw_deps[1][0][1]=45u;mrw_refused(MRW_DELETE_NAME);
    mrw_setup();u32((uintptr_t)&mrw_expressions[1][0]+0x64u,0u);mrw_refused(MRW_DELETE_NAME);
    mrw_setup();changing=TRUE;mrw_refused(MRW_SAVE);
    printf("map_rules_preset_binding_selftest checks=%u failures=%u\n",mrw_checks,mrw_failures);
    return mrw_failures?1:0;
}

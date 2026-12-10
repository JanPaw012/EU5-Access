/* Syntetyczne drzewo w pamięci własnego testu. Bez EU5, NativePick, inputu,
 * hooków, NVDA i callbacków. Test używa rzeczywistego walidatora mapy. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct GuiTreeNode {uintptr_t address,parent;unsigned depth;} GuiTreeNode;
static unsigned checks,reads,code_checks,changed_reads;
static uintptr_t changed_array,changed_header;
static unsigned changed_header_field;
static BOOL read_exact(uintptr_t address,void *out,size_t size) {
    SIZE_T got=0;++reads;
    if(!ReadProcessMemory(GetCurrentProcess(),(const void *)address,out,size,&got) || got!=size) return FALSE;
    if(address==changed_array && ++changed_reads==2 && size>=8u) ((uintptr_t *)out)[0]^=16u;
    if(address==changed_header && size==16u) {
        if(changed_header_field==0) ((uintptr_t *)out)[0]^=16u;
        else ((uint32_t *)out)[changed_header_field]++;
    }
    return TRUE;
}
static BOOL ok_game_code(uintptr_t function) {
    MEMORY_BASIC_INFORMATION region;++code_checks;
    return VirtualQuery((const void *)function,&region,sizeof(region))==sizeof(region) &&
        region.AllocationBase==GetModuleHandleW(NULL) && region.State==MEM_COMMIT &&
        !(region.Protect&(PAGE_GUARD|PAGE_NOACCESS)) &&
        (region.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY));
}
#include "menu_picker.inc"
#include "map_picker.inc"
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);exit(1);}} while(0)
typedef struct FixtureNode {unsigned char bytes[0x110];uintptr_t children[MAP_PICK_LARGE_CHILDREN+1u];} FixtureNode;
static FixtureNode *fixture;
static uintptr_t widget_vtable[12],material_vtable[7],material;
static const uintptr_t context=0xAABBCCDDu;
static void fixture_code(void) {}
static uintptr_t node(unsigned index) {return (uintptr_t)fixture[index].bytes;}
static void pointer(unsigned index,unsigned offset,uintptr_t value) {memcpy(fixture[index].bytes+offset,&value,8);}
static void word(unsigned index,unsigned offset,uint32_t value) {memcpy(fixture[index].bytes+offset,&value,4);}
static void init_nodes(unsigned count) {
    memset(fixture,0,(MENU_PICK_NODES+1u)*sizeof(*fixture));
    for(unsigned i=0;i<count;++i) {
        pointer(i,0,(uintptr_t)widget_vtable);pointer(i,0xE0,context);
        pointer(i,0xF8,(uintptr_t)fixture[i].children);word(i,0x100,MAP_PICK_LARGE_CHILDREN+1u);
    }
    changed_array=changed_header=0;changed_reads=changed_header_field=reads=code_checks=0;
}
static void connect(unsigned parent,unsigned index,unsigned child) {
    pointer(child,0xF0,node(parent));fixture[parent].children[index]=node(child);word(parent,0x104,index+1u);
}
static void layer_tree(unsigned count) {
    init_nodes(count+2u);connect(0,0,1);
    for(unsigned i=0;i<count;++i) connect(1,i,i+2u);
}
static void full_tree(unsigned count) {
    init_nodes(count);
    for(unsigned i=1;i<count;++i) connect((i-1u)/16u,(i-1u)%16u,i);
}
static void test_limits(void) {
    layer_tree(274);CHECK(map_pick_tree(node(0),context,node(1)));CHECK(code_checks==1);
    CHECK(!menu_pick_tree(node(0),context)); /* zwykłe menu pozostaje256 */
    CHECK(!map_pick_tree(node(0),context,0));
    CHECK(!map_pick_tree(node(0),context,node(2))); /* identyczna warstwa, obce upoważnienie */
    CHECK(!map_pick_tree(node(0),context,0x9000u));
    CHECK(!map_pick_tree(node(0),context,0x0000800000000000ULL));
    CHECK(!map_pick_tree(0,context,node(1)));CHECK(!map_pick_tree(node(0),0,node(1)));
    layer_tree(512);CHECK(map_pick_tree(node(0),context,node(1)));
    layer_tree(513);CHECK(!map_pick_tree(node(0),context,node(1)));
    layer_tree(256);CHECK(map_pick_tree(node(0),context,0));
    /* Wyjątek512 nie przechodzi na dziecko poprawnie rozpoznanej warstwy.
     * Drugi aktywny węzeł274 pozostaje zwykłym węzłem z limitem256. */
    init_nodes(553);connect(0,0,1);connect(0,1,2);
    for(unsigned i=0;i<274;++i) {connect(1,i,3u+i);connect(2,i,277u+i);}
    CHECK(!map_pick_tree(node(0),context,node(1)));
    CHECK(!map_pick_tree(node(0),context,node(2)));
    layer_tree(274);word(1,0x100,273);CHECK(!map_pick_tree(node(0),context,node(1)));
}
static void test_identity(void) {
    layer_tree(274);pointer(1,0xF0,0);CHECK(!map_pick_tree(node(0),context,node(1)));
    layer_tree(274);pointer(2,0xF0,node(0));CHECK(!map_pick_tree(node(0),context,node(1)));
    layer_tree(274);pointer(1,0xE0,context+1u);CHECK(!map_pick_tree(node(0),context,node(1)));
    layer_tree(274);pointer(2,0xE0,context+1u);CHECK(!map_pick_tree(node(0),context,node(1)));
    layer_tree(274);pointer(2,0,0);CHECK(!map_pick_tree(node(0),context,node(1)));
    layer_tree(274);fixture[1].children[1]=node(2);CHECK(!map_pick_tree(node(0),context,node(1)));
    layer_tree(274);fixture[2].children[0]=node(0);word(2,0x104,1);
    CHECK(!map_pick_tree(node(0),context,node(1)));
    layer_tree(274);fixture[1].children[0]=0x9000u;CHECK(!map_pick_tree(node(0),context,node(1)));
    layer_tree(274);fixture[1].children[0]=0x0000800000000000ULL;CHECK(!map_pick_tree(node(0),context,node(1)));
    layer_tree(274);fixture[1].children[0]=0x50000u;CHECK(!map_pick_tree(node(0),context,node(1)));
    /* Ukryte potomki pozostają poza NativePick, ale parent/VT samego
     * ukrytego węzła nadal muszą być właściwe i czytelne. */
    layer_tree(274);word(2,0xD8,8u);pointer(2,0xF8,0x50000u);word(2,0x104,4000u);
    CHECK(map_pick_tree(node(0),context,node(1)));
    pointer(2,0xF0,0);CHECK(!map_pick_tree(node(0),context,node(1)));
    pointer(2,0xF0,node(1));pointer(2,0,0);CHECK(!map_pick_tree(node(0),context,node(1)));
}
static void test_methods_and_stability(void) {
    uintptr_t saved=widget_vtable[0x58u/8u];
    layer_tree(274);widget_vtable[0x58u/8u]=node(0);
    CHECK(!map_pick_tree(node(0),context,node(1)));widget_vtable[0x58u/8u]=saved;
    layer_tree(274);pointer(1,0xD0,(uintptr_t)&material);
    CHECK(map_pick_tree(node(0),context,node(1)));CHECK(code_checks==1);
    material_vtable[0x30u/8u]=node(0);CHECK(!map_pick_tree(node(0),context,node(1)));
    material_vtable[0x30u/8u]=saved;
    layer_tree(274);changed_array=(uintptr_t)fixture[1].children;
    CHECK(!map_pick_tree(node(0),context,node(1)));
    for(unsigned field=0;field<3;++field) {
        layer_tree(274);changed_header=node(1)+0xF8u;changed_header_field=field==0?0u:field+1u;
        CHECK(!map_pick_tree(node(0),context,node(1)));
    }
    layer_tree(274);pointer(1,0xF8,0x50000u);CHECK(!map_pick_tree(node(0),context,node(1)));
}
static void test_depth_and_total(void) {
    init_nodes(34);
    for(unsigned i=1;i<33;++i) connect(i-1u,0,i);
    CHECK(map_pick_tree(node(0),context,node(1)));
    connect(32,0,33);CHECK(!map_pick_tree(node(0),context,node(1)));
    full_tree(MENU_PICK_NODES);CHECK(map_pick_tree(node(0),context,node(1)));
    CHECK(reads<=MENU_PICK_NODES*7u && code_checks==1);
    full_tree(MENU_PICK_NODES+1u);CHECK(!map_pick_tree(node(0),context,node(1)));
}
int main(void) {
    fixture=calloc(MENU_PICK_NODES+1u,sizeof(*fixture));CHECK(fixture);
    widget_vtable[0x58u/8u]=(uintptr_t)&fixture_code;
    material_vtable[0x30u/8u]=(uintptr_t)&fixture_code;material=(uintptr_t)material_vtable;
    test_limits();test_identity();test_methods_and_stability();test_depth_and_total();
    printf("MAP_PICKER_SELFTEST checks=%u; PASS; no EU5/native calls/hooks/input/NVDA\n",checks);
    free(fixture);return 0;
}

/* Synthetic GUI tree, including the full production bound. No EU5, native
 * engine call, input or NVDA. Exercise the actual picker validation helper. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct GuiTreeNode { uintptr_t address,parent; unsigned depth; } GuiTreeNode;
static unsigned checks,reads,code_checks;
static uintptr_t changed_array,changed_header;
static unsigned changed_reads;
static BOOL read_exact(uintptr_t address,void *out,size_t size) {
    SIZE_T got; ++reads;
    if(!ReadProcessMemory(GetCurrentProcess(),(void *)address,out,size,&got) || got!=size) return FALSE;
    if(address==changed_array && ++changed_reads==2 && size>=8) ((uintptr_t *)out)[0]^=16;
    if(address==changed_header && size==16) ((uint32_t *)out)[3]++;
    return TRUE;
}
static BOOL ok_game_code(uintptr_t function) {
    MEMORY_BASIC_INFORMATION region; ++code_checks;
    return VirtualQuery((void *)function,&region,sizeof(region))==sizeof(region) &&
        region.AllocationBase==GetModuleHandleW(NULL) && region.State==MEM_COMMIT &&
        !(region.Protect&(PAGE_GUARD|PAGE_NOACCESS)) &&
        (region.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY));
}
#include "menu_picker.inc"
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); exit(1); } } while(0)
typedef struct FixtureNode { unsigned char bytes[0x110]; uintptr_t children[256]; } FixtureNode;
static FixtureNode *fixture;
static uintptr_t widget_vtable[12],material_vtable[7],material;
static const uintptr_t context=0xAABBCCDD;
static void fixture_code(void) { }
static void pointer(unsigned i,unsigned offset,uintptr_t value) { memcpy(fixture[i].bytes+offset,&value,8); }
static void word(unsigned i,unsigned offset,uint32_t value) { memcpy(fixture[i].bytes+offset,&value,4); }
static uintptr_t node(unsigned i) { return (uintptr_t)fixture[i].bytes; }
static void tree(unsigned count) {
    memset(fixture,0,(MENU_PICK_NODES+1)*sizeof(*fixture));
    for(unsigned i=0;i<count;++i) {
        pointer(i,0,(uintptr_t)widget_vtable); pointer(i,0xE0,context);
        pointer(i,0xF8,(uintptr_t)fixture[i].children); word(i,0x100,256);
        if(i) {
            unsigned parent=(i-1)/16,at=(i-1)%16;
            pointer(i,0xF0,node(parent)); fixture[parent].children[at]=node(i);
            word(parent,0x104,at+1);
        }
    }
    changed_array=changed_header=0; changed_reads=0; reads=code_checks=0;
}
int main(void) {
    fixture=calloc(MENU_PICK_NODES+1,sizeof(*fixture)); CHECK(fixture);
    widget_vtable[0x58/8]=(uintptr_t)&fixture_code;
    material_vtable[0x30/8]=(uintptr_t)&fixture_code; material=(uintptr_t)material_vtable;
    tree(2); CHECK(menu_pick_tree(node(0),context)); CHECK(code_checks==1);
    CHECK(!menu_pick_tree(0,context)); CHECK(!menu_pick_tree(node(0),0));
    pointer(1,0xF0,0); CHECK(!menu_pick_tree(node(0),context)); pointer(1,0xF0,node(0));
    pointer(1,0xE0,context+1); CHECK(!menu_pick_tree(node(0),context)); pointer(1,0xE0,context);
    pointer(1,0,0); CHECK(!menu_pick_tree(node(0),context)); pointer(1,0,(uintptr_t)widget_vtable);
    word(1,0xD8,8); pointer(1,0xF0,0); CHECK(!menu_pick_tree(node(0),context));
    pointer(1,0xF0,node(0)); pointer(1,0,0); CHECK(!menu_pick_tree(node(0),context));
    pointer(1,0,(uintptr_t)widget_vtable); pointer(1,0xF8,0x50000); word(1,0x104,200);
    CHECK(menu_pick_tree(node(0),context)); /* hidden subtree not read */
    tree(2); fixture[0].children[1]=node(1); word(0,0x104,2);
    CHECK(!menu_pick_tree(node(0),context));
    tree(2); fixture[1].children[0]=node(0); word(1,0x104,1);
    CHECK(!menu_pick_tree(node(0),context));
    tree(2); fixture[0].children[0]=0x9000; CHECK(!menu_pick_tree(node(0),context));
    tree(2); fixture[0].children[0]=0x0000800000000000ULL; CHECK(!menu_pick_tree(node(0),context));
    tree(2); fixture[0].children[0]=0x50000; CHECK(!menu_pick_tree(node(0),context));
    tree(2); word(0,0x104,257); CHECK(!menu_pick_tree(node(0),context));
    tree(2); changed_array=(uintptr_t)fixture[0].children; CHECK(!menu_pick_tree(node(0),context));
    tree(2); changed_header=node(0)+0xF8; CHECK(!menu_pick_tree(node(0),context));
    tree(2); uintptr_t saved=widget_vtable[0x58/8]; widget_vtable[0x58/8]=node(0);
    CHECK(!menu_pick_tree(node(0),context)); widget_vtable[0x58/8]=saved;
    tree(2); pointer(0,0xD0,(uintptr_t)&material); CHECK(menu_pick_tree(node(0),context));
    CHECK(code_checks==1); material_vtable[0x30/8]=node(0);
    CHECK(!menu_pick_tree(node(0),context)); material_vtable[0x30/8]=saved;
    tree(34);
    for(unsigned i=0;i<34;++i) {
        pointer(i,0xF0,i?node(i-1):0); word(i,0x104,i<32?1:0);
        fixture[i].children[0]=node(i+1);
    }
    CHECK(menu_pick_tree(node(0),context)); word(32,0x104,1);
    CHECK(!menu_pick_tree(node(0),context));
    tree(MENU_PICK_NODES); DWORD started=GetTickCount();
    CHECK(menu_pick_tree(node(0),context));
    unsigned full_reads=reads,full_code=code_checks; DWORD elapsed=GetTickCount()-started;
    CHECK(full_reads<=MENU_PICK_NODES*7); CHECK(full_code==1);
    tree(MENU_PICK_NODES+1); CHECK(!menu_pick_tree(node(0),context));
    printf("PASS picker: %u checks; full_tree=%u reads=%u code_checks=%u elapsed_ms=%lu\n",
           checks,MENU_PICK_NODES,full_reads,full_code,(unsigned long)elapsed);
    free(fixture); return 0;
}

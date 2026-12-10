/* Own synthetic GUI and exact metadata cells. No game, native calls or input. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "compat_db67_profile.h"
#define PICK_BASE UINT64_C(0x140000000)
#define PICK_FIXTURE_NODES 40u
typedef struct PickFixtureNode {unsigned char bytes[0x420];uintptr_t children[256];} PickFixtureNode;
static PickFixtureNode fixture[PICK_FIXTURE_NODES];static unsigned char context_bytes[0xD0],material_bytes[0x380];
typedef struct PickCell {uintptr_t at,value;} PickCell;
static PickCell cells[32];static unsigned cell_count,checks,private_reads,raw_reads,mutate_seen;
_Alignas(8) static unsigned char plain_controller[0x58];
static uintptr_t mutate_at;static unsigned mutate_kind;
static BOOL pick_raw(HANDLE process,LPCVOID source,LPVOID out,SIZE_T size,SIZE_T *got) {
    (void)process;uintptr_t at=(uintptr_t)source;++raw_reads;*got=0;
    for(unsigned i=0;i<cell_count;++i)if(cells[i].at==at && size==8){memcpy(out,&cells[i].value,8);*got=8;return TRUE;}
    const void *value=NULL;
    for(unsigned i=0;i<PICK_FIXTURE_NODES && !value;++i) {
        uintptr_t p=(uintptr_t)fixture[i].bytes;
        if(at>=p && at+size<=p+sizeof(fixture[i].bytes)) {
            size_t offset=at-p;
            BOOL allowed=(offset==0 && size==8) || (offset==0xD0 && (size==0x38 || size==8)) ||
                ((offset==0xE0 || offset==0xE8 || offset==0xF0) && size==8) || (offset==0x118 && size==8) || (offset==0x120 && size==8) ||
                (offset==0x130 && size==8) || (offset==0x3EC && size==16) || (offset==0x104 && size==4) || (offset==0x151 && size==2) || (offset==0x244 && size==4) ||
                (offset==0xF8 && size==16) || (offset==0x408 && size==1) ||
                ((offset==0x1D0 || offset==0x1D8 || offset==0x3A8) && size==8);
            if(!allowed){++private_reads;return FALSE;}value=(const void *)at;
        }
        uintptr_t a=(uintptr_t)fixture[i].children;
        if(at==a && size<=sizeof(fixture[i].children))value=(const void *)at;
    }
    if(at==(uintptr_t)context_bytes+0xC8 && size==8)value=(const void *)at;
    if((at==(uintptr_t)material_bytes || at==(uintptr_t)material_bytes+0x238 || at==(uintptr_t)material_bytes+0x18 || at==(uintptr_t)material_bytes+0x1F0) && size==8)value=(const void *)at;
    if((at==(uintptr_t)material_bytes+0x274 && size==16) || ((at==(uintptr_t)material_bytes+0x30C || at==(uintptr_t)material_bytes+0x370) && size==4))value=(const void *)at;
    if(at==(uintptr_t)plain_controller+0x54 && size==4)value=(const void *)at;
    if(at==PICK_BASE+0xFB3E034u && size==4){memset(out,0,4);*got=4;return TRUE;}
    if(!value){++private_reads;return FALSE;}
    memcpy(out,value,size);*got=size;
    if(at==mutate_at && ++mutate_seen==2u) {
        if(mutate_kind==1)fixture[1].bytes[0xD8]^=8;
        if(mutate_kind==2)fixture[0].children[0]^=8;
        if(mutate_kind==3)material_bytes[0x238]=1;
    }
    return TRUE;
}
#define ReadProcessMemory pick_raw
#include "read_dependency_scope.inc"
#undef ReadProcessMemory
static BOOL read_exact(uintptr_t at,void *out,SIZE_T size){return rds_read(at,out,size);}
static HMODULE pick_module(LPCWSTR ignored){(void)ignored;return (HMODULE)(uintptr_t)PICK_BASE;}
#define GetModuleHandleW pick_module
#include "db67_native_preflight.inc"
#include "db67_stage_picker_point.inc"
#undef GetModuleHandleW
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL line=%u %s private=%u rds=%u\n",(unsigned)__LINE__,#x,private_reads,rds_last.reason);exit(1);}}while(0)
static uintptr_t node(unsigned i){return (uintptr_t)fixture[i].bytes;}
static void pointer(unsigned i,unsigned off,uintptr_t value){memcpy(fixture[i].bytes+off,&value,8);}
static void word(unsigned i,unsigned off,uint32_t value){memcpy(fixture[i].bytes+off,&value,4);}
static void flt(unsigned i,unsigned off,float value){memcpy(fixture[i].bytes+off,&value,4);}
static void code(unsigned rva,unsigned method){cells[cell_count++]=(PickCell){PICK_BASE+rva+0x58,PICK_BASE+method};}
static void init(unsigned count) {
    memset(fixture,0,sizeof(fixture));memset(context_bytes,0,sizeof(context_bytes));memset(material_bytes,0,sizeof(material_bytes));
    cell_count=private_reads=raw_reads=mutate_seen=mutate_kind=0;mutate_at=0;
    code(DB67_VT_WIDGET_RVA,0x90C8E90u);code(DB67_VT_BUTTON_RVA,0xA0B8E10u);code(DB67_VT_TEXT_RVA,0x53DA0F0u);code(DB67_VT_WINDOW_RVA,0x90DB9A0u);
    cells[cell_count++]=(PickCell){PICK_BASE+DB67_NATIVE_FRAMED_MATERIAL_RVA+0x30,PICK_BASE+DB67_NATIVE_MATERIAL_CONTAINS_RVA};
    uintptr_t vt=PICK_BASE+DB67_NATIVE_FRAMED_MATERIAL_RVA;memcpy(material_bytes,&vt,8);
    for(unsigned i=0;i<count;++i){pointer(i,0,PICK_BASE+DB67_VT_WIDGET_RVA);pointer(i,0xE0,(uintptr_t)context_bytes);
        pointer(i,0xF8,(uintptr_t)fixture[i].children);word(i,0x100,256);flt(i,0x118,1);flt(i,0x11C,1);
        flt(i,0x130,100);flt(i,0x134,30);fixture[i].bytes[0x151]=fixture[i].bytes[0x152]=0x11;
        if(i){pointer(i,0xF0,node(0));fixture[0].children[i-1u]=node(i);word(0,0x104,i);}}
}
static BOOL run(void){BOOL result=s67_pick_tree(node(0),(uintptr_t)context_bytes);CHECK(!private_reads);CHECK(!rds_current);return result;}
static unsigned p_transforms,p_cancel,p_mutate;static BOOL p_current=TRUE;
static BOOL point_current(void *opaque){(void)opaque;return p_current;}
static BOOL point_transform(void *opaque,uintptr_t widget,const float in[2],float out[2]) {
    (void)opaque;++p_transforms;
    for(unsigned i=0;i<PICK_FIXTURE_NODES;++i){if(widget==node(i)){
        float pos[2],scale;memcpy(pos,fixture[i].bytes+0x120,8);memcpy(&scale,fixture[i].bytes+0x118,4);
        out[0]=(in[0]-pos[0])/scale;out[1]=(in[1]-pos[1])/scale;
        if(p_cancel)p_current=FALSE;if(p_mutate)fixture[i].bytes[0xD8]^=8;return TRUE;
    }}
    return FALSE;
}
static BOOL point_run(float x,float y){
    S67PointOps ops={NULL,point_current,point_transform};float point[2]={x,y};
    BOOL result=s67_pick_point_tree(node(0),(uintptr_t)context_bytes,point,&ops);CHECK(!private_reads);CHECK(!rds_current);return result;
}
static void point_init(unsigned count){init(count);p_transforms=p_cancel=p_mutate=0;p_current=TRUE;}
int main(void) {
    (void)&db67_native_preflight_check;(void)&rds_read_u64_stride;
    init(3);CHECK(run());
    init(2);pointer(1,0xD0,0xDEADBEEF);CHECK(run());
    init(2);pointer(1,0,PICK_BASE+DB67_VT_TEXT_RVA);fixture[1].bytes[0x408]=0x20;pointer(1,0xD0,0xDEADBEEF);CHECK(run());
    init(2);pointer(1,0,PICK_BASE+DB67_VT_BUTTON_RVA);pointer(1,0xD0,(uintptr_t)material_bytes);CHECK(run());
    init(2);pointer(1,0,PICK_BASE+DB67_VT_BUTTON_RVA);CHECK(!run());
    init(2);pointer(1,0,PICK_BASE+DB67_VT_BUTTON_RVA);pointer(1,0xD0,(uintptr_t)material_bytes);material_bytes[0x238]=1;CHECK(!run());
    for(unsigned i=0;i<4;++i){
        init(2);pointer(1,0,PICK_BASE+DB67_VT_TEXT_RVA);word(1,0xD8,2); /* disabled does NOT skip method */
        if(i==0)fixture[1].bytes[0x408]=0x20;else pointer(1,i==1?0x1D0:i==2?0x1D8:0x3A8,0xDEADBEEF);
        CHECK(run());
    }
    init(2);pointer(1,0,PICK_BASE+DB67_VT_TEXT_RVA);word(1,0xD8,2);CHECK(!run());
    init(2);pointer(1,0,PICK_BASE+DB67_VT_TEXT_RVA);word(1,0xD8,8);word(1,0x104,UINT32_MAX);pointer(1,0xF8,1);CHECK(run());
    init(2);word(1,0xD8,8);flt(1,0x118,0);CHECK(!run()); /* child conversion precedes hidden check */
    init(2);word(1,0xD8,8);pointer(1,0xF0,0);CHECK(!run());
    init(2);pointer(1,0xE0,(uintptr_t)context_bytes+8);CHECK(!run());
    init(2);pointer(1,0,PICK_BASE+DB67_VT_WINDOW_RVA);CHECK(!run());
    init(2);pointer(1,0,PICK_BASE+DB67_VT_WINDOW_RVA);word(1,0xD8,8);CHECK(run());
    init(2);pointer(1,0,PICK_BASE+0x100u);CHECK(!run());
    init(2);cells[0].value=PICK_BASE+0x100u;CHECK(!run());
    init(2);word(0,0x104,257);CHECK(!run());
    init(2);word(0,0x100,0);CHECK(!run());
    init(2);fixture[0].children[1]=node(1);word(0,0x104,2);CHECK(!run());
    init(2);fixture[1].children[0]=node(0);word(1,0x104,1);CHECK(!run());
    init(2);flt(1,0x120,NAN);CHECK(!run());
    init(2);flt(1,0x130,-1);CHECK(!run());
    init(2);flt(1,0x11C,0);CHECK(run()); /* unused secondary scale need not be positive */
    init(2);mutate_at=node(1)+0xD0;mutate_kind=1;CHECK(!run());
    init(2);mutate_at=(uintptr_t)fixture[0].children;mutate_kind=2;CHECK(!run());
    init(2);pointer(1,0,PICK_BASE+DB67_VT_BUTTON_RVA);pointer(1,0xD0,(uintptr_t)material_bytes);
    mutate_at=(uintptr_t)material_bytes+0x238;mutate_kind=3;CHECK(!run());
    init(34);for(unsigned i=0;i<34;++i){pointer(i,0xF0,i?node(i-1):0);word(i,0x104,i<32?1:0);fixture[i].children[0]=node(i+1);}
    CHECK(run());word(32,0x104,1);CHECK(!run());
    init(1);RdsScope *scope=rds_begin();CHECK(scope);CHECK(!s67_pick_tree(node(0),(uintptr_t)context_bytes));CHECK(!rds_finish(scope,FALSE));
    CHECK(!private_reads);
        for(unsigned i=0;i<3;++i){init(2);fixture[1].bytes[0x151]=(unsigned char)(i==0?0x44:i==1?0x21:0x42);CHECK(run());}
    init(2);fixture[1].bytes[0x152]=0x13;CHECK(!run());
    init(2);fixture[1].bytes[0x151]=0x88;CHECK(!run());
        init(2);code(DB67_VT_WINDOW_RVA,0x90DB9A0u);pointer(1,0,PICK_BASE+DB67_VT_WINDOW_RVA);flt(1,0x130,0);pointer(1,0xD0,0xDEADBEEF);CHECK(run());
    init(2);code(DB67_VT_WINDOW_RVA,0x90DB9A0u);pointer(1,0,PICK_BASE+DB67_VT_WINDOW_RVA);flt(1,0x134,0);word(1,0xD8,0x20000);CHECK(!run());
    init(2);code(DB67_VT_WINDOW_RVA,0x90DB9A0u);pointer(1,0,PICK_BASE+DB67_VT_WINDOW_RVA);CHECK(!run());
    init(2);cells[3].value=PICK_BASE+0x90C8E90u;pointer(1,0,PICK_BASE+DB67_VT_WINDOW_RVA);flt(1,0x130,0);CHECK(!run());
        point_init(2);CHECK(point_run(50,10));CHECK(p_transforms==1);
    point_init(2);pointer(1,0,PICK_BASE+DB67_VT_TEXT_RVA);pointer(1,0xD0,0xDEADBEEF);flt(1,0x120,1000);CHECK(point_run(50,10));
    point_init(2);pointer(1,0,PICK_BASE+DB67_VT_TEXT_RVA);CHECK(!point_run(50,10));
    point_init(2);pointer(1,0,PICK_BASE+DB67_VT_BUTTON_RVA);pointer(1,0xD0,(uintptr_t)material_bytes);CHECK(point_run(50,10));
    point_init(2);pointer(1,0,PICK_BASE+DB67_VT_WINDOW_RVA);flt(1,0x120,1000);CHECK(point_run(50,10));
    point_init(2);pointer(1,0,PICK_BASE+DB67_VT_WINDOW_RVA);CHECK(!point_run(50,10));
    point_init(3);word(0,0x104,1);pointer(2,0xF0,node(1));fixture[1].children[0]=node(2);word(1,0x104,1);flt(1,0x120,1000);pointer(2,0,PICK_BASE+0x100u);
    CHECK(point_run(50,10));CHECK(p_transforms==1);word(1,0xD8,0x20000);CHECK(!point_run(50,10));
    point_init(2);p_cancel=1;CHECK(!point_run(50,10));
    point_init(2);p_mutate=1;CHECK(!point_run(50,10));
    point_init(2);CHECK(!point_run(NAN,10));
    point_init(2);word(1,0xD8,8);pointer(1,0xD0,0xDEADBEEF);CHECK(point_run(50,10));CHECK(!p_transforms);

    point_init(2);pointer(1,0,PICK_BASE+DB67_VT_WINDOW_RVA);pointer(1,0xD0,(uintptr_t)material_bytes);
    {uintptr_t value=PICK_BASE+0xD010FD8u;memcpy(material_bytes,&value,8);value=node(1);memcpy(material_bytes+0x18,&value,8);}
    cells[cell_count++]=(PickCell){PICK_BASE+0xD010FD8u+0x30,PICK_BASE+0xA43E570u};CHECK(point_run(50,10));
    {uintptr_t value=0xDEADBEEF;memcpy(material_bytes+0x1F0,&value,8);}CHECK(!point_run(50,10));
    memset(material_bytes+0x1F0,0,8);memset(material_bytes+0x18,0,8);CHECK(!point_run(50,10));
    point_init(2);pointer(1,0,PICK_BASE+0xCCF8168u);code(0xCCF8168u,0x90C8E90u);CHECK(point_run(50,10));

    point_init(2);pointer(1,0,PICK_BASE+DB67_VT_TEXT_RVA);pointer(1,0xD0,(uintptr_t)material_bytes);
    {uintptr_t value=PICK_BASE+0xD0108D8u;memcpy(material_bytes,&value,8);value=node(1);memcpy(material_bytes+0x18,&value,8);}CHECK(point_run(50,10));
    {uint32_t value=1;memcpy(material_bytes+0x30C,&value,4);}CHECK(!point_run(50,10));
    memset(material_bytes+0x30C,0,4);pointer(1,0xE8,0xDEADBEEF);CHECK(!point_run(50,10));
    pointer(1,0xE8,(uintptr_t)plain_controller);memset(plain_controller,0,sizeof(plain_controller));CHECK(point_run(50,10));
    plain_controller[0x54]=1;CHECK(!point_run(50,10));
    pointer(1,0xE8,0);memset(material_bytes+0x18,0,8);CHECK(!point_run(50,10));
    /* FlowContainer is only another exact geometric predicate family. A
     * poisoned child outside the point is skipped; forced traversal and
     * changed slots must still refuse, without private/material reads. */
    point_init(3);code(0xD00F5D8u,0x90C8E90u);pointer(1,0,PICK_BASE+0xD00F5D8u);
    word(0,0x104,1);pointer(2,0xF0,node(1));word(1,0x104,1);fixture[1].children[0]=node(2);
    flt(1,0x120,1000);pointer(1,0xD0,0xDEADBEEF);pointer(2,0,PICK_BASE+0x100u);
    CHECK(point_run(50,10));word(1,0xD8,0x20000);CHECK(!point_run(50,10));
    point_init(2);code(0xD00F5D8u,0x90C8E90u);pointer(1,0,PICK_BASE+0xD00F5D8u);pointer(1,0xD0,0xDEADBEEF);
    CHECK(point_run(50,10));cells[cell_count-1u].value=PICK_BASE+0x90C8E91u;CHECK(!point_run(50,10));
    point_init(2);code(0xD00F5D8u,0x90C8E90u);pointer(1,0,PICK_BASE+0xD00F5D0u);CHECK(!point_run(50,10));
    printf("PASS db67_stage_picker_point checks=%u game_calls=0 private_payload_reads=0 game_start=0 installed=0\n",checks);
    return 0;
}

/* Production panel binder against synthetic metadata services and own buffers.
 * No EU5, native callback, game mutations, speech or private preset values. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define BUTTON_VTABLE_RVA 0x631BF20u
#define TESTER_ROW_VTABLE_RVA 0x630F7E0u
#define MRC_PRESET_LIMIT 128u
#define ST_BINDING_DEPTH 32u
#define BASE UINT64_C(0x140000000)
#define GetModuleHandleW(x) ((HMODULE)(uintptr_t)BASE)
enum {MGR_OPEN=2};
typedef struct AmBindingVector {uintptr_t array;int32_t capacity,count;} AmBindingVector;
typedef AmBindingVector LoadGameVector;
typedef struct MgrNode {uintptr_t widget,vtable,parent,context,children;uint32_t capacity,count,flags;} MgrNode;
typedef struct MgrView {uintptr_t controller,context,window,record,data;uint32_t type;unsigned state;} MgrView;
typedef struct MrcRoot {MgrView view;MgrNode body[4];BOOL loaded;} MrcRoot;
typedef struct StBindingNode {uintptr_t widget,vtable,context,parent,data,redirect,record,value;uint32_t flags;unsigned char tag,supplied,initialized;} StBindingNode;
typedef struct MpExpressionBinding {
    uintptr_t address,wrapper,argument,argument_wrapper;AmBindingVector nested,args,literals,dependencies;
    uint32_t type,dependency_type,argument_type;int32_t passed,kind,dependency,argument_kind;unsigned char flag;
} MpExpressionBinding;
typedef struct MpCallbackBinding {uintptr_t address,callback,function,owner;MpExpressionBinding expression;} MpCallbackBinding;
typedef struct Widget {uint64_t word[0xA40u/8u];} Widget;
typedef struct Buffer {uint64_t word[0x280u/8u];} Buffer;
static Widget widgets[15];static MgrNode nodes[15];static StBindingNode binding_nodes[15];
static uintptr_t child[15][5];static _Alignas(8) unsigned char context[8],controller[0x180];
static Buffer managers[4],singles[4],actions[4],expressions[4][2],nested;
static uint64_t callback_records[4][2][9],callback_objects[4][2][3],dependencies[4][2][2];
static uintptr_t presets[2];static uint64_t preset_objects[2][4];
static MrcRoot root;static unsigned checks,failures,callback_reads;static BOOL changing;
#define CHECK(x) do{++checks;if(!(x)){++failures;printf("FAIL line=%u: %s\n",__LINE__,#x);}}while(0)
static void put(uintptr_t at,const void *value,size_t bytes){memcpy((void *)at,value,bytes);}
static void u8(uintptr_t at,unsigned char v){put(at,&v,1);}
static void u32(uintptr_t at,uint32_t v){put(at,&v,4);}
static void ptr(uintptr_t at,uintptr_t v){put(at,&v,8);}
static BOOL read_exact(uintptr_t at,void *out,SIZE_T bytes) {
    if(bytes==8u && (at==BASE+0x630B4B0u+0x10u || at==BASE+0x657D1B0u+0x10u)) {
        uintptr_t value=BASE+(at==BASE+0x630B4B0u+0x10u?0xE75C20u:0x329F550u);memcpy(out,&value,8);return TRUE;
    }
    SIZE_T got=0;return ReadProcessMemory(GetCurrentProcess(),(void *)at,out,bytes,&got) && got==bytes;
}
static BOOL ld_pointer(uintptr_t at){return at>=0x10000u && at<UINT64_C(0x800000000000) && !(at&7u);}
static BOOL ach_vt(uintptr_t at,unsigned vt){uintptr_t value=0;return read_exact(at,&value,8) && value==BASE+vt;}
static BOOL am_binding_vector(uintptr_t at,unsigned limit,unsigned stride,int expected,AmBindingVector *out) {
    AmBindingVector v={0};
    if(!read_exact(at,&v,sizeof(v)) || v.count<0 || (unsigned)v.count>limit || v.capacity<v.count ||
       v.capacity>4096 || (expected>=0 && v.count!=expected) ||
       (v.count && (!ld_pointer(v.array) || v.array>UINTPTR_MAX-(uintptr_t)v.count*stride)))return FALSE;
    *out=v;return TRUE;
}
static BOOL ld_vector(uintptr_t at,unsigned limit,unsigned stride,LoadGameVector *out){return am_binding_vector(at,limit,stride,-1,out);}
static BOOL mrc_child(const MgrNode *parent,unsigned slot,unsigned vt,unsigned count,BOOL active,MgrNode *out) {
    if(!parent || slot>=parent->count)return FALSE;uintptr_t at=0;
    if(!read_exact(parent->children+(uintptr_t)slot*8u,&at,8))return FALSE;
    for(unsigned i=0;i<15u;++i)if(nodes[i].widget==at) {
        MgrNode *n=&nodes[i];
        if(n->parent!=parent->widget || n->context!=parent->context || n->vtable!=BASE+vt ||
           n->count!=count || (active && (n->flags&0x18u)))return FALSE;
        *out=*n;return TRUE;
    }
    return FALSE;
}
static BOOL st_binding_node(uintptr_t widget,uintptr_t wanted,uint32_t type,StBindingNode *out) {
    if(type!=44u)return FALSE;
    for(unsigned i=0;i<15u;++i)if(nodes[i].widget==widget) {
        if(wanted) {
            unsigned matches=0;for(unsigned j=0;j<nodes[i].count;++j)if(child[i][j]==wanted)++matches;
            if(matches!=1u)return FALSE;
        }
        *out=binding_nodes[i];return TRUE;
    }
    return FALSE;
}
/* Existing mrb_callback's metadata service is represented by real own-buffer
 * VT/owner/wrapper/type/vector fields. The production binder decides order,
 * exact wrapper pair and which supplied controller can own the operation. */
static BOOL mrb_callback(uintptr_t at,uintptr_t button,unsigned vt,unsigned dispatcher,unsigned wrapper,uint32_t type,MpCallbackBinding *out) {
    MpCallbackBinding c={0};c.address=at;uintptr_t e=0;
    if(changing && ++callback_reads>2u)return FALSE;
    if(!read_exact(at+0x40u,&c.callback,8) || !ach_vt(c.callback,vt) ||
       !read_exact(BASE+vt+0x10u,&c.function,8) || c.function!=BASE+dispatcher ||
       !read_exact(c.callback+8u,&c.owner,8) || c.owner!=button ||
       !read_exact(c.callback+0x10u,&e,8))return FALSE;
    MpExpressionBinding *x=&c.expression;x->address=e;
    unsigned dependent=type!=UINT32_MAX;
    if(!am_binding_vector(e,0u,96u,0,&x->nested) || !am_binding_vector(e+0x18u,0u,32u,0,&x->args) ||
       !am_binding_vector(e+0xA0u,0u,48u,0,&x->literals) ||
       !am_binding_vector(e+0xB8u,dependent,8u,(int)dependent,&x->dependencies) ||
       !read_exact(e+0x34u,&x->passed,4) || x->passed || !read_exact(e+0x38u,&x->kind,4) || x->kind!=3 ||
       !read_exact(e+0x40u,&x->wrapper,8) || x->wrapper!=BASE+wrapper ||
       !read_exact(e+0x58u,&x->type,4) || x->type!=type || !read_exact(e+0x5Cu,&x->flag,1) || x->flag ||
       !read_exact(e+0x64u,&x->dependency,4) || x->dependency!=(dependent?0:-1))return FALSE;
    if(dependent && (!read_exact(x->dependencies.array,&x->dependency_type,4) || x->dependency_type!=type))return FALSE;
    *out=c;return TRUE;
}
#include "map_rules_panel_binding.inc"
static MrpBinding output,zero;
static void vector(uintptr_t at,uintptr_t array,unsigned count){AmBindingVector v={array,(int32_t)count,(int32_t)count};put(at,&v,sizeof(v));}
static void node(unsigned i,unsigned vt,unsigned count) {
    nodes[i]=(MgrNode){(uintptr_t)&widgets[i],BASE+vt,0,(uintptr_t)context,(uintptr_t)child[i],count,count,0x4020u};
    ptr(nodes[i].widget,BASE+vt);
    binding_nodes[i].widget=nodes[i].widget;binding_nodes[i].vtable=nodes[i].vtable;
    binding_nodes[i].context=(uintptr_t)context;binding_nodes[i].flags=0x4020u;
}
static void link(unsigned parent,unsigned slot,unsigned index){child[parent][slot]=nodes[index].widget;nodes[index].parent=nodes[parent].widget;binding_nodes[index].parent=nodes[parent].widget;}
static void expression(unsigned kind,unsigned index,unsigned wrapper,uint32_t type) {
    uintptr_t e=(uintptr_t)&expressions[kind][index];u32(e+0x38u,3u);ptr(e+0x40u,BASE+wrapper);u32(e+0x58u,type);
    u32(e+0x64u,type==UINT32_MAX?UINT32_MAX:0u);dependencies[kind][index][0]=type;
    vector(e+0xB8u,(uintptr_t)dependencies[kind][index],type==UINT32_MAX?0u:1u);
    callback_objects[kind][index][2]=e;
}
static void setup(void) {
    ZeroMemory(widgets,sizeof(widgets));ZeroMemory(nodes,sizeof(nodes));ZeroMemory(binding_nodes,sizeof(binding_nodes));ZeroMemory(child,sizeof(child));
    ZeroMemory(controller,sizeof(controller));ZeroMemory(managers,sizeof(managers));ZeroMemory(singles,sizeof(singles));ZeroMemory(actions,sizeof(actions));
    ZeroMemory(expressions,sizeof(expressions));ZeroMemory(&nested,sizeof(nested));ZeroMemory(callback_records,sizeof(callback_records));ZeroMemory(callback_objects,sizeof(callback_objects));
    ZeroMemory(dependencies,sizeof(dependencies));ZeroMemory(&root,sizeof(root));callback_reads=0;changing=FALSE;
    node(0,0x6565C10u,1);node(1,0x630FE00u,5);link(0,0,1);node(2,0x630FE00u,3);link(1,0,2);
    node(3,0x6315CE8u,1);node(4,TESTER_ROW_VTABLE_RVA,2);node(5,0x6315CE8u,1);node(6,TESTER_ROW_VTABLE_RVA,3);node(7,BUTTON_VTABLE_RVA,3);
    link(2,0,3);link(3,0,4);link(4,0,5);link(5,0,6);link(6,0,7);
    node(8,0x6315CE8u,1);node(9,TESTER_ROW_VTABLE_RVA,2);node(10,BUTTON_VTABLE_RVA,2);link(2,1,8);link(8,0,9);link(9,1,10);
    node(11,0x6315CE8u,1);node(12,TESTER_ROW_VTABLE_RVA,2);node(13,BUTTON_VTABLE_RVA,2);node(14,BUTTON_VTABLE_RVA,2);link(2,2,11);link(11,0,12);link(12,0,13);link(12,1,14);
    root.loaded=TRUE;root.view=(MgrView){(uintptr_t)controller,(uintptr_t)context,nodes[0].widget,0x11000u,0x12000u,44u,MGR_OPEN};root.body[3]=nodes[1];
    binding_nodes[0].supplied=binding_nodes[0].tag=binding_nodes[0].initialized=1u;
    binding_nodes[0].value=root.view.controller;binding_nodes[0].record=root.view.record;binding_nodes[0].data=root.view.data;
    static const unsigned button_index[]={7u,10u,13u,14u};
    for(unsigned kind=0;kind<4u;++kind) {
        uintptr_t button=nodes[button_index[kind]].widget;
        unsigned count=kind==3u?1u:2u;
        for(unsigned c=0;c<count;++c) {
            callback_records[kind][c][8]=(uintptr_t)callback_objects[kind][c];
            callback_objects[kind][c][0]=BASE+(kind?0x630B4B0u:0x657D1B0u);callback_objects[kind][c][1]=button;
        }
        if(!kind)vector(button+0x310u,(uintptr_t)callback_records[kind],count);
        else {
            uintptr_t manager=(uintptr_t)&managers[kind],single=(uintptr_t)&singles[kind],action=(uintptr_t)&actions[kind];
            ptr(button+0xA00u,manager);ptr(manager,BASE+0x62FA988u);ptr(manager+0x88u,single);
            ptr(single,BASE+0x631D9B8u);ptr(single+0x10u,button);
            vector(button+0xA08u,action,1u);vector(action,(uintptr_t)callback_records[kind],count);u8(action+0xD0u,99u);
        }
    }
    expression(0,0,0x7920D0u,44u);expression(0,1,0x787610u,UINT32_MAX);
    expression(1,0,0x1E34D00u,44u);expression(1,1,0x787610u,UINT32_MAX);
    expression(2,0,0x1E356A0u,44u);expression(2,1,0x1E34F20u,44u);
    expression(3,0,0x1E34DC0u,44u);
    uintptr_t e=(uintptr_t)&expressions[3][0],n=(uintptr_t)&nested;
    vector(e,n,1u);vector(e+0xB8u,(uintptr_t)dependencies[3][0],2u);dependencies[3][0][1]=44u;u32(e+0x64u,1u);
    u32(n+0x20u,2u);ptr(n+0x28u,BASE+0x1E35580u);u32(n+0x40u,44u);u8(n+0x44u,1u);
    vector((uintptr_t)controller+0x80u,(uintptr_t)presets,0u);u32((uintptr_t)controller+0xC0u,UINT32_MAX);
}
static void refused(unsigned kind){memset(&output,0xA5,sizeof(output));CHECK(!mrp_binding(&root,kind,&output));CHECK(!memcmp(&output,&zero,sizeof(output)));}
int main(void) {
    for(unsigned kind=MRP_IRONMAN;kind<=MRP_DELETE_PRESET;++kind) {
        setup();CHECK(mrp_binding(&root,kind,&output));
        CHECK(output.kind==kind && output.controller==root.view.controller && output.type==44u && output.resolved==output.depth);
        CHECK(output.enabled==(kind!=MRP_DELETE_PRESET));
    }
    setup();presets[0]=(uintptr_t)preset_objects[0];presets[1]=(uintptr_t)preset_objects[1];
    vector((uintptr_t)controller+0x80u,(uintptr_t)presets,2u);u32((uintptr_t)controller+0xC0u,1u);
    CHECK(mrp_binding(&root,MRP_DELETE_PRESET,&output) && output.enabled && output.selected==1 && output.selected_preset==presets[1]);
    presets[1]=presets[0];refused(MRP_DELETE_PRESET);
    setup();u32((uintptr_t)controller+0xC0u,0u);refused(MRP_DELETE_PRESET);
    setup();u32((uintptr_t)controller+0xC0u,UINT32_MAX-1u);refused(MRP_DELETE_PRESET);
    setup();vector((uintptr_t)controller+0x80u,(uintptr_t)presets,129u);refused(MRP_DELETE_PRESET);
    setup();root.loaded=FALSE;refused(MRP_IRONMAN);setup();root.view.state=1u;refused(MRP_RESET);
    setup();root.view.type=45u;refused(MRP_IRONMAN);setup();root.view.context++;refused(MRP_RESET);
    setup();refused(0u);refused(99u);
    setup();nodes[7].vtable++;refused(MRP_IRONMAN);
    setup();nodes[10].count++;refused(MRP_RESET);setup();nodes[13].parent=0u;refused(MRP_OPEN_PRESET_MANAGER);
    setup();nodes[11].flags|=8u;refused(MRP_OPEN_PRESET_MANAGER);
    setup();binding_nodes[7].context=0u;refused(MRP_IRONMAN);
    setup();binding_nodes[6].parent=nodes[7].widget;refused(MRP_IRONMAN);
    setup();binding_nodes[6].redirect=0xDEAD0u;refused(MRP_IRONMAN);
    setup();binding_nodes[0].value++;refused(MRP_RESET);
    setup();binding_nodes[0].record++;refused(MRP_RESET);setup();binding_nodes[0].data++;refused(MRP_RESET);
    setup();binding_nodes[0].tag=0u;refused(MRP_RESET);setup();binding_nodes[0].supplied=0u;refused(MRP_RESET);
    setup();binding_nodes[9].supplied=binding_nodes[9].tag=1u;binding_nodes[9].value=root.view.controller;refused(MRP_RESET);
    setup();child[1][1]=nodes[2].widget;refused(MRP_RESET); /* Duplicate reciprocal membership. */
    setup();nodes[7].flags|=2u;binding_nodes[7].flags|=2u;
    CHECK(mrp_binding(&root,MRP_IRONMAN,&output) && !output.enabled);
    setup();binding_nodes[0].flags|=2u;CHECK(mrp_binding(&root,MRP_RESET,&output) && !output.enabled);
    /* D0 is an opaque expression marker. Neither99 nor0 evaluates native
     * enabled state; common native mode/blocked/actor gates remain required. */
    for(unsigned marker=0u;marker<2u;++marker)for(unsigned kind=MRP_RESET;kind<=MRP_DELETE_PRESET;++kind) {
        setup();u8((uintptr_t)&actions[kind-1u]+0xD0u,marker?99u:0u);
        CHECK(mrp_binding(&root,kind,&output) && output.action_marker==(marker?99u:0u));
        CHECK(output.enabled==(kind!=MRP_DELETE_PRESET));
        binding_nodes[0].flags|=2u;
        CHECK(mrp_binding(&root,kind,&output) && !output.enabled); /* Marker0 never grants permission. */
    }
    setup();u8((uintptr_t)&actions[1]+0x268u,1u);refused(MRP_RESET);
    setup();u32((uintptr_t)&actions[1]+0xB4u,1u);refused(MRP_RESET);
    setup();ptr((uintptr_t)&actions[1]+0xC0u,0x10000u);refused(MRP_RESET);
    setup();vector((uintptr_t)&actions[1]+0x20u,(uintptr_t)presets,1u);refused(MRP_RESET);
    setup();ptr((uintptr_t)&managers[1]+0x10u,0x10000u);refused(MRP_RESET);
    setup();ptr((uintptr_t)&managers[1]+0x130u,0x10000u);refused(MRP_RESET);
    setup();ptr((uintptr_t)&managers[1]+0x170u,0x10000u);refused(MRP_RESET);
    setup();ptr((uintptr_t)&singles[1]+0x10u,nodes[13].widget);refused(MRP_RESET);
    setup();u32((uintptr_t)&singles[1]+0x18u,1u);refused(MRP_RESET);
    setup();ptr(nodes[7].widget+0xA00u,(uintptr_t)&managers[1]);refused(MRP_IRONMAN);
    setup();vector(nodes[7].widget+0xA08u,(uintptr_t)&actions[1],1u);refused(MRP_IRONMAN);
    setup();vector(nodes[7].widget+0x310u,(uintptr_t)callback_records[0],1u);refused(MRP_IRONMAN);
    setup();u32(nodes[7].widget+0x328u,1u);refused(MRP_IRONMAN);
    setup();u32(nodes[7].widget+0x32Cu,3u);refused(MRP_IRONMAN);
    setup();callback_objects[0][0][1]=nodes[10].widget;refused(MRP_IRONMAN);
    setup();expression(0,0,0x787610u,44u);refused(MRP_IRONMAN);
    setup();expression(0,1,0x7920D0u,UINT32_MAX);refused(MRP_IRONMAN);
    setup();expression(1,0,0x1E356A0u,44u);refused(MRP_RESET);
    setup();expression(2,1,0x787610u,44u);refused(MRP_OPEN_PRESET_MANAGER);
    setup();expression(2,1,0x1E34F20u,UINT32_MAX);refused(MRP_OPEN_PRESET_MANAGER);
    setup();u32((uintptr_t)&nested+0x48u,1u);refused(MRP_DELETE_PRESET);
    setup();u32((uintptr_t)&nested+0x4Cu,1u);refused(MRP_DELETE_PRESET);
    setup();u8((uintptr_t)&nested+0x44u,0u);refused(MRP_DELETE_PRESET);
    setup();ptr((uintptr_t)&nested+0x28u,BASE+0x1E35581u);refused(MRP_DELETE_PRESET);
    setup();u32((uintptr_t)&expressions[3][0]+0x64u,0u);refused(MRP_DELETE_PRESET);
    setup();dependencies[3][0][1]=45u;refused(MRP_DELETE_PRESET);
    setup();changing=TRUE;refused(MRP_IRONMAN);
    printf("map_rules_panel_binding: %u checks, %u failures; synthetic metadata only, no native call or private payload\n",checks,failures);
    return failures?1:0;
}

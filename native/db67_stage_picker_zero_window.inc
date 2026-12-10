/* Read-only DB67 graph preflight. No native/UI calls. Caller separately owns
 * actor/session and the native picker result. Include native_preflight first.
 * RDS validates the whole dependency set twice; existing RDS budgets remain.
 */
#include <math.h>
#ifndef S67_PUBLIC_ICON_RVA
#define S67_PUBLIC_ICON_RVA 0xCCF8168u
#endif
#ifndef S67_PICK_WIDGET_HIT_RVA
#define S67_PICK_WIDGET_HIT_RVA 0x90C8E90u
#define S67_PICK_BUTTON_HIT_RVA 0xA0B8E10u
#define S67_PICK_TEXT_HIT_RVA 0x53DA0F0u
#define S67_PICK_WINDOW_HIT_RVA 0x90DB9A0u
#define S67_PICK_FLOW_RVA 0xD00F5D8u
#endif
#define S67_PICK_NODES 4096u
#define S67_PICK_CHILDREN 256u
#define S67_PICK_DEPTH 32u
#define S67_PICK_SEEN 8192u
typedef struct S67PickNode {uintptr_t address,parent;unsigned depth;} S67PickNode;
typedef struct S67PickHeader {
    uintptr_t material;uint32_t flags,padding;uintptr_t context,reserved,parent,children;
    uint32_t capacity,count;
} S67PickHeader;
_Static_assert(sizeof(S67PickHeader)==0x38,"DB67 D0..107 picker metadata");
static BOOL s67p_seen(uintptr_t seen[S67_PICK_SEEN],uintptr_t address) {
    if(address<0x10000u || address>UINT64_C(0x00007fffffffffff))return FALSE;
    unsigned slot=(unsigned)(((address>>4)*UINT64_C(0x9E3779B97F4A7C15))>>51);
    for(unsigned i=0;i<S67_PICK_SEEN;++i){unsigned at=(slot+i)&(S67_PICK_SEEN-1u);
        if(seen[at]==address)return FALSE;if(!seen[at]){seen[at]=address;return TRUE;}}
    return FALSE;
}
/* 1 geometric Widget, 2 UberButton, 3 Textbox, 4 known but unsupported Window. */
static unsigned s67p_kind(uintptr_t base,uintptr_t vt) {
    static const unsigned geometric[]={DB67_VT_WIDGET_RVA,DB67_VT_UBER_WIDGET_RVA,
        DB67_VT_HBOX_RVA,DB67_VT_VBOX_RVA,DB67_VT_SCROLL_RVA,DB67_VT_BUTTON_BASE_RVA,
        DB67_VT_SCROLL_BASE_RVA,
#ifdef S67_PICK_SCROLLBAR_RVA
        S67_PICK_SCROLLBAR_RVA,
#endif
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        S67_PICK_GRID_RVA,
#endif
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
        0xCBB13B8u,
#endif
#ifndef S67_PICK_TESTER_5D52
        DB67_VT_UBER_SCROLL_WIDGET_RVA,
#endif
        S67_PUBLIC_ICON_RVA,S67_PICK_FLOW_RVA};
    if(vt==base+DB67_VT_BUTTON_RVA)return 2;
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    if(vt==base+S67_PICK_CHECK_RVA)return 2;
#endif
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    if(vt==base+0xCBB4148u)return 5;
#endif
    if(vt==base+DB67_VT_TEXT_RVA || vt==base+DB67_VT_TEXT_BASE_RVA
#ifndef S67_PICK_TESTER_5D52
       || vt==base+DB67_VT_UBER_TEXT_WIDGET_RVA
#endif
    )return 3;
    if(vt==base+DB67_VT_WINDOW_RVA)return 4;
    for(unsigned i=0;i<sizeof(geometric)/sizeof(geometric[0]);++i)if(vt==base+geometric[i])return 1;
    return 0;
}
static BOOL s67p_geometry(uintptr_t address) {
    float scale[2],position[2],size[2];unsigned char mode[2];
    if(!read_exact(address+0x118,scale,8) || !read_exact(address+0x120,position,8) ||
       !read_exact(address+0x130,size,8) || !read_exact(address+0x151,mode,2))return FALSE;
    for(unsigned i=0;i<2;++i)if(!isfinite(scale[i]) || (i==0 && scale[i]<=0) || !isfinite(position[i]) ||
        !isfinite(size[i]) || size[i]<0 || !isfinite(size[i]*scale[0]))return FALSE;
        for(unsigned i=0;i<2;++i){unsigned lo=mode[i]&7u,hi=mode[i]&0x70u;
        if(mode[i] && ((mode[i]&0x88u) || !lo || (lo&(lo-1u)) || !hi || (hi&(hi-1u))))return FALSE;}
    return TRUE;
}
static BOOL s67p_text_early(uintptr_t address) {
    unsigned char flags=0;uintptr_t pointer=0;
    if(!read_exact(address+0x408,&flags,1))return FALSE;
    if(flags&0x20u)return TRUE;
    static const unsigned offsets[3]={0x1D0,0x1D8,0x3A8};
    for(unsigned i=0;i<3;++i){if(!read_exact(address+offsets[i],&pointer,8))return FALSE;if(pointer)return TRUE;}
    /* E8+54, child callbacks, dynamic cast and TextWidget layout are not admitted. */
    return FALSE;
}
static int s67p_read(void *opaque,uintptr_t at,void *out,size_t bytes) {
    (void)opaque;return read_exact(at,out,bytes);
}
static BOOL s67p_walk(uintptr_t root,uintptr_t context) {
    S67PickNode nodes[S67_PICK_NODES];uintptr_t seen[S67_PICK_SEEN]={0};
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);unsigned head=0,tail=1;
    if(context<0x10000u || context>UINT64_C(0x00007fffffffffff) || !s67p_seen(seen,root))return FALSE;
    nodes[0]=(S67PickNode){root,0,0};Db67NativeReadOps ops={NULL,s67p_read};
    while(head<tail) {
        S67PickNode node=nodes[head++];S67PickHeader header;uintptr_t vt=0,function=0,children[S67_PICK_CHILDREN];
        if(!read_exact(node.address,&vt,8) || !read_exact(node.address+0xD0,&header,sizeof(header)) ||
           (node.depth && header.parent!=node.parent) || header.context!=context)return FALSE;
        unsigned kind=s67p_kind(base,vt);if(!kind)return FALSE;
        /* Parent calls90C5200 BEFORE WidgetPick sees the child's hidden bit. */
        if(!s67p_geometry(node.address))return FALSE;
        if(header.flags&8u)continue;
        if(!read_exact(vt+0x58,&function,8))return FALSE;
        if(kind==4){float size[2];
            if(function!=base+S67_PICK_WINDOW_HIT_RVA || (header.flags&0x20000u) || !read_exact(node.address+0x130,size,8) ||
               (size[0]!=0.0f && size[1]!=0.0f))return FALSE;
            continue; /* exact Window predicate returns false before material; native skips children. */
        }
        uintptr_t expected=base+(kind==2?S67_PICK_BUTTON_HIT_RVA:kind==3?S67_PICK_TEXT_HIT_RVA:S67_PICK_WIDGET_HIT_RVA);
        if(function!=expected)return FALSE;
        /* D8&2 is not a skip in native WidgetPick; disabled text still needs this. */
        if(kind==3 && !s67p_text_early(node.address))return FALSE;
        Db67NativeWidgetTarget target={base,node.address,context,vt};Db67NativeWidgetMetadata metadata;
        unsigned reason=kind==2?db67_native_widget_check(&ops,&target,&metadata):
            db67_native_widget_cache_check(&ops,&target,&metadata);
        if(reason!=DB67_NATIVE_METADATA_OBSERVED || metadata.method58!=expected)return FALSE;
        if(kind==2 && (!metadata.material || !metadata.material_mask_observed || metadata.material_mask238))return FALSE;
        /* Native validates its predicate before cache; an excluded node never visits children. */
        if(metadata.cache.mapped && metadata.cache.excluded)continue;
        if(header.count>S67_PICK_CHILDREN || header.capacity<header.count || header.capacity>65536u ||
           tail+header.count>S67_PICK_NODES || (header.count && node.depth>=S67_PICK_DEPTH))return FALSE;
        if(header.count && (!header.children || !read_exact(header.children,children,header.count*8u)))return FALSE;
        struct {uintptr_t array;uint32_t capacity,count;} again;
        if(!read_exact(node.address+0xF8,&again,sizeof(again)) || again.array!=header.children ||
           again.capacity!=header.capacity || again.count!=header.count)return FALSE;
        for(unsigned i=0;i<header.count;++i){if(!s67p_seen(seen,children[i]))return FALSE;
            nodes[tail++]=(S67PickNode){children[i],node.address,node.depth+1};}
    }return TRUE;
}
static BOOL s67_pick_tree(uintptr_t root,uintptr_t context) {
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    return rds_finish(scope,s67p_walk(root,context));
}

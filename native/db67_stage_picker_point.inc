/* Point-bounded proof for NativePick(mask=all, options=0/0). NativePick still
 * decides the actual hit. Exact predicates all test local bounds before any
 * material/controller path. A false predicate skips children unless D8&20000.
 * NativeChildPointTransform is a separately guarded, pure geometry callback.
 * No RDS scope spans it: completed per-node proofs are replayed at the end. */
#include "db67_stage_picker_zero_window.inc"
#ifndef S67_PICK_WINDOW_MATERIAL_RVA
#define S67_PICK_WINDOW_MATERIAL_RVA 0xD010FD8u
#define S67_PICK_WINDOW_MATERIAL_HIT_RVA 0xA43E570u
#define S67_PICK_TEXT_MATERIAL_RVA 0xD0108D8u
#define S67_PICK_TEXT_DEFAULT_ACTION_RVA 0xFB3E034u
#endif
typedef struct S67PointOps {
    void *opaque;
    BOOL (*current)(void *);
    BOOL (*transform)(void *,uintptr_t,const float[2],float[2]);
} S67PointOps;
typedef struct S67PointProof {
    RdsRange ranges[RDS_RANGE_LIMIT];unsigned count,bytes;
    unsigned char value[RDS_BYTE_LIMIT];
} S67PointProof;
typedef struct S67PointNode {uintptr_t address,parent;unsigned depth;float point[2];} S67PointNode;
/* Optional read-only probe observer. No GUI payload or runtime call is added. */
#ifndef S67_POINT_OBSERVE
#define S67_POINT_OBSERVE(node,stage) ((void)0)
#endif
/* Ghidra A43E570: exact Window material with null mask1F0 returns true
 * without reading material controller, UV transform or texture payload. */
static BOOL s67pp_window_material(uintptr_t base,uintptr_t widget) {
    uintptr_t material=0,vt=0,method=0,owner=0,mask=0;
    return read_exact(widget+0xD0,&material,8) && material && read_exact(material,&vt,8) && vt==base+S67_PICK_WINDOW_MATERIAL_RVA &&
        read_exact(vt+0x30,&method,8) && method==base+S67_PICK_WINDOW_MATERIAL_HIT_RVA &&
        read_exact(material+0x18,&owner,8) && owner==widget && read_exact(material+0x1F0,&mask,8) && !mask;
}
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
/* In the closed state the dropdown tests only its own base pane. It
 * converts coordinates through that direct child's verified ancestry. */
static BOOL s67pp_dropdown(uintptr_t base,uintptr_t widget,uintptr_t context) {
    uintptr_t pane=0,vt=0,owner=0,method=0;
    unsigned char open=0;
    float scale[2];
    return read_exact(widget+0x320,&open,1) && !open &&
        read_exact(widget+0x318,&pane,8) && (!pane ||
        (linked_child(widget,pane) && read_exact(pane,&vt,8) && vt==base+DB67_VT_UBER_WIDGET_RVA &&
         read_exact(vt+0x58,&method,8) && method==base+S67_PICK_WIDGET_HIT_RVA &&
         read_exact(pane+0xE0,&owner,8) && owner==context && s67p_geometry(pane) &&
         read_exact(pane+0x118,scale,8) && isfinite(scale[0]*scale[1]) && scale[0]*scale[1]>0.0f));
}
#endif
/* 53DA0F0 -> dynamic_cast(exact Textbox material, TextWidget) -> A437720.
 * A437720 reads primitive geometry and calls53D7030(layout+248). With zero
 * link count+C4 that helper returns the fixed default span before following
 * any line/glyph/span vector. The default span's action field must be zero.
 * The optional E8 data contributes only its zero metadata counter54.
 * No text, rich document, glyph/line/span vector or callback is sampled. */
static _Thread_local unsigned s67pp_plain_phase;
static BOOL s67pp_text_plain(uintptr_t base,uintptr_t widget) {
    uintptr_t vt=0,controller=0,material=0,owner=0,parent=0;uint32_t children=1,links=1,alignment=0,controller54=0;int32_t action=1;
    float scale[2],size[2],padding[4],geometry[4];
    s67pp_plain_phase=1;if(!read_exact(widget,&vt,8) || vt!=base+DB67_VT_TEXT_RVA ||
       !read_exact(widget+0xE8,&controller,8) ||
       (controller && ((controller&7u) || controller<0x10000u || controller>UINT64_C(0x00007fffffffffa0) ||
                       !read_exact(controller+0x54,&controller54,4) || controller54)) ||
       !read_exact(widget+0x104,&children,4) || children ||
       !read_exact(widget+0xD0,&material,8) || !material || !read_exact(material,&vt,8) || vt!=base+S67_PICK_TEXT_MATERIAL_RVA ||
       !read_exact(material+0x18,&owner,8) || owner!=widget || !read_exact(material+0x30C,&links,4) || links ||
       !read_exact(base+S67_PICK_TEXT_DEFAULT_ACTION_RVA,&action,4) || action || !read_exact(widget+0xF0,&parent,8) ||
       !read_exact(widget+0x118,scale,8) || !read_exact(widget+0x130,size,8) ||
       !read_exact(widget+0x3EC,padding,16) || !read_exact(material+0x274,geometry,16) ||
       !read_exact(material+0x370,&alignment,4))return FALSE;
    s67pp_plain_phase=2;float effective=scale[0]*(parent?scale[1]:1.0f);
    if(!isfinite(effective) || effective<=0 || effective>1024)return FALSE;
    s67pp_plain_phase=3;for(unsigned i=0;i<2;++i)if(!isfinite(size[i]) || size[i]<0 || size[i]>65536)return FALSE;
    s67pp_plain_phase=4;for(unsigned i=0;i<4;++i)if(!isfinite(padding[i]) || padding[i]<0 || padding[i]>65536)return FALSE;
    s67pp_plain_phase=5;for(unsigned i=0;i<4;++i)if(!isfinite(geometry[i]) || fabsf(geometry[i])>65536)return FALSE;
    s67pp_plain_phase=6;
    unsigned h=alignment&7u,v=alignment&0x70u;
    BOOL okay=(!h || !(h&(h-1u))) && (!v || !(v&(v-1u)));if(okay)s67pp_plain_phase=0;return okay;
}
static BOOL s67pp_finish(S67PointProof *proof,RdsScope *scope,BOOL okay) {
    if(!scope)return FALSE;
    if(okay && (scope->count>RDS_RANGE_LIMIT-proof->count || scope->bytes>RDS_BYTE_LIMIT-proof->bytes))okay=FALSE;
    if(okay) {
        for(unsigned i=0;i<scope->count;++i){RdsRange r=scope->range[i];r.offset+=proof->bytes;proof->ranges[proof->count++]=r;}
        memcpy(proof->value+proof->bytes,scope->value,scope->bytes);proof->bytes+=scope->bytes;
    }
    return rds_finish(scope,okay);
}
static BOOL s67pp_replay(const S67PointProof *proof,const S67PointOps *ops) {
    unsigned char bytes[RDS_READ_LIMIT];
    for(unsigned pass=0;pass<2;++pass)for(unsigned i=0;i<proof->count;++i){
        const RdsRange *r=&proof->ranges[i];
        if(r->bytes>sizeof(bytes) || !ops->current(ops->opaque))return FALSE;
        BOOL read=rds_raw_range(r->at,bytes,r->bytes,r->stride);
        if(read!=r->readable || (read && memcmp(bytes,proof->value+r->offset,r->bytes)))return FALSE;
    }
    return ops->current(ops->opaque);
}
static BOOL s67_pick_point_tree(uintptr_t root,uintptr_t context,const float point[2],const S67PointOps *ops) {
    if(!ops || !ops->current || !ops->transform || !point || !isfinite(point[0]) || !isfinite(point[1]) ||
       root<0x10000u || root>UINT64_C(0x00007fffffffffff) || context<0x10000u || context>UINT64_C(0x00007fffffffffff) || !ops->current(ops->opaque) || rds_current)return FALSE;
    S67PointProof *proof=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*proof));if(!proof)return FALSE;
    S67PointNode nodes[S67_PICK_NODES];uintptr_t seen[S67_PICK_SEEN]={0};
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);unsigned head=0,tail=1;BOOL okay=FALSE;
    nodes[0]=(S67PointNode){root,0,0,{point[0],point[1]}};s67p_seen(seen,root);
    while(head<tail){
        if(!ops->current(ops->opaque))goto done;
        S67PointNode node=nodes[head++];S67PickHeader h;uintptr_t vt=0,method=0;float size[2],parent_size[2];
        S67_POINT_OBSERVE(node.address,1);
        RdsScope *scope=rds_begin();if(!scope)goto done;
        BOOL valid=read_exact(node.address,&vt,8) && read_exact(node.address+0xD0,&h,sizeof(h)) &&
            h.context==context && (!node.depth || h.parent==node.parent) && s67p_kind(base,vt) &&
            s67p_geometry(node.address) && read_exact(node.address+0x130,size,8);
        if(valid && h.parent)valid=read_exact(h.parent+0x130,parent_size,8) && isfinite(parent_size[0]) && isfinite(parent_size[1]) &&
            parent_size[0]>=0 && parent_size[1]>=0;
        unsigned kind=valid?s67p_kind(base,vt):0;
        if(valid && !(h.flags&8u)) {
            uintptr_t expected=base+(kind==2?S67_PICK_BUTTON_HIT_RVA:kind==3?S67_PICK_TEXT_HIT_RVA:kind==4?S67_PICK_WINDOW_HIT_RVA:S67_PICK_WIDGET_HIT_RVA);
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
            if(kind==5)expected=base+0x5C1DF40u;
#endif
            valid=read_exact(vt+0x58,&method,8) && method==expected;
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
            if(valid && kind==5)valid=s67pp_dropdown(base,node.address,context);
#endif
        }
        if(!s67pp_finish(proof,scope,valid))goto done;
        if(h.flags&8u)continue; /* its geometry is proved, native won't call its predicate */
        S67_POINT_OBSERVE(node.address,2);
        float local[2]={node.point[0],node.point[1]};
        if(node.depth && (!ops->current(ops->opaque) || !ops->transform(ops->opaque,node.address,node.point,local)))goto done;
        if(!isfinite(local[0]) || !isfinite(local[1]) || !ops->current(ops->opaque))goto done;
        BOOL inside=local[0]>=0 && local[0]<size[0] && local[1]>=0 && local[1]<size[1];
        if(!inside && !(h.flags&0x20000u))continue;
        S67_POINT_OBSERVE(node.address,3);
        scope=rds_begin();if(!scope)goto done;
        valid=TRUE;
        if(inside && kind==3)valid=s67p_text_early(node.address) || s67pp_text_plain(base,node.address);
        if(kind==4 && inside)valid=s67pp_window_material(base,node.address);
        S67_POINT_OBSERVE(node.address,4);
        Db67NativeWidgetTarget target={base,node.address,context,vt};Db67NativeWidgetMetadata m;
        Db67NativeReadOps read_ops={NULL,s67p_read};
        if(valid) {
            unsigned reason=(inside && kind==2)?db67_native_widget_check(&read_ops,&target,&m):
#ifdef S67_PICK_TESTER_5D52
                (kind==2?DB67_NATIVE_ARGUMENT:db67_native_widget_known_cache_check(&read_ops,&target,method,&m));
#else
                db67_native_widget_cache_check(&read_ops,&target,&m);
#endif
            /* Out-of-bounds Button with forced traversal is conservatively
             * refused: cache-only intentionally excludes Button. */
            valid=reason==DB67_NATIVE_METADATA_OBSERVED && m.method58==method;
            if(valid && inside && kind==2)valid=m.material && m.material_mask_observed && !m.material_mask238;
        }
        uintptr_t children[S67_PICK_CHILDREN];
        BOOL excluded=valid && m.cache.mapped && m.cache.excluded;
        if(valid && !excluded){
            S67_POINT_OBSERVE(node.address,5);
            valid=h.count<=S67_PICK_CHILDREN && h.capacity>=h.count && h.capacity<=65536u && tail+h.count<=S67_PICK_NODES &&
                (!h.count || (node.depth<S67_PICK_DEPTH && h.children && read_exact(h.children,children,h.count*8u)));
            struct {uintptr_t array;uint32_t capacity,count;} again;
            if(valid)valid=read_exact(node.address+0xF8,&again,sizeof(again)) && again.array==h.children && again.capacity==h.capacity && again.count==h.count;
        }
        if(!s67pp_finish(proof,scope,valid))goto done;
        if(excluded)continue;
        for(unsigned i=0;i<h.count;++i){if(!s67p_seen(seen,children[i]))goto done;
            nodes[tail++]=(S67PointNode){children[i],node.address,node.depth+1,{local[0],local[1]}};}
    }
    S67_POINT_OBSERVE(root,6);
    okay=s67pp_replay(proof,ops);
done:SecureZeroMemory(proof,sizeof(*proof));HeapFree(GetProcessHeap(),0,proof);return okay;
}

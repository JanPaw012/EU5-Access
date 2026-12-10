#ifndef EU5ACCESS_TOOLTIP_OWNED_TREE
#define EU5ACCESS_TOOLTIP_OWNED_TREE
/* Structural authority for the canonical tooltip Show/Hide operation. No
 * content/model/private values or callback payloads are read here. The caller
 * separately proves exact EXE, frontend/owner thread, idle update, and source
 * eligibility (or cleanup-only ownership). Native Show/Hide performs its
 * ordinary GUI/layout callbacks; this is not a manual setter/no-op proof. */
typedef struct TtnTree {
    uintptr_t visited[TTE_NODE_LIMIT];unsigned count;
    uint64_t stamp;
} TtnTree;
#define TTN_ANCHOR_CHILD_LIMIT TTE_ANCESTOR_CHILD_LIMIT
static BOOL ttn_walk(const TteSource *s,uintptr_t widget,uintptr_t parent,unsigned depth,TtnTree *tree) {
    TteNode n={0},again={0};
    if(depth>TTE_DEPTH_LIMIT || tree->count==TTE_NODE_LIMIT ||
       !tte_node_structure(widget,parent,s->context,depth,&n))return FALSE;
    for(unsigned i=0;i<tree->count;++i)if(tree->visited[i]==widget)return FALSE;
    tree->visited[tree->count++]=widget;
    uintptr_t identity[]={n.widget,n.vtable,n.parent,n.context,n.children};
    tte_capture_hash(&tree->stamp,identity,sizeof(identity));
    tte_capture_hash(&tree->stamp,&n.capacity,sizeof(n.capacity));
    tte_capture_hash(&tree->stamp,&n.count,sizeof(n.count));
    tte_capture_hash(&tree->stamp,&n.flags,sizeof(n.flags));
    for(unsigned i=0;i<n.count;++i) {
        uintptr_t child=0,repeat=0;
        if(!read_exact(n.children+(uintptr_t)i*8u,&child,8) ||
           !ttn_walk(s,child,widget,depth+1u,tree) ||
           !read_exact(n.children+(uintptr_t)i*8u,&repeat,8) || repeat!=child)return FALSE;
    }
    return tte_node_structure(widget,parent,s->context,depth,&again) &&
        n.vtable==again.vtable && n.children==again.children &&
        n.capacity==again.capacity && n.count==again.count && n.flags==again.flags;
}
static BOOL ttn_anchor(const TteSource *s,uintptr_t prefab,uint64_t *stamp) {
    uintptr_t roots[2]={0},at=prefab,seen[TTE_DEPTH_LIMIT+1u]={0};
    if(!read_exact(s->context+0xD8,&roots[0],8) ||
       !read_exact(s->context+0xE0,&roots[1],8))return FALSE;
    tte_capture_hash(stamp,roots,sizeof(roots));
    for(unsigned depth=0;depth<=TTE_DEPTH_LIMIT;++depth) {
        for(unsigned j=0;j<depth;++j)if(seen[j]==at)return FALSE;
        seen[depth]=at;
        if(at==roots[0] || at==roots[1])return TRUE;
        uintptr_t parent=0,grandparent=0;TteNode n={0};unsigned matches=0;
        if(!read_exact(at+0xF0,&parent,8) || !tte_pointer(parent) ||
           !read_exact(parent+0xF0,&grandparent,8) ||
           /* The surrounding game layer is not the tooltip subtree. Lobby
            * layers have 293 children in the measured session; their bounded
            * membership proof needs 512, while every owned node stays256. */
           !tte_node_structure_bounded(parent,grandparent,s->context,0,TTN_ANCHOR_CHILD_LIMIT,&n) || (n.flags&8u))return FALSE;
        uintptr_t identity[]={parent,n.vtable,n.parent,n.children};
        tte_capture_hash(stamp,identity,sizeof(identity));
        tte_capture_hash(stamp,&n.capacity,sizeof(n.capacity));
        tte_capture_hash(stamp,&n.count,sizeof(n.count));
        tte_capture_hash(stamp,&n.flags,sizeof(n.flags));
        for(unsigned i=0;i<n.count;++i) {uintptr_t child=0;
            if(!read_exact(n.children+(uintptr_t)i*8u,&child,8))return FALSE;
            if(child==at)++matches;
        }
        if(matches!=1u)return FALSE;at=parent;
    }
    return FALSE;
}
static BOOL ttn_once(const TteSource *s,uintptr_t prefab,uintptr_t cache_key,TtnTree *tree) {
    uintptr_t parent=0,definition=0;unsigned char update=8;
    ZeroMemory(tree,sizeof(*tree));tree->stamp=1469598103934665603ULL;
    if(!s || !tte_pointer(prefab) || !tte_pointer(cache_key) ||
       !read_exact(s->context+0x168,&update,1) || (update&8u) ||
       !tte_native_tooltips_idle(s->context) || !tte_cache_owned(s,prefab))return FALSE;
    if(s->actual_text) {
        if(s->owned_cache!=cache_key)return FALSE;
    } else if(!read_exact(s->source+0x1D8,&definition,8) || definition!=cache_key)return FALSE;
    if(!ttn_anchor(s,prefab,&tree->stamp) || !read_exact(prefab+0xF0,&parent,8) ||
       !ttn_walk(s,prefab,parent,0,tree) || !tte_cache_owned(s,prefab) ||
       !read_exact(s->context+0x168,&update,1) || (update&8u) ||
       !tte_native_tooltips_idle(s->context))return FALSE;
    if(!s->actual_text && (!read_exact(s->source+0x1D8,&definition,8) || definition!=cache_key))return FALSE;
    return TRUE;
}
/* Scratch is resident caller storage. Never put two trees on the HWND stack. */
static BOOL ttn_owned_tree(const TteSource *s,uintptr_t prefab,uintptr_t cache_key,TtnTree scratch[2]) {
    return scratch && ttn_once(s,prefab,cache_key,&scratch[0]) &&
        ttn_once(s,prefab,cache_key,&scratch[1]) &&
        scratch[0].count==scratch[1].count && scratch[0].stamp==scratch[1].stamp &&
        !memcmp(scratch[0].visited,scratch[1].visited,scratch[0].count*sizeof(uintptr_t));
}
#endif

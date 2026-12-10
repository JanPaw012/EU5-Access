#ifndef EU5ACCESS_TOOLTIP_MAP_LAYER
#define EU5ACCESS_TOOLTIP_MAP_LAYER
/* Only the tooltip source adapter uses this comparison. Native 1F4AAA0
 * creates an attached, initially hidden widget before publishing its wrapper
 * in our resident cache. That append is not a change of the lobby source.
 * Every ordinary sibling, order, model, modal, path and root remains pinned.
 * A cache association proves ownership, never visibility or permission to
 * dispatch/Show; the source surface and natural provider still owe those. */
static BOOL ttm_layer_prefab_owned_at(uintptr_t prefab,uintptr_t layer,uintptr_t context,uintptr_t pools) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),parent=0,ctx=0,vt=0;
    TteMetadata manager={0};unsigned matches=0;
    if(!tte_pointer(pools) || pools>UINTPTR_MAX-sizeof(tte_cache_pool) ||
       !tte_pointer(prefab) || prefab>UINTPTR_MAX-0xF8u ||
       !read_exact(prefab,&vt,8) || !vt ||
       !read_exact(prefab+0xF0,&parent,8) || parent!=layer ||
       !read_exact(prefab+0xE0,&ctx,8) || ctx!=context ||
       !tte_manager_sample(context,&manager) || !manager.manager ||
       manager.manager_vtable!=base+TTE_VT_EU5_MANAGER ||
       !tte_candidate_excluded(context,prefab))return FALSE;
    for(unsigned depth=1;depth<TTE_LAYER_LIMIT;++depth) {
        TteCachePool *pool=(TteCachePool *)(pools+(uintptr_t)depth*sizeof(TteCachePool));uintptr_t pool_context=0,pool_manager=0;
        TteVector vector={0};uint64_t serial=0;
        if(!read_exact((uintptr_t)&pool->context,&pool_context,8))return FALSE;
        if(pool_context!=context)continue;
        if(!read_exact((uintptr_t)&pool->manager,&pool_manager,8) || pool_manager!=manager.manager ||
           !read_exact((uintptr_t)&pool->serial,&serial,8) || !serial ||
           !read_exact((uintptr_t)&pool->vector,&vector,sizeof(vector)) ||
           vector.array!=(uintptr_t)pool->row || vector.capacity!=TTE_CACHE_LIMIT ||
           vector.count>TTE_CACHE_LIMIT || vector.allocator!=base+TTE_RVA_ALLOCATOR)return FALSE;
        for(unsigned i=0;i<vector.count;++i) {
            uintptr_t row[2]={0},wrapper_vt=0,widget=0,text_vt=0,text_context=0;
            if(!read_exact(vector.array+(uintptr_t)i*16u,row,sizeof(row)) ||
               !tte_pointer(row[1]) || row[1]>UINTPTR_MAX-0x30u ||
               !read_exact(row[1],&wrapper_vt,8) || wrapper_vt!=base+TTE_VT_TYPED_WRAPPER ||
               !read_exact(row[1]+0x28,&widget,8))return FALSE;
            if(widget!=prefab)continue;
            if(++matches!=1u || !tte_pointer(row[0]) || row[0]>UINTPTR_MAX-0xE8u ||
               !read_exact(row[0],&text_vt,8) || text_vt!=base+TEXT_VTABLE_RVA ||
               !read_exact(row[0]+0xE0,&text_context,8) || text_context!=context)return FALSE;
        }
    }
    return matches==1u;
}
static BOOL ttm_map_document_compatible_at(const MapDocument *saved,const MapDocument *current,uintptr_t pools) {
    if(!saved || !current || !saved->loaded || !current->loaded ||
       saved->count!=MP_ITEM_COUNT || current->count!=MP_ITEM_COUNT)return FALSE;
    if(!memcmp(saved,current,sizeof(*saved)))return TRUE;
    const NgLobbyChildren *before=&saved->layout.proof.layer_children;
    const NgLobbyChildren *after=&current->layout.proof.layer_children;
    if(before->count>=after->count || after->count>NG_LOBBY_CHILD_LIMIT ||
       memcmp(before->child,after->child,(SIZE_T)before->count*8u))return FALSE;
    MapDocument normalized=*current;
    normalized.layout.proof.layer_children=*before;
    BOOL same=!memcmp(saved,&normalized,sizeof(normalized));
    SecureZeroMemory(&normalized,sizeof(normalized));if(!same)return FALSE;
    for(unsigned i=before->count;i<after->count;++i) {
        for(unsigned j=0;j<i;++j)if(after->child[j]==after->child[i])return FALSE;
        if(!ttm_layer_prefab_owned_at(after->child[i],current->layout.proof.layer,
                                     current->layout.proof.context,pools))return FALSE;
    }
    return TRUE;
}
static BOOL ttm_map_document_compatible(const MapDocument *saved,const MapDocument *current) {
    return ttm_map_document_compatible_at(saved,current,(uintptr_t)tte_cache_pool);
}
#endif

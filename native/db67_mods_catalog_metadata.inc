/* Catalog identity/counts only. No names, descriptions, editor strings,
 * account, SDK or save files. Local record stride is deliberately unclaimed. */
typedef struct S67ModsCatalogMetadata {
    AmBindingVector local_header,playsets,selected_mods,selected_dlcs;
    uintptr_t selected,applied;
    uint32_t selected_id,applied_id;unsigned char field151,field152;
    BOOL selected_found,applied_found;
} S67ModsCatalogMetadata;
static BOOL s67dm_playset_id(uintptr_t at,uint32_t *id){
    uintptr_t vt=0;return s67r_pointer(at) && read_exact(at,&vt,8) && vt==(uintptr_t)GetModuleHandleW(NULL)+0xCF098B0u && read_exact(at+0x78,id,4);
}
static BOOL s67dm_catalog(const S67ModsMetadata *m,const S67ModsBinding *binding,S67ModsCatalogMetadata *out){
    ZeroMemory(out,sizeof(*out));RdsScope *scope=rds_begin();if(!scope)return FALSE;BOOL okay=FALSE;
    S67ModsBinding fresh={0};S67ModsCatalogMetadata value={0};uintptr_t fallback=0;uint32_t id=0;
    if(!s67dm_binding_inner(m,binding->button,&fresh) || fresh.frontend!=binding->frontend || fresh.mods!=binding->mods ||
       fresh.window!=binding->window || fresh.source_widget!=binding->source_widget || fresh.source_record!=binding->source_record ||
       !am_binding_vector(fresh.mods+0x78,4096,1,-1,&value.local_header) || !am_binding_vector(fresh.mods+0xC8,256,8,-1,&value.playsets) ||
       !read_exact(fresh.mods+0x104,&value.selected_id,4) || !read_exact(fresh.mods+0xF8,&fallback,8) ||
       !s67dm_playset_id(fallback,&id) || !read_exact(fresh.mods+0x108,&value.applied,8) ||
       !read_exact(fresh.mods+0x151,&value.field151,1) || !read_exact(fresh.mods+0x152,&value.field152,1))goto done;
    if(id==value.selected_id){value.selected=fallback;value.selected_found=TRUE;}
    uintptr_t pointers[256];uint32_t ids[256];
    for(int32_t i=0;i<value.playsets.count;++i){
        if(!read_exact(value.playsets.array+(uintptr_t)i*8,&pointers[i],8) || !s67dm_playset_id(pointers[i],&ids[i]))goto done;
        for(int32_t j=0;j<i;++j)if(ids[i]==ids[j] || pointers[i]==pointers[j])goto done;
        if(ids[i]==value.selected_id){if(value.selected_found && value.selected!=pointers[i])goto done;value.selected=pointers[i];value.selected_found=TRUE;}
    }
    if(value.applied){if(!s67dm_playset_id(value.applied,&value.applied_id))goto done;value.applied_found=TRUE;}
    /* 9452080 proves the selected-mod pointer vector+38. 5682970 walks
     * the playset's DLC pointer vector+50. No item values or order inferred. */
    if(value.selected_found && (!am_binding_vector(value.selected+0x38,4096,8,-1,&value.selected_mods) ||
        !am_binding_vector(value.selected+0x50,4096,8,-1,&value.selected_dlcs)))goto done;
    okay=TRUE;
 done:if(!rds_finish(scope,okay)){SecureZeroMemory(out,sizeof(*out));return FALSE;}*out=value;return TRUE;
}

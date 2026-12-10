/* Measured FrontEndLoadView.OnBack only. No load/delete action is inferred
 * from a caption, class name or SaveGameItem.Select. Typed resolution follows
 * the engine's supported tag0/tag1 physical chain without invoking getters. */
typedef struct LoadGameBackBinding {
    uintptr_t button,target,manager,single,confirm,before,pending,single_owner;
    uintptr_t callback,function,owner,expression,record,side,global;
    AmBindingVector actions,callbacks,contexts,nested,args,literals,dependencies,other[6];
    uint32_t type,dependency,descriptor,enabled,codes[3];
    int32_t passed,kind,index;
    unsigned depth,resolved;
    unsigned char flag,tag;
    StBindingNode node[ST_BINDING_DEPTH];
} LoadGameBackBinding;
static BOOL ld_back_binding_sample(const LoadGameLayout *layout,const LoadGameModel *model,LoadGameBackBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),widget,child=0,wrapper,owner;
    uint32_t registered;
    const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    if(!layout || !model || !out || !layout->view || !layout->back || !model->address || !model->type ||
       !read_exact(base+0x8417904u,&registered,4) || !registered || model->type!=registered ||
       !ach_vt(model->address,0x6328FF8u) || !ach_vt(model->address+0x10,0x6329CD0u) ||
       !read_exact(model->address+0x28,&owner,8) || owner!=layout->view) return FALSE;
    ZeroMemory(out,sizeof(*out));out->button=layout->back;out->target=model->address;out->type=model->type;
    if(!ach_vt(out->button,BUTTON_VTABLE_RVA) || !read_exact(out->button+0xA00,&out->manager,8) || !out->manager ||
       !read_exact(out->manager+0x88,&out->single,8) || !ach_vt(out->single,0x631D9B8u) ||
       !read_exact(out->single+0x10,&out->single_owner,8) || out->single_owner!=out->button ||
       !read_exact(out->single+0x18,&out->descriptor,4) || out->descriptor ||
       !read_exact(out->manager+0x10,&out->confirm,8) || out->confirm ||
       !read_exact(out->manager+0x130,&out->before,8) || out->before ||
       !read_exact(out->manager+0x170,&out->pending,8) || out->pending ||
       !am_binding_vector(out->button+0xA08,1,0x270,1,&out->actions)) return FALSE;
    for(unsigned i=0;i<6;++i) if(!am_binding_vector(out->button+groups[i],0,72,0,&out->other[i])) return FALSE;
    out->record=out->actions.array;
    if(!read_exact(out->record+0x268,&out->tag,1) || out->tag ||
       !read_exact(out->record+0xD0,&out->enabled,4) || !(out->enabled&1u) ||
       !read_exact(out->record+0xB4,out->codes,12) || out->codes[0] || out->codes[1] || out->codes[2] ||
       !read_exact(out->record+0xC0,&out->side,8) || out->side ||
       !read_exact(out->record+0xC8,&out->global,8) || out->global ||
       !am_binding_vector(out->record,1,72,1,&out->callbacks) ||
       !am_binding_vector(out->record+0x20,0,8,0,&out->contexts) ||
       !read_exact(out->callbacks.array+0x40,&out->callback,8) || !ach_vt(out->callback,0x630B4B0u) ||
       !read_exact(base+0x630B4B0u+0x10,&out->function,8) || out->function!=base+0xE75C20u ||
       !read_exact(out->callback+8,&out->owner,8) || out->owner!=out->button ||
       !read_exact(out->callback+0x10,&out->expression,8) || !out->expression) return FALSE;
    uintptr_t e=out->expression;
    if(!am_binding_vector(e,0,96,0,&out->nested) || !am_binding_vector(e+0x18,0,32,0,&out->args) ||
       !am_binding_vector(e+0xA0,0,48,0,&out->literals) || !am_binding_vector(e+0xB8,1,8,1,&out->dependencies) ||
       !read_exact(e+0x34,&out->passed,4) || out->passed || !read_exact(e+0x38,&out->kind,4) || out->kind!=3 ||
       !read_exact(e+0x40,&wrapper,8) || wrapper!=base+0xF09020u ||
       !read_exact(e+0x58,&out->dependency,4) || out->dependency!=out->type ||
       !read_exact(e+0x5C,&out->flag,1) || out->flag || !read_exact(e+0x64,&out->index,4) || out->index ||
       !read_exact(out->dependencies.array,&out->dependency,4) || out->dependency!=out->type) return FALSE;
    widget=out->button;
    while(out->depth<ST_BINDING_DEPTH) {
        for(unsigned i=0;i<out->depth;++i) if(out->node[i].widget==widget) return FALSE;
        StBindingNode *node=&out->node[out->depth++];
        if(!st_binding_node(widget,child,out->type,node) || node->context!=layout->context ||
           (node->flags&(8u|2u|16u)) || (node->redirect && node->redirect!=node->parent)) return FALSE;
        if(!out->resolved && node->supplied) {
            if(node->value!=out->target) return FALSE;
            out->resolved=out->depth;
        }
        if(widget==layout->view) return out->resolved && node->vtable==base+UBER_WIDGET_VTABLE_RVA &&
            node->record && node->supplied==1 && node->value==model->address;
        if(!node->parent || (!child && !node->record)) return FALSE;
        child=widget;widget=node->parent;
    }
    return FALSE;
}
static BOOL ld_back_binding(const LoadGameLayout *layout,const LoadGameModel *model) {
    LoadGameBackBinding before,after;
    return ld_back_binding_sample(layout,model,&before) && ld_back_binding_sample(layout,model,&after) &&
        !memcmp(&before,&after,sizeof(before));
}

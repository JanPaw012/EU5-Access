#ifndef EU5ACCESS_SOCIAL_PROFILE_BINDING
#define EU5ACCESS_SOCIAL_PROFILE_BINDING
/* Exact-build compiled Create/Hide expression. The measured buttons hold an
 * unresolved tag0 record. 3142B40 follows data+F8, otherwise widget+F0, and
 * stops at the nearest supplied (+3C) typed record. Never skip an obstructing
 * null/dynamic record to obtain the desired model farther up the tree.
 * This conservative subset accepts only the verified physical parent chain,
 * no dynamic getter, no additional primary-event action and no action manager.
 * This helper reads metadata only and never evaluates a game expression. */
enum { SP_BINDING_DEPTH=24,SP_BINDING_RECORDS=32 };
typedef struct SpBindingNode {
    uintptr_t widget,vtable,context,parent,data,redirect,record,value,getter;
    AmBindingVector children,records;
    uint32_t flags,types[SP_BINDING_RECORDS];
    int32_t child_index;
    unsigned char tag,supplied,initialized;
} SpBindingNode;
typedef struct SpButtonBinding {
    uintptr_t button,callback,owner,expression,wrapper,manager,function,model_owner,model_api,backend_api;
    AmBindingVector actions,nested,args,literals,dependencies,other[5];
    int32_t iterator[2],kind,passed,index;
    uint32_t required_type,dependency_type,creating,phase;
    int32_t error_code;
    unsigned char flag,requested;
    unsigned depth;
    SpBindingNode node[SP_BINDING_DEPTH];
} SpButtonBinding;
static BOOL sp_binding_node(uintptr_t widget,uintptr_t child,uint32_t type,SpBindingNode *out) {
    if(!widget || widget>UINTPTR_MAX-0x108u || !out) return FALSE;
    ZeroMemory(out,sizeof(*out)); out->widget=widget; out->child_index=-1;
    if(!read_exact(widget,&out->vtable,8) || !read_exact(widget+0xE0,&out->context,8) ||
       !read_exact(widget+0xD8,&out->flags,4) || !read_exact(widget+0xF0,&out->parent,8) ||
       !read_exact(widget+0xE8,&out->data,8)) return FALSE;
    out->flags&=0xFFFFFu;
    if(child) {
        if(!am_binding_vector(widget+0xF8,256,8,-1,&out->children)) return FALSE;
        for(int32_t i=0;i<out->children.count;++i) {
            uintptr_t at;
            if(!read_exact(out->children.array+(uintptr_t)i*8,&at,8)) return FALSE;
            if(at==child) { if(out->child_index>=0) return FALSE; out->child_index=i; }
        }
        if(out->child_index<0) return FALSE;
    }
    if(!out->data) return TRUE;
    if(out->data>UINTPTR_MAX-0x102u || !read_exact(out->data+0xF8,&out->redirect,8) ||
       !read_exact(out->data+0x101,&out->initialized,1) || out->initialized!=1 ||
       !am_binding_vector(out->data+0x90,SP_BINDING_RECORDS,64,-1,&out->records)) return FALSE;
    for(int32_t i=0;i<out->records.count;++i) {
        uintptr_t record=out->records.array+(uintptr_t)i*64;
        if(!read_exact(record+0x38,&out->types[i],4)) return FALSE;
        if(out->types[i]!=type) continue;
        if(out->record || !read_exact(record,&out->value,8) || !read_exact(record+0x28,&out->getter,8) ||
           !read_exact(record+0x30,&out->tag,1) || !read_exact(record+0x3C,&out->supplied,1)) return FALSE;
        out->record=record;
        /* Even an unresolved dynamic record would have been evaluated during
         * initial conversion (3140190). Do not allow that side effect. */
        if(out->tag>1 || out->getter || out->supplied>1) return FALSE;
    }
    return TRUE;
}
static BOOL sp_button_binding_sample(const SocialProfileLayout *layout,const SocialProfileModel *model,
                                     unsigned slot,SpButtonBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),widget,child=0;
    const unsigned groups[5]={0x470,0x2D0,0x510,0x2F0,0x3D0};
    if(!layout || !model || !out || slot>1 || !layout->window || !layout->context ||
       model->window!=layout->window || !model->address || model->type!=1464 ||
       !model->backend || model->backend>UINTPTR_MAX-0xF2Cu || !model->api || model->api>UINTPTR_MAX-0x40u ||
       model->address>UINTPTR_MAX-0x80u || !model->record || !model->records) return FALSE;
    ZeroMemory(out,sizeof(*out)); out->button=layout->button[slot];
    if(!out->button || out->button>UINTPTR_MAX-0xA08u || !ach_vt(out->button,BUTTON_VTABLE_RVA) ||
       !read_exact(out->button+0xA00,&out->manager,8) || out->manager ||
       !am_binding_vector(out->button+0x310,1,72,1,&out->actions) ||
       !read_exact(out->button+0x328,out->iterator,8) || out->iterator[0] ||
       out->iterator[1]<0 || out->iterator[1]>out->actions.capacity ||
       !read_exact(out->actions.array+64,&out->callback,8) || !out->callback ||
       out->callback>UINTPTR_MAX-0x18u || !ach_vt(out->callback,0x657D1B0u) ||
       !read_exact(base+0x657D1B0u+0x10,&out->function,8) || out->function!=base+0x329F550u ||
       !read_exact(out->callback+8,&out->owner,8) || out->owner!=out->button ||
       !read_exact(out->callback+0x10,&out->expression,8) || !out->expression ||
       out->expression>UINTPTR_MAX-0xC8u) return FALSE;
    for(unsigned i=0;i<5;++i) if(!am_binding_vector(out->button+groups[i],0,72,0,&out->other[i])) return FALSE;
    uintptr_t e=out->expression;
    if(!am_binding_vector(e,0,96,0,&out->nested) || !am_binding_vector(e+0x18,0,32,0,&out->args) ||
       !am_binding_vector(e+0xA0,0,48,0,&out->literals) || !am_binding_vector(e+0xB8,1,8,1,&out->dependencies) ||
       !read_exact(e+0x34,&out->passed,4) || out->passed ||
       !read_exact(e+0x38,&out->kind,4) || out->kind!=3 ||
       !read_exact(e+0x40,&out->wrapper,8) || out->wrapper!=base+(slot?0xE32F00u:0x2BA2BE0u) ||
       !read_exact(e+0x58,&out->required_type,4) || out->required_type!=model->type ||
       !read_exact(e+0x5C,&out->flag,1) || out->flag || !read_exact(e+0x64,&out->index,4) || out->index ||
       !read_exact(out->dependencies.array,&out->dependency_type,4) || out->dependency_type!=model->type ||
       !ach_vt(model->address,0x650DEE8u) || !ach_vt(model->address+0x10,0x650D5C0u) ||
       !read_exact(model->address+0x28,&out->model_owner,8) || out->model_owner!=layout->window ||
       /* 2B96E70 passes *(backend+F10) into2BA2770, which stores model+70.
        * This is a separately allocated ProfileApi, not an embedded object. */
       !read_exact(model->backend+0xF10,&out->backend_api,8) || out->backend_api!=model->api ||
       !read_exact(model->address+0x70,&out->model_api,8) || out->model_api!=model->api ||
       !read_exact(model->api+0x38,&out->creating,4) || out->creating!=model->creating ||
       !read_exact(model->api+0x3C,&out->error_code,4) || out->error_code!=model->error_code ||
       !read_exact(model->address+0x78,&out->requested,1) || out->requested!=model->requested ||
       !read_exact(model->backend+0xF28,&out->phase,4) || out->phase!=4 || out->phase!=model->phase) return FALSE;
    widget=out->button;
    while(out->depth<SP_BINDING_DEPTH) {
        for(unsigned i=0;i<out->depth;++i) if(out->node[i].widget==widget) return FALSE;
        SpBindingNode *node=&out->node[out->depth++];
        if(!sp_binding_node(widget,child,model->type,node) || node->context!=layout->context || (node->flags&0x18u)) return FALSE;
        if(widget==layout->window) {
            return node->vtable==base+WINDOW_VTABLE_RVA && node->records.array==model->records &&
                node->record==model->record && node->supplied==1 && node->tag==1 && node->value==model->address;
        }
        /* The nearest supplied record is authoritative, including explicit
         * null. Only the window supplies the validated profile model. */
        if(node->supplied || (node->record && (node->tag || node->value)) ||
           (!child && !node->record) || !node->parent ||
           (node->redirect && node->redirect!=node->parent)) return FALSE;
        child=widget; widget=node->redirect?node->redirect:node->parent;
    }
    return FALSE;
}
static BOOL sp_button_binding(const SocialProfileLayout *layout,const SocialProfileModel *model,unsigned slot) {
    SpButtonBinding before,after;
    return sp_button_binding_sample(layout,model,slot,&before) &&
        sp_button_binding_sample(layout,model,slot,&after) && !memcmp(&before,&after,sizeof(before));
}
#endif

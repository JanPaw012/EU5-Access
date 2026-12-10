#ifndef EU5ACCESS_SETTINGS_INPUT_BINDING
#define EU5ACCESS_SETTINGS_INPUT_BINDING
/* Prove compiled callbacks without evaluating expressions. Content identity
 * is separate from native enabled/focus/occlusion checks on the HWND thread. */
typedef struct StInputCallback {
    uintptr_t button,callback,expression,wrapper,owner,function;
    AmBindingVector callbacks,nested,args,literals,dependencies,other[6],actions;
    uint32_t type,dep[3];int32_t iterator[2],passed,kind,index;unsigned char flag;
} StInputCallback;
typedef struct StInputBinding {
    StInputCallback callback;StBindingNode node[32];unsigned depth,resolved;
    uintptr_t boundary,target;StInputStamp stamp;
} StInputBinding;
typedef struct StInputArgument {
    uintptr_t address,wrapper,descriptor,representation;
    AmBindingVector args; uint32_t type,argument_index;
    int32_t kind,passed,dependency_index,value;
    unsigned char flag;
} StInputArgument;
typedef struct StInputDependency {
    uintptr_t record,value,getter,descriptor,representation;
    uint32_t type; unsigned char tag,supplied;
} StInputDependency;
typedef struct StInputSlotBinding {
    StInputBinding binding; StInputArgument argument[3];
    StInputDependency dependency[32][2];
    unsigned resolved[2];
} StInputSlotBinding;
static BOOL st_input_callback(uintptr_t button,unsigned wrapper,unsigned nested,unsigned literals,
                              unsigned dependencies,StInputCallback *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),manager,actual;
    const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!button || !dependencies || dependencies>3 || !ach_vt(button,BUTTON_VTABLE_RVA) ||
       !read_exact(button+0xA00,&manager,8) || manager ||
       !am_binding_vector(button+0xA08,0,0x270,0,&out->actions)) return FALSE;
    out->button=button;out->wrapper=base+wrapper;
    for(unsigned i=0;i<6;++i) {
        unsigned n=i==5?1u:0u;
        if(!am_binding_vector(button+groups[i],n,72,(int)n,&out->other[i])) return FALSE;
    }
    if(!read_exact(button+0x328,out->iterator,8) || out->iterator[0] || out->iterator[1]<0 ||
       out->iterator[1]>out->other[5].capacity ||
       !read_exact(out->other[5].array+0x40,&out->callback,8) || !out->callback ||
       !ach_vt(out->callback,0x657D1B0u) ||
       !read_exact(base+0x657D1B0u+0x10,&out->function,8) || out->function!=base+0x329F550u ||
       !read_exact(out->callback+8,&out->owner,8) || out->owner!=button ||
       !read_exact(out->callback+0x10,&out->expression,8) || !out->expression) return FALSE;
    uintptr_t e=out->expression;
    if(!am_binding_vector(e,nested,96,(int)nested,&out->nested) ||
       !am_binding_vector(e+0x18,0,32,0,&out->args) ||
       !am_binding_vector(e+0xA0,literals,48,(int)literals,&out->literals) ||
       !am_binding_vector(e+0xB8,dependencies,8,(int)dependencies,&out->dependencies) ||
       !read_exact(e+0x34,&out->passed,4) || out->passed ||
       !read_exact(e+0x38,&out->kind,4) || out->kind!=3 ||
       !read_exact(e+0x40,&actual,8) || actual!=out->wrapper ||
       !read_exact(e+0x58,&out->type,4) || out->type!=1491 ||
       !read_exact(e+0x5C,&out->flag,1) || out->flag ||
       !read_exact(e+0x64,&out->index,4) || out->index!=(int32_t)dependencies-1) return FALSE;
    for(unsigned i=0;i<dependencies;++i) if(!read_exact(out->dependencies.array+8u*i,&out->dep[i],4)) return FALSE;
    return out->dep[dependencies-1]==1491;
}
static BOOL st_input_simple_sample(const SettingsDocument *doc,uintptr_t boundary,uintptr_t button,
                                   unsigned wrapper,StInputBinding *out) {
    SettingsModel current={0};uintptr_t child=0,widget=button;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!doc || !st_model_current(doc,&current) || !boundary ||
       !st_input_callback(button,wrapper,0,0,1,&out->callback)) return FALSE;
    out->target=current.address;out->boundary=boundary;
    while(out->depth<32) {
        for(unsigned i=0;i<out->depth;++i) if(out->node[i].widget==widget) return FALSE;
        StBindingNode *node=&out->node[out->depth++];
        if(!st_binding_node(widget,child,1491,node) || node->context!=doc->layout.context ||
           (node->flags&0x18u) || (node->redirect && node->redirect!=node->parent)) return FALSE;
        if(node->supplied && !out->resolved) {
            if(node->value!=current.address) return FALSE;
            out->resolved=out->depth;
        }
        if(widget==boundary) {
            uintptr_t model;
            return out->resolved && st_record(boundary,1491,1,&model) && model==current.address &&
                (boundary==doc->layout.window || ach_vt(boundary,0x6565C10u));
        }
        if(!node->parent || (!child && !node->record)) return FALSE;
        child=widget;widget=node->parent;
    }
    return FALSE;
}
static BOOL st_input_popup_binding(const SettingsDocument *doc,const StInputPopup *popup,unsigned index) {
    StInputBinding a,b;uintptr_t window;
    const unsigned wrappers[3]={0x2BA5B60u,0x2BA5BA0u,0x2BA5B20u};
    if(!doc || !popup || !popup->loaded || popup->model!=doc->model.address || index>=3 ||
       !read_exact(doc->model.address+0xB8,&window,8) || window!=popup->window) return FALSE;
    return st_input_simple_sample(doc,popup->window,popup->button[index],wrappers[index],&a) &&
        st_input_simple_sample(doc,popup->window,popup->button[index],wrappers[index],&b) && !memcmp(&a,&b,sizeof(a));
}
static BOOL st_input_toolbar_binding(const SettingsDocument *doc,const SettingsItem *item) {
    StInputBinding a,b;unsigned wrapper;
    if(!doc || !item) return FALSE;
    if(item->kind==ST_INPUT_SAVE) wrapper=0x2BA5BE0u;
    else if(item->kind==ST_INPUT_LOAD) wrapper=0x2BA5C20u;
    else if(item->kind==ST_INPUT_DEFAULT) wrapper=0x2BA5C60u;
    else return FALSE;
    return st_input_simple_sample(doc,doc->layout.window,item->control,wrapper,&a) &&
        st_input_simple_sample(doc,doc->layout.window,item->control,wrapper,&b) && !memcmp(&a,&b,sizeof(a));
}
/* Literal+28 and nested+48 are argument-table indices in 351D7B0.
 * Only the active int32 branch is read; adjacent bytes contain stale strings. */
static BOOL st_input_literal_index(uintptr_t literal,unsigned slot,StInputArgument *out) {
    uintptr_t descriptor,pointer=0,repeat;uint32_t index,again;int32_t value,second;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!literal || literal>UINTPTR_MAX-48u || slot>1 ||
       !read_exact(literal,&descriptor,8) ||
       (descriptor&~(uintptr_t)1)!=(uintptr_t)GetModuleHandleW(NULL)+0x75C4750u) return FALSE;
    uintptr_t representation=literal+8;
    if(descriptor&1u) {
        if(!read_exact(literal+8,&pointer,8) || !pointer) return FALSE;
        representation=pointer;
    }
    if(!read_exact(representation,&value,4) || value!=(int32_t)slot ||
       !read_exact(literal+0x28,&index,4) || index!=2 ||
       !read_exact(literal,&repeat,8) || repeat!=descriptor ||
       ((descriptor&1u) && (!read_exact(literal+8,&repeat,8) || repeat!=pointer)) ||
       !read_exact(representation,&second,4) || second!=value ||
       !read_exact(literal+0x28,&again,4) || again!=index) return FALSE;
    out->address=literal;out->descriptor=descriptor;out->representation=representation;
    out->argument_index=index;out->value=value;return TRUE;
}
static BOOL st_input_self_argument(uintptr_t argument,unsigned index,StInputArgument *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);StInputArgument a={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));a.address=argument;
    if(index>1 || !argument || argument>UINTPTR_MAX-96u || !am_binding_vector(argument,0,32,0,&a.args) ||
       !read_exact(argument+0x1C,&a.passed,4) || a.passed ||
       !read_exact(argument+0x20,&a.kind,4) || a.kind!=2 ||
       !read_exact(argument+0x28,&a.wrapper,8) ||
       a.wrapper!=base+(index?0x2BC3DC0u:0x2BC3AB0u) ||
       !read_exact(argument+0x40,&a.type,4) || a.type!=(index?1494u:1493u) ||
       !read_exact(argument+0x44,&a.flag,1) || a.flag!=1 ||
       !read_exact(argument+0x48,&a.argument_index,4) || a.argument_index!=index ||
       !read_exact(argument+0x4C,&a.dependency_index,4) || a.dependency_index!=(int32_t)index) return FALSE;
    *out=a;return TRUE;
}
/* The first final record is authoritative. Resolve supplied1493's proven
 * getter representation without evaluating it; supplied1494 is plain tag0. */
static BOOL st_input_dependency(const StBindingNode *node,uint32_t type,StInputDependency *out) {
    StInputDependency a={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!node || (type!=1493 && type!=1494) || node->records.count<0 ||
       node->records.count>ST_BINDING_RECORDS || (node->records.count && !node->records.array)) return FALSE;
    a.type=type;
    for(int32_t i=0;i<node->records.count;++i) {
        if(node->types[i]!=type) continue;
        uintptr_t record=node->records.array+(uintptr_t)i*64;
        if(a.record || !read_exact(record,&a.value,8) ||
           !read_exact(record+0x30,&a.tag,1) || !read_exact(record+0x3C,&a.supplied,1) ||
           a.supplied>1) return FALSE;
        a.record=record;
        if(!a.supplied) {
            if(a.tag || a.value) return FALSE;
        } else if(type==1494) {
            if(a.tag || !a.value) return FALSE;
        } else {
            if(a.tag!=3 || !read_exact(record+0x28,&a.getter,8) ||
               a.getter!=(uintptr_t)GetModuleHandleW(NULL)+0x2BA7010u ||
               !read_exact(record,&a.descriptor,8) ||
               !read_exact(record+8,&a.representation,8) || !st_input_variant(record,&a.value)) return FALSE;
        }
    }
    *out=a;return TRUE;
}
static BOOL st_input_slot_sample(const SettingsDocument *doc,const SettingsItem *item,StInputSlotBinding *out) {
    SettingsItem fresh;SettingsModel current={0};uintptr_t child=0,widget;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!st_input_item_current(doc,item,&fresh) || !st_model_current(doc,&current) ||
       !st_input_callback(item->control,0x2BA5A20u,2,1,3,&out->binding.callback) ||
       out->binding.callback.dep[0]!=1493 || out->binding.callback.dep[1]!=1494 ||
       !st_input_literal_index(out->binding.callback.literals.array,item->input_slot,&out->argument[2])) return FALSE;
    for(unsigned i=0;i<2;++i)
        if(!st_input_self_argument(out->binding.callback.nested.array+96u*i,i,&out->argument[i])) return FALSE;
    out->binding.target=current.address;out->binding.boundary=doc->layout.window;widget=item->control;
    while(out->binding.depth<32) {
        for(unsigned i=0;i<out->binding.depth;++i) if(out->binding.node[i].widget==widget) return FALSE;
        unsigned at=out->binding.depth++;
        StBindingNode *node=&out->binding.node[at];
        if(!st_binding_node(widget,child,1491,node) || node->context!=doc->layout.context ||
           (node->flags&0x18u) || (node->redirect && node->redirect!=node->parent)) return FALSE;
        if(node->supplied && !out->binding.resolved) {
            if(node->value!=current.address) return FALSE;
            out->binding.resolved=out->binding.depth;
        }
        for(unsigned i=0;i<2;++i) if(!out->resolved[i]) {
            StInputDependency *dep=&out->dependency[at][i];
            if(!st_input_dependency(node,1493u+i,dep)) return FALSE;
            if(dep->supplied) {
                if(dep->value!=(i?item->input_action:item->setting)) return FALSE;
                out->resolved[i]=out->binding.depth;
            }
        }
        if(widget==doc->layout.window) {
            uintptr_t model;
            return out->binding.resolved && out->resolved[0] && out->resolved[1] &&
                st_record(widget,1491,1,&model) && model==current.address;
        }
        if(!node->parent || (!child && !node->record)) return FALSE;
        child=widget;widget=node->parent;
    }
    return FALSE;
}
static BOOL st_input_slot_binding(const SettingsDocument *doc,const SettingsItem *item) {
    StInputSlotBinding a,b;
    return st_input_slot_sample(doc,item,&a) && st_input_slot_sample(doc,item,&b) && !memcmp(&a,&b,sizeof(a));
}
#endif

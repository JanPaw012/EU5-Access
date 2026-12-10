#ifndef EU5ACCESS_SETTINGS_BINDING
#define EU5ACCESS_SETTINGS_BINDING
/* Exact-build binding for Page.OnClick, Window.Restore and SaveAndClose.
 * The generic callback is not evidence of the particular operation. Match the
 * compiled wrapper and resolve its sole typed dependency along the validated
 * physical widget chain, as 3140190/3142B40 do. Never evaluate an expression.
 * Tag0/1 ignore the inactive union at record+28; dynamic tags fail closed.
 * Evidence: settings-static-contract-20261003.md and settings-action-callbacks.
 * This helper proves binding only. Focus, modal state, enabled state and native
 * occlusion remain activation preconditions checked by the caller on HWND. */
enum { ST_BINDING_DEPTH=32,ST_BINDING_RECORDS=32 };
typedef struct StBindingNode {
    uintptr_t widget,vtable,context,parent,data,redirect,record,value;
    AmBindingVector children,records;
    uint32_t flags,types[ST_BINDING_RECORDS];
    int32_t child_index;
    unsigned char tag,supplied,initialized;
} StBindingNode;
typedef struct StButtonBinding {
    SettingsModel model;
    uintptr_t button,target,manager,single,confirm,before,pending,single_owner;
    uintptr_t callback,function,owner,expression,wrapper,action_record,side,global;
    AmBindingVector actions,callbacks,contexts,nested,args,literals,dependencies,other[6];
    uint32_t required_type,dependency_type,descriptor,enabled,codes[3];
    int32_t iterator[2],passed,kind,index;
    unsigned area,selected,depth,resolved_depth;
    unsigned char flag,action_tag;
    StBindingNode node[ST_BINDING_DEPTH];
} StButtonBinding;

static BOOL st_binding_node(uintptr_t widget,uintptr_t child,uint32_t type,StBindingNode *out) {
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
       !am_binding_vector(out->data+0x90,ST_BINDING_RECORDS,64,-1,&out->records)) return FALSE;
    for(int32_t i=0;i<out->records.count;++i) {
        uintptr_t record=out->records.array+(uintptr_t)i*64;
        if(!read_exact(record+0x38,&out->types[i],4)) return FALSE;
        if(out->types[i]!=type) continue;
        if(out->record || !read_exact(record,&out->value,8) ||
           !read_exact(record+0x30,&out->tag,1) || out->tag>1 ||
           !read_exact(record+0x3C,&out->supplied,1) || out->supplied>1) return FALSE;
        out->record=record;
        /* A null final is authoritative; it must not be skipped. The strict
         * supported subset is unresolved tag0/null/nonfinal or supplied tag1.
         * Inactive union+28 may contain unrelated bytes and is never read. */
        if(out->supplied ? (out->tag!=1 || !out->value) : (out->tag || out->value)) return FALSE;
    }
    return TRUE;
}

static BOOL st_button_binding_sample(const SettingsDocument *doc,unsigned area,unsigned index,StButtonBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),widget,child=0;
    const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    BOOL action_tooltip=area==ST_AREA_TABS || (area==ST_AREA_FOOTER && index==ST_RESTORE);
    if(!doc || !doc->loaded || !out ||
       (area!=ST_AREA_TABS && area!=ST_AREA_FOOTER) || index>=st_area_count(doc,area) ||
       !doc->layout.window || !doc->layout.context) return FALSE;
    ZeroMemory(out,sizeof(*out)); out->area=area; out->selected=index;
    if(!st_model_current(doc,&out->model) || out->model.page_count!=doc->tab_count) return FALSE;
    if(area==ST_AREA_TABS) {
        if(index>=out->model.page_count || doc->tab[index].page!=out->model.page[index].address) return FALSE;
        out->button=doc->tab[index].widget; out->target=doc->tab[index].page; out->required_type=1490;
        out->wrapper=base+0x2BA5430u;
    } else {
        int native_index=st_footer_native_index(doc,index);
        if(native_index<0) return FALSE;
        out->button=doc->layout.button[native_index]; out->target=out->model.address; out->required_type=1491;
        out->wrapper=base+(native_index==ST_RESTORE?0x2BA55E0u:0x2BA56A0u);
    }
    if(!out->button || out->button>UINTPTR_MAX-0xA20u || !ach_vt(out->button,BUTTON_VTABLE_RVA) ||
       !read_exact(out->button+0xA00,&out->manager,8)) return FALSE;
    for(unsigned i=0;i<6;++i) {
        int expected=(!action_tooltip && i==5)?1:0;
        if(!am_binding_vector(out->button+groups[i],(unsigned)expected,72,expected,&out->other[i])) return FALSE;
    }
    if(action_tooltip) {
        if(!out->manager || out->manager>UINTPTR_MAX-0x178u ||
           !read_exact(out->manager+0x88,&out->single,8) || !out->single || out->single>UINTPTR_MAX-0x1Cu ||
           !ach_vt(out->single,0x631D9B8u) || !read_exact(out->single+0x10,&out->single_owner,8) || out->single_owner!=out->button ||
           !read_exact(out->single+0x18,&out->descriptor,4) || out->descriptor ||
           !read_exact(out->manager+0x10,&out->confirm,8) || out->confirm ||
           !read_exact(out->manager+0x130,&out->before,8) || out->before ||
           !read_exact(out->manager+0x170,&out->pending,8) || out->pending ||
           !am_binding_vector(out->button+0xA08,1,0x270,1,&out->actions)) return FALSE;
        out->action_record=out->actions.array;
        if(!read_exact(out->action_record+0x268,&out->action_tag,1) || out->action_tag ||
           !read_exact(out->action_record+0xD0,&out->enabled,4) || !(out->enabled&1u) ||
           !read_exact(out->action_record+0xB4,out->codes,12) || out->codes[0] || out->codes[1] || out->codes[2] ||
           !read_exact(out->action_record+0xC0,&out->side,8) || out->side ||
           !read_exact(out->action_record+0xC8,&out->global,8) || out->global ||
           !am_binding_vector(out->action_record,1,72,1,&out->callbacks) ||
           !am_binding_vector(out->action_record+0x20,0,8,0,&out->contexts) ||
           !read_exact(out->callbacks.array+0x40,&out->callback,8) || !out->callback ||
           out->callback>UINTPTR_MAX-0x18u || !ach_vt(out->callback,0x630B4B0u) ||
           !read_exact(base+0x630B4B0u+0x10,&out->function,8) || out->function!=base+0xE75C20u) return FALSE;
    } else {
        if(out->manager || !am_binding_vector(out->button+0xA08,0,0x270,0,&out->actions) ||
           !read_exact(out->button+0x328,out->iterator,8) || out->iterator[0] ||
           out->iterator[1]<0 || out->iterator[1]>out->other[5].capacity ||
           !read_exact(out->other[5].array+0x40,&out->callback,8) || !out->callback ||
           out->callback>UINTPTR_MAX-0x18u || !ach_vt(out->callback,0x657D1B0u) ||
           !read_exact(base+0x657D1B0u+0x10,&out->function,8) || out->function!=base+0x329F550u) return FALSE;
    }
    if(!read_exact(out->callback+8,&out->owner,8) || out->owner!=out->button ||
       !read_exact(out->callback+0x10,&out->expression,8) || !out->expression || out->expression>UINTPTR_MAX-0xC8u) return FALSE;
    uintptr_t e=out->expression,actual_wrapper; uint32_t required;
    if(!am_binding_vector(e,0,96,0,&out->nested) || !am_binding_vector(e+0x18,0,32,0,&out->args) ||
       !am_binding_vector(e+0xA0,0,48,0,&out->literals) || !am_binding_vector(e+0xB8,1,8,1,&out->dependencies) ||
       !read_exact(e+0x34,&out->passed,4) || out->passed || !read_exact(e+0x38,&out->kind,4) || out->kind!=3 ||
       !read_exact(e+0x40,&actual_wrapper,8) || actual_wrapper!=out->wrapper ||
       !read_exact(e+0x58,&required,4) || required!=out->required_type ||
       !read_exact(e+0x5C,&out->flag,1) || out->flag || !read_exact(e+0x64,&out->index,4) || out->index ||
       !read_exact(out->dependencies.array,&out->dependency_type,4) || out->dependency_type!=out->required_type) return FALSE;
    widget=out->button;
    while(out->depth<ST_BINDING_DEPTH) {
        for(unsigned i=0;i<out->depth;++i) if(out->node[i].widget==widget) return FALSE;
        StBindingNode *node=&out->node[out->depth++];
        if(!st_binding_node(widget,child,out->required_type,node) || node->context!=doc->layout.context ||
           (node->flags&0x18u) || (node->redirect && node->redirect!=node->parent)) return FALSE;
        if(!out->resolved_depth && node->supplied) {
            if(node->value!=out->target) return FALSE;
            out->resolved_depth=out->depth;
        }
        if(widget==doc->layout.window) {
            return out->resolved_depth && node->vtable==base+WINDOW_VTABLE_RVA &&
                (area==ST_AREA_TABS || (node->data==out->model.data && node->record==out->model.record &&
                 node->records.array==out->model.records && node->supplied==1 && node->value==out->model.address));
        }
        if(!node->parent || (!child && !node->record)) return FALSE;
        child=widget; widget=node->parent;
    }
    return FALSE;
}

static BOOL st_button_binding(const SettingsDocument *doc,unsigned area,unsigned index) {
    StButtonBinding before,after;
    return st_button_binding_sample(doc,area,index,&before) &&
        st_button_binding_sample(doc,area,index,&after) && !memcmp(&before,&after,sizeof(before));
}
#endif

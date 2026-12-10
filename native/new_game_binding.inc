#ifndef EU5ACCESS_NEW_GAME_BINDING
#define EU5ACCESS_NEW_GAME_BINDING
/* Wiązania zmierzonego powitania. Generic callback nie dowodzi operacji:
 * wymagamy konkretnego wrappera, jego kontekstu oraz dokładnego literału.
 * Żaden getter, parser skryptu ani callback gry nie jest tutaj wywoływany.
 * Dowód: new-game-native-contract, welcome open/closed i details PID31788
 * z 3.10.2026; details potwierdza publiczne tokeny12/14 i argumentindex0.
 * DB80E0 czyta BYTE actionRecord+D0 (bity0/1), nie DWORD D0..D3:
 * menu-activation-ghidra-bound-model-20261001 oraz kontrakt NR tego EXE.
 * D1..D3 nie są częścią potwierdzonego stanu. Stempel zachowuje stabilny
 * BYTE bez magicznej wartości3; native enabled/fokus/warstwy/occlusion
 * pozostają obowiązkiem aktora na HWND. */
typedef struct NgLiteralBinding {
    uintptr_t address,descriptor,representation,pointer,string_pointer;
    uint32_t length,argument_index;
    signed char tag;
    unsigned char bytes[14];
} NgLiteralBinding;
typedef struct NgButtonBinding {
    uintptr_t button,target,manager,single,confirm,before,pending,single_owner;
    uintptr_t callback,function,owner,expression,wrapper,action_record,side,global,model_owner,model_manager;
    AmBindingVector actions,callbacks,contexts,nested,args,literals,dependencies,other[6];
    uint32_t type,required,dependency,descriptor,enabled,codes[3];
    int32_t iterator[2],passed,kind,index;
    unsigned selected,depth,resolved,window_depth,panel_depth;
    unsigned char flag,action_tag,showing;
    NgLiteralBinding literal;
    StBindingNode node[ST_BINDING_DEPTH];
} NgButtonBinding;

static BOOL ng_literal_binding(uintptr_t literal,unsigned index,NgLiteralBinding *out) {
    static const unsigned char any[]="StartNewGame",recommended[]="OnSinglePlayer";
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    const unsigned char *expected=index==NG_ANY?any:recommended;
    unsigned length=index==NG_ANY?12u:14u;
    if(!out || (index!=NG_ANY && index!=NG_RECOMMENDED)) return FALSE;
    ZeroMemory(out,sizeof(*out));out->address=literal;
    if(!literal || literal>UINTPTR_MAX-48u || !read_exact(literal,&out->descriptor,8) ||
       (out->descriptor&~(uintptr_t)1)!=base+0x75C46C8u) return FALSE;
    out->representation=literal+8;
    if(out->descriptor&1u) {
        if(!read_exact(literal+8,&out->pointer,8) || !out->pointer || out->pointer>UINTPTR_MAX-16u) return FALSE;
        out->representation=out->pointer;
    }
    if(!read_exact(out->representation+15,&out->tag,1)) return FALSE;
    if(out->tag>=0) {
        out->length=(unsigned char)out->tag;out->string_pointer=out->representation;
    } else {
        if(!read_exact(out->representation,&out->string_pointer,8) ||
           !read_exact(out->representation+8,&out->length,4)) return FALSE;
    }
    if(out->length!=length || !out->string_pointer || out->string_pointer>UINTPTR_MAX-length ||
       !read_exact(out->string_pointer,out->bytes,length) || memcmp(out->bytes,expected,length) ||
       !read_exact(literal+0x28,&out->argument_index,4) || out->argument_index) return FALSE;
    return TRUE;
}

static BOOL ng_button_binding_sample(const NewGameLayout *layout,const NewGameModel *model,
                                     unsigned index,NgButtonBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),widget,child=0;
    uint32_t registered;
    const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    BOOL plain=index==NG_SKIP;
    if(!layout || !model || !out || index>NG_CLOSE || !layout->window || !layout->panel ||
       !layout->root || !layout->context || layout->window==layout->panel || layout->panel==layout->root ||
       !model->address || model->address>UINTPTR_MAX-0x122u || !model->type ||
       model->panel!=layout->panel || model->showing!=1 || !model->manager ||
       !model->data || !model->records || !model->record || model->record_count<1 ||
       !read_exact(base+0x84179B8u,&registered,4) || registered!=model->type ||
       !ach_vt(model->address,0x6328AA8u) || !ach_vt(model->address+0x10,0x6329508u)) return FALSE;
    ZeroMemory(out,sizeof(*out));out->selected=index;out->target=model->address;out->type=registered;
    if(!read_exact(model->address+0x28,&out->model_owner,8) || out->model_owner!=layout->panel ||
       !read_exact(model->address+0x60,&out->model_manager,8) || out->model_manager!=model->manager ||
       !read_exact(model->address+0x121,&out->showing,1) || out->showing!=1) return FALSE;
    out->button=layout->button[index];out->wrapper=base+(plain?0xF094F0u:index==NG_CLOSE?0xF0A090u:0xF0A1E0u);
    if(!out->button || out->button>UINTPTR_MAX-0xA20u || !ach_vt(out->button,BUTTON_VTABLE_RVA) ||
       !read_exact(out->button+0xA00,&out->manager,8)) return FALSE;
    for(unsigned i=0;i<6;++i) {
        int n=plain && i==5?1:0;
        if(!am_binding_vector(out->button+groups[i],(unsigned)n,72,n,&out->other[i])) return FALSE;
    }
    if(plain) {
        if(out->manager || !am_binding_vector(out->button+0xA08,0,0x270,0,&out->actions) ||
           !read_exact(out->button+0x328,out->iterator,8) || out->iterator[0] || out->iterator[1]<0 ||
           out->iterator[1]>out->other[5].capacity ||
           !read_exact(out->other[5].array+0x40,&out->callback,8) || !out->callback ||
           out->callback>UINTPTR_MAX-0x18u || !ach_vt(out->callback,0x657D1B0u) ||
           !read_exact(base+0x657D1B0u+0x10,&out->function,8) || out->function!=base+0x329F550u) return FALSE;
    } else {
        if(!out->manager || out->manager>UINTPTR_MAX-0x178u ||
           !read_exact(out->manager+0x88,&out->single,8) || !out->single || out->single>UINTPTR_MAX-0x1Cu ||
           !ach_vt(out->single,0x631D9B8u) || !read_exact(out->single+0x10,&out->single_owner,8) ||
           out->single_owner!=out->button || !read_exact(out->single+0x18,&out->descriptor,4) || out->descriptor ||
           !read_exact(out->manager+0x10,&out->confirm,8) || out->confirm ||
           !read_exact(out->manager+0x130,&out->before,8) || out->before ||
           !read_exact(out->manager+0x170,&out->pending,8) || out->pending ||
           !am_binding_vector(out->button+0xA08,1,0x270,1,&out->actions)) return FALSE;
        out->action_record=out->actions.array;
        if(!read_exact(out->action_record+0x268,&out->action_tag,1) || out->action_tag ||
           !read_exact(out->action_record+0xD0,&out->enabled,1) ||
           !read_exact(out->action_record+0xB4,out->codes,12) || out->codes[0] || out->codes[1] || out->codes[2] ||
           !read_exact(out->action_record+0xC0,&out->side,8) || out->side ||
           !read_exact(out->action_record+0xC8,&out->global,8) || out->global ||
           !am_binding_vector(out->action_record,1,72,1,&out->callbacks) ||
           !am_binding_vector(out->action_record+0x20,0,8,0,&out->contexts) ||
           !read_exact(out->callbacks.array+0x40,&out->callback,8) || !out->callback ||
           out->callback>UINTPTR_MAX-0x18u || !ach_vt(out->callback,0x630B4B0u) ||
           !read_exact(base+0x630B4B0u+0x10,&out->function,8) || out->function!=base+0xE75C20u) return FALSE;
    }
    if(!read_exact(out->callback+8,&out->owner,8) || out->owner!=out->button ||
       !read_exact(out->callback+0x10,&out->expression,8) || !out->expression ||
       out->expression>UINTPTR_MAX-0xC8u) return FALSE;
    uintptr_t e=out->expression,wrapper;
    unsigned literal_count=index==NG_ANY || index==NG_RECOMMENDED?1u:0u,dependency_count=plain?0u:1u;
    if(!am_binding_vector(e,0,96,0,&out->nested) || !am_binding_vector(e+0x18,0,32,0,&out->args) ||
       !am_binding_vector(e+0xA0,literal_count,48,(int)literal_count,&out->literals) ||
       !am_binding_vector(e+0xB8,dependency_count,8,(int)dependency_count,&out->dependencies) ||
       !read_exact(e+0x34,&out->passed,4) || out->passed || !read_exact(e+0x38,&out->kind,4) || out->kind!=3 ||
       !read_exact(e+0x40,&wrapper,8) || wrapper!=out->wrapper || !read_exact(e+0x58,&out->required,4) ||
       out->required!=(plain?UINT32_MAX:out->type) || !read_exact(e+0x5C,&out->flag,1) || out->flag ||
       !read_exact(e+0x64,&out->index,4) || out->index!=(plain?-1:0)) return FALSE;
    if(dependency_count && (!read_exact(out->dependencies.array,&out->dependency,4) || out->dependency!=out->type)) return FALSE;
    if(literal_count && !ng_literal_binding(out->literals.array,index,&out->literal)) return FALSE;
    widget=out->button;
    while(out->depth<ST_BINDING_DEPTH) {
        for(unsigned i=0;i<out->depth;++i) if(out->node[i].widget==widget) return FALSE;
        StBindingNode *node=&out->node[out->depth++];
        if(!st_binding_node(widget,child,out->type,node) || node->context!=layout->context ||
           (node->flags&(8u|2u|16u)) || (node->redirect && node->redirect!=node->parent)) return FALSE;
        if(!out->panel_depth && !out->resolved && node->supplied) {
            if(node->value!=out->target) return FALSE;
            out->resolved=out->depth;
        }
        if(widget==layout->window) {
            if(out->window_depth || node->vtable!=base+WINDOW_VTABLE_RVA || node->parent!=layout->panel) return FALSE;
            out->window_depth=out->depth;
        }
        if(widget==layout->panel) {
            if(out->panel_depth || !out->window_depth || !out->resolved || node->vtable!=base+UBER_WIDGET_VTABLE_RVA ||
               node->data!=model->data || node->records.array!=model->records || node->records.count!=model->record_count ||
               node->record!=model->record || node->tag!=1 || node->supplied!=1 || node->value!=out->target) return FALSE;
            out->panel_depth=out->depth;
        }
        if(widget==layout->root) return out->panel_depth && out->window_depth && !node->parent &&
            node->vtable==base+WIDGET_VTABLE_RVA;
        if(!node->parent || (!child && !plain && !node->record)) return FALSE;
        child=widget;widget=node->parent;
    }
    return FALSE;
}
static BOOL ng_button_binding(const NewGameLayout *layout,const NewGameModel *model,unsigned index) {
    NgButtonBinding before,after;
    return ng_button_binding_sample(layout,model,index,&before) &&
        ng_button_binding_sample(layout,model,index,&after) && !memcmp(&before,&after,sizeof(before));
}
#endif

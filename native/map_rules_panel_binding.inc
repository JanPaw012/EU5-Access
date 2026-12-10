#ifndef EU5ACCESS_MAP_RULES_PANEL_BINDING
#define EU5ACCESS_MAP_RULES_PANEL_BINDING
/* Exact-EXE structural binding only. Derive four real controls from the
 * measured game_rules prefab and resolve their controller through the full
 * physical supplied-type chain. No getter, expression, native event or text
 * payload is evaluated. Current focus/modal/occlusion/thread and enabled
 * permission remain mandatory actor gates. enabled samples physical ancestor
 * disabled flags and a valid selected preset only. The action+ D0 byte is an
 * opaque SDataProperty marker, never an evaluated enabled predicate. */
enum {MRP_IRONMAN=1,MRP_RESET,MRP_OPEN_PRESET_MANAGER,MRP_DELETE_PRESET};
typedef struct MrpNestedBinding {
    uintptr_t address,wrapper;AmBindingVector args;
    int32_t passed,kind,argument,dependency;uint32_t type;unsigned char flag;
} MrpNestedBinding;
typedef struct MrpBinding {
    uintptr_t button,controller,manager,single,action_record;
    AmBindingVector group[6],actions,callbacks,contexts;
    MpCallbackBinding callback[2];MpExpressionBinding expression;
    MrpNestedBinding nested;
    StBindingNode node[ST_BINDING_DEPTH];MgrNode path[6];
    LoadGameVector presets;uintptr_t preset[MRC_PRESET_LIMIT],selected_preset;
    uint32_t type,descriptor,codes[3],delete_dependency[2];int32_t iterator[2],selected;
    unsigned kind,path_count,depth,resolved,callback_count;
    unsigned char tag,action_marker;BOOL enabled;
} MrpBinding;
static BOOL mrp_button_path(const MrcRoot *root,unsigned kind,MrpBinding *out) {
    if(!root || !root->loaded || root->view.state!=MGR_OPEN ||
       kind<MRP_IRONMAN || kind>MRP_DELETE_PRESET)return FALSE;
    MgrNode *p=out->path;unsigned slot=kind==MRP_IRONMAN?0u:kind==MRP_RESET?1u:2u;
    if(!mrc_child(&root->body[3],0u,0x630FE00u,3u,TRUE,&p[0]) ||
       !mrc_child(&p[0],slot,0x6315CE8u,1u,TRUE,&p[1]) ||
       !mrc_child(&p[1],0u,TESTER_ROW_VTABLE_RVA,2u,TRUE,&p[2]))return FALSE;
    if(kind==MRP_IRONMAN) {
        if(!mrc_child(&p[2],0u,0x6315CE8u,1u,TRUE,&p[3]) ||
           !mrc_child(&p[3],0u,TESTER_ROW_VTABLE_RVA,3u,TRUE,&p[4]) ||
           !mrc_child(&p[4],0u,BUTTON_VTABLE_RVA,3u,TRUE,&p[5]))return FALSE;
        out->path_count=6u;
    } else {
        if(!mrc_child(&p[2],kind==MRP_RESET || kind==MRP_DELETE_PRESET?1u:0u,
                      BUTTON_VTABLE_RVA,2u,TRUE,&p[3]))return FALSE;
        out->path_count=4u;
    }
    out->button=p[out->path_count-1u].widget;return TRUE;
}
static BOOL mrp_controller_chain(const MrcRoot *root,MrpBinding *out) {
    uintptr_t widget=out->button,child=0u;
    while(out->depth<ST_BINDING_DEPTH) {
        for(unsigned i=0;i<out->depth;++i)if(out->node[i].widget==widget)return FALSE;
        StBindingNode *node=&out->node[out->depth++];
        if(!st_binding_node(widget,child,out->type,node) || node->context!=root->view.context ||
           (node->flags&0x18u) || (node->redirect && node->redirect!=node->parent))return FALSE;
        if(node->flags&2u)out->enabled=FALSE;
        if(node->supplied) {
            if(widget!=root->view.window || node->value!=out->controller ||
               node->record!=root->view.record || node->data!=root->view.data ||
               node->tag!=1u || out->resolved)return FALSE;
            out->resolved=out->depth;return TRUE;
        }
        if(widget==root->view.window || !node->parent)return FALSE;
        child=widget;widget=node->parent;
    }
    return FALSE;
}
static BOOL mrp_delete_expression(MrpBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),expression=0;
    MpCallbackBinding *callback=&out->callback[0];callback->address=out->callbacks.array;
    if(!read_exact(callback->address+0x40u,&callback->callback,8) || !ld_pointer(callback->callback) ||
       !ach_vt(callback->callback,0x630B4B0u) ||
       !read_exact(base+0x630B4B0u+0x10u,&callback->function,8) || callback->function!=base+0xE75C20u ||
       !read_exact(callback->callback+8u,&callback->owner,8) || callback->owner!=out->button ||
       !read_exact(callback->callback+0x10u,&expression,8) || !ld_pointer(expression))return FALSE;
    MpExpressionBinding *e=&out->expression;e->address=expression;
    if(!am_binding_vector(expression,1u,96u,1,&e->nested) ||
       !am_binding_vector(expression+0x18u,0u,32u,0,&e->args) ||
       !am_binding_vector(expression+0xA0u,0u,48u,0,&e->literals) ||
       !am_binding_vector(expression+0xB8u,2u,8u,2,&e->dependencies) ||
       !read_exact(expression+0x34u,&e->passed,4) || e->passed ||
       !read_exact(expression+0x38u,&e->kind,4) || e->kind!=3 ||
       !read_exact(expression+0x40u,&e->wrapper,8) || e->wrapper!=base+0x1E34DC0u ||
       !read_exact(expression+0x58u,&e->type,4) || e->type!=out->type ||
       !read_exact(expression+0x5Cu,&e->flag,1) || e->flag ||
       !read_exact(expression+0x64u,&e->dependency,4) || e->dependency!=1)return FALSE;
    for(unsigned i=0;i<2u;++i)
        if(!read_exact(e->dependencies.array+(uintptr_t)i*8u,&out->delete_dependency[i],4) ||
           out->delete_dependency[i]!=out->type)return FALSE;
    MrpNestedBinding *n=&out->nested;n->address=e->nested.array;
    if(!am_binding_vector(n->address,0u,32u,0,&n->args) ||
       !read_exact(n->address+0x1Cu,&n->passed,4) || n->passed ||
       !read_exact(n->address+0x20u,&n->kind,4) || n->kind!=2 ||
       !read_exact(n->address+0x28u,&n->wrapper,8) || n->wrapper!=base+0x1E35580u ||
       !read_exact(n->address+0x40u,&n->type,4) || n->type!=out->type ||
       !read_exact(n->address+0x44u,&n->flag,1) || n->flag!=1u ||
       !read_exact(n->address+0x48u,&n->argument,4) || n->argument ||
       !read_exact(n->address+0x4Cu,&n->dependency,4) || n->dependency)return FALSE;
    callback->expression=*e;
    if(!ld_vector(out->controller+0x80u,MRC_PRESET_LIMIT,8u,&out->presets) ||
       !read_exact(out->controller+0xC0u,&out->selected,4) || out->selected< -1 ||
       (out->selected>=0 && out->selected>=out->presets.count) ||
       (out->presets.count && !read_exact(out->presets.array,out->preset,(SIZE_T)out->presets.count*8u)))return FALSE;
    for(unsigned i=0;i<(unsigned)out->presets.count;++i) {
        if(!ld_pointer(out->preset[i]))return FALSE;
        for(unsigned j=0;j<i;++j)if(out->preset[i]==out->preset[j])return FALSE;
    }
    if(out->selected>=0)out->selected_preset=out->preset[out->selected];else out->enabled=FALSE;
    return TRUE;
}
static BOOL mrp_action(const MrcRoot *root,MrpBinding *out) {
    uintptr_t owner=0,confirm=0,before=0,pending=0,side=0,global=0;
    if(!ld_pointer(out->manager) || !ach_vt(out->manager,0x62FA988u) ||
       !read_exact(out->manager+0x88u,&out->single,8) || !ld_pointer(out->single) ||
       !ach_vt(out->single,0x631D9B8u) ||
       !read_exact(out->single+0x10u,&owner,8) || owner!=out->button ||
       !read_exact(out->single+0x18u,&out->descriptor,4) || out->descriptor ||
       !read_exact(out->manager+0x10u,&confirm,8) || confirm ||
       !read_exact(out->manager+0x130u,&before,8) || before ||
       !read_exact(out->manager+0x170u,&pending,8) || pending ||
       !am_binding_vector(out->button+0xA08u,1u,0x270u,1,&out->actions))return FALSE;
    out->action_record=out->actions.array;
    if(!read_exact(out->action_record+0x268u,&out->tag,1) || out->tag ||
       !read_exact(out->action_record+0xD0u,&out->action_marker,1) ||
       !read_exact(out->action_record+0xB4u,out->codes,sizeof(out->codes)) || out->codes[0] || out->codes[1] || out->codes[2] ||
       !read_exact(out->action_record+0xC0u,&side,8) || side ||
       !read_exact(out->action_record+0xC8u,&global,8) || global ||
       !am_binding_vector(out->action_record,out->callback_count,72u,(int)out->callback_count,&out->callbacks) ||
       !am_binding_vector(out->action_record+0x20u,0u,8u,0,&out->contexts))return FALSE;
    if(out->kind==MRP_DELETE_PRESET) {
        (void)root;return mrp_delete_expression(out);
    }
    unsigned first=out->kind==MRP_RESET?0x1E34D00u:0x1E356A0u;
    unsigned second=out->kind==MRP_RESET?0x787610u:0x1E34F20u;
    return mrb_callback(out->callbacks.array,out->button,0x630B4B0u,0xE75C20u,first,out->type,&out->callback[0]) &&
        mrb_callback(out->callbacks.array+72u,out->button,0x630B4B0u,0xE75C20u,second,
                     out->kind==MRP_RESET?UINT32_MAX:out->type,&out->callback[1]);
}
static BOOL mrp_binding_sample(const MrcRoot *root,unsigned kind,MrpBinding *out) {
    static const unsigned groups[]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    MrpBinding binding={0};binding.kind=kind;binding.enabled=TRUE;binding.selected=-1;
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!root || !root->loaded || !ld_pointer(root->view.controller) || !root->view.type ||
       root->view.type==UINT32_MAX || !mrp_button_path(root,kind,&binding))return FALSE;
    binding.controller=root->view.controller;binding.type=root->view.type;
    binding.callback_count=kind==MRP_DELETE_PRESET?1u:2u;
    if(!ach_vt(binding.button,BUTTON_VTABLE_RVA) ||
       !read_exact(binding.button+0xA00u,&binding.manager,8))return FALSE;
    for(unsigned i=0;i<6u;++i) {
        unsigned count=kind==MRP_IRONMAN && i==5u?2u:0u;
        if(!am_binding_vector(binding.button+groups[i],count,72u,(int)count,&binding.group[i]))return FALSE;
    }
    if(kind==MRP_IRONMAN) {
        if(binding.manager || !am_binding_vector(binding.button+0xA08u,0u,0x270u,0,&binding.actions) ||
           !read_exact(binding.button+0x328u,binding.iterator,sizeof(binding.iterator)) || binding.iterator[0] ||
           binding.iterator[1]<0 || binding.iterator[1]>binding.group[5].capacity ||
           !mrb_callback(binding.group[5].array,binding.button,0x657D1B0u,0x329F550u,0x7920D0u,binding.type,&binding.callback[0]) ||
           !mrb_callback(binding.group[5].array+72u,binding.button,0x657D1B0u,0x329F550u,0x787610u,UINT32_MAX,&binding.callback[1]))return FALSE;
    } else if(!mrp_action(root,&binding))return FALSE;
    if(!mrp_controller_chain(root,&binding))return FALSE;
    *out=binding;return TRUE;
}
static BOOL mrp_binding(const MrcRoot *root,unsigned kind,MrpBinding *out) {
    MrpBinding first={0},second={0};if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!mrp_binding_sample(root,kind,&first) || !mrp_binding_sample(root,kind,&second) ||
       memcmp(&first,&second,sizeof(first)))return FALSE;
    *out=first;return TRUE;
}
#endif

#ifndef EU5ACCESS_MAP_RULES_PRESET_BINDING
#define EU5ACCESS_MAP_RULES_PRESET_BINDING
#include "map_rules_preset_types.h"
/* Exact metadata of the measured close and footer events. Full callbacks
 * remain owned by the native event; no direct Hide/Save/Delete call occurs.
 * Enabled is only physical eligibility. It never evaluates an SDataProperty
 * marker or permits a hidden alternative/footer without the actor surface. */
typedef struct MrwBinding {
    uintptr_t button,manager,single,action_record;
    AmBindingVector group[6],actions,callbacks,contexts;
    MpCallbackBinding callback[3];
    StBindingNode node[ST_BINDING_DEPTH];
    MrpNestedBinding nested;
    uint32_t codes[3],descriptor,dependency[2];
    int32_t iterator[2];
    unsigned kind,depth,resolved,callback_count;
    unsigned char tag,marker;
    BOOL enabled;
} MrwBinding;
static unsigned mrw_button_index(unsigned kind) {
    return kind==MRW_CLOSE?MRW_CLOSE_BUTTON:kind==MRW_DELETE_NAME?MRW_DELETE_BUTTON:
        kind==MRW_SAVE?MRW_SAVE_BUTTON:kind==MRW_OVERWRITE?MRW_OVERWRITE_BUTTON:MRW_NODE_COUNT;
}
static BOOL mrw_controller_chain(const MrwLayout *l,MrwBinding *b) {
    uintptr_t at=b->button,child=0;
    while(b->depth<ST_BINDING_DEPTH) {
        for(unsigned i=0;i<b->depth;++i)if(b->node[i].widget==at)return FALSE;
        StBindingNode *n=&b->node[b->depth++];
        if(!st_binding_node(at,child,l->view.type,n) || n->context!=l->view.context ||
           (n->flags&0x18u) || (n->redirect && n->redirect!=n->parent))return FALSE;
        if(n->flags&2u)b->enabled=FALSE;
        if(n->supplied) {
            if(b->resolved || at!=l->view.window || n->value!=l->view.controller ||
               n->record!=l->view.record || n->data!=l->view.data || n->tag!=1u)return FALSE;
            b->resolved=b->depth;return TRUE;
        }
        if(at==l->view.window || !n->parent)return FALSE;
        child=at;at=n->parent;
    }
    return FALSE;
}
static BOOL mrw_delete_callback(const MrwLayout *l,MrwBinding *b) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),expression=0;
    MpCallbackBinding *c=&b->callback[0];c->address=b->callbacks.array;
    if(!read_exact(c->address+0x40u,&c->callback,8) || !ach_vt(c->callback,0x657D1B0u) ||
       !read_exact(base+0x657D1B0u+0x10u,&c->function,8) || c->function!=base+0x329F550u ||
       !read_exact(c->callback+8u,&c->owner,8) || c->owner!=b->button ||
       !read_exact(c->callback+0x10u,&expression,8) || !ld_pointer(expression))return FALSE;
    MpExpressionBinding *e=&c->expression;e->address=expression;
    if(!am_binding_vector(expression,1u,96u,1,&e->nested) ||
       !am_binding_vector(expression+0x18u,0u,32u,0,&e->args) ||
       !am_binding_vector(expression+0xA0u,0u,48u,0,&e->literals) ||
       !am_binding_vector(expression+0xB8u,2u,8u,2,&e->dependencies) ||
       !read_exact(expression+0x34u,&e->passed,4) || e->passed ||
       !read_exact(expression+0x38u,&e->kind,4) || e->kind!=3 ||
       !read_exact(expression+0x40u,&e->wrapper,8) || e->wrapper!=base+0x1E34E00u ||
       !read_exact(expression+0x58u,&e->type,4) || e->type!=l->view.type ||
       !read_exact(expression+0x5Cu,&e->flag,1) || e->flag ||
       !read_exact(expression+0x64u,&e->dependency,4) || e->dependency!=1)return FALSE;
    for(unsigned i=0;i<2u;++i)
        if(!read_exact(e->dependencies.array+(uintptr_t)i*8u,&b->dependency[i],4) ||
           b->dependency[i]!=l->view.type)return FALSE;
    MrpNestedBinding *n=&b->nested;n->address=e->nested.array;
    return am_binding_vector(n->address,0u,32u,0,&n->args) &&
        read_exact(n->address+0x1Cu,&n->passed,4) && !n->passed &&
        read_exact(n->address+0x20u,&n->kind,4) && n->kind==2 &&
        read_exact(n->address+0x28u,&n->wrapper,8) && n->wrapper==base+0x1E34F60u &&
        read_exact(n->address+0x40u,&n->type,4) && n->type==l->view.type &&
        read_exact(n->address+0x44u,&n->flag,1) && n->flag==1u &&
        read_exact(n->address+0x48u,&n->argument,4) && !n->argument &&
        read_exact(n->address+0x4Cu,&n->dependency,4) && !n->dependency;
}
static BOOL mrw_binding_sample(const MrwLayout *l,unsigned kind,MrwBinding *out) {
    static const unsigned groups[]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    MrwBinding b={0};unsigned index=mrw_button_index(kind);uintptr_t owner=0,side=0,global=0;
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!l || !l->loaded || !l->shown || index>=MRW_NODE_COUNT ||
       (l->node[index].flags&0x18u))return FALSE;
    b.kind=kind;b.button=l->node[index].widget;b.enabled=!(l->node[index].flags&2u);
    b.callback_count=kind==MRW_CLOSE || kind==MRW_DELETE_NAME?1u:3u;
    if(!ach_vt(b.button,BUTTON_VTABLE_RVA) || !read_exact(b.button+0xA00u,&b.manager,8))return FALSE;
    for(unsigned i=0;i<6u;++i) {
        unsigned count=kind!=MRW_CLOSE && i==5u?b.callback_count:0u;
        if(!am_binding_vector(b.button+groups[i],count,72u,(int)count,&b.group[i]))return FALSE;
    }
    if(kind==MRW_CLOSE) {
        uintptr_t confirm=0,before=0,pending=0;
        if(!ld_pointer(b.manager) || !ach_vt(b.manager,0x62FA988u) ||
           !read_exact(b.manager+0x88u,&b.single,8) || !ld_pointer(b.single) ||
           !ach_vt(b.single,0x631D9B8u) || !read_exact(b.single+0x10u,&owner,8) || owner!=b.button ||
           !read_exact(b.single+0x18u,&b.descriptor,4) || b.descriptor ||
           !read_exact(b.manager+0x10u,&confirm,8) || confirm ||
           !read_exact(b.manager+0x130u,&before,8) || before ||
           !read_exact(b.manager+0x170u,&pending,8) || pending ||
           !am_binding_vector(b.button+0xA08u,1u,0x270u,1,&b.actions))return FALSE;
        b.action_record=b.actions.array;
        if(!read_exact(b.action_record+0x268u,&b.tag,1) || b.tag ||
           !read_exact(b.action_record+0xD0u,&b.marker,1) ||
           !read_exact(b.action_record+0xB4u,b.codes,sizeof(b.codes)) || b.codes[0] || b.codes[1] || b.codes[2] ||
           !read_exact(b.action_record+0xC0u,&side,8) || side ||
           !read_exact(b.action_record+0xC8u,&global,8) || global ||
           !am_binding_vector(b.action_record,1u,72u,1,&b.callbacks) ||
           !am_binding_vector(b.action_record+0x20u,0u,8u,0,&b.contexts) ||
           !mrb_callback(b.callbacks.array,b.button,0x630B4B0u,0xE75C20u,0x1E356E0u,l->view.type,&b.callback[0]))return FALSE;
    } else {
        if(b.manager || !am_binding_vector(b.button+0xA08u,0u,0x270u,0,&b.actions) ||
           !read_exact(b.button+0x328u,b.iterator,sizeof(b.iterator)) || b.iterator[0] ||
           b.iterator[1]<0 || b.iterator[1]>b.group[5].capacity)return FALSE;
        b.callbacks=b.group[5];
        if(kind==MRW_DELETE_NAME) {if(!mrw_delete_callback(l,&b))return FALSE;}
        else if(!mrb_callback(b.callbacks.array,b.button,0x657D1B0u,0x329F550u,0x1E34D80u,l->view.type,&b.callback[0]) ||
                !mrb_callback(b.callbacks.array+72u,b.button,0x657D1B0u,0x329F550u,0x787610u,UINT32_MAX,&b.callback[1]) ||
                !mrb_callback(b.callbacks.array+144u,b.button,0x657D1B0u,0x329F550u,0x1E356E0u,l->view.type,&b.callback[2]))return FALSE;
    }
    if(!mrw_controller_chain(l,&b))return FALSE;*out=b;return TRUE;
}
static BOOL mrw_binding(const MrwLayout *l,unsigned kind,MrwBinding *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));MrwBinding first={0},second={0};
    if(!mrw_binding_sample(l,kind,&first) || !mrw_binding_sample(l,kind,&second) ||
       memcmp(&first,&second,sizeof(first)))return FALSE;
    *out=second;return TRUE;
}
#endif

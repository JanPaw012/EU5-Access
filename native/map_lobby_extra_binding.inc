#ifndef EU5ACCESS_MAP_LOBBY_EXTRA_BINDING
#define EU5ACCESS_MAP_LOBBY_EXTRA_BINDING
/* Actual SP top-left row metadata, PID38748/D0C4,20261018; exact EXE only.
 * Random and Observer use the OUTER full action event. The nested Observer
 * checkbox has the same callback and must never also be dispatched.
 * Clear uses its sole primary event. D0 is a byte stamp (live99), not BOOL.
 * Binding/path metadata never substitutes for HWND enabled/picker checks. */
enum {MLE_RANDOM=100u,MLE_OBSERVER,MLE_CLEAR,MLE_KIND_END};
typedef struct MleBinding {
    MpButtonBinding event;
    MpPathNode path;
    int32_t iterator[2];
    BOOL visible;
} MleBinding;
static BOOL mle_kind(unsigned kind) {return kind>=MLE_RANDOM && kind<MLE_KIND_END;}
static const WCHAR *mle_label(unsigned kind) {
    return kind==MLE_RANDOM?L"Losowy kraj":kind==MLE_OBSERVER?L"Tryb obserwatora":
        kind==MLE_CLEAR?L"Wyczyść obserwowany kraj":NULL;
}
static BOOL mle_path(const MapDocument *doc,unsigned kind,BOOL active,MpPathNode *out) {
    if(!doc || !doc->loaded || !mle_kind(kind) || !out)return FALSE;
    const MpPathNode *row=&doc->layout.path[MPP_LEFT_ROW];
    unsigned slot=1u+kind-MLE_RANDOM,count=kind==MLE_OBSERVER?3u:2u;
    return row->count==7u && slot<row->count &&
        mp_path_node(row->child[slot],row->address,doc->layout.proof.context,BUTTON_VTABLE_RVA,count,out) &&
        (!active || !(out->flags&(8u|2u|16u)));
}
static BOOL mle_callback(uintptr_t at,uintptr_t button,unsigned kind,uint32_t type,MpCallbackBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),expression=0;
    unsigned wrapper=kind==MLE_RANDOM?0xE2F8D0u:kind==MLE_OBSERVER?0xE2F910u:0x236A3F0u;
    if(kind!=MLE_CLEAR)return mp_callback_binding(at,button,wrapper,type,3u,out);
    MpCallbackBinding c={0};if(!out)return FALSE;ZeroMemory(out,sizeof(*out));c.address=at;
    if(!ld_pointer(at) || at>UINTPTR_MAX-72u || !read_exact(at+0x40u,&c.callback,8) ||
       !ld_pointer(c.callback) || c.callback>UINTPTR_MAX-24u || !ach_vt(c.callback,0x657D1B0u) ||
       !read_exact(base+0x657D1B0u+0x10u,&c.function,8) || c.function!=base+0x329F550u ||
       !read_exact(c.callback+8u,&c.owner,8) || c.owner!=button ||
       !read_exact(c.callback+0x10u,&expression,8) ||
       !mp_expression_binding(expression,wrapper,type,3u,&c.expression))return FALSE;
    *out=c;return TRUE;
}
static BOOL mle_binding_sample(const MapDocument *doc,unsigned kind,BOOL active,MleBinding *out) {
    const unsigned groups[6]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);MleBinding x={0};MpButtonBinding *b=&x.event;
    MpPathNode after={0};uintptr_t widget=0,child=0;
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!doc || !doc->loaded || doc->count!=MP_ITEM_COUNT || !mle_kind(kind) ||
       !doc->vars.known || doc->vars.type!=375u || !doc->vars.record ||
       !ach_vt(doc->vars.model,0x6319598u) || !mp_binding_layout_current(&doc->layout) ||
       !mle_path(doc,kind,active,&x.path))return FALSE;
    x.visible=!(x.path.flags&(8u|2u|16u));b->kind=kind;b->button=x.path.address;b->callback_count=1u;
    b->lobby_type=doc->layout.proof.type;b->type=kind==MLE_CLEAR?b->lobby_type:doc->vars.type;
    b->target=kind==MLE_CLEAR?doc->layout.proof.model:doc->vars.model;
    if(b->button>UINTPTR_MAX-0xA20u || !read_exact(b->button+0xA00u,&b->manager,8))return FALSE;
    for(unsigned i=0;i<6u;++i) {
        unsigned count=(kind==MLE_CLEAR && i==5u)?1u:0u;
        if(!am_binding_vector(b->button+groups[i],count,72,(int)count,&b->other[i]))return FALSE;
    }
    if(kind==MLE_CLEAR) {
        if(b->manager || !am_binding_vector(b->button+0xA08u,0u,0x270,0,&b->actions) ||
           !read_exact(b->button+0x328u,x.iterator,8) || x.iterator[0] || x.iterator[1]<0 ||
           x.iterator[1]>b->other[5].capacity ||
           !mle_callback(b->other[5].array,b->button,kind,b->type,&b->callback[0]))return FALSE;
    } else {
        if(!ld_pointer(b->manager) || b->manager>UINTPTR_MAX-0x178u || !ach_vt(b->manager,0x62FA988u) ||
           !read_exact(b->manager+0x88u,&b->single,8) || !ld_pointer(b->single) ||
           b->single>UINTPTR_MAX-0x1Cu || !ach_vt(b->single,0x631D9B8u) ||
           !read_exact(b->manager+0x10u,&b->confirm,8) || b->confirm ||
           !read_exact(b->manager+0x130u,&b->before,8) || b->before ||
           !read_exact(b->manager+0x170u,&b->pending,8) || b->pending ||
           !read_exact(b->single+0x10u,&b->mode_owner,8) || b->mode_owner!=b->button ||
           !read_exact(b->single+0x18u,&b->descriptor,4) || b->descriptor ||
           !am_binding_vector(b->button+0xA08u,1u,0x270,1,&b->actions))return FALSE;
        b->action_record=b->actions.array;
        if(!ld_pointer(b->action_record) || b->action_record>UINTPTR_MAX-0x270u ||
           !read_exact(b->action_record+0x268u,&b->action_tag,1) || b->action_tag ||
           !read_exact(b->action_record+0xD0u,&b->enabled,1) ||
           !read_exact(b->action_record+0xB4u,b->codes,12) || b->codes[0] || b->codes[1] || b->codes[2] ||
           !read_exact(b->action_record+0xC0u,&b->side,8) || b->side ||
           !read_exact(b->action_record+0xC8u,&b->global,8) || b->global ||
           !am_binding_vector(b->action_record+0x20u,0u,8,0,&b->contexts) ||
           !am_binding_vector(b->action_record,1u,72,1,&b->callbacks) ||
           !mle_callback(b->callbacks.array,b->button,kind,b->type,&b->callback[0]))return FALSE;
    }
    widget=b->button;
    while(b->depth<MP_PATH_LIMIT) {
        for(unsigned i=0;i<b->depth;++i)if(b->node[i].widget==widget)return FALSE;
        StBindingNode *n=&b->node[b->depth++];
        if(!st_binding_node(widget,child,b->type,n) || n->context!=doc->layout.proof.context ||
           ((active || widget!=b->button) && (n->flags&(8u|2u|16u))) ||
           (n->redirect && n->redirect!=n->parent))return FALSE;
        if(n->supplied) {
            if(b->resolved || widget!=doc->layout.proof.owner || n->value!=b->target)return FALSE;
            b->resolved=b->depth;
        }
        if(widget==doc->layout.proof.owner) {
            if(!b->resolved || n->vtable!=base+UBER_WIDGET_VTABLE_RVA || n->data!=doc->layout.proof.data ||
               n->records.array!=doc->layout.proof.records.array || n->records.count!=doc->layout.proof.records.count ||
               n->record!=(kind==MLE_CLEAR?doc->layout.proof.record:doc->vars.record) ||
               n->tag!=1u || n->supplied!=1u || !mp_binding_layout_current(&doc->layout) ||
               !mle_path(doc,kind,active,&after) || memcmp(&x.path,&after,sizeof(after)))return FALSE;
            *out=x;return TRUE;
        }
        if(!n->parent || (!child && !n->record))return FALSE;
        child=widget;widget=n->parent;
    }
    return FALSE;
}
static BOOL mle_binding_matches(const MleBinding *a,const MleBinding *b) {
    return a && b && a->event.button && a->event.resolved && !memcmp(a,b,sizeof(*a));
}
#endif
